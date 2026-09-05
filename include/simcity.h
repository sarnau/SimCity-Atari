/* simcity.h - globals + function prototypes (auto-generated from Ghidra) */
#ifndef SIMCITY_H
#define SIMCITY_H
#include "simcity_types.h"
#include "osbind.h"     /* GEMDOS/BIOS/XBIOS mnemonics: Physbase(), Setpallete(), Random(), Keytbl(), ... */

/* osbind.h defines the OS traps as call-site MACROS - Physbase() expands to xbios(2).  Sozobon is
   K&R, so a macro call has no declared return type and defaults to 16-bit int, truncating every
   32-bit value an OS trap returns: g_screen_base came back as 0x0fffffff and blit_bitmap then
   wrote through it into I/O space (bus error at 0xffff8002).  src/osbind.c already provides real
   long-returning wrappers; undo the macros so callers bind to those instead. */
/* Physbase() had a real body in osbind.c, because the macro's 16-bit return truncated the
   screen base.  Nothing called it - boot.c and gem_init reach the trap directly as xbios(2),
   which is what the original does - so the body, its object and its 14 bytes of TEXT with no
   counterpart in the shipped binary are gone.  The macro from osbind.h stands. */

/* ---- 924 globals ---- */
/* Atari lowmem / ST-hardware cells accessed by absolute address (as in the original).  Macros,
   not extern vars, so each use compiles to a direct absolute load/store - no symbol to define,
   and it sidesteps Sozobon LD (which truncates the output when an object exports absolute equ
   symbols).  See docs/RUNNABLE-BUILD.md and recon/gen_data.py. */
#define nvbls          (*(short *)0x454L)    /* 0x00000454  count of _vblqueue slots */
#define _vblqueue      (*(void **)0x456L)    /* 0x00000456  VBL handler table pointer */
#define conterm        (*(byte *)0x484L)     /* 0x00000484  console attribute bits */
#define vid_sync_mode  (*(byte *)0xFF820AL)  /* 0x00FF820A - ST Shifter sync mode (bit 1 = 50Hz PAL) */
/* The three the sound driver touches directly.  They were only ever Ghidra labels, which meant
   src/asm/sound.s could not be assembled without a running Ghidra to supply their addresses. */
