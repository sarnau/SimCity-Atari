/*
 * boot.c - Startup, GEM init, new-city, shutdown  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The program
 * bring-up: gem_init opens the AES/VDI, loads SIMCITY.RSC and creates the four windows;
 * main launches the game tasks and runs the scheduler; app_shutdown tears everything down
 * (an unwind ladder keyed by how far init got); mainloop drives the title-screen menu and
 * dispatches New/Load/Scenario.  The title screen and scenario picker themselves are a
 * different original module (frontend.c), and the new-city flow another (cityfile.c).
 * AES/VDI via the GEMFAST wrappers.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Open GEM, load the resource file, open a VDI workstation, and create the four windows.
   Returns GEM_INIT_OK, or the state marking how far it got (app_shutdown unwinds it). */

static OBJECT g_newdesk_object = { -1, -1, -1, 20, 0, 0, (void*)0xf8, 0, 0, 320, 200 };

GRECT g_rect_screen = { 0, 0, 320, 200 };

static short rsc_image_id_table[12] = {
0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11
};


/* Program entry: init GEM, launch the four cooperative tasks, run the scheduler forever,
   then shut down. */
/* 0x7310e, the 808 bytes after g_screen_base that nothing references (see data_bss.c).
   It has to be DEFINED here and not in data_bss.c: LD allocates a common where it is first
   mentioned, an object's own defined symbols come before its references, and an
   unreferenced common in the last object goes to the very end of BSS. */
byte bssgap2[808];
short gl_work_out[57];		/* 0x73436 - the VDI work_out gem_init opens the screen with */
char g_cwd_path[82];		/* 0x734a8 - 82, like g_city_filename; the last two are never written */
short g_main_task_id;
short g_sim_task_id;
BOOL g_return_to_title;
unsigned char * g_key_caps_table;
void * image_table_protection[12];
char g_win_title_main[40];
char g_map_win_title[20];
char g_win2_title[20];

APP_INIT_STATE gem_init()
{

    short work_in[11], dummy;
    register int i;

    g_apid = appl_init();
    if (g_apid == -1)
        return GEM_INIT_ERR_APPL;

    wind_update(BEG_UPDATE);
    graf_mouse(BUSY_BEE, 0L);

    if (rsrc_load("SIMCITY.RSC") == 0) {
        graf_mouse(ARROW, 0L);
        form_alert(1, "[3][Fatal Error !|SIMCITY.RSC|File Not Found][ Abort ]");
        return GEM_INIT_ERR_RSC_LOAD;
    }

    gl_vdi_handle = graf_handle(&dummy, &dummy, &dummy, &dummy);
    for (i = 0; i < 10; i++) work_in[i] = 1;             /* VDI open: default attributes */
    work_in[10] = 2;                                     /* raster coordinate system */
    v_opnvwk(work_in, &gl_vdi_handle, gl_work_out);
    if (gl_vdi_handle == 0)
        return GEM_INIT_ERR_VDI;

    if (gl_work_out[0] > 320 || gl_work_out[1] > 200) {   /* needs the high-res (>=640x400) mode */
        graf_mouse(ARROW, 0L);
        form_alert(1, rsc_string_get(RSTR_LOWRES_ALERT));
        return GEM_INIT_ERR_RESOLUTION;
    }

    vswr_mode(gl_vdi_handle, MD_XOR);                    /* view boxes draw in XOR */
    vsl_color(gl_vdi_handle, COLOR_WHITE);
    g_screen_base = (void *)xbios(2);                    /* Physbase - the original inlines the trap */
    wind_get(0, WF_WORKXYWH, &g_desk_area.g_x, &g_desk_area.g_y, &g_desk_area.g_w, &g_desk_area.g_h);
    g_dialog_grow_rect.g_x = g_desk_area.g_w >> 1;       /* dialogs grow from screen centre */
    g_dialog_grow_rect.g_y = g_desk_area.g_h >> 1;
    g_dialog_grow_rect.g_w = 10;
    g_dialog_grow_rect.g_h = 10;

    /* Main edit window: every gadget except the info line (0xfef). */
    if (create_window(WIN_EDIT,
                      WA_NAME | WA_CLOSER | WA_FULLER | WA_MOVER | WA_SIZER |
                      WA_UPARROW | WA_DNARROW | WA_VSLIDE |
                      WA_LFARROW | WA_RTARROW | WA_HSLIDE,
                      main_window_tree, g_win_title_main) == 0) {
        graf_mouse(ARROW, 0L);
        form_alert(1, rsc_string_get(RSTR_NO_WINDOWS));
        return GEM_INIT_ERR_EDIT_WIN;
    }
    if (create_window(WIN_MAPS, WA_NAME | WA_CLOSER | WA_MOVER,
                      overview_tree_map, g_map_win_title) == 0) {
        graf_mouse(ARROW, 0L);
        form_alert(1, rsc_string_get(RSTR_NO_WINDOWS));
        return GEM_INIT_ERR_MAP_WIN;
    }
    if (create_window(WIN_GRAPHS, WA_NAME | WA_CLOSER | WA_MOVER,
                      window_tree_graph, g_win2_title) == 0) {
        graf_mouse(ARROW, 0L);
        form_alert(1, rsc_string_get(RSTR_NO_WINDOWS));
        return GEM_INIT_ERR_GRAPH_WIN;
    }
    if (create_window(WIN_BUDGET, 0, get_tree(TREE_BUDGET), 0L) == 0) {   /* no gadgets */
        graf_mouse(ARROW, 0L);
        form_alert(1, rsc_string_get(RSTR_NO_WINDOWS));
        return GEM_INIT_ERR_BUDGET_WIN;
    }

    g_menu_tree = get_tree(TREE_MENU);
    wind_set(0, WF_NEWDESK, &g_newdesk_object, 0, 0);    /* install our desktop background */
    graf_mouse(ARROW, 0L);
    wind_update(END_UPDATE);

    {   /* cache the caps-lock key table for the Ctrl+letter shortcuts */
        long keytbl = xbios(16, (char *)-1, (char *)-1, (char *)-1);   /* Keytbl */
        g_key_caps_table = (unsigned char *)((KEYTAB *)keytbl)->capslock;
    }
    for (i = 0; i < 12; i++)                             /* pre-load the copy-protection images */
        image_table_protection[i] = get_rsc_image(rsc_image_id_table[i]);

    return GEM_INIT_OK;
}

