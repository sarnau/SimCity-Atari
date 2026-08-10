/* simcity.h - globals + function prototypes (auto-generated from Ghidra) */
#ifndef SIMCITY_H
#define SIMCITY_H
#include "simcity_types.h"

/* ---- 924 globals ---- */
extern long initial_ssp;   /* 0x00000000 */
extern void * initial_pc;   /* 0x00000004 */
extern void * vec_bus_error;   /* 0x00000008 */
extern void * vec_addr_error;   /* 0x0000000c */
extern void * vec_illegal;   /* 0x00000010 */
extern void * vec_div_zero;   /* 0x00000014 */
extern void * vec_chk;   /* 0x00000018 */
extern void * vec_trapv;   /* 0x0000001c */
extern void * vec_privilege;   /* 0x00000020 */
extern void * vec_trace;   /* 0x00000024 */
extern void * vec_line_a;   /* 0x00000028 */
extern void * vec_line_f;   /* 0x0000002c */
extern void * vec_spurious;   /* 0x00000060 */
extern void * vec_autoint1;   /* 0x00000064 */
extern void * vec_hbl;   /* 0x00000068 */
extern void * vec_autoint3;   /* 0x0000006c */
extern void * vec_vbl;   /* 0x00000070 */
extern void * vec_autoint5;   /* 0x00000074 */
extern void * vec_mfp;   /* 0x00000078 */
extern void * vec_autoint7;   /* 0x0000007c */
extern void * vec_trap0;   /* 0x00000080 */
extern void * vec_trap1_gemdos;   /* 0x00000084 */
extern void * vec_trap2_gem;   /* 0x00000088 */
extern void * vec_trap3;   /* 0x0000008c */
extern void * vec_trap13_bios;   /* 0x000000b4 */
extern void * vec_trap14_xbios;   /* 0x000000b8 */
extern void * vec_trap15;   /* 0x000000bc */
extern void * etv_timer;   /* 0x00000400 */
extern void * etv_critic;   /* 0x00000404 */
extern void * etv_term;   /* 0x00000408 */
extern void * etv_xtra;   /* 0x0000040c */
extern long memvalid;   /* 0x00000420 */
extern byte memcntlr;   /* 0x00000424 */
extern long resvalid;   /* 0x00000426 */
extern void * resvector;   /* 0x0000042a */
extern void * phystop;   /* 0x0000042e */
extern void * _membot;   /* 0x00000432 */
extern void * _memtop;   /* 0x00000436 */
extern long memval2;   /* 0x0000043a */
extern short flock;   /* 0x0000043e */
extern short seekrate;   /* 0x00000440 */
extern short _timr_ms;   /* 0x00000442 */
extern short _fverify;   /* 0x00000444 */
extern short _bootdev;   /* 0x00000446 */
extern short palmode;   /* 0x00000448 */
extern byte defshiftmd;   /* 0x0000044a */
extern short sshiftmd;   /* 0x0000044c */
extern void * _v_bas_ad;   /* 0x0000044e */
extern short vblsem;   /* 0x00000452 */
extern short nvbls;   /* 0x00000454 */
extern void * _vblqueue;   /* 0x00000456 */
extern void * colorptr;   /* 0x0000045a */
extern void * screenpt;   /* 0x0000045e */
extern long _vbclock;   /* 0x00000462 */
extern long _frclock;   /* 0x00000466 */
extern void * hdv_init;   /* 0x0000046a */
extern void * swv_vec;   /* 0x0000046e */
extern void * hdv_bpb;   /* 0x00000472 */
extern void * hdv_rw;   /* 0x00000476 */
extern void * hdv_boot;   /* 0x0000047a */
extern void * hdv_mediach;   /* 0x0000047e */
extern short _cmdload;   /* 0x00000482 */
extern byte conterm;   /* 0x00000484 */
extern byte vid_sync_mode;   /* 0x00FF820A - ST Shifter sync mode (bit 1 = 50Hz PAL) */
extern void * trp14ret;   /* 0x00000486 */
extern void * criticret;   /* 0x0000048a */
extern long themd;   /* 0x0000048e */
extern void * savptr;   /* 0x000004a2 */
extern short _nflops;   /* 0x000004a6 */
extern void * con_state;   /* 0x000004a8 */
extern short save_row;   /* 0x000004ac */
extern void * sav_context;   /* 0x000004ae */
extern void * _bufl_kbd;   /* 0x000004b2 */
extern void * _bufl_midi;   /* 0x000004b6 */
extern long _hz_200;   /* 0x000004ba */
extern long the_env;   /* 0x000004be */
extern long _drvbits;   /* 0x000004c2 */
extern void * _dskbufp;   /* 0x000004c6 */
extern void * _autopath;   /* 0x000004ca */
extern void * _vbl_list;   /* 0x000004ce */
extern short _prt_cnt;   /* 0x000004ee */
extern short _prtabt;   /* 0x000004f0 */
extern void * _sysbase;   /* 0x000004f2 */
extern void * _shell_p;   /* 0x000004f6 */
extern void * end_os;   /* 0x000004fa */
extern void * exec_os;   /* 0x000004fe */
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
extern byte g_fsel_scratch[74];   /* 0x0004328a */
extern short _errno;   /* 0x00043b4c */
extern short _argc;   /* 0x00043b4e */
extern char * * _argv;   /* 0x00043b50 */
extern void * _base;   /* 0x00043b54 */
extern void * etext;   /* 0x00043b58 */
extern void * edata;   /* 0x00043b5c */
extern void * _end_;   /* 0x00043b60 */
extern short palette_43b64[16];   /* 0x00043b64 */
extern ushort title_screen_pixels[20480];   /* 0x00043b84 */
extern IMAGE_DRAW_PARAM title_screen_mfdb;   /* 0x0004db84 */
extern IMAGE_DRAW_PARAM title_screen_param;   /* 0x0004db84 */
extern IMAGE_USERBLK title_screen_userblk;   /* 0x0004db9c */
extern OBJECT dlg_title_screen[4];   /* 0x0004dba4 */
extern short scenario_select_palette[16];   /* 0x0004dc04 */
extern ushort scenario_select_pixels[20480];   /* 0x0004dc24 */
extern IMAGE_DRAW_PARAM scenario_select_param;   /* 0x00057c24 */
extern IMAGE_USERBLK scenario_select_userblk;   /* 0x00057c3c */
extern OBJECT dlg_scenario_select[9];   /* 0x00057c44 */
extern char * scenario_file_table[8];   /* 0x00057d1c */
extern short blit_edge_mask_left[16];   /* 0x00057da4 */
extern short blit_edge_mask_right[16];   /* 0x00057dc4 */
extern long _stksize;   /* 0x00057de4 */
extern OBJECT g_newdesk_object;   /* 0x00057de8 */
extern GRECT g_screen_rect;   /* 0x00057e00 */
extern short rsc_image_id_table[12];   /* 0x00057e08 */
extern SIM_SPEED g_sim_speed;   /* 0x00057e64 */
extern short pop_density_scan_period[4];   /* 0x00057e66 */
extern short pollution_scan_period[4];   /* 0x00057e6e */
extern short crime_scan_period[4];   /* 0x00057e76 */
extern short growth_scan_period[4];   /* 0x00057e7e */
extern short police_scan_period[4];   /* 0x00057e86 */
extern short scenario_disaster_wait[9];   /* 0x00057e8e */
extern short scenario_score_wait[9];   /* 0x00057ea0 */
extern short tax_demand_table[21];   /* 0x00057eb2 */
extern float road_cost_levels[3];   /* 0x00057edc */
extern float tax_income_levels[3];   /* 0x00057ee8 */
extern short disaster_chance_table[3];   /* 0x00057ef4 */
extern short flood_seed_dx[4];   /* 0x00057efa */
extern short flood_seed_dy[4];   /* 0x00057f02 */
extern short flood_spread_dx[4];   /* 0x00057f0a */
extern short flood_spread_dy[4];   /* 0x00057f12 */
extern short perimeter_dx[12];   /* 0x00057f1a */
extern short perimeter_dy[12];   /* 0x00057f32 */
extern short drive_dest_tile_lo[3];   /* 0x00057f4a */
extern short drive_dest_tile_hi[3];   /* 0x00057f50 */
extern short g_terrain_seed;   /* 0x00057f56 */
extern short river_smooth_dx[4];   /* 0x00057f60 */
extern short river_smooth_dy[4];   /* 0x00057f68 */
extern short river_edge_table[16];   /* 0x00057f70 */
extern short tree_smooth_dx[4];   /* 0x00057f90 */
extern short tree_smooth_dy[4];   /* 0x00057f98 */
extern short tree_edge_table[16];   /* 0x00057fa0 */
extern short river_move_dx[8];   /* 0x00057fc0 */
extern short river_move_dy[8];   /* 0x00057fd0 */
extern short big_river_pattern[81];   /* 0x00057fe0 */
extern short small_river_pattern[36];   /* 0x00058082 */
extern long gfloat_ext_market;   /* 0x000580ca */
extern short g_rand_state;   /* 0x000580d0 */
extern short g_rand_accum;   /* 0x000580da */
extern short smoke_valid[8];   /* 0x000580dc */
extern short smoke_cell1_dx[8];   /* 0x000580ec */
extern short smoke_cell1_dy[8];   /* 0x000580fc */
extern short smoke_cell2_dx[8];   /* 0x0005810c */
extern short smoke_cell2_dy[8];   /* 0x0005811c */
extern short smoke_cell1_anim[8];   /* 0x0005812c */
extern short smoke_cell2_anim[8];   /* 0x0005813c */
extern short smoke_cell1_base[8];   /* 0x0005814c */
extern short smoke_cell2_base[8];   /* 0x0005815c */
extern short zone_fill_tile_order[9];   /* 0x0005816c */
extern short lot_scan_dx[8];   /* 0x00058180 */
extern short lot_scan_dy[8];   /* 0x00058192 */
extern short lot_adj_dx4[4];   /* 0x000581a2 */
extern short lot_adj_dy4[4];   /* 0x000581aa */
extern short zone3x3_dx[9];   /* 0x000581b2 */
extern short zone3x3_dy[9];   /* 0x000581c4 */
extern short road_tile_base_by_traffic[3];   /* 0x000581d6 */
extern short vbridge_dx[7];   /* 0x000581dc */
extern short vbridge_dy[7];   /* 0x000581ea */
extern short vbridge_match_tile[7];   /* 0x000581f8 */
extern short vbridge_new_tile[7];   /* 0x00058206 */
extern short hbridge_dx[7];   /* 0x00058214 */
extern short hbridge_dy[7];   /* 0x00058222 */
extern short hbridge_match_tile[7];   /* 0x00058230 */
extern short hbridge_new_tile[7];   /* 0x0005823e */
extern short fire_spread_dx[4];   /* 0x0005824c */
extern short fire_spread_dy[4];   /* 0x00058254 */
extern short meltdown_chance_by_level[3];   /* 0x0005825c */
extern short powerplant_anim_tile[4];   /* 0x00058262 */
extern short powerplant_anim_dx[4];   /* 0x0005826a */
extern short powerplant_anim_dy[4];   /* 0x00058272 */
extern long g_fire_fund_alloc;   /* 0x0005827e */
extern long g_fire_fund_cost;   /* 0x00058282 */
extern short g_fire_fund_percent;   /* 0x00058286 */
extern long g_road_fund_alloc;   /* 0x0005828c */
extern long g_road_fund_cost;   /* 0x00058290 */
extern short g_road_fund_percent;   /* 0x00058294 */
extern long g_police_fund_alloc;   /* 0x0005829a */
extern long g_police_fund_cost;   /* 0x0005829e */
extern short g_police_fund_percent;   /* 0x000582a2 */
extern short g_budget_tax_rate;   /* 0x000582b0 */
extern BUDGET_ROW * budget_row_ptrs[4];   /* 0x000582b2 - road, police, fire, tax */
extern long * budget_fund_dest_ptrs[3];   /* 0x000582c2 */
extern CITY_HEADER cityfile_header;   /* 0x000582da */
extern CITY_SECTION cityfile_table[10];   /* 0x0005835a */
extern byte protection_seed_table[4397];   /* 0x000583ec */
extern BOOL g_auto_bulldoze;   /* 0x0005951c */
extern BOOL g_sound_enabled;   /* 0x0005951e */
extern short tile_anim_next[956];   /* 0x00059520 */
extern ushort tool_bulldozer_btn_pixels[128];   /* 0x00059c98 */
extern IMAGE_DRAW_PARAM tool_bulldozer_btn_param;   /* 0x00059d98 */
extern IMAGE_USERBLK tool_bulldozer_btn_userblk;   /* 0x00059db0 */
extern ushort tool_road_btn_pixels[128];   /* 0x00059db8 */
extern IMAGE_DRAW_PARAM tool_road_btn_param;   /* 0x00059eb8 */
extern IMAGE_USERBLK tool_road_btn_userblk;   /* 0x00059ed0 */
extern ushort tool_power_btn_pixels[128];   /* 0x00059ed8 */
extern IMAGE_DRAW_PARAM tool_power_btn_param;   /* 0x00059fd8 */
extern IMAGE_USERBLK tool_power_btn_userblk;   /* 0x00059ff0 */
extern ushort tool_rail_btn_pixels[128];   /* 0x00059ff8 */
extern IMAGE_DRAW_PARAM tool_rail_btn_param;   /* 0x0005a0f8 */
extern IMAGE_USERBLK tool_rail_btn_userblk;   /* 0x0005a110 */
extern ushort tool_park_btn_pixels[128];   /* 0x0005a118 */
extern IMAGE_DRAW_PARAM tool_park_btn_param;   /* 0x0005a218 */
extern IMAGE_USERBLK tool_park_btn_userblk;   /* 0x0005a230 */
extern ushort tool_residential_btn_pixels[128];   /* 0x0005a238 */
extern IMAGE_DRAW_PARAM tool_residential_btn_param;   /* 0x0005a338 */
extern IMAGE_USERBLK tool_residential_btn_userblk;   /* 0x0005a350 */
extern ushort tool_commercial_btn_pixels[128];   /* 0x0005a358 */
extern IMAGE_DRAW_PARAM tool_commercial_btn_param;   /* 0x0005a458 */
extern IMAGE_USERBLK tool_commercial_btn_userblk;   /* 0x0005a470 */
extern ushort tool_industrial_btn_pixels[128];   /* 0x0005a478 */
extern IMAGE_DRAW_PARAM tool_industrial_btn_param;   /* 0x0005a578 */
extern IMAGE_USERBLK tool_industrial_btn_userblk;   /* 0x0005a590 */
extern ushort tool_police_btn_pixels[128];   /* 0x0005a598 */
extern IMAGE_DRAW_PARAM tool_police_btn_param;   /* 0x0005a698 */
extern IMAGE_USERBLK tool_police_btn_userblk;   /* 0x0005a6b0 */
extern ushort tool_fire_btn_pixels[128];   /* 0x0005a6b8 */
extern IMAGE_DRAW_PARAM tool_fire_btn_param;   /* 0x0005a7b8 */
extern IMAGE_USERBLK tool_fire_btn_userblk;   /* 0x0005a7d0 */
extern ushort tool_stadium_btn_pixels[128];   /* 0x0005a7d8 */
extern IMAGE_DRAW_PARAM tool_stadium_btn_param;   /* 0x0005a8d8 */
extern IMAGE_USERBLK tool_stadium_btn_userblk;   /* 0x0005a8f0 */
extern ushort tool_nuclear_btn_pixels[128];   /* 0x0005a8f8 */
extern IMAGE_DRAW_PARAM tool_nuclear_btn_param;   /* 0x0005a9f8 */
extern IMAGE_USERBLK tool_nuclear_btn_userblk;   /* 0x0005aa10 */
extern ushort tool_seaport_btn_pixels[128];   /* 0x0005aa18 */
extern IMAGE_DRAW_PARAM tool_seaport_btn_param;   /* 0x0005ab18 */
extern IMAGE_USERBLK tool_seaport_btn_userblk;   /* 0x0005ab30 */
extern ushort tool_airport_btn_pixels[128];   /* 0x0005ab38 */
extern IMAGE_DRAW_PARAM tool_airport_btn_param;   /* 0x0005ac38 */
extern IMAGE_USERBLK tool_airport_btn_userblk;   /* 0x0005ac50 */
extern ushort mainwin_corner_pixels[40];   /* 0x0005ac58 */
extern IMAGE_DRAW_PARAM mainwin_corner_param;   /* 0x0005aca8 */
extern IMAGE_USERBLK mainwin_corner_userblk;   /* 0x0005acc0 */
extern ushort rci_graph_pixels[544];   /* 0x0005acc8 */
extern IMAGE_DRAW_PARAM rci_graph_param;   /* 0x0005b108 */
extern IMAGE_USERBLK rci_graph_userblk;   /* 0x0005b120 */
extern ushort tool_bulldozer_pixels[192];   /* 0x0005b128 */
extern IMAGE_DRAW_PARAM tool_bulldozer_param;   /* 0x0005b2a8 */
extern IMAGE_USERBLK tool_bulldozer_userblk;   /* 0x0005b2c0 */
extern ushort tool_road_pixels[192];   /* 0x0005b2c8 */
extern IMAGE_DRAW_PARAM tool_road_param;   /* 0x0005b448 */
extern IMAGE_USERBLK tool_road_userblk;   /* 0x0005b460 */
extern ushort tool_power_pixels[192];   /* 0x0005b468 */
extern IMAGE_DRAW_PARAM tool_power_param;   /* 0x0005b5e8 */
extern IMAGE_USERBLK tool_power_userblk;   /* 0x0005b600 */
extern ushort tool_rail_pixels[192];   /* 0x0005b608 */
extern IMAGE_DRAW_PARAM tool_rail_param;   /* 0x0005b788 */
extern IMAGE_USERBLK tool_rail_userblk;   /* 0x0005b7a0 */
extern ushort tool_park_pixels[192];   /* 0x0005b7a8 */
extern IMAGE_DRAW_PARAM tool_park_param;   /* 0x0005b928 */
extern IMAGE_USERBLK tool_park_userblk;   /* 0x0005b940 */
extern ushort tool_residential_pixels[192];   /* 0x0005b948 */
extern IMAGE_DRAW_PARAM tool_residential_param;   /* 0x0005bac8 */
extern IMAGE_USERBLK tool_residential_userblk;   /* 0x0005bae0 */
extern ushort tool_commercial_pixels[192];   /* 0x0005bae8 */
extern IMAGE_DRAW_PARAM tool_commercial_param;   /* 0x0005bc68 */
extern IMAGE_USERBLK tool_commercial_userblk;   /* 0x0005bc80 */
extern ushort tool_industrial_pixels[192];   /* 0x0005bc88 */
extern IMAGE_DRAW_PARAM tool_industrial_param;   /* 0x0005be08 */
extern IMAGE_USERBLK tool_industrial_userblk;   /* 0x0005be20 */
extern ushort tool_police_pixels[192];   /* 0x0005be28 */
extern IMAGE_DRAW_PARAM tool_police_param;   /* 0x0005bfa8 */
extern IMAGE_USERBLK tool_police_userblk;   /* 0x0005bfc0 */
extern ushort tool_fire_pixels[192];   /* 0x0005bfc8 */
extern IMAGE_DRAW_PARAM tool_fire_param;   /* 0x0005c148 */
extern IMAGE_USERBLK tool_fire_userblk;   /* 0x0005c160 */
extern ushort tool_stadium_pixels[192];   /* 0x0005c168 */
extern IMAGE_DRAW_PARAM tool_stadium_param;   /* 0x0005c2e8 */
extern IMAGE_USERBLK tool_stadium_userblk;   /* 0x0005c300 */
extern ushort tool_nuclear_pixels[192];   /* 0x0005c308 */
extern IMAGE_DRAW_PARAM tool_nuclear_param;   /* 0x0005c488 */
extern IMAGE_USERBLK tool_nuclear_userblk;   /* 0x0005c4a0 */
extern ushort tool_seaport_pixels[192];   /* 0x0005c4a8 */
extern IMAGE_DRAW_PARAM tool_seaport_param;   /* 0x0005c628 */
extern IMAGE_USERBLK tool_seaport_userblk;   /* 0x0005c640 */
extern ushort tool_airport_pixels[192];   /* 0x0005c648 */
extern IMAGE_DRAW_PARAM tool_airport_param;   /* 0x0005c7c8 */
extern IMAGE_USERBLK tool_airport_userblk;   /* 0x0005c7e0 */
extern ushort tool_coal_pixels[192];   /* 0x0005c7e8 */
extern IMAGE_DRAW_PARAM tool_coal_param;   /* 0x0005c968 */
extern IMAGE_USERBLK tool_coal_userblk;   /* 0x0005c980 */
extern ushort tool_query_image[192];   /* 0x0005c988 */
extern IMAGE_DRAW_PARAM tool_query_param;   /* 0x0005cb08 */
extern IMAGE_USERBLK tool_query_userblk;   /* 0x0005cb20 */
extern IMAGE_USERBLK * g_tool_preview_ptrs[17];   /* 0x0005cb28 */
extern IMAGE_DRAW_PARAM g_map_mfdb;   /* 0x0005cb6c */
extern IMAGE_DRAW_PARAM map_view_param;   /* 0x0005cb6c */
extern IMAGE_USERBLK map_view_userblk;   /* 0x0005cb84 */
extern OBJECT main_window_tree[22];   /* 0x0005cba8 */
extern TOOL_TYPE g_current_tool;   /* 0x0005cdba */
extern char * g_month_names[12];   /* 0x0005cdbc */
extern short * rci_graph_valve_ptrs[3];   /* 0x0005cdec */
extern short * hist_series_ptrs[6];   /* 0x0005fb70 - res/crime/com/money/ind/pollution */
extern short rci_graph_bar_x[3];   /* 0x0005cdf8 */
extern short rci_graph_scale[3];   /* 0x0005cdfe */
extern COLOR rci_graph_color[3];   /* 0x0005ce04 */
extern char win_title_money_sep[88];   /* 0x0005ce0a */
extern short g_money_cheat_state;   /* 0x0005ce62 */
extern char * g_city_class_names[6];   /* 0x0005ce64 */
extern char * g_level_names[3];   /* 0x0005ce7c */
extern char * g_problem_names[7];   /* 0x0005ce88 */
extern short eval_problem_obj_idx[4];   /* 0x0005cea4 */
extern char s_pct_sep[];   /* 0x0005ceac - "%  " */
extern long tool_cost_table[2][16];   /* 0x0005cf32 */
extern short unused_road_conn_table[16];   /* 0x0005d0b2 */
extern short unused_rail_conn_table[16];   /* 0x0005d0d2 */
extern short unused_wire_conn_table[16];   /* 0x0005d0f2 */
extern short unused_conn_flags_table[17];   /* 0x0005d112 */
extern MSG_INFO g_msg_table[50];   /* 0x0005d134 */
extern MSG_TREE_ENTRY g_msg_tree_table[21];   /* 0x0005d262 */
extern TerminatedCString s_empty_string;   /* 0x0005d2b6 */
extern short tile_query_bounds[37];   /* 0x0005d7c0 */
extern char * tile_query_names[37];   /* 0x0005d80a */
extern char * query_value_strings[20];   /* 0x0005d89e */
extern short zone_query_obj_ids[5];   /* 0x0005d8ee - dialog object per overlay */
extern ushort mapleg_city_form_pixels[128];   /* 0x0005dade */
extern IMAGE_DRAW_PARAM mapleg_city_form_param;   /* 0x0005dbde */
extern IMAGE_USERBLK mapleg_city_form_userblk;   /* 0x0005dbf6 */
extern ushort mapleg_power_pixels[128];   /* 0x0005dbfe */
extern IMAGE_DRAW_PARAM mapleg_power_param;   /* 0x0005dcfe */
extern IMAGE_USERBLK mapleg_power_userblk;   /* 0x0005dd16 */
extern ushort mapleg_transport_pixels[128];   /* 0x0005dd1e */
extern IMAGE_DRAW_PARAM mapleg_transport_param;   /* 0x0005de1e */
extern IMAGE_USERBLK mapleg_transport_userblk;   /* 0x0005de36 */
extern ushort mapleg_pop_density_pixels[128];   /* 0x0005de3e */
extern IMAGE_DRAW_PARAM mapleg_pop_density_param;   /* 0x0005df3e */
extern IMAGE_USERBLK mapleg_pop_density_userblk;   /* 0x0005df56 */
extern ushort mapleg_traffic_pixels[128];   /* 0x0005df5e */
extern IMAGE_DRAW_PARAM mapleg_traffic_param;   /* 0x0005e05e */
extern IMAGE_USERBLK mapleg_traffic_userblk;   /* 0x0005e076 */
extern ushort mapleg_pollution_pixels[128];   /* 0x0005e07e */
extern IMAGE_DRAW_PARAM mapleg_pollution_param;   /* 0x0005e17e */
extern IMAGE_USERBLK mapleg_pollution_userblk;   /* 0x0005e196 */
extern ushort mapleg_crime_pixels[128];   /* 0x0005e19e */
extern IMAGE_DRAW_PARAM mapleg_crime_param;   /* 0x0005e29e */
extern IMAGE_USERBLK mapleg_crime_userblk;   /* 0x0005e2b6 */
extern ushort mapleg_land_value_pixels[128];   /* 0x0005e2be */
extern IMAGE_DRAW_PARAM mapleg_land_value_param;   /* 0x0005e3be */
extern IMAGE_USERBLK mapleg_land_value_userblk;   /* 0x0005e3d6 */
extern ushort mapleg_police_pixels[128];   /* 0x0005e3de */
extern IMAGE_DRAW_PARAM mapleg_police_param;   /* 0x0005e4de */
extern IMAGE_USERBLK mapleg_police_userblk;   /* 0x0005e4f6 */
extern ushort maplegend_scale_maxmin_pixels[560];   /* 0x0005e4fe */
extern ushort maplegend_scale_posneg_pixels[560];   /* 0x0005e95e */
extern MFDB maplegend_scalebar_mfdbs[2];   /* 0x0005edbe */
extern IMAGE_DRAW_PARAM maplegend_scalebar_param;   /* 0x0005ede6 */
extern IMAGE_USERBLK maplegend_scalebar_userblk;   /* 0x0005edfe */
extern IMAGE_DRAW_PARAM graph_view_param;   /* 0x0005ee06 */
extern IMAGE_USERBLK graph_view_userblk;   /* 0x0005ee1e */
extern OBJECT map_overview_tree[14];   /* 0x0005ee26 */
extern MAP_VIEW_MODE g_map_view_mode;   /* 0x0005ef76 */
extern short g_map_view_index;   /* 0x0005ef78 */
extern MAP_LEGEND g_map_legends[11];   /* 0x0005ef7a */
extern ulong minimap_overlay_mask_top[16];   /* 0x0005f05a */
extern ulong minimap_overlay_mask_bot[16];   /* 0x0005f09a */
extern ushort graph_population_pixels[128];   /* 0x0005f0fa */
extern IMAGE_DRAW_PARAM graph_population_param;   /* 0x0005f1fa */
extern IMAGE_USERBLK graph_population_userblk;   /* 0x0005f212 */
extern ushort graph_crime_pixels[128];   /* 0x0005f21a */
extern IMAGE_DRAW_PARAM graph_crime_param;   /* 0x0005f31a */
extern IMAGE_USERBLK graph_crime_userblk;   /* 0x0005f332 */
extern ushort graph_commerce_pixels[128];   /* 0x0005f33a */
extern IMAGE_DRAW_PARAM graph_commerce_param;   /* 0x0005f43a */
extern IMAGE_USERBLK graph_commerce_userblk;   /* 0x0005f452 */
extern ushort graph_cashflow_pixels[128];   /* 0x0005f45a */
extern IMAGE_DRAW_PARAM graph_cashflow_param;   /* 0x0005f55a */
extern IMAGE_USERBLK graph_cashflow_userblk;   /* 0x0005f572 */
extern ushort graph_industry_pixels[128];   /* 0x0005f57a */
extern IMAGE_DRAW_PARAM graph_industry_param;   /* 0x0005f67a */
extern IMAGE_USERBLK graph_industry_userblk;   /* 0x0005f692 */
extern ushort graph_pollution_pixels[128];   /* 0x0005f69a */
extern IMAGE_DRAW_PARAM graph_pollution_param;   /* 0x0005f79a */
extern IMAGE_USERBLK graph_pollution_userblk;   /* 0x0005f7b2 */
extern ushort graph_last10yr_pixels[128];   /* 0x0005f7ba */
extern IMAGE_DRAW_PARAM graph_last10yr_param;   /* 0x0005f8ba */
extern IMAGE_USERBLK graph_last10yr_userblk;   /* 0x0005f8d2 */
extern ushort graph_last120yr_pixels[128];   /* 0x0005f8da */
extern IMAGE_DRAW_PARAM graph_last120yr_param;   /* 0x0005f9da */
extern IMAGE_USERBLK graph_last120yr_userblk;   /* 0x0005f9f2 */
extern IMAGE_DRAW_PARAM graph_plot_param;   /* 0x0005f9fa */
extern IMAGE_USERBLK graph_plot_userblk;   /* 0x0005fa12 */
extern OBJECT graph_window_tree[12];   /* 0x0005fa1a */
extern short g_graph_active_obj;   /* 0x0005fb3a */
extern short g_graph_timescale;   /* 0x0005fb3c - 0 = 10-year, 1 = 120-year */
extern short g_graph_title_obj;   /* 0x0005fb3e */
extern GRAPH_LABEL g_graph_labels[8];   /* 0x0005fb40 */
extern short COLOR_ARRAY[6];   /* 0x0005fb88 */
extern byte line_color_planes[140];   /* 0x0005fbe8 */
extern short g_sprite_frame_counter;   /* 0x0005fc74 */
extern short ship_dir_dx[9];   /* 0x0005fc76 */
extern short ship_dir_dy[9];   /* 0x0005fc88 */
extern short ship_move_dx[9];   /* 0x0005fc9a */
extern short ship_move_dy[9];   /* 0x0005fcac */
extern short ship_valid_tiles[8];   /* 0x0005fcbe */
extern short monster_dx[5];   /* 0x0005fcce */
extern short monster_dy[5];   /* 0x0005fcd8 */
extern short monster_turn_dir_a[4];   /* 0x0005fce2 */
extern short monster_turn_dir_b[4];   /* 0x0005fcea */
extern short monster_attract_frame_a[4];   /* 0x0005fcf2 */
extern short monster_attract_frame_b[4];   /* 0x0005fcfa */
extern short train_probe_dx[4];   /* 0x0005fd02 */
extern short train_probe_dy[4];   /* 0x0005fd0a */
extern short train_move_dx[5];   /* 0x0005fd12 */
extern short train_move_dy[5];   /* 0x0005fd1c */
extern short train_frame_tab[5];   /* 0x0005fd26 */
extern short tornado_dx[9];   /* 0x0005fd30 */
extern short tornado_dy[9];   /* 0x0005fd42 */
extern short heli_dx[9];   /* 0x0005fd54 */
extern short heli_dy[9];   /* 0x0005fd66 */
extern short sprite_anim_tab_5fd78[3];   /* 0x0005fd78 */
extern short plane_dy_tab[9];   /* 0x0005fd7e */
extern short plane_dx_tab[12];   /* 0x0005fd90 */
extern SPRITE_DIR8 sprite_dir_to_frame[13];   /* 0x0005fda8 */
extern ushort sprite_airplane_f1_pixels[192];   /* 0x0005fdc2 */
extern SPRITE_FRAME sprite_airplane_f1;   /* 0x0005ff42 */
extern ushort sprite_airplane_f2_pixels[192];   /* 0x0005ff4a */
extern SPRITE_FRAME sprite_airplane_f2;   /* 0x000600ca */
extern ushort sprite_airplane_f3_pixels[192];   /* 0x000600d2 */
extern SPRITE_FRAME sprite_airplane_f3;   /* 0x00060252 */
extern ushort sprite_airplane_f4_pixels[192];   /* 0x0006025a */
extern SPRITE_FRAME sprite_airplane_f4;   /* 0x000603da */
extern ushort sprite_airplane_f5_pixels[192];   /* 0x000603e2 */
extern SPRITE_FRAME sprite_airplane_f5;   /* 0x00060562 */
extern ushort sprite_airplane_f6_pixels[192];   /* 0x0006056a */
extern SPRITE_FRAME sprite_airplane_f6;   /* 0x000606ea */
extern ushort sprite_airplane_f7_pixels[192];   /* 0x000606f2 */
extern SPRITE_FRAME sprite_airplane_f7;   /* 0x00060872 */
extern ushort sprite_airplane_f8_pixels[192];   /* 0x0006087a */
extern SPRITE_FRAME sprite_airplane_f8;   /* 0x000609fa */
extern ushort sprite_airplane_f9_pixels[192];   /* 0x00060a02 */
extern SPRITE_FRAME sprite_airplane_f9;   /* 0x00060b82 */
extern ushort sprite_airplane_f10_pixels[192];   /* 0x00060b8a */
extern SPRITE_FRAME sprite_airplane_f10;   /* 0x00060d0a */
extern ushort sprite_airplane_f11_pixels[192];   /* 0x00060d12 */
extern SPRITE_FRAME sprite_airplane_f11;   /* 0x00060e92 */
extern SPRITE_FRAME * sprite_airplane_frames[12];   /* 0x00060e9a */
extern ushort sprite_helicopter_f1_pixels[192];   /* 0x00060eca */
extern SPRITE_FRAME sprite_helicopter_f1;   /* 0x0006104a */
extern ushort sprite_helicopter_f2_pixels[192];   /* 0x00061052 */
extern SPRITE_FRAME sprite_helicopter_f2;   /* 0x000611d2 */
extern ushort sprite_helicopter_f3_pixels[192];   /* 0x000611da */
extern SPRITE_FRAME sprite_helicopter_f3;   /* 0x0006135a */
extern ushort sprite_helicopter_f4_pixels[192];   /* 0x00061362 */
extern SPRITE_FRAME sprite_helicopter_f4;   /* 0x000614e2 */
extern ushort sprite_helicopter_f5_pixels[192];   /* 0x000614ea */
extern SPRITE_FRAME sprite_helicopter_f5;   /* 0x0006166a */
extern ushort sprite_helicopter_f6_pixels[192];   /* 0x00061672 */
extern SPRITE_FRAME sprite_helicopter_f6;   /* 0x000617f2 */
extern ushort sprite_helicopter_f7_pixels[192];   /* 0x000617fa */
extern SPRITE_FRAME sprite_helicopter_f7;   /* 0x0006197a */
extern ushort sprite_helicopter_f8_pixels[192];   /* 0x00061982 */
extern SPRITE_FRAME sprite_helicopter_f8;   /* 0x00061b02 */
extern SPRITE_FRAME * sprite_helicopter_frames[9];   /* 0x00061b0a */
extern ushort sprite_explosion_f1_pixels[192];   /* 0x00061b2e */
extern SPRITE_FRAME sprite_explosion_f1;   /* 0x00061cae */
extern ushort sprite_explosion_f2_pixels[192];   /* 0x00061cb6 */
extern SPRITE_FRAME sprite_explosion_f2;   /* 0x00061e36 */
extern ushort sprite_explosion_f3_pixels[192];   /* 0x00061e3e */
extern SPRITE_FRAME sprite_explosion_f3;   /* 0x00061fbe */
extern ushort sprite_explosion_f4_pixels[192];   /* 0x00061fc6 */
extern SPRITE_FRAME sprite_explosion_f4;   /* 0x00062146 */
extern ushort sprite_explosion_f5_pixels[192];   /* 0x0006214e */
extern SPRITE_FRAME sprite_explosion_f5;   /* 0x000622ce */
extern SPRITE_FRAME * sprite_explosion_frames[6];   /* 0x000622d6 */
extern ushort sprite_ship_f1_pixels[256];   /* 0x000622ee */
extern SPRITE_FRAME sprite_ship_f1;   /* 0x000624ee */
extern ushort sprite_ship_f2_pixels[256];   /* 0x000624f6 */
extern SPRITE_FRAME sprite_ship_f2;   /* 0x000626f6 */
extern ushort sprite_ship_f3_pixels[256];   /* 0x000626fe */
extern SPRITE_FRAME sprite_ship_f3;   /* 0x000628fe */
extern ushort sprite_ship_f4_pixels[256];   /* 0x00062906 */
extern SPRITE_FRAME sprite_ship_f4;   /* 0x00062b06 */
extern ushort sprite_ship_f5_pixels[256];   /* 0x00062b0e */
extern SPRITE_FRAME sprite_ship_f5;   /* 0x00062d0e */
extern ushort sprite_ship_f6_pixels[256];   /* 0x00062d16 */
extern SPRITE_FRAME sprite_ship_f6;   /* 0x00062f16 */
extern ushort sprite_ship_f7_pixels[256];   /* 0x00062f1e */
extern SPRITE_FRAME sprite_ship_f7;   /* 0x0006311e */
extern ushort sprite_ship_f8_pixels[256];   /* 0x00063126 */
extern SPRITE_FRAME sprite_ship_f8;   /* 0x00063326 */
extern SPRITE_FRAME * sprite_ship_frames[9];   /* 0x0006332e */
extern ushort sprite_tornado_f1_pixels[256];   /* 0x00063352 */
extern SPRITE_FRAME sprite_tornado_f1;   /* 0x00063552 */
extern ushort sprite_tornado_f2_pixels[256];   /* 0x0006355a */
extern SPRITE_FRAME sprite_tornado_f2;   /* 0x0006375a */
extern ushort sprite_tornado_f3_pixels[256];   /* 0x00063762 */
extern SPRITE_FRAME sprite_tornado_f3;   /* 0x00063962 */
extern SPRITE_FRAME * sprite_tornado_frames[4];   /* 0x0006396a */
extern ushort sprite_train_f1_pixels[64];   /* 0x0006397a */
extern SPRITE_FRAME sprite_train_f1;   /* 0x000639fa */
extern ushort sprite_train_f2_pixels[64];   /* 0x00063a02 */
extern SPRITE_FRAME sprite_train_f2;   /* 0x00063a82 */
extern ushort sprite_train_f3_pixels[64];   /* 0x00063a8a */
extern SPRITE_FRAME sprite_train_f3;   /* 0x00063b0a */
extern ushort sprite_train_f4_pixels[64];   /* 0x00063b12 */
extern SPRITE_FRAME sprite_train_f4;   /* 0x00063b92 */
extern SPRITE_FRAME * sprite_train_frames[5];   /* 0x00063b9a */
extern ushort sprite_monster_f1_pixels[256];   /* 0x00063bae */
extern SPRITE_FRAME sprite_monster_f1;   /* 0x00063dae */
extern ushort sprite_monster_f2_pixels[256];   /* 0x00063db6 */
extern SPRITE_FRAME sprite_monster_f2;   /* 0x00063fb6 */
extern ushort sprite_monster_f3_pixels[256];   /* 0x00063fbe */
extern SPRITE_FRAME sprite_monster_f3;   /* 0x000641be */
extern ushort sprite_monster_f4_pixels[256];   /* 0x000641c6 */
extern SPRITE_FRAME sprite_monster_f4;   /* 0x000643c6 */
extern ushort sprite_monster_f5_pixels[256];   /* 0x000643ce */
extern SPRITE_FRAME sprite_monster_f5;   /* 0x000645ce */
extern ushort sprite_monster_f6_pixels[256];   /* 0x000645d6 */
extern SPRITE_FRAME sprite_monster_f6;   /* 0x000647d6 */
extern ushort sprite_monster_f7_pixels[256];   /* 0x000647de */
extern SPRITE_FRAME sprite_monster_f7;   /* 0x000649de */
extern ushort sprite_monster_f8_pixels[256];   /* 0x000649e6 */
extern SPRITE_FRAME sprite_monster_f8;   /* 0x00064be6 */
extern ushort sprite_monster_f9_pixels[256];   /* 0x00064bee */
extern SPRITE_FRAME sprite_monster_f9;   /* 0x00064dee */
extern ushort sprite_monster_f10_pixels[256];   /* 0x00064df6 */
extern SPRITE_FRAME sprite_monster_f10;   /* 0x00064ff6 */
extern ushort sprite_monster_f11_pixels[256];   /* 0x00064ffe */
extern SPRITE_FRAME sprite_monster_f11;   /* 0x000651fe */
extern ushort sprite_monster_f12_pixels[256];   /* 0x00065206 */
extern SPRITE_FRAME sprite_monster_f12;   /* 0x00065406 */
extern ushort sprite_monster_f13_pixels[256];   /* 0x0006540e */
extern SPRITE_FRAME sprite_monster_f13;   /* 0x0006560e */
extern ushort sprite_monster_f14_pixels[256];   /* 0x00065616 */
extern SPRITE_FRAME sprite_monster_f14;   /* 0x00065816 */
extern ushort sprite_monster_f15_pixels[256];   /* 0x0006581e */
extern SPRITE_FRAME sprite_monster_f15;   /* 0x00065a1e */
extern ushort sprite_monster_f16_pixels[248];   /* 0x00065a26 */
extern SPRITE_FRAME sprite_monster_f16;   /* 0x00065c16 */
extern SPRITE_FRAME * sprite_monster_frames[17];   /* 0x00065c1e */
extern void * g_sprite_table[9];   /* 0x00065c62 */
extern short palette_65c86[16];   /* 0x00065c86 */
extern TILE_IMG g_tile_images[961];   /* 0x00065ca6 */
extern byte map_icon8_bitmaps[1120];   /* 0x0006d4c6 */
extern void * _break;   /* 0x0006d926 */
extern void * traprtn;   /* 0x0006d92a */
extern short g_dialog_x;   /* 0x0006d92e */
extern short g_dialog_y;   /* 0x0006d930 */
extern short g_dialog_w;   /* 0x0006d932 */
extern short g_dialog_h;   /* 0x0006d934 */
extern short g_dialog_do_result;   /* 0x0006d936 */
extern short g_default_dialog_obj;   /* 0x0006d938 */
extern short g_crime_ramp;   /* 0x0006d93a */
extern short g_pollution_ramp;   /* 0x0006d93c */
extern short g_traffic_stack_ptr;   /* 0x0006d93e */
extern short g_traffic_stack_x[31];   /* 0x0006d940 */
extern short g_traffic_stack_y[31];   /* 0x0006d97e */
extern short g_last_drive_dir;   /* 0x0006d9bc */
extern short g_traffic_dest_type;   /* 0x0006d9be */
extern short g_river_start_x;   /* 0x0006d9c0 */
extern short g_river_start_y;   /* 0x0006d9c2 */
extern short g_river_dir;   /* 0x0006d9c4 */
extern short g_river_dir2;   /* 0x0006d9c6 */
extern long g_last_city_pop;   /* 0x0006d9c8 */
extern MSG g_last_milestone;   /* 0x0006d9cc */
extern MSG g_last_message;   /* 0x0006d9ce */
extern BOOL g_eval_valid;   /* 0x0006d9d0 */
extern short g_problem_taken[7];   /* 0x0006d9d2 */
extern byte g_pop_density[3000];   /* 0x0006d9e6 */
extern byte g_traffic_density[3000];   /* 0x0006e59e */
extern byte g_pollution[3000];   /* 0x0006f156 */
extern byte g_land_value[3000];   /* 0x0006fd0e */
extern byte g_crime[3000];   /* 0x000708c6 */
extern byte g_terrain_mem[750];   /* 0x0007147e */
extern byte power_stack_x[3000];   /* 0x0007176c */
extern byte power_stack_y[3000];   /* 0x00072324 */
extern BOOL g_task_quit;   /* 0x00072ee0 */
extern byte g_task_old_conterm;   /* 0x00072ee2 */
extern short g_old_kbrate;   /* 0x00072ee4 */
extern void * g_task_old_vbl;   /* 0x00072ee6 */
extern short g_old_palette[16];   /* 0x00072eea */
extern OBJECT * tree_e;   /* 0x00072f0a */
extern long g_total_funding_cost;   /* 0x00072f0e */
extern short g_map_view_box_shown;   /* 0x00072f12 */
extern long g_title_last_funds;   /* 0x00072f14 */
extern short g_title_last_month;   /* 0x00072f18 */
extern short g_title_last_year;   /* 0x00072f1a */
extern short g_last_hslide;   /* 0x00072f1c */
extern short g_last_vslide;   /* 0x00072f1e */
extern short g_last_hslsize;   /* 0x00072f20 */
extern short g_last_vslsize;   /* 0x00072f22 */
extern short g_title_last_tick;   /* 0x00072f24 */
extern TOOL_INFO tool_table[17];   /* 0x0005cfb0 - per-tool build descriptors */
extern short g_tool_map_x;   /* 0x00072f28 */
extern short g_tool_map_y;   /* 0x00072f2a */
extern short g_tool_view_x;   /* 0x00072f2c */
extern short g_tool_view_y;   /* 0x00072f2e */
extern short g_ticker_len;   /* 0x00072f30 */
extern char * g_ticker_text_ptr;   /* 0x00072f32 */
extern MSG g_current_notice;   /* 0x00072f36 */
extern MSG g_prev_notice_code;   /* 0x00072f38 */
extern MSG g_cur_notice_code;   /* 0x00072f3a */
extern long g_notice_time;   /* 0x00072f3c */
extern short g_notice_queue[20];   /* 0x00072f40 */
extern short g_notice_queue_len;   /* 0x00072f68 */
extern short g_notice_x;   /* 0x00072f6a */
extern short g_notice_y;   /* 0x00072f6c */
extern long g_ticker_timer;   /* 0x00072f6e */
extern long g_notice_redraw_timer;   /* 0x00072f72 */
extern long g_disaster_notice_timer;   /* 0x00072f76 */
extern short g_last_map_view_mode;   /* 0x00072f7a */
extern byte * g_draw_dst_base;   /* 0x00072f7c */
extern short g_draw_row_shift;   /* 0x00072f80 */
extern long g_draw_row_bytes;   /* 0x00072f82 */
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
extern short g_sprite_dist;   /* 0x00072fa0 */
extern short g_sprite_cycle;   /* 0x00072fa2 */
extern short g_plane_dest_x;   /* 0x00072fa4 */
extern short g_plane_dest_y;   /* 0x00072fa6 */
extern short g_heli_dest_x;   /* 0x00072fa8 */
extern short g_heli_home_y;   /* 0x00072faa */
extern short g_heli_count;   /* 0x00072fac */
extern TRAIN_DIR g_train_dir;   /* 0x00072fae */
extern short g_monster_count;   /* 0x00072fb0 */
extern short g_monster_turn_flag;   /* 0x00072fb2 */
extern short g_monster_dest_x;   /* 0x00072fb4 */
extern short g_monster_dest_y;   /* 0x00072fb6 */
extern short g_monster_home_x;   /* 0x00072fb8 */
extern short g_monster_home_y;   /* 0x00072fba */
extern short g_monster_home_flag;   /* 0x00072fbc */
extern short g_heli_traffic_cooldown;   /* 0x00072fbe */
extern short g_monster_sound_count;   /* 0x00072fc0 */
extern short g_ship_sound_count;   /* 0x00072fc2 */
extern short g_tornado_count;   /* 0x00072fc4 */
extern SPRITE_DIR8 g_ship_avoid_dir;   /* 0x00072fc6 */
extern short g_ship_count;   /* 0x00072fc8 */
extern SPRITE_DIR8 g_ship_new_dir;   /* 0x00072fca */
extern void * aes_pblock[6];   /* 0x00072fcc */
extern short aes_contrl[5];   /* 0x00072fe4 */
extern short aes_global[15];   /* 0x00072fee */
extern OBJECT * tree_2;   /* 0x0007300c */
extern char g_city_filename[82];   /* 0x00073010 */
extern BOOL g_auto_budget;   /* 0x00073062 */
extern WINDOW g_window_table[4];   /* 0x00073064 */
extern WINDOW g_windows[4];   /* 0x00073064 */
extern short g_win_handle0;   /* 0x00073066 */
extern BOOL g_win_isopen0;   /* 0x00073068 */
extern OBJECT * g_win_tree0;   /* 0x0007307a */
extern short gl_vdi_handle;   /* 0x000730e4 */
extern short gl_apid;   /* 0x000730e6 */
extern GRECT g_desk_area;   /* 0x000730e8 */
extern GRECT g_dialog_grow_rect;   /* 0x000730f0 */
extern short g_ev_key;   /* 0x000730f8 */
extern short g_ev_clicks;   /* 0x000730fa */
extern short g_ev_kstate;   /* 0x000730fc */
extern short g_ev_mbutton;   /* 0x000730fe */
extern short g_ev_mouse_x;   /* 0x00073100 */
extern short g_ev_mouse_y;   /* 0x00073102 */
extern short g_is_pal;   /* 0x00073104 */
extern long g_vbl_ticks;   /* 0x00073106 */
extern long g_screen_base;   /* 0x0007310a */
extern short gl_work_out[57];   /* 0x00073436 */
extern char g_cwd_path[80];   /* 0x000734a8 */
extern short g_main_task_id;   /* 0x000734fa */
extern short g_sim_task_id;   /* 0x000734fc */
extern BOOL g_return_to_title;   /* 0x000734fe */
extern char * g_key_caps_table;   /* 0x00073500 */
extern void * protection_image_table[12];   /* 0x00073504 */
extern char g_main_win_title[40];   /* 0x00073534 */
extern char g_map_win_title[20];   /* 0x0007355c */
extern char g_win2_title[20];   /* 0x00073570 */
extern short g_census_changed;   /* 0x00073584 */
extern short g_unpowered_zone_count;   /* 0x00073586 */
extern short g_powered_zone_count;   /* 0x00073588 */
extern SIM_CTRL sim_reinit_request;   /* 0x0007358a */
extern long sim_clock;   /* 0x0007358c */
extern short g_city_tax;   /* 0x00073590 */
extern short g_tax_rate_accum;   /* 0x00073592 - sum of g_city_tax over the tax cycle; /48 = avg rate */
extern short g_new_map_flags[11];   /* 0x00073594 */
extern short g_landvalue_map_ready;   /* 0x000735a2 */
extern short g_crime_map_ready;   /* 0x000735a4 */
extern short g_police_map_ready;   /* 0x000735a6 */
extern short g_dynamic_map_ready;   /* 0x000735a8 */
extern short total_pop_census;   /* 0x000735aa */
extern short * map_col_ptrs[120];   /* 0x000735ac */
extern short sim_x;   /* 0x0007378c */
extern short sim_y;   /* 0x0007378e */
extern TILE_TYPE g_cur_tile_raw;   /* 0x00073790 */
extern byte * traffic_density_ptrs[60];   /* 0x00073792 */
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
extern SCENARIO_ID g_disaster_event;   /* 0x00074554 */
extern SCENARIO_ID g_scenario_active;   /* 0x00074556 */
extern short power_stack_num;   /* 0x00074558 */
extern CITY_MISC misc_state;   /* 0x0007455a */
extern short res_pop;   /* 0x0007464a */
extern short com_pop;   /* 0x0007464c */
extern short ind_pop;   /* 0x0007464e */
extern short g_landvalue_average;   /* 0x00074650 */
extern short g_crime_average;   /* 0x00074652 */
extern short g_pollution_average;   /* 0x00074654 */
extern GAME_LEVEL g_game_level;   /* 0x00074656 */
extern short city_class;   /* 0x00074658 */
extern short city_score;   /* 0x0007465a */
extern short g_power_map[800];   /* 0x0007465c */
extern short road_effect;   /* 0x00074c9c */
extern short fire_effect;   /* 0x00074c9e */
extern short police_effect;   /* 0x00074ca0 */
extern short budget_pending;   /* 0x00074ca2 */
extern short census_busy;   /* 0x00074ca4 */
extern long g_tax_fund;   /* 0x00074ca6 */
extern SCENARIO_ID g_scenario_id;   /* 0x00074caa */
extern short g_disaster_wait;   /* 0x00074cac */
extern short g_score_wait;   /* 0x00074cae */
extern short g_prev_total_pop;   /* 0x00074cb0 */
extern short g_rci_valves_changed;   /* 0x00074cb2 */
extern short fire_count;   /* 0x00074cb4 */
extern short road_total;   /* 0x00074cb6 */
extern short rail_total;   /* 0x00074cb8 */
extern short res_zone_count;   /* 0x00074cba */
extern short com_zone_count;   /* 0x00074cbc */
extern short ind_zone_count;   /* 0x00074cbe */
extern short church_count;   /* 0x00074cc0 */
extern short hospital_count;   /* 0x00074cc2 */
extern short police_station_count;   /* 0x00074cc4 */
extern short fire_station_count;   /* 0x00074cc6 */
extern short stadium_count;   /* 0x00074cc8 */
extern short coal_plant_count;   /* 0x00074cca */
extern short nuclear_plant_count;   /* 0x00074ccc */
extern short seaport_count;   /* 0x00074cce */
extern short airport_count;   /* 0x00074cd0 */
extern short g_fire_map[15][13];   /* 0x00074cd2 */
extern short g_police_map[15][13];   /* 0x00074e58 */
extern short g_hist_res_10yr_max;   /* 0x00074fde */
extern short g_hist_com_10yr_max;   /* 0x00074fe0 */
extern short g_hist_ind_10yr_max;   /* 0x00074fe2 */
extern short g_hist_10yr_max;   /* 0x00074fe4 */
extern short g_cash_flow;   /* 0x00074fe6 */
extern short g_census_changed;   /* 0x00074fe8 */
extern short g_need_church;   /* 0x00074fea */
extern short g_need_hospital;   /* 0x00074fec */
extern short g_res_hist_max_120yr;   /* 0x00074fee */
extern short g_com_hist_max_120yr;   /* 0x00074ff0 */
extern short g_ind_hist_max_120yr;   /* 0x00074ff2 */
extern short g_hist_max_120yr;   /* 0x00074ff4 */
extern long police_fund_cost;   /* 0x00074ff6 */
extern long fire_fund_cost;   /* 0x00074ffa */
extern long road_fund_cost;   /* 0x00074ffe */
extern long g_road_fund_spent;   /* 0x00075002 */
extern long g_police_fund_spent;   /* 0x00075006 */
extern long g_fire_fund_spent;   /* 0x0007500a */
extern long g_total_zone_count;   /* 0x0007500e */
extern long g_powered_zone_count;   /* 0x00075012 */
extern TILE_TYPE cur_tile;   /* 0x00075016 */
extern short g_sprite_frame[8];   /* 0x00075018 */
extern short g_monster_active;   /* 0x00075022 */
extern short g_explosion_state;   /* 0x00075026 */
extern DISASTER_REQ disaster_request;   /* 0x0007502a */
extern short g_quake_key_count;   /* 0x0007502c */
extern short g_flood_timer;   /* 0x0007502e */
extern BOOL g_disasters_disabled;   /* 0x00075030 */
extern PROTECT_STATE protect_failed_flag;   /* 0x00075032 */
extern short g_earthquake_shake;   /* 0x00075034 */
extern short g_city_center_x;   /* 0x00075036 */
extern short g_message_x;   /* 0x00075038 */
extern short g_city_center_y;   /* 0x0007503a */
extern short g_message_y;   /* 0x0007503c */
extern short g_sprite_x[9];   /* 0x0007503e */
extern short g_sprite_y[9];   /* 0x00075050 */
extern short g_chopper_dest_x;   /* 0x00075062 */
extern short g_chopper_dest_y;   /* 0x00075064 */
extern short g_gen_x;   /* 0x00075066 */
extern short g_gen_y;   /* 0x00075068 */
extern BOOL g_city_dirty;   /* 0x0007506a */
extern short g_sim_reset_flag;   /* 0x0007506c */
extern MSG g_message;   /* 0x0007506e */
extern byte * pop_density_ptrs[60];   /* 0x00075070 */
extern byte * pollution_ptrs[60];   /* 0x00075160 */
extern byte * land_value_ptrs[60];   /* 0x00075250 */
extern byte * crime_ptrs[60];   /* 0x00075340 */
extern byte * g_terrain_ptrs[30];   /* 0x00075430 */
extern short g_police_map_view[15][13];   /* 0x000754a8 */
extern short g_fire_map_view[15][13];   /* 0x0007562e */
extern short g_com_rate_map[15][13];   /* 0x000757b4 */
extern short g_total_zone_count;   /* 0x0007593a */
extern short traffic_average;   /* 0x0007593c */
extern short city_score_delta;   /* 0x0007593e */
extern short votes_yes;   /* 0x00075942 */
extern short votes_no;   /* 0x00075944 */
extern short g_problem_table[10];   /* 0x00075946 */
extern short g_problem_votes[10];   /* 0x0007595a */
extern short g_problem_order[4];   /* 0x0007596e */
extern long city_pop;   /* 0x00075976 */
extern long city_pop_delta;   /* 0x0007597a */
extern long city_assessed_value;   /* 0x0007597e */
extern BOOL g_eval_valid_b;   /* 0x00075982 */
extern short g_center_x;   /* 0x00075984 */
extern short g_center_y;   /* 0x00075986 */
extern long g_pollution_max_loc;   /* 0x00075988 */
extern byte * map_tem2_ptrs[60];   /* 0x0007598c */
extern byte * map_tem_ptrs[60];   /* 0x00075a7c */
extern byte * terrain_mem_ptrs[30];   /* 0x00075b6c */
extern CITY_HEADER cityfile_buf;   /* 0x00075be4 */
extern byte city_file_buffer[27120];   /* 0x00075c64 */
extern byte g_map_tem;   /* 0x00075fcc */
extern byte g_map_tem2;   /* 0x00076f6c */
extern byte g_terrain_mem2;   /* 0x00077f0c */
extern short sim_map[12000];   /* 0x0007c654 */
extern TASK task_tcb_array[5];   /* 0x00082428 */
extern TASK_TIMER task_timer_table[5];   /* 0x00082478 */
extern long task_stack_top;   /* 0x000824a0 */
extern void * task_stack_limit;   /* 0x000824a4 */
extern TASK * g_current_task;   /* 0x000824a8 */
extern TASK * task_next_ptr;   /* 0x000824ac */
extern short task_count;   /* 0x000824b0 */
extern long g_total_funds;   /* 0x000824b2 */
extern char city_name[22];   /* 0x000824b6 */
extern char default_city_name[];   /* 0x000582ce - "HERESVILLE" */
extern short g_map_cursor;   /* 0x000824cc */
extern short g_map_view_y;   /* 0x000824ce */
extern short g_map_view_w;   /* 0x000824d0 */
extern short g_map_view_h;   /* 0x000824d2 */
extern BOOL g_opt_auto_goto;   /* 0x000824d4 */
extern BOOL g_opt_bg_window_update;   /* 0x000824d6 */
extern ushort g_map_offscreen[9728];   /* 0x000824d8 */
extern ushort map_view_pixels[9728];   /* 0x000824d8 */
extern BOOL g_cursor_box_blink;   /* 0x000870d8 */
extern BOOL g_view_box_drawn;   /* 0x000870da */
extern char g_message_ticker_text[50];   /* 0x000870dc */
extern GRECT g_win0_clip_rect;   /* 0x0008710e */
extern GRECT g_view_box_rect;   /* 0x00087116 */
extern GRECT g_win1_clip_rect;   /* 0x0008711e */
extern GRECT g_win2_clip_rect;   /* 0x00087126 */
extern BOOL g_cursor_box_drawn;   /* 0x0008712e */
extern GRECT g_cursor_box_rect;   /* 0x00087130 */
extern MINIMAP_ROW g_minimap_bitmap[100];   /* 0x00087138 */
extern byte g_graph_bitmap[5120];   /* 0x00088c38 */

