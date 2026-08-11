/* 20_ui_render.c - auto-generated from Ghidra (pseudo-C, first pass) */
#include "../include/simcity.h"

void draw_budget_balance(int redraw)

{
  void *pvVar1;
  char *pcVar2;
  short sVar3;
  
  sVar3 = 10;
  pcVar2 = (char *)(g_tax_fund - g_total_funding_cost);
  pvVar1 = obj_get_spec(g_budget_tree,0x31);
  format_dollars((long)pvVar1,pcVar2,sVar3);
  sVar3 = 10;
  pcVar2 = (char *)((g_tax_fund + g_total_funds) - g_total_funding_cost);
  pvVar1 = obj_get_spec(g_budget_tree,0x33);
  format_dollars((long)pvVar1,pcVar2,sVar3);
  if (redraw != 0) {
    obj_draw1(g_budget_tree,0x31);
    obj_draw1(g_budget_tree,0x33);
  }
  return;
}

void setup_budget_dialog(short mode,void *arg)

{
  long lVar1;
  void *pvVar2;
  int row;
  undefined2 uVar3;
  undefined2 uVar4;
  char *buf;
  short sVar5;
  
  g_budget_tree = get_tree(TREE_BUDGET);
  sVar5 = 5;
  lVar1 = ldiv(sim_clock,0x30);
  buf = (char *)(lVar1 + 0x76c);
  pvVar2 = obj_get_spec(g_budget_tree,7);
  format_int_rjust((long)pvVar2,buf,sVar5);
  sVar5 = 10;
  uVar3 = (undefined2)((ulong)g_total_funds >> 0x10);
  uVar4 = (undefined2)g_total_funds;
  pvVar2 = obj_get_spec(g_budget_tree,0x32);
  format_dollars((long)pvVar2,(char *)CONCAT22(uVar3,uVar4),sVar5);
  sVar5 = 10;
  uVar3 = (undefined2)((ulong)g_tax_fund >> 0x10);
  uVar4 = (undefined2)g_tax_fund;
  pvVar2 = obj_get_spec(g_budget_tree,0xc);
  format_dollars((long)pvVar2,(char *)CONCAT22(uVar3,uVar4),sVar5);
  sVar5 = 10;
  uVar3 = (undefined2)((ulong)g_road_fund_cost >> 0x10);
  uVar4 = (undefined2)g_road_fund_cost;
  pvVar2 = obj_get_spec(g_budget_tree,0x28);
  format_dollars((long)pvVar2,(char *)CONCAT22(uVar3,uVar4),sVar5);
  sVar5 = 10;
  uVar3 = (undefined2)((ulong)g_police_fund_cost >> 0x10);
  uVar4 = (undefined2)g_police_fund_cost;
  pvVar2 = obj_get_spec(g_budget_tree,0x29);
  format_dollars((long)pvVar2,(char *)CONCAT22(uVar3,uVar4),sVar5);
  sVar5 = 10;
  uVar3 = (undefined2)((ulong)g_fire_fund_cost >> 0x10);
  uVar4 = (undefined2)g_fire_fund_cost;
  pvVar2 = obj_get_spec(g_budget_tree,0x2a);
  format_dollars((long)pvVar2,(char *)CONCAT22(uVar3,uVar4),sVar5);
  draw_budget_balance(0);
  for (row = 0; row < 4; row = row + 1) {
    update_budget_row(row,0);
  }
  run_window_dialog(g_budget_tree,0x3c,arg,7);
  return;
}

/* calc_budget_funding(show_dialog, msg) (Micropolis doBudget): computes department allocations. For
   fire/police/road: alloc = cost * fund_percent / 100 (fire/police cost = station_count*100, road
   from road/rail totals). If total funding cost > available cash (g_total_funds + g_tax_fund),
   scales departments back in priority order road -> fire -> police, recomputing each percent to fit
   the shortfall. Optionally opens the budget dialog (tree 14). */

void calc_budget_funding(int show_dialog,void *msg)

{
  long lVar1;
  long lVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  undefined2 local_6;
  
  local_6 = g_auto_budget;
  g_budget_tax_rate = g_city_tax;
  g_fire_fund_cost = fire_fund_cost;
  g_police_fund_cost = police_fund_cost;
  g_road_fund_cost = road_fund_cost;
  uVar3 = 0;
  uVar4 = 100;
  lVar1 = lmul(fire_fund_cost,(long)g_fire_fund_percent);
  g_fire_fund_alloc = ldiv(lVar1,CONCAT22(uVar3,uVar4));
  uVar3 = 0;
  uVar4 = 100;
  g_fire_fund_spent = g_fire_fund_alloc;
  lVar1 = lmul(police_fund_cost,(long)g_police_fund_percent);
  g_police_fund_alloc = ldiv(lVar1,CONCAT22(uVar3,uVar4));
  uVar3 = 0;
  uVar4 = 100;
  g_police_fund_spent = g_police_fund_alloc;
  lVar1 = lmul(road_fund_cost,(long)g_road_fund_percent);
  g_road_fund_alloc = ldiv(lVar1,CONCAT22(uVar3,uVar4));
  g_total_funding_cost = g_road_fund_alloc + g_police_fund_spent + g_fire_fund_spent;
  lVar1 = g_total_funds + g_tax_fund;
  g_road_fund_spent = g_road_fund_alloc;
  if (lVar1 < g_total_funding_cost) {
    local_6 = NO;
    if (lVar1 < g_road_fund_alloc) {
      if (road_fund_cost != 0) {
        uVar3 = (undefined2)((ulong)road_fund_cost >> 0x10);
        uVar4 = (undefined2)road_fund_cost;
        lVar2 = lmul(lVar1,100);
        lVar2 = ldiv(lVar2,CONCAT22(uVar3,uVar4));
        g_road_fund_percent = (short)lVar2;
      }
      uVar3 = 0;
      uVar4 = 100;
      lVar2 = lmul(road_fund_cost,(long)g_road_fund_percent);
      g_road_fund_spent = ldiv(lVar2,CONCAT22(uVar3,uVar4));
      g_fire_fund_alloc = 0;
      g_fire_fund_percent = 0;
      g_fire_fund_spent = 0;
      g_police_fund_alloc = 0;
      g_police_fund_percent = 0;
      g_police_fund_spent = 0;
    }
    lVar1 = lVar1 - g_road_fund_spent;
    g_road_fund_alloc = g_road_fund_spent;
    if (lVar1 < g_fire_fund_spent) {
      if (fire_fund_cost != 0) {
        uVar3 = (undefined2)((ulong)fire_fund_cost >> 0x10);
        uVar4 = (undefined2)fire_fund_cost;
        lVar2 = lmul(lVar1,100);
        lVar2 = ldiv(lVar2,CONCAT22(uVar3,uVar4));
        g_fire_fund_percent = (short)lVar2;
      }
      uVar3 = 0;
      uVar4 = 100;
      lVar2 = lmul(fire_fund_cost,(long)g_fire_fund_percent);
      g_fire_fund_alloc = ldiv(lVar2,CONCAT22(uVar3,uVar4));
      g_police_fund_alloc = 0;
      g_police_fund_percent = 0;
      g_police_fund_spent = 0;
      g_fire_fund_spent = g_fire_fund_alloc;
    }
    if (police_fund_cost != 0) {
      uVar3 = (undefined2)((ulong)police_fund_cost >> 0x10);
      uVar4 = (undefined2)police_fund_cost;
      lVar1 = lmul(lVar1 - g_fire_fund_spent,100);
      lVar1 = ldiv(lVar1,CONCAT22(uVar3,uVar4));
      g_police_fund_percent = (short)lVar1;
    }
    uVar3 = 0;
    uVar4 = 100;
    lVar1 = lmul(police_fund_cost,(long)g_police_fund_percent);
    g_police_fund_alloc = ldiv(lVar1,CONCAT22(uVar3,uVar4));
    g_police_fund_spent = g_police_fund_alloc;
  }
  g_total_funding_cost = g_road_fund_spent + g_police_fund_spent + g_fire_fund_spent;
  if ((local_6 == NO) || (show_dialog != 0)) {
    setup_budget_dialog(show_dialog,msg);
    if (show_dialog == 0) {
      g_total_funds = (g_tax_fund - g_total_funding_cost) + g_total_funds;
    }
  }
  else {
    g_total_funds = (g_tax_fund - g_total_funding_cost) + g_total_funds;
  }
  set_win_title(WIN_MAPS);
  return;
}

void wait_event2(OBJECT *tree,short obj,short arrow)

{
  long lVar1;
  int row;
  char cVar3;
  long lVar2;
  short *unaff_D3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  short asStack_20 [8];
  EVNT_MASK msgType;
  GRECT local_e;
  int local_6;
  
  obj_calc_offset(tree,obj,&local_e);
  if ((arrow & 1U) == 0) {
    cVar3 = -1;
  }
  else {
    cVar3 = '\x01';
  }
  local_6 = (int)cVar3;
  row = arrow + -1 >> 1;
  lVar1 = *(long *)((long)budget_row_ptrs + (long)(row << 2));
  iVar5 = 0x14;
  iVar4 = 0x14;
  while( true ) {
    iVar4 = iVar4 + 1;
    if (iVar5 < iVar4) {
      iVar4 = 0;
      iVar5 = iVar5 + -4;
      if (iVar5 < 0) {
        iVar5 = 0;
      }
      if (row == 3) {
        *(int *)(lVar1 + 0xc) = local_6 + *(int *)(lVar1 + 0xc);
        if (*(int *)(lVar1 + 0xc) < 0) {
          *(undefined2 *)(lVar1 + 0xc) = 0;
        }
        else if (0x14 < *(int *)(lVar1 + 0xc)) {
          *(undefined2 *)(lVar1 + 0xc) = 0x14;
        }
        g_city_tax = *(short *)(lVar1 + 0xc);
      }
      else {
        *(int *)(lVar1 + 0xc) = local_6 + *(int *)(lVar1 + 0xc);
        if (*(int *)(lVar1 + 0xc) < 0) {
          *(undefined2 *)(lVar1 + 0xc) = 0;
        }
        else if (100 < *(int *)(lVar1 + 0xc)) {
          *(undefined2 *)(lVar1 + 0xc) = 100;
        }
        uVar6 = 0;
        uVar7 = 100;
        lVar2 = lmul(*(long *)(lVar1 + 8),(long)*(int *)(lVar1 + 0xc));
        lVar2 = ldiv(lVar2,CONCAT22(uVar6,uVar7));
        *(long *)(lVar1 + 4) = lVar2;
        **(undefined4 **)((long)budget_fund_dest_ptrs + (long)(row << 2)) =
             *(undefined4 *)(lVar1 + 4);
        g_total_funding_cost = g_police_fund_spent + g_fire_fund_spent + g_road_fund_spent;
        if (g_tax_fund + g_total_funds < g_total_funding_cost) {
          *(int *)(lVar1 + 0xc) = *(int *)(lVar1 + 0xc) - local_6;
          uVar6 = 0;
          uVar7 = 100;
          lVar2 = lmul(*(long *)(lVar1 + 8),(long)*(int *)(lVar1 + 0xc));
          lVar2 = ldiv(lVar2,CONCAT22(uVar6,uVar7));
          *(long *)(lVar1 + 4) = lVar2;
          **(undefined4 **)((long)budget_fund_dest_ptrs + (long)(row << 2)) =
               *(undefined4 *)(lVar1 + 4);
          g_total_funding_cost = g_police_fund_spent + g_fire_fund_spent + g_road_fund_spent;
        }
        else {
          draw_budget_balance(1);
        }
      }
      update_budget_row(row,1);
    }
    msgType = evnt_multi(MU_TIMER|MU_M1|MU_BUTTON,1,1,0,1,local_e.g_x,local_e.g_y,local_e.g_w,
                         local_e.g_h,0,0,0,0,0,asStack_20,0,0,&g_ev_mouse_x,&g_ev_mouse_y,
                         &g_ev_mbutton,&g_ev_kstate,&g_ev_key,&g_ev_clicks,unaff_D3);
    if ((msgType & (MU_M1|MU_BUTTON)) != 0) break;
    if (row == 3) {
      task_yield(1);
    }
    else {
      task_yield(0);
    }
  }
  obj_check_deselected(tree,obj);
  return;
}

void new_city_dialog(void)

{
  OBJECT *tree;
  BOOL BVar1;
  
  tree = get_tree(TREE_NEW_CITY);
  obj_select(tree,5);
  strcpy(city_name,s_HERESVILLE_000582ce);
  *(char **)tree[2].ob_spec = city_name;
  run_centered_dialog(tree,2,&g_dialog_grow_rect,7);
  BVar1 = obj_is_selected(tree,5);
  if (BVar1 == NO) {
    BVar1 = obj_is_selected(tree,6);
    if (BVar1 == NO) {
      BVar1 = obj_is_selected(tree,7);
      if (BVar1 != NO) {
        g_game_level = 2;
        g_total_funds = 5000;
      }
    }
    else {
      g_game_level = 1;
      g_total_funds = 10000;
    }
  }
  else {
    g_game_level = 0;
    g_total_funds = 20000;
  }
  obj_draw_tree(tree,0,-1,obj_deselect);
  redraw_all_windows();
  return;
}

void start_new_city(BOOL is_startup)

{
  OBJECT *tree;
  
  sound_stop();
  g_city_filename[0] = '\0';
  menu_disable_item(MENU_SAVE);
  new_city_dialog();
  graf_mouse(BUSY_BEE,(void *)0x0);
  sim_request_pause();
  reset_sim_state();
  init_rci_demand();
  tree = get_tree(TREE_TERRAFORMING);
  run_centered_dialog(tree,0,&g_dialog_grow_rect,1);
  generate_terrain();
  run_centered_dialog(tree,0,&g_dialog_grow_rect,4);
  g_map_view_y = 0;
  g_map_cursor = 0;
  sim_clock = 0;
  g_scenario_id = SCENARIO_NONE;
  g_auto_budget = NO;
  sim_request_newcity();
  reset_main_window();
  refresh_map_window();
  refresh_graph_window();
  redraw_all_windows();
  graf_mouse(ARROW,(void *)0x0);
  menu_check_item();
  return;
}

void load_misc_state(void)

{
  g_total_funds = misc_state.total_funds;
  sim_clock = misc_state.sim_clock;
  g_fire_fund_spent = fire_fund_cost;
  g_police_fund_spent = police_fund_cost;
  g_road_fund_spent = road_fund_cost;
  g_auto_bulldoze = misc_state.auto_bulldoze;
  g_auto_budget = misc_state.auto_budget;
  g_opt_auto_goto = misc_state.auto_goto;
  g_sound_enabled = misc_state.sound_enabled;
  g_city_tax = misc_state.city_tax;
  g_sim_speed = misc_state.sim_speed;
  calc_rci_percent();
  if (sim_clock < 0) {
    sim_clock = 0;
  }
  if ((20 < g_city_tax) || (g_city_tax < 0)) {
    g_city_tax = 7;
  }
  if (((int)g_sim_speed < 0) || (3 < (int)g_sim_speed)) {
    g_sim_speed = SIM_SPEED_SLOW;
  }
  menu_check_item();
  return;
}

void save_misc_state(void)

{
  misc_state.total_funds = g_total_funds;
  misc_state.sim_clock = sim_clock;
  misc_state.auto_bulldoze = g_auto_bulldoze;
  misc_state.auto_budget = g_auto_budget;
  misc_state.auto_goto = g_opt_auto_goto;
  misc_state.sound_enabled = g_sound_enabled;
  misc_state.city_tax = g_city_tax;
  misc_state.sim_speed = g_sim_speed;
  calc_rci_bar_fractions();
  return;
}

BOOL confirm_save(void)

{
  BOOL result;
  char *astr;
  short sVar1;
  
  if (g_city_dirty != NO) {
    do {
      while( true ) {
        astr = get_rsc_string(RSTR_ABANDON_CITY);
        sVar1 = form_alert(1,astr);
        if (sVar1 == 1) break;
        if (sVar1 == 2) {
          return YES;
        }
        if (sVar1 == 3) {
          return NO;
        }
      }
      sVar1 = save_city(g_city_filename);
    } while (sVar1 == 0);
    result = YES;
  }
  return result;
}

/* load_city(name,mode): SimCity .CTY/.PSN city file = flat 0x6a70 (27248) bytes, one Fread/Fwrite
   via cityfile_buf@0x75be4,
   then scatter(load)/gather(save) through cityfile_save_table (CityFileSection{ptr,len}, len=0
   terminates):
     off 0x0000  128    header (city name @+2 [20], 'CITYMCRP' magic @+0x40)
     off 0x0080  480    hist_res       (240 shorts)
     off 0x0260  480    hist_com
     off 0x0440  480    hist_ind
     off 0x0620  480    hist_crime
     off 0x0800  480    hist_pollution
     off 0x09e0  480    hist_money
     off 0x0bc0  240    misc_state     (120 shorts of game scalars)
     off 0x0cb0  24000  sim_map        (120x100 tiles, 16-bit each)
   History order assumed Micropolis-canonical. load: sections copied from buf+0x80; save: gather
   incl header. */

int load_city(char *src_name,SCENARIO_ID scene)

{
  short sVar2;
  int iVar3;
  char *pcVar1;
  BOOL BVar4;
  byte *src;
  char acStack_ac [80];
  char filename [82];
  CITY_SECTION *cp;
  short local_6;
  
  sound_stop();
  if (scene == SCENARIO_NONE) {
    filename[0] = '\0';
    if (src_name != (char *)0x0) {
      strcpy(filename,src_name);
    }
    pcVar1 = get_rsc_string(RSTR_LOAD_FSEL_TITLE);
    BVar4 = file_selector(s_CTY_0005839f,filename,pcVar1);
    if (BVar4 == NO) {
      iVar3 = 0;
    }
    else {
      local_6 = dos_open(filename);
      if (local_6 < 1) {
        iVar3 = 0;
      }
      else {
LAB_0003abba:
        graf_mouse(BUSY_BEE,(void *)0x0);
        sim_request_pause();
        if (scene == SCENARIO_NONE) {
          iVar3 = gemdos(0x3f,local_6,0x6a70,&cityfile_buf);
          gemdos(0x3e,local_6);
        }
        else {
          iVar3 = buffile_read(&cityfile_buf,0);
          buffile_close();
        }
        if (iVar3 == 0x6a70) {
          strncpy(city_name,cityfile_buf.name,20);
          src = city_file_buffer;
          cp = cityfile_table;
          while (cp = cp + 1, cp->nbytes != 0) {
            memcpy(cp->data,(char *)src,cp->nbytes);
            src = src + cp->nbytes;
          }
          g_map_view_y = 0;
          g_map_cursor = 0;
          reset_sim_state();
          load_misc_state();
          g_scenario_id = scene;
          sim_request_loadcity();
          reset_main_window();
          refresh_map_window();
          refresh_graph_window();
          redraw_all_windows();
          strcpy(g_city_filename,filename);
          menu_enable_item(MENU_SAVE);
          graf_mouse(ARROW,(void *)0x0);
          iVar3 = 1;
        }
        else {
          pcVar1 = get_rsc_string(RSTR_NOT_CITY_FILE);
          form_alert(1,pcVar1);
          iVar3 = 0;
        }
      }
    }
  }
  else {
    strcpy(filename,g_cwd_path);
    strcat(filename,src_name);
    do {
      local_6 = buffile_open(filename);
      if (0 < local_6) goto LAB_0003abba;
      strcpy(acStack_ac,s__3__Cannot_find_scenario_file__I_000583b0);
      sVar2 = strlen(acStack_ac);
      acStack_ac[sVar2] = g_cwd_path[0];
      acStack_ac[sVar2 + 1] = '\0';
      strcat(acStack_ac,s___Ok_Cancel__000583a3);
      sVar2 = form_alert(1,acStack_ac);
    } while (sVar2 != 2);
    iVar3 = 0;
  }
  return iVar3;
}

/* save_city(name): SimCity .CTY/.PSN city file = flat 0x6a70 (27248) bytes, one Fread/Fwrite via
   cityfile_buf@0x75be4,
   then scatter(load)/gather(save) through cityfile_save_table (CityFileSection{ptr,len}, len=0
   terminates):
     off 0x0000  128    header (city name @+2 [20], 'CITYMCRP' magic @+0x40)
     off 0x0080  480    hist_res       (240 shorts)
     off 0x0260  480    hist_com
     off 0x0440  480    hist_ind
     off 0x0620  480    hist_crime
     off 0x0800  480    hist_pollution
     off 0x09e0  480    hist_money
     off 0x0bc0  240    misc_state     (120 shorts of game scalars)
     off 0x0cb0  24000  sim_map        (120x100 tiles, 16-bit each)
   History order assumed Micropolis-canonical. load: sections copied from buf+0x80; save: gather
   incl header. */

short save_city(char *filename)

{
  char *pcVar1;
  short sVar3;
  long lVar2;
  BOOL BVar4;
  CITY_SECTION *pCVar5;
  CITY_HEADER *dest;
  char local_58 [82];
  short local_6;
  
  sound_stop();
  if ((filename == (char *)0x0) || (*filename == '\0')) {
    if (g_city_filename[0] == '\0') {
      if (city_name[0] == '\0') {
        local_58[0] = '\0';
      }
      else {
        lVar2 = 0;
        for (pcVar1 = city_name; (lVar2 < 8 && (*pcVar1 != '\0')); pcVar1 = pcVar1 + 1) {
          if (*pcVar1 == ' ') {
            lVar2 = lVar2 + -1;
          }
          else {
            local_58[lVar2] = *pcVar1;
          }
          lVar2 = lVar2 + 1;
        }
      }
      strcat(local_58,s__CTY_0005839a);
    }
    else {
      strcpy(local_58,g_city_filename);
    }
    pcVar1 = get_rsc_string(RSTR_SAVE_FSEL_TITLE);
    BVar4 = file_selector(s_CTY_00058396,local_58,pcVar1);
    if (BVar4 == NO) {
      return 0;
    }
    pcVar1 = strrchr(local_58,L'\\');
    strcpy(city_name,pcVar1 + 1);
    pcVar1 = strrchr(city_name,L'.');
    *pcVar1 = '\0';
    reset_main_window();
  }
  else {
    strcpy(local_58,filename);
  }
  local_6 = dos_create(local_58);
  if (local_6 < 0) {
    pcVar1 = get_rsc_string(RSTR_SAVE_FAILED);
    form_alert(1,pcVar1);
    sVar3 = 0;
  }
  else {
    graf_mouse(BUSY_BEE,(void *)0x0);
    strncpy(cityfile_header.name,city_name,0x14);
    save_misc_state();
    dest = &cityfile_buf;
    for (pCVar5 = cityfile_table; pCVar5->nbytes != 0; pCVar5 = pCVar5 + 1) {
      memcpy((char *)dest,pCVar5->data,pCVar5->nbytes);
      dest = (CITY_HEADER *)(dest->name + (long)pCVar5->nbytes + -2);
    }
    lVar2 = gemdos(0x40,local_6,0x6a70,&cityfile_buf);
    gemdos(0x3e,local_6);
    graf_mouse(ARROW,(void *)0x0);
    if (lVar2 == 0x6a70) {
      g_city_dirty = NO;
      strcpy(g_city_filename,local_58);
      menu_enable_item(MENU_SAVE);
      sVar3 = 1;
    }
    else {
      pcVar1 = get_rsc_string(RSTR_SAVE_FAILED);
      form_alert(1,pcVar1);
      sVar3 = 0;
    }
  }
  return sVar3;
}

uint toupper(uint c)

{
  if ((0x40 < (int)c) && ((int)c < 0x5b)) {
    c = c ^ 0x20;
  }
  return c;
}

long atol(char *str)

{
  bool bVar1;
  long lVar2;
  
  lVar2 = 0;
  bVar1 = false;
  for (; *str == ' '; str = str + 1) {
  }
  if (*str == '-') {
    bVar1 = true;
    str = str + 1;
  }
  else if (*str == '+') {
    str = str + 1;
  }
  for (; ('/' < *str && (*str < ':')); str = str + 1) {
    lVar2 = lmul(lVar2,10);
    lVar2 = (*str + -0x30) + lVar2;
  }
  if (bVar1) {
    lVar2 = -lVar2;
  }
  return lVar2;
}

short strnicmp(char *s1,char *s2,short n)

{
  uint uVar1;
  uint uVar2;
  
  while( true ) {
    uVar1 = toupper((int)*s1);
    uVar2 = toupper((int)*s2);
    if ((uVar1 != uVar2) || (n = n + -1, n == 0)) break;
    s1 = s1 + 1;
    s2 = s2 + 1;
    if (uVar1 == 0) {
      return 0;
    }
  }
  return uVar1 - uVar2;
}

/* copy_protection_check: manual-table documentation protection. Called from main at startup.
   Dialog = RSC tree 31 ('Enter population of city / Page:'). Picks random challenge = Rand(0x15f)
   (0..351);
   shows a city name (get_rsc_string) + a page/row/col reference decomposed as challenge/88,
   (challenge%88)/12,
   (challenge%88)%12 (looked up in protection_ref_table@0x73504). Player types the population;
   protection_answer()
   computes the expected value. 3 wrong tries -> tree 32 (COPYPROTECT FAILED); correct -> tree 33
   (passed).
   protect_failed_flag@0x75032 gates the result tree. */

void copy_protection_check_task(void)

{
  OBJECT *pOVar1;
  short sVar3;
  uint uVar4;
  char *sp;
  short sVar5;
  long lVar2;
  char objId;
  int iVar6;
  int j;
  int iVar7;
  int i;
  undefined2 uVar8;
  undefined2 uVar9;
  ushort phase;
  int local_36;
  char str [40];
  long local_8;
  
  pOVar1 = get_tree(TREE_PROTECT_QUERY);
  sVar3 = Rand(4000);
  task_yield((long)sVar3 + 1500);
  while (g_window_table[3].is_open != NO) {
    task_yield(30);
  }
  sVar3 = Rand(0x15f);
  uVar4 = Rand(0xff);
  iVar6 = 5;
  do {
    if (7 < iVar6) {
LAB_0003b26e:
      phase = 7;
      uVar8 = 7;
      uVar9 = 0x30f0;
      sVar3 = 0x1e;
      if (protect_failed_flag == PROTECT_FAILED) {
        objId = 32;
      }
      else {
        objId = 33;
      }
      pOVar1 = get_tree((int)objId);
      run_window_dialog(pOVar1,sVar3,(void *)CONCAT22(uVar8,uVar9),phase);
      task_yield(-1);
      return;
    }
    protect_failed_flag = PROTECT_FAILED;
    if ((uVar4 & 0x80) == 0) {
      objId = 10;
    }
    else {
      objId = 9;
    }
    sp = get_rsc_string((int)objId);
    uVar8 = (undefined2)((ulong)sp >> 0x10);
    uVar9 = SUB42(sp,0);
    sp = obj_get_spec(pOVar1,1);
    strcpy(sp,(char *)CONCAT22(uVar8,uVar9));
    *(undefined4 *)pOVar1[3].ob_spec =
         **(undefined4 **)((long)protection_image_table + (long)(sVar3 / 88 << 2));
    *(undefined4 *)pOVar1[4].ob_spec =
         **(undefined4 **)((long)protection_image_table + (long)((sVar3 % 88) / 12 << 2));
    *(undefined4 *)pOVar1[5].ob_spec =
         **(undefined4 **)((long)protection_image_table + (long)((sVar3 % 88) % 12 << 2));
    sp = obj_get_spec(pOVar1,6);
    strcpy(sp,s__0005951b);
    sVar5 = run_centered_dialog(pOVar1,6,&g_dialog_grow_rect,7);
    obj_deselect(pOVar1,sVar5);
    redraw_all_windows();
    protection_answer(sVar3,str,(uint *)&local_8);
    if ((uVar4 & 0x80) == 0) {
      j = 0;
      for (i = 0; sp[i] != '\0'; i = i + 1) {
        iVar7 = j;
        if ((sp[i] != ',') && (sp[i] != ' ')) {
          iVar7 = j + 1;
          sp[j] = sp[i];
        }
        j = iVar7;
      }
      sp[j] = '\0';
      lVar2 = atol(sp);
      if (local_8 == lVar2) {
        protect_failed_flag = PROTECT_PASSED;
        goto LAB_0003b26e;
      }
    }
    else {
      local_36 = 0;
      while( true ) {
        while( true ) {
          sVar5 = strlen(str);
          sVar5 = strnicmp(sp,str,sVar5);
          if (sVar5 == 0) {
            protect_failed_flag = PROTECT_PASSED;
            goto LAB_0003b26e;
          }
          if (local_36 != 0) break;
          strcat(sp,s_n_00059519);
          local_36 = local_36 + 1;
        }
        if (local_36 != 1) break;
        sVar5 = strlen(sp);
        sp[sVar5 + -1] = 'a';
        local_36 = local_36 + 1;
      }
    }
    iVar6 = iVar6 + 1;
  } while( true );
}

/* protection_answer(challenge): computes the expected 'population' for a challenge index by running
   a keystream
   cipher over protection_seed_table@0x583ec: b = (prev2 + prev + 0x55) ^ seed_byte, iterated
   (challenge+1) times,
   producing 4 bytes -> out_val (LE) and a decimal string -> out_str. The printed manual table lists
   these values. */

void protection_answer(short challenge,char *out_str,uint *out_val)

{
  byte bVar1;
  byte bVar2;
  byte bVar3;
  int iVar4;
  byte *pbVar5;
  byte *sptr;
  bool bVar6;
  byte local_36 [4];
  char acStack_32 [46];
  
  bVar3 = 0;
  sptr = protection_seed_table;
  do {
    iVar4 = 0;
    pbVar5 = local_36;
    bVar1 = 0;
    while ((bVar2 = bVar1, iVar4 < 5 || (bVar2 != 0))) {
      bVar1 = bVar3 + bVar2 + 0x55 ^ *sptr;
      *pbVar5 = bVar1;
      iVar4 = iVar4 + 1;
      pbVar5 = pbVar5 + 1;
      sptr = sptr + 1;
      bVar3 = bVar2;
    }
    bVar6 = challenge != 0;
    challenge = challenge + -1;
  } while (bVar6);
  *(ulong *)out_val = (ulong)local_36[0];
  *(ulong *)out_val = ((long)(int)((uint)local_36[1] << 8) & 0xff00U) + *(long *)out_val;
  *(ulong *)out_val = (ulong)local_36[2] * 0x10000 + *(long *)out_val;
  *(ulong *)out_val = (ulong)local_36[3] * 0x1000000 + *(long *)out_val;
  strcpy(out_str,acStack_32);
  return;
}

void handle_menu_select(MENU_ITEM title,MENU_ITEM item)

{
  OBJECT *obj;
  short sVar1;
  BOOL BVar2;
  undefined2 in_stack_ffffffee;
  GRECT rect;
  
  graf_mouse(ARROW,(void *)0x0);
  if (title == MENU_TITLE_DESK) {
    if (item == MENU_ABOUT) {
      obj_calc_offset(g_menu_tree,10,&rect);
      obj = get_tree(TREE_ABOUT);
      run_window_dialog(obj,0x3c,&rect,7);
    }
  }
  else if (title == MENU_TITLE_FILE) {
    if (item == MENU_LOAD_SCENARIO) {
      BVar2 = confirm_save();
      if (BVar2 != NO) {
        load_scenario();
      }
    }
    else if (item == MENU_NEW_CITY) {
      BVar2 = confirm_save();
      if (BVar2 != NO) {
        start_new_city(NO);
      }
    }
    else if (item == MENU_LOAD_CITY) {
      BVar2 = confirm_save();
      if (BVar2 != NO) {
        load_city((char *)0x0,SCENARIO_NONE);
      }
    }
    else if (item == MENU_SAVE) {
      save_city(g_city_filename);
    }
    else if (item == MENU_SAVE_AS) {
      save_city((char *)0x0);
    }
    else if (item == MENU_QUIT) {
      BVar2 = confirm_save();
      if (BVar2 != NO) {
        menu_tnormal(g_menu_tree,4,YES);
        task_shutdown();
        task_yield(CONCAT22(0xffff,in_stack_ffffffee));
      }
    }
  }
  else if (title == MENU_TITLE_OPTIONS) {
    if (item == MENU_AUTO_BULLDOZE) {
      g_auto_bulldoze = g_auto_bulldoze ^ YES;
    }
    else if (item == MENU_AUTO_BUDGET) {
      g_auto_budget = g_auto_budget ^ YES;
    }
    else if (item == MENU_AUTO_GOTO) {
      g_opt_auto_goto = g_opt_auto_goto ^ YES;
    }
    else if (item == MENU_SOUND) {
      g_sound_enabled = g_sound_enabled ^ YES;
      if (g_sound_enabled == NO) {
        sound_stop();
      }
    }
    else if (item == MENU_SPEED) {
      obj_calc_offset(g_menu_tree,0x20,&rect);
      obj = get_tree(TREE_SELECT_SPEED);
      obj_select(obj,6 - g_sim_speed);
      sVar1 = run_window_dialog(obj,0x3c,&rect,7);
      if (sVar1 != 0) {
        g_sim_speed = 6 - sVar1;
      }
      obj_draw_tree(obj,0,-1,obj_deselect);
    }
    else if (item == MENU_ANIMATE_ALL) {
      g_opt_bg_window_update = g_opt_bg_window_update ^ YES;
    }
    menu_check_item();
  }
  else if (title == MENU_TITLE_DISASTERS) {
    if (item == MENU_FIRE) {
      disaster_request = disaster_request | DISASTER_FIRE;
    }
    else if (item == MENU_FLOOD) {
      disaster_request = disaster_request | DISASTER_FLOOD;
    }
    else if (item == MENU_AIR_CRASH) {
      disaster_request = disaster_request | DISASTER_AIR_CRASH;
    }
    else if (item == MENU_TORNADO) {
      disaster_request = disaster_request | DISASTER_TORNADO;
    }
    else if (item == MENU_EARTHQUAKE) {
      disaster_request = disaster_request | DISASTER_EARTHQUAKE;
    }
    else if (item == MENU_MONSTER) {
      disaster_request = disaster_request | DISASTER_MONSTER;
    }
    else if (item == MENU_DISABLE_DISASTERS) {
      g_disasters_disabled = g_disasters_disabled ^ YES;
      menu_icheck(g_menu_tree,MENU_DISABLE_DISASTERS,g_disasters_disabled);
    }
  }
  else if (title == MENU_TITLE_WINDOWS) {
    if (item == MENU_MAPS) {
      obj_calc_offset(g_menu_tree,0x2c,&rect);
      open_window(WIN_MAPS,&rect);
    }
    else if (item == MENU_GRAPHS) {
      obj_calc_offset(g_menu_tree,0x2d,&rect);
      open_window(WIN_GRAPHS,&rect);
    }
    else if (item == MENU_BUDGET) {
      obj_calc_offset(g_menu_tree,0x2e,&rect);
      calc_budget_funding(1,&rect);
    }
    else if (item == MENU_EDIT) {
      obj_calc_offset(g_menu_tree,0x30,&rect);
      open_window(WIN_EDIT,&rect);
    }
    else if (item == MENU_EVALUATION) {
      obj_calc_offset(g_menu_tree,0x30,&rect);
      run_evaluation_dialog(&rect);
    }
  }
  menu_tnormal(g_menu_tree,title,YES);
  return;
}

