/*
 * traffic.c - Traffic engine + tile predicates  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile into real, readable C: faithful to the
 * original logic, but with proper types, structured control flow, and the register
 * artifacts (undefined4 / CONCAT22 / in_D0) removed.  This is the Micropolis
 * traffic-generation subsystem - a random walk over drivable tiles from a zone's
 * perimeter toward a destination zone type - plus the shared tile predicates.
 *
 * These definitions supersede the auto-generated bodies in src/10_sim_core.c and
 * refine a few prototypes vs. the raw simcity.h (e.g. get_from_map returns a tile,
 * not ulong).  Sozobon C: `int` is 16-bit.
 *
 * Four helpers here were hand-written in 68000 assembly (no LINK frame) and live in
 * asm/traffic.s instead: push_pos, pull_pos, find_perimeter_road, drive_done.
 */
#include "../include/simcity.h"

/* ----------------------------------------------------------------- predicates */


/* TRAFFIC's own .bss, 0x6d93e..0x6d9c0 - the drive stack and where the last trip ended. */
static short g_stack_ptr_traffic;	/* 0x0006d93e */
static short g_traffic_stack_x[31];	/* 0x0006d940 */
static short g_tra3_y[31];	/* 0x0006d97e */
static short g_last_drive_dir;	/* 0x0006d9bc */
static short g_tra2_type;	/* 0x0006d9be */

short make_traffic(dest_type)
short dest_type;
{
    short save_x = sim_x, save_y = sim_y;

    /* No result variable, and both failure returns sit after the main path -
       the original branches forward to them rather than returning inline. */
    g_tra2_type = dest_type;
    g_stack_ptr_traffic = 0;
    if (find_perimeter_road() != 0) {
        if (try_drive() != 0) {
            scan_traffic();                          /* lay traffic along the driven route */
            sim_x = save_x;
            sim_y = save_y;
            return 1;
        }
        sim_x = save_x;                              /* no route to a destination zone */
        sim_y = save_y;
        return 0;
    }
    return -1;                                       /* zone isn't next to a road */
}

short scan_traffic()
{
    register short n, d, x, y;

    n = g_stack_ptr_traffic;
    while (n > 0) {
        pull_pos();
        if ((n & 0xf) == 0xf) task_yield(0L);
        x = sim_x;
        y = sim_y;
        /* Nested: the only "return 0" sits after the body, just before the
           epilogue, and the normal loop exit skips over it. */
        if (in_map_bounds(x, y) != NO) {
            d = map_col_ptrs[x][y] & TILE_TYPEMASK;
            if (d >= 64 && d < HPOWER) {             /* a road tile */
                d = densi_ptrs_tra[x >> 1][y >> 1];
                d += 50;
                if (d > 240) {
                    d = 240;
                    g_chopper_dest_x = x << 4;       /* remember the worst jam */
                    g_dest_y_chopper = y << 4;
                }
                densi_ptrs_tra[x >> 1][y >> 1] = d;
            }
            n--;
        } else {
            return 0;
        }
    }
}

/* Push the current scan position onto the route-backtrack stack. */
void push_pos()
{
    g_stack_ptr_traffic++;
    g_traffic_stack_x[g_stack_ptr_traffic] = sim_x;
    g_tra3_y[g_stack_ptr_traffic] = sim_y;
}

/* Pop the last scan position back off the route-backtrack stack. */
void pull_pos()
{
    sim_x = g_traffic_stack_x[g_stack_ptr_traffic];
    sim_y = g_tra3_y[g_stack_ptr_traffic];
    g_stack_ptr_traffic--;
}

/* --------------------------------------------------------- map / stack access */

/* Tile type (& TILE_TYPEMASK) one step from (sim_x,sim_y); DIRT at the map edge.
   dir: 0 = north, 1 = east, 2 = south, 3 = west. */
short find_perimeter_road()
{
    static short perimeter_dx[12] = {
    -1, 0, 1, 2, 2, 2, 1, 0, -1, -2, -2, -2
};
    static short perimeter_dy[12] = {
    -2, -2, -2, -1, 0, 1, 2, 2, 2, 1, 0, -1
};

    register int x, y;                 /* d3, d4 */
    register int i;                    /* d5 */
    register short cx, cy;             /* d6, d7 */
    register short *pdx;
    register short *pdy;

    cx = sim_x;                        /* the original sets these two first */
    cy = sim_y;
    pdx = perimeter_dx;
    pdy = perimeter_dy;
    for (i = 0; i < 12; i++) {
        if ((i & 7) == 7) task_yield(0);
        x = cx + *pdx++;
        y = cy + *pdy++;
        if (in_map_bounds(x, y) != NO && road_test(map_col_ptrs[x][y]) != 0) {
            sim_x = x;
            sim_y = y;
            return 1;
        }
    }
    return 0;
}

