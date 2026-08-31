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
 * opens go through dos_open/dos_create and, for scenarios, the dLibs buffile_* layer.
 * load_misc_state / save_misc_state (the 120-scalar block) are assembly.
 */
#include "../include/simcity.h"

/* ---- LZSS decompressor (Haruhiko Okumura variant: 4 KB ring, threshold 2, F=18) -----------
   Reconstruction of decompress_init_lzss @0x40662 and lzss_decompress @0x406a2 - the codec under
   the buffered scenario reader (read_buffile).  A compressed .PSN scenario decodes to the flat
   27248-byte city image (validated against DETROIT/BOSTON/TOKYO/HAMBURG.PSN).

   RESUMABLE coroutine: lzss_decompress emits up to `nbytes` output bytes and PAUSES - saving its
   whole state in the g_lzss_* globals, g_state_lzss being the resume point 0..5 - whenever the
   source runs dry (g_avail_lzss goes negative), so read_buffile can refill g_lzss_src/g_avail_lzss
   from the file and call again to continue the same stream.  The 4 KB ring buffer scratch-reuses
   g_minimap_bitmap (6400 bytes, base 0x87138), exactly as the original.

   Two notes on faithfulness:
   - g_lzss_match_len holds the match READ position (the original's register D2), not a length -
     that is only the Ghidra label.
   - the remaining match count lived in register D5 across calls in the original (it relied on the
     C caller preserving D5); portable C cannot, so it is held in the file-scope lzss_match_left.
     That is the one storage difference from the original; the decoded output is identical. */

#define LZSS_RING  ((byte *)g_minimap_bitmap)   /* 4 KB ring buffer @0x87138 (minimap scratch) */


/* Show the scenario picker (custom palette, menu bar hidden) and return the choice. */
SCENARIO_ID select_scenario()
{
    static IMAGE_DRAW_PARAM scenario_select_param = { { (void*)selec_pixel_sce, 320, 256, 20, 0, 4, 0, 0, 0 }, 0, 0 };

    static IMAGE_USERBLK scenario_select_userblk = { (void*)ud_draw_image, &scenario_select_param };

    static OBJECT dlg_scenario_select[9] = {
    { -1, 1, 8, 24, 0, 0, (void*)&scenario_select_userblk, 0, 0, 320, 200 },
    { 2, -1, -1, 25, 5, 0, (void*)0x1100, 3, 36, 74, 77 },
    { 3, -1, -1, 25, 5, 0, (void*)0x1100, 83, 36, 74, 77 },
    { 4, -1, -1, 25, 5, 0, (void*)0x1100, 163, 36, 74, 77 },
    { 5, -1, -1, 25, 5, 0, (void*)0x1100, 243, 36, 74, 77 },
    { 6, -1, -1, 25, 5, 0, (void*)0x1100, 3, 120, 74, 77 },
    { 7, -1, -1, 25, 5, 0, (void*)0x1100, 83, 120, 74, 77 },
    { 8, -1, -1, 25, 5, 0, (void*)0x1100, 163, 120, 74, 77 },
    { 0, -1, -1, 25, 37, 0, (void*)0x1100, 243, 120, 74, 77 }
};
    static short scenario_select_palette[16] = {
    0x000, 0x005, 0x050, 0x055, 0x500, 0x505, 0x520, 0x555, 0x222, 0x227, 0x272, 0x277, 0x722, 0x727, 0x772, 0x777
};

    SCENARIO_ID sel;

    Setpallete(scenario_select_palette);
    menu_bar(g_menu_tree, 0);
    form_dial(FMD_START, 160, 100, 0, 0, 0, 0, 320, 200);
    form_dial(FMD_GROW,  160, 100, 0, 0, 0, 0, 320, 200);
    objc_draw(dlg_scenario_select, 0, 8, 0, 0, 320, 200);
    sel = form_do(dlg_scenario_select, 0) & 0x7fff;
    form_dial(FMD_SHRINK, 160, 100, 0, 0, 0, 0, 320, 200);
    menu_bar(g_menu_tree, 1);
    form_dial(FMD_FINISH, 160, 100, 0, 0, 0, 0, 320, 200);
    obj_deselect(dlg_scenario_select, sel);
    Setpallete(game_palette);
    all_windows_redraw();
    return sel;
}

/* Pick a scenario, load its bundled city file, and play its intro notice. */
SCENARIO_ID load_scenario()
{
    static char * scenario_file_table[8] = { "dullsvil.psn", "sanfran.psn", "hamburg.psn", "bern.psn", "tokyo.psn", "detroit.psn", "boston.psn", "rio.psn" };

    SCENARIO_ID scene = select_scenario();

    if (load_city(scenario_file_table[scene - SCENARIO_DULLSVILLE], scene) == 0)
        return SCENARIO_NONE;

    show_notice(-scene);                                 /* scenario intro (negative MSG) */
    strcpy(g_filename_city + strlen(g_filename_city) - 3, "CTY");   /* save as .CTY, not the scenario */
    g_aut2_budget = NO;
    menu_check_item();
    return scene;
}

