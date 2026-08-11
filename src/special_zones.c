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
 * Tile values use the TILE_TYPE / TILE_FLAGS enums.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Two animation tiles SimCity stamps that aren't in the TILE_TYPE enum yet. */
#define FOOTBALLGAME2  0x3ac    /* 2nd football-field animation tile (FOOTBALLGAME1 + 8) */
#define NUCLEARSWIRL   0x3b8    /* nuclear-reactor swirl animation tile                  */

/* Full tile-words (flags | type) the zones write into the map. */
#define RADAR_STATIC (TILE_CONDUCT | TILE_BURNABLE | RADAR)                            /* 0x62c7 */
#define RADAR_ANIM   (TILE_POWERED | TILE_CONDUCT | TILE_BURNABLE | TILE_ANIM | RADAR0)/* 0xeb40 */
#define FOOTBALL_L   (TILE_POWERED | TILE_ANIM | FOOTBALLGAME1)                        /* 0x8ba4 */
#define FOOTBALL_R   (TILE_POWERED | TILE_ANIM | FOOTBALLGAME2)                        /* 0x8bac */
#define NUKE_ANIM    (TILE_POWERED | TILE_CONDUCT | TILE_ANIM | NUCLEARSWIRL)          /* 0xcbb8 */

/* One cell of an 8x8-tile coverage map (fire/police/rate-of-growth): indexed [block_x][block_y]. */
#define COVERAGE(map, bx, by)  ((map)[bx][by])

/* Fire damage to the zone whose centre is (x,y): tank its growth rate, then flag every
   developed tile of the zone footprint bulldozable so the fire can reduce it to rubble. */
void fire_zone(x, y, tile)
int x;
int y;
TILE_TYPE tile;
{
    int size, dx, dy;

    COVERAGE(g_rate_of_growth, x >> 3, y >> 3) -= 20;

    if      ((tile & TILE_TYPEMASK) < PORTBASE) size = 3;   /* ordinary 3x3 zone      */
    else if ((tile & TILE_TYPEMASK) == AIRPORT) size = 6;   /* airport is 6x6         */
    else                                        size = 5;   /* port/power/stadium 5x5 */

    for (dx = 0; dx < size; dx++)
        for (dy = 0; dy < size; dy++) {
            TILE_TYPE *t = &map_col_ptrs[x - 1 + dx][y - 1 + dy];
            if ((*t & TILE_TYPEMASK) > 0x3f)                /* skip water/rubble/fire */
                *t |= TILE_BULLDOZABLE;
        }
}

/* Per-tick handler for the tile at the centre of a special zone (cur_tile is its type,
   powered says whether it has power). */
void do_special_zone(powered)
int powered;
{
    short effect;

    if (cur_tile == PORT) {
        seaport_count++;
        if ((sim_clock & 7) == 0) draw_zone_area(PORT, 4);
        if (g_sprite_frame[4] == 0 && powered)          /* slot 4 = ship */
            spawn_ship();

    } else if (cur_tile == AIRPORT) {
        airport_count++;
        if ((sim_clock & 7) == 0) draw_zone_area(AIRPORT, 6);
        if (powered == 0)
            map_col_ptrs[sim_x + 1][sim_y - 1] = RADAR_STATIC;   /* radar dish idle */
        else if ((map_col_ptrs[sim_x + 1][sim_y - 1] & TILE_TYPEMASK) == RADAR)
            map_col_ptrs[sim_x + 1][sim_y - 1] = RADAR_ANIM;     /* start it spinning */
        if (powered)
            gen_airport_sprites();

    } else if (cur_tile == POWERPLANT) {
        coal_plant_count++;
        if ((sim_clock & 0xf) == 0) draw_zone_area(POWERPLANT, 4);
        push_power_stack();                              /* seed the power flood */
        draw_special_anim_tiles(sim_x, sim_y);

    } else if (cur_tile == FIRESTATION) {
        fire_station_count++;
        if ((sim_clock & 7) == 0) draw_zone_area(FIRESTATION, 3);
        effect = powered ? fire_effect : fire_effect >> 1;   /* unpowered = half strength */
        if (find_perimeter_road() == 0) effect >>= 1;        /* no road access = half again */
        COVERAGE(g_fire_map, sim_x >> 3, sim_y >> 3) += effect;

    } else if (cur_tile == POLICESTATION) {
        police_station_count++;
        if ((sim_clock & 7) == 0) draw_zone_area(POLICESTATION, 3);
        effect = powered ? police_effect : police_effect >> 1;
        if (find_perimeter_road() == 0) effect >>= 1;
        COVERAGE(g_police_map, sim_x >> 3, sim_y >> 3) += effect;

    } else if (cur_tile == STADIUM) {
        stadium_count++;
        if ((sim_clock & 0xf) == 0) draw_zone_area(STADIUM, 4);
        if (powered && (sim_clock & 0x1f) == 0) {            /* kick off a football game */
            draw_stadium_tiles(FULLSTADIUM);
            map_col_ptrs[sim_x + 1][sim_y]     = FOOTBALL_L;
            map_col_ptrs[sim_x + 1][sim_y + 1] = FOOTBALL_R;
        }

    } else if (cur_tile == FULLSTADIUM) {
        stadium_count++;
        if ((sim_clock & 7) == 0) draw_stadium_tiles(STADIUM);   /* game over, back to empty */

    } else if (cur_tile == NUCLEAR) {
        /* random meltdown chance scaled by difficulty */
        if (Rand(meltdown_chance_by_level[g_game_level]) == 0 && g_disasters_disabled == NO) {
            do_meltdown(sim_x, sim_y);
        } else {
            nuclear_plant_count++;
            if ((sim_clock & 7) == 0) draw_zone_area(NUCLEAR, 4);
            push_power_stack();
            map_col_ptrs[sim_x][sim_y + 1] = NUKE_ANIM;      /* reactor swirl */
        }
    }
}

/* Per-tick handler for a church or hospital zone centre: count it, animate periodically, and -
   once the city has outgrown its need for one - occasionally let it decay away.  Frameless C. */
void do_service_zone()
{
    if (cur_tile == CHURCH) {
        church_count++;
        if ((sim_clock & 0xf) == 0) draw_zone_area(CHURCH, 3);
        if (g_need_church == -1 && Rand(20) == 0)
            drop_service_effect(RESBASE);
    } else if (cur_tile == HOSPITAL) {
        hospital_count++;
        if ((sim_clock & 0xf) == 0) draw_zone_area(HOSPITAL, 3);
        if (g_need_hospital == -1 && Rand(20) == 0)
            drop_service_effect(RESBASE);
    }
}

/* Drop a needed church or hospital: when the city wants one (g_need_* > 0) stamp its 3x3
   building over the current tile and clear the need.  (Ghidra misnamed this
   set_road_traffic_tile; it has nothing to do with roads.)  Frameless C - no LINK frame. */
void set_road_traffic_tile()
{
    if (g_need_church > 0) {
        drop_service_effect(CHURCH - 4);             /* top-left of the 3x3 church */
        g_need_church = 0;
    } else if (g_need_hospital > 0) {
        drop_service_effect(HOSPITAL - 4);           /* top-left of the 3x3 hospital */
        g_need_hospital = 0;
    }
}
