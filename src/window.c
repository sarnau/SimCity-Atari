/*
 * window.c - GEM window lifecycle  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  SimCity's
 * thin window manager over g_window_table[WINDOW_ID] (a WINDOW[4]: edit/maps/graphs/
 * budget).  These drive the AES via the GEMFAST wrappers (wind_*, win_calc, graf_*,
 * objc_draw, ...) - that binding library is NOT reconstructed here, only called.
 *
 * Sozobon C: int = 16-bit.  Ghidra's per-field `*(t*)(&g_window_table[0].f + win<<5)`
 * pointer math is just g_window_table[win].f (WINDOW is 32 bytes); the do/while blocks
 * are GRECT struct copies.
 */
#include "../include/simcity.h"


/* wind_get for window `win` (via g_window_table), returning the field's rect in `out`. */
void win_get(win, field, out)
GRECT *out;                                      /* not a register: loaded into a0 once */
WINDOW_ID win;
WIND_FIELD field;
{
    wind_get(g_window_table[win].handle, field, &out->g_x, &out->g_y, &out->g_w, &out->g_h);
}

/* wind_set for window `win` from the rect `vals`. */
void win_set(win, field, vals)
WINDOW_ID win;
WIND_FIELD field;
register GRECT *vals;
{
    wind_set(g_window_table[win].handle, field, vals->g_x, vals->g_y, vals->g_w, vals->g_h);
}

/* wind_calc wrapper: convert between border and work rectangles, rects passed as GRECTs. */
short win_calc(type, kind, in, out)
WIND_CALC type;
WIND_ATTR kind;
register GRECT *in;
GRECT *out;
{
    return wind_calc(type, kind, in->g_x, in->g_y, in->g_w, in->g_h,
                     &out->g_x, &out->g_y, &out->g_w, &out->g_h);
}

void calc_window_work_area(win, rect)
WINDOW_ID win;
GRECT *rect;
{
    register WINDOW *w = &g_window_table[win];
    GRECT rr;
    register GRECT *r = &rr;
    register short x;

    win_calc(WC_WORK, w->kind, rect, r);

    x = r->g_x;                                      /* round work origin up to 16px */
    r->g_x = x & 0xfff0;
    if (x & 0xc) r->g_x += 0x10;

    if (win == WIN_EDIT) {                           /* the map: align to the tile grid */
        x = r->g_w;
        r->g_w = x & 0xfff0;
        if (x & 0xc) r->g_w += 0x10;
        r->g_y = ((r->g_y + 10) & 0xfff8) - 10;
        r->g_h = ((r->g_h - 10) & 0xfff8) + 10;
        w->tree->ob_width  = r->g_w;
        w->tree->ob_height = r->g_h;
    }
    w->tree->ob_x = r->g_x;
    w->tree->ob_y = r->g_y;
    w->work = rr;

    win_calc(WC_BORDER, w->kind, r, rect);           /* work -> full border rect */
}

/* Create a window for `win`: record its tree/spec, size it to fit the dialog tree
   (centred in the work area), create the AES window and set its title. */
/* Linear search g_window_table[0..3] for the window with the given AES handle. */
WINDOW_ID win_find_by_handle(handle)
short handle;
{
    register WINDOW_ID i;                            /* d3 */
    register WINDOW *w;                              /* a3 - walked, not indexed */

    for (w = g_window_table, i = WIN_EDIT; i < 4; w++, i++)
        if (w->handle == handle)
            return i;
    return WIN_NONE;
}

/* Compute and align the work area, store it, and hand back the matching border rect.
   The edit window (WIN_EDIT = 0, the map) is aligned to the 16px tile grid and its tree
   is sized to the work area. */
/* Which of our windows is currently on top. */
WINDOW_ID get_top_window()
{
    short handle;                                    /* -2 */
    short dummy;                                     /* -4 */
    register short *d;                               /* a3 - the three throwaways */

    d = &dummy;
    wind_get(0, WF_TOP, &handle, d, d, d);
    return win_find_by_handle(handle);
}

