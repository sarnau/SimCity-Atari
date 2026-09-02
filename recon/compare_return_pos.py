#!/usr/bin/env python3
"""compare_return_pos.py <scratch dir> <pf dump> - functions that return EARLY where
the original returns at the end.

hcc emits "if (cond) return X;" inline, right after the test.  Writing the same logic
as "if (!cond) { ...main...; return Y; } return X;" puts that return at the end of the
function instead, and the original does the latter almost everywhere - including in
functions that return a value, where compare_epilogues.py cannot see it because the rts
count is the same either way.

Comparing WHERE the first rts falls, as a fraction of the function, finds them: ours
near the top, the original's near the bottom.
"""
import bisect, glob, json, os, re, struct, subprocess, sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(REPO, "recon"))
import mangle_syms

SC, PF = sys.argv[1], sys.argv[2]
ADDR = {f["name"]: int(f["addr"], 16)
        for f in json.load(open(REPO + "/recon/ghidra_export.json"))["functions"]}
NM = json.load(open(REPO + "/recon/name_map.json"))
MANGLE = mangle_syms.build_map()
REV = {}
for rn, orig in list(NM.items()) + [(x, x) for x in ADDR]:
    REV.setdefault(('_' + MANGLE.get(rn, rn))[:8], orig)
SORTED = sorted(ADDR.values())
prg = open(REPO + "/simcity/SIMCITY.PRG", "rb").read()
_, TS, DS, _, _ = struct.unpack(">HIIII", prg[:18])
IMG = prg[0x1C:0x1C + TS + DS]


def first_rts(blob):
    """offset of the first rts, as a fraction of the whole"""
    open('/tmp/_rp.bin', 'wb').write(blob)
    out = subprocess.run(['m68k-elf-objdump', '-D', '-b', 'binary', '-m', 'm68k',
                          '/tmp/_rp.bin'], capture_output=True, text=True).stdout
    for l in out.split('\n'):
        m = re.match(r'\s+([0-9a-f]+):\t[0-9a-f ]+\trts', l)
        if m:
            return int(m.group(1), 16) / max(1, len(blob))
    return None


low = {l.split()[1]: float(l.split()[2]) for l in open(PF) if float(l.split()[2]) < 90}
rows = []

def objfiles(d):
    """the compiled objects, whether 'd' is the scratch dir or the build dir"""
    for sub in ("hsc_v123/c", ""):
        fs = sorted(glob.glob(os.path.join(d, sub, "*.O")))
        if fs:
            return fs
    sys.exit("no .O files under %s - pass the scratch dir or the build dir" % d)
for p in objfiles(SC):
    b = open(p, "rb").read()
    if len(b) < 28:
        continue
    _, t2, d2, _, s2 = struct.unpack(">HIIII", b[:18])
    text, sym = b[28:28 + t2], b[28 + t2 + d2:28 + t2 + d2 + s2]
    fs = {}
    for i in range(0, len(sym) - 13, 14):
        e = sym[i:i + 14]
        typ, val = struct.unpack(">HI", e[8:14])
        if (typ & 0x8000) and (typ & 0x0200) and not (typ & 0x0800) and val < t2:
            fs.setdefault(e[:8].rstrip(b"\0").decode("latin1"), val)
    items = sorted(fs.items(), key=lambda kv: kv[1])
    for k, (n, off) in enumerate(items):
        orig = REV.get(n)
        if orig is None or orig not in low:
            continue
        a = ADDR[orig]
        i = bisect.bisect_right(SORTED, a)
        if i >= len(SORTED):
            continue
        end = items[k + 1][1] if k + 1 < len(items) else len(text)
        ours = first_rts(text[off:end])
        theirs = first_rts(IMG[a - 0x30000:SORTED[i] - 0x30000])
        if ours is not None and theirs is not None and ours < 0.45 <= theirs:
            rows.append((theirs - ours, orig, low[orig], os.path.basename(p), ours, theirs))
rows.sort(reverse=True)
print("%-26s %5s %-14s %8s %8s" % ("function", "score", "module", "ours", "orig"))
for d, n, sc, m, o, t in rows:
    print("%-26s %5.1f %-14s %7.0f%% %7.0f%%" % (n, sc, m, 100 * o, 100 * t))
print("\n%d functions return early where the original returns at the end" % len(rows))
