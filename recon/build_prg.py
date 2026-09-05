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

Every relocated longword is RESOLVED from our own objects - the target computed from our
symbol addresses and written in the file's load-base-0 form, the way a linker would - rather
than copied out of the original.  What is left copied is 2000 bytes of TEXT, the fixups whose
8-char name two symbols share so nothing can say which one is meant.

The relocation table is NOT reconstructed - it is copied from the original, since our objects'
fixups can only be turned into a chain once the layout above is a real link rather than a
placement.  It is counted as "copied", never as reproduced.
"""
import bisect, collections, glob, io, os, re, struct, sys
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

_HDR = re.compile(r'^extern\s+[^;]*?\b(\w+)\s*(?:\[[^\]]*\])*\s*;\s*/\* (0x[0-9A-Fa-f]+)')
_exp = _json.load(open(os.path.join(REPO, "recon", "ghidra_export.json")))
_MANG = mangle_syms.build_map()
# Our own name for each global, by address.  Where it differs from the export's, the export's
# name is one we have RETIRED (cover_glyphs_min for minimap_coverage_glyphs) and must not go on
# claiming an 8-char key - it is not a name any object exports any more.
_OURNAME = {}
for _l in open(os.path.join(REPO, "include", "simcity.h")):
    _m = _HDR.match(_l)
    if _m:
        _OURNAME[int(_m.group(2), 16)] = _m.group(1)

# Every identifier our tree actually mentions.  An export name that appears nowhere in it is
# one we have retired - minimap_overlay_mask_bot became row 1 of minimap_overlay_masks - and a
# name no object exports must not go on claiming an 8-char key.
_USED = set()
for _d, _pat in ((os.path.join(REPO, "src"), "*.c"), (os.path.join(REPO, "src", "asm"), "*.s"),
                 (os.path.join(REPO, "include"), "*.h")):
    for _f in glob.glob(os.path.join(_d, _pat)):
        _USED.update(re.findall(r'[A-Za-z_]\w*', open(_f, errors="replace").read()))

_TRUNC = {}
for _g in _exp.get("globals", []):
    _a = int(_g["addr"], 16)
    if _OURNAME.get(_a, _g["name"]) != _g["name"]:
        continue
    if _g["name"] not in _USED:
        continue
    # Only DATA symbols can place a DATA span, and letting a BSS one share an 8-char key just
    # loses the DATA symbol: _g_sim_r is g_sim_rng at 0x580ce and g_sim_reset_flag in BSS.
    if not (0x30000 + TS <= _a < 0x30000 + TS + DS):
        continue
    _TRUNC.setdefault(("_" + _MANG.get(_g["name"], _g["name"]))[:8], set()).add(_a)
# The export names a symbol the way Ghidra does; our sources sometimes do not, because
# gen_unique_names had to break an 8-char collision (minimap_overlay_mask_bot is
# overl_mask_bot_min here, or the link would merge its storage with the glyph table).  The
# object exports OUR name, so key the table on that too - include/simcity.h carries the
# mapping already, as the address in each extern's trailing comment.
for _a, _n in _OURNAME.items():
    if 0x30000 + TS <= _a < 0x30000 + TS + DS:
        _TRUNC.setdefault(("_" + _MANG.get(_n, _n))[:8], set()).add(_a)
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


# ------------------------------------------------- resolve our own DATA relocations
# A pointer field in a data module is a relocated longword: the object holds only the addend,
# and the real value appears when the LINKER adds the section base.  Without that step every
# such field reads as a difference, which is a fact about this script, not about the
# reconstruction - so resolve them here from OUR objects' relocation entries and OUR symbol
# addresses.  Nothing is copied from the original: an entry we cannot resolve is left alone.
# An external fixup can only name a symbol some object DEFINES globally, and that is exactly
# what include/simcity.h declares - a static cannot be its target.  So the header settles a key
# first, and the export only fills in what the header does not cover.  _g_graph is claimed by
# five export names, four of which are statics in our tree and emit no symbol at all; only
# g_graph_bitmap can satisfy graph_plot_param's fd_addr.

_BYSYM = {}
for _a, _n in _OURNAME.items():
    _BYSYM.setdefault(("_" + _MANG.get(_n, _n))[:8], set()).add(_a)
_BYSYM = {k: v for k, v in _BYSYM.items() if len(v) == 1}
_EXPSYM = {}
for _g in _exp.get("globals", []) + _exp.get("functions", []):
    # Same retirement rule as the placement table: a name our tree never mentions is not a
    # name any object references, and letting it share an 8-char key only loses the one that
    # does.  This is what makes most of the ambiguous externs resolvable.
    if _g["name"] not in _USED:
        continue
    _EXPSYM.setdefault(("_" + _MANG.get(_g["name"], _g["name"]))[:8], set()).add(int(_g["addr"], 16))
for _k, _v in _EXPSYM.items():
    if _k not in _BYSYM:
        _BYSYM[_k] = _v
# and the same for the fixup targets: an object references OUR name for a symbol, which is
# not the export's wherever a collision had to be broken (g_pol2_fund_spent).
for _l in open(os.path.join(REPO, "include", "simcity.h")):
    _m = _HDR.match(_l)
    if _m:
        _BYSYM.setdefault(("_" + _MANG.get(_m.group(1), _m.group(1)))[:8], set()).add(int(_m.group(2), 16))
# The archives name their own routines, and build_image knows where each member went.  That
# is the only thing that can resolve a compiler-emitted call to ldiv, fpmul or fpltof: those
# names are in no source file, and are not what the export calls them either.
for _n, _a in B.libsyms.items():
    _BYSYM.setdefault(_n, set()).add(_a)
_BYSYM = {k: list(v)[0] for k, v in _BYSYM.items() if len(v) == 1}

_RTYPE_DATA, _RTYPE_TEXT, _RTYPE_BSS, _RTYPE_EXT, _RTYPE_LONG = 1, 2, 3, 4, 5


def _obj_syms(b, t2, d2, s2):
    """[(name, type, value)] straight off the object's symbol table"""
    sym = b[28 + t2 + d2:28 + t2 + d2 + s2]
    out = []
    for i in range(0, len(sym) - 13, 14):
        e = sym[i:i + 14]
        typ, val = struct.unpack(">HI", e[8:14])
        out.append((e[:8].rstrip(b"\0").decode("latin1"), typ, val))
    return out


