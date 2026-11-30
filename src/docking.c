/*
 * Flippywood - src/docking.c
 * Utilise par : Space Shuttle
 *
 * Jeu d'amarrage a une station spatiale (design original).
 *
 * Six degres de liberte, physique newtonienne : chaque appui tire une impulsion qui ajoute un
 * peu de vitesse, et rien ne freine tout seul. Il faut arriver au port (distance 0) centre,
 * droit et lentement.
 *
 * OK change le groupe de commandes des fleches :
 *   MOVE : Gauche / Droite / Haut / Bas = translation laterale et verticale
 *   TURN : Gauche / Droite = lacet, Haut / Bas = tangage
 *   FWD  : Haut = avancer, Bas = freiner / reculer, Gauche / Droite = roulis
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>
#include <stdlib.h>

#define DEGF (3.14159265f / 180.0f)
#define DT (HH_TICK_MS / 1000.0f)
#define FOCAL 150.0f // pixels pour une tangente de 1
#define CAM 3.5f // la camera est 3,5 m derriere notre port
#define CX 64
#define CY 31

typedef struct {
    float start_range, offset, angle, drift, spin; // conditions de depart
    float tol_pos, tol_ang, max_vr; // tolerances au contact
    int16_t fuel;
} Level;

static const Level levels[3] = {
    {50.0f, 4.0f, 0.0f, 0.0f, 0.0f, 0.35f, 3.0f, 0.30f, -1},
    {80.0f, 7.0f, 9.0f, 0.0f, 0.0f, 0.25f, 2.0f, 0.25f, -1},
    {120.0f, 12.0f, 15.0f, 0.12f, 0.4f, 0.20f, 1.0f, 0.20f, 500},
};
#define MAX_LATERAL_V 0.10f // m/s au contact
#define MAX_SPIN 0.5f // degres par seconde au contact

static float frand(float amplitude) {
    return ((rand() % 2001) - 1000) / 1000.0f * amplitude;
}

// Valeur aleatoire d'amplitude comprise entre 40 % et 100 % du maximum, signe au hasard
static float frand_far(float amplitude) {
    float v = amplitude * (0.4f + (rand() % 601) / 1000.0f);
    return rand() % 2 ? v : -v;
}

void docking_enter(App* app) {
    DockGame* g = &app->s.dock;
    memset(g, 0, sizeof(*g));
    g->level = (uint8_t)(app->mode - ModeDockEasy);
    const Level* lv = &levels[g->level];
    g->range = lv->start_range;
    g->y = frand_far(lv->offset);
    g->z = frand_far(lv->offset * 0.7f);
    if(lv->angle > 0) {
        g->roll = frand_far(lv->angle);
        g->pitch = frand_far(lv->angle * 0.6f);
        g->yaw = frand_far(lv->angle * 0.8f);
    }
    g->vy = frand(lv->drift);
    g->vz = frand(lv->drift);
    g->wr = frand(lv->spin);
    g->wp = frand(lv->spin);
    g->wy = frand(lv->spin);
    g->fuel = lv->fuel;
    for(int32_t i = 0; i < 24; i++) {
        g->star_x[i] = (int16_t)(rand() % 512);
        g->star_y[i] = (int16_t)(rand() % 256);
    }
}

/* ---------- Commandes ---------- */

static void pulse(App* app, InputKey key) {
    DockGame* g = &app->s.dock;
    if(g->fuel == 0) {
        if(app->sound) hh_beep(app, 150.0f, 40);
        return;
    }
    const float dv = 0.02f, dfwd = 0.04f, dw = 0.12f;
    int32_t h = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    int32_t v = key == InputKeyUp ? 1 : key == InputKeyDown ? -1 : 0;
    if(g->ctl == 0) {
        g->vy += h * dv;
        g->vz += v * dv;
    } else if(g->ctl == 1) {
        g->wy += h * dw;
        g->wp += v * dw;
    } else {
        g->wr += h * dw;
        // La poussee suit l'axe de la capsule : mal orientee, elle fait aussi deriver
        g->vr += v * dfwd * cosf(g->yaw * DEGF) * cosf(g->pitch * DEGF);
        g->vy += v * dfwd * sinf(g->yaw * DEGF);
        g->vz += v * dfwd * sinf(g->pitch * DEGF);
    }
    g->pulses++;
    if(g->fuel > 0) g->fuel--;
    g->puff_dir = (uint8_t)key;
    g->puff_t = 3;
    if(app->sound) hh_beep(app, g->ctl == 1 ? 520.0f : 380.0f, 15);
}

