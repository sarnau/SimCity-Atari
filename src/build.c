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

/* Adjust the rate-of-growth overlay at the current tile's 8x8 block. */
void adjust_rog(delta)
int delta;
{
    g_rate_of_growth[sim_x >> 3][sim_y >> 3] += delta * 4;
}

/* Footprint size of the zone a tile belongs to (3, 4, or 0 for a single tile). */
short get_zone_size(tile)
int tile;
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

/* From any tile of a special zone, the (dx,dy) back to its origin and the zone size. */
short get_zone_origin_offset(tile, dx, dy)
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

/* Reduce a size x size zone to animated rubble (skipping radioactive/fire/empty tiles). */
void put_rubble(x, y, size)
int x;
int y;
int size;
{
    int dx, dy;

    play_sfx(SND_RUBBLE);
    for (dx = 0; dx < size; dx++)
        for (dy = 0; dy < size; dy++) {
            TILE_TYPE *t = &map_col_ptrs[x + dx][y + dy];
            uint type = *t & TILE_TYPEMASK;
            if (type != RADIOACTIVE && type != DIRT && type != FIRE)
                *t = (TILE_BULLDOZABLE | TILE_ANIM | TINYEXP) + sim_rand(2);
        }
}

/* Re-fix the connection graphics of the tiles ringing a newly built size x size zone. */
void connect_zone_borders(x, y, size)
short x;
short y;
int size;
{
    int i;

    for (i = 0; i < size; i++)                       /* top edge, left->right */
        connect_tile(x + i, y - 1, &map_col_ptrs[x + i][y - 1], CONNECT_FIX);
    for (i = 0; i < size; i++)                       /* right edge, top->bottom */
        connect_tile(x + size, y + i, &map_col_ptrs[x + size][y + i], CONNECT_FIX);
    for (i = 0; i < size; i++)                       /* bottom edge, right->left */
        connect_tile(x + size - 1 - i, y + size, &map_col_ptrs[x + size - 1 - i][y + size], CONNECT_FIX);
    for (i = 0; i < size; i++)                       /* left edge, bottom->top */
        connect_tile(x - 1, y + size - 1 - i, &map_col_ptrs[x - 1][y + size - 1 - i], CONNECT_FIX);
}

/* Bulldoze the tile at (x,y): network tiles route through connect_tile; a zone/building
   is rubbled over its whole footprint (and bulldozing a hospital invites a tornado). */
short do_bulldoze(x, y)
int x;
int y;
{
    TILE_TYPE *tile = &map_col_ptrs[x][y];
    TILE_TYPE type = *tile & TILE_TYPEMASK;
    short result = 1;

    if ((*tile & TILE_ZONE) == 0) {                  /* not a zone centre */
        if (type == RIVER || type == RIVER_EDGE || type == CHANNEL) {
            if (g_total_funds > 5) {                 /* clearing water costs $5 */
                result = connect_tile(x, y, tile, CONNECT_BULLDOZE);
                if (type != (*tile & TILE_TYPEMASK))
                    g_total_funds -= 5;
            }
        } else {
            result = connect_tile(x, y, tile, CONNECT_BULLDOZE);
        }
    } else if (g_total_funds > 0) {                  /* a zone/building: rubble it for $1 */
        int ox, oy, size;
        g_total_funds -= 1;
        size = get_zone_size(type);
        if (size == 0)
            size = get_zone_origin_offset(type, &ox, &oy);
        else
            ox = oy = -((size - 1) >> 1);            /* centre the footprint on the tile */
        put_rubble(x + ox, y + oy, size);
        if (type == CHURCH)
            disaster_request = DISASTER_TORNADO;
    }
    return result;
}

/* Stamp a 3x3 building (base_tile + i, conductive/burnable, powered) at the current zone,
   unless any footprint tile is on fire/flood/radioactive.  The centre becomes a powered
   zone.  Used by the res/com/ind plop helpers.  Returns 0 if it aborted. */
