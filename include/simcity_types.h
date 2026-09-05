/* simcity_types.h - enums + structs (auto-generated from Ghidra) */
#ifndef SIMCITY_TYPES_H
#define SIMCITY_TYPES_H
typedef enum {
    MONEY_CHEAT_NONE = 0,
    MONEY_CHEAT_M = 1,
    MONEY_CHEAT_MO = 2,
    MONEY_CHEAT_MON = 3,
    MONEY_CHEAT_MONE = 4
} MONEY_CHEAT_STATE;   /* 2B - "MONEY" cheat progress */
#include "ghidra_prelude.h"

typedef enum {
    GEM_INIT_OK = 0,
    GEM_INIT_ERR_BUDGET_WIN = 3,
    GEM_INIT_ERR_GRAPH_WIN = 4,
    GEM_INIT_ERR_MAP_WIN = 5,
    GEM_INIT_ERR_EDIT_WIN = 6,
    GEM_INIT_ERR_RESOLUTION = 7,
    GEM_INIT_ERR_VDI = 8,
    GEM_INIT_ERR_RSC_LOAD = 9,
    GEM_INIT_ERR_APPL = 10
} APP_INIT_STATE;   /* 2B */
typedef enum {
    ALL_WHITE = 0,
    S_AND_D = 1,
    S_AND_NOTD = 2,
    S_ONLY = 3,
    NOTS_AND_D = 4,
    D_ONLY = 5,
    S_XOR_D = 6,
    S_OR_D = 7,
    NOT_SORD = 8,
    NOT_SXORD = 9,
    D_INVERT = 10,
    S_OR_NOTD = 11,
    NOT_S = 12,
    NOTS_OR_D = 13,
    NOT_SANDD = 14,
    ALL_BLACK = 15
} BLIT_RULE;   /* 2B */
typedef enum { NO = 0, YES = 1 } BOOL;   /* 2B */
typedef enum {
    COLOR_BLACK = 0,
    COLOR_DARK_BLUE = 1,
    COLOR_DARK_GREEN = 2,
    COLOR_DARK_CYAN = 3,
    COLOR_DARK_RED = 4,
    COLOR_DARK_MAGENTA = 5,
    COLOR_BROWN = 6,
    COLOR_LIGHT_GRAY = 7,
    COLOR_DARK_GRAY = 8,
    COLOR_BLUE = 9,
    COLOR_GREEN = 10,
    COLOR_CYAN = 11,
    COLOR_RED = 12,
    COLOR_MAGENTA = 13,
    COLOR_YELLOW = 14,
    COLOR_WHITE = 15
} COLOR;   /* 2B */
typedef enum {
    CONNECT_FIX = 0,
    CONNECT_BULLDOZE = 1,
    CONNECT_ROAD = 2,
    CONNECT_WIRE = 3,
    CONNECT_RAIL = 4
} CONNECT_CMD;   /* 2B */
typedef enum {
    DISASTER_FIRE = 2,
    DISASTER_FLOOD = 4,
    DISASTER_AIR_CRASH = 8,
    DISASTER_TORNADO = 16,
    DISASTER_EARTHQUAKE = 32,
    DISASTER_MONSTER = 64
} DISASTER_REQ;   /* 2B */
typedef enum { MU_KEYBD = 1, MU_BUTTON = 2, MU_M1 = 4, MU_M2 = 8, MU_MESAG = 16, MU_TIMER = 32 } EVNT_MASK;   /* 2B */
typedef enum {
    _IOREAD = 1,
    _IOWRT = 2,
    _IOBIN = 4,
    _IODEV = 8,
    _IORW = 128,
    _IOFBF = 256,
    _IONBF = 1024,
    _IOMYBUF = 2048,
    _IOEOF = 4096,
    _IOERR = 16384
} FILE_flag;   /* 2B */
typedef enum {
    IP_HOLLOW = 0,
    IP_1PATT = 1,
    IP_2PATT = 2,
    IP_3PATT = 3,
    IP_4PATT = 4,
    IP_5PATT = 5,
    IP_6PATT = 6,
    IP_SOLID = 7
} FILL_PATTERN;   /* 2B */
typedef enum { FMD_START = 0, FMD_GROW = 1, FMD_SHRINK = 2, FMD_FINISH = 3 } FORM_DIAL_MODE;   /* 2B */
typedef enum {
    ARROW = 0,
    TEXT_CURSOR = 1,
    BUSY_BEE = 2,
    POINTING_HAND = 3,
    FLAT_HAND = 4,
    THIN_CROSS = 5,
    THICK_CROSS = 6,
    OUTLINE_CROSS = 7,
    M_OFF = 256,
    M_ON = 257
} GRAF_CURSOR;   /* 2B */
typedef enum {
    MAP_ICON_SPACE = 2,
    MAP_ICON_MINUS = 15,
    MAP_ICON_0 = 18,
    MAP_ICON_1 = 19,
    MAP_ICON_2 = 20,
    MAP_ICON_3 = 21,
    MAP_ICON_4 = 22,
    MAP_ICON_5 = 23,
    MAP_ICON_6 = 24,
    MAP_ICON_7 = 25,
    MAP_ICON_8 = 26,
    MAP_ICON_9 = 27,
    MAP_ICON_SHIP = 28,
    MAP_ICON_TRAIN = 29,
    MAP_ICON_EXPLOSION = 30,
    MAP_ICON_MONSTER = 31,
    MAP_ICON_TORNADO = 32,
    MAP_ICON_HELICOPTER = 33,
    MAP_ICON_AIRPLANE = 34
} MAP_ICON;   /* 2B */
typedef enum {
    MAP_POP_DENSITY = 5,
    MAP_TRAFFIC = 6,
    MAP_POLLUTION = 7,
    MAP_CRIME = 8,
    MAP_LAND_VALUE = 9,
    MAP_POLICE_RADIUS = 10,
    MAP_RATE_OF_GROWTH = 32,
    MAP_FIRE_RADIUS = 33
} MAP_OVERLAY_MODE;   /* 2B */
typedef enum {
    MAP_VIEW_CITY_FORM = 2,
    MAP_VIEW_POWER = 3,
    MAP_VIEW_TRANSPORT = 4,
    MAP_VIEW_POP_DENSITY = 5,
    MAP_VIEW_TRAFFIC = 6,
    MAP_VIEW_POLLUTION = 7,
    MAP_VIEW_CRIME = 8,
    MAP_VIEW_LAND_VALUE = 9,
    MAP_VIEW_POLICE = 10,
    MAP_VIEW_POP_GROWTH = 32,
    MAP_VIEW_FIRE = 33
} MAP_VIEW_MODE;   /* 2B */
typedef enum {
    MENU_TITLE_DESK = 3,
    MENU_TITLE_FILE = 4,
    MENU_TITLE_OPTIONS = 5,
    MENU_TITLE_DISASTERS = 6,
    MENU_TITLE_WINDOWS = 7,
    MENU_ABOUT = 10,
    MENU_ABOUT_SEP = 11,
    MENU_DESK_ACC1 = 12,
    MENU_DESK_ACC2 = 13,
    MENU_DESK_ACC3 = 14,
    MENU_DESK_ACC4 = 15,
    MENU_DESK_ACC5 = 16,
    MENU_DESK_ACC6 = 17,
    MENU_LOAD_SCENARIO = 19,
    MENU_NEW_CITY = 20,
    MENU_SEP_NEWCITY = 21,
    MENU_LOAD_CITY = 22,
    MENU_SAVE = 23,
    MENU_SAVE_AS = 24,
    MENU_SEP_SAVE = 25,
    MENU_QUIT = 26,
    MENU_AUTO_BULLDOZE = 28,
    MENU_AUTO_BUDGET = 29,
    MENU_AUTO_GOTO = 30,
    MENU_SOUND = 31,
    MENU_SPEED = 32,
    MENU_ANIMATE_ALL = 33,
    MENU_FIRE = 35,
    MENU_FLOOD = 36,
    MENU_AIR_CRASH = 37,
    MENU_TORNADO = 38,
    MENU_EARTHQUAKE = 39,
    MENU_MONSTER = 40,
    MENU_SEP_DISASTER = 41,
    MENU_DISABLE_DISASTERS = 42,
    MENU_MAPS = 44,
    MENU_GRAPHS = 45,
    MENU_BUDGET = 46,
    MENU_EDIT = 47,
    MENU_EVALUATION = 48
} MENU_ITEM;   /* 2B */
typedef enum {
    MSG_NOTICE_IMPEACHMENT = -200,
    MSG_NOTICE_WINNER = -100,
    MSG_NOTICE_MELTDOWN = -43,
    MSG_NOTICE_MEGALOPOLIS = -39,
    MSG_NOTICE_METROPOLIS = -38,
    MSG_NOTICE_CAPITAL = -37,
    MSG_NOTICE_CITY = -36,
    MSG_NOTICE_TOWN = -35,
    MSG_NOTICE_MONSTER = -21,
    MSG_NOTICE_TRAFFIC = -12,
    MSG_NOTICE_CRIME = -11,
    MSG_NOTICE_POLLUTION = -10,
    MSG_SCENARIO_RIO = -8,
    MSG_SCENARIO_BOSTON = -7,
    MSG_SCENARIO_DETROIT = -6,
    MSG_SCENARIO_TOKYO = -5,
    MSG_SCENARIO_BERN = -4,
    MSG_SCENARIO_HAMBURG = -3,
    MSG_SCENARIO_SANFRANCISCO = -2,
    MSG_SCENARIO_DULLSVILLE = -1,
    MSG_NONE = 0,
    MSG_MORE_RESIDENTIAL = 1,
    MSG_MORE_COMMERCIAL = 2,
    MSG_MORE_INDUSTRIAL = 3,
    MSG_MORE_ROADS = 4,
    MSG_MORE_RAIL = 5,
    MSG_NEED_POWER = 6,
    MSG_NEED_STADIUM = 7,
    MSG_NEED_SEAPORT = 8,
    MSG_NEED_AIRPORT = 9,
    MSG_POLLUTION_HIGH = 10,
    MSG_CRIME_HIGH = 11,
    MSG_TRAFFIC_JAMS = 12,
    MSG_NEED_FIRE_DEPT = 13,
    MSG_NEED_POLICE_DEPT = 14,
    MSG_BLACKOUTS = 15,
    MSG_TAX_TOO_HIGH = 16,
    MSG_ROADS_DETERIORATING = 17,
    MSG_FIRE_FUNDING = 18,
    MSG_POLICE_FUNDING = 19,
    MSG_FIRE = 20,
    MSG_MONSTER = 21,
    MSG_TORNADO = 22,
    MSG_EARTHQUAKE = 23,
    MSG_PLANE_CRASH = 24,
    MSG_SHIPWRECK = 25,
    MSG_TRAIN_CRASH = 26,
    MSG_HELICOPTER_CRASH = 27,
    MSG_UNEMPLOYMENT = 28,
    MSG_CITY_BROKE = 29,
    MSG_TOO_MANY_TREES = 30,
    MSG_NEED_PARKS = 31,
    MSG_EXPLOSION = 32,
    MSG_INSUFFICIENT_FUNDS = 33,
    MSG_NEED_BULLDOZE = 34,
    MSG_POP_2000 = 35,
    MSG_POP_10000 = 36,
    MSG_POP_50000 = 37,
    MSG_POP_100000 = 38,
    MSG_POP_500000 = 39,
    MSG_BROWNOUTS = 40,
    MSG_HEAVY_TRAFFIC = 41,
    MSG_FLOOD = 42,
    MSG_MELTDOWN = 43,
    MSG_CANT_BUILD_WATER = 44,
    MSG_CANT_BUILD_HERE = 45,
    MSG_CANT_BULLDOZE = 46
} MSG;   /* 2B */
typedef enum {
    OF_NONE = 0,
    OF_SELECTABLE = 1,
    OF_DEFAULT = 2,
    OF_EXIT = 4,
    OF_EDITABLE = 8,
    OF_RBUTTON = 16,
    OF_LASTOB = 32,
    OF_TOUCHEXIT = 64,
    OF_HIDETREE = 128,
    OF_INDIRECT = 256
} OBJ_FLAGS;   /* 2B */
typedef enum {
    OS_NORMAL = 0,
    OS_SELECTED = 1,
    OS_CROSSED = 2,
    OS_CHECKED = 4,
    OS_DISABLED = 8,
    OS_OUTLINED = 16,
    OS_SHADOWED = 32
} OBJ_STATE;   /* 2B */
typedef enum {
    G_BOX = 20,
    G_TEXT = 21,
    G_BOXTEXT = 22,
    G_IMAGE = 23,
    G_USERDEF = 24,
    G_IBOX = 25,
    G_BUTTON = 26,
    G_BOXCHAR = 27,
    G_STRING = 28,
    G_FTEXT = 29,
    G_FBOXTEXT = 30,
    G_ICON = 31,
    G_TITLE = 32
} OBJ_TYPE;   /* 2B */
typedef enum {
    OVERLAY_POP_DENSITY = 0,
    OVERLAY_LAND_VALUE = 1,
    OVERLAY_CRIME = 2,
    OVERLAY_POLLUTION = 3,
    OVERLAY_GROWTH = 4
} OVERLAY_TYPE;   /* 2B */
typedef enum { PROTECT_UNCHECKED = 0, PROTECT_FAILED = 1, PROTECT_PASSED = 2 } PROTECT_STATE;   /* 2B */
typedef enum {
    QUERY_DENSITY_SPARSE = 0,
    QUERY_DENSITY_LOW = 1,
    QUERY_DENSITY_MEDIUM = 2,
    QUERY_DENSITY_HIGH = 3,
    QUERY_VALUE_LOW = 4,
    QUERY_VALUE_MEDIUM = 5,
    QUERY_VALUE_HIGH = 6,
    QUERY_VALUE_TOP = 7,
    QUERY_CRIME_LITTLE = 8,
    QUERY_CRIME_SOME = 9,
    QUERY_CRIME_MUCH = 10,
    QUERY_CRIME_SEVERE = 11,
    QUERY_POLLUTION_LITTLE = 12,
    QUERY_POLLUTION_SOME = 13,
    QUERY_POLLUTION_MUCH = 14,
    QUERY_POLLUTION_SEVERE = 15,
    QUERY_GROWTH_LOSS = 16,
    QUERY_GROWTH_NONE = 17,
    QUERY_GROWTH_SOME = 18,
    QUERY_GROWTH_RAPID = 19
} QUERY_LEVEL;   /* 2B */
typedef enum {
    RSC_IMG_SQUARE0 = 0,
    RSC_IMG_SQUARE1 = 1,
    RSC_IMG_SQUARE2 = 2,
    RSC_IMG_SQUARE3 = 3,
    RSC_IMG_SQUARE4 = 4,
    RSC_IMG_SQUARE5 = 5,
    RSC_IMG_SQUARE6 = 6,
    RSC_IMG_SQUARE7 = 7,
    RSC_IMG_SQUARE8 = 8,
    RSC_IMG_SQUARE9 = 9,
    RSC_IMG_SQUARE10 = 10,
    RSC_IMG_SQUARE11 = 11
} RSC_IMAGE;   /* 2B */
typedef enum {
    RSTR_LOWRES_ALERT = 0,
    RSTR_ABANDON_CITY = 1,
    RSTR_OVERWRITE = 2,
    RSTR_NOT_CITY_FILE = 3,
    RSTR_SAVE_FAILED = 4,
    RSTR_NO_SCENARIO_DISK = 5,
    RSTR_LOAD_FSEL_TITLE = 6,
    RSTR_SAVE_FSEL_TITLE = 7,
    RSTR_NO_WINDOWS = 8,
    RSTR_ENTER_CITY_NAME = 9,
    RSTR_ENTER_POPULATION = 10
} RSC_STRING;   /* 2B */
typedef enum {
    TREE_NEW_CITY = 0,
    TREE_TERRAFORMING = 1,
    TREE_MENU = 2,
    TREE_ABOUT = 3,
    TREE_SELECT_SPEED = 4,
    TREE_SCENARIO_DULLSVILLE = 5,
    TREE_SCENARIO_SANFRANCISCO = 6,
    TREE_SCENARIO_HAMBURG = 7,
    TREE_SCENARIO_BERN = 8,
    TREE_SCENARIO_TOKYO = 9,
    TREE_SCENARIO_DETROIT = 10,
    TREE_SCENARIO_BOSTON = 11,
    TREE_SCENARIO_RIO = 12,
    TREE_EVALUATION = 13,
    TREE_BUDGET = 14,
    TREE_POWER_PLANT_TYPE = 15,
    TREE_NOTICE_TRAFFIC = 16,
    TREE_NOTICE_CRIME = 17,
    TREE_NOTICE_MELTDOWN = 18,
    TREE_NOTICE_WINNER = 19,
    TREE_NOTICE_IMPEACHMENT = 20,
    TREE_NOTICE_MONSTER = 21,
    TREE_NOTICE_POLLUTION = 22,
    TREE_NOTICE_MEGALOPOLIS = 23,
    TREE_NOTICE_METROPOLIS = 24,
    TREE_NOTICE_CAPITAL = 25,
    TREE_NOTICE_CITY = 26,
    TREE_NOTICE_TOWN = 27,
    TREE_ZONE_QUERY = 28,
    TREE_LEGEND_DENSITY = 29,
    TREE_LEGEND_SERVICES = 30,
    TREE_PROTECT_QUERY = 31,
    TREE_PROTECT_FAILED = 32,
    TREE_PROTECT_PASSED = 33
} RSC_TREE;   /* 2B */
typedef enum {
    R_TREE = 0,
    R_OBJECT = 1,
    R_TEDINFO = 2,
    R_ICONBLK = 3,
    R_BITBLK = 4,
    R_STRING = 5,
    R_IMAGEDATA = 6,
    R_OBSPEC = 7,
    R_TEPTEXT = 8,
    R_TEPTMPLT = 9,
    R_TEPVALID = 10,
    R_IBPMASK = 11,
    R_IBPDATA = 12,
    R_IBPTEXT = 13,
    R_BIPDATA = 14,
    R_FRSTR = 15,
    R_FRIMG = 16
} R_TYPE;   /* 2B */
typedef enum {
    SCENARIO_NONE = 0,
    SCENARIO_DULLSVILLE = 1,
    SCENARIO_SAN_FRANCISCO = 2,
    SCENARIO_HAMBURG = 3,
    SCENARIO_BERN = 4,
    SCENARIO_TOKYO = 5,
    SCENARIO_DETROIT = 6,
    SCENARIO_BOSTON = 7,
    SCENARIO_RIO = 8
} SCENARIO_ID;   /* 2B */
typedef enum { ST_LOW = 0, ST_MEDIUM = 1, ST_HIGH = 2 } SCREEN_REZ;   /* 2B */
typedef enum { SIM_NONE = 0, SIM_PAUSE = 1, SIM_NEWCITY = 4, SIM_LOADCITY = 8 } SIM_CTRL;   /* 2B */
typedef enum {
    SIM_SPEED_PAUSE = 0,
    SIM_SPEED_SLOW = 1,
    SIM_SPEED_AVERAGE = 2,
    SIM_SPEED_FAST = 3
} SIM_SPEED;   /* 2B */
typedef enum { GAME_LEVEL_EASY = 0, GAME_LEVEL_MEDIUM = 1, GAME_LEVEL_HARD = 2 } GAME_LEVEL;   /* 2B */
typedef enum {
    SND_BULLDOZE = 0,
    SND_MONSTER = 2,
    SND_EXPLOSION = 4,
    SND_TORNADO = 6,
    SND_HONK = 8,
    SND_FLOOD = 9,
    SND_FIRE = 10,
    SND_HELICOPTER = 11,
    SND_BUILD = 14,
    SND_CRIME_ALERT = 21,
    SND_RUBBLE = 22,
    SND_SCENARIO_WIN = 24,
    SND_MILESTONE = 26,
    SND_BUILD_FAIL = 28,
    SND_SHIP_HORN = 29,
    SND_POLLUTION_ALERT = 33,
    SND_BUILD_ZONE = 36,
    SND_SCENARIO_LOSE = 37,
    SND_TRAFFIC_ALERT = 40,
    SND_HELICOPTER2 = 47
} SOUND_FX;   /* 2B */
typedef enum {
    DIR8_NONE = 0,
    DIR8_N = 1,
    DIR8_NE = 2,
    DIR8_E = 3,
    DIR8_SE = 4,
    DIR8_S = 5,
    DIR8_SW = 6,
    DIR8_W = 7,
    DIR8_NW = 8
} SPRITE_DIR8;   /* 2B */
typedef enum {
    SPRITE_NONE = 0,
    SPRITE_TRAIN = 1,
    SPRITE_HELICOPTER = 2,
    SPRITE_AIRPLANE = 3,
    SPRITE_SHIP = 4,
    SPRITE_MONSTER = 5,
    SPRITE_TORNADO = 6,
    SPRITE_EXPLOSION = 7
} SPRITE_TYPE;   /* 2B */
typedef enum { TASK_BLOCKED = 1, TASK_SLEEPING = 2, TASK_RUNNING = 4, TASK_SUSPENDED = 8 } TASK_STATE;   /* 2B */
/* task_create's queue_mode: schedule the new task normally, or start it blocked on a wait-queue. */
typedef enum { TASK_SCHEDULED = 0, TASK_ENQUEUED = 1 } TASK_QUEUE_MODE;   /* 2B */
typedef enum { TE_LEFT = 0, TE_RIGHT = 1, TE_CNTR = 2 } TE_JUST;   /* 2B */
/* A map word is one TILE_TYPE: low 10 bits (& TILE_TYPEMASK) = tile id, high bits = flags. */
typedef enum {
    DIRT = 0,
    RIVER = 2,
    RIVER_EDGE = 3,
    CHANNEL = 4,
    FIRSTRIVEDGE = 5,
    LASTRIVEDGE = 20,
    TREEBASE = 21,
    LASTTREE = 36,
    PARK = 37,
    PARK2 = 40,
    PARK3 = 41,
    PARK4 = 42,
    PARK5 = 43,
    LASTPARK = 43,
    RUBBLE = 44,
    LASTRUBBLE = 47,
    FLOOD = 48,
    LASTFLOOD = 51,
    RADIOACTIVE = 52,
    LASTRADIOACTIVE = 55,
    FIRE = 56,
    LASTFIRE = 63,
    HBRIDGE = 64,
    VBRIDGE = 65,
    ROADS = 66,
    INTERSECTION = 76,
    HROADPOWER = 77,
    VROADPOWER = 78,
    BRWH = 79,
    LTRFBASE = 80,
    BRWV = 95,
    HTRFBASE = 144,
    LASTROAD = 206,
    HPOWER = 208,
    VPOWER = 209,
    LHPOWER = 210,
    LVPOWER = 211,
    RAILHPOWERV = 221,
    RAILVPOWERH = 222,
    HRAIL = 224,
    VRAIL = 225,
    LHRAIL = 226,
    LVRAIL = 227,
    HRAILROAD = 237,
    VRAILROAD = 238,
    RESBASE = 240,
    FREEZ = 244,
    HOUSE = 249,
    LASTHOUSE = 260,
    RES_BUILD_BASE = 261,   /* 16 building zones x 9 tiles (4 density x 4 land-value), centre = 265+k*9 */
    RZB = 265,
    LASTRES = 404,
    CHURCHBASE = 405,
    CHURCH = 409,
    LASTCHURCH = 413,
    HOSPITALBASE = 414,
    HOSPITAL = 418,
    LASTHOSPITAL = 422,
    COMBASE = 423,
    COMCLR = 427,
    COM_BUILD_BASE = 432,   /* 20 building zones x 9 tiles: 5 density x 4 land-value; centre = 436+k*9 */
    CZB = 436,
    MAXIS = 527,
    COMLAST = 609,
    INDBASE = 612,
    INDCLR = 616,
    IND_BUILD_BASE = 621,   /* 8 building zones x 9 tiles: 4 density x 2 land-value; centre = 625+k*9 */
    IZB = 625,
    INDLAST = 692,
    PORTBASE = 693,
    PORT = 698,
    LASTPORT = 708,
    AIRPORTBASE = 709,
    RADAR = 711,
    AIRPORT = 716,
    LASTAIRPORT = 744,
    COALBASE = 745,
    POWERPLANT = 750,
    LASTPOWERPLANT = 760,
    FIRESTBASE = 761,
    FIRESTATION = 765,
    LASTFIRESTATION = 769,
    POLICESTBASE = 770,
    POLICESTATION = 774,
    LASTPOLICESTATION = 778,
    STADIUMBASE = 779,
    STADIUM = 784,
    FULLSTADIUM = 800,
    LASTSTADIUM = 810,
    NUCLEARBASE = 811,
    NUCLEAR = 816,
    LASTNUCLEAR = 826,
    LASTZONE = 826,
    LIGHTNINGBOLT = 827,
    HBRDG0 = 828,
    HBRDG1 = 829,
    HBRDG2 = 830,
    HBRDG3 = 831,
    RADAR0 = 832,
    RADAR1 = 833,
    RADAR2 = 834,
    RADAR3 = 835,
    RADAR4 = 836,
    RADAR5 = 837,
    RADAR6 = 838,
    RADAR7 = 839,
    FOUNTAIN = 840,
    FOUNTAIN1 = 841,
    FOUNTAIN2 = 842,
    FOUNTAIN3 = 843,
    INDBASE2 = 844,
    LASTINDBASE2 = 851,
    SMOKEBASE = 852,
    LASTSMOKE = 859,
    TINYEXP = 860,
    LASTTINYEXP = 867,
    SMOKE_IND_BASE = 868,   /* smoke-industry buildings: 868-883 static tiles */
    SMOKE_IND_ANIM = 884,   /* 8 smokestack cells x 4-frame smoke anim = SMOKEBASE+32..+63 */
    LASTSMOKE_IND = 915,
    COALSMOKE1 = 916,
    COALSMOKE2 = 920,
    COALSMOKE3 = 924,
    COALSMOKE4 = 928,
    FOOTBALLGAME1 = 932,     /* stadium "game on" overlay - upper field cell at (x+1,y)   (8-frame 932-939) */
    FOOTBALLGAME2 = 940,     /* lower field cell at (x+1,y+1) (8-frame 940-947); stacked vertically */
    LASTFOOTBALLGAME = 947,
    VBRDG0 = 948,
    VBRDG1 = 949,
    VBRDG2 = 950,
    VBRDG3 = 951,
    NUCLEARSWIRL = 952,  /* reactor-swirl anim 952-955 (4-frame); plotted each tick at (reactor_x, reactor_y+1) by NUKE_ANIM; query classifies 952-955 as "Nuclear Power Plant" */
    UNUSED_TILE = 956,   /* 956-958 blank reserved tiles */
    LASTTILE = 959,
    TILE_TYPEMASK = 1023,
    TILE_ZONE = 1024,
    TILE_ANIM = 2048,
    TILE_BULLDOZABLE = 4096,
    TILE_BURNABLE = 8192,
    TILE_CONDUCT = 16384,
    TILE_POWERED = 32768,
    UNKNOWN = 65535
} TILE_TYPE;   /* 2B; low 10 bits = id, high bits = flags */

