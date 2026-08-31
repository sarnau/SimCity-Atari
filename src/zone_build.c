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

/* Developed zone tiles carry conductive + burnable + bulldozable. */
#define ZONE_FLAGS      (TILE_CONDUCT | TILE_BURNABLE | TILE_BULLDOZABLE)   /* 0x7000 */

/* Smoke tiles: static frame carries conductive+burnable; the animated frame adds the
   animation bit and the power bit, and its type is SMOKEBASE + a per-building offset. */
#define SMOKE_STATIC_FLAGS  (TILE_CONDUCT | TILE_BURNABLE)                 /* 0x6000 */
#define SMOKE_ANIM_FLAGS    (TILE_POWERED | TILE_CONDUCT | TILE_BURNABLE | TILE_ANIM)

/* Stamp the 3x3 building whose size/grade select the tile group. */
void res_plop(value, grade)
int value;
int grade; { drop_service_effect((value + grade * 4) * 9 + RES_BUILD_BASE); }
void com_plop(value, grade)
int value;
int grade; { drop_service_effect((value + grade * 5) * 9 + COM_BUILD_BASE); }
void ind_plop(value, grade)
int value;
int grade; { drop_service_effect((value + grade * 4) * 9 + IND_BUILD_BASE); }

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

    uint v;
    int c1x, c1y, c2x, c2y;

    if (cur_tile < IZB)                              /* only industrial building tiles */
        return;
    v = ((cur_tile - IZB) >> 3) & 7;                /* which of the 8 building variants */
    if (smoke_valid[v] == 0)                         /* this one has no smokestack */
        return;

    c1x = smoke_cell1_dx[v] + sim_x;  c1y = smoke_cell1_dy[v] + sim_y;
    c2x = smoke_cell2_dx[v] + sim_x;  c2y = smoke_cell2_dy[v] + sim_y;

    if (powered == 0) {
        /* powered off: if a cell is currently animated (a higher tile), reset to static */
        if (smoke_cell1_base[v] < (map_col_ptrs[c1x][c1y] & TILE_TYPEMASK)) {
            map_col_ptrs[c1x][c1y] = smoke_cell1_base[v] | SMOKE_STATIC_FLAGS;
            map_col_ptrs[c2x][c2y] = smoke_cell2_base[v] | SMOKE_STATIC_FLAGS;
        }
    } else {
        /* powered on: if a cell is currently the static tile, start it smoking */
        if ((map_col_ptrs[c1x][c1y] & TILE_TYPEMASK) == smoke_cell1_base[v]) {
            map_col_ptrs[c1x][c1y] = (SMOKEBASE + smoke_cell1_anim[v]) | SMOKE_ANIM_FLAGS;
            map_col_ptrs[c2x][c2y] = (SMOKEBASE + smoke_cell2_anim[v]) | SMOKE_ANIM_FLAGS;
        }
    }
}

