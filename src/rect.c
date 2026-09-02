/*
 * rect.c - GRECT intersection  (Phase 4)
 *
 * rc_intersect sits at 0x319e6 in the original, among the runtime library (rect_equal,
 * strcpy, memset, the RNG core) and nowhere near objtree's own run at 0x303c6 - so it
 * belongs to a support unit we have otherwise not reconstructed, not to objtree.c.
 * Its sibling rect_equal @0x31a44 is still unreconstructed and belongs here too.
 *
 * Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"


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
