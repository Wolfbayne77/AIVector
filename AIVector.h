/* AIVector configuration, types, lookup tables, and private game state. */
#ifndef AIVECTOR_H
#define AIVECTOR_H

#include <allegro.h>

/* Asset paths and packaging. */
#define AIV_DATAFILE  1
#if AIV_DATAFILE
#define AIV_PFX  "DATA.DAT#"
#else
#define AIV_PFX  ""
#endif

#define PCX_SHIP        AIV_PFX "player.pcx"
#define PCX_SHIELD      AIV_PFX "shield.pcx"
#define PCX_BULLET      AIV_PFX "bullet.pcx"
#define PCX_ORB         AIV_PFX "orb.pcx"
#define PCX_EXPLO       AIV_PFX "explo.pcx"
#define PCX_UFO         AIV_PFX "ufo.pcx"
#define PCX_UFO_BLAST   AIV_PFX "ufoblast.pcx"
#define PCX_SHLD_ICON   AIV_PFX "shldico.pcx"
#define PCX_LOGO        AIV_PFX "logo.pcx"

/* Ship, animation, and projectile tuning. */
#define SHIP_THRUST_POWER   itofix(0) + 1600
#define SHIP_TURN_RATE      (itofix(256) / 120)
#define SHIP_FRICTION       65472
#define SHIP_MAX_SPEED      5

#define SHIP_SHIELD_PX      12
#define SHIP_SHIELD_DRAW_PX 11

#define SHIP_SHIELD_FRAMES  600
#define SHIP_SHIELD_SLOW    120
#define SHIP_SHIELD_FAST     60

#define AST_ENTRY_OFFSCREEN  30

#define SPAWN_EDGE_TOP       0
#define SPAWN_EDGE_LEFT      1
#define SPAWN_EDGE_RIGHT     2
#define SPAWN_EDGE_NONE      (-1)

#define AST_AIM_KICK_PX      100

#define SHIP_ENTRY_Y         (SCREEN_H + SHIP_SHIELD_DRAW_PX)
#define SHIP_ENTRY_VY        (-(itofix(20) / 100))
#define SHIP_ENTRY_CLEAR     (SCREEN_H - 1 - SHIP_SHIELD_DRAW_PX)

#define SHIP_LIVES_START     5
#define SHIP_LIVES_MAX       99
#define HUD_SCORE_MAX        999999
#define SHIP_ICON_PX         16

#define CLR_HUD_TEXT         32

#define SHIP_PIVOT_X        7
#define SHIP_PIVOT_Y        7
#define SHIP_EXHAUST_X      7
#define SHIP_EXHAUST_Y      15

#define ANIM_FRAMES         8
#define ANIM_FPS            8

#define ANIM_STEP_NOMINAL   ((60 + ANIM_FPS - 1) / ANIM_FPS)

#define MAX_BULLETS          5

#define BULLET_SHOTS_SEC     3

#define BULLET_COOLDOWN_STEPS ((60 + BULLET_SHOTS_SEC - 1) / BULLET_SHOTS_SEC)

#define BULLET_LIFE_SEC      2

#define BULLET_LIFE_STEPS    (60 * BULLET_LIFE_SEC)
#define BULLET_MUZZLE        itofix(4)

#define BULLET_SUBSTEPS      4

#define BULLET_HIT_PX        1
#define BULLET_SPRITE_PX     8

#define BULLET_PIVOT_X       3
#define BULLET_PIVOT_Y       3
#define BULLET_ROT_STEPS     64
#define BULLET_ROT_SHIFT     18
#define BULLET_LUT_W         (BULLET_SPRITE_PX * BULLET_ROT_STEPS)

#define BULLET_HALF_PX       (BULLET_SPRITE_PX / 2)

/* Starfield and particle limits. */
#define MAX_STARS           350
#define STAR_LAYERS         4

static const int layer_parallax[STAR_LAYERS] = { 192, 128, 64, 32 };

static const int layer_drift_shift[STAR_LAYERS] = { 3, 4, 5, 6 };

