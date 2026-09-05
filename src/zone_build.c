/*
 * zone_build.c - Zone development helpers  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The
 * growth/decline helpers the R/C/I zone handlers (zones.c) call to actually place or
 * remove building tiles as a zone develops.  The second argument throughout is the
 * land-value grade 0..3 from eval_land_value (Ghidra named it "density").
 *
 * Tile values use the TILE_TYPE enum.  Sozobon C: int = 16-bit.
 * (set_road_traffic_tile and get_power_bit are assembly - asm/*.)
 */
#include "../include/simcity.h"

/* The simulation RNG state and the external-market float, DATA+0x145a4.
   Sozobon LD's file table is SIXTY entries and splitting data.c seven ways needed two more
   than that, so the two smallest of the seven live at the head of the module whose DATA
   follows them instead of in an object of their own.  It is byte-neutral: simrng's data ends
   exactly where this module's begins (+0x145a4..+0x145b6, then zone_build.c's), and an object boundary emits nothing.  See
   docs/BYTE-IDENTICAL-LINK.md. */
long gfloat_ext_market = -2147483581;

short g_sim_rng[7] = {      /* 0x580ce - simulation RNG state (sim_rand/mix_rand_sim); [0] = sum slot */
    1018, 4521, 202, -419, 3, -25688, 468
};


/* Developed zone tiles carry conductive + burnable + bulldozable. */
#define ZONE_FLAGS      (TILE_CONDUCT | TILE_BURNABLE | TILE_BULLDOZABLE)   /* 0x7000 */

/* Smoke tiles: static frame carries conductive+burnable; the animated frame adds the
   animation bit and the power bit, and its type is SMOKEBASE + a per-building offset. */
#define SMOKE_STATIC_FLAGS  (TILE_CONDUCT | TILE_BURNABLE)                 /* 0x6000 */
#define SMOKE_ANIM_FLAGS    (TILE_POWERED | TILE_CONDUCT | TILE_BURNABLE | TILE_ANIM)

/* Stamp the 3x3 building whose size/grade select the tile group. */

/* Dispatch one zone-centre tile to its handler, after updating the power counters. */
void process_map_tile()
{
    short unused;               /* the original reserves this slot and never reads it */
    short powered;              /* truthy power bit from check_power(), not 0/1 - test != 0 only */

    g_tot2_count++;
    powered = updat6_power();
    if (powered != 0)
        g_zone_count_powered++;

    if      (cur_tile > PORTBASE) do_special_zone(powered);  /* seaport/airport/power/etc. */
    else if (cur_tile < HOSPITAL) road_tile_do(powered);     /* residential (+ churches)   */
    else if (cur_tile < COMBASE)  do_service_zone();         /* church / service zones     */
    else if (cur_tile < INDBASE)  do_commercial(powered);
    else                          do_industrial(powered);
}

void do_service_zone()
{
    if (cur_tile == HOSPITAL) {
        church_count++;
        if (!(sim_clock & 0xf)) draw_zone_area(HOSPITAL, 3);
        if (g_need_church == -1 && sim_rand(20) == 0)
            drop_service_effect(RESBASE);
    } else if (cur_tile == CHURCH) {
        hospital_count++;
        if (!(sim_clock & 0xf)) draw_zone_area(CHURCH, 3);
        if (g_hospital_need == -1 && sim_rand(20) == 0)
            drop_service_effect(RESBASE);
    }
}

/* Grow a residential zone: on an empty zone place a lone house or a small building once
   the neighbourhood is dense enough; on a developed one bump it a level.  Too much
   pollution blocks all growth. */