short drop_service_effect(base_tile)
int base_tile;
{
    static short zone3x3_dx[9] = {
    -1, 0, 1, -1, 0, 1, -1, 0, 1
};
    static short zone3x3_dy[9] = {
    -1, -1, -1, 0, 0, 0, 1, 1, 1
};

    int i;

    for (i = 0; i < 9; i++) {                        /* abort over any disaster tile */
        uint t = map_col_ptrs[zone3x3_dx[i] + sim_x][zone3x3_dy[i] + sim_y] & TILE_TYPEMASK;
        if (t >= FLOOD && t <= LASTFIRE)
            return 0;
    }
    for (i = 0; i < 9; i++) {
        int bx = zone3x3_dx[i] + sim_x, by = zone3x3_dy[i] + sim_y;
        map_col_ptrs[bx][by] = get_power_bit(bx, by) | (base_tile + (TILE_CONDUCT | TILE_BURNABLE));
        base_tile++;
    }
    g_cur_tile_raw = map_col_ptrs[sim_x][sim_y];
    update_tile_power();
    map_col_ptrs[sim_x][sim_y] |= TILE_ZONE | TILE_BULLDOZABLE;
    return sim_y * 2;                                /* nonzero = placed */
}

/* Destroy the tile under a sprite crash / explosion at pixel (x,y): bridges/wires over
   water revert to river, developed tiles rubble (zones take fire damage + spawn a blast),
   and transit tiles over water go back to river. */
void destroy_tile_at(x, y)
uint x;
uint y;
{
    uint tx = x >> 4, ty = y >> 4;
    TILE_TYPE *p, raw, type;

    if (tx >= 0x78 || ty >= 100)
        return;
    p = &map_col_ptrs[tx][ty];
    raw = *p;
    type = raw & TILE_TYPEMASK;
    if (type <= LASTRIVEDGE)                         /* water / edges: nothing to destroy */
        return;

    if ((raw & TILE_BURNABLE) == 0) {                /* non-flammable */
        if (type > LASTFIRE && type < 0x65)          /* a bridge/wire over water -> river */
            *p = RIVER;
    } else {                                         /* flammable */
        if (raw & TILE_ZONE) {
            fire_zone(tx, ty, raw);
            if (type > RZB) {                        /* big building: throw an explosion */
                g_sprite_frame[7] = 1;
                g_sprite_x[7] = x;
                g_sprite_y[7] = y;
            }
        }
        *p = is_transit_tile(type) ? RIVER : (TILE_BULLDOZABLE | TILE_ANIM | TINYEXP);
    }
}

/* Select `tool` as the current build tool if it's affordable (nuclear optionally prompts
   coal-vs-nuclear), update the tool cursor preview and the palette selection.  Returns 1
   if selected, 0 if unaffordable. */
short ask_power_plant_type(tool, ask_type)
TOOL_TYPE tool;
BOOL ask_type;
{
    static IMAGE_USERBLK * g_tool_preview_ptrs[17] = { &tool_bulldozer_userblk, &tool_bulldozer_userblk, &tool_road_userblk, &tool_power_userblk, &tool_rail_userblk, &tool_park_userblk, &tool_residential_userblk, &tool_commercial_userblk, &tool_industrial_userblk, &tool_police_userblk, &tool_fire_userblk, &tool_stadium_userblk, &tool_nuclear_userblk, &tool_seaport_userblk, &tool_airport_userblk, &tool_coal_userblk, &tool_query_userblk };

    for (;;) {
        if (tool_cost_table[0][tool] <= g_total_funds) {
            g_current_tool = tool;
            if (tool == TOOL_NUCLEAR && ask_type != NO) {   /* which power plant? */
                GRECT rect;
                short sel;
                obj_calc_offset(main_window_tree, 0xe, &rect);
                sel = run_window_dialog(get_tree(TREE_POWER_PLANT_TYPE), 0x1e, &rect, 7);
                if (sel == 0 || sel == 4)
                    g_current_tool = TOOL_COAL;
            }
            main_window_tree[0x12].ob_spec = (void *)g_tool_preview_ptrs[g_current_tool];   /* cursor preview */
            obj_draw1(main_window_tree, 0x12);
            if (g_current_tool != TOOL_QUERY) {      /* light up the palette button */
                short obj;
                if (g_current_tool == TOOL_COAL)
                    obj = TOOL_AIRPORT;              /* coal shares the airport radio slot */
                else
                    obj = g_current_tool + TOOL_ROAD;
                find_selected_radio(main_window_tree, obj);
            }
            return 1;
        }
        if (tool != TOOL_NUCLEAR)                     /* can't afford it */
            break;
        tool = TOOL_COAL;                            /* nuclear too dear: fall back to coal */
    }
    return 0;
}

