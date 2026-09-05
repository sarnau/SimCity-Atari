/*
 * sim_init.c - Simulation reset / new-city / load-city init  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile.  These are C, but Sozobon omits the LINK frame for a
 * void, no-parameter function, so they open without one.  reset_sim_state wipes all the runtime
 * state and overlay maps; sim_init_newcity / init_loadcity_sim bring the engine up for a fresh
 * or loaded city.  A few external-market values are Motorola FFP floats stored as longs (shown
 * as the raw FFP bit pattern with the decoded value in a comment).  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"


/* The commons this object owns, in the order the shipped binary allocates them.
   Sozobon LD gives a common its address where it is FIRST MENTIONED, and a module
   emits its own commons ahead of every symbol it references - so a definition here,
   in address order, is what puts this run where the original has it.  In data_bss.c
   (the last object) they would have been ordered by whoever referenced them first. */
BOOL g_census_changed;
short g_unpowered_zone_count;
short g_powered_zone_count_x73588;
SIM_CTRL sim_reinit_request;
long sim_clock;
short g_city_tax;
short g_tax_rate_accum;
BOOL g_new_map_flags[11];
short total_pop_census;
TILE_TYPE * map_col_ptrs[120];
short sim_x;
short sim_y;
TILE_TYPE g_cur_tile_raw;
byte * densi_ptrs_tra[60];
short g_rate_of_growth[15][13];
short hist_res[240];
short hist_com[240];
short hist_ind[240];
short hist_crime[240];
short hist_pollution[240];
short hist_money[240];
short g_res_valve;
short g_com_valve;
short g_ind_valve;
BOOL g_res_cap;
BOOL g_com_cap;
BOOL g_ind_cap;
SCENARIO_ID g_event_disaster;
SCENARIO_ID g_sce2_active;
short power_stack_num;
CITY_MISC misc_state;
short res_pop;
short com_pop;
short ind_pop;
short g_landvalue_average;
short g_average_crime;
short g_pol3_average;
GAME_LEVEL g_game_level;
short city_class;
short city_score;
short g_power_map[800];
short road_effect;
short fire_effect;
short police_effect;
BOOL budget_pending;
BOOL census_busy;
long g_tax_fund;
SCENARIO_ID g_scenario_id;
short g_disaster_wait;
short g_score_wait;
short g_prev_total_pop;
short g_rci_valves_changed;
short fire_count;
short road_total;
short rail_total;
short zone_count_res;
short com_zone_count;
short ind_zone_count;
short church_count;
short hospital_count;
short station_count_police;
short fire_station_count;
short stadium_count;
short coal_plant_count;
short nuclear_plant_count;
short seaport_count;
short airport_count;
short g_fire_map[15][13];
short g_police_map[15][13];
short g_res_10yr_max_hist;
short g_com_10yr_max_hist;
short g_ind_10yr_max_hist;
short g_hist_10yr_max;
short g_cash_flow;
BOOL g_changed_x74fe8_census;
short g_need_church;
short g_hospital_need;
short g_res_hist_max_120yr;
short g_com_hist_max_120yr;
short g_ind_hist_max_120yr;
short g_max_120yr_hist;
long fund_cost_police;
long fire_fund_cost;
long road_fund_cost;
long g_road_fund_spent;
long g_pol2_spent;
long g_fund_spent_fire;
long g_tot2_count;
long g_zone_count_powered;
TILE_TYPE cur_tile;
short g_frame_sprite[9];

SIM_SPEED g_sim_speed = SIM_SPEED_AVERAGE;   /* 0x57e64, first of SIM_INIT.O */

/* SIM_INIT's own .bss - see the note at the head of data_bss.c: these two sit at 0x6d93a,
   below the commons line, so they belong to this object and not to data_bss.c. */
