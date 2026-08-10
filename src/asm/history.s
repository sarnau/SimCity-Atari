* history.s - Trend-graph history: scroll the six short[240] series and rescale (10yr/120yr).
*
* Hand-written 68000 assembly (no LINK stack frame) - kept as assembly, NOT
* reconstructed as C (see feedback-asm-no-link). Symbolic listing generated from
* Ghidra by recon/gen_asm.py: absolute addresses resolved to global/function names,
* intra-function branch targets shown as Lxxxxx labels. Motorola 68000, big-endian.

* ---- update_history_10yr @ 0x33a72 ----
update_history_10yr:
         move.l D3,-(SP)
         move.w #0x1,(census_busy).l
         clr.w (g_hist_res_10yr_max).l
         clr.w (g_hist_com_10yr_max).l
         clr.w (g_hist_ind_10yr_max).l
         moveq 0x76,D3
L33a90:  tst.w D3w
         blt.w L33baa
         move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_res,D0
         movea.l D0,A0
         move.w D3w,D0w
         addq.w #0x1,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_res,D0
         movea.l D0,A1
         move.w (A0),(A1)
         move.w (A1),D0w
         cmp.w (g_hist_res_10yr_max).l,D0w
         ble.b L33ad2
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_res,A0
         move.w (0x0,A0,D0w*0x1),(g_hist_res_10yr_max).l
L33ad2:  move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_com,D0
         movea.l D0,A0
         move.w D3w,D0w
         addq.w #0x1,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_com,D0
         movea.l D0,A1
         move.w (A0),(A1)
         move.w (A1),D0w
         cmp.w (g_hist_com_10yr_max).l,D0w
         ble.b L33b0e
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_com,A0
         move.w (0x0,A0,D0w*0x1),(g_hist_com_10yr_max).l
L33b0e:  move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_ind,D0
         movea.l D0,A0
         move.w D3w,D0w
         addq.w #0x1,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_ind,D0
         movea.l D0,A1
         move.w (A0),(A1)
         move.w (A1),D0w
         cmp.w (g_hist_ind_10yr_max).l,D0w
         ble.b L33b4a
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_ind,A0
         move.w (0x0,A0,D0w*0x1),(g_hist_ind_10yr_max).l
L33b4a:  move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_crime,D0
         movea.l D0,A0
         move.w D3w,D0w
         addq.w #0x1,D0w
         add.w D0w,D0w
         movea.l #hist_crime,A1
         move.w (A0),(0x0,A1,D0w*0x1)
         move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_pollution,D0
         movea.l D0,A0
         move.w D3w,D0w
         addq.w #0x1,D0w
         add.w D0w,D0w
         movea.l #hist_pollution,A1
         move.w (A0),(0x0,A1,D0w*0x1)
         move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_money,D0
         movea.l D0,A0
         move.w D3w,D0w
         addq.w #0x1,D0w
         add.w D0w,D0w
         movea.l #hist_money,A1
         move.w (A0),(0x0,A1,D0w*0x1)
         subq.w #0x1,D3w
         bra.w L33a90
L33baa:  move.w (g_hist_res_10yr_max).l,(g_hist_10yr_max).l
         move.w (g_hist_com_10yr_max).l,D0w
         cmp.w (g_hist_10yr_max).l,D0w
         ble.b L33bcc
         move.w (g_hist_com_10yr_max).l,(g_hist_10yr_max).l
L33bcc:  move.w (g_hist_ind_10yr_max).l,D0w
         cmp.w (g_hist_10yr_max).l,D0w
         ble.b L33be4
         move.w (g_hist_ind_10yr_max).l,(g_hist_10yr_max).l
L33be4:  move.w (res_pop).l,D0w
         asr.w #0x3,D0w
         move.w D0w,(hist_res).l
         move.w (com_pop).l,(hist_com).l
         move.w (ind_pop).l,(hist_ind).l
         move.w (g_crime_average).l,D0w
         sub.w (g_crime_ramp).l,D0w
         asr.w #0x2,D0w
         add.w D0w,(g_crime_ramp).l
         move.w (g_crime_ramp).l,(hist_crime).l
         move.w (g_pollution_average).l,D0w
         sub.w (g_pollution_ramp).l,D0w
         asr.w #0x2,D0w
         add.w D0w,(g_pollution_ramp).l
         move.w (g_pollution_ramp).l,(hist_pollution).l
         move.w (g_cash_flow).l,D0w
         ext.l D0
         divs.w #0x14,D0
         add.w #0x80,D0w
         move.w D0w,D3w
         tst.w D3w
         bge.b L33c5a
         clr.w D3w
L33c5a:  cmp.w #0xff,D3w
         ble.b L33c64
         move.w #0xff,D3w
L33c64:  move.w D3w,(hist_money).l
         cmpi.w #0xff,(hist_crime).l
         ble.b L33c7c
         move.w #0xff,(hist_crime).l
L33c7c:  cmpi.w #0xff,(hist_pollution).l
         ble.b L33c8e
         move.w #0xff,(hist_pollution).l
