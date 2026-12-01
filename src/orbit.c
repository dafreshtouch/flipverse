/*
 * Flipverse - src/orbit.c
 * Utilise par : Space Shuttle
 *
 * Orbit lab, trois calculateurs de mecanique spatiale :
 * - Orbit : orbite circulaire a une altitude donnee autour de la Terre, de la Lune ou de Mars :
 *   periode, vitesse, vitesse de liberation, tours par jour, decalage de la trace au sol ;
 * - Hohmann : transfert entre deux orbites circulaires : deux poussees et duree du trajet ;
 * - Rocket : equation de Tsiolkovski, delta-v d'une fusee a un etage.
 * Haut / Bas : champ ; Gauche / Droite : valeur (maintenir pour aller plus vite).
 * Les choix sont gardes dans tools.bin.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

#define G0 9.80665f // m/s2, pesanteur standard (impulsion specifique)

typedef struct {
    const char* name;
    float mu; // km3/s2
    float radius; // km, equatorial
    float day_s; // jour sideral, secondes
    uint16_t max_alt; // km
} Body;

static const Body bodies[3] = {
    {"Earth", 398600.4418f, 6378.137f, 86164.1f, 60000},
    {"Moon", 4902.80f, 1737.4f, 2360591.5f, 20000},
    {"Mars", 42828.37f, 3396.2f, 88642.7f, 30000},
};

/* ---------- Petits outils ---------- */

// Pas d'un reglage d'altitude : fin en bas, grossier en haut, plus vite si on maintient
static int32_t alt_step(int32_t alt, InputType type) {
    int32_t s = alt < 1000 ? 10 : alt < 10000 ? 100 : 500;
    return type == InputTypeRepeat ? s * 5 : s;
}

static int32_t clamp(int32_t v, int32_t lo, int32_t hi) {
    return v < lo ? lo : v > hi ? hi : v;
}

static void fmt_duration(char* out, size_t size, float seconds) {
    long s = lroundf(seconds);
    if(s >= 86400 * 2) {
        snprintf(out, size, "%ldd %02ldh", s / 86400, s / 3600 % 24);
    } else if(s >= 3600) {
        snprintf(out, size, "%ldh%02ldm%02lds", s / 3600, s / 60 % 60, s % 60);
    } else {
        snprintf(out, size, "%ldm%02lds", s / 60, s % 60);
    }
}

static void fmt_kms(char* out, size_t size, float kms) {
    char n[10];
    tools_fixed(n, sizeof(n), kms, kms < 10.0f ? 2 : 1);
    snprintf(out, size, "%s km/s", n);
}

static void fmt_alt(char* out, size_t size, uint16_t km) {
    if(km >= 1000) snprintf(out, size, "%u %03u km", km / 1000u, km % 1000u);
    else snprintf(out, size, "%u km", km);
}

/* =====================================================================
 * Orbit
 * ===================================================================== */

static void draw_orbit(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    const Body* b = &bodies[tb->orbit_body % 3];
    char buf[48], val[24], a[16];
    tools_header(canvas, app, "ORBIT", "circular");
    tools_field(canvas, app, 0, 11, 50, "", b->name, t->field == 0);
    fmt_alt(val, sizeof(val), tb->orbit_alt);
    tools_field(canvas, app, 52, 11, 76, "Alt", val, t->field == 1);

    float r = b->radius + tb->orbit_alt;
    float period = 6.2831853f * sqrtf(r * r * r / b->mu);
    float v = sqrtf(b->mu / r);
    fmt_duration(a, sizeof(a), period);
    snprintf(buf, sizeof(buf), "Period %s", a);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 1, 32, buf);
    canvas_set_font(canvas, FontSecondary);
    fmt_kms(a, sizeof(a), v);
    snprintf(buf, sizeof(buf), "Speed %s", a);
    canvas_draw_str(canvas, 1, 42, buf);
    fmt_kms(a, sizeof(a), v * 1.41421356f);
    snprintf(buf, sizeof(buf), "Escape %s", a);
    canvas_draw_str(canvas, 1, 51, buf);
    float per_day = 86400.0f / period;
    if(fabsf(period - b->day_s) < 120.0f) {
        snprintf(buf, sizeof(buf), "Stationary: stays over one spot");
    } else if(per_day >= 1.0f) {
        tools_fixed(a, sizeof(a), per_day, 1);
        // La planete tourne sous l'orbite pendant une periode : la trace se decale vers l'ouest
        snprintf(buf, sizeof(buf), "%s turns/day, track %ld", a, lroundf(360.0f * period / b->day_s));
    } else {
        tools_fixed(a, sizeof(a), period / 86400.0f, 1);
        snprintf(buf, sizeof(buf), "One turn takes %s days", a);
    }
    canvas_draw_str(canvas, 1, 60, buf);
    if(per_day >= 1.0f && fabsf(period - b->day_s) >= 120.0f) {
        int32_t x = tools_degree_mark(canvas, 1 + canvas_string_width(canvas, buf) + 1, 60, 6);
        canvas_draw_str(canvas, x + 1, 60, "W");
    }
}

