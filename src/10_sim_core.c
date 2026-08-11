/* 10_sim_core.c - auto-generated from Ghidra (pseudo-C, first pass) */
#include "../include/simcity.h"

/* blit_bitmap(int *src_desc, GRECT *src_rect, ushort *dst_pos): 4-plane masked BitBlt from a source
   bitmap (MFDB) to the ST screen. g_screen_base@0x7310a, 160 bytes/line. src_desc[0]=pixel base,
   src_desc[4]=src line stride(words); src_rect={x,y,w,h}; dst_pos={x,y}. Dest word = g_screen_base
   + dst_y*160 + (dst_x & ~15)/2 (with +1 byte & D7 plane-swap when dst_x&8, since 16px=4 planes=8
   bytes). If (src_x|dst_x)&15==0 -> ALIGNED path: straight 8-byte plane-group copies,
   width-specialised fast paths dispatched via jumptable @0x32210. Else UNALIGNED path: shift source
   right by (dst_x&15), apply left/right partial-word edge masks from DAT_57da4/DAT_57dc4, combine
   dst=(src&m)|(dst&~m). Sole caller: ud_draw_image (blits an MFDB image to screen). */

void blit_bitmap(MFDB *src_mfdb,GRECT *src_rect,ushort *dst_pos)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  byte bVar4;
  byte bVar5;
  byte bVar6;
  byte bVar7;
  char cVar8;
  long lVar9;
  long lVar10;
  long lVar11;
  ulong uVar12;
  int iVar13;
  ulong uVar14;
  int iVar15;
  int iVar16;
  uint uVar17;
  ulong uVar18;
  ulong uVar19;
  ulong uVar20;
  byte *pbVar21;
  byte *pbVar22;
  short *psVar23;
  byte *pbVar24;
  byte *pbVar25;
  byte *pbVar26;
  byte *pbVar27;
  
  uVar19 = 0x70001;
  uVar20 = 0x70001;
  uVar3 = *dst_pos;
  iVar15 = (int)dst_pos[1] >> 0xf;
  cVar8 = (char)(uVar3 >> 8);
  iVar13 = (int)((uint)CONCAT31((int3)cVar8,(byte)uVar3) & 0xfff0) >> 1;
  iVar16 = (int)(cVar8 >> 7);
  if ((uVar3 & 8) != 0) {
    uVar20 = 0x10007;
    iVar13 = iVar13 + 1;
  }
  pbVar27 = (byte *)(CONCAT22(iVar16,iVar13) + CONCAT22(iVar15,dst_pos[1] * 0xa0) + g_screen_base);
  lVar9 = CONCAT22(iVar16,0xa0);
  uVar17 = src_rect->g_x;
  iVar13 = (int)((uint)CONCAT31((int3)(CONCAT22(iVar16,uVar17) >> 8),(byte)uVar17) & 0xfff0) >> 1;
  if ((uVar17 & 8) != 0) {
    uVar19 = 0x10007;
    iVar13 = iVar13 + 1;
  }
  uVar2 = src_mfdb->fd_wdwidth << 3;
  lVar10 = CONCAT22(iVar16,uVar2);
  psVar23 = &src_rect->g_w;
  uVar1 = src_rect->g_y;
  lVar11 = CONCAT22(iVar15,uVar1);
  if (uVar1 != 0) {
    lVar11 = (ulong)uVar1 * (ulong)uVar2;
  }
  pbVar26 = (byte *)((long)src_mfdb->fd_addr + lVar11 + CONCAT22(iVar16,iVar13));
  if ((((byte)uVar17 | (byte)uVar3) & 0xf) == 0) {
    if ((*psVar23 & 0xfU) == 0) {
      if (*psVar23 < 0x101) {
                    /* WARNING: Could not recover jumptable at 0x00031ea4. Too many branches */
                    /* WARNING: Treating indirect jump as call */
        (**(code **)((long)&PTR_LAB_00032210 + (long)(*psVar23 >> 2)))();
        return;
      }
LAB_00031ea6:
      if (*psVar23 != 0x18) {
        iVar16 = *psVar23 >> 4;
        iVar13 = src_rect->g_h + -1;
        iVar15 = iVar16;
        pbVar21 = pbVar27;
        pbVar25 = pbVar26;
        do {
          while (iVar15 + -1 != -1) {
            pbVar22 = pbVar26 + 4;
            pbVar24 = pbVar27 + 4;
            *(undefined4 *)pbVar27 = *(undefined4 *)pbVar26;
            pbVar26 = pbVar26 + 8;
            pbVar27 = pbVar27 + 8;
            *(undefined4 *)pbVar24 = *(undefined4 *)pbVar22;
            iVar15 = iVar15 + -1;
          }
          bVar4 = pbVar26[2];
          bVar5 = pbVar26[4];
          bVar6 = pbVar26[6];
          *pbVar27 = *pbVar26;
          pbVar27[2] = bVar4;
          pbVar27[4] = bVar5;
          pbVar27[6] = bVar6;
          pbVar26 = pbVar25 + lVar10;
          pbVar27 = pbVar21 + lVar9;
          iVar13 = iVar13 + -1;
          iVar15 = iVar16;
          pbVar21 = pbVar27;
          pbVar25 = pbVar26;
        } while (iVar13 != -1);
        return;
      }
      iVar13 = src_rect->g_h + -1;
      do {
        *(undefined4 *)pbVar27 = *(undefined4 *)pbVar26;
        *(undefined4 *)(pbVar27 + 4) = *(undefined4 *)(pbVar26 + 4);
        bVar4 = pbVar26[10];
        bVar5 = pbVar26[0xc];
        bVar6 = pbVar26[0xe];
        pbVar27[8] = pbVar26[8];
        pbVar27[10] = bVar4;
        pbVar27[0xc] = bVar5;
        pbVar27[0xe] = bVar6;
        pbVar26 = pbVar26 + lVar10;
        pbVar27 = pbVar27 + lVar9;
        iVar13 = iVar13 + -1;
      } while (iVar13 != -1);
      return;
    }
    if ((*psVar23 & 7U) == 0) goto LAB_00031ea6;
  }
  else {
    uVar17 = uVar17 & 7;
    if (uVar17 != 0) {
      uVar18 = *(ulong *)((long)blit_edge_mask_left + (long)(int)(uVar17 << 2));
      if ((int)(uVar17 + *psVar23) < 9) goto LAB_00031e56;
      iVar13 = src_rect->g_h + -1;
      pbVar21 = pbVar26;
      pbVar25 = pbVar27;
      do {
        uVar12 = uVar18 & ((ulong)*pbVar21 << 0x18 | (ulong)pbVar21[2] << 0x10 |
                           (ulong)pbVar21[4] << 8 | (ulong)pbVar21[6]) |
                 ~uVar18 & ((ulong)*pbVar25 << 0x18 | (ulong)pbVar25[2] << 0x10 |
                            (ulong)pbVar25[4] << 8 | (ulong)pbVar25[6]);
        *pbVar25 = (byte)(uVar12 >> 0x18);
        pbVar25[2] = (byte)(uVar12 >> 0x10);
        pbVar25[4] = (byte)(uVar12 >> 8);
        pbVar25[6] = (byte)uVar12;
        pbVar21 = pbVar21 + lVar10;
        pbVar25 = pbVar25 + lVar9;
        iVar13 = iVar13 + -1;
      } while (iVar13 != -1);
      pbVar26 = pbVar26 + (int)uVar19;
      uVar19 = uVar19 << 0x10 | uVar19 >> 0x10;
      pbVar27 = pbVar27 + (int)uVar20;
      uVar20 = uVar20 << 0x10 | uVar20 >> 0x10;
      iVar13 = (uVar17 - 8) + *psVar23;
      *psVar23 = iVar13;
      if (iVar13 == 0) {
        return;
      }
    }
  }
  uVar18 = 0xffffffff;
  uVar17 = 0;
  iVar13 = *psVar23 >> 3;
  if (iVar13 != 0) {
    iVar13 = iVar13 + -1;
    uVar3 = *psVar23 & 7;
    if (uVar3 != 0) {
      uVar18 = *(ulong *)((long)blit_edge_mask_right + (long)(int)(uVar3 << 2));
      iVar16 = src_rect->g_h + -1;
      uVar12 = uVar19;
      uVar14 = uVar20;
      iVar15 = iVar13;
      pbVar21 = pbVar27;
      pbVar25 = pbVar26;
      do {
        do {
          bVar4 = *pbVar26;
          bVar5 = pbVar26[2];
          bVar6 = pbVar26[4];
          bVar7 = pbVar26[6];
          pbVar26 = pbVar26 + (int)uVar12;
          *pbVar27 = bVar4;
          pbVar27[2] = bVar5;
          pbVar27[4] = bVar6;
          pbVar27[6] = bVar7;
          pbVar27 = pbVar27 + (int)uVar14;
          iVar15 = iVar15 + -1;
          uVar12 = uVar12 << 0x10 | uVar12 >> 0x10;
          uVar14 = uVar14 << 0x10 | uVar14 >> 0x10;
        } while (iVar15 != -1);
        uVar12 = uVar18 & ((ulong)*pbVar26 << 0x18 | (ulong)pbVar26[2] << 0x10 |
                           (ulong)pbVar26[4] << 8 | (ulong)pbVar26[6]) |
                 ~uVar18 & ((ulong)*pbVar27 << 0x18 | (ulong)pbVar27[2] << 0x10 |
                            (ulong)pbVar27[4] << 8 | (ulong)pbVar27[6]);
        *pbVar27 = (byte)(uVar12 >> 0x18);
        pbVar27[2] = (byte)(uVar12 >> 0x10);
        pbVar27[4] = (byte)(uVar12 >> 8);
        pbVar27[6] = (byte)uVar12;
        pbVar26 = pbVar25 + lVar10;
        pbVar27 = pbVar21 + lVar9;
        iVar16 = iVar16 + -1;
        uVar12 = uVar19;
        uVar14 = uVar20;
        iVar15 = iVar13;
        pbVar21 = pbVar27;
        pbVar25 = pbVar26;
      } while (iVar16 != -1);
      return;
    }
    iVar16 = src_rect->g_h + -1;
    uVar18 = uVar19;
    uVar12 = uVar20;
    iVar15 = iVar13;
    pbVar21 = pbVar27;
    pbVar25 = pbVar26;
    do {
      do {
        bVar4 = *pbVar26;
        bVar5 = pbVar26[2];
        bVar6 = pbVar26[4];
        bVar7 = pbVar26[6];
        pbVar26 = pbVar26 + (int)uVar18;
        *pbVar27 = bVar4;
        pbVar27[2] = bVar5;
        pbVar27[4] = bVar6;
        pbVar27[6] = bVar7;
        pbVar27 = pbVar27 + (int)uVar12;
        iVar15 = iVar15 + -1;
        uVar18 = uVar18 << 0x10 | uVar18 >> 0x10;
        uVar12 = uVar12 << 0x10 | uVar12 >> 0x10;
      } while (iVar15 != -1);
      pbVar26 = pbVar25 + lVar10;
      pbVar27 = pbVar21 + lVar9;
      iVar16 = iVar16 + -1;
      uVar18 = uVar19;
      uVar12 = uVar20;
      iVar15 = iVar13;
      pbVar21 = pbVar27;
      pbVar25 = pbVar26;
    } while (iVar16 != -1);
    return;
  }
LAB_00031e56:
  uVar18 = *(ulong *)((long)blit_edge_mask_right + (long)(int)((uVar17 + *psVar23 + -1) * 4)) &
           uVar18;
  iVar13 = src_rect->g_h + -1;
  do {
    uVar19 = uVar18 & ((ulong)*pbVar26 << 0x18 | (ulong)pbVar26[2] << 0x10 | (ulong)pbVar26[4] << 8
                      | (ulong)pbVar26[6]) |
             ~uVar18 & ((ulong)*pbVar27 << 0x18 | (ulong)pbVar27[2] << 0x10 | (ulong)pbVar27[4] << 8
                       | (ulong)pbVar27[6]);
    *pbVar27 = (byte)(uVar19 >> 0x18);
    pbVar27[2] = (byte)(uVar19 >> 0x10);
    pbVar27[4] = (byte)(uVar19 >> 8);
    pbVar27[6] = (byte)uVar19;
    pbVar26 = pbVar26 + lVar10;
    pbVar27 = pbVar27 + lVar9;
    iVar13 = iVar13 + -1;
  } while (iVar13 != -1);
  return;
}

APP_INIT_STATE gem_init(void)

{
  APP_INIT_STATE state;
  short sVar3;
  char *sp;
  OBJECT *tree;
  long lVar1;
  void *pvVar2;
  int i;
  undefined2 uVar4;
  undefined2 uVar5;
  short sStack_1c;
  short work_in [11];
  
  gl_apid = appl_init();
  if (gl_apid == -1) {
    state = GEM_INIT_ERR_APPL;
  }
  else {
    wind_update(BEG_UPDATE);
    graf_mouse(BUSY_BEE,(void *)0x0);
    sVar3 = rsrc_load("SIMCITY.RSC");
    if (sVar3 == 0) {
      graf_mouse(ARROW,(void *)0x0);
      form_alert(1,"[3][Fatal Error !|SIMCITY.RSC|File Not Found][ Abort ]");
      state = GEM_INIT_ERR_RSC_LOAD;
    }
    else {
      gl_vdi_handle = graf_handle(&sStack_1c,&sStack_1c,&sStack_1c,&sStack_1c);
      for (i = 0; i < 10; i = i + 1) {
        *(undefined2 *)((long)work_in + (long)(i * 2)) = 1;
      }
      work_in[10] = 2;
      v_opnvwk(work_in,&gl_vdi_handle,gl_work_out);
      if (gl_vdi_handle == 0) {
        state = GEM_INIT_ERR_VDI;
      }
      else if ((gl_work_out[0] < 321) && (gl_work_out[1] < 201)) {
        vswr_mode(gl_vdi_handle,MD_XOR);
        vsl_color(gl_vdi_handle,COLOR_WHITE);
        g_screen_base = (long)xbios(Physbase);
        wind_get(0,WF_WORKXYWH,&g_desk_area.g_x,&g_desk_area.g_y,&g_desk_area.g_w,&g_desk_area.g_h);
        g_dialog_grow_rect.g_x = g_desk_area.g_w >> 1;
        g_dialog_grow_rect.g_y = g_desk_area.g_h >> 1;
        g_dialog_grow_rect.g_w = 10;
        g_dialog_grow_rect.g_h = 10;
        i = create_window(WIN_EDIT,0xfef,main_window_tree,g_main_win_title);
        if (i == 0) {
          graf_mouse(ARROW,(void *)0x0);
          sp = get_rsc_string(RSTR_NO_WINDOWS);
          form_alert(1,sp);
          state = GEM_INIT_ERR_EDIT_WIN;
        }
        else {
          i = create_window(WIN_MAPS,0xb,map_overview_tree,g_map_win_title);
          if (i == 0) {
            graf_mouse(ARROW,(void *)0x0);
            sp = get_rsc_string(RSTR_NO_WINDOWS);
            form_alert(1,sp);
            state = GEM_INIT_ERR_MAP_WIN;
          }
          else {
            i = create_window(WIN_GRAPHS,0xb,graph_window_tree,g_win2_title);
            if (i == 0) {
              graf_mouse(ARROW,(void *)0x0);
              sp = get_rsc_string(RSTR_NO_WINDOWS);
              form_alert(1,sp);
              state = GEM_INIT_ERR_GRAPH_WIN;
            }
            else {
              uVar4 = 0;
              uVar5 = 0;
              tree = get_tree(TREE_BUDGET);
              i = create_window(WIN_BUDGET,0,tree,(void *)CONCAT22(uVar4,uVar5));
              if (i == 0) {
                graf_mouse(ARROW,(void *)0x0);
                sp = get_rsc_string(RSTR_NO_WINDOWS);
                form_alert(1,sp);
                state = GEM_INIT_ERR_BUDGET_WIN;
              }
              else {
                g_menu_tree = get_tree(TREE_MENU);
                wind_set(0,WF_NEWDESK,&g_newdesk_object,0,0);
                graf_mouse(ARROW,(void *)0x0);
                wind_update(END_UPDATE);
                lVar1 = xbios(Keytbl,(char *)0xffffffff,(char *)0xffffffff,(char *)0xffffffff);
                g_key_caps_table = *(char **)(lVar1 + 8);
                for (i = 0; i < 12; i = i + 1) {
                  pvVar2 = get_rsc_image(*(RSC_IMAGE *)((long)rsc_image_id_table + (long)(i * 2)));
                  *(void **)((long)protection_image_table + (long)(i << 2)) = pvVar2;
                }
                state = GEM_INIT_OK;
              }
            }
          }
        }
      }
      else {
        graf_mouse(ARROW,(void *)0x0);
        sp = get_rsc_string(RSTR_LOWRES_ALERT);
        form_alert(1,sp);
        state = GEM_INIT_ERR_RESOLUTION;
      }
    }
  }
  return state;
}

void app_shutdown(APP_INIT_STATE state)

{
  switch(state) {
  case GEM_INIT_OK:
    wind_set(0,WF_NEWDESK,0,0,0,0);
    delete_window(WIN_BUDGET);
  case GEM_INIT_ERR_BUDGET_WIN:
    delete_window(WIN_GRAPHS);
  case GEM_INIT_ERR_GRAPH_WIN:
    delete_window(WIN_MAPS);
  case GEM_INIT_ERR_MAP_WIN:
    delete_window(WIN_EDIT);
  case GEM_INIT_ERR_EDIT_WIN:
  case GEM_INIT_ERR_RESOLUTION:
    v_clsvwk(gl_vdi_handle);
  case GEM_INIT_ERR_VDI:
    rsrc_free();
  case GEM_INIT_ERR_RSC_LOAD:
    wind_update(END_UPDATE);
    appl_exit();
    break;
  case 1:
  case 2:
    break;
  case GEM_INIT_ERR_APPL:
  }
  return;
}

void mainloop(void)

{
  uint uVar1;
  SCENARIO_ID SVar2;
  int iVar3;
  bool loop;
  
  loop = false;
  while (!loop) {
    uVar1 = run_title_screen();
    if (uVar1 == 1) {
      start_new_city(YES);
      loop = true;
    }
    else if (uVar1 == 2) {
      iVar3 = load_city(g_city_filename,SCENARIO_NONE);
      if (iVar3 != 0) {
        loop = true;
      }
    }
    else if (uVar1 == 3) {
      SVar2 = load_scenario();
      if (SVar2 != SCENARIO_NONE) {
        loop = true;
      }
    }
  }
  return;
}

void main_task(void)

{
  g_main_task_id = task_current_task_index();
  while (g_sim_task_id == -1) {
    task_yield(2);
  }
  do {
    g_return_to_title = NO;
    mainloop();
    win_event_loop();
  } while( true );
}

void main(void)

{
  APP_INIT_STATE state;
  
  state = gem_init();
  if (state == GEM_INIT_OK) {
    init_map_pointers();
    random_init();
    get_cwd(g_cwd_path);
    g_city_filename[0] = '\0';
    task_init();
    task_create(700,0,2,main_task);
    task_create(500,0,2,sim_task);
    task_create(500,0,2,refresh_window2_task);
    task_create(700,0,20,copy_protection_check_task);
    g_sim_task_id = -1;
    g_main_task_id = -1;
    task_scheduler();
  }
  app_shutdown(state);
  return;
}

/* sim_loop: main Simulate() loop. Runs sim_clock (0x7358c); each pass calls map_scan + sim_frame;
   quarterly (clock%4) sim_scan_quarter+FUN_362d4; monthly (clock%0x30) sim_scan_month. sim_yield
   keeps GEM responsive. sim_full_scan(0x7358a) triggers full rescan. */

void sim_task(void)

{
  SIM_SPEED SVar1;
  long lVar2;
  uint uVar3;
  long ticks;
  long ticks_00;
  
  if (g_is_pal == 0) {
    ticks = 0x43;
    ticks_00 = 0x26;
  }
  else {
    ticks = 0x38;
    ticks_00 = 0x20;
  }
  g_sim_task_id = task_current_task_index();
  while (g_main_task_id == -1) {
    task_yield(2);
  }
  uVar3 = 0x401;
LAB_00032828:
  do {
    do {
      do {
        do {
          uVar3 = uVar3 + 1;
          if (0x3ff < (int)uVar3) {
            uVar3 = 0;
          }
          if (sim_reinit_request != SIM_NONE) {
            sim_control();
            do_sim_init();
            uVar3 = 0;
          }
          sim_clock = sim_clock + 1;
          g_tax_fund = g_city_tax + g_tax_fund;
          if ((uVar3 & 1) == 0) {
            sim_frame();
            task_yield(0);
          }
        } while (sim_reinit_request != SIM_NONE);
        sim_reset_counters();
        task_yield(0);
        map_scan();
        task_yield(0);
      } while (sim_reinit_request != SIM_NONE);
      lVar2 = lrem(sim_clock,4);
      if (lVar2 == 0) {
        update_history_10yr();
        city_evaluation();
        task_yield(0);
      }
    } while (sim_reinit_request != SIM_NONE);
    lVar2 = lrem(sim_clock,0x30);
    if (lVar2 == 0) {
      update_history_120yr();
      task_yield(0);
    }
  } while (sim_reinit_request != SIM_NONE);
  lVar2 = lrem(sim_clock,0x30);
  if (lVar2 == 0) {
    if ((sim_reinit_request & (SIM_LOADCITY|SIM_NEWCITY)) != SIM_NONE) goto LAB_00032828;
    collect_tax();
    task_yield(0);
  }
  if (sim_reinit_request == SIM_NONE) {
    if ((int)uVar3 % 5 == 0) {
      decay_rate_of_growth();
      task_yield(0);
    }
    if (sim_reinit_request == SIM_NONE) {
      decay_traffic();
      task_yield(0);
      g_new_map_flags[4] = 1;
      g_new_map_flags[0] = 1;
      g_new_map_flags[2] = 1;
      g_new_map_flags[10] = 1;
      if (sim_reinit_request == SIM_NONE) {
        detect_city_problems();
        g_census_changed = 0;
        SVar1 = g_sim_speed & SIM_SPEED_FAST;
        if ((int)uVar3 % *(int *)((long)pop_density_scan_period + (long)(int)(SVar1 * 2)) == 0) {
          pop_density_scan();
          g_new_map_flags[1] = 1;
          g_census_changed = 1;
          task_yield(0);
        }
        if (sim_reinit_request == SIM_NONE) {
          if ((int)uVar3 % *(int *)((long)pollution_scan_period + (long)(int)(SVar1 * 2)) == 0) {
            pollution_landvalue_scan();
            task_yield(0);
          }
          if (sim_reinit_request == SIM_NONE) {
            if ((int)uVar3 % *(int *)((long)crime_scan_period + (long)(int)(SVar1 * 2)) == 0) {
              crime_scan();
              task_yield(0);
            }
            if (sim_reinit_request == SIM_NONE) {
              if ((int)uVar3 % *(int *)((long)growth_scan_period + (long)(int)(SVar1 * 2)) == 0) {
                growth_rate_scan();
                task_yield(0);
              }
              if (sim_reinit_request == SIM_NONE) {
                if ((int)uVar3 % *(int *)((long)police_scan_period + (long)(int)(SVar1 * 2)) == 0) {
                  smooth_police_effect();
                  task_yield(0);
                }
                if (sim_reinit_request == SIM_NONE) {
                  do_disasters();
                  if (sim_reinit_request == SIM_NONE) {
                    if (g_sim_speed == SIM_SPEED_PAUSE) {
                      while ((g_sim_speed == SIM_SPEED_PAUSE && (sim_reinit_request == SIM_NONE))) {
                        task_yield(10);
                      }
                    }
                    else if (g_sim_speed == SIM_SPEED_SLOW) {
                      task_yield(ticks);
                    }
                    else if (g_sim_speed == SIM_SPEED_AVERAGE) {
                      task_yield(ticks_00);
                    }
                    else if (g_sim_speed != SIM_SPEED_FAST) {
                      do {
                    /* WARNING: Do nothing block with infinite loop */
                      } while( true );
                    }
                  }
                }
              }
            }
          }
        }
      }
    }
  }
  goto LAB_00032828;
}

/* do_sim_init: full simulation re-initialization pass after new/load city. Runs every derived-state
   scan once - sim_frame (RCI), sim_reset_counters, map_scan, pop_density_scan,
   pollution_landvalue_scan, crime_scan, growth_rate_scan, smooth_police_effect - marks all 11
   g_new_map_flags dirty, then city_evaluation. Establishes a consistent derived state before
   real-time simulation resumes. */

void do_sim_init(void)

{
  int iVar1;
  
  sim_frame();
  sim_reset_counters();
  map_scan();
  pop_density_scan();
  pollution_landvalue_scan();
  g_census_changed = 1;
  crime_scan();
  growth_rate_scan();
  smooth_police_effect();
  for (iVar1 = 0; iVar1 < 0xb; iVar1 = iVar1 + 1) {
    *(undefined2 *)((long)g_new_map_flags + (long)(iVar1 * 2)) = 1;
  }
  total_pop_census = 1;
  city_evaluation();
  return;
}

/* sim_control: top of the per-tick simulation dispatch. clear_messages, then services
   sim_reinit_request flags: SIM_PAUSE (spin on task_yield until unpaused), SIM_NEWCITY ->
   sim_init_newcity, SIM_LOADCITY -> sim_init_loadcity. Returns the load result. */

short sim_control(void)

{
  short extraout_D0w;
  short sVar1;
  
  clear_messages();
  if ((sim_reinit_request & SIM_PAUSE) != SIM_NONE) {
    sim_reinit_request = sim_reinit_request & ~SIM_PAUSE;
    while (sim_reinit_request == SIM_NONE) {
      task_yield(1);
    }
  }
  if ((sim_reinit_request & SIM_NEWCITY) != SIM_NONE) {
    sim_init_newcity();
  }
  sVar1 = 0;
  if ((sim_reinit_request & SIM_LOADCITY) != SIM_NONE) {
    sim_init_loadcity();
    sVar1 = extraout_D0w;
  }
  return sVar1;
}

void init_power_scan(void)

