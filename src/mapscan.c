/*
 * mapscan.c - Map-scan tile dispatch + overlay scans  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (both are C - they open with LINK):
 *   process_map_tile - per-zone-tile dispatcher called from map_scan.
 *   growth_rate_scan - rebuild the population-density / growth-rate overlay and the
 *                      city-centre coordinates.
 *   landvalue_scan_pollution - build the 60x50 pollution and land-value overlays in one
 *                      sweep, plus their running averages and the pollution peak location.
 *
 * Tile values use the TILE_TYPE enum.  Sozobon C: int = 16-bit.
 * (map_scan itself, and the smooth_map* passes, are assembly - asm/*.)
 */
#include "../include/simcity.h"


/* Rebuild the population-density overlay (Micropolis PopDenScan): stamp each zone's
   population into a half-res scratch map, smooth it, double it into g_pop_density, then
   recompute the commercial-rate map and the city centre (mean of all zone tiles). */

/* Rebuild the pollution and land-value overlays (Micropolis PTLScan).  For each 60x50
   cell, aggregate the 2x2 tile block: natural terrain feeds the coarse terrain map,
   everything else contributes traffic/industry pollution and counts as development.
   Land value = terrain + closeness-to-centre - pollution - crime penalty. */

/* Per-frame decay of the rate-of-growth overlay: nudge every one of the 195 (15x13) cells one
   step toward zero, clamped to the +-200 band (yields to the scheduler every 32 cells). */

/* Per-tick road handler: count the tile, occasionally crumble it when funding is starved,
   handle bridges, and repaint the road for its congestion level.  Frameless C - no LINK. */

/* Per-tick rail handler: count the tile, spawn a train if none is running, and occasionally
   let the rail wash out when funding is starved.  Frameless C. */


/* Distribute power over the conductive grid (Micropolis DoPowerScan; the name is historical).
   g_power_map is a 1-bit-per-tile bitmap (8 words x 100 rows).  Pop each plant/junction off the
   power stack and flood-fill along the wires: power the tile, look for unpowered conductive
   neighbours, walk to one and re-push the tile if it is a junction (>=2 such neighbours).  When
   more tiles are powered than the plants can supply (nuclear x2000 + coal x700) the city browns
   out.  Frameless C - no LINK frame. */
void init_map_pointers()
{
    static byte g_traffic_density[3000];
    static byte g_pollution[3000];
    static byte g_land_value[3000];
    static byte g_crime[3000];
    static byte g_terrain_mem[750];
    /* The original carves the two smooth-scratch maps and the second terrain map
       out of ONE buffer at fixed offsets, rather than declaring them separately -
       each pointer is computed as "base + offs + <constant>". */
    static byte g_scratch[9750];

    register short i, offs;

    for (offs = 0, i = 0; i < 120; i++, offs += 100)     /* main map, 100 rows per column */
        map_col_ptrs[i] = sim_map + offs;

    for (offs = 0, i = 0; i < 60; i++, offs += 50) {     /* the 60x50 overlays + smooth scratch */
        pop_density_ptrs[i]     = g_pop_density + offs;
        densi_ptrs_tra[i] = g_traffic_density + offs;
        pollution_ptrs[i]       = g_pollution + offs;
        land_value_ptrs[i]      = g_land_value + offs;
        crime_ptrs[i]           = g_crime + offs;
        map_tem_ptrs[i]         = g_scratch + offs + 1000;
        tem2_ptrs_map[i]        = g_scratch + offs + 5000;
    }

    for (offs = 0, i = 0; i < 30; i++, offs += 25) {     /* the 30x25 terrain maps */
        g_terrain_ptrs[i]   = g_terrain_mem + offs;
        terrain_mem_ptrs[i] = g_scratch + offs + 9000;
    }
}

/* Age the 60x50 traffic-density overlay each cycle: clear tiny values, else subtract 24
   (or 34 for heavy traffic >= 201).  Frameless C - no LINK frame. */

/* The per-tick full map sweep (Micropolis MapScan): for every non-empty tile, refresh its
   power bit (if conductive) and dispatch by type - flood/radioactive/fire, roads, rail, zone
   centres, or the tiny-explosion animation.  Frameless C - no LINK frame. */
