#!/usr/bin/env python3
"""build_image.py <objdir> [-o out.bin] - assemble the whole reconstructed TEXT segment at the
original's addresses and report how much of SIMCITY.PRG it reproduces byte for byte.

The per-function measure (recon/measure_hsc_match.py) scores the C modules and verify_asm.py
proves the hand-written ones, but neither answers the question the two together are for: how
much of the shipped program does the reconstruction actually rebuild?  This lays both sources
into one image at their real load addresses and diffs it against the original:

  * every C object in <objdir>, each defined function placed at the address of the original it
    is paired with (the same forward map measure_hsc_match.py uses, imported rather than
    re-derived, so the two reports cannot drift apart);
  * every routine in src/asm/*.s, assembled by verify_asm.py's machinery.

Relocated fields are counted separately rather than as matches.  Our objects still hold zero
there - the linker fills them in - so comparing them would just measure the relocation table.
They are reported as "linker-resolved" and, in the written image, taken from the original,
which is what a link at the original's layout would produce.

Anything neither source covers is a hole, and the biggest holes are listed: that list is the
remaining work, in address order, with the module each belongs to.
"""
import bisect, glob, io, json, os, re, struct, subprocess, sys, tempfile
from contextlib import redirect_stdout

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(REPO, "recon"))

OBJDIR = sys.argv[1]
OUT = None
if "-o" in sys.argv:
    OUT = sys.argv[sys.argv.index("-o") + 1]

# measure_hsc_match does its pairing at import time and prints its report; run it with the
# object directory in argv and its output swallowed, then borrow the maps it built.
sys.argv = ["measure_hsc_match", OBJDIR]
with redirect_stdout(io.StringIO()):
    import measure_hsc_match as M
import verify_asm as V

BASE = 0x30000
TEXT_END = 0x30000 + struct.unpack(">HIIII", open(
    os.path.join(REPO, "simcity", "SIMCITY.PRG"), "rb").read()[:18])[1]
SIZE = TEXT_END - BASE

orig = bytes(M.img[:SIZE])
image = bytearray(SIZE)
have = bytearray(SIZE)          # 1 = some source produced this byte
reloc = bytearray(SIZE)         # 1 = a relocated field, resolved by the linker
owner = {}                      # start address -> (name, size, kind)
filetext = bytearray(SIZE)      # the load-base-0 form of a longword we know to be an address
hasfile = bytearray(SIZE)       # 1 = filetext[i] is meaningful
# Where each OBJECT's text ended up, so build_prg can walk that object's relocation entries
# and resolve its fixups instead of copying their values out of the original.
# obj key -> (raw object bytes, [(offset in the object's text, placed address, length)])
objspans = {}
# The archive's own symbol names for the library routines, paired to where they were placed.
# LIBM calls it fpltof where the export calls it fp_ltof, so nothing else can resolve a call
# to one - and the compiler emits those calls, so they appear in no source file either.
libsyms = {}
_h = struct.unpack(">HIIII", open(os.path.join(REPO, "simcity", "SIMCITY.PRG"), "rb").read(18))
PROG_END = 0x30000 + _h[1] + _h[2] + _h[3]      # end of TEXT+DATA+BSS once loaded


def place(a, blob, mask, name, kind):
    off = a - BASE
    if off < 0 or off + len(blob) > SIZE:
        return
    for i, b in enumerate(blob):
        image[off + i] = b
        have[off + i] = 1
        if mask and mask[i]:
            reloc[off + i] = 1
    owner[a] = (name, len(blob), kind)


