/*
 * mapscan.c - Map-scan tile dispatch + overlay scans  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (both are C - they open with LINK):
 *   process_map_tile - per-zone-tile dispatcher called from map_scan.
 *   growth_rate_scan - rebuild the population-density / growth-rate overlay and the
 *                      city-centre coordinates.
 *   landvalue_scan_pollution - build the 60x50 pollution and land-value overlays in one
 *                      sweep, plus their running averages and the pollution peak location.
 *
 * Tile values use the TILE_TYPE enum.  Sozobon C: int = 16-bit.
 * (map_scan itself, and the smooth_map* passes, are assembly - asm/*.)
 */
#include "../include/simcity.h"

void decay_traffic()
{
    register byte *p = densi_ptrs_tra[0];
    int i;

    for (i = 0; i < 3000; i++, p++) {
        short v = *p;
        if ((i & 0x7f) == 0x7f) task_yield(0);
        if (v != 0) {
            if (v < 25)        *p = 0;
            else if (v < 201)  *p = v - 24;
            else               *p = v - 34;
        }
    }
}

/* Rebuild the population-density overlay (Micropolis PopDenScan): stamp each zone's
   population into a half-res scratch map, smooth it, double it into g_pop_density, then
   recompute the commercial-rate map and the city centre (mean of all zone tiles). */
void decay_rate_of_growth()
{
    register short *p = g_rate_of_growth[0];
    int i;

    for (i = 0; i < 15 * 13; i++, p++) {
        short v;

        if ((i & 0x1f) == 0x1f)
            task_yield(0);
        v = *p;
        if (v > 0) {
            *p = v - 1;
            if (v > 200) *p = 200;
        } else if (v < 0) {
            *p = v + 1;
            if (v < -200) *p = -200;
        }
    }
}

/* Rebuild the pollution and land-value overlays (Micropolis PTLScan).  For each 60x50
   cell, aggregate the 2x2 tile block: natural terrain feeds the coarse terrain map,
   everything else contributes traffic/industry pollution and counts as development.
   Land value = terrain + closeness-to-centre - pollution - crime penalty. */
/* Zero all the per-scan counters and clear the fire/police coverage maps before a census. */
void sim_reset_counters()
{
    static short g_unpowered_zone_count;
    static short g_powered_zone_count_x73588;

    g_powered_zone_count_x73588 = 0;
    g_unpowered_zone_count = 0;
    fire_count = 0;
    road_total = 0;
    rail_total = 0;
    res_pop = 0;
    com_pop = 0;
    ind_pop = 0;
    zone_count_res = 0;
    com_zone_count = 0;
    ind_zone_count = 0;
    church_count = 0;
    hospital_count = 0;
    station_count_police = 0;
    fire_station_count = 0;
    stadium_count = 0;
    coal_plant_count = 0;
    nuclear_plant_count = 0;
    seaport_count = 0;
    airport_count = 0;
    census_busy = 0;
    stack_num_power = 0;
    task_yield(0);
    memsetw(g_fire_map[0], 0, 195);
    memsetw(g_police_map[0], 0, 195);
}

/* Per-frame decay of the rate-of-growth overlay: nudge every one of the 195 (15x13) cells one
   step toward zero, clamped to the +-200 band (yields to the scheduler every 32 cells). */
