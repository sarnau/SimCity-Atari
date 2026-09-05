| libc.s - the dLibs runtime the original actually linked (hand-written 68000 assembly).
|
| crt0, the four GEMDOS/BIOS/XBIOS/BDOS trap dispatchers, and the string/memory and long-math
| helpers.  All of it is assembly in origin - the trap dispatchers could not be C in any case -
| and it is transcribed here rather than taken from tools/sozobon/LIB/DLIBS.A because the
| copies in the tree are a DIFFERENT BUILD of dLibs: memcpy, memset, strcat, strupr, strncpy
| and DSTART's _start all differ from the shipped bytes, while the rest of that archive matches
| verbatim.  Transcribing them is what makes the image complete; it is not a reconstruction
| claim about SimCity's own source.
|
| Syntax: GNU as (m68k-elf-as) Motorola mode - line comments use '|'.  Each routine is verified
| byte-exact against the shipped binary by recon/verify_asm.py.

	.text
| ---- _start @ 0x30000 (186 bytes) ----
	.globl	_start
_start:
         movea.l	%a7,%a5
         movea.l	0x4(%a7),%a4
| _base, etext, edata and _end_ live in data.c: they are 24 bytes of DATA at 0x43b4c
| (_errno, _argc, _argv, _base, etext, edata, _end_) belonging to this crt0 object, zero
| in the file and set by the stores below.  Nothing defined them until 2026-09-05, and
| Sozobon LD resolves an undefined symbol to 0 SILENTLY - no Undef line - so these four
| stores had been going to address 0 in the runnable build.  They were also exactly the
| 24 bytes `make link` came out under the shipped DATA size.
         move.l	%a4,_base
         move.l	0x8(%a4),%d3
         add.l	0xc(%a4),%d3
         move.l	%d3,etext
         move.l	0x10(%a4),%d3
         add.l	0x14(%a4),%d3
         move.l	%d3,edata
         move.l	0x18(%a4),%d3
         movea.l	%d3,%a0
         move.l	0x1c(%a4),%d0
         add.l	%d0,%d3
         move.l	%d3,_end_
         bra.b	L3003e
L3003c:  clr.b	(%a0)+	| inline BSS clear (clr.b loop) - added vs stock DSTART.S which relies on GEMDOS zeroing
L3003e:  dbf	%d0,L3003c
         move.l	%d3,_break
         movea.l	%d3,%a3
         neg.l	%d3
         add.l	0x4(%a4),%d3
         .word	0x96bc, 0x0000, 0x0200	| sub.l #0x200,%d3
         movea.l	#_stksize,%a2
         move.l	%a2,%d2
         beq.b	L3006e
         move.l	(%a2),%d2
         bpl.b	L30074
         add.l	%d3,%d2
         .word	0xb4bc, 0x0000, 0x0400	| cmp.l #0x400,%d2
         bge.b	L30074
L3006e:  move.l	#0x400,%d2
L30074:  cmp.l	%d3,%d2
         blt.b	L30090
         move.l	#msg_no_memory,-(%a7)
         move.w	#0x9,-(%a7)
         trap	#0x1
         addq.l	#0x6,%a7
         move.w	#-0x27,-(%a7)
         move.w	#0x4c,-(%a7)
         trap	#0x1
L30090:  add.l	%a3,%d2
         movea.l	%d2,%a7
         sub.l	%a4,%d2
         move.l	%d2,-(%a7)
         move.l	%a4,-(%a7)
         clr.w	-(%a7)
         move.w	#0x4a,-(%a7)
         trap	#0x1
         adda.l	#0xc,%a7
         jsr	main.l
         move.w	%d0,0x4(%a7)
         tst.l	(%a7)+	| _exit: dLibs __exit tail - Pterm(main return code) via GEMDOS 0x4c. Inlined, no external callers (nothing calls exit()).
         move.w	#0x4c,-(%a7)
         trap	#0x1

| ---- gemdos @ 0x300ba (10 bytes) ----
	.globl	gemdos
gemdos:
         move.l	(%a7)+,traprtn
         trap	#0x1
         bra.b	chkstk

| ---- bios @ 0x300c4 (10 bytes) ----
	.globl	bios
bios:
         move.l	(%a7)+,traprtn
         trap	#0xd
         bra.b	chkstk

| ---- xbios @ 0x300ce (10 bytes) ----
	.globl	xbios
xbios:
         move.l	(%a7)+,traprtn
         trap	#0xe
         bra.b	chkstk

