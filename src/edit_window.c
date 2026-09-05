/*
 * edit_window.c - the editor window (Track B reconstruction, Phase 4)
 *
 * The main map window: title, sliders, scrolling, the RCI demand graph, the tool
 * palette and the event loop.  Its artwork and object tree are in toolart.c, which
 * links immediately before it.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* 0x5cdba: this module's data, in the binary's order.  The month names and the three
   RCI tables are at file scope, not inside updat4_title and draw_rci_graph, so that
   the twelve month literals queue here and the pool flushes after rci_graph_color. */
TOOL_TYPE g_tool = TOOL_RESIDENTIAL;

static char * g_month_names[12] = { "  Jan ", "  Feb ", "  Mar ", "  Apr ", "  May ", "  Jun ", "  Jul ", "  Aug ", "  Sep ", "  Oct ", "  Nov ", "  Dec " };

static short * rci_graph_valve_ptrs[3] = { &g_com_valve, &g_res_valve, &g_ind_valve };

static short rci_graph_bar_x[3] = {
11, 23, 35
};

static short rci_graph_scale[3] = {
1500, 2000, 1500
};

static COLOR rci_graph_color[3] = { 1, 2, 14 };

/* EDIT_WIN's own .bss starts here, 0x72f12 - ahead of the statics inside updat4_title. */
static BOOL g_map2_shown;	/* 0x00072f12 */
static long g_title_last_funds;	/* 0x00072f14 */

void updat4_title(win)
WINDOW_ID win;
{
    static short g_title_last_month;
    static short g_title_last_year;

    char funds[20];                                  /* -20 .. -1 */
    int  year;                                       /* -22 */
    int  month;                                      /* -24 */

    year  = sim_clock / 48 + 1900;
    month = (sim_clock % 48) >> 2;                   /* 0..11 */

    if (g_title_last_month != month || g_title_last_funds != g_total_funds ||
        g_title_last_year  != year) {
        format_dollars(funds, g_total_funds, 15, 1);
        g_title_last_month = month;
        g_title_last_year  = year;
        g_title_last_funds = g_total_funds;

        strcpy(g_win_title_main, city_name);
        strcat(g_win_title_main, g_month_names[month]);
        int_rjust_format(g_win_title_main + strlen(g_win_title_main), (long)year, 5);
        strcat(g_win_title_main, "  ");
        strcat(g_win_title_main, funds, 15);     /* K&R: the stray third argument is real */
        wind_set(g_window_table[0].handle, WF_NAME, g_win_title_main, 0, 0);
    }
    tool_affordability_update(win);
}

void reset_main_window()
{
    g_title_last_funds = -1;                          /* force the fund display to repaint */
    updat4_title(WIN_MAPS);
    clear_messages();
    map_sliders_update(NO);
    open_window(WIN_EDIT, &g_dialog_grow_rect);
}

/* Toggle the map (edit) window between its current size and full-screen. */
void zoom_window()
{
    GRECT prev;                                             /* -8  */
    GRECT curr;                                             /* -16 */
    GRECT full;                                             /* -24 */

    hide_mouse();
    win_get(WIN_EDIT, WF_FULLXYWH, &full);
    win_get(WIN_EDIT, WF_CURRXYWH, &curr);

    if (rect_equal(&curr, &full) != NO) {                   /* full -> shrink to previous */
        win_get(WIN_EDIT, WF_PREVXYWH, &prev);
        if (rect_equal(&prev, &full) == NO) {
            graf_shrinkbox(prev.g_x, prev.g_y, prev.g_w, prev.g_h,
                           full.g_x, full.g_y, full.g_w, full.g_h);
            calc_window_work_area(WIN_EDIT, &prev);
            win_set(WIN_EDIT, WF_CURRXYWH, &prev);
            map_sliders_update(NO);
        }
    } else {                                                /* not full -> grow to full */
        graf_growbox(curr.g_x, curr.g_y, curr.g_w, curr.g_h,
                     full.g_x, full.g_y, full.g_w, full.g_h);
        calc_window_work_area(WIN_EDIT, &full);
        win_set(WIN_EDIT, WF_CURRXYWH, &full);
        map_sliders_update(NO);
    }
    show_mouse();
}

