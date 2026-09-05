/*
 * messages.c - Advisory / notice message system  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The message
 * layer: simple setters that stash a pending MSG (+optional map location) in g_message,
 * show_notice which pops the modal dialog for a notice code, and messa_sen - the
 * per-frame dispatcher (Micropolis SendMessages) that scrolls the ticker, shows modal
 * notices, and runs the priority-ordered notice queue.  Sozobon C: int = 16-bit.
 * clear_messages, restore_message, flush_pending_message and notice_window_refresh are also
 * here (along with tick_status_messages) - they are frameless C (void, no args -> no LINK frame).
 */
#include "../include/simcity.h"

/* --------------------------------------------------------------- simple setters */


/* 0x5d134: how far the ticker has scrolled, in characters - MESSAGES.O's first datum,
   two bytes ahead of g_msg_table.  It is NOT g_msg_table[0].priority: the original
   reaches it as an absolute word while every table access goes through the base at
   0x5d136 with the priority at +4, so they are different locations. */
short g_ticker_pos = 1;


MSG_INFO g_msg_table[50] = {
    { "More residential zones needed.", 2 },
    { "More commercial zones needed.", 2 },
    { "More industrial zones needed.", 2 },
    { "More roads required.", 2 },
    { "Inadequate rail system.", 2 },
    { "Build a Power Plant.", 4 },
    { "Residents demand a Stadium.", 2 },
    { "Industry requires a Sea Port.", 2 },
    { "Commerce requires an Airport.", 2 },
    { "Pollution very high.", 3 },
    { "Crime very high.", 3 },
    { "Frequent traffic jams reported.", 3 },
    { "Citizens demand a Fire Department.", 3 },
    { "Citizens demand a Police Department.", 3 },
    { "Blackouts reported. Check power map.", 5 },
    { "Citizens upset. The tax rate is too high.", 3 },
    { "Roads deteriorating, due to lack of funds.", 4 },
    { "Fire departments need funding.", 3 },
    { "Police departments need funding.", 3 },
    { "Fire reported !", 6 },
    { "A Monster has been sighted !!", 6 },
    { "Tornado reported !!", 6 },
    { "Major earthquake reported !!!", 7 },
    { "A plane has crashed !", 6 },
    { "Shipwreck reported !", 6 },
    { "A train crashed !", 6 },
    { "A helicopter crashed !", 6 },
    { "Unemployment rate is high.", 3 },
    { "YOUR CITY HAS GONE BROKE!", 5 },
    { "Bulldozing too many trees.", 3 },
    { "Need more parks.", 2 },
    { "Explosion detected !", 6 },
    { "Insufficient funds to build that.", 9 },
    { "Area must be bulldozed first.", 9 },
    { "Population has reached 2,000.", 5 },
    { "Population has reached 10,000.", 5 },
    { "Population has reached 50,000.", 5 },
    { "Population has reached 100,000.", 5 },
    { "Population has reached 500,000.", 5 },
    { "Brownouts, build another Power Plant.", 5 },
    { "Heavy Traffic reported.", 8 },
    { "Flooding reported !!", 6 },
    { "A Nuclear Meltdown has occurred !!!", 6 },
    { "Cannot build that on water.", 9 },
    { "Cannot build that here.", 9 },
    { "Cannot bulldoze here.", 8 },
    { "", 8 },
    { "", 8 },
    { "", 8 },
    { (char *)0, 0 }
};

/* MESSAGES' own .bss, 0x72f30..0x72f7a.  It is one run in the shipped binary, so the whole
   of it is declared here in address order - the notice queue and the three timers were
   statics inside messa_sen(), which put them ahead of these six. */
static short g_ticker_len;	/* 0x00072f30 */
static char * g_text_ptr_ticker;	/* 0x00072f32 */
static MSG g_cur2_notice;	/* 0x00072f36 */
static MSG g_prev_notice_code;	/* 0x00072f38 */
static MSG g_cur_notice_code;	/* 0x00072f3a */
static long g_time_notice;	/* 0x00072f3c */
static short g_notice_queue[20];	/* 0x00072f40 */
static short g_queue_len_notice;	/* 0x00072f68 */
static short g_notice_x;	/* 0x00072f6a */
static short g_y_notice;	/* 0x00072f6c */
static long g_ticker_timer;	/* 0x00072f6e */
static long g_notice_redraw_timer;	/* 0x00072f72 */
static long g_disaster_notice_timer;	/* 0x00072f76 */

void show_notice(msg_code)
register MSG msg_code;                   /* d3 */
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

    register MSG_TREE_ENTRY *rsc;        /* a3 */

    for (rsc = g_msg_tree_table; rsc->code != MSG_NONE; rsc++)
        if (msg_code == rsc->code) {
            run_window_dialog(get_tree(rsc->tree), 30, &g_dialog_grow_rect, 7);
            break;
        }
    if (msg_code == MSG_NOTICE_IMPEACHMENT)
        g_return_to_title = YES;
}