/* Load a city (or, when scene != SCENARIO_NONE, a bundled scenario). Returns 1 on success. */
/* Open `path` as a buffered, LZSS-decompressing input file (used for the bundled scenario
   files).  Returns 1 on success - the GEMDOS handle is kept in g_buffile_handle - else 0. */
BOOL file_selector(ext, path, title)
register char *path;
char *ext;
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
    all_windows_redraw();                       /* the selector covered our windows */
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

/* Read `len` decompressed bytes into `buf`, refilling the staging buffer (g_graph_bitmap, 5000
   bytes at a time via Fread) whenever the LZSS decompressor runs dry.  Returns the number of
   bytes produced (short of `len` only at end-of-file). */
void split_path(path, dir, name, ext)
register char *path;
register char *dir;
register char *name;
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

/* Build a "<cwd>*.<ext>" wildcard path for the file selector. */
void build_fsel_path(path, ext)
char *path;
char *ext;
{
    get_cwd(path);
    strcat(path, "*.");
    strcat(path, ext);
}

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
    misc_state.crime_avg    = g_average_crime;
    misc_state.pollution_avg = g_pol3_average;
    misc_state.game_level   = g_game_level;
    misc_state.city_class   = city_class;
    misc_state.city_score   = city_score;
}

/* Save the current city.  With no name, prompt via the file selector (defaulting to the
   city name, spaces stripped, + ".CTY").  Returns 1 on success. */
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
    BOOL result = YES;              /* the original leaves this uninitialised when not dirty */

    if (g_dirty_city != NO) {
        do {
            short choice;
            for (;;) {
                choice = form_alert(1, rsc_string_get(RSTR_ABANDON_CITY));
                if (choice == 1) break;         /* Save */
                if (choice == 2) return YES;     /* Abandon (discard, proceed) */
                if (choice == 3) return NO;      /* Cancel */
            }
        } while (save_city(g_filename_city) == 0);   /* re-prompt until the save succeeds */
        result = YES;
    }
    return result;
}

/* Run the GEM file selector for "*.<ext>" files.  `path` is both the seed (an existing path,
   or "") and the result.  Returns YES if the user picked a file - with `path` rebuilt as
   <dir>\<name>.<ext> - or NO on cancel. */
int load_city(src_name, scene)
register char *src_name;
SCENARIO_ID scene;
{
    static byte city_file_buffer[27120];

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
        if (file_selector("CTY", filename, rsc_string_get(RSTR_LOAD_FSEL_TITLE)) == NO)
            return 0;
        fh = dos_open(filename);
        if (fh < 1)
            return 0;
    }

    graf_mouse(BUSY_BEE, NULL);
    sim_request_pause();

    if (scene == SCENARIO_NONE) {
        nread = Fread(fh, 0x6a70, &cityfile_buf);
        Fclose(fh);
    } else {
        nread = read_buffile(&cityfile_buf, 0x6a70);     /* the full 27248-byte city record */
        close_buffile();
    }

    if (nread != 0x6a70) {                               /* not a city file / short read */
        form_alert(1, rsc_string_get(RSTR_NOT_CITY_FILE));
        return 0;
    }

    strncpy(city_name, cityfile_buf.name, 20);
    {   /* scatter the data sections (skip [0] = header) out of the staging buffer */
        byte *src = city_file_buffer;
        CITY_SECTION *cp = table_cityfile;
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
    request_loadcity_sim();
    reset_main_window();
    map_window_refresh();
    graphwin_refresh();
    all_windows_redraw();
    strcpy(g_filename_city, filename);
    menu_enable_item(MENU_SAVE);
    graf_mouse(ARROW, NULL);
    return 1;
}

