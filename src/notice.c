/*
 * notice.c - Pending-notice handling  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (bring_win_to_top is C - it opens with LINK).
 * When the simulation raises a notice (g_current_notice), this flashes/enables the
 * go-to-notice button, optionally auto-scrolls the map to the event, and loads the
 * scrolling ticker text.  AES via the GEMFAST wrappers.  Sozobon C: int = 16-bit.
 *
 * g_msg_table[] is MSG_INFO { short priority; char *text }.  Entry [0] doubles as the
 * ticker scroll state.  NB: the binary reads a notice's type from the *next* slot's
 * priority (g_msg_table[idx+1]) while taking its text from g_msg_table[idx] - a quirk of
 * the original's table indexing, preserved here.
 */
#include "../include/simcity.h"

void bring_win_to_top(void)
{
    WINDOW_ID top = get_top_window();
    int idx;
    short ntype;

    if (g_current_notice == MSG_NONE || g_window_table[0].is_open == NO)
        return;

    if (g_cur_notice_code != g_current_notice)
        g_prev_notice_code = g_cur_notice_code;
    g_cur_notice_code = g_current_notice;
    g_notice_time = g_vbl_ticks;

    idx = g_current_notice + MSG_SCENARIO_DULLSVILLE;    /* table index = notice - 1 */
    ntype = g_msg_table[idx + 1].priority;              /* type from the next slot (see header) */

    if (ntype == 6 || ntype == 8) {                     /* a located notice: it has a map spot */
        g_notice_x = g_message_x;
        g_notice_y = g_message_y;
        if (g_opt_auto_goto == NO) {                    /* manual: just light up the go-to button */
            obj_clr_state(main_window_tree, 0x15, OS_SELECTED | OS_DISABLED);
            if (top == WIN_EDIT) obj_draw1(main_window_tree, 0x15);
            else                 draw_window_object(0, 0x15);
        } else if (top == WIN_EDIT) {                   /* auto-goto: scroll straight to it */
            recenter_map_view();
        } else if (top == WIN_MAPS || top == WIN_GRAPHS) {
            wind_set(g_window_table[0].handle, WF_TOP, 0, 0, 0, 0);
            recenter_map_view();
        } else if (top == WIN_BUDGET) {
            obj_clr_state(main_window_tree, 0x15, OS_SELECTED | OS_DISABLED);
            draw_window_object(0, 0x15);
        }
    } else {                                            /* non-located: grey the go-to button */
        obj_set_state(main_window_tree, 0x15, OS_DISABLED);
        if (top == WIN_EDIT) obj_draw1(main_window_tree, 0x15);
        else                 draw_window_object(0, 0x15);
    }

    if (g_current_notice < 47) {                        /* a scrolling-ticker message */
        int visible;
        g_ticker_text_ptr = g_msg_table[idx].text;
        g_ticker_len = strlen(g_ticker_text_ptr);
        visible = (g_window_table[0].work.g_w - 0x38) >> 3;    /* chars that fit in the ticker */
        if (g_ticker_len < visible) {                   /* fits: show it straight away */
            strcpy(g_message_ticker_text, g_ticker_text_ptr);
            if (top == WIN_EDIT) obj_draw1(main_window_tree, 0x14);
            else                 draw_window_object(0, 0x14);
            g_ticker_len = 0;
            g_msg_table[0].priority = 1;                /* ticker scroll position */
        } else {
            g_msg_table[0].priority = 1 - visible;      /* too long: start off the right edge */
        }
    }
    g_current_notice = MSG_NONE;
}