#define psg_select     (*(byte *)0xFF8800L)  /* 0x00FF8800 - YM2149 register select */
#define psg_write      (*(byte *)0xFF8802L)  /* 0x00FF8802 - YM2149 register data   */
#define mfp_gpip       (*(byte *)0xFFFA01L)  /* 0x00FFFA01 - MFP GPIP (bit 7 = mono monitor) */
extern byte snd_tempo_step;   /* 0x000426bc */
extern byte snd_tempo_accum;   /* 0x000426bd */
extern byte psg_toneA_shadow;   /* 0x000428da */
extern byte psg_toneA_hi_shadow;   /* 0x000428db */
extern byte psg_toneB_lo_shadow;   /* 0x000428dc */
extern byte psg_toneB_hi_shadow;   /* 0x000428dd */
extern byte psg_toneC_lo_shadow;   /* 0x000428de */
extern byte psg_toneC_hi_shadow;   /* 0x000428df */
extern byte psg_noise_shadow;   /* 0x000428e0 */
extern byte psg_mixer_shadow;   /* 0x000428e1 */
extern byte psg_volA_shadow;   /* 0x000428e2 */
extern byte psg_volB_shadow;   /* 0x000428e3 */
extern byte psg_volC_shadow;   /* 0x000428e4 */
extern byte g_snd_voice0_tone_hi;   /* 0x000428e8 */
extern byte g_snd_voice0_tone_lo;   /* 0x000428e9 */
extern byte g_snd_voice1_tone_hi;   /* 0x000428ea */
extern byte g_snd_voice1_tone_lo;   /* 0x000428eb */
extern byte g_snd_voice2_tone_hi;   /* 0x000428ec */
extern byte g_snd_voice2_tone_lo;   /* 0x000428ed */
extern byte g_snd_noise_period;   /* 0x000428ee */
extern byte g_snd_voice0_volume;   /* 0x000428f0 */
extern byte g_snd_voice1_volume;   /* 0x000428f1 */
extern byte g_snd_voice2_volume;   /* 0x000428f2 */
extern byte snd_voice0_active;   /* 0x000428f6 */
extern byte snd_voice1_active;   /* 0x000428f7 */
extern byte snd_voice2_active;   /* 0x000428f8 */
extern byte snd_instrument_table[768];   /* 0x00042ca0 */
extern byte snd_pattern_table[174];   /* 0x00042fa0 */
extern byte g_snd_v0_params;   /* 0x0004304e */
extern byte g_snd_v0_env_speed;   /* 0x0004304f */
extern short g_snd_v0_tone_init;   /* 0x00043050 */
extern short g_snd_v0_pitch_slide;   /* 0x00043052 */
extern byte g_snd_v0_mixer_ctrl;   /* 0x00043054 */
extern byte g_snd_v0_detune_flag;   /* 0x00043055 */
extern byte g_snd_v0_pattern_idx;   /* 0x00043058 */
extern byte g_snd_v0_arp_speed;   /* 0x00043059 */
extern byte g_snd_v0_vibrato_speed;   /* 0x0004305b */
extern byte g_snd_v0_env_counter;   /* 0x0004305c */
extern byte g_snd_v0_arp_counter;   /* 0x0004305d */
extern byte g_snd_v0_vibrato_timer;   /* 0x0004305e */
extern char * g_snd_v0_env_loop_ptr;   /* 0x00043060 */
extern char * g_snd_v0_env_ptr;   /* 0x00043064 */
extern byte g_snd_v1_duration;   /* 0x00043068 */
extern byte g_snd_v1_porta_speed;   /* 0x00043069 */
extern byte g_snd_v1_tone_period_hi;   /* 0x0004306a */
extern byte g_snd_v1_tone_period_lo;   /* 0x0004306b */
extern short g_snd_v1_pitch_slide;   /* 0x0004306c */
extern byte g_snd_v1_mixer_flags;   /* 0x0004306e */
extern byte g_snd_v1_transpose_enable;   /* 0x0004306f */
extern byte g_snd_v1_envelope_index;   /* 0x00043072 */
extern byte g_snd_v1_envelope_speed;   /* 0x00043073 */
extern byte g_snd_v1_vibrato_speed;   /* 0x00043075 */
extern byte g_snd_v1_porta_timer;   /* 0x00043076 */
extern byte g_snd_v1_envelope_timer;   /* 0x00043077 */
extern byte g_snd_v1_vibrato_timer;   /* 0x00043078 */
extern char * g_snd_v1_env_loop_ptr;   /* 0x0004307a */
extern char * g_snd_v1_env_ptr;   /* 0x0004307e */
extern byte g_snd_v2_duration;   /* 0x00043082 */
extern byte g_snd_v2_porta_speed;   /* 0x00043083 */
extern byte g_snd_v2_tone_period_hi;   /* 0x00043084 */
extern byte g_snd_v2_tone_period_lo;   /* 0x00043085 */
extern short g_snd_v2_pitch_slide;   /* 0x00043086 */
extern byte g_snd_v2_mixer_flags;   /* 0x00043088 */
extern byte g_snd_v2_transpose_enable;   /* 0x00043089 */
extern byte g_snd_v2_envelope_index;   /* 0x0004308c */
extern byte g_snd_v2_envelope_speed;   /* 0x0004308d */
extern byte g_snd_v2_vibrato_speed;   /* 0x0004308f */
extern byte g_snd_v2_porta_timer;   /* 0x00043090 */
extern byte g_snd_v2_envelope_timer;   /* 0x00043091 */
extern byte g_snd_v2_vibrato_timer;   /* 0x00043092 */
extern char * g_snd_v2_pattern_base;   /* 0x00043094 */
extern void * g_snd_v2_pattern_ptr;   /* 0x00043098 */
extern byte g_snd_voice_noise[3];   /* 0x000430b8 */
extern void * g_linea_base;   /* 0x000430be */
extern short mouse_cursor_form;   /* 0x000430c2 */
extern byte g_fsel_scratch[78];   /* 0x0004328a */
extern ushort title_screen_pixels[20480];   /* 0x00043b84 */
extern ushort selec_pixel_sce[20480];   /* 0x0004dc24 */
extern ushort blit_edge_mask_left[16];   /* 0x00057da4 */
extern ushort edge_mask_right_blit[16];   /* 0x00057dc4 */
extern GRECT g_rect_screen;   /* 0x00057e00 */
extern SIM_SPEED g_sim_speed;   /* 0x00057e64 */
extern long gfloat_ext_market;   /* 0x000580ca */
extern char msg_no_memory[20];   /* 0x00043b26 */
extern char msg_stack_overflow[17];   /* 0x00043b3a */
extern short errno;   /* 0x00043b4c */
extern short argc;   /* 0x00043b4e */
extern char ** argv;   /* 0x00043b50 */
extern void * _base;   /* 0x00043b54 */
extern void * etext;   /* 0x00043b58 */
extern void * edata;   /* 0x00043b5c */
extern void * _end_;   /* 0x00043b60 */
extern short conn_road_tiles[16];   /* 0x0005d0b2 */
extern short conn_rail_tiles[16];   /* 0x0005d0d2 */
extern short conn_wire_tiles[16];   /* 0x0005d0f2 */
extern short tool_cursor_px[17];   /* 0x0005d112 */
extern short g_sim_rng[7];   /* 0x000580ce - simulation RNG state (sim_rand/mix_rand_sim; zones/disasters/sprites) */
extern BUDGET_ROW row_road_budget, row_police_budget, row_fire_budget, row_tax_budget;
extern BUDGET_ROW row_tax_budget;
extern BUDGET_ROW * row_ptrs_budget[4];   /* -> road, police, fire, tax */
extern char default_city_name[12];   /* 0x000582ce */
extern CITY_HEADER header_cityfile;   /* 0x000582da */
extern CITY_SECTION table_cityfile[10];   /* 0x0005835a */
extern BOOL g_auto_bulldoze;   /* 0x0005951c */
extern BOOL g_sound_enabled;   /* 0x0005951e */
extern TILE_TYPE tile_anim_next[956];   /* 0x00059520 */
extern ushort tool_bulldozer_btn_pixels[128];   /* 0x00059c98 */
extern ushort tool_road_btn_pixels[128];   /* 0x00059db8 */
extern ushort tool_power_btn_pixels[128];   /* 0x00059ed8 */
extern ushort tool_rail_btn_pixels[128];   /* 0x00059ff8 */
extern ushort tool_park_btn_pixels[128];   /* 0x0005a118 */
extern ushort residential_btn_pixels_tool[128];   /* 0x0005a238 */
extern ushort comme_btn_pixel_too[128];   /* 0x0005a358 */
extern ushort tool_industrial_btn_pixels[128];   /* 0x0005a478 */
extern ushort polic_btn_pixel_too[128];   /* 0x0005a598 */
extern ushort tool_fire_btn_pixels[128];   /* 0x0005a6b8 */
extern ushort tool_stadium_btn_pixels[128];   /* 0x0005a7d8 */
extern ushort tool_nuclear_btn_pixels[128];   /* 0x0005a8f8 */
extern ushort tool_seaport_btn_pixels[128];   /* 0x0005aa18 */
extern ushort tool_airport_btn_pixels[128];   /* 0x0005ab38 */
extern ushort mainwin_corner_pixels[40];   /* 0x0005ac58 */
extern ushort graph_pixels_rci[544];   /* 0x0005acc8 */
extern IMAGE_DRAW_PARAM rci_graph_param;   /* 0x0005b108 */
extern IMAGE_USERBLK * g_tool_preview_ptrs[17];   /* 0x0005cb28 */
extern OBJECT main_window_tree[22];   /* 0x0005cba8 */
extern TOOL_TYPE g_tool;   /* 0x0005cdba */
extern long tool_cost_table[2][16];   /* 0x0005cf32 */
extern MONEY_CHEAT_STATE g_money_cheat_state;   /* 0x0005ce62 */
extern short g_ticker_pos;   /* 0x0005d134 */
extern MSG_INFO g_msg_table[50];   /* 0x0005d136 */
extern ushort city_form_pixels_mapleg[128];   /* 0x0005dade */
extern ushort power_pixels_mapleg[128];   /* 0x0005dbfe */
extern ushort transport_pixels_mapleg[128];   /* 0x0005dd1e */
extern ushort maple3_pixels[128];   /* 0x0005de3e */
extern ushort traff_pixel_map[128];   /* 0x0005df5e */
extern ushort pollu_pixel_map[128];   /* 0x0005e07e */
extern ushort mapleg_crime_pixels[128];   /* 0x0005e19e */
extern ushort maple2_pixels[128];   /* 0x0005e2be */
extern ushort polic_pixel_map[128];   /* 0x0005e3de */
extern ushort scale_maxmin_pixels_maplegend[560];   /* 0x0005e4fe */
extern ushort scale_posneg_pixels_maplegend[560];   /* 0x0005e95e */
extern MFDB maplegend_scalebar_mfdbs[2];   /* 0x0005edbe */
extern IMAGE_DRAW_PARAM scalebar_param_maplegend;   /* 0x0005ede6 */
extern OBJECT overview_tree_map[14];   /* 0x0005ee26 */
extern MAP_VIEW_MODE g_map_view_mode;   /* 0x0005ef76 */
extern short g_map3_index;   /* 0x0005ef78 */
extern ulong minimap_overlay_masks[2][16];   /* 0x0005f05a */
extern byte cover_glyphs_min[32];   /* 0x0005f0da */
extern ushort population_pixels_graph[128];   /* 0x0005f0fa */
extern ushort graph_crime_pixels[128];   /* 0x0005f21a */
extern ushort commerce_pixels_graph[128];   /* 0x0005f33a */
extern ushort cashflow_pixels_graph[128];   /* 0x0005f45a */
extern ushort graph_industry_pixels[128];   /* 0x0005f57a */
extern ushort pixels_pollution_graph[128];   /* 0x0005f69a */
extern ushort graph_last10yr_pixels[128];   /* 0x0005f7ba */
extern ushort last120yr_pixels_graph[128];   /* 0x0005f8da */
extern OBJECT window_tree_graph[12];   /* 0x0005fa1a */
extern short g_active_obj_graph;   /* 0x0005fb3a */
extern short g_timescale_graph;   /* 0x0005fb3c - 0 = 10-year, 1 = 120-year */
extern COLOR COLOR_ARRAY[6];   /* 0x0005fb88 */
extern ushort line_color_planes[16][4];   /* 0x0005fbe8 - per-colour 4-plane pen masks */
extern short game_palette[16];   /* 0x00065c86 */
extern TILE_IMG g_tile_images[961];   /* 0x00065ca6 */
extern ulong map_icon8_bitmaps[35][8];   /* 0x0006d4c6 - 35 8x8 4-plane minimap glyphs */
extern void * _break;   /* 0x0006d926 */
extern short g_crime_ramp;   /* 0x0006d93a */
extern short g_pollution_ramp;   /* 0x0006d93c */
extern short g_stack_ptr_traffic;   /* 0x0006d93e */
extern short g_traffic_stack_x[31];   /* 0x0006d940 */
extern short g_tra3_y[31];   /* 0x0006d97e */
extern short g_last_drive_dir;   /* 0x0006d9bc */
extern short g_tra2_type;   /* 0x0006d9be */
extern short g_start_x_river;   /* 0x0006d9c0 */
extern short g_riv2_y;   /* 0x0006d9c2 */
extern short g_river_dir;   /* 0x0006d9c4 */
extern short g_dir2_river;   /* 0x0006d9c6 */
extern BOOL g_eval_valid;   /* 0x0006d9d0 */
extern byte g_pop_density[3000];   /* 0x0006d9e6 */
extern byte power_stack_x[3000];   /* 0x0007176c */
extern byte power_stack_y[3000];   /* 0x00072324 */
extern byte bssgap1[4];   /* 0x00072edc */
extern BOOL g_task_quit;   /* 0x00072ee0 */
extern void * g_old_vbl_task;   /* 0x00072ee6 */
extern OBJECT * g_budget_tree;   /* 0x00072f0a */
extern long g_funding_cost_total;   /* 0x00072f0e */
extern BOOL g_map2_shown;   /* 0x00072f12 */
extern long g_title_last_funds;   /* 0x00072f14 */
extern TOOL_STRUCT tool_table[16];   /* 0x0005cfb2 - per-tool build descriptors */
extern short g_tool_map_x;   /* 0x00072f28 */
extern short g_map_y_tool;   /* 0x00072f2a */
extern short g_too2_x;   /* 0x00072f2c */
extern short g_too3_y;   /* 0x00072f2e */
extern short g_ticker_len;   /* 0x00072f30 */
extern char * g_text_ptr_ticker;   /* 0x00072f32 */
extern MSG g_cur2_notice;   /* 0x00072f36 */
extern MSG g_prev_notice_code;   /* 0x00072f38 */
extern MSG g_cur_notice_code;   /* 0x00072f3a */
extern long g_time_notice;   /* 0x00072f3c */
extern short g_queue_len_notice;   /* 0x00072f68 */
extern short g_notice_x;   /* 0x00072f6a */
extern short g_y_notice;   /* 0x00072f6c */
extern short g_clip_xmin;   /* 0x00072f86 */
extern short g_clip_ymin;   /* 0x00072f88 */
extern short g_clip_xmax;   /* 0x00072f8a */
extern short g_clip_ymax;   /* 0x00072f8c */
extern byte * g_lzss_src;   /* 0x00072f8e */
extern short g_lzss_avail;   /* 0x00072f92 */
extern short g_lzss_state;   /* 0x00072f94 */
extern short g_lzss_ring_pos;   /* 0x00072f96 */
extern short g_lzss_flags;   /* 0x00072f98 */
extern short g_lzss_match_char;   /* 0x00072f9a */
extern short g_lzss_match_len;   /* 0x00072f9c */
extern short g_buffile_handle;   /* 0x00072f9e */
extern short g_dist_sprite;   /* 0x00072fa0 */
extern short g_cycle_sprite;   /* 0x00072fa2 */
extern short g_plane_dest_x;   /* 0x00072fa4 */
extern short g_pla2_y;   /* 0x00072fa6 */
extern short g_hel2_x;   /* 0x00072fa8 */
extern short g_home_y_heli;   /* 0x00072faa */
extern short g_heli_count;   /* 0x00072fac */
extern TRAIN_DIR g_train_dir;   /* 0x00072fae */
extern short g_monster_count;   /* 0x00072fb0 */
extern short g_mon2_x;   /* 0x00072fb4 */
extern short g_mon3_y;   /* 0x00072fb6 */
extern short g_mon5_x;   /* 0x00072fb8 */
extern short g_mon6_y;   /* 0x00072fba */
extern BOOL  g_mon4_flag;   /* 0x00072fbc */
extern short g_hel3_cooldown;   /* 0x00072fbe */
extern short g_mon7_count;   /* 0x00072fc0 */
extern short g_shi2_count;   /* 0x00072fc2 */
extern short g_tornado_count;   /* 0x00072fc4 */
extern SPRITE_DIR8 g_avoid_dir_ship;   /* 0x00072fc6 */
extern short g_ship_count;   /* 0x00072fc8 */
extern SPRITE_DIR8 g_new_dir_ship;   /* 0x00072fca */
extern OBJECT * g_menu_tree;   /* 0x0007300c */
extern char g_filename_city[82];   /* 0x00073010 */
extern BOOL g_aut2_budget;   /* 0x00073062 */
extern WINDOW g_window_table[4];   /* 0x00073064 */
extern short gl_vdi_handle;   /* 0x000730e4 */
extern short g_apid;   /* 0x000730e6 */
extern GRECT g_desk_area;   /* 0x000730e8 */
extern GRECT g_dialog_grow_rect;   /* 0x000730f0 */
extern short g_ev_key;   /* 0x000730f8 */
extern short g_ev_clicks;   /* 0x000730fa */
extern short g_ev_kstate;   /* 0x000730fc */
extern short g_ev_mbutton;   /* 0x000730fe */
extern short g_ev_mouse_x;   /* 0x00073100 */
extern short g_mouse_y_ev;   /* 0x00073102 */
extern BOOL g_is_pal;   /* 0x00073104 */
extern long g_vbl_ticks;   /* 0x00073106 */
extern void * g_screen_base;   /* 0x0007310a */
extern byte bssgap2[808];   /* 0x0007310e */
extern char g_cwd_path[82];   /* 0x000734a8 */
extern short g_main_task_id;   /* 0x000734fa */
extern short g_sim_task_id;   /* 0x000734fc */
extern BOOL g_return_to_title;   /* 0x000734fe */
extern unsigned char * g_key_caps_table;   /* 0x00073500 */
extern void * image_table_protection[12];   /* 0x00073504 */
extern char g_win_title_main[40];   /* 0x00073534 */
extern char g_map_win_title[20];   /* 0x0007355c */
extern char g_win2_title[20];   /* 0x00073570 */
extern BOOL  g_census_changed;   /* 0x00073584 */
extern SIM_CTRL sim_reinit_request;   /* 0x0007358a */
extern long sim_clock;   /* 0x0007358c */
extern short g_city_tax;   /* 0x00073590 */
extern short g_tax_rate_accum;   /* 0x00073592 - sum of g_city_tax over the tax cycle; /48 = avg rate */
extern BOOL g_new_map_flags[11];   /* 0x00073594 */
extern short total_pop_census;   /* 0x000735aa */
extern TILE_TYPE * map_col_ptrs[120];   /* 0x000735ac */
extern short sim_x;   /* 0x0007378c */
extern short sim_y;   /* 0x0007378e */
extern TILE_TYPE g_cur_tile_raw;   /* 0x00073790 */
extern byte * densi_ptrs_tra[60];   /* 0x00073792 */
extern short g_rate_of_growth[15][13];   /* 0x00073882 */
extern short hist_res[240];   /* 0x00073a08 */
extern short hist_com[240];   /* 0x00073be8 */
extern short hist_ind[240];   /* 0x00073dc8 */
extern short hist_crime[240];   /* 0x00073fa8 */
extern short hist_pollution[240];   /* 0x00074188 */
extern short hist_money[240];   /* 0x00074368 */
extern short g_res_valve;   /* 0x00074548 */
extern short g_com_valve;   /* 0x0007454a */
extern short g_ind_valve;   /* 0x0007454c */
extern BOOL g_res_cap;   /* 0x0007454e */
extern BOOL g_com_cap;   /* 0x00074550 */
extern BOOL g_ind_cap;   /* 0x00074552 */
extern SCENARIO_ID g_event_disaster;   /* 0x00074554 */
extern SCENARIO_ID g_sce2_active;   /* 0x00074556 */
extern short power_stack_num;   /* 0x00074558 */
extern CITY_MISC misc_state;   /* 0x0007455a */
extern short res_pop;   /* 0x0007464a */
extern short com_pop;   /* 0x0007464c */
extern short ind_pop;   /* 0x0007464e */
extern short g_landvalue_average;   /* 0x00074650 */
extern short g_average_crime;   /* 0x00074652 */
extern short g_pol3_average;   /* 0x00074654 */
extern GAME_LEVEL g_game_level;   /* 0x00074656 */
extern short city_class;   /* 0x00074658 */
extern short city_score;   /* 0x0007465a */
extern short g_power_map[800];   /* 0x0007465c */
extern short road_effect;   /* 0x00074c9c */
extern short fire_effect;   /* 0x00074c9e */
extern short police_effect;   /* 0x00074ca0 */
extern BOOL  budget_pending;   /* 0x00074ca2 */
extern BOOL  census_busy;   /* 0x00074ca4 */
extern long g_tax_fund;   /* 0x00074ca6 */
extern SCENARIO_ID g_scenario_id;   /* 0x00074caa */
extern short g_disaster_wait;   /* 0x00074cac */
extern short g_score_wait;   /* 0x00074cae */
extern short g_rci_valves_changed;   /* 0x00074cb2 */
extern short fire_count;   /* 0x00074cb4 */
extern short road_total;   /* 0x00074cb6 */
extern short rail_total;   /* 0x00074cb8 */
extern short zone_count_res;   /* 0x00074cba */
extern short com_zone_count;   /* 0x00074cbc */
extern short ind_zone_count;   /* 0x00074cbe */
extern short church_count;   /* 0x00074cc0 */
extern short hospital_count;   /* 0x00074cc2 */
extern short station_count_police;   /* 0x00074cc4 */
extern short fire_station_count;   /* 0x00074cc6 */
extern short stadium_count;   /* 0x00074cc8 */
extern short coal_plant_count;   /* 0x00074cca */
extern short nuclear_plant_count;   /* 0x00074ccc */
extern short seaport_count;   /* 0x00074cce */
extern short airport_count;   /* 0x00074cd0 */
extern short g_fire_map[15][13];   /* 0x00074cd2 */
extern short g_police_map[15][13];   /* 0x00074e58 */
extern short g_res_10yr_max_hist;   /* 0x00074fde */
extern short g_com_10yr_max_hist;   /* 0x00074fe0 */
extern short g_ind_10yr_max_hist;   /* 0x00074fe2 */
extern short g_hist_10yr_max;   /* 0x00074fe4 */
extern short g_cash_flow;   /* 0x00074fe6 */
extern BOOL  g_changed_x74fe8_census;   /* 0x00074fe8 */
extern short g_need_church;   /* 0x00074fea */
extern short g_hospital_need;   /* 0x00074fec */
extern short g_res_hist_max_120yr;   /* 0x00074fee */
extern short g_com_hist_max_120yr;   /* 0x00074ff0 */
extern short g_ind_hist_max_120yr;   /* 0x00074ff2 */
extern short g_max_120yr_hist;   /* 0x00074ff4 */
extern long fund_cost_police;   /* 0x00074ff6 */
extern long fire_fund_cost;   /* 0x00074ffa */
extern long road_fund_cost;   /* 0x00074ffe */
extern long g_road_fund_spent;   /* 0x00075002 */
extern long g_pol2_spent;   /* 0x00075006 */
extern long g_fund_spent_fire;   /* 0x0007500a */
extern long g_tot2_count;   /* 0x0007500e */
extern long g_zone_count_powered;   /* 0x00075012 */
extern TILE_TYPE cur_tile;   /* 0x00075016 */
extern short g_frame_sprite[9];   /* 0x00075018 */
extern DISASTER_REQ disaster_request;   /* 0x0007502a */
extern short g_quake_key_count;   /* 0x0007502c */
extern short g_flood_timer;   /* 0x0007502e */
extern BOOL g_disabled_disasters;   /* 0x00075030 */
extern PROTECT_STATE failed_flag_protect;   /* 0x00075032 */
extern BOOL  g_earthquake_shake;   /* 0x00075034 */
extern short g_x_city_center;   /* 0x00075036 */
extern short g_x_message;   /* 0x00075038 */
extern short g_cit2_y;   /* 0x0007503a */
extern short g_y_message;   /* 0x0007503c */
extern short g_x_sprite[9];   /* 0x0007503e */
extern short g_y_sprite[9];   /* 0x00075050 */
extern short g_chopper_dest_x;   /* 0x00075062 */
extern short g_dest_y_chopper;   /* 0x00075064 */
extern short g_gen_x;   /* 0x00075066 */
extern short g_gen_y;   /* 0x00075068 */
extern BOOL g_dirty_city;   /* 0x0007506a */
extern MSG g_message;   /* 0x0007506e */
extern byte * pop_density_ptrs[60];   /* 0x00075070 */
extern byte * pollution_ptrs[60];   /* 0x00075160 */
extern byte * land_value_ptrs[60];   /* 0x00075250 */
extern byte * crime_ptrs[60];   /* 0x00075340 */
extern byte * g_terrain_ptrs[30];   /* 0x00075430 */
extern short g_polmap_view[15][13];   /* 0x000754a8 */
extern short g_fir2_view[15][13];   /* 0x0007562e */
extern short g_com_rate_map[15][13];   /* 0x000757b4 */
extern short average_traffic;   /* 0x0007593c */
extern short score_delta_city;   /* 0x0007593e */
extern byte bssgap3[2];   /* 0x00075940 */
extern short votes_yes;   /* 0x00075942 */
extern short votes_no;   /* 0x00075944 */
extern short g_table_problem[10];   /* 0x00075946 */
extern short g_votes_problem[10];   /* 0x0007595a */
extern short g_problem_order[4];   /* 0x0007596e */
extern long city_pop;   /* 0x00075976 */
extern long pop_delta_city;   /* 0x0007597a */
extern long city_assessed_value;   /* 0x0007597e */
extern short g_center_x;   /* 0x00075984 */
extern short g_y_center;   /* 0x00075986 */
extern short g_max_pol_x;   /* 0x00075988 */
extern short g_max_pol_y;   /* 0x0007598a */
extern byte * tem2_ptrs_map[60];   /* 0x0007598c */
extern byte * map_tem_ptrs[60];   /* 0x00075a7c */
extern byte * terrain_mem_ptrs[30];   /* 0x00075b6c */
extern CITY_BUF cityfile_buf;   /* 0x00075be4 */
extern TILE_TYPE sim_map[12000];   /* 0x0007c654 */
extern byte bssgap4[20];   /* 0x00082414 */
extern TASK task_tcb_array[5];   /* 0x00082428 */
extern TASK_TIMER task_timer_table[5];   /* 0x00082478 */
extern long task_stack_top;   /* 0x000824a0 */
extern TASK * g_current_task;   /* 0x000824a8 */
extern TASK * task_next_ptr;   /* 0x000824ac */
extern short task_count;   /* 0x000824b0 */
extern long g_total_funds;   /* 0x000824b2 */
extern char city_name[22];   /* 0x000824b6 */
/* The map-view rect {col,row,w,h} - one array because the code reads all four through
   &g_map_cursor (draw_map_tile takes it as a rect; edit_window.c casts it to GRECT*), so they
   must be adjacent and in this order.  See the note in data_bss.c.  The array name is kept
   collision-free at 7 significant chars so the linker can never merge it. */
