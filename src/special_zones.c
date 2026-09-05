/*
 * special_zones.c - Special-zone per-tick handlers and zone drawing  (Phase 4)
 *
 * One original translation unit at 0x39308..0x39a00: the per-tick handler for a special
 * zone centre, the 4x4 and NxN tile stamps it uses, the airport sprite spawner, the
 * power-plant animation, and the meltdown.  They were in render.c; the original keeps
 * them together and apart from the raster primitives, which matters because a call
 * within an object is a PC-relative bsr and one across objects a relocated jsr.
 *
 * Tile values use the TILE_TYPE enum.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"



/* The commons this object owns, in the order the shipped binary allocates them.
   Sozobon LD gives a common its address where it is FIRST MENTIONED, and a module
   emits its own commons ahead of every symbol it references - so a definition here,
   in address order, is what puts this run where the original has it.  In data_bss.c
   (the last object) they would have been ordered by whoever referenced them first. */
TASK task_tcb_array[5];
TASK_TIMER task_timer_table[5];
long task_stack_top;
void * task_stack_limit;
TASK * g_current_task;
TASK * task_next_ptr;
short task_count;

/* Aim the raster helpers (draw_line, icon8_map_draw, ...) at a destination bitmap: its base
   address, the row stride as a shift (log2 of the bytes-per-row, for y<<row_shift address
   math) and that same stride in bytes.  E.g. the 128px 4-plane graph bitmap = (buf, 6, 64). */
void do_special_zone(powered)
int powered;    /* truthy power flag, not 0/1: test zero/non-zero only - see check_power() */
{
    static short meltdown_chance_by_level[3] = {
    30000, 15000, 9000
};

    short effect;

    switch (cur_tile) {

    case NUCLEAR:
        /* random meltdown chance scaled by difficulty */
        if (sim_rand(meltdown_chance_by_level[g_game_level]) == 0 && g_disabled_disasters == NO) {
            do_meltdown(sim_x, sim_y);
            break;
        }
        nuclear_plant_count++;
        if (!(sim_clock & 7)) draw_zone_area(NUCLEAR, 4);
        push_power_stack();                              /* seed the power flood */
        map_col_ptrs[sim_x][sim_y + 1] = NUKE_ANIM;      /* reactor swirl */
        break;

    case FULLSTADIUM:
        stadium_count++;
        if (!(sim_clock & 7)) draw_stadium_tiles(STADIUM);   /* game over, back to empty */
        break;

    case STADIUM:
        stadium_count++;
        if (!(sim_clock & 0xf)) draw_zone_area(STADIUM, 4);
        if (powered && !(sim_clock & 0x1f)) {            /* kick off a football game */
            draw_stadium_tiles(FULLSTADIUM);
            map_col_ptrs[sim_x + 1][sim_y]     = FOOTBALL_TOP;     /* upper field cell */
            map_col_ptrs[sim_x + 1][sim_y + 1] = FOOTBALL_BOTTOM;  /* lower field cell */
        }
        break;

    case POLICESTATION:
        station_count_police++;
        if (!(sim_clock & 7)) draw_zone_area(POLICESTATION, 3);
        if (powered)
            effect = police_effect;
        else
            effect = police_effect >> 1;                 /* unpowered = half strength */
        if (find_perimeter_road() == 0) effect >>= 1;    /* no road access = half again */
        COVERAGE(g_police_map, sim_x >> 3, sim_y >> 3) += effect;
        break;

    case FIRESTATION:
        fire_station_count++;
        if (!(sim_clock & 7)) draw_zone_area(FIRESTATION, 3);
        if (powered)
            effect = fire_effect;
        else
            effect = fire_effect >> 1;                   /* unpowered = half strength */
        if (find_perimeter_road() == 0) effect >>= 1;    /* no road access = half again */
        COVERAGE(g_fire_map, sim_x >> 3, sim_y >> 3) += effect;
        break;

    case POWERPLANT:
        coal_plant_count++;
        if (!(sim_clock & 0xf)) draw_zone_area(POWERPLANT, 4);
        push_power_stack();                              /* seed the power flood */
        special_anim_tiles_draw(sim_x, sim_y);
        break;

    case AIRPORT:
        airport_count++;
        if (!(sim_clock & 7)) draw_zone_area(AIRPORT, 6);
        if (powered) {
            if ((map_col_ptrs[sim_x + 1][sim_y - 1] & TILE_TYPEMASK) == RADAR)
                map_col_ptrs[sim_x + 1][sim_y - 1] = RADAR_ANIM;     /* start it spinning */
        } else
            map_col_ptrs[sim_x + 1][sim_y - 1] = RADAR_STATIC;       /* radar dish idle */
        if (powered)
            gen_airport_sprites();
        break;

    case PORT:
        seaport_count++;
        if (!(sim_clock & 7)) draw_zone_area(PORT, 4);
        if (g_frame_sprite[4] == 0 && powered)           /* slot 4 = ship */
            spawn_ship();
        break;
    }
}

