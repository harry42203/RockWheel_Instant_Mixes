#!/usr/bin/env python3
"""A harmonie database and a library to match it, for testing Instant Mix:
the converter (tools/instant_mix.py) on a computer, and the firmware in the
simulator.

    python3 -I tests/instant_mix/make_fixture.py OUT [--songs 60] [--audio]

writes OUT/harmonie.db, as harmonie's schema 3 has it, with the library's
tracks under /music as FLAC, and OUT/ipod/Music/<Artist>/<Album>/<nn Title>.mp3,
the same songs as the iPod would have them, tagged. Every fifth song is as
Finder or iTunes syncs it instead: OUT/ipod/iPod_Control/Music/F0n/<XXnn>.mp3,
named in OUT/ipod/iPod_Control/iTunes/iTunesDB with its tags. With --audio
the songs are short tones made with ffmpeg, which the simulator plays;
without, empty files, enough for the converter's paths, and the synced ones
are found only by the tags in iTunesDB.

The embeddings are in four groups of sound (the artists' styles), each song
near its group's centre, so that what Instant Mix picks can be checked: a
song's mix stays in its group. A few of the library's songs aren't on the
"iPod", and the iPod has a song harmonie never analysed.
"""
import argparse
import os
import random
import sqlite3
import subprocess
import sys

import struct

import numpy as np

STYLES = ["Ambient", "Techno", "Folk", "Metal"]
DIM = 1280


def make_db(path, tracks):
    if os.path.exists(path):
        os.remove(path)
    db = sqlite3.connect(path)
    db.executescript("""
    CREATE TABLE meta (key TEXT PRIMARY KEY, value TEXT NOT NULL);
    INSERT INTO meta VALUES ('schema_version', '3');
    CREATE TABLE tracks (
        id INTEGER PRIMARY KEY AUTOINCREMENT, path TEXT UNIQUE NOT NULL,
        library_root TEXT, relative_path TEXT, size INTEGER NOT NULL,
        mtime REAL NOT NULL, duration REAL NOT NULL, embedding BLOB NOT NULL,
        embedding_dim INTEGER NOT NULL, model TEXT NOT NULL,
        descriptor_version INTEGER NOT NULL, bpm REAL, bpm_confidence REAL,
        key TEXT, scale TEXT, key_strength REAL, loudness REAL,
        danceability REAL, onset_rate REAL, artist TEXT, album TEXT,
        title TEXT, track_number INTEGER, style_activations BLOB,
        analyzed_at REAL NOT NULL, fingerprint TEXT);
    """)
    for t in tracks:
        db.execute(
            "INSERT INTO tracks (path, library_root, relative_path, size,"
            " mtime, duration, embedding, embedding_dim, model,"
            " descriptor_version, artist, album, title, track_number,"
            " analyzed_at)"
            " VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
            ("/music/" + t["rel"] + ".flac", "/music", t["rel"] + ".flac",
             1000, 0.0, 5.0, t["vec"].astype("<f4").tobytes(), DIM,
             "discogs-effnet-bs64-1", 1, t["artist"], t["album"], t["title"],
             t["n"], 0.0))
    db.commit()
    db.close()


def string_mhod(kind, text):
    """an mhod of a string, UTF-16LE, as iTunes writes them"""
    data = text.encode("utf-16-le")
    return (b"mhod" + struct.pack("<IIIII", 24, 40 + len(data), kind, 0, 0)
            + struct.pack("<IIII", 1, len(data), 0, 0) + data)


