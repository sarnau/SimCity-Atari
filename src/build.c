/*
 * build.c - Tool / construction subsystem  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  do_tool is
 * the central build handler: it maps the click to a tile, reads the current tool's
 * TOOL_STRUCT descriptor, checks bounds/terrain/funds, auto-bulldozes, stamps the tile(s)
 * and charges the cost.  Result codes are MSG_* values (1 = placed, 0 = out of bounds,
 * 0x21 insufficient funds, 0x22 must-bulldoze, 0x2c can't-build-on-water).
 *
 * Tile values use the TILE_TYPE enum.  Sozobon C: int = 16-bit.
 * (set_road_traffic_tile / get_power_bit are asm; the plop helpers live in zone_build.c.)
 */
#include "../include/simcity.h"




/* BUILD's own .bss, 0x72f28..0x72f30 - where the drag started, in map and in view cells. */
static short g_tool_map_x;	/* 0x00072f28 */
static short g_map_y_tool;	/* 0x00072f2a */
static short g_too2_x;	/* 0x00072f2c */
static short g_too3_y;	/* 0x00072f2e */

short abs(x) short x; { return x < 0 ? -x : x; }

/* Tiles the auto-bulldozer is allowed to build over. */
BOOL is_auto_bulldozable(tile)
register TILE_TYPE tile;                 /* d3 */
{
    /* One shared "return YES": the original branches all three arms to it. */
    if ((tile >= FIRSTRIVEDGE && tile <= LASTRUBBLE) ||       /* river edges .. rubble  */
        (tile >= LHPOWER      && tile <= RAILHPOWERV - 1) ||  /* power-line crossings   */
        (tile >= TINYEXP + 1  && tile <= TINYEXP + 9))        /* tiny-explosion debris  */
        return YES;
    return NO;
}

