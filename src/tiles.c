/*
 * tiles.c - Tile utility helpers  (Track B reconstruction, Phase 4)
 *
 * Small, clean map/tile predicates and accessors hand-cleaned from the Ghidra
 * decompile.  Tile values use the TILE_TYPE / TILE_FLAGS enums.  Sozobon C: int = 16-bit.
 *
 * Two siblings were hand-written in 68000 assembly (no LINK frame) and live in
 * asm/tiles.s instead: in_map_bounds and neutralize_road.
 */
#include "../include/simcity.h"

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
