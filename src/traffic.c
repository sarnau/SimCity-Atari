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

/* Tiles a road/rail/wire crossing can pass through (rail, power, bridge+wire). */
BOOL is_transit_tile(tile)
TILE_TYPE tile;
{
    return (tile == BRWH  || tile == BRWV  ||
            tile == HPOWER || tile == VPOWER ||
            tile == HRAIL  || tile == VRAIL) ? YES : NO;
}

/* True if traffic can drive on a tile (road or rail, but NOT a power line). */
short road_test(tile)
uint tile;
{
    uint t = tile & TILE_TYPEMASK;
    if (t < HBRIDGE)              return 0;   /* dirt/water/rubble/fire */
    if (t >= HPOWER && t < HRAIL) return 0;   /* power lines: conductive, not drivable */
    if (t > VRAILROAD)            return 0;   /* above the rail range   */
    return 1;                                 /* road (HBRIDGE..) or rail (HRAIL..VRAILROAD) */
}

/* True if a tile can be damaged by a disaster (a developed, non-zone-centre tile). */
BOOL is_vulnerable_tile(tile)
TILE_TYPE tile;
{
    TILE_TYPE t = tile & TILE_TYPEMASK;
    if (t < RESBASE)        return NO;        /* below the zone range        */
    if (t >= LIGHTNINGBOLT) return NO;        /* above the damageable range  */
    return (tile & TILE_ZONE) ? NO : YES;     /* zone-centre tiles are spared */
}

/* Per-tile pollution contribution (Micropolis GetPValue): +ve pollutes, -ve cleans. */
short get_tile_pollution(tile)
int tile;
{
    if (tile >= FIRESTBASE)  return 0;
    if (tile >= PORTBASE)    return 60;       /* coal plant / heavy industry / seaport */
    if (tile >= 0x26d)       return 50;       /* built-up industrial zone (no named tile) */
    if (tile >= HPOWER)      return 0;        /* power / rail / res / com */
    if (tile >= HTRFBASE)    return 25;       /* heavy traffic */
    if (tile >= LTRFBASE)    return 10;       /* light traffic */
    if (tile >= HBRIDGE)     return 0;        /* roads */
    if (tile > FIRE)         return 60;       /* fire */
    if (tile >= RADIOACTIVE) return -40;      /* radioactive */
    return 0;
}

/* Clamped Manhattan distance from (x,y) to the city centre (capped at 32). */
int dist_to_center(x, y)
int x;
int y;
{
    int dx = (x > g_center_x) ? x - g_center_x : g_center_x - x;
    int dy = (y > g_center_y) ? y - g_center_y : g_center_y - y;
    int d  = dx + dy;
    return (d > 0x20) ? 0x20 : d;
}

/* --------------------------------------------------------- map / stack access */

/* Tile type (& TILE_TYPEMASK) one step from (sim_x,sim_y); DIRT at the map edge.
   dir: 0 = north, 1 = east, 2 = south, 3 = west. */
TILE_TYPE get_from_map(dir)
short dir;
{
    switch (dir) {
    case 0: return (sim_y < 1)   ? DIRT : (map_col_ptrs[sim_x][sim_y - 1] & TILE_TYPEMASK);
    case 1: return (sim_x < 119) ? (map_col_ptrs[sim_x + 1][sim_y] & TILE_TYPEMASK) : DIRT;
    case 2: return (sim_y < 99)  ? (map_col_ptrs[sim_x][sim_y + 1] & TILE_TYPEMASK) : DIRT;
    case 3: return (sim_x < 1)   ? DIRT : (map_col_ptrs[sim_x - 1][sim_y] & TILE_TYPEMASK);
    }
    return DIRT;
}

/* NB: push_pos / pull_pos (the backtrack stack) and find_perimeter_road (scan the
   12 perimeter tiles of a zone for a road) are hand-written assembly - see
   asm/traffic.s. */

/* ---------------------------------------------------------------- the driver */

/* Step the traffic cursor one tile in a random drivable direction (never straight
   back the way we came).  `push & 1` records the new position on the stack.
   Returns 1 if it moved (Micropolis TryGo). */
short try_go(push)
uint push;
{
    uint start = sim_rand(3), i;
    for (i = start; i < start + 4; i++) {
        uint dir = i & 3;
        if (dir == (uint)g_last_drive_dir) continue;   /* don't reverse */
        if (road_test(get_from_map(dir))) {
            move_sim_pos(dir);
            g_last_drive_dir = (dir + 2) & 3;           /* remember the way back */
            if (push & 1) push_pos();
            return 1;
        }
    }
    return 0;
}

/* NB: drive_done (did the cursor reach a destination-zone tile?) is hand-written
   assembly - see asm/traffic.s. */

/* Random-walk up to ~30 steps from the current zone toward a destination zone,
   backtracking through the position stack on dead ends.  Returns 1 if a
   destination was reached - the core of traffic generation (Micropolis TryDrive). */
