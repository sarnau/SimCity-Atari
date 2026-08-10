/*
 * overlays.c - Derived overlay maps: crime + the box-smoothers
 *              (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile.  These compute the low-resolution
 * overlay maps the evaluation and minimap use.  Pure integer math (no tile values).
 * Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Police-coverage map is 15 rows x 13 cols of shorts (one cell per 8x8-tile block);
   row stride 0x1a bytes = 13 shorts, total 0x186 (390) bytes. */
#define POLICE(r, c) (*(short *)((char *)g_police_map + (r) * 0x1a + (c) * 2))

/* Box-smooth the 15x13 police map: cell = (self + sum(4 neighbours)/4) / 2.
   Uses the idle 27KB cityfile_buf as scratch, then copies the result back. */
void smooth_police_map(void)
{
    short *dst = (short *)&cityfile_buf;   /* scratch: the file staging buffer */
    short *src = g_police_map;
    int r, c;

    for (r = 0; r < 15; r++) {
        if ((r & 7) == 7) task_yield(0);
        for (c = 0; c < 13; c++) {
            int sum = 0;
            if (r > 0)  sum += POLICE(r - 1, c);
            if (r < 14) sum += POLICE(r + 1, c);
            if (c > 0)  sum += POLICE(r, c - 1);
            if (c < 12) sum += POLICE(r, c + 1);
            *dst++ = (*src++ + (sum >> 2)) >> 1;
        }
    }
    memcpy(g_police_map, &cityfile_buf, 0x186);
}

/* Box-smooth the 30x25 coarse terrain map (source terrain_mem -> g_terrain), same
   (self + neighbours/4)/2 kernel, over bytes.  Feeds the land-value computation. */
void smooth_pollution_map(void)
{
    byte *dst = g_terrain_ptrs[0];
    byte *src = terrain_mem_ptrs[0];
    int r, c;

    for (r = 0; r < 30; r++) {
        if ((r & 0xf) == 0xf) task_yield(0);
        for (c = 0; c < 25; c++) {
            int sum = 0;
            if (r > 0)  sum += terrain_mem_ptrs[r - 1][c];
            if (r < 29) sum += terrain_mem_ptrs[r + 1][c];
            if (c > 0)  sum += terrain_mem_ptrs[r][c - 1];
            if (c < 24) sum += terrain_mem_ptrs[r][c + 1];
            *dst++ = (byte)((*src++ + (sum >> 2)) >> 1);
        }
    }
}

/* Build the 60x50 crime overlay (Micropolis CrimeScan): crime rises with population
   density and falls with land value, then police coverage suppresses it.  Also
   accumulates the city-wide crime average for the yearly evaluation. */
void crime_scan(void)
{
    byte *crime = crime_ptrs[0];
    byte *land  = land_value_ptrs[0];
    byte *pop   = pop_density_ptrs[0];
    long total = 0;
    int count = 0, r, c;

    smooth_police_map();
    smooth_police_map();
    smooth_police_map();                     /* 3 passes spread coverage out from stations */

    for (r = 0; r < 60; r++) {
        if ((r & 0x1f) == 0x1f) task_yield(0);
        for (c = 0; c < 50; c++, crime++, pop++, land++) {
            int v;
            if (*land == 0) { *crime = 0; continue; }   /* off-map / water: no crime */
            count++;
            v = *pop + (0x80 - *land);                  /* crowded + low value => more crime */
            if (v > 300) v = 300;
            v -= POLICE(r >> 2, c >> 2);                /* police coverage cuts it */
            if (v > 0xfa) v = 0xfa;                      /* clamp 0..250 */
            if (v < 0)    v = 0;
            *crime = (byte)v;
            total += v;
        }
    }
    g_crime_average = count ? (short)ldiv(total, count) : 0;

    task_yield(0);
    memcpy(g_police_map_view, g_police_map, 0x186);      /* publish the police map to the minimap */
    g_new_map_flags[6] = 1;                              /* crime + police overlays dirty */
    g_new_map_flags[8] = 1;
}
