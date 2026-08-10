/*
 * sprites.c - Sprite direction, spawning, drawing and train movement
 *             (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile.  Directions use the SPRITE_DIR8 (8-way,
 * 1..8) and TRAIN_DIR (4-way + stopped) enums; sprite slots are indexed by
 * SPRITE_TYPE.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* 8-way direction from (x1,y1) toward (x2,y2), mapped through sprite_dir_to_frame[].
   Also stores the Manhattan distance in g_sprite_dist. */
SPRITE_DIR8 get_sprite_dir(int x1, int y1, int x2, int y2)
{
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
SPRITE_DIR8 turn_toward_dir(SPRITE_DIR8 dir, SPRITE_DIR8 target_dir)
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
void generate_train(int x, int y)
{
    if (g_sprite_frame[SPRITE_TRAIN] == 0 && total_pop_census > 20) {
        g_train_dir = TRAIN_DIR_STOPPED;
        g_sprite_x[SPRITE_TRAIN] = x * 0x10 + 6;
        g_sprite_y[SPRITE_TRAIN] = y * 0x10 + 6;
        g_sprite_frame[SPRITE_TRAIN] = 1;
    }
}

/* Composite every active sprite into the map offscreen, back-to-front. */
void draw_all_sprites(void)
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
        short onscreen = draw_sprite(SPRITE_HELICOPTER, g_sprite_frame[SPRITE_HELICOPTER],
                                     g_sprite_x[SPRITE_HELICOPTER], g_sprite_y[SPRITE_HELICOPTER]);
        if (onscreen == 0) play_helicopter_sound2();   /* two rotor-beat variants */
        else               play_helicopter_sound();
    }
    if (g_sprite_frame[SPRITE_AIRPLANE])
        draw_sprite(SPRITE_AIRPLANE, g_sprite_frame[SPRITE_AIRPLANE], g_sprite_x[SPRITE_AIRPLANE], g_sprite_y[SPRITE_AIRPLANE]);
}

/* Move the train along the rails.  Every 4th cycle it looks for a rail tile in a
   random order (never straight back), turning onto it; if none is found it stops,
   and despawns if it was already stopped. */
uint do_train_sprite(void)
{
    uint result = g_sprite_cycle & 3;
    TRAIN_DIR start, d;

    if (g_sprite_frame[SPRITE_TRAIN] == 3 || g_sprite_frame[SPRITE_TRAIN] == 4)   /* clear a turn frame */
        g_sprite_frame[SPRITE_TRAIN] = train_frame_tab[g_train_dir];
    g_sprite_x[SPRITE_TRAIN] += train_move_dx[g_train_dir];
    g_sprite_y[SPRITE_TRAIN] += train_move_dy[g_train_dir];

    if ((g_sprite_cycle & 3) != 0)
        return result;

    start = Rand2(3);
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
