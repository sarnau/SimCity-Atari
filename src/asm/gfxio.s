| gfxio.s - Graph-bitmap primitives, the LZSS codec and the buffered file reader
|           (hand-written 68000 assembly).
|
| 0x40358-0x4086c is one contiguous run in the shipped binary, and draw_line - already proved
| byte-exact in render.s - sits in the middle of it, so the whole run is one hand-written
| module.  (set_line_draw_mode and the two combine-op templates it copies stay in render.s,
| next to the draw_line patch sites they overwrite.)  What puts each routine here:
|
|   clip_draw_line    Cohen-Sutherland, and it keeps the endpoint x1 in d2 right around the
|                     clip loop - top123 allocates D3..D7 only, so d2 can never hold a
|                     variable - and swaps the two endpoints with three exg instructions,
|                     which nothing in the toolchain emits.
|   lzss_decompress   a resumable coroutine: it re-enters through a destructive
|                     "subq #1,state / beq" chain, decrements the caller's own nbytes
|                     argument in place at 8(sp), and tests the flag bits with btst.
|   buffile_*         GEMDOS calls inlined as trap #1 rather than through the gemdos()
|                     dispatcher.
|   clear_graph_bitmap / set_blit_source / set_graph_clip_rect
|                     frameless, and the last two read their arguments straight off sp.
|
| Syntax: GNU as (m68k-elf-as) Motorola mode - line comments use '|'.  Sozobon int = 16-bit.
| The '| ---- name @ addr (N bytes) ----' lines delimit routines for recon/verify_asm.py.

	.text

| <op> with an immediate EA (mode 7 reg 4), which this assembler used where GNU as emits the
| canonical ORI/ANDI forms.  gas has no mnemonic for it, so encode it by hand.
	.macro	orib_ea imm, dn
	.word	0x803c + (\dn * 0x200), \imm
	.endm
	.macro	oriw_ea imm, dn
	.word	0x807c + (\dn * 0x200), \imm
	.endm
	.macro	andiw_ea imm, dn
	.word	0xc07c + (\dn * 0x200), \imm
	.endm

| ---- clear_graph_bitmap @ 0x40358 (30 bytes) ----
| Fill the 5120-byte graph bitmap with ones, eight bytes at a time.
	.globl	clear_graph_bitmap
clear_graph_bitmap:
         move.w	#0x27f,%d0		| 640 iterations x 8 bytes
         moveq	#-0x1,%d1
         move.l	#0xffff,%d2
         movea.l	#g_graph_bitmap,%a0
cgb_loop:
         movem.l	%d1-%d2,(%a0)
         addq.l	#0x8,%a0
         dbf	%d0,cgb_loop
         rts

| ---- set_blit_source @ 0x40376 (26 bytes) ----
| set_blit_source(base, shift, rowbytes) - point the raster primitives at a bitmap.
	.globl	set_blit_source
set_blit_source:
         move.l	0x4(%a7),g_draw_dst_base
         move.w	0x8(%a7),g_row_shift_draw
         move.l	0xa(%a7),g_row_bytes_draw
         rts

| ---- clip_draw_line @ 0x40512 (318 bytes) ----
| clip_draw_line(x1, y1, x2, y2, colour) - Cohen-Sutherland clip against the g_clip_* rect,
| then hand the survivor to draw_line.  d2/d3 = (x1,y1), d4/d5 = (x2,y2), d0/d1 = their
| outcodes.  Each clip case moves one endpoint onto a clip edge and re-enters at cdl_code0,
| which recomputes only that endpoint's outcode.
	.globl	clip_draw_line
clip_draw_line:
         link.w	%a6,#0x0
         movem.l	%d3-%d6,-(%a7)
         move.w	0x8(%a6),%d2
         move.w	0xa(%a6),%d3
         move.w	0xc(%a6),%d4
         move.w	0xe(%a6),%d5
         clr.w	%d1			| outcode of (x2,y2) - computed once
         cmp.w	g_clip_xmin,%d4
         bge.b	cdl_c1y0
         addq.b	#0x1,%d1
cdl_c1y0:
         cmp.w	g_clip_ymin,%d5
         bge.b	cdl_c1x1
         orib_ea 0x2,1
cdl_c1x1:
         cmp.w	g_clip_xmax,%d4
         ble.b	cdl_c1y1
         orib_ea 0x4,1
cdl_c1y1:
         cmp.w	g_clip_ymax,%d5
         ble.b	cdl_code0
         orib_ea 0x8,1
