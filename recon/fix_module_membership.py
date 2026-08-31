#!/usr/bin/env python3
"""fix_module_membership.py - move functions to the module the ORIGINAL had.

The original's source-file partition is recoverable from the binary: the
assembler turned same-file calls into bsr and cross-file calls into jsr, so
every bsr edge proves its endpoints (and everything between them, files being
contiguous) shared a file.  Merging bsr intervals - and segments that share a
boundary function - yields the original file segments.

Each segment is owned by the recon module holding most of its functions; every
mapped function sitting in a different module is moved (whole block: attached
comment + K&R definition through the closing brace) into the owner file.
Unmapped functions and all non-function content stay where they are.  Run
recon/reorder_functions.py afterwards to restore address order inside files.

Usage: python3 recon/fix_module_membership.py <full.asm> [--apply]
"""
import json, re, sys, glob, os, bisect
from collections import Counter

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
APPLY = "--apply" in sys.argv
ASM = sys.argv[1]

addr = {f["name"]: int(f["addr"], 16)
        for f in json.load(open(REPO + "/recon/ghidra_export.json"))["functions"]}
NAME_MAP = {}
if os.path.exists(REPO + "/recon/name_map.json"):
    NAME_MAP = json.load(open(REPO + "/recon/name_map.json"))
by_words = {}
for n in addr: by_words.setdefault(frozenset(n.split('_')), []).append(n)
def resolve(name):
    if name in addr: return addr[name]
    if name in NAME_MAP and NAME_MAP[name] in addr: return addr[NAME_MAP[name]]
    c = by_words.get(frozenset(name.split('_')), [])
    return addr[c[0]] if len(c) == 1 else None

# game C spans 0x30100 (right after crt0 + trap dispatchers) to the GEM lib
# tail; the asm/dLibs clusters inside never appear in src/*.c so they cannot
# move, and bsr evidence never bridges across them.
C_LO, C_HI = 0x30100, 0x43122
fnaddrs = sorted(a for a in addr.values() if C_LO <= a < C_HI)

# ---- original file segments from bsr edges --------------------------------
edges = []
for l in open(ASM):
    parts = l.split('\t')
    try: a = int(parts[0].strip().rstrip(':'), 16)
    except (ValueError, IndexError): continue
    if not (C_LO <= a < C_HI): continue
    m = re.match(r'bsr[sw] 0x([0-9a-f]+)', parts[-1])
    if m:
        t = int(m.group(1), 16)
        if C_LO <= t < C_HI:
            edges.append((min(a, t), max(a, t)))
edges.sort()
segs = []
for lo, hi in edges:
    if segs and lo <= segs[-1][1]:
        segs[-1][1] = max(segs[-1][1], hi)
    else:
        segs.append([lo, hi])
# snap to owning-function spans, then merge segments sharing a boundary function
def fn_of(a):
    return fnaddrs[bisect.bisect_right(fnaddrs, a) - 1]
spans = [[fn_of(lo), fn_of(hi)] for lo, hi in segs]
merged = []
for lo, hi in spans:
    if merged and lo <= merged[-1][1]:
        merged[-1][1] = max(merged[-1][1], hi)
    else:
        merged.append([lo, hi])
def seg_of(a):
    for k, (lo, hi) in enumerate(merged):
        if lo <= a <= hi: return k
    return None

# ---- current placement ----------------------------------------------------
DEF_RE = re.compile(r'^(?:static\s+)?[A-Za-z_]\w*[\s\*]*\**\s*(\w+)\(([\w\s,]*)\)\s*$')
DECL_RE = re.compile(r'^\s*(?:register\s+)?[A-Za-z_][\w\s,\*\[\]]*;\s*(?:/\*.*)?$')

def parse_blocks(lines):
    blocks, cur = [], []
    i = 0
    while i < len(lines):
        m = DEF_RE.match(lines[i])
        isdef = False
        if m and not lines[i].rstrip().endswith(';'):
            j = i + 1
            while j < len(lines) and j - i < 14:
                if lines[j].strip() == '{': isdef = True; break
                if not DECL_RE.match(lines[j]): break
                j += 1
        if not isdef:
            cur.append(lines[i]); i += 1; continue
        pre = []
        while cur and cur[-1].lstrip().startswith(('*', '/*', '*/')):
            pre.insert(0, cur.pop())
        blocks.append(('pin', None, cur)); cur = []
        k = i
        while k < len(lines) and lines[k].rstrip() != '}':
            k += 1
        static = lines[i].lstrip().startswith('static')
        blocks.append(('fn', m.group(1), pre + lines[i:k+1], static))
        i = k + 1
    blocks.append(('pin', None, cur))
    return blocks

modules = {}
for p in sorted(glob.glob(REPO + "/src/*.c")):
    mod = os.path.basename(p)[:-2]
    if mod.startswith("data"): continue
    modules[mod] = parse_blocks(open(p).read().split("\n"))

# segment -> owner module by majority of its functions' current homes
seg_homes = {}
for mod, blocks in modules.items():
    for b in blocks:
        if b[0] != 'fn': continue
        a = resolve(b[1])
        if a is None: continue
        s = seg_of(a)
        if s is not None:
            seg_homes.setdefault(s, Counter())[mod] += 1
owner = {s: c.most_common(1)[0][0] for s, c in seg_homes.items()}

# ---- moves ----------------------------------------------------------------
moves = []           # (fname, from_mod, to_mod, block)
for mod, blocks in modules.items():
    for b in blocks:
        if b[0] != 'fn': continue
        a = resolve(b[1])
        if a is None: continue
        s = seg_of(a)
        if s is None or owner.get(s) is None: continue
        if owner[s] != mod:
            if b[3]:
                print("SKIP static %-24s %s -> %s" % (b[1], mod, owner[s]))
                continue
            moves.append((b[1], mod, owner[s], b))

print("segments: %d   owned: %d   moves: %d" % (len(merged), len(owner), len(moves)))
for fname, src, dst, _ in sorted(moves, key=lambda x: (x[1], x[2])):
    print("  MOVE %-26s %-14s -> %s" % (fname, src, dst))

if APPLY:
    moved_names = {m[0] for m in moves}
    for mod, blocks in modules.items():
        out = []
        for b in blocks:
            if b[0] == 'fn' and b[1] in moved_names and any(
                    m[0] == b[1] and m[1] == mod for m in moves):
                continue
            out.extend(b[2])
        add = [b for f, s, d, b in moves if d == mod]
        for b in add:
            out.append("")
            out.extend(b[2])
        open(os.path.join(REPO, "src", mod + ".c"), "w").write("\n".join(out))
    print("applied; now run recon/reorder_functions.py --apply")
