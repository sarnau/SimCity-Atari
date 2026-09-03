#!/usr/bin/env python3
"""extract_lib.py <archive> <outdir> [member ...] - pull object modules out of a
Sozobon/DRI .A library.

The FFP routines the game uses are not reconstructed source: they are library
code, and the library is in the tree (tools/sozobon/LIB/LIBM.A).  Its members
fpcmp.o, fpconv.o, fpdiv.o, fpadd.o and fpmul.o hold exactly the ten fp_*
functions in SIMCITY.PRG, and their text sizes match the sum of those
functions' sizes to the byte.

The archive interleaves a small per-member header with the module's own DRI
object, so rather than decode the header this finds each object by its 0x601A
magic, validates the five size fields, and takes the member name from the text
just before it.
"""
import os, re, struct, sys

MAGIC = b'\x60\x1a'


def members(archive):
    """[(name, bytes)] for every object module in the archive"""
    lib = open(archive, 'rb').read()
    out = []
    for m in re.finditer(re.escape(MAGIC), lib):
        o = m.start()
        if o + 28 > len(lib):
            continue
        ts, ds, bs, ss = struct.unpack(">IIII", lib[o + 2:o + 18])
        # A DRI object ends with its RELOCATION table - one 16-bit entry per word of
        # text+data - unless the absflag at offset 26 says otherwise.  Cutting the member
        # short of it loses the only record of which fields the linker fills in, and then
        # comparing a member against the shipped binary counts every jmp/jsr target as a
        # mismatch: the archive holds zero there, the binary a real address.  That is
        # exactly three bytes per call, which is what made every GEM binding look wrong.
        absflag = struct.unpack(">H", lib[o + 26:o + 28])[0]
        end = o + 28 + ts + ds + ss + (0 if absflag else ts + ds)
        if not ts or end > len(lib) or max(ts, ds, ss) >= 0x4000:
            continue
        nm = re.findall(rb'([A-Za-z_0-9]{2,12}\.o)', lib[max(0, o - 40):o])
        out.append((nm[-1].decode() if nm else "obj%d" % o, lib[o:end]))
    return out


def symbols(obj):
    """defined text symbols of a DRI object, as [(name, offset)]"""
    ts, ds, bs, ss = struct.unpack(">IIII", obj[2:18])
    sym = obj[28 + ts + ds:28 + ts + ds + ss]
    out = []
    for i in range(0, len(sym) - 13, 14):
        e = sym[i:i + 14]
        typ, val = struct.unpack(">HI", e[8:14])
        if (typ & 0x8000) and (typ & 0x0200) and not (typ & 0x0800) and val < ts:
            out.append((e[:8].rstrip(b"\0").decode('latin1'), val))
    return sorted(out, key=lambda kv: kv[1])


def main():
    archive, outdir = sys.argv[1], sys.argv[2]
    want = set(sys.argv[3:])
    os.makedirs(outdir, exist_ok=True)
    n = 0
    for name, body in members(archive):
        if want and name not in want:
            continue
        dst = os.path.join(outdir, name[:-2].upper()[:8] + ".O")
        open(dst, 'wb').write(body)
        n += 1
        print("%-12s -> %-12s %5d bytes  %s"
              % (name, os.path.basename(dst), len(body),
                 " ".join("%s@%d" % s for s in symbols(body))))
    if want and n != len(want):
        sys.exit("wanted %d members, extracted %d" % (len(want), n))


if __name__ == "__main__":
    main()