/* ---- 500 function prototypes ---- */
void _start(long basepage);   /* 0x30000 */
void gemdos(void);   /* 0x300ba */
void bios(void);   /* 0x300c4 */
long xbios(XBIOS_FN fn,...);   /* 0x300ce */
int bdos(short fn,long p);   /* 0x300d8 */
void chkstk(void);   /* 0x300f0 */
uint run_title_screen(void);   /* 0x3012c */
SCENARIO_ID select_scenario(void);   /* 0x30232 */
SCENARIO_ID load_scenario(void);   /* 0x30348 */
void obj_set_state(OBJECT *tree,short obj,ushort statebits);   /* 0x303c6 */
void obj_clr_state(OBJECT *tree,short obj,ushort statebits);   /* 0x303e4 */
void obj_select(OBJECT *tree,short obj);   /* 0x30404 */
void obj_deselect(OBJECT *tree,short obj);   /* 0x3041c */
BOOL obj_is_selected(OBJECT *tree,short obj);   /* 0x30434 */
short obj_is_enabled(OBJECT *tree,short obj);   /* 0x3045a */
void obj_calc_offset(OBJECT *tree,short obj,GRECT *rect);   /* 0x30480 */
void obj_draw1(OBJECT *tree,short depth);   /* 0x304d2 */
void obj_toggle_redraw(OBJECT *tree,short obj);   /* 0x30506 */
void obj_check_selected(OBJECT *tree,short obj);   /* 0x30532 */
short obj_check_deselected(OBJECT *tree,short obj);   /* 0x3055c */
short obj_get_next(OBJECT *tree,short obj);   /* 0x30586 */
void menu_enable_item(MENU_ITEM item);   /* 0x305d6 */
void menu_disable_item(MENU_ITEM item);   /* 0x305f2 */
void obj_draw_tree(OBJECT *tree,short startob,short depth,void *callback);   /* 0x3060e */
short run_centered_dialog(OBJECT *tree,short start_obj,GRECT *rect,ushort flags);   /* 0x3068a */
void xywh_to_corners(GRECT *xywh,GRECT *corners);   /* 0x3078e */
void set_clip(short clip_flag,GRECT *rect_xywh);   /* 0x307be */
char * get_rsc_string(RSC_STRING id);   /* 0x307e6 */
void * obj_get_spec(OBJECT *tree,short obj);   /* 0x30806 */
OBJECT * get_tree(RSC_TREE tree);   /* 0x30828 */
void * get_rsc_image(RSC_IMAGE id);   /* 0x30844 */
void draw_window_object(int win,short obj);   /* 0x30864 */
void win_get(WINDOW_ID win,WIND_FIELD field,GRECT *out);   /* 0x308c8 */
void win_set(WINDOW_ID win,WIND_FIELD field,GRECT *vals);   /* 0x30900 */
short win_calc(WIND_CALC type,short kind,GRECT *in,GRECT *out);   /* 0x30938 */
void calc_window_work_area(WINDOW_ID win,GRECT *rect);   /* 0x3096e */
WINDOW_ID win_find_by_handle(short handle);   /* 0x30a44 */
WINDOW_ID get_top_window(void);   /* 0x30a7c */
int create_window(WINDOW_ID win,ushort kind,OBJECT *tree,void *spec);   /* 0x30aae */
void delete_window(WINDOW_ID win);   /* 0x30be6 */
void open_window(WINDOW_ID win,GRECT *xywh);   /* 0x30c2e */
void close_window(WINDOW_ID win,GRECT *xywh);   /* 0x30ca4 */
void redraw_window(int handle,GRECT *clip);   /* 0x30d0a */
void redraw_all_windows(void);   /* 0x30dde */
short ud_draw_image(PARMBLK *pb);   /* 0x30e2a */
short dos_open(char *filename);   /* 0x311bc */
short dos_create(char *filename);   /* 0x311f4 */
short file_error_alert(short gemdos_err);   /* 0x3122c */
BOOL file_selector(char *ext,char *path,char *title);   /* 0x31262 */
void split_path(char *path,char *dir,char *name,char *ext);   /* 0x31382 */
void build_fsel_path(char *path,char *ext);   /* 0x31426 */
void get_cwd(char *buf);   /* 0x31458 */
short obj_is_visible(OBJECT *tree,short obj);   /* 0x314a0 */
short find_selected_radio(OBJECT *tree,short obj);   /* 0x314e6 */
short handle_dialog_key(OBJECT *tree,short *out_obj);   /* 0x31546 */
BOOL wait_event(OBJECT *form,short start_obj);   /* 0x315fa */
BOOL handle_form_object(OBJECT *tree,int *obj);   /* 0x316b8 */
short run_window_dialog(OBJECT *tree,short timeout_sec,void *arg3,ushort phase);   /* 0x31764 */
short Rand2(short range);   /* 0x31974 */
ulong sim_rand(int range);   /* 0x3197e */
short Rand(short range);   /* 0x31988 */
short mixrand(void);   /* 0x319cc - the core additive RNG (was mislabeled srand) */
BOOL rc_intersect(GRECT *r1,GRECT *r2);   /* 0x319e6 */
BOOL rect_equal(GRECT *p1,GRECT *p2);   /* 0x31a44 */
BOOL in_map_bounds(short x,short y);   /* 0x31a58 */
char * strrchr(char *s,short c);   /* 0x31a6c */
char * strncpy(char *dest,char *src,short limit);   /* 0x31a8a */
char * strupr(char *s);   /* 0x31aa4 */
char * strcat(char *dest,char *src);   /* 0x31ac6 */
short strlen(char *s);   /* 0x31adc */
char * strcpy(char *dest,char *src);   /* 0x31aee */
char * memset(char *dest,short data,ushort len);   /* 0x31afe */
void memsetw(short *dst,short val,short nwords);   /* 0x31b16 */
char * memcpy(char *dest,char *src,ushort len);   /* 0x31b3a */
long ldiv(long a,long b);   /* 0x31b7e */
long lmul(long a,long b);   /* 0x31ba2 */
long lrem(long a,long b);   /* 0x31bc4 */
ulong ldivu(ulong a,ulong b);   /* 0x31be2 */
ulong lmulu(ulong a,ulong b);   /* 0x31bee */
ulong lremu(ulong a,ulong b);   /* 0x31bfa */
long i_lmul(void);   /* 0x31c08 */
ulonglong i_ldiv(void);   /* 0x31c24 */
void blit_bitmap(MFDB *src_mfdb,GRECT *src_rect,ushort *dst_pos);   /* 0x31cc2 */
APP_INIT_STATE gem_init(void);   /* 0x32254 */
void app_shutdown(APP_INIT_STATE state);   /* 0x325ca */
void mainloop(void);   /* 0x32686 */
void main_task(void);   /* 0x326f4 */
void main(void);   /* 0x3272c */
void sim_task(void);   /* 0x327ec */
void do_sim_init(void);   /* 0x32b3a */
short sim_control(void);   /* 0x32b9c */
void init_power_scan(void);   /* 0x32bf0 */
void decay_traffic(void);   /* 0x32c50 */
void decay_rate_of_growth(void);   /* 0x32cac */
void sim_init_newcity(void);   /* 0x32d22 */
void sim_init_loadcity(void);   /* 0x32e1c */
void init_funding_levels(void);   /* 0x32fb0 */
void init_scenario(void);   /* 0x32ffa */
void pack_misc_state(void);   /* 0x33064 */
void sim_frame(void);   /* 0x33106 */
void sim_reset_counters(void);   /* 0x339b4 */
void update_history_10yr(void);   /* 0x33a72 */
void update_history_120yr(void);   /* 0x33d38 */
ulong collect_tax(void);   /* 0x33f00 */
void map_scan(void);   /* 0x341ac */
void do_rail(void);   /* 0x342e4 */
void do_rad_tile(void);   /* 0x343a0 */
short move_sim_pos(int dir);   /* 0x343d4 - 1 if the cursor moved, 0 if clamped at an edge */
void do_disasters(void);   /* 0x34478 */
ulong do_scenario_disaster(void);   /* 0x345ca */
void make_meltdown(void);   /* 0x346fc */
void make_earthquake(void);   /* 0x3473c */
void make_explosion(int x,int y);   /* 0x34806 */
void make_fire(void);   /* 0x34896 */
void start_fire(void);   /* 0x34928 */
BOOL is_vulnerable_tile(uint tile);   /* 0x349c4 */
void make_flood(void);   /* 0x349fe */
void do_flood(void);   /* 0x34b30 */
short make_traffic(short dest_type);   /* 0x34c3a */
void traffic_scan(void);   /* 0x34c9c */
void push_pos(void);   /* 0x34d7a */
void pull_pos(void);   /* 0x34dae */
short find_perimeter_road(void);   /* 0x34de2 */
short try_drive(void);   /* 0x34e76 */
short try_go(uint push);   /* 0x34eca */
ulong get_from_map(short dir);   /* 0x34f48 */
short drive_done(void);   /* 0x35052 */
short road_test(uint tile);   /* 0x350a0 */
void generate_terrain(void);   /* 0x350da */
void make_island(void);   /* 0x35122 */
void make_lakes(void);   /* 0x3521e */
void set_river_start(void);   /* 0x352ce */
void do_trees(void);   /* 0x3530e */
void tree_splash(short x,short y);   /* 0x3535c */
void smooth_river(void);   /* 0x35406 */
void smooth_trees(void);   /* 0x354e8 */
void do_rivers(void);   /* 0x355e0 */
void do_big_river(void);   /* 0x3565a */
void do_small_river(void);   /* 0x356d8 */
void move_river_pos(uint dir);   /* 0x35754 */
void plot_big_river(void);   /* 0x35798 */
void plot_small_river(void);   /* 0x357ca */
void put_river_tile(int tile,int dx,int dy);   /* 0x357fc */
short rand_min2(short range);   /* 0x35896 */
void compute_history_scale(void);   /* 0x358ce */
void reset_sim_state(void);   /* 0x35b3c */
void detect_city_problems(void);   /* 0x35cb4 */
void announce_city_growth(void);   /* 0x36054 */
void check_scenario_result(SCENARIO_ID scenario);   /* 0x36140 */
short send_message(MSG msg);   /* 0x3625c */
void set_message(MSG msg);   /* 0x3627a */
void send_message_once(MSG msg);   /* 0x3628a */
void send_message_at(MSG msg,short x,short y);   /* 0x362ae */
void city_evaluation(void);   /* 0x362d4 */
void eval_init(void);   /* 0x36314 */
void calc_city_value(void);   /* 0x36378 */
void calc_city_pop(void);   /* 0x3641c */
void eval_problems(void);   /* 0x364d4 */
void vote_problems(void);   /* 0x365e4 */
ulong calc_traffic_average(void);   /* 0x3664a */
int calc_unemployment(void);   /* 0x366d2 */
int get_fire_rate(void);   /* 0x3675e */
void calc_city_score(void);   /* 0x36788 */
void eval_vote(void);   /* 0x36b20 */
void smooth_police_effect(void);   /* 0x36b62 */
void growth_rate_scan(void);   /* 0x36b92 */
int get_tile_population(TILE_TYPE tile);   /* 0x36cea */
void pollution_landvalue_scan(void);   /* 0x36d44 */
short get_tile_pollution(int tile);   /* 0x37006 */
int dist_to_center(int x,int y);   /* 0x3706e */
void crime_scan(void);   /* 0x370dc */
void smooth_pollution_map(void);   /* 0x371e4 */
void smooth_map(void);   /* 0x372c8 */
void smooth_map2(void);   /* 0x373a8 */
void smooth_coverage_map(void);   /* 0x37488 */
void smooth_police_map(void);   /* 0x37574 */
void calc_com_rate(void);   /* 0x37660 */
void init_map_pointers(void);   /* 0x376f6 */
void process_map_tile(void);   /* 0x3783e */
void do_service_zone(void);   /* 0x378b0 */
void draw_ind_smoke(int powered);   /* 0x37954 */
void do_industrial(int powered);   /* 0x37bac */
void do_commercial(int powered);   /* 0x37cae */
void do_road_tile(int powered);   /* 0x37db0 */
void set_road_traffic_tile(void);   /* 0x37ef8 */
short eval_land_value(void);   /* 0x37f2c - land-value class 0..3 */
void grow_residential(int pop,short land_value);   /* 0x37fa2 */
void plop_com_zone(short value,short density);   /* 0x38060 */
void plop_ind_zone(short value,short density);   /* 0x380ba */
void adjust_rog(int delta);   /* 0x380da */
void build_zone(int value,int density);   /* 0x3811a */
void do_com_out(int value,short density);   /* 0x382fa */
void do_ind_out(int value,short density);   /* 0x3833e */
short res_tile_density(TILE_TYPE tile);   /* 0x38382 */
short com_pop_level(TILE_TYPE tile);   /* 0x383a2 */
short ind_pop_level(TILE_TYPE tile);   /* 0x383ce */
void eval_lot(int value);   /* 0x383f6 */
void res_plop(int value,int density);   /* 0x384e2 */
void com_plop(int value,int density);   /* 0x38504 */
void ind_plop(int value,int density);   /* 0x38526 */
short eval_lot_tile(int x,int y);   /* 0x38548 */
short drop_service_effect(int base_tile);   /* 0x3860a */
short eval_residential(void);   /* 0x38722 */
short eval_commercial(int traffic);   /* 0x387a8 */
short eval_industrial(int traffic);   /* 0x387e0 */
int res_zone_pop(void);   /* 0x387f6 */
BOOL is_residential_tile(TILE_TYPE tile);   /* 0x38866 */
BOOL is_commercial_tile(TILE_TYPE tile);   /* 0x38884 */
BOOL is_industrial_tile(TILE_TYPE tile);   /* 0x388a2 */
short update_tile_power(void);   /* 0x388c0 */
void pop_density_scan(void);   /* 0x38910 */
void push_power_stack(void);   /* 0x38afc */
void set_power_bit(void);   /* 0x38b30 */
uint check_power(void);   /* 0x38b5c */
short get_power_bit(uint x,int y);   /* 0x38baa */
void do_road(void);   /* 0x38be2 */
ulong do_bridge(void);   /* 0x38d30 */
int dist_to_sprite(void);   /* 0x390c0 */
void do_fire(void);   /* 0x3910e */
void fire_zone(int x,int y,TILE_TYPE tile);   /* 0x39264 */
void do_special_zone(int powered);   /* 0x39308 */
void draw_stadium_tiles(TILE_TYPE base_tile);   /* 0x396b0 */
void gen_airport_sprites(void);   /* 0x39740 */
void draw_special_anim_tiles(int x,int y);   /* 0x3978c */
void do_meltdown(short x,short y);   /* 0x39802 */
void draw_zone_area(TILE_TYPE base_tile,int size);   /* 0x3993a */
short sim_request_loadcity(void);   /* 0x399ba */
short sim_request_newcity(void);   /* 0x399dc */
short sim_request_pause(void);   /* 0x399fe */
void task_sched_timer(TASK *task,long ticks);   /* 0x39a3c */
short task_create(short stack_size,short queue_mode,short start_delay,void *entry);   /* 0x39a74 */
short task_current_task_index(void);   /* 0x39b1a */
TASK * task_park(long delay);   /* 0x39b3e */
TASK * task_activate(short slot);   /* 0x39bac */
void task_vbl_tick(void);   /* 0x39be8 */
void * task_vbl_install(void *old_handler,void *new_handler,short do_save_state);   /* 0x39c14 */
void task_scheduler(void);   /* 0x39da2 */
void task_init(void);   /* 0x39df2 */
void task_shutdown(void);   /* 0x39e72 */
void task_yield(long ticks);   /* 0x39e7c */
short task_resume(short slot);   /* 0x39ea6 */
void * task_get_stack_ptr(void);   /* 0x39ed4 */
void init_rci_demand(void);   /* 0x39ee4 */
void calc_demand_fraction(int percent,short *out);   /* 0x39f0c */
void calc_rci_percent(void);   /* 0x39f5a */
void calc_rci_bar_fractions(void);   /* 0x39faa */
void update_budget_row(int row,int redraw);   /* 0x39fe2 */
void draw_budget_balance(int redraw);   /* 0x3a084 */
void setup_budget_dialog(short mode,void *arg);   /* 0x3a11c */
void calc_budget_funding(int show_dialog,void *msg);   /* 0x3a27a */
void wait_event2(OBJECT *tree,short obj,short arrow);   /* 0x3a582 */
void new_city_dialog(void);   /* 0x3a7c4 */
void start_new_city(BOOL is_startup);   /* 0x3a8c4 */
void load_misc_state(void);   /* 0x3a99e */
void save_misc_state(void);   /* 0x3aa5c */
BOOL confirm_save(void);   /* 0x3aab4 */
int load_city(char *src_name,SCENARIO_ID scene);   /* 0x3ab04 */
short save_city(char *filename);   /* 0x3ad8a */
uint toupper(uint c);   /* 0x3afba */
long atol(char *str);   /* 0x3afe0 */
short strnicmp(char *s1,char *s2,short n);   /* 0x3b04e */
void copy_protection_check_task(void);   /* 0x3b098 */
void protection_answer(short challenge,char *out_str,uint *out_val);   /* 0x3b32a */
void handle_menu_select(MENU_ITEM title,MENU_ITEM item);   /* 0x3b3d0 */
void menu_check_item(void);   /* 0x3b7d8 */
void animate_tiles(int *rect);   /* 0x3b86a */
void draw_map_tile(short *map_xy,ushort col,short row);   /* 0x3b8d0 */
void set_win_title(WINDOW_ID win);   /* 0x3b9b2 */
void reset_main_window(void);   /* 0x3bafa */
void zoom_window(void);   /* 0x3bb2e */
void update_map_sliders(BOOL redraw);   /* 0x3bc22 */
void handle_map_scroll_message(AES_MSG *msg);   /* 0x3be1c */
void handle_edit_key(uint key);   /* 0x3bfd2 */
void draw_rci_graph(WINDOW_ID in_redraw);   /* 0x3c188 */
void tick_status_messages(void);   /* 0x3c2da */
void update_tool_affordability(WINDOW_ID redraw);   /* 0x3c308 */
void ask_power_plant_type(TOOL_TYPE tool,BOOL ask_type);   /* 0x3c3aa */
void refresh_window(GRECT *rect);   /* 0x3c4ac */
void edit_window_loop(void);   /* 0x3c534 */
void refresh_window2_task(void);   /* 0x3c81a */
void blink_map_cursor(void);   /* 0x3ca00 */
void do_pending_budget(void);   /* 0x3cada */
BOOL menu_title_normal(uint key);   /* 0x3cb06 */
BOOL handle_win_message(AES_MSG *msg);   /* 0x3cda0 */
void win_event_loop(void);   /* 0x3ce62 */
void run_evaluation_dialog(GRECT *rect);   /* 0x3cf72 */
void format_dollars(char *dest, long value, short width, short flags);   /* 0x3d286 */
void format_money_commas(char *buf,long amount,int width,int abbreviate);   /* 0x3d2c6 */
char * format_int_rjust(char *dest, long value, short width);   /* 0x3d372 */
short abs(short n);   /* 0x3d3e4 */
BOOL is_auto_bulldozable(TILE_TYPE tile);   /* 0x3d3fe */
do_tool(pos): applies the current build tool (g_current_tool) at a map position. Reads the 16-byte tool descriptor at tool_table (0x5cfb0)[tool] = {cost, tile id, footprint size @+3, flags @+4, ...}, checks funds (tool_cost_table[tool]) and terrain, auto-bulldozes if needed, stamps the tile(s), and charges the cost. Returns a placement result code. Central handler for all palette + keyboard build actions. */ short do_tool(int *pos);   /* 0x3d438 */
void dialog_interact(short btn_mask);   /* 0x3d7a6 */
void connect_zone_borders(short x,short y,int size);   /* 0x3da40 */
short do_bulldoze(int x,int y);   /* 0x3db5c */
void put_rubble(int x,int y,int size);   /* 0x3dc90 */
short get_zone_size(int tile);   /* 0x3dd1c */
short get_zone_origin_offset(int tile,int *dx,int *dy);   /* 0x3dd72 */
void funds_check_afford(void);   /* 0x3dea8 */
void funds_deduct(void);   /* 0x3deb4 */
short connect_tile(uint x,uint y,void *tile_ptr,CONNECT_CMD command);   /* 0x3deba */
void lay_doze(void);   /* 0x3df40 */
void conn_tile(void);   /* 0x3df74 */
void do_roads(void);   /* 0x3dfbe */
void lay_rail(void);   /* 0x3e0c6 */
void lay_wire(void);   /* 0x3e1ce */
void fix_zone(void);   /* 0x3e2d6 */
void fix_single_tile(void);   /* 0x3e314 */
uint neutralize_road(void);   /* 0x3e5ba */
connect_tile spend. */ short funds_commit(short result,long funds);   /* 0x3e5d4 */
void draw_map_view_box(GRECT *rect);   /* 0x3e5e2 */
void erase_map_view_box(void);   /* 0x3e664 */
void draw_editor_cursor_box(short *pt);   /* 0x3e68e - pt = {x,y} in tiles */
void erase_editor_cursor_box(void);   /* 0x3e70e */
BOOL clip_rect_to_bounds(short *rect,short *bounds);   /* 0x3e736 */
void draw_graph(short graph_win,short *data,GRECT *clip_rect);   /* 0x3e79a */
void show_notice(MSG msg_code);   /* 0x3e930 */
void flush_pending_message(void);   /* 0x3e98c */
void send_messages(void);   /* 0x3e9c6 */
void clear_messages(void);   /* 0x3ec9a */
void restore_message(void);   /* 0x3ed04 */
void refresh_notice_window(void);   /* 0x3ed1e */
void bring_win_to_top(void);   /* 0x3ed44 */
void recenter_map_view(void);   /* 0x3ef84 */
void set_map_view_pos(int x,int y);   /* 0x3efd0 */
BOOL timer_expired(long *last_tick,ushort interval);   /* 0x3f016 */
void run_zone_query_dialog(uint x,uint y);   /* 0x3f044 */
QUERY_LEVEL map_overlay_level(OVERLAY_TYPE overlay,short x,short y);   /* 0x3f21e */
void refresh_map_window(void);   /* 0x3f36c */
void update_win_name(void);   /* 0x3f38c */
short setup_map_legends(WINDOW_ID win);   /* 0x3f40e */
void handle_map_overview_click(void);   /* 0x3f706 */
void maps_window_loop(void);   /* 0x3f7a6 */
void draw_minimap_base(void);   /* 0x3f94c */
void draw_minimap_transport(void);   /* 0x3fa12 */
void draw_minimap_power(void);   /* 0x3fb12 */
void draw_minimap_overlay(byte *src);   /* 0x3fc14 */
void draw_minimap_coverage(int *src,int color);   /* 0x3fca2 */
void draw_map_icon8(void *dst,MAP_ICON icon,short x,short y);   /* 0x3fd12 */
void refresh_graph_window(void);   /* 0x3fd76 */
void update_win_name2(void);   /* 0x3fd82 */
void update_graph_window(short redraw);   /* 0x3fdfe */
void draw_history_graph(int redraw);   /* 0x3fe34 */
void graphs_window_loop(void);   /* 0x401d4 */
void clear_graph_bitmap(void);   /* 0x40358 */
void set_blit_source(void *src,short mode,long tilesize);   /* 0x40376 */
void set_line_draw_mode(BOOL xor_mode);   /* 0x40390 */
void draw_line(short x1,short y1,short x2,short y2,COLOR color);   /* 0x403d6 */
void clip_draw_line(short x1,short y1,short x2,short y2,COLOR color);   /* 0x40512 */
void set_graph_clip_rect(short xmin,short ymin,short xmax,short ymax);   /* 0x40650 */
void lzss_decompress_init(void *src,short nbytes);   /* 0x40662 */
long lzss_decompress(byte *dst,int nbytes);   /* 0x406a2 */
short buffile_open(char *path);   /* 0x407c6 */
int buffile_read(void *buf,short len);   /* 0x407f4 */
void buffile_close(void);   /* 0x4085c */
void move_objects(void);   /* 0x4086c */
void do_ship_sprite(void);   /* 0x408da */
BOOL ship_can_turn(TILE_TYPE tile,SPRITE_DIR8 dir,SPRITE_DIR8 new_dir);   /* 0x40b2e */
void do_monster_sprite(void);   /* 0x40b7a */
uint do_train_sprite(void);   /* 0x40e52 */
void do_tornado_sprite(void);   /* 0x40fd4 */
BOOL is_sprite_off_map(SPRITE_TYPE sprite);   /* 0x410f0 */
void do_explosion(void);   /* 0x41128 */
void update_helicopter(void);   /* 0x41210 */
void update_airplane(void);   /* 0x4134e */
SPRITE_DIR8 get_sprite_dir(int x1,int y1,int x2,int y2);   /* 0x41452 */
void do_sprite_crash(SPRITE_TYPE sprite);   /* 0x414e6 */
int get_sprite_dist(int x1,int y1,int x2,int y2);   /* 0x415d0 */
BOOL check_sprite_collision(SPRITE_TYPE sprite1,SPRITE_TYPE sprite2);   /* 0x41620 */
SPRITE_DIR8 turn_toward_dir(SPRITE_DIR8 dir,SPRITE_DIR8 target_dir);   /* 0x416a0 */
void destroy_tile_at(uint x,uint y);   /* 0x416f8 */
BOOL is_transit_tile(TILE_TYPE tile);   /* 0x417b6 */
void make_explosion_at(int x,int y);   /* 0x417ec */
BOOL is_rail_tile(TILE_TYPE tile);   /* 0x41886 */
TILE_TYPE get_tile_at_pixel(uint x,uint y);   /* 0x418b8 */
void generate_train(int x,int y);   /* 0x41906 */
void make_tornado(void);   /* 0x4194c */
void generate_helicopter(int x,int y);   /* 0x419b6 */
void generate_airplane(int x,int y);   /* 0x41a38 */
void spawn_monster(void);   /* 0x41ac2 */
void make_air_crash(void);   /* 0x41bcc */
void spawn_ship(void);   /* 0x41c30 */
void spawn_sprite(int x,int y,short dir);   /* 0x41d34 */
void draw_all_sprites(void);   /* 0x41d7a */
void draw_sprite_map_markers(void);   /* 0x41e80 */
void random_init(void);   /* 0x41fd6 */
void send_disaster_message(MSG msg,short x,short y);   /* 0x42004 */
void set_disaster_message(MSG msg,short x,short y);   /* 0x42048 */
short draw_sprite(SPRITE_TYPE type,short frame,short x,short y);   /* 0x42084 - returns 1 if drawn, 0 if off-view */
void blit_offscreen(SPRITE_FRAME *src,ushort *pos);   /* 0x421ba */
void blit_offscreen_masked(SPRITE_FRAME *src,short *pos,GRECT *clip);   /* 0x42454 */
void play_sfx(SOUND_FX effect);   /* 0x42582 */
void play_bulldoze_sound(void);   /* 0x425ac */
void play_drag_tick_sound(void);   /* 0x425d4 */
void play_helicopter_sound(void);   /* 0x425ec */
void play_helicopter_sound2(void);   /* 0x42614 */
void sound_stop(void);   /* 0x4262c */
void play_sound(SOUND_FX sound,short arg);   /* 0x4264e */
short sound_voice_free(short voice);   /* 0x4267a */
void sound_vbl(void);   /* 0x42692 */
void sound_silence_super(void);   /* 0x426a0 */
void sound_load_dispatch(void);   /* 0x426ae */
byte sound_player(void);   /* 0x426c0 */
void sound_silence(void);   /* 0x42872 */
void sound_load_voice(void);   /* 0x428fa */
void sound_sequencer(void);   /* 0x42a4a */
void sound_voice1_update(void);   /* 0x42a72 */
void sound_voice2_update(void);   /* 0x42b2c */
void sound_voice3_update(void);   /* 0x42be6 */
byte sound_lfsr(void);   /* 0x4309c */
void linea_init(void);   /* 0x430c4 */
void show_mouse(void);   /* 0x430ce */
void hide_mouse(void);   /* 0x430e8 */
short appl_init(void);   /* 0x43122 */
short appl_exit(void);   /* 0x4314c */
short appl_read(short ap_rid,short length,void *pbuff);   /* 0x43158 */
short appl_write(short ap_wid,short length,void *pbuff);   /* 0x43160 */
short appl_find(char *pname);   /* 0x43174 */
short appl_tplay(void *tbuffer,short tlength,short tscale);   /* 0x43184 */
short appl_trecord(void *tbuffer,short tlength);   /* 0x4318c */
EVNT_MASK evnt_multi(EVNT_MASK flags,short bclk,short bmsk,short bstate,short m1flags,short m1x, short m1y,short m1w,short m1h,short m2flags,short m2x,short m2y,short m2w, short m2h,short *mepbuff,short tlc,short thc,short *pmx,short *pmy,short *pmb, short *pks,short *pkc,short *pkr,short *pbr);   /* 0x431a0 */
short form_do(OBJECT *form,short start);   /* 0x431de */
short form_error(short errnum);   /* 0x431f2 */
short form_dial(FORM_DIAL_MODE dtype,short x1,short y1,short w1,short h1,short x2,short y2,short w2, short h2);   /* 0x431fa */
short form_center(OBJECT *tree,short *pcx,short *pcy,short *pcw,short *pch);   /* 0x4320a */
short form_alert(short defbut,char *astr);   /* 0x43228 */
short fsel_exinput(char *path,char *file,short *button,char *label);   /* 0x4323c */
long aes_ctrl(void);   /* 0x432d8 */
short gem_fsel_dialog(void);   /* 0x432f2 */
short graf_handle(short *pwchar,short *phchar,short *pwbox,short *phbox);   /* 0x433de */
short graf_mkstate(short *pmx,short *pmy,short *pmstate,short *pkstate);   /* 0x433e6 */
short graf_mouse(GRAF_CURSOR m_number,void *m_addr);   /* 0x43400 */
short graf_movebox(short w,short h,short srcx,short srcy,short dstx,short dsty);   /* 0x43414 */
short graf_growbox(short x1,short y1,short w1,short h1,short x2,short y2,short w2,short h2);   /* 0x4341c */
short graf_shrinkbox(short x1,short y1,short w1,short h1,short x2,short y2,short w2,short h2);   /* 0x43424 */
short menu_bar(OBJECT *tree,short showflag);   /* 0x43434 */
short menu_icheck(OBJECT *tree,MENU_ITEM item,short checked);   /* 0x4343c */
short menu_ienable(OBJECT *tree,short itemnum,short enableflag);   /* 0x43444 */
short menu_tnormal(OBJECT *tree,short titlenum,BOOL normalflag);   /* 0x4344c */
short menu_text(OBJECT *tree,short inum,char *text);   /* 0x43460 */
short objc_add(OBJECT *tree,short parent,short child);   /* 0x43488 */
short objc_delete(OBJECT *tree,short delob);   /* 0x43490 */
short objc_draw(OBJECT *tree,short drawob,short depth,short xc,short yc,short wc,short hc);   /* 0x43498 */
short objc_find(OBJECT *tree,short startob,short depth,short mx,short my);   /* 0x434a0 */
short objc_order(OBJECT *tree,short mov_obj,short newpos);   /* 0x434a8 */
short objc_change(OBJECT *tree,short drawob,short xc,short yc,short wc,short hc,short newstate, short redraw);   /* 0x434b0 */
void aes_tailA(void);   /* 0x434b6 */
short objc_offset(OBJECT *tree,short obj,short *poffx,short *poffy);   /* 0x434c4 */
short objc_edit(OBJECT *tree,short obj,short inchar,short *idx,short kind);   /* 0x434e6 */
short rsrc_load(char *rsname);   /* 0x43510 */
short rsrc_free(void);   /* 0x43520 */
void * rsrc_gaddr(R_TYPE type,short index);   /* 0x4352c */
short wind_create(short kind,short wx,short wy,short ww,short wh);   /* 0x4356a */
short wind_open(short handle,short wx,short wy,short ww,short wh);   /* 0x43572 */
short wind_close(short handle);   /* 0x4357a */
short wind_delete(short handle);   /* 0x43582 */
short wind_set(short handle,WIND_FIELD field,short w1,short w2,short w3,short w4);   /* 0x4358a */
short wind_find(short mx,short my);   /* 0x43592 */
short wind_update(WIND_UPDATE begend);   /* 0x4359a */
short wind_new(void);   /* 0x435a2 */
void aes_tailB(void);   /* 0x435a8 */
short wind_get(short handle,WIND_FIELD field,short *pw1,short *pw2,short *pw3,short *pw4);   /* 0x435b2 */
short wind_calc(WIND_CALC type,short kind,short x,short y,short w,short h,short *px,short *py, short *pw,short *ph);   /* 0x435d0 */
short aes_call(void);   /* 0x435ee */
short aes_call2(void);   /* 0x4362a */
void vdi_1in(void);   /* 0x43652 */
short vswr_mode(short handle,WRITE_MODE mode);   /* 0x4367c */
short vsl_type(short handle,short style);   /* 0x43680 */
void vsl_udsty(short handle,short pattern);   /* 0x43684 */
short vsl_color(short handle,COLOR color);   /* 0x43688 */
short vsm_type(short handle,short symbol);   /* 0x4368c */
short vsm_color(short handle,short color);   /* 0x43690 */
short vst_rotation(short handle,short angle);   /* 0x43694 */
short vst_font(short handle,short font);   /* 0x43698 */
short vst_color(short handle,short color);   /* 0x4369c */
short vst_effects(short handle,short effects);   /* 0x436a0 */
short vsf_interior(short handle,FILL_PATTERN style);   /* 0x436a4 */
short vsf_style(short handle,short index);   /* 0x436a8 */
short vsf_color(short handle,short color);   /* 0x436ac */
short vsf_perimeter(short handle,short per_vis);   /* 0x436b0 */
void v_opnvwk(short *work_in,short *handle,short *work_out);   /* 0x436b4 */
void vdi_0in(void);   /* 0x436f6 */
void v_clsvwk(short handle);   /* 0x4370e */
void v_clswk(short handle);   /* 0x43712 */
void v_clrwk(short handle);   /* 0x43716 */
void v_updwk(short handle);   /* 0x4371a */
void vs_clip(short handle,short clip_flag,GRECT *pxyarray);   /* 0x4371e */
void vdi_ptsin(void);   /* 0x4374a */
void v_pline(short handle,short count,short *pxyarray);   /* 0x4376c */
short vdi_ctrl(void);   /* 0x437fc */
int fp_cmp(float a,float b);   /* 0x4380a */
float fp_neg(float a);   /* 0x43826 */
float fp_itof(long i);   /* 0x43832 */
float fp_ultof(ulong u);   /* 0x4386c */
long fp_ftoi(float f);   /* 0x438a0 */
ulong fp_ftoul(float f);   /* 0x438fc */
float fp_div(float a,float b);   /* 0x4394c */
float fp_sub(float a,float b);   /* 0x439d4 */
float fp_add(float a,float b);   /* 0x439da */
float fp_mul(float a,float b);   /* 0x43a86 */

#endif