void menu_check_item(void)

{
  menu_icheck(g_menu_tree,MENU_AUTO_BULLDOZE,g_auto_bulldoze);
  menu_icheck(g_menu_tree,MENU_AUTO_BUDGET,g_auto_budget);
  menu_icheck(g_menu_tree,MENU_AUTO_GOTO,g_opt_auto_goto);
  menu_icheck(g_menu_tree,MENU_SOUND,g_sound_enabled);
  menu_icheck(g_menu_tree,MENU_ANIMATE_ALL,g_opt_bg_window_update);
  menu_icheck(g_menu_tree,MENU_DISABLE_DISASTERS,g_disasters_disabled);
  return;
}

void animate_tiles(int *rect)

{
  uint uVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  uint *puVar5;
  uint *puVar6;
  
  puVar5 = (uint *)(CONCAT22(rect[1] >> 0xf,rect[1] * 2) +
                   *(long *)((long)map_col_ptrs + (long)(*rect << 2)));
  iVar2 = rect[3];
  iVar3 = rect[2] + -1;
  iVar4 = iVar2 + -1;
  puVar6 = puVar5;
  do {
    do {
      uVar1 = *puVar5;
      if ((uVar1 & 0x800) != 0) {
        *puVar5 = uVar1 & 0xfc00 |
                  *(uint *)((long)tile_anim_next + (long)(int)((uVar1 & 0x3ff) * 2));
      }
      puVar5 = puVar5 + 1;
      iVar4 = iVar4 + -1;
    } while (iVar4 != -1);
    puVar5 = puVar6 + 100;
    iVar3 = iVar3 + -1;
    iVar4 = iVar2 + -1;
    puVar6 = puVar5;
  } while (iVar3 != -1);
  return;
}

void draw_map_tile(short *map_xy,ushort col,short row)

{
  long lVar1;
  undefined4 uVar2;
  int iVar3;
  BOOL BVar4;
  uint uVar5;
  int iVar6;
  ulong uVar7;
  int iVar8;
  undefined1 *puVar9;
  undefined1 *puVar10;
  uint *puVar11;
  uint *puVar12;
  
  BVar4 = g_cursor_box_blink;
  uVar7 = 0x70001;
  uVar5 = (col & 0xfffe) * 4;
  if ((col & 1) != 0) {
    uVar5 = uVar5 + 1;
    uVar7 = 0x10007;
  }
  puVar9 = (undefined1 *)((long)g_map_offscreen + (ulong)uVar5 + (ulong)(uint)(row << 10));
  puVar12 = (uint *)(*(long *)((long)map_col_ptrs + (long)(*map_xy << 2)) + (long)(map_xy[1] * 2));
  iVar6 = map_xy[2] + -1;
  iVar3 = map_xy[3];
  iVar8 = iVar3 + -1;
  puVar11 = puVar12;
  puVar10 = puVar9;
  do {
    do {
      uVar5 = *puVar12;
      if ((((uVar5 & 0x400) != 0) && ((uVar5 & 0x8000) == 0)) && (BVar4 != NO)) {
        uVar5 = 0x33b;
      }
      lVar1 = (long)(int)((uVar5 & 0x3ff) << 5);
      uVar2 = *(undefined4 *)((long)g_tile_images[0].planes + lVar1);
      *puVar9 = (char)((ulong)uVar2 >> 0x18);
      puVar9[2] = (char)((ulong)uVar2 >> 0x10);
      puVar9[4] = (char)((ulong)uVar2 >> 8);
      puVar9[6] = (char)uVar2;
      uVar2 = *(undefined4 *)((long)g_tile_images[0].planes + lVar1 + 4);
      puVar9[0x80] = (char)((ulong)uVar2 >> 0x18);
      puVar9[0x82] = (char)((ulong)uVar2 >> 0x10);
      puVar9[0x84] = (char)((ulong)uVar2 >> 8);
      puVar9[0x86] = (char)uVar2;
      uVar2 = *(undefined4 *)((long)g_tile_images[0].planes + lVar1 + 8);
      puVar9[0x100] = (char)((ulong)uVar2 >> 0x18);
      puVar9[0x102] = (char)((ulong)uVar2 >> 0x10);
      puVar9[0x104] = (char)((ulong)uVar2 >> 8);
      puVar9[0x106] = (char)uVar2;
      uVar2 = *(undefined4 *)((long)g_tile_images[0].planes + lVar1 + 0xc);
      puVar9[0x180] = (char)((ulong)uVar2 >> 0x18);
      puVar9[0x182] = (char)((ulong)uVar2 >> 0x10);
      puVar9[0x184] = (char)((ulong)uVar2 >> 8);
      puVar9[0x186] = (char)uVar2;
      uVar2 = *(undefined4 *)((long)g_tile_images[0].planes + lVar1 + 0x10);
      puVar9[0x200] = (char)((ulong)uVar2 >> 0x18);
      puVar9[0x202] = (char)((ulong)uVar2 >> 0x10);
      puVar9[0x204] = (char)((ulong)uVar2 >> 8);
      puVar9[0x206] = (char)uVar2;
      uVar2 = *(undefined4 *)((long)g_tile_images[0].planes + lVar1 + 0x14);
      puVar9[0x280] = (char)((ulong)uVar2 >> 0x18);
      puVar9[0x282] = (char)((ulong)uVar2 >> 0x10);
      puVar9[0x284] = (char)((ulong)uVar2 >> 8);
      puVar9[0x286] = (char)uVar2;
      uVar2 = *(undefined4 *)((long)g_tile_images[0].planes + lVar1 + 0x18);
      puVar9[0x300] = (char)((ulong)uVar2 >> 0x18);
      puVar9[0x302] = (char)((ulong)uVar2 >> 0x10);
      puVar9[0x304] = (char)((ulong)uVar2 >> 8);
      puVar9[0x306] = (char)uVar2;
      uVar2 = *(undefined4 *)((long)g_tile_images[0].planes + lVar1 + 0x1c);
      puVar9[0x380] = (char)((ulong)uVar2 >> 0x18);
      puVar9[0x382] = (char)((ulong)uVar2 >> 0x10);
      puVar9[900] = (char)((ulong)uVar2 >> 8);
      puVar9[0x386] = (char)uVar2;
      puVar9 = puVar9 + 0x400;
      iVar8 = iVar8 + -1;
      puVar12 = puVar12 + 1;
    } while (iVar8 != -1);
    puVar12 = puVar11 + 100;
    puVar9 = puVar10 + (int)uVar7;
    uVar7 = uVar7 << 0x10 | uVar7 >> 0x10;
    iVar6 = iVar6 + -1;
    iVar8 = iVar3 + -1;
    puVar11 = puVar12;
    puVar10 = puVar9;
  } while (iVar6 != -1);
  g_view_box_drawn = NO;
  return;
}

void set_win_title(WINDOW_ID win)

{
  long lVar1;
  int iVar2;
  int iVar3;
  short sVar4;
  short width;
  char acStack_18 [20];
  
  lVar1 = ldiv(sim_clock,48);
  iVar2 = (int)lVar1 + 1900;
  lVar1 = lrem(sim_clock,48);
  iVar3 = (int)(lVar1 >> 2);
  if (((g_title_last_month != iVar3) || (g_title_last_funds != g_total_funds)) ||
     (g_title_last_year != iVar2)) {
    format_dollars((long)acStack_18,(char *)g_total_funds,0xf);
    g_title_last_funds = g_total_funds;
    g_title_last_month = iVar3;
    g_title_last_year = iVar2;
    strcpy(g_main_win_title,city_name);
    strcat(g_main_win_title,*(char **)((long)g_month_names + (long)(iVar3 << 2)));
    width = 5;
    iVar3 = iVar2 >> 0xf;
    sVar4 = strlen(g_main_win_title);
    format_int_rjust((long)(g_main_win_title + sVar4),(char *)CONCAT22(iVar3,iVar2),width);
    strcat(g_main_win_title,"  ");
    strcat(g_main_win_title,acStack_18);
    wind_set(g_window_table[0].handle,WF_NAME,g_main_win_title,0,0);
  }
  update_tool_affordability(win);
  return;
}

void reset_main_window(void)

{
  g_title_last_funds = -1;
  set_win_title(WIN_MAPS);
  clear_messages();
  update_map_sliders(NO);
  open_window(WIN_EDIT,&g_dialog_grow_rect);
  return;
}

void zoom_window(void)

{
  BOOL BVar1;
  GRECT fullRect;
  GRECT currRect;
  GRECT local_c;
  
  hide_mouse();
  win_get(WIN_EDIT,WF_FULLXYWH,&fullRect);
  win_get(WIN_EDIT,WF_CURRXYWH,&currRect);
  BVar1 = rect_equal(&currRect,&fullRect);
  if (BVar1 == NO) {
    graf_growbox(currRect.g_x,currRect.g_y,currRect.g_w,currRect.g_h,fullRect.g_x,fullRect.g_y,
                 fullRect.g_w,fullRect.g_h);
    calc_window_work_area(WIN_EDIT,&fullRect);
    win_set(WIN_EDIT,WF_CURRXYWH,&fullRect);
    update_map_sliders(NO);
  }
  else {
    win_get(WIN_EDIT,WF_PREVXYWH,&local_c);
    BVar1 = rect_equal(&local_c,&fullRect);
    if (BVar1 == NO) {
      graf_shrinkbox(local_c.g_x,local_c.g_y,local_c.g_w,local_c.g_h,fullRect.g_x,fullRect.g_y,
                     fullRect.g_w,fullRect.g_h);
      calc_window_work_area(WIN_EDIT,&local_c);
      win_set(WIN_EDIT,WF_CURRXYWH,&local_c);
      update_map_sliders(NO);
    }
  }
  show_mouse();
  return;
}

void update_map_sliders(BOOL redraw)

{
  short handle;
  long lVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  
  handle = g_window_table[0].handle;
  g_map_view_w = (uint)(g_window_table[0].work.g_w - main_window_tree[1].ob_width) >> 3;
  g_map_view_h = (uint)(g_window_table[0].work.g_h - main_window_tree[0x14].ob_height) >> 3;
  if (g_map_cursor < 0) {
    g_map_cursor = 0;
  }
  if (g_map_view_y < 0) {
    g_map_view_y = 0;
  }
  if (120 < g_map_view_w + g_map_cursor) {
    g_map_cursor = 120 - g_map_view_w;
  }
  if (100 < g_map_view_h + g_map_view_y) {
    g_map_view_y = 100 - g_map_view_h;
  }
  if ((g_map_view_w != 0) && (g_map_view_h != 0)) {
    draw_map_tile(&g_map_cursor,0,0);
    draw_all_sprites();
  }
  iVar2 = 0x78 - g_map_view_w;
  iVar3 = iVar2 >> 0xf;
  lVar1 = lmul((long)g_map_cursor,1000);
  lVar1 = ldiv(lVar1,CONCAT22(iVar3,iVar2));
  iVar2 = (int)lVar1;
  if (iVar2 != g_last_hslide) {
    g_last_hslide = iVar2;
    wind_set(handle,WF_HSLIDE,iVar2,0,0,0);
  }
  iVar2 = 100 - g_map_view_h;
  iVar3 = iVar2 >> 0xf;
  lVar1 = lmul((long)g_map_view_y,1000);
  lVar1 = ldiv(lVar1,CONCAT22(iVar3,iVar2));
  iVar2 = (int)lVar1;
  if (iVar2 != g_last_vslide) {
    g_last_vslide = iVar2;
    wind_set(handle,WF_VSLIDE,iVar2,0,0,0);
  }
  uVar4 = 0;
  uVar5 = 0x78;
  lVar1 = lmul((long)g_map_view_w,1000);
  lVar1 = ldiv(lVar1,CONCAT22(uVar4,uVar5));
  iVar2 = (int)lVar1;
  if (iVar2 != g_last_hslsize) {
    g_last_hslsize = iVar2;
    wind_set(handle,WF_HSLSIZE,iVar2,0,0,0);
  }
  uVar4 = 0;
  uVar5 = 100;
  lVar1 = lmul((long)g_map_view_h,1000);
  lVar1 = ldiv(lVar1,CONCAT22(uVar4,uVar5));
  iVar2 = (int)lVar1;
  if (iVar2 != g_last_vslsize) {
    g_last_vslsize = iVar2;
    wind_set(handle,WF_VSLSIZE,iVar2,0,0,0);
  }
  if (redraw != NO) {
    obj_draw1(main_window_tree,0x13);
  }
  return;
}

void handle_map_scroll_message(AES_MSG *msg)

{
  WM_MSG_TYPE WVar1;
  int iVar2;
  BOOL BVar4;
  WINDOW_ID win;
  long lVar3;
  undefined2 uVar5;
  undefined2 uVar6;
  
  BVar4 = handle_win_message(msg);
  if (BVar4 == NO) {
    WVar1 = msg->msg_type;
    if (WVar1 == WM_FULLED) {
      zoom_window();
    }
    else if (WVar1 == WM_ARROWED) {
      iVar2 = (msg->rect).g_x;
      if (iVar2 == 0) {
        g_map_view_y = g_map_view_y - g_map_view_h;
      }
      else if (iVar2 == 1) {
        g_map_view_y = g_map_view_h + g_map_view_y;
      }
      else if (iVar2 == 2) {
        g_map_view_y = g_map_view_y + -1;
      }
      else if (iVar2 == 3) {
        g_map_view_y = g_map_view_y + 1;
      }
      else if (iVar2 == 4) {
        g_map_cursor = g_map_cursor - g_map_view_w;
      }
      else if (iVar2 == 5) {
        g_map_cursor = g_map_view_w + g_map_cursor;
      }
      else if (iVar2 == 6) {
        g_map_cursor = g_map_cursor + -1;
      }
      else if (iVar2 == 7) {
        g_map_cursor = g_map_cursor + 1;
      }
      update_map_sliders(YES);
    }
    else if (WVar1 == WM_HSLID) {
      uVar5 = 0;
      uVar6 = 1000;
      lVar3 = lmul((long)(0x78 - g_map_view_w),(long)(msg->rect).g_x);
      lVar3 = ldiv(lVar3,CONCAT22(uVar5,uVar6));
      g_map_cursor = (short)lVar3;
      update_map_sliders(YES);
    }
    else if (WVar1 == WM_VSLID) {
      uVar5 = 0;
      uVar6 = 1000;
      lVar3 = lmul((long)(100 - g_map_view_h),(long)(msg->rect).g_x);
      lVar3 = ldiv(lVar3,CONCAT22(uVar5,uVar6));
      g_map_view_y = (short)lVar3;
      update_map_sliders(YES);
    }
    else if (WVar1 == WM_SIZED) {
      win = win_find_by_handle(msg->handle);
      if (g_desk_area.g_w < (msg->rect).g_w) {
        (msg->rect).g_w = g_desk_area.g_w;
      }
      if ((msg->rect).g_w < 0x6c) {
        (msg->rect).g_w = 0x6c;
      }
      if ((msg->rect).g_h < 0x52) {
        (msg->rect).g_h = 0x52;
      }
      calc_window_work_area(win,&msg->rect);
      win_set(win,WF_CURRXYWH,&msg->rect);
      update_map_sliders(NO);
    }
  }
  return;
}

void handle_edit_key(uint key)

{
  TOOL_TYPE tool_00;
  BOOL BVar1;
  short sVar2;
  int iVar3;
  short *psVar4;
  undefined4 *puVar5;
  uint y;
  TOOL_TYPE tool;
  int local_16;
  AES_MSG local_14;
  uint _key;
  
  tool_00 = g_current_tool;
  local_16 = 0;
  tool = TOOL_NONE;
  BVar1 = menu_title_normal(key);
  if (BVar1 != NO) {
    return;
  }
  if ((key & 0xff) == 0) {
    if (key == 0x4800) {
      local_16 = 2;
    }
    else if (key == 0x4b00) {
      local_16 = 6;
    }
    else if (key == 0x4d00) {
      local_16 = 7;
    }
    else if (key == 0x5000) {
      local_16 = 3;
    }
    if (local_16 == 0) {
      return;
    }
    local_14.msg_type = WM_ARROWED;
    local_14.rect.g_x = local_16;
    handle_map_scroll_message(&local_14);
    return;
  }
  _key = key & 0x7f;
  if (_key < L'[') {
    if (_key == L'B') {
LAB_0003c14c:
      if (g_map_view_box_shown != 0) {
        tool = TOOL_BULLDOZER;
      }
      goto LAB_0003c090;
    }
    if (_key == L'P') {
LAB_0003c138:
      if (g_map_view_box_shown != 0) {
        tool = TOOL_POWER;
      }
      goto LAB_0003c090;
    }
    if (_key == L'Q') {
LAB_0003c0f0:
      _key = g_ev_mouse_x;
      y = g_ev_mouse_y;
      sVar2 = objc_find(main_window_tree,0,8,g_ev_mouse_x,g_ev_mouse_y);
      if (sVar2 == 0x13) {
        iVar3 = 0;
        psVar4 = &g_ev_mouse_x;
        puVar5 = (undefined4 *)&stack0xffffffe2;
        do {
          *puVar5 = *(undefined4 *)psVar4;
          iVar3 = iVar3 + -1;
          psVar4 = psVar4 + 2;
          puVar5 = puVar5 + 1;
        } while (iVar3 != -1);
        run_zone_query_dialog(_key,y);
      }
      goto LAB_0003c090;
    }
    if (_key == L'R') {
LAB_0003c0e0:
      if (g_map_view_box_shown != 0) {
        tool = TOOL_ROAD;
      }
      goto LAB_0003c090;
    }
    if (_key != L'T') goto LAB_0003c090;
  }
  else {
    if (_key == L'b') goto LAB_0003c14c;
    if (_key == L'p') goto LAB_0003c138;
    if (_key == L'q') goto LAB_0003c0f0;
    if (_key == L'r') goto LAB_0003c0e0;
    if (_key != L't') goto LAB_0003c090;
  }
  if (g_map_view_box_shown != 0) {
    tool = TOOL_RAIL;
  }
LAB_0003c090:
  if (tool != TOOL_NONE) {
    ask_power_plant_type(tool,NO);
    wind_update(BEG_MCTRL);
    dialog_interact(2);
    wind_update(END_MCTRL);
    ask_power_plant_type(tool_00,NO);
  }
  return;
}

void draw_rci_graph(WINDOW_ID in_redraw)

{
  COLOR color;
  ulong uVar1;
  int iVar2;
  int iVar3;
  int y1;
  int iVar4;
  int local_8;
  int local_6;
  
  if (g_rci_valves_changed != 0) {
    set_blit_source(rci_graph_param.mfdb.fd_addr,5,0x20);
    for (iVar3 = 3; iVar3 < 0xd; iVar3 = iVar3 + 1) {
      draw_line(0xb,iVar3,0x27,iVar3,COLOR_LIGHT_GRAY);
      draw_line(0xb,iVar3 + 0x12,0x27,iVar3 + 0x12,COLOR_LIGHT_GRAY);
    }
    for (local_8 = 0; local_8 < 3; local_8 = local_8 + 1) {
      local_6 = **(int **)((long)rci_graph_valve_ptrs + (long)(local_8 << 2));
      iVar3 = *(int *)((long)rci_graph_bar_x + (long)(local_8 * 2));
      if (local_6 < 0) {
        y1 = 0x15;
        local_6 = -local_6;
        iVar4 = 1;
      }
      else {
        y1 = 0xc;
        iVar4 = -1;
      }
      uVar1 = (long)(local_6 * 10) / (long)*(int *)((long)rci_graph_scale + (long)(local_8 * 2)) &
              0xffff;
      color = *(COLOR *)((long)rci_graph_color + (long)(local_8 * 2));
      while (iVar2 = (int)uVar1, uVar1 = (ulong)(iVar2 - 1), iVar2 != 0) {
        draw_line(iVar3,y1,iVar3 + 3,y1,color);
        y1 = iVar4 + y1;
      }
    }
    if (in_redraw == WIN_EDIT) {
      obj_draw1(main_window_tree,0x11);
    }
    else {
      draw_window_object(0,0x11);
    }
    g_rci_valves_changed = 0;
  }
  return;
}

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void tick_status_messages(void)

{
  send_messages();
  if (sim_clock >> 2 != _g_title_last_tick) {
    _g_title_last_tick = sim_clock >> 2;
    set_win_title(WIN_EDIT);
  }
  return;
}

void update_tool_affordability(WINDOW_ID redraw)

{
  uint *puVar1;
  WINDOW_ID WVar3;
  int iVar4;
  long lVar2;
  int i;
  
  WVar3 = get_top_window();
  i = 1;
  do {
    if (14 < i) {
      return;
    }
    iVar4 = i;
    if (i == 12) {
      iVar4 = 0xf;
    }
    lVar2 = (long)((i + 2) * 0x18);
    if (g_total_funds < *(long *)((long)tool_cost_table[0] + (long)(iVar4 << 2))) {
      if ((*(uint *)((long)&main_window_tree[0].ob_state + lVar2) & 8) == 0) {
        puVar1 = (uint *)((long)&main_window_tree[0].ob_state + lVar2);
        *puVar1 = *puVar1 | 8;
        goto LAB_0003c370;
      }
    }
    else if ((*(uint *)((long)&main_window_tree[0].ob_state + lVar2) & 8) != 0) {
      puVar1 = (uint *)((long)&main_window_tree[0].ob_state + lVar2);
      *puVar1 = *puVar1 & 0xfff7;
LAB_0003c370:
      if ((redraw != WIN_EDIT) && (WVar3 == WIN_EDIT)) {
        obj_draw1(main_window_tree,i + 2);
      }
    }
    i = i + 1;
  } while( true );
}

void ask_power_plant_type(TOOL_TYPE tool,BOOL ask_type)

{
  OBJECT *tree;
  short sVar1;
  GRECT *arg3;
  ushort phase;
  GRECT GStack_c;
  
  while( true ) {
    if (*(long *)((long)tool_cost_table[0] + (long)(int)(tool << 2)) <= g_total_funds) {
      g_current_tool = tool;
      if ((tool == TOOL_NUCLEAR) && (ask_type != NO)) {
        obj_calc_offset(main_window_tree,0xe,&GStack_c);
        phase = 7;
        arg3 = &GStack_c;
        sVar1 = 0x1e;
        tree = get_tree(TREE_POWER_PLANT_TYPE);
        sVar1 = run_window_dialog(tree,sVar1,arg3,phase);
        if ((sVar1 == 0) || (sVar1 == 4)) {
          g_current_tool = TOOL_COAL;
        }
      }
      main_window_tree[0x12].ob_spec =
           *(void **)((long)g_tool_preview_ptrs + (long)(int)(g_current_tool << 2));
      obj_draw1(main_window_tree,0x12);
      if (g_current_tool != TOOL_QUERY) {
        if (g_current_tool == TOOL_COAL) {
          tool = TOOL_AIRPORT;
        }
        else {
          tool = g_current_tool + TOOL_ROAD;
        }
        find_selected_radio(main_window_tree,tool);
      }
      return;
    }
    if (tool != TOOL_NUCLEAR) break;
    tool = TOOL_COAL;
  }
  return;
}

void refresh_window(GRECT *rect)

{
  TOOL_TYPE tool;
  
  tool = g_current_tool;
  if (((g_ev_mbutton & 2U) == 0) || (g_current_tool == TOOL_BULLDOZER)) {
    wind_update(BEG_MCTRL);
    dialog_interact(1);
    wind_update(END_MCTRL);
  }
  else {
    ask_power_plant_type(TOOL_BULLDOZER,NO);
    wind_update(BEG_MCTRL);
    draw_map_view_box(rect);
    dialog_interact(2);
    wind_update(END_MCTRL);
    ask_power_plant_type(tool,NO);
  }
  return;
}

/* WARNING: Removing unreachable block (ram,0x0003c68e) */

void edit_window_loop(void)

{
  TOOL_TYPE tool;
  WINDOW_ID WVar1;
  EVNT_MASK msgType;
  BOOL BVar2;
  int extraout_D0w;
  short *unaff_D3;
  int local_1a;
  undefined1 local_18 [20];
  
  g_map_view_box_shown = 0;
  local_18._0_4_ = 0;
  obj_calc_offset(main_window_tree,0x13,&g_win0_clip_rect);
  rc_intersect(&g_window_table[0].work,&g_win0_clip_rect);
  while ((WVar1 = get_top_window(), WVar1 == WIN_EDIT && (g_return_to_title == NO))) {
    msgType = evnt_multi(MU_TIMER|MU_MESAG|MU_M2|MU_M1|MU_BUTTON|MU_KEYBD,1,1,1,g_map_view_box_shown
                         ,g_win0_clip_rect.g_x,g_win0_clip_rect.g_y,g_win0_clip_rect.g_w,
                         g_win0_clip_rect.g_h,1,SUB42(local_18._0_4_,2),(short)local_18._0_4_,8,8,
                         (short *)(local_18 + 4),0,0,&g_ev_mouse_x,&g_ev_mouse_y,&g_ev_mbutton,
                         &g_ev_kstate,&g_ev_key,&g_ev_clicks,unaff_D3);
    graf_mkstate(&local_1a,&local_1a,&g_ev_mbutton,&g_ev_kstate);
    local_18._0_4_ = CONCAT22(g_ev_mouse_x,g_ev_mouse_y) & 0xfff8fff8;
    if ((g_ev_mbutton & 2U) != 0) {
      msgType = msgType | MU_BUTTON;
    }
    wind_update(BEG_UPDATE);
    if ((msgType & MU_MESAG) != 0) {
      erase_map_view_box();
      handle_map_scroll_message((AES_MSG *)(local_18 + 4));
      obj_calc_offset(main_window_tree,0x13,&g_win0_clip_rect);
      rc_intersect(&g_window_table[0].work,&g_win0_clip_rect);
      g_map_view_box_shown = 0;
      msgType = msgType & ~MU_BUTTON;
      g_ev_mbutton = 0;
    }
    if ((msgType & MU_M1) != 0) {
      g_map_view_box_shown = g_map_view_box_shown ^ 1;
      if (g_map_view_box_shown == 0) {
        erase_map_view_box();
      }
      else {
        draw_map_view_box((GRECT *)local_18);
      }
    }
    if (((msgType & MU_M2) != 0) && (g_map_view_box_shown != 0)) {
      draw_map_view_box((GRECT *)local_18);
    }
    if ((msgType & MU_KEYBD) != 0) {
      handle_edit_key(g_ev_key);
    }
    if ((msgType & MU_BUTTON) != 0) {
      msgType = msgType & ~MU_BUTTON;
      local_1a = objc_find(main_window_tree,0,8,g_ev_mouse_x,g_ev_mouse_y);
      if (local_1a == 0x13) {
        refresh_window((GRECT *)local_18);
      }
      else if (local_1a == 0x14) {
        if ((g_ev_mbutton & 2U) == 0) {
          restore_message();
        }
      }
      else if (((local_1a != -1) && ((g_ev_mbutton & 2U) == 0)) &&
              (BVar2 = handle_form_object(main_window_tree,&local_1a), BVar2 != NO)) {
        if (local_1a == 0x15) {
          recenter_map_view();
        }
        else {
          tool = local_1a - TOOL_ROAD;
          if (((0 < (int)tool) && ((int)tool < 0xf)) &&
             (ask_power_plant_type(tool,YES), extraout_D0w == 0)) {
            obj_set_state(main_window_tree,local_1a,8);
            obj_draw1(main_window_tree,local_1a);
          }
        }
      }
    }
    wind_update(END_UPDATE);
    if (msgType == MU_TIMER) {
      task_yield(0);
    }
  }
  erase_map_view_box();
  return;
}

void refresh_window2_task(void)

{
  WINDOW_ID in_redraw;
  BOOL BVar1;
  short sVar2;
  ushort interval;
  ushort interval_00;
  ushort interval_01;
  ushort interval_02;
  long lStack_14;
  long lStack_10;
  long lStack_c;
  long lStack_8;
  
  if (g_is_pal == 0) {
    interval = 0xc;
    interval_00 = 0x24;
    interval_01 = 0xc;
    interval_02 = 0x1e;
  }
  else {
    interval = 10;
    interval_00 = 0x1e;
    interval_01 = 10;
    interval_02 = 0x19;
  }
  do {
    while( true ) {
      task_yield(0);
      if (g_sim_speed != SIM_SPEED_PAUSE) break;
      sound_stop();
    }
    wind_update(BEG_UPDATE);
    tick_status_messages();
    in_redraw = get_top_window();
    BVar1 = timer_expired(&lStack_14,interval_01);
    if (BVar1 != NO) {
      move_objects();
    }
    if ((in_redraw == WIN_EDIT) ||
       ((g_window_table[0].is_open != NO && (g_opt_bg_window_update != NO)))) {
      BVar1 = timer_expired(&lStack_10,interval);
      if (BVar1 != NO) {
        animate_tiles(&g_map_cursor);
        draw_rci_graph(in_redraw);
        draw_map_tile(&g_map_cursor,0,0);
        draw_all_sprites();
        redraw_window(g_window_table[0].handle,&g_win0_clip_rect);
        if ((in_redraw == WIN_EDIT) && (g_map_view_box_shown != 0)) {
          draw_map_view_box(&g_view_box_rect);
        }
      }
    }
    if ((in_redraw == WIN_MAPS) ||
       ((g_window_table[1].is_open != NO && (g_opt_bg_window_update != NO)))) {
      BVar1 = timer_expired(&lStack_c,interval_00);
      if (BVar1 != NO) {
        sVar2 = setup_map_legends(WIN_EDIT);
        if (sVar2 != 0) {
          redraw_window(g_window_table[1].handle,&g_win1_clip_rect);
        }
      }
    }
    if (((in_redraw == WIN_GRAPHS) ||
        ((g_window_table[2].is_open != NO && (g_opt_bg_window_update != NO)))) &&
       (g_census_changed != 0)) {
      update_graph_window(0);
      redraw_window(g_window_table[2].handle,&g_win2_clip_rect);
      g_census_changed = 0;
    }
    BVar1 = timer_expired(&lStack_8,interval_02);
    if (BVar1 != NO) {
      g_cursor_box_blink = g_cursor_box_blink ^ YES;
      if (in_redraw == WIN_MAPS) {
        if (g_cursor_box_blink == NO) {
          erase_editor_cursor_box();
        }
        else {
          draw_editor_cursor_box(&g_map_cursor);
        }
      }
      if (in_redraw != WIN_BUDGET) {
        do_pending_budget();
      }
      if (g_earthquake_shake != 0) {
        blink_map_cursor();
      }
    }
    wind_update(END_UPDATE);
  } while( true );
}

void blink_map_cursor(void)

{
  long lVar1;
  short sVar2;
  
  sVar2 = g_map_cursor;
  lVar1 = g_vbl_ticks;
  if (g_map_cursor == 0) {
    g_map_cursor = 1;
  }
  g_earthquake_shake = 0;
  while ((ulong)(g_vbl_ticks - lVar1) < 0xfa) {
    play_sfx(SND_HONK);
    g_map_cursor = g_map_cursor + -1;
    draw_map_tile(&g_map_cursor,0,0);
    draw_all_sprites();
    draw_window_object(0,0x13);
    task_yield(2);
    play_sfx(SND_HONK);
    g_map_cursor = g_map_cursor + 1;
    draw_map_tile(&g_map_cursor,0,0);
    draw_all_sprites();
    draw_window_object(0,0x13);
    task_yield(2);
  }
  g_map_cursor = sVar2;
  draw_map_tile(&g_map_cursor,0,0);
  draw_all_sprites();
  draw_window_object(0,0x13);
  return;
}

void do_pending_budget(void)

{
  if (budget_pending != 0) {
    sound_stop();
    clear_messages();
    calc_budget_funding(0,&g_dialog_grow_rect);
    budget_pending = 0;
  }
  return;
}

BOOL menu_title_normal(uint key)

{
  char cVar1;
  uint uVar2;
  short sVar3;
  
  uVar2 = key & 0xff;
  if (uVar2 != 0) {
    if (uVar2 < 0x21) {
      cVar1 = g_key_caps_table[key >> 8];
      if (cVar1 == 'B') {
        menu_tnormal(g_menu_tree,7,NO);
        handle_menu_select(MENU_TITLE_WINDOWS,MENU_BUDGET);
        return YES;
      }
      if (cVar1 == 'E') {
        menu_tnormal(g_menu_tree,7,NO);
        handle_menu_select(MENU_TITLE_WINDOWS,MENU_EVALUATION);
        return YES;
      }
      if (cVar1 == 'G') {
        menu_tnormal(g_menu_tree,7,NO);
        handle_menu_select(MENU_TITLE_WINDOWS,MENU_GRAPHS);
        return YES;
      }
      if (cVar1 == 'L') {
        menu_tnormal(g_menu_tree,4,NO);
        handle_menu_select(MENU_TITLE_FILE,MENU_LOAD_CITY);
        return YES;
      }
      if (cVar1 == 'M') {
        menu_tnormal(g_menu_tree,7,NO);
        handle_menu_select(MENU_TITLE_WINDOWS,MENU_MAPS);
        return YES;
      }
      if (cVar1 == 'P') {
        menu_tnormal(g_menu_tree,4,NO);
        handle_menu_select(MENU_TITLE_FILE,MENU_LOAD_SCENARIO);
        return YES;
      }
      if (cVar1 == 'S') {
        menu_tnormal(g_menu_tree,4,NO);
        sVar3 = obj_is_enabled(g_menu_tree,0x17);
        if (sVar3 == 0) {
          handle_menu_select(MENU_TITLE_FILE,MENU_SAVE_AS);
        }
        else {
          handle_menu_select(MENU_TITLE_FILE,MENU_SAVE);
        }
        return YES;
      }
    }
    else if (uVar2 < 0x44) {
      if ((((uVar2 == L'0') || (uVar2 == L'1')) || (uVar2 == L'2')) || (uVar2 == 0x33)) {
        g_sim_speed = uVar2 - L'0';
        return YES;
      }
    }
    else if (uVar2 == L'E') {
      if (g_money_cheat_state == 3) {
        g_money_cheat_state = 4;
        return YES;
      }
    }
    else if (uVar2 == L'M') {
      if (g_money_cheat_state == 0) {
        g_money_cheat_state = 1;
        return YES;
      }
    }
    else if (uVar2 == L'N') {
      if (g_money_cheat_state == 2) {
        g_money_cheat_state = 3;
        return YES;
      }
    }
    else if (uVar2 == L'O') {
      if (g_money_cheat_state == 1) {
        g_money_cheat_state = 2;
        return YES;
      }
    }
    else if ((uVar2 == L'Y') && (g_money_cheat_state == 4)) {
      g_money_cheat_state = 0;
      if (g_total_funds < 80000) {
        g_total_funds = g_total_funds + 10000;
        set_win_title(WIN_MAPS);
        g_quake_key_count = g_quake_key_count + 1;
      }
      return YES;
    }
  }
  g_money_cheat_state = 0;
  return NO;
}

