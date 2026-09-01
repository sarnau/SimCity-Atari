#!/usr/bin/env python3
"""hillclimb_registers.py - per-function search over `register` annotations.

For every function whose compiled bytes differ from the original, try small
variants of its declaration block - toggling `register` on pointer/long decl
lines (params and locals) and permuting the relative order of the marked lines
(hcc assigns a3.. / d3.. in textual declaration order) - recompile the module
with the HSC toolchain under stemu, and keep whatever strictly raises that
function's reloc-masked byte match against SIMCITY.PRG.  Winning variants are
written back to src/*.c.

Usage: python3 recon/hillclimb_registers.py [--jobs N] [--modules m1,m2] [--dry]
"""
import json, re, os, sys, glob, struct, shutil, subprocess, tempfile, itertools
from concurrent.futures import ProcessPoolExecutor

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, REPO + "/recon")
import mangle_syms

STEMU = REPO + "/tools/stemu/stemu"
HSCBIN = REPO + "/tools/hsc"
BASE = 0x30000
JOBS = 6
DRY = "--dry" in sys.argv
ONLY = None
for i, a in enumerate(sys.argv):
    if a == "--jobs": JOBS = int(sys.argv[i + 1])
    if a == "--modules": ONLY = set(sys.argv[i + 1].split(","))

# ---------------- original image ------------------------------------------
def load_orig():
    prg = open(REPO + "/simcity/SIMCITY.PRG", "rb").read()
    magic, ts, ds, bs, ss = struct.unpack(">HIIII", prg[:18])
    img = bytearray(prg[0x1C:0x1C + ts + ds])
    r = 0x1C + ts + ds + ss
    off = struct.unpack(">I", prg[r:r+4])[0]; r += 4
    if off:
        img[off:off+4] = struct.pack(">I", struct.unpack(">I", img[off:off+4])[0] + BASE)
        while r < len(prg):
            b = prg[r]; r += 1
            if b == 0: break
            if b == 1: off += 254; continue
            off += b
            img[off:off+4] = struct.pack(">I", struct.unpack(">I", img[off:off+4])[0] + BASE)
    return bytes(img)

ORIG = load_orig()
ADDR = {f["name"]: int(f["addr"], 16)
        for f in json.load(open(REPO + "/recon/ghidra_export.json"))["functions"]}
_SORTED = sorted(ADDR.values())
import bisect
def orig_size(a):
    i = bisect.bisect_right(_SORTED, a)
    return (_SORTED[i] - a) if i < len(_SORTED) else 0
BY_WORDS = {}
for n in ADDR:
    BY_WORDS.setdefault(frozenset(n.split('_')), []).append(n)
NAME_MAP = {}
if os.path.exists(REPO + "/recon/name_map.json"):
    NAME_MAP = json.load(open(REPO + "/recon/name_map.json"))
def resolve(name):
    if name in ADDR: return name
    if name in NAME_MAP and NAME_MAP[name] in ADDR: return NAME_MAP[name]
    c = BY_WORDS.get(frozenset(name.split('_')), [])
    return c[0] if len(c) == 1 else None

MANGLE = mangle_syms.build_map()

# ---------------- staging transform (mirrors gen_atari_build) --------------
VOID_PARAM = re.compile(r'([A-Za-z0-9_)])(\s*)\(void\)(?=\s*[;{,)=])')
def stage_text(text):
    text = VOID_PARAM.sub(r'\1\2()', text)
    text = text.replace('"../include/simcity.h"', '"simcity.h"')
    text = text.replace('"simcity_types.h"', '"SCTYPES.H"')
    text = text.replace('"ghidra_prelude.h"', '"PRELUDE.H"')
    return mangle_syms.apply_c(text, MANGLE)

