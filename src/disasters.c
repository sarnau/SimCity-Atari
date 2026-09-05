/*
 * disasters.c - Disaster handlers  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile: the disaster manager (do_disasters), earthquake,
 * the explosion-sprite spawn, nuclear-meltdown effects, the fire/flood triggers, and the
 * scenario disaster scheduler.  Tile values use the TILE_TYPE enum throughout.
 * Sozobon C: int = 16-bit.
 *
 * The lower-level per-tick handlers (do_rad_tile, do_fire, do_flood, make_meltdown - the
 * plant-finding scanner, distinct from do_meltdown which applies the blast) are also here:
 * they are frameless C (register-variable locals, so Sozobon emits no LINK frame).
 */
#include "../include/simcity.h"


/* The commons this object owns, in the order the shipped binary allocates them.
   Sozobon LD gives a common its address where it is FIRST MENTIONED, and a module
   emits its own commons ahead of every symbol it references - so a definition here,
   in address order, is what puts this run where the original has it.  In data_bss.c
   (the last object) they would have been ordered by whoever referenced them first. */
DISASTER_REQ disaster_request;
short g_quake_key_count;
short g_flood_timer;
BOOL g_disabled_disasters;
PROTECT_STATE failed_flag_protect;
BOOL g_earthquake_shake;
short g_x_city_center;
short g_x_message;
short g_cit2_y;
short g_y_message;
short g_x_sprite[9];
short g_y_sprite[9];
short g_chopper_dest_x;
short g_dest_y_chopper;
short g_gen_x;
short g_gen_y;
BOOL g_dirty_city;
short g_sim_reset_flag;
MSG g_message;
byte * pop_density_ptrs[60];
byte * pollution_ptrs[60];
byte * land_value_ptrs[60];
byte * crime_ptrs[60];
byte * g_terrain_ptrs[30];
short g_polmap_view[15][13];
short g_fir2_view[15][13];
short g_com_rate_map[15][13];

/* Tile "words" the disasters stamp into the map: type + animation/bulldoze flags. */
#define FIRE_TILE(r)   (TILE_ANIM | FIRE  | (r))         /* animated fire         */
#define RUBBLE_TILE(r) (TILE_BULLDOZABLE | RUBBLE | (r)) /* collapsed rubble      */
/* RADIATION_TILE moved to simcity.h (used by disasters.c and render.c). */
#define FLOOD_TILE     (TILE_ANIM | FLOOD)               /* flood water           */

/* Earthquake (MakeEarthquake): shake the screen and damage 300..1000 random tiles;
   vulnerable ones catch fire (every 4th) or collapse to rubble. */

/* Spawn the explosion sprite at a random offset near tile (x,y); waits for the slot to free,
   yielding to the sim, and aborts on a load/new-city request.  (Lives here, with the other
   make_* disaster spawners, because the original sits in that cluster at 0x34806 -
   explosion_at_make @0x417ec is a DIFFERENT function and stays in sprites.c.) */
void do_disasters()
{
    static short disaster_chance_table[3] = {
    480, 240, 60
};

    register short req;                              /* then the difficulty level */

    if (g_quake_key_count >= 4) {
        make_earthquake();
        g_quake_key_count = 0;
    }
    if (g_flood_timer != 0)
        g_flood_timer--;
    if (g_event_disaster != SCENARIO_NONE)
        do_scenario_disaster();

    if (g_disabled_disasters != NO) {
        if (failed_flag_protect == PROTECT_FAILED)
            ;                                        /* the crack punish runs anyway */
        else {
            disaster_request = 0;                    /* disasters off */
            return;
        }
    }

    req = disaster_request;
    if (req != 0) {                                  /* service the explicit request bits */
        if (req & DISASTER_FIRE)       start_fire();
        if (req & DISASTER_FLOOD)      make_flood();
        if (req & DISASTER_AIR_CRASH)  make_air_crash();
        if (req & DISASTER_TORNADO)    make_tornado();
        if (req & DISASTER_EARTHQUAKE) make_earthquake();
        if (req & DISASTER_MONSTER)    spawn_monster();
        disaster_request = 0;
        return;
    }

    req = g_game_level;                              /* no request: roll the dice */
    if (req > GAME_LEVEL_HARD)
        req = GAME_LEVEL_EASY;
    if (sim_rand(disaster_chance_table[req]) != 0 && failed_flag_protect != PROTECT_FAILED)
        return;

    switch (sim_rand(63) >> 3) {                     /* 0..7 */
    case 0: case 1:
        make_fire();
        break;
    case 2: case 3:
        make_flood();
        break;
    case 4: case 7:
        if (g_pol3_average > 0x50)
            spawn_monster();
        break;
    case 5:
        make_tornado();
        break;
    case 6:
        make_earthquake();
        break;
    }
}

/* Nuclear-meltdown blast at (x,y): explosion sprite, a 4x4 fire core, and 200 fallout
   tiles scattered over the surrounding 40x30 area (non-zone burnable/empty land only). */
