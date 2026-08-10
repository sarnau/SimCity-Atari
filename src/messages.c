/*
 * messages.c - Advisory / notice message system  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The message
 * layer: simple setters that stash a pending MSG (+optional map location) in g_message,
 * show_notice which pops the modal dialog for a notice code, and send_messages - the
 * per-frame dispatcher (Micropolis SendMessages) that scrolls the ticker, shows modal
 * notices, and runs the priority-ordered notice queue.  Sozobon C: int = 16-bit.
 * (clear_messages, restore_message, tick_status_messages, flush_pending_message are asm.)
 */
#include "../include/simcity.h"

/* --------------------------------------------------------------- simple setters */

void set_message(MSG msg) { g_message = msg; }

/* Post a message only if none is already pending; returns 1 if it took. */
short send_message(MSG msg)
{
    if (g_message == MSG_NONE) { g_message = msg; return 1; }
    return 0;
}

/* Post a message unless it's the same one we last posted (de-dupes repeats). */
void send_message_once(MSG msg)
{
    if (msg != g_last_message) {
        g_message = msg;
        g_last_message = msg;
    }
}

/* Post a message tied to a map location. */
void send_message_at(MSG msg, short x, short y)
{
    flush_pending_message();
    g_message_x = x;
    g_message_y = y;
    g_message = msg;
}

/* Post a disaster message at (x,y) only if none pending (coords clamped to the map). */
void send_disaster_message(MSG msg, short x, short y)
{
    if (x > 119) x = 119;
    if (y > 99)  y = 99;
    if (g_message == MSG_NONE) {
        g_message = msg;
        g_message_x = x;
        g_message_y = y;
    }
}

/* Force a disaster message at (x,y), replacing any pending one. */
void set_disaster_message(MSG msg, short x, short y)
{
    if (x > 0x77) x = 0x77;
    if (y > 99)   y = 99;
    g_message = msg;
    g_message_x = x;
    g_message_y = y;
}

/* True once more than `interval` VBL ticks have elapsed since *last_tick (which it then
   resets) - a periodic rate limiter on the frame counter. */
BOOL timer_expired(long *last_tick, ushort interval)
{
    if ((ulong)(g_vbl_ticks - *last_tick) > (ulong)interval) {
        *last_tick = g_vbl_ticks;
        return YES;
    }
    return NO;
}

/* Pop the modal notice dialog whose RSC tree matches this notice code (impeachment ends
   the game back to the title). */
void show_notice(MSG msg_code)
{
    MSG_TREE_ENTRY *rsc;

    for (rsc = g_msg_tree_table; rsc->code != MSG_NONE; rsc++)
        if (msg_code == rsc->code) {
            run_window_dialog(get_tree(rsc->tree), 30, &g_dialog_grow_rect, 7);
            break;
        }
    if (msg_code == MSG_NOTICE_IMPEACHMENT)
        g_return_to_title = YES;
}

/* ---------------------------------------------------- the per-frame dispatcher */

void send_messages(void)
{
    WINDOW_ID top = get_top_window();
    int   prio = 0;
    MSG   msg;

    /* --- scroll the status ticker one character every 3 ticks --- */
    if (timer_expired(&g_ticker_timer, 3) != NO && g_window_table[0].is_open != NO &&
        g_msg_table[0].priority <= g_ticker_len) {
        char *dst = g_message_ticker_text;
        char *src = g_ticker_text_ptr;
        int   width = (g_window_table[0].work.g_w - 0x38) >> 3;   /* ticker width in chars */
        int   off = g_msg_table[0].priority;

        if (off < -width)
            off = g_msg_table[0].priority = 1 - width;
        if (off < 0) {                               /* scrolling in from the right: pad spaces */
            int i = off;
            while (++i < 0) { *dst++ = ' '; width--; }
            for (; i < width; i++) *dst++ = *src++;
            *dst = '\0';
        } else {
            strcpy(g_message_ticker_text, g_ticker_text_ptr + off);
        }
        g_msg_table[0].priority++;
        if (top == WIN_EDIT)                          obj_draw1(main_window_tree, 0x14);
        else if (timer_expired(&g_notice_redraw_timer, 3) != NO) draw_window_object(0, 0x14);
    }

    /* --- dispatch the pending message --- */
    msg = g_message;
    if (msg != MSG_NONE) {
        if (msg < MSG_NONE) {                         /* negative code = a modal notice */
            if (g_window_table[WIN_BUDGET].is_open != NO)
                return;                               /* budget dialog up: try again next frame */
            if (msg < MSG_NOTICE_TRAFFIC || msg > MSG_NOTICE_POLLUTION) {
                if (msg > MSG_NOTICE_WINNER) {        /* has a map location */
                    g_current_notice = -msg;
                    bring_win_to_top();
                }
                show_notice(msg);
            } else {                                  /* pollution/crime/traffic: throttle ~5s */
                if (timer_expired(&g_disaster_notice_timer, 300) != NO) {
                    g_current_notice = -msg;
                    bring_win_to_top();
                    show_notice(msg);
                }
            }
            g_message = MSG_NONE;
            return;
        }

        /* positive code = ticker advice: insert into the priority-ordered notice queue */
        g_message = MSG_NONE;
        prio = g_msg_table[msg].priority;
        {
            int dup = 0, i;
            if (prio < 6 || prio > 8)                 /* de-dupe non-located notices */
                for (i = 0; i < g_notice_queue_len; i++)
                    if (g_notice_queue[i] == msg) dup = 1;
            if (!dup) {
                i = 0;
                while (i < g_notice_queue_len && prio <= g_msg_table[g_notice_queue[i]].priority)
                    i++;
                if (i != 20) {                        /* not past the end of the queue */
                    int n = g_notice_queue_len, j;
                    if (g_notice_queue_len != 20) n = ++g_notice_queue_len;
                    for (j = n - 1; j > i; j--)
                        g_notice_queue[j] = g_notice_queue[j - 1];
                    g_notice_queue[i] = msg;
                }
            }
        }
    }

    /* --- promote the next queued notice (unless one is already showing) --- */
    if (g_current_notice == MSG_NONE || prio > 5) {
        if (g_notice_queue_len == 0) {
            g_current_notice = MSG_NONE;
        } else {
            int i;
            g_notice_queue_len--;
            g_current_notice = g_notice_queue[0];
            for (i = 0; i < g_notice_queue_len; i++)
                g_notice_queue[i] = g_notice_queue[i + 1];
            if (g_msg_table[g_current_notice].priority > 5) {
                bring_win_to_top();
                return;
            }
        }
    }
    refresh_notice_window();
}