static void orbit_keys(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(key == InputKeyUp || key == InputKeyDown || key == InputKeyOk) t->field = (uint8_t)(!t->field);
    int32_t dir = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!dir) return;
    if(t->field == 0) {
        tb->orbit_body = (uint8_t)((tb->orbit_body + 3 + dir) % 3);
        tb->orbit_alt = (uint16_t)clamp(tb->orbit_alt, 10, bodies[tb->orbit_body].max_alt);
    } else {
        int32_t alt = tb->orbit_alt;
        tb->orbit_alt = (uint16_t)clamp(alt + dir * alt_step(dir > 0 ? alt : alt - 1, type), 10, bodies[tb->orbit_body].max_alt);
    }
}

/* =====================================================================
 * Hohmann
 * ===================================================================== */

static void draw_hohmann(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    const Body* b = &bodies[tb->hoh_body % 3];
    char buf[48], val[24], a[16];
    tools_header(canvas, app, "HOHMANN", "transfer");
    tools_field(canvas, app, 0, 11, HH_W, "Around", b->name, t->field == 0);
    fmt_alt(val, sizeof(val), tb->hoh_from);
    tools_field(canvas, app, 0, 20, 63, "From", val, t->field == 1);
    fmt_alt(val, sizeof(val), tb->hoh_to);
    tools_field(canvas, app, 64, 20, 64, "To", val, t->field == 2);

    float r1 = b->radius + tb->hoh_from, r2 = b->radius + tb->hoh_to;
    float at = (r1 + r2) / 2.0f;
    float v1 = sqrtf(b->mu / r1), v2 = sqrtf(b->mu / r2);
    float vp = sqrtf(b->mu * (2.0f / r1 - 1.0f / at)), va = sqrtf(b->mu * (2.0f / r2 - 1.0f / at));
    float dv1 = fabsf(vp - v1), dv2 = fabsf(v2 - va);
    fmt_kms(a, sizeof(a), dv1);
    snprintf(buf, sizeof(buf), "Burn 1  %s", a);
    canvas_draw_str(canvas, 1, 37, buf);
    fmt_kms(a, sizeof(a), dv2);
    snprintf(buf, sizeof(buf), "Burn 2  %s", a);
    canvas_draw_str(canvas, 1, 45, buf);
    fmt_kms(a, sizeof(a), dv1 + dv2);
    snprintf(buf, sizeof(buf), "Total %s", a);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 1, 55, buf);
    canvas_set_font(canvas, FontSecondary);
    fmt_duration(a, sizeof(a), 3.14159265f * sqrtf(at * at * at / b->mu));
    snprintf(buf, sizeof(buf), "Coast %s", a);
    canvas_draw_str(canvas, 1, 64, buf);

    // Les deux cercles et la demi-ellipse de transfert
    int32_t cx = 108, cy = 46;
    float rmax = r1 > r2 ? r1 : r2, k = 15.0f / rmax;
    canvas_draw_disc(canvas, cx, cy, b->radius * k > 1.0f ? (int32_t)(b->radius * k) : 1);
    for(int32_t i = 0; i < 48; i += 2) {
        float ang = i * 6.2831853f / 48.0f;
        canvas_draw_dot(canvas, cx + (int32_t)lroundf(cosf(ang) * r1 * k), cy + (int32_t)lroundf(sinf(ang) * r1 * k));
        canvas_draw_dot(canvas, cx + (int32_t)lroundf(cosf(ang) * r2 * k), cy + (int32_t)lroundf(sinf(ang) * r2 * k));
    }
    float e = (r2 - r1) / (r2 + r1);
    for(int32_t i = 0; i <= 24; i++) {
        float nu = i * 3.14159265f / 24.0f; // de la premiere poussee a l'arrivee
        float r = at * (1.0f - e * e) / (1.0f + e * cosf(nu));
        canvas_draw_dot(canvas, cx + (int32_t)lroundf(cosf(nu) * r * k), cy - (int32_t)lroundf(sinf(nu) * r * k));
    }
}

static void hohmann_keys(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(key == InputKeyUp) t->field = (uint8_t)((t->field + 2) % 3);
    if(key == InputKeyDown || key == InputKeyOk) t->field = (uint8_t)((t->field + 1) % 3);
    int32_t dir = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!dir) return;
    int32_t max = bodies[tb->hoh_body % 3].max_alt;
    if(t->field == 0) {
        tb->hoh_body = (uint8_t)((tb->hoh_body + 3 + dir) % 3);
        max = bodies[tb->hoh_body].max_alt;
        tb->hoh_from = (uint16_t)clamp(tb->hoh_from, 10, max);
        tb->hoh_to = (uint16_t)clamp(tb->hoh_to, 10, max);
    } else {
        uint16_t* alt = t->field == 1 ? &tb->hoh_from : &tb->hoh_to;
        int32_t v = *alt;
        *alt = (uint16_t)clamp(v + dir * alt_step(dir > 0 ? v : v - 1, type), 10, max);
    }
}

