# tools/top123 - reconstruction of HSC's March-1990 `top` (v123)

The genuine article ("Sozobon C v1.33i", hcc v121 + top v123) survives in no
public archive - its distribution channel was BIX, whose file areas are lost.
This is the next best thing: the **stock Sozobon 2.0 `top` source** (freely
redistributable; from umich `Sozo2/scsrc20.lzh`) built natively for the host,
plus the three behaviors SIMCITY.PRG proves v123 had and stock top lacks:

1. `addq/subq` to an **address register** (incl. sp) emit `.l` (peep1.c) -
   the binary has 998 addq.l cleanups and zero addq.w.
2. `subq #n,An` + `move.n X,(An)` fuse to `move.n X,-(An)` (peep2.c) -
   the binary's `move.b #77,-(a4)` class.  (The net-zero pop+push -> `(sp)`
   fusion turned out to already exist in stock 2.0, gated off only under -g.)
3. Registerization thresholds are a constant 4/6 (reg.c) - stock top's
   1/2-once-movem-exists discounts cache params in d6/d7 and promote
   1-reference temps, which the binary never shows.

Host-portability fixes: block-scope `static` declarations hoisted to file
scope, tokenizer accepts CR (the hcc-under-stemu input is CRLF).  `make` here
builds `top123`; the compile pipeline and recon/hillclimb_registers.py use it
automatically when present.  Unmodified-behavior check: with the three change
sites reverted, output is byte-identical to ST-run stock 2.0 TOP.TTP.

Byte-match status with this top (325 mapped fns): 13.9% strict / 45.6%
similarity / 11 byte-exact / 22 over 90% / 42 over 50%; register-prologue
agreement 61 full, 147 mask-only of 308.  (Patched HSC-1.40 TOP123.TTP, the
previous best: 13.0% / 44.9%.)
