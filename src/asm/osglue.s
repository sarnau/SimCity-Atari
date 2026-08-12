| osglue.s - Game-side hand-asm wrappers around OS services (hand-written 68000 assembly):
| the LZSS-decompressing buffered file reader's GEMDOS Fopen/Fclose, the AES menu-checkmark
| sync, and the Line-A mouse show/hide.
|
| Reconstructed into GNU-as Motorola syntax and VERIFIED byte-exact by recon/verify_asm.py.
| (buffile_read is a C function - it lives in the .c side, not here.  Rand/mixrand share
| sim_rand's tail, which was reconstructed as C, so they are left in the raw band.)

	.text

| ---- buffile_open @ 0x407c6 (46 bytes) ----
	.globl	buffile_open
buffile_open:
         move.l	0x4(%a7),%d0
         clr.w	-(%a7)
         move.l	%d0,-(%a7)
         move.w	#0x3d,-(%a7)
         trap	#0x1
         addq.l	#0x8,%a7
         move.w	%d0,g_buffile_handle
         bgt.b	L407e2
         moveq	#0x0,%d0
         rts	
L407e2:  clr.w	-(%a7)
         move.l	#0x88c38,-(%a7)
         bsr.w	lzss_decompress_init
         addq.l	#0x6,%a7
         moveq	#0x1,%d0
         rts	

| ---- buffile_close @ 0x4085c (16 bytes) ----
	.globl	buffile_close
buffile_close:
         move.w	g_buffile_handle,-(%a7)
         move.w	#0x3e,-(%a7)
         trap	#0x1
         addq.l	#0x4,%a7
         rts	

| ---- menu_check_item @ 0x3b7d8 (146 bytes) ----
	.globl	menu_check_item
menu_check_item:
         move.w	g_auto_bulldoze,-(%a7)
         move.w	#0x1c,-(%a7)
         move.l	g_menu_tree,-(%a7)
         jsr	0x0004343c.l
         addq.l	#0x8,%a7
         move.w	g_auto_budget,-(%a7)
         move.w	#0x1d,-(%a7)
         move.l	g_menu_tree,-(%a7)
         jsr	0x0004343c.l
         addq.l	#0x8,%a7
         move.w	g_opt_auto_goto,-(%a7)
         move.w	#0x1e,-(%a7)
         move.l	g_menu_tree,-(%a7)
         jsr	0x0004343c.l
         addq.l	#0x8,%a7
         move.w	g_sound_enabled,-(%a7)
         move.w	#0x1f,-(%a7)
         move.l	g_menu_tree,-(%a7)
         jsr	0x0004343c.l
         addq.l	#0x8,%a7
         move.w	g_opt_bg_window_update,-(%a7)
         move.w	#0x21,-(%a7)
         move.l	g_menu_tree,-(%a7)
         jsr	0x0004343c.l
         addq.l	#0x8,%a7
         move.w	g_disasters_disabled,-(%a7)
         move.w	#0x2a,-(%a7)
         move.l	g_menu_tree,-(%a7)
         jsr	0x0004343c.l
         addq.l	#0x8,%a7
         rts	

| ---- show_mouse @ 0x430ce (26 bytes) ----
	.globl	show_mouse
	| show_mouse(): ensure the Line-A base is initialised, point the cursor at mouse_cursor_form,
	| then Line-A opcode 9 (show mouse).  g_linea_base / mouse_cursor_form are reached PC-relative.
show_mouse:
	move.l	%a2,-(%sp)
	move.l	(-0x14,%pc),%d0		| d0 = g_linea_base
	bne.s	Lshow_have
	bsr.s	linea_init
Lshow_have:
	movea.l	%d0,%a0
	lea	(-0x1a,%pc),%a1		| a1 = &mouse_cursor_form
	move.l	%a1,(0x8,%a0)		| linea_base->cursor = form
	.word	0xa009			| Line-A #9 = show mouse
	movea.l	(%sp)+,%a2
	rts

| ---- hide_mouse @ 0x430e8 (18 bytes) ----
	.globl	hide_mouse
	| hide_mouse(): ensure the Line-A base is initialised, then Line-A opcode 10 (hide mouse).
hide_mouse:
	move.l	%a2,-(%sp)
	move.l	(-0x2e,%pc),%d0		| d0 = g_linea_base
	bne.s	Lhide_have
	bsr.s	linea_init
Lhide_have:
	movea.l	%d0,%a0
	.word	0xa00a			| Line-A #10 = hide mouse
	movea.l	(%sp)+,%a2
	rts
