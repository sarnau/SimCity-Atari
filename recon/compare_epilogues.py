#!/usr/bin/env python3
"""compare_epilogues.py <scratch dir> <pf dump> - functions that return in more
places than the original does.

hcc gives every "return" its own epilogue and only top123's branch pass merges
the identical ones.  A guard written as "if (busy) return;" at the top of a
function therefore costs a whole extra unlk/rts, where the original nests the
body and branches to the single epilogue at the end.  That difference shifts
every byte after it, so a function can be structurally right and still score in
the teens.  Counting rts per function finds them without reading any code.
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
SORTED = sorted(ADDR.values())
prg = open(REPO + "/simcity/SIMCITY.PRG", "rb").read()
_, TS, DS, _, _ = struct.unpack(">HIIII", prg[:18])
IMG = prg[0x1C:0x1C + TS + DS]


def rts_count(blob):
    open('/tmp/_ce.bin', 'wb').write(blob)
    out = subprocess.run(['m68k-elf-objdump', '-D', '-b', 'binary', '-m', 'm68k',
                          '/tmp/_ce.bin'], capture_output=True, text=True).stdout
    return len(re.findall(r'\trts\b', out))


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
        for rn, orig in list(NM.items()) + [(x, x) for x in ADDR]:
            if ('_' + MANGLE.get(rn, rn))[:8] == n and orig in low:
                a = ADDR[orig]
                i = bisect.bisect_right(SORTED, a)
                if i >= len(SORTED):
                    break
                end = items[k + 1][1] if k + 1 < len(items) else len(text)
                ours = rts_count(text[off:end])
                theirs = rts_count(IMG[a - 0x30000:SORTED[i] - 0x30000])
                if ours > theirs:
                    rows.append((ours - theirs, orig, low[orig], ours, theirs))
                break
rows.sort(reverse=True)
print("%-26s %5s %6s %6s" % ("function", "score", "ours", "orig"))
for extra, n, sc, o, t in rows:
    print("%-26s %5.1f %6d %6d" % (n, sc, o, t))
print("\n%d functions return in more places than the original" % len(rows))
