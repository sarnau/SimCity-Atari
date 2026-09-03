#!/usr/bin/env python3
"""verify_relocs.py <objdir> - check that the reconstruction REFERENCES the same addresses
the original does.

recon/measure_hsc_match.py and recon/build_image.py both mask relocated fields: our objects
hold zero there and the linker fills them in, so comparing the bytes would measure the
relocation table rather than the code.  That masking covers about 17600 bytes of TEXT - every
call target and every global reference in the program - and NOTHING was checking it.  A
function can be byte-identical in the measure and still read the wrong variable, because the
address it reads is exactly the part that was masked out.

For each relocated longword inside a function paired to an original, this resolves what our
object points at - the referenced symbol's address in the original, plus the addend - and
compares it with the address the shipped binary holds at that spot.  A mismatch means the
reconstruction reads or calls something else.

Mismatches are only trustworthy inside BYTE-EXACT functions: anywhere else the two versions
have drifted and the field is not at the same offset, so the comparison is meaningless.  The
report separates the two.
"""
import collections, glob, io, json, os, struct, sys
from contextlib import redirect_stdout

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(REPO, "recon"))
OBJDIR = sys.argv[1]
PF = sys.argv[2] if len(sys.argv) > 2 else None

sys.argv = ["measure_hsc_match", OBJDIR]
with redirect_stdout(io.StringIO()):
    import measure_hsc_match as M
import mangle_syms

TYPES = {0: 'none', 1: 'data', 2: 'text', 3: 'bss', 4: 'extern', 5: 'long', 6: 'pcrel'}

# 8-char DRI truncation -> address, for functions AND globals: an external fixup can name
# either, and resolving only functions makes every reference to a global look wrong.
_exp = json.load(open(os.path.join(REPO, "recon", "ghidra_export.json")))
_MG = mangle_syms.build_map()
BYSYM = collections.defaultdict(set)
for _f in _exp["functions"]:
    for _n in (_f["name"], _MG.get(_f["name"], _f["name"])):
        BYSYM[("_" + _n)[:8]].add(int(_f["addr"], 16))
for _g in _exp.get("globals", []):
    for _n in (_g["name"], _MG.get(_g["name"], _g["name"])):
        BYSYM[("_" + _n)[:8]].add(int(_g["addr"], 16))
for _rn, _en in M.NAME_MAP.items():
    if _en in M.addr:
        BYSYM[("_" + _MG.get(_rn, _rn))[:8]].add(M.addr[_en])
# ...and the header's externs, which is where a lot of the DATA/BSS globals get their
# addresses.  Leaving them out made "_g_win_t" resolve to the export's g_win_tree0 when the
# reference was really to g_win_title_main - two different globals sharing one 8-char
# truncation - and reported eight perfectly good references as wrong.
import re as _re
for _m in _re.finditer(r'extern\s+[^;]*?\b(\w+)\s*(?:\[[^\]]*\])?\s*;\s*/\*\s*(0x[0-9a-fA-F]+)',
                       open(os.path.join(REPO, "include", "simcity.h"), errors="replace").read()):
    for _n in (_m.group(1), _MG.get(_m.group(1), _m.group(1))):
        BYSYM[("_" + _n)[:8]].add(int(_m.group(2), 16))
# An 8-char name two different symbols share cannot be resolved from the name alone; counting
# it as a mismatch would be inventing a defect, so those are reported as unresolvable.
AMBIG = {k for k, v in BYSYM.items() if len(v) > 1}
BYSYM = {k: list(v)[0] for k, v in BYSYM.items() if len(v) == 1}

exact = set()
if PF and os.path.exists(PF):
    for l in open(PF):
        q = l.split()
        if len(q) >= 3 and q[0] == 'PF':
            try:
                if float(q[2]) >= 99.95:
                    exact.add(q[1])
            except ValueError:
                pass


