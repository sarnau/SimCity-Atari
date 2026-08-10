/*
 * disasters.c - Disaster handlers  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile: fire/flood spread, radioactive decay,
 * nuclear meltdown, earthquake, and the explosion-sprite spawn.  Tile values use
 * the TILE_TYPE / TILE_FLAGS enums throughout.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Tile "words" the disasters stamp into the map: type + animation/bulldoze flags. */
#define FIRE_TILE(r)   (TILE_ANIM | FIRE  | (r))         /* animated fire        */
#define FLOOD_TILE(r)  (TILE_ANIM | FLOOD | (r))         /* animated flood water */
#define RUBBLE_TILE(r) (TILE_BULLDOZABLE | RUBBLE | (r)) /* collapsed rubble     */

/* Radioactive tile: 1-in-4000 per tick it decays back to clear land (DoRadTile). */
void do_rad_tile(void)
{
    if (Rand(4000) == 0)
        map_col_ptrs[sim_x][sim_y] = DIRT;
}

/* Fire spread (DoFire): each tick every one of the 4 neighbours has a 1-in-8 chance
   to catch fire; the current fire tile then burns out to rubble at a rate that falls
   as fire-station coverage rises. */
void do_fire(void)
{
    int i;
    short coverage, chance;

    for (i = 0; i < 4; i++) {
        int x, y;
        TILE_TYPE tile;
        if (Rand(8) != 0) continue;
        x = fire_spread_dx[i] + sim_x;
        y = fire_spread_dy[i] + sim_y;
        if (!in_map_bounds(x, y)) continue;
        tile = map_col_ptrs[x][y];
        if (!(tile & TILE_BURNABLE)) continue;          /* not flammable */
        if (tile & TILE_ZONE) {                         /* a zone: damage it */
            fire_zone(x, y, tile);
            if ((tile & TILE_TYPEMASK) > IZB) {         /* large building: throw an explosion */
                g_sprite_x[7] = x * 8;
                g_sprite_y[7] = y * 8;
                g_sprite_frame[7] = 1;
            }
        }
        map_col_ptrs[x][y] = FIRE_TILE(Rand(3));        /* ignite the neighbour */
    }

    /* burn-out: higher fire coverage at this 8-tile block => sooner to rubble */
    coverage = *(short *)((char *)g_fire_map_view + (sim_x >> 3) * 0x1a + (sim_y >> 3) * 2);
    chance = 10;
    if (coverage != 0) {
        chance = 3;
        if (coverage > 0x14) chance = 2;
        if (coverage > 100)  chance = 1;
    }
    if (Rand(chance) == 0)
        map_col_ptrs[sim_x][sim_y] = RUBBLE_TILE(Rand(3));
}

/* Flood behaviour (DoFlood): while g_flood_timer runs, spread water to burnable /
   low-lying neighbours; once it expires each flood tile may dry back to land.
   (The original advances the RNG via srand() with a register-threaded seed.) */
void do_flood(void)
{
    int i;

    if (g_flood_timer == 0) {
        if ((srand(0) & 7) == 0)                         /* 1-in-8: dry out */
            map_col_ptrs[sim_x][sim_y] = DIRT;
        return;
    }
    g_flood_timer--;
    for (i = 0; i < 4; i++) {
        int x, y;
        TILE_TYPE tile, type;
        if ((srand(0) & 7) != 0) continue;              /* 1-in-8 per neighbour */
        x = flood_spread_dx[i] + sim_x;
        y = flood_spread_dy[i] + sim_y;
        if (!in_map_bounds(x, y)) continue;
        tile = map_col_ptrs[x][y];
        type = tile & TILE_TYPEMASK;
        /* spread onto flammable tiles, bare dirt, or the low WOODS..FLOOD band */
        if ((tile & TILE_BURNABLE) || tile == DIRT || (type > WOODS4 && type < FLOOD)) {
            if (tile & TILE_ZONE)
                fire_zone(x, y, tile);
            map_col_ptrs[x][y] = FLOOD_TILE(Rand(3));
        }
    }
}

/* Nuclear meltdown (MakeMeltdown): find the first nuclear-plant centre tile and
   trigger the meltdown there.  NB: the map is walked linearly with a 99 (not 100)
   inner count, so the reported (x,y) drifts from the tile - kept as the original. */
void make_meltdown(void)
{
    short *p = map_col_ptrs[0];   /* &sim_map[0] */
    int x, y;
    for (x = 0; x <= 0x76; x++)
        for (y = 0; y < 99; y++, p++)
            if ((*p & TILE_TYPEMASK) == NUCLEAR) {
                do_meltdown(x, y);
                return;
            }
}

/* Earthquake (MakeEarthquake): shake the screen and damage 300..1000 random tiles;
   vulnerable ones catch fire (every 4th) or collapse to rubble. */
void make_earthquake(void)
{
    short count, i;

    g_earthquake_shake = 1;
    send_message(MSG_EARTHQUAKE);
    g_message_x = g_city_center_x;
    g_message_y = g_city_center_y;

    count = Rand(700) + 300;
    for (i = 0; i < count; i++) {
        int x = Rand(0x77), y = Rand(99);
        TILE_TYPE *p = &map_col_ptrs[x][y];
        if (is_vulnerable_tile(*p)) {
            if ((i & 3) == 0)
                *p = FIRE_TILE(Rand(7));                 /* 1-in-4: catch fire */
            else
                *p = RUBBLE_TILE(Rand(3));               /* else: collapse */
        }
    }
    send_message(MSG_EARTHQUAKE);
}

/* Spawn the explosion sprite (slot 7) at a random offset near (x,y); waits for the
   slot to free, yielding to the sim, and aborts on a load/new-city request. */
void make_explosion(int x, int y)
{
    for (;;) {
        if (g_sprite_frame[7] == 0) {
            int ex = Rand(0xf) + x - 7;
            int ey = Rand(10) + y - 5;
            if (ex >= 0 && ex < 0x78 && ey >= 0 && ey < 100) {
                g_sprite_frame[7] = 1;
                g_sprite_x[7] = ex * 0x10;
                g_sprite_y[7] = ey * 0x10;
            }
            return;
        }
        if (sim_reinit_request != SIM_NONE) return;
        task_yield(1);
    }
}
