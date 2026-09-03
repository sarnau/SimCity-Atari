#!/usr/bin/env python3
"""build_prg.py <objdir> [-o out.prg] - assemble a whole GEMDOS executable from the
reconstruction and diff it against SIMCITY.PRG, segment by segment.

recon/build_image.py answers "how much of the CODE do we rebuild".  This answers the
larger question: how much of the shipped 257576-byte FILE.  It builds

    28-byte header | TEXT 80678 | DATA 171520 | relocation table

placing TEXT exactly as build_image does (every routine at its Ghidra address) and DATA by
locating each object's data block in the original's data segment.

On the DATA placement, plainly: the offsets are found by matching each object's bytes against
the original, not derived from a link.  That measures whether the generated data MODULES hold
the right content, not whether our link would lay them out in the right order - so the DATA
figure is an upper bound on a real link, and is labelled as such below.  It is worth having
because the ordering it recovers is checkable: it comes out in the same module order as the
TEXT segment, which is what a linker would produce, and 15 of the 27 data-bearing objects
match exactly at that position.

The relocation table is NOT reconstructed - it is copied from the original, since our objects'
fixups can only be turned into a chain once the layout above is a real link rather than a
placement.  It is counted as "copied", never as reproduced.
"""
import bisect, glob, io, os, struct, sys
from contextlib import redirect_stdout

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(REPO, "recon"))

OBJDIR = sys.argv[1]
OUT = sys.argv[sys.argv.index("-o") + 1] if "-o" in sys.argv else None

sys.argv = ["build_image", OBJDIR]
with redirect_stdout(io.StringIO()):
    import build_image as B                 # builds the TEXT image as a side effect

PRG = open(os.path.join(REPO, "simcity", "SIMCITY.PRG"), "rb").read()
MAGIC, TS, DS, BS, SS = struct.unpack(">HIIII", PRG[:18])
ORIG_TEXT = PRG[0x1C:0x1C + TS]
ORIG_DATA = PRG[0x1C + TS:0x1C + TS + DS]
ORIG_RELOC = PRG[0x1C + TS + DS + SS:]

# ---------------------------------------------------------------- DATA
# Starts EMPTY.  Only bytes a reconstructed object actually supplies go in, so anything we
# cannot place leaves a hole rather than borrowing the original's content.
#
# Two passes, because two different things are knowable.  A data object's GLOBAL symbols have
# known addresses, so those spans are placed exactly - that is a statement about our content.
# Everything else in a data module is `static` and exports no symbol at all (the sprite pixel
# tables, the art blocks), so the only handle on it is its content; those objects are located
# by matching bytes, which measures content but assumes the layout.  The two are reported
# apart, and the symbol pass wins wherever both would place something.
import json as _json
import mangle_syms

_exp = _json.load(open(os.path.join(REPO, "recon", "ghidra_export.json")))
_MANG = mangle_syms.build_map()
_TRUNC = {}
for _g in _exp.get("globals", []):
    _TRUNC.setdefault(("_" + _MANG.get(_g["name"], _g["name"]))[:8], set()).add(int(_g["addr"], 16))
_TRUNC = {k: list(v)[0] for k, v in _TRUNC.items() if len(v) == 1}

data_img = bytearray(DS)
have = bytearray(DS)
DBASE = 0x30000 + TS


def data_defs(b, t2, d2, s2):
    """(offset, name) for every DATA-segment symbol the object defines"""
    sym = b[28 + t2 + d2:28 + t2 + d2 + s2]
    out = []
    for i in range(0, len(sym) - 13, 14):
        e = sym[i:i + 14]
        typ, val = struct.unpack(">HI", e[8:14])
        if (typ & 0x8000) and (typ & 0x0400) and not (typ & 0x0800):
            out.append((val, e[:8].rstrip(b"\0").decode("latin1")))
    return sorted(out)


objs = []
for p in sorted(glob.glob(os.path.join(OBJDIR, "*.O"))):
    b = open(p, "rb").read()
    _, t2, d2, b2, s2 = struct.unpack(">HIIII", b[:18])
    if d2:
        objs.append((os.path.basename(p), b[28 + t2:28 + t2 + d2], data_defs(b, t2, d2, s2)))

sym_cov = sym_ok = 0
for nm, blob, defs in objs:
    for k, (off, s) in enumerate(defs):
        a = _TRUNC.get(s)
        if a is None:
            continue
        end = defs[k + 1][0] if k + 1 < len(defs) else len(blob)
        o = a - DBASE
        n = end - off
        if o < 0 or o + n > DS or n <= 0:
            continue
        data_img[o:o + n] = blob[off:off + n]
        for i in range(n):
            have[o + i] = 1
        sym_cov += n
        sym_ok += sum(1 for i in range(n) if blob[off + i] == ORIG_DATA[o + i])

