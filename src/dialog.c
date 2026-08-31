/*
 * dialog.c - Modal dialog helpers  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The pieces
 * SimCity's own dialog code uses to run an RSC form: the centred open/interact/close
 * runner, per-object interaction, and dialog key handling.  AES via the GEMFAST wrappers
 * (form_center/form_dial/form_do/objc_*).  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Run an RSC dialog `tree`, growing from `rect`.  flags: 1 = open (centre + grow + draw),
   2 = interact (form_do), 4 = close (shrink).  Returns the exited object. */
short run_centered_dialog(tree, start_obj, rect, flags)
register GRECT *rect;
register OBJECT *tree;
short start_obj;
ushort flags;
{
    static short g_dialog_x;
    static short g_dialog_y;
    static short g_dialog_w;
    static short g_dialog_h;
    static short g_dialog_do_result;

    g_dialog_do_result = 0;

    if (flags & 1) {
        form_center(tree, &g_dialog_x, &g_dialog_y, &g_dialog_w, &g_dialog_h);
        form_dial(FMD_START, rect->g_x, rect->g_y, rect->g_w, rect->g_h,
                  g_dialog_x, g_dialog_y, g_dialog_w, g_dialog_h);
        form_dial(FMD_GROW, rect->g_x, rect->g_y, rect->g_w, rect->g_h,
                  g_dialog_x, g_dialog_y, g_dialog_w, g_dialog_h);
        objc_draw(tree, 0, 8, g_dialog_x, g_dialog_y, g_dialog_w, g_dialog_h);
    }
    if (flags & 2)
        g_dialog_do_result = form_do(tree, start_obj) & 0x7fff;
    if (flags & 4) {
        form_dial(FMD_SHRINK, rect->g_x, rect->g_y, rect->g_w, rect->g_h,
                  g_dialog_x, g_dialog_y, g_dialog_w, g_dialog_h);
        form_dial(FMD_FINISH, rect->g_x, rect->g_y, rect->g_w, rect->g_h,
                  g_dialog_x, g_dialog_y, g_dialog_w, g_dialog_h);
    }
    return g_dialog_do_result;
}

/* Press object `start_obj` and wait: YES if the button is released with the pointer still
   inside it (a completed click), NO if the pointer leaves its rectangle first (cancel, with
   the object popped back up).  Yields to the sim on each timer tick so the city keeps running
   under the dialog. */
BOOL wait_event(form, start_obj)
OBJECT *form;
short start_obj;
{
    short    msg[8];
    EVNT_MASK ev;
    GRECT    rect;

    obj_calc_offset(form, start_obj, &rect);
    obj_toggle_redraw(form, start_obj);              /* push the button down */
    for (;;) {
        ev = evnt_multi(MU_TIMER | MU_M1 | MU_BUTTON, 1, 1, 0,
                        1, rect.g_x, rect.g_y, rect.g_w, rect.g_h,   /* M1: leaving `rect` */
                        0, 0, 0, 0, 0,
                        msg, 0, 0,
                        &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                        &g_ev_kstate, &g_ev_key, &g_ev_clicks, msg);
        if (ev & MU_M1) {                            /* pointer left the button: cancel */
            obj_toggle_redraw(form, start_obj);      /* pop it back up */
            return NO;
        }
        if (ev & MU_BUTTON)                          /* released inside: a real click */
            return YES;
        task_yield(0);
    }
}

/* Process an interaction with form object *obj; returns YES if it should exit the dialog.
   Disabled or non-interactive objects reset *obj to the root and return NO. */
BOOL form_object_handle(tree, obj)
int *obj;
OBJECT *tree;
{
    ushort flags = tree[*obj].ob_flags;

    if ((tree[*obj].ob_state & OS_DISABLED) != 0 ||
        (flags & (OF_SELECTABLE | OF_EXIT | OF_TOUCHEXIT)) == 0) {
        *obj = 0;
        return NO;
    }

    if (flags & OF_SELECTABLE) {
        if (!(flags & OF_RBUTTON)) {
            if (!(flags & OF_TOUCHEXIT)) {
                if (wait_event(tree, *obj) == NO) {     /* button: wait for release inside */
                    *obj = 0;
                    return NO;
                }
            } else {
                obj_toggle_redraw(tree, *obj);          /* touch-exit: flip its state */
            }
        } else {
            find_selected_radio(tree, *obj);            /* radio: select within the group */
        }
    }
    return (flags & (OF_EXIT | OF_TOUCHEXIT)) ? YES : NO;
}