void map_sliders_update(redraw)
short redraw;
{
    static short g_last_hslide;
    static short g_last_vslide;
    static short g_last_hslsize;
    static short g_last_vslsize;

    register short handle;
    register short v;
    register GRECT *work;                        /* the edit window's work area  */
    register short *view;                        /* g_map_cursor .. g_map_view_h */

    handle = g_window_table[0].handle;
    work = &g_window_table[0].work;
    view = &g_map_cursor;

    view[2] = (uint)(work->g_w - main_window_tree[1].ob_width) >> 3;
    view[3] = (uint)(work->g_h - main_window_tree[0x14].ob_height) >> 3;
    if (view[0] < 0) view[0] = 0;
    if (view[1] < 0) view[1] = 0;
    if (view[0] + view[2] > 120) view[0] = 120 - view[2];
    if (view[1] + view[3] > 100) view[1] = 100 - view[3];

    if (view[2] != 0 && view[3] != 0) {
        draw_map_tile(view, 0, 0);
        draw_all_sprites();
    }

    v = (long)view[0] * 1000 / (120 - view[2]);   /* horizontal thumb position */
    /* the store is the ARGUMENT itself, so the zeros are pushed first */
    if (v != g_last_hslide)
        wind_set(handle, WF_HSLIDE, g_last_hslide = v, 0, 0, 0);
    v = (long)view[1] * 1000 / (100 - view[3]);   /* vertical thumb position */
    /* the store is the ARGUMENT itself, so the zeros are pushed first */
    if (v != g_last_vslide)
        wind_set(handle, WF_VSLIDE, g_last_vslide = v, 0, 0, 0);
    v = (long)view[2] * 1000 / 120;               /* horizontal thumb size */
    /* the store is the ARGUMENT itself, so the zeros are pushed first */
    if (v != g_last_hslsize)
        wind_set(handle, WF_HSLSIZE, g_last_hslsize = v, 0, 0, 0);
    v = (long)view[3] * 1000 / 100;               /* vertical thumb size */
    /* the store is the ARGUMENT itself, so the zeros are pushed first */
    if (v != g_last_vslsize)
        wind_set(handle, WF_VSLSIZE, g_last_vslsize = v, 0, 0, 0);

    if (redraw != NO) obj_draw1(main_window_tree, 0x13);
}

void map_scroll_message_handle(msg)
register AES_MSG *msg;
{
    short win;
    register short unused1;
    register short *view;                                /* g_map_cursor .. g_map_view_h */

    view = &g_map_cursor;
    if (win_message_handle(msg) == NO)
        switch (msg->msg_type) {
        case WM_FULLED:
            zoom_window(msg->handle);
            break;

        case WM_ARROWED:
            switch (msg->rect.g_x) {                         /* which arrow / page control */
            case 0: view[1] -= view[3]; break;               /* page up    */
            case 1: view[1] += view[3]; break;               /* page down  */
            case 2: view[1] -= 1; break;                     /* line up    */
            case 3: view[1] += 1; break;                     /* line down  */
            case 4: view[0] -= view[2]; break;               /* page left  */
            case 5: view[0] += view[2]; break;               /* page right */
            case 6: view[0] -= 1; break;                     /* line left  */
            case 7: view[0] += 1; break;                     /* line right */
            }
            map_sliders_update(YES);
            break;

        case WM_HSLID:
            view[0] = (long)(120 - view[2]) * msg->rect.g_x / 1000;
            map_sliders_update(YES);
            break;

        case WM_VSLID:
            view[1] = (long)(100 - view[3]) * msg->rect.g_x / 1000;
            map_sliders_update(YES);
            break;

        case WM_SIZED:
            win = win_find_by_handle(msg->handle);
            if (msg->rect.g_w > g_desk_area.g_w) msg->rect.g_w = g_desk_area.g_w;
            if (msg->rect.g_w < 108) msg->rect.g_w = 108;  /* min 108 x 82 */
            if (msg->rect.g_h < 82) msg->rect.g_h = 82;
            calc_window_work_area(win, &msg->rect);
            win_set(win, WF_CURRXYWH, &msg->rect);
            map_sliders_update(NO);
            break;
        }
}