static short g_crime_ramp;	/* 0x0006d93a */
static short g_pollution_ramp;	/* 0x0006d93c */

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

    register short speed;                            /* d3 */
    register short unused;                           /* d4 - saved, never used */
    register short frame;                            /* d5 */
    register long ticks_slow;                        /* d6 */
    register long ticks_avg;                         /* d7 */

    if (g_is_pal != 0) { ticks_slow = 0x38; ticks_avg = 0x20; }   /* 50 Hz PAL  */
    else               { ticks_slow = 0x43; ticks_avg = 0x26; }   /* 60 Hz NTSC */

    g_sim_task_id = task_current_task_index();
    while (g_main_task_id == -1)
        task_yield(2L);

    frame = 0x401;
    for (;;) {
        do {                                             /* clock tick + reinit handling */
            if (++frame > 0x3ff) frame = 0;
            if (sim_reinit_request != SIM_NONE) {
                sim_control();
                do_sim_init();
                frame = 0;
            }
            sim_clock++;
            g_tax_rate_accum += g_city_tax;
            if (!(frame & 1)) { sim_frame(); task_yield(0L); }
        } while (sim_reinit_request != SIM_NONE);

        sim_reset_counters(); task_yield(0L);
        map_scan();           task_yield(0L);
        if (sim_reinit_request != SIM_NONE) continue;

        if (sim_clock % 4 == 0) { history_10yr_update(); city_evaluation(); task_yield(0L); }
        if (sim_reinit_request != SIM_NONE) continue;

        if (sim_clock % 0x30 == 0) { histo_120yr_upd(); task_yield(0L); }
        if (sim_reinit_request != SIM_NONE) continue;

        if (sim_clock % 0x30 == 0) {                      /* yearly: collect tax */
            if (sim_reinit_request & (SIM_LOADCITY | SIM_NEWCITY)) continue;
            collect_tax(); task_yield(0L);
        }
        if (sim_reinit_request != SIM_NONE) continue;

        if (frame % 5 == 0) { decay_rate_of_growth(); task_yield(0L); }
        if (sim_reinit_request != SIM_NONE) continue;

        decay_traffic(); task_yield(0L);
        g_new_map_flags[4] = 1; g_new_map_flags[0] = 1;
        g_new_map_flags[2] = 1; g_new_map_flags[10] = 1;
        if (sim_reinit_request != SIM_NONE) continue;

        detect_city_problems();
        g_census_changed = 0;
        speed = g_sim_speed & 3;                         /* 0..3 index into the *_scan_period tables */
        if (frame % pop_density_scan_period[speed] == 0) {
            pop_density_scan(); g_new_map_flags[1] = 1; g_census_changed = 1; task_yield(0L);
        }
        if (sim_reinit_request != SIM_NONE) continue;
        if (frame % pollution_scan_period[speed] == 0) { landvalue_scan_pollution(); task_yield(0L); }
        if (sim_reinit_request != SIM_NONE) continue;
        if (frame % crime_scan_period[speed] == 0) { crime_scan(); task_yield(0L); }
        if (sim_reinit_request != SIM_NONE) continue;
        if (frame % growth_scan_period[speed] == 0) { growth_rate_scan(); task_yield(0L); }
        if (sim_reinit_request != SIM_NONE) continue;
        if (frame % police_scan_period[speed] == 0) { effect_smooth_police(); task_yield(0L); }
        if (sim_reinit_request != SIM_NONE) continue;

        do_disasters();
        if (sim_reinit_request != SIM_NONE) continue;

        switch (g_sim_speed) {                           /* throttle to the selected speed */
        case SIM_SPEED_PAUSE:
            while (g_sim_speed == SIM_SPEED_PAUSE && sim_reinit_request == SIM_NONE)
                task_yield(10L);
            break;
        case SIM_SPEED_SLOW:
            task_yield(ticks_slow);
            break;
        case SIM_SPEED_AVERAGE:
            task_yield(ticks_avg);
            break;
        case SIM_SPEED_FAST:                             /* no delay - run flat out */
            break;
        default:                                         /* the original hangs
                                                            here: `bra .' */
            for (;;)
                ;
        }
    }
}

void do_sim_init()
{
    register int i;

    sim_frame();
    sim_reset_counters();
    map_scan();
    pop_density_scan();
    landvalue_scan_pollution();
    g_census_changed = 1;
    crime_scan();
    growth_rate_scan();
    effect_smooth_police();
    for (i = 0; i < 11; i++)
        g_new_map_flags[i] = 1;
    total_pop_census = 1;
    city_evaluation();
}

