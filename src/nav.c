/*
 * Flipverse - src/nav.c
 * Utilise par : Marlin
 *
 * Outils de navigation, sans GPS ni internet :
 * - Course to steer : cap a suivre pour tenir une route fond malgre le courant (triangle des
 *   vitesses), vitesse fond, duree et heure d'arrivee ;
 * - Speed / time / distance : la regle de trois du navigateur, dans les trois sens ;
 * - Lights & horizon : distance de l'horizon et portee geographique d'un feu ;
 * - Anchoring : longueur de chaine a filer et rayon d'evitage ;
 * - Beaufort : force du vent, conversions, hauteur probable des vagues.
 * Haut / Bas : champ ; Gauche / Droite : valeur (maintenir pour aller plus vite).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

#define NAV_RAD (3.14159265f / 180.0f)

static float wrap360(float deg) {
    deg = fmodf(deg, 360.0f);
    return deg < 0.0f ? deg + 360.0f : deg;
}

// Pas d'un reglage : appui = pas fin, maintien = pas rapide
static int32_t step(InputType type, int32_t fine, int32_t fast) {
    return type == InputTypeRepeat ? fast : fine;
}

static int32_t clamp_add(int32_t value, int32_t delta, int32_t lo, int32_t hi) {
    value += delta;
    return value < lo ? lo : value > hi ? hi : value;
}

static int32_t wrap_add(int32_t value, int32_t delta, int32_t modulo) {
    value = (value + delta) % modulo;
    return value < 0 ? value + modulo : value;
}

static void fmt_tenths(char* out, size_t size, int32_t tenths, const char* unit) {
    snprintf(out, size, "%ld.%ld%s", (long)(tenths / 10), (long)(tenths % 10), unit);
}

static void fmt_hm(char* out, size_t size, int32_t minutes) {
    snprintf(out, size, "%ldh%02ld", (long)(minutes / 60), (long)(minutes % 60));
}

static void fmt_deg3(char* out, size_t size, float deg) {
    snprintf(out, size, "%03ld", (long)(lroundf(wrap360(deg)) % 360));
}

// Heure locale d'arrivee (Home zone) dans `minutes` minutes
static void fmt_eta(const App* app, char* out, size_t size, int32_t minutes) {
    uint8_t second;
    int32_t utc = hh_now_utc(app, &second) + minutes;
    int32_t local = utc + zone_offset_at(app->zone_home, utc);
    int32_t now_local = utc - minutes + zone_offset_at(app->zone_home, utc - minutes);
    int32_t days = local / 1440 - now_local / 1440;
    snprintf(out, size, "%02ld:%02ld%s", (long)(local % 1440 / 60), (long)(local % 60), days > 0 ? (days == 1 ? " +1d" : " +2d") : "");
}

/* =====================================================================
 * Course to steer : triangle des vitesses
 * ===================================================================== */

typedef struct {
    bool ok;
    float heading; // cap vrai a suivre
    float sog; // vitesse fond, noeuds
} CourseToSteer;

static CourseToSteer cts_solve(const ToolboxSettings* tb) {
    CourseToSteer r = {false, 0.0f, 0.0f};
    float tr = tb->cts_track * NAV_RAD, st = tb->cts_set * NAV_RAD;
    float v = tb->cts_speed10 / 10.0f, c = tb->cts_drift10 / 10.0f;
    // Repere route : t le long de la route, n vers tribord (x = est, y = nord)
    float tx = sinf(tr), ty = cosf(tr), nx = cosf(tr), ny = -sinf(tr);
    float cx = c * sinf(st), cy = c * cosf(st);
    float c_along = cx * tx + cy * ty, c_cross = cx * nx + cy * ny;
    if(v <= 0.0f || fabsf(c_cross) >= v) return r; // le courant de travers l'emporte
    float w_along = sqrtf(v * v - c_cross * c_cross);
    r.sog = w_along + c_along;
    if(r.sog <= 0.05f) return r; // on recule sur la route
    float wx = w_along * tx - c_cross * nx, wy = w_along * ty - c_cross * ny;
    r.heading = wrap360(atan2f(wx, wy) / NAV_RAD);
    r.ok = true;
    return r;
}