# ---------------------------------------------------------------- the C modules
for p in sorted(glob.glob(os.path.join(OBJDIR, "*.O"))):
    if os.path.basename(p).startswith("DATA"):
        continue
    text, funcs, mask = M.defined_text(p)
    items = sorted(funcs.items(), key=lambda kv: kv[1])
    src = None
    if os.path.exists(p[:-2] + ".C"):
        src = open(p[:-2] + ".C", errors="replace").read()
    for k, (n, off) in enumerate(items):
        g = M.FWD.get((os.path.basename(p), n))
        if g is None:
            cands = M.REV.get(n, [])
            if len(cands) > 1 and src is not None:
                cands = [c for c in cands
                         if re.search(r"\b%s\b" % re.escape(M.MMAP.get(c, c)), src)]
            if len(cands) != 1:
                continue
            g = cands[0]
        if g not in M.addr:
            continue
        end = items[k + 1][1] if k + 1 < len(items) else len(text)
        size = end - off
        if size < 4:
            continue
        osz = M.orig_size(M.addr[g]) or size
        n = min(size, osz)
        place(M.addr[g], text[off:off + n], mask[off:off + n], g, "C:" + os.path.basename(p))
        objspans.setdefault(("C", p, None), [open(p, "rb").read(), []])[1].append(
            (off, M.addr[g], n))