void draw_ind_smoke(powered)
int powered;
{
    static BOOL smoke_valid[8] = {
    1, 0, 1, 1, 0, 0, 1, 1
};
    static short smoke_cell1_dx[8] = {
    -1, 0, 1, 0, 0, 0, 0, 1
};
    static short smoke_cell1_dy[8] = {
    -1, 0, -1, -1, 0, 0, -1, -1
};
    static short smoke_cell2_dx[8] = {
    -1, 0, 1, 1, 0, 0, 1, 1
};
    static short smoke_cell2_dy[8] = {
    -1, 0, 0, -1, 0, 0, -1, 0
};
    static short smoke_cell1_anim[8] = {
    0, 0, 32, 40, 0, 0, 48, 56
};
    static short smoke_cell2_anim[8] = {
    0, 0, 36, 44, 0, 0, 52, 60
};
    static TILE_TYPE smoke_cell1_base[8] = {
    621, DIRT, 641, 649, DIRT, DIRT, 676, 686
};
    static TILE_TYPE smoke_cell2_base[8] = {
    621, DIRT, 644, 650, DIRT, DIRT, 677, 689
};

    register int v;

    if (cur_tile < IZB)                              /* only industrial building tiles */
        return;
    v = (cur_tile - IZB) >> 3;                       /* which of the 8 building variants */
    v &= 7;
    if (smoke_valid[v] == 0)                         /* this one has no smokestack */
        return;

    if (powered) {
        /* powered on: if cell 1 is currently the static tile, start both cells smoking */
        if ((map_col_ptrs[sim_x + smoke_cell1_dx[v]][sim_y + smoke_cell1_dy[v]] & TILE_TYPEMASK)
                == smoke_cell1_base[v]) {
            map_col_ptrs[sim_x + smoke_cell1_dx[v]][sim_y + smoke_cell1_dy[v]] =
                (smoke_cell1_anim[v] + (SMOKEBASE + SMOKE_STATIC_FLAGS + TILE_ANIM)) | TILE_POWERED;
            map_col_ptrs[sim_x + smoke_cell2_dx[v]][sim_y + smoke_cell2_dy[v]] =
                (smoke_cell2_anim[v] + (SMOKEBASE + SMOKE_STATIC_FLAGS + TILE_ANIM)) | TILE_POWERED;
        }
    } else {
        /* powered off: if cell 1 is currently animated (a higher tile), reset both to static */
        if ((map_col_ptrs[sim_x + smoke_cell1_dx[v]][sim_y + smoke_cell1_dy[v]] & TILE_TYPEMASK)
                > smoke_cell1_base[v]) {
            map_col_ptrs[sim_x + smoke_cell1_dx[v]][sim_y + smoke_cell1_dy[v]] =
                smoke_cell1_base[v] + SMOKE_STATIC_FLAGS;
            map_col_ptrs[sim_x + smoke_cell2_dx[v]][sim_y + smoke_cell2_dy[v]] =
                smoke_cell2_base[v] + SMOKE_STATIC_FLAGS;
        }
    }
}

void do_industrial(powered)
int powered;    /* truthy power flag, not 0/1: test zero/non-zero only - see check_power() */
{
    short value;                 /* -2 */
    int score;                   /* -4 */
    short traffic;               /* -6 */

    ind_zone_count++;
    draw_ind_smoke(powered);
    value = ind_p2_level(cur_tile);
    ind_pop += value;

    traffic = (value > sim_rand(5)) ? make_traffic(2) : 1;  /* dest = industrial */
    if (traffic == -1) {
        do_ind_out(value, sim_rand(1));
        return;
    }
    if (mix_rand_sim() & 7) return;

    score = g_ind_valve + industrial_eval(traffic);
    if (powered == 0) score = -500;

    if (score > -350 && score - 26380 > mix_rand_sim()) {          /* grow */
        plop_ind_zone(value, sim_rand(1));
        return;
    }
    if (score < 350 && score + 26380 < mix_rand_sim())             /* shrink */
        do_ind_out(value, sim_rand(1));
}

void do_commercial(powered)
int powered;    /* truthy power flag, not 0/1: test zero/non-zero only - see check_power() */
{
    register short value;
    register short traffic;
    int score;
    short eval;
    short grade;

    com_zone_count++;
    value = pop_level_com(cur_tile);
    com_pop += value;

    if (value > sim_rand(5))             /* an if, not a ternary: the original
                                            writes each arm straight into d4 */
        traffic = make_traffic(1);       /* dest = commercial */
    else
        traffic = 1;
    if (traffic == -1) {
        grade = eval_land_value();
        do_com_out(value, grade);
        return;
    }
    if (mix_rand_sim() & 7) return;              /* 1-in-8 evaluate */

    eval = eval_commercial(traffic);
    score = g_com_valve + eval;
    if (powered == 0) score = -500;

    if (traffic != 0 && score > -350 && score - 26380 > mix_rand_sim()) {  /* grow */
        grade = eval_land_value();
        plop_com_zone(value, grade);
        return;
    }
    if (score < 350 && score + 26380 < mix_rand_sim()) {                   /* shrink */
        grade = eval_land_value();
        do_com_out(value, grade);
    }
}

/* Decline a residential zone: big buildings drop to a smaller one; at the tipping point
   (0x10) collapse to an empty zone ringed with houses; otherwise remove one house tile. */
