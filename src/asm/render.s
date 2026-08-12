; render.s - Bit-level raster primitives (hand-written 68000 assembly).
;
; These are the parts of the draw pipeline the original wrote directly in 68000 assembly:
; 4-plane word-interleaved BitBlt and line/tile/minimap rasterisers.  They are NOT
; reconstructable as clean C (self-modifying combine ops, plane-interleaved movep, computed
; jump tables), so they are kept as assembly - but, unlike the older Ghidra pseudo-listings,
; each routine here is transcribed into real Motorola syntax and VERIFIED byte-exact against
; the original binary by recon/verify_asm.py (assemble with m68k-elf-as, compare the machine
; code to the bytes at the function's address).  Global/label names carry their meaning; the
; verifier .set's each to its address so the absolute-addressing bytes still match exactly.
;
; Syntax: GNU as (m68k-elf-as) Motorola mode - line comments use '|'.  Sozobon int = 16-bit.
; The '; ---- name @ addr (N bytes) ----' lines delimit routines for the verifier.

	.text

; ---- animate_tiles @ 0x3b86a (102 bytes) ----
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

; ---- draw_map_icon8 @ 0x3fd12 (100 bytes) ----
	.globl	draw_map_icon8
	.globl	draw_map_icon8_plot
	| draw_map_icon8(byte *bitmap, short glyph, short x, short y): plot an 8-row 4-plane glyph
	| from map_icon8_bitmaps[glyph] into `bitmap` at (x,y).  The minimap renderers bsr straight
	| to draw_map_icon8_plot with glyph/x/y already in d0/d1/d2 and the bitmap in a1.
draw_map_icon8:
	movea.l	4(%a7),%a1		| a1 = destination bitmap
	move.w	8(%a7),%d0		| d0 = glyph index
	move.w	0xa(%a7),%d1		| d1 = x
	move.w	0xc(%a7),%d2		| d2 = y
draw_map_icon8_plot:
	lsl.w	#5,%d0			| glyph * 32 bytes
	movea.l	#map_icon8_bitmaps,%a0
	lea	(0,%a0,%d0.w),%a0	| a0 = &glyph bitmap
	lsl.w	#6,%d2			| y * 64 (bytes per row)
	move.w	%d1,%d0
	.word	0xc07c, 0x0001		| and.w #1,%d0    (immediate-EA form; gas would emit andi)
	.word	0xc23c, 0x00fe		| and.b #0xfe,%d1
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

; ---- draw_minimap_coverage @ 0x3fca2 (112 bytes) ----
	.globl	draw_minimap_coverage
	| draw_minimap_coverage(short *src, short mode): render the 15x13 coverage overlay into
	| g_minimap_bitmap, one 8x8 glyph per cell.  Each source value is clamped, shifted to a
	| 0..15 index into minimap_coverage_glyphs (mode picks the table half), and plotted via
	| draw_map_icon8_plot at cell (14-col, (12-row)*8).
draw_minimap_coverage:
	movea.l	4(%a7),%a0		| a0 = source overlay map
	move.w	8(%a7),%d0		| d0 = mode
	movem.l	%d3-%d7/%a3-%a4,-(%a7)
	movea.l	%a0,%a3			| a3 walks the source
	move.w	%d0,%d3			| d3 = mode
	move.w	#0xf0,%d6		| value mask
	moveq	#0x10,%d7		| upper-half table offset
	movea.l	#minimap_coverage_glyphs,%a4
	movea.l	#g_minimap_bitmap,%a1
	moveq	#0x0e,%d4		| columns 14..0
Lcov_col:
	moveq	#0x0c,%d5		| rows 12..0
Lcov_row:
	move.w	(%a3)+,%d0		| d0 = coverage value
	beq.s	Lcov_skip		| zero: nothing to draw
	tst.w	%d3
	bne.s	Lcov_signed
	.word	0xb07c, 0x00ff		| cmp.w #0xff,%d0   (immediate-EA form)
	bcs.s	Lcov_plot
	move.w	#0xff,%d0		| clamp to 255
	bra.s	Lcov_plot
Lcov_signed:
	move.w	%d7,%d3
	.word	0xb07c, 0x007f		| cmp.w #0x7f,%d0
	ble.s	Lcov_lo
	moveq	#0x7f,%d0		| clamp high
Lcov_lo:
	.word	0xb07c, 0xff81		| cmp.w #0xff81,%d0
	bge.s	Lcov_plot
	moveq	#-127,%d0		| clamp low
Lcov_plot:
	and.w	%d6,%d0			| value & 0xf0
	lsr.w	#4,%d0			| -> 0..15
	add.w	%d3,%d0			| + table half
	move.b	(0,%a4,%d0.w),%d0	| glyph = minimap_coverage_glyphs[idx]
	moveq	#0x0e,%d1
	sub.w	%d4,%d1			| x = 14 - col
	moveq	#0x0c,%d2
	sub.w	%d5,%d2			| y = 12 - row
	asl.w	#3,%d2			| y * 8
	bsr.s	draw_map_icon8_plot
Lcov_skip:
	dbf	%d5,Lcov_row
	dbf	%d4,Lcov_col
	movem.l	(%a7)+,%d3-%d7/%a3-%a4
	rts