{
  uint uVar1;
  int iVar2;
  TILE_TYPE *pTVar3;
  
  pTVar3 = (TILE_TYPE *)map_col_ptrs[0];
  for (uVar1 = 0; (int)uVar1 < 0x78; uVar1 = uVar1 + 1) {
    if ((uVar1 & 0x3f) == 0x3f) {
      task_yield(0);
    }
    for (iVar2 = 0; iVar2 < 100; iVar2 = iVar2 + 1) {
      if ((*pTVar3 & 0x400) != DIRT) {
        sim_x = uVar1;
        sim_y = iVar2;
        g_cur_tile_raw = *pTVar3;
        update_tile_power();
      }
      pTVar3 = pTVar3 + 1;
    }
  }
  return;
}

void decay_traffic(void)

{
  byte bVar1;
  char cVar2;
  uint uVar3;
  byte *pbVar4;
  
  pbVar4 = traffic_density_ptrs[0];
  for (uVar3 = 0; (int)uVar3 < 3000; uVar3 = uVar3 + 1) {
    if ((uVar3 & 0x7f) == 0x7f) {
      task_yield(0);
    }
    bVar1 = *pbVar4;
    if (bVar1 != 0) {
      if (bVar1 < 0x19) {
        *pbVar4 = 0;
      }
      else {
        if (bVar1 < 0xc9) {
          cVar2 = -0x18;
        }
        else {
          cVar2 = -0x22;
        }
        *pbVar4 = bVar1 + cVar2;
      }
    }
    pbVar4 = pbVar4 + 1;
  }
  return;
}

void decay_rate_of_growth(void)

{
  int iVar1;
  uint uVar2;
  short *local_8;
  
  local_8 = g_rate_of_growth;
  for (uVar2 = 0; (int)uVar2 < 0xc3; uVar2 = uVar2 + 1) {
    if ((uVar2 & 0x1f) == 0x1f) {
      task_yield(0);
    }
    iVar1 = *local_8;
    if (iVar1 < 1) {
      if ((iVar1 < 0) && (*local_8 = *local_8 + 1, iVar1 < -200)) {
        *local_8 = -200;
      }
    }
    else {
      *local_8 = *local_8 + -1;
      if (200 < iVar1) {
        *local_8 = 200;
      }
    }
    local_8 = local_8 + 1;
  }
  return;
}

void sim_init_newcity(void)

{
  sim_reinit_request = sim_reinit_request & ~SIM_NEWCITY;
  task_yield(0);
  init_funding_levels();
  memsetw(hist_res,0,240);
  memsetw(hist_com,0,240);
  memsetw(hist_ind,0,240);
  memsetw(hist_crime,0,0xf0);
  memsetw(hist_pollution,0,0xf0);
  memsetw(hist_money,0x80,0xf0);
  g_crime_ramp = 0;
  g_pollution_average = 0;
  total_pop_census = 0;
  g_res_valve = 0;
  g_com_valve = 0;
  g_ind_valve = 0;
  g_res_cap = NO;
  g_com_cap = NO;
  g_ind_cap = NO;
  gfloat_ext_market = -0x3fffffbd;
  g_disaster_event = SCENARIO_NONE;
  g_scenario_active = SCENARIO_NONE;
  power_stack_num = 0;
  pop_density_scan();
  g_census_changed = 1;
  return;
}

void sim_init_loadcity(void)

{
  long lVar1;
  long b;
  
  sim_reinit_request = sim_reinit_request & ~SIM_LOADCITY;
  task_yield(0);
  gfloat_ext_market = (long)fp_itof((long)misc_state.ext_market);
  res_pop = misc_state.total_pop;
  com_pop = misc_state.res_pop;
  ind_pop = misc_state.comind_pop;
  g_res_valve = misc_state.res_valve;
  g_com_valve = misc_state.com_valve;
  g_ind_valve = misc_state.ind_valve;
  g_crime_ramp = misc_state.crime_ramp;
  g_pollution_average = misc_state.pollution_ramp;
  g_landvalue_average = misc_state.landvalue_avg;
  g_crime_average = misc_state.crime_avg;
  g_pollution_average = misc_state.pollution_avg;
  g_game_level = misc_state.game_level;
  if (sim_clock < 0) {
    sim_clock = 0;
  }
  if ((float)gfloat_ext_market == 0.0) {
    gfloat_ext_market = -0x7fffffbd;
  }
  if ((2 < misc_state.game_level) || (misc_state.game_level < 0)) {
    g_game_level = 0;
  }
  init_funding_levels();
  city_class = misc_state.city_class;
  city_score = misc_state.city_score;
  if ((5 < misc_state.city_class) || (misc_state.city_class < 0)) {
    city_class = 0;
  }
  if ((999 < misc_state.city_score) || (misc_state.city_score < 1)) {
    city_score = 500;
  }
  g_res_cap = NO;
  g_com_cap = NO;
  g_ind_cap = NO;
  b = 7;
  lVar1 = lrem(sim_clock,0x30);
  lVar1 = lmul(lVar1,b);
  g_tax_fund = (short)lVar1;
  memsetw(g_power_map,-1,800);
  init_power_scan();
  init_scenario();
  road_effect = 0x20;
  fire_effect = 1000;
  police_effect = 1000;
  return;
}

void init_funding_levels(void)

{
  eval_init();
  road_effect = 0x20;
  police_effect = 1000;
  fire_effect = 1000;
  budget_pending = 0;
  census_busy = 0;
  g_tax_fund = 0;
  if ((2 < g_game_level) || (g_game_level < 0)) {
    g_game_level = 0;
  }
  return;
}

void init_scenario(void)

{
  if (8 < (int)g_scenario_id) {
    g_scenario_id = SCENARIO_NONE;
  }
  if (g_scenario_id == SCENARIO_NONE) {
    g_scenario_active = SCENARIO_NONE;
  }
  else {
    g_disaster_wait = *(short *)((long)scenario_disaster_wait + (long)(int)(g_scenario_id * 2));
    g_scenario_active = g_scenario_id;
    g_score_wait = *(short *)((long)scenario_score_wait + (long)(int)(g_scenario_id * 2));
  }
  g_disaster_event = g_scenario_active;
  return;
}

void pack_misc_state(void)

{
  long lVar1;
  
  lVar1 = fp_ftoi((float)gfloat_ext_market);
  misc_state.ext_market = (short)lVar1;
  misc_state.total_pop = res_pop;
  misc_state.res_pop = com_pop;
  misc_state.comind_pop = ind_pop;
  misc_state.res_valve = g_res_valve;
  misc_state.com_valve = g_com_valve;
  misc_state.ind_valve = g_ind_valve;
  misc_state.crime_ramp = g_crime_ramp;
  misc_state.pollution_ramp = g_pollution_average;
  misc_state.landvalue_avg = g_landvalue_average;
  misc_state.crime_avg = g_crime_average;
  misc_state.pollution_avg = g_pollution_average;
  misc_state.game_level = g_game_level;
  misc_state.city_class = city_class;
  misc_state.city_score = city_score;
  return;
}

/* sim_frame: major per-tick pass. Computes RCI demand valves in FFP floating point from
   population/history (hist_res/com/ind, DAT_7464c/e), + census. Uses fp_* library. */

void sim_frame(void)

{
  float fVar1;
  float fVar2;
  float fVar3;
  long lVar4;
  float fVar5;
  int iVar6;
  char cVar7;
  bool bVar8;
  char cVar9;
  float fVar10;
  float local_38;
  float local_28;
  float local_24;
  float local_20;
  float local_1c;
  float local_14;
  float local_8;
  
  census_busy = 1;
  pack_misc_state();
  census_busy = 0;
  fVar1 = fp_itof((long)(res_pop >> 3));
  g_prev_total_pop = total_pop_census;
  fVar2 = fp_itof((long)ind_pop);
  fVar3 = fp_itof((long)com_pop);
  fVar3 = fp_add(fVar1,fVar3);
  fVar2 = fp_add(fVar3,fVar2);
  lVar4 = fp_ftoi(fVar2);
  total_pop_census = (short)lVar4;
  if (fVar1 == 0.0) {
    local_8 = -9.10844e-44;
  }
  else {
    fVar2 = fVar1;
    fVar3 = fp_itof((long)(hist_ind[1] + hist_com[1]));
    local_8 = fp_div(fVar3,fVar2);
  }
  fVar2 = fp_sub(local_8,-9.10844e-44);
  fVar2 = fp_mul(fVar1,fVar2);
  fVar3 = fp_mul(fVar1,-2.331468e-17);
  fVar2 = fp_add(fVar1,fVar2);
  fVar2 = fp_add(fVar2,fVar3);
  fVar3 = fp_itof((long)(hist_ind[1] + hist_com[1]));
  if (fVar3 == 0.0) {
    local_14 = -9.10844e-44;
  }
  else {
    fVar5 = fp_itof((long)hist_res[1]);
    local_14 = fp_div(fVar5,fVar3);
  }
  cVar7 = (long)local_14 < 0;
  bVar8 = local_14 == 0.0;
  cVar9 = '\0';
  fp_cmp(local_14,-7.993586e-16);
  if (!bVar8 && cVar9 == cVar7) {
    local_14 = -7.993586e-16;
  }
  cVar7 = (long)local_14 < 0;
  cVar9 = '\0';
  fp_cmp(local_14,0.0);
  if (cVar9 != cVar7) {
    local_14 = 0.0;
  }
  for (iVar6 = 0; iVar6 < 2; iVar6 = iVar6 + 1) {
    fp_itof((long)(*(int *)((long)hist_ind + (long)(iVar6 * 2)) +
                  *(int *)((long)hist_com + (long)(iVar6 * 2)) +
                  *(int *)((long)hist_res + (long)(iVar6 * 2))));
  }
  fVar10 = -1.9807214e+27;
  fVar3 = fp_itof((long)ind_pop);
  fVar5 = fp_itof((long)com_pop);
  fVar5 = fp_add(fVar1,fVar5);
  fVar3 = fp_add(fVar5,fVar3);
  fVar3 = fp_div(fVar3,fVar10);
  local_20 = fp_mul(fVar3,local_14);
  local_28 = -9.10844e-44;
  if (g_game_level == 0) {
    local_28 = -1.5882132e-23;
  }
  else if (g_game_level == 1) {
    local_28 = -3.155471e-31;
  }
  else if (g_game_level == 2) {
    local_28 = -5.848661e+35;
  }
  fVar3 = fp_itof((long)ind_pop);
  fVar3 = fp_mul(fVar3,local_14);
  local_38 = fp_mul(fVar3,local_28);
  cVar7 = (long)local_38 < 0;
  cVar9 = '\0';
  fp_cmp(local_38,-1.0842108e-19);
  if (cVar9 != cVar7) {
    local_38 = -1.0842108e-19;
  }
  if (fVar1 == 0.0) {
    local_1c = -7.993586e-16;
  }
  else {
    local_1c = fp_div(fVar2,fVar1);
  }
  if (com_pop != 0) {
    fVar1 = fp_itof((long)com_pop);
    local_20 = fp_div(local_20,fVar1);
  }
  if (ind_pop == 0) {
    local_24 = local_38;
  }
  else {
    fVar1 = fp_itof((long)ind_pop);
    local_24 = fp_div(local_38,fVar1);
  }
  cVar7 = (long)local_1c < 0;
  bVar8 = local_1c == 0.0;
  cVar9 = '\0';
  fp_cmp(local_1c,-9.24857e-44);
  if (!bVar8 && cVar9 == cVar7) {
    local_1c = -9.24857e-44;
  }
  cVar7 = (long)local_20 < 0;
  bVar8 = local_20 == 0.0;
  cVar9 = '\0';
  fp_cmp(local_20,-9.24857e-44);
  if (!bVar8 && cVar9 == cVar7) {
    local_20 = -9.24857e-44;
  }
  cVar7 = (long)local_24 < 0;
  bVar8 = local_24 == 0.0;
  cVar9 = '\0';
  fp_cmp(local_24,-9.24857e-44);
  if (!bVar8 && cVar9 == cVar7) {
    local_24 = -9.24857e-44;
  }
  iVar6 = g_game_level + g_city_tax;
  if (0x14 < iVar6) {
    iVar6 = 0x14;
  }
  fVar1 = fp_itof((long)*(int *)((long)tax_demand_table + (long)(iVar6 * 2)));
  fVar3 = -1.0339849e-25;
  fVar2 = fp_sub(local_1c,-9.10844e-44);
  fVar2 = fp_mul(fVar2,fVar3);
  fVar1 = fp_add(fVar2,fVar1);
  fVar2 = fp_itof((long)*(int *)((long)tax_demand_table + (long)(iVar6 * 2)));
  fVar5 = -1.0339849e-25;
  fVar3 = fp_sub(local_20,-9.10844e-44);
  fVar3 = fp_mul(fVar3,fVar5);
  fVar2 = fp_add(fVar3,fVar2);
  fVar3 = fp_itof((long)*(int *)((long)tax_demand_table + (long)(iVar6 * 2)));
  fVar10 = -1.0339849e-25;
  fVar5 = fp_sub(local_24,-9.10844e-44);
  fVar5 = fp_mul(fVar5,fVar10);
  fVar3 = fp_add(fVar5,fVar3);
  cVar7 = (long)fVar1 < 0;
  bVar8 = fVar1 == 0.0;
  cVar9 = '\0';
  fp_cmp(fVar1,0.0);
  if (!bVar8 && cVar9 == cVar7) {
    fVar10 = -1.6615499e+35;
    fVar5 = fp_itof((long)g_res_valve);
    cVar7 = (long)fVar5 < 0;
    cVar9 = '\0';
    fp_cmp(fVar5,fVar10);
    if (cVar9 != cVar7) {
      lVar4 = fp_ftoi(fVar1);
      g_res_valve = (int)lVar4 + g_res_valve;
    }
  }
  cVar7 = (long)fVar1 < 0;
  cVar9 = '\0';
  fp_cmp(fVar1,0.0);
  if (cVar9 != cVar7) {
    fVar10 = -1.6615752e+35;
    fVar5 = fp_itof((long)g_res_valve);
    cVar7 = (long)fVar5 < 0;
    bVar8 = fVar5 == 0.0;
    cVar9 = '\0';
    fp_cmp(fVar5,fVar10);
    if (!bVar8 && cVar9 == cVar7) {
      lVar4 = fp_ftoi(fVar1);
      g_res_valve = (int)lVar4 + g_res_valve;
    }
  }
  cVar7 = (long)fVar2 < 0;
  bVar8 = fVar2 == 0.0;
  cVar9 = '\0';
  fp_cmp(fVar2,0.0);
  if (!bVar8 && cVar9 == cVar7) {
    fVar5 = -0.003906285;
    fVar1 = fp_itof((long)g_com_valve);
    cVar7 = (long)fVar1 < 0;
    cVar9 = '\0';
    fp_cmp(fVar1,fVar5);
    if (cVar9 != cVar7) {
      lVar4 = fp_ftoi(fVar2);
      g_com_valve = (int)lVar4 + g_com_valve;
    }
  }
  cVar7 = (long)fVar2 < 0;
  cVar9 = '\0';
  fp_cmp(fVar2,0.0);
  if (cVar9 != cVar7) {
    fVar5 = -0.0039063445;
    fVar1 = fp_itof((long)g_com_valve);
    cVar7 = (long)fVar1 < 0;
    bVar8 = fVar1 == 0.0;
    cVar9 = '\0';
    fp_cmp(fVar1,fVar5);
    if (!bVar8 && cVar9 == cVar7) {
      lVar4 = fp_ftoi(fVar2);
      g_com_valve = (int)lVar4 + g_com_valve;
    }
  }
  cVar7 = (long)fVar3 < 0;
  bVar8 = fVar3 == 0.0;
  cVar9 = '\0';
  fp_cmp(fVar3,0.0);
  if (!bVar8 && cVar9 == cVar7) {
    fVar2 = -0.003906285;
    fVar1 = fp_itof((long)g_ind_valve);
    cVar7 = (long)fVar1 < 0;
    cVar9 = '\0';
    fp_cmp(fVar1,fVar2);
    if (cVar9 != cVar7) {
      lVar4 = fp_ftoi(fVar3);
      g_ind_valve = (int)lVar4 + g_ind_valve;
    }
  }
  cVar7 = (long)fVar3 < 0;
  cVar9 = '\0';
  fp_cmp(fVar3,0.0);
  if (cVar9 != cVar7) {
    fVar2 = -0.0039063445;
    fVar1 = fp_itof((long)g_ind_valve);
    cVar7 = (long)fVar1 < 0;
    bVar8 = fVar1 == 0.0;
    cVar9 = '\0';
    fp_cmp(fVar1,fVar2);
    if (!bVar8 && cVar9 == cVar7) {
      lVar4 = fp_ftoi(fVar3);
      g_ind_valve = (int)lVar4 + g_ind_valve;
    }
  }
  fVar2 = -1.6615499e+35;
  fVar1 = fp_itof((long)g_res_valve);
  cVar7 = (long)fVar1 < 0;
  bVar8 = fVar1 == 0.0;
  cVar9 = '\0';
  fp_cmp(fVar1,fVar2);
  if (!bVar8 && cVar9 == cVar7) {
    g_res_valve = 2000;
  }
  fVar2 = -1.6615752e+35;
  fVar1 = fp_itof((long)g_res_valve);
  cVar7 = (long)fVar1 < 0;
  cVar9 = '\0';
  fp_cmp(fVar1,fVar2);
  if (cVar9 != cVar7) {
    g_res_valve = -2000;
  }
  fVar2 = -0.003906285;
  fVar1 = fp_itof((long)g_com_valve);
  cVar7 = (long)fVar1 < 0;
  bVar8 = fVar1 == 0.0;
  cVar9 = '\0';
  fp_cmp(fVar1,fVar2);
  if (!bVar8 && cVar9 == cVar7) {
    g_com_valve = 0x5dc;
  }
  fVar2 = -0.0039063445;
  fVar1 = fp_itof((long)g_com_valve);
  cVar7 = (long)fVar1 < 0;
  cVar9 = '\0';
  fp_cmp(fVar1,fVar2);
  if (cVar9 != cVar7) {
    g_com_valve = -0x5dc;
  }
  fVar2 = -0.003906285;
  fVar1 = fp_itof((long)g_ind_valve);
  cVar7 = (long)fVar1 < 0;
  bVar8 = fVar1 == 0.0;
  cVar9 = '\0';
  fp_cmp(fVar1,fVar2);
  if (!bVar8 && cVar9 == cVar7) {
    g_ind_valve = 0x5dc;
  }
  fVar2 = -0.0039063445;
  fVar1 = fp_itof((long)g_ind_valve);
  cVar7 = (long)fVar1 < 0;
  cVar9 = '\0';
  fp_cmp(fVar1,fVar2);
  if (cVar9 != cVar7) {
    g_ind_valve = -0x5dc;
  }
  if (g_res_cap != NO) {
    fVar2 = 0.0;
    fVar1 = fp_itof((long)g_res_valve);
    cVar7 = (long)fVar1 < 0;
    bVar8 = fVar1 == 0.0;
    cVar9 = '\0';
    fp_cmp(fVar1,fVar2);
    if (!bVar8 && cVar9 == cVar7) {
      g_res_valve = 0;
    }
  }
  if (g_com_cap != NO) {
    fVar2 = 0.0;
    fVar1 = fp_itof((long)g_com_valve);
    cVar7 = (long)fVar1 < 0;
    bVar8 = fVar1 == 0.0;
    cVar9 = '\0';
    fp_cmp(fVar1,fVar2);
    if (!bVar8 && cVar9 == cVar7) {
      g_com_valve = 0;
    }
  }
  if (g_ind_cap != NO) {
    fVar2 = 0.0;
    fVar1 = fp_itof((long)g_ind_valve);
    cVar7 = (long)fVar1 < 0;
    bVar8 = fVar1 == 0.0;
    cVar9 = '\0';
    fp_cmp(fVar1,fVar2);
    if (!bVar8 && cVar9 == cVar7) {
      g_ind_valve = 0;
    }
  }
  g_rci_valves_changed = 1;
  return;
}

void sim_reset_counters(void)

{
  g_powered_zone_count = 0;
  g_unpowered_zone_count = 0;
  fire_count = 0;
  road_total = 0;
  rail_total = 0;
  res_pop = 0;
  com_pop = 0;
  ind_pop = 0;
  res_zone_count = 0;
  com_zone_count = 0;
  ind_zone_count = 0;
  church_count = 0;
  hospital_count = 0;
  police_station_count = 0;
  fire_station_count = 0;
  stadium_count = 0;
  coal_plant_count = 0;
  nuclear_plant_count = 0;
  seaport_count = 0;
  airport_count = 0;
  census_busy = 0;
  power_stack_num = 0;
  task_yield(0);
  memsetw(g_fire_map,0,0xc3);
  memsetw(g_police_map,0,0xc3);
  return;
}

void update_history_10yr(void)

{
  int *piVar1;
  int iVar2;
  
  g_hist_res_10yr_max = 0;
  g_hist_com_10yr_max = 0;
  g_hist_ind_10yr_max = 0;
  for (iVar2 = 0x76; -1 < iVar2; iVar2 = iVar2 + -1) {
    piVar1 = (int *)((long)hist_res + (long)((iVar2 + 1) * 2));
    *piVar1 = *(int *)((long)hist_res + (long)(iVar2 * 2));
    if (g_hist_res_10yr_max < *piVar1) {
      g_hist_res_10yr_max = *(short *)((long)hist_res + (long)(iVar2 * 2));
    }
    piVar1 = (int *)((long)hist_com + (long)((iVar2 + 1) * 2));
    *piVar1 = *(int *)((long)hist_com + (long)(iVar2 * 2));
    if (g_hist_com_10yr_max < *piVar1) {
      g_hist_com_10yr_max = *(short *)((long)hist_com + (long)(iVar2 * 2));
    }
    piVar1 = (int *)((long)hist_ind + (long)((iVar2 + 1) * 2));
    *piVar1 = *(int *)((long)hist_ind + (long)(iVar2 * 2));
    if (g_hist_ind_10yr_max < *piVar1) {
      g_hist_ind_10yr_max = *(short *)((long)hist_ind + (long)(iVar2 * 2));
    }
    *(undefined2 *)((long)hist_crime + (long)((iVar2 + 1) * 2)) =
         *(undefined2 *)((long)hist_crime + (long)(iVar2 * 2));
    *(undefined2 *)((long)hist_pollution + (long)((iVar2 + 1) * 2)) =
         *(undefined2 *)((long)hist_pollution + (long)(iVar2 * 2));
    *(undefined2 *)((long)hist_money + (long)((iVar2 + 1) * 2)) =
         *(undefined2 *)((long)hist_money + (long)(iVar2 * 2));
  }
  g_hist_10yr_max = g_hist_res_10yr_max;
  if (g_hist_res_10yr_max < g_hist_com_10yr_max) {
    g_hist_10yr_max = g_hist_com_10yr_max;
  }
  if (g_hist_10yr_max < g_hist_ind_10yr_max) {
    g_hist_10yr_max = g_hist_ind_10yr_max;
  }
  hist_res[0] = res_pop >> 3;
  hist_com[0] = com_pop;
  hist_ind[0] = ind_pop;
  hist_crime[0] = (g_crime_average - g_crime_ramp >> 2) + g_crime_ramp;
  g_crime_ramp = hist_crime[0];
  hist_pollution[0] = (g_pollution_average - g_pollution_average >> 2) + g_pollution_average;
  g_pollution_average = hist_pollution[0];
  hist_money[0] = g_cash_flow / 0x14 + 0x80;
  if (hist_money[0] < 0) {
    hist_money[0] = 0;
  }
  if (0xff < hist_money[0]) {
    hist_money[0] = 0xff;
  }
  if (0xff < hist_crime[0]) {
    hist_crime[0] = 0xff;
  }
  if (0xff < hist_pollution[0]) {
    hist_pollution[0] = 0xff;
  }
  g_census_changed = 1;
  census_busy = 0;
  iVar2 = res_pop >> 8;
  if (church_count < iVar2) {
    g_need_church = 1;
  }
  if (iVar2 < church_count) {
    g_need_church = -1;
  }
  if (church_count == iVar2) {
    g_need_church = 0;
  }
  if (hospital_count < iVar2) {
    g_need_hospital = 1;
  }
  if (iVar2 < hospital_count) {
    g_need_hospital = -1;
  }
  if (hospital_count == iVar2) {
    g_need_hospital = 0;
  }
  return;
}

void update_history_120yr(void)

{
  int *piVar1;
  int iVar2;
  
  g_res_hist_max_120yr = 0;
  g_com_hist_max_120yr = 0;
  g_ind_hist_max_120yr = 0;
  for (iVar2 = 0xee; 0x77 < iVar2; iVar2 = iVar2 + -1) {
    piVar1 = (int *)((long)hist_res + (long)((iVar2 + 1) * 2));
    *piVar1 = *(int *)((long)hist_res + (long)(iVar2 * 2));
    if (g_res_hist_max_120yr < *piVar1) {
      g_res_hist_max_120yr = *(short *)((long)hist_res + (long)(iVar2 * 2));
    }
    piVar1 = (int *)((long)hist_com + (long)((iVar2 + 1) * 2));
    *piVar1 = *(int *)((long)hist_com + (long)(iVar2 * 2));
    if (g_com_hist_max_120yr < *piVar1) {
      g_com_hist_max_120yr = *(short *)((long)hist_com + (long)(iVar2 * 2));
    }
    piVar1 = (int *)((long)hist_ind + (long)((iVar2 + 1) * 2));
    *piVar1 = *(int *)((long)hist_ind + (long)(iVar2 * 2));
    if (g_ind_hist_max_120yr < *piVar1) {
      g_ind_hist_max_120yr = *(short *)((long)hist_ind + (long)(iVar2 * 2));
    }
    *(undefined2 *)((long)hist_crime + (long)((iVar2 + 1) * 2)) =
         *(undefined2 *)((long)hist_crime + (long)(iVar2 * 2));
    *(undefined2 *)((long)hist_pollution + (long)((iVar2 + 1) * 2)) =
         *(undefined2 *)((long)hist_pollution + (long)(iVar2 * 2));
    *(undefined2 *)((long)hist_money + (long)((iVar2 + 1) * 2)) =
         *(undefined2 *)((long)hist_money + (long)(iVar2 * 2));
  }
  g_hist_max_120yr = g_res_hist_max_120yr;
  if (g_res_hist_max_120yr < g_com_hist_max_120yr) {
    g_hist_max_120yr = g_com_hist_max_120yr;
  }
  if (g_hist_max_120yr < g_ind_hist_max_120yr) {
    g_hist_max_120yr = g_ind_hist_max_120yr;
  }
  hist_res[0x78] = res_pop >> 3;
  hist_com[0x78] = com_pop;
  hist_ind[0x78] = ind_pop;
  hist_crime[0x78] = hist_crime[0];
  hist_pollution[0x78] = hist_pollution[0];
  hist_money[0x78] = hist_money[0];
  g_census_changed = 1;
  census_busy = 0;
  return;
}