BOOL handle_win_message(AES_MSG *msg)

{
  undefined2 title;
  undefined2 item;
  WM_MSG_TYPE WVar1;
  WINDOW_ID WVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  
  WVar1 = msg->msg_type;
  if (WVar1 == MN_SELECTED) {
    title = msg->handle;
    item = (msg->rect).g_x;
    handle_menu_select(title,item);
  }
  else if (WVar1 == WM_REDRAW) {
    redraw_window(msg->handle,&msg->rect);
  }
  else if (WVar1 == WM_TOPPED) {
    wind_set(msg->handle,WF_TOP,0,0,0,0);
  }
  else if (WVar1 == WM_CLOSED) {
    uVar3 = 7;
    uVar4 = 0x30f0;
    WVar2 = win_find_by_handle(msg->handle);
    close_window(WVar2,(GRECT *)CONCAT22(uVar3,uVar4));
  }
  else {
    if (WVar1 != WM_MOVED) {
      return NO;
    }
    WVar2 = win_find_by_handle(msg->handle);
    calc_window_work_area(WVar2,&msg->rect);
    win_set(WVar2,WF_CURRXYWH,&msg->rect);
  }
  return YES;
}

void win_event_loop(void)

{
  WINDOW_ID WVar1;
  WINDOW_ID WVar2;
  EVNT_MASK msgType;
  WM_MSG_TYPE win_msg;
  
  while (g_return_to_title == NO) {
    WVar1 = get_top_window();
    if (WVar1 == WIN_NONE) {
      msgType = evnt_multi(MU_TIMER|MU_MESAG|MU_KEYBD,1,0,1,0,0,0,0,0,0,0,0,0,0,
                           (short *)&stack0xffffffea,0,0,&g_ev_mouse_x,&g_ev_mouse_y,&g_ev_mbutton,
                           &g_ev_kstate,&g_ev_key,&g_ev_clicks,(short *)CONCAT22(0xffff,win_msg));
      wind_update(BEG_UPDATE);
      if ((msgType & MU_MESAG) != 0) {
        handle_win_message((AES_MSG *)&stack0xffffffea);
      }
      if ((msgType & MU_KEYBD) != 0) {
        menu_title_normal(g_ev_key);
      }
      wind_update(END_UPDATE);
      if (msgType == MU_TIMER) {
        task_yield(0);
      }
    }
    else if (WVar1 == WIN_EDIT) {
      edit_window_loop();
    }
    else if (WVar1 == WIN_MAPS) {
      maps_window_loop();
    }
    else if (WVar1 == WIN_GRAPHS) {
      graphs_window_loop();
    }
    else if (WVar1 == WIN_BUDGET) {
      while( true ) {
        WVar2 = get_top_window();
        if (WVar2 != WIN_BUDGET) break;
        task_yield((ulong)WVar1);
      }
    }
  }
  return;
}

void run_evaluation_dialog(GRECT *rect)

{
  long *plVar1;
  undefined4 uVar2;
  long lVar3;
  void *pvVar4;
  uint uVar6;
  char *pcVar5;
  EVNT_MASK msgType;
  short *unaff_D3;
  undefined2 uVar7;
  undefined2 uVar8;
  int iVar9;
  short sVar10;
  short sVar11;
  int iVar12;
  int iVar13;
  short asStack_18 [8];
  OBJECT *local_8;
  
  local_8 = get_tree(TREE_EVALUATION);
  sVar10 = 5;
  lVar3 = ldiv(sim_clock,0x30);
  pcVar5 = (char *)(lVar3 + 0x76c);
  pvVar4 = obj_get_spec(local_8,2);
  format_int_rjust((long)pvVar4,pcVar5,sVar10);
  sVar11 = 3;
  iVar9 = votes_yes >> 0xf;
  sVar10 = votes_yes;
  pvVar4 = obj_get_spec(local_8,8);
  format_int_rjust((long)pvVar4,(char *)CONCAT22(iVar9,sVar10),sVar11);
  sVar11 = 3;
  iVar9 = votes_no >> 0xf;
  sVar10 = votes_no;
  pvVar4 = obj_get_spec(local_8,0xd);
  format_int_rjust((long)pvVar4,(char *)CONCAT22(iVar9,sVar10),sVar11);
  for (iVar9 = 0; iVar9 < 4; iVar9 = iVar9 + 1) {
    plVar1 = *(long **)((long)&local_8->ob_spec +
                       (long)(*(int *)((long)eval_problem_obj_idx + (long)(iVar9 * 2)) * 0x18));
    iVar12 = *(int *)((long)g_problem_order + (long)(iVar9 * 2));
    if (*(int *)((long)g_problem_votes + (long)(iVar12 * 2)) == 0) {
      *(undefined1 *)*plVar1 = 0;
    }
    else {
      if (*(int *)((long)g_problem_votes + (long)(iVar12 * 2)) < 0x14) {
        uVar6 = 0x200;
      }
      else {
        uVar6 = 0x400;
      }
      *(uint *)((long)plVar1 + 0x12) = uVar6 | *(uint *)((long)plVar1 + 0x12) & 0xf0ff;
      format_int_rjust(*plVar1,(char *)(long)*(int *)((long)g_problem_votes + (long)(iVar12 * 2)),3)
      ;
      strcat((char *)*plVar1,s___0005ceac);
      strcat((char *)*plVar1,*(char **)((long)g_problem_names + (long)(iVar12 << 2)));
    }
  }
  iVar12 = 0;
  iVar9 = 0xe;
  uVar7 = (undefined2)((ulong)city_pop >> 0x10);
  uVar8 = (undefined2)city_pop;
  pcVar5 = obj_get_spec(local_8,0xf);
  format_money_commas(pcVar5,CONCAT22(uVar7,uVar8),iVar9,iVar12);
  iVar12 = 0;
  iVar9 = 0xe;
  uVar7 = (undefined2)((ulong)city_pop_delta >> 0x10);
  uVar8 = (undefined2)city_pop_delta;
  pcVar5 = obj_get_spec(local_8,0x18);
  format_money_commas(pcVar5,CONCAT22(uVar7,uVar8),iVar9,iVar12);
  sVar10 = 0xf;
  uVar7 = (undefined2)((ulong)city_assessed_value >> 0x10);
  uVar8 = (undefined2)city_assessed_value;
  pvVar4 = obj_get_spec(local_8,0x13);
  format_dollars((long)pvVar4,(char *)CONCAT22(uVar7,uVar8),sVar10);
  uVar2 = *(undefined4 *)((long)g_city_class_names + (long)(city_class << 2));
  uVar7 = (undefined2)((ulong)uVar2 >> 0x10);
  uVar8 = (undefined2)uVar2;
  pcVar5 = obj_get_spec(local_8,0x15);
  strcpy(pcVar5,(char *)CONCAT22(uVar7,uVar8));
  uVar2 = *(undefined4 *)((long)g_level_names + (long)(g_game_level << 2));
  uVar7 = (undefined2)((ulong)uVar2 >> 0x10);
  uVar8 = (undefined2)uVar2;
  pcVar5 = obj_get_spec(local_8,0x17);
  strcpy(pcVar5,(char *)CONCAT22(uVar7,uVar8));
  iVar13 = 0;
  iVar12 = 5;
  iVar9 = city_score >> 0xf;
  sVar10 = city_score;
  pcVar5 = obj_get_spec(local_8,0x1b);
  format_money_commas(pcVar5,CONCAT22(iVar9,sVar10),iVar12,iVar13);
  iVar13 = 0;
  iVar12 = 5;
  iVar9 = city_score_delta >> 0xf;
  sVar10 = city_score_delta;
  pcVar5 = obj_get_spec(local_8,0x1c);
  format_money_commas(pcVar5,CONCAT22(iVar9,sVar10),iVar12,iVar13);
  run_window_dialog(local_8,0,rect,1);
  while( true ) {
    msgType = evnt_multi(MU_TIMER|MU_BUTTON|MU_KEYBD,1,1,1,0,0,0,0,0,0,0,0,0,0,asStack_18,0,0,
                         &g_ev_mouse_x,&g_ev_mouse_y,&g_ev_mbutton,&g_ev_kstate,&g_ev_key,
                         &g_ev_clicks,unaff_D3);
    if ((msgType & (MU_BUTTON|MU_KEYBD)) != 0) break;
    task_yield(0);
  }
  run_window_dialog(local_8,0,rect,4);
  return;
}

/* SimCity money formatter (NOT dLibs): formats long value right-justified in width chars, prepends
   '$' and '-', calls format_money_commas. (Misnomer: takes a long value, not dLibs itoa's int.) */

char * format_dollars(long value,char *buf,short width)

{
  char *extraout_D0;
  undefined1 *puVar1;
  int in_stack_0000000e;
  
  puVar1 = (undefined1 *)value;
  if ((long)buf < 0) {
    buf = (char *)-(long)buf;
    puVar1 = (undefined1 *)(value + 1);
    *(undefined1 *)value = 0x2d;
    width = width + -1;
  }
  *puVar1 = 0x24;
  format_money_commas(puVar1 + 1,(long)buf,width + -1,in_stack_0000000e);
  return extraout_D0;
}

void format_money_commas(char *buf,long amount,int width,int abbreviate)

{
  char cVar1;
  long lVar2;
  int iVar3;
  char *pcVar4;
  char *pcVar5;
  
  pcVar4 = buf;
  if (amount < 0) {
    amount = -amount;
    pcVar4 = buf + 1;
    *buf = '-';
    width = width + -1;
  }
  pcVar5 = pcVar4;
  for (iVar3 = 0; iVar3 < width; iVar3 = iVar3 + 1) {
    *pcVar5 = ' ';
    pcVar5 = pcVar5 + 1;
  }
  *pcVar5 = '\0';
  if ((999999 < amount) && (abbreviate != 0)) {
    amount = ldiv(amount,1000000);
    pcVar5 = pcVar5 + -1;
    *pcVar5 = 'M';
  }
  iVar3 = 0;
  do {
    if (iVar3 == 3) {
      pcVar5[-1] = ',';
      iVar3 = 0;
    }
    else {
      lVar2 = lrem(amount,10);
      pcVar5[-1] = (char)lVar2 + '0';
      amount = ldiv(amount,10);
      iVar3 = iVar3 + 1;
    }
    pcVar5 = pcVar5 + -1;
  } while ((amount != 0) && (pcVar4 < pcVar5));
  do {
    cVar1 = *pcVar5;
    *pcVar4 = cVar1;
    pcVar4 = pcVar4 + 1;
    pcVar5 = pcVar5 + 1;
  } while (cVar1 != '\0');
  return;
}

/* SimCity number formatter (NOT dLibs): long value -> right-justified base-10 in width chars,
   space-padded (uses ldiv/lrem). Not dLibs ltoa (no radix/_numstr). */

char * format_int_rjust(long value,char *buf,short width)

{
  char cVar1;
  long lVar2;
  int iVar3;
  char *pcVar4;
  char *pcVar5;
  
  pcVar4 = (char *)value;
  if ((long)buf < 0) {
    buf = (char *)-(long)buf;
    pcVar4 = (char *)(value + 1);
    *(undefined1 *)value = 0x2d;
    width = width + -1;
  }
  pcVar5 = pcVar4;
  for (iVar3 = 0; iVar3 < width; iVar3 = iVar3 + 1) {
    *pcVar5 = ' ';
    pcVar5 = pcVar5 + 1;
  }
  *pcVar5 = '\0';
  do {
    lVar2 = lrem((long)buf,10);
    pcVar5 = pcVar5 + -1;
    *pcVar5 = (char)lVar2 + '0';
    buf = (char *)ldiv((long)buf,10);
    if (buf == (char *)0x0) break;
  } while (pcVar4 < pcVar5);
  do {
    cVar1 = *pcVar5;
    *pcVar4 = cVar1;
    pcVar4 = pcVar4 + 1;
    pcVar5 = pcVar5 + 1;
  } while (cVar1 != '\0');
  return buf;
}

short abs(short n)

{
  if (n < 0) {
    n = -n;
  }
  return n;
}

BOOL is_auto_bulldozable(TILE_TYPE tile)

{
  BOOL BVar1;
  
  if (((((int)tile < 5) || (0x2f < (int)tile)) && (((int)tile < 0xd2 || (0xdc < (int)tile)))) &&
     (((int)tile < 0x35d || (0x365 < (int)tile)))) {
    BVar1 = NO;
  }
  else {
    BVar1 = YES;
  }
  return BVar1;
}

/* WARNING: Removing unreachable block (ram,0x0003d61e) */
/* do_tool(pos): applies the current build tool (g_current_tool) at a map position. Reads the
   16-byte tool descriptor at tool_table (0x5cfb0)[tool] = {cost, tile id, footprint size @+3, flags
   @+4, ...}, checks funds (tool_cost_table[tool]) and terrain, auto-bulldozes if needed, stamps the
   tile(s), and charges the cost. Returns a placement result code. Central handler for all palette +
   keyboard build actions. */

short do_tool(int *pos)

{
  long lVar1;
  uint uVar2;
  uint x;
  uint y;
  TILE_TYPE TVar3;
  int size;
  BOOL BVar4;
  short sVar5;
  int iVar6;
  int iVar7;
  int iVar8;
  TILE_TYPE *tile_ptr;
  uint *puVar9;
  TILE_TYPE *pTVar10;
  uint *puVar11;
  uint local_14;
  long local_c;
  int local_8;
  uint local_6;
  
  lVar1 = (long)(int)(g_current_tool << 4);
  local_8 = 0;
  local_6 = *(uint *)(lVar1 + 0x5cfbe);
  local_c = *(long *)(lVar1 + 0x5cfb6);
  size = (int)*(char *)(lVar1 + 0x5cfb3);
  iVar8 = *(int *)(lVar1 + 0x5cfc0);
  uVar2 = *(uint *)(lVar1 + 0x5cfb4);
  local_14 = uVar2 & 0xf7ff;
  iVar6 = *pos - g_win0_clip_rect.g_x >> 3;
  iVar7 = pos[1] - g_win0_clip_rect.g_y >> 3;
  g_tool_view_x = iVar6 + -1;
  if (g_tool_view_x < 0) {
    g_tool_view_x = 0;
  }
  g_tool_view_y = iVar7 + -1;
  if (g_tool_view_y < 0) {
    g_tool_view_y = 0;
  }
  x = iVar6 + g_map_cursor;
  y = iVar7 + g_map_view_y;
  g_tool_map_x = x - 1;
  if (g_tool_map_x < 0) {
    g_tool_map_x = 0;
  }
  g_tool_map_y = y - 1;
  if (g_tool_map_y < 0) {
    g_tool_map_y = 0;
  }
  if ((((iVar6 < 0) || (iVar7 < 0)) || (g_map_view_w < size + iVar6)) ||
     (g_map_view_h < size + iVar7)) {
    return 0;
  }
  if ((((int)x < 0) || (0x78 < (int)(size + x))) || (((int)y < 0 || (100 < (int)(size + y))))) {
    return 0;
  }
  tile_ptr = (TILE_TYPE *)(*(long *)((long)map_col_ptrs + (long)(int)(x * 4)) + (long)(int)(y * 2));
  TVar3 = *tile_ptr & 0x3ff;
  if (g_current_tool == TOOL_BULLDOZER) {
    do_bulldoze(x,y);
  }
  else if (((g_current_tool == TOOL_ROAD) || (g_current_tool == TOOL_POWER)) ||
          (g_current_tool == TOOL_RAIL)) {
    sVar5 = connect_tile(x,y,tile_ptr,g_current_tool);
    if (sVar5 != 0) {
      if (sVar5 != 0x21) {
        return sVar5;
      }
      set_win_title(WIN_MAPS);
      return 0x21;
    }
  }
  else {
    if (g_current_tool == TOOL_PARK) {
      if ((TVar3 == FOUNTAIN) || (((LASTTREE|RIVER_EDGE) < TVar3 && (TVar3 < WOODS5))))
      goto LAB_0003d712;
      sVar5 = Rand(4);
      local_14 = 0;
      if (sVar5 == 4) {
        local_6 = 0x3b48;
      }
      else {
        local_6 = sVar5 + 0x3028;
      }
    }
    for (iVar6 = 0; iVar6 < size; iVar6 = iVar6 + 1) {
      pTVar10 = tile_ptr;
      for (iVar7 = 0; iVar7 < size; iVar7 = iVar7 + 1) {
        TVar3 = *pTVar10 & 0x3ff;
        if ((TVar3 < RIVER) || (CHANNEL < TVar3)) {
          if (g_auto_bulldoze == NO) {
            if (TVar3 != DIRT) {
              return 0x22;
            }
          }
          else if (TVar3 != DIRT) {
            BVar4 = is_auto_bulldozable(TVar3);
            if (BVar4 == NO) {
              return 0x22;
            }
            local_8 = local_8 + 1;
          }
        }
        else {
          if (iVar8 == 0) {
            return 0x2c;
          }
          local_6 = *(uint *)(lVar1 + 0x5cfc0);
          local_c = *(long *)(lVar1 + 0x5cfba);
        }
        pTVar10 = pTVar10 + 1;
      }
      tile_ptr = tile_ptr + 100;
    }
    if ((g_total_funds - local_c) - (long)local_8 < 0) {
      return 0x21;
    }
    g_total_funds = g_total_funds - (local_c + local_8);
    puVar9 = (uint *)(*(long *)((long)map_col_ptrs + (long)(int)(x * 4)) + (long)(int)(y * 2));
    for (iVar8 = 0; iVar8 < size; iVar8 = iVar8 + 1) {
      puVar11 = puVar9;
      for (iVar6 = 0; iVar6 < size; iVar6 = iVar6 + 1) {
        if (iVar6 == 1) {
          if (iVar8 == 1) {
            *puVar11 = local_14 | local_6 | 0x1400;
          }
          else if (iVar8 == 2) {
            *puVar11 = uVar2 & 0x800 | local_14 | local_6;
          }
          else {
            *puVar11 = local_14 | local_6;
          }
        }
        else {
          *puVar11 = local_14 | local_6;
        }
        local_6 = local_6 + 1;
        puVar11 = puVar11 + 100;
      }
      puVar9 = puVar9 + 1;
    }
    connect_zone_borders(x,y,size);
  }
LAB_0003d712:
  set_win_title(WIN_MAPS);
  return 1;
}

void dialog_interact(short btn_mask)

{
  BOOL BVar1;
  EVNT_MASK msgType;
  short sVar2;
  short sVar3;
  short *unaff_D3;
  GRECT local_28;
  MSG local_20;
  int local_1e;
  short asStack_1c [8];
  undefined4 local_c;
  undefined4 local_8;
  
  local_1e = 0;
  local_c = 0;
  local_8 = CONCAT22(g_ev_mouse_x,g_ev_mouse_y) & 0xfff8fff8;
  while( true ) {
    local_20 = do_tool(&g_view_box_rect.g_x);
    if (local_20 == MSG_MORE_RESIDENTIAL) {
      if (g_current_tool == TOOL_BULLDOZER) {
        play_bulldoze_sound();
      }
      else if ((int)g_current_tool < 5) {
        play_sfx(SND_BUILD);
      }
      else {
        play_sfx(SND_BUILD_ZONE);
      }
      erase_map_view_box();
      local_28.g_w = (g_view_box_rect.g_w >> 3) + 2;
      local_28.g_h = local_28.g_w;
      local_28.g_x = g_tool_map_x;
      local_28.g_y = g_tool_map_y;
      BVar1 = rc_intersect((GRECT *)&g_map_cursor,&local_28);
      if (BVar1 != NO) {
        draw_map_tile(&local_28.g_x,g_tool_view_x,g_tool_view_y);
        draw_all_sprites();
        local_28.g_x = g_view_box_rect.g_x + -8;
        local_28.g_y = g_view_box_rect.g_y + -8;
        local_28._4_4_ =
             CONCAT22(g_view_box_rect.g_w + 0x1f,g_view_box_rect.g_h + 0x10) & 0xfff0ffff;
        BVar1 = rc_intersect(&g_window_table[0].work,&local_28);
        if (BVar1 != NO) {
          objc_draw(main_window_tree,0x13,1,local_28.g_x,local_28.g_y,local_28.g_w,local_28.g_h);
        }
      }
      g_city_dirty = YES;
    }
    else {
      play_sfx(SND_BUILD_FAIL);
      if (local_1e == 0) {
        g_message = local_20;
      }
    }
    local_1e = (int)*(char *)((long)(int)(g_current_tool << 4) + 0x5cfb2);
    if (local_1e == 0) break;
    msgType = evnt_multi(MU_M2|MU_M1|MU_BUTTON,1,btn_mask,0,1,g_win0_clip_rect.g_x,
                         g_win0_clip_rect.g_y,g_win0_clip_rect.g_w,g_win0_clip_rect.g_h,1,
                         (short)(local_8 >> 0x10),(short)local_8,8,8,asStack_1c,0,0,&g_ev_mouse_x,
                         &g_ev_mouse_y,&g_ev_mbutton,&g_ev_kstate,&g_ev_key,&g_ev_clicks,unaff_D3);
    if ((msgType & (MU_M1|MU_BUTTON)) != 0) {
      play_drag_tick_sound();
      return;
    }
    if ((g_ev_kstate & 3U) == 0) {
      local_c = 0;
    }
    else if (local_c._0_2_ == 0) {
      if (local_c._2_2_ == 0) {
        sVar2 = abs(g_ev_mouse_x - local_8._0_2_);
        sVar3 = abs(g_ev_mouse_y - local_8._2_2_);
        if (sVar2 < sVar3) {
          local_c = CONCAT22(local_8._0_2_,local_c._2_2_);
        }
        else {
          local_c = CONCAT22(local_c._0_2_,local_8._2_2_);
        }
      }
      else {
        g_ev_mouse_y = local_c._2_2_;
      }
    }
    else {
      g_ev_mouse_x = local_c._0_2_;
    }
    local_8 = CONCAT22(g_ev_mouse_x,g_ev_mouse_y) & 0xfff8fff8;
    draw_map_view_box((GRECT *)&local_8);
  }
  return;
}

void connect_zone_borders(short x,short y,int size)

{
  uint scan_x;
  uint x_00;
  uint scan_y;
  uint y_00;
  int iVar1;
  void *pvVar2;
  
  pvVar2 = (void *)(*(long *)((long)map_col_ptrs + (long)(int)(scan_x << 2)) +
                   (long)(int)((scan_y - 1) * 2));
  for (iVar1 = 0; iVar1 < size; iVar1 = iVar1 + 1) {
    connect_tile(scan_x,scan_y - 1,pvVar2,CONNECT_FIX);
    pvVar2 = (void *)((long)pvVar2 + 200);
    scan_x = scan_x + 1;
  }
  pvVar2 = (void *)(*(long *)((long)map_col_ptrs + (long)(int)(scan_x << 2)) +
                   (long)(int)(scan_y * 2));
  for (iVar1 = 0; iVar1 < size; iVar1 = iVar1 + 1) {
    connect_tile(scan_x,scan_y,pvVar2,CONNECT_FIX);
    pvVar2 = (void *)((long)pvVar2 + 2);
    scan_y = scan_y + 1;
  }
  pvVar2 = (void *)(*(long *)((long)map_col_ptrs + (long)(int)((scan_x - 1) * 4)) +
                   (long)(int)(scan_y * 2));
  x_00 = scan_x - 1;
  for (iVar1 = 0; iVar1 < size; iVar1 = iVar1 + 1) {
    connect_tile(x_00,scan_y,pvVar2,CONNECT_FIX);
    pvVar2 = (void *)((long)pvVar2 + -200);
    x_00 = x_00 - 1;
  }
  pvVar2 = (void *)(*(long *)((long)map_col_ptrs + (long)(int)(x_00 << 2)) +
                   (long)(int)((scan_y - 1) * 2));
  y_00 = scan_y - 1;
  for (iVar1 = 0; iVar1 < size; iVar1 = iVar1 + 1) {
    connect_tile(x_00,y_00,pvVar2,CONNECT_FIX);
    pvVar2 = (void *)((long)pvVar2 + -2);
    y_00 = y_00 - 1;
  }
  return;
}

short do_bulldoze(int x,int y)

{
  uint *tile_ptr;
  uint tile;
  short local_10;
  int local_e;
  int local_a;
  int local_8;
  uint local_6;
  
  tile_ptr = (uint *)(*(long *)((long)map_col_ptrs + (long)(x << 2)) + (long)(y * 2));
  local_6 = *tile_ptr;
  tile = local_6 & 0x3ff;
  local_10 = 1;
  if ((local_6 & 0x400) == 0) {
    if (((tile == 2) || (tile == 3)) || (tile == 4)) {
      if (5 < g_total_funds) {
        local_10 = connect_tile(x,y,tile_ptr,CONNECT_BULLDOZE);
        if (tile != (*tile_ptr & 0x3ff)) {
          g_total_funds = g_total_funds + -5;
        }
      }
    }
    else {
      local_10 = connect_tile(x,y,tile_ptr,CONNECT_BULLDOZE);
    }
  }
  else if (0 < g_total_funds) {
    g_total_funds = g_total_funds + -1;
    local_e = get_zone_size(tile);
    if (local_e == 0) {
      local_e = get_zone_origin_offset(tile,&local_8,&local_a);
    }
    else {
      local_8 = -(local_e + -1 >> 1);
      local_a = -(local_e + -1 >> 1);
    }
    put_rubble(local_8 + x,local_a + y,local_e);
    if (tile == 0x199) {
      disaster_request = DISASTER_TORNADO;
    }
  }
  return local_10;
}

void put_rubble(int x,int y,int size)

{
  uint uVar1;
  int iVar2;
  int iVar3;
  uint *puVar4;
  uint *puVar5;
  
  play_sfx(SND_RUBBLE);
  puVar4 = (uint *)(*(long *)((long)map_col_ptrs + (long)(x << 2)) + (long)(y * 2));
  iVar2 = size;
  while (puVar5 = puVar4, iVar3 = size, iVar2 != 0) {
    while (iVar3 != 0) {
      uVar1 = *puVar5 & 0x3ff;
      if (((uVar1 != 0x34) && (uVar1 != 0)) && (uVar1 != 0x38)) {
        uVar1 = Rand(2);
        *puVar5 = uVar1 | 0x1b5c;
      }
      puVar5 = puVar5 + 1;
      iVar3 = iVar3 + -1;
    }
    puVar4 = puVar4 + 100;
    iVar2 = iVar2 + -1;
  }
  return;
}

short get_zone_size(int tile)

{
  short sVar1;
  
  if (((tile < 0xef) || (0x2b4 < tile)) && ((tile < 0x2f9 || (0x30a < tile)))) {
    if ((((tile < 0x2b5) || (0x2c4 < tile)) && ((tile < 0x2e9 || (0x2f8 < tile)))) &&
       ((tile < 0x30b || (0x33a < tile)))) {
      sVar1 = 0;
    }
    else {
      sVar1 = 4;
    }
  }
  else {
    sVar1 = 3;
  }
  return sVar1;
}

short get_zone_origin_offset(int tile,int *dx,int *dy)

{
  if (tile < 0x32c) {
    if (tile < 0x2e7) {
      if (tile == 0x2ba) {
LAB_0003de32:
        *dx = 0;
        *dy = 0;
        return 4;
      }
      if (tile != 699) {
        if (tile != 0x2be) {
          if (tile != 0x2bf) {
LAB_0003dda6:
            if ((0x2c4 < tile) && (tile < 0x2e9)) {
              *dx = -(tile + -0x2c5) % 6;
              *dy = -(tile + -0x2c5) / 6;
              return 6;
            }
            *dx = 0;
            *dy = 0;
            return 0;
          }
          goto LAB_0003ddfa;
        }
        goto LAB_0003de0e;
      }
    }
    else {
      if (tile == 0x2ee) goto LAB_0003de32;
      if (tile != 0x2ef) {
        if (tile == 0x2f2) {
LAB_0003de0e:
          *dx = 0;
          *dy = -1;
          return 4;
        }
        if (tile != 0x2f3) {
          if (tile == 0x310) goto LAB_0003de32;
          if (tile == 0x311) goto LAB_0003de20;
          if (tile == 0x314) goto LAB_0003de0e;
          if (tile != 0x315) goto LAB_0003dda6;
        }
LAB_0003ddfa:
        *dx = -1;
        *dy = -1;
        return 4;
      }
    }
  }
  else {
    if (tile == 0x330) goto LAB_0003de32;
    if (tile != 0x331) {
      if (tile == 0x334) goto LAB_0003de0e;
      if (tile == 0x335) goto LAB_0003ddfa;
      if (((tile != 0x39c) && (tile != 0x39d)) && (tile != 0x39e)) goto LAB_0003dda6;
    }
  }
LAB_0003de20:
  *dx = -1;
  *dy = 0;
  return 4;
}

/* build-funds helper (register: D5=funds, D6=cost, D4=result). If funds<cost: D4=0x21 (cant-afford
   code) + set carry. NOT a connection-edge check. */

void funds_check_afford(void)

{
  return;
}

/* build-funds helper: D5(funds) -= D6(cost); D4=0 (ok). The 'spend' step. NOT get-result. */

void funds_deduct(void)

{
  return;
}

short connect_tile(uint x,uint y,void *tile_ptr,CONNECT_CMD command)

{
  long lVar1;
  int extraout_D0u;
  short sVar2;
  undefined4 unaff_D4;
  undefined4 unaff_D5;
  undefined2 uVar3;
  undefined2 uVar4;
  
  lVar1 = g_total_funds;
  uVar4 = (undefined2)((ulong)unaff_D5 >> 0x10);
  sVar2 = (short)((ulong)unaff_D4 >> 0x10);
  uVar3 = (undefined2)unaff_D4;
  if ((x < 120) && (y < 100)) {
    if (command == CONNECT_FIX) {
      fix_zone();
      sVar2 = funds_commit(sVar2,CONCAT22(uVar3,uVar4));
      return sVar2;
    }
    if (command == CONNECT_BULLDOZE) {
      conn_tile();
      fix_zone();
      sVar2 = funds_commit(sVar2,CONCAT22(uVar3,uVar4));
      return sVar2;
    }
    lay_doze();
    if (extraout_D0u == 1) {
      do_roads();
      fix_zone();
      sVar2 = funds_commit(sVar2,CONCAT22(uVar3,uVar4));
      return sVar2;
    }
    if (extraout_D0u == 2) {
      lay_wire();
      fix_zone();
      sVar2 = funds_commit(sVar2,CONCAT22(uVar3,uVar4));
      return sVar2;
    }
    if (extraout_D0u == 3) {
      lay_rail();
      fix_zone();
      sVar2 = funds_commit(sVar2,CONCAT22(uVar3,uVar4));
      return sVar2;
    }
  }
  g_total_funds = lVar1;
  return 0;
}

void lay_doze(void)

{
  uint uVar1;
  uint *tile_ptr;
  undefined2 *tile_ptr_out;
  bool bVar2;
  
  if ((g_auto_bulldoze != NO) && ((*tile_ptr & 0x1000) != 0)) {
    uVar1 = neutralize_road();
    if ((uVar1 == 0x363) || (((int)uVar1 < 0x40 && (uVar1 != 0)))) {
      bVar2 = false;
      funds_check_afford();
      if (!bVar2) {
        funds_deduct();
        *tile_ptr_out = 0;
      }
    }
  }
  return;
}

void conn_tile(void)

{
  uint uVar1;
  uint *tile_ptr;
  undefined2 *local_A0_20;
  bool bVar2;
  
  bVar2 = false;
  funds_check_afford();
  if (!bVar2) {
    if ((*tile_ptr & 0x1000) == 0) {
      return;
    }
    funds_deduct();
    uVar1 = neutralize_road();
    if ((((uVar1 == 0x40) || (uVar1 == 0x41)) || (uVar1 == 0xd0)) ||
       (((uVar1 == 0xd1 || (uVar1 == 0xe0)) || (uVar1 == 0xe1)))) {
      *local_A0_20 = 2;
      return;
    }
    *local_A0_20 = 0;
  }
  return;
}

void do_roads(void)

