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

/* Press object `start_obj` and wait: YES if the button is released with the pointer still
   inside it (a completed click), NO if the pointer leaves its rectangle first (cancel, with
   the object popped back up).  Yields to the sim on each timer tick so the city keeps running
   under the dialog. */
/* Shared with handle_dialog_key: obj_is_visible records the last selectable, enabled object
   it walks past, which is how the Enter key finds the dialog's default button. */
static short g_default_dialog_obj;

/* draw_tree_obj() callback: stop descending at a hidden branch, and remember any object that
   could take the keyboard focus.  Returns 0 to prune the walk, 1 to continue. */
short obj_is_visible(tree, obj)
OBJECT *tree;
short obj;
{
    register OBJECT *o = &tree[obj];

    if (o->ob_flags & OF_HIDETREE)
        return 0;
    if ((o->ob_flags & OF_SELECTABLE) && !(o->ob_state & OS_DISABLED))
        g_default_dialog_obj = obj;
    return 1;
}

void find_selected_radio(tree, obj)
register OBJECT *tree;
short obj;
{
    register short parent = obj_get_next(tree, obj);
    register short cur;

    for (cur = tree[parent].ob_head; cur != parent; cur = tree[cur].ob_next)
        if (cur != obj)
            check_deselected_obj(tree, cur);
    obj_check_selected(tree, obj);
}

/* Drive a modal dialog in the shared dialog window (WIN_BUDGET slot).  phase bits:
   1 = open, 2 = run the event loop, 4 = close.  The loop auto-closes after timeout_sec
   seconds of inactivity, and objects with a non-zero ob_type high byte auto-advance via
   event2_wait.  Returns the selected object.  Used by budget/evaluation/zone-query/legend/
   power-plant/notice/copy-protection dialogs. */
short dialo_key_han(tree, out_obj)
OBJECT *tree;
short *out_obj;
{

    /* No local for the key: the original re-reads g_ev_key for the second
       test, and dispatches on the masked value with a switch. */
    switch (g_ev_key & 0xff) {
    case 0xd:                                            /* Enter -> the DEFAULT object */
        g_default_dialog_obj = -1;
        draw_tree_obj(tree, 0, -1, obj_is_visible);      /* locates the default object */
        if (g_default_dialog_obj != -1) {
            obj_check_selected(tree, g_default_dialog_obj);
            *out_obj = g_default_dialog_obj;
            return 1;
        }
        break;
    case '0': case '1': case '2': case '3':
        if (tree == get_tree(TREE_SELECT_SPEED)) {
            *out_obj = 0x36 - (g_ev_key & 0x7f);         /* '0'..'3' -> objects 6..3 */
            find_selected_radio(tree, *out_obj);
            return 1;
        }
        break;
    }
    return 0;
}

/* Process an interaction with form object *obj; returns YES if it should exit the dialog.
   Disabled or non-interactive objects reset *obj to the root and return NO. */
BOOL wait_event(form, start_obj)
register OBJECT *form;
register short start_obj;
{
    GRECT    rect;
    EVNT_MASK ev;
    short    msg[8];

    obj_calc_offset(form, start_obj, &rect);
    obj_toggle_redraw(form, start_obj);              /* push the button down */
    for (;;) {
        ev = evnt_multi(MU_TIMER | MU_M1 | MU_BUTTON, 1, 1, 0,
                        1, rect.g_x, rect.g_y, rect.g_w, rect.g_h,   /* M1: leaving `rect` */
                        0, 0, 0, 0, 0,
                        msg, 0, 0,
                        &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                        &g_ev_kstate, &g_ev_key, &g_ev_clicks);
        if (ev & MU_M1) {                            /* pointer left the button: cancel */
            obj_toggle_redraw(form, start_obj);      /* pop it back up */
            return NO;
        }
        if (ev & MU_BUTTON)                          /* released inside: a real click */
            return YES;
        task_yield(0);
    }
}

/* Handle a keypress in a dialog: Enter triggers the default button; '0'..'3' pick a speed
   in the speed dialog.  Returns 1 (with the object in *out_obj) if the key was consumed. */
BOOL form_object_handle(tree, obj)
OBJECT *tree;
int *obj;
{
    register OBJECT *ob;                 /* a3 - the object, resolved once */
    register ushort flags;               /* d3 */
    register ushort state;               /* d4 */

    ob = &tree[*obj];
    flags = ob->ob_flags;
    state = ob->ob_state;

    if ((state & OS_DISABLED) ||                     /* truth test: the and sets the flags */
        (flags & (OF_SELECTABLE | OF_EXIT | OF_TOUCHEXIT)) == 0) {
        *obj = 0;
        return NO;
    }

    if (flags & OF_SELECTABLE) {
        if (flags & OF_RBUTTON) {
            find_selected_radio(tree, *obj);            /* radio: select within the group */
        } else if (flags & OF_TOUCHEXIT) {
            obj_toggle_redraw(tree, *obj);              /* touch-exit: flip its state */
        } else if (wait_event(tree, *obj) == NO) {      /* button: wait for release inside */
            *obj = 0;
            return NO;
        }
    }
    if (flags & (OF_EXIT | OF_TOUCHEXIT))
        return YES;
    return NO;
}


short run_window_dialog(tree, timeout_sec, arg3, phase)
register OBJECT *tree;
short timeout_sec;
void *arg3;
ushort phase;
{
    long  timeout;
    long  start;
    EVNT_MASK ev;
    short msg_buf[8];
    short obj;
    short type;
    register WINDOW *w;

    w = &g_window_table[WIN_BUDGET];
    timeout = (long)timeout_sec * (g_is_pal ? 50L : 60L); /* seconds -> VBL ticks */

    if (phase & 1) {                                     /* open */
        w->tree = tree;
        form_center(tree, &w->rect.g_x, &w->rect.g_y, &w->rect.g_w, &w->rect.g_h);
        open_window(WIN_BUDGET, arg3);
        objc_draw(tree, 0, 8, w->rect.g_x, w->rect.g_y, w->rect.g_w, w->rect.g_h);
        wind_update(BEG_MCTRL);
    }

    if (phase & 2) {                                     /* run */
        for (;;) {
            start = g_vbl_ticks;
            while ((ulong)(g_vbl_ticks - start) < (ulong)timeout) {
                obj = 0;
                ev = evnt_multi(MU_TIMER | MU_BUTTON | MU_KEYBD, 1, 1, 1,
                                0, 0, 0, 0, 0, 0, 0, 0, 0, 0, msg_buf, 0, 0,
                                &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                                &g_ev_kstate, &g_ev_key, &g_ev_clicks);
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
            if (type & 0xff00)                           /* auto-advance to the next field */
                event2_wait(tree, obj, ((uint)type >> 8) & 0xff);
            else
                break;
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