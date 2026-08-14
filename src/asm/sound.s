| sound.s - YM2149 (PSG) sound driver + game SFX triggers (hand-written 68000 assembly).
|
| Reconstructed from the Ghidra disassembly into GNU-as Motorola syntax and VERIFIED
| byte-exact by recon/verify_asm.py.  Line comments use '|'.  Kept as assembly (the original
| was hand-written; not reconstructable as portable C - direct PSG register I/O, LFSR noise).

	.text

| The 68000 encodes op-with-immediate TWO ways: the ORI/SUBI/CMPI/ANDI/ADDI forms, which
| GNU as always emits, and <op> with an immediate-EA (0x*03c/0x*07c), which the original
| uses.  gas has no mnemonic for the latter, so encode it by hand - readable as instructions.
	.macro	cmpib_ea imm, dn
	.word	0xb03c + (\dn * 0x200), \imm
	.endm




| ---- sound_player @ 0x426c0 (434 bytes) ----
	.globl	sound_player
sound_player:
         lea	-0x69c(%pc),%a3
         move.b	#0x0,0x696(%a3)
         btst.b	#0x7,mfp_gpip
         bne.b	L426dc
         move.b	#0x48,0x696(%a3)
         bra.b	L426ec
L426dc:  btst.b	#0x1,vid_sync_mode
         bne.b	L426ec
         move.b	#0x2b,0x696(%a3)
L426ec:  move.b	-0x32(%pc),%d0
         add.b	%d0,0x697(%a3)
         bcs.b	snd_tempo_step+0x2
         bsr.w	sequencer_sound
         tst.b	0x8d0(%a3)
         beq.b	L4272c
         move.b	0x1e7(%pc),0x8b4(%a3)
         move.b	0x1e0(%pc),0x8b5(%a3)
         move.b	0x946(%pc),%d0
         btst.l	#0x3,%d0
         bne.b	L4271c
         move.b	0x1d6(%pc),0x8ba(%a3)
L4271c:  ori.b	#0x9,0x8bb(%a3)
         and.b	%d0,0x8bb(%a3)
         move.b	0x1c8(%pc),0x8bc(%a3)
L4272c:  tst.b	0x8d1(%a3)
         beq.b	L42760
         move.b	0x1b7(%pc),0x8b6(%a3)
         move.b	0x1b0(%pc),0x8b7(%a3)
         move.b	0x92e(%pc),%d0
         btst.l	#0x3,%d0
         bne.b	L4274e
         move.b	0x1a4(%pc),0x8ba(%a3)
L4274e:  ori.b	#0x12,0x8bb(%a3)
         rol.b	#0x1,%d0
         and.b	%d0,0x8bb(%a3)
         move.b	0x195(%pc),0x8bd(%a3)
L42760:  tst.b	0x8d2(%a3)
         beq.b	L42794
         move.b	0x185(%pc),0x8b8(%a3)
         move.b	0x17e(%pc),0x8b9(%a3)
         move.b	0x914(%pc),%d0
         btst.l	#0x3,%d0
         bne.b	L42782
         move.b	0x170(%pc),0x8ba(%a3)
L42782:  ori.b	#0x24,0x8bb(%a3)
         rol.b	#0x2,%d0
         and.b	%d0,0x8bb(%a3)
         move.b	0x162(%pc),0x8be(%a3)
L42794:  andi.b	#0x3f,0x8bb(%a3)
         move	%sr,%d1
         move	#0x2700,%sr
         clr.b	%d2
         move.b	#0x6,psg_select
         move.b	0x134(%pc),psg_write
         move.b	#0x0,psg_select
         move.b	0x11e(%pc),psg_write
         move.b	#0x1,psg_select
         move.b	0x10f(%pc),psg_write
         move.b	#0x8,psg_select
         move.b	0x106(%pc),psg_write
         ori.b	#0x9,%d2
         move.b	#0x2,psg_select
         move.b	0xec(%pc),psg_write
         move.b	#0x3,psg_select
         move.b	0xdd(%pc),psg_write
         move.b	#0x9,psg_select
         move.b	0xd3(%pc),psg_write
         ori.b	#0x12,%d2
         move.b	#0x4,psg_select
         move.b	0xba(%pc),psg_write
         move.b	#0x5,psg_select
         move.b	0xab(%pc),psg_write
         move.b	#0xa,psg_select
         move.b	0xa0(%pc),psg_write
         ori.b	#0x24,%d2
         move.b	#0x7,psg_select
         move.b	psg_select,%d0
         move.b	0x83(%pc),%d3
         eor.b	%d0,%d3
         and.b	%d2,%d3
         eor.b	%d0,%d3
         move.b	%d3,psg_write
         move	%d1,%sr
         bra.w	snd_tempo_step+0x2

