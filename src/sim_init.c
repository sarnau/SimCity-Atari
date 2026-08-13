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
void reset_sim_state()
{
    static short g_sim_reset_flag;

    g_sim_rng[1] = Random();                         /* reseed from the hardware RNG */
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
void sim_init_newcity()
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
void sim_init_loadcity()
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
    g_tax_rate_accum = (short)((sim_clock % 48) * 7);   /* seed the tax-rate accumulator */

    memsetw(g_power_map, -1, 800);                   /* all tiles assumed powered until scanned */
    init_power_scan();
    init_scenario();
    road_effect = 0x20;
    fire_effect = 1000;
    police_effect = 1000;
}

/* Power every zone centre once at load: flat-scan the map and, for each tile carrying the zone
   bit, recompute whether it is powered.  Frameless C - no LINK frame. */
void init_power_scan()
{
    TILE_TYPE *p = map_col_ptrs[0];                   /* flat walk over sim_map */
    uint x;
    int y;

    for (x = 0; x < 120; x++) {
        if ((x & 0x3f) == 0x3f) task_yield(0);
        for (y = 0; y < 100; y++, p++)
            if (*p & TILE_ZONE) {
                sim_x = x;
                sim_y = y;
                g_cur_tile_raw = *p;
                update_tile_power();
            }
    }
}

/* Arm the active scenario's disaster + score timers from the selected scenario id. */
void init_scenario()
{
    static short scenario_disaster_wait[9] = {
    0, 2, 10, 5, 20, 3, 5, 5, 96
};
    static short scenario_score_wait[9] = {
    0, 1440, 240, 240, 480, 240, 480, 240, 480
};

    if (g_scenario_id > 8)
        g_scenario_id = SCENARIO_NONE;
    if (g_scenario_id == SCENARIO_NONE) {
        g_scenario_active = SCENARIO_NONE;
    } else {
        g_disaster_wait = scenario_disaster_wait[g_scenario_id];
        g_scenario_active = g_scenario_id;
        g_score_wait = scenario_score_wait[g_scenario_id];
    }
    g_disaster_event = g_scenario_active;
}

/* Full derived-state rebuild after a new/load city: run every scan once, mark all minimaps
   dirty, and evaluate the city, so real-time simulation resumes from a consistent state. */
void do_sim_init()
{
    int i;

    sim_frame();
    sim_reset_counters();
    map_scan();
    pop_density_scan();
    pollution_landvalue_scan();
    g_census_changed = 1;
    crime_scan();
    growth_rate_scan();
    smooth_police_effect();
    for (i = 0; i < 11; i++)
        g_new_map_flags[i] = 1;
    total_pop_census = 1;
    city_evaluation();
}

/* Top of the per-tick simulation dispatch: clear messages, then honour a pending pause (spin
   until unpaused) or a new-city / load-city request. */
void sim_control()
{
    clear_messages();
    if (sim_reinit_request & SIM_PAUSE) {
        sim_reinit_request &= ~SIM_PAUSE;
        while (sim_reinit_request == SIM_NONE)
            task_yield(1);
    }
    if (sim_reinit_request & SIM_NEWCITY)
        sim_init_newcity();
    if (sim_reinit_request & SIM_LOADCITY)
        sim_init_loadcity();
}

/* The simulation task (Micropolis Simulate): the endless real-time sim loop.  Each frame it
   ticks the clock, runs the full map scan, and - on a rotating schedule keyed by a 0..0x3ff
   frame counter and the sim speed - the census/history/tax/decay/overlay scans, then the
   disaster roll, and finally throttles to the selected speed.  A pending new/load-city request
   (sim_reinit_request) restarts the frame from the top after re-initialising.  The per-step
   `continue` checks are the original's "abort this frame and restart" on a reinit request. */
