/* AIVector: Asteroids-inspired DOS game built with Allegro 4.2 and DJGPP. */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "aivector.h"

static int frame_count = 0;

static Anim shield_anim;

static Anim orb_anim;

static Anim explo_anim;
static fixed explo_x, explo_y;

/* Increment the wall-clock seconds counter used by the FPS sampler. */
void fps_tick(void) { sec_ticks++; }
END_OF_FUNCTION(fps_tick)

/* Reset the global ship state for a new life. */
static void init_ship(void)
{

    ship.x     = itofix(SCREEN_W / 2);
    ship.y     = itofix(SHIP_ENTRY_Y);
    ship.vx    = 0;
    ship.vy    = SHIP_ENTRY_VY;
    ship.angle = 0;
    ship.shield = SHIP_SHIELD_FRAMES;
    ship.entry  = 1;
    ship.dying  = 0;

    shield_anim.frame = 0;
    shield_anim.countdown = shield_anim.step_advance;
}

/* Respawn the ship, or start GAME OVER after the final life. */
static void respawn_ship(void)
{
    if (!last_life) {
        ship.dying = 0;
        init_ship();
        return;
    }

    if (game_over)
        return;

    game_over = 1;
    game_over_frames = 0;
}

/* Clear the impact and explosion particle pool. */
static void init_fx(void)
{
    fx_count = 0;
}

/* Spawn count particles at (x, y) using the selected effect mode and inherited velocity. */
static void spawn_fx(fixed x, fixed y, fixed vx0, fixed vy0,
                     fixed base_ang, int mode, int count)
{
    int  n = count >> fx_shift;
    int  spread = fx_mode_spread[mode];
    fixed spd_base = fx_mode_speed[mode];
    int  fade = (mode == FX_MODE_HOT) ? FADE_HOT : FADE_GREY;
    int  unit;
    fixed spd;
    Particle *p;

    if (n < 1)
        n = 1;

    for (; n > 0 && fx_count < MAX_FX; n--) {
        p = &fx[fx_count++];

        unit = (int)((base_ang >> 16) & 0xFF);
        if ((rand() % FX_FWD_CHANCE) != 0)
            unit = (unit + FX_HALF_TURN) & 0xFF;
        unit = (unit + (rand() % (2 * spread)) - spread) & 0xFF;

        spd = spd_base + (rand() % FX_SPD_VAR);
        p->x = x;
        p->y = y;
        p->vx = fadd(vx0,  fmul(fixsin(itofix(unit)), spd));
        p->vy = fadd(vy0, -fmul(fixcos(itofix(unit)), spd));
        p->life = FX_FADE_FRAMES + (rand() % 8);
        p->color = CLR_WHITE - (rand() % 3);
        p->fade = fade;
    }
}

/* Advance, fade, draw, and retire active effect particles. */
static void update_fx(void)
{
    int i;

    for (i = 0; i < fx_count; i++) {
        Particle *p = &fx[i];

        p->x = fadd(p->x, p->vx);
        p->y = fadd(p->y, p->vy);
        p->life--;

        if (p->life <= 0) {
            fx_count--;
            if (i < fx_count) {
                fx[i] = fx[fx_count];
                i--;
            }
        } else {
            int sx = fixtoi(p->x);
            int sy = fixtoi(p->y);
            int col;

            if (p->fade == FADE_HOT) {
                int step = (FX_FADE_FRAMES - p->life) >> FX_FADE_STEP;
                if (step > fx_hot_last) step = fx_hot_last;
                if (step < 0) step = 0;
                col = fx_hot_ramp[step];
            } else {
                col = p->color - (FX_FADE_FRAMES - p->life);
                if (col < CLR_DARK_END) col = CLR_DARK_END;

                if (col > CLR_WHITE) col = CLR_WHITE;
            }

            if (sx >= 0 && sx < SCREEN_W && sy >= 0 && sy < SCREEN_H)
                putpixel(backbuf, sx, sy, col);
        }
    }
}

/* Consume a life and start the ship explosion at its current position. */
static void kill_ship(void)
{
    if (lives > 0)
        lives--;
    if (lives <= 0) {
        lives = 0;
        last_life = 1;

    }
    explo_x  = ship.x;
    explo_y  = ship.y;
    ship.dying = 1;

    explo_anim.frame = 0;
    explo_anim.countdown = explo_anim.step_advance;
    if (sfx_explo)
        play_sample(sfx_explo, SFX_VOL_EXPLO, SFX_PAN_CENTRE,
                    SFX_FREQ_AS_RECORDED, 0);

    spawn_fx(ship.x, ship.y, ship.vx, ship.vy, itofix(0),
             FX_MODE_HOT, FX_COUNT_BURST);
}

/* Seed the active stars and reset per-layer drift. */
static void init_starfield(void)
{
    int i, j;

    for (i = 0; i < star_count; i++) {
        stars[i].x     = itofix(rand() % SCREEN_W);
        stars[i].y     = itofix(rand() % SCREEN_H);
        stars[i].layer = rand() % STAR_LAYERS;

        for (j = 0; j < 3; j++) {
            stars[i].hx[j] = stars[i].x;
            stars[i].hy[j] = stars[i].y;
        }
    }

    for (i = 0; i < STAR_LAYERS; i++) {
        layer_vx[i] = 0;
        layer_vy[i] = 0;
    }
}

/* Clear the exhaust particle pool. */
static void init_exhaust(void)
{
    exhaust_count = 0;
}

/* Precompute rotated engine-nozzle offsets for all 256 binary angles. */
static void build_nozzle_lut(void)
{
    int i;
    fixed local_x = itofix(SHIP_EXHAUST_X - SHIP_PIVOT_X);
    fixed local_y = itofix(SHIP_EXHAUST_Y - SHIP_PIVOT_Y);

    for (i = 0; i < 256; i++) {
        fixed angle = itofix(i);
        fixed cos_a = fixcos(angle);
        fixed sin_a = fixsin(angle);

        nozzle_lut[i].dx = fsub(fmul(local_x, cos_a), fmul(local_y, sin_a));
        nozzle_lut[i].dy = fadd(fmul(local_x, sin_a), fmul(local_y, cos_a));
    }
}

/* Initialize asteroid a with the requested size, position, and entry edge. */
static void init_asteroid_one(Asteroid *a, int size_type, int x, int y, int edge)
{
    int i;
    const BaseVert *base;
    const int *degree;
    const unsigned char (*nbr)[7];
    int vert_count, tang_x, tang_y, tang_z, radial_pct, scale_pct;
    int r0[ASTEROID_MAX_VERTS];
    int r1[ASTEROID_MAX_VERTS];
    int   drift_pct;
    fixed drift, drift_dir;
    fixed best_r, vr, wz;

    a->size_type     = size_type;

    a->armed         = (edge < 0) ? 1 : 0;

    a->spawn_fade    = 0;

    a->entry_axis    = (edge == SPAWN_EDGE_TOP) ? 1 : 0;
    a->pos_x         = itofix(x);
    a->pos_y         = itofix(y);

    if (edge >= 0) {
        fixed aim_x = fsub(ship.x, itofix(x));
        fixed aim_y = fsub(ship.y, itofix(y));

        if (edge == SPAWN_EDGE_TOP) {

            if (aim_x > itofix(AST_TORUS_W / 2))       aim_x = fsub(aim_x, itofix(AST_TORUS_W));
            else if (aim_x < itofix(-AST_TORUS_W / 2)) aim_x = fadd(aim_x, itofix(AST_TORUS_W));
            aim_y = fadd(aim_y, itofix(AST_AIM_KICK_PX));
        } else {

            if (aim_y > itofix(AST_TORUS_H / 2))       aim_y = fsub(aim_y, itofix(AST_TORUS_H));
            else if (aim_y < itofix(-AST_TORUS_H / 2)) aim_y = fadd(aim_y, itofix(AST_TORUS_H));
            if (edge == SPAWN_EDGE_LEFT) aim_x = fadd(aim_x, itofix(AST_AIM_KICK_PX));
            else                         aim_x = fsub(aim_x, itofix(AST_AIM_KICK_PX));
        }
        drift_dir = fadd(fixatan2(aim_y, aim_x), itofix(64));
    } else {
        drift_dir = itofix(rand() % 256);
    }
    drift_pct  = ast_drift_lo[size_type]
               + (rand() % (ast_drift_hi[size_type] - ast_drift_lo[size_type]));

    {
        int wboost = AST_WAVE_SPEED_STEP * (wave_number - 1);
        if (wboost > AST_WAVE_SPEED_MAX) wboost = AST_WAVE_SPEED_MAX;
        drift_pct = drift_pct * (100 + wboost) / 100;
    }
    drift      = itofix(drift_pct) / 100;
    a->vel_x   = fmul(drift, fixsin(drift_dir));
    a->vel_y   = fmul(drift, -fixcos(drift_dir));
    a->angle_x       = itofix(rand() % 256);
    a->angle_y       = itofix(rand() % 256);

    {
        int div_x, div_y;
        switch (size_type) {
            case AST_LARGE:  div_x = 1334 + (rand() % 1334); div_y = 1334 + (rand() % 1334); break;
            case AST_MEDIUM: div_x =  667 + (rand() %  667); div_y =  667 + (rand() %  667); break;
            default:         div_x =  334 + (rand() %  334); div_y =  334 + (rand() %  334); break;
        }

        a->rot_speed_x = itofix(256) / div_x;
        a->rot_speed_y = itofix(256) / div_y;
        if (rand() & 1) a->rot_speed_x = -a->rot_speed_x;
        if (rand() & 1) a->rot_speed_y = -a->rot_speed_y;
    }

    switch (size_type) {
        case AST_LARGE:
            base       = rock_base;
            degree     = rock_degree;
            nbr        = rock_nbr;
            vert_count = 26;
            scale_pct  = 100;
            a->shade_scale_x2 = 2;
            tang_x = 5; tang_y = 5; tang_z = 5;
            radial_pct = 25;
            break;
        case AST_MEDIUM:
            base       = rock_base;
            degree     = rock_degree;
            nbr        = rock_nbr;
            vert_count = 26;
            scale_pct  = 50;
            a->shade_scale_x2 = 4;
            tang_x = 5; tang_y = 5; tang_z = 5;
            radial_pct = 25;
            break;
        case AST_SMALL:
        default:
            base       = dipy_base;
            degree     = dipy_degree;
            nbr        = dipy_nbr;
            vert_count = 7;
            scale_pct  = 100;
            a->shade_scale_x2 = 8;
            tang_x = 3; tang_y = 3; tang_z = 3;
            radial_pct = 18;
            break;
    }

    a->vert_count = vert_count;

    for (i = 0; i < vert_count; i++)
        r0[i] = 100 + (rand() % (2 * radial_pct + 1)) - radial_pct;

    for (i = 0; i < vert_count; i++) {
        int sum = 0, n = degree[i], d;
        for (d = 0; d < n; d++)
            sum += r0[nbr[i][d]];
        r1[i] = 100 + ((r0[i] - 100) + (sum - n * 100) / n) / 2;
    }

    for (i = 0; i < vert_count; i++) {
        int bx = (base[i].x * scale_pct) / 100;
        int by = (base[i].y * scale_pct) / 100;
        int bz = (base[i].z * scale_pct) / 100;
        fixed fx, fy, fz, scale;

        scale = itofix(r1[i]) / 100;
        fx = fmul(itofix(bx), scale);
        fy = fmul(itofix(by), scale);
        fz = fmul(itofix(bz), scale);

        fx = fadd(fx, itofix(rand() % tang_x - tang_x / 2));
        fy = fadd(fy, itofix(rand() % tang_y - tang_y / 2));
        fz = fadd(fz, itofix(rand() % tang_z - tang_z / 2));

        a->verts[i].x = fx;
        a->verts[i].y = fy;
        a->verts[i].z = fz;
    }

    best_r = 0;
    for (i = 0; i < vert_count; i++) {
        vr = fixhypot(a->verts[i].x, a->verts[i].y);
        vr = fmul(vr, itofix(ASTEROID_FOCAL));
        wz = fadd(a->verts[i].z, itofix(ASTEROID_Z_OFF));
        vr = fdiv(vr, wz);
        if (vr > best_r) best_r = vr;
    }

    a->radius = itofix(fixtoi(best_r * AST_RADIUS_NUMER / AST_RADIUS_DENOM));
}