| ---- sequencer_sound @ 0x42a4a (40 bytes) ----
	.globl	sequencer_sound
sequencer_sound:
         lea	-0xa26(%pc),%a3
         bsr.w	sound_lfsr
         tst.b	0x8d0(%a3)
         bmi.b	snd_tempo_step+0x38c
         beq.b	L42a5c
         bsr.b	voice1_update_sound
L42a5c:  tst.b	0x8d1(%a3)
         beq.b	L42a66
         bsr.w	voice2_update_sound
L42a66:  tst.b	0x8d2(%a3)
         beq.b	L42a70
         bsr.w	voice3_update_sound
L42a70:  bra.b	snd_tempo_step+0x38c

| ---- load_dispatch_sound @ 0x426ae (14 bytes) ----
	.globl	load_dispatch_sound
load_dispatch_sound:
         movem.l	%d0-%d7/%a0-%a6,-(%a7)
         bsr.w	load_voice_sound
         movem.l	(%a7)+,%d0-%d7/%a0-%a6
         rts	

| ---- load_voice_sound @ 0x428fa (334 bytes) ----
	.globl	load_voice_sound
load_voice_sound:
         lea	-0x8d6(%pc),%a3
         cmpib_ea	0x0000, 1	| cmp.b #0x0,%d1
         bne.b	L4296e
         sf	0x8d0(%a3)
         ext.w	%d0
         add.w	%d0,%d0
         lea	0x392(%pc),%a0
         movea.w	0x0(%a0,%d0.w),%a0
         adda.l	%a3,%a0
         moveq	#0xd,%d0
         lea	0x734(%pc),%a1
L4291c:  move.b	(%a0)+,(%a1)+
         dbf	%d0,L4291c
         move.b	0x72b(%pc),0x1036(%a3)
         move.w	0x726(%pc),0x8c2(%a3)
         btst.b	#0x3,0x102e(%a3)
         bne.b	L4293c
         move.b	0x719(%pc),0x8c8(%a3)
L4293c:  move.b	0x71b(%pc),0x1037(%a3)
         move.b	0x717(%pc),0x1038(%a3)
         move.b	0x70e(%pc),%d0
         ext.w	%d0
         add.w	%d0,%d0
         lea	0x64e(%pc),%a2
         movea.w	0x0(%a2,%d0.w),%a2
         adda.l	%a3,%a2
         move.l	%a2,0x103a(%a3)
         move.l	%a2,0x103e(%a3)
         move.b	(%a2),0x8ca(%a3)
         move.b	#0x1,0x8d0(%a3)
         rts	
L4296e:  .word	0xb23c, 0x0001	| cmp.b #0x1,%d1
         bne.b	L429de
         sf	0x8d1(%a3)
         ext.w	%d0
         add.w	%d0,%d0
         lea	0x322(%pc),%a0
         movea.w	0x0(%a0,%d0.w),%a0
         adda.l	%a3,%a0
         moveq	#0xd,%d0
         lea	0x6de(%pc),%a1
L4298c:  move.b	(%a0)+,(%a1)+
         dbf	%d0,L4298c
         move.b	0x6d5(%pc),0x1050(%a3)
         move.w	0x6d0(%pc),0x8c4(%a3)
         btst.b	#0x3,0x1048(%a3)
         bne.b	L429ac
         move.b	0x6c3(%pc),0x8c8(%a3)
L429ac:  move.b	0x6c5(%pc),0x1051(%a3)
         move.b	0x6c1(%pc),0x1052(%a3)
         move.b	0x6b8(%pc),%d0
         ext.w	%d0
         add.w	%d0,%d0
         lea	0x5de(%pc),%a2
         movea.w	0x0(%a2,%d0.w),%a2
         adda.l	%a3,%a2
         move.l	%a2,0x1054(%a3)
         move.l	%a2,0x1058(%a3)
         move.b	(%a2),0x8cb(%a3)
         move.b	#0x1,0x8d1(%a3)
         rts	
