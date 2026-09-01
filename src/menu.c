/*
 * menu.c - Menu bar handling  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The GEM
 * menu bar (RSC tree 2 = g_menu_tree): item enable/disable, the main menu-selection dispatch,
 * and the keyboard shortcut / cheat-code handler.  AES via the GEMFAST wrappers.
 * Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Grey out / re-enable a menu entry (OS_DISABLED on the menu tree). */
void menu_enable_item(item)
MENU_ITEM item;  { obj_clr_state(g_menu_tree, item, OS_DISABLED); }
void menu_disable_item(item)
MENU_ITEM item; { obj_set_state(g_menu_tree, item, OS_DISABLED); }

/* Act on a menu selection (title, item) and un-highlight the menu title afterwards. */
void menu_select_handle(title, item)
MENU_ITEM title;
MENU_ITEM item;
{
    register OBJECT *tree;
    GRECT rect;

    graf_mouse(ARROW, NULL);

    switch (title) {
    case MENU_TITLE_DESK:
        if (item == MENU_ABOUT) {
            obj_calc_offset(g_menu_tree, 10, &rect);
            run_window_dialog(get_tree(TREE_ABOUT), 0x3c, &rect, 7);
        }
        break;

    case MENU_TITLE_FILE:
        switch (item) {
        case MENU_LOAD_SCENARIO: if (confirm_save() != NO) load_scenario(); break;
        case MENU_NEW_CITY:      if (confirm_save() != NO) start_new_city(NO); break;
        case MENU_LOAD_CITY:     if (confirm_save() != NO) load_city(NULL, SCENARIO_NONE); break;
        case MENU_SAVE:          save_city(g_filename_city); break;
        case MENU_SAVE_AS:       save_city(NULL); break;
        case MENU_QUIT:
            if (confirm_save() != NO) {
                menu_tnormal(g_menu_tree, MENU_TITLE_FILE, YES);
                task_shutdown();
                task_yield(-1);                          /* never returns after shutdown */
            }
            break;
        }
        break;

    case MENU_TITLE_OPTIONS:
        switch (item) {
        case MENU_AUTO_BULLDOZE: g_auto_bulldoze ^= YES; break;
        case MENU_AUTO_BUDGET:   g_aut2_budget ^= YES; break;
        case MENU_AUTO_GOTO:     g_opt_auto_goto ^= YES; break;
        case MENU_SOUND:
            g_sound_enabled ^= YES;
            if (g_sound_enabled == NO) sound_stop();
            break;
        case MENU_SPEED: {
            short picked;
            obj_calc_offset(g_menu_tree, 0x20, &rect);
            tree = get_tree(TREE_SELECT_SPEED);
            obj_select(tree, 6 - g_sim_speed);           /* preselect the current speed */
            picked = run_window_dialog(tree, 0x3c, &rect, 7);
            if (picked != 0) g_sim_speed = 6 - picked;
            draw_tree_obj(tree, 0, -1, obj_deselect);
            break;
        }
        case MENU_ANIMATE_ALL: g_opt_bg_window_update ^= YES; break;
        }
        menu_check_item();                               /* refresh the option checkmarks */
        break;

    case MENU_TITLE_DISASTERS:
        switch (item) {
        case MENU_FIRE:       disaster_request |= DISASTER_FIRE; break;
        case MENU_FLOOD:      disaster_request |= DISASTER_FLOOD; break;
        case MENU_AIR_CRASH:  disaster_request |= DISASTER_AIR_CRASH; break;
        case MENU_TORNADO:    disaster_request |= DISASTER_TORNADO; break;
        case MENU_EARTHQUAKE: disaster_request |= DISASTER_EARTHQUAKE; break;
        case MENU_MONSTER:    disaster_request |= DISASTER_MONSTER; break;
        case MENU_DISABLE_DISASTERS:
            g_disabled_disasters ^= YES;
            menu_icheck(g_menu_tree, MENU_DISABLE_DISASTERS, g_disabled_disasters);
            break;
        }
        break;

    case MENU_TITLE_WINDOWS:
        switch (item) {
        case MENU_MAPS:       obj_calc_offset(g_menu_tree, 0x2c, &rect); open_window(WIN_MAPS, &rect); break;
        case MENU_GRAPHS:     obj_calc_offset(g_menu_tree, 0x2d, &rect); open_window(WIN_GRAPHS, &rect); break;
        case MENU_BUDGET:     obj_calc_offset(g_menu_tree, 0x2e, &rect); calc_budget_funding(1, &rect); break;
        case MENU_EDIT:       obj_calc_offset(g_menu_tree, 0x30, &rect); open_window(WIN_EDIT, &rect); break;
        case MENU_EVALUATION: obj_calc_offset(g_menu_tree, 0x30, &rect); run_evaluation_dialog(&rect); break;
        }
        break;
    }

    menu_tnormal(g_menu_tree, title, YES);                    /* un-highlight the title */
}

/* Keyboard shortcuts: Ctrl+letter menu commands, '0'..'3' sim speed, and the "MONEY"
   cheat-code state machine (spelling MONEY grants $10000).  Returns YES if consumed. */