L33c8e:  move.w #0x1,(g_census_changed).l
         clr.w (census_busy).l
         move.w (res_pop).l,D0w
         asr.w #0x8,D0w
         move.w (church_count).l,D1w
         cmp.w D0w,D1w
         bge.b L33cb6
         move.w #0x1,(g_need_church).l
L33cb6:  move.w (res_pop).l,D0w
         asr.w #0x8,D0w
         move.w (church_count).l,D1w
         cmp.w D0w,D1w
         ble.b L33cd0
         move.w #-0x1,(g_need_church).l
L33cd0:  move.w (res_pop).l,D0w
         asr.w #0x8,D0w
         move.w (church_count).l,D1w
         cmp.w D0w,D1w
         bne.b L33ce8
         clr.w (g_need_church).l
L33ce8:  move.w (res_pop).l,D0w
         asr.w #0x8,D0w
         move.w (hospital_count).l,D1w
         cmp.w D0w,D1w
         bge.b L33d02
         move.w #0x1,(g_need_hospital).l
L33d02:  move.w (res_pop).l,D0w
         asr.w #0x8,D0w
         move.w (hospital_count).l,D1w
         cmp.w D0w,D1w
         ble.b L33d1c
         move.w #-0x1,(g_need_hospital).l
L33d1c:  move.w (res_pop).l,D0w
         asr.w #0x8,D0w
         move.w (hospital_count).l,D1w
         cmp.w D0w,D1w
         bne.b L33d34
         clr.w (g_need_hospital).l
L33d34:  move.l (SP)+,D3
         rts

* ---- update_history_120yr @ 0x33d38 ----
update_history_120yr:
         move.l D3,-(SP)
         move.w #0x1,(census_busy).l
         clr.w (g_res_hist_max_120yr).l
         clr.w (g_com_hist_max_120yr).l
         clr.w (g_ind_hist_max_120yr).l
         move.w #0xee,D3w
L33d58:  cmp.w #0x78,D3w
         blt.w L33e74
         move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_res,D0
         movea.l D0,A0
         move.w D3w,D0w
         addq.w #0x1,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_res,D0
         movea.l D0,A1
         move.w (A0),(A1)
         move.w (A1),D0w
         cmp.w (g_res_hist_max_120yr).l,D0w
         ble.b L33d9c
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_res,A0
         move.w (0x0,A0,D0w*0x1),(g_res_hist_max_120yr).l
L33d9c:  move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_com,D0
         movea.l D0,A0
         move.w D3w,D0w
         addq.w #0x1,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_com,D0
         movea.l D0,A1
         move.w (A0),(A1)
         move.w (A1),D0w
         cmp.w (g_com_hist_max_120yr).l,D0w
         ble.b L33dd8
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_com,A0
         move.w (0x0,A0,D0w*0x1),(g_com_hist_max_120yr).l
L33dd8:  move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_ind,D0
         movea.l D0,A0
         move.w D3w,D0w
         addq.w #0x1,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_ind,D0
         movea.l D0,A1
         move.w (A0),(A1)
         move.w (A1),D0w
         cmp.w (g_ind_hist_max_120yr).l,D0w
         ble.b L33e14
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_ind,A0
         move.w (0x0,A0,D0w*0x1),(g_ind_hist_max_120yr).l
L33e14:  move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_crime,D0
         movea.l D0,A0
         move.w D3w,D0w
         addq.w #0x1,D0w
         add.w D0w,D0w
         movea.l #hist_crime,A1
         move.w (A0),(0x0,A1,D0w*0x1)
         move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_pollution,D0
         movea.l D0,A0
         move.w D3w,D0w
         addq.w #0x1,D0w
         add.w D0w,D0w
         movea.l #hist_pollution,A1
         move.w (A0),(0x0,A1,D0w*0x1)
         move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_money,D0
         movea.l D0,A0
         move.w D3w,D0w
         addq.w #0x1,D0w
         add.w D0w,D0w
         movea.l #hist_money,A1
         move.w (A0),(0x0,A1,D0w*0x1)
         subq.w #0x1,D3w
         bra.w L33d58
L33e74:  move.w (g_res_hist_max_120yr).l,(g_hist_max_120yr).l
         move.w (g_com_hist_max_120yr).l,D0w
         cmp.w (g_hist_max_120yr).l,D0w
         ble.b L33e96
         move.w (g_com_hist_max_120yr).l,(g_hist_max_120yr).l
L33e96:  move.w (g_ind_hist_max_120yr).l,D0w
         cmp.w (g_hist_max_120yr).l,D0w
         ble.b L33eae
         move.w (g_ind_hist_max_120yr).l,(g_hist_max_120yr).l
L33eae:  move.w (res_pop).l,D0w
         asr.w #0x3,D0w
         move.w D0w,(sim_x+0x36c).l
         move.w (com_pop).l,(hist_res+0x2d0).l
         move.w (ind_pop).l,(hist_com+0x2d0).l
         move.w (hist_crime).l,(hist_ind+0x2d0).l
         move.w (hist_pollution).l,(hist_crime+0x2d0).l
         move.w (hist_money).l,(hist_pollution+0x2d0).l
         move.w #0x1,(g_census_changed).l
         clr.w (census_busy).l
         move.l (SP)+,D3
         rts

