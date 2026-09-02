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
    return (tree[obj].ob_state & OS_SELECTED) != 0;
}

short obj_is_enabled(tree, obj)
OBJECT *tree;
short obj;
{
    return (tree[obj].ob_state & OS_DISABLED) == 0;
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

/* The original's AES binding for rsrc_gaddr RETURNED the resource address; the GEMFAST binding
 * we link in the runnable build is the standard 3-arg AES form `rsrc_gaddr(type, index, &addr)`
 * that returns a status and delivers the address through the pointer arg (see GEMFAST's own
 * MEMFIND.C: `rsrc_gaddr(R_TREE, MAINTREE, &maintree)`).  Called the original 2-arg way it would
 * hand back the status (1) instead of the address - which sent create_window() a bogus tree=1 and
 * address-error'd it under Hatari.  This shim adapts GEMFAST to the address-returning convention
 * the rest of the reconstruction expects. */
static void *rsrc_addr(type, index)
short type;
short index;
{
    void *addr;
    rsrc_gaddr(type, index, &addr);
    return addr;
}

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
register OBJECT *tree;
short obj;
{
    register short next;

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
            if ((*callback)(tree, startob) != 0)
                startob = tree[startob].ob_head; /* descend into the children */
            else
                startob = -1;                    /* pruned: skip the subtree */
            if (startob == -1)                   /* leaf or pruned: advance to sibling */
                startob = tree[last].ob_next;
        } else {                                 /* came back up from the last child */
            last = startob;
            startob = tree[startob].ob_next;
        }
    }
}

short run_centered_dialog(tree, start_obj, rect, flags)
register GRECT *rect;
register OBJECT *tree;
short start_obj;
register ushort flags;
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

void xywh_to_corners(xywh, corners)
register GRECT *xywh;
register GRECT *corners;
{
    corners->g_x = xywh->g_x;
    corners->g_y = xywh->g_y;
    corners->g_w = xywh->g_x + xywh->g_w - 1;     /* x2 = right edge  */
    corners->g_h = xywh->g_y + xywh->g_h - 1;     /* y2 = bottom edge */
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
    return *(char **)rsrc_addr(R_FRSTR, id);
}

/* ---- tree navigation, radio groups, rectangle clipping ---- */

/* GEM ob_get_next: the object following `obj` in draw order - its ob_next sibling,
   or (walking up the ob_next chain) the parent whose ob_tail is `obj`.  -1 at the root. */
/* The text buffer (TEDINFO.te_ptext) behind object `obj`'s ob_spec. */
void *get_spec_obj(tree, obj)
OBJECT *tree;
short obj;
{
    return *(void **)tree[obj].ob_spec;
}

/* The OBJECT tree for RSC tree index `tree`. */
OBJECT *get_tree(tree)
RSC_TREE tree;
{
    return (OBJECT *)rsrc_addr(R_TREE, tree);
}

/* Radio behaviour: within `obj`'s parent, deselect every sibling except `obj`, then
   make sure `obj` itself is selected. */

/* GEM rc_intersect: clip rectangle `r2` in place to its overlap with `r1`; YES if they
   overlap (r2 = the intersection), NO if disjoint. */
/* The free image `id` from the RSC (the address is a pointer to the image pointer). */
void *get_rsc_image(id)
RSC_IMAGE id;
{
    return *(void **)rsrc_addr(R_FRIMG, id);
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
        message.sender_apid = gl_apid;
        message.extra_len = 0;
        message.handle = w->handle;
        appl_write(gl_apid, 0x10, &message);
    }
}

BOOL rc_intersect(r1, r2)
GRECT *r1;
GRECT *r2;
{
    short l, r, t, b;

    l = (r2->g_x > r1->g_x) ? r2->g_x : r1->g_x;                    /* rightmost left edge  */
    r = (r1->g_x + r1->g_w < r2->g_x + r2->g_w)                     /* leftmost right edge  */
        ? r1->g_x + r1->g_w : r2->g_x + r2->g_w;
    r2->g_x = l;
    if (l >= r)
        return NO;
    r2->g_w = r - l;

    t = (r2->g_y > r1->g_y) ? r2->g_y : r1->g_y;                    /* lowest top edge      */
    b = (r1->g_y + r1->g_h < r2->g_y + r2->g_h)                     /* highest bottom edge  */
        ? r1->g_y + r1->g_h : r2->g_y + r2->g_h;
    r2->g_y = t;
    if (t >= b)
        return NO;
    r2->g_h = b - t;
    return YES;
}
