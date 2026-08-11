/* 00_crt0_dlibs.c - auto-generated from Ghidra (pseudo-C, first pass) */
#include "../include/simcity.h"

/* crt0 = customized dLibs DSTART.S (stripped for a GEM app). Sets _base/_etext/_edata/_end/_break
   from the basepage, ZEROES BSS inline, then sizes the stack from _stksize (__STKSIZ @0x57de4:
   0=>1K min, >0 use it, <0 => free+val), Mshrink(0,_base,keep), jsr main@0x3272c, then
   Pterm(retcode). SKIPS _initargs/argv and _envp (not linked - no command line for GEM). No dLibs
   __main wrapper (main called directly). */

void _start(long basepage)

{
  undefined1 *puVar1;
  long lVar2;
  ulong uVar3;
  undefined2 extraout_D0w;
  long lVar5;
  undefined1 *puVar6;
  uint uVar4;
  
  _base = (void *)basepage;
  etext = (void *)(*(long *)(basepage + 0xc) + *(long *)(basepage + 8));
  edata = (void *)(*(long *)(basepage + 0x14) + *(long *)(basepage + 0x10));
  uVar3 = *(ulong *)(basepage + 0x1c);
  puVar1 = *(undefined1 **)(basepage + 0x18) + uVar3;
  puVar6 = *(undefined1 **)(basepage + 0x18);
  _end_ = puVar1;
  while (uVar4 = (int)uVar3 - 1, uVar3 = (ulong)uVar4, uVar4 != 0xffff) {
    *puVar6 = 0;
    puVar6 = puVar6 + 1;
  }
  lVar2 = (*(long *)(basepage + 4) - (long)puVar1) + -0x200;
  lVar5 = _stksize;
  if ((_stksize < 0) && (lVar5 = lVar2 + _stksize, lVar5 < 0x400)) {
    lVar5 = 0x400;
  }
  if (lVar2 <= lVar5) {
    __m68k_trap(1);
    __m68k_trap(1);
  }
  _break = puVar1;
  *(undefined1 **)(puVar1 + lVar5 + -4) = puVar1 + (lVar5 - basepage);
  *(long *)(puVar1 + lVar5 + -8) = basepage;
  *(undefined2 *)(puVar1 + lVar5 + -10) = 0;
  *(undefined2 *)(puVar1 + lVar5 + -0xc) = 0x4a;
  __m68k_trap(1);
  *(undefined4 *)(puVar1 + lVar5 + -4) = 0x300ae;
  main();
  *(undefined2 *)(puVar1 + lVar5 + 4) = extraout_D0w;
  *(undefined2 *)(puVar1 + lVar5 + 2) = 0x4c;
  __m68k_trap(1);
  traprtn = *(void **)(puVar1 + lVar5 + 2);
  __m68k_trap(1);
  chkstk();
  return;
}

/* long gemdos(int fn, ...)  -- trap #1 dispatcher (DSTART.S). pops retaddr->traprtn, trap #1, falls
   to chkstk */

void gemdos(void)

{
  void *in_stack_00000000;
  
  __m68k_trap(1);
  traprtn = in_stack_00000000;
  chkstk();
  return;
}

/* long bios(int fn, ...)    -- trap #13 dispatcher (DSTART.S) */

void bios(void)

{
  void *in_stack_00000000;
  
  __m68k_trap(0xd);
  traprtn = in_stack_00000000;
  chkstk();
  return;
}

/* long xbios(int fn, ...)   -- trap #14 dispatcher (DSTART.S) */

long xbios(XBIOS_FN fn,...)

{
  long extraout_D0;
  void *in_stack_00000000;
  
  __m68k_trap(0xe);
  traprtn = in_stack_00000000;
  chkstk();
  return extraout_D0;
}

/* int  bdos(int fn, long p) -- trap #2 dispatcher (DSTART.S) */

int bdos(short fn,long p)

{
  short *psVar1;
  void *in_stack_00000000;
  
  traprtn = in_stack_00000000;
  __m68k_trap(2);
  psVar1 = &fn;
  if ((long)&fn <= (long)_break) {
    __m68k_trap(1);
    __m68k_trap(1);
    psVar1 = (short *)register0x0000003c;
  }
  *(void **)((long)psVar1 + -4) = in_stack_00000000;
  return fn;
}

/* chkstk -- post-trap stack-overflow guard; prints 'Stack overflow' & Pterm(-1) if sp<=_break */

void chkstk(void)

{
  undefined1 local_4 [4];
  
  if ((long)&stack0x00000000 <= (long)_break) {
    __m68k_trap(1);
    register0x0000003c = (BADSPACEBASE *)local_4;
    __m68k_trap(1);
  }
  *(void **)((long)register0x0000003c + -4) = traprtn;
  return;
}

uint run_title_screen(void)

{
  uint uVar1;
  
  xbios(Setpalette,palette_43b64);
  form_dial(FMD_START,0xa0,100,0,0,0,0,0x140,200);
  form_dial(FMD_GROW,0xa0,100,0,0,0,0,0x140,200);
  objc_draw(dlg_title_screen,0,8,0,0,0x140,200);
  uVar1 = form_do(dlg_title_screen,0);
  form_dial(FMD_SHRINK,0xa0,100,0,0,0,0,0x140,200);
  menu_bar(g_menu_tree,1);
  form_dial(FMD_FINISH,0xa0,100,0,0,0,0,0x140,200);
  obj_deselect(dlg_title_screen,uVar1 & 0x7fff);
  xbios(Setpalette,palette_65c86);
  redraw_all_windows();
  return uVar1 & 0x7fff;
}

SCENARIO_ID select_scenario(void)

{
  SCENARIO_ID SVar1;
  
  xbios(Setpalette,scenario_select_palette);
  menu_bar(g_menu_tree,0);
  form_dial(FMD_START,0xa0,100,0,0,0,0,0x140,200);
  form_dial(FMD_GROW,0xa0,100,0,0,0,0,0x140,200);
  objc_draw(dlg_scenario_select,0,8,0,0,0x140,200);
  SVar1 = form_do(dlg_scenario_select,0);
  form_dial(FMD_SHRINK,0xa0,100,0,0,0,0,0x140,200);
  menu_bar(g_menu_tree,1);
  form_dial(FMD_FINISH,0xa0,100,0,0,0,0,0x140,200);
  obj_deselect(dlg_scenario_select,SVar1 & 0x7fff);
  xbios(Setpalette,palette_65c86);
  redraw_all_windows();
  return SVar1 & 0x7fff;
}

SCENARIO_ID load_scenario(void)

{
  int iVar1;
  short sVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  SCENARIO_ID secene;
  
  secene = select_scenario();
  iVar1 = load_city(*(char **)((long)scenario_file_table +
                              (long)(int)((secene - SCENARIO_DULLSVILLE) * 4)),secene);
  if (iVar1 == 0) {
    secene = SCENARIO_NONE;
  }
  else {
    show_notice(-secene);
    uVar3 = 5;
    uVar4 = 0x7d3c;
    sVar2 = strlen(g_city_filename);
    strcpy((char *)((long)&g_menu_tree + (long)sVar2 + 1),(char *)CONCAT22(uVar3,uVar4));
    g_auto_budget = NO;
    menu_check_item();
  }
  return secene;
}

void obj_set_state(OBJECT *tree,short obj,ushort statebits)

