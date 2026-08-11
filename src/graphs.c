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

/* Recompute the history-graph y-axis maxima: the peak res/com/ind value (negatives
   clamped to 0 in place) over the 10-year window (samples 0..118) and the 120-year
   window (120..238), plus the overall max of the three in each window. */
void compute_history_scale()
{
    int i;

    g_hist_res_10yr_max = 0;
    g_hist_com_10yr_max = 0;
    g_hist_ind_10yr_max = 0;
    for (i = 118; i >= 0; i--) {
        if (g_hist_res_10yr_max < hist_res[i]) g_hist_res_10yr_max = hist_res[i];
        if (g_hist_com_10yr_max < hist_com[i]) g_hist_com_10yr_max = hist_com[i];
        if (g_hist_ind_10yr_max < hist_ind[i]) g_hist_ind_10yr_max = hist_ind[i];
        if (hist_res[i] < 0) hist_res[i] = 0;
        if (hist_com[i] < 0) hist_com[i] = 0;
        if (hist_ind[i] < 0) hist_ind[i] = 0;
    }
    g_hist_10yr_max = g_hist_res_10yr_max;
    if (g_hist_10yr_max < g_hist_com_10yr_max) g_hist_10yr_max = g_hist_com_10yr_max;
    if (g_hist_10yr_max < g_hist_ind_10yr_max) g_hist_10yr_max = g_hist_ind_10yr_max;

    g_res_hist_max_120yr = 0;
    g_com_hist_max_120yr = 0;
    g_ind_hist_max_120yr = 0;
    for (i = 238; i > 119; i--) {
        if (g_res_hist_max_120yr < hist_res[i]) g_res_hist_max_120yr = hist_res[i];
        if (g_com_hist_max_120yr < hist_com[i]) g_com_hist_max_120yr = hist_com[i];
        if (g_ind_hist_max_120yr < hist_ind[i]) g_ind_hist_max_120yr = hist_ind[i];
        if (hist_res[i] < 0) hist_res[i] = 0;
        if (hist_com[i] < 0) hist_com[i] = 0;
        if (hist_ind[i] < 0) hist_ind[i] = 0;
    }
    g_hist_max_120yr = g_res_hist_max_120yr;
    if (g_hist_max_120yr < g_com_hist_max_120yr) g_hist_max_120yr = g_com_hist_max_120yr;
    if (g_hist_max_120yr < g_ind_hist_max_120yr) g_hist_max_120yr = g_ind_hist_max_120yr;
}

/* Refresh the graphs window: sync the title, pick the 10-year vs 120-year time scale
   from the active button, and redraw the history graph. */
void update_graph_window(redraw)
short redraw;
{
    update_win_name2();
    if (g_graph_active_obj == 9)       g_graph_timescale = 0;   /* 10-year  */
    else if (g_graph_active_obj == 10) g_graph_timescale = 1;   /* 120-year */
    draw_history_graph(redraw);
}

/* Modal event loop for the graphs window: messages, menu keys, and the graph-select /
   time-scale toggle buttons. */
void graphs_window_loop()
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
void draw_rci_graph(redraw)
WINDOW_ID redraw;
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

/* Plot the enabled city-history series into the graph-window bitmap (128x80): a time
   grid with year labels along the bottom, then one polyline per selected series over the
   120-entry hist_* arrays.  Series 0..5 = res / crime / com / money / ind / pollution
   (money uses a fixed centred scale).  The 10-year view reads hist offset 0, the
   120-year view offset 120. */