static void draw_cts(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    char buf[64], val[24], a[16], b[16];

    snprintf(buf, sizeof(buf), "var %ld%s", (long)(app->nav_var < 0 ? -app->nav_var : app->nav_var), app->nav_var < 0 ? "W" : "E");
    tools_header(canvas, app, "COURSE TO STEER", buf);
    fmt_deg3(val, sizeof(val), tb->cts_track);
    tools_field_deg(canvas, app, 0, 11, 63, "Track", val, t->field == 0);
    fmt_tenths(val, sizeof(val), tb->cts_speed10, " kn");
    tools_field(canvas, app, 64, 11, 64, "Speed", val, t->field == 1);
    fmt_deg3(val, sizeof(val), tb->cts_set);
    tools_field_deg(canvas, app, 0, 20, 63, "Set", val, t->field == 2);
    fmt_tenths(val, sizeof(val), tb->cts_drift10, " kn");
    tools_field(canvas, app, 64, 20, 64, "Drift", val, t->field == 3);
    fmt_tenths(val, sizeof(val), tb->cts_dist10, " NM");
    tools_field(canvas, app, 0, 29, 63, "Dist", val, t->field == 4);

    CourseToSteer r = cts_solve(tb);
    if(!r.ok) {
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 2, 48, "Current too strong:");
        canvas_draw_str(canvas, 2, 57, "can't hold this track");
        return;
    }
    // Cap vrai et magnetique (declinaison de Marlin, est positive)
    canvas_set_font(canvas, FontPrimary);
    fmt_deg3(a, sizeof(a), r.heading);
    fmt_deg3(b, sizeof(b), r.heading - app->nav_var);
    snprintf(buf, sizeof(buf), "Steer %s T  %s M", a, b);
    canvas_draw_str(canvas, 2, 48, buf);
    canvas_set_font(canvas, FontSecondary);
    int32_t minutes = (int32_t)lroundf(tb->cts_dist10 / 10.0f / r.sog * 60.0f);
    tools_fixed(a, sizeof(a), r.sog, 1);
    fmt_hm(b, sizeof(b), minutes);
    char eta[16];
    fmt_eta(app, eta, sizeof(eta), minutes);
    snprintf(buf, sizeof(buf), "SOG %s kn, %s", a, b);
    canvas_draw_str(canvas, 2, 57, buf);
    float drift_angle = wrap360(r.heading - tb->cts_track + 180.0f) - 180.0f;
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(buf, sizeof(buf), "ETA %s, %ld deg %s", eta, lroundf(fabsf(drift_angle)), drift_angle >= 0.0f ? "stbd" : "port");
    canvas_draw_str(canvas, 2, 63, buf);
}

static void cts_input(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(key == InputKeyUp) t->field = (uint8_t)((t->field + 4) % 5);
    if(key == InputKeyDown || key == InputKeyOk) t->field = (uint8_t)((t->field + 1) % 5);
    int32_t dir = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!dir) return;
    if(t->field == 0) tb->cts_track = (uint16_t)wrap_add(tb->cts_track, dir * step(type, 1, 5), 360);
    if(t->field == 1) tb->cts_speed10 = (uint16_t)clamp_add(tb->cts_speed10, dir * step(type, 1, 5), 1, 300);
    if(t->field == 2) tb->cts_set = (uint16_t)wrap_add(tb->cts_set, dir * step(type, 1, 5), 360);
    if(t->field == 3) tb->cts_drift10 = (uint8_t)clamp_add(tb->cts_drift10, dir * step(type, 1, 5), 0, 99);
    if(t->field == 4) tb->cts_dist10 = (uint16_t)clamp_add(tb->cts_dist10, dir * step(type, 1, 10), 1, 9999);
}

