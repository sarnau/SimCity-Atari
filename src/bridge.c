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
 * The drawbridge rolls use mix_rand_sim() - the simulation RNG's additive step over g_sim_rng
 * (byte-exact in src/asm/rng.s); the original DoBridge takes no argument.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

short do_bridge()
{
    static short vbridge_dx[7] = {
    -2, 2, -2, -1, 0, 1, 2
};
    static short vbridge_dy[7] = {
    -1, -1, 0, 0, 0, 0, 0
};
    static TILE_TYPE vbridge_match_tile[7] = {
    HBRDG1, HBRDG3, HBRDG0, RIVER, BRWH, RIVER, HBRDG2
};
    static TILE_TYPE vbridge_new_tile[7] = {
    RIVER, RIVER, TILE_BULLDOZABLE | HBRIDGE, TILE_BULLDOZABLE | HBRIDGE,
    TILE_BULLDOZABLE | HBRIDGE, TILE_BULLDOZABLE | HBRIDGE, TILE_BULLDOZABLE | HBRIDGE
};
    static short hbridge_dx[7] = {
    0, 1, 0, 0, 0, 0, 1
};
    static short hbridge_dy[7] = {
    -2, -2, -1, 0, 1, 2, 2
};
    static TILE_TYPE hbridge_match_tile[7] = {
    VBRDG0, VBRDG1, RIVER, BRWV, RIVER, VBRDG2, VBRDG3
};
    static TILE_TYPE hbridge_new_tile[7] = {
    TILE_BULLDOZABLE | VBRIDGE, RIVER, TILE_BULLDOZABLE | VBRIDGE, TILE_BULLDOZABLE | VBRIDGE,
    TILE_BULLDOZABLE | VBRIDGE, TILE_BULLDOZABLE | VBRIDGE, RIVER
};

    int x = sim_x, y = sim_y;
    int i;

    if (cur_tile == BRWV) {                          /* open vertical drawbridge: lower it? */
        if ((mix_rand_sim() & 3) == 0 && to_sprite_dist() > 0x154) {   /* 1-in-4 & ship far away */
            for (i = 0; i < 7; i++) {
                int bx = hbridge_dx[i] + x, by = hbridge_dy[i] + y;
                if (in_map_bounds(bx, by) && map_col_ptrs[bx][by] == hbridge_match_tile[i])
                    map_col_ptrs[bx][by] = hbridge_new_tile[i];
            }
        }
        return 1;
    }
    if (cur_tile == BRWH) {                          /* open horizontal drawbridge: lower it? */
        if ((mix_rand_sim() & 3) == 0 && to_sprite_dist() > 0x154) {
            for (i = 0; i < 7; i++) {
                int bx = vbridge_dx[i] + x, by = vbridge_dy[i] + y;
                if (in_map_bounds(bx, by) && map_col_ptrs[bx][by] == vbridge_match_tile[i])
                    map_col_ptrs[bx][by] = vbridge_new_tile[i];
            }
        }
        return 1;
    }

    /* a closed bridge-road tile: raise the span only if a ship is near, and not too often */
    if (to_sprite_dist() > 299 && (mix_rand_sim() & 7) != 0)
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