/* Zone-query categories: run_zone_query_dialog classifies a tile by counting tile_query_bounds[]
   it exceeds, giving an index into tile_query_names[] (the displayed name).  Duplicate display
   names ("Commercial", "Industrial", "Bridge", "Nuclear Power Plant") cover distinct tile ranges. */
typedef enum {
    QUERY_DIRT = 0, QUERY_OPEN_LAND = 1, QUERY_WATER = 2, QUERY_FOREST = 3, QUERY_PARK = 4,
    QUERY_RUBBLE = 5, QUERY_FLOOD = 6, QUERY_RADIOACTIVE = 7, QUERY_FIRE = 8, QUERY_ROAD = 9,
    QUERY_POWER_LINE = 10, QUERY_RAIL = 11, QUERY_RESIDENTIAL = 12, QUERY_CHURCH = 13,
    QUERY_HOSPITAL = 14, QUERY_COMMERCIAL = 15, QUERY_MAXIS = 16, QUERY_COMMERCIAL_2 = 17,
    QUERY_INDUSTRIAL = 18, QUERY_SEAPORT = 19, QUERY_AIRPORT = 20, QUERY_COAL_PLANT = 21,
    QUERY_FIRE_STATION = 22, QUERY_POLICE_DEPT = 23, QUERY_STADIUM = 24, QUERY_NUCLEAR_PLANT = 25,
    QUERY_BRIDGE = 26, QUERY_INDUSTRIAL_2 = 27, QUERY_PARK_FOUNTAIN = 28, QUERY_INDUSTRIAL_3 = 29,
    QUERY_SMALL_EXPLOSION = 30, QUERY_INDUSTRIAL_4 = 31, QUERY_COAL_SMOKE = 32,
    QUERY_STADIUM_GAME = 33, QUERY_BRIDGE_2 = 34, QUERY_NUCLEAR_PLANT_2 = 35, QUERY_UNKNOWN = 36
} QUERY_TILE_TYPE;   /* 2B */
typedef enum {
    TOOL_NONE = 0,
    TOOL_BULLDOZER = 1,
    TOOL_ROAD = 2,
    TOOL_POWER = 3,
    TOOL_RAIL = 4,
    TOOL_PARK = 5,
    TOOL_RESIDENTIAL = 6,
    TOOL_COMMERCIAL = 7,
    TOOL_INDUSTRIAL = 8,
    TOOL_POLICE = 9,
    TOOL_FIRE = 10,
    TOOL_STADIUM = 11,
    TOOL_NUCLEAR = 12,
    TOOL_SEAPORT = 13,
    TOOL_AIRPORT = 14,
    TOOL_COAL = 15,
    TOOL_QUERY = 16
} TOOL_TYPE;   /* 2B */
typedef enum {
    TRAIN_DIR_NORTH = 0,
    TRAIN_DIR_EAST = 1,
    TRAIN_DIR_SOUTH = 2,
    TRAIN_DIR_WEST = 3,
    TRAIN_DIR_STOPPED = 4
} TRAIN_DIR;   /* 2B */
typedef enum { WIN_EDIT = 0, WIN_MAPS = 1, WIN_GRAPHS = 2, WIN_BUDGET = 3, WIN_NONE = 65535 } WINDOW_ID;   /* 2B */
typedef enum {
    WA_NAME = 1,
    WA_CLOSER = 2,
    WA_FULLER = 4,
    WA_MOVER = 8,
    WA_INFO = 16,
    WA_SIZER = 32,
    WA_UPARROW = 64,
    WA_DNARROW = 128,
    WA_VSLIDE = 256,
    WA_LFARROW = 512,
    WA_RTARROW = 1024,
    WA_HSLIDE = 2048
} WIND_ATTR;   /* 2B */
typedef enum { WC_BORDER = 0, WC_WORK = 1 } WIND_CALC;   /* 2B */
typedef enum {
    WF_KIND = 1,
    WF_NAME = 2,
    WF_INFO = 3,
    WF_WORKXYWH = 4,
    WF_CURRXYWH = 5,
    WF_PREVXYWH = 6,
    WF_FULLXYWH = 7,
    WF_HSLIDE = 8,
    WF_VSLIDE = 9,
    WF_TOP = 10,
    WF_FIRSTXYWH = 11,
    WF_NEXTXYWH = 12,
    WF_NEWDESK = 14,
    WF_HSLSIZE = 15,
    WF_VSLSIZE = 16,
    WF_SCREEN = 17
} WIND_FIELD;   /* 2B */
typedef enum { END_UPDATE = 0, BEG_UPDATE = 1, END_MCTRL = 2, BEG_MCTRL = 3 } WIND_UPDATE;   /* 2B */
typedef enum {
    MN_SELECTED = 10,
    WM_REDRAW = 20,
    WM_TOPPED = 21,
    WM_CLOSED = 22,
    WM_FULLED = 23,
    WM_ARROWED = 24,
    WM_HSLID = 25,
    WM_VSLID = 26,
    WM_SIZED = 27,
    WM_MOVED = 28,
    WM_NEWTOP = 29,
    WM_UNTOPPED = 30,
    WM_ONTOP = 31,
    WM_BOTTOMED = 33,
    AC_OPEN = 40,
    AC_CLOSE = 41
} WM_MSG_TYPE;   /* 2B */
typedef enum { MD_REPLACE = 1, MD_TRANS = 2, MD_XOR = 3, MD_ERASE = 4 } WRITE_MODE;   /* 2B */
/* XBIOS function numbers live in the osbind.h mnemonics (Physbase(), Random(), ...) now; the
   XBIOS_FN enum was removed because its constants (Physbase=2, Random=17, ...) collided with
   those function-like macros under Sozobon's integrated K&R compiler. */
