#!/usr/bin/env python3
"""check_codegen.py - detect semantic damage from a linkage-only refactor.

Moving a global (file -> function scope, or extern -> static) must not change what any function
DOES.  `make check` cannot see this: marking a K&R parameter declaration `static` compiles
silently but turns the parameter into a static local, so the function ignores its argument.

This disassembles every function out of the linked SIMCITY.PRG and records a normalized
instruction shape per function.  Normalization drops what a relocation legitimately changes
(absolute addresses, immediates, branch displacements) but KEEPS the addressing-mode structure -
so `move.w %fp@(8),%d0` (read a parameter) and `move.w 0x1234,%d0` (read a static) do not
compare equal, which is exactly the K&R-parameter corruption.

  python3 recon/check_codegen.py --save base.json     # before the refactor
  ... make the change, `make link` ...
  python3 recon/check_codegen.py --cmp  base.json     # after: reports changed functions

Needs a completed `make link` (reads build/link/c/SIMCITY.PRG + the LD map).
"""
import re, os, sys, json, struct, subprocess, tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mapcrash as M

OBJDUMP = os.environ.get("OBJDUMP", "m68k-elf-objdump")
PRG = M.PRG


def functions():
    """(object, symbol, start, end) for every text symbol in the link, in address order"""
    text = open(PRG, "rb").read()
    tsz = struct.unpack(">I", text[2:6])[0]
    out = []
    for oname, ooff, osize in M.ld_map():
        objfile = oname if oname.upper().endswith(".O") else oname + ".O"
        # collapse aliases (several names can share one offset) so a boundary is a real
        # code boundary, then take each function's extent to the NEXT DISTINCT offset
        byoff = {}
        for off, name in M.nm(objfile):
            byoff.setdefault(off, []).append(name)
        offs = sorted(byoff)
        for i, off in enumerate(offs):
            start = ooff + off
            end = ooff + (offs[i + 1] if i + 1 < len(offs) else osize)
            if 0 <= start < end <= tsz:
                # Key on POSITION, not name: a rename must not look like a changed function.
                # The names are carried alongside for reporting only.
                out.append((oname, "#%03d" % i, start, end, "/".join(sorted(byoff[off]))))
    return out


NORM = [
    (re.compile(r'0x[0-9a-f]+'), 'A'),           # absolute addresses / displacements
    (re.compile(r'#-?\d+'), '#I'),               # immediates
    (re.compile(r'\b-?\d+\b'), 'N'),             # bare numbers (displacements)
    (re.compile(r'\s+'), ' '),
]


def normalize(listing):
    """instruction shapes: mnemonic + addressing modes, with values masked out"""
    ops = []
    for l in listing.splitlines():
        m = re.match(r'\s*[0-9a-f]+:\s+(?:[0-9a-f]{2,4}\s)+\s*(.*)', l)
        if not m:
            continue
        t = m.group(1).split(';')[0].strip()
        if not t:
            continue
        for rx, rep in NORM:
            t = rx.sub(rep, t)
        ops.append(t.strip())
    return ops


def snapshot():
    data = open(PRG, "rb").read()
    body = data[28:]
    snap = {}
    with tempfile.TemporaryDirectory() as td:
        path = os.path.join(td, "f.bin")
        for oname, name, start, end, syms in functions():
            chunk = body[start:end]
            if not chunk or len(chunk) > 65536:
                continue
            open(path, "wb").write(chunk)
            r = subprocess.run([OBJDUMP, "-D", "-b", "binary", "-m", "m68k:68000", path],
                               capture_output=True, text=True)
            snap["%s:%s" % (oname, name)] = {"syms": syms, "ops": normalize(r.stdout)}
    return snap


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else "--save"
    target = sys.argv[2] if len(sys.argv) > 2 else "codegen.json"
    snap = snapshot()
    if mode == "--save":
        json.dump(snap, open(target, "w"))
        print("saved %d function shapes -> %s" % (len(snap), target))
        return 0
    base = json.load(open(target))
    changed, added, removed = [], [], []
    for k, v in snap.items():
        if k not in base:
            added.append(k)
        elif base[k]["ops"] != v["ops"]:
            changed.append(k)
    for k in base:
        if k not in snap:
            removed.append(k)
    print("functions compared: %d" % len(snap))
    print("  unchanged: %d" % (len(snap) - len(changed) - len(added)))
    print("  CHANGED  : %d" % len(changed))
    print("  added    : %d   removed: %d" % (len(added), len(removed)))
    for k in changed[:25]:
        b, a = base[k]["ops"], snap[k]["ops"]
        print("     (%s -> %s)" % (base[k]["syms"], snap[k]["syms"]))
        print("\n  == %s ==" % k)
        for i in range(min(len(b), len(a))):
            if b[i] != a[i]:
                print("     first diff at insn %d:\n       before: %s\n       after : %s" % (i, b[i], a[i]))
                break
        else:
            print("     length %d -> %d" % (len(b), len(a)))
    if changed:
        print("\nA linkage-only refactor should change NOTHING here.")
    return 1 if changed else 0


sys.exit(main())
