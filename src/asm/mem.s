| mem.s - memsetw, the word-wide block fill (hand-written 68000 assembly).
|
| It sits between memset and memcpy at 0x31b16 and has no frame at all while still reading
| its three arguments off sp - a shape our droplink never produces, because it drops the
| frame only when nothing references a6 in the first place.  The fill value is doubled into
| a long and stored 4 bytes at a time, with an odd leading word handled by the carry out of
| the halving shift.
|
| Syntax: GNU as (m68k-elf-as) Motorola mode - line comments use '|'.  Sozobon int = 16-bit.

	.text

| ---- memsetw @ 0x31b16 (36 bytes) ----
| memsetw(dst, value, nwords)
	.globl	memsetw
memsetw:
	move.l	0x4(%a7),%d0
	movea.l	%d0,%a0
	move.w	0x8(%a7),%d2
	move.w	%d2,%d1
	swap	%d1
	move.w	%d2,%d1			| d1 = value:value
	move.w	0xa(%a7),%d2
	asr.w	#0x1,%d2
	bcc.b	Lmsw_test
	move.w	%d1,(%a0)+		| odd count: one word first
	bra.b	Lmsw_test
Lmsw_loop:
	move.l	%d1,(%a0)+
Lmsw_test:
	dbf	%d2,Lmsw_loop
	rts
