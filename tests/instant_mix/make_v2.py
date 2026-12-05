#!/usr/bin/env python3
"""make_v2.py: a version 2 Instant Mix file, as Music Sync writes it, made
from a version 1 file by adding each song's sound. Its styles cross the
groups of sound the fixture's songs are in: an even song's styles are
"Test---Even" and "Other---Slow", an odd one's "Test---Odd" and
"Other---Fast": no style in common, but each of the other's genres. A mix by
sound alone takes both; one kept to its seed's styles keeps to its parity.

    python3 make_v2.py v1.dat v2.dat
"""
import struct
import sys
import zlib

V1 = struct.Struct("<12I")
SOUND = struct.Struct("<HHHBBBBH")
STYLES = ["Test---Even", "Test---Odd", "Other---Slow", "Other---Fast"]


def main(src, dst):
    data = open(src, "rb").read()
    (magic, version, hsize, n, k, t_off, i_off, r_off, p_off, p_size, made,
     crc) = V1.unpack_from(data)
    assert (version, hsize) == (1, 48)
    shift = 16   # the longer header: every table moves along
    body = bytearray(data[hsize:])
    sounds = bytearray()
    for t in range(n):
        first = t % 2
        second = 2 + t % 2
        sounds += SOUND.pack(first, second, 0xFFFF, 220, 90, 0, t % 256, 1200 + t)
    names = b"".join(s.encode() + b"\0" for s in STYLES)
    sounds_off = p_off + shift + p_size
    styles_off = sounds_off + len(sounds)
    body = bytes(body) + bytes(sounds) + names
    header = struct.pack("<16I", magic, 2, 64, n, k, t_off + shift,
                         i_off + shift, r_off + shift, p_off + shift, p_size,
                         made, zlib.crc32(body) & 0xFFFFFFFF, sounds_off,
                         styles_off, len(names), len(STYLES))
    open(dst, "wb").write(header + body)


if __name__ == "__main__":
    main(*sys.argv[1:3])