# ---------------------------------------------------------------- the asm modules
syms = V.symbol_table()
for p in sorted(glob.glob(os.path.join(REPO, "src", "asm", "*.s"))):
    funcs = list(V.functions(p))
    if not funcs:
        continue
    defined = set()
    for name, a, ln, body in funcs:
        defined.add(name)
        defined |= {m.group(1) for m in (V.LABEL.match(l) for l in body) if m}
    prelude = "".join("\t.set %s,0x%x\n" % (n, a) for n, a in syms.items() if n not in defined)
    srclines = [prelude, "\t.text"] + V.preamble(p)
    for name, a, ln, body in sorted(funcs, key=lambda f: f[1]):
        srclines.append("\t.org 0x%x" % a)
        srclines.extend(body)
    with tempfile.TemporaryDirectory() as td:
        s, o, e, b = td + "/a.s", td + "/a.o", td + "/a.elf", td + "/a.bin"
        open(s, "w").write("\n".join(srclines) + "\n")
        r = subprocess.run([V.AS, "-m68000", "-o", o, s], capture_output=True, text=True)
        if r.returncode:
            print("  ASM FAILED: %s\n    %s" % (p, r.stderr.strip().splitlines()[-1][:120]))
            continue
        r = subprocess.run([V.LD, "-Ttext=0", "-e", "0", "-o", e, o],
                           capture_output=True, text=True)
        if r.returncode:
            print("  LD FAILED: %s\n    %s" % (p, r.stderr.strip().splitlines()[-1][:120]))
            continue
        subprocess.run([V.OBJCOPY, "-O", "binary", "--only-section=.text", e, b], check=True)
        img = open(b, "rb").read()
    # Which longwords in this module are ADDRESSES?  Assemble it again with every program
    # symbol moved by +16MB - far enough that no operand changes size, so the layout is
    # untouched - and a longword that moves with it is one.  Two variants, because they catch
    # different things: linking at 0 moves only the symbols in the prelude (globals and other
    # modules), while linking 16MB up moves the module's OWN labels too, which is what a jump
    # table of local labels needs.  The second variant cannot always be built - a PC-relative
    # reference to a hardware address does not survive moving the section - so take the union
    # of whichever ones assemble.  The value written is our own, minus the load base; nothing
    # here is read from the original.
    PROBE = 0x1000000
    # A symbol that lives in THIS module must not be moved even if the prelude names it -
    # gfxio.s reaches draw_line with bsr.w, and a 16-bit displacement cannot span 16MB.
    # The test is the module's whole span, because a routine can sit in its preamble
    # rather than its function list and still be one of its own.
    _lo = min(a for _n, a, _l, _b in funcs)
    _hi = max(a + ln for _n, a, ln, _b in funcs)
    def _mine(v):
        return _lo <= v < _hi
    pre2 = "".join("\t.set %s,0x%x\n" % (n, a + PROBE if BASE <= a < PROG_END and not _mine(a)
                                          else a)
                   for n, a in syms.items() if n not in defined)
    src2 = [pre2, "\t.text"] + V.preamble(p)
    for name, a, ln, body in sorted(funcs, key=lambda f: f[1]):
        src2.append("\t.org 0x%x" % a)
        src2.extend(body)
    # The second variant moves the module's own symbols as well, since the whole section moves
    # with them; that is what a reference INSIDE the module needs.  It cannot always be built,
    # so the first variant - which keeps the section at 0 and therefore must leave the module's
    # own symbols alone - is what the rest fall back on.
    preB = "".join("\t.set %s,0x%x\n" % (n, a + PROBE if BASE <= a < PROG_END else a)
                   for n, a in syms.items() if n not in defined)
    srcB = [preB, "\t.text"] + V.preamble(p)
    for name, a, ln, body in sorted(funcs, key=lambda f: f[1]):
        srcB.append("\t.org 0x%x" % a)
        srcB.extend(body)
    # A third: keep the section at 0 and move ONLY the module's own symbols.  That reaches an
    # intra-module reference for a module where moving the whole section will not assemble.
    preC = "".join("\t.set %s,0x%x\n" % (n, a + PROBE if _mine(a) else a)
                   for n, a in syms.items() if n not in defined)
    srcC = [preC, "\t.text"] + V.preamble(p)
    for name, a, ln, body in sorted(funcs, key=lambda f: f[1]):
        srcC.append("\t.org 0x%x" % a)
        srcC.extend(body)
    ownsyms = {a for _n, a, _l, _b in funcs}
    probes = []
    for tbase, text in ((0, src2), (PROBE, srcB), (0, srcC)):
        with tempfile.TemporaryDirectory() as td:
            s, o, e, b = td + "/a.s", td + "/a.o", td + "/a.elf", td + "/a.bin"
            open(s, "w").write("\n".join(text) + "\n")
            if subprocess.run([V.AS, "-m68000", "-o", o, s],
                              capture_output=True).returncode:
                continue
            if subprocess.run([V.LD, "-Ttext=0x%x" % tbase, "-e", "0", "-o", e, o],
                              capture_output=True).returncode:
                continue
            subprocess.run([V.OBJCOPY, "-O", "binary", "--only-section=.text", e, b],
                           check=True)
            probes.append(open(b, "rb").read())
    for name, a, ln, body in funcs:
        place(a, img[a:a + ln], None, name, "asm:" + os.path.basename(p))
        for i in range(ln - 3):
            L = struct.unpack(">I", img[a + i:a + i + 4])[0]
            if not (BASE <= L < PROG_END):
                continue
            # A reference to one of the module's OWN entry points cannot be probed at all -
            # the label takes its value from .org, so only moving the whole section moves it,
            # and for three modules that will not assemble.  But their addresses are known
            # exactly, so match on them: `jmp aes_call.l` inside libgem.s is such a reference.
            if L not in ownsyms and not any(
                    len(pb) >= a + i + 4
                    and struct.unpack(">I", pb[a + i:a + i + 4])[0] - L == PROBE
                    for pb in probes):
                continue
            off = a + i - BASE
            filetext[off:off + 4] = struct.pack(">I", L - BASE)
            hasfile[off:off + 4] = b"\x01\x01\x01\x01"

# ---------------------------------------------------------------- the libraries
# A fifth of the TEXT segment is library code, and every one of those libraries is in the
# tree: the dLibs crt0 and libc, GEM Fast 1.3's AES/VDI bindings, and LIBM's FFP routines.
# They are not reconstruction targets - the shipped bytes ARE these objects - so place them
# from the archives, pairing each member's defined symbols to the original by name.  Anything
# a C or asm module already covers wins; the library only fills what is still empty.
import extract_lib

ARCHIVES = ["tools/sozobon/LIB/DLIBS.A", "tools/sozobon/LIB/LIBM.A",
            "tools/sozobon/GEMFST13/AESFAST.A", "tools/sozobon/GEMFST13/VDIFAST.A",
            "tools/sozobon/GEMFST12/LIB/AESFAST.A", "tools/sozobon/GEMFST12/LIB/VDIFAST.A"]