/* Keyboard-translation tables returned by Keytbl() (XBIOS 16); Sozobon's osbind.h
   lacks this struct, so we define it here. */
typedef struct KEYTAB {
    char * unshift;    /* +0x00 - unshifted scancode->ASCII table */
    char * shift;      /* +0x04 - shifted table                   */
    char * capslock;   /* +0x08 - caps-lock table                 */
} KEYTAB;   /* 12B */

typedef byte bool;   /* 1B - NO/YES come from the BOOL enum above */
typedef enum { _CIOB = 1, _CIOCH = 2, _CIOVT = 4 } cfg_ch_flag;   /* 2B */
typedef enum { E_OK = 0 } errno_t;   /* 2B */
typedef enum { SEEK_SET = 0, SEEK_CUR = 1, SEEK_END = 2 } seek_origin;   /* 2B */

/* A mouse position passed by value: the original's key handler copies the two adjacent
   event globals onto the stack as one 4-byte object for run_zone_query_dialog, which
   declares them as two separate short parameters (pre-prototype C). */
typedef struct POINT {
    short p_x;   /* +0x00 */
    short p_y;   /* +0x02 */
} POINT;   /* 4B */

typedef struct GRECT {
    short g_x;   /* +0x00 */
    short g_y;   /* +0x02 */
    short g_w;   /* +0x04 */
    short g_h;   /* +0x06 */
} GRECT;   /* 8B */

