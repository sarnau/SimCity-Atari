| ffp.s - three routines of the Sozobon FFP (fast floating point) library.
|
| These are NOT reconstruction targets in the sense the rest of src/asm is: they are library
| code, and the shipped bytes ARE a build of LIBM.A.  But the LIBM.A in tools/sozobon is a
| DIFFERENT build of it, and differs from the shipped one in three instructions - an add.l
| where the shipped code shifts, addq.w where it uses addq.l, and a compare against the wrong
| register in fp_ftoul.  The first two are the kind of choice an assembler makes; the third is
| not, so this is a different source revision, not a different assembly of the same one.
|
| Transcribed here so the placement uses these rather than the archive's members, which is the
| same treatment every other module in this directory gets.  Everything else in LIBM.A still
| comes straight out of the archive and is byte-identical.
| VERIFIED byte-exact against the image by recon/verify_asm.py.
| Syntax: GNU as (m68k-elf-as) Motorola mode - line comments use '|'.

	.text

| The 68000 encodes op-with-immediate TWO ways: the ANDI/CMPI/SUBI forms, which GNU as always
| emits, and <op> with an immediate EA (0x*0bc / 0x*07c), which this library uses.  gas has no
| mnemonic for the latter, so encode it by hand - the same treatment sound.s needs.
	.macro	andl_ea imm, dn
	.word	0xc0bc + (\dn * 0x200)
	.long	\imm
	.endm
	.macro	cmpw_ea imm, dn
	.word	0xb07c + (\dn * 0x200), \imm
	.endm
	.macro	subw_ea imm, dn
	.word	0x907c + (\dn * 0x200), \imm
	.endm

| ---- fp_ultof @ 0x4386c (52 bytes) ----
	.globl	fp_ultof
	| fp_ultof(ulong): unsigned long -> FFP.  Normalises by doubling the mantissa until the
	| sign bit is set, counting down from an exponent of 0x60 (biased 64 + 32 bits), then
	| packs the low byte of the exponent under the 24-bit mantissa.
fp_ultof:
	link	%a6,#0
	movem.l	%d3-%d4,-(%a7)
	move.l	8(%a6),%d4
	bne.s	ultof_norm
	moveq	#0,%d0
ultof_ret:
	movem.l	(%a7)+,%d3-%d4
	unlk	%a6
	rts
ultof_norm:
	move.w	#0x60,%d3
ultof_loop:
	tst.l	%d4
	ble.s	ultof_pack
	add.l	%d4,%d4			| the tree's LIBM.A has asl.l #1,%d4 here
	subq.w	#1,%d3
	bra.s	ultof_loop
ultof_pack:
	move.l	%d4,%d0
	andl_ea	0xffffff00, 0
	ext.l	%d3
	or.l	%d3,%d0
	bra.s	ultof_ret

| ---- fp_ftoi @ 0x438a0 (92 bytes) ----
	.globl	fp_ftoi
	| fp_ftoi(FFP): FFP -> signed long, via fp_ftoul on the magnitude.  A negative value has
	| its sign bit cleared, is converted, and is negated; either way an out-of-range result
	| saturates to LONG_MIN / LONG_MAX.
fp_ftoi:
	link	%a6,#-4
	move.l	%d3,-(%a7)
	move.l	8(%a6),%d3
	move.l	%d3,%d0
	andl_ea	0x80, 0
	beq.s	ftoi_pos
	eori.l	#0x80,%d3
	move.l	%d3,-(%a7)
	bsr.s	fp_ftoul
	addq.l	#4,%a7			| the tree's LIBM.A has addq.w here
	move.l	%d0,-4(%a6)
	tst.l	-4(%a6)
	bge.s	ftoi_neg
	move.l	#0x80000000,%d0
ftoi_ret:
	move.l	(%a7)+,%d3
	unlk	%a6
	rts
ftoi_neg:
	move.l	-4(%a6),%d0
	neg.l	%d0
	bra.s	ftoi_ret
ftoi_pos:
	move.l	%d3,-(%a7)
	bsr.s	fp_ftoul
	addq.l	#4,%a7			| and here
	move.l	%d0,-4(%a6)
	tst.l	-4(%a6)
	bge.s	ftoi_ok
	move.l	#0x7fffffff,%d0
	bra.s	ftoi_ret
ftoi_ok:
	move.l	-4(%a6),%d0
	bra.s	ftoi_ret

| ---- fp_ftoul @ 0x438fc (80 bytes) ----
	.globl	fp_ftoul
	| fp_ftoul(FFP): FFP -> unsigned long.  d3 keeps the 24-bit mantissa, d4 the biased
	| exponent; below bias 64 the value is under 1 and the result is 0, above 0x60 it does
	| not fit and saturates, otherwise the mantissa is shifted right by 32 - (exp - 64).
fp_ftoul:
	link	%a6,#0
	movem.l	%d3-%d4,-(%a7)
	move.l	8(%a6),%d0
	andl_ea	0xffffff00, 0
	move.l	%d0,%d3
	move.l	8(%a6),%d0
	andl_ea	0x7f, 0
	move.w	%d0,%d4
	cmpw_ea	0x40, 0		| the tree's LIBM.A compares %d4 here, not %d0
	blt.s	ftoul_zero
	tst.l	%d3
	bne.s	ftoul_big
ftoul_zero:
	moveq	#0,%d0
ftoul_ret:
	movem.l	(%a7)+,%d3-%d4
	unlk	%a6
	rts
ftoul_big:
	cmpw_ea	0x60, 4
	ble.s	ftoul_shift
	moveq	#-1,%d0
	bra.s	ftoul_ret
ftoul_shift:
	subw_ea	0x40, 4
	move.w	#0x20,%d0
	sub.w	%d4,%d0
	ext.l	%d0
	lsr.l	%d0,%d3
	move.l	%d3,%d0
	bra.s	ftoul_ret
