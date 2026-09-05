/*
 * minimask.c - The minimap overlay dither masks and the coverage glyphs.  DATA+0x1b534.
 *
 * Split out of data.c: data.c was a catch-all our re-split created, and its contents
 * are seven separate objects in the shipped binary - the gaps between the 26 objects
 * that place exactly.  See docs/BYTE-IDENTICAL-LINK.md.
 */
#include "../include/simcity.h"


/* And once more, one object earlier: MAP_WIND.O's string pool (the eleven legend titles)
   sits right behind g_map_legends and runs to 0x5f059, so 0x5f05a starts the next object.
   render.s owns all three: ovl_minimap_draw indexes the mask table and cover_minimap_draw
   the glyph table, which no C function names at all. */
/* 0x5f05a: ONE table, not two.  ovl_minimap_draw loads this base once and reaches the
   second half as 0x40(%a6,%d2.w) - the +0x40 is row 1 - so the halves are a [2][16] and
   splitting them into two arrays only worked because they stayed adjacent. */
ulong minimap_overlay_masks[2][16] = {
    {    0xFFFF00FF, 0xFFFF00FF, 0xFFBB44BB, 0xFFBB44BB, 0xFFAA55AA, 0xFFAA55AA, 0xFF11EE11, 0xFF11EE11, 0xFF00FF00, 0xBB00FF44, 0xBB00FF44, 0xAA00FF55, 0xAA00FF55, 0x1100FFEE, 0x1100FFEE, 0x0000FFFFL },
    {    0xFFFF00FF, 0xFFFF00FF, 0xFF778877, 0xFF778877, 0xFF55AA55, 0xFF55AA55, 0xFF22DD22, 0xFF22DD22, 0xFF00FF00, 0x7700FF88, 0x7700FF88, 0x5500FFAA, 0x5500FFAA, 0x2200FFDD, 0x2200FFDD, 0x0000FFFFL }
};

byte cover_glyphs_min[32] = {   /* 0x5f0da: two 16-entry halves, mode picks one */
    0x00, 0x00, 0x01, 0x01, 0x02, 0x02, 0x03, 0x03,
    0x04, 0x05, 0x05, 0x06, 0x06, 0x07, 0x07, 0x08,
    0x0D, 0x0C, 0x0C, 0x0B, 0x0B, 0x0A, 0x0A, 0x09,
    0x11, 0x10, 0x10, 0x0F, 0x0F, 0x0E, 0x0E, 0x0D
};
