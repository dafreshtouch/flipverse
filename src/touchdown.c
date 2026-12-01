/*
 * Flipverse - src/touchdown.c
 * Utilise par : Touchdown
 *
 * Un jeu d'atterrissage vu du cockpit : approche finale d'un avion leger, piste en
 * perspective, horizon qui s'incline, indicateur de pente PAPI, vent de travers et rafales.
 * Haut : pousser (piquer), Bas : tirer (cabrer), Gauche / Droite : incliner ; sous 30 ft
 * les fleches deviennent le palonnier, pour aligner l'avion sur l'axe avant de toucher.
 * La note tient compte de la vitesse verticale, du point de toucher, de l'axe et de
 * l'alignement. Les meilleurs scores sont gardes dans touchdown.bin.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>
#include <stdlib.h>

#define LAND_MAGIC 0x54445731 // "TDW1"
#define RAD        (3.14159265f / 180.0f)
#define G0         9.80665f
#define KT         0.514444f // m/s
#define FT         0.3048f
#define DT         (HH_TICK_MS / 1000.0f)

#define V_REF       (65.0f * KT)
#define V_STALL     (47.0f * KT)
#define RWY_WIDTH   30.0f
#define PAPI_X      300.0f
#define FLARE_H     (30.0f * FT)
#define EYE         1.5f
#define FOCAL       180.0f
#define HORIZON_Y   34

enum {
    KeyUp,
    KeyDown,
    KeyRight,
    KeyLeft,
    KeyOk,
};

enum {
    EndLanded,
    EndShort,
    EndLong,
    EndSide,
    EndHard,
    EndSideways,
    EndOverrun,
    EndGoAround,
    EndStall,
};

static const char* const end_text[] = {
    "", "Landed short", "Landed long", "Off the side", "Hard landing", "Landed sideways", "Overran the end",
    "Go around", "Stalled",
};

static const char* const level_names[] = {"CALM", "CROSSWIND", "GUSTY", "SHORT FIELD"};

void touchdown_prefs_init(App* app) {
    prefs_open(app, "touchdown.bin", LAND_MAGIC, sizeof(LandPrefs));
}

static uint8_t level_of(const App* app) {
    return (uint8_t)(app->mode - ModeLandCalm);
}

static float runway_length(const App* app) {
    return level_of(app) == 3 ? 550.0f : 1200.0f;
}

static float frand(void) {
    return (float)(rand() % 2001 - 1000) / 1000.0f; // -1..1
}

/* ---------- Debut d'une approche ---------- */

static void start(App* app) {
    LandState* s = &app->s.land;
    uint8_t level = level_of(app);
    bool keys[5];
    memcpy(keys, s->keys, sizeof(keys));
    memset(s, 0, sizeof(LandState));
    memcpy(s->keys, keys, sizeof(keys));
    s->phase = 1;
    s->x = -1200.0f;
    s->h = 15.0f + 1200.0f * tanf(3.0f * RAD) + frand() * 10.0f;
    s->y = frand() * 35.0f;
    s->heading = frand() * 4.0f;
    s->v = V_REF + frand() * 3.0f;
    s->gamma = s->gamma_cmd = -3.0f;
    float side = frand() < 0.0f ? -1.0f : 1.0f;
    if(level == 1) {
        s->wind_x = -2.0f;
        s->wind_y = side * 12.0f * KT;
    } else if(level == 2) {
        s->wind_x = -3.0f;
        s->wind_y = side * 10.0f * KT;
    } else if(level == 3) {
        s->wind_x = -5.0f * KT;
    }
}

/* ---------- Vol ---------- */

