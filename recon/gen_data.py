#!/usr/bin/env python3
"""Extract the DATA + BSS segments from the live Ghidra program and emit C
definitions so the reconstruction links.

NOTE: this writes a single monolithic src/data.c.  The Sozobon LD used by the
runnable-build track (tools/stemu/link.sh) can't link an object that big, so
after regenerating you MUST run `python3 recon/split_data.py`, which carves the
oversized screen bitmaps out of src/data.c into their own files (title_screen.c,
scenario_select.c), leaving the tables in data.c (idempotent; it re-merges first).

 - BSS globals (0x6D926..0x8A038)  -> uninitialized definitions (linker zero-fills)
 - DATA globals (0x43B26..0x6D926) -> initialized definitions with values read from
   the binary (big-endian).  Numeric arrays/scalars and pointer arrays are handled
   here; artwork/RSC structs (SPRITE_FRAME / IMAGE_* / OBJECT trees / bitmaps) are a
   separate pass (see gen_data_art.py) and are listed but skipped.

Output: src/data_bss.c, src/data.c   (run from the repo root)
"""
import urllib.request, re, os, sys, json

B = "http://127.0.0.1:8089"
def get(ep): return urllib.request.urlopen(B + "/" + ep, timeout=120).read().decode()
def mem(a, n):
    d = json.loads(get("read_memory?address=0x%x&length=%d" % (a, n)))
    return d["data"]

def cstr_at(a):
    """C string literal if `a` points at a printable NUL-terminated string, else None."""
    blk = mem(a, 256)
    if 0 not in blk: return None
    s = blk[:blk.index(0)]
    if any(b < 9 or (13 < b < 32) or b > 126 for b in s): return None
    return '"' + bytes(s).decode('latin-1').replace('\\', '\\\\').replace('"', '\\"') + '"'

def fmt_bytes(name, raw, per=20):
    lines = ["unsigned char %s[%d] = {" % (name, len(raw))]
    for i in range(0, len(raw), per):
        lines.append("    " + ", ".join(str(b) for b in raw[i:i+per]) + ("," if i+per < len(raw) else ""))
    lines.append("};")
    return "\n".join(lines)

DATA = (0x43B26, 0x6D926)
BSS  = (0x6D926, 0x8A038)

ELEM = {"byte":1,"char":1,"undefined1":1,"undefined":1,
        "short":2,"ushort":2,"word":2,"undefined2":2,"BOOL":2,
        "long":4,"ulong":4,"dword":4,"undefined4":4,"uint":4,"int":4,
        "float":4,"void *":4,"code":4}
SIGNED = {"short","char","int","long"}

# ---- gather globals + functions (for pointer resolution) --------------------
globs = []   # (addr, name, type)
for l in get("list_globals?limit=20000").splitlines():
    m = re.search(r'(\w+)\s+@\s+([0-9a-fA-F]{1,8})\b.*\((.+)\)\s*$', l.strip())
    if m: globs.append((int(m.group(2),16), m.group(1), m.group(3).strip()))
funcs = {}
for l in get("list_functions?limit=8000").splitlines():
    m = re.match(r'(\w+) at ([0-9a-fA-F]+)', l.strip())
    if m: funcs[int(m.group(2),16)] = m.group(1)

# struct sizes (for sizing/symbol ranges)
struct_size = {}
def ssize(name):
    if name in struct_size: return struct_size[name]
    try:
        t = get("get_struct_layout?struct_name=%s" % name)
        m = re.search(r'Size:\s*(\d+)', t)
        struct_size[name] = int(m.group(1)) if m else 0
    except Exception:
        struct_size[name] = 0
    return struct_size[name]

def tsize(t):
    """byte size of a Ghidra type string, or None if unknown/complex."""
    t = t.strip()
    if t in ELEM: return ELEM[t]
    m = re.match(r'^(.+?)\s*\[(\d+)\]$', t)          # TYPE[N]
    if m:
        base, n = m.group(1).strip(), int(m.group(2))
        if base.endswith('*'): return n*4
        if base in ELEM: return n*ELEM[base]
        # nested array TYPE[a][b]
        mm = re.match(r'^(.+?)\s*\[(\d+)\]$', base)
        if mm and mm.group(1).strip() in ELEM: return n*int(mm.group(2))*ELEM[mm.group(1).strip()]
        s = ssize(base)
        return n*s if s else None
    if t.endswith('*'): return 4
    s = ssize(t)
    return s or None

