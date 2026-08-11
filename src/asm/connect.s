* connect.s - Build / connect subsystem (ConnecTile): dispatcher, bulldoze (lay_doze),
  road/rail/wire laying (do_roads/lay_rail/lay_wire), the road/rail base-tile normalizer
  (neutralize_road), zone-edge + single-tile graphics fix-up (fix_zone/fix_single_tile),
  and the register-passing funds transaction (funds_check_afford/funds_deduct/funds_commit;
  D5=funds, D6=cost, D4=status, A0=tile).
  The whole subsystem is register-passing hand asm - everything reachable from connect_tile
  stays assembly (never reconstructed as C).
*
* Hand-written 68000 assembly (no LINK stack frame) - kept as assembly, NOT
* reconstructed as C (see feedback-asm-no-link). Symbolic listing generated from
* Ghidra by recon/gen_asm.py: absolute addresses resolved to global/function names,
* intra-function branch targets shown as Lxxxxx labels. Motorola 68000, big-endian.

* ---- connect_tile @ 0x3deba ----
connect_tile:
         move.w (0x4,SP),D2w
         move.w (0x6,SP),D1w
         movea.l (0x8,SP),A0
         move.w (0xc,SP),D0w
         movem.l {  D6 D5 D4 D3},-(SP)
         move.w D1w,D3w
         clr.w D4w
         move.l (g_total_funds).l,D5
         cmp.w #0x77,D2w
         bhi.w funds_commit
         cmp.w #0x63,D3w
         bhi.w funds_commit
         tst.w D0w
         bne.b L3def4
         bsr.w fix_zone
         bra.w funds_commit
L3def4:  subq.w #0x1,D0w
         bne.b L3df02
         bsr.b conn_tile
         bsr.w fix_zone
         bra.w funds_commit
L3df02:  swap D0
         bsr.b lay_doze
         tst.w D4w
         bne.w funds_commit
         swap D0
         subq.w #0x1,D0w
         bne.b L3df1e
         bsr.w do_roads
         bsr.w fix_zone
         bra.w funds_commit
L3df1e:  subq.w #0x1,D0w
         bne.b L3df2e
         bsr.w lay_wire
         bsr.w fix_zone
         bra.w funds_commit
L3df2e:  subq.w #0x1,D0w
         bne.w funds_commit
         bsr.w lay_rail
         bsr.w fix_zone
         bra.w funds_commit

* ---- conn_tile @ 0x3df74 ----
conn_tile:
         moveq 0x1,D6
         bsr.w funds_check_afford
         bcs.b L3dfb2
         move.w (A0),D0w
         btst.l #0xc,D0
         beq.b L3dfba
         bsr.w funds_deduct
         bsr.w neutralize_road
         cmp.w #0x40,D0w
         beq.b L3dfb4
         cmp.w #0x41,D0w
         beq.b L3dfb4
         cmp.w #0xd0,D0w
         beq.b L3dfb4
         cmp.w #0xd1,D0w
         beq.b L3dfb4
         cmp.w #0xe0,D0w
         beq.b L3dfb4
         cmp.w #0xe1,D0w
         beq.b L3dfb4
         clr.w (A0)
L3dfb2:  rts
L3dfb4:  move.w #0x2,(A0)
         rts
L3dfba:  moveq 0x2e,D4
         rts

* ---- lay_doze @ 0x3df40 ----
lay_doze:
         tst.w (g_auto_bulldoze).l
         beq.b L3df72
         move.w (A0),D0w
         btst.l #0xc,D0
         beq.b L3df72
         bsr.w neutralize_road
         cmp.w #0x363,D0w
         beq.b L3df64
         cmp.w #0x40,D0w
         bge.b L3df72
         tst.w D0w
         beq.b L3df72
L3df64:  moveq 0x1,D6
         bsr.w funds_check_afford
         bcs.b L3df72
         bsr.w funds_deduct
         clr.w (A0)
L3df72:  rts

* ---- do_roads @ 0x3dfbe ----
do_roads:
         moveq 0x2d,D4
         moveq 0xa,D6
         bsr.w funds_check_afford
         bcs.b 0x0003dfbc
         move.w (A0),D0w
         and.w #0x3ff,D0w
         tst.w D0w
         bne.b L3dfda
         move.w #0x3042,(A0)
         bra.w funds_deduct