/* Replace the current field with count large wave asteroids. */
static void init_asteroids(int count)
{
    int i;
    asteroid_count = 0;

    {
        int keep_n = 0;
        for (i = 0; i < orb_count; i++)
            if (orbs[i].type == ORB_TYPE_SHIELD || orbs[i].age <= 1)
                orbs[keep_n++] = orbs[i];
        orb_count = keep_n;
    }
    for (i = 0; i < count; i++) {
        switch (i % 3) {
        case 0:
            init_asteroid_one(&asteroids[asteroid_count++], AST_LARGE,
                              SCREEN_W / 4 + (rand() % (SCREEN_W / 2)),
                              -AST_ENTRY_OFFSCREEN, SPAWN_EDGE_TOP);
            break;
        case 1:
            init_asteroid_one(&asteroids[asteroid_count++], AST_LARGE,
                              -AST_ENTRY_OFFSCREEN,
                              SCREEN_H / 3 + (rand() % (SCREEN_H / 6)),
                              SPAWN_EDGE_LEFT);
            break;
        default:
            init_asteroid_one(&asteroids[asteroid_count++], AST_LARGE,
                              SCREEN_W + AST_ENTRY_OFFSCREEN,
                              SCREEN_H / 2 + (rand() % (SCREEN_H / 3)),
                              SPAWN_EDGE_RIGHT);
            break;
        }
    }
}

/* Advance the wave counter and spawn the next asteroid set. */
static void new_wave(void)
{
    int n = AST_WAVE_START + (wave_number - 1);
    if (n > AST_WAVE_MAX) n = AST_WAVE_MAX;
    wave_number++;
    init_asteroids(n);
}

/* Advance animation a by one simulation frame. */
static void anim_tick(Anim *a)
{

    if (--a->countdown <= 0) {
        a->countdown = a->step_advance;
        if (a->frame + 1 < ANIM_FRAMES) {
            a->frame++;
        } else if (!a->one_shot) {
            a->frame = 0;
        }
    }
}

/* Initialize animation a from strip; one_shot selects clamping or looping. */
static void anim_init(Anim *a, BITMAP *strip, int one_shot)
{
    a->strip = strip;
    a->frame_side = strip->w / ANIM_FRAMES;
    a->frame = 0;
    a->step_advance = ANIM_STEP_NOMINAL;
    a->countdown = a->step_advance;
    a->one_shot = one_shot;
}

/* Update all FPS-derived animation and bullet timing after a new FPS sample. */
static void update_fps_timing(void)
{
    int anim_step;
    int bullet_step;
    int bullet_life;

    if (fps <= 0)
        return;

    anim_step = fps / ANIM_FPS;
    if (anim_step <= 0)
        anim_step = ANIM_STEP_NOMINAL;

    if (shield_anim.step_advance != anim_step) {
        shield_anim.step_advance = anim_step;
        shield_anim.countdown = anim_step;
    }
    if (orb_anim.step_advance != anim_step) {
        orb_anim.step_advance = anim_step;
        orb_anim.countdown = anim_step;
    }
    if (explo_anim.step_advance != anim_step) {
        explo_anim.step_advance = anim_step;
        explo_anim.countdown = anim_step;
    }

    bullet_step = fps / BULLET_SHOTS_SEC;
    bullet_life = fps * BULLET_LIFE_SEC;
    if (bullet_step > 0)
        bullet_cool_steps = bullet_step;
    if (bullet_life > 0)
        bullet_life_steps = bullet_life;
}

/* Draw the current frame of animation a centered at (x, y) on bmp. */
static void anim_draw(Anim *a, BITMAP *bmp, int x, int y)
{
    const int side = a->frame_side;

    x -= side / 2;
    y -= side / 2;
    masked_blit(a->strip, bmp, a->frame * side, 0, x, y, side, side);
}

/* Draw a selected frame of animation a centered at (x, y) on bmp. */
static void anim_draw_frame(Anim *a, int frame, BITMAP *bmp, int x, int y)
{
    const int side = a->frame_side;

    x -= side / 2;
    y -= side / 2;
    masked_blit(a->strip, bmp, frame * side, 0, x, y, side, side);
}

/* Decrement the bullet fire cooldown once per simulation frame. */
static void update_bullet_clocks(void)
{
    if (bullet_cool > 0)
        bullet_cool--;
}

/* Fire one bullet if the cooldown and active-bullet cap permit it. */
static void fire_bullet(void)
{
    int i, n = 0;
    Bullet *b = NULL;

    if (bullet_cool > 0) return;

    for (i = 0; i < MAX_BULLETS; i++) {
        if (bullets[i].live) n++;
        else if (!b) b = &bullets[i];
    }
    if (!b || n >= MAX_BULLETS) return;

    b->x = ship.x;
    b->y = ship.y;

    b->vx = fadd(ship.vx, fmul(fixsin(ship.angle), BULLET_MUZZLE));
    b->vy = fsub(ship.vy, fmul(fixcos(ship.angle), BULLET_MUZZLE));
    b->angle = ship.angle;
    b->life = bullet_life_steps;
    b->live = 1;

    bullet_cool = bullet_cool_steps;

    if (sfx_pew)
        play_sample(sfx_pew, SFX_VOL_PEW, SFX_PAN_CENTRE, SFX_FREQ_AS_RECORDED, 0);
}

/* Move active bullets and retire expired or off-screen shots. */
static void update_bullets(void)
{
    int i;

    for (i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &bullets[i];
        if (!b->live) continue;

        b->x = fadd(b->x, b->vx);
        b->y = fadd(b->y, b->vy);

        if (--b->life <= 0) { b->live = 0; continue; }

        if (b->x < itofix(-BULLET_HALF_PX) ||
            b->x >= itofix(SCREEN_W + BULLET_HALF_PX) ||
            b->y < itofix(-BULLET_HALF_PX) ||
            b->y >= itofix(SCREEN_H + BULLET_HALF_PX))
            b->live = 0;
    }
}

/* Spawn a random score-orb payout at (x, y). */
static void spawn_orbs(fixed x, fixed y)
{
    int n = ORB_SPAWN_MIN + rand() % (ORB_SPAWN_MAX - ORB_SPAWN_MIN + 1);
    int i;

    for (i = 0; i < n && orb_count < ORB_SPAWN_CAP; i++) {
        Orb     *o  = &orbs[orb_count++];
        fixed  drift, drift_dir;
        int      pct;
        o->x = x;
        o->y = y;

        pct       = ORB_DRIFT_LO + (rand() % (ORB_DRIFT_HI - ORB_DRIFT_LO));
        drift     = itofix(pct) / 100;
        drift_dir = itofix(rand() % 256);
        o->vx     = fmul(drift, fixsin(drift_dir));
        o->vy     = fmul(drift, -fixcos(drift_dir));
        o->age    = 0;

        o->phase  = rand() % ANIM_FRAMES;
        o->type   = ORB_TYPE_ORB;
    }
}

/* Spawn a shield pickup at (x, y) if the shared pool has room. */
static void spawn_shield_pickup(fixed x, fixed y)
{
    if (orb_count >= MAX_ORBS)
        return;
    {
        Orb    *o  = &orbs[orb_count++];
        fixed   drift, drift_dir;
        int     pct;
        o->x = x;
        o->y = y;
        pct       = ORB_DRIFT_LO + (rand() % (ORB_DRIFT_HI - ORB_DRIFT_LO));
        drift     = itofix(pct) / 100;
        drift_dir = itofix(rand() % 256);
        o->vx     = fmul(drift, fixsin(drift_dir));
        o->vy     = fmul(drift, -fixcos(drift_dir));
        o->age    = 0;
        o->phase  = 0;
        o->type   = ORB_TYPE_SHIELD;
    }
}

/* Remove asteroid hole and spawn its next-tier children with the supplied kick. */
static void split_children(int hole, fixed kick_x, fixed kick_y)
{
    Asteroid *p = &asteroids[hole];
    int next_tier = p->size_type + 1;
    fixed px = p->pos_x, py = p->pos_y;
    fixed vx = p->vel_x, vy = p->vel_y;
    int kids, room, i;

    if (sfx_rockbrk)
        play_sample(sfx_rockbrk, SFX_VOL_ROCKBRK * sfx_break_pct[p->size_type] / 100,
                    SFX_PAN_CENTRE, SFX_FREQ_AS_RECORDED, 0);

    if (hole != asteroid_count - 1) asteroids[hole] = asteroids[asteroid_count - 1];
    asteroid_count--;

    if (next_tier > AST_SMALL) {

        spawn_orbs(px, py);
        return;
    }

    spawn_fx(px, py, vx, vy, itofix(0), FX_MODE_SPLIT, FX_COUNT_BURST);

    kids = (wave_number >= AST_WAVE_SPLIT_THREE_FROM && (rand() & 1)) ?
           AST_SPLIT_MAX_CHILDREN : 2;
    room = MAX_ASTEROIDS - asteroid_count;
    if (kids > room) kids = room;
    for (i = 0; i < kids; i++) {

        Asteroid *c = &asteroids[asteroid_count];
        init_asteroid_one(c, next_tier, fixtoi(px), fixtoi(py), SPAWN_EDGE_NONE);

        if (c->pos_x < itofix(AST_ENTRY_OFFSCREEN))
            c->pos_x = itofix(AST_ENTRY_OFFSCREEN);
        else if (c->pos_x >= itofix(SCREEN_W - AST_ENTRY_OFFSCREEN))
            c->pos_x = itofix(SCREEN_W - AST_ENTRY_OFFSCREEN - 1);
        if (c->pos_y < itofix(AST_ENTRY_OFFSCREEN))
            c->pos_y = itofix(AST_ENTRY_OFFSCREEN);
        else if (c->pos_y >= itofix(SCREEN_H - AST_ENTRY_OFFSCREEN))
            c->pos_y = itofix(SCREEN_H - AST_ENTRY_OFFSCREEN - 1);

        c->vel_x      = fadd(vx, (i == 0) ?  kick_x :
                                    (i == 1) ? -kick_x :  kick_y);
        c->vel_y      = fadd(vy, (i == 0) ?  kick_y :
                                    (i == 1) ? -kick_y : -kick_x);
        c->spawn_fade = AST_SPAWN_FADE_FRAMES;
        asteroid_count++;
    }
}