/* Bring the engine up for a loaded city: restore the saved census/valves/averages, sanitise
   the difficulty/class/score, rebuild the power map and re-run any active scenario. */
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
        init_loadcity_sim();
}

/* Power every zone centre once at load: flat-scan the map and, for each tile carrying the zone
   bit, recompute whether it is powered.  Frameless C - no LINK frame. */
void init_power_scan()
{
    register TILE_TYPE *p;                                     /* a3 */
    register int x;                                            /* d3 - signed */
    register int y;                                            /* d4 */
    register TILE_TYPE t;                                      /* d5 */

    p = map_col_ptrs[0];                                       /* flat walk over sim_map */
    for (x = 0; x < 120; x++) {
        if ((x & 0x3f) == 0x3f) task_yield(0L);
        for (y = 0; y < 100; y++) {
            t = *p++;
            if (t & TILE_ZONE) {
                sim_x = x;
                sim_y = y;
                g_cur_tile_raw = t;
                updat6_power();
            }
        }
    }
}

void decay_traffic()
{
    register byte *p;                                /* a3 */
    register int i;                                  /* d3 */
    register short v;                                /* d4 */

    p = densi_ptrs_tra[0];
    for (i = 0; i < 3000; i++, p++) {
        if ((i & 0x7f) == 0x7f) task_yield(0L);
        v = *p;
        if (v != 0) {
            if (v > 24) {                            /* one store: a ternary, not if/else */
                *p = (v > 200) ? v - 34 : v - 24;
            } else {
                *p = 0;
            }
        }
    }
}

/* Full derived-state rebuild after a new/load city: run every scan once, mark all minimaps
   dirty, and evaluate the city, so real-time simulation resumes from a consistent state. */
void decay_rate_of_growth()
{
    short *p = g_rate_of_growth[0];      /* a frame long, not a register */
    register int i;                      /* d3 */
    register short v;                    /* d4 */

    for (i = 0; i < 15 * 13; i++, p++) {
        if ((i & 0x1f) == 0x1f)
            task_yield(0L);
        v = *p;
        if (v > 0) {
            (*p)--;
            if (v > 200) *p = 200;
        } else if (v < 0) {
            (*p)++;
            if (v < -200) *p = -200;
        }
    }
}

/* Top of the per-tick simulation dispatch: clear messages, then honour a pending pause (spin
   until unpaused) or a new-city / load-city request. */
/* Bring the engine up for a brand-new (generated) city: clear the history and RCI state. */
void sim_init_newcity()
{
    register short unused;      /* the original saves d3 and never uses it */
    register short zero;

    sim_reinit_request &= ~SIM_NEWCITY;
    task_yield(0L);
    zero = 0;
    init_funding_levels();

    memsetw(hist_res, zero, 240);
    memsetw(hist_com, zero, 240);
    memsetw(hist_ind, zero, 240);
    memsetw(hist_crime, zero, 240);
    memsetw(hist_pollution, zero, 240);
    memsetw(hist_money, 0x80, 240);                  /* money history baseline = 128 */

    g_crime_ramp = zero;
    g_pollution_ramp = zero;
    total_pop_census = zero;
    g_res_valve = zero;
    g_com_valve = zero;
    g_ind_valve = zero;
    g_res_cap = zero;
    g_com_cap = zero;
    g_ind_cap = zero;
    gfloat_ext_market = 0xC0000043;                  /* FFP 6.0 - starting external market */
    g_event_disaster = SCENARIO_NONE;                /* literal 0: the original clears these */
    g_sce2_active = SCENARIO_NONE;
    power_stack_num = zero;
    pop_density_scan();
    g_census_changed = 1;
}

/* The simulation task (Micropolis Simulate): the endless real-time sim loop.  Each frame it
   ticks the clock, runs the full map scan, and - on a rotating schedule keyed by a 0..0x3ff
   frame counter and the sim speed - the census/history/tax/decay/overlay scans, then the
   disaster roll, and finally throttles to the selected speed.  A pending new/load-city request
   (sim_reinit_request) restarts the frame from the top after re-initialising.  The per-step
   `continue` checks are the original's "abort this frame and restart" on a reinit request. */


