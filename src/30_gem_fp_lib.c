/* 30_gem_fp_lib.c - auto-generated from Ghidra (pseudo-C, first pass) */
#include "../include/simcity.h"

short appl_init(void)

{
  int iVar1;
  short sVar2;
  void **ppvVar3;
  
  iVar1 = 0x1f;
  ppvVar3 = aes_pblock;
  do {
    *(undefined2 *)ppvVar3 = 0;
    iVar1 = iVar1 + -1;
    ppvVar3 = (void **)((long)ppvVar3 + 2);
  } while (iVar1 != -1);
  aes_pblock[0] = aes_contrl;
  aes_pblock[1] = aes_global;
  sVar2 = aes_call();
  return sVar2;
}

short appl_exit(void)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short appl_read(short ap_rid,short length,void *pbuff)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short appl_write(short ap_wid,short length,void *pbuff)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short appl_find(char *pname)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short appl_tplay(void *tbuffer,short tlength,short tscale)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short appl_trecord(void *tbuffer,short tlength)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

EVNT_MASK evnt_multi(EVNT_MASK flags,short bclk,short bmsk,short bstate,short m1flags,short m1x,
                    short m1y,short m1w,short m1h,short m2flags,short m2x,short m2y,short m2w,
                    short m2h,short *mepbuff,short tlc,short thc,short *pmx,short *pmy,short *pmb,
                    short *pks,short *pkc,short *pkr,short *pbr)

