/*
 * problems.c - City evaluation problems + monthly advisory messages
 *              (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile:
 *   detect_city_problems - Micropolis SendMessages: once per sim tick, post at most one
 *                    advisory ("More residential needed", "Traffic warning", ...).
 *   calc_city_score      - the yearly 0..1000 city assessment / mayor rating.
 *
 * Its companions eval_problems / vote_problems (score the seven "city problems", let
 * 100 simulated citizens vote, pick the four most-cited) were hand-written in 68000
 * assembly and live in asm/problems.s, not here.  Sozobon C: int = 16-bit.  The score
 * uses FFP floats in the original (shown here as native float, constants decoded).
 */
#include "../include/simcity.h"

/* Compute the 0..1000 city score (Micropolis CityEvaluation): start from the average
   city problem, apply multiplicative penalties for capped zones, poor road/police/fire
   service and severe unmet demand, weight by population growth, smooth against last
   year, and scale by the powered-zone fraction. */
void calc_city_score(void)
{
    short saved = city_score;
    int score = 0, i;
    float growth;

    for (i = 0; i < 7; i++)                          /* base from the mean problem level */
        score += g_problem_table[i];
    score /= 3;
    if (score > 0x100) score = 0x100;
    score = (0x100 - score) * 4;
    if (score > 1000) score = 1000;
    if (score < 0)    score = 0;

    if (g_res_cap != NO) score = (int)(score * 0.85f);   /* each capped sector: -15% */
    if (g_com_cap != NO) score = (int)(score * 0.85f);
    if (g_ind_cap != NO) score = (int)(score * 0.85f);

    if (road_effect < 0x20)                          /* deteriorating roads: linear hit */
        score -= 0x20 - road_effect;

    if (police_effect < 1000)                        /* underfunded service: 0.9 .. 1.0 factor */
        score = (int)(score * (police_effect / 10000.1f + 0.9f));
    if (fire_effect < 1000)
        score = (int)(score * (fire_effect / 10000.1f + 0.9f));

    if (g_res_valve < -1000) score = (int)(score * 0.85f);   /* severe unmet demand: -15% */
    if (g_com_valve < -1000) score = (int)(score * 0.85f);
    if (g_ind_valve < -1000) score = (int)(score * 0.85f);

    /* population-growth factor (>1 growing, <1 shrinking) */
    if (city_pop == 0 || city_pop_delta == 0 || city_pop_delta == city_pop)
        growth = 1.0f;
    else if (city_pop_delta < 0)
        growth = (float)city_pop_delta / (city_pop - city_pop_delta) + 1.0f;
    else
        growth = (float)city_pop_delta / city_pop + 1.0f;
    score = (int)(score * growth);
    if (score > 1000) score = 1000;
    if (score < 0)    score = 0;

    city_score = (short)((score + saved) >> 1);      /* smooth against last year */
    if (g_total_zone_count != 0)                     /* weight by the powered fraction */
        city_score = (short)((long)city_score * g_powered_zone_count / g_total_zone_count);
    city_score_delta = city_score - saved;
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
