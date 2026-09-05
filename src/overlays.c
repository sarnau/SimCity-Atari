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
void effect_smooth_police()
{
    coverage_map_smooth();
    coverage_map_smooth();
    coverage_map_smooth();
    memcpy((char *)g_fir2_view, (char *)g_fire_map, 0x186);
    g_new_map_flags[9] = 1;
}

/* Box-smooth the 30x25 terrain/pollution scratch map: each cell becomes (self + neighbour
   average/4) / 2, reading terrain_mem_ptrs and writing g_terrain_ptrs. */
void growth_rate_scan()
{
    long count;
    register long sum_x, sum_y;
    register short x, y, t;
    register TILE_TYPE *tile;
    register byte *pop, *tem2;

    tile = map_col_ptrs[0];
    pop  = pop_density_ptrs[0];
    tem2 = tem2_ptrs_map[0];

    memset(map_tem_ptrs[0], 0, 3000);
    task_yield(0L);

    sum_x = 0;
    sum_y = 0;
    count = 0;
    for (x = 0; x < 120; x++) {
        if ((x & 0x1f) == 0x1f) task_yield(0L);
        for (y = 0; y < 100; y++) {
            t = *tile++;
            if (t & TILE_ZONE) {                              /* only zone-centre tiles */
                t &= TILE_TYPEMASK;
                sim_x = x;
                sim_y = y;
                t = get_t2_population(t) * 8;
                if (t > 0xfe) t = 0xfe;
                map_tem_ptrs[x >> 1][y >> 1] = t;             /* half-res scratch */
                sum_x += x;
                sum_y += y;
                count++;
            }
        }
    }

    smooth_map();
    map2_smooth();
    smooth_map();                                             /* 3 passes spread it out */

    x = 3000;
    while (x-- != 0)
        *pop++ = *tem2++ * 2;                                 /* pop density = 2 x smoothed */

    calc_com_rate();

    if (count != 0) {
        g_x_city_center = sum_x / count;                      /* mean zone position */
        g_cit2_y = sum_y / count;
    } else {                                                  /* no development: map centre */
        g_x_city_center = 60;
        g_cit2_y = 50;
    }
    g_center_x = g_x_city_center >> 1;
    g_y_center = g_cit2_y >> 1;
    g_new_map_flags[3] = 1;                                   /* pop-density minimap dirty */
}

/* Build the 60x50 crime overlay (Micropolis CrimeScan): spread police coverage (smooth x3),
   then per cell crime = pop_density + (128 - land_value) - police_coverage, clamped 0..250.
   Land with no value has no crime.  Also updates the city crime average and copies the police
   map to its view. */
int get_t2_population(tile)
register TILE_TYPE tile;                 /* d3 */
{
    if (tile == FREEZ)      return res_zone_pop();
    if (tile < COMBASE)     return res_tile_density(tile);   /* residential */
    if (tile < INDBASE)     return pop_level_com(tile) << 3; /* commercial  */
    if (tile < PORTBASE)    return ind_p2_level(tile) << 3; /* industrial  */
    return 0;
}

/* Box-smooth the 60x50 scratch map map_tem -> map_tem2: each cell becomes (4 neighbours +
   self) / 4 (a slight amplification used by the pollution/land-value passes). */
