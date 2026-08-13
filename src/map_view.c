/*
 * map_view.c - Editor map-view navigation + UI sync  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  Helpers that
 * pan/centre the main editor map view (g_map_cursor = view x, g_map_view_y = view y, spanning
 * g_map_view_w x g_map_view_h tiles), keep the window scroll bars and the affordable-tool
 * shading in sync, step the simulation scan cursor, and translate an overlay map cell into a
 * query colour level.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Centre the editor view on tile (x,y). */
void set_map_view_pos(x, y)
int x;
int y;
{
    g_map_cursor = x - (g_map_view_w >> 1);          /* view origin = centre - half the span */
    g_map_view_y = y - (g_map_view_h >> 1);
    update_map_sliders(NO);
    draw_window_object(0, 0x13);
}

/* "Go to": centre the view on the pending notice location, stashing the old view centre back
   into g_notice_x/y so a second call returns to where we were. */
void recenter_map_view()
{
    short x = g_notice_x, y = g_notice_y;

    g_notice_x = g_map_cursor + (g_map_view_w >> 1);
    g_notice_y = g_map_view_y + (g_map_view_h >> 1);
    set_map_view_pos(x, y);
}

/* Clip `rect` (x,y,w,h) against `bounds`.  Returns NO if they don't overlap; otherwise YES,
   and if `rect` stuck out past `bounds` its origin is slid back so the whole rect fits. */
BOOL clip_rect_to_bounds(rect, bounds)
short *rect;
short *bounds;
{
    GRECT clipped = *(GRECT *)rect;

    if (rc_intersect((GRECT *)bounds, &clipped) == NO)
        return NO;
    if (rect_equal((GRECT *)rect, &clipped) == NO) {     /* partly outside: slide it inside */
        rect[0] -= rect[2] - clipped.g_w;
        rect[1] -= rect[3] - clipped.g_h;
    }
    return YES;
}

/* Step the simulation scan cursor one tile in `dir` (0=N,1=E,2=S,3=W,4=stay), clamped to the
   map.  Returns 1 if it moved without hitting an edge, 0 if it was clamped (or dir invalid). */
short move_sim_pos(dir)
int dir;
{
    switch (dir) {
    case 0: if (--sim_y < 0)    { sim_y = 0;   return 0; } return 1;
    case 1: if (++sim_x >= 120) { sim_x = 119; return 0; } return 1;
    case 2: if (++sim_y >= 100) { sim_y = 99;  return 0; } return 1;
    case 3: if (--sim_x < 0)    { sim_x = 0;   return 0; } return 1;
    case 4: return 1;
    default: return 0;
    }
}

/* Recompute the view size from the window work area, clamp the view origin to the map, redraw
   the tiles/sprites, and push the four scroll-bar positions/sizes (0..1000) to the window. */
void update_map_sliders(redraw)
BOOL redraw;
{
    static short g_last_hslide;
    static short g_last_vslide;
    static short g_last_hslsize;
    static short g_last_vslsize;

    short handle = g_window_table[0].handle;
    int v;

    g_map_view_w = (g_window_table[0].work.g_w - main_window_tree[1].ob_width) >> 3;
    g_map_view_h = (g_window_table[0].work.g_h - main_window_tree[0x14].ob_height) >> 3;
    if (g_map_cursor < 0) g_map_cursor = 0;
    if (g_map_view_y < 0) g_map_view_y = 0;
    if (g_map_cursor + g_map_view_w > 120) g_map_cursor = 120 - g_map_view_w;
    if (g_map_view_y + g_map_view_h > 100) g_map_view_y = 100 - g_map_view_h;

    if (g_map_view_w != 0 && g_map_view_h != 0) {
        draw_map_tile(&g_map_cursor, 0, 0);
        draw_all_sprites();
    }

    v = ((long)g_map_cursor * 1000) / (120 - g_map_view_w);   /* horizontal thumb position */
    if (v != g_last_hslide)  { g_last_hslide  = v; wind_set(handle, WF_HSLIDE,  v, 0, 0, 0); }
    v = ((long)g_map_view_y * 1000) / (100 - g_map_view_h);   /* vertical thumb position */
    if (v != g_last_vslide)  { g_last_vslide  = v; wind_set(handle, WF_VSLIDE,  v, 0, 0, 0); }
    v = ((long)g_map_view_w * 1000) / (120);                  /* horizontal thumb size */
    if (v != g_last_hslsize) { g_last_hslsize = v; wind_set(handle, WF_HSLSIZE, v, 0, 0, 0); }
    v = ((long)g_map_view_h * 1000) / (100);                  /* vertical thumb size */
    if (v != g_last_vslsize) { g_last_vslsize = v; wind_set(handle, WF_VSLSIZE, v, 0, 0, 0); }

    if (redraw != NO) obj_draw1(main_window_tree, 0x13);
}

/* Enable/disable each tool button by whether the treasury can afford it, redrawing changed
   buttons only while the editor window is on top. */
void update_tool_affordability(redraw)
WINDOW_ID redraw;
{
    WINDOW_ID top = get_top_window();
    int i;

    for (i = 1; i <= 14; i++) {
        int     tool = (i == 12) ? 15 : i;           /* button 12 maps to cost slot 15 */
        OBJECT *ob   = &main_window_tree[i + 2];      /* tool buttons start at object index 3 */
        BOOL    changed = NO;

        if (g_total_funds < tool_cost_table[0][tool]) {   /* can't afford: grey it out */
            if (!(ob->ob_state & OS_DISABLED)) { ob->ob_state |= OS_DISABLED; changed = YES; }
        } else {                                          /* can afford: re-enable it */
            if (ob->ob_state & OS_DISABLED)    { ob->ob_state &= ~OS_DISABLED; changed = YES; }
        }
        if (changed && redraw != WIN_EDIT && top == WIN_EDIT)
            obj_draw1(main_window_tree, i + 2);
    }
}

/* Query colour level for `overlay` at tile (x,y): maps the overlay map cell to one of the
   QUERY_* bands the minimap and zone-query dialog use (density 0-3, value 4-7, crime 8-11,
   pollution 12-15, growth 16-19). */
QUERY_LEVEL map_overlay_level(overlay, x, y)
OVERLAY_TYPE overlay;
short x;
short y;
{
    int hx = x >> 1, hy = y >> 1;                     /* 2x-reduced overlay coords */
    int val;

    switch (overlay) {
    case OVERLAY_POP_DENSITY:
        return pop_density_ptrs[hx][hy] >> 6;                          /* 0..3 */

    case OVERLAY_LAND_VALUE:
        val = land_value_ptrs[hx][hy];
        if (val < 50)  return QUERY_VALUE_LOW;
        if (val < 150) return QUERY_VALUE_MEDIUM;
        if (val < 250) return QUERY_VALUE_HIGH;
        return QUERY_VALUE_TOP;

    case OVERLAY_CRIME:
        return (crime_ptrs[hx][hy] >> 6) + QUERY_CRIME_LITTLE;         /* 8..11 */

    case OVERLAY_POLLUTION:
        val = pollution_ptrs[hx][hy];
        if (val != 0 && val < 0x40) return QUERY_POLLUTION_SOME;
        return (val >> 6) + QUERY_POLLUTION_LITTLE;                    /* 12..15 */

    case OVERLAY_GROWTH:
        val = g_rate_of_growth[x >> 3][y >> 3];
        if (val < 0)    return QUERY_GROWTH_LOSS;
        if (val == 0)   return QUERY_GROWTH_NONE;
        if (val < 0x65) return QUERY_GROWTH_SOME;
        return QUERY_GROWTH_RAPID;
    }
    return overlay;
}
