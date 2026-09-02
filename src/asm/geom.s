| geom.s - The rectangle geometry block, hand-written 68000 assembly.
|
| rc_intersect, rect_equal and in_map_bounds are one block: all three are frameless, read
| their arguments SP-relative, and SHARE a single "return 0" tail at the end of
| rc_intersect.  hcc emits "link a6,#0" for any function with parameters, so none of these
| can have come out of the compiler; and the shared tail means they only assemble correctly
| as one unit, which is why they live here together.
| VERIFIED byte-exact against the image by recon/verify_asm.py.
| Syntax: GNU as (m68k-elf-as) Motorola mode - line comments use '|'.

	.text

| ---- rc_intersect @ 0x319e6 (94 bytes) ----
	.globl	rc_intersect
	| rc_intersect(GRECT *r1, GRECT *r2): clip r2 in place to its overlap with r1.
	| d2 holds the rightmost left edge, d0 the leftmost right edge; a zero or negative
	| width or height leaves through the shared tail below with d0 = 0.
rc_intersect:
	movea.l	4(%a7),%a0
	movea.l	8(%a7),%a1
	move.w	(%a1),%d0
	move.w	(%a0),%d1
	move.w	%d0,%d2
	cmp.w	%d1,%d2
	bgt.s	rci_x1
	move.w	%d1,%d2
rci_x1:
	add.w	4(%a1),%d0
	add.w	4(%a0),%d1
	cmp.w	%d1,%d0
	blt.s	rci_x2
	move.w	%d1,%d0
rci_x2:
	move.w	%d2,(%a1)
	sub.w	%d2,%d0
	ble.s	rc_intersect_ret0
	move.w	%d0,4(%a1)
	move.w	2(%a1),%d0
	move.w	2(%a0),%d1
	move.w	%d0,%d2
	cmp.w	%d1,%d2
	bgt.s	rci_y1
	move.w	%d1,%d2
rci_y1:
	add.w	6(%a1),%d0
	add.w	6(%a0),%d1
	cmp.w	%d1,%d0
	blt.s	rci_y2
	move.w	%d1,%d0
rci_y2:
	move.w	%d2,2(%a1)
	sub.w	%d2,%d0
	ble.s	rc_intersect_ret0
	move.w	%d0,6(%a1)
	moveq	#1,%d0
	rts
	| the shared exit: rect_equal and in_map_bounds branch here too
rc_intersect_ret0:
	clr.w	%d0
	rts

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

| ---- in_map_bounds @ 0x31a58 (20 bytes) ----
	.globl	in_map_bounds
	| in_map_bounds(short x, short y): both compares are UNSIGNED, so a negative
	| coordinate fails the high test without a separate sign check.
in_map_bounds:
	cmpi.w	#119,4(%a7)
	bhi.s	rc_intersect_ret0
	cmpi.w	#99,6(%a7)
	bhi.s	rc_intersect_ret0
	moveq	#1,%d0
	rts