void landvalue_scan_pollution()
{
    memset(terrain_mem_ptrs[0], 0, 0x2ee);               /* 30x25 coarse terrain scratch */
    task_yield(0);

    {   /* per-2x2-cell pollution + land value */
        int  pollution, dev_count, type, tx2, ty2;
        long lv_sum;
        int  lv_count;
        register int tx, ty, cx, cy, lv;

        lv_sum = 0;
        lv_count = 0;

        for (cx = 0; cx < 60; cx++) {
            if ((cx & 0x1f) == 0x1f) task_yield(0);
            for (cy = 0; cy < 50; cy++) {
                pollution = 0;
                dev_count = 0;
                tx2 = cx * 2;
                ty2 = cy * 2;
                for (tx = tx2; tx <= tx2 + 1; tx++)
                    for (ty = ty2; ty <= ty2 + 1; ty++) {
                        if ((type = map_col_ptrs[tx][ty] & TILE_TYPEMASK) != 0) {
                            if (type < RUBBLE) {         /* trees/water/edges: natural land */
                                terrain_mem_ptrs[cx >> 1][cy >> 1] += 15;
                            } else {
                                pollution += tile_pollution_get(type);
                                if (type >= HBRIDGE) dev_count++;   /* development */
                            }
                        }
                    }
                if (pollution < 0) pollution = 0xfa;     /* radioactive reads as max */
                map_tem_ptrs[cx][cy] = (byte)pollution;  /* stash to be smoothed */

                if (dev_count != 0) {
                    lv = 0x22 - dist_to_center(cx, cy);
                    lv = lv * 4;
                    lv += g_terrain_ptrs[cx >> 1][cy >> 1];
                    lv -= pollution_ptrs[cx][cy];        /* last frame's pollution */
                    if (crime_ptrs[cx][cy] > 0xbe) lv -= 0x14;   /* high crime drags */
                    if (lv > 0xfa) lv = 0xfa;
                    if (lv < 1)    lv = 1;
                    land_value_ptrs[cx][cy] = lv;
                    lv_sum += lv;
                    lv_count++;
                } else {
                    land_value_ptrs[cx][cy] = 0;         /* undeveloped: no value */
                }
            }
        }
        g_landvalue_average = lv_count ? lv_sum / lv_count : 0;
    }

    smooth_map();
    map2_smooth();                                       /* smooth the pollution scratch */

    {   /* copy smoothed pollution out, and find its average + peak cell */
        register byte *tem = map_tem_ptrs[0], *poll = pollution_ptrs[0];
        register long poll_sum;
        register int x, y, v, poll_max;
        int  poll_count;

        poll_max = 0;                                /* the original clears the
                                                        register one first */
        poll_count = 0;
        poll_sum = 0;
        for (x = 0; x < 60; x++) {
            if ((x & 0x1f) == 0x1f) task_yield(0);
            for (y = 0; y < 50; y++) {
                v = *tem++;
                *poll++ = v;
                if (v != 0) {
                    poll_count++;
                    poll_sum += v;
                    if (v > poll_max) {
                        poll_max = v;
                        g_max_pol_x = x * 2;
                        g_max_pol_y = y * 2;
                    }
                }
            }
        }
        g_pol3_average = poll_count ? poll_sum / poll_count : 0;
    }

    map_smooth_pollution();                              /* terrain scratch -> g_terrain */
    g_new_map_flags[5] = 1;                              /* pollution + land-value dirty */
    g_new_map_flags[7] = 1;
}

/* Box-smooth the 15x13 fire-coverage map in place: each cell becomes (self + neighbour
   average/4) / 2, via the city-file scratch buffer.  (Same kernel as polic_map_smo.) */
/* Per-tile pollution contribution (Micropolis GetPValue): +ve pollutes, -ve cleans. */
short tile_pollution_get(tile)
register int tile;
{
    /* The original splits at HPOWER with the low ladder as the fall-through. */
    if (tile < HPOWER) {
        if (tile >= HTRFBASE)    return 25;          /* heavy traffic */
        if (tile >= LTRFBASE)    return 10;          /* light traffic */
        if (tile < HBRIDGE) {                        /* below the roads */
            if (tile > FIRE)         return 60;      /* fire */
            if (tile >= RADIOACTIVE) return -40;     /* radioactive */
        }
        return 0;                                    /* roads, and everything else */
    }
    if (tile < 0x26d)      return 0;                 /* power / rail / res / com */
    if (tile < PORTBASE)   return 50;                /* built-up industrial zone */
    if (tile < FIRESTBASE) return 60;                /* coal plant / heavy industry / seaport */
    return 0;
}

/* Clamped Manhattan distance from (x,y) to the city centre (capped at 32). */
int dist_to_center(x, y)
int x;
int y;
{
    int dx = (x > g_center_x) ? x - g_center_x : g_center_x - x;
    int dy = (y > g_y_center) ? y - g_y_center : g_y_center - y;
    int d  = dx + dy;
    return (d > 0x20) ? 0x20 : d;
}

/* Build the 15x13 commercial-desirability map: proximity to the city centre scaled by
   residential population.  NB: the original computes the y-distance from centre too but then
   discards it, so the falloff is along the x axis only. */
void crime_scan()
{
    register short count;
    register long  sum;
    register short x, y, c;
    register byte *lval, *pop, *crime;

    lval  = land_value_ptrs[0];
    pop   = pop_density_ptrs[0];
    crime = crime_ptrs[0];

    polic_map_smo();
    polic_map_smo();
    polic_map_smo();

    sum = 0;
    count = 0;
    for (x = 0; x < 60; x++) {
        if ((x & 0x1f) == 0x1f) task_yield(0L);
        for (y = 0; y < 50; y++, pop++) {
            c = *lval++;
            if (c != 0) {
                count++;
                c = 128 - c;
                c += *pop;
                if (c > 300) c = 300;
                c -= g_police_map[x >> 2][y >> 2];   /* 8x police coverage cuts crime */
                if (c > 250) c = 250;
                if (c < 0)   c = 0;
                *crime++ = c;
                sum += c;
            } else
                *crime++ = 0;
        }
    }
    g_average_crime = count != 0 ? sum / count : 0;
    task_yield(0L);
    memcpy((char *)g_polmap_view, (char *)g_police_map, 0x186);
    g_new_map_flags[6] = 1;                           /* crime + police minimaps dirty */
    g_new_map_flags[8] = 1;
}