L3dfda:  cmp.w #0x2,D0w
         blt.w L3e08c
         cmp.w #0x4,D0w
         bgt.w L3e08c
         move.w (0xc8,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xee,D0w
         beq.b L3e00a
         cmp.w #0x41,D0w
         beq.b L3e012
         cmp.w #0x40,D0w
         blt.b L3e012
         cmp.w #0x4d,D0w
         bgt.b L3e012
L3e00a:  move.w #0x1040,(A0)
         bra.w funds_deduct
L3e012:  move.w (-0xc8,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xee,D0w
         beq.b L3e032
         cmp.w #0x41,D0w
         beq.b L3e03a
         cmp.w #0x40,D0w
         blt.b L3e03a
         cmp.w #0x4d,D0w
         bgt.b L3e03a
L3e032:  move.w #0x1040,(A0)
         bra.w funds_deduct
L3e03a:  move.w (0x2,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xed,D0w
         beq.b L3e05a
         cmp.w #0x41,D0w
         blt.b L3e062
         cmp.w #0x4e,D0w
         bgt.b L3e062
         cmp.w #0x4d,D0w
         beq.b L3e062
L3e05a:  move.w #0x1041,(A0)
         bra.w funds_deduct
L3e062:  move.w (-0x2,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xed,D0w
         beq.b L3e082
         cmp.w #0x41,D0w
         blt.b L3e08a
         cmp.w #0x4e,D0w
         bgt.b L3e08a
         cmp.w #0x4d,D0w
         beq.b L3e08a
L3e082:  move.w #0x1041,(A0)
         bra.w funds_deduct
L3e08a:  bra.b L3e0c4
L3e08c:  cmp.w #0xd2,D0w
         bne.b L3e09a
         move.w #0x704e,(A0)
         bra.w funds_deduct
L3e09a:  cmp.w #0xd3,D0w
         bne.b L3e0a8
         move.w #0x704d,(A0)
         bra.w funds_deduct
L3e0a8:  cmp.w #0xe2,D0w
         bne.b L3e0b6
         move.w #0x30ed,(A0)
         bra.w funds_deduct
L3e0b6:  cmp.w #0xe3,D0w
         bne.b L3e0c4
         move.w #0x30ee,(A0)
         bra.w funds_deduct
L3e0c4:  rts

* ---- lay_rail @ 0x3e0c6 ----
lay_rail:
         moveq 0x2d,D4
         moveq 0x14,D6
         bsr.w funds_check_afford
         bcs.b 0x0003e0c4
         move.w (A0),D0w
         bsr.w neutralize_road
         tst.w D0w
         bne.b L3e0e2
         move.w #0x30e2,(A0)
         bra.w funds_deduct
L3e0e2:  cmp.w #0x2,D0w
         blt.w L3e194
         cmp.w #0x4,D0w
         bgt.w L3e194
         move.w (0xc8,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xdd,D0w
         beq.b L3e112
         cmp.w #0xe1,D0w
         beq.b L3e11a
         cmp.w #0xe0,D0w
         blt.b L3e11a
         cmp.w #0xed,D0w
         bgt.b L3e11a
L3e112:  move.w #0x10e0,(A0)
         bra.w funds_deduct
L3e11a:  move.w (-0xc8,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xdd,D0w
         beq.b L3e13a
         cmp.w #0xe1,D0w
         beq.b L3e142
         cmp.w #0xe0,D0w
         blt.b L3e142
         cmp.w #0xed,D0w
         bgt.b L3e142
L3e13a:  move.w #0x10e0,(A0)
         bra.w funds_deduct
L3e142:  move.w (0x2,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xde,D0w
         beq.b L3e162
         cmp.w #0xe1,D0w
         blt.b L3e16a
         cmp.w #0xee,D0w
         bgt.b L3e16a
         cmp.w #0xed,D0w
         beq.b L3e16a
L3e162:  move.w #0x10e1,(A0)
         bra.w funds_deduct
L3e16a:  move.w (-0x2,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xde,D0w
         beq.b L3e18a
         cmp.w #0xe1,D0w
         blt.b L3e192
         cmp.w #0xee,D0w
         bgt.b L3e192
         cmp.w #0xed,D0w
         beq.b L3e192
L3e18a:  move.w #0x10e1,(A0)
         bra.w funds_deduct
L3e192:  bra.b L3e1cc
L3e194:  cmp.w #0xd2,D0w
         bne.b L3e1a2
         move.w #0x70de,(A0)
         bra.w funds_deduct
L3e1a2:  cmp.w #0xd3,D0w
         bne.b L3e1b0
         move.w #0x70dd,(A0)
         bra.w funds_deduct
L3e1b0:  cmp.w #0x42,D0w
         bne.b L3e1be
         move.w #0x30ee,(A0)
         bra.w funds_deduct
L3e1be:  cmp.w #0x43,D0w
         bne.b L3e1cc
         move.w #0x30ed,(A0)
         bra.w funds_deduct
L3e1cc:  rts

* ---- lay_wire @ 0x3e1ce ----
lay_wire:
         moveq 0x2d,D4
         moveq 0x5,D6
         bsr.w funds_check_afford
         bcs.b 0x0003e1cc
         move.w (A0),D0w
         bsr.w neutralize_road
         tst.w D0w
         bne.b L3e1ea
         move.w #0x70d2,(A0)
         bra.w funds_deduct
L3e1ea:  cmp.w #0x2,D0w
         blt.w L3e29c
         cmp.w #0x4,D0w
         bgt.w L3e29c
         move.w (0xc8,A0),D0w
         btst.l #0xe,D0
         beq.b L3e222
         bsr.w neutralize_road
         cmp.w #0x4d,D0w
         beq.b L3e222
         cmp.w #0xdd,D0w
         beq.b L3e222
         cmp.w #0xd0,D0w
         beq.b L3e222
         move.w #0x50d1,(A0)
         bra.w funds_deduct
L3e222:  move.w (-0xc8,A0),D0w
         btst.l #0xe,D0
         beq.b L3e24a
         bsr.w neutralize_road
         cmp.w #0x4d,D0w
         beq.b L3e24a
         cmp.w #0xdd,D0w
         beq.b L3e24a
         cmp.w #0xd0,D0w
         beq.b L3e24a
         move.w #0x50d1,(A0)
         bra.w funds_deduct
L3e24a:  move.w (-0x2,A0),D0w
         btst.l #0xe,D0
         beq.b L3e272
         bsr.w neutralize_road
         cmp.w #0x4e,D0w
         beq.b L3e272
         cmp.w #0xde,D0w
         beq.b L3e272
         cmp.w #0xd1,D0w
         beq.b L3e272
         move.w #0x50d0,(A0)
         bra.w funds_deduct
L3e272:  move.w (0x2,A0),D0w
         btst.l #0xe,D0
         beq.b L3e29a
         bsr.w neutralize_road
         cmp.w #0x4e,D0w
         beq.b L3e29a
         cmp.w #0xde,D0w
         beq.b L3e29a
         cmp.w #0xd1,D0w
         beq.b L3e29a
         move.w #0x50d0,(A0)
         bra.w funds_deduct
L3e29a:  bra.b L3e2d4
L3e29c:  cmp.w #0x42,D0w
         bne.b L3e2aa
         move.w #0x704d,(A0)
         bra.w funds_deduct
L3e2aa:  cmp.w #0x43,D0w
         bne.b L3e2b8
         move.w #0x704e,(A0)
         bra.w funds_deduct
L3e2b8:  cmp.w #0xe2,D0w
         bne.b L3e2c6
         move.w #0x70dd,(A0)
         bra.w funds_deduct
L3e2c6:  cmp.w #0xe3,D0w
         bne.b L3e2d4
         move.w #0x70de,(A0)
         bra.w funds_deduct
L3e2d4:  rts

* ---- neutralize_road @ 0x3e5ba ----
neutralize_road:
         and.w #0x3ff,D0w
         cmp.w #0x40,D0w
         blt.b L3e5d2
         cmp.w #0xcf,D0w
         bgt.b L3e5d2
         and.w #0xf,D0w
         add.w #0x40,D0w
L3e5d2:  rts

* ---- fix_zone @ 0x3e2d6 ----
fix_zone:
         movea.l A0,A2
         bsr.b fix_single_tile
         subq.w #0x1,D3w
         bmi.b L3e2e4
         lea (-0x2,A2),A0
         bsr.b fix_single_tile
L3e2e4:  addq.w #0x1,D3w
         addq.w #0x1,D2w
         cmp.w #0x78,D2w
         bge.b L3e2f4
         lea (0xc8,A2),A0
         bsr.b fix_single_tile
L3e2f4:  subq.w #0x1,D2w
         addq.w #0x1,D3w
         cmp.w #0x64,D3w
         bge.b L3e304
         lea (0x2,A2),A0
         bsr.b fix_single_tile
L3e304:  subq.w #0x1,D3w
         subq.w #0x1,D2w
         bmi.b L3e310
         lea (-0xc8,A2),A0
         bsr.b fix_single_tile
L3e310:  addq.w #0x1,D2w
         rts

* ---- fix_single_tile @ 0x3e314 ----
fix_single_tile:
         move.w (A0),D0w
         bsr.w neutralize_road
         cmp.w #0x42,D0w
         blt.b L3e328
         cmp.w #0x4c,D0w
         bgt.b L3e328
         bra.b L3e34a
L3e328:  cmp.w #0xe2,D0w
         blt.b L3e338
         cmp.w #0xec,D0w
         bgt.b L3e338
         bra.w L3e434
L3e338:  cmp.w #0xd2,D0w
         blt.b L3e348
         cmp.w #0xdc,D0w
         bgt.b L3e348
         bra.w L3e506
L3e348:  rts
L3e34a:  movea.l #unused_road_conn_table,A1
         clr.w D1w
         move.w (-0x2,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xed,D0w
         beq.b L3e36c
         cmp.w #0x40,D0w
         blt.b L3e386
         cmp.w #0x4e,D0w
         bgt.b L3e386
L3e36c:  cmp.w #0x4d,D0w
         beq.b L3e386
         cmp.w #0xee,D0w
         beq.b L3e386
         cmp.w #0x40,D0w
         beq.b L3e386
         tst.w D3w
         ble.b L3e386
         bset.l #0x0,D1
L3e386:  move.w (0xc8,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xee,D0w
         beq.b L3e3a0
         cmp.w #0x40,D0w
         blt.b L3e3bc
         cmp.w #0x4e,D0w
         bgt.b L3e3bc
L3e3a0:  cmp.w #0x4e,D0w
         beq.b L3e3bc
         cmp.w #0xed,D0w
         beq.b L3e3bc
         cmp.w #0x41,D0w
         beq.b L3e3bc
         cmp.w #0x77,D2w
         bge.b L3e3bc
         bset.l #0x1,D1
L3e3bc:  move.w (0x2,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xed,D0w
         beq.b L3e3d6
         cmp.w #0x40,D0w
         blt.b L3e3f2
         cmp.w #0x4e,D0w
         bgt.b L3e3f2
L3e3d6:  cmp.w #0x4d,D0w
         beq.b L3e3f2
         cmp.w #0xee,D0w
         beq.b L3e3f2
         cmp.w #0x40,D0w
         beq.b L3e3f2
         cmp.w #0x63,D3w
         bge.b L3e3f2
         bset.l #0x2,D1
L3e3f2:  move.w (-0xc8,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xee,D0w
         beq.b L3e40c
         cmp.w #0x40,D0w
         blt.b L3e426
         cmp.w #0x4e,D0w
         bgt.b L3e426
L3e40c:  cmp.w #0x4e,D0w
         beq.b L3e426
         cmp.w #0xed,D0w
         beq.b L3e426
         cmp.w #0x41,D0w
         beq.b L3e426
         tst.w D2w
         ble.b L3e426
         bset.l #0x3,D1
L3e426:  lsl.w #0x1,D1w
         move.w (0x0,A1,D1w*0x1),D0w
         or.w #0x3000,D0w
         move.w D0w,(A0)
         rts
L3e434:  movea.l #unused_rail_conn_table,A1
         clr.w D1w
         move.w (-0x2,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xdd,D0w
         blt.b L3e46a
         cmp.w #0xee,D0w
         bgt.b L3e46a
         cmp.w #0xdd,D0w
         beq.b L3e46a
         cmp.w #0xed,D0w
         beq.b L3e46a
         cmp.w #0xe0,D0w
         beq.b L3e46a
         tst.w D3w
         ble.b L3e46a
         bset.l #0x0,D1
L3e46a:  move.w (0xc8,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xdd,D0w
         blt.b L3e49a
         cmp.w #0xee,D0w
         bgt.b L3e49a
         cmp.w #0xde,D0w
         beq.b L3e49a
         cmp.w #0xee,D0w
         beq.b L3e49a
         cmp.w #0xe1,D0w
         beq.b L3e49a
         cmp.w #0x77,D2w
         bge.b L3e49a
         bset.l #0x1,D1
L3e49a:  move.w (0x2,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xdd,D0w
         blt.b L3e4ca
         cmp.w #0xee,D0w
         bgt.b L3e4ca
         cmp.w #0xdd,D0w
         beq.b L3e4ca
         cmp.w #0xed,D0w
         beq.b L3e4ca
         cmp.w #0xe0,D0w
         beq.b L3e4ca
         cmp.w #0x63,D3w
         bge.b L3e4ca
         bset.l #0x2,D1
L3e4ca:  move.w (-0xc8,A0),D0w
         bsr.w neutralize_road
         cmp.w #0xdd,D0w
         blt.b L3e4f8
         cmp.w #0xee,D0w
         bgt.b L3e4f8
         cmp.w #0xde,D0w
         beq.b L3e4f8
         cmp.w #0xee,D0w
         beq.b L3e4f8
         cmp.w #0xe1,D0w
         beq.b L3e4f8
         tst.w D2w
         ble.b L3e4f8
         bset.l #0x3,D1
L3e4f8:  lsl.w #0x1,D1w
         move.w (0x0,A1,D1w*0x1),D0w
         or.w #0x3000,D0w
         move.w D0w,(A0)
         rts
L3e506:  movea.l #unused_wire_conn_table,A1
         clr.w D1w
         move.w (-0x2,A0),D0w
         btst.l #0xe,D0
         beq.b L3e536
         bsr.w neutralize_road
         cmp.w #0xd1,D0w
         beq.b L3e536
         cmp.w #0x4e,D0w
         beq.b L3e536
         cmp.w #0xde,D0w
         beq.b L3e536
         tst.w D3w
         ble.b L3e536
         bset.l #0x0,D1
L3e536:  move.w (0xc8,A0),D0w
         btst.l #0xe,D0
         beq.b L3e55e
         bsr.b neutralize_road
         cmp.w #0xd0,D0w
         beq.b L3e55e
         cmp.w #0x4d,D0w
         beq.b L3e55e
         cmp.w #0xdd,D0w
         beq.b L3e55e
         cmp.w #0x77,D2w
         bge.b L3e55e
         bset.l #0x1,D1
L3e55e:  move.w (0x2,A0),D0w
         btst.l #0xe,D0
         beq.b L3e586
         bsr.b neutralize_road
         cmp.w #0xd1,D0w
         beq.b L3e586
         cmp.w #0x4e,D0w
         beq.b L3e586
         cmp.w #0xde,D0w
         beq.b L3e586
         cmp.w #0x63,D3w
         bge.b L3e586
         bset.l #0x2,D1
L3e586:  move.w (-0xc8,A0),D0w
         btst.l #0xe,D0
         beq.b L3e5ac
         bsr.b neutralize_road
         cmp.w #0xd0,D0w
         beq.b L3e5ac
         cmp.w #0x4d,D0w
         beq.b L3e5ac
         cmp.w #0xdd,D0w
         beq.b L3e5ac
         tst.w D2w
         ble.b L3e5ac
         bset.l #0x3,D1
L3e5ac:  lsl.w #0x1,D1w
         move.w (0x0,A1,D1w*0x1),D0w
         or.w #0x7000,D0w
         move.w D0w,(A0)
         rts

* ---- funds_check_afford @ 0x3dea8 ----
funds_check_afford:
         cmp.l D6,D5
         bcc.b L3deb2
         moveq 0x21,D4
         ori #0x1,CCR
L3deb2:  rts

* ---- funds_deduct @ 0x3deb4 ----
funds_deduct:
         sub.l D6,D5
         clr.w D4w
         rts

* ---- funds_commit @ 0x3e5d4 ----
funds_commit:
         move.w D4w,D0w
         move.l D5,(g_total_funds).l
         movem.l (SP)+,{  D3 D4 D5 D6}
         rts
