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
void handle_map_overview_click()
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
void maps_window_loop()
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
void handle_map_scroll_message(msg)
AES_MSG *msg;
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
        if (msg->rect.g_w < 108) msg->rect.g_w = 108;  /* min 108 x 82 */
        if (msg->rect.g_h < 82) msg->rect.g_h = 82;
        calc_window_work_area(win, &msg->rect);
        win_set(win, WF_CURRXYWH, &msg->rect);
        update_map_sliders(NO);
        break;
    }
}

/* Redraw the minimap for the current view mode.  When called from the minimap window (win !=
   WIN_EDIT) it first runs the density/services legend sub-dialog, which can toggle to the
   growth or fire sub-view, then forces a redraw.  Returns 1 if it drew, 0 if not dirty. */
short setup_map_legends(win)
WINDOW_ID win;
{
    GRECT rect;

    if (win != WIN_EDIT) {
        if (g_map_view_mode == MAP_VIEW_POP_DENSITY) {
            obj_calc_offset(map_overview_tree, 5, &rect);
            if (run_window_dialog(get_tree(TREE_LEGEND_DENSITY), 0xf, &rect, 7) == 2)
                g_map_view_mode = MAP_VIEW_POP_GROWTH;         /* density -> growth sub-view */
        } else if (g_map_view_mode == MAP_VIEW_POLICE) {
            obj_calc_offset(map_overview_tree, 10, &rect);
            if (run_window_dialog(get_tree(TREE_LEGEND_SERVICES), 0xf, &rect, 7) == 2)
                g_map_view_mode = MAP_VIEW_FIRE;               /* police -> fire sub-view */
        }
        update_map_win_title();
        g_new_map_flags[g_map_view_index] = 1;                 /* force the redraw below */
    }

    if (g_new_map_flags[g_map_view_index] == 0)
        return 0;

    maplegend_scalebar_param.mfdb.fd_addr = maplegend_scalebar_mfdbs[0].fd_addr;
    map_overview_tree[0xd].ob_flags = OF_NONE;                 /* scale bar visible by default */
    switch (g_map_view_mode) {
    default:
        draw_minimap_base();
        map_overview_tree[0xd].ob_flags = OF_HIDETREE;
        break;
    case MAP_VIEW_POWER:
        draw_minimap_power();
        map_overview_tree[0xd].ob_flags = OF_HIDETREE;
        break;
    case MAP_VIEW_TRANSPORT:
        draw_minimap_transport();
        map_overview_tree[0xd].ob_flags = OF_HIDETREE;
        break;
    case MAP_VIEW_POP_DENSITY:
        draw_minimap_base();
        draw_minimap_overlay(pop_density_ptrs[0]);
        break;
    case MAP_VIEW_TRAFFIC:
        draw_minimap_base();
        draw_minimap_overlay(traffic_density_ptrs[0]);
        break;
    case MAP_VIEW_POLLUTION:
        draw_minimap_base();
        draw_minimap_overlay(pollution_ptrs[0]);
        break;
    case MAP_VIEW_CRIME:
        draw_minimap_base();
        draw_minimap_overlay(crime_ptrs[0]);
        break;
    case MAP_VIEW_LAND_VALUE:
        draw_minimap_base();
        draw_minimap_overlay(land_value_ptrs[0]);
        break;
    case MAP_VIEW_POLICE:
        draw_minimap_base();
        draw_minimap_coverage(g_police_map_view[0], 0);
        break;
    case MAP_VIEW_POP_GROWTH:
        draw_minimap_base();
        draw_minimap_coverage(g_rate_of_growth[0], 1);
        maplegend_scalebar_param.mfdb.fd_addr = maplegend_scalebar_mfdbs[1].fd_addr;
        break;
    case MAP_VIEW_FIRE:
        draw_minimap_base();
        draw_minimap_coverage(g_fire_map_view[0], 0);
        break;
    }
    draw_sprite_map_markers();
    g_new_map_flags[g_map_view_index] = 0;
    g_cursor_box_drawn = NO;
    if (win != WIN_EDIT) {
        obj_draw1(map_overview_tree, 0xb);
        obj_draw1(map_overview_tree, 0xc);
    }
    return 1;
}

/* Update the minimap window's title from the current view mode (looks the mode up in the
   legend table, remembers its index, and pushes the name to the window).  Frameless C. */
void update_map_win_title()
{
    static MAP_VIEW_MODE g_last_map_view_mode;
    static MAP_LEGEND g_map_legends[11] = {
    { "City Form",          MAP_VIEW_CITY_FORM },
    { "Power Grid",         MAP_VIEW_POWER },
    { "Transportation",     MAP_VIEW_TRANSPORT },
    { "Population Density", MAP_VIEW_POP_DENSITY },
    { "Traffic Density",    MAP_VIEW_TRAFFIC },
    { "Pollution Map",      MAP_VIEW_POLLUTION },
    { "Crime Map",          MAP_VIEW_CRIME },
    { "Land Value",         MAP_VIEW_LAND_VALUE },
    { "Police Protection",  MAP_VIEW_POLICE },
    { "Fire Protection",    MAP_VIEW_FIRE },
    { "Population Growth",  MAP_VIEW_POP_GROWTH }
};

    int i;

    if (g_last_map_view_mode == g_map_view_mode)
        return;
    g_last_map_view_mode = g_map_view_mode;
    for (i = 0; i < 11; i++)
        if (g_map_view_mode == g_map_legends[i].view_mode) {
            g_map_view_index = i;
            strcpy(g_map_win_title, g_map_legends[i].title);
            wind_set(g_window_table[1].handle, WF_NAME, g_map_win_title, 0, 0);
            return;
        }
}

/* Refresh the whole minimap window: retitle it, mark the current view dirty, and redraw. */
void refresh_map_window()
{
    update_map_win_title();
    g_new_map_flags[g_map_view_index] = 1;
    setup_map_legends(WIN_EDIT);
}