static void finish(App* app, uint8_t reason) {
    LandState* s = &app->s.land;
    LandPrefs* c = &app->cfg.land;
    s->phase = 2;
    s->reason = reason;
    s->score = 0;
    if(reason == EndLanded) {
        // Note sur 1000 : douceur, zone de toucher, axe, alignement
        float vs = (float)s->vs_fpm;
        float soft = vs <= 120.0f ? 400.0f : vs >= 700.0f ? 0.0f : 400.0f * (700.0f - vs) / 580.0f;
        float tx = s->touch_x;
        float zone = tx >= 150.0f && tx <= 450.0f ? 250.0f : tx < 150.0f ? 250.0f * tx / 150.0f : 250.0f - (tx - 450.0f) * 0.5f;
        if(zone < 0.0f) zone = 0.0f;
        float off = fabsf((float)s->touch_y);
        float axis = off <= 1.0f ? 200.0f : off >= 10.0f ? 0.0f : 200.0f * (10.0f - off) / 9.0f;
        float al = fabsf((float)s->touch_heading);
        float align = al <= 1.0f ? 150.0f : al >= 8.0f ? 0.0f : 150.0f * (8.0f - al) / 7.0f;
        s->score = (int16_t)lroundf(soft + zone + axis + align);
        if(s->v > V_REF + 10.0f * KT) s->score -= 100; // trop vite : on flotte
        if(s->score < 0) s->score = 0;
        uint8_t level = level_of(app);
        if(s->score > c->best[level]) c->best[level] = (uint16_t)s->score;
        c->landings++;
        prefs_touch(app);
        hh_beep(app, s->score >= 700 ? 1320.0f : 660.0f, 150);
        hh_led(app, HhLedGreen);
    } else if(reason != EndGoAround) {
        hh_beep(app, 110.0f, 600);
        hh_vibro(app);
        hh_led(app, HhLedRed);
    }
}

static void fly(App* app) {
    LandState* s = &app->s.land;
    uint8_t level = level_of(app);
    s->t++;

    // Commandes : profondeur (pente), gauchissement ou palonnier
    if(s->keys[KeyUp]) s->gamma_cmd -= 2.0f * DT;
    if(s->keys[KeyDown]) s->gamma_cmd += 2.0f * DT;
    if(s->gamma_cmd < -10.0f) s->gamma_cmd = -10.0f;
    if(s->gamma_cmd > 8.0f) s->gamma_cmd = 8.0f;
    s->flare = s->h < FLARE_H;
    float roll_in = (s->keys[KeyRight] ? 1.0f : 0.0f) - (s->keys[KeyLeft] ? 1.0f : 0.0f);
    if(s->flare) {
        s->heading += roll_in * 6.0f * DT; // palonnier : le nez tourne, la trajectoire suit lentement
        s->bank -= s->bank * 2.0f * DT;
    } else if(roll_in != 0.0f) {
        s->bank += roll_in * 25.0f * DT;
    } else {
        s->bank -= (s->bank > 0.0f ? 1.0f : -1.0f) * fminf(fabsf(s->bank), 10.0f * DT);
    }
    if(s->bank > 30.0f) s->bank = 30.0f;
    if(s->bank < -30.0f) s->bank = -30.0f;

    // Turbulence et rafales
    if(level == 2) {
        s->gust += (frand() * 1.5f - s->gust * 0.05f);
        s->bank += frand() * 1.2f;
        s->gamma_cmd += frand() * 0.12f;
    } else if(level == 1) {
        s->bank += frand() * 0.3f;
    }

    // Plein reduit sous 30 ft : l'avion ralentit dans l'arrondi
    if(s->flare && !s->power_idle) {
        s->power_idle = true;
        hh_beep(app, 990.0f, 60);
    }
    float gamma_eq = s->power_idle ? -7.0f : -3.0f;
    bool stalled = s->v < V_STALL;
    if(stalled) s->gamma_cmd -= 4.0f * DT;
    s->gamma += (s->gamma_cmd - s->gamma) * 2.0f * DT;
    s->v += (G0 * (sinf(gamma_eq * RAD) - sinf(s->gamma * RAD)) - 0.05f * (s->v - V_REF)) * DT;
    if(s->v < 15.0f) s->v = 15.0f;

    // Trajectoire : virage par l'inclinaison, vent
    if(!s->flare) s->heading += G0 * tanf(s->bank * RAD) / s->v / RAD * DT;
    float wind_y = s->wind_y * (1.0f + s->gust * 0.08f);
    float horiz = s->v * cosf(s->gamma * RAD);
    s->x += (horiz * cosf(s->heading * RAD) + s->wind_x) * DT;
    s->y += (horiz * sinf(s->heading * RAD) + wind_y) * DT;
    float vs = s->v * sinf(s->gamma * RAD);
    s->h += vs * DT;

    if(s->h > 450.0f || (s->x > runway_length(app) + 200.0f && s->h > 0.0f)) {
        finish(app, EndGoAround);
        return;
    }
    if(s->h > 0.0f) return;

    // Contact
    s->h = 0.0f;
    s->vs_fpm = (int16_t)lroundf(-vs / FT * 60.0f);
    s->touch_x = (int16_t)lroundf(s->x);
    s->touch_y = (int16_t)lroundf(s->y);
    s->touch_heading = (int8_t)lroundf(s->heading);
    float length = runway_length(app);
    if(s->x < 0.0f) {
        finish(app, EndShort);
    } else if(s->x > length) {
        finish(app, EndLong);
    } else if(fabsf(s->y) > RWY_WIDTH / 2.0f) {
        finish(app, EndSide);
    } else if(stalled && s->vs_fpm > 600) {
        finish(app, EndStall);
    } else if(s->vs_fpm > 900) {
        finish(app, EndHard);
    } else if(fabsf(s->heading) > 12.0f) {
        finish(app, EndSideways);
    } else {
        // Roulage freine : 2,5 m/s2
        float gs = s->v + s->wind_x;
        if(s->x + gs * gs / 5.0f > length) {
            finish(app, EndOverrun);
        } else {
            finish(app, EndLanded);
        }
    }
}