/* =====================================================================
 * Speed / time / distance
 * ===================================================================== */

static const char* const std_find[3] = {"Time", "Distance", "Speed"};

static void std_solve(ToolboxSettings* tb) {
    if(tb->std_solve == 0 && tb->std_speed10) {
        tb->std_time_min = (uint16_t)CLAMP(lroundf(tb->std_dist10 * 6.0f / tb->std_speed10 * 10.0f), 5999, 1);
    } else if(tb->std_solve == 1) {
        tb->std_dist10 = (uint16_t)CLAMP(lroundf(tb->std_speed10 * tb->std_time_min / 60.0f), 9999, 1);
    } else if(tb->std_solve == 2 && tb->std_time_min) {
        tb->std_speed10 = (uint16_t)CLAMP(lroundf(tb->std_dist10 * 60.0f / tb->std_time_min), 500, 1);
    }
}

static void draw_std(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    char buf[64], val[24];
    std_solve(tb);
    tools_header(canvas, app, "SPEED TIME DIST", "");
    tools_field(canvas, app, 0, 11, HH_W, "Find", std_find[tb->std_solve], t->field == 0);
    // Les deux grandeurs connues, puis le resultat en grand
    uint8_t row = 0;
    for(uint8_t q = 0; q < 3; q++) {
        if(q == tb->std_solve) continue;
        if(q == 0) fmt_hm(val, sizeof(val), tb->std_time_min);
        if(q == 1) fmt_tenths(val, sizeof(val), tb->std_dist10, " NM");
        if(q == 2) fmt_tenths(val, sizeof(val), tb->std_speed10, " kn");
        tools_field(canvas, app, 0, 20 + row * 9, HH_W, std_find[q], val, t->field == row + 1);
        row++;
    }
    if(tb->std_solve == 0) fmt_hm(val, sizeof(val), tb->std_time_min);
    if(tb->std_solve == 1) fmt_tenths(val, sizeof(val), tb->std_dist10, " NM");
    if(tb->std_solve == 2) fmt_tenths(val, sizeof(val), tb->std_speed10, " kn");
    canvas_set_font(canvas, FontPrimary);
    snprintf(buf, sizeof(buf), "%s = %s", std_find[tb->std_solve], val);
    canvas_draw_str(canvas, 2, 51, buf);
    canvas_set_font(canvas, FontSecondary);
    if(tb->std_solve == 0) {
        fmt_eta(app, val, sizeof(val), tb->std_time_min);
        snprintf(buf, sizeof(buf), "Leaving now: arrive %s", val);
        canvas_draw_str(canvas, 2, 61, buf);
    } else {
        canvas_draw_str(canvas, 2, 61, "1 NM = 1852 m, 1 kn = 1 NM/h");
    }
}

static void std_input(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(key == InputKeyUp) t->field = (uint8_t)((t->field + 2) % 3);
    if(key == InputKeyDown || key == InputKeyOk) t->field = (uint8_t)((t->field + 1) % 3);
    int32_t dir = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!dir) return;
    if(t->field == 0) {
        tb->std_solve = (uint8_t)wrap_add(tb->std_solve, dir, 3);
        return;
    }
    // Champ 1 ou 2 : la n-ieme grandeur connue
    uint8_t q = 0, seen = 0;
    for(q = 0; q < 3; q++) {
        if(q == tb->std_solve) continue;
        if(++seen == t->field) break;
    }
    if(q == 0) tb->std_time_min = (uint16_t)clamp_add(tb->std_time_min, dir * step(type, 1, 10), 1, 5999);
    if(q == 1) tb->std_dist10 = (uint16_t)clamp_add(tb->std_dist10, dir * step(type, 1, 10), 1, 9999);
    if(q == 2) tb->std_speed10 = (uint16_t)clamp_add(tb->std_speed10, dir * step(type, 1, 5), 1, 500);
}

