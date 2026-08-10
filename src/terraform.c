/*
 * terraform.c - Terrain generation  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all three are C - they open with LINK).
 * Part of the random-map generator: scatter lakes, splash clumps of trees, then tidy
 * the raw river-fill and tree markers into the correct edge tiles by looking at each
 * tile's 4 neighbours.
 *
 * Tile values use the TILE_TYPE / TILE_FLAGS enums.  Sozobon C: int = 16-bit.
 * (make_island, do_rivers, do_trees and generate_terrain are assembly - asm/*.)
 */
#include "../include/simcity.h"

/* Woods tiles carry both the burnable and bulldozable flags. */
#define WOODS_FLAGS  (TILE_BURNABLE | TILE_BULLDOZABLE)

/* Scatter up to 9 lakes; each is a cluster of 2..13 river blobs around a random spot. */
void make_lakes(void)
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
void smooth_river(void)
{
    TILE_TYPE *tile = map_col_ptrs[0];
    int x, y, i;

    for (x = 0; x < 120; x++)
        for (y = 0; y < 100; y++, tile++) {
            if (*tile != 3)                              /* 3 = raw river-fill marker */
                continue;
            uint mask = 0;
            for (i = 0; i < 4; i++) {
                int nx = river_smooth_dx[i] + x;
                int ny = river_smooth_dy[i] + y;
                mask <<= 1;
                if (in_map_bounds(nx, ny) && map_col_ptrs[nx][ny] != 0)
                    mask |= 1;                           /* neighbour is land */
            }
            short edge = river_edge_table[mask & 0xf];
            if (edge != RIVER && sim_rand(1) != 0)       /* dither the shoreline variant */
                edge++;
            *tile = edge;
        }
}

/* Same idea for forests: tidy each woods tile (WOODS_FLAGS set) into the right tree-edge
   tile from its burnable neighbours; isolated tiles become bare dirt. */
void smooth_trees(void)
{
    TILE_TYPE *tile = map_col_ptrs[0];
    int x, y, i;

    for (x = 0; x < 120; x++)
        for (y = 0; y < 100; y++, tile++) {
            if ((*tile & WOODS_FLAGS) != WOODS_FLAGS)    /* only actual woods tiles */
                continue;
            uint mask = 0;
            for (i = 0; i < 4; i++) {
                int nx = tree_smooth_dx[i] + x;
                int ny = tree_smooth_dy[i] + y;
                mask <<= 1;
                if (in_map_bounds(nx, ny) && (map_col_ptrs[nx][ny] & TILE_BURNABLE))
                    mask |= 1;                           /* neighbour is also woods */
            }
            short edge = tree_edge_table[mask & 0xf];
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
void move_river_pos(uint dir)
{
    g_gen_x += river_move_dx[dir & 7];
    g_gen_y += river_move_dy[dir & 7];
}

/* Lay a river/channel tile at (g_gen_x+dx, g_gen_y+dy): fills empty land, and overwrites
   existing water only when carving a channel through a river. */
void put_river_tile(int tile, int dx, int dy)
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
void tree_splash(short x, short y)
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
