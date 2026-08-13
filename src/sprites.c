/*
 * sprites.c - Sprite direction, spawning, drawing and train movement
 *             (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile: sprite direction, train/ship movement, the monster
 * spawn, vehicle crashes, the clipped sprite blitter, the spawn generators, the collision/
 * geometry helpers, the fire/explosion spawners, and the per-frame movers for every sprite
 * (monster/tornado/explosion/helicopter/airplane, spawn_ship, dist_to_sprite,
 * gen_airport_sprites, draw_sprite_map_markers).  The whole sprite subsystem is C - the movers
 * are frameless (register-variable locals, no LINK frame).  Directions use the SPRITE_DIR8
 * (8-way, 1..8) and TRAIN_DIR (4-way + stopped) enums; slots are indexed by SPRITE_TYPE.
 * Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* 8-way direction from (x1,y1) toward (x2,y2), mapped through sprite_dir_to_frame[].
   Also stores the Manhattan distance in g_sprite_dist. */
SPRITE_DIR8 get_sprite_dir(x1, y1, x2, y2)
int x1;
int y1;
int x2;
int y2;
{
    static SPRITE_DIR8 sprite_dir_to_frame[13] = { 0, 3, 2, 1, 3, 4, 5, 7, 6, 5, 7, 8, 1 };

    int dx = x2 - x1, dy = y2 - y1;
    int absX, absY, dir;

    /* base 12-way direction for the quadrant (refined by +/-1 below) */
    if (dx < 0) dir = (dy < 0) ? 11 : 8;
    else        dir = (dy < 0) ? 2  : 5;

    absX = (dx < 0) ? -dx : dx;
    absY = (dy < 0) ? -dy : dy;
    g_sprite_dist = absX + absY;

    if      (absX * 2 < absY) dir++;   /* mostly vertical: bias toward the N/S axis  */
    else if (absY * 2 < absY) dir--;   /* BUG in the original: absY compared to itself,
                                          so this "mostly horizontal" bias never fires */

    if (dir < 0 || dir > 12) dir = 0;
    return sprite_dir_to_frame[dir];
}

/* Turn one notch from dir toward target along the shorter rotation (wraps 1..8). */
SPRITE_DIR8 turn_toward_dir(dir, target_dir)
SPRITE_DIR8 dir;
SPRITE_DIR8 target_dir;
{
    if (dir != target_dir) {
        if (dir < target_dir)
            dir = (target_dir - dir < 4) ? dir + 1 : dir - 1;
        else
            dir = (dir - target_dir < 4) ? dir - 1 : dir + 1;
        if (dir > 8) dir = 1;
        if (dir < 1) dir = 8;
    }
    return dir;
}

/* Spawn a train at tile (x,y) if the train slot is free and the city is big enough. */
void generate_train(x, y)
int x;
int y;
{
    if (g_sprite_frame[SPRITE_TRAIN] == 0 && total_pop_census > 20) {
        g_train_dir = TRAIN_DIR_STOPPED;
        g_sprite_x[SPRITE_TRAIN] = x * 0x10 + 6;
        g_sprite_y[SPRITE_TRAIN] = y * 0x10 + 6;
        g_sprite_frame[SPRITE_TRAIN] = 1;
    }
}

/* Move the train along the rails.  Every 4th cycle it looks for a rail tile in a
   random order (never straight back), turning onto it; if none is found it stops,
   and despawns if it was already stopped. */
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

    uint result = g_sprite_cycle & 3;
    TRAIN_DIR start, d;

    if (g_sprite_frame[SPRITE_TRAIN] == 3 || g_sprite_frame[SPRITE_TRAIN] == 4)   /* clear a turn frame */
        g_sprite_frame[SPRITE_TRAIN] = train_frame_tab[g_train_dir];
    g_sprite_x[SPRITE_TRAIN] += train_move_dx[g_train_dir];
    g_sprite_y[SPRITE_TRAIN] += train_move_dy[g_train_dir];

    if ((g_sprite_cycle & 3) != 0)
        return result;

    start = sprite_rand(3);
    for (d = start; d < start + TRAIN_DIR_STOPPED; d++) {     /* try 4 directions from a random start */
        TRAIN_DIR dir = d & TRAIN_DIR_WEST;                  /* & 3 */
        TILE_TYPE tile;
        /* never reverse: skip the opposite of the current heading */
        if (g_train_dir != TRAIN_DIR_STOPPED &&
            dir == ((g_train_dir + TRAIN_DIR_SOUTH) & TRAIN_DIR_WEST))    /* (dir + 2) & 3 */
            continue;
        tile = get_tile_at_pixel(g_sprite_x[SPRITE_TRAIN] + train_probe_dx[dir],
                                 g_sprite_y[SPRITE_TRAIN] + train_probe_dy[dir]);
        if (!is_rail_tile(tile))
            continue;
        if (g_train_dir == dir || g_train_dir == TRAIN_DIR_STOPPED) {
            g_sprite_frame[SPRITE_TRAIN] = train_frame_tab[dir];  /* straight ahead */
            result = dir * 2;   /* original returns the byte offset here (return value is unused) */
        } else {
            result = (dir + g_train_dir == 3) ? 3 : 4;            /* turning frame */
            g_sprite_frame[SPRITE_TRAIN] = result;
        }
        g_train_dir = dir;
        if (tile == HRAIL || tile == VRAIL)
            g_sprite_frame[SPRITE_TRAIN] = 5;   /* on plain track: use the tunnel/pass frame */
        return result;
    }

    if (g_train_dir == TRAIN_DIR_STOPPED)
        g_sprite_frame[SPRITE_TRAIN] = 0;       /* no rail while stopped: despawn */
    else
        g_train_dir = TRAIN_DIR_STOPPED;
    return result;
}