/* collect_tax (Micropolis collectTax): yearly tax + funding settlement (skipped during
   load/new-city via sim_reinit_request, deferred while budget_pending). Department costs:
   police/fire = station_count*100, road = (road_total + rail_total*2) *
   road_cost_levels[g_game_level]. Tax income (FFP) = total_pop_census * g_landvalue_average /120 *
   taxrate * tax_income_levels[g_game_level]. Updates g_tax_fund, g_cash_flow, g_total_funds. */

ulong collect_tax(void)

{
  undefined4 in_D0;
  int iVar6;
  float fVar1;
  float fVar2;
  long lVar3;
  long lVar4;
  ulong uVar5;
  long b;
  float fVar7;
  
  uVar5 = CONCAT22((int)((ulong)in_D0 >> 0x10),sim_reinit_request) & 0xffff000c;
  if ((sim_reinit_request & (SIM_LOADCITY|SIM_NEWCITY)) == SIM_NONE) {
    g_cash_flow = 0;
    if (budget_pending == 0) {
      iVar6 = g_tax_fund / 0x30;
      g_tax_fund = 0;
      police_fund_cost = lmul((long)police_station_count,100);
      fire_fund_cost = lmul((long)fire_station_count,100);
      fVar2 = *(float *)((long)road_cost_levels + (long)(g_game_level << 2));
      fVar1 = fp_itof((long)(road_total + rail_total * 2));
      fVar2 = fp_mul(fVar1,fVar2);
      road_fund_cost = fp_ftoi(fVar2);
      fVar2 = *(float *)((long)tax_income_levels + (long)(g_game_level << 2));
      lVar3 = (long)iVar6;
      b = 0x78;
      lVar4 = lmul((long)total_pop_census,(long)g_landvalue_average);
      lVar4 = ldiv(lVar4,b);
      lVar3 = lmul(lVar4,lVar3);
      fVar1 = fp_itof(lVar3);
      fVar2 = fp_mul(fVar1,fVar2);
      uVar5 = fp_ftoi(fVar2);
      g_tax_fund = uVar5;
      if (total_pop_census == 0) {
        police_effect = 1000;
        fire_effect = 1000;
        road_effect = 0x20;
      }
      else {
        budget_pending = 1;
        while ((budget_pending != 0 && (sim_reinit_request == SIM_NONE))) {
          task_yield(10);
        }
        uVar5 = road_fund_cost + fire_fund_cost + police_fund_cost;
        g_cash_flow = (int)g_tax_fund - (int)uVar5;
        if (road_fund_cost == 0) {
          road_effect = 0x20;
        }
        else {
          fVar7 = -1.5046453e-36;
          fVar2 = fp_itof(road_fund_cost);
          fVar1 = fp_itof(g_road_fund_spent);
          fVar2 = fp_div(fVar1,fVar2);
          fVar2 = fp_mul(fVar2,fVar7);
          uVar5 = fp_ftoi(fVar2);
          road_effect = (short)uVar5;
        }
        if (police_fund_cost == 0) {
          police_effect = 1000;
        }
        else {
          fVar7 = -1.6615497e+35;
          fVar2 = fp_itof(police_fund_cost);
          fVar1 = fp_itof(g_police_fund_spent);
          fVar2 = fp_div(fVar1,fVar2);
          fVar2 = fp_mul(fVar2,fVar7);
          uVar5 = fp_ftoi(fVar2);
          police_effect = (short)uVar5;
        }
        if (fire_fund_cost == 0) {
          fire_effect = 1000;
        }
        else {
          fVar7 = -1.6615497e+35;
          fVar2 = fp_itof(fire_fund_cost);
          fVar1 = fp_itof(g_fire_fund_spent);
          fVar2 = fp_div(fVar1,fVar2);
          fVar2 = fp_mul(fVar2,fVar7);
          uVar5 = fp_ftoi(fVar2);
          fire_effect = (short)uVar5;
        }
      }
    }
  }
  else {
    budget_pending = 0;
  }
  return uVar5;
}

/* map_scan (Micropolis MapScan): per-tick full 120x100 tile sweep. For each non-DIRT tile: set
   sim_x/sim_y, update power bit via check_power (set/clear TILE_POWERED 0x8000 on conductive
   tiles), then dispatch by cur_tile = tile & TILE_TYPEMASK: special tiles -> do_flood / do_rad_tile
   / do_fire (1-in-4, bumps fire_count); bridge range -> do_road; rail range -> do_rail; zones ->
   process_map_tile; animates tree tiles via Rand. task_yield() every 32 columns (cooperative
   multitasking). Maintains g_total_zone_count / g_powered_zone_count. */

void map_scan(void)

{
  TILE_TYPE TVar1;
  uint uVar2;
  short sVar3;
  undefined4 unaff_D3;
  uint uVar4;
  int iVar5;
  TILE_TYPE *pTVar6;
  
  g_total_zone_count = 0;
  g_powered_zone_count = 0;
  pTVar6 = (TILE_TYPE *)map_col_ptrs[0];
  for (uVar4 = 0; (int)uVar4 < 0x78; uVar4 = uVar4 + 1) {
    if ((uVar4 & 0x1f) == 0x1f) {
      task_yield(0);
    }
    for (iVar5 = 0; iVar5 < 100; iVar5 = iVar5 + 1) {
      TVar1 = *pTVar6;
      g_cur_tile_raw = TVar1;
      if (TVar1 != DIRT) {
        sim_x = uVar4;
        sim_y = iVar5;
        if ((TVar1 & 0x4000) != DIRT) {
          uVar2 = check_power();
          if (uVar2 == 0) {
            *pTVar6 = TVar1 & 0x7fff;
          }
          else {
            *pTVar6 = TVar1 | 0x8000;
          }
        }
        cur_tile = TVar1 & 0x3ff;
        if (LASTRUBBLE < cur_tile) {
          if (cur_tile < HBRIDGE) {
            if (cur_tile < FIRE) {
              if (cur_tile < RADIOACTIVE) {
                do_flood();
              }
              else {
                do_rad_tile();
              }
            }
            else {
              fire_count = fire_count + 1;
              uVar2 = srand((short)((ulong)unaff_D3 >> 0x10));
              if ((uVar2 & 3) == 0) {
                do_fire();
              }
            }
          }
          else if ((cur_tile < HBRIDGE) || (0xcf < cur_tile)) {
            if ((TVar1 & 0x400) == DIRT) {
              if ((cur_tile < HRAIL) || (0xef < cur_tile)) {
                if ((0x35b < cur_tile) && (cur_tile < (RADAR0|LASTTREE))) {
                  sVar3 = Rand(3);
                  *pTVar6 = sVar3 + 0x102c;
                }
              }
              else {
                do_rail();
              }
            }
            else {
              process_map_tile();
            }
          }
          else {
            do_road();
          }
        }
      }
      pTVar6 = pTVar6 + 1;
    }
  }
  return;
}

void do_rail(void)

{
  uint uVar1;
  short sVar2;
  short in_stack_00000000;
  
  rail_total = rail_total + 1;
  if (g_sprite_frame[1] == 0) {
    generate_train(sim_x,sim_y);
  }
  if (road_effect < 0x1e) {
    uVar1 = srand(in_stack_00000000);
    if (((uVar1 & 0x1ff) == 0) && ((g_cur_tile_raw & 0x4000) == DIRT)) {
      uVar1 = srand(in_stack_00000000);
      if (road_effect < (int)(uVar1 & 0x1f)) {
        if ((int)cur_tile < 0xe2) {
          *(undefined2 *)(*(long *)((long)map_col_ptrs + (long)(sim_x << 2)) + (long)(sim_y * 2)) =
               2;
        }
        else {
          sVar2 = Rand(3);
          *(short *)(*(long *)((long)map_col_ptrs + (long)(sim_x << 2)) + (long)(sim_y * 2)) =
               sVar2 + 0x102c;
        }
      }
    }
  }
  return;
}

void do_rad_tile(void)

{
  short sVar1;
  
  sVar1 = Rand(4000);
  if (sVar1 == 0) {
    *(undefined2 *)(*(long *)((long)map_col_ptrs + (long)(sim_x << 2)) + (long)(sim_y * 2)) = 0;
  }
  return;
}

long move_sim_pos(int dir)

{
  uint uVar1;
  undefined4 in_D0;
  long lVar2;
  
  uVar1 = (uint)((ulong)in_D0 >> 0x10);
  if (dir == 0) {
    sim_y = sim_y + -1;
    if (sim_y < 0) {
      sim_y = 0;
      lVar2 = (ulong)uVar1 << 0x10;
    }
    else {
      lVar2 = 1;
    }
  }
  else if (dir == 1) {
    sim_x = sim_x + 1;
    if (sim_x < 0x78) {
      lVar2 = 1;
    }
    else {
      sim_x = 0x77;
      lVar2 = (ulong)uVar1 << 0x10;
    }
  }
  else if (dir == 2) {
    sim_y = sim_y + 1;
    if (sim_y < 100) {
      lVar2 = 1;
    }
    else {
      sim_y = 99;
      lVar2 = (ulong)uVar1 << 0x10;
    }
  }
  else if (dir == 3) {
    sim_x = sim_x + -1;
    if (sim_x < 0) {
      sim_x = 0;
      lVar2 = (ulong)uVar1 << 0x10;
    }
    else {
      lVar2 = 1;
    }
  }
  else if (dir == 4) {
    lVar2 = 1;
  }
  else {
    lVar2 = (ulong)uVar1 << 0x10;
  }
  return lVar2;
}

void do_disasters(void)

{
  int iVar1;
  short sVar2;
  DISASTER_REQ disaster;
  
  if (3 < g_quake_key_count) {
    make_earthquake();
    g_quake_key_count = 0;
  }
  if (g_flood_timer != 0) {
    g_flood_timer = g_flood_timer + -1;
  }
  if (g_disaster_event != SCENARIO_NONE) {
    do_scenario_disaster();
  }
  disaster = disaster_request;
  if ((g_disasters_disabled == NO) || (protect_failed_flag == PROTECT_FAILED)) {
    if (disaster_request == 0) {
      sVar2 = g_game_level;
      if (2 < g_game_level) {
        sVar2 = 0;
      }
      sVar2 = Rand(*(short *)((long)disaster_chance_table + (long)(sVar2 * 2)));
      if ((sVar2 == 0) || (protect_failed_flag == PROTECT_FAILED)) {
        sVar2 = Rand(0x3f);
        iVar1 = sVar2 >> 3;
        if ((iVar1 == 0) || (iVar1 == 1)) {
          make_fire();
        }
        else if ((iVar1 == 2) || (iVar1 == 3)) {
          make_flood();
        }
        else {
          if (iVar1 != 4) {
            if (iVar1 == 5) {
              make_tornado();
              return;
            }
            if (iVar1 == 6) {
              make_earthquake();
              return;
            }
            if (iVar1 != 7) {
              return;
            }
          }
          if (0x50 < g_pollution_average) {
            spawn_monster();
          }
        }
      }
    }
    else {
      if ((disaster_request & DISASTER_FIRE) != 0) {
        start_fire();
      }
      if ((disaster & DISASTER_FLOOD) != 0) {
        make_flood();
      }
      if ((disaster & DISASTER_AIR_CRASH) != 0) {
        make_air_crash();
      }
      if ((disaster & DISASTER_TORNADO) != 0) {
        make_tornado();
      }
      if ((disaster & DISASTER_EARTHQUAKE) != 0) {
        make_earthquake();
      }
      if ((disaster & DISASTER_MONSTER) != 0) {
        spawn_monster();
      }
      disaster_request = 0;
    }
  }
  else {
    disaster_request = 0;
  }
  return;
}

/* do_scenario_disaster: fires the loaded scenario's scripted disaster when its countdown
   (g_disaster_event / scenario timer) elapses - e.g. Boston nuclear meltdown, Rio flood, Tokyo
   monster, San Francisco earthquake, Hamburg firestorm. Dispatches to
   make_fire/make_flood/make_monster/make_earthquake/etc. */

ulong do_scenario_disaster(void)

{
  int x;
  int y;
  ulong uVar1;
  undefined2 extraout_D0u;
  undefined2 extraout_D0u_00;
  undefined2 uVar2;
  undefined2 extraout_D0u_01;
  undefined2 extraout_D0u_02;
  undefined4 in_D0;
  ulong uVar3;
  ulong extraout_D0;
  ulong extraout_D0_00;
  ulong extraout_D0_01;
  short sVar4;
  ulong extraout_D0_02;
  ulong extraout_D0_03;
  
  uVar3 = CONCAT22((int)((ulong)in_D0 >> 0x10),g_disaster_event);
  if (g_disaster_event != SCENARIO_DULLSVILLE) {
    if (g_disaster_event == SCENARIO_SAN_FRANCISCO) {
      if (g_disaster_wait == 1) {
        make_earthquake();
        uVar3 = extraout_D0_03;
      }
    }
    else if (g_disaster_event == SCENARIO_HAMBURG) {
      sVar4 = Rand(100);
      x = sVar4 + 10;
      sVar4 = Rand(0x5a);
      y = sVar4 + 5;
      uVar2 = extraout_D0u;
      if ((sim_reinit_request & (SIM_LOADCITY|SIM_NEWCITY)) == SIM_NONE) {
        make_explosion(x,y);
        uVar2 = extraout_D0u_00;
      }
      if ((sim_reinit_request & (SIM_LOADCITY|SIM_NEWCITY)) == SIM_NONE) {
        make_explosion(x,y);
        uVar2 = extraout_D0u_01;
      }
      if ((sim_reinit_request & (SIM_LOADCITY|SIM_NEWCITY)) == SIM_NONE) {
        make_explosion(x,y);
        uVar2 = extraout_D0u_02;
      }
      uVar3 = CONCAT22(uVar2,sim_reinit_request) & 0xffff000c;
      if ((sim_reinit_request & (SIM_LOADCITY|SIM_NEWCITY)) == SIM_NONE) {
        make_explosion(x,y);
        uVar3 = extraout_D0_02;
      }
    }
    else if (g_disaster_event != SCENARIO_BERN) {
      if (g_disaster_event == SCENARIO_TOKYO) {
        if (g_disaster_wait == 1) {
          spawn_monster();
          uVar3 = extraout_D0_01;
        }
      }
      else if (g_disaster_event != SCENARIO_DETROIT) {
        if (g_disaster_event == SCENARIO_BOSTON) {
          if (g_disaster_wait == 1) {
            make_meltdown();
            uVar3 = extraout_D0_00;
          }
        }
        else if ((g_disaster_event == SCENARIO_RIO) &&
                (uVar1 = (long)g_disaster_wait % 0x18,
                uVar3 = (long)g_disaster_wait / 0x18 << 0x10 | uVar1 & 0xffff, (int)uVar1 == 0)) {
          make_flood();
          uVar3 = extraout_D0;
        }
      }
    }
  }
  if (g_disaster_wait == 0) {
    g_disaster_event = SCENARIO_NONE;
  }
  else {
    g_disaster_wait = g_disaster_wait + -1;
  }
  return uVar3;
}

/* make_meltdown (Micropolis MakeMeltdown): nuclear meltdown trigger. Scans the 120x100 map for a
   nuclear-plant center tile (0x330) and calls do_meltdown(x,y) at the first one found (radioactive
   explosion + spreading contamination). */

void make_meltdown(void)

{
  int x;
  int y;
  uint *puVar1;
  
  x = 0;
  puVar1 = (uint *)map_col_ptrs[0];
  do {
    if (0x76 < x) {
      return;
    }
    for (y = 0; y < 99; y = y + 1) {
      if ((*puVar1 & 0x3ff) == 0x330) {
        do_meltdown(x,y);
        return;
      }
      puVar1 = puVar1 + 1;
    }
    x = x + 1;
  } while( true );
}

/* make_earthquake (Micropolis MakeEarthquake): sets g_earthquake_shake (screen-shake), sends
   MSG_EARTHQUAKE centered on the city, then hits 300..1000 random tiles - each is_vulnerable_tile
   becomes rubble or catches fire. */

void make_earthquake(void)

{
  uint *puVar1;
  short sVar2;
  short sVar3;
  short sVar4;
  BOOL BVar5;
  uint uVar6;
  uint uVar7;
  
  g_earthquake_shake = 1;
  send_message(MSG_EARTHQUAKE);
  g_message_x = g_city_center_x;
  g_message_y = g_city_center_y;
  sVar2 = Rand(700);
  for (uVar7 = 0; (int)uVar7 < sVar2 + 300; uVar7 = uVar7 + 1) {
    sVar3 = Rand(0x77);
    sVar4 = Rand(99);
    puVar1 = (uint *)(*(long *)((long)map_col_ptrs + (long)(sVar3 << 2)) + (long)(sVar4 * 2));
    BVar5 = is_vulnerable_tile(*puVar1);
    if (BVar5 != NO) {
      if ((uVar7 & 3) == 0) {
        uVar6 = Rand(7);
        uVar6 = uVar6 | 0x838;
      }
      else {
        uVar6 = Rand(3);
        uVar6 = uVar6 | 0x102c;
      }
      *puVar1 = uVar6;
    }
  }
  send_message(MSG_EARTHQUAKE);
  return;
}

void make_explosion(int x,int y)

{
  int iVar1;
  int iVar2;
  short sVar3;
  
  while( true ) {
    if (g_sprite_frame[7] == 0) {
      sVar3 = Rand(0xf);
      iVar1 = sVar3 + x + -7;
      sVar3 = Rand(10);
      iVar2 = sVar3 + y + -5;
      if ((((-1 < iVar1) && (iVar1 < 0x78)) && (-1 < iVar2)) && (iVar2 < 100)) {
        g_sprite_frame[7] = 1;
        g_sprite_x[7] = iVar1 * 0x10;
        g_sprite_y[7] = iVar2 * 0x10;
      }
      return;
    }
    if (sim_reinit_request != SIM_NONE) break;
    task_yield(1);
  }
  return;
}

void make_fire(void)

{
  uint uVar1;
  uint *puVar2;
  short x;
  short y;
  short sVar3;
  int iVar4;
  
  iVar4 = 0;
  while( true ) {
    if (0x13 < iVar4) {
      return;
    }
    x = Rand(0x77);
    y = Rand(99);
    puVar2 = (uint *)(*(long *)((long)map_col_ptrs + (long)(x << 2)) + (long)(y * 2));
    uVar1 = *puVar2;
    if ((((uVar1 & 0x400) == 0) && (uVar1 = uVar1 & 0x3ff, 0xf9 < uVar1)) && (uVar1 < 0x33a)) break;
    iVar4 = iVar4 + 1;
  }
  sVar3 = Rand(7);
  *puVar2 = sVar3 + 0x838;
  play_sfx(SND_FIRE);
  send_message_at(MSG_FIRE,x,y);
  return;
}

void start_fire(void)

{
  uint uVar1;
  uint *puVar2;
  short x;
  short y;
  short sVar3;
  int iVar4;
  
  iVar4 = 0;
  while( true ) {
    if (0x27 < iVar4) {
      return;
    }
    x = Rand(0x77);
    y = Rand(99);
    puVar2 = (uint *)(*(long *)((long)map_col_ptrs + (long)(x << 2)) + (long)(y * 2));
    uVar1 = *puVar2;
    if (((((uVar1 & 0x400) == 0) && ((uVar1 & 0x2000) != 0)) && (0x15 < (uVar1 & 0x3ff))) &&
       ((uVar1 & 0x3ff) < 0x33a)) break;
    iVar4 = iVar4 + 1;
  }
  sVar3 = Rand(7);
  *puVar2 = sVar3 + 0x838;
  play_sfx(SND_FIRE);
  send_message_at(MSG_FIRE,x,y);
  return;
}

BOOL is_vulnerable_tile(uint tile)

{
  BOOL BVar1;
  
  if ((tile & 0x3ff) < 0xf0) {
    BVar1 = NO;
  }
  else if ((tile & 0x3ff) < 0x33b) {
    if ((tile & 0x400) == 0) {
      BVar1 = YES;
    }
    else {
      BVar1 = NO;
    }
  }
  else {
    BVar1 = NO;
  }
  return BVar1;
}

void make_flood(void)

{
  int x;
  int y;
  uint *puVar1;
  uint uVar2;
  short sVar3;
  short sVar4;
  BOOL BVar5;
  int iVar6;
  uint uVar7;
  
  play_sfx(SND_FLOOD);
  uVar7 = 0;
  do {
    if (299 < (int)uVar7) {
      return;
    }
    if ((uVar7 & 0x1f) == 0x1f) {
      task_yield(0);
    }
    sVar3 = Rand(0x77);
    sVar4 = Rand(99);
    uVar2 = *(uint *)(*(long *)((long)map_col_ptrs + (long)(sVar3 << 2)) + (long)(sVar4 * 2)) &
            0x3ff;
    if ((4 < uVar2) && (uVar2 < 0x15)) {
      for (iVar6 = 0; iVar6 < 4; iVar6 = iVar6 + 1) {
        x = *(int *)((long)flood_seed_dx + (long)(iVar6 * 2)) + sVar3;
        y = *(int *)((long)flood_seed_dy + (long)(iVar6 * 2)) + sVar4;
        BVar5 = in_map_bounds(x,y);
        if (BVar5 != NO) {
          puVar1 = (uint *)(*(long *)((long)map_col_ptrs + (long)(x * 4)) + (long)(y * 2));
          uVar2 = *puVar1;
          if ((uVar2 == 0) || (((uVar2 & 0x1000) != 0 && ((uVar2 & 0x2000) != 0)))) {
            *puVar1 = 0x830;
            g_flood_timer = 0x1e;
            play_sfx(SND_FLOOD);
            send_message_at(MSG_FLOOD,x,y);
            return;
          }
        }
      }
    }
    uVar7 = uVar7 + 1;
  } while( true );
}

/* do_flood (Micropolis DoFlood): flood tile behavior. When g_flood_timer==0 a flood tile has a
   1-in-8 chance to dry back to dirt; otherwise decrements the timer and spreads water to the 4
   neighbours, washing out flammable/zone tiles. */

void do_flood(void)

{
  int x;
  int y;
  TILE_TYPE *pTVar1;
  uint uVar2;
  BOOL BVar3;
  TILE_TYPE TVar4;
  undefined4 unaff_D3;
  int iVar5;
  
  if (g_flood_timer == 0) {
    uVar2 = srand((short)((ulong)unaff_D3 >> 0x10));
    if ((uVar2 & 7) == 0) {
      *(undefined2 *)(*(long *)((long)map_col_ptrs + (long)(sim_x << 2)) + (long)(sim_y * 2)) = 0;
    }
  }
  else {
    g_flood_timer = g_flood_timer + -1;
    for (iVar5 = 0; iVar5 < 4; iVar5 = iVar5 + 1) {
      uVar2 = srand((short)((ulong)unaff_D3 >> 0x10));
      if ((uVar2 & 7) == 0) {
        x = *(int *)((long)flood_spread_dx + (long)(iVar5 * 2)) + sim_x;
        y = *(int *)((long)flood_spread_dy + (long)(iVar5 * 2)) + sim_y;
        BVar3 = in_map_bounds(x,y);
        if (BVar3 != NO) {
          pTVar1 = (TILE_TYPE *)(*(long *)((long)map_col_ptrs + (long)(x * 4)) + (long)(y * 2));
          TVar4 = *pTVar1;
          if ((((TVar4 & 0x2000) != DIRT) || (TVar4 == DIRT)) ||
             ((WOODS4 < (TVar4 & 0x3ff) && ((TVar4 & 0x3ff) < FLOOD)))) {
            if ((TVar4 & 0x400) != DIRT) {
              fire_zone(x,y,TVar4);
            }
            TVar4 = Rand(3);
            *pTVar1 = TVar4 | 0x830;
          }
        }
      }
    }
  }
  return;
}

short make_traffic(short dest_type)

{
  short sVar1;
  short sVar2;
  short sVar3;
  
  sVar2 = sim_y;
  sVar1 = sim_x;
  g_traffic_dest_type = dest_type;
  g_traffic_stack_ptr = 0;
  sVar3 = find_perimeter_road();
  if (sVar3 == 0) {
    sVar3 = -1;
  }
  else {
    sVar3 = try_drive();
    if (sVar3 == 0) {
      sVar3 = 0;
      sim_x = sVar1;
      sim_y = sVar2;
    }
    else {
      traffic_scan();
      sVar3 = 1;
      sim_x = sVar1;
      sim_y = sVar2;
    }
  }
  return sVar3;
}

void traffic_scan(void)

{
  short sVar1;
  short sVar2;
  BOOL BVar3;
  uint uVar4;
  uint uVar5;
  
  uVar4 = g_traffic_stack_ptr;
  while( true ) {
    if ((int)uVar4 < 1) {
      return;
    }
    pull_pos();
    if ((uVar4 & 0xf) == 0xf) {
      task_yield(0);
    }
    sVar2 = sim_y;
    sVar1 = sim_x;
    BVar3 = in_map_bounds(sim_x,sim_y);
    if (BVar3 == NO) break;
    uVar5 = *(uint *)(*(long *)((long)map_col_ptrs + (long)(sVar1 << 2)) + (long)(sVar2 * 2)) &
            0x3ff;
    if ((0x3f < uVar5) && (uVar5 < 0xd0)) {
      uVar5 = *(byte *)(*(long *)((long)traffic_density_ptrs + (long)((sVar1 >> 1) << 2)) +
                       (long)(sVar2 >> 1)) + 0x32;
      if (0xf0 < uVar5) {
        uVar5 = 0xf0;
        g_chopper_dest_x = sVar1 << 4;
        g_chopper_dest_y = sVar2 << 4;
      }
      *(char *)(*(long *)((long)traffic_density_ptrs + (long)((sVar1 >> 1) << 2)) +
               (long)(sVar2 >> 1)) = (char)uVar5;
    }
    uVar4 = uVar4 - 1;
  }
  return;
}