L429de:  sf	0x8d2(%a3)
         ext.w	%d0
         add.w	%d0,%d0
         lea	0x2b8(%pc),%a0
         movea.w	0x0(%a0,%d0.w),%a0
         adda.l	%a3,%a0
         moveq	#0xd,%d0
         lea	0x68e(%pc),%a1
L429f6:  move.b	(%a0)+,(%a1)+
         dbf	%d0,L429f6
         move.b	0x685(%pc),0x106a(%a3)
         move.w	0x680(%pc),0x8c6(%a3)
         btst.b	#0x3,0x1062(%a3)
         bne.b	L42a16
         move.b	0x673(%pc),0x8c8(%a3)
L42a16:  move.b	0x675(%pc),0x106b(%a3)
         move.b	0x671(%pc),0x106c(%a3)
         move.b	0x668(%pc),%d0
         ext.w	%d0
         add.w	%d0,%d0
         lea	0x574(%pc),%a2
         movea.w	0x0(%a2,%d0.w),%a2
         adda.l	%a3,%a2
         move.l	%a2,0x106e(%a3)
         move.l	%a2,0x1072(%a3)
         move.b	(%a2),0x8cc(%a3)
         move.b	#0x1,0x8d2(%a3)
         rts	

| ---- voice1_update_sound @ 0x42a72 (186 bytes) ----
	.globl	voice1_update_sound
voice1_update_sound:
         tst.b	0x1028(%a3)
         bne.b	L42a88
         tst.b	0x1034(%a3)
         bne.b	L42a88
         sf	0x8d0(%a3)
         clr.b	0x8bc(%a3)
         rts	
L42a88:  subq.b	#0x1,0x1028(%a3)
         tst.b	0x1036(%a3)
         bne.b	L42ac6
         tst.b	0x1034(%a3)
         bne.b	L42a9e
         tst.b	0x1031(%a3)
         beq.b	L42b02
L42a9e:  subq.b	#0x1,0x1031(%a3)
         move.b	0x5ab(%pc),0x1036(%a3)
         move.b	0x5ab(%pc),%d0
         beq.b	L42ab2
         move.b	0x608(%pc),%d0
L42ab2:  move.b	0x59d(%pc),%d1
         add.b	%d0,%d1
         move.b	%d1,0x8c3(%a3)
         move.b	0x592(%pc),%d1
         addx.b	%d0,%d1
         move.b	%d1,0x8c2(%a3)
L42ac6:  subq.b	#0x1,0x1036(%a3)
         move.b	0x58f(%pc),%d0
         beq.b	L42ada
         subq.b	#0x1,0x1038(%a3)
         bne.b	L42af4
         move.b	%d0,0x1038(%a3)
L42ada:  tst.b	0x1030(%a3)
         beq.b	L42af4
         bpl.b	L42aec
         move.w	0x56e(%pc),%d0
         add.w	%d0,0x8c2(%a3)
         bra.b	L42af4
L42aec:  move.w	0x564(%pc),%d0
         sub.w	%d0,0x8c2(%a3)
L42af4:  btst.b	#0x3,0x102e(%a3)
         bne.b	L42b02
         move.b	-0x215(%pc),0x8c8(%a3)
L42b02:  subq.b	#0x1,0x1037(%a3)
         bne.b	L42b2a
         move.b	0x54f(%pc),0x1037(%a3)
         movea.l	0x554(%pc),%a2
         move.b	(%a2)+,%d0
         bpl.b	L42b22
         cmpib_ea	0x0080, 0	| cmp.b #-0x80,%d0
         bne.b	L42b2a
         movea.l	0x542(%pc),%a2
         move.b	(%a2)+,%d0
L42b22:  move.l	%a2,0x103e(%a3)
         move.b	%d0,0x8ca(%a3)
L42b2a:  rts	

| ---- voice2_update_sound @ 0x42b2c (186 bytes) ----
	.globl	voice2_update_sound
voice2_update_sound:
         tst.b	0x1042(%a3)
         bne.b	L42b42
         tst.b	0x104e(%a3)
         bne.b	L42b42
         sf	0x8d1(%a3)
         clr.b	0x8bd(%a3)
         rts	
L42b42:  subq.b	#0x1,0x1042(%a3)
         tst.b	0x1050(%a3)
         bne.b	L42b80
         tst.b	0x104e(%a3)
         bne.b	L42b58
         tst.b	0x104b(%a3)
         beq.b	L42bbc
