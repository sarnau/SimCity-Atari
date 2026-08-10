* overlays.s - Derived overlay maps: the police/terrain box-smoothers and the crime scan.
*
* Hand-written 68000 assembly (no LINK stack frame) - kept as assembly, NOT
* reconstructed as C (see feedback-asm-no-link). Symbolic listing generated from
* Ghidra by recon/gen_asm.py: absolute addresses resolved to global/function names,
* intra-function branch targets shown as Lxxxxx labels. Motorola 68000, big-endian.

* ---- smooth_police_map @ 0x37574 ----
smooth_police_map:
         movem.l {  A4 A3 D5 D4 D3},-(SP)
         movea.l #g_police_map,A3
         movea.l #cityfile_buf,A4
         clr.w D3w
L37586:  cmp.w #0xf,D3w
         bge.w L37640
         move.w D3w,D0w
         and.w #0x7,D0w
         cmp.w #0x7,D0w
         bne.b L375a4
         clr.l -(SP)
         jsr task_yield.l
         addq.l #0x4,SP
L375a4:  clr.w D4w
L375a6:  cmp.w #0xd,D4w
         bge.w L3763a
         clr.w D5w
         tst.w D3w
         beq.b L375ce
         move.w D4w,D0w
         add.w D0w,D0w
         move.w D3w,D1w
         subq.w #0x1,D1w
         muls.w #0x1a,D1
         ext.l D1
         add.l #g_police_map,D1
         movea.l D1,A0
         add.w (0x0,A0,D0w*0x1),D5w
L375ce:  cmp.w #0xe,D3w
         bge.b L375ee
         move.w D4w,D0w
         add.w D0w,D0w
         move.w D3w,D1w
         addq.w #0x1,D1w
         muls.w #0x1a,D1
         ext.l D1
         add.l #g_police_map,D1
         movea.l D1,A0
         add.w (0x0,A0,D0w*0x1),D5w
L375ee:  tst.w D4w
         beq.b L3760a
         move.w D4w,D0w
         subq.w #0x1,D0w
         add.w D0w,D0w
         moveq 0x1a,D1
         muls.w D3w,D1
         ext.l D1
         add.l #g_police_map,D1
         movea.l D1,A0
         add.w (0x0,A0,D0w*0x1),D5w
L3760a:  cmp.w #0xc,D4w
         bge.b L37628
         move.w D4w,D0w
         addq.w #0x1,D0w
         add.w D0w,D0w
         moveq 0x1a,D1
         muls.w D3w,D1
         ext.l D1
         add.l #g_police_map,D1
         movea.l D1,A0
         add.w (0x0,A0,D0w*0x1),D5w
L37628:  move.w D5w,D0w
         asr.w #0x2,D0w
         add.w (A3)+,D0w
         move.w D0w,D5w
         asr.w #0x1,D0w
         move.w D0w,(A4)+
         addq.w #0x1,D4w
         bra.w L375a6
L3763a:  addq.w #0x1,D3w
         bra.w L37586
L37640:  move.w #0x186,-(SP)
         move.l #cityfile_buf,-(SP)
         move.l #g_police_map,-(SP)
         jsr memcpy.l
         lea (0xa,SP),SP
         movem.l (SP)+,{  D3 D4 D5 A3 A4}
         rts

* ---- smooth_pollution_map @ 0x371e4 ----
smooth_pollution_map:
         movem.l {  A4 A3 D5 D4 D3},-(SP)
         movea.l (terrain_mem_ptrs).l,A3
         movea.l (g_terrain_ptrs).l,A4
         clr.w D3w
L371f6:  cmp.w #0x1e,D3w
         bge.w L372c2
         move.w D3w,D0w
         and.w #0xf,D0w
         cmp.w #0xf,D0w
         bne.b L37214
         clr.l -(SP)
         jsr task_yield.l
         addq.l #0x4,SP
L37214:  clr.w D4w
L37216:  cmp.w #0x19,D4w
         bge.w L372bc
         clr.w D5w
         tst.w D3w
         beq.b L37240
         move.w D3w,D0w
         subq.w #0x1,D0w
         asl.w #0x2,D0w
         ext.l D0
         add.l #terrain_mem_ptrs,D0
         movea.l D0,A0
         ext.l D4
         movea.l (A0),A0
         adda.l D4,A0
         clr.w D0w
         move.b (A0),D0b
         add.w D0w,D5w
