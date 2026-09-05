/*
 * sprites.c - Sprite direction, spawning, drawing and train movement
 *             (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile: sprite direction, train/ship movement, the monster
 * spawn, vehicle crashes, the clipped sprite blitter, the spawn generators, the collision/
 * geometry helpers, the fire/explosion spawners, and the per-frame movers for every sprite
 * (monster/tornado/explosion/helicopter/airplane, spawn_ship, to_sprite_dist,
 * gen_airport_sprites, sprit_map_marke_dra).  The whole sprite subsystem is C - the movers
 * are frameless (register-variable locals, no LINK frame).  Directions use the SPRITE_DIR8
 * (8-way, 1..8) and TRAIN_DIR (4-way + stopped) enums; slots are indexed by SPRITE_TYPE.
 * Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* 8-way direction from (x1,y1) toward (x2,y2), mapped through sprite_dir_to_frame[].
   Also stores the Manhattan distance in g_dist_sprite. */


/* SPRITES' own .bss, 0x72fa0..0x72fcc, in address order.  g_monster_turn_flag was a static
   inside monster_move(); it sits in the middle of this run, so it is declared here too. */
static short g_dist_sprite;	/* 0x00072fa0 */
static short g_cycle_sprite;	/* 0x00072fa2 */
static short g_plane_dest_x;	/* 0x00072fa4 */
static short g_pla2_y;	/* 0x00072fa6 */
static short g_hel2_x;	/* 0x00072fa8 */
static short g_home_y_heli;	/* 0x00072faa */
static short g_heli_count;	/* 0x00072fac */
static TRAIN_DIR g_train_dir;	/* 0x00072fae */
static short g_monster_count;	/* 0x00072fb0 */
static BOOL g_monster_turn_flag;	/* 0x00072fb2 */
static short g_mon2_x;	/* 0x00072fb4 */
static short g_mon3_y;	/* 0x00072fb6 */
static short g_mon5_x;	/* 0x00072fb8 */
static short g_mon6_y;	/* 0x00072fba */
static BOOL g_mon4_flag;	/* 0x00072fbc */
static short g_hel3_cooldown;	/* 0x00072fbe */
static short g_mon7_count;	/* 0x00072fc0 */
static short g_shi2_count;	/* 0x00072fc2 */
static short g_tornado_count;	/* 0x00072fc4 */
static SPRITE_DIR8 g_avoid_dir_ship;	/* 0x00072fc6 */
static short g_ship_count;	/* 0x00072fc8 */
static SPRITE_DIR8 g_new_dir_ship;	/* 0x00072fca */

void move_objects()
{

    if (g_sim_speed == SIM_SPEED_PAUSE)
        return;
    g_cycle_sprite++;
    g_sprite_rng[6] = g_cycle_sprite;                /* also seeds the sprite RNG */
    if (g_frame_sprite[SPRITE_TRAIN])      do_train_sprite();
    if (g_frame_sprite[SPRITE_HELICOPTER]) helic_upd();
    if (g_frame_sprite[SPRITE_AIRPLANE])   update_airplane();
    if (g_frame_sprite[SPRITE_SHIP])       do_ship_sprite();
    if (g_frame_sprite[SPRITE_MONSTER])    do_monster_sprite();
    if (g_frame_sprite[SPRITE_TORNADO])    do_tornado_sprite();
    if (g_frame_sprite[SPRITE_EXPLOSION])  do_explosion();
}

/* Move the train along the rails.  Every 4th cycle it looks for a rail tile in a
   random order (never straight back), turning onto it; if none is found it stops,
   and despawns if it was already stopped. */
short g_sprite_rng[7] = {
    1018, 4521, 202, -419, 3, -25688, 468
};

void do_ship_sprite()
{
    static short ship_dir_dx[9] = {
    0, 0, 1, 1, 1, 0, -1, -1, -1
};
    static short ship_dir_dy[9] = {
    0, -1, -1, 0, 1, 1, 1, 0, -1
};
    static short ship_move_dx[9] = {
    0, 0, 2, 2, 2, 0, -2, -2, -2
};
    static short ship_move_dy[9] = {
    0, -2, -2, 0, 2, 2, 2, 0, -2
};
    static TILE_TYPE ship_valid_tiles[8] = {
    RIVER, CHANNEL, HPOWER, VPOWER, HRAIL, VRAIL, BRWH, BRWV
};

    short start, k;
    register short nx, ny, dir, tile;

    if (g_shi2_count == 0) {
        play_sfx(SND_SHIP_HORN);
        g_shi2_count = 400;
    } else
        g_shi2_count--;

    if (g_ship_count == 0) {
        g_ship_count = 9;
        if (g_frame_sprite[SPRITE_SHIP] != g_new_dir_ship) {          /* still turning */
            g_frame_sprite[SPRITE_SHIP] =
                turn_toward_dir(g_frame_sprite[SPRITE_SHIP], g_new_dir_ship);
            return;
        }
        start = sprite_rand(7);
        for (k = start; k < start + 8; k++) {                        /* try 8 dirs from a random start */
            dir = (k & 7) + DIR8_N;
            if (dir == g_avoid_dir_ship) continue;                   /* don't turn back */
            nx = (g_x_sprite[SPRITE_SHIP] >> 4) + ship_dir_dx[dir];
            ny = (g_y_sprite[SPRITE_SHIP] >> 4) + ship_dir_dy[dir];
            if (in_map_bounds(nx, ny) == NO) continue;
            tile = map_col_ptrs[nx][ny] & TILE_TYPEMASK;
            if (tile == CHANNEL || tile == BRWH || tile == BRWV ||
                ship_can_turn(tile, g_avoid_dir_ship, dir) != NO) {
                g_new_dir_ship = dir;
                g_frame_sprite[SPRITE_SHIP] =
                    turn_toward_dir(g_frame_sprite[SPRITE_SHIP], g_new_dir_ship);
                g_avoid_dir_ship = dir + 4;                          /* forbid the reverse next time */
                if (g_avoid_dir_ship > 8) g_avoid_dir_ship -= 8;
                break;
            }
        }
        if (k == start + 8) {                                        /* boxed in: pick a random heading */
            g_avoid_dir_ship = 10;                                   /* 10 = avoid nothing */
            g_new_dir_ship = sprite_rand(7) + DIR8_N;
        }
    } else {
        g_ship_count--;
        dir = g_frame_sprite[SPRITE_SHIP];
        if (dir == g_new_dir_ship) {                                 /* drift straight ahead */
            g_x_sprite[SPRITE_SHIP] += ship_move_dx[dir];
            g_y_sprite[SPRITE_SHIP] += ship_move_dy[dir];
        }
    }

    tile = get_tile_at_pixel(g_x_sprite[SPRITE_SHIP], g_y_sprite[SPRITE_SHIP]);
    if (tile == -1) {                                                /* off-map: vanish */
        g_frame_sprite[SPRITE_SHIP] = 0;
        return;
    }
    for (dir = 0; dir < 8; dir++) {
        if (tile == ship_valid_tiles[dir]) return;                   /* still on navigable water */
        if (dir == 7) {                                              /* ran aground: wreck it */
            if (g_disabled_disasters == NO) {
                do_sprite_crash(SPRITE_SHIP);
                destroy_tile_at(g_x_sprite[SPRITE_SHIP], g_y_sprite[SPRITE_SHIP]);
            } else {
                g_frame_sprite[SPRITE_SHIP] = 0;
                continue;
            }
        }
    }
}

