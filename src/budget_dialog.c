/*
 * budget_dialog.c - Budget dialog population (tree 14)  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all three are C - they open with LINK).
 * These fill the GEM budget dialog's TEDINFO fields from the finance globals and open
 * it; calc_budget_funding (finance.c) calls setup_budget_dialog once the allocations
 * are computed.  The numeric object ids are RSC indices into tree 14.  Sozobon C:
 * int = 16-bit.  budget_row_ptrs[] points at the four BUDGET_ROW descriptors
 * (road, police, fire, tax) that hold each department's alloc/cost/percent.
 */
#include "../include/simcity.h"

/* Fill one department row: the $ allocation (skipped for the tax row) and the % field. */
void update_budget_row(row, redraw)
int row;
BOOL redraw;
{
    BUDGET_ROW *r = budget_row_ptrs[row];

    if (row != 3) {                                  /* row 3 = tax rate: no dollar field */
        format_dollars(obj_get_spec(g_budget_tree, r->spend_obj), r->alloc, 10, 1);
        if (redraw) obj_draw1(g_budget_tree, r->spend_obj);
    }
    format_int_rjust(obj_get_spec(g_budget_tree, r->pct_obj), r->percent, 3);
    if (redraw) obj_draw1(g_budget_tree, r->pct_obj);
}

/* Update the two summary lines: this year's tax take, and the projected balance. */
void draw_budget_balance(redraw)
BOOL redraw;
{
    format_dollars(obj_get_spec(g_budget_tree, 0x31), g_tax_fund - g_total_funding_cost, 10, 1);
    format_dollars(obj_get_spec(g_budget_tree, 0x33),
                   g_tax_fund + g_total_funds - g_total_funding_cost, 10, 1);
    if (redraw) {
        obj_draw1(g_budget_tree, 0x31);
        obj_draw1(g_budget_tree, 0x33);
    }
}

/* Populate every field of the budget dialog from the current finances and open it.
   (mode/arg are passed straight through to the dialog runner.) */
void setup_budget_dialog(mode, arg)
short mode;
void *arg;
{
    int row;

    g_budget_tree = get_tree(TREE_BUDGET);
    format_int_rjust(obj_get_spec(g_budget_tree, 0x07), sim_clock / 48 + 1900, 5);   /* current year */
    format_dollars(obj_get_spec(g_budget_tree, 0x32), g_total_funds,      10, 1);     /* cash on hand   */
    format_dollars(obj_get_spec(g_budget_tree, 0x0c), g_tax_fund,         10, 1);     /* taxes collected*/
    format_dollars(obj_get_spec(g_budget_tree, 0x28), budget_row_road.cost,   10, 1);     /* road cost      */
    format_dollars(obj_get_spec(g_budget_tree, 0x29), budget_row_police.cost, 10, 1);     /* police cost    */
    format_dollars(obj_get_spec(g_budget_tree, 0x2a), budget_row_fire.cost,   10, 1);     /* fire cost      */
    draw_budget_balance(0);
    for (row = 0; row < 4; row++)
        update_budget_row(row, 0);

    run_window_dialog(g_budget_tree, 0x3c, arg, 7);         /* 60s auto-close timeout */
    (void)mode;
}