typedef struct AES_MSG {
    WM_MSG_TYPE msg_type;   /* +0x00 */
    short sender_apid;   /* +0x02 */
    short extra_len;   /* +0x04 */
    short handle;   /* +0x06 */
    GRECT rect;   /* +0x08 */
} AES_MSG;   /* 16B */

/* The AES parameter block: ONE 64-byte object at 0x72fcc that appl_init clears as 32 words and
   then wires up - it stores &contrl into pblock[0] (a0+0x18) and &global into pblock[1]
   (a0+0x22), which is where those two offsets come from.  aes_call and aes_call2 marshal the
   opcode into it with `movep.l %d0,(0x19,%a0)`, i.e. up to +0x1f - eight bytes past the end of
   pblock alone, which is why the three parts have to be one object and not three commons. */
typedef struct AES_BLOCK {
    void * pblock[6];   /* +0x00 */
    short contrl[5];   /* +0x18 */
    short global[15];   /* +0x22 */
} AES_BLOCK;   /* 64B */

typedef struct CITY_HEADER {
    short version;   /* +0x00 */
    char name[20];   /* +0x02 */
    byte reserved1[43];   /* +0x16 */
    char magic[8];   /* +0x41 */
    byte reserved2[55];   /* +0x49 */
} CITY_HEADER;   /* 128B */