{
  uint *puVar1;
  
  puVar1 = (uint *)((long)&tree->ob_state + (long)(obj * 0x18));
  *puVar1 = statebits | *puVar1;
  return;
}

void obj_clr_state(OBJECT *tree,short obj,ushort statebits)

{
  uint *puVar1;
  
  puVar1 = (uint *)((long)&tree->ob_state + (long)(obj * 0x18));
  *puVar1 = ~statebits & *puVar1;
  return;
}

void obj_select(OBJECT *tree,short obj)

{
  obj_set_state(tree,obj,1);
  return;
}

void obj_deselect(OBJECT *tree,short obj)

{
  obj_clr_state(tree,obj,1);
  return;
}

BOOL obj_is_selected(OBJECT *tree,short obj)

{
  return (uint)((*(uint *)((long)&tree->ob_state + (long)(obj * 0x18)) & 1) != 0);
}

short obj_is_enabled(OBJECT *tree,short obj)

{
  return (uint)((*(uint *)((long)&tree->ob_state + (long)(obj * 0x18)) & 8) == 0);
}

void obj_calc_offset(OBJECT *tree,short obj,GRECT *rect)

{
  objc_offset(tree,obj,&rect->g_x,&rect->g_y);
  rect->g_w = *(short *)((long)&tree->ob_width + (long)(obj * 0x18));
  rect->g_h = *(short *)((long)&tree->ob_height + (long)(obj * 0x18));
  return;
}

void obj_draw1(OBJECT *tree,short depth)

{
  GRECT local_c;
  
  obj_calc_offset(tree,0,&local_c);
  objc_draw(tree,depth,8,local_c.g_x,local_c.g_y,local_c.g_w,local_c.g_h);
  return;
}

void obj_toggle_redraw(OBJECT *tree,short obj)

{
  uint *puVar1;
  
  puVar1 = (uint *)((long)&tree->ob_state + (long)(obj * 0x18));
  *puVar1 = *puVar1 ^ 1;
  obj_draw1(tree,obj);
  return;
}

void obj_check_selected(OBJECT *tree,short obj)

{
  if ((*(uint *)((long)&tree->ob_state + (long)(obj * 0x18)) & 1) == 0) {
    obj_toggle_redraw(tree,obj);
  }
  return;
}

short obj_check_deselected(OBJECT *tree,short obj)

{
  short extraout_D0w;
  short sVar1;
  
  sVar1 = 0;
  if ((*(uint *)((long)&tree->ob_state + (long)(obj * 0x18)) & 1) != 0) {
    obj_toggle_redraw(tree,obj);
    sVar1 = extraout_D0w;
  }
  return sVar1;
}

short obj_get_next(OBJECT *tree,short obj)

{
  int iVar1;
  
  if (obj == -1) {
    iVar1 = -1;
  }
  else {
    iVar1 = *(int *)((long)&tree->ob_next + (long)(obj * 0x18));
    if (iVar1 != -1) {
      while (*(int *)((long)&tree->ob_tail + (long)(iVar1 * 0x18)) != obj) {
        obj = iVar1;
        iVar1 = *(int *)((long)&tree->ob_next + (long)(iVar1 * 0x18));
      }
    }
  }
  return iVar1;
}

void menu_enable_item(MENU_ITEM item)

{
  obj_clr_state(g_menu_tree,item,8);
  return;
}

void menu_disable_item(MENU_ITEM item)

{
  obj_set_state(g_menu_tree,item,8);
  return;
}

void obj_draw_tree(OBJECT *tree,short startob,short depth,void *callback)

{
  int iVar1;
  int oindex;
  short sVar2;
  
  sVar2 = startob;
  while ((oindex = startob, oindex != depth && (oindex != -1))) {
    if (*(int *)((long)&tree->ob_tail + (long)(oindex * 0x18)) == sVar2) {
      startob = *(int *)((long)&tree->ob_next + (long)(oindex * 0x18));
      sVar2 = oindex;
    }
    else {
      iVar1 = (*callback)(tree,oindex);
      if (iVar1 == 0) {
        startob = -1;
      }
      else {
        startob = *(int *)((long)&tree->ob_head + (long)(oindex * 0x18));
      }
      sVar2 = oindex;
      if (startob == -1) {
        startob = *(int *)((long)&tree->ob_next + (long)(oindex * 0x18));
      }
    }
  }
  return;
}

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

short run_centered_dialog(OBJECT *tree,short start_obj,GRECT *rect,ushort flags)

{
  undefined2 x1;
  undefined2 x1_00;
  undefined2 x1_01;
  undefined2 x1_02;
  undefined2 y1;
  undefined2 y1_00;
  undefined2 y1_01;
  undefined2 y1_02;
  undefined2 w1;
  undefined2 w1_00;
  undefined2 w1_01;
  undefined2 w1_02;
  undefined2 h1;
  undefined2 h1_00;
  undefined2 h1_01;
  undefined2 h1_02;
  uint uVar1;
  
  g_dialog_do_result = 0;
  if ((flags & 1) != 0) {
    form_center(tree,&g_dialog_x,&g_dialog_y,&g_dialog_w,&g_dialog_h);
    w1 = rect->g_w;
    h1 = rect->g_h;
    x1 = rect->g_x;
    y1 = rect->g_y;
    form_dial(FMD_START,x1,y1,w1,h1,(short)((ulong)_g_dialog_x >> 0x10),(short)_g_dialog_x,
              (short)((ulong)_g_dialog_w >> 0x10),(short)_g_dialog_w);
    w1_00 = rect->g_w;
    h1_00 = rect->g_h;
    x1_00 = rect->g_x;
    y1_00 = rect->g_y;
    form_dial(FMD_GROW,x1_00,y1_00,w1_00,h1_00,(short)((ulong)_g_dialog_x >> 0x10),
              (short)_g_dialog_x,(short)((ulong)_g_dialog_w >> 0x10),(short)_g_dialog_w);
    objc_draw(tree,0,8,(short)((ulong)_g_dialog_x >> 0x10),(short)_g_dialog_x,
              (short)((ulong)_g_dialog_w >> 0x10),(short)_g_dialog_w);
  }
  if ((flags & 2) != 0) {
    uVar1 = form_do(tree,start_obj);
    g_dialog_do_result = uVar1 & 0x7fff;
  }
  if ((flags & 4) != 0) {
    w1_01 = rect->g_w;
    h1_01 = rect->g_h;
    x1_01 = rect->g_x;
    y1_01 = rect->g_y;
    form_dial(FMD_SHRINK,x1_01,y1_01,w1_01,h1_01,(short)((ulong)_g_dialog_x >> 0x10),
              (short)_g_dialog_x,(short)((ulong)_g_dialog_w >> 0x10),(short)_g_dialog_w);
    w1_02 = rect->g_w;
    h1_02 = rect->g_h;
    x1_02 = rect->g_x;
    y1_02 = rect->g_y;
    form_dial(FMD_FINISH,x1_02,y1_02,w1_02,h1_02,(short)((ulong)_g_dialog_x >> 0x10),
              (short)_g_dialog_x,(short)((ulong)_g_dialog_w >> 0x10),(short)_g_dialog_w);
  }
  return g_dialog_do_result;
}

void xywh_to_corners(GRECT *xywh,GRECT *corners)