void density_scan_pop()
{
    int  sp = stack_num_power;
    register long budget = 0;
    register long capacity = (long)nuclear_plant_count * 2000 + (long)coal_plant_count * 700;

    memsetw(g_power_map, 0, 800);
    task_yield(0);

    while (sp >= 1) {
        int x = power_stack_x[sp];
        int y = stack_y_power[sp];
        int dir = 4;                                 /* 4 = don't move on the first step */
        int count;
        sp--;
        do {
            int d;

            if (++budget > capacity) {               /* out of generating capacity: brownout */
                if (g_message == MSG_NONE)
                    g_message = MSG_BROWNOUTS;
                stack_num_power = sp;
                return;
            }
            if ((char)budget == -1) task_yield(0);   /* yield every 256 tiles */

            switch (dir) {                            /* step one tile along the wire */
            case 0: if (--y < 0)     y = 0;    break; /* up    */
            case 1: if (++x > 0x77)  x = 0x77; break; /* right */
            case 2: if (++y > 99)    y = 99;   break; /* down  */
            case 3: if (--x < 0)     x = 0;    break; /* left  */
            }                                         /* case 4: stay put (first tile) */

            g_power_map[y * 8 + (x >> 4)] |= 1 << (x & 0xf);   /* power this tile */

            count = 0;                                /* find unpowered conductive neighbours */
            for (d = 0; d < 4 && count < 2; d++) {
                int nx = x, ny = y;
                switch (d) {
                case 0: if (y < 1)     continue; ny = y - 1; break;
                case 1: if (x + 1 >= 0x78) continue; nx = x + 1; break;
                case 2: if (y + 1 >= 100)  continue; ny = y + 1; break;
                case 3: if (x < 1)     continue; nx = x - 1; break;
                }
                if (g_power_map[ny * 8 + (nx >> 4)] & (1 << (nx & 0xf)))
                    continue;                         /* already powered */
                if (map_col_ptrs[nx][ny] & TILE_CONDUCT) {
                    count++;
                    dir = d;                          /* walk this way next step */
                }
            }
            if (count >= 2 && sp < 0xbb6) {            /* junction: save it to branch from later */
                sp++;
                power_stack_x[sp] = x;
                stack_y_power[sp] = y;
            }
        } while (count != 0);                          /* keep walking until a dead end */
    }
    stack_num_power = sp;
}

/* Push the current scan position onto the power-flood stack (bounded). */
void stack_push_power()
{
    if (stack_num_power < 2998) {
        stack_num_power++;
        power_stack_x[stack_num_power] = (byte)sim_x;
        stack_y_power[stack_num_power] = (byte)sim_y;
    }
}

/* Set the power bit for the current tile in the g_power_map bitmap (8 words per row). */
void set_power_bit()
{
    g_power_map[sim_y * 8 + (sim_x >> 4)] |= 1 << (sim_x & 0xf);
}

/* Is the current tile powered?  Power plants always are; otherwise test the g_power_map bit.
   WARNING: the result is a TRUTHY value, not a canonical 0/1.  For a normal tile it is the raw
   masked power bit `g_power_map[i] & (1 << (sim_x & 0xf))` - a single set bit up to 0x8000 (it is
   1 only for the power-plant special case).  It flows verbatim through updat6_power() into
   the `powered` parameter of road_tile_do/do_commercial/do_industrial/do_special_zone.  Test it
   zero/non-zero only; NEVER compare it `== YES`/`== 1` (that would fail on most powered tiles).
   This is why `powered` is typed `int`/`short`, not BOOL. */
short check_power()
{
    register int idx;

    if (cur_tile == NUCLEAR || cur_tile == POWERPLANT)
        return 1;
    idx = sim_y * 8 + (sim_x >> 4);
    if (idx > 799)
        return 0;
    return g_power_map[idx] & (1 << (sim_x & 0xf));
}

/* Power-map bit test at (x,y): the sign bit (0x8000) if powered, 0 otherwise. */
short get_power_bit(x, y)
uint x;
register int y;
{
    int idx = y * 8 + ((int)x >> 4);

    if (idx > 799)
        return 0;
    return (g_power_map[idx] & (1 << (x & 0xf))) ? -0x8000 : 0;
}

/* Build the column-pointer tables over the flat backing arrays: map_col_ptrs[x] = &sim_map[x*100]
   for the 120x100 map, plus the 60x50 half-overlays and the 30x25 terrain scratch maps.
   Frameless C - no LINK frame. */
