| libgem.s - the GEM Fast AES/VDI bindings the original actually linked (hand-written 68000).
|
| The ~46 AES wrappers and the VDI side, each a few instructions that pack a control longword
| into d0 and jump to the shared aes_call / vdi_ctrl gate.  Assembly in origin (they marshal
| the AES parameter block by hand and tail-jump rather than call), and transcribed here rather
| than taken from tools/sozobon/GEMFST1[23] because the archives in the tree are a different
| build: aes_call and fsel_exinput differ from the shipped bytes, and many of these routines
| have no counterpart in either archive at all.
|
| Syntax: GNU as (m68k-elf-as) Motorola mode - line comments use '|'.  Each routine is verified
| byte-exact against the shipped binary by recon/verify_asm.py.

	.text
| ---- appl_init @ 0x43122 (34 bytes) ----
	.globl	appl_init
appl_init:
         lea	aes_pblock,%a0
         movea.l	%a0,%a1
         moveq	#0x1f,%d0
         moveq	#0x0,%d1
L4312e:  move.w	%d1,(%a1)+
         dbf	%d0,L4312e
         lea	0x18(%a0),%a1
         move.l	%a1,0.w(%a0)
         lea	0x22(%a0),%a1
         move.l	%a1,0x4(%a0)

| ---- appl_exit @ 0x4314c (12 bytes) ----
	.globl	appl_exit
appl_exit:
         move.l	#0x13000100,%d0
         jmp	aes_call.l

| ---- appl_write @ 0x43160 (20 bytes) ----
	.globl	appl_write
appl_write:
         move.l	#0xc020101,%d0
         lea	0x4(%a7),%a1
         lea	0x8(%a7),%a0
         jmp	aes_call.l

| ---- appl_find @ 0x43174 (16 bytes) ----
	.globl	appl_find
appl_find:
         move.l	#0xd000101,%d0
         lea	0x4(%a7),%a0
         jmp	aes_call.l

| ---- appl_trecord @ 0x4318c (6 bytes) ----
	.globl	appl_trecord
appl_trecord:
         move.l	#0xf010101,%d0

| ---- evnt_multi @ 0x431a0 (18 bytes) ----
	.globl	evnt_multi
evnt_multi:
         link.w	%a6,#-0xe
         move.l	0x28(%a6),%d0
         move.l	0x24(%a6),0x28(%a6)
         move.l	%d0,0x24(%a6)

| ---- form_do @ 0x431de (20 bytes) ----
	.globl	form_do
form_do:
         move.l	#0x32010101,%d0
         lea	0x8(%a7),%a1
         lea	0x4(%a7),%a0
         jmp	aes_call.l

| ---- form_dial @ 0x431fa (16 bytes) ----
	.globl	form_dial
form_dial:
         move.l	#0x33090100,%d0
         lea	0x4(%a7),%a1
         jmp	aes_call.l

| ---- form_center @ 0x4320a (30 bytes) ----
	.globl	form_center
form_center:
         link.w	%a6,#-0xa
         move.l	#0x36000501,%d0
         moveq	#-0xa,%d2
         lea	0x8(%a6),%a0
         jsr	aes_call2.l
         moveq	#-0xa,%d1
         lea	0xc(%a6),%a1
         jmp	(%a0)

| ---- form_alert @ 0x43228 (20 bytes) ----
	.globl	form_alert
form_alert:
         move.l	#0x34010101,%d0
         lea	0x4(%a7),%a1
         lea	0x6(%a7),%a0
         jmp	aes_call.l

| ---- fsel_exinput @ 0x4323c (38 bytes) ----
	.globl	fsel_exinput
fsel_exinput:
         link.w	%a6,#-0x4
         move.w	aes_global,%d0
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

| ---- graf_mkstate @ 0x433e6 (26 bytes) ----
	.globl	graf_mkstate
graf_mkstate:
         move.l	#0x4f000500,%d0
         link.w	%a6,#-0xa
         moveq	#-0xa,%d2
         jsr	aes_call2.l
         moveq	#-0xa,%d1
         lea	0x8(%a6),%a1
         jmp	(%a0)

| ---- graf_mouse @ 0x43400 (20 bytes) ----
	.globl	graf_mouse
graf_mouse:
         move.l	#0x4e010101,%d0
         lea	0x4(%a7),%a1
         lea	0x6(%a7),%a0
         jmp	aes_call.l

| ---- graf_movebox @ 0x43414 (8 bytes) ----
	.globl	graf_movebox
graf_movebox:
         move.l	#0x48060100,%d0
         bra.b	0x0004342a

| ---- graf_shrinkbox @ 0x43424 (16 bytes) ----
	.globl	graf_shrinkbox
graf_shrinkbox:
         move.l	#0x4a080100,%d0
         lea	0x4(%a7),%a1
         jmp	aes_call.l

| ---- menu_tnormal @ 0x4344c (20 bytes) ----
	.globl	menu_tnormal
menu_tnormal:
         move.l	#0x21020101,%d0
         lea	0x8(%a7),%a1
         lea	0x4(%a7),%a0
         jmp	aes_call.l

