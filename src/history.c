/*
 * history.c - Trend-graph history maintenance  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile.  These are C, but Sozobon omits the LINK frame for
 * a void function that takes no parameters and returns no value (they keep one register
 * variable in D3), so they open without one.
 *
 * The six trend series - hist_res / hist_com / hist_ind / hist_crime / hist_pollution /
 * hist_money - are each short[240]: samples [0..119] are the 10-year (monthly) window and
 * [120..239] the 120-year (yearly) window.  update_history_10yr scrolls the 10-year window
 * and takes a fresh census sample; update_history_120yr does the same for the yearly window;
 * compute_history_scale rescans both windows for their per-series and overall maxima (used to
 * scale the plot).  Sozobon C: int = 16-bit.  The actual graph plotting is asm (history.s).
 */
#include "../include/simcity.h"

/* Scroll the 10-year window up one slot, tracking the R/C/I maxima, then sample the current
   census into slot 0 (crime/pollution exponentially smoothed, cash flow mapped to 0..255). */
void update_history_10yr()
{
    int i;

    g_hist_res_10yr_max = 0;
    g_hist_com_10yr_max = 0;
    g_hist_ind_10yr_max = 0;
    for (i = 118; i >= 0; i--) {                      /* shift [0..118] up to [1..119] */
        hist_res[i + 1] = hist_res[i];
        if (hist_res[i] > g_hist_res_10yr_max) g_hist_res_10yr_max = hist_res[i];
        hist_com[i + 1] = hist_com[i];
        if (hist_com[i] > g_hist_com_10yr_max) g_hist_com_10yr_max = hist_com[i];
        hist_ind[i + 1] = hist_ind[i];
        if (hist_ind[i] > g_hist_ind_10yr_max) g_hist_ind_10yr_max = hist_ind[i];
        hist_crime[i + 1]     = hist_crime[i];
        hist_pollution[i + 1] = hist_pollution[i];
        hist_money[i + 1]     = hist_money[i];
    }
    g_hist_10yr_max = g_hist_res_10yr_max;
    if (g_hist_com_10yr_max > g_hist_10yr_max) g_hist_10yr_max = g_hist_com_10yr_max;
    if (g_hist_ind_10yr_max > g_hist_10yr_max) g_hist_10yr_max = g_hist_ind_10yr_max;

    hist_res[0]       = res_pop >> 3;
    hist_com[0]       = com_pop;
    hist_ind[0]       = ind_pop;
    hist_crime[0]     = ((g_crime_average - g_crime_ramp) >> 2) + g_crime_ramp;   /* smooth /4 */
    g_crime_ramp      = hist_crime[0];
    hist_pollution[0] = ((g_pollution_average - g_pollution_ramp) >> 2) + g_pollution_ramp;
    g_pollution_ramp  = hist_pollution[0];
    hist_money[0]     = g_cash_flow / 20 + 128;       /* cash flow centred on 128 */
    if (hist_money[0] < 0)       hist_money[0] = 0;
    if (hist_money[0] > 255)     hist_money[0] = 255;
    if (hist_crime[0] > 255)     hist_crime[0] = 255;
    if (hist_pollution[0] > 255) hist_pollution[0] = 255;

    g_census_changed_x74fe8 = 1;
    census_busy = 0;

    /* church/hospital demand: +1 = want more, -1 = fewer, vs one per 256 residents */
    i = res_pop >> 8;
    g_need_church   = (church_count   < i) ? 1 : (church_count   > i) ? -1 : 0;
    g_need_hospital = (hospital_count < i) ? 1 : (hospital_count > i) ? -1 : 0;
}

/* Scroll the 120-year window up one slot, tracking the R/C/I maxima, then copy the current
   census (and the latest smoothed crime/pollution/money) into the first yearly slot. */
void update_history_120yr()
{
    int i;

    g_res_hist_max_120yr = 0;
    g_com_hist_max_120yr = 0;
    g_ind_hist_max_120yr = 0;
    for (i = 238; i >= 120; i--) {                    /* shift [120..238] up to [121..239] */
        hist_res[i + 1] = hist_res[i];
        if (hist_res[i] > g_res_hist_max_120yr) g_res_hist_max_120yr = hist_res[i];
        hist_com[i + 1] = hist_com[i];
        if (hist_com[i] > g_com_hist_max_120yr) g_com_hist_max_120yr = hist_com[i];
        hist_ind[i + 1] = hist_ind[i];
        if (hist_ind[i] > g_ind_hist_max_120yr) g_ind_hist_max_120yr = hist_ind[i];
        hist_crime[i + 1]     = hist_crime[i];
        hist_pollution[i + 1] = hist_pollution[i];
        hist_money[i + 1]     = hist_money[i];
    }
    g_hist_max_120yr = g_res_hist_max_120yr;
    if (g_com_hist_max_120yr > g_hist_max_120yr) g_hist_max_120yr = g_com_hist_max_120yr;
    if (g_ind_hist_max_120yr > g_hist_max_120yr) g_hist_max_120yr = g_ind_hist_max_120yr;

    hist_res[120]       = res_pop >> 3;
    hist_com[120]       = com_pop;
    hist_ind[120]       = ind_pop;
    hist_crime[120]     = hist_crime[0];              /* carry the latest 10yr sample across */
    hist_pollution[120] = hist_pollution[0];
    hist_money[120]     = hist_money[0];
    g_census_changed_x74fe8 = 1;
    census_busy = 0;
}

/* Rescan both windows (without scrolling) for the per-series and overall maxima, clamping any
   stray negative samples to 0.  Used after a load to re-scale the graphs. */
void compute_history_scale()
{
    int i;

    g_hist_res_10yr_max = 0;
    g_hist_com_10yr_max = 0;
    g_hist_ind_10yr_max = 0;
    for (i = 118; i >= 0; i--) {                      /* 10-year window */
        if (hist_res[i] > g_hist_res_10yr_max) g_hist_res_10yr_max = hist_res[i];
        if (hist_com[i] > g_hist_com_10yr_max) g_hist_com_10yr_max = hist_com[i];
        if (hist_ind[i] > g_hist_ind_10yr_max) g_hist_ind_10yr_max = hist_ind[i];
        if (hist_res[i] < 0) hist_res[i] = 0;
        if (hist_com[i] < 0) hist_com[i] = 0;
        if (hist_ind[i] < 0) hist_ind[i] = 0;
    }
    g_hist_10yr_max = g_hist_res_10yr_max;
    if (g_hist_com_10yr_max > g_hist_10yr_max) g_hist_10yr_max = g_hist_com_10yr_max;
    if (g_hist_ind_10yr_max > g_hist_10yr_max) g_hist_10yr_max = g_hist_ind_10yr_max;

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
    g_hist_max_120yr = g_res_hist_max_120yr;
    if (g_com_hist_max_120yr > g_hist_max_120yr) g_hist_max_120yr = g_com_hist_max_120yr;
    if (g_ind_hist_max_120yr > g_hist_max_120yr) g_hist_max_120yr = g_ind_hist_max_120yr;
}