# ---- capture the DATA-segment gaps (unsymbolised RSC strings / TEDINFO tables) so the
#      segment is byte-complete and pointers into it relink exactly ------------
def gsize(a, t):
    if t == "char[]":                               # measure the null-terminated string
        blk = mem(a, 256)
        return (blk.index(0) + 1) if 0 in blk else 256
    return tsize(t) or 1
gsizes = [(a, n, gsize(a, t)) for a, n, t in globs]
data_g = sorted([g for g in gsizes if DATA[0] <= g[0] < DATA[1]])
gap_out, gap_syms = [], []
cur = DATA[0]
for a, n, sz in data_g:
    if a > cur:
        gn = "data_gap_%05x" % cur
        raw = mem(cur, a - cur)
        gap_syms.append((cur, gn, a - cur))
        gap_out.append(fmt_bytes(gn, raw))
    cur = max(cur, a + sz)
if cur < DATA[1]:
    gn = "data_gap_%05x" % cur
    raw = mem(cur, DATA[1] - cur)
    gap_syms.append((cur, gn, DATA[1] - cur))
    gap_out.append(fmt_bytes(gn, raw))

# full symbol table (globals + gap fillers + functions) for pointer resolution
syms = sorted([(a, n, sz) for a, n, sz in gsizes]
              + gap_syms + [(a, n, 1) for a, n in funcs.items()])
addrs = [s[0] for s in syms]
import bisect
# K&R (Sozobon): arrays/functions decay to an rvalue pointer, so `&name` is invalid
# ("not lvalue") - reference them bare; only scalars/structs take `&`.
DECAY = ({n for a, n, t in globs if '[' in t or t == "TerminatedCString"}
         | set(funcs.values()) | {n for a, n, sz in gap_syms})
def resolve(v):
    if v == 0: return "0"
    i = bisect.bisect_right(addrs, v) - 1
    if i < 0: return "(void*)0x%x" % v
    a,n,sz = syms[i]
    off = v - a
    amp = "" if n in DECAY else "&"
    if off == 0: return "%s%s" % (amp, n)
    if off < max(sz, 4):            # inside the symbol -> base + offset (relink-safe)
        return "((char*)%s%s + %d)" % (amp, n, off)
    return "(void*)0x%x" % v

def rd_elems(a, base, count):
    """read `count` elements of scalar type `base` -> list of C literals."""
    esz = ELEM[base]
    raw = mem(a, count*esz)
    out = []
    for i in range(count):
        chunk = raw[i*esz:(i+1)*esz]
        v = 0
        for b in chunk: v = (v<<8) | b
        if base in SIGNED and v >= (1 << (esz*8-1)): v -= (1 << (esz*8))
        out.append(str(v))
    return out

def fmt_array(name, base, dimstr, count, vals, per=16):
    lines = ["%s %s%s = {" % (base, name, dimstr)]
    for i in range(0, count, per):
        lines.append("    " + ", ".join(vals[i:i+per]) + ("," if i+per < count else ""))
    lines.append("};")
    return "\n".join(lines)

bss_out, data_out, skipped = [], [], []
ARR = re.compile(r'^(.+?)\s*\[(\d+)\]$')

def parse_array(t):
    """`short[15][13]` -> ('short', [15,13]); scalar -> (t, [])."""
    dims = []
    while True:
        m = ARR.match(t)
        if not m: break
        dims.insert(0, int(m.group(2)))
        t = m.group(1).strip()
    return t, dims

