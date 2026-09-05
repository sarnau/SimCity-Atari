/*
 * terraform.c - Terrain generation  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile.  The full random-map generator: terra_gen
 * dispatches to make_island or the river/lake/tree passes (set_river_start, do_rivers ->
 * do_big_river/do_small_river -> plot_big_river/plot_small_river over the brush patterns,
 * make_lakes, do_trees -> tree_splash), then river_smooth / trees_smooth tidy the raw fill
 * and tree markers into the correct edge tiles by looking at each tile's 4 neighbours.
 *
 * Tile values use the TILE_TYPE enum.  Sozobon C: int = 16-bit.  The generator
 * entry points are frameless C (void/no-arg, so no LINK frame).
 */
#include "../include/simcity.h"

/* The terrain generator's RNG state, DATA+0x14430 - read by mapgen_rand in rng.s.
   Sozobon LD's file table is SIXTY entries and splitting data.c seven ways needed two more
   than that, so the two smallest of the seven live at the head of the module whose DATA
   follows them instead of in an object of their own.  It is byte-neutral: mapgrng's data ends
   exactly where this module's begins (+0x14430..+0x1443a, then terraform.c's), and an object boundary emits nothing.  See
   docs/BYTE-IDENTICAL-LINK.md. */
/* rng.s owns these: mapgen_rand's state sits at 0x57f56 between TRAFFIC.O (which ends at
   0x57f56) and TERRAFOR.O (0x57f60), and sim_rand's at 0x580ce after TERRAFOR.O - neither
   gap belongs to a C module.  The float beside the second one is the external-market
   constant that shares its object. */
short g_mapgen_rng[5] = {
    1018, 4521, 202, 419, 3     /* mapgen_rand's 4-tap additive state; [0] = terrain reseed slot */
};


/* Woods tiles carry both the burnable and bulldozable flags. */
#define PARK_FLAGS  (TILE_BURNABLE | TILE_BULLDOZABLE)

/* TERRAFOR's own .bss, 0x6d9c0..0x6d9c8 - where the river starts and which way it runs. */
static short g_start_x_river;	/* 0x0006d9c0 */
static short g_riv2_y;	/* 0x0006d9c2 */
static short g_river_dir;	/* 0x0006d9c4 */
static short g_dir2_river;	/* 0x0006d9c6 */

void terra_gen()
{

    g_mapgen_rng[0] = (short)g_vbl_ticks;             /* reseed from the VBL clock's low word */
    if (mapgen_rand(10) == 0) {
        make_island();
    } else {
        memsetw(map_col_ptrs[0], DIRT, 12000);       /* clear the whole map */
        set_river_start();
        do_rivers();
        make_lakes();
        river_smooth();
        do_trees();
    }
}

/* Convert raw river-fill markers (tile value 3) into the proper river-edge tile for
   their neighbourhood: build a 4-bit mask of which neighbours are land, look it up in
   river_edge_table, and dither non-solid edges for a natural shoreline. */
void make_island()
{
    register short x;                                /* d3 */
    register short y;                                /* d4 */
    register short unused;                           /* d5 - saved, never used */
    register TILE_TYPE *p;                           /* a3 */
    register TILE_TYPE *q;                           /* a4 */

    memsetw(map_col_ptrs[0], RIVER, 12000);          /* whole map to water */
    for (x = 5, p = map_col_ptrs[5] + 5; x < 115; x++, p += 100)
        for (y = 5, q = p; y < 95; y++)              /* carve the dirt interior */
            *q++ = DIRT;
    for (x = 0; x < 115; x += 2) {                   /* rivers along the top and bottom edges */
        g_gen_x = x;
        g_gen_y = rand_min2(18);       plot_big_river();
        g_gen_y = 90 - rand_min2(18);  plot_big_river();
        g_gen_y = 0;                   plot_small_river();
        g_gen_y = 94;                  plot_small_river();
    }
    for (y = 0; y < 95; y += 2) {                    /* rivers along the left and right edges */
        g_gen_y = y;
        g_gen_x = rand_min2(18);       plot_big_river();
        g_gen_x = 110 - rand_min2(18); plot_big_river();
        g_gen_x = 0;                   plot_small_river();
        g_gen_x = 114;                 plot_small_river();
    }
    river_smooth();
    do_trees();
}