{
  uint uVar1;
  uint *extraout_A0;
  undefined2 *extraout_A0_00;
  undefined2 *extraout_A0_01;
  undefined2 *extraout_A0_02;
  undefined2 *extraout_A0_03;
  bool bVar2;
  
  bVar2 = false;
  funds_check_afford();
  if (bVar2) {
    return;
  }
  uVar1 = *extraout_A0 & 0x3ff;
  if (uVar1 == 0) {
    *extraout_A0 = 0x3042;
    funds_deduct();
    return;
  }
  if ((uVar1 < 2) || (4 < uVar1)) {
    if (uVar1 == 0xd2) {
      *extraout_A0 = 0x704e;
      funds_deduct();
      return;
    }
    if (uVar1 == 0xd3) {
      *extraout_A0 = 0x704d;
      funds_deduct();
      return;
    }
    if (uVar1 == 0xe2) {
      *extraout_A0 = 0x30ed;
      funds_deduct();
      return;
    }
    if (uVar1 == 0xe3) {
      *extraout_A0 = 0x30ee;
      funds_deduct();
      return;
    }
  }
  else {
    uVar1 = neutralize_road();
    if ((uVar1 == 0xee) || (((uVar1 != 0x41 && (0x3f < (int)uVar1)) && ((int)uVar1 < 0x4e)))) {
      *extraout_A0_00 = 0x1040;
      funds_deduct();
      return;
    }
    uVar1 = neutralize_road();
    if ((uVar1 == 0xee) || (((uVar1 != 0x41 && (0x3f < (int)uVar1)) && ((int)uVar1 < 0x4e)))) {
      *extraout_A0_01 = 0x1040;
      funds_deduct();
      return;
    }
    uVar1 = neutralize_road();
    if ((uVar1 == 0xed) || (((0x40 < (int)uVar1 && ((int)uVar1 < 0x4f)) && (uVar1 != 0x4d)))) {
      *extraout_A0_02 = 0x1041;
      funds_deduct();
      return;
    }
    uVar1 = neutralize_road();
    if ((uVar1 == 0xed) || (((0x40 < (int)uVar1 && ((int)uVar1 < 0x4f)) && (uVar1 != 0x4d)))) {
      *extraout_A0_03 = 0x1041;
      funds_deduct();
      return;
    }
  }
  return;
}

void lay_rail(void)

{
  uint uVar1;
  undefined2 *extraout_A0;
  undefined2 *extraout_A0_00;
  undefined2 *extraout_A0_01;
  undefined2 *extraout_A0_02;
  undefined2 *extraout_A0_03;
  bool bVar2;
  
  bVar2 = false;
  funds_check_afford();
  if (bVar2) {
    return;
  }
  uVar1 = neutralize_road();
  if (uVar1 == 0) {
    *extraout_A0 = 0x30e2;
    funds_deduct();
    return;
  }
  if (((int)uVar1 < 2) || (4 < (int)uVar1)) {
    if (uVar1 == 0xd2) {
      *extraout_A0 = 0x70de;
      funds_deduct();
      return;
    }
    if (uVar1 == 0xd3) {
      *extraout_A0 = 0x70dd;
      funds_deduct();
      return;
    }
    if (uVar1 == 0x42) {
      *extraout_A0 = 0x30ee;
      funds_deduct();
      return;
    }
    if (uVar1 == 0x43) {
      *extraout_A0 = 0x30ed;
      funds_deduct();
      return;
    }
  }
  else {
    uVar1 = neutralize_road();
    if ((uVar1 == 0xdd) || (((uVar1 != 0xe1 && (0xdf < (int)uVar1)) && ((int)uVar1 < 0xee)))) {
      *extraout_A0_00 = 0x10e0;
      funds_deduct();
      return;
    }
    uVar1 = neutralize_road();
    if ((uVar1 == 0xdd) || (((uVar1 != 0xe1 && (0xdf < (int)uVar1)) && ((int)uVar1 < 0xee)))) {
      *extraout_A0_01 = 0x10e0;
      funds_deduct();
      return;
    }
    uVar1 = neutralize_road();
    if ((uVar1 == 0xde) || (((0xe0 < (int)uVar1 && ((int)uVar1 < 0xef)) && (uVar1 != 0xed)))) {
      *extraout_A0_02 = 0x10e1;
      funds_deduct();
      return;
    }
    uVar1 = neutralize_road();
    if ((uVar1 == 0xde) || (((0xe0 < (int)uVar1 && ((int)uVar1 < 0xef)) && (uVar1 != 0xed)))) {
      *extraout_A0_03 = 0x10e1;
      funds_deduct();
      return;
    }
  }
  return;
}

void lay_wire(void)

{
  uint uVar1;
  undefined2 *extraout_A0;
  undefined2 *extraout_A0_00;
  undefined2 *extraout_A0_01;
  undefined2 *extraout_A0_02;
  undefined2 *puVar2;
  undefined2 *extraout_A0_03;
  bool bVar3;
  
  bVar3 = false;
  funds_check_afford();
  if (bVar3) {
    return;
  }
  uVar1 = neutralize_road();
  if (uVar1 == 0) {
    *extraout_A0 = 0x70d2;
    funds_deduct();
    return;
  }
  if (((int)uVar1 < 2) || (4 < (int)uVar1)) {
    if (uVar1 == 0x42) {
      *extraout_A0 = 0x704d;
      funds_deduct();
      return;
    }
    if (uVar1 == 0x43) {
      *extraout_A0 = 0x704e;
      funds_deduct();
      return;
    }
    if (uVar1 == 0xe2) {
      *extraout_A0 = 0x70dd;
      funds_deduct();
      return;
    }
    if (uVar1 == 0xe3) {
      *extraout_A0 = 0x70de;
      funds_deduct();
      return;
    }
  }
  else {
    puVar2 = extraout_A0;
    if (((((extraout_A0[100] & 0x4000) != 0) &&
         (uVar1 = neutralize_road(), puVar2 = extraout_A0_00, uVar1 != 0x4d)) && (uVar1 != 0xdd)) &&
       (uVar1 != 0xd0)) {
      *extraout_A0_00 = 0x50d1;
      funds_deduct();
      return;
    }
    if ((((puVar2[-100] & 0x4000) != 0) &&
        (uVar1 = neutralize_road(), puVar2 = extraout_A0_01, uVar1 != 0x4d)) &&
       ((uVar1 != 0xdd && (uVar1 != 0xd0)))) {
      *extraout_A0_01 = 0x50d1;
      funds_deduct();
      return;
    }
    if ((((puVar2[-1] & 0x4000) != 0) &&
        (uVar1 = neutralize_road(), puVar2 = extraout_A0_02, uVar1 != 0x4e)) &&
       ((uVar1 != 0xde && (uVar1 != 0xd1)))) {
      *extraout_A0_02 = 0x50d0;
      funds_deduct();
      return;
    }
    if (((((puVar2[1] & 0x4000) != 0) && (uVar1 = neutralize_road(), uVar1 != 0x4e)) &&
        (uVar1 != 0xde)) && (uVar1 != 0xd1)) {
      *extraout_A0_03 = 0x50d0;
      funds_deduct();
      return;
    }
  }
  return;
}

void fix_zone(void)

{
  int scan_x;
  int scan_y;
  
  fix_single_tile();
  if (-1 < scan_y + -1) {
    fix_single_tile();
  }
  if (scan_x + 1 < 0x78) {
    fix_single_tile();
  }
  if (scan_y + 1 < 100) {
    fix_single_tile();
  }
  if (-1 < scan_x + -1) {
    fix_single_tile();
  }
  return;
}

void fix_single_tile(void)

{
  uint uVar1;
  uint uVar2;
  uint extraout_D1w;
  uint extraout_D1w_00;
  uint extraout_D1w_01;
  uint extraout_D1w_02;
  uint extraout_D1w_03;
  uint extraout_D1w_04;
  int unaff_D2w;
  int unaff_D3w;
  uint *extraout_A0;
  uint *extraout_A0_00;
  uint *extraout_A0_01;
  uint *extraout_A0_02;
  uint *extraout_A0_03;
  uint *extraout_A0_04;
  uint *extraout_A0_05;
  uint *puVar3;
  long extraout_A1;
  long extraout_A1_00;
  short *psVar4;
  short *extraout_A1_01;
  short *extraout_A1_02;
  short *extraout_A1_03;
  short *extraout_A1_04;
  
  uVar1 = neutralize_road();
  if ((0x41 < (int)uVar1) && ((int)uVar1 < 0x4d)) {
    neutralize_road();
    neutralize_road();
    neutralize_road();
    uVar2 = neutralize_road();
    uVar1 = extraout_D1w;
    if (((uVar2 == 0xee) || ((0x3f < (int)uVar2 && ((int)uVar2 < 0x4f)))) &&
       ((uVar2 != 0x4e && (((uVar2 != 0xed && (uVar2 != 0x41)) && (0 < unaff_D2w)))))) {
      uVar1 = extraout_D1w | 8;
    }
    *extraout_A0_00 = *(uint *)(extraout_A1 + (int)(uVar1 << 1)) | 0x3000;
    return;
  }
  if ((0xe1 < (int)uVar1) && ((int)uVar1 < 0xed)) {
    neutralize_road();
    neutralize_road();
    neutralize_road();
    uVar2 = neutralize_road();
    uVar1 = extraout_D1w_00;
    if (((0xdc < (int)uVar2) && (((int)uVar2 < 0xef && (uVar2 != 0xde)))) &&
       ((uVar2 != 0xee && ((uVar2 != 0xe1 && (0 < unaff_D2w)))))) {
      uVar1 = extraout_D1w_00 | 8;
    }
    *extraout_A0_01 = *(uint *)(extraout_A1_00 + (int)(uVar1 << 1)) | 0x3000;
    return;
  }
  if ((0xd1 < (int)uVar1) && ((int)uVar1 < 0xdd)) {
    psVar4 = unused_wire_conn_table;
    uVar1 = 0;
    puVar3 = extraout_A0;
    if (((extraout_A0[-1] & 0x4000) != 0) &&
       ((((uVar2 = neutralize_road(), puVar3 = extraout_A0_02, psVar4 = extraout_A1_01,
          uVar1 = extraout_D1w_01, uVar2 != 0xd1 && (uVar2 != 0x4e)) && (uVar2 != 0xde)) &&
        (0 < unaff_D3w)))) {
      uVar1 = extraout_D1w_01 | 1;
    }
    if ((((puVar3[100] & 0x4000) != 0) &&
        (uVar2 = neutralize_road(), puVar3 = extraout_A0_03, psVar4 = extraout_A1_02,
        uVar1 = extraout_D1w_02, uVar2 != 0xd0)) &&
       ((uVar2 != 0x4d && ((uVar2 != 0xdd && (unaff_D2w < 0x77)))))) {
      uVar1 = extraout_D1w_02 | 2;
    }
    if (((((puVar3[1] & 0x4000) != 0) &&
         (uVar2 = neutralize_road(), puVar3 = extraout_A0_04, psVar4 = extraout_A1_03,
         uVar1 = extraout_D1w_03, uVar2 != 0xd1)) && (uVar2 != 0x4e)) &&
       ((uVar2 != 0xde && (unaff_D3w < 99)))) {
      uVar1 = extraout_D1w_03 | 4;
    }
    if ((((puVar3[-100] & 0x4000) != 0) &&
        (uVar2 = neutralize_road(), puVar3 = extraout_A0_05, psVar4 = extraout_A1_04,
        uVar1 = extraout_D1w_04, uVar2 != 0xd0)) &&
       ((uVar2 != 0x4d && ((uVar2 != 0xdd && (0 < unaff_D2w)))))) {
      uVar1 = extraout_D1w_04 | 8;
    }
    *puVar3 = *(uint *)((long)psVar4 + (long)(int)(uVar1 << 1)) | 0x7000;
    return;
  }
  return;
}

uint neutralize_road(void)

{
  uint tile;
  uint uVar1;
  
  uVar1 = tile & 0x3ff;
  if ((0x3f < uVar1) && (uVar1 < 0xd0)) {
    uVar1 = (tile & 0xf) + 0x40;
  }
  return uVar1;
}

/* build-funds helper: writes updated funds (D5) back to g_total_funds and returns the result code
   (D4->D0). Epilogue of the lay_*/connect_tile spend. */

short funds_commit(short result,long funds)

{
  short unaff_D4w;
  long unaff_D5;
  
  g_total_funds = unaff_D5;
  return unaff_D4w;
}

void draw_map_view_box(GRECT *rect)

{
  BOOL BVar1;
  
  erase_map_view_box();
  g_view_box_rect.g_x = rect->g_x & 0xfff8;
  g_view_box_rect.g_y = rect->g_y & 0xfff8;
  g_view_box_rect.g_w = *(short *)((long)unused_conn_flags_table + (long)(int)(g_current_tool * 2));
  g_view_box_rect.g_h = g_view_box_rect.g_w;
  BVar1 = clip_rect_to_bounds(&g_view_box_rect.g_x,&g_win0_clip_rect.g_x);
  if (BVar1 != NO) {
    draw_graph(g_window_table[0].handle,&g_view_box_rect.g_x,&g_win0_clip_rect);
  }
  g_view_box_drawn = (BOOL)(BVar1 != NO);
  return;
}

void erase_map_view_box(void)

{
  if (g_view_box_drawn != NO) {
    draw_graph(g_window_table[0].handle,&g_view_box_rect.g_x,&g_win0_clip_rect);
    g_view_box_drawn = NO;
  }
  return;
}

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void draw_editor_cursor_box(int *pt)

{
  BOOL BVar1;
  
  erase_editor_cursor_box();
  g_cursor_box_rect.g_x = *pt + g_win1_clip_rect.g_x;
  g_cursor_box_rect.g_y = pt[1] + g_win1_clip_rect.g_y;
  g_cursor_box_rect.g_w = g_map_view_w;
  g_cursor_box_rect.g_h = g_map_view_h;
  BVar1 = clip_rect_to_bounds(&g_cursor_box_rect.g_x,&g_win1_clip_rect.g_x);
  if (BVar1 != NO) {
    g_map_cursor = g_cursor_box_rect.g_x - g_win1_clip_rect.g_x;
    g_map_view_y = g_cursor_box_rect.g_y - g_win1_clip_rect.g_y;
    draw_graph(g_window_table[1].handle,&g_cursor_box_rect.g_x,&g_win1_clip_rect);
  }
  g_cursor_box_drawn = (BOOL)(BVar1 != NO);
  return;
}

void erase_editor_cursor_box(void)

{
  if (g_cursor_box_drawn != NO) {
    draw_graph(g_window_table[1].handle,&g_cursor_box_rect.g_x,&g_win1_clip_rect);
    g_cursor_box_drawn = NO;
  }
  return;
}

BOOL clip_rect_to_bounds(short *rect,short *bounds)

{
  short sVar1;
  int iVar2;
  BOOL BVar3;
  GRECT *pGVar4;
  short *psVar5;
  GRECT GStack_c;
  
  iVar2 = 1;
  pGVar4 = &GStack_c;
  psVar5 = rect;
  do {
    sVar1 = psVar5[1];
    pGVar4->g_x = psVar5[0];
    pGVar4->g_y = sVar1;
    iVar2 = iVar2 + -1;
    pGVar4 = (GRECT *)&pGVar4->g_w;
    psVar5 = psVar5 + 2;
  } while (iVar2 != -1);
  BVar3 = rc_intersect((GRECT *)bounds,&GStack_c);
  if (BVar3 == NO) {
    BVar3 = NO;
  }
  else {
    BVar3 = rect_equal((GRECT *)rect,&GStack_c);
    if (BVar3 == NO) {
      *rect = *rect - (rect[2] - GStack_c.g_w);
      rect[1] = rect[1] - (rect[3] - GStack_c.g_h);
    }
    BVar3 = YES;
  }
  return BVar3;
}

void draw_graph(short graph_win,int *data,GRECT *clip_rect)

{
  BOOL BVar1;
  int local_34;
  int local_32;
  int local_30;
  int local_2e;
  int local_2c;
  int local_2a;
  int local_28;
  int local_26;
  int local_24;
  int local_22;
  int local_20;
  int local_1e;
  int local_1c;
  int local_1a;
  int local_18;
  int local_16;
  int local_14;
  int local_12;
  int local_10;
  int local_e;
  GRECT rect;
  
  hide_mouse();
  local_34 = *data;
  local_32 = data[1];
  local_18 = data[2] + *data;
  local_30 = local_18 + -1;
  local_2e = data[1];
  local_12 = data[3] + data[1];
  local_2a = local_12 + -1;
  local_28 = *data;
  local_24 = *data;
  local_22 = data[1] + 1;
  local_20 = local_34 + 1;
  local_1e = local_32 + 1;
  local_1c = local_18 + -2;
  local_1a = local_2e + 1;
  local_18 = local_18 + -2;
  local_16 = local_12 + -2;
  local_14 = local_28 + 1;
  local_12 = local_12 + -2;
  local_10 = local_24 + 1;
  local_e = data[1] + 2;
  local_2c = local_30;
  local_26 = local_2a;
  wind_get(graph_win,WF_FIRSTXYWH,&rect.g_x,&rect.g_y,&rect.g_w,&rect.g_h);
  while ((rect.g_w != 0 && (rect.g_h != 0))) {
    BVar1 = rc_intersect(&g_desk_area,&rect);
    if (BVar1 != NO) {
      BVar1 = rc_intersect(clip_rect,&rect);
      if (BVar1 != NO) {
        set_clip(1,&rect);
        v_pline(gl_vdi_handle,5,&local_34);
        v_pline(gl_vdi_handle,5,&local_20);
      }
    }
    wind_get(graph_win,WF_NEXTXYWH,&rect.g_x,&rect.g_y,&rect.g_w,&rect.g_h);
  }
  set_clip(0,&rect);
  show_mouse();
  return;
}

void show_notice(MSG msg_code)

{
  OBJECT *tree;
  MSG_TREE_ENTRY *rsc;
  short timeout_sec;
  GRECT *arg3;
  ushort phase;
  
  rsc = g_msg_tree_table;
  do {
    if (rsc->code == MSG_NONE) {
LAB_0003e972:
      if (msg_code == MSG_NOTICE_IMPEACHMENT) {
        g_return_to_title = YES;
      }
      return;
    }
    if (msg_code == rsc->code) {
      phase = 7;
      arg3 = &g_dialog_grow_rect;
      timeout_sec = 30;
      tree = get_tree(rsc->tree);
      run_window_dialog(tree,timeout_sec,arg3,phase);
      goto LAB_0003e972;
    }
    rsc = rsc + 1;
  } while( true );
}

void flush_pending_message(void)

{
  short sVar1;
  
  if (g_message != MSG_NONE) {
    sVar1 = task_current_task_index();
    if (sVar1 == g_main_task_id) {
      send_messages();
    }
    else {
      while ((g_message != MSG_NONE && (sim_reinit_request == SIM_NONE))) {
        task_yield(2);
      }
    }
  }
  return;
}

/* send_messages (Micropolis SendMessages): dispatch the pending message code in g_message@0x7506e
   each frame.
   NEGATIVE codes = modal notice/scenario dialogs -> show_notice() looks the code up in
   g_msg_tree_table@0x5d262
   ({RSC_TREE, code} pairs) and pops that tree. Map: -1..-8 scenarios (trees 5-12), -10
   pollution/-11 crime/
   -12 traffic/-21 monster/-43 meltdown (16,17,18,21,22), -35..-39 town..megalopolis (27..23), -100
   winner(19),
   -200 impeachment(20). POSITIVE codes = scrolling ticker advice appended to the notice window
   queue.
   Senders: send_message/set_message/send_message_once/send_message_at + send_disaster_message (with
   x/y). */

void send_messages(void)

{
  bool bVar1;
  MSG msg_code;
  WINDOW_ID WVar2;
  BOOL BVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  char *pcVar8;
  char *pcVar9;
  
  pcVar8 = g_message_ticker_text;
  iVar7 = 0;
  WVar2 = get_top_window();
  BVar3 = timer_expired(&g_ticker_timer,3);
  pcVar9 = g_ticker_text_ptr;
  if (((BVar3 != NO) && (g_window_table[0].is_open != NO)) &&
     (g_msg_table[0].priority <= g_ticker_len)) {
    iVar5 = g_window_table[0].work.g_w + -0x38 >> 3;
    if (g_msg_table[0].priority < -iVar5) {
      g_msg_table[0].priority = 1 - iVar5;
    }
    iVar4 = g_msg_table[0].priority;
    if (g_msg_table[0].priority < 0) {
      while (iVar4 = iVar4 + 1, iVar4 < 0) {
        *pcVar8 = ' ';
        iVar5 = iVar5 + -1;
        pcVar8 = pcVar8 + 1;
      }
      for (; iVar4 < iVar5; iVar4 = iVar4 + 1) {
        *pcVar8 = *pcVar9;
        pcVar8 = pcVar8 + 1;
        pcVar9 = pcVar9 + 1;
      }
      *pcVar8 = '\0';
    }
    else {
      strcpy(g_message_ticker_text,g_ticker_text_ptr + g_msg_table[0].priority);
    }
    g_msg_table[0].priority = g_msg_table[0].priority + 1;
    if (WVar2 == WIN_EDIT) {
      obj_draw1(main_window_tree,0x14);
    }
    else {
      BVar3 = timer_expired(&g_notice_redraw_timer,3);
      if (BVar3 != NO) {
        draw_window_object(0,0x14);
      }
    }
  }
  msg_code = g_message;
  if (g_message != MSG_NONE) {
    if (g_message < MSG_NONE) {
      if (g_window_table[3].is_open != NO) {
        return;
      }
      if ((g_message < MSG_NOTICE_TRAFFIC) || (MSG_NOTICE_POLLUTION < g_message)) {
        if (MSG_NOTICE_WINNER < g_message) {
          g_current_notice = -g_message;
          bring_win_to_top();
        }
        show_notice(msg_code);
      }
      else {
        BVar3 = timer_expired(&g_disaster_notice_timer,300);
        if (BVar3 != NO) {
          g_current_notice = -msg_code;
          bring_win_to_top();
          show_notice(msg_code);
        }
      }
      g_message = MSG_NONE;
      return;
    }
    g_message = MSG_NONE;
    iVar7 = *(int *)((long)&g_msg_table[1].priority +
                    (long)((msg_code + MSG_SCENARIO_DULLSVILLE) * 6));
    bVar1 = false;
    if ((iVar7 < 6) || (8 < iVar7)) {
      for (iVar5 = 0; iVar5 < g_notice_queue_len; iVar5 = iVar5 + 1) {
        if (*(MSG *)((long)g_notice_queue + (long)(iVar5 * 2)) == msg_code) {
          bVar1 = true;
        }
      }
    }
    if (!bVar1) {
      iVar5 = 0;
      while ((iVar5 < g_notice_queue_len &&
             (iVar7 <= *(int *)((long)&g_msg_table[1].priority +
                               (long)((*(int *)((long)g_notice_queue + (long)(iVar5 * 2)) + -1) * 6)
                               )))) {
        iVar5 = iVar5 + 1;
      }
      if (iVar5 != 0x14) {
        iVar4 = g_notice_queue_len;
        if (g_notice_queue_len != 0x14) {
          iVar4 = g_notice_queue_len + 1;
          g_notice_queue_len = iVar4;
        }
        while (iVar6 = iVar4 + -1, iVar5 < iVar6) {
          *(undefined2 *)((long)g_notice_queue + (long)(iVar6 * 2)) =
               *(undefined2 *)((long)g_notice_queue + (long)((iVar4 + -2) * 2));
          iVar4 = iVar6;
        }
        *(MSG *)((long)g_notice_queue + (long)(iVar6 * 2)) = msg_code;
      }
    }
  }
  if ((g_current_notice == MSG_NONE) || (5 < iVar7)) {
    if (g_notice_queue_len == 0) {
      g_current_notice = MSG_NONE;
    }
    else {
      g_notice_queue_len = g_notice_queue_len + -1;
      g_current_notice = g_notice_queue[0];
      for (iVar7 = 0; iVar7 < g_notice_queue_len; iVar7 = iVar7 + 1) {
        *(undefined2 *)((long)g_notice_queue + (long)(iVar7 * 2)) =
             *(undefined2 *)((long)g_notice_queue + (long)((iVar7 + 1) * 2));
      }
      if (5 < *(int *)((long)&g_msg_table[1].priority + (long)(g_current_notice * 6))) {
        bring_win_to_top();
        return;
      }
    }
  }
  refresh_notice_window();
  return;
}

void clear_messages(void)

{
  g_message = MSG_NONE;
  g_prev_notice_code = MSG_NONE;
  g_notice_time = g_vbl_ticks;
  g_ticker_len = 0;
  g_notice_queue_len = 0;
  g_msg_table[0].priority = 1;
  g_ticker_text_ptr = s_empty_string;
  g_current_notice = MSG_NONE;
  g_cur_notice_code = MSG_NONE;
  strcpy(g_message_ticker_text,s_empty_string);
  obj_set_state(main_window_tree,0x15,8);
  return;
}

void restore_message(void)

{
  if (g_prev_notice_code != MSG_NONE) {
    g_current_notice = g_prev_notice_code;
    bring_win_to_top();
  }
  return;
}

void refresh_notice_window(void)

{
  BOOL BVar1;
  
  BVar1 = timer_expired(&g_notice_time,300);
  if ((BVar1 != NO) || (g_cur_notice_code == MSG_NONE)) {
    bring_win_to_top();
  }
  return;
}

void bring_win_to_top(void)

{
  int iVar1;
  WINDOW_ID WVar2;
  
  WVar2 = get_top_window();
  if ((g_current_notice != MSG_NONE) && (g_window_table[0].is_open != NO)) {
    if (g_cur_notice_code != g_current_notice) {
      g_prev_notice_code = g_cur_notice_code;
    }
    g_cur_notice_code = g_current_notice;
    g_notice_time = g_vbl_ticks;
    iVar1 = *(int *)((long)&g_msg_table[1].priority +
                    (long)((g_current_notice + MSG_SCENARIO_DULLSVILLE) * 6));
    if ((iVar1 == 6) || (iVar1 == 8)) {
      g_notice_x = g_message_x;
      g_notice_y = g_message_y;
      if (g_opt_auto_goto == NO) {
        obj_clr_state(main_window_tree,0x15,9);
        if (WVar2 == WIN_EDIT) {
          obj_draw1(main_window_tree,0x15);
        }
        else {
          draw_window_object(0,0x15);
        }
      }
      else if (WVar2 == WIN_EDIT) {
        recenter_map_view();
      }
      else if ((WVar2 == WIN_MAPS) || (WVar2 == WIN_GRAPHS)) {
        wind_set(g_window_table[0].handle,WF_TOP,0,0,0,0);
        recenter_map_view();
      }
      else if (WVar2 == WIN_BUDGET) {
        obj_clr_state(main_window_tree,0x15,9);
        draw_window_object(0,0x15);
      }
    }
    else {
      obj_set_state(main_window_tree,0x15,8);
      if (WVar2 == WIN_EDIT) {
        obj_draw1(main_window_tree,0x15);
      }
      else {
        draw_window_object(0,0x15);
      }
    }
    if (g_current_notice < (MSG_CANT_BULLDOZE|MSG_MORE_RESIDENTIAL)) {
      g_ticker_text_ptr =
           *(char **)((long)&g_msg_table[0].text +
                     (long)((g_current_notice + MSG_SCENARIO_DULLSVILLE) * 6));
      g_ticker_len = strlen(g_ticker_text_ptr);
      iVar1 = g_window_table[0].work.g_w + -0x38 >> 3;
      if (g_ticker_len < iVar1) {
        strcpy(g_message_ticker_text,g_ticker_text_ptr);
        if (WVar2 == WIN_EDIT) {
          obj_draw1(main_window_tree,0x14);
        }
        else {
          draw_window_object(0,0x14);
        }
        g_ticker_len = 0;
        g_msg_table[0].priority = 1;
      }
      else {
        g_msg_table[0].priority = 1 - iVar1;
      }
    }
    g_current_notice = MSG_NONE;
  }
  return;
}

void recenter_map_view(void)

{
  short x;
  short y;
  
  y = g_notice_y;
  x = g_notice_x;
  g_notice_x = g_map_cursor + (g_map_view_w >> 1);
  g_notice_y = g_map_view_y + (g_map_view_h >> 1);
  set_map_view_pos(x,y);
  return;
}

void set_map_view_pos(int x,int y)

{
  g_map_cursor = x - (g_map_view_w >> 1);
  g_map_view_y = y - (g_map_view_h >> 1);
  update_map_sliders(NO);
  draw_window_object(0,0x13);
  return;
}

/* timer_expired(last_tick, interval): periodic-interval rate limiter on the VBL frame counter
   g_vbl_ticks@0x73106
   (incremented each VBL by task_vbl_tick). Returns 1 and resets *last_tick = g_vbl_ticks when more
   than 'interval'
   ticks have elapsed since *last_tick (unsigned compare); else returns 0. Used to throttle window
   refresh
   (refresh_window2_task) and the notice-ticker scroll (send_messages/refresh_notice_window).
   Sozobon int=16-bit:
   interval is a 16-bit word arg, return is a 16-bit bool. */

BOOL timer_expired(long *last_tick,ushort interval)

{
  bool bVar1;
  
  bVar1 = (ulong)interval < (ulong)(g_vbl_ticks - *last_tick);
  if (bVar1) {
    *last_tick = g_vbl_ticks;
  }
  return (uint)bVar1;
}

void run_zone_query_dialog(uint x,uint y)

{
  undefined4 uVar1;
  uint uVar2;
  char *pcVar3;
  QUERY_LEVEL QVar4;
  short *unaff_D3;
  int iVar5;
  OVERLAY_TYPE overlay;
  undefined2 uVar6;
  undefined2 uVar7;
  uint local_26;
  uint local_24;
  undefined2 local_22;
  undefined2 local_20;
  OBJECT *local_1e;
  short asStack_1a [8];
  EVNT_MASK msgType;
  int local_8;
  int local_6;
  
  local_1e = get_tree(TREE_ZONE_QUERY);
  local_26 = x & 0xfff8;
  local_24 = y & 0xfff8;
  local_22 = 8;
  local_20 = 8;
  local_6 = g_map_cursor + ((int)(local_26 - g_win0_clip_rect.g_x) >> 3);
  local_8 = g_map_view_y + ((int)(local_24 - g_win0_clip_rect.g_y) >> 3);
  uVar2 = *(uint *)(*(long *)((long)map_col_ptrs + (long)(local_6 * 4)) + (long)(local_8 * 2));
  iVar5 = 1;
  while (*(int *)((long)tile_query_bounds + (long)(iVar5 * 2)) <= (int)(uVar2 & 0x3ff)) {
    iVar5 = iVar5 + 1;
  }
  if ((iVar5 == 9) && ((uVar2 & 0xf) == 0xf)) {
    iVar5 = 2;
  }
  uVar1 = *(undefined4 *)((long)tile_query_names + (long)(iVar5 << 2));
  uVar6 = (undefined2)((ulong)uVar1 >> 0x10);
  uVar7 = (undefined2)uVar1;
  pcVar3 = obj_get_spec(local_1e,1);
  strcpy(pcVar3,(char *)CONCAT22(uVar6,uVar7));
  for (overlay = OVERLAY_POP_DENSITY; (int)overlay < 5; overlay = overlay + OVERLAY_LAND_VALUE) {
    QVar4 = map_overlay_level(overlay,local_6,local_8);
    if ((int)QVar4 < 0) {
      QVar4 = QUERY_DENSITY_SPARSE;
    }
    if (0x13 < (int)QVar4) {
      QVar4 = QUERY_GROWTH_RAPID;
    }
    uVar1 = *(undefined4 *)((long)query_value_strings + (long)(int)(QVar4 << 2));
    uVar6 = (undefined2)((ulong)uVar1 >> 0x10);
    uVar7 = (undefined2)uVar1;
    pcVar3 = obj_get_spec(local_1e,*(short *)(&DAT_0005d8ee + (int)(overlay * 2)));
    strcpy(pcVar3,(char *)CONCAT22(uVar6,uVar7));
  }
  run_window_dialog(local_1e,0,&local_26,1);
  while( true ) {
    msgType = evnt_multi(MU_TIMER|MU_BUTTON|MU_KEYBD,1,1,1,0,0,0,0,0,0,0,0,0,0,asStack_1a,0,0,
                         &g_ev_mouse_x,&g_ev_mouse_y,&g_ev_mbutton,&g_ev_kstate,&g_ev_key,
                         &g_ev_clicks,unaff_D3);
    if ((msgType & (MU_BUTTON|MU_KEYBD)) != 0) break;
    task_yield(0);
  }
  run_window_dialog(local_1e,0,&local_26,4);
  return;
}

QUERY_LEVEL map_overlay_level(OVERLAY_TYPE overlay,short x,short y)

{
  int iVar1;
  byte bVar2;
  int iVar3;
  uint uVar4;
  
  iVar1 = x >> 1;
  iVar3 = y >> 1;
  if (overlay == OVERLAY_POP_DENSITY) {
    overlay = (int)(uint)*(byte *)(*(long *)((long)pop_density_ptrs + (long)(iVar1 << 2)) +
                                  (long)iVar3) >> 6;
  }
  else if (overlay == OVERLAY_LAND_VALUE) {
    bVar2 = *(byte *)(*(long *)((long)land_value_ptrs + (long)(iVar1 << 2)) + (long)iVar3);
    if (bVar2 < 50) {
      overlay = OVERLAY_GROWTH;
    }
    else if (bVar2 < 150) {
      overlay = OVERLAY_GROWTH|OVERLAY_LAND_VALUE;
    }
    else if (bVar2 < 250) {
      overlay = OVERLAY_GROWTH|OVERLAY_CRIME;
    }
    else {
      overlay = OVERLAY_GROWTH|OVERLAY_POLLUTION;
    }
  }
  else if (overlay == OVERLAY_CRIME) {
    overlay = ((int)(uint)*(byte *)(*(long *)((long)crime_ptrs + (long)(iVar1 << 2)) + (long)iVar3)
              >> 6) + 8;
  }
  else if (overlay == OVERLAY_POLLUTION) {
    uVar4 = (uint)*(byte *)(*(long *)((long)pollution_ptrs + (long)(iVar1 << 2)) + (long)iVar3);
    if ((uVar4 < 0x40) && (uVar4 != 0)) {
      overlay = 0xd;
    }
    else {
      overlay = ((int)uVar4 >> 6) + 0xc;
    }
  }
  else if (overlay == OVERLAY_GROWTH) {
    iVar1 = *(int *)((long)g_rate_of_growth + (long)((y >> 3) * 2) + (long)((x >> 3) * 0x1a));
    if (iVar1 < 0) {
      overlay = 0x10;
    }
    else if (iVar1 == 0) {
      overlay = 0x11;
    }
    else if (iVar1 < 0x65) {
      overlay = 0x12;
    }
    else {
      overlay = 0x13;
    }
  }
  return overlay;
}

void refresh_map_window(void)

{
  update_win_name();
  *(undefined2 *)((long)g_new_map_flags + (long)(g_map_view_index * 2)) = 1;
  setup_map_legends(WIN_EDIT);
  return;
}

void update_win_name(void)