for a, n, t in sorted(globs):
    seg = "BSS" if BSS[0] <= a < BSS[1] else ("DATA" if DATA[0] <= a < DATA[1] else None)
    if seg is None:
        continue
    # skip the crt0/libc bookkeeping symbols (provided by dLibs)
    if n in ("_errno","_argc","_argv","_base","etext","edata","_end_","_break","traprtn","environ"):
        continue
    if seg == "BSS":
        base, dims = parse_array(t)
        dimstr = "".join("[%d]" % d for d in dims)
        bss_out.append("%s %s%s;" % (base, n, dimstr))
        continue
    # ---- DATA ----
    base, dims = parse_array(t)
    m = bool(dims)
    dimstr = "".join("[%d]" % d for d in dims)
    count = 1
    for d in dims: count *= d
    # pointer array / pointer
    if base.endswith('*') or (not m and t.endswith('*')):
        raw = mem(a, count*4)
        ptrs = []
        for i in range(count):
            v = 0
            for b in raw[i*4:(i+1)*4]: v = (v<<8)|b
            ptrs.append(v)
        # char* tables that point at constant strings -> inline the literals
        if base.replace(' ', '') == 'char*':
            lits = [('0' if v == 0 else cstr_at(v)) for v in ptrs]
            if all(x is not None for x in lits):
                if m:
                    data_out.append("%s %s%s = { %s };" % (base, n, dimstr, ", ".join(lits)))
                else:
                    data_out.append("%s %s = %s;" % (t, n, lits[0]))
                continue
        vals = [resolve(v) for v in ptrs]
        if base.replace(' ', '') == 'void*':          # K&R needs the explicit void* cast
            vals = [v if (v == '0' or v.startswith('(void*)')) else '(void*)' + v for v in vals]
        if m:
            data_out.append("%s %s%s = { %s };" % (base, n, dimstr, ", ".join(vals)))
        else:
            data_out.append("%s %s = %s;" % (t, n, vals[0]))
        continue
    # numeric scalar / array
    if base in ELEM and base not in ("void *","code","float"):
        vals = rd_elems(a, base, count)
        if n.endswith("_pixels") and base in ("ushort", "short", "word"):
            vals = ["0x%04x" % (int(v) & 0xffff) for v in vals]   # bitmap data reads better in hex
        if m:
            data_out.append(fmt_array(n, base, dimstr, count, vals))
        else:
            data_out.append("%s %s = %s;" % (base, n, vals[0]))
        continue
    # everything else (structs, float, nested arrays, bitmaps-as-struct) -> defer
    skipped.append((a, n, t))

os.makedirs("src", exist_ok=True)
hdr = '/* %s - auto-generated by recon/gen_data.py from the DATA/BSS segments. */\n#include "../include/simcity.h"\n\n'
# data.c pointer tables index into the gap fillers (defined in data_gaps.c) - declare them
gap_ext = ("/* cross-file: the DATA-segment gap fillers live in data_gaps.c */\n"
           + "\n".join("extern unsigned char %s[%d];" % (n, sz) for _, n, sz in gap_syms) + "\n\n")
open("src/data_bss.c","w").write(hdr % "data_bss.c: zero-initialised (BSS) globals" + "\n".join(bss_out) + "\n")
open("src/data.c","w").write(hdr % "data.c: initialised (DATA) globals - numeric tables + pointer tables"
                             + gap_ext + "\n\n".join(data_out) + "\n")
open("src/data_gaps.c","w").write(
    '/* data_gaps.c: the unsymbolised DATA-segment regions (RSC string pool, TEDINFO/TEDINFO\n'
    '   tables, alignment padding) that pointers index into - captured verbatim so the DATA\n'
    '   segment is byte-complete and those pointers relink exactly.  gen_data.py. */\n'
    '#include "../include/simcity.h"\n\n' + "\n\n".join(gap_out) + "\n")

# shared symbol manifest so gen_data_art.py resolves pointers against the SAME table
import json as _json
_json.dump([[a, n, sz] for a, n, sz in syms], open("recon/data_symbols.json","w"))

print("BSS defs: %d  |  DATA defs: %d  |  gap fillers: %d (%d bytes)  |  deferred: %d"
      % (len(bss_out), len(data_out), len(gap_syms), sum(g[2] for g in gap_syms), len(skipped)))
from collections import Counter
c = Counter(re.sub(r'\[\d+\]','[]',t) for a,n,t in skipped)
print("deferred by type:")
for k,v in sorted(c.items(), key=lambda x:-x[1]): print("   %-24s %d" % (k, v))
open("recon/data_deferred.txt","w").write("\n".join("0x%05x %s %s"%(a,n,t) for a,n,t in sorted(skipped))+"\n")