void draw_history_graph(redraw)
int redraw;
{
    int year, time_ctr, max, arr_off;
    int major, minor, year_step, label_step, label_year;
    int series, x, prev_x = 0, prev_y = 0;

    clear_graph_bitmap();
    set_blit_source(g_graph_bitmap, 6, 0x40);
    set_graph_clip_rect(0, 0, 0x7f, 0x3f);

    year = (int)(sim_clock / 48) + 1900;

    if (g_graph_timescale == 0) {                        /* 10-year (monthly) view */
        major = 12; minor = 3; year_step = 1; label_step = 5;
        label_year = year;
        time_ctr = (int)((sim_clock % 48) >> 2);
        max = 0;
        if (g_hist_res_10yr_max > 0)    max = g_hist_res_10yr_max;
        if (max < g_hist_com_10yr_max)  max = g_hist_com_10yr_max;
        if (max < g_hist_ind_10yr_max)  max = g_hist_ind_10yr_max;
        arr_off = 0;
    } else {                                             /* 120-year (yearly) view */
        major = 10; minor = 5; year_step = 10; label_step = 50;
        label_year = (year / 10) * 10;
        time_ctr = year;
        max = 0;
        if (g_res_hist_max_120yr > 0)   max = g_res_hist_max_120yr;
        if (max < g_com_hist_max_120yr) max = g_com_hist_max_120yr;
        if (max < g_ind_hist_max_120yr) max = g_ind_hist_max_120yr;
        arr_off = 120;
    }

    for (series = -1; series <= 5; series++) {
        long   scale = (max < 0x81) ? 0x4000 : ((long)max << 7);
        short *data  = NULL;

        if (series == 3) scale = 0x8000;                 /* money: fixed centred scale */
        if (series != -1) data = hist_series_ptrs[series] + arr_off;

        for (x = 119; x >= 0; x--) {
            if (series == -1) {                          /* ---- time grid + year labels ---- */
                if (time_ctr % major == 0) {             /* a year boundary */
                    if (label_year % label_step == 0) {  /* a labelled year */
                        int  row = (label_year % (label_step * 2) == 0) ? 67 : 71;  /* stagger rows */
                        int  cx = (x >> 3) - 2;
                        char buf[10], *p;
                        format_int_rjust(buf, label_year, 5);
                        for (p = buf; *p != '\0'; p++, cx++)
                            if ((uint)cx < 0x10)
                                draw_map_icon8(g_graph_bitmap, *p - MAP_ICON_EXPLOSION, cx, row);
                        draw_line(x, 0, x, 0x42, COLOR_BLUE);
                    } else {
                        draw_line(x, 0, x, 0x3f, COLOR_BLUE);
                    }
                    label_year -= year_step;
                } else if (time_ctr % minor == 0) {      /* minor tick top & bottom */
                    draw_line(x, 0, x, 4, COLOR_BLUE);
                    draw_line(x, 0x3f, x, 0x3b, COLOR_BLUE);
                }
            } else {                                     /* ---- one series polyline ---- */
                int y;
                if (obj_is_selected(graph_window_tree, series + 2) == NO)
                    break;                               /* series not shown */
                y = 63 - (int)ldiv((long)*data * 0x2000, scale);
                data++;
                if (x != 119) {                          /* skip the first point (no segment yet) */
                    COLOR color = COLOR_ARRAY[series];
                    clip_draw_line(prev_x, prev_y,     x, y,     color);
                    clip_draw_line(prev_x, prev_y - 1, x, y - 1, color);   /* 2px thick */
                }
                prev_x = x;
                prev_y = y;
            }
            time_ctr--;
        }
    }

    if (redraw != 0)
        obj_draw1(graph_window_tree, 0xb);
}

/* Draw the double-line border of a graph pane at data[]={x,y,w,h}: an outer rectangle outline
   plus a 1px-inset inner one, clipped to `clip_rect` and to each of the window's update rects. */
void draw_graph(graph_win, data, clip_rect)
short graph_win;
short *data;
GRECT *clip_rect;
{
    short x = data[0], y = data[1], w = data[2], h = data[3];
    short pts[20];                                    /* two 5-point polylines, back to back */
    GRECT r;

    pts[0]  = x;       pts[1]  = y;                   /* outer outline */
    pts[2]  = x+w-1;   pts[3]  = y;
    pts[4]  = x+w-1;   pts[5]  = y+h-1;
    pts[6]  = x;       pts[7]  = y+h-1;
    pts[8]  = x;       pts[9]  = y+1;
    pts[10] = x+1;     pts[11] = y+1;                 /* inner outline, inset 1px */
    pts[12] = x+w-2;   pts[13] = y+1;
    pts[14] = x+w-2;   pts[15] = y+h-2;
    pts[16] = x+1;     pts[17] = y+h-2;
    pts[18] = x+1;     pts[19] = y+2;

    hide_mouse();
    wind_get(graph_win, WF_FIRSTXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
    while (r.g_w != 0 && r.g_h != 0) {
        if (rc_intersect(&g_desk_area, &r) != NO && rc_intersect(clip_rect, &r) != NO) {
            set_clip(1, &r);
            v_pline(gl_vdi_handle, 5, pts);
            v_pline(gl_vdi_handle, 5, &pts[10]);
        }
        wind_get(graph_win, WF_NEXTXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
    }
    set_clip(0, &r);
    show_mouse();
}

/* Refresh the graphs window: retitle it (10yr/120yr) and redraw the trend plot.  Frameless C. */
void refresh_graph_window()
{
    update_win_name2();
    draw_history_graph(0);
}

/* Set the graphs window title to the active graph's label (looked up in g_graph_labels[] by
   the selected object), deduped via g_graph_title_obj.  Frameless C - no LINK frame. */
void update_win_name2()
{
    int i;

    if (g_graph_title_obj == g_graph_active_obj)
        return;
    g_graph_title_obj = g_graph_active_obj;
    for (i = 0; i < 11; i++)
        if (g_graph_active_obj == g_graph_labels[i].obj) {
            strcpy(g_win2_title, g_graph_labels[i].text);
            wind_set(g_window_table[2].handle, WF_NAME, g_win2_title, 0, 0);
            return;
        }
}
