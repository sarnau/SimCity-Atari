#!/usr/bin/env python3
"""data_layout.py <objdir> - work out which module each DATA symbol belongs to.

The DATA segment is laid out module by module in the same order as TEXT, so the
453 named DATA symbols form a staircase: read them in address order and the
owning module only ever moves forward through the link order.  Anchors come from
the original's own relocation table - a fixup in module M's code pointing at a
DATA address means M references that symbol, and a symbol referenced by exactly
one module is almost always that module's static.

Prints, per module, the address range it owns and which of our source files
currently define symbols inside it.
"""
import bisect, collections, glob, json, os, re, struct, sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(REPO, "recon"))
import mangle_syms

OBJDIR = sys.argv[1]
MANG = mangle_syms.build_map()
EX = json.load(open(os.path.join(REPO, "recon", "ghidra_export.json")))

PRG = open(os.path.join(REPO, "simcity", "SIMCITY.PRG"), "rb").read()
_, TS, DS, BS, SS = struct.unpack(">HIIII", PRG[:18])
BASE = 0x30000
DBASE, DEND = BASE + TS, BASE + TS + DS
IMG = PRG[0x1C:0x1C + TS + DS]
RELOC = PRG[0x1C + TS + DS + SS:]


def reloc_offsets():
    first = struct.unpack(">I", RELOC[:4])[0]
    if not first:
        return []
    out, o, i = [first], first, 4
    while i < len(RELOC):
        b = RELOC[i]
        i += 1
        if b == 0:
            break
        if b == 1:
            o += 254
            continue
        o += b
        out.append(o)
    return out


def obj_syms(path, want_text):
    b = open(path, "rb").read()
    _, t2, d2, b2, s2 = struct.unpack(">HIIII", b[:18])
    sym = b[28 + t2 + d2:28 + t2 + d2 + s2]
    out = []
    for i in range(0, len(sym) - 13, 14):
        e = sym[i:i + 14]
        typ, val = struct.unpack(">HI", e[8:14])
        if not (typ & 0x8000):
            continue
        is_text = bool(typ & 0x0200)
        is_data = bool(typ & 0x0400) and not (typ & 0x0800)
        if (want_text and is_text) or (not want_text and is_data):
            out.append((val, e[:8].rstrip(b"\0").decode("latin1")))
    return sorted(out)


# ---- module of every original function.
#
# NOT from the objects' symbol tables: those names are DRI-truncated to eight
# characters and mangle_syms only resolves a curated subset, so `_update_'
# alone stands for a dozen functions across several objects and the map comes
# out scrambled.  Read the definitions out of the C sources instead, where the
# names are whole.
NAME_MAP = json.load(open(os.path.join(REPO, "recon", "name_map.json")))
SRC2GHI = dict(NAME_MAP)                      # source name -> ghidra name

FNDEF = re.compile(r'^[A-Za-z_][A-Za-z0-9_ \t]*?\**\s*([A-Za-z_][A-Za-z0-9_]*)\s*\([^;]*\)\s*$')

fn2mod = {}
data_defs = {}
OURSZ = {}
for sp in sorted(glob.glob(os.path.join(REPO, "src", "*.c"))):
    mod = os.path.basename(sp)[:-2][:8].upper() + ".O"
    for line in open(sp):
        m = FNDEF.match(line.rstrip())
        if m and not line.startswith((" ", "\t")):
            fn2mod[SRC2GHI.get(m.group(1), m.group(1))] = mod
for p in sorted(glob.glob(os.path.join(OBJDIR, "*.O"))):
    m = os.path.basename(p)
    for off, s in obj_syms(p, False):
        data_defs[s] = m
    _b = open(p, "rb").read()
    _, _t, _d, _bs, _s = struct.unpack(">HIIII", _b[:18])
    OURSZ[m] = _d

FNS = sorted((int(f["addr"], 16), f["name"]) for f in EX["functions"])
FADDR = [a for a, _ in FNS]


def fn_at(a):
    i = bisect.bisect_right(FADDR, a) - 1
    return FNS[i][1] if i >= 0 else None


def mod_at(a):
    f = fn_at(a)
    return fn2mod.get(f) if f else None


# ---- link order of the modules, from the lowest text address each owns
first_text = {}
for a, s in FNS:
    m = fn2mod.get(s)
    if m and m not in first_text:
        first_text[m] = a
ORDER = [m for m, _ in sorted(first_text.items(), key=lambda kv: kv[1])]
RANK = {m: i for i, m in enumerate(ORDER)}

# ---- anchors: DATA addresses referenced by exactly one module's code
SYMS = sorted((int(g["addr"], 16), g["name"])
              for g in EX["globals"] if DBASE <= int(g["addr"], 16) < DEND)
SADDR = [a for a, _ in SYMS]


def sym_at(a):
    """the named symbol whose span contains 'a'"""
    i = bisect.bisect_right(SADDR, a) - 1
    return SADDR[i] if i >= 0 else None