/* A vehicle sprite crashes: turn it off, drop an explosion in its place, announce the
   wreck for its type, and play the blast. */
void do_sprite_crash(sprite)
SPRITE_TYPE sprite;
{
    int x = g_sprite_x[sprite] >> 4;
    int y = g_sprite_y[sprite] >> 4;

    g_sprite_frame[sprite] = 0;
    g_sprite_frame[SPRITE_EXPLOSION] = 2;
    g_sprite_x[SPRITE_EXPLOSION] = g_sprite_x[sprite];
    g_sprite_y[SPRITE_EXPLOSION] = g_sprite_y[sprite];

    if (sprite == SPRITE_AIRPLANE)   send_disaster_message(MSG_PLANE_CRASH, x, y);
    if (sprite == SPRITE_SHIP)       send_disaster_message(MSG_SHIPWRECK, x, y);
    if (sprite == SPRITE_TRAIN)      send_disaster_message(MSG_TRAIN_CRASH, x, y);
    if (sprite == SPRITE_HELICOPTER) send_disaster_message(MSG_HELICOPTER_CRASH, x, y);
    play_sfx(SND_EXPLOSION);
}

/* Spawn the monster (GodZilla) on a random water tile, heading in from the nearest
   corner toward the most-polluted spot. */
void spawn_monster()
{
    int i;

    if (g_sprite_frame[SPRITE_MONSTER] != 0)
        return;

    for (i = 0; i < 300; i++) {
        int x = sim_rand(100) + 10;
        int y = sim_rand(90) + 5;
        TILE_TYPE tile = map_col_ptrs[x][y];
        if (tile != RIVER && tile != (TILE_BULLDOZABLE | RIVER))   /* must be open water */
            continue;

        g_monster_home_x = x * 0x10;
        g_monster_home_y = y * 0x10;
        g_monster_count = 1000;
        g_monster_sound_count = 0;
        g_monster_dest_x = (short)(g_pollution_max_loc >> 16) << 4;   /* packed (x<<16)|y */
        g_monster_dest_y = (short)g_pollution_max_loc << 4;
        g_monster_home_flag = 0;

        /* initial heading frame by which quadrant it entered from */
        if (x < 0x3d)      g_sprite_frame[SPRITE_MONSTER] = (y < 0x33) ? 4 : 1;
        else               g_sprite_frame[SPRITE_MONSTER] = (y < 0x33) ? 7 : 10;
        g_sprite_x[SPRITE_MONSTER] = g_monster_home_x;
        g_sprite_y[SPRITE_MONSTER] = g_monster_home_y;
        set_disaster_message(MSG_NOTICE_MONSTER, x, y);
        return;
    }
}

/* Move the ship (DoShipSprite): sound the horn periodically, and every 10th cycle try
   to steer into an adjacent water/channel/bridge tile (never reversing), otherwise
   drift.  Leaving the water crashes it. */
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

    TILE_TYPE tile;
    int i;

    if (g_ship_sound_count == 0) { play_sfx(SND_SHIP_HORN); g_ship_sound_count = 400; }
    else                         g_ship_sound_count--;

    if (g_ship_count == 0) {
        uint start = sprite_rand(7), k;
        g_ship_count = 9;
        if (g_sprite_frame[SPRITE_SHIP] != g_ship_new_dir) {          /* still turning */
            g_sprite_frame[SPRITE_SHIP] = turn_toward_dir(g_sprite_frame[SPRITE_SHIP], g_ship_new_dir);
            return;
        }
        for (k = start; k < start + 8; k++) {                        /* try 8 dirs from a random start */
            uint d = k & 7;
            SPRITE_DIR8 dir = d + DIR8_N;
            int nx, ny;
            if (dir == g_ship_avoid_dir) continue;                   /* don't turn back */
            nx = ship_dir_dx[dir] + (g_sprite_x[SPRITE_SHIP] >> 4);
            ny = ship_dir_dy[dir] + (g_sprite_y[SPRITE_SHIP] >> 4);
            if (in_map_bounds(nx, ny) == NO) continue;
            tile = map_col_ptrs[nx][ny] & TILE_TYPEMASK;
            if (tile == CHANNEL || tile == BRWH || tile == BRWV ||
                ship_can_turn(tile, g_ship_avoid_dir, dir) != NO) {
                g_ship_new_dir = dir;
                g_sprite_frame[SPRITE_SHIP] = turn_toward_dir(g_sprite_frame[SPRITE_SHIP], dir);
                g_ship_avoid_dir = d + DIR8_S;                        /* forbid the reverse next time */
                if (g_ship_avoid_dir > DIR8_NW) g_ship_avoid_dir = d - DIR8_E;
                break;
            }
        }
        if (k == start + 8) {                                        /* boxed in: pick a random heading */
            g_ship_avoid_dir = DIR8_NW | DIR8_NE;                     /* 10 = avoid nothing */
            g_ship_new_dir = sprite_rand(7) + DIR8_N;
        }
    } else {
        g_ship_count--;
        if (g_sprite_frame[SPRITE_SHIP] == g_ship_new_dir) {         /* drift straight ahead */
            g_sprite_x[SPRITE_SHIP] += ship_move_dx[g_sprite_frame[SPRITE_SHIP]];
            g_sprite_y[SPRITE_SHIP] += ship_move_dy[g_sprite_frame[SPRITE_SHIP]];
        }
    }

    tile = get_tile_at_pixel(g_sprite_x[SPRITE_SHIP], g_sprite_y[SPRITE_SHIP]);
    if (tile == UNKNOWN) { g_sprite_frame[SPRITE_SHIP] = 0; return; }   /* off-map: vanish */
    for (i = 0; i < 8; i++)
        if (tile == ship_valid_tiles[i]) return;                    /* still on navigable water */

    if (g_disasters_disabled == NO) {                               /* ran aground: wreck it */
        do_sprite_crash(SPRITE_SHIP);
        destroy_tile_at(g_sprite_x[SPRITE_SHIP], g_sprite_y[SPRITE_SHIP]);
    } else {
        g_sprite_frame[SPRITE_SHIP] = 0;
    }
}