{
  int iVar1;
  
  if (g_last_map_view_mode != g_map_view_mode) {
    g_last_map_view_mode = g_map_view_mode;
    for (iVar1 = 0; iVar1 < 0xb; iVar1 = iVar1 + 1) {
      if (g_map_view_mode ==
          *(MAP_VIEW_MODE *)((long)&g_map_legends[0].view_mode + (long)(iVar1 * 6))) {
        g_map_view_index = iVar1;
        strcpy(g_map_win_title,*(char **)((long)&g_map_legends[0].title + (long)(iVar1 * 6)));
        wind_set(g_window_table[1].handle,WF_NAME,7,0x355c,0,0);
        return;
      }
    }
  }
  return;
}

short setup_map_legends(WINDOW_ID win)

{
  OBJECT *pOVar1;
  short sVar2;
  GRECT *pGVar3;
  ushort uVar4;
  GRECT GStack_c;
  
  if (win != WIN_EDIT) {
    if (g_map_view_mode == MAP_VIEW_POP_DENSITY) {
      obj_calc_offset(map_overview_tree,5,&GStack_c);
      uVar4 = 7;
      pGVar3 = &GStack_c;
      sVar2 = 0xf;
      pOVar1 = get_tree(TREE_LEGEND_DENSITY);
      sVar2 = run_window_dialog(pOVar1,sVar2,pGVar3,uVar4);
      if (sVar2 == 2) {
        g_map_view_mode = MAP_VIEW_POP_GROWTH;
      }
    }
    else if (g_map_view_mode == MAP_VIEW_POLICE) {
      obj_calc_offset(map_overview_tree,10,&GStack_c);
      uVar4 = 7;
      pGVar3 = &GStack_c;
      sVar2 = 0xf;
      pOVar1 = get_tree(TREE_LEGEND_SERVICES);
      sVar2 = run_window_dialog(pOVar1,sVar2,pGVar3,uVar4);
      if (sVar2 == 2) {
        g_map_view_mode = MAP_VIEW_FIRE;
      }
    }
    update_win_name();
    *(undefined2 *)((long)g_new_map_flags + (long)(g_map_view_index * 2)) = 1;
  }
  if (*(int *)((long)g_new_map_flags + (long)(g_map_view_index * 2)) == 0) {
    sVar2 = 0;
  }
  else {
    maplegend_scalebar_param.mfdb.fd_addr = maplegend_scalebar_mfdbs[0].fd_addr;
    map_overview_tree[0xd].ob_flags = OF_NONE;
    switch(g_map_view_mode) {
    default:
      draw_minimap_base();
      map_overview_tree[0xd].ob_flags = OF_HIDETREE;
      break;
    case MAP_VIEW_POWER:
      draw_minimap_power();
      map_overview_tree[0xd].ob_flags = OF_HIDETREE;
      break;
    case MAP_VIEW_TRANSPORT:
      draw_minimap_transport();
      map_overview_tree[0xd].ob_flags = OF_HIDETREE;
      break;
    case MAP_VIEW_POP_DENSITY:
      draw_minimap_base();
      draw_minimap_overlay(pop_density_ptrs[0]);
      break;
    case MAP_VIEW_TRAFFIC:
      draw_minimap_base();
      draw_minimap_overlay(traffic_density_ptrs[0]);
      break;
    case MAP_VIEW_POLLUTION:
      draw_minimap_base();
      draw_minimap_overlay(pollution_ptrs[0]);
      break;
    case MAP_VIEW_CRIME:
      draw_minimap_base();
      draw_minimap_overlay(crime_ptrs[0]);
      break;
    case MAP_VIEW_LAND_VALUE:
      draw_minimap_base();
      draw_minimap_overlay(land_value_ptrs[0]);
      break;
    case MAP_VIEW_POLICE:
      draw_minimap_base();
      draw_minimap_coverage(g_police_map_view,0);
      break;
    case MAP_VIEW_POP_GROWTH:
      draw_minimap_base();
      draw_minimap_coverage(g_rate_of_growth,1);
      maplegend_scalebar_param.mfdb.fd_addr = maplegend_scalebar_mfdbs[1].fd_addr;
      break;
    case MAP_VIEW_FIRE:
      draw_minimap_base();
      draw_minimap_coverage(g_fire_map_view,0);
    }
    draw_sprite_map_markers();
    *(undefined2 *)((long)g_new_map_flags + (long)(g_map_view_index * 2)) = 0;
    g_cursor_box_drawn = NO;
    if (win != WIN_EDIT) {
      obj_draw1(map_overview_tree,0xb);
      obj_draw1(map_overview_tree,0xc);
    }
    sVar2 = 1;
  }
  return sVar2;
}

void handle_map_overview_click(void)

{
  int local_8;
  int local_6;
  
  local_8 = (g_ev_mouse_x - g_win1_clip_rect.g_x) - (g_map_view_w >> 1);
  if (local_8 < 0) {
    local_8 = 0;
  }
  local_6 = (g_ev_mouse_y - g_win1_clip_rect.g_y) - (g_map_view_h >> 1);
  if (local_6 < 0) {
    local_6 = 0;
  }
  obj_draw1(map_overview_tree,0xb);
  g_cursor_box_drawn = NO;
  draw_editor_cursor_box(&local_8);
  update_map_sliders(NO);
  draw_window_object(0,0x13);
  return;
}

void maps_window_loop(void)

{
  WINDOW_ID WVar1;
  EVNT_MASK msgType;
  BOOL BVar2;
  short *unaff_D3;
  MAP_VIEW_MODE local_16;
  AES_MSG local_14;
  
  obj_calc_offset(map_overview_tree,0xb,&g_win1_clip_rect);
  draw_editor_cursor_box(&g_map_cursor);
  while( true ) {
    WVar1 = get_top_window();
    if ((WVar1 != WIN_MAPS) || (g_return_to_title != NO)) break;
    msgType = evnt_multi(MU_TIMER|MU_MESAG|MU_BUTTON|MU_KEYBD,1,1,1,0,0,0,0,0,0,0,0,0,0,
                         (short *)&local_14,0,0,&g_ev_mouse_x,&g_ev_mouse_y,&g_ev_mbutton,
                         &g_ev_kstate,&g_ev_key,&g_ev_clicks,unaff_D3);
    wind_update(BEG_UPDATE);
    if ((msgType & MU_MESAG) != 0) {
      if (local_14.msg_type == WM_MOVED) {
        erase_editor_cursor_box();
        handle_win_message(&local_14);
        obj_calc_offset(map_overview_tree,0xb,&g_win1_clip_rect);
        draw_editor_cursor_box(&g_map_cursor);
      }
      else {
        handle_win_message(&local_14);
      }
    }
    if ((msgType & MU_KEYBD) != 0) {
      menu_title_normal(g_ev_key);
    }
    if ((msgType & MU_BUTTON) != 0) {
      local_16 = objc_find(map_overview_tree,0,8,g_ev_mouse_x,g_ev_mouse_y);
      if (local_16 != 0xffff) {
        if (local_16 == 0xb) {
          handle_map_overview_click();
        }
        else {
          BVar2 = handle_form_object(map_overview_tree,(int *)&local_16);
          if (BVar2 != NO) {
            g_map_view_mode = local_16;
            setup_map_legends(WIN_MAPS);
          }
        }
      }
    }
    wind_update(END_UPDATE);
    if (msgType == MU_TIMER) {
      task_yield(0);
    }
  }
  erase_editor_cursor_box();
  return;
}

/* draw_minimap_base: renders the whole 120x100 map into the minimap offscreen g_minimap_bitmap, one
   4-plane packed pixel per tile. Samples tile & TILE_TYPEMASK -> minimap color, packed via the
   0x80808080/0x7f7f7f7f plane split + 0x70001 shift rotation (2 rows at a time). Base view =
   terrain + zone colors. (Siblings: draw_minimap_power / _transport / _overlay share this sweep.)
    */

void draw_minimap_base(void)

{
  uint uVar1;
  MINIMAP_ROW *pMVar2;
  int iVar3;
  int iVar4;
  ulong uVar5;
  ulong uVar6;
  ulong uVar7;
  ulong uVar8;
  ulong uVar9;
  uint *puVar10;
  uint *puVar11;
  MINIMAP_ROW *pMVar12;
  
  iVar3 = 99;
  puVar10 = (uint *)map_col_ptrs[0];
  pMVar12 = g_minimap_bitmap;
  do {
    puVar11 = puVar10 + 1;
    pMVar2 = pMVar12 + 1;
    uVar7 = 0x7f7f7f7f;
    uVar8 = 0x80808080;
    uVar9 = 0x70001;
    uVar6 = (ulong)*(byte *)pMVar12->words << 0x18 | (ulong)*(byte *)(pMVar12->words + 1) << 0x10 |
            (ulong)*(byte *)(pMVar12->words + 2) << 8 | (ulong)*(byte *)(pMVar12->words + 3);
    iVar4 = 0x77;
    do {
      uVar1 = *puVar10;
      puVar10 = puVar10 + 100;
      uVar1 = uVar1 & 0x3ff;
      if (uVar1 == 0) {
        uVar5 = 0xffff00;
      }
      else if (uVar1 == 4) {
        uVar5 = 0xff0000ff;
      }
      else if (uVar1 < 0x15) {
        uVar5 = 0xff000000;
      }
      else if (uVar1 < 0x28) {
        uVar5 = 0xff0000;
      }
      else if (uVar1 < 0x2c) {
        uVar5 = 0xff00ff;
      }
      else if (uVar1 < 0x40) {
        uVar5 = 0xff;
      }
      else {
        uVar5 = 0xffffff00;
      }
      uVar6 = uVar8 & uVar5 | uVar7 & uVar6;
      uVar7 = uVar7 << 0x1f | uVar7 >> 1;
      uVar5 = uVar8 << 0x1f;
      uVar8 = uVar5 | uVar8 >> 1;
      if (uVar5 != 0) {
        *(char *)pMVar12->words = (char)(uVar6 >> 0x18);
        *(char *)(pMVar12->words + 1) = (char)(uVar6 >> 0x10);
        *(char *)(pMVar12->words + 2) = (char)(uVar6 >> 8);
        *(char *)(pMVar12->words + 3) = (char)uVar6;
        pMVar12 = (MINIMAP_ROW *)((long)pMVar12->words + (long)(int)uVar9);
        uVar9 = uVar9 << 0x10 | uVar9 >> 0x10;
        uVar6 = (ulong)*(byte *)pMVar12->words << 0x18 |
                (ulong)*(byte *)(pMVar12->words + 1) << 0x10 |
                (ulong)*(byte *)(pMVar12->words + 2) << 8 | (ulong)*(byte *)(pMVar12->words + 3);
      }
      iVar4 = iVar4 + -1;
    } while (iVar4 != -1);
    iVar3 = iVar3 + -1;
    puVar10 = puVar11;
    pMVar12 = pMVar2;
  } while (iVar3 != -1);
  return;
}

/* draw_minimap_transport: minimap Transportation overlay. Same sweep/packing as draw_minimap_base;
   highlights road / rail / transit tiles, all other tiles drawn as background. */

void draw_minimap_transport(void)

{
  uint uVar1;
  MINIMAP_ROW *pMVar2;
  int iVar3;
  int iVar4;
  ulong uVar5;
  ulong uVar6;
  ulong uVar7;
  ulong uVar8;
  ulong uVar9;
  uint *puVar10;
  uint *puVar11;
  MINIMAP_ROW *pMVar12;
  
  iVar3 = 99;
  puVar10 = (uint *)map_col_ptrs[0];
  pMVar12 = g_minimap_bitmap;
  do {
    puVar11 = puVar10 + 1;
    pMVar2 = pMVar12 + 1;
    uVar7 = 0x7f7f7f7f;
    uVar8 = 0x80808080;
    uVar9 = 0x70001;
    uVar6 = (ulong)*(byte *)pMVar12->words << 0x18 | (ulong)*(byte *)(pMVar12->words + 1) << 0x10 |
            (ulong)*(byte *)(pMVar12->words + 2) << 8 | (ulong)*(byte *)(pMVar12->words + 3);
    iVar4 = 0x77;
    do {
      uVar1 = *puVar10;
      puVar10 = puVar10 + 100;
      uVar1 = uVar1 & 0x3ff;
      if (uVar1 == 0) {
        uVar5 = 0xffff00;
      }
      else if (uVar1 == 4) {
        uVar5 = 0xff0000ff;
      }
      else if (uVar1 < 0x15) {
        uVar5 = 0xff000000;
      }
      else if (uVar1 < 0x28) {
        uVar5 = 0xff0000;
      }
      else if (uVar1 < 0x2c) {
        uVar5 = 0xff00ff;
      }
      else if (uVar1 < 0x40) {
        uVar5 = 0xff;
      }
      else if (uVar1 < 0xcf) {
        uVar5 = 0xff000000;
      }
      else if (uVar1 < 0xdd) {
        uVar5 = 0xffffff;
      }
      else if (uVar1 < 0xed) {
        uVar5 = 0xff00ff00;
      }
      else if (uVar1 < 0xef) {
        uVar5 = 0xff00ffff;
      }
      else {
        uVar5 = 0xffffff00;
      }
      uVar6 = uVar8 & uVar5 | uVar7 & uVar6;
      uVar7 = uVar7 << 0x1f | uVar7 >> 1;
      uVar5 = uVar8 << 0x1f;
      uVar8 = uVar5 | uVar8 >> 1;
      if (uVar5 != 0) {
        *(char *)pMVar12->words = (char)(uVar6 >> 0x18);
        *(char *)(pMVar12->words + 1) = (char)(uVar6 >> 0x10);
        *(char *)(pMVar12->words + 2) = (char)(uVar6 >> 8);
        *(char *)(pMVar12->words + 3) = (char)uVar6;
        pMVar12 = (MINIMAP_ROW *)((long)pMVar12->words + (long)(int)uVar9);
        uVar9 = uVar9 << 0x10 | uVar9 >> 0x10;
        uVar6 = (ulong)*(byte *)pMVar12->words << 0x18 |
                (ulong)*(byte *)(pMVar12->words + 1) << 0x10 |
                (ulong)*(byte *)(pMVar12->words + 2) << 8 | (ulong)*(byte *)(pMVar12->words + 3);
      }
      iVar4 = iVar4 + -1;
    } while (iVar4 != -1);
    iVar3 = iVar3 + -1;
    puVar10 = puVar11;
    pMVar12 = pMVar2;
  } while (iVar3 != -1);
  return;
}

/* draw_minimap_power: minimap Power overlay. Same column sweep + 4-plane packing as
   draw_minimap_base, but colors each conductive tile (TILE_CONDUCT 0x400) by its power state
   (TILE_POWERED 0x8000) - powered vs unpowered; non-conductive tiles drawn dim. */

void draw_minimap_power(void)

{
  uint uVar1;
  MINIMAP_ROW *pMVar2;
  int iVar3;
  int iVar4;
  ulong uVar5;
  ulong uVar6;
  ulong uVar7;
  ulong uVar8;
  ulong uVar9;
  uint *puVar10;
  uint *puVar11;
  MINIMAP_ROW *pMVar12;
  
  iVar3 = 99;
  puVar10 = (uint *)map_col_ptrs[0];
  pMVar12 = g_minimap_bitmap;
  do {
    puVar11 = puVar10 + 1;
    pMVar2 = pMVar12 + 1;
    uVar7 = 0x7f7f7f7f;
    uVar8 = 0x80808080;
    uVar9 = 0x70001;
    uVar6 = (ulong)*(byte *)pMVar12->words << 0x18 | (ulong)*(byte *)(pMVar12->words + 1) << 0x10 |
            (ulong)*(byte *)(pMVar12->words + 2) << 8 | (ulong)*(byte *)(pMVar12->words + 3);
    iVar4 = 0x77;
    do {
      uVar1 = *puVar10;
      puVar10 = puVar10 + 100;
      if ((uVar1 & 0x400) == 0) {
        if ((uVar1 & 0x4000) == 0) {
          uVar1 = uVar1 & 0x3ff;
          if (uVar1 == 0) {
            uVar5 = 0xffff00;
          }
          else if (uVar1 == 4) {
            uVar5 = 0xff0000ff;
          }
          else if (uVar1 < 0x15) {
            uVar5 = 0xff000000;
          }
          else if (uVar1 < 0x28) {
            uVar5 = 0xff0000;
          }
          else if (uVar1 < 0x2c) {
            uVar5 = 0xff00ff;
          }
          else if (uVar1 < 0x40) {
            uVar5 = 0xff;
          }
          else {
            uVar5 = 0xffffff00;
          }
        }
        else {
          uVar5 = 0xff00ffff;
        }
      }
      else if ((uVar1 & 0x8000) == 0) {
        uVar5 = 0xff000000;
      }
      else if (((uVar1 & 0x3ff) == 0x330) || ((uVar1 & 0x3ff) == 0x2ee)) {
        uVar5 = 0xffff00ff;
      }
      else {
        uVar5 = 0xffffffff;
      }
      uVar6 = uVar8 & uVar5 | uVar7 & uVar6;
      uVar7 = uVar7 << 0x1f | uVar7 >> 1;
      uVar5 = uVar8 << 0x1f;
      uVar8 = uVar5 | uVar8 >> 1;
      if (uVar5 != 0) {
        *(char *)pMVar12->words = (char)(uVar6 >> 0x18);
        *(char *)(pMVar12->words + 1) = (char)(uVar6 >> 0x10);
        *(char *)(pMVar12->words + 2) = (char)(uVar6 >> 8);
        *(char *)(pMVar12->words + 3) = (char)uVar6;
        pMVar12 = (MINIMAP_ROW *)((long)pMVar12->words + (long)(int)uVar9);
        uVar9 = uVar9 << 0x10 | uVar9 >> 0x10;
        uVar6 = (ulong)*(byte *)pMVar12->words << 0x18 |
                (ulong)*(byte *)(pMVar12->words + 1) << 0x10 |
                (ulong)*(byte *)(pMVar12->words + 2) << 8 | (ulong)*(byte *)(pMVar12->words + 3);
      }
      iVar4 = iVar4 + -1;
    } while (iVar4 != -1);
    iVar3 = iVar3 + -1;
    puVar10 = puVar11;
    pMVar12 = pMVar2;
  } while (iVar3 != -1);
  return;
}

void draw_minimap_overlay(byte *src)

{
  MINIMAP_ROW *pMVar1;
  ulong uVar2;
  int iVar3;
  uint uVar4;
  int iVar5;
  ulong uVar6;
  ulong uVar7;
  ulong uVar8;
  ulong uVar9;
  byte *pbVar10;
  MINIMAP_ROW *pMVar11;
  
  iVar5 = 0x31;
  pMVar11 = g_minimap_bitmap;
  do {
    pbVar10 = src + 1;
    pMVar1 = pMVar11 + 2;
    uVar8 = 0x3f3f3f3f;
    uVar9 = 0xc0c0c0c0;
    uVar2 = 0x70001;
    uVar6 = (ulong)*(byte *)pMVar11->words << 0x18 | (ulong)*(byte *)(pMVar11->words + 1) << 0x10 |
            (ulong)*(byte *)(pMVar11->words + 2) << 8 | (ulong)*(byte *)(pMVar11->words + 3);
    uVar7 = (ulong)*(byte *)pMVar11[1].words << 0x18 |
            (ulong)*(byte *)(pMVar11[1].words + 1) << 0x10 |
            (ulong)*(byte *)(pMVar11[1].words + 2) << 8 | (ulong)*(byte *)(pMVar11[1].words + 3);
    iVar3 = 0x3b;
    do {
      if (*src != 0) {
        uVar4 = *src >> 2 & 0xff3c;
        uVar6 = uVar9 & *(ulong *)((long)minimap_overlay_mask_top + (long)(int)uVar4) |
                uVar8 & uVar6;
        uVar7 = uVar9 & *(ulong *)((long)minimap_overlay_mask_bot + (long)(int)uVar4) |
                uVar8 & uVar7;
      }
      uVar8 = uVar8 << 0x1e | uVar8 >> 2;
      uVar9 = uVar9 << 0x1e | uVar9 >> 2;
      if ((long)uVar9 < 0) {
        *(char *)pMVar11->words = (char)(uVar6 >> 0x18);
        *(char *)(pMVar11->words + 1) = (char)(uVar6 >> 0x10);
        *(char *)(pMVar11->words + 2) = (char)(uVar6 >> 8);
        *(char *)(pMVar11->words + 3) = (char)uVar6;
        *(char *)pMVar11[1].words = (char)(uVar7 >> 0x18);
        *(char *)(pMVar11[1].words + 1) = (char)(uVar7 >> 0x10);
        *(char *)(pMVar11[1].words + 2) = (char)(uVar7 >> 8);
        *(char *)(pMVar11[1].words + 3) = (char)uVar7;
        pMVar11 = (MINIMAP_ROW *)((long)pMVar11->words + (long)(int)uVar2);
        uVar2 = uVar2 << 0x10 | uVar2 >> 0x10;
        uVar6 = (ulong)*(byte *)pMVar11->words << 0x18 |
                (ulong)*(byte *)(pMVar11->words + 1) << 0x10 |
                (ulong)*(byte *)(pMVar11->words + 2) << 8 | (ulong)*(byte *)(pMVar11->words + 3);
        uVar7 = (ulong)*(byte *)pMVar11[1].words << 0x18 |
                (ulong)*(byte *)(pMVar11[1].words + 1) << 0x10 |
                (ulong)*(byte *)(pMVar11[1].words + 2) << 8 | (ulong)*(byte *)(pMVar11[1].words + 3)
        ;
      }
      src = src + 0x32;
      iVar3 = iVar3 + -1;
    } while (iVar3 != -1);
    iVar5 = iVar5 + -1;
    src = pbVar10;
    pMVar11 = pMVar1;
  } while (iVar5 != -1);
  return;
}

void draw_minimap_coverage(int *src,int color)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int *piVar4;
  
  iVar2 = 0xe;
  do {
    iVar3 = 0xc;
    piVar4 = src;
    do {
      src = piVar4 + 1;
      iVar1 = *piVar4;
      if (iVar1 != 0) {
        if (color != 0) {
          if (0x7f < iVar1) {
            iVar1 = 0x7f;
          }
          color = 0x10;
          if (iVar1 < -0x7f) {
            color = 0x10;
          }
        }
        func_0x0003fd22();
      }
      iVar3 = iVar3 + -1;
      piVar4 = src;
    } while (iVar3 != -1);
    iVar2 = iVar2 + -1;
  } while (iVar2 != -1);
  return;
}

void draw_map_icon8(void *dst,MAP_ICON icon,short x,short y)

{
  long lVar1;
  undefined1 *puVar2;
  undefined4 uVar3;
  
  lVar1 = (long)(int)(icon << 5);
  puVar2 = (undefined1 *)((long)dst + (long)(int)(y * 0x40 + (x & 0xfffeU) * 4 + (x & 1U)));
  uVar3 = *(undefined4 *)(map_icon8_bitmaps + lVar1);
  *puVar2 = (char)((ulong)uVar3 >> 0x18);
  puVar2[2] = (char)((ulong)uVar3 >> 0x10);
  puVar2[4] = (char)((ulong)uVar3 >> 8);
  puVar2[6] = (char)uVar3;
  uVar3 = *(undefined4 *)(map_icon8_bitmaps + lVar1 + 4);
  puVar2[0x40] = (char)((ulong)uVar3 >> 0x18);
  puVar2[0x42] = (char)((ulong)uVar3 >> 0x10);
  puVar2[0x44] = (char)((ulong)uVar3 >> 8);
  puVar2[0x46] = (char)uVar3;
  uVar3 = *(undefined4 *)(map_icon8_bitmaps + lVar1 + 8);
  puVar2[0x80] = (char)((ulong)uVar3 >> 0x18);
  puVar2[0x82] = (char)((ulong)uVar3 >> 0x10);
  puVar2[0x84] = (char)((ulong)uVar3 >> 8);
  puVar2[0x86] = (char)uVar3;
  uVar3 = *(undefined4 *)(map_icon8_bitmaps + lVar1 + 0xc);
  puVar2[0xc0] = (char)((ulong)uVar3 >> 0x18);
  puVar2[0xc2] = (char)((ulong)uVar3 >> 0x10);
  puVar2[0xc4] = (char)((ulong)uVar3 >> 8);
  puVar2[0xc6] = (char)uVar3;
  uVar3 = *(undefined4 *)(map_icon8_bitmaps + lVar1 + 0x10);
  puVar2[0x100] = (char)((ulong)uVar3 >> 0x18);
  puVar2[0x102] = (char)((ulong)uVar3 >> 0x10);
  puVar2[0x104] = (char)((ulong)uVar3 >> 8);
  puVar2[0x106] = (char)uVar3;
  uVar3 = *(undefined4 *)(map_icon8_bitmaps + lVar1 + 0x14);
  puVar2[0x140] = (char)((ulong)uVar3 >> 0x18);
  puVar2[0x142] = (char)((ulong)uVar3 >> 0x10);
  puVar2[0x144] = (char)((ulong)uVar3 >> 8);
  puVar2[0x146] = (char)uVar3;
  uVar3 = *(undefined4 *)(map_icon8_bitmaps + lVar1 + 0x18);
  puVar2[0x180] = (char)((ulong)uVar3 >> 0x18);
  puVar2[0x182] = (char)((ulong)uVar3 >> 0x10);
  puVar2[0x184] = (char)((ulong)uVar3 >> 8);
  puVar2[0x186] = (char)uVar3;
  uVar3 = *(undefined4 *)(map_icon8_bitmaps + lVar1 + 0x1c);
  puVar2[0x1c0] = (char)((ulong)uVar3 >> 0x18);
  puVar2[0x1c2] = (char)((ulong)uVar3 >> 0x10);
  puVar2[0x1c4] = (char)((ulong)uVar3 >> 8);
  puVar2[0x1c6] = (char)uVar3;
  return;
}

void refresh_graph_window(void)

{
  update_win_name2();
  draw_history_graph(0);
  return;
}

/* update_win_name2: set the Graphs window title to the active graph's label. Scans g_graph_labels[]
   for the entry whose .obj == g_graph_active_obj and strcpy's its .text into g_win2_title. Deduped
   via g_graph_title_obj (skip if unchanged). */

void update_win_name2(void)

{
  int i;
  
  if (g_graph_title_obj != g_graph_active_obj) {
    g_graph_title_obj = g_graph_active_obj;
    for (i = 0; i < 0xb; i = i + 1) {
      if (g_graph_active_obj == *(int *)((long)&g_graph_labels[0].obj + (long)(i * 6))) {
        strcpy(g_win2_title,*(char **)((long)&g_graph_labels[0].text + (long)(i * 6)));
        wind_set(g_window_table[2].handle,WF_NAME,g_win2_title,0,0);
        return;
      }
    }
  }
  return;
}

void update_graph_window(short redraw)

{
  update_win_name2();
  if (g_graph_active_obj == 9) {
    SHORT_0005fb3c = 0;
  }
  else if (g_graph_active_obj == 10) {
    SHORT_0005fb3c = 1;
  }
  draw_history_graph(redraw);
  return;
}

/* draw_history_graph(redraw): plots the selected city-history series into the graph-window plot
   bitmap g_graph_bitmap (128x80). clear_graph_bitmap; set_blit_source + clip; time scale = 10yr vs
   120yr (from sim_clock/0x30 and the graph toggles). Draws a polyline per enabled series over the
   120-entry hist_* arrays (population/crime/commerce/cashflow/industry/pollution). */

void draw_history_graph(int redraw)

{
  int iVar1;
  long lVar2;
  int iVar3;
  char cVar5;
  BOOL BVar4;
  int y2;
  int x2;
  int iVar6;
  uint x;
  int *unaff_A3;
  int *piVar7;
  char *pcVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  char local_24 [10];
  int local_1a;
  int local_18;
  int local_16;
  int local_14;
  int local_12;
  int local_10;
  int local_e;
  long local_c;
  int local_8;
  int local_6;
  
  clear_graph_bitmap();
  set_blit_source(g_graph_bitmap,6,0x40);
  set_graph_clip_rect(0,0,0x7f,0x3f);
  lVar2 = ldiv(sim_clock,0x30);
  iVar3 = (int)lVar2 + 0x76c;
  if (SHORT_0005fb3c == 0) {
    local_12 = 0xc;
    local_14 = 3;
    local_10 = 1;
    local_16 = 5;
    local_e = iVar3;
    lVar2 = lrem(sim_clock,0x30);
    iVar3 = (int)(lVar2 >> 2);
    local_8 = 0;
    if (0 < g_hist_res_10yr_max) {
      local_8 = g_hist_res_10yr_max;
    }
    if (local_8 < g_hist_com_10yr_max) {
      local_8 = g_hist_com_10yr_max;
    }
    if (local_8 < g_hist_ind_10yr_max) {
      local_8 = g_hist_ind_10yr_max;
    }
    local_6 = 0;
  }
  else {
    local_12 = 10;
    local_14 = 5;
    local_10 = 10;
    local_16 = 0x32;
    local_e = (iVar3 / 10) * 10;
    local_8 = 0;
    if (0 < g_res_hist_max_120yr) {
      local_8 = g_res_hist_max_120yr;
    }
    if (local_8 < g_com_hist_max_120yr) {
      local_8 = g_com_hist_max_120yr;
    }
    if (local_8 < g_ind_hist_max_120yr) {
      local_8 = g_ind_hist_max_120yr;
    }
    local_6 = 0x78;
  }
  iVar6 = -1;
  do {
    if (5 < iVar6) {
      if (redraw != 0) {
        obj_draw1(graph_window_tree,0xb);
      }
      return;
    }
    if (local_8 < 0x81) {
      local_c = 0x4000;
    }
    else {
      local_c = (long)local_8 << 7;
    }
    if (iVar6 == 3) {
      local_c = 0x8000;
    }
    if (iVar6 != -1) {
      unaff_A3 = (int *)(*(long *)((long)PTR_ARRAY_0005fb70 + (long)(iVar6 << 2)) +
                        (long)(local_6 * 2));
    }
    for (x2 = 0x77; -1 < x2; x2 = x2 + -1) {
      if (iVar6 == -1) {
        piVar7 = unaff_A3;
        if (iVar3 % local_12 == 0) {
          if (local_e % local_16 == 0) {
            format_int_rjust((long)local_24,(char *)(long)local_e,5);
            if (local_e % (local_16 * 2) == 0) {
              cVar5 = 'C';
            }
            else {
              cVar5 = 'G';
            }
            x = (x2 >> 3) - 2;
            for (pcVar8 = local_24; *pcVar8 != '\0'; pcVar8 = pcVar8 + 1) {
              if (x < 0x10) {
                draw_map_icon8(g_graph_bitmap,(int)*pcVar8 - MAP_ICON_EXPLOSION,x,(int)cVar5);
              }
              x = x + 1;
            }
            draw_line(x2,0,x2,0x42,COLOR_BLUE);
          }
          else {
            draw_line(x2,0,x2,0x3f,COLOR_BLUE);
          }
          local_e = local_e - local_10;
          y2 = local_1a;
          iVar1 = local_18;
        }
        else {
          y2 = local_1a;
          iVar1 = local_18;
          if (iVar3 % local_14 == 0) {
            draw_line(x2,0,x2,4,COLOR_BLUE);
            draw_line(x2,0x3f,x2,0x3b,COLOR_BLUE);
            y2 = local_1a;
            iVar1 = local_18;
          }
        }
      }
      else {
        BVar4 = obj_is_selected(graph_window_tree,iVar6 + 2);
        if (BVar4 == NO) break;
        uVar9 = (undefined2)((ulong)local_c >> 0x10);
        uVar10 = (undefined2)local_c;
        piVar7 = unaff_A3 + 1;
        lVar2 = lmul((long)*unaff_A3,0x2000);
        lVar2 = ldiv(lVar2,CONCAT22(uVar9,uVar10));
        y2 = -(int)lVar2 + 63;
        iVar1 = x2;
        if (x2 != 119) {
          clip_draw_line(local_18,local_1a,x2,y2,*(COLOR *)((long)COLOR_ARRAY + (long)(iVar6 * 2)));
          clip_draw_line(local_18,local_1a + -1,x2,-(int)lVar2 + 62,
                         *(COLOR *)((long)COLOR_ARRAY + (long)(iVar6 * 2)));
        }
      }
      local_18 = iVar1;
      local_1a = y2;
      iVar3 = iVar3 + -1;
      unaff_A3 = piVar7;
    }
    iVar6 = iVar6 + 1;
  } while( true );
}

void graphs_window_loop(void)

{
  WINDOW_ID WVar1;
  EVNT_MASK msgType;
  BOOL BVar2;
  short *unaff_D3;
  short local_16;
  AES_MSG local_14;
  
  obj_calc_offset(graph_window_tree,0xb,&g_win2_clip_rect);
  while( true ) {
    WVar1 = get_top_window();
    if ((WVar1 != WIN_GRAPHS) || (g_return_to_title != NO)) break;
    msgType = evnt_multi(MU_TIMER|MU_MESAG|MU_BUTTON|MU_KEYBD,1,1,1,0,0,0,0,0,0,0,0,0,0,
                         (short *)&local_14,0,0,&g_ev_mouse_x,&g_ev_mouse_y,&g_ev_mbutton,
                         &g_ev_kstate,&g_ev_key,&g_ev_clicks,unaff_D3);
    wind_update(BEG_UPDATE);
    if ((msgType & MU_MESAG) != 0) {
      if (local_14.msg_type == WM_MOVED) {
        handle_win_message(&local_14);
        obj_calc_offset(graph_window_tree,0xb,&g_win2_clip_rect);
      }
      else {
        handle_win_message(&local_14);
      }
    }
    if ((msgType & MU_KEYBD) != 0) {
      menu_title_normal(g_ev_key);
    }
    if ((msgType & MU_BUTTON) != 0) {
      local_16 = objc_find(graph_window_tree,0,8,g_ev_mouse_x,g_ev_mouse_y);
      if (local_16 != -1) {
        BVar2 = handle_form_object(graph_window_tree,&local_16);
        if (BVar2 != NO) {
          BVar2 = obj_is_selected(graph_window_tree,local_16);
          if (BVar2 != NO) {
            g_graph_active_obj = local_16;
          }
          update_graph_window(1);
        }
      }
    }
    wind_update(END_UPDATE);
    if (msgType == MU_TIMER) {
      task_yield(0);
    }
  }
  return;
}

void clear_graph_bitmap(void)