void push_pos(void)

{
  g_traffic_stack_ptr = g_traffic_stack_ptr + 1;
  *(short *)((long)g_traffic_stack_x + (long)(g_traffic_stack_ptr * 2)) = sim_x;
  *(short *)((long)g_traffic_stack_y + (long)(g_traffic_stack_ptr * 2)) = sim_y;
  return;
}

void pull_pos(void)

{
  sim_x = *(short *)((long)g_traffic_stack_x + (long)(g_traffic_stack_ptr * 2));
  sim_y = *(short *)((long)g_traffic_stack_y + (long)(g_traffic_stack_ptr * 2));
  g_traffic_stack_ptr = g_traffic_stack_ptr + -1;
  return;
}

short find_perimeter_road(void)

{
  int x;
  int y;
  short sVar1;
  short sVar2;
  BOOL BVar3;
  short sVar4;
  uint uVar5;
  short *psVar6;
  short *psVar7;
  
  sVar2 = sim_y;
  sVar1 = sim_x;
  uVar5 = 0;
  psVar6 = perimeter_dx;
  psVar7 = perimeter_dy;
  while( true ) {
    if (0xb < (int)uVar5) {
      return 0;
    }
    if ((uVar5 & 7) == 7) {
      task_yield(0);
    }
    x = *psVar6 + sVar1;
    y = *psVar7 + sVar2;
    BVar3 = in_map_bounds(x,y);
    if ((BVar3 != NO) &&
       (sVar4 = road_test(*(uint *)(*(long *)((long)map_col_ptrs + (long)(x * 4)) + (long)(y * 2))),
       sVar4 != 0)) break;
    uVar5 = uVar5 + 1;
    psVar6 = psVar6 + 1;
    psVar7 = psVar7 + 1;
  }
  sim_x = x;
  sim_y = y;
  return 1;
}

short try_drive(void)

{
  short sVar1;
  uint local_6;
  
  g_last_drive_dir = 5;
  local_6 = 0;
  do {
    if (0x1d < (int)local_6) {
      return 0;
    }
    sVar1 = try_go(local_6);
    if (sVar1 == 0) {
      if (g_traffic_stack_ptr == 0) {
        return 0;
      }
      g_traffic_stack_ptr = g_traffic_stack_ptr + -1;
      local_6 = local_6 + 3;
    }
    else {
      sVar1 = drive_done();
      if (sVar1 != 0) {
        return 1;
      }
    }
    local_6 = local_6 + 1;
  } while( true );
}

short try_go(uint push)

{
  uint dir;
  uint uVar1;
  uint tile;
  short sVar2;
  uint uVar3;
  
  uVar1 = Rand(3);
  uVar3 = uVar1;
  do {
    if ((int)(uVar1 + 4) <= (int)uVar3) {
      return 0;
    }
    dir = uVar3 & 3;
    if (dir != g_last_drive_dir) {
      tile = get_from_map(dir);
      sVar2 = road_test(tile);
      if (sVar2 != 0) {
        move_sim_pos(dir);
        g_last_drive_dir = dir + 2 & 3;
        if ((push & 1) != 0) {
          push_pos();
        }
        return 1;
      }
    }
    uVar3 = uVar3 + 1;
  } while( true );
}

ulong get_from_map(short dir)

{
  undefined2 *puVar1;
  uint uVar2;
  undefined4 in_D0;
  ulong uVar3;
  
  uVar2 = (uint)((ulong)in_D0 >> 0x10);
  if (dir == 0) {
    if (sim_y < 1) {
      uVar3 = (ulong)uVar2 << 0x10;
    }
    else {
      puVar1 = (undefined2 *)
               (*(long *)((long)map_col_ptrs + (long)(sim_x << 2)) + (long)((sim_y + -1) * 2));
      uVar3 = CONCAT22((int)((ulong)puVar1 >> 0x10),*puVar1) & 0xffff03ff;
    }
  }
  else if (dir == 1) {
    if (sim_x < 0x77) {
      puVar1 = (undefined2 *)
               (*(long *)((long)map_col_ptrs + (long)((sim_x + 1) * 4)) + (long)(sim_y * 2));
      uVar3 = CONCAT22((int)((ulong)puVar1 >> 0x10),*puVar1) & 0xffff03ff;
    }
    else {
      uVar3 = (ulong)uVar2 << 0x10;
    }
  }
  else if (dir == 2) {
    if (sim_y < 99) {
      puVar1 = (undefined2 *)
               (*(long *)((long)map_col_ptrs + (long)(sim_x << 2)) + (long)((sim_y + 1) * 2));
      uVar3 = CONCAT22((int)((ulong)puVar1 >> 0x10),*puVar1) & 0xffff03ff;
    }
    else {
      uVar3 = (ulong)uVar2 << 0x10;
    }
  }
  else if (dir == 3) {
    if (sim_x < 1) {
      uVar3 = (ulong)uVar2 << 0x10;
    }
    else {
      puVar1 = (undefined2 *)
               (*(long *)((long)map_col_ptrs + (long)((sim_x + -1) * 4)) + (long)(sim_y * 2));
      uVar3 = CONCAT22((int)((ulong)puVar1 >> 0x10),*puVar1) & 0xffff03ff;
    }
  }
  else {
    uVar3 = (ulong)uVar2 << 0x10;
  }
  return uVar3;
}

short drive_done(void)

{
  int iVar1;
  int dir;
  
  dir = 0;
  while( true ) {
    if (3 < dir) {
      return 0;
    }
    iVar1 = get_from_map(dir);
    if ((*(int *)((long)drive_dest_tile_lo + (long)(g_traffic_dest_type * 2)) <= iVar1) &&
       (iVar1 <= *(int *)((long)drive_dest_tile_hi + (long)(g_traffic_dest_type * 2)))) break;
    dir = dir + 1;
  }
  return 1;
}

short road_test(uint tile)

{
  uint uVar1;
  short sVar2;
  
  uVar1 = tile & 0x3ff;
  if (uVar1 < 0x40) {
    sVar2 = 0;
  }
  else if (uVar1 < 0xef) {
    if ((uVar1 < 0xd0) || (0xdf < uVar1)) {
      sVar2 = 1;
    }
    else {
      sVar2 = 0;
    }
  }
  else {
    sVar2 = 0;
  }
  return sVar2;
}

void generate_terrain(void)

{
  ulong uVar1;
  
  g_terrain_seed = g_vbl_ticks._2_2_;
  uVar1 = sim_rand(10);
  if ((int)uVar1 == 0) {
    make_island();
  }
  else {
    memsetw(map_col_ptrs[0],0,12000);
    set_river_start();
    do_rivers();
    make_lakes();
    smooth_river();
    do_trees();
  }
  return;
}

void make_island(void)

{
  short sVar1;
  int iVar2;
  int iVar3;
  short *psVar4;
  short *psVar5;
  
  memsetw(map_col_ptrs[0],2,12000);
  psVar4 = map_col_ptrs[5] + 5;
  for (iVar2 = 5; iVar2 < 0x73; iVar2 = iVar2 + 1) {
    psVar5 = psVar4;
    for (iVar3 = 5; iVar3 < 0x5f; iVar3 = iVar3 + 1) {
      *psVar5 = 0;
      psVar5 = psVar5 + 1;
    }
    psVar4 = psVar4 + 100;
  }
  for (iVar2 = 0; iVar2 < 0x73; iVar2 = iVar2 + 2) {
    g_gen_x = iVar2;
    g_gen_y = rand_min2(0x12);
    plot_big_river();
    sVar1 = rand_min2(0x12);
    g_gen_y = 0x5a - sVar1;
    plot_big_river();
    g_gen_y = 0;
    plot_small_river();
    g_gen_y = 0x5e;
    plot_small_river();
  }
  for (iVar2 = 0; iVar2 < 0x5f; iVar2 = iVar2 + 2) {
    g_gen_y = iVar2;
    g_gen_x = rand_min2(0x12);
    plot_big_river();
    sVar1 = rand_min2(0x12);
    g_gen_x = 0x6e - sVar1;
    plot_big_river();
    g_gen_x = 0;
    plot_small_river();
    g_gen_x = 0x72;
    plot_small_river();
  }
  smooth_river();
  do_trees();
  return;
}

void make_lakes(void)

{
  ulong uVar1;
  ulong uVar2;
  ulong uVar3;
  ulong uVar4;
  ulong uVar5;
  int iVar6;
  int iVar7;
  
  uVar1 = sim_rand(10);
  for (iVar7 = 0; iVar7 < (int)uVar1; iVar7 = iVar7 + 1) {
    uVar2 = sim_rand(99);
    uVar3 = sim_rand(0x50);
    uVar4 = sim_rand(0xc);
    for (iVar6 = 0; iVar6 < (int)uVar4 + 2; iVar6 = iVar6 + 1) {
      uVar5 = sim_rand(0xc);
      g_gen_x = (int)uVar5 + (int)uVar2 + 4;
      uVar5 = sim_rand(0xc);
      g_gen_y = (int)uVar5 + (int)uVar3 + 4;
      uVar5 = sim_rand(4);
      if ((int)uVar5 == 0) {
        plot_big_river();
      }
      else {
        plot_small_river();
      }
    }
  }
  return;
}

void set_river_start(void)

{
  ulong uVar1;
  
  uVar1 = sim_rand(0x28);
  g_river_start_x = (int)uVar1 + 0x28;
  uVar1 = sim_rand(0x21);
  g_river_start_y = (int)uVar1 + 0x21;
  g_gen_x = g_river_start_x;
  g_gen_y = g_river_start_y;
  return;
}

void do_trees(void)

{
  ulong uVar1;
  ulong uVar2;
  ulong uVar3;
  int iVar4;
  
  uVar1 = sim_rand(100);
  for (iVar4 = 0; iVar4 < (int)uVar1 + 0x32; iVar4 = iVar4 + 1) {
    uVar2 = sim_rand(0x77);
    uVar3 = sim_rand(99);
    tree_splash((short)uVar2,(short)uVar3);
  }
  smooth_trees();
  smooth_trees();
  return;
}

void tree_splash(short x,short y)

{
  ulong uVar1;
  ulong uVar2;
  BOOL BVar3;
  int iVar4;
  
  uVar1 = sim_rand(0x96);
  g_gen_x = x;
  g_gen_y = y;
  iVar4 = 0;
  while( true ) {
    if ((int)uVar1 + 0x32 <= iVar4) {
      return;
    }
    uVar2 = sim_rand(7);
    move_river_pos((uint)uVar2);
    BVar3 = in_map_bounds(g_gen_x,g_gen_y);
    if (BVar3 == NO) break;
    if (*(int *)(*(long *)((long)map_col_ptrs + (long)(g_gen_x << 2)) + (long)(g_gen_y * 2)) == 0) {
      *(undefined2 *)(*(long *)((long)map_col_ptrs + (long)(g_gen_x << 2)) + (long)(g_gen_y * 2)) =
           0x3025;
    }
    iVar4 = iVar4 + 1;
  }
  return;
}

void smooth_river(void)

{
  int x;
  int y;
  BOOL BVar2;
  ulong uVar1;
  uint uVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int *piVar7;
  int local_6;
  
  piVar7 = map_col_ptrs[0];
  for (iVar5 = 0; iVar5 < 0x78; iVar5 = iVar5 + 1) {
    for (iVar6 = 0; iVar6 < 100; iVar6 = iVar6 + 1) {
      if (*piVar7 == 3) {
        uVar3 = 0;
        for (iVar4 = 0; iVar4 < 4; iVar4 = iVar4 + 1) {
          uVar3 = uVar3 * 2;
          x = *(int *)((long)river_smooth_dx + (long)(iVar4 * 2)) + iVar5;
          y = *(int *)((long)river_smooth_dy + (long)(iVar4 * 2)) + iVar6;
          BVar2 = in_map_bounds(x,y);
          if ((BVar2 != NO) &&
             (*(int *)(*(long *)((long)map_col_ptrs + (long)(x * 4)) + (long)(y * 2)) != 0)) {
            uVar3 = uVar3 + 1;
          }
        }
        local_6 = *(int *)((long)river_edge_table + (long)(int)((uVar3 & 0xf) * 2));
        if (local_6 != 2) {
          uVar1 = sim_rand(1);
          if ((int)uVar1 != 0) {
            local_6 = local_6 + 1;
          }
        }
        *piVar7 = local_6;
      }
      piVar7 = piVar7 + 1;
    }
  }
  return;
}

void smooth_trees(void)

{
  int x;
  int y;
  BOOL BVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  uint *puVar6;
  int local_6;
  
  puVar6 = (uint *)map_col_ptrs[0];
  for (iVar4 = 0; iVar4 < 0x78; iVar4 = iVar4 + 1) {
    for (iVar5 = 0; iVar5 < 100; iVar5 = iVar5 + 1) {
      if ((*puVar6 & 0x3000) == 0x3000) {
        uVar2 = 0;
        for (iVar3 = 0; iVar3 < 4; iVar3 = iVar3 + 1) {
          uVar2 = uVar2 * 2;
          x = *(int *)((long)tree_smooth_dx + (long)(iVar3 * 2)) + iVar4;
          y = *(int *)((long)tree_smooth_dy + (long)(iVar3 * 2)) + iVar5;
          BVar1 = in_map_bounds(x,y);
          if ((BVar1 != NO) &&
             ((*(uint *)(*(long *)((long)map_col_ptrs + (long)(x * 4)) + (long)(y * 2)) & 0x2000) !=
              0)) {
            uVar2 = uVar2 + 1;
          }
        }
        local_6 = *(int *)((long)tree_edge_table + (long)(int)((uVar2 & 0xf) * 2));
        if (local_6 == 0) {
          *puVar6 = 0;
        }
        else {
          if ((local_6 != 0x25) && ((iVar5 + iVar4 & 1U) != 0)) {
            local_6 = local_6 + -8;
          }
          *puVar6 = local_6 + 0x3000;
        }
      }
      puVar6 = puVar6 + 1;
    }
  }
  return;
}

void do_rivers(void)

{
  ulong uVar1;
  
  uVar1 = sim_rand(3);
  g_river_dir = (short)uVar1;
  g_river_dir2 = g_river_dir;
  do_big_river();
  g_gen_x = g_river_start_x;
  g_gen_y = g_river_start_y;
  g_river_dir = g_river_dir2 ^ 4;
  g_river_dir2 = g_river_dir;
  do_big_river();
  g_gen_x = g_river_start_x;
  g_gen_y = g_river_start_y;
  uVar1 = sim_rand(3);
  g_river_dir2 = (short)uVar1;
  do_small_river();
  return;
}

void do_big_river(void)

{
  BOOL BVar2;
  ulong uVar1;
  
  while( true ) {
    BVar2 = in_map_bounds(g_gen_x + 4,g_gen_y + 4);
    if (BVar2 == NO) break;
    plot_big_river();
    uVar1 = sim_rand(10);
    if (4 < (int)uVar1) {
      g_river_dir = g_river_dir + 1;
    }
    uVar1 = sim_rand(10);
    if (4 < (int)uVar1) {
      g_river_dir = g_river_dir + -1;
    }
    uVar1 = sim_rand(10);
    if ((int)uVar1 == 0) {
      g_river_dir = g_river_dir2;
    }
    move_river_pos(g_river_dir);
  }
  return;
}

void do_small_river(void)

{
  BOOL BVar2;
  ulong uVar1;
  
  while( true ) {
    BVar2 = in_map_bounds(g_gen_x + 3,g_gen_y + 3);
    if (BVar2 == NO) break;
    plot_small_river();
    uVar1 = sim_rand(10);
    if (5 < (int)uVar1) {
      g_river_dir = g_river_dir + 1;
    }
    uVar1 = sim_rand(10);
    if (5 < (int)uVar1) {
      g_river_dir = g_river_dir + -1;
    }
    uVar1 = sim_rand(0xc);
    if ((int)uVar1 == 0) {
      g_river_dir = g_river_dir2;
    }
    move_river_pos(g_river_dir);
  }
  return;
}

void move_river_pos(uint dir)

{
  g_gen_x = *(int *)((long)river_move_dx + (long)(int)((dir & 7) * 2)) + g_gen_x;
  g_gen_y = *(int *)((long)river_move_dy + (long)(int)((dir & 7) * 2)) + g_gen_y;
  return;
}

void plot_big_river(void)

{
  int dx;
  int dy;
  short *psVar1;
  
  psVar1 = big_river_pattern;
  for (dx = 0; dx < 9; dx = dx + 1) {
    for (dy = 0; dy < 9; dy = dy + 1) {
      put_river_tile(*psVar1,dx,dy);
      psVar1 = psVar1 + 1;
    }
  }
  return;
}

void plot_small_river(void)

{
  int dx;
  int dy;
  short *psVar1;
  
  psVar1 = small_river_pattern;
  for (dx = 0; dx < 6; dx = dx + 1) {
    for (dy = 0; dy < 6; dy = dy + 1) {
      put_river_tile(*psVar1,dx,dy);
      psVar1 = psVar1 + 1;
    }
  }
  return;
}

void put_river_tile(int tile,int dx,int dy)

{
  uint uVar1;
  int x;
  int y;
  BOOL BVar2;
  
  if (tile != 0) {
    x = dx + g_gen_x;
    y = dy + g_gen_y;
    BVar2 = in_map_bounds(x,y);
    if ((BVar2 != NO) &&
       ((uVar1 = *(uint *)(*(long *)((long)map_col_ptrs + (long)(x * 4)) + (long)(y * 2)),
        uVar1 == 0 || (((uVar1 = uVar1 & 0x3ff, uVar1 != 2 || (tile == 4)) && (uVar1 != 4)))))) {
      *(int *)(*(long *)((long)map_col_ptrs + (long)(x * 4)) + (long)(y * 2)) = tile;
    }
  }
  return;
}

short rand_min2(short range)

{
  ulong uVar1;
  ulong uVar2;
  int iVar3;
  
  uVar1 = sim_rand(range);
  uVar2 = sim_rand(range);
  iVar3 = (int)uVar2;
  if ((int)uVar1 < iVar3) {
    iVar3 = (int)uVar1;
  }
  return iVar3;
}

void compute_history_scale(void)

{
  int iVar1;
  
  g_hist_res_10yr_max = 0;
  g_hist_com_10yr_max = 0;
  g_hist_ind_10yr_max = 0;
  for (iVar1 = 0x76; -1 < iVar1; iVar1 = iVar1 + -1) {
    if (g_hist_res_10yr_max < *(int *)((long)hist_res + (long)(iVar1 * 2))) {
      g_hist_res_10yr_max = *(short *)((long)hist_res + (long)(iVar1 * 2));
    }
    if (g_hist_com_10yr_max < *(int *)((long)hist_com + (long)(iVar1 * 2))) {
      g_hist_com_10yr_max = *(short *)((long)hist_com + (long)(iVar1 * 2));
    }
    if (g_hist_ind_10yr_max < *(int *)((long)hist_ind + (long)(iVar1 * 2))) {
      g_hist_ind_10yr_max = *(short *)((long)hist_ind + (long)(iVar1 * 2));
    }
    if (*(int *)((long)hist_res + (long)(iVar1 * 2)) < 0) {
      *(undefined2 *)((long)hist_res + (long)(iVar1 * 2)) = 0;
    }
    if (*(int *)((long)hist_com + (long)(iVar1 * 2)) < 0) {
      *(undefined2 *)((long)hist_com + (long)(iVar1 * 2)) = 0;
    }
    if (*(int *)((long)hist_ind + (long)(iVar1 * 2)) < 0) {
      *(undefined2 *)((long)hist_ind + (long)(iVar1 * 2)) = 0;
    }
  }
  g_hist_10yr_max = g_hist_res_10yr_max;
  if (g_hist_res_10yr_max < g_hist_com_10yr_max) {
    g_hist_10yr_max = g_hist_com_10yr_max;
  }
  if (g_hist_10yr_max < g_hist_ind_10yr_max) {
    g_hist_10yr_max = g_hist_ind_10yr_max;
  }
  g_res_hist_max_120yr = 0;
  g_com_hist_max_120yr = 0;
  g_ind_hist_max_120yr = 0;
  for (iVar1 = 0xee; 0x77 < iVar1; iVar1 = iVar1 + -1) {
    if (g_res_hist_max_120yr < *(int *)((long)hist_res + (long)(iVar1 * 2))) {
      g_res_hist_max_120yr = *(short *)((long)hist_res + (long)(iVar1 * 2));
    }
    if (g_com_hist_max_120yr < *(int *)((long)hist_com + (long)(iVar1 * 2))) {
      g_com_hist_max_120yr = *(short *)((long)hist_com + (long)(iVar1 * 2));
    }
    if (g_ind_hist_max_120yr < *(int *)((long)hist_ind + (long)(iVar1 * 2))) {
      g_ind_hist_max_120yr = *(short *)((long)hist_ind + (long)(iVar1 * 2));
    }
    if (*(int *)((long)hist_res + (long)(iVar1 * 2)) < 0) {
      *(undefined2 *)((long)hist_res + (long)(iVar1 * 2)) = 0;
    }
    if (*(int *)((long)hist_com + (long)(iVar1 * 2)) < 0) {
      *(undefined2 *)((long)hist_com + (long)(iVar1 * 2)) = 0;
    }
    if (*(int *)((long)hist_ind + (long)(iVar1 * 2)) < 0) {
      *(undefined2 *)((long)hist_ind + (long)(iVar1 * 2)) = 0;
    }
  }
  g_hist_max_120yr = g_res_hist_max_120yr;
  if (g_res_hist_max_120yr < g_com_hist_max_120yr) {
    g_hist_max_120yr = g_com_hist_max_120yr;
  }
  if (g_hist_max_120yr < g_ind_hist_max_120yr) {
    g_hist_max_120yr = g_ind_hist_max_120yr;
  }
  return;
}

void reset_sim_state(void)

{
  long lVar1;
  
  lVar1 = xbios(Random);
  g_rand_state = (short)lVar1;
  compute_history_scale();
  road_effect = 0x20;
  police_effect = 1000;
  fire_effect = 1000;
  city_score = 500;
  g_city_dirty = NO;
  g_sim_reset_flag = 0;
  g_message = MSG_NONE;
  road_fund_cost = 0;
  police_fund_cost = 0;
  fire_fund_cost = 0;
  memsetw(g_sprite_frame,0,9);
  g_disaster_event = SCENARIO_NONE;
  budget_pending = 0;
  memset((char *)pop_density_ptrs[0],0,3000);
  memset((char *)traffic_density_ptrs[0],0,3000);
  memset((char *)pollution_ptrs[0],0,3000);
  memset((char *)land_value_ptrs[0],0,3000);
  memset((char *)crime_ptrs[0],0,3000);
  memset((char *)g_terrain_ptrs[0],0,0x2ee);
  memsetw(g_rate_of_growth,0,0xc3);
  memsetw(g_fire_map,0,195);
  memsetw(g_police_map,0,195);
  memsetw(g_police_map_view,0,195);
  memsetw(g_fire_map_view,0,0xc3);
  memsetw(g_com_rate_map,0,0xc3);
  return;
}

void detect_city_problems(void)

{
  uint clock_tick;
  
  if ((((g_scenario_id != SCENARIO_NONE) && (g_scenario_active != SCENARIO_NONE)) &&
      (g_score_wait != 0)) && (g_score_wait = g_score_wait + -1, g_score_wait == 0)) {
    check_scenario_result(g_scenario_active);
  }
  announce_city_growth();
  g_total_zone_count = ind_zone_count + com_zone_count + res_zone_count;
  clock_tick = (uint)sim_clock & 0x3f;
  do {
    if (clock_tick < 31) {
      if (14 < clock_tick) {
        if (clock_tick == 18) goto LAB_00035d98;
        if (clock_tick == 22) goto LAB_00035dba;
        if (clock_tick == 26) goto LAB_00035dd4;
        if (clock_tick != 28) {
          if (clock_tick == 30) goto LAB_00035e2c;
          goto LAB_00035d58;
        }
LAB_00035e00:
        if ((70 < ind_pop) && (seaport_count == 0)) {
          send_message(MSG_NEED_SEAPORT);
          g_ind_cap = YES;
          return;
        }
        g_ind_cap = NO;
LAB_00035e2c:
        if ((100 < com_pop) && (airport_count == 0)) {
          send_message(MSG_NEED_AIRPORT);
          g_com_cap = YES;
          return;
        }
        g_com_cap = NO;
        return;
      }
      if (clock_tick == 1) {
        if (res_zone_count <= g_total_zone_count >> 2) {
          send_message(MSG_MORE_RESIDENTIAL);
          return;
        }
LAB_00035e7a:
        if (com_zone_count <= g_total_zone_count >> 3) {
          send_message(MSG_MORE_COMMERCIAL);
          return;
        }
LAB_00035e5c:
        if (ind_zone_count <= g_total_zone_count >> 3) {
          send_message(MSG_MORE_INDUSTRIAL);
          return;
        }
LAB_00035d74:
        if ((10 < g_total_zone_count) && (road_total < g_total_zone_count * 2)) {
          send_message(MSG_MORE_ROADS);
          return;
        }
LAB_00035d98:
        if ((0x32 < g_total_zone_count) && (rail_total < g_total_zone_count)) {
          send_message(MSG_MORE_RAIL);
          return;
        }
LAB_00035dba:
        if ((10 < g_total_zone_count) && (coal_plant_count + nuclear_plant_count == 0)) {
          send_message(MSG_NEED_POWER);
          return;
        }
LAB_00035dd4:
        if ((500 < res_pop) && (stadium_count == 0)) {
          send_message(MSG_NEED_STADIUM);
          g_res_cap = YES;
          return;
        }
        g_res_cap = NO;
        goto LAB_00035e00;
      }
      if (clock_tick == 5) goto LAB_00035e7a;
      if (clock_tick == 10) goto LAB_00035e5c;
      if (clock_tick == 14) goto LAB_00035d74;
    }
    else {
      if (clock_tick < 48) {
        if (clock_tick == 35) {
          if (80 < g_pollution_average) {
            send_message_once(MSG_NOTICE_POLLUTION);
            play_sfx(SND_POLLUTION_ALERT);
            return;
          }
LAB_00035fd2:
          if ((100 < g_crime_average) && (20 < total_pop_census)) {
            send_message_once(MSG_NOTICE_CRIME);
            play_sfx(SND_CRIME_ALERT);
            return;
          }
        }
        else {
          if (clock_tick == 0x2a) goto LAB_00035fd2;
          if (clock_tick != 0x2d) goto LAB_00035d58;
        }
        if ((60 < total_pop_census) && (fire_station_count == 0)) {
          send_message(MSG_NEED_FIRE_DEPT);
          return;
        }
LAB_00035f1c:
        if ((60 < total_pop_census) && (police_station_count == 0)) {
          send_message(MSG_NEED_POLICE_DEPT);
          return;
        }
LAB_00035f3a:
        if (12 < g_city_tax) {
          send_message(MSG_TAX_TOO_HIGH);
          return;
        }
LAB_00035f50:
        if ((road_effect < 20) && (30 < road_total)) {
          send_message(MSG_ROADS_DETERIORATING);
          return;
        }
LAB_00035f70:
        if ((fire_effect < 700) && (20 < total_pop_census)) {
          send_message(MSG_FIRE_FUNDING);
          return;
        }
LAB_00035f90:
        if ((police_effect < 700) && (20 < total_pop_census)) {
          send_message(MSG_POLICE_FUNDING);
          return;
        }
      }
      else {
        if (clock_tick == 48) goto LAB_00035f1c;
        if (clock_tick == 51) goto LAB_00035f3a;
        if (clock_tick == 54) goto LAB_00035f50;
        if (clock_tick == 57) goto LAB_00035f70;
        if (clock_tick == 60) goto LAB_00035f90;
        if (clock_tick != 63) goto LAB_00035d58;
      }
      if (60 < traffic_average) {
        send_message_once(MSG_NOTICE_TRAFFIC);
        play_sfx(SND_TRAFFIC_ALERT);
        return;
      }
    }
LAB_00035d58:
    if (clock_tick == 1) {
      send_message(MSG_SCENARIO_DULLSVILLE);
      return;
    }
    clock_tick = 1;
  } while( true );
}

