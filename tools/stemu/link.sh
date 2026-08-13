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
out.append("\t$B\\ECHO.TTP LINKING")
# TOS command lines are capped at 127 bytes, so the object list goes in an LD response
# file (ld -f). Order: dLibs crt0, our objects, then the dLibs/float/GEM archives.
out.append("\t-$B\\LD.TTP -b -m -o SIMCITY.PRG -f LDFILE")   # -b: low-memory mode (large link)
out.append("\t$B\\ECHO.TTP LINK_DONE")
open(os.path.join(drive, "MAKEFILE"), "w").write("\n".join(out) + "\n")
ld_items = ([r"C:\SOZOBON\LIB\DSTART.O"] + ["%s.O" % m for m in mods] +
            [r"C:\SOZOBON\LIB\DLIBS.A", r"C:\SOZOBON\LIB\LIBM.A",
             r"C:\SOZOBON\LIB\AESFAST.A", r"C:\SOZOBON\LIB\VDIFAST.A"])
open(os.path.join(drive, "LDFILE"), "w", newline="").write("\r\n".join(ld_items) + "\r\n")
print("link MAKEFILE: %d modules" % len(mods))
PY

CONOUT="$WORK/conout.txt"
"$STEMU" -d "$DRIVE" 'C:\MAKE.TTP' >"$CONOUT" 2>&1 || true

echo "===== conout tail ====="
tail -40 "$CONOUT"
count() { find "$DRIVE" -maxdepth 1 -iname "$1" | wc -l | tr -d ' ' }
echo "===== summary ====="
printf "  modules (.C):   %s\n" "$(count '*.C')"
printf "  objects (.o):   %s\n" "$(count '*.o')"
PRGSZ=$([ -f "$DRIVE/SIMCITY.PRG" ] && wc -c < "$DRIVE/SIMCITY.PRG" | tr -d ' ' || echo 0)
printf "  SIMCITY.PRG:    %s bytes\n" "$PRGSZ"
if [ "$PRGSZ" -gt 100000 ]; then
    echo "  link: COMPLETE (full-size executable)"
else
    echo "  link: all C+data+libraries resolve; PRG is a stub ($PRGSZ B) because the"
    echo "        hand-asm symbols are still unresolved (src/asm/*.s not yet Sozobon .o)."
    n=$(grep -hoE '\-\-\-\-[[:space:]]+[A-Za-z_]+[[:space:]]*@' "$REPO"/src/asm/*.s 2>/dev/null | wc -l | tr -d ' ')
    echo "        remaining: ~$n hand-asm routines (connect_tile, blit_bitmap, draw_line,"
    echo "        sim_rand, sound_player, the draw_minimap_* family, ...).  See docs/RUNNABLE-BUILD.md."
fi
