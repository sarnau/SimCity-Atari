#!/usr/bin/env python3
"""move_data_defs.py <objdir> <lo> <hi> <dest.c> [--apply]

Move the top-level definitions whose original address falls in [lo,hi] out of
the catch-all data files and into <dest.c>, in address order.

Our generated names do not always match the export's - gen_unique_names
reordered words (pixels_pollution_graph vs graph_pollution_pixels) - so a
definition that does not match by name is matched by word multiset.
"""
import collections, importlib.util, os, re, sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
objdir, LO, HI, DEST = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16), sys.argv[4]
APPLY = "--apply" in sys.argv

spec = importlib.util.spec_from_file_location("dl", os.path.join(REPO, "recon", "data_layout.py"))
dl = importlib.util.module_from_spec(spec)
sys.argv = ["data_layout.py", objdir]
spec.loader.exec_module(dl)

ADDR = {n: a for a, n in dl.SYMS}
WORDS = {}
for n, a in ADDR.items():
    WORDS.setdefault(tuple(sorted(n.lower().split("_"))), []).append(n)

DEFRE = re.compile(r'^(?:static\s+)?[A-Za-z_][A-Za-z0-9_]*\s*\**\s*([A-Za-z_][A-Za-z0-9_]*)\s*(?:\[[^\]]*\])*\s*=')


def split_defs(path):
    """[(name, [lines])] plus the leftover lines, preserving order"""
    lines = open(path).read().split("\n")
    out, keep, i, pend = [], [], 0, []
    while i < len(lines):
        m = DEFRE.match(lines[i])
        if not m:
            if lines[i].strip().startswith(("/*", "*", "//")) or not lines[i].strip():
                pend.append(lines[i])
            else:
                keep.extend(pend); pend = []; keep.append(lines[i])
            i += 1
            continue
        start = i
        depth = lines[i].count("{") - lines[i].count("}")
        while depth > 0 or not lines[i].rstrip().endswith(";"):
            i += 1
            if i >= len(lines):
                break
            depth += lines[i].count("{") - lines[i].count("}")
        out.append((m.group(1), pend + lines[start:i + 1], len(keep)))
        pend = []
        i += 1
    keep.extend(pend)
    return out, keep


def _bijects(a, b):
    """every word of a pairs with a distinct word of b, one a prefix of the
    other - gen_unique_names both reorders and TRUNCATES words, so
    comme_btn_pixel_too is tool_commercial_btn_pixels."""
    if len(a) != len(b):
        return False
    free = list(b)
    for w in a:
        hit = next((x for x in free if x.startswith(w) or w.startswith(x)), None)
        if hit is None:
            return False
        free.remove(hit)
    return True


def addr_of(name):
    if name in ADDR:
        return ADDR[name]
    key = tuple(sorted(name.lower().split("_")))
    cand = WORDS.get(key, [])
    if len(cand) == 1:
        return ADDR[cand[0]]
    w = name.lower().split("_")
    loose = [n for n in ADDR if _bijects(w, n.lower().split("_"))]
    return ADDR[loose[0]] if len(loose) == 1 else None



# --- resolve by following pointers ---------------------------------------
# A name we cannot match by words is still pinned if some definition we DID
# match points at it: the original file stores each pointer field as
# (absolute address - 0x30000), so the longwords inside a matched block name
# their targets outright.  Pair those targets positionally with the
# (void*)NAME / &NAME tokens in our source text for the same block.
import struct
_prg = open(os.path.join(REPO, "simcity", "SIMCITY.PRG"), "rb").read()
_TS, _DS = struct.unpack(">II", _prg[2:10])
_DBASE = 0x30000 + _TS
_ODATA = _prg[0x1C + _TS:0x1C + _TS + _DS]
_BYADDR = sorted(a for a in ADDR.values())
_SIZE = {a: (_BYADDR[i + 1] - a if i + 1 < len(_BYADDR) else 4)
         for i, a in enumerate(_BYADDR)}
_KNOWN = set(_BYADDR)
_PTRRE = re.compile(r'(?:\(void\s*\*\)\s*&?|&)([A-Za-z_]\w*)')


