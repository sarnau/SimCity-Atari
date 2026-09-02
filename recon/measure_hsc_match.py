#!/usr/bin/env python3
"""measure_c_match against the PRG directly (no Ghidra): same per-function
methodology as recon/measure_c_match.py, original bytes taken from SIMCITY.PRG
with the GEMDOS relocation chain applied (delta = 0x30000)."""
import struct, json, os, glob, sys

REPO = "/Users/sarnau/GitHub/SimCity Atari"
OBJS = sys.argv[1]
BASE = 0x30000

prg = open(REPO + "/simcity/SIMCITY.PRG", "rb").read()
magic, ts, ds, bs, ss = struct.unpack(">HIIII", prg[:18])
img = bytearray(prg[0x1C:0x1C + ts + ds])
# relocation chain follows text+data+symbols
r = 0x1C + ts + ds + ss
first = struct.unpack(">I", prg[r:r+4])[0]; r += 4
if first:
    off = first
    img[off:off+4] = struct.pack(">I", struct.unpack(">I", img[off:off+4])[0] + BASE)
    while r < len(prg):
        b = prg[r]; r += 1
        if b == 0: break
        if b == 1: off += 254; continue
        off += b
        img[off:off+4] = struct.pack(">I", struct.unpack(">I", img[off:off+4])[0] + BASE)

def orig(addr, n):
    o = addr - BASE
    return bytes(img[o:o+n])

addr = {f["name"]: int(f["addr"], 16) for f in json.load(open(REPO + "/recon/ghidra_export.json"))["functions"]}
_sorted_addrs = sorted(addr.values())
import bisect, difflib
def orig_size(a):
    i = bisect.bisect_right(_sorted_addrs, a)
    return (_sorted_addrs[i] - a) if i < len(_sorted_addrs) else 0
sys.path.insert(0, REPO + "/recon")
import mangle_syms, re
NAME_MAP = {}
if os.path.exists(REPO + "/recon/name_map.json"):
    NAME_MAP = json.load(open(REPO + "/recon/name_map.json"))
MMAP = mangle_syms.build_map()
# reverse: 8-char DRI symbol -> candidate full function names
REV = {}
for n in addr:
    REV.setdefault(('_' + MMAP.get(n, n))[:8], []).append(n)
for rn, en in NAME_MAP.items():
    if en in addr:
        REV.setdefault(('_' + MMAP.get(rn, rn))[:8], []).append(en)
# fuzzy fallback: same word multiset (catches renames like int_rjust_format)
_by_words = {}
for n in addr:
    _by_words.setdefault(frozenset(n.split('_')), []).append(n)

# ---------------------------------------------------------------- forward map
# Reversing an 8-char DRI symbol is ambiguous: `_smooth_` alone is the truncation
# of eight different original names.  Going FORWARDS is not.  For each module we
# read its own src/*.c, take the functions it defines, and compute both the symbol
# the staged build will emit (via mangle_syms) and the original the function stands
# for (via name_map.json).  That pairing is exact and scoped to one object file, so
# no filtering or guessing is needed - and a symbol it resolves is trusted outright.
def _module_defs(cpath):
    """recon function names defined at column 0 in a source file, in order"""
    names = []
    for line in open(cpath, errors="replace"):
        if line[:1] in (' ', '\t', '\n', '#', '/', '*', '{', '}'):
            continue
        m = re.match(r'[A-Za-z_][\w ]*?[ \t\*]([a-z_]\w+)\s*\(', line)
        if m and m.group(1) not in mangle_syms.KW:
            names.append(m.group(1))
    return names

# Functions the reconstruction has but SIMCITY.PRG genuinely does not, so there is
# nothing to score them against.  Listing them here keeps them out of the "unpaired"
# report, which is meant to flag broken NAME MAPPINGS - a real defect - rather than
# these, which are a known and deliberate difference in program structure.
ABSENT = {
    # osbind.c spells the OS calls as functions; the original uses the trap macros
    # inline, so no Fopen/Super/... exists as a callable in the image.
    "Fopen", "Fclose", "Fread", "Fwrite", "Kbrate", "Keytbl", "Physbase",
    "Random", "Setcolor", "Setpallete", "Super",   # Setpallete: Atari's own spelling
    # Sozobon FFP library entry points: the original links the library routine
    # itself under the fp_* names, with no second-level fpltof/fpftol wrapper.
    "fpltof", "fpftol",
    # helpers the original writes inline at each use site
    "outcode",        # Cohen-Sutherland outcode, inlined twice in clip_draw_line
    "apply_valve",    # RCI valve clamp, inlined in sim_frame's FFP math
    "rsrc_addr",      # rsrc_gaddr + deref, inlined in each objtree.c caller
}
ABSENT_SYMS = set(('_' + MMAP.get(n, n))[:8] for n in ABSENT)

