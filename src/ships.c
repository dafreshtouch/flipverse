/*
 * Flippywood - src/ships.c
 * Utilise par : FW Screensavers
 *
 * Ecrans de veille spatiaux (designs originaux) :
 * - Rocket launch : compte a rebours, decollage, separation des etages, mise en orbite ;
 * - Hyperspace : croisiere, saut, tunnel, sortie pres d'une planete ;
 * - Starship : vaisseau 3D a facettes ombrees (tramage), a tourner avec les fleches ;
 * - Docking : approche d'un port d'amarrage de station, avec la telemetrie.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>
#include <stdlib.h>

#define DEGF (3.14159265f / 180.0f)

static int32_t rnd(int32_t n) {
    return n > 0 ? rand() % n : 0;
}

/* ---------- Outils de dessin ---------- */

// Point a l'ecran, en couleur de premier plan (on) ou de fond (off)
static void put(Canvas* canvas, App* app, int32_t x, int32_t y, bool on) {
    if(x < 0 || x >= HH_W || y < 0 || y >= HH_H) return;
    if(on) {
        hh_fg(canvas, app);
    } else {
        hh_bg(canvas, app);
    }
    canvas_draw_dot(canvas, x, y);
}

// Ligne rognee a l'ecran (les coordonnees peuvent etre tres grandes)
static void line(Canvas* canvas, int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    for(int32_t i = 0; i < 4; i++) {
        // Rognage simple de Cohen-Sutherland
        int32_t c0 = (x0 < 0) | (x0 >= HH_W) << 1 | (y0 < 0) << 2 | (y0 >= HH_H) << 3;
        int32_t c1 = (x1 < 0) | (x1 >= HH_W) << 1 | (y1 < 0) << 2 | (y1 >= HH_H) << 3;
        if(!(c0 | c1)) {
            canvas_draw_line(canvas, x0, y0, x1, y1);
            return;
        }
        if(c0 & c1) return;
        int32_t c = c0 ? c0 : c1;
        int64_t x = 0, y = 0;
        int64_t dx = x1 - x0, dy = y1 - y0;
        if(c & 8) {
            y = HH_H - 1;
            x = x0 + dx * (y - y0) / (dy ? dy : 1);
        } else if(c & 4) {
            y = 0;
            x = x0 + dx * (y - y0) / (dy ? dy : 1);
        } else if(c & 2) {
            x = HH_W - 1;
            y = y0 + dy * (x - x0) / (dx ? dx : 1);
        } else {
            x = 0;
            y = y0 + dy * (x - x0) / (dx ? dx : 1);
        }
        if(c == c0) {
            x0 = (int32_t)x;
            y0 = (int32_t)y;
        } else {
            x1 = (int32_t)x;
            y1 = (int32_t)y;
        }
    }
}

// Cercle (contour), rogne point par point : fonctionne aussi pour de tres grands rayons
static void ring(Canvas* canvas, int32_t cx, int32_t cy, int32_t r, uint8_t step) {
    if(r <= 0) return;
    int32_t n = r * 6 / (step ? step : 1);
    if(n < 16) n = 16;
    if(n > 720) n = 720;
    for(int32_t i = 0; i < n; i++) {
        float a = i * 6.2831853f / n;
        int32_t x = cx + (int32_t)(r * cosf(a)), y = cy + (int32_t)(r * sinf(a));
        if(x >= 0 && x < HH_W && y >= 0 && y < HH_H) canvas_draw_dot(canvas, x, y);
    }
}

// Polygone convexe rempli ; level : 255 = plein, 0 = couleur de fond, entre les deux = trame
static void fill_poly(Canvas* canvas, App* app, const float* xs, const float* ys, int32_t n, uint8_t level) {
    float ymin = 1e9f, ymax = -1e9f;
    for(int32_t i = 0; i < n; i++) {
        if(ys[i] < ymin) ymin = ys[i];
        if(ys[i] > ymax) ymax = ys[i];
    }
    int32_t y0 = (int32_t)ceilf(ymin - 0.5f), y1 = (int32_t)floorf(ymax - 0.5f);
    if(y0 < 0) y0 = 0;
    if(y1 > HH_H - 1) y1 = HH_H - 1;
    for(int32_t y = y0; y <= y1; y++) {
        float yc = y + 0.5f, xa = 1e9f, xb = -1e9f;
        for(int32_t i = 0; i < n; i++) {
            float ax = xs[i], ay = ys[i], bx = xs[(i + 1) % n], by = ys[(i + 1) % n];
            if((ay <= yc && by > yc) || (by <= yc && ay > yc)) {
                float x = ax + (yc - ay) * (bx - ax) / (by - ay);
                if(x < xa) xa = x;
                if(x > xb) xb = x;
            }
        }
        int32_t x0 = (int32_t)ceilf(xa - 0.5f), x1 = (int32_t)floorf(xb - 0.5f);
        if(x0 < 0) x0 = 0;
        if(x1 > HH_W - 1) x1 = HH_W - 1;
        for(int32_t x = x0; x <= x1; x++) put(canvas, app, x, y, level == 255 ? true : level == 0 ? false : hh_bayer(x, y) < level);
    }
    hh_fg(canvas, app);
}

// Disque tramé (fumee, planete...)
static void dither_disc(Canvas* canvas, App* app, int32_t cx, int32_t cy, int32_t r, uint8_t level) {
    for(int32_t dy = -r; dy <= r; dy++) {
        for(int32_t dx = -r; dx <= r; dx++) {
            if(dx * dx + dy * dy > r * r) continue;
            int32_t x = cx + dx, y = cy + dy;
            if(x < 0 || x >= HH_W || y < 0 || y >= HH_H) continue;
            if(hh_bayer(x, y) < level) canvas_draw_dot(canvas, x, y);
        }
    }
    (void)app;
}