void init_loadcity_sim()
{
    sim_reinit_request &= ~SIM_LOADCITY;
    task_yield(0L);

    gfloat_ext_market = fpltof((long)misc_state.ext_market);
    res_pop = misc_state.total_pop;
    com_pop = misc_state.res_pop;
    ind_pop = misc_state.comind_pop;
    g_res_valve = misc_state.res_valve;
    g_com_valve = misc_state.com_valve;
    g_ind_valve = misc_state.ind_valve;
    g_crime_ramp = misc_state.crime_ramp;
    g_pollution_ramp = misc_state.pollution_ramp;
    g_landvalue_average = misc_state.landvalue_avg;
    g_average_crime = misc_state.crime_avg;
    g_pol3_average = misc_state.pollution_avg;
    g_game_level = misc_state.game_level;

    if (sim_clock < 0) sim_clock = 0;
    if (gfloat_ext_market == 0) gfloat_ext_market = 0x80000043;   /* FFP 4.0 fallback */
    if (g_game_level > GAME_LEVEL_HARD || g_game_level < GAME_LEVEL_EASY)
        g_game_level = GAME_LEVEL_EASY;

    init_funding_levels();
    city_class = misc_state.city_class;
    city_score = misc_state.city_score;
    if (city_class > 5 || city_class < 0) city_class = 0;
    if (city_score > 999 || city_score < 1) city_score = 500;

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

void init_funding_levels()
{
    eval_init();
    road_effect   = 0x20;
    police_effect = 1000;
    fire_effect   = 1000;
    budget_pending = 0;
    census_busy    = 0;
    g_tax_fund     = 0;
    if (g_game_level > GAME_LEVEL_HARD || g_game_level < GAME_LEVEL_EASY)
        g_game_level = GAME_LEVEL_EASY;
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
    if (g_scenario_id != SCENARIO_NONE) {
        g_event_disaster = g_scenario_id;            /* everything indexes off this copy */
        g_disaster_wait = scenario_disaster_wait[g_event_disaster];
        g_sce2_active = g_event_disaster;
        g_score_wait = scenario_score_wait[g_event_disaster];
    } else {
        g_event_disaster = SCENARIO_NONE;
        g_sce2_active = SCENARIO_NONE;
    }
}

void pack_misc_state()
{
    misc_state.ext_market   = (short)fpftol(gfloat_ext_market);   /* FFP -> int */
    misc_state.total_pop    = res_pop;
    misc_state.res_pop      = com_pop;
    misc_state.comind_pop   = ind_pop;
    misc_state.res_valve    = g_res_valve;
    misc_state.com_valve    = g_com_valve;
    misc_state.ind_valve    = g_ind_valve;
    misc_state.crime_ramp   = g_crime_ramp;
    misc_state.pollution_ramp = g_pollution_ramp;
    misc_state.landvalue_avg  = g_landvalue_average;
    misc_state.crime_avg    = g_average_crime;
    misc_state.pollution_avg = g_pol3_average;
    misc_state.game_level   = g_game_level;
    misc_state.city_class   = city_class;
    misc_state.city_score   = city_score;
}

/* FFP constants (Motorola Fast Floating Point bit patterns, kept as longs -
   the original passes them straight to the FPLIB entry points). */
#define FFP_0        0L
#define FFP_1        0x80000041L        /* 1.0   */
#define FFP_0_02     0xA3D70A3BL        /* 0.02  */
#define FFP_1_3      0xA6666641L        /* 1.3   */
#define FFP_3_7      0xECCCCC42L        /* 3.7   */
#define FFP_2        0x80000042L        /* 2.0   */
#define FFP_5        0xA0000043L        /* 5.0   */
#define FFP_600      0x9600004AL        /* 600.0 */
#define FFP_2000     0xFA00004BL        /* 2000.0  */
#define FFP_N2000    0xFA0000CBL        /* -2000.0 */
#define FFP_1500     0xBB80004BL        /* 1500.0  */
#define FFP_N1500    0xBB8000CBL        /* -1500.0 */
#define FFP_0_98     0xFAE14740L        /* 0.98 */
#define FFP_1_1      0x8CCCCD41L        /* 1.1  */
#define FFP_1_2      0x99999941L        /* 1.2  */

/* 2% birth rate.  Spelled as a quotient the compiler folds: this hcc turns
   the decimal ".02" into a3d70b3b, one ulp above the a3d70a3b the original
   holds - which is exactly what folding 1.0/50.0 yields. */
#define BIRTH_RATE   (1.0/50.0)

void sim_frame()
{
    static short tax_demand_table[21] = {
    200, 150, 120, 100, 80, 50, 30, 0, -10, -40, -100, -150, -200, -250, -300, -350,
    -400, -450, -500, -550, -600
};

    float employment;                   /* jobs available per resident        */
    float migration;                    /* residents drawn in by those jobs   */
    float births;                       /* 2% natural growth                  */
    float labor;                        /* labour per existing job, 0..1.3    */
    float market;                       /* internal market size               */
    float r, c, ind;                    /* demand ratios, then valve deltas   */
    float t;                            /* scratch: job counts, level factor  */
    float norm_res;                     /* residential population, /8 scale   */
    float proj_res, proj_com, proj_ind; /* projected populations              */
    float t2;
    register short i;

    census_busy = 1;
    pack_misc_state();                              /* snapshot game state for saving */
    census_busy = 0;

    norm_res = (float)(res_pop >> 3);
    g_prev_total_pop = total_pop_census;
    total_pop_census = (int)(norm_res + (float)com_pop + (float)ind_pop);

    /* jobs (commercial+industrial, last month) available per resident */
    if (norm_res)
        employment = (float)(hist_com[1] + hist_ind[1]) / norm_res;
    else
        employment = 1.0;

    /* projected residents = current + migration (jobs pull) + a 2% birth rate */
    migration = norm_res * (employment - 1.0);
    births    = norm_res * BIRTH_RATE;
    proj_res  = norm_res + migration + births;

    /* available labour per existing job, clamped to 0..1.3 */
    t = (float)(hist_com[1] + hist_ind[1]);
    if (t)
        labor = (float)hist_res[1] / t;
    else
        labor = 1.0;
    if (labor > 1.3) labor = 1.3;
    if (labor < 0.0) labor = 0.0;

    /* the binary sums the last two years of R+C+I history here and discards it */
    for (i = 0; i < 2; i++)
        t = (float)(hist_res[i] + hist_com[i] + hist_ind[i]);

    /* projected commercial pop from the internal-market size */
    market   = (norm_res + (float)com_pop + (float)ind_pop) / 3.7;
    proj_com = market * labor;

    i = g_game_level;                               /* industry factor by difficulty */
    t = 1.0;
    switch (i) {
    case 0: t = 1.2;  break;
    case 1: t = 1.1;  break;
    case 2: t = 0.98; break;
    }

    proj_ind = (float)ind_pop * labor * t;
    if (proj_ind < 5.0) proj_ind = 5.0;

    /* demand = projected / current population, each capped at 2.0 */
    if (norm_res)
        r = proj_res / norm_res;
    else
        r = 1.3;
    if (com_pop != 0)
        c = proj_com / (float)com_pop;
    else
        c = proj_com;
    if (ind_pop != 0)
        ind = proj_ind / (float)ind_pop;
    else
        ind = proj_ind;

    if (r > 2.0)   r = 2.0;
    if (c > 2.0)   c = 2.0;
    if (ind > 2.0) ind = 2.0;

    /* tax (plus difficulty) drags demand down via the lookup table */
    i = g_city_tax + g_game_level;
    if (i > 20) i = 20;

    r   = (r - 1.0) * 600.0 + (float)tax_demand_table[i];
    c   = (c - 1.0) * 600.0 + (float)tax_demand_table[i];
    ind = (ind - 1.0) * 600.0 + (float)tax_demand_table[i];

    /* nudge each valve by its delta while it stays inside the limit */
    if (r > 0.0 && (float)g_res_valve < 2000.0)    g_res_valve += (int)r;
    if (r < 0.0 && (float)g_res_valve > -2000.0)   g_res_valve += (int)r;
    if (c > 0.0 && (float)g_com_valve < 1500.0)    g_com_valve += (int)c;
    if (c < 0.0 && (float)g_com_valve > -1500.0)   g_com_valve += (int)c;
    if (ind > 0.0 && (float)g_ind_valve < 1500.0)  g_ind_valve += (int)ind;
    if (ind < 0.0 && (float)g_ind_valve > -1500.0) g_ind_valve += (int)ind;

    /* hard-clamp the valves to their ranges */
    if ((float)g_res_valve > 2000.0)  g_res_valve = 2000;
    if ((float)g_res_valve < -2000.0) g_res_valve = -2000;
    if ((float)g_com_valve > 1500.0)  g_com_valve = 1500;
    if ((float)g_com_valve < -1500.0) g_com_valve = -1500;
    if ((float)g_ind_valve > 1500.0)  g_ind_valve = 1500;
    if ((float)g_ind_valve < -1500.0) g_ind_valve = -1500;

    /* a zone type capped for want of a special building can't show positive demand */
    if (g_res_cap != NO && (float)g_res_valve > 0.0) g_res_valve = 0;
    if (g_com_cap != NO && (float)g_com_valve > 0.0) g_com_valve = 0;
    if (g_ind_cap != NO && (float)g_ind_valve > 0.0) g_ind_valve = 0;

    g_rci_valves_changed = 1;
}

/* Zero all the per-scan counters and clear the fire/police coverage maps before a census. */
void sim_reset_counters()
{
    register short zero;

    zero = 0;
    g_powered_zone_count_x73588 = zero;
    g_unpowered_zone_count = zero;
    fire_count = zero;
    road_total = zero;
    rail_total = zero;
    res_pop = zero;
    com_pop = zero;
    ind_pop = zero;
    zone_count_res = zero;
    com_zone_count = zero;
    ind_zone_count = zero;
    church_count = zero;
    hospital_count = zero;
    station_count_police = zero;
    fire_station_count = zero;
    stadium_count = zero;
    coal_plant_count = zero;
    nuclear_plant_count = zero;
    seaport_count = zero;
    airport_count = zero;
    census_busy = zero;
    power_stack_num = zero;
    task_yield(0L);
    memsetw(g_fire_map[0], zero, 195);
    memsetw(g_police_map[0], zero, 195);
}

/* Scroll the 10-year window up one slot, tracking the R/C/I maxima, then sample the current
   census into slot 0 (crime/pollution exponentially smoothed, cash flow mapped to 0..255). */

void history_10yr_update()
{
    register int i;

    census_busy = 1;
    g_res_10yr_max_hist = 0;
    g_com_10yr_max_hist = 0;
    g_ind_10yr_max_hist = 0;
    for (i = 118; i >= 0; i--) {                      /* shift [0..118] up to [1..119] */
        if ((hist_res[i + 1] = hist_res[i]) > g_res_10yr_max_hist) g_res_10yr_max_hist = hist_res[i];
        if ((hist_com[i + 1] = hist_com[i]) > g_com_10yr_max_hist) g_com_10yr_max_hist = hist_com[i];
        if ((hist_ind[i + 1] = hist_ind[i]) > g_ind_10yr_max_hist) g_ind_10yr_max_hist = hist_ind[i];
        hist_crime[i + 1]     = hist_crime[i];
        hist_pollution[i + 1] = hist_pollution[i];
        hist_money[i + 1]     = hist_money[i];
    }
    g_hist_10yr_max = g_res_10yr_max_hist;
    if (g_com_10yr_max_hist > g_hist_10yr_max) g_hist_10yr_max = g_com_10yr_max_hist;
    if (g_ind_10yr_max_hist > g_hist_10yr_max) g_hist_10yr_max = g_ind_10yr_max_hist;

    hist_res[0]       = res_pop >> 3;
    hist_com[0]       = com_pop;
    hist_ind[0]       = ind_pop;
    g_crime_ramp     += (g_average_crime - g_crime_ramp) >> 2;     /* smooth /4 */
    hist_crime[0]     = g_crime_ramp;
    g_pollution_ramp += (g_pol3_average - g_pollution_ramp) >> 2;
    hist_pollution[0] = g_pollution_ramp;
    i = g_cash_flow / 20 + 128;                       /* cash flow centred on 128 */
    if (i < 0)   i = 0;
    if (i > 255) i = 255;
    hist_money[0] = i;
    if (hist_crime[0] > 255)     hist_crime[0] = 255;
    if (hist_pollution[0] > 255) hist_pollution[0] = 255;

    g_changed_x74fe8_census = 1;
    census_busy = 0;

    /* church/hospital demand: +1 = want more, -1 = fewer, vs one per 256 residents */
    if (church_count < (res_pop >> 8))    g_need_church = 1;
    if (church_count > (res_pop >> 8))    g_need_church = -1;
    if (church_count == (res_pop >> 8))   g_need_church = 0;
    if (hospital_count < (res_pop >> 8))  g_hospital_need = 1;
    if (hospital_count > (res_pop >> 8))  g_hospital_need = -1;
    if (hospital_count == (res_pop >> 8)) g_hospital_need = 0;
}

/* Scroll the 120-year window up one slot, tracking the R/C/I maxima, then copy the current
   census (and the latest smoothed crime/pollution/money) into the first yearly slot. */

void histo_120yr_upd()
{
    register int i;

    census_busy = 1;
    g_res_hist_max_120yr = 0;
    g_com_hist_max_120yr = 0;
    g_ind_hist_max_120yr = 0;
    for (i = 238; i >= 120; i--) {                    /* shift [120..238] up to [121..239] */
        if ((hist_res[i + 1] = hist_res[i]) > g_res_hist_max_120yr) g_res_hist_max_120yr = hist_res[i];
        if ((hist_com[i + 1] = hist_com[i]) > g_com_hist_max_120yr) g_com_hist_max_120yr = hist_com[i];
        if ((hist_ind[i + 1] = hist_ind[i]) > g_ind_hist_max_120yr) g_ind_hist_max_120yr = hist_ind[i];
        hist_crime[i + 1]     = hist_crime[i];
        hist_pollution[i + 1] = hist_pollution[i];
        hist_money[i + 1]     = hist_money[i];
    }
    g_max_120yr_hist = g_res_hist_max_120yr;
    if (g_com_hist_max_120yr > g_max_120yr_hist) g_max_120yr_hist = g_com_hist_max_120yr;
    if (g_ind_hist_max_120yr > g_max_120yr_hist) g_max_120yr_hist = g_ind_hist_max_120yr;

    hist_res[120]       = res_pop >> 3;
    hist_com[120]       = com_pop;
    hist_ind[120]       = ind_pop;
    hist_crime[120]     = hist_crime[0];              /* carry the latest 10yr sample across */
    hist_pollution[120] = hist_pollution[0];
    hist_money[120]     = hist_money[0];
    g_changed_x74fe8_census = 1;
    census_busy = 0;
}

void collect_tax()
{
    static long road_cost_levels[3] = { 0xB3333340, 0xE6666640, 0x99999A41 };   /* FFP 0.7, 0.9, 1.2 */
    static long tax_income_levels[3] = { 0xB3333341, 0x99999A41, 0xCCCCCD40 };  /* FFP 1.4, 1.2, 0.8 */

    short avg_tax;

    if (sim_reinit_request & (SIM_LOADCITY | SIM_NEWCITY)) {
        budget_pending = 0;
        return;
    }

    g_cash_flow = 0;
    if (budget_pending != 0)
        return;                                      /* already settled this cycle */

    avg_tax = g_tax_rate_accum / 48;                 /* mean tax rate over the 48-tick cycle */
    g_tax_rate_accum = 0;

    /* department costs */
    fund_cost_police = (long)station_count_police * 100;
    fire_fund_cost   = (long)fire_station_count   * 100;
    road_fund_cost   = fpftol(fpmul(fpltof((long)(rail_total * 2 + road_total)),
                                      road_cost_levels[g_game_level]));   /* FFP difficulty factor */

    /* tax income = pop * land-value / 120 * avg-tax-rate, scaled by difficulty */
    g_tax_fund = fpftol(fpmul(fpltof((long)total_pop_census * g_landvalue_average / 120 * avg_tax),
                                tax_income_levels[g_game_level]));

    if (total_pop_census != 0) {
        /* Let the budget be reviewed (auto or via the dialog), then settle. */
        budget_pending = 1;
wait_budget:
        if (budget_pending != 0) {
            if (sim_reinit_request != SIM_NONE)
                ;                                    /* reinit pending: stop waiting */
            else {
                task_yield(10);
                goto wait_budget;
            }
        }

        g_cash_flow = g_tax_fund - (fund_cost_police + fire_fund_cost + road_fund_cost);

        /* service effectiveness = fraction of each department that got funded, scaled
           (FFP: road x33 [fallback 32], police/fire x1000). */
        if (road_fund_cost != 0)
            road_effect = fpftol(fpmul(fpdiv(fpltof(g_road_fund_spent), fpltof(road_fund_cost)),
                                         0x84000046L));                   /* FFP 33.0 */
        else
            road_effect = 32;
        if (fund_cost_police != 0)
            police_effect = fpftol(fpmul(fpdiv(fpltof(g_pol2_spent), fpltof(fund_cost_police)),
                                           0xFA00004AL));                 /* FFP 1000.0 */
        else
            police_effect = 1000;
        if (fire_fund_cost != 0)
            fire_effect = fpftol(fpmul(fpdiv(fpltof(g_fund_spent_fire), fpltof(fire_fund_cost)),
                                         0xFA00004AL));
        else
            fire_effect = 1000;
    } else {                                         /* empty city: full service, no drain */
        police_effect = 1000;
        fire_effect   = 1000;
        road_effect   = 32;
    }
}

void map_scan()
{
    register TILE_TYPE *p;
    register short x, y;
    register TILE_TYPE raw, tile;
    register short *px, *py;                          /* sim_x / sim_y */

    p = map_col_ptrs[0];
    px = &sim_x;
    py = &sim_y;
    g_tot2_count = 0;
    g_zone_count_powered = 0;
    for (x = 0; x < 120; x++) {
        if ((x & 0x1f) == 0x1f) task_yield(0L);
        for (y = 0; y < 100; y++, p++) {
            raw = *p;
            g_cur_tile_raw = raw;
            if (raw != DIRT) {
                *px = x;
                *py = y;
                if (raw & TILE_CONDUCT) {             /* conductive: refresh the power bit */
                    if (check_power())
                        *p = raw | TILE_POWERED;
                    else
                        *p = raw & ~0x8000L;
                }
                tile = raw & TILE_TYPEMASK;
                cur_tile = tile;
                if (tile >= 48) {
                    if (tile < HBRIDGE) {
                        if (tile >= 56) {             /* fire */
                            fire_count++;
                            if (!(mix_rand_sim() & 3)) do_fire();
                        } else if (tile < 52)    /* the original tests <52 and
                                                    puts do_flood inline */
                            do_flood();
                        else
                            do_rad_tile();
                    } else if (tile >= HBRIDGE && tile < HPOWER)
                        road_do();                    /* roads (HBRIDGE..HPOWER-1) */
                    else if (raw & TILE_ZONE)
                        process_map_tile();           /* a zone centre */
                    else if (tile >= HRAIL && tile < RESBASE)
                        do_rail();
                    else if (tile >= TINYEXP && tile <= LASTTINYEXP)
                        *p = (RUBBLE | TILE_BULLDOZABLE) + sim_rand(3);  /* debris */
                }
            }
        }
    }
}

void do_rail()
{
    rail_total++;
    if (g_frame_sprite[SPRITE_TRAIN] == 0)
        generate_train(sim_x, sim_y);
    if (road_effect < 30 && !(mix_rand_sim() & 0x1ff) && !(g_cur_tile_raw & TILE_CONDUCT) &&
        road_effect < (mix_rand_sim() & 0x1f)) {
        if (cur_tile < LHRAIL)
            map_col_ptrs[sim_x][sim_y] = RIVER;                       /* washes out to water */
        else
            map_col_ptrs[sim_x][sim_y] = (RUBBLE | TILE_BULLDOZABLE) + sim_rand(3);
    }
}

/* A radioactive tile has a 1-in-4000 chance each tick to decay back to bare dirt. */
void do_rad_tile()
{
    if (sim_rand(4000) == 0)
        map_col_ptrs[sim_x][sim_y] = DIRT;
}

