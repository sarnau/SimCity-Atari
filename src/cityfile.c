/*
 * cityfile.c - City save/load  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (both are C - they open with LINK).  Reads and
 * writes the flat 0x6a70 (27248)-byte .CTY/.PSN city file through the staging buffer
 * cityfile_buf, scattering/gathering the sections via cityfile_table (CITY_SECTION
 * {void *data; short nbytes}, nbytes==0 terminates):
 *   header(128) | hist_res/com/ind/crime/pollution/money (6x480) | misc_state(240) |
 *   sim_map(24000).  See the simcity-cityfile-format notes.  Sozobon C: int = 16-bit.
 *
 * GEMDOS is reached through the gemdos() dispatcher (0x3f=Fread, 0x3e=Fclose,
 * 0x40=Fwrite); higher-level opens go through dos_open/dos_create and, for scenarios,
 * the dLibs buffile_* layer.  load_misc_state / save_misc_state (the 120-scalar block)
 * are assembly.
 */
#include "../include/simcity.h"

/* Load a city (or, when scene != SCENARIO_NONE, a bundled scenario). Returns 1 on success. */
/* Open `path` as a buffered, LZSS-decompressing input file (used for the bundled scenario
   files).  Returns 1 on success - the GEMDOS handle is kept in g_buffile_handle - else 0. */
short buffile_open(path)
char *path;
{
    g_buffile_handle = gemdos(0x3d, path, 0);            /* Fopen for reading */
    if (g_buffile_handle <= 0)
        return 0;
    lzss_decompress_init(g_graph_bitmap, 0);             /* stage compressed data in g_graph_bitmap */
    return 1;
}

/* Read `len` decompressed bytes into `buf`, refilling the staging buffer (g_graph_bitmap, 5000
   bytes at a time via Fread) whenever the LZSS decompressor runs dry.  Returns the number of
   bytes produced (short of `len` only at end-of-file). */
long buffile_read(buf, len)
void *buf;
long len;
{
    long done = 0;

    if (g_lzss_avail > 0)                                /* decompress what is already staged */
        done = lzss_decompress(buf, (short)len);
    while (done < len) {                                 /* ran dry: refill from the file */
        g_lzss_src = g_graph_bitmap;
        g_lzss_avail = gemdos(0x3f, g_buffile_handle, 0x1388L, g_graph_bitmap);   /* Fread 5000 */
        if (g_lzss_avail <= 0)
            break;                                       /* end of file */
        done += lzss_decompress((char *)buf + done, (short)(len - done));
    }
    return done;
}

/* Close the buffered input file. */
void buffile_close()
{
    gemdos(0x3e, g_buffile_handle);                      /* Fclose */
}