/* Unwind whatever gem_init managed to set up (fall-through ladder). */
APP_INIT_STATE app_shutdown(state)
APP_INIT_STATE state;
{
    switch (state) {
    case GEM_INIT_OK:
        wind_set(0, WF_NEWDESK, 0, 0, 0, 0);
        delete_window(WIN_BUDGET);
        /* fall through */
    case GEM_INIT_ERR_BUDGET_WIN:
        delete_window(WIN_GRAPHS);
        /* fall through */
    case GEM_INIT_ERR_GRAPH_WIN:
        delete_window(WIN_MAPS);
        /* fall through */
    case GEM_INIT_ERR_MAP_WIN:
        delete_window(WIN_EDIT);
        /* fall through */
    case GEM_INIT_ERR_EDIT_WIN:
    case GEM_INIT_ERR_RESOLUTION:
        v_clsvwk(gl_vdi_handle);
        /* fall through */
    case GEM_INIT_ERR_VDI:
        rsrc_free();
        /* fall through */
    case GEM_INIT_ERR_RSC_LOAD:
        wind_update(END_UPDATE);
        appl_exit();
        break;
    case GEM_INIT_ERR_APPL:                              /* nothing opened */
        break;
    }
    return state;
}

/* New-city flow: pick difficulty + name, reset the sim, generate fresh terrain (behind
   the "terraforming" progress dialog), and start the clock. */
void mainloop()
{
    BOOL started = NO;
    short choice;

    while (!started) {
        choice = run_title_screen();
        switch (choice) {
        case 1:                                              /* New City */
            start_new_city();
            started = YES;
            break;
        case 2:                                              /* Load City */
            if (load_city(g_filename_city, SCENARIO_NONE) != 0)
                started = YES;
            break;
        case 3:                                              /* Scenario */
            if (load_scenario() != SCENARIO_NONE)
                started = YES;
            break;
        }
    }
}

/* Show the modal title-screen dialog (with its own palette) and return the button the user
   picked (New City = 1 / Load City = 2 / Scenario = 3), with GEM's double-click bit masked. */
void main_task()
{
    g_main_task_id = task_current_task_index();
    while (g_sim_task_id == -1)
        task_yield(2);
    for (;;) {
        g_return_to_title = NO;
        mainloop();
        win_event_loop();
    }
}

/* The outer game-start loop: show the title screen and act on the chosen button, retrying
   until a city is actually up (New always starts one; Load/Scenario must succeed). */
void main()
{
    APP_INIT_STATE state = gem_init();

    if (state == GEM_INIT_OK) {
        init_map_pointers();
        random_init();
        get_cwd(g_cwd_path);
        g_filename_city[0] = '\0';
        task_init();
        task_create(700, TASK_SCHEDULED,  2, main_task);              /* the UI / game task */
        task_create(500, TASK_SCHEDULED,  2, sim_task);               /* the simulation task */
        task_create(500, TASK_SCHEDULED,  2, window2_task_refresh);   /* background window refresh */
        task_create(700, TASK_SCHEDULED, 20, copy_protection_check_task);
        g_sim_task_id = -1;
        g_main_task_id = -1;
        task_scheduler();                                /* runs until quit */
    }
    app_shutdown(state);
}