/* Animate, move, attract, age, and retire active orbs and pickups. */
static void update_orbs(void)
{
    int    i;
    int    ax, ay;
    fixed  dx, dy, adx, ady;
    fixed  margin;

    if (orb_count) anim_tick(&orb_anim);

    for (i = 0; i < orb_count; i++) {
        Orb *o = &orbs[i];

        dx = fsub(o->x, ship.x);
        dy = fsub(o->y, ship.y);

        adx = (dx < 0) ? -dx : dx;
        ady = (dy < 0) ? -dy : dy;
        if (adx < itofix(ORB_MAGNET_PX) && ady < itofix(ORB_MAGNET_PX)) {

            ax = fixtoi(adx);
            ay = fixtoi(ady);
            if (ax * ax + ay * ay < ORB_MAGNET_PX * ORB_MAGNET_PX) {
                o->x = fsub(o->x, dx >> ORB_MAGNET_SHIFT);
                o->y = fsub(o->y, dy >> ORB_MAGNET_SHIFT);
            }
        }

        o->x = fadd(o->x, o->vx);
        o->y = fadd(o->y, o->vy);

        margin = itofix(o->type == ORB_TYPE_SHIELD ? SHLD_PICK_HALF_PX : ORB_SPRITE_HALF_PX);
        o->age++;
        if (o->age > ORB_LIFE_FRAMES ||
            o->x < -margin ||
            o->x >= itofix(SCREEN_W) + margin ||
            o->y < -margin ||
            o->y >= itofix(SCREEN_H) + margin) {
            if (i != orb_count - 1) orbs[i] = orbs[orb_count - 1];
            orb_count--;
            i--;
        }
    }
}

/* Draw visible score orbs and shield pickups. */
static void draw_orbs(void)
{
    int i, age, on, f;
    for (i = 0; i < orb_count; i++) {
        age = orbs[i].age;
        if (age >= ORB_BLINK_FAST_AGE)       on = ((age & 3) == 0);
        else if (age >= ORB_BLINK_SLOW_AGE)  on = ((age & 1) == 0);
        else                                 on = 1;
        if (!on) continue;

        if (orbs[i].type == ORB_TYPE_SHIELD) {
            draw_sprite(backbuf, shld_strip,
                        fixtoi(orbs[i].x) - SHLD_PICK_HALF_W,
                        fixtoi(orbs[i].y) - (SHLD_PICK_H / 2));
        } else {
            f = orb_anim.frame + orbs[i].phase;
            if (f >= ANIM_FRAMES) f -= ANIM_FRAMES;

            anim_draw_frame(&orb_anim, f, backbuf,
                            fixtoi(orbs[i].x), fixtoi(orbs[i].y));
        }
    }
}

/* Add one life and play the bonus-life sound. */
static void award_extra_life(void)
{
    lives++;
    if (sfx_life)
        play_sample(sfx_life, SFX_VOL_LIFE, SFX_PAN_CENTRE,
                    SFX_FREQ_AS_RECORDED, 0);
}

/* Collect pickups touching the live ship and apply their rewards. */
static void collide_orbs(void)
{
    int    i;
    if (ship.dying)
        return;

    for (i = 0; i < orb_count; i++) {
        Orb    *o   = &orbs[i];
        fixed   dx, dy, adx, ady, rs, rs2, d2;

        rs  = itofix(o->type == ORB_TYPE_SHIELD ? SHLD_PICK_HIT_PX : ORB_HIT_PX);

        dx = fsub(o->x, ship.x);
        dy = fsub(o->y, ship.y);

        adx = (dx < 0) ? -dx : dx;   if (adx > rs) continue;
        ady = (dy < 0) ? -dy : dy;   if (ady > rs) continue;

        rs2 = fmul(rs, rs);
        d2  = fadd(fmul(adx, adx), fmul(ady, ady));
        if (d2 >= rs2) continue;

        if (o->type == ORB_TYPE_SHIELD) {

            if (ship.spare)
                award_extra_life();

            else
                ship.spare = 1;
        } else {
            score += ORB_SCORE;

            ufo_credit += ORB_SCORE;
        }
        if (sfx_ding)
            play_sample(sfx_ding, SFX_VOL_ORB, SFX_PAN_CENTRE, SFX_FREQ_AS_RECORDED, 0);

        if (i != orb_count - 1) orbs[i] = orbs[orb_count - 1];
        orb_count--;
        i--;
    }
}

/* Initialize a new UFO crossing and reset its reward credit. */
static void spawn_ufo(void)
{
    int hz = UFO_FIRE_HZ_BASE + UFO_FIRE_HZ_PER_WAVE * (wave_number - 1);
    if (hz > UFO_FIRE_HZ_MAX) hz = UFO_FIRE_HZ_MAX;

    ufo_fire_steps = (60 + hz - 1) / hz;

    ufo.vx = (rand() & 1) ? (itofix(UFO_SPEED) / 100) : -(itofix(UFO_SPEED) / 100);
    ufo.x  = (ufo.vx > 0) ? itofix(-UFO_HALF_W) : itofix(SCREEN_W + UFO_HALF_W);

    ufo.bob  = itofix(rand() % 256);
    ufo.y    = fadd(itofix(UFO_BASE_Y),
                    fmul(itofix(UFO_BOB_PX), fixsin(ufo.bob)));
    ufo.cool = ufo_fire_steps;
    ufo.live = 1;
    ufo_credit = 0;
}

/* Move the UFO, update its bob, and fire when its cooldown expires. */
static void update_ufo(void)
{
    int i;
    UfoBlast *b = NULL;

    ufo.x = fadd(ufo.x, ufo.vx);
    ufo.bob = fadd(ufo.bob, UFO_BOB_STEP);
    if (ufo.bob >= itofix(256))
        ufo.bob = fsub(ufo.bob, itofix(256));
    ufo.y = fadd(itofix(UFO_BASE_Y),
                 fmul(itofix(UFO_BOB_PX), fixsin(ufo.bob)));

    if (--ufo.cool <= 0) {
        ufo.cool = ufo_fire_steps;

        for (i = 0; i < MAX_UFO_BLASTS; i++) {
            if (!blasts[i].live && !b) b = &blasts[i];
        }
        if (b) {
            b->x = fadd(ufo.x, itofix((rand() % (2 * UFO_BLAST_JITTER_PX + 1)) -
                                       UFO_BLAST_JITTER_PX));
            b->y = fadd(ufo.y, itofix(UFO_HALF_H));
            b->life = UFO_BLAST_LIFE;
            b->live = 1;
        }
    }

    if (ufo.x < itofix(-UFO_HALF_W) || ufo.x >= itofix(SCREEN_W + UFO_HALF_W))
        ufo.live = 0;
}

/* Move active UFO shots and retire expired or off-screen shots. */
static void update_ufo_blasts(void)
{
    int i;
    for (i = 0; i < MAX_UFO_BLASTS; i++) {
        UfoBlast *b = &blasts[i];
        if (!b->live) continue;

        b->y = fadd(b->y, itofix(UFO_BLAST_SPEED) / 100);

        if (--b->life <= 0) { b->live = 0; continue; }

        if (b->x < itofix(-UFO_BLAST_HALF_W) ||
            b->x >= itofix(SCREEN_W + UFO_BLAST_HALF_W) ||
            b->y < itofix(-UFO_BLAST_HALF_H) ||
            b->y >= itofix(SCREEN_H + UFO_BLAST_HALF_H))
            b->live = 0;
    }
}

/* Draw the UFO and all active UFO shots. */
static void draw_ufo(void)
{
    int i;

    if (ufo.live)
        draw_sprite(backbuf, ufo_strip,
                    fixtoi(ufo.x) - ((UFO_SPRITE_W - 1) / 2),
                    fixtoi(ufo.y) - (UFO_SPRITE_H / 2));

    for (i = 0; i < MAX_UFO_BLASTS; i++) {
        UfoBlast *b = &blasts[i];
        if (!b->live) continue;
        draw_sprite(backbuf, blast_strip,
                    fixtoi(b->x) - UFO_BLAST_HALF_W,
                    fixtoi(b->y) - UFO_BLAST_HALF_H);
    }
}

/* Return nonzero when an arriving asteroid is outside the torus on X. */
static inline int rock_off_torus_x(const Asteroid *a)
{
    return !a->armed && a->entry_axis == 0;
}

/* Return nonzero when an arriving asteroid is outside the torus on Y. */
static inline int rock_off_torus_y(const Asteroid *a)
{
    return !a->armed && a->entry_axis == 1;
}

/* Test stepped bullet paths against the UFO and asteroids, applying the first hit. */
static void collide_bullets(void)
{
    int i, j, s;

    for (i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &bullets[i];
        if (!b->live) continue;

        for (s = 0; s < BULLET_SUBSTEPS && b->live; s++) {

            fixed px = fadd(b->x, (b->vx >> 2) * s);
            fixed py = fadd(b->y, (b->vy >> 2) * s);
            fixed rs, rs2, d2, adx, ady;

            if (ufo.live) {
                fixed ux = fsub(ufo.x, px);
                fixed uy = fsub(ufo.y, py);
                rs = fadd(itofix(UFO_RADIUS_PX), itofix(BULLET_HIT_PX));
                adx = (ux < 0) ? -ux : ux;
                ady = (uy < 0) ? -uy : uy;
                if (adx <= rs && ady <= rs) {
                    rs2 = fmul(rs, rs);
                    d2  = fadd(fmul(adx, adx), fmul(ady, ady));
                    if (d2 < rs2) {

                        ufo.live = 0;
                        score += UFO_KILL_SCORE;
                        spawn_shield_pickup(ufo.x, ufo.y);
                        if (sfx_explo)
                            play_sample(sfx_explo, SFX_VOL_EXPLO, SFX_PAN_CENTRE,
                                        SFX_FREQ_AS_RECORDED, 0);

                        spawn_fx(ufo.x, ufo.y, ufo.vx, itofix(0), itofix(0),
                                 FX_MODE_HOT, FX_COUNT_BURST);
                        b->live = 0;
                        break;
                    }
                }
            }

            for (j = 0; j < asteroid_count; j++) {
                Asteroid *a = &asteroids[j];

                fixed dx = fsub(a->pos_x, px);
                fixed dy = fsub(a->pos_y, py);

                if (!rock_off_torus_x(a)) {
                    if (dx > itofix(AST_TORUS_W / 2))       dx = fsub(dx, itofix(AST_TORUS_W));
                    else if (dx < itofix(-AST_TORUS_W / 2)) dx = fadd(dx, itofix(AST_TORUS_W));
                }
                if (!rock_off_torus_y(a)) {
                    if (dy > itofix(AST_TORUS_H / 2))       dy = fsub(dy, itofix(AST_TORUS_H));
                    else if (dy < itofix(-AST_TORUS_H / 2)) dy = fadd(dy, itofix(AST_TORUS_H));
                }

                rs = fadd(a->radius, itofix(BULLET_HIT_PX));
                adx = (dx < 0) ? -dx : dx;   if (adx > rs) continue;
                ady = (dy < 0) ? -dy : dy;   if (ady > rs) continue;

                rs2 = fmul(rs, rs);
                d2  = fadd(fmul(adx, adx), fmul(ady, ady));
                if (d2 >= rs2) continue;

                b->live = 0;

                spawn_fx(b->x, b->y, a->vel_x, a->vel_y, b->angle,
                         FX_MODE_SPRAY, fx_spray_count[a->size_type]);
                {

                    fixed d = fixhypot(b->vx, b->vy);
                    fixed kick_x = 0, kick_y = 0;
                    if (d > 0) {
                        fixed kick = itofix(AST_SPLIT_KICK_PX) / 100;
                        kick_x = fmul(fdiv(b->vx, d), kick);
                        kick_y = fmul(fdiv(b->vy, d), kick);
                    }

                    split_children(j, kick_x, kick_y);
                }
                break;
            }
        }
    }
}