/* The city-file staging buffer is ONE object of exactly one .CTY file, 27248 bytes, and the
   game uses all of it three ways: cityfile.c reads/writes the whole record through it,
   init_map_pointers carves the two smooth-scratch maps and the second terrain map out of it at
   +1000/+5000/+9000, and the fire/police smoothers use the front of it as scratch.  Modelling
   it as a bare CITY_HEADER made every one of those overrun the object by 27120 bytes. */
typedef union CITY_BUF {
    CITY_HEADER header;
    byte raw[27248];
} CITY_BUF;   /* 27248B = the size of a .CTY / .PSN file */

typedef struct CITY_MISC {
    short reserved0;   /* +0x00 */
    short ext_market;   /* +0x02 */
    short total_pop;   /* +0x04 */
    short res_pop;   /* +0x06 */
    short comind_pop;   /* +0x08 */
    short res_valve;   /* +0x0a */
    short com_valve;   /* +0x0c */
    short ind_valve;   /* +0x0e */
    long sim_clock;   /* +0x10 */
    short crime_ramp;   /* +0x14 */
    short pollution_ramp;   /* +0x16 */
    short landvalue_avg;   /* +0x18 */
    short crime_avg;   /* +0x1a */
    short pollution_avg;   /* +0x1c */
    GAME_LEVEL game_level;   /* +0x1e */
    short city_class;   /* +0x20 */
    short city_score;   /* +0x22 */
    short reserved1[32];   /* +0x24 */
    long total_funds;   /* +0x64 */
    short auto_bulldoze;   /* +0x68 */
    short auto_budget;   /* +0x6a */
    short auto_goto;   /* +0x6c */
    short sound_enabled;   /* +0x6e */
    short city_tax;   /* +0x70 */
    short sim_speed;   /* +0x72 */
    long police_fund;   /* +0x74 */
    long fire_fund;   /* +0x78 */
    long road_fund;   /* +0x7c */
    short reserved2[56];   /* +0x80 */
} CITY_MISC;   /* 240B */

