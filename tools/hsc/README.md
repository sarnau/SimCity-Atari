# tools/hsc - the ORIGINAL SimCity toolchain (HSC / "Heat-and-Serve C")

**This is the compiler the reconstruction is built with, and it reproduces SIMCITY.PRG exactly.**
`make link` copies **`HCC.TTP` from here** over the stock Sozobon `BIN`, runs the host
`tools/top123` between its passes, and then assembles and links with the **stock** `JAS` and `LD` -
HSC's own jas rejects what `gnuas_to_jas.py` emits, which is written for the stock assembler. The
executable that comes out is the shipped one, 257,576 bytes, sha256 `24a21af6...88571d`.

Identifying this compiler is what made that possible: the same source through the stock Sozobon
build beside it produces different code and measured 7%. (`TOP.TTP`/`TOP123.TTP` here are the Atari
builds of the optimiser, kept for all-Atari runs; the byte-identical link uses the host one.)

HCC.TTP / TOP.TTP / JAS.TTP from HSC 1.40 (Ian Lepore's enhanced Sozobon fork,
umich `Languages/hsc140.lzh`; freely distributable per its license).  SIMCITY.PRG
(10 Jun 1990) was built with this lineage at its March-1990 generation
(hcc v121 + top v123, then called "Sozobon C v1.33i") - see the memory note
`simcity-compiler-identified` for the full evidence chain.  Only HSC's top
produces the binary's `addq.l` cleanups, `(sp)` nested-call slot reuse and
fused `-(aN)` stores; HSC's jas converts same-file jsr->bsr both directions.

Usage (needs the six stemu shims these binaries require - Supexec, Setexc, Cconout,
Tgetdate, Tgettime, Fattrib - already in tools/stemu; see its README):

    python3 recon/gen_atari_build.py /tmp/hsc_tree
    mkdir -p /tmp/hsc_tree/SOZOBON/BIN && cp tools/hsc/*.TTP /tmp/hsc_tree/SOZOBON/BIN/
    tools/hsc/compile.sh /tmp/hsc_tree            # hcc -> top -> jas per module
    python3 recon/measure_hsc_match.py /tmp/hsc_tree   # vs SIMCITY.PRG, no Ghidra needed

## The hunt, as it was measured at the time

Everything below is history, kept because the reasoning is the useful part. These figures come from
`recon/measure_hsc_match.py`, which scored the compiled C function by function with the relocated
fields masked; the ladder stops at 13% because that is where compiler archaeology stopped being the
bottleneck. What closed the remaining gap was structural rather than more of this - the module
partition recovered from the binary, function order, signedness, the hand-asm objects placed
individually, and finally the link layout itself. Those are in
[../../docs/BYTE-IDENTICAL-LINK.md](../../docs/BYTE-IDENTICAL-LINK.md) and
[../../docs/RUNNABLE-BUILD.md](../../docs/RUNNABLE-BUILD.md). The gate today is `make all`, which
compares whole objects rather than sampling functions, so these percentages have no current
counterpart - they are the record of a search, not a status.

Byte-match status (reloc-masked; the compared set grew as name-mapping improved):
  6.8% / 33.3% sim / 0 exact  - Sozobon-2005 hcc+jas, 252 fns (old baseline flow, no top)
 12.5% / 43.5% sim / 8 exact  - HSC hcc+top+jas, 250 fns
 13.1% / 44.3% sim / 8 exact  - + restored `register` declarations, 250 fns
 12.0% / 43.8% sim / 9 exact  - + functions reordered to original address order and
                                fuzzy name-mapping, 303 fns (wider = harder set; on
                                the previous 250-fn set this is a small net gain)
 12.8% / 43.5% sim / 9 exact  - + register-annotation hill-climb
                                (recon/hillclimb_registers.py: per-function search
                                over register toggles/orderings, scored by masked
                                byte match; 40 improvements in 20 modules, e.g.
                                timer_expired 24->95%, obj_toggle_redraw 18->45%)
13.0% / 43.9% sim / 10 exact - + TOP123.TTP (patched top, see below) and the
                                hill-climb re-run against it; register-mask
                                agreement 133 -> 146 of 305 prologues

NOTE: tools/top123/ now carries a better `top` - the Sozobon 2.0 SOURCE with
the v123 behaviors re-created (see its README).  The byte-match pipeline uses
it (host-built) when present; TOP123.TTP below remains for all-Atari runs.

TOP123.TTP is TOP.TTP with 4 two-byte patches in lassign() (REG.C): the
registerization thresholds minlref/minpref are made a CONSTANT 4/6 instead of
1/2-once-a-movem-exists (both the initial ternaries at text 0x4888/0x4898 and
the post-assignment resets at 0x4902/0x4904; moveq immediates 1,2,1,2 -> 4,6,4,6).
Stock 1.40 caches params in d6/d7 and promotes 1-reference temps; the original
binary shows neither (money_commas keeps `width` framed, try_go keeps its
3-reference temp framed) - constant 4/6 reproduces that behavior exactly on the
probe functions.  Threshold sensitivity (3/6, 4/none) measured within noise;
`top -r` (registerization off, undocumented flag) measures clearly worse (10.5%).
The register-vars in the binary therefore come from: hcc (`register` pointers/
longs) + a conservative v123-era top for many-referenced shorts.

recon/reorder_functions.py did the reorder (245 fns across 32 files; bsr.s/bsr.w
encodings now line up - verified on try_go).  Remaining gaps, in order of yield:
(1) prologue disagreement - 54 agree / 172 differ on link+movem even after the
hill-climb, mostly top v140
over-promoting temps the era v123 left in the frame, plus annotation coverage;
(2) recon signedness diffs - FIXED, 30 sites, find_sign_sites.py reports 0;
(3) name mapping - recon/name_map.json (curated, validated by the measurer)
resolves the gen_unique_names 8-char renames (updat4_title etc.) to their
export names; coverage is 325 of the mappable C functions, 12 byte-exact.
Module membership now MATCHES the original: recon/fix_module_membership.py
derives the original source-file partition from the binary itself (same-file
calls assemble to bsr, cross-file to jsr, and files are contiguous - so merged
bsr intervals ARE the original files; 43 segments over 0x30100..0x43122) and
moves each function into its segment's owner module.  82 functions moved in
two passes; the tool now reports 0 moves and our objects' same-file call count
(454 bsr) matches the original's (448).