/* Draw all active bullets from the pre-rotated sprite strip. */
static void draw_bullets(void)
{
    int i;

    for (i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &bullets[i];
        int idx;
        if (!b->live) continue;
        idx = (int)((b->angle >> BULLET_ROT_SHIFT) & (BULLET_ROT_STEPS - 1));

        masked_blit(bullet_lut, backbuf,
                    idx * BULLET_SPRITE_PX, 0,
                    fixtoi(b->x) - BULLET_HALF_PX, fixtoi(b->y) - BULLET_HALF_PX,
                    BULLET_SPRITE_PX, BULLET_SPRITE_PX);
    }
}

/* Advance the ship explosion and respawn or end the run when it finishes. */
static void update_explosion(void)
{
    anim_tick(&explo_anim);
    if (explo_anim.frame >= ANIM_FRAMES - 1)
        respawn_ship();

}

/* Process ship input, shield timing, thrust, velocity, position, and wrapping. */
static void update_ship(void)
{
    fixed thrust_x, thrust_y;

    if (ship.shield > 0) {
        ship.shield--;
        anim_tick(&shield_anim);

    }

    if (key[KEY_LEFT] || key[KEY_A]) {
        ship.angle -= SHIP_TURN_RATE;
    }
    if (key[KEY_RIGHT] || key[KEY_D]) {
        ship.angle += SHIP_TURN_RATE;
    }

    if (key[KEY_UP] || key[KEY_W]) {

        if (!thrust_sounding && sfx_thrust) {
            if (play_sample(sfx_thrust, SFX_VOL_THRUST, SFX_PAN_CENTRE,
                            SFX_FREQ_AS_RECORDED, 1) >= 0)
                thrust_sounding = 1;
        }

        thrust_x = fmul(fixsin(ship.angle), SHIP_THRUST_POWER);
        thrust_y = -fmul(fixcos(ship.angle), SHIP_THRUST_POWER);
        ship.vx  = fadd(ship.vx, thrust_x);
        ship.vy  = fadd(ship.vy, thrust_y);

        if (--exhaust_emit <= 0) {
            exhaust_emit = exhaust_rate;
            if (exhaust_count < MAX_EXHAUST) {
                Particle *p = &exhaust[exhaust_count++];
                int angle_idx = (int)((ship.angle >> 16) & 0xFF);

                p->x   = fadd(ship.x, nozzle_lut[angle_idx].dx);
                p->y   = fadd(ship.y, nozzle_lut[angle_idx].dy);
                p->vx  = -thrust_x * 4;
                p->vy  = -thrust_y * 4;

                p->vx += (rand() & 1) ? -(p->vx >> 1) : (p->vx >> 1);
                p->vy += (rand() & 1) ? -(p->vy >> 1) : (p->vy >> 1);
                p->life  = 20 + (rand() % 15);

                p->color = CLR_EXHAUST_BLUE + (rand() & 1) * 2;
            }
        }
    } else if (thrust_sounding) {

        stop_sample(sfx_thrust);
        thrust_sounding = 0;
    }

    {
        int held = key[KEY_SPACE];
        if (held && !bullet_key_was)
            fire_bullet();
        bullet_key_was = held;
    }

    {
        int held = key[KEY_LCONTROL] || key[KEY_RCONTROL];
        if (held && !shield_key_was && ship.spare) {
            ship.spare  = 0;
            ship.shield = SHIP_SHIELD_FRAMES;
            shield_anim.frame = 0;
            shield_anim.countdown = shield_anim.step_advance;
        }
        shield_key_was = held;
    }

    ship.vx = (fixed)(((long long)ship.vx * SHIP_FRICTION) >> 16);
    ship.vy = (fixed)(((long long)ship.vy * SHIP_FRICTION) >> 16);

    {
        long long spd2 = ((long long)ship.vx * ship.vx +
                          (long long)ship.vy * ship.vy) >> 32;
        if (spd2 > SHIP_MAX_SPEED * SHIP_MAX_SPEED) {
            ship.vx = (fixed)(((long long)ship.vx * 62400) >> 16);
            ship.vy = (fixed)(((long long)ship.vy * 62400) >> 16);
        }
    }

    ship.x = fadd(ship.x, ship.vx);
    ship.y = fadd(ship.y, ship.vy);

    if (ship.entry) {

        if (ship.y >= 0 && ship.y <= itofix(SHIP_ENTRY_CLEAR))
            ship.entry = 0;
    } else {
        if (ship.x < 0)                ship.x = fadd(ship.x, itofix(SCREEN_W));
        else if (ship.x >= itofix(SCREEN_W)) ship.x = fsub(ship.x, itofix(SCREEN_W));
        if (ship.y < 0)                ship.y = fadd(ship.y, itofix(SCREEN_H));
        else if (ship.y >= itofix(SCREEN_H)) ship.y = fsub(ship.y, itofix(SCREEN_H));
    }
}

#define LINE_OUTCODE(x, y)                              \
    (((x) < 0 ? LINE_LEFT :                             \
      (x) >= SCREEN_W ? LINE_RIGHT : 0) |               \
     ((y) < 0 ? LINE_TOP :                              \
      (y) >= SCREEN_H ? LINE_BOTTOM : 0))

/* Clip and draw an opaque 8-bit line from (x0, y0) to (x1, y1); returns nothing. */
static void fast_line8(int x0, int y0, int x1, int y1, int c)
{
    int oc0, oc1, oc;
    int x, y;
    int dx, dy;
    int adx, ady;
    int err;
    int step;
    int n;
    int t;
    unsigned char *p;

    oc0 = LINE_OUTCODE(x0, y0);
    oc1 = LINE_OUTCODE(x1, y1);

    while (oc0 | oc1) {

        if (oc0 & oc1)
            return;

        oc = oc0 ? oc0 : oc1;

        if (oc & LINE_TOP) {
            if (y1 == y0)
                return;

            y = 0;
            x = x0 + (int)(((long)(x1 - x0) * (long)(-y0)) /
                           (long)(y1 - y0));
        }
        else if (oc & LINE_BOTTOM) {
            if (y1 == y0)
                return;

            y = SCREEN_H - 1;
            x = x0 + (int)(((long)(x1 - x0) * (long)(SCREEN_H - 1 - y0)) /
                           (long)(y1 - y0));
        }
        else if (oc & LINE_RIGHT) {
            if (x1 == x0)
                return;

            x = SCREEN_W - 1;
            y = y0 + (int)(((long)(y1 - y0) * (long)(SCREEN_W - 1 - x0)) /
                           (long)(x1 - x0));
        }
        else {
            if (x1 == x0)
                return;

            x = 0;
            y = y0 + (int)(((long)(y1 - y0) * (long)(-x0)) /
                           (long)(x1 - x0));
        }

        if (oc == oc0) {
            x0 = x;
            y0 = y;
            oc0 = LINE_OUTCODE(x0, y0);
        }
        else {
            x1 = x;
            y1 = y;
            oc1 = LINE_OUTCODE(x1, y1);
        }
    }

    dx = x1 - x0;
    dy = y1 - y0;

    adx = (dx >= 0) ? dx : -dx;
    ady = (dy >= 0) ? dy : -dy;

    if (adx >= ady) {

        if (dx < 0) {
            t = x0;
            x0 = x1;
            x1 = t;

            t = y0;
            y0 = y1;
            y1 = t;

            dx = -dx;
            dy = -dy;
        }

        ady = (dy >= 0) ? dy : -dy;
        step = (dy >= 0) ? SCREEN_W : -SCREEN_W;

        p = backbuf->line[y0] + x0;
        err = 0;
        n = dx + 1;

        for (;;) {
            *p = (unsigned char)c;

            if (--n == 0)
                break;

            ++p;
            err += ady;

            if (err >= dx) {
                err -= dx;
                p += step;
            }
        }
    }

    else {
        step = (dy >= 0) ? SCREEN_W : -SCREEN_W;

        p = backbuf->line[y0] + x0;
        err = 0;
        n = ady + 1;

        for (;;) {
            *p = (unsigned char)c;

            if (--n == 0)
                break;

            p += step;
            err += adx;

            if (err >= ady) {
                err -= ady;
                p += (dx >= 0) ? 1 : -1;
            }
        }
    }
}