/* Spread the fire coverage (coverage_map_smooth x3) into the fire-map view for the minimap.
   (Named "police" but operates on the fire map - historical.) */
void map_smooth_pollution()
{
    register byte *src = terrain_mem_ptrs[0];
    register byte *dst = g_terrain_ptrs[0];
    register int x, y;
    register int sum;

    for (x = 0; x < 30; x++) {
        if ((x & 0xf) == 0xf) task_yield(0);
        for (y = 0; y < 25; y++) {
            sum = 0;
            if (x)      sum += terrain_mem_ptrs[x - 1][y];
            if (x < 29) sum += terrain_mem_ptrs[x + 1][y];
            if (y)      sum += terrain_mem_ptrs[x][y - 1];
            if (y < 24) sum += terrain_mem_ptrs[x][y + 1];
            *dst++ = (byte)(((sum >> 2) + *src++) >> 1);
        }
    }
}


void smooth_map()
{
    register byte *src = map_tem_ptrs[0];
    register byte *dst = tem2_ptrs_map[0];
    register int x, y;
    register int sum;

    for (x = 0; x < 60; x++) {
        if ((x & 0x1f) == 0x1f) task_yield(0);
        for (y = 0; y < 50; y++) {
            sum = 0;
            if (x)      sum += map_tem_ptrs[x - 1][y];
            if (x < 59) sum += map_tem_ptrs[x + 1][y];
            if (y)      sum += map_tem_ptrs[x][y - 1];
            if (y < 49) sum += map_tem_ptrs[x][y + 1];
            *dst++ = (byte)((sum + *src++) >> 2);
        }
    }
}

/* The reverse leg of the smooth_map ping-pong: box-smooth map_tem2 back into map_tem. */
void map2_smooth()
{
    register byte *dst = map_tem_ptrs[0];
    register byte *src = tem2_ptrs_map[0];
    register int x, y;
    register int sum;

    for (x = 0; x < 60; x++) {
        if ((x & 0x1f) == 0x1f) task_yield(0);
        for (y = 0; y < 50; y++) {
            sum = 0;
            if (x)      sum += tem2_ptrs_map[x - 1][y];
            if (x < 59) sum += tem2_ptrs_map[x + 1][y];
            if (y)      sum += tem2_ptrs_map[x][y - 1];
            if (y < 49) sum += tem2_ptrs_map[x][y + 1];
            *dst++ = (byte)((sum + *src++) >> 2);
        }
    }
}

void coverage_map_smooth()
{
    register short *self = (short *)g_fire_map;
    register short *dst = (short *)&cityfile_buf;
    register int x, y;
    register int sum;

    for (x = 0; x < 15; x++) {
        if ((x & 7) == 7) task_yield(0);
        for (y = 0; y < 13; y++) {
            sum = 0;
            if (x)      sum += g_fire_map[x - 1][y];
            if (x < 14) sum += g_fire_map[x + 1][y];
            if (y)      sum += g_fire_map[x][y - 1];
            if (y < 12) sum += g_fire_map[x][y + 1];
            sum = (sum >> 2) + *self++;
            *dst++ = sum >> 1;
        }
    }
    memcpy((char *)g_fire_map, (char *)&cityfile_buf, 0x186);
}

void polic_map_smo()
{
    register short *self = (short *)g_police_map;
    register short *dst = (short *)&cityfile_buf;
    register int x, y;
    register int sum;

    for (x = 0; x < 15; x++) {
        if ((x & 7) == 7) task_yield(0);
        for (y = 0; y < 13; y++) {
            sum = 0;
            if (x)      sum += g_police_map[x - 1][y];
            if (x < 14) sum += g_police_map[x + 1][y];
            if (y)      sum += g_police_map[x][y - 1];
            if (y < 12) sum += g_police_map[x][y + 1];
            sum = (sum >> 2) + *self++;
            *dst++ = sum >> 1;
        }
    }
    memcpy((char *)g_police_map, (char *)&cityfile_buf, 0x186);   /* 195 shorts */
}

void calc_com_rate()
{
    register int x, y;
    register int dx, dy;
    register short pop;
    register short *p;

    pop = res_pop;
    p = g_com_rate_map[0];
    for (x = 0; x < 15; x++) {
        if ((x & 7) == 7) task_yield(0);
        for (y = 0; y < 13; y++) {
            dx = g_x_city_center - x;
            dy = g_cit2_y - y;                  /* computed, then thrown away */
            if (dx < 0) dx = -dx;
            if (dy < 0) dy = -dy;
            dx = 15 - dx;
            dy = pop / 300;                     /* dy now serves as the rate */
            if (dy > 30) dy = 30;
            dx = dx * dy;
            if (dx > 500) dx = 500;
            *p++ = dx;
        }
    }
}