/* Composite one sprite frame into the map offscreen, clipped to the visible view
   (masked blit when partly off-view, plain blit when fully inside).  Returns 1 if the
   sprite was drawn, 0 if it had no frame or fell entirely outside the view. */
BOOL draw_sprite(type, frame, x, y)
SPRITE_TYPE type;
short frame;
short x;
short y;
{
    static void * g_sprite_table[9] = { (void *)8, (void*)sprite_train_frames, (void*)sprite_helicopter_frames, (void*)sprite_airplane_frames, (void*)sprite_ship_frames, (void*)sprite_monster_frames, (void*)sprite_tornado_frames, (void*)sprite_explosion_frames, 0 };

    SPRITE_FRAME **frames, *src;
    GRECT spr, orig, view;

    if (frame <= 0) return NO;
    if (type == SPRITE_TRAIN && frame == 5) return NO;    /* train tunnel frame is not drawn */

    frames = (SPRITE_FRAME **)g_sprite_table[type];
    src = frames[frame];

    spr.g_x = (x >> 1) - (src->w >> 1);
    spr.g_y = (y >> 1) - (src->h >> 1);
    spr.g_w = src->w;
    spr.g_h = src->h;
    view.g_x = g_map_cursor << 3;                        /* map-view origin (x in tiles) */
    view.g_y = g_map_view_y << 3;
    view.g_w = g_map_view_w << 3;
    view.g_h = g_map_view_h << 3;
    orig = spr;

    if (rc_intersect(&view, &spr) == NO) return NO;       /* off-view: nothing to draw */
    if (rect_equal(&orig, &spr) == NO) {                 /* partly clipped: masked blit */
        spr.g_x  -= view.g_x;  spr.g_y  -= view.g_y;
        orig.g_x -= view.g_x;  orig.g_y -= view.g_y;
        blit_offscreen_masked(src, (short *)&spr, &orig);
    } else {                                             /* fully visible: plain blit */
        spr.g_x -= view.g_x;
        spr.g_y -= view.g_y;
        blit_offscreen(src, (ushort *)&spr);
    }
    return YES;
}

/* ---------------------------------------------------------- geometry / collision helpers */

/* Manhattan distance between two points. */
int get_sprite_dist(x1, y1, x2, y2)
int x1;
int y1;
int x2;
int y2;
{
    int dx = (x2 < x1) ? x1 - x2 : x2 - x1;
    int dy = (y2 < y1) ? y1 - y2 : y2 - y1;
    return dx + dy;
}

/* True when both sprites are active and within 30 pixels of one another. */
BOOL check_sprite_collision(a, b)
SPRITE_TYPE a;
SPRITE_TYPE b;
{
    if (g_sprite_frame[a] == 0 || g_sprite_frame[b] == 0)
        return NO;                                   /* one of them isn't on screen */
    return get_sprite_dist(g_sprite_x[a], g_sprite_y[a],
                           g_sprite_x[b], g_sprite_y[b]) < 30 ? YES : NO;
}

/* True once a sprite has wandered off the map (the tile under it reads back as UNKNOWN). */
BOOL is_sprite_off_map(sprite)
SPRITE_TYPE sprite;
{
    return get_tile_at_pixel(g_sprite_x[sprite], g_sprite_y[sprite]) == UNKNOWN ? YES : NO;
}

/* Gate on a ship reversing heading: a 180-degree turn is only allowed where the water runs
   under a straight power line or rail (a bridge crossing). */