static const int star_brightness[STAR_LAYERS] = { 16, 12, 8, 4 };

#define MAX_EXHAUST         32

#define MAX_FX              64

#define FX_FADE_FRAMES      24
#define FX_FADE_STEP        2
#define FX_RAMP_STEPS       5

static const int fx_hot_ramp[FX_RAMP_STEPS] = { 32, 96, 72, 48, 1 };
static const int fx_hot_last      = FX_RAMP_STEPS - 1;

#define CLR_WHITE           32
#define CLR_DARK_END        1
#define CLR_EXHAUST_BLUE    36
#define CLR_EXHAUST_BLUE_HI 38
#define FADE_GREY           0
#define FADE_HOT            1

#define FX_SPREAD_HEMISPHERE 64
#define FX_SPREAD_FULL       128
#define FX_HALF_TURN         128

#define FX_FWD_CHANCE        4

#define FX_SPD_HIT           16384
#define FX_SPD_SPLIT         21845
#define FX_SPD_HOT           32768
#define FX_SPD_VAR            8192

#define FX_MODE_SPRAY        0
#define FX_MODE_SPLIT        1
#define FX_MODE_HOT          2
#define FX_MODE_COUNT        3
static const int   fx_mode_spread[FX_MODE_COUNT] = { FX_SPREAD_HEMISPHERE, FX_SPREAD_FULL, FX_SPREAD_FULL };
static const fixed fx_mode_speed[FX_MODE_COUNT]  = { FX_SPD_HIT, FX_SPD_SPLIT, FX_SPD_HOT };

#define FX_COUNT_SPRAY_BIG   6
#define FX_COUNT_SPRAY_MED   4
#define FX_COUNT_SPRAY_SMALL 3
#define FX_COUNT_BURST       10

/* Asteroid geometry, collision, and wave tuning. */
#define ASTEROID_Z_OFF      256
#define ASTEROID_FOCAL      256
#define ASTEROID_MAX_VERTS  26
#define ASTEROID_ROCK_EDGES 60
#define ASTEROID_DIPY_EDGES 15
#define ASTEROID_MAX_EDGES  ASTEROID_ROCK_EDGES

#define AST_RADIUS_NUMER    16
#define AST_RADIUS_DENOM    20

#define SHADE_T_LO          10
#define SHADE_T_HI          54
#define SHADE_T_CENTRE      ((SHADE_T_LO + SHADE_T_HI) / 2)
#define MAX_ASTEROIDS       12

#define AST_SPLIT_KICK_PX   17

#define AST_SPAWN_FADE_FRAMES 60

#define AST_WAVE_START       3
#define AST_WAVE_MAX         6

#define AST_WAVE_SPEED_STEP  8
#define AST_WAVE_SPEED_MAX   60

#define AST_WAVE_SPLIT_THREE_FROM 10

#define AST_LARGE           0
#define AST_MEDIUM          1
#define AST_SMALL           2

#define AST_SPLIT_MAX_CHILDREN  3

static const int ast_drift_lo[3] = { 25,  37,  50 };
static const int ast_drift_hi[3] = { 43,  62,  87 };

/* Rewards, UFO, and bonus-life tuning. */
#define MAX_ORBS              32
#define ORB_SPAWN_MIN         1
#define ORB_SPAWN_MAX         3

#define ORB_DRIFT_LO          8
#define ORB_DRIFT_HI          20
#define ORB_MAGNET_PX         36

#define ORB_MAGNET_SHIFT      2

#define ORB_SPRITE_HALF_PX    (orb_anim.frame_side / 2)

#define ORB_HIT_PX            (orb_anim.frame_side * AST_RADIUS_NUMER / AST_RADIUS_DENOM)

#define ORB_LIFE_FRAMES       600

#define ORB_BLINK_SLOW_AGE    360
#define ORB_BLINK_FAST_AGE    480

#define ORB_SCORE             65
#define SFX_VOL_ORB           255

