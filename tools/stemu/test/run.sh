#!/bin/zsh
# run.sh - stemu test ladder.  Each rung uses the real Sozobon binaries, which
# are self-validating: if the emulated CPU or OS layer is wrong, the toolchain
# produces wrong output or dies.
#
#   tools/stemu/test/run.sh
set -e
REPO="${REPO:-$(cd "$(dirname "$0")/../../.." && pwd)}"
SOZO="$REPO/tools/sozobon"
STEMU="$REPO/tools/stemu/stemu"
WORK="${WORK:-$REPO/build/stemu-test}"
D="$WORK/c"

make -s -C "$REPO/tools/stemu" stemu

rm -rf "$WORK"; mkdir -p "$D/LIB"
cp "$SOZO/BIN/"*.TTP "$D/"
cp -R "$SOZO/INCLUDE" "$D/INCLUDE"
cp "$SOZO/LIB/"* "$D/LIB/"
cp "$(dirname "$0")/ARITH.C" "$D/"
printf '#include <stdio.h>\n\nmain()\n{\n\tprintf("hello from sozobon\\n");\n\treturn 0;\n}\n' > "$D/HELLO.C"

pass=0; fail=0
ok()   { print -r -- "  PASS  $1"; pass=$((pass+1)) }
bad()  { print -r -- "  FAIL  $1"; fail=$((fail+1)) }
check(){ if [[ "$2" == "$3" ]]; then ok "$1"; else bad "$1 (got '$2', want '$3')"; fi }

print "== 1. ECHO.TTP: argument passing and console output =="
got=$("$STEMU" -d "$D" 'C:\ECHO.TTP' hello world | tr -d '\r' | sed 's/ *$//')
check "echo args" "$got" "hello world"

print "== 2. SIZE.TTP: file reads, Fseek, DTA =="
got=$("$STEMU" -d "$D" 'C:\SIZE.TTP' HCC.TTP | tr -d '\r')
check "size of HCC.TTP" "$got" "HCC.TTP: 65758 + 9690 + 2410 = 77858"

print "== 3. hcc -> jas -> ld, then run the result =="
"$STEMU" -d "$D" 'C:\HCC.TTP' HELLO.C >/dev/null
[[ -f "$D/HELLO.s" ]] && ok "hcc produced HELLO.s" || bad "hcc produced HELLO.s"
"$STEMU" -d "$D" 'C:\JAS.TTP' HELLO.s >/dev/null
[[ -f "$D/HELLO.o" ]] && ok "jas produced HELLO.o" || bad "jas produced HELLO.o"
"$STEMU" -d "$D" 'C:\LD.TTP' -o HELLO.PRG '\LIB\DSTART.O' HELLO.o '\LIB\DLIBS.A' >/dev/null
[[ -f "$D/HELLO.PRG" ]] && ok "ld produced HELLO.PRG" || bad "ld produced HELLO.PRG"
got=$("$STEMU" -d "$D" 'C:\HELLO.PRG' | tr -d '\r')
check "self-built HELLO.PRG runs" "$got" "hello from sozobon"

print "== 4. NM.TTP: symbol table of the built object =="
got=$("$STEMU" -d "$D" 'C:\NM.TTP' HELLO.o | tr -d '\r' | tr -s ' \t' ' ' | head -1)
check "nm first symbol" "$got" "_main 0 global text"

print "== 5. MAKE.TTP: Pexec drives the toolchain =="
cat > "$D/MAKEFILE" <<'MK'
B = C:

check :
	$B\ECHO.TTP STARTING
	-$B\HCC.TTP HELLO.C
	-$B\JAS.TTP HELLO.s
	$B\ECHO.TTP CHECK_DONE
MK
rm -f "$D/HELLO.s" "$D/HELLO.o"
out=$("$STEMU" -d "$D" 'C:\MAKE.TTP' | tr -d '\r')
print -r -- "$out" | grep -q CHECK_DONE && ok "make reached CHECK_DONE" || bad "make reached CHECK_DONE"
[[ -f "$D/HELLO.o" ]] && ok "make rebuilt HELLO.o via Pexec" || bad "make rebuilt HELLO.o via Pexec"

print "== 6. arithmetic differential test vs the host =="
# Exercises DIVU/DIVS/MULU/MULS, the shift group and the 32-bit long-math helpers.
"$STEMU" -d "$D" 'C:\HCC.TTP' ARITH.C >/dev/null
"$STEMU" -d "$D" 'C:\JAS.TTP' ARITH.s >/dev/null
"$STEMU" -d "$D" 'C:\LD.TTP' -o ARITH.PRG '\LIB\DSTART.O' ARITH.o '\LIB\DLIBS.A' >/dev/null
"$STEMU" -d "$D" 'C:\ARITH.PRG' | tr -d '\r' > "$WORK/emu.txt"
cp "$(dirname "$0")/ARITH.C" "$WORK/arith_host.c"
cc -DHOST -std=gnu89 -w -o "$WORK/arith_host" "$WORK/arith_host.c"
"$WORK/arith_host" > "$WORK/host.txt"
n=$(wc -l < "$WORK/emu.txt" | tr -d ' ')
if diff -q "$WORK/emu.txt" "$WORK/host.txt" >/dev/null; then
    ok "$n lines of 32/16-bit arithmetic match the host exactly"
else
    bad "arithmetic differs from host ($(diff "$WORK/emu.txt" "$WORK/host.txt" | grep -c '^<') lines)"
fi

print ""
print "  $pass passed, $fail failed"
[[ $fail -eq 0 ]]
