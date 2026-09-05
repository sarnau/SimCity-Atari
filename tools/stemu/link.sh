#!/bin/zsh
# link.sh - EXPERIMENTAL: try to compile the C/data modules to Sozobon .o and link a
# SIMCITY.PRG under stemu (dLibs crt0 + libraries).  This is the "runnable build"
# track, separate from the compile-check `make check`.  The hand-asm (src/asm/*.s,
# GNU-as syntax) is NOT yet in the link, so expect unresolved asm symbols on the
# first pass - that list IS the deliverable (the asm boundary to close next).
set -e
REPO="${REPO:-$(cd "$(dirname "$0")/../.." && pwd)}"
export REPO
SOZO="$REPO/tools/sozobon"
WORK="${WORK:-$REPO/build/link}"
DRIVE="$WORK/c"
STEMU="$REPO/tools/stemu/stemu"

make -s -C "$REPO/tools/stemu" stemu

rm -rf "$WORK"; mkdir -p "$DRIVE/SOZOBON"
cp -R "$SOZO/BIN" "$DRIVE/SOZOBON/BIN"
cp -R "$SOZO/INCLUDE" "$DRIVE/SOZOBON/INCLUDE"
mkdir -p "$DRIVE/SOZOBON/LIB"; cp "$SOZO/LIB/"* "$DRIVE/SOZOBON/LIB/"
# GEM Fast 1.3, not 1.2: build_image pairs the shipped bindings against GEMFST13 first, so
# that is the build this binary was linked with.  1.2 members are a different size.
cp "$SOZO/GEMFST13/AESFAST.A" "$SOZO/GEMFST13/VDIFAST.A" "$DRIVE/SOZOBON/LIB/"
cp "$SOZO/BIN/MAKE.TTP" "$DRIVE/MAKE.TTP"
# The HSC hcc/jas in tools/hsc ARE the toolchain that reproduces the binary; the stock
# Sozobon BIN is a different build and compiles different code (it does not expand
# osbind.h's trap macros, so every Physbase()/Setpallete() becomes a call to a wrapper
# that the shipped binary does not have).  Overlay them so this build compiles what the
# byte-exact one does.
cp "$REPO/tools/hsc/HCC.TTP" "$DRIVE/SOZOBON/BIN/"   # hcc only: the HSC jas
# rejects the gnuas_to_jas output, which is written for the stock assembler.

# stage the 8.3 source tree (reuse the check-build generator for the sources+headers)
python3 "$REPO/recon/gen_atari_build.py" "$DRIVE" >/dev/null

# strrchr.o and lmath.o are not at the end of the original's TEXT, they are at 0x31a6c and
# 0x31b7e - between the early asm objects.  LD appends archive members after every explicit
# object, so left in DLIBS.A they displace everything from 0x31a6c on, which is 91.6% of TEXT.
# Extract them as objects of their own and list them in the sequence instead; the archive is
# still linked for anything else, and will not supply them again because they are already
# defined by the time it is searched.
python3 "$REPO/recon/extract_lib.py" "$SOZO/LIB/DLIBS.A" "$DRIVE" strrchr.o lmath.o >/dev/null
# The same goes for the other 23 members the link pulls.  They are the last 2564 bytes of TEXT
# and the file selector (ASM13) is interleaved among them, so leaving them to the archives -
# which LD appends in its own order, after every explicit object - cannot reproduce that.
# fpconv.o is NOT among them.  The tree's build of that member differs from the shipped one in
# four bytes - an add.l where the shipped code shifts, two addq.w against addq.l, and a compare
# against the wrong register in fp_ftoul - and LD pulls a member whole, so src/asm/ffp.s carries
# all four of its routines (ASM14) and the member is not linked at all.
python3 "$REPO/recon/extract_lib.py" "$SOZO/LIB/LIBM.A" "$DRIVE" \
        fpcmp.o fpdiv.o fpadd.o fpmul.o >/dev/null
