#!/bin/zsh
# run.sh - run a linked SIMCITY.PRG under Hatari with real TOS 1.04 + GEM, to see and
# debug the reconstruction actually executing.  See tools/hatari/README.md.
#
#   tools/hatari/run.sh [recon|orig] [play|shot]
#     recon (default) : our reconstruction  build/link/c/SIMCITY.PRG  (run `make link` first)
#     orig            : the shipped         simcity/SIMCITY.PRG       (control - must work)
#     play (default)  : visible window, real speed, sound - interactive
#     shot            : headless-ish capture - records the emulated screen, extracts the last
#                       frame to a PNG, and traces CPU exceptions (for automated crash checks)
#
# The GEM app loads SIMCITY.RSC by name, so it is staged next to the PRG along with a few
# sample cities.  SimCity ST runs in low-res COLOR (it ships palettes), so --monitor rgb.
set -e
REPO="${REPO:-$(cd "$(dirname "$0")/../.." && pwd)}"
TOS="${TOS:-/Users/sarnau/Documents/Aranym_files/tos104us.img}"
[ -f "$TOS" ] || TOS="$HOME/GitHub/tos1x/roms/tos104us.img"
TARGET="${1:-recon}"
MODE="${2:-play}"
WORK="${WORK:-$REPO/build/hatari/run}"
DRIVE="$WORK/c"

case "$TARGET" in
    orig) PRG="$REPO/simcity/SIMCITY.PRG" ;;
    *)    PRG="$REPO/build/link/c/SIMCITY.PRG" ;;
esac
[ -f "$PRG" ] || { echo "no PRG at $PRG - run 'make link' first (needs GhidraMCP)"; exit 1; }
[ -f "$TOS" ] || { echo "no TOS ROM at $TOS - set TOS=<path to tos104us.img>"; exit 1; }

# stage a throwaway GEMDOS drive: the PRG (as SIMCITY.PRG) + its resource file + sample cities
rm -rf "$WORK"; mkdir -p "$DRIVE"
cp "$PRG" "$DRIVE/SIMCITY.PRG"
cp "$REPO/simcity/SIMCITY.RSC" "$DRIVE/"
cp "$REPO/simcity/"*.CTY "$REPO/simcity/"*.PSN "$DRIVE/" 2>/dev/null || true
echo "run: $TARGET ($(wc -c <"$PRG") bytes)  TOS=$(basename "$TOS")  drive=$DRIVE"

COMMON=(--tos "$TOS" --machine st --monitor rgb -d "$DRIVE" --gemdos-drive C
        --confirm-quit off --statusbar off)