void announce_city_growth(void)

{
  long lVar1;
  MSG msg;
  
  lVar1 = g_last_city_pop;
  if ((sim_clock & 3U) == 0) {
    msg = MSG_NONE;
    msg = MSG_NONE;
    lVar1 = lmul((long)(ind_pop * 8 + res_pop + com_pop * 8),20);
    if (g_last_city_pop != 0) {
      if ((g_last_city_pop < 2000) && (1999 < lVar1)) {
        msg = MSG_POP_2000;
      }
      if ((g_last_city_pop < 10000) && (9999 < lVar1)) {
        msg = MSG_POP_10000;
      }
      if ((g_last_city_pop < 50000) && (49999 < lVar1)) {
        msg = MSG_POP_50000;
      }
      msg = msg;
      if ((g_last_city_pop < 100000) && (99999 < lVar1)) {
        msg = MSG_POP_100000;
      }
      if ((g_last_city_pop < 500000) && (499999 < lVar1)) {
        msg = MSG_POP_500000;
      }
    }
    if ((msg != MSG_NONE) && (msg != g_last_milestone)) {
      send_message(-msg);
      play_sfx(SND_MILESTONE);
      g_last_milestone = msg;
    }
  }
  g_last_city_pop = lVar1;
  return;
}

void check_scenario_result(SCENARIO_ID scenario)

{
  undefined2 msg;
  
  msg = MSG_NOTICE_IMPEACHMENT;
  if (scenario == SCENARIO_DULLSVILLE) {
    if (3 < city_class) {
      msg = MSG_NOTICE_WINNER;
    }
  }
  else if (scenario == SCENARIO_SAN_FRANCISCO) {
    if (3 < city_class) {
      msg = MSG_NOTICE_WINNER;
    }
  }
  else if (scenario == SCENARIO_HAMBURG) {
    if (3 < city_class) {
      msg = MSG_NOTICE_WINNER;
    }
  }
  else if (scenario == SCENARIO_BERN) {
    if (traffic_average < 0x50) {
      msg = MSG_NOTICE_WINNER;
    }
  }
  else if (scenario == SCENARIO_TOKYO) {
    if (500 < city_score) {
      msg = MSG_NOTICE_WINNER;
    }
  }
  else if (scenario == SCENARIO_DETROIT) {
    if (g_crime_average < 60) {
      msg = MSG_NOTICE_WINNER;
    }
  }
  else if (scenario == SCENARIO_BOSTON) {
    if (500 < city_score) {
      msg = MSG_NOTICE_WINNER;
    }
  }
  else if ((scenario == SCENARIO_RIO) && (500 < city_score)) {
    msg = MSG_NOTICE_WINNER;
  }
  set_message(msg);
  if (msg == MSG_NOTICE_IMPEACHMENT) {
    play_sfx(SND_SCENARIO_LOSE);
  }
  else {
    play_sfx(SND_SCENARIO_WIN);
  }
  flush_pending_message();
  return;
}

short send_message(MSG msg)

{
  bool bVar1;
  
  bVar1 = g_message == MSG_NONE;
  if (bVar1) {
    g_message = msg;
  }
  return (uint)bVar1;
}

void set_message(MSG msg)

{
  g_message = msg;
  return;
}

void send_message_once(MSG msg)

{
  if (msg != g_last_message) {
    g_message = msg;
    g_last_message = msg;
  }
  return;
}

void send_message_at(MSG msg,short x,short y)

{
  flush_pending_message();
  g_message_x = x;
  g_message_y = y;
  g_message = msg;
  return;
}

void city_evaluation(void)

{
  g_eval_valid = NO;
  if (total_pop_census == 0) {
    eval_init();
  }
  else {
    calc_city_value();
    calc_city_pop();
    eval_problems();
    calc_city_score();
    eval_vote();
  }
  g_eval_valid_b = YES;
  g_eval_valid = YES;
  return;
}

void eval_init(void)

{
  votes_yes = 0;
  votes_no = 0;
  city_pop = 0;
  city_pop_delta = 0;
  city_assessed_value = 0;
  city_class = 0;
  city_score = 500;
  city_score_delta = 0;
  g_eval_valid = YES;
  memsetw(g_problem_votes,0,10);
  memsetw(g_problem_order,0,4);
  return;
}

void calc_city_value(void)

{
  city_assessed_value =
       lmul((long)(nuclear_plant_count * 6000) +
            (long)(coal_plant_count * 3000) +
            (long)(airport_count * 10000) +
            (long)(seaport_count * 5000) +
            (long)(stadium_count * 3000) +
            (long)(church_count * 400) +
            (long)(fire_station_count * 1000) +
            (long)(police_station_count * 1000) + (long)(rail_total * 10) + (long)(road_total * 5),
            1000);
  return;
}

void calc_city_pop(void)

{
  long lVar1;
  
  lVar1 = city_pop;
  city_pop = (long)(ind_pop * 8 + res_pop + com_pop * 8) * 20;
  city_pop_delta = city_pop - lVar1;
  city_class = (short)(2000 < city_pop);
  if (10000 < city_pop) {
    city_class = city_class + 1;
  }
  if (50000 < city_pop) {
    city_class = city_class + 1;
  }
  if (100000 < city_pop) {
    city_class = city_class + 1;
  }
  if (500000 < city_pop) {
    city_class = city_class + 1;
  }
  return;
}

void eval_problems(void)

{
  float fVar1;
  long lVar2;
  ulong uVar3;
  int j;
  int i;
  int best_idx;
  int iVar4;
  float b;
  
  memsetw(g_problem_table,0,10);
  g_problem_table[0] = g_crime_average;
  g_problem_table[1] = g_pollution_average;
  b = -4.1723297e-08;
  fVar1 = fp_itof((long)g_landvalue_average);
  fVar1 = fp_mul(fVar1,b);
  lVar2 = fp_ftoi(fVar1);
  g_problem_table[2] = (short)lVar2;
  g_problem_table[3] = g_city_tax * 10;
  uVar3 = calc_traffic_average();
  g_problem_table[4] = (short)uVar3;
  g_problem_table[5] = calc_unemployment();
  g_problem_table[6] = get_fire_rate();
  vote_problems();
  memsetw(g_problem_taken,0,10);
  for (i = 0; i < 4; i = i + 1) {
    iVar4 = 0;
    for (j = 0; j < 7; j = j + 1) {
      if ((iVar4 < *(int *)((long)g_problem_votes + (long)(j * 2))) &&
         (*(int *)((long)g_problem_taken + (long)(j * 2)) == 0)) {
        iVar4 = *(int *)((long)g_problem_votes + (long)(j * 2));
        best_idx = j;
      }
    }
    if (iVar4 == 0) {
      *(undefined2 *)((long)g_problem_order + (long)(i * 2)) = 7;
      g_problem_table[7] = 0;
    }
    else {
      *(undefined2 *)((long)g_problem_taken + (long)(best_idx * 2)) = 1;
      *(int *)((long)g_problem_order + (long)(i * 2)) = best_idx;
    }
  }
  return;
}

void vote_problems(void)

{
  int *piVar1;
  short sVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  
  memsetw(g_problem_votes,0,10);
  iVar3 = 0;
  iVar4 = 0;
  for (iVar5 = 0; (iVar4 < 100 && (iVar5 < 600)); iVar5 = iVar5 + 1) {
    sVar2 = Rand(300);
    if (sVar2 < *(int *)((long)g_problem_table + (long)(iVar3 * 2))) {
      piVar1 = (int *)((long)g_problem_votes + (long)(iVar3 * 2));
      *piVar1 = *piVar1 + 1;
      iVar4 = iVar4 + 1;
    }
    iVar3 = iVar3 + 1;
    if (10 < iVar3) {
      iVar3 = 0;
    }
  }
  return;
}

ulong calc_traffic_average(void)

{
  float fVar1;
  ulong uVar2;
  long lVar3;
  uint uVar4;
  int iVar5;
  byte *pbVar6;
  byte *pbVar7;
  float b;
  
  lVar3 = 0;
  iVar5 = 1;
  pbVar6 = land_value_ptrs[0];
  pbVar7 = traffic_density_ptrs[0];
  uVar4 = 3000;
  while (uVar4 != 0) {
    if ((uVar4 - 1 & 0x7f) == 0x7f) {
      task_yield(0);
    }
    if (*pbVar6 != 0) {
      lVar3 = (ulong)*pbVar7 + lVar3;
      iVar5 = iVar5 + 1;
    }
    pbVar7 = pbVar7 + 1;
    pbVar6 = pbVar6 + 1;
    uVar4 = uVar4 - 1;
  }
  b = -1.5882133e-23;
  lVar3 = ldiv(lVar3,(long)iVar5);
  fVar1 = fp_itof(lVar3);
  fVar1 = fp_mul(fVar1,b);
  uVar2 = fp_ftoi(fVar1);
  traffic_average = (short)uVar2;
  return uVar2;
}

int calc_unemployment(void)

{
  int iVar1;
  float fVar2;
  float fVar3;
  long lVar4;
  undefined2 local_a;
  
  iVar1 = (ind_pop + com_pop) * 8;
  if (iVar1 == 0) {
    local_a = 0;
  }
  else {
    fVar2 = fp_itof((long)iVar1);
    fVar3 = fp_itof((long)res_pop);
    fVar2 = fp_div(fVar3,fVar2);
    fVar3 = -1.7014264e+38;
    fVar2 = fp_sub(fVar2,-9.10844e-44);
    fVar2 = fp_mul(fVar2,fVar3);
    lVar4 = fp_ftoi(fVar2);
    local_a = (int)lVar4;
    if (0xff < local_a) {
      local_a = 0xff;
    }
  }
  return local_a;
}

int get_fire_rate(void)

{
  int iVar1;
  
  iVar1 = fire_count * 5;
  if (0xff < iVar1) {
    iVar1 = 0xff;
  }
  return iVar1;
}

/* calc_city_score (Micropolis city assessment / score card): computes the 0..1000 city score. Base
   = (0x100 - avg(g_problem_table[0..6])/3)*4, clamped [0,1000], then multiplicative FFP penalties:
   x~0.85 per capped RCI sector (g_res/com/ind_cap), linear road_effect deficit (<0x20),
   police_effect/fire_effect shortfall (<1000), and extreme demand valves (g_*_valve < -1000). Feeds
   the yearly evaluation dialog. */

void calc_city_score(void)

{
  short sVar1;
  int iVar4;
  float fVar2;
  long lVar3;
  long a;
  int iVar5;
  float fVar6;
  float fVar7;
  float local_a;
  
  sVar1 = city_score;
  iVar4 = 0;
  for (iVar5 = 0; iVar5 < 7; iVar5 = iVar5 + 1) {
    iVar4 = *(int *)((long)g_problem_table + (long)(iVar5 * 2)) + iVar4;
  }
  iVar4 = iVar4 / 3;
  if (0x100 < iVar4) {
    iVar4 = 0x100;
  }
  iVar4 = (0x100 - iVar4) * 4;
  if (1000 < iVar4) {
    iVar4 = 1000;
  }
  if (iVar4 < 0) {
    iVar4 = 0;
  }
  if (g_res_cap != NO) {
    fVar6 = -5.404409e+15;
    fVar2 = fp_itof((long)iVar4);
    fVar2 = fp_mul(fVar2,fVar6);
    lVar3 = fp_ftoi(fVar2);
    iVar4 = (int)lVar3;
  }
  if (g_com_cap != NO) {
    fVar6 = -5.404409e+15;
    fVar2 = fp_itof((long)iVar4);
    fVar2 = fp_mul(fVar2,fVar6);
    lVar3 = fp_ftoi(fVar2);
    iVar4 = (int)lVar3;
  }
  if (g_ind_cap != NO) {
    fVar6 = -5.404409e+15;
    fVar2 = fp_itof((long)iVar4);
    fVar2 = fp_mul(fVar2,fVar6);
    lVar3 = fp_ftoi(fVar2);
    iVar4 = (int)lVar3;
  }
  if (road_effect < 0x20) {
    iVar4 = iVar4 - (0x20 - road_effect);
  }
  if (police_effect < 1000) {
    fVar7 = -2.7200762e+23;
    fVar6 = -6.3659697e-22;
    fVar2 = fp_itof((long)police_effect);
    fVar2 = fp_div(fVar2,fVar6);
    fVar2 = fp_add(fVar2,fVar7);
    fVar6 = fp_itof((long)iVar4);
    fVar2 = fp_mul(fVar6,fVar2);
    lVar3 = fp_ftoi(fVar2);
    iVar4 = (int)lVar3;
  }
  if (fire_effect < 1000) {
    fVar7 = -2.7200762e+23;
    fVar6 = -6.3659697e-22;
    fVar2 = fp_itof((long)fire_effect);
    fVar2 = fp_div(fVar2,fVar6);
    fVar2 = fp_add(fVar2,fVar7);
    fVar6 = fp_itof((long)iVar4);
    fVar2 = fp_mul(fVar6,fVar2);
    lVar3 = fp_ftoi(fVar2);
    iVar4 = (int)lVar3;
  }
  if (g_res_valve < -1000) {
    fVar6 = -5.404409e+15;
    fVar2 = fp_itof((long)iVar4);
    fVar2 = fp_mul(fVar2,fVar6);
    lVar3 = fp_ftoi(fVar2);
    iVar4 = (int)lVar3;
  }
  if (g_com_valve < -1000) {
    fVar6 = -5.404409e+15;
    fVar2 = fp_itof((long)iVar4);
    fVar2 = fp_mul(fVar2,fVar6);
    lVar3 = fp_ftoi(fVar2);
    iVar4 = (int)lVar3;
  }
  if (g_ind_valve < -1000) {
    fVar6 = -5.404409e+15;
    fVar2 = fp_itof((long)iVar4);
    fVar2 = fp_mul(fVar2,fVar6);
    lVar3 = fp_ftoi(fVar2);
    iVar4 = (int)lVar3;
  }
  if ((city_pop == 0) || (city_pop_delta == 0)) {
    local_a = -9.10844e-44;
  }
  else if (city_pop_delta == city_pop) {
    local_a = -9.10844e-44;
  }
  else if (city_pop_delta < 1) {
    if (city_pop_delta < 0) {
      fVar7 = -9.10844e-44;
      fVar2 = fp_itof(city_pop - city_pop_delta);
      fVar6 = fp_itof(city_pop_delta);
      fVar2 = fp_div(fVar6,fVar2);
      local_a = fp_add(fVar2,fVar7);
    }
  }
  else {
    fVar7 = -9.10844e-44;
    fVar2 = fp_itof(city_pop);
    fVar6 = fp_itof(city_pop_delta);
    fVar2 = fp_div(fVar6,fVar2);
    local_a = fp_add(fVar2,fVar7);
  }
  fVar2 = fp_itof((long)iVar4);
  fVar2 = fp_mul(fVar2,local_a);
  lVar3 = fp_ftoi(fVar2);
  iVar4 = (int)lVar3;
  if (1000 < iVar4) {
    iVar4 = 1000;
  }
  if (iVar4 < 0) {
    iVar4 = 0;
  }
  city_score = iVar4 + city_score >> 1;
  if (g_total_zone_count != 0) {
    lVar3 = g_total_zone_count;
    a = lmul((long)city_score,g_powered_zone_count);
    lVar3 = ldiv(a,lVar3);
    city_score = (short)lVar3;
  }
  city_score_delta = city_score - sVar1;
  return;
}

void eval_vote(void)

{
  short sVar1;
  int i;
  int yes;
  int no;
  short score;
  
  score = city_score;
  yes = 0;
  no = 0;
  for (i = 0; i < 100; i = i + 1) {
    sVar1 = Rand(1000);
    if (sVar1 < score) {
      yes = yes + 1;
    }
    else {
      no = no + 1;
    }
  }
  votes_yes = yes;
  votes_no = no;
  return;
}

void smooth_police_effect(void)

{
  smooth_coverage_map();
  smooth_coverage_map();
  smooth_coverage_map();
  memcpy((char *)g_fire_map_view,(char *)g_fire_map,0x186);
  g_new_map_flags[9] = 1;
  return;
}

/* growth_rate_scan: builds the RCI growth-rate overlay. Clears map_tem, then per 8x8 region
   computes the local growth rate from pop-density change into map_tem/map_tem2 (the
   Population-Growth minimap view + g_growth). task_yield for cooperative scheduling. */

void growth_rate_scan(void)

{
  int iVar1;
  long lVar2;
  long a;
  int iVar4;
  ulong uVar3;
  int iVar5;
  TILE_TYPE *pTVar6;
  byte *pbVar7;
  byte *pbVar8;
  long local_8;
  
  pbVar8 = map_tem2_ptrs[0];
  pbVar7 = pop_density_ptrs[0];
  pTVar6 = (TILE_TYPE *)map_col_ptrs[0];
  memset((char *)map_tem_ptrs[0],0,3000);
  task_yield(0);
  lVar2 = 0;
  a = 0;
  local_8 = 0;
  uVar3 = 0;
  while ((int)(uint)uVar3 < 0x78) {
    if (((uint)uVar3 & 0x1f) == 0x1f) {
      task_yield(0);
    }
    for (iVar5 = 0; iVar4 = (int)uVar3, iVar5 < 100; iVar5 = iVar5 + 1) {
      if ((*pTVar6 & 0x400) != DIRT) {
        sim_x = iVar4;
        sim_y = iVar5;
        iVar1 = get_tile_population(*pTVar6 & 0x3ff);
        iVar1 = iVar1 * 8;
        if (0xfe < iVar1) {
          iVar1 = 0xfe;
        }
        *(char *)(*(long *)((long)map_tem_ptrs + (long)((iVar4 >> 1) << 2)) + (long)(iVar5 >> 1)) =
             (char)iVar1;
        uVar3 = (ulong)iVar4;
        lVar2 = uVar3 + lVar2;
        a = iVar5 + a;
        local_8 = local_8 + 1;
      }
      pTVar6 = pTVar6 + 1;
    }
    uVar3 = (ulong)(iVar4 + 1);
  }
  smooth_map();
  smooth_map2();
  smooth_map();
  iVar5 = 3000;
  while (iVar5 != 0) {
    *pbVar7 = *pbVar8 * '\x02';
    pbVar7 = pbVar7 + 1;
    pbVar8 = pbVar8 + 1;
    iVar5 = iVar5 + -1;
  }
  calc_com_rate();
  if (local_8 == 0) {
    g_city_center_x = 0x3c;
    g_city_center_y = 0x32;
  }
  else {
    lVar2 = ldiv(lVar2,local_8);
    g_city_center_x = (short)lVar2;
    lVar2 = ldiv(a,local_8);
    g_city_center_y = (short)lVar2;
  }
  g_center_x = g_city_center_x >> 1;
  g_center_y = g_city_center_y >> 1;
  g_new_map_flags[3] = 1;
  return;
}

int get_tile_population(TILE_TYPE tile)

{
  int iVar1;
  short sVar2;
  
  if (tile == FREEZ) {
    iVar1 = res_zone_pop();
  }
  else if ((int)tile < 0x1a7) {
    iVar1 = res_tile_density(tile);
  }
  else if ((int)tile < 0x264) {
    sVar2 = com_pop_level(tile);
    iVar1 = sVar2 << 3;
  }
  else if ((int)tile < 0x2b5) {
    sVar2 = ind_pop_level(tile);
    iVar1 = sVar2 << 3;
  }
  else {
    iVar1 = 0;
  }
  return iVar1;
}

/* pollution_landvalue_scan: builds the 60x50 pollution and land-value overlays in one sweep. Clears
   the terrain scratch, then per 60x50 cell computes pollution (traffic + industry + fire/radiation)
   and land value (distance-to-center + terrain + pollution + crime), producing g_pollution /
   g_land_value and their running averages. */

void pollution_landvalue_scan(void)

{
  char *pcVar1;
  byte bVar2;
  int iVar3;
  short sVar5;
  int iVar6;
  long lVar4;
  int iVar7;
  uint uVar8;
  int iVar9;
  uint uVar10;
  uint uVar11;
  byte *pbVar12;
  byte *pbVar13;
  int local_14;
  long local_12;
  undefined4 local_8;
  
  memset((char *)terrain_mem_ptrs[0],0,0x2ee);
  task_yield(0);
  local_12 = 0;
  local_14 = 0;
  for (uVar8 = 0; (int)uVar8 < 0x3c; uVar8 = uVar8 + 1) {
    if ((uVar8 & 0x1f) == 0x1f) {
      task_yield(0);
    }
    for (iVar9 = 0; iVar9 < 0x32; iVar9 = iVar9 + 1) {
      local_8 = 0;
      iVar6 = uVar8 * 2;
      while( true ) {
        iVar7 = iVar9 * 2;
        if ((int)(uVar8 * 2 + 1) < iVar6) break;
        for (; iVar7 <= iVar9 * 2 + 1; iVar7 = iVar7 + 1) {
          uVar11 = *(uint *)(*(long *)((long)map_col_ptrs + (long)(iVar6 << 2)) + (long)(iVar7 * 2))
                   & 0x3ff;
          if (uVar11 != 0) {
            if (uVar11 < 0x2c) {
              pcVar1 = (char *)(*(long *)((long)terrain_mem_ptrs + (long)(((int)uVar8 >> 1) << 2)) +
                               (long)(iVar9 >> 1));
              *pcVar1 = *pcVar1 + '\x0f';
            }
            else {
              sVar5 = get_tile_pollution(uVar11);
              iVar3 = sVar5 + local_8._2_2_;
              local_8 = CONCAT22(local_8._0_2_,iVar3);
              if (0x3f < uVar11) {
                local_8 = CONCAT22(local_8._0_2_ + 1,iVar3);
              }
            }
          }
        }
        iVar6 = iVar6 + 1;
      }
      if (local_8._2_2_ < 0) {
        local_8 = CONCAT22(local_8._0_2_,0xfa);
      }
      *(undefined1 *)(*(long *)((long)map_tem_ptrs + (long)(int)(uVar8 << 2)) + (long)iVar9) =
           (undefined1)local_8;
      if (local_8._0_2_ == 0) {
        *(undefined1 *)(*(long *)((long)land_value_ptrs + (long)(int)(uVar8 << 2)) + (long)iVar9) =
             0;
      }
      else {
        iVar6 = dist_to_center(uVar8,iVar9);
        iVar6 = ((uint)*(byte *)(*(long *)((long)g_terrain_ptrs + (long)(((int)uVar8 >> 1) << 2)) +
                                (long)(iVar9 >> 1)) + (0x22 - iVar6) * 4) -
                (uint)*(byte *)((long)iVar9 +
                               *(long *)((long)pollution_ptrs + (long)(int)(uVar8 << 2)));
        if (0xbe < *(byte *)((long)iVar9 + *(long *)((long)crime_ptrs + (long)(int)(uVar8 << 2)))) {
          iVar6 = iVar6 + -0x14;
        }
        if (0xfa < iVar6) {
          iVar6 = 0xfa;
        }
        if (iVar6 < 1) {
          iVar6 = 1;
        }
        *(char *)(*(long *)((long)land_value_ptrs + (long)(int)(uVar8 << 2)) + (long)iVar9) =
             (char)iVar6;
        local_12 = iVar6 + local_12;
        local_14 = local_14 + 1;
      }
    }
  }
  if (local_14 == 0) {
    g_landvalue_average = 0;
  }
  else {
    lVar4 = ldiv(local_12,(long)local_14);
    g_landvalue_average = (short)lVar4;
  }
  smooth_map();
  smooth_map2();
  uVar11 = 0;
  iVar9 = 0;
  lVar4 = 0;
  pbVar12 = map_tem_ptrs[0];
  pbVar13 = pollution_ptrs[0];
  for (uVar8 = 0; (int)uVar8 < 0x3c; uVar8 = uVar8 + 1) {
    if ((uVar8 & 0x1f) == 0x1f) {
      task_yield(0);
    }
    for (iVar6 = 0; iVar6 < 0x32; iVar6 = iVar6 + 1) {
      bVar2 = *pbVar12;
      *pbVar13 = bVar2;
      uVar10 = (uint)bVar2;
      if (uVar10 != 0) {
        iVar9 = iVar9 + 1;
        lVar4 = (int)uVar10 + lVar4;
        if (uVar11 < uVar10) {
          g_pollution_max_loc._0_2_ = uVar8 * 2;
          g_pollution_max_loc._2_2_ = iVar6 * 2;
          uVar11 = uVar10;
        }
      }
      pbVar12 = pbVar12 + 1;
      pbVar13 = pbVar13 + 1;
    }
  }
  if (iVar9 == 0) {
    g_pollution_average = 0;
  }
  else {
    lVar4 = ldiv(lVar4,(long)iVar9);
    g_pollution_average = (short)lVar4;
  }
  smooth_pollution_map();
  g_new_map_flags[5] = 1;
  g_new_map_flags[7] = 1;
  return;
}

