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
short run_centered_dialog(OBJECT *tree, short start_obj, GRECT *rect, ushort flags)
{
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

/* Process an interaction with form object *obj; returns YES if it should exit the dialog.
   Disabled or non-interactive objects reset *obj to the root and return NO. */
BOOL handle_form_object(OBJECT *tree, int *obj)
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
short handle_dialog_key(OBJECT *tree, short *out_obj)
{
    uint key = g_ev_key & 0xff;

    if (key == 0xd) {                                    /* Enter -> the DEFAULT object */
        g_default_dialog_obj = -1;
        obj_draw_tree(tree, 0, -1, obj_is_visible);      /* locates the default object */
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
