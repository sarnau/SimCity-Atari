/*
 * frontend.c - Title screen and scenario picker  (Track B reconstruction, Phase 4)
 *
 * One original translation unit, at the very front of TEXT (0x3012c..0x30348), holding the
 * three functions that run before a city exists: the title-screen menu, the scenario picker
 * dialog, and the scenario loader that decompresses a .PSN into the live map.  They were
 * split out of boot.c and cityfile.c because the original keeps them together and apart
 * from both - calls between them are intra-module bsr, calls out of them are jsr, and
 * getting that wrong shifts every instruction after the call.
 *
 * Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

short run_title_screen()
{
    static short title_screen_palette[16] = {
    0x000, 0x777, 0x222, 0x333, 0x444, 0x666, 0x136, 0x246, 0x010, 0x232, 0x421, 0x431, 0x443, 0x650, 0x700, 0x407
};

    static IMAGE_DRAW_PARAM title_screen_param = { { (void*)title_screen_pixels, 320, 256, 20, 0, 4, 0, 0, 0 }, 0, 0 };

    static IMAGE_USERBLK title_screen_userblk = { (void*)ud_draw_image, &title_screen_param };

    static OBJECT dlg_title_screen[4] = {
    { -1, 1, 3, 24, 0, 0, (void*)&title_screen_userblk, 0, 0, 320, 200 },
    { 2, -1, -1, 25, 5, 0, (void*)0x1100, 106, 103, 87, 11 },
    { 3, -1, -1, 25, 5, 0, (void*)0x1100, 64, 123, 87, 11 },
    { 0, -1, -1, 25, 37, 0, (void*)0x1100, 156, 123, 87, 11 }
};

    uint sel;

    Setpallete(title_screen_palette);
    form_dial(FMD_START,  160, 100, 0, 0, 0, 0, 320, 200);
    form_dial(FMD_GROW,   160, 100, 0, 0, 0, 0, 320, 200);
    objc_draw(dlg_title_screen, 0, 8, 0, 0, 320, 200);
    sel = form_do(dlg_title_screen, 0) & 0x7fff;             /* masked once, here */
    form_dial(FMD_SHRINK, 160, 100, 0, 0, 0, 0, 320, 200);
    menu_bar(g_menu_tree, 1);                                     /* restore the game menu bar */
    form_dial(FMD_FINISH, 160, 100, 0, 0, 0, 0, 320, 200);
    obj_deselect(dlg_title_screen, sel);                     /* clear the clicked button's state */
    Setpallete(game_palette);                                /* restore the in-game colours */
    all_windows_redraw();
    return sel;
}
SCENARIO_ID select_scenario()
{
    static short scenario_select_palette[16] = {
    0x000, 0x005, 0x050, 0x055, 0x500, 0x505, 0x520, 0x555, 0x222, 0x227, 0x272, 0x277, 0x722, 0x727, 0x772, 0x777
};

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

    SCENARIO_ID scene;                                   /* -2 */
    short unused[3];                                     /* -8: the original's frame is
                                                            8 bytes and touches only -2 */

    scene = select_scenario();
    if (load_city(scenario_file_table[scene - SCENARIO_DULLSVILLE], scene) != 0) {
        show_notice(-scene);                             /* scenario intro (negative MSG) */
        strcpy(g_filename_city + strlen(g_filename_city) - 3, "CTY");  /* save as .CTY */
        g_aut2_budget = NO;
        menu_check_item();
    } else {
        scene = SCENARIO_NONE;                           /* one return, at the end */
    }
    return scene;
}


/* cross-file: the DATA-segment gap fillers live in data_gaps.c */

/* Atari ST hardware palette words, one 0x0RGB triplet per colour (each nibble a 0..7 channel). */


