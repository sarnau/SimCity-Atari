| libgem.s - the GEM bindings that are NOT in any archive in the tree.
|
| The AES/VDI wrappers proper come from tools/sozobon/GEMFST1[23] - 64 of them reproduce the
| shipped bytes exactly, so the link uses the library rather than a hand copy of it.  What is
| left here is what no archive supplies: the shared aes_call / aes_call2 / vdi_ctrl gates and
| their tails, the vdi_Nin marshallers, SimCity's own gem_fsel_dialog, this build's
| fsel_exinput (156 bytes against the archive's 742 - a different version), and the file
| selector's static state.
|
| The tails are named apinit_tail / aptrec_tail / ... rather than appl_init_tail and friends
| because DRI symbols are significant to EIGHT characters INCLUDING the underscore, so
| "appl_init_tail" and "appl_init" are one symbol - which is what LD was reporting as a
| double definition.
|
| (Those 24 wrappers WERE transcribed here for a while.  The comparison that said the archives
| differed was wrong: recon/extract_lib.py cut each member off before its relocation table, so
| every jmp target read as three wrong bytes.  With the table included they match.)
|
| Syntax: GNU as (m68k-elf-as) Motorola mode - line comments use '|'.  Each routine is verified
| byte-exact against the shipped binary by recon/verify_asm.py.

	.text
| ---- fsel_exinput @ 0x4323c (38 bytes) ----
	.globl	fsel_exinput
fsel_exinput:
         link.w	%a6,#-0x4
         move.w	aes_pblock+0x22,%d0	| aes_pblock.global[0] = the AES version
         .word	0xb07c, 0x0104	| cmp.w #0x104,%d0
         beq.b	L43254
         .word	0xb07c, 0x0130	| cmp.w #0x130,%d0
         blt.w	gem_fsel_dialog
L43254:  move.l	0x14(%a6),%d0
         move.l	0x10(%a6),0x14(%a6)
         move.l	%d0,0x10(%a6)

| ---- aes_ctrl @ 0x432d8 (26 bytes) ----
	.globl	aes_ctrl
aes_ctrl:
         movep.l	%d0,(0x19, %a4)
         move.l	%a0,0x10(%a4)
         move.l	%a1,0x8(%a4)
         move.l	%a2,0xc(%a4)
         move.l	%a4,%d1
         move.w	#0xc8,%d0
         trap	#0x2
         rts	

| ---- gem_fsel_dialog @ 0x432f2 (236 bytes) ----
	.globl	gem_fsel_dialog
gem_fsel_dialog:
         movem.l	%a2-%a5,-(%a7)
         lea	-0x6e(%pc),%a5
         lea	aes_pblock,%a4
         tas	0.w(%a5)
         bne.b	L43384
         lea	0x6(%a5),%a1
         lea	-0x68(%pc),%a0
         move.l	%a1,0x4(%a0)
         move.l	%a1,0x8(%a0)
         lea	-0x58(%pc),%a3
         move.l	%a0,0xc(%a3)
         move.l	%a3,0x2(%a5)
         move.w	#0x8,0x10(%a5)
         move.w	#0x3,0x8(%a5)
         subq.l	#0x2,%a7
         movea.l	%a7,%a2
         lea	0x6(%a5),%a1
         lea	0x2(%a5),%a0
         move.l	#0x72010101,%d0
         bsr.b	aes_ctrl
         addq.l	#0x2,%a7
         suba.w	#0xa,%a7
         movea.l	%a7,%a2
         lea	0x2(%a5),%a0
         move.l	#0x36000501,%d0
         bsr.b	aes_ctrl
         addq.l	#0x2,%a7
         move.l	(%a7)+,0x12(%a5)
         move.l	(%a7)+,0x16(%a5)
         suba.w	#0xa,%a7
         movea.l	%a7,%a2
         move.l	#0x4d000500,%d0
         bsr.w	aes_ctrl
         addq.l	#0x4,%a7
         move.w	(%a7)+,%d0
         addq.l	#0x4,%a7
         mulu.w	#0xb,%d0
         subq.w	#0x2,%d0
         sub.w	%d0,0x12(%a3)
         sub.w	%d0,0x14(%a5)
L43384:  lea	-0xe2(%pc),%a0
         move.l	0x14(%a6),(%a0)
         subq.l	#0x2,%a7
         movea.l	%a7,%a2
         lea	0xe(%a5),%a1
         lea	0x2(%a5),%a0
         move.l	#0x2a060101,%d0
         bsr.w	aes_ctrl
         addq.l	#0x2,%a7
         lea	-0x4(%a6),%a2
         lea	0x8(%a6),%a0
         move.l	#0x5a000202,%d0
         bsr.w	aes_ctrl
         subq.l	#0x2,%a7
         movea.l	%a7,%a2
         lea	0x8(%a5),%a1
         move.l	#0x33090100,%d0
         bsr.w	aes_ctrl
         addq.l	#0x2,%a7
         movem.l	(%a7)+,%a2-%a5
         movea.l	0x10(%a6),%a1
         move.w	-0x4(%a6),%d0
         move.w	-0x2(%a6),(%a1)
         unlk	%a6
         rts	

| ---- graf_movebox @ 0x43414 (8 bytes) ----
	.globl	graf_movebox
graf_movebox:
         move.l	#0x48060100,%d0
         bra.b	0x0004342a

| ---- aes_tailA @ 0x434b6 (14 bytes) ----
	.globl	aes_tailA
aes_tailA:
         lea	0x8(%a7),%a1
         lea	0x4(%a7),%a0
         jmp	aes_call.l

| ---- aes_tailB @ 0x435a8 (10 bytes) ----
	.globl	aes_tailB
aes_tailB:
         lea	0x4(%a7),%a1
         jmp	aes_call.l

| NAMING (do not "correct" it): AESFAST.A's aescomn.o holds these same 100 bytes and calls
| them aes_do (0x435ee) and aes_call (0x4362a) - our aes_call and aes_call2 - and VDIFAST.A's
| vdicomn.o is our vdi_ctrl.  The shipped binary links those members; we reconstruct the same
| code here so build_prg can lay the bytes down, and the runnable link used to carry both.
| Renaming ours to match looks like the fix and is NOT: mangle_syms assigns its _Qnnn names by
| walking the collision groups, so changing a colliding symbol reshuffles unrelated ones - the
| whole tree then references the wrong routines (35857 bytes wrong when tried).  Dropping
| libgem.s from the link instead leaves _Q005 undefined; the archives do not supply everything
| in here.
| link.sh's ASM_SKIP drops the duplicated routines at TRANSLATION time instead, which needs no
| renaming and leaves this file alone.  aes_call and aes_call2 are the two it keeps: fselex_tail
| calls aes_call2, and aes_call2 ends with a `lea -0x3a(%pc)` reaching back into aes_call, so
| the pair cannot be split or replaced by aescomn.o's copy.  74 bytes; the other 460 are gone.
| ---- aes_call @ 0x435ee (38 bytes) ----
	.globl	aes_call
aes_call:
         subq.l	#0x2,%a7
         move.l	%a0,%d1
         lea	aes_pblock,%a0
         movep.l	%d0,(0x19, %a0)
         move.l	%a1,0x8(%a0)
         move.l	%d1,0x10(%a0)
         move.l	%a7,0xc(%a0)
         move.l	%a0,%d1
         move.w	#0xc8,%d0
         trap	#0x2
         move.w	(%a7)+,%d0
         rts	

| ---- aes_call2 @ 0x4362a (40 bytes) ----
	.globl	aes_call2
aes_call2:
         move.l	%a0,%d1
         lea	aes_pblock,%a0
         movep.l	%d0,(0x19, %a0)
         move.l	%a1,0x8(%a0)
         move.l	%d1,0x10(%a0)
         add.l	%a6,%d2
         move.l	%d2,0xc(%a0)
         move.l	%a0,%d1
         move.w	#0xc8,%d0
         trap	#0x2
         lea	-0x3a(%pc),%a0
         rts	

| ---- vdi_1in @ 0x43652 (42 bytes) ----
	.globl	vdi_1in
vdi_1in:
         link.w	%a6,#-0x2
         move.w	0x8(%a6),-(%a7)
         clr.l	-(%a7)
         move.w	#0x1,-(%a7)
         subq.w	#0x2,%a7
         clr.w	-(%a7)
         move.w	%d0,-(%a7)
         subq.l	#0x4,%a7
         pea	-0x2(%a6)
         subq.l	#0x4,%a7
         pea	0xa(%a6)
         pea	0x10(%a7)
         jmp	vdi_ctrl.l

| ---- vdi_0in @ 0x436f6 (24 bytes) ----
	.globl	vdi_0in
vdi_0in:
         link.w	%a6,#0x0
         move.w	0x8(%a6),-(%a7)
         clr.l	-(%a7)
         clr.l	-(%a7)
         clr.w	-(%a7)
         move.w	%d0,-(%a7)
         pea	(%a7)
         jmp	vdi_ctrl.l

| ---- vdi_ptsin @ 0x4374a (34 bytes) ----
	.globl	vdi_ptsin
vdi_ptsin:
         link.w	%a6,#0x0
         move.w	0x8(%a6),-(%a7)
         move.w	%d1,-(%a7)
         subq.w	#0x2,%a7
         clr.l	-(%a7)
         move.w	%d2,-(%a7)
         move.w	%d0,-(%a7)
         subq.l	#0x8,%a7
         move.l	%a0,-(%a7)
         subq.l	#0x4,%a7
         pea	0x10(%a7)
         jmp	vdi_ctrl.l

| ---- vdi_ctrl @ 0x437fc (14 bytes) ----
	.globl	vdi_ctrl
vdi_ctrl:
         moveq	#0x73,%d0
         move.l	%a7,%d1
         trap	#0x2
         move.w	-0x2(%a6),%d0
         unlk	%a6
         rts	


| ---- apinit_tail @ 0x43144 (8 bytes) ----
	.globl	apinit_tail
apinit_tail:
         move.l	#0xa000100,%d0
         bra.b	0x00043152

| ---- aptrec_tail @ 0x43192 (14 bytes) ----
	.globl	aptrec_tail
aptrec_tail:
         lea	0x8(%a7),%a1
         lea	0x4(%a7),%a0
         jmp	aes_call.l

| ---- evntmu_tail @ 0x431b2 (44 bytes) ----
	.globl	evntmu_tail
evntmu_tail:
         move.l	#0x19100701,%d0
         moveq	#-0xe,%d2
         lea	0x8(%a6),%a1
         lea	0x28(%a6),%a0
         jsr	aes_call2.l
         move.l	0x28(%a6),%d0
         move.l	0x24(%a6),0x28(%a6)
         move.l	%d0,0x24(%a6)
         moveq	#-0xe,%d1
         lea	0x2c(%a6),%a1
         jmp	(%a0)

| ---- fselex_tail @ 0x43262 (40 bytes) ----
	.globl	fselex_tail
fselex_tail:
         move.l	#0x5b000203,%d0
         moveq	#-0x4,%d2
         lea	0x8(%a6),%a0
         jsr	aes_call2.l
         move.l	0x14(%a6),%d0
         move.l	0x10(%a6),0x14(%a6)
         move.l	%d0,0x10(%a6)
         moveq	#-0x4,%d1
         lea	0x10(%a6),%a1
         jmp	(%a0)

| ---- rsrcga_tail @ 0x43542 (40 bytes) ----
	.globl	rsrcga_tail
rsrcga_tail:
         move.l	#0x70020100,%d0
         moveq	#-0x2,%d2
         lea	0x8(%a6),%a1
         jsr	aes_call2.l
         lea	aes_pblock,%a0
         clr.l	0x14(%a0)
         clr.w	0x20(%a0)
         move.w	-0x2(%a6),%d0
         unlk	%a6
         rts	

| ---- aescall_tail @ 0x43614 (22 bytes) ----
	.globl	aescall_tail
aescall_tail:
         move.w	0x0(%a6,%d1.w),%d0
L43618:  addq.w	#0x2,%d1
         beq.b	L43624
         movea.l	(%a1)+,%a0
         move.w	0x0(%a6,%d1.w),(%a0)
         bra.b	L43618
L43624:  unlk	%a6
         tst.w	%d0
         rts	

| ---- fsel_state @ 0x4328a (78 bytes) ----
| The file selector's static state - 78 bytes of mostly-zero fields between the
| fsel_exinput code and gem_fsel_dialog.  Data, emitted verbatim.
	.globl	fsel_state
fsel_state:
	.byte	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
	.byte	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
	.byte	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x02, 0x11, 0x80, 0x00, 0x00
	.byte	0x00, 0x01, 0x00, 0x1f, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x16, 0x00, 0x20
	.byte	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x28, 0x00, 0x02
