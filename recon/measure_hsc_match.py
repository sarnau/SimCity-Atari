#!/usr/bin/env python3
"""measure_c_match against the PRG directly (no Ghidra): same per-function
methodology as recon/measure_c_match.py, original bytes taken from SIMCITY.PRG
with the GEMDOS relocation chain applied (delta = 0x30000)."""
import struct, json, os, glob, sys

REPO = "/Users/sarnau/GitHub/SimCity Atari"
OBJS = sys.argv[1]
BASE = 0x30000

prg = open(REPO + "/simcity/SIMCITY.PRG", "rb").read()
magic, ts, ds, bs, ss = struct.unpack(">HIIII", prg[:18])
img = bytearray(prg[0x1C:0x1C + ts + ds])
# relocation chain follows text+data+symbols
r = 0x1C + ts + ds + ss
first = struct.unpack(">I", prg[r:r+4])[0]; r += 4
if first:
    off = first
    img[off:off+4] = struct.pack(">I", struct.unpack(">I", img[off:off+4])[0] + BASE)
    while r < len(prg):
        b = prg[r]; r += 1
        if b == 0: break
        if b == 1: off += 254; continue
        off += b
        img[off:off+4] = struct.pack(">I", struct.unpack(">I", img[off:off+4])[0] + BASE)

def orig(addr, n):
    o = addr - BASE
    return bytes(img[o:o+n])

addr = {f["name"]: int(f["addr"], 16) for f in json.load(open(REPO + "/recon/ghidra_export.json"))["functions"]}
_sorted_addrs = sorted(addr.values())
import bisect, difflib
def orig_size(a):
    i = bisect.bisect_right(_sorted_addrs, a)
    return (_sorted_addrs[i] - a) if i < len(_sorted_addrs) else 0
sys.path.insert(0, REPO + "/recon")
import mangle_syms, re
NAME_MAP = {}
if os.path.exists(REPO + "/recon/name_map.json"):
    NAME_MAP = json.load(open(REPO + "/recon/name_map.json"))
MMAP = mangle_syms.build_map()
# reverse: 8-char DRI symbol -> candidate full function names
REV = {}
for n in addr:
    REV.setdefault(('_' + MMAP.get(n, n))[:8], []).append(n)
for rn, en in NAME_MAP.items():
    if en in addr:
        REV.setdefault(('_' + MMAP.get(rn, rn))[:8], []).append(en)
# fuzzy fallback: same word multiset (catches renames like int_rjust_format)
_by_words = {}
for n in addr:
    _by_words.setdefault(frozenset(n.split('_')), []).append(n)

def defined_text(path):
    b = open(path, "rb").read()
    if len(b) < 28: return b"", {}, b""
    m2, t2, d2, b2, s2 = struct.unpack(">HIIII", b[:18])
    if m2 != 0x601a or 28 + t2 + d2 > len(b): return b"", {}, b""
    text = b[28:28 + t2]
    sym = b[28 + t2 + d2:28 + t2 + d2 + s2]
    reloc = b[28 + t2 + d2 + s2: 28 + t2 + d2 + s2 + t2]
    # mask[i] = True where byte i of text is part of a relocated field
    mask = bytearray(len(text))
    i = 0
    nw = len(reloc) // 2
    while i < nw:
        rw = struct.unpack(">H", reloc[2*i:2*i+2])[0]
        t = rw & 7
        if t == 5:                     # longword: this word + next are the field
            mask[2*i:2*i+4] = b"\x01\x01\x01\x01"
            i += 2
            continue
        if t in (1, 2, 3, 4, 6):       # word-sized fixup
            mask[2*i:2*i+2] = b"\x01\x01"
        i += 1
    funcs = {}
    for i in range(0, len(sym) - 13, 14):
        e = sym[i:i + 14]
        typ, val = struct.unpack(">HI", e[8:14])
        if (typ & 0x8000) and (typ & 0x0200) and not (typ & 0x0800) and val < t2:
            funcs.setdefault(e[:8].rstrip(b"\0").decode("latin1"), val)
    return text, funcs, bytes(mask)

tot = match = 0
per = []
for p in sorted(glob.glob(os.path.join(OBJS, "*.O"))):
    if os.path.basename(p).startswith("DATA"): continue
    text, funcs, mask = defined_text(p)
    items = sorted(funcs.items(), key=lambda kv: kv[1])
    src = None
    srcpath = p[:-2] + ".C"
    if os.path.exists(srcpath):
        src = open(srcpath, errors="replace").read()
    for k, (n, off) in enumerate(items):
        cands = REV.get(n, [])
        if not cands and src is not None:
            # recover the full recon identifier from the source, then fuzzy-match
            stem = n[1:]
            mm = re.findall(r'\b(%s\w*)\s*\(' % re.escape(stem), src)
            for full in set(mm):
                c2 = _by_words.get(frozenset(full.split('_')), [])
                if len(c2) == 1:
                    cands = c2; break
        if len(cands) > 1 and src is not None:
            cands = [c for c in cands
                     if re.search(r"\b%s\b" % re.escape(MMAP.get(c, c)), src)]
        if len(cands) != 1: continue
        g = cands[0]
        if g not in addr: continue
        end = items[k + 1][1] if k + 1 < len(items) else len(text)
        size = end - off
        if not (4 <= size <= 2000): continue
        osz = orig_size(addr[g])
        if osz and not (0.5 <= size / osz <= 2.0):
            continue                       # sizes wildly apart: distrust the name mapping
        o = orig(addr[g], max(size, osz) if osz else size)
        ours = text[off:off + size]
        mk = mask[off:off + size]
        pairs = [(x, y) for x, y, z in zip(ours, o, mk) if not z]
        if not pairs: continue
        m = sum(x == y for x, y in pairs)
        sim = difflib.SequenceMatcher(None, ours, o[:size]).ratio()
        tot += len(pairs); match += m; per.append((g, len(pairs), m / len(pairs), sim))
if not tot:
    print("no functions compared"); sys.exit(1)
per.sort(key=lambda x: -x[2])
sims = [x[3] for x in per]
print("functions compared : %d" % len(per))
print("bytes compared     : %d" % tot)
print("overall byte-match : %.1f%%  (strict, reloc-masked)" % (100 * match / tot))
print("mean similarity    : %.1f%%  (alignment-tolerant)" % (100 * sum(sims) / len(sims)))
print("100%% exact         : %d" % sum(r > 0.999 for _, _, r, _ in per))
print(">90%%               : %d" % sum(r > 0.9 for _, _, r, _ in per))
print(">80%%               : %d" % sum(r > 0.8 for _, _, r, _ in per))
print(">50%%               : %d" % sum(r > 0.5 for _, _, r, _ in per))
print("best: " + ", ".join("%s %.0f%%" % (n, 100 * r) for n, _, r, _ in per[:8]))
import os as _os
if _os.environ.get("DUMP_ALL"):
    for n, sz, r, sim in sorted(per):
        print("PF %-30s %5.1f %5.1f" % (n, 100*r, 100*sim))