void handle_edit_key(key)
uint key;
{
    AES_MSG   msg;
    short     arrow = 0;
    TOOL_TYPE saved_tool = g_tool;
    TOOL_TYPE tool = TOOL_NONE;

    if (menu_title_normal(key) != NO)                    /* menu shortcut / cheat consumed it */
        return;

    if ((key & 0xff) == 0) {                             /* extended (arrow) keys -> scroll */
        switch (key) {
        case 0x4800: arrow = 2; break;                   /* up    */
        case 0x4b00: arrow = 6; break;                   /* left  */
        case 0x4d00: arrow = 7; break;                   /* right */
        case 0x5000: arrow = 3; break;                   /* down  */
        }
        if (arrow != 0) {
            msg.msg_type = WM_ARROWED;
            msg.rect.g_x = arrow;
            map_scroll_message_handle(&msg);
        }
        return;
    }

    switch (key & 0x7f) {                                /* tool shortcuts (over the map) */
    case 'B': case 'b': if (g_map2_shown) tool = TOOL_BULLDOZER; break;
    case 'P': case 'p': if (g_map2_shown) tool = TOOL_POWER; break;
    case 'Q': case 'q':
        if (objc_find(main_window_tree, 0, 8, g_ev_mouse_x, g_mouse_y_ev) == 0x13)
            run_zone_query_dialog(*(POINT *)&g_ev_mouse_x);
        break;
    case 'R': case 'r': if (g_map2_shown) tool = TOOL_ROAD; break;
    case 'T': case 't': if (g_map2_shown) tool = TOOL_RAIL; break;
    }

    if (tool != TOOL_NONE) {                             /* apply the shortcut tool once */
        ask_power_plant_type(tool, NO);
        wind_update(BEG_MCTRL);
        dialog_interact(2);
        wind_update(END_MCTRL);
        ask_power_plant_type(saved_tool, NO);
    }
}

void draw_rci_graph(redraw)
WINDOW_ID redraw;
{

    short val;
    short i;
    register short len, x, y, dir;
    register COLOR color;

    if (g_rci_valves_changed != 0) {
        set_blit_source(rci_graph_param.mfdb.fd_addr, 5, 32L);

        for (y = 3; y < 13; y++) {                            /* two grey grid bands */
            draw_line(11, y, 39, y, COLOR_LIGHT_GRAY);
            draw_line(11, y + 18, 39, y + 18, COLOR_LIGHT_GRAY);
        }

        for (i = 0; i < 3; i++) {                              /* R, C, I bars */
            val = *rci_graph_valve_ptrs[i];
            x = rci_graph_bar_x[i];
            if (val < 0) {                                     /* negative: grow downward */
                y = 21;
                val = -val;
                dir = 1;
            } else {                                           /* positive: grow upward   */
                y = 12;
                dir = -1;
            }
            len = 10 * val / rci_graph_scale[i];
            color = rci_graph_color[i];
            while (len-- != 0) {
                draw_line(x, y, x + 3, y, color);              /* a 4px-wide bar segment */
                y += dir;
            }
        }

        if (redraw == WIN_EDIT) obj_draw1(main_window_tree, 0x11);
        else                    draw_window_object(0, 0x11);
        g_rci_valves_changed = 0;
    }
}

/* Scroll the status ticker and, four times a second, refresh the editor window's title bar. */
void tick_status_messages()
{
    static long g_title_last_tick;               /* a long: the compare is cmp.l */

    messa_sen();
    if (sim_clock >> 2 != g_title_last_tick) {
        g_title_last_tick = sim_clock >> 2;
        updat4_title(WIN_EDIT);
    }
}