static void banner(Canvas* canvas, App* app, int32_t y, const char* text) {
    canvas_set_font(canvas, FontSecondary);
    int32_t w = canvas_string_width(canvas, text) + 6;
    hh_fg(canvas, app);
    canvas_draw_box(canvas, 64 - w / 2, y, w, 11);
    hh_bg(canvas, app);
    canvas_draw_str_aligned(canvas, 64, y + 9, AlignCenter, AlignBottom, text);
    hh_fg(canvas, app);
}

/* ======================================================================
 * Rocket launch
 * ====================================================================== */

#define GROUND_Y 58
#define LAUNCH_SPEEDUP 18 // une seconde reelle = 18 s de vol a la telemetrie

typedef struct {
    float x, y; // centre de la fusee, monde (pixels, y vers le haut)
    float vx, vy;
    float tilt; // radians, depuis la verticale
    float cam_x, cam_y;
} Flight;

static Flight flight;

static void launch_reset(App* app) {
    ShipsState* s = &app->s.ships;
    memset(s, 0, sizeof(*s));
    memset(&flight, 0, sizeof(flight));
    flight.x = 64;
    flight.y = 19;
    for(int32_t i = 0; i < FX_STARS; i++) {
        s->sx[i] = (int16_t)rnd(HH_W * 4);
        s->sy[i] = (int16_t)rnd(HH_H);
    }
}

static void smoke(ShipsState* s, float x, float y, float vx, float vy, uint8_t life) {
    for(int32_t i = 0; i < FX_PARTICLES; i++) {
        Particle* p = &s->p[i];
        if(p->life) continue;
        p->x = (int16_t)(x * 16);
        p->y = (int16_t)(y * 16);
        p->vx = (int16_t)(vx * 16);
        p->vy = (int16_t)(vy * 16);
        p->life = life;
        p->kind = life; // duree initiale
        return;
    }
}

static int32_t launch_met(const ShipsState* s) {
    // Temps de vol affiche (s), une fois le decollage passe
    return s->phase >= 2 ? (int32_t)(s->t * LAUNCH_SPEEDUP / 20) : 0;
}

static void launch_tick(App* app) {
    ShipsState* s = &app->s.ships;
    s->t++;
    if(s->phase == 0) {
        // Compte a rebours : 10 s, un bip par seconde
        if(s->t % 20 == 0 && app->sound) hh_beep(app, s->t >= 180 ? 1760.0f : 880.0f, 60);
        if(s->t >= 200) {
            s->phase = 1;
            s->t = 0;
        }
    } else if(s->phase == 1) {
        // Allumage : la fumee jaillit du pas de tir
        for(int32_t k = 0; k < 3; k++) {
            float side = rnd(2) ? 1.0f : -1.0f;
            smoke(s, 64 + side * 3, 2, side * (0.8f + rnd(10) / 10.0f), 0.1f + rnd(5) / 20.0f, (uint8_t)(30 + rnd(30)));
        }
        if(s->t >= 30) {
            s->phase = 2;
            s->t = 0;
        }
    } else if(s->phase == 2) {
        int32_t met = launch_met(s);
        float accel = met < 150 ? 0.012f : 0.006f;
        float speed = sqrtf(flight.vx * flight.vx + flight.vy * flight.vy) + accel;
        if(speed > 4.0f) speed = 4.0f;
        // Basculement progressif (gravity turn)
        float target = met < 20 ? 0 : (met - 20) * 0.14f * DEGF;
        if(target > 62.0f * DEGF) target = 62.0f * DEGF;
        flight.tilt = target;
        flight.vx = speed * sinf(flight.tilt);
        flight.vy = speed * cosf(flight.tilt);
        flight.x += flight.vx;
        flight.y += flight.vy;
        // Camera : suit la fusee quand elle quitte le bas de l'ecran
        if(flight.y - flight.cam_y > 34) flight.cam_y = flight.y - 34;
        flight.cam_x = flight.x - 64;
        // Fumee tant qu'on est dans l'atmosphere
        if(met < 160 && s->t % 2 == 0) {
            float nx = flight.x - 15 * sinf(flight.tilt), ny = flight.y - 15 * cosf(flight.tilt);
            smoke(s, nx + rnd(3) - 1, ny, -flight.vx * 0.2f + (rnd(9) - 4) / 20.0f, -flight.vy * 0.2f, (uint8_t)(40 + rnd(30)));
        }
        if(met >= 560 && s->value == 0) s->value = (int32_t)s->t; // orbite atteinte
        if(s->value && s->t > (uint32_t)s->value + 100) launch_reset(app);
    }
    // Particules
    for(int32_t i = 0; i < FX_PARTICLES; i++) {
        Particle* p = &s->p[i];
        if(!p->life) continue;
        p->life--;
        p->x += p->vx;
        p->y += p->vy;
        p->vx = (int16_t)(p->vx * 15 / 16);
        p->vy = (int16_t)(p->vy * 15 / 16 + 1); // la fumee monte un peu
    }
}

// Transforme un point de la fusee (repere local, y vers le haut) en coordonnees ecran
static void rocket_pt(float lx, float ly, float* sx, float* sy) {
    float c = cosf(flight.tilt), s = sinf(flight.tilt);
    float wx = flight.x + lx * c + ly * s, wy = flight.y - lx * s + ly * c;
    *sx = wx - flight.cam_x;
    *sy = GROUND_Y - (wy - flight.cam_y);
}

static void rocket_poly(Canvas* canvas, App* app, const float* pts, int32_t n, uint8_t level, float dx, float dy) {
    float xs[8], ys[8];
    for(int32_t i = 0; i < n; i++) {
        rocket_pt(pts[i * 2] + dx, pts[i * 2 + 1] + dy, &xs[i], &ys[i]);
    }
    fill_poly(canvas, app, xs, ys, n, level);
}