void grow_residential(pop, grade)
int pop;
short grade;
{
    if (pollution_ptrs[sim_x >> 1][sim_y >> 1] >= 0x81)          /* too polluted */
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

/* Grow a residential zone: on an empty zone place a lone house or a small building once
   the neighbourhood is dense enough; on a developed one bump it a level.  Too much
   pollution blocks all growth. */
/* Grow a commercial zone one level, capped by local land value (raw map value / 32). */
void plop_com_zone(value, grade)
short value;
short grade;
{
    if (value <= (land_value_ptrs[sim_x >> 1][sim_y >> 1] >> 5) && value < 5) {
        com_plop(value, grade);
        adjust_rog(8);
    }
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

void build_zone(value, grade)
int value;
int grade;
{
    static short zone_fill_tile_order[9] = {
    0, 3, 6, 1, 4, 7, 2, 5, 8
};

    int dx, dy, i;

    if (value == 0)
        return;

    if (value >= 0x11) {                                        /* large building -> smaller one */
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
                        ((ZONE_FLAGS | HOUSE) + grade + sim_rand(2)) | get_power_bit(dx, dy);
    }

    if (value < 0x10) {                                        /* remove a single house tile */
        adjust_rog(-1);
        i = 0;
        for (dx = sim_x - 1; dx <= sim_x + 1; dx++)
            for (dy = sim_y - 1; dy <= sim_y + 1; dy++, i++) {
                short type = map_col_ptrs[dx][dy] & TILE_TYPEMASK;
                if (type >= HOUSE && type < RES_BUILD_BASE) {  /* a house tile */
                    map_col_ptrs[dx][dy] =
                        ((ZONE_FLAGS | RESBASE) + zone_fill_tile_order[i]) | get_power_bit(dx, dy);
                    return;
                }
            }
    }
}

/* Decline a residential zone: big buildings drop to a smaller one; at the tipping point
   (0x10) collapse to an empty zone ringed with houses; otherwise remove one house tile. */
/* Shrink a commercial zone: to the empty COMBASE tile at level 1, else down a building. */
void do_com_out(value, grade)
int value;
short grade;
{
    if (value < 2) {
        if (value == 1) {
            drop_service_effect(COMBASE);
            adjust_rog(-8);
        }
    } else {
        com_plop(value - 2, grade);
        adjust_rog(-8);
    }
}

/* Animate the industrial smokestacks (Micropolis SetSmoke - the binary misnames this
   draw_road_traffic).  Each of the 8 industrial building variants may drive up to two
   smoke cells: when powered they show the animated SMOKEBASE frames, and when the power
   is cut they revert to their static tile.  (The smoke_* tables are the ex-"traffic_*"
   tables, likewise renamed.) */
/* Shrink an industrial zone (mirrors do_com_out). */
void do_ind_out(value, grade)
int value;
short grade;
{
    if (value < 2) {
        if (value == 1) {
            drop_service_effect(INDBASE);
            adjust_rog(-8);
        }
    } else {
        ind_plop(value - 2, grade);
        adjust_rog(-8);
    }
}

/* Score a candidate lot tile (x,y): buildable (bare dirt or an empty residential slot)
   scores 1 plus one for each of its 4 neighbours that offers road/rail access; an
   already-built or blocked tile scores -1. */
void eval_lot(value)
int value;
{
    static short lot_scan_dx[8] = {
    -1, 0, 1, -1, 1, -1, 0, 1
};
    static short lot_scan_dy[8] = {
    -1, -1, -1, 0, 0, 1, 1, 1
};

    int best_score = 0, best_pos = 0, i;

    for (i = 1; i < 9; i++) {
        short s = lot_tile_eval(lot_scan_dx[i - 1] + sim_x, lot_scan_dy[i - 1] + sim_y);
        if (s != 0) {
            if (best_score < s) { best_score = s; best_pos = i; }
            if (s == best_score && sim_rand(7) == 0) best_pos = i;   /* random tiebreak */
        }
    }
    if (best_pos != 0) {
        int px = lot_scan_dx[best_pos - 1] + sim_x;
        int py = lot_scan_dy[best_pos - 1] + sim_y;
        map_col_ptrs[px][py] =
            ((ZONE_FLAGS | HOUSE) + value * 3 + sim_rand(2)) | get_power_bit(px, py);
    }
}

/* Try to grow an empty residential zone by one house: pick the best-scoring of the 8
   surrounding lots (random tiebreak) and drop a house tile sized by land-value grade. */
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

    uint type = map_col_ptrs[x][y] & TILE_TYPEMASK;
    int score, i;

    if (type != 0 && !(type >= RESBASE && type < HOUSE))   /* not empty land / zone slot */
        return -1;

    score = 1;
    for (i = 0; i < 4; i++) {
        int nx = lot_adj_dx4[i] + x;
        int ny = lot_adj_dy4[i] + y;
        if (in_map_bounds(nx, ny) && map_col_ptrs[nx][ny] != 0 &&
            (map_col_ptrs[nx][ny] & TILE_TYPEMASK) < 0xcf)     /* road/rail (below HPOWER) */
            score++;
    }
    return score;
}
