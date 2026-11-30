#!/usr/bin/env python3
"""instant_mix.py: the iPod's Instant Mix file, made from a harmonie database.

harmonie (https://github.com/mxschll/harmonie) analyses a music library on a
computer or a server and keeps, for every track, an audio embedding: a vector
that says what the track sounds like. Its database is far too big for the
iPod (about 5 KB a track, and SQLite), so this script works out, for each
song on the iPod that harmonie has analysed, the songs on the iPod that sound
most like it, and writes those lists to .rockbox/instant_mix.dat, a few MB.
The firmware reads that file (apps/instant_mix.c); harmonie never runs on the
iPod.

    python3 tools/instant_mix.py --db harmonie.db --ipod /run/media/me/IPOD
    py tools\\instant_mix.py --db harmonie.db --ipod F:      (on Windows)

--db is harmonie's harmonie.db, read only. Copy it from harmonie's data folder
while harmonie is idle (with its harmonie.db-wal beside it, if there is one),
or take a copy with sqlite3's ".backup".
--ipod is where the iPod is mounted. Its songs are matched to harmonie's
tracks by their path without the extension, as a library converted to MP3
for the iPod in the same folders has it ("Artist/Album/01 Song.flac" on the
server is "Music/Artist/Album/01 Song.mp3" on the iPod), then by artist,
album and title, then by artist and title. The tags of songs Finder or iTunes
synced come from the iPod's iTunesDB, which takes seconds; the others' are
read from the songs themselves, which over USB takes minutes for thousands,
and only for songs no path matched. Songs harmonie hasn't analysed are left
out of the file; on the iPod they play as they always have.

Run it again after adding music to the iPod or after harmonie has analysed
more. --dry-run says what it would write. Needs numpy and mutagen.
"""
import argparse
import os
import pathlib
import re
import sqlite3
import struct
import sys
import time
import unicodedata
import zlib

try:
    import numpy as np
except ImportError:
    sys.exit("instant_mix.py needs numpy: pip install numpy")
try:
    import mutagen
except ImportError:
    sys.exit("instant_mix.py needs mutagen: pip install mutagen")

# The file's layout, little-endian; apps/instant_mix.c reads it.
#
#   header   HEADER_SIZE bytes, below
#   tracks   count records: path's offset in paths, title key, artist, flags
#   index    count records: path hash, track; sorted by hash, then track
#   rows     count * neighbours records: track, score; the most alike first,
#            NO_TRACK after the last
#   paths    the songs' paths on the iPod, each ended by a 0
#
# crc is zlib's CRC-32 of everything after the header.
MAGIC = 0x4D495752          # "RWIM"
VERSION = 1
HEADER = struct.Struct("<IIIIIIIIIIII")
HEADER_SIZE = HEADER.size   # 48
TRACK = struct.Struct("<IIHH")
INDEX = struct.Struct("<II")
NEIGHBOUR = struct.Struct("<HH")
NO_TRACK = 0xFFFF
NO_ARTIST = 0xFFFF
MAX_TRACKS = 0xFFFE         # a track's number fits 16 bits, NO_TRACK aside
FILE_NAME = "instant_mix.dat"

# What the iPod plays, of what a library might hold
AUDIO_EXTS = {
    ".mp3", ".mp2", ".m4a", ".m4b", ".mp4", ".aac", ".flac", ".ogg", ".oga",
    ".opus", ".wav", ".aif", ".aiff", ".wma", ".wv", ".ape", ".mpc", ".tta",
}
# the folders the iPod keeps to itself, and the computers' litter
SKIP_DIRS = {".rockbox", ".trashes", ".spotlight-v100", ".fseventsd",
             "$recycle.bin", "system volume information", ".trash-1000"}


def fnv1a(data):
    """FNV-1a, 32 bits, as the firmware hashes a path"""
    h = 0x811C9DC5
    for b in data:
        h ^= b
        h = (h * 0x01000193) & 0xFFFFFFFF
    return h


def path_hash(ipod_path):
    """of the path as the iPod gives it, A to Z folded to a to z: FAT finds a
    name in either case, and Linux can show a short name in lower case"""
    return fnv1a(ipod_path.encode("utf-8").lower())