/* =====================================================================
 * Lights & horizon : portee geographique (refraction standard)
 * d (milles) = 2,08 x racine(h en metres)
 * ===================================================================== */

static void draw_lights(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    char buf[64], val[24], a[16];
    float eye = tb->light_eye2 / 2.0f, light = tb->light_height;
    float d_eye = 2.08f * sqrtf(eye), d_light = 2.08f * sqrtf(light), geo = d_eye + d_light;

    tools_header(canvas, app, "LIGHTS & HORIZON", "");
    tools_fixed(a, sizeof(a), eye, 1);
    snprintf(val, sizeof(val), "%s m", a);
    tools_field(canvas, app, 0, 11, 63, "Eye", val, t->field == 0);
    snprintf(val, sizeof(val), "%u m", (unsigned)tb->light_height);
    tools_field(canvas, app, 64, 11, 64, "Light", val, t->field == 1);
    snprintf(val, sizeof(val), "%u NM", (unsigned)tb->light_nominal);
    tools_field(canvas, app, 0, 20, HH_W, "Nominal range", val, t->field == 2);

    canvas_set_font(canvas, FontSecondary);
    tools_fixed(a, sizeof(a), d_eye, 1);
    snprintf(buf, sizeof(buf), "Your horizon: %s NM", a);
    canvas_draw_str(canvas, 2, 37, buf);
    tools_fixed(a, sizeof(a), geo, 1);
    snprintf(buf, sizeof(buf), "Light rises at: %s NM", a);
    canvas_draw_str(canvas, 2, 46, buf);
    canvas_set_font(canvas, FontPrimary);
    float seen = geo < tb->light_nominal ? geo : tb->light_nominal;
    tools_fixed(a, sizeof(a), seen, 1);
    snprintf(buf, sizeof(buf), "Seen from %s NM", a);
    canvas_draw_str(canvas, 2, 56, buf);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 2, 63, geo < tb->light_nominal ? "limited by the horizon" : "limited by its brightness");
}

static void lights_input(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(key == InputKeyUp) t->field = (uint8_t)((t->field + 2) % 3);
    if(key == InputKeyDown || key == InputKeyOk) t->field = (uint8_t)((t->field + 1) % 3);
    int32_t dir = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!dir) return;
    if(t->field == 0) tb->light_eye2 = (uint8_t)clamp_add(tb->light_eye2, dir * step(type, 1, 4), 1, 100);
    if(t->field == 1) tb->light_height = (uint16_t)clamp_add(tb->light_height, dir * step(type, 1, 10), 1, 999);
    if(t->field == 2) tb->light_nominal = (uint8_t)clamp_add(tb->light_nominal, dir * step(type, 1, 5), 1, 40);
}

/* =====================================================================
 * Anchoring : longueur a filer = rapport x (profondeur a pleine mer + franc-bord)
 * ===================================================================== */

static const uint8_t anchor_ratios[] = {3, 5, 7};
static const char* const anchor_ratio_note[] = {"chain, calm", "chain, wind", "rope, storm"};