void road_tile_do(powered)
int powered;    /* truthy power flag, not 0/1: test zero/non-zero only - see check_power() */
{
    short pop, score, base, value, traffic;

    zone_count_res++;
    if (cur_tile == FREEZ)
        pop = res_zone_pop();                            /* empty zone: houses nearby */
    else
        pop = res_tile_density(cur_tile);
    res_pop += pop;

    if (pop > sim_rand(35))
        traffic = make_traffic(0);                       /* commute (dest = residential) */
    else
        traffic = 1;

    if (traffic == -1) {                                 /* no road route -> decline */
        value = eval_land_value();
        build_zone(pop, value);
        return;
    }
    if (cur_tile != FREEZ && (mix_rand_sim() & 7))       /* re-evaluate on centre, else 1-in-8 */
        return;

    base = eval_residential(traffic);
    score = g_res_valve + base;
    if (powered == 0)
        score = -500;                                    /* unpowered zones decay */

    if (score > -350 && score - 26380 > mix_rand_sim()) {          /* grow */
        if (pop == 0 && sim_rand(3) == 0) {
            set_road_traffic_tile();
            return;
        }
        value = eval_land_value();
        grow_residential(pop, value);
        return;
    }
    if (score < 350 && score + 26380 < mix_rand_sim()) {           /* shrink */
        value = eval_land_value();
        build_zone(pop, value);
    }
}

/* Animate the industrial smokestacks (Micropolis SetSmoke - the binary misnames this
   draw_road_traffic).  Each of the 8 industrial building variants may drive up to two
   smoke cells: when powered they show the animated SMOKEBASE frames, and when the power
   is cut they revert to their static tile.  (The smoke_* tables are the ex-"traffic_*"
   tables, likewise renamed.) */
void set_road_traffic_tile()
{
    if (g_need_church > 0) {
        drop_service_effect(HOSPITAL - 4);             /* top-left of the 3x3 hospital */
        g_need_church = 0;
    } else if (g_hospital_need > 0) {
        drop_service_effect(CHURCH - 4);           /* top-left of the 3x3 church */
        g_hospital_need = 0;
    }
}

/* Score a candidate lot tile (x,y): buildable (bare dirt or an empty residential slot)
   scores 1 plus one for each of its 4 neighbours that offers road/rail access; an
   already-built or blocked tile scores -1. */
short eval_land_value()
{
    register int v = land_value_ptrs[sim_x >> 1][sim_y >> 1] - pollution_ptrs[sim_x >> 1][sim_y >> 1];

    if (v < 30)  return 0;
    if (v < 80)  return 1;
    if (v < 150) return 2;
    return 3;
}

/* Try to grow an empty residential zone by one house: pick the best-scoring of the 8
   surrounding lots (random tiebreak) and drop a house tile sized by land-value grade. */
void grow_residential(pop, grade)
int pop;
short grade;
{
    short poll;

    poll = pollution_ptrs[sim_x >> 1][sim_y >> 1];
    if (poll > 128)                                              /* too polluted */
        return;

    if (cur_tile == FREEZ) {                                     /* empty zone */
        if (pop < 8) {
            eval_lot(grade);                                    /* try a single house */
            adjust_rog(1);
        } else if (pop_density_ptrs[sim_x >> 1][sim_y >> 1] > 0x40) {
            res_plop(0, grade);                                 /* dense: small apartment */
            adjust_rog(8);
        }
    } else if (pop < 0x28) {                                     /* developed: grow a level */
        res_plop((pop >> 3) - 1, grade);
        adjust_rog(8);
    }
}


/* Grow a commercial zone one level, capped by local land value (raw map value / 32). */
void plop_com_zone(value, grade)
short value;
short grade;
{
    register int lv;

    lv = land_value_ptrs[sim_x >> 1][sim_y >> 1];
    lv >>= 5;
    if (value > lv) return;
    if (value >= 5) return;
    com_plop(value, grade);
    adjust_rog(8);
}

/* Grow an industrial zone one level (max 4). */
void plop_ind_zone(value, grade)
short value;
short grade;
{
    if (value < 4) {
        ind_plop(value, grade);
        adjust_rog(8);
    }
}

/* Adjust the rate-of-growth overlay at the current tile's 8x8 block. */
void adjust_rog(delta)
int delta;
{
    register int x = sim_x >> 3;
    register int y = sim_y >> 3;

    g_rate_of_growth[x][y] += delta * 4;
}