#define UFO_SPAWN_SCORE     2500
#define UFO_KILL_SCORE      1000
#define EXTRA_LIFE_SCORE    10000
#define MAX_UFO_BLASTS      8

#define UFO_SPRITE_W        29
#define UFO_SPRITE_H        18
#define UFO_HALF_W          15
#define UFO_HALF_H          9
#define UFO_RADIUS_PX       13

#define UFO_SPEED           100
#define UFO_BOB_PX          8
#define UFO_BOB_HZ          2
#define UFO_BOB_STEP        (((256 << 16) * UFO_BOB_HZ) / 60)
#define UFO_BASE_Y          (SHIP_ICON_PX + 1 + UFO_BOB_PX + UFO_HALF_H)

#define UFO_FIRE_HZ_BASE    1
#define UFO_FIRE_HZ_PER_WAVE 1
#define UFO_FIRE_HZ_MAX     3
#define UFO_BLAST_SPEED     200
#define UFO_BLAST_LIFE      180
#define UFO_BLAST_W         6
#define UFO_BLAST_H         14
#define UFO_BLAST_HALF_W    3
#define UFO_BLAST_HALF_H    7
#define UFO_BLAST_RADIUS_PX 5
#define UFO_BLAST_JITTER_PX 4

#define SHLD_PICK_W         12
#define SHLD_PICK_H         14
#define SHLD_PICK_HALF_W    6
#define SHLD_PICK_HALF_PX   7
#define SHLD_PICK_HIT_PX    11
#define ORB_SPAWN_CAP       (MAX_ORBS - 1)

#define ASTEROID_WRAP_MARGIN 0

#define SHIP_RADIUS_PX      7

#define SHIP_DRAW_EXTENT_PX 9

#define SHIP_ROT_STEPS        128
#define SHIP_ROT_SHIFT        17
#define SHIP_ROT_CELL         (2 * SHIP_DRAW_EXTENT_PX + 1)

#define SHIP_ROT_PIVOT        (SHIP_ROT_CELL / 2)
#define SHIP_LUT_W            (SHIP_ROT_CELL * SHIP_ROT_STEPS)

#define AST_TORUS_W         SCREEN_W
#define AST_TORUS_H         SCREEN_H

#define LINE_LEFT    1
#define LINE_RIGHT   2
#define LINE_TOP     4
#define LINE_BOTTOM  8

/* Core game types. */
typedef struct {
    fixed x, y;
    fixed vx, vy;
    fixed angle;
    int   shield;
    int   entry;
    int   dying;

    int   spare;

} Ship;

typedef struct {
    fixed x, y;
    fixed hx[3], hy[3];
    int   layer;
} Star;

typedef struct {
    fixed x, y;
    fixed vx, vy;
    int   life;
    int   color;
    int   fade;

} Particle;

typedef struct {
    fixed x, y;
    fixed vx, vy;
    fixed angle;
    int   life;
    int   live;
} Bullet;

typedef struct {
    fixed x, y, z;
} Vert3D;

typedef struct {
    int   sx, sy;
    fixed z;
} ProjVert;

typedef struct {
    Vert3D   verts[ASTEROID_MAX_VERTS];
    ProjVert proj[ASTEROID_MAX_VERTS];

    unsigned int shade_key[ASTEROID_MAX_EDGES];
    fixed    angle_x;
    fixed    angle_y;
    fixed    rot_speed_x;
    fixed    rot_speed_y;
    fixed    pos_x, pos_y;
    fixed    vel_x, vel_y;
    fixed    radius;
    int      ext_x, ext_y;
    int      vert_count;
    int      size_type;
    int      shade_scale_x2;

    int      spawn_fade;

    int      armed;

    int      entry_axis;
} Asteroid;

#define ORB_TYPE_ORB        0
#define ORB_TYPE_SHIELD     1

typedef struct {
    fixed x, y;

    fixed vx, vy;

    int   age;

    int   phase;

    int   type;

} Orb;

typedef struct {
    fixed x, y;
    fixed vx;
    fixed bob;
    int   cool;
    int   live;
} Ufo;