{
  int iVar1;
  byte *pbVar2;
  
  iVar1 = 639;
  pbVar2 = g_graph_bitmap;
  do {
    pbVar2[0] = 0xff;
    pbVar2[1] = 0xff;
    pbVar2[2] = 0xff;
    pbVar2[3] = 0xff;
    pbVar2[4] = 0;
    pbVar2[5] = 0;
    pbVar2[6] = 0xff;
    pbVar2[7] = 0xff;
    pbVar2 = pbVar2 + 8;
    iVar1 = iVar1 + -1;
  } while (iVar1 != -1);
  return;
}

void set_blit_source(void *src,short mode,long tilesize)

{
  g_draw_dst_base = src;
  g_draw_row_shift = mode;
  g_draw_row_bytes = tilesize;
  return;
}

/* set_line_draw_mode(BOOL xor_mode): SELF-MODIFYING CODE. Overwrites draw_line's two inner-loop
   pixel-combine sites (0x40462 shallow-branch, 0x404ce steep-branch) with an 8-byte/4-word opcode
   template. xor_mode=0 -> copy template @blit_mode_copy_opcodes(0x403c6) = {and.l D5,D2; and.l
   D5,D3; or.l D6,D2; or.l D7,D3} => dst=(dst&~mask)|color (REPLACE). xor_mode!=0 -> template
   @0x403ce = {nop; nop; eor.l D6,D2; eor.l D7,D3} => dst^=color (XOR; drawing the same line twice
   erases it -> used for the rubber-band map-view box). */

void set_line_draw_mode(BOOL xor_mode)

{
  int iVar1;
  undefined2 *puVar2;
  undefined2 *puVar3;
  undefined2 *puVar4;
  
  if (xor_mode == NO) {
    puVar2 = (undefined2 *)&blit_mode_copy_opcodes;
  }
  else {
    puVar2 = (undefined2 *)&blit_mode_xor_opcodes;
  }
  iVar1 = 3;
  puVar3 = puVar2;
  puVar4 = (undefined2 *)0x40462;
  do {
    *puVar4 = *puVar3;
    iVar1 = iVar1 + -1;
    puVar3 = puVar3 + 1;
    puVar4 = puVar4 + 1;
  } while (iVar1 != -1);
  iVar1 = 3;
  puVar3 = (undefined2 *)0x404ce;
  do {
    *puVar3 = *puVar2;
    iVar1 = iVar1 + -1;
    puVar2 = puVar2 + 1;
    puVar3 = puVar3 + 1;
  } while (iVar1 != -1);
  return;
}

/* draw_line(short x1,y1,x2,y2, COLOR color): Bresenham line rasterized straight into a 4-plane
   word-interleaved bitmap. Target = g_draw_dst_base (set by set_blit_source; g_draw_row_shift =
   log2 bytes/row, g_draw_row_bytes = row stride, so it works on both screen and the graph bitmap).
   Endpoints swapped so x2>=x1. Start word = base + y1*rowbytes + (x1 & ~15)/2. The color's 4-plane
   bit pattern is loaded from line_color_planes[color] (8 bytes -> D6:D7). A 1-pixel mask 0x80008000
   is ror'd by (x1&15) to select one pixel column across the planes; D5=~mask. Two branches: shallow
   x-major (loop @0x4045e) and steep y-major (loop @0x404ca). Each step: load {D2,D3}=4 plane words,
   combine via the PATCHABLE op (and/or=replace, or eor=xor; see set_line_draw_mode), store; ror
   mask+color 1 pixel, crossing a 16px word advances A0 by 8, a y-step adds g_draw_row_bytes (A1,
   negated when dy<0). */

void draw_line(short x1,short y1,short x2,short y2,COLOR color)

{
  ulong uVar1;
  ulong uVar2;
  int iVar4;
  ulong uVar3;
  ulong uVar5;
  ulong uVar6;
  long lVar7;
  ulong uVar8;
  uint uVar10;
  ulong uVar9;
  uint uVar11;
  uint uVar13;
  uint uVar14;
  ulong uVar12;
  ulong *puVar15;
  long lVar16;
  
  uVar12 = (ulong)(uint)x1;
  uVar1 = (ulong)(uint)x2;
  uVar2 = uVar1;
  uVar9 = (ulong)(uint)y2;
  uVar8 = (ulong)(uint)y1;
  if (uVar1 <= uVar12) {
    uVar2 = uVar12;
    uVar9 = (ulong)(uint)y1;
    uVar12 = uVar1;
    uVar8 = (ulong)(uint)y2;
  }
  puVar15 = (ulong *)(g_draw_dst_base +
                     (((int)uVar8 << (g_draw_row_shift & 0x3fU)) +
                     ((int)((uint)uVar12 & 0xfff0) >> 1)));
  uVar2 = uVar2 - uVar12;
  uVar1 = uVar9 - uVar8;
  lVar16 = g_draw_row_bytes;
  if (uVar1 == 0 || uVar9 < uVar8) {
    uVar1 = -uVar1;
    lVar16 = -g_draw_row_bytes;
  }
  uVar9 = (ulong)((byte)uVar12 & 0xf);
  uVar8 = -0x7fff8000 << 0x20 - uVar9 | 0x80008000U >> uVar9;
  uVar9 = uVar8 & *(ulong *)(line_color_planes + (int)(color << 3));
  uVar12 = uVar8 & *(ulong *)(line_color_planes + (long)(int)(color << 3) + 4);
  uVar8 = ~uVar8;
  if ((long)uVar2 < (long)uVar1) {
    lVar7 = (long)uVar1 >> 1;
    uVar3 = uVar1;
    do {
      while( true ) {
        *puVar15 = uVar9 | uVar8 & *puVar15;
        puVar15[1] = uVar12 | uVar8 & puVar15[1];
        lVar7 = lVar7 - uVar2;
        if (-1 < lVar7) break;
        lVar7 = uVar1 + lVar7;
        puVar15 = (ulong *)(lVar16 + (long)puVar15);
        uVar14 = (uint)(uVar9 >> 0x10);
        uVar10 = (uint)uVar9 << 0xf | (uint)uVar9 >> 1;
        uVar9 = CONCAT22(uVar10,uVar14 << 0xf | uVar14 >> 1) << 0x10 | (ulong)uVar10;
        uVar14 = (uint)(uVar12 >> 0x10);
        uVar10 = (uint)uVar12 << 0xf | (uint)uVar12 >> 1;
        uVar12 = CONCAT22(uVar10,uVar14 << 0xf | uVar14 >> 1) << 0x10 | (ulong)uVar10;
        uVar5 = uVar8 << 0x1f;
        uVar8 = uVar5 | uVar8 >> 1;
        if (uVar5 == 0) {
          puVar15 = puVar15 + 2;
        }
        uVar14 = (int)uVar3 - 1;
        uVar3 = (ulong)uVar14;
        if (uVar14 == 0xffff) {
          return;
        }
      }
      puVar15 = (ulong *)(lVar16 + (long)puVar15);
      uVar14 = (int)uVar3 - 1;
      uVar3 = (ulong)uVar14;
    } while (uVar14 != 0xffff);
  }
  else {
    lVar7 = (long)uVar2 >> 1;
    uVar3 = uVar2;
    do {
      while( true ) {
        uVar5 = *puVar15;
        uVar6 = puVar15[1];
        while( true ) {
          uVar5 = uVar9 | uVar8 & uVar5;
          uVar6 = uVar12 | uVar8 & uVar6;
          lVar7 = lVar7 - uVar1;
          uVar14 = (uint)(uVar9 >> 0x10);
          uVar11 = (uint)(uVar12 >> 0x10);
          uVar10 = (uint)uVar9;
          uVar13 = (uint)uVar12;
          iVar4 = (int)uVar3;
          if (lVar7 < 0) break;
          uVar10 = uVar10 << 0xf | uVar10 >> 1;
          uVar9 = CONCAT22(uVar10,uVar14 << 0xf | uVar14 >> 1) << 0x10 | (ulong)uVar10;
          uVar14 = uVar13 << 0xf | uVar13 >> 1;
          uVar12 = CONCAT22(uVar14,uVar11 << 0xf | uVar11 >> 1) << 0x10 | (ulong)uVar14;
          uVar3 = uVar8 << 0x1f;
          uVar8 = uVar3 | uVar8 >> 1;
          if (uVar3 == 0) {
            *puVar15 = uVar5;
            puVar15[1] = uVar6;
            puVar15 = puVar15 + 2;
            goto joined_r0x000404b4;
          }
          uVar3 = (ulong)(iVar4 - 1U);
          if (iVar4 - 1U == 0xffff) {
            *puVar15 = uVar5;
            puVar15[1] = uVar6;
            return;
          }
        }
        lVar7 = uVar2 + lVar7;
        *puVar15 = uVar5;
        puVar15[1] = uVar6;
        uVar10 = uVar10 << 0xf | uVar10 >> 1;
        uVar9 = CONCAT22(uVar10,uVar14 << 0xf | uVar14 >> 1) << 0x10 | (ulong)uVar10;
        uVar14 = uVar13 << 0xf | uVar13 >> 1;
        uVar12 = CONCAT22(uVar14,uVar11 << 0xf | uVar11 >> 1) << 0x10 | (ulong)uVar14;
        uVar3 = uVar8 << 0x1f;
        uVar8 = uVar3 | uVar8 >> 1;
        if (uVar3 == 0) break;
        puVar15 = (ulong *)(lVar16 + (long)puVar15);
joined_r0x000404b4:
        uVar3 = (ulong)(iVar4 - 1U);
        if (iVar4 - 1U == 0xffff) {
          return;
        }
      }
      puVar15 = (ulong *)((long)puVar15 + lVar16 + 8);
      uVar3 = (ulong)(iVar4 - 1U);
    } while (iVar4 - 1U != 0xffff);
  }
  return;
}

void clip_draw_line(short x1,short y1,short x2,short y2,COLOR color)

{
  bool bVar1;
  bool bVar2;
  bool bVar3;
  byte bVar4;
  byte bVar5;
  byte bVar6;
  short sVar7;
  short sVar8;
  
  bVar1 = x2 < g_clip_xmin;
  bVar6 = bVar1;
  if (y2 < g_clip_ymin) {
    bVar6 = 2;
  }
  if (g_clip_xmax < x2) {
    bVar6 = bVar6 | 4;
  }
  if (g_clip_ymax < y2) {
    bVar6 = bVar6 | 8;
  }
  while( true ) {
    bVar2 = x1 < g_clip_xmin;
    bVar4 = bVar2;
    if (y1 < g_clip_ymin) {
      bVar4 = 2;
    }
    if (g_clip_xmax < x1) {
      bVar4 = bVar4 | 4;
    }
    if (g_clip_ymax < y1) {
      bVar4 = bVar4 | 8;
    }
    if (!bVar1 && !bVar2) break;
    if ((bool)(bVar1 & bVar2)) {
      return;
    }
    sVar7 = x2;
    sVar8 = y2;
    bVar5 = bVar4;
    bVar3 = bVar2;
    if (!bVar2) {
      sVar7 = x1;
      x1 = x2;
      sVar8 = y1;
      y1 = y2;
      bVar5 = bVar6;
      bVar6 = bVar4;
      bVar3 = bVar1;
      bVar1 = bVar2;
    }
    x2 = sVar7;
    y2 = sVar8;
    if (bVar3) {
      y1 = (int)(((long)(sVar8 - y1) * (long)(g_clip_xmin - x1)) / (long)-(x1 - sVar7)) + y1;
      x1 = g_clip_xmin;
    }
    else if ((bVar5 >> 1 & 1) == 0) {
      if ((bVar5 >> 2 & 1) == 0) {
        if (bVar5 >> 3 != 0) {
          x1 = (int)(((long)(sVar7 - x1) * (long)(g_clip_ymax - y1)) / (long)-(y1 - sVar8)) + x1;
          y1 = g_clip_ymax;
        }
      }
      else {
        y1 = (int)(((long)(sVar8 - y1) * (long)(g_clip_xmax - x1)) / (long)-(x1 - sVar8)) + y1;
        x1 = g_clip_xmax;
      }
    }
    else {
      x1 = (int)(((long)(sVar7 - x1) * (long)(g_clip_ymin - y1)) / (long)-(y1 - sVar8)) + x1;
      y1 = g_clip_ymin;
    }
  }
  draw_line(x1,y1,x2,y2,color);
  return;
}

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_graph_clip_rect(short xmin,short ymin,short xmax,short ymax)

{
  _g_clip_xmin = _xmin;
  _g_clip_xmax = _xmax;
  return;
}

void lzss_decompress_init(void *src,short nbytes)

{
  int i;
  MINIMAP_ROW *pMVar1;
  
  i = 0xfee;
  pMVar1 = g_minimap_bitmap;
  while (i = i + -1, i != -1) {
    *(undefined1 *)pMVar1->words = 0x20;
    pMVar1 = (MINIMAP_ROW *)((long)pMVar1->words + 1);
  }
  g_lzss_ring_pos = 0xfee;
  g_lzss_flags = 0;
  g_lzss_state = 0;
  g_lzss_src = src;
  g_lzss_avail = nbytes;
  return;
}

long lzss_decompress(byte *dst,int nbytes)

{
  byte bVar1;
  ulong uVar2;
  uint uVar3;
  uint unaff_D5w;
  long lVar4;
  byte *pbVar5;
  byte *pbVar6;
  
  lVar4 = 0;
  uVar2 = (ulong)(uint)g_lzss_flags;
  pbVar5 = g_lzss_src;
  if (g_lzss_state == 0) goto LAB_00040706;
  if (g_lzss_state == 1) goto LAB_0004070e;
  pbVar6 = dst;
  if (g_lzss_state == 2) goto LAB_00040722;
  if (g_lzss_state == 3) goto LAB_00040742;
  if (g_lzss_state == 4) goto LAB_0004074e;
  do {
    unaff_D5w = unaff_D5w - 1;
    if (unaff_D5w == 0xffff) {
LAB_00040706:
      while( true ) {
        uVar3 = (uint)uVar2 >> 1;
        uVar2 = (ulong)uVar3;
        g_lzss_src = pbVar5;
        if ((uVar3 & 0x100) == 0) {
LAB_0004070e:
          g_lzss_avail = g_lzss_avail + -1;
          if (g_lzss_avail < 0) {
            g_lzss_state = 1;
            g_lzss_flags = (short)uVar2;
            return lVar4;
          }
          pbVar5 = g_lzss_src + 1;
          uVar2 = CONCAT31((int3)(uVar2 >> 8),*g_lzss_src) | 0xff00;
        }
        g_lzss_src = pbVar5;
        pbVar6 = dst;
        if ((uVar2 & 1) == 0) break;
LAB_00040722:
        g_lzss_avail = g_lzss_avail + -1;
        if (g_lzss_avail < 0) {
          g_lzss_state = 2;
          g_lzss_flags = (short)uVar2;
          return lVar4;
        }
        pbVar5 = g_lzss_src + 1;
        bVar1 = *g_lzss_src;
        g_lzss_match_char = CONCAT11((char)((uint)g_lzss_match_char >> 8),bVar1);
        dst = pbVar6 + 1;
        *pbVar6 = bVar1;
        *(byte *)((long)g_minimap_bitmap[0].words + (long)g_lzss_ring_pos) = bVar1;
        g_lzss_ring_pos = g_lzss_ring_pos + 1U & 0xfff;
        lVar4 = lVar4 + 1;
        nbytes = nbytes + -1;
        if (nbytes == 0) {
          g_lzss_src = pbVar5;
          g_lzss_state = 0;
          g_lzss_flags = (short)uVar2;
          return lVar4;
        }
      }
LAB_00040742:
      g_lzss_avail = g_lzss_avail + -1;
      if (g_lzss_avail < 0) {
        g_lzss_src = pbVar5;
        g_lzss_state = 3;
        g_lzss_flags = (short)uVar2;
        return lVar4;
      }
      g_lzss_src = pbVar5 + 1;
      g_lzss_match_len = (short)*pbVar5;
LAB_0004074e:
      g_lzss_avail = g_lzss_avail + -1;
      if (g_lzss_avail < 0) {
        g_lzss_state = 4;
        g_lzss_flags = (short)uVar2;
        return lVar4;
      }
      pbVar5 = g_lzss_src + 1;
      g_lzss_match_len = (*g_lzss_src & 0xf0) << 4 | g_lzss_match_len;
      g_lzss_match_char = (short)(byte)((*g_lzss_src & 0xf) + 2);
      unaff_D5w = g_lzss_match_char;
    }
    bVar1 = *(byte *)((long)g_minimap_bitmap[0].words + (long)g_lzss_match_len);
    g_lzss_match_char = CONCAT11((char)((uint)g_lzss_match_char >> 8),bVar1);
    g_lzss_match_len = g_lzss_match_len + 1U & 0xfff;
    *dst = bVar1;
    *(byte *)((long)g_minimap_bitmap[0].words + (long)g_lzss_ring_pos) = bVar1;
    g_lzss_ring_pos = g_lzss_ring_pos + 1U & 0xfff;
    lVar4 = lVar4 + 1;
    nbytes = nbytes + -1;
    dst = dst + 1;
    if (nbytes == 0) {
      g_lzss_state = 5;
      g_lzss_flags = (short)uVar2;
      g_lzss_src = pbVar5;
      return lVar4;
    }
  } while( true );
}

/* SimCity buffered-file reader: OPEN (inline Fopen trap#1). Uses global handle DAT_72f9e, buffer
   @0x88c38. */

short buffile_open(char *path)

{
  __m68k_trap(1);
  g_buffile_handle = (short)path;
  if (g_buffile_handle < 1) {
    return 0;
  }
  lzss_decompress_init(g_graph_bitmap,0);
  return 1;
}

/* SimCity buffered-file reader: READ (inline Fread trap#1) with refill from DAT_72f92 count. */

int buffile_read(void *buf,short len)

{
  long lVar1;
  int in_stack_0000000a;
  
  lVar1 = 0;
  if ((g_lzss_avail < 1) || (lVar1 = lzss_decompress(buf,in_stack_0000000a), lVar1 != _len)) {
    g_lzss_src = g_graph_bitmap;
    __m68k_trap(1);
    g_lzss_avail = -0x73c8;
  }
  return (int)lVar1;
}

/* SimCity buffered-file reader: CLOSE (inline Fclose trap#1). */

void buffile_close(void)

{
  __m68k_trap(1);
  return;
}

void move_objects(void)

{
  if (g_sim_speed != SIM_SPEED_PAUSE) {
    g_sprite_frame_counter = g_sprite_cycle + 1;
    g_sprite_cycle = g_sprite_frame_counter;
    if (g_sprite_frame[1] != 0) {
      do_train_sprite();
    }
    if (g_sprite_frame[2] != 0) {
      update_helicopter();
    }
    if (g_sprite_frame[3] != 0) {
      update_airplane();
    }
    if (g_sprite_frame[4] != 0) {
      do_ship_sprite();
    }
    if (g_sprite_frame[5] != 0) {
      do_monster_sprite();
    }
    if (g_sprite_frame[6] != 0) {
      do_tornado_sprite();
    }
    if (g_sprite_frame[7] != 0) {
      do_explosion();
    }
  }
  return;
}

void do_ship_sprite(void)

{
  SPRITE_DIR8 new_dir;
  int y;
  uint uVar1;
  uint uVar2;
  BOOL BVar3;
  short sVar4;
  TILE_TYPE TVar5;
  int iVar6;
  uint local_8;
  
  if (g_ship_sound_count == 0) {
    play_sfx(SND_SHIP_HORN);
    g_ship_sound_count = 400;
  }
  else {
    g_ship_sound_count = g_ship_sound_count + -1;
  }
  if (g_ship_count == 0) {
    g_ship_count = 9;
    if (g_sprite_frame[4] != g_ship_new_dir) {
      g_sprite_frame[4] = turn_toward_dir(g_sprite_frame[4],g_ship_new_dir);
      return;
    }
    uVar2 = Rand2(7);
    for (local_8 = uVar2; (int)local_8 < (int)(uVar2 + 8); local_8 = local_8 + 1) {
      uVar1 = local_8 & 7;
      new_dir = uVar1 + DIR8_N;
      if (new_dir != g_ship_avoid_dir) {
        iVar6 = *(int *)((long)ship_dir_dx + (long)(int)(new_dir * 2)) + (g_sprite_x[4] >> 4);
        y = *(int *)((long)ship_dir_dy + (long)(int)(new_dir * 2)) + (g_sprite_y[4] >> 4);
        BVar3 = in_map_bounds(iVar6,y);
        if ((BVar3 != NO) &&
           ((((TVar5 = *(TILE_TYPE *)
                        (*(long *)((long)map_col_ptrs + (long)(iVar6 * 4)) + (long)(y * 2)) & 0x3ff,
              TVar5 == CHANNEL || (TVar5 == BRWH)) || (TVar5 == BRWV)) ||
            (BVar3 = ship_can_turn(TVar5,g_ship_avoid_dir,new_dir), BVar3 != NO)))) {
          g_ship_new_dir = new_dir;
          g_sprite_frame[4] = turn_toward_dir(g_sprite_frame[4],new_dir);
          g_ship_avoid_dir = uVar1 + DIR8_S;
          if (DIR8_NW < g_ship_avoid_dir) {
            g_ship_avoid_dir = uVar1 - DIR8_E;
          }
          break;
        }
      }
    }
    if (local_8 == uVar2 + 8) {
      g_ship_avoid_dir = DIR8_NW|DIR8_NE;
      sVar4 = Rand2(7);
      g_ship_new_dir = sVar4 + DIR8_N;
    }
  }
  else {
    g_ship_count = g_ship_count + -1;
    if (g_sprite_frame[4] == g_ship_new_dir) {
      g_sprite_x[4] = *(int *)((long)ship_move_dx + (long)(g_sprite_frame[4] * 2)) + g_sprite_x[4];
      g_sprite_y[4] = *(int *)((long)ship_move_dy + (long)(g_sprite_frame[4] * 2)) + g_sprite_y[4];
    }
  }
  TVar5 = get_tile_at_pixel(g_sprite_x[4],g_sprite_y[4]);
  if (TVar5 == UNKNOWN) {
    g_sprite_frame[4] = 0;
  }
  else {
    iVar6 = 0;
    while ((iVar6 < 8 && (TVar5 != *(TILE_TYPE *)((long)ship_valid_tiles + (long)(iVar6 * 2))))) {
      if (iVar6 == 7) {
        if (g_disasters_disabled == NO) {
          do_sprite_crash(SPRITE_SHIP);
          destroy_tile_at(g_sprite_x[4],g_sprite_y[4]);
        }
        else {
          g_sprite_frame[4] = 0;
        }
      }
      iVar6 = iVar6 + 1;
    }
  }
  return;
}

BOOL ship_can_turn(TILE_TYPE tile,SPRITE_DIR8 dir,SPRITE_DIR8 new_dir)