void docking_input(App* app, InputKey key, InputType type) {
    DockGame* g = &app->s.dock;
    if(g->result) {
        if(key == InputKeyOk && type == InputTypeShort) docking_enter(app);
        return;
    }
    if(key == InputKeyOk) {
        if(type == InputTypeShort) g->ctl = (g->ctl + 1) % 3;
        return;
    }
    if(type == InputTypePress || type == InputTypeRepeat) pulse(app, key);
}

/* ---------- Simulation ---------- */

static float absf(float v) {
    return v < 0 ? -v : v;
}

static void finish(App* app, bool ok, const char* why, float value) {
    DockGame* g = &app->s.dock;
    g->result = ok ? 1 : 2;
    if(ok) {
        int32_t seconds = (int32_t)(g->ticks * DT);
        int32_t score = 1000 + g->level * 500 - seconds * 2 - g->pulses;
        float miss = absf(g->y) + absf(g->z);
        score += (int32_t)((0.5f - miss) * 200.0f);
        if(score < 10) score = 10;
        g->score = (uint16_t)score;
        if(g->score > app->dock_best[g->level]) app->dock_best[g->level] = g->score;
        if(app->sound) hh_beep(app, 1320.0f, 250);
        hh_led(app, HhLedGreen);
    } else {
        snprintf(g->reason, sizeof(g->reason), why, (double)value);
        if(app->sound) hh_beep(app, 110.0f, 400);
        hh_led(app, HhLedRed);
    }
    hh_vibro(app);
}

void docking_tick(App* app) {
    DockGame* g = &app->s.dock;
    if(g->result) return;
    const Level* lv = &levels[g->level];
    g->ticks++;
    if(g->puff_t) g->puff_t--;

    g->range -= g->vr * DT;
    g->y += g->vy * DT;
    g->z += g->vz * DT;
    g->roll += g->wr * DT;
    g->pitch += g->wp * DT;
    g->yaw += g->wy * DT;

    if(g->range <= 0.0f) {
        g->range = 0.0f;
        // Contact : on verifie chaque critere, du plus grave au moins grave
        if(absf(g->y) > 3.0f || absf(g->z) > 3.0f) {
            finish(app, false, "MISSED THE PORT", 0);
        } else if(g->vr > lv->max_vr) {
            finish(app, false, "TOO FAST: %.2f m/s", g->vr);
        } else if(absf(g->y) > lv->tol_pos) {
            finish(app, false, "OFF AXIS: Y %+.2f m", g->y);
        } else if(absf(g->z) > lv->tol_pos) {
            finish(app, false, "OFF AXIS: Z %+.2f m", g->z);
        } else if(absf(g->roll) > lv->tol_ang) {
            finish(app, false, "ROLL %+.1f deg", g->roll);
        } else if(absf(g->pitch) > lv->tol_ang) {
            finish(app, false, "PITCH %+.1f deg", g->pitch);
        } else if(absf(g->yaw) > lv->tol_ang) {
            finish(app, false, "YAW %+.1f deg", g->yaw);
        } else if(absf(g->vy) > MAX_LATERAL_V || absf(g->vz) > MAX_LATERAL_V) {
            finish(app, false, "SLIDING: %.2f m/s", absf(g->vy) > absf(g->vz) ? absf(g->vy) : absf(g->vz));
        } else if(absf(g->wr) > MAX_SPIN || absf(g->wp) > MAX_SPIN || absf(g->wy) > MAX_SPIN) {
            finish(app, false, "STILL TURNING", 0);
        } else {
            finish(app, true, "", 0);
        }
    } else if(g->range > lv->start_range * 3.0f || absf(g->y) > 150.0f || absf(g->z) > 150.0f) {
        finish(app, false, "LOST IN SPACE", 0);
    } else if(absf(g->yaw) > 120.0f || absf(g->pitch) > 120.0f) {
        finish(app, false, "TUMBLING", 0);
    }
}

/* ---------- Dessin ---------- */

typedef struct {
    float y, z, range, cyaw, cpitch, croll, sroll;
} View;

