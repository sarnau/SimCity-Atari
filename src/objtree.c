/*
 * objtree.c - GEM OBJECT-tree helpers  (Track B reconstruction, Phase 5)
 *
 * GEM helpers: object-tree manipulation over the GEMFAST objc_* primitives to poke at dialog/menu
 * resource trees: set/clear/test the ob_state bits, compute an object's absolute
 * rectangle, redraw one object, and walk a tree.  OBJECT is 24 bytes, so the raw
 * decompile's "&tree->ob_state + obj*0x18" is just tree[obj].ob_state.  Sozobon C: int
 * = 16-bit.
 */
#include "../include/simcity.h"


/* The commons this object owns, in the order the shipped binary allocates them.
   Sozobon LD gives a common its address where it is FIRST MENTIONED, and a module
   emits its own commons ahead of every symbol it references - so a definition here,
   in address order, is what puts this run where the original has it.  In data_bss.c
   (the last object) they would have been ordered by whoever referenced them first. */
WINDOW g_window_table[4];
short gl_vdi_handle;
short g_apid;
GRECT g_desk_area;
GRECT g_dialog_grow_rect;

/* OR the given state bits into object `obj`. */
void obj_set_state(tree, obj, statebits)
OBJECT *tree;
short obj;
ushort statebits;
{
    tree[obj].ob_state |= statebits;
}

/* Clear the given state bits on object `obj`. */
void obj_clr_state(tree, obj, statebits)
OBJECT *tree;
short obj;
ushort statebits;
{
    tree[obj].ob_state &= ~statebits;
}

short obj_select(tree, obj)
OBJECT *tree;
short obj;
{
    obj_set_state(tree, obj, OS_SELECTED);
    return 1;                            /* the original emits the moveq */
}

short obj_deselect(tree, obj)
OBJECT *tree;
short obj;
{
    obj_clr_state(tree, obj, OS_SELECTED);
    return 1;                            /* the original emits the moveq */
}

BOOL is_selected_obj(tree, obj)
OBJECT *tree;
short obj;
{
    if (tree[obj].ob_state & OS_SELECTED) return YES;
    return NO;
}

short obj_is_enabled(tree, obj)
OBJECT *tree;
short obj;
{
    if (tree[obj].ob_state & OS_DISABLED) return NO;
    return YES;
}

/* Fill `rect` with object `obj`'s absolute screen rectangle. */
void obj_calc_offset(tree, obj, rect)
register OBJECT *tree;
register GRECT *rect;
short obj;
{
    objc_offset(tree, obj, &rect->g_x, &rect->g_y);
    rect->g_w = tree[obj].ob_width;
    rect->g_h = tree[obj].ob_height;
}

/* Redraw object `depth` (and its children), clipped to the tree root's rectangle. */
void obj_draw1(tree, depth)
OBJECT *tree;
short depth;
{
    GRECT r;

    obj_calc_offset(tree, 0, &r);
    objc_draw(tree, depth, 8, r.g_x, r.g_y, r.g_w, r.g_h);
}

/* Flip the SELECTED bit and redraw the object. */
void obj_toggle_redraw(tree, obj)
register OBJECT *tree;
short obj;
{
    tree[obj].ob_state ^= OS_SELECTED;
    obj_draw1(tree, obj);
}

/* Select `obj` (with redraw) if it isn't already selected. */
void obj_check_selected(tree, obj)
OBJECT *tree;
short obj;
{
    if (!(tree[obj].ob_state & OS_SELECTED))
        obj_toggle_redraw(tree, obj);
}

/* rsrc_gaddr is the standard 3-arg AES form: it returns a status and delivers the
 * address through the pointer argument.  The original inlines it at each of the three
 * call sites below rather than going through a helper. */

/* ---- RSC resource + VDI clip helpers ---- */

/* Deselect `obj` (with redraw) if it is currently selected. */
void check_deselected_obj(tree, obj)
OBJECT *tree;
short obj;
{
    if (tree[obj].ob_state & OS_SELECTED)
        obj_toggle_redraw(tree, obj);
}

short obj_get_next(tree, obj)
register OBJECT *tree;                           /* a3 */
register short obj;                              /* d3 */
{
    register short next;                         /* d4 */

    if (obj == -1)
        return -1;
    next = tree[obj].ob_next;
    if (next != -1)
        while (tree[next].ob_tail != obj) {   /* not obj's parent yet: keep climbing */
            obj = next;
            next = tree[next].ob_next;
        }
    return next;
}

short menu_enable_item(item)
MENU_ITEM item;  { obj_clr_state(g_menu_tree, item, OS_DISABLED); return 1; }
short menu_disable_item(item)
MENU_ITEM item; { obj_set_state(g_menu_tree, item, OS_DISABLED); return 1; }

/* Walk the tree from `startob` down to `depth`, calling callback(tree, obj) on each
   object in GEM's ob_head/ob_next/ob_tail order; a callback returning 0 prunes that
   subtree.  Used to draw or reset a whole dialog tree. */