/* Wipe the 128x80 four-plane graph bitmap to its empty background.  Each 8-byte group is
   one 16-pixel span across the 4 interleaved planes (planes 0,1,3 = 0xffff, plane 2 = 0),
   i.e. a solid colour-11 fill; 640 groups cover all 5120 bytes. */
void draw_stadium_tiles(base_tile)
register TILE_TYPE base_tile;           /* d3, stepped in place as the tile number */
{
    register int x, y;                  /* both are reused as the loop counters */
    register TILE_TYPE *p, *q;

    base_tile -= 5;
    x = sim_x - 1;
    y = sim_y - 1;
    p = &map_col_ptrs[x][y];

    /* Outer over y walking rows, inner over x walking columns - the tile
       number runs along x, not along y. */
    y = 4;
    while (y-- != 0) {
        x = 4;
        q = p;
        while (x-- != 0) {
            *q = base_tile++ + (TILE_POWERED | TILE_CONDUCT | TILE_BURNABLE);
            q += 100;                   /* next column */
        }
        p++;                            /* next row */
    }

    map_col_ptrs[sim_x][sim_y] |= TILE_POWERED | TILE_ZONE;   /* centre stays a powered zone */
}

/* Set the rectangle that clip_draw_line / outcode clip against.  The original stores each
   x/y pair with a single long move (g_clip_xmin+g_clip_ymin, then g_clip_xmax+g_clip_ymax);
   the four short writes below are equivalent. */
/* Airport per-tick: occasionally launch an airplane (1-in-5), else occasionally a helicopter. */
void gen_airport_sprites()
{
    if (sim_rand(5) == 0)
        airplane_generate(sim_x, sim_y);
    else if (sim_rand(6) == 0)
        helicopter_generate(sim_x, sim_y);
}

/* Update the four animated smoke/glow tiles around a power plant at (x,y). */
void special_anim_tiles_draw(x, y)
register int x;
register int y;
{
    static TILE_TYPE powerplant_anim_tile[4] = {
    COALSMOKE1, COALSMOKE2, COALSMOKE3, COALSMOKE4
};
    static short powerplant_anim_dx[4] = {
    1, 2, 1, 2
};
    static short powerplant_anim_dy[4] = {
    -1, -1, 0, 0
};

    register short *pdx;                             /* a3 - an initialiser here would */
    register short *pdy;                             /* a4   make these frame slots */
    register int i;                                  /* d5 */

    pdx = powerplant_anim_dx;
    pdy = powerplant_anim_dy;
    for (i = 0; i < 4; i++)
        map_col_ptrs[x + pdx[i]][y + pdy[i]] =
            powerplant_anim_tile[i] + (TILE_POWERED | TILE_CONDUCT | TILE_ANIM);
}

/* Move/redraw the dashed rubber-band box that shows the current tool footprint on the
   map, snapped to the 8px grid and clipped to the map view. */
void do_meltdown(x, y)
register short x;
register short y;
{
    TILE_TYPE tile;
    register short tx, ty, i;
    register TILE_TYPE *p, *q;

    g_frame_sprite[7] = 1;
    g_x_sprite[7] = x << 3;
    g_y_sprite[7] = y << 3;

    p = map_col_ptrs[x - 1] + y - 1;   /* the step back is part of the address:
                                          subq.l #2 before the movea */
    tx = 4;                                              /* 4x4 fire core */
    while (tx-- != 0) {
        ty = 4;
        q = p;
        while (ty-- != 0)
            *q++ = sim_rand(3) + (TILE_ANIM | FIRE);     /* add, not or */
        p += 100;
    }

    for (i = 0; i < 200; i++) {                          /* scatter fallout */
        if ((i & 0x1f) == 0x1f) task_yield(0L);
        tx = x - 20 + sim_rand(40);
        ty = y - 15 + sim_rand(30);
        if (tx < 0 || tx > 118) continue;
        if (ty < 0 || ty > 98) continue;
        q = &map_col_ptrs[tx][ty];
        tile = *q;
        if (!(tile & TILE_ZONE) &&
            ((tile & TILE_BURNABLE) || tile == DIRT))
            *q = RADIATION_TILE;
    }
    g_x_message = x;
    g_y_message = y;
    set_message(MSG_NOTICE_MELTDOWN);
}

/* Flash the map at the current notice location for ~250 ticks (the "go-to" attention
   blink), then restore the view. */
void draw_zone_area(base_tile, size)
register TILE_TYPE base_tile;            /* d3, stepped in place */
register int size;                       /* d4 */
{
    register int x, y;                   /* reused as the two countdowns */
    register TILE_TYPE *p, *q;

    base_tile -= size + 1;
    x = sim_x - 1;
    y = sim_y - 1;
    p = &map_col_ptrs[x][y];

    y = size;
    while (y-- != 0) {
        x = size;
        q = p;
        while (x-- != 0) {
            if (*q & TILE_TYPEMASK)          /* occupied: leave it alone */
                ;
            else                             /* only fill empty ground */
                *q = base_tile + (TILE_CONDUCT | TILE_BURNABLE);
            base_tile++;
            q += 100;                        /* next column */
        }
        p++;                                 /* next row */
    }
}
