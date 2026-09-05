/*
 * cityfile.c - City save/load  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (both are C - they open with LINK).  Reads and
 * writes the flat 0x6a70 (27248)-byte .CTY/.PSN city file through the staging buffer
 * cityfile_buf, scattering/gathering the sections via table_cityfile (CITY_SECTION
 * {void *data; short nbytes}, nbytes==0 terminates):
 *   header(128) | hist_res/com/ind/crime/pollution/money (6x480) | misc_state(240) |
 *   sim_map(24000).  See the simcity-cityfile-format notes.  Sozobon C: int = 16-bit.
 *
 * GEMDOS is reached through the osbind.h mnemonics (Fopen/Fread/Fwrite/Fclose); higher-level
 * opens go through dos_open/dos_create.  load_misc_state / save_misc_state (the 120-scalar
 * block) are C, below - they were assembly only until the reconstruction reached them.  new_city_dialog and start_new_city sit at the front of this module
 * in the original (0x3a7c4, 0x3a8c4, just before load_misc_state), not with main() - the
 * scenario picker and loader are elsewhere again, in frontend.c.
 */
#include "../include/simcity.h"

/* 0x582ce: CITYFILE.O opens with the default name, then the header it scatters into
   and the section table that walks it. */
char default_city_name[12] = "HERESVILLE";

CITY_HEADER header_cityfile = { 13, { 67, 73, 84, 89, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 67, 73, 84, 89, 77, 67, 82, 80 }, { 1, 0, 0, 0, 0, 0, 0, 0, 136, 0, 0, 0, 105, 240, 0, 0, 0, 0, 159, 229, 228, 0, 159, 242, 105, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } };

CITY_SECTION table_cityfile[10] = {
    { (void*)&header_cityfile, 128 },
    { (void*)hist_res, 480 },
    { (void*)hist_com, 480 },
    { (void*)hist_ind, 480 },
    { (void*)hist_crime, 480 },
    { (void*)hist_pollution, 480 },
    { (void*)hist_money, 480 },
    { (void*)&misc_state, 240 },
    { (void*)sim_map, 24000 },
    { 0, 0 }
};

/* ---- LZSS decompressor (Haruhiko Okumura variant: 4 KB ring, threshold 2, F=18) -----------
   Reconstruction of decompress_init_lzss @0x40662 and lzss_decompress @0x406a2 - the codec under
   the buffered scenario reader (buffile_read).  A compressed .PSN scenario decodes to the flat
   27248-byte city image (validated against DETROIT/BOSTON/TOKYO/HAMBURG.PSN).

   RESUMABLE coroutine: lzss_decompress emits up to `nbytes` output bytes and PAUSES - saving its
   whole state in the g_lzss_* globals, g_lzss_state being the resume point 0..5 - whenever the
   source runs dry (g_lzss_avail goes negative), so buffile_read can refill g_lzss_src/g_lzss_avail
   from the file and call again to continue the same stream.  The 4 KB ring buffer scratch-reuses
   g_minimap_bitmap (6400 bytes, base 0x87138), exactly as the original.

   Two notes on faithfulness:
   - g_lzss_match_len holds the match READ position (the original's register D2), not a length -
     that is only the Ghidra label.
   - the remaining match count lived in register D5 across calls in the original (it relied on the
     C caller preserving D5); portable C cannot, so it is held in g_lzss_match_len, which the asm names directly.
     That is the one storage difference from the original; the decoded output is identical. */

#define LZSS_RING  ((byte *)g_minimap_bitmap)   /* 4 KB ring buffer @0x87138 (minimap scratch) */


/* Show the scenario picker (custom palette, menu bar hidden) and return the choice. */

/* The main game task: record its own task id, wait for the sim task to come up, then loop
   forever running the title menu and the editor event loop.  Frameless C - no LINK frame. */