cdl_code0:
         clr.w	%d0			| outcode of (x1,y1) - recomputed each clip step
         cmp.w	g_clip_xmin,%d2
         bge.b	cdl_c0y0
         addq.b	#0x1,%d0
cdl_c0y0:
         cmp.w	g_clip_ymin,%d3
         bge.b	cdl_c0x1
         orib_ea 0x2,0
cdl_c0x1:
         cmp.w	g_clip_xmax,%d2
         ble.b	cdl_c0y1
         orib_ea 0x4,0
cdl_c0y1:
         cmp.w	g_clip_ymax,%d3
         ble.b	cdl_test
         orib_ea 0x8,0
cdl_test:
         move.b	%d0,%d6
         or.b	%d1,%d6
         beq.b	cdl_draw		| both inside: draw it
         move.b	%d0,%d6
         and.b	%d1,%d6
         bne.b	cdl_out			| both outside the same edge: reject
         bra.b	cdl_clip
cdl_draw:
         move.w	0x10(%a6),-(%a7)
         move.w	%d5,-(%a7)
         move.w	%d4,-(%a7)
         move.w	%d3,-(%a7)
         move.w	%d2,-(%a7)
         bsr.w	draw_line
         lea	0xa(%a7),%a7
cdl_out:
         movem.l	(%a7)+,%d3-%d6
         unlk	%a6
         rts
cdl_clip:
         or.b	%d0,%d0
         bne.b	cdl_shift
         exg	%d2,%d4			| (x1,y1) is inside: clip the other end instead
         exg	%d3,%d5
         exg	%d0,%d1
cdl_shift:
         lsr.b	#0x1,%d0
         bcc.b	cdl_top
         move.w	%d5,%d6			| left edge
         sub.w	%d3,%d6
         move.w	g_clip_xmin,%d0
         sub.w	%d2,%d0
         muls.w	%d0,%d6
         sub.w	%d4,%d2
         neg.w	%d2
         divs.w	%d2,%d6
         add.w	%d6,%d3
         move.w	g_clip_xmin,%d2
         bra.w	cdl_code0
cdl_top:
         lsr.w	#0x1,%d0
         bcc.b	cdl_right
         move.w	%d4,%d6			| top edge
         sub.w	%d2,%d6
         move.w	g_clip_ymin,%d0
         sub.w	%d3,%d0
         muls.w	%d0,%d6
         sub.w	%d5,%d3
         neg.w	%d3
         divs.w	%d3,%d6
         add.w	%d6,%d2
         move.w	g_clip_ymin,%d3
         bra.w	cdl_code0
cdl_right:
         lsr.w	#0x1,%d0
         bcc.b	cdl_bottom
         move.w	%d5,%d6			| right edge
         sub.w	%d3,%d6
         move.w	g_clip_xmax,%d0
         sub.w	%d2,%d0
         muls.w	%d0,%d6
         sub.w	%d5,%d2
         neg.w	%d2
         divs.w	%d2,%d6
         add.w	%d6,%d3
         move.w	g_clip_xmax,%d2
         bra.w	cdl_code0
cdl_bottom:
         lsr.w	#0x1,%d0
         bcc.w	cdl_code0
         move.w	%d4,%d6			| bottom edge
         sub.w	%d2,%d6
         move.w	g_clip_ymax,%d0
         sub.w	%d3,%d0
         muls.w	%d0,%d6
         sub.w	%d5,%d3
         neg.w	%d3
         divs.w	%d3,%d6
         add.w	%d6,%d2
         move.w	g_clip_ymax,%d3
         bra.w	cdl_code0

| ---- set_graph_clip_rect @ 0x40650 (18 bytes) ----
| The four clip bounds are adjacent shorts, so two long moves set all of them.
	.globl	set_graph_clip_rect
set_graph_clip_rect:
         move.l	0x4(%a7),g_clip_xmin
         move.l	0x8(%a7),g_clip_xmax
         rts

| ---- lzss_decompress_init @ 0x40662 (64 bytes) ----
| lzss_decompress_init(src, nbytes) - fill the 4 KB ring buffer (the minimap scratch bitmap,
| reused) with spaces and reset the coroutine.  N - F = 4096 - 18 = 4078.
	.globl	lzss_decompress_init
lzss_decompress_init:
         move.w	#0xfee,%d2
         movea.l	#g_minimap_bitmap,%a1
         move.b	#0x20,%d0
         bra.b	lzi_test
lzi_fill:
         move.b	%d0,(%a1)+