def resolve_data_relocs(b, blob, base):
    """patch blob in place; base is where this object's DATA lands (None if unknown)"""
    _, t2, d2, b2, s2 = struct.unpack(">HIIII", b[:18])
    rel = b[28 + t2 + d2 + s2:28 + t2 + d2 + s2 + t2 + d2]
    if len(rel) < t2 + d2:
        return blob, 0
    syms = _obj_syms(b, t2, d2, s2)
    names = [x[0] for x in syms]
    # section-local symbols, so a text/bss addend can be named and then looked up
    sect = {_RTYPE_TEXT: 0x0200, _RTYPE_BSS: 0x0100}
    tab = {k: sorted([(v, n) for n, t, v in syms if (t & 0x8000) and (t & m)])
           for k, m in sect.items()}

    def by_section(kind, stored):
        rows = tab.get(kind) or []
        i = bisect.bisect_right(rows, (stored, chr(0x10FFFF))) - 1
        if i < 0:
            return None
        a = _BYSYM.get(rows[i][1])
        return None if a is None else a + (stored - rows[i][0])

    out = bytearray(blob)
    n = 0
    k = 0
    while k + 3 < d2:
        w1 = struct.unpack(">H", rel[t2 + k:t2 + k + 2])[0]
        if (w1 & 7) != _RTYPE_LONG:
            k += 2
            continue
        w2 = struct.unpack(">H", rel[t2 + k + 2:t2 + k + 4])[0]
        kind = w2 & 7
        stored = struct.unpack(">I", out[k:k + 4])[0]
        tgt = None
        if kind == _RTYPE_DATA:
            tgt = None if base is None else base + stored
        elif kind in (_RTYPE_TEXT, _RTYPE_BSS):
            tgt = by_section(kind, stored)
        elif kind == _RTYPE_EXT and (w2 >> 3) < len(names):
            a = _BYSYM.get(names[w2 >> 3])
            tgt = None if a is None else a + stored
        if tgt is not None and 0x30000 <= tgt < 0x30000 + TS + DS + BS:
            out[k:k + 4] = struct.pack(">I", tgt - 0x30000)
            n += 1
        k += 4
    return bytes(out), n


