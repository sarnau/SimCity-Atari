/*
 * budget_dialog.c - Budget dialog population (tree 14)  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all three are C - they open with LINK).
 * These fill the GEM budget dialog's TEDINFO fields from the finance globals and open
 * it; calc_budget_funding (finance.c) calls setup_budget_dialog once the allocations
 * are computed.  The numeric object ids are RSC indices into tree 14.  Sozobon C:
 * int = 16-bit.  row_ptrs_budget[] points at the four BUDGET_ROW descriptors
 * (road, police, fire, tax) that hold each department's alloc/cost/percent.
 */
#include "../include/simcity.h"

/* 0x5827a: BUDGET_D.O opens with the four rows and the array of their addresses -
   row_ptrs_budget takes each one's address, so they cannot live inside a function. */
BUDGET_ROW row_fire_budget   = { 45, 34, 0,  0, 0 };
BUDGET_ROW row_road_budget   = { 43, 24, 0,  0, 0 };
BUDGET_ROW row_police_budget = { 44, 29, 0,  0, 0 };
BUDGET_ROW row_tax_budget    = { 12,  5, 0, 20, 0 };
BUDGET_ROW * row_ptrs_budget[4] = { &row_road_budget, &row_police_budget, &row_fire_budget, &row_tax_budget };

#define FUND_ALLOC(cost, pct)  ((long)(cost) * (pct) / 100)

/* BUDGET_D's own .bss, 0x72f0a..0x72f12. */
static OBJECT * g_budget_tree;	/* 0x00072f0a */
static long g_funding_cost_total;	/* 0x00072f0e */

/* Fill one department row: the $ allocation (skipped for the tax row) and the % field. */
void row_update_budget(row, redraw)
int row;
BOOL redraw;
{
    long unused;                                     /* the original reserves four
                                                        bytes it never touches */
    register BUDGET_ROW *r = row_ptrs_budget[row];

    if (row != 3) {                                  /* row 3 = tax rate: no dollar field */
        format_dollars(get_spec_obj(g_budget_tree, r->spend_obj), r->alloc, 10, 1);
        if (redraw) obj_draw1(g_budget_tree, r->spend_obj);
    }
    int_rjust_format(get_spec_obj(g_budget_tree, r->pct_obj), (long)r->percent, 3);
    if (redraw) obj_draw1(g_budget_tree, r->pct_obj);
}