| ---- bdos @ 0x300d8 (24 bytes) ----
	.globl	bdos
bdos:
         move.l	(%a7),traprtn
         move.l	%a6,(%a7)
         movea.l	%a7,%a6
         tst.l	-(%a6)
         move.w	0x8(%a6),%d0
         move.l	0xa(%a6),%d1
         trap	#0x2
         movea.l	(%a7)+,%a6

| ---- chkstk @ 0x300f0 (40 bytes) ----
	.globl	chkstk
chkstk:
         cmpa.l	_break,%a7
         bgt.b	L30110
         move.l	#msg_stack_overflow,-(%a7)
         move.w	#0x9,-(%a7)
         trap	#0x1
         addq.l	#0x6,%a7
         move.w	#-0x1,-(%a7)
         move.w	#0x4c,-(%a7)
         trap	#0x1
L30110:  move.l	traprtn,-(%a7)
         rts	

| ---- strncpy @ 0x31a8a (26 bytes) ----
	.globl	strncpy
strncpy:
         movea.l	0x4(%a7),%a0
         movea.l	0x8(%a7),%a1
         move.w	0xc(%a7),%d2
         move.l	%a0,%d0
L31a98:  tst.w	%d2
         beq.b	L31aa2
         subq.w	#0x1,%d2
         move.b	(%a1)+,(%a0)+
         bne.b	L31a98
L31aa2:  rts	

| ---- strupr @ 0x31aa4 (34 bytes) ----
	.globl	strupr
strupr:
         movea.l	0x4(%a7),%a0
         moveq	#0x61,%d0
         moveq	#0x7a,%d2
L31aac:  move.b	(%a0),%d1
         beq.b	L31ac0
         cmp.b	%d0,%d1
         bcs.b	L31abc
         cmp.b	%d2,%d1
         bhi.b	L31abc
         subi.b	#0x20,(%a0)
L31abc:  addq.l	#0x1,%a0
         bra.b	L31aac
L31ac0:  move.l	0x4(%a7),%d0
         rts	

| ---- strcat @ 0x31ac6 (22 bytes) ----
	.globl	strcat
strcat:
         movea.l	0x4(%a7),%a0
         movea.l	0x8(%a7),%a1
         move.l	%a0,%d0
L31ad0:  tst.b	(%a0)+
         bne.b	L31ad0
         subq.l	#0x1,%a0
L31ad6:  move.b	(%a1)+,(%a0)+
         bne.b	L31ad6
         rts	

| ---- strlen @ 0x31adc (18 bytes) ----
	.globl	strlen
strlen:
         movea.l	0x4(%a7),%a0
         move.l	%a0,%d1
L31ae2:  tst.b	(%a0)+
         bne.b	L31ae2
         subq.l	#0x1,%a0
         move.l	%a0,%d0
         sub.l	%d1,%d0
         rts	

| ---- strcpy @ 0x31aee (16 bytes) ----
	.globl	strcpy
strcpy:
         movea.l	0x4(%a7),%a1
         move.l	%a1,%d0
         movea.l	0x8(%a7),%a0
L31af8:  move.b	(%a0)+,(%a1)+
         bne.b	L31af8
         rts	

| ---- memset @ 0x31afe (24 bytes) ----
	.globl	memset
memset:
         move.l	0x4(%a7),%d0
         movea.l	%d0,%a0
         move.w	0x8(%a7),%d1
         move.w	0xa(%a7),%d2
         bra.b	L31b10
L31b0e:  move.b	%d1,(%a0)+
L31b10:  dbf	%d2,L31b0e
         rts	

| ---- memcpy @ 0x31b3a (68 bytes) ----
	.globl	memcpy
memcpy:
         move.l	0x4(%a7),%d0
         movea.l	%d0,%a1
         movea.l	0x8(%a7),%a0
         move.w	0xc(%a7),%d2
         move.l	%a0,%d1
         eor.l	%d0,%d1
         btst.l	#0x0,%d1
         bne.b	L31b78
         btst.l	#0x0,%d0
         beq.b	L31b5c
         move.b	(%a0)+,(%a1)+
         subq.w	#0x1,%d2
L31b5c:  move.w	%d2,%d1
         asr.w	#0x2,%d2
         bcc.b	L31b68
         move.w	(%a0)+,(%a1)+
         bra.b	L31b68
L31b66:  move.l	(%a0)+,(%a1)+
L31b68:  dbf	%d2,L31b66
         btst.l	#0x0,%d1
         beq.b	L31b7c
         move.b	(%a0)+,(%a1)+
         rts	