BOOL ship_can_turn(tile, dir, new_dir)
TILE_TYPE tile;
SPRITE_DIR8 dir;
SPRITE_DIR8 new_dir;
{
    SPRITE_DIR8 reverse = dir + DIR8_SE;             /* +4 = the opposite of an 8-way heading */
    if (reverse > DIR8_NW) reverse = dir - DIR8_SE;
    if (new_dir != reverse) return NO;
    return (tile == HPOWER || tile == VPOWER || tile == HRAIL || tile == VRAIL) ? YES : NO;
}

/* ------------------------------------------------------------------- spawn generators */

/* Place the ship sprite at tile (x,y) heading `dir`  (spawn_ship calls this per map edge). */
void spawn_sprite(x, y, dir)
int x;
int y;
short dir;
{
    g_sprite_x[SPRITE_SHIP] = x << 4;
    g_sprite_y[SPRITE_SHIP] = y << 4;
    g_sprite_frame[SPRITE_SHIP] = dir;
    g_ship_new_dir = dir;
    g_ship_sound_count = 0;
    g_ship_avoid_dir = 10;                           /* 10 = sentinel "none" (no reverse to avoid yet) */
    g_ship_count = 1;
}

/* Launch a helicopter from the airport at tile (x,y) with a random first destination. */
void generate_helicopter(x, y)
int x;
int y;
{
    if (g_sprite_frame[SPRITE_HELICOPTER] != 0) return;   /* one already flying */
    g_sprite_x[SPRITE_HELICOPTER] = x << 4;
    g_sprite_y[SPRITE_HELICOPTER] = y * 16 + 30;
    g_sprite_frame[SPRITE_HELICOPTER] = 5;
    g_chopper_dest_x = sprite_rand(1000);
    g_chopper_dest_y = sprite_rand(800);
    g_heli_count = 1500;                             /* frames aloft before it heads home */
    g_heli_dest_x = x << 4;
    g_heli_home_y = y << 4;
    g_heli_traffic_cooldown = 0;
}

/* Launch an airplane across the airport at tile (x,y); it enters from whichever side keeps
   it on the map and flies toward the opposite edge. */
void generate_airplane(x, y)
int x;
int y;
{
    if (g_sprite_frame[SPRITE_AIRPLANE] != 0) return;
    g_sprite_x[SPRITE_AIRPLANE] = x << 4;
    g_plane_dest_y = y * 16 + 12;
    g_sprite_y[SPRITE_AIRPLANE] = g_plane_dest_y;
    if (x < 101) {                                   /* left of centre: fly east */
        g_sprite_frame[SPRITE_AIRPLANE] = 11;        /* airplane frame heading E */
        g_plane_dest_x = g_sprite_x[SPRITE_AIRPLANE] + 200;
    } else {                                         /* right of centre: start west of the pad, fly west */
        g_sprite_x[SPRITE_AIRPLANE] = x * 16 - 100;
        g_sprite_frame[SPRITE_AIRPLANE] = 7;         /* airplane frame heading W */
        g_plane_dest_x = x * 16 - 300;
    }
}

/* ------------------------------------------------------------------- fire / explosion */

/* Spawn the explosion sprite near tile (x,y) (jittered), yielding until the slot frees up. */
void make_explosion(x, y)
int x;
int y;
{
    for (;;) {
        if (g_sprite_frame[SPRITE_EXPLOSION] == 0) {
            int ex = sim_rand(15) + x - 7;               /* jitter +-7 tiles horizontally */
            int ey = sim_rand(10) + y - 5;               /* jitter -5..+4 tiles vertically */
            if (ex >= 0 && ex < 120 && ey >= 0 && ey < 100) {
                g_sprite_frame[SPRITE_EXPLOSION] = 1;
                g_sprite_x[SPRITE_EXPLOSION] = ex << 4;
                g_sprite_y[SPRITE_EXPLOSION] = ey << 4;
            }
            return;
        }
        if (sim_reinit_request != SIM_NONE) return;  /* abandon if the sim is resetting */
        task_yield(1);                               /* wait a frame for the slot to free */
    }
}

/* Set the tile at pixel (x,y) on fire, if it is burnable or empty dirt and not a zone centre. */
void make_explosion_at(x, y)
int x;
int y;
{
    int tx = x >> 4, ty = y >> 4;
    TILE_TYPE *t;

    if (tx < 0 || tx >= 120 || ty < 0 || ty >= 100) return;
    t = &map_col_ptrs[tx][ty];
    if (((*t & TILE_BURNABLE) || (*t & TILE_TYPEMASK) == DIRT) && !(*t & TILE_ZONE))
        *t = (FIRE | TILE_ANIM) + sim_rand(3);           /* one of 3 fire animation frames */
}

/* Composite every active sprite into the map offscreen each frame, in back-to-front order
   (ship, train, explosion, monster, tornado, helicopter, airplane).  The helicopter's rotor
   sound depends on whether it was actually on screen. */
