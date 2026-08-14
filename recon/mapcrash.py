#!/usr/bin/env python3
"""mapcrash.py - map a Hatari crash PC back to a function in the linked reconstruction.

The runtime-debugging loop (see tools/hatari/run.sh + docs/RUNNABLE-BUILD.md): run the linked
SIMCITY.PRG under Hatari, read the crash PC from the exception trace, and map it here to a
`module.c:function+offset` so the bug can be found in the source.

The linked binary's layout differs from the original, so a RAM PC maps through:
  RAM PC  -(load base)->  TEXT offset  -(LD map)->  object  -(NM)->  function+offset
GEMDOS loads the program at a fixed TPA base for this Hatari/TOS config; it is stable across
rebuilds (the program just extends from it), so LOAD_BASE is a constant - re-derive it with
--base if the config changes (find our TEXT's first reloc-free bytes in a RAM dump).

Usage:  python3 recon/mapcrash.py 0x24526 [0x6f7ee ...]   (after `make link`)
        python3 recon/mapcrash.py --base 0x12596 0x24526
"""
import os, re, sys, struct, subprocess

REPO = os.path.normpath(os.path.join(os.path.dirname(__file__), ".."))
DRIVE = os.path.join(REPO, "build", "link", "c")
CONOUT = os.path.join(REPO, "build", "link", "conout.txt")
PRG = os.path.join(DRIVE, "SIMCITY.PRG")
# The ST does NOT load a program at a fixed address - GEMDOS hands out whatever TPA is free,
# which varies per launch.  tools/hatari/run.sh derives the real base for each run from crt0's
# Mshrink (visible with --trace gemdos) and writes it to build/hatari/run/loadbase.txt; use that
# when present.  The constant is only a fallback for mapping an address from an unknown run.
_LB = os.path.join(REPO, "build", "hatari", "run", "loadbase.txt")
LOAD_BASE = (int(open(_LB).read().strip(), 16) if os.path.exists(_LB) else 0x12596)

def segments():
    d = open(PRG, "rb").read()
    _, tsz, dsz, bsz = struct.unpack(">HIII", d[:14])
    return tsz, dsz, bsz

def ld_map():
    """object -> (text_offset, size) from the Sozobon LD load map (`ld -m`)."""
    objs = []
    for line in open(CONOUT):
        m = re.match(r'(\S+)\s+T\s+([0-9a-f]+)\s+@([0-9a-f]+)', line.strip())
        if m:
            objs.append((m.group(1), int(m.group(3), 16), int(m.group(2), 16)))  # name, off, size
    objs.sort(key=lambda x: x[1])
    return objs

def nm(obj):
    """function -> offset within an object (via NM.TTP under stemu)."""
    r = subprocess.run([os.path.join(REPO, "tools/stemu/stemu"), "-d", DRIVE,
                        r"C:\SOZOBON\BIN\NM.TTP", obj], capture_output=True, text=True, cwd=DRIVE)
    syms = []
    for l in r.stdout.splitlines():
        p = l.split()                       # "_name  <off>  global text"  -> text symbol
        if len(p) >= 2 and p[-1] == "text":
            try: syms.append((int(p[1], 16), p[0]))
            except ValueError: pass
    return sorted(syms)

def map_pc(pc, base):
    tsz, dsz, bsz = segments()
    off = pc - base
    if off < 0:                    return "0x%05x: below load base (TOS/desktop, not our program)" % pc
    if off >= tsz + dsz + bsz:     return "0x%05x: PAST program end (heap/stack - a WILD JUMP through a bad pointer)" % pc
    if off >= tsz + dsz:           return "0x%05x: in BSS  (+0x%x) - executing data, wild jump" % (pc, off)
    if off >= tsz:                 return "0x%05x: in DATA (+0x%x) - executing data, wild jump" % (pc, off)
    # in TEXT -> find object, then function
    obj = next((o for o in ld_map() if o[1] <= off < o[1] + o[2]), None)
    if not obj:                    return "0x%05x: TEXT +0x%x (no object in LD map?)" % (pc, off)
    oname, ooff, osize = obj
    fname, foff = None, 0
    for soff, sname in nm(oname + ".O" if not oname.endswith(".O") else oname):
        if soff > off - ooff: break
        fname, foff = sname, soff
    where = "%s+0x%x" % (fname, (off - ooff) - foff) if fname else "?"
    return "0x%05x: TEXT +0x%x  ->  %-10s  %s" % (pc, off, oname, where)

def main():
    base = LOAD_BASE
    args = sys.argv[1:]
    if "--base" in args:
        i = args.index("--base"); base = int(args[i+1], 16); del args[i:i+2]
    if not args:
        sys.exit(__doc__)
    for a in args:
        print(map_pc(int(a, 16), base))

if __name__ == "__main__":
    main()