typedef struct {
    fixed x, y;
    int   life;
    int   live;
} UfoBlast;

/* Graphics resources and gameplay state. */
static BITMAP *backbuf = NULL;
static BITMAP *ship_sprite = NULL;
static PALETTE game_palette;

typedef struct {
    BITMAP *strip;
    int   frame_side;
    int   frame;
    int   countdown;
    int   step_advance;
    int   one_shot;

} Anim;

static BITMAP *shield_strip = NULL;
static BITMAP *orb_strip    = NULL;

static BITMAP *explo_strip  = NULL;

static BITMAP *ufo_strip    = NULL;
static BITMAP *blast_strip  = NULL;
static BITMAP *shld_strip   = NULL;

static Bullet bullets[MAX_BULLETS];
static int bullet_cool = 0;
static int bullet_cool_steps = 0;
static int bullet_life_steps = 0;
static int bullet_key_was = 0;
static BITMAP *bullet_sprite = NULL;
static BITMAP *bullet_lut = NULL;
static BITMAP *ship_lut = NULL;

#define HUD_GLYPH_PX        8
#define HUD_LIVES_W         ( 9 * HUD_GLYPH_PX)
#define HUD_SCORE_W         (11 * HUD_GLYPH_PX)
#define HUD_FPS_W           ( 8 * HUD_GLYPH_PX)

static BITMAP *hud_lives  = NULL;
static BITMAP *hud_score  = NULL;
static BITMAP *hud_fps    = NULL;
static int hud_lives_px = 0;
static int hud_score_px = 0;
static int hud_fps_px = 0;

#define GAMEOVER_W        (17 * HUD_GLYPH_PX)
#define GAMEOVER_X        ((SCREEN_W - GAMEOVER_W) / 2)
#define GAMEOVER_Y        96
static BITMAP *gameover_strip = NULL;

static int game_title = 1;
static int space_key_prev = 0;
static int f1_key_prev = 0;

static BITMAP *logo = NULL;
#define TITLE_LOGO_Y      48
#define TITLE_DETAILS_Y   80
#define TITLE_START_Y     176

#define TITLE_DETAILS_W   (19 * HUD_GLYPH_PX)
#define TITLE_START_W     (20 * HUD_GLYPH_PX)
static BITMAP *title_details = NULL;
static BITMAP *title_start   = NULL;
static int title_details_px = 0;
static int title_start_px   = 0;

#define TITLE_SCORE_W   (18 * HUD_GLYPH_PX)
#define TITLE_SCORE_Y   8
#define TITLE_LAST_X    8
#define TITLE_HIGH_X    (SCREEN_W - 8 - TITLE_SCORE_W)
static BITMAP *title_last = NULL;
static BITMAP *title_high = NULL;
static int last_score = 0;
static int high_score = 0;

#define STAR_COUNT_NORMAL   200
#define STAR_COUNT_HIGH     MAX_STARS

#define EXHAUST_RATE_NORMAL 3
#define EXHAUST_RATE_HIGH   1
#define FX_SHIFT_NORMAL     1
#define FX_SHIFT_HIGH       0
static int details_high = 0;
static int star_count = STAR_COUNT_NORMAL;
static int exhaust_rate = EXHAUST_RATE_NORMAL;
static int exhaust_emit = 0;

static int fx_shift = FX_SHIFT_NORMAL;

#define TITLE_DRIFT_VX      (itofix(1) / 5)
#define TITLE_DRIFT_VY      (-(itofix(1) / 8))

static int star_warp_streaks = 0;

static SAMPLE *sfx_thrust  = NULL;
static SAMPLE *sfx_pew     = NULL;
static SAMPLE *sfx_rockbrk = NULL;
static SAMPLE *sfx_ding    = NULL;

static SAMPLE *sfx_explo   = NULL;
static SAMPLE *sfx_life    = NULL;

static int thrust_sounding = 0;

#define SFX_VOICES          8

#define SFX_VOLUME_MASTER     255

