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


/* The commons this object owns, in the order the shipped binary allocates them.
   Sozobon LD gives a common its address where it is FIRST MENTIONED, and a module
   emits its own commons ahead of every symbol it references - so a definition here,
   in address order, is what puts this run where the original has it.  In data_bss.c
   (the last object) they would have been ordered by whoever referenced them first. */
short g_total_zone_count_x7593a;
short average_traffic;
short score_delta_city;		/* a WORD - both writes and the read are move.w */
byte bssgap3[2];		/* 0x75940 - see the note on bssgap2 */
short votes_yes;
short votes_no;
short g_table_problem[10];
short g_votes_problem[10];
short g_problem_order[4];
long city_pop;
long pop_delta_city;
long city_assessed_value;
BOOL g_eval_valid_b;
short g_center_x;
short g_y_center;
short g_max_pol_x;
short g_max_pol_y;
byte * tem2_ptrs_map[60];
byte * map_tem_ptrs[60];
byte * terrain_mem_ptrs[30];
CITY_BUF cityfile_buf;		/* 27248 bytes - see CITY_BUF; NOT just the 128-byte header */
TILE_TYPE sim_map[12000];
byte bssgap4[20];		/* 0x82414 - see the note on bssgap2 */

void detect_city_problems()
{

    uint tick;
    short power_plants;

    if (g_scenario_id != SCENARIO_NONE && g_sce2_active != SCENARIO_NONE &&
        g_score_wait != 0 && --g_score_wait == 0)
        check_scenario_result(g_sce2_active);

    announce_city_growth();
    g_total_zone_count_x7593a = zone_count_res + com_zone_count + ind_zone_count;
    power_plants = nuclear_plant_count + coal_plant_count;

    tick = sim_clock & 0x3f;
    for (;;) {
        switch (tick) {
        /* ---- growth advisories (the "tick 1" fall-back sweep) ---- */
        case 1:
            if (g_total_zone_count_x7593a >> 2 >= zone_count_res) { send_message(MSG_MORE_RESIDENTIAL); return; }
            /* fall through */
        case 5:
            if (g_total_zone_count_x7593a >> 3 >= com_zone_count) { send_message(MSG_MORE_COMMERCIAL); return; }
            /* fall through */
        case 10:
            if (g_total_zone_count_x7593a >> 3 >= ind_zone_count) { send_message(MSG_MORE_INDUSTRIAL); return; }
            /* fall through */
        case 14:
            if (g_total_zone_count_x7593a > 10 && g_total_zone_count_x7593a * 2 > road_total) { send_message(MSG_MORE_ROADS); return; }
            /* fall through */
        case 18:
            if (g_total_zone_count_x7593a > 50 && g_total_zone_count_x7593a > rail_total) { send_message(MSG_MORE_RAIL); return; }
            /* fall through */
        case 22:
            if (g_total_zone_count_x7593a > 10 && power_plants == 0) { send_message(MSG_NEED_POWER); return; }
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
            if (g_pol3_average > 80) { messa_once_sen(MSG_NOTICE_POLLUTION); play_sfx(SND_POLLUTION_ALERT); return; }
            /* fall through */
        case 42:
            if (g_average_crime > 100 && total_pop_census > 20) { messa_once_sen(MSG_NOTICE_CRIME); play_sfx(SND_CRIME_ALERT); return; }
            /* fall through */
        case 45:
            if (total_pop_census > 60 && fire_station_count == 0) { send_message(MSG_NEED_FIRE_DEPT); return; }
            /* fall through */
        case 48:
            if (total_pop_census > 60 && station_count_police == 0) { send_message(MSG_NEED_POLICE_DEPT); return; }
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
            if (average_traffic > 60) { messa_once_sen(MSG_NOTICE_TRAFFIC); play_sfx(SND_TRAFFIC_ALERT); return; }
            /* fall through */
        default:
            /* tick==1 here is unreachable (case 1 catches it) - the dullsville branch
               is vestigial in the binary; kept for fidelity. */
            if (tick != 1)
                ;                                    /* re-dispatch as the tick-1 sweep */
            else { send_message(MSG_SCENARIO_DULLSVILLE); return; }
            tick = 1;
            continue;
        }
    }
}

