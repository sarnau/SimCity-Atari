| power.s - The power-grid flood fill (hand-written 68000 assembly).
|
| 0x38910-0x38be2 is one contiguous block of five routines that the compiler cannot have
| produced.  do_power_scan sets and tests the g_power_map bits with bset/btst taking the bit
| number in a REGISTER - hcc always builds a mask with asl.w + and.w/or.w and has no bit
| instruction at all - keeps the two coordinate stacks live in a1/a2 across a jsr (saving
| those caller-saved registers itself, which no compiler does), and uses a4/a5/a6 as ordinary
| variables.  set_power_bit / check_power / get_power_bit are the same bitmap accessors
| written out longhand.
|
| The algorithm is Micropolis's DoPowerScan: pop a coordinate off power_stack_x/y, walk the
| conductive tiles out from it (CONDBIT = 0x4000), mark each one powered in g_power_map, and
| push a new stack entry whenever a cell has more than one unvisited neighbour.  Each power
| plant contributes a budget of cells (700 coal / 2000 nuclear); running out raises the
| brownout message.  Every 256 cells it yields to the scheduler, which is what makes the
| register saves around the call necessary.
|
| Syntax: GNU as (m68k-elf-as) Motorola mode - line comments use '|'.  Sozobon int = 16-bit.
| The '| ---- name @ addr (N bytes) ----' lines delimit routines for recon/verify_asm.py,
| which assembles each at its real address and compares it to the shipped binary.

	.text

| The 68000 encodes op-with-immediate TWO ways: the ANDI/CMPI/ADDI forms, which GNU as always
| emits, and <op> with an immediate EA (mode 7 reg 4), which this assembler used.  gas has no
| mnemonic for the latter, so encode it by hand.  (Same macros as render.s; each module is
| assembled on its own, so they are repeated rather than shared.)
	.macro	andib_ea imm, dn
	.word	0xc03c + (\dn * 0x200), \imm
	.endm
	.macro	andiw_ea imm, dn
	.word	0xc07c + (\dn * 0x200), \imm
	.endm
	.macro	cmpib_ea imm, dn
	.word	0xb03c + (\dn * 0x200), \imm
	.endm
	.macro	cmpiw_ea imm, dn
	.word	0xb07c + (\dn * 0x200), \imm
	.endm
| add.l #imm,Dn - the immediate is a 32-bit address, so it must be a .long the linker can
| relocate, not a pair of .word halves.
	.macro	addil_ea imm, dn
	.word	0xd0bc + (\dn * 0x200)
	.long	\imm
	.endm

| ---- pop_density_scan @ 0x38910 (492 bytes) ----
| Micropolis DoPowerScan.  Ghidra still carries the old name; this is the power flood fill -
| its neighbours are update_tile_power and push_power_stack, and it walks power_stack_x/y.
|   a1 = power_stack_x   a2 = power_stack_y   a4 = stack index   a3 = g_power_map
|   d4 = x   d5 = y   d2 = power budget   d3 = cells consumed   d6 = resume direction
	.globl	pop_density_scan
pop_density_scan:
         movem.l	%d3-%d7/%a3-%a6,-(%a7)
         movea.l	#g_power_map,%a3
         move.w	#0x320,-(%a7)		| 800 words = the whole power bitmap
         clr.w	-(%a7)
         move.l	%a3,-(%a7)
         jsr	memsetw			| memsetw(g_power_map, 0, 800)
         addq.l	#0x8,%a7
         clr.l	-(%a7)
         jsr	task_yield_l		| task_yield(0)
         addq.l	#0x4,%a7
         movea.l	#power_stack_x,%a1
         movea.l	#power_stack_y,%a2
         moveq	#0x0,%d0
         move.w	power_stack_num,%d0
         movea.l	%d0,%a4
         moveq	#0x0,%d4
         moveq	#0x0,%d5
         move.w	#0x2bc,%d2		| 700 cells per coal plant
         muls.w	coal_plant_count,%d2
         move.w	#0x7d0,%d0		| 2000 cells per nuclear plant
         muls.w	nuclear_plant_count,%d0
         add.l	%d0,%d2
         moveq	#0x0,%d3
pscan_pop:
         move.l	%a4,%d0
         ble.b	pscan_done		| stack empty: the grid is walked
         move.b	0x0(%a1,%a4.w),%d4
         move.b	0x0(%a2,%a4.w),%d5
         subq.l	#0x1,%a4
         moveq	#0x4,%d6		| 4 = "no resume direction", start at pscan_mark
pscan_step:
         addq.l	#0x1,%d3
         cmp.l	%d2,%d3
         ble.b	pscan_budget
         tst.w	g_message
         bne.b	pscan_done
         move.w	#0x28,g_message		| out of generating capacity: brownout
pscan_done:
         move.l	%a4,%d0
         move.w	%d0,power_stack_num
         movem.l	(%a7)+,%d3-%d7/%a3-%a6
         rts
