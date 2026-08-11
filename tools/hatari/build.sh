#!/bin/zsh
# build.sh - build/compile-check the SimCity reconstruction with the Sozobon
# toolchain under Hatari (headless).  See tools/hatari/README.md.
#
#   tools/hatari/build.sh [check|link]   (default: check)
#
# Assembles a throwaway GEMDOS drive (toolchain + 8.3 source tree from
# recon/gen_atari_build.py), autostarts MAKE.TTP, captures console output.
set -e
REPO="${REPO:-$(cd "$(dirname "$0")/../.." && pwd)}"
SOZO="$REPO/tools/sozobon"
TOS="${TOS:-/Users/sarnau/Documents/Aranym_files/tos104us.img}"
WORK="${WORK:-$REPO/build/hatari}"
DRIVE="$WORK/c"
VBLS="${VBLS:-260000}"      # ~ generous; make exits, then run-vbls caps the tail
TMO="${TMO:-1500}"          # wall-clock watchdog (s)

rm -rf "$WORK"; mkdir -p "$DRIVE/SOZOBON"
# toolchain
cp -R "$SOZO/BIN" "$DRIVE/SOZOBON/BIN"
cp    "$SOZO/BATCHMON.TTP" "$DRIVE/SOZOBON/BIN/" 2>/dev/null || true
cp -R "$SOZO/INCLUDE" "$DRIVE/SOZOBON/INCLUDE"
mkdir -p "$DRIVE/SOZOBON/LIB"; cp "$SOZO/LIB/"* "$DRIVE/SOZOBON/LIB/"
cp "$SOZO/GEMFST12/LIB/AESFAST.A" "$SOZO/GEMFST12/LIB/VDIFAST.A" "$DRIVE/SOZOBON/LIB/"
cp "$SOZO/BIN/MAKE.TTP" "$DRIVE/MAKE.TTP"

# 8.3 source tree + MAKEFILE (flat at drive root so cpp finds headers in cwd)
python3 "$REPO/recon/gen_atari_build.py" "$DRIVE" >/dev/null

CONOUT="$WORK/conout.txt"; LOG="$WORK/hatari.log"
# Overclock for compile speed: 32 MHz CPU (4x the ST's 8 MHz) does more work per VBL,
# and dropping cycle-exact/prefetch emulation speeds the host loop (timing accuracy is
# irrelevant for running the compiler).  --run-vbls bounds are set accordingly.
hatari --tos "$TOS" --machine st --monitor mono \
  -d "$DRIVE" --gemdos-drive C \
  --bios-intercept on --conout 2 \
  --sound off --fast-forward on --confirm-quit off --timer-d on \
  --cpuclock 32 --compatible off --cpu-exact off --fast-boot on \
  --run-vbls "$VBLS" --auto 'C:\MAKE.TTP' \
  >"$CONOUT" 2>"$LOG" &
HPID=$!
( sleep "$TMO"; kill -9 $HPID 2>/dev/null ) & WPID=$!
wait $HPID 2>/dev/null || true
kill $WPID 2>/dev/null || true

echo "===== conout ($CONOUT) ====="
cat "$CONOUT"
echo "===== objects produced ====="
ls "$DRIVE"/*.O 2>/dev/null | wc -l | xargs echo "  .O files:"
