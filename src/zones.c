/*
 * zones.c - RCI zone handlers  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned residential / commercial / industrial zone tile processing plus the
 * per-tile population helpers.  Called from process_map_tile once per zone tile:
 * each adds the zone's population to the census, generates traffic toward its
 * demand type, and grows or shrinks the zone based on the R/C/I demand valve.
 *
 * Tile values use the TILE_TYPE enums.  Census counters use the (2026-07 corrected)
 * names res_pop/com_pop/ind_pop + res/com/ind_zone_count.  Sozobon C: int = 16-bit.
 *
 * The growth/shrink rolls use sim_rand_mix() - the simulation RNG's additive step over
 * g_sim_rng (byte-exact in src/asm/rng.s), matching the original DoResidential/DoCommercial/
 * DoIndustrial.  The +/-350 and +/-26380 constants are the Micropolis grow/shrink probability
 * thresholds (a demand score compared against a random value).
 */
#include "../include/simcity.h"

/* --------------------------------------------------- per-tile population helpers */

/* Population of a developed residential tile: 16, 24, 32 or 40. */
short res_tile_density(tile)
TILE_TYPE tile;
{
    return ((tile - RZB) / 9 & 3) * 8 + 0x10;
}

/* Population level (0..5) of a commercial tile by building size. */
short com_pop_level(tile)
TILE_TYPE tile;
{
    if (tile == COMCLR) return 0;             /* empty commercial zone */
    return ((tile - CZB) / 9) % 5 + 1;
}

/* Population level (0..4) of an industrial tile by building size. */
short ind_pop_level(tile)
TILE_TYPE tile;
{
    if (tile == INDCLR) return 0;             /* empty industrial zone */
    return ((tile - IZB) / 9 & 3) + 1;
}

/* NB: res_zone_pop (count houses in the 3x3 around an empty zone) was hand-written
   in 68000 assembly and lives in asm/zones.s, not here. */

/* ----------------------------------------------------------------- zone handlers */

/* Residential zone (DoResidential; the misnamed do_road_tile - roads are handled by
   do_road in map_scan).  Adds population, sends residents commuting, grows/shrinks. */
void do_road_tile(powered)
int powered;    /* truthy power flag, not 0/1: test zero/non-zero only - see check_power() */
{
    int pop, score;
    short traffic;

    res_zone_count++;
    pop = (cur_tile == FREEZ) ? res_zone_pop()          /* empty zone: houses nearby */
                              : res_tile_density(cur_tile);
    res_pop += pop;

    traffic = (sim_rand(35) < pop) ? make_traffic(0) : 1; /* commute (dest = residential) */
    if (traffic == -1) {                                /* no road route -> decline */
        build_zone(pop, eval_land_value());
        return;
    }
    if (cur_tile != FREEZ && (sim_rand_mix() & 7) != 0) /* re-evaluate on centre, else 1-in-8 */
        return;

    score = eval_residential() + g_res_valve;
    if (powered == 0) score = -500;                     /* unpowered zones decay */

    if (score > -350 && sim_rand_mix() < score - 26380) {          /* grow */
        if (pop == 0 && sim_rand(3) == 0) { set_road_traffic_tile(); return; }
        grow_residential(pop, eval_land_value());
        return;
    }
    if (score < 350 && score + 26380 < sim_rand_mix())             /* shrink */
        build_zone(pop, eval_land_value());
}

/* Commercial zone (DoCommercial).  Adds population, generates shopper traffic,
   grows/shrinks on the commercial demand valve. */
void do_commercial(powered)
int powered;    /* truthy power flag, not 0/1: test zero/non-zero only - see check_power() */
{
    short value = com_pop_level(cur_tile);
    short traffic;
    int score;

    com_zone_count++;
    com_pop += value;

    traffic = (sim_rand(5) < value) ? make_traffic(1) : 1;  /* dest = commercial */
    if (traffic == -1) {
        do_com_out(value, eval_land_value());
        return;
    }
    if ((sim_rand_mix() & 7) != 0) return;              /* 1-in-8 evaluate */

    score = eval_commercial(traffic) + g_com_valve;
    if (powered == 0) score = -500;

    if (traffic != 0 && score > -350 && sim_rand_mix() < score - 26380) {  /* grow */
        plop_com_zone(value, eval_land_value());
        return;
    }
    if (score < 350 && score + 26380 < sim_rand_mix())                     /* shrink */
        do_com_out(value, eval_land_value());
}

/* Industrial zone (DoIndustrial).  Animates the smokestacks, adds population, generates
   freight traffic, grows/shrinks on the industrial demand valve. */
void do_industrial(powered)
int powered;    /* truthy power flag, not 0/1: test zero/non-zero only - see check_power() */
{
    short value, traffic;
    int score;

    ind_zone_count++;
    draw_ind_smoke(powered);
    value = ind_pop_level(cur_tile);
    ind_pop += value;

    traffic = (sim_rand(5) < value) ? make_traffic(2) : 1;  /* dest = industrial */
    if (traffic == -1) {
        do_ind_out(value, sim_rand(1));
        return;
    }
    if ((sim_rand_mix() & 7) != 0) return;

    score = g_ind_valve + eval_industrial(traffic);
    if (powered == 0) score = -500;

    if (score > -350 && sim_rand_mix() < score - 26380) {          /* grow */
        plop_ind_zone(value, sim_rand(1));
        return;
    }
    if (score < 350 && score + 26380 < sim_rand_mix())             /* shrink */
        do_ind_out(value, sim_rand(1));
}

/* Count the developed residential house tiles in the 3x3 around the current zone centre
   (seeds an empty residential zone's starting population).  Frameless C - keeps its locals
   in registers, so it opens with movem rather than a LINK frame. */
int res_zone_pop()
{
    int count = 0, x, y;

    for (x = sim_x - 1; x <= sim_x + 1; x++)
        for (y = sim_y - 1; y <= sim_y + 1; y++) {
            uint t = map_col_ptrs[x][y] & TILE_TYPEMASK;
            if (t >= HOUSE && t <= HOUSE + 11)       /* the 12 populated house tiles */
                count++;
        }
    return count;
}