// Point de la station (x droite, y haut, d = profondeur derriere le port) -> ecran
static bool project(const View* v, float x, float y, float d, int32_t* sx, int32_t* sy) {
    float dz = v->range + d + CAM;
    if(dz < 0.3f) dz = 0.3f;
    float dx = (x - v->y) / dz - v->cyaw;
    float dy = (y - v->z) / dz - v->cpitch;
    float rx = dx * v->croll + dy * v->sroll;
    float ry = -dx * v->sroll + dy * v->croll;
    *sx = CX + (int32_t)(rx * FOCAL);
    *sy = CY - (int32_t)(ry * FOCAL);
    return *sx > -400 && *sx < 528 && *sy > -400 && *sy < 464;
}

static void seg(Canvas* canvas, int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    // Rognage de Cohen-Sutherland : les points peuvent sortir largement de l'ecran
    for(int32_t i = 0; i < 4; i++) {
        int32_t c0 = (x0 < 0) | (x0 >= HH_W) << 1 | (y0 < 0) << 2 | (y0 >= HH_H) << 3;
        int32_t c1 = (x1 < 0) | (x1 >= HH_W) << 1 | (y1 < 0) << 2 | (y1 >= HH_H) << 3;
        if(!(c0 | c1)) {
            canvas_draw_line(canvas, x0, y0, x1, y1);
            return;
        }
        if(c0 & c1) return;
        int32_t c = c0 ? c0 : c1;
        int32_t x = 0, y = 0, dx = x1 - x0, dy = y1 - y0;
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
            x0 = x;
            y0 = y;
        } else {
            x1 = x;
            y1 = y;
        }
    }
}

static void seg3(Canvas* canvas, const View* v, float x0, float y0, float x1, float y1, float d) {
    int32_t ax, ay, bx, by;
    if(project(v, x0, y0, d, &ax, &ay) && project(v, x1, y1, d, &bx, &by)) seg(canvas, ax, ay, bx, by);
}

static void ring(Canvas* canvas, int32_t cx, int32_t cy, int32_t r, int32_t skip) {
    if(r <= 0 || r > 300) return;
    int32_t n = r * 6;
    if(n < 16) n = 16;
    if(n > 400) n = 400;
    for(int32_t i = 0; i < n; i += skip) {
        float a = i * 6.2831853f / n;
        int32_t x = cx + (int32_t)(r * cosf(a)), y = cy + (int32_t)(r * sinf(a));
        if(x >= 0 && x < HH_W && y >= 8 && y < HH_H) canvas_draw_dot(canvas, x, y);
    }
}

static void draw_station(Canvas* canvas, const View* v) {
    const float back = 4.0f; // le module est 4 m derriere le port
    // Module
    seg3(canvas, v, -2.2f, -2.2f, 2.2f, -2.2f, back);
    seg3(canvas, v, 2.2f, -2.2f, 2.2f, 2.2f, back);
    seg3(canvas, v, 2.2f, 2.2f, -2.2f, 2.2f, back);
    seg3(canvas, v, -2.2f, 2.2f, -2.2f, -2.2f, back);
    // Panneaux solaires quadrilles, de chaque cote
    for(int32_t side = -1; side <= 1; side += 2) {
        float x0 = side * 2.2f, x1 = side * 3.6f, x2 = side * 16.0f;
        seg3(canvas, v, x0, 0, x1, 0, back);
        seg3(canvas, v, x1, -1.6f, x2, -1.6f, back);
        seg3(canvas, v, x1, 1.6f, x2, 1.6f, back);
        for(int32_t k = 0; k <= 6; k++) {
            float x = x1 + (x2 - x1) * k / 6.0f;
            seg3(canvas, v, x, -1.6f, x, 1.6f, back);
        }
    }
    // Mat du haut : il montre ou est le "haut" de la station (repere de roulis)
    seg3(canvas, v, 0, 2.2f, 0, 4.0f, back);
    seg3(canvas, v, -0.6f, 4.0f, 0.6f, 4.0f, back);

    // Port d'amarrage : deux anneaux
    int32_t px, py;
    project(v, 0, 0, 0, &px, &py);
    float scale = FOCAL / (v->range + CAM);
    ring(canvas, px, py, (int32_t)(0.9f * scale), 1);
    ring(canvas, px, py, (int32_t)(0.65f * scale), 2);
    // Cible en croix, 0,4 m en avant du port : son decalage montre le desalignement
    seg3(canvas, v, -0.35f, 0, 0.35f, 0, -0.4f);
    seg3(canvas, v, 0, -0.35f, 0, 0.35f, -0.4f);
    seg3(canvas, v, 0, 0.35f, 0.12f, 0.35f, -0.4f); // petit crochet : le haut de la cible
}