MSG do_tool(rect)
GRECT *rect;
{
    register TOOL_STRUCT *ti = &tool_table[g_tool];
    uint   base;
    int    bulldoze_cost = 0;
    long   cost;
    int    water, size;
    ushort flags, noanim;
    register int vx, vy, x, y;
    register TILE_TYPE type;
    register TILE_TYPE *tile, *p;

    base   = ti->base_tile;
    cost   = ti->cost;
    size   = ti->size;
    water  = ti->water_base_tile;                     /* nonzero = can build over water */
    flags  = ti->flags;
    noanim = flags & 0xf7ff;                          /* flags without the animation bit */
    flags &= TILE_ANIM;

    vx = (rect->g_x - g_win0_clip_rect.g_x) >> 3;     /* view (tile) coords */
    vy = (rect->g_y - g_win0_clip_rect.g_y) >> 3;
    g_too2_x = vx - 1;
    if (g_too2_x < 0) g_too2_x = 0;
    g_too3_y = vy - 1;
    if (g_too3_y < 0) g_too3_y = 0;
    x = g_map_cursor + vx;                            /* map coords */
    y = g_map_view_y + vy;
    g_tool_map_x = x - 1;
    if (g_tool_map_x < 0) g_tool_map_x = 0;
    g_map_y_tool = y - 1;
    if (g_map_y_tool < 0) g_map_y_tool = 0;

    if (vx < 0 || vy < 0 || vx + size > g_map_view_w || vy + size > g_map_view_h) return 0;
    if (x < 0 || x + size > 0x78 || y < 0 || y + size > 100) return 0;

    tile = &map_col_ptrs[x][y];
    type = *tile & TILE_TYPEMASK;

    switch (g_tool) {
    case TOOL_BULLDOZER:
        do_bulldoze(x, y);
        break;

    case TOOL_ROAD: case TOOL_POWER: case TOOL_RAIL:
        vx = connect_tile(x, y, tile, g_tool);        /* vx reused for the result */
        if (vx == 0) break;
        if (vx == MSG_INSUFFICIENT_FUNDS)
            updat4_title(WIN_MAPS);
        return vx;

    case TOOL_PARK:
        if (type == FOUNTAIN) break;                  /* already parkland */
        if (type >= 40 && type <= 42) break;
        base = sim_rand(4);
        noanim = 0;
        if (base == 4) base = (TILE_ANIM | TILE_BURNABLE | TILE_BULLDOZABLE) | FOUNTAIN;
        else           base += (TILE_BURNABLE | TILE_BULLDOZABLE) | PARK2;
        /* fall through into the build path */

    default:
        for (vx = 0; vx < size; vx++, tile += 100) {  /* check the footprint is buildable */
            for (vy = 0, p = tile; vy < size; vy++) {
                type = *p++ & TILE_TYPEMASK;
                if (type >= RIVER && type <= CHANNEL) {   /* water */
                    if (water != 0)
                        ;
                    else
                        return MSG_CANT_BUILD_WATER;
                    base = ti->water_base_tile;
                    cost = ti->water_cost;
                } else {                              /* land */
                    if (g_auto_bulldoze != NO) {
                        if (type == DIRT) continue;
                        if (water != 0 && type == RIVER && type == RIVER_EDGE && type == CHANNEL)
                            continue;                 /* (original bug: && for ||) */
                        if (is_auto_bulldozable(type) != 0) bulldoze_cost++;
                        else return MSG_NEED_BULLDOZE;
                    } else {
                        if (type != DIRT) return MSG_NEED_BULLDOZE;
                    }
                }
            }
        }

        if (g_total_funds - cost - bulldoze_cost < 0) return MSG_INSUFFICIENT_FUNDS;
        g_total_funds -= (long)bulldoze_cost + cost;

        tile = &map_col_ptrs[x][y];                   /* stamp the footprint */
        for (vy = 0; vy < size; vy++, tile++) {
            for (vx = 0, p = tile; vx < size; vx++, p += 100) {
                if (vx == 1) {
                    if (vy == 1)      *p = base | noanim | (TILE_ZONE | TILE_BULLDOZABLE);
                    else if (vy == 2) *p = base | noanim | flags;
                    else              *p = base | noanim;
                } else
                    *p = base | noanim;
                base++;
            }
        }
        zone_borders_connect(x, y, size);
        break;
    }

    updat4_title(WIN_MAPS);
    return 1;
}

/* Bulldoze the tile at (x,y): network tiles route through connect_tile; a zone/building
   is rubbled over its whole footprint (and bulldozing a hospital invites a tornado). */