void draw_all_sprites()
{
    if (g_sprite_frame[SPRITE_SHIP])
        draw_sprite(SPRITE_SHIP, g_sprite_frame[SPRITE_SHIP], g_sprite_x[SPRITE_SHIP], g_sprite_y[SPRITE_SHIP]);
    if (g_sprite_frame[SPRITE_TRAIN])
        draw_sprite(SPRITE_TRAIN, g_sprite_frame[SPRITE_TRAIN], g_sprite_x[SPRITE_TRAIN], g_sprite_y[SPRITE_TRAIN]);
    if (g_sprite_frame[SPRITE_EXPLOSION])
        draw_sprite(SPRITE_EXPLOSION, g_sprite_frame[SPRITE_EXPLOSION], g_sprite_x[SPRITE_EXPLOSION], g_sprite_y[SPRITE_EXPLOSION]);
    if (g_sprite_frame[SPRITE_MONSTER])
        draw_sprite(SPRITE_MONSTER, g_sprite_frame[SPRITE_MONSTER], g_sprite_x[SPRITE_MONSTER], g_sprite_y[SPRITE_MONSTER]);
    if (g_sprite_frame[SPRITE_TORNADO])
        draw_sprite(SPRITE_TORNADO, g_sprite_frame[SPRITE_TORNADO], g_sprite_x[SPRITE_TORNADO], g_sprite_y[SPRITE_TORNADO]);
    if (g_sprite_frame[SPRITE_HELICOPTER]) {
        if (draw_sprite(SPRITE_HELICOPTER, g_sprite_frame[SPRITE_HELICOPTER],
                        g_sprite_x[SPRITE_HELICOPTER], g_sprite_y[SPRITE_HELICOPTER]))
            play_helicopter_sound();                 /* on screen: near rotor sound */
        else
            play_helicopter_sound2();                /* off screen: distant rotor sound */
    }
    if (g_sprite_frame[SPRITE_AIRPLANE])
        draw_sprite(SPRITE_AIRPLANE, g_sprite_frame[SPRITE_AIRPLANE], g_sprite_x[SPRITE_AIRPLANE], g_sprite_y[SPRITE_AIRPLANE]);
}

/* ----------------------------------------------- sprite movers (frameless C: no LINK frame) */

/* Explosion sprite: advance the animation every other cycle (announce + boom on the first
   frame); when it finishes, ignite fires at its centre and four diagonals. */
void do_explosion()
{
    if ((g_sprite_cycle & 1) == 0) {
        if (g_sprite_frame[SPRITE_EXPLOSION] == 1) {
            play_sfx(SND_EXPLOSION);
            send_disaster_message(MSG_EXPLOSION, g_sprite_x[SPRITE_EXPLOSION] >> 4,
                                                 g_sprite_y[SPRITE_EXPLOSION] >> 4);
        }
        g_sprite_frame[SPRITE_EXPLOSION]++;
    }
    if (g_sprite_frame[SPRITE_EXPLOSION] > 5) {
        int x = g_sprite_x[SPRITE_EXPLOSION], y = g_sprite_y[SPRITE_EXPLOSION];
        g_sprite_frame[SPRITE_EXPLOSION] = 0;
        make_explosion_at(x, y);
        make_explosion_at(x - 0x10, y - 0x10);
        make_explosion_at(x + 0x10, y - 0x10);
        make_explosion_at(x - 0x10, y + 0x10);
        make_explosion_at(x + 0x10, y + 0x10);
    }
}

/* Tornado: cycle its frames, count down its life, crash any aircraft/ship/train it touches,
   drift randomly, stomp a tile, and despawn off-map or when its time is up. */
void do_tornado_sprite()
{
    static short tornado_dx[9] = {
    2, 3, 2, 0, -2, -3, 0, 0, 0
};
    static short tornado_dy[9] = {
    -2, 0, 2, 3, 2, 0, 0, 0, 0
};

    short r;

    if (g_sprite_frame[SPRITE_TORNADO] < 3) g_sprite_frame[SPRITE_TORNADO]++;
    else                                    g_sprite_frame[SPRITE_TORNADO] = 1;
    if (g_tornado_count != 0) g_tornado_count--;

    if (check_sprite_collision(SPRITE_TORNADO, SPRITE_AIRPLANE))   do_sprite_crash(SPRITE_AIRPLANE);
    if (check_sprite_collision(SPRITE_TORNADO, SPRITE_HELICOPTER)) do_sprite_crash(SPRITE_HELICOPTER);
    if (check_sprite_collision(SPRITE_TORNADO, SPRITE_SHIP))       do_sprite_crash(SPRITE_SHIP);
    if (check_sprite_collision(SPRITE_TORNADO, SPRITE_TRAIN))      do_sprite_crash(SPRITE_TRAIN);

    r = sprite_rand(5);
    g_sprite_x[SPRITE_TORNADO] += tornado_dx[r];
    g_sprite_y[SPRITE_TORNADO] += tornado_dy[r];
    if (is_sprite_off_map(SPRITE_TORNADO))
        g_sprite_frame[SPRITE_TORNADO] = 0;
    if (g_tornado_count == 0 && sprite_rand(500) == 0)
        g_sprite_frame[SPRITE_TORNADO] = 0;
    destroy_tile_at(g_sprite_x[SPRITE_TORNADO] - 0x1c, g_sprite_y[SPRITE_TORNADO] + 0x1c);
}