/* A vehicle sprite crashes: turn it off, drop an explosion in its place, announce the
   wreck for its type, and play the blast. */
BOOL ship_can_turn(tile, dir, new_dir)
TILE_TYPE tile;
SPRITE_DIR8 dir;
SPRITE_DIR8 new_dir;
{
    SPRITE_DIR8 reverse = dir + DIR8_SE;             /* +4 = the opposite of an 8-way heading */
    if (reverse > DIR8_NW) reverse -= 8;         /* in place, not dir - DIR8_SE */
    if (new_dir != reverse) return NO;
    switch (tile) {                              /* a switch, not an || chain */
    case HPOWER: case VPOWER:
    case HRAIL:  case VRAIL:
        return YES;
    }
    return NO;
}

/* Spawn the monster (GodZilla) on a random water tile, heading in from the nearest
   corner toward the most-polluted spot. */
void do_monster_sprite()
{
    static short monster_dx[5] = {
    2, 2, -2, -2, 0
};
    static short monster_dy[5] = {
    -2, 2, 2, -2, 0
};
    static short monster_turn_dir_a[4] = {
    0, 1, 2, 3
};
    static short monster_turn_dir_b[4] = {
    1, 2, 3, 0
};
    static short monster_attract_frame_a[4] = {
    2, 5, 8, 11
};
    static short monster_attract_frame_b[4] = {
    11, 2, 5, 8
};

    register int group, sub, dir;

    if (g_mon7_count != 0) g_mon7_count--;

    group = (g_frame_sprite[SPRITE_MONSTER] - 1) / 3;
    if (group < 4) {                                 /* one of the four heading groups */
        sub = (g_frame_sprite[SPRITE_MONSTER] - 1) % 3;
        if (sub == 2) g_monster_turn_flag = 0;
        if (sub == 0) g_monster_turn_flag = 1;
        if (g_monster_turn_flag != 0) sub++; else sub--;

        get_sprite_dir(g_x_sprite[SPRITE_MONSTER], g_y_sprite[SPRITE_MONSTER],
                       g_mon2_x, g_mon3_y);          /* refresh g_dist_sprite */
        if (g_dist_sprite < 60) {
            if (g_mon4_flag == 0)
                ;                                    /* first arrival: turn for home below */
            else {
                g_frame_sprite[SPRITE_MONSTER] = 0;  /* back home: leave */
                return;
            }
            g_mon4_flag = 1;                         /* reached target: head home */
            g_mon2_x = g_mon5_x;
            g_mon3_y = g_mon6_y;
        }
        dir = get_sprite_dir(g_x_sprite[SPRITE_MONSTER], g_y_sprite[SPRITE_MONSTER],
                             g_mon2_x, g_mon3_y);
        dir = (dir - DIR8_N) >> 1;
        if (dir != group && sprite_rand(10) == 0) {  /* occasionally turn */
            sub = sprite_rand(1) != 0 ? monster_turn_dir_a[group] : monster_turn_dir_b[group];
            group = 4;
            if (g_mon7_count == 0) {
                play_sfx(SND_MONSTER);
                g_mon7_count = 100;
            }
        }
    } else {                                         /* frames 13..16: the "attract" lurch */
        group = 4;
        dir = g_frame_sprite[SPRITE_MONSTER];
        sub = (dir - 13) & 3;
        if (sprite_rand(3) == 0) {
            sub = sprite_rand(1) != 0 ? monster_attract_frame_a[sub] : monster_attract_frame_b[sub];
            group = (sub - 1) / 3;
            sub = (sub - 1) % 3;
        }
    }

    sub = 3 * group + sub + 1;
    if (sub > 0x10) sub = 0x10;
    g_frame_sprite[SPRITE_MONSTER] = sub;
    g_x_sprite[SPRITE_MONSTER] += monster_dx[group];
    g_y_sprite[SPRITE_MONSTER] += monster_dy[group];
    if (g_monster_count != 0) g_monster_count--;

    dir = get_tile_at_pixel(g_x_sprite[SPRITE_MONSTER], g_y_sprite[SPRITE_MONSTER]);
    if (dir == UNKNOWN)
        g_frame_sprite[SPRITE_MONSTER] = 0;
    else if (dir == RIVER && g_monster_count == 0)
        g_frame_sprite[SPRITE_MONSTER] = 0;

    if (sprit_colli_che(SPRITE_MONSTER, SPRITE_AIRPLANE))   do_sprite_crash(SPRITE_AIRPLANE);
    if (sprit_colli_che(SPRITE_MONSTER, SPRITE_HELICOPTER)) do_sprite_crash(SPRITE_HELICOPTER);
    if (sprit_colli_che(SPRITE_MONSTER, SPRITE_SHIP))       do_sprite_crash(SPRITE_SHIP);
    if (sprit_colli_che(SPRITE_MONSTER, SPRITE_TRAIN))      do_sprite_crash(SPRITE_TRAIN);
    destroy_tile_at(g_x_sprite[SPRITE_MONSTER], g_y_sprite[SPRITE_MONSTER] + 0x10);
}