* ---- compute_history_scale @ 0x358ce ----
compute_history_scale:
         move.l D3,-(SP)
         clr.w (g_hist_res_10yr_max).l
         clr.w (g_hist_com_10yr_max).l
         clr.w (g_hist_ind_10yr_max).l
         moveq 0x76,D3
L358e4:  tst.w D3w
         blt.w L359c8
         move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_res,D0
         movea.l D0,A0
         move.w (A0),D0w
         cmp.w (g_hist_res_10yr_max).l,D0w
         ble.b L35914
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_res,A0
         move.w (0x0,A0,D0w*0x1),(g_hist_res_10yr_max).l
L35914:  move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_com,D0
         movea.l D0,A0
         move.w (A0),D0w
         cmp.w (g_hist_com_10yr_max).l,D0w
         ble.b L3593e
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_com,A0
         move.w (0x0,A0,D0w*0x1),(g_hist_com_10yr_max).l
L3593e:  move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_ind,D0
         movea.l D0,A0
         move.w (A0),D0w
         cmp.w (g_hist_ind_10yr_max).l,D0w
         ble.b L35968
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_ind,A0
         move.w (0x0,A0,D0w*0x1),(g_hist_ind_10yr_max).l
L35968:  move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_res,A0
         tst.w (0x0,A0,D0w*0x1)
         bge.b L35986
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_res,A0
         clr.w (0x0,A0,D0w*0x1)
L35986:  move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_com,A0
         tst.w (0x0,A0,D0w*0x1)
         bge.b L359a4
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_com,A0
         clr.w (0x0,A0,D0w*0x1)
L359a4:  move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_ind,A0
         tst.w (0x0,A0,D0w*0x1)
         bge.b L359c2
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_ind,A0
         clr.w (0x0,A0,D0w*0x1)
L359c2:  subq.w #0x1,D3w
         bra.w L358e4
L359c8:  move.w (g_hist_res_10yr_max).l,(g_hist_10yr_max).l
         move.w (g_hist_com_10yr_max).l,D0w
         cmp.w (g_hist_10yr_max).l,D0w
         ble.b L359ea
         move.w (g_hist_com_10yr_max).l,(g_hist_10yr_max).l
L359ea:  move.w (g_hist_ind_10yr_max).l,D0w
         cmp.w (g_hist_10yr_max).l,D0w
         ble.b L35a02
         move.w (g_hist_ind_10yr_max).l,(g_hist_10yr_max).l
L35a02:  clr.w (g_res_hist_max_120yr).l
         clr.w (g_com_hist_max_120yr).l
         clr.w (g_ind_hist_max_120yr).l
         move.w #0xee,D3w
L35a18:  cmp.w #0x78,D3w
         blt.w L35afe
         move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_res,D0
         movea.l D0,A0
         move.w (A0),D0w
         cmp.w (g_res_hist_max_120yr).l,D0w
         ble.b L35a4a
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_res,A0
         move.w (0x0,A0,D0w*0x1),(g_res_hist_max_120yr).l
L35a4a:  move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_com,D0
         movea.l D0,A0
         move.w (A0),D0w
         cmp.w (g_com_hist_max_120yr).l,D0w
         ble.b L35a74
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_com,A0
         move.w (0x0,A0,D0w*0x1),(g_com_hist_max_120yr).l
L35a74:  move.w D3w,D0w
         add.w D0w,D0w
         ext.l D0
         add.l #hist_ind,D0
         movea.l D0,A0
         move.w (A0),D0w
         cmp.w (g_ind_hist_max_120yr).l,D0w
         ble.b L35a9e
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_ind,A0
         move.w (0x0,A0,D0w*0x1),(g_ind_hist_max_120yr).l
L35a9e:  move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_res,A0
         tst.w (0x0,A0,D0w*0x1)
         bge.b L35abc
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_res,A0
         clr.w (0x0,A0,D0w*0x1)
L35abc:  move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_com,A0
         tst.w (0x0,A0,D0w*0x1)
         bge.b L35ada
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_com,A0
         clr.w (0x0,A0,D0w*0x1)
L35ada:  move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_ind,A0
         tst.w (0x0,A0,D0w*0x1)
         bge.b L35af8
         move.w D3w,D0w
         add.w D0w,D0w
         movea.l #hist_ind,A0
         clr.w (0x0,A0,D0w*0x1)
L35af8:  subq.w #0x1,D3w
         bra.w L35a18
L35afe:  move.w (g_res_hist_max_120yr).l,(g_hist_max_120yr).l
         move.w (g_com_hist_max_120yr).l,D0w
         cmp.w (g_hist_max_120yr).l,D0w
         ble.b L35b20
         move.w (g_com_hist_max_120yr).l,(g_hist_max_120yr).l
L35b20:  move.w (g_ind_hist_max_120yr).l,D0w
         cmp.w (g_hist_max_120yr).l,D0w
         ble.b L35b38
         move.w (g_ind_hist_max_120yr).l,(g_hist_max_120yr).l
L35b38:  move.l (SP)+,D3
         rts