void menu_check_item()
{
    menu_icheck(g_menu_tree, 0x1c, g_auto_bulldoze);
    menu_icheck(g_menu_tree, 0x1d, g_aut2_budget);
    menu_icheck(g_menu_tree, 0x1e, g_opt_auto_goto);
    menu_icheck(g_menu_tree, 0x1f, g_sound_enabled);
    menu_icheck(g_menu_tree, 0x21, g_opt_bg_window_update);
    menu_icheck(g_menu_tree, 0x2a, g_disabled_disasters);
}

/* Sync the six toggle-menu checkmarks to their option globals (auto-bulldoze, auto-budget,
   auto-goto, sound, background window redraw, disasters). */
BOOL menu_title_normal(key)
uint key;
{
    static MONEY_CHEAT_STATE g_money_cheat_state = MONEY_CHEAT_NONE;

    uint ch = key & 0xff;

    if (ch != 0) {
        if (ch < 0x21) {                                 /* Ctrl+letter menu shortcut */
            switch (g_key_caps_table[key >> 8]) {
            case 'B': menu_tnormal(g_menu_tree, 7, NO); menu_select_handle(MENU_TITLE_WINDOWS, MENU_BUDGET); return YES;
            case 'E': menu_tnormal(g_menu_tree, 7, NO); menu_select_handle(MENU_TITLE_WINDOWS, MENU_EVALUATION); return YES;
            case 'G': menu_tnormal(g_menu_tree, 7, NO); menu_select_handle(MENU_TITLE_WINDOWS, MENU_GRAPHS); return YES;
            case 'M': menu_tnormal(g_menu_tree, 7, NO); menu_select_handle(MENU_TITLE_WINDOWS, MENU_MAPS); return YES;
            case 'L': menu_tnormal(g_menu_tree, 4, NO); menu_select_handle(MENU_TITLE_FILE, MENU_LOAD_CITY); return YES;
            case 'P': menu_tnormal(g_menu_tree, 4, NO); menu_select_handle(MENU_TITLE_FILE, MENU_LOAD_SCENARIO); return YES;
            case 'S':
                menu_tnormal(g_menu_tree, 4, NO);
                if (obj_is_enabled(g_menu_tree, 0x17) == 0)   /* no current filename -> Save As */
                    menu_select_handle(MENU_TITLE_FILE, MENU_SAVE_AS);
                else
                    menu_select_handle(MENU_TITLE_FILE, MENU_SAVE);
                return YES;
            }
        } else if (ch < 0x44) {                          /* '0'..'3' set the sim speed */
            if (ch >= '0' && ch <= '3') {
                g_sim_speed = ch - '0';
                return YES;
            }
        } else {                                         /* the M-O-N-E-Y cheat */
            switch (ch) {
            case 'M': if (g_money_cheat_state == MONEY_CHEAT_NONE) { g_money_cheat_state = MONEY_CHEAT_M; return YES; } break;
            case 'O': if (g_money_cheat_state == MONEY_CHEAT_M) { g_money_cheat_state = MONEY_CHEAT_MO; return YES; } break;
            case 'N': if (g_money_cheat_state == MONEY_CHEAT_MO) { g_money_cheat_state = MONEY_CHEAT_MON; return YES; } break;
            case 'E': if (g_money_cheat_state == MONEY_CHEAT_MON) { g_money_cheat_state = MONEY_CHEAT_MONE; return YES; } break;
            case 'Y':
                if (g_money_cheat_state == MONEY_CHEAT_MONE) {
                    g_money_cheat_state = MONEY_CHEAT_NONE;
                    if (g_total_funds < 80000) {         /* grant $10000, up to a ceiling */
                        g_total_funds += 10000;
                        updat4_title(WIN_MAPS);
                        g_quake_key_count++;             /* overuse invites earthquakes */
                    }
                    return YES;
                }
                break;
            }
        }
    }
    g_money_cheat_state = MONEY_CHEAT_NONE;                              /* any other key resets the cheat */
    return NO;
}


/* Dispatch one AES window/menu message; returns YES if we handled it. */
BOOL win_message_handle(msg)
AES_MSG *msg;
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
    case WM_CLOSED:
        win = win_find_by_handle(msg->handle);
        close_window(win, &g_dialog_grow_rect);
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
    AES_MSG   msg;
    EVNT_MASK ev;
    WINDOW_ID top;

    while (g_return_to_title == NO) {
        top = get_top_window();
        if (top == WIN_NONE) {
            ev = evnt_multi(MU_TIMER | MU_MESAG | MU_KEYBD, 1, 0, 1,
                            0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                            (short *)&msg, 0, 0,
                            &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                            &g_ev_kstate, &g_ev_key, &g_ev_clicks, (short *)&msg);
            wind_update(BEG_UPDATE);
            if (ev & MU_MESAG)
                win_message_handle(&msg);
            if (ev & MU_KEYBD)
                menu_title_normal(g_ev_key);
            wind_update(END_UPDATE);
            if (ev == MU_TIMER)
                task_yield(0);
        } else if (top == WIN_EDIT) {
            edit_window_loop();
        } else if (top == WIN_MAPS) {
            maps_window_loop();
        } else if (top == WIN_GRAPHS) {
            graphs_window_loop();
        } else if (top == WIN_BUDGET) {
            while (get_top_window() == WIN_BUDGET)     /* idle while the budget dialog is up */
                task_yield(WIN_BUDGET);
        }
    }
}