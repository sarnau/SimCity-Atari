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

void road_do()
{
    static TILE_TYPE road_tile_base_by_traffic[3] = {
    HBRIDGE, LTRFBASE, HTRFBASE
};

    TILE_TYPE *t = &map_col_ptrs[sim_x][sim_y];
    uint density_level, traffic_level;
    TILE_TYPE newtile;

    road_total++;
    /* starved of funding (< 30), ~1-in-512, not powered, and a second roll beats the effect:
       the road deteriorates */
    if (road_effect < 30 && (mix_rand_sim() & 0x1ff) == 0 && !(g_cur_tile_raw & TILE_CONDUCT) &&
        road_effect < (mix_rand_sim() & 0x3f)) {
        if ((cur_tile & 0xf) > 1 && (cur_tile & 0xf) != 0xf)
            *t = (RUBBLE | TILE_BULLDOZABLE) + sim_rand(3);   /* crumble to rubble */
        else
            *t = RIVER;                                   /* a bridge span washes out to water */
        return;
    }
    /* bridges (not burnable) carry extra traffic weight and get the drawbridge animation */
    if (!(g_cur_tile_raw & TILE_BURNABLE)) {
        road_total += 4;
        if (do_bridge() != 0)
            return;
    }
    /* base traffic weight of this road tile */
    if (cur_tile < LTRFBASE)      traffic_level = 0;
    else if (cur_tile < HTRFBASE) traffic_level = 1;
    else { road_total++; traffic_level = 2; }
    /* local traffic density band (0..3 -> 0..2) */
    density_level = densi_ptrs_tra[sim_x >> 1][sim_y >> 1] >> 6;
    if (density_level > 1) density_level--;
    /* repaint the tile for its congestion level if it changed */
    if (traffic_level != density_level) {
        newtile = (g_cur_tile_raw & 0xf400)              /* keep the flag bits */
                  + road_tile_base_by_traffic[density_level]
                  + ((cur_tile - HBRIDGE) & 0xf);        /* keep the orientation */
        if (density_level != 0)
            newtile += 0x800;                            /* heavy-traffic variant */
        *t = newtile;
    }
}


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

    register int i, bx, by, x = sim_x, y = sim_y;
    register short *vdx = vbridge_dx, *vdy = vbridge_dy, *hdx = hbridge_dx;

    if (cur_tile == BRWV) {                          /* open vertical drawbridge: lower it? */
        if ((mix_rand_sim() & 3) == 0 && to_sprite_dist() > 0x154) {   /* 1-in-4 & ship far away */
            for (i = 0; i < 7; i++) {
                bx = x + hdx[i];
                by = y + hbridge_dy[i];
                if (in_map_bounds(bx, by) && map_col_ptrs[bx][by] == hbridge_match_tile[i])
                    map_col_ptrs[bx][by] = hbridge_new_tile[i];
            }
        }
        return 1;
    }
    if (cur_tile == BRWH) {                          /* open horizontal drawbridge: lower it? */
        if ((mix_rand_sim() & 3) == 0 && to_sprite_dist() > 0x154) {
            for (i = 0; i < 7; i++) {
                bx = x + vdx[i];
                by = y + vdy[i];
                if (in_map_bounds(bx, by) && map_col_ptrs[bx][by] == vbridge_match_tile[i])
                    map_col_ptrs[bx][by] = vbridge_new_tile[i];
            }
        }
        return 1;
    }

    /* a closed bridge-road tile: raise the span only if a ship is near, and not too often */
    if (to_sprite_dist() >= 300) {
        if ((mix_rand_sim() & 7) == 0)
            ;                                        /* 1-in-8: raise anyway */
        else
            return 0;
    }

    if (cur_tile & 1) {                              /* odd tile = horizontal-road span */
        if (x < 0x77 && map_col_ptrs[x + 1][y] == CHANNEL) {
            for (i = 0; i < 7; i++) {
                bx = x + hdx[i];
                by = y + hbridge_dy[i];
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

    /* even tile = vertical-road span: raise it if a channel lies just above */
    if (y != 0 && map_col_ptrs[x][y - 1] == CHANNEL) {
        for (i = 0; i < 7; i++) {
            bx = x + vdx[i];
            by = y + vdy[i];
            if (in_map_bounds(bx, by)) {
                uint t = map_col_ptrs[bx][by];
                if ((t & 0xf) == (vbridge_new_tile[i] & 0xf) || t == CHANNEL)
                    map_col_ptrs[bx][by] = vbridge_match_tile[i];
            }
        }
        return 1;
    }
    return 0;
}

/* Manhattan distance (in pixels) from the current scan tile to the ship sprite. */
int to_sprite_dist()
{
    int dx = (sim_x * 16 < g_x_sprite[SPRITE_SHIP]) ? g_x_sprite[SPRITE_SHIP] - sim_x * 16
                                                    : sim_x * 16 - g_x_sprite[SPRITE_SHIP];
    int dy = (sim_y * 16 < g_y_sprite[SPRITE_SHIP]) ? g_y_sprite[SPRITE_SHIP] - sim_y * 16
                                                    : sim_y * 16 - g_y_sprite[SPRITE_SHIP];
    return dx + dy;
}