/* Move the monster (GodZilla): step the 3-phase turn animation, home toward the pollution peak
   then back to its start, occasionally turn (or lurch into an "attract" frame with a roar),
   crash aircraft/ship/train, and stomp the tile under it.  Despawns off-map, or on water once
   its timer expires. */
void do_monster_sprite()
{
    static BOOL g_monster_turn_flag;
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

    int  group;
    uint sub;
    SPRITE_DIR8 dir;

    if (g_monster_sound_count != 0) g_monster_sound_count--;

    group = (g_sprite_frame[SPRITE_MONSTER] - 1) / 3;
    if (group < 4) {                                 /* one of the four heading groups */
        int phase = (g_sprite_frame[SPRITE_MONSTER] - 1) % 3;
        if (phase == 2) g_monster_turn_flag = 0;
        if (phase == 0) g_monster_turn_flag = 1;
        sub = g_monster_turn_flag ? phase + 1 : phase - 1;

        get_sprite_dir(g_sprite_x[SPRITE_MONSTER], g_sprite_y[SPRITE_MONSTER],
                       g_monster_dest_x, g_monster_dest_y);         /* refresh g_sprite_dist */
        if (g_sprite_dist < 60) {
            if (g_monster_home_flag != 0) {          /* back home: leave */
                g_sprite_frame[SPRITE_MONSTER] = 0;
                return;
            }
            g_monster_home_flag = 1;                 /* reached target: head home */
            g_monster_dest_x = g_monster_home_x;
            g_monster_dest_y = g_monster_home_y;
        }
        dir = get_sprite_dir(g_sprite_x[SPRITE_MONSTER], g_sprite_y[SPRITE_MONSTER],
                             g_monster_dest_x, g_monster_dest_y);
        if (((dir - DIR8_N) >> 1) != group && sprite_rand(10) == 0) {     /* occasionally turn */
            sub = sprite_rand(1) ? monster_turn_dir_a[group] : monster_turn_dir_b[group];
            group = 4;
            if (g_monster_sound_count == 0) {
                play_sfx(SND_MONSTER);
                g_monster_sound_count = 100;
            }
        }
    } else {                                         /* frames 13..16: the "attract" lurch */
        group = 4;
        sub = (g_sprite_frame[SPRITE_MONSTER] - 13) & 3;
        if (sprite_rand(3) == 0) {
            int f = sprite_rand(1) ? monster_attract_frame_a[sub] : monster_attract_frame_b[sub];
            group = (f - 1) / 3;
            sub = (f - 1) % 3;
        }
    }

    g_sprite_frame[SPRITE_MONSTER] = sub + group * 3 + 1;
    if (g_sprite_frame[SPRITE_MONSTER] > 0x10) g_sprite_frame[SPRITE_MONSTER] = 0x10;
    g_sprite_x[SPRITE_MONSTER] += monster_dx[group];
    g_sprite_y[SPRITE_MONSTER] += monster_dy[group];
    if (g_monster_count != 0) g_monster_count--;

    {
        TILE_TYPE tile = get_tile_at_pixel(g_sprite_x[SPRITE_MONSTER], g_sprite_y[SPRITE_MONSTER]);
        if (tile == UNKNOWN)
            g_sprite_frame[SPRITE_MONSTER] = 0;
        else if (tile == RIVER && g_monster_count == 0)
            g_sprite_frame[SPRITE_MONSTER] = 0;
    }
    if (check_sprite_collision(SPRITE_MONSTER, SPRITE_AIRPLANE))   do_sprite_crash(SPRITE_AIRPLANE);
    if (check_sprite_collision(SPRITE_MONSTER, SPRITE_HELICOPTER)) do_sprite_crash(SPRITE_HELICOPTER);
    if (check_sprite_collision(SPRITE_MONSTER, SPRITE_SHIP))       do_sprite_crash(SPRITE_SHIP);
    if (check_sprite_collision(SPRITE_MONSTER, SPRITE_TRAIN))      do_sprite_crash(SPRITE_TRAIN);
    destroy_tile_at(g_sprite_x[SPRITE_MONSTER], g_sprite_y[SPRITE_MONSTER] + 0x10);
}

/* Fly the helicopter: report heavy traffic under it (throttled), steer toward its destination
   every 4th cycle, and head home / despawn when its fuel runs out near its base. */
