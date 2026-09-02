/*
 * rect.c - Geometry helpers: rectangle intersection and the map-bounds test  (Phase 4)
 *
 * One original translation unit at 0x319e6..0x31a58, wedged between the RNG core and the
 * dLibs string routines.  Three functions: rc_intersect @0x319e6 and in_map_bounds
 * @0x31a58 are here, and rect_equal @0x31a44 - which sits between them - is hand-written
 * assembly, already byte-exact in asm/geom.s.
 *
 * Neither of these belongs where it had been filed: rc_intersect was in objtree.c and
 * in_map_bounds in tiles.c, but the addresses put them in a support unit of their own,
 * nowhere near either.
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

BOOL in_map_bounds(x, y)
short x;
short y;
{
    return ((uint)x < 120 && (uint)y < 100) ? YES : NO;
}