/* ---------- Dessin en perspective ---------- */

typedef struct {
    float x, y, z; // camera
    float cy, sy, cp, sp, cr, sr; // cosinus et sinus du cap, de l'assiette, de l'inclinaison
} Camera;

static void camera_of(const LandState* s, Camera* cam) {
    cam->x = s->x;
    cam->y = s->y;
    cam->z = s->h + EYE;
    float pitch = (s->gamma + 2.0f + (s->flare ? 3.0f : 0.0f)) * RAD; // le nez est au-dessus de la trajectoire
    cam->cy = cosf(s->heading * RAD);
    cam->sy = sinf(s->heading * RAD);
    cam->cp = cosf(pitch);
    cam->sp = sinf(pitch);
    cam->cr = cosf(s->bank * RAD);
    cam->sr = sinf(s->bank * RAD);
}

// Point du monde dans le repere de la camera : avant, droite, haut
static void to_camera(const Camera* c, float X, float Y, float Z, float* f, float* r, float* u) {
    float dx = X - c->x, dy = Y - c->y, dz = Z - c->z;
    float f1 = dx * c->cy + dy * c->sy;
    float r1 = -dx * c->sy + dy * c->cy;
    float f2 = f1 * c->cp + dz * c->sp;
    float u2 = dz * c->cp - f1 * c->sp;
    *f = f2;
    *r = r1 * c->cr - u2 * c->sr;
    *u = u2 * c->cr + r1 * c->sr;
}

static bool project(const Camera* c, float X, float Y, float Z, int32_t* sx, int32_t* sy) {
    float f, r, u;
    to_camera(c, X, Y, Z, &f, &r, &u);
    if(f < 1.0f) return false;
    float px = 64.0f + FOCAL * r / f, py = HORIZON_Y - FOCAL * u / f;
    if(px < -500.0f || px > 600.0f || py < -500.0f || py > 600.0f) return false;
    *sx = (int32_t)lroundf(px);
    *sy = (int32_t)lroundf(py);
    return true;
}

