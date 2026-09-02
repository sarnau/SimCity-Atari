/*
 * graphs.c - Graphs window + RCI bar graph  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The graphs
 * window (WIN_GRAPHS) event loop and its content selector, the little R/C/I demand bar
 * graph on the main window, and the full history-trend plotter.  AES via the GEMFAST
 * wrappers; the offscreen line drawing goes through draw_line / clip_draw_line.
 * Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Refresh the graphs window: sync the title, pick the 10-year vs 120-year time scale
   from the active button, and redraw the history graph. */
/* Refresh the graphs window: retitle it (10yr/120yr) and redraw the trend plot.  Frameless C. */
void graphwin_refresh()
{
    updat2_title();
    draw_history_graph(0);
}

/* Modal event loop for the graphs window: messages, menu keys, and the graph-select /
   time-scale toggle buttons. */

/* Redraw the R/C/I demand bars on the main window when the valves change: a grey grid,
   then one stacked bar per sector (up = positive demand, down = negative). */

/* Plot the enabled city-history series into the graph-window bitmap (128x80): a time
   grid with year labels along the bottom, then one polyline per selected series over the
   120-entry hist_* arrays.  Series 0..5 = res / crime / com / money / ind / pollution
   (money uses a fixed centred scale).  The 10-year view reads hist offset 0, the
   120-year view offset 120. */
void updat2_title()
{
    static GRAPH_LABEL g_graph_labels[8] = {
    { "Population",     2 },
    { "Crime",         3 },
    { "Commerce",      4 },
    { "Cash Flow",     5 },
    { "Industry",      6 },
    { "Pollution",     7 },
    { "Last 10 years", 9 },
    { "Last 120 years", 10 }
};
    static short g_graph_title_obj = -1;

    register short i;

    if (g_graph_title_obj != g_active_obj_graph) {
        g_graph_title_obj = g_active_obj_graph;
        for (i = 0; i < 11; i++)
            if (g_active_obj_graph == g_graph_labels[i].obj) {
                strcpy(g_win2_title, g_graph_labels[i].text);
                wind_set(g_window_table[2].handle, WF_NAME, g_win2_title, 0, 0);
                return;
            }
    }
}

/* Draw the double-line border of a graph pane at data[]={x,y,w,h}: an outer rectangle outline
   plus a 1px-inset inner one, clipped to `clip_rect` and to each of the window's update rects. */
void updat3_window(redraw)
short redraw;
{
    updat2_title();
    if (g_active_obj_graph == 9)       g_timescale_graph = 0;   /* 10-year  */
    else if (g_active_obj_graph == 10) g_timescale_graph = 1;   /* 120-year */
    draw_history_graph(redraw);
}