/* New-city dialog: pick a difficulty (which sets the starting treasury) and a name. */
void new_city_dialog()
{
    OBJECT *tree = get_tree(TREE_NEW_CITY);
    char **spec;

    obj_select(tree, 5);                                 /* preselect Easy */
    strcpy(city_name, default_city_name);
    spec = (char **)tree[2].ob_spec;                     /* the name field's TEDINFO */
    *spec = city_name;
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



void start_new_city()
{
    OBJECT *tree;

    sound_stop();
    g_filename_city[0] = '\0';
    menu_disable_item(MENU_SAVE);
    new_city_dialog();

    graf_mouse(BUSY_BEE, 0L);
    sim_request_pause();
    reset_sim_state();
    init_rci_demand();

    tree = get_tree(TREE_TERRAFORMING);
    run_centered_dialog(tree, 0, &g_dialog_grow_rect, 1);    /* open progress dialog */
    terra_gen();
    run_centered_dialog(tree, 0, &g_dialog_grow_rect, 4);    /* close it */

    g_map_view_y = 0;
    g_map_cursor = 0;
    sim_clock = 0;
    g_scenario_id = SCENARIO_NONE;
    g_aut2_budget = NO;
    reque_newci_sim();
    reset_main_window();
    map_window_refresh();
    graphwin_refresh();
    all_windows_redraw();
    graf_mouse(ARROW, 0L);
    menu_check_item();
}
/* Load a city (or, when scene != SCENARIO_NONE, a bundled scenario). Returns 1 on success. */
/* Open `path` as a buffered, LZSS-decompressing input file (used for the bundled scenario
   files).  Returns 1 on success - the GEMDOS handle is kept in g_buffile_handle - else 0. */
void load_misc_state()
{
    g_total_funds       = misc_state.total_funds;
    sim_clock           = misc_state.sim_clock;
    g_fund_spent_fire   = fire_fund_cost;
    g_pol2_spent = fund_cost_police;
    g_road_fund_spent   = road_fund_cost;
    g_auto_bulldoze     = misc_state.auto_bulldoze;
    g_aut2_budget       = misc_state.auto_budget;
    g_opt_auto_goto     = misc_state.auto_goto;
    g_sound_enabled     = misc_state.sound_enabled;
    g_city_tax          = misc_state.city_tax;
    g_sim_speed         = misc_state.sim_speed;
    calc_rci_percent();
    if (sim_clock < 0) sim_clock = 0;
    if (g_city_tax > 20 || g_city_tax < 0) g_city_tax = 7;
    if (g_sim_speed < 0 || g_sim_speed > 3) g_sim_speed = SIM_SPEED_SLOW;
    menu_check_item();
}

void save_misc_state()
{
    misc_state.total_funds   = g_total_funds;
    misc_state.sim_clock     = sim_clock;
    misc_state.auto_bulldoze = g_auto_bulldoze;
    misc_state.auto_budget   = g_aut2_budget;
    misc_state.auto_goto     = g_opt_auto_goto;
    misc_state.sound_enabled = g_sound_enabled;
    misc_state.city_tax      = g_city_tax;
    misc_state.sim_speed     = g_sim_speed;
    rci_bar_fractions_calc();
}

/* Split a full path "DRIVE:\DIR\NAME.EXT" into its filename (`name` = everything past the last
   '\' or ':') and a directory wildcard (`dir` = the part up to and including that separator,
   then "*.<ext>").  A path with no '\' or ':' is a bare filename: `name` = path, `dir` left as is. */
BOOL confirm_save()
{
    /* No variable and no frame: when the city is not dirty the original just
       returns, leaving in d0 whatever the caller's last call put there. */
    if (g_dirty_city != NO) {
        for (;;) {
            switch (form_alert(1, rsc_string_get(RSTR_ABANDON_CITY))) {
            case 1:                                      /* Save */
                if (save_city(g_filename_city) != 0)
                    return YES;
                break;                                   /* failed: prompt again */
            case 2:                                      /* Abandon: discard, proceed */
                return YES;
            case 3:                                      /* Cancel */
                return NO;
            }
        }
    }
}

/* Run the GEM file selector for "*.<ext>" files.  `path` is both the seed (an existing path,
   or "") and the result.  Returns YES if the user picked a file - with `path` rebuilt as
   <dir>\<name>.<ext> - or NO on cancel. */
int load_city(src_name, scene)
char *src_name;
SCENARIO_ID scene;
{
    short fh;
    CITY_SECTION *cp;
    char filename[82];
    char alert[80];
    short nread;
    register short n;
    register byte *src;

    sound_stop();

    if (scene != SCENARIO_NONE) {                        /* a bundled scenario file */
        strcpy(filename, g_cwd_path);
        strcat(filename, src_name);
        while ((fh = buffile_open(filename)) <= 0) {
            strcpy(alert, "[3][Cannot find scenario file.|Insert master disk in drive ");
            n = strlen(alert);
            alert[n]     = g_cwd_path[0];                /* the drive letter */
            alert[n + 1] = '\0';
            strcat(alert, "][Ok|Cancel]");
            if (form_alert(1, alert) == 2)               /* Cancel */
                return 0;
        }
    } else {                                             /* a normal city file via the selector */
        filename[0] = '\0';
        if (src_name != NULL)
            strcpy(filename, src_name);
        if (file_selector("CTY", filename, rsc_string_get(RSTR_LOAD_FSEL_TITLE)) == 0)
            return 0;
        fh = dos_open(filename);
        if (fh <= 0)
            return 0;
    }

    graf_mouse(BUSY_BEE, 0L);
    sim_request_pause();

    nread = scene != SCENARIO_NONE
            ? buffile_read(&cityfile_buf, 0x6a70L)       /* the full 27248-byte record */
            : gemdos(0x3F, fh, 0x6a70L, &cityfile_buf);              /* Fread */
    if (scene != SCENARIO_NONE)
        buffile_close();
    else
        gemdos(0x3E, fh);                                            /* Fclose */
    if ((long)nread != 0x6a70L) {                        /* not a city file / short read */
        form_alert(1, rsc_string_get(RSTR_NOT_CITY_FILE));
        return 0;
    }

    strncpy(city_name, cityfile_buf.header.name, 20);
    /* scatter the data sections (the 128-byte header stays in place) */
    src = (byte *)&cityfile_buf + 128;
    cp = &table_cityfile[1];             /* [0] is the 128-byte header, which
                                            src has already skipped */
    while (cp->nbytes != 0) {
        memcpy(cp->data, src, cp->nbytes);
        src += cp->nbytes;
        cp++;
    }
    g_map_view_y = 0;
    g_map_cursor = 0;
    reset_sim_state();
    load_misc_state();
    g_scenario_id = scene;
    request_loadcity_sim();
    reset_main_window();
    map_window_refresh();
    graphwin_refresh();
    all_windows_redraw();
    strcpy(g_filename_city, filename);
    menu_enable_item(MENU_SAVE);
    graf_mouse(ARROW, 0L);
    return 1;
}

short save_city(filename)
char *filename;
{
    short fh;
    char path[82];
    char unused[100];                /* never touched - path sits at -84 and the
                                        original's frame is 184 bytes */
    register CITY_SECTION *cp;
    register char *p;
    register long n;                 /* the write count, reused as the name-pack index */

    sound_stop();

    if (filename != NULL && *filename != '\0') {
        strcpy(path, filename);
create:
        fh = dos_create(path);
        if (fh < 0) {
            form_alert(1, rsc_string_get(RSTR_SAVE_FAILED));
            return 0;
        }

        graf_mouse(BUSY_BEE, 0L);
        strncpy(header_cityfile.name, city_name, 0x14);
        save_misc_state();

        p = (char *)&cityfile_buf;   /* gather every section (incl. header) into the buffer */
        for (cp = table_cityfile; cp->nbytes != 0; cp++) {
            memcpy(p, cp->data, cp->nbytes);
            p += cp->nbytes;
        }

        n = gemdos(0x40, fh, 27248L, &cityfile_buf);
        gemdos(62, fh);
        graf_mouse(ARROW, 0L);

        if (n != 27248L) {
            form_alert(1, rsc_string_get(RSTR_SAVE_FAILED));
            return 0;
        }
        g_dirty_city = NO;
        strcpy(g_filename_city, path);
        menu_enable_item(MENU_SAVE);
        return 1;
    }

    if (g_filename_city[0] == '\0') {
        if (city_name[0] != '\0') {
            n = 0;                                       /* pack the name to <=8, no spaces */
            p = city_name;
            while (n < 8 && *p != '\0') {
                if (*p == ' ')
                    n--;                                 /* drop spaces */
                else
                    path[n] = *p;
                n++;
                p++;
            }
        } else
            path[0] = '\0';
        strcat(path, ".CTY");
    } else
        strcpy(path, g_filename_city);                   /* keep the name we already have */
    if (file_selector("CTY", path, rsc_string_get(RSTR_SAVE_FSEL_TITLE)) == NO)
        return 0;
    /* adopt the chosen filename (minus path and extension) as the city name */
    strcpy(city_name, strrchr(path, '\\') + 1);
    *strrchr(city_name, '.') = '\0';
    reset_main_window();
    goto create;
}


/* Pack the live runtime state into misc_state ahead of a save.  (The pop fields are stored in a
   rotated order that init_loadcity_sim reads back the same way.)  Frameless C - no LINK frame. */

/* Copy the live options/clock/funds into misc_state ahead of a save, and refresh the budget
   bar fractions.  Frameless C - no LINK frame. */

/* Restore the options/clock/funds from misc_state after a load, sanitising the tax rate and
   sim speed, and rebuild the funding percentages. */

/* If the current city has unsaved changes, ask (Save / Abandon / Cancel) whether it is OK to
   discard it.  Returns YES to proceed (saved or abandoned), NO to cancel. */