static void launch_draw(Canvas* canvas, App* app) {
    ShipsState* s = &app->s.ships;
    char buf[32];
    int32_t met = launch_met(s);
    int32_t alt_km = met * met * 6 / 10000; // ~200 km a la fin
    int32_t shake = s->phase == 1 || (s->phase == 2 && met < 30) ? rnd(3) - 1 : 0;

    // Etoiles quand le ciel s'assombrit
    int32_t stars = alt_km < 20 ? 0 : alt_km > 80 ? FX_STARS : (alt_km - 20) * FX_STARS / 60;
    hh_fg(canvas, app);
    for(int32_t i = 0; i < stars; i++) {
        int32_t x = ((s->sx[i] - (int32_t)(flight.cam_x * 0.05f)) % HH_W + HH_W) % HH_W;
        int32_t y = ((s->sy[i] + (int32_t)(flight.cam_y * 0.05f)) % HH_H + HH_H) % HH_H;
        canvas_draw_dot(canvas, x, y);
    }

    // Sol, pas de tir et tour (ils defilent vers le bas pendant l'ascension)
    int32_t gy = GROUND_Y + (int32_t)flight.cam_y + shake;
    int32_t gx = -(int32_t)flight.cam_x;
    if(gy < HH_H) {
        canvas_draw_line(canvas, 0, gy, HH_W - 1, gy);
        for(int32_t y = gy + 1; y < HH_H; y++) {
            for(int32_t x = 0; x < HH_W; x++) {
                if(hh_bayer(x, y) < 40) canvas_draw_dot(canvas, x, y);
            }
        }
        // Tour de lancement en treillis
        int32_t tx = gx + 49;
        for(int32_t y = gy - 36; y < gy; y += 4) {
            line(canvas, tx, y, tx + 5, y + 4);
            line(canvas, tx + 5, y, tx, y + 4);
        }
        line(canvas, tx, gy - 36, tx, gy);
        line(canvas, tx + 5, gy - 36, tx + 5, gy);
        // Bras d'acces : ils pivotent a l'allumage
        if(s->phase == 0) {
            line(canvas, tx + 5, gy - 34, tx + 10, gy - 34);
            line(canvas, tx + 5, gy - 20, tx + 10, gy - 20);
        } else {
            line(canvas, tx + 5, gy - 34, tx + 8, gy - 38);
            line(canvas, tx + 5, gy - 20, tx + 8, gy - 24);
        }
        canvas_draw_box(canvas, gx + 57, gy - 2, 14, 2); // table de lancement
    }

    // Fumee
    for(int32_t i = 0; i < FX_PARTICLES; i++) {
        Particle* p = &s->p[i];
        if(!p->life) continue;
        int32_t age = p->kind - p->life;
        int32_t r = 1 + age * 4 / (p->kind ? p->kind : 1);
        uint8_t level = (uint8_t)(40 + 150 * p->life / (p->kind ? p->kind : 1));
        int32_t x = p->x / 16 - (int32_t)flight.cam_x, y = GROUND_Y - (p->y / 16 - (int32_t)flight.cam_y) + shake;
        dither_disc(canvas, app, x, y, r, level);
    }

    // Fusee : corps central, coiffe, ailerons, propulseurs d'appoint
    static const float body_low[] = {-3, -14, 3, -14, 3, -1, -3, -1};
    static const float body_high[] = {-3, -1, 3, -1, 3, 12, -3, 12};
    static const float nose[] = {-3, 12, 3, 12, 0, 19};
    static const float fin_l[] = {-3, -14, -3, -8, -6, -16};
    static const float fin_r[] = {3, -14, 6, -16, 3, -8};
    static const float booster[] = {-1.5f, -14, 1.5f, -14, 1.5f, 4, 0, 8, -1.5f, 4};
    bool boosters = met < 140;
    bool first_stage = met < 180;
    float dy = shake;

    // Flammes (qui scintillent)
    if(s->phase >= 1 && met < 540) {
        float len = (first_stage ? 7 : 4) + rnd(5) + (s->phase == 1 ? -3 : 0);
        float base = first_stage ? -14 : -1;
        float flame[] = {-2, base, 2, base, 0, base - len};
        rocket_poly(canvas, app, flame, 3, 160, 0, dy);
        if(boosters && s->phase == 2) {
            float bl = 5 + rnd(4);
            float bf[] = {-1.5f, -14, 1.5f, -14, 0, -14 - bl};
            rocket_poly(canvas, app, bf, 3, 160, -5.5f, dy);
            rocket_poly(canvas, app, bf, 3, 160, 5.5f, dy);
        }
    }
    if(first_stage) {
        rocket_poly(canvas, app, body_low, 4, 255, 0, dy);
        rocket_poly(canvas, app, fin_l, 3, 255, 0, dy);
        rocket_poly(canvas, app, fin_r, 3, 255, 0, dy);
    } else if(met < 260) {
        // Premier etage qui s'eloigne en tournoyant (vers le bas, dans le repere de la fusee)
        float drop = (met - 180) * 0.6f;
        rocket_poly(canvas, app, body_low, 4, 120, 0, -drop + dy);
    }
    rocket_poly(canvas, app, body_high, 4, 255, 0, dy);
    rocket_poly(canvas, app, nose, 3, 255, 0, dy);
    // Ligne d'etage
    float ax, ay, bx, by;
    rocket_pt(-3, -1 + dy, &ax, &ay);
    rocket_pt(3, -1 + dy, &bx, &by);
    hh_bg(canvas, app);
    line(canvas, (int32_t)ax, (int32_t)ay, (int32_t)bx, (int32_t)by);
    hh_fg(canvas, app);
    if(boosters) {
        rocket_poly(canvas, app, booster, 5, 255, -5.5f, dy);
        rocket_poly(canvas, app, booster, 5, 255, 5.5f, dy);
    } else if(met < 200) {
        float drop = (met - 140) * 0.5f;
        rocket_poly(canvas, app, booster, 5, 120, -5.5f - drop * 0.4f, -drop + dy);
        rocket_poly(canvas, app, booster, 5, 120, 5.5f + drop * 0.4f, -drop + dy);
    }

    // Telemetrie
    canvas_set_font(canvas, FontBatteryPercent);
    if(s->phase == 0) {
        int32_t left = 10 - (int32_t)(s->t / 20);
        snprintf(buf, sizeof(buf), "-00:%02ld", (long)left);
        canvas_set_font(canvas, FontBigNumbers);
        hh_fg(canvas, app);
        int32_t w = canvas_string_width(canvas, buf);
        canvas_draw_str(canvas, 64 - w / 2 + 5, 16, buf);
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str(canvas, 64 - w / 2 - 6, 16, "T");
        // Etat, en bas a gauche sur le sol
        canvas_set_font(canvas, FontBatteryPercent);
        const char* state = left > 3 ? "GO FOR LAUNCH" : "IGNITION SEQ";
        hh_bg(canvas, app);
        canvas_draw_box(canvas, 0, 56, canvas_string_width(canvas, state) + 3, 8);
        hh_fg(canvas, app);
        canvas_draw_str(canvas, 1, 63, state);
    } else {
        float f = met / 540.0f > 1.0f ? 1.0f : met / 540.0f;
        int32_t v = (int32_t)(7800.0f * f * sqrtf(f) * 3.6f);
        hh_fg(canvas, app);
        canvas_draw_box(canvas, 0, 0, HH_W, 8);
        hh_bg(canvas, app);
        snprintf(buf, sizeof(buf), "T+%02ld:%02ld", (long)(met / 60), (long)(met % 60));
        canvas_draw_str(canvas, 1, 7, buf);
        snprintf(buf, sizeof(buf), "%ldkm", (long)alt_km);
        canvas_draw_str_aligned(canvas, 72, 7, AlignRight, AlignBottom, buf);
        snprintf(buf, sizeof(buf), "%ldkm/h", (long)v);
        canvas_draw_str_aligned(canvas, 127, 7, AlignRight, AlignBottom, buf);
        hh_fg(canvas, app);
        // Evenements du vol
        static const struct {
            int16_t at;
            const char* text;
        } events[] = {
            {0, "LIFTOFF"}, {60, "MAX-Q"}, {140, "BOOSTER SEP"}, {180, "STAGE SEP"},
            {200, "FAIRING SEP"}, {520, "ENGINE CUTOFF"}, {545, "ORBIT INSERTION"},
        };
        if(s->phase == 1) banner(canvas, app, 50, "IGNITION");
        for(size_t i = 0; i < COUNT_OF(events); i++) {
            if(met >= events[i].at && met < events[i].at + (i == COUNT_OF(events) - 1 ? 400 : 30)) {
                if(s->phase == 2) banner(canvas, app, 50, events[i].text);
            }
        }
    }
}