/* Same idea for forests: tidy each woods tile (PARK_FLAGS set) into the right tree-edge
   tile from its burnable neighbours; isolated tiles become bare dirt. */
/* Scatter up to 9 lakes; each is a cluster of 2..13 river blobs around a random spot. */
void make_lakes()
{
    register int bx;                                 /* d3 */
    register int by;                                 /* d4 */
    register int j;                                  /* d5 */
    register int i;                                  /* d6 */
    register int blobs;                              /* d7 */
    int lakes;                                       /* -2 */

    lakes = mapgen_rand(10);
    for (i = 0; i < lakes; i++) {
        bx = mapgen_rand(99) + 10;
        by = mapgen_rand(80) + 10;
        blobs = mapgen_rand(12) + 2;
        for (j = 0; j < blobs; j++) {
            g_gen_x = bx - 6 + mapgen_rand(12);
            g_gen_y = by - 6 + mapgen_rand(12);
            if (mapgen_rand(4) != 0) plot_small_river();
            else                     plot_big_river();
        }
    }
}

/* Pick a random river source near the map centre and park the pen there. */
void set_river_start()
{
    g_start_x_river = mapgen_rand(40) + 40;
    g_riv2_y = mapgen_rand(33) + 33;
    g_gen_x = g_start_x_river;
    g_gen_y = g_riv2_y;
}

/* Lay a river/channel tile at (g_gen_x+dx, g_gen_y+dy): fills empty land, and overwrites
   existing water only when carving a channel through a river. */
/* Scatter rand(100)+50 clumps of woods across the map, then smooth the tree edges twice. */
void do_trees()
{
    register int n;                                  /* d3 */
    register int i;                                  /* d4 */
    register int x;                                  /* d5 */
    register int y;                                  /* d6 */

    n = mapgen_rand(100) + 0x32;
    for (i = 0; i < n; i++) {
        x = mapgen_rand(119);
        y = mapgen_rand(99);
        tree_splash(x, y);
    }
    trees_smooth();
    trees_smooth();
}

/* Random-walk a clump of woods out from (x,y): take rand(150)+50 steps in random
   directions, dropping a tree on each empty tile, stopping if the walk leaves the map. */
void tree_splash(x, y)
short x;
short y;
{
    register int steps = mapgen_rand(150) + 50;
    register int dir, unused1, unused2, i;

    g_gen_x = x;
    g_gen_y = y;
    for (i = 0; i < steps; i++) {
        dir = mapgen_rand(7);                            /* step the pen a random direction */
        move_river_pos(dir);
        if (in_map_bounds(g_gen_x, g_gen_y) == NO)
            return;
        if (map_col_ptrs[g_gen_x][g_gen_y] == DIRT)
            map_col_ptrs[g_gen_x][g_gen_y] = PARK | PARK_FLAGS;
    }
}

/* ---------------------------------------------- terrain generator (frameless C: no LINK frame) */

void river_smooth()
{
    static short river_smooth_dx[4] = {
    -1, 0, 1, 0
};
    static short river_smooth_dy[4] = {
    0, 1, 0, -1
};
    static TILE_TYPE river_edge_table[16] = {
    TILE_BULLDOZABLE | 13, TILE_BULLDOZABLE | 13, TILE_BULLDOZABLE | 17, TILE_BULLDOZABLE | 15, TILE_BULLDOZABLE | 5, RIVER, TILE_BULLDOZABLE | 19, TILE_BULLDOZABLE | 17, TILE_BULLDOZABLE | 9, TILE_BULLDOZABLE | 11, RIVER, TILE_BULLDOZABLE | 13, TILE_BULLDOZABLE | 7, TILE_BULLDOZABLE | 9, TILE_BULLDOZABLE | 5, RIVER
};

    register TILE_TYPE *tile = map_col_ptrs[0];
    register short *dx = river_smooth_dx;
    register short *dy = river_smooth_dy;
    register int mask;
    register int i, nx;
    register int x, y;
    short edge;
    int ny;

    for (x = 0; x < 120; x++)
        for (y = 0; y < 100; y++) {
            if (*tile++ == 3) {                          /* 3 = raw river-fill marker */
                mask = 0;
                for (i = 0; i < 4; i++) {
                    mask <<= 1;
                    nx = x + dx[i];
                    ny = y + dy[i];
                    if (in_map_bounds(nx, ny) && map_col_ptrs[nx][ny] != 0)
                        mask++;                          /* neighbour is land */
                }
                edge = river_edge_table[mask & 0xf];
                if (edge != RIVER && mapgen_rand(1) != 0)   /* dither the shoreline variant */
                    edge++;
                tile[-1] = edge;
            }
        }
}

