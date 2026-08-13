#!/usr/bin/env python3
"""check_prg.py - validate the GEMDOS .PRG container: header, segments, relocation table.

`make check`, verify_asm.py and check_codegen.py all inspect CODE.  None of them look at the
executable's structure, so a PRG can pass every one of them and still be unloadable - Hatari
rejecting ours with "Can not parse relocation table" is exactly that gap.

GEMDOS layout:
    28-byte header: magic 0x601A, text, data, bss, symtab sizes, reserved, prgflags, absflag
    TEXT | DATA | symbol table | relocation table
Relocation table: a longword giving the FIRST fixup offset (0 = no relocations at all), then one
byte per step - 0 ends the table, 1 advances 254 bytes without a fixup, any other value advances
by that amount (must be even) and marks a fixup.  Every fixup must land on an even offset inside
TEXT+DATA and its 4 bytes must fit.

  python3 recon/check_prg.py [file.prg ...]      (default: the linked build + the shipped original)
"""
import os, sys, struct

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), ".."))


def check(path):
    d = open(path, "rb").read()
    print("== %s (%d bytes) ==" % (os.path.relpath(path, ROOT), len(d)))
    if len(d) < 28:
        print("   FAIL: shorter than a header"); return False
    magic, tsz, dsz, bsz, ssz, res, flags, absf = struct.unpack(">HIIIIIIH", d[:28])
    print("   magic=%04x text=%d data=%d bss=%d sym=%d flags=%#x absflag=%d"
          % (magic, tsz, dsz, bsz, ssz, flags, absf))
    ok = True
    if magic != 0x601A:
        print("   FAIL: bad magic (expected 601a)"); ok = False
    need = 28 + tsz + dsz + ssz
    if need > len(d):
        print("   FAIL: header claims %d bytes of segments+symbols, file has %d" % (need, len(d)))
        return False
    if absf:
        print("   note: absflag set - no relocation expected")
    tail = len(d) - need
    print("   segments end at %d, %d bytes of relocation data follow" % (need, tail))
    if tail == 0:
        print("   FAIL: no relocation table at all (GEMDOS needs at least the 4-byte header)")
        return False
    first = struct.unpack(">I", d[need:need + 4])[0]
    if first == 0:
        print("   OK: relocation table empty (first offset 0 = nothing to relocate)")
        return ok
    limit = tsz + dsz
    pos, i, n, bad = first, need + 4, 1, 0
    if first % 2 or first + 4 > limit:
        print("   FAIL: first fixup offset %d is odd or outside TEXT+DATA (%d)" % (first, limit))
        ok = False
    while i < len(d):
        b = d[i]; i += 1
        if b == 0:
            break
        if b == 1:
            pos += 254
            continue
        if b % 2:
            print("   FAIL: odd advance %d at file offset %d (fixup %d)" % (b, i - 1, n))
            bad += 1
            if bad > 5: break
        pos += b
        n += 1
        if pos + 4 > limit:
            print("   FAIL: fixup %d at %d runs past TEXT+DATA (%d)" % (n, pos, limit))
            bad += 1
            if bad > 5: break
    else:
        print("   FAIL: relocation table not terminated before end of file")
        ok = False
    print("   fixups: %d, last at %d (limit %d), table consumed %d bytes"
          % (n, pos, limit, i - need))
    if i < len(d):
        print("   note: %d trailing bytes after the table" % (len(d) - i))
    return ok and bad == 0


def main():
    files = sys.argv[1:] or [os.path.join(ROOT, "build", "link", "c", "SIMCITY.PRG"),
                             os.path.join(ROOT, "simcity", "SIMCITY.PRG")]
    rc = 0
    for f in files:
        if not os.path.exists(f):
            print("== %s: missing ==" % f); continue
        if not check(f):
            rc = 1
        print()
    return rc


sys.exit(main())