{
  short sVar1;
  
  sVar1 = xywh->g_y;
  corners->g_x = xywh->g_x;
  corners->g_y = sVar1;
  corners->g_w = xywh->g_w + xywh->g_x + -1;
  corners->g_h = xywh->g_h + xywh->g_y + -1;
  return;
}

void set_clip(short clip_flag,GRECT *rect_xywh)

{
  GRECT GStack_c;
  
  xywh_to_corners(rect_xywh,&GStack_c);
  vs_clip(gl_vdi_handle,clip_flag,&GStack_c);
  return;
}

char * get_rsc_string(RSC_STRING id)

{
  char *local_8;
  
  rsrc_gaddr(R_FRSTR,id);
  return *(char **)local_8;
}

void * obj_get_spec(OBJECT *tree,short obj)

{
  return (void *)**(undefined4 **)((long)&tree->ob_spec + (long)(obj * 0x18));
}

OBJECT * get_tree(RSC_TREE tree)

{
  undefined4 local_8;
  
  rsrc_gaddr(R_TREE,tree);
  return local_8;
}

void * get_rsc_image(RSC_IMAGE id)

{
  undefined4 local_8;
  
  rsrc_gaddr(R_FRIMG,id);
  return (void *)*local_8;
}

void draw_window_object(int win,short obj)

{
  long lVar1;
  AES_MSG message;
  
  lVar1 = (long)(win << 5);
  if (*(int *)((long)&g_window_table[0].is_open + lVar1) != 0) {
    obj_calc_offset(*(OBJECT **)((long)&g_window_table[0].tree + lVar1),obj,&message.rect);
    message.msg_type = WM_REDRAW;
    message.sender_apid = gl_apid;
    message.extra_len = 0;
    message.handle = *(short *)((long)&g_window_table[0].handle + lVar1);
    appl_write(gl_apid,0x10,&message);
  }
  return;
}

void win_get(WINDOW_ID win,WIND_FIELD field,GRECT *out)

{
  wind_get(*(short *)((long)&g_window_table[0].handle + (long)(int)(win << 5)),field,&out->g_x,
           &out->g_y,&out->g_w,&out->g_h);
  return;
}

void win_set(WINDOW_ID win,WIND_FIELD field,GRECT *vals)

{
  undefined2 w1;
  undefined2 w2;
  undefined2 w3;
  undefined2 w4;
  
  w3 = vals->g_w;
  w4 = vals->g_h;
  w1 = vals->g_x;
  w2 = vals->g_y;
  wind_set(*(short *)((long)&g_window_table[0].handle + (long)(int)(win << 5)),field,w1,w2,w3,w4);
  return;
}

short win_calc(WIND_CALC type,short kind,GRECT *in,GRECT *out)

{
  undefined2 x;
  undefined2 y;
  undefined2 w;
  undefined2 h;
  short sVar1;
  
  w = in->g_w;
  h = in->g_h;
  x = in->g_x;
  y = in->g_y;
  sVar1 = wind_calc(type,kind,x,y,w,h,&out->g_x,&out->g_y,&out->g_w,&out->g_h);
  return sVar1;
}

void calc_window_work_area(WINDOW_ID win,GRECT *rect)

{
  long lVar1;
  OBJECT *pOVar2;
  short sVar3;
  short sVar4;
  long lVar5;
  int iVar6;
  undefined4 *puVar7;
  GRECT *rectP;
  GRECT rr;
  WINDOW *w;
  
  lVar5 = (long)(int)(win << 5);
  w = (WINDOW *)((long)&g_window_table[0].kind + lVar5);
  win_calc(WC_WORK,w->kind,rect,&rr);
  sVar4 = rr.g_w;
  sVar3 = rr.g_x;
  pOVar2 = g_window_table[0].tree;
  rr.g_x = rr.g_x & 0xfff0;
  if ((sVar3 & 0xcU) != 0) {
    rr.g_x = rr.g_x + 0x10;
  }
  if (win == WIN_EDIT) {
    rr.g_w = rr.g_w & 0xfff0;
    if ((sVar4 & 0xcU) != 0) {
      rr.g_w = rr.g_w + 0x10;
    }
    rr.g_y = (rr.g_y + 10U & 0xfff8) - 10;
    rr.g_h = (rr.g_h - 10U & 0xfff8) + 10;
    (g_window_table[0].tree)->ob_width = rr.g_w;
    pOVar2->ob_height = rr.g_h;
  }
  lVar1 = *(long *)((long)&g_window_table[0].tree + lVar5);
  *(short *)(lVar1 + 0x10) = rr.g_x;
  *(short *)(lVar1 + 0x12) = rr.g_y;
  iVar6 = 1;
  puVar7 = (undefined4 *)((long)&g_window_table[0].work.g_x + lVar5);
  rectP = &rr;
  do {
    *puVar7 = *(undefined4 *)rectP;
    iVar6 = iVar6 + -1;
    puVar7 = puVar7 + 1;
    rectP = (GRECT *)&rectP->g_w;
  } while (iVar6 != -1);
  win_calc(WC_BORDER,w->kind,&rr,rect);
  return;
}

/* win_find_by_handle(handle): linear search g_window_table[0..3] for .handle==handle, returns
   window index or -1. */

WINDOW_ID win_find_by_handle(short handle)

{
  WINDOW_ID index;
  WINDOW *wt;
  
  wt = g_window_table;
  index = WIN_EDIT;
  while( true ) {
    if (3 < (int)index) {
      return WIN_NONE;
    }
    if (wt->handle == handle) break;
    wt = wt + 1;
    index = index + WIN_MAPS;
  }
  return index;
}

WINDOW_ID get_top_window(void)

{
  WINDOW_ID WVar1;
  short sStack_8;
  short local_6;
  
  wind_get(0,WF_TOP,&local_6,&sStack_8,&sStack_8,&sStack_8);
  WVar1 = win_find_by_handle(local_6);
  return WVar1;
}

int create_window(WINDOW_ID win,ushort kind,OBJECT *tree,void *spec)

