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
 *
 * The four init/percentage helpers below are also C, but Sozobon omits the LINK frame for
 * a function that takes no parameters and returns no value, so they open without one.
 */
#include "../include/simcity.h"

/* Yearly tax collection and service-funding settlement (skipped while a load/new-city
   is pending; deferred a cycle while the budget dialog is up). */
ulong collect_tax()
{
    static float road_cost_levels[3] = { 0.7, 0.9, 1.2 };
    static float tax_income_levels[3] = { 1.4, 1.2, 0.8 };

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
void calc_budget_funding(show_dialog, msg)
static int show_dialog;
void *msg;
{
    short auto_ok = g_auto_budget;
    long  cash;

    budget_row_tax.percent  = g_city_tax;
    budget_row_fire.cost   = fire_fund_cost;
    budget_row_police.cost = police_fund_cost;
    budget_row_road.cost   = road_fund_cost;

    g_fire_fund_spent   = budget_row_fire.alloc   = FUND_ALLOC(fire_fund_cost,   budget_row_fire.percent);
    g_police_fund_spent = budget_row_police.alloc = FUND_ALLOC(police_fund_cost, budget_row_police.percent);
    g_road_fund_spent   = budget_row_road.alloc   = FUND_ALLOC(road_fund_cost,   budget_row_road.percent);
    g_total_funding_cost = budget_row_road.alloc + g_police_fund_spent + g_fire_fund_spent;

    cash = g_total_funds + g_tax_fund;
    if (cash < g_total_funding_cost) {               /* short of cash: scale back */
        auto_ok = NO;
        if (cash < budget_row_road.alloc) {              /* roads take what's there, others zeroed */
            if (road_fund_cost != 0)
                budget_row_road.percent = (short)(cash * 100 / road_fund_cost);
            g_road_fund_spent = FUND_ALLOC(road_fund_cost, budget_row_road.percent);
            budget_row_fire.alloc = budget_row_fire.percent = g_fire_fund_spent = 0;
            budget_row_police.alloc = budget_row_police.percent = g_police_fund_spent = 0;
        }
        cash -= g_road_fund_spent;
        budget_row_road.alloc = g_road_fund_spent;
        if (cash < g_fire_fund_spent) {              /* then fire */
            if (fire_fund_cost != 0)
                budget_row_fire.percent = (short)(cash * 100 / fire_fund_cost);
            g_fire_fund_spent = budget_row_fire.alloc = FUND_ALLOC(fire_fund_cost, budget_row_fire.percent);
            budget_row_police.alloc = budget_row_police.percent = g_police_fund_spent = 0;
        }
        if (police_fund_cost != 0)                   /* police get whatever remains */
            budget_row_police.percent = (short)((cash - g_fire_fund_spent) * 100 / police_fund_cost);
        g_police_fund_spent = budget_row_police.alloc = FUND_ALLOC(police_fund_cost, budget_row_police.percent);
    }
    g_total_funding_cost = g_road_fund_spent + g_police_fund_spent + g_fire_fund_spent;

    if (auto_ok == NO || show_dialog != 0) {
        setup_budget_dialog(show_dialog, msg);
        if (show_dialog == 0)                        /* auto-review path still commits */
            g_total_funds += g_tax_fund - g_total_funding_cost;
    } else {
        g_total_funds += g_tax_fund - g_total_funding_cost;
    }
    update_main_win_title(WIN_MAPS);
}

/* Reset the budget to its new-city defaults: 7% tax and all three services fully funded.
   (Named for the RCI/budget bars it feeds; no LINK frame - void, no args.) */
void init_rci_demand()
{
    g_tax_fund = 0;
    g_city_tax = 7;
    budget_row_fire.percent   = 100;
    budget_row_police.percent = 100;
    budget_row_road.percent   = 100;
}

/* Convert the three service budgets (0..65500 money units) into funding percentages (0..100)
   for display; 655 = 65500 / 100. */
void calc_rci_percent()
{
    budget_row_police.percent = (misc_state.police_fund / 655);
    budget_row_fire.percent   = (misc_state.fire_fund / 655);
    budget_row_road.percent   = (misc_state.road_fund / 655);
}

/* Recompute each service's funded fraction (drives the budget-dialog bar graphics). */
void calc_rci_bar_fractions()
{
    calc_demand_fraction(budget_row_police.percent, (short *)&misc_state.police_fund);
    calc_demand_fraction(budget_row_fire.percent,   (short *)&misc_state.fire_fund);
    calc_demand_fraction(budget_row_road.percent,   (short *)&misc_state.road_fund);
}

/* New-city funding/effect defaults: reset the service effect strengths and clamp the chosen
   difficulty to a valid GAME_LEVEL. */
void init_funding_levels()
{
    eval_init();
    road_effect   = 0x20;
    police_effect = 1000;
    fire_effect   = 1000;
    budget_pending = 0;
    census_busy    = 0;
    g_tax_fund     = 0;
    if (g_game_level < GAME_LEVEL_EASY || g_game_level > GAME_LEVEL_HARD)
        g_game_level = GAME_LEVEL_EASY;
}

/* Settle a pending budget once collect_tax has flagged one: silence sound, clear messages, run
   the auto-budget allocation, and clear the flag.  Frameless C - no LINK frame. */
void do_pending_budget()
{
    if (budget_pending != 0) {
        sound_stop();
        clear_messages();
        calc_budget_funding(0, &g_dialog_grow_rect);
        budget_pending = 0;
    }
}
