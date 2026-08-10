/*
 * problems.c - City evaluation problems + monthly advisory messages
 *              (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile:
 *   eval_problems / vote_problems - score the seven "city problems", let 100 simulated
 *                    citizens vote, and pick the four most-cited for the evaluation window.
 *   detect_city_problems - Micropolis SendMessages: once per sim tick, post at most one
 *                    advisory ("More residential needed", "Traffic warning", ...).
 *
 * Mostly integer; the land-value problem uses one FFP multiply (rendered here as a
 * plain *0.7).  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Score the 7 problems, then run the citizen vote and rank the top 4. */
void eval_problems(void)
{
    int i, j, best, best_votes;

    memsetw(g_problem_table, 0, 10);
    g_problem_table[0] = g_crime_average;
    g_problem_table[1] = g_pollution_average;
    g_problem_table[2] = (short)(g_landvalue_average * 0.7);   /* housing cost; FFP *0.7 in the original */
    g_problem_table[3] = g_city_tax * 10;
    g_problem_table[4] = (short)calc_traffic_average();
    g_problem_table[5] = calc_unemployment();
    g_problem_table[6] = get_fire_rate();

    vote_problems();

    /* Take the four highest vote-getters, each used once, into g_problem_order.
       When the votes run out, slot 7 ("no problem") fills the rest. */
    memsetw(g_problem_taken, 0, 10);
    for (i = 0; i < 4; i++) {
        best_votes = 0;
        best = 0;
        for (j = 0; j < 7; j++) {
            if (g_problem_votes[j] > best_votes && g_problem_taken[j] == 0) {
                best_votes = g_problem_votes[j];
                best = j;
            }
        }
        if (best_votes == 0) {
            g_problem_order[i] = 7;
            g_problem_table[7] = 0;
        } else {
            g_problem_taken[best] = 1;
            g_problem_order[i] = best;
        }
    }
}

/* 100 citizens each cast one vote; a problem is voted for with probability
   proportional to its score (Rand(300) < score).  Cycles through the problem
   slots, giving up after 600 tries. */
void vote_problems(void)
{
    int idx = 0, voters = 0, tries;

    memsetw(g_problem_votes, 0, 10);
    for (tries = 0; voters < 100 && tries < 600; tries++) {
        if (Rand(300) < g_problem_table[idx]) {
            g_problem_votes[idx]++;
            voters++;
        }
        if (++idx > 10) idx = 0;
    }
}

/* SendMessages: one advisory per sim tick.  sim_clock&63 selects which check runs;
   the cases fall through in check order so a tick also covers everything "after" it,
   posting the first applicable message and returning.  Unhandled ticks fall back to
   the growth sweep (tick 1).  Each *_cap flag records whether a zone type is being
   held back for want of a special building. */
void detect_city_problems(void)
{
    uint tick;

    if (g_scenario_id != SCENARIO_NONE && g_scenario_active != SCENARIO_NONE &&
        g_score_wait != 0 && --g_score_wait == 0)
        check_scenario_result(g_scenario_active);

    announce_city_growth();
    g_total_zone_count = ind_zone_count + com_zone_count + res_zone_count;

    tick = sim_clock & 0x3f;
    for (;;) {
        switch (tick) {
        /* ---- growth advisories (the "tick 1" fall-back sweep) ---- */
        case 1:
            if (res_zone_count <= g_total_zone_count >> 2) { send_message(MSG_MORE_RESIDENTIAL); return; }
            /* fall through */
        case 5:
            if (com_zone_count <= g_total_zone_count >> 3) { send_message(MSG_MORE_COMMERCIAL); return; }
            /* fall through */
        case 10:
            if (ind_zone_count <= g_total_zone_count >> 3) { send_message(MSG_MORE_INDUSTRIAL); return; }
            /* fall through */
        case 14:
            if (g_total_zone_count > 10 && road_total < g_total_zone_count * 2) { send_message(MSG_MORE_ROADS); return; }
            /* fall through */
        case 18:
            if (g_total_zone_count > 50 && rail_total < g_total_zone_count) { send_message(MSG_MORE_RAIL); return; }
            /* fall through */
        case 22:
            if (g_total_zone_count > 10 && coal_plant_count + nuclear_plant_count == 0) { send_message(MSG_NEED_POWER); return; }
            /* fall through */
        case 26:
            if (res_pop > 500 && stadium_count == 0) { send_message(MSG_NEED_STADIUM); g_res_cap = YES; return; }
            g_res_cap = NO;
            /* fall through */
        case 28:
            if (ind_pop > 70 && seaport_count == 0) { send_message(MSG_NEED_SEAPORT); g_ind_cap = YES; return; }
            g_ind_cap = NO;
            /* fall through */
        case 30:
            if (com_pop > 100 && airport_count == 0) { send_message(MSG_NEED_AIRPORT); g_com_cap = YES; return; }
            g_com_cap = NO;
            return;

        /* ---- service / funding / nuisance advisories ---- */
        case 35:
            if (g_pollution_average > 80) { send_message_once(MSG_NOTICE_POLLUTION); play_sfx(SND_POLLUTION_ALERT); return; }
            /* fall through */
        case 42:
            if (g_crime_average > 100 && total_pop_census > 20) { send_message_once(MSG_NOTICE_CRIME); play_sfx(SND_CRIME_ALERT); return; }
            /* fall through */
        case 45:
            if (total_pop_census > 60 && fire_station_count == 0) { send_message(MSG_NEED_FIRE_DEPT); return; }
            /* fall through */
        case 48:
            if (total_pop_census > 60 && police_station_count == 0) { send_message(MSG_NEED_POLICE_DEPT); return; }
            /* fall through */
        case 51:
            if (g_city_tax > 12) { send_message(MSG_TAX_TOO_HIGH); return; }
            /* fall through */
        case 54:
            if (road_effect < 20 && road_total > 30) { send_message(MSG_ROADS_DETERIORATING); return; }
            /* fall through */
        case 57:
            if (fire_effect < 700 && total_pop_census > 20) { send_message(MSG_FIRE_FUNDING); return; }
            /* fall through */
        case 60:
            if (police_effect < 700 && total_pop_census > 20) { send_message(MSG_POLICE_FUNDING); return; }
            /* fall through */
        case 63:
            if (traffic_average > 60) { send_message_once(MSG_NOTICE_TRAFFIC); play_sfx(SND_TRAFFIC_ALERT); return; }
            /* fall through */
        default:
            /* tick==1 here is unreachable (case 1 catches it) - the dullsville branch
               is vestigial in the binary; kept for fidelity. */
            if (tick == 1) { send_message(MSG_SCENARIO_DULLSVILLE); return; }
            tick = 1;
            continue;
        }
    }
}
