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
static ushort statebits;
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

void obj_select(tree, obj)
OBJECT *tree;
short obj;
{
    obj_set_state(tree, obj, OS_SELECTED);
}

void obj_deselect(tree, obj)
OBJECT *tree;
short obj;
{
    obj_clr_state(tree, obj, OS_SELECTED);
}

BOOL obj_is_selected(tree, obj)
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
OBJECT *tree;
short obj;
GRECT *rect;
{
    objc_offset(tree, obj, &rect->g_x, &rect->g_y);
    rect->g_w = tree[obj].ob_width;
    rect->g_h = tree[obj].ob_height;
}

/* Redraw object `depth` (and its children), clipped to the tree root's rectangle. */
void obj_draw1(tree, depth)
OBJECT *tree;
static short depth;
{
    GRECT r;

    obj_calc_offset(tree, 0, &r);
    objc_draw(tree, depth, 8, r.g_x, r.g_y, r.g_w, r.g_h);
}

/* The text buffer (TEDINFO.te_ptext) behind object `obj`'s ob_spec. */
void *obj_get_spec(tree, obj)
OBJECT *tree;
short obj;
{
    return *(void **)tree[obj].ob_spec;
}

/* Flip the SELECTED bit and redraw the object. */
void obj_toggle_redraw(tree, obj)
OBJECT *tree;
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
    if ((tree[obj].ob_state & OS_SELECTED) == 0)
        obj_toggle_redraw(tree, obj);
}

/* Walk the tree from `startob` down to `depth`, calling callback(tree, obj) on each
   object in GEM's ob_head/ob_next/ob_tail order; a callback returning 0 prunes that
   subtree.  Used to draw or reset a whole dialog tree. */
void obj_draw_tree(tree, startob, depth, callback)
OBJECT *tree;
static short startob;
short depth;
short (*callback)();
{
    short last = startob;
    short cur;

    while ((cur = startob) != depth && cur != -1) {
        if (tree[cur].ob_tail == last) {         /* came back up from the last child */
            startob = tree[cur].ob_next;
        } else {
            if ((*callback)(tree, cur) == 0)     /* pruned: skip the subtree */
                startob = -1;
            else
                startob = tree[cur].ob_head;     /* descend into the children */
            if (startob == -1)                   /* leaf or pruned: advance to sibling */
                startob = tree[cur].ob_next;
        }
        last = cur;
    }
}

/* ---- RSC resource + VDI clip helpers ---- */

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

/* The OBJECT tree for RSC tree index `tree`. */
OBJECT *get_tree(tree)
RSC_TREE tree;
{
    return (OBJECT *)rsrc_addr(R_TREE, tree);
}

/* The free string `id` from the RSC (the address is a pointer to the string pointer). */
char *get_rsc_string(id)
RSC_STRING id;
{
    return *(char **)rsrc_addr(R_FRSTR, id);
}

/* The free image `id` from the RSC (the address is a pointer to the image pointer). */
void *get_rsc_image(id)
RSC_IMAGE id;
{
    return *(void **)rsrc_addr(R_FRIMG, id);
}

/* Convert an x/y/w/h GRECT to VDI corner coordinates: x1,y1 stay put while the w and h slots
   are overwritten with the inclusive x2,y2 (x+w-1, y+h-1).  Used to feed vs_clip / v_pline. */
void xywh_to_corners(xywh, corners)
GRECT *xywh;
static GRECT *corners;
{
    corners->g_x = xywh->g_x;
    corners->g_y = xywh->g_y;
    corners->g_w = xywh->g_x + xywh->g_w - 1;     /* x2 = right edge  */
    corners->g_h = xywh->g_y + xywh->g_h - 1;     /* y2 = bottom edge */
}

/* Set the VDI clip rectangle from an x/y/w/h GRECT (converted to corner coords first). */
void set_clip(clip_flag, rect_xywh)
static short clip_flag;
static GRECT *rect_xywh;
{
    GRECT corners;

    xywh_to_corners(rect_xywh, &corners);
    vs_clip(gl_vdi_handle, clip_flag, &corners);
}

/* ---- tree navigation, radio groups, rectangle clipping ---- */

/* GEM ob_get_next: the object following `obj` in draw order - its ob_next sibling,
   or (walking up the ob_next chain) the parent whose ob_tail is `obj`.  -1 at the root. */
short obj_get_next(tree, obj)
OBJECT *tree;
short obj;
{
    short next;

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

/* Deselect `obj` (with redraw) if it is currently selected. */
void obj_check_deselected(tree, obj)
OBJECT *tree;
short obj;
{
    if (tree[obj].ob_state & OS_SELECTED)
        obj_toggle_redraw(tree, obj);
}

/* Radio behaviour: within `obj`'s parent, deselect every sibling except `obj`, then
   make sure `obj` itself is selected. */
void find_selected_radio(tree, obj)
OBJECT *tree;
short obj;
{
    short parent = obj_get_next(tree, obj);
    short cur;

    for (cur = tree[parent].ob_head; cur != parent; cur = tree[cur].ob_next)
        if (cur != obj)
            obj_check_deselected(tree, cur);
    obj_check_selected(tree, obj);
}

/* GEM rc_intersect: clip rectangle `r2` in place to its overlap with `r1`; YES if they
   overlap (r2 = the intersection), NO if disjoint. */
BOOL rc_intersect(r1, r2)
static GRECT *r1;
static GRECT *r2;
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
