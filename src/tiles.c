/*
 * tiles.c - Tile utility helpers  (Track B reconstruction, Phase 4)
 *
 * Small, clean map/tile predicates and accessors hand-cleaned from the Ghidra
 * decompile.  Tile values use the TILE_TYPE enum.  Sozobon C: int = 16-bit.
 *
 * neutralize_road is hand-written 68000 assembly (register-passed args) and lives in
 * asm/tiles.s instead.  in_map_bounds is a frameless C leaf (no LINK frame) - it is below.
 */
#include "../include/simcity.h"

/* Tile type (& TILE_TYPEMASK) at pixel (x,y) - 16px tiles; UNKNOWN if off the map.
   x and y are UNSIGNED: the original shifts with lsr.w and bounds-checks with bhi/bls, so an
   off-map (negative) sprite coord like 0xfffe becomes 0x0fff > 0x77 and returns UNKNOWN.  With a
   signed int the >>4 is an arithmetic shift and the < 0x78 test is signed, so a negative coord
   slips through and indexes map_col_ptrs[negative] -> wild pointer -> bus error. */
TILE_TYPE get_tile_at_pixel(x, y)
unsigned int x;
unsigned int y;
{
    if ((x >> 4) < 0x78 && (y >> 4) < 100)          /* 0x78 = 120 tiles wide */
        return map_col_ptrs[x >> 4][y >> 4] & TILE_TYPEMASK;
    return UNKNOWN;
}

/* True for rail tiles: the HRAIL..VRAILROAD group plus the two rail/power crossings. */
BOOL is_rail_tile(tile)
TILE_TYPE tile;
{
    if (tile >= HRAIL && tile <= VRAILROAD) return YES;
    return (tile == RAILHPOWERV || tile == RAILVPOWERH) ? YES : NO;
}

/* Tiles the auto-bulldozer is allowed to build over. */
BOOL is_auto_bulldozable(tile)
TILE_TYPE tile;
{
    if (tile >= FIRSTRIVEDGE && tile <= LASTRUBBLE)   return YES;   /* river edges .. rubble  */
    if (tile >= LHPOWER && tile < RAILHPOWERV)        return YES;   /* power-line crossings   */
    if (tile >= TINYEXP + 1 && tile <= TINYEXP + 9)   return YES;   /* tiny-explosion debris  */
    return NO;
}

/* Set or clear the TILE_POWERED bit on the current tile from check_power();
   returns the power state verbatim (the truthy power bit, not 0/1 - see check_power). */
short update_tile_power()
{
    uint powered = check_power();
    map_col_ptrs[sim_x][sim_y] = powered ? (g_cur_tile_raw | TILE_POWERED)
                                          : (g_cur_tile_raw & ~TILE_POWERED);
    return powered;
}

/* Zone-class predicates: is a tile in the residential / commercial / industrial range. */
BOOL is_residential_tile(tile)
TILE_TYPE tile; { return (tile >= FREEZ   && tile < COMBASE) ? YES : NO; }
BOOL is_commercial_tile(tile)
TILE_TYPE tile;  { return (tile >= COMBASE && tile < INDBASE) ? YES : NO; }
BOOL is_industrial_tile(tile)
TILE_TYPE tile;  { return (tile >= INDBASE && tile <= INDLAST) ? YES : NO; }

/* Population contributed by a zone tile: empty residential counts nearby houses;
   developed residential uses tile density; commercial/industrial use their level x8. */
int get_tile_population(tile)
TILE_TYPE tile;
{
    if (tile == FREEZ)      return res_zone_pop();
    if (tile < COMBASE)     return res_tile_density(tile);   /* residential */
    if (tile < INDBASE)     return com_pop_level(tile) << 3; /* commercial  */
    if (tile < PORTBASE)    return ind_pop_level(tile) << 3; /* industrial  */
    return 0;
}

/* True if tile (x,y) lies on the 120x100 map.  The unsigned comparisons also reject
   negative coordinates (they wrap to large values).  Leaf function - no LINK frame; it
   reads its arguments straight off the stack. */
BOOL in_map_bounds(x, y)
short x;
short y;
{
    return ((uint)x < 120 && (uint)y < 100) ? YES : NO;
}