lzi_test:
         dbf	%d2,lzi_fill
         move.w	#0xfee,g_lzss_ring_pos
         clr.w	g_lzss_flags
         clr.w	g_lzss_state
         move.l	0x4(%a7),%d0
         move.l	%d0,g_lzss_src
         move.w	0x8(%a7),%d0
         move.w	%d0,g_lzss_avail
         rts

| ---- lzss_decompress @ 0x406a2 (292 bytes) ----
| lzss_decompress(dst, nbytes) - emit up to nbytes bytes and PAUSE, returning the count.
| Every point at which the input can run dry is a resume state 1..5 saved in g_lzss_state;
| re-entry walks the state down with a destructive subq/beq chain.  nbytes is counted down
| in the caller's own stack slot at 8(sp).
|   a0 = input   a1 = output   a2 = ring buffer   d0 = flag bits   d1 = ring write position
|   d2 = match position   d3 = last byte   d5 = match length   d6 = bytes emitted
	.globl	lzss_decompress
lzss_decompress:
         clr.l	%d6
         move.w	g_lzss_ring_pos,%d1
         move.w	g_lzss_match_char,%d3
         move.w	g_lzss_match_len,%d2
         move.w	g_lzss_flags,%d0
         movea.l	0x4(%a7),%a1
         movea.l	g_lzss_src,%a0
         movea.l	#g_minimap_bitmap,%a2
         cmpi.w	#0x0,g_lzss_state
         beq.b	lz_flags
         subq.w	#0x1,g_lzss_state
         beq.b	lz_getflags
         subq.w	#0x1,g_lzss_state
         beq.b	lz_literal
         subq.w	#0x1,g_lzss_state
         beq.b	lz_off_lo
         subq.w	#0x1,g_lzss_state
         beq.b	lz_off_hi
         bra.w	lz_copy_next		| state 5: resume mid-match
lz_pause1:
         moveq	#0x1,%d4
         bra.w	lz_save
lz_pause2:
         moveq	#0x2,%d4
         bra.w	lz_save
lz_flags:
         lsr.w	#0x1,%d0
         btst.l	#0x8,%d0		| eight flag bits used up?
         bne.b	lz_have_flag
lz_getflags:
         subq.w	#0x1,g_lzss_avail
         bmi.b	lz_pause1
         move.b	(%a0)+,%d0
         oriw_ea 0xff00,0		| high byte = the "eight left" counter
lz_have_flag:
         btst.l	#0x0,%d0
         beq.b	lz_off_lo
lz_literal:
         subq.w	#0x1,g_lzss_avail
         bmi.b	lz_pause2
         move.b	(%a0)+,%d3
         move.b	%d3,(%a1)+
         move.b	%d3,0x0(%a2,%d1.w)
         addq.w	#0x1,%d1
         andiw_ea 0xfff,1
         addq.l	#0x1,%d6
         subq.w	#0x1,0x8(%a7)		| one less byte wanted by the caller
         beq.b	lz_pause0
         bra.b	lz_flags
lz_off_lo:
         subq.w	#0x1,g_lzss_avail
         bmi.b	lz_pause3
         clr.w	%d2
         move.b	(%a0)+,%d2
lz_off_hi:
         subq.w	#0x1,g_lzss_avail
         bmi.b	lz_pause4
         move.b	(%a0)+,%d3
         move.b	%d3,%d4
         andiw_ea 0xf0,4
         asl.w	#0x4,%d4
         or.w	%d4,%d2			| 12-bit ring offset
         andiw_ea 0xf,3
         addq.b	#0x2,%d3		| length = (n & 15) + 2
         move.w	%d3,%d5
lz_copy:
         move.b	0x0(%a2,%d2.w),%d3
         addq.w	#0x1,%d2
         andiw_ea 0xfff,2
         move.b	%d3,(%a1)+
         move.b	%d3,0x0(%a2,%d1.w)
         addq.w	#0x1,%d1
         andiw_ea 0xfff,1
         addq.l	#0x1,%d6
         subq.w	#0x1,0x8(%a7)
         beq.b	lz_pause5
lz_copy_next:
         dbf	%d5,lz_copy
         bra.w	lz_flags
lz_pause4:
         moveq	#0x4,%d4
         bra.b	lz_save
lz_pause3:
         moveq	#0x3,%d4
         bra.b	lz_save
lz_pause5:
         moveq	#0x5,%d4
         bra.b	lz_save
lz_pause0:
         moveq	#0x0,%d4
lz_save:
         move.w	%d4,g_lzss_state
         move.w	%d0,g_lzss_flags
         move.w	%d1,g_lzss_ring_pos
         move.l	%a0,g_lzss_src
         move.w	%d3,g_lzss_match_char
         move.w	%d2,g_lzss_match_len
         move.l	%d6,%d0
         rts

