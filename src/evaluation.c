/*
 * evaluation.c - Census + scenario-result helpers  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The small
 * derived-statistic helpers that feed the yearly evaluation and the scenario win/lose
 * check.  calc_2_score itself lives in problems.c; the FFP-float bits are shown as
 * native float with the constants decoded.  Sozobon C: int = 16-bit.
 * (city_evaluation, eval_init, eval_vote, city_value_calc, calc_traffic_average and
 * calc_com_rate are assembly.)
 */
#include "../include/simcity.h"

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
        if (average_traffic < 0x50) msg = MSG_NOTICE_WINNER;
        break;
    case SCENARIO_DETROIT:                   /* cut the crime */
        if (g_average_crime < 60)   msg = MSG_NOTICE_WINNER;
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

void city_evaluation()
{
    static BOOL g_eval_valid_b;

    g_eval_valid = NO;
    if (total_pop_census == 0) {
        eval_init();
    } else {
        city_value_calc();
        calc_city_pop();
        eval_problems();
        calc_2_score();
        eval_vote();
    }
    g_eval_valid_b = YES;
    g_eval_valid = YES;
}

/* Reset the evaluation to its zeroed defaults (empty city).  Frameless C - no LINK frame. */
void eval_init()
{
    votes_yes = 0;
    votes_no = 0;
    city_pop = 0;
    pop_delta_city = 0;
    city_assessed_value = 0;
    city_class = 0;
    city_score = 500;
    score_delta_city = 0;
    g_eval_valid = YES;
    memsetw(g_votes_problem, 0, 10);
    memsetw(g_problem_order, 0, 4);
}

/* At a scenario's deadline, decide win vs lose by that scenario's goal, announce it, and
   play the matching jingle. */
/* Assessed city value = (weighted infrastructure count) x 1000.  Frameless C. */
void city_value_calc()
{
    city_assessed_value =
        ((long)nuclear_plant_count  * 6000  + (long)coal_plant_count     * 3000  +
         (long)airport_count        * 10000 + (long)seaport_count        * 5000  +
         (long)stadium_count        * 3000  + (long)church_count         * 400   +
         (long)fire_station_count   * 1000  + (long)station_count_police * 1000  +
         (long)rail_total           * 10    + (long)road_total           * 5) * 1000;
}

/* Yearly city evaluation (Micropolis CityEvaluation): with no population just reset the
   scores; otherwise recompute assessed value, population/class, problems, score and approval,
   then mark the evaluation valid.  Frameless C - no LINK frame. */
/* Total city population and its class (Village..Megalopolis) from the R/C/I census. */
void calc_city_pop()
{
    long prev = city_pop;

    city_pop = (long)(ind_pop * 8 + res_pop + com_pop * 8) * 20;
    pop_delta_city = city_pop - prev;

    city_class = (city_pop > 2000);          /* 0 Village .. 5 Megalopolis */
    if (city_pop > 10000)  city_class++;
    if (city_pop > 50000)  city_class++;
    if (city_pop > 100000) city_class++;
    if (city_pop > 500000) city_class++;
}

/* Average traffic density over developed land (Micropolis AverageTrf), scaled by 2.4. */
ulong calc_traffic_average()
{
    register long sum = 0, avg;
    register byte *traf = densi_ptrs_tra[0];
    register byte *lval = land_value_ptrs[0];
    int  count = 1, i;

    for (i = 3000; i != 0; i--, lval++, traf++) {
        if (((i - 1) & 0x7f) == 0x7f) task_yield(0);
        if (*lval != 0) {                            /* only count developed tiles */
            sum += *traf;
            count++;
        }
    }
    avg = (sum / count);
    average_traffic = (short)((double)avg * 2.4);    /* FFP 0x9999A442 = 2.4 */
    return average_traffic;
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

/* Every 4th tick, recompute total population and fire a one-time milestone notice the first
   time it crosses 2k / 10k / 50k / 100k / 500k.  Frameless C - no LINK frame. */
/* Fire-incidence gauge 0..255 (fire tiles x5). */
int get_fire_rate()
{
    int rate = fire_count * 5;
    if (rate > 0xff)
        rate = 0xff;
    return rate;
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

/* Split a percentage into a 16.16 fixed-point fraction {integer, fraction}. */
void calc_demand_fraction(percent, out)
int percent;
register short *out;
{
    if (percent == 100) {
        out[0] = 1;                          /* exactly 1.0 */
        out[1] = 0;
    } else {
        out[0] = 0;
        out[1] = (short)((long)percent * 0x10000 / 100);
    }
}