int create_window(win, kind, tree, spec)
WINDOW_ID win;
WIND_ATTR kind;
register OBJECT *tree;
void *spec;
{
    GRECT full;                                      /* the window's outside rectangle */
    GRECT work;                                      /* the work area for this kind     */
    GRECT *wk;
    register WINDOW *w;
    register GRECT *f;
    register short over;                             /* frame overhead in this axis */

    w = &g_window_table[win];
    f = &full;
    wk = &work;

    w->kind = kind;
    w->tree = tree;
    w->is_open = 0;
    w->spec = spec;

    full = g_desk_area;
    win_calc(WC_WORK, kind, &full, wk);              /* work area for this window kind */
    if ((uint)wk->g_w > (uint)tree->ob_width) {      /* shrink to the tree, centred */
        over = f->g_w - wk->g_w;
        f->g_x += (uint)(f->g_w - tree->ob_width - over) >> 1;
        f->g_w = tree->ob_width + over;
    }
    if ((uint)wk->g_h > (uint)tree->ob_height) {
        over = f->g_h - wk->g_h;
        f->g_y += (uint)(f->g_h - tree->ob_height - over) >> 1;
        f->g_h = tree->ob_height + over;
    }
    calc_window_work_area(win, f);
    w->rect = full;

    w->handle = wind_create(kind, f->g_x, f->g_y, f->g_w, f->g_h);
    if (w->handle == -1)
        return 0;
    if (kind & WA_NAME)                              /* has a title bar */
        wind_set(w->handle, WF_NAME, spec, 0, 0);
    return 1;
}

/* Tear a window down (close it first if open). */
void delete_window(win)
WINDOW_ID win;
{
    if (g_window_table[win].handle > 0) {
        close_window(win, &g_dialog_grow_rect);
        wind_delete(g_window_table[win].handle);
    }
}

/* Open the window with a grow-box animation from `xywh`; if already open, top it. */
void open_window(win, xywh)
register GRECT *xywh;                            /* a3 */
WINDOW_ID win;
{
    register WINDOW *w;                          /* a4 */
    register GRECT *rect;                        /* a5 */

    w = &g_window_table[win];
    rect = &w->rect;
    if (w->is_open == 0) {
        w->is_open = 1;
        graf_growbox(xywh->g_x, xywh->g_y, xywh->g_w, xywh->g_h,
                     rect->g_x, rect->g_y, rect->g_w, rect->g_h);
        wind_open(w->handle, rect->g_x, rect->g_y, rect->g_w, rect->g_h);
    } else {
        wind_set(w->handle, WF_TOP, 0, 0, 0, 0);
    }
}

/* Close the window with a shrink-box animation toward `xywh`, saving its position. */
void close_window(win, xywh)
register GRECT *xywh;                            /* a3 */
WINDOW_ID win;
{
    register WINDOW *w;                          /* a4 */
    register GRECT *rect;                        /* a5 */

    w = &g_window_table[win];
    rect = &w->rect;
    if (w->is_open != 0) {
        win_get(win, WF_CURRXYWH, rect);
        wind_close(w->handle);
        graf_shrinkbox(xywh->g_x, xywh->g_y, xywh->g_w, xywh->g_h,
                       rect->g_x, rect->g_y, rect->g_w, rect->g_h);
        w->is_open = 0;
    }
}

/* Redraw a window's tree over each of its AES update rectangles, clipped to `clip`. */
void redraw_window(handle, clip)
register int handle;
GRECT *clip;
{
    short idx;                           /* -2 */
    OBJECT *tree;                        /* -6, a frame long - not a register */
    GRECT rect;                          /* -14 */
    register GRECT *rp;                  /* a3 */

    idx = win_find_by_handle(handle);
    tree = g_window_table[idx].tree;
    rp = &rect;
    hide_mouse();
    wind_get(handle, WF_FIRSTXYWH, &rect.g_x, &rect.g_y, &rect.g_w, &rect.g_h);
    while (rp->g_w != 0 && rp->g_h != 0) {
        if (rc_intersect(&g_desk_area, rp) != NO && rc_intersect(clip, rp) != NO)
            objc_draw(tree, 0, 8, rp->g_x, rp->g_y, rp->g_w, rp->g_h);
        wind_get(handle, WF_NEXTXYWH, &rect.g_x, &rect.g_y, &rect.g_w, &rect.g_h);
    }
    show_mouse();
}

/* Reset the main editor window after a new city / load: force a title refresh, clear the
   message system, resync the scroll bars, and (re)open the editor window.  Frameless C. */