void sim_task()
{
    static short pop_density_scan_period[4] = {
    1, 1, 1, 5
};
    static short pollution_scan_period[4] = {
    1, 1, 3, 17
};
    static short crime_scan_period[4] = {
    1, 1, 4, 18
};
    static short growth_scan_period[4] = {
    1, 1, 5, 19
};
    static short police_scan_period[4] = {
    1, 1, 6, 20
};

    uint frame;
    long ticks_slow, ticks_avg;

    if (g_is_pal == 0) { ticks_slow = 0x43; ticks_avg = 0x26; }   /* 60 Hz NTSC */
    else               { ticks_slow = 0x38; ticks_avg = 0x20; }   /* 50 Hz PAL  */

    g_sim_task_id = task_current_task_index();
    while (g_main_task_id == -1)
        task_yield(2);

    frame = 0x401;
    for (;;) {
        SIM_SPEED speed;

        do {                                             /* clock tick + reinit handling */
            if (++frame > 0x3ff) frame = 0;
            if (sim_reinit_request != SIM_NONE) {
                sim_control();
                do_sim_init();
                frame = 0;
            }
            sim_clock++;
            g_tax_rate_accum += g_city_tax;
            if ((frame & 1) == 0) { sim_frame(); task_yield(0); }
        } while (sim_reinit_request != SIM_NONE);

        sim_reset_counters(); task_yield(0);
        map_scan();           task_yield(0);
        if (sim_reinit_request != SIM_NONE) continue;

        if (sim_clock % 4 == 0) { update_history_10yr(); city_evaluation(); task_yield(0); }
        if (sim_reinit_request != SIM_NONE) continue;

        if (sim_clock % 0x30 == 0) { update_history_120yr(); task_yield(0); }
        if (sim_reinit_request != SIM_NONE) continue;

        if (sim_clock % 0x30 == 0) {                      /* yearly: collect tax */
            if (sim_reinit_request & (SIM_LOADCITY | SIM_NEWCITY)) continue;
            collect_tax(); task_yield(0);
        }
        if (sim_reinit_request != SIM_NONE) continue;

        if (frame % 5 == 0) { decay_rate_of_growth(); task_yield(0); }
        if (sim_reinit_request != SIM_NONE) continue;

        decay_traffic(); task_yield(0);
        g_new_map_flags[4] = 1; g_new_map_flags[0] = 1;
        g_new_map_flags[2] = 1; g_new_map_flags[10] = 1;
        if (sim_reinit_request != SIM_NONE) continue;

        detect_city_problems();
        g_census_changed = 0;
        speed = g_sim_speed & SIM_SPEED_FAST;            /* 0..3 index into the *_scan_period tables */
        if (frame % pop_density_scan_period[speed] == 0) {
            pop_density_scan(); g_new_map_flags[1] = 1; g_census_changed = 1; task_yield(0);
        }
        if (sim_reinit_request != SIM_NONE) continue;
        if (frame % pollution_scan_period[speed] == 0) { pollution_landvalue_scan(); task_yield(0); }
        if (sim_reinit_request != SIM_NONE) continue;
        if (frame % crime_scan_period[speed] == 0) { crime_scan(); task_yield(0); }
        if (sim_reinit_request != SIM_NONE) continue;
        if (frame % growth_scan_period[speed] == 0) { growth_rate_scan(); task_yield(0); }
        if (sim_reinit_request != SIM_NONE) continue;
        if (frame % police_scan_period[speed] == 0) { smooth_police_effect(); task_yield(0); }
        if (sim_reinit_request != SIM_NONE) continue;

        do_disasters();
        if (sim_reinit_request != SIM_NONE) continue;

        if (g_sim_speed == SIM_SPEED_PAUSE) {            /* throttle to the selected speed */
            while (g_sim_speed == SIM_SPEED_PAUSE && sim_reinit_request == SIM_NONE)
                task_yield(10);
        } else if (g_sim_speed == SIM_SPEED_SLOW) {
            task_yield(ticks_slow);
        } else if (g_sim_speed == SIM_SPEED_AVERAGE) {
            task_yield(ticks_avg);
        }
        /* SIM_SPEED_FAST: no delay - run flat out */
    }
}