def norm(text):
    """a tag or a name as compared: its case, accents' forms and spacing
    aside"""
    if not text:
        return ""
    text = unicodedata.normalize("NFC", str(text)).casefold()
    return re.sub(r"\s+", " ", text).strip()


def title_key(artist, title):
    """the same song in two files (a remaster, a single), never played close
    together; 0 for one without a title"""
    t = norm(title)
    if not t:
        return 0
    return fnv1a((norm(artist) + "\0" + t).encode("utf-8")) or 1


def stem_key(rel_path):
    """a path without its extension, compared by its parts"""
    stem, _ = os.path.splitext(rel_path.replace("\\", "/"))
    return tuple(norm(p) for p in stem.split("/") if p)


# -- harmonie's side ---------------------------------------------------------

def open_harmonie(path):
    if not os.path.isfile(path):
        sys.exit(f"{path}: no such file")
    # a file URI, with what a path may hold that a URI can't (spaces, #, ?,
    # a Windows drive) written as a URI has it
    uri = pathlib.Path(os.path.abspath(path)).as_uri() + "?mode=ro"
    try:
        db = sqlite3.connect(uri, uri=True)
        cols = {r[1] for r in db.execute("PRAGMA table_info(tracks)")}
    except sqlite3.DatabaseError as e:
        sys.exit(f"{path}: not a harmonie database ({e})")
    need = {"id", "path", "relative_path", "embedding", "embedding_dim",
            "model", "artist", "album", "title"}
    if not need <= cols:
        sys.exit(f"{path}: not a harmonie database "
                 f"(its tracks table lacks {', '.join(sorted(need - cols))})")
    return db


def harmonie_tracks(db, model):
    """harmonie's tracks of one model, without their embeddings"""
    models = db.execute("SELECT model, COUNT(*) FROM tracks GROUP BY model "
                        "ORDER BY COUNT(*) DESC").fetchall()
    if not models:
        sys.exit("harmonie's database has no tracks yet: let it finish a scan")
    if model is None:
        model = models[0][0]
    elif model not in {m for m, _ in models}:
        sys.exit(f"no tracks of model {model!r}; it has "
                 + ", ".join(f"{m} ({n})" for m, n in models))
    rows = db.execute(
        "SELECT id, path, relative_path, artist, album, title, embedding_dim "
        "FROM tracks WHERE model = ? ORDER BY id", (model,)).fetchall()
    return model, rows


def embeddings(db, ids, dim):
    """the tracks' embeddings, in their order, each of length 1"""
    out = np.empty((len(ids), dim), dtype=np.float32)
    want = {tid: i for i, tid in enumerate(ids)}
    for start in range(0, len(ids), 500):
        chunk = ids[start:start + 500]
        q = ",".join("?" * len(chunk))
        for tid, blob, d in db.execute(
                f"SELECT id, embedding, embedding_dim FROM tracks "
                f"WHERE id IN ({q})", chunk):
            vec = np.frombuffer(blob, dtype="<f4")
            if d != dim or vec.size != dim:
                sys.exit(f"track {tid}: an embedding of {vec.size} values, "
                         f"not {dim}")
            out[want[tid]] = vec
    lengths = np.linalg.norm(out, axis=1, keepdims=True)
    lengths[lengths == 0] = 1
    return out / lengths


# -- the iPod's side ---------------------------------------------------------

def ipod_songs(root):
    """the iPod's audio files, as paths from its root ("/Music/a.mp3")"""
    songs = []
    for here, dirs, files in os.walk(root):
        dirs[:] = sorted(d for d in dirs if d.lower() not in SKIP_DIRS
                         and not d.startswith("._"))
        rel_dir = os.path.relpath(here, root)
        for f in sorted(files):
            if f.startswith("._"):
                continue
            if os.path.splitext(f)[1].lower() in AUDIO_EXTS:
                rel = f if rel_dir == "." else os.path.join(rel_dir, f)
                songs.append("/" + rel.replace(os.sep, "/"))
    return songs


ITUNESDB = os.path.join("iPod_Control", "iTunes", "iTunesDB")
# the mhod types of the strings a song's tags are taken from
MHOD_TITLE, MHOD_PATH, MHOD_ALBUM, MHOD_ARTIST = 1, 2, 3, 4


