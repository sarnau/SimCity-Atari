/*
 * special_zones.c - Special-zone tile handlers  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (both are C - they open with LINK):
 *   do_special_zone - Micropolis DoSPZone: per-tick behaviour of the special zones
 *                     (seaport, airport, power plants, fire/police, stadium, nuclear).
 *   fire_zone       - damage a zone caught in a fire: kill its growth and make every
 *                     developed footprint tile bulldozable so it can burn to rubble.
 *
 * do_service_zone (church/hospital per-tick handler) is also here - it is frameless C
 * (void, no args, so Sozobon emits no LINK frame).
 *
 * Tile values use the TILE_TYPE enum.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* The RADAR/FOOTBALL/NUKE_ANIM tile words and COVERAGE() moved to simcity.h -
   used across the original's file layout (special_zones, disasters, render). */

/* Fire damage to the zone whose centre is (x,y): tank its growth rate, then flag every
   developed tile of the zone footprint bulldozable so the fire can reduce it to rubble. */

/* Per-tick handler for the tile at the centre of a special zone (cur_tile is its type,
   powered says whether it has power). */

/* Per-tick handler for a church or hospital zone centre: count it, animate periodically, and -
   once the city has outgrown its need for one - occasionally let it decay away.  Frameless C. */

/* Drop a needed church or hospital: when the city wants one (g_need_* > 0) stamp its 3x3
   building over the current tile and clear the need.  (Ghidra misnamed this
   set_road_traffic_tile; it has nothing to do with roads.)  Frameless C - no LINK frame. */