void update_helicopter()
{
    static short heli_dx[9] = {
    0, 0, 3, 5, 3, 0, -3, -5, -3
};
    static short heli_dy[9] = {
    0, -5, -3, 0, 3, 5, 3, 0, -3
};

    SPRITE_DIR8 target;

    if (g_heli_traffic_cooldown != 0) g_heli_traffic_cooldown--;
    if (g_heli_count != 0)            g_heli_count--;
    if (g_heli_count == 0) {                          /* out of fuel: aim for home */
        g_chopper_dest_x = g_heli_dest_x;
        g_chopper_dest_y = g_heli_home_y;
    }
    if (g_sprite_dist < 0x1e && g_heli_count == 0) {  /* arrived home: land */
        g_sprite_frame[SPRITE_HELICOPTER] = 0;
        return;
    }

    if (g_heli_traffic_cooldown == 0) {               /* look at the traffic under the chopper */
        int tx = g_sprite_x[SPRITE_HELICOPTER] >> 5;
        int ty = g_sprite_y[SPRITE_HELICOPTER] >> 5;
        if (tx > 0x3b || tx < 0) tx = 0;
        if (ty > 0x31 || ty < 0) ty = 0;
        if (traffic_density_ptrs[tx][ty] > 0xa0) {
            send_disaster_message(MSG_HEAVY_TRAFFIC, tx * 2, ty * 2);
            g_heli_traffic_cooldown = 400;
        }
    }
    if ((g_sprite_cycle & 3) == 0) {                  /* steer toward the destination */
        target = get_sprite_dir(g_sprite_x[SPRITE_HELICOPTER], g_sprite_y[SPRITE_HELICOPTER],
                                g_chopper_dest_x, g_chopper_dest_y);
        g_sprite_frame[SPRITE_HELICOPTER] = turn_toward_dir(g_sprite_frame[SPRITE_HELICOPTER], target);
    }
    g_sprite_x[SPRITE_HELICOPTER] += heli_dx[g_sprite_frame[SPRITE_HELICOPTER]];
    g_sprite_y[SPRITE_HELICOPTER] += heli_dy[g_sprite_frame[SPRITE_HELICOPTER]];
}

/* Fly the airplane: bank toward its destination (or fold up the take-off frames), pick a new
   random destination when it arrives, crash into the helicopter, and despawn off-map. */
void update_airplane()
{
    static short sprite_anim_tab_5fd78[3] = {
    0, 0, 6
};
    static short plane_dx_tab[12] = {
    0, -8, -6, 0, 6, 8, 6, 0, -6, 0, 0, 0
};

    short frame = g_sprite_frame[SPRITE_AIRPLANE];

    if (g_sprite_cycle % 5 == 0) {
        if (g_sprite_frame[SPRITE_AIRPLANE] < 9) {   /* cruising: steer toward the destination */
            SPRITE_DIR8 target = get_sprite_dir(g_sprite_x[SPRITE_AIRPLANE], g_sprite_y[SPRITE_AIRPLANE],
                                                g_plane_dest_x, g_plane_dest_y);
            g_sprite_frame[SPRITE_AIRPLANE] = turn_toward_dir(frame, target);
        } else {                                     /* still climbing out: wind the frame down */
            if (--g_sprite_frame[SPRITE_AIRPLANE] < 9)
                g_sprite_frame[SPRITE_AIRPLANE] = 3;
        }
    }
    frame = g_sprite_frame[SPRITE_AIRPLANE];
    if (g_sprite_dist < 0x32) {                       /* arrived: pick a fresh destination */
        g_plane_dest_x = sprite_rand(2200);
        g_plane_dest_y = sprite_rand(2000);
    }
    if (g_disasters_disabled == NO && check_sprite_collision(SPRITE_HELICOPTER, SPRITE_AIRPLANE)) {
        do_sprite_crash(SPRITE_AIRPLANE);
        g_sprite_frame[SPRITE_HELICOPTER] = 0;
    } else {
        g_sprite_x[SPRITE_AIRPLANE] += sprite_anim_tab_5fd78[frame];   /* dx table */
        g_sprite_y[SPRITE_AIRPLANE] += plane_dx_tab[frame];            /* dy table */
        if (is_sprite_off_map(SPRITE_AIRPLANE))
            g_sprite_frame[SPRITE_AIRPLANE] = 0;
    }
}

/* Try to launch the ship from a random map edge (1-in-3 chance per edge): scan that edge for an
   open channel tile and place the ship there heading inward. */
void spawn_ship()
{
    int i;

    if (sim_rand(3) == 0)                                /* top edge -> heading south */
        for (i = 4; i < 0x76; i++)
            if (map_col_ptrs[i][0] == CHANNEL) { spawn_sprite(i, 0, DIR8_S); return; }
    if (sim_rand(3) == 0)                                /* left edge -> heading east */
        for (i = 1; i < 0x62; i++)
            if (map_col_ptrs[0][i] == CHANNEL) { spawn_sprite(0, i, DIR8_E); return; }
    if (sim_rand(3) == 0)                                /* bottom edge -> heading north */
        for (i = 4; i < 0x76; i++)
            if (map_col_ptrs[i][99] == CHANNEL) { spawn_sprite(i, 99, DIR8_N); return; }
    if (sim_rand(3) == 0)                                /* right edge -> heading west */
        for (i = 1; i < 0x62; i++)
            if (map_col_ptrs[0x77][i] == CHANNEL) { spawn_sprite(0x77, i, DIR8_W); return; }
}

/* Spawn a tornado at a random spot if none is active. */
void make_tornado()
{
    if (g_sprite_frame[SPRITE_TORNADO] != 0)
        return;
    g_sprite_x[SPRITE_TORNADO] = sprite_rand(1000) + 400;
    g_sprite_y[SPRITE_TORNADO] = sprite_rand(600) + 100;
    g_tornado_count = 200;
    g_sprite_frame[SPRITE_TORNADO] = 1;
    play_sfx(SND_TORNADO);
    set_disaster_message(MSG_TORNADO, g_sprite_x[SPRITE_TORNADO] >> 4, g_sprite_y[SPRITE_TORNADO] >> 4);
}