def itunesdb_tags(root):
    """the tags Finder or iTunes synced, from the iPod's iTunesDB: for each
    song's path as ipod_songs() has it, A to Z folded, its artist, album and
    title. Read as the firmware reads it (apps/itunesdb.c): the mhbd, its mhsd
    of tracks (type 1), that one's mhlt and each mhit's mhods. A record
    outside its parent ends the walk, keeping what was read before it. {} if
    there's none."""
    try:
        with open(os.path.join(root, ITUNESDB), "rb") as f:
            db = f.read()
    except OSError:
        return {}

    def u32(at):
        return struct.unpack_from("<I", db, at)[0] if at + 4 <= len(db) else 0

    def record(at, tag, end):
        """the record of this tag at, and where it ends, if it's within end"""
        if at + 12 > end or db[at:at + 4] != tag:
            return None
        head, total = u32(at + 4), u32(at + 8)
        if not 12 <= head <= total or at + total > end:
            return None
        return head, at + total

    songs = {}
    mhbd = record(0, b"mhbd", len(db))
    if not mhbd:
        return songs
    end = mhbd[1]
    at = mhbd[0]
    for _ in range(min(u32(20), 32)):
        mhsd = record(at, b"mhsd", end)
        if not mhsd:
            return songs
        if u32(at + 12) == 1:
            end = mhsd[1]
            at += mhsd[0]
            break
        at = mhsd[1]
    else:
        return songs
    # mhlt: its 8 is a count of the mhits after its header, not a length
    if at + 12 > end or db[at:at + 4] != b"mhlt":
        return songs
    count = u32(at + 8)
    at += u32(at + 4)
    for _ in range(count):
        mhit = record(at, b"mhit", end)
        if not mhit:
            break
        strings = {}
        child = at + mhit[0]
        for _ in range(u32(at + 12)):
            mhod = record(child, b"mhod", mhit[1])
            if not mhod:
                break
            kind = u32(child + 12)
            if kind in (MHOD_TITLE, MHOD_PATH, MHOD_ALBUM, MHOD_ARTIST):
                total = mhod[1] - child
                size = min(u32(child + 28), total - 40) if total > 40 else 0
                strings[kind] = db[child + 40:child + 40 + size].decode(
                    "utf-16-le", "replace")
            child = mhod[1]
        path = strings.get(MHOD_PATH, "")
        if path:
            # ":iPod_Control:Music:F07:CWZV.m4a"
            songs[path.replace(":", "/").encode("utf-8").lower()] = (
                strings.get(MHOD_ARTIST, ""), strings.get(MHOD_ALBUM, ""),
                strings.get(MHOD_TITLE, ""))
        at = mhit[1]
    return songs


def read_tags(root, ipod_path):
    """artist, album and title of a file on the iPod, "" for those it lacks"""
    try:
        f = mutagen.File(os.path.join(root, ipod_path.lstrip("/")), easy=True)
    except Exception:
        return "", "", ""
    if f is None or f.tags is None:
        return "", "", ""

    def first(key):
        v = f.tags.get(key)
        return str(v[0]) if v else ""
    return first("artist"), first("album"), first("title")