| ---- buffile_open @ 0x407c6 (46 bytes) ----
| buffile_open(path) - Fopen the file (GEMDOS 0x3d) and arm the decompressor over a 5000-byte
| staging buffer.  Returns 1 on success, 0 if the open failed.
	.globl	buffile_open
buffile_open:
         move.l	0x4(%a7),%d0
         clr.w	-(%a7)			| mode 0 = read only
         move.l	%d0,-(%a7)
         move.w	#0x3d,-(%a7)		| Fopen
         trap	#0x1
         addq.l	#0x8,%a7
         move.w	%d0,g_buffile_handle
         bgt.b	bfo_ok
         moveq	#0x0,%d0
         rts
bfo_ok:
         clr.w	-(%a7)
         move.l	#g_graph_bitmap,-(%a7)
         bsr.w	lzss_decompress_init
         addq.l	#0x6,%a7
         moveq	#0x1,%d0
         rts

| ---- buffile_read @ 0x407f4 (104 bytes) ----
| buffile_read(dst, nbytes) - decompress nbytes, refilling the input buffer with Fread
| (GEMDOS 0x3f) whenever the decompressor runs dry.  d7 = bytes delivered so far.
	.globl	buffile_read
buffile_read:
         link.w	%a6,#0x0
         movem.l	%d3-%d7/%a3-%a5,-(%a7)
         clr.l	%d0
         move.l	%d0,%d7
         cmp.w	g_lzss_avail,%d0
         blt.b	bfr_more
bfr_fill:
         move.l	#g_graph_bitmap,%d0
         move.l	%d0,g_lzss_src
         move.l	%d0,-(%a7)
         move.l	#0x1388,-(%a7)		| 5000 bytes
         move.w	g_buffile_handle,-(%a7)
         move.w	#0x3f,-(%a7)		| Fread
         trap	#0x1
         lea	0xc(%a7),%a7
         move.w	%d0,g_lzss_avail
         ble.b	bfr_done		| end of file
bfr_more:
         move.l	0xc(%a6),%d0
         sub.l	%d7,%d0
         move.w	%d0,-(%a7)
         movea.l	0x8(%a6),%a0
         pea	0x0(%a0,%d7.l)
         bsr.w	lzss_decompress
         addq.l	#0x6,%a7
         add.l	%d0,%d7
         cmp.l	0xc(%a6),%d7
         bne.b	bfr_fill		| paused short: refill and carry on
bfr_done:
         move.l	%d7,%d0
         movem.l	(%a7)+,%d3-%d7/%a3-%a5
         unlk	%a6
         rts

| ---- buffile_close @ 0x4085c (16 bytes) ----
| Fclose (GEMDOS 0x3e).
	.globl	buffile_close
buffile_close:
         move.w	g_buffile_handle,-(%a7)
         move.w	#0x3e,-(%a7)
         trap	#0x1
         addq.l	#0x4,%a7
         rts

| ==== bss @ ASM10 ====
| 0x72f7c..0x72fa0 - this object's own .bss (see the note in libc.s).  The draw destination and
| row geometry are shared with render.s (a different ASM object), the clip rectangle with
| special_zones.c and the LZSS/buffile state with cityfile.c, so every one of them is .globl:
| a .bss symbol can be global, which is how the AES block reaches us from aescomn.o.
	.globl	g_draw_dst_base
g_draw_dst_base:
	.space	4
	.globl	g_row_shift_draw
g_row_shift_draw:
	.space	2
	.globl	g_row_bytes_draw
g_row_bytes_draw:
	.space	4
	.globl	g_clip_xmin
g_clip_xmin:
	.space	2
	.globl	g_clip_ymin
g_clip_ymin:
	.space	2
	.globl	g_clip_xmax
g_clip_xmax:
	.space	2
	.globl	g_clip_ymax
g_clip_ymax:
	.space	2
	.globl	g_lzss_src
g_lzss_src:
	.space	4
	.globl	g_lzss_avail
g_lzss_avail:
	.space	2
	.globl	g_lzss_state
g_lzss_state:
	.space	2
	.globl	g_lzss_ring_pos
g_lzss_ring_pos:
	.space	2
	.globl	g_lzss_flags
g_lzss_flags:
	.space	2
	.globl	g_lzss_match_char
g_lzss_match_char:
	.space	2
	.globl	g_lzss_match_len
g_lzss_match_len:
	.space	2
	.globl	g_buffile_handle
g_buffile_handle:
	.space	2
