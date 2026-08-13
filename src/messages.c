/*
 * messages.c - Advisory / notice message system  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The message
 * layer: simple setters that stash a pending MSG (+optional map location) in g_message,
 * show_notice which pops the modal dialog for a notice code, and send_messages - the
 * per-frame dispatcher (Micropolis SendMessages) that scrolls the ticker, shows modal
 * notices, and runs the priority-ordered notice queue.  Sozobon C: int = 16-bit.
 * clear_messages, restore_message, flush_pending_message and refresh_notice_window are also
 * here (along with tick_status_messages) - they are frameless C (void, no args -> no LINK frame).
 */
#include "../include/simcity.h"

/* --------------------------------------------------------------- simple setters */

void set_message(msg)
MSG msg; { g_message = msg; }

/* Post a message only if none is already pending; returns 1 if it took. */
short send_message(msg)
MSG msg;
{
    if (g_message == MSG_NONE) { g_message = msg; return 1; }
    return 0;
}

/* Post a message unless it's the same one we last posted (de-dupes repeats). */
void send_message_once(msg)
MSG msg;
{
    static MSG g_last_message;

    if (msg != g_last_message) {
        g_message = msg;
        g_last_message = msg;
    }
}

/* Post a message tied to a map location. */
void send_message_at(msg, x, y)
MSG msg;
short x;
short y;
{
    flush_pending_message();
    g_message_x = x;
    g_message_y = y;
    g_message = msg;
}

/* Post a disaster message at (x,y) only if none pending (coords clamped to the map). */
void send_disaster_message(msg, x, y)
MSG msg;
short x;
short y;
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
void set_disaster_message(msg, x, y)
MSG msg;
short x;
short y;
{
    if (x > 0x77) x = 0x77;
    if (y > 99)   y = 99;
    g_message = msg;
    g_message_x = x;
    g_message_y = y;
}

/* True once more than `interval` VBL ticks have elapsed since *last_tick (which it then
   resets) - a periodic rate limiter on the frame counter. */
BOOL timer_expired(last_tick, interval)
static long *last_tick;
static ushort interval;
{
    if ((ulong)(g_vbl_ticks - *last_tick) > (ulong)interval) {
        *last_tick = g_vbl_ticks;
        return YES;
    }
    return NO;
}

/* Pop the modal notice dialog whose RSC tree matches this notice code (impeachment ends
   the game back to the title). */
void show_notice(msg_code)
static MSG msg_code;
{
    static MSG_TREE_ENTRY g_msg_tree_table[21] = {
    { 16, -12 },
    { 17, -11 },
    { 18, -43 },
    { 19, -100 },
    { 20, -200 },
    { 21, -21 },
    { 22, -10 },
    { 23, -39 },
    { 24, -38 },
    { 25, -37 },
    { 26, -36 },
    { 27, -35 },
    { 10, -6 },
    { 12, -8 },
    { 9, -5 },
    { 7, -3 },
    { 6, -2 },
    { 5, -1 },
    { 11, -7 },
    { 8, -4 },
    { 0, 0 }
};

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

void send_messages()
{
    static short g_notice_queue[20];
    static long g_ticker_timer;
    static long g_notice_redraw_timer;
    static long g_disaster_notice_timer;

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

/* -------------------------------------------------- frameless C notice helpers (no LINK) */

/* Flush any pending message now: from the main task run the dispatcher directly, otherwise
   yield until the message has been consumed (or the sim is resetting). */
void flush_pending_message()
{
    if (g_message == MSG_NONE)
        return;
    if (task_current_task_index() == g_main_task_id) {
        send_messages();
    } else {
        while (g_message != MSG_NONE && sim_reinit_request == SIM_NONE)
            task_yield(2);
    }
}

/* Reset the whole message/notice system to empty (new city / load). */
void clear_messages()
{
    g_message = MSG_NONE;
    g_prev_notice_code = MSG_NONE;
    g_notice_time = g_vbl_ticks;
    g_ticker_len = 0;
    g_notice_queue_len = 0;
    g_msg_table[0].priority = 1;
    g_ticker_text_ptr = " ";
    g_current_notice = MSG_NONE;
    g_cur_notice_code = MSG_NONE;
    strcpy(g_message_ticker_text, " ");
    obj_set_state(main_window_tree, 0x15, OS_DISABLED);   /* grey out the ticker object */
}

/* Re-show the previously dismissed notice, if any. */
void restore_message()
{
    if (g_prev_notice_code != MSG_NONE) {
        g_current_notice = g_prev_notice_code;
        bring_win_to_top();
    }
}

/* Periodically re-assert the notice window on top (every ~5s, or whenever no notice shows). */
void refresh_notice_window()
{
    if (timer_expired(&g_notice_time, 300) != NO || g_cur_notice_code == MSG_NONE)
        bring_win_to_top();
}

/* Scroll the status ticker and, four times a second, refresh the editor window's title bar. */
void tick_status_messages()
{
    static short g_title_last_tick;

    send_messages();
    if (sim_clock >> 2 != g_title_last_tick) {
        g_title_last_tick = sim_clock >> 2;
        update_main_win_title(WIN_EDIT);
    }
}
