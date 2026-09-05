/*
 * window_events.c - GEM window event handling  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  Dispatch of
 * AES window messages, the map-window zoom toggle, the mouse-interaction refresh, and the
 * main-window title bar.  Drives the AES only through the GEMFAST wrappers.
 * Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* 0x5ce62: WINDOW_E.O's whole data segment - two bytes, right after edit_window.c's
   string pool ends and right before FORMAT.O.  File scope rather than a static inside
   the key handler so the object exports a symbol; nothing can place two anonymous
   bytes by content. */
MONEY_CHEAT_STATE g_money_cheat_state = MONEY_CHEAT_NONE;


/* Refresh after mouse interaction over the map.  A right-button drag (unless the tool is
   the bulldozer) drags the map-view box; otherwise it's a normal tool interaction. */


/* Rebuild the main window's title ("<city> <Month> <year>  $<funds>") when the month,
   year or treasury changes, then refresh tool affordability. */

/* The background window-refresh task: an endless throttle-driven loop that ticks the status
   ticker, animates + redraws the editor map, refreshes the minimap and graph windows when
   their census/overlays change, blinks the map/cursor boxes, and services pending budget.
   Update intervals run a touch faster on 60Hz NTSC than on 50Hz PAL. */

void blink_map_cursor()
{
    long  start;
    short saved;
    register short *cur = &g_map_cursor;   /* the original keeps this in a3 */

    saved = *cur;
    if (*cur == 0)                                    /* keep room to decrement */
        *cur = 1;
    g_earthquake_shake = 0;
    start = g_vbl_ticks;

    while ((ulong)(g_vbl_ticks - start) < 0xfa) {
        play_sfx(SND_HONK);
        (*cur)--;
        draw_map_tile(cur, 0, 0);
        draw_all_sprites();
        draw_window_object(0, 0x13);
        task_yield(2);
        play_sfx(SND_HONK);
        (*cur)++;
        draw_map_tile(cur, 0, 0);
        draw_all_sprites();
        draw_window_object(0, 0x13);
        task_yield(2);
    }

    *cur = saved;
    draw_map_tile(cur, 0, 0);
    draw_all_sprites();
    draw_window_object(0, 0x13);
}

void do_pending_budget()
{
    if (budget_pending != 0) {
        sound_stop();
        clear_messages();
        calc_budget_funding(0, &g_dialog_grow_rect);
        budget_pending = 0;
    }
}

BOOL menu_title_normal(key)
uint key;
{


    uint ch   = key & 0xff;
    uint scan = (key >> 8) & 0xff;

    if (ch != 0) {
        if (ch > 0x20) {                                 /* printable: speed keys + MONEY cheat */
            switch (ch) {
            case '0': case '1': case '2': case '3':      /* set the sim speed */
                g_sim_speed = ch - '0';
                return YES;
            case 'E': if (g_money_cheat_state != MONEY_CHEAT_MON) break; g_money_cheat_state++; return YES;
            case 'M': if (g_money_cheat_state != MONEY_CHEAT_NONE) break; g_money_cheat_state++; return YES;
            case 'N': if (g_money_cheat_state != MONEY_CHEAT_MO) break; g_money_cheat_state++; return YES;
            case 'O': if (g_money_cheat_state != MONEY_CHEAT_M) break; g_money_cheat_state++; return YES;
            case 'Y':
                if (g_money_cheat_state != MONEY_CHEAT_MONE) break;
                g_money_cheat_state = MONEY_CHEAT_NONE;
                if (g_total_funds < 80000) {             /* grant $10000, up to a ceiling */
                    g_total_funds += 10000;
                    updat4_title(WIN_MAPS);
                    g_quake_key_count++;                 /* overuse invites earthquakes */
                }
                return YES;
            }
        } else {                                         /* Ctrl+letter menu shortcut */
            switch (g_key_caps_table[scan]) {
            case 'B': menu_tnormal(g_menu_tree, 7, NO); menu_select_handle(MENU_TITLE_WINDOWS, MENU_BUDGET); return YES;
            case 'E': menu_tnormal(g_menu_tree, 7, NO); menu_select_handle(MENU_TITLE_WINDOWS, MENU_EVALUATION); return YES;
            case 'G': menu_tnormal(g_menu_tree, 7, NO); menu_select_handle(MENU_TITLE_WINDOWS, MENU_GRAPHS); return YES;
            case 'L': menu_tnormal(g_menu_tree, 4, NO); menu_select_handle(MENU_TITLE_FILE, MENU_LOAD_CITY); return YES;
            case 'M': menu_tnormal(g_menu_tree, 7, NO); menu_select_handle(MENU_TITLE_WINDOWS, MENU_MAPS); return YES;
            case 'P': menu_tnormal(g_menu_tree, 4, NO); menu_select_handle(MENU_TITLE_FILE, MENU_LOAD_SCENARIO); return YES;
            case 'S':
                menu_tnormal(g_menu_tree, 4, NO);
                if (obj_is_enabled(g_menu_tree, 0x17) != 0)   /* have a filename -> plain Save */
                    menu_select_handle(MENU_TITLE_FILE, MENU_SAVE);
                else
                    menu_select_handle(MENU_TITLE_FILE, MENU_SAVE_AS);
                return YES;
            }
        }
    }
    g_money_cheat_state = MONEY_CHEAT_NONE;              /* any other key resets the cheat */
    return NO;
}

/* Dispatch one AES window/menu message; returns YES if we handled it. */
BOOL win_message_handle(msg)
register AES_MSG *msg;
{
    WINDOW_ID win;

    switch (msg->msg_type) {
    case MN_SELECTED:                                       /* menu pick: title + item */
        menu_select_handle(msg->handle, msg->rect.g_x);
        break;
    case WM_REDRAW:
        redraw_window(msg->handle, &msg->rect);
        break;
    case WM_TOPPED:
        wind_set(msg->handle, WF_TOP, 0, 0, 0, 0);
        break;
    case WM_CLOSED:                                         /* no local: fed straight in */
        close_window(win_find_by_handle(msg->handle), &g_dialog_grow_rect);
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

void win_event_loop()
{
    EVNT_MASK ev;
    AES_MSG   msg;
    WINDOW_ID top;

    while (g_return_to_title == NO) {
        top = get_top_window();
        switch (top) {
        case WIN_NONE:
            ev = evnt_multi(MU_TIMER | MU_MESAG | MU_KEYBD, 1, 0, 1,
                            0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                            (short *)&msg, 0, 0,
                            &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                            &g_ev_kstate, &g_ev_key, &g_ev_clicks);
            wind_update(BEG_UPDATE);
            if (ev & MU_MESAG)
                win_message_handle(&msg);
            if (ev & MU_KEYBD)
                menu_title_normal(g_ev_key);
            wind_update(END_UPDATE);
            if (ev == MU_TIMER)
                task_yield(0L);
            break;
        case WIN_EDIT:
            edit_window_loop();
            break;
        case WIN_MAPS:
            maps_window_loop();
            break;
        case WIN_GRAPHS:
            graphs_window_loop();
            break;
        case WIN_BUDGET:
            while (get_top_window() == WIN_BUDGET)     /* idle while the budget dialog is up */
                task_yield_l(0);      /* the original passes a WORD here - a K&R slip it keeps */
            break;
        }
    }
}