pscan_budget:
         move.w	%d3,%d0
         andib_ea 0xff,0
         cmpib_ea 0xff,0
         bne.b	pscan_resume		| every 256th cell, let the other tasks run
         movem.l	%d2/%a1-%a2,-(%a7)	| d2/a1/a2 are caller-saved and live across the call
         clr.l	-(%a7)
         jsr	task_yield_l
         addq.l	#0x4,%a7
         movem.l	(%a7)+,%d2/%a1-%a2
pscan_resume:
         tst.w	%d6			| resume the walk in the direction we stopped at
         beq.w	pscan_north_l
         subq.w	#0x1,%d6
         beq.w	pscan_east_l
         subq.w	#0x1,%d6
         beq.w	pscan_south_l
         subq.w	#0x1,%d6
         beq.w	pscan_west_l
pscan_mark:
         move.w	%d4,%d0			| power_map bit index = (x >> 4) + (y << 3), by words
         asr.w	#0x4,%d0
         move.w	%d5,%d1
         asl.w	#0x3,%d1
         add.w	%d1,%d0
         add.w	%d0,%d0
         ext.l	%d0
         movea.l	%d0,%a0
         move.w	%d4,%d1
         andiw_ea 0xf,1
         move.w	0x0(%a3,%a0.w),%d0
         bset.l	%d1,%d0			| mark (x,y) powered
         move.w	%d0,0x0(%a3,%a0.w)
         clr.w	%d7			| d7 = unvisited conductive neighbours found
         clr.w	%d1			| d1 = direction 0..4
pscan_dir:
         cmpiw_ea 0x4,1
         bge.w	pscan_push
         cmpiw_ea 0x2,7
         bge.w	pscan_push		| two neighbours already: stop probing
         movea.l	%d4,%a5			| save (x,y) - the probe moves them
         movea.l	%d5,%a6
         tst.w	%d1
         beq.b	pscan_north
         cmpiw_ea 0x1,1
         beq.b	pscan_east
         cmpiw_ea 0x2,1
         beq.b	pscan_south
         cmpiw_ea 0x3,1
         beq.b	pscan_west
         cmpiw_ea 0x4,1
         beq.b	pscan_probe
         bra.b	pscan_restore
pscan_west:
         subq.w	#0x1,%d4
         bge.b	pscan_probe
         clr.w	%d4
         bra.b	pscan_restore
pscan_south:
         addq.w	#0x1,%d5
         cmpiw_ea 0x63,5
         ble.b	pscan_probe
         moveq	#0x63,%d5
         bra.b	pscan_restore
pscan_east:
         addq.w	#0x1,%d4
         cmpiw_ea 0x77,4
         ble.b	pscan_probe
         moveq	#0x77,%d4
         bra.b	pscan_restore
pscan_north:
         subq.w	#0x1,%d5
         bge.b	pscan_probe
         clr.w	%d5
         bra.b	pscan_restore
pscan_probe:
         swap	%d1			| park the direction in the high half of d1
         move.w	%d4,%d0
         asr.w	#0x4,%d0
         move.w	%d5,%d1
         asl.w	#0x3,%d1
         add.w	%d1,%d0
         add.w	%d0,%d0
         move.w	0x0(%a3,%d0.w),%d0
         move.w	%d4,%d1
         andiw_ea 0xf,1
         btst.l	%d1,%d0
         bne.b	pscan_unswap		| already powered: not a new neighbour
         move.w	%d4,%d0			| sim_map[x][y] via map_col_ptrs
         asl.w	#0x2,%d0
         ext.l	%d0
         addil_ea map_col_ptrs,0
         movea.l	%d0,%a0
         move.w	%d5,%d0
         add.w	%d0,%d0
         ext.l	%d0
         add.l	(%a0),%d0
         movea.l	%d0,%a0
         move.w	(%a0),%d0
         andiw_ea 0x4000,0		| CONDBIT: does this tile conduct?
         bne.b	pscan_found
pscan_unswap:
         swap	%d1
pscan_restore:
         move.l	%a5,%d4
         move.l	%a6,%d5
         bra.b	pscan_next_dir
pscan_found:
         swap	%d1
         move.l	%a5,%d4
         move.l	%a6,%d5
         addq.w	#0x1,%d7
         move.w	%d1,%d6			| remember which way to resume
pscan_next_dir:
         addq.w	#0x1,%d1
         bra.w	pscan_dir
pscan_push:
         cmpiw_ea 0x1,7
         ble.b	pscan_walk		| 0 or 1 neighbours: just keep walking
         move.l	%a4,%d0
         cmpiw_ea 0xbb6,0		| 2998 - stack full?
         bge.b	pscan_walk
         addq.l	#0x1,%a4		| branch point: push (x,y) to come back to
         move.b	%d4,0x0(%a1,%a4.w)
         move.b	%d5,0x0(%a2,%a4.w)
pscan_walk:
         tst.w	%d7
         bne.w	pscan_step		| a neighbour to move to: keep going
         bra.w	pscan_pop		| dead end: take the next stacked coordinate
| The long-branch copies of the four moves, reached from the resume chain at pscan_resume.
pscan_west_l:
         subq.w	#0x1,%d4
         bge.w	pscan_mark
         clr.w	%d4
         bra.w	pscan_mark