void build_zone(value, grade)
int value;
int grade;
{
    static short zone_fill_tile_order[10] = {   /* 0x5816c: the original's slot is 20
                                                  bytes, the tenth zero-filled */
    0, 3, 6, 1, 4, 7, 2, 5, 8
};

    register short dx, dy, type, i;

    if (value == 0)
        return;

    if (value > 0x10) {                                        /* large building -> smaller one */
        res_plop((value - 0x18) >> 3, grade);
        adjust_rog(-8);
        return;
    }

    if (value == 0x10) {                                       /* collapse to empty zone + houses */
        adjust_rog(-8);
        map_col_ptrs[sim_x][sim_y] =
            (ZONE_FLAGS | TILE_ZONE | FREEZ) | get_power_bit(sim_x, sim_y);
        for (dx = sim_x - 1; dx <= sim_x + 1; dx++)
            for (dy = sim_y - 1; dy <= sim_y + 1; dy++)
                if ((map_col_ptrs[dx][dy] & TILE_TYPEMASK) != FREEZ)
                    map_col_ptrs[dx][dy] =
                        (sim_rand(2) + grade + (ZONE_FLAGS | HOUSE)) | get_power_bit(dx, dy);
    }

    if (value < 0x10) {                                        /* remove a single house tile */
        adjust_rog(-1);
        i = 0;
        for (dx = sim_x - 1; dx <= sim_x + 1; dx++)
            for (dy = sim_y - 1; dy <= sim_y + 1; i++, dy++) {
                type = map_col_ptrs[dx][dy] & TILE_TYPEMASK;
                if (type >= HOUSE && type <= LASTHOUSE) {      /* a house tile */
                    map_col_ptrs[dx][dy] =
                        (zone_fill_tile_order[i] + (ZONE_FLAGS | FREEZ) - 4)
                        | get_power_bit(dx, dy);
                    return;
                }
            }
    }
}

/* Shrink a commercial zone: to the empty COMBASE tile at level 1, else down a building. */
void do_com_out(value, grade)
int value;
short grade;
{
    if (value > 1) {
        com_plop(value - 2, grade);
        adjust_rog(-8);
    } else if (value == 1) {
        drop_service_effect(COMBASE);
        adjust_rog(-8);
    }
}

/* Shrink an industrial zone (mirrors do_com_out). */
void do_ind_out(value, grade)
int value;
short grade;
{
    if (value > 1) {
        ind_plop(value - 2, grade);
        adjust_rog(-8);
    } else if (value == 1) {
        drop_service_effect(INDBASE);
        adjust_rog(-8);
    }
}

/* Population of a developed residential tile: 16, 24, 32 or 40. */
short res_tile_density(tile)
TILE_TYPE tile;
{
    return ((tile - RZB) / 9 & 3) * 8 + 0x10;
}

/* Population level (0..5) of a commercial tile by building size. */
short pop_level_com(tile)
TILE_TYPE tile;
{
    if (tile == COMCLR) return 0;             /* empty commercial zone */
    return ((tile - CZB) / 9) % 5 + 1;
}

/* Population level (0..4) of an industrial tile by building size. */
short ind_p2_level(tile)
TILE_TYPE tile;
{
    if (tile == INDCLR) return 0;             /* empty industrial zone */
    return ((tile - IZB) / 9 & 3) + 1;
}

void eval_lot(value)
short value;
{
    static short lot_scan_dx[9] = {   /* 18 bytes at 0x58180, the ninth zero-filled */
    -1, 0, 1, -1, 1, -1, 0, 1
};
    static short lot_scan_dy[8] = {
    -1, -1, -1, 0, 0, 1, 1, 1
};

    short best_pos;
    register short i, px, py, s, best;
    register short *sdx, *sdy;

    sdx = lot_scan_dx;
    sdy = lot_scan_dy;
    best_pos = 0;
    best = 0;
    for (i = 1; i < 9; i++) {
        px = sim_x + *sdx++;
        py = sim_y + *sdy++;
        s = lot_tile_eval(px, py);
        if (s != 0) {
            if (s > best) {
                best = s;
                best_pos = i;
            }
            if (s == best && sim_rand(7) == 0)
                best_pos = i;                            /* random tiebreak */
        }
    }
    if (best_pos != 0) {
        px = sim_x + (lot_scan_dx - 1)[best_pos];    /* the table is indexed from 1 here */
        py = sim_y + (lot_scan_dy - 1)[best_pos];
        map_col_ptrs[px][py] =
            (sim_rand(2) + value * 3 + (ZONE_FLAGS | HOUSE)) | get_power_bit(px, py);
    }
}
void res_plop(value, grade)
int value;
int grade; { drop_service_effect((value + grade * 4) * 9 + RZB - 4); }
void com_plop(value, grade)
int value;
int grade; { drop_service_effect((value + grade * 5) * 9 + CZB - 4); }
void ind_plop(value, grade)
int value;
int grade; { drop_service_effect((value + grade * 4) * 9 + IZB - 4); }

