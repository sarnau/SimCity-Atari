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
4. Adjacent word pushes merge into one long push (peep2.c): constant
   pairs (movew #320 + movew #200 -> movel #0x14000C8), clr.w pairs
   (-> clr.l -(sp)) and adjacent frame words (X+2(a6) + X(a6) ->
   move.l X(a6)).  The stack image is byte-identical; SIMCITY.PRG is
   full of the merged forms.

Validation against the newly-surfaced Sozobon 1.0 (Oct 1988, user's
collection): behaviors 1 and 2 plus jas's same-file jsr->bsr conversion are
STOCK 1.0 FEATURES that the 1.2/2.0 releases dropped - Ian's v123 lineage
preserved them rather than inventing them.  1.0's hcc codegen is identical to
1.2's (minus the ;var/;reg optimizer hints, which 1.2 introduced and which
the hint-based short registerization - present in the binary - depends on).
So the original's top = 1.2's registerization + 1.0's retained peepholes +
the addq.l/push-merge/indexed extras: exactly a v123.  This reconstruction is
a strict superset of stock 1.0's top on the probe battery.

Host-portability fixes: block-scope `static` declarations hoisted to file
scope, tokenizer accepts CR (the hcc-under-stemu input is CRLF).  `make` here
builds `top123`; the compile pipeline and recon/hillclimb_registers.py use it
automatically when present.  Unmodified-behavior check: with the three change
sites reverted, output is byte-identical to ST-run stock 2.0 TOP.TTP.

Byte-match status with this top (325 mapped fns): 14.5% strict / 46.6%
similarity / 12 byte-exact / 23 over 90% / 44 over 50%.  (History: 6.8% old
no-top flow, 12.5% stock HSC 1.40, 13.0% patched TOP123.TTP, 13.9% before
the push-merge rules.)  recon/analyze_divergence.py categorizes what remains.
