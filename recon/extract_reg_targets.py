#!/usr/bin/env python3
"""Per original function: the movem save mask and the prologue's param->register
loads.  Emits JSON: {func: {"link": N, "dregs": [...], "aregs": [...],
"loads": [[size, a6off, reg], ...]}}"""
import json, re, bisect, sys

REPO = "/Users/sarnau/GitHub/SimCity Atari"
asm = open(sys.argv[1]).read().splitlines()
lines = []
for l in asm:
    m = re.match(r'^\s+([0-9a-f]+):\t', l)
    if m: lines.append((int(m.group(1), 16), l))
addrs = [a for a, _ in lines]

fs = json.load(open(REPO + "/recon/ghidra_export.json"))["functions"]
out = {}
for f in fs:
    a = int(f["addr"], 16)
    i = bisect.bisect_left(addrs, a)
    if i >= len(lines) or addrs[i] != a: continue
    body = [l for _, l in lines[i:i+14]]
    rec = {"link": None, "dregs": [], "aregs": [], "loads": []}
    j = 0
    if j < len(body) and "linkw %fp" in body[j]:
        m = re.search(r'linkw %fp,#(-?\d+)', body[j])
        rec["link"] = int(m.group(1)); j += 1
    if j < len(body):
        m = re.search(r'moveml (.+),%sp@-', body[j])
        if m:
            # parse mask list like %d3-%d5/%a3-%a4 or %d3/%d5
            for part in m.group(1).split('/'):
                mm = re.match(r'%([da])(\d)(?:-%([da])(\d))?$', part.strip())
                if not mm: continue
                k, lo, k2, hi = mm.group(1), int(mm.group(2)), mm.group(3), mm.group(4)
                hi = int(hi) if hi else lo
                for r in range(lo, hi + 1):
                    (rec["dregs"] if k == 'd' else rec["aregs"]).append(r)
            j += 1
    # subsequent param loads: move.[wl] N(fp) -> dX/aX  (N>=8)
    while j < len(body):
        m = re.search(r'\tmove(?:a)?([wl]) %fp@\((\d+)\),%([da])(\d)$', body[j])
        if not m: break
        sz, off, kind, reg = m.group(1), int(m.group(2)), m.group(3), int(m.group(4))
        if off < 8: break
        rec["loads"].append([sz, off, kind + m.group(4)])
        j += 1
    out[f["name"]] = rec
json.dump(out, open(sys.argv[2], "w"), indent=0)
print(len(out), "functions analyzed")
import collections
c = collections.Counter()
for n, r in out.items():
    c[(len(r["dregs"]), len(r["aregs"]))] += 1
print("top (nD,nA) combos:", c.most_common(8))
print("with param loads:", sum(1 for r in out.values() if r["loads"]))
