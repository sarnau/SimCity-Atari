/*
 * history.c - Trend-graph history maintenance  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile.  These are C, but Sozobon omits the LINK frame for
 * a void function that takes no parameters and returns no value (they keep one register
 * variable in D3), so they open without one.
 *
 * The six trend series - hist_res / hist_com / hist_ind / hist_crime / hist_pollution /
 * hist_money - are each short[240]: samples [0..119] are the 10-year (monthly) window and
 * [120..239] the 120-year (yearly) window.  history_10yr_update scrolls the 10-year window
 * and takes a fresh census sample; histo_120yr_upd does the same for the yearly window;
 * compute_history_scale rescans both windows for their per-series and overall maxima (used to
 * scale the plot).  Sozobon C: int = 16-bit.  The actual graph plotting is asm (history.s).
 */
#include "../include/simcity.h"

/* Scroll the 10-year window up one slot, tracking the R/C/I maxima, then sample the current
   census into slot 0 (crime/pollution exponentially smoothed, cash flow mapped to 0..255). */

/* Scroll the 120-year window up one slot, tracking the R/C/I maxima, then copy the current
   census (and the latest smoothed crime/pollution/money) into the first yearly slot. */

/* Rescan both windows (without scrolling) for the per-series and overall maxima, clamping any
   stray negative samples to 0.  Used after a load to re-scale the graphs. */
void compute_history_scale()
{
    register int i;

    g_res_10yr_max_hist = 0;
    g_com_10yr_max_hist = 0;
    g_ind_10yr_max_hist = 0;
    for (i = 118; i >= 0; i--) {                      /* 10-year window */
        if (hist_res[i] > g_res_10yr_max_hist) g_res_10yr_max_hist = hist_res[i];
        if (hist_com[i] > g_com_10yr_max_hist) g_com_10yr_max_hist = hist_com[i];
        if (hist_ind[i] > g_ind_10yr_max_hist) g_ind_10yr_max_hist = hist_ind[i];
        if (hist_res[i] < 0) hist_res[i] = 0;
        if (hist_com[i] < 0) hist_com[i] = 0;
        if (hist_ind[i] < 0) hist_ind[i] = 0;
    }
    g_hist_10yr_max = g_res_10yr_max_hist;
    if (g_com_10yr_max_hist > g_hist_10yr_max) g_hist_10yr_max = g_com_10yr_max_hist;
    if (g_ind_10yr_max_hist > g_hist_10yr_max) g_hist_10yr_max = g_ind_10yr_max_hist;

    g_res_hist_max_120yr = 0;
    g_com_hist_max_120yr = 0;
    g_ind_hist_max_120yr = 0;
    for (i = 238; i >= 120; i--) {                    /* 120-year window */
        if (hist_res[i] > g_res_hist_max_120yr) g_res_hist_max_120yr = hist_res[i];
        if (hist_com[i] > g_com_hist_max_120yr) g_com_hist_max_120yr = hist_com[i];
        if (hist_ind[i] > g_ind_hist_max_120yr) g_ind_hist_max_120yr = hist_ind[i];
        if (hist_res[i] < 0) hist_res[i] = 0;
        if (hist_com[i] < 0) hist_com[i] = 0;
        if (hist_ind[i] < 0) hist_ind[i] = 0;
    }
    g_max_120yr_hist = g_res_hist_max_120yr;
    if (g_com_hist_max_120yr > g_max_120yr_hist) g_max_120yr_hist = g_com_hist_max_120yr;
    if (g_ind_hist_max_120yr > g_max_120yr_hist) g_max_120yr_hist = g_ind_hist_max_120yr;
}


/* Reset all runtime simulation state and clear every overlay map (new game / load). */
void reset_sim_state()
{
    static short g_sim_reset_flag;
    register short zero;

    g_sim_rng[1] = Random();                         /* reseed from the hardware RNG */
    compute_history_scale();
    road_effect = 0x20;
    police_effect = 1000;
    fire_effect = 1000;
    city_score = 500;
    zero = 0;
    g_dirty_city = NO;
    g_sim_reset_flag = zero;
    g_message = zero;
    road_fund_cost = zero;
    fund_cost_police = zero;
    fire_fund_cost = zero;
    memsetw(g_frame_sprite, zero, 9);                /* all sprites off */
    g_event_disaster = zero;
    budget_pending = zero;

    memset((char *)pop_density_ptrs[0],     zero, 3000); /* the five 60x50 overlays */
    memset((char *)densi_ptrs_tra[0], zero, 3000);
    memset((char *)pollution_ptrs[0],       zero, 3000);
    memset((char *)land_value_ptrs[0],      zero, 3000);
    memset((char *)crime_ptrs[0],           zero, 3000);
    memset((char *)g_terrain_ptrs[0],       zero, 750);  /* the 30x25 terrain map */

    memsetw(g_rate_of_growth[0],  zero, 195);            /* the six 15x13 coverage maps */
    memsetw(g_fire_map[0],        zero, 195);
    memsetw(g_police_map[0],      zero, 195);
    memsetw(g_polmap_view[0], zero, 195);
    memsetw(g_fir2_view[0],   zero, 195);
    memsetw(g_com_rate_map[0],    zero, 195);
}