python3 "$REPO/recon/extract_lib.py" "$SOZO/GEMFST13/AESFAST.A" "$DRIVE" \
        aesappl1.o aesappl2.o aesevnt2.o aesform1.o aesform3.o aesgraf2.o aesgraf3.o \
        aesmenu1.o aesobjc1.o aesobjc2.o aesrsrc1.o aeswind1.o aeswind2.o aescomn.o >/dev/null
python3 "$REPO/recon/extract_lib.py" "$SOZO/GEMFST13/VDIFAST.A" "$DRIVE" \
        vdiattr1.o vdicntl1.o vdioutp1.o vdicomn.o >/dev/null
# .LB, not .O: recon/build_image.py globs the drive for "*.O" and would read these as C objects
# of ours, which puts 52 wrong bytes in the byte-exact image.  (The five FP*.O are exempt -
# gen_atari_build stages those for build_prg on purpose, and the link can use the same files.)
for f in "$DRIVE"/STRRCHR.O "$DRIVE"/LMATH.O "$DRIVE"/AES*.O "$DRIVE"/VDI*.O; do
    [ -e "$f" ] && mv "$f" "${f%.O}.LB"
done

# translate the hand-asm into one Sozobon-jas unit (ASMJAS.S) and stage it in the drive.
# ASM_ONLY selects which modules to include (the ones that assemble cleanly under JAS);
# empty ASM_ONLY = all six.  See docs/RUNNABLE-BUILD.md Blocker #2.
# rng/mouse/geom/render/connect/sched translate to jas (ASMJAS.S); sound.s can't be translated
# (byte-exact-layout driver) so it is reconstructed as a verbatim dc.b region by gen_sound.py
# (SNDREG.S).  All modules are now real, so nothing needs the --stub-rest link-stubs.  sched.s is
# the cooperative context switch (task_yield/task_resume) - without it the green-thread scheduler
# can't actually switch stacks and no game task ever runs.
# The sound region is APPENDED into ASMJAS.S (one combined asm object) rather than linked as a
# separate .o - Sozobon LD caps the object table at 46 and a 47th overflows it.
# ffp.s is deliberately NOT in this list, and adding it is a regression - measured, not
# assumed: the link stays clean (0 undefined, no new double-defs) and grows 224 bytes of
# UNREACHABLE code.  hcc emits calls to the library's own entry points, `fpltof`/`fpftol`, not
# to fp_itof/fp_ftoi, so ffp.s's three routines link in under their own names (_fp_ulto,
# _fp_ftoi, _fp_ftou) with nothing referencing them.  They cannot displace the archive's copies
# either: an archive member is all-or-nothing, and fpconv.o also holds fp_itof, which ffp.s does
# not reconstruct - so fpconv.o is pulled whatever we do, and renaming ours to match would only
# turn the waste into a Double def.  ffp.s exists for build_prg, which places it instead of the
# archive and is how the last 4 bytes of the byte-exact image close.
ASM_ONLY="${ASM_ONLY-rng,mouse,geom,mem,power,gfxio,render,connect,sched,libc,libgem,ffp}"
# libgem.s and libc.s reconstruct 14 routines that DLIBS.A/AESFAST.A/VDIFAST.A also supply, and
# the link carried both copies: the reconstruction exists so build_prg can lay down those bytes,
# but nothing in the tree calls them - they are only reached from inside the library members,
# which bring their own.  ASMJAS.S is one object, so LD cannot drop them; skip them at
# translation instead.  460 bytes.  (This does NOT touch src/asm/*.s, so the byte-exact
# reproduction is unaffected.)  aes_call/aes_call2 STAY: fselex_tail calls aes_call2, and
# aes_call2 ends with a `lea -0x3a(%pc)` that reaches back into aes_call, so the pair is
# inseparable and cannot be redirected to aescomn.o's copy (its symbols carry no underscore,
# and renaming ours renumbers mangle_syms' whole _Qnnn series - see libgem.s).
ASM_SKIP="${ASM_SKIP-graf_movebox,aes_tailA,aes_tailB,vdi_1in,vdi_0in,vdi_ptsin,vdi_ctrl,\
apinit_tail,aptrec_tail,evntmu_tail,rsrcga_tail,aescall_tail,i_ldiv,i_lmul,\
aes_call,aes_call2}"
# The hand-asm goes out as the THIRTEEN objects the original had, not as one unit: an object
# is a contiguous span of TEXT, and recon/asm_objects.json records the spans that no C object
# and no archive member owns.  Our src/asm split is not that split (render.s alone spreads over
# five of them), so the cut is by ADDRESS.  Routines that fall in no span belong to library
# members in the original and land in ASM99.
python3 "$REPO/recon/gnuas_to_jas.py" --split "$REPO/recon/asm_objects.json" "$DRIVE" \
        --only "$ASM_ONLY" --skip "$ASM_SKIP"
