* connect.s - Build / connect subsystem (ConnecTile): dispatcher, bulldoze, auto-bulldoze,
  fix-graphics, and the register-passing funds transaction (D5=funds, D6=cost,
  D4=status, A0=tile).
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
