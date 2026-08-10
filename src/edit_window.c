/*
 * edit_window.c - Editor (map) window loop  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (both are C - they open with LINK).  The main
 * gameplay loop: the editor window's event handling (mouse tool use, the drag view box,
 * window scroll) and its keyboard handler (tool shortcuts + arrow-key scrolling).  AES
 * via the GEMFAST wrappers.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Main editor window event loop: run while the map window is on top. */
void edit_window_loop(void)
{
    GRECT box;                                           /* mouse snapped to the 8px grid */
    AES_MSG msg;
    int dummy;

    g_map_view_box_shown = 0;
    box.g_x = 0;
    box.g_y = 0;
    obj_calc_offset(main_window_tree, 0x13, &g_win0_clip_rect);
    rc_intersect(&g_window_table[0].work, &g_win0_clip_rect);

    while (get_top_window() == WIN_EDIT && g_return_to_title == NO) {
        EVNT_MASK ev = evnt_multi(MU_TIMER | MU_MESAG | MU_M2 | MU_M1 | MU_BUTTON | MU_KEYBD, 1, 1, 1,
                                  g_map_view_box_shown, g_win0_clip_rect.g_x, g_win0_clip_rect.g_y,
                                  g_win0_clip_rect.g_w, g_win0_clip_rect.g_h, 1, box.g_x, box.g_y,
                                  8, 8, (short *)&msg, 0, 0, &g_ev_mouse_x, &g_ev_mouse_y,
                                  &g_ev_mbutton, &g_ev_kstate, &g_ev_key, &g_ev_clicks, (short *)&msg);
        graf_mkstate(&dummy, &dummy, &g_ev_mbutton, &g_ev_kstate);
        box.g_x = g_ev_mouse_x & 0xfff8;                 /* snap to the tile grid */
        box.g_y = g_ev_mouse_y & 0xfff8;
        if (g_ev_mbutton & 2)                            /* right button also counts as a click */
            ev |= MU_BUTTON;
        wind_update(BEG_UPDATE);

        if (ev & MU_MESAG) {                             /* window scroll/size/etc. */
            erase_map_view_box();
            handle_map_scroll_message(&msg);
            obj_calc_offset(main_window_tree, 0x13, &g_win0_clip_rect);
            rc_intersect(&g_window_table[0].work, &g_win0_clip_rect);
            g_map_view_box_shown = 0;
            ev &= ~MU_BUTTON;
            g_ev_mbutton = 0;
        }
        if (ev & MU_M1) {                                /* mouse crossed the tile boundary */
            g_map_view_box_shown ^= 1;
            if (g_map_view_box_shown == 0) erase_map_view_box();
            else                           draw_map_view_box(&box);
        }
        if ((ev & MU_M2) && g_map_view_box_shown)
            draw_map_view_box(&box);
        if (ev & MU_KEYBD)
            handle_edit_key(g_ev_key);

        if (ev & MU_BUTTON) {
            int obj = objc_find(main_window_tree, 0, 8, g_ev_mouse_x, g_ev_mouse_y);
            ev &= ~MU_BUTTON;
            if (obj == 0x13) {                           /* the map area: use the current tool */
                refresh_window(&box);
            } else if (obj == 0x14) {                    /* the message ticker */
                if (!(g_ev_mbutton & 2)) restore_message();
            } else if (obj != -1 && !(g_ev_mbutton & 2) &&
                       handle_form_object(main_window_tree, &obj) != NO) {
                if (obj == 0x15) {                       /* the go-to-notice button */
                    recenter_map_view();
                } else {
                    TOOL_TYPE tool = obj - 2;            /* palette buttons 3..16 -> tools 1..14 */
                    if (tool > 0 && tool < 0xf && ask_power_plant_type(tool, YES) == 0) {
                        obj_set_state(main_window_tree, obj, OS_DISABLED);
                        obj_draw1(main_window_tree, obj);
                    }
                }
            }
        }
        wind_update(END_UPDATE);
        if (ev == MU_TIMER)
            task_yield(0);
    }
    erase_map_view_box();
}

/* Keyboard handling for the editor window: menu shortcuts, arrow-key scrolling, and the
   single-shot tool shortcuts (B/P/R/T over the map, Q to query the tile under the mouse). */
void handle_edit_key(uint key)
{
    TOOL_TYPE saved_tool = g_current_tool;
    TOOL_TYPE tool = TOOL_NONE;

    if (menu_title_normal(key) != NO)                    /* menu shortcut / cheat consumed it */
        return;

    if ((key & 0xff) == 0) {                             /* extended (arrow) keys -> scroll */
        AES_MSG msg;
        int arrow;
        switch (key) {
        case 0x4800: arrow = 2; break;                   /* up    */
        case 0x4b00: arrow = 6; break;                   /* left  */
        case 0x4d00: arrow = 7; break;                   /* right */
        case 0x5000: arrow = 3; break;                   /* down  */
        default:     return;
        }
        msg.msg_type = WM_ARROWED;
        msg.rect.g_x = arrow;
        handle_map_scroll_message(&msg);
        return;
    }

    switch (key & 0x7f) {                                /* tool shortcuts (over the map) */
    case 'B': case 'b': if (g_map_view_box_shown) tool = TOOL_BULLDOZER; break;
    case 'P': case 'p': if (g_map_view_box_shown) tool = TOOL_POWER; break;
    case 'R': case 'r': if (g_map_view_box_shown) tool = TOOL_ROAD; break;
    case 'T': case 't': if (g_map_view_box_shown) tool = TOOL_RAIL; break;
    case 'Q': case 'q':
        if (objc_find(main_window_tree, 0, 8, g_ev_mouse_x, g_ev_mouse_y) == 0x13)
            run_zone_query_dialog(g_ev_mouse_x, g_ev_mouse_y);
        break;
    }

    if (tool != TOOL_NONE) {                             /* apply the shortcut tool once */
        ask_power_plant_type(tool, NO);
        wind_update(BEG_MCTRL);
        dialog_interact(2);
        wind_update(END_MCTRL);
        ask_power_plant_type(saved_tool, NO);
    }
}