void map_scan()
{
    register TILE_TYPE *p = map_col_ptrs[0];
    int x, y;

    g_tot2_count = 0;
    g_zone_count_powered = 0;
    for (x = 0; x < 120; x++) {
        if ((x & 0x1f) == 0x1f) task_yield(0);
        for (y = 0; y < 100; y++, p++) {
            TILE_TYPE raw = *p;
            g_cur_tile_raw = raw;
            if (raw == DIRT) continue;
            sim_x = x;
            sim_y = y;
            if (raw & TILE_CONDUCT)                       /* conductive: refresh the power bit */
                *p = check_power() ? (raw | TILE_POWERED) : (raw & ~TILE_POWERED);
            cur_tile = raw & TILE_TYPEMASK;
            if (cur_tile <= LASTRUBBLE) continue;

            if (cur_tile < HBRIDGE) {                     /* flood / radioactive / fire */
                if (cur_tile < FIRE) {
                    if (cur_tile < RADIOACTIVE) do_flood();
                    else                        do_rad_tile();
                } else {
                    fire_count++;
                    if ((mix_rand_sim() & 3) == 0) do_fire();
                }
            } else if (cur_tile >= HPOWER) {              /* power lines / rail / zones / anim */
                if (raw & TILE_ZONE) {
                    process_map_tile();                   /* a zone centre */
                } else if (cur_tile >= HRAIL && cur_tile < RESBASE) {
                    do_rail();
                } else if (cur_tile >= TINYEXP && cur_tile <= LASTTINYEXP) {
                    *p = (RUBBLE | TILE_BULLDOZABLE) + sim_rand(3);   /* explosion debris -> rubble */
                }
            } else {                                      /* roads (HBRIDGE..HPOWER-1) */
                road_do();
            }
        }
    }
}

/* Per-tick road handler: count the tile, occasionally crumble it when funding is starved,
   handle bridges, and repaint the road for its congestion level.  Frameless C - no LINK. */
void do_rail()
{
    rail_total++;
    if (g_frame_sprite[SPRITE_TRAIN] == 0)
        generate_train(sim_x, sim_y);
    if (road_effect < 30 && (mix_rand_sim() & 0x1ff) == 0 && !(g_cur_tile_raw & TILE_CONDUCT) &&
        road_effect < (mix_rand_sim() & 0x1f)) {
        if (cur_tile < LHRAIL)
            map_col_ptrs[sim_x][sim_y] = RIVER;                       /* washes out to water */
        else
            map_col_ptrs[sim_x][sim_y] = (RUBBLE | TILE_BULLDOZABLE) + sim_rand(3);
    }
}

/* Per-tick rail handler: count the tile, spawn a train if none is running, and occasionally
   let the rail wash out when funding is starved.  Frameless C. */
void growth_rate_scan()
{
    register TILE_TYPE *tile = map_col_ptrs[0];
    register byte *pop  = pop_density_ptrs[0];
    register byte *tem2 = tem2_ptrs_map[0];
    register long sum_x = 0, sum_y = 0, count = 0;
    int x, y, i;

    memset(map_tem_ptrs[0], 0, 3000);
    task_yield(0);

    for (x = 0; x < 120; x++) {
        if ((x & 0x1f) == 0x1f) task_yield(0);
        for (y = 0; y < 100; y++, tile++) {
            if (*tile & TILE_ZONE) {                          /* only zone-centre tiles */
                int p;
                sim_x = x;
                sim_y = y;
                p = get_t2_population(*tile & TILE_TYPEMASK) * 8;
                if (p > 0xfe) p = 0xfe;
                map_tem_ptrs[x >> 1][y >> 1] = (byte)p;        /* half-res scratch */
                sum_x += x;
                sum_y += y;
                count++;
            }
        }
    }

    smooth_map();
    map2_smooth();
    smooth_map();                                             /* 3 passes spread it out */

    for (i = 0; i < 3000; i++)
        pop[i] = tem2[i] * 2;                                 /* g_pop_density = 2 x smoothed */

    calc_com_rate();

    if (count == 0) {                                         /* no development: map centre */
        g_x_city_center = 60;
        g_cit2_y = 50;
    } else {
        g_x_city_center = (short)(sum_x / count);            /* mean zone position */
        g_cit2_y = (short)(sum_y / count);
    }
    g_center_x = g_x_city_center >> 1;
    g_y_center = g_cit2_y >> 1;
    g_new_map_flags[3] = 1;                                   /* pop-density minimap dirty */
}

