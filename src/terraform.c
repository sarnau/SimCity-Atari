/*
 * terraform.c - Terrain generation  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile.  The full random-map generator: generate_terrain
 * dispatches to make_island or the river/lake/tree passes (set_river_start, do_rivers ->
 * do_big_river/do_small_river -> plot_big_river/plot_small_river over the brush patterns,
 * make_lakes, do_trees -> tree_splash), then smooth_river / smooth_trees tidy the raw fill
 * and tree markers into the correct edge tiles by looking at each tile's 4 neighbours.
 *
 * Tile values use the TILE_TYPE enum.  Sozobon C: int = 16-bit.  The generator
 * entry points are frameless C (void/no-arg, so no LINK frame).
 */
#include "../include/simcity.h"

/* Woods tiles carry both the burnable and bulldozable flags. */
#define WOODS_FLAGS  (TILE_BURNABLE | TILE_BULLDOZABLE)

/* Scatter up to 9 lakes; each is a cluster of 2..13 river blobs around a random spot. */
void make_lakes()
{
    int lakes = sim_rand(10);
    int i;

    for (i = 0; i < lakes; i++) {
        int bx = sim_rand(99);
        int by = sim_rand(0x50);
        int blobs = sim_rand(0xc) + 2;
        int j;
        for (j = 0; j < blobs; j++) {
            g_gen_x = sim_rand(0xc) + bx + 4;
            g_gen_y = sim_rand(0xc) + by + 4;
            if (sim_rand(4) == 0) plot_big_river();
            else                  plot_small_river();
        }
    }
}

/* Convert raw river-fill markers (tile value 3) into the proper river-edge tile for
   their neighbourhood: build a 4-bit mask of which neighbours are land, look it up in
   river_edge_table, and dither non-solid edges for a natural shoreline. */
void smooth_river()
{
    TILE_TYPE *tile = map_col_ptrs[0];
    int x, y, i;

    for (x = 0; x < 120; x++)
        for (y = 0; y < 100; y++, tile++) {
            uint mask = 0;                               /* K&R: declarations before statements */
            short edge;
            if (*tile != 3)                              /* 3 = raw river-fill marker */
                continue;
            for (i = 0; i < 4; i++) {
                int nx = river_smooth_dx[i] + x;
                int ny = river_smooth_dy[i] + y;
                mask <<= 1;
                if (in_map_bounds(nx, ny) && map_col_ptrs[nx][ny] != 0)
                    mask |= 1;                           /* neighbour is land */
            }
            edge = river_edge_table[mask & 0xf];
            if (edge != RIVER && sim_rand(1) != 0)       /* dither the shoreline variant */
                edge++;
            *tile = edge;
        }
}

/* Same idea for forests: tidy each woods tile (WOODS_FLAGS set) into the right tree-edge
   tile from its burnable neighbours; isolated tiles become bare dirt. */
void smooth_trees()
{
    TILE_TYPE *tile = map_col_ptrs[0];
    int x, y, i;

    for (x = 0; x < 120; x++)
        for (y = 0; y < 100; y++, tile++) {
            uint mask = 0;                               /* K&R: declarations before statements */
            short edge;
            if ((*tile & WOODS_FLAGS) != WOODS_FLAGS)    /* only actual woods tiles */
                continue;
            for (i = 0; i < 4; i++) {
                int nx = tree_smooth_dx[i] + x;
                int ny = tree_smooth_dy[i] + y;
                mask <<= 1;
                if (in_map_bounds(nx, ny) && (map_col_ptrs[nx][ny] & TILE_BURNABLE))
                    mask |= 1;                           /* neighbour is also woods */
            }
            edge = tree_edge_table[mask & 0xf];
            if (edge == 0) {
                *tile = DIRT;                            /* no neighbours: clear the lone tree */
            } else {
                if (edge != WOODS && ((x + y) & 1))      /* checkerboard variant */
                    edge -= 8;
                *tile = edge + WOODS_FLAGS;
            }
        }
}