// Segment du monde, coupe au plan proche de la camera
static void line3d(Canvas* canvas, const Camera* c, float x0, float y0, float x1, float y1) {
    float f0, r0, u0, f1, r1, u1;
    const float near = 2.0f;
    to_camera(c, x0, y0, 0.0f, &f0, &r0, &u0);
    to_camera(c, x1, y1, 0.0f, &f1, &r1, &u1);
    if(f0 < near && f1 < near) return;
    if(f0 < near || f1 < near) {
        float k = (near - f0) / (f1 - f0);
        float xm = x0 + (x1 - x0) * k, ym = y0 + (y1 - y0) * k;
        if(f0 < near) {
            x0 = xm;
            y0 = ym;
        } else {
            x1 = xm;
            y1 = ym;
        }
    }
    int32_t ax, ay, bx, by;
    if(project(c, x0, y0, 0.0f, &ax, &ay) && project(c, x1, y1, 0.0f, &bx, &by)) {
        canvas_draw_line(canvas, ax, ay, bx, by);
    }
}

static void draw_horizon(Canvas* canvas, const Camera* c) {
    // Deux directions horizontales lointaines, de part et d'autre du cap
    int32_t pts[2][2];
    for(uint8_t i = 0; i < 2; i++) {
        float a = (i ? 40.0f : -40.0f) * RAD;
        float f = cosf(a) * c->cp;
        float u2 = -cosf(a) * c->sp;
        float r = sinf(a) * c->cr - u2 * c->sr;
        float u = u2 * c->cr + sinf(a) * c->sr;
        pts[i][0] = (int32_t)lroundf(64.0f + FOCAL * r / f);
        pts[i][1] = (int32_t)lroundf(HORIZON_Y - FOCAL * u / f);
    }
    // Prolonge la ligne jusqu'aux bords de l'ecran
    float dx = (float)(pts[1][0] - pts[0][0]), dy = (float)(pts[1][1] - pts[0][1]);
    if(fabsf(dx) < 1.0f) return;
    float slope = dy / dx;
    int32_t yl = (int32_t)lroundf(pts[0][1] + slope * (0 - pts[0][0]));
    int32_t yr = (int32_t)lroundf(pts[0][1] + slope * (127 - pts[0][0]));
    canvas_draw_line(canvas, 0, yl, 127, yr);
}

static void draw_world(Canvas* canvas, App* app) {
    LandState* s = &app->s.land;
    Camera cam;
    camera_of(s, &cam);
    float length = runway_length(app);
    const float w = RWY_WIDTH / 2.0f;

    draw_horizon(canvas, &cam);

    // Champs autour de la piste : une grille de points qui defile
    for(int32_t gx = -1500; gx <= 2000; gx += 250) {
        for(int32_t gy = -900; gy <= 900; gy += 300) {
            int32_t sx, sy;
            if(project(&cam, (float)gx, (float)gy, 0.0f, &sx, &sy) && sx >= 0 && sx < HH_W && sy >= 0 && sy < HH_H) {
                canvas_draw_dot(canvas, sx, sy);
            }
        }
    }

    // La piste : bords, seuil, axe, marques de visee
    line3d(canvas, &cam, 0, -w, length, -w);
    line3d(canvas, &cam, 0, w, length, w);
    line3d(canvas, &cam, 0, -w, 0, w);
    line3d(canvas, &cam, length, -w, length, w);
    for(int32_t i = 0; i < 4; i++) {
        float yy = -w + 3.0f + i * 3.0f;
        line3d(canvas, &cam, 6, yy, 36, yy);
        line3d(canvas, &cam, 6, -yy, 36, -yy);
    }
    for(float xx = 60.0f; xx < length - 30.0f; xx += 60.0f) line3d(canvas, &cam, xx, 0, xx + 30.0f, 0);
    if(length > 600.0f) {
        line3d(canvas, &cam, 280, -8, 330, -8);
        line3d(canvas, &cam, 280, 8, 330, 8);
        line3d(canvas, &cam, 280, -5, 330, -5);
        line3d(canvas, &cam, 280, 5, 330, 5);
    }
}

