#!/usr/bin/env python3
"""map_functions.py - resolve the recon functions that name matching misses.

Within each module the function definitions sit in original address order
(recon/reorder_functions.py), so any run of name-unresolvable symbols between
two resolved neighbours must correspond, one-for-one and in order, to the
unclaimed export functions in that address interval.  Pairs are accepted when
the counts agree and each pair passes a size-ratio sanity check.

Writes recon/name_map.json  {recon_source_name: export_name}, which
measure_hsc_match / annotate_registers / hillclimb_registers consult after
exact and word-multiset matching.

Usage: python3 recon/map_functions.py <compiled_tree>  (e.g. build of *.O + *.C)
"""
import json, struct, glob, re, sys, os, bisect

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, REPO + "/recon")
import mangle_syms

TREE = sys.argv[1]
ADDR = {f["name"]: int(f["addr"], 16)
        for f in json.load(open(REPO + "/recon/ghidra_export.json"))["functions"]}
SORTED = sorted(ADDR.values())
def osize(a):
    i = bisect.bisect_right(SORTED, a)
    return SORTED[i] - a if i < len(SORTED) else 0

# exports implemented in hand-asm (src/asm/*.s) or belonging to other-module
# asm (traffic.s, zones.s, tiles.s next to the C sources) can never match a C
# module's symbols - exclude them from the unclaimed pool.
import glob as _g
ASM_NAMES = set()
for ap in _g.glob(REPO + "/src/asm/*.s") + _g.glob(REPO + "/src/*.s"):
    for mm in re.finditer(r'\.globl?\s+_?(\w+)', open(ap, errors="replace").read()):
        ASM_NAMES.add(mm.group(1))
LIBC_NAMES = {"toupper", "tolower", "atol", "atoi", "strnicmp", "stricmp"}

MMAP = mangle_syms.build_map()
REV = {}
for n in ADDR: REV.setdefault(('_' + MMAP.get(n, n))[:8], []).append(n)
BW = {}
for n in ADDR: BW.setdefault(frozenset(n.split('_')), []).append(n)

DEF_RE = re.compile(r'^(?:static\s+)?[A-Za-z_]\w*[\s\*]*\**\s*(\w+)\(([\w\s,]*)\)\s*$', re.M)
def source_name(sym, src):
    """recover the full source identifier whose mangled 8-char form is `sym`,
    looking only at function DEFINITION sites"""
    hits = set()
    for m in DEF_RE.finditer(src):
        full = m.group(1)
        if ('_' + MMAP.get(full, full))[:8] == sym:
            hits.add(full)
    return hits.pop() if len(hits) == 1 else None

claimed = set()
mods = []            # (mod, [(off, sym, size, resolved_export_or_None, src_name)])
for p in sorted(glob.glob(TREE + '/*.O')):
    mod = os.path.basename(p)[:-2]
    if mod.startswith('DATA') or mod == 'OSBIND':
        continue     # data objects; OSBIND is a recon-only shim module
    b = open(p, 'rb').read()
    m2, t2, d2, b2, s2 = struct.unpack(">HIIII", b[:18])
    sym = b[28+t2+d2:28+t2+d2+s2]
    src = open(p[:-2] + ".C", errors="replace").read()
    defs = []
    for i in range(0, len(sym) - 13, 14):
        e = sym[i:i+14]
        typ, val = struct.unpack(">HI", e[8:14])
        if (typ & 0x8000) and (typ & 0x0200) and not (typ & 0x0800) and val < t2:
            defs.append((val, e[:8].rstrip(b"\0").decode()))
    defs.sort()
    rows = []
    for k, (off, nm) in enumerate(defs):
        end = defs[k+1][0] if k+1 < len(defs) else t2
        cands = REV.get(nm, [])
        if not cands:
            sn = source_name(nm, src)
            if sn:
                c2 = BW.get(frozenset(sn.split('_')), [])
                if len(c2) == 1: cands = c2
        if len(cands) > 1:
            cands = [c for c in cands if re.search(r'\b%s\b' % re.escape(MMAP.get(c, c)), src)]
        res = cands[0] if len(cands) == 1 else None
        if res: claimed.add(res)
        rows.append([off, nm, end - off, res, source_name(nm, src)])
    mods.append((mod, rows))

unclaimed = sorted((a, n) for n, a in ADDR.items()
                   if n not in claimed and n not in ASM_NAMES and n not in LIBC_NAMES)

name_map = {}
report = []
for mod, rows in mods:
    n = len(rows)
    for i, row in enumerate(rows):
        if row[3] is not None: continue
        # bounding addresses from nearest resolved neighbours
        lo = next((ADDR[rows[j][3]] + rows[j][2] for j in range(i-1, -1, -1) if rows[j][3]), None)
        hi = next((ADDR[rows[j][3]] for j in range(i+1, n) if rows[j][3]), None)
        if lo is None or hi is None: continue
        # unresolved run [i0, i1) containing i
        i0 = i
        while i0 > 0 and rows[i0-1][3] is None: i0 -= 1
        i1 = i
        while i1 < n and rows[i1][3] is None: i1 += 1
        run = rows[i0:i1]
        gap = [(a, nm) for a, nm in unclaimed if lo <= a < hi]
        if len(gap) != len(run): continue
        for (a, exp), r in zip(gap, run):
            sz, osz = r[2], osize(a)
            if osz and not (0.4 <= sz / osz <= 2.5):
                report.append(("REJECT size", mod, r[4] or r[1], exp, sz, osz))
                continue
            if r[4] is None:
                report.append(("no source name", mod, r[1], exp, sz, osz))
                continue
            name_map[r[4]] = exp
            report.append(("MAP", mod, r[4], exp, sz, osz))

for r in report:
    print("%-16s %-10s %-28s -> %-28s (%d vs %d)" % r)
out = REPO + "/recon/name_map.json"
json.dump(dict(sorted(name_map.items())), open(out, "w"), indent=1)
print("\n%d mappings written to %s" % (len(name_map), out))