{
  long lVar1;
  int iVar2;
  short sVar3;
  GRECT *pGVar4;
  undefined4 *puVar5;
  GRECT *pGVar6;
  GRECT GStack_14;
  GRECT local_c;
  
  lVar1 = (long)(int)(win << 5);
  *(ushort *)((long)&g_window_table[0].kind + lVar1) = kind;
  *(OBJECT **)((long)&g_window_table[0].tree + lVar1) = tree;
  *(undefined2 *)((long)&g_window_table[0].is_open + lVar1) = 0;
  *(void **)((long)&g_window_table[0].spec + lVar1) = spec;
  iVar2 = 1;
  pGVar4 = &local_c;
  pGVar6 = &g_desk_area;
  do {
    sVar3 = pGVar6->g_y;
    pGVar4->g_x = pGVar6->g_x;
    pGVar4->g_y = sVar3;
    iVar2 = iVar2 + -1;
    pGVar4 = (GRECT *)&pGVar4->g_w;
    pGVar6 = (GRECT *)&pGVar6->g_w;
  } while (iVar2 != -1);
  win_calc(WC_WORK,kind,&local_c,&GStack_14);
  if ((uint)tree->ob_width < (uint)GStack_14.g_w) {
    local_c.g_x = ((uint)((local_c.g_w - tree->ob_width) - (local_c.g_w - GStack_14.g_w)) >> 1) +
                  local_c.g_x;
    local_c.g_w = (local_c.g_w - GStack_14.g_w) + tree->ob_width;
  }
  if ((uint)tree->ob_height < (uint)GStack_14.g_h) {
    local_c.g_y = ((uint)((local_c.g_h - tree->ob_height) - (local_c.g_h - GStack_14.g_h)) >> 1) +
                  local_c.g_y;
    local_c.g_h = (local_c.g_h - GStack_14.g_h) + tree->ob_height;
  }
  calc_window_work_area(win,&local_c);
  iVar2 = 1;
  puVar5 = (undefined4 *)((long)&g_window_table[0].rect.g_x + lVar1);
  pGVar4 = &local_c;
  do {
    *puVar5 = *(undefined4 *)pGVar4;
    iVar2 = iVar2 + -1;
    puVar5 = puVar5 + 1;
    pGVar4 = (GRECT *)&pGVar4->g_w;
  } while (iVar2 != -1);
  sVar3 = wind_create(kind,local_c.g_x,local_c.g_y,local_c.g_w,local_c.g_h);
  *(short *)((long)&g_window_table[0].handle + lVar1) = sVar3;
  if (sVar3 == -1) {
    iVar2 = 0;
  }
  else {
    if ((kind & 1) != 0) {
      wind_set(*(short *)((long)&g_window_table[0].handle + lVar1),WF_NAME,
               (short)((ulong)spec >> 0x10),(short)spec,0,0);
    }
    iVar2 = 1;
  }
  return iVar2;
}

void delete_window(WINDOW_ID win)

{
  if (0 < *(int *)((long)&g_window_table[0].handle + (long)(int)(win << 5))) {
    close_window(win,&g_dialog_grow_rect);
    wind_delete(*(short *)((long)&g_window_table[0].handle + (long)(int)(win << 5)));
  }
  return;
}

/* WARNING: Unable to use type for symbol uVar1 */

void open_window(WINDOW_ID win,GRECT *xywh)

{
  undefined2 x1;
  undefined2 y1;
  undefined2 w1;
  undefined2 h1;
  undefined4 uVar2;
  long lVar3;
  short *puVar3;
  undefined4 uVar1;
  
  lVar3 = (long)(int)(win << 5);
  puVar3 = (short *)((long)&g_window_table[0].rect.g_x + lVar3);
  if (*(int *)((long)&g_window_table[0].is_open + lVar3) == 0) {
    *(undefined2 *)((long)&g_window_table[0].is_open + lVar3) = 1;
    uVar1 = *(undefined4 *)((long)&g_window_table[0].rect.g_w + lVar3);
    w1 = xywh->g_w;
    h1 = xywh->g_h;
    x1 = xywh->g_x;
    y1 = xywh->g_y;
    graf_growbox(x1,y1,w1,h1,(short)((ulong)*(undefined4 *)puVar3 >> 0x10),
                 (short)*(undefined4 *)puVar3,(short)((ulong)uVar1 >> 0x10),(short)uVar1);
    uVar2 = *(undefined4 *)((long)&g_window_table[0].rect.g_w + lVar3);
    wind_open(*(short *)((long)&g_window_table[0].handle + lVar3),
              (short)((ulong)*(undefined4 *)puVar3 >> 0x10),(short)*(undefined4 *)puVar3,
              (short)((ulong)uVar2 >> 0x10),(short)uVar2);
  }
  else {
    wind_set(*(short *)((long)&g_window_table[0].handle + lVar3),WF_TOP,0,0,0,0);
  }
  return;
}

void close_window(WINDOW_ID win,GRECT *xywh)

{
  undefined2 x1;
  undefined2 y1;
  undefined2 w1;
  undefined4 uVar1;
  undefined2 h1;
  GRECT *out;
  long lVar2;
  
  lVar2 = (long)(int)(win << 5);
  out = (GRECT *)((long)&g_window_table[0].rect.g_x + lVar2);
  if (*(int *)((long)&g_window_table[0].is_open + lVar2) != 0) {
    win_get(win,WF_CURRXYWH,out);
    wind_close(*(short *)((long)&g_window_table[0].handle + lVar2));
    uVar1 = *(undefined4 *)((long)&g_window_table[0].rect.g_y + lVar2);
    w1 = xywh->g_w;
    h1 = xywh->g_h;
    x1 = xywh->g_x;
    y1 = xywh->g_y;
    graf_shrinkbox(x1,y1,w1,h1,out->g_x,(short)((ulong)uVar1 >> 0x10),(short)uVar1,
                   *(short *)((long)&g_window_table[0].rect.g_h + lVar2));
    *(undefined2 *)((long)&g_window_table[0].is_open + lVar2) = 0;
  }
  return;
}

void redraw_window(int handle,GRECT *clip)

{
  BOOL BVar1;
  GRECT rect;
  OBJECT *obj;
  WINDOW_ID local_6;
  
  local_6 = win_find_by_handle(handle);
  obj = *(OBJECT **)((long)&g_window_table[0].tree + (long)(int)(local_6 << 5));
  hide_mouse();
  wind_get(handle,WF_FIRSTXYWH,&rect.g_x,&rect.g_y,&rect.g_w,&rect.g_h);
  while ((rect.g_w != 0 && (rect.g_h != 0))) {
    BVar1 = rc_intersect(&g_desk_area,&rect);
    if (BVar1 != NO) {
      BVar1 = rc_intersect(clip,&rect);
      if (BVar1 != NO) {
        objc_draw(obj,0,8,rect.g_x,rect.g_y,rect.g_w,rect.g_h);
      }
    }
    wind_get(handle,WF_NEXTXYWH,&rect.g_x,&rect.g_y,&rect.g_w,&rect.g_h);
  }
  show_mouse();
  return;
}

void redraw_all_windows(void)

{
  int i;
  WINDOW *win;
  
  wind_update(BEG_UPDATE);
  win = g_window_table;
  for (i = 0; i < 4; i = i + 1) {
    if (win->is_open != NO) {
      redraw_window(win->handle,&win->work);
    }
    win = win + 1;
  }
  wind_update(END_UPDATE);
  return;
}

/* ud_draw_image: GEM USERDEF draw callback (USERBLK.ub_code). Draws a custom graphic object: 3D
   border via
   draw_line, then blit_bitmap of the image at pb->pb_parm to screen, clipped to g_screen_rect.
   Registered for
   the title/scenario screens and the map/graph window content objects (35 USERBLKs point here). */

short ud_draw_image(PARMBLK *pb)

