/*
 * evaluation.c - Census + scenario-result helpers  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The small
 * derived-statistic helpers that feed the yearly evaluation and the scenario win/lose
 * check.  calc_city_score itself lives in problems.c; the FFP-float bits are shown as
 * native float with the constants decoded.  Sozobon C: int = 16-bit.
 * (city_evaluation, eval_init, eval_vote, calc_city_value, calc_traffic_average and
 * calc_com_rate are assembly.)
 */
#include "../include/simcity.h"

/* Total city population and its class (Village..Megalopolis) from the R/C/I census. */
void calc_city_pop()
{
    long prev = city_pop;

    city_pop = (long)(ind_pop * 8 + res_pop + com_pop * 8) * 20;
    city_pop_delta = city_pop - prev;

    city_class = (city_pop > 2000);          /* 0 Village .. 5 Megalopolis */
    if (city_pop > 10000)  city_class++;
    if (city_pop > 50000)  city_class++;
    if (city_pop > 100000) city_class++;
    if (city_pop > 500000) city_class++;
}

/* Unemployment gauge 0..255: how far the workforce outnumbers the available jobs. */
int calc_unemployment()
{
    int jobs = (ind_pop + com_pop) * 8;
    int u;

    if (jobs == 0)
        return 0;
    u = (int)(((float)res_pop / jobs - 1.0) * 255);   /* FFP: (res/jobs - 1) * 255 */
    if (u > 0xff)
        u = 0xff;
    return u;
}

/* Fire-incidence gauge 0..255 (fire tiles x5). */
int get_fire_rate()
{
    int rate = fire_count * 5;
    if (rate > 0xff)
        rate = 0xff;
    return rate;
}

/* Split a percentage into a 16.16 fixed-point fraction {integer, fraction}. */
void calc_demand_fraction(percent, out)
int percent;
short *out;
{
    if (percent == 100) {
        out[0] = 1;                          /* exactly 1.0 */
        out[1] = 0;
    } else {
        out[0] = 0;
        out[1] = (short)((long)percent * 0x10000 / 100);
    }
}

/* At a scenario's deadline, decide win vs lose by that scenario's goal, announce it, and
   play the matching jingle. */
void check_scenario_result(scenario)
SCENARIO_ID scenario;
{
    MSG msg = MSG_NOTICE_IMPEACHMENT;        /* default: failed -> impeachment */

    switch (scenario) {
    case SCENARIO_DULLSVILLE:                /* grow to Capital-class (>3) */
    case SCENARIO_SAN_FRANCISCO:
    case SCENARIO_HAMBURG:
        if (city_class > 3)         msg = MSG_NOTICE_WINNER;
        break;
    case SCENARIO_BERN:                      /* tame the traffic */
        if (traffic_average < 0x50) msg = MSG_NOTICE_WINNER;
        break;
    case SCENARIO_DETROIT:                   /* cut the crime */
        if (g_crime_average < 60)   msg = MSG_NOTICE_WINNER;
        break;
    case SCENARIO_TOKYO:                     /* reach a high approval score */
    case SCENARIO_BOSTON:
    case SCENARIO_RIO:
        if (city_score > 500)       msg = MSG_NOTICE_WINNER;
        break;
    default:
        break;
    }

    set_message(msg);
    play_sfx(msg == MSG_NOTICE_IMPEACHMENT ? SND_SCENARIO_LOSE : SND_SCENARIO_WIN);
    flush_pending_message();
}

/* Yearly city evaluation (Micropolis CityEvaluation): with no population just reset the
   scores; otherwise recompute assessed value, population/class, problems, score and approval,
   then mark the evaluation valid.  Frameless C - no LINK frame. */
void city_evaluation()
{
    static BOOL g_eval_valid_b;

    g_eval_valid = NO;
    if (total_pop_census == 0) {
        eval_init();
    } else {
        calc_city_value();
        calc_city_pop();
        eval_problems();
        calc_city_score();
        eval_vote();
    }
    g_eval_valid_b = YES;
    g_eval_valid = YES;
}

/* Assessed city value = (weighted infrastructure count) x 1000.  Frameless C. */
void calc_city_value()
{
    city_assessed_value =
        ((long)nuclear_plant_count  * 6000  + (long)coal_plant_count     * 3000  +
         (long)airport_count        * 10000 + (long)seaport_count        * 5000  +
         (long)stadium_count        * 3000  + (long)church_count         * 400   +
         (long)fire_station_count   * 1000  + (long)police_station_count * 1000  +
         (long)rail_total           * 10    + (long)road_total           * 5) * 1000;
}

/* Reset the evaluation to its zeroed defaults (empty city).  Frameless C - no LINK frame. */
void eval_init()
{
    votes_yes = 0;
    votes_no = 0;
    city_pop = 0;
    city_pop_delta = 0;
    city_assessed_value = 0;
    city_class = 0;
    city_score = 500;
    city_score_delta = 0;
    g_eval_valid = YES;
    memsetw(g_problem_votes, 0, 10);
    memsetw(g_problem_order, 0, 4);
}

/* Every 4th tick, recompute total population and fire a one-time milestone notice the first
   time it crosses 2k / 10k / 50k / 100k / 500k.  Frameless C - no LINK frame. */
void announce_city_growth()
{
    static long g_last_city_pop;
    static MSG g_last_milestone;

    long pop = g_last_city_pop;

    if ((sim_clock & 3) == 0) {
        MSG msg = MSG_NONE;

        pop = (long)(res_pop + com_pop * 8 + ind_pop * 8) * 20;
        if (g_last_city_pop != 0) {
            if (g_last_city_pop < 2000   && pop >= 2000)   msg = MSG_POP_2000;
            if (g_last_city_pop < 10000  && pop >= 10000)  msg = MSG_POP_10000;
            if (g_last_city_pop < 50000  && pop >= 50000)  msg = MSG_POP_50000;
            if (g_last_city_pop < 100000 && pop >= 100000) msg = MSG_POP_100000;
            if (g_last_city_pop < 500000 && pop >= 500000) msg = MSG_POP_500000;
        }
        if (msg != MSG_NONE && msg != g_last_milestone) {
            send_message(-msg);                      /* milestone codes post as notices */
            play_sfx(SND_MILESTONE);
            g_last_milestone = msg;
        }
    }
    g_last_city_pop = pop;
}

/* Approval poll: 100 citizens each vote yes if a random 0..999 roll falls under the city score. */
void eval_vote()
{
    int yes = 0, no = 0, i;
    short score = city_score;

    for (i = 0; i < 100; i++) {
        if (sim_rand(1000) < score) yes++;
        else                    no++;
    }
    votes_yes = yes;
    votes_no = no;
}

/* Average traffic density over developed land (Micropolis AverageTrf), scaled by 2.4. */
ulong calc_traffic_average()
{
    byte *lval = land_value_ptrs[0];
    byte *traf = traffic_density_ptrs[0];
    long sum = 0, avg;
    int  count = 1, i;

    for (i = 3000; i != 0; i--, lval++, traf++) {
        if (((i - 1) & 0x7f) == 0x7f) task_yield(0);
        if (*lval != 0) {                            /* only count developed tiles */
            sum += *traf;
            count++;
        }
    }
    avg = (sum / count);
    traffic_average = (short)((double)avg * 2.4);    /* FFP 0x9999A442 = 2.4 */
    return traffic_average;
}
