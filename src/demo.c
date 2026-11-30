/*
 * Flippywood - src/demo.c
 * Utilise par : Afterglow
 *
 * Ecrans de veille facon demoscene.
 * OK relance l'animation ; Haut / Bas regle la vitesse ou l'intensite.
 * Les effets "pleins" (feu, tunnel, plasma) sont calcules pixel par pixel
 * puis tramés en 1 bit pour simuler des niveaux de gris.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

#include <math.h>

#define DEMO_PI 3.14159265f

/* =====================================================================
 * Logo qui rebondit
 * Il change de style a chaque rebond ; un coin parfait declenche la fete.
 * ===================================================================== */

#define LOGO_TEXT  "FLIPVERSE"
#define LOGO_W     59 // 53 px de texte (9 lettres de 6 px, moins 1) + marges
#define LOGO_H     13
#define LOGO_MAX_X (HH_W - LOGO_W)
#define LOGO_MAX_Y (HH_H - LOGO_H)
#define PARTY_TICKS 40

static void bounce_step(App* app, bool silent) {
    BounceState* b = &app->s.demo.u.bounce;
    bool hit_x = false, hit_y = false;

    b->x += b->dx;
    b->y += b->dy;
    if(b->x <= 0 || b->x >= LOGO_MAX_X) {
        b->dx = -b->dx;
        hit_x = true;
    }
    if(b->y <= 0 || b->y >= LOGO_MAX_Y) {
        b->dy = -b->dy;
        hit_y = true;
    }
    if(hit_x || hit_y) b->style = (b->style + 1) % 3;
    if(hit_x && hit_y && !silent) {
        b->corners++;
        b->party = PARTY_TICKS;
        hh_beep(app, 1568.0f, 400);
        hh_led(app, HhLedGreen);
    }
}

static void bounce_enter(App* app) {
    BounceState* b = &app->s.demo.u.bounce;
    // Depart d'un coin, puis on avance en silence : les coins parfaits restent possibles
    b->dx = 1;
    b->dy = 1;
    uint16_t skip = rand() % 1000;
    for(uint16_t i = 0; i < skip; i++) bounce_step(app, true);
}

static void bounce_tick(App* app) {
    BounceState* b = &app->s.demo.u.bounce;
    if(b->party) {
        if(--b->party == 0) hh_led(app, HhLedOff);
    }
    bounce_step(app, false);
}

static void bounce_draw(Canvas* canvas, App* app) {
    BounceState* b = &app->s.demo.u.bounce;
    bool flash = b->party && (b->party / 4) % 2;

    hh_fg(canvas, app);
    if(flash) {
        canvas_draw_box(canvas, 0, 0, HH_W, HH_H);
        hh_bg(canvas, app);
    }

    switch(b->style) {
    case 0: // plein
        canvas_draw_rbox(canvas, b->x, b->y, LOGO_W, LOGO_H, 3);
        if(flash) {
            hh_fg(canvas, app);
        } else {
            hh_bg(canvas, app);
        }
        hh_big_text(canvas, b->x + 3, b->y + 3, LOGO_TEXT, 1);
        break;
    case 1: // cadre
        canvas_draw_rframe(canvas, b->x, b->y, LOGO_W, LOGO_H, 3);
        hh_big_text(canvas, b->x + 3, b->y + 3, LOGO_TEXT, 1);
        break;
    default: // souligne
        canvas_draw_line(canvas, b->x + 2, b->y, b->x + LOGO_W - 3, b->y);
        canvas_draw_line(canvas, b->x + 2, b->y + LOGO_H - 1, b->x + LOGO_W - 3, b->y + LOGO_H - 1);
        hh_big_text(canvas, b->x + 3, b->y + 3, LOGO_TEXT, 1);
        break;
    }

    if(b->party) {
        char count[12];
        if(flash) {
            hh_bg(canvas, app);
        } else {
            hh_fg(canvas, app);
        }
        // Le texte va dans la moitie d'ecran opposee au logo
        int32_t y = b->y < LOGO_MAX_Y / 2 ? 40 : 10;
        hh_big_center(canvas, y, "CORNER!", 2);
        snprintf(count, sizeof(count), "x%u", (unsigned)b->corners);
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str_aligned(canvas, 126, y + 22, AlignRight, AlignBottom, count);
    }
}

/* =====================================================================
 * Jeu de la vie (Conway) sur un tore de 64 x 32 cellules
 * OK : nouvelle population ; Haut : lacher un planeur
 * ===================================================================== */

#define LIFE_STALE_MAX 60
#define LIFE_GEN_MAX   1500