/* Update the two summary lines: this year's tax take, and the projected balance. */
void draw_budget_balance(redraw)
BOOL redraw;
{
    format_dollars(get_spec_obj(g_budget_tree, 0x31), g_tax_fund - g_funding_cost_total, 10, 1);
    format_dollars(get_spec_obj(g_budget_tree, 0x33),
                   g_total_funds + g_tax_fund - g_funding_cost_total, 10, 1);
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
void setup_budget_dialog(mode, arg)
short mode;
void *arg;
{
    register int row;

    g_budget_tree = get_tree(TREE_BUDGET);
    int_rjust_format(get_spec_obj(g_budget_tree, 0x07), sim_clock / 48 + 1900, 5);   /* current year */
    format_dollars(get_spec_obj(g_budget_tree, 0x32), g_total_funds,      10, 1);     /* cash on hand   */
    format_dollars(get_spec_obj(g_budget_tree, 0x0c), g_tax_fund,         10, 1);     /* taxes collected*/
    format_dollars(get_spec_obj(g_budget_tree, 0x28), row_road_budget.cost,   10, 1);     /* road cost      */
    format_dollars(get_spec_obj(g_budget_tree, 0x29), row_police_budget.cost, 10, 1);     /* police cost    */
    format_dollars(get_spec_obj(g_budget_tree, 0x2a), row_fire_budget.cost,   10, 1);     /* fire cost      */
    draw_budget_balance(0);
    for (row = 0; row < 4; row++)
        row_update_budget(row, 0);

    run_window_dialog(g_budget_tree, 0x3c, arg, 7);         /* 60s auto-close timeout */
    (void)mode;
}

/* Populate every field of the budget dialog from the current finances and open it.
   (mode/arg are passed straight through to the dialog runner.) */
void calc_budget_funding(show_dialog, msg)
int show_dialog;
void *msg;
{
    short auto_ok;
    register long cash;

    auto_ok = g_aut2_budget;
    row_tax_budget.percent = g_city_tax;
    row_fire_budget.cost   = fire_fund_cost;
    row_police_budget.cost = fund_cost_police;
    row_road_budget.cost   = road_fund_cost;

    g_fund_spent_fire = row_fire_budget.alloc   = FUND_ALLOC(fire_fund_cost,   row_fire_budget.percent);
    g_pol2_spent      = row_police_budget.alloc = FUND_ALLOC(fund_cost_police, row_police_budget.percent);
    g_road_fund_spent = row_road_budget.alloc   = FUND_ALLOC(road_fund_cost,   row_road_budget.percent);
    g_funding_cost_total = g_fund_spent_fire + g_pol2_spent + g_road_fund_spent;

    cash = g_tax_fund + g_total_funds;
    if (cash < g_funding_cost_total) {               /* short of cash: scale back */
        auto_ok = NO;
        if (cash < g_road_fund_spent) {              /* roads take what is there, others zeroed */
            if (road_fund_cost != 0)
                row_road_budget.percent = cash * 100 / road_fund_cost;
            row_road_budget.alloc = g_road_fund_spent = FUND_ALLOC(road_fund_cost, row_road_budget.percent);
            row_fire_budget.alloc = 0;
            row_fire_budget.percent = 0;
            g_fund_spent_fire = 0;
            row_police_budget.alloc = 0;
            row_police_budget.percent = 0;
            g_pol2_spent = 0;
        }
        cash -= g_road_fund_spent;
        if (cash < g_fund_spent_fire) {              /* then fire */
            if (fire_fund_cost != 0)
                row_fire_budget.percent = cash * 100 / fire_fund_cost;
            row_fire_budget.alloc = g_fund_spent_fire = FUND_ALLOC(fire_fund_cost, row_fire_budget.percent);
            row_police_budget.alloc = 0;
            row_police_budget.percent = 0;
            g_pol2_spent = 0;
        }
        cash -= g_fund_spent_fire;
        if (fund_cost_police != 0)                   /* police get whatever remains */
            row_police_budget.percent = cash * 100 / fund_cost_police;
        row_police_budget.alloc = g_pol2_spent = FUND_ALLOC(fund_cost_police, row_police_budget.percent);
    }
    g_funding_cost_total = g_fund_spent_fire + g_pol2_spent + g_road_fund_spent;

    if (auto_ok == NO || show_dialog != 0) {
        setup_budget_dialog(show_dialog, msg);
        if (show_dialog == 0)                        /* auto-review path still commits */
            g_total_funds += g_tax_fund - g_funding_cost_total;
    } else {
        g_total_funds += g_tax_fund - g_funding_cost_total;
    }
    updat4_title(WIN_MAPS);
}


void event2_wait(tree, obj, row)
register OBJECT *tree;
short obj;
register short row;                              /* the arrow object, then the budget row */
{
    static long * budget_fund_dest_ptrs[3] = { &g_road_fund_spent, &g_pol2_spent, &g_fund_spent_fire };

    short     delta;
    GRECT     rect;
    EVNT_MASK ev;
    short     msg[8];
    register short ctr, limit;
    register BUDGET_ROW *r;

    obj_calc_offset(tree, obj, &rect);
    delta = (row & 1) ? 1 : -1;                  /* odd arrow = up (+1), even = down (-1) */
    row = (row - 1) >> 1;                        /* 0=road 1=police 2=fire 3=tax          */
    r = row_ptrs_budget[row];
    limit = 20;                                  /* apply a step, then shrink the delay    */
    ctr = 20;
    for (;;) {
        if (++ctr > limit) {                     /* time for the next step */
            ctr = 0;
            if ((limit -= 4) < 0)                /* accelerate (delay floors at 0) */
                limit = 0;

            if (row != 3) {                      /* funding: clamp 0..100%, re-cost + afford check */
                r->percent += delta;
                if (r->percent < 0)
                    r->percent = 0;
                else if (r->percent > 100)
                    r->percent = 100;
                r->alloc = r->cost * (long)r->percent / 100L;
                *budget_fund_dest_ptrs[row] = r->alloc;
                g_funding_cost_total = g_road_fund_spent + g_fund_spent_fire + g_pol2_spent;
                if (g_funding_cost_total > g_total_funds + g_tax_fund) {   /* over budget: undo */
                    r->percent -= delta;
                    r->alloc = r->cost * (long)r->percent / 100L;
                    *budget_fund_dest_ptrs[row] = r->alloc;
                    g_funding_cost_total = g_road_fund_spent + g_fund_spent_fire + g_pol2_spent;
                } else
                    draw_budget_balance(YES);
            } else {                             /* tax rate: clamp 0..20% */
                r->percent += delta;
                if (r->percent < 0)
                    r->percent = 0;
                else if (r->percent > 20)
                    r->percent = 20;
                g_city_tax = r->percent;
            }
            row_update_budget(row, YES);
        }
        ev = evnt_multi(MU_TIMER | MU_M1 | MU_BUTTON, 1, 1, 0,
                        1, rect.g_x, rect.g_y, rect.g_w, rect.g_h,   /* M1: leaving the arrow */
                        0, 0, 0, 0, 0,
                        msg, 0, 0,
                        &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                        &g_ev_kstate, &g_ev_key, &g_ev_clicks);
        if (ev & (MU_M1 | MU_BUTTON))            /* pointer left or button released: stop */
            break;
        if (row != 3)                        /* the != form: the original puts
                                                the task_yield(0) inline */
            task_yield(0L);
        else
            task_yield(1L);                      /* tax row runs a touch slower */
    }
    check_deselected_obj(tree, obj);             /* pop the arrow back up */
}