{
  BOOL BVar1;
  undefined2 local_6;
  
  local_6 = dir + DIR8_SE;
  if (8 < (int)local_6) {
    local_6 = dir - DIR8_SE;
  }
  if (new_dir == local_6) {
    if ((((tile == HPOWER) || (tile == VPOWER)) || (tile == HRAIL)) || (tile == VRAIL)) {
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

void do_monster_sprite(void)

{
  int iVar1;
  int iVar2;
  SPRITE_DIR8 SVar3;
  short sVar4;
  TILE_TYPE TVar5;
  BOOL BVar6;
  uint uVar7;
  
  if (g_monster_sound_count != 0) {
    g_monster_sound_count = g_monster_sound_count + -1;
  }
  iVar1 = (g_sprite_frame[5] + -1) / 3;
  if (iVar1 < 4) {
    iVar2 = (g_sprite_frame[5] + -1) % 3;
    if (iVar2 == 2) {
      g_monster_turn_flag = 0;
    }
    if (iVar2 == 0) {
      g_monster_turn_flag = 1;
    }
    if (g_monster_turn_flag == 0) {
      uVar7 = iVar2 - 1;
    }
    else {
      uVar7 = iVar2 + 1;
    }
    get_sprite_dir(g_sprite_x[5],g_sprite_y[5],g_monster_dest_x,g_monster_dest_y);
    if (g_sprite_dist < 0x3c) {
      if (g_monster_home_flag != 0) {
        g_sprite_frame[5] = 0;
        return;
      }
      g_monster_home_flag = 1;
      g_monster_dest_x = g_monster_home_x;
      g_monster_dest_y = g_monster_home_y;
    }
    SVar3 = get_sprite_dir(g_sprite_x[5],g_sprite_y[5],g_monster_dest_x,g_monster_dest_y);
    if (((int)(SVar3 - DIR8_N) >> 1 != iVar1) && (sVar4 = Rand2(10), sVar4 == 0)) {
      sVar4 = Rand2(1);
      if (sVar4 == 0) {
        uVar7 = *(uint *)((long)monster_turn_dir_b + (long)(iVar1 * 2));
      }
      else {
        uVar7 = *(uint *)((long)monster_turn_dir_a + (long)(iVar1 * 2));
      }
      iVar1 = 4;
      if (g_monster_sound_count == 0) {
        play_sfx(SND_MONSTER);
        g_monster_sound_count = 100;
      }
    }
  }
  else {
    iVar1 = 4;
    uVar7 = g_sprite_frame[5] - 0xdU & 3;
    sVar4 = Rand2(3);
    if (sVar4 == 0) {
      sVar4 = Rand2(1);
      if (sVar4 == 0) {
        iVar2 = *(int *)((long)monster_attract_frame_b + (long)(int)(uVar7 * 2));
      }
      else {
        iVar2 = *(int *)((long)monster_attract_frame_a + (long)(int)(uVar7 * 2));
      }
      iVar1 = (iVar2 + -1) / 3;
      uVar7 = (iVar2 + -1) % 3;
    }
  }
  g_sprite_frame[5] = uVar7 + iVar1 * 3 + 1;
  if (0x10 < g_sprite_frame[5]) {
    g_sprite_frame[5] = 0x10;
  }
  g_sprite_x[5] = *(int *)((long)monster_dx + (long)(iVar1 * 2)) + g_sprite_x[5];
  g_sprite_y[5] = *(int *)((long)monster_dy + (long)(iVar1 * 2)) + g_sprite_y[5];
  if (g_monster_count != 0) {
    g_monster_count = g_monster_count + -1;
  }
  TVar5 = get_tile_at_pixel(g_sprite_x[5],g_sprite_y[5]);
  if (TVar5 == UNKNOWN) {
    g_sprite_frame[5] = 0;
  }
  else if ((TVar5 == RIVER) && (g_monster_count == 0)) {
    g_sprite_frame[5] = 0;
  }
  BVar6 = check_sprite_collision(SPRITE_MONSTER,SPRITE_AIRPLANE);
  if (BVar6 != NO) {
    do_sprite_crash(SPRITE_AIRPLANE);
  }
  BVar6 = check_sprite_collision(SPRITE_MONSTER,SPRITE_HELICOPTER);
  if (BVar6 != NO) {
    do_sprite_crash(SPRITE_HELICOPTER);
  }
  BVar6 = check_sprite_collision(SPRITE_MONSTER,SPRITE_SHIP);
  if (BVar6 != NO) {
    do_sprite_crash(SPRITE_SHIP);
  }
  BVar6 = check_sprite_collision(SPRITE_MONSTER,SPRITE_TRAIN);
  if (BVar6 != NO) {
    do_sprite_crash(SPRITE_TRAIN);
  }
  destroy_tile_at(g_sprite_x[5],g_sprite_y[5] + 0x10);
  return;
}

uint do_train_sprite(void)

{
  TRAIN_DIR TVar1;
  TRAIN_DIR TVar2;
  TILE_TYPE tile;
  BOOL BVar3;
  char cVar5;
  uint uVar4;
  TRAIN_DIR TVar6;
  
  if ((g_sprite_frame[1] == 3) || (g_sprite_frame[1] == 4)) {
    g_sprite_frame[1] = *(short *)((long)train_frame_tab + (long)(int)(g_train_dir * 2));
  }
  g_sprite_x[1] = *(int *)((long)train_move_dx + (long)(int)(g_train_dir * 2)) + g_sprite_x[1];
  g_sprite_y[1] = *(int *)((long)train_move_dy + (long)(int)(g_train_dir * 2)) + g_sprite_y[1];
  uVar4 = g_sprite_cycle & 3;
  if (uVar4 == 0) {
    TVar2 = Rand2(3);
    for (TVar6 = TVar2; uVar4 = TVar2 + TRAIN_DIR_STOPPED, (int)TVar6 < (int)uVar4;
        TVar6 = TVar6 + TRAIN_DIR_EAST) {
      TVar1 = TVar6 & TRAIN_DIR_WEST;
      if ((g_train_dir == TRAIN_DIR_STOPPED) ||
         (TVar1 != (g_train_dir + TRAIN_DIR_SOUTH & TRAIN_DIR_WEST))) {
        tile = get_tile_at_pixel(*(int *)((long)train_probe_dx + (long)(int)(TVar1 * 2)) +
                                 g_sprite_x[1],
                                 *(int *)((long)train_probe_dy + (long)(int)(TVar1 * 2)) +
                                 g_sprite_y[1]);
        BVar3 = is_rail_tile(tile);
        if (BVar3 != NO) {
          if ((g_train_dir == TVar1) || (g_train_dir == TRAIN_DIR_STOPPED)) {
            uVar4 = TVar1 * 2;
            g_sprite_frame[1] = *(short *)((long)train_frame_tab + (long)(int)uVar4);
          }
          else {
            if (TVar1 + g_train_dir == 3) {
              cVar5 = '\x03';
            }
            else {
              cVar5 = '\x04';
            }
            uVar4 = (uint)cVar5;
            g_sprite_frame[1] = uVar4;
          }
          if ((tile != HRAIL) && (tile != VRAIL)) {
            g_train_dir = TVar1;
            return uVar4;
          }
          g_train_dir = TVar1;
          g_sprite_frame[1] = 5;
          return uVar4;
        }
      }
    }
    if (g_train_dir == TRAIN_DIR_STOPPED) {
      g_sprite_frame[1] = 0;
    }
    else {
      g_train_dir = TRAIN_DIR_STOPPED;
    }
  }
  return uVar4;
}

void do_tornado_sprite(void)

{
  BOOL BVar1;
  short sVar2;
  
  if (g_sprite_frame[6] < 3) {
    g_sprite_frame[6] = g_sprite_frame[6] + 1;
  }
  else {
    g_sprite_frame[6] = 1;
  }
  if (g_tornado_count != 0) {
    g_tornado_count = g_tornado_count + -1;
  }
  BVar1 = check_sprite_collision(SPRITE_TORNADO,SPRITE_AIRPLANE);
  if (BVar1 != NO) {
    do_sprite_crash(SPRITE_AIRPLANE);
  }
  BVar1 = check_sprite_collision(SPRITE_TORNADO,SPRITE_HELICOPTER);
  if (BVar1 != NO) {
    do_sprite_crash(SPRITE_HELICOPTER);
  }
  BVar1 = check_sprite_collision(SPRITE_TORNADO,SPRITE_SHIP);
  if (BVar1 != NO) {
    do_sprite_crash(SPRITE_SHIP);
  }
  BVar1 = check_sprite_collision(SPRITE_TORNADO,SPRITE_TRAIN);
  if (BVar1 != NO) {
    do_sprite_crash(SPRITE_TRAIN);
  }
  sVar2 = Rand2(5);
  g_sprite_x[6] = *(int *)((long)tornado_dx + (long)(sVar2 * 2)) + g_sprite_x[6];
  g_sprite_y[6] = *(int *)((long)tornado_dy + (long)(sVar2 * 2)) + g_sprite_y[6];
  BVar1 = is_sprite_off_map(SPRITE_TORNADO);
  if (BVar1 != NO) {
    g_sprite_frame[6] = 0;
  }
  if (g_tornado_count == 0) {
    sVar2 = Rand2(500);
    if (sVar2 == 0) {
      g_sprite_frame[6] = 0;
    }
  }
  destroy_tile_at(g_sprite_x[6] - 0x1c,g_sprite_y[6] + 0x1c);
  return;
}

BOOL is_sprite_off_map(SPRITE_TYPE sprite)

{
  TILE_TYPE TVar1;
  
  TVar1 = get_tile_at_pixel(*(uint *)((long)g_sprite_x + (long)(int)(sprite * 2)),
                            *(uint *)((long)g_sprite_y + (long)(int)(sprite * 2)));
  return (int)((int)TVar1 < 0);
}

void do_explosion(void)

{
  if ((g_sprite_cycle & 1U) == 0) {
    if (g_sprite_frame[7] == 1) {
      play_sfx(SND_EXPLOSION);
      send_disaster_message(MSG_EXPLOSION,g_sprite_x[7] >> 4,g_sprite_y[7] >> 4);
    }
    g_sprite_frame[7] = g_sprite_frame[7] + 1;
  }
  if (5 < g_sprite_frame[7]) {
    g_sprite_frame[7] = 0;
    make_explosion_at(g_sprite_x[7],g_sprite_y[7]);
    make_explosion_at(g_sprite_x[7] + -0x10,g_sprite_y[7] + -0x10);
    make_explosion_at(g_sprite_x[7] + 0x10,g_sprite_y[7] + -0x10);
    make_explosion_at(g_sprite_x[7] + -0x10,g_sprite_y[7] + 0x10);
    make_explosion_at(g_sprite_x[7] + 0x10,g_sprite_y[7] + 0x10);
  }
  return;
}

void update_helicopter(void)

{
  short dir;
  SPRITE_DIR8 target_dir;
  int iVar1;
  int iVar2;
  
  if (g_heli_traffic_cooldown != 0) {
    g_heli_traffic_cooldown = g_heli_traffic_cooldown + -1;
  }
  if (g_heli_count != 0) {
    g_heli_count = g_heli_count + -1;
  }
  if (g_heli_count == 0) {
    g_chopper_dest_x = g_heli_dest_x;
    g_chopper_dest_y = g_heli_home_y;
  }
  if ((g_sprite_dist < 0x1e) && (g_heli_count == 0)) {
    g_sprite_frame[2] = 0;
  }
  else {
    if (g_heli_traffic_cooldown == 0) {
      iVar1 = g_sprite_x[2] >> 5;
      iVar2 = g_sprite_y[2] >> 5;
      if ((0x3b < iVar1) || (iVar1 < 0)) {
        iVar1 = 0;
      }
      if ((0x31 < iVar2) || (iVar2 < 0)) {
        iVar2 = 0;
      }
      if (0xa0 < *(byte *)((long)iVar2 + *(long *)((long)traffic_density_ptrs + (long)(iVar1 << 2)))
         ) {
        send_disaster_message(MSG_HEAVY_TRAFFIC,iVar1 * 2,iVar2 * 2);
        g_heli_traffic_cooldown = 400;
      }
    }
    dir = g_sprite_frame[2];
    if ((g_sprite_cycle & 3U) == 0) {
      target_dir = get_sprite_dir(g_sprite_x[2],g_sprite_y[2],g_chopper_dest_x,g_chopper_dest_y);
      g_sprite_frame[2] = turn_toward_dir(dir,target_dir);
    }
    g_sprite_x[2] = *(int *)((long)heli_dx + (long)(g_sprite_frame[2] * 2)) + g_sprite_x[2];
    g_sprite_y[2] = *(int *)((long)heli_dy + (long)(g_sprite_frame[2] * 2)) + g_sprite_y[2];
  }
  return;
}

void update_airplane(void)

{
  short sVar1;
  BOOL BVar2;
  SPRITE_DIR8 target_dir;
  
  sVar1 = g_sprite_frame[3];
  if (g_sprite_cycle % 5 == 0) {
    if (g_sprite_frame[3] < 9) {
      target_dir = get_sprite_dir(g_sprite_x[3],g_sprite_y[3],g_plane_dest_x,g_plane_dest_y);
      g_sprite_frame[3] = turn_toward_dir(sVar1,target_dir);
    }
    else {
      g_sprite_frame[3] = g_sprite_frame[3] + -1;
      if (g_sprite_frame[3] < 9) {
        g_sprite_frame[3] = 3;
      }
    }
  }
  sVar1 = g_sprite_frame[3];
  if (g_sprite_dist < 0x32) {
    g_plane_dest_x = Rand2(0x898);
    g_plane_dest_y = Rand2(2000);
  }
  if ((g_disasters_disabled == NO) &&
     (BVar2 = check_sprite_collision(SPRITE_HELICOPTER,SPRITE_AIRPLANE), BVar2 != NO)) {
    do_sprite_crash(SPRITE_AIRPLANE);
    g_sprite_frame[2] = 0;
  }
  else {
    g_sprite_x[3] = *(int *)((long)sprite_anim_tab_5fd78 + (long)(sVar1 * 2)) + g_sprite_x[3];
    g_sprite_y[3] = *(int *)((long)plane_dx_tab + (long)(sVar1 * 2)) + g_sprite_y[3];
    BVar2 = is_sprite_off_map(SPRITE_AIRPLANE);
    if (BVar2 != NO) {
      g_sprite_frame[3] = 0;
    }
  }
  return;
}

SPRITE_DIR8 get_sprite_dir(int x1,int y1,int x2,int y2)

{
  char cVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  
  iVar2 = x2 - x1;
  iVar3 = y2 - y1;
  if (iVar2 < 0) {
    if (iVar3 < 0) {
      cVar1 = 11;
    }
    else {
      cVar1 = 8;
    }
  }
  else if (iVar3 < 0) {
    cVar1 = 2;
  }
  else {
    cVar1 = 5;
  }
  iVar4 = (int)cVar1;
  if (iVar2 < 0) {
    iVar2 = -iVar2;
  }
  if (iVar3 < 0) {
    iVar3 = -iVar3;
  }
  g_sprite_dist = iVar3 + iVar2;
  if (iVar2 * 2 < iVar3) {
    iVar4 = iVar4 + 1;
  }
  else if (iVar3 * 2 < iVar3) {
    iVar4 = iVar4 + -1;
  }
  if ((iVar4 < 0) || (0xc < iVar4)) {
    iVar4 = 0;
  }
  return *(SPRITE_DIR8 *)((long)sprite_dir_to_frame + (long)(iVar4 * 2));
}

void do_sprite_crash(SPRITE_TYPE sprite)

{
  int x;
  int y;
  
  *(undefined2 *)((long)g_sprite_frame + (long)(int)(sprite * 2)) = 0;
  g_sprite_frame[7] = 2;
  g_sprite_x[7] = *(short *)((long)g_sprite_x + (long)(int)(sprite * 2));
  g_sprite_y[7] = *(short *)((long)g_sprite_y + (long)(int)(sprite * 2));
  x = *(int *)((long)g_sprite_x + (long)(int)(sprite * 2)) >> 4;
  y = *(int *)((long)g_sprite_y + (long)(int)(sprite * 2)) >> 4;
  if (sprite == SPRITE_AIRPLANE) {
    send_disaster_message(MSG_PLANE_CRASH,x,y);
  }
  if (sprite == SPRITE_SHIP) {
    send_disaster_message(MSG_SHIPWRECK,x,y);
  }
  if (sprite == SPRITE_TRAIN) {
    send_disaster_message(MSG_TRAIN_CRASH,x,y);
  }
  if (sprite == SPRITE_HELICOPTER) {
    send_disaster_message(MSG_HELICOPTER_CRASH,x,y);
  }
  play_sfx(SND_EXPLOSION);
  return;
}

int get_sprite_dist(int x1,int y1,int x2,int y2)

{
  int iVar1;
  int iVar2;
  
  if (x2 < x1) {
    iVar1 = x1 - x2;
  }
  else {
    iVar1 = x2 - x1;
  }
  if (y2 < y1) {
    iVar2 = y1 - y2;
  }
  else {
    iVar2 = y2 - y1;
  }
  return iVar2 + iVar1;
}

BOOL check_sprite_collision(SPRITE_TYPE sprite1,SPRITE_TYPE sprite2)

{
  int iVar1;
  BOOL BVar2;
  
  if ((*(int *)((long)g_sprite_frame + (long)(int)(sprite1 * 2)) == 0) ||
     (*(int *)((long)g_sprite_frame + (long)(int)(sprite2 * 2)) == 0)) {
    BVar2 = NO;
  }
  else {
    iVar1 = get_sprite_dist(*(int *)((long)g_sprite_x + (long)(int)(sprite1 * 2)),
                            *(int *)((long)g_sprite_y + (long)(int)(sprite1 * 2)),
                            *(int *)((long)g_sprite_x + (long)(int)(sprite2 * 2)),
                            *(int *)((long)g_sprite_y + (long)(int)(sprite2 * 2)));
    BVar2 = (byte)-(iVar1 < 30) & YES;
  }
  return BVar2;
}

/* Steps 'dir' one notch toward 'target_dir' (shortest rotation), wrapping the 8-way compass 1..8
   (1=N,2=NE,3=E,4=SE,5=S,6=SW,7=W,8=NW; indexes ship/heli/plane _dx/_dy[9]). Used by
   do_ship_sprite/update_airplane/update_helicopter. */

SPRITE_DIR8 turn_toward_dir(SPRITE_DIR8 dir,SPRITE_DIR8 target_dir)

{
  if (dir != target_dir) {
    if ((int)dir < (int)target_dir) {
      if ((int)(target_dir - dir) < 4) {
        dir = dir + DIR8_N;
      }
      else {
        dir = dir - DIR8_N;
      }
    }
    else if ((int)(dir - target_dir) < 4) {
      dir = dir - DIR8_N;
    }
    else {
      dir = dir + DIR8_N;
    }
    if (8 < (int)dir) {
      dir = DIR8_N;
    }
    if ((int)dir < 1) {
      dir = DIR8_NW;
    }
  }
  return dir;
}

void destroy_tile_at(uint x,uint y)

{
  TILE_TYPE *pTVar1;
  TILE_TYPE tile;
  uint x_00;
  uint y_00;
  BOOL BVar2;
  TILE_TYPE TVar3;
  
  x_00 = x >> 4;
  y_00 = y >> 4;
  if ((x_00 < 0x78) && (y_00 < 100)) {
    pTVar1 = (TILE_TYPE *)(*(long *)((long)map_col_ptrs + (ulong)(x_00 << 2)) + (ulong)(y_00 << 1));
    TVar3 = *pTVar1;
    tile = TVar3 & 0x3ff;
    if (LASTRIVEDGE < tile) {
      if ((TVar3 & 0x2000) == DIRT) {
        if ((LASTFIRE < tile) && (tile < (HBRIDGE|WOODS))) {
          *pTVar1 = RIVER;
        }
      }
      else {
        if ((TVar3 & 0x400) != DIRT) {
          fire_zone(x_00,y_00,TVar3);
          if (RZB < tile) {
            g_sprite_frame[7] = 1;
            g_sprite_x[7] = x;
            g_sprite_y[7] = y;
          }
        }
        BVar2 = is_transit_tile(tile);
        if (BVar2 == NO) {
          TVar3 = 0x1b5c;
        }
        else {
          TVar3 = RIVER;
        }
        *pTVar1 = TVar3;
      }
    }
  }
  return;
}

BOOL is_transit_tile(TILE_TYPE tile)

{
  BOOL BVar1;
  
  if ((((tile == BRWH) || (tile == BRWV)) || (tile == HPOWER)) ||
     (((tile == VPOWER || (tile == HRAIL)) || (tile == VRAIL)))) {
    BVar1 = YES;
  }
  else {
    BVar1 = NO;
  }
  return BVar1;
}

void make_explosion_at(int x,int y)

{
  uint uVar1;
  int iVar2;
  int iVar3;
  short sVar4;
  
  iVar2 = x >> 4;
  iVar3 = y >> 4;
  if ((((iVar2 < 0x78) && (iVar3 < 100)) && (-1 < iVar2)) && (-1 < iVar3)) {
    uVar1 = *(uint *)(*(long *)((long)map_col_ptrs + (long)(iVar2 << 2)) + (long)(iVar3 * 2));
    if ((((uVar1 & 0x2000) != 0) || ((uVar1 & 0x3ff) == 0)) && ((uVar1 & 0x400) == 0)) {
      sVar4 = Rand(3);
      *(short *)(*(long *)((long)map_col_ptrs + (long)(iVar2 << 2)) + (long)(iVar3 * 2)) =
           sVar4 + 0x838;
    }
  }
  return;
}

BOOL is_rail_tile(TILE_TYPE tile)

{
  BOOL BVar1;
  
  if (((int)tile < 0xe0) || (0xef < (int)tile)) {
    if ((tile == RAILHPOWERV) || (tile == RAILVPOWERH)) {
      BVar1 = YES;
    }
    else {
      BVar1 = NO;
    }
  }
  else {
    BVar1 = YES;
  }
  return BVar1;
}

TILE_TYPE get_tile_at_pixel(uint x,uint y)

{
  TILE_TYPE TVar1;
  
  if ((x >> 4 < 0x78) && (y >> 4 < 100)) {
    TVar1 = *(TILE_TYPE *)
             (*(long *)((long)map_col_ptrs + (ulong)((x >> 4) << 2)) + (ulong)((y >> 4) << 1)) &
            0x3ff;
  }
  else {
    TVar1 = UNKNOWN;
  }
  return TVar1;
}

void generate_train(int x,int y)

{
  if ((g_sprite_frame[1] == 0) && (0x14 < total_pop_census)) {
    g_train_dir = TRAIN_DIR_STOPPED;
    g_sprite_x[1] = x * 0x10 + 6;
    g_sprite_y[1] = y * 0x10 + 6;
    g_sprite_frame[1] = 1;
  }
  return;
}

void make_tornado(void)

{
  short sVar1;
  
  if (g_sprite_frame[6] == 0) {
    sVar1 = Rand2(1000);
    g_sprite_x[6] = sVar1 + 400;
    sVar1 = Rand2(600);
    g_sprite_y[6] = sVar1 + 100;
    g_tornado_count = 200;
    g_sprite_frame[6] = 1;
    play_sfx(SND_TORNADO);
    set_disaster_message(MSG_TORNADO,g_sprite_x[6] >> 4,g_sprite_y[6] >> 4);
  }
  return;
}

void generate_helicopter(int x,int y)

{
  if (g_sprite_frame[2] == 0) {
    g_sprite_x[2] = x << 4;
    g_sprite_y[2] = y * 0x10 + 0x1e;
    g_sprite_frame[2] = 5;
    g_chopper_dest_x = Rand2(1000);
    g_chopper_dest_y = Rand2(800);
    g_heli_count = 0x5dc;
    g_heli_dest_x = x << 4;
    g_heli_home_y = y << 4;
    g_heli_traffic_cooldown = 0;
  }
  return;
}

void generate_airplane(int x,int y)

{
  if (g_sprite_frame[3] == 0) {
    g_sprite_x[3] = x * 0x10;
    g_plane_dest_y = y * 0x10 + 12;
    g_sprite_y[3] = g_plane_dest_y;
    if (x < 101) {
      g_sprite_frame[3] = 0xb;
      g_plane_dest_x = g_sprite_x[3] + 200;
    }
    else {
      g_sprite_x[3] = x * 0x10 + -100;
      g_sprite_frame[3] = 7;
      g_plane_dest_x = x * 0x10 + -300;
    }
  }
  return;
}

void spawn_monster(void)

{
  int iVar1;
  int x;
  int y;
  short sVar2;
  char cVar3;
  int iVar4;
  
  if (g_sprite_frame[5] == 0) {
    for (iVar4 = 0; iVar4 < 300; iVar4 = iVar4 + 1) {
      sVar2 = Rand(100);
      x = sVar2 + 10;
      sVar2 = Rand(0x5a);
      y = sVar2 + 5;
      iVar1 = *(int *)(*(long *)((long)map_col_ptrs + (long)(x * 4)) + (long)(y * 2));
      if ((iVar1 == 2) || (iVar1 == 0x1002)) {
        g_monster_home_x = x * 0x10;
        g_monster_home_y = y * 0x10;
        g_monster_count = 1000;
        g_monster_sound_count = 0;
        g_monster_dest_x = g_pollution_max_loc._0_2_ << 4;
        g_monster_dest_y = g_pollution_max_loc._2_2_ << 4;
        g_monster_home_flag = 0;
        if (x < 0x3d) {
          if (y < 0x33) {
            cVar3 = '\x04';
          }
          else {
            cVar3 = '\x01';
          }
        }
        else if (y < 0x33) {
          cVar3 = '\a';
        }
        else {
          cVar3 = '\n';
        }
        g_sprite_frame[5] = (short)cVar3;
        g_sprite_x[5] = g_monster_home_x;
        g_sprite_y[5] = g_monster_home_y;
        set_disaster_message(MSG_NOTICE_MONSTER,x,y);
        return;
      }
    }
  }
  return;
}

void make_air_crash(void)

{
  short sVar1;
  
  if (g_sprite_frame[3] == 0) {
    sVar1 = Rand2(1520);
    g_sprite_x[7] = sVar1 + 200;
    sVar1 = Rand2(1200);
    g_sprite_y[7] = sVar1 + 200;
    g_sprite_frame[7] = 1;
    set_disaster_message(MSG_PLANE_CRASH,g_sprite_x[7] >> 4,g_sprite_y[7] >> 4);
  }
  else {
    do_sprite_crash(SPRITE_AIRPLANE);
  }
  return;
}

void spawn_ship(void)

{
  short sVar1;
  int iVar2;
  short *psVar3;
  int *piVar4;
  
  sVar1 = Rand(3);
  if (sVar1 == 0) {
    psVar3 = map_col_ptrs[4];
    for (iVar2 = 4; iVar2 < 0x76; iVar2 = iVar2 + 1) {
      if (*psVar3 == 4) {
        spawn_sprite(iVar2,0,5);
        return;
      }
      psVar3 = psVar3 + 100;
    }
  }
  sVar1 = Rand(3);
  if (sVar1 == 0) {
    psVar3 = map_col_ptrs[0];
    for (iVar2 = 1; psVar3 = psVar3 + 1, iVar2 < 0x62; iVar2 = iVar2 + 1) {
      if (*psVar3 == 4) {
        spawn_sprite(0,iVar2,3);
        return;
      }
    }
  }
  sVar1 = Rand(3);
  if (sVar1 == 0) {
    piVar4 = map_col_ptrs[4] + 99;
    for (iVar2 = 4; iVar2 < 0x76; iVar2 = iVar2 + 1) {
      if (*piVar4 == 4) {
        spawn_sprite(iVar2,99,1);
        return;
      }
      piVar4 = piVar4 + 100;
    }
  }
  sVar1 = Rand(3);
  if (sVar1 == 0) {
    psVar3 = map_col_ptrs[0x77];
    for (iVar2 = 1; psVar3 = psVar3 + 1, iVar2 < 0x62; iVar2 = iVar2 + 1) {
      if (*psVar3 == 4) {
        spawn_sprite(0x77,iVar2,7);
        return;
      }
    }
  }
  return;
}

void spawn_sprite(int x,int y,short dir)

{
  g_sprite_x[4] = x << 4;
  g_sprite_y[4] = y << 4;
  g_sprite_frame[4] = dir;
  g_ship_new_dir = dir;
  g_ship_sound_count = 0;
  g_ship_avoid_dir = DIR8_NW|DIR8_NE;
  g_ship_count = 1;
  return;
}

/* draw_all_sprites: composites every active sprite into the map offscreen each frame. For each slot
   with g_sprite_frame[type] != 0 calls draw_sprite(type, frame, g_sprite_x[type], g_sprite_y[type])
   in draw order ship, train, explosion, monster, tornado, helicopter (+play_sprite_sound2),
   airplane, bus. Slots indexed by SPRITE_TYPE
   (1=train,2=helicopter,3=airplane,4=ship,5=monster,6=tornado,7=explosion). */

void draw_all_sprites(void)

{
  int extraout_D0w;
  
  if (g_sprite_frame[4] != 0) {
    draw_sprite(SPRITE_SHIP,g_sprite_frame[4],g_sprite_x[4],g_sprite_y[4]);
  }
  if (g_sprite_frame[1] != 0) {
    draw_sprite(SPRITE_TRAIN,g_sprite_frame[1],g_sprite_x[1],g_sprite_y[1]);
  }
  if (g_sprite_frame[7] != 0) {
    draw_sprite(SPRITE_EXPLOSION,g_sprite_frame[7],g_sprite_x[7],g_sprite_y[7]);
  }
  if (g_sprite_frame[5] != 0) {
    draw_sprite(SPRITE_MONSTER,g_sprite_frame[5],g_sprite_x[5],g_sprite_y[5]);
  }
  if (g_sprite_frame[6] != 0) {
    draw_sprite(SPRITE_TORNADO,g_sprite_frame[6],g_sprite_x[6],g_sprite_y[6]);
  }
  if (g_sprite_frame[2] != 0) {
    draw_sprite(SPRITE_HELICOPTER,g_sprite_frame[2],g_sprite_x[2],g_sprite_y[2]);
    if (extraout_D0w == 0) {
      play_helicopter_sound2();
    }
    else {
      play_helicopter_sound();
    }
  }
  if (g_sprite_frame[3] != 0) {
    draw_sprite(SPRITE_AIRPLANE,g_sprite_frame[3],g_sprite_x[3],g_sprite_y[3]);
  }
  return;
}

void draw_sprite_map_markers(void)

{
  if (g_sprite_frame[4] != 0) {
    draw_map_icon8(g_minimap_bitmap,MAP_ICON_SHIP,g_sprite_x[4] >> 7,g_sprite_y[4] >> 4);
  }
  if (g_sprite_frame[1] != 0) {
    draw_map_icon8(g_minimap_bitmap,MAP_ICON_TRAIN,g_sprite_x[1] >> 7,g_sprite_y[1] >> 4);
  }
  if (g_sprite_frame[7] != 0) {
    draw_map_icon8(g_minimap_bitmap,MAP_ICON_EXPLOSION,g_sprite_x[7] >> 7,g_sprite_y[7] >> 4);
  }
  if (g_sprite_frame[5] != 0) {
    draw_map_icon8(g_minimap_bitmap,MAP_ICON_MONSTER,g_sprite_x[5] >> 7,g_sprite_y[5] >> 4);
  }
  if (g_sprite_frame[6] != 0) {
    draw_map_icon8(g_minimap_bitmap,MAP_ICON_TORNADO,g_sprite_x[6] >> 7,g_sprite_y[6] >> 4);
  }
  if (g_sprite_frame[2] != 0) {
    draw_map_icon8(g_minimap_bitmap,MAP_ICON_HELICOPTER,g_sprite_x[2] >> 7,g_sprite_y[2] >> 4);
  }
  if (g_sprite_frame[3] != 0) {
    draw_map_icon8(g_minimap_bitmap,MAP_ICON_AIRPLANE,g_sprite_x[3] >> 7,g_sprite_y[3] >> 4);
  }
  return;
}

void random_init(void)

{
  long lVar1;
  
  lVar1 = xbios(Random);
  g_rand_state = (short)lVar1;
  Rand(10);
  lVar1 = xbios(Random);
  g_rand_state = (short)lVar1;
  return;
}

void send_disaster_message(MSG msg,short x,short y)

{
  if (119 < x) {
    x = 119;
  }
  if (99 < y) {
    y = 99;
  }
  if (g_message == MSG_NONE) {
    g_message = msg;
    g_message_x = x;
    g_message_y = y;
  }
  return;
}

void set_disaster_message(MSG msg,short x,short y)

{
  if (0x77 < x) {
    x = 0x77;
  }
  if (99 < y) {
    y = 99;
  }
  g_message = msg;
  g_message_x = x;
  g_message_y = y;
  return;
}

void draw_sprite(SPRITE_TYPE type,short frame,short x,short y)

{
  SPRITE_FRAME *src;
  short sVar1;
  int iVar2;
  BOOL BVar3;
  GRECT *pGVar4;
  GRECT *pGVar5;
  GRECT local_1c;
  GRECT local_14;
  GRECT local_c;
  
  if ((0 < frame) && ((type != SPRITE_TRAIN || (frame != 5)))) {
    src = *(SPRITE_FRAME **)
           (*(long *)((long)g_sprite_table + (long)(int)(type << 2)) + (long)(frame << 2));
    local_c.g_x = (x >> 1) - (src->w >> 1);
    local_c.g_y = (y >> 1) - (src->h >> 1);
    local_c.g_w = src->w;
    local_c.g_h = src->h;
    local_14.g_x = g_map_cursor << 3;
    local_14.g_y = g_map_view_y << 3;
    local_14.g_w = g_map_view_w << 3;
    local_14.g_h = g_map_view_h << 3;
    iVar2 = 1;
    pGVar4 = &local_1c;
    pGVar5 = &local_c;
    do {
      sVar1 = pGVar5->g_y;
      pGVar4->g_x = pGVar5->g_x;
      pGVar4->g_y = sVar1;
      iVar2 = iVar2 + -1;
      pGVar4 = (GRECT *)&pGVar4->g_w;
      pGVar5 = (GRECT *)&pGVar5->g_w;
    } while (iVar2 != -1);
    BVar3 = rc_intersect(&local_14,&local_c);
    if (BVar3 != NO) {
      BVar3 = rect_equal(&local_1c,&local_c);
      if (BVar3 == NO) {
        local_c.g_x = local_c.g_x - local_14.g_x;
        local_c.g_y = local_c.g_y - local_14.g_y;
        local_1c.g_x = local_1c.g_x - local_14.g_x;
        local_1c.g_y = local_1c.g_y - local_14.g_y;
        blit_offscreen_masked(src,&local_c.g_x,&local_1c);
      }
      else {
        local_c.g_x = local_c.g_x - local_14.g_x;
        local_c.g_y = local_c.g_y - local_14.g_y;
        blit_offscreen(src,(ushort *)&local_c);
      }
    }
  }
  return;
}

/* blit_offscreen(short *src_desc, ushort *pos): composite a sprite into the map offscreen buffer
   g_map_offscreen@0x824d8 (256x160, 4-plane, 128 bytes/row) with COLOR-0 = transparent
   (SELF-MASKED, no separate mask plane). src_desc={short width; short height; void *pixels};
   pos={x,y}. Dest word = offscreen + y*128 + (x & ~15)/2. Per 16px column: load the 4 sprite
   plane-words {D3,D4}, build coverage = ~((D3|D4) | wordswap(D3|D4)) so any pixel whose planes are
   not all-0 is opaque; write dst=(dst & ~coverage) | sprite. x&15==0 uses straight word writes;
   unaligned path @0x42224 bit-shifts. Called by draw_sprite for a sprite fully inside the map view.
    */

void blit_offscreen(SPRITE_FRAME *src,ushort *pos)

{
  ulong uVar1;
  int iVar2;
  ulong uVar3;
  ulong uVar4;
  ulong uVar5;
  int iVar6;
  int iVar7;
  ulong uVar8;
  ulong uVar9;
  ulong uVar10;
  ulong uVar11;
  ulong uVar12;
  ulong uVar13;
  uint uVar14;
  uint uVar15;
  uint *puVar16;
  uint *puVar17;
  ulong *puVar18;
  ulong *puVar19;
  ulong *puVar20;
  ulong *puVar21;
  ulong *puVar22;
  ulong *puVar23;
  ulong *puVar24;
  
  puVar20 = (ulong *)((long)g_map_offscreen +
                     (long)((int)(*pos & 0xfff0) >> 1) + (long)(int)(pos[1] << 7));
  iVar7 = src->h + -1;
  puVar18 = (ulong *)src->pixels;
  uVar14 = *pos & 0xf;
  uVar5 = (ulong)uVar14;
  if (uVar14 == 0) {
    iVar2 = src->w + -1 >> 4;
    iVar6 = iVar2;
    puVar23 = puVar20;
    do {
      do {
        uVar8 = *puVar18;
        uVar10 = puVar18[1];
        puVar18 = puVar18 + 2;
        uVar5 = uVar10 | uVar8;
        uVar5 = ~(uVar5 << 0x10 | uVar5 >> 0x10 | uVar5);
        *puVar20 = uVar5 & *puVar20;
        puVar22 = puVar20 + 1;
        *puVar20 = uVar8 | *puVar20;
        *puVar22 = uVar5 & *puVar22;
        puVar20 = puVar20 + 2;
        *puVar22 = uVar10 | *puVar22;
        iVar6 = iVar6 + -1;
      } while (iVar6 != -1);
      puVar20 = puVar23 + 0x20;
      iVar7 = iVar7 + -1;
      iVar6 = iVar2;
      puVar23 = puVar20;
    } while (iVar7 != -1);
  }
  else if ((char)src->w == '\x10') {
    if (uVar14 < 8) {
      do {
        uVar14 = *(uint *)puVar18;
        puVar23 = puVar18 + 1;
        uVar4 = *puVar18;
        puVar16 = (uint *)((long)puVar18 + 6);
        puVar18 = puVar18 + 2;
        uVar8 = (ulong)uVar14 << 0x20 - uVar5;
        uVar9 = uVar8 | uVar14 >> uVar5;
        uVar10 = (ulong)(uint)uVar4 << 0x20 - uVar5;
        uVar11 = uVar10 | (uint)uVar4 >> uVar5;
        uVar4 = (ulong)*(uint *)puVar23 << 0x20 - uVar5;
        uVar12 = uVar4 | *(uint *)puVar23 >> uVar5;
        uVar1 = (ulong)*puVar16 << 0x20 - uVar5;
        uVar13 = uVar1 | *puVar16 >> uVar5;
        uVar3 = ~(uVar13 | uVar12 | uVar11 | uVar9);
        uVar14 = (uint)uVar3;
        *(uint *)puVar20 = uVar14 & *(uint *)puVar20;
        puVar16 = (uint *)((long)puVar20 + 2);
        *(uint *)puVar20 = (uint)uVar9 | *(uint *)puVar20;
        *puVar16 = uVar14 & *puVar16;
        puVar23 = puVar20 + 1;
        *puVar16 = (uint)uVar11 | *puVar16;
        *(uint *)puVar23 = uVar14 & *(uint *)puVar23;
        puVar16 = (uint *)((long)puVar20 + 6);
        *(uint *)puVar23 = (uint)uVar12 | *(uint *)puVar23;
        *puVar16 = uVar14 & *puVar16;
        puVar23 = puVar20 + 2;
        *puVar16 = (uint)uVar13 | *puVar16;
        uVar14 = (uint)(uVar3 >> 0x10);
        *(uint *)puVar23 = uVar14 & *(uint *)puVar23;
        puVar16 = (uint *)((long)puVar20 + 10);
        *(uint *)puVar23 = (uint)(uVar8 >> 0x10) | *(uint *)puVar23;
        *puVar16 = uVar14 & *puVar16;
        puVar23 = puVar20 + 3;
        *puVar16 = (uint)(uVar10 >> 0x10) | *puVar16;
        *(uint *)puVar23 = uVar14 & *(uint *)puVar23;
        puVar16 = (uint *)((long)puVar20 + 0xe);
        *(uint *)puVar23 = (uint)(uVar4 >> 0x10) | *(uint *)puVar23;
        *puVar16 = uVar14 & *puVar16;
        *puVar16 = (uint)(uVar1 >> 0x10) | *puVar16;
        puVar20 = puVar20 + 0x20;
        iVar7 = iVar7 + -1;
      } while (iVar7 != -1);
    }
    else {
      uVar14 = -(uVar14 - 0x10);
      puVar23 = puVar20 + 2;
      do {
        uVar15 = *(uint *)puVar18;
        puVar22 = puVar18 + 1;
        uVar8 = *puVar18;
        puVar16 = (uint *)((long)puVar18 + 6);
        puVar18 = puVar18 + 2;
        uVar5 = (ulong)uVar15 << (uVar14 & 0x3f);
        uVar8 = (ulong)(uint)uVar8 << (uVar14 & 0x3f);
        uVar10 = (ulong)*(uint *)puVar22 << (uVar14 & 0x3f);
        uVar4 = (ulong)*puVar16 << (uVar14 & 0x3f);
        uVar1 = ~(uVar4 | uVar10 | uVar8 | uVar5);
        uVar15 = (uint)uVar1;
        *(uint *)puVar23 = uVar15 & *(uint *)puVar23;
        puVar16 = (uint *)((long)puVar23 + 2);
        *(uint *)puVar23 = (uint)uVar5 | *(uint *)puVar23;
        *puVar16 = uVar15 & *puVar16;
        puVar22 = puVar23 + 1;
        *puVar16 = (uint)uVar8 | *puVar16;
        *(uint *)puVar22 = uVar15 & *(uint *)puVar22;
        puVar16 = (uint *)((long)puVar23 + 6);
        *(uint *)puVar22 = (uint)uVar10 | *(uint *)puVar22;
        *puVar16 = uVar15 & *puVar16;
        *puVar16 = (uint)uVar4 | *puVar16;
        uVar15 = (uint)(uVar1 >> 0x10);
        *(uint *)puVar20 = uVar15 & *(uint *)puVar20;
        puVar16 = (uint *)((long)puVar20 + 2);
        *(uint *)puVar20 = (uint)(uVar5 >> 0x10) | *(uint *)puVar20;
        *puVar16 = uVar15 & *puVar16;
        puVar22 = puVar20 + 1;
        *puVar16 = (uint)(uVar8 >> 0x10) | *puVar16;
        *(uint *)puVar22 = uVar15 & *(uint *)puVar22;
        puVar16 = (uint *)((long)puVar20 + 6);
        *(uint *)puVar22 = (uint)(uVar10 >> 0x10) | *(uint *)puVar22;
        *puVar16 = uVar15 & *puVar16;
        *puVar16 = (uint)(uVar4 >> 0x10) | *puVar16;
        puVar20 = puVar20 + 0x20;
        puVar23 = puVar23 + 0x20;
        iVar7 = iVar7 + -1;
      } while (iVar7 != -1);
    }
  }
  else if (uVar14 < 8) {
    do {
      puVar23 = puVar18 + 2;
      uVar8 = (ulong)*(uint *)puVar18 << 0x20 - uVar5;
      uVar9 = uVar8 | *(uint *)puVar18 >> uVar5;
      uVar10 = (ulong)(uint)*puVar18 << 0x20 - uVar5;
      uVar11 = uVar10 | (uint)*puVar18 >> uVar5;
      uVar4 = (ulong)*(uint *)(puVar18 + 1) << 0x20 - uVar5;
      uVar12 = uVar4 | *(uint *)(puVar18 + 1) >> uVar5;
      uVar1 = (ulong)*(uint *)((long)puVar18 + 6) << 0x20 - uVar5;
      uVar13 = uVar1 | *(uint *)((long)puVar18 + 6) >> uVar5;
      uVar3 = ~(uVar13 | uVar12 | uVar11 | uVar9);
      uVar14 = (uint)uVar3;
      *(uint *)puVar20 = uVar14 & *(uint *)puVar20;
      puVar16 = (uint *)((long)puVar20 + 2);
      *(uint *)puVar20 = (uint)uVar9 | *(uint *)puVar20;
      *puVar16 = uVar14 & *puVar16;
      puVar22 = puVar20 + 1;
      *puVar16 = (uint)uVar11 | *puVar16;
      *(uint *)puVar22 = uVar14 & *(uint *)puVar22;
      puVar16 = (uint *)((long)puVar20 + 6);
      *(uint *)puVar22 = (uint)uVar12 | *(uint *)puVar22;
      *puVar16 = uVar14 & *puVar16;
      puVar22 = puVar20 + 2;
      *puVar16 = (uint)uVar13 | *puVar16;
      uVar14 = (uint)(uVar3 >> 0x10);
      *(uint *)puVar22 = uVar14 & *(uint *)puVar22;
      puVar16 = (uint *)((long)puVar20 + 10);
      *(uint *)puVar22 = (uint)(uVar8 >> 0x10) | *(uint *)puVar22;
      *puVar16 = uVar14 & *puVar16;
      puVar22 = puVar20 + 3;
      *puVar16 = (uint)(uVar10 >> 0x10) | *puVar16;
      *(uint *)puVar22 = uVar14 & *(uint *)puVar22;
      puVar16 = (uint *)((long)puVar20 + 0xe);
      *(uint *)puVar22 = (uint)(uVar4 >> 0x10) | *(uint *)puVar22;
      *puVar16 = uVar14 & *puVar16;
      puVar19 = puVar20 + 4;
      *puVar16 = (uint)(uVar1 >> 0x10) | *puVar16;
      puVar16 = (uint *)((long)puVar18 + 10);
      puVar22 = puVar18 + 3;
      puVar17 = (uint *)((long)puVar18 + 0xe);
      puVar18 = puVar18 + 4;
      uVar8 = (ulong)*(uint *)puVar23 << 0x20 - uVar5;
      uVar9 = uVar8 | *(uint *)puVar23 >> uVar5;
      uVar10 = (ulong)*puVar16 << 0x20 - uVar5;
      uVar11 = uVar10 | *puVar16 >> uVar5;
      uVar4 = (ulong)*(uint *)puVar22 << 0x20 - uVar5;
      uVar12 = uVar4 | *(uint *)puVar22 >> uVar5;
      uVar1 = (ulong)*puVar17 << 0x20 - uVar5;
      uVar13 = uVar1 | *puVar17 >> uVar5;
      uVar3 = ~(uVar13 | uVar12 | uVar11 | uVar9);
      puVar23 = puVar20 + 2;
      uVar14 = (uint)uVar3;
      *(uint *)puVar23 = uVar14 & *(uint *)puVar23;
      puVar16 = (uint *)((long)puVar20 + 10);
      *(uint *)puVar23 = (uint)uVar9 | *(uint *)puVar23;
      *puVar16 = uVar14 & *puVar16;
      puVar23 = puVar20 + 3;
      *puVar16 = (uint)uVar11 | *puVar16;
      *(uint *)puVar23 = uVar14 & *(uint *)puVar23;
      puVar16 = (uint *)((long)puVar20 + 0xe);
      *(uint *)puVar23 = (uint)uVar12 | *(uint *)puVar23;
      *puVar16 = uVar14 & *puVar16;
      *puVar16 = (uint)uVar13 | *puVar16;
      uVar14 = (uint)(uVar3 >> 0x10);
      *(uint *)puVar19 = uVar14 & *(uint *)puVar19;
      puVar16 = (uint *)((long)puVar20 + 0x12);
      *(uint *)puVar19 = (uint)(uVar8 >> 0x10) | *(uint *)puVar19;
      *puVar16 = uVar14 & *puVar16;
      puVar23 = puVar20 + 5;
      *puVar16 = (uint)(uVar10 >> 0x10) | *puVar16;
      *(uint *)puVar23 = uVar14 & *(uint *)puVar23;
      puVar16 = (uint *)((long)puVar20 + 0x16);
      *(uint *)puVar23 = (uint)(uVar4 >> 0x10) | *(uint *)puVar23;
      *puVar16 = uVar14 & *puVar16;
      *puVar16 = (uint)(uVar1 >> 0x10) | *puVar16;
      puVar20 = puVar20 + 0x20;
      iVar7 = iVar7 + -1;
    } while (iVar7 != -1);
  }
  else {
    uVar14 = -(uVar14 - 0x10);
    puVar23 = puVar20 + 2;
    do {
      puVar22 = puVar18 + 2;
      uVar5 = (ulong)*(uint *)puVar18 << (uVar14 & 0x3f);
      uVar8 = (ulong)(uint)*puVar18 << (uVar14 & 0x3f);
      uVar10 = (ulong)*(uint *)(puVar18 + 1) << (uVar14 & 0x3f);
      uVar4 = (ulong)*(uint *)((long)puVar18 + 6) << (uVar14 & 0x3f);
      uVar1 = ~(uVar4 | uVar10 | uVar8 | uVar5);
      uVar15 = (uint)uVar1;
      *(uint *)puVar23 = uVar15 & *(uint *)puVar23;
      puVar16 = (uint *)((long)puVar23 + 2);
      *(uint *)puVar23 = (uint)uVar5 | *(uint *)puVar23;
      *puVar16 = uVar15 & *puVar16;
      puVar19 = puVar23 + 1;
      *puVar16 = (uint)uVar8 | *puVar16;
      *(uint *)puVar19 = uVar15 & *(uint *)puVar19;
      puVar16 = (uint *)((long)puVar23 + 6);
      *(uint *)puVar19 = (uint)uVar10 | *(uint *)puVar19;
      *puVar16 = uVar15 & *puVar16;
      puVar24 = puVar23 + 2;
      *puVar16 = (uint)uVar4 | *puVar16;
      uVar15 = (uint)(uVar1 >> 0x10);
      *(uint *)puVar20 = uVar15 & *(uint *)puVar20;
      puVar16 = (uint *)((long)puVar20 + 2);
      *(uint *)puVar20 = (uint)(uVar5 >> 0x10) | *(uint *)puVar20;
      *puVar16 = uVar15 & *puVar16;
      puVar19 = puVar20 + 1;
      *puVar16 = (uint)(uVar8 >> 0x10) | *puVar16;
      *(uint *)puVar19 = uVar15 & *(uint *)puVar19;
      puVar16 = (uint *)((long)puVar20 + 6);
      *(uint *)puVar19 = (uint)(uVar10 >> 0x10) | *(uint *)puVar19;
      *puVar16 = uVar15 & *puVar16;
      puVar21 = puVar20 + 2;
      *puVar16 = (uint)(uVar4 >> 0x10) | *puVar16;
      puVar16 = (uint *)((long)puVar18 + 10);
      puVar19 = puVar18 + 3;
      puVar17 = (uint *)((long)puVar18 + 0xe);
      puVar18 = puVar18 + 4;
      uVar5 = (ulong)*(uint *)puVar22 << (uVar14 & 0x3f);
      uVar8 = (ulong)*puVar16 << (uVar14 & 0x3f);
      uVar10 = (ulong)*(uint *)puVar19 << (uVar14 & 0x3f);
      uVar4 = (ulong)*puVar17 << (uVar14 & 0x3f);
      uVar1 = ~(uVar4 | uVar10 | uVar8 | uVar5);
      uVar15 = (uint)uVar1;
      *(uint *)puVar24 = uVar15 & *(uint *)puVar24;
      puVar16 = (uint *)((long)puVar23 + 10);
      *(uint *)puVar24 = (uint)uVar5 | *(uint *)puVar24;
      *puVar16 = uVar15 & *puVar16;
      puVar22 = puVar23 + 3;
      *puVar16 = (uint)uVar8 | *puVar16;
      *(uint *)puVar22 = uVar15 & *(uint *)puVar22;
      puVar16 = (uint *)((long)puVar23 + 0xe);
      *(uint *)puVar22 = (uint)uVar10 | *(uint *)puVar22;
      *puVar16 = uVar15 & *puVar16;
      *puVar16 = (uint)uVar4 | *puVar16;
      uVar15 = (uint)(uVar1 >> 0x10);
      *(uint *)puVar21 = uVar15 & *(uint *)puVar21;
      puVar16 = (uint *)((long)puVar20 + 10);
      *(uint *)puVar21 = (uint)(uVar5 >> 0x10) | *(uint *)puVar21;
      *puVar16 = uVar15 & *puVar16;
      puVar22 = puVar20 + 3;
      *puVar16 = (uint)(uVar8 >> 0x10) | *puVar16;
      *(uint *)puVar22 = uVar15 & *(uint *)puVar22;
      puVar16 = (uint *)((long)puVar20 + 0xe);
      *(uint *)puVar22 = (uint)(uVar10 >> 0x10) | *(uint *)puVar22;
      *puVar16 = uVar15 & *puVar16;
      *puVar16 = (uint)(uVar4 >> 0x10) | *puVar16;
      puVar20 = puVar20 + 0x20;
      puVar23 = puVar23 + 0x20;
      iVar7 = iVar7 + -1;
    } while (iVar7 != -1);
  }
  return;
}

/* blit_offscreen_masked(src_desc, sprite_bmp, GRECT *clip): CLIPPED variant of blit_offscreen. Same
   color-0 self-masked sprite composite into g_map_offscreen, but handles sprites that straddle the
   offscreen edges. The clip rect {x,y,w,h} (arg3) drives edge handling: negative x/y clip the
   source at the left/top (negate, advance the source pointer, set D7 edge flags), while positive
   offsets position it; width/height bound the copy. Called by draw_sprite when a moving sprite is
   partially outside the visible map area. */

void blit_offscreen_masked(SPRITE_FRAME *src,short *pos,GRECT *clip)

{
  ushort uVar1;
  ushort uVar2;
  ushort uVar3;
  ushort uVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  int iVar8;
  uint uVar9;
  undefined4 uVar10;
  uint uVar11;
  undefined4 uVar12;
  uint uVar13;
  undefined4 uVar14;
  uint uVar15;
  undefined4 uVar16;
  int iVar17;
  int iVar18;
  ulong uVar19;
  ulong uVar20;
  ushort *puVar21;
  ushort *puVar22;
  uint *puVar23;
  uint *puVar24;
  uint *puVar25;
  ushort *puVar26;
  ushort *puVar27;
  
  uVar19 = 0;
  puVar27 = g_map_offscreen;
  puVar26 = src->pixels;
  iVar17 = (clip->g_w + -1 >> 4) + 1;
  uVar6 = iVar17 * 8;
  iVar8 = clip->g_x;
  if (iVar8 < 0) {
    uVar19 = 0x80000000;
    iVar8 = (-1 - iVar8 >> 4) + 1;
    iVar17 = iVar17 - iVar8;
    puVar26 = (ushort *)((ulong)(uint)(iVar8 * 8) + (long)puVar26);
  }
  else {
    puVar27 = (ushort *)((long)g_map_offscreen + (ulong)(iVar8 >> 1 & 0xfff8));
  }
  iVar8 = clip->g_y;
  if (iVar8 < 0) {
    puVar26 = (ushort *)((ulong)uVar6 * (ulong)(uint)-iVar8 + (long)puVar26);
  }
  else {
    puVar27 = (ushort *)((long)(iVar8 << 7) + (long)puVar27);
  }
  uVar5 = clip->g_x & 0xf;
  uVar20 = uVar19 | 0x40;
  if ((0x100 < src->w + clip->g_x) && (iVar17 = pos[2] >> 4, uVar20 = uVar19, (pos[2] & 0xfU) != 0))
  {
    iVar17 = iVar17 + 1;
  }
  iVar8 = pos[3] + -1;
  do {
    puVar22 = puVar26;
    puVar25 = puVar27;
    iVar18 = iVar17;
    if ((long)uVar20 < 0) goto LAB_0004252c;
    uVar10 = 0;
    uVar12 = 0;
    uVar14 = 0;
    uVar16 = 0;
    while( true ) {
      uVar9 = (uint)((ulong)uVar10 >> 0x10);
      uVar11 = (uint)((ulong)uVar12 >> 0x10);
      uVar13 = (uint)((ulong)uVar14 >> 0x10);
      uVar15 = (uint)((ulong)uVar16 >> 0x10);
      iVar18 = iVar18 + -1;
      if (iVar18 == -1) break;
      uVar1 = *puVar22;
      uVar2 = puVar22[1];
      puVar21 = puVar22 + 3;
      uVar3 = puVar22[2];
      puVar22 = puVar22 + 4;
      uVar4 = *puVar21;
      uVar7 = ~(uint)((CONCAT22(uVar15,uVar4) |
                      CONCAT22(uVar13,uVar3) | CONCAT22(uVar11,uVar2) | CONCAT22(uVar9,uVar1)) >>
                     uVar5);
      *puVar25 = uVar7 & *puVar25;
      puVar23 = puVar25 + 1;
      *puVar25 = (uint)(CONCAT22(uVar9,uVar1) >> uVar5) | *puVar25;
      *puVar23 = uVar7 & *puVar23;
      puVar24 = puVar25 + 2;
      *puVar23 = (uint)(CONCAT22(uVar11,uVar2) >> uVar5) | *puVar23;
      *puVar24 = uVar7 & *puVar24;
      puVar23 = puVar25 + 3;
      *puVar24 = (uint)(CONCAT22(uVar13,uVar3) >> uVar5) | *puVar24;
      *puVar23 = uVar7 & *puVar23;
      puVar25 = puVar25 + 4;
      *puVar23 = (uint)(CONCAT22(uVar15,uVar4) >> uVar5) | *puVar23;
LAB_0004252c:
      uVar10 = *(undefined4 *)(puVar22 + -4);
      uVar12 = *(undefined4 *)(puVar22 + -3);
      uVar14 = *(undefined4 *)(puVar22 + -2);
      uVar16 = *(undefined4 *)(puVar22 + -1);
    }
    if ((uVar20 & 0x40) != 0) {
      uVar7 = ~(uint)(((ulong)(uVar15 | uVar13 | uVar11 | uVar9) << 0x10) >> uVar5);
      *puVar25 = uVar7 & *puVar25;
      puVar23 = puVar25 + 1;
      *puVar25 = (uint)(((ulong)uVar9 << 0x10) >> uVar5) | *puVar25;
      *puVar23 = uVar7 & *puVar23;
      puVar24 = puVar25 + 2;
      *puVar23 = (uint)(((ulong)uVar11 << 0x10) >> uVar5) | *puVar23;
      *puVar24 = uVar7 & *puVar24;
      puVar25 = puVar25 + 3;
      *puVar24 = (uint)(((ulong)uVar13 << 0x10) >> uVar5) | *puVar24;
      *puVar25 = uVar7 & *puVar25;
      *puVar25 = (uint)(((ulong)uVar15 << 0x10) >> uVar5) | *puVar25;
    }
    puVar27 = puVar27 + 0x40;
    puVar26 = (ushort *)((ulong)uVar6 + (long)puVar26);
    iVar8 = iVar8 + -1;
  } while (iVar8 != -1);
  return;
}

void play_sfx(SOUND_FX effect)

{
  short sVar1;
  
  if (g_sound_enabled != NO) {
    sVar1 = sound_voice_free(0);
    if (sVar1 != 0) {
      play_sound(effect,0);
    }
  }
  return;
}

void play_bulldoze_sound(void)

{
  short sVar1;
  
  if (g_sound_enabled != NO) {
    sVar1 = sound_voice_free(1);
    if (sVar1 != 0) {
      play_sound(SND_BULLDOZE,1);
    }
  }
  return;
}

void play_drag_tick_sound(void)

{
  if (g_sound_enabled != NO) {
    play_sound(SND_HELICOPTER2,1);
  }
  return;
}

void play_helicopter_sound(void)

{
  short sVar1;
  
  if (g_sound_enabled != NO) {
    sVar1 = sound_voice_free(2);
    if (sVar1 != 0) {
      play_sound(SND_HELICOPTER,2);
    }
  }
  return;
}

void play_helicopter_sound2(void)

{
  if (g_sound_enabled != NO) {
    play_sound(SND_HELICOPTER2,2);
  }
  return;
}

/* super_call: runs a routine in supervisor mode (Super(0) ... Super(ssp)) bracketing trap #1 calls.
    */

void sound_stop(void)

{
  __m68k_trap(1);
  sound_silence_super();
  __m68k_trap(1);
  return;
}

void play_sound(SOUND_FX sound,short arg)

{
  __m68k_trap(1);
  sound_load_dispatch();
  __m68k_trap(1);
  return;
}

short sound_voice_free(short voice)

{
  if ((&snd_voice0_active)[voice] != 0) {
    return 0;
  }
  return 1;
}

void sound_vbl(void)

{
  sound_player();
  return;
}

void sound_silence_super(void)

{
  sound_silence();
  return;
}

void sound_load_dispatch(void)

{
  sound_load_voice();
  return;
}

byte sound_player(void)

{
  byte bVar1;
  bool bVar2;
  
  snd_tempo_step = 0;
  bVar1 = mfp_gpip;
  if ((bVar1 & 0x80) == 0) {
    snd_tempo_step = 0x48;
  }
  else {
    bVar1 = vid_sync_mode;
    if ((bVar1 & 2) == 0) {
      snd_tempo_step = 0x2b;
    }
  }
  bVar2 = CARRY1(snd_tempo_step,snd_tempo_accum);
  snd_tempo_accum = snd_tempo_step + snd_tempo_accum;
  bVar1 = snd_tempo_step;
  if (!bVar2) {
    sound_sequencer();
    if (snd_voice0_active != 0) {
      psg_toneA_shadow = g_snd_voice0_tone_lo;
      psg_toneA_hi_shadow = g_snd_voice0_tone_hi;
      if ((g_snd_v0_mixer_ctrl & 8) == 0) {
        psg_noise_shadow = g_snd_noise_period;
      }
      psg_mixer_shadow = g_snd_v0_mixer_ctrl & (psg_mixer_shadow | 9);
      psg_volA_shadow = g_snd_voice0_volume;
    }
    if (snd_voice1_active != 0) {
      psg_toneB_lo_shadow = g_snd_voice1_tone_lo;
      psg_toneB_hi_shadow = g_snd_voice1_tone_hi;
      if ((g_snd_v1_mixer_flags & 8) == 0) {
        psg_noise_shadow = g_snd_noise_period;
      }
      psg_mixer_shadow =
           (g_snd_v1_mixer_flags << 1 | g_snd_v1_mixer_flags >> 7) & (psg_mixer_shadow | 0x12);
      psg_volB_shadow = g_snd_voice1_volume;
    }
    if (snd_voice2_active != 0) {
      psg_toneC_lo_shadow = g_snd_voice2_tone_lo;
      psg_toneC_hi_shadow = g_snd_voice2_tone_hi;
      if ((g_snd_v2_mixer_flags & 8) == 0) {
        psg_noise_shadow = g_snd_noise_period;
      }
      psg_mixer_shadow =
           (g_snd_v2_mixer_flags << 2 | g_snd_v2_mixer_flags >> 6) & (psg_mixer_shadow | 0x24);
      psg_volC_shadow = g_snd_voice2_volume;
    }
    psg_mixer_shadow = psg_mixer_shadow & 0x3f;
    psg_select = 6;
    psg_write = psg_noise_shadow;
    psg_select = 0;
    psg_write = psg_toneA_shadow;
    psg_select = 1;
    psg_write = psg_toneA_hi_shadow;
    psg_select = 8;
    psg_write = psg_volA_shadow;
    psg_select = 2;
    psg_write = psg_toneB_lo_shadow;
    psg_select = 3;
    psg_write = psg_toneB_hi_shadow;
    psg_select = 9;
    psg_write = psg_volB_shadow;
    psg_select = 4;
    psg_write = psg_toneC_lo_shadow;
    psg_select = 5;
    psg_write = psg_toneC_hi_shadow;
    psg_select = 10;
    psg_write = psg_volC_shadow;
    psg_select = 7;
    bVar1 = psg_select;
    psg_write = bVar1 ^ (bVar1 ^ psg_mixer_shadow) & 0x3f;
  }
  return bVar1;
}

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void sound_silence(void)

{
  byte bVar1;
  
  _psg_volA_shadow = 0;
  psg_volC_shadow = 0;
  psg_mixer_shadow = 0x3f;
  _snd_voice0_active = 0;
  psg_select = 7;
  bVar1 = psg_select;
  psg_write = bVar1 | 0x3f;
  psg_select = 8;
  psg_write = 0;
  psg_select = 9;
  psg_write = 0;
  psg_select = 10;
  psg_write = 0;
  return;
}

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void sound_load_voice(void)

{
  char effect;
  int iVar1;
  char voice;
  byte *pbVar2;
  byte *pbVar3;
  
  if (voice == '\0') {
    iVar1 = 0xd;
    pbVar2 = (byte *)((long)*(int *)(snd_instrument_table + effect * 2) + 0x42026);
    pbVar3 = &g_snd_v0_params;
    do {
      *pbVar3 = *pbVar2;
      iVar1 = iVar1 + -1;
      pbVar2 = pbVar2 + 1;
      pbVar3 = pbVar3 + 1;
    } while (iVar1 != -1);
    g_snd_v0_env_counter = g_snd_v0_env_speed;
    _g_snd_voice0_tone_hi = g_snd_v0_tone_init;
    if ((g_snd_v0_mixer_ctrl & 8) == 0) {
      g_snd_noise_period = (byte)g_snd_v0_tone_init;
    }
    g_snd_v0_arp_counter = g_snd_v0_arp_speed;
    g_snd_v0_vibrato_timer = g_snd_v0_vibrato_speed;
    g_snd_v0_env_loop_ptr =
         (char *)((long)*(int *)(snd_pattern_table + (char)g_snd_v0_pattern_idx * 2) + 0x42026);
    g_snd_v0_env_ptr = g_snd_v0_env_loop_ptr;
    g_snd_voice0_volume = *g_snd_v0_env_loop_ptr;
    snd_voice0_active = 1;
    return;
  }
  if (voice == '\x01') {
    iVar1 = 0xd;
    pbVar2 = (byte *)((long)*(int *)(snd_instrument_table + effect * 2) + 0x42026);
    pbVar3 = &g_snd_v1_duration;
    do {
      *pbVar3 = *pbVar2;
      iVar1 = iVar1 + -1;
      pbVar2 = pbVar2 + 1;
      pbVar3 = pbVar3 + 1;
    } while (iVar1 != -1);
    g_snd_v1_porta_timer = g_snd_v1_porta_speed;
    _g_snd_voice1_tone_hi = _g_snd_v1_tone_period_hi;
    if ((g_snd_v1_mixer_flags & 8) == 0) {
      g_snd_noise_period = g_snd_v1_tone_period_lo;
    }
    g_snd_v1_envelope_timer = g_snd_v1_envelope_speed;
    g_snd_v1_vibrato_timer = g_snd_v1_vibrato_speed;
    g_snd_v1_env_loop_ptr =
         (char *)((long)*(int *)(snd_pattern_table + (char)g_snd_v1_envelope_index * 2) + 0x42026);
    g_snd_v1_env_ptr = g_snd_v1_env_loop_ptr;
    g_snd_voice1_volume = *g_snd_v1_env_loop_ptr;
    snd_voice1_active = 1;
    return;
  }
  iVar1 = 0xd;
  pbVar2 = (byte *)((long)*(int *)(snd_instrument_table + effect * 2) + 0x42026);
  pbVar3 = &g_snd_v2_duration;
  do {
    *pbVar3 = *pbVar2;
    iVar1 = iVar1 + -1;
    pbVar2 = pbVar2 + 1;
    pbVar3 = pbVar3 + 1;
  } while (iVar1 != -1);
  g_snd_v2_porta_timer = g_snd_v2_porta_speed;
  _g_snd_voice2_tone_hi = _g_snd_v2_tone_period_hi;
  if ((g_snd_v2_mixer_flags & 8) == 0) {
    g_snd_noise_period = g_snd_v2_tone_period_lo;
  }
  g_snd_v2_envelope_timer = g_snd_v2_envelope_speed;
  g_snd_v2_vibrato_timer = g_snd_v2_vibrato_speed;
  g_snd_v2_pattern_base =
       (char *)((long)*(int *)(snd_pattern_table + (char)g_snd_v2_envelope_index * 2) + 0x42026);
  g_snd_v2_pattern_ptr = g_snd_v2_pattern_base;
  g_snd_voice2_volume = *g_snd_v2_pattern_base;
  snd_voice2_active = 1;
  return;
}

void sound_sequencer(void)

{
  sound_lfsr();
  if (-1 < (char)snd_voice0_active) {
    if (snd_voice0_active != 0) {
      sound_voice1_update();
    }
    if (snd_voice1_active != 0) {
      sound_voice2_update();
    }
    if (snd_voice2_active != 0) {
      sound_voice3_update();
    }
  }
  return;
}

void sound_voice1_update(void)

{
  char *pcVar1;
  byte bVar2;
  char cVar3;
  long unaff_A3;
  bool bVar4;
  
  if ((*(char *)(unaff_A3 + 0x1028) == '\0') && (*(char *)(unaff_A3 + 0x1034) == '\0')) {
    *(undefined1 *)(unaff_A3 + 0x8d0) = 0;
    *(undefined1 *)(unaff_A3 + 0x8bc) = 0;
    return;
  }
  *(char *)(unaff_A3 + 0x1028) = *(char *)(unaff_A3 + 0x1028) + -1;
  if (*(char *)(unaff_A3 + 0x1036) == '\0') {
    if ((*(char *)(unaff_A3 + 0x1034) == '\0') && (*(char *)(unaff_A3 + 0x1031) == '\0'))
    goto LAB_00042b02;
    *(char *)(unaff_A3 + 0x1031) = *(char *)(unaff_A3 + 0x1031) + -1;
    *(byte *)(unaff_A3 + 0x1036) = g_snd_v0_env_speed;
    bVar2 = 0;
    if (g_snd_v0_detune_flag != 0) {
      bVar2 = g_snd_voice_noise[0];
    }
    bVar4 = CARRY1(bVar2,(byte)g_snd_v0_tone_init);
    *(byte *)(unaff_A3 + 0x8c3) = bVar2 + (byte)g_snd_v0_tone_init;
    *(byte *)(unaff_A3 + 0x8c2) = bVar2 + g_snd_v0_tone_init._0_1_ + bVar4;
  }
  *(char *)(unaff_A3 + 0x1036) = *(char *)(unaff_A3 + 0x1036) + -1;
  bVar2 = g_snd_v0_vibrato_speed;
  if (g_snd_v0_vibrato_speed == 0) {
LAB_00042ada:
    if (*(char *)(unaff_A3 + 0x1030) != '\0') {
      if (*(char *)(unaff_A3 + 0x1030) < '\0') {
        *(int *)(unaff_A3 + 0x8c2) = g_snd_v0_pitch_slide + *(int *)(unaff_A3 + 0x8c2);
      }
      else {
        *(int *)(unaff_A3 + 0x8c2) = *(int *)(unaff_A3 + 0x8c2) - g_snd_v0_pitch_slide;
      }
    }
  }
  else {
    cVar3 = *(char *)(unaff_A3 + 0x1038) + -1;
    *(char *)(unaff_A3 + 0x1038) = cVar3;
    if (cVar3 == '\0') {
      *(byte *)(unaff_A3 + 0x1038) = bVar2;
      goto LAB_00042ada;
    }
  }
  if ((*(byte *)(unaff_A3 + 0x102e) & 8) == 0) {
    *(byte *)(unaff_A3 + 0x8c8) = g_snd_voice0_tone_lo;
  }
LAB_00042b02:
  cVar3 = *(char *)(unaff_A3 + 0x1037) + -1;
  *(char *)(unaff_A3 + 0x1037) = cVar3;
  if (cVar3 == '\0') {
    *(byte *)(unaff_A3 + 0x1037) = g_snd_v0_arp_speed;
    cVar3 = *g_snd_v0_env_ptr;
    pcVar1 = g_snd_v0_env_ptr;
    if (cVar3 < '\0') {
      if (cVar3 != -0x80) {
        return;
      }
      cVar3 = *g_snd_v0_env_loop_ptr;
      pcVar1 = g_snd_v0_env_loop_ptr;
    }
    *(char **)(unaff_A3 + 0x103e) = pcVar1 + 1;
    *(char *)(unaff_A3 + 0x8ca) = cVar3;
  }
  return;
}

void sound_voice2_update(void)

{
  char *pcVar1;
  byte bVar2;
  char cVar3;
  long unaff_A3;
  bool bVar4;
  
  if ((*(char *)(unaff_A3 + 0x1042) == '\0') && (*(char *)(unaff_A3 + 0x104e) == '\0')) {
    *(undefined1 *)(unaff_A3 + 0x8d1) = 0;
    *(undefined1 *)(unaff_A3 + 0x8bd) = 0;
    return;
  }
  *(char *)(unaff_A3 + 0x1042) = *(char *)(unaff_A3 + 0x1042) + -1;
  if (*(char *)(unaff_A3 + 0x1050) == '\0') {
    if ((*(char *)(unaff_A3 + 0x104e) == '\0') && (*(char *)(unaff_A3 + 0x104b) == '\0'))
    goto LAB_00042bbc;
    *(char *)(unaff_A3 + 0x104b) = *(char *)(unaff_A3 + 0x104b) + -1;
    *(byte *)(unaff_A3 + 0x1050) = g_snd_v1_porta_speed;
    bVar2 = 0;
    if (g_snd_v1_transpose_enable != 0) {
      bVar2 = g_snd_voice_noise[1];
    }
    bVar4 = CARRY1(bVar2,g_snd_v1_tone_period_lo);
    *(byte *)(unaff_A3 + 0x8c5) = bVar2 + g_snd_v1_tone_period_lo;
    *(byte *)(unaff_A3 + 0x8c4) = bVar2 + g_snd_v1_tone_period_hi + bVar4;
  }
  *(char *)(unaff_A3 + 0x1050) = *(char *)(unaff_A3 + 0x1050) + -1;
  bVar2 = g_snd_v1_vibrato_speed;
  if (g_snd_v1_vibrato_speed == 0) {
LAB_00042b94:
    if (*(char *)(unaff_A3 + 0x104a) != '\0') {
      if (*(char *)(unaff_A3 + 0x104a) < '\0') {
        *(int *)(unaff_A3 + 0x8c4) = g_snd_v1_pitch_slide + *(int *)(unaff_A3 + 0x8c4);
      }
      else {
        *(int *)(unaff_A3 + 0x8c4) = *(int *)(unaff_A3 + 0x8c4) - g_snd_v1_pitch_slide;
      }
    }
  }
  else {
    cVar3 = *(char *)(unaff_A3 + 0x1052) + -1;
    *(char *)(unaff_A3 + 0x1052) = cVar3;
    if (cVar3 == '\0') {
      *(byte *)(unaff_A3 + 0x1052) = bVar2;
      goto LAB_00042b94;
    }
  }
  if ((*(byte *)(unaff_A3 + 0x1048) & 8) == 0) {
    *(byte *)(unaff_A3 + 0x8c8) = g_snd_voice1_tone_lo;
  }
LAB_00042bbc:
  cVar3 = *(char *)(unaff_A3 + 0x1051) + -1;
  *(char *)(unaff_A3 + 0x1051) = cVar3;
  if (cVar3 == '\0') {
    *(byte *)(unaff_A3 + 0x1051) = g_snd_v1_envelope_speed;
    cVar3 = *g_snd_v1_env_ptr;
    pcVar1 = g_snd_v1_env_ptr;
    if (cVar3 < '\0') {
      if (cVar3 != -0x80) {
        return;
      }
      cVar3 = *g_snd_v1_env_loop_ptr;
      pcVar1 = g_snd_v1_env_loop_ptr;
    }
    *(char **)(unaff_A3 + 0x1058) = pcVar1 + 1;
    *(char *)(unaff_A3 + 0x8cb) = cVar3;
  }
  return;
}

void sound_voice3_update(void)

{
  char *pcVar1;
  byte bVar2;
  char cVar3;
  long unaff_A3;
  bool bVar4;
  
  if ((*(char *)(unaff_A3 + 0x105c) == '\0') && (*(char *)(unaff_A3 + 0x1068) == '\0')) {
    *(undefined1 *)(unaff_A3 + 0x8d2) = 0;
    *(undefined1 *)(unaff_A3 + 0x8be) = 0;
    return;
  }
  *(char *)(unaff_A3 + 0x105c) = *(char *)(unaff_A3 + 0x105c) + -1;
  if (*(char *)(unaff_A3 + 0x106a) == '\0') {
    if ((*(char *)(unaff_A3 + 0x1068) == '\0') && (*(char *)(unaff_A3 + 0x1065) == '\0'))
    goto LAB_00042c76;
    *(char *)(unaff_A3 + 0x1065) = *(char *)(unaff_A3 + 0x1065) + -1;
    *(byte *)(unaff_A3 + 0x106a) = g_snd_v2_porta_speed;
    bVar2 = 0;
    if (g_snd_v2_transpose_enable != 0) {
      bVar2 = g_snd_voice_noise[2];
    }
    bVar4 = CARRY1(bVar2,g_snd_v2_tone_period_lo);
    *(byte *)(unaff_A3 + 0x8c7) = bVar2 + g_snd_v2_tone_period_lo;
    *(byte *)(unaff_A3 + 0x8c6) = bVar2 + g_snd_v2_tone_period_hi + bVar4;
  }
  *(char *)(unaff_A3 + 0x106a) = *(char *)(unaff_A3 + 0x106a) + -1;
  bVar2 = g_snd_v2_vibrato_speed;
  if (g_snd_v2_vibrato_speed == 0) {
LAB_00042c4e:
    if (*(char *)(unaff_A3 + 0x1064) != '\0') {
      if (*(char *)(unaff_A3 + 0x1064) < '\0') {
        *(int *)(unaff_A3 + 0x8c6) = g_snd_v2_pitch_slide + *(int *)(unaff_A3 + 0x8c6);
      }
      else {
        *(int *)(unaff_A3 + 0x8c6) = *(int *)(unaff_A3 + 0x8c6) - g_snd_v2_pitch_slide;
      }
    }
  }
  else {
    cVar3 = *(char *)(unaff_A3 + 0x106c) + -1;
    *(char *)(unaff_A3 + 0x106c) = cVar3;
    if (cVar3 == '\0') {
      *(byte *)(unaff_A3 + 0x106c) = bVar2;
      goto LAB_00042c4e;
    }
  }
  if ((*(byte *)(unaff_A3 + 0x1062) & 8) == 0) {
    *(byte *)(unaff_A3 + 0x8c8) = g_snd_voice2_tone_lo;
  }
LAB_00042c76:
  cVar3 = *(char *)(unaff_A3 + 0x106b) + -1;
  *(char *)(unaff_A3 + 0x106b) = cVar3;
  if (cVar3 == '\0') {
    *(byte *)(unaff_A3 + 0x106b) = g_snd_v2_envelope_speed;
    cVar3 = *(char *)g_snd_v2_pattern_ptr;
    pcVar1 = g_snd_v2_pattern_ptr;
    if (cVar3 < '\0') {
      if (cVar3 != -0x80) {
        return;
      }
      cVar3 = *g_snd_v2_pattern_base;
      pcVar1 = g_snd_v2_pattern_base;
    }
    *(char **)(unaff_A3 + 0x1072) = pcVar1 + 1;
    *(char *)(unaff_A3 + 0x8cc) = cVar3;
  }
  return;
}

byte sound_lfsr(void)

{
  uint uVar1;
  long unaff_A3;
  
  uVar1 = *(uint *)(unaff_A3 + 0x1094);
  *(uint *)(unaff_A3 + 0x1094) =
       uVar1 << 1 | (uint)(((byte)((g_snd_voice_noise[0] & 0x48) + 0x38) >> 6 & 1) != 0);
  *(uint *)(unaff_A3 + 0x1092) = *(uint *)(unaff_A3 + 0x1092) << 1 | (uint)((uVar1 & 0x8000) != 0);
  return g_snd_voice_noise[0];
}

void linea_init(void)

{
  void *in_D0;
  
  __m68k_lineA(0);
  g_linea_base = in_D0;
  return;
}

void show_mouse(void)

{
  void *extraout_D0;
  void *pvVar1;
  
  pvVar1 = g_linea_base;
  if (g_linea_base == (void *)0x0) {
    linea_init();
    pvVar1 = extraout_D0;
  }
  *(short **)((long)pvVar1 + 8) = &mouse_cursor_form;
  __m68k_lineA(9);
  return;
}

void hide_mouse(void)

{
  if (g_linea_base == (void *)0x0) {
    linea_init();
  }
  __m68k_lineA(10);
  return;
}