static bool life_get(const LifeState* l, uint8_t grid, int32_t x, int32_t y) {
    x = (x + LIFE_W) % LIFE_W;
    y = (y + LIFE_H) % LIFE_H;
    return l->cells[grid][y][x >> 3] & (1 << (x & 7));
}

static void life_put(LifeState* l, uint8_t grid, int32_t x, int32_t y, bool on) {
    x = (x + LIFE_W) % LIFE_W;
    y = (y + LIFE_H) % LIFE_H;
    if(on) {
        l->cells[grid][y][x >> 3] |= (uint8_t)(1 << (x & 7));
    } else {
        l->cells[grid][y][x >> 3] &= (uint8_t)~(1 << (x & 7));
    }
}

static void life_seed(App* app) {
    LifeState* l = &app->s.demo.u.life;
    memset(l, 0, sizeof(LifeState));
    for(int32_t y = 0; y < LIFE_H; y++) {
        for(int32_t x = 0; x < LIFE_W; x++) {
            if(rand() % 100 < 32) life_put(l, 0, x, y, true);
        }
    }
}

static void life_glider(App* app) {
    LifeState* l = &app->s.demo.u.life;
    static const int8_t shape[5][2] = {{1, 0}, {2, 1}, {0, 2}, {1, 2}, {2, 2}};
    int32_t x = rand() % LIFE_W;
    int32_t y = rand() % LIFE_H;
    for(uint8_t i = 0; i < 5; i++) life_put(l, l->cur, x + shape[i][0], y + shape[i][1], true);
    l->stale = 0;
}

static uint32_t life_hash(const LifeState* l, uint8_t grid) {
    uint32_t hash = 2166136261u; // FNV-1a
    const uint8_t* p = &l->cells[grid][0][0];
    for(size_t i = 0; i < sizeof(l->cells[0]); i++) {
        hash = (hash ^ p[i]) * 16777619u;
    }
    return hash;
}

static void life_step(App* app) {
    LifeState* l = &app->s.demo.u.life;
    uint8_t next = l->cur ^ 1;
    uint32_t population = 0;

    for(int32_t y = 0; y < LIFE_H; y++) {
        for(int32_t x = 0; x < LIFE_W; x++) {
            uint8_t n = 0;
            for(int32_t dy = -1; dy <= 1; dy++) {
                for(int32_t dx = -1; dx <= 1; dx++) {
                    if((dx || dy) && life_get(l, l->cur, x + dx, y + dy)) n++;
                }
            }
            bool alive = life_get(l, l->cur, x, y);
            bool born = (n == 3) || (alive && n == 2);
            life_put(l, next, x, y, born);
            population += born;
        }
    }
    l->cur = next;
    l->gen++;

    // Population figee ou qui oscille sur place : on detecte les etats deja vus
    uint32_t hash = life_hash(l, next);
    bool seen = false;
    for(uint8_t i = 0; i < 4; i++) seen |= (l->hashes[i] == hash);
    memmove(&l->hashes[1], &l->hashes[0], 3 * sizeof(uint32_t));
    l->hashes[0] = hash;
    l->stale = seen ? l->stale + 1 : 0;

    if(population == 0 || l->stale > LIFE_STALE_MAX || l->gen > LIFE_GEN_MAX) life_seed(app);
}

static void life_draw(Canvas* canvas, App* app) {
    DemoState* d = &app->s.demo;
    LifeState* l = &d->u.life;
    fb_clear(d->fb);
    for(int32_t y = 0; y < LIFE_H; y++) {
        for(int32_t x = 0; x < LIFE_W; x++) {
            if(!life_get(l, l->cur, x, y)) continue;
            fb_set(d->fb, x * 2, y * 2);
            fb_set(d->fb, x * 2 + 1, y * 2);
            fb_set(d->fb, x * 2, y * 2 + 1);
            fb_set(d->fb, x * 2 + 1, y * 2 + 1);
        }
    }
    fb_draw(canvas, app, d->fb);
}

/* =====================================================================
 * Feu
 * Haut / Bas : hauteur des flammes
 * ===================================================================== */

