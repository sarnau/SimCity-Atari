#!/bin/zsh
# Compile every module in $1 with the HSC pipeline (hcc -> top -> jas) under stemu.
D=$1
STEMU="/Users/sarnau/GitHub/SimCity Atari/tools/stemu/stemu"
ok=0; fail=0
for c in $D/*.C; do
    m=$(basename $c .C)
    rm -f $D/$m.s $D/$m.SO $D/$m.O
    if ! "$STEMU" -d $D "C:\\SOZOBON\\BIN\\HCC.TTP" $m.C > $D/$m.hcclog 2>&1; then
        echo "HCC FAIL: $m"; fail=$((fail+1)); continue
    fi
    if ! "$STEMU" -d $D "C:\\SOZOBON\\BIN\\TOP.TTP" $m.s $m.SO > $D/$m.toplog 2>&1; then
        echo "TOP FAIL: $m"; fail=$((fail+1)); continue
    fi
    if ! "$STEMU" -d $D "C:\\SOZOBON\\BIN\\JAS.TTP" -o $m.O $m.SO > $D/$m.jaslog 2>&1; then
        echo "JAS FAIL: $m"; fail=$((fail+1)); continue
    fi
    [ -f $D/$m.O ] && ok=$((ok+1)) || { echo "NO .O: $m"; fail=$((fail+1)); }
done
echo "compiled: $ok  failed: $fail"