typedef struct CITY_SECTION {
    void * data;   /* +0x00 */
    short nbytes;   /* +0x04 */
} CITY_SECTION;   /* 6B */

typedef struct CityFileSection {
    void * ptr;   /* +0x00 */
    short len;   /* +0x04 */
} CityFileSection;   /* 6B */

typedef struct FILE {
    short _cnt;   /* +0x00 */
    char * _ptr;   /* +0x02 */
    char * _base;   /* +0x06 */
    ushort _flag;   /* +0x0a */
    short _file;   /* +0x0c */
    short _bsiz;   /* +0x0e */
    byte _ch;   /* +0x10 */
    byte _pad;   /* +0x11 */
} FILE;   /* 18B */

typedef struct GRAPH_LABEL {
    char * text;   /* +0x00 */
    short obj;   /* +0x04 */
} GRAPH_LABEL;   /* 6B */

typedef struct MFDB {
    void * fd_addr;   /* +0x00 */
    short fd_w;   /* +0x04 */
    short fd_h;   /* +0x06 */
    short fd_wdwidth;   /* +0x08 */
    short fd_stand;   /* +0x0a */
    short fd_nplanes;   /* +0x0c */
    short fd_r1;   /* +0x0e */
    short fd_r2;   /* +0x10 */
    short fd_r3;   /* +0x12 */
} MFDB;   /* 20B */