void do_scenario_disaster()
{
    short x, y;

    switch (g_event_disaster) {
    case SCENARIO_DULLSVILLE:                            /* no scripted disaster */
        break;
    case SCENARIO_SAN_FRANCISCO:
        if (g_disaster_wait == 1) make_earthquake();
        break;
    case SCENARIO_HAMBURG:                               /* firestorm: four explosions */
        x = sim_rand(100) + 10;
        y = sim_rand(90) + 5;
        if (!(sim_reinit_request & (SIM_LOADCITY | SIM_NEWCITY))) make_explosion(x, y);
        if (!(sim_reinit_request & (SIM_LOADCITY | SIM_NEWCITY))) make_explosion(x, y);
        if (!(sim_reinit_request & (SIM_LOADCITY | SIM_NEWCITY))) make_explosion(x, y);
        if (!(sim_reinit_request & (SIM_LOADCITY | SIM_NEWCITY))) make_explosion(x, y);
        break;
    case SCENARIO_BERN:                                  /* no scripted disaster */
        break;
    case SCENARIO_TOKYO:
        if (g_disaster_wait == 1) spawn_monster();
        break;
    case SCENARIO_DETROIT:                               /* no scripted disaster */
        break;
    case SCENARIO_BOSTON:
        if (g_disaster_wait == 1) make_meltdown();       /* the plant-finding scanner (asm) */
        break;
    case SCENARIO_RIO:
        if (g_disaster_wait % 24 == 0) make_flood();
        break;
    }
    if (g_disaster_wait != 0)
        g_disaster_wait--;
    else
        g_event_disaster = SCENARIO_NONE;
}

/* Trigger a flood (MakeFlood): find a random river-edge tile, then flood the first
   adjacent bare/developed tile - which starts g_flood_timer for do_flood to spread. */
void make_meltdown()
{
    register TILE_TYPE *p = map_col_ptrs[0];                   /* sim_map is contiguous, column-major */
    register int x, y;

    for (x = 0; x < 119; x++)
        for (y = 0; y < 99; y++)
            if ((*p++ & TILE_TYPEMASK) == NUCLEAR) {   /* the step is in the
                                                          dereference: (a3)+ */
                do_meltdown(x, y);
                return;
            }
}

/* Fire the loaded scenario's scripted disaster when its countdown elapses, then tick the
   countdown down (clearing the scenario when it reaches 0). */
void make_earthquake()
{
    register short x;                                /* d3 */
    register short y;                                /* d4 */
    register short i;                                /* d5 */
    register TILE_TYPE *p;                           /* a3 */
    short count;                                     /* -2, the one frame word */

    g_earthquake_shake = 1;
    send_message(MSG_EARTHQUAKE);
    g_x_message = g_x_city_center;
    g_y_message = g_cit2_y;

    count = sim_rand(700) + 300;
    for (i = 0; i < count; i++) {
        x = sim_rand(119);
        y = sim_rand(99);
        p = &map_col_ptrs[x][y];
        if (is_vulnerable_tile(*p)) {
            *p = (i & 3) ? RUBBLE_TILE(sim_rand(3))          /* collapse */
                         : FIRE_TILE(sim_rand(7));           /* 1-in-4: catch fire */
        }
    }
    send_message(MSG_EARTHQUAKE);
}

/* ---- disaster tile handlers (frameless C: register-variable locals, no LINK frame) ---- */

void make_explosion(x, y)
register short x;                                    /* d3 - jittered in place */
register short y;                                    /* d4 */
{
    for (;;) {
        if (g_frame_sprite[SPRITE_EXPLOSION] != 0) {     /* slot busy: wait a frame */
            if (sim_reinit_request != SIM_NONE) return;  /* abandon if the sim is resetting */
            task_yield(1L);
        } else {
            x = x - 7 + sim_rand(15);                    /* jitter +-7 tiles horizontally */
            y = y - 5 + sim_rand(10);                    /* jitter -5..+4 tiles vertically */
            if (x >= 0 && x <= 119 && y >= 0 && y <= 99) {
                g_frame_sprite[SPRITE_EXPLOSION] = 1;
                g_x_sprite[SPRITE_EXPLOSION] = x << 4;
                g_y_sprite[SPRITE_EXPLOSION] = y << 4;
            }
            return;
        }
    }
}

/* Trigger a meltdown at the first nuclear plant found.  Faithful to the original, this is a
   flat walk over sim_map with the inner loop stopping at y<99, so the pointer drifts one tile
   per column relative to the reported (x,y). */
/* Random-disaster fire: up to 20 tries to find a populated building tile and set it ablaze. */
void make_fire()
{
    register short x;                                /* d3 */
    register short y;                                /* d4 */
    register TILE_TYPE tile;                         /* d5 - loaded once, masked after */
    register short tries;                            /* d6 */
    register TILE_TYPE *t;                           /* a3 */

    for (tries = 0; tries < 20; tries++) {
        x = sim_rand(119);
        y = sim_rand(99);
        t = &map_col_ptrs[x][y];
        tile = *t;
        if (!(tile & TILE_ZONE)) {
            tile = tile & TILE_TYPEMASK;
            if (tile > HOUSE && tile < LASTZONE) {
                *t = (FIRE | TILE_ANIM) + sim_rand(7);
                play_sfx(SND_FIRE);
                messa_at_sen(MSG_FIRE, x, y);
                return;
            }
        }
    }
}