/* Advance the river-drawing cursor (g_gen_x, g_gen_y) one step in direction dir (0..7). */
void move_river_pos(dir)
uint dir;
{
    g_gen_x += river_move_dx[dir & 7];
    g_gen_y += river_move_dy[dir & 7];
}

/* Lay a river/channel tile at (g_gen_x+dx, g_gen_y+dy): fills empty land, and overwrites
   existing water only when carving a channel through a river. */
void put_river_tile(tile, dx, dy)
int tile;
int dx;
int dy;
{
    int x, y;
    uint cur;

    if (tile == 0)
        return;
    x = g_gen_x + dx;
    y = g_gen_y + dy;
    if (in_map_bounds(x, y) == NO)
        return;
    cur = map_col_ptrs[x][y];
    if (cur == 0 ||
        (((cur & TILE_TYPEMASK) != RIVER || tile == CHANNEL) && (cur & TILE_TYPEMASK) != CHANNEL))
        map_col_ptrs[x][y] = tile;
}

/* Random-walk a clump of woods out from (x,y): take rand(150)+50 steps in random
   directions, dropping a tree on each empty tile, stopping if the walk leaves the map. */
void tree_splash(x, y)
short x;
short y;
{
    int steps = sim_rand(150) + 50;
    int i;

    g_gen_x = x;
    g_gen_y = y;
    for (i = 0; i < steps; i++) {
        move_river_pos(sim_rand(7));                 /* step the pen a random direction */
        if (in_map_bounds(g_gen_x, g_gen_y) == NO)
            return;
        if (map_col_ptrs[g_gen_x][g_gen_y] == DIRT)
            map_col_ptrs[g_gen_x][g_gen_y] = WOODS | WOODS_FLAGS;
    }
}

/* ---------------------------------------------- terrain generator (frameless C: no LINK frame) */

/* Stamp the 9x9 big-river brush from big_river_pattern[] at the current pen (g_gen_x,g_gen_y). */
void plot_big_river()
{
    short *pat = big_river_pattern;
    int dx, dy;

    for (dx = 0; dx < 9; dx++)
        for (dy = 0; dy < 9; dy++)
            put_river_tile(*pat++, dx, dy);
}

/* Stamp the 6x6 small-river brush from small_river_pattern[] at the current pen. */
void plot_small_river()
{
    short *pat = small_river_pattern;
    int dx, dy;

    for (dx = 0; dx < 6; dx++)
        for (dy = 0; dy < 6; dy++)
            put_river_tile(*pat++, dx, dy);
}

/* Random-walk a big river across the map: plot the brush, wobble the heading, and occasionally
   snap back to the base direction, until the pen leaves the map. */
void do_big_river()
{
    while (in_map_bounds(g_gen_x + 4, g_gen_y + 4) != NO) {
        plot_big_river();
        if (sim_rand(10) > 4) g_river_dir++;
        if (sim_rand(10) > 4) g_river_dir--;
        if (sim_rand(10) == 0) g_river_dir = g_river_dir2;
        move_river_pos(g_river_dir);
    }
}

/* As do_big_river, but the narrow brush and slightly different wobble odds. */
void do_small_river()
{
    while (in_map_bounds(g_gen_x + 3, g_gen_y + 3) != NO) {
        plot_small_river();
        if (sim_rand(10) > 5) g_river_dir++;
        if (sim_rand(10) > 5) g_river_dir--;
        if (sim_rand(0xc) == 0) g_river_dir = g_river_dir2;
        move_river_pos(g_river_dir);
    }
}

/* Pick a random river source near the map centre and park the pen there. */
void set_river_start()
{
    g_river_start_x = sim_rand(0x28) + 0x28;
    g_river_start_y = sim_rand(0x21) + 0x21;
    g_gen_x = g_river_start_x;
    g_gen_y = g_river_start_y;
}

/* The map-generation RNG (sim_rand): a four-tap additive (lagged-Fibonacci) generator over the
   five words of g_mapgen_rng - it drives terrain generation only (rivers/lakes/trees), and is
   distinct from the simulation RNG g_sim_rng that Rand/mixrand use.  Each call sums the four
   live taps (word arithmetic, so mod 2^16),
   shifts the state up one slot, and drops the sum into slot 0 (also the seed slot poked by
   generate_terrain); the low 15 bits of that sum are then scaled to an integer in the closed
   range 0..range.  The original returns the divide's remainder in the high word of D0 too,
   but every caller uses only the low-word result. */