# ---------------- object parsing ------------------------------------------
def obj_functions(path):
    """{symbol: (offset, size, masked_text_slice, mask_slice)}"""
    b = open(path, "rb").read()
    m2, t2, d2, b2, s2 = struct.unpack(">HIIII", b[:18])
    text = b[28:28 + t2]
    sym = b[28 + t2 + d2:28 + t2 + d2 + s2]
    reloc = b[28 + t2 + d2 + s2: 28 + t2 + d2 + s2 + t2]
    mask = bytearray(len(text))
    i, nw = 0, len(reloc) // 2
    while i < nw:
        rw = struct.unpack(">H", reloc[2*i:2*i+2])[0]
        t = rw & 7
        if t == 5:
            mask[2*i:2*i+4] = b"\x01\x01\x01\x01"; i += 2; continue
        if t in (1, 2, 3, 4, 6):
            mask[2*i:2*i+2] = b"\x01\x01"
        i += 1
    funcs = {}
    defs = []
    for i in range(0, len(sym) - 13, 14):
        e = sym[i:i + 14]
        typ, val = struct.unpack(">HI", e[8:14])
        if (typ & 0x8000) and (typ & 0x0200) and not (typ & 0x0800) and val < t2:
            defs.append((val, e[:8].rstrip(b"\0").decode("latin1")))
    defs.sort()
    for k, (off, nm) in enumerate(defs):
        end = defs[k + 1][0] if k + 1 < len(defs) else len(text)
        funcs[nm] = (off, end - off, text[off:end], bytes(mask[off:end]))
    return funcs

def score(sym_entry, oaddr):
    off, size, ours, mk = sym_entry
    osz = orig_size(oaddr)
    if osz and not (0.4 <= size / osz <= 2.5):
        return None
    o = ORIG[oaddr - BASE: oaddr - BASE + size]
    pairs = [(x, y) for x, y, z in zip(ours, o, mk) if not z]
    if not pairs: return None
    m = sum(x == y for x, y in pairs)
    return (m / len(pairs), m, len(pairs))

# ---------------- source model --------------------------------------------
DEF_RE = re.compile(r'^(?:static\s+)?[A-Za-z_]\w*[\s\*]*\**\s*(\w+)\(([\w\s,]*)\)\s*$')
DECL_RE = re.compile(r'^\s*(register\s+)?((?:unsigned\s+|struct\s+)?\w+)\s+(.+);\s*(?:/\*.*)?$')
LONGISH = {"long", "ulong", "float"}
for h in glob.glob(REPO + "/include/*.h"):
    for m in re.finditer(r'typedef\s+(?:unsigned\s+)?long\s+(\w+)\s*;', open(h).read()):
        LONGISH.add(m.group(1))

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

def classify(line):
    """-> ('ptr'|'long'|'other', marked, names) for a decl line, else None"""
    m = DECL_RE.match(line)
    if not m: return None
    base = m.group(2)
    if base in ("return", "goto", "else", "typedef", "extern", "if", "while",
                "for", "do", "switch", "break", "continue"):
        return None
    names, allptr, anyarr = [], True, False
    for part in split_top(m.group(3)):
        dm = re.match(r'\s*(\*+)?\s*(\w+)\s*(\[[^\]]*\])?\s*(=.*)?$', part)
        if not dm: return None
        if dm.group(3): anyarr = True
        names.append(dm.group(2))
        if not dm.group(1): allptr = False
    if anyarr: return ('other', bool(m.group(1)), names)
    if allptr: kind = 'ptr'
    elif base in LONGISH: kind = 'long'
    elif base in ('short','ushort','int','uint','char','uchar','byte','ubyte','bool','BOOL'):
        kind = 'short'
    else: kind = 'other'
    return (kind, bool(m.group(1)), names)

def set_marked(line, on):
    has = bool(re.match(r'\s*register\b', line))
    if on and not has:
        return re.sub(r'^(\s*)', r'\1register ', line, count=1)
    if not on and has:
        return re.sub(r'^(\s*)register\s+', r'\1', line, count=1)
    return line

class Func:
    def __init__(self, name, header_idx, body_end, param_rng, local_rng):
        self.name, self.header_idx = name, header_idx
        self.body_end = body_end
        self.param_rng, self.local_rng = param_rng, local_rng