typedef struct IMAGE_DRAW_PARAM {
    MFDB mfdb;   /* +0x00 */
    COLOR color;   /* +0x14 */
    BOOL hasBorder;   /* +0x16 */
} IMAGE_DRAW_PARAM;   /* 24B */

typedef struct IMAGE_USERBLK {
    void * ub_code;   /* +0x00 */
    IMAGE_DRAW_PARAM * ub_parm;   /* +0x04 */
} IMAGE_USERBLK;   /* 8B */

typedef struct MAP_LEGEND {
    char * title;   /* +0x00 */
    MAP_VIEW_MODE view_mode;   /* +0x04 */
} MAP_LEGEND;   /* 6B */

typedef struct MINIMAP_ROW {
    ushort words[32];   /* +0x00 */
} MINIMAP_ROW;   /* 64B */

typedef struct MSG_INFO {
    char * text;   /* +0x00 */
    short priority;   /* +0x04 */
} MSG_INFO;   /* 6B */

typedef struct MSG_TREE_ENTRY {
    RSC_TREE tree;   /* +0x00 */
    MSG code;   /* +0x02 */
} MSG_TREE_ENTRY;   /* 4B */

typedef struct OBJECT {
    short ob_next;   /* +0x00 */
    short ob_head;   /* +0x02 */
    short ob_tail;   /* +0x04 */
    OBJ_TYPE ob_type;   /* +0x06 */
    OBJ_FLAGS ob_flags;   /* +0x08 */
    OBJ_STATE ob_state;   /* +0x0a */
    void * ob_spec;   /* +0x0c */
    short ob_x;   /* +0x10 */
    short ob_y;   /* +0x12 */
    short ob_width;   /* +0x14 */
    short ob_height;   /* +0x16 */
} OBJECT;   /* 24B */

