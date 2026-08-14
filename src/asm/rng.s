| rng.s - The additive (lagged-Fibonacci) RNGs: sprite_rand, mapgen_rand, sim_rand, mix_rand_sim (hand-written 68000 assembly).
|
| One asm unit, because three of the four entries share a single scaling tail (rand_core @ 0x31990):
|   sprite_rand(range)    0x31974 - the SPRITE   RNG over g_sprite_rng[7]     (6 taps); branches to rand_core.
|   mapgen_rand(range) 0x3197e - the TERRAIN  RNG over g_mapgen_rng[5]  (4 taps); branches to rand_core.
|   sim_rand(range)     0x31988 - the SIM      RNG over g_sim_rng[7]     (6 taps); falls into rand_core.
|   mix_rand_sim()       0x319cc - folds fresh entropy into the caller's d0 over g_sim_rng (no clear/scale).
|
| Each entry points a0 at the END of its table (base + size, e.g. g_sim_rng+14 = one past the 7-word
| array) and the loop walks DOWNWARD with predecrement: the state words live BELOW that address, and
| slot [0] (the lowest word) receives the running sum.  rand_core sums d1+1 taps into d0, shifts the
| whole state down one word, stores the sum at the head, then scales the low 15 bits of the sum into
| the closed range 0..range (range at 4(sp)).  mix_rand_sim is the same additive step WITHOUT the clear or
| scale - it adds the taps to the incoming d0 and returns it.
| VERIFIED byte-exact by recon/verify_asm.py.

	.text

| The 68000 encodes op-with-immediate TWO ways: the ORI/SUBI/CMPI/ANDI/ADDI forms, which
| GNU as always emits, and <op> with an immediate-EA (0x*03c/0x*07c), which the original
| uses.  gas has no mnemonic for the latter, so encode it by hand - readable as instructions.
	.macro	andiw_ea imm, dn
	.word	0xc07c + (\dn * 0x200), \imm
	.endm




| ---- sprite_rand @ 0x31974 (10 bytes) ----
	.globl	sprite_rand
sprite_rand:
	movea.l	#g_sprite_rng+14,%a0	| a0 = &g_sprite_rng[7] (one past; the sprite RNG)
	moveq	#5,%d1			| 6 taps (dbf 5..0)
	bra.s	rand_core

| ---- mapgen_rand @ 0x3197e (10 bytes) ----
	.globl	mapgen_rand
mapgen_rand:
	movea.l	#g_mapgen_rng+10,%a0	| a0 = &g_mapgen_rng[5] (one past; the terrain RNG)
	moveq	#3,%d1			| 4 taps (dbf 3..0)
	bra.s	rand_core

| ---- sim_rand @ 0x31988 (68 bytes) ----
	.globl	sim_rand
	.globl	rand_core
sim_rand:
	movea.l	#g_sim_rng+14,%a0	| a0 = &g_sim_rng[7] (one past; the simulation RNG)
	moveq	#5,%d1			| 6 taps
rand_core:				| shared tail: sprite_rand/mapgen_rand branch here; sim_rand falls in
	clr.w	%d0
	lea	(-0x2,%a0),%a1
Lrand_sum:
	move.w	-(%a1),%d2
	add.w	%d2,%d0			| accumulate the tap
	move.w	%d2,-(%a0)		| shift the state down one word
	dbf	%d1,Lrand_sum
	move.w	%d0,(%a1)		| store the new sum at the head
	move.w	(0x4,%sp),%d1		| d1 = range
	addq.w	#1,%d1
	move.w	#0x7fff,%d2
	ext.l	%d2
	divs.w	%d1,%d2			| d2 = 0x7fff / (range+1)
	andiw_ea	0x7fff, 0		| and.w #0x7fff,%d0   (immediate-EA form)
	ext.l	%d0
	divs.w	%d2,%d0			| d0 = (sum & 0x7fff) / divisor
	tst.w	%d0
	bge.s	Lrand_pos
	clr.w	%d0			| (unreachable for range>=0)
	rts
Lrand_pos:
	subq.w	#1,%d1			| d1 = range
	cmp.w	%d1,%d0
	bgt.s	Lrand_clamp
	rts
Lrand_clamp:
	move.w	%d1,%d0			| clamp to range
	rts

| ---- mix_rand_sim @ 0x319cc (26 bytes) ----
	.globl	mix_rand_sim
mix_rand_sim:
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
