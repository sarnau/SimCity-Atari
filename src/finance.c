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

/* task_get_stack_ptr was its own translation unit (taskstack.c) because task_init reaches it
   with jsr rather than bsr, so it is not part of the scheduler's object.  It is the FIRST thing
   in this one instead: in the shipped binary it sits at 0x39ed4 and finance.c's first function
   at 0x39ee4, immediately after - so the same object, in this order, puts both where they are.
   Merged to buy an LDFILE entry; Sozobon LD's file table is sixty and the split of data.c into
   seven objects needed one more.  See docs/BYTE-IDENTICAL-LINK.md. */
/*
 * The top of the region the task stacks are carved out of: 128 bytes below
 * the current frame.
 *
 * The zero-length array is how the original gets at the frame pointer itself -
 * hcc gives a zero-size local offset 0, so `(long)frame` is `move.l a6,d0`
 * with an empty LINK.  Declaring `char frame[128]` instead makes hcc reserve
 * the space and emit `lea -128(a6),a0`, which is not what the original does.
 */
void *task_get_stack_ptr()
{
    char frame[0];
    return (void *)((long)frame - 128);
}


/* Yearly tax collection and service-funding settlement (skipped while a load/new-city
   is pending; deferred a cycle while the budget dialog is up). */

/* alloc = cost * percent / 100 for one department. */
#define FUND_ALLOC(cost, pct)  ((long)(cost) * (pct) / 100)

/* Turn the three funding percentages into cash allocations.  If the city can't afford
   the total, cut departments back in priority order road -> fire -> police, recomputing
   each percentage to exactly consume the cash that is left.  Then either open the budget
   dialog or (auto-budget) commit the spend against the treasury. */

/* Reset the budget to its new-city defaults: 7% tax and all three services fully funded.
   (Named for the RCI/budget bars it feeds; no LINK frame - void, no args.) */
void init_rci_demand()
{
    g_tax_fund = 0;
    g_city_tax = 7;
    row_fire_budget.percent   = 100;
    row_police_budget.percent = 100;
    row_road_budget.percent   = 100;
}

/* Convert the three service budgets (0..65500 money units) into funding percentages (0..100)
   for display; 655 = 65500 / 100. */
/* Split a percentage into a 16.16 fixed-point fraction {integer, fraction}. */
/* The 16.16 funding fraction: a whole part and a 1/65536 remainder, written as the
   two halves of the long the caller hands us. */
typedef struct { short whole; short frac; } FUNDFRAC;

void calc_demand_fraction(percent, out)
int percent;
register FUNDFRAC *out;                          /* a3 - a struct, so both stores are
                                                    displacements off a3 */
{
    if (percent == 100) {
        out->whole = 1;                          /* exactly 1.0 */
        out->frac  = 0;
    } else {
        out->whole = 0;
        out->frac  = (short)((long)percent * 0x10000 / 100);
    }
}

void calc_rci_percent()
{
    row_police_budget.percent = (misc_state.police_fund / 655);
    row_fire_budget.percent   = (misc_state.fire_fund / 655);
    row_road_budget.percent   = (misc_state.road_fund / 655);
}

/* New-city funding/effect defaults: reset the service effect strengths and clamp the chosen
   difficulty to a valid GAME_LEVEL. */

/* Settle a pending budget once collect_tax has flagged one: silence sound, clear messages, run
   the auto-budget allocation, and clear the flag.  Frameless C - no LINK frame. */
/* Recompute each service's funded fraction (drives the budget-dialog bar graphics). */
void rci_bar_fractions_calc()
{
    calc_demand_fraction(row_police_budget.percent, (FUNDFRAC *)&misc_state.police_fund);
    calc_demand_fraction(row_fire_budget.percent,   (FUNDFRAC *)&misc_state.fire_fund);
    calc_demand_fraction(row_road_budget.percent,   (FUNDFRAC *)&misc_state.road_fund);
}

