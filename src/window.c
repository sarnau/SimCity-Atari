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

/* Post a WM_REDRAW for one object's rectangle (used to refresh a single control). */
void draw_window_object(win, obj)
int win;
short obj;
{
    register WINDOW *w = &g_window_table[win];
    AES_MSG message;

    if (w->is_open != 0) {
        obj_calc_offset(w->tree, obj, &message.rect);
        message.msg_type = WM_REDRAW;
        message.sender_apid = gl_apid;
        message.extra_len = 0;
        message.handle = w->handle;
        appl_write(gl_apid, 0x10, &message);
    }
}

/* wind_get for window `win` (via g_window_table), returning the field's rect in `out`. */
void win_get(win, field, out)
register GRECT *out;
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
    WINDOW *w = &g_window_table[win];
    GRECT rr;
    short x;

    win_calc(WC_WORK, w->kind, rect, &rr);

    x = rr.g_x;                                      /* round work origin up to 16px */
    rr.g_x &= 0xfff0;
    if (x & 0xc) rr.g_x += 0x10;

    if (win == WIN_EDIT) {                           /* the map: align to the tile grid */
        short wd = rr.g_w;
        rr.g_w &= 0xfff0;
        if (wd & 0xc) rr.g_w += 0x10;
        rr.g_y = ((rr.g_y + 10) & 0xfff8) - 10;
        rr.g_h = ((rr.g_h - 10) & 0xfff8) + 10;
        w->tree->ob_width  = rr.g_w;
        w->tree->ob_height = rr.g_h;
    }
    w->tree->ob_x = rr.g_x;
    w->tree->ob_y = rr.g_y;
    w->work = rr;

    win_calc(WC_BORDER, w->kind, &rr, rect);         /* work -> full border rect */
}

/* Create a window for `win`: record its tree/spec, size it to fit the dialog tree
   (centred in the work area), create the AES window and set its title. */
/* Linear search g_window_table[0..3] for the window with the given AES handle. */
WINDOW_ID win_find_by_handle(handle)
short handle;
{
    WINDOW_ID i;

    for (i = WIN_EDIT; i <= WIN_BUDGET; i++)
        if (g_window_table[i].handle == handle)
            return i;
    return WIN_NONE;
}

/* Compute and align the work area, store it, and hand back the matching border rect.
   The edit window (WIN_EDIT = 0, the map) is aligned to the 16px tile grid and its tree
   is sized to the work area. */
/* Which of our windows is currently on top. */
WINDOW_ID get_top_window()
{
    short handle, dummy;
    wind_get(0, WF_TOP, &handle, &dummy, &dummy, &dummy);
    return win_find_by_handle(handle);
}