/* ======================================================================
 * Hyperspace
 * ====================================================================== */

enum {
    HyperCruise,
    HyperCharge,
    HyperJump,
    HyperFlash,
    HyperTunnel,
    HyperExit,
};

static const uint16_t hyper_len[6] = {120, 50, 30, 3, 120, 40};

static void star_reset(ShipsState* s, int32_t i, bool far) {
    s->sx[i] = (int16_t)(rnd(2000) - 1000);
    s->sy[i] = (int16_t)(rnd(1200) - 600);
    s->sz[i] = (int16_t)(far ? 900 + rnd(124) : 40 + rnd(984));
}

static void hyper_reset(App* app) {
    ShipsState* s = &app->s.ships;
    uint8_t variant = s->variant;
    memset(s, 0, sizeof(*s));
    s->variant = variant + 1;
    for(int32_t i = 0; i < FX_STARS; i++) star_reset(s, i, false);
}

static int32_t hyper_speed(const ShipsState* s) {
    switch(s->phase) {
    case HyperCruise:
        return 3;
    case HyperCharge:
        return s->t < 30 ? 3 - (int32_t)s->t / 10 : 0;
    case HyperJump:
        return 1 + (int32_t)(s->t * s->t / 8);
    case HyperExit:
        return s->t < 30 ? 120 - (int32_t)s->t * 4 : 3;
    default:
        return 0;
    }
}

static void hyper_tick(App* app) {
    ShipsState* s = &app->s.ships;
    s->t++;
    int32_t speed = hyper_speed(s);
    for(int32_t i = 0; i < FX_STARS; i++) {
        s->sz[i] = (int16_t)(s->sz[i] - speed);
        if(s->sz[i] < 8) star_reset(s, i, true);
    }
    // Son : le moteur se charge (aigu qui monte), puis grondement du saut
    if(app->sound && s->phase == HyperCharge) {
        hh_tone(app, 200.0f + s->t * 30.0f, 0.15f);
    } else if(app->sound && s->phase == HyperJump) {
        hh_tone(app, 1700.0f - s->t * 40.0f, 0.2f);
    } else {
        hh_tone(app, 0, 0);
    }
    if(s->t >= hyper_len[s->phase]) {
        s->t = 0;
        s->phase++;
        if(s->phase > HyperExit) {
            s->phase = HyperCruise;
            s->variant++;
        }
        if(s->phase == HyperExit) {
            for(int32_t i = 0; i < FX_STARS; i++) star_reset(s, i, false);
        }
    }
}

static void planet(Canvas* canvas, App* app, int32_t cx, int32_t cy, int32_t r, bool rings) {
    // Sphere eclairee de cote, tramee
    for(int32_t dy = -r; dy <= r; dy++) {
        for(int32_t dx = -r; dx <= r; dx++) {
            int32_t d2 = dx * dx + dy * dy;
            if(d2 > r * r) continue;
            int32_t x = cx + dx, y = cy + dy;
            if(x < 0 || x >= HH_W || y < 0 || y >= HH_H) continue;
            float nz = sqrtf(1.0f - d2 / (float)(r * r));
            float light = (-dx * 0.6f - dy * 0.3f) / r + nz * 0.55f;
            // Bandes nuageuses
            float band = 0.15f * sinf(dy * 0.9f + dx * 0.05f);
            put(canvas, app, x, y, hh_bayer(x, y) < (int32_t)((light + band) * 230.0f));
        }
    }
    if(rings) {
        hh_fg(canvas, app);
        for(int32_t i = 0; i < 90; i++) {
            float a = i * 6.2831853f / 90;
            int32_t x = cx + (int32_t)(r * 1.9f * cosf(a)), y = cy + (int32_t)(r * 0.45f * sinf(a));
            bool behind = sinf(a) < 0 && (x - cx) * (x - cx) + (y - cy) * (y - cy) < r * r;
            if(!behind && x >= 0 && x < HH_W && y >= 0 && y < HH_H) canvas_draw_dot(canvas, x, y);
        }
    }
}