{
  EVNT_MASK EVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  aes_call2();
                    /* WARNING: Could not recover jumptable at 0x000431dc. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  EVar1 = (*UNRECOVERED_JUMPTABLE)();
  return EVar1;
}

short form_do(OBJECT *form,short start)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short form_error(short errnum)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short form_dial(FORM_DIAL_MODE dtype,short x1,short y1,short w1,short h1,short x2,short y2,short w2,
               short h2)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short form_center(OBJECT *tree,short *pcx,short *pcy,short *pcw,short *pch)

{
  short sVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  aes_call2();
                    /* WARNING: Could not recover jumptable at 0x00043226. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  sVar1 = (*UNRECOVERED_JUMPTABLE)();
  return sVar1;
}

short form_alert(short defbut,char *astr)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short fsel_exinput(char *path,char *file,short *button,char *label)

{
  short sVar1;
  code *UNRECOVERED_JUMPTABLE;
  bool bVar2;
  undefined2 uStack_20;
  undefined2 uStack_1a;
  undefined2 uStack_8;
  undefined2 uStack_6;
  
  if ((aes_global[0] != 0x104) && (aes_global[0] < 0x130)) {
    bVar2 = g_fsel_scratch[0] == 0;
    g_fsel_scratch[0] = g_fsel_scratch[0] | 0x80;
    if (bVar2) {
      g_fsel_scratch[0x1e] = 0;
      g_fsel_scratch[0x1f] = 4;
      g_fsel_scratch[0x20] = 0x32;
      g_fsel_scratch[0x21] = 0x90;
      g_fsel_scratch[0x22] = 0;
      g_fsel_scratch[0x23] = 4;
      g_fsel_scratch[0x24] = 0x32;
      g_fsel_scratch[0x25] = 0x90;
      g_fsel_scratch[0x42] = 0;
      g_fsel_scratch[0x43] = 4;
      g_fsel_scratch[0x44] = 0x32;
      g_fsel_scratch[0x45] = 0xa4;
      g_fsel_scratch[2] = 0;
      g_fsel_scratch[3] = 4;
      g_fsel_scratch[4] = 0x32;
      g_fsel_scratch[5] = 0xc0;
      g_fsel_scratch[0x10] = 0;
      g_fsel_scratch[0x11] = 8;
      g_fsel_scratch[8] = 0;
      g_fsel_scratch[9] = 3;
      aes_ctrl();
      aes_ctrl();
      g_fsel_scratch[0x14] = 0;
      g_fsel_scratch[0x15] = 4;
      g_fsel_scratch._18_2_ = uStack_20;
      g_fsel_scratch._22_2_ = 0x3342;
      g_fsel_scratch._24_2_ = uStack_1a;
      aes_ctrl();
      g_fsel_scratch._72_2_ = g_fsel_scratch._72_2_ + -0x2a;
      g_fsel_scratch._20_2_ = g_fsel_scratch._20_2_ + -0x2a;
    }
    g_fsel_scratch._26_4_ = label;
    aes_ctrl();
    aes_ctrl();
    aes_ctrl();
    *button = uStack_6;
    return uStack_8;
  }
  aes_call2();
                    /* WARNING: Could not recover jumptable at 0x00043288. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  sVar1 = (*UNRECOVERED_JUMPTABLE)();
  return sVar1;
}

/* GEMFAST 1.2 (AESFAST/VDIFAST, Public Domain by Ian Lepore, 04/06/89). = AESCOMN.S 'aes_do': jmp
   entry, fills aesblock control array via movep.l d0,control+1 (d0 = packed
   opcode/nintin/nintout/naddrin), A1=intin A0=addrin, moveq #0xC8,d0; trap #2; returns intout[0] in
   d0 (CCR matched). */

long aes_ctrl(void)

{
  undefined4 in_D0;
  undefined4 in_A0;
  undefined4 in_A1;
  undefined4 unaff_A2;
  long unaff_A4;
  
  *(char *)(unaff_A4 + 0x19) = (char)((ulong)in_D0 >> 0x18);
  *(char *)(unaff_A4 + 0x1b) = (char)((ulong)in_D0 >> 0x10);
  *(char *)(unaff_A4 + 0x1d) = (char)((ulong)in_D0 >> 8);
  *(char *)(unaff_A4 + 0x1f) = (char)in_D0;
  *(undefined4 *)(unaff_A4 + 0x10) = in_A0;
  *(undefined4 *)(unaff_A4 + 8) = in_A1;
  *(undefined4 *)(unaff_A4 + 0xc) = unaff_A2;
  __m68k_trap(2);
  return CONCAT22((int)((ulong)in_D0 >> 0x10),200);
}

short gem_fsel_dialog(void)

{
  short sVar1;
  long unaff_A6;
  bool bVar2;
  undefined2 uStack_18;
  undefined2 uStack_12;
  
  bVar2 = g_fsel_scratch[0] == 0;
  g_fsel_scratch[0] = g_fsel_scratch[0] | 0x80;
  if (bVar2) {
    g_fsel_scratch[0x1e] = 0;
    g_fsel_scratch[0x1f] = 4;
    g_fsel_scratch[0x20] = 0x32;
    g_fsel_scratch[0x21] = 0x90;
    g_fsel_scratch[0x22] = 0;
    g_fsel_scratch[0x23] = 4;
    g_fsel_scratch[0x24] = 0x32;
    g_fsel_scratch[0x25] = 0x90;
    g_fsel_scratch[0x42] = 0;
    g_fsel_scratch[0x43] = 4;
    g_fsel_scratch[0x44] = 0x32;
    g_fsel_scratch[0x45] = 0xa4;
    g_fsel_scratch[2] = 0;
    g_fsel_scratch[3] = 4;
    g_fsel_scratch[4] = 0x32;
    g_fsel_scratch[5] = 0xc0;
    g_fsel_scratch[0x10] = 0;
    g_fsel_scratch[0x11] = 8;
    g_fsel_scratch[8] = 0;
    g_fsel_scratch[9] = 3;
    aes_ctrl();
    aes_ctrl();
    g_fsel_scratch[0x14] = 0;
    g_fsel_scratch[0x15] = 4;
    g_fsel_scratch._18_2_ = uStack_18;
    g_fsel_scratch._22_2_ = 0x3342;
    g_fsel_scratch._24_2_ = uStack_12;
    aes_ctrl();
    g_fsel_scratch._72_2_ = g_fsel_scratch._72_2_ + -0x2a;
    g_fsel_scratch._20_2_ = g_fsel_scratch._20_2_ + -0x2a;
  }
  g_fsel_scratch._26_4_ = *(undefined4 *)(unaff_A6 + 0x14);
  aes_ctrl();
  aes_ctrl();
  aes_ctrl();
  sVar1 = *(short *)(unaff_A6 + -4);
  **(undefined2 **)(unaff_A6 + 0x10) = *(undefined2 *)(unaff_A6 + -2);
  return sVar1;
}

short graf_handle(short *pwchar,short *phchar,short *pwbox,short *phbox)

{
  short sVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  aes_call2();
                    /* WARNING: Could not recover jumptable at 0x000433fe. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  sVar1 = (*UNRECOVERED_JUMPTABLE)();
  return sVar1;
}

short graf_mkstate(short *pmx,short *pmy,short *pmstate,short *pkstate)

{
  short sVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  aes_call2();
                    /* WARNING: Could not recover jumptable at 0x000433fe. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  sVar1 = (*UNRECOVERED_JUMPTABLE)();
  return sVar1;
}

short graf_mouse(GRAF_CURSOR m_number,void *m_addr)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short graf_movebox(short w,short h,short srcx,short srcy,short dstx,short dsty)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short graf_growbox(short x1,short y1,short w1,short h1,short x2,short y2,short w2,short h2)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short graf_shrinkbox(short x1,short y1,short w1,short h1,short x2,short y2,short w2,short h2)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short menu_bar(OBJECT *tree,short showflag)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short menu_icheck(OBJECT *tree,MENU_ITEM item,short checked)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short menu_ienable(OBJECT *tree,short itemnum,short enableflag)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short menu_tnormal(OBJECT *tree,short titlenum,BOOL normalflag)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short menu_text(OBJECT *tree,short inum,char *text)

{
  undefined2 local_6;
  
  aes_call2();
  return local_6;
}

short objc_add(OBJECT *tree,short parent,short child)

{
  short extraout_D0w;
  
  aes_tailA();
  return extraout_D0w;
}

short objc_delete(OBJECT *tree,short delob)

{
  short extraout_D0w;
  
  aes_tailA();
  return extraout_D0w;
}

short objc_draw(OBJECT *tree,short drawob,short depth,short xc,short yc,short wc,short hc)

{
  short extraout_D0w;
  
  aes_tailA();
  return extraout_D0w;
}

short objc_find(OBJECT *tree,short startob,short depth,short mx,short my)

{
  short extraout_D0w;
  
  aes_tailA();
  return extraout_D0w;
}

short objc_order(OBJECT *tree,short mov_obj,short newpos)

{
  short extraout_D0w;
  
  aes_tailA();
  return extraout_D0w;
}

short objc_change(OBJECT *tree,short drawob,short xc,short yc,short wc,short hc,short newstate,
                 short redraw)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

void aes_tailA(void)

{
  aes_call();
  return;
}

short objc_offset(OBJECT *tree,short obj,short *poffx,short *poffy)

{
  short sVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  aes_call2();
                    /* WARNING: Could not recover jumptable at 0x000434e4. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  sVar1 = (*UNRECOVERED_JUMPTABLE)();
  return sVar1;
}

short objc_edit(OBJECT *tree,short obj,short inchar,short *idx,short kind)

{
  undefined2 in_stack_00000012;
  undefined2 local_8;
  undefined2 local_6;
  
  aes_call2();
  *_kind = local_6;
  return local_8;
}

short rsrc_load(char *rsname)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

short rsrc_free(void)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

void * rsrc_gaddr(R_TYPE type,short index)

{
  undefined2 extraout_D0u;
  void *in_stack_00000008;
  undefined2 local_6;
  
  aes_pblock[5] = in_stack_00000008;
  aes_contrl[4] = 1;
  aes_call2();
  aes_pblock[5] = (void *)0x0;
  aes_contrl[4] = 0;
  return (void *)CONCAT22(extraout_D0u,local_6);
}

short wind_create(short kind,short wx,short wy,short ww,short wh)

{
  short extraout_D0w;
  
  aes_tailB();
  return extraout_D0w;
}

short wind_open(short handle,short wx,short wy,short ww,short wh)

{
  short extraout_D0w;
  
  aes_tailB();
  return extraout_D0w;
}

short wind_close(short handle)

{
  short extraout_D0w;
  
  aes_tailB();
  return extraout_D0w;
}

short wind_delete(short handle)

{
  short extraout_D0w;
  
  aes_tailB();
  return extraout_D0w;
}

short wind_set(short handle,WIND_FIELD field,short w1,short w2,short w3,short w4)

{
  short extraout_D0w;
  
  aes_tailB();
  return extraout_D0w;
}

short wind_find(short mx,short my)

{
  short extraout_D0w;
  
  aes_tailB();
  return extraout_D0w;
}

short wind_update(WIND_UPDATE begend)

{
  short extraout_D0w;
  
  aes_tailB();
  return extraout_D0w;
}

short wind_new(void)

{
  short sVar1;
  
  sVar1 = aes_call();
  return sVar1;
}

void aes_tailB(void)

{
  aes_call();
  return;
}

short wind_get(short handle,WIND_FIELD field,short *pw1,short *pw2,short *pw3,short *pw4)

{
  short sVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  aes_call2();
                    /* WARNING: Could not recover jumptable at 0x000435ce. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  sVar1 = (*UNRECOVERED_JUMPTABLE)();
  return sVar1;
}

short wind_calc(WIND_CALC type,short kind,short x,short y,short w,short h,short *px,short *py,
               short *pw,short *ph)

{
  short sVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  aes_call2();
                    /* WARNING: Could not recover jumptable at 0x000435ec. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  sVar1 = (*UNRECOVERED_JUMPTABLE)();
  return sVar1;
}

/* GEMFAST 1.2 (AESFAST/VDIFAST, Public Domain by Ian Lepore, 04/06/89). = AESCOMN.S 'aes_call': jsr
   entry variant, builds intout ptr from d2+a6, trap #2 (d0=0xC8), returns aes_return ptr in a0 for
   the wrapper to jmp to (copies intout[] back to caller vars). */

short aes_call(void)

{
  undefined4 in_D0;
  void *in_A0;
  void *in_A1;
  short sStack_2;
  
  aes_contrl[0]._1_1_ = (char)((ulong)in_D0 >> 0x18);
  aes_contrl[1]._1_1_ = (char)((ulong)in_D0 >> 0x10);
  aes_contrl[2]._1_1_ = (char)((ulong)in_D0 >> 8);
  aes_contrl[3]._1_1_ = (char)in_D0;
  aes_pblock[2] = in_A1;
  aes_pblock[4] = in_A0;
  aes_pblock[3] = &sStack_2;
  __m68k_trap(2);
  return sStack_2;
}

short aes_call2(void)

{
  undefined4 in_D0;
  long unaff_D2;
  void *in_A0;
  void *in_A1;
  long unaff_A6;
  
  aes_contrl[0]._1_1_ = (char)((ulong)in_D0 >> 0x18);
  aes_contrl[1]._1_1_ = (char)((ulong)in_D0 >> 0x10);
  aes_contrl[2]._1_1_ = (char)((ulong)in_D0 >> 8);
  aes_contrl[3]._1_1_ = (char)in_D0;
  aes_pblock[2] = in_A1;
  aes_pblock[4] = in_A0;
  aes_pblock[3] = (void *)(unaff_A6 + unaff_D2);
  __m68k_trap(2);
  return 200;
}

/* vdi_1in(handle, opcode=D0, intin): generic VDI call, 1 int_in. opcode passed in D0. */

void vdi_1in(void)

{
  vdi_ctrl();
  return;
}

short vswr_mode(short handle,WRITE_MODE mode)

{
  short extraout_D0w;
  
  vdi_1in();
  return extraout_D0w;
}

short vsl_type(short handle,short style)

{
  short extraout_D0w;
  
  vdi_1in();
  return extraout_D0w;
}

void vsl_udsty(short handle,short pattern)

{
  vdi_1in();
  return;
}

short vsl_color(short handle,COLOR color)

{
  short extraout_D0w;
  
  vdi_1in();
  return extraout_D0w;
}

short vsm_type(short handle,short symbol)

{
  short extraout_D0w;
  
  vdi_1in();
  return extraout_D0w;
}

short vsm_color(short handle,short color)

{
  short extraout_D0w;
  
  vdi_1in();
  return extraout_D0w;
}

short vst_rotation(short handle,short angle)

{
  short extraout_D0w;
  
  vdi_1in();
  return extraout_D0w;
}

short vst_font(short handle,short font)

{
  short extraout_D0w;
  
  vdi_1in();
  return extraout_D0w;
}

short vst_color(short handle,short color)

{
  short extraout_D0w;
  
  vdi_1in();
  return extraout_D0w;
}

short vst_effects(short handle,short effects)

{
  short extraout_D0w;
  
  vdi_1in();
  return extraout_D0w;
}

short vsf_interior(short handle,FILL_PATTERN style)

{
  short extraout_D0w;
  
  vdi_1in();
  return extraout_D0w;
}

short vsf_style(short handle,short index)

{
  short extraout_D0w;
  
  vdi_1in();
  return extraout_D0w;
}

short vsf_color(short handle,short color)

{
  short extraout_D0w;
  
  vdi_1in();
  return extraout_D0w;
}

short vsf_perimeter(short handle,short per_vis)

{
  short extraout_D0w;
  
  vdi_1in();
  return extraout_D0w;
}

void v_opnvwk(short *work_in,short *handle,short *work_out)

{
  __m68k_trap(2);
  *handle = *handle;
  return;
}

/* vdi_0in(handle, opcode=D0): generic VDI call, no in-params. opcode in D0. */

void vdi_0in(void)

{
  vdi_ctrl();
  return;
}

void v_clsvwk(short handle)

{
  vdi_0in();
  return;
}

void v_clswk(short handle)

{
  vdi_0in();
  return;
}

void v_clrwk(short handle)

{
  vdi_0in();
  return;
}

void v_updwk(short handle)

{
  vdi_0in();
  return;
}

/* vs_clip(handle, clip_flag, pxy[4]): VDI 129. n_intin=1, n_ptsin=2. */

void vs_clip(short handle,short clip_flag,GRECT *pxyarray)

{
  vdi_ctrl();
  return;
}

/* vdi_ptsin(handle, opcode=D0, n=D2, pxy=A0): generic VDI call with ptsin array. */

void vdi_ptsin(void)

{
  vdi_ctrl();
  return;
}

void v_pline(short handle,short count,short *pxyarray)

{
  vdi_ptsin();
  return;
}

/* GEMFAST 1.2 (AESFAST/VDIFAST, Public Domain by Ian Lepore, 04/06/89). = VDICOMN.S 'vdicall':
   moveq #0x73,d0; move.l sp,d1 (VDI param block contrl/intin/ptsin/intout/ptsout); trap #2; returns
   intout[0] from -2(a6). */

short vdi_ctrl(void)

{
  long unaff_A6;
  
  __m68k_trap(2);
  return *(short *)(unaff_A6 + -2);
}

/* FPLIB 2.0 fpcmp (FPCMP.S, Ruegg/Brooks): FFP compare. If BOTH negative, swaps args (fixes
   sign-magnitude ordering), then cmp.b (sign+exp) and cmp.l (mantissa). Returns via CONDITION CODES
   - caller branches on the compare result. */

int fp_cmp(float a,float b)

{
  int iVar1;
  
  iVar1 = SUB42(a,0);
  if ((char)(SUB41(b,0) & SUB41(a,0)) < '\0') {
    iVar1 = SUB42(b,0);
  }
  return iVar1;
}

/* FPLIB 2.0 fpneg (FPCMP.S): FFP negate = flip sign bit (eor #0x80). 0.0 stays 0.0 (no -0). */

float fp_neg(float a)

{
  float fVar1;
  
  fVar1 = 0.0;
  if (a != 0.0) {
    fVar1 = (float)((ulong)a ^ 0x80);
  }
  return fVar1;
}

/* Sozobon FFP conversion (compiler runtime, not FPLIB): signed long -> FFP float. */

float fp_itof(long i)

{
  float fVar1;
  undefined2 local_6;
  
  if (i < 0) {
    local_6 = 0x80;
    i = -i;
  }
  else {
    local_6 = 0;
  }
  fVar1 = fp_ultof(i);
  return (float)((long)local_6 | (ulong)fVar1);
}

/* Sozobon FFP conversion: unsigned long -> FFP float. */

float fp_ultof(ulong u)

{
  float fVar1;
  int iVar2;
  
  if (u == 0) {
    fVar1 = 0.0;
  }
  else {
    iVar2 = 0x60;
    for (; 0 < (long)u; u = u * 2) {
      iVar2 = iVar2 + -1;
    }
    fVar1 = (float)((long)iVar2 | u & 0xffffff00);
  }
  return fVar1;
}

/* Sozobon FFP conversion: FFP float -> signed long (truncate). */

long fp_ftoi(float f)

{
  ulong uVar1;
  
  if (((ulong)f & 0x80) == 0) {
    uVar1 = fp_ftoul(f);
    if ((long)uVar1 < 0) {
      uVar1 = 0x7fffffff;
    }
  }
  else {
    uVar1 = fp_ftoul((float)((ulong)f ^ 0x80));
    if ((long)uVar1 < 0) {
      uVar1 = 0x80000000;
    }
    else {
      uVar1 = -uVar1;
    }
  }
  return uVar1;
}

/* Sozobon FFP conversion: FFP float -> unsigned long (truncate). */

ulong fp_ftoul(float f)

{
  uint uVar2;
  ulong uVar1;
  
  uVar2 = SUB42(f,0) & 0x7f;
  if ((uVar2 < 0x40) || (((ulong)f & 0xffffff00) == 0)) {
    uVar1 = 0;
  }
  else if (uVar2 < 0x61) {
    uVar1 = ((ulong)f & 0xffffff00) >> ((long)(int)(0x20 - (uVar2 - 0x40)) & 0x3fU);
  }
  else {
    uVar1 = 0xffffffff;
  }
  return uVar1;
}

/* FPLIB 2.0 fpdiv (FPDIV.S, Brooks): FFP divide via 26-bit shift/subtract loop; subtracts exponents
   (+0x41 adjust), normalize, round-to-even. num=0 ->0, div-by-0 -> +/-HUGE. */

float fp_div(float a,float b)

{
  int iVar1;
  long lVar2;
  ulong uVar3;
  int iVar4;
  ulong uVar5;
  ulong uVar6;
  
  lVar2 = 0;
  if (a == 0.0) {
    return 0.0;
  }
  if (b != 0.0) {
    uVar3 = (ulong)a & 0xffffff00;
    uVar5 = (ulong)b & 0xffffff00;
    uVar6 = 0x2000000;
    do {
      if (uVar5 <= uVar3) {
        lVar2 = uVar6 + lVar2;
        uVar3 = uVar3 - uVar5;
      }
      uVar5 = uVar5 >> 1;
      uVar6 = uVar6 >> 1;
    } while (uVar6 != 0);
    uVar5 = lVar2 * 0x40;
    if (uVar3 != 0) {
      uVar5 = uVar5 + 2;
    }
    iVar1 = (uint)(a._3_1_ & 0x7f) - (uint)(b._3_1_ & 0x7f);
    iVar4 = iVar1 + 0x41;
    if (-1 < (long)uVar5) {
      iVar4 = iVar1 + 0x40;
      uVar5 = uVar5 * 2;
    }
    uVar3 = uVar5 + 0x80;
    if (0xffffff7f < uVar5) {
      uVar3 = uVar3 >> 1 | 0x80000000;
      iVar4 = iVar4 + 1;
    }
    if ((char)uVar3 == '\0') {
      uVar3 = uVar3 & 0xfffffe00;
    }
    if (iVar4 < 1) {
      return 0.0;
    }
    if (iVar4 < 0x80) goto LAB_000439b4;
  }
  uVar3 = 0xffffffff;
  iVar4 = 0x7f;
LAB_000439b4:
  return (float)CONCAT31((int3)(uVar3 >> 8),(b._3_1_ ^ a._3_1_) & 0x80 | (byte)iVar4);
}

/* FPLIB 2.0 fpsub (FPADD.S): negates B's sign byte (eor #0x80,11(sp)) then FALLS THROUGH into
   fp_add@0x439da (6 bytes below). */

float fp_sub(float a,float b)

{
  byte bVar1;
  long lVar2;
  byte bVar5;
  ulong uVar3;
  ulong uVar4;
  byte bVar7;
  ulong uVar6;
  ulong uVar8;
  char cVar9;
  bool bVar10;
  bool bVar11;
  
  b = (float)((ulong)b ^ 0x80);
  bVar5 = SUB41(a,0);
  bVar7 = SUB41(b,0);
  if ((char)(bVar7 ^ bVar5) < '\0') {
    bVar1 = bVar5 & 0x7f;
    uVar6 = (ulong)a & 0xffffff7f;
    bVar7 = bVar7 & 0x7f;
    uVar3 = (ulong)b & 0xffffff7f;
    bVar11 = SBORROW1(bVar7,bVar1);
    bVar10 = (char)(bVar7 - bVar1) < '\0';
    if (bVar7 == bVar1) {
      bVar11 = SBORROW4(uVar3,uVar6);
      bVar10 = (long)(uVar3 - uVar6) < 0;
    }
    uVar4 = uVar6;
    uVar8 = uVar6;
    if ((bVar7 != bVar1 || uVar3 != uVar6) && bVar11 == bVar10) {
      uVar8 = (ulong)bVar7;
      a = (float)(ulong)(byte)~bVar5;
      uVar4 = uVar3;
      uVar3 = uVar6;
    }
    bVar5 = (byte)uVar8;
    bVar7 = (char)uVar4 - (char)uVar3;
    uVar4 = uVar4 & 0xffffff00;
    if ('\x19' < (char)bVar7) goto LAB_00043a32;
    lVar2 = uVar4 - ((uVar3 & 0xffffff00) >> (bVar7 & 0x3f));
    if (lVar2 == 0) {
      return 0.0;
    }
    for (; -1 < lVar2; lVar2 = lVar2 * 2) {
      cVar9 = (char)uVar8;
      bVar5 = cVar9 - 1;
      uVar8 = (ulong)bVar5;
      if (bVar5 == 0 || SBORROW1(cVar9,'\x01') != (long)((ulong)bVar5 << 0x18) < 0) {
        return 0.0;
      }
    }
    uVar4 = lVar2 + 0x80;
LAB_00043a2a:
    if ((char)uVar4 == '\0') {
      uVar4 = uVar4 & 0xfffffe00;
    }
  }
  else {
    bVar5 = bVar5 & 0x7f;
    uVar6 = (ulong)a & 0xffffff7f;
    bVar7 = bVar7 & 0x7f;
    uVar3 = (ulong)b & 0xffffff7f;
    bVar11 = SBORROW1(bVar7,bVar5);
    bVar10 = (char)(bVar7 - bVar5) < '\0';
    if (bVar7 == bVar5) {
      bVar11 = SBORROW4(uVar3,uVar6);
      bVar10 = (long)(uVar3 - uVar6) < 0;
    }
    uVar4 = uVar6;
    uVar8 = uVar6;
    if ((bVar7 != bVar5 || uVar3 != uVar6) && bVar11 == bVar10) {
      uVar8 = (ulong)bVar7;
      uVar4 = uVar3;
      uVar3 = uVar6;
    }
    bVar5 = (byte)uVar8;
    bVar7 = (char)uVar4 - (char)uVar3;
    uVar4 = uVar4 & 0xffffff00;
    if ('\x18' < (char)bVar7) goto LAB_00043a32;
    uVar6 = (uVar3 & 0xffffff00) >> (bVar7 & 0x3f);
    uVar3 = uVar6 + uVar4;
    if (CARRY4(uVar6,uVar4)) {
      uVar3 = (ulong)CARRY4(uVar6,uVar4) << 0x1f | uVar3 >> 1;
      bVar5 = bVar5 + 1;
      if (-1 < (long)((ulong)bVar5 << 0x18)) goto LAB_00043a72;
    }
    else {
LAB_00043a72:
      uVar4 = uVar3 + 0x80;
      if (0xffffff7f >= uVar3) goto LAB_00043a2a;
      uVar4 = (ulong)(0xffffff7f < uVar3) << 0x1f | uVar4 >> 1;
      bVar5 = bVar5 + 1;
      if (-1 < (long)((ulong)bVar5 << 0x18)) goto LAB_00043a32;
    }
    uVar4 = 0xffffffff;
    bVar5 = 0x7f;
  }
LAB_00043a32:
  return (float)CONCAT31((int3)(uVar4 >> 8),SUB41(a,0) & 0x80 | bVar5);
}

/* FPLIB 2.0 fpadd (FPADD.S, Ruegg/Brooks): FFP add. Stack args (4/8(sp)), result D0. Aligns
   exponents, sign-magnitude add/sub of 24-bit mantissas, normalize, round-to-even (Knuth). Overflow
   -> +/-HUGE, underflow -> 0. Motorola FFP (Fast Floating Point): bits[31:8]=24-bit mantissa
   (implicit MSB just left of point), bit[7]=sign, bits[6:0]=exponent excess-64 (BIAS 0x40);
   sign-magnitude; 0.0=0x00000000, 1.0=0x80000041, -0.75=0xC00000C0. */

float fp_add(float a,float b)

{
  byte bVar1;
  long lVar2;
  byte bVar5;
  ulong uVar3;
  ulong uVar4;
  byte bVar7;
  ulong uVar6;
  ulong uVar8;
  char cVar9;
  bool bVar10;
  bool bVar11;
  
  bVar5 = SUB41(a,0);
  bVar7 = SUB41(b,0);
  if ((char)(bVar7 ^ bVar5) < '\0') {
    bVar1 = bVar5 & 0x7f;
    uVar6 = (ulong)a & 0xffffff7f;
    bVar7 = bVar7 & 0x7f;
    uVar3 = (ulong)b & 0xffffff7f;
    bVar11 = SBORROW1(bVar7,bVar1);
    bVar10 = (char)(bVar7 - bVar1) < '\0';
    if (bVar7 == bVar1) {
      bVar11 = SBORROW4(uVar3,uVar6);
      bVar10 = (long)(uVar3 - uVar6) < 0;
    }
    uVar4 = uVar6;
    uVar8 = uVar6;
    if ((bVar7 != bVar1 || uVar3 != uVar6) && bVar11 == bVar10) {
      uVar8 = (ulong)bVar7;
      a = (float)(ulong)(byte)~bVar5;
      uVar4 = uVar3;
      uVar3 = uVar6;
    }
    bVar5 = (byte)uVar8;
    bVar7 = (char)uVar4 - (char)uVar3;
    uVar4 = uVar4 & 0xffffff00;
    if ('\x19' < (char)bVar7) goto LAB_00043a32;
    lVar2 = uVar4 - ((uVar3 & 0xffffff00) >> (bVar7 & 0x3f));
    if (lVar2 == 0) {
      return 0.0;
    }
    for (; -1 < lVar2; lVar2 = lVar2 * 2) {
      cVar9 = (char)uVar8;
      bVar5 = cVar9 - 1;
      uVar8 = (ulong)bVar5;
      if (bVar5 == 0 || SBORROW1(cVar9,'\x01') != (long)((ulong)bVar5 << 0x18) < 0) {
        return 0.0;
      }
    }
    uVar4 = lVar2 + 0x80;
LAB_00043a2a:
    if ((char)uVar4 == '\0') {
      uVar4 = uVar4 & 0xfffffe00;
    }
  }
  else {
    bVar5 = bVar5 & 0x7f;
    uVar6 = (ulong)a & 0xffffff7f;
    bVar7 = bVar7 & 0x7f;
    uVar3 = (ulong)b & 0xffffff7f;
    bVar11 = SBORROW1(bVar7,bVar5);
    bVar10 = (char)(bVar7 - bVar5) < '\0';
    if (bVar7 == bVar5) {
      bVar11 = SBORROW4(uVar3,uVar6);
      bVar10 = (long)(uVar3 - uVar6) < 0;
    }
    uVar4 = uVar6;
    uVar8 = uVar6;
    if ((bVar7 != bVar5 || uVar3 != uVar6) && bVar11 == bVar10) {
      uVar8 = (ulong)bVar7;
      uVar4 = uVar3;
      uVar3 = uVar6;
    }
    bVar5 = (byte)uVar8;
    bVar7 = (char)uVar4 - (char)uVar3;
    uVar4 = uVar4 & 0xffffff00;
    if ('\x18' < (char)bVar7) goto LAB_00043a32;
    uVar6 = (uVar3 & 0xffffff00) >> (bVar7 & 0x3f);
    uVar3 = uVar6 + uVar4;
    if (CARRY4(uVar6,uVar4)) {
      uVar3 = (ulong)CARRY4(uVar6,uVar4) << 0x1f | uVar3 >> 1;
      bVar5 = bVar5 + 1;
      if (-1 < (long)((ulong)bVar5 << 0x18)) goto LAB_00043a72;
    }
    else {
LAB_00043a72:
      uVar4 = uVar3 + 0x80;
      if (0xffffff7f >= uVar3) goto LAB_00043a2a;
      uVar4 = (ulong)(0xffffff7f < uVar3) << 0x1f | uVar4 >> 1;
      bVar5 = bVar5 + 1;
      if (-1 < (long)((ulong)bVar5 << 0x18)) goto LAB_00043a32;
    }
    uVar4 = 0xffffffff;
    bVar5 = 0x7f;
  }
LAB_00043a32:
  return (float)CONCAT31((int3)(uVar4 >> 8),SUB41(a,0) & 0x80 | bVar5);
}

/* FPLIB 2.0 fpmul (FPMUL.S, Ruegg/Brooks): FFP multiply. Adds exponents (excess-64, -0x40),
   24x24->mantissa product (mulu pieces), normalize, round-to-even. x*0=0, overflow->+/-HUGE. */

float fp_mul(float a,float b)

{
  int iVar1;
  long lVar2;
  ulong uVar3;
  ulong uVar4;
  uint uVar5;
  uint uVar6;
  ulong uVar7;
  ulong uVar8;
  
  if (((ulong)a & 0x7f) != 0) {
    if (((ulong)b & 0x7f) != 0) {
      iVar1 = (SUB42(b,0) & 0x7f) + (SUB42(a,0) & 0x7f);
      uVar5 = iVar1 - 0x40;
      uVar7 = ((ulong)b & 0xff00) * ((ulong)a >> 0x10);
      uVar4 = (((ulong)a & 0xff00) * ((ulong)b & 0xff00) >> 0x10) +
              ((ulong)a & 0xff00) * ((ulong)b >> 0x10);
      lVar2 = uVar4 + uVar7;
      uVar6 = (uint)((ulong)lVar2 >> 0x10);
      if (CARRY4(uVar4,uVar7)) {
        uVar4 = CONCAT22(uVar6,1);
      }
      else {
        uVar4 = (ulong)uVar6 << 0x10;
      }
      uVar8 = uVar4 << 0x10 | uVar4 >> 0x10;
      uVar3 = ((ulong)a >> 0x10) * ((ulong)b >> 0x10);
      uVar4 = uVar8 + uVar3;
      uVar7 = uVar4;
      if (CARRY4(uVar8,uVar3)) {
        uVar4 = uVar4 >> 1 | 0x80000000;
        uVar5 = iVar1 - 0x3f;
        uVar7 = (ulong)uVar5 << 0x10;
      }
      if (-1 < (long)uVar7) {
        uVar4 = uVar4 * 2;
        uVar5 = uVar5 - 1;
      }
      uVar7 = uVar4 + 0x80;
      if (0xffffff7f < uVar4) {
        uVar7 = uVar7 >> 1 | 0x80000000;
        uVar5 = uVar5 + 1;
      }
      if (((char)uVar7 == '\0') && ((int)lVar2 == 0)) {
        uVar7 = uVar7 & 0xfffffe00;
      }
      if (0 < (int)uVar5) {
        if (0x7f < (int)uVar5) {
          uVar5 = 0x7f;
          uVar7 = 0xffffffff;
        }
        return (float)CONCAT31((int3)(uVar7 >> 8),(a._3_1_ ^ b._3_1_) & 0x80 | (byte)uVar5);
      }
    }
    a = 0.0;
  }
  return a;
}
