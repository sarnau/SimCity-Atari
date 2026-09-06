| render.s - Bit-level raster primitives (hand-written 68000 assembly).
|
| These are the parts of the draw pipeline the original wrote directly in 68000 assembly:
| 4-plane word-interleaved BitBlt and line/tile/minimap rasterisers.  They are NOT
| reconstructable as clean C (self-modifying combine ops, plane-interleaved movep, computed
| jump tables), so they are kept as assembly - but, unlike the older Ghidra pseudo-listings,
| each routine here is transcribed into real Motorola syntax and VERIFIED byte-exact against
| the original binary by recon/verify_asm.py (assemble with m68k-elf-as, compare the machine
| code to the bytes at the function's address).  Global/label names carry their meaning; the
| verifier .set's each to its address so the absolute-addressing bytes still match exactly.
|
| Syntax: GNU as (m68k-elf-as) Motorola mode - line comments use '|'.  Sozobon int = 16-bit.
| The '; ---- name @ addr (N bytes) ----' lines delimit routines for the verifier.

	.text

| The 68000 encodes op-with-immediate TWO ways: the ORI/SUBI/CMPI/ANDI/ADDI forms, which
| GNU as always emits, and <op> with an immediate-EA (0x*03c/0x*07c), which the original
| uses.  gas has no mnemonic for the latter, so encode it by hand - readable as instructions.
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
	.macro	subiw_ea imm, dn
	.word	0x907c + (\dn * 0x200), \imm
	.endm




| which is what GNU as always emits, and AND/CMP with an immediate-EA (0xC07C/0xB07C family),
| which is what the original uses.  gas has no mnemonic for the latter, so it must be encoded
| by hand; these macros do that while keeping the source readable as instructions.


| ---- animate_tiles @ 0x3b86a (102 bytes) ----
	.globl	animate_tiles
	| animate_tiles(short *rect): rect = {x, y, w, h}.  For every tile in the w*h block whose
	| TILE_ANIMATED bit (bit 11) is set, replace its 10-bit id with tile_anim_next[id] (keeping
	| the top flag bits) - stepping each animated tile to its next frame.  map_col_ptrs[x][y]
	| locates the first tile; a1 then walks down a column, +200 bytes to step to the next column.
animate_tiles:
	movea.l	4(%a7),%a0		| a0 -> rect {x,y,w,h}
	movem.l	%d3-%d7/%a3,-(%a7)
	movea.l	#map_col_ptrs,%a1
	movem.w	(%a0)+,%d0-%d1		| d0 = x, d1 = y
	asl.w	#2,%d0			| x * 4 (pointer size)
	movea.l	(0,%a1,%d0.w),%a1	| a1 = map_col_ptrs[x]  (the column)
	add.w	%d1,%d1			| y * 2
	adda.l	%d1,%a1			| a1 = &map[x][y]  (first tile)
	movem.w	(%a0),%d2-%d3		| d2 = w, d3 = h
	subq.w	#1,%d2			| dbf counts
	subq.w	#1,%d3
	move.w	#0xfc00,%d4		| flag-bit mask (top 6 bits)
	move.w	#0x3ff,%d5		| tile-id mask (low 10 bits)
	moveq	#0x0b,%d6		| TILE_ANIMATED = bit 11
	movea.l	#tile_anim_next,%a0
	movea.l	#0xc8,%a3		| +200 bytes = next column of tiles
L3a:
	move.w	%d3,%d7			| d7 = h counter (per column)
	movea.l	%a1,%a2			| a2 walks this column
L3e:
	move.w	(%a2),%d0		| d0 = tile
	btst	%d6,%d0			| animated?
	beq.s	L54
	move.w	%d0,%d1
	and.w	%d4,%d1			| d1 = flag bits
	and.w	%d5,%d0			| d0 = tile id
	add.w	%d0,%d0			| id * 2
	move.w	(0,%a0,%d0.w),%d0	| d0 = tile_anim_next[id]
	or.w	%d1,%d0			| re-apply flags
	move.w	%d0,(%a2)		| store next frame
L54:
	addq.l	#2,%a2			| next tile down the column
	dbf	%d7,L3e
	adda.l	%a3,%a1			| next column (+200 bytes)
	dbf	%d2,L3a
	movem.l	(%a7)+,%d3-%d7/%a3
	rts

| ---- icon8_map_draw @ 0x3fd12 (100 bytes) ----
	.globl	icon8_map_draw
	.globl	plot_map_icon8_draw
	| icon8_map_draw(byte *bitmap, short glyph, short x, short y): plot an 8-row 4-plane glyph
	| from map_icon8_bitmaps[glyph] into `bitmap` at (x,y).  The minimap renderers bsr straight
	| to plot_map_icon8_draw with glyph/x/y already in d0/d1/d2 and the bitmap in a1.
icon8_map_draw:
	movea.l	4(%a7),%a1		| a1 = destination bitmap
	move.w	8(%a7),%d0		| d0 = glyph index
	move.w	0xa(%a7),%d1		| d1 = x
	move.w	0xc(%a7),%d2		| d2 = y
plot_map_icon8_draw:
	lsl.w	#5,%d0			| glyph * 32 bytes
	movea.l	#map_icon8_bitmaps,%a0
	lea	(0,%a0,%d0.w),%a0	| a0 = &glyph bitmap
	lsl.w	#6,%d2			| y * 64 (bytes per row)
	move.w	%d1,%d0
	andiw_ea	0x0001, 0		| and.w #1,%d0    (immediate-EA form; gas would emit andi)
	andib_ea	0x00fe, 1		| and.b #0xfe,%d1
	lsl.w	#2,%d1			| (x & ~1) * 4
	add.w	%d1,%d0
	add.w	%d2,%d0			| d0 = byte offset of (x,y) in the interleaved bitmap
	lea	(0,%a1,%d0.w),%a2	| a2 = destination pixel
	move.l	(%a0)+,%d0
	movep.l	%d0,0(%a2)		| plane-interleaved row 0
	move.l	(%a0)+,%d0
	movep.l	%d0,0x40(%a2)		| row 1
	move.l	(%a0)+,%d0
	movep.l	%d0,0x80(%a2)		| row 2
	move.l	(%a0)+,%d0
	movep.l	%d0,0xc0(%a2)		| row 3
	move.l	(%a0)+,%d0
	movep.l	%d0,0x100(%a2)		| row 4
	move.l	(%a0)+,%d0
	movep.l	%d0,0x140(%a2)		| row 5
	move.l	(%a0)+,%d0
	movep.l	%d0,0x180(%a2)		| row 6
	move.l	(%a0),%d0
	movep.l	%d0,0x1c0(%a2)		| row 7
	rts

| ---- cover_minimap_draw @ 0x3fca2 (112 bytes) ----
	.globl	cover_minimap_draw
	| cover_minimap_draw(short *src, short mode): render the 15x13 coverage overlay into
	| g_minimap_bitmap, one 8x8 glyph per cell.  Each source value is clamped, shifted to a
	| 0..15 index into cover_glyphs_min (mode picks the table half), and plotted via
	| plot_map_icon8_draw at cell (14-col, (12-row)*8).
cover_minimap_draw:
	movea.l	4(%a7),%a0		| a0 = source overlay map
	move.w	8(%a7),%d0		| d0 = mode
	movem.l	%d3-%d7/%a3-%a4,-(%a7)
	movea.l	%a0,%a3			| a3 walks the source
	move.w	%d0,%d3			| d3 = mode
	move.w	#0xf0,%d6		| value mask
	moveq	#0x10,%d7		| upper-half table offset
	movea.l	#cover_glyphs_min,%a4
	movea.l	#g_minimap_bitmap,%a1
	moveq	#0x0e,%d4		| columns 14..0
Lcov_col:
	moveq	#0x0c,%d5		| rows 12..0
Lcov_row:
	move.w	(%a3)+,%d0		| d0 = coverage value
	beq.s	Lcov_skip		| zero: nothing to draw
	tst.w	%d3
	bne.s	Lcov_signed
	cmpiw_ea	0x00ff, 0		| cmp.w #0xff,%d0   (immediate-EA form)
	bcs.s	Lcov_plot
	move.w	#0xff,%d0		| clamp to 255
	bra.s	Lcov_plot
Lcov_signed:
	move.w	%d7,%d3
	cmpiw_ea	0x007f, 0		| cmp.w #0x7f,%d0
	ble.s	Lcov_lo
	moveq	#0x7f,%d0		| clamp high
Lcov_lo:
	cmpiw_ea	0xff81, 0		| cmp.w #0xff81,%d0
	bge.s	Lcov_plot
	moveq	#-127,%d0		| clamp low
Lcov_plot:
	and.w	%d6,%d0			| value & 0xf0
	lsr.w	#4,%d0			| -> 0..15
	add.w	%d3,%d0			| + table half
	move.b	(0,%a4,%d0.w),%d0	| glyph = cover_glyphs_min[idx]
	moveq	#0x0e,%d1
	sub.w	%d4,%d1			| x = 14 - col
	moveq	#0x0c,%d2
	sub.w	%d5,%d2			| y = 12 - row
	asl.w	#3,%d2			| y * 8
	bsr.s	plot_map_icon8_draw
Lcov_skip:
	dbf	%d5,Lcov_row
	dbf	%d4,Lcov_col
	movem.l	(%a7)+,%d3-%d7/%a3-%a4
	rts

| ---- ovl_minimap_draw @ 0x3fc14 (142 bytes) ----
	.globl	ovl_minimap_draw
	| ovl_minimap_draw(byte *src): dithered translucent overlay straight into the planes of
	| g_minimap_bitmap.  For each source cell it picks a 4-plane pattern pair from
	| minimap_overlay_masks[2][16] (indexed by value>>2 & 0x3c; row 1 at +0x40), masks it into the running
	| plane words d4/d5, rotates the checkerboard masks d6/d7 by 2, and every other column
	| (carry from the ror) commits d4/d5 via movep.l and steps a3 to the next 16px group.
ovl_minimap_draw:
	movea.l	4(%a7),%a0		| a0 = source overlay map
	movem.l	%d3-%d7/%a3-%a6,-(%a7)
	movea.l	#g_minimap_bitmap,%a2
	movea.l	#minimap_overlay_masks,%a6
	movea.l	#0x3f3f3f3f,%a4		| checkerboard seed
	moveq	#0x31,%d3		| 49 columns (48..0)
Lov_col:
	movea.l	%d3,%a5			| stash column counter
	movea.l	%a0,%a1			| a1 walks the source row
	addq.l	#1,%a0
	movea.l	%a2,%a3			| a3 = plane cursor
	lea	0x80(%a2),%a2		| next column pair of the bitmap
	move.l	%a4,%d6			| d6 = checkerboard mask
	move.l	%a4,%d7
	not.l	%d7			| d7 = complement mask
	move.l	#0x70001,%d0		| 16px-group stride selector (swapped each step)
	movep.l	0(%a3),%d4		| load current plane words
	movep.l	0x40(%a3),%d5
	moveq	#0x3b,%d1		| 60 rows (59..0)
Lov_row:
	clr.w	%d2
	move.b	(%a1),%d2		| d2 = cell value
	beq.s	Lov_next		| zero: leave planes as-is
	lsr.b	#2,%d2
	andib_ea	0x003c, 2		| and.b #0x3c,%d2   (immediate-EA form)
	move.l	0x40(%a6,%d2.w),%d3	| bottom pattern
	move.l	(0,%a6,%d2.w),%d2	| top pattern
	and.l	%d6,%d4			| keep checkerboard-selected bits
	and.l	%d6,%d5
	and.l	%d7,%d2			| overlay the pattern in the gaps
	and.l	%d7,%d3
	or.l	%d2,%d4
	or.l	%d3,%d5
Lov_next:
	ror.l	#2,%d6			| advance the checkerboard
	ror.l	#2,%d7
	bcc.s	Lov_adv			| commit only every other column
	movep.l	%d4,0(%a3)
	movep.l	%d5,0x40(%a3)
	lea	(0,%a3,%d0.w),%a3	| step to the next 16px group
	swap	%d0
	movep.l	0(%a3),%d4		| reload planes there
	movep.l	0x40(%a3),%d5
Lov_adv:
	lea	0x32(%a1),%a1		| next source row (+50)
	dbf	%d1,Lov_row
	move.l	%a5,%d3
	dbf	%d3,Lov_col
	movem.l	(%a7)+,%d3-%d7/%a3-%a6
	rts

| ---- transp_minimap_draw @ 0x3fa12 (256 bytes) ----
	.globl	transp_minimap_draw
	| transp_minimap_draw(void): classify every tile of the map by id range into a 4-plane
	| colour (road/rail/nothing) and dither it into g_minimap_bitmap.  a0 walks the live map via
	| map_col_ptrs[0]; d3 accumulates one 16px group's planes, committed by movep.l every other
	| column as the d4/d5 checkerboard masks rotate.
transp_minimap_draw:
	movem.l	%d3-%d7/%a3-%a6,-(%a7)
	movea.l	map_col_ptrs,%a0	| a0 = &map[0][0]
	movea.l	#g_minimap_bitmap,%a2
	movea.l	#0xc8,%a4		| +200 bytes = next map column
	movea.l	#0x7f7f7f7f,%a5		| checkerboard mask
	movea.l	#-0x7f7f7f80,%a6	| = 0x80808080, its complement
	move.w	#0x3ff,%d7		| tile-id mask
	moveq	#0x63,%d0		| 100 columns (99..0)
Lt_col:
	movea.l	%a0,%a1			| a1 walks this map column
	addq.l	#2,%a0
	movea.l	%a2,%a3			| a3 = plane cursor
	lea	0x40(%a2),%a2		| next minimap column
	move.l	%a5,%d4			| checkerboard
	move.l	%a6,%d5
	move.l	#0x70001,%d6		| 16px-group stride selector
	movep.l	0(%a3),%d3		| load current plane word
	moveq	#0x77,%d1		| 120 rows (119..0)
Lt_row:
	move.w	(%a1),%d2		| d2 = tile
	adda.l	%a4,%a1			| step down the column
	and.w	%d7,%d2			| tile id
	bne.s	Lt_c0
	move.l	#0xffff00,%d2		| id 0
	bra.w	Lt_commit
Lt_c0:
	cmpiw_ea	0x0004, 2		| cmp.w #0x4,%d2   (immediate-EA form)
	bne.s	Lt_c1
	move.l	#-0xffff01,%d2
	bra.s	Lt_commit
Lt_c1:
	cmpiw_ea	0x0015, 2		| cmp.w #0x15,%d2
	bge.s	Lt_c2
	move.l	#-0x1000000,%d2
	bra.s	Lt_commit
Lt_c2:
	cmpiw_ea	0x0028, 2		| cmp.w #0x28,%d2
	bge.s	Lt_c3
	move.l	#0xff0000,%d2
	bra.s	Lt_commit
Lt_c3:
	cmpiw_ea	0x002c, 2		| cmp.w #0x2c,%d2
	bge.s	Lt_c4
	move.l	#0xff00ff,%d2
	bra.s	Lt_commit
Lt_c4:
	cmpiw_ea	0x0040, 2		| cmp.w #0x40,%d2
	bge.s	Lt_c5
	move.l	#0xff,%d2
	bra.s	Lt_commit
Lt_c5:
	cmpiw_ea	0x00cf, 2		| cmp.w #0xcf,%d2
	bge.s	Lt_c6
	move.l	#-0x1000000,%d2
	bra.s	Lt_commit
Lt_c6:
	cmpiw_ea	0x00dd, 2		| cmp.w #0xdd,%d2
	bge.s	Lt_c7
	move.l	#0xffffff,%d2
	bra.s	Lt_commit
Lt_c7:
	cmpiw_ea	0x00ed, 2		| cmp.w #0xed,%d2
	bge.s	Lt_c8
	move.l	#-0xff0100,%d2
	bra.s	Lt_commit
Lt_c8:
	cmpiw_ea	0x00ef, 2		| cmp.w #0xef,%d2
	bge.s	Lt_c9
	move.l	#-0xff0001,%d2
	bra.s	Lt_commit
Lt_c9:
	move.l	#-0x100,%d2
Lt_commit:
	and.l	%d4,%d3			| keep checkerboard bits
	and.l	%d5,%d2			| colour in the gaps
	or.l	%d2,%d3
	ror.l	#1,%d4			| advance the checkerboard
	ror.l	#1,%d5
	bcc.s	Lt_next			| commit only every other column
	movep.l	%d3,0(%a3)
	lea	(0,%a3,%d6.w),%a3	| next 16px group
	swap	%d6
	movep.l	0(%a3),%d3
Lt_next:
	dbf	%d1,Lt_row
	dbf	%d0,Lt_col
	movem.l	(%a7)+,%d3-%d7/%a3-%a6
	rts

| ---- power_minimap_draw @ 0x3fb12 (258 bytes) ----
	.globl	power_minimap_draw
	| power_minimap_draw(void): like transp_minimap_draw, but first tests the tile's power
	| bits (bit 10 = power line, bit 14, bit 15 = powered) to pick a powered/unpowered colour,
	| falling back to the same id-range cascade.  Dithered into g_minimap_bitmap via movep.l.
power_minimap_draw:
	movem.l	%d3-%d7/%a3-%a6,-(%a7)
	movea.l	map_col_ptrs,%a0
	movea.l	#g_minimap_bitmap,%a2
	movea.l	#0xc8,%a4
	movea.l	#0x7f7f7f7f,%a5
	movea.l	#-0x7f7f7f80,%a6
	move.w	#0x3ff,%d7
	moveq	#0x63,%d0		| 100 columns
Lp_col:
	movea.l	%a0,%a1
	addq.l	#2,%a0
	movea.l	%a2,%a3
	lea	0x40(%a2),%a2
	move.l	%a5,%d4
	move.l	%a6,%d5
	move.l	#0x70001,%d6
	movep.l	0(%a3),%d3
	moveq	#0x77,%d1		| 120 rows
Lp_row:
	move.w	(%a1),%d2
	adda.l	%a4,%a1
	btst	#0xa,%d2			| zone centre (TILE_ZONE)?
	bne.s	Lp_powered
	btst	#0xe,%d2			| conductive (TILE_CONDUCT)?
	bne.s	Lp_b14
	and.w	%d7,%d2
	bne.s	Lp_c0
	move.l	#0xffff00,%d2
	bra.s	Lp_commit
Lp_c0:
	cmpiw_ea	0x0004, 2		| cmp.w #0x4,%d2   (immediate-EA form)
	bne.s	Lp_c1
	move.l	#-0xffff01,%d2
	bra.s	Lp_commit
Lp_c1:
	cmpiw_ea	0x0015, 2		| cmp.w #0x15,%d2
	bge.s	Lp_c2
	move.l	#-0x1000000,%d2
	bra.s	Lp_commit
Lp_c2:
	cmpiw_ea	0x0028, 2		| cmp.w #0x28,%d2
	bge.s	Lp_c3
	move.l	#0xff0000,%d2
	bra.s	Lp_commit
Lp_c3:
	cmpiw_ea	0x002c, 2		| cmp.w #0x2c,%d2
	bge.s	Lp_c4
	move.l	#0xff00ff,%d2
	bra.s	Lp_commit
Lp_c4:
	cmpiw_ea	0x0040, 2		| cmp.w #0x40,%d2
	bge.s	Lp_c5
	move.l	#0xff,%d2
	bra.s	Lp_commit
Lp_c5:
	move.l	#-0x100,%d2
	bra.s	Lp_commit
Lp_b14:
	move.l	#-0xff0001,%d2
	bra.s	Lp_commit
Lp_powered:
	btst	#0xf,%d2			| powered flag
	bne.s	Lp_pc
	move.l	#-0x1000000,%d2
	bra.s	Lp_commit
Lp_pc:
	and.w	%d7,%d2
	cmpiw_ea	0x0330, 2		| cmp.w #0x330,%d2  (power plant)
	beq.s	Lp_plant
	cmpiw_ea	0x02ee, 2		| cmp.w #0x2ee,%d2  (nuclear)
	beq.s	Lp_plant
	moveq	#-1,%d2
	bra.s	Lp_commit
Lp_plant:
	move.l	#-0xff01,%d2
Lp_commit:
	and.l	%d4,%d3
	and.l	%d5,%d2
	or.l	%d2,%d3
	ror.l	#1,%d4
	ror.l	#1,%d5
	bcc.s	Lp_next
	movep.l	%d3,0(%a3)
	lea	(0,%a3,%d6.w),%a3
	swap	%d6
	movep.l	0(%a3),%d3
Lp_next:
	dbf	%d1,Lp_row
	dbf	%d0,Lp_col
	movem.l	(%a7)+,%d3-%d7/%a3-%a6
	rts

| ---- draw_minimap_base @ 0x3f94c (198 bytes) ----
	.globl	draw_minimap_base
	| draw_minimap_base(void): the plain terrain minimap - each tile's id range picks a 4-plane
	| colour (water/dirt/tree/road/rail/...) dithered into g_minimap_bitmap via movep.l and the
	| rotating checkerboard.  transp_minimap_draw/_power are this with extra classification.
draw_minimap_base:
	movem.l	%d3-%d7/%a3-%a6,-(%a7)
	movea.l	map_col_ptrs,%a0
	movea.l	#g_minimap_bitmap,%a2
	movea.l	#0xc8,%a4
	movea.l	#0x7f7f7f7f,%a5
	movea.l	#-0x7f7f7f80,%a6
	move.w	#0x3ff,%d7
	moveq	#0x63,%d0		| 100 columns
Lb_col:
	movea.l	%a0,%a1
	addq.l	#2,%a0
	movea.l	%a2,%a3
	lea	0x40(%a2),%a2
	move.l	%a5,%d4
	move.l	%a6,%d5
	move.l	#0x70001,%d6
	movep.l	0(%a3),%d3
	moveq	#0x77,%d1		| 120 rows
Lb_row:
	move.w	(%a1),%d2
	adda.l	%a4,%a1
	and.w	%d7,%d2
	bne.s	Lb_c0
	move.l	#0xffff00,%d2
	bra.s	Lb_commit
Lb_c0:
	cmpiw_ea	0x0004, 2		| cmp.w #0x4,%d2   (immediate-EA form)
	bne.s	Lb_c1
	move.l	#-0xffff01,%d2
	bra.s	Lb_commit
Lb_c1:
	cmpiw_ea	0x0015, 2		| cmp.w #0x15,%d2
	bge.s	Lb_c2
	move.l	#-0x1000000,%d2
	bra.s	Lb_commit
Lb_c2:
	cmpiw_ea	0x0028, 2		| cmp.w #0x28,%d2
	bge.s	Lb_c3
	move.l	#0xff0000,%d2
	bra.s	Lb_commit
Lb_c3:
	cmpiw_ea	0x002c, 2		| cmp.w #0x2c,%d2
	bge.s	Lb_c4
	move.l	#0xff00ff,%d2
	bra.s	Lb_commit
Lb_c4:
	cmpiw_ea	0x0040, 2		| cmp.w #0x40,%d2
	bge.s	Lb_c5
	move.l	#0xff,%d2
	bra.s	Lb_commit
Lb_c5:
	move.l	#-0x100,%d2
Lb_commit:
	and.l	%d4,%d3
	and.l	%d5,%d2
	or.l	%d2,%d3
	ror.l	#1,%d4
	ror.l	#1,%d5
	bcc.s	Lb_next
	movep.l	%d3,0(%a3)
	lea	(0,%a3,%d6.w),%a3
	swap	%d6
	movep.l	0(%a3),%d3
Lb_next:
	dbf	%d1,Lb_row
	dbf	%d0,Lb_col
	movem.l	(%a7)+,%d3-%d7/%a3-%a6
	rts

| ---- draw_map_tile @ 0x3b8d0 (226 bytes) ----
	.globl	draw_map_tile
	| draw_map_tile(short *rect, short x, short y): blit a rect of 8x8 tiles from g_tile_images
	| into the g_map_offscreen buffer at TILE position (x,y) - x*8px, y*8 scanlines.  a0 =
	| destination scanline base; a1 walks the live map via map_col_ptrs[col][row].  Each tile is
	| 32 bytes = 8 rows of one long, and each long is written 4-plane-interleaved with movep.l
	| (rows 0x80 apart, +0x400 down to the next tile row; d5 alternates +1/+7 across).  A ZONE
	| centre (bit 10 = TILE_ZONE) that is NOT powered (bit 15) draws LIGHTNINGBOLT (0x33b) on the
	| g_cursor_box_blink phase instead of its own id - that is the unpowered-zone blink.
draw_map_tile:
	movea.l	4(%a7),%a2		| a2 -> rect {col,row,w,h}
	move.w	8(%a7),%d0		| d0 = x pixel
	moveq	#0,%d1
	move.w	0xa(%a7),%d1		| d1 = y pixel
	movem.l	%d3-%d7/%a3-%a6,-(%a7)
	movea.l	#g_map_offscreen,%a0
	asl.w	#3,%d1
	asl.w	#7,%d1			| y * 1024 (bytes per tile row)
	adda.l	%d1,%a0
	move.l	#0x70001,%d5		| 16px-group stride selector
	move.w	%d0,%d1
	andib_ea	0x00fe, 1		| and.b #0xfe,%d1   (immediate-EA form)
	lsl.w	#2,%d1			| (x & ~1) * 4
	andiw_ea	0x0001, 0		| and.w #1,%d0
	beq.s	Ldmt_even
	addq.w	#1,%d1
	swap	%d5
Ldmt_even:
	adda.l	%d1,%a0			| a0 = first destination pixel
	movea.l	#map_col_ptrs,%a1
	move.w	(%a2)+,%d0		| col
	lsl.w	#2,%d0
	movea.l	(0,%a1,%d0.w),%a1	| a1 = map column
	move.w	(%a2)+,%d0		| row
	add.w	%d0,%d0
	lea	(0,%a1,%d0.w),%a1	| a1 = &map[col][row]
	move.w	(%a2)+,%d1		| w
	subq.w	#1,%d1
	move.w	(%a2),%d2		| h
	subq.w	#1,%d2
	move.w	#0x3ff,%d3		| tile-id mask
	moveq	#0xa,%d4		| bit 10 = animated
	move.w	g_cursor_box_blink,%d6
	movea.l	#g_tile_images,%a2
	movea.l	#0x400,%a3		| +0x400 = next tile row in the offscreen
Ldmt_yloop:
	move.w	%d2,%d7			| d7 = column counter
	movea.l	%a0,%a4			| a4 = dest cursor
	movea.l	%a1,%a5			| a5 = map cursor
Ldmt_xloop:
	move.w	(%a5)+,%d0		| d0 = tile
	btst	%d4,%d0			| animated?
	bne.s	Ldmt_anim
Ldmt_plot:
	and.w	%d3,%d0			| tile id
	lsl.w	#5,%d0			| * 32 bytes
	lea	(0,%a2,%d0.w),%a6	| a6 = &tile image
	move.l	(%a6)+,%d0
	movep.l	%d0,0(%a4)		| plane-interleaved row 0
	move.l	(%a6)+,%d0
	movep.l	%d0,0x80(%a4)
	move.l	(%a6)+,%d0
	movep.l	%d0,0x100(%a4)
	move.l	(%a6)+,%d0
	movep.l	%d0,0x180(%a4)
	move.l	(%a6)+,%d0
	movep.l	%d0,0x200(%a4)
	move.l	(%a6)+,%d0
	movep.l	%d0,0x280(%a4)
	move.l	(%a6)+,%d0
	movep.l	%d0,0x300(%a4)
	move.l	(%a6),%d0
	movep.l	%d0,0x380(%a4)
	adda.l	%a3,%a4			| next tile across
	dbf	%d7,Ldmt_xloop
	lea	0xc8(%a1),%a1		| next map row (+200)
	lea	(0,%a0,%d5.w),%a0	| next offscreen 16px group
	swap	%d5
	dbf	%d1,Ldmt_yloop
	clr.w	g_view_box_drawn
	movem.l	(%a7)+,%d3-%d7/%a3-%a6
	rts
Ldmt_anim:
	btst	#0xf,%d0			| powered special?
	bne.s	Ldmt_plot
	tst.w	%d6			| blink on?
	beq.s	Ldmt_plot
	move.w	#0x33b,%d0		| force the blink tile
	bra.s	Ldmt_plot

| ---- blit_offscreen @ 0x421ba (666 bytes) ----
	.globl	blit_offscreen
	| blit_offscreen(short *desc, short *xy): masked 4-plane BitBlt of a sprite from `desc`
	| (width, then per-row plane words + a source pointer) into g_map_offscreen at cell xy={x,y}.
	| d0's low nibble is the pixel shift; the code branches to a word-aligned fast path, a
	| shift-<=7 path, and a shift->7 path (each rotating the 4 plane words and AND/OR-masking
	| them into the destination a word at a time).
blit_offscreen:
	movea.l	4(%a7),%a0
	movea.l	8(%a7),%a1
	movem.l	%d3-%d7/%a3,-(%a7)
	movem.w	(%a1),%d0-%d1		| d0 = x, d1 = y
	asl.w	#7,%d1
	movea.l	#g_map_offscreen,%a1
	movea.l	#0x80,%a2		| row stride
	lea	(0,%a1,%d1.w),%a1
	move.w	%d0,%d1
	andib_ea	0x00f0, 1		| and.b #-0x10,%d1  (immediate-EA form)
	asr.w	#1,%d1
	lea	(0,%a1,%d1.w),%a1	| a1 = destination word
	movem.w	(%a0)+,%d1-%d2		| d1 = width, d2 = height
	subq.w	#1,%d2
	movea.l	(%a0),%a0		| a0 = source plane data
	andiw_ea	0x000f, 0		| and.w #0xf,%d0    (pixel shift)
	bne.s	Lbo_shift
	subq.w	#1,%d1			| ---- word-aligned fast path ----
	asr.w	#4,%d1
Lbo_al_col:
	movea.l	%a1,%a3
	move.w	%d1,%d0
Lbo_al_row:
	movem.l	(%a0)+,%d3-%d4
	move.l	%d3,%d5
	or.l	%d4,%d5
	move.l	%d5,%d6
	swap	%d6
	or.l	%d6,%d5
	not.l	%d5
	and.l	%d5,(%a3)
	or.l	%d3,(%a3)+
	and.l	%d5,(%a3)
	or.l	%d4,(%a3)+
	dbf	%d0,Lbo_al_row
	adda.l	%a2,%a1
	dbf	%d2,Lbo_al_col
	bra.w	Lbo_exit
Lbo_shift:
	cmpib_ea	0x0010, 1		| cmp.b #0x10,%d1   (width == 16?)
	bne.w	Lbo_wide
	cmpiw_ea	0x0007, 0		| cmp.w #0x7,%d0
	bgt.s	Lbo_s16hi
	moveq	#0x10,%d3		| ---- 16px, shift<=7 ----
	suba.l	%d3,%a2
Lbo_s16lo:
	moveq	#0,%d3
	move.l	%d3,%d4
	move.l	%d3,%d5
	move.l	%d3,%d6
	move.w	(%a0)+,%d3
	move.w	(%a0)+,%d4
	move.w	(%a0)+,%d5
	move.w	(%a0)+,%d6
	ror.l	%d0,%d3
	ror.l	%d0,%d4
	ror.l	%d0,%d5
	ror.l	%d0,%d6
	move.l	%d3,%d7
	or.l	%d4,%d7
	or.l	%d5,%d7
	or.l	%d6,%d7
	not.l	%d7
	and.w	%d7,(%a1)
	or.w	%d3,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d4,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d5,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d6,(%a1)+
	swap	%d3
	swap	%d4
	swap	%d5
	swap	%d6
	swap	%d7
	and.w	%d7,(%a1)
	or.w	%d3,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d4,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d5,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d6,(%a1)+
	adda.l	%a2,%a1
	dbf	%d2,Lbo_s16lo
	bra.w	Lbo_exit
Lbo_s16hi:
	subiw_ea	0x0010, 0		| sub.w #0x10,%d0  (immediate-EA form)
					| ---- 16px, shift>7 ----
	neg.w	%d0
	lea	0x8(%a1),%a3
	subq.l	#0x8,%a2
Lbo_s16hi_row:
	moveq	#0,%d3
	move.l	%d3,%d4
	move.l	%d3,%d5
	move.l	%d3,%d6
	move.w	(%a0)+,%d3
	move.w	(%a0)+,%d4
	move.w	(%a0)+,%d5
	move.w	(%a0)+,%d6
	asl.l	%d0,%d3
	asl.l	%d0,%d4
	asl.l	%d0,%d5
	asl.l	%d0,%d6
	move.l	%d3,%d7
	or.l	%d4,%d7
	or.l	%d5,%d7
	or.l	%d6,%d7
	not.l	%d7
	and.w	%d7,(%a3)
	or.w	%d3,(%a3)+
	and.w	%d7,(%a3)
	or.w	%d4,(%a3)+
	and.w	%d7,(%a3)
	or.w	%d5,(%a3)+
	and.w	%d7,(%a3)
	or.w	%d6,(%a3)+
	swap	%d3
	swap	%d4
	swap	%d5
	swap	%d6
	swap	%d7
	and.w	%d7,(%a1)
	or.w	%d3,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d4,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d5,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d6,(%a1)+
	adda.l	%a2,%a1
	adda.l	%a2,%a3
	dbf	%d2,Lbo_s16hi_row
	bra.w	Lbo_exit
Lbo_wide:
	cmpiw_ea	0x0007, 0		| cmp.w #0x7,%d0
	bgt.w	Lbo_wide_hi
	moveq	#0x18,%d3		| ---- 24px, shift<=7 ----
	suba.l	%d3,%a2
Lbo_wide_lo:
	moveq	#0,%d3
	move.l	%d3,%d4
	move.l	%d3,%d5
	move.l	%d3,%d6
	move.w	(%a0)+,%d3
	move.w	(%a0)+,%d4
	move.w	(%a0)+,%d5
	move.w	(%a0)+,%d6
	ror.l	%d0,%d3
	ror.l	%d0,%d4
	ror.l	%d0,%d5
	ror.l	%d0,%d6
	move.l	%d3,%d7
	or.l	%d4,%d7
	or.l	%d5,%d7
	or.l	%d6,%d7
	not.l	%d7
	and.w	%d7,(%a1)
	or.w	%d3,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d4,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d5,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d6,(%a1)+
	swap	%d3
	swap	%d4
	swap	%d5
	swap	%d6
	swap	%d7
	and.w	%d7,(%a1)
	or.w	%d3,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d4,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d5,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d6,(%a1)+
	moveq	#0,%d3
	move.l	%d3,%d4
	move.l	%d3,%d5
	move.l	%d3,%d6
	move.w	(%a0)+,%d3
	move.w	(%a0)+,%d4
	move.w	(%a0)+,%d5
	move.w	(%a0)+,%d6
	ror.l	%d0,%d3
	ror.l	%d0,%d4
	ror.l	%d0,%d5
	ror.l	%d0,%d6
	move.l	%d3,%d7
	or.l	%d4,%d7
	or.l	%d5,%d7
	or.l	%d6,%d7
	not.l	%d7
	subq.l	#0x8,%a1
	and.w	%d7,(%a1)
	or.w	%d3,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d4,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d5,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d6,(%a1)+
	swap	%d3
	swap	%d4
	swap	%d5
	swap	%d6
	swap	%d7
	and.w	%d7,(%a1)
	or.w	%d3,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d4,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d5,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d6,(%a1)+
	adda.l	%a2,%a1
	dbf	%d2,Lbo_wide_lo
	bra.w	Lbo_exit
Lbo_wide_hi:
	subiw_ea	0x0010, 0		| sub.w #0x10,%d0  (immediate-EA form)
	neg.w	%d0
	lea	0x8(%a1),%a3
	moveq	#0x10,%d3
	suba.l	%d3,%a2
Lbo_wide_hi_row:
	moveq	#0,%d3
	move.l	%d3,%d4
	move.l	%d3,%d5
	move.l	%d3,%d6
	move.w	(%a0)+,%d3
	move.w	(%a0)+,%d4
	move.w	(%a0)+,%d5
	move.w	(%a0)+,%d6
	asl.l	%d0,%d3
	asl.l	%d0,%d4
	asl.l	%d0,%d5
	asl.l	%d0,%d6
	move.l	%d3,%d7
	or.l	%d4,%d7
	or.l	%d5,%d7
	or.l	%d6,%d7
	not.l	%d7
	and.w	%d7,(%a3)
	or.w	%d3,(%a3)+
	and.w	%d7,(%a3)
	or.w	%d4,(%a3)+
	and.w	%d7,(%a3)
	or.w	%d5,(%a3)+
	and.w	%d7,(%a3)
	or.w	%d6,(%a3)+
	swap	%d3
	swap	%d4
	swap	%d5
	swap	%d6
	swap	%d7
	and.w	%d7,(%a1)
	or.w	%d3,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d4,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d5,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d6,(%a1)+
	moveq	#0,%d3
	move.l	%d3,%d4
	move.l	%d3,%d5
	move.l	%d3,%d6
	move.w	(%a0)+,%d3
	move.w	(%a0)+,%d4
	move.w	(%a0)+,%d5
	move.w	(%a0)+,%d6
	asl.l	%d0,%d3
	asl.l	%d0,%d4
	asl.l	%d0,%d5
	asl.l	%d0,%d6
	move.l	%d3,%d7
	or.l	%d4,%d7
	or.l	%d5,%d7
	or.l	%d6,%d7
	not.l	%d7
	and.w	%d7,(%a3)
	or.w	%d3,(%a3)+
	and.w	%d7,(%a3)
	or.w	%d4,(%a3)+
	and.w	%d7,(%a3)
	or.w	%d5,(%a3)+
	and.w	%d7,(%a3)
	or.w	%d6,(%a3)+
	swap	%d3
	swap	%d4
	swap	%d5
	swap	%d6
	swap	%d7
	and.w	%d7,(%a1)
	or.w	%d3,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d4,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d5,(%a1)+
	and.w	%d7,(%a1)
	or.w	%d6,(%a1)+
	adda.l	%a2,%a1
	adda.l	%a2,%a3
	dbf	%d2,Lbo_wide_hi_row
Lbo_exit:
	movem.l	(%a7)+,%d3-%d7/%a3
	rts

| ---- masked_offscreen_blit @ 0x42454 (302 bytes) ----
	.globl	masked_offscreen_blit
	| masked_offscreen_blit(short *pos, short *dims, short *clip): like blit_offscreen but clips
	| the sprite to the map edges.  A negative clip x/y (bit 31 flag in d7) trims the source and
	| shifts a3/a4; a right edge past 0x100 (clears bit 6 = "no right column") drops the trailing
	| 16px group.  Each row shifts the four plane words right (lsr.l) and AND/OR-masks them in.
masked_offscreen_blit:
	movea.l	4(%a7),%a0
	movea.l	8(%a7),%a1
	movea.l	0xc(%a7),%a2
	movem.l	%d3-%d7/%a3-%a6,-(%a7)
	moveq	#0,%d0
	moveq	#0,%d7			| d7 = flags (bit31 = clipped left, bit6 = right column)
	movea.l	#g_map_offscreen,%a4
	movea.l	4(%a0),%a3		| a3 = source plane data
	move.w	4(%a2),%d6		| width
	subq.w	#1,%d6
	asr.w	#4,%d6
	addq.w	#1,%d6			| d6 = 16px groups
	move.w	%d6,%d0
	asl.w	#3,%d0
	movea.l	%d0,%a5			| a5 = group stride in bytes
	move.w	6(%a1),%d5		| height
	move.w	(%a2),%d0		| clip x
	bpl.s	Lbm_xpos
	neg.w	%d0			| ---- negative x: trim left ----
	bset	#0x1f,%d7
	subq.w	#1,%d0
	asr.w	#4,%d0
	addq.w	#1,%d0
	sub.w	%d0,%d6
	asl.w	#3,%d0
	adda.l	%d0,%a3
	bra.s	Lbm_x2
Lbm_xpos:
	asr.w	#1,%d0
	andiw_ea	0xfff8, 0		| and.w #-8,%d0    (immediate-EA form)
	adda.l	%d0,%a4
Lbm_x2:
	move.w	2(%a2),%d1		| clip y
	bpl.s	Lbm_ypos
	neg.w	%d1			| ---- negative y: trim top ----
	move.l	%a5,%d0
	mulu.w	%d1,%d0
	adda.l	%d0,%a3
	bra.s	Lbm_y2
Lbm_ypos:
	asl.w	#7,%d1
	ext.l	%d1
	adda.l	%d1,%a4
Lbm_y2:
	bset	#0x6,%d7		| assume a trailing right column
	move.w	(%a2),%d0
	move.w	%d0,%d4
	andiw_ea	0x000f, 4		| and.w #0xf,%d4   (left shift amount)
	add.w	(%a0),%d0
	cmpiw_ea	0x0100, 0		| cmp.w #0x100,%d0
	ble.s	Lbm_nort
	bclr	#0x6,%d7		| clipped at right edge: no trailing column
	move.w	4(%a1),%d6
	move.w	%d6,%d0
	asr.w	#4,%d6
	andiw_ea	0x000f, 0		| and.w #0xf,%d0
	beq.s	Lbm_nort
	addq.w	#1,%d6
Lbm_nort:
	subq.w	#1,%d5
	move.w	%d5,%d0
	move.w	%d4,%d5			| d5 = shift amount
	movea.l	%d6,%a6
Lbm_yloop:
	movea.l	%d0,%a0			| a0 = remaining rows
	move.l	%a6,%d6
	movea.l	%a3,%a1
	movea.l	%a4,%a2
	tst.l	%d7
	blt.s	Lbm_skip1		| clipped left: skip the first group's fetch
	moveq	#0,%d1
	move.l	%d1,%d2
	move.l	%d1,%d3
	move.l	%d1,%d4
	bra.s	Lbm_load
Lbm_xloop:
	move.w	(%a1)+,%d1
	move.w	(%a1)+,%d2
	move.w	(%a1)+,%d3
	move.w	(%a1)+,%d4
	lsr.l	%d5,%d1
	lsr.l	%d5,%d2
	lsr.l	%d5,%d3
	lsr.l	%d5,%d4
	move.l	%d1,%d0
	or.l	%d2,%d0
	or.l	%d3,%d0
	or.l	%d4,%d0
	not.l	%d0
	and.w	%d0,(%a2)
	or.w	%d1,(%a2)+
	and.w	%d0,(%a2)
	or.w	%d2,(%a2)+
	and.w	%d0,(%a2)
	or.w	%d3,(%a2)+
	and.w	%d0,(%a2)
	or.w	%d4,(%a2)+
Lbm_skip1:
	move.l	-8(%a1),%d1
	move.l	-6(%a1),%d2
	move.l	-4(%a1),%d3
	move.l	-2(%a1),%d4
Lbm_load:
	dbf	%d6,Lbm_xloop
	btst	#0x6,%d7		| trailing right column?
	beq.s	Lbm_next
	clr.w	%d1
	clr.w	%d2
	clr.w	%d3
	clr.w	%d4
	lsr.l	%d5,%d1
	lsr.l	%d5,%d2
	lsr.l	%d5,%d3
	lsr.l	%d5,%d4
	move.l	%d1,%d0
	or.l	%d2,%d0
	or.l	%d3,%d0
	or.l	%d4,%d0
	not.l	%d0
	and.w	%d0,(%a2)
	or.w	%d1,(%a2)+
	and.w	%d0,(%a2)
	or.w	%d2,(%a2)+
	and.w	%d0,(%a2)
	or.w	%d3,(%a2)+
	and.w	%d0,(%a2)
	or.w	%d4,(%a2)+
Lbm_next:
	lea	0x80(%a4),%a4
	adda.l	%a5,%a3
	move.l	%a0,%d0
	dbf	%d0,Lbm_yloop
	movem.l	(%a7)+,%d3-%d7/%a3-%a6
	rts

| ---- blit_bitmap @ 0x31cc2 (1426 bytes) ----
	.globl	blit_bitmap
	| blit_bitmap(short **src, short *dst, short *rect): 4-plane masked BitBlt from an offscreen
	| bitmap to g_screen_base.  Handles a left partial column (blit_edge_mask_left), a right
	| partial column (edge_mask_right_blit), and the middle full columns.  For an aligned middle
	| run it dispatches through a 17-entry jump table (Lbb_jtab) to one of 16 unrolled move.l
	| copy loops (Lbb_w0..w15) sized by width; wide runs use the 16px/24px movep.l paths.
blit_bitmap:
	movea.l	4(%a7),%a0
	movea.l	8(%a7),%a1
	movea.l	0xc(%a7),%a2
	movem.l	%d3-%d7/%a3-%a6,-(%a7)
	moveq	#0,%d0
	move.l	%d0,%d1
	move.l	#0x70001,%d6		| 16px-group stride selectors
	move.l	%d6,%d7
	movem.w	(%a2),%d0-%d1		| d0 = x, d1 = y
	asl.w	#5,%d1
	move.w	%d1,%d2
	asl.w	#2,%d1
	add.w	%d2,%d1			| y * 160 (screen bytes per row)
	movea.l	g_screen_base,%a5
	adda.l	%d1,%a5
	move.w	%d0,%d3
	move.w	%d0,%d1
	andib_ea	0x00f0, 0		| and.b #-0x10,%d0   (immediate-EA form)
	asr.w	#1,%d0
	andib_ea	0x0008, 1		| and.b #0x8,%d1
	beq.s	Lbb_1
	swap	%d7
	addq.w	#1,%d0
Lbb_1:
	adda.l	%d0,%a5			| a5 = destination word on screen
	move.w	#0xa0,%d0
	movea.l	%d0,%a6			| a6 = screen row stride (160)
	movea.l	(%a0),%a3		| a3 = source bitmap
	move.w	(%a1)+,%d0
	move.w	%d0,%d4
	move.w	%d0,%d1
	andib_ea	0x00f0, 0		| and.b #-0x10,%d0
	asr.w	#1,%d0
	andib_ea	0x0008, 1		| and.b #0x8,%d1
	beq.s	Lbb_2
	swap	%d6
	addq.w	#1,%d0
Lbb_2:
	adda.l	%d0,%a3
	move.w	8(%a0),%d0
	asl.w	#3,%d0
	movea.l	%d0,%a4			| a4 = source row stride
	move.w	(%a1)+,%d1
	beq.s	Lbb_3
	mulu.w	%d0,%d1
Lbb_3:
	adda.l	%d1,%a3
	move.w	%d3,%d0
	or.w	%d4,%d0
	andib_ea	0x000f, 0		| and.b #0xf,%d0    (any sub-word alignment?)
	bne.s	Lbb_left
	move.w	(%a1),%d0
	andib_ea	0x000f, 0		| and.b #0xf,%d0
	beq.w	Lbb_disp		| word-aligned: dispatch through the jump table
	andib_ea	0x0007, 0		| and.b #0x7,%d0
	beq.w	Lbb_big
	bra.s	Lbb_mid
Lbb_left:
	andiw_ea	0x0007, 4		| and.w #0x7,%d4    (left partial column width)
	beq.s	Lbb_mid
	move.w	%d4,%d0
	movea.l	#blit_edge_mask_left,%a2
	asl.w	#2,%d0
	move.l	(0,%a2,%d0.w),%d5	| d5 = left edge mask
	move.w	(%a1),%d0
	add.w	%d4,%d0
	cmpiw_ea	0x0008, 0		| cmp.w #0x8,%d0
	ble.w	Lbb_rt
	move.w	2(%a1),%d0
	subq.w	#1,%d0
	move.l	%d5,%d1
	not.l	%d1
	movea.l	%a3,%a0
	movea.l	%a5,%a2
Lbb_left_loop:
	movep.l	0(%a0),%d2
	and.l	%d5,%d2
	movep.l	0(%a2),%d3
	and.l	%d1,%d3
	or.l	%d2,%d3
	movep.l	%d3,0(%a2)
	adda.l	%a4,%a0
	adda.l	%a6,%a2
	dbf	%d0,Lbb_left_loop
	lea	(0,%a3,%d6.w),%a3
	swap	%d6
	lea	(0,%a5,%d7.w),%a5
	swap	%d7
	subq.w	#8,%d4
	add.w	%d4,(%a1)
	beq.w	Lbb_exit
Lbb_mid:
	moveq	#-1,%d5
	clr.w	%d4
	move.w	(%a1),%d3
	move.w	%d3,%d0
	asr.w	#3,%d0
	beq.w	Lbb_rt
	subq.w	#1,%d0
	andiw_ea	0x0007, 3		| and.w #0x7,%d3
	beq.s	Lbb_mid2
	asl.w	#2,%d3
	movea.l	#edge_mask_right_blit,%a0
	move.l	(0,%a0,%d3.w),%d5
	move.w	2(%a1),%d4
	subq.w	#1,%d4
Lbb_mid_col:
	movea.l	%d4,%a2
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	move.l	%d6,%d1
	move.l	%d7,%d2
	move.w	%d0,%d3
Lbb_mid_row:
	movep.l	0(%a0),%d4
	lea	(0,%a0,%d1.w),%a0
	swap	%d1
	movep.l	%d4,0(%a1)
	lea	(0,%a1,%d2.w),%a1
	swap	%d2
	dbf	%d3,Lbb_mid_row
	movep.l	0(%a0),%d3
	and.l	%d5,%d3
	movep.l	0(%a1),%d4
	not.l	%d5
	and.l	%d5,%d4
	not.l	%d5
	or.l	%d3,%d4
	movep.l	%d4,0(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	move.l	%a2,%d4
	dbf	%d4,Lbb_mid_col
	bra.w	Lbb_exit
Lbb_mid2:
	move.w	2(%a1),%d1
	subq.w	#1,%d1
Lbb_mid2_col:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	move.l	%d6,%d2
	move.l	%d7,%d3
	move.w	%d0,%d4
Lbb_mid2_row:
	movep.l	0(%a0),%d5
	lea	(0,%a0,%d2.w),%a0
	swap	%d2
	movep.l	%d5,0(%a1)
	lea	(0,%a1,%d3.w),%a1
	swap	%d3
	dbf	%d4,Lbb_mid2_row
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_mid2_col
	bra.w	Lbb_exit
Lbb_rt:
	movem.w	(%a1),%d0-%d1
	add.w	%d4,%d0
	subq.w	#1,%d0
	asl.w	#2,%d0
	movea.l	#edge_mask_right_blit,%a0
	and.l	(0,%a0,%d0.w),%d5
	subq.w	#1,%d1
	move.l	%d5,%d0
	not.l	%d0
Lbb_rt_loop:
	movep.l	0(%a3),%d2
	and.l	%d5,%d2
	movep.l	0(%a5),%d3
	and.l	%d0,%d3
	or.l	%d2,%d3
	movep.l	%d3,0(%a5)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_rt_loop
	bra.s	Lbb_exit
Lbb_disp:
	movem.w	(%a1),%d0-%d1
	cmpiw_ea	0x0100, 0		| cmp.w #0x100,%d0
	bgt.s	Lbb_big
	asr.w	#2,%d0
	subq.w	#1,%d1
	movea.l	#Lbb_jtab,%a0
	movea.l	(0,%a0,%d0.w),%a0
	jmp	(%a0)
Lbb_big:
	movem.w	(%a1),%d0-%d1
	cmpiw_ea	0x0018, 0		| cmp.w #0x18,%d0
	beq.s	Lbb_big24
	asr.w	#4,%d0
	subq.w	#1,%d1
Lbb_big_col:
	move.w	%d0,%d2
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	bra.s	Lbb_big_dbf
Lbb_big_loop:
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
Lbb_big_dbf:
	dbf	%d2,Lbb_big_loop
	movep.l	0(%a0),%d2
	movep.l	%d2,0(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_big_col
	bra.s	Lbb_exit
Lbb_big24:
	subq.w	#1,%d1
Lbb_big24_col:
	move.w	%d0,%d2
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	movep.l	0(%a0),%d2
	movep.l	%d2,0(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_big24_col
Lbb_exit:
	movem.l	(%a7)+,%d3-%d7/%a3-%a6
	rts
	| ---- 16 unrolled copy loops (widths 0..15), dispatched via Lbb_jtab ----
Lbb_w0:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	1
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w0
	bra.s	Lbb_exit
Lbb_w1:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	3
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w1
	bra.s	Lbb_exit
Lbb_w2:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	5
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w2
	bra.s	Lbb_exit
Lbb_w3:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	7
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w3
	bra.s	Lbb_exit
Lbb_w4:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	9
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w4
	bra.w	Lbb_exit
Lbb_w5:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	11
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w5
	bra.w	Lbb_exit
Lbb_w6:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	13
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w6
	bra.w	Lbb_exit
Lbb_w7:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	15
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w7
	bra.w	Lbb_exit
Lbb_w8:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	17
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w8
	bra.w	Lbb_exit
Lbb_w9:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	19
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w9
	bra.w	Lbb_exit
Lbb_w10:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	21
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w10
	bra.w	Lbb_exit
Lbb_w11:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	23
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w11
	bra.w	Lbb_exit
Lbb_w12:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	25
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w12
	bra.w	Lbb_exit
Lbb_w13:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	27
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w13
	bra.w	Lbb_exit
Lbb_w14:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	29
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w14
	bra.w	Lbb_exit
Lbb_w15:
	movea.l	%a3,%a0
	movea.l	%a5,%a1
	.rept	31
	move.l	(%a0)+,(%a1)+
	.endr
	move.l	(%a0),(%a1)
	adda.l	%a4,%a3
	adda.l	%a6,%a5
	dbf	%d1,Lbb_w15
	bra.w	Lbb_exit
Lbb_jtab:
	.long	Lbb_w0, Lbb_w0, Lbb_w1, Lbb_w2, Lbb_w3, Lbb_w4, Lbb_w5, Lbb_w6, Lbb_w7, Lbb_w8, Lbb_w9, Lbb_w10, Lbb_w11, Lbb_w12, Lbb_w13, Lbb_w14, Lbb_w15

| ---- set_line_draw_mode @ 0x40390 (70 bytes) ----
| set_line_draw_mode(xor) - rewrite draw_line's two combine sites in place.  The block is 54
| bytes of code followed by the two 8-byte templates it copies from, which is why it measures
| 70 bytes up to draw_line.  It has to live in this file: the destinations are labels INSIDE
| draw_line, reached by absolute address, not through any relocatable symbol.
	.globl	set_line_draw_mode
set_line_draw_mode:
	move.w	0x4(%a7),%d0
	beq.b	Lslm_replace
	movea.l	#Ldl_tmpl_xor,%a0
	bra.b	Lslm_copy
Lslm_replace:
	movea.l	#Ldl_tmpl_rep,%a0
Lslm_copy:
	movea.l	%a0,%a1
	movea.l	#Ldl_patch1,%a2
	moveq	#0x3,%d0
Lslm_c1:
	move.w	(%a1)+,(%a2)+
	dbf	%d0,Lslm_c1
	movea.l	%a0,%a1
	movea.l	#Ldl_patch2,%a2
	moveq	#0x3,%d0
Lslm_c2:
	move.w	(%a1)+,(%a2)+
	dbf	%d0,Lslm_c2
	rts
| The two 8-byte combine templates.  These are DATA, not reachable code - they are only ever
| copied over the patch sites above.
Ldl_tmpl_rep:				| replace: mask off, then set
	and.l	%d5,%d2
	and.l	%d5,%d3
	or.l	%d6,%d2
	or.l	%d7,%d3
Ldl_tmpl_xor:				| xor: leave the destination, flip the colour bits in
	nop
	nop
	eor.l	%d6,%d2
	eor.l	%d7,%d3

| ---- draw_line @ 0x403d6 (316 bytes) ----
	.globl	draw_line
	| draw_line(short x1, y1, x2, y2, color): Bresenham line into the 4-plane bitmap set by
	| set_blit_source (g_draw_dst_base/row_shift/row_bytes).  d6/d7 hold the colour's plane
	| pattern (from line_color_planes[color*8]); d5 is a rotating 1-pixel mask.  Endpoints are
	| swapped so x2>=x1; an x-major and a y-major loop each combine the mask into the destination.
	| The two combine sites (Ldl_patch1/Ldl_patch2) are SELF-MODIFYING: set_line_draw_mode copies
	| an 8-byte template over each - the on-disk bytes below are replace mode (and.l/or.l); xor
	| mode swaps in nop/nop/eor.l/eor.l.
draw_line:
	link.w	%a6,#0
	movem.l	%d3-%d7,-(%a7)
	moveq	#0,%d2
	move.w	8(%a6),%d2		| x1
	moveq	#0,%d3
	move.w	0xa(%a6),%d3		| y1
	moveq	#0,%d0
	move.w	0xc(%a6),%d0		| x2
	moveq	#0,%d1
	move.w	0xe(%a6),%d1		| y2
	cmp.l	%d2,%d0
	bgt.s	Ldl_1
	exg	%d1,%d3			| swap so x2 >= x1
	exg	%d0,%d2
Ldl_1:
	movea.l	g_draw_dst_base,%a0
	move.w	%d3,%d4
	move.w	g_row_shift_draw,%d5
	lsl.w	%d5,%d4			| y << row_shift
	move.w	%d2,%d5
	andib_ea	0x00f0, 5		| and.b #-0x10,%d5   (immediate-EA form)
	asr.w	#1,%d5
	add.w	%d4,%d5
	lea	(0,%a0,%d5.w),%a0	| a0 = start word
	movea.l	g_row_bytes_draw,%a1
	move.w	0x10(%a6),%d4		| color
	asl.w	#3,%d4			| * 8 bytes
	movea.l	#line_color_planes,%a2
	movem.l	(0,%a2,%d4.w),%d6-%d7	| d6/d7 = plane pattern
	move.l	#-0x7fff8000,%d5	| 0x80008000 = 1-pixel mask
	sub.l	%d2,%d0			| dx
	sub.l	%d3,%d1			| dy
	bgt.s	Ldl_2
	neg.l	%d1			| dy<0: negate + flip the row stride
	move.l	%a1,%d4
	neg.l	%d4
	movea.l	%d4,%a1
Ldl_2:
	andib_ea	0x000f, 2		| and.b #0xf,%d2    (x & 15)
	ror.l	%d2,%d5			| align the mask/colour to the pixel column
	and.l	%d5,%d6
	and.l	%d5,%d7
	not.l	%d5
	cmp.l	%d0,%d1
	bgt.s	Ldl_ymaj
	movea.l	%d0,%a2			| ---- x-major ----
	move.l	%d0,%d4
	asr.l	#1,%d4
Ldl_xrow:
	movem.l	(%a0),%d2-%d3
Ldl_patch1:				| <- patched by set_line_draw_mode
	and.l	%d5,%d2
	and.l	%d5,%d3
	or.l	%d6,%d2
	or.l	%d7,%d3
	sub.l	%d1,%d4
	bmi.s	Ldl_x2
	ror.w	#1,%d6
	swap	%d6
	ror.w	#1,%d6
	swap	%d6
	ror.w	#1,%d7
	swap	%d7
	ror.w	#1,%d7
	swap	%d7
	ror.l	#1,%d5
	bcc.s	Ldl_x1
	dbf	%d0,Ldl_patch1
	movem.l	%d2-%d3,(%a0)
	bra.s	Ldl_exit
Ldl_x1:
	movem.l	%d2-%d3,(%a0)
	addq.l	#8,%a0
	dbf	%d0,Ldl_xrow
	bra.s	Ldl_exit
Ldl_x2:
	add.l	%a2,%d4
	movem.l	%d2-%d3,(%a0)
	ror.w	#1,%d6
	swap	%d6
	ror.w	#1,%d6
	swap	%d6
	ror.w	#1,%d7
	swap	%d7
	ror.w	#1,%d7
	swap	%d7
	ror.l	#1,%d5
	bcc.s	Ldl_x3
	adda.l	%a1,%a0
	dbf	%d0,Ldl_xrow
	bra.s	Ldl_exit
Ldl_x3:
	adda.l	%a1,%a0
	addq.l	#8,%a0
	dbf	%d0,Ldl_xrow
	bra.s	Ldl_exit
Ldl_ymaj:
	movea.l	%d1,%a2			| ---- y-major ----
	move.l	%d1,%d4
	asr.l	#1,%d4
Ldl_yrow:
	movem.l	(%a0),%d2-%d3
Ldl_patch2:				| <- patched by set_line_draw_mode
	and.l	%d5,%d2
	and.l	%d5,%d3
	or.l	%d6,%d2
	or.l	%d7,%d3
	movem.l	%d2-%d3,(%a0)
	sub.l	%d0,%d4
	bmi.s	Ldl_y2
	adda.l	%a1,%a0
	dbf	%d1,Ldl_yrow
	bra.s	Ldl_exit
Ldl_y2:
	add.l	%a2,%d4
	adda.l	%a1,%a0
	ror.w	#1,%d6
	swap	%d6
	ror.w	#1,%d6
	swap	%d6
	ror.w	#1,%d7
	swap	%d7
	ror.w	#1,%d7
	swap	%d7
	ror.l	#1,%d5
	bcc.s	Ldl_y3
	dbf	%d1,Ldl_yrow
	bra.s	Ldl_exit
Ldl_y3:
	addq.l	#8,%a0
	dbf	%d1,Ldl_yrow
Ldl_exit:
	movem.l	(%a7)+,%d3-%d7
	unlk	%a6
	rts
