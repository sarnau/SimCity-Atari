#!/usr/bin/env python3
"""mac_city.py - move city files between the Macintosh and Atari ST versions.

A Macintosh "Sim City Classic" city is an Atari `.CTY` **minus the 128-byte header**: 27,120
bytes against 27,248, and everything after the header - six 480-byte history series, the
240-byte scalar block, the 120x100 map - is the same layout at the same offsets, big-endian
on both machines.  So the conversion is a header, not a translation.  Verified by loading a
converted Mac city in the shipped 1990 binary under Hatari; see docs/PORT-COMPARISON.md.

    python3 recon/mac_city.py to-atari "Big City" BIGCITY.CTY [--name BigCity]
    python3 recon/mac_city.py to-mac   MYCITY.CTY "My City"
    python3 recon/mac_city.py compare  "Scenarios f/Dullsville" simcity/DULLSVIL.PSN

On the Mac side pass the **data fork**.  Finder keeps the file's name and type in the catalog
and resource fork, which is why the Mac format needs no header of its own; `to-mac` therefore
drops the header and the name with it.

`compare` reports what actually differs between a Mac city and an Atari one, folding out the
two things that are simulation state rather than city content: the road traffic overlays (a
road at base+16 / base+80 is the same road drawn with light / heavy traffic) and the tile flag
bits, of which POWERED is recomputed on load anyway.  Scenario `.PSN` files are LZSS-compressed
and are decompressed automatically.
"""
import os
import struct
import sys

ATARI_SIZE = 0x6A70          # 27248
MAC_SIZE = ATARI_SIZE - 128  # 27120
HDR, HIST, MISC, MAP = 0, 128, 128 + 2880, 128 + 3120   # offsets in the Atari record


def unlzss(src, want=ATARI_SIZE):
    """The game's own LZSS (lzss_decompress, src/asm/gfxio.s): 4096-byte ring pre-filled
    with spaces at position 0xFEE, flag bit 0 = literal, else 12-bit offset + (n & 15) + 3."""
    ring = bytearray(b" " * 4096)
    pos, out, i, flags = 0xFEE, bytearray(), 0, 0
    while len(out) < want and i < len(src):
        flags >>= 1
        if not (flags & 0x100):
            flags = src[i] | 0xFF00
            i += 1
        if flags & 1:
            b = src[i]; i += 1
            out.append(b); ring[pos] = b; pos = (pos + 1) & 0xFFF
        else:
            if i + 1 >= len(src):
                break
            lo, hi = src[i], src[i + 1]; i += 2
            off = lo | ((hi & 0xF0) << 4)
            for _ in range((hi & 0x0F) + 3):
                b = ring[off]; off = (off + 1) & 0xFFF
                out.append(b); ring[pos] = b; pos = (pos + 1) & 0xFFF
                if len(out) >= want:
                    break
    return bytes(out)


def load_any(path):
    """An Atari .CTY, a compressed .PSN, or a Mac data fork -> the 27,248-byte Atari record."""
    d = open(path, "rb").read()
    if len(d) == ATARI_SIZE:
        return d
    if len(d) == MAC_SIZE:
        return make_header(os.path.basename(path)) + d
    if len(d) < MAC_SIZE:                      # LZSS-compressed scenario
        out = unlzss(d)
        if len(out) != ATARI_SIZE:
            sys.exit(f"{path}: decompressed to {len(out)} bytes, expected {ATARI_SIZE}")
        return out
    sys.exit(f"{path}: {len(d)} bytes is neither an Atari city ({ATARI_SIZE}) "
             f"nor a Mac one ({MAC_SIZE})")


# The header the game itself writes, taken from `header_cityfile` in src/cityfile.c: the first
# word, a 20-byte name, CITYMCRP at +0x41, and a fixed tail.  The shipped scenarios carry 4, 7
# or 10 in that first word where the game writes 13, and load_city does not read it - so it is
# not a format version whatever the data model calls it.  Writing what the game writes is the
# safe choice.
HEADER_TEMPLATE = bytes.fromhex(
    "000d" "43495459" + "00" * 16 +                     # word 13, name "CITY" padded
    "00" * 43 +                                          # reserved1
    "434954594d435250" +                                 # CITYMCRP
    "01" + "00" * 7 + "88" + "00" * 3 + "69f0" + "00" * 4 +
    "9fe5e400" "9ff26900" + "00" * 29)                   # reserved2, as the binary has it


def make_header(name):
    """The 128-byte Atari header with `name` in it."""
    h = bytearray(HEADER_TEMPLATE)
    h += b"\0" * (128 - len(h))
    del h[128:]
    h[2:22] = b"\0" * 20
    nm = name.encode("latin1", "replace")[:20]
    h[2:2 + len(nm)] = nm
    return bytes(h)


def to_atari(src, dst, name=None):
    d = open(src, "rb").read()
    if len(d) != MAC_SIZE:
        sys.exit(f"{src}: {len(d)} bytes - expected a {MAC_SIZE}-byte Mac data fork")
    name = name or os.path.splitext(os.path.basename(src))[0]
    open(dst, "wb").write(make_header(name) + d)
    print(f"  {src} -> {dst}  ({ATARI_SIZE} bytes, name {name!r})")


def to_mac(src, dst):
    d = load_any(src)
    open(dst, "wb").write(d[128:])
    print(f"  {src} -> {dst}  ({MAC_SIZE} bytes, header dropped)")
    print("  note: give it type/creator SCTY/SCTY in the Finder, or SimCity will not list it")


def fold(t):
    """tile id with the road traffic overlay folded onto its base orientation"""
    i = t & 0x3FF
    return 64 + ((i - 64) & 15) if 64 <= i <= 206 else i


def compare(a_path, b_path):
    A, B = load_any(a_path), load_any(b_path)
    def section(lo, hi):
        return sum(1 for i in range(lo, hi) if A[i] != B[i])
    print(f"  {os.path.basename(a_path)}  vs  {os.path.basename(b_path)}")
    print(f"    history block : {section(HIST, MISC)} of 2880 bytes differ")
    md = [i - MISC for i in range(MISC, MAP) if A[i] != B[i]]
    print(f"    scalar block  : {len(md)} of 240 bytes differ" + (f"  at {md}" if md else ""))
    MA = struct.unpack_from(">12000H", A, MAP)
    MB = struct.unpack_from(">12000H", B, MAP)
    raw = sum(1 for x, y in zip(MA, MB) if x != y)
    ids = sum(1 for x, y in zip(MA, MB) if (x & 0x3FF) != (y & 0x3FF))
    folded = sum(1 for x, y in zip(MA, MB) if fold(x) != fold(y))
    print(f"    map           : {raw} of 12000 tiles differ raw, {ids} by tile id, "
          f"{folded} once road traffic overlays are folded out")


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    cmd, a, b = sys.argv[1], sys.argv[2], sys.argv[3]
    name = None
    if "--name" in sys.argv:
        name = sys.argv[sys.argv.index("--name") + 1]
    if cmd == "to-atari":
        to_atari(a, b, name)
    elif cmd == "to-mac":
        to_mac(a, b)
    elif cmd == "compare":
        compare(a, b)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
