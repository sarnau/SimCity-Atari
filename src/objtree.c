/*
 * objtree.c - GEM OBJECT-tree helpers  (Track B reconstruction, Phase 5)
 *
 * Thin helpers the app layers over the GEMFAST objc_* primitives to poke at dialog/menu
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
short depth;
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
short startob;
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