# The ten fp_* functions in SIMCITY.PRG are Sozobon library routines, not
# reconstructed C: LIBM.A's fpcmp.o, fpconv.o, fpdiv.o, fpadd.o and fpmul.o hold
# them, at offsets and sizes matching the original's function boundaries exactly.
# gen_atari_build.py stages those members and link.sh already links LIBM.A, so
# these bytes are ones the build really does produce - from the same library the
# original was linked against.  (Each routine has an alias at the same offset;
# the underscored one is the symbol whose extent comes out right.)
LIB_FWD = {
    ("FPCMP.O",  "_fpcmp"):  "fp_cmp",
    ("FPCMP.O",  "_fpneg"):  "fp_neg",
    ("FPCONV.O", "_fpltof"): "fp_itof",
    ("FPCONV.O", "_fputof"): "fp_ultof",
    ("FPCONV.O", "_fpftol"): "fp_ftoi",
    ("FPCONV.O", "_fpftou"): "fp_ftoul",
    ("FPDIV.O",  "_fpdiv"):  "fp_div",
    ("FPADD.O",  "_fpsub"):  "fp_sub",
    ("FPADD.O",  "_fpadd"):  "fp_add",
    ("FPMUL.O",  "fpmul"):   "fp_mul",
}

FWD = {}                 # (OBJ basename, 8-char symbol) -> original function name
UNPAIRED = []            # recon functions with no original counterpart
_defs = []
for _c in sorted(glob.glob(os.path.join(REPO, "src", "*.c"))):
    _stem = os.path.basename(_c)[:-2]
    for _rn in _module_defs(_c):
        _defs.append((_stem, _stem[:8].upper() + ".O", _rn))
_claimed = set(NAME_MAP.get(rn, rn) for _, _, rn in _defs) & set(addr)
for _stem, _obj, _rn in _defs:
    _sym = ('_' + MMAP.get(_rn, _rn))[:8]
    _orig = NAME_MAP.get(_rn, _rn)
    if _orig not in addr:
        # Reconstruction names are frequently the original's words in another
        # order (map2_smooth for smooth_map2).  Accept that as a pairing when the
        # word multiset picks out exactly one original that nothing else claims.
        _c2 = [c for c in _by_words.get(frozenset(_rn.split('_')), [])
               if c not in _claimed]
        if len(_c2) == 1:
            _orig = _c2[0]
            _claimed.add(_orig)
        elif _rn not in ABSENT:
            UNPAIRED.append((_stem, _rn))
            continue
        else:
            continue
    FWD.setdefault((_obj, _sym), _orig)
FWD.update(LIB_FWD)

def defined_text(path):
    b = open(path, "rb").read()
    if len(b) < 28: return b"", {}, b""
    m2, t2, d2, b2, s2 = struct.unpack(">HIIII", b[:18])
    if m2 != 0x601a or 28 + t2 + d2 > len(b): return b"", {}, b""
    text = b[28:28 + t2]
    sym = b[28 + t2 + d2:28 + t2 + d2 + s2]
    reloc = b[28 + t2 + d2 + s2: 28 + t2 + d2 + s2 + t2]
    # mask[i] = True where byte i of text is part of a relocated field
    mask = bytearray(len(text))
    i = 0
    nw = len(reloc) // 2
    while i < nw:
        rw = struct.unpack(">H", reloc[2*i:2*i+2])[0]
        t = rw & 7
        if t == 5:                     # longword: this word + next are the field
            mask[2*i:2*i+4] = b"\x01\x01\x01\x01"
            i += 2
            continue
        if t in (1, 2, 3, 4, 6):       # word-sized fixup
            mask[2*i:2*i+2] = b"\x01\x01"
        i += 1
    funcs = {}
    for i in range(0, len(sym) - 13, 14):
        e = sym[i:i + 14]
        typ, val = struct.unpack(">HI", e[8:14])
        if (typ & 0x8000) and (typ & 0x0200) and not (typ & 0x0800) and val < t2:
            funcs.setdefault(e[:8].rstrip(b"\0").decode("latin1"), val)
    return text, funcs, bytes(mask)