short get_tile_pollution(int tile)

{
  short sVar1;
  
  if (tile < 0xd0) {
    if (tile < 0x90) {
      if (tile < 0x50) {
        if (tile < 0x40) {
          if (0x38 < tile) {
            return 0x3c;
          }
          if (0x33 < tile) {
            return -0x28;
          }
        }
        sVar1 = 0;
      }
      else {
        sVar1 = 10;
      }
    }
    else {
      sVar1 = 0x19;
    }
  }
  else if (tile < 0x26d) {
    sVar1 = 0;
  }
  else if (tile < 0x2b5) {
    sVar1 = 0x32;
  }
  else if (tile < 0x2f9) {
    sVar1 = 0x3c;
  }
  else {
    sVar1 = 0;
  }
  return sVar1;
}

int dist_to_center(int x,int y)

{
  int iVar1;
  int iVar2;
  
  if (g_center_x < x) {
    iVar1 = x - g_center_x;
  }
  else {
    iVar1 = g_center_x - x;
  }
  if (g_center_y < y) {
    iVar2 = y - g_center_y;
  }
  else {
    iVar2 = g_center_y - y;
  }
  iVar2 = iVar2 + iVar1;
  if (0x20 < iVar2) {
    iVar2 = 0x20;
  }
  return iVar2;
}

/* crime_scan (Micropolis CrimeScan): builds the 60x50 crime overlay (g_crime via crime_ptrs). Runs
   smooth_police_map x3 to spread police coverage, then per cell crime = f(pop_density, land_value,
   police); accumulates the city crime average + worst-crime location for the yearly evaluation. */

void crime_scan(void)

{
  int iVar1;
  long lVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  byte *pbVar6;
  byte *pbVar7;
  byte *pbVar8;
  
  pbVar8 = crime_ptrs[0];
  pbVar6 = land_value_ptrs[0];
  pbVar7 = pop_density_ptrs[0];
  smooth_police_map();
  smooth_police_map();
  smooth_police_map();
  lVar2 = 0;
  iVar1 = 0;
  for (uVar3 = 0; (int)uVar3 < 0x3c; uVar3 = uVar3 + 1) {
    if ((uVar3 & 0x1f) == 0x1f) {
      task_yield(0);
    }
    for (iVar4 = 0; iVar4 < 0x32; iVar4 = iVar4 + 1) {
      if (*pbVar6 == 0) {
        *pbVar8 = 0;
      }
      else {
        iVar1 = iVar1 + 1;
        iVar5 = (uint)*pbVar7 + (0x80 - (uint)*pbVar6);
        if (300 < iVar5) {
          iVar5 = 300;
        }
        iVar5 = iVar5 - *(int *)((long)g_police_map +
                                (long)((iVar4 >> 2) * 2) + (long)(((int)uVar3 >> 2) * 0x1a));
        if (0xfa < iVar5) {
          iVar5 = 0xfa;
        }
        if (iVar5 < 0) {
          iVar5 = 0;
        }
        *pbVar8 = (byte)iVar5;
        lVar2 = iVar5 + lVar2;
      }
      pbVar8 = pbVar8 + 1;
      pbVar7 = pbVar7 + 1;
      pbVar6 = pbVar6 + 1;
    }
  }
  if (iVar1 == 0) {
    g_crime_average = 0;
  }
  else {
    lVar2 = ldiv(lVar2,(long)iVar1);
    g_crime_average = (short)lVar2;
  }
  task_yield(0);
  memcpy((char *)g_police_map_view,(char *)g_police_map,0x186);
  g_new_map_flags[6] = 1;
  g_new_map_flags[8] = 1;
  return;
}

void smooth_pollution_map(void)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  byte *pbVar4;
  byte *pbVar5;
  
  pbVar4 = terrain_mem_ptrs[0];
  pbVar5 = g_terrain_ptrs[0];
  for (uVar2 = 0; (int)uVar2 < 0x1e; uVar2 = uVar2 + 1) {
    if ((uVar2 & 0xf) == 0xf) {
      task_yield(0);
    }
    for (iVar3 = 0; iVar3 < 0x19; iVar3 = iVar3 + 1) {
      uVar1 = 0;
      if (uVar2 != 0) {
        uVar1 = (uint)*(byte *)((long)iVar3 +
                               *(long *)((long)terrain_mem_ptrs + (long)(int)((uVar2 - 1) * 4)));
      }
      if ((int)uVar2 < 0x1d) {
        uVar1 = *(byte *)((long)iVar3 +
                         *(long *)((long)terrain_mem_ptrs + (long)(int)((uVar2 + 1) * 4))) + uVar1;
      }
      if (iVar3 != 0) {
        uVar1 = *(byte *)(*(long *)((long)terrain_mem_ptrs + (long)(int)(uVar2 << 2)) +
                         (long)(iVar3 + -1)) + uVar1;
      }
      if (iVar3 < 0x18) {
        uVar1 = *(byte *)(*(long *)((long)terrain_mem_ptrs + (long)(int)(uVar2 << 2)) +
                         (long)(iVar3 + 1)) + uVar1;
      }
      *pbVar5 = (byte)((int)((uint)*pbVar4 + ((int)uVar1 >> 2)) >> 1);
      pbVar4 = pbVar4 + 1;
      pbVar5 = pbVar5 + 1;
    }
  }
  return;
}

void smooth_map(void)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  byte *pbVar4;
  byte *pbVar5;
  
  pbVar4 = map_tem_ptrs[0];
  pbVar5 = map_tem2_ptrs[0];
  for (uVar2 = 0; (int)uVar2 < 0x3c; uVar2 = uVar2 + 1) {
    if ((uVar2 & 0x1f) == 0x1f) {
      task_yield(0);
    }
    for (iVar3 = 0; iVar3 < 0x32; iVar3 = iVar3 + 1) {
      uVar1 = 0;
      if (uVar2 != 0) {
        uVar1 = (uint)*(byte *)((long)iVar3 +
                               *(long *)((long)map_tem_ptrs + (long)(int)((uVar2 - 1) * 4)));
      }
      if ((int)uVar2 < 0x3b) {
        uVar1 = *(byte *)((long)iVar3 + *(long *)((long)map_tem_ptrs + (long)(int)((uVar2 + 1) * 4))
                         ) + uVar1;
      }
      if (iVar3 != 0) {
        uVar1 = *(byte *)(*(long *)((long)map_tem_ptrs + (long)(int)(uVar2 << 2)) +
                         (long)(iVar3 + -1)) + uVar1;
      }
      if (iVar3 < 0x31) {
        uVar1 = *(byte *)(*(long *)((long)map_tem_ptrs + (long)(int)(uVar2 << 2)) +
                         (long)(iVar3 + 1)) + uVar1;
      }
      *pbVar5 = (byte)((int)(uVar1 + *pbVar4) >> 2);
      pbVar4 = pbVar4 + 1;
      pbVar5 = pbVar5 + 1;
    }
  }
  return;
}

void smooth_map2(void)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  byte *pbVar4;
  byte *pbVar5;
  
  pbVar4 = map_tem_ptrs[0];
  pbVar5 = map_tem2_ptrs[0];
  for (uVar2 = 0; (int)uVar2 < 0x3c; uVar2 = uVar2 + 1) {
    if ((uVar2 & 0x1f) == 0x1f) {
      task_yield(0);
    }
    for (iVar3 = 0; iVar3 < 0x32; iVar3 = iVar3 + 1) {
      uVar1 = 0;
      if (uVar2 != 0) {
        uVar1 = (uint)*(byte *)((long)iVar3 +
                               *(long *)((long)map_tem2_ptrs + (long)(int)((uVar2 - 1) * 4)));
      }
      if ((int)uVar2 < 0x3b) {
        uVar1 = *(byte *)((long)iVar3 +
                         *(long *)((long)map_tem2_ptrs + (long)(int)((uVar2 + 1) * 4))) + uVar1;
      }
      if (iVar3 != 0) {
        uVar1 = *(byte *)(*(long *)((long)map_tem2_ptrs + (long)(int)(uVar2 << 2)) +
                         (long)(iVar3 + -1)) + uVar1;
      }
      if (iVar3 < 0x31) {
        uVar1 = *(byte *)(*(long *)((long)map_tem2_ptrs + (long)(int)(uVar2 << 2)) +
                         (long)(iVar3 + 1)) + uVar1;
      }
      *pbVar4 = (byte)((int)(uVar1 + *pbVar5) >> 2);
      pbVar4 = pbVar4 + 1;
      pbVar5 = pbVar5 + 1;
    }
  }
  return;
}

void smooth_coverage_map(void)

{
  uint uVar1;
  int iVar2;
  int iVar3;
  short *psVar4;
  CITY_HEADER *pCVar5;
  
  psVar4 = g_fire_map;
  pCVar5 = &cityfile_buf;
  for (uVar1 = 0; (int)uVar1 < 0xf; uVar1 = uVar1 + 1) {
    if ((uVar1 & 7) == 7) {
      task_yield(0);
    }
    for (iVar2 = 0; iVar2 < 0xd; iVar2 = iVar2 + 1) {
      iVar3 = 0;
      if (uVar1 != 0) {
        iVar3 = *(int *)((long)g_fire_map + (long)(iVar2 * 2) + (long)(int)((uVar1 - 1) * 0x1a));
      }
      if ((int)uVar1 < 0xe) {
        iVar3 = *(int *)((long)g_fire_map + (long)(iVar2 * 2) + (long)(int)((uVar1 + 1) * 0x1a)) +
                iVar3;
      }
      if (iVar2 != 0) {
        iVar3 = *(int *)((long)g_fire_map + (long)((iVar2 + -1) * 2) + (long)(int)(uVar1 * 0x1a)) +
                iVar3;
      }
      if (iVar2 < 0xc) {
        iVar3 = *(int *)((long)g_fire_map + (long)((iVar2 + 1) * 2) + (long)(int)(uVar1 * 0x1a)) +
                iVar3;
      }
      pCVar5->version = *psVar4 + (iVar3 >> 2) >> 1;
      psVar4 = psVar4 + 1;
      pCVar5 = (CITY_HEADER *)pCVar5->name;
    }
  }
  memcpy((char *)g_fire_map,(char *)&cityfile_buf,0x186);
  return;
}

void smooth_police_map(void)

{
  uint uVar1;
  int iVar2;
  int iVar3;
  short *psVar4;
  CITY_HEADER *pCVar5;
  
  psVar4 = g_police_map;
  pCVar5 = &cityfile_buf;
  for (uVar1 = 0; (int)uVar1 < 0xf; uVar1 = uVar1 + 1) {
    if ((uVar1 & 7) == 7) {
      task_yield(0);
    }
    for (iVar2 = 0; iVar2 < 0xd; iVar2 = iVar2 + 1) {
      iVar3 = 0;
      if (uVar1 != 0) {
        iVar3 = *(int *)((long)g_police_map + (long)(iVar2 * 2) + (long)(int)((uVar1 - 1) * 0x1a));
      }
      if ((int)uVar1 < 0xe) {
        iVar3 = *(int *)((long)g_police_map + (long)(iVar2 * 2) + (long)(int)((uVar1 + 1) * 0x1a)) +
                iVar3;
      }
      if (iVar2 != 0) {
        iVar3 = *(int *)((long)g_police_map + (long)((iVar2 + -1) * 2) + (long)(int)(uVar1 * 0x1a))
                + iVar3;
      }
      if (iVar2 < 0xc) {
        iVar3 = *(int *)((long)g_police_map + (long)((iVar2 + 1) * 2) + (long)(int)(uVar1 * 0x1a)) +
                iVar3;
      }
      pCVar5->version = *psVar4 + (iVar3 >> 2) >> 1;
      psVar4 = psVar4 + 1;
      pCVar5 = (CITY_HEADER *)pCVar5->name;
    }
  }
  memcpy((char *)g_police_map,(char *)&cityfile_buf,0x186);
  return;
}

void calc_com_rate(void)

{
  short sVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  short *psVar6;
  
  sVar1 = res_pop;
  psVar6 = g_com_rate_map;
  for (uVar3 = 0; (int)uVar3 < 0xf; uVar3 = uVar3 + 1) {
    if ((uVar3 & 7) == 7) {
      task_yield(0);
    }
    for (iVar4 = 0; iVar4 < 0xd; iVar4 = iVar4 + 1) {
      iVar5 = g_city_center_x - uVar3;
      if (iVar5 < 0) {
        iVar5 = -iVar5;
      }
      iVar2 = sVar1 / 300;
      if (0x1e < iVar2) {
        iVar2 = 0x1e;
      }
      iVar2 = iVar2 * (0xf - iVar5);
      if (500 < iVar2) {
        iVar2 = 500;
      }
      *psVar6 = iVar2;
      psVar6 = psVar6 + 1;
    }
  }
  return;
}

/* init_map_pointers: build column-pointer tables. map_col_ptrs[0..119]=&sim_map[x*100] (120x100
   main map); also 60-col pointer tables for the 60x50 half-size overlay maps
   (pop/traffic/pollution/landvalue/crime/...
   @0x6d9e6,0x6e59e,0x6f156,0x6fd0e,0x708c6,0x75fcc,0x76f6c). */

void init_map_pointers(void)

{
  int i;
  int offs;
  
  offs = 0;
  for (i = 0; i < 120; i = i + 1) {
    *(long *)((long)map_col_ptrs + (long)(i << 2)) = (long)sim_map + (long)(offs * 2);
    offs = offs + 100;
  }
  offs = 0;
  for (i = 0; i < 60; i = i + 1) {
    *(byte **)((long)pop_density_ptrs + (long)(i << 2)) = g_pop_density + offs;
    *(byte **)((long)traffic_density_ptrs + (long)(i << 2)) = g_traffic_density + offs;
    *(byte **)((long)pollution_ptrs + (long)(i << 2)) = g_pollution + offs;
    *(byte **)((long)land_value_ptrs + (long)(i << 2)) = g_land_value + offs;
    *(byte **)((long)crime_ptrs + (long)(i << 2)) = g_crime + offs;
    *(long *)((long)map_tem_ptrs + (long)(i << 2)) = (long)offs + 0x75fcc;
    *(long *)((long)map_tem2_ptrs + (long)(i << 2)) = (long)offs + 0x76f6c;
    offs = offs + 50;
  }
  offs = 0;
  for (i = 0; i < 30; i = i + 1) {
    *(byte **)((long)g_terrain_ptrs + (long)(i << 2)) = g_terrain_mem + offs;
    *(long *)((long)terrain_mem_ptrs + (long)(i << 2)) = (long)offs + 0x77f0c;
    offs = offs + 25;
  }
  return;
}

/* process_map_tile: per-zone-tile handler invoked by map_scan for zone tiles. Bumps
   g_total_zone_count, updates the tile power bit (update_tile_power -> g_powered_zone_count), then
   dispatches by cur_tile range: <0x1a2 do_road_tile (also handles residential zones), <0x1a7
   do_service_zone (police/fire/stadium), <0x264 do_commercial, <0x2b6 do_industrial, else the
   special zones (seaport/airport/coal/nuclear). */

void process_map_tile(void)

{
  short powered;
  
  g_total_zone_count = g_total_zone_count + 1;
  powered = update_tile_power();
  if (powered != 0) {
    g_powered_zone_count = g_powered_zone_count + 1;
  }
  if ((int)cur_tile < 0x2b6) {
    if ((int)cur_tile < 0x1a2) {
      do_road_tile(powered);
    }
    else if ((int)cur_tile < 0x1a7) {
      do_service_zone();
    }
    else if ((int)cur_tile < 0x264) {
      do_commercial(powered);
    }
    else {
      do_industrial(powered);
    }
  }
  else {
    do_special_zone(powered);
  }
  return;
}

void do_service_zone(void)

{
  short sVar1;
  
  if (cur_tile == CHURCH) {
    church_count = church_count + 1;
    if ((sim_clock & 0xfU) == 0) {
      draw_zone_area(CHURCH,3);
    }
    if (g_need_church == -1) {
      sVar1 = Rand(0x14);
      if (sVar1 == 0) {
        drop_service_effect(0xf0);
      }
    }
  }
  else if (cur_tile == HOSPITAL) {
    hospital_count = hospital_count + 1;
    if ((sim_clock & 0xfU) == 0) {
      draw_zone_area(HOSPITAL,3);
    }
    if (g_need_hospital == -1) {
      sVar1 = Rand(0x14);
      if (sVar1 == 0) {
        drop_service_effect(0xf0);
      }
    }
  }
  return;
}

void draw_road_traffic(int powered)

{
  uint uVar1;
  
  if ((0x270 < (int)cur_tile) &&
     (uVar1 = (int)(cur_tile - IZB) >> 3 & 7,
     *(int *)((long)traffic_anim_valid + (long)(int)(uVar1 * 2)) != 0)) {
    if (powered == 0) {
      if (*(int *)((long)traffic_cell1_base_tile + (long)(int)(uVar1 * 2)) <
          (int)(*(uint *)(*(long *)((long)map_col_ptrs +
                                   (long)((*(int *)((long)traffic_cell1_dx + (long)(int)(uVar1 * 2))
                                          + sim_x) * 4)) +
                         (long)((*(int *)((long)traffic_cell1_dy + (long)(int)(uVar1 * 2)) + sim_y)
                               * 2)) & 0x3ff)) {
        *(int *)(*(long *)((long)map_col_ptrs +
                          (long)((*(int *)((long)traffic_cell1_dx + (long)(int)(uVar1 * 2)) + sim_x)
                                * 4)) +
                (long)((*(int *)((long)traffic_cell1_dy + (long)(int)(uVar1 * 2)) + sim_y) * 2)) =
             *(int *)((long)traffic_cell1_base_tile + (long)(int)(uVar1 * 2)) + 0x6000;
        *(int *)(*(long *)((long)map_col_ptrs +
                          (long)((*(int *)((long)traffic_cell2_dx + (long)(int)(uVar1 * 2)) + sim_x)
                                * 4)) +
                (long)((*(int *)((long)traffic_cell2_dy + (long)(int)(uVar1 * 2)) + sim_y) * 2)) =
             *(int *)((long)traffic_cell2_base_tile + (long)(int)(uVar1 * 2)) + 0x6000;
      }
    }
    else if ((*(uint *)(*(long *)((long)map_col_ptrs +
                                 (long)((*(int *)((long)traffic_cell1_dx + (long)(int)(uVar1 * 2)) +
                                        sim_x) * 4)) +
                       (long)((*(int *)((long)traffic_cell1_dy + (long)(int)(uVar1 * 2)) + sim_y) *
                             2)) & 0x3ff) ==
             *(uint *)((long)traffic_cell1_base_tile + (long)(int)(uVar1 * 2))) {
      *(uint *)(*(long *)((long)map_col_ptrs +
                         (long)((*(int *)((long)traffic_cell1_dx + (long)(int)(uVar1 * 2)) + sim_x)
                               * 4)) +
               (long)((*(int *)((long)traffic_cell1_dy + (long)(int)(uVar1 * 2)) + sim_y) * 2)) =
           *(int *)((long)traffic_cell1_anim_tile + (long)(int)(uVar1 * 2)) + 0x6b54U | 0x8000;
      *(uint *)(*(long *)((long)map_col_ptrs +
                         (long)((*(int *)((long)traffic_cell2_dx + (long)(int)(uVar1 * 2)) + sim_x)
                               * 4)) +
               (long)((*(int *)((long)traffic_cell2_dy + (long)(int)(uVar1 * 2)) + sim_y) * 2)) =
           *(int *)((long)traffic_cell2_anim_tile + (long)(int)(uVar1 * 2)) + 0x6b54U | 0x8000;
    }
  }
  return;
}

/* do_industrial (Micropolis DoIndustrial): industrial-zone tile handler (tiles 0x264-0x2b5).
   draw_road_traffic, counts ind_zone_count, adds population (ind_pop_level -> ind_pop), rolls
   traffic (make_traffic(2)=industrial dest); no route -> do_ind_out decline, else 1-in-8
   eval_industrial adjusts g_ind_valve. */

void do_industrial(int powered)

{
  short value;
  short sVar1;
  int seed;
  uint uVar2;
  int local_8;
  
  ind_zone_count = ind_zone_count + 1;
  draw_road_traffic(powered);
  value = ind_pop_level(cur_tile);
  ind_pop = value + ind_pop;
  sVar1 = Rand(5);
  if (sVar1 < value) {
    seed = make_traffic(2);
  }
  else {
    seed = 1;
  }
  if (seed == -1) {
    sVar1 = Rand(1);
    do_ind_out(value,sVar1);
  }
  else {
    uVar2 = srand(seed);
    if ((uVar2 & 7) == 0) {
      sVar1 = eval_industrial(seed);
      local_8 = g_ind_valve + sVar1;
      if (powered == 0) {
        local_8 = -500;
      }
      if ((-0x15e < local_8) && (sVar1 = srand(seed), sVar1 < local_8 + -0x670c)) {
        sVar1 = Rand(1);
        plop_ind_zone(value,sVar1);
        return;
      }
      if ((local_8 < 0x15e) && (sVar1 = srand(seed), local_8 + 0x670c < sVar1)) {
        sVar1 = Rand(1);
        do_ind_out(value,sVar1);
      }
    }
  }
  return;
}

/* do_commercial (Micropolis DoCommercial): commercial-zone tile handler (tiles 0x1a7-0x263). Counts
   com_zone_count, adds the zone population (com_pop_level -> com_pop), rolls traffic
   (make_traffic(1)=commercial dest); if no route (-1) it declines via do_com_out(value,
   land_value), else 1-in-8 evaluates growth and nudges g_com_valve. */

void do_commercial(int powered)

{
  short value;
  short sVar2;
  ulong uVar1;
  uint uVar3;
  short sVar4;
  undefined4 unaff_D3;
  short seed;
  int local_6;
  
  seed = (short)((ulong)unaff_D3 >> 0x10);
  com_zone_count = com_zone_count + 1;
  value = com_pop_level(cur_tile);
  com_pop = value + com_pop;
  sVar2 = Rand(5);
  if (sVar2 < value) {
    sVar2 = make_traffic(1);
  }
  else {
    sVar2 = 1;
  }
  if (sVar2 == -1) {
    uVar1 = eval_land_value();
    do_com_out(value,(short)uVar1);
  }
  else {
    uVar3 = srand(seed);
    if ((uVar3 & 7) == 0) {
      sVar4 = eval_commercial(sVar2);
      local_6 = sVar4 + g_com_valve;
      if (powered == 0) {
        local_6 = -500;
      }
      if (((sVar2 != 0) && (-0x15e < local_6)) && (sVar2 = srand(seed), sVar2 < local_6 + -0x670c))
      {
        uVar1 = eval_land_value();
        plop_com_zone(value,(short)uVar1);
        return;
      }
      if ((local_6 < 350) && (sVar2 = srand(seed), local_6 + 26380 < sVar2)) {
        uVar1 = eval_land_value();
        do_com_out(value,(short)uVar1);
      }
    }
  }
  return;
}

/* do_road_tile (Micropolis DoResidential): RESIDENTIAL-zone tile handler (dispatched from
   process_map_tile for tiles < COMBASE 0x1a2). Counts res_zone_count, adds population (res_zone_pop
   for full zones / res_tile_density per tile -> res_pop), rolls traffic
   (make_traffic(0)=residential dest); on no-route declines via do_res path, else evaluates growth.
   (Name is a misnomer - roads/rail are handled by do_road in map_scan; this is the residential
   handler.) */

void do_road_tile(int powered)

{
  short sVar2;
  ulong uVar1;
  uint uVar3;
  short sVar4;
  int local_8;
  int local_6;
  
  res_zone_count = res_zone_count + 1;
  if (cur_tile == FREEZ) {
    local_6 = res_zone_pop();
  }
  else {
    local_6 = res_tile_density(cur_tile);
  }
  res_pop = local_6 + res_pop;
  sVar2 = Rand(0x23);
  if (sVar2 < local_6) {
    sVar2 = make_traffic(0);
  }
  else {
    sVar2 = 1;
  }
  if (sVar2 == -1) {
    uVar1 = eval_land_value();
    build_zone(local_6,(int)uVar1);
  }
  else {
    if ((cur_tile != FREEZ) && (uVar3 = srand(sVar2), (uVar3 & 7) != 0)) {
      return;
    }
    sVar4 = eval_residential();
    local_8 = sVar4 + g_res_valve;
    if (powered == 0) {
      local_8 = -500;
    }
    if ((-0x15e < local_8) && (sVar4 = srand(sVar2), sVar4 < local_8 + -0x670c)) {
      if ((local_6 == 0) && (sVar2 = Rand(3), sVar2 == 0)) {
        set_road_traffic_tile();
        return;
      }
      uVar1 = eval_land_value();
      grow_residential(local_6,(short)uVar1);
      return;
    }
    if ((local_8 < 0x15e) && (sVar2 = srand(sVar2), local_8 + 0x670c < sVar2)) {
      uVar1 = eval_land_value();
      build_zone(local_6,(int)uVar1);
    }
  }
  return;
}

void set_road_traffic_tile(void)

{
  if (g_need_church < 1) {
    if (0 < g_need_hospital) {
      drop_service_effect(0x195);
      g_need_hospital = 0;
    }
  }
  else {
    drop_service_effect(0x19e);
    g_need_church = 0;
  }
  return;
}

ulong eval_land_value(void)

{
  byte *pbVar1;
  int iVar2;
  ulong uVar3;
  
  pbVar1 = (byte *)(*(long *)((long)pollution_ptrs + (long)((sim_x >> 1) << 2)) + (long)(sim_y >> 1)
                   );
  iVar2 = (uint)*(byte *)(*(long *)((long)land_value_ptrs + (long)((sim_x >> 1) << 2)) +
                         (long)(sim_y >> 1)) - (uint)*pbVar1;
  if (iVar2 < 0x1e) {
    uVar3 = (ulong)pbVar1 & 0xffff0000;
  }
  else if (iVar2 < 0x50) {
    uVar3 = 1;
  }
  else if (iVar2 < 0x96) {
    uVar3 = 2;
  }
  else {
    uVar3 = 3;
  }
  return uVar3;
}

