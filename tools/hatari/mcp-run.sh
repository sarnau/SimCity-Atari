#!/bin/zsh
# mcp-run.sh - run a SIMCITY.PRG under the MCP-patched Hatari and drive it from a script.
#
#   tools/hatari/mcp-run.sh <prg> <script> [tag]
#     <prg>    : the executable to run, staged on the emulated C: as SIMCITY.PRG
#     <script> : one socket command per line ('-' reads stdin).  $OUT expands to the run's
#                output directory, so `shot $OUT/city.png` lands somewhere findable.
#     [tag]    : names the run's drive and socket (default: the PRG's basename)
#
# This is the INTERACTIVE harness: it can click, type, screenshot and use Hatari's debugger
# while the program runs.  tools/hatari/run.sh is the other one - stock Hatari, AVI capture,
# --run-vbls, no input - and is still the right tool for "boot it and tell me where it
# crashed".  Use this one when the answer needs the program to be driven.
#
# Needs the patched emulator (github.com/sarnau/Hatari-with-MCP): it is stock Hatari plus a
# --mcp-socket option.  Override HATARI_MCP / TOS if they live elsewhere.
set -e
REPO="${REPO:-$(cd "$(dirname "$0")/../.." && pwd)}"
HATARI_MCP="${HATARI_MCP:-$HOME/Downloads/Hatari/hatari/build/src/hatari}"
TOS="${TOS:-$HOME/Downloads/Hatari/TOS104US.ROM}"
PRG="$1"; SCRIPT="$2"; TAG="${3:-$(basename "${PRG:h}/${PRG:t:r}")}"
[ -n "$PRG" ] && [ -n "$SCRIPT" ] || { sed -n '2,14p' "$0"; exit 1 }
[ -f "$PRG" ]        || { echo "no PRG at $PRG"; exit 1 }
[ -x "$HATARI_MCP" ] || { echo "no MCP-patched Hatari at $HATARI_MCP (set HATARI_MCP)"; exit 1 }
[ -f "$TOS" ]        || { echo "no TOS ROM at $TOS (set TOS) - TOS 1.04, never EmuTOS"; exit 1 }

OUT="${OUT:-$REPO/build/hatari/mcp/$TAG}"
DRIVE="$OUT/c"
# The socket path goes in the AF_UNIX sun_path, which is 104 bytes on macOS and shorter than
# most scratch directories - hence /tmp and not $OUT.
SOCK="${SOCK:-/tmp/simcity-mcp-$TAG.sock}"
rm -rf "$OUT"; mkdir -p "$DRIVE"; rm -f "$SOCK"
cp "$PRG" "$DRIVE/SIMCITY.PRG"
cp "$REPO/simcity/SIMCITY.RSC" "$DRIVE/"          # the GEM app loads it by name
# CITIES: what else to put on the drive.  Default is every city the repo ships; set it to a
# single file to make the game's file selector unambiguous, or to "" for a bare drive.  It is
# split on NEWLINES, not spaces: the repo's own path contains one ("SimCity Atari"), and word
# splitting silently copied nothing, leaving an empty selector and a "cannot find the file" alert.
if [ -n "${CITIES+set}" ]; then
    CITYFILES=(${(f)CITIES})
else
    CITYFILES=($REPO/simcity/*.CTY $REPO/simcity/*.PSN)
fi
for f in $CITYFILES; do
    [ -f "$f" ] && cp "$f" "$DRIVE/"
done
echo "mcp-run: $(basename "$PRG") ($(wc -c <"$PRG") bytes)  drive=$DRIVE  out=$OUT"

"$HATARI_MCP" --mcp-socket "$SOCK" --tos "$TOS" --machine st --monitor rgb \
    --harddrive "$DRIVE" --sound off --confirm-quit off --statusbar off \
    --fast-boot yes --fast-forward yes --debug-except none --conout 2 \
    --auto 'C:\SIMCITY.PRG' >"$OUT/hatari.out" 2>"$OUT/hatari.err" &
HPID=$!
for i in $(seq 1 60); do [ -S "$SOCK" ] && break; sleep 0.5; done
[ -S "$SOCK" ] || { echo "the emulator never opened $SOCK - see $OUT/hatari.err"; kill $HPID 2>/dev/null; exit 1 }

# The script is fed to the socket verbatim.  It is NOT ended with 'quit' for you: a script
# that wants to leave the machine up for a second session simply does not say it.
if [ "$SCRIPT" = "-" ]; then
    OUT="$OUT" python3 "$REPO/tools/hatari/mcp.py" "$SOCK" || true
else
    OUT="$OUT" python3 "$REPO/tools/hatari/mcp.py" "$SOCK" < "$SCRIPT" || true
fi
kill $HPID 2>/dev/null || true
wait $HPID 2>/dev/null || true
echo "mcp-run: done - $OUT"