void tool_affordability_update(redraw)
WINDOW_ID redraw;
{
    register short i;                                /* d3 */
    register short cost_idx;                         /* d4 */
    register short objidx;                           /* d5 */
    register WINDOW_ID top;                          /* d6 */
    register OBJECT *btn;                            /* a3 */

    /* No "changed" flag: both state changes fall into the shared redraw test. */
    top = get_top_window();
    for (i = 1; i <= 14; i++) {
        cost_idx = (i == 12) ? 15 : i;               /* palette slot 12 = coal (cost index 15) */
        objidx = i - 1 + 3;                          /* the tool buttons are objects 3..16 */
        btn = &main_window_tree[objidx];
        if (tool_cost_table[0][cost_idx] <= g_total_funds) {  /* affordable again: enable */
            if ((btn->ob_state & OS_DISABLED) == 0) continue;
            btn->ob_state &= ~OS_DISABLED;
        } else {                                              /* can't afford: disable */
            if (btn->ob_state & OS_DISABLED) continue;
            btn->ob_state |= OS_DISABLED;
        }
        if (redraw != WIN_EDIT && top == WIN_EDIT)
            obj_draw1(main_window_tree, objidx);
    }
}

short ask_power_plant_type(tool, ask_type)
TOOL_TYPE tool;
BOOL ask_type;
{

    for (;;) {
        if (tool_cost_table[0][tool] > g_total_funds) {   /* can't afford it */
            if (tool == TOOL_NUCLEAR) {
                tool = TOOL_COAL;                    /* nuclear too dear: fall back to coal */
                continue;
            }
            return 0;
        }
        g_tool = tool;
        if (g_tool == TOOL_NUCLEAR && ask_type != NO) {   /* which power plant? */
            GRECT rect;
            obj_calc_offset(main_window_tree, 0xe, &rect);
            tool = run_window_dialog(get_tree(TREE_POWER_PLANT_TYPE), 0x1e, &rect, 7);
            if (tool == 0 || tool == 4)
                g_tool = TOOL_COAL;
        }
        main_window_tree[0x12].ob_spec = (void *)g_tool_preview_ptrs[g_tool]; /* cursor preview */
        obj_draw1(main_window_tree, 0x12);
        if (g_tool != TOOL_QUERY) {                  /* light up the palette button */
            if (g_tool == TOOL_COAL)
                tool = TOOL_AIRPORT;                 /* coal shares the airport radio slot */
            else
                tool = g_tool - 1 + 3;
            find_selected_radio(main_window_tree, tool);
        }
        return 1;
    }
}

void refresh_window(rect)
GRECT *rect;
{
    TOOL_TYPE tool;                                     /* -2, saved only on the else path */

    if ((g_ev_mbutton & 2) && g_tool != TOOL_BULLDOZER) {
        tool = g_tool;
        ask_power_plant_type(TOOL_BULLDOZER, NO);           /* temporarily switch tool */
        wind_update(BEG_MCTRL);
        box_map_view_draw(rect);
        dialog_interact(2);
        wind_update(END_MCTRL);
        ask_power_plant_type(tool, NO);                     /* restore it */
    } else {
        wind_update(BEG_MCTRL);
        dialog_interact(1);
        wind_update(END_MCTRL);
    }
}