void grow_residential(int pop,short land_value)

{
  if (*(byte *)(*(long *)((long)pollution_ptrs + (long)((sim_x >> 1) << 2)) + (long)(sim_y >> 1)) <
      0x81) {
    if (cur_tile == FREEZ) {
      if (pop < 8) {
        eval_lot(land_value);
        adjust_rog(1);
      }
      else if (0x40 < *(byte *)(*(long *)((long)pop_density_ptrs + (long)((sim_x >> 1) << 2)) +
                               (long)(sim_y >> 1))) {
        res_plop(0,land_value);
        adjust_rog(8);
      }
    }
    else if (pop < 0x28) {
      res_plop((pop >> 3) + -1,land_value);
      adjust_rog(8);
    }
  }
  return;
}

void plop_com_zone(short value,short density)

{
  if ((value <= (int)(uint)*(byte *)(*(long *)((long)land_value_ptrs + (long)((sim_x >> 1) << 2)) +
                                    (long)(sim_y >> 1)) >> 5) && (value < 5)) {
    com_plop(value,density);
    adjust_rog(8);
  }
  return;
}

void plop_ind_zone(short value,short density)

{
  if (value < 4) {
    ind_plop(value,density);
    adjust_rog(8);
  }
  return;
}

void adjust_rog(int delta)

{
  int *piVar1;
  
  piVar1 = (int *)((long)g_rate_of_growth + (long)((sim_y >> 3) * 2) + (long)((sim_x >> 3) * 0x1a));
  *piVar1 = delta * 4 + *piVar1;
  return;
}

void build_zone(int value,int density)

{
  uint uVar1;
  short sVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  int y;
  
  if (value != 0) {
    if (value < 0x11) {
      if (value == 0x10) {
        adjust_rog(-8);
        uVar1 = get_power_bit(sim_x,sim_y);
        *(uint *)(*(long *)((long)map_col_ptrs + (long)(sim_x << 2)) + (long)(sim_y * 2)) =
             uVar1 | 0x74f4;
        for (uVar1 = sim_x - 1; (int)uVar1 <= sim_x + 1; uVar1 = uVar1 + 1) {
          for (iVar5 = sim_y + -1; iVar5 <= sim_y + 1; iVar5 = iVar5 + 1) {
            if ((*(uint *)(*(long *)((long)map_col_ptrs + (long)(int)(uVar1 << 2)) +
                          (long)(iVar5 * 2)) & 0x3ff) != 0xf4) {
              sVar2 = Rand(2);
              uVar4 = density + sVar2 + 0x70f9;
              uVar3 = get_power_bit(uVar1,iVar5);
              *(uint *)(*(long *)((long)map_col_ptrs + (long)(int)(uVar1 << 2)) + (long)(iVar5 * 2))
                   = uVar4 | uVar3;
            }
          }
        }
      }
      if (value < 0x10) {
        adjust_rog(-1);
        iVar5 = 0;
        for (uVar1 = sim_x - 1; (int)uVar1 <= sim_x + 1; uVar1 = uVar1 + 1) {
          for (y = sim_y + -1; y <= sim_y + 1; y = y + 1) {
            uVar4 = *(uint *)(*(long *)((long)map_col_ptrs + (long)(int)(uVar1 << 2)) +
                             (long)(y * 2)) & 0x3ff;
            if ((0xf8 < uVar4) && (uVar4 < 0x105)) {
              uVar4 = get_power_bit(uVar1,y);
              *(uint *)(*(long *)((long)map_col_ptrs + (long)(int)(uVar1 << 2)) + (long)(y * 2)) =
                   uVar4 | *(int *)((long)zone_fill_tile_order + (long)(iVar5 * 2)) + 0x70f0U;
              return;
            }
            iVar5 = iVar5 + 1;
          }
        }
      }
    }
    else {
      res_plop(value + -0x18 >> 3,density);
      adjust_rog(-8);
    }
  }
  return;
}

void do_com_out(int value,short density)

{
  if (value < 2) {
    if (value == 1) {
      drop_service_effect(0x1a7);
      adjust_rog(-8);
    }
  }
  else {
    com_plop(value + -2,density);
    adjust_rog(-8);
  }
  return;
}

void do_ind_out(int value,short density)

{
  if (value < 2) {
    if (value == 1) {
      drop_service_effect(0x264);
      adjust_rog(-8);
    }
  }
  else {
    ind_plop(value + -2,density);
    adjust_rog(-8);
  }
  return;
}

short res_tile_density(TILE_TYPE tile)

{
  return ((int)(tile - RZB) / 9 & 3U) * 8 + 0x10;
}

short com_pop_level(TILE_TYPE tile)

{
  int iVar1;
  
  if (tile == COMCLR) {
    iVar1 = 0;
  }
  else {
    iVar1 = ((int)(tile - CZB) / 9) % 5 + 1;
  }
  return iVar1;
}

short ind_pop_level(TILE_TYPE tile)

{
  int iVar1;
  
  if (tile == INDCLR) {
    iVar1 = 0;
  }
  else {
    iVar1 = ((int)(tile - IZB) / 9 & 3U) + 1;
  }
  return iVar1;
}

void eval_lot(int value)

{
  uint x;
  short sVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  short *psVar5;
  short *psVar6;
  uint uVar7;
  int local_6;
  
  local_6 = 0;
  iVar4 = 0;
  psVar5 = lot_scan_dx;
  psVar6 = lot_scan_dy;
  for (iVar3 = 1; iVar3 < 9; iVar3 = iVar3 + 1) {
    sVar1 = eval_lot_tile(*psVar5 + sim_x,*psVar6 + sim_y);
    if (sVar1 != 0) {
      if (iVar4 < sVar1) {
        iVar4 = sVar1;
        local_6 = iVar3;
      }
      if (sVar1 == iVar4) {
        sVar1 = Rand(7);
        if (sVar1 == 0) {
          local_6 = iVar3;
        }
      }
    }
    psVar5 = psVar5 + 1;
    psVar6 = psVar6 + 1;
  }
  if (local_6 != 0) {
    x = *(int *)((long)(local_6 * 2) + 0x5817e) + sim_x;
    iVar3 = *(int *)((long)(local_6 * 2) + 0x58190) + sim_y;
    sVar1 = Rand(2);
    uVar7 = value * 3 + sVar1 + 0x70f9;
    uVar2 = get_power_bit(x,iVar3);
    *(uint *)(*(long *)((long)map_col_ptrs + (long)(int)(x * 4)) + (long)(iVar3 * 2)) =
         uVar7 | uVar2;
  }
  return;
}

void res_plop(int value,int density)

{
  drop_service_effect((value + density * 4) * 9 + 0x105);
  return;
}

void com_plop(int value,int density)

{
  drop_service_effect((value + density * 5) * 9 + 0x1b0);
  return;
}

void ind_plop(int value,int density)

{
  drop_service_effect((value + density * 4) * 9 + 0x26d);
  return;
}

short eval_lot_tile(int x,int y)

{
  int x_00;
  int y_00;
  uint uVar1;
  int iVar2;
  BOOL BVar3;
  int iVar4;
  short *psVar5;
  short *psVar6;
  
  uVar1 = *(uint *)(*(long *)((long)map_col_ptrs + (long)(x << 2)) + (long)(y * 2)) & 0x3ff;
  if ((uVar1 == 0) || ((0xef < uVar1 && (uVar1 < 0xf9)))) {
    iVar2 = 1;
    psVar5 = lot_adj_dx4;
    psVar6 = lot_adj_dy4;
    for (iVar4 = 0; iVar4 < 4; iVar4 = iVar4 + 1) {
      x_00 = *psVar5 + x;
      y_00 = *psVar6 + y;
      BVar3 = in_map_bounds(x_00,y_00);
      if (((BVar3 != NO) &&
          (*(int *)(*(long *)((long)map_col_ptrs + (long)(x_00 * 4)) + (long)(y_00 * 2)) != 0)) &&
         ((*(uint *)(*(long *)((long)map_col_ptrs + (long)(x_00 * 4)) + (long)(y_00 * 2)) & 0x3ff) <
          0xcf)) {
        iVar2 = iVar2 + 1;
      }
      psVar5 = psVar5 + 1;
      psVar6 = psVar6 + 1;
    }
  }
  else {
    iVar2 = -1;
  }
  return iVar2;
}

short drop_service_effect(int base_tile)

{
  uint *puVar1;
  int y;
  uint uVar2;
  short sVar3;
  short sVar4;
  uint uVar5;
  int iVar6;
  
  sVar4 = sim_y;
  sVar3 = sim_x;
  iVar6 = 0;
  while( true ) {
    if (8 < iVar6) {
      for (iVar6 = 0; iVar6 < 9; iVar6 = iVar6 + 1) {
        uVar2 = *(int *)((long)zone3x3_dx + (long)(iVar6 * 2)) + sVar3;
        y = *(int *)((long)zone3x3_dy + (long)(iVar6 * 2)) + sVar4;
        uVar5 = get_power_bit(uVar2,y);
        *(uint *)(*(long *)((long)map_col_ptrs + (long)(int)(uVar2 * 4)) + (long)(y * 2)) =
             uVar5 | base_tile + 0x6000U;
        base_tile = base_tile + 1;
      }
      g_cur_tile_raw =
           *(TILE_TYPE *)(*(long *)((long)map_col_ptrs + (long)(sVar3 << 2)) + (long)(sVar4 * 2));
      update_tile_power();
      puVar1 = (uint *)(*(long *)((long)map_col_ptrs + (long)(sVar3 << 2)) + (long)(sVar4 * 2));
      *puVar1 = *puVar1 | 0x1400;
      return sVar4 * 2;
    }
    uVar2 = *(uint *)(*(long *)((long)map_col_ptrs +
                               (long)((*(int *)((long)zone3x3_dx + (long)(iVar6 * 2)) + sim_x) * 4))
                     + (long)((*(int *)((long)zone3x3_dy + (long)(iVar6 * 2)) + sim_y) * 2)) & 0x3ff
    ;
    if ((0x2f < uVar2) && (uVar2 < 0x40)) break;
    iVar6 = iVar6 + 1;
  }
  return 0;
}

short eval_residential(void)

{
  int iVar1;
  int in_stack_00000004;
  
  if (in_stack_00000004 < 0) {
    iVar1 = -3000;
  }
  else {
    iVar1 = (uint)*(byte *)(*(long *)((long)land_value_ptrs + (long)((sim_x >> 1) << 2)) +
                           (long)(sim_y >> 1)) -
            (uint)*(byte *)(*(long *)((long)pollution_ptrs + (long)((sim_x >> 1) << 2)) +
                           (long)(sim_y >> 1));
    if (iVar1 < 0) {
      iVar1 = 0;
    }
    else {
      iVar1 = iVar1 * 0x20;
    }
    if (6000 < iVar1) {
      iVar1 = 6000;
    }
    iVar1 = iVar1 + -3000;
  }
  return iVar1;
}

short eval_commercial(int traffic)

{
  short sVar1;
  
  if (traffic < 0) {
    sVar1 = -3000;
  }
  else {
    sVar1 = *(short *)((long)g_com_rate_map + (long)((sim_y >> 3) * 2) + (long)((sim_x >> 3) * 0x1a)
                      );
  }
  return sVar1;
}

short eval_industrial(int traffic)

{
  short sVar1;
  
  if (traffic < 0) {
    sVar1 = -1000;
  }
  else {
    sVar1 = 0;
  }
  return sVar1;
}

int res_zone_pop(void)

{
  uint uVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  
  iVar4 = 0;
  for (iVar2 = sim_x + -1; iVar2 <= sim_x + 1; iVar2 = iVar2 + 1) {
    for (iVar3 = sim_y + -1; iVar3 <= sim_y + 1; iVar3 = iVar3 + 1) {
      uVar1 = *(uint *)(*(long *)((long)map_col_ptrs + (long)(iVar2 << 2)) + (long)(iVar3 * 2)) &
              0x3ff;
      if ((0xf8 < uVar1) && (uVar1 < 0x105)) {
        iVar4 = iVar4 + 1;
      }
    }
  }
  return iVar4;
}

BOOL is_residential_tile(TILE_TYPE tile)

{
  BOOL BVar1;
  
  if (((int)tile < 0xf4) || (0x1a6 < (int)tile)) {
    BVar1 = NO;
  }
  else {
    BVar1 = YES;
  }
  return BVar1;
}

BOOL is_commercial_tile(TILE_TYPE tile)

{
  BOOL BVar1;
  
  if (((int)tile < 0x1a7) || (0x263 < (int)tile)) {
    BVar1 = NO;
  }
  else {
    BVar1 = YES;
  }
  return BVar1;
}

BOOL is_industrial_tile(TILE_TYPE tile)

{
  BOOL BVar1;
  
  if (((int)tile < 0x264) || (0x2b4 < (int)tile)) {
    BVar1 = NO;
  }
  else {
    BVar1 = YES;
  }
  return BVar1;
}

short update_tile_power(void)

{
  uint uVar1;
  TILE_TYPE TVar2;
  
  uVar1 = check_power();
  if (uVar1 == 0) {
    TVar2 = g_cur_tile_raw & 0x7fff;
  }
  else {
    TVar2 = g_cur_tile_raw | 0x8000;
  }
  *(TILE_TYPE *)(*(long *)((long)map_col_ptrs + (long)(sim_x << 2)) + (long)(sim_y * 2)) = TVar2;
  return uVar1;
}

/* pop_density_scan: builds the 60x50 population-density overlay (g_pop_density) from zone
   populations and distributes electrical power over the grid (clears g_power_map, walks the
   power_stack_x/y flood stack). Smoothed output drives land value, growth and RCI. task_yield for
   cooperative scheduling. */

void pop_density_scan(void)

{
  uint *puVar1;
  long lVar2;
  long lVar3;
  uint uVar4;
  ulong uVar5;
  uint uVar6;
  int iVar7;
  long lVar8;
  ulong uVar9;
  uint uVar10;
  uint uVar11;
  ulong uVar12;
  uint uVar13;
  int iVar14;
  int iVar15;
  byte *pbVar16;
  byte *pbVar17;
  ulong uVar18;
  
  memsetw(g_power_map,0,800);
  task_yield(0);
  pbVar16 = power_stack_x;
  pbVar17 = power_stack_y;
  uVar18 = (ulong)(uint)power_stack_num;
  uVar9 = 0;
  uVar12 = 0;
  lVar2 = (long)coal_plant_count;
  lVar3 = (long)nuclear_plant_count;
  lVar8 = 0;
  do {
    if ((long)uVar18 < 1) {
LAB_0003898c:
      power_stack_num = (short)uVar18;
      return;
    }
    uVar9 = CONCAT31((int3)(uVar9 >> 8),pbVar16[(int)uVar18]);
    uVar12 = CONCAT31((int3)(uVar12 >> 8),pbVar17[(int)uVar18]);
    uVar18 = uVar18 - 1;
    iVar14 = 4;
    do {
      lVar8 = lVar8 + 1;
      if (lVar3 * 2000 + lVar2 * 700 < lVar8) {
        if (g_message == MSG_NONE) {
          g_message = MSG_BROWNOUTS;
        }
        goto LAB_0003898c;
      }
      if ((char)lVar8 == -1) {
        task_yield(0);
      }
      iVar15 = (int)uVar12;
      if (iVar14 == 0) {
        uVar12 = (ulong)(iVar15 - 1);
        if (iVar15 < 1) {
          uVar12 = 0;
        }
      }
      else {
        iVar7 = (int)uVar9;
        if (iVar14 == 1) {
          uVar9 = (ulong)(iVar7 + 1U);
          iVar14 = 0;
          if (0x77 < (int)(iVar7 + 1U)) {
            uVar9 = 0x77;
          }
        }
        else if (iVar14 == 2) {
          uVar12 = (ulong)(iVar15 + 1U);
          iVar14 = 0;
          if (99 < (int)(iVar15 + 1U)) {
            uVar12 = 99;
          }
        }
        else {
          iVar14 = iVar14 + -3;
          if ((iVar14 == 0) && (uVar9 = (ulong)(iVar7 - 1), iVar7 < 1)) {
            uVar9 = 0;
          }
        }
      }
      uVar10 = (uint)uVar9;
      uVar6 = (uint)uVar12;
      iVar15 = (uVar6 * 8 + ((int)uVar10 >> 4)) * 2;
      uVar5 = CONCAT22(iVar15 >> 0xf,*(undefined2 *)((long)g_power_map + (long)iVar15)) |
              1LL << (uVar10 & 0xf);
      *(int *)((long)g_power_map + (long)iVar15) = (int)uVar5;
      iVar15 = 0;
      iVar7 = 0;
      while ((iVar7 < 4 && (iVar15 < 2))) {
        uVar11 = uVar10;
        if (iVar7 == 0) {
          uVar13 = uVar6 - 1;
          uVar4 = uVar6;
joined_r0x00038a48:
          if (0 < (int)uVar4) {
LAB_00038a4e:
            uVar5 = CONCAT22((int)(uVar5 >> 0x10),
                             *(undefined2 *)
                              ((long)g_power_map +
                              (long)(int)((uVar13 * 8 + ((int)uVar11 >> 4)) * 2)));
            if (((uVar5 & 1LL << (uVar11 & 0xf)) == 0) &&
               (puVar1 = (uint *)(*(long *)((long)map_col_ptrs + (long)(int)(uVar11 << 2)) +
                                 (long)(int)(uVar13 * 2)), uVar5 = (ulong)puVar1 & 0xffff0000,
               (*puVar1 & 0x4000) != 0)) {
              iVar15 = iVar15 + 1;
              iVar14 = iVar7;
            }
          }
        }
        else {
          uVar13 = uVar6;
          if (iVar7 == 1) {
            uVar11 = uVar10 + 1;
            if ((int)uVar11 < 0x78) goto LAB_00038a4e;
          }
          else if (iVar7 == 2) {
            uVar13 = uVar6 + 1;
            if ((int)(uVar6 + 1) < 100) goto LAB_00038a4e;
          }
          else {
            if (iVar7 == 3) {
              uVar11 = uVar10 - 1;
              uVar4 = uVar10;
              goto joined_r0x00038a48;
            }
            if (iVar7 == 4) goto LAB_00038a4e;
          }
        }
        iVar7 = iVar7 + 1;
      }
      if ((1 < iVar15) && ((int)uVar18 < 0xbb6)) {
        uVar18 = uVar18 + 1;
        pbVar16[(int)uVar18] = (byte)uVar9;
        pbVar17[(int)uVar18] = (byte)uVar12;
      }
    } while (iVar15 != 0);
  } while( true );
}

void push_power_stack(void)

{
  int iVar1;
  
  if (power_stack_num < 2998) {
    iVar1 = power_stack_num + 1;
    power_stack_num = iVar1;
    power_stack_x[iVar1] = (byte)sim_x;
    power_stack_y[iVar1] = (byte)sim_y;
  }
  return;
}

void set_power_bit(void)

{
  int iVar1;
  
  iVar1 = (sim_y * 8 + (sim_x >> 4)) * 2;
  *(uint *)((long)g_power_map + (long)iVar1) =
       *(uint *)((long)g_power_map + (long)iVar1) | (uint)(1LL << (sim_x & 0xfU));
  return;
}

uint check_power(void)

{
  int iVar1;
  
  if ((cur_tile != NUCLEAR) && (cur_tile != POWERPLANT)) {
    iVar1 = sim_y * 8 + (sim_x >> 4);
    if (799 < iVar1) {
      return 0;
    }
    return (uint)(1LL << (sim_x & 0xfU)) & *(uint *)((long)g_power_map + (long)(iVar1 * 2));
  }
  return 1;
}

short get_power_bit(uint x,int y)

{
  int iVar1;
  undefined4 in_D0;
  
  iVar1 = y * 8 + ((int)x >> 4);
  if (799 < iVar1) {
    return 0;
  }
  if ((CONCAT22((int)((ulong)in_D0 >> 0x10),*(undefined2 *)((long)g_power_map + (long)(iVar1 * 2)))
      & 1LL << (x & 0xf)) != 0) {
    return -0x8000;
  }
  return 0;
}

void do_road(void)

{
  int *piVar1;
  uint uVar3;
  short sVar4;
  ulong uVar2;
  undefined4 unaff_D3;
  uint uVar5;
  int iVar6;
  
  sVar4 = (short)((ulong)unaff_D3 >> 0x10);
  piVar1 = (int *)(*(long *)((long)map_col_ptrs + (long)(sim_x << 2)) + (long)(sim_y * 2));
  road_total = road_total + 1;
  if ((((road_effect < 0x1e) && (uVar3 = srand(sVar4), (uVar3 & 0x1ff) == 0)) &&
      ((g_cur_tile_raw & 0x4000) == DIRT)) &&
     (uVar3 = srand(sVar4), road_effect < (int)(uVar3 & 0x3f))) {
    if ((1 < (cur_tile & 0xf)) && ((cur_tile & 0xf) != 0xf)) {
      sVar4 = Rand(3);
      *piVar1 = sVar4 + 0x102c;
      return;
    }
    *piVar1 = 2;
    return;
  }
  if ((g_cur_tile_raw & 0x2000) == DIRT) {
    road_total = road_total + 4;
    uVar2 = do_bridge();
    if ((int)uVar2 != 0) {
      return;
    }
  }
  if ((int)cur_tile < 0x50) {
    uVar3 = 0;
  }
  else if ((int)cur_tile < 0x90) {
    uVar3 = 1;
  }
  else {
    road_total = road_total + 1;
    uVar3 = 2;
  }
  uVar5 = (int)(uint)*(byte *)(*(long *)((long)traffic_density_ptrs + (long)((sim_x >> 1) << 2)) +
                              (long)(sim_y >> 1)) >> 6;
  if (1 < uVar5) {
    uVar5 = uVar5 - 1;
  }
  if (uVar3 != uVar5) {
    iVar6 = (g_cur_tile_raw & 0xf400) +
            *(int *)((long)road_tile_base_by_traffic + (long)(int)(uVar5 * 2)) +
            (cur_tile - HBRIDGE & 0xf);
    if (uVar5 != 0) {
      iVar6 = iVar6 + 0x800;
    }
    *piVar1 = iVar6;
  }
  return;
}

ulong do_bridge(void)

{
  int iVar1;
  int iVar2;
  short sVar3;
  short sVar4;
  uint extraout_D0u;
  uint uVar6;
  int iVar7;
  BOOL BVar8;
  ulong uVar5;
  short seed;
  undefined4 unaff_D3;
  
  sVar4 = sim_y;
  sVar3 = sim_x;
  seed = (short)((ulong)unaff_D3 >> 0x10);
  if (cur_tile == BRWV) {
    uVar6 = srand(seed);
    if (((uVar6 & 3) == 0) && (iVar7 = dist_to_sprite(), 0x154 < iVar7)) {
      for (iVar7 = 0; iVar7 < 7; iVar7 = iVar7 + 1) {
        iVar1 = *(int *)((long)hbridge_dx + (long)(iVar7 * 2)) + sVar3;
        iVar2 = *(int *)((long)hbridge_dy + (long)(iVar7 * 2)) + sVar4;
        BVar8 = in_map_bounds(iVar1,iVar2);
        if ((BVar8 != NO) &&
           (*(int *)(*(long *)((long)map_col_ptrs + (long)(iVar1 * 4)) + (long)(iVar2 * 2)) ==
            *(int *)((long)hbridge_match_tile + (long)(iVar7 * 2)))) {
          *(undefined2 *)(*(long *)((long)map_col_ptrs + (long)(iVar1 * 4)) + (long)(iVar2 * 2)) =
               *(undefined2 *)((long)hbridge_new_tile + (long)(iVar7 * 2));
        }
      }
    }
    uVar5 = 1;
  }
  else if (cur_tile == BRWH) {
    uVar6 = srand(seed);
    if (((uVar6 & 3) == 0) && (iVar7 = dist_to_sprite(), 0x154 < iVar7)) {
      for (iVar7 = 0; iVar7 < 7; iVar7 = iVar7 + 1) {
        iVar1 = *(int *)((long)vbridge_dx + (long)(iVar7 * 2)) + sVar3;
        iVar2 = *(int *)((long)vbridge_dy + (long)(iVar7 * 2)) + sVar4;
        BVar8 = in_map_bounds(iVar1,iVar2);
        if ((BVar8 != NO) &&
           (*(int *)(*(long *)((long)map_col_ptrs + (long)(iVar1 * 4)) + (long)(iVar2 * 2)) ==
            *(int *)((long)vbridge_match_tile + (long)(iVar7 * 2)))) {
          *(undefined2 *)(*(long *)((long)map_col_ptrs + (long)(iVar1 * 4)) + (long)(iVar2 * 2)) =
               *(undefined2 *)((long)vbridge_new_tile + (long)(iVar7 * 2));
        }
      }
    }
    uVar5 = 1;
  }
  else {
    iVar7 = dist_to_sprite();
    if ((299 < iVar7) && (uVar6 = srand(seed), (uVar6 & 7) != 0)) {
      return (ulong)extraout_D0u << 0x10;
    }
    if ((cur_tile & 1) == DIRT) {
      if ((sVar4 == 0) ||
         (*(int *)(*(long *)((long)map_col_ptrs + (long)(sVar3 << 2)) + (long)((sVar4 + -1) * 2)) !=
          4)) {
        uVar5 = 0;
      }
      else {
        for (iVar7 = 0; iVar7 < 7; iVar7 = iVar7 + 1) {
          iVar1 = *(int *)((long)vbridge_dx + (long)(iVar7 * 2)) + sVar3;
          iVar2 = *(int *)((long)vbridge_dy + (long)(iVar7 * 2)) + sVar4;
          BVar8 = in_map_bounds(iVar1,iVar2);
          if ((BVar8 != NO) &&
             ((uVar6 = *(uint *)(*(long *)((long)map_col_ptrs + (long)(iVar1 * 4)) +
                                (long)(iVar2 * 2)),
              (uVar6 & 0xf) == (*(uint *)((long)vbridge_new_tile + (long)(iVar7 * 2)) & 0xf) ||
              (uVar6 == 4)))) {
            *(undefined2 *)(*(long *)((long)map_col_ptrs + (long)(iVar1 * 4)) + (long)(iVar2 * 2)) =
                 *(undefined2 *)((long)vbridge_match_tile + (long)(iVar7 * 2));
          }
        }
        uVar5 = 1;
      }
    }
    else if ((sVar3 < 0x77) &&
            (*(int *)(*(long *)((long)map_col_ptrs + (long)((sVar3 + 1) * 4)) + (long)(sVar4 * 2))
             == 4)) {
      for (iVar7 = 0; iVar7 < 7; iVar7 = iVar7 + 1) {
        iVar1 = *(int *)((long)hbridge_dx + (long)(iVar7 * 2)) + sVar3;
        iVar2 = *(int *)((long)hbridge_dy + (long)(iVar7 * 2)) + sVar4;
        BVar8 = in_map_bounds(iVar1,iVar2);
        if ((BVar8 != NO) &&
           ((uVar6 = *(uint *)(*(long *)((long)map_col_ptrs + (long)(iVar1 * 4)) + (long)(iVar2 * 2)
                              ),
            (uVar6 & 0xf) == (*(uint *)((long)hbridge_new_tile + (long)(iVar7 * 2)) & 0xf) ||
            (uVar6 == 4)))) {
          *(undefined2 *)(*(long *)((long)map_col_ptrs + (long)(iVar1 * 4)) + (long)(iVar2 * 2)) =
               *(undefined2 *)((long)hbridge_match_tile + (long)(iVar7 * 2));
        }
      }
      uVar5 = 1;
    }
    else {
      uVar5 = 0;
    }
  }
  return uVar5;
}