/* Redraw every open window (bracketed by a wind_update lock).  Frameless C - no LINK frame. */
void all_windows_redraw()
{
    register int i;                      /* d3 */
    register WINDOW *w;                  /* a3 - assigned AFTER the call */

    wind_update(BEG_UPDATE);
    w = g_window_table;
    for (i = 0; i < 4; w++, i++)
        if (w->is_open != NO)
            redraw_window(w->handle, &w->work);
    wind_update(END_UPDATE);
}

short ud_draw_image(pb)
register PARMBLK *pb;
{
    register IMAGE_DRAW_PARAM *img;
    short bot, right, y, x, b, r, y0, x0;
    GRECT clip, rect;

    y0 = 0;
    x0 = 0;
    r = pb->pb_rect.g_w - 1;                         /* image-local right / bottom edges */
    b = pb->pb_rect.g_h - 1;
    x = pb->pb_rect.g_x;
    y = pb->pb_rect.g_y;
    right = x + r;
    bot   = y + b;
    img = pb->pb_parm;

    if (pb->pb_rect.g_w > 0x10)                      /* 16px vs 8px source cell */
        set_blit_source(img->mfdb.fd_addr, 4, 16L);
    else
        set_blit_source(img->mfdb.fd_addr, 3, 8L);

    if (pb->pb_currstate & 1) {                      /* selected: flat coloured frame */
        if (img->hasBorder == NO) {
            draw_line(x0, y0, r,  y0, img->color);
            draw_line(r,  y0, r,  b,  img->color);
            draw_line(r,  b,  x0, b,  img->color);
            draw_line(x0, b,  x0, y0, img->color);
            if (pb->pb_rect.g_w > 0x10) {
                draw_line(x0 + 1, y0 + 1, r - 1,  y0 + 1, img->color);
                draw_line(r - 1,  y0 + 1, r - 1,  b - 1,  img->color);
                draw_line(r - 1,  b - 1,  x0 + 1, b - 1,  img->color);
                draw_line(x0 + 1, b - 1,  x0 + 1, y0 + 1, img->color);
            }
            img->hasBorder = YES;
        }
    } else {                                         /* normal: 3D "raised" bevel, once */
        if (img->hasBorder != NO) {
            draw_line(x0,     y0,     r,      y0,     COLOR_WHITE);
            draw_line(x0 + 1, y0 + 1, r - 1,  y0 + 1, COLOR_WHITE);
            draw_line(r,      y0 + 1, r,      b,      COLOR_BLACK);
            draw_line(r - 1,  b,      x0 + 1, b,      COLOR_BLACK);
            if (pb->pb_rect.g_w > 0x10) {            /* wide objects get a 2px bevel */
                draw_line(x0,     y0 + 1, x0,     b,      COLOR_WHITE);
                draw_line(x0 + 1, y0 + 2, x0 + 1, b - 1,  COLOR_WHITE);
                draw_line(r - 1,  y0 + 2, r - 1,  b - 1,  COLOR_BLACK);
                draw_line(r - 2,  b - 1,  x0 + 2, b - 1,  COLOR_BLACK);
            }
            img->hasBorder = NO;
        }
    }

    clip = pb->pb_clip;
    rect = pb->pb_rect;
    if (rc_intersect(&g_rect_screen, &clip) != NO && rc_intersect(&rect, &clip) != NO) {
        rect.g_x = clip.g_x - rect.g_x;              /* source offset into the image */
        rect.g_y = clip.g_y - rect.g_y;
        rect.g_w = clip.g_w;
        rect.g_h = clip.g_h;
        blit_bitmap(&img->mfdb, &rect, (ushort *)&clip);
        return pb->pb_currstate & 8;                 /* report the selected bit */
    }
    return 0;                                        /* nothing visible */
}

/* Grey out (OS_DISABLED) the palette tool buttons the player can't currently afford and
   un-grey the ones they can; redraw any button that changed while the edit window is on
   top (skipped when the caller is itself about to redraw the edit window). */

/* Rebuild the main window title ("CityName Mon YEAR  $funds") from the sim clock and
   funds, but only when the month, year, or cash changed since the last redraw; then
   refresh the palette's tool-affordability shading. */

/* The top-level window dispatcher (the game's main modal loop).  Until the player quits back
   to the title screen, control is handed to whichever window is on top: the editor, maps and
   graphs windows each run their own modal loop; the budget window just idles (its controls are
   driven by event2_wait) until it is closed.  With no window on top, pump AES messages and
   menu keystrokes here, yielding to the sim on each idle timer tick. */