void trees_smooth()
{
    static short tree_smooth_dx[4] = {
    -1, 0, 1, 0
};
    static short tree_smooth_dy[4] = {
    0, 1, 0, -1
};
    static short tree_edge_table[16] = {
    0, 0, 0, 34, 0, 0, 36, 35, 0, 32, 0, 33, 30, 31, 29, 37
};

    short edge;
    short ny;
    register short mask, i, nx, x, y;
    register TILE_TYPE *tile;
    register short *tdx, *tdy;

    tile = map_col_ptrs[0];
    tdx = tree_smooth_dx;
    tdy = tree_smooth_dy;

    for (x = 0; x < 120; x++)
        for (y = 0; y < 100; y++)
            if ((*tile++ & PARK_FLAGS) == PARK_FLAGS) {   /* only actual woods tiles */
                mask = 0;
                for (i = 0; i < 4; i++) {
                    mask += mask;
                    nx = x + tdx[i];
                    ny = y + tdy[i];
                    if (in_map_bounds(nx, ny) &&
                        (map_col_ptrs[nx][ny] & TILE_BURNABLE))
                        mask++;                           /* neighbour is also woods */
                }
                edge = tree_edge_table[mask & 0xf];
                if (edge != 0) {
                    if (edge != PARK && ((x + y) & 1))    /* checkerboard variant */
                        edge -= 8;
                    tile[-1] = edge + PARK_FLAGS;     /* the step back folds into
                                                         a pre-decrement through a
                                                         copy of the pointer */
                } else {
                    tile[-1] = edge;                      /* lone tree: clear it */
                }
            }
}

/* Random-walk a big river across the map: plot the brush, wobble the heading, and occasionally
   snap back to the base direction, until the pen leaves the map. */
void do_rivers()
{
    g_dir2_river = mapgen_rand(3);                   /* this is the one that is assigned; */
    g_river_dir = g_dir2_river;                      /* g_river_dir is the copy of it */
    do_big_river();

    g_gen_x = g_start_x_river;
    g_gen_y = g_riv2_y;
    g_dir2_river = g_dir2_river ^ 4;                 /* opposite heading; through d0, not in place */
    g_river_dir = g_dir2_river;
    do_big_river();

    g_gen_x = g_start_x_river;
    g_gen_y = g_riv2_y;
    g_dir2_river = mapgen_rand(3);
    do_small_river();
}

void do_big_river()
{
    while (in_map_bounds(g_gen_x + 4, g_gen_y + 4) != NO) {
        plot_big_river();
        if (mapgen_rand(10) > 4) g_river_dir++;
        if (mapgen_rand(10) > 4) g_river_dir--;
        if (mapgen_rand(10) == 0) g_river_dir = g_dir2_river;
        move_river_pos(g_river_dir);
    }
}

/* As do_big_river, but the narrow brush and slightly different wobble odds. */
void do_small_river()
{
    while (in_map_bounds(g_gen_x + 3, g_gen_y + 3) != NO) {
        plot_small_river();
        if (mapgen_rand(10) > 5) g_river_dir++;
        if (mapgen_rand(10) > 5) g_river_dir--;
        if (mapgen_rand(12) == 0) g_river_dir = g_dir2_river;
        move_river_pos(g_river_dir);
    }
}

