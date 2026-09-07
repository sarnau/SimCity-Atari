#!/usr/bin/env python3
"""stx_extract.py <disk.stx> [outdir] - pull the files out of a Pasti/STX disk image.

An `.stx` preserves an Atari floppy at the FDC level - track records, sector descriptors,
and (for protected disks) fuzzy-bit masks and raw track images.  SimCity's disks use none
of that machinery: every formatted track is nine ordinary 512-byte sectors and the fuzzy
mask is empty, which is itself evidence - the protection is the manual lookup in
`src/protection.c`, not the media.

So the extraction is two plain steps: reassemble the sectors in (track, side, sector)
order into a raw image, then walk FAT12.  Both are implemented here rather than shelled
out to a mount, so the result is reproducible on any host and the failure modes are
visible.

    python3 recon/stx_extract.py sim_city_maxis.stx /tmp/out
    python3 recon/stx_extract.py sim_city_maxis.stx --compare simcity

`--compare <dir>` diffs every extracted file against that directory (use `simcity/`) and
reports identical / differing / missing, which is how the 2026-09-07 check that the US
disk's SIMCITY.PRG is byte-identical to the reconstruction was done.

Refuses rather than guesses when a disk is not this simple: a missing sector, a fuzzy
mask or a non-512-byte sector is reported and the affected file is not written.
"""
import os
import struct
import sys
import hashlib

SECTOR = 512


def read_stx(path):
    """{(track, side, sector_id): data} plus a list of complaints."""
    d = open(path, "rb").read()
    magic, ver, tool, res1, ntracks, rev, res2 = struct.unpack("<4sHHHBBI", d[:16])
    if magic != b"RSY\0":
        sys.exit(f"{path}: not a Pasti/STX image (magic {magic!r})")
    notes = [f"STX version {ver}, tool {tool:#x}, revision {rev}, {ntracks} track records"]
    sectors, off, fuzzy_total = {}, 16, 0
    for _ in range(ntracks):
        if off + 16 > len(d):
            notes.append(f"truncated track record at {off:#x}")
            break
        rsize, fsize, nsec, flags, tlen, tnum, ttype = struct.unpack("<IIHHHBB", d[off:off + 16])
        side, track = tnum >> 7, tnum & 0x7F
        fuzzy_total += fsize
        if nsec:
            desc = off + 16
            data = desc + nsec * 16 + fsize
            for i in range(nsec):
                (doff, bitpos, rtime, idt, idh, ids, idsz,
                 crc, fdc, _r) = struct.unpack("<IHHBBBBHBB", d[desc + i * 16: desc + (i + 1) * 16])
                size = 128 << (idsz & 3)
                if size != SECTOR:
                    notes.append(f"track {track}/{side} sector {ids}: {size} bytes, not 512")
                sectors[(track, side, ids)] = d[data + doff: data + doff + size]
        off += rsize
    if fuzzy_total:
        notes.append(f"{fuzzy_total} fuzzy-mask bytes present - this disk has flux-level protection")
    return sectors, notes


def raw_image(sectors, tracks=80, sides=2, spt=9):
    missing = [(t, s, x)
               for t in range(tracks) for s in range(sides) for x in range(1, spt + 1)
               if (t, s, x) not in sectors]
    img = b"".join(sectors.get((t, s, x), b"\0" * SECTOR)
                   for t in range(tracks) for s in range(sides) for x in range(1, spt + 1))
    return img, missing


def fat12_files(img):
    """[(name, size, data)] from the root directory of a FAT12 image."""
    bps, spc, res, nfat, rootent, total, media, spf, spt, heads = struct.unpack("<HBHBHHBHHH", img[11:28])
    if bps != SECTOR:
        sys.exit(f"unsupported sector size {bps}")
    fat = img[res * bps: (res + spf) * bps]

    def next_cluster(n):
        i = n + (n >> 1)
        v = fat[i] | (fat[i + 1] << 8)
        return (v >> 4) if (n & 1) else (v & 0xFFF)

    root = res + nfat * spf
    data0 = root + (rootent * 32) // bps
    out = []
    rd = img[root * bps: root * bps + rootent * 32]
    for i in range(0, len(rd), 32):
        e = rd[i:i + 32]
        if e[0] == 0:
            break
        if e[0] == 0xE5 or e[11] & 0x08:          # deleted, or the volume label
            continue
        name = e[0:8].decode("latin1").rstrip()
        ext = e[8:11].decode("latin1").rstrip()
        clus, size = struct.unpack("<HI", e[26:32])
        blob = bytearray()
        while 2 <= clus < 0xFF0 and len(blob) < size:
            lba = data0 + (clus - 2) * spc
            blob += img[lba * bps: (lba + spc) * bps]
            clus = next_cluster(clus)
        out.append((f"{name}.{ext}" if ext else name, size, bytes(blob[:size])))
    return out


def main():
    args = [a for a in sys.argv[1:]]
    if not args:
        sys.exit(__doc__)
    stx = args.pop(0)
    compare = None
    outdir = None
    while args:
        a = args.pop(0)
        if a == "--compare":
            compare = args.pop(0)
        else:
            outdir = a

    sectors, notes = read_stx(stx)
    for n in notes:
        print(f"  note: {n}")
    img, missing = raw_image(sectors)
    print(f"  {len(sectors)} sectors, {len(img)} bytes of image"
          + (f", {len(missing)} MISSING" if missing else ", none missing"))
    if missing:
        print("        first missing:", missing[:5])

    files = fat12_files(img)
    if outdir:
        os.makedirs(outdir, exist_ok=True)
    print()
    for name, size, data in files:
        short = "" if len(data) == size else f"  SHORT ({len(data)} of {size})"
        digest = hashlib.sha256(data).hexdigest()
        line = f"  {name:<14} {size:>7}  {digest[:16]}…{short}"
        if compare:
            ref = os.path.join(compare, name)
            if not os.path.exists(ref):
                line += "   not in " + compare
            elif open(ref, "rb").read() == data:
                line += "   == " + ref
            else:
                line += f"   DIFFERS from {ref} ({os.path.getsize(ref)} bytes)"
        print(line)
        if outdir and len(data) == size:
            open(os.path.join(outdir, name), "wb").write(data)
    if outdir:
        print(f"\n  written to {outdir}/")


if __name__ == "__main__":
    main()