| ---- menu_text @ 0x43460 (40 bytes) ----
	.globl	menu_text
menu_text:
         link.w	%a6,#-0x2
         move.l	#0x22010102,%d0
         move.l	0xe(%a6),-(%a7)
         move.l	0x8(%a6),-(%a7)
         moveq	#-0x2,%d2
         movea.l	%a7,%a0
         lea	0xc(%a6),%a1
         jsr	aes_call2.l
         move.w	-0x2(%a6),%d0
         unlk	%a6
         rts	

| ---- aes_tailA @ 0x434b6 (14 bytes) ----
	.globl	aes_tailA
aes_tailA:
         lea	0x8(%a7),%a1
         lea	0x4(%a7),%a0
         jmp	aes_call.l

| ---- objc_offset @ 0x434c4 (34 bytes) ----
	.globl	objc_offset
objc_offset:
         link.w	%a6,#-0x6
         move.l	#0x2c010301,%d0
         moveq	#-0x6,%d2
         lea	0xc(%a6),%a1
         lea	0x8(%a6),%a0
         jsr	aes_call2.l
         moveq	#-0x6,%d1
         lea	0xe(%a6),%a1
         jmp	(%a0)

| ---- objc_edit @ 0x434e6 (42 bytes) ----
	.globl	objc_edit
objc_edit:
         link.w	%a6,#-0x4
         move.l	#0x2e040201,%d0
         moveq	#-0x4,%d2
         lea	0xc(%a6),%a1
         lea	0x8(%a6),%a0
         jsr	aes_call2.l
         move.w	-0x4(%a6),%d0
         movea.l	0x14(%a6),%a1
         move.w	-0x2(%a6),(%a1)
         unlk	%a6
         rts	

| ---- rsrc_load @ 0x43510 (16 bytes) ----
	.globl	rsrc_load
rsrc_load:
         move.l	#0x6e000101,%d0
         lea	0x4(%a7),%a0
         jmp	aes_call.l

| ---- rsrc_free @ 0x43520 (12 bytes) ----
	.globl	rsrc_free
rsrc_free:
         move.l	#0x6f000100,%d0
         jmp	aes_call.l

| ---- rsrc_gaddr @ 0x4352c (22 bytes) ----
	.globl	rsrc_gaddr
rsrc_gaddr:
         link.w	%a6,#-0x2
         lea	aes_pblock,%a0
         move.l	0xc(%a6),0x14(%a0)
         move.w	#0x1,0x20(%a0)

| ---- aes_tailB @ 0x435a8 (10 bytes) ----
	.globl	aes_tailB
aes_tailB:
         lea	0x4(%a7),%a1
         jmp	aes_call.l

| ---- wind_get @ 0x435b2 (30 bytes) ----
	.globl	wind_get
wind_get:
         link.w	%a6,#-0xa
         move.l	#0x68020500,%d0
         moveq	#-0xa,%d2
         lea	0x8(%a6),%a1
         jsr	aes_call2.l
         moveq	#-0xa,%d1
         lea	0xc(%a6),%a1
         jmp	(%a0)

| ---- wind_calc @ 0x435d0 (30 bytes) ----
	.globl	wind_calc
wind_calc:
         link.w	%a6,#-0xa
         move.l	#0x6c060500,%d0
         moveq	#-0xa,%d2
         lea	0x8(%a6),%a1
         jsr	aes_call2.l
         moveq	#-0xa,%d1
         lea	0x14(%a6),%a1
         jmp	(%a0)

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

| ---- v_opnvwk @ 0x436b4 (66 bytes) ----
	.globl	v_opnvwk
v_opnvwk:
         moveq	#0x64,%d0
         bra.b	L436ba
         moveq	#0x1,%d0
L436ba:  link.w	%a6,#0x0
         movea.l	0xc(%a6),%a0
         move.w	(%a0),-(%a7)
         clr.l	-(%a7)
         move.w	#0xb,-(%a7)
         subq.w	#0x2,%a7
         clr.w	-(%a7)
         move.w	%d0,-(%a7)
         movea.l	0x10(%a6),%a0
         pea	0x5a(%a0)
         move.l	%a0,-(%a7)
         subq.l	#0x4,%a7
         move.l	0x8(%a6),-(%a7)
         pea	0x10(%a7)
         moveq	#0x73,%d0
         move.l	%a7,%d1
         trap	#0x2
         movea.l	0xc(%a6),%a0
         move.w	-0x2(%a6),(%a0)
         unlk	%a6
         rts	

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

| ---- vs_clip @ 0x4371e (44 bytes) ----
	.globl	vs_clip
vs_clip:
         link.w	%a6,#0x0
         move.w	0x8(%a6),-(%a7)
         clr.l	-(%a7)
         move.w	#0x1,-(%a7)
         subq.w	#0x2,%a7
         move.w	#0x2,-(%a7)
         move.w	#0x81,-(%a7)
         subq.l	#0x8,%a7
         move.l	0xc(%a6),-(%a7)
         pea	0xa(%a6)
         pea	0x10(%a7)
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

