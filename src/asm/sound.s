* sound.s - David Whittaker YM2149 sound/music driver
*
* Hand-written 68000 assembly (no LINK frame) - kept as assembly, NOT reconstructed as C
* (see feedback-asm-no-link). The 3-voice PSG engine: the VBL-ticked player/sequencer, the
* per-voice frequency/volume/envelope updaters, LFSR noise, voice load/free, and the SFX
* trigger helpers. The C entry wrappers are in ../sound.c. Symbolic listing via recon/gen_asm.py.

* ---- sound_player @ 0x426c0 ----
sound_player:
         lea (-0x69c,PC),A3
         move.b #0x0,(0x696,A3)
         btst.b #0x7,(mfp_gpip).l
         bne.b L426dc
         move.b #0x48,(0x696,A3)
         bra.b L426ec
L426dc:  btst.b #0x1,(vid_sync_mode).l
         bne.b L426ec
         move.b #0x2b,(0x696,A3)
L426ec:  move.b (-0x32,PC),D0b
         add.b D0b,(0x697,A3)
         bcs.b snd_tempo_step+0x2
         bsr.w sound_sequencer
         tst.b (0x8d0,A3)
         beq.b L4272c
         move.b (0x1e7,PC),(0x8b4,A3)
         move.b (0x1e0,PC),(0x8b5,A3)
         move.b (0x946,PC),D0b
         btst.l #0x3,D0
         bne.b L4271c
         move.b (0x1d6,PC),(0x8ba,A3)
L4271c:  ori.b #0x9,(0x8bb,A3)
         and.b D0b,(0x8bb,A3)
         move.b (0x1c8,PC),(0x8bc,A3)
L4272c:  tst.b (0x8d1,A3)
         beq.b L42760
         move.b (0x1b7,PC),(0x8b6,A3)
         move.b (0x1b0,PC),(0x8b7,A3)
         move.b (0x92e,PC),D0b
         btst.l #0x3,D0
         bne.b L4274e
         move.b (0x1a4,PC),(0x8ba,A3)
L4274e:  ori.b #0x12,(0x8bb,A3)
         rol.b #0x1,D0b
         and.b D0b,(0x8bb,A3)
         move.b (0x195,PC),(0x8bd,A3)
L42760:  tst.b (0x8d2,A3)
         beq.b L42794
         move.b (0x185,PC),(0x8b8,A3)
         move.b (0x17e,PC),(0x8b9,A3)
         move.b (0x914,PC),D0b
         btst.l #0x3,D0
         bne.b L42782
         move.b (0x170,PC),(0x8ba,A3)
L42782:  ori.b #0x24,(0x8bb,A3)
         rol.b #0x2,D0b
         and.b D0b,(0x8bb,A3)
         move.b (0x162,PC),(0x8be,A3)
L42794:  andi.b #0x3f,(0x8bb,A3)
         move SR,D1w
         move #0x2700,SR
         clr.b D2b
         move.b #0x6,(psg_select).l
         move.b (0x134,PC),(psg_write).l
         move.b #0x0,(psg_select).l
         move.b (0x11e,PC),(psg_write).l
         move.b #0x1,(psg_select).l
         move.b (0x10f,PC),(psg_write).l
         move.b #0x8,(psg_select).l
         move.b (0x106,PC),(psg_write).l
         ori.b #0x9,D2b
         move.b #0x2,(psg_select).l
         move.b (0xec,PC),(psg_write).l
         move.b #0x3,(psg_select).l
         move.b (0xdd,PC),(psg_write).l
         move.b #0x9,(psg_select).l
         move.b (0xd3,PC),(psg_write).l
         ori.b #0x12,D2b
         move.b #0x4,(psg_select).l
         move.b (0xba,PC),(psg_write).l
         move.b #0x5,(psg_select).l
         move.b (0xab,PC),(psg_write).l
         move.b #0xa,(psg_select).l
         move.b (0xa0,PC),(psg_write).l
         ori.b #0x24,D2b
         move.b #0x7,(psg_select).l
         move.b (psg_select).l,D0b
         move.b (0x83,PC),D3b
         eor.b D0b,D3b
         and.b D2b,D3b
         eor.b D0b,D3b
         move.b D3b,(psg_write).l
         move D1w,SR
         bra.w snd_tempo_step+0x2

