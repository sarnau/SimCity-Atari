| mouse.s - Line-A mouse show/hide (hand-written 68000 assembly).
|
| The game's own mouse-cursor control, done with the Line-A opcodes (9 = show, 10 = hide)
| that C cannot express.  Ghidra truncates each routine at the unimplemented Line-A opcode, so
| these are transcribed by hand with the opcode as `.word` and g_linea_base / mouse_cursor_form
| reached PC-relative.  VERIFIED byte-exact by recon/verify_asm.py.

	.text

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
