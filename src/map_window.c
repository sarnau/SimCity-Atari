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

/* Refresh the whole minimap window: retitle it, mark the current view dirty, and redraw. */
void map_window_refresh()
{
    updat5_title();
    g_new_map_flags[g_map3_index] = 1;
    setup_map_legends(WIN_EDIT);
}

/* Modal event loop for the minimap window: dispatch messages, menu keys, and clicks
   (on the map to reposition the view, or on a legend button to change the overlay). */

/* Scroll / slider / size messages for the main editor map (WIN_EDIT).  Anything the
   generic handler doesn't take (topping/closing/moving) is a scroll operation here. */
void updat5_title()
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

    register int i;

    /* Nested rather than an early return, so the guard shares the epilogue. */
    if (g_last_map_view_mode != g_map_view_mode) {
        g_last_map_view_mode = g_map_view_mode;
        for (i = 0; i < 11; i++)
            if (g_map_view_mode == g_map_legends[i].view_mode) {
                g_map3_index = i;
                strcpy(g_map_win_title, g_map_legends[i].title);
                wind_set(g_window_table[1].handle, WF_NAME, g_map_win_title, 0, 0);
                return;
            }
    }
}

/* Redraw the minimap for the current view mode.  When called from the minimap window (win !=
   WIN_EDIT) it first runs the density/services legend sub-dialog, which can toggle to the
   growth or fire sub-view, then forces a redraw.  Returns 1 if it drew, 0 if not dirty. */
short setup_map_legends(win)
WINDOW_ID win;
{
    register OBJECT *obj13 = &overview_tree_map[0xd];    /* the scale-bar object */
    register long *sbaddr = (long *)&scalebar_param_maplegend.mfdb.fd_addr;
    GRECT rect;
    short picked;

    if (win != WIN_EDIT) {
        if (g_map_view_mode == MAP_VIEW_POP_DENSITY) {
            obj_calc_offset(overview_tree_map, 5, &rect);
            if ((picked = run_window_dialog(get_tree(TREE_LEGEND_DENSITY), 0xf, &rect, 7)) == 2)
                g_map_view_mode = MAP_VIEW_POP_GROWTH;   /* density -> growth sub-view */
        } else if (g_map_view_mode == MAP_VIEW_POLICE) {
            obj_calc_offset(overview_tree_map, 10, &rect);
            if ((picked = run_window_dialog(get_tree(TREE_LEGEND_SERVICES), 0xf, &rect, 7)) == 2)
                g_map_view_mode = MAP_VIEW_FIRE;         /* police -> fire sub-view */
        }
        updat5_title();
        g_new_map_flags[g_map3_index] = 1;               /* force the redraw below */
    }

    if (g_new_map_flags[g_map3_index] != 0)
        ;
    else
        return 0;

    *sbaddr = (long)maplegend_scalebar_mfdbs[0].fd_addr;
    obj13->ob_flags = OF_NONE;                           /* scale bar visible by default */
    switch (g_map_view_mode) {
    default:
    case MAP_VIEW_CITY_FORM:
        draw_minimap_base();
        obj13->ob_flags = OF_HIDETREE;
        break;
    case MAP_VIEW_POWER:
        power_minimap_draw();
        obj13->ob_flags = OF_HIDETREE;
        break;
    case MAP_VIEW_TRANSPORT:
        transp_minimap_draw();
        obj13->ob_flags = OF_HIDETREE;
        break;
    case MAP_VIEW_POP_DENSITY:
        draw_minimap_base();
        ovl_minimap_draw(pop_density_ptrs[0]);
        break;
    case MAP_VIEW_TRAFFIC:
        draw_minimap_base();
        ovl_minimap_draw(densi_ptrs_tra[0]);
        break;
    case MAP_VIEW_POLLUTION:
        draw_minimap_base();
        ovl_minimap_draw(pollution_ptrs[0]);
        break;
    case MAP_VIEW_CRIME:
        draw_minimap_base();
        ovl_minimap_draw(crime_ptrs[0]);
        break;
    case MAP_VIEW_LAND_VALUE:
        draw_minimap_base();
        ovl_minimap_draw(land_value_ptrs[0]);
        break;
    case MAP_VIEW_POLICE:
        draw_minimap_base();
        cover_minimap_draw(g_polmap_view[0], 0);
        break;
    case MAP_VIEW_FIRE:
        draw_minimap_base();
        cover_minimap_draw(g_fir2_view[0], 0);
        break;
    case MAP_VIEW_POP_GROWTH:
        draw_minimap_base();
        cover_minimap_draw(g_rate_of_growth[0], 1);
        *sbaddr = (long)maplegend_scalebar_mfdbs[1].fd_addr;
        break;
    }
    sprit_map_marke_dra();
    g_new_map_flags[g_map3_index] = 0;
    g_box_drawn_cursor = NO;
    if (win != WIN_EDIT) {
        obj_draw1(overview_tree_map, 0xb);
        obj_draw1(overview_tree_map, 0xc);
    }
    return 1;
}

