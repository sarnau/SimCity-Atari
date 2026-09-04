/*
 * city_dialogs.c - New-city and zone-query dialogs  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  SimCity's
 * own dialogs built on the dialog runners: the new-city difficulty picker, the
 * right-click zone-info query, and the yearly evaluation card.  AES via the GEMFAST
 * wrappers.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"


/* Zone-query dialog: identify the tile under (x,y) and show its type plus the five
   overlay readings (pop density / land value / crime / pollution / growth); dismiss on
   the next click or key. */

/* Yearly evaluation dialog: fill in the public opinion, the four top problems (coloured
   by severity), the city statistics and the mayor score, then show it modally. */
void run_zone_query_dialog(x, y)
short x;
short y;
{
    static TILE_TYPE tile_query_bounds[37] = {
    DIRT, RIVER, TREEBASE, PARK2, RUBBLE, FLOOD, RADIOACTIVE, RADIOACTIVE+1,
    HBRIDGE, HPOWER, HRAIL, RESBASE, RZB+140, CHURCH+5, COMBASE, CZB+91,
    CZB+92, INDBASE, PORTBASE, AIRPORTBASE, COALBASE, FIRESTBASE, POLICESTBASE, STADIUMBASE,
    NUCLEARBASE, LIGHTNINGBOLT, RADAR0, FOUNTAIN, INDBASE2, TINYEXP, LASTTINYEXP+1, COALSMOKE1,
    FOOTBALLGAME1, VBRDG0, VBRDG0+4, VBRDG0+8, TILE_ZONE
};
    static char * tile_query_names[37] = { "0", "Open land", "Water", "Forest", "Park", "Rubble", "Flood", "Radio Active", "Fire", "Road", "Power line", "Rail", "Residential", "Church", "Hospital", "Commercial", "Maxis", "Commercial", "Industrial", "Sea Port", "Airport", "Coal Power Plant", "Fire Station", "Police Department", "Stadium", "Nuclear Power Plant", "Bridge", "Industrial", "Park Fountain", "Industrial", "Small Explosion", "Industrial", "Coal Smoke", "49ers-7 Bears-10", "Bridge", "Nuclear Power Plant", "???" };
    static char * query_value_strings[20] = { "Sparse", "Low", "Medium", "High", "Low", "Medium", "High", "High!", "Little", "Some", "Much", "Severe", "Little", "Some", "Much", "Severe", "Loss", "None", "Some", "Rapid" };
    static short zone_query_obj_ids[5] = {
    7, 8, 9, 10, 11
};

    short  tx, ty;
    EVNT_MASK ev;
    short  evbuf[8];
    OBJECT *tree;
    GRECT  grow;
    register short query_type;                           /* then the overlay index */
    register short tile;
    register short level;

    tree = get_tree(TREE_ZONE_QUERY);
    x &= 0xfff8;                                         /* snap to the tile grid */
    y &= 0xfff8;
    grow.g_x = x;
    grow.g_y = y;
    grow.g_w = 8;
    grow.g_h = 8;
    tx = g_map_cursor + ((x - g_win0_clip_rect.g_x) >> 3);   /* pixel -> tile */
    ty = g_map_view_y + ((y - g_win0_clip_rect.g_y) >> 3);
    tile = map_col_ptrs[tx][ty] & TILE_TYPEMASK;

    /* classify the tile type by its query band */
    query_type = QUERY_OPEN_LAND;
    while (tile >= tile_query_bounds[query_type])
        query_type++;
    if (query_type == QUERY_ROAD && (tile & 0xf) == 0xf)  /* bridge over full water reads as water */
        query_type = QUERY_WATER;
    strcpy(get_spec_obj(tree, 1), tile_query_names[query_type]);

    /* fill the five overlay level strings */
    for (query_type = 0; query_type < 5; query_type++) {
        level = map_overlay_level(query_type, tx, ty);
        if (level < 0)    level = 0;
        if (level > 0x13) level = 0x13;
        strcpy(get_spec_obj(tree, zone_query_obj_ids[query_type]), query_value_strings[level]);
    }

    run_window_dialog(tree, 0, &grow, 1);                /* open only (no modal loop) */
    for (;;) {                                           /* dismiss on click or key */
        ev = evnt_multi(MU_TIMER | MU_BUTTON | MU_KEYBD, 1, 1, 1,
                        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, evbuf, 0, 0,
                        &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                        &g_ev_kstate, &g_ev_key, &g_ev_clicks);
        if (ev & (MU_BUTTON | MU_KEYBD))
            break;
        task_yield(0);
    }
    run_window_dialog(tree, 0, &grow, 4);                /* close */
}


QUERY_LEVEL map_overlay_level(overlay, x, y)
OVERLAY_TYPE overlay;
short x;
short y;
{
    register short val;

    switch (overlay) {
    case OVERLAY_POP_DENSITY:
        val = pop_density_ptrs[x >> 1][y >> 1];                        /* via val,
                                   like every other case: the original stores d3 */
        return val >> 6;                                               /* 0..3 */

    case OVERLAY_LAND_VALUE:
        val = land_value_ptrs[x >> 1][y >> 1];
        if (val < 50)  return QUERY_VALUE_LOW;
        if (val < 150) return QUERY_VALUE_MEDIUM;
        if (val < 250) return QUERY_VALUE_HIGH;
        return QUERY_VALUE_TOP;

    case OVERLAY_CRIME:
        val = crime_ptrs[x >> 1][y >> 1];
        return (val >> 6) + QUERY_CRIME_LITTLE;                        /* 8..11 */

    case OVERLAY_POLLUTION:
        val = pollution_ptrs[x >> 1][y >> 1];
        if (val < 0x40 && val > 0) return QUERY_POLLUTION_SOME;
        return (val >> 6) + QUERY_POLLUTION_LITTLE;                    /* 12..15 */

    case OVERLAY_GROWTH:
        val = g_rate_of_growth[x >> 3][y >> 3];
        if (val < 0)    return QUERY_GROWTH_LOSS;
        if (val == 0)   return QUERY_GROWTH_NONE;
        if (val > 100)  return QUERY_GROWTH_RAPID;
        return QUERY_GROWTH_SOME;
    }
}