objs = []
for p in sorted(glob.glob(os.path.join(OBJDIR, "*.O"))):
    b = open(p, "rb").read()
    _, t2, d2, b2, s2 = struct.unpack(">HIIII", b[:18])
    if d2:
        objs.append((os.path.basename(p), b[28 + t2:28 + t2 + d2], data_defs(b, t2, d2, s2), b))

# Where an object's DATA lands, so a data-relative addend can be resolved: from a symbol whose
# address we know, else from the byte match the placement pass would make anyway.
fixed = 0
for i, (nm, blob, defs, b) in enumerate(objs):
    # Every symbol whose address we know votes for a base; the winner is the one most of them
    # agree on.  A single symbol is not enough - one whose address the export got wrong, or one
    # our module holds at a different offset than the original did, would move the whole object.
    votes = collections.Counter(_TRUNC[s] - off for off, s in defs if s in _TRUNC)
    # No majority means the object is not one contiguous run of the original at all - data.c
    # is a holding pen for data belonging to three different asm objects, and dropping its
    # whole blob at any one of their bases would bury the others.  Such an object gets no
    # base: the symbol pass still places each span it knows, and nothing else is claimed.
    base = None
    if votes:
        top, n = votes.most_common(1)[0]
        if 2 * n > sum(votes.values()):
            base = top
    if base is None and not votes:
        k = ORIG_DATA.find(blob)
        if k >= 0:
            base = DBASE + k
    raw = blob
    blob, n = resolve_data_relocs(b, blob, base)
    fixed += n
    objs[i] = (nm, blob, defs, b, base, bool(votes) and base is None, raw)

sym_cov = sym_ok = 0
for nm, blob, defs, _b, _base, _scattered, _raw in objs:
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
for nm, blob, defs, _b, _base, _scattered, _raw in objs:
    d2 = len(blob)
    # A base derived from a symbol whose address we know beats any byte search: the search
    # can only guess, and a repetitive art block gives it nothing to guess from.
    if _base is not None:
        placed.append((_base - DBASE, nm, d2, d2, blob))
        continue
    if _scattered:
        continue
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
        blob, _n = resolve_data_relocs(_b, _raw, DBASE + k)
        fixed += _n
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
# ---------------------------------------------- resolve the C and library TEXT fixups
# Same job resolve_data_relocs does for DATA: an object holds only the addend, and the value
# the FILE wants is the target minus the load base.  Without this the relocated fields in
# compiled code have to be copied out of the original, which is 17684 bytes of TEXT - a fifth
# of the segment - taken rather than produced.
_DATABASE = {}
for _nm, _blob, _defs, _b, _base, _sc, _raw in objs:
    if _base is not None:
        _DATABASE[_nm] = _base
for _off, _nm, _d2, _ok, _blob in placed:
    _DATABASE.setdefault(_nm, DBASE + _off)

