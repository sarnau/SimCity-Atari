| connect.s - Tile-connection subsystem: road/rail/wire laying, bulldoze, zone fix-ups, and
| the funds guards (hand-written 68000 assembly).
|
| Reconstructed from the Ghidra disassembly into GNU-as Motorola syntax and VERIFIED byte-exact
| by recon/verify_asm.py.  Line comments use '|'.  Kept as assembly (hand-written original).

	.text

| The 68000 encodes op-with-immediate TWO ways: the ORI/SUBI/CMPI/ANDI/ADDI forms, which
| GNU as always emits, and <op> with an immediate-EA (0x*03c/0x*07c), which the original
| uses.  gas has no mnemonic for the latter, so encode it by hand - readable as instructions.
	.macro	addiw_ea imm, dn
	.word	0xd07c + (\dn * 0x200), \imm
	.endm
	.macro	andiw_ea imm, dn
	.word	0xc07c + (\dn * 0x200), \imm
	.endm
	.macro	cmpiw_ea imm, dn
	.word	0xb07c + (\dn * 0x200), \imm
	.endm
	.macro	oriw_ea imm, dn
	.word	0x807c + (\dn * 0x200), \imm
	.endm




| ---- connect_tile @ 0x3deba (134 bytes) ----
	.globl	connect_tile
connect_tile:
         move.w	0x4(%a7),%d2
         move.w	0x6(%a7),%d1
         movea.l	0x8(%a7),%a0
         move.w	0xc(%a7),%d0
         movem.l	%d3-%d6,-(%a7)
         move.w	%d1,%d3
         clr.w	%d4
         move.l	g_total_funds,%d5
         cmpiw_ea	0x0077, 2	| cmp.w #0x77,%d2
         bhi.w	funds_commit
         cmpiw_ea	0x0063, 3	| cmp.w #0x63,%d3
         bhi.w	funds_commit
         tst.w	%d0
         bne.b	L3def4
         bsr.w	fix_zone
         bra.w	funds_commit
L3def4:  subq.w	#0x1,%d0
         bne.b	L3df02
         bsr.b	conn_tile
         bsr.w	fix_zone
         bra.w	funds_commit
L3df02:  swap	%d0
         bsr.b	lay_doze
         tst.w	%d4
         bne.w	funds_commit
         swap	%d0
         subq.w	#0x1,%d0
         bne.b	L3df1e
         bsr.w	do_roads
         bsr.w	fix_zone
         bra.w	funds_commit
L3df1e:  subq.w	#0x1,%d0
         bne.b	L3df2e
         bsr.w	lay_wire
         bsr.w	fix_zone
         bra.w	funds_commit
L3df2e:  subq.w	#0x1,%d0
         bne.w	funds_commit
         bsr.w	lay_rail
         bsr.w	fix_zone
         bra.w	funds_commit

| ---- conn_tile @ 0x3df74 (74 bytes) ----
	.globl	conn_tile
conn_tile:
         moveq	#0x1,%d6
         bsr.w	check_afford_funds
         bcs.b	L3dfb2
         move.w	(%a0),%d0
         btst.l	#0xc,%d0
         beq.b	L3dfba
         bsr.w	funds_deduct
         bsr.w	neutralize_road
         cmpiw_ea	0x0040, 0	| cmp.w #0x40,%d0
         beq.b	L3dfb4
         cmpiw_ea	0x0041, 0	| cmp.w #0x41,%d0
         beq.b	L3dfb4
         cmpiw_ea	0x00d0, 0	| cmp.w #0xd0,%d0
         beq.b	L3dfb4
         cmpiw_ea	0x00d1, 0	| cmp.w #0xd1,%d0
         beq.b	L3dfb4
         cmpiw_ea	0x00e0, 0	| cmp.w #0xe0,%d0
         beq.b	L3dfb4
         cmpiw_ea	0x00e1, 0	| cmp.w #0xe1,%d0
         beq.b	L3dfb4
         clr.w	(%a0)
L3dfb2:  rts	
L3dfb4:  move.w	#0x2,(%a0)
         rts	
L3dfba:  moveq	#0x2e,%d4
         rts	

| ---- lay_doze @ 0x3df40 (52 bytes) ----
	.globl	lay_doze
