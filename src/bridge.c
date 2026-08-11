/*
 * bridge.c - Drawbridge animation  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (do_bridge is C - it opens with LINK).
 * Micropolis DoBridge: raise a road bridge into an open drawbridge as a ship nears the
 * shipping channel, and lower it again once the ship has passed.  Called from the road
 * tile handler for bridge/road tiles that border a CHANNEL.
 *
 * The seven-entry hbridge_* / vbridge_* tables give, per bridge cell, the (dx,dy) offset
 * plus the tile to look for (match) and the tile to write (new) for each transition.
 *
 * NB: the RNG seed arrives in register D3 (the map-scan RNG state threaded through
 * process_map_tile), not on the stack - modelled here as the `seed` parameter.  The
 * srand() calls advance that shared RNG.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

short do_bridge(seed)
short seed;
{
    int x = sim_x, y = sim_y;
    int i;

    if (cur_tile == BRWV) {                          /* open vertical drawbridge: lower it? */
        if ((srand(seed) & 3) == 0 && dist_to_sprite() > 0x154) {   /* 1-in-4 & ship far away */
            for (i = 0; i < 7; i++) {
                int bx = hbridge_dx[i] + x, by = hbridge_dy[i] + y;
                if (in_map_bounds(bx, by) && map_col_ptrs[bx][by] == hbridge_match_tile[i])
                    map_col_ptrs[bx][by] = hbridge_new_tile[i];
            }
        }
        return 1;
    }
    if (cur_tile == BRWH) {                          /* open horizontal drawbridge: lower it? */
        if ((srand(seed) & 3) == 0 && dist_to_sprite() > 0x154) {
            for (i = 0; i < 7; i++) {
                int bx = vbridge_dx[i] + x, by = vbridge_dy[i] + y;
                if (in_map_bounds(bx, by) && map_col_ptrs[bx][by] == vbridge_match_tile[i])
                    map_col_ptrs[bx][by] = vbridge_new_tile[i];
            }
        }
        return 1;
    }

    /* a closed bridge-road tile: raise the span only if a ship is near, and not too often */
    if (dist_to_sprite() > 299 && (srand(seed) & 7) != 0)
        return 0;

    if ((cur_tile & 1) == 0) {                        /* even tile = vertical-road span */
        if (y == 0 || map_col_ptrs[x][y - 1] != CHANNEL)
            return 0;                                /* no channel just above: nothing to raise */
        for (i = 0; i < 7; i++) {
            int bx = vbridge_dx[i] + x, by = vbridge_dy[i] + y;
            if (in_map_bounds(bx, by)) {
                uint t = map_col_ptrs[bx][by];
                if ((t & 0xf) == (vbridge_new_tile[i] & 0xf) || t == CHANNEL)
                    map_col_ptrs[bx][by] = vbridge_match_tile[i];
            }
        }
        return 1;
    }

    /* odd tile = horizontal-road span: raise it if a channel lies just to the right */
    if (x < 0x77 && map_col_ptrs[x + 1][y] == CHANNEL) {
        for (i = 0; i < 7; i++) {
            int bx = hbridge_dx[i] + x, by = hbridge_dy[i] + y;
            if (in_map_bounds(bx, by)) {
                uint t = map_col_ptrs[bx][by];
                if ((t & 0xf) == (hbridge_new_tile[i] & 0xf) || t == CHANNEL)
                    map_col_ptrs[bx][by] = hbridge_match_tile[i];
            }
        }
        return 1;
    }
    return 0;
}
