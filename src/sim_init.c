/*
 * sim_init.c - Simulation reset / new-city / load-city init  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile.  These are C, but Sozobon omits the LINK frame for a
 * void, no-parameter function, so they open without one.  reset_sim_state wipes all the runtime
 * state and overlay maps; sim_init_newcity / sim_init_loadcity bring the engine up for a fresh
 * or loaded city.  A few external-market values are Motorola FFP floats stored as longs (shown
 * as the raw FFP bit pattern with the decoded value in a comment).  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Reset all runtime simulation state and clear every overlay map (new game / load). */
void reset_sim_state(void)
{
    g_rand_state = xbios(Random);                    /* reseed from the hardware RNG */
    compute_history_scale();
    road_effect = 0x20;
    police_effect = 1000;
    fire_effect = 1000;
    city_score = 500;
    g_city_dirty = NO;
    g_sim_reset_flag = 0;
    g_message = MSG_NONE;
    road_fund_cost = 0;
    police_fund_cost = 0;
    fire_fund_cost = 0;
    memsetw(g_sprite_frame, 0, 9);                   /* all sprites off */
    g_disaster_event = SCENARIO_NONE;
    budget_pending = 0;

    memset((char *)pop_density_ptrs[0],     0, 3000);    /* the five 60x50 overlays */
    memset((char *)traffic_density_ptrs[0], 0, 3000);
    memset((char *)pollution_ptrs[0],       0, 3000);
    memset((char *)land_value_ptrs[0],      0, 3000);
    memset((char *)crime_ptrs[0],           0, 3000);
    memset((char *)g_terrain_ptrs[0],       0, 750);     /* the 30x25 terrain map */

    memsetw(g_rate_of_growth[0],  0, 195);               /* the six 15x13 coverage maps */
    memsetw(g_fire_map[0],        0, 195);
    memsetw(g_police_map[0],      0, 195);
    memsetw(g_police_map_view[0], 0, 195);
    memsetw(g_fire_map_view[0],   0, 195);
    memsetw(g_com_rate_map[0],    0, 195);
}

/* Bring the engine up for a brand-new (generated) city: clear the history and RCI state. */
void sim_init_newcity(void)
{
    sim_reinit_request &= ~SIM_NEWCITY;
    task_yield(0);
    init_funding_levels();

    memsetw(hist_res, 0, 240);
    memsetw(hist_com, 0, 240);
    memsetw(hist_ind, 0, 240);
    memsetw(hist_crime, 0, 240);
    memsetw(hist_pollution, 0, 240);
    memsetw(hist_money, 0x80, 240);                  /* money history baseline = 128 */

    g_crime_ramp = 0;
    g_pollution_ramp = 0;
    total_pop_census = 0;
    g_res_valve = 0;
    g_com_valve = 0;
    g_ind_valve = 0;
    g_res_cap = NO;
    g_com_cap = NO;
    g_ind_cap = NO;
    gfloat_ext_market = 0xC0000043;                  /* FFP 6.0 - starting external market */
    g_disaster_event = SCENARIO_NONE;
    g_scenario_active = SCENARIO_NONE;
    power_stack_num = 0;
    pop_density_scan();
    g_census_changed = 1;
}

/* Bring the engine up for a loaded city: restore the saved census/valves/averages, sanitise
   the difficulty/class/score, rebuild the power map and re-run any active scenario. */
void sim_init_loadcity(void)
{
    sim_reinit_request &= ~SIM_LOADCITY;
    task_yield(0);

    gfloat_ext_market = fp_itof(misc_state.ext_market);
    res_pop = misc_state.total_pop;
    com_pop = misc_state.res_pop;
    ind_pop = misc_state.comind_pop;
    g_res_valve = misc_state.res_valve;
    g_com_valve = misc_state.com_valve;
    g_ind_valve = misc_state.ind_valve;
    g_crime_ramp = misc_state.crime_ramp;
    g_pollution_ramp = misc_state.pollution_ramp;
    g_landvalue_average = misc_state.landvalue_avg;
    g_crime_average = misc_state.crime_avg;
    g_pollution_average = misc_state.pollution_avg;
    g_game_level = misc_state.game_level;

    if (sim_clock < 0) sim_clock = 0;
    if (gfloat_ext_market == 0) gfloat_ext_market = 0x80000043;   /* FFP 4.0 fallback */
    if (misc_state.game_level > GAME_LEVEL_HARD || misc_state.game_level < GAME_LEVEL_EASY)
        g_game_level = GAME_LEVEL_EASY;

    init_funding_levels();
    city_class = misc_state.city_class;
    city_score = misc_state.city_score;
    if (misc_state.city_class > 5 || misc_state.city_class < 0) city_class = 0;
    if (misc_state.city_score > 999 || misc_state.city_score < 1) city_score = 500;

    g_res_cap = NO;
    g_com_cap = NO;
    g_ind_cap = NO;
    g_tax_rate_accum = (short)(lrem(sim_clock, 48) * 7);   /* seed the tax-rate accumulator */

    memsetw(g_power_map, -1, 800);                   /* all tiles assumed powered until scanned */
    init_power_scan();
    init_scenario();
    road_effect = 0x20;
    fire_effect = 1000;
    police_effect = 1000;
}
