#!/usr/bin/env python3
"""find_asm_functions.py <scratch dir> <pf dump> - find original functions that
cannot have come from hcc, so the C reconstruction should stop chasing them.

Some instructions have no C construct that produces them under this compiler:

  btst / bset / bclr / bchg   hcc builds a bit mask with a shift and an or/and;
                              it never emits a bit instruction, least of all one
                              taking the bit number in a register
  trap                        the OS calls go through the gemdos/bios/xbios
                              dispatchers, never inline
  exg                         hcc swaps through a temporary

"dbf" and "dbra" are deliberately NOT in the list, though they look like the
most assembly-ish instructions in the program.  v121 lowers a struct assignment
into "lea dst,a0 / lea src,a1 / moveq #n-1,d0 / move.l (a1)+,(a0)+ / dbf d0"
- that is what recon/fix_dbf_copies.py exists to reproduce, and our own build
emits the loop eight times.  Listing dbf here mis-flagged draw_sprite, whose
only offence is copying an eight-byte rectangle, and lzss_decompress_init,
which fills the LZSS ring buffer with spaces.  ("swap" is out for the same
kind of reason: a 16-bit shift of a long can produce it.)

A low-scoring function containing any of these is hand-written assembly in the
original, and no amount of source-shape work in C will reach it.  ("swap" is
deliberately NOT in the list: a 16-bit shift of a long can produce it.)

A second, subtler marker needs no unusual instruction at all: a function with
NO stack frame that still reaches its arguments through sp.  hcc emits
"link a6,#0" for every function that has parameters, so this shape cannot come
out of the compiler - see frameless_with_params() below.

Prints each such function with the bytes it is costing, so the size of the
assembly share of the remaining gap is visible rather than assumed.
"""
import bisect, json, os, re, struct, subprocess, sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASM_ONLY = {'btst', 'bset', 'bclr', 'bchg', 'trap', 'exg',
            'rol', 'ror', 'roxl', 'roxr', 'tas', 'movep', 'cmpm'}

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


def frameless_with_params(lo, hi):
    """does this function reach its arguments through sp, with no frame at all?

    hcc always emits "link a6,#0" and addresses arguments off a6, and our top123
    drops that frame only when NOTHING references a6 - so a frame it drops had no
    parameters to re-base either.  Checked against the whole build: of 115
    frameless functions we compile, exactly zero read an argument off sp.  So this
    shape is out of reach, and every one in SIMCITY.PRG is hand-written: it is why
    rc_intersect keeps its variables in d0/d1/d2 and a0/a1 without saving them, and
    why in_map_bounds branches backwards into a neighbouring function's
    "clr.w d0 / rts".

    Note "lea 10(sp),sp" is a call's stack cleanup, not an argument reference; it
    matches the same displacement pattern and has to be excluded or every frameless
    function that calls anything is flagged.
    """
    body = IMG[lo - 0x30000:hi - 0x30000]
    if len(body) < 4 or (body[0] == 0x4e and body[1] == 0x56):
        return False                      # has a LINK: ordinary compiled code
    open('/tmp/_fa.bin', 'wb').write(body)
    out = subprocess.run(['m68k-elf-objdump', '-D', '-b', 'binary', '-m', 'm68k',
                          '/tmp/_fa.bin'], capture_output=True, text=True).stdout
    for line in out.splitlines():
        p = line.split('\t')
        if len(p) < 3:
            continue
        t = p[2].strip()
        if re.match(r'lea\s+%sp@\(\d+\),%sp', t):
            continue
        if re.search(r'%sp@\(\d+\)', t):
            return True
    return False


def main(pf):
    # the dump carries a header and a summary as well as its "PF <name> <score>"
    # rows, so take only the rows that are actually per-function scores
    rows, total, asm_bytes, hits = [l.split() for l in open(pf)], 0.0, 0.0, []
    for r in rows:
        if len(r) < 3 or r[0] != 'PF':
            continue
        try:
            name, score = r[1], float(r[2])
        except ValueError:
            continue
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
        if not found and frameless_with_params(a, SORTED[i]):
            found = {'frameless with sp-relative args'}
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