extern GRECT g_mvrect;       /* 0x000824cc */
#define g_map_cursor  g_mvrect.g_x   /* 0x000824cc - view origin column */
#define g_map_view_y  g_mvrect.g_y   /* 0x000824ce - view origin row    */
#define g_map_view_w  g_mvrect.g_w   /* 0x000824d0 - view width  (tiles) */
#define g_map_view_h  g_mvrect.g_h   /* 0x000824d2 - view height (tiles) */
extern BOOL g_opt_auto_goto;   /* 0x000824d4 */
extern BOOL g_opt_bg_window_update;   /* 0x000824d6 */
extern ushort g_map_offscreen[9728];   /* 0x000824d8 */
extern BOOL g_view_box_drawn;   /* 0x000870da */
extern char g_mes2_text[50];   /* 0x000870dc */
extern GRECT g_win0_clip_rect;   /* 0x0008710e */
extern GRECT g_vie2_rect;   /* 0x00087116 */
extern GRECT g_win1_clip_rect;   /* 0x0008711e */
extern GRECT g_clipwin2_rect;   /* 0x00087126 */
extern BOOL g_box_drawn_cursor;   /* 0x0008712e */
extern GRECT g_box_rect_cursor;   /* 0x00087130 */
extern MINIMAP_ROW g_minimap_bitmap[108];   /* 0x00087138 */
extern byte g_graph_bitmap[5120];   /* 0x00088c38 */