static void hyper_draw(Canvas* canvas, App* app) {
    ShipsState* s = &app->s.ships;
    char buf[32];
    hh_fg(canvas, app);

    if(s->phase == HyperFlash) {
        canvas_draw_box(canvas, 0, 0, HH_W, HH_H);
        return;
    }
    if(s->phase == HyperTunnel) {
        // Tunnel : anneaux qui filent vers l'exterieur, rayons qui tournent
        int32_t cx = 64 + (int32_t)(6 * sinf(s->t * 0.05f)), cy = 30 + (int32_t)(4 * cosf(s->t * 0.07f));
        for(int32_t k = 0; k < 6; k++) {
            int32_t r = (int32_t)((s->t * 3 + k * 18) % 108);
            ring(canvas, cx, cy, r, r > 40 ? 1 : 3);
        }
        for(int32_t k = 0; k < 20; k++) {
            float a = k * 6.2831853f / 20 + s->t * 0.03f;
            int32_t r1 = 12 + (int32_t)((s->t * 5 + k * 37) % 50), r2 = r1 + 6 + (k * 13) % 14;
            line(canvas, cx + (int32_t)(r1 * cosf(a)), cy + (int32_t)(r1 * sinf(a)), cx + (int32_t)(r2 * cosf(a)),
                 cy + (int32_t)(r2 * sinf(a)));
        }
    } else {
        // Etoiles, etirees en trainees selon la vitesse
        int32_t speed = hyper_speed(s);
        for(int32_t i = 0; i < FX_STARS; i++) {
            int32_t z = s->sz[i];
            int32_t x = 64 + s->sx[i] * 64 / z, y = 30 + s->sy[i] * 64 / z;
            int32_t z2 = z + speed * (speed > 3 ? 3 : 1);
            int32_t x2 = 64 + s->sx[i] * 64 / z2, y2 = 30 + s->sy[i] * 64 / z2;
            if(speed > 3 && (x != x2 || y != y2)) {
                line(canvas, x, y, x2, y2);
            } else if(x >= 0 && x < HH_W && y >= 0 && y < HH_H) {
                canvas_draw_dot(canvas, x, y);
                if(z < 120) canvas_draw_dot(canvas, x + 1, y);
            }
        }
        // Une planete en vue a la sortie
        if(s->phase == HyperExit || (s->phase == HyperCruise && s->variant > 0)) {
            int32_t t = s->phase == HyperExit ? (int32_t)s->t : 40 + (int32_t)s->t;
            int32_t r = 14 + (s->variant % 3) * 4 + t / 16;
            planet(canvas, app, 100 - t / 6, 20 + (s->variant % 2) * 6, r, s->variant % 2);
        }
    }

    // Cockpit : montants et console
    hh_fg(canvas, app);
    static const float strut_l_x[] = {0, 10, 4, 0}, strut_l_y[] = {0, 0, 52, 52};
    static const float strut_r_x[] = {118, 128, 128, 124}, strut_r_y[] = {0, 0, 52, 52};
    fill_poly(canvas, app, strut_l_x, strut_l_y, 4, 0);
    fill_poly(canvas, app, strut_r_x, strut_r_y, 4, 0);
    line(canvas, 10, 0, 4, 52);
    line(canvas, 117, 0, 123, 52);
    hh_bg(canvas, app);
    canvas_draw_box(canvas, 0, 52, HH_W, 12);
    hh_fg(canvas, app);
    canvas_draw_line(canvas, 0, 52, HH_W - 1, 52);
    // Voyants
    for(int32_t i = 0; i < 4; i++) {
        bool on = ((app->ticks >> (i + 2)) + i) & 1;
        if(on) {
            canvas_draw_box(canvas, 3 + i * 5, 56, 3, 3);
        } else {
            canvas_draw_frame(canvas, 3 + i * 5, 56, 3, 3);
        }
    }
    canvas_set_font(canvas, FontBatteryPercent);
    switch(s->phase) {
    case HyperCruise:
        snprintf(buf, sizeof(buf), "SUBLIGHT 0.%02luc", (unsigned long)(18 + (app->ticks / 40) % 3));
        break;
    case HyperCharge:
        snprintf(buf, sizeof(buf), "HYPERDRIVE %lu%%", (unsigned long)(s->t * 100 / hyper_len[HyperCharge]));
        break;
    case HyperJump:
    case HyperFlash:
        snprintf(buf, sizeof(buf), "JUMP");
        break;
    case HyperTunnel:
        snprintf(buf, sizeof(buf), "HYPERSPACE  ETA %02lus", (unsigned long)((hyper_len[HyperTunnel] - s->t) / 20));
        break;
    default:
        snprintf(buf, sizeof(buf), "DROP OUT  %c-%lu", 'A' + s->variant % 26, (unsigned long)(3 + s->variant * 7 % 9));
        break;
    }
    canvas_draw_str(canvas, 26, 61, buf);
    if(s->phase == HyperCharge) {
        canvas_draw_frame(canvas, 100, 56, 24, 4);
        canvas_draw_box(canvas, 101, 57, (int32_t)(s->t * 22 / hyper_len[HyperCharge]), 2);
    }
}

/* ======================================================================
 * Starship : vaisseau 3D a facettes
 * ====================================================================== */