short lot_tile_eval(x, y)
int x;
int y;
{
    static short lot_adj_dx4[4] = {
    0, 1, 0, -1
};
    static short lot_adj_dy4[4] = {
    -1, 0, 1, 0
};

    register short *dx = lot_adj_dx4;
    register short *dy = lot_adj_dy4;
    register int t;                 /* the tile type, then the loop index */
    register int score;
    register int nx, ny;

    t = map_col_ptrs[x][y] & TILE_TYPEMASK;
    if (t != 0 && (t < RESBASE || t > HOUSE - 1))      /* not empty land / zone slot */
        return -1;

    score = 1;
    for (t = 0; t < 4; t++) {
        nx = x + *dx++;
        ny = y + *dy++;
        if (in_map_bounds(nx, ny) && map_col_ptrs[nx][ny] != 0 &&
            (map_col_ptrs[nx][ny] & TILE_TYPEMASK) < 0xcf)     /* road/rail (below HPOWER) */
            score++;
    }
    return score;
}

short drop_service_effect(base_tile)
short base_tile;
{
    static short zone3x3_dx[9] = {
    -1, 0, 1, -1, 0, 1, -1, 0, 1
};
    static short zone3x3_dy[9] = {
    -1, -1, -1, 0, 0, 0, 1, 1, 1
};

    register short i, bx, by, x, y;
    register short *ddx, *ddy;

    x = sim_x;
    y = sim_y;
    ddx = zone3x3_dx;
    ddy = zone3x3_dy;

    for (i = 0; i < 9; i++) {                        /* abort over any disaster tile */
        bx = map_col_ptrs[x + ddx[i]][y + ddy[i]] & TILE_TYPEMASK;
        if (bx >= FLOOD && bx < LASTFIRE + 1)
            return 0;
    }
    for (i = 0; i < 9; i++) {
        bx = x + ddx[i];
        by = y + ddy[i];
        map_col_ptrs[bx][by] = (base_tile + (TILE_CONDUCT | TILE_BURNABLE)) | get_power_bit(bx, by);
        base_tile++;
    }
    g_cur_tile_raw = map_col_ptrs[x][y];
    updat6_power();
    map_col_ptrs[x][y] |= TILE_ZONE | TILE_BULLDOZABLE;
    /* falls off the end: the original branches straight to the epilogue here
       and leaves d0 alone.  Only the early disaster abort returns a value. */
}

short eval_residential(traffic)
short traffic;
{
    register int v;
    if (traffic < 0) return -3000;              /* no road access */
    /* LAND()/POLL() are eval.c's macros - out of scope here, so spelled out
       (K&R would otherwise compile them as calls to functions that do not exist) */
    v = land_value_ptrs[sim_x >> 1][sim_y >> 1];
    v -= pollution_ptrs[sim_x >> 1][sim_y >> 1];
    v = (v < 0) ? 0 : v * 0x20;
    if (v > 6000) v = 6000;
    return v - 3000;
}

short eval_commercial(traffic)
int traffic;
{
    if (traffic < 0) return -3000;              /* no road access */
    return g_com_rate_map[sim_x >> 3][sim_y >> 3];
}

short industrial_eval(traffic)
int traffic;
{
    return (traffic < 0) ? -1000 : 0;
}

int res_zone_pop()
{
    register short t;
    register int x, y;
    register int count;

    count = 0;
    for (x = sim_x - 1; x <= sim_x + 1; x++)
        for (y = sim_y - 1; y <= sim_y + 1; y++) {
            t = map_col_ptrs[x][y] & TILE_TYPEMASK;
            if (t >= HOUSE && t <= HOUSE + 11)       /* the 12 populated house tiles */
                count++;
        }
    return count;
}




/* Set or clear the TILE_POWERED bit on the current tile from check_power();
   returns the power state verbatim (the truthy power bit, not 0/1 - see check_power). */

/* Zone-class predicates: is a tile in the residential / commercial / industrial range. */
BOOL is_residential_tile(tile)
TILE_TYPE tile;
{
    if (tile >= FREEZ && tile < COMBASE) return YES;
    return NO;
}
BOOL is_commercial_tile(tile)
TILE_TYPE tile;
{
    if (tile >= COMBASE && tile < INDBASE) return YES;
    return NO;
}
BOOL is_industrial_tile(tile)
TILE_TYPE tile;
{
    if (tile >= INDBASE && tile < PORTBASE) return YES;
    return NO;
}

short updat6_power()
{
    uint powered = check_power();
    map_col_ptrs[sim_x][sim_y] = powered ? (g_cur_tile_raw | TILE_POWERED)
                                          : (g_cur_tile_raw & ~TILE_POWERED);
    return powered;
}
