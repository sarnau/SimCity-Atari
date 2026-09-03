#!/usr/bin/env python3
"""tag_register_hints.py <module.c> <module.s>  - tag register-declared shorts.

SIMCITY.PRG promotes exactly the word-sized locals its source declared
`register` (v123's rule); hcc 1.40 emits identical ";var" hints for plain and
register-declared shorts, so top cannot tell them apart.  This filter reads
the C source, finds each function's register-declared 2-byte locals, and
appends ";rgs <offset>" after their ";var" hints in the hcc output;
tools/top123 promotes only tagged slots.  Idempotent; edits the .s in place.
"""
import re, sys

csrc, sfile = sys.argv[1], sys.argv[2]

LONGISH = {"long", "ulong", "float"}
try:
    import glob, os
    here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    for h in glob.glob(here + "/include/*.h"):
        for m in re.finditer(r'typedef\s+(?:unsigned\s+)?long\s+(\w+)\s*;', open(h).read()):
            LONGISH.add(m.group(1))
except Exception:
    pass

DEF_RE = re.compile(r'^(?:static\s+)?[A-Za-z_]\w*[\s\*]*\**\s*(\w+)\(([\w\s,]*)\)\s*$')

def short_returners(text):
    """functions whose return type is void or a 2-byte scalar"""
    out = set()
    for m in re.finditer(r'^(?:static\s+)?([A-Za-z_]\w*)([\s\*]*\**)\s*(\w+)\(([\w\s,]*)\)\s*$',
                         text, re.M):
        rtype, stars, fn = m.group(1), m.group(2), m.group(3)
        if '*' in stars: continue
        if rtype in LONGISH: continue
        out.add(fn)
    # type-less K&R definitions default to int (16-bit on Sozobon)
    for m in re.finditer(r'^([A-Za-z_]\w*)\(([\w\s,]*)\)\s*$', text, re.M):
        if m.group(1) not in ('if','while','for','switch','return'):
            out.add(m.group(1))
    return out

def compound_shifts(text):
    """{function: set(names with `x >>= k` / `x <<= k` statements)}"""
    out = {}
    cur = None
    depth = 0
    for line in text.split("\n"):
        m = DEF_RE.match(line)
        if m and not line.rstrip().endswith(';'):
            cur = m.group(1); out.setdefault(cur, set())
        for sm in re.finditer(r'\b(\w+)\s*(?:>>=|<<=)', line):
            if cur: out[cur].add(sm.group(1))
    return out

def _declarators(decl):
    """split a declarator list on TOP-LEVEL commas and drop any initialiser.

    "parent = obj_get_next(tree, obj)" is ONE declarator, not two: a naive split on
    commas picks up `obj` - an argument inside the initialiser - as a second
    register-declared name, and top then hands it a register the original never gave it.
    """
    out, depth, cur = [], 0, ""
    for ch in decl:
        if ch in "([": depth += 1
        elif ch in ")]": depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur); cur = ""
        else:
            cur += ch
    out.append(cur)
    return [d.split('=')[0] for d in out]


def register_shorts(text):
    """{function: set(register-declared 2-byte local names)}"""
    out = {}
    lines = text.split("\n")
    i = 0
    while i < len(lines):
        m = DEF_RE.match(lines[i])
        if not m or lines[i].rstrip().endswith(';'):
            i += 1; continue
        fn = m.group(1)
        # find body, walk to matching close brace
        j = i + 1
        while j < len(lines) and lines[j].strip() != '{':
            # a function-pointer parameter - "short (*callback)();" - is still a
            # declaration, so the parentheses have to be allowed here or the walk
            # stops short of the body and the whole function goes untagged
            if not re.match(r'^\s*(?:register\s+)?[A-Za-z_][\w\s,\*\[\]()]*;\s*(?:/\*.*)?$', lines[j]):
                break
            j += 1
        if j >= len(lines) or lines[j].strip() != '{':
            i += 1; continue
        depth = 0
        names = set()
        for pl in lines[i+1:j]:                 # K&R parameter declarations
            dm = re.match(r'\s*register\s+((?:unsigned\s+)?\w+)\s+([^;]+);', pl)
            if dm and dm.group(1) not in LONGISH:
                for part in _declarators(dm.group(2)):
                    pm = re.match(r'\s*(\**)\s*(\w+)', part)
                    if pm and not pm.group(1):
                        names.add(pm.group(2))
        for k in range(j, len(lines)):
            depth += lines[k].count('{') - lines[k].count('}')
            dm = re.match(r'\s*register\s+((?:unsigned\s+)?\w+)\s+([^;]+);', lines[k])
            if dm and dm.group(1) not in LONGISH:
                for part in _declarators(dm.group(2)):
                    pm = re.match(r'\s*(\**)\s*(\w+)', part)
                    if pm and not pm.group(1):          # not a pointer
                        names.add(pm.group(2))
            if depth == 0 and k > j:
                break
        out[fn] = names
        i = k + 1
    return out

_ctext = open(csrc, errors="replace").read()
regs = register_shorts(_ctext)
srets = short_returners(_ctext)
shifts = compound_shifts(_ctext)

# The staged source has its 8-char-colliding symbols renamed (mangle_syms), so the labels in
# the .s read "_Q013:" where this file's tables are keyed by "strnicmp".  Without the reverse
# map every mangled function silently loses its ";rgs" hints and its register variables fall
# back into the frame - which is what made strnicmp compile 92 bytes against the original's
# 74, with d3/d4/d5 spilled.
try:
    import os
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import mangle_syms
    _UNMANGLE = {v: k for k, v in mangle_syms.build_map().items()}
except Exception:
    _UNMANGLE = {}

out = []
cur = set()
curshf = set()
for line in open(sfile, errors="replace").read().split("\n"):
    lm = re.match(r'^_(\w+):', line)
    if lm:
        _nm = _UNMANGLE.get(lm.group(1), lm.group(1))
        cur = regs.get(_nm, set())
        curshf = shifts.get(_nm, set())
    out.append(line)
    if lm and _UNMANGLE.get(lm.group(1), lm.group(1)) in srets and (len(out) < 2 or out[-2] != ";sret"):
        out.append(";sret")
    if line.startswith(';rgs'):
        continue
    vm = re.match(r';var\s+2\s+(-?\d+)\s+_(\w+)\s*$', line)
    if vm and vm.group(2) in cur:
        out.append(";rgs\t%s" % vm.group(1))
        if vm.group(2) in curshf:
            out.append(";shf\t%s" % vm.group(1))
open(sfile, "w").write("\n".join(out))