void dialog_interact(btn_mask)
short btn_mask;
{
    register GRECT *clip  = &g_win0_clip_rect;
    register GRECT *vrect = &g_vie2_rect;
    register short ev;
    short snap_y, snap_x, lock_y, lock_x;
    short evbuf[8];
    short drag, result;
    GRECT area;

    drag = 0;
    lock_y = 0;
    lock_x = 0;
    snap_x = g_ev_mouse_x & 0xfff8;                  /* mouse snapped to the tile grid */
    snap_y = g_mouse_y_ev & 0xfff8;

    for (;;) {
        result = do_tool(vrect, drag);
        if (result == 1) {                           /* 1 = tile(s) placed */
            if (g_tool != TOOL_BULLDOZER) {
                if (g_tool < TOOL_PARK)
                    play_sfx(SND_BUILD);             /* road/wire/rail */
                else
                    play_sfx(SND_BUILD_ZONE);        /* zones/buildings */
            } else
                play_bulldoze_sound();
            erase_map_view_box();

            area.g_h = (vrect->g_w >> 3) + 2;        /* redraw the affected tiles */
            area.g_w = area.g_h;
            area.g_x = g_tool_map_x;
            area.g_y = g_map_y_tool;
            if (rc_intersect(&g_mvrect, &area)) {    /* the map-view rect */
                draw_map_tile(&area.g_x, g_too2_x, g_too3_y);
                draw_all_sprites();
                area.g_x = vrect->g_x - 8;
                area.g_y = vrect->g_y - 8;
                area.g_w = (vrect->g_w + 0x1f) & 0xfff0;
                area.g_h = vrect->g_h + 0x10;
                if (rc_intersect(&g_window_table[0].work, &area))
                    objc_draw(main_window_tree, 0x13, 1, area.g_x, area.g_y, area.g_w, area.g_h);
            }
            g_dirty_city = YES;
        } else {
            play_sfx(SND_BUILD_FAIL);
            if (drag == 0)                           /* only report the first failure */
                g_message = result;
        }

        drag = tool_table[g_tool].drag;              /* continuous-drag tool? */
        if (drag == 0)
            return;

        ev = evnt_multi(MU_M2 | MU_M1 | MU_BUTTON, 1, btn_mask, 0, 1,
                        clip->g_x, clip->g_y, clip->g_w, clip->g_h, 1, snap_x, snap_y,
                        8, 8, evbuf, 0, 0, &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                        &g_ev_kstate, &g_ev_key, &g_ev_clicks);
        if (ev & (MU_M1 | MU_BUTTON)) {
            play_drag_tick_sound();
            return;
        }

        if (g_ev_kstate & 3) {                       /* Shift held: constrain the drag axis */
            if (lock_x != 0) {
                g_ev_mouse_x = lock_x;
            } else if (lock_y != 0) {
                g_mouse_y_ev = lock_y;
            } else {                                 /* first constrained step: choose axis */
                if (abs(g_ev_mouse_x - snap_x) >= abs(g_mouse_y_ev - snap_y))
                    lock_y = snap_y;                 /* mostly horizontal -> lock y */
                else
                    lock_x = snap_x;                 /* mostly vertical -> lock x */
            }
        } else {                                     /* Shift released: free drag */
            lock_y = 0;
            lock_x = 0;
        }
        snap_x = g_ev_mouse_x & 0xfff8;
        snap_y = g_mouse_y_ev & 0xfff8;
        box_map_view_draw(&snap_x);
    }
}

/* Stamp a 3x3 building (base_tile + i, conductive/burnable, powered) at the current zone,
   unless any footprint tile is on fire/flood/radioactive.  The centre becomes a powered
   zone.  Used by the res/com/ind plop helpers.  Returns 0 if it aborted. */
/* Re-fix the connection graphics of the tiles ringing a newly built size x size zone. */
void zone_borders_connect(x, y, size)
register short x;                                /* d3 */
register short y;                                /* d4 */
short size;
{
    register short px;                           /* d5 */
    register short py;                           /* d6 */
    register short i;                            /* d7 */
    register TILE_TYPE *p;                       /* a3 */

    /* px and py are never given a starting value: the original emits no
       initialisation here, so the first edge walks from whatever the caller
       happened to leave in d5/d6.  x and y are read into d3/d4 by the
       register-parameter copy-in and then never used. */
    py--;
    for (i = 0, p = &map_col_ptrs[px][py]; i < size; i++, p += 100)                 /* next column */
        connect_tile(px++, py, p, CONNECT_FIX);  /* top edge, left->right */
    py++;
    for (i = 0, p = &map_col_ptrs[px][py]; i < size; i++)
        connect_tile(px, py++, p++, CONNECT_FIX); /* right edge, top->bottom */
    px--;
    for (i = 0, p = &map_col_ptrs[px][py]; i < size; i++, p -= 100)                 /* previous column */
        connect_tile(px--, py, p, CONNECT_FIX);  /* bottom edge, right->left */
    py--;
    for (i = 0, p = &map_col_ptrs[px][py]; i < size; i++)
        connect_tile(px, py--, p--, CONNECT_FIX); /* left edge, bottom->top */
}

/* Destroy the tile under a sprite crash / explosion at pixel (x,y): bridges/wires over
   water revert to river, developed tiles rubble (zones take fire damage + spawn a blast),
   and transit tiles over water go back to river. */