LIB_OBJS = ["tools/sozobon/LIB/DSTART.O"]

def lib_members():
    for rel in ARCHIVES:
        p = os.path.join(REPO, rel)
        if not os.path.exists(p):
            continue
        for name, body in extract_lib.members(p):
            yield "%s(%s)" % (os.path.basename(rel), name), body
    for rel in LIB_OBJS:
        p = os.path.join(REPO, rel)
        if os.path.exists(p):
            yield os.path.basename(rel), open(p, "rb").read()

# DRI symbols are truncated to eight characters INCLUDING the leading underscore, so the
# archive calls form_error "_form_er" and nothing pairs by plain name.  Index the originals
# by that truncation, and drop any truncation two originals share - a wrong pairing would
# stamp one routine's bytes over another's address and read as a mismatch in a third place.
TRUNC = {}
for g in M.addr:
    TRUNC.setdefault(("_" + g)[:8], []).append(g)
AMBIG = {k: v for k, v in TRUNC.items() if len(v) > 1}
TRUNC = {k: v[0] for k, v in TRUNC.items() if len(v) == 1}


def disambiguate(nm, blob, mk):
    """which of several originals sharing this 8-char truncation is this member?

    graf_mouse and graf_movebox are both "_graf_mo", so the name alone cannot say which
    routine an archive member holds.  Compare the bytes: exactly one of the candidates is
    the code in the member.  Only used for LIBRARY placement, where the question is which
    shipped routine a library object IS, not whether our reconstruction is right."""
    best = None
    for g in AMBIG.get(nm, []):
        a = M.addr[g]
        n = min(len(blob), M.orig_size(a) or len(blob))
        if n < 2 or a - BASE + n > SIZE:
            continue
        cmpn = [i for i in range(n) if not mk[i]]
        if not cmpn:
            continue
        same = sum(1 for i in cmpn if blob[i] == orig[a - BASE + i])
        if best is None or same > best[1]:
            best = (g, same, len(cmpn))
    return best[0] if best and best[1] == best[2] else None

def lib_mask(body, ts, ds, ss):
    """which bytes of a member's text are relocated fields the linker fills in"""
    rel = body[28 + ts + ds + ss:28 + ts + ds + ss + ts + ds]
    mask = bytearray(ts)
    i = 0
    while 2 * i < ts and 2 * i < len(rel):
        rw = struct.unpack(">H", rel[2 * i:2 * i + 2])[0]
        t = rw & 7
        if t == 5:
            mask[2*i:2*i+4] = b"\x01\x01\x01\x01"
            i += 2
            continue
        if t in (1, 2, 3, 4, 6):
            mask[2*i:2*i+2] = b"\x01\x01"
        i += 1
    return bytes(mask)


placed_lib = 0
for who, body in lib_members():
    ts, ds, bs, ss = struct.unpack(">IIII", body[2:18])
    text = body[28:28 + ts]
    mask = lib_mask(body, ts, ds, ss)
    defs = extract_lib.symbols(body)
    for k, (nm, off) in enumerate(defs):
        end = defs[k + 1][1] if k + 1 < len(defs) else ts
        g = (M.addr.get(nm.lstrip("_")) is not None and nm.lstrip("_")) or TRUNC.get(nm)
        if g is None:
            g = disambiguate(nm, text[off:off + 64], mask[off:off + 64])
        a = M.addr.get(g) if g else None
        if a is None:
            continue
        # Take the ORIGINAL routine's size, not the span to the next symbol in the member:
        # vdicntl1.o has a symbol four bytes into v_opnvwk, and stopping there would leave
        # the other 62 bytes of it unplaced.
        osz = M.orig_size(a)
        n = min(osz, ts - off) if osz else end - off
        if n < 2 or have[a - BASE]:              # already covered by C or asm
            continue
        place(a, text[off:off + n], mask[off:off + n], g, "lib:" + who)
        objspans.setdefault(("lib", who, None), [body, []])[1].append((off, a, n))
        # Only a member we actually PLACED: pairing a member we skipped can be wrong, and
        # AESFAST has an aes_call of its own that is not the aes_call libgem.s defines.
        libsyms.setdefault(nm, set()).add(a)
        placed_lib += n
