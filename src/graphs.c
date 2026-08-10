/*
 * graphs.c - Graphs window + RCI bar graph  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The graphs
 * window (WIN_GRAPHS) event loop and its content selector, plus the little R/C/I demand
 * bar graph drawn on the main window.  AES via the GEMFAST wrappers; the offscreen line
 * drawing goes through draw_line.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Refresh the graphs window: sync the title, pick the 10-year vs 120-year time scale
   from the active button, and redraw the history graph. */
void update_graph_window(short redraw)
{
    update_win_name2();
    if (g_graph_active_obj == 9)       g_graph_timescale = 0;   /* 10-year  */
    else if (g_graph_active_obj == 10) g_graph_timescale = 1;   /* 120-year */
    draw_history_graph(redraw);
}

/* Modal event loop for the graphs window: messages, menu keys, and the graph-select /
   time-scale toggle buttons. */
void graphs_window_loop(void)
{
    AES_MSG msg;

    obj_calc_offset(graph_window_tree, 0xb, &g_win2_clip_rect);

    while (get_top_window() == WIN_GRAPHS && g_return_to_title == NO) {
        EVNT_MASK ev = evnt_multi(MU_TIMER | MU_MESAG | MU_BUTTON | MU_KEYBD, 1, 1, 1,
                                  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, (short *)&msg, 0, 0,
                                  &g_ev_mouse_x, &g_ev_mouse_y, &g_ev_mbutton,
                                  &g_ev_kstate, &g_ev_key, &g_ev_clicks, (short *)&msg);
        wind_update(BEG_UPDATE);

        if (ev & MU_MESAG) {
            handle_win_message(&msg);
            if (msg.msg_type == WM_MOVED)                       /* moving shifts the clip rect */
                obj_calc_offset(graph_window_tree, 0xb, &g_win2_clip_rect);
        }
        if (ev & MU_KEYBD)
            menu_title_normal(g_ev_key);
        if (ev & MU_BUTTON) {
            int obj = objc_find(graph_window_tree, 0, 8, g_ev_mouse_x, g_ev_mouse_y);
            if (obj != -1 && handle_form_object(graph_window_tree, &obj) != NO) {
                if (obj_is_selected(graph_window_tree, obj) != NO)
                    g_graph_active_obj = obj;
                update_graph_window(1);
            }
        }
        wind_update(END_UPDATE);
        if (ev == MU_TIMER)
            task_yield(0);
    }
}

/* Redraw the R/C/I demand bars on the main window when the valves change: a grey grid,
   then one stacked bar per sector (up = positive demand, down = negative). */
void draw_rci_graph(WINDOW_ID redraw)
{
    int i, row;

    if (g_rci_valves_changed == 0)
        return;

    set_blit_source(rci_graph_param.mfdb.fd_addr, 5, 0x20);

    for (row = 3; row < 0xd; row++) {                          /* two grey grid bands */
        draw_line(0xb, row, 0x27, row, COLOR_LIGHT_GRAY);
        draw_line(0xb, row + 0x12, 0x27, row + 0x12, COLOR_LIGHT_GRAY);
    }

    for (i = 0; i < 3; i++) {                                  /* R, C, I bars */
        int val = *rci_graph_valve_ptrs[i];
        int x = rci_graph_bar_x[i];
        int y, dir, len;
        COLOR color;

        if (val < 0) { y = 0x15; val = -val; dir = 1; }        /* negative: grow downward */
        else         { y = 0xc;  dir = -1; }                   /* positive: grow upward   */

        len = (val * 10) / rci_graph_scale[i];
        color = rci_graph_color[i];
        while (len-- != 0) {
            draw_line(x, y, x + 3, y, color);                  /* a 4px-wide bar segment */
            y += dir;
        }
    }

    if (redraw == WIN_EDIT) obj_draw1(main_window_tree, 0x11);
    else                    draw_window_object(0, 0x11);
    g_rci_valves_changed = 0;
}