// Navette de type "courrier" (dessin original) : nez pointe vers +z
static const int8_t ship_v[][3] = {
    {0, 0, 30}, // 0 nez
    {0, 9, 4}, // 1 arete dorsale
    {-24, -2, -14}, // 2 bout d'aile gauche
    {24, -2, -14}, // 3 bout d'aile droite
    {0, 11, -16}, // 4 arriere haut
    {-9, 3, -18}, // 5 arriere gauche
    {9, 3, -18}, // 6 arriere droit
    {0, -7, -16}, // 7 arriere bas
    {0, -7, 4}, // 8 ventre
};

static const uint8_t ship_f[][3] = {
    {0, 1, 2}, {1, 5, 2}, {1, 4, 5}, // dessus gauche
    {0, 3, 1}, {1, 3, 6}, {1, 6, 4}, // dessus droit
    {4, 6, 7}, {4, 7, 5}, // tuyeres
    {2, 5, 7}, {3, 7, 6}, // arriere des ailes
    {0, 2, 8}, {0, 8, 3}, {2, 7, 8}, {3, 8, 7}, // dessous
};
#define SHIP_V COUNT_OF(ship_v)
#define SHIP_F COUNT_OF(ship_f)

static void ships_star_field(Canvas* canvas, App* app, int32_t drift) {
    ShipsState* s = &app->s.ships;
    hh_fg(canvas, app);
    for(int32_t i = 0; i < FX_STARS; i++) {
        int32_t x = ((s->sx[i] - drift * (1 + i % 3)) % (HH_W * 4) + HH_W * 4) % (HH_W * 4) / 4;
        canvas_draw_dot(canvas, x, s->sy[i]);
    }
}

static void starship_draw(Canvas* canvas, App* app) {
    ShipsState* s = &app->s.ships;
    ships_star_field(canvas, app, (int32_t)app->ticks);

    // Rotation : lacet, tangage, roulis
    float cy = cosf(s->ay), sy = sinf(s->ay), cx = cosf(s->ax), sx = sinf(s->ax), cz = cosf(s->az), sz = sinf(s->az);
    float vx[SHIP_V], vy[SHIP_V], vz[SHIP_V], px[SHIP_V], py[SHIP_V];
    for(size_t i = 0; i < SHIP_V; i++) {
        float x = ship_v[i][0], y = ship_v[i][1], z = ship_v[i][2];
        float x1 = x * cy + z * sy, z1 = -x * sy + z * cy; // lacet
        float y1 = y * cx - z1 * sx, z2 = y * sx + z1 * cx; // tangage
        float x2 = x1 * cz - y1 * sz, y2 = x1 * sz + y1 * cz; // roulis
        vx[i] = x2;
        vy[i] = y2;
        vz[i] = z2 + 62.0f;
        px[i] = 64 + x2 * 80.0f / vz[i];
        py[i] = 32 - y2 * 80.0f / vz[i];
    }
    // Centre du modele, pour orienter les normales vers l'exterieur
    float mx = 0, my = 0, mz = 0;
    for(size_t i = 0; i < SHIP_V; i++) {
        mx += vx[i];
        my += vy[i];
        mz += vz[i];
    }
    mx /= SHIP_V;
    my /= SHIP_V;
    mz /= SHIP_V;

    // Facettes visibles, triees de la plus lointaine a la plus proche
    uint8_t order[SHIP_F];
    float depth[SHIP_F];
    uint8_t shade[SHIP_F];
    uint8_t count = 0;
    for(size_t f = 0; f < SHIP_F; f++) {
        const uint8_t* t = ship_f[f];
        float ax = vx[t[1]] - vx[t[0]], ay = vy[t[1]] - vy[t[0]], az = vz[t[1]] - vz[t[0]];
        float bx = vx[t[2]] - vx[t[0]], by = vy[t[2]] - vy[t[0]], bz = vz[t[2]] - vz[t[0]];
        float nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
        float gx = (vx[t[0]] + vx[t[1]] + vx[t[2]]) / 3, gy = (vy[t[0]] + vy[t[1]] + vy[t[2]]) / 3,
              gz = (vz[t[0]] + vz[t[1]] + vz[t[2]]) / 3;
        if(nx * (gx - mx) + ny * (gy - my) + nz * (gz - mz) < 0) {
            nx = -nx;
            ny = -ny;
            nz = -nz;
        }
        // Face tournee vers la camera (placee a l'origine) ?
        if(nx * gx + ny * gy + nz * gz >= 0) continue;
        float len = sqrtf(nx * nx + ny * ny + nz * nz);
        // Lumiere venant du haut a gauche : les facettes ressortent nettement
        float light = (-0.62f * nx + 0.74f * ny - 0.26f * nz) / (len ? len : 1);
        if(light < 0) light = 0;
        shade[f] = (uint8_t)(24 + light * 231);
        depth[f] = gz;
        order[count++] = (uint8_t)f;
    }
    for(uint8_t i = 1; i < count; i++) {
        for(uint8_t j = i; j > 0 && depth[order[j]] > depth[order[j - 1]]; j--) {
            uint8_t tmp = order[j];
            order[j] = order[j - 1];
            order[j - 1] = tmp;
        }
    }
    bool wire = s->variant & 1;
    for(uint8_t i = 0; i < count; i++) {
        const uint8_t* t = ship_f[order[i]];
        float xs[3] = {px[t[0]], px[t[1]], px[t[2]]}, ys[3] = {py[t[0]], py[t[1]], py[t[2]]};
        if(!wire) fill_poly(canvas, app, xs, ys, 3, shade[order[i]]);
        // Aretes des facettes visibles : sombres sur une facette claire, claires sinon
        if(!wire && shade[order[i]] > 128) {
            hh_bg(canvas, app);
        } else {
            hh_fg(canvas, app);
        }
        for(int32_t k = 0; k < 3; k++) {
            line(canvas, (int32_t)xs[k], (int32_t)ys[k], (int32_t)xs[(k + 1) % 3], (int32_t)ys[(k + 1) % 3]);
        }
        hh_fg(canvas, app);
    }
    // Reacteurs : lueur qui palpite quand on voit l'arriere (facettes 6 et 7)
    bool rear = false;
    for(uint8_t i = 0; i < count; i++) {
        if(order[i] == 6 || order[i] == 7) rear = true;
    }
    if(rear && !wire) {
        for(int32_t k = 5; k <= 6; k++) {
            float ex = vx[k] * 0.6f + vx[7] * 0.4f, ey = vy[k] * 0.6f + vy[7] * 0.4f, ez = vz[k] * 0.6f + vz[7] * 0.4f;
            int32_t gx = 64 + (int32_t)(ex * 80.0f / ez), gy = 32 - (int32_t)(ey * 80.0f / ez);
            hh_fg(canvas, app);
            canvas_draw_disc(canvas, gx, gy, 1 + (app->ticks / 2) % 2);
        }
    }

    canvas_set_font(canvas, FontBatteryPercent);
    hh_fg(canvas, app);
    canvas_draw_str(canvas, 1, 7, "FW-7 COURIER");
    if(app->ticks < 100) canvas_draw_str(canvas, 1, 63, "Arrows: turn   OK: wire");
}

