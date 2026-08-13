#!/bin/zsh
# link.sh - EXPERIMENTAL: try to compile the C/data modules to Sozobon .o and link a
# SIMCITY.PRG under stemu (dLibs crt0 + libraries).  This is the "runnable build"
# track, separate from the compile-check `make check`.  The hand-asm (src/asm/*.s,
# GNU-as syntax) is NOT yet in the link, so expect unresolved asm symbols on the
# first pass - that list IS the deliverable (the asm boundary to close next).
set -e
REPO="${REPO:-$(cd "$(dirname "$0")/../.." && pwd)}"
SOZO="$REPO/tools/sozobon"
WORK="${WORK:-$REPO/build/link}"
DRIVE="$WORK/c"
STEMU="$REPO/tools/stemu/stemu"

make -s -C "$REPO/tools/stemu" stemu

rm -rf "$WORK"; mkdir -p "$DRIVE/SOZOBON"
cp -R "$SOZO/BIN" "$DRIVE/SOZOBON/BIN"
cp -R "$SOZO/INCLUDE" "$DRIVE/SOZOBON/INCLUDE"
mkdir -p "$DRIVE/SOZOBON/LIB"; cp "$SOZO/LIB/"* "$DRIVE/SOZOBON/LIB/"
cp "$SOZO/GEMFST12/LIB/AESFAST.A" "$SOZO/GEMFST12/LIB/VDIFAST.A" "$DRIVE/SOZOBON/LIB/"
cp "$SOZO/BIN/MAKE.TTP" "$DRIVE/MAKE.TTP"

# stage the 8.3 source tree (reuse the check-build generator for the sources+headers)
python3 "$REPO/recon/gen_atari_build.py" "$DRIVE" >/dev/null

# translate the hand-asm into one Sozobon-jas unit (ASMJAS.S) and stage it in the drive.
# ASM_ONLY selects which modules to include (the ones that assemble cleanly under JAS);
# empty ASM_ONLY = all six.  See docs/RUNNABLE-BUILD.md Blocker #2.
# ASM_STUB_REST=1 (default) fills the un-ported modules with inert link stubs so the whole
# thing links into a full-size, load-shaped PRG (bring-up scaffold, not a working port).
# Set ASM_STUB_REST=0 to leave them unresolved (the earlier stub-PRG behaviour).
ASM_ONLY="${ASM_ONLY-rng,mouse,geom}"
STUBFLAG=""; [ "${ASM_STUB_REST-1}" = "1" ] && STUBFLAG="--stub-rest"
if [ -n "$ASM_ONLY" ]; then
    python3 "$REPO/recon/gnuas_to_jas.py" "$DRIVE/ASMJAS.S" --only "$ASM_ONLY" $STUBFLAG
else
    python3 "$REPO/recon/gnuas_to_jas.py" "$DRIVE/ASMJAS.S"
fi

# overwrite MAKEFILE with a compile-to-.o + link recipe
python3 - "$DRIVE" <<'PY'
import sys, os, glob
drive = sys.argv[1]
mods = sorted(os.path.splitext(os.path.basename(p))[0] for p in glob.glob(os.path.join(drive, "*.C")))
B = r"C:\SOZOBON\BIN"; L = r"C:\SOZOBON\LIB"
out = ["B = %s" % B, "L = %s" % L, "", "link :"]
for m in mods:                                   # hcc -> .s, then jas -o -> .O
    out.append("\t$B\\ECHO.TTP %s" % m)          # (CC driver spawns processes; stemu has no Pexec)
    out.append("\t-$B\\HCC.TTP %s.C" % m)
    out.append("\t-$B\\JAS.TTP -o %s.O %s.s" % (m, m))
has_asm = os.path.exists(os.path.join(drive, "ASMJAS.S"))
if has_asm:                                      # assemble the translated hand-asm unit
    out.append("\t$B\\ECHO.TTP ASMJAS")
    out.append("\t-$B\\JAS.TTP -o ASMJAS.O ASMJAS.S")
out.append("\t$B\\ECHO.TTP LINKING")
# TOS command lines are capped at 127 bytes, so the object list goes in an LD response
# file (ld -f). Order: dLibs crt0, our objects, then the dLibs/float/GEM archives.
out.append("\t-$B\\LD.TTP -b -m -o SIMCITY.PRG -f LDFILE")   # -b: low-memory mode (large link)
out.append("\t$B\\ECHO.TTP LINK_DONE")
open(os.path.join(drive, "MAKEFILE"), "w").write("\n".join(out) + "\n")
ld_items = ([r"C:\SOZOBON\LIB\DSTART.O"] + ["%s.O" % m for m in mods] +
            (["ASMJAS.O"] if has_asm else []) +
            [r"C:\SOZOBON\LIB\DLIBS.A", r"C:\SOZOBON\LIB\LIBM.A",
             r"C:\SOZOBON\LIB\AESFAST.A", r"C:\SOZOBON\LIB\VDIFAST.A"])
open(os.path.join(drive, "LDFILE"), "w", newline="").write("\r\n".join(ld_items) + "\r\n")
print("link MAKEFILE: %d modules" % len(mods))
PY

CONOUT="$WORK/conout.txt"
"$STEMU" -d "$DRIVE" 'C:\MAKE.TTP' >"$CONOUT" 2>&1 || true

echo "===== conout tail ====="
tail -20 "$CONOUT"
count() { find "$DRIVE" -maxdepth 1 -iname "$1" | wc -l | tr -d ' ' }
echo "===== summary ====="
printf "  modules (.C):   %s\n" "$(count '*.C')"
printf "  objects (.o):   %s\n" "$(count '*.o')"
PRGSZ=$([ -f "$DRIVE/SIMCITY.PRG" ] && wc -c < "$DRIVE/SIMCITY.PRG" | tr -d ' ' || echo 0)
printf "  SIMCITY.PRG:    %s bytes\n" "$PRGSZ"
# Report the ACTUAL unresolved symbols LD prints ("Undef <sym> from <obj>").  LD now runs
# to completion under stemu (the console-device-handle fix); a non-empty list is the real,
# concrete gap to close - the OS/libc/glue layer that the reconstruction declares but never
# defines.  See docs/RUNNABLE-BUILD.md.
UNDEF=$(grep -c '^Undef ' "$CONOUT" || true)   # grep -c exits 1 on zero matches; don't let set -e trip
if [ "$PRGSZ" -gt 100000 ]; then
    echo "  link: COMPLETE - full-size GEMDOS executable ($PRGSZ bytes; shipped original ~258 KB)."
    echo "  PRG:  $DRIVE/SIMCITY.PRG"
    echo "  NOTE: bring-up binary - the connect/render/sound hand-asm are still inert link-stubs"
    echo "        (all C + data, the rng/mouse/geom asm, and the lzss codec are reconstructed)."
elif [ "$UNDEF" -gt 0 ]; then
    echo "  link: LD runs and resolves all C+data+asm; $UNDEF undefined glue symbols remain:"
    grep '^Undef ' "$CONOUT" | sort -u | sed 's/^/        /'
else
    echo "  link: LD failed for a non-undef reason - see the conout tail above ($CONOUT)."
fi