/* True once more than `interval` VBL ticks have elapsed since *last_tick (which it then
   resets) - a periodic rate limiter on the frame counter. */
void flush_pending_message()
{
    /* Nested: one exit at the end, and the yield takes a long. */
    if (g_message != MSG_NONE) {
        if (task_current_task_index() == g_main_task_id) {
            messa_sen();
        } else {
            while (g_message != MSG_NONE && sim_reinit_request == SIM_NONE)
                task_yield(2L);
        }
    }
}

/* Pop the modal notice dialog whose RSC tree matches this notice code (impeachment ends
   the game back to the title). */
void messa_sen()
{

    register short *queue = g_notice_queue;
    register char *dst = g_mes2_text;
    register char *src;
    register int i, j, prio = 0, top = get_top_window(), msg;
    short dup;
    short spare;                                      /* second frame slot in the original */

    /* --- scroll the status ticker one character every 3 ticks --- */
    if (timer_expired(&g_ticker_timer, 3) != NO && g_window_table[0].is_open != NO &&
        g_ticker_pos <= g_ticker_len) {
        j = (g_window_table[0].work.g_w - 0x38) >> 3;    /* ticker width in chars */
        if (g_ticker_pos < -j)
            g_ticker_pos = 1 - j;
        if (g_ticker_pos < 0) {           /* scrolling in from the right: pad spaces */
            src = g_text_ptr_ticker;
            i = g_ticker_pos + 1;
            while (i < 0) { *dst++ = ' '; i++; j--; }
            while (i < j) { *dst++ = *src++; i++; }
            *dst = '\0';
        } else {
            strcpy(dst, g_text_ptr_ticker + g_ticker_pos);
        }
        g_ticker_pos++;
        if (top == WIN_EDIT) {
            obj_draw1(main_window_tree, 0x14);
        } else {
            if (timer_expired(&g_notice_redraw_timer, 3) != NO)
                draw_window_object(0, 0x14);
        }
    }

    /* --- dispatch the pending message --- */
    if (g_message != MSG_NONE) {
        msg = g_message;
        if (msg < 0) {                                /* negative code = a modal notice */
            if (g_window_table[WIN_BUDGET].is_open != NO)
                return;                               /* budget dialog up: try again next frame */
            if (msg >= -12 && msg <= -10) {           /* pollution/crime/traffic: throttle ~5s */
                if (timer_expired(&g_disaster_notice_timer, 300) != NO) {
                    g_cur2_notice = -msg;
                    bring_win_to_top(1);
                    show_notice(msg);
                }
            } else {
                if (msg > -100) {                     /* has a map location */
                    g_cur2_notice = -msg;
                    bring_win_to_top(1);
                }
                show_notice(msg);
            }
            g_message = MSG_NONE;
            return;
        }

        /* positive code = ticker advice: insert into the priority-ordered notice queue */
        g_message = MSG_NONE;
        prio = g_msg_table[msg - 1].priority;
        dup = 0;
        if (prio < 6 || prio > 8)                     /* de-dupe non-located notices */
            for (i = 0; i < g_queue_len_notice; i++)
                if (queue[i] == msg) dup = 1;
        if (dup == 0) {
            for (i = 0; i < g_queue_len_notice; i++)
                if (prio > g_msg_table[queue[i] - 1].priority) break;
            if (i != 20) {                            /* not past the end of the queue */
                if (g_queue_len_notice != 20)
                    g_queue_len_notice++;
                for (j = g_queue_len_notice - 1; j > i; j--)
                    queue[j] = queue[j - 1];
                queue[j] = msg;
            }
        }
    }

    /* --- promote the next queued notice (unless one is already showing) --- */
    if (g_cur2_notice == MSG_NONE || prio > 5) {
        if (g_queue_len_notice != 0) {
            g_queue_len_notice--;
            g_cur2_notice = queue[0];
            for (i = 0; i < g_queue_len_notice; i++)
                queue[i] = queue[i + 1];
            if (g_msg_table[g_cur2_notice].priority > 5) {
                bring_win_to_top(1);
                return;
            }
        } else {
            g_cur2_notice = MSG_NONE;
        }
    }
    notice_window_refresh();
}

/* ---------------------------------------------------- the per-frame dispatcher */

/* Reset the whole message/notice system to empty (new city / load). */
void clear_messages()
{
    g_message = MSG_NONE;
    g_prev_notice_code = MSG_NONE;
    g_time_notice = g_vbl_ticks;
    g_ticker_len = 0;
    g_queue_len_notice = 0;
    g_ticker_pos = 1;
    g_text_ptr_ticker = " ";
    g_cur2_notice = MSG_NONE;
    g_cur_notice_code = MSG_NONE;
    strcpy(g_mes2_text, g_text_ptr_ticker);   /* the pointer just set, not a
                                                 fresh literal */
    obj_set_state(main_window_tree, 0x15, OS_DISABLED);   /* grey out the ticker object */
}