lay_doze:
         tst.w	g_auto_bulldoze
         beq.b	L3df72
         move.w	(%a0),%d0
         btst.l	#0xc,%d0
         beq.b	L3df72
         bsr.w	neutralize_road
         cmpiw_ea	0x0363, 0	| cmp.w #0x363,%d0
         beq.b	L3df64
         cmpiw_ea	0x0040, 0	| cmp.w #0x40,%d0
         bge.b	L3df72
         tst.w	%d0
         beq.b	L3df72
L3df64:  moveq	#0x1,%d6
         bsr.w	check_afford_funds
         bcs.b	L3df72
         bsr.w	funds_deduct
         clr.w	(%a0)
L3df72:  rts	

| ---- do_roads @ 0x3dfbe (264 bytes) ----
	.globl	do_roads
do_roads:
         moveq	#0x2d,%d4
         moveq	#0xa,%d6
         bsr.w	check_afford_funds
         bcs.b	0x0003dfbc
         move.w	(%a0),%d0
         andiw_ea	0x03ff, 0	| and.w #0x3ff,%d0
         tst.w	%d0
         bne.b	L3dfda
         move.w	#0x3042,(%a0)
         bra.w	funds_deduct
L3dfda:  .word	0xb07c, 0x0002	| cmp.w #0x2,%d0
         blt.w	L3e08c
         cmpiw_ea	0x0004, 0	| cmp.w #0x4,%d0
         bgt.w	L3e08c
         move.w	0xc8(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00ee, 0	| cmp.w #0xee,%d0
         beq.b	L3e00a
         cmpiw_ea	0x0041, 0	| cmp.w #0x41,%d0
         beq.b	L3e012
         cmpiw_ea	0x0040, 0	| cmp.w #0x40,%d0
         blt.b	L3e012
         cmpiw_ea	0x004d, 0	| cmp.w #0x4d,%d0
         bgt.b	L3e012
L3e00a:  move.w	#0x1040,(%a0)
         bra.w	funds_deduct
L3e012:  move.w	-0xc8(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00ee, 0	| cmp.w #0xee,%d0
         beq.b	L3e032
         cmpiw_ea	0x0041, 0	| cmp.w #0x41,%d0
         beq.b	L3e03a
         cmpiw_ea	0x0040, 0	| cmp.w #0x40,%d0
         blt.b	L3e03a
         cmpiw_ea	0x004d, 0	| cmp.w #0x4d,%d0
         bgt.b	L3e03a
L3e032:  move.w	#0x1040,(%a0)
         bra.w	funds_deduct
L3e03a:  move.w	0x2(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00ed, 0	| cmp.w #0xed,%d0
         beq.b	L3e05a
         cmpiw_ea	0x0041, 0	| cmp.w #0x41,%d0
         blt.b	L3e062
         cmpiw_ea	0x004e, 0	| cmp.w #0x4e,%d0
         bgt.b	L3e062
         cmpiw_ea	0x004d, 0	| cmp.w #0x4d,%d0
         beq.b	L3e062
L3e05a:  move.w	#0x1041,(%a0)
         bra.w	funds_deduct
L3e062:  move.w	-0x2(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00ed, 0	| cmp.w #0xed,%d0
         beq.b	L3e082
         cmpiw_ea	0x0041, 0	| cmp.w #0x41,%d0
         blt.b	L3e08a
         cmpiw_ea	0x004e, 0	| cmp.w #0x4e,%d0
         bgt.b	L3e08a
         cmpiw_ea	0x004d, 0	| cmp.w #0x4d,%d0
         beq.b	L3e08a
L3e082:  move.w	#0x1041,(%a0)
         bra.w	funds_deduct
L3e08a:  bra.b	L3e0c4
L3e08c:  .word	0xb07c, 0x00d2	| cmp.w #0xd2,%d0
         bne.b	L3e09a
         move.w	#0x704e,(%a0)
         bra.w	funds_deduct
L3e09a:  .word	0xb07c, 0x00d3	| cmp.w #0xd3,%d0
         bne.b	L3e0a8
         move.w	#0x704d,(%a0)
         bra.w	funds_deduct
L3e0a8:  .word	0xb07c, 0x00e2	| cmp.w #0xe2,%d0
         bne.b	L3e0b6
         move.w	#0x30ed,(%a0)
         bra.w	funds_deduct
L3e0b6:  .word	0xb07c, 0x00e3	| cmp.w #0xe3,%d0
         bne.b	L3e0c4
         move.w	#0x30ee,(%a0)
         bra.w	funds_deduct
L3e0c4:  rts	

| ---- lay_rail @ 0x3e0c6 (264 bytes) ----
	.globl	lay_rail
lay_rail:
         moveq	#0x2d,%d4
         moveq	#0x14,%d6
         bsr.w	check_afford_funds
         bcs.b	0x0003e0c4
         move.w	(%a0),%d0
         bsr.w	neutralize_road
         tst.w	%d0
         bne.b	L3e0e2
         move.w	#0x30e2,(%a0)
         bra.w	funds_deduct
L3e0e2:  .word	0xb07c, 0x0002	| cmp.w #0x2,%d0
         blt.w	L3e194
         cmpiw_ea	0x0004, 0	| cmp.w #0x4,%d0
         bgt.w	L3e194
         move.w	0xc8(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00dd, 0	| cmp.w #0xdd,%d0
         beq.b	L3e112
         cmpiw_ea	0x00e1, 0	| cmp.w #0xe1,%d0
         beq.b	L3e11a
         cmpiw_ea	0x00e0, 0	| cmp.w #0xe0,%d0
         blt.b	L3e11a
         cmpiw_ea	0x00ed, 0	| cmp.w #0xed,%d0
         bgt.b	L3e11a
L3e112:  move.w	#0x10e0,(%a0)
         bra.w	funds_deduct
L3e11a:  move.w	-0xc8(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00dd, 0	| cmp.w #0xdd,%d0
         beq.b	L3e13a
         cmpiw_ea	0x00e1, 0	| cmp.w #0xe1,%d0
         beq.b	L3e142
         cmpiw_ea	0x00e0, 0	| cmp.w #0xe0,%d0
         blt.b	L3e142
         cmpiw_ea	0x00ed, 0	| cmp.w #0xed,%d0
         bgt.b	L3e142
L3e13a:  move.w	#0x10e0,(%a0)
         bra.w	funds_deduct
L3e142:  move.w	0x2(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00de, 0	| cmp.w #0xde,%d0
         beq.b	L3e162
         cmpiw_ea	0x00e1, 0	| cmp.w #0xe1,%d0
         blt.b	L3e16a
         cmpiw_ea	0x00ee, 0	| cmp.w #0xee,%d0
         bgt.b	L3e16a
         cmpiw_ea	0x00ed, 0	| cmp.w #0xed,%d0
         beq.b	L3e16a
L3e162:  move.w	#0x10e1,(%a0)
         bra.w	funds_deduct
L3e16a:  move.w	-0x2(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00de, 0	| cmp.w #0xde,%d0
         beq.b	L3e18a
         cmpiw_ea	0x00e1, 0	| cmp.w #0xe1,%d0
         blt.b	L3e192
         cmpiw_ea	0x00ee, 0	| cmp.w #0xee,%d0
         bgt.b	L3e192
         cmpiw_ea	0x00ed, 0	| cmp.w #0xed,%d0
         beq.b	L3e192
L3e18a:  move.w	#0x10e1,(%a0)
         bra.w	funds_deduct
L3e192:  bra.b	L3e1cc
L3e194:  .word	0xb07c, 0x00d2	| cmp.w #0xd2,%d0
         bne.b	L3e1a2
         move.w	#0x70de,(%a0)
         bra.w	funds_deduct
L3e1a2:  .word	0xb07c, 0x00d3	| cmp.w #0xd3,%d0
         bne.b	L3e1b0
         move.w	#0x70dd,(%a0)
         bra.w	funds_deduct
L3e1b0:  .word	0xb07c, 0x0042	| cmp.w #0x42,%d0
         bne.b	L3e1be
         move.w	#0x30ee,(%a0)
         bra.w	funds_deduct
L3e1be:  .word	0xb07c, 0x0043	| cmp.w #0x43,%d0
         bne.b	L3e1cc
         move.w	#0x30ed,(%a0)
         bra.w	funds_deduct
L3e1cc:  rts	

| ---- lay_wire @ 0x3e1ce (264 bytes) ----
	.globl	lay_wire
lay_wire:
         moveq	#0x2d,%d4
         moveq	#0x5,%d6
         bsr.w	check_afford_funds
         bcs.b	0x0003e1cc
         move.w	(%a0),%d0
         bsr.w	neutralize_road
         tst.w	%d0
         bne.b	L3e1ea
         move.w	#0x70d2,(%a0)
         bra.w	funds_deduct
L3e1ea:  .word	0xb07c, 0x0002	| cmp.w #0x2,%d0
         blt.w	L3e29c
         cmpiw_ea	0x0004, 0	| cmp.w #0x4,%d0
         bgt.w	L3e29c
         move.w	0xc8(%a0),%d0
         btst.l	#0xe,%d0
         beq.b	L3e222
         bsr.w	neutralize_road
         cmpiw_ea	0x004d, 0	| cmp.w #0x4d,%d0
         beq.b	L3e222
         cmpiw_ea	0x00dd, 0	| cmp.w #0xdd,%d0
         beq.b	L3e222
         cmpiw_ea	0x00d0, 0	| cmp.w #0xd0,%d0
         beq.b	L3e222
         move.w	#0x50d1,(%a0)
         bra.w	funds_deduct
L3e222:  move.w	-0xc8(%a0),%d0
         btst.l	#0xe,%d0
         beq.b	L3e24a
         bsr.w	neutralize_road
         cmpiw_ea	0x004d, 0	| cmp.w #0x4d,%d0
         beq.b	L3e24a
         cmpiw_ea	0x00dd, 0	| cmp.w #0xdd,%d0
         beq.b	L3e24a
         cmpiw_ea	0x00d0, 0	| cmp.w #0xd0,%d0
         beq.b	L3e24a
         move.w	#0x50d1,(%a0)
         bra.w	funds_deduct
L3e24a:  move.w	-0x2(%a0),%d0
         btst.l	#0xe,%d0
         beq.b	L3e272
         bsr.w	neutralize_road
         cmpiw_ea	0x004e, 0	| cmp.w #0x4e,%d0
         beq.b	L3e272
         cmpiw_ea	0x00de, 0	| cmp.w #0xde,%d0
         beq.b	L3e272
         cmpiw_ea	0x00d1, 0	| cmp.w #0xd1,%d0
         beq.b	L3e272
         move.w	#0x50d0,(%a0)
         bra.w	funds_deduct
L3e272:  move.w	0x2(%a0),%d0
         btst.l	#0xe,%d0
         beq.b	L3e29a
         bsr.w	neutralize_road
         cmpiw_ea	0x004e, 0	| cmp.w #0x4e,%d0
         beq.b	L3e29a
         cmpiw_ea	0x00de, 0	| cmp.w #0xde,%d0
         beq.b	L3e29a
         cmpiw_ea	0x00d1, 0	| cmp.w #0xd1,%d0
         beq.b	L3e29a
         move.w	#0x50d0,(%a0)
         bra.w	funds_deduct
L3e29a:  bra.b	L3e2d4
L3e29c:  .word	0xb07c, 0x0042	| cmp.w #0x42,%d0
         bne.b	L3e2aa
         move.w	#0x704d,(%a0)
         bra.w	funds_deduct
L3e2aa:  .word	0xb07c, 0x0043	| cmp.w #0x43,%d0
         bne.b	L3e2b8
         move.w	#0x704e,(%a0)
         bra.w	funds_deduct
L3e2b8:  .word	0xb07c, 0x00e2	| cmp.w #0xe2,%d0
         bne.b	L3e2c6
         move.w	#0x70dd,(%a0)
         bra.w	funds_deduct
L3e2c6:  .word	0xb07c, 0x00e3	| cmp.w #0xe3,%d0
         bne.b	L3e2d4
         move.w	#0x70de,(%a0)
         bra.w	funds_deduct
L3e2d4:  rts	

| ---- neutralize_road @ 0x3e5ba (26 bytes) ----
	.globl	neutralize_road
neutralize_road:
         andiw_ea	0x03ff, 0	| and.w #0x3ff,%d0
         cmpiw_ea	0x0040, 0	| cmp.w #0x40,%d0
         blt.b	L3e5d2
         cmpiw_ea	0x00cf, 0	| cmp.w #0xcf,%d0
         bgt.b	L3e5d2
         andiw_ea	0x000f, 0	| and.w #0xf,%d0
         addiw_ea	0x0040, 0	| add.w #0x40,%d0
L3e5d2:  rts	

| ---- fix_zone @ 0x3e2d6 (62 bytes) ----
	.globl	fix_zone
fix_zone:
         movea.l	%a0,%a2
         bsr.b	fix_single_tile
         subq.w	#0x1,%d3
         bmi.b	L3e2e4
         lea	-0x2(%a2),%a0
         bsr.b	fix_single_tile
L3e2e4:  addq.w	#0x1,%d3
         addq.w	#0x1,%d2
         cmpiw_ea	0x0078, 2	| cmp.w #0x78,%d2
         bge.b	L3e2f4
         lea	0xc8(%a2),%a0
         bsr.b	fix_single_tile
L3e2f4:  subq.w	#0x1,%d2
         addq.w	#0x1,%d3
         cmpiw_ea	0x0064, 3	| cmp.w #0x64,%d3
         bge.b	L3e304
         lea	0x2(%a2),%a0
         bsr.b	fix_single_tile
L3e304:  subq.w	#0x1,%d3
         subq.w	#0x1,%d2
         bmi.b	L3e310
         lea	-0xc8(%a2),%a0
         bsr.b	fix_single_tile
L3e310:  addq.w	#0x1,%d2
         rts	

| ---- fix_single_tile @ 0x3e314 (678 bytes) ----
	.globl	fix_single_tile
fix_single_tile:
         move.w	(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x0042, 0	| cmp.w #0x42,%d0
         blt.b	L3e328
         cmpiw_ea	0x004c, 0	| cmp.w #0x4c,%d0
         bgt.b	L3e328
         bra.b	L3e34a
L3e328:  .word	0xb07c, 0x00e2	| cmp.w #0xe2,%d0
         blt.b	L3e338
         cmpiw_ea	0x00ec, 0	| cmp.w #0xec,%d0
         bgt.b	L3e338
         bra.w	L3e434
L3e338:  .word	0xb07c, 0x00d2	| cmp.w #0xd2,%d0
         blt.b	L3e348
         cmpiw_ea	0x00dc, 0	| cmp.w #0xdc,%d0
         bgt.b	L3e348
         bra.w	L3e506
L3e348:  rts	
L3e34a:  movea.l	#unused_road_conn_table,%a1
         clr.w	%d1
         move.w	-0x2(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00ed, 0	| cmp.w #0xed,%d0
         beq.b	L3e36c
         cmpiw_ea	0x0040, 0	| cmp.w #0x40,%d0
         blt.b	L3e386
         cmpiw_ea	0x004e, 0	| cmp.w #0x4e,%d0
         bgt.b	L3e386
L3e36c:  .word	0xb07c, 0x004d	| cmp.w #0x4d,%d0
         beq.b	L3e386
         cmpiw_ea	0x00ee, 0	| cmp.w #0xee,%d0
         beq.b	L3e386
         cmpiw_ea	0x0040, 0	| cmp.w #0x40,%d0
         beq.b	L3e386
         tst.w	%d3
         ble.b	L3e386
         bset.l	#0x0,%d1
L3e386:  move.w	0xc8(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00ee, 0	| cmp.w #0xee,%d0
         beq.b	L3e3a0
         cmpiw_ea	0x0040, 0	| cmp.w #0x40,%d0
         blt.b	L3e3bc
         cmpiw_ea	0x004e, 0	| cmp.w #0x4e,%d0
         bgt.b	L3e3bc
L3e3a0:  .word	0xb07c, 0x004e	| cmp.w #0x4e,%d0
         beq.b	L3e3bc
         cmpiw_ea	0x00ed, 0	| cmp.w #0xed,%d0
         beq.b	L3e3bc
         cmpiw_ea	0x0041, 0	| cmp.w #0x41,%d0
         beq.b	L3e3bc
         cmpiw_ea	0x0077, 2	| cmp.w #0x77,%d2
         bge.b	L3e3bc
         bset.l	#0x1,%d1
L3e3bc:  move.w	0x2(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00ed, 0	| cmp.w #0xed,%d0
         beq.b	L3e3d6
         cmpiw_ea	0x0040, 0	| cmp.w #0x40,%d0
         blt.b	L3e3f2
         cmpiw_ea	0x004e, 0	| cmp.w #0x4e,%d0
         bgt.b	L3e3f2
L3e3d6:  .word	0xb07c, 0x004d	| cmp.w #0x4d,%d0
         beq.b	L3e3f2
         cmpiw_ea	0x00ee, 0	| cmp.w #0xee,%d0
         beq.b	L3e3f2
         cmpiw_ea	0x0040, 0	| cmp.w #0x40,%d0
         beq.b	L3e3f2
         cmpiw_ea	0x0063, 3	| cmp.w #0x63,%d3
         bge.b	L3e3f2
         bset.l	#0x2,%d1
L3e3f2:  move.w	-0xc8(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00ee, 0	| cmp.w #0xee,%d0
         beq.b	L3e40c
         cmpiw_ea	0x0040, 0	| cmp.w #0x40,%d0
         blt.b	L3e426
         cmpiw_ea	0x004e, 0	| cmp.w #0x4e,%d0
         bgt.b	L3e426
L3e40c:  .word	0xb07c, 0x004e	| cmp.w #0x4e,%d0
         beq.b	L3e426
         cmpiw_ea	0x00ed, 0	| cmp.w #0xed,%d0
         beq.b	L3e426
         cmpiw_ea	0x0041, 0	| cmp.w #0x41,%d0
         beq.b	L3e426
         tst.w	%d2
         ble.b	L3e426
         bset.l	#0x3,%d1
L3e426:  lsl.w	#0x1,%d1
         move.w	0x0(%a1,%d1.w),%d0
         oriw_ea	0x3000, 0	| or.w #0x3000,%d0
         move.w	%d0,(%a0)
         rts	
L3e434:  movea.l	#unused_road_conn_table+0x20,%a1
         clr.w	%d1
         move.w	-0x2(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00dd, 0	| cmp.w #0xdd,%d0
         blt.b	L3e46a
         cmpiw_ea	0x00ee, 0	| cmp.w #0xee,%d0
         bgt.b	L3e46a
         cmpiw_ea	0x00dd, 0	| cmp.w #0xdd,%d0
         beq.b	L3e46a
         cmpiw_ea	0x00ed, 0	| cmp.w #0xed,%d0
         beq.b	L3e46a
         cmpiw_ea	0x00e0, 0	| cmp.w #0xe0,%d0
         beq.b	L3e46a
         tst.w	%d3
         ble.b	L3e46a
         bset.l	#0x0,%d1
L3e46a:  move.w	0xc8(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00dd, 0	| cmp.w #0xdd,%d0
         blt.b	L3e49a
         cmpiw_ea	0x00ee, 0	| cmp.w #0xee,%d0
         bgt.b	L3e49a
         cmpiw_ea	0x00de, 0	| cmp.w #0xde,%d0
         beq.b	L3e49a
         cmpiw_ea	0x00ee, 0	| cmp.w #0xee,%d0
         beq.b	L3e49a
         cmpiw_ea	0x00e1, 0	| cmp.w #0xe1,%d0
         beq.b	L3e49a
         cmpiw_ea	0x0077, 2	| cmp.w #0x77,%d2
         bge.b	L3e49a
         bset.l	#0x1,%d1
L3e49a:  move.w	0x2(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00dd, 0	| cmp.w #0xdd,%d0
         blt.b	L3e4ca
         cmpiw_ea	0x00ee, 0	| cmp.w #0xee,%d0
         bgt.b	L3e4ca
         cmpiw_ea	0x00dd, 0	| cmp.w #0xdd,%d0
         beq.b	L3e4ca
         cmpiw_ea	0x00ed, 0	| cmp.w #0xed,%d0
         beq.b	L3e4ca
         cmpiw_ea	0x00e0, 0	| cmp.w #0xe0,%d0
         beq.b	L3e4ca
         cmpiw_ea	0x0063, 3	| cmp.w #0x63,%d3
         bge.b	L3e4ca
         bset.l	#0x2,%d1
L3e4ca:  move.w	-0xc8(%a0),%d0
         bsr.w	neutralize_road
         cmpiw_ea	0x00dd, 0	| cmp.w #0xdd,%d0
         blt.b	L3e4f8
         cmpiw_ea	0x00ee, 0	| cmp.w #0xee,%d0
         bgt.b	L3e4f8
         cmpiw_ea	0x00de, 0	| cmp.w #0xde,%d0
         beq.b	L3e4f8
         cmpiw_ea	0x00ee, 0	| cmp.w #0xee,%d0
         beq.b	L3e4f8
         cmpiw_ea	0x00e1, 0	| cmp.w #0xe1,%d0
         beq.b	L3e4f8
         tst.w	%d2
         ble.b	L3e4f8
         bset.l	#0x3,%d1
L3e4f8:  lsl.w	#0x1,%d1
         move.w	0x0(%a1,%d1.w),%d0
         oriw_ea	0x3000, 0	| or.w #0x3000,%d0
         move.w	%d0,(%a0)
         rts	
L3e506:  movea.l	#unused_road_conn_table+0x40,%a1
         clr.w	%d1
         move.w	-0x2(%a0),%d0
         btst.l	#0xe,%d0
         beq.b	L3e536
         bsr.w	neutralize_road
         cmpiw_ea	0x00d1, 0	| cmp.w #0xd1,%d0
         beq.b	L3e536
         cmpiw_ea	0x004e, 0	| cmp.w #0x4e,%d0
         beq.b	L3e536
         cmpiw_ea	0x00de, 0	| cmp.w #0xde,%d0
         beq.b	L3e536
         tst.w	%d3
         ble.b	L3e536
         bset.l	#0x0,%d1
L3e536:  move.w	0xc8(%a0),%d0
         btst.l	#0xe,%d0
         beq.b	L3e55e
         bsr.b	neutralize_road
         cmpiw_ea	0x00d0, 0	| cmp.w #0xd0,%d0
         beq.b	L3e55e
         cmpiw_ea	0x004d, 0	| cmp.w #0x4d,%d0
         beq.b	L3e55e
         cmpiw_ea	0x00dd, 0	| cmp.w #0xdd,%d0
         beq.b	L3e55e
         cmpiw_ea	0x0077, 2	| cmp.w #0x77,%d2
         bge.b	L3e55e
         bset.l	#0x1,%d1
L3e55e:  move.w	0x2(%a0),%d0
         btst.l	#0xe,%d0
         beq.b	L3e586
         bsr.b	neutralize_road
         cmpiw_ea	0x00d1, 0	| cmp.w #0xd1,%d0
         beq.b	L3e586
         cmpiw_ea	0x004e, 0	| cmp.w #0x4e,%d0
         beq.b	L3e586
         cmpiw_ea	0x00de, 0	| cmp.w #0xde,%d0
         beq.b	L3e586
         cmpiw_ea	0x0063, 3	| cmp.w #0x63,%d3
         bge.b	L3e586
         bset.l	#0x2,%d1
L3e586:  move.w	-0xc8(%a0),%d0
         btst.l	#0xe,%d0
         beq.b	L3e5ac
         bsr.b	neutralize_road
         cmpiw_ea	0x00d0, 0	| cmp.w #0xd0,%d0
         beq.b	L3e5ac
         cmpiw_ea	0x004d, 0	| cmp.w #0x4d,%d0
         beq.b	L3e5ac
         cmpiw_ea	0x00dd, 0	| cmp.w #0xdd,%d0
         beq.b	L3e5ac
         tst.w	%d2
         ble.b	L3e5ac
         bset.l	#0x3,%d1
L3e5ac:  lsl.w	#0x1,%d1
         move.w	0x0(%a1,%d1.w),%d0
         oriw_ea	0x7000, 0	| or.w #0x7000,%d0
         move.w	%d0,(%a0)
         rts	

| ---- check_afford_funds @ 0x3dea8 (12 bytes) ----
	.globl	check_afford_funds
check_afford_funds:
         cmp.l	%d6,%d5
         bcc.b	L3deb2
         moveq	#0x21,%d4
         ori	#0x1,%ccr
L3deb2:  rts	

| ---- funds_deduct @ 0x3deb4 (6 bytes) ----
	.globl	funds_deduct
funds_deduct:
         sub.l	%d6,%d5
         clr.w	%d4
         rts	

| ---- funds_commit @ 0x3e5d4 (14 bytes) ----
	.globl	funds_commit
funds_commit:
         move.w	%d4,%d0
         move.l	%d5,g_total_funds
         movem.l	(%a7)+,%d3-%d6
         rts	