# ASM12 is the sound driver followed by the Line-A mouse routines.  sound.s cannot be
# translated (byte-exact-layout driver), so its half comes from gen_sound.py's verbatim dc.b
# region, ahead of the mouse routines because its addresses are lower.
python3 - "$DRIVE" <<'PYSND'
import sys, os, subprocess
d, f = sys.argv[1], os.path.join(sys.argv[1], "ASM12.S")
blob = subprocess.run([sys.executable, os.path.join(os.environ["REPO"], "recon", "gen_sound.py")],
                      capture_output=True, text=True).stdout
# read in text mode, so the split is on "\n" whatever the file carries
mouse = open(f).read().split("\n", 1)[1] if os.path.exists(f) else ""
open(f, "w", newline="").write("\t.text\n" + blob + mouse)
PYSND

# ASM99 stays an object of its own.  It holds aes_call/aes_call2, which the original takes
# from aescomn.o - and fselex_tail (in ASM13) calls aes_call2 with a 6-byte absolute jsr.
# Folded into ASM13 that call becomes an intra-unit 4-byte bsr, and the routine comes out two
# bytes short; a separate object keeps it external, and external means absolute long.
# de-collide 8-char symbols in the asm too, with the SAME map the C staging uses.
# (Read the file BEFORE opening it for write - open(f,'w') truncates first.)
python3 - "$DRIVE" <<'PYMANGLE'
import sys, os, glob
sys.path.insert(0, os.path.join(os.environ["REPO"], "recon"))
import mangle_syms
mp = mangle_syms.build_map()
for f in sorted(glob.glob(os.path.join(sys.argv[1], "ASM*.S"))):
    s = open(f).read()
    open(f, "w", newline="").write(mangle_syms.apply_asm(s, mp))
PYMANGLE

# overwrite MAKEFILE with a compile-to-.o + link recipe
python3 - "$DRIVE" <<'PY'
import sys, os, glob, struct
drive = sys.argv[1]
# RCI.O is 170 bytes of dead code: rci.c holds one static, apply_valve, that nothing calls -
# it documents the demand-valve maths the shipped binary does inside sim_frame, and its
# routines pair to nothing in that binary.  Compile-checked by `make check` either way.
DEAD = {"RCI"}
mods = sorted(os.path.splitext(os.path.basename(p))[0] for p in glob.glob(os.path.join(drive, "*.C")))
mods = [m for m in mods if m not in DEAD]
B = r"C:\SOZOBON\BIN"; L = r"C:\SOZOBON\LIB"
out = ["B = %s" % B, "L = %s" % L, "", "link :"]
# hcc only: top123 is a HOST binary and cannot run inside the emulator, so the optimiser
# pass happens between two makefiles.  Skipping it was costing 9314 bytes of TEXT - the
# whole difference between this link and the shipped size.
# NO_COPY_PROTECTION=1 (or any other -D in HCCDEFS) is passed to every module - see the note
# on the macro in include/simcity.h.  Empty by default, and it has to stay that way for the
# link to be the shipped binary.
defs = os.environ.get("HCCDEFS", "")
if os.environ.get("NO_COPY_PROTECTION"):
    defs = (defs + " -DNO_COPY_PROTECTION").strip()
