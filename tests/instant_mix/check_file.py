#!/usr/bin/env python3
"""Reads an Instant Mix file back as the firmware does (apps/instant_mix.c)
and checks it: its header and sum, its index's order, that every song is
found by its path, and that each song's alike songs are of its own group of
sound, as tests/instant_mix/make_fixture.py makes them.

    python3 -I tests/instant_mix/check_file.py IPOD/.rockbox/instant_mix.dat
"""
import os
import struct
import sys
import zlib

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                "..", "..", "tools"))
import instant_mix as im  # noqa: E402


def fold(path):
    """a path with A to Z as a to z, other letters as they are"""
    return path.encode("utf-8").lower()


def upper(path):
    """a path with a to z as A to Z, other letters as they are"""
    return path.encode("utf-8").upper().decode("utf-8")


def style_of(p):
    """a song's group of sound, as make_fixture.py names it: its album's
    first word, or a synced song's name's first two letters"""
    if p.startswith("/iPod_Control/"):
        return p.rsplit("/", 1)[1][:2].lower()
    return p.split("/")[3].split()[0][:2].lower()


def main(path):
    data = open(path, "rb").read()
    (magic, version, header_size, count, k, tracks_off, index_off, rows_off,
     paths_off, paths_size, created, crc) = im.HEADER.unpack_from(data)
    assert magic == im.MAGIC and version == im.VERSION, "header"
    assert header_size == im.HEADER_SIZE
    assert tracks_off == header_size
    assert index_off == tracks_off + count * im.TRACK.size
    assert rows_off == index_off + count * im.INDEX.size
    assert paths_off == rows_off + count * k * im.NEIGHBOUR.size
    assert paths_off + paths_size == len(data), "size"
    assert zlib.crc32(data[header_size:]) & 0xFFFFFFFF == crc, "crc"

    def track(t):
        off, tkey, artist, flags = im.TRACK.unpack_from(
            data, tracks_off + t * 12)
        end = data.index(b"\0", paths_off + off)
        return data[paths_off + off:end].decode(), tkey, artist

    index = [im.INDEX.unpack_from(data, index_off + i * 8)
             for i in range(count)]
    assert index == sorted(index), "index order"

    def lookup(p):
        h = im.path_hash(p)
        lo, hi = 0, count
        while lo < hi:
            mid = (lo + hi) // 2
            if index[mid][0] < h:
                lo = mid + 1
            else:
                hi = mid
        while lo < count and index[lo][0] == h:
            if fold(track(index[lo][1])[0]) == fold(p):
                return index[lo][1]
            lo += 1
        return None

    pure = total = 0
    for t in range(count):
        p, _, _ = track(t)
        # A to Z in either case, as strcasecmp() has them; other letters
        # as they are
        assert lookup(p) == t and lookup(upper(p)) == t, p
        style = style_of(p)
        for j in range(k):
            n, score = im.NEIGHBOUR.unpack_from(
                data, rows_off + (t * k + j) * 4)
            if n == im.NO_TRACK:
                continue
            assert n != t and n < count
            total += 1
            pure += style_of(track(n)[0]) == style
    assert lookup("/Music/Unanalysed/New/01 Not In Harmonie.mp3") is None
    print(f"{path}: {count} songs, {k} alike each; {pure}/{total} of the same "
          f"group of sound")
    return 0 if pure == total else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