/* Airplane crash disaster: if no plane is flying, drop an explosion at a random spot; otherwise
   crash the current plane. */
void make_air_crash()
{
    if (g_sprite_frame[SPRITE_AIRPLANE] == 0) {
        g_sprite_x[SPRITE_EXPLOSION] = sprite_rand(1520) + 200;
        g_sprite_y[SPRITE_EXPLOSION] = sprite_rand(1200) + 200;
        g_sprite_frame[SPRITE_EXPLOSION] = 1;
        set_disaster_message(MSG_PLANE_CRASH, g_sprite_x[SPRITE_EXPLOSION] >> 4,
                                              g_sprite_y[SPRITE_EXPLOSION] >> 4);
    } else {
        do_sprite_crash(SPRITE_AIRPLANE);
    }
}

/* Manhattan distance (in pixels) from the current scan tile to the ship sprite. */
int dist_to_sprite()
{
    int dx = (sim_x * 16 < g_sprite_x[SPRITE_SHIP]) ? g_sprite_x[SPRITE_SHIP] - sim_x * 16
                                                    : sim_x * 16 - g_sprite_x[SPRITE_SHIP];
    int dy = (sim_y * 16 < g_sprite_y[SPRITE_SHIP]) ? g_sprite_y[SPRITE_SHIP] - sim_y * 16
                                                    : sim_y * 16 - g_sprite_y[SPRITE_SHIP];
    return dx + dy;
}

/* Airport per-tick: occasionally launch an airplane (1-in-5), else occasionally a helicopter. */
void gen_airport_sprites()
{
    if (sim_rand(5) == 0)
        generate_airplane(sim_x, sim_y);
    else if (sim_rand(6) == 0)
        generate_helicopter(sim_x, sim_y);
}

/* Stamp a minimap icon for every active sprite. */
void draw_sprite_map_markers()
{
    if (g_sprite_frame[SPRITE_SHIP])
        draw_map_icon8(g_minimap_bitmap, MAP_ICON_SHIP, g_sprite_x[SPRITE_SHIP] >> 7, g_sprite_y[SPRITE_SHIP] >> 4);
    if (g_sprite_frame[SPRITE_TRAIN])
        draw_map_icon8(g_minimap_bitmap, MAP_ICON_TRAIN, g_sprite_x[SPRITE_TRAIN] >> 7, g_sprite_y[SPRITE_TRAIN] >> 4);
    if (g_sprite_frame[SPRITE_EXPLOSION])
        draw_map_icon8(g_minimap_bitmap, MAP_ICON_EXPLOSION, g_sprite_x[SPRITE_EXPLOSION] >> 7, g_sprite_y[SPRITE_EXPLOSION] >> 4);
    if (g_sprite_frame[SPRITE_MONSTER])
        draw_map_icon8(g_minimap_bitmap, MAP_ICON_MONSTER, g_sprite_x[SPRITE_MONSTER] >> 7, g_sprite_y[SPRITE_MONSTER] >> 4);
    if (g_sprite_frame[SPRITE_TORNADO])
        draw_map_icon8(g_minimap_bitmap, MAP_ICON_TORNADO, g_sprite_x[SPRITE_TORNADO] >> 7, g_sprite_y[SPRITE_TORNADO] >> 4);
    if (g_sprite_frame[SPRITE_HELICOPTER])
        draw_map_icon8(g_minimap_bitmap, MAP_ICON_HELICOPTER, g_sprite_x[SPRITE_HELICOPTER] >> 7, g_sprite_y[SPRITE_HELICOPTER] >> 4);
    if (g_sprite_frame[SPRITE_AIRPLANE])
        draw_map_icon8(g_minimap_bitmap, MAP_ICON_AIRPLANE, g_sprite_x[SPRITE_AIRPLANE] >> 7, g_sprite_y[SPRITE_AIRPLANE] >> 4);
}

/* Advance every active sprite one animation step (unless the sim is paused).  Called from the
   background refresh task.  Frameless C - no LINK frame. */
void move_objects()
{

    if (g_sim_speed == SIM_SPEED_PAUSE)
        return;
    g_sprite_cycle = g_sprite_rng[6] = g_sprite_cycle + 1;   /* also seeds the sprite RNG (sprite_rand) */
    if (g_sprite_frame[SPRITE_TRAIN])      do_train_sprite();
    if (g_sprite_frame[SPRITE_HELICOPTER]) update_helicopter();
    if (g_sprite_frame[SPRITE_AIRPLANE])   update_airplane();
    if (g_sprite_frame[SPRITE_SHIP])       do_ship_sprite();
    if (g_sprite_frame[SPRITE_MONSTER])    do_monster_sprite();
    if (g_sprite_frame[SPRITE_TORNADO])    do_tornado_sprite();
    if (g_sprite_frame[SPRITE_EXPLOSION])  do_explosion();
}