/* Move the ship (DoShipSprite): sound the horn periodically, and every 10th cycle try
   to steer into an adjacent water/channel/bridge tile (never reversing), otherwise
   drift.  Leaving the water crashes it. */
uint do_train_sprite()
{
    static short train_probe_dx[4] = {
    0, 16, 0, -16
};
    static short train_probe_dy[4] = {
    -16, 0, 16, 0
};
    static short train_move_dx[5] = {
    0, 4, 0, -4, 0
};
    static short train_move_dy[5] = {
    -4, 0, 4, 0, 0
};
    static short train_frame_tab[5] = {
    1, 2, 1, 2, 5
};

    TILE_TYPE tile;
    register TRAIN_DIR d, start, dir;

    if (g_frame_sprite[SPRITE_TRAIN] == 3 || g_frame_sprite[SPRITE_TRAIN] == 4)
        g_frame_sprite[SPRITE_TRAIN] = train_frame_tab[g_train_dir];   /* clear a turn frame */
    g_x_sprite[SPRITE_TRAIN] += train_move_dx[g_train_dir];
    g_y_sprite[SPRITE_TRAIN] += train_move_dy[g_train_dir];

    if (!(g_cycle_sprite & 3)) {                             /* only every 4th cycle */
        start = sprite_rand(3);
        for (d = start; d < start + TRAIN_DIR_STOPPED; d++) {     /* try 4 directions from a random start */
            dir = d & TRAIN_DIR_WEST;                            /* & 3 */
            /* never reverse: skip the opposite of the current heading */
            if (g_train_dir != TRAIN_DIR_STOPPED &&
                dir == ((g_train_dir + TRAIN_DIR_SOUTH) & TRAIN_DIR_WEST))    /* (dir + 2) & 3 */
                continue;
            tile = get_tile_at_pixel(g_x_sprite[SPRITE_TRAIN] + train_probe_dx[dir],
                                     g_y_sprite[SPRITE_TRAIN] + train_probe_dy[dir]);
            if (is_rail_tile(tile) == NO)
                continue;
            if (g_train_dir != dir && g_train_dir != TRAIN_DIR_STOPPED)
                g_frame_sprite[SPRITE_TRAIN] = (g_train_dir + dir == 3) ? 3 : 4;  /* turning frame */
            else
                g_frame_sprite[SPRITE_TRAIN] = train_frame_tab[dir];   /* straight ahead */
            if (tile == HRAIL || tile == VRAIL)
                g_frame_sprite[SPRITE_TRAIN] = 5;   /* on plain track: use the tunnel/pass frame */
            g_train_dir = dir;
            return;
        }

        if (g_train_dir == TRAIN_DIR_STOPPED)
            g_frame_sprite[SPRITE_TRAIN] = 0;       /* no rail while stopped: despawn */
        else
            g_train_dir = TRAIN_DIR_STOPPED;
    }
}

/* Composite one sprite frame into the map offscreen, clipped to the visible view
   (masked blit when partly off-view, plain blit when fully inside).  Returns 1 if the
   sprite was drawn, 0 if it had no frame or fell entirely outside the view. */
void do_tornado_sprite()
{
    static short tornado_dx[9] = {
    2, 3, 2, 0, -2, -3, 0, 0, 0
};
    static short tornado_dy[9] = {
    -2, 0, 2, 3, 2, 0, 0, 0, 0
};

    register short r;                                /* the frame, then the step index */

    r = g_frame_sprite[SPRITE_TORNADO];
    if (r < 3) r++;
    else       r = 1;
    if (g_tornado_count != 0) g_tornado_count--;
    g_frame_sprite[SPRITE_TORNADO] = r;

    if (sprit_colli_che(SPRITE_TORNADO, SPRITE_AIRPLANE))   do_sprite_crash(SPRITE_AIRPLANE);
    if (sprit_colli_che(SPRITE_TORNADO, SPRITE_HELICOPTER)) do_sprite_crash(SPRITE_HELICOPTER);
    if (sprit_colli_che(SPRITE_TORNADO, SPRITE_SHIP))       do_sprite_crash(SPRITE_SHIP);
    if (sprit_colli_che(SPRITE_TORNADO, SPRITE_TRAIN))      do_sprite_crash(SPRITE_TRAIN);

    r = sprite_rand(5);
    g_x_sprite[SPRITE_TORNADO] += tornado_dx[r];
    g_y_sprite[SPRITE_TORNADO] += tornado_dy[r];
    if (is_sprite_off_map(SPRITE_TORNADO))
        g_frame_sprite[SPRITE_TORNADO] = 0;
    if (g_tornado_count == 0 && sprite_rand(500) == 0)
        g_frame_sprite[SPRITE_TORNADO] = 0;
    destroy_tile_at(g_x_sprite[SPRITE_TORNADO] - 0x1c, g_y_sprite[SPRITE_TORNADO] + 0x1c);
}