* ---- sound_sequencer @ 0x42a4a ----
sound_sequencer:
         lea (-0xa26,PC),A3
         bsr.w sound_lfsr
         tst.b (0x8d0,A3)
         bmi.b snd_tempo_step+0x38c
         beq.b L42a5c
         bsr.b sound_voice1_update
L42a5c:  tst.b (0x8d1,A3)
         beq.b L42a66
         bsr.w sound_voice2_update
L42a66:  tst.b (0x8d2,A3)
         beq.b L42a70
         bsr.w sound_voice3_update
L42a70:  bra.b snd_tempo_step+0x38c

* ---- sound_load_dispatch @ 0x426ae ----
sound_load_dispatch:
         movem.l {  A6 A5 A4 A3 A2 A1 A0 D7 D6 D5 D4 D3 D2 D1 D0},-(SP)
         bsr.w sound_load_voice
         movem.l (SP)+,{ D0 D1 D2 D3 D4 D5 D6 D7 A0 A1 A2 A3 A4 A5 A6}
         rts

* ---- sound_load_voice @ 0x428fa ----
sound_load_voice:
         lea (-0x8d6,PC),A3
         cmp.b #0x0,D1b
         bne.b L4296e
         sf (0x8d0,A3)
         ext.w D0w
         add.w D0w,D0w
         lea (0x392,PC),A0
         movea.w (0x0,A0,D0w*0x1),A0
         adda.l A3,A0
         moveq 0xd,D0
         lea (0x734,PC),A1
L4291c:  move.b (A0)+,(A1)+
         dbf D0w,L4291c
         move.b (0x72b,PC),(0x1036,A3)
         move.w (0x726,PC),(0x8c2,A3)
         btst.b #0x3,(0x102e,A3)
         bne.b L4293c
         move.b (0x719,PC),(0x8c8,A3)
L4293c:  move.b (0x71b,PC),(0x1037,A3)
         move.b (0x717,PC),(0x1038,A3)
         move.b (0x70e,PC),D0b
         ext.w D0w
         add.w D0w,D0w
         lea (0x64e,PC),A2
         movea.w (0x0,A2,D0w*0x1),A2
         adda.l A3,A2
         move.l A2,(0x103a,A3)
         move.l A2,(0x103e,A3)
         move.b (A2),(0x8ca,A3)
         move.b #0x1,(0x8d0,A3)
         rts
L4296e:  cmp.b #0x1,D1b
         bne.b L429de
         sf (0x8d1,A3)
         ext.w D0w
         add.w D0w,D0w
         lea (0x322,PC),A0
         movea.w (0x0,A0,D0w*0x1),A0
         adda.l A3,A0
         moveq 0xd,D0
         lea (0x6de,PC),A1
L4298c:  move.b (A0)+,(A1)+
         dbf D0w,L4298c
         move.b (0x6d5,PC),(0x1050,A3)
         move.w (0x6d0,PC),(0x8c4,A3)
         btst.b #0x3,(0x1048,A3)
         bne.b L429ac
         move.b (0x6c3,PC),(0x8c8,A3)
L429ac:  move.b (0x6c5,PC),(0x1051,A3)
         move.b (0x6c1,PC),(0x1052,A3)
         move.b (0x6b8,PC),D0b
         ext.w D0w
         add.w D0w,D0w
         lea (0x5de,PC),A2
         movea.w (0x0,A2,D0w*0x1),A2
         adda.l A3,A2
         move.l A2,(0x1054,A3)
         move.l A2,(0x1058,A3)
         move.b (A2),(0x8cb,A3)
         move.b #0x1,(0x8d1,A3)
         rts