def obj_symbols(b, t2, d2, s2):
    sym = b[28 + t2 + d2:28 + t2 + d2 + s2]
    return [sym[i:i + 14][:8].rstrip(b"\0").decode('latin1')
            for i in range(0, len(sym) - 13, 14)]


kinds = collections.Counter()
ok = unresolved = 0
bad_exact, bad_other = [], []
for p in sorted(glob.glob(os.path.join(OBJDIR, "*.O"))):
    if os.path.basename(p).startswith(("DATA", "FP")):
        continue
    b = open(p, "rb").read()
    magic, t2, d2, b2, s2 = struct.unpack(">HIIII", b[:18])
    if magic != 0x601a:
        continue
    text = b[28:28 + t2]
    rel = b[28 + t2 + d2 + s2:28 + t2 + d2 + s2 + t2 + d2]
    if len(rel) < t2:
        continue
    syms = obj_symbols(b, t2, d2, s2)
    _t, funcs, _m = M.defined_text(p)
    items = sorted(funcs.items(), key=lambda kv: kv[1])
    spans = []
    for k, (n, off) in enumerate(items):
        g = M.FWD.get((os.path.basename(p), n))
        if g is None:
            c = M.REV.get(n, [])
            g = c[0] if len(c) == 1 else None
        if g and g in M.addr:
            spans.append((off, items[k + 1][1] if k + 1 < len(items) else t2, M.addr[g], g))

    def resolve(off):
        for a, e, oa, g in spans:
            if a <= off < e:
                return oa + (off - a), g
        return None, None

    i = 0
    while 2 * i + 3 < min(t2, len(rel)):
        if (struct.unpack(">H", rel[2 * i:2 * i + 2])[0] & 7) != 5:
            i += 1
            continue
        # a LONGWORD fixup: the field is the four bytes here, and the entry for the SECOND
        # word carries the real type and, for an external, the symbol index.
        off = 2 * i
        rw2 = struct.unpack(">H", rel[2 * (i + 1):2 * (i + 1) + 2])[0]
        kind = rw2 & 7
        stored = struct.unpack(">I", text[off:off + 4])[0]
        oa, g = resolve(off)
        kinds[TYPES.get(kind, '?')] += 1
        got = None
        if oa is not None and oa - 0x30000 + 4 <= len(M.img):
            want = struct.unpack(">I", bytes(M.img[oa - 0x30000:oa - 0x30000 + 4]))[0]
            if kind == 2:
                got, _ = resolve(stored)              # text-relative: map the offset
            elif kind == 4 and (rw2 >> 3) < len(syms):
                base = BYSYM.get(syms[rw2 >> 3])
                if base is not None:
                    got = base + stored
            if got is None:
                unresolved += 1
            elif got == want:
                ok += 1
            else:
                nm = syms[rw2 >> 3] if kind == 4 and (rw2 >> 3) < len(syms) else TYPES.get(kind)
                row = (os.path.basename(p), g or "?", oa, nm, got, want)
                (bad_exact if g in exact else bad_other).append(row)
        else:
            unresolved += 1
        i += 2

print("relocated longwords inside paired functions: %d" % sum(kinds.values()))
print("   by kind                : %s" % dict(kinds))
print("   target matches original: %d" % ok)
print("   target DIFFERS         : %d in byte-exact functions, %d elsewhere"
      % (len(bad_exact), len(bad_other)))
print("   not resolvable here    : %d  (ambiguous 8-char name, or an unpaired function)"
      % unresolved)
print("   8-char names shared by two symbols, so never resolvable: %d" % len(AMBIG))
if bad_exact:
    print("\nREFERENCES THE WRONG ADDRESS (byte-exact functions - the offsets do line up):")
    for f, g, oa, nm, got, want in bad_exact:
        print("   %-13s %-24s @0x%05x  %-9s ours=0x%05x orig=0x%05x"
              % (f, g, oa, nm, got, want))
if bad_other:
    print("\n%d more in functions that already differ - the field is not at the same offset "
          "there, so these are not evidence of anything." % len(bad_other))
sys.exit(1 if bad_exact else 0)
