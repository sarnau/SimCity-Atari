#!/usr/bin/env python3
"""Phase 2 of the DATA-segment extraction: the artwork / RSC struct globals that
gen_data.py deferred (SPRITE_FRAME, IMAGE_DRAW_PARAM/USERBLK, MFDB, OBJECT trees,
TILE_IMG, strings, FFP float tables, and assorted one-off structs).

Emits recursive positional initializers, resolving pointer fields to their target
symbols and FFP floats to decimals.  Output: src/data_art.c  (run from repo root).
"""
import urllib.request, re, os, json, bisect

B = "http://127.0.0.1:8089"
def get(ep): return urllib.request.urlopen(B + "/" + ep, timeout=120).read().decode()
def mem(a, n): return json.loads(get("read_memory?address=0x%x&length=%d" % (a, n)))["data"]

def cstr_at(a):
    """C string literal if `a` points at a printable NUL-terminated string, else None."""
    blk = mem(a, 256)
    if 0 not in blk: return None
    s = blk[:blk.index(0)]
    if any(b < 9 or (13 < b < 32) or b > 126 for b in s): return None
    return '"' + bytes(s).decode('latin-1').replace('\\', '\\\\').replace('"', '\\"') + '"'

ELEM = {"byte":1,"char":1,"undefined1":1,"undefined":1,
        "short":2,"ushort":2,"word":2,"undefined2":2,
        "long":4,"ulong":4,"dword":4,"undefined4":4,"uint":4,"int":4,
        "float":4,"void *":4,"code":4}
SIGNED = {"short","char","int","long"}

# ---- symbol table (globals + functions) for pointer resolution -------------
globs, funcs = [], {}
for l in get("list_globals?limit=20000").splitlines():
    m = re.search(r'(\w+)\s+@\s+([0-9a-fA-F]{1,8})\b.*\((.+)\)\s*$', l.strip())
    if m: globs.append((int(m.group(2),16), m.group(1), m.group(3).strip()))
for l in get("list_functions?limit=8000").splitlines():
    m = re.match(r'(\w+) at ([0-9a-fA-F]+)', l.strip())
    if m: funcs[int(m.group(2),16)] = m.group(1)

enums = set(re.findall(r'typedef enum \{[^}]*\}\s*(\w+)\s*;', open("include/simcity_types.h").read()))
_slay = {}
def layout(name):
    """(size, fields) for a struct, or None if `name` is not a struct (e.g. an enum)."""
    if name in _slay: return _slay[name]
    t = get("get_struct_layout?struct_name=%s" % name)
    m = re.search(r'Size:\s*(\d+)', t)
    if not m:
        _slay[name] = None; return None
    fields = []
    for ln in t.splitlines():
        mm = re.match(r'\s*(\d+)\s*\|\s*(\d+)\s*\|\s*(.+?)\s*\|\s*(\w+)\s*$', ln)
        if mm: fields.append((int(mm.group(1)), int(mm.group(2)), mm.group(3).strip(), mm.group(4)))
    _slay[name] = (int(m.group(1)), fields); return _slay[name]

def tsize(t):
    t = t.strip()
    if t in ELEM: return ELEM[t]
    if t in enums: return 2
    if t.endswith('*'): return 4
    m = re.match(r'^(.+?)\s*\[(\d+)\]$', t)
    if m: return int(m.group(2)) * tsize(m.group(1).strip())
    L = layout(t)
    return L[0] if L else 2          # unknown named type -> assume a 2-byte enum

# shared symbol table (globals + gap fillers + functions) written by gen_data.py -
# run gen_data.py FIRST so the gap-filled manifest exists.
syms = sorted((a, n, sz) for a, n, sz in json.load(open("recon/data_symbols.json")))
addrs = [s[0] for s in syms]
# K&R (Sozobon): arrays and functions decay to an rvalue pointer, so `&name` is invalid
# ("not lvalue") - reference them bare; only scalars/structs take `&`.
DECAY = ({n for a, n, t in globs if '[' in t or t == "TerminatedCString"}
         | set(funcs.values())
         | {n for a, n, sz in syms if n.startswith("data_gap_")})
def resolve(v):
    if v == 0: return "0"
    i = bisect.bisect_right(addrs, v) - 1
    if i < 0: return "(void*)0x%x" % v
    a,n,sz = syms[i]; off = v - a
    amp = "" if n in DECAY else "&"
    if off == 0: return "%s%s" % (amp, n)
    if off < max(sz, 4): return "((char*)%s%s + %d)" % (amp, n, off)
    return "(void*)0x%x" % v

def rdint(chunk, signed):
    v = 0
    for b in chunk: v = (v<<8)|b
    if signed and v >= (1 << (len(chunk)*8-1)): v -= (1 << (len(chunk)*8))
    return v