def make_itunesdb(path, synced):
    """an iTunesDB of the songs synced, each (ipod path, track): the mhbd, an
    mhsd of playlists with none in it, then the mhsd of tracks, its mhlt and
    an mhit for each song, with the mhods of its title, path, album and
    artist"""
    mhits = b""
    for ipod_path, t in synced:
        mhods = (string_mhod(1, t["title"])
                 + string_mhod(2, ipod_path.replace("/", ":"))
                 + string_mhod(3, t["album"]) + string_mhod(4, t["artist"]))
        head = b"mhit" + struct.pack("<III", 0x184, 0x184 + len(mhods), 4)
        mhits += head.ljust(0x184, b"\0") + mhods
    mhlt = (b"mhlt" + struct.pack("<II", 92, len(synced))).ljust(92, b"\0")
    mhlp = (b"mhlp" + struct.pack("<II", 92, 0)).ljust(92, b"\0")

    def mhsd(kind, body):
        return (b"mhsd" + struct.pack("<III", 96, 96 + len(body), kind)
                ).ljust(96, b"\0") + body
    sections = mhsd(2, mhlp) + mhsd(1, mhlt + mhits)
    mhbd = (b"mhbd" + struct.pack("<IIIII", 104, 104 + len(sections), 1,
                                  0x19, 2)).ljust(104, b"\0")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(mhbd + sections)


def make_song(path, t, audio):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if not audio:
        open(path, "wb").close()
        return
    freq = 220 + 40 * t["style"] + 7 * t["n"]
    subprocess.run(
        ["ffmpeg", "-loglevel", "error", "-y", "-f", "lavfi", "-i",
         f"sine=frequency={freq}:duration=6", "-ac", "2", "-ar", "44100",
         "-b:a", "96k", "-id3v2_version", "3",
         "-metadata", f"artist={t['artist']}",
         "-metadata", f"album={t['album']}",
         "-metadata", f"title={t['title']}", "-metadata", f"track={t['n']}",
         path], check=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--songs", type=int, default=60)
    ap.add_argument("--audio", action="store_true")
    ap.add_argument("--seed", type=int, default=1)
    args = ap.parse_args()
    rng = np.random.default_rng(args.seed)
    random.seed(args.seed)
    centres = rng.normal(size=(len(STYLES), DIM))
    tracks = []
    per_album = 5
    for i in range(args.songs):
        style = i % len(STYLES)
        artist = f"{STYLES[style]} Artist {chr(65 + (i // 8) % 3)}"
        album_no = i // (len(STYLES) * per_album)
        album = f"{STYLES[style]} Album {album_no + 1}"
        n = i // len(STYLES) % per_album + 1
        title = f"{STYLES[style]} Song {i + 1}"
        if i % 7 == 3:
            title += " Mañana Café"     # beyond ASCII, as a real library is
        rel = f"{artist}/{album}/{n:02d} {title}"
        vec = centres[style] + 0.35 * rng.normal(size=DIM)
        tracks.append(dict(style=style, artist=artist, album=album, n=n,
                           title=title, rel=rel, vec=vec))
    os.makedirs(args.out, exist_ok=True)
    make_db(os.path.join(args.out, "harmonie.db"), tracks)
    ipod = os.path.join(args.out, "ipod")
    os.makedirs(os.path.join(ipod, ".rockbox"), exist_ok=True)
    synced = []
    for i, t in enumerate(tracks):
        if i % 13 == 12:
            continue  # on the server, not on the iPod
        if i % 5 == 4:
            # as Finder or iTunes names it: its tags only in iTunesDB
            name = f"{STYLES[t['style']][:2].upper()}{i:02d}.mp3"
            ipod_path = f"/iPod_Control/Music/F0{i % 4}/{name}"
            synced.append((ipod_path, t))
            make_song(ipod + ipod_path, t, args.audio)
            continue
        make_song(os.path.join(ipod, "Music", t["rel"] + ".mp3"), t, args.audio)
    make_itunesdb(os.path.join(ipod, "iPod_Control", "iTunes", "iTunesDB"),
                  synced)
    extra = dict(style=0, artist="Unanalysed", album="New", n=1,
                 title="Not In Harmonie",
                 rel="Unanalysed/New/01 Not In Harmonie")
    make_song(os.path.join(ipod, "Music", extra["rel"] + ".mp3"), extra,
              args.audio)
    print(f"{args.out}: harmonie.db with {len(tracks)} tracks, ipod/Music")


if __name__ == "__main__":
    sys.exit(main())