/* ---------------------------------------------------------- geometry / collision helpers */

/* True once a sprite has wandered off the map (the tile under it reads back as UNKNOWN). */
BOOL is_sprite_off_map(sprite)
SPRITE_TYPE sprite;
{
    return get_tile_at_pixel(g_x_sprite[sprite], g_y_sprite[sprite]) < 0 ? YES : NO;
}

void do_explosion()
{
    register short frame;

    if (!(g_cycle_sprite & 1)) {             /* the and sets the flags; no tst */
        if (g_frame_sprite[SPRITE_EXPLOSION] == 1) {
            play_sfx(SND_EXPLOSION);
            send_disaster_message(MSG_EXPLOSION, g_x_sprite[SPRITE_EXPLOSION] >> 4,
                                                 g_y_sprite[SPRITE_EXPLOSION] >> 4);
        }
        g_frame_sprite[SPRITE_EXPLOSION]++;
    }
    /* No x/y locals: the original re-reads the sprite position for every call. */
    frame = g_frame_sprite[SPRITE_EXPLOSION];
    if (frame > 5) {
        g_frame_sprite[SPRITE_EXPLOSION] = 0;
        explosion_at_make(g_x_sprite[SPRITE_EXPLOSION],
                          g_y_sprite[SPRITE_EXPLOSION]);
        explosion_at_make(g_x_sprite[SPRITE_EXPLOSION] - 0x10,
                          g_y_sprite[SPRITE_EXPLOSION] - 0x10);
        explosion_at_make(g_x_sprite[SPRITE_EXPLOSION] + 0x10,
                          g_y_sprite[SPRITE_EXPLOSION] - 0x10);
        explosion_at_make(g_x_sprite[SPRITE_EXPLOSION] - 0x10,
                          g_y_sprite[SPRITE_EXPLOSION] + 0x10);
        explosion_at_make(g_x_sprite[SPRITE_EXPLOSION] + 0x10,
                          g_y_sprite[SPRITE_EXPLOSION] + 0x10);
    }
}

void helic_upd()
{
    static short heli_dx[9] = {
    0, 0, 3, 5, 3, 0, -3, -5, -3
};
    static short heli_dy[9] = {
    0, -5, -3, 0, 3, 5, 3, 0, -3
};

    register short frame, target, tx, ty;

    if (g_hel3_cooldown != 0) g_hel3_cooldown--;
    if (g_heli_count != 0)    g_heli_count--;
    if (g_heli_count == 0) {                          /* out of fuel: aim for home */
        g_chopper_dest_x = g_hel2_x;
        g_dest_y_chopper = g_home_y_heli;
    }
    if (g_dist_sprite < 0x1e && g_heli_count == 0) {  /* arrived home: land */
        g_frame_sprite[SPRITE_HELICOPTER] = 0;
        return;
    }

    if (g_hel3_cooldown == 0) {               /* look at the traffic under the chopper */
        tx = g_x_sprite[SPRITE_HELICOPTER] >> 5;
        ty = g_y_sprite[SPRITE_HELICOPTER] >> 5;
        if (tx > 0x3b || tx < 0) tx = 0;
        if (ty > 0x31 || ty < 0) ty = 0;
        if (densi_ptrs_tra[tx][ty] > 0xa0) {
            send_disaster_message(MSG_HEAVY_TRAFFIC, tx * 2, ty * 2);
            g_hel3_cooldown = 400;
        }
    }
    frame = g_frame_sprite[SPRITE_HELICOPTER];
    if (!(g_cycle_sprite & 3)) {                      /* steer toward the destination */
        target = get_sprite_dir(g_x_sprite[SPRITE_HELICOPTER], g_y_sprite[SPRITE_HELICOPTER],
                                g_chopper_dest_x, g_dest_y_chopper);
        frame = turn_toward_dir(frame, target);
        g_frame_sprite[SPRITE_HELICOPTER] = frame;
    }
    g_x_sprite[SPRITE_HELICOPTER] += heli_dx[frame];
    g_y_sprite[SPRITE_HELICOPTER] += heli_dy[frame];
}

/* Gate on a ship reversing heading: a 180-degree turn is only allowed where the water runs
   under a straight power line or rail (a bridge crossing). */


/* Tiles a ship may sit on: open water plus water crossed by a bridge/power line/rail. */


/* 0x5fd78: the airplane's per-frame dx, twelve entries - frames 1..8 are the eight compass
   directions and 9..11 the climb-out.  Ghidra splits it in two (sprite_anim_tab_5fd78[3]
   plus a 9-entry tail it calls unused) because nothing references the tail's address:
   update_airplane indexes the WHOLE table from the base.  It pairs with plane_dy_tab
   below, which has the matching twelve. */
static short plane_dx_tab[12] = {
    0, 0, 6, 8, 6, 0, -6, -8, -6, 8, 8, 8
};