if defs:
    print("  hcc defines: %s  (this build is NOT the shipped binary)" % defs)
for m in mods:                                   # (CC driver spawns processes; stemu has no Pexec)
    out.append("\t$B\\ECHO.TTP %s" % m)
    out.append("\t-$B\\HCC.TTP %s%s.C" % (defs + " " if defs else "", m))
out.append("\t$B\\ECHO.TTP HCC_DONE")
open(os.path.join(drive, "MAKEFILE"), "w").write("\n".join(out) + "\n")


# pass C is a THIRD makefile, because LDFILE cannot be written until the objects exist: an
# object that turns out to be empty has to be left out, and there is no room to carry it.
open(os.path.join(drive, "MAKEFILE3"), "w").write(
    "B = %s\nL = %s\n\nlink :\n\t$B\\ECHO.TTP LINKING\n"
    "\t-$B\\LD.TTP -b -m -o SIMCITY.PRG -f LDFILE\n\t$B\\ECHO.TTP LINK_DONE\n" % (B, L))
# crt0 comes from src/asm/libc.s now (_start/chkstk/dlibs_version), not DSTART.O
print("link MAKEFILE: %d modules" % len(mods))
PY

CONOUT="$WORK/conout.txt"
# pass A: hcc for every module
"$STEMU" -d "$DRIVE" 'C:\MAKE.TTP' >"$CONOUT" 2>&1 || true

