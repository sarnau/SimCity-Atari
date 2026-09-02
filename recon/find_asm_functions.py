#!/usr/bin/env python3
"""find_asm_functions.py <scratch dir> <pf dump> - find original functions that
cannot have come from hcc, so the C reconstruction should stop chasing them.

Some instructions have no C construct that produces them under this compiler:

  btst / bset / bclr / bchg   hcc builds a bit mask with a shift and an or/and;
                              it never emits a bit instruction, least of all one
                              taking the bit number in a register
  dbf / dbra                  hcc counts loops with an explicit compare and branch
  trap                        the OS calls go through the gemdos/bios/xbios
                              dispatchers, never inline
  exg                         hcc swaps through a temporary

A low-scoring function containing any of these is hand-written assembly in the
original, and no amount of source-shape work in C will reach it.  ("swap" is
deliberately NOT in the list: a 16-bit shift of a long can produce it.)

Prints each such function with the bytes it is costing, so the size of the
assembly share of the remaining gap is visible rather than assumed.
"""
import bisect, json, os, re, struct, subprocess, sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASM_ONLY = {'btst', 'bset', 'bclr', 'bchg', 'dbf', 'dbra', 'trap', 'exg',
            'rol', 'ror', 'roxl', 'roxr', 'tas', 'movep'}

ADDR = {f["name"]: int(f["addr"], 16)
        for f in json.load(open(os.path.join(REPO, "recon",
                                             "ghidra_export.json")))["functions"]}
SORTED = sorted(ADDR.values())

prg = open(os.path.join(REPO, "simcity", "SIMCITY.PRG"), "rb").read()
_, TS, DS, _, _ = struct.unpack(">HIIII", prg[:18])
IMG = prg[0x1C:0x1C + TS + DS]


def mnemonics(lo, hi):
    open('/tmp/_fa.bin', 'wb').write(IMG[lo - 0x30000:hi - 0x30000])
    out = subprocess.run(['m68k-elf-objdump', '-D', '-b', 'binary', '-m', 'm68k',
                          '/tmp/_fa.bin'], capture_output=True, text=True).stdout
    return set(re.findall(r'\t([a-z][a-z0-9]*)\s', out))


def main(pf):
    rows, total, asm_bytes, hits = [l.split() for l in open(pf)], 0.0, 0.0, []
    for r in rows:
        name, score = r[1], float(r[2])
        a = ADDR.get(name)
        if a is None:
            continue
        i = bisect.bisect_right(SORTED, a)
        if i >= len(SORTED):
            continue
        size = SORTED[i] - a
        stake = size * (100 - score) / 100
        total += stake
        if score >= 90:
            continue
        found = mnemonics(a, SORTED[i]) & ASM_ONLY
        if found:
            hits.append((stake, name, size, score, sorted(found)))
            asm_bytes += stake
    hits.sort(reverse=True)
    print("%-26s %5s %5s %8s  %s" % ("function", "score", "size", "at stake",
                                     "instructions hcc cannot emit"))
    for stake, name, size, score, found in hits:
        print("%-26s %5.1f %5d %8.0f  %s" % (name, score, size, stake,
                                             ",".join(found)))
    print("\n%d functions, %.0f of %.0f unmatched bytes (%.0f%%) are assembly"
          % (len(hits), asm_bytes, total, 100 * asm_bytes / total if total else 0))


if __name__ == "__main__":
    main(sys.argv[2] if len(sys.argv) > 2 else sys.argv[1])