{
  short sVar1;
  int iVar2;
  BOOL BVar3;
  uint uVar4;
  GRECT *pGVar5;
  GRECT *pGVar6;
  GRECT local_24;
  GRECT local_1c;
  short x1;
  short y2;
  int x2;
  int iStack_e;
  int local_c;
  int local_a;
  int local_8;
  int local_6;
  IMAGE_DRAW_PARAM *src_mfdb;
  
  x1 = 0;
  y2 = 0;
  x2 = (pb->pb_rect).g_w + -1;
  iStack_e = (pb->pb_rect).g_h + -1;
  local_c = (pb->pb_rect).g_x;
  local_a = (pb->pb_rect).g_y;
  local_8 = x2 + local_c;
  local_6 = iStack_e + local_a;
  src_mfdb = pb->pb_parm;
  if ((pb->pb_rect).g_w < 17) {
    set_blit_source((src_mfdb->mfdb).fd_addr,3,8);
  }
  else {
    set_blit_source((src_mfdb->mfdb).fd_addr,4,16);
  }
  if ((pb->pb_currstate & 1U) == 0) {
    if (src_mfdb->hasBorder != NO) {
      draw_line(x1,y2,x2,y2,COLOR_WHITE);
      draw_line(x1 + 1,y2 + 1,x2 + -1,y2 + 1,COLOR_WHITE);
      draw_line(x2,y2 + 1,x2,iStack_e,COLOR_BLACK);
      draw_line(x2 + -1,iStack_e,x1 + 1,iStack_e,COLOR_BLACK);
      if (0x10 < (pb->pb_rect).g_w) {
        draw_line(x1,y2 + 1,x1,iStack_e,COLOR_WHITE);
        draw_line(x1 + 1,y2 + 2,x1 + 1,iStack_e + -1,COLOR_WHITE);
        draw_line(x2 + -1,y2 + 2,x2 + -1,iStack_e + -1,COLOR_BLACK);
        draw_line(x2 + -2,iStack_e + -1,x1 + 2,iStack_e + -1,COLOR_BLACK);
      }
      src_mfdb->hasBorder = NO;
    }
  }
  else if (src_mfdb->hasBorder == NO) {
    draw_line(x1,y2,x2,y2,src_mfdb->color);
    draw_line(x2,y2,x2,iStack_e,src_mfdb->color);
    draw_line(x2,iStack_e,x1,iStack_e,src_mfdb->color);
    draw_line(x1,iStack_e,x1,y2,src_mfdb->color);
    if (0x10 < (pb->pb_rect).g_w) {
      draw_line(x1 + 1,y2 + 1,x2 + -1,y2 + 1,src_mfdb->color);
      draw_line(x2 + -1,y2 + 1,x2 + -1,iStack_e + -1,src_mfdb->color);
      draw_line(x2 + -1,iStack_e + -1,x1 + 1,iStack_e + -1,src_mfdb->color);
      draw_line(x1 + 1,iStack_e + -1,x1 + 1,y2 + 1,src_mfdb->color);
    }
    src_mfdb->hasBorder = YES;
  }
  iVar2 = 1;
  pGVar5 = &pb->pb_clip;
  pGVar6 = &local_1c;
  do {
    sVar1 = pGVar5->g_y;
    pGVar6->g_x = pGVar5->g_x;
    pGVar6->g_y = sVar1;
    iVar2 = iVar2 + -1;
    pGVar5 = (GRECT *)&pGVar5->g_w;
    pGVar6 = (GRECT *)&pGVar6->g_w;
  } while (iVar2 != -1);
  iVar2 = 1;
  pGVar5 = &pb->pb_rect;
  pGVar6 = &local_24;
  do {
    sVar1 = pGVar5->g_y;
    pGVar6->g_x = pGVar5->g_x;
    pGVar6->g_y = sVar1;
    iVar2 = iVar2 + -1;
    pGVar5 = (GRECT *)&pGVar5->g_w;
    pGVar6 = (GRECT *)&pGVar6->g_w;
  } while (iVar2 != -1);
  BVar3 = rc_intersect(&g_screen_rect,&local_1c);
  if ((BVar3 == NO) || (BVar3 = rc_intersect(&local_24,&local_1c), BVar3 == NO)) {
    uVar4 = 0;
  }
  else {
    local_24.g_x = local_1c.g_x - local_24.g_x;
    local_24.g_y = local_1c.g_y - local_24.g_y;
    local_24.g_w = local_1c.g_w;
    local_24.g_h = local_1c.g_h;
    blit_bitmap(&src_mfdb->mfdb,&local_24,(ushort *)&local_1c);
    uVar4 = pb->pb_currstate & 8;
  }
  return uVar4;
}

/* SimCity file-open helper: Fopen(name,mode=0 read) with retry-on-error via file_error_alert. NOT
   dLibs open(). */

short dos_open(char *filename)

{
  int err;
  short sVar1;
  
  do {
    err = gemdos(0x3d,filename,0);
    if (-1 < err) {
      return err;
    }
    sVar1 = file_error_alert(err);
  } while (sVar1 != 0);
  return -1;
}

/* SimCity file-create helper: Fcreate(name,attr=0) with retry. NOT dLibs creat(). */

short dos_create(char *filename)

{
  int gemdos_err;
  short sVar1;
  
  do {
    gemdos_err = gemdos(0x3c,filename,0);
    if (-1 < gemdos_err) {
      return gemdos_err;
    }
    sVar1 = file_error_alert(gemdos_err);
  } while (sVar1 != 0);
  return -1;
}

/* Map GEMDOS error code to a GEM alert dialog. */

short file_error_alert(short gemdos_err)

{
  short sVar1;
  
  graf_mouse(ARROW,(void *)0x0);
  if (-0x32 < gemdos_err) {
    gemdos_err = -(gemdos_err + 0x1f);
  }
  sVar1 = form_error(gemdos_err);
  return sVar1;
}

BOOL file_selector(char *ext,char *path,char *title)

{
  short sVar1;
  BOOL result;
  int iVar2;
  char ffile [13];
  char fpath [64];
  int fbutton;
  
  ffile[0] = '\0';
  fpath[0] = '\0';
  if (*path != '\0') {
    strupr(path);
    split_path(path,fpath,ffile,ext);
  }
  if (fpath[0] == '\0') {
    build_fsel_path(fpath,ext);
  }
  fsel_exinput(fpath,ffile,&fbutton,title);
  redraw_all_windows();
  if (fbutton == 0) {
    result = NO;
  }
  else {
    strcpy(path,fpath);
    for (iVar2 = 0; (path[iVar2] != '\0' && (path[iVar2] != '*')); iVar2 = iVar2 + 1) {
    }
    path[iVar2 + -1] = '\0';
    strcat(path,"\\");
    strcat(path,ffile);
    sVar1 = strlen(path);
    do {
      iVar2 = sVar1 + -1;
      if (sVar1 == 0) break;
      sVar1 = iVar2;
    } while (path[iVar2] != '.');
    if (iVar2 == -1) {
      strcat(path,".");
      strcat(path,ext);
    }
    else {
      strcpy(path + (long)iVar2 + 1,ext);
    }
    result = YES;
  }
  return result;
}

void split_path(char *path,char *dir,char *name,char *ext)

{
  int iVar1;
  int iVar2;
  char *pcVar3;
  
  iVar1 = strlen(path);
  do {
    iVar2 = iVar1;
    iVar1 = iVar2 + -1;
    if ((iVar2 == 0) || (path[iVar1] == '\\')) break;
  } while (path[iVar1] != ':');
  if (iVar1 == -1) {
    strcpy(name,path);
  }
  else {
    strcpy(name,path + iVar2);
    pcVar3 = dir;
    iVar1 = 0;
    while (iVar1 < iVar2) {
      *pcVar3 = *path;
      path = path + 1;
      pcVar3 = pcVar3 + 1;
      iVar1 = iVar1 + 1;
    }
    strcpy(dir + iVar2,"*.");
    strcat(dir,ext);
  }
  return;
}

void build_fsel_path(char *path,char *ext)