L42b58:  subq.b	#0x1,0x104b(%a3)
         move.b	0x50b(%pc),0x1050(%a3)
         move.b	0x50b(%pc),%d0
         beq.b	L42b6c
         move.b	0x54f(%pc),%d0
L42b6c:  move.b	0x4fd(%pc),%d1
         add.b	%d0,%d1
         move.b	%d1,0x8c5(%a3)
         move.b	0x4f2(%pc),%d1
         addx.b	%d0,%d1
         move.b	%d1,0x8c4(%a3)
L42b80:  subq.b	#0x1,0x1050(%a3)
         move.b	0x4ef(%pc),%d0
         beq.b	L42b94
         subq.b	#0x1,0x1052(%a3)
         bne.b	L42bae
         move.b	%d0,0x1052(%a3)
L42b94:  tst.b	0x104a(%a3)
         beq.b	L42bae
         bpl.b	L42ba6
         move.w	0x4ce(%pc),%d0
         add.w	%d0,0x8c4(%a3)
         bra.b	L42bae
L42ba6:  move.w	0x4c4(%pc),%d0
         sub.w	%d0,0x8c4(%a3)
L42bae:  btst.b	#0x3,0x1048(%a3)
         bne.b	L42bbc
         move.b	-0x2cd(%pc),0x8c8(%a3)
L42bbc:  subq.b	#0x1,0x1051(%a3)
         bne.b	L42be4
         move.b	0x4af(%pc),0x1051(%a3)
         movea.l	0x4b4(%pc),%a2
         move.b	(%a2)+,%d0
         bpl.b	L42bdc
         cmpib_ea	0x0080, 0	| cmp.b #-0x80,%d0
         bne.b	L42be4
         movea.l	0x4a2(%pc),%a2
         move.b	(%a2)+,%d0
L42bdc:  move.l	%a2,0x1058(%a3)
         move.b	%d0,0x8cb(%a3)
L42be4:  rts	

| ---- voice3_update_sound @ 0x42be6 (186 bytes) ----
	.globl	voice3_update_sound
voice3_update_sound:
         tst.b	0x105c(%a3)
         bne.b	L42bfc
         tst.b	0x1068(%a3)
         bne.b	L42bfc
         sf	0x8d2(%a3)
         clr.b	0x8be(%a3)
         rts	
L42bfc:  subq.b	#0x1,0x105c(%a3)
         tst.b	0x106a(%a3)
         bne.b	L42c3a
         tst.b	0x1068(%a3)
         bne.b	L42c12
         tst.b	0x1065(%a3)
         beq.b	L42c76
L42c12:  subq.b	#0x1,0x1065(%a3)
         move.b	0x46b(%pc),0x106a(%a3)
         move.b	0x46b(%pc),%d0
         beq.b	L42c26
         move.b	0x496(%pc),%d0
L42c26:  move.b	0x45d(%pc),%d1
         add.b	%d0,%d1
         move.b	%d1,0x8c7(%a3)
         move.b	0x452(%pc),%d1
         addx.b	%d0,%d1
         move.b	%d1,0x8c6(%a3)
L42c3a:  subq.b	#0x1,0x106a(%a3)
         move.b	0x44f(%pc),%d0
         beq.b	L42c4e
         subq.b	#0x1,0x106c(%a3)
         bne.b	L42c68
         move.b	%d0,0x106c(%a3)
L42c4e:  tst.b	0x1064(%a3)
         beq.b	L42c68
         bpl.b	L42c60
         move.w	0x42e(%pc),%d0
         add.w	%d0,0x8c6(%a3)
         bra.b	L42c68
L42c60:  move.w	0x424(%pc),%d0
         sub.w	%d0,0x8c6(%a3)
L42c68:  btst.b	#0x3,0x1062(%a3)
         bne.b	L42c76
         move.b	-0x385(%pc),0x8c8(%a3)
L42c76:  subq.b	#0x1,0x106b(%a3)
         bne.b	L42c9e
         move.b	0x40f(%pc),0x106b(%a3)
         movea.l	0x414(%pc),%a2
         move.b	(%a2)+,%d0
         bpl.b	L42c96
         cmpib_ea	0x0080, 0	| cmp.b #-0x80,%d0
         bne.b	L42c9e
         movea.l	0x402(%pc),%a2
         move.b	(%a2)+,%d0