def parse_module(lines):
    fns = []
    i = 0
    while i < len(lines):
        m = DEF_RE.match(lines[i])
        if not m or lines[i].rstrip().endswith(';'):
            i += 1; continue
        j = i + 1
        while j < len(lines) and j - i < 14 and lines[j].strip() != '{':
            if not DECL_RE.match(lines[j]): break
            j += 1
        if j >= len(lines) or lines[j].strip() != '{':
            i += 1; continue
        # local decl region: maximal run of decl/blank/comment lines after '{'
        k = j + 1
        last_decl = k
        while k < len(lines):
            st = lines[k].strip()
            if st == '' or st.startswith('/*') or st.startswith('*'):
                k += 1; continue
            if classify(lines[k]):
                k += 1; last_decl = k; continue
            break
        # body end: closing brace at col 0
        e = k
        while e < len(lines) and lines[e].rstrip() != '}':
            e += 1
        fns.append(Func(m.group(1), i, e, (i + 1, j), (j + 1, last_decl)))
        i = e + 1
    return fns

def candidates(lines, fn):
    """[(idx, kind, marked, names)] for movable/toggleable decl lines"""
    body = "\n".join(lines[fn.local_rng[1]:fn.body_end + 1])
    out = []
    for rng, is_param in ((fn.param_rng, True), (fn.local_rng, False)):
        for idx in range(rng[0], rng[1]):
            c = classify(lines[idx])
            if not c: continue
            kind, marked, names = c
            if kind == 'other': continue
            if any(re.search(r'&\s*%s\b' % re.escape(nm), body) for nm in names):
                continue
            out.append((idx, kind, marked, names, is_param))
    return out

def variant_texts(lines, fn):
    """generate (desc, new_lines) variants for one function"""
    cands = candidates(lines, fn)
    if not cands: return
    # 1) single toggles
    for idx, kind, marked, names, isp in cands:
        nl = list(lines)
        nl[idx] = set_marked(nl[idx], not marked)
        yield ("toggle %s L%d" % (kind, idx), nl)
    # 2) order permutations of currently-marked lines, per region
    for rng, is_param in ((fn.param_rng, True), (fn.local_rng, False)):
        marked_idx = [i for (i, k, m, n, p) in cands if m and (p == is_param)]
        if len(marked_idx) < 2 or len(marked_idx) > 3: continue
        region = list(range(rng[0], rng[1]))
        others = [i for i in region if i not in marked_idx]
        for perm in itertools.permutations(marked_idx):
            if list(perm) == marked_idx: continue
            nl = list(lines)
            newregion = [lines[i] for i in perm] + [lines[i] for i in others]
            for slot, txt in zip(region, newregion):
                nl[slot] = txt
            yield ("perm %s" % (perm,), nl)

# ---------------- worker ---------------------------------------------------
def compile_and_score(drive, modshort, wanted):
    """compile MODSHORT.C in drive; -> {recon_name: score_tuple}"""
    for ext in (".s", ".SO", ".O"):
        p = os.path.join(drive, modshort + ext)
        if os.path.exists(p): os.remove(p)
    def run(tool, *args):
        return subprocess.run([STEMU, "-d", drive, "C:\\BIN\\%s.TTP" % tool] + list(args),
                              capture_output=True, timeout=60).returncode == 0
    TOPHOST = REPO + "/tools/top123/top123"
    if not run("HCC", modshort + ".C"): return None
    if os.path.exists(TOPHOST):
        # host-built v123 reconstruction of top (tools/top123)
        r = subprocess.run([TOPHOST, os.path.join(drive, modshort + ".s"),
                            os.path.join(drive, modshort + ".SO")],
                           capture_output=True, timeout=60)
        if r.returncode != 0: return None
    else:
        if not run("TOP", modshort + ".s", modshort + ".SO"): return None
    if not run("JAS", "-o", modshort + ".O", modshort + ".SO"): return None
    objf = obj_functions(os.path.join(drive, modshort + ".O"))
    res = {}
    for recon_name, oaddr in wanted.items():
        symn = ('_' + MANGLE.get(recon_name, recon_name))[:8]
        if symn in objf:
            s = score(objf[symn], oaddr)
            if s: res[recon_name] = s
    return res

