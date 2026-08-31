/*
 * overlays.c - Crime overlay + coverage smoothers  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile.  These are C, but Sozobon omits the LINK frame for
 * a void, no-parameter function (their only locals are register variables, so they open with
 * movem).  They build/smooth the reduced overlay maps.  Sozobon C: int = 16-bit.
 *
 * (The other box-smoothers - smooth_map / map2_smooth / coverage_map_smooth - and the crime
 * box-smoother helpers remain in asm; see recon/gen_asm.py.)
 */
#include "../include/simcity.h"

/* Box-smooth the 15x13 police-coverage map in place: each cell becomes (self + neighbour
   average/4) / 2, computed into the city-file scratch buffer and copied back. */
void polic_map_smo()
{
    register short *dst = (short *)&cityfile_buf;
    int x, y;

    for (x = 0; x < 15; x++) {
        if ((x & 7) == 7) task_yield(0);
        for (y = 0; y < 13; y++, dst++) {
            int sum = 0;
            if (x > 0)  sum += g_police_map[x - 1][y];
            if (x < 14) sum += g_police_map[x + 1][y];
            if (y > 0)  sum += g_police_map[x][y - 1];
            if (y < 12) sum += g_police_map[x][y + 1];
            *dst = (g_police_map[x][y] + (sum >> 2)) >> 1;
        }
    }
    memcpy((char *)g_police_map, (char *)&cityfile_buf, 0x186);   /* 195 shorts */
}

/* Box-smooth the 30x25 terrain/pollution scratch map: each cell becomes (self + neighbour
   average/4) / 2, reading terrain_mem_ptrs and writing g_terrain_ptrs. */
void effect_smooth_police()
{
    coverage_map_smooth();
    coverage_map_smooth();
    coverage_map_smooth();
    memcpy((char *)g_fir2_view, (char *)g_fire_map, 0x186);
    g_new_map_flags[9] = 1;
}

/* Build the 60x50 crime overlay (Micropolis CrimeScan): spread police coverage (smooth x3),
   then per cell crime = pop_density + (128 - land_value) - police_coverage, clamped 0..250.
   Land with no value has no crime.  Also updates the city crime average and copies the police
   map to its view. */
void crime_scan()
{
    register long sum = 0;
    register byte *pop   = pop_density_ptrs[0];
    register byte *lval  = land_value_ptrs[0];
    byte *crime = crime_ptrs[0];
    int  count = 0, x, y;

    polic_map_smo();
    polic_map_smo();
    polic_map_smo();

    for (x = 0; x < 60; x++) {
        if ((x & 0x1f) == 0x1f) task_yield(0);
        for (y = 0; y < 50; y++, crime++, lval++, pop++) {
            if (*lval == 0) {
                *crime = 0;
            } else {
                int c = *pop + (128 - *lval);
                count++;
                if (c > 300) c = 300;
                c -= g_police_map[x >> 2][y >> 2];   /* 8x police coverage cuts crime */
                if (c > 250) c = 250;
                if (c < 0)   c = 0;
                *crime = (byte)c;
                sum += c;
            }
        }
    }
    g_average_crime = count ? (short)(sum / count) : 0;
    task_yield(0);
    memcpy((char *)g_polmap_view, (char *)g_police_map, 0x186);
    g_new_map_flags[6] = 1;                           /* crime + police minimaps dirty */
    g_new_map_flags[8] = 1;
}

/* Box-smooth the 60x50 scratch map map_tem -> map_tem2: each cell becomes (4 neighbours +
   self) / 4 (a slight amplification used by the pollution/land-value passes). */
void map_smooth_pollution()
{
    register byte *src = terrain_mem_ptrs[0];
    register byte *dst = g_terrain_ptrs[0];
    int x, y;

    for (x = 0; x < 30; x++) {
        if ((x & 0xf) == 0xf) task_yield(0);
        for (y = 0; y < 25; y++, src++, dst++) {
            uint sum = 0;
            if (x > 0)  sum += terrain_mem_ptrs[x - 1][y];
            if (x < 29) sum += terrain_mem_ptrs[x + 1][y];
            if (y > 0)  sum += terrain_mem_ptrs[x][y - 1];
            if (y < 24) sum += terrain_mem_ptrs[x][y + 1];
            *dst = (byte)((*src + (sum >> 2)) >> 1);
        }
    }
}

/* Box-smooth the 15x13 fire-coverage map in place: each cell becomes (self + neighbour
   average/4) / 2, via the city-file scratch buffer.  (Same kernel as polic_map_smo.) */
void smooth_map()
{
    register byte *src = map_tem_ptrs[0];
    register byte *dst = tem2_ptrs_map[0];
    int x, y;

    for (x = 0; x < 60; x++) {
        if ((x & 0x1f) == 0x1f) task_yield(0);
        for (y = 0; y < 50; y++, src++, dst++) {
            uint sum = 0;
            if (x > 0)  sum += map_tem_ptrs[x - 1][y];
            if (x < 59) sum += map_tem_ptrs[x + 1][y];
            if (y > 0)  sum += map_tem_ptrs[x][y - 1];
            if (y < 49) sum += map_tem_ptrs[x][y + 1];
            *dst = (byte)((sum + *src) >> 2);
        }
    }
}

/* The reverse leg of the smooth_map ping-pong: box-smooth map_tem2 back into map_tem. */
void map2_smooth()
{
    register byte *dst = map_tem_ptrs[0];
    register byte *src = tem2_ptrs_map[0];
    int x, y;

    for (x = 0; x < 60; x++) {
        if ((x & 0x1f) == 0x1f) task_yield(0);
        for (y = 0; y < 50; y++, dst++, src++) {
            uint sum = 0;
            if (x > 0)  sum += tem2_ptrs_map[x - 1][y];
            if (x < 59) sum += tem2_ptrs_map[x + 1][y];
            if (y > 0)  sum += tem2_ptrs_map[x][y - 1];
            if (y < 49) sum += tem2_ptrs_map[x][y + 1];
            *dst = (byte)((sum + *src) >> 2);
        }
    }
}

/* Build the 15x13 commercial-desirability map: proximity to the city centre scaled by
   residential population.  NB: the original computes the y-distance from centre too but then
   discards it, so the falloff is along the x axis only. */
void coverage_map_smooth()
{
    register short *dst = (short *)&cityfile_buf;
    int x, y;

    for (x = 0; x < 15; x++) {
        if ((x & 7) == 7) task_yield(0);
        for (y = 0; y < 13; y++, dst++) {
            int sum = 0;
            if (x > 0)  sum += g_fire_map[x - 1][y];
            if (x < 14) sum += g_fire_map[x + 1][y];
            if (y > 0)  sum += g_fire_map[x][y - 1];
            if (y < 12) sum += g_fire_map[x][y + 1];
            *dst = (g_fire_map[x][y] + (sum >> 2)) >> 1;
        }
    }
    memcpy((char *)g_fire_map, (char *)&cityfile_buf, 0x186);
}

/* Spread the fire coverage (coverage_map_smooth x3) into the fire-map view for the minimap.
   (Named "police" but operates on the fire map - historical.) */
void calc_com_rate()
{
    int x, y;

    for (x = 0; x < 15; x++) {
        if ((x & 7) == 7) task_yield(0);
        for (y = 0; y < 13; y++) {
            int dist = g_x_city_center - x;
            int rate;

            if (dist < 0) dist = -dist;
            rate = res_pop / 300;
            if (rate > 30) rate = 30;
            rate *= 15 - dist;
            if (rate > 500) rate = 500;
            g_com_rate_map[x][y] = rate;
        }
    }
}