static void banner(Canvas* canvas, App* app, int32_t y, const char* text, Font font) {
    canvas_set_font(canvas, font);
    int32_t w = canvas_string_width(canvas, text) + 6;
    hh_fg(canvas, app);
    canvas_draw_box(canvas, 64 - w / 2, y, w, 11);
    hh_bg(canvas, app);
    canvas_draw_str_aligned(canvas, 64, y + 9, AlignCenter, AlignBottom, text);
    hh_fg(canvas, app);
}

void docking_draw(Canvas* canvas, App* app) {
    DockGame* g = &app->s.dock;
    const Level* lv = &levels[g->level];
    char buf[40];
    View v = {g->y, g->z, g->range, tanf(g->yaw * DEGF), tanf(g->pitch * DEGF), cosf(g->roll * DEGF), sinf(g->roll * DEGF)};
    if(absf(g->yaw) > 80.0f) v.cyaw = g->yaw > 0 ? 6.0f : -6.0f;
    if(absf(g->pitch) > 80.0f) v.cpitch = g->pitch > 0 ? 6.0f : -6.0f;

    hh_fg(canvas, app);
    // Etoiles : elles glissent quand la capsule tourne
    for(int32_t i = 0; i < 24; i++) {
        int32_t x = (((g->star_x[i] - (int32_t)(g->yaw * 2.6f)) % 256) + 256) % 256;
        int32_t y = (((g->star_y[i] + (int32_t)(g->pitch * 2.6f)) % 128) + 128) % 128;
        if(x < HH_W && y >= 8 && y < 56) canvas_draw_dot(canvas, x, y);
    }
    // Horizon terrestre : il penche avec le roulis et monte ou descend avec le tangage
    for(int32_t x = 0; x < HH_W; x += 1) {
        int32_t h = 51 + (int32_t)(g->pitch * 0.5f) - (int32_t)((x - 64) * v.sroll) - (int32_t)((x - 64) * (x - 64) / 900);
        if(h < 40) h = 40;
        for(int32_t y = h; y < 56; y++) {
            if(y == h || hh_bayer(x, y) < 60) canvas_draw_dot(canvas, x, y);
        }
    }

    draw_station(canvas, &v);

    // Reticule fixe de la camera
    canvas_draw_line(canvas, CX - 9, CY, CX - 4, CY);
    canvas_draw_line(canvas, CX + 4, CY, CX + 9, CY);
    canvas_draw_line(canvas, CX, CY - 9, CX, CY - 4);
    canvas_draw_line(canvas, CX, CY + 4, CX, CY + 9);

    // Fleche au bord de l'ecran si le port est hors champ
    int32_t px, py;
    project(&v, 0, 0, 0, &px, &py);
    if(px < 2 || px > HH_W - 3 || py < 10 || py > 53) {
        int32_t ex = px < 4 ? 4 : px > HH_W - 5 ? HH_W - 5 : px;
        int32_t ey = py < 12 ? 12 : py > 51 ? 51 : py;
        if((app->ticks / 4) % 2) canvas_draw_disc(canvas, ex, ey, 2);
        canvas_draw_circle(canvas, ex, ey, 3);
    }

    // Jet du propulseur : un petit triangle du cote d'ou part le gaz
    if(g->puff_t) {
        int32_t x = CX, y = CY;
        if(g->puff_dir == InputKeyRight) x = CX - 16;
        if(g->puff_dir == InputKeyLeft) x = CX + 16;
        if(g->puff_dir == InputKeyUp) y = CY + 16;
        if(g->puff_dir == InputKeyDown) y = CY - 16;
        canvas_draw_disc(canvas, x, y, g->puff_t > 1 ? 2 : 1);
    }

    // Bandeau du haut : distance, vitesse d'approche, groupe de commandes
    static const char* const modes[3] = {"MOVE", "TURN", "FWD"};
    hh_fg(canvas, app);
    canvas_draw_box(canvas, 0, 0, HH_W, 8);
    hh_bg(canvas, app);
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(buf, sizeof(buf), "%.1fm", (double)g->range);
    canvas_draw_str(canvas, 1, 7, buf);
    float closing = absf(g->vr) < 0.005f ? 0.0f : -g->vr; // negatif = on se rapproche
    snprintf(buf, sizeof(buf), "%+.2fm/s", (double)closing);
    canvas_draw_str(canvas, 40, 7, buf);
    if(g->fuel >= 0) {
        snprintf(buf, sizeof(buf), "F%d", g->fuel);
        canvas_draw_str(canvas, 84, 7, buf);
    }
    // Groupe de commandes, en clair sur le bandeau
    int32_t mw = canvas_string_width(canvas, modes[g->ctl]) + 3;
    canvas_draw_box(canvas, HH_W - mw, 0, mw, 8);
    hh_fg(canvas, app);
    canvas_draw_str(canvas, HH_W - mw + 2, 7, modes[g->ctl]);

    // Six voyants : approche, Y, Z, roulis, tangage, lacet (plein = dans la tolerance)
    bool ok[6] = {
        g->vr <= lv->max_vr && g->vr > -0.01f,
        absf(g->y) <= lv->tol_pos && absf(g->vy) <= MAX_LATERAL_V,
        absf(g->z) <= lv->tol_pos && absf(g->vz) <= MAX_LATERAL_V,
        absf(g->roll) <= lv->tol_ang && absf(g->wr) <= MAX_SPIN,
        absf(g->pitch) <= lv->tol_ang && absf(g->wp) <= MAX_SPIN,
        absf(g->yaw) <= lv->tol_ang && absf(g->wy) <= MAX_SPIN,
    };
    for(int32_t i = 0; i < 6; i++) {
        int32_t x = HH_W - 30 + i * 5;
        hh_bg(canvas, app);
        canvas_draw_box(canvas, x - 1, 9, 6, 6);
        hh_fg(canvas, app);
        if(ok[i]) {
            canvas_draw_box(canvas, x, 10, 4, 4);
        } else {
            canvas_draw_frame(canvas, x, 10, 4, 4);
        }
    }

    // Ligne du bas : les valeurs du groupe de commandes en cours, et leurs vitesses
    if(g->ctl == 0) {
        snprintf(
            buf,
            sizeof(buf),
            "Y%+.2f Z%+.2f %+ld/%+ldcm/s",
            (double)g->y,
            (double)g->z,
            (long)lroundf(g->vy * 100.0f),
            (long)lroundf(g->vz * 100.0f));
    } else if(g->ctl == 1) {
        snprintf(buf, sizeof(buf), "P%+.1f Y%+.1f  %+.1f/%+.1f d/s", (double)g->pitch, (double)g->yaw, (double)g->wp, (double)g->wy);
    } else {
        snprintf(buf, sizeof(buf), "ROLL%+.1f %+.1fd/s", (double)g->roll, (double)g->wr);
    }
    hh_bg(canvas, app);
    canvas_draw_box(canvas, 0, 56, HH_W, 8);
    hh_fg(canvas, app);
    canvas_draw_str(canvas, 1, 63, buf);

    // Aide au debut, resultat a la fin
    if(!g->result && g->ticks < 80) {
        banner(canvas, app, 20, "OK: MOVE / TURN / FWD", FontSecondary);
        banner(canvas, app, 33, "Arrows: thruster pulses", FontSecondary);
    } else if(g->result == 1) {
        banner(canvas, app, 14, "DOCKED!", FontPrimary);
        snprintf(buf, sizeof(buf), "%lus  %u pulses", (unsigned long)(g->ticks * DT), (unsigned)g->pulses);
        banner(canvas, app, 27, buf, FontSecondary);
        snprintf(buf, sizeof(buf), "Score %u  best %u", (unsigned)g->score, (unsigned)app->dock_best[g->level]);
        banner(canvas, app, 40, buf, FontSecondary);
    } else if(g->result == 2) {
        banner(canvas, app, 14, "DOCKING FAILED", FontPrimary);
        banner(canvas, app, 27, g->reason, FontSecondary);
        banner(canvas, app, 40, "OK: try again", FontSecondary);
    }
}
