/*
 * edit_window.c - Editor (map) window loop  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The main
 * gameplay loop: the editor window's event handling (mouse tool use, the drag view box,
 * window scroll), its keyboard handler (tool shortcuts + arrow-key scrolling), and the
 * tool drag-interaction that actually places tiles.  AES via the GEMFAST wrappers.
 * Sozobon C: int = 16-bit.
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

/* Apply the current tool at the mouse, with feedback and redraw; if the tool supports
   dragging (its descriptor's +2 byte), keep applying it along the mouse's path, with
   Shift constraining the drag to a straight horizontal/vertical line. */
void dialog_interact(short btn_mask)
{
    short lock_x = 0, lock_y = 0;                         /* held axis while constraining */
    short snap_x = g_ev_mouse_x & 0xfff8;                 /* mouse snapped to the tile grid */
    short snap_y = g_ev_mouse_y & 0xfff8;
    short drag = 0;                                       /* 0 on the first pass also lets a
                                                            failure message through */
    for (;;) {
        short result = do_tool(&g_view_box_rect.g_x);

        if (result == 1) {                               /* 1 = tile(s) placed */
            if (g_current_tool == TOOL_BULLDOZER)  play_bulldoze_sound();
            else if (g_current_tool < TOOL_PARK)   play_sfx(SND_BUILD);        /* road/wire/rail */
            else                                   play_sfx(SND_BUILD_ZONE);   /* zones/buildings */
            erase_map_view_box();

            {   /* redraw the affected tiles into the map view */
                GRECT area;
                area.g_w = (g_view_box_rect.g_w >> 3) + 2;
                area.g_h = area.g_w;
                area.g_x = g_tool_map_x;
                area.g_y = g_tool_map_y;
                if (rc_intersect((GRECT *)&g_map_cursor, &area)) {    /* &g_map_cursor = view rect */
                    draw_map_tile(&area.g_x, g_tool_view_x, g_tool_view_y);
                    draw_all_sprites();
                    area.g_x = g_view_box_rect.g_x - 8;
                    area.g_y = g_view_box_rect.g_y - 8;
                    area.g_w = (g_view_box_rect.g_w + 0x1f) & 0xfff0;
                    area.g_h = g_view_box_rect.g_h + 0x10;
                    if (rc_intersect(&g_window_table[0].work, &area))
                        objc_draw(main_window_tree, 0x13, 1, area.g_x, area.g_y, area.g_w, area.g_h);
                }
            }
            g_city_dirty = YES;
        } else {
            play_sfx(SND_BUILD_FAIL);
            if (drag == 0)                               /* only report the first failure */
                g_message = result;
        }

        drag = tool_table[g_current_tool * 16 + 2];      /* descriptor +2 = drag-continuous */
        if (drag == 0)
            break;

        {   /* wait for the next drag position (M2 = keep dragging; M1/button = stop) */
            short evbuf[8];
            EVNT_MASK ev = evnt_multi(MU_M2 | MU_M1 | MU_BUTTON, 1, btn_mask, 0, 1,
                                      g_win0_clip_rect.g_x, g_win0_clip_rect.g_y,
                                      g_win0_clip_rect.g_w, g_win0_clip_rect.g_h, 1, snap_x, snap_y,
                                      8, 8, evbuf, 0, 0, &g_ev_mouse_x, &g_ev_mouse_y, &g_ev_mbutton,
                                      &g_ev_kstate, &g_ev_key, &g_ev_clicks, evbuf);
            if (ev & (MU_M1 | MU_BUTTON)) {
                play_drag_tick_sound();
                return;
            }
        }

        if ((g_ev_kstate & 3) == 0) {                    /* Shift released: free drag */
            lock_x = lock_y = 0;
        } else if (lock_x == 0) {
            if (lock_y == 0) {                           /* first constrained step: choose axis */
                if (abs(g_ev_mouse_x - snap_x) < abs(g_ev_mouse_y - snap_y))
                    lock_x = snap_x;                     /* mostly vertical -> lock x */
                else
                    lock_y = snap_y;                     /* mostly horizontal -> lock y */
            } else {
                g_ev_mouse_y = lock_y;
            }
        } else {
            g_ev_mouse_x = lock_x;
        }
        snap_x = g_ev_mouse_x & 0xfff8;
        snap_y = g_ev_mouse_y & 0xfff8;
        {
            GRECT vb;
            vb.g_x = snap_x;
            vb.g_y = snap_y;
            draw_map_view_box(&vb);
        }
    }
}