pscan_south_l:
         addq.w	#0x1,%d5
         cmpiw_ea 0x63,5
         ble.w	pscan_mark
         moveq	#0x63,%d5
         bra.w	pscan_mark
pscan_east_l:
         addq.w	#0x1,%d4
         cmpiw_ea 0x77,4
         ble.w	pscan_mark
         moveq	#0x77,%d4
         bra.w	pscan_mark
pscan_north_l:
         subq.w	#0x1,%d5
         bge.w	pscan_mark
         clr.w	%d5
         bra.w	pscan_mark

| The three accessors below take no arguments: like Micropolis they work on the current tile
| held in the sim_x / sim_y / cur_tile globals.

| ---- push_power_stack @ 0x38afc (52 bytes) ----
| Add the current tile to the power walk's work list.  The coordinates are stored as bytes,
| so each one is the LOW half of its short (sim_x+1 on a big-endian 68000).
	.globl	push_power_stack
push_power_stack:
         cmpi.w	#0xbb6,power_stack_num		| 2998 entries max
         bge.b	pps_full
         addq.w	#0x1,power_stack_num
         move.w	power_stack_num,%d0
         movea.l	#power_stack_x,%a0
         move.b	sim_x+0x1,0x0(%a0,%d0.w)
         movea.l	#power_stack_y,%a0
         move.b	sim_y+0x1,0x0(%a0,%d0.w)
pps_full:
         rts

| ---- set_power_bit @ 0x38b30 (44 bytes) ----
| Mark the current tile powered in g_power_map.  Bit index = (x >> 4) + (y << 3) words,
| bit number = x & 15.
	.globl	set_power_bit
set_power_bit:
         move.w	sim_x,%d0
         move.w	%d0,%d2
         asr.w	#0x4,%d0
         move.w	sim_y,%d1
         asl.w	#0x3,%d1
         add.w	%d1,%d0
         andiw_ea 0xf,2
         add.w	%d0,%d0
         movea.l	#g_power_map,%a0
         move.w	0x0(%a0,%d0.w),%d1
         bset.l	%d2,%d1
         move.w	%d1,0x0(%a0,%d0.w)
         rts

| ---- check_power @ 0x38b5c (78 bytes) ----
| Is the current tile powered?  A power plant always is, whatever the bitmap says.
	.globl	check_power
check_power:
         cmpi.w	#0x330,cur_tile			| NUCLEAR
         beq.b	cp_plant
         cmpi.w	#0x2ee,cur_tile			| POWERPLANT
         bne.b	cp_lookup
cp_plant:
         moveq	#0x1,%d0
         rts
cp_lookup:
         move.w	sim_x,%d0
         move.w	%d0,%d2
         asr.w	#0x4,%d0
         move.w	sim_y,%d1
         asl.w	#0x3,%d1
         add.w	%d1,%d0
         cmpiw_ea 0x320,0		| 800 words: off the end of the bitmap?
         blt.b	cp_in
         clr.w	%d0
         rts
cp_in:
         add.w	%d0,%d0
         movea.l	#g_power_map,%a0
         andiw_ea 0xf,2
         clr.w	%d1
         bset.l	%d2,%d1				| build the mask, then test by AND
         move.w	0x0(%a0,%d0.w),%d0
         and.w	%d1,%d0
         rts

| ---- get_power_bit @ 0x38baa (56 bytes) ----
| get_power_bit(x, y) - the same lookup without the power-plant special case, returning
| TILE_POWERED or 0.  Unlike the three above this one is passed its coordinates, and reads
| them straight off the stack with no frame at all - a shape hcc cannot produce.
	.globl	get_power_bit
get_power_bit:
         move.w	0x4(%a7),%d0
         move.w	0x6(%a7),%d1
         move.w	%d0,%d2
         asr.w	#0x4,%d0
         asl.w	#0x3,%d1
         add.w	%d1,%d0
         cmpiw_ea 0x320,0
         blt.b	gpb_in
         clr.w	%d0
         rts
gpb_in:
         add.w	%d0,%d0
         movea.l	#g_power_map,%a0
         andiw_ea 0xf,2
         move.w	0x0(%a0,%d0.w),%d0
         btst.l	%d2,%d0
         beq.b	gpb_off
         move.w	#-0x8000,%d0		| TILE_POWERED
         rts
gpb_off:
         moveq	#0x0,%d0
         rts

| ==== bss @ ASM05 ====
| The power-scan stack, 0x7176c..0x72ee0 - this object's own .bss, not a common (see the note
| in libc.s).  Nothing outside power.s touches either array; push_power_stack caps the index at
| 2998 and do_power_scan pops from the same pair.  bssgap1 is the four bytes the shipped binary
| allocates after power_stack_y that nothing references at all.
	.globl	power_stack_x
power_stack_x:
	.space	3000
	.globl	power_stack_y
power_stack_y:
	.space	3000
	.globl	bssgap1
bssgap1:
	.space	4