/* Update layer drift, move stars, and draw pixels or warp trails. */
static void update_starfield(void)
{
    int i, l;
    fixed target_vx, target_vy, diff, parallax_fixed;
    int shift;

    for (l = 0; l < STAR_LAYERS; l++) {

        parallax_fixed = itofix(layer_parallax[l]) >> 8;
        target_vx = -fmul(game_title ? TITLE_DRIFT_VX : ship.vx, parallax_fixed);
        target_vy = -fmul(game_title ? TITLE_DRIFT_VY : ship.vy, parallax_fixed);

        shift = layer_drift_shift[l];
        diff  = fsub(target_vx, layer_vx[l]);
        layer_vx[l] = fadd(layer_vx[l], diff >> shift);
        diff  = fsub(target_vy, layer_vy[l]);
        layer_vy[l] = fadd(layer_vy[l], diff >> shift);
    }

    for (i = 0; i < star_count; i++) {
        Star *s = &stars[i];
        int l = s->layer;
        int sx, sy;

        if (star_warp_streaks) {
            s->hx[2] = s->hx[1]; s->hy[2] = s->hy[1];
            s->hx[1] = s->hx[0]; s->hy[1] = s->hy[0];
            s->hx[0] = s->x;     s->hy[0] = s->y;
        }

        s->x = fadd(s->x, layer_vx[l]);
        s->y = fadd(s->y, layer_vy[l]);

        if (s->x < 0)                      s->x = fadd(s->x, itofix(SCREEN_W));
        else if (s->x >= itofix(SCREEN_W)) s->x = fsub(s->x, itofix(SCREEN_W));
        if (s->y < 0)                      s->y = fadd(s->y, itofix(SCREEN_H));
        else if (s->y >= itofix(SCREEN_H)) s->y = fsub(s->y, itofix(SCREEN_H));

        sx = fixtoi(s->x);
        sy = fixtoi(s->y);

        if (l == 0 && star_warp_streaks) {
            int x0, y0, x1, y1;

            x0 = fixtoi(s->hx[2]); y0 = fixtoi(s->hy[2]);
            x1 = fixtoi(s->hx[1]); y1 = fixtoi(s->hy[1]);
            if (abs(x1 - x0) < 16 && abs(y1 - y0) < 16)
                fast_line8(x0, y0, x1, y1, 5);

            x0 = fixtoi(s->hx[1]); y0 = fixtoi(s->hy[1]);
            x1 = fixtoi(s->hx[0]); y1 = fixtoi(s->hy[0]);
            if (abs(x1 - x0) < 16 && abs(y1 - y0) < 16)
                fast_line8(x0, y0, x1, y1, 10);

            x0 = fixtoi(s->hx[0]); y0 = fixtoi(s->hy[0]);
            x1 = sx; y1 = sy;
            if (abs(x1 - x0) < 16 && abs(y1 - y0) < 16)
                fast_line8(x0, y0, x1, y1, 16);
        } else {
            putpixel(backbuf, sx, sy, star_brightness[l]);
        }
    }
}

/* Advance, fade, draw, and retire exhaust particles. */
static void update_exhaust(void)
{
    int i;

    for (i = 0; i < exhaust_count; i++) {
        Particle *p = &exhaust[i];

        p->x = fadd(p->x, p->vx);
        p->y = fadd(p->y, p->vy);
        p->life--;

        if (p->life <= 0) {

            exhaust_count--;
            if (i < exhaust_count) {
                exhaust[i] = exhaust[exhaust_count];
                i--;
            }
        } else {
            int sx = fixtoi(p->x);
            int sy = fixtoi(p->y);

            if (sx >= 0 && sx < SCREEN_W && sy >= 0 && sy < SCREEN_H) {

                int col = p->color;
                if (p->life < FX_FADE_FRAMES) {
                    col -= (FX_FADE_FRAMES - p->life);
                    if (col < CLR_DARK_END) col = CLR_DARK_END;
                }
                putpixel(backbuf, sx, sy, col);
            }
        }
    }
}

/* Advance asteroid rotation and split-spawn fade counters. */
static void update_asteroids(void)
{
    int i;
    for (i = 0; i < asteroid_count; i++) {
        asteroids[i].angle_x += asteroids[i].rot_speed_x;
        asteroids[i].angle_y += asteroids[i].rot_speed_y;

        if (asteroids[i].spawn_fade > 0) asteroids[i].spawn_fade--;
    }
}

/* Integrate asteroid positions, wrap armed rocks, and arm completed entries. */
static void move_asteroids(void)
{
    int i;
    for (i = 0; i < asteroid_count; i++) {
        Asteroid *a = &asteroids[i];

        a->pos_x = fadd(a->pos_x, a->vel_x);
        a->pos_y = fadd(a->pos_y, a->vel_y);

        if (!a->armed) {
            if (a->entry_axis == 0) {

                if (a->pos_y < 0)                       a->pos_y = fadd(a->pos_y, itofix(SCREEN_H));
                else if (a->pos_y >= itofix(SCREEN_H))  a->pos_y = fsub(a->pos_y, itofix(SCREEN_H));
                if (a->pos_x >= itofix(AST_ENTRY_OFFSCREEN) &&
                    a->pos_x <  itofix(SCREEN_W - AST_ENTRY_OFFSCREEN) &&
                    a->pos_y >= itofix(AST_ENTRY_OFFSCREEN) &&
                    a->pos_y <  itofix(SCREEN_H - AST_ENTRY_OFFSCREEN))
                    a->armed = 1;
            } else {

                if (a->pos_x < 0)                       a->pos_x = fadd(a->pos_x, itofix(SCREEN_W));
                else if (a->pos_x >= itofix(SCREEN_W))  a->pos_x = fsub(a->pos_x, itofix(SCREEN_W));
                if (a->pos_y >= itofix(AST_ENTRY_OFFSCREEN) &&
                    a->pos_y <  itofix(SCREEN_H - AST_ENTRY_OFFSCREEN) &&
                    a->pos_x >= itofix(AST_ENTRY_OFFSCREEN) &&
                    a->pos_x <  itofix(SCREEN_W - AST_ENTRY_OFFSCREEN))
                    a->armed = 1;
            }
        } else {
            if (a->pos_x < 0)                       a->pos_x = fadd(a->pos_x, itofix(SCREEN_W));
            else if (a->pos_x >= itofix(SCREEN_W))  a->pos_x = fsub(a->pos_x, itofix(SCREEN_W));

            if (a->pos_y < 0)                       a->pos_y = fadd(a->pos_y, itofix(SCREEN_H));
            else if (a->pos_y >= itofix(SCREEN_H))  a->pos_y = fsub(a->pos_y, itofix(SCREEN_H));
        }
    }
}

/* Resolve overlapping asteroid pairs with toroidal equal-mass collisions. */
static void collide_asteroids(void)
{
    int i, j;
    for (i = 0; i < asteroid_count - 1; i++) {
        for (j = i + 1; j < asteroid_count; j++) {
            Asteroid *p = &asteroids[i];
            Asteroid *q = &asteroids[j];
            fixed dx = fsub(q->pos_x, p->pos_x);
            fixed dy = fsub(q->pos_y, p->pos_y);
            fixed d2, rs, rs2, d, nx, ny, rel, ov;
            fixed adx, ady;

            if (!(rock_off_torus_x(p) || rock_off_torus_x(q))) {
                if (dx > itofix(AST_TORUS_W / 2))       dx = fsub(dx, itofix(AST_TORUS_W));
                else if (dx < itofix(-AST_TORUS_W / 2)) dx = fadd(dx, itofix(AST_TORUS_W));
            }
            if (!(rock_off_torus_y(p) || rock_off_torus_y(q))) {
                if (dy > itofix(AST_TORUS_H / 2))       dy = fsub(dy, itofix(AST_TORUS_H));
                else if (dy < itofix(-AST_TORUS_H / 2)) dy = fadd(dy, itofix(AST_TORUS_H));
            }

            rs = fadd(p->radius, q->radius);

            adx = (dx < 0) ? -dx : dx;
            if (adx > rs) continue;
            ady = (dy < 0) ? -dy : dy;
            if (ady > rs) continue;

            rs2 = fmul(rs, rs);
            d2  = fadd(fmul(adx, adx), fmul(ady, ady));
            if (d2 >= rs2) continue;

            d = fixhypot(dx, dy);
            if (d <= 0) {
                d  = itofix(1);
                nx = 0; ny = itofix(1);
            } else {
                nx = fdiv(dx, d);
                ny = fdiv(dy, d);
            }

            rel = fadd(fmul(fsub(p->vel_x, q->vel_x), nx),
                       fmul(fsub(p->vel_y, q->vel_y), ny));
            if (rel > 0) {
                p->vel_x = fsub(p->vel_x, fmul(rel, nx));
                p->vel_y = fsub(p->vel_y, fmul(rel, ny));
                q->vel_x = fadd(q->vel_x, fmul(rel, nx));
                q->vel_y = fadd(q->vel_y, fmul(rel, ny));
            }

            ov = fsub(rs, d);
            if (ov > 0) {
                ov = ov >> 1;
                p->pos_x = fsub(p->pos_x, fmul(ov, nx));
                p->pos_y = fsub(p->pos_y, fmul(ov, ny));
                q->pos_x = fadd(q->pos_x, fmul(ov, nx));
                q->pos_y = fadd(q->pos_y, fmul(ov, ny));
            }
        }
    }
}

/* Deflect rocks from an active shield or kill an unshielded ship on contact. */
static void collide_ship_shield(void)
{
    int j;
    if (ship.dying)
        return;

    if (ship.shield > 0) {
        for (j = 0; j < asteroid_count; j++) {
            Asteroid *a = &asteroids[j];
            fixed dx = fsub(a->pos_x, ship.x);
            fixed dy = fsub(a->pos_y, ship.y);
            fixed d2, rs, rs2, d, nx, ny, rel, ov;
            fixed adx, ady;

            if (!rock_off_torus_x(a)) {
                if (dx > itofix(AST_TORUS_W / 2))       dx = fsub(dx, itofix(AST_TORUS_W));
                else if (dx < itofix(-AST_TORUS_W / 2)) dx = fadd(dx, itofix(AST_TORUS_W));
            }
            if (!rock_off_torus_y(a)) {
                if (dy > itofix(AST_TORUS_H / 2))       dy = fsub(dy, itofix(AST_TORUS_H));
                else if (dy < itofix(-AST_TORUS_H / 2)) dy = fadd(dy, itofix(AST_TORUS_H));
            }

            rs = fadd(a->radius, itofix(SHIP_SHIELD_PX));

            adx = (dx < 0) ? -dx : dx;   if (adx > rs) continue;
            ady = (dy < 0) ? -dy : dy;   if (ady > rs) continue;

            rs2 = fmul(rs, rs);
            d2  = fadd(fmul(adx, adx), fmul(ady, ady));
            if (d2 >= rs2) continue;

            d = fixhypot(dx, dy);
            if (d <= 0) { d = itofix(1); nx = 0; ny = itofix(1); }
            else        { nx = fdiv(dx, d); ny = fdiv(dy, d); }

            rel = fadd(fmul(fsub(a->vel_x, ship.vx), nx),
                       fmul(fsub(a->vel_y, ship.vy), ny));
            if (rel < 0) {
                fixed rx = fmul(rel, nx);
                fixed ry = fmul(rel, ny);
                a->vel_x = fsub(a->vel_x, fadd(rx, rx));
                a->vel_y = fsub(a->vel_y, fadd(ry, ry));
            }
            ov = fsub(rs, d);
            if (ov > 0) {
                a->pos_x = fadd(a->pos_x, fmul(ov, nx));
                a->pos_y = fadd(a->pos_y, fmul(ov, ny));
            }
        }
    } else {

        int dead = 0;
        for (j = 0; j < asteroid_count; j++) {
            Asteroid *a = &asteroids[j];
            fixed dx, dy, rs, rs2, d2, adx, ady;

            dx = fsub(a->pos_x, ship.x);
            dy = fsub(a->pos_y, ship.y);
            if (!rock_off_torus_x(a)) {
                if (dx > itofix(AST_TORUS_W / 2))       dx = fsub(dx, itofix(AST_TORUS_W));
                else if (dx < itofix(-AST_TORUS_W / 2)) dx = fadd(dx, itofix(AST_TORUS_W));
            }
            if (!rock_off_torus_y(a)) {
                if (dy > itofix(AST_TORUS_H / 2))       dy = fsub(dy, itofix(AST_TORUS_H));
                else if (dy < itofix(-AST_TORUS_H / 2)) dy = fadd(dy, itofix(AST_TORUS_H));
            }

            rs = fadd(a->radius, itofix(SHIP_RADIUS_PX));
            adx = (dx < 0) ? -dx : dx;   if (adx > rs) continue;
            ady = (dy < 0) ? -dy : dy;   if (ady > rs) continue;
            rs2 = fmul(rs, rs);
            d2  = fadd(fmul(adx, adx), fmul(ady, ady));
            if (d2 < rs2) { dead = 1; break; }
        }

        if (!dead && ufo.live) {
            fixed ux = fsub(ufo.x, ship.x);
            fixed uy = fsub(ufo.y, ship.y);
            fixed ur = fadd(itofix(UFO_RADIUS_PX), itofix(SHIP_RADIUS_PX));
            fixed uadx = (ux < 0) ? -ux : ux;
            fixed uady = (uy < 0) ? -uy : uy;
            if (uadx <= ur && uady <= ur &&
                fadd(fmul(uadx, uadx), fmul(uady, uady)) < fmul(ur, ur))
                dead = 1;
        }
        if (!dead) {
            for (j = 0; j < MAX_UFO_BLASTS; j++) {
                UfoBlast *k = &blasts[j];
                fixed bx, by, br, badx, bady;
                if (!k->live) continue;
                bx  = fsub(k->x, ship.x);
                by  = fsub(k->y, ship.y);
                br  = fadd(itofix(UFO_BLAST_RADIUS_PX), itofix(SHIP_RADIUS_PX));
                badx = (bx < 0) ? -bx : bx;
                bady = (by < 0) ? -by : by;
                if (badx <= br && bady <= br &&
                    fadd(fmul(badx, badx), fmul(bady, bady)) < fmul(br, br)) {
                    k->live = 0;
                    dead = 1;
                    break;
                }
            }
        }

        if (dead)
            kill_ship();
    }
}