/* Apply the current tool at the map position `rect` (screen x,y in g_x/g_y).  Central
   handler for every palette/keyboard build action.  Returns an MSG_* result code. */
MSG do_tool(rect)
GRECT *rect;
{
    TOOL_STRUCT *ti = &tool_table[g_current_tool];
    int    size   = ti->size;
    ushort flags  = ti->flags;
    ushort noanim = flags & 0xf7ff;                  /* flags without the animation bit */
    long   cost   = ti->cost;
    uint   base   = ti->base_tile;
    int    water  = ti->water_base_tile;             /* nonzero = this tool can build over water */
    int    bulldoze_cost = 0;
    int    vx = (rect->g_x - g_win0_clip_rect.g_x) >> 3;       /* view (tile) coords */
    int    vy = (rect->g_y - g_win0_clip_rect.g_y) >> 3;
    ushort x, y;
    TILE_TYPE *tile, type;
    int    dx, dy;

    g_tool_view_x = (vx - 1 < 0) ? 0 : vx - 1;
    g_tool_view_y = (vy - 1 < 0) ? 0 : vy - 1;
    x = vx + g_map_cursor;                           /* map coords */
    y = vy + g_map_view_y;
    g_tool_map_x = (x - 1 < 0) ? 0 : x - 1;
    g_tool_map_y = (y - 1 < 0) ? 0 : y - 1;

    if (vx < 0 || vy < 0 || g_map_view_w < size + vx || g_map_view_h < size + vy) return 0;
    if ((int)x < 0 || 0x78 < (int)(size + x) || (int)y < 0 || 100 < (int)(size + y)) return 0;

    tile = &map_col_ptrs[x][y];
    type = *tile & TILE_TYPEMASK;

    if (g_current_tool == TOOL_BULLDOZER) {
        do_bulldoze(x, y);
    } else if (g_current_tool == TOOL_ROAD || g_current_tool == TOOL_POWER ||
               g_current_tool == TOOL_RAIL) {
        short r = connect_tile(x, y, tile, g_current_tool);
        if (r != 0) {
            if (r != MSG_INSUFFICIENT_FUNDS) return r;
            update_main_win_title(WIN_MAPS);
            return MSG_INSUFFICIENT_FUNDS;
        }
    } else {
        if (g_current_tool == TOOL_PARK) {
            short r;
            if (type == FOUNTAIN || (type > PARK2 && type < PARK5))
                goto done;                            /* already parkland */
            r = sim_rand(4);
            noanim = 0;
            base = (r == 4) ? ((TILE_BURNABLE | TILE_BULLDOZABLE | TILE_ANIM) | FOUNTAIN)
                            : ((TILE_BURNABLE | TILE_BULLDOZABLE) | PARK2) + r;
        }

        for (dx = 0; dx < size; dx++)                 /* check the footprint is buildable */
            for (dy = 0; dy < size; dy++) {
                TILE_TYPE t = map_col_ptrs[x + dx][y + dy] & TILE_TYPEMASK;
                if (t < RIVER || t > CHANNEL) {       /* land */
                    if (g_auto_bulldoze == NO) {
                        if (t != DIRT) return MSG_NEED_BULLDOZE;
                    } else if (t != DIRT) {
                        if (is_auto_bulldozable(t) == NO) return MSG_NEED_BULLDOZE;
                        bulldoze_cost++;
                    }
                } else {                              /* water */
                    if (water == 0) return MSG_CANT_BUILD_WATER;
                    base = ti->water_base_tile;
                    cost = ti->water_cost;
                }
            }

        if ((g_total_funds - cost) - bulldoze_cost < 0) return MSG_INSUFFICIENT_FUNDS;
        g_total_funds -= cost + bulldoze_cost;

        {   /* stamp the footprint: sequential tiles, ZONE centre, one animated cell */
            uint id = base;
            for (dy = 0; dy < size; dy++)
                for (dx = 0; dx < size; dx++, id++) {
                    uint word = noanim | id;
                    if (dx == 1 && dy == 1)      word = noanim | id | (TILE_ZONE | TILE_BULLDOZABLE);
                    else if (dx == 1 && dy == 2) word = (flags & TILE_ANIM) | noanim | id;
                    map_col_ptrs[x + dx][y + dy] = word;
                }
        }
        connect_zone_borders(x, y, size);
    }

done:
    update_main_win_title(WIN_MAPS);
    return 1;
}
