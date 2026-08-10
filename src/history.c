/*
 * history.c - Trend-graph history maintenance  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile.  Each of the six series (res/com/ind
 * population, crime, pollution, cash) is a short[240]: entries [0..119] hold the
 * 10-year monthly window and [120..239] the 120-year yearly window, newest at the
 * low index.  take_census calls update_history_10yr every month and
 * update_history_120yr every year; compute_history_scale rescales after a load.
 * Pure integer math.  Sozobon C: int = 16-bit.
 *
 * (Ghidra rendered the 16-bit array shifts as overlapping 32-bit reads; the
 * binary uses move.w, so these are plain short assignments.)
 */
#include "../include/simcity.h"

/* Scroll series[lo..hi] up one slot (caller then writes the new sample at `lo`),
   returning the largest value in the scrolled window. */
static short scroll_max(short *series, int lo, int hi)
{
    short max = 0;
    int i;
    for (i = hi; i >= lo; i--) {
        series[i + 1] = series[i];
        if (series[i] > max) max = series[i];
    }
    return max;
}

/* Scroll series[lo..hi] up one slot without tracking a maximum. */
static void scroll(short *series, int lo, int hi)
{
    int i;
    for (i = hi; i >= lo; i--)
        series[i + 1] = series[i];
}

static short max3(short a, short b, short c)
{
    short m = a;
    if (m < b) m = b;
    if (m < c) m = c;
    return m;
}

/* Monthly update: scroll the 10-year window and push the newest census sample. */
void update_history_10yr(void)
{
    g_hist_res_10yr_max = scroll_max(hist_res, 0, 118);
    g_hist_com_10yr_max = scroll_max(hist_com, 0, 118);
    g_hist_ind_10yr_max = scroll_max(hist_ind, 0, 118);
    scroll(hist_crime,     0, 118);
    scroll(hist_pollution, 0, 118);
    scroll(hist_money,     0, 118);
    g_hist_10yr_max = max3(g_hist_res_10yr_max, g_hist_com_10yr_max, g_hist_ind_10yr_max);

    hist_res[0] = res_pop >> 3;                  /* population is graphed at 1/8 scale */
    hist_com[0] = com_pop;
    hist_ind[0] = ind_pop;
    hist_crime[0]     = ((g_crime_average     - g_crime_ramp)     >> 2) + g_crime_ramp;      /* IIR smooth */
    g_crime_ramp      = hist_crime[0];
    hist_pollution[0] = ((g_pollution_average - g_pollution_ramp) >> 2) + g_pollution_ramp;
    g_pollution_ramp  = hist_pollution[0];
    hist_money[0] = g_cash_flow / 20 + 0x80;     /* cash flow centred on 128 */

    if (hist_money[0] < 0)        hist_money[0] = 0;
    if (hist_money[0] > 0xff)     hist_money[0] = 0xff;
    if (hist_crime[0] > 0xff)     hist_crime[0] = 0xff;
    if (hist_pollution[0] > 0xff) hist_pollution[0] = 0xff;

    g_census_changed = 1;
    census_busy = 0;

    {   /* church/hospital demand: compare current counts to res_pop/256 */
        short want = res_pop >> 8;
        g_need_church   = (church_count   < want) ? 1 : (church_count   > want ? -1 : 0);
        g_need_hospital = (hospital_count < want) ? 1 : (hospital_count > want ? -1 : 0);
    }
}

/* Yearly update: scroll the 120-year window and copy the newest monthly sample in. */
void update_history_120yr(void)
{
    g_res_hist_max_120yr = scroll_max(hist_res, 120, 238);
    g_com_hist_max_120yr = scroll_max(hist_com, 120, 238);
    g_ind_hist_max_120yr = scroll_max(hist_ind, 120, 238);
    scroll(hist_crime,     120, 238);
    scroll(hist_pollution, 120, 238);
    scroll(hist_money,     120, 238);
    g_hist_max_120yr = max3(g_res_hist_max_120yr, g_com_hist_max_120yr, g_ind_hist_max_120yr);

    hist_res[120] = res_pop >> 3;
    hist_com[120] = com_pop;
    hist_ind[120] = ind_pop;
    hist_crime[120]     = hist_crime[0];         /* mirror the current monthly value */
    hist_pollution[120] = hist_pollution[0];
    hist_money[120]     = hist_money[0];

    g_census_changed = 1;
    census_busy = 0;
}

/* Recompute both windows' scale maxima and clamp any negatives to 0 (after a load). */
void compute_history_scale(void)
{
    int i;

    g_hist_res_10yr_max = g_hist_com_10yr_max = g_hist_ind_10yr_max = 0;
    for (i = 118; i >= 0; i--) {
        if (hist_res[i] > g_hist_res_10yr_max) g_hist_res_10yr_max = hist_res[i];
        if (hist_com[i] > g_hist_com_10yr_max) g_hist_com_10yr_max = hist_com[i];
        if (hist_ind[i] > g_hist_ind_10yr_max) g_hist_ind_10yr_max = hist_ind[i];
        if (hist_res[i] < 0) hist_res[i] = 0;
        if (hist_com[i] < 0) hist_com[i] = 0;
        if (hist_ind[i] < 0) hist_ind[i] = 0;
    }
    g_hist_10yr_max = max3(g_hist_res_10yr_max, g_hist_com_10yr_max, g_hist_ind_10yr_max);

    g_res_hist_max_120yr = g_com_hist_max_120yr = g_ind_hist_max_120yr = 0;
    for (i = 238; i >= 120; i--) {
        if (hist_res[i] > g_res_hist_max_120yr) g_res_hist_max_120yr = hist_res[i];
        if (hist_com[i] > g_com_hist_max_120yr) g_com_hist_max_120yr = hist_com[i];
        if (hist_ind[i] > g_ind_hist_max_120yr) g_ind_hist_max_120yr = hist_ind[i];
        if (hist_res[i] < 0) hist_res[i] = 0;
        if (hist_com[i] < 0) hist_com[i] = 0;
        if (hist_ind[i] < 0) hist_ind[i] = 0;
    }
    g_hist_max_120yr = max3(g_res_hist_max_120yr, g_com_hist_max_120yr, g_ind_hist_max_120yr);
}