static void fire_tick(App* app) {
    DemoState* d = &app->s.demo;
    uint8_t(*heat)[FIRE_W] = d->u.heat;
    uint32_t t = app->ticks;
    // Refroidissement par ligne : plus il est faible, plus les flammes montent
    static const uint8_t cooling[5] = {0, 11, 9, 7, 5};

    // Le foyer : deux lignes cachees sous l'ecran. Des points chauds qui se deplacent
    // lentement (somme de sinus + un peu de hasard) donnent des langues de feu.
    for(int32_t x = 0; x < FIRE_W; x++) {
        int32_t noise = hh_sin((uint8_t)(x * 14 + t * 13)) + hh_sin((uint8_t)(x * 5 - t * 7)) +
                        hh_sin((uint8_t)(x * 29 + t * 2)) + rand() % 153 - 76;
        heat[FIRE_H - 1][x] = noise > 25 ? 255 : 0;
        if(rand() % 10 < 7) heat[FIRE_H - 2][x] = heat[FIRE_H - 1][x];
    }

    // Chaque case prend la moyenne de celles du dessous, moins un peu de chaleur.
    // On avance de haut en bas : les lignes lues ne sont pas encore modifiees.
    for(int32_t y = 0; y < FIRE_H - 2; y++) {
        for(int32_t x = 0; x < FIRE_W; x++) {
            int32_t left = x > 0 ? x - 1 : x;
            int32_t right = x < FIRE_W - 1 ? x + 1 : x;
            int32_t sum = heat[y + 1][left] + heat[y + 1][x] + heat[y + 1][right] + heat[y + 2][x];
            int32_t value = sum / 4 - cooling[d->level] + rand() % 4;
            heat[y][x] = value < 0 ? 0 : (uint8_t)value;
        }
    }
}

static void fire_draw(Canvas* canvas, App* app) {
    DemoState* d = &app->s.demo;
    fb_clear(d->fb);
    for(int32_t y = 0; y < HH_H; y++) {
        for(int32_t x = 0; x < HH_W; x++) {
            if(d->u.heat[y >> 1][x >> 1] > hh_bayer(x, y)) fb_set(d->fb, x, y);
        }
    }
    fb_draw(canvas, app, d->fb);
}

/* =====================================================================
 * Tunnel
 * Haut / Bas : vitesse
 * ===================================================================== */

static void tunnel_enter(App* app) {
    DemoState* d = &app->s.demo;
    for(int32_t y = 0; y < HH_H / 2; y++) {
        for(int32_t x = 0; x < HH_W / 2; x++) {
            float dx = (float)x - 31.5f;
            float dy = (float)y - 15.5f;
            float r = sqrtf(dx * dx + dy * dy);
            float depth = 420.0f / r;
            d->u.tunnel.angle[y][x] = (uint8_t)((int32_t)(atan2f(dy, dx) * 128.0f / DEMO_PI) & 0xFF);
            d->u.tunnel.depth[y][x] = depth > 255.0f ? 255 : (uint8_t)depth;
        }
    }
}

static void tunnel_draw(Canvas* canvas, App* app) {
    DemoState* d = &app->s.demo;
    uint32_t t = app->ticks * d->level;
    fb_clear(d->fb);
    for(int32_t y = 0; y < HH_H; y++) {
        for(int32_t x = 0; x < HH_W; x++) {
            uint8_t angle = d->u.tunnel.angle[y >> 1][x >> 1];
            uint8_t depth = d->u.tunnel.depth[y >> 1][x >> 1];
            uint8_t u = (uint8_t)(angle + t / 2); // rotation
            uint8_t v = (uint8_t)(depth + t * 2); // on avance
            uint8_t light = 255 - depth; // le fond du tunnel est sombre
            uint8_t value = ((u >> 4) ^ (v >> 5)) & 1 ? light : 0;
            if(value > hh_bayer(x, y)) fb_set(d->fb, x, y);
        }
    }
    fb_draw(canvas, app, d->fb);
}

/* =====================================================================
 * Plasma
 * Haut / Bas : vitesse
 * ===================================================================== */

static void plasma_enter(App* app) {
    DemoState* d = &app->s.demo;
    for(int32_t y = 0; y < HH_H / 2; y++) {
        for(int32_t x = 0; x < HH_W / 2; x++) {
            float dx = (float)x - 31.5f;
            float dy = (float)y - 15.5f;
            d->u.radius[y][x] = (uint8_t)((int32_t)(sqrtf(dx * dx + dy * dy) * 9.0f) & 0xFF);
        }
    }
}

static void plasma_draw(Canvas* canvas, App* app) {
    DemoState* d = &app->s.demo;
    uint32_t t = app->ticks * d->level;
    int16_t col[HH_W];
    fb_clear(d->fb);

    for(int32_t x = 0; x < HH_W; x++) col[x] = hh_sin((uint8_t)(x * 4 + t * 3));
    for(int32_t y = 0; y < HH_H; y++) {
        int16_t row = hh_sin((uint8_t)(y * 8 - t * 2));
        for(int32_t x = 0; x < HH_W; x++) {
            int32_t v = col[x] + row + hh_sin((uint8_t)((x + y) * 3 + t)) +
                        hh_sin((uint8_t)(d->u.radius[y >> 1][x >> 1] - t * 4));
            // Cycle de palette : les bandes defilent et gardent tout le contraste
            int32_t value = 128 + hh_sin((uint8_t)((v >> 2) + t * 2));
            if(value > hh_bayer(x, y)) fb_set(d->fb, x, y);
        }
    }
    fb_draw(canvas, app, d->fb);
}

