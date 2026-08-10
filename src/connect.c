/*
 * connect.c - Tile connection / build dispatcher  (Track B reconstruction, Phase 4)
 *
 * The player-build subsystem: place a road/rail/wire, bulldoze, or just fix up the
 * connection graphics of a tile and its neighbours (ConnecTile in Micropolis).
 *
 * These helpers are hand-written in the binary to share four CPU registers instead
 * of passing arguments - a "funds transaction" threaded across the whole call chain:
 *
 *     D5 = funds still available      D6 = cost of the current step
 *     D4 = status (0 = ok, else MSG_*) A0 = the tile being worked
 *
 * connect_tile() seeds D5 from g_total_funds, D4 = 0, then every path falls into
 * funds_commit(), which writes the balance back to g_total_funds and returns the
 * status.  A failed step leaves D5 untouched, so the balance is effectively restored.
 * We model the three funds registers as file-statics and keep the tile as an argument.
 *
 * NB: do_roads / lay_wire / lay_rail (the per-type placement) and fix_single_tile
 * (the connection autotiler) belong to this same module and use the same convention,
 * but are still register-heavy in the decompile and left in the band file for now.
 *
 * Tile values use the TILE_TYPE / TILE_FLAGS enums.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* --- band-file bodies (same funds convention), called from here --- */
extern void do_roads(void);         /* place a road, joining neighbours    */
extern void lay_wire(void);         /* place a power line                  */
extern void lay_rail(void);         /* place rail                          */
extern void fix_single_tile(TILE_TYPE *tile);   /* recompute one tile's connection frame */

/* ---------------------------------------------------------- funds transaction */
static long  txn_funds;     /* D5: balance available during the build */
static long  txn_cost;      /* D6: cost of the current step           */
static short txn_status;    /* D4: 0 = ok, else the MSG_* to report   */

/* Can the current step be paid for?  If not, flag it and report unaffordable. */
static int funds_check_afford(void)
{
    if (txn_funds < txn_cost) { txn_status = MSG_INSUFFICIENT_FUNDS; return 0; }
    return 1;
}

/* Charge the current step against the running balance. */
static void funds_deduct(void)
{
    txn_funds -= txn_cost;
    txn_status = 0;
}

/* Write the running balance back to the treasury and return the step status. */
static short funds_commit(void)
{
    g_total_funds = txn_funds;
    return txn_status;
}

/* ------------------------------------------------------------------- bulldoze */

/* Bulldoze one tile for $1: clears it to DIRT, or back to RIVER if it was a
   bridge / power / rail crossing over water.  (conn_tile / the CONNECT_BULLDOZE cmd) */
static void conn_tile(TILE_TYPE *tile)
{
    uint base;

    txn_cost = 1;
    if (!funds_check_afford()) return;
    if (!(*tile & TILE_BULLDOZABLE)) { txn_status = MSG_CANT_BULLDOZE; return; }

    funds_deduct();
    base = neutralize_road(*tile);
    if (base == HBRIDGE || base == VBRIDGE ||       /* road / power / rail over water */
        base == HPOWER  || base == VPOWER  ||
        base == HRAIL   || base == VRAIL)
        *tile = RIVER;
    else
        *tile = DIRT;
}

/* Auto-bulldoze the target before building (only when g_auto_bulldoze is on): clears
   rubble/fire/flood/debris to DIRT for $1, but never touches an existing road/rail/
   wire or bare dirt.  Leaves txn_status set if it could not be paid for. */
static void lay_doze(TILE_TYPE *tile)
{
    uint base;

    if (g_auto_bulldoze == NO)        return;
    if (!(*tile & TILE_BULLDOZABLE))  return;

    base = neutralize_road(*tile);
    if (base != LASTTINYEXP) {                  /* tiny-explosion debris always clears */
        if (base >= HBRIDGE) return;            /* road/rail/wire/building: keep it    */
        if (base == DIRT)    return;
    }
    txn_cost = 1;
    if (!funds_check_afford()) return;
    funds_deduct();
    *tile = DIRT;
}

/* --------------------------------------------------------------- fix graphics */

/* Recompute the connection frame of `tile` and each in-bounds 4-neighbour after a
   change.  The map is column-major (100 tiles/column), so +/-1 is a row step and
   +/-100 a column step. */
static void fix_zone(TILE_TYPE *tile, int x, int y)
{
    fix_single_tile(tile);
    if (y - 1 >= 0)  fix_single_tile(tile - 1);      /* north */
    if (x + 1 < 120) fix_single_tile(tile + 100);    /* east  */
    if (y + 1 < 100) fix_single_tile(tile + 1);      /* south */
    if (x - 1 >= 0)  fix_single_tile(tile - 100);    /* west  */
}

/* ---------------------------------------------------------------- dispatcher */

/* Top-level build/connect at (x,y).  Runs the requested command inside a funds
   transaction and returns 0 on success or the MSG_* explaining the failure.
   For ROAD/WIRE/RAIL the target is auto-bulldozed first; if that can't be paid
   for, the build is abandoned before any tile is placed. */
short connect_tile(uint x, uint y, TILE_TYPE *tile, CONNECT_CMD command)
{
    txn_status = 0;
    txn_funds  = g_total_funds;

    if (x >= 120 || y >= 100)
        return funds_commit();                  /* off-map: no-op, funds unchanged */

    switch (command) {
    case CONNECT_FIX:
        fix_zone(tile, x, y);
        break;
    case CONNECT_BULLDOZE:
        conn_tile(tile);
        fix_zone(tile, x, y);
        break;
    case CONNECT_ROAD:
    case CONNECT_WIRE:
    case CONNECT_RAIL:
        lay_doze(tile);                         /* auto-bulldoze first */
        if (txn_status != 0)                    /* couldn't afford it: abort */
            break;
        if      (command == CONNECT_ROAD) do_roads();
        else if (command == CONNECT_WIRE) lay_wire();
        else                              lay_rail();
        fix_zone(tile, x, y);
        break;
    }
    return funds_commit();
}