static void starship_tick(App* app) {
    ShipsState* s = &app->s.ships;
    s->ay += 0.035f + s->value * 0.01f;
    s->ax = -0.5f + 0.3f * sinf(app->ticks * 0.013f) + s->value2 * 0.08f;
    s->az = 0.25f * sinf(app->ticks * 0.021f);
}

/* ======================================================================
 * Docking
 * ====================================================================== */

enum {
    DockApproach,
    DockContact,
    DockCapture,
    DockDocked,
};

typedef struct {
    float range, rate; // m, m/s
    float y, z, vy, vz; // ecart lateral (m) et vitesses
    float clock; // s, temps simule
    int32_t rcs; // ticks d'affichage "RCS"
} Dock;

static Dock dock;

static void dock_reset(App* app) {
    ShipsState* s = &app->s.ships;
    memset(s, 0, sizeof(*s));
    memset(&dock, 0, sizeof(dock));
    dock.range = 120.0f;
    dock.y = (rnd(200) - 100) / 100.0f;
    dock.z = (rnd(160) - 80) / 100.0f;
    for(int32_t i = 0; i < FX_STARS; i++) {
        s->sx[i] = (int16_t)rnd(HH_W * 4);
        s->sy[i] = (int16_t)rnd(44);
    }
}

static void dock_tick(App* app) {
    ShipsState* s = &app->s.ships;
    s->t++;
    if(s->phase == DockApproach) {
        const float dt = 0.05f * 8.0f; // temps accelere x8
        dock.rate = 0.05f + dock.range * 0.012f;
        if(dock.rate > 1.2f) dock.rate = 1.2f;
        dock.range -= dock.rate * dt;
        dock.clock += dt;
        // Derive laterale et corrections des propulseurs
        dock.vy += (rnd(21) - 10) * 0.0004f;
        dock.vz += (rnd(21) - 10) * 0.0004f;
        float limit = 0.05f + dock.range * 0.01f;
        if(dock.y > limit || dock.y < -limit || dock.z > limit || dock.z < -limit) {
            dock.vy -= dock.y * 0.02f;
            dock.vz -= dock.z * 0.02f;
            dock.rcs = 6;
        }
        dock.vy *= 0.96f;
        dock.vz *= 0.96f;
        dock.y += dock.vy * dt;
        dock.z += dock.vz * dt;
        if(dock.rcs) dock.rcs--;
        if(dock.range <= 0.0f) {
            dock.range = 0;
            s->phase = DockContact;
            s->t = 0;
            if(app->sound) hh_beep(app, 220.0f, 120);
            hh_vibro(app);
        }
    } else if(s->t > 40) {
        if(s->phase == DockDocked) {
            if(s->t > 120) dock_reset(app);
        } else {
            s->phase++;
            s->t = 0;
            if(s->phase == DockDocked) {
                if(app->sound) hh_beep(app, 1320.0f, 200);
                hh_led(app, HhLedGreen);
            }
        }
    }
}