# A fixup can point INTO an array (&tree[3], a string in the middle of a pool),
# so every reference is attributed to the symbol whose span contains it - not
# only to an exact symbol start, which anchored barely half of them.
# A startup routine like gem_init touches half the DATA segment - every dialog
# tree in the program - so counting its references makes almost everything look
# ambiguous.  Drop any function that reaches more than HUB distinct symbols:
# what is left is the code that actually owns its tables.
HUB = 15
byfn = collections.defaultdict(set)
edges = []
for o in reloc_offsets():
    if o + 4 > TS:
        continue
    v = struct.unpack(">I", IMG[o:o + 4])[0] + BASE
    if DBASE <= v < DEND:
        s = sym_at(v)
        if s is None:
            continue
        f = fn_at(o + BASE)
        byfn[f].add(s)
        edges.append((f, s))

refs = collections.defaultdict(set)
for f, s in edges:
    if len(byfn[f]) > HUB:
        continue
    m = fn2mod.get(f)
    if m:
        refs[s].add(m)
ANCHOR = {a: next(iter(ms)) for a, ms in refs.items() if len(ms) == 1}


# ---- propagate across DATA->DATA pointers.  The art is never named from code:
# a pointer table reaches it, and a table's blocks belong to the table's module.
# Iterate, because the tables are themselves reached through other tables.
d2d = []
for o in reloc_offsets():
    if o + 4 <= TS:
        continue
    v = struct.unpack(">I", IMG[o:o + 4])[0] + BASE
    if DBASE <= v < DEND:
        src = sym_at(o + BASE)
        tgt = sym_at(v)
        if src is not None and tgt is not None:
            d2d.append((src, tgt))

DIRECT = dict(ANCHOR)          # only what the code itself pins down


def densest(addrs, gap=0x1800):
    """the module's own data is one run; an anchor far from it is a global
    referenced from this module but defined elsewhere.  Split on big gaps and
    keep the group holding the most anchors."""
    groups, cur = [], [addrs[0]]
    for a in addrs[1:]:
        if a - cur[-1] > gap:
            groups.append(cur)
            cur = []
        cur.append(a)
    groups.append(cur)
    return max(groups, key=len)




def claim_spans(anchors):
    """one contiguous span per module, biggest anchor cluster wins"""
    bymod = collections.defaultdict(list)
    for a, m in anchors.items():
        bymod[m].append(a)
    for m in bymod:
        bymod[m].sort()
    out = []
    for m in sorted(bymod, key=lambda k: -len(bymod[k])):
        g = densest(bymod[m])
        lo, hi = g[0], g[-1]
        if any(not (hi < s or lo > e) for s, e, _ in out):
            continue
        out.append((lo, hi, m))
    out.sort()
    return out


# The art is reached only through tables, and those tables are referenced from
# half the program, so they get no unique anchor and nothing downstream of them
# inherits one - main_window_tree is the case that matters, since every toolbar
# button hangs off it.  Give a table the module of the anchored CORE it sits
# in (not the filled tail, which would feed positional guesses back into the
# anchors) and push ownership along the pointers from there.  Repeat, because
# the chain runs tree -> userblk -> param -> pixels.
for _ in range(6):
    spans = claim_spans(ANCHOR)
    grew = 0
    for src, tgt in d2d:
        if tgt in ANCHOR:
            continue
        for lo, hi, m in spans:
            if lo <= src <= hi:
                ANCHOR[tgt] = m
                grew += 1
                break
    if not grew:
        break

# ---- segmentation.  A module's data is ONE contiguous run in the link, so the
# anchors have to resolve to non-overlapping spans.  Claim spans biggest-first:
# a module with many anchors owns min..max, and any anchor of another module
# falling inside a claimed span is a non-static global referenced from there,
# not a definition, so it is dropped.
bymod = collections.defaultdict(list)
for a, m in ANCHOR.items():
    bymod[m].append(a)
for m in bymod:
    bymod[m].sort()

claims = []                                   # (start, end, module)
for m in sorted(bymod, key=lambda k: -len(bymod[k])):
    g = densest(bymod[m])
    lo, hi = g[0], g[-1]
    if any(not (hi < s or lo > e) for s, e, _ in claims):
        continue
    claims.append((lo, hi, m))
claims.sort()

# boundaries: a module owns from its first anchor up to the next module's first
assign = {}
cur = None
nxt = 0
for a, n in SYMS:
    while nxt < len(claims) and a >= claims[nxt][0]:
        cur = claims[nxt][2]
        nxt += 1
    assign[a] = cur

def symbol_module():
    """{original symbol name: owning module .O} for every named DATA symbol"""
    return {n: assign[a] for a, n in SYMS}


def symbol_addr():
    return {n: a for a, n in SYMS}


if __name__ == "__main__":
    print("%d DATA symbols, %d anchored, %d modules in link order"
          % (len(SYMS), len(ANCHOR), len(ORDER)))
    runs = []
    for a, n in SYMS:
        m = assign[a]
        if not runs or runs[-1][0] != m:
            runs.append([m, a, a, 0])
        runs[-1][2] = a
        runs[-1][3] += 1
    print("\n%-14s %-19s %5s  %7s  %7s  %s"
          % ("owns", "range", "syms", "span", "our .O", "where we define them now"))
    for m, s, e, k in runs:
        where = collections.Counter()
        for a, n in SYMS:
            if s <= a <= e:
                where[data_defs.get(("_" + MANG.get(n, n))[:8], "-")] += 1
        top = ", ".join("%s:%d" % kv for kv in where.most_common(3))
        print("%-14s 0x%05x..0x%05x %5d  %7d  %7s  %s"
              % (m or "?", s, e, k, e - s, OURSZ.get(m, "-"), top))