short try_drive()
{
    uint step = 0;
    g_last_drive_dir = 5;                 /* 5 = "none" so the first step is free */
    for (;;) {
        if (step > 0x1d) return 0;        /* out of moves */
        if (try_go(step)) {               /* moved (pushes pos on odd steps) */
            if (drive_done()) return 1;
        } else {                          /* dead end: pop and take a penalty */
            if (g_traffic_stack_ptr == 0) return 0;
            g_traffic_stack_ptr--;
            step += 3;
        }
        step++;
    }
}

/* Route traffic from the current zone (sim_x,sim_y) to the nearest `dest_type` zone: find a
   bordering road, then drive the road network toward the destination.  Returns 1 on a route
   found (its roads' traffic bumped via traffic_scan), 0 if none reachable, -1 if no road at
   all.  The scan cursor is saved and restored across the drive. */
short make_traffic(dest_type)
static short dest_type;
{
    short save_x = sim_x, save_y = sim_y;
    short result;

    g_traffic_dest_type = dest_type;
    g_traffic_stack_ptr = 0;
    if (find_perimeter_road() == 0)
        return -1;                                   /* zone isn't next to a road */

    if (try_drive() == 0) {
        result = 0;                                  /* no route to a destination zone */
    } else {
        traffic_scan();                              /* lay traffic along the driven route */
        result = 1;
    }
    sim_x = save_x;
    sim_y = save_y;
    return result;
}

/* ---- traffic-routing helpers (frameless C: register-variable locals, no LINK frame) ---- */

/* Push the current scan position onto the route-backtrack stack. */
void push_pos()
{
    g_traffic_stack_ptr++;
    g_traffic_stack_x[g_traffic_stack_ptr] = sim_x;
    g_traffic_stack_y[g_traffic_stack_ptr] = sim_y;
}

/* Pop the last scan position back off the route-backtrack stack. */
void pull_pos()
{
    sim_x = g_traffic_stack_x[g_traffic_stack_ptr];
    sim_y = g_traffic_stack_y[g_traffic_stack_ptr];
    g_traffic_stack_ptr--;
}

/* Scan the 12 tiles bordering the current zone footprint for a road; on the first one found,
   move the cursor onto it and return 1.  Returns 0 if the zone has no adjacent road. */
short find_perimeter_road()
{
    static short perimeter_dx[12] = {
    -1, 0, 1, 2, 2, 2, 1, 0, -1, -2, -2, -2
};
    static short perimeter_dy[12] = {
    -2, -2, -2, -1, 0, 1, 2, 2, 2, 1, 0, -1
};

    short cx = sim_x, cy = sim_y;
    int i;

    for (i = 0; i <= 11; i++) {
        int x, y;

        if ((i & 7) == 7) task_yield(0);
        x = perimeter_dx[i] + cx;
        y = perimeter_dy[i] + cy;
        if (in_map_bounds(x, y) != NO && road_test(map_col_ptrs[x][y]) != 0) {
            sim_x = x;
            sim_y = y;
            return 1;
        }
    }
    return 0;
}

/* True once a destination-type zone borders the current tile: check the 4 neighbours against
   the [lo,hi] tile range for g_traffic_dest_type. */
short drive_done()
{
    static TILE_TYPE drive_dest_tile_lo[3] = {
    COMBASE, HOUSE, HOUSE
};
    static TILE_TYPE drive_dest_tile_hi[3] = {
    NUCLEAR, PORT, COMBASE
};

    int dir;

    for (dir = 0; dir <= 3; dir++) {
        int tile = get_from_map(dir);
        if (tile >= drive_dest_tile_lo[g_traffic_dest_type] &&
            tile <= drive_dest_tile_hi[g_traffic_dest_type])
            return 1;
    }
    return 0;
}

/* Lay traffic down along a driven route: walk back down the routing stack and bump the 2x
   traffic-density overlay (+50, capped 240) under each road tile; a maxed cell records the
   jam location for the traffic helicopter.  Frameless C - no LINK frame. */
void traffic_scan()
{
    int n = g_traffic_stack_ptr;

    while (n >= 1) {
        uint type;

        pull_pos();
        if ((n & 0xf) == 0xf) task_yield(0);
        if (in_map_bounds(sim_x, sim_y) == NO)
            return;
        type = map_col_ptrs[sim_x][sim_y] & TILE_TYPEMASK;
        if (type > 0x3f && type < HPOWER) {          /* a road tile */
            int d = traffic_density_ptrs[sim_x >> 1][sim_y >> 1] + 0x32;
            if (d > 0xf0) {
                d = 0xf0;
                g_chopper_dest_x = sim_x << 4;       /* remember the worst jam */
                g_chopper_dest_y = sim_y << 4;
            }
            traffic_density_ptrs[sim_x >> 1][sim_y >> 1] = (char)d;
        }
        n--;
    }
}