static void dock_draw(Canvas* canvas, App* app) {
    ShipsState* s = &app->s.ships;
    char buf[32];
    float r = dock.range;
    float scale = 260.0f / (r + 6.0f); // pixels par metre au niveau du port
    int32_t cx = 64 - (int32_t)(dock.y * scale), cy = 30 + (int32_t)(dock.z * scale);

    // Etoiles et Terre en bas
    ships_star_field(canvas, app, 0);
    for(int32_t x = 0; x < HH_W; x++) {
        int32_t h = 56 - (int32_t)((x - 64) * (x - 64) / 600);
        for(int32_t y = h; y < HH_H; y++) {
            if(hh_bayer(x + (int32_t)(app->ticks / 8), y) < (y == h ? 255 : 70)) canvas_draw_dot(canvas, x, y);
        }
    }

    // Station : panneaux solaires, module, port d'amarrage (perspective simple)
    float far = 260.0f / (r + 6.0f + 4.0f); // le module est 4 m derriere le port
    int32_t fx = 64 - (int32_t)(dock.y * far), fy = 30 + (int32_t)(dock.z * far);
    int32_t half = (int32_t)(2.2f * far);
    float xs[4] = {fx - half, fx + half, fx + half, fx - half}, ys[4] = {fy - half, fy - half, fy + half, fy + half};
    fill_poly(canvas, app, xs, ys, 4, 0);
    hh_fg(canvas, app);
    line(canvas, fx - half, fy - half, fx + half, fy - half);
    line(canvas, fx + half, fy - half, fx + half, fy + half);
    line(canvas, fx + half, fy + half, fx - half, fy + half);
    line(canvas, fx - half, fy + half, fx - half, fy - half);
    // Panneaux solaires de chaque cote, quadrilles
    for(int32_t side = -1; side <= 1; side += 2) {
        int32_t x0 = fx + side * half, x1 = fx + side * (half + (int32_t)(14.0f * far));
        int32_t y0 = fy - (int32_t)(1.6f * far), y1 = fy + (int32_t)(1.6f * far);
        line(canvas, x0, fy, x1, fy);
        line(canvas, x0 + side * (int32_t)(far * 1.5f), y0, x1, y0);
        line(canvas, x0 + side * (int32_t)(far * 1.5f), y1, x1, y1);
        line(canvas, x1, y0, x1, y1);
        for(int32_t k = 1; k < 6; k++) {
            int32_t x = x0 + side * (int32_t)(far * 1.5f) + (x1 - x0 - side * (int32_t)(far * 1.5f)) * k / 6;
            line(canvas, x, y0, x, y1);
        }
    }
    // Port d'amarrage : deux anneaux
    ring(canvas, cx, cy, (int32_t)(0.9f * scale), 1);
    ring(canvas, cx, cy, (int32_t)(0.7f * scale), 2);
    // Cible : croix montee 0,4 m en avant du port (la parallaxe montre le desalignement)
    float near = 260.0f / (r + 6.0f - 0.4f);
    int32_t tx = 64 - (int32_t)(dock.y * near), ty = 30 + (int32_t)(dock.z * near);
    int32_t arm = (int32_t)(0.3f * near);
    line(canvas, tx - arm, ty, tx + arm, ty);
    line(canvas, tx, ty - arm, tx, ty + arm);
    line(canvas, cx, cy, tx, ty);

    // Reticule de la camera (fixe)
    hh_fg(canvas, app);
    canvas_draw_line(canvas, 56, 30, 61, 30);
    canvas_draw_line(canvas, 67, 30, 72, 30);
    canvas_draw_line(canvas, 64, 22, 64, 27);
    canvas_draw_line(canvas, 64, 33, 64, 38);

    // Telemetrie
    canvas_set_font(canvas, FontBatteryPercent);
    hh_bg(canvas, app);
    canvas_draw_box(canvas, 0, 0, HH_W, 8);
    hh_fg(canvas, app);
    snprintf(buf, sizeof(buf), "RNG %.1fm", (double)r);
    canvas_draw_str(canvas, 1, 7, buf);
    snprintf(buf, sizeof(buf), "RATE -%.2f", (double)(s->phase == DockApproach ? dock.rate : 0.0f));
    canvas_draw_str_aligned(canvas, 127, 7, AlignRight, AlignBottom, buf);
    snprintf(buf, sizeof(buf), "Y%+.2f Z%+.2f", (double)dock.y, (double)dock.z);
    hh_bg(canvas, app);
    canvas_draw_box(canvas, 0, 56, 66, 8);
    hh_fg(canvas, app);
    canvas_draw_str(canvas, 1, 63, buf);
    if(dock.rcs && (app->ticks & 2)) canvas_draw_str(canvas, 1, 15, "RCS");
    int32_t clock = (int32_t)dock.clock;
    snprintf(buf, sizeof(buf), "%02ld:%02ld", (long)(clock / 60), (long)(clock % 60));
    canvas_draw_str_aligned(canvas, 127, 15, AlignRight, AlignBottom, buf);

    static const char* const status[4] = {"APPROACH", "CONTACT", "CAPTURE", "DOCKED"};
    if(s->phase == DockApproach) {
        hh_bg(canvas, app);
        canvas_draw_box(canvas, 84, 56, 44, 8);
        hh_fg(canvas, app);
        canvas_draw_str_aligned(canvas, 127, 63, AlignRight, AlignBottom, r < 10.0f ? "FINAL" : status[0]);
    } else if(s->phase != DockDocked || (app->ticks & 8)) {
        banner(canvas, app, 41, s->phase == DockDocked ? "DOCKED - HARD MATE" : status[s->phase]);
    }
}

/* ======================================================================
 * Points d'entree
 * ====================================================================== */

void ships_enter(App* app) {
    ShipsState* s = &app->s.ships;
    memset(s, 0, sizeof(*s));
    switch(app->mode) {
    case ModeLaunch:
        launch_reset(app);
        break;
    case ModeHyperspace:
        hyper_reset(app);
        break;
    case ModeDocking:
        dock_reset(app);
        break;
    default:
        for(int32_t i = 0; i < FX_STARS; i++) {
            s->sx[i] = (int16_t)rnd(HH_W * 4);
            s->sy[i] = (int16_t)rnd(HH_H);
        }
        s->ay = 0.6f;
        break;
    }
}

void ships_tick(App* app) {
    switch(app->mode) {
    case ModeLaunch:
        launch_tick(app);
        break;
    case ModeHyperspace:
        hyper_tick(app);
        break;
    case ModeStarship:
        starship_tick(app);
        break;
    default:
        dock_tick(app);
        break;
    }
}

void ships_draw(Canvas* canvas, App* app) {
    switch(app->mode) {
    case ModeLaunch:
        launch_draw(canvas, app);
        break;
    case ModeHyperspace:
        hyper_draw(canvas, app);
        break;
    case ModeStarship:
        starship_draw(canvas, app);
        break;
    default:
        dock_draw(canvas, app);
        break;
    }
}

void ships_input(App* app, InputKey key, InputType type) {
    ShipsState* s = &app->s.ships;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    switch(app->mode) {
    case ModeLaunch:
        if(key == InputKeyOk) launch_reset(app);
        break;
    case ModeHyperspace:
        if(key == InputKeyOk && s->phase == HyperCruise) {
            s->phase = HyperCharge;
            s->t = 0;
        }
        break;
    case ModeStarship:
        if(key == InputKeyOk) s->variant ^= 1;
        if(key == InputKeyLeft) s->value--;
        if(key == InputKeyRight) s->value++;
        if(key == InputKeyUp) s->value2--;
        if(key == InputKeyDown) s->value2++;
        if(s->value > 6) s->value = 6;
        if(s->value < -6) s->value = -6;
        if(s->value2 > 8) s->value2 = 8;
        if(s->value2 < -8) s->value2 = -8;
        break;
    default:
        if(key == InputKeyOk) dock_reset(app);
        break;
    }
}