L31b76:  move.b	(%a0)+,(%a1)+
L31b78:  dbf	%d2,L31b76
L31b7c:  rts	

| ---- i_lmul @ 0x31c08 (28 bytes) ----
	.globl	i_lmul
i_lmul:
         movea.l	%d3,%a2
         move.w	%d1,%d2
         mulu.w	%d0,%d2
         move.l	%d1,%d3
         swap	%d3
         mulu.w	%d0,%d3
         swap	%d0
         mulu.w	%d1,%d0
         add.l	%d3,%d0
         swap	%d0
         clr.w	%d0
         add.l	%d2,%d0
         move.l	%a2,%d3
         rts	

| ---- i_ldiv @ 0x31c24 (158 bytes) ----
	.globl	i_ldiv
i_ldiv:
         tst.l	%d1
         bne.b	L31c36
         divu.w	#0x0,%d0
         move.l	#-0x80000000,%d0
         move.l	%d0,%d1
         rts	
L31c36:  movea.l	%d3,%a2
         cmp.l	%d1,%d0
         bhi.b	L31c4e
         beq.b	L31c46
         move.l	%d0,%d1
         clr.l	%d0
         move.l	%a2,%d3
         rts	
L31c46:  moveq	#0x1,%d0
         clr.l	%d1
         move.l	%a2,%d3
         rts	
L31c4e:  .word	0xb2bc, 0x0000, 0x0001	| cmp.l #0x1,%d1
         bne.b	L31c5c
         clr.l	%d1
         move.l	%a2,%d3
         rts	
L31c5c:  .word	0xb0bc, 0x0000, 0xffff	| cmp.l #0xffff,%d0
         bhi.b	L31c74
         divu.w	%d1,%d0
         swap	%d0
         clr.l	%d1
         move.w	%d0,%d1
         clr.w	%d0
         swap	%d0
         move.l	%a2,%d3
         rts	
L31c74:  .word	0xb2bc, 0x0000, 0xffff	| cmp.l #0xffff,%d1
         bhi.b	L31c9e
         move.l	%d0,%d2
         clr.w	%d2
         swap	%d2
         divu.w	%d1,%d2
         clr.l	%d3
         move.w	%d2,%d3
         swap	%d3
         move.w	%d0,%d2
         divu.w	%d1,%d2
         move.l	%d2,%d1
         clr.w	%d1
         swap	%d1
         clr.l	%d0
         move.w	%d2,%d0
         add.l	%d3,%d0
         move.l	%a2,%d3
         rts	
L31c9e:  moveq	#0x1,%d2
         clr.l	%d3
L31ca2:  cmp.l	%d0,%d1
         bcc.b	L31cac
         add.l	%d2,%d2
         add.l	%d1,%d1
         bpl.b	L31ca2
L31cac:  cmp.l	%d0,%d1
         bhi.b	L31cb4
         or.l	%d2,%d3
         sub.l	%d1,%d0
L31cb4:  lsr.l	#0x1,%d1
         lsr.l	#0x1,%d2
         bne.b	L31cac
         move.l	%d0,%d1
         move.l	%d3,%d0
         move.l	%a2,%d3
         rts	


| ---- dlibs_version @ 0x30118 (20 bytes) ----
| The tail of crt0: the call to main, then the library's banner string.  Ghidra ends _start
| before this, so it needs its own block or the twenty bytes are a hole.
	.globl	dlibs_version
dlibs_version:
	jsr	main.l
	| the banner bytes, spelled out rather than written as a string: GNU as treats '|' as a
	| line comment, and the text starts "/|", so any quoted form is cut in half here.
	.byte	0x2f, 0x7c, 0x64, 0x4c, 0x69, 0x62	| "/|dLib"
	.byte	0x73, 0x20, 0x76, 0x31, 0x2e, 0x32	| "s v1.2"
	.byte	0x00, 0x00

| ==== bss @ ASM01 ====
| Sozobon LD lays every object's .bss section down first, in link order, and the commons after.
| _break and traprtn are the FIRST two objects in the shipped binary's BSS - 0x6d926 and
| 0x6d92a, ahead of everything - which is only possible from crt0's OWN .bss section.  Defined
| in data_bss.c instead they were commons, and every common lands behind all 22246 bytes of
| .bss.  _break is the heap break _start computes (scheduler.c carves the task stacks from it);
| traprtn is the trap return vector the dispatchers above save into.
	.globl	_break
_break:
	.space	4
	.globl	traprtn
traprtn:
	.space	4