/* =====================================================================
 * Rocket : equation de Tsiolkovski
 * ===================================================================== */

static void draw_rocket(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    char buf[48], val[24], a[16];
    tools_header(canvas, app, "ROCKET", "one stage");
    snprintf(val, sizeof(val), "%u s", tb->rocket_isp);
    tools_field(canvas, app, 0, 11, HH_W, "Engine Isp", val, t->field == 0);
    tools_fixed(a, sizeof(a), tb->rocket_full10 / 10.0f, 1);
    snprintf(val, sizeof(val), "%s t", a);
    tools_field(canvas, app, 0, 20, 63, "Full", val, t->field == 1);
    tools_fixed(a, sizeof(a), tb->rocket_empty10 / 10.0f, 1);
    snprintf(val, sizeof(val), "%s t", a);
    tools_field(canvas, app, 64, 20, 64, "Dry", val, t->field == 2);

    float ratio = (float)tb->rocket_full10 / (float)tb->rocket_empty10;
    float ve = tb->rocket_isp * G0 / 1000.0f; // km/s
    float dv = ve * logf(ratio);
    fmt_kms(a, sizeof(a), dv);
    snprintf(buf, sizeof(buf), "Delta-v %s", a);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 1, 39, buf);
    canvas_set_font(canvas, FontSecondary);
    tools_fixed(a, sizeof(a), ratio, 1);
    snprintf(buf, sizeof(buf), "Mass ratio %s, %ld%% fuel", a, lroundf((1.0f - 1.0f / ratio) * 100.0f));
    canvas_draw_str(canvas, 1, 48, buf);
    tools_fixed(a, sizeof(a), ve, 2);
    snprintf(buf, sizeof(buf), "Exhaust speed %s km/s", a);
    canvas_draw_str(canvas, 1, 56, buf);
    // Ce que ce delta-v permet, en ordres de grandeur (depuis le sol, pertes comprises)
    const char* reach = dv >= 13.0f ? "reaches the Moon" :
                        dv >= 9.4f  ? "reaches low Earth orbit" :
                        dv >= 3.9f  ? "LEO to GEO transfer" :
                                      "suborbital hop only";
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 1, 64, reach);
    canvas_set_font(canvas, FontSecondary);
}

static void rocket_keys(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(key == InputKeyUp) t->field = (uint8_t)((t->field + 2) % 3);
    if(key == InputKeyDown || key == InputKeyOk) t->field = (uint8_t)((t->field + 1) % 3);
    int32_t dir = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!dir) return;
    bool fast = type == InputTypeRepeat;
    if(t->field == 0) {
        tb->rocket_isp = (uint16_t)clamp(tb->rocket_isp + dir * (fast ? 10 : 1), 100, 9999);
    } else if(t->field == 1) {
        int32_t v = tb->rocket_full10;
        int32_t s = v < 100 ? 1 : v < 1000 ? 10 : 100; // 0,1 t, 1 t, 10 t
        tb->rocket_full10 = (uint16_t)clamp(v + dir * (fast ? s * 5 : s), tb->rocket_empty10 + 1, 60000);
    } else {
        int32_t v = tb->rocket_empty10;
        int32_t s = v < 100 ? 1 : v < 1000 ? 10 : 100;
        tb->rocket_empty10 = (uint16_t)clamp(v + dir * (fast ? s * 5 : s), 1, tb->rocket_full10 - 1);
    }
}

/* =====================================================================
 * Aiguillage
 * ===================================================================== */

void orbit_enter(App* app) {
    tools_load(app);
    ToolboxSettings* tb = &app->tb;
    tb->orbit_body %= 3;
    tb->hoh_body %= 3;
    tb->orbit_alt = (uint16_t)clamp(tb->orbit_alt, 10, bodies[tb->orbit_body].max_alt);
    tb->hoh_from = (uint16_t)clamp(tb->hoh_from, 10, bodies[tb->hoh_body].max_alt);
    tb->hoh_to = (uint16_t)clamp(tb->hoh_to, 10, bodies[tb->hoh_body].max_alt);
    if(tb->rocket_isp < 100 || tb->rocket_isp > 9999) tb->rocket_isp = 340;
    if(!tb->rocket_empty10 || tb->rocket_empty10 >= tb->rocket_full10) {
        tb->rocket_full10 = 1000;
        tb->rocket_empty10 = 100;
    }
}

void orbit_tick(App* app) {
    UNUSED(app);
}

void orbit_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    if(app->mode == ModeOrbit) draw_orbit(canvas, app);
    else if(app->mode == ModeHohmann) draw_hohmann(canvas, app);
    else draw_rocket(canvas, app);
}

void orbit_input(App* app, InputKey key, InputType type) {
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(app->mode == ModeOrbit) orbit_keys(app, key, type);
    else if(app->mode == ModeHohmann) hohmann_keys(app, key, type);
    else rocket_keys(app, key, type);
    tools_touch(app);
}
