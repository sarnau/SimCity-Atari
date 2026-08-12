| rng.s - The simulation RNG: Rand + mixrand (zones, disasters, sprites, tools) (hand-written 68000 assembly).
|
| One asm unit, because the two entries share a code region (and the binary's sim_rand jumps
| into Rand's tail too).  Rand(range): an additive generator over g_sim_rng[7], then the same
| 15-bit divs scaling into 0..range that sim_rand uses.  mixrand(): the same additive step but
| WITHOUT clearing the accumulator or scaling - it folds fresh entropy into the caller's d0 and
| returns it.  sim_rand (0x3197e) is the third entry into this cluster; it is reconstructed as C
| (terraform.c) and carries its own copy of the shared tail, so it is not here.
|
| Both entries index g_sim_rng by its END address (g_sim_rng+14 = one past the 7-word
| array; slot [0] is the running-sum accumulator) and walk downward with predecrement - they
| operate on g_sim_rng, NOT on the neighbouring smoke_valid[] that merely starts at that address.
| VERIFIED byte-exact by recon/verify_asm.py.

	.text

| ---- Rand @ 0x31988 (94 bytes) ----
	.globl	Rand
	.globl	mixrand
Rand:
	movea.l	#g_sim_rng+14,%a0	| a0 = &g_sim_rng[7] (one past; the loop walks down)
	moveq	#5,%d1			| 6 taps (dbf 5..0)
LRand_tail:				| sim_rand branches here in the binary (its C copy stands alone)
	clr.w	%d0
	lea	(-0x2,%a0),%a1
LRand_sum:
	move.w	-(%a1),%d2
	add.w	%d2,%d0			| accumulate the tap
	move.w	%d2,-(%a0)		| shift the state down one word
	dbf	%d1,LRand_sum
	move.w	%d0,(%a1)		| store the new sum at the head
	move.w	(0x4,%sp),%d1		| d1 = range
	addq.w	#1,%d1
	move.w	#0x7fff,%d2
	ext.l	%d2
	divs.w	%d1,%d2			| d2 = 0x7fff / (range+1)
	.word	0xc07c, 0x7fff		| and.w #0x7fff,%d0   (immediate-EA form)
	ext.l	%d0
	divs.w	%d2,%d0			| d0 = (sum & 0x7fff) / divisor
	tst.w	%d0
	bge.s	LRand_pos
	clr.w	%d0			| (unreachable for range>=0)
	rts
LRand_pos:
	subq.w	#1,%d1			| d1 = range
	cmp.w	%d1,%d0
	bgt.s	LRand_clamp
	rts
LRand_clamp:
	move.w	%d1,%d0			| clamp to range
	rts
mixrand:
	movea.l	#g_sim_rng+14,%a0
	lea	(-0x2,%a0),%a1
	moveq	#5,%d1
Lmix_sum:
	move.w	-(%a1),%d2
	add.w	%d2,%d0			| fold into the INCOMING d0 (no clear, no scale)
	move.w	%d2,-(%a0)
	dbf	%d1,Lmix_sum
	move.w	%d0,(%a1)
	rts
