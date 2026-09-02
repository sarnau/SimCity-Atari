/*
 * map_view.c - Editor map-view navigation + UI sync  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  Helpers that
 * pan/centre the main editor map view (g_map_cursor = view x, g_map_view_y = view y, spanning
 * g_map_view_w x g_map_view_h tiles), keep the window scroll bars and the affordable-tool
 * shading in sync, step the simulation scan cursor, and translate an overlay map cell into a
 * query colour level.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

short move_sim_pos(dir)
int dir;
{
    switch (dir) {
    /* The "return 1" is the fall-through and the clamp is out of line. */
    case 0: if (--sim_y >= 0)   return 1; sim_y = 0;   return 0;
    case 1: if (++sim_x <= 119) return 1; sim_x = 119; return 0;
    case 2: if (++sim_y <= 99)  return 1; sim_y = 99;  return 0;
    case 3: if (--sim_x >= 0)   return 1; sim_x = 0;   return 0;
    case 4: return 1;
    default: return 0;
    }
}

/* "Go to": centre the view on the pending notice location, stashing the old view centre back
   into g_notice_x/y so a second call returns to where we were. */

/* Clip `rect` (x,y,w,h) against `bounds`.  Returns NO if they don't overlap; otherwise YES,
   and if `rect` stuck out past `bounds` its origin is slid back so the whole rect fits. */

/* Step the simulation scan cursor one tile in `dir` (0=N,1=E,2=S,3=W,4=stay), clamped to the
   map.  Returns 1 if it moved without hitting an edge, 0 if it was clamped (or dir invalid). */

/* Recompute the view size from the window work area, clamp the view origin to the map, redraw
   the tiles/sprites, and push the four scroll-bar positions/sizes (0..1000) to the window. */

/* tool_affordability_update (@0x3c308) lives in window.c - it greys the main window's tool
   palette, not the map view.  It was duplicated here, so both copies collapsed to one symbol
   at link time and one body was dead code. */

/* Query colour level for `overlay` at tile (x,y): maps the overlay map cell to one of the
   QUERY_* bands the minimap and zone-query dialog use (density 0-3, value 4-7, crime 8-11,
   pollution 12-15, growth 16-19). */