#define SFX_PAN_CENTRE        128
#define SFX_FREQ_AS_RECORDED  1000
#define SFX_VOL_PEW           255
#define SFX_VOL_THRUST        255
#define SFX_VOL_ROCKBRK       255
#define SFX_VOL_DING          255
#define SFX_VOL_EXPLO         255
#define SFX_VOL_LIFE          255

static const int sfx_break_pct[3] = { 100, 75, 50 };

#define SFX_FILE_THRUST       AIV_PFX "thrust.wav"
#define SFX_FILE_PEW          AIV_PFX "pew.wav"
#define SFX_FILE_ROCKBRK      AIV_PFX "rockbrk.wav"
#define SFX_FILE_DING         AIV_PFX "ding.wav"
#define SFX_FILE_EXPLO        AIV_PFX "explo.wav"
#define SFX_FILE_LIFE         AIV_PFX "life.wav"

static Ship ship;
static Star stars[MAX_STARS];
static Particle exhaust[MAX_EXHAUST];

static Particle fx[MAX_FX];
static int fx_count = 0;

static const int fx_spray_count[AST_SMALL + 1] = { FX_COUNT_SPRAY_BIG, FX_COUNT_SPRAY_MED, FX_COUNT_SPRAY_SMALL };
static int exhaust_count = 0;

static fixed layer_vx[STAR_LAYERS] = {0, 0, 0, 0};
static fixed layer_vy[STAR_LAYERS] = {0, 0, 0, 0};

typedef struct { fixed dx, dy; } NozzleOffset;
static NozzleOffset nozzle_lut[256];

static Asteroid asteroids[MAX_ASTEROIDS];
static int asteroid_count = 0;

static int wave_number = 1;

static Orb orbs[MAX_ORBS];
static int orb_count = 0;

static Ufo ufo;
static UfoBlast blasts[MAX_UFO_BLASTS];
static int ufo_fire_steps = 0;
static int ufo_credit = 0;
static int next_extra_life = EXTRA_LIFE_SCORE;
static int shield_key_was = 0;

static int score = 0;

static int lives = SHIP_LIVES_START;

#define GAME_OVER_FRAMES  180
static int game_over = 0;
static int game_over_frames = 0;
static int last_life = 0;
static int fps = 0;
static int fps_frames = 0;

static volatile int sec_ticks = 0;
static int fps_last_sec = 0;

static int running = 1;
static int esc_key_prev = 0;

typedef struct { int x, y, z; } BaseVert;

/* Static mesh topology and depth shading tables. */
static const BaseVert rock_base[26] = {
    {-12, -12, -12}, {-12, -12,  12}, {-12,  12, -12}, {-12,  12,  12},
    { 12, -12, -12}, { 12, -12,  12}, { 12,  12, -12}, { 12,  12,  12},
    {  0,  -8, -20}, {  0,  -8,  20}, {  0,   8, -20}, {  0,   8,  20},
    { -8, -20,   0}, { -8,  20,   0}, {  8, -20,   0}, {  8,  20,   0},
    {-20,   0,  -8}, {-20,   0,   8}, { 20,   0,  -8}, { 20,   0,   8},
    {-14,  -9,   0}, { -9,   0, -14}, {  0, -14,  -9}, { -9,   0,  14},
    {  0, -14,   9}, {-14,   9,   0}
};

static const BaseVert dipy_base[7] = {
    {  6,   0,   0}, {  2,   6,   0}, { -5,   4,   0},
    { -5,  -4,   0}, {  2,  -6,   0}, {  0,   0,   8}, {  0,   0,  -8}
};

static const int rock_degree[26] = {
     6,  6,  5,  5,  4,  4,  3,  3,  5,  5,  4,  4,  6,
     4,  5,  3,  6,  6,  3,  3,  5,  5,  5,  5,  5,  5
};
static const int dipy_degree[7] = { 4, 4, 4, 4, 4, 5, 5 };

