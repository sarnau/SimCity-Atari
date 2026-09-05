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
/* The population-density overlay, 0x6d9e6 - the first of this object's .bss, ahead of the
   four maps and the terrain scratch declared inside init_map_pointers. */
static byte g_pop_density[3000];	/* 0x0006d9e6 */

void init_map_pointers()
{
    static byte g_traffic_density[3000];
    static byte g_pollution[3000];
    static byte g_land_value[3000];
    static byte g_crime[3000];
    static byte g_terrain_mem[750];

    register short i, offs;

    for (offs = 0, i = 0; i < 120; i++, offs += 100)     /* main map, 100 rows per column */
        map_col_ptrs[i] = sim_map + offs;

    for (offs = 0, i = 0; i < 60; i++, offs += 50) {     /* the 60x50 overlays + smooth scratch */
        pop_density_ptrs[i]     = g_pop_density + offs;
        densi_ptrs_tra[i] = g_traffic_density + offs;
        pollution_ptrs[i]       = g_pollution + offs;
        land_value_ptrs[i]      = g_land_value + offs;
        crime_ptrs[i]           = g_crime + offs;
        /* The two smooth-scratch maps and the second terrain map below are carved out of
           the CITY-FILE BUFFER at fixed offsets - the same 27248 bytes the save/load code
           stages a whole .CTY through - rather than being separate arrays.  In the shipped
           binary these land on 0x75fcc, 0x76f6c and 0x77f0c, which is cityfile_buf + 1000,
           + 5000 and + 9000. */
        map_tem_ptrs[i]         = cityfile_buf.raw + offs + 1000;
        tem2_ptrs_map[i]        = cityfile_buf.raw + offs + 5000;
    }

    for (offs = 0, i = 0; i < 30; i++, offs += 25) {     /* the 30x25 terrain maps */
        g_terrain_ptrs[i]   = g_terrain_mem + offs;
        terrain_mem_ptrs[i] = cityfile_buf.raw + offs + 9000;
    }
}

/* Age the 60x50 traffic-density overlay each cycle: clear tiny values, else subtract 24
   (or 34 for heavy traffic >= 201).  Frameless C - no LINK frame. */

/* The per-tick full map sweep (Micropolis MapScan): for every non-empty tile, refresh its
   power bit (if conductive) and dispatch by type - flood/radioactive/fire, roads, rail, zone
   centres, or the tiny-explosion animation.  Frameless C - no LINK frame. */
/* The power-grid block - do_power_scan (Ghidra: pop_density_scan), push_power_stack,
   set_power_bit, check_power and get_power_bit, 0x38910-0x38be2 - is hand-written
   assembly and lives in src/asm/power.s.  It sets and tests the g_power_map bits with
   bset/btst on a register bit number, keeps the two coordinate stacks in a1/a2 across a
   task_yield (saving those caller-saved registers itself), and uses a4/a5/a6 as
   variables - none of which hcc + top123 can produce. */

/* Build the column-pointer tables over the flat backing arrays: map_col_ptrs[x] = &sim_map[x*100]
   for the 120x100 map, plus the 60x50 half-overlays and the 30x25 terrain scratch maps.
   Frameless C - no LINK frame. */