/* Build and sort edge shade keys for asteroid a. */
static void shade_sort_asteroid(Asteroid *a, int edge_count)
{
    int e, key, i;
    const unsigned char (*edges)[2];

    switch (a->size_type) {
        case AST_LARGE:
        case AST_MEDIUM:
            edges = rock_edges;
            break;
        default:
            edges = dipy_edges;
            break;
    }

    for (e = 0; e < edge_count; e++) {
        int ea = edges[e][0];
        int eb = edges[e][1];
        fixed avg_z = (a->proj[ea].z + a->proj[eb].z) >> 1;
        int z_val = fixtoi(avg_z);
        int bright;

        int t = ((z_val - ASTEROID_Z_OFF) * a->shade_scale_x2 >> 1) + SHADE_T_CENTRE;
        if (t < 0) t = 0;
        if (t > 64) t = 64;
        bright = depth_shade_lut[t];

        a->shade_key[e] = ((unsigned int)bright << 8) | (unsigned int)e;
    }

    for (i = 1; i < edge_count; i++) {
        key = (int)a->shade_key[i];
        for (e = i - 1; e >= 0 && (int)a->shade_key[e] > key; e--)
            a->shade_key[e + 1] = a->shade_key[e];
        a->shade_key[e + 1] = (unsigned int)key;
    }
}

/* Draw asteroid a at (cx, cy) using its precomputed shade order. */
static void draw_asteroid_edges(Asteroid *a, int cx, int cy, int edge_count)
{
    int e;
    const unsigned char (*edges)[2];

    const int boost = a->spawn_fade >> 2;

    switch (a->size_type) {
        case AST_LARGE:
        case AST_MEDIUM:
            edges = rock_edges;
            break;
        default:
            edges = dipy_edges;
            break;
    }

    for (e = 0; e < edge_count; e++) {
        unsigned int key = a->shade_key[e];
        int ea, eb;
        int c;

        eb = (int)(key & 255);
        ea = edges[eb][0];
        eb = edges[eb][1];

        c = (int)(key >> 8) + boost;
        if (c > CLR_HUD_TEXT) c = CLR_HUD_TEXT;

        fast_line8(cx + a->proj[ea].sx, cy + a->proj[ea].sy,
                   cx + a->proj[eb].sx, cy + a->proj[eb].sy,
                   c);
    }
}

/* Project, shade-sort, and draw one asteroid with required wrap copies. */
static void draw_asteroid_one(Asteroid *a)
{
    int i;
    int mx, my;
    int edge_count;
    fixed sin_x, cos_x, sin_y, cos_y;
    int cx = fixtoi(a->pos_x);
    int cy = fixtoi(a->pos_y);

    sin_x = fixsin(a->angle_x);
    cos_x = fixcos(a->angle_x);
    sin_y = fixsin(a->angle_y);
    cos_y = fixcos(a->angle_y);

    mx = my = 0;
    for (i = 0; i < a->vert_count; i++) {
        fixed x = a->verts[i].x;
        fixed y = a->verts[i].y;
        fixed z = a->verts[i].z;
        int sx, sy;

        fixed x1 = fadd(fmul(x, cos_y), fmul(z, sin_y));
        fixed z1 = fsub(fmul(z, cos_y), fmul(x, sin_y));

        fixed y2 = fsub(fmul(y, cos_x), fmul(z1, sin_x));
        fixed z2 = fadd(fmul(y, sin_x), fmul(z1, cos_x));

        fixed wz = fadd(z2, itofix(ASTEROID_Z_OFF));

        sx = fixtoi(fdiv(fmul(x1, itofix(ASTEROID_FOCAL)), wz));
        sy = fixtoi(fdiv(fmul(y2, itofix(ASTEROID_FOCAL)), wz));
        a->proj[i].sx = sx;
        a->proj[i].sy = sy;
        a->proj[i].z  = wz;

        if (sx < 0) sx = -sx;
        if (sy < 0) sy = -sy;
        if (sx > mx) mx = sx;
        if (sy > my) my = sy;
    }
    a->ext_x = mx;
    a->ext_y = my;

    edge_count = (a->size_type == AST_SMALL) ? ASTEROID_DIPY_EDGES
                                             : ASTEROID_ROCK_EDGES;
    shade_sort_asteroid(a, edge_count);

    {
        int xs[2], ys[2];
        int nxs, nys, ox, oy;

        if (a->armed) {
            xs[0] = 0; nxs = 1;
            if (cx - mx < 0)               xs[nxs++] =  SCREEN_W;
            else if (cx + mx > SCREEN_W - 1) xs[nxs++] = -SCREEN_W;

            ys[0] = 0; nys = 1;
            if (cy - my < 0)               ys[nys++] =  SCREEN_H;
            else if (cy + my > SCREEN_H - 1) ys[nys++] = -SCREEN_H;
        } else {
            xs[0] = 0; nxs = 1;
            ys[0] = 0; nys = 1;
        }

        for (ox = 0; ox < nxs; ox++)
            for (oy = 0; oy < nys; oy++) {
                int bx = cx + xs[ox];
                int by = cy + ys[oy];

                if (bx + mx < 0 || bx - mx > SCREEN_W - 1 ||
                    by + my < 0 || by - my > SCREEN_H - 1)
                    continue;
                draw_asteroid_edges(a, bx, by, edge_count);
            }
    }
}

/* Draw every active asteroid. */
static void draw_asteroids(void)
{
    int i;
    for (i = 0; i < asteroid_count; i++) {
        draw_asteroid_one(&asteroids[i]);
    }
}

/* Draw the live ship and shield, or the active death explosion. */
static void draw_ship(void)
{
    int sx = fixtoi(ship.x);
    int sy = fixtoi(ship.y);

    if (ship.dying) {
        anim_draw(&explo_anim, backbuf, fixtoi(explo_x), fixtoi(explo_y));
        return;
    }

    {
        int xs[2], ys[2];
        int nxs, nys, ox, oy;
        int shield_on = 0;

        const int ex_off = SHIP_DRAW_EXTENT_PX;

        if (ship.shield > SHIP_SHIELD_SLOW)       shield_on = 1;
        else if (ship.shield > SHIP_SHIELD_FAST)  shield_on = !(ship.shield & 1);
        else if (ship.shield > 0)                 shield_on = (frame_count & 3) == 0;

        {
            const int ex = shield_on ? SHIP_SHIELD_DRAW_PX : ex_off;

            xs[0] = 0; nxs = 1;
            ys[0] = 0; nys = 1;
            if (!ship.entry) {
                if (sx - ex < 0)                 xs[nxs++] =  SCREEN_W;
                else if (sx + ex > SCREEN_W - 1) xs[nxs++] = -SCREEN_W;

                if (sy - ex < 0)                 ys[nys++] =  SCREEN_H;
                else if (sy + ex > SCREEN_H - 1) ys[nys++] = -SCREEN_H;
            }
        }

        {
            int idx = (int)(ship.angle >> SHIP_ROT_SHIFT) & (SHIP_ROT_STEPS - 1);
            const int col = idx * SHIP_ROT_CELL;

            for (ox = 0; ox < nxs; ox++)
                for (oy = 0; oy < nys; oy++)
                    masked_blit(ship_lut, backbuf, col, 0,
                                sx + xs[ox] - SHIP_ROT_PIVOT,
                                sy + ys[oy] - SHIP_ROT_PIVOT,
                                SHIP_ROT_CELL, SHIP_ROT_CELL);
        }

        if (shield_on)
            for (ox = 0; ox < nxs; ox++)
                for (oy = 0; oy < nys; oy++)
                    anim_draw(&shield_anim, backbuf, sx + xs[ox], sy + ys[oy]);
    }
}

/* Draw cached lives, score, shield reserve, and FPS indicators. */
static void draw_hud(void)
{
    static char lives_buf[24] = "";
    static char score_buf[24] = "";
    static char fps_buf[24] = "";
    static int last_lives = -1;
    static int hud_last_score = -1;

    static int last_fps = -1;

    if (lives != last_lives) {
        sprintf(lives_buf, "Ships: %d", (lives > SHIP_LIVES_MAX) ? SHIP_LIVES_MAX : lives);
        last_lives = lives;
        clear_to_color(hud_lives, 0);
        textout_ex(hud_lives, font, lives_buf, 0, 0, CLR_HUD_TEXT, -1);
        hud_lives_px = text_length(font, lives_buf);
    }
    if (score != hud_last_score) {
        sprintf(score_buf, "pts: %06d", (score > HUD_SCORE_MAX) ? HUD_SCORE_MAX : score);
        hud_last_score = score;
        clear_to_color(hud_score, 0);
        textout_ex(hud_score, font, score_buf, 0, 0, CLR_HUD_TEXT, -1);
        hud_score_px = text_length(font, score_buf);
    }
    if (fps != last_fps) {
        sprintf(fps_buf, "FPS: %03d", fps);
        last_fps = fps;
        clear_to_color(hud_fps, 0);
        textout_ex(hud_fps, font, fps_buf, 0, 0, CLR_HUD_TEXT, -1);
        hud_fps_px = text_length(font, fps_buf);
    }

    masked_blit(hud_lives, backbuf, 0, 0, 1, 1, hud_lives_px, HUD_GLYPH_PX);
    if (ship.spare)
        draw_sprite(backbuf, shld_strip, 1 + hud_lives_px + 2, 1);
    masked_blit(hud_score, backbuf, 0, 0, SCREEN_W / 2 - hud_score_px / 2, 1,
                hud_score_px, HUD_GLYPH_PX);
    masked_blit(hud_fps, backbuf, 0, 0, SCREEN_W - 1 - hud_fps_px, 1,
                hud_fps_px, HUD_GLYPH_PX);
}

