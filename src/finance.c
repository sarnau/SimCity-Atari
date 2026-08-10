/*
 * finance.c - Taxation and budget funding  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (both are C functions - they open with LINK):
 *   collect_tax          - Micropolis collectTax: the yearly tax + funding settlement.
 *   calc_budget_funding  - Micropolis doBudget: turn the funding percentages into
 *                          department allocations, scaling back if the city can't pay.
 *
 * Sozobon C: int = 16-bit, so 32-bit money math goes through lmul/ldiv in the binary;
 * shown here as plain long arithmetic.  A few multipliers are Motorola FFP floats in
 * the original (fp_itof/fp_mul/fp_div/fp_ftoi) - shown here as double, with the decoded
 * constant in a comment.  do_pending_budget (the OK/CANCEL wait) is assembly - asm/*.
 */
#include "../include/simcity.h"

/* Yearly tax collection and service-funding settlement (skipped while a load/new-city
   is pending; deferred a cycle while the budget dialog is up). */
ulong collect_tax(void)
{
    short avg_tax;
    long  income;

    if ((sim_reinit_request & (SIM_LOADCITY | SIM_NEWCITY)) != SIM_NONE) {
        budget_pending = 0;
        return sim_reinit_request & 0xc;
    }

    g_cash_flow = 0;
    if (budget_pending != 0)
        return 0;                                    /* already settled this cycle */

    avg_tax = g_tax_rate_accum / 48;                 /* mean tax rate over the 48-tick cycle */
    g_tax_rate_accum = 0;

    /* department costs */
    police_fund_cost = (long)police_station_count * 100;
    fire_fund_cost   = (long)fire_station_count   * 100;
    road_fund_cost   = (long)((double)(road_total + rail_total * 2)
                              * road_cost_levels[g_game_level]);   /* FFP difficulty factor */

    /* tax income = pop * land-value / 120 * avg-tax-rate, scaled by difficulty */
    income = (long)total_pop_census * g_landvalue_average / 120 * avg_tax;
    g_tax_fund = (long)((double)income * tax_income_levels[g_game_level]);

    if (total_pop_census == 0) {                     /* empty city: full service, no drain */
        police_effect = 1000;
        fire_effect   = 1000;
        road_effect   = 32;
        return g_tax_fund;
    }

    /* Let the budget be reviewed (auto or via the dialog), then settle. */
    budget_pending = 1;
    while (budget_pending != 0 && sim_reinit_request == SIM_NONE)
        task_yield(10);

    g_cash_flow = (short)(g_tax_fund - (road_fund_cost + fire_fund_cost + police_fund_cost));

    /* service effectiveness = fraction of each department that got funded, scaled
       (FFP: road x33 [fallback 32], police/fire x1000). */
    road_effect   = road_fund_cost   == 0 ? 32
                    : (short)((double)g_road_fund_spent   / road_fund_cost   * 33);
    police_effect = police_fund_cost == 0 ? 1000
                    : (short)((double)g_police_fund_spent / police_fund_cost * 1000);
    fire_effect   = fire_fund_cost   == 0 ? 1000
                    : (short)((double)g_fire_fund_spent   / fire_fund_cost   * 1000);
    return g_tax_fund;
}

/* alloc = cost * percent / 100 for one department. */
#define FUND_ALLOC(cost, pct)  ((long)(cost) * (pct) / 100)

/* Turn the three funding percentages into cash allocations.  If the city can't afford
   the total, cut departments back in priority order road -> fire -> police, recomputing
   each percentage to exactly consume the cash that is left.  Then either open the budget
   dialog or (auto-budget) commit the spend against the treasury. */
void calc_budget_funding(int show_dialog, void *msg)
{
    short auto_ok = g_auto_budget;
    long  cash;

    g_budget_tax_rate  = g_city_tax;
    g_fire_fund_cost   = fire_fund_cost;
    g_police_fund_cost = police_fund_cost;
    g_road_fund_cost   = road_fund_cost;

    g_fire_fund_spent   = g_fire_fund_alloc   = FUND_ALLOC(fire_fund_cost,   g_fire_fund_percent);
    g_police_fund_spent = g_police_fund_alloc = FUND_ALLOC(police_fund_cost, g_police_fund_percent);
    g_road_fund_spent   = g_road_fund_alloc   = FUND_ALLOC(road_fund_cost,   g_road_fund_percent);
    g_total_funding_cost = g_road_fund_alloc + g_police_fund_spent + g_fire_fund_spent;

    cash = g_total_funds + g_tax_fund;
    if (cash < g_total_funding_cost) {               /* short of cash: scale back */
        auto_ok = NO;
        if (cash < g_road_fund_alloc) {              /* roads take what's there, others zeroed */
            if (road_fund_cost != 0)
                g_road_fund_percent = (short)(cash * 100 / road_fund_cost);
            g_road_fund_spent = FUND_ALLOC(road_fund_cost, g_road_fund_percent);
            g_fire_fund_alloc = g_fire_fund_percent = g_fire_fund_spent = 0;
            g_police_fund_alloc = g_police_fund_percent = g_police_fund_spent = 0;
        }
        cash -= g_road_fund_spent;
        g_road_fund_alloc = g_road_fund_spent;
        if (cash < g_fire_fund_spent) {              /* then fire */
            if (fire_fund_cost != 0)
                g_fire_fund_percent = (short)(cash * 100 / fire_fund_cost);
            g_fire_fund_spent = g_fire_fund_alloc = FUND_ALLOC(fire_fund_cost, g_fire_fund_percent);
            g_police_fund_alloc = g_police_fund_percent = g_police_fund_spent = 0;
        }
        if (police_fund_cost != 0)                   /* police get whatever remains */
            g_police_fund_percent = (short)((cash - g_fire_fund_spent) * 100 / police_fund_cost);
        g_police_fund_spent = g_police_fund_alloc = FUND_ALLOC(police_fund_cost, g_police_fund_percent);
    }
    g_total_funding_cost = g_road_fund_spent + g_police_fund_spent + g_fire_fund_spent;

    if (auto_ok == NO || show_dialog != 0) {
        setup_budget_dialog(show_dialog, msg);
        if (show_dialog == 0)                        /* auto-review path still commits */
            g_total_funds += g_tax_fund - g_total_funding_cost;
    } else {
        g_total_funds += g_tax_fund - g_total_funding_cost;
    }
    set_win_title(WIN_MAPS);
}
