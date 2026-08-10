/*
 * zone_build.c - Zone development helpers  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The
 * growth/decline helpers the R/C/I zone handlers (zones.c) call to actually place or
 * remove building tiles as a zone develops.  The second argument throughout is the
 * land-value grade 0..3 from eval_land_value (Ghidra named it "density").
 *
 * Tile values use the TILE_TYPE / TILE_FLAGS enums.  Sozobon C: int = 16-bit.
 * (set_road_traffic_tile and get_power_bit are assembly - asm/*.  draw_road_traffic,
 * which animates the little cars, is left for a later pass.)
 */
#include "../include/simcity.h"

/* Developed zone tiles carry conductive + burnable + bulldozable. */
#define ZONE_FLAGS      (TILE_CONDUCT | TILE_BURNABLE | TILE_BULLDOZABLE)   /* 0x7000 */
#define RES_BUILD_BASE  0x105    /* first residential building tile */
#define COM_BUILD_BASE  0x1b0    /* first commercial building tile  */
#define IND_BUILD_BASE  0x26d    /* first industrial building tile  */

/* Stamp the 3x3 building whose size/grade select the tile group. */
void res_plop(int value, int grade) { drop_service_effect((value + grade * 4) * 9 + RES_BUILD_BASE); }
void com_plop(int value, int grade) { drop_service_effect((value + grade * 5) * 9 + COM_BUILD_BASE); }
void ind_plop(int value, int grade) { drop_service_effect((value + grade * 4) * 9 + IND_BUILD_BASE); }

/* Grow a commercial zone one level, capped by local land value (raw map value / 32). */
void plop_com_zone(short value, short grade)
{
    if (value <= (land_value_ptrs[sim_x >> 1][sim_y >> 1] >> 5) && value < 5) {
        com_plop(value, grade);
        adjust_rog(8);
    }
}

/* Grow an industrial zone one level (max 4). */
void plop_ind_zone(short value, short grade)
{
    if (value < 4) {
        ind_plop(value, grade);
        adjust_rog(8);
    }
}

/* Grow a residential zone: on an empty zone place a lone house or a small building once
   the neighbourhood is dense enough; on a developed one bump it a level.  Too much
   pollution blocks all growth. */
void grow_residential(int pop, short grade)
{
    if (pollution_ptrs[sim_x >> 1][sim_y >> 1] >= 0x81)          /* too polluted */
        return;

    if (cur_tile == FREEZ) {                                     /* empty zone */
        if (pop < 8) {
            eval_lot(grade);                                    /* try a single house */
            adjust_rog(1);
        } else if (pop_density_ptrs[sim_x >> 1][sim_y >> 1] > 0x40) {
            res_plop(0, grade);                                 /* dense: small apartment */
            adjust_rog(8);
        }
    } else if (pop < 0x28) {                                     /* developed: grow a level */
        res_plop((pop >> 3) - 1, grade);
        adjust_rog(8);
    }
}

/* Shrink a commercial zone: to the empty COMBASE tile at level 1, else down a building. */
void do_com_out(int value, short grade)
{
    if (value < 2) {
        if (value == 1) {
            drop_service_effect(COMBASE);
            adjust_rog(-8);
        }
    } else {
        com_plop(value - 2, grade);
        adjust_rog(-8);
    }
}

/* Shrink an industrial zone (mirrors do_com_out). */
void do_ind_out(int value, short grade)
{
    if (value < 2) {
        if (value == 1) {
            drop_service_effect(INDBASE);
            adjust_rog(-8);
        }
    } else {
        ind_plop(value - 2, grade);
        adjust_rog(-8);
    }
}

/* Decline a residential zone: big buildings drop to a smaller one; at the tipping point
   (0x10) collapse to an empty zone ringed with houses; otherwise remove one house tile. */
void build_zone(int value, int grade)
{
    int dx, dy, i;

    if (value == 0)
        return;

    if (value >= 0x11) {                                        /* large building -> smaller one */
        res_plop((value - 0x18) >> 3, grade);
        adjust_rog(-8);
        return;
    }

    if (value == 0x10) {                                       /* collapse to empty zone + houses */
        adjust_rog(-8);
        map_col_ptrs[sim_x][sim_y] =
            (ZONE_FLAGS | TILE_ZONE | FREEZ) | get_power_bit(sim_x, sim_y);
        for (dx = sim_x - 1; dx <= sim_x + 1; dx++)
            for (dy = sim_y - 1; dy <= sim_y + 1; dy++)
                if ((map_col_ptrs[dx][dy] & TILE_TYPEMASK) != FREEZ)
                    map_col_ptrs[dx][dy] =
                        ((ZONE_FLAGS | HOUSE) + grade + Rand(2)) | get_power_bit(dx, dy);
    }

    if (value < 0x10) {                                        /* remove a single house tile */
        adjust_rog(-1);
        i = 0;
        for (dx = sim_x - 1; dx <= sim_x + 1; dx++)
            for (dy = sim_y - 1; dy <= sim_y + 1; dy++, i++) {
                uint type = map_col_ptrs[dx][dy] & TILE_TYPEMASK;
                if (type >= HOUSE && type < RES_BUILD_BASE) {  /* a house tile */
                    map_col_ptrs[dx][dy] =
                        ((ZONE_FLAGS | RESBASE) + zone_fill_tile_order[i]) | get_power_bit(dx, dy);
                    return;
                }
            }
    }
}