/* Update the minimap window's title from the current view mode (looks the mode up in the
   legend table, remembers its index, and pushes the name to the window).  Frameless C. */
/* Click in the minimap: centre the editor view box on the clicked point. */
void handl2_click()
{
    short pt[2];                                          /* {x, y} in tiles */
    register GRECT *mv = &g_mvrect;                       /* a3 */

    /* Both subtractions first, then the half-extents; the clip rect is named
       directly while the view rect is reached through the register. */
    pt[0] = g_ev_mouse_x - g_win1_clip_rect.g_x;
    pt[1] = g_mouse_y_ev - g_win1_clip_rect.g_y;
    pt[0] = pt[0] - (mv->g_w >> 1);
    if (pt[0] < 0) pt[0] = 0;
    pt[1] = pt[1] - (mv->g_h >> 1);
    if (pt[1] < 0) pt[1] = 0;

    obj_draw1(overview_tree_map, 0xb);
    g_box_drawn_cursor = NO;
    draw_editor_cursor_box(pt);
    map_sliders_update(NO);
    draw_window_object(0, 0x13);                          /* refresh the editor view */
}

void maps_window_loop()
{
    AES_MSG msg;
    short   obj;
    register EVNT_MASK ev;

    obj_calc_offset(overview_tree_map, 0xb, &g_win1_clip_rect);
    draw_editor_cursor_box(&g_map_cursor);

    while (get_top_window() == WIN_MAPS && g_return_to_title == NO) {
        ev = evnt_multi(MU_TIMER | MU_MESAG | MU_BUTTON | MU_KEYBD, 1, 1, 1,
                        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, (short *)&msg, 0, 0,
                        &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                        &g_ev_kstate, &g_ev_key, &g_ev_clicks);
        wind_update(BEG_UPDATE);

        if (ev & MU_MESAG) {
            if (msg.msg_type == WM_MOVED) {              /* moving repositions the clip rect */
                erase_editor_cursor_box();
                win_message_handle(&msg);
                obj_calc_offset(overview_tree_map, 0xb, &g_win1_clip_rect);
                draw_editor_cursor_box(&g_map_cursor);
            } else
                win_message_handle(&msg);
        }
        if (ev & MU_KEYBD)
            menu_title_normal(g_ev_key);
        if (ev & MU_BUTTON) {
            obj = objc_find(overview_tree_map, 0, 8, g_ev_mouse_x, g_mouse_y_ev);
            if (obj != -1) {
                if (obj != 0xb) {
                    if (form_object_handle(overview_tree_map, &obj) != NO) {
                        g_map_view_mode = obj;           /* a legend button: switch overlay */
                        setup_map_legends(WIN_MAPS);
                    }
                } else
                    handl2_click();                      /* the map area itself */
            }
        }
        wind_update(END_UPDATE);
        if (ev == MU_TIMER)
            task_yield(0L);
    }
    erase_editor_cursor_box();
}