L429de:  sf (0x8d2,A3)
         ext.w D0w
         add.w D0w,D0w
         lea (0x2b8,PC),A0
         movea.w (0x0,A0,D0w*0x1),A0
         adda.l A3,A0
         moveq 0xd,D0
         lea (0x68e,PC),A1
L429f6:  move.b (A0)+,(A1)+
         dbf D0w,L429f6
         move.b (0x685,PC),(0x106a,A3)
         move.w (0x680,PC),(0x8c6,A3)
         btst.b #0x3,(0x1062,A3)
         bne.b L42a16
         move.b (0x673,PC),(0x8c8,A3)
L42a16:  move.b (0x675,PC),(0x106b,A3)
         move.b (0x671,PC),(0x106c,A3)
         move.b (0x668,PC),D0b
         ext.w D0w
         add.w D0w,D0w
         lea (0x574,PC),A2
         movea.w (0x0,A2,D0w*0x1),A2
         adda.l A3,A2
         move.l A2,(0x106e,A3)
         move.l A2,(0x1072,A3)
         move.b (A2),(0x8cc,A3)
         move.b #0x1,(0x8d2,A3)
         rts

* ---- sound_voice1_update @ 0x42a72 ----
sound_voice1_update:
         tst.b (0x1028,A3)
         bne.b L42a88
         tst.b (0x1034,A3)
         bne.b L42a88
         sf (0x8d0,A3)
         clr.b (0x8bc,A3)
         rts
L42a88:  subq.b #0x1,(0x1028,A3)
         tst.b (0x1036,A3)
         bne.b L42ac6
         tst.b (0x1034,A3)
         bne.b L42a9e
         tst.b (0x1031,A3)
         beq.b L42b02
L42a9e:  subq.b #0x1,(0x1031,A3)
         move.b (0x5ab,PC),(0x1036,A3)
         move.b (0x5ab,PC),D0b
         beq.b L42ab2
         move.b (0x608,PC),D0b
L42ab2:  move.b (0x59d,PC),D1b
         add.b D0b,D1b
         move.b D1b,(0x8c3,A3)
         move.b (0x592,PC),D1b
         addx.b D0b,D1b
         move.b D1b,(0x8c2,A3)
L42ac6:  subq.b #0x1,(0x1036,A3)
         move.b (0x58f,PC),D0b
         beq.b L42ada
         subq.b #0x1,(0x1038,A3)
         bne.b L42af4
         move.b D0b,(0x1038,A3)
L42ada:  tst.b (0x1030,A3)
         beq.b L42af4
         bpl.b L42aec
         move.w (0x56e,PC),D0w
         add.w D0w,(0x8c2,A3)
         bra.b L42af4
L42aec:  move.w (0x564,PC),D0w
         sub.w D0w,(0x8c2,A3)
L42af4:  btst.b #0x3,(0x102e,A3)
         bne.b L42b02
         move.b (-0x215,PC),(0x8c8,A3)
L42b02:  subq.b #0x1,(0x1037,A3)
         bne.b L42b2a
         move.b (0x54f,PC),(0x1037,A3)
         movea.l (0x554,PC),A2
         move.b (A2)+,D0b
         bpl.b L42b22
         cmp.b #-0x80,D0b
         bne.b L42b2a
         movea.l (0x542,PC),A2
         move.b (A2)+,D0b
L42b22:  move.l A2,(0x103e,A3)
         move.b D0b,(0x8ca,A3)
L42b2a:  rts

* ---- sound_voice2_update @ 0x42b2c ----
sound_voice2_update:
         tst.b (0x1042,A3)
         bne.b L42b42
         tst.b (0x104e,A3)
         bne.b L42b42
         sf (0x8d1,A3)
         clr.b (0x8bd,A3)
         rts
L42b42:  subq.b #0x1,(0x1042,A3)
         tst.b (0x1050,A3)
         bne.b L42b80
         tst.b (0x104e,A3)
         bne.b L42b58
         tst.b (0x104b,A3)
         beq.b L42bbc