class Matcher:
    """the iPod's songs, found by harmonie's paths and tags"""

    # how many of an iPod path's first folders may be what the library's
    # root is to the iPod ("Music/" for one copied into a Music folder)
    PREFIXES = 3

    def __init__(self, root, songs):
        self.root = root
        self.songs = songs
        self.by_stem = [dict() for _ in range(self.PREFIXES)]
        for i, p in enumerate(songs):
            parts = stem_key(p)
            for skip in range(min(self.PREFIXES, len(parts))):
                key = parts[skip:]
                d = self.by_stem[skip]
                d[key] = i if key not in d else -1  # -1: two have it
        self.by_tags = None
        self.taken = set()

    def _tags(self):
        """the tags of the songs no path matched, read once, when they're
        first wanted"""
        if self.by_tags is None:
            # Finder's or iTunes' songs by the tags they synced, which takes
            # one file; the others by their own tags, which takes reading
            # each, a few minutes for thousands over USB
            synced = itunesdb_tags(self.root)
            tags = [("", "", "") if i in self.taken
                    else synced.get(p.encode("utf-8").lower())
                    for i, p in enumerate(self.songs)]
            unread = [i for i, t in enumerate(tags) if t is None]
            if synced:
                from_db = sum(1 for i, p in enumerate(self.songs)
                              if i not in self.taken
                              and p.encode("utf-8").lower() in synced)
                print(f"iTunesDB: the tags of {from_db} songs", flush=True)
            if unread:
                print(f"reading the tags of {len(unread)} songs", flush=True)
            for done, i in enumerate(unread):
                if done and done % 1000 == 0:
                    print(f"  {done} of {len(unread)}", flush=True)
                tags[i] = read_tags(self.root, self.songs[i])
            self.by_tags = ({}, {})
            for i, t in enumerate(tags):
                artist, album, title = (norm(x) for x in t)
                if not title:
                    continue
                for d, key in ((self.by_tags[0], (artist, album, title)),
                               (self.by_tags[1], (artist, title))):
                    d[key] = i if key not in d else -1
        return self.by_tags

    def by_path(self, rel_path):
        """the number of the iPod's song at harmonie's path, or None if no
        one song is there, or it was another track's"""
        parts = stem_key(rel_path or "")
        for skip in range(self.PREFIXES):
            i = self.by_stem[skip].get(parts)
            if i is not None and i >= 0 and i not in self.taken:
                self.taken.add(i)
                return i
        return None

    def by_tag(self, artist, album, title):
        """the number of the iPod's song of these tags, among those no path
        matched, or None if no one song has them"""
        if not norm(title):
            return None
        triple, pair = self._tags()
        for d, key in ((triple, (norm(artist), norm(album), norm(title))),
                       (pair, (norm(artist), norm(title)))):
            i = d.get(key)
            if i is not None and i >= 0 and i not in self.taken:
                self.taken.add(i)
                return i
        return None


# -- the lists ---------------------------------------------------------------

def neighbours(vectors, k, chunk=512):
    """for each track, the k others most like it: their numbers and cosine
    similarities, the most alike first"""
    n = len(vectors)
    k = min(k, n - 1)
    idx = np.empty((n, k), dtype=np.int64)
    sim = np.empty((n, k), dtype=np.float32)
    for start in range(0, n, chunk):
        s = vectors[start:start + chunk] @ vectors.T
        rows = np.arange(s.shape[0])
        s[rows, start + rows] = -np.inf       # not itself
        part = np.argpartition(-s, k - 1, axis=1)[:, :k]
        ps = np.take_along_axis(s, part, axis=1)
        order = np.argsort(-ps, axis=1, kind="stable")
        idx[start:start + chunk] = np.take_along_axis(part, order, axis=1)
        sim[start:start + chunk] = np.take_along_axis(ps, order, axis=1)
    return idx, sim


def build(tracks, idx, sim, k):
    """the file's bytes: tracks is a list of (ipod_path, artist, title)"""
    n = len(tracks)
    paths = bytearray()
    artists = {}
    track_recs = bytearray()
    index = []
    for t, (path, artist, title) in enumerate(tracks):
        a = norm(artist)
        if a:
            artist_id = artists.setdefault(a, len(artists))
            if artist_id >= NO_ARTIST:
                artist_id = NO_ARTIST
        else:
            artist_id = NO_ARTIST
        track_recs += TRACK.pack(len(paths), title_key(artist, title),
                                 artist_id, 0)
        index.append((path_hash(path), t))
        paths += path.encode("utf-8") + b"\0"
    index.sort()
    index_recs = b"".join(INDEX.pack(h, t) for h, t in index)

    rows = bytearray()
    for t in range(n):
        for j in range(k):
            if j < idx.shape[1]:
                score = int(round(min(max(float(sim[t, j]), 0.0), 1.0) * 65535))
                rows += NEIGHBOUR.pack(int(idx[t, j]), score)
            else:
                rows += NEIGHBOUR.pack(NO_TRACK, 0)

    tracks_off = HEADER_SIZE
    index_off = tracks_off + len(track_recs)
    rows_off = index_off + len(index_recs)
    paths_off = rows_off + len(rows)
    body = bytes(track_recs) + index_recs + bytes(rows) + bytes(paths)
    header = HEADER.pack(MAGIC, VERSION, HEADER_SIZE, n, k, tracks_off,
                         index_off, rows_off, paths_off, len(paths),
                         int(time.time()) & 0xFFFFFFFF,
                         zlib.crc32(body) & 0xFFFFFFFF)
    return header + body