void landvalue_scan_pollution()
{
    int cx, cy;
    register long lv_sum = 0;
    int  lv_count = 0;

    memset(terrain_mem_ptrs[0], 0, 0x2ee);                   /* 30x25 coarse terrain scratch */
    task_yield(0);

    for (cx = 0; cx < 60; cx++) {
        if ((cx & 0x1f) == 0x1f) task_yield(0);
        for (cy = 0; cy < 50; cy++) {
            int pollution = 0, dev_count = 0;
            int tx, ty;

            for (tx = cx * 2; tx <= cx * 2 + 1; tx++)
                for (ty = cy * 2; ty <= cy * 2 + 1; ty++) {
                    uint type = map_col_ptrs[tx][ty] & TILE_TYPEMASK;
                    if (type == 0) continue;
                    if (type < RUBBLE) {                     /* trees/water/edges: natural land */
                        terrain_mem_ptrs[cx >> 1][cy >> 1] += 15;
                    } else {
                        pollution += tile_pollution_get(type);
                        if (type >= HBRIDGE) dev_count++;    /* road/rail/zone = development */
                    }
                }
            if (pollution < 0) pollution = 0xfa;             /* radioactive reads as max pollution */
            map_tem_ptrs[cx][cy] = (byte)pollution;          /* stash in scratch to be smoothed */

            if (dev_count == 0) {
                land_value_ptrs[cx][cy] = 0;                 /* undeveloped: no value */
            } else {
                int d  = dist_to_center(cx, cy);
                int lv = (g_terrain_ptrs[cx >> 1][cy >> 1] + (0x22 - d) * 4)
                         - pollution_ptrs[cx][cy];           /* last frame's pollution */
                if (crime_ptrs[cx][cy] > 0xbe) lv -= 0x14;   /* high crime drags it down */
                if (lv > 0xfa) lv = 0xfa;
                if (lv < 1)    lv = 1;
                land_value_ptrs[cx][cy] = (byte)lv;
                lv_sum += lv;
                lv_count++;
            }
        }
    }
    g_landvalue_average = lv_count ? (short)(lv_sum / lv_count) : 0;

    smooth_map();
    map2_smooth();                                           /* smooth the pollution scratch */

    {   /* copy smoothed pollution out, and find its average + peak cell */
        byte *tem = map_tem_ptrs[0], *poll = pollution_ptrs[0];
        long poll_sum = 0;
        int  poll_count = 0;
        uint poll_max = 0;

        for (cx = 0; cx < 60; cx++) {
            if ((cx & 0x1f) == 0x1f) task_yield(0);
            for (cy = 0; cy < 50; cy++, tem++, poll++) {
                uint v = *tem;
                *poll = (byte)v;
                if (v != 0) {
                    poll_count++;
                    poll_sum += v;
                    if (v > poll_max) {
                        g_max_loc_pollution = ((long)(cx * 2) << 16) | (cy * 2);
                        poll_max = v;
                    }
                }
            }
        }
        g_pol3_average = poll_count ? (short)(poll_sum / poll_count) : 0;
    }

    map_smooth_pollution();                                  /* smooth terrain scratch -> g_terrain */
    g_new_map_flags[5] = 1;                                  /* pollution + land-value minimaps dirty */
    g_new_map_flags[7] = 1;
}

/* Distribute power over the conductive grid (Micropolis DoPowerScan; the name is historical).
   g_power_map is a 1-bit-per-tile bitmap (8 words x 100 rows).  Pop each plant/junction off the
   power stack and flood-fill along the wires: power the tile, look for unpowered conductive
   neighbours, walk to one and re-push the tile if it is a junction (>=2 such neighbours).  When
   more tiles are powered than the plants can supply (nuclear x2000 + coal x700) the city browns
   out.  Frameless C - no LINK frame. */
void init_map_pointers()
{
    static byte g_traffic_density[3000];
    static byte g_pollution[3000];
    static byte g_land_value[3000];
    static byte g_crime[3000];
    static byte g_terrain_mem[750];
    static byte g_map_tem[3000];
    static byte g_map_tem2[3000];
    static byte g_terrain_mem2[750];

    int i, offs;

    for (i = 0, offs = 0; i < 120; i++, offs += 100)     /* main map, 100 rows per column */
        map_col_ptrs[i] = sim_map + offs;

    for (i = 0, offs = 0; i < 60; i++, offs += 50) {     /* the 60x50 overlays + smooth scratch */
        pop_density_ptrs[i]     = g_pop_density + offs;
        densi_ptrs_tra[i] = g_traffic_density + offs;
        pollution_ptrs[i]       = g_pollution + offs;
        land_value_ptrs[i]      = g_land_value + offs;
        crime_ptrs[i]           = g_crime + offs;
        map_tem_ptrs[i]         = g_map_tem + offs;
        tem2_ptrs_map[i]        = g_map_tem2 + offs;
    }

    for (i = 0, offs = 0; i < 30; i++, offs += 25) {     /* the 30x25 terrain maps */
        g_terrain_ptrs[i]   = g_terrain_mem + offs;
        terrain_mem_ptrs[i] = g_terrain_mem2 + offs;
    }
}

