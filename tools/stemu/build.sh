#!/bin/zsh
# build.sh - build/compile-check the SimCity reconstruction with the Sozobon
# toolchain under stemu (no TOS ROM, no Hatari).  The ROM-free counterpart of
# tools/hatari/build.sh.
#
#   tools/stemu/build.sh
#
# Assembles a throwaway GEMDOS drive (toolchain + 8.3 source tree from
# recon/gen_atari_build.py), runs MAKE.TTP on it, captures console output.
set -e
REPO="${REPO:-$(cd "$(dirname "$0")/../.." && pwd)}"
SOZO="$REPO/tools/sozobon"
WORK="${WORK:-$REPO/build/stemu}"
DRIVE="$WORK/c"
STEMU="$REPO/tools/stemu/stemu"

# Build the emulator if it is missing or out of date.
make -s -C "$REPO/tools/stemu" stemu

rm -rf "$WORK"; mkdir -p "$DRIVE/SOZOBON"
cp -R "$SOZO/BIN" "$DRIVE/SOZOBON/BIN"
cp    "$SOZO/BATCHMON.TTP" "$DRIVE/SOZOBON/BIN/" 2>/dev/null || true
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

# 8.3 source tree + MAKEFILE (flat at drive root so cpp finds headers in cwd)
python3 "$REPO/recon/gen_atari_build.py" "$DRIVE" >/dev/null

CONOUT="$WORK/conout.txt"
"$STEMU" -d "$DRIVE" 'C:\MAKE.TTP' >"$CONOUT" 2>&1 || true

echo "===== conout ($CONOUT) ====="
cat "$CONOUT"
count() { find "$DRIVE" -maxdepth 1 -name "$1" | wc -l | tr -d ' ' }

echo "===== summary ====="
printf "  modules (.C):   %s\n" "$(count '*.C')"
printf "  compiled (.s):  %s\n" "$(count '*.s')"
printf "  objects (.o):   %s\n" "$(count '*.o')"
errs="$(grep -aci 'error' "$CONOUT" | tr -d ' ')"
printf "  errors:         %s\n" "$errs"
printf "  warnings:       %s\n" "$(grep -aci 'warning' "$CONOUT" | tr -d ' ')"
# -a because the conout carries NUL padding: without it grep calls the file binary
# and prints nothing, so these were invisible.
grep -ai 'warning' "$CONOUT" | sed 's/^\x0*/    /' | tr -d '\r'
# Exit non-zero if the compile-check did not cleanly finish, so `make check` (and CI)
# actually gate on it instead of always seeing success.
if grep -aq CHECK_DONE "$CONOUT" && [ "$errs" -eq 0 ]; then
    echo "  reached CHECK_DONE: yes"
else
    grep -aq CHECK_DONE "$CONOUT" && echo "  reached CHECK_DONE: yes" || echo "  reached CHECK_DONE: NO"
    exit 1
fi