void update_airplane()
{
    static short plane_dy_tab[12] = {   /* 0x5fd90 */
    0, -8, -6, 0, 6, 8, 6, 0, -6, 0, 0, 0
};

    register short frame, target;

    frame = g_frame_sprite[SPRITE_AIRPLANE];
    if (g_cycle_sprite % 5 == 0) {
        if (frame > 8) {                             /* still climbing out: wind the frame down */
            frame--;
            if (frame < 9)
                frame = 3;
            g_frame_sprite[SPRITE_AIRPLANE] = frame;
        } else {                                     /* cruising: steer toward the destination */
            target = get_sprite_dir(g_x_sprite[SPRITE_AIRPLANE], g_y_sprite[SPRITE_AIRPLANE],
                                    g_plane_dest_x, g_pla2_y);
            frame = turn_toward_dir(frame, target);
            g_frame_sprite[SPRITE_AIRPLANE] = frame;
        }
    }
    if (g_dist_sprite < 0x32) {                      /* arrived: pick a fresh destination */
        g_plane_dest_x = sprite_rand(2200);
        g_pla2_y = sprite_rand(2000);
    }
    if (g_disabled_disasters == NO && sprit_colli_che(SPRITE_HELICOPTER, SPRITE_AIRPLANE)) {
        do_sprite_crash(SPRITE_AIRPLANE);
        g_frame_sprite[SPRITE_HELICOPTER] = 0;
    } else {
        g_x_sprite[SPRITE_AIRPLANE] += plane_dx_tab[frame];
        g_y_sprite[SPRITE_AIRPLANE] += plane_dy_tab[frame];
        if (is_sprite_off_map(SPRITE_AIRPLANE))
            g_frame_sprite[SPRITE_AIRPLANE] = 0;
    }
}

/* ------------------------------------------------------------------- spawn generators */

SPRITE_DIR8 get_sprite_dir(x1, y1, x2, y2)
int x1;
int y1;
int x2;
int y2;
{
    static SPRITE_DIR8 sprite_dir_to_frame[13] = { 0, 3, 2, 1, 3, 4, 5, 7, 6, 5, 7, 8, 1 };

    register int dx, dy;               /* become the absolute values in place */
    register int dir;

    dx = x2 - x1;
    dy = y2 - y1;

    /* base 12-way direction for the quadrant (refined by +/-1 below) */
    if (dx < 0) dir = (dy < 0) ? 11 : 8;
    else        dir = (dy < 0) ? 2  : 5;

    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    g_dist_sprite = dx + dy;

    if      (dx * 2 < dy) dir++;       /* mostly vertical: bias toward the N/S axis  */
    else if (dy * 2 < dy) dir--;       /* BUG in the original: dy compared to itself,
                                          so this "mostly horizontal" bias never fires */

    if (dir < 0 || dir > 12) dir = 0;
    return sprite_dir_to_frame[dir];
}

void do_sprite_crash(sprite)
SPRITE_TYPE sprite;
{
    int x;                                       /* -2 */
    int y;                                       /* -4 */

    g_frame_sprite[sprite] = 0;                  /* the stores come first */
    g_frame_sprite[SPRITE_EXPLOSION] = 2;
    g_x_sprite[SPRITE_EXPLOSION] = g_x_sprite[sprite];
    g_y_sprite[SPRITE_EXPLOSION] = g_y_sprite[sprite];
    x = g_x_sprite[sprite] >> 4;
    y = g_y_sprite[sprite] >> 4;

    if (sprite == SPRITE_AIRPLANE)   send_disaster_message(MSG_PLANE_CRASH, x, y);
    if (sprite == SPRITE_SHIP)       send_disaster_message(MSG_SHIPWRECK, x, y);
    if (sprite == SPRITE_TRAIN)      send_disaster_message(MSG_TRAIN_CRASH, x, y);
    if (sprite == SPRITE_HELICOPTER) send_disaster_message(MSG_HELICOPTER_CRASH, x, y);
    play_sfx(SND_EXPLOSION);
}

/* Launch an airplane across the airport at tile (x,y); it enters from whichever side keeps
   it on the map and flies toward the opposite edge. */
/* Manhattan distance between two points. */
int sprit_dist_get(x1, y1, x2, y2)
int x1;
int y1;
int x2;
int y2;
{
    /* No locals: the original folds each difference back onto the parameter. */
    x1 = (x1 > x2) ? x1 - x2 : x2 - x1;              /* one store per axis */
    y1 = (y1 > y2) ? y1 - y2 : y2 - y1;
    return x1 + y1;
}

/* ------------------------------------------------------------------- fire / explosion */

/* make_explosion (@0x34806) lives in disasters.c with the other make_* disaster spawners;
   it was duplicated here, so both copies became one symbol at link time and one body was
   dead.  explosion_at_make below (@0x417ec) is a genuinely different function. */

/* True when both sprites are active and within 30 pixels of one another. */
BOOL sprit_colli_che(a, b)
SPRITE_TYPE a;
SPRITE_TYPE b;
{
    /* Nested: the original branches both misses to one "return NO" at the end. */
    if (g_frame_sprite[a] != 0 && g_frame_sprite[b] != 0)
        return sprit_dist_get(g_x_sprite[a], g_y_sprite[a],
                               g_x_sprite[b], g_y_sprite[b]) < 30;
    return NO;                                       /* one of them isn't on screen */
}

/* Composite every active sprite into the map offscreen each frame, in back-to-front order
   (ship, train, explosion, monster, tornado, helicopter, airplane).  The helicopter's rotor
   sound depends on whether it was actually on screen. */
/* Turn one notch from dir toward target along the shorter rotation (wraps 1..8). */
SPRITE_DIR8 turn_toward_dir(dir, target_dir)
register SPRITE_DIR8 dir;                /* d3, stepped in place */
SPRITE_DIR8 target_dir;
{
    if (dir == target_dir)               /* the original returns early here */
        return dir;
    if (dir < target_dir) {
        if (target_dir - dir < 4) dir++;
        else                      dir--;
    } else {
        if (dir - target_dir < 4) dir--;
        else                      dir++;
    }
    if (dir > 8) dir = 1;
    if (dir < 1) dir = 8;
    return dir;
}