# host pass: the same optimiser the verified build uses.  Without it the link came out
# 9314 bytes of TEXT over the shipped size - hcc alone does not do the peephole and
# register work that top123 does, and that difference IS the whole size gap.
TOP="$REPO/tools/top123/top123"
make -s -C "$REPO/tools/top123" >/dev/null 2>&1 || true
opt=0; skip=0
for f in "$DRIVE"/*.s; do
    [ -e "$f" ] || continue
    m="$(basename "$f" .s)"
    src="$(python3 -c "
import sys,glob,os
for p in glob.glob('$REPO/src/*.c'):
    b=os.path.basename(p)[:-2]
    if b[:8].upper()==sys.argv[1].upper(): print(p); break" "$m")"
    [ -n "$src" ] && python3 "$REPO/recon/tag_register_hints.py" "$src" "$f"
    if "$TOP" "$f" "$DRIVE/$m.SO" >/dev/null 2>&1; then
        python3 "$REPO/recon/fix_dbf_copies.py" "$DRIVE/$m.SO"
        opt=$((opt+1))
    else
        cp "$f" "$DRIVE/$m.SO"; skip=$((skip+1))     # unoptimised, but still links
    fi
done
echo "  top123: $opt optimised, $skip passed through" >>"$CONOUT"

# Pack adjacent objects into one, to fit Sozobon LD's sixty-entry file table.  This is done on
# the ASSEMBLY, after hcc and top123 - concatenating two jas units gives one object whose text
# is A's then B's and whose data is A's then B's, which is exactly what the linker would have
# produced from the two separately, so it is byte-neutral for any pair that is ADJACENT in the
# original's order.  (Merging the C SOURCES instead is not: hcc flushes a module's string pool
# last, so A's strings would move behind B's code.)
# The six data-only modules are folded into the module that follows them.  Guaranteed
# byte-neutral: they have no code, so no call can change encoding, and their data still
# precedes the other's.  That buys the LDFILE entries for strrchr.o and lmath.o.
# (Merging modules that DO have code is not free - a call between two modules in one unit
# becomes a 4-byte bsr where the original has a 6-byte absolute jsr.  Measured: merging the
# nine C runs took the link 272 bytes SMALLER and moved it away from the original.)
MERGE="${MERGE-CRT0DATA,FRONTEND;BLITMASK,BOOT;TILEANIM,ASM07;TOOLART,EDIT_WIN;MINIMASK,GRAPHS;LINECOL,SPRITES;OBJTREE,WINDOW;FILEUTIL,DIALOG,ASM02;SIM_INIT,MAP_VIEW;DISASTER,TRAFFIC,TERRAFOR,HISTORY;EVALUATI,OVERLAYS,MAPSCAN;ASM05,BRIDGE;SPECIAL_,SCHEDULE;ASM06,FINANCE;BUDGET_D,CITYFILE,PROTECTI;WINDOW_E,FORMAT,BUILD}"
if [ -n "$MERGE" ]; then
python3 - "$DRIVE" "$MERGE" <<'PYMERGE'
import sys, os, re
drive, spec = sys.argv[1], sys.argv[2]
for group in spec.split(";"):
    names = group.split(",")
    if len(names) < 2:
        continue
    def unit(n):
        for ext in (".SO", ".S"):
            p = os.path.join(drive, n + ext)
            if os.path.exists(p):
                return p
        return None
    head = unit(names[0])
    if head is None:
        sys.exit("MERGE: no unit for %s" % names[0])
    body = open(head).read()
    absorbed = []
    for n in names[1:]:
        u = unit(n)
        if u is None:
            sys.exit("MERGE: no unit for %s" % n)
        # hcc numbers its local labels L1, L2, ... per module, so two modules in one unit
        # collide - and JAS does not diagnose a duplicate label, it runs off into the weeds
        # and stemu reports a wild PC.  Prefix with the WHOLE module name: SPRITES and SPRITEDR
        # share their first four characters, and a truncated prefix collides all over again.
        text = re.sub(r'(?<![\w.])L(\d+)(?![\w.])', r'%s_L\1' % n, open(u).read())
        body += "\n" + text
        absorbed.append(n)
    # Write the packed unit BESIDE the originals, never over them: recon/build_prg.py reads
    # this same drive's *.O to place each object's data at its original address, and it needs
    # the objects unmerged.  The link gets the .LO built from this .MS; build_prg gets the .O.
    ms = os.path.join(drive, names[0] + ".MS")
    open(ms, "w", newline="").write(body)
    open(os.path.join(drive, "MERGED.TXT"), "a").write(
        "%s %s\n" % (names[0], " ".join(absorbed)))
    print("  packed %s -> %s" % (" + ".join(names), os.path.basename(ms)))
PYMERGE
fi

# MAKEFILE2 is written HERE, not with the others: MERGE has just folded units together and
# deleted the ones it absorbed, and asking JAS for a file that is not there does not fail
# cleanly - it runs off into the weeds and stemu reports a wild PC, taking the rest of the
# pass with it.  Assemble what exists.
python3 - "$DRIVE" <<'PYMK2'
import sys, os, glob
drive = sys.argv[1]
B = r"C:\SOZOBON\BIN"; L = r"C:\SOZOBON\LIB"
out = ["B = %s" % B, "L = %s" % L, "", "link :"]
for p in sorted(glob.glob(os.path.join(drive, "*.SO"))):
    m = os.path.splitext(os.path.basename(p))[0]
    out.append("\t-$B\\JAS.TTP -o %s.O %s.SO" % (m, m))
# .JO, not .O: build_image globs the drive for "*.O" and takes the hand-asm from src/asm/*.s
# instead, assembled byte-exact by m68k-elf-as.  An ASM*.O here would be read as a C object.
for p in sorted(glob.glob(os.path.join(drive, "ASM*.S"))):
    m = os.path.splitext(os.path.basename(p))[0]
    out.append("\t-$B\\JAS.TTP -o %s.JO %s.S" % (m, m))
for p in sorted(glob.glob(os.path.join(drive, "*.MS"))):
    m = os.path.splitext(os.path.basename(p))[0]
    out.append("\t-$B\\JAS.TTP -o %s.LO %s.MS" % (m, m))
cmds = out[4:]
# Sozobon MAKE runs only about the first thirty commands of a target and then stops, without
# saying so - the tail of the pass simply never happens and the link fails later on missing
# objects.  Chunk the assembly into makefiles of 25.
CH = 25
parts = [cmds[i:i + CH] for i in range(0, len(cmds), CH)] or [[]]
for k, part in enumerate(parts, 1):
    open(os.path.join(drive, "MAKEFILE2_%d" % k), "w").write(
        "\n".join(["B = %s" % B, "L = %s" % L, "", "link :"] + part
                  + ["\t$B\\ECHO.TTP ASM_DONE_%d" % k]) + "\n")
print("  pass B: %d units in %d chunks" % (len(cmds), len(parts)))
PYMK2

# pass B: jas, in chunks
for mk in "$DRIVE"/MAKEFILE2_*; do
    cp "$mk" "$DRIVE/MAKEFILE"
    "$STEMU" -d "$DRIVE" 'C:\MAKE.TTP' >>"$CONOUT" 2>&1 || true
done

# now that the objects exist, decide the link list and its ORDER, then pass C: LD
python3 - "$DRIVE" <<'PYLD'
import sys, os, glob, struct
drive = sys.argv[1]
B = r"C:\SOZOBON\BIN"; L = r"C:\SOZOBON\LIB"
mods = sorted(os.path.splitext(os.path.basename(p))[0] for p in glob.glob(os.path.join(drive, "*.C")))
mods = [m for m in mods if m not in {"RCI"}]
asm_units = sorted(os.path.splitext(os.path.basename(p))[0]
                   for p in glob.glob(os.path.join(drive, "ASM*.JO")))
# An object with no text, no data, no bss and no symbols contributes nothing but an LDFILE
# entry.  Worth dropping even though stemu's handle table is no longer the binding constraint
# (MAX_HANDLES was 64, i.e. 58 usable, which the thirteen asm objects walked straight into).
def _empty(path):
    try:
        b = open(path, "rb").read()
    except IOError:
        return False
    if len(b) < 28 or b[:2] != b"\x60\x1a":
        return False
    _, ts, ds, bs, ss = struct.unpack(">HIIII", b[:18])
    return ts == 0 and ds == 0 and bs == 0 and ss == 0
dropped = [m for m in mods if _empty(os.path.join(drive, m + ".O"))]
mods = [m for m in mods if m not in dropped]
if dropped:
    print("  empty objects left out of the link: %s" % " ".join(dropped))
# The ORIGINAL's link order, derived from the lowest address each object supplies (the C
# objects from measure_hsc_match's forward map, the asm objects from asm_objects.json).  LD
# lays objects out in this order, so it is the layout - see docs/BYTE-IDENTICAL-LINK.md.
# The seven data.c objects go at their DATA gaps: CRT0DATA at +0x00000 (ahead of FRONTEND's
# +0x0003e), BLITMASK at +0x1427e (between FILEUTIL and BOOT), MAPGRNG at +0x14430 (between
# TRAFFIC and TERRAFOR), SIMRNG at +0x145a4 (before ZONE_BUI), TILEANIM at +0x159fa (after
# MENU), MINIMASK at +0x1b534 (before GRAPHS), LINECOL at +0x1c0c2 (before SPRITES).
ORDER = """ASM01 CRT0DATA FRONTEND OBJTREE WINDOW FILEUTIL DIALOG ASM02 STRRCHR ASM03 LMATH ASM04 BLITMASK
BOOT SIM_INIT MAP_VIEW DISASTER TRAFFIC TERRAFOR HISTORY EVALUATI OVERLAYS MAPSCAN ZONE_BUI ASM05 BRIDGE SPECIAL_ SCHEDULE ASM06 FINANCE BUDGET_D CITYFILE
PROTECTI MENU TILEANIM ASM07 EDIT_WIN WINDOW_E FORMAT BUILD ASM08 VIEWBOX MESSAGES CITY_DIA
MAP_WIND ASM09 MINIMASK GRAPHS ASM10 LINECOL SPRITES SPRITEDR ASM11 SOUND ASM12
AESAPPL1 AESAPPL2 AESEVNT2 AESFORM1 AESFORM3 ASM13 AESGRAF2 AESGRAF3 AESMENU1 AESOBJC1
AESOBJC2 AESRSRC1 AESWIND1 AESWIND2 AESCOMN VDIATTR1 VDICNTL1 VDIOUTP1 VDICOMN
FPCMP ASM14 FPDIV FPADD FPMUL ASM99 DATA_BSS""".split()
# TOOLART supplies no TEXT, so the address order above cannot place it - but build_prg can:
# its 12578 bytes of DATA land at +0x16172, between MENU's (+0x159f6) and EDIT_WIN's
# (+0x19294).  DATA_BSS contributes only commons and OSBIND only the 14 bytes of Physbase that
# the original has no counterpart for, so both go last, where they shift nothing.
ORDER.insert(ORDER.index("EDIT_WIN"), "TOOLART")
# MERGE packs adjacent units together into a .LO; the unmerged .O stay in the drive for
# build_prg.  Prefer the packed object and drop the names it absorbed.
absorbed, packed = set(), {}
mf = os.path.join(drive, "MERGED.TXT")
if os.path.exists(mf):
    for line in open(mf):
        parts = line.split()
        packed[parts[0]] = parts[0] + ".LO"
        absorbed.update(parts[1:])
have = {m: packed.get(m, "%s.O" % m) for m in mods
        if m not in absorbed
        and os.path.exists(os.path.join(drive, packed.get(m, m + ".O")))}
have.update({u: packed.get(u, "%s.JO" % u) for u in asm_units
             if u not in absorbed
             and os.path.exists(os.path.join(drive, packed.get(u, u + ".JO")))})
# archive members extracted to sit at their own place in the sequence have no .C to be found
# by the glob above - take any name in ORDER that has an object in the drive.
for n in ORDER:
    if n in have or n in absorbed:
        continue
    for ext in (".LB", ".O"):                 # .LB = an archive member extracted to be placed
        if os.path.exists(os.path.join(drive, n + ext)):
            have[n] = n + ext
            break
seq = [have.pop(n) for n in ORDER if n in have]
# anything the order cannot place goes last, where it shifts nothing
seq += [have[k] for k in sorted(have)]
# No archives: all 25 members the link pulls are listed above, each at its own place.  If
# something else ever needs one, LD will say so rather than silently appending it at the end.
ld_items = seq
print("  link order: %d objects in the original's sequence, %d appended (no TEXT to place them by)"
      % (len(seq) - len(have), len(have)))
open(os.path.join(drive, "LDFILE"), "w", newline="").write("\r\n".join(ld_items) + "\r\n")
PYLD

cp "$DRIVE/MAKEFILE3" "$DRIVE/MAKEFILE"
"$STEMU" -d "$DRIVE" 'C:\MAKE.TTP' >>"$CONOUT" 2>&1 || true

# ---- post-link: drop the relocation chain's terminating 00 ------------------------------
# Sozobon LD ends the chain with a zero byte, and so does every Sozobon-linked binary in
# tools/ (HCC.TTP, JAS.TTP, LD.TTP itself - all 17 of them).  SIMCITY.PRG does NOT: its
# relocation section is 5350 bytes that end on a delta, and GEMDOS is happy either way
# because the loader stops at a zero OR at end of file.  So the shipped executable was
# trimmed by one byte after linking, and this reproduces that trim - it is a post-link step,
# not something the toolchain does.  Guarded: only ever removes a single trailing 00, and
# only when the chain is non-empty (a program with no relocations has none to terminate).
python3 - "$DRIVE/SIMCITY.PRG" <<'PYTRIM'
import struct, sys, os
p = sys.argv[1]
if os.path.exists(p):
    b = open(p, "rb").read()
    if len(b) >= 28 and b[:2] == b"\x60\x1a":
        _, t, d, _bs, sym = struct.unpack(">HIIII", b[:18])
        rel = 28 + t + d + sym                      # start of the relocation section
        if len(b) > rel + 4 and b[-1] == 0:         # a chain, and it ends with the terminator
            open(p, "wb").write(b[:-1])
            sys.stderr.write("  trimmed the relocation chain's terminating 00 "
                             "(%d -> %d bytes)\n" % (len(b), len(b) - 1))
PYTRIM

# ---- keep recon/link_map.txt in step with the link -------------------------------------
# LD's -m load map is the object layout, and docs/ARCHITECTURE.md's object table is generated
# from it.  Copy it out of the log with the FULL object names (the map truncates them to eight
# characters, losing the .LO/.JO/.LB suffix that says what kind of object each one is) so the
# document regenerates identically on a clean checkout with no build present.
python3 "$REPO/recon/write_link_map.py" "$CONOUT" "$DRIVE/LDFILE"

echo "===== conout tail ====="
tail -20 "$CONOUT"
count() { find "$DRIVE" -maxdepth 1 -iname "$1" | wc -l | tr -d ' ' }
echo "===== summary ====="
printf "  modules (.C):   %s\n" "$(count '*.C')"
printf "  objects (.o):   %s\n" "$(count '*.o')"
PRGSZ=$([ -f "$DRIVE/SIMCITY.PRG" ] && wc -c < "$DRIVE/SIMCITY.PRG" | tr -d ' ' || echo 0)
printf "  SIMCITY.PRG:    %s bytes\n" "$PRGSZ"
# The point of the whole exercise: say whether what LD produced IS the shipped executable.
if [ -f "$DRIVE/SIMCITY.PRG" ] && cmp -s "$DRIVE/SIMCITY.PRG" "$REPO/simcity/SIMCITY.PRG"; then
    printf "  vs shipped:     BYTE-IDENTICAL\n"
elif [ -f "$DRIVE/SIMCITY.PRG" ]; then
    printf "  vs shipped:     %s byte(s) differ\n" \
        "$(cmp -l "$DRIVE/SIMCITY.PRG" "$REPO/simcity/SIMCITY.PRG" 2>/dev/null | wc -l | tr -d ' ')"
fi
# Report the ACTUAL unresolved symbols LD prints ("Undef <sym> from <obj>").  LD now runs
# to completion under stemu (the console-device-handle fix); a non-empty list is the real,
# concrete gap to close - the OS/libc/glue layer that the reconstruction declares but never
# defines.  See docs/RUNNABLE-BUILD.md.
UNDEF=$(grep -c '^Undef ' "$CONOUT" || true)   # grep -c exits 1 on zero matches; don't let set -e trip
# LD also prints "Double def of <sym>" when two objects define the same name, and it went
# unreported for as long as it happened: _base/etext/edata/_end_ were declared in data.c AND
# data_bss.c, so the same four names existed in both DATA and BSS and which one every
# reference got was LD's choice, not ours.  A double def is never intentional here - say so.
DUPDEF=$(grep -ac 'Double def' "$CONOUT" || true)
if [ "$DUPDEF" -gt 0 ]; then
    echo "  WARNING: $DUPDEF symbol(s) defined by two objects - LD picks one:"
    grep -a 'Double def' "$CONOUT" | sort -u | sed 's/^/        /'
fi
if [ "$PRGSZ" -gt 100000 ]; then
    echo "  link: COMPLETE - full-size GEMDOS executable ($PRGSZ bytes; shipped original ~258 KB)."
    echo "  PRG:  $DRIVE/SIMCITY.PRG"
    echo "  NOTE: all C + data, the lzss codec, and ALL 6 hand-asm modules are real - no stubs."
    echo "        (Running it still needs Hatari + a TOS ROM; stemu has no AES/VDI.)"
elif [ "$UNDEF" -gt 0 ]; then
    echo "  link: LD runs and resolves all C+data+asm; $UNDEF undefined glue symbols remain:"
    grep '^Undef ' "$CONOUT" | sort -u | sed 's/^/        /'
else
    echo "  link: LD failed for a non-undef reason - see the conout tail above ($CONOUT)."
fi