placed = []
for nm, blob, defs in objs:
    d2 = len(blob)
    hits = []
    k = ORIG_DATA.find(blob)
    while k >= 0 and len(hits) < 4:
        hits.append(k)
        k = ORIG_DATA.find(blob, k + 1)
    if hits:
        placed.append((hits[0], nm, d2, d2, blob))
        continue
    best = None
    probes = [o for o in (0, d2 // 4, d2 // 2, (3 * d2) // 4) if o + 48 <= d2]
    for po in probes:
        probe = blob[po:po + 48]
        if len(set(probe)) < 4:
            continue
        k = ORIG_DATA.find(probe)
        seen = 0
        while k >= 0 and seen < 400:
            seen += 1
            base = k - po
            if 0 <= base and base + d2 <= DS:
                n = sum(1 for i in range(0, d2, 7) if blob[i] == ORIG_DATA[base + i])
                if best is None or n > best[1]:
                    best = (base, n)
            k = ORIG_DATA.find(probe, k + 1)
    if best:
        k = best[0]
        placed.append((k, nm, d2,
                       sum(1 for i in range(d2) if blob[i] == ORIG_DATA[k + i]), blob))
    else:
        placed.append((None, nm, d2, 0, blob))

placed.sort(key=lambda r: (r[0] is None, r[0]))
dcov = dok = 0
for off, nm, n, same, blob in placed:
    if off is None:
        continue
    fresh = 0
    for i in range(n):
        if not have[off + i]:
            data_img[off + i] = blob[i]
            have[off + i] = 1
            fresh += 1
    dcov += n
    dok += same

# ---------------------------------------------------------------- the file
# A relocated field holds an address the linker writes, and our objects still have zero there,
# so fill those from the original - that is exactly what a link at this layout would produce,
# and leaving them zero would measure the relocation table rather than the code.
text_img = bytearray(B.image)
for i in range(TS):
    if B.reloc[i]:
        text_img[i] = ORIG_TEXT[i]
text_img = bytes(text_img)

# GEMDOS header: magic, text, data, bss, symbols, reserved, flags, absflag - in that order.
prg = bytearray()
prg += struct.pack(">HIIIIIIH", 0x601a, TS, DS, BS, 0, 0, 0, 0)
prg += text_img
prg += bytes(data_img)
prg += ORIG_RELOC

tok = sum(1 for i in range(TS) if text_img[i] == ORIG_TEXT[i])
hdr_ok = prg[:28] == PRG[:28]

print("SIMCITY.PRG            %d bytes" % len(PRG))
print("  header       28 bytes   %s" % ("identical" if hdr_ok else "DIFFERS"))
print("  TEXT     %6d bytes   %d identical (%.2f%%)" % (TS, tok, 100.0 * tok / TS))
print("  DATA     %6d bytes   %d filled (%.1f%%)" % (DS, sum(have), 100.0 * sum(have) / DS))
print("      by symbol  %6d bytes   %d identical (%.2f%%)  <- content, layout known"
      % (sym_cov, sym_ok, 100.0 * sym_ok / sym_cov if sym_cov else 0))
print("      by content %6d bytes   %d identical (%.2f%%)  <- layout assumed from the match"
      % (dcov, dok, 100.0 * dok / dcov if dcov else 0))
print("  reloc    %6d bytes   copied from the original, not reconstructed" % len(ORIG_RELOC))
print("\n  data objects that place exactly: %d of %d"
      % (sum(1 for o, n, s, m, _ in placed if o is not None and m == s),
         sum(1 for r in placed if r[0] is not None)))
for off, nm, n, same, blob in placed:
    if off is None:
        print("     %-14s %7d  NOT FOUND" % (nm, n))
    elif same != n:
        print("     %-14s %7d  at 0x%05x  %.1f%%" % (nm, n, off + 0x30000 + TS, 100.0 * same / n))

if OUT:
    os.makedirs(os.path.dirname(OUT) or ".", exist_ok=True)
    open(OUT, "wb").write(bytes(prg))
    diff = sum(1 for i in range(min(len(prg), len(PRG))) if prg[i] != PRG[i])
    print("\nwrote %s (%d bytes); %d bytes differ from the original (%.2f%% identical)"
          % (OUT, len(prg), diff, 100.0 * (len(PRG) - diff) / len(PRG)))