{
  get_cwd(path);
  strcat(path,"*.");
  strcat(path,ext);
  return;
}

/* Build current dir path: Dgetdrv->'X:' + Dgetpath(0x47) + strcat suffix. */

void get_cwd(char *buf)

{
  char cVar1;
  
  cVar1 = gemdos(0x19);
  *buf = cVar1 + 'A';
  buf[1] = ':';
  gemdos(0x47,buf + 2,0);
  strcat(buf,"\\");
  return;
}

short obj_is_visible(OBJECT *tree,short obj)

{
  short sVar1;
  
  if ((*(uint *)((long)&tree->ob_flags + (long)(obj * 0x18)) & 0x80) == 0) {
    if (((*(uint *)((long)&tree->ob_flags + (long)(obj * 0x18)) & 2) != 0) &&
       ((*(uint *)((long)&tree->ob_state + (long)(obj * 0x18)) & 8) == 0)) {
      g_default_dialog_obj = obj;
    }
    sVar1 = 1;
  }
  else {
    sVar1 = 0;
  }
  return sVar1;
}

short find_selected_radio(OBJECT *tree,short obj)

{
  short sVar1;
  short extraout_D0w;
  int obj_00;
  
  sVar1 = obj_get_next(tree,obj);
  for (obj_00 = *(int *)((long)&tree->ob_head + (long)(sVar1 * 0x18)); obj_00 != sVar1;
      obj_00 = *(int *)((long)&tree->ob_next + (long)(obj_00 * 0x18))) {
    if (obj_00 != obj) {
      obj_check_deselected(tree,obj_00);
    }
  }
  obj_check_selected(tree,obj);
  return extraout_D0w;
}

short handle_dialog_key(OBJECT *tree,short *out_obj)

{
  uint uVar1;
  OBJECT *pOVar2;
  
  uVar1 = g_ev_key & 0xff;
  if (uVar1 == 0xd) {
    g_default_dialog_obj = -1;
    obj_draw_tree(tree,0,-1,obj_is_visible);
    if (g_default_dialog_obj != -1) {
      obj_check_selected(tree,g_default_dialog_obj);
      *out_obj = g_default_dialog_obj;
      return 1;
    }
  }
  else if (((((uVar1 == 0x30) || (uVar1 == 0x31)) || (uVar1 == 0x32)) || (uVar1 == 0x33)) &&
          (pOVar2 = get_tree(TREE_SELECT_SPEED), tree == pOVar2)) {
    *out_obj = 0x36 - (g_ev_key & 0x7fU);
    find_selected_radio(tree,*out_obj);
    return 1;
  }
  return 0;
}

BOOL wait_event(OBJECT *form,short start_obj)

{
  short *unaff_D3;
  short asStack_1e [8];
  EVNT_MASK msgType;
  GRECT rect;
  
  obj_calc_offset(form,start_obj,&rect);
  obj_toggle_redraw(form,start_obj);
  while( true ) {
    msgType = evnt_multi(MU_TIMER|MU_M1|MU_BUTTON,1,1,0,1,rect.g_x,rect.g_y,rect.g_w,rect.g_h,0,0,0,
                         0,0,asStack_1e,0,0,&g_ev_mouse_x,&g_ev_mouse_y,&g_ev_mbutton,&g_ev_kstate,
                         &g_ev_key,&g_ev_clicks,unaff_D3);
    if ((msgType & MU_M1) != 0) {
      obj_toggle_redraw(form,start_obj);
      return NO;
    }
    if ((msgType & MU_BUTTON) != 0) break;
    task_yield(0);
  }
  return YES;
}

BOOL handle_form_object(OBJECT *tree,int *obj)

{
  uint uVar1;
  BOOL result;
  
  uVar1 = *(uint *)((long)&tree->ob_flags + (long)(*obj * 0x18));
  if (((*(uint *)((long)&tree->ob_state + (long)(*obj * 0x18)) & 8) == 0) && ((uVar1 & 0x45) != 0))
  {
    if ((uVar1 & 1) != 0) {
      if ((uVar1 & 0x10) == 0) {
        if ((uVar1 & 0x40) == 0) {
          result = wait_event(tree,*obj);
          if (result == NO) {
            *obj = 0;
            return NO;
          }
        }
        else {
          obj_toggle_redraw(tree,*obj);
        }
      }
      else {
        find_selected_radio(tree,*obj);
      }
    }
    if ((uVar1 & 0x44) == 0) {
      result = NO;
    }
    else {
      result = YES;
    }
  }
  else {
    *obj = 0;
    result = NO;
  }
  return result;
}

/* run_window_dialog: drive a modal dialog in the shared dialog window (WIN_BUDGET slot). phase
   bits: 1=open (center+open_window+objc_draw+BEG_MCTRL), 2=run (evnt_multi loop:
   handle_dialog_key/objc_find+handle_form_object, auto-advance via wait_event2, auto-close after
   timeout_sec seconds), 4=close (END_MCTRL+close_window+deselect+redraw). Returns the selected
   object. Callers pass 1/4/7. Used by
   budget/evaluation/zone-query/map-legend/power-plant/notice/copy-protection dialogs. */

short run_window_dialog(OBJECT *tree,short timeout_sec,void *arg3,ushort phase)

{
  uint uVar1;
  long b;
  short sVar2;
  BOOL BVar3;
  short *unaff_A3;
  short local_20;
  short asStack_1e [8];
  EVNT_MASK msgType;
  long local_c;
  ulong local_8;
  
  if (g_is_pal == 0) {
    b = 0x3c;
  }
  else {
    b = 0x32;
  }
  local_8 = lmul((long)timeout_sec,b);
  if ((phase & 1) != 0) {
    g_window_table[3].tree = tree;
    form_center(tree,&g_window_table[3].rect.g_x,&g_window_table[3].rect.g_y,
                &g_window_table[3].rect.g_w,&g_window_table[3].rect.g_h);
    open_window(WIN_BUDGET,arg3);
    objc_draw(tree,0,8,SUB42(g_window_table[3].rect._0_4_,2),(short)g_window_table[3].rect._0_4_,
              SUB42(g_window_table[3].rect._4_4_,2),(short)g_window_table[3].rect._4_4_);
    wind_update(BEG_MCTRL);
  }
  if ((phase & 2) != 0) {
    do {
      local_c = g_vbl_ticks;
      while ((ulong)(g_vbl_ticks - local_c) < local_8) {
        local_20 = 0;
        msgType = evnt_multi(MU_TIMER|MU_BUTTON|MU_KEYBD,1,1,1,0,0,0,0,0,0,0,0,0,0,asStack_1e,0,0,
                             &g_ev_mouse_x,&g_ev_mouse_y,&g_ev_mbutton,&g_ev_kstate,&g_ev_key,
                             &g_ev_clicks,unaff_A3);
        if ((msgType & MU_KEYBD) != 0) {
          sVar2 = handle_dialog_key(tree,&local_20);
          if (sVar2 != 0) break;
          local_c = g_vbl_ticks;
        }
        if ((msgType & MU_BUTTON) != 0) {
          local_20 = objc_find(tree,0,8,g_ev_mouse_x,g_ev_mouse_y);
          if (local_20 != -1) {
            BVar3 = handle_form_object(tree,&local_20);
            if (BVar3 != NO) break;
          }
          local_c = g_vbl_ticks;
        }
        task_yield(0);
      }
      uVar1 = *(uint *)((long)&tree->ob_type + (long)(local_20 * 0x18));
      if ((uVar1 & 0xff00) == 0) break;
      wait_event2(tree,local_20,uVar1 >> 8);
    } while( true );
  }
  if ((phase & 4) != 0) {
    wind_update(END_MCTRL);
    close_window(WIN_BUDGET,arg3);
    obj_deselect(tree,local_20);
    redraw_all_windows();
  }
  return local_20;
}