def follow_pointers(defs, resolved):
    """defs: [(name, lines)] for one file; resolved: name -> addr, updated"""
    found = {}
    for name, text in defs:
        a = resolved.get(name)
        if a is None or a not in _KNOWN:
            continue
        n = _SIZE[a]
        o = a - _DBASE
        if o < 0 or o + n > len(_ODATA):
            continue
        targets = []
        for k in range(0, n - 3, 2):
            v = struct.unpack(">I", _ODATA[o + k:o + k + 4])[0]
            if 0x10000 < v < 0x100000 and (v + 0x30000) in _KNOWN:
                targets.append(v + 0x30000)
        toks = [t for t in _PTRRE.findall("\n".join(text))
                if t not in ("ud_draw_image",)]
        if len(toks) != len(targets):
            continue
        for t, ta in zip(toks, targets):
            if resolved.get(t) is None:
                found[t] = ta
    return found


SOURCES = ("data.c", "data_art.c")
PARSED = {src: split_defs(os.path.join(REPO, "src", src)) for src in SOURCES}

# One pointer pass over BOTH catch-all files before anything is classified: a
# param in data_art.c routinely names a pixel array that lives in data.c.
_all = [(n, t) for src in SOURCES for n, t, _ in PARSED[src][0]]
for k, v in follow_pointers(_all, {n: addr_of(n) for n, _ in _all}).items():
    ADDR[k] = v

moving, rest_of = [], {}
for src in SOURCES:
    p = os.path.join(REPO, "src", src)
    defs, keep = PARSED[src]
    take, left = [], []
    for name, text, _ in defs:
        a = addr_of(name)
        if a is not None and LO <= a <= HI:
            take.append((a, name, text))
        else:
            left.append((name, text))
    moving.extend(take)
    rest_of[src] = (left, keep, p, defs)

moving.sort()
print("moving %d definitions into %s:" % (len(moving), DEST))
for a, n, t in moving:
    print("   0x%05x %-34s %3d lines" % (a, n, len(t)))
if not APPLY:
    print("\n(dry run - pass --apply to write)")
    sys.exit()

names = {n for _, n, _ in moving}
blocks = []
for src in ("data.c", "data_art.c"):
    path = os.path.join(REPO, "src", src)
    txt = open(path).read()
    for name, text, _ in split_defs(path)[0]:
        if name in names:
            block = "\n".join(text)
            assert block + "\n" in txt, name
            txt = txt.replace(block + "\n", "", 1)
    open(path, "w").write(txt)
    print("rewrote", path)

dest = os.path.join(REPO, "src", os.path.basename(DEST))
dlines = open(dest).read().split("\n")

# Where does each block go?  hcc emits a module's data in source order, so a
# moved definition belongs immediately before the first definition already in
# the file with a higher address.  If that one is a static inside a function we
# cannot splice a file-scope definition between it and its neighbours, so we go
# in front of the whole function.
FNRE = re.compile(r'^[A-Za-z_][A-Za-z0-9_ \t]*?\**\s*([A-Za-z_][A-Za-z0-9_]*)\s*\([^;]*\)\s*$')


def existing(lines):
    out, i, fnline = [], 0, 0
    while i < len(lines):
        if FNRE.match(lines[i].rstrip()):
            fnline = i
        m = DEFRE.match(lines[i]) or re.match(
            r'\s*static\s+(.+?)\s*=\s*[{&(\-0-9"\']', lines[i])
        keyword = lines[i].lstrip().startswith(
            ("/*", "*", "//", "return", "if", "else", "while", "for", "}", "case"))
        if not m or keyword or "==" in lines[i]:
            i += 1
            continue
        raw = m.group(1) if m.re is DEFRE else re.sub(r'\[[^\]]*\]', '', m.group(1))
        ids = re.findall(r'[A-Za-z_][A-Za-z0-9_]*', raw)
        nm = ids[-1] if ids else None
        a = addr_of(nm) if nm else None
        if a is not None:
            indented = lines[i][:1].isspace()
            out.append((a, i, fnline if indented else i))
        depth = lines[i].count("{") - lines[i].count("}")
        while depth > 0 or not lines[i].rstrip().endswith(";"):
            i += 1
            if i >= len(lines):
                break
            depth += lines[i].count("{") - lines[i].count("}")
        i += 1
    return out


ex = existing(dlines)
ins = collections.defaultdict(list)
for a, n, text in moving:
    nxt = next((e for e in ex if e[0] > a), None)
    ins[nxt[2] if nxt else len(dlines)].append((a, text))

for at in sorted(ins, reverse=True):
    body = []
    for _, text in sorted(ins[at]):
        body.extend([l for l in text if l.strip()] if False else text)
        body.append("")
    dlines[at:at] = body
open(dest, "w").write("\n".join(dlines))
print("inserted %d definitions into %s" % (len(moving), dest))
