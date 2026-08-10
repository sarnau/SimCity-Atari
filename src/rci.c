/*
 * rci.c - RCI demand engine (sim_frame)  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (sim_frame is C - it opens with LINK).  The
 * major per-tick pass (Micropolis SetValves): recompute the residential / commercial /
 * industrial demand valves from population and the recent history graphs.
 *
 * The original does this in the Motorola FFP float library (fp_itof/fp_add/fp_cmp/...);
 * shown here as native float arithmetic, with every FFP constant decoded to its real
 * value (Ghidra had rendered the FFP words as garbage IEEE floats).  The fp_cmp clamps
 * were recovered from the disassembly: the two idioms mean "x > k" and "x < k".
 * Sozobon C: int = 16-bit; the demand valves are short.
 */
#include "../include/simcity.h"

/* Nudge a demand valve by its (float) delta while it stays inside +/-limit, then hard-
   clamp it to that range. */
static void apply_valve(short *valve, float delta, int limit)
{
    if (delta > 0.0f && *valve < limit)   *valve += (int)delta;   /* rising demand   */
    if (delta < 0.0f && *valve > -limit)  *valve += (int)delta;   /* falling demand  */
    if (*valve >  limit) *valve = limit;
    if (*valve < -limit) *valve = -limit;
}

void sim_frame(void)
{
    float norm_res, com, ind;
    float employment, proj_res, labor_base, int_market, level_factor, proj_ind;
    float res_ratio, com_ratio, ind_ratio;
    float delta_res, delta_com, delta_ind, tax_effect;
    int   tax_idx;

    census_busy = 1;
    pack_misc_state();                              /* snapshot game state for saving */
    census_busy = 0;

    norm_res = (float)(res_pop >> 3);               /* residential population, /8 scale */
    g_prev_total_pop = total_pop_census;
    com = (float)com_pop;
    ind = (float)ind_pop;
    total_pop_census = (short)(norm_res + com + ind);

    /* jobs (commercial+industrial, last month) available per resident */
    employment = (norm_res == 0.0f) ? 1.0f
               : (float)(hist_ind[1] + hist_com[1]) / norm_res;

    /* projected residents = current + migration (jobs pull) + a 2% birth rate */
    proj_res = norm_res + norm_res * (employment - 1.0f) + norm_res * 0.02f;

    /* available labour per existing job, clamped to 0..1.3 */
    {
        int jobs = hist_ind[1] + hist_com[1];
        labor_base = (jobs == 0) ? 1.0f : (float)hist_res[1] / jobs;
    }
    if (labor_base > 1.3f) labor_base = 1.3f;
    if (labor_base < 0.0f) labor_base = 0.0f;

    /* (the binary also sums the last two years of R+C+I history here and discards it) */

    /* projected commercial pop from the internal-market size */
    int_market = (norm_res + com + ind) / 3.7f;
    com_ratio  = int_market * labor_base;           /* -> ComRatio once divided below */

    level_factor = 1.0f;                            /* industry factor by difficulty */
    if      (g_game_level == 0) level_factor = 1.2f;
    else if (g_game_level == 1) level_factor = 1.1f;
    else if (g_game_level == 2) level_factor = 0.98f;

    proj_ind = ind * labor_base * level_factor;     /* projected industrial pop, floored at 5 */
    if (proj_ind < 5.0f) proj_ind = 5.0f;

    /* demand = projected / current population, each capped at 2.0 */
    res_ratio = (norm_res == 0.0f) ? 1.3f : proj_res / norm_res;
    if (com_pop != 0) com_ratio = com_ratio / com_pop;
    ind_ratio = (ind_pop == 0) ? proj_ind : proj_ind / ind_pop;

    if (res_ratio > 2.0f) res_ratio = 2.0f;
    if (com_ratio > 2.0f) com_ratio = 2.0f;
    if (ind_ratio > 2.0f) ind_ratio = 2.0f;

    /* tax (plus difficulty) drags demand down via the lookup table */
    tax_idx = g_game_level + g_city_tax;
    if (tax_idx > 0x14) tax_idx = 0x14;
    tax_effect = (float)tax_demand_table[tax_idx];

    delta_res = (res_ratio - 1.0f) * 600.0f + tax_effect;
    delta_com = (com_ratio - 1.0f) * 600.0f + tax_effect;
    delta_ind = (ind_ratio - 1.0f) * 600.0f + tax_effect;

    apply_valve(&g_res_valve, delta_res, 2000);
    apply_valve(&g_com_valve, delta_com, 1500);
    apply_valve(&g_ind_valve, delta_ind, 1500);

    /* a zone type capped for want of a special building can't show positive demand */
    if (g_res_cap != NO && g_res_valve > 0) g_res_valve = 0;
    if (g_com_cap != NO && g_com_valve > 0) g_com_valve = 0;
    if (g_ind_cap != NO && g_ind_valve > 0) g_ind_valve = 0;

    g_rci_valves_changed = 1;
}