short Rand2(short range)

{
  uint uVar1;
  int iVar2;
  short *psVar3;
  short *psVar4;
  
  psVar3 = ship_dir_dx;
  iVar2 = 5;
  uVar1 = 0;
  psVar4 = &g_sprite_frame_counter;
  do {
    psVar4 = psVar4 + -1;
    uVar1 = *psVar4 + uVar1;
    psVar3 = psVar3 + -1;
    *psVar3 = *psVar4;
    iVar2 = iVar2 + -1;
  } while (iVar2 != -1);
  *psVar4 = uVar1;
  iVar2 = (int)(uVar1 & 0x7fff) / (0x7fff / (range + 1));
  if (-1 < iVar2) {
    if (range < iVar2) {
      return range;
    }
    return iVar2;
  }
  return 0;
}

ulong sim_rand(int range)

{
  long lVar1;
  ulong uVar2;
  uint uVar3;
  int iVar4;
  short *psVar5;
  short *psVar6;
  
  psVar5 = river_smooth_dx;
  iVar4 = 3;
  uVar3 = 0;
  psVar6 = &SHORT_00057f5e;
  do {
    psVar6 = psVar6 + -1;
    uVar3 = *psVar6 + uVar3;
    psVar5 = psVar5 + -1;
    *psVar5 = *psVar6;
    iVar4 = iVar4 + -1;
  } while (iVar4 != -1);
  *psVar6 = uVar3;
  lVar1 = (long)(0x7fff / (range + 1));
  uVar2 = (long)(int)(uVar3 & 0x7fff) / lVar1;
  lVar1 = (long)(int)(uVar3 & 0x7fff) % lVar1;
  iVar4 = (int)uVar2;
  if (-1 < iVar4) {
    if (range < iVar4) {
      return CONCAT22((int)lVar1,range);
    }
    return lVar1 << 0x10 | uVar2 & 0xffff;
  }
  return lVar1 << 0x10;
}

short Rand(short range)

{
  uint uVar1;
  int iVar2;
  short *psVar3;
  short *psVar4;
  
  psVar3 = traffic_anim_valid;
  iVar2 = 5;
  uVar1 = 0;
  psVar4 = &g_rand_accum;
  do {
    psVar4 = psVar4 + -1;
    uVar1 = *psVar4 + uVar1;
    psVar3 = psVar3 + -1;
    *psVar3 = *psVar4;
    iVar2 = iVar2 + -1;
  } while (iVar2 != -1);
  *psVar4 = uVar1;
  iVar2 = (int)(uVar1 & 0x7fff) / (0x7fff / (range + 1));
  if (-1 < iVar2) {
    if (range < iVar2) {
      return range;
    }
    return iVar2;
  }
  return 0;
}

short srand(short seed)

{
  int in_D0w;
  int iVar1;
  short *psVar2;
  short *psVar3;
  
  psVar2 = traffic_anim_valid;
  psVar3 = &g_rand_accum;
  iVar1 = 5;
  do {
    psVar3 = psVar3 + -1;
    in_D0w = *psVar3 + in_D0w;
    psVar2 = psVar2 + -1;
    *psVar2 = *psVar3;
    iVar1 = iVar1 + -1;
  } while (iVar1 != -1);
  *psVar3 = in_D0w;
  return in_D0w;
}

BOOL rc_intersect(GRECT *r1,GRECT *r2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  
  iVar2 = r2->g_x;
  iVar1 = r1->g_x;
  iVar3 = iVar2;
  if (iVar2 <= iVar1) {
    iVar3 = iVar1;
  }
  iVar2 = r2->g_w + iVar2;
  iVar1 = r1->g_w + iVar1;
  if (iVar1 <= iVar2) {
    iVar2 = iVar1;
  }
  r2->g_x = iVar3;
  if (iVar2 - iVar3 != 0 && iVar3 <= iVar2) {
    r2->g_w = iVar2 - iVar3;
    iVar2 = r2->g_y;
    iVar1 = r1->g_y;
    iVar3 = iVar2;
    if (iVar2 <= iVar1) {
      iVar3 = iVar1;
    }
    iVar2 = r2->g_h + iVar2;
    iVar1 = r1->g_h + iVar1;
    if (iVar1 <= iVar2) {
      iVar2 = iVar1;
    }
    r2->g_y = iVar3;
    if (iVar2 - iVar3 != 0 && iVar3 <= iVar2) {
      r2->g_h = iVar2 - iVar3;
      return YES;
    }
  }
  return NO;
}

BOOL rect_equal(GRECT *p1,GRECT *p2)

{
  long lVar1;
  long lVar2;
  long lVar3;
  long lVar4;
  
  lVar1._0_2_ = p1->g_x;
  lVar1._2_2_ = p1->g_y;
  lVar3._0_2_ = p2->g_x;
  lVar3._2_2_ = p2->g_y;
  if ((lVar3 == lVar1) &&
     (lVar2._0_2_ = p1->g_w, lVar2._2_2_ = p1->g_h, lVar4._0_2_ = p2->g_w, lVar4._2_2_ = p2->g_h,
     lVar4 == lVar2)) {
    return YES;
  }
  return NO;
}

BOOL in_map_bounds(short x,short y)

{
  if (((uint)x < 120) && ((uint)y < 100)) {
    return YES;
  }
  return NO;
}

char * strrchr(char *s,short c)

{
  char cVar1;
  char *pcVar2;
  char *pcVar3;
  
  pcVar3 = s;
  do {
    pcVar2 = pcVar3 + 1;
    cVar1 = *pcVar3;
    pcVar3 = pcVar2;
  } while (cVar1 != '\0');
  do {
    pcVar2 = pcVar2 + -1;
    if ((char)c == *pcVar2) {
      return pcVar2;
    }
  } while (s != pcVar2);
  return (char *)0x0;
}

char * strncpy(char *dest,char *src,short limit)

{
  char cVar1;
  char *pcVar2;
  
  pcVar2 = dest;
  do {
    if (limit == 0) {
      return dest;
    }
    limit = limit + -1;
    cVar1 = *src;
    *pcVar2 = cVar1;
    pcVar2 = pcVar2 + 1;
    src = src + 1;
  } while (cVar1 != '\0');
  return dest;
}

char * strupr(char *s)

{
  byte bVar1;
  byte *pbVar2;
  
  for (pbVar2 = (byte *)s; bVar1 = *pbVar2, bVar1 != 0; pbVar2 = pbVar2 + 1) {
    if ((0x60 < bVar1) && (bVar1 < 0x7b)) {
      *pbVar2 = *pbVar2 - 0x20;
    }
  }
  return s;
}

char * strcat(char *dest,char *src)