static const unsigned char rock_nbr[26][7] = {
    {  8, 12, 16, 20, 21, 22,255},
    {  9, 12, 17, 20, 23, 24,255},
    { 10, 13, 16, 21, 25,255,255},
    { 11, 13, 17, 23, 25,255,255},
    {  8, 14, 18, 22,255,255,255},
    {  9, 14, 19, 24,255,255,255},
    { 10, 15, 18,255,255,255,255},
    { 11, 15, 19,255,255,255,255},
    {  0,  4, 10, 21, 22,255,255},
    {  1,  5, 11, 23, 24,255,255},
    {  2,  6,  8, 21,255,255,255},
    {  3,  7,  9, 23,255,255,255},
    {  0,  1, 14, 20, 22, 24,255},
    {  2,  3, 15, 25,255,255,255},
    {  4,  5, 12, 22, 24,255,255},
    {  6,  7, 13,255,255,255,255},
    {  0,  2, 17, 20, 21, 25,255},
    {  1,  3, 16, 20, 23, 25,255},
    {  4,  6, 19,255,255,255,255},
    {  5,  7, 18,255,255,255,255},
    {  0,  1, 12, 16, 17,255,255},
    {  0,  2,  8, 10, 16,255,255},
    {  0,  4,  8, 12, 14,255,255},
    {  1,  3,  9, 11, 17,255,255},
    {  1,  5,  9, 12, 14,255,255},
    {  2,  3, 13, 16, 17,255,255}
};
static const unsigned char dipy_nbr[7][7] = {
    {  1,  4,  5,  6,255,255,255},
    {  0,  2,  5,  6,255,255,255},
    {  1,  3,  5,  6,255,255,255},
    {  2,  4,  5,  6,255,255,255},
    {  3,  0,  5,  6,255,255,255},
    {  0,  1,  2,  3,  4,255,255},
    {  0,  1,  2,  3,  4,255,255}
};

static const int depth_shade_lut[65] = {
     32,  32,  32,  32,  32,  32,  32,  32,
     32,  32,  32,  32,  32,  32,  32,  32,
     31,  31,  31,  31,  31,  30,  30,  30,
     29,  29,  28,  28,  27,  27,  26,  26,
     25,  24,  24,  23,  22,  21,  21,  20,
     19,  18,  17,  16,  15,  14,  13,  12,
     11,  10,   9,   8,   6,   5,   4,   4,
      4,   4,   4,   4,   4,   4,   4,   4,
      4,
};

static const unsigned char rock_edges[60][2] = {
    { 0,  8}, { 0, 12}, { 0, 16}, { 1,  9}, { 1, 12},
    { 1, 17}, { 2, 10}, { 2, 13}, { 2, 16}, { 3, 11},
    { 3, 13}, { 3, 17}, { 4,  8}, { 4, 14}, { 4, 18},
    { 5,  9}, { 5, 14}, { 5, 19}, { 6, 10}, { 6, 15},
    { 6, 18}, { 7, 11}, { 7, 15}, { 7, 19}, { 8, 10},
    { 9, 11}, {12, 14}, {13, 15}, {16, 17}, {18, 19},
    {20,  0}, {20,  1}, {20, 12}, {20, 16}, {20, 17},
    {21,  0}, {21,  2}, {21,  8}, {21, 10}, {21, 16},
    {22,  0}, {22,  4}, {22,  8}, {22, 12}, {22, 14},
    {23,  1}, {23,  3}, {23,  9}, {23, 11}, {23, 17},
    {24,  1}, {24,  5}, {24,  9}, {24, 12}, {24, 14},
    {25,  2}, {25,  3}, {25, 13}, {25, 16}, {25, 17}
};

static const unsigned char dipy_edges[15][2] = {
    { 0,  1}, { 1,  2}, { 2,  3}, { 3,  4}, { 4,  0},
    { 5,  0}, { 5,  1}, { 5,  2}, { 5,  3}, { 5,  4},
    { 6,  0}, { 6,  1}, { 6,  2}, { 6,  3}, { 6,  4}
};
#endif
