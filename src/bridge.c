/*
 * bridge.c - Road, bridge and fire tile handlers  (Track B reconstruction, Phase 4)
 *
 * One original translation unit at 0x38be2..0x392f0: do_road, do_bridge, dist_to_sprite,
 * do_fire and fire_zone, contiguous with nothing else between them.  The name is
 * historical - the unit is the map-scan handlers for road, bridge and fire tiles plus
 * the ship-distance helper the drawbridge needs; do_fire and fire_zone were in
 * disasters.c until the addresses showed they belong here.
 *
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

    register short density_level, traffic_level, newtile;
    register TILE_TYPE *t;

    t = &map_col_ptrs[sim_x][sim_y];
    road_total++;
    /* starved of funding (< 30), ~1-in-512, not powered, and a second roll beats the effect:
       the road deteriorates */
    if (road_effect < 30 && !(mix_rand_sim() & 0x1ff) && !(g_cur_tile_raw & TILE_CONDUCT) &&
        road_effect < (mix_rand_sim() & 0x3f)) {
        if ((cur_tile & 0xf) < 2 || (cur_tile & 0xf) == 0xf)
            *t = RIVER;                                   /* a bridge span washes out to water */
        else
            *t = (RUBBLE | TILE_BULLDOZABLE) + sim_rand(3);   /* crumble to rubble */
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
        newtile = ((cur_tile - HBRIDGE) & 0xf) + road_tile_base_by_traffic[density_level];
        newtile += g_cur_tile_raw & 0xf400;              /* keep the flag bits */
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
        if (!(mix_rand_sim() & 3) && to_sprite_dist() > 0x154) {   /* 1-in-4 & ship far away */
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
        if (!(mix_rand_sim() & 3) && to_sprite_dist() > 0x154) {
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
        if (!(mix_rand_sim() & 7))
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
    register int dx, dy;                 /* start as the tile position, then the distance */
    register int sx = g_x_sprite[SPRITE_SHIP];
    register int sy = g_y_sprite[SPRITE_SHIP];

    dx = sim_x * 16;
    dy = sim_y * 16;
    /* ternaries, not if/else: the original stores once at the join */
    dx = (sx > dx) ? sx - dx : dx - sx;
    dy = (sy > dy) ? sy - dy : dy - sy;
    return dx + dy;
}




void do_fire()
{
    static short fire_spread_dx[4] = {
    -1, 0, 1, 0
};
    static short fire_spread_dy[4] = {
    0, -1, 0, 1
};

    register short i;                                /* then the fire-station coverage */
    register short x, y;
    register short rate;
    register TILE_TYPE tile;
    register TILE_TYPE *t;

    for (i = 0; i < 4; i++)
        if (sim_rand(8) == 0) {                      /* 1-in-8 per neighbour */
            x = sim_x + fire_spread_dx[i];
            y = sim_y + fire_spread_dy[i];
            if (in_map_bounds(x, y) != NO) {
                t = &map_col_ptrs[x][y];
                tile = *t;
                if (tile & TILE_BURNABLE) {
                    if (tile & TILE_ZONE) {          /* a zone building: damage it */
                        fire_zone(x, y, tile);
                        if ((tile & TILE_TYPEMASK) > IZB) {   /* large: throw an explosion */
                            g_x_sprite[SPRITE_EXPLOSION] = x * 8;
                            g_y_sprite[SPRITE_EXPLOSION] = y * 8;
                            g_frame_sprite[SPRITE_EXPLOSION] = 1;
                        }
                    }
                    *t = (FIRE | TILE_ANIM) + sim_rand(3);    /* ignite the neighbour */
                }
            }
        }

    i = g_fir2_view[sim_x >> 3][sim_y >> 3];
    rate = 10;                                       /* no fire coverage: slow burn-out */
    if (i != 0) {
        rate = 3;
        if (i > 20)  rate = 2;
        if (i > 100) rate = 1;                       /* well-covered: burns out fast */
    }
    if (sim_rand(rate) == 0)
        map_col_ptrs[sim_x][sim_y] = (RUBBLE | TILE_BULLDOZABLE) + sim_rand(3);
}

/* do_fire keeps 14 bytes of difference in its last map store.  The original
   folds `movea.l (a0),a0 / move.w (sp)+,0(a0,d0.w)' there, but do_rail has a
   byte-for-byte IDENTICAL sequence - same frameless function, same memory
   base, same memory-loaded index, same popped source, even the same #4140 -
   and keeps the arithmetic chain, which is what we emit.  There is no local
   discriminator; matching one breaks the other. */
void fire_zone(x, y, tile)
register int x;
register int y;
TILE_TYPE tile;
{
    register int size;                   /* d5 */
    register TILE_TYPE *p, *q;

    COVERAGE(g_rate_of_growth, x >> 3, y >> 3) -= 20;

    tile &= TILE_TYPEMASK;               /* masked once, in place - the original
                                            ands and compares fp@(12) directly */
    if      (tile < PORTBASE) size = 3;  /* ordinary 3x3 zone      */
    else if (tile == AIRPORT) size = 6;  /* airport is 6x6         */
    else                      size = 5;  /* port/power/stadium 5x5 */

    p = map_col_ptrs[x - 1] + y - 1;     /* scale y, add the column, then step
                                            back one element: the original's
                                            add.w/ext.l/add.l/subq.l #2 */
    x = size;                            /* x and y become the two countdowns */
    while (x-- != 0) {
        y = size;
        q = p;
        while (y-- != 0) {
            if ((*q & TILE_TYPEMASK) >= 0x40)               /* skip water/rubble/fire */
                *q |= TILE_BULLDOZABLE;
            q++;                         /* next row within the column */
        }
        p += 100;                        /* next column */
    }
}
