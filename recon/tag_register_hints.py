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
    return out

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
            if not re.match(r'^\s*(?:register\s+)?[A-Za-z_][\w\s,\*\[\]]*;\s*(?:/\*.*)?$', lines[j]):
                break
            j += 1
        if j >= len(lines) or lines[j].strip() != '{':
            i += 1; continue
        depth = 0
        names = set()
        for pl in lines[i+1:j]:                 # K&R parameter declarations
            dm = re.match(r'\s*register\s+((?:unsigned\s+)?\w+)\s+([^;]+);', pl)
            if dm and dm.group(1) not in LONGISH:
                for part in dm.group(2).split(','):
                    pm = re.match(r'\s*(\**)\s*(\w+)', part)
                    if pm and not pm.group(1):
                        names.add(pm.group(2))
        for k in range(j, len(lines)):
            depth += lines[k].count('{') - lines[k].count('}')
            dm = re.match(r'\s*register\s+((?:unsigned\s+)?\w+)\s+([^;]+);', lines[k])
            if dm and dm.group(1) not in LONGISH:
                for part in dm.group(2).split(','):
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

out = []
cur = set()
for line in open(sfile, errors="replace").read().split("\n"):
    lm = re.match(r'^_(\w+):', line)
    if lm:
        cur = regs.get(lm.group(1), set())
    out.append(line)
    if lm and lm.group(1) in srets and (len(out) < 2 or out[-2] != ";sret"):
        out.append(";sret")
    if line.startswith(';rgs'):
        continue
    vm = re.match(r';var\s+2\s+(-?\d+)\s+_(\w+)\s*$', line)
    if vm and vm.group(2) in cur:
        out.append(";rgs\t%s" % vm.group(1))
open(sfile, "w").write("\n".join(out))