/* ----------------------------------------------- sprite movers (frameless C: no LINK frame) */

/* Explosion sprite: advance the animation every other cycle (announce + boom on the first
   frame); when it finishes, ignite fires at its centre and four diagonals. */
void destroy_tile_at(x, y)
uint x;
uint y;
{
    register TILE_TYPE type, raw;                /* d3, d4 */
    register uint tx, ty;                        /* d5, d6 */
    register TILE_TYPE *p;                       /* a3 */

    tx = x >> 4;
    ty = y >> 4;

    if (tx > 119 || ty > 99)
        return;
    p = &map_col_ptrs[tx][ty];
    raw = *p;
    type = raw & TILE_TYPEMASK;
    if (type < TREEBASE)                             /* water / edges: nothing to destroy */
        return;

    if (!(raw & TILE_BURNABLE)) {                    /* non-flammable */
        if (type >= HBRIDGE && type < 0x65)          /* a bridge/wire over water -> river */
            *p = RIVER;
    } else {                                         /* flammable */
        if (raw & TILE_ZONE) {
            fire_zone(tx, ty, raw);
            if (type > RZB) {                        /* big building: throw an explosion */
                g_frame_sprite[7] = 1;
                g_x_sprite[7] = x;
                g_y_sprite[7] = y;
            }
        }
        *p = is_transit_tile(type) ? RIVER : (TILE_BULLDOZABLE | TILE_ANIM | TINYEXP);
    }
}

/* Tornado: cycle its frames, count down its life, crash any aircraft/ship/train it touches,
   drift randomly, stomp a tile, and despawn off-map or when its time is up. */
/* Tiles a road/rail/wire crossing can pass through (rail, power, bridge+wire). */
BOOL is_transit_tile(tile)
TILE_TYPE tile;
{
    /* A switch: the original loads the tile once and runs a compare chain. */
    switch (tile) {
    case BRWH:  case BRWV:
    case HPOWER: case VPOWER:
    case HRAIL:  case VRAIL:
        return YES;
    }
    return NO;
}

/* Move the monster (GodZilla): step the 3-phase turn animation, home toward the pollution peak
   then back to its start, occasionally turn (or lurch into an "attract" frame with a roar),
   crash aircraft/ship/train, and stomp the tile under it.  Despawns off-map, or on water once
   its timer expires. */
/* Set the tile at pixel (x,y) on fire, if it is burnable or empty dirt and not a zone centre. */
void explosion_at_make(x, y)
int x;
int y;
{
    register short tx = x, ty = y;
    short type, raw;

    tx >>= 4;
    ty >>= 4;
    if (tx > 119 || ty > 99) return;
    if (tx < 0) return;
    if (ty < 0) return;
    raw = map_col_ptrs[tx][ty];
    type = raw & TILE_TYPEMASK;
    if (!(raw & TILE_BURNABLE) && type != DIRT) return;  /* only flammables and bare dirt catch */
    if (raw & TILE_ZONE) return;
    map_col_ptrs[tx][ty] = (FIRE | TILE_ANIM) + sim_rand(3);   /* one of 3 fire animation frames */
}

/* Fly the helicopter: report heavy traffic under it (throttled), steer toward its destination
   every 4th cycle, and head home / despawn when its fuel runs out near its base. */
/* True for rail tiles: the HRAIL..VRAILROAD group plus the two rail/power crossings. */
BOOL is_rail_tile(tile)
TILE_TYPE tile;
{
    if (tile >= HRAIL && tile < RESBASE) return YES;
    if (tile == RAILHPOWERV || tile == RAILVPOWERH) return YES;
    return NO;
}

/* Fly the airplane: bank toward its destination (or fold up the take-off frames), pick a new
   random destination when it arrives, crash into the helicopter, and despawn off-map. */
TILE_TYPE get_tile_at_pixel(x, y)
register unsigned int x;                        /* d3 */
register unsigned int y;                        /* d4 */
{
    x >>= 4;                                    /* shifted in place */
    y >>= 4;
    if (x > 119 || y > 99)
        return UNKNOWN;
    return map_col_ptrs[x][y] & TILE_TYPEMASK;
}

/* Try to launch the ship from a random map edge (1-in-3 chance per edge): scan that edge for an
   open channel tile and place the ship there heading inward. */
/* Spawn a train at tile (x,y) if the train slot is free and the city is big enough. */
void generate_train(x, y)
int x;
int y;
{
    if (g_frame_sprite[SPRITE_TRAIN] == 0 && total_pop_census > 20) {
        g_train_dir = TRAIN_DIR_STOPPED;
        g_x_sprite[SPRITE_TRAIN] = x * 0x10 + 6;
        g_y_sprite[SPRITE_TRAIN] = y * 0x10 + 6;
        g_frame_sprite[SPRITE_TRAIN] = 1;
    }
}

/* Spawn a tornado at a random spot if none is active. */
void make_tornado()
{
    /* Nested: the original keeps the return at the end. */
    if (g_frame_sprite[SPRITE_TORNADO] == 0) {
        g_x_sprite[SPRITE_TORNADO] = sprite_rand(1000) + 400;
        g_y_sprite[SPRITE_TORNADO] = sprite_rand(600) + 100;
        g_tornado_count = 200;
        g_frame_sprite[SPRITE_TORNADO] = 1;
        play_sfx(SND_TORNADO);
        set_disaster_message(MSG_TORNADO, g_x_sprite[SPRITE_TORNADO] >> 4, g_y_sprite[SPRITE_TORNADO] >> 4);
    }
}