static void draw_anchor(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    char buf[64], val[24], a[16];
    uint8_t ratio = anchor_ratios[tb->anchor_ratio % 3];

    tools_header(canvas, app, "ANCHORING", anchor_ratio_note[tb->anchor_ratio % 3]);
    fmt_tenths(val, sizeof(val), tb->anchor_depth10, " m");
    tools_field(canvas, app, 0, 11, 63, "Depth", val, t->field == 0);
    fmt_tenths(val, sizeof(val), tb->anchor_rise10, " m");
    tools_field(canvas, app, 64, 11, 64, "Tide +", val, t->field == 1);
    fmt_tenths(val, sizeof(val), tb->anchor_free10, " m");
    tools_field(canvas, app, 0, 20, 63, "Bow", val, t->field == 2);
    snprintf(val, sizeof(val), "%u:1", (unsigned)ratio);
    tools_field(canvas, app, 64, 20, 64, "Scope", val, t->field == 3);
    snprintf(val, sizeof(val), "%u m", (unsigned)tb->anchor_boat);
    tools_field(canvas, app, 0, 29, 63, "Boat", val, t->field == 4);

    float high = (tb->anchor_depth10 + tb->anchor_rise10 + tb->anchor_free10) / 10.0f;
    float rode = ratio * high;
    float now = (tb->anchor_depth10 + tb->anchor_free10) / 10.0f;
    float swing = sqrtf(rode * rode - now * now) + tb->anchor_boat;
    canvas_set_font(canvas, FontPrimary);
    snprintf(buf, sizeof(buf), "Let out %ld m", lroundf(rode));
    canvas_draw_str(canvas, 2, 48, buf);
    canvas_set_font(canvas, FontSecondary);
    snprintf(buf, sizeof(buf), "Swing radius %ld m", lroundf(swing));
    canvas_draw_str(canvas, 2, 57, buf);
    tools_fixed(a, sizeof(a), high - tb->anchor_free10 / 10.0f, 1);
    snprintf(buf, sizeof(buf), "at high water: %s m deep", a);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 2, 63, buf);
}

static void anchor_input(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(key == InputKeyUp) t->field = (uint8_t)((t->field + 4) % 5);
    if(key == InputKeyDown || key == InputKeyOk) t->field = (uint8_t)((t->field + 1) % 5);
    int32_t dir = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!dir) return;
    if(t->field == 0) tb->anchor_depth10 = (uint16_t)clamp_add(tb->anchor_depth10, dir * step(type, 1, 10), 5, 500);
    if(t->field == 1) tb->anchor_rise10 = (uint8_t)clamp_add(tb->anchor_rise10, dir * step(type, 1, 5), 0, 90);
    if(t->field == 2) tb->anchor_free10 = (uint8_t)clamp_add(tb->anchor_free10, dir * step(type, 1, 5), 0, 50);
    if(t->field == 3) tb->anchor_ratio = (uint8_t)wrap_add(tb->anchor_ratio, dir, 3);
    if(t->field == 4) tb->anchor_boat = (uint8_t)clamp_add(tb->anchor_boat, dir, 3, 40);
}

/* =====================================================================
 * Beaufort : bornes en noeuds et hauteur probable des vagues (OMM)
 * ===================================================================== */

static const uint8_t bft_max_kn[12] = {0, 3, 6, 10, 16, 21, 27, 33, 40, 47, 55, 63}; // force n jusqu'a ...
static const char* const bft_name[13] = {
    "Calm", "Light air", "Light breeze", "Gentle breeze", "Moderate breeze", "Fresh breeze", "Strong breeze",
    "Near gale", "Gale", "Strong gale", "Storm", "Violent storm", "Hurricane"};
static const uint8_t bft_wave_dm[13] = {0, 1, 2, 6, 10, 20, 30, 40, 55, 70, 90, 115, 140}; // decimetres

static uint8_t beaufort(uint8_t kn) {
    for(uint8_t f = 0; f < 12; f++)
        if(kn <= bft_max_kn[f]) return f;
    return 12;
}

static void draw_beaufort(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    char buf[64], val[24], a[16];
    uint8_t kn = tb->beaufort_kn, f = beaufort(kn);

    snprintf(buf, sizeof(buf), "force %u", (unsigned)f);
    tools_header(canvas, app, "BEAUFORT", buf);
    snprintf(val, sizeof(val), "%u kn", (unsigned)kn);
    tools_field(canvas, app, 0, 11, HH_W, "Wind", val, t->field == 0);

    snprintf(buf, sizeof(buf), "%u", (unsigned)f);
    hh_big_text(canvas, 2, 23, buf, 3);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, f >= 10 ? 42 : 24, 31, bft_name[f]);
    canvas_set_font(canvas, FontSecondary);
    tools_fixed(a, sizeof(a), kn * 0.514444f, 1);
    snprintf(buf, sizeof(buf), "%s m/s  %ld km/h", a, lroundf(kn * 1.852f));
    canvas_draw_str(canvas, f >= 10 ? 42 : 24, 41, buf);
    tools_fixed(a, sizeof(a), bft_wave_dm[f] / 10.0f, 1);
    snprintf(buf, sizeof(buf), "Waves ~%s m (open sea)", a);
    canvas_draw_str(canvas, 2, 53, buf);
    // Echelle 0 a 12
    for(uint8_t i = 0; i <= 12; i++) {
        int32_t x = 2 + i * 9;
        if(i <= f) {
            canvas_draw_box(canvas, x, 57, 8, 6);
        } else {
            canvas_draw_frame(canvas, x, 57, 8, 6);
        }
    }
}