/* Age the 60x50 traffic-density overlay each cycle: clear tiny values, else subtract 24
   (or 34 for heavy traffic >= 201).  Frameless C - no LINK frame. */
/* Dispatch one zone-centre tile to its handler, after updating the power counters. */
void process_map_tile()
{
    short powered;              /* truthy power bit from check_power(), not 0/1 - test != 0 only */

    g_tot2_count++;
    powered = updat6_power();
    if (powered != 0)
        g_zone_count_powered++;

    if (cur_tile <= PORTBASE) {
        if      (cur_tile < HOSPITAL)  road_tile_do(powered);   /* residential (+ churches) */
        else if (cur_tile < COMBASE) do_service_zone();       /* church / service zones     */
        else if (cur_tile < INDBASE) do_commercial(powered);
        else                         do_industrial(powered);
    } else {
        do_special_zone(powered);                             /* seaport/airport/power/etc. */
    }
}

/* The per-tick full map sweep (Micropolis MapScan): for every non-empty tile, refresh its
   power bit (if conductive) and dispatch by type - flood/radioactive/fire, roads, rail, zone
   centres, or the tiny-explosion animation.  Frameless C - no LINK frame. */
void density_scan_pop()
{
    int  sp = stack_num_power;
    register long budget = 0;
    register long capacity = (long)nuclear_plant_count * 2000 + (long)coal_plant_count * 700;

    memsetw(g_power_map, 0, 800);
    task_yield(0);

    while (sp >= 1) {
        int x = power_stack_x[sp];
        int y = stack_y_power[sp];
        int dir = 4;                                 /* 4 = don't move on the first step */
        int count;
        sp--;
        do {
            int d;

            if (++budget > capacity) {               /* out of generating capacity: brownout */
                if (g_message == MSG_NONE)
                    g_message = MSG_BROWNOUTS;
                stack_num_power = sp;
                return;
            }
            if ((char)budget == -1) task_yield(0);   /* yield every 256 tiles */

            switch (dir) {                            /* step one tile along the wire */
            case 0: if (--y < 0)     y = 0;    break; /* up    */
            case 1: if (++x > 0x77)  x = 0x77; break; /* right */
            case 2: if (++y > 99)    y = 99;   break; /* down  */
            case 3: if (--x < 0)     x = 0;    break; /* left  */
            }                                         /* case 4: stay put (first tile) */

            g_power_map[y * 8 + (x >> 4)] |= 1 << (x & 0xf);   /* power this tile */

            count = 0;                                /* find unpowered conductive neighbours */
            for (d = 0; d < 4 && count < 2; d++) {
                int nx = x, ny = y;
                switch (d) {
                case 0: if (y < 1)     continue; ny = y - 1; break;
                case 1: if (x + 1 >= 0x78) continue; nx = x + 1; break;
                case 2: if (y + 1 >= 100)  continue; ny = y + 1; break;
                case 3: if (x < 1)     continue; nx = x - 1; break;
                }
                if (g_power_map[ny * 8 + (nx >> 4)] & (1 << (nx & 0xf)))
                    continue;                         /* already powered */
                if (map_col_ptrs[nx][ny] & TILE_CONDUCT) {
                    count++;
                    dir = d;                          /* walk this way next step */
                }
            }
            if (count >= 2 && sp < 0xbb6) {            /* junction: save it to branch from later */
                sp++;
                power_stack_x[sp] = x;
                stack_y_power[sp] = y;
            }
        } while (count != 0);                          /* keep walking until a dead end */
    }
    stack_num_power = sp;
}