short do_bulldoze(x, y)
register short x;
register short y;
{
    TILE_TYPE raw;
    short ox, oy;
    short cleared;                       /* zeroed below and never read: the
                                            original reserves the slot, which
                                            is why the frame is 12 not 10 */
    short size;
    short result;
    register TILE_TYPE *tile;
    register short type;

    tile = &map_col_ptrs[x][y];
    raw = *tile;
    type = raw & TILE_TYPEMASK;
    result = 1;
    if (raw & TILE_ZONE) {                           /* a zone/building: rubble it for $1 */
        if (g_total_funds > 0) {
            g_total_funds -= 1;
            cleared = 0;
            size = get_zone_size(type);
            if (size == 0)
                size = zone_origin_offset_get(type, &ox, &oy);
            else {
                ox = -((size - 1) >> 1);             /* centre the footprint on the tile */
                oy = -((size - 1) >> 1);
            }
            put_rubble(x + ox, y + oy, size);
            if (type == CHURCH)
                disaster_request = DISASTER_TORNADO;
        }
    } else if (type == RIVER || type == RIVER_EDGE || type == CHANNEL) {
        if (g_total_funds >= 6) {                    /* clearing water costs $5 */
            result = connect_tile(x, y, tile, CONNECT_BULLDOZE);
            if (type != (*tile & TILE_TYPEMASK))
                g_total_funds -= 5;
        }
    } else
        result = connect_tile(x, y, tile, CONNECT_BULLDOZE);
    return result;
}

/* Select `tool` as the current build tool if it's affordable (nuclear optionally prompts
   coal-vs-nuclear), update the tool cursor preview and the palette selection.  Returns 1
   if selected, 0 if unaffordable. */
/* Reduce a size x size zone to animated rubble (skipping radioactive/fire/empty tiles). */
void put_rubble(x, y, size)
register int x;                          /* d3, reused as the outer countdown */
register int y;                          /* d4, reused as the inner countdown */
int size;
{
    register uint type;                  /* d5 */
    register TILE_TYPE *p, *q;

    play_sfx(SND_RUBBLE);
    p = &map_col_ptrs[x][y];

    x = size;
    while (x-- != 0) {
        y = size;
        q = p;
        while (y-- != 0) {
            type = *q & TILE_TYPEMASK;
            if (type != RADIOACTIVE && type != DIRT && type != FIRE)
                *q = sim_rand(2) | (TILE_BULLDOZABLE | TILE_ANIM | TINYEXP);
            q++;                         /* next row within the column */
        }
        p += 100;                        /* next column */
    }
}

/* Apply the current tool at the map position `rect` (screen x,y in g_x/g_y).  Central
   handler for every palette/keyboard build action.  Returns an MSG_* result code. */


/* Footprint size of the zone a tile belongs to (3, 4, or 0 for a single tile). */
short get_zone_size(tile)
register int tile;                       /* d3 */
{
    if ((tile >= RESBASE - 1 && tile <= INDLAST) ||        /* residential/commercial/industrial */
        (tile >= FIRESTBASE && tile <= STADIUMBASE - 1))   /* fire/police service buildings */
        return 3;
    if ((tile >= PORTBASE   && tile <= LASTPORT) ||        /* seaport */
        (tile >= COALBASE    && tile <= LASTPOWERPLANT) ||  /* power plants */
        (tile >= STADIUMBASE && tile <= LASTZONE))          /* stadium/airport/nuclear */
        return 4;
    return 0;
}

long tool_cost_table[2][16] = {
    0, 1, 10, 5, 20, 10, 100, 100, 100, 500, 500, 3000, 5000, 5000, 10000, 3000,
    0, 1, 10, 5, 20, 10, 100, 100, 100, 500, 500, 3000, 5000, 5000, 10000, 3000
};