short sim_rand(range)
short range;
{
    short  i;
    ushort sum = 0;
    short  divisor, result;

    for (i = 3; i >= 0; i--) {                     /* sum taps 0..3, shifting each up a slot */
        sum += g_mapgen_rng[i];
        g_mapgen_rng[i + 1] = g_mapgen_rng[i];
    }
    g_mapgen_rng[0] = sum;

    divisor = 0x7fff / (range + 1);
    result  = (short)(sum & 0x7fff) / divisor;
    if (result > range)                            /* sum==0x7fff can overshoot by one: clamp */
        result = range;
    return result;
}

/* Two rolls of sim_rand(range) returning the smaller - biases the result toward the low
   end of [0, range), keeping the random river-branch offsets modest. */
short rand_min2(range)
short range;
{
    short a = sim_rand(range);
    short b = sim_rand(range);
    return (a < b) ? a : b;
}

/* Draw the main river system: two big rivers from the source in opposite directions, then a
   small tributary. */
void do_rivers()
{
    g_river_dir = sim_rand(3);
    g_river_dir2 = g_river_dir;
    do_big_river();

    g_gen_x = g_river_start_x;
    g_gen_y = g_river_start_y;
    g_river_dir ^= 4;                                /* opposite heading for the second branch */
    g_river_dir2 = g_river_dir;
    do_big_river();

    g_gen_x = g_river_start_x;
    g_gen_y = g_river_start_y;
    g_river_dir2 = sim_rand(3);
    do_small_river();
}

/* Scatter rand(100)+50 clumps of woods across the map, then smooth the tree edges twice. */
void do_trees()
{
    int n = sim_rand(100) + 0x32, i;

    for (i = 0; i < n; i++)
        tree_splash(sim_rand(0x77), sim_rand(99));
    smooth_trees();
    smooth_trees();
}

/* Generate an island map: fill with water, carve a dirt interior, then ring the edges with big
   and small rivers before smoothing and planting trees. */
void make_island()
{
    short *p;
    int x, y;

    memsetw(map_col_ptrs[0], RIVER, 12000);         /* whole map to water */
    p = map_col_ptrs[5] + 5;                         /* carve the dirt interior (5..0x72, 5..0x5e) */
    for (x = 5; x < 0x73; x++) {
        short *q = p;
        for (y = 5; y < 0x5f; y++)
            *q++ = DIRT;
        p += 100;
    }
    for (x = 0; x < 0x73; x += 2) {                  /* rivers along the top and bottom edges */
        g_gen_x = x;
        g_gen_y = rand_min2(0x12);        plot_big_river();
        g_gen_y = 0x5a - rand_min2(0x12); plot_big_river();
        g_gen_y = 0;                      plot_small_river();
        g_gen_y = 0x5e;                   plot_small_river();
    }
    for (y = 0; y < 0x5f; y += 2) {                  /* rivers along the left and right edges */
        g_gen_y = y;
        g_gen_x = rand_min2(0x12);        plot_big_river();
        g_gen_x = 0x6e - rand_min2(0x12); plot_big_river();
        g_gen_x = 0;                      plot_small_river();
        g_gen_x = 0x72;                   plot_small_river();
    }
    smooth_river();
    do_trees();
}

/* Generate a fresh map: 1-in-10 it is an island, otherwise clear to dirt and lay a river
   system, lakes, and trees.  Seeds the terrain RNG from the VBL tick counter. */
void generate_terrain()
{
    g_mapgen_rng[0] = (short)(g_vbl_ticks >> 16);     /* reseed the RNG from the VBL clock */
    if (sim_rand(10) == 0) {
        make_island();
    } else {
        memsetw(map_col_ptrs[0], DIRT, 12000);       /* clear the whole map */
        set_river_start();
        do_rivers();
        make_lakes();
        smooth_river();
        do_trees();
    }
}