if [ "$MODE" = "shot" ]; then
    # Capture run: record the emulated screen to a PNG-codec AVI, trace CPU exceptions, bound the
    # run with --run-vbls, then pull the LAST frame (post-boot state) out with ffmpeg.
    # PARSE=<file>: optional Hatari debugger script (breakpoints / input injection) - see
    # recon/gen_inject.py, which generates scripts that drive the game past its input waits.
    CONOUT="$WORK/conout.txt"; TRACE="$WORK/trace.txt"; AVI="$WORK/rec.avi"; SHOT="$WORK/screen.png"
    VBLS="${VBLS:-1500}"; TMO="${TMO:-90}"   # ~30 s emulated: enough to boot + reach the title/crash
    PARSE_ARGS=()
    [ -n "${PARSE:-}" ] && PARSE_ARGS=(--parse "$PARSE")
    hatari "${COMMON[@]}" "${PARSE_ARGS[@]}" \
        --avirecord --avi-vcodec png --avi-file "$AVI" \
        --trace cpu_exception,gemdos --trace-file "$TRACE" \
        --bios-intercept on --conout 2 \
        --sound off --fast-forward on --fast-boot on --cpuclock 32 \
        --run-vbls "$VBLS" --auto 'C:\SIMCITY.PRG' >"$CONOUT" 2>"$WORK/hatari.log" &
    HPID=$!
    ( sleep "$TMO"; kill -9 $HPID 2>/dev/null ) & WPID=$!
    wait $HPID 2>/dev/null || true; kill $WPID 2>/dev/null || true
    # last frame = post-boot state (`-update 1` overwrites per frame, so the file ends on the last)
    [ -f "$AVI" ] && ffmpeg -y -i "$AVI" -update 1 "$SHOT" >/dev/null 2>&1 || true
    # On the Atari ST a program is NOT loaded at a fixed address: GEMDOS hands out whatever TPA
    # is free, which varies per launch.  Absolute-address breakpoints derived from a hardcoded
    # base silently never fire, which is indistinguishable from "the code was never reached" -
    # that produced a string of false negatives before it was spotted.  So derive the base from
    # the run itself: our crt0 calls Mshrink(basepage, keep) as its first GEMDOS call, and
    # --trace gemdos logs it with the basepage as argument.  text base = basepage + 0x100.
    BASELINE=$(grep -m1 -E 'Mshrink\(0x[0-9a-fA-F]+, 0x[0-9a-fA-F]+\) at PC 0x1[0-9a-fA-F]{4}' "$TRACE" 2>/dev/null)
    if [ -n "$BASELINE" ]; then
        BP_HEX=$(echo "$BASELINE" | sed -E 's/.*Mshrink\((0x[0-9a-fA-F]+),.*/\1/')
        TEXT_BASE=$(python3 -c "print(hex($BP_HEX + 0x100))")
        echo "$TEXT_BASE" > "$WORK/loadbase.txt"
        echo "===== load base (derived from crt0 Mshrink this run) ====="
        echo "  basepage $BP_HEX   TEXT base $TEXT_BASE   -> $WORK/loadbase.txt"
        echo "  a function at file offset F is at TEXT_BASE + (F - 28); crash PCs map the same way."
    else
        echo "===== load base: NOT FOUND (no crt0 Mshrink in the trace - did the program load?) ====="
    fi
    echo "===== conout ====="; cat "$CONOUT" 2>/dev/null
    # `--trace cpu_exception` logs EVERY exception, including the normal OS traps (TRAP#1 GEMDOS
    # =33, TRAP#2 AES/VDI =34, TRAP#13 BIOS =45) and the Line-A/F emulator (10/11) the game and
    # desktop use constantly.  Real CRASHES are the fault vectors: 2 bus error, 3 address error,
    # 4 illegal instruction, 5 /0, 6 CHK, 7 TRAPV, 8 privilege.  Report those, first one first.
    # ...but the fault vectors also fire harmlessly during TOS boot (it probes hardware, faulting
    # bus-error at PC=$fcxxxx in ROM), so also drop ROM-PC faults: a real crash has PC in RAM.
    echo "===== CRASHES (fault vectors 2-8 in program RAM; traps/Line-A/ROM-probes filtered) ====="
    FAULTS=$(grep -E 'cpu exception [2-8] ' "$TRACE" 2>/dev/null | grep -vE 'currpc (fc|fd|fe|ff|e0|e1)[0-9a-f]{4}')
    if [ -n "$FAULTS" ]; then
        echo "$FAULTS" | awk '{c[$3]++} END{for(v in c) printf "   exception %s  x%d\n",v,c[v]}'
        echo "  first crash:"; echo "$FAULTS" | head -1 | sed 's/^/    /'
    else
        echo "  (none - no fault-class exception in program space; ran without a hard crash)"
    fi
    echo "===== screenshot ====="; [ -f "$SHOT" ] && echo "  $SHOT ($(wc -c <"$SHOT") bytes)" || echo "  (no frame captured - AVI: $([ -f "$AVI" ] && wc -c <"$AVI" || echo none))"
else
    # Interactive run: real speed, sound, visible window - the user drives it.
    echo "launching Hatari (close the window or press the quit key to exit)..."
    exec hatari "${COMMON[@]}" --sound on --auto 'C:\SIMCITY.PRG'
fi
