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

| ---- linea_vars @ 0x430b8 (12 bytes) ----
| The module's own storage, sitting in TEXT ahead of the code that uses it: six bytes of
| filler, then the Line-A variable base that linea_init caches and show_mouse/hide_mouse read
| PC-relative.  Emitted verbatim - it is data, but it is inside the module's image.
	.globl	linea_vars
linea_vars:
	.byte	0x21, 0x2f, 0xae, 0x6a, 0x4e, 0x71
g_linea_base:
	.long	0				| filled in by linea_init on first use
	.word	1

| ---- linea_init @ 0x430c4 (10 bytes) ----
| Line-A opcode 0 returns the variable base in d0; cache it in g_linea_base.  The opcode has
| no mnemonic - it is an unimplemented-instruction trap the OS handles - so it is a .word.
	.globl	linea_init
linea_init:
	.word	0xa000				| Line-A init
	lea	(-0xa,%pc),%a0			| -> g_linea_base
	move.l	%d0,(%a0)
	rts

| ---- linea_get_vars @ 0x430fa (40 bytes) ----
| linea_get_vars(short *a, short *b, short *c) - read three Line-A variables (base-602,
| base-600, base-596) into the caller's shorts, initialising the base first if it is still
| zero.  Reached only through the Line-A base, so it cannot be C.
	.globl	linea_get_vars
linea_get_vars:
	move.l	(-0x3e,%pc),%d0			| d0 = g_linea_base
	bne.s	Lgv_have
	move.l	%a2,-(%sp)
	bsr.s	linea_init
	move.l	(%sp)+,%a2
Lgv_have:
	movea.l	%d0,%a0
	movea.l	0x4(%sp),%a1
	move.w	-0x25a(%a0),(%a1)
	movea.l	0x8(%sp),%a1
	move.w	-0x258(%a0),(%a1)
	movea.l	0xc(%sp),%a1
	move.w	-0x254(%a0),(%a1)
	rts