libsyms = {k: list(v)[0] for k, v in libsyms.items() if len(v) == 1}
print("library code placed : %d bytes" % placed_lib)

# ---------------------------------------------------------------- the reckoning
covered = sum(have)
relocd = sum(1 for i in range(SIZE) if have[i] and reloc[i])
cmpable = covered - relocd
ok = sum(1 for i in range(SIZE) if have[i] and not reloc[i] and image[i] == orig[i])

print("TEXT segment        : %d bytes (0x%05x-0x%05x)" % (SIZE, BASE, TEXT_END))
print("reconstructed       : %d bytes (%.1f%%)   %d routines"
      % (covered, 100.0 * covered / SIZE, len(owner)))
print("  linker-resolved   : %d bytes (relocated fields, not compared)" % relocd)
print("  compared          : %d bytes" % cmpable)
print("  byte-identical    : %d  (%.2f%% of compared, %.1f%% of TEXT)"
      % (ok, 100.0 * ok / cmpable, 100.0 * ok / SIZE))
print("not reconstructed   : %d bytes (%.1f%%)" % (SIZE - covered, 100.0 * (SIZE - covered) / SIZE))

# the biggest runs we do not produce at all
holes, i = [], 0
while i < SIZE:
    if have[i]:
        i += 1; continue
    j = i
    while j < SIZE and not have[j]:
        j += 1
    holes.append((j - i, i + BASE))
    i = j
holes.sort(reverse=True)
if holes:
    A = sorted(M.addr.values()); BY = {v: k for k, v in M.addr.items()}
    print("\nlargest gaps (nothing emitted):")
    for n, a in holes[:15]:
        k = bisect.bisect_right(A, a) - 1
        who = BY[A[k]] if k >= 0 else "?"
        print("   0x%05x  %6d bytes   in/after %s" % (a, n, who))

# the routines we do emit but that still differ
bad = []
for a, (name, n, kind) in owner.items():
    off = a - BASE
    d = sum(1 for i in range(off, min(off + n, SIZE))
            if not reloc[i] and image[i] != orig[i])
    if d:
        bad.append((d, name, kind, a, n))
bad.sort(reverse=True)
by_kind = {}
for a, (name, n, kind) in owner.items():
    off = a - BASE
    k = kind.split(":")[0]
    tot_k, ok_k = by_kind.setdefault(k, [0, 0])
    for i in range(off, min(off + n, SIZE)):
        if not reloc[i]:
            tot_k += 1
            ok_k += image[i] == orig[i]
    by_kind[k] = [tot_k, ok_k]
print("\nby source:")
for k in sorted(by_kind):
    t, o = by_kind[k]
    print("   %-4s %7d bytes compared  %7d identical  (%.2f%%)" % (k, t, o, 100.0 * o / t))

if bad:
    print("\nreconstructed but not byte-identical (%d routines, %d bytes):"
          % (len(bad), sum(b[0] for b in bad)))
    for d, name, kind, a, n in bad[:25]:
        print("   %-28s 0x%05x %5d bytes  %5d differ  %s" % (name, a, n, d, kind))

if OUT:
    for i in range(SIZE):                    # relocated fields: what a link would write
        if have[i] and reloc[i]:
            image[i] = orig[i]
    os.makedirs(os.path.dirname(OUT) or ".", exist_ok=True)
    open(OUT, "wb").write(bytes(image))
    print("\nwrote %s (%d bytes)" % (OUT, SIZE))
