/*
 * map_window.c - Map window interaction  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The event
 * handling for the two map windows: the minimap/overview window (WIN_MAPS) loop and its
 * click handler, and the scroll/slider/size messages of the main editor map (WIN_EDIT).
 * The map-view origin is (g_map_cursor, g_map_view_y) in tiles.  AES via the GEMFAST
 * wrappers.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Click in the minimap: centre the editor view box on the clicked point. */
void handle_map_overview_click(void)
{
    short pt[2];                                          /* {x, y} in tiles */

    pt[0] = (g_ev_mouse_x - g_win1_clip_rect.g_x) - (g_map_view_w >> 1);
    if (pt[0] < 0) pt[0] = 0;
    pt[1] = (g_ev_mouse_y - g_win1_clip_rect.g_y) - (g_map_view_h >> 1);
    if (pt[1] < 0) pt[1] = 0;

    obj_draw1(map_overview_tree, 0xb);
    g_cursor_box_drawn = NO;
    draw_editor_cursor_box(pt);
    update_map_sliders(NO);
    draw_window_object(0, 0x13);                          /* refresh the editor view */
}

/* Modal event loop for the minimap window: dispatch messages, menu keys, and clicks
   (on the map to reposition the view, or on a legend button to change the overlay). */
void maps_window_loop(void)
{
    AES_MSG msg;

    obj_calc_offset(map_overview_tree, 0xb, &g_win1_clip_rect);
    draw_editor_cursor_box(&g_map_cursor);

    while (get_top_window() == WIN_MAPS && g_return_to_title == NO) {
        EVNT_MASK ev = evnt_multi(MU_TIMER | MU_MESAG | MU_BUTTON | MU_KEYBD, 1, 1, 1,
                                  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, (short *)&msg, 0, 0,
                                  &g_ev_mouse_x, &g_ev_mouse_y, &g_ev_mbutton,
                                  &g_ev_kstate, &g_ev_key, &g_ev_clicks, (short *)&msg);
        wind_update(BEG_UPDATE);

        if (ev & MU_MESAG) {
            if (msg.msg_type == WM_MOVED) {              /* moving repositions the clip rect */
                erase_editor_cursor_box();
                handle_win_message(&msg);
                obj_calc_offset(map_overview_tree, 0xb, &g_win1_clip_rect);
                draw_editor_cursor_box(&g_map_cursor);
            } else {
                handle_win_message(&msg);
            }
        }
        if (ev & MU_KEYBD)
            menu_title_normal(g_ev_key);
        if (ev & MU_BUTTON) {
            int obj = objc_find(map_overview_tree, 0, 8, g_ev_mouse_x, g_ev_mouse_y);
            if (obj != -1) {
                if (obj == 0xb) {                        /* the map area itself */
                    handle_map_overview_click();
                } else if (handle_form_object(map_overview_tree, &obj) != NO) {
                    g_map_view_mode = obj;               /* a legend button: switch overlay */
                    setup_map_legends(WIN_MAPS);
                }
            }
        }
        wind_update(END_UPDATE);
        if (ev == MU_TIMER)
            task_yield(0);
    }
    erase_editor_cursor_box();
}

/* Scroll / slider / size messages for the main editor map (WIN_EDIT).  Anything the
   generic handler doesn't take (topping/closing/moving) is a scroll operation here. */
void handle_map_scroll_message(AES_MSG *msg)
{
    WINDOW_ID win;

    if (handle_win_message(msg) != NO)
        return;

    switch (msg->msg_type) {
    case WM_FULLED:
        zoom_window();
        break;

    case WM_ARROWED:
        switch (msg->rect.g_x) {                         /* which arrow / page control */
        case 0: g_map_view_y -= g_map_view_h; break;     /* page up    */
        case 1: g_map_view_y += g_map_view_h; break;     /* page down  */
        case 2: g_map_view_y -= 1; break;                /* line up    */
        case 3: g_map_view_y += 1; break;                /* line down  */
        case 4: g_map_cursor -= g_map_view_w; break;     /* page left  */
        case 5: g_map_cursor += g_map_view_w; break;     /* page right */
        case 6: g_map_cursor -= 1; break;                /* line left  */
        case 7: g_map_cursor += 1; break;                /* line right */
        }
        update_map_sliders(YES);
        break;

    case WM_HSLID:
        g_map_cursor = (short)((long)(0x78 - g_map_view_w) * msg->rect.g_x / 1000);
        update_map_sliders(YES);
        break;

    case WM_VSLID:
        g_map_view_y = (short)((long)(100 - g_map_view_h) * msg->rect.g_x / 1000);
        update_map_sliders(YES);
        break;

    case WM_SIZED:
        win = win_find_by_handle(msg->handle);
        if (msg->rect.g_w > g_desk_area.g_w) msg->rect.g_w = g_desk_area.g_w;
        if (msg->rect.g_w < 0x6c) msg->rect.g_w = 0x6c;  /* min 108 x 82 */
        if (msg->rect.g_h < 0x52) msg->rect.g_h = 0x52;
        calc_window_work_area(win, &msg->rect);
        win_set(win, WF_CURRXYWH, &msg->rect);
        update_map_sliders(NO);
        break;
    }
}
