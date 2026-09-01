#!/usr/bin/env python3
"""Restore `register` declarations in src/*.c from the original binary's
per-function register recipes (reg_targets.json).

Rules (verified against HSC hcc 1.40 behavior):
 - hcc registerizes only `register` POINTERS (a3..a5) and LONGS (d3..d7),
   in textual declaration order, params before locals; shorts are promoted
   automatically by top and need no annotation.
 - evidence used: prologue loads (param -> reg) and the movem save mask.
"""
import json, re, sys, glob, os

REPO = "/Users/sarnau/GitHub/SimCity Atari"
APPLY = "--apply" in sys.argv
targets = json.load(open(sys.argv[1]))
_by_words = {}
for _n in list(targets):
    _by_words.setdefault(frozenset(_n.split('_')), []).append(_n)
import os as _os
NAME_MAP = {}
if _os.path.exists(REPO + "/recon/name_map.json"):
    NAME_MAP = json.load(open(REPO + "/recon/name_map.json"))
def resolve_target(name):
    if name in targets: return targets[name]
    if name in NAME_MAP and NAME_MAP[name] in targets: return targets[NAME_MAP[name]]
    c = _by_words.get(frozenset(name.split('_')), [])
    return targets[c[0]] if len(c) == 1 else None

# typedefs that are 4 bytes wide (long-class) for stack-offset math
LONGISH = {"long", "ulong", "float"}
for h in glob.glob(REPO + "/include/*.h"):
    for m in re.finditer(r'typedef\s+(?:unsigned\s+)?long\s+(\w+)\s*;', open(h).read()):
        LONGISH.add(m.group(1))

def size_of(decl):        # decl = single declarator's base type + stars
    base, stars = decl
    if stars: return 4
    return 4 if base in LONGISH else 2

def parse_decl_line(line):
    """'char *start = buf, *p;' -> (base, [(name, stars, text)...]) or None"""
    m = re.match(r'\s*(?:register\s+)?((?:unsigned\s+|struct\s+|const\s+)?\w+)\s+(.+);\s*(?:/\*.*)?$', line)
    if not m: return None
    base = m.group(1)
    if base in ("return", "goto", "else", "break", "continue", "typedef", "extern", "static"):
        return None
    decls = []
    for part in split_top(m.group(2)):
        dm = re.match(r'\s*(\*+)?\s*(\w+)\s*(\[[^\]]*\])?\s*(=.*)?$', part)
        if not dm: return None
        if dm.group(3): return None          # arrays are never register
        decls.append((dm.group(2), bool(dm.group(1))))
    return base, decls

def split_top(s):
    out, depth, cur = [], 0, ""
    for ch in s:
        if ch == ',' and depth == 0:
            out.append(cur); cur = ""
        else:
            if ch in '([': depth += 1
            if ch in ')]': depth -= 1
            cur += ch
    out.append(cur)
    return out

stats = {"funcs": 0, "annotated": 0, "param_marks": 0, "local_ptr": 0, "local_long": 0, "local_short": 0, "reordered": 0}