void announce_city_growth()
{
    static long g_last_city_pop;
    static MSG g_last_milestone;

    register long pop;
    register short msg;

    if (!(sim_clock & 3)) {
        msg = MSG_NONE;
        pop = (long)(com_pop * 8 + res_pop + ind_pop * 8) * 20;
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
        g_last_city_pop = pop;
    }
}

void check_scenario_result(scenario)
SCENARIO_ID scenario;
{
    MSG msg = MSG_NOTICE_IMPEACHMENT;        /* default: failed -> impeachment */

    /* The original writes out every case, with no fall-through sharing. */
    switch (scenario) {
    case SCENARIO_DULLSVILLE:                /* grow to Capital-class (>3) */
        if (city_class >= 4)        msg = MSG_NOTICE_WINNER;
        break;
    case SCENARIO_SAN_FRANCISCO:
        if (city_class >= 4)        msg = MSG_NOTICE_WINNER;
        break;
    case SCENARIO_HAMBURG:
        if (city_class >= 4)        msg = MSG_NOTICE_WINNER;
        break;
    case SCENARIO_BERN:                      /* tame the traffic */
        if (average_traffic < 0x50) msg = MSG_NOTICE_WINNER;
        break;
    case SCENARIO_TOKYO:                     /* reach a high approval score */
        if (city_score > 500)       msg = MSG_NOTICE_WINNER;
        break;
    case SCENARIO_DETROIT:                   /* cut the crime */
        if (g_average_crime < 60)   msg = MSG_NOTICE_WINNER;
        break;
    case SCENARIO_BOSTON:
        if (city_score > 500)       msg = MSG_NOTICE_WINNER;
        break;
    case SCENARIO_RIO:
        if (city_score > 500)       msg = MSG_NOTICE_WINNER;
        break;
    }

    set_message(msg);
    if (msg == MSG_NOTICE_IMPEACHMENT)
        play_sfx(SND_SCENARIO_LOSE);
    else
        play_sfx(SND_SCENARIO_WIN);
    flush_pending_message();
}

/* Post a message only if none is already pending; returns 1 if it took. */
short send_message(msg)
MSG msg;
{
    if (g_message == MSG_NONE) { g_message = msg; return 1; }
    return 0;
}

void set_message(msg)
MSG msg; { g_message = msg; }

/* At a scenario's deadline, decide win vs lose by that scenario's goal, announce it, and
   play the matching jingle. */
/* Post a message unless it's the same one we last posted (de-dupes repeats). */
void messa_once_sen(msg)
MSG msg;
{
    static MSG g_last_message;

    if (msg != g_last_message) {
        g_message = msg;
        g_last_message = msg;
    }
}




/* Post a message tied to a map location. */
void messa_at_sen(msg, x, y)
MSG msg;
short x;
short y;
{
    flush_pending_message();
    g_x_message = x;
    g_y_message = y;
    g_message = msg;
}

/* Yearly city evaluation (Micropolis CityEvaluation): with no population just reset the
   scores; otherwise recompute assessed value, population/class, problems, score and approval,
   then mark the evaluation valid.  Frameless C - no LINK frame. */
/* 0x6d9d0, between g_last_message and g_problem_taken - EVALUATI's .bss is one run and
   hcc emits it in declaration order, so this has to sit here and not at the top. */
static BOOL g_eval_valid;	/* 0x0006d9d0 */