L42c96:  move.l	%a2,0x1072(%a3)
         move.b	%d0,0x8cc(%a3)
L42c9e:  rts	

| ---- snd_silence @ 0x42872 (104 bytes) ----
	.globl	snd_silence
snd_silence:
         lea	-0x84e(%pc),%a3
         clr.w	0x8bc(%a3)
         clr.b	0x8be(%a3)
         move.b	#0x3f,0x8bb(%a3)
         clr.l	0x8d0(%a3)
         move	%sr,%d2
         move	#0x2700,%sr
         move.b	#0x7,psg_select
         move.b	psg_select,%d1
         ori.b	#0x3f,%d1
         move.b	%d1,psg_write
         move.b	#0x8,psg_select
         move.b	#0x0,psg_write
         move.b	#0x9,psg_select
         move.b	#0x0,psg_write
         move.b	#0xa,psg_select
         move.b	#0x0,psg_write
         move	%d2,%sr
         rts	

| ---- super_silence_sound @ 0x426a0 (14 bytes) ----
	.globl	super_silence_sound
super_silence_sound:
         movem.l	%d0-%d7/%a0-%a6,-(%a7)
         bsr.w	snd_silence
         movem.l	(%a7)+,%d0-%d7/%a0-%a6
         rts	

| ---- voice_free_sound @ 0x4267a (24 bytes) ----
	.globl	voice_free_sound
voice_free_sound:
         move.w	0x4(%a7),%d0
         movea.l	#0x428f6,%a0
         tst.b	0x0(%a0,%d0.w)
         beq.b	L4268e
         moveq	#0x0,%d0
         rts	
L4268e:  moveq	#0x1,%d0
         rts	

| ---- sound_lfsr @ 0x4309c (28 bytes) ----
	.globl	sound_lfsr
sound_lfsr:
         move.b	0x1a(%pc),%d0
         andi.b	#0x48,%d0
         addi.b	#0x38,%d0
         lsl.b	#0x2,%d0
         roxl	0x1094(%a3)
         roxl	0x1092(%a3)
         move.b	0x4(%pc),%d0
         rts	

| ---- sound_vbl @ 0x42692 (14 bytes) ----
	.globl	sound_vbl
sound_vbl:
         movem.l	%d0-%d7/%a0-%a6,-(%a7)
         bsr.w	sound_player
         movem.l	(%a7)+,%d0-%d7/%a0-%a6
         rts	

| ---- play_bulldoze_sound @ 0x425ac (40 bytes) ----
	.globl	play_bulldoze_sound
play_bulldoze_sound:
         tst.w	g_sound_enabled
         beq.b	L425d2
         move.w	#0x1,-(%a7)
         jsr	0x0004267a.l
         addq.l	#0x2,%a7
         tst.w	%d0
         beq.b	L425d2
         move.w	#0x1,-(%a7)
         clr.w	-(%a7)
         jsr	0x0004264e.l
         addq.l	#0x4,%a7
L425d2:  rts	

| ---- play_drag_tick_sound @ 0x425d4 (24 bytes) ----
	.globl	play_drag_tick_sound
play_drag_tick_sound:
         tst.w	g_sound_enabled
         beq.b	L425ea
         move.l	#0x2f0001,-(%a7)
         jsr	0x0004264e.l
         addq.l	#0x4,%a7
L425ea:  rts	

| ---- play_helicopter_sound @ 0x425ec (40 bytes) ----
	.globl	play_helicopter_sound
play_helicopter_sound:
         tst.w	g_sound_enabled
         beq.b	L42612
         move.w	#0x2,-(%a7)
         jsr	0x0004267a.l
         addq.l	#0x2,%a7
         tst.w	%d0
         beq.b	L42612
         move.l	#0xb0002,-(%a7)
         jsr	0x0004264e.l
         addq.l	#0x4,%a7
L42612:  rts	

| ---- sound2_helicopter_play @ 0x42614 (24 bytes) ----
	.globl	sound2_helicopter_play
sound2_helicopter_play:
         tst.w	g_sound_enabled	| SND_HELICOPTER2 (0x2f) also reused as the tool-drag UI tick via play_ui_sound2
         beq.b	L4262a
         move.l	#0x2f0002,-(%a7)
         jsr	0x0004264e.l
         addq.l	#0x4,%a7
L4262a:  rts	