/* ---- 500 function prototypes ---- */
void _start();   /* 0x30000 */
long gemdos();   /* 0x300ba */
long bios();   /* 0x300c4 */
long xbios();   /* 0x300ce */
int bdos();   /* 0x300d8 */
void chkstk();   /* 0x300f0 */
short run_title_screen();   /* 0x3012c */
SCENARIO_ID select_scenario();   /* 0x30232 */
SCENARIO_ID load_scenario();   /* 0x30348 */
void obj_set_state();   /* 0x303c6 */
void obj_clr_state();   /* 0x303e4 */
short obj_select();   /* 0x30404 */
short obj_deselect();   /* 0x3041c */
BOOL is_selected_obj();   /* 0x30434 */
short obj_is_enabled();   /* 0x3045a */
void obj_calc_offset();   /* 0x30480 */
void obj_draw1();   /* 0x304d2 */
void obj_toggle_redraw();   /* 0x30506 */
void obj_check_selected();   /* 0x30532 */
void check_deselected_obj();   /* 0x3055c */
short obj_get_next();   /* 0x30586 */
short menu_enable_item();   /* 0x305d6 */
short menu_disable_item();   /* 0x305f2 */
void draw_tree_obj();   /* 0x3060e */
short run_centered_dialog();   /* 0x3068a */
void xywh_to_corners();   /* 0x3078e */
void set_clip();   /* 0x307be */
char * rsc_string_get();   /* 0x307e6 */
void * get_spec_obj();   /* 0x30806 */
OBJECT * get_tree();   /* 0x30828 */
void * get_rsc_image();   /* 0x30844 */
void draw_window_object();   /* 0x30864 */
void win_get();   /* 0x308c8 */
void win_set();   /* 0x30900 */
short win_calc();   /* 0x30938 */
void calc_window_work_area();   /* 0x3096e */
WINDOW_ID win_find_by_handle();   /* 0x30a44 */
WINDOW_ID get_top_window();   /* 0x30a7c */
int create_window();   /* 0x30aae */
void delete_window();   /* 0x30be6 */
void open_window();   /* 0x30c2e */
void close_window();   /* 0x30ca4 */
void redraw_window();   /* 0x30d0a */
void all_windows_redraw();   /* 0x30dde */
short ud_draw_image();   /* 0x30e2a */
short dos_open();   /* 0x311bc */
short dos_create();   /* 0x311f4 */
short file_error_alert();   /* 0x3122c */
BOOL file_selector();   /* 0x31262 */
void split_path();   /* 0x31382 */
void build_fsel_path();   /* 0x31426 */
void get_cwd();   /* 0x31458 */
short obj_is_visible();   /* 0x314a0 */
void find_selected_radio();   /* 0x314e6 */
short dialo_key_han();   /* 0x31546 */
BOOL wait_event();   /* 0x315fa */
BOOL form_object_handle();   /* 0x316b8 */
short run_window_dialog();   /* 0x31764 */
short sprite_rand();   /* 0x31974 */
short mapgen_rand();   /* 0x3197e */
short sim_rand();   /* 0x31988 */
short mix_rand_sim();   /* 0x319cc - g_sim_rng additive step, folds entropy into d0 (no scale) */
BOOL rc_intersect();   /* 0x319e6 */
BOOL rect_equal();   /* 0x31a44 */
BOOL in_map_bounds();   /* 0x31a58 */
char * strrchr();   /* 0x31a6c */
char * strncpy();   /* 0x31a8a */
char * strupr();   /* 0x31aa4 */
char * strcat();   /* 0x31ac6 */
short strlen();   /* 0x31adc */
char * strcpy();   /* 0x31aee */
char * memset();   /* 0x31afe */
void memsetw();   /* 0x31b16 */
char * memcpy();   /* 0x31b3a */
long ldiv();   /* 0x31b7e */
long lmul();   /* 0x31ba2 */
long lrem();   /* 0x31bc4 */
ulong ldivu();   /* 0x31be2 */
ulong lmulu();   /* 0x31bee */
ulong lremu();   /* 0x31bfa */
long i_lmul();   /* 0x31c08 */
ulonglong i_ldiv();   /* 0x31c24 */
void blit_bitmap();   /* 0x31cc2 */
APP_INIT_STATE gem_init();   /* 0x32254 */
APP_INIT_STATE app_shutdown();   /* 0x325ca */
void mainloop();   /* 0x32686 */
void main_task();   /* 0x326f4 */
void main();   /* 0x3272c */
void sim_task();   /* 0x327ec */
void do_sim_init();   /* 0x32b3a */
void sim_control();   /* 0x32b9c */
void init_power_scan();   /* 0x32bf0 */
void decay_traffic();   /* 0x32c50 */
void decay_rate_of_growth();   /* 0x32cac */
void sim_init_newcity();   /* 0x32d22 */
void init_loadcity_sim();   /* 0x32e1c */
void init_funding_levels();   /* 0x32fb0 */
void init_scenario();   /* 0x32ffa */
void pack_misc_state();   /* 0x33064 */
void sim_frame();   /* 0x33106 */
void sim_reset_counters();   /* 0x339b4 */
void history_10yr_update();   /* 0x33a72 */
void histo_120yr_upd();   /* 0x33d38 */
void collect_tax();   /* 0x33f00 */
void map_scan();   /* 0x341ac */
void do_rail();   /* 0x342e4 */
void do_rad_tile();   /* 0x343a0 */
short move_sim_pos();   /* 0x343d4 - 1 if the cursor moved, 0 if clamped at an edge */
void do_disasters();   /* 0x34478 */
void do_scenario_disaster();   /* 0x345ca */
void make_meltdown();   /* 0x346fc */
void make_earthquake();   /* 0x3473c */
void make_explosion();   /* 0x34806 */
void make_fire();   /* 0x34896 */
void start_fire();   /* 0x34928 */
BOOL is_vulnerable_tile();   /* 0x349c4 */
void make_flood();   /* 0x349fe */
void do_flood();   /* 0x34b30 */
short make_traffic();   /* 0x34c3a */
short scan_traffic();   /* 0x34c9c */
void push_pos();   /* 0x34d7a */
void pull_pos();   /* 0x34dae */
short find_perimeter_road();   /* 0x34de2 */
short try_drive();   /* 0x34e76 */
short try_go();   /* 0x34eca */
TILE_TYPE get_from_map();   /* 0x34f48 */
short drive_done();   /* 0x35052 */
short road_test();   /* 0x350a0 */
void terra_gen();   /* 0x350da */
void make_island();   /* 0x35122 */
void make_lakes();   /* 0x3521e */
void set_river_start();   /* 0x352ce */
void do_trees();   /* 0x3530e */
void tree_splash();   /* 0x3535c */
void river_smooth();   /* 0x35406 */
void trees_smooth();   /* 0x354e8 */
void do_rivers();   /* 0x355e0 */
void do_big_river();   /* 0x3565a */
void do_small_river();   /* 0x356d8 */
void move_river_pos();   /* 0x35754 */
void plot_big_river();   /* 0x35798 */
void plot_small_river();   /* 0x357ca */
int  put_river_tile();   /* 0x357fc */
short rand_min2();   /* 0x35896 */
void compute_history_scale();   /* 0x358ce */
void reset_sim_state();   /* 0x35b3c */
void detect_city_problems();   /* 0x35cb4 */
void announce_city_growth();   /* 0x36054 */
void check_scenario_result();   /* 0x36140 */
short send_message();   /* 0x3625c */
void set_message();   /* 0x3627a */
void messa_once_sen();   /* 0x3628a */
void messa_at_sen();   /* 0x362ae */
void city_evaluation();   /* 0x362d4 */
void eval_init();   /* 0x36314 */
void city_value_calc();   /* 0x36378 */
void calc_city_pop();   /* 0x3641c */
void eval_problems();   /* 0x364d4 */
void vote_problems();   /* 0x365e4 */
short calc_traffic_average();   /* 0x3664a */
int calc_unemployment();   /* 0x366d2 */
int get_fire_rate();   /* 0x3675e */
void calc_2_score();   /* 0x36788 */
void eval_vote();   /* 0x36b20 */
void effect_smooth_police();   /* 0x36b62 */
void growth_rate_scan();   /* 0x36b92 */
int get_t2_population();   /* 0x36cea */
void landvalue_scan_pollution();   /* 0x36d44 */
short tile_pollution_get();   /* 0x37006 */
int dist_to_center();   /* 0x3706e */
void crime_scan();   /* 0x370dc */
void map_smooth_pollution();   /* 0x371e4 */
void smooth_map();   /* 0x372c8 */
void map2_smooth();   /* 0x373a8 */
void coverage_map_smooth();   /* 0x37488 */
void polic_map_smo();   /* 0x37574 */
void calc_com_rate();   /* 0x37660 */
void init_map_pointers();   /* 0x376f6 */
void process_map_tile();   /* 0x3783e */
void do_service_zone();   /* 0x378b0 */
void draw_ind_smoke();   /* 0x37954 */
void do_industrial();   /* 0x37bac */
void do_commercial();   /* 0x37cae */
void road_tile_do();   /* 0x37db0 */
void set_road_traffic_tile();   /* 0x37ef8 */
short eval_land_value();   /* 0x37f2c - land-value class 0..3 */
void grow_residential();   /* 0x37fa2 */
void plop_com_zone();   /* 0x38060 */
void plop_ind_zone();   /* 0x380ba */
void adjust_rog();   /* 0x380da */
void build_zone();   /* 0x3811a */
void do_com_out();   /* 0x382fa */
void do_ind_out();   /* 0x3833e */
short res_tile_density();   /* 0x38382 */
short pop_level_com();   /* 0x383a2 */
short ind_p2_level();   /* 0x383ce */
void eval_lot();   /* 0x383f6 */
void res_plop();   /* 0x384e2 */
void com_plop();   /* 0x38504 */
void ind_plop();   /* 0x38526 */
short lot_tile_eval();   /* 0x38548 */
short drop_service_effect();   /* 0x3860a */
short eval_residential();   /* 0x38722 */
short eval_commercial();   /* 0x387a8 */
short industrial_eval();   /* 0x387e0 */
int res_zone_pop();   /* 0x387f6 */
BOOL is_residential_tile();   /* 0x38866 */
BOOL is_commercial_tile();   /* 0x38884 */
BOOL is_industrial_tile();   /* 0x388a2 */
short updat6_power();   /* 0x388c0 */
void pop_density_scan();   /* 0x38910 */
void push_power_stack();   /* 0x38afc */
void set_power_bit();   /* 0x38b30 */
short check_power();   /* 0x38b5c */
short get_power_bit();   /* 0x38baa */
void road_do();   /* 0x38be2 */
short do_bridge();   /* 0x38d30 */
int to_sprite_dist();   /* 0x390c0 */
void do_fire();   /* 0x3910e */
void fire_zone();   /* 0x39264 */
void do_special_zone();   /* 0x39308 */
void draw_stadium_tiles();   /* 0x396b0 */
void gen_airport_sprites();   /* 0x39740 */
void special_anim_tiles_draw();   /* 0x3978c */
void do_meltdown();   /* 0x39802 */
void draw_zone_area();   /* 0x3993a */
void request_loadcity_sim();    /* 0x399ba */
void reque_newci_sim();    /* 0x399dc */
void sim_request_pause();    /* 0x399fe */
void sched_timer_task();   /* 0x39a3c */
short task_create();   /* 0x39a74 */
short task_current_task_index();   /* 0x39b1a */
TASK * task_park();   /* 0x39b3e */
TASK * task_activate();   /* 0x39bac */
void task_vbl_tick();   /* 0x39be8 */
void * vbl_install_task();   /* 0x39c14 */
void task_scheduler();   /* 0x39da2 */
void task_init();   /* 0x39df2 */
void task_shutdown();   /* 0x39e72 */
void task_yield_l();   /* 0x39e7c - the real asm entry; takes a LONG ticks */
/* task_yield_l's `ticks` is a LONG (asm src/asm/sched.s reads it long, forwards to task_park).
 * Sozobon hcc is K&R and does NOT coerce int->long at a call, so a bare task_yield(2) would push
 * only 16 bits and the callee would read a garbage 32-bit delay (countdown = ticks<<16 | junk,
 * a huge value the VBL decrement never drives below 1 -> the scheduler never wakes the task).
 * This macro casts every call to long in one place.  It routes through the distinctly-named asm
 * entry task_yield_l (not `task_yield`) because Sozobon's cpp mis-handles a self-referential macro
 * (it recurses to OOM) and hcc rejects the `(task_yield)(...)` parenthesised-designator workaround. */