int dist_to_sprite(void)

{
  int iVar1;
  int iVar2;
  
  if (sim_x * 0x10 < g_sprite_x[4]) {
    iVar1 = g_sprite_x[4] + sim_x * -0x10;
  }
  else {
    iVar1 = sim_x * 0x10 - g_sprite_x[4];
  }
  if (sim_y * 0x10 < g_sprite_y[4]) {
    iVar2 = g_sprite_y[4] + sim_y * -0x10;
  }
  else {
    iVar2 = sim_y * 0x10 - g_sprite_y[4];
  }
  return iVar2 + iVar1;
}

/* do_fire (Micropolis DoFire): fire spread. For each of the 4 neighbors (fire_spread_dx/dy), 1-in-8
   chance: if the neighbor tile is flammable (BURNBIT 0x2000) it ignites (becomes fire); nearby
   zones take damage. Also lets fires burn out to rubble. Feeds fire coverage. */

void do_fire(void)

{
  TILE_TYPE tile;
  int x;
  int y;
  TILE_TYPE *pTVar1;
  short sVar2;
  BOOL BVar3;
  int iVar4;
  
  for (iVar4 = 0; iVar4 < 4; iVar4 = iVar4 + 1) {
    sVar2 = Rand(8);
    if (sVar2 == 0) {
      x = *(int *)((long)fire_spread_dx + (long)(iVar4 * 2)) + sim_x;
      y = *(int *)((long)fire_spread_dy + (long)(iVar4 * 2)) + sim_y;
      BVar3 = in_map_bounds(x,y);
      if (BVar3 != NO) {
        pTVar1 = (TILE_TYPE *)(*(long *)((long)map_col_ptrs + (long)(x * 4)) + (long)(y * 2));
        tile = *pTVar1;
        if ((tile & 0x2000) != DIRT) {
          if ((tile & 0x400) != DIRT) {
            fire_zone(x,y,tile);
            if (IZB < (tile & 0x3ff)) {
              g_sprite_x[7] = x * 8;
              g_sprite_y[7] = y * 8;
              g_sprite_frame[7] = 1;
            }
          }
          sVar2 = Rand(3);
          *pTVar1 = sVar2 + 0x838;
        }
      }
    }
  }
  iVar4 = *(int *)((long)g_fire_map_view + (long)((sim_y >> 3) * 2) + (long)((sim_x >> 3) * 0x1a));
  sVar2 = 10;
  if (iVar4 != 0) {
    sVar2 = 3;
    if (0x14 < iVar4) {
      sVar2 = 2;
    }
    if (100 < iVar4) {
      sVar2 = 1;
    }
  }
  sVar2 = Rand(sVar2);
  if (sVar2 == 0) {
    sVar2 = Rand(3);
    *(short *)(*(long *)((long)map_col_ptrs + (long)(sim_x << 2)) + (long)(sim_y * 2)) =
         sVar2 + 0x102c;
  }
  return;
}

void fire_zone(int x,int y,TILE_TYPE tile)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  uint *puVar5;
  uint *puVar6;
  
  piVar1 = (int *)((long)g_rate_of_growth + (long)((y >> 3) * 2) + (long)((x >> 3) * 0x1a));
  *piVar1 = *piVar1 + -0x14;
  if ((tile & 0x3ff) < PORTBASE) {
    iVar4 = 3;
  }
  else if ((tile & 0x3ff) == AIRPORT) {
    iVar4 = 6;
  }
  else {
    iVar4 = 5;
  }
  puVar5 = (uint *)(*(long *)((long)map_col_ptrs + (long)((x + -1) * 4)) + (long)(y * 2) + -2);
  iVar3 = iVar4;
  while (puVar6 = puVar5, iVar2 = iVar4, iVar3 != 0) {
    while (iVar2 != 0) {
      if (0x3f < (*puVar6 & 0x3ff)) {
        *puVar6 = *puVar6 | 0x1000;
      }
      puVar6 = puVar6 + 1;
      iVar2 = iVar2 + -1;
    }
    puVar5 = puVar5 + 100;
    iVar3 = iVar3 + -1;
  }
  return;
}

void do_special_zone(int powered)

{
  short sVar1;
  int *piVar2;
  short local_6;
  
  if (cur_tile == PORT) {
    seaport_count = seaport_count + 1;
    if ((sim_clock & 7U) == 0) {
      draw_zone_area(PORT,4);
    }
    if ((g_sprite_frame[4] == 0) && (powered != 0)) {
      spawn_ship();
    }
  }
  else if (cur_tile == AIRPORT) {
    airport_count = airport_count + 1;
    if ((sim_clock & 7U) == 0) {
      draw_zone_area(AIRPORT,6);
    }
    if (powered == 0) {
      *(undefined2 *)
       (*(long *)((long)map_col_ptrs + (long)((sim_x + 1) * 4)) + (long)((sim_y + -1) * 2)) = 0x62c7
      ;
    }
    else if ((*(uint *)(*(long *)((long)map_col_ptrs + (long)((sim_x + 1) * 4)) +
                       (long)((sim_y + -1) * 2)) & 0x3ff) == 0x2c7) {
      *(undefined2 *)
       (*(long *)((long)map_col_ptrs + (long)((sim_x + 1) * 4)) + (long)((sim_y + -1) * 2)) = 0xeb40
      ;
    }
    if (powered != 0) {
      gen_airport_sprites();
    }
  }
  else if (cur_tile == POWERPLANT) {
    coal_plant_count = coal_plant_count + 1;
    if ((sim_clock & 0xfU) == 0) {
      draw_zone_area(POWERPLANT,4);
    }
    push_power_stack();
    draw_special_anim_tiles(sim_x,sim_y);
  }
  else if (cur_tile == FIRESTATION) {
    fire_station_count = fire_station_count + 1;
    if ((sim_clock & 7U) == 0) {
      draw_zone_area(FIRESTATION,3);
    }
    if (powered == 0) {
      local_6 = fire_effect >> 1;
    }
    else {
      local_6 = fire_effect;
    }
    sVar1 = find_perimeter_road();
    if (sVar1 == 0) {
      local_6 = local_6 >> 1;
    }
    piVar2 = (int *)((long)g_fire_map + (long)((sim_y >> 3) * 2) + (long)((sim_x >> 3) * 0x1a));
    *piVar2 = local_6 + *piVar2;
  }
  else if (cur_tile == POLICESTATION) {
    police_station_count = police_station_count + 1;
    if ((sim_clock & 7U) == 0) {
      draw_zone_area(POLICESTATION,3);
    }
    if (powered == 0) {
      local_6 = police_effect >> 1;
    }
    else {
      local_6 = police_effect;
    }
    sVar1 = find_perimeter_road();
    if (sVar1 == 0) {
      local_6 = local_6 >> 1;
    }
    piVar2 = (int *)((long)g_police_map + (long)((sim_y >> 3) * 2) + (long)((sim_x >> 3) * 0x1a));
    *piVar2 = local_6 + *piVar2;
  }
  else if (cur_tile == STADIUM) {
    stadium_count = stadium_count + 1;
    if ((sim_clock & 0xfU) == 0) {
      draw_zone_area(STADIUM,4);
    }
    if ((powered != 0) && ((sim_clock & 0x1fU) == 0)) {
      draw_stadium_tiles(FULLSTADIUM);
      *(undefined2 *)(*(long *)((long)map_col_ptrs + (long)((sim_x + 1) * 4)) + (long)(sim_y * 2)) =
           0x8ba4;
      *(undefined2 *)
       (*(long *)((long)map_col_ptrs + (long)((sim_x + 1) * 4)) + (long)((sim_y + 1) * 2)) = 0x8bac;
    }
  }
  else if (cur_tile == FULLSTADIUM) {
    stadium_count = stadium_count + 1;
    if ((sim_clock & 7U) == 0) {
      draw_stadium_tiles(STADIUM);
    }
  }
  else if (cur_tile == NUCLEAR) {
    sVar1 = Rand(*(short *)((long)meltdown_chance_by_level + (long)(g_game_level * 2)));
    if ((sVar1 == 0) && (g_disasters_disabled == NO)) {
      do_meltdown(sim_x,sim_y);
    }
    else {
      nuclear_plant_count = nuclear_plant_count + 1;
      if ((sim_clock & 7U) == 0) {
        draw_zone_area(NUCLEAR,4);
      }
      push_power_stack();
      *(undefined2 *)(*(long *)((long)map_col_ptrs + (long)(sim_x << 2)) + (long)((sim_y + 1) * 2))
           = 0xcbb8;
    }
  }
  return;
}

void draw_stadium_tiles(TILE_TYPE base_tile)

{
  uint *puVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int *piVar5;
  int *piVar6;
  
  iVar2 = base_tile - FIRSTRIVEDGE;
  piVar5 = (int *)(*(long *)((long)map_col_ptrs + (long)((sim_x + -1) * 4)) +
                  (long)((sim_y + -1) * 2));
  iVar4 = 4;
  while (iVar4 != 0) {
    piVar6 = piVar5;
    iVar3 = 4;
    while (iVar3 != 0) {
      *piVar6 = iVar2 + -0x2000;
      piVar6 = piVar6 + 100;
      iVar2 = iVar2 + 1;
      iVar3 = iVar3 + -1;
    }
    piVar5 = piVar5 + 1;
    iVar4 = iVar4 + -1;
  }
  puVar1 = (uint *)(*(long *)((long)map_col_ptrs + (long)(sim_x << 2)) + (long)(sim_y * 2));
  *puVar1 = *puVar1 | 0x8400;
  return;
}

void gen_airport_sprites(void)

{
  short sVar1;
  
  sVar1 = Rand(5);
  if (sVar1 == 0) {
    generate_airplane(sim_x,sim_y);
  }
  else {
    sVar1 = Rand(6);
    if (sVar1 == 0) {
      generate_helicopter(sim_x,sim_y);
    }
  }
  return;
}

void draw_special_anim_tiles(int x,int y)

{
  int iVar1;
  
  for (iVar1 = 0; iVar1 < 4; iVar1 = iVar1 + 1) {
    *(int *)(*(long *)((long)map_col_ptrs +
                      (long)((*(int *)((long)powerplant_anim_dx + (long)(iVar1 * 2)) + x) * 4)) +
            (long)((*(int *)((long)powerplant_anim_dy + (long)(iVar1 * 2)) + y) * 2)) =
         *(int *)((long)powerplant_anim_tile + (long)(iVar1 * 2)) + -0x3800;
  }
  return;
}

void do_meltdown(short x,short y)

{
  uint uVar1;
  uint *puVar2;
  short sVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  int *piVar7;
  int *piVar8;
  
  g_sprite_frame[7] = 1;
  g_sprite_x[7] = x << 3;
  g_sprite_y[7] = y << 3;
  piVar7 = (int *)(*(long *)((long)map_col_ptrs + (long)((x + -1) * 4)) + (long)(y * 2) + -2);
  iVar4 = 4;
  while (iVar4 != 0) {
    piVar8 = piVar7;
    iVar5 = 4;
    while (iVar5 != 0) {
      sVar3 = Rand(3);
      *piVar8 = sVar3 + 0x838;
      piVar8 = piVar8 + 1;
      iVar5 = iVar5 + -1;
    }
    piVar7 = piVar7 + 100;
    iVar4 = iVar4 + -1;
  }
  for (uVar6 = 0; (int)uVar6 < 200; uVar6 = uVar6 + 1) {
    if ((uVar6 & 0x1f) == 0x1f) {
      task_yield(0);
    }
    sVar3 = Rand(0x28);
    iVar4 = sVar3 + x + -0x14;
    sVar3 = Rand(0x1e);
    iVar5 = sVar3 + y + -0xf;
    if ((((-1 < iVar4) && (iVar4 < 0x77)) && (-1 < iVar5)) && (iVar5 < 99)) {
      puVar2 = (uint *)(*(long *)((long)map_col_ptrs + (long)(iVar4 * 4)) + (long)(iVar5 * 2));
      uVar1 = *puVar2;
      if (((uVar1 & 0x400) == 0) && (((uVar1 & 0x2000) != 0 || (uVar1 == 0)))) {
        *puVar2 = 0x834;
      }
    }
  }
  g_message_x = x;
  g_message_y = y;
  set_message(MSG_NOTICE_MELTDOWN);
  return;
}

void draw_zone_area(TILE_TYPE base_tile,int size)

{
  int iVar1;
  int iVar2;
  int iVar3;
  uint *puVar4;
  uint *puVar5;
  
  iVar1 = base_tile - (size + 1);
  puVar4 = (uint *)(*(long *)((long)map_col_ptrs + (long)((sim_x + -1) * 4)) +
                   (long)((sim_y + -1) * 2));
  iVar3 = size;
  while (puVar5 = puVar4, iVar2 = size, iVar3 != 0) {
    while (iVar2 != 0) {
      if ((*puVar5 & 0x3ff) == 0) {
        *puVar5 = iVar1 + 0x6000;
      }
      iVar1 = iVar1 + 1;
      puVar5 = puVar5 + 100;
      iVar2 = iVar2 + -1;
    }
    puVar4 = puVar4 + 1;
    iVar3 = iVar3 + -1;
  }
  return;
}

short sim_request_loadcity(void)

{
  sim_reinit_request = sim_reinit_request | SIM_LOADCITY;
  while ((sim_reinit_request & SIM_LOADCITY) != SIM_NONE) {
    task_yield(0);
  }
  return 0;
}

short sim_request_newcity(void)

{
  sim_reinit_request = sim_reinit_request | SIM_NEWCITY;
  while ((sim_reinit_request & SIM_NEWCITY) != SIM_NONE) {
    task_yield(0);
  }
  return 0;
}

short sim_request_pause(void)

{
  SIM_SPEED SVar1;
  
  SVar1 = g_sim_speed;
  g_sim_speed = SIM_SPEED_PAUSE;
  sim_reinit_request = sim_reinit_request | SIM_PAUSE;
  while ((sim_reinit_request & SIM_PAUSE) != SIM_NONE) {
    task_yield(0);
  }
  g_sim_speed = SVar1;
  return 0;
}

void task_sched_timer(TASK *task,long ticks)

{
  TASK_TIMER *t;
  
  for (t = task_timer_table; t->task != (TASK *)0x0; t = t + 1) {
  }
  t->countdown = ticks;
  t->task = task;
  task->state = TASK_SLEEPING;
  task->wait_obj = t;
  return;
}

/* task_create: spawn a cooperative task (green thread) in SimCity's VBL-driven scheduler.
   Carves 'stack_size' (rounded even, +0x24 frame) bytes from the task stack pool (grows down from
   task_stack_top@0x824a0) and fills a 16-byte TCB in the array @0x82428 (TCB.+0xc = saved SP;
   'entry' is stored at savedSP+0x24 so the task begins there on its first resume). Then:
     queue_mode != 0 -> block the task on the wait-queue passed in A4 (state 1);
     queue_mode == 0, start_delay == -1 -> created but not scheduled (state 8);
     queue_mode == 0, start_delay >= 0 -> task_sched_timer(): put on the 5-slot timer table @0x82478
        with countdown = start_delay VBL ticks (state 2).
   Returns the new task id (task_count@0x824b0). Used by main() to launch the 4 game tasks
   (entries 0x326f4, 0x327ec, 0x3c81a, and copy_protection_check@0x3b098) and by task_init() for the
   scheduler task itself. task_vbl_tick decrements all countdowns each VBL; task_scheduler resumes
   any
   task whose countdown<=0; sim_yield(n) sleeps the caller for n ticks. */

short task_create(short stack_size,short queue_mode,short start_delay,void *entry)

{
  int iVar1;
  TASK *task;
  short sVar2;
  TASK_QUEUE *wait_queue;
  
  task = task_next_ptr;
  task_next_ptr->saved_sp = (void *)task_stack_top;
  task_stack_top = task_stack_top - (int)((stack_size & 0xfffeU) + 0x24);
  *(void **)((long)task->saved_sp + 0x24) = entry;
  if (queue_mode == 0) {
    if (start_delay == -1) {
      task->state = TASK_SUSPENDED;
    }
    else {
      task_sched_timer(task,(long)start_delay);
    }
  }
  else {
    iVar1 = wait_queue->count;
    wait_queue->count = wait_queue->count + 1;
    *(TASK **)((long)wait_queue->tasks + (long)(iVar1 << 2)) = task;
    task->wait_obj = wait_queue;
    task->reserved = 0;
    task->state = TASK_BLOCKED;
  }
  task->retval = 0;
  sVar2 = task_count;
  task_next_ptr = task_next_ptr + 1;
  task_count = task_count + 1;
  return sVar2;
}

short task_current_task_index(void)

{
  int i;
  TASK *task;
  
  i = 0;
  for (task = task_tcb_array; task->state != TASK_RUNNING; task = task + 1) {
    i = i + 1;
  }
  return i;
}

TASK * task_park(long delay)

{
  TASK *pTVar1;
  int i;
  TASK_TIMER *pTVar2;
  
  pTVar1 = g_current_task;
  pTVar2 = task_timer_table;
  if (delay == -1) {
    g_current_task->state = TASK_SUSPENDED;
  }
  else {
    g_current_task->state = TASK_SLEEPING;
    i = 0;
    for (; (i < 5 && (pTVar2->task != (TASK *)0x0)); pTVar2 = pTVar2 + 1) {
      i = i + 1;
    }
    pTVar2->task = g_current_task;
    pTVar2->countdown = delay;
    g_current_task->wait_obj = pTVar2;
  }
  g_current_task->retval = 0;
  task_tcb_array[0].state = TASK_RUNNING;
  g_current_task = task_tcb_array;
  return pTVar1;
}

TASK * task_activate(short slot)

{
  TASK *pTVar1;
  
  pTVar1 = *(TASK **)((long)&task_timer_table[0].task + (long)(slot << 3));
  g_current_task = pTVar1;
  *(undefined4 *)((long)&task_timer_table[0].task + (long)(slot << 3)) = 0;
  pTVar1->state = TASK_RUNNING;
  task_tcb_array[0].state = TASK_SLEEPING;
  return pTVar1;
}

void task_vbl_tick(void)

{
  int slot;
  TASK_TIMER *pTVar1;
  
  pTVar1 = task_timer_table;
  for (slot = 0; slot < 5; slot = slot + 1) {
    pTVar1->countdown = pTVar1->countdown + -1;
    pTVar1 = pTVar1 + 1;
  }
  g_vbl_ticks = g_vbl_ticks + 1;
  sound_vbl();
  return;
}

void * task_vbl_install(void *old_handler,void *new_handler,short do_save_state)

{
  byte bVar1;
  short sVar3;
  undefined4 uVar2;
  void *ret;
  int colornum;
  uint i;
  ulong *vbl_queue;
  uint vbl_count;
  
  sound_stop();
  if (do_save_state == 0) {
    xbios(Kbrate,(uint)g_old_kbrate >> 8,g_old_kbrate & 0xff);
    xbios(Setpalette,g_old_palette);
  }
  else {
    g_old_kbrate = xbios(Kbrate,-1,-1);
    xbios(Kbrate,0x10,6);
    for (colornum = 0; colornum < 0x10; colornum = colornum + 1) {
      sVar3 = xbios(Setcolor,colornum,-1);
      *(short *)((long)g_old_palette + (long)(colornum * 2)) = sVar3;
    }
  }
  uVar2 = gemdos(0x20,0);
  bVar1 = vid_sync_mode;
  ret = (void *)(CONCAT22((int)((ulong)uVar2 >> 0x10),(uint)bVar1) & 0xffff0002);
  g_is_pal = (short)((bVar1 & 2) != 0);
  vbl_queue = _vblqueue;
  vbl_count = nvbls;
  if (do_save_state == 0) {
    conterm = g_task_old_conterm;
    for (i = 0; i < vbl_count; i = i + 1) {
      ret = (void *)*vbl_queue;
      if (ret == old_handler) {
        *vbl_queue = (ulong)new_handler;
        gemdos(0x20,uVar2);
        return (void *)0x0;
      }
      vbl_queue = vbl_queue + 1;
    }
  }
  else {
    g_task_old_conterm = conterm;
    conterm = g_task_old_conterm & 0xfe;
    for (i = 0; i < vbl_count; i = i + 1) {
      if (*vbl_queue == 0) {
        *vbl_queue = (ulong)old_handler;
        gemdos(0x20,uVar2);
        return (void *)0x0;
      }
      vbl_queue = vbl_queue + 1;
    }
    ret = (void *)vbl_queue[-1];
    vbl_queue[-1] = (ulong)old_handler;
    gemdos(0x20,uVar2);
  }
  return ret;
}

void task_scheduler(void)

{
  int slot;
  TASK_TIMER *piVar1;
  
  while (g_task_quit == NO) {
    piVar1 = task_timer_table;
    for (slot = 0; slot < 5; slot = slot + 1) {
      if ((piVar1->task != (TASK *)0x0) && (piVar1->countdown < 1)) {
        task_resume(slot);
      }
      piVar1 = piVar1 + 1;
    }
  }
  task_vbl_install(task_vbl_tick,g_task_old_vbl,0);
  return;
}

void task_init(void)

{
  g_task_old_vbl = task_vbl_install(task_vbl_tick,(void *)0x0,1);
  task_stack_top = (long)task_get_stack_ptr();
  task_stack_limit = _break;
  g_vbl_ticks = xbios(Random);
  g_task_quit = NO;
  task_next_ptr = task_tcb_array;
  task_count = 0;
  memset((char *)task_timer_table,0,40);
  task_create(0x100,0,0,task_scheduler);
  return;
}

void task_shutdown(void)

{
  g_task_quit = YES;
  return;
}

void task_yield(long ticks)

{
  TASK *pTVar1;
  
  pTVar1 = task_park(ticks);
  pTVar1->saved_sp = &stack0xffffffdc;
  return;
}

short task_resume(short slot)

{
  TASK *pTVar1;
  
  pTVar1 = task_activate(slot);
  task_tcb_array[0].saved_sp = &stack0xffffffdc;
  return pTVar1->retval;
}

void * task_get_stack_ptr(void)

{
  undefined1 auStack_84 [128];
  
  return auStack_84;
}

void init_rci_demand(void)

{
  g_tax_fund = 0;
  g_city_tax = 7;
  g_fire_fund_percent = 100;
  g_police_fund_percent = 100;
  g_road_fund_percent = 100;
  return;
}

void calc_demand_fraction(int percent,short *out)

{
  long lVar1;
  long b;
  
  if (percent == 100) {
    *out = 1;
    out[1] = 0;
  }
  else {
    *out = 0;
    b = 100;
    lVar1 = lmul((long)percent,0x10000);
    lVar1 = ldiv(lVar1,b);
    out[1] = (short)lVar1;
  }
  return;
}

void calc_rci_percent(void)

{
  long lVar1;
  
  lVar1 = ldiv(misc_state.police_fund,655);
  g_police_fund_percent = (short)lVar1;
  lVar1 = ldiv(misc_state.fire_fund,655);
  g_fire_fund_percent = (short)lVar1;
  lVar1 = ldiv(misc_state.road_fund,655);
  g_road_fund_percent = (short)lVar1;
  return;
}

void calc_rci_bar_fractions(void)

{
  calc_demand_fraction(g_police_fund_percent,(short *)&misc_state.police_fund);
  calc_demand_fraction(g_fire_fund_percent,(short *)&misc_state.fire_fund);
  calc_demand_fraction(g_road_fund_percent,(short *)&misc_state.road_fund);
  return;
}

void update_budget_row(int row,int redraw)

{
  short *psVar1;
  void *pvVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  int iVar5;
  int iVar6;
  short sVar7;
  
  psVar1 = *(short **)((long)budget_row_ptrs + (long)(row << 2));
  if (row != 3) {
    sVar7 = 10;
    uVar3 = (undefined2)((ulong)*(undefined4 *)(psVar1 + 2) >> 0x10);
    uVar4 = (undefined2)*(undefined4 *)(psVar1 + 2);
    pvVar2 = obj_get_spec(g_budget_tree,*psVar1);
    format_dollars((long)pvVar2,(char *)CONCAT22(uVar3,uVar4),sVar7);
    if (redraw != 0) {
      obj_draw1(g_budget_tree,*psVar1);
    }
  }
  sVar7 = 3;
  iVar6 = psVar1[6];
  iVar5 = iVar6 >> 0xf;
  pvVar2 = obj_get_spec(g_budget_tree,psVar1[1]);
  format_int_rjust((long)pvVar2,(char *)CONCAT22(iVar5,iVar6),sVar7);
  if (redraw != 0) {
    obj_draw1(g_budget_tree,psVar1[1]);
  }
  return;
}