/* The map-generation RNG mapgen_rand(range) - a four-tap additive (lagged-Fibonacci) generator over
   g_mapgen_rng[5], driving terrain generation only (rivers/lakes/trees) - is hand-written 68000
   assembly: it shares the additive+scale tail (rand_core) with the sprite RNG (sprite_rand) and the
   simulation RNG (sim_rand/mix_rand_sim).  See src/asm/rng.s. */

/* Two rolls of mapgen_rand(range) returning the smaller - biases the result toward the low
   end of [0, range), keeping the random river-branch offsets modest. */
/* Advance the river-drawing cursor (g_gen_x, g_gen_y) one step in direction dir (0..7). */
void move_river_pos(dir)
short dir;
{
    static short river_move_dx[8] = {
    0, 1, 1, 1, 0, -1, -1, -1
};
    static short river_move_dy[8] = {
    -1, -1, 0, 1, 1, 1, 0, -1
};

    dir = dir & 7;                               /* through d0, not an in-place andi */
    g_gen_x += river_move_dx[dir];
    g_gen_y += river_move_dy[dir];
}

/* Draw the main river system: two big rivers from the source in opposite directions, then a
   small tributary. */
/* Stamp the 9x9 big-river brush from big_river_pattern[] at the current pen (g_gen_x,g_gen_y). */
void plot_big_river()
{
    static short big_river_pattern[81] = {
    0, 0, 0, 3, 3, 3, 0, 0, 0, 0, 0, 3, 2, 2, 2, 3,
    0, 0, 0, 3, 2, 2, 2, 2, 2, 3, 0, 3, 2, 2, 2, 2,
    2, 2, 2, 3, 3, 2, 2, 2, 4, 2, 2, 2, 3, 3, 2, 2,
    2, 2, 2, 2, 2, 3, 0, 3, 2, 2, 2, 2, 2, 3, 0, 0,
    0, 3, 2, 2, 2, 3, 0, 0, 0, 0, 0, 3, 3, 3, 0, 0,
    0
};

    register short *pat = big_river_pattern;
    register int dx, dy;

    for (dx = 0; dx < 9; dx++)
        for (dy = 0; dy < 9; dy++)
            put_river_tile(*pat++, dx, dy);
}

/* Stamp the 6x6 small-river brush from small_river_pattern[] at the current pen. */
void plot_small_river()
{
    static short small_river_pattern[36] = {
    0, 0, 3, 3, 0, 0, 0, 3, 2, 2, 3, 0, 3, 2, 2, 2,
    2, 3, 3, 2, 2, 2, 2, 3, 0, 3, 2, 2, 3, 0, 0, 0,
    3, 3, 0, 0
};

    register short *pat = small_river_pattern;
    register int dx, dy;

    for (dx = 0; dx < 6; dx++)
        for (dy = 0; dy < 6; dy++)
            put_river_tile(*pat++, dx, dy);
}

/* Generate an island map: fill with water, carve a dirt interior, then ring the edges with big
   and small rivers before smoothing and planting trees. */
put_river_tile(tile, dx, dy)
int tile;
int dx;
int dy;
{
    register int x, y;
    register uint cur;

    if (tile == 0)
        return;
    x = g_gen_x + dx;
    y = g_gen_y + dy;
    if (in_map_bounds(x, y) == NO)
        return 0;
    cur = map_col_ptrs[x][y];
    if (cur != 0) {
        cur &= TILE_TYPEMASK;
        if (cur == RIVER && tile != CHANNEL)     /* only a channel overwrites river */
            return 0;
        if (cur == CHANNEL)                      /* nothing overwrites a channel */
            return 0;
    }
    map_col_ptrs[x][y] = tile;
}

/* Generate a fresh map: 1-in-10 it is an island, otherwise clear to dirt and lay a river
   system, lakes, and trees.  Seeds the terrain RNG from the VBL tick counter. */
short rand_min2(range)
short range;
{
    short b;                                         /* -2, declared first */
    short a;                                         /* -4, assigned first */

    a = mapgen_rand(range);
    b = mapgen_rand(range);
    return (a < b) ? a : b;
}