L37240:  cmp.w #0x1d,D3w
         bge.b L37262
         move.w D3w,D0w
         addq.w #0x1,D0w
         asl.w #0x2,D0w
         ext.l D0
         add.l #terrain_mem_ptrs,D0
         movea.l D0,A0
         ext.l D4
         movea.l (A0),A0
         adda.l D4,A0
         clr.w D0w
         move.b (A0),D0b
         add.w D0w,D5w
L37262:  tst.w D4w
         beq.b L37284
         move.w D3w,D0w
         asl.w #0x2,D0w
         ext.l D0
         add.l #terrain_mem_ptrs,D0
         movea.l D0,A0
         move.w D4w,D0w
         subq.w #0x1,D0w
         ext.l D0
         add.l (A0),D0
         movea.l D0,A0
         clr.w D0w
         move.b (A0),D0b
         add.w D0w,D5w
L37284:  cmp.w #0x18,D4w
         bge.b L372a8
         move.w D3w,D0w
         asl.w #0x2,D0w
         ext.l D0
         add.l #terrain_mem_ptrs,D0
         movea.l D0,A0
         move.w D4w,D0w
         addq.w #0x1,D0w
         ext.l D0
         add.l (A0),D0
         movea.l D0,A0
         clr.w D0w
         move.b (A0),D0b
         add.w D0w,D5w
L372a8:  clr.w D0w
         move.b (A3)+,D0b
         move.w D5w,D1w
         asr.w #0x2,D1w
         add.w D0w,D1w
         asr.w #0x1,D1w
         move.b D1b,(A4)+
         addq.w #0x1,D4w
         bra.w L37216
L372bc:  addq.w #0x1,D3w
         bra.w L371f6
L372c2:  movem.l (SP)+,{  D3 D4 D5 A3 A4}
         rts

* ---- crime_scan @ 0x370dc ----
crime_scan:
         movem.l {  A5 A4 A3 D7 D6 D5 D4 D3},-(SP)
         movea.l (land_value_ptrs).l,A3
         movea.l (pop_density_ptrs).l,A4
         movea.l (crime_ptrs).l,A5
         bsr.w smooth_police_map
         bsr.w smooth_police_map
         bsr.w smooth_police_map
         moveq 0x0,D4
         clr.w D3w
         clr.w D5w
L37104:  cmp.w #0x3c,D5w
         bge.w L3718e
         move.w D5w,D0w
         and.w #0x1f,D0w
         cmp.w #0x1f,D0w
         bne.b L37122
         clr.l -(SP)
         jsr task_yield.l
         addq.l #0x4,SP
L37122:  clr.w D6w
L37124:  cmp.w #0x32,D6w
         bge.b L37188
         clr.w D0w
         move.b (A3)+,D0b
         move.w D0w,D7w
         beq.b L37184
         addq.w #0x1,D3w
         move.w #0x80,D0w
         sub.w D7w,D0w
         move.w D0w,D7w
         clr.w D0w
         move.b (A4),D0b
         add.w D0w,D7w
         cmp.w #0x12c,D7w
         ble.b L3714c
         move.w #0x12c,D7w
L3714c:  move.w D5w,D0w
         asr.w #0x2,D0w
         muls.w #0x1a,D0
         ext.l D0
         add.l #g_police_map,D0
         movea.l D0,A0
         move.w D6w,D0w
         asr.w #0x2,D0w
         add.w D0w,D0w
         sub.w (0x0,A0,D0w*0x1),D7w
         cmp.w #0xfa,D7w
         ble.b L37172
         move.w #0xfa,D7w
L37172:  tst.w D7w
         bge.b L37178
         clr.w D7w
L37178:  move.b D7b,(A5)+
         ext.l D7
         add.l D7,D4
L3717e:  addq.w #0x1,D6w
         addq.l #0x1,A4
         bra.b L37124
L37184:  clr.b (A5)+
         bra.b L3717e
L37188:  addq.w #0x1,D5w
         bra.w L37104
L3718e:  tst.w D3w
         beq.b L371e0
         ext.l D3
         move.l D3,-(SP)
         move.l D4,-(SP)
         jsr ldiv.l
         addq.l #0x8,SP
L371a0:  move.w D0w,(g_crime_average).l
         clr.l -(SP)
         jsr task_yield.l
         addq.l #0x4,SP
         move.w #0x186,-(SP)
         move.l #g_police_map,-(SP)
         move.l #g_police_map_view,-(SP)
         jsr memcpy.l
         lea (0xa,SP),SP
         move.w #0x1,(gl_work_out+0x16a).l
         move.w #0x1,(g_crime_map_ready).l
         movem.l (SP)+,{  D3 D4 D5 D6 D7 A3 A4 A5}
         rts
L371e0:  moveq 0x0,D0
         bra.b L371a0