// Angle de vue du PAPI : feu blanc au-dessus de son seuil, rouge en dessous
static void papi(const LandState* s, bool white[4]) {
    static const float limits[4] = {3.5f, 3.1667f, 2.8333f, 2.5f}; // du plus pres de la piste au plus loin
    float dist = PAPI_X - s->x;
    float angle = dist > 1.0f ? atanf((s->h + EYE) / dist) / RAD : 90.0f;
    for(uint8_t i = 0; i < 4; i++) white[i] = angle > limits[i];
}

static void draw_hud(Canvas* canvas, App* app) {
    LandState* s = &app->s.land;
    char buf[24];
    canvas_set_font(canvas, FontBatteryPercent);
    // PAPI en haut, du feu le plus loin de la piste au plus pres (vu de la gauche)
    bool white[4];
    papi(s, white);
    for(uint8_t i = 0; i < 4; i++) {
        int32_t x = 52 + i * 8;
        if(white[3 - i]) {
            canvas_draw_disc(canvas, x, 4, 2);
        } else {
            canvas_draw_circle(canvas, x, 4, 2);
        }
    }
    snprintf(buf, sizeof(buf), "%ld", lroundf(s->v / KT));
    canvas_draw_str(canvas, 1, 6, buf);
    canvas_draw_str(canvas, 1, 12, "KT");
    snprintf(buf, sizeof(buf), "%ld", lroundf(s->h / FT));
    canvas_draw_str_aligned(canvas, 127, 6, AlignRight, AlignBottom, buf);
    canvas_draw_str_aligned(canvas, 127, 12, AlignRight, AlignBottom, "FT");
    float vs = s->v * sinf(s->gamma * RAD) / FT * 60.0f;
    snprintf(buf, sizeof(buf), "%+ld fpm", lroundf(vs / 10.0f) * 10);
    canvas_draw_str(canvas, 1, 63, buf);
    if(s->wind_y != 0.0f) {
        snprintf(buf, sizeof(buf), "wind %ld kt %s", lroundf(fabsf(s->wind_y) / KT), s->wind_y > 0.0f ? "->" : "<-");
        canvas_draw_str_aligned(canvas, 127, 63, AlignRight, AlignBottom, buf);
    }
    if(s->v < V_STALL && (s->t / 3) % 2 == 0) {
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str_aligned(canvas, 64, 22, AlignCenter, AlignBottom, "STALL");
    } else if(s->flare) {
        canvas_draw_str_aligned(canvas, 64, 56, AlignCenter, AlignBottom, "FLARE - </>: RUDDER");
    }
    // Maquette de l'avion : fixe au centre de l'ecran
    canvas_draw_line(canvas, 54, HORIZON_Y, 60, HORIZON_Y);
    canvas_draw_line(canvas, 68, HORIZON_Y, 74, HORIZON_Y);
    canvas_draw_dot(canvas, 64, HORIZON_Y);
}

static void draw_briefing(Canvas* canvas, App* app) {
    char buf[32];
    uint8_t level = level_of(app);
    snprintf(buf, sizeof(buf), "best %u", app->cfg.land.best[level]);
    tools_header(canvas, app, level_names[level], buf);
    static const char* const winds[] = {
        "No wind. Fly the PAPI", "12 kt crosswind", "10 kt crosswind, gusts", "550 m runway: stop on it",
    };
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 21, winds[level]);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 2, 30, "Down: pull    Up: push");
    canvas_draw_str(canvas, 2, 37, "Left/Right: bank");
    canvas_draw_str(canvas, 2, 44, "Below 30 ft: rudder");
    canvas_draw_str(canvas, 2, 51, "PAPI: 2 white 2 red");
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 64, 63, AlignCenter, AlignBottom, "OK: fly");
}