| ---- v_pline @ 0x4376c (14 bytes) ----
	.globl	v_pline
v_pline:
         moveq	#0x6,%d0	| VDI 6 = v_pline
         moveq	#0x0,%d1
         move.w	0x6(%a7),%d2
         movea.l	0x8(%a7),%a0
         bra.b	vdi_ptsin

| ---- vdi_ctrl @ 0x437fc (14 bytes) ----
	.globl	vdi_ctrl
vdi_ctrl:
         moveq	#0x73,%d0
         move.l	%a7,%d1
         trap	#0x2
         move.w	-0x2(%a6),%d0
         unlk	%a6
         rts	


| ---- appl_init_tail @ 0x43144 (8 bytes) ----
	.globl	appl_init_tail
appl_init_tail:
         move.l	#0xa000100,%d0
         bra.b	0x00043152

| ---- appl_trecord_tail @ 0x43192 (14 bytes) ----
	.globl	appl_trecord_tail
appl_trecord_tail:
         lea	0x8(%a7),%a1
         lea	0x4(%a7),%a0
         jmp	aes_call.l

| ---- evnt_multi_tail @ 0x431b2 (44 bytes) ----
	.globl	evnt_multi_tail
evnt_multi_tail:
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

| ---- fsel_exinput_tail @ 0x43262 (40 bytes) ----
	.globl	fsel_exinput_tail
fsel_exinput_tail:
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

| ---- rsrc_gaddr_tail @ 0x43542 (40 bytes) ----
	.globl	rsrc_gaddr_tail
rsrc_gaddr_tail:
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

| ---- aes_call_tail @ 0x43614 (22 bytes) ----
	.globl	aes_call_tail
aes_call_tail:
         move.w	0x0(%a6,%d1.w),%d0
L43618:  addq.w	#0x2,%d1
         beq.b	L43624
         movea.l	(%a1)+,%a0
         move.w	0x0(%a6,%d1.w),(%a0)
         bra.b	L43618
L43624:  unlk	%a6
         tst.w	%d0
         rts	

| ---- v_pmarker @ 0x4377a (14 bytes) ----
	.globl	v_pmarker
v_pmarker:
         moveq	#0x7,%d0	| VDI 7 = v_pmarker
         moveq	#0x0,%d1
         move.w	0x6(%a7),%d2
         movea.l	0x8(%a7),%a0
         bra.b	vdi_ptsin

| ---- v_fillarea @ 0x43788 (14 bytes) ----
	.globl	v_fillarea
v_fillarea:
         moveq	#0x9,%d0	| VDI 9 = v_fillarea
         moveq	#0x0,%d1
         move.w	0x6(%a7),%d2
         movea.l	0x8(%a7),%a0
         bra.b	vdi_ptsin

| ---- v_bar @ 0x43796 (12 bytes) ----
	.globl	v_bar
v_bar:
         moveq	#0xb,%d0	| VDI 11 = v_gdp
         moveq	#0x1,%d1
         moveq	#0x2,%d2
         movea.l	0x6(%a7),%a0
         bra.b	vdi_ptsin

| ---- v_rbox @ 0x437a2 (12 bytes) ----
	.globl	v_rbox
v_rbox:
         moveq	#0xb,%d0	| VDI 11 = v_gdp
         moveq	#0x8,%d1
         moveq	#0x2,%d2
         movea.l	0x6(%a7),%a0
         bra.b	vdi_ptsin

| ---- v_rfbox @ 0x437ae (12 bytes) ----
	.globl	v_rfbox
v_rfbox:
         moveq	#0xb,%d0	| VDI 11 = v_gdp
         moveq	#0x9,%d1
         moveq	#0x2,%d2
         movea.l	0x6(%a7),%a0
         bra.b	vdi_ptsin

| ---- vdi_op114 @ 0x437ba (12 bytes) ----
	.globl	vdi_op114
vdi_op114:
         moveq	#0x72,%d0	| VDI 114 = vr_recfl
         moveq	#0x0,%d1
         moveq	#0x2,%d2
         movea.l	0x6(%a7),%a0
         bra.b	vdi_ptsin

| ---- vdi_gdp3 @ 0x437c6 (54 bytes) ----
	.globl	vdi_gdp3
vdi_gdp3:
         link.w	%a6,#0x0
         clr.w	-(%a7)
         move.w	0xe(%a6),-(%a7)
         clr.l	-(%a7)
         move.l	0xa(%a6),-(%a7)
         movea.l	%a7,%a0
         move.w	0x8(%a6),-(%a7)
         move.w	#0x4,-(%a7)
         subq.w	#0x2,%a7
         clr.l	-(%a7)
         move.w	#0x3,-(%a7)
         move.w	#0xb,-(%a7)
         subq.l	#0x8,%a7
         move.l	%a0,-(%a7)
         subq.l	#0x4,%a7
         pea	0x10(%a7)
         jmp	vdi_ctrl.l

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