void draw_history_graph(redraw)
int redraw;
{
    static short * hist_series_ptrs[6] = { hist_res, hist_crime, hist_com, hist_money, hist_ind, hist_pollution };

    int arr_off, max;
    long scale;
    int year, year_step, major, minor, label_step, prev_x, prev_y;
    register int x, y, series, cx, time_ctr;
    register short *data;
    register char *p;

    clear_graph_bitmap();
    set_blit_source(g_graph_bitmap, 6, 0x40L);
    set_graph_clip_rect(0, 0, 127, 63);

    year = sim_clock / 48 + 1900;

    if (g_timescale_graph != 0) {                        /* 120-year (yearly) view */
        major = 10; minor = 5; year_step = 10; label_step = 50;
        time_ctr = year;
        year = year / major * major;                     /* round down to a labelled decade */
        max = 0;
        if (g_res_hist_max_120yr > max) max = g_res_hist_max_120yr;
        if (g_com_hist_max_120yr > max) max = g_com_hist_max_120yr;
        if (g_ind_hist_max_120yr > max) max = g_ind_hist_max_120yr;
        arr_off = 120;
    } else {                                             /* 10-year (monthly) view */
        major = 12; minor = 3; year_step = 1; label_step = 5;
        time_ctr = (sim_clock % 48) >> 2;
        max = 0;
        if (g_res_10yr_max_hist > max)  max = g_res_10yr_max_hist;
        if (g_com_10yr_max_hist > max)  max = g_com_10yr_max_hist;
        if (g_ind_10yr_max_hist > max)  max = g_ind_10yr_max_hist;
        arr_off = 0;
    }

    for (series = -1; series < 6; series++) {
        if (max <= 0x80) scale = 0x4000;
        else             scale = (long)max << 7;
        if (series == 3) scale = 0x8000;                 /* money: fixed centred scale */
        if (series != -1)
            data = hist_series_ptrs[series] + arr_off;

        for (x = 119; x >= 0; x--, time_ctr--) {
            if (series == -1) {                          /* ---- time grid + year labels ---- */
                if (time_ctr % major == 0) {             /* a year boundary */
                    if (year % label_step == 0) {        /* a labelled year */
                        char buf[10];
                        int_rjust_format(buf, (long)year, 5);   /* K&R: no prototype coercion - the cast is required */
                        y = (year % (label_step * 2) != 0) ? 71 : 67;  /* label row (y reused) */
                        cx = (x >> 3) - 2;
                        for (p = buf; *p != '\0'; cx++, p++)
                            if ((cx >= 0) & (cx < 16))
                                icon8_map_draw(g_graph_bitmap, *p - '0' + 18, cx, y);
                        draw_line(x, 0, x, 66, COLOR_BLUE);
                    } else {
                        draw_line(x, 0, x, 63, COLOR_BLUE);
                    }
                    year -= year_step;
                } else if (time_ctr % minor == 0) {      /* minor tick top & bottom */
                    draw_line(x, 0, x, 4, COLOR_BLUE);
                    draw_line(x, 63, x, 59, COLOR_BLUE);
                }
            } else {                                     /* ---- one series polyline ---- */
                if (is_selected_obj(window_tree_graph, series + 2) == NO)
                    break;                               /* series not shown */
                y = 63 - ((long)*data++ * 0x2000) / scale;
                if (x != 119) {                          /* skip the first point (no segment yet) */
                    clip_draw_line(prev_x, prev_y,     x, y,     COLOR_ARRAY[series]);
                    clip_draw_line(prev_x, prev_y - 1, x, y - 1, COLOR_ARRAY[series]);   /* 2px thick */
                }
                prev_x = x;
                prev_y = y;
            }
        }
    }

    if (redraw != 0)
        obj_draw1(window_tree_graph, 0xb);
}

/* Set the graphs window title to the active graph's label (looked up in g_graph_labels[] by
   the selected object), deduped via g_graph_title_obj.  Frameless C - no LINK frame. */
void graphs_window_loop()
{
    AES_MSG msg;
    short   obj;
    register EVNT_MASK ev;

    obj_calc_offset(window_tree_graph, 0xb, &g_clipwin2_rect);

    while (get_top_window() == WIN_GRAPHS && g_return_to_title == NO) {
        ev = evnt_multi(MU_TIMER | MU_MESAG | MU_BUTTON | MU_KEYBD, 1, 1, 1,
                        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, (short *)&msg, 0, 0,
                        &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                        &g_ev_kstate, &g_ev_key, &g_ev_clicks);
        wind_update(BEG_UPDATE);

        if (ev & MU_MESAG) {
            if (msg.msg_type == WM_MOVED) {                     /* moving shifts the clip rect */
                win_message_handle(&msg);
                obj_calc_offset(window_tree_graph, 0xb, &g_clipwin2_rect);
            } else
                win_message_handle(&msg);
        }
        if (ev & MU_KEYBD)
            menu_title_normal(g_ev_key);
        if (ev & MU_BUTTON) {
            obj = objc_find(window_tree_graph, 0, 8, g_ev_mouse_x, g_mouse_y_ev);
            if (obj != -1 && form_object_handle(window_tree_graph, &obj) != NO) {
                if (is_selected_obj(window_tree_graph, obj) != NO)
                    g_active_obj_graph = obj;
                updat3_window(1);
            }
        }
        wind_update(END_UPDATE);
        if (ev == MU_TIMER)
            task_yield(0L);
    }
}