def write_atomically(path, data):
    """under a temporary name, then renamed: a copy cut short is never the
    file the iPod reads"""
    tmp = path + ".tmp"
    with open(tmp, "wb") as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    os.replace(tmp, path)
    # the rename itself, where a folder can be synced (not on Windows, which
    # writes it out at the eject)
    if os.name == "posix":
        dir_fd = os.open(os.path.dirname(path), os.O_RDONLY)
        try:
            os.fsync(dir_fd)
        finally:
            os.close(dir_fd)


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="Make the iPod's Instant Mix file from a harmonie "
                    "database.")
    ap.add_argument("--db", required=True, help="harmonie's harmonie.db")
    ap.add_argument("--ipod", required=True,
                    help="where the iPod is mounted, with .rockbox in it")
    ap.add_argument("--neighbours", type=int, default=40,
                    help="songs listed as alike for each song (default 40)")
    ap.add_argument("--model", help="harmonie's embedding model, if it has "
                    "more than one (default: the one most tracks have)")
    ap.add_argument("--dry-run", action="store_true",
                    help="say what would be written, write nothing")
    args = ap.parse_args(argv)

    if not 5 <= args.neighbours <= 200:
        sys.exit("--neighbours: from 5 to 200")
    # a bare drive ("E:") is that drive's root
    if re.fullmatch(r"[A-Za-z]:", args.ipod):
        args.ipod += "\\"
    rockbox = os.path.join(args.ipod, ".rockbox")
    if not os.path.isdir(rockbox):
        sys.exit(f"{args.ipod}: no .rockbox folder; is RockWheel on this iPod?")

    db = open_harmonie(args.db)
    model, rows = harmonie_tracks(db, args.model)
    dims = {r[6] for r in rows}
    if len(dims) != 1:
        sys.exit(f"model {model}: embeddings of several lengths {sorted(dims)}")
    dim = dims.pop()
    print(f"harmonie: {len(rows)} tracks of {model}")

    songs = ipod_songs(args.ipod)
    print(f"iPod: {len(songs)} songs")
    matcher = Matcher(args.ipod, songs)
    found = []          # (harmonie id, iPod song number, artist, title)
    # by path first, all of them, so that tags are read only for the songs
    # no path matched
    unmatched = []
    for tid, _path, rel, artist, album, title, _ in rows:
        i = matcher.by_path(rel)
        if i is None:
            unmatched.append((tid, artist, album, title))
        else:
            found.append((tid, i, artist, title))
    by_path = len(found)
    for tid, artist, album, title in unmatched:
        i = matcher.by_tag(artist, album, title)
        if i is not None:
            found.append((tid, i, artist, title))
    print(f"matched: {len(found)} ({by_path} by path, "
          f"{len(found) - by_path} by tags);"
          f" {len(songs) - len(found)} of the iPod's songs aren't in harmonie's"
          f" database")
    if len(found) < 2:
        sys.exit("too few songs matched to make a mix of: is --ipod the iPod "
                 "with the same music as harmonie's library?")
    if len(found) > MAX_TRACKS:
        sys.exit(f"{len(found)} songs: the file holds {MAX_TRACKS} at most")

    found.sort(key=lambda f: songs[f[1]].lower())
    vectors = embeddings(db, [f[0] for f in found], dim)
    idx, sim = neighbours(vectors, args.neighbours)
    tracks = [(songs[i], artist or "", title or "")
              for _tid, i, artist, title in found]
    data = build(tracks, idx, sim, args.neighbours)
    target = os.path.join(rockbox, FILE_NAME)
    print(f"{target}: {len(data) / 1e6:.1f} MB, {len(tracks)} songs, "
          f"{args.neighbours} alike for each")
    if args.dry_run:
        print("dry run: nothing written")
        return 0
    write_atomically(target, data)
    print("written; eject the iPod, and Instant Mix uses it at once")
    return 0


if __name__ == "__main__":
    sys.exit(main())