#define task_yield(ticks)   task_yield_l((long)(ticks))
short task_resume();   /* 0x39ea6 */
void * task_get_stack_ptr();   /* 0x39ed4 */
void init_rci_demand();   /* 0x39ee4 */
void calc_demand_fraction();   /* 0x39f0c */
void calc_rci_percent();   /* 0x39f5a */
void rci_bar_fractions_calc();   /* 0x39faa */
void row_update_budget();   /* 0x39fe2 */
void draw_budget_balance();   /* 0x3a084 */
void setup_budget_dialog();   /* 0x3a11c */
void calc_budget_funding();   /* 0x3a27a */
void event2_wait();   /* 0x3a582 */
void new_city_dialog();   /* 0x3a7c4 */
void start_new_city();   /* 0x3a8c4 */
void load_misc_state();   /* 0x3a99e */
void save_misc_state();   /* 0x3aa5c */
BOOL confirm_save();   /* 0x3aab4 */
int load_city();   /* 0x3ab04 */
short save_city();   /* 0x3ad8a */
uint toupper();   /* 0x3afba */
long atol();   /* 0x3afe0 */
short strnicmp();   /* 0x3b04e */
void copy_protection_check_task();   /* 0x3b098 */
void protection_answer();   /* 0x3b32a */
void menu_select_handle();   /* 0x3b3d0 */
void menu_check_item();   /* 0x3b7d8 */
void animate_tiles();   /* 0x3b86a */
void draw_map_tile();   /* 0x3b8d0 */
void updat4_title();   /* 0x3b9b2 */
void reset_main_window();   /* 0x3bafa */
void zoom_window();   /* 0x3bb2e */
void map_sliders_update();   /* 0x3bc22 */
void map_scroll_message_handle();   /* 0x3be1c */
void handle_edit_key();   /* 0x3bfd2 */
void draw_rci_graph();   /* 0x3c188 */
void tick_status_messages();   /* 0x3c2da */
void tool_affordability_update();   /* 0x3c308 */
short ask_power_plant_type();   /* 0x3c3aa */
void refresh_window();   /* 0x3c4ac */
void edit_window_loop();   /* 0x3c534 */
void window2_task_refresh();   /* 0x3c81a */
void blink_map_cursor();   /* 0x3ca00 */
void do_pending_budget();   /* 0x3cada */
BOOL menu_title_normal();   /* 0x3cb06 */
BOOL win_message_handle();   /* 0x3cda0 */
void win_event_loop();   /* 0x3ce62 */
void run_evaluation_dialog();   /* 0x3cf72 */
void format_dollars();   /* 0x3d286 */
void money_commas_format();   /* 0x3d2c6 */
void int_rjust_format();     /* 0x3d372 */
short abs();   /* 0x3d3e4 */
BOOL is_auto_bulldozable();   /* 0x3d3fe */
/* do_tool(pos): applies the current build tool (g_tool) at a map position. Reads the 16-byte tool descriptor at tool_table (0x5cfb0)[tool] = {cost, tile id, footprint size @+3, flags @+4, ...}, checks funds (tool_cost_table[tool]) and terrain, auto-bulldozes if needed, stamps the tile(s), and charges the cost. Returns a placement result code. Central handler for all palette + keyboard build actions. */
MSG do_tool();   /* 0x3d438 */
void dialog_interact();   /* 0x3d7a6 */
void zone_borders_connect();   /* 0x3da40 */
short do_bulldoze();   /* 0x3db5c */
void put_rubble();   /* 0x3dc90 */
short get_zone_size();   /* 0x3dd1c */
short zone_origin_offset_get();   /* 0x3dd72 */
void check_afford_funds();   /* 0x3dea8 */
void funds_deduct();   /* 0x3deb4 */
short connect_tile();   /* 0x3deba */
void lay_doze();   /* 0x3df40 */
void conn_tile();   /* 0x3df74 */
void do_roads();   /* 0x3dfbe */
void lay_rail();   /* 0x3e0c6 */
void lay_wire();   /* 0x3e1ce */
void fix_zone();   /* 0x3e2d6 */
void fix_single_tile();   /* 0x3e314 */
uint neutralize_road();   /* 0x3e5ba */
/* connect_tile spend. */
short funds_commit();   /* 0x3e5d4 */
void box_map_view_draw();   /* 0x3e5e2 */
void erase_map_view_box();   /* 0x3e664 */
void draw_editor_cursor_box();   /* 0x3e68e - pt = {x,y} in tiles */
void erase_editor_cursor_box();   /* 0x3e70e */
BOOL rect_to_bounds_clip();   /* 0x3e736 */
void draw_graph();   /* 0x3e79a */
void show_notice();   /* 0x3e930 */
void flush_pending_message();   /* 0x3e98c */
void messa_sen();   /* 0x3e9c6 */
void clear_messages();   /* 0x3ec9a */
void restore_message();   /* 0x3ed04 */
void notice_window_refresh();   /* 0x3ed1e */
void bring_win_to_top();   /* 0x3ed44 */
void recenter_map_view();   /* 0x3ef84 */
void set_map_view_pos();   /* 0x3efd0 */
BOOL timer_expired();   /* 0x3f016 */
void run_zone_query_dialog();   /* 0x3f044 */
QUERY_LEVEL map_overlay_level();   /* 0x3f21e */
void map_window_refresh();   /* 0x3f36c */
void updat5_title();   /* 0x3f38c */
short setup_map_legends();   /* 0x3f40e */
void handl2_click();   /* 0x3f706 */
void maps_window_loop();   /* 0x3f7a6 */
void draw_minimap_base();   /* 0x3f94c */
void transp_minimap_draw();   /* 0x3fa12 */
void power_minimap_draw();   /* 0x3fb12 */
void ovl_minimap_draw();   /* 0x3fc14 */
void cover_minimap_draw();   /* 0x3fca2 */
void icon8_map_draw();   /* 0x3fd12 */
void graphwin_refresh();   /* 0x3fd76 */
void updat2_title();   /* 0x3fd82 */
void updat3_window();   /* 0x3fdfe */
void draw_history_graph();   /* 0x3fe34 */
void graphs_window_loop();   /* 0x401d4 */
void clear_graph_bitmap();   /* 0x40358 */
void set_blit_source();   /* 0x40376 */
void set_line_draw_mode();   /* 0x40390 */
void draw_line();   /* 0x403d6 */
void clip_draw_line();   /* 0x40512 */
void set_graph_clip_rect();   /* 0x40650 */
void decompress_init_lzss();   /* 0x40662 */
long lzss_decompress();   /* 0x406a2 */
short buffile_open();   /* 0x407c6 */
short buffile_read();   /* 0x407f4 */
void buffile_close();   /* 0x4085c */
void move_objects();   /* 0x4086c */
void do_ship_sprite();   /* 0x408da */
BOOL ship_can_turn();   /* 0x40b2e */
void do_monster_sprite();   /* 0x40b7a */
uint do_train_sprite();   /* 0x40e52 */
void do_tornado_sprite();   /* 0x40fd4 */
BOOL is_sprite_off_map();   /* 0x410f0 */
void do_explosion();   /* 0x41128 */
void helic_upd();   /* 0x41210 */
void update_airplane();   /* 0x4134e */
SPRITE_DIR8 get_sprite_dir();   /* 0x41452 */
void do_sprite_crash();   /* 0x414e6 */
int sprit_dist_get();   /* 0x415d0 */
BOOL sprit_colli_che();   /* 0x41620 */
SPRITE_DIR8 turn_toward_dir();   /* 0x416a0 */
void destroy_tile_at();   /* 0x416f8 */
BOOL is_transit_tile();   /* 0x417b6 */
void explosion_at_make();   /* 0x417ec */
BOOL is_rail_tile();   /* 0x41886 */
TILE_TYPE get_tile_at_pixel();   /* 0x418b8 */
void generate_train();   /* 0x41906 */
void make_tornado();   /* 0x4194c */
void helicopter_generate();   /* 0x419b6 */
void airplane_generate();   /* 0x41a38 */
void spawn_monster();   /* 0x41ac2 */
void make_air_crash();   /* 0x41bcc */
void spawn_ship();   /* 0x41c30 */
void sprit_spa();   /* 0x41d34 */
void draw_all_sprites();   /* 0x41d7a */
void sprit_map_marke_dra();   /* 0x41e80 */
void random_init();   /* 0x41fd6 */
void send_disaster_message();   /* 0x42004 */
void set_disaster_message();   /* 0x42048 */
BOOL draw_sprite();   /* 0x42084 - YES if drawn, NO if off-view/clipped-out */
void blit_offscreen();   /* 0x421ba */
void masked_offscreen_blit();   /* 0x42454 */
void play_sfx();   /* 0x42582 */
void play_bulldoze_sound();   /* 0x425ac */
void play_drag_tick_sound();   /* 0x425d4 */
void play_helicopter_sound();   /* 0x425ec */
void sound2_helicopter_play();   /* 0x42614 */
void sound_stop();   /* 0x4262c */
void play_sound();   /* 0x4264e */
short voice_free_sound();   /* 0x4267a */
void sound_vbl();   /* 0x42692 */
void super_silence_sound();   /* 0x426a0 */
void load_dispatch_sound();   /* 0x426ae */
byte sound_player();   /* 0x426c0 */
void snd_silence();   /* 0x42872 */
void load_voice_sound();   /* 0x428fa */
void sequencer_sound();   /* 0x42a4a */
void voice1_update_sound();   /* 0x42a72 */
void voice2_update_sound();   /* 0x42b2c */
void voice3_update_sound();   /* 0x42be6 */
byte sound_lfsr();   /* 0x4309c */
void linea_init();   /* 0x430c4 */
void show_mouse();   /* 0x430ce */
void hide_mouse();   /* 0x430e8 */
short appl_init();   /* 0x43122 */
short appl_exit();   /* 0x4314c */
short appl_read();   /* 0x43158 */
short appl_write();   /* 0x43160 */
short appl_find();   /* 0x43174 */
short appl_tplay();   /* 0x43184 */
short appl_trecord();   /* 0x4318c */
EVNT_MASK evnt_multi();   /* 0x431a0 */
short form_do();   /* 0x431de */
short form_error();   /* 0x431f2 */
short form_dial();   /* 0x431fa */
short form_center();   /* 0x4320a */
short form_alert();   /* 0x43228 */
short fsel_exinput();   /* 0x4323c */
long aes_ctrl();   /* 0x432d8 */
short gem_fsel_dialog();   /* 0x432f2 */
short graf_handle();   /* 0x433de */
short graf_mkstate();   /* 0x433e6 */
short graf_mouse();   /* 0x43400 */
short graf_movebox();   /* 0x43414 */
short graf_growbox();   /* 0x4341c */
short graf_shrinkbox();   /* 0x43424 */
short menu_bar();   /* 0x43434 */
short menu_icheck();   /* 0x4343c */
short menu_ienable();   /* 0x43444 */
short menu_tnormal();   /* 0x4344c */
short menu_text();   /* 0x43460 */
short objc_add();   /* 0x43488 */
short objc_delete();   /* 0x43490 */
short objc_draw();   /* 0x43498 */
short objc_find();   /* 0x434a0 */
short objc_order();   /* 0x434a8 */
short objc_change();   /* 0x434b0 */
void aes_tailA();   /* 0x434b6 */
short objc_offset();   /* 0x434c4 */
short objc_edit();   /* 0x434e6 */
short rsrc_load();   /* 0x43510 */
short rsrc_free();   /* 0x43520 */
void * rsrc_gaddr();   /* 0x4352c */
short wind_create();   /* 0x4356a */
short wind_open();   /* 0x43572 */
short wind_close();   /* 0x4357a */
short wind_delete();   /* 0x43582 */
short wind_set();   /* 0x4358a */
short wind_find();   /* 0x43592 */
short wind_update();   /* 0x4359a */
short wind_new();   /* 0x435a2 */
void aes_tailB();   /* 0x435a8 */
short wind_get();   /* 0x435b2 */
short wind_calc();   /* 0x435d0 */
short aes_call();   /* 0x435ee */
short aes_call2();   /* 0x4362a */
void vdi_1in();   /* 0x43652 */
short vswr_mode();   /* 0x4367c */
short vsl_type();   /* 0x43680 */
void vsl_udsty();   /* 0x43684 */
short vsl_color();   /* 0x43688 */
short vsm_type();   /* 0x4368c */
short vsm_color();   /* 0x43690 */
short vst_rotation();   /* 0x43694 */
short vst_font();   /* 0x43698 */
short vst_color();   /* 0x4369c */
short vst_effects();   /* 0x436a0 */
short vsf_interior();   /* 0x436a4 */
short vsf_style();   /* 0x436a8 */
short vsf_color();   /* 0x436ac */
short vsf_perimeter();   /* 0x436b0 */
void v_opnvwk();   /* 0x436b4 */
void vdi_0in();   /* 0x436f6 */
void v_clsvwk();   /* 0x4370e */
void v_clswk();   /* 0x43712 */
void v_clrwk();   /* 0x43716 */
void v_updwk();   /* 0x4371a */
void vs_clip();   /* 0x4371e */
void vdi_ptsin();   /* 0x4374a */
void v_pline();   /* 0x4376c */
short vdi_ctrl();   /* 0x437fc */
/* The Sozobon FFP entry points, from LIBM.A (fpcmp.o, fpconv.o, fpdiv.o,
   fpadd.o, fpmul.o) - the routines the original links, byte for byte.  FFP
   floats are plain 32-bit values passed and returned as longs, which is how
   these modules spell them; where the original used a C float type instead,
   hcc lowered the operators to these same entry points (see sim_frame).
   fpcmp returns with the condition codes set on the comparison. */