void city_evaluation()
{

    g_eval_valid = NO;
    if (total_pop_census != 0) {
        city_value_calc();
        calc_city_pop();
        eval_problems();
        calc_2_score();
        eval_vote();
        g_eval_valid_b = YES;
    } else {
        eval_init();
        g_eval_valid_b = YES;                        /* set in both arms, not after */
    }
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

/* Assessed city value = (weighted infrastructure count) x 1000.  Frameless C. */
void city_value_calc()
{
    register long v;

    /* Each term is a 16-bit product widened for the long accumulator, added one
       statement at a time - the original emits moveq/muls.w, ext.l, add.l d3. */
    v  = (long)(5 * road_total);
    v += (long)(10 * rail_total);
    v += (long)(1000 * station_count_police);
    v += (long)(1000 * fire_station_count);
    v += (long)(400 * church_count);
    v += (long)(3000 * stadium_count);
    v += (long)(5000 * seaport_count);
    v += (long)(10000 * airport_count);
    v += (long)(3000 * coal_plant_count);
    v += (long)(6000 * nuclear_plant_count);
    city_assessed_value = v * 1000;
}

/* Every 4th tick, recompute total population and fire a one-time milestone notice the first
   time it crosses 2k / 10k / 50k / 100k / 500k.  Frameless C - no LINK frame. */
/* Total city population and its class (Village..Megalopolis) from the R/C/I census. */
void calc_city_pop()
{
    long prev = city_pop;

    city_pop = (long)(com_pop * 8 + res_pop + ind_pop * 8);
    city_pop = (city_pop << 4) + (city_pop << 2);    /* x20, written as shifts */
    pop_delta_city = city_pop - prev;

    city_class = 0;                          /* 0 Village .. 5 Megalopolis */
    if (city_pop > 2000)   city_class++;
    if (city_pop > 10000)  city_class++;
    if (city_pop > 50000)  city_class++;
    if (city_pop > 100000) city_class++;
    if (city_pop > 500000) city_class++;
}

void eval_problems()
{
    /* TEN, not seven.  0x6d9d2..0x6d9e6 in the shipped binary is 20 bytes, and the sibling
       tables are the same width - g_problem_table and g_problem_votes are both short[10].
       Only the first four are ever read (eval_problems ranks and keeps four), which is why
       the extra six looked like a gap: nothing references past element 3. */
    static short g_problem_taken[10];

    register short j, i, best_idx, best;
    register short *tbl, *taken, *votes;

    tbl   = g_table_problem;
    taken = g_problem_taken;
    votes = g_votes_problem;

    memsetw(tbl, 0, 10);
    tbl[0] = g_average_crime;
    tbl[1] = g_pol3_average;
    tbl[2] = g_landvalue_average * 0.7;              /* FFP 0xB3333340 = 0.7 */
    tbl[3] = g_city_tax * 10;
    tbl[4] = calc_traffic_average();
    tbl[5] = calc_unemployment();
    tbl[6] = get_fire_rate();
    vote_problems();

    memsetw(taken, 0, 10);
    for (i = 0; i < 4; i++) {                        /* take the 4 highest vote counts */
        best = 0;
        for (j = 0; j < 7; j++)
            if (votes[j] > best && taken[j] == 0) {
                best_idx = j;
                best = votes[j];
            }
        if (best != 0) {
            taken[best_idx] = 1;
            g_problem_order[i] = best_idx;
        } else {                                     /* fewer than 4 problems: pad with "none" */
            g_problem_order[i] = 7;
            tbl[7] = 0;
        }
    }
}



void vote_problems()
{
    register int idx;                                /* d3 */
    register int votes;                              /* d4 */
    register int round;                              /* d5 */
    register short *vp;                              /* a3 */
    register short *tp;                              /* a4 */

    vp = g_votes_problem;
    tp = g_table_problem;
    memsetw(vp, 0, 10);
    idx = 0;
    votes = 0;
    for (round = 0; votes < 100 && round < 600; round++) {
        if (sim_rand(300) < tp[idx]) {
            vp[idx]++;
            votes++;
        }
        if (++idx > 10)                              /* wrap round-robin over the slots */
            idx = 0;
    }
}

/* Average traffic density over developed land (Micropolis AverageTrf), scaled by 2.4. */
short calc_traffic_average()
{
    register byte *lval = land_value_ptrs[0];    /* a3 */
    register byte *traf = densi_ptrs_tra[0];     /* a4 */
    register long sum = 0;                       /* d3 */
    register int  i;                             /* d4 */
    register int  count = 1;                     /* d5 */

    i = 3000;
    while (i-- != 0) {
        if ((i & 0x7f) == 0x7f) task_yield(0);
        if (*lval++ != 0) {                          /* only count developed tiles */
            sum += (long)*traf;
            count++;
        }
        traf++;
    }
    average_traffic = (short)((double)(sum / count) * 2.4);   /* FFP 0x9999A442 = 2.4 */
    return average_traffic;
}

/* Unemployment gauge 0..255: how far the workforce outnumbers the available jobs. */
int calc_unemployment()
{
    float f;                             /* -4, declared first */
    int jobs;                            /* -6, reused as the result */

    jobs = (com_pop + ind_pop) * 8;
    if (jobs != 0) {                     /* the "return 0" sits at the end */
        f = (float)res_pop / jobs;
        jobs = (int)((f - 1.0) * 255);   /* FFP: (res/jobs - 1) * 255 */
        if (jobs > 0xff)
            jobs = 0xff;
        return jobs;
    }
    return 0;
}

/* Fire-incidence gauge 0..255 (fire tiles x5). */
int get_fire_rate()
{
    int rate;                                        /* -2, a frame word */

    rate = (fire_count << 2) + fire_count;           /* x5 as shifts, not a multiply */
    if (rate > 0xff) return 0xff;
    return rate;
}

/* FFP constants for the score factors (see sim_init.c for the convention). */
#define FFP_1        0x80000041L        /* 1.0     */
#define FFP_0_85     (-644244928L)      /* 0.85 = FFP 0xD99999C0 */
#define FFP_0_9      (-429496768L)      /* 0.9  = FFP 0xE66665C0 */
#define FFP_10000_1  0x9C40664EL        /* 10000.1 */

void calc_2_score()
{
    short saved;
    long growth;
    register short sum, score;

    saved = city_score;

    sum = 0;
    for (score = 0; score < 7; score++)              /* base from the mean problem level */
        sum += g_table_problem[score];
    sum /= 3;
    if (sum > 256) sum = 256;
    score = (256 - sum) << 2;
    if (score > 1000) score = 1000;
    if (score < 0)    score = 0;

    /* each capped sector: -15% */
    if (g_res_cap != NO) score = fpftol(fpmul(fpltof((long)score), FFP_0_85));
    if (g_com_cap != NO) score = fpftol(fpmul(fpltof((long)score), FFP_0_85));
    if (g_ind_cap != NO) score = fpftol(fpmul(fpltof((long)score), FFP_0_85));

    if (road_effect < 32)                            /* deteriorating roads: linear hit */
        score -= 32 - road_effect;

    /* underfunded service: 0.9 .. 1.0 factor */
    if (police_effect < 1000)
        score = fpftol(fpmul(fpltof((long)score),
                    fpadd(fpdiv(fpltof((long)police_effect), FFP_10000_1), FFP_0_9)));
    if (fire_effect < 1000)
        score = fpftol(fpmul(fpltof((long)score),
                    fpadd(fpdiv(fpltof((long)fire_effect), FFP_10000_1), FFP_0_9)));

    /* severe unmet demand: -15% */
    if (g_res_valve < -1000) score = fpftol(fpmul(fpltof((long)score), FFP_0_85));
    if (g_com_valve < -1000) score = fpftol(fpmul(fpltof((long)score), FFP_0_85));
    if (g_ind_valve < -1000) score = fpftol(fpmul(fpltof((long)score), FFP_0_85));

    /* population-growth factor (>1 growing, <1 shrinking) */
    if (city_pop == 0 || pop_delta_city == 0)
        growth = FFP_1;
    else if (pop_delta_city == city_pop)
        growth = FFP_1;
    else if (pop_delta_city > 0)
        growth = fpadd(fpdiv(fpltof(pop_delta_city), fpltof(city_pop)), FFP_1);
    else if (pop_delta_city < 0)
        growth = fpadd(fpdiv(fpltof(pop_delta_city),
                               fpltof(city_pop - pop_delta_city)), FFP_1);

    score = fpftol(fpmul(fpltof((long)score), growth));
    if (score > 1000) score = 1000;
    if (score < 0)    score = 0;

    city_score = (city_score + score) >> 1;          /* smooth against last year */
    if (g_tot2_count != 0)                           /* weight by the powered fraction */
        city_score = (long)city_score * g_zone_count_powered / g_tot2_count;
    score_delta_city = city_score - saved;
}

/* Approval poll: 100 citizens each vote yes if a random 0..999 roll falls under the city score. */
void eval_vote()
{
    register int i;                                  /* d3 */
    register int yes;                                /* d4 */
    register int no;                                 /* d5 */
    register short score;                            /* d6 */

    yes = 0;
    no = 0;
    score = city_score;
    for (i = 0; i < 100; i++) {
        if (sim_rand(1000) < score) yes++;
        else                    no++;
    }
    votes_yes = yes;
    votes_no = no;
}