int load_city(src_name, scene)
char *src_name;
SCENARIO_ID scene;
{
    char filename[82];
    short fh;
    long nread;

    sound_stop();

    if (scene != SCENARIO_NONE) {                        /* a bundled scenario file */
        strcpy(filename, g_cwd_path);
        strcat(filename, src_name);
        for (;;) {
            char alert[80];
            short n;
            fh = buffile_open(filename);
            if (fh > 0) break;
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
        if (file_selector("CTY", filename, get_rsc_string(RSTR_LOAD_FSEL_TITLE)) == NO)
            return 0;
        fh = dos_open(filename);
        if (fh < 1)
            return 0;
    }

    graf_mouse(BUSY_BEE, NULL);
    sim_request_pause();

    if (scene == SCENARIO_NONE) {
        nread = gemdos(0x3f, fh, 0x6a70, &cityfile_buf); /* Fread */
        gemdos(0x3e, fh);                                /* Fclose */
    } else {
        nread = buffile_read(&cityfile_buf, 0x6a70);     /* the full 27248-byte city record */
        buffile_close();
    }

    if (nread != 0x6a70) {                               /* not a city file / short read */
        form_alert(1, get_rsc_string(RSTR_NOT_CITY_FILE));
        return 0;
    }

    strncpy(city_name, cityfile_buf.name, 20);
    {   /* scatter the data sections (skip [0] = header) out of the staging buffer */
        byte *src = city_file_buffer;
        CITY_SECTION *cp = cityfile_table;
        while ((++cp)->nbytes != 0) {
            memcpy(cp->data, src, cp->nbytes);
            src += cp->nbytes;
        }
    }
    g_map_view_y = 0;
    g_map_cursor = 0;
    reset_sim_state();
    load_misc_state();
    g_scenario_id = scene;
    sim_request_loadcity();
    reset_main_window();
    refresh_map_window();
    refresh_graph_window();
    redraw_all_windows();
    strcpy(g_city_filename, filename);
    menu_enable_item(MENU_SAVE);
    graf_mouse(ARROW, NULL);
    return 1;
}

/* Save the current city.  With no name, prompt via the file selector (defaulting to the
   city name, spaces stripped, + ".CTY").  Returns 1 on success. */
short save_city(filename)
char *filename;
{
    char path[82];
    short fh;
    long nwritten;

    sound_stop();

    if (filename == NULL || *filename == '\0') {
        if (g_city_filename[0] != '\0') {
            strcpy(path, g_city_filename);
        } else {
            if (city_name[0] == '\0') {
                path[0] = '\0';
            } else {                                     /* pack the name to <=8 chars, no spaces */
                int j = 0;
                char *p;
                for (p = city_name; j < 8 && *p != '\0'; p++) {
                    if (*p == ' ') j--;                  /* drop spaces */
                    else           path[j] = *p;
                    j++;
                }
            }
            strcat(path, ".CTY");
        }
        if (file_selector("CTY", path, get_rsc_string(RSTR_SAVE_FSEL_TITLE)) == NO)
            return 0;
        {   /* adopt the chosen filename (minus path and extension) as the city name */
            char *base = strrchr(path, '\\');
            strcpy(city_name, base + 1);
            *strrchr(city_name, '.') = '\0';
        }
        reset_main_window();
    } else {
        strcpy(path, filename);
    }

    fh = dos_create(path);
    if (fh < 0) {
        form_alert(1, get_rsc_string(RSTR_SAVE_FAILED));
        return 0;
    }

    graf_mouse(BUSY_BEE, NULL);
    strncpy(cityfile_header.name, city_name, 0x14);
    save_misc_state();
    {   /* gather every section (incl. header) into the staging buffer */
        char *dest = (char *)&cityfile_buf;
        CITY_SECTION *cp;
        for (cp = cityfile_table; cp->nbytes != 0; cp++) {
            memcpy(dest, cp->data, cp->nbytes);
            dest += cp->nbytes;
        }
    }
    nwritten = gemdos(0x40, fh, 0x6a70, &cityfile_buf);  /* Fwrite */
    gemdos(0x3e, fh);                                    /* Fclose */
    graf_mouse(ARROW, NULL);

    if (nwritten != 0x6a70) {
        form_alert(1, get_rsc_string(RSTR_SAVE_FAILED));
        return 0;
    }
    g_city_dirty = NO;
    strcpy(g_city_filename, path);
    menu_enable_item(MENU_SAVE);
    return 1;
}

/* Build a "<cwd>*.<ext>" wildcard path for the file selector. */
void build_fsel_path(path, ext)
char *path;
char *ext;
{
    get_cwd(path);
    strcat(path, "*.");
    strcat(path, ext);
}

/* Split a full path "DRIVE:\DIR\NAME.EXT" into its filename (`name` = everything past the last
   '\' or ':') and a directory wildcard (`dir` = the part up to and including that separator,
   then "*.<ext>").  A path with no '\' or ':' is a bare filename: `name` = path, `dir` left as is. */
void split_path(path, dir, name, ext)
char *path;
char *dir;
char *name;
char *ext;
{
    short i, sep;

    for (i = strlen(path); i != 0 && path[i - 1] != '\\' && path[i - 1] != ':'; i--)
        ;
    if (i == 0) {                          /* no separator: the whole path is the name */
        strcpy(name, path);
        return;
    }
    sep = i;                               /* i = index one past the '\' or ':' */
    strcpy(name, path + sep);
    for (i = 0; i < sep; i++)              /* dir = path up to and including the separator */
        dir[i] = path[i];
    strcpy(dir + sep, "*.");
    strcat(dir, ext);
}

/* Run the GEM file selector for "*.<ext>" files.  `path` is both the seed (an existing path,
   or "") and the result.  Returns YES if the user picked a file - with `path` rebuilt as
   <dir>\<name>.<ext> - or NO on cancel. */
BOOL file_selector(ext, path, title)
char *ext;
char *path;
char *title;
{
    char  ffile[13];        /* selected name (8.3)                     */
    char  fpath[64];        /* directory + "*.ext" wildcard            */
    short fbutton;          /* selector exit button: 0 = cancel        */
    short i, n;

    ffile[0] = '\0';
    fpath[0] = '\0';
    if (path[0] != '\0') {                     /* seed the selector from the given path */
        strupr(path);
        split_path(path, fpath, ffile, ext);
    }
    if (fpath[0] == '\0')                       /* no directory yet: default for this ext */
        build_fsel_path(fpath, ext);

    fsel_exinput(fpath, ffile, &fbutton, title);
    redraw_all_windows();                       /* the selector covered our windows */
    if (fbutton == 0)
        return NO;

    strcpy(path, fpath);                        /* fpath looks like "A:\DIR\*.EXT" */
    for (i = 0; path[i] != '\0' && path[i] != '*'; i++)
        ;
    path[i - 1] = '\0';                         /* drop "*.EXT" and its trailing '\' */
    strcat(path, "\\");
    strcat(path, ffile);                        /* append the chosen file name */

    for (n = strlen(path); n != 0 && path[n - 1] != '.'; n--)   /* locate the extension dot */
        ;
    if (n == 0) {                               /* no '.' : add ".EXT" */
        strcat(path, ".");
        strcat(path, ext);
    } else {
        strcpy(path + n, ext);                  /* force the extension to <ext> */
    }
    return YES;
}

/* Show the scenario picker (custom palette, menu bar hidden) and return the choice. */
SCENARIO_ID select_scenario()
{
    SCENARIO_ID sel;

    xbios(Setpalette, scenario_select_palette);
    menu_bar(g_menu_tree, 0);
    form_dial(FMD_START, 0xa0, 100, 0, 0, 0, 0, 0x140, 200);
    form_dial(FMD_GROW,  0xa0, 100, 0, 0, 0, 0, 0x140, 200);
    objc_draw(dlg_scenario_select, 0, 8, 0, 0, 0x140, 200);
    sel = form_do(dlg_scenario_select, 0) & 0x7fff;
    form_dial(FMD_SHRINK, 0xa0, 100, 0, 0, 0, 0, 0x140, 200);
    menu_bar(g_menu_tree, 1);
    form_dial(FMD_FINISH, 0xa0, 100, 0, 0, 0, 0, 0x140, 200);
    obj_deselect(dlg_scenario_select, sel);
    xbios(Setpalette, palette_65c86);
    redraw_all_windows();
    return sel;
}

/* Pick a scenario, load its bundled city file, and play its intro notice. */
SCENARIO_ID load_scenario()
{
    SCENARIO_ID scene = select_scenario();

    if (load_city(scenario_file_table[scene - SCENARIO_DULLSVILLE], scene) == 0)
        return SCENARIO_NONE;

    show_notice(-scene);                                 /* scenario intro (negative MSG) */
    strcpy(g_city_filename + strlen(g_city_filename) - 3, "CTY");   /* save as .CTY, not the scenario */
    g_auto_budget = NO;
    menu_check_item();
    return scene;
}

/* Pack the live runtime state into misc_state ahead of a save.  (The pop fields are stored in a
   rotated order that sim_init_loadcity reads back the same way.)  Frameless C - no LINK frame. */
void pack_misc_state()
{
    misc_state.ext_market   = (short)fp_ftoi(gfloat_ext_market);   /* FFP -> int */
    misc_state.total_pop    = res_pop;
    misc_state.res_pop      = com_pop;
    misc_state.comind_pop   = ind_pop;
    misc_state.res_valve    = g_res_valve;
    misc_state.com_valve    = g_com_valve;
    misc_state.ind_valve    = g_ind_valve;
    misc_state.crime_ramp   = g_crime_ramp;
    misc_state.pollution_ramp = g_pollution_ramp;
    misc_state.landvalue_avg  = g_landvalue_average;
    misc_state.crime_avg    = g_crime_average;
    misc_state.pollution_avg = g_pollution_average;
    misc_state.game_level   = g_game_level;
    misc_state.city_class   = city_class;
    misc_state.city_score   = city_score;
}

/* Copy the live options/clock/funds into misc_state ahead of a save, and refresh the budget
   bar fractions.  Frameless C - no LINK frame. */
void save_misc_state()
{
    misc_state.total_funds   = g_total_funds;
    misc_state.sim_clock     = sim_clock;
    misc_state.auto_bulldoze = g_auto_bulldoze;
    misc_state.auto_budget   = g_auto_budget;
    misc_state.auto_goto     = g_opt_auto_goto;
    misc_state.sound_enabled = g_sound_enabled;
    misc_state.city_tax      = g_city_tax;
    misc_state.sim_speed     = g_sim_speed;
    calc_rci_bar_fractions();
}

/* Restore the options/clock/funds from misc_state after a load, sanitising the tax rate and
   sim speed, and rebuild the funding percentages. */
void load_misc_state()
{
    g_total_funds       = misc_state.total_funds;
    sim_clock           = misc_state.sim_clock;
    g_fire_fund_spent   = fire_fund_cost;
    g_police_fund_spent = police_fund_cost;
    g_road_fund_spent   = road_fund_cost;
    g_auto_bulldoze     = misc_state.auto_bulldoze;
    g_auto_budget       = misc_state.auto_budget;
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

/* If the current city has unsaved changes, ask (Save / Abandon / Cancel) whether it is OK to
   discard it.  Returns YES to proceed (saved or abandoned), NO to cancel. */
BOOL confirm_save()
{
    BOOL result = YES;              /* the original leaves this uninitialised when not dirty */

    if (g_city_dirty != NO) {
        do {
            short choice;
            for (;;) {
                choice = form_alert(1, get_rsc_string(RSTR_ABANDON_CITY));
                if (choice == 1) break;         /* Save */
                if (choice == 2) return YES;     /* Abandon (discard, proceed) */
                if (choice == 3) return NO;      /* Cancel */
            }
        } while (save_city(g_city_filename) == 0);   /* re-prompt until the save succeeds */
        result = YES;
    }
    return result;
}