static void beaufort_input(App* app, InputKey key, InputType type) {
    ToolboxSettings* tb = &app->tb;
    int32_t dir = (key == InputKeyRight || key == InputKeyUp) ? 1 : (key == InputKeyLeft || key == InputKeyDown) ? -1 : 0;
    if(dir) tb->beaufort_kn = (uint8_t)clamp_add(tb->beaufort_kn, dir * step(type, 1, 3), 0, 99);
}

/* =====================================================================
 * Aiguillage
 * ===================================================================== */

void nav_enter(App* app) {
    tools_load(app);
    marine_load_settings(app); // declinaison magnetique de Marlin
    ToolboxSettings* tb = &app->tb;
    tb->cts_track %= 360;
    tb->cts_set %= 360;
    if(!tb->cts_speed10 || tb->cts_speed10 > 300) tb->cts_speed10 = 50;
    if(tb->cts_drift10 > 99) tb->cts_drift10 = 15;
    if(!tb->cts_dist10 || tb->cts_dist10 > 9999) tb->cts_dist10 = 250;
    if(tb->std_solve > 2) tb->std_solve = 0;
    if(!tb->std_speed10 || tb->std_speed10 > 500) tb->std_speed10 = 50;
    if(!tb->std_dist10 || tb->std_dist10 > 9999) tb->std_dist10 = 200;
    if(!tb->std_time_min || tb->std_time_min > 5999) tb->std_time_min = 240;
    if(!tb->light_eye2 || tb->light_eye2 > 100) tb->light_eye2 = 5;
    if(!tb->light_height || tb->light_height > 999) tb->light_height = 63;
    if(!tb->light_nominal || tb->light_nominal > 40) tb->light_nominal = 27;
    if(tb->anchor_depth10 < 5 || tb->anchor_depth10 > 500) tb->anchor_depth10 = 50;
    if(tb->anchor_rise10 > 90) tb->anchor_rise10 = 30;
    if(tb->anchor_free10 > 50) tb->anchor_free10 = 10;
    tb->anchor_ratio %= 3;
    if(tb->anchor_boat < 3 || tb->anchor_boat > 40) tb->anchor_boat = 9;
    if(tb->beaufort_kn > 99) tb->beaufort_kn = 15;
}

void nav_tick(App* app) {
    UNUSED(app);
}

void nav_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    switch(app->mode) {
    case ModeCourseToSteer:
        draw_cts(canvas, app);
        break;
    case ModeSpeedTime:
        draw_std(canvas, app);
        break;
    case ModeLights:
        draw_lights(canvas, app);
        break;
    case ModeAnchor:
        draw_anchor(canvas, app);
        break;
    default:
        draw_beaufort(canvas, app);
        break;
    }
}

void nav_input(App* app, InputKey key, InputType type) {
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    switch(app->mode) {
    case ModeCourseToSteer:
        cts_input(app, key, type);
        break;
    case ModeSpeedTime:
        std_input(app, key, type);
        break;
    case ModeLights:
        lights_input(app, key, type);
        break;
    case ModeAnchor:
        anchor_input(app, key, type);
        break;
    default:
        beaufort_input(app, key, type);
        break;
    }
    tools_touch(app);
}