L42b58:  subq.b #0x1,(0x104b,A3)
         move.b (0x50b,PC),(0x1050,A3)
         move.b (0x50b,PC),D0b
         beq.b L42b6c
         move.b (0x54f,PC),D0b
L42b6c:  move.b (0x4fd,PC),D1b
         add.b D0b,D1b
         move.b D1b,(0x8c5,A3)
         move.b (0x4f2,PC),D1b
         addx.b D0b,D1b
         move.b D1b,(0x8c4,A3)
L42b80:  subq.b #0x1,(0x1050,A3)
         move.b (0x4ef,PC),D0b
         beq.b L42b94
         subq.b #0x1,(0x1052,A3)
         bne.b L42bae
         move.b D0b,(0x1052,A3)
L42b94:  tst.b (0x104a,A3)
         beq.b L42bae
         bpl.b L42ba6
         move.w (0x4ce,PC),D0w
         add.w D0w,(0x8c4,A3)
         bra.b L42bae
L42ba6:  move.w (0x4c4,PC),D0w
         sub.w D0w,(0x8c4,A3)
L42bae:  btst.b #0x3,(0x1048,A3)
         bne.b L42bbc
         move.b (-0x2cd,PC),(0x8c8,A3)
L42bbc:  subq.b #0x1,(0x1051,A3)
         bne.b L42be4
         move.b (0x4af,PC),(0x1051,A3)
         movea.l (0x4b4,PC),A2
         move.b (A2)+,D0b
         bpl.b L42bdc
         cmp.b #-0x80,D0b
         bne.b L42be4
         movea.l (0x4a2,PC),A2
         move.b (A2)+,D0b
L42bdc:  move.l A2,(0x1058,A3)
         move.b D0b,(0x8cb,A3)
L42be4:  rts

* ---- sound_voice3_update @ 0x42be6 ----
sound_voice3_update:
         tst.b (0x105c,A3)
         bne.b L42bfc
         tst.b (0x1068,A3)
         bne.b L42bfc
         sf (0x8d2,A3)
         clr.b (0x8be,A3)
         rts
L42bfc:  subq.b #0x1,(0x105c,A3)
         tst.b (0x106a,A3)
         bne.b L42c3a
         tst.b (0x1068,A3)
         bne.b L42c12
         tst.b (0x1065,A3)
         beq.b L42c76
L42c12:  subq.b #0x1,(0x1065,A3)
         move.b (0x46b,PC),(0x106a,A3)
         move.b (0x46b,PC),D0b
         beq.b L42c26
         move.b (0x496,PC),D0b
L42c26:  move.b (0x45d,PC),D1b
         add.b D0b,D1b
         move.b D1b,(0x8c7,A3)
         move.b (0x452,PC),D1b
         addx.b D0b,D1b
         move.b D1b,(0x8c6,A3)
L42c3a:  subq.b #0x1,(0x106a,A3)
         move.b (0x44f,PC),D0b
         beq.b L42c4e
         subq.b #0x1,(0x106c,A3)
         bne.b L42c68
         move.b D0b,(0x106c,A3)
L42c4e:  tst.b (0x1064,A3)
         beq.b L42c68
         bpl.b L42c60
         move.w (0x42e,PC),D0w
         add.w D0w,(0x8c6,A3)
         bra.b L42c68
L42c60:  move.w (0x424,PC),D0w
         sub.w D0w,(0x8c6,A3)
L42c68:  btst.b #0x3,(0x1062,A3)
         bne.b L42c76
         move.b (-0x385,PC),(0x8c8,A3)
L42c76:  subq.b #0x1,(0x106b,A3)
         bne.b L42c9e
         move.b (0x40f,PC),(0x106b,A3)
         movea.l (0x414,PC),A2
         move.b (A2)+,D0b
         bpl.b L42c96
         cmp.b #-0x80,D0b
         bne.b L42c9e
         movea.l (0x402,PC),A2
         move.b (A2)+,D0b
