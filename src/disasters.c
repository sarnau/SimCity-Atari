/*
 * disasters.c - Disaster handlers  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile: earthquake and the explosion-sprite spawn.
 * Tile values use the TILE_TYPE / TILE_FLAGS enums throughout.  Sozobon C: int = 16-bit.
 *
 * The other four disaster handlers were hand-written in 68000 assembly (no LINK
 * frame) and live in asm/disasters.s instead: do_rad_tile, do_fire, do_flood,
 * make_meltdown.
 */
#include "../include/simcity.h"

/* Tile "words" the disasters stamp into the map: type + animation/bulldoze flags. */
#define FIRE_TILE(r)   (TILE_ANIM | FIRE  | (r))         /* animated fire        */
#define RUBBLE_TILE(r) (TILE_BULLDOZABLE | RUBBLE | (r)) /* collapsed rubble     */

/* NB: do_fire, do_flood, do_rad_tile and make_meltdown were hand-written in 68000
   assembly and live in asm/disasters.s, not here. */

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