/* Main editor window event loop: run while the map window is on top. */
void edit_window_loop()
{
    register GRECT *clip = &g_win0_clip_rect;
    register short ev, tool;
    AES_MSG msg;
    short snap_y, snap_x;
    short obj;                                       /* doubles as graf_mkstate's dummy */

    g_map2_shown = 0;
    snap_y = 0;
    snap_x = 0;
    obj_calc_offset(main_window_tree, 0x13, clip);
    rc_intersect(&g_window_table[0].work, clip);

    while (get_top_window() == WIN_EDIT && g_return_to_title == NO) {
        ev = evnt_multi(MU_TIMER | MU_MESAG | MU_M2 | MU_M1 | MU_BUTTON | MU_KEYBD, 1, 1, 1,
                        g_map2_shown, clip->g_x, clip->g_y, clip->g_w, clip->g_h,
                        1, snap_x, snap_y, 8, 8, (short *)&msg, 0, 0,
                        &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                        &g_ev_kstate, &g_ev_key, &g_ev_clicks);
        graf_mkstate(&obj, &obj, &g_ev_mbutton, &g_ev_kstate);
        snap_x = g_ev_mouse_x & 0xfff8;              /* snap to the tile grid */
        snap_y = g_mouse_y_ev & 0xfff8;
        if (g_ev_mbutton & 2)                        /* right button also counts as a click */
            ev |= MU_BUTTON;
        wind_update(BEG_UPDATE);

        if (ev & MU_MESAG) {                         /* window scroll/size/etc. */
            erase_map_view_box();
            map_scroll_message_handle(&msg);
            obj_calc_offset(main_window_tree, 0x13, clip);
            rc_intersect(&g_window_table[0].work, clip);
            g_map2_shown = 0;
            ev &= ~MU_BUTTON;
            g_ev_mbutton = 0;
            if (g_map2_shown != 0)                   /* vestigial: shown was just cleared */
                box_map_view_draw(&g_vie2_rect.g_x);
        }
        if (ev & MU_M1) {                            /* mouse crossed the tile boundary */
            if ((g_map2_shown ^= 1) != 0)
                box_map_view_draw(&snap_x);
            else
                erase_map_view_box();
        }
        if ((ev & MU_M2) && g_map2_shown != 0)
            box_map_view_draw(&snap_x);
        if (ev & MU_KEYBD)
            handle_edit_key(g_ev_key);

        if (ev & MU_BUTTON) {
            ev &= ~MU_BUTTON;
            obj = objc_find(main_window_tree, 0, 8, g_ev_mouse_x, g_mouse_y_ev);
            switch (obj) {
            case 0x13:                               /* the map area: use the current tool */
                refresh_window(&snap_x);
                break;
            case 0x14:                               /* the message ticker */
                if ((g_ev_mbutton & 2) == 0)
                    restore_message();
                break;
            default:
                if (obj != -1 && (g_ev_mbutton & 2) == 0 &&
                    form_object_handle(main_window_tree, &obj) != NO) {
                    if (obj == 0x15) {               /* the go-to-notice button */
                        recenter_map_view();
                    } else {
                        tool = obj - 3 + 1;          /* palette buttons 3..16 -> tools 1..14 */
                        if (tool >= 1 && tool <= 14 && ask_power_plant_type(tool, YES) == 0) {
                            obj_set_state(main_window_tree, obj, OS_DISABLED);
                            obj_draw1(main_window_tree, obj);
                        }
                    }
                }
                break;
            }
        }
        wind_update(END_UPDATE);
        if (ev == MU_TIMER)
            task_yield(0);
    }
    erase_map_view_box();
}

void window2_task_refresh()
{
    long   t_blink, t_maps, t_edit, t_move;
    register WINDOW_ID top;
    register ushort iv_edit, iv_maps, iv_move, iv_blink;

    if (g_is_pal != 0) {                             /* 50 Hz PAL */
        iv_edit = 10;   iv_maps = 0x1e; iv_move = 10;   iv_blink = 0x19;
    } else {                                         /* 60 Hz NTSC */
        iv_edit = 0x0c; iv_maps = 0x24; iv_move = 0x0c; iv_blink = 0x1e;
    }

    for (;;) {
        task_yield(0);
        if (g_sim_speed != SIM_SPEED_PAUSE) {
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
                    if (top == WIN_EDIT && g_map2_shown != 0)
                        box_map_view_draw(&g_vie2_rect);
                }
            }

            if (top == WIN_MAPS ||
                (g_window_table[1].is_open != NO && g_opt_bg_window_update != NO)) {
                if (timer_expired(&t_maps, iv_maps) != NO && setup_map_legends(WIN_EDIT) != 0)
                    redraw_window(g_window_table[1].handle, &g_win1_clip_rect);
            }

            if ((top == WIN_GRAPHS ||
                 (g_window_table[2].is_open != NO && g_opt_bg_window_update != NO)) &&
                g_changed_x74fe8_census != 0) {
                updat3_window(0);
                redraw_window(g_window_table[2].handle, &g_clipwin2_rect);
                g_changed_x74fe8_census = 0;
            }

            if (timer_expired(&t_blink, iv_blink) != NO) {
                g_cursor_box_blink ^= YES;
                if (top == WIN_MAPS) {
                    if (g_cursor_box_blink != NO) draw_editor_cursor_box(&g_map_cursor);
                    else                          erase_editor_cursor_box();
                }
                if (top != WIN_BUDGET) do_pending_budget();
                if (g_earthquake_shake != 0) blink_map_cursor();
            }
            wind_update(END_UPDATE);
        } else
            sound_stop();                            /* idle here while the sim is paused */
    }
}