static void draw_result(Canvas* canvas, App* app) {
    LandState* s = &app->s.land;
    char buf[40];
    uint8_t level = level_of(app);
    snprintf(buf, sizeof(buf), "best %u", app->cfg.land.best[level]);
    tools_header(canvas, app, s->reason == EndLanded ? "TOUCHDOWN" : s->reason == EndGoAround ? "GO AROUND" : "CRASH", buf);
    if(s->reason == EndLanded) {
        const char* grade = s->score >= 900 ? "GREASER" : s->score >= 700 ? "GOOD" : s->score >= 500 ? "FIRM" : "OUCH";
        hh_big_text(canvas, 2, 14, grade, 2);
        snprintf(buf, sizeof(buf), "%d", s->score);
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str_aligned(canvas, 126, 27, AlignRight, AlignBottom, buf);
    } else {
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str(canvas, 2, 24, end_text[s->reason]);
    }
    canvas_set_font(canvas, FontSecondary);
    if(s->reason != EndGoAround) {
        snprintf(buf, sizeof(buf), "Sink rate %d fpm", s->vs_fpm);
        canvas_draw_str(canvas, 2, 38, buf);
        snprintf(buf, sizeof(buf), "Touched %d m, %d m %s", s->touch_x, s->touch_y < 0 ? -s->touch_y : s->touch_y,
                 s->touch_y < 0 ? "left" : "right");
        canvas_draw_str(canvas, 2, 47, buf);
        snprintf(buf, sizeof(buf), "Nose %d deg off the axis", s->touch_heading < 0 ? -s->touch_heading : s->touch_heading);
        canvas_draw_str(canvas, 2, 56, buf);
    } else {
        canvas_draw_str(canvas, 2, 40, "Too high or too far:");
        canvas_draw_str(canvas, 2, 49, "power up and try again.");
    }
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str_aligned(canvas, 64, 63, AlignCenter, AlignBottom, "OK: again   Back: menu");
}

/* ---------- Module ---------- */

void touchdown_enter(App* app) {
    app->s.land.phase = 0;
}

void touchdown_tick(App* app) {
    LandState* s = &app->s.land;
    if(s->phase == 1) {
        fly(app);
        // Le PAPI sur la LED : vert sur la pente, rouge trop bas
        if(s->phase == 1) {
            bool white[4];
            papi(s, white);
            uint8_t whites = (uint8_t)(white[0] + white[1] + white[2] + white[3]);
            hh_led(app, whites == 2 ? HhLedGreen : whites < 2 ? HhLedRed : HhLedOff);
        }
    }
}

void touchdown_draw(Canvas* canvas, App* app) {
    LandState* s = &app->s.land;
    hh_fg(canvas, app);
    if(s->phase == 0) {
        draw_briefing(canvas, app);
    } else if(s->phase == 1) {
        draw_world(canvas, app);
        draw_hud(canvas, app);
    } else {
        draw_result(canvas, app);
    }
}

void touchdown_input(App* app, InputKey key, InputType type) {
    LandState* s = &app->s.land;
    int8_t k = key == InputKeyUp ? KeyUp : key == InputKeyDown ? KeyDown : key == InputKeyRight ? KeyRight :
               key == InputKeyLeft ? KeyLeft : key == InputKeyOk ? KeyOk : -1;
    if(k < 0) return;
    if(type == InputTypePress) s->keys[k] = true;
    if(type == InputTypeRelease) s->keys[k] = false;
    if(key == InputKeyOk && type == InputTypeShort) {
        if(s->phase == 1) {
            finish(app, EndGoAround);
        } else {
            hh_led(app, HhLedOff);
            start(app);
        }
    }
}