int create_window(win, kind, tree, spec)
register OBJECT *tree;
WINDOW_ID win;
WIND_ATTR kind;
void *spec;
{
    WINDOW *w = &g_window_table[win];
    GRECT full, work;

    w->kind = kind;
    w->tree = tree;
    w->is_open = 0;
    w->spec = spec;

    full = g_desk_area;
    win_calc(WC_WORK, kind, &full, &work);           /* work area for this window kind */
    if ((uint)tree->ob_width < (uint)work.g_w) {     /* shrink to the tree, centred */
        full.g_x += (uint)(work.g_w - tree->ob_width) >> 1;
        full.g_w = (full.g_w - work.g_w) + tree->ob_width;
    }
    if ((uint)tree->ob_height < (uint)work.g_h) {
        full.g_y += (uint)(work.g_h - tree->ob_height) >> 1;
        full.g_h = (full.g_h - work.g_h) + tree->ob_height;
    }
    calc_window_work_area(win, &full);
    w->rect = full;

    w->handle = wind_create(kind, full.g_x, full.g_y, full.g_w, full.g_h);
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
register GRECT *xywh;
WINDOW_ID win;
{
    register WINDOW *w = &g_window_table[win];

    if (w->is_open == 0) {
        w->is_open = 1;
        graf_growbox(xywh->g_x, xywh->g_y, xywh->g_w, xywh->g_h,
                     w->rect.g_x, w->rect.g_y, w->rect.g_w, w->rect.g_h);
        wind_open(w->handle, w->rect.g_x, w->rect.g_y, w->rect.g_w, w->rect.g_h);
    } else {
        wind_set(w->handle, WF_TOP, 0, 0, 0, 0);
    }
}

/* Close the window with a shrink-box animation toward `xywh`, saving its position. */
void close_window(win, xywh)
register GRECT *xywh;
WINDOW_ID win;
{
    register WINDOW *w = &g_window_table[win];

    if (w->is_open != 0) {
        win_get(win, WF_CURRXYWH, &w->rect);
        wind_close(w->handle);
        graf_shrinkbox(xywh->g_x, xywh->g_y, xywh->g_w, xywh->g_h,
                       w->rect.g_x, w->rect.g_y, w->rect.g_w, w->rect.g_h);
        w->is_open = 0;
    }
}

/* Redraw a window's tree over each of its AES update rectangles, clipped to `clip`. */
void redraw_window(handle, clip)
int handle;
register GRECT *clip;
{
    OBJECT *tree = g_window_table[win_find_by_handle(handle)].tree;
    GRECT rect;

    hide_mouse();
    wind_get(handle, WF_FIRSTXYWH, &rect.g_x, &rect.g_y, &rect.g_w, &rect.g_h);
    while (rect.g_w != 0 && rect.g_h != 0) {
        if (rc_intersect(&g_desk_area, &rect) != NO && rc_intersect(clip, &rect) != NO)
            objc_draw(tree, 0, 8, rect.g_x, rect.g_y, rect.g_w, rect.g_h);
        wind_get(handle, WF_NEXTXYWH, &rect.g_x, &rect.g_y, &rect.g_w, &rect.g_h);
    }
    show_mouse();
}

/* Reset the main editor window after a new city / load: force a title refresh, clear the
   message system, resync the scroll bars, and (re)open the editor window.  Frameless C. */
/* Redraw every open window (bracketed by a wind_update lock).  Frameless C - no LINK frame. */
void all_windows_redraw()
{
    int i;

    wind_update(BEG_UPDATE);
    for (i = 0; i < 4; i++)
        if (g_window_table[i].is_open != NO)
            redraw_window(g_window_table[i].handle, &g_window_table[i].work);
    wind_update(END_UPDATE);
}

void reset_main_window()
{
    g_title_last_funds = -1;                          /* force the fund display to repaint */
    updat4_title(WIN_MAPS);
    clear_messages();
    map_sliders_update(NO);
    open_window(WIN_EDIT, &g_dialog_grow_rect);
}

/* Grey out (OS_DISABLED) the palette tool buttons the player can't currently afford and
   un-grey the ones they can; redraw any button that changed while the edit window is on
   top (skipped when the caller is itself about to redraw the edit window). */
void tool_affordability_update(redraw)
WINDOW_ID redraw;
{
    WINDOW_ID top = get_top_window();
    int i;

    for (i = 1; i <= 14; i++) {
        int cost_idx = (i == 12) ? 15 : i;           /* palette slot 12 = coal (cost index 15) */
        OBJECT *btn = &main_window_tree[i + 2];      /* the tool buttons are objects 3..16 */
        int changed = 0;

        if (g_total_funds < tool_cost_table[0][cost_idx]) {   /* can't afford: disable */
            if ((btn->ob_state & OS_DISABLED) == 0) {
                btn->ob_state |= OS_DISABLED;
                changed = 1;
            }
        } else if (btn->ob_state & OS_DISABLED) {             /* affordable again: enable */
            btn->ob_state &= ~OS_DISABLED;
            changed = 1;
        }
        if (changed && redraw != WIN_EDIT && top == WIN_EDIT)
            obj_draw1(main_window_tree, i + 2);
    }
}

/* Rebuild the main window title ("CityName Mon YEAR  $funds") from the sim clock and
   funds, but only when the month, year, or cash changed since the last redraw; then
   refresh the palette's tool-affordability shading. */
void updat4_title(win)
WINDOW_ID win;
{
    static short g_title_last_month;
    static short g_title_last_year;
    static char * g_month_names[12] = { "  Jan ", "  Feb ", "  Mar ", "  Apr ", "  May ", "  Jun ", "  Jul ", "  Aug ", "  Sep ", "  Oct ", "  Nov ", "  Dec " };

    int  year  = sim_clock / 48 + 1900;
    int  month = (sim_clock % 48) >> 2;              /* 0..11 */
    char funds[20];

    if (g_title_last_month != month || g_title_last_funds != g_total_funds ||
        g_title_last_year  != year) {
        format_dollars(funds, g_total_funds, 15, 1);
        g_title_last_funds = g_total_funds;
        g_title_last_month = month;
        g_title_last_year  = year;

        strcpy(g_win_title_main, city_name);
        strcat(g_win_title_main, g_month_names[month]);
        int_rjust_format(g_win_title_main + strlen(g_win_title_main), (long)year, 5);
        strcat(g_win_title_main, "  ");
        strcat(g_win_title_main, funds);
        wind_set(g_window_table[0].handle, WF_NAME, g_win_title_main, 0, 0);
    }
    tool_affordability_update(win);
}

/* The top-level window dispatcher (the game's main modal loop).  Until the player quits back
   to the title screen, control is handed to whichever window is on top: the editor, maps and
   graphs windows each run their own modal loop; the budget window just idles (its controls are
   driven by event2_wait) until it is closed.  With no window on top, pump AES messages and
   menu keystrokes here, yielding to the sim on each idle timer tick. */
void win_event_loop()
{
    AES_MSG   msg;
    EVNT_MASK ev;
    WINDOW_ID top;

    while (g_return_to_title == NO) {
        top = get_top_window();
        if (top == WIN_NONE) {
            ev = evnt_multi(MU_TIMER | MU_MESAG | MU_KEYBD, 1, 0, 1,
                            0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                            (short *)&msg, 0, 0,
                            &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                            &g_ev_kstate, &g_ev_key, &g_ev_clicks, (short *)&msg);
            wind_update(BEG_UPDATE);
            if (ev & MU_MESAG)
                win_message_handle(&msg);
            if (ev & MU_KEYBD)
                menu_title_normal(g_ev_key);
            wind_update(END_UPDATE);
            if (ev == MU_TIMER)
                task_yield(0);
        } else if (top == WIN_EDIT) {
            edit_window_loop();
        } else if (top == WIN_MAPS) {
            maps_window_loop();
        } else if (top == WIN_GRAPHS) {
            graphs_window_loop();
        } else if (top == WIN_BUDGET) {
            while (get_top_window() == WIN_BUDGET)     /* idle while the budget dialog is up */
                task_yield(WIN_BUDGET);
        }
    }
}
