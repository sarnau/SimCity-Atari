#!/usr/bin/env python3
"""check_module_split.py - which functions does the original put in the same object
file as their caller, and does our source tree agree?

The assembler resolves a bsr itself, so a bsr proves caller and callee were compiled
together; a jsr goes through a relocated symbol and proves the opposite.  That makes
every call in SIMCITY.PRG a statement about module membership, and the reconstruction
can be checked against all of them at once.

Two kinds of disagreement are reported:

  SPLIT   the original has a bsr but our tree puts the two in different .c files.
          Our build emits a jsr - six bytes where the original has four - so every
          instruction after it in the caller shifts.

  MERGED  the original has a jsr but we have them in one file.  Our build emits the
          shorter bsr, with the same consequence.

Neither is visible in a per-function diff as anything but "everything after here is
wrong", which is why it is worth checking separately.
"""
import bisect, glob, json, os, re, struct, subprocess, sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ADDR = {f["name"]: int(f["addr"], 16)
        for f in json.load(open(os.path.join(REPO, "recon",
                                             "ghidra_export.json")))["functions"]}
SORTED = sorted(ADDR.values())
BY_ADDR = {v: k for k, v in ADDR.items()}
NAME_MAP = json.load(open(os.path.join(REPO, "recon", "name_map.json")))
REV = {v: k for k, v in NAME_MAP.items()}

DEF = re.compile(r'^[A-Za-z_][\w \*]*?\b([a-z_]\w+)\s*\(', re.M)


def module_of():
    """recon function name -> the .c file that defines it"""
    where = {}
    for path in sorted(glob.glob(os.path.join(REPO, "src", "*.c"))):
        stem = os.path.basename(path)[:-2]
        for m in DEF.finditer(open(path, errors="replace").read()):
            where.setdefault(m.group(1), stem)
    return where


def calls():
    """(caller, callee, 'bsr'|'jsr') for every direct call in the image"""
    prg = open(os.path.join(REPO, "simcity", "SIMCITY.PRG"), "rb").read()
    _, ts, _, _, _ = struct.unpack(">HIIII", prg[:18])
    open('/tmp/_cms.bin', 'wb').write(prg[0x1C:0x1C + ts])
    out = subprocess.run(['m68k-elf-objdump', '-D', '-b', 'binary', '-m', 'm68k',
                          '/tmp/_cms.bin'], capture_output=True, text=True).stdout
    for line in out.splitlines():
        m = re.match(r'^\s*([0-9a-f]+):.*\t(bsr|jsr)[wsl]?\s+0x([0-9a-f]+)', line)
        if not m:
            continue
        at = int(m.group(1), 16) + 0x30000
        tgt = int(m.group(3), 16) + (0x30000 if m.group(2) == 'jsr' else 0x30000)
        i = bisect.bisect_right(SORTED, at) - 1
        if i < 0:
            continue
        caller = BY_ADDR[SORTED[i]]
        callee = BY_ADDR.get(tgt)
        if callee:
            yield caller, callee, m.group(2)


def main():
    where = module_of()
    split, merged, seen = {}, {}, set()
    for caller, callee, kind in calls():
        if (caller, callee) in seen:
            continue
        seen.add((caller, callee))
        a = where.get(REV.get(caller, caller))
        b = where.get(REV.get(callee, callee))
        if a is None or b is None:
            continue
        if kind == 'bsr' and a != b:
            split.setdefault((a, b), []).append((caller, callee))
        elif kind == 'jsr' and a == b:
            merged.setdefault(a, []).append((caller, callee))

    print("SPLIT - the original compiles these together, our tree does not:")
    if not split:
        print("   (none)")
    for (a, b), pairs in sorted(split.items(), key=lambda kv: -len(kv[1])):
        print("   %-14s -> %-14s  %d call%s: %s"
              % (a, b, len(pairs), "" if len(pairs) == 1 else "s",
                 ", ".join("%s->%s" % p for p in pairs[:3])))
    print("\nMERGED - the original compiles these apart, our tree does not:")
    if not merged:
        print("   (none)")
    for a, pairs in sorted(merged.items(), key=lambda kv: -len(kv[1])):
        print("   %-14s  %d call%s: %s"
              % (a, len(pairs), "" if len(pairs) == 1 else "s",
                 ", ".join("%s->%s" % p for p in pairs[:3])))


if __name__ == "__main__":
    main()
