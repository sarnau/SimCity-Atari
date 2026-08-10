/*
 * tiles.c - Tile utility helpers  (Track B reconstruction, Phase 4)
 *
 * Small, clean map/tile predicates and accessors hand-cleaned from the Ghidra
 * decompile.  Tile values use the TILE_TYPE / TILE_FLAGS enums.  Sozobon C: int = 16-bit.
 * (The heavier build/connect functions - lay_road/lay_doze/connect_tile - are
 * register-convention in the original and are left in the auto-generated band file.)
 */
#include "../include/simcity.h"

/* True if tile coordinates lie on the 120x100 map. */
BOOL in_map_bounds(int x, int y)
{
    return ((uint)x < 120 && (uint)y < 100) ? YES : NO;
}

/* Tile type (& TILE_TYPEMASK) at pixel (x,y) - 16px tiles; UNKNOWN if off the map. */
TILE_TYPE get_tile_at_pixel(int x, int y)
{
    if ((x >> 4) < 0x78 && (y >> 4) < 100)          /* 0x78 = 120 tiles wide */
        return map_col_ptrs[x >> 4][y >> 4] & TILE_TYPEMASK;
    return UNKNOWN;
}

/* True for rail tiles: the HRAIL..VRAILROAD group plus the two rail/power crossings. */
BOOL is_rail_tile(TILE_TYPE tile)
{
    if (tile >= HRAIL && tile <= VRAILROAD) return YES;
    return (tile == RAILHPOWERV || tile == RAILVPOWERH) ? YES : NO;
}

/* Tiles the auto-bulldozer is allowed to build over. */
BOOL is_auto_bulldozable(TILE_TYPE tile)
{
    if (tile >= FIRSTRIVEDGE && tile <= LASTRUBBLE) return YES;   /* river edges .. rubble */
    if (tile >= LHPOWER && tile <= 0xdc)            return YES;   /* power-line crossings   */
    if (tile >= 0x35d && tile <= 0x365)             return YES;   /* tiny-explosion debris  */
    return NO;
}

/* Set or clear the TILE_POWERED bit on the current tile from check_power();
   returns the power state (used to count powered zones). */
uint update_tile_power(void)
{
    uint powered = check_power();
    map_col_ptrs[sim_x][sim_y] = powered ? (g_cur_tile_raw | TILE_POWERED)
                                          : (g_cur_tile_raw & ~TILE_POWERED);
    return powered;
}

/* Strip a road/bridge tile's connection variant back to its 16-tile base group
   (used by the connection logic before recomputing which edges join).
   The original passes `tile` in a register. */
uint neutralize_road(TILE_TYPE tile)
{
    uint type = tile & TILE_TYPEMASK;
    if (type >= HBRIDGE && type < HPOWER)           /* road & bridge tiles */
        return (tile & 0xf) + HBRIDGE;
    return type;
}