void draw_tree_obj(tree, startob, depth, callback)
register OBJECT *tree;
register short startob;
register short depth;
short (*callback)();
{
    register short last;

    /* No separate "cur": the original walks startob itself and saves the node
       it is leaving into last at the top of each arm, before overwriting it. */
    last = startob;
    while (startob != depth && startob != -1) {
        if (tree[startob].ob_tail != last) {
            last = startob;
            /* One store, and the test reads the value the ternary just produced. */
            startob = ((*callback)(tree, startob) != 0)
                        ? tree[startob].ob_head  /* descend into the children */
                        : -1;                    /* pruned: skip the subtree */
            if (startob == -1)                   /* leaf or pruned: advance to sibling */
                startob = tree[last].ob_next;
        } else {                                 /* came back up from the last child */
            last = startob;
            startob = tree[startob].ob_next;
        }
    }
}

short run_centered_dialog(tree, start_obj, rect, flags)
OBJECT *tree;
short start_obj;
register GRECT *rect;                            /* a3 */
ushort flags;
{
    static short g_dialog_x;
    static short g_dialog_y;
    static short g_dialog_w;
    static short g_dialog_h;
    static short g_dialog_do_result;

    /* The five statics are consecutive, and both rectangles are handed to
       form_dial two shorts at a time as longs. */
    register long *dlg;                          /* a4 */

    dlg = (long *)&g_dialog_x;
    g_dialog_do_result = 0;

    if (flags & 1) {
        form_center(tree, &g_dialog_x, &g_dialog_y, &g_dialog_w, &g_dialog_h);
        form_dial(FMD_START, ((long *)rect)[0], ((long *)rect)[1], dlg[0], dlg[1]);
        form_dial(FMD_GROW,  ((long *)rect)[0], ((long *)rect)[1], dlg[0], dlg[1]);
        objc_draw(tree, 0, 8, dlg[0], dlg[1]);
    }
    if (flags & 2)
        g_dialog_do_result = form_do(tree, start_obj) & 0x7fff;
    if (flags & 4) {
        form_dial(FMD_SHRINK, ((long *)rect)[0], ((long *)rect)[1], dlg[0], dlg[1]);
        form_dial(FMD_FINISH, ((long *)rect)[0], ((long *)rect)[1], dlg[0], dlg[1]);
    }
    return g_dialog_do_result;
}

void xywh_to_corners(xywh, corners)
register GRECT *xywh;
register short *corners;                          /* walked, not indexed */
{
    *(long *)corners = *(long *)xywh;             /* x and y in one move */
    corners += 2;
    *corners++ = xywh->g_x + xywh->g_w - 1;       /* x2 = right edge  */
    *corners   = xywh->g_y + xywh->g_h - 1;       /* y2 = bottom edge */
}

/* Convert an x/y/w/h GRECT to VDI corner coordinates: x1,y1 stay put while the w and h slots
   are overwritten with the inclusive x2,y2 (x+w-1, y+h-1).  Used to feed vs_clip / v_pline. */
/* Set the VDI clip rectangle from an x/y/w/h GRECT (converted to corner coords first). */
void set_clip(clip_flag, rect_xywh)
short clip_flag;
GRECT *rect_xywh;
{
    GRECT corners;

    xywh_to_corners(rect_xywh, &corners);
    vs_clip(gl_vdi_handle, clip_flag, &corners);
}

/* The free string `id` from the RSC (the address is a pointer to the string pointer). */
char *rsc_string_get(id)
RSC_STRING id;
{
    void *addr;                                  /* -4 */

    rsrc_gaddr(R_FRSTR, id, &addr);
    return *(char **)addr;
}

/* ---- tree navigation, radio groups, rectangle clipping ---- */

/* GEM ob_get_next: the object following `obj` in draw order - its ob_next sibling,
   or (walking up the ob_next chain) the parent whose ob_tail is `obj`.  -1 at the root. */
/* The text buffer (TEDINFO.te_ptext) behind object `obj`'s ob_spec. */
void *get_spec_obj(tree, obj)
OBJECT *tree;
short obj;
{
    void *spec;                                  /* -4 */

    spec = tree[obj].ob_spec;
    return *(void **)spec;
}

/* The OBJECT tree for RSC tree index `tree`. */
OBJECT *get_tree(tree)
RSC_TREE tree;
{
    void *addr;                                  /* -4 */

    rsrc_gaddr(R_TREE, tree, &addr);
    return (OBJECT *)addr;
}

/* Radio behaviour: within `obj`'s parent, deselect every sibling except `obj`, then
   make sure `obj` itself is selected. */

/* GEM rc_intersect: clip rectangle `r2` in place to its overlap with `r1`; YES if they
   overlap (r2 = the intersection), NO if disjoint. */
/* The free image `id` from the RSC (the address is a pointer to the image pointer). */
void *get_rsc_image(id)
RSC_IMAGE id;
{
    void *addr;                                  /* -4 */

    rsrc_gaddr(R_FRIMG, id, &addr);
    return *(void **)addr;
}


/* Post a WM_REDRAW for one object's rectangle (used to refresh a single control). */
void draw_window_object(win, obj)
int win;
short obj;
{
    register WINDOW *w = &g_window_table[win];
    AES_MSG message;

    if (w->is_open != 0) {
        obj_calc_offset(w->tree, obj, &message.rect);
        message.msg_type = WM_REDRAW;
        message.sender_apid = g_apid;
        message.extra_len = 0;
        message.handle = w->handle;
        appl_write(g_apid, 0x10, &message);
    }
}