/* Fire tile behaviour: each of the 4 neighbours has a 1-in-8 chance to catch - burnable tiles
   ignite, and a burning zone building takes damage (large ones throw an explosion sprite).
   The fire itself burns out to rubble at a rate that rises with local fire coverage. */
/* Requested fire: up to 40 tries to ignite any burnable tile (trees or buildings). */
void start_fire()
{
    register short tries;                            /* d3 */
    register short x;                                /* d4 */
    register short y;                                /* d5 */
    register TILE_TYPE tile;                         /* d6 - loaded once, masked after */
    register TILE_TYPE *t;                           /* a3 */

    for (tries = 0; tries < 40; tries++) {
        x = sim_rand(119);
        y = sim_rand(99);
        t = &map_col_ptrs[x][y];
        tile = *t;
        if (!(tile & TILE_ZONE) && (tile & TILE_BURNABLE)) {
            tile = tile & TILE_TYPEMASK;
            if (tile > TREEBASE && tile < LASTZONE) {
                *t = (FIRE | TILE_ANIM) + sim_rand(7);
                play_sfx(SND_FIRE);
                messa_at_sen(MSG_FIRE, x, y);
                return;
            }
        }
    }
}

/* Flood tile behaviour: once the flood timer expires a flood tile has a 1-in-8 chance to dry
   back to dirt; while it runs, the flood spreads (1-in-8 per neighbour) into burnable/empty/
   woods-rubble tiles, washing out any zone building it reaches. */
/* True if a tile can be damaged by a disaster (a developed, non-zone-centre tile). */
BOOL is_vulnerable_tile(tile)
TILE_TYPE tile;
{
    register TILE_TYPE t = tile & TILE_TYPEMASK;
    if (t < RESBASE)      return NO;          /* below the zone range        */
    if (t > LASTZONE)     return NO;          /* above the damageable range  */
    if (tile & TILE_ZONE) return NO;          /* zone-centre tiles are spared */
    return YES;
}

/* Per-tick disaster manager: honour the earthquake key-combo, age the flood timer, run any
   scenario disaster, then either service an explicit disaster_request bitmask or (when
   disasters are enabled) roll a random disaster scaled by difficulty. */
void make_flood()
{
    static short flood_seed_dx[4] = {
    0, 1, 0, -1
};
    static short flood_seed_dy[4] = {
    -1, 0, 1, 0
};

    short sx, sy;
    register short x, y, tile, i, tries;
    register TILE_TYPE *t;
    register short *sdx, *sdy;

    sdx = flood_seed_dx;
    sdy = flood_seed_dy;
    play_sfx(SND_FLOOD);
    for (tries = 0; tries < 300; tries++) {
        if ((tries & 0x1f) == 0x1f) task_yield(0L);
        sx = sim_rand(119);
        sy = sim_rand(99);
        tile = map_col_ptrs[sx][sy] & TILE_TYPEMASK;
        if (tile > CHANNEL && tile < TREEBASE)      /* must be a water edge */
            for (i = 0; i < 4; i++) {
                x = sx + sdx[i];
                y = sy + sdy[i];
                if (in_map_bounds(x, y) != NO) {
                    t = &map_col_ptrs[x][y];
                    tile = *t;
                    if (tile == DIRT ||
                        ((tile & TILE_BULLDOZABLE) && (tile & TILE_BURNABLE))) {
                        *t = FLOOD_TILE;
                        g_flood_timer = 30;
                        play_sfx(SND_FLOOD);
                        messa_at_sen(MSG_FLOOD, x, y);
                        return;
                    }
                }
            }
    }
}

void do_flood()
{
    static short flood_spread_dx[4] = {
    0, 1, 0, -1
};
    static short flood_spread_dy[4] = {
    -1, 0, 1, 0
};

    register short i, tile, x, y, type;
    register TILE_TYPE *t;

    if (g_flood_timer != 0) {
        g_flood_timer--;
        for (i = 0; i < 4; i++)
            if (!(mix_rand_sim() & 7)) {
                x = sim_x + flood_spread_dx[i];
                y = sim_y + flood_spread_dy[i];
                if (in_map_bounds(x, y) != NO) {
                    t = &map_col_ptrs[x][y];
                    tile = *t;
                    type = tile & TILE_TYPEMASK;
                    if ((tile & TILE_BURNABLE) || tile == DIRT ||
                        (type >= PARK4 + 1 && type < FLOOD)) {
                        if (tile & TILE_ZONE)
                            fire_zone(x, y, tile);
                        *t = sim_rand(3) | (FLOOD | TILE_ANIM);
                    }
                }
            }
    } else if (!(mix_rand_sim() & 7))
        map_col_ptrs[sim_x][sim_y] = DIRT;           /* the water recedes */
}