L42c96:  move.l A2,(0x1072,A3)
         move.b D0b,(0x8cc,A3)
L42c9e:  rts

* ---- sound_silence @ 0x42872 ----
sound_silence:
         lea (-0x84e,PC),A3
         clr.w (0x8bc,A3)
         clr.b (0x8be,A3)
         move.b #0x3f,(0x8bb,A3)
         clr.l (0x8d0,A3)
         move SR,D2w
         move #0x2700,SR
         move.b #0x7,(psg_select).l
         move.b (psg_select).l,D1b
         ori.b #0x3f,D1b
         move.b D1b,(psg_write).l
         move.b #0x8,(psg_select).l
         move.b #0x0,(psg_write).l
         move.b #0x9,(psg_select).l
         move.b #0x0,(psg_write).l
         move.b #0xa,(psg_select).l
         move.b #0x0,(psg_write).l
         move D2w,SR
         rts

* ---- sound_silence_super @ 0x426a0 ----
sound_silence_super:
         movem.l {  A6 A5 A4 A3 A2 A1 A0 D7 D6 D5 D4 D3 D2 D1 D0},-(SP)
         bsr.w sound_silence
         movem.l (SP)+,{ D0 D1 D2 D3 D4 D5 D6 D7 A0 A1 A2 A3 A4 A5 A6}
         rts

* ---- sound_voice_free @ 0x4267a ----
sound_voice_free:
         move.w (0x4,SP),D0w
         movea.l #snd_voice0_active,A0
         tst.b (0x0,A0,D0w*0x1)
         beq.b L4268e
         moveq 0x0,D0
         rts
L4268e:  moveq 0x1,D0
         rts

* ---- sound_lfsr @ 0x4309c ----
sound_lfsr:
         move.b (0x1a,PC),D0b
         andi.b #0x48,D0b
         addi.b #0x38,D0b
         lsl.b #0x2,D0b
         roxl (0x1094,A3)
         roxl (0x1092,A3)
         move.b (0x4,PC),D0b
         rts

* ---- sound_vbl @ 0x42692 ----
sound_vbl:
         movem.l {  A6 A5 A4 A3 A2 A1 A0 D7 D6 D5 D4 D3 D2 D1 D0},-(SP)
         bsr.w sound_player
         movem.l (SP)+,{ D0 D1 D2 D3 D4 D5 D6 D7 A0 A1 A2 A3 A4 A5 A6}
         rts

* ---- play_bulldoze_sound @ 0x425ac ----
play_bulldoze_sound:
         tst.w (g_sound_enabled).l
         beq.b L425d2
         move.w #0x1,-(SP)
         jsr sound_voice_free.l
         addq.l #0x2,SP
         tst.w D0w
         beq.b L425d2
         move.w #0x1,-(SP)
         clr.w -(SP)
         jsr play_sound.l
         addq.l #0x4,SP
L425d2:  rts

* ---- play_drag_tick_sound @ 0x425d4 ----
play_drag_tick_sound:
         tst.w (g_sound_enabled).l
         beq.b L425ea
         move.l #0x2f0001,-(SP)
         jsr play_sound.l
         addq.l #0x4,SP
L425ea:  rts

* ---- play_helicopter_sound @ 0x425ec ----
play_helicopter_sound:
         tst.w (g_sound_enabled).l
         beq.b L42612
         move.w #0x2,-(SP)
         jsr sound_voice_free.l
         addq.l #0x2,SP
         tst.w D0w
         beq.b L42612
         move.l #0xb0002,-(SP)
         jsr play_sound.l
         addq.l #0x4,SP
L42612:  rts

* ---- play_helicopter_sound2 @ 0x42614 ----
play_helicopter_sound2:
         tst.w (g_sound_enabled).l ; SND_HELICOPTER2 (0x2f) also reused as the tool-drag UI tick via play_ui_sound2
         beq.b L4262a
         move.l #0x2f0002,-(SP)
         jsr play_sound.l
         addq.l #0x4,SP
L4262a:  rts
