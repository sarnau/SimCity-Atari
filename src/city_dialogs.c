/*
 * city_dialogs.c - New-city and zone-query dialogs  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (both are C - they open with LINK).  Two of
 * SimCity's own dialogs built on the dialog runners: the new-city difficulty picker and
 * the right-click zone-info query.  AES via the GEMFAST wrappers.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* New-city dialog: pick a difficulty (which sets the starting treasury) and a name. */
void new_city_dialog(void)
{
    OBJECT *tree = get_tree(TREE_NEW_CITY);

    obj_select(tree, 5);                                 /* preselect Easy */
    strcpy(city_name, default_city_name);
    *(char **)tree[2].ob_spec = city_name;               /* point the name field's TEDINFO at it */
    run_centered_dialog(tree, 2, &g_dialog_grow_rect, 7);

    if (obj_is_selected(tree, 5)) {                      /* Easy */
        g_game_level = 0;
        g_total_funds = 20000;
    } else if (obj_is_selected(tree, 6)) {              /* Medium */
        g_game_level = 1;
        g_total_funds = 10000;
    } else if (obj_is_selected(tree, 7)) {              /* Hard */
        g_game_level = 2;
        g_total_funds = 5000;
    }
    obj_draw_tree(tree, 0, -1, obj_deselect);
    redraw_all_windows();
}

/* Zone-query dialog: identify the tile under (x,y) and show its type plus the five
   overlay readings (pop density / land value / crime / pollution / growth); dismiss on
   the next click or key. */
void run_zone_query_dialog(uint x, uint y)
{
    OBJECT *tree = get_tree(TREE_ZONE_QUERY);
    GRECT grow;
    OVERLAY_TYPE overlay;
    int tx, ty, i;
    uint tile;

    grow.g_x = x & 0xfff8;
    grow.g_y = y & 0xfff8;
    grow.g_w = 8;
    grow.g_h = 8;
    tx = g_map_cursor  + ((int)(grow.g_x - g_win0_clip_rect.g_x) >> 3);   /* pixel -> tile */
    ty = g_map_view_y  + ((int)(grow.g_y - g_win0_clip_rect.g_y) >> 3);
    tile = map_col_ptrs[tx][ty];

    /* classify the tile type by its query band */
    i = 1;
    while (tile_query_bounds[i] <= (int)(tile & TILE_TYPEMASK))
        i++;
    if (i == 9 && (tile & 0xf) == 0xf)                   /* fully-grown zone special case */
        i = 2;
    strcpy(obj_get_spec(tree, 1), tile_query_names[i]);

    /* fill the five overlay level strings */
    for (overlay = OVERLAY_POP_DENSITY; overlay < 5; overlay++) {
        QUERY_LEVEL level = map_overlay_level(overlay, tx, ty);
        if ((int)level < 0)    level = QUERY_DENSITY_SPARSE;
        if ((int)level > 0x13) level = QUERY_GROWTH_RAPID;
        strcpy(obj_get_spec(tree, zone_query_obj_ids[overlay]), query_value_strings[level]);
    }

    run_window_dialog(tree, 0, &grow, 1);                /* open only (no modal loop) */
    for (;;) {                                           /* dismiss on click or key */
        short evbuf[8];
        EVNT_MASK ev = evnt_multi(MU_TIMER | MU_BUTTON | MU_KEYBD, 1, 1, 1,
                                  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, evbuf, 0, 0,
                                  &g_ev_mouse_x, &g_ev_mouse_y, &g_ev_mbutton,
                                  &g_ev_kstate, &g_ev_key, &g_ev_clicks, evbuf);
        if (ev & (MU_BUTTON | MU_KEYBD))
            break;
        task_yield(0);
    }
    run_window_dialog(tree, 0, &grow, 4);                /* close */
}