tot = match = 0
per = []
UNRESOLVED = []          # object symbols no mapping could pair with an original
COVERED = {}             # original function name -> its size in the PRG
for p in sorted(glob.glob(os.path.join(OBJS, "*.O"))):
    if os.path.basename(p).startswith("DATA"): continue
    text, funcs, mask = defined_text(p)
    items = sorted(funcs.items(), key=lambda kv: kv[1])
    src = None
    srcpath = p[:-2] + ".C"
    if os.path.exists(srcpath):
        src = open(srcpath, errors="replace").read()
    for k, (n, off) in enumerate(items):
        g = FWD.get((os.path.basename(p), n))
        trusted = g is not None            # forward map: exact, needs no sanity check
        if g is None:
            cands = REV.get(n, [])
            if not cands and src is not None:
                # recover the full recon identifier from the source, then fuzzy-match
                stem = n[1:]
                mm = re.findall(r'\b(%s\w*)\s*\(' % re.escape(stem), src)
                for full in set(mm):
                    c2 = _by_words.get(frozenset(full.split('_')), [])
                    if len(c2) == 1:
                        cands = c2; break
            if len(cands) > 1 and src is not None:
                cands = [c for c in cands
                         if re.search(r"\b%s\b" % re.escape(MMAP.get(c, c)), src)]
            if len(cands) != 1:
                if n not in ABSENT_SYMS:
                    UNRESOLVED.append((os.path.basename(p), n, len(cands)))
                continue
            g = cands[0]
        if g not in addr: continue
        end = items[k + 1][1] if k + 1 < len(items) else len(text)
        size = end - off
        if size < 4: continue
        osz = orig_size(addr[g])
        # A size guard protects a GUESSED pairing from scoring noise.  Applying it
        # to a known-good pairing would silently drop the worst-matching functions
        # and flatter the total, so the forward map bypasses it.
        if not trusted and osz and not (0.5 <= size / osz <= 2.0):
            continue                       # sizes wildly apart: distrust the name mapping
        o = orig(addr[g], max(size, osz) if osz else size)
        ours = text[off:off + size]
        mk = mask[off:off + size]
        pairs = [(x, y) for x, y, z in zip(ours, o, mk) if not z]
        if not pairs: continue
        m = sum(x == y for x, y in pairs)
        sim = difflib.SequenceMatcher(None, ours, o[:size]).ratio()
        # zip() stops at our function's end, so a reconstruction shorter than the
        # original would be scored only on the prefix it does emit - a 40-byte stub
        # of a 200-byte function could read 100%.  Count the bytes we never emitted
        # as misses.  Overshoot needs no such term: those bytes are already in
        # `pairs`, compared against whatever the original has there.
        short = max(0, osz - size) if osz else 0
        den = len(pairs) + short
        tot += den; match += m; per.append((g, den, m / den, sim))
        COVERED[g] = osz or size
if not tot:
    print("no functions compared"); sys.exit(1)
per.sort(key=lambda x: -x[2])
sims = [x[3] for x in per]
print("functions compared : %d" % len(per))
print("bytes compared     : %d" % tot)
print("overall byte-match : %.1f%%  (strict, reloc-masked)" % (100 * match / tot))
print("mean similarity    : %.1f%%  (alignment-tolerant)" % (100 * sum(sims) / len(sims)))
print("100%% exact         : %d" % sum(r > 0.999 for _, _, r, _ in per))
print(">90%%               : %d" % sum(r > 0.9 for _, _, r, _ in per))
print(">80%%               : %d" % sum(r > 0.8 for _, _, r, _ in per))
print(">50%%               : %d" % sum(r > 0.5 for _, _, r, _ in per))
print("best: " + ", ".join("%s %.0f%%" % (n, 100 * r) for n, _, r, _ in per[:8]))
# The percentage above is over the functions that HAVE a reconstruction.  Print the
# reach of that denominator too, so it is never mistaken for a share of the whole
# program: an unreconstructed function contributes nothing either way.
print("TEXT covered       : %d / %d bytes (%.1f%%) in %d / %d original functions"
      % (sum(COVERED.values()), ts, 100.0 * sum(COVERED.values()) / ts,
         len(COVERED), len(addr)))
# Coverage: anything unpaired is work that silently escapes the percentage above.
_cov = len(UNRESOLVED) + len(UNPAIRED)
if _cov:
    print("unpaired symbols   : %d (%d object symbols, %d recon functions with "
          "no original) - set SHOW_UNPAIRED=1 to list" % (_cov, len(UNRESOLVED), len(UNPAIRED)))
import os as _os
if _os.environ.get("SHOW_UNPAIRED"):
    for m, s, c in sorted(UNRESOLVED):
        print("UNRESOLVED %-14s %-10s %s" % (m, s, "ambiguous" if c > 1 else "no candidate"))
    for m, r in sorted(UNPAIRED):
        print("UNPAIRED   %-14s %s" % (m + ".c", r))
if _os.environ.get("DUMP_ALL"):
    for n, sz, r, sim in sorted(per):
        print("PF %-30s %5.1f %5.1f" % (n, 100*r, 100*sim))