/* Handle a keypress in a dialog: Enter triggers the default button; '0'..'3' pick a speed
   in the speed dialog.  Returns 1 (with the object in *out_obj) if the key was consumed. */
short dialo_key_han(tree, out_obj)
OBJECT *tree;
short *out_obj;
{
    static short g_default_dialog_obj;

    uint key = g_ev_key & 0xff;

    if (key == 0xd) {                                    /* Enter -> the DEFAULT object */
        g_default_dialog_obj = -1;
        draw_tree_obj(tree, 0, -1, obj_is_visible);      /* locates the default object */
        if (g_default_dialog_obj != -1) {
            obj_check_selected(tree, g_default_dialog_obj);
            *out_obj = g_default_dialog_obj;
            return 1;
        }
    } else if ((key == '0' || key == '1' || key == '2' || key == '3') &&
               tree == get_tree(TREE_SELECT_SPEED)) {
        *out_obj = 0x36 - (g_ev_key & 0x7f);             /* '0'..'3' -> objects 6..3 */
        find_selected_radio(tree, *out_obj);
        return 1;
    }
    return 0;
}

/* Drive a modal dialog in the shared dialog window (WIN_BUDGET slot).  phase bits:
   1 = open, 2 = run the event loop, 4 = close.  The loop auto-closes after timeout_sec
   seconds of inactivity, and objects with a non-zero ob_type high byte auto-advance via
   event2_wait.  Returns the selected object.  Used by budget/evaluation/zone-query/legend/
   power-plant/notice/copy-protection dialogs. */
short run_window_dialog(tree, timeout_sec, arg3, phase)
register OBJECT *tree;
short timeout_sec;
void *arg3;
ushort phase;
{
    register WINDOW *w = &g_window_table[WIN_BUDGET];
    register long  timeout = (long)timeout_sec * (g_is_pal ? 50 : 60);   /* seconds -> VBL ticks */
    short obj = 0;

    if (phase & 1) {                                     /* open */
        w->tree = tree;
        form_center(tree, &w->rect.g_x, &w->rect.g_y, &w->rect.g_w, &w->rect.g_h);
        open_window(WIN_BUDGET, arg3);
        objc_draw(tree, 0, 8, w->rect.g_x, w->rect.g_y, w->rect.g_w, w->rect.g_h);
        wind_update(BEG_MCTRL);
    }

    if (phase & 2) {                                     /* run */
        short msg_buf[8];
        for (;;) {
            long start = g_vbl_ticks;
            uint type;
            while ((ulong)(g_vbl_ticks - start) < (ulong)timeout) {
                EVNT_MASK ev;
                obj = 0;
                ev = evnt_multi(MU_TIMER | MU_BUTTON | MU_KEYBD, 1, 1, 1,
                                0, 0, 0, 0, 0, 0, 0, 0, 0, 0, msg_buf, 0, 0,
                                &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                                &g_ev_kstate, &g_ev_key, &g_ev_clicks, msg_buf);
                if (ev & MU_KEYBD) {
                    if (dialo_key_han(tree, &obj) != 0) break;
                    start = g_vbl_ticks;
                }
                if (ev & MU_BUTTON) {
                    obj = objc_find(tree, 0, 8, g_ev_mouse_x, g_mouse_y_ev);
                    if (obj != -1 && form_object_handle(tree, &obj) != NO) break;
                    start = g_vbl_ticks;
                }
                task_yield(0);
            }
            type = tree[obj].ob_type;
            if ((type & 0xff00) == 0) break;             /* no auto-advance: done */
            event2_wait(tree, obj, type >> 8);
        }
    }

    if (phase & 4) {                                     /* close */
        wind_update(END_MCTRL);
        close_window(WIN_BUDGET, arg3);
        obj_deselect(tree, obj);
        all_windows_redraw();
    }
    return obj;
}