/* =====================================================================
 * Courbes de Lissajous facon oscilloscope
 * La figure tourne lentement et change toutes les 15 secondes.
 * ===================================================================== */

static const uint8_t lissajous_shapes[][2] = {
    {1, 2}, {3, 2}, {3, 4}, {5, 4}, {2, 3}, {5, 6}, {1, 3}, {4, 5},
};

static void lissajous_tick(App* app) {
    LissajousState* l = &app->s.demo.u.lissajous;
    l->phase++;
    if(app->ticks % 300 == 0) l->shape = (l->shape + 1) % COUNT_OF(lissajous_shapes);
}

static void lissajous_draw(Canvas* canvas, App* app) {
    LissajousState* l = &app->s.demo.u.lissajous;
    uint8_t a = lissajous_shapes[l->shape][0];
    uint8_t b = lissajous_shapes[l->shape][1];
    char ratio[8];

    hh_fg(canvas, app);

    // Graticule pointille de l'oscilloscope
    for(int32_t x = 0; x < HH_W; x += 4) {
        for(int32_t y = 0; y < HH_H; y += 16) canvas_draw_dot(canvas, x, y);
        canvas_draw_dot(canvas, x, HH_H - 1);
    }
    for(int32_t y = 0; y < HH_H; y += 4) {
        for(int32_t x = 0; x < HH_W; x += 16) canvas_draw_dot(canvas, x, y);
        canvas_draw_dot(canvas, HH_W - 1, y);
    }

    int32_t px = 0, py = 0;
    for(int32_t i = 0; i <= 256; i++) {
        int32_t x = 64 + hh_sin((uint8_t)(a * i + l->phase)) * 60 / 127;
        int32_t y = 32 + hh_sin((uint8_t)(b * i)) * 29 / 127;
        if(i) canvas_draw_line(canvas, px, py, x, y);
        px = x;
        py = y;
    }

    snprintf(ratio, sizeof(ratio), "%u:%u", (unsigned)a, (unsigned)b);
    canvas_set_font(canvas, FontBatteryPercent);
    hh_bg(canvas, app);
    canvas_draw_box(canvas, 106, 56, 21, 7);
    hh_fg(canvas, app);
    canvas_draw_str_aligned(canvas, 126, 63, AlignRight, AlignBottom, ratio);
}

/* =====================================================================
 * Aiguillage
 * ===================================================================== */

void demo_enter(App* app) {
    app->s.demo.level = 2;
    switch(app->mode) {
    case ModeBounce:
        bounce_enter(app);
        break;
    case ModeLife:
        life_seed(app);
        break;
    case ModeTunnel:
        tunnel_enter(app);
        break;
    case ModePlasma:
        plasma_enter(app);
        break;
    default:
        break;
    }
}

void demo_tick(App* app) {
    switch(app->mode) {
    case ModeBounce:
        bounce_tick(app);
        break;
    case ModeLife:
        if(app->ticks % 2 == 0) life_step(app);
        break;
    case ModeFire:
        fire_tick(app);
        break;
    case ModeLissajous:
        lissajous_tick(app);
        break;
    default:
        break;
    }
}

void demo_draw(Canvas* canvas, App* app) {
    switch(app->mode) {
    case ModeBounce:
        bounce_draw(canvas, app);
        break;
    case ModeLife:
        life_draw(canvas, app);
        break;
    case ModeFire:
        fire_draw(canvas, app);
        break;
    case ModeTunnel:
        tunnel_draw(canvas, app);
        break;
    case ModePlasma:
        plasma_draw(canvas, app);
        break;
    case ModeLissajous:
        lissajous_draw(canvas, app);
        break;
    default:
        break;
    }
}

void demo_input(App* app, InputKey key, InputType type) {
    DemoState* d = &app->s.demo;
    if(type != InputTypeShort && type != InputTypeRepeat) return;

    if(key == InputKeyOk && type == InputTypeShort) {
        Mode mode = app->mode;
        uint8_t level = d->level;
        hh_led(app, HhLedOff);
        memset(&app->s, 0, sizeof(app->s));
        app->ticks = 0;
        app->mode = mode;
        demo_enter(app);
        d->level = level;
    } else if(app->mode == ModeLife && key == InputKeyUp) {
        life_glider(app);
    } else if(key == InputKeyUp && d->level < 4) {
        d->level++;
    } else if(key == InputKeyDown && d->level > 1) {
        d->level--;
    }
}
