| geom.s - Rectangle geometry helper (rect_equal), hand-written 68000 assembly.
|
| A leaf comparator reading its GRECT args SP-relative (no LINK frame).  Kept as assembly
| (never reconstructed as C) and VERIFIED byte-exact by recon/verify_asm.py.
| Syntax: GNU as (m68k-elf-as) Motorola mode - line comments use '|'.

	.text

| ---- rect_equal @ 0x31a44 (20 bytes) ----
	.globl	rect_equal
	| rect_equal(GRECT *a, GRECT *b): compare two GRECTs (4 shorts) as two longs.  Returns d0=1
	| when equal; a mismatch branches into rc_intersect's shared "return 0" tail (clr.w d0; rts)
	| at 0x31a40 - a hand-asm code-sharing trick across the neighbouring C function.
rect_equal:
	movea.l	4(%a7),%a0
	movea.l	8(%a7),%a1
	cmpm.l	(%a0)+,(%a1)+
	bne.s	rc_intersect_ret0
	cmpm.l	(%a0)+,(%a1)+
	bne.s	rc_intersect_ret0
	moveq	#1,%d0
	rts