def ffp(chunk):                       # Motorola FFP long -> decimal
    w = rdint(chunk, False)
    if w == 0: return "0.0"
    mant = (w >> 8) & 0xFFFFFF
    exp  = (w & 0x7F) - 64
    sign = -1 if (w & 0x80) else 1
    return "%g" % (sign * (mant / float(1<<24)) * (2.0 ** exp))

def sval(a, t):
    """recursive positional initializer for `t` at address a."""
    t = t.strip()
    m = re.match(r'^(.+?)\s*\[(\d+)\]$', t)          # array
    if m:
        base, n = m.group(1).strip(), int(m.group(2))
        esz = tsize(base)
        return "{ " + ", ".join(sval(a + i*esz, base) for i in range(n)) + " }"
    if t.replace(' ', '') == 'char*':                # char* -> inline the constant string
        v = rdint(mem(a,4), False)
        if v == 0: return "0"
        lit = cstr_at(v)
        return lit if lit is not None else resolve(v)
    if t.endswith('*') or t in ("void *","code"):    # other pointer
        r = resolve(rdint(mem(a,4), False))
        if t == "void *" and r != "0" and not r.startswith("(void*)"):
            r = "(void*)" + r                          # K&R needs the explicit void* cast
        return r
    if t == "float":
        return ffp(mem(a,4))
    if t in ELEM:                                    # scalar
        return str(rdint(mem(a, ELEM[t]), t in SIGNED))
    if t in enums:                                   # enum -> 2-byte number
        return str(rdint(mem(a,2), True))
    L = layout(t)
    if L is None:                                    # unknown named type -> 2-byte enum
        return str(rdint(mem(a,2), True))
    return "{ " + ", ".join(sval(a + off, ft) for off,fsz,ft,fn in L[1]) + " }"

def cstr(a):
    out = bytearray()
    while True:
        b = mem(a, 1)[0]
        if b == 0: break
        out.append(b); a += 1
        if len(out) > 512: break
    s = out.decode('latin-1').replace('\\','\\\\').replace('"','\\"')
    return '"%s"' % s

DATA = (0x43B26, 0x6D926)
deferred = []
for a,n,t in sorted(globs):
    if not (DATA[0] <= a < DATA[1]): continue
    kind = re.sub(r'\[\d+\]','[]',t)
    if kind in ("short[]","byte[]","long[]","ushort[]","char[]","uint[]","int[]"): continue
    if t in ELEM and not t.endswith('*'): continue
    if t.endswith('*') or ('*' in t and '[' in t): continue
    deferred.append((a,n,t))

out = []
for a, n, t in deferred:
    # strings
    if t == "char[]":
        out.append("char %s[] = %s;" % (n, cstr(a))); continue
    m = re.match(r'^char\s*\[(\d+)\]$', t)
    if m:
        out.append("char %s[] = %s;" % (n, cstr(a))); continue
    # arrays of struct / float / enum
    m = re.match(r'^(.+?)\s*\[(\d+)\]$', t)
    if m:
        # peel ALL dimensions so e.g. long[2][16] -> base 'long', dims '[2][16]'
        bt, dims = t, []
        while True:
            mm = re.match(r'^(.+?)\s*\[(\d+)\]$', bt)
            if not mm: break
            dims.insert(0, int(mm.group(2))); bt = mm.group(1).strip()
        out.append("%s %s%s = %s;" % (bt, n, "".join("[%d]"%d for d in dims), sval(a, t)))
        continue
    # scalar struct / enum / float
    out.append("%s %s = %s;" % (t, n, sval(a, t)))

os.makedirs("src", exist_ok=True)
# bitmap/mask arrays read better in hex
def _hexify(m):
    base, name, size, body = m.groups()
    w, mask = (8, 0xffffffff) if base in ("ulong", "long", "dword") else (4, 0xffff)
    vals = [x.strip() for x in body.split(",") if x.strip()]
    return "%s %s[%s] = { %s };" % (base, name, size,
        ", ".join("0x%0*x" % (w, int(v) & mask) for v in vals))
out = [re.sub(r'^(ulong|ushort|long|short) (\w*mask\w*|\w+_pixels)\[(\d+)\] = \{([^}]*)\};$',
              _hexify, s) for s in out]
gap_ext = ("/* cross-file: the DATA-segment gap fillers live in data_gaps.c */\n"
           + "\n".join("extern unsigned char %s[%d];" % (n, sz)
                       for a, n, sz in syms if n.startswith("data_gap_")) + "\n\n")
open("src/data_art.c","w").write(
    '/* data_art.c: artwork/RSC struct globals (SPRITE_FRAME, IMAGE_*, OBJECT, TILE_IMG/...)\n'
    '   auto-generated by recon/gen_data_art.py from the DATA segment. */\n'
    '#include "../include/simcity.h"\n\n' + gap_ext + "\n".join(out) + "\n")
print("data_art.c: %d struct/string/float globals emitted" % len(out))