int  fpcmp();    /* 0x4380a */
long fpneg();    /* 0x43826 */
long fpltof();   /* 0x43832 */
long fputof();  /* 0x4386c */
long fpftol();   /* 0x438a0 */
ulong fpftou(); /* 0x438fc */
long fpdiv();    /* 0x4394c */
long fpsub();    /* 0x439d4 */
long fpadd();    /* 0x439da */
long fpmul();    /* 0x43a86 */

#endif
extern BOOL g_cursor_box_blink;   /* referenced from hand-asm - must stay global */
extern byte * g_draw_dst_base;   /* referenced from hand-asm - must stay global */
extern long g_row_bytes_draw;   /* referenced from hand-asm - must stay global */
extern short g_row_shift_draw;   /* referenced from hand-asm - must stay global */
extern short g_mapgen_rng[5];   /* referenced from hand-asm - must stay global */
extern short g_sprite_rng[7];   /* referenced from hand-asm - must stay global */

/* Full tile-words (flags | type) the zones write into the map. */
#define RADAR_STATIC (TILE_CONDUCT | TILE_BURNABLE | RADAR)                            /* 0x62c7 */
#define RADAR_ANIM   (TILE_POWERED | TILE_CONDUCT | TILE_BURNABLE | TILE_ANIM | RADAR0)/* 0xeb40 */
#define FOOTBALL_TOP    (TILE_POWERED | TILE_ANIM | FOOTBALLGAME1)                     /* 0x8ba4 */
#define FOOTBALL_BOTTOM (TILE_POWERED | TILE_ANIM | FOOTBALLGAME2)                     /* 0x8bac */
#define NUKE_ANIM    (TILE_POWERED | TILE_CONDUCT | TILE_ANIM | NUCLEARSWIRL)          /* 0xcbb8 */

/* One cell of an 8x8-tile coverage map (fire/police/rate-of-growth): indexed [block_x][block_y]. */
#define COVERAGE(map, bx, by)  ((map)[bx][by])
#define RADIATION_TILE (TILE_ANIM | RADIOACTIVE)         /* meltdown fallout      */
