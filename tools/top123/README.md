# tools/top123 - reconstruction of HSC's March-1990 `top` (v123)

**This optimiser is in the byte-identical build path.** `tools/stemu/link.sh` builds it (`make -s -C
tools/top123`) and runs every module through it between hcc and jas - 48 optimised, 0 passed
through, in the link that reproduces SIMCITY.PRG exactly. Without it the link came out **9,314 bytes
of TEXT over** the shipped size: hcc alone does neither the peepholes nor the register work, and
that difference was the whole gap. Each rule below is therefore no longer a hypothesis from a probe
battery - a build that matches the original byte for byte exercises all of them.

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
5. The indexed-addressing rewrite (peep2.c) - independently described in
   Tohru Nisimura's contemporaneous "top v1.2x" change notes (Usenet,
   Oct 1990): [ext.l Dn +] add.l #base,Dn + move.l Dn,Am + use of (Am)
   becomes move.l #base,Am + use of 0(Am,Dn.w).  Plus asl.w #1,Dn ->
   add.w Dn,Dn (peep1.c; the original has 397 add-doubles and zero
   asl.w #1) and ext.l Dn + asl.l #k,Dn -> asl.w #k,Dn + ext.l Dn
   (word-shift-first, as v121's hcc emitted; valid while the shifted
   word fits 15 bits, an assumption the original build itself made).
   Takes our objects from 13 to 207 indexed-mode uses vs the
   original's 261.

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
scope, tokenizer accepts CR (the hcc-under-stemu input is CRLF).  `make` here builds `top123`; `link.sh` builds it for you and uses it
unconditionally (a module the optimiser rejects would be passed through
unoptimised and the link would stop matching - it currently rejects none).  Unmodified-behavior check: with the three change
sites reverted, output is byte-identical to ST-run stock 2.0 TOP.TTP.

Since then: the ";rgs"/";sret" hint channel (recon/tag_register_hints.py
reads the C source and tags register-declared word locals and short/void
return types into the hcc output), the REGDECL registerization model
(markreg/reg.c: register-declared shorts always promote; others still by
the 4/6 thresholds - the pure v123 model promotes ONLY declared ones, but
needs the sources seeded with the original's register declarations first),
moveq #0 -> clr.w d0 before epilogues in ;sret functions, the frame-array
variant of the indexed rewrite (ext.l+lea+adda+use -> lea + 0(Am,Dn.w)),
and the loop-preserving block layout: bwalk now reverses a conditional
whose target is the textually-next block, so loop bodies stay inline
(SIMCITY.PRG never rotates them) while if/else keeps the stock
depth-first shape.  15.0% strict / 47.9% / 15 byte-exact / 45 over 50%.

Earlier status (before this round): 15.2% strict / 48.1%
similarity / 12 byte-exact / 24 over 90% / 47 over 50%.  (History: 6.8% old
no-top flow, 12.5% stock HSC 1.40, 13.0% patched TOP123.TTP, 13.9% + push
merge -> 14.5%, + indexed rewrite -> 15.2%.)  recon/analyze_divergence.py
categorizes what remains.

## Those percentages are history

They came from `recon/measure_hsc_match.py`, which sampled functions with the relocated fields
masked, and they were the right instrument while the optimiser was being reconstructed rule by rule.
They are not a current status: the build is byte-identical now, and `make all` compares whole
objects rather than sampling. What took it from ~15% to exact was structural work on the source and
the link - the module partition recovered from the binary, function order, signedness, the hand-asm
objects placed individually, the BSS and common layout - recorded in
[../../docs/BYTE-IDENTICAL-LINK.md](../../docs/BYTE-IDENTICAL-LINK.md). Re-running the measurer
today will not print 100%; it answers a question nobody needs to ask any more.

If a change here ever alters a byte, `make all` says so immediately, which is a far tighter
constraint on this optimiser than any of the figures above.