/* Airplane crash disaster: if no plane is flying, drop an explosion at a random spot; otherwise
   crash the current plane. */
/* Launch a helicopter from the airport at tile (x,y) with a random first destination. */
void helicopter_generate(x, y)
int x;
int y;
{
    /* Nested, not an early return, so the guard shares the epilogue. */
    if (g_frame_sprite[SPRITE_HELICOPTER] == 0) {     /* none already flying */
        g_x_sprite[SPRITE_HELICOPTER] = x << 4;
        g_y_sprite[SPRITE_HELICOPTER] = y * 16 + 30;
        g_frame_sprite[SPRITE_HELICOPTER] = 5;
        g_chopper_dest_x = sprite_rand(1000);
        g_dest_y_chopper = sprite_rand(800);
        g_hel3_cooldown = 1;                          /* set, then cleared again below */
        g_heli_count = 1500;                          /* frames aloft before it heads home */
        g_hel2_x = x << 4;
        g_home_y_heli = y << 4;
        g_hel3_cooldown = 0;
    }
}

void airplane_generate(x, y)
int x;
int y;
{
    /* Nested, not an early return, so the guard shares the epilogue. */
    if (g_frame_sprite[SPRITE_AIRPLANE] == 0) {
        g_x_sprite[SPRITE_AIRPLANE] = x << 4;
        g_y_sprite[SPRITE_AIRPLANE] = y * 16 + 12;
        if (x > 100) {                               /* right of centre: start west of the pad, fly west */
            g_x_sprite[SPRITE_AIRPLANE] = x * 16 - 100;
            g_frame_sprite[SPRITE_AIRPLANE] = 7;     /* airplane frame heading W */
            g_plane_dest_x = g_x_sprite[SPRITE_AIRPLANE] - 200;
            g_pla2_y = g_y_sprite[SPRITE_AIRPLANE];
        } else {                                     /* left of centre: fly east */
            g_frame_sprite[SPRITE_AIRPLANE] = 11;    /* airplane frame heading E */
            g_plane_dest_x = g_x_sprite[SPRITE_AIRPLANE] + 200;
            g_pla2_y = g_y_sprite[SPRITE_AIRPLANE];
        }
    }
}

void spawn_monster()
{
    TILE_TYPE tile;
    register short x, y, i;

    if (g_frame_sprite[SPRITE_MONSTER] == 0)
        for (i = 0; i < 300; i++) {
            x = sim_rand(100) + 10;
            y = sim_rand(90) + 5;
            tile = map_col_ptrs[x][y];
            if (tile == RIVER || tile == (TILE_BULLDOZABLE | RIVER)) {  /* open water */
                g_x_sprite[SPRITE_MONSTER] = x << 4;
                g_y_sprite[SPRITE_MONSTER] = y << 4;
                g_monster_count = 1000;
                g_mon7_count = 0;
                g_mon2_x = g_max_pol_x << 4;             /* head for the pollution peak */
                g_mon3_y = g_max_pol_y << 4;
                g_mon5_x = g_x_sprite[SPRITE_MONSTER];   /* remember where it came ashore */
                g_mon6_y = g_y_sprite[SPRITE_MONSTER];
                g_mon4_flag = 0;

                /* initial heading frame by which quadrant it entered from */
                if (x > 60)
                    i = (y > 50) ? 10 : 7;
                else
                    i = (y > 50) ? 1 : 4;
                g_frame_sprite[SPRITE_MONSTER] = i;
                set_disaster_message(MSG_NOTICE_MONSTER, x, y);
                return;
            }
        }
}

void make_air_crash()
{
    if (g_frame_sprite[SPRITE_AIRPLANE] != 0) {
        do_sprite_crash(SPRITE_AIRPLANE);
    } else {
        g_x_sprite[SPRITE_EXPLOSION] = sprite_rand(1520) + 200;
        g_y_sprite[SPRITE_EXPLOSION] = sprite_rand(1200) + 200;
        g_frame_sprite[SPRITE_EXPLOSION] = 1;
        set_disaster_message(MSG_PLANE_CRASH, g_x_sprite[SPRITE_EXPLOSION] >> 4,
                                              g_y_sprite[SPRITE_EXPLOSION] >> 4);
    }
}

/* Advance every active sprite one animation step (unless the sim is paused).  Called from the
   background refresh task.  Frameless C - no LINK frame. */
void spawn_ship()
{
    register short i, j;
    register TILE_TYPE *p;

    if (sim_rand(3) == 0) {                              /* top edge -> heading south */
        for (i = 4, p = map_col_ptrs[4]; i < 118; i++, p += 100)
            if (*p == CHANNEL) {
                sprit_spa(i, 0, DIR8_S);
                return;
            }
    }
    if (sim_rand(3) == 0) {                              /* left edge -> heading east */
        for (j = 1, p = map_col_ptrs[0] + 1; j < 98; j++)
            if (*p++ == CHANNEL) {
                sprit_spa(0, j, DIR8_E);
                return;
            }
    }
    if (sim_rand(3) == 0) {                              /* bottom edge -> heading north */
        for (i = 4, p = map_col_ptrs[4] + 99; i < 118; i++, p += 100)
            if (*p == CHANNEL) {
                sprit_spa(i, 99, DIR8_N);
                return;
            }
    }
    if (sim_rand(3) == 0) {                              /* right edge -> heading west */
        for (j = 1, p = map_col_ptrs[119] + 1; j < 98; j++)
            if (*p++ == CHANNEL) {
                sprit_spa(119, j, DIR8_W);
                return;
            }
    }
}