tx_fixed = tx_left = tx_kept = 0
TXBAD = []
import collections as _c
TXWHY = _c.Counter()
for (_kind, _key, _), (_body, _spans) in B.objspans.items():
    _magic, t2, d2, b2, s2 = struct.unpack(">HIIII", _body[:18])
    rel = _body[28 + t2 + d2 + s2:28 + t2 + d2 + s2 + t2 + d2]
    if len(rel) < t2:
        continue
    names = [x[0] for x in _obj_syms(_body, t2, d2, s2)]
    syms = _obj_syms(_body, t2, d2, s2)
    sect = {2: 0x0200, 3: 0x0100}
    tab = {k: sorted([(v, n) for n, t, v in syms if (t & 0x8000) and (t & m)])
           for k, m in sect.items()}
    dbase = _DATABASE.get(os.path.basename(_key)) if _kind == "C" else None
    spans = sorted(_spans)

    def _place_of(toff):
        for so, sa, sn in spans:
            if so <= toff < so + sn:
                return sa + (toff - so)
        return None

    def _by_section(kind, stored):
        if kind == 2:                       # text-relative: our own placement says where
            return _place_of(stored)
        rows = tab.get(kind) or []          # bss: name the addend, then look the name up
        i = bisect.bisect_right(rows, (stored, chr(0x10FFFF))) - 1
        if i < 0:
            return None
        a = _BYSYM.get(rows[i][1])
        return None if a is None else a + (stored - rows[i][0])

    k = 0
    while k + 3 < t2:
        if (struct.unpack(">H", rel[k:k + 2])[0] & 7) != 5:
            k += 2
            continue
        at = _place_of(k)
        if at is None:                      # this routine was not placed from this object
            k += 4
            continue
        w2 = struct.unpack(">H", rel[k + 2:k + 4])[0]
        kind = w2 & 7
        stored = struct.unpack(">I", _body[28 + k:28 + k + 4])[0]
        tgt = None
        if kind == 0:
            # not a relocation: the longword is an absolute constant the object already
            # holds, so our own bytes stand and there is nothing to take from the original
            o = at - 0x30000
            B.filetext[o:o + 4] = B.image[o:o + 4]
            B.hasfile[o:o + 4] = b"\x01\x01\x01\x01"
            tx_kept += 1
            k += 4
            continue
        if kind == 1:
            tgt = None if dbase is None else dbase + stored
        elif kind in (2, 3):
            tgt = _by_section(kind, stored)
        elif kind == 4 and (w2 >> 3) < len(names):
            a = _BYSYM.get(names[w2 >> 3])
            tgt = None if a is None else a + stored
        if tgt is not None and 0x30000 <= tgt < 0x30000 + TS + DS + BS:
            o = at - 0x30000
            B.filetext[o:o + 4] = struct.pack(">I", tgt - 0x30000)
            B.hasfile[o:o + 4] = b"\x01\x01\x01\x01"
            tx_fixed += 1
            _w = struct.unpack(">I", ORIG_TEXT[o:o + 4])[0] + 0x30000
            if _w != tgt:
                TXBAD.append((at, os.path.basename(str(_key)), kind,
                              names[w2 >> 3] if kind == 4 and (w2 >> 3) < len(names) else "-",
                              tgt, _w))
        else:
            tx_left += 1
            TXWHY[("lib " if _kind == "lib" else "C   ") +
                  {1: "data", 2: "text", 3: "bss", 4: "extern"}.get(kind, "k%d" % kind)] += 1
        k += 4

for _r in TXBAD:
    print("  WRONG TARGET at %06x  %-12s kind=%d %-10s ours->%06x orig->%06x" % _r)
for _k, _v in sorted(TXWHY.items(), key=lambda x: -x[1]):
    print("     still copied: %-12s %d" % (_k, _v))
print("  TEXT fixups: %d resolved, %d already absolute, %d still copied"
      % (tx_fixed, tx_kept, tx_left))
text_img = bytearray(B.image)
for i in range(TS):
    if B.hasfile[i]:
        text_img[i] = B.filetext[i]     # our own value, moved to the file's load base
    elif B.reloc[i]:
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
