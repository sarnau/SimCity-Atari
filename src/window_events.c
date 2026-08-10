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

/* The background window-refresh task: an endless throttle-driven loop that ticks the status
   ticker, animates + redraws the editor map, refreshes the minimap and graph windows when
   their census/overlays change, blinks the map/cursor boxes, and services pending budget.
   Update intervals run a touch faster on 60Hz NTSC than on 50Hz PAL. */
void refresh_window2_task(void)
{
    long   t_move = 0, t_edit = 0, t_maps = 0, t_blink = 0;
    ushort iv_edit, iv_maps, iv_move, iv_blink;

    if (g_is_pal == 0) {                             /* 60 Hz NTSC */
        iv_edit = 0x0c; iv_maps = 0x24; iv_move = 0x0c; iv_blink = 0x1e;
    } else {                                         /* 50 Hz PAL */
        iv_edit = 10;   iv_maps = 0x1e; iv_move = 10;   iv_blink = 0x19;
    }

    for (;;) {
        WINDOW_ID top;

        do {                                         /* idle here while the sim is paused */
            task_yield(0);
            if (g_sim_speed == SIM_SPEED_PAUSE) sound_stop();
        } while (g_sim_speed == SIM_SPEED_PAUSE);

        wind_update(BEG_UPDATE);
        tick_status_messages();
        top = get_top_window();

        if (timer_expired(&t_move, iv_move) != NO)
            move_objects();

        if (top == WIN_EDIT ||
            (g_window_table[0].is_open != NO && g_opt_bg_window_update != NO)) {
            if (timer_expired(&t_edit, iv_edit) != NO) {
                animate_tiles(&g_map_cursor);
                draw_rci_graph(top);
                draw_map_tile(&g_map_cursor, 0, 0);
                draw_all_sprites();
                redraw_window(g_window_table[0].handle, &g_win0_clip_rect);
                if (top == WIN_EDIT && g_map_view_box_shown != 0)
                    draw_map_view_box(&g_view_box_rect);
            }
        }

        if (top == WIN_MAPS ||
            (g_window_table[1].is_open != NO && g_opt_bg_window_update != NO)) {
            if (timer_expired(&t_maps, iv_maps) != NO && setup_map_legends(WIN_EDIT) != 0)
                redraw_window(g_window_table[1].handle, &g_win1_clip_rect);
        }

        if ((top == WIN_GRAPHS ||
             (g_window_table[2].is_open != NO && g_opt_bg_window_update != NO)) &&
            g_census_changed != 0) {
            update_graph_window(0);
            redraw_window(g_window_table[2].handle, &g_win2_clip_rect);
            g_census_changed = 0;
        }

        if (timer_expired(&t_blink, iv_blink) != NO) {
            g_cursor_box_blink ^= YES;
            if (top == WIN_MAPS) {
                if (g_cursor_box_blink == NO) erase_editor_cursor_box();
                else                          draw_editor_cursor_box(&g_map_cursor);
            }
            if (top != WIN_BUDGET) do_pending_budget();
            if (g_earthquake_shake != 0) blink_map_cursor();
        }
        wind_update(END_UPDATE);
    }
}