for path in sorted(glob.glob(REPO + "/src/*.c")):
    lines = open(path).read().split("\n")
    out = []
    i = 0
    changed = False
    while i < len(lines):
        line = lines[i]
        m = re.match(r'^(?:static\s+)?[\w]+[\s\*]*\**\s*(\w+)\(([\w\s,]*)\)\s*$', line)
        rec = resolve_target(m.group(1)) if m else None
        if rec is None:
            out.append(line); i += 1; continue
        fname, plist = m.group(1), [p.strip() for p in m.group(2).split(',') if p.strip()]
        # gather K&R param decl lines until '{'
        j = i + 1
        pdecls = []
        while j < len(lines) and lines[j].strip() != '{':
            if lines[j].strip() == '' or lines[j].lstrip().startswith('/*'):
                break
            pd = parse_decl_line(lines[j])
            if pd is None: break
            pdecls.append((lines[j], pd))
            j += 1
        if j >= len(lines) or lines[j].strip() != '{':
            out.append(line); i += 1; continue
        stats["funcs"] += 1
        # per-param type map (declared params; undeclared K&R params default short)
        ptype = {}
        for _, (base, ds) in pdecls:
            for name, stars in ds: ptype[name] = (base, stars)
        # stack offsets
        offs = {}
        off = 8
        for p in plist:
            offs[off] = p
            off += size_of(ptype.get(p, ("short", False)))
        # which params must be register (evidence: 'l' loads or a-reg loads)
        marked = {}           # param name -> reg number key (a: 0+n, d: 100+n)
        for sz, o, reg in rec.get("loads", []):
            p = offs.get(o)
            if p is None: continue
            kind, num = reg[0], int(reg[1])
            if kind == 'a':
                marked[p] = num
            elif kind == 'd' and sz == 'l':
                marked[p] = 100 + num
        # remaining slots for locals
        n_pa = sum(1 for v in marked.values() if v < 100)
        n_pd = sum(1 for v in marked.values() if v >= 100)
        remA = max(0, len(rec["aregs"]) - n_pa)
        # long-local slots only when no 'w'-load sits in the low d-regs
        wregs = [int(r[1]) for s, o, r in rec.get("loads", []) if r[0] == 'd' and s == 'w']
        lowest_w = min(wregs) if wregs else 99
        maxlong = max(0, min(len(rec["dregs"]) - n_pd, lowest_w - 3 - n_pd))
        if marked or remA or maxlong:
            newp = []
            if marked:
                # reorder marked param decl LINES by target reg; hcc pools are
                # ordered by textual declaration order
                def linekey(item):
                    _, (base, ds) = item
                    ks = [marked[n] for n, _ in ds if n in marked]
                    return (0, min(ks)) if ks else (1, 0)
                newp = sorted(pdecls, key=linekey)
                if [l for l, _ in newp] != [l for l, _ in pdecls]:
                    stats["reordered"] += 1
                res = []
                for l, (base, ds) in newp:
                    if any(n in marked for n, _ in ds) and 'register' not in l:
                        l = re.sub(r'^(\s*)', r'\1register ', l, count=1)
                        stats["param_marks"] += 1
                    res.append(l)
                pl = res
            else:
                pl = [l for l, _ in pdecls]
            out.append(line); out.extend(pl); out.append(lines[j])  # '{'
            # local decls
            k = j + 1
            body = []
            ra = remA
            # one shared pool: the original's d-registers beyond the
            # param-registerized longs, spent on long locals (hcc) and
            # register-declared shorts (the REGDECL optimizer) alike
            rl = rs = max(0, len(rec["dregs"]) - n_pd)
            # the function body, for &var address-taken checks
            fb = []
            depth = 0
            for q in range(j, min(j + 400, len(lines))):
                depth += lines[q].count('{') - lines[q].count('}')
                fb.append(lines[q])
                if depth == 0 and q > j: break
            fbody = "\n".join(fb)
            while k < len(lines):
                bl = lines[k]
                pd = parse_decl_line(bl) if bl.strip() else None
                if pd is None:
                    if bl.strip() == '' or bl.lstrip().startswith('/*') or bl.lstrip().startswith('*'):
                        body.append(bl); k += 1; continue
                    break
                base, ds = pd
                if any(re.search(r'&\s*%s\b' % re.escape(nm), fbody) for nm, _ in ds):
                    body.append(bl); k += 1; continue   # address taken: cannot be register
                allptr = all(s for _, s in ds)
                alllong = (not any(s for _, s in ds)) and base in LONGISH
                allshort = (not any(s for _, s in ds)) and base not in LONGISH
                if 'register' not in bl:
                    if allptr and ra >= len(ds):
                        bl = re.sub(r'^(\s*)', r'\1register ', bl, count=1)
                        ra -= len(ds); stats["local_ptr"] += len(ds); changed = True
                    elif alllong and rl >= len(ds):
                        bl = re.sub(r'^(\s*)', r'\1register ', bl, count=1)
                        rl -= len(ds); rs = rl
                        stats["local_long"] += len(ds); changed = True
                    elif allshort and rs >= len(ds):
                        bl = re.sub(r'^(\s*)', r'\1register ', bl, count=1)
                        rs -= len(ds); rl = rs
                        stats["local_short"] += len(ds); changed = True
                body.append(bl); k += 1
            out.extend(body)
            stats["annotated"] += 1
            changed = True
            i = k
        else:
            out.append(line); i += 1
    if changed and APPLY:
        open(path, "w").write("\n".join(out))

print(stats, "APPLY" if APPLY else "DRY-RUN")