short save_city(filename)
char *filename;
{
    char path[82];
    short fh;
    register long nwritten;

    sound_stop();

    if (filename == NULL || *filename == '\0') {
        if (g_filename_city[0] != '\0') {
            strcpy(path, g_filename_city);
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
        if (file_selector("CTY", path, rsc_string_get(RSTR_SAVE_FSEL_TITLE)) == NO)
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
        form_alert(1, rsc_string_get(RSTR_SAVE_FAILED));
        return 0;
    }

    graf_mouse(BUSY_BEE, NULL);
    strncpy(header_cityfile.name, city_name, 0x14);
    save_misc_state();
    {   /* gather every section (incl. header) into the staging buffer */
        char *dest = (char *)&cityfile_buf;
        CITY_SECTION *cp;
        for (cp = table_cityfile; cp->nbytes != 0; cp++) {
            memcpy(dest, cp->data, cp->nbytes);
            dest += cp->nbytes;
        }
    }
    nwritten = Fwrite(fh, 0x6a70, &cityfile_buf);
    Fclose(fh);
    graf_mouse(ARROW, NULL);

    if (nwritten != 0x6a70) {
        form_alert(1, rsc_string_get(RSTR_SAVE_FAILED));
        return 0;
    }
    g_dirty_city = NO;
    strcpy(g_filename_city, path);
    menu_enable_item(MENU_SAVE);
    return 1;
}

void decompress_init_lzss(src, nbytes)
void *src;
short nbytes;
{
    short i;

    for (i = 0; i < 0xfee; i++)                  /* fill N - F = 4096 - 18 = 4078 bytes with ' ' */
        LZSS_RING[i] = 0x20;
    g_ring_pos_lzss  = 0xfee;
    g_flags_lzss     = 0;
    g_state_lzss     = 0;
    g_lzss_src       = (byte *)src;
    g_avail_lzss     = nbytes;
}

/* Pack the live runtime state into misc_state ahead of a save.  (The pop fields are stored in a
   rotated order that init_loadcity_sim reads back the same way.)  Frameless C - no LINK frame. */
long lzss_decompress(dst, nbytes)
register byte *dst;
int nbytes;
{
    static short lzss_match_left;                    /* remaining match bytes (original: register D5) */
    static short g_lzss_match_char;
    static short g_lzss_match_len;

    long  count = 0;
    uint  flags = (unsigned short)g_flags_lzss;  /* bit-buffer; the 0xFF00 high byte is the counter */
    short r     = g_ring_pos_lzss;               /* ring write position */
    short pos   = g_lzss_match_len;              /* match read position (see note above) */
    short c     = g_lzss_match_char;             /* current byte */
    short left  = lzss_match_left;               /* remaining match count */
    byte *src   = g_lzss_src;

    switch (g_state_lzss) {                       /* resume where the previous call paused */
    case 1: goto need_flag;
    case 2: goto do_literal;
    case 3: goto match_lo;
    case 4: goto match_hi;
    case 5: goto match_next;
    }

  next_bit:                                       /* consume one literal/back-reference flag bit */
    flags = flags >> 1;
    if ((flags & 0x100) == 0) {                   /* 8 bits used up: fetch a fresh flag byte */
      need_flag:
        if (--g_avail_lzss < 0) { g_state_lzss = 1; goto pause; }
        flags = (*src++ & 0xff) | 0xff00;
    }
    if ((flags & 1) == 0) goto match_lo;          /* 1 = literal, 0 = back-reference */

  do_literal:
    if (--g_avail_lzss < 0) { g_state_lzss = 2; goto pause; }
    c = *src++;
    *dst++ = (byte)c;
    LZSS_RING[r] = (byte)c;
    r = (r + 1) & 0xfff;
    count++;
    if (--nbytes == 0) { g_state_lzss = 0; goto pause; }
    goto next_bit;

  match_lo:
    if (--g_avail_lzss < 0) { g_state_lzss = 3; goto pause; }
    pos = *src++ & 0xff;                          /* low 8 bits of the 12-bit position */
  match_hi:
    if (--g_avail_lzss < 0) { g_state_lzss = 4; goto pause; }
    c = *src++ & 0xff;                            /* high nibble -> position, low nibble -> length */
    pos = pos | ((c & 0xf0) << 4);
    left = (c & 0x0f) + 2;                        /* copy left + 1 bytes total */
  match_copy:                                     /* emit one byte from the ring back-reference */
    c = LZSS_RING[pos];
    pos = (pos + 1) & 0xfff;
    *dst++ = (byte)c;
    LZSS_RING[r] = (byte)c;
    r = (r + 1) & 0xfff;
    count++;
    if (--nbytes == 0) { g_state_lzss = 5; goto pause; }
  match_next:                                     /* the original's `dbf D5` point (state-5 resume) */
    if (left-- != 0) goto match_copy;
    goto next_bit;

  pause:
    g_flags_lzss      = (short)flags;
    g_ring_pos_lzss   = r;
    g_lzss_match_len  = pos;
    g_lzss_match_char = c;
    lzss_match_left   = left;
    g_lzss_src        = src;
    return count;
}

/* Copy the live options/clock/funds into misc_state ahead of a save, and refresh the budget
   bar fractions.  Frameless C - no LINK frame. */
short buffile_open(path)
char *path;
{
    g_buffile_handle = Fopen(path, 0);                   /* open for reading */
    if (g_buffile_handle <= 0)
        return 0;
    decompress_init_lzss(g_graph_bitmap, 0);             /* stage compressed data in g_graph_bitmap */
    return 1;
}

/* Restore the options/clock/funds from misc_state after a load, sanitising the tax rate and
   sim speed, and rebuild the funding percentages. */
long read_buffile(buf, len)
register void *buf;
register long len;
{
    register long done = 0;

    if (g_avail_lzss > 0)                                /* decompress what is already staged */
        done = lzss_decompress(buf, (short)len);
    while (done < len) {                                 /* ran dry: refill from the file */
        g_lzss_src = g_graph_bitmap;
        g_avail_lzss = Fread(g_buffile_handle, 0x1388L, g_graph_bitmap);   /* refill: 5000 bytes */
        if (g_avail_lzss <= 0)
            break;                                       /* end of file */
        done += lzss_decompress((char *)buf + done, (short)(len - done));
    }
    return done;
}

/* If the current city has unsaved changes, ask (Save / Abandon / Cancel) whether it is OK to
   discard it.  Returns YES to proceed (saved or abandoned), NO to cancel. */
/* Close the buffered input file. */
void close_buffile()
{
    Fclose(g_buffile_handle);
}
