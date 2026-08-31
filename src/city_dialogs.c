/*
 * city_dialogs.c - New-city and zone-query dialogs  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  SimCity's
 * own dialogs built on the dialog runners: the new-city difficulty picker, the
 * right-click zone-info query, and the yearly evaluation card.  AES via the GEMFAST
 * wrappers.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* New-city dialog: pick a difficulty (which sets the starting treasury) and a name. */
void new_city_dialog()
{
    OBJECT *tree = get_tree(TREE_NEW_CITY);

    obj_select(tree, 5);                                 /* preselect Easy */
    strcpy(city_name, "HERESVILLE");
    *(char **)tree[2].ob_spec = city_name;               /* point the name field's TEDINFO at it */
    run_centered_dialog(tree, 2, &g_dialog_grow_rect, 7);

    if (is_selected_obj(tree, 5)) {                      /* Easy */
        g_game_level = 0;
        g_total_funds = 20000;
    } else if (is_selected_obj(tree, 6)) {              /* Medium */
        g_game_level = 1;
        g_total_funds = 10000;
    } else if (is_selected_obj(tree, 7)) {              /* Hard */
        g_game_level = 2;
        g_total_funds = 5000;
    }
    draw_tree_obj(tree, 0, -1, obj_deselect);
    all_windows_redraw();
}

/* Zone-query dialog: identify the tile under (x,y) and show its type plus the five
   overlay readings (pop density / land value / crime / pollution / growth); dismiss on
   the next click or key. */
void run_evaluation_dialog(rect)
GRECT *rect;
{
    static char * g_city_class_names[6] = { "VILLAGE", "TOWN", "CITY", "CAPITAL", "METROPOLIS", "MEGALOPOLIS" };
    static char * g_level_names[3] = { "Easy", "Medium", "Hard" };
    static char * g_problem_names[7] = { "CRIME", "POLLUTION", "HOUSING COSTS", "TAXES", "TRAFFIC", "UNEMPLOYMENT", "FIRES" };
    static short eval_problem_obj_idx[4] = {
    29, 30, 31, 32
};

    OBJECT *tree = get_tree(TREE_EVALUATION);
    int i;

    int_rjust_format(get_spec_obj(tree, 2), (sim_clock / 48) + 1900, 5);   /* year */
    int_rjust_format(get_spec_obj(tree, 8),  (long)votes_yes, 3);                   /* % approve */
    int_rjust_format(get_spec_obj(tree, 0xd), (long)votes_no, 3);                   /* % disapprove */

    for (i = 0; i < 4; i++) {                            /* the four most-cited problems */
        TEDINFO *ted = (TEDINFO *)tree[eval_problem_obj_idx[i]].ob_spec;
        int prob = g_problem_order[i];
        int votes = g_votes_problem[prob];

        if (votes == 0) {
            ted->te_ptext[0] = 0;                        /* no problem: blank the line */
        } else {
            ted->te_color = (ted->te_color & 0xf0ff) | (votes < 0x14 ? 0x200 : 0x400);  /* colour by severity */
            int_rjust_format(ted->te_ptext, (long)votes, 3);
            strcat(ted->te_ptext, "%  ");
            strcat(ted->te_ptext, g_problem_names[prob]);
        }
    }

    money_commas_format(get_spec_obj(tree, 0xf),  city_pop, 0xe, 0);          /* population */
    money_commas_format(get_spec_obj(tree, 0x18), pop_delta_city, 0xe, 0);    /* net migration */
    format_dollars(get_spec_obj(tree, 0x13), city_assessed_value, 0xf, 0);    /* assessed value */
    strcpy(get_spec_obj(tree, 0x15), g_city_class_names[city_class]);         /* Village/Town/... */
    strcpy(get_spec_obj(tree, 0x17), g_level_names[g_game_level]);            /* difficulty */
    money_commas_format(get_spec_obj(tree, 0x1b), city_score, 5, 0);          /* score */
    money_commas_format(get_spec_obj(tree, 0x1c), score_delta_city, 5, 0);    /* score change */

    run_window_dialog(tree, 0, rect, 1);                 /* open */
    for (;;) {                                           /* dismiss on click or key */
        short evbuf[8];
        EVNT_MASK ev = evnt_multi(MU_TIMER | MU_BUTTON | MU_KEYBD, 1, 1, 1,
                                  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, evbuf, 0, 0,
                                  &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                                  &g_ev_kstate, &g_ev_key, &g_ev_clicks, evbuf);
        if (ev & (MU_BUTTON | MU_KEYBD))
            break;
        task_yield(0);
    }
    run_window_dialog(tree, 0, rect, 4);                 /* close */
}

/* Yearly evaluation dialog: fill in the public opinion, the four top problems (coloured
   by severity), the city statistics and the mayor score, then show it modally. */
void run_zone_query_dialog(x, y)
uint x;
uint y;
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

    OBJECT *tree = get_tree(TREE_ZONE_QUERY);
    GRECT grow;
    OVERLAY_TYPE overlay;
    int tx, ty;
    QUERY_TILE_TYPE query_type;
    uint tile;

    grow.g_x = x & 0xfff8;
    grow.g_y = y & 0xfff8;
    grow.g_w = 8;
    grow.g_h = 8;
    tx = g_map_cursor  + ((int)(grow.g_x - g_win0_clip_rect.g_x) >> 3);   /* pixel -> tile */
    ty = g_map_view_y  + ((int)(grow.g_y - g_win0_clip_rect.g_y) >> 3);
    tile = map_col_ptrs[tx][ty];

    /* classify the tile type by its query band */
    query_type = QUERY_OPEN_LAND;
    while (tile_query_bounds[query_type] <= (int)(tile & TILE_TYPEMASK))
        query_type++;
    if (query_type == QUERY_ROAD && (tile & 0xf) == 0xf)   /* bridge over full water reads as water */
        query_type = QUERY_WATER;
    strcpy(get_spec_obj(tree, 1), tile_query_names[query_type]);

    /* fill the five overlay level strings */
    for (overlay = OVERLAY_POP_DENSITY; overlay < 5; overlay++) {
        QUERY_LEVEL level = map_overlay_level(overlay, tx, ty);
        if ((int)level < 0)    level = QUERY_DENSITY_SPARSE;
        if ((int)level > 0x13) level = QUERY_GROWTH_RAPID;
        strcpy(get_spec_obj(tree, zone_query_obj_ids[overlay]), query_value_strings[level]);
    }

    run_window_dialog(tree, 0, &grow, 1);                /* open only (no modal loop) */
    for (;;) {                                           /* dismiss on click or key */
        short evbuf[8];
        EVNT_MASK ev = evnt_multi(MU_TIMER | MU_BUTTON | MU_KEYBD, 1, 1, 1,
                                  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, evbuf, 0, 0,
                                  &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                                  &g_ev_kstate, &g_ev_key, &g_ev_clicks, evbuf);
        if (ev & (MU_BUTTON | MU_KEYBD))
            break;
        task_yield(0);
    }
    run_window_dialog(tree, 0, &grow, 4);                /* close */
}
