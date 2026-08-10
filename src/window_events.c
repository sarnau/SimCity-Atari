/*
 * window_events.c - GEM window event handling  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  Dispatch of
 * AES window messages, the map-window zoom toggle, the mouse-interaction refresh, and the
 * main-window title bar.  Drives the AES only through the GEMFAST wrappers.
 * Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Dispatch one AES window/menu message; returns YES if we handled it. */
BOOL handle_win_message(AES_MSG *msg)
{
    WINDOW_ID win;

    switch (msg->msg_type) {
    case MN_SELECTED:                                       /* menu pick: title + item */
        handle_menu_select(msg->handle, msg->rect.g_x);
        break;
    case WM_REDRAW:
        redraw_window(msg->handle, &msg->rect);
        break;
    case WM_TOPPED:
        wind_set(msg->handle, WF_TOP, 0, 0, 0, 0);
        break;
    case WM_CLOSED:
        win = win_find_by_handle(msg->handle);
        close_window(win, &g_dialog_grow_rect);
        break;
    case WM_MOVED:
        win = win_find_by_handle(msg->handle);
        calc_window_work_area(win, &msg->rect);             /* re-align, then reposition */
        win_set(win, WF_CURRXYWH, &msg->rect);
        break;
    default:
        return NO;
    }
    return YES;
}

/* Refresh after mouse interaction over the map.  A right-button drag (unless the tool is
   the bulldozer) drags the map-view box; otherwise it's a normal tool interaction. */
void refresh_window(GRECT *rect)
{
    TOOL_TYPE tool = g_current_tool;

    if ((g_ev_mbutton & 2) == 0 || g_current_tool == TOOL_BULLDOZER) {
        wind_update(BEG_MCTRL);
        dialog_interact(1);
        wind_update(END_MCTRL);
    } else {
        ask_power_plant_type(TOOL_BULLDOZER, NO);           /* temporarily switch tool */
        wind_update(BEG_MCTRL);
        draw_map_view_box(rect);
        dialog_interact(2);
        wind_update(END_MCTRL);
        ask_power_plant_type(tool, NO);                     /* restore it */
    }
}

/* Toggle the map (edit) window between its current size and full-screen. */
void zoom_window(void)
{
    GRECT full, curr, prev;

    hide_mouse();
    win_get(WIN_EDIT, WF_FULLXYWH, &full);
    win_get(WIN_EDIT, WF_CURRXYWH, &curr);

    if (rect_equal(&curr, &full) == NO) {                   /* not full -> grow to full */
        graf_growbox(curr.g_x, curr.g_y, curr.g_w, curr.g_h,
                     full.g_x, full.g_y, full.g_w, full.g_h);
        calc_window_work_area(WIN_EDIT, &full);
        win_set(WIN_EDIT, WF_CURRXYWH, &full);
        update_map_sliders(NO);
    } else {                                                /* full -> shrink to previous */
        win_get(WIN_EDIT, WF_PREVXYWH, &prev);
        if (rect_equal(&prev, &full) == NO) {
            graf_shrinkbox(prev.g_x, prev.g_y, prev.g_w, prev.g_h,
                           full.g_x, full.g_y, full.g_w, full.g_h);
            calc_window_work_area(WIN_EDIT, &prev);
            win_set(WIN_EDIT, WF_CURRXYWH, &prev);
            update_map_sliders(NO);
        }
    }
    show_mouse();
}

/* Rebuild the main window's title ("<city> <Month> <year>  $<funds>") when the month,
   year or treasury changes, then refresh tool affordability. */
void set_win_title(WINDOW_ID win)
{
    int year  = (int)ldiv(sim_clock, 48) + 1900;
    int month = (int)(lrem(sim_clock, 48) >> 2);
    char funds_str[20];

    if (g_title_last_month != month ||
        g_title_last_funds != g_total_funds ||
        g_title_last_year != year) {
        short len;

        format_dollars(funds_str, g_total_funds, 0xf, 1);
        g_title_last_funds = g_total_funds;
        g_title_last_month = month;
        g_title_last_year = year;

        strcpy(g_main_win_title, city_name);
        strcat(g_main_win_title, g_month_names[month]);
        len = strlen(g_main_win_title);
        format_int_rjust(g_main_win_title + len, year, 5);
        strcat(g_main_win_title, win_title_money_sep);
        strcat(g_main_win_title, funds_str);

        wind_set(g_window_table[0].handle, WF_NAME,
                 (short)((ulong)g_main_win_title >> 16), (short)(long)g_main_win_title, 0, 0);
    }
    update_tool_affordability(win);
}