{
  char cVar1;
  char *pcVar2;
  char *pcVar3;
  
  pcVar2 = dest;
  do {
    pcVar3 = pcVar2;
    pcVar2 = pcVar3 + 1;
  } while (*pcVar3 != '\0');
  do {
    cVar1 = *src;
    *pcVar3 = cVar1;
    pcVar3 = pcVar3 + 1;
    src = src + 1;
  } while (cVar1 != '\0');
  return dest;
}

short strlen(char *s)

{
  char cVar1;
  char *pcVar2;
  char *pcVar3;
  
  pcVar3 = s;
  do {
    pcVar2 = pcVar3 + 1;
    cVar1 = *pcVar3;
    pcVar3 = pcVar2;
  } while (cVar1 != '\0');
  return ((int)pcVar2 + -1) - (int)s;
}

char * strcpy(char *dest,char *src)

{
  char cVar1;
  char *pcVar2;
  
  pcVar2 = dest;
  do {
    cVar1 = *src;
    *pcVar2 = cVar1;
    src = src + 1;
    pcVar2 = pcVar2 + 1;
  } while (cVar1 != '\0');
  return dest;
}

/* dLibs 1.2 memset (MEMSET.S): 16-bit len byte fill; returns dest. (SimCity's own 16-bit WORD fill
   is memsetw.) */

char * memset(char *dest,short data,ushort len)

{
  char *pcVar1;
  
  pcVar1 = dest;
  while (len = len - 1, len != 0xffff) {
    *pcVar1 = (char)data;
    pcVar1 = pcVar1 + 1;
  }
  return dest;
}

/* memsetw(dst, val, nwords): 16-bit word analog of memset. Fills 'nwords' shorts with 'val',
   writing 2 words per long-store (odd-count handled). Returns void. NOT dLibs; used to init
   SimCity short[] arrays (e.g. 6x 240-word map buffers @0x73a08+). Byte memset is at 0x31afe. */

void memsetw(short *dst,short val,short nwords)

{
  int iVar1;
  
  iVar1 = nwords >> 1;
  if ((nwords & 1U) != 0) {
    *dst = val;
    dst = dst + 1;
  }
  while (iVar1 = iVar1 + -1, iVar1 != -1) {
    *(ulong *)dst = CONCAT22(val,val);
    dst = dst + 2;
  }
  return;
}

/* dLibs 1.2 memcpy (optimized variant): 16-bit len; same-parity fast word copy (eor/btst align
   check). NOT the generic MEMCPY.S. */

char * memcpy(char *dest,char *src,ushort len)

{
  int iVar1;
  char *pcVar2;
  char *pcVar3;
  
  pcVar2 = dest;
  if ((((ulong)dest ^ (ulong)src) & 1) == 0) {
    pcVar2 = src;
    pcVar3 = dest;
    if (((ulong)dest & 1) != 0) {
      pcVar2 = src + 1;
      pcVar3 = dest + 1;
      *dest = *src;
      len = len - 1;
    }
    iVar1 = (int)len >> 2;
    if ((len >> 1 & 1) != 0) {
      *(undefined2 *)pcVar3 = *(undefined2 *)pcVar2;
      pcVar2 = pcVar2 + 2;
      pcVar3 = pcVar3 + 2;
    }
    while (iVar1 = iVar1 + -1, iVar1 != -1) {
      *(undefined4 *)pcVar3 = *(undefined4 *)pcVar2;
      pcVar2 = pcVar2 + 4;
      pcVar3 = pcVar3 + 4;
    }
    if ((len & 1) != 0) {
      *pcVar3 = *pcVar2;
      return dest;
    }
  }
  else {
    while (len = len - 1, len != 0xffff) {
      *pcVar2 = *src;
      src = src + 1;
      pcVar2 = pcVar2 + 1;
    }
  }
  return dest;
}

long ldiv(long a,long b)

{
  long lVar1;
  ulonglong uVar2;
  
  if (b < 0) {
    a = a ^ 0x80000000;
  }
  uVar2 = i_ldiv();
  lVar1 = (long)(uVar2 >> 0x20);
  if (a < 0) {
    lVar1 = -lVar1;
  }
  return lVar1;
}

long lmul(long a,long b)

{
  long lVar1;
  
  if (b < 0) {
    a = a ^ 0x80000000;
  }
  lVar1 = i_lmul();
  if (a < 0) {
    lVar1 = -lVar1;
  }
  return lVar1;
}

long lrem(long a,long b)

{
  long lVar1;
  ulonglong uVar2;
  
  uVar2 = i_ldiv();
  lVar1 = (long)uVar2;
  if (a < 0) {
    lVar1 = -lVar1;
  }
  return lVar1;
}

ulong ldivu(ulong a,ulong b)

{
  ulonglong uVar1;
  
  uVar1 = i_ldiv();
  return (ulong)(uVar1 >> 0x20);
}

ulong lmulu(ulong a,ulong b)

{
  ulong uVar1;
  
  uVar1 = i_lmul();
  return uVar1;
}

ulong lremu(ulong a,ulong b)

{
  ulonglong uVar1;
  
  uVar1 = i_ldiv();
  return (ulong)uVar1;
}

/* dLibs 1.2 LMATH.S internal: A in D0, B in D1 -> D0 = A*B (32x32->32). Register convention (not
   cdecl). */

long i_lmul(void)

{
  ulong in_D0;
  ulong in_D1;
  
  return (in_D1 & 0xffff) * (in_D0 & 0xffff) +
         ((in_D1 >> 0x10) * (in_D0 & 0xffff) + (in_D0 >> 0x10) * (in_D1 & 0xffff)) * 0x10000;
}

/* dLibs 1.2 LMATH.S internal: A in D0, B in D1 -> D0 = A/B, D1 = A%B (unsigned). divu #0 traps on
   /0. Register convention. */

ulonglong i_ldiv(void)

{
  ulong in_D0;
  ulong in_D1;
  ulong uVar1;
  ulong uVar2;
  
  if (in_D1 == 0) {
    return 0x8000000080000000;
  }
  if (in_D0 <= in_D1) {
    if (in_D0 != in_D1) {
      return (ulonglong)in_D0;
    }
    return 0x100000000;
  }
  if (in_D1 == 1) {
    return (ulonglong)in_D0 << 0x20;
  }
  if (in_D0 < 0x10000) {
    return CONCAT44(in_D0 / (in_D1 & 0xffff),in_D0 % (in_D1 & 0xffff)) & 0xffffffffffff;
  }
  if (in_D1 < 0x10000) {
    uVar2 = CONCAT22((int)((in_D0 >> 0x10) % (in_D1 & 0xffff)),(int)in_D0);
    return CONCAT44(((in_D0 >> 0x10) / (in_D1 & 0xffff)) * 0x10000 +
                    (uVar2 / (in_D1 & 0xffff) & 0xffff),uVar2 % (in_D1 & 0xffff));
  }
  uVar1 = 1;
  uVar2 = 0;
  do {
    if (in_D0 <= in_D1) break;
    uVar1 = uVar1 * 2;
    in_D1 = in_D1 * 2;
  } while (-1 < (long)in_D1);
  do {
    if (in_D1 <= in_D0) {
      uVar2 = uVar1 | uVar2;
      in_D0 = in_D0 - in_D1;
    }
    in_D1 = in_D1 >> 1;
    uVar1 = uVar1 >> 1;
  } while (uVar1 != 0);
  return CONCAT44(uVar2,in_D0);
}