typedef struct PARMBLK {
    OBJECT * pb_tree;   /* +0x00 */
    short pb_obj;   /* +0x04 */
    short pb_prevstate;   /* +0x06 */
    short pb_currstate;   /* +0x08 */
    GRECT pb_rect;   /* +0x0a */
    GRECT pb_clip;   /* +0x12 */
    IMAGE_DRAW_PARAM * pb_parm;   /* +0x1a */
} PARMBLK;   /* 30B */

typedef struct SPRITE_FRAME {
    short w;   /* +0x00 */
    short h;   /* +0x02 */
    ushort * pixels;   /* +0x04 */
} SPRITE_FRAME;   /* 8B */

typedef struct TASK {
    TASK_STATE state;   /* +0x00 */
    short retval;   /* +0x02 */
    void * wait_obj;   /* +0x04 */
    long reserved;   /* +0x08 */
    void * saved_sp;   /* +0x0c */
} TASK;   /* 16B */

/* The stack frame a task resumes from.  The context switch in sched.s pops
   d3-d7/a3-a6 - nine longs - and then returns, so a freshly created task's
   entry point goes at offset 36, where the rts will find it. */
typedef struct TASK_FRAME {
    long   regs[9];              /* +0x00  d3-d7/a3-a6, restored by the switch */
    void * entry;                /* +0x24  the rts target */
} TASK_FRAME;

typedef struct TASK_QUEUE {
    short capacity;   /* +0x00 */
    short count;   /* +0x02 */
    TASK * tasks[8];   /* +0x04 */
} TASK_QUEUE;   /* 36B */

typedef struct TASK_TIMER {
    long countdown;   /* +0x00 */
    TASK * task;   /* +0x04 */
} TASK_TIMER;   /* 8B */

typedef struct TEDINFO {
    char * te_ptext;   /* +0x00 */
    char * te_ptmplt;   /* +0x04 */
    char * te_pvalid;   /* +0x08 */
    short te_font;   /* +0x0c */
    short te_fontid;   /* +0x0e */
    TE_JUST te_just;   /* +0x10 */
    short te_color;   /* +0x12 */
    short te_fontsize;   /* +0x14 */
    short te_thickness;   /* +0x16 */
    short te_txtlen;   /* +0x18 */
    short te_tmplen;   /* +0x1a */
} TEDINFO;   /* 28B */

typedef struct TILE_IMG {
    ushort planes[16];   /* +0x00 */
} TILE_IMG;   /* 32B */

/* One row of the budget dialog (tree 14).  The four instances alias the fund
   globals: alloc = g_*_fund_alloc, cost = g_*_fund_cost, percent = g_*_fund_percent
   (row 3 = tax rate).  spend_obj / pct_obj are RSC object indices. */
/* One build tool's descriptor in tool_table[16] (indexed by TOOL_TYPE). */
typedef struct TOOL_STRUCT {
    char       drag;            /* +0x00 continuous-drag tool (bulldoze/road/wire/rail) */
    char       size;            /* +0x01 footprint (NxN: 1/3/4/6) */
    TILE_TYPE  flags;           /* +0x02 tile flags OR'd when stamped */
    long       cost;            /* +0x04                          */
    long       water_cost;      /* +0x08 cost when crossing water */
    TILE_TYPE  base_tile;       /* +0x0c first tile stamped       */
    TILE_TYPE  water_base_tile; /* +0x0e tile stamped over water  */
} TOOL_STRUCT;   /* 16B */

typedef struct BUDGET_ROW {
    short spend_obj;   /* +0x00 TEDINFO object for the $ allocation */
    short pct_obj;     /* +0x02 object for the funding percentage   */
    long  alloc;       /* +0x04 dollars allocated this year         */
    long  cost;        /* +0x08 full department cost                */
    short percent;     /* +0x0c funding percent (tax rate for row 3)*/
} BUDGET_ROW;   /* 14B */

typedef struct WINDOW {
    WIND_ATTR kind;   /* +0x00 - window-element bitfield (WA_NAME | WA_CLOSER | ...) */
    short handle;   /* +0x02 */
    BOOL is_open;   /* +0x04 */
    GRECT work;   /* +0x06 */
    GRECT rect;   /* +0x0e */
    OBJECT * tree;   /* +0x16 */
    void * spec;   /* +0x1a */
    short field_1e;   /* +0x1e */
} WINDOW;   /* 32B */

#endif