def climb_module(mod):
    src_path = os.path.join(REPO, "src", mod + ".c")
    text = open(src_path).read()
    lines = text.split("\n")
    modshort = mod[:8].upper()
    drive = tempfile.mkdtemp(prefix="hc_" + mod)
    os.makedirs(drive + "/BIN", exist_ok=True)
    shutil.copy(os.path.join(HSCBIN, "HCC.TTP"), drive + "/BIN/")
    shutil.copy(os.path.join(HSCBIN, "JAS.TTP"), drive + "/BIN/")
    tmpl = os.path.join(REPO, "build", "stage_hdrs")
    for h in glob.glob(tmpl + "/*"):
        shutil.copy(h, drive)
    def stage(ls):
        open(os.path.join(drive, modshort + ".C"), "w").write(stage_text("\n".join(ls)))
    fns = parse_module(lines)
    wanted = {}
    for f in fns:
        r = resolve(f.name)
        if r: wanted[f.name] = ADDR[r]
    if not wanted:
        shutil.rmtree(drive); return (mod, [], None)
    stage(lines)
    base = compile_and_score(drive, modshort, wanted)
    if base is None:
        shutil.rmtree(drive); return (mod, [("BASELINE COMPILE FAILED", 0, 0)], None)
    log = []
    improved = False
    for f in fns:
        if f.name not in base: continue
        cur = base[f.name]
        if cur[0] >= 0.98: continue
        rounds = 0
        while rounds < 2:
            rounds += 1
            best, best_lines, best_desc = cur, None, None
            fns_now = parse_module(lines)
            fobj = next((x for x in fns_now if x.name == f.name), None)
            if fobj is None: break
            for desc, nl in variant_texts(lines, fobj):
                stage(nl)
                r = compile_and_score(drive, modshort, {f.name: wanted[f.name]})
                if not r or f.name not in r: continue
                s = r[f.name]
                if (s[0], s[1]) > (best[0], best[1]):
                    best, best_lines, best_desc = s, nl, desc
            if best_lines is None: break
            lines = best_lines
            log.append((f.name, cur[0], best[0], best_desc))
            cur = best
            improved = True
        base[f.name] = cur
    newtext = "\n".join(lines)
    shutil.rmtree(drive)
    return (mod, log, newtext if improved and newtext != text else None)

def main():
    # stage shared headers once
    tmpl = os.path.join(REPO, "build", "stage_hdrs")
    os.makedirs(tmpl, exist_ok=True)
    hdrs = {"simcity.h": "SIMCITY.H", "simcity_types.h": "SCTYPES.H",
            "ghidra_prelude.h": "PRELUDE.H"}
    for s, d in hdrs.items():
        open(os.path.join(tmpl, d), "w").write(stage_text(open(REPO + "/include/" + s).read()))
    shutil.copy(REPO + "/tools/sozobon/INCLUDE/OSBIND.H", tmpl)
    mods = sorted(os.path.splitext(os.path.basename(p))[0]
                  for p in glob.glob(REPO + "/src/*.c")
                  if not os.path.basename(p).startswith("data"))
    if ONLY: mods = [m for m in mods if m in ONLY]
    total = []
    with ProcessPoolExecutor(max_workers=JOBS) as ex:
        for mod, log, newtext in ex.map(climb_module, mods):
            for item in log:
                if len(item) == 4:
                    print("%-14s %-28s %.0f%% -> %.0f%%  (%s)" % (mod, item[0],
                          100 * item[1], 100 * item[2], item[3]))
                else:
                    print("%-14s %s" % (mod, item[0]))
            if newtext and not DRY:
                open(os.path.join(REPO, "src", mod + ".c"), "w").write(newtext)
                total.append(mod)
    print("modules improved and written:", len(total), total)

if __name__ == "__main__":
    main()