/* Push the current scan position onto the power-flood stack (bounded). */
void stack_push_power()
{
    if (stack_num_power < 2998) {
        stack_num_power++;
        power_stack_x[stack_num_power] = (byte)sim_x;
        stack_y_power[stack_num_power] = (byte)sim_y;
    }
}

/* Set the power bit for the current tile in the g_power_map bitmap (8 words per row). */
void set_power_bit()
{
    g_power_map[sim_y * 8 + (sim_x >> 4)] |= 1 << (sim_x & 0xf);
}

/* Is the current tile powered?  Power plants always are; otherwise test the g_power_map bit.
   WARNING: the result is a TRUTHY value, not a canonical 0/1.  For a normal tile it is the raw
   masked power bit `g_power_map[i] & (1 << (sim_x & 0xf))` - a single set bit up to 0x8000 (it is
   1 only for the power-plant special case).  It flows verbatim through updat6_power() into
   the `powered` parameter of road_tile_do/do_commercial/do_industrial/do_special_zone.  Test it
   zero/non-zero only; NEVER compare it `== YES`/`== 1` (that would fail on most powered tiles).
   This is why `powered` is typed `int`/`short`, not BOOL. */
short check_power()
{
    int idx;

    if (cur_tile == NUCLEAR || cur_tile == POWERPLANT)
        return 1;
    idx = sim_y * 8 + (sim_x >> 4);
    if (idx > 799)
        return 0;
    return g_power_map[idx] & (1 << (sim_x & 0xf));
}

/* Power-map bit test at (x,y): the sign bit (0x8000) if powered, 0 otherwise. */
short get_power_bit(x, y)
uint x;
int y;
{
    int idx = y * 8 + ((int)x >> 4);

    if (idx > 799)
        return 0;
    return (g_power_map[idx] & (1 << (x & 0xf))) ? -0x8000 : 0;
}

/* Build the column-pointer tables over the flat backing arrays: map_col_ptrs[x] = &sim_map[x*100]
   for the 120x100 map, plus the 60x50 half-overlays and the 30x25 terrain scratch maps.
   Frameless C - no LINK frame. */
void road_do()
{
    static TILE_TYPE road_tile_base_by_traffic[3] = {
    HBRIDGE, LTRFBASE, HTRFBASE
};

    TILE_TYPE *t = &map_col_ptrs[sim_x][sim_y];
    uint density_level, traffic_level;
    TILE_TYPE newtile;

    road_total++;
    /* starved of funding (< 30), ~1-in-512, not powered, and a second roll beats the effect:
       the road deteriorates */
    if (road_effect < 30 && (mix_rand_sim() & 0x1ff) == 0 && !(g_cur_tile_raw & TILE_CONDUCT) &&
        road_effect < (mix_rand_sim() & 0x3f)) {
        if ((cur_tile & 0xf) > 1 && (cur_tile & 0xf) != 0xf)
            *t = (RUBBLE | TILE_BULLDOZABLE) + sim_rand(3);   /* crumble to rubble */
        else
            *t = RIVER;                                   /* a bridge span washes out to water */
        return;
    }
    /* bridges (not burnable) carry extra traffic weight and get the drawbridge animation */
    if (!(g_cur_tile_raw & TILE_BURNABLE)) {
        road_total += 4;
        if (do_bridge() != 0)
            return;
    }
    /* base traffic weight of this road tile */
    if (cur_tile < LTRFBASE)      traffic_level = 0;
    else if (cur_tile < HTRFBASE) traffic_level = 1;
    else { road_total++; traffic_level = 2; }
    /* local traffic density band (0..3 -> 0..2) */
    density_level = densi_ptrs_tra[sim_x >> 1][sim_y >> 1] >> 6;
    if (density_level > 1) density_level--;
    /* repaint the tile for its congestion level if it changed */
    if (traffic_level != density_level) {
        newtile = (g_cur_tile_raw & 0xf400)              /* keep the flag bits */
                  + road_tile_base_by_traffic[density_level]
                  + ((cur_tile - HBRIDGE) & 0xf);        /* keep the orientation */
        if (density_level != 0)
            newtile += 0x800;                            /* heavy-traffic variant */
        *t = newtile;
    }
}