/* NB: push_pos / pull_pos (the backtrack stack) and find_perimeter_road (scan the
   12 perimeter tiles of a zone for a road) are hand-written assembly - see
   asm/traffic.s. */

/* ---------------------------------------------------------------- the driver */

/* Step the traffic cursor one tile in a random drivable direction (never straight
   back the way we came).  `push & 1` records the new position on the stack.
   Returns 1 if it moved (Micropolis TryGo). */
short try_drive()
{
    short step;                                      /* -2 */

    g_last_drive_dir = 5;                 /* 5 = "none" so the first step is free */
    step = 0;
    /* Nested, like scan_traffic: the out-of-moves return sits at the end. */
    for (;;) {
        if (step < 30) {
            if (try_go(step)) {           /* moved (pushes pos on odd steps) */
                if (drive_done()) return 1;
            } else if (g_stack_ptr_traffic != 0) {   /* dead end: pop and take a penalty */
                g_stack_ptr_traffic--;
                step += 3;
            } else {
                return 0;
            }
            step++;
        } else {
            return 0;                     /* out of moves */
        }
    }
}

/* NB: drive_done (did the cursor reach a destination-zone tile?) is hand-written
   assembly - see asm/traffic.s. */

/* Random-walk up to ~30 steps from the current zone toward a destination zone,
   backtracking through the position stack on dead ends.  Returns 1 if a
   destination was reached - the core of traffic generation (Micropolis TryDrive). */
short try_go(push)
short push;
{
    register short i;                                /* d3 */
    register short dir;                              /* d4 */
    short start;                                     /* -2, the one frame word */

    start = sim_rand(3);
    for (i = start; i < start + 4; i++) {
        dir = i & 3;
        if (dir == g_last_drive_dir) continue;       /* don't reverse */
        if (road_test(get_from_map(dir))) {
            move_sim_pos(dir);
            g_last_drive_dir = (dir + 2) & 3;        /* remember the way back */
            if (push & 1) push_pos();
            return 1;
        }
    }
    return 0;
}

/* Route traffic from the current zone (sim_x,sim_y) to the nearest `dest_type` zone: find a
   bordering road, then drive the road network toward the destination.  Returns 1 on a route
   found (its roads' traffic bumped via scan_traffic), 0 if none reachable, -1 if no road at
   all.  The scan cursor is saved and restored across the drive. */
TILE_TYPE get_from_map(dir)
short dir;
{
    switch (dir) {
    case 0: return (sim_y > 0)   ? (map_col_ptrs[sim_x][sim_y - 1] & TILE_TYPEMASK) : DIRT;
    case 1: return (sim_x < 119) ? (map_col_ptrs[sim_x + 1][sim_y] & TILE_TYPEMASK) : DIRT;
    case 2: return (sim_y < 99)  ? (map_col_ptrs[sim_x][sim_y + 1] & TILE_TYPEMASK) : DIRT;
    case 3: return (sim_x > 0)   ? (map_col_ptrs[sim_x - 1][sim_y] & TILE_TYPEMASK) : DIRT;
    }
    return DIRT;
}

/* ---- traffic-routing helpers (frameless C: register-variable locals, no LINK frame) ---- */

short drive_done()
{
    static TILE_TYPE drive_dest_tile_lo[3] = {
    COMBASE, HOUSE, HOUSE
};
    static TILE_TYPE drive_dest_tile_hi[3] = {
    NUCLEAR, PORT, COMBASE
};

    register int dir;
    register int tile;
    register TILE_TYPE *lo = drive_dest_tile_lo;
    register TILE_TYPE *hi = drive_dest_tile_hi;

    for (dir = 0; dir < 4; dir++) {
        tile = get_from_map(dir);
        if (tile >= lo[g_tra2_type] &&
            tile <= hi[g_tra2_type])
            return 1;
    }
    return 0;
}

/* True if traffic can drive on a tile (road or rail, but NOT a power line). */
short road_test(tile)
register short tile;                      /* d3 - masked in place, no local */
{
    tile &= TILE_TYPEMASK;
    if (tile < HBRIDGE)                 return 0;   /* dirt/water/rubble/fire */
    if (tile > VRAILROAD)               return 0;   /* above the rail range   */
    if (tile >= HPOWER && tile < HRAIL) return 0;   /* power lines: conductive, not drivable */
    return 1;                                       /* road (HBRIDGE..) or rail */
}

/* Scan the 12 tiles bordering the current zone footprint for a road; on the first one found,
   move the cursor onto it and return 1.  Returns 0 if the zone has no adjacent road. */

/* True once a destination-type zone borders the current tile: check the 4 neighbours against
   the [lo,hi] tile range for g_tra2_type. */

/* Lay traffic down along a driven route: walk back down the routing stack and bump the 2x
   traffic-density overlay (+50, capped 240) under each road tile; a maxed cell records the
   jam location for the traffic helicopter.  Frameless C - no LINK frame. */