/* Draw the cached GAME OVER banner. */
static void draw_game_over(void)
{
    static int drawn = 0;

    if (!drawn) {
        drawn = 1;
        clear_to_color(gameover_strip, 0);
        textout_ex(gameover_strip, font, "G A M E   O V E R", 0, 0, CLR_HUD_TEXT, -1);
    }
    masked_blit(gameover_strip, backbuf, 0, 0, GAMEOVER_X, GAMEOVER_Y,
                GAMEOVER_W, HUD_GLYPH_PX);
}

/* Draw the title logo, scores, detail setting, and start prompt. */
static void draw_title(void)
{
    static char title_buf[24] = "";
    static int last_details = -1;
    static int start_drawn = 0;
    static int last_last_shown = -1;
    static int last_high_shown = -1;
    static int last_last_px = 0, last_high_px = 0;

    if (details_high != last_details) {
        sprintf(title_buf, "F1: Details  %s", details_high ? "High" : "Normal");
        last_details = details_high;
        clear_to_color(title_details, 0);
        textout_ex(title_details, font, title_buf, 0, 0, CLR_HUD_TEXT, -1);
        title_details_px = text_length(font, title_buf);
    }

    if (last_score != last_last_shown) {
        last_last_shown = last_score;
        sprintf(title_buf, "Last score  %06d",
                (last_score > HUD_SCORE_MAX) ? HUD_SCORE_MAX : last_score);
        clear_to_color(title_last, 0);
        textout_ex(title_last, font, title_buf, 0, 0, CLR_HUD_TEXT, -1);
        last_last_px = text_length(font, title_buf);
    }
    if (high_score != last_high_shown) {
        last_high_shown = high_score;
        sprintf(title_buf, "High score  %06d",
                (high_score > HUD_SCORE_MAX) ? HUD_SCORE_MAX : high_score);
        clear_to_color(title_high, 0);
        textout_ex(title_high, font, title_buf, 0, 0, CLR_HUD_TEXT, -1);
        last_high_px = text_length(font, title_buf);
    }
    if (!start_drawn) {
        start_drawn = 1;
        clear_to_color(title_start, 0);
        textout_ex(title_start, font, "Press space to start", 0, 0, CLR_HUD_TEXT, -1);
        title_start_px = text_length(font, "Press space to start");
    }

    masked_blit(logo, backbuf, 0, 0, (SCREEN_W - logo->w) / 2, TITLE_LOGO_Y,
                logo->w, logo->h);
    masked_blit(title_last, backbuf, 0, 0, TITLE_LAST_X, TITLE_SCORE_Y,
                last_last_px, HUD_GLYPH_PX);
    masked_blit(title_high, backbuf, 0, 0, TITLE_HIGH_X, TITLE_SCORE_Y,
                last_high_px, HUD_GLYPH_PX);
    masked_blit(title_details, backbuf, 0, 0,
                (SCREEN_W - title_details_px) / 2, TITLE_DETAILS_Y,
                title_details_px, HUD_GLYPH_PX);
    masked_blit(title_start, backbuf, 0, 0,
                (SCREEN_W - title_start_px) / 2, TITLE_START_Y,
                title_start_px, HUD_GLYPH_PX);
}

/* Reset all per-run state and create the opening wave. */
static void start_run(void)
{
    int i;

    if (thrust_sounding) {

        stop_sample(sfx_thrust);
        thrust_sounding = 0;
    }

    score = 0;
    lives = SHIP_LIVES_START;
    wave_number = 1;
    ufo_credit = 0;
    next_extra_life = EXTRA_LIFE_SCORE;
    frame_count = 0;

    last_life = 0;
    game_over = 0;
    game_over_frames = 0;

    bullet_life_steps = BULLET_LIFE_STEPS;
    bullet_key_was = 1;
    exhaust_emit = 0;
    esc_key_prev = 1;
    fps_frames = 0;
    fps_last_sec = sec_ticks;

    ufo.live = 0;
    ufo.cool = 0;
    for (i = 0; i < MAX_UFO_BLASTS; i++)
        blasts[i].live = 0;

    for (i = 0; i < MAX_BULLETS; i++)
        bullets[i].live = 0;

    anim_init(&shield_anim, shield_strip, 0);
    anim_init(&orb_anim,    orb_strip,   0);
    anim_init(&explo_anim,  explo_strip, 1);

    init_ship();
    init_starfield();
    init_exhaust();
    init_fx();

    init_asteroids(AST_WAVE_START);
}

/* Run the title loop; return nonzero to start a game or zero to exit. */
static int run_title_screen(void)
{
    while (running && game_title) {
        frame_count++;

        if (key[KEY_ESC] && !esc_key_prev)
            running = 0;
        esc_key_prev = key[KEY_ESC];

        if (key[KEY_F1] && !f1_key_prev) {
            details_high = !details_high;
            star_count = details_high ? STAR_COUNT_HIGH : STAR_COUNT_NORMAL;
            exhaust_rate = details_high ? EXHAUST_RATE_HIGH : EXHAUST_RATE_NORMAL;
            fx_shift = details_high ? FX_SHIFT_HIGH : FX_SHIFT_NORMAL;
            star_warp_streaks = details_high;
            init_starfield();
        }
        f1_key_prev = key[KEY_F1];

        clear_bitmap(backbuf);
        update_starfield();
        draw_title();

        vsync();
        blit(backbuf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);

        if (key[KEY_SPACE] && !space_key_prev)
            game_title = 0;
        space_key_prev = key[KEY_SPACE];
    }

    return running;
}