/* -------------------------------------------------- frameless C notice helpers (no LINK) */

/* Flush any pending message now: from the main task run the dispatcher directly, otherwise
   yield until the message has been consumed (or the sim is resetting). */
/* Re-show the previously dismissed notice, if any. */
void restore_message()
{
    if (g_prev_notice_code != MSG_NONE) {
        g_cur2_notice = g_prev_notice_code;
        bring_win_to_top(0);             /* the argument is ignored, but the
                                            original pushes one */
    }
}

/* Periodically re-assert the notice window on top (every ~5s, or whenever no notice shows). */
void notice_window_refresh()
{
    if (timer_expired(&g_time_notice, 300) != NO || g_cur_notice_code == MSG_NONE)
        bring_win_to_top(1);
}

void bring_win_to_top()
{
    short ntype;
    WINDOW_ID top;
    short visible;

    top = get_top_window();
    if (g_cur2_notice == MSG_NONE)
        return;
    if (g_window_table[0].is_open == NO)
        return;

    if (g_cur_notice_code != g_cur2_notice)
        g_prev_notice_code = g_cur_notice_code;
    g_cur_notice_code = g_cur2_notice;
    g_time_notice = g_vbl_ticks;

    ntype = g_msg_table[g_cur2_notice - 1].priority;      /* same entry the text comes from */
    if (ntype == 6 || ntype == 8) {                     /* a located notice: it has a map spot */
        g_notice_x = g_x_message;
        g_y_notice = g_y_message;
        if (g_opt_auto_goto != NO) {
            switch (top) {
            case WIN_EDIT:                              /* auto-goto: scroll straight to it */
                recenter_map_view();
                break;
            case WIN_MAPS:
            case WIN_GRAPHS:
                wind_set(g_window_table[0].handle, WF_TOP, 0, 0, 0, 0);
                recenter_map_view();
                break;
            case WIN_BUDGET:
                obj_clr_state(main_window_tree, 0x15, OS_SELECTED | OS_DISABLED);
                draw_window_object(0, 0x15);
                break;
            }
        } else {                                        /* manual: just light the go-to button */
            obj_clr_state(main_window_tree, 0x15, OS_SELECTED | OS_DISABLED);
            if (top == WIN_EDIT)
                obj_draw1(main_window_tree, 0x15);
            else
                draw_window_object(0, 0x15);
        }
    } else {                                            /* non-located: grey the go-to button */
        obj_set_state(main_window_tree, 0x15, OS_DISABLED);
        if (top == WIN_EDIT)
            obj_draw1(main_window_tree, 0x15);
        else
            draw_window_object(0, 0x15);
    }

    if (g_cur2_notice < 47) {                           /* a scrolling-ticker message */
        g_text_ptr_ticker = g_msg_table[g_cur2_notice - 1].text;
        g_ticker_len = strlen(g_text_ptr_ticker);
        visible = (g_window_table[0].work.g_w - 0x38) >> 3;   /* chars that fit in the ticker */
        if (visible > g_ticker_len) {                   /* fits: show it straight away */
            strcpy(g_mes2_text, g_text_ptr_ticker);
            if (top == WIN_EDIT)
                obj_draw1(main_window_tree, 0x14);
            else
                draw_window_object(0, 0x14);
            g_ticker_len = 0;
            g_ticker_pos = 1;                /* ticker scroll position */
        } else
            g_ticker_pos = 1 - visible;      /* too long: start off the right edge */
    }
    g_cur2_notice = MSG_NONE;
}




void recenter_map_view()
{
    short x;                                         /* -2 */
    short y;                                         /* -4 */
    register short *v;                               /* a3 */

    v = &g_map_cursor;
    x = g_notice_x;
    y = g_y_notice;
    g_notice_x = (v[2] >> 1) + v[0];
    g_y_notice = (v[3] >> 1) + v[1];
    set_map_view_pos(x, y);
}

/* Centre the editor view on tile (x,y). */
void set_map_view_pos(x, y)
int x;
int y;
{
    /* g_map_cursor, g_map_view_y, g_map_view_w and g_map_view_h are
       consecutive; the original reaches all four through one register. */
    register short *v;                               /* a3 */

    v = &g_map_cursor;
    v[0] = x - (v[2] >> 1);                          /* origin = centre - half the span */
    v[1] = y - (v[3] >> 1);
    map_sliders_update(NO);
    draw_window_object(0, 0x13);
}

BOOL timer_expired(last_tick, interval)
long *last_tick;
ushort interval;
{
    if ((ulong)(g_vbl_ticks - *last_tick) > (ulong)interval) {
        *last_tick = g_vbl_ticks;
        return YES;
    }
    return NO;
}
