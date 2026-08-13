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

/* Repeat handler for a held-down budget arrow: step the department's funding percent (or
   the tax rate for row 3) one unit, accelerating the longer the button is held, re-costing
   and re-balancing on each step, until the pointer leaves the arrow or the button is
   released.  `arrow` encodes both which row and the direction: row = (arrow-1)/2, and an odd
   `arrow` means up (+1).  A funding step that would overspend the treasury is undone. */
void wait_event2(tree, obj, arrow)
OBJECT *tree;
short obj;
short arrow;
{
    static long * budget_fund_dest_ptrs[3] = { &g_road_fund_spent, &g_police_fund_spent, &g_fire_fund_spent };

    short       delta = (arrow & 1) ? 1 : -1;    /* odd arrow = up (+1), even = down (-1) */
    short       row   = (arrow - 1) >> 1;        /* 0=road 1=police 2=fire 3=tax          */
    BUDGET_ROW *r     = budget_row_ptrs[row];
    short       limit = 20, ctr = 20;            /* apply a step, then shrink the delay    */
    short       msg[8];
    EVNT_MASK   ev;
    GRECT       rect;

    obj_calc_offset(tree, obj, &rect);
    for (;;) {
        if (++ctr > limit) {                     /* time for the next step */
            ctr = 0;
            if ((limit -= 4) < 0)                /* accelerate (delay floors at 0) */
                limit = 0;

            if (row == 3) {                      /* tax rate: clamp 0..20% */
                r->percent += delta;
                if (r->percent < 0)        r->percent = 0;
                else if (r->percent > 20)  r->percent = 20;
                g_city_tax = r->percent;
            } else {                             /* funding: clamp 0..100%, re-cost + afford check */
                r->percent += delta;
                if (r->percent < 0)        r->percent = 0;
                else if (r->percent > 100) r->percent = 100;
                r->alloc = r->cost * (long)r->percent / 100L;
                *budget_fund_dest_ptrs[row] = r->alloc;
                g_total_funding_cost = g_police_fund_spent + g_fire_fund_spent + g_road_fund_spent;
                if (g_tax_fund + g_total_funds < g_total_funding_cost) {   /* over budget: undo */
                    r->percent -= delta;
                    r->alloc = r->cost * (long)r->percent / 100L;
                    *budget_fund_dest_ptrs[row] = r->alloc;
                    g_total_funding_cost = g_police_fund_spent + g_fire_fund_spent + g_road_fund_spent;
                } else {
                    draw_budget_balance(YES);
                }
            }
            update_budget_row(row, YES);
        }
        ev = evnt_multi(MU_TIMER | MU_M1 | MU_BUTTON, 1, 1, 0,
                        1, rect.g_x, rect.g_y, rect.g_w, rect.g_h,   /* M1: leaving the arrow */
                        0, 0, 0, 0, 0,
                        msg, 0, 0,
                        &g_ev_mouse_x, &g_ev_mouse_y, &g_ev_mbutton,
                        &g_ev_kstate, &g_ev_key, &g_ev_clicks, msg);
        if (ev & (MU_M1 | MU_BUTTON))            /* pointer left or button released: stop */
            break;
        task_yield(row == 3 ? 1 : 0);            /* tax row runs a touch slower */
    }
    obj_check_deselected(tree, obj);             /* pop the arrow back up */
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