/* Place the ship sprite at tile (x,y) heading `dir`  (spawn_ship calls this per map edge). */
void sprit_spa(x, y, dir)
int x;
int y;
short dir;
{
    g_x_sprite[SPRITE_SHIP] = x << 4;
    g_y_sprite[SPRITE_SHIP] = y << 4;
    g_frame_sprite[SPRITE_SHIP] = dir;
    g_new_dir_ship = dir;
    g_shi2_count = 0;
    g_avoid_dir_ship = 10;                           /* 10 = sentinel "none" (no reverse to avoid yet) */
    g_ship_count = 1;
}

void draw_all_sprites()
{
    register short f;

    f = g_frame_sprite[SPRITE_SHIP];
    if (f)
        draw_sprite(SPRITE_SHIP, f, g_x_sprite[SPRITE_SHIP], g_y_sprite[SPRITE_SHIP]);
    f = g_frame_sprite[SPRITE_TRAIN];
    if (f)
        draw_sprite(SPRITE_TRAIN, f, g_x_sprite[SPRITE_TRAIN], g_y_sprite[SPRITE_TRAIN]);
    f = g_frame_sprite[SPRITE_EXPLOSION];
    if (f)
        draw_sprite(SPRITE_EXPLOSION, f, g_x_sprite[SPRITE_EXPLOSION], g_y_sprite[SPRITE_EXPLOSION]);
    f = g_frame_sprite[SPRITE_MONSTER];
    if (f)
        draw_sprite(SPRITE_MONSTER, f, g_x_sprite[SPRITE_MONSTER], g_y_sprite[SPRITE_MONSTER]);
    f = g_frame_sprite[SPRITE_TORNADO];
    if (f)
        draw_sprite(SPRITE_TORNADO, f, g_x_sprite[SPRITE_TORNADO], g_y_sprite[SPRITE_TORNADO]);
    f = g_frame_sprite[SPRITE_HELICOPTER];
    if (f) {
        if (draw_sprite(SPRITE_HELICOPTER, f,
                        g_x_sprite[SPRITE_HELICOPTER], g_y_sprite[SPRITE_HELICOPTER]))
            play_helicopter_sound();                 /* on screen: near rotor sound */
        else
            sound2_helicopter_play();                /* off screen: distant rotor sound */
    }
    f = g_frame_sprite[SPRITE_AIRPLANE];
    if (f)
        draw_sprite(SPRITE_AIRPLANE, f, g_x_sprite[SPRITE_AIRPLANE], g_y_sprite[SPRITE_AIRPLANE]);
}

/* Stamp a minimap icon for every active sprite. */
void sprit_map_marke_dra()
{
    register short f;

    f = g_frame_sprite[SPRITE_SHIP];
    if (f)
        icon8_map_draw(g_minimap_bitmap, MAP_ICON_SHIP,
                       g_x_sprite[SPRITE_SHIP] >> 7, g_y_sprite[SPRITE_SHIP] >> 4);
    f = g_frame_sprite[SPRITE_TRAIN];
    if (f)
        icon8_map_draw(g_minimap_bitmap, MAP_ICON_TRAIN,
                       g_x_sprite[SPRITE_TRAIN] >> 7, g_y_sprite[SPRITE_TRAIN] >> 4);
    f = g_frame_sprite[SPRITE_EXPLOSION];
    if (f)
        icon8_map_draw(g_minimap_bitmap, MAP_ICON_EXPLOSION,
                       g_x_sprite[SPRITE_EXPLOSION] >> 7, g_y_sprite[SPRITE_EXPLOSION] >> 4);
    f = g_frame_sprite[SPRITE_MONSTER];
    if (f)
        icon8_map_draw(g_minimap_bitmap, MAP_ICON_MONSTER,
                       g_x_sprite[SPRITE_MONSTER] >> 7, g_y_sprite[SPRITE_MONSTER] >> 4);
    f = g_frame_sprite[SPRITE_TORNADO];
    if (f)
        icon8_map_draw(g_minimap_bitmap, MAP_ICON_TORNADO,
                       g_x_sprite[SPRITE_TORNADO] >> 7, g_y_sprite[SPRITE_TORNADO] >> 4);
    f = g_frame_sprite[SPRITE_HELICOPTER];
    if (f)
        icon8_map_draw(g_minimap_bitmap, MAP_ICON_HELICOPTER,
                       g_x_sprite[SPRITE_HELICOPTER] >> 7, g_y_sprite[SPRITE_HELICOPTER] >> 4);
    f = g_frame_sprite[SPRITE_AIRPLANE];
    if (f)
        icon8_map_draw(g_minimap_bitmap, MAP_ICON_AIRPLANE,
                       g_x_sprite[SPRITE_AIRPLANE] >> 7, g_y_sprite[SPRITE_AIRPLANE] >> 4);
}

/* Seed the RNG from the hardware random generator (twice, with a throwaway draw between). */
void random_init()
{
    g_sim_rng[1] = Random();
    sim_rand(10);
    g_sim_rng[1] = Random();
}

/* Post a disaster message at (x,y) only if none pending (coords clamped to the map). */
void send_disaster_message(msg, x, y)
MSG msg;
short x;
short y;
{
    if (x > 119) x = 119;
    if (y > 99)  y = 99;
    if (g_message == MSG_NONE) {
        g_message = msg;
        g_x_message = x;
        g_y_message = y;
    }
}

/* Force a disaster message at (x,y), replacing any pending one. */
void set_disaster_message(msg, x, y)
MSG msg;
short x;
short y;
{
    if (x > 0x77) x = 0x77;
    if (y > 99)   y = 99;
    g_message = msg;
    g_x_message = x;
    g_y_message = y;
}