/* From any tile of a special zone, the (dx,dy) back to its origin and the zone size. */
short zone_origin_offset_get(tile, dx, dy)
int tile;
int *dx;
int *dy;
{
    switch (tile) {                                  /* the 4 offsets are the zone's 2x2 core */
    case PORT:     case POWERPLANT:     case STADIUM:     case NUCLEAR:
        *dx = 0;  *dy = 0;  return 4;
    case PORT + 4: case POWERPLANT + 4: case STADIUM + 4: case NUCLEAR + 4:
        *dx = 0;  *dy = -1; return 4;
    case PORT + 5: case POWERPLANT + 5: case STADIUM + 5: case NUCLEAR + 5:
        *dx = -1; *dy = -1; return 4;
    case PORT + 1: case POWERPLANT + 1: case STADIUM + 1: case NUCLEAR + 1:
    case COALSMOKE3: case COALSMOKE3 + 1: case COALSMOKE3 + 2:
        *dx = -1; *dy = 0;  return 4;
    default:
        if (tile >= AIRPORTBASE && tile <= AIRPORTBASE + 35) {   /* the 6x6 airport */
            *dx = -(tile - AIRPORTBASE) % 6;
            *dy = -(tile - AIRPORTBASE) / 6;
            return 6;
        }
        *dx = 0; *dy = 0; return 0;
    }
}
TOOL_STRUCT tool_table[16] = {   /* per-tool descriptor @0x5cfb2 (drag, size, flags, cost, water_cost, base_tile, water_base_tile) */
    { 0, 0, 0,                                                       0,  0, DIRT,         DIRT      },   /*  0 NONE */
    { 1, 1, 0,                                                       1,  6, DIRT,         DIRT      },   /*  1 BULLDOZER */
    { 1, 1, TILE_BULLDOZABLE,                                       10, 40, ROADS,        HBRIDGE   },   /*  2 ROAD */
    { 1, 1, TILE_BULLDOZABLE | TILE_CONDUCT,                         5, 10, LHPOWER,      HPOWER    },   /*  3 POWER */
    { 1, 1, TILE_BULLDOZABLE,                                       20, 40, LHRAIL,       HRAIL     },   /*  4 RAIL */
    { 1, 1, TILE_BULLDOZABLE,                                       10, 40, PARK2,       DIRT      },   /*  5 PARK */
    { 0, 3, TILE_BULLDOZABLE | TILE_BURNABLE | TILE_CONDUCT,       100,  0, RESBASE,      DIRT      },   /*  6 RESIDENTIAL */
    { 0, 3, TILE_BURNABLE | TILE_CONDUCT,                          100,  0, COMBASE,      DIRT      },   /*  7 COMMERCIAL */
    { 0, 3, TILE_BURNABLE | TILE_CONDUCT,                          100,  0, INDBASE,      DIRT      },   /*  8 INDUSTRIAL */
    { 0, 3, TILE_BURNABLE | TILE_CONDUCT,                          500,  0, POLICESTBASE, DIRT      },   /*  9 POLICE */
    { 0, 3, TILE_BURNABLE | TILE_CONDUCT,                          500,  0, FIRESTBASE,   DIRT      },   /* 10 FIRE */
    { 0, 4, TILE_ANIM | TILE_BURNABLE | TILE_CONDUCT,             3000,  0, STADIUMBASE,  DIRT      },   /* 11 STADIUM */
    { 0, 4, TILE_ANIM | TILE_BURNABLE | TILE_CONDUCT | TILE_POWERED,  5000,  0, NUCLEARBASE,  DIRT      },   /* 12 NUCLEAR */
    { 0, 4, TILE_ANIM | TILE_BURNABLE | TILE_CONDUCT,             5000,  0, PORTBASE,     DIRT      },   /* 13 SEAPORT */
    { 0, 6, TILE_ANIM | TILE_BURNABLE | TILE_CONDUCT,            10000,  0, AIRPORTBASE,  DIRT      },   /* 14 AIRPORT */
    { 0, 4, TILE_ANIM | TILE_BURNABLE | TILE_CONDUCT | TILE_POWERED,  3000,  0, COALBASE,     DIRT      },   /* 15 COAL */
};