/* Initialize resources, run the title/game loops, release resources, and return status. */
int main(void)
{
    int i;

    allegro_init();
    set_color_depth(8);

    if (set_gfx_mode(GFX_VGA, 320, 200, 0, 0) != 0) {
        allegro_message("Unable to set graphics mode.\n%s\n", allegro_error);
        allegro_exit();
        return 1;
    }

    backbuf = create_bitmap(SCREEN_W, SCREEN_H);
    if (!backbuf) {
        allegro_message("Failed to allocate back buffer\n");
        set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
        allegro_exit();
        return 1;
    }

    ship_sprite = load_pcx(PCX_SHIP, game_palette);
    if (!ship_sprite) {
        allegro_message("Failed to load %s\n%s\n", PCX_SHIP, allegro_error);
        destroy_bitmap(backbuf);
        set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
        allegro_exit();
        return 1;
    }

    shield_strip = load_pcx(PCX_SHIELD, game_palette);
    if (!shield_strip) {
        allegro_message("Failed to load %s\n%s\n", PCX_SHIELD, allegro_error);
        destroy_bitmap(ship_sprite);
        destroy_bitmap(backbuf);
        set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
        allegro_exit();
        return 1;
    }

    bullet_sprite = load_pcx(PCX_BULLET, game_palette);
    if (!bullet_sprite) {
        allegro_message("Failed to load %s\n%s\n", PCX_BULLET, allegro_error);
        destroy_bitmap(shield_strip);
        destroy_bitmap(ship_sprite);
        destroy_bitmap(backbuf);
        set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
        allegro_exit();
        return 1;
    }

    orb_strip = load_pcx(PCX_ORB, game_palette);
    if (!orb_strip) {
        allegro_message("Failed to load %s\n%s\n", PCX_ORB, allegro_error);
        destroy_bitmap(bullet_sprite);
        destroy_bitmap(shield_strip);
        destroy_bitmap(ship_sprite);
        destroy_bitmap(backbuf);
        set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
        allegro_exit();
        return 1;
    }

    explo_strip = load_pcx(PCX_EXPLO, game_palette);
    if (!explo_strip) {
        allegro_message("Failed to load %s\n%s\n", PCX_EXPLO, allegro_error);
        destroy_bitmap(orb_strip);
        destroy_bitmap(bullet_sprite);
        destroy_bitmap(shield_strip);
        destroy_bitmap(ship_sprite);
        destroy_bitmap(backbuf);
        set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
        allegro_exit();
        return 1;
    }

    ufo_strip = load_pcx(PCX_UFO, game_palette);
    if (!ufo_strip) {
        allegro_message("Failed to load %s\n%s\n", PCX_UFO, allegro_error);
        destroy_bitmap(explo_strip);
        destroy_bitmap(orb_strip);
        destroy_bitmap(bullet_sprite);
        destroy_bitmap(shield_strip);
        destroy_bitmap(ship_sprite);
        destroy_bitmap(backbuf);
        set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
        allegro_exit();
        return 1;
    }
    blast_strip = load_pcx(PCX_UFO_BLAST, game_palette);
    if (!blast_strip) {
        allegro_message("Failed to load %s\n%s\n", PCX_UFO_BLAST, allegro_error);
        destroy_bitmap(ufo_strip);
        destroy_bitmap(explo_strip);
        destroy_bitmap(orb_strip);
        destroy_bitmap(bullet_sprite);
        destroy_bitmap(shield_strip);
        destroy_bitmap(ship_sprite);
        destroy_bitmap(backbuf);
        set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
        allegro_exit();
        return 1;
    }
    shld_strip = load_pcx(PCX_SHLD_ICON, game_palette);
    if (!shld_strip) {
        allegro_message("Failed to load %s\n%s\n", PCX_SHLD_ICON, allegro_error);
        destroy_bitmap(blast_strip);
        destroy_bitmap(ufo_strip);
        destroy_bitmap(explo_strip);
        destroy_bitmap(orb_strip);
        destroy_bitmap(bullet_sprite);
        destroy_bitmap(shield_strip);
        destroy_bitmap(ship_sprite);
        destroy_bitmap(backbuf);
        set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
        allegro_exit();
        return 1;
    }

    set_palette(game_palette);

    bullet_lut = create_bitmap(BULLET_LUT_W, BULLET_SPRITE_PX);
    if (!bullet_lut) {
        allegro_message("Failed to allocate the bullet rotation buffer\n");
        destroy_bitmap(shld_strip);
        destroy_bitmap(blast_strip);
        destroy_bitmap(ufo_strip);
        destroy_bitmap(explo_strip);
        destroy_bitmap(orb_strip);
        destroy_bitmap(bullet_sprite);
        destroy_bitmap(shield_strip);
        destroy_bitmap(ship_sprite);
        destroy_bitmap(backbuf);
        set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
        allegro_exit();
        return 1;
    }
    {
        BITMAP *scratch = create_bitmap(BULLET_SPRITE_PX, BULLET_SPRITE_PX);
        if (!scratch) {
            allegro_message("Failed to allocate the bullet rotation scratch\n");
            destroy_bitmap(bullet_lut);
            destroy_bitmap(shld_strip);
            destroy_bitmap(blast_strip);
            destroy_bitmap(ufo_strip);
            destroy_bitmap(explo_strip);
            destroy_bitmap(orb_strip);
            destroy_bitmap(bullet_sprite);
            destroy_bitmap(shield_strip);
            destroy_bitmap(ship_sprite);
            destroy_bitmap(backbuf);
            set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
            allegro_exit();
            return 1;
        }
        for (i = 0; i < BULLET_ROT_STEPS; i++) {
            clear_to_color(scratch, 0);

            pivot_sprite(scratch, bullet_sprite,
                         BULLET_HALF_PX, BULLET_HALF_PX,
                         BULLET_PIVOT_X, BULLET_PIVOT_Y,
                         itofix(i * (256 / BULLET_ROT_STEPS)));
            blit(scratch, bullet_lut, 0, 0, i * BULLET_SPRITE_PX, 0,
                 BULLET_SPRITE_PX, BULLET_SPRITE_PX);
        }
        destroy_bitmap(scratch);
    }

    ship_lut = create_bitmap(SHIP_LUT_W, SHIP_ROT_CELL);
    if (!ship_lut) {
        allegro_message("Failed to allocate the ship rotation buffer\n");
        destroy_bitmap(bullet_lut);
        destroy_bitmap(shld_strip);
        destroy_bitmap(blast_strip);
        destroy_bitmap(ufo_strip);
        destroy_bitmap(explo_strip);
        destroy_bitmap(orb_strip);
        destroy_bitmap(bullet_sprite);
        destroy_bitmap(shield_strip);
        destroy_bitmap(ship_sprite);
        destroy_bitmap(backbuf);
        set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
        allegro_exit();
        return 1;
    }
    {
        BITMAP *scratch = create_bitmap(SHIP_ROT_CELL, SHIP_ROT_CELL);
        if (!scratch) {
            allegro_message("Failed to allocate the ship rotation scratch\n");
            destroy_bitmap(ship_lut);
            destroy_bitmap(bullet_lut);
            destroy_bitmap(shld_strip);
            destroy_bitmap(blast_strip);
            destroy_bitmap(ufo_strip);
            destroy_bitmap(explo_strip);
            destroy_bitmap(orb_strip);
            destroy_bitmap(bullet_sprite);
            destroy_bitmap(shield_strip);
            destroy_bitmap(ship_sprite);
            destroy_bitmap(backbuf);
            set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
            allegro_exit();
            return 1;
        }
        for (i = 0; i < SHIP_ROT_STEPS; i++) {
            clear_to_color(scratch, 0);

            pivot_sprite(scratch, ship_sprite,
                         SHIP_ROT_PIVOT, SHIP_ROT_PIVOT,
                         SHIP_PIVOT_X, SHIP_PIVOT_Y,
                         itofix(i * (256 / SHIP_ROT_STEPS)));
            blit(scratch, ship_lut, 0, 0, i * SHIP_ROT_CELL, 0,
                 SHIP_ROT_CELL, SHIP_ROT_CELL);
        }
        destroy_bitmap(scratch);
    }

    hud_lives = create_bitmap(HUD_LIVES_W, HUD_GLYPH_PX);
    hud_score = create_bitmap(HUD_SCORE_W, HUD_GLYPH_PX);
    hud_fps   = create_bitmap(HUD_FPS_W,   HUD_GLYPH_PX);
    if (!hud_lives || !hud_score || !hud_fps) {
        allegro_message("Failed to allocate the HUD strips\n");
        destroy_bitmap(hud_lives);
        destroy_bitmap(hud_score);
        destroy_bitmap(hud_fps);
        destroy_bitmap(ship_lut);
        destroy_bitmap(bullet_lut);
        destroy_bitmap(shld_strip);
        destroy_bitmap(blast_strip);
        destroy_bitmap(ufo_strip);
        destroy_bitmap(explo_strip);
        destroy_bitmap(orb_strip);
        destroy_bitmap(bullet_sprite);
        destroy_bitmap(shield_strip);
        destroy_bitmap(ship_sprite);
        destroy_bitmap(backbuf);
        set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
        allegro_exit();
        return 1;
    }

    logo          = load_pcx(PCX_LOGO, NULL);
    title_details = create_bitmap(TITLE_DETAILS_W, HUD_GLYPH_PX);
    title_start   = create_bitmap(TITLE_START_W,   HUD_GLYPH_PX);
    title_last    = create_bitmap(TITLE_SCORE_W,   HUD_GLYPH_PX);
    title_high    = create_bitmap(TITLE_SCORE_W,   HUD_GLYPH_PX);
    gameover_strip = create_bitmap(GAMEOVER_W, HUD_GLYPH_PX);
    if (!logo || !title_details || !title_start || !title_last || !title_high ||
        !gameover_strip) {
        allegro_message("Failed to load the title screen's art: %s\n", allegro_error);
        destroy_bitmap(logo);
        destroy_bitmap(title_details);
        destroy_bitmap(title_start);
        destroy_bitmap(title_last);
        destroy_bitmap(title_high);
        destroy_bitmap(gameover_strip);
        destroy_bitmap(hud_lives);
        destroy_bitmap(hud_score);
        destroy_bitmap(hud_fps);
        destroy_bitmap(ship_lut);
        destroy_bitmap(bullet_lut);
        destroy_bitmap(shld_strip);
        destroy_bitmap(blast_strip);
        destroy_bitmap(ufo_strip);
        destroy_bitmap(explo_strip);
        destroy_bitmap(orb_strip);
        destroy_bitmap(bullet_sprite);
        destroy_bitmap(shield_strip);
        destroy_bitmap(ship_sprite);
        destroy_bitmap(backbuf);
        set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
        allegro_exit();
        return 1;
    }

    bullet_cool_steps = BULLET_COOLDOWN_STEPS;
    bullet_life_steps = BULLET_LIFE_STEPS;

    install_keyboard();

    if (install_timer() != 0) {
        allegro_message("Unable to install timer (no FPS readout).\n%s\n", allegro_error);
    }
    LOCK_VARIABLE(sec_ticks);
    LOCK_FUNCTION(fps_tick);
    install_int(fps_tick, 1000);

    reserve_voices(SFX_VOICES, 0);

    set_mixer_quality(0);
    if (install_sound(DIGI_AUTODETECT, MIDI_AUTODETECT, NULL) != 0) {
        allegro_message("No digital sound: %s\n", allegro_error);
    } else {

        set_volume(SFX_VOLUME_MASTER, -1);

        sfx_thrust  = load_sample(SFX_FILE_THRUST);
        sfx_pew     = load_sample(SFX_FILE_PEW);
        sfx_rockbrk = load_sample(SFX_FILE_ROCKBRK);
        sfx_ding    = load_sample(SFX_FILE_DING);
        sfx_explo   = load_sample(SFX_FILE_EXPLO);
        sfx_life    = load_sample(SFX_FILE_LIFE);
        if (!sfx_thrust)  allegro_message("Sound file missing: %s\n", SFX_FILE_THRUST);
        if (!sfx_pew)     allegro_message("Sound file missing: %s\n", SFX_FILE_PEW);
        if (!sfx_rockbrk) allegro_message("Sound file missing: %s\n", SFX_FILE_ROCKBRK);
        if (!sfx_ding)    allegro_message("Sound file missing: %s\n", SFX_FILE_DING);
        if (!sfx_explo)   allegro_message("Sound file missing: %s\n", SFX_FILE_EXPLO);
        if (!sfx_life)    allegro_message("Sound file missing: %s\n", SFX_FILE_LIFE);
    }

    srand((unsigned)time(NULL));

    build_nozzle_lut();

    start_run();
    while (running) {
        if (!run_title_screen())
            break;

        start_run();

        while (running && !game_title) {
            frame_count++;

            if (key[KEY_ESC]) {
                game_title = 1;
                esc_key_prev = 1;
            }

            if (game_over && ++game_over_frames >= GAME_OVER_FRAMES)
                game_title = 1;

            update_bullet_clocks();

            if (ship.dying) update_explosion();
            else update_ship();
            if (ufo.live) update_ufo();
            update_ufo_blasts();
            move_asteroids();
            collide_asteroids();
            collide_ship_shield();
            update_bullets();
            collide_bullets();
            update_orbs();

            collide_orbs();

            while (score >= next_extra_life) {
                next_extra_life += EXTRA_LIFE_SCORE;
                award_extra_life();

            }

            if (asteroid_count == 0 && !ufo.live) {
                if (ufo_credit >= UFO_SPAWN_SCORE)
                    spawn_ufo();
                else
                    new_wave();
            }

            clear_bitmap(backbuf);
            update_starfield();
            update_asteroids();
            draw_asteroids();
            update_exhaust();
            draw_bullets();

            draw_ufo();

            draw_ship();
            draw_orbs();

            update_fx();

            draw_hud();
            if (game_over)
                draw_game_over();

            vsync();

            blit(backbuf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);

            fps_frames++;
            {
                int dt = sec_ticks - fps_last_sec;
                if (dt >= 1) {
                    fps = fps_frames / dt;
                    fps_frames = 0;
                    fps_last_sec = sec_ticks;
                    update_fps_timing();
                }
            }
        }

        last_score = score;
        if (score > high_score)
            high_score = score;

    }

    destroy_bitmap(ship_sprite);

    destroy_bitmap(bullet_lut);
    destroy_bitmap(bullet_sprite);

    destroy_bitmap(ship_lut);
    destroy_bitmap(shield_strip);
    destroy_bitmap(orb_strip);
    destroy_bitmap(explo_strip);
    destroy_bitmap(shld_strip);

    destroy_bitmap(blast_strip);
    destroy_bitmap(ufo_strip);

    destroy_bitmap(hud_lives);
    destroy_bitmap(hud_score);
    destroy_bitmap(hud_fps);

    destroy_bitmap(logo);
    destroy_bitmap(title_details);
    destroy_bitmap(title_start);
    destroy_bitmap(title_last);
    destroy_bitmap(title_high);
    destroy_bitmap(gameover_strip);
    destroy_bitmap(backbuf);

    if (sfx_thrust) destroy_sample(sfx_thrust);
    if (sfx_pew)    destroy_sample(sfx_pew);
    if (sfx_rockbrk) destroy_sample(sfx_rockbrk);
    if (sfx_ding)    destroy_sample(sfx_ding);
    if (sfx_explo)   destroy_sample(sfx_explo);
    if (sfx_life)    destroy_sample(sfx_life);
    set_gfx_mode(GFX_TEXT, 80, 25, 0, 0);
    allegro_exit();
    return 0;
}

END_OF_MAIN()
