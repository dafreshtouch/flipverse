/*
 * Flipverse - src/squawk.c
 * Utilise par : Squawk
 *
 * Le calculateur de vol des pilotes (l'E6B) et une reference rapide :
 * - Wind triangle : cap a tenir, derive et vitesse sol, avec le dessin du triangle (OK) ;
 * - Crosswind : composantes de vent sur une piste, rafales comprises ;
 * - Airspeed : altitude-pression, altitude-densite, vitesse vraie et Mach ;
 * - Fuel : autonomie, reserve, distance franchissable ;
 * - Atmosphere : l'atmosphere standard a une altitude ;
 * - ICAO alphabet : l'alphabet et les chiffres des radios, avec le morse joue au buzzer ;
 * - Transponder : un transpondeur a regler, avec le sens des codes speciaux ;
 * - Light signals : les signaux lumineux de la tour, rejoues par la LED du Flipper.
 * Les calculs sont dans aero.c. Les choix sont gardes dans squawk.bin.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

#define RAD          (3.14159265f / 180.0f)
#define SQUAWK_MAGIC 0x53515731 // "SQW1"

/* ---------- Reglages ---------- */

void squawk_prefs_init(App* app) {
    SquawkPrefs* c = &app->cfg.squawk;
    c->tc = 90;
    c->tas = 110;
    c->wdir = 230;
    c->wspd = 20;
    c->dist = 60;
    c->var = 1;
    c->rwy = 25;
    c->xw_dir = 220;
    c->xw_spd = 15;
    c->xw_gust = 25;
    c->elev = 1500;
    c->qnh = 1008;
    c->oat = 25;
    c->ias = 100;
    c->fuel = 120;
    c->burn10 = 250;
    c->reserve = 45;
    c->fuel_gs = 100;
    c->isa_alt100 = 55;
    c->xpdr = 07000;
    prefs_open(app, "squawk.bin", SQUAWK_MAGIC, sizeof(SquawkPrefs));
    // Fichier abime ou d'une autre version : on remet les valeurs dans leurs bornes
    c->tc %= 360;
    c->wdir %= 360;
    c->xw_dir %= 360;
    if(c->tas < 30 || c->tas > 600) c->tas = 110;
    if(c->rwy < 1 || c->rwy > 36) c->rwy = 25;
    if(c->qnh < 940 || c->qnh > 1060) c->qnh = 1013;
    if(c->burn10 < 10) c->burn10 = 250;
    if(c->fuel_unit > 1) c->fuel_unit = 0;
    if(c->isa_alt100 > 650) c->isa_alt100 = 55;
    c->xpdr &= 07777;
    c->letter %= 36;
    c->light %= 7;
}

/* ---------- Petits outils ---------- */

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

static void fmt_deg3(char* out, size_t size, float deg) {
    snprintf(out, size, "%03ld", (long)(lroundf(aero_wrap360(deg)) % 360));
}

static void fmt_hm(char* out, size_t size, float hours) {
    long m = lroundf(hours * 60.0f);
    if(m < 0) m = 0;
    snprintf(out, size, "%ldh%02ld", m / 60, m % 60);
}

// Champ suivant ou precedent : Haut / Bas, et OK passe au suivant
static bool field_move(SquawkState* s, InputKey key, uint8_t count) {
    if(key == InputKeyUp) {
        s->field = (uint8_t)((s->field + count - 1) % count);
        return true;
    }
    if(key == InputKeyDown) {
        s->field = (uint8_t)((s->field + 1) % count);
        return true;
    }
    return false;
}

static int32_t lr(InputKey key) {
    return key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
}

// Fleche de (x0, y0) a (x1, y1), pointe en (x1, y1)
static void arrow(Canvas* canvas, float x0, float y0, float x1, float y1, bool dotted) {
    float dx = x1 - x0, dy = y1 - y0;
    float len = sqrtf(dx * dx + dy * dy);
    if(len < 1.0f) return;
    if(dotted) {
        for(float t = 0.0f; t < len; t += 3.0f) {
            canvas_draw_dot(canvas, (int32_t)lroundf(x0 + dx * t / len), (int32_t)lroundf(y0 + dy * t / len));
        }
    } else {
        canvas_draw_line(canvas, lroundf(x0), lroundf(y0), lroundf(x1), lroundf(y1));
    }
    float ux = dx / len, uy = dy / len;
    for(int8_t side = -1; side <= 1; side += 2) {
        float hx = x1 - ux * 4.0f + uy * 2.5f * side, hy = y1 - uy * 4.0f - ux * 2.5f * side;
        canvas_draw_line(canvas, lroundf(x1), lroundf(y1), lroundf(hx), lroundf(hy));
    }
}

/* =====================================================================
 * Wind triangle
 * ===================================================================== */

static void draw_wind(Canvas* canvas, App* app) {
    SquawkState* s = &app->s.squawk;
    SquawkPrefs* c = &app->cfg.squawk;
    char buf[48], val[16], a[16], b[16];
    float heading = 0, gs = 0, wca = 0;
    bool ok = aero_wind_triangle(c->tc, c->tas, c->wdir, c->wspd, &heading, &gs, &wca);

    if(s->view == 1 && ok) {
        // Le triangle : vecteur air (cap, vitesse vraie), vent, vecteur sol (route, vitesse sol)
        tools_header(canvas, app, "WIND TRIANGLE", "OK: numbers");
        float big = c->tas > gs ? c->tas : gs;
        float k = 25.0f / big;
        const float ox = 34.0f, oy = 38.0f;
        float ax = ox + sinf(heading * RAD) * c->tas * k, ay = oy - cosf(heading * RAD) * c->tas * k;
        float gx = ox + sinf(c->tc * RAD) * gs * k, gy = oy - cosf(c->tc * RAD) * gs * k;
        canvas_draw_circle(canvas, 34, 38, 26);
        canvas_set_font(canvas, FontBatteryPercent);
        canvas_draw_str_aligned(canvas, 34, 13, AlignCenter, AlignTop, "N");
        arrow(canvas, ox, oy, ax, ay, false);
        arrow(canvas, ax, ay, gx, gy, true);
        arrow(canvas, ox, oy, gx, gy, false);
        canvas_draw_line(canvas, lroundf(ox) + 1, lroundf(oy), lroundf(gx) + 1, lroundf(gy));
        canvas_set_font(canvas, FontSecondary);
        fmt_deg3(val, sizeof(val), heading);
        snprintf(buf, sizeof(buf), "HDG %s", val);
        canvas_draw_str(canvas, 70, 21, buf);
        fmt_deg3(val, sizeof(val), c->tc);
        snprintf(buf, sizeof(buf), "TRK %s", val);
        canvas_draw_str(canvas, 70, 31, buf);
        snprintf(buf, sizeof(buf), "GS %ld kt", lroundf(gs));
        canvas_draw_str(canvas, 70, 41, buf);
        snprintf(buf, sizeof(buf), "WCA %ld%s", lroundf(fabsf(wca)), wca >= 0.0f ? "R" : "L");
        canvas_draw_str(canvas, 70, 51, buf);
        canvas_set_font(canvas, FontBatteryPercent);
        canvas_draw_str(canvas, 70, 57, "dots: wind");
        canvas_draw_str(canvas, 70, 63, "bold: ground");
        return;
    }

    snprintf(buf, sizeof(buf), "var %d%s", c->var < 0 ? -c->var : c->var, c->var < 0 ? "W" : "E");
    tools_header(canvas, app, "WIND TRIANGLE", buf);
    fmt_deg3(val, sizeof(val), c->tc);
    tools_field_deg(canvas, app, 0, 11, 63, "Track", val, s->field == 0);
    snprintf(val, sizeof(val), "%u kt", c->tas);
    tools_field(canvas, app, 64, 11, 64, "TAS", val, s->field == 1);
    fmt_deg3(val, sizeof(val), c->wdir);
    tools_field_deg(canvas, app, 0, 20, 63, "Wind", val, s->field == 2);
    snprintf(val, sizeof(val), "%u kt", c->wspd);
    tools_field(canvas, app, 64, 20, 64, "Speed", val, s->field == 3);
    snprintf(val, sizeof(val), "%u NM", c->dist);
    tools_field(canvas, app, 0, 29, 63, "Dist", val, s->field == 4);
    snprintf(val, sizeof(val), "%d%s", c->var < 0 ? -c->var : c->var, c->var < 0 ? " W" : " E");
    tools_field(canvas, app, 64, 29, 64, "Var", val, s->field == 5);

    if(!ok) {
        canvas_draw_str(canvas, 2, 49, "Wind too strong:");
        canvas_draw_str(canvas, 2, 58, "can't hold this track");
        return;
    }
    canvas_set_font(canvas, FontPrimary);
    fmt_deg3(a, sizeof(a), heading);
    fmt_deg3(b, sizeof(b), heading - c->var);
    snprintf(buf, sizeof(buf), "HDG %s T  %s M", a, b);
    canvas_draw_str(canvas, 2, 48, buf);
    canvas_set_font(canvas, FontSecondary);
    fmt_hm(a, sizeof(a), c->dist / gs);
    snprintf(buf, sizeof(buf), "GS %ld kt  WCA %ld%s  %s", lroundf(gs), lroundf(fabsf(wca)), wca >= 0.0f ? "R" : "L", a);
    canvas_draw_str(canvas, 2, 57, buf);
    tools_hint(canvas, app, "OK: draw the triangle");
}

static void input_wind(App* app, InputKey key, InputType type) {
    SquawkState* s = &app->s.squawk;
    SquawkPrefs* c = &app->cfg.squawk;
    if(key == InputKeyOk && type == InputTypeShort) {
        s->view ^= 1;
        return;
    }
    if(s->view == 1 || field_move(s, key, 6)) return;
    int32_t d = lr(key);
    if(!d) return;
    if(s->field == 0) c->tc = (uint16_t)wrap_add(c->tc, d * step(type, 1, 10), 360);
    if(s->field == 1) c->tas = (uint16_t)clamp_add(c->tas, d * step(type, 1, 10), 30, 600);
    if(s->field == 2) c->wdir = (uint16_t)wrap_add(c->wdir, d * step(type, 10, 10), 360);
    if(s->field == 3) c->wspd = (uint16_t)clamp_add(c->wspd, d * step(type, 1, 5), 0, 150);
    if(s->field == 4) c->dist = (uint16_t)clamp_add(c->dist, d * step(type, 1, 10), 1, 2000);
    if(s->field == 5) c->var = (int8_t)clamp_add(c->var, d, -30, 30);
    prefs_touch(app);
}

/* =====================================================================
 * Crosswind
 * ===================================================================== */

static void fmt_components(char* out, size_t size, float head, float cross) {
    long h = lroundf(fabsf(head)), x = lroundf(fabsf(cross));
    snprintf(out, size, "%s %ld  XW %ld%s", head >= -0.5f ? "HW" : "TW", h, x, x == 0 ? "" : cross > 0.0f ? "R" : "L");
}

static void draw_crosswind(Canvas* canvas, App* app) {
    SquawkState* s = &app->s.squawk;
    SquawkPrefs* c = &app->cfg.squawk;
    char buf[40], val[16];
    tools_header(canvas, app, "CROSSWIND", "magnetic");
    snprintf(val, sizeof(val), "%02u", c->rwy);
    tools_field(canvas, app, 0, 11, 62, "Runway", val, s->field == 0);
    fmt_deg3(val, sizeof(val), c->xw_dir);
    tools_field_deg(canvas, app, 0, 20, 62, "Wind", val, s->field == 1);
    snprintf(val, sizeof(val), "%u kt", c->xw_spd);
    tools_field(canvas, app, 0, 29, 62, "Speed", val, s->field == 2);
    if(c->xw_gust > c->xw_spd) {
        snprintf(val, sizeof(val), "%u kt", c->xw_gust);
    } else {
        snprintf(val, sizeof(val), "none");
    }
    tools_field(canvas, app, 0, 38, 62, "Gust", val, s->field == 3);

    float rwy = c->rwy * 10.0f, head, cross;
    aero_wind_components(rwy, c->xw_dir, c->xw_spd, &head, &cross);
    fmt_components(buf, sizeof(buf), head, cross);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 56, buf);
    canvas_set_font(canvas, FontBatteryPercent);
    if(c->xw_gust > c->xw_spd) {
        aero_wind_components(rwy, c->xw_dir, c->xw_gust, &head, &cross);
        fmt_components(val, sizeof(val), head, cross);
        snprintf(buf, sizeof(buf), "gusts: %s", val);
    } else {
        aero_wind_components(rwy + 180.0f, c->xw_dir, c->xw_spd, &head, &cross);
        fmt_components(val, sizeof(val), head, cross);
        snprintf(buf, sizeof(buf), "rwy %02u: %s", (unsigned)((c->rwy + 17) % 36 + 1), val);
    }
    canvas_draw_str(canvas, 2, 63, buf);

    // La piste vue d'en haut, toujours face au pilote, et le vent qui vient de son cote
    int32_t cx = 106, cy = 38;
    canvas_draw_frame(canvas, cx - 6, 14, 13, 49);
    for(int32_t y = 22; y < 54; y += 7) canvas_draw_line(canvas, cx, y, cx, y + 3);
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(val, sizeof(val), "%02u", c->rwy);
    canvas_draw_str_aligned(canvas, cx + 1, 61, AlignCenter, AlignBottom, val);
    snprintf(val, sizeof(val), "%02u", (unsigned)((c->rwy + 17) % 36 + 1));
    canvas_draw_str_aligned(canvas, cx + 1, 21, AlignCenter, AlignBottom, val);
    float a = (c->xw_dir - rwy) * RAD;
    float wx = cx + sinf(a) * 19.0f, wy = cy - cosf(a) * 24.0f;
    if(c->xw_spd > 0) {
        arrow(canvas, wx, wy, cx + sinf(a) * 9.0f, cy - cosf(a) * 9.0f, false);
        canvas_draw_disc(canvas, lroundf(wx), lroundf(wy), 1);
    }
}

static void input_crosswind(App* app, InputKey key, InputType type) {
    SquawkState* s = &app->s.squawk;
    SquawkPrefs* c = &app->cfg.squawk;
    if(key == InputKeyOk) key = InputKeyDown;
    if(field_move(s, key, 4)) return;
    int32_t d = lr(key);
    if(!d) return;
    if(s->field == 0) c->rwy = (uint8_t)(wrap_add(c->rwy - 1, d, 36) + 1);
    if(s->field == 1) c->xw_dir = (uint16_t)wrap_add(c->xw_dir, d * step(type, 10, 10), 360);
    if(s->field == 2) c->xw_spd = (uint8_t)clamp_add(c->xw_spd, d * step(type, 1, 5), 0, 99);
    if(s->field == 3) {
        int32_t g = c->xw_gust > c->xw_spd ? c->xw_gust : c->xw_spd;
        g = clamp_add(g, d * step(type, 1, 5), c->xw_spd, 99);
        c->xw_gust = (uint8_t)g;
    }
    if(c->xw_gust < c->xw_spd) c->xw_gust = c->xw_spd;
    prefs_touch(app);
}

/* =====================================================================
 * Airspeed : altitude-pression, altitude-densite, vitesse vraie
 * ===================================================================== */

static void draw_airspeed(Canvas* canvas, App* app) {
    SquawkState* s = &app->s.squawk;
    SquawkPrefs* c = &app->cfg.squawk;
    char buf[40], val[16], a[16];
    tools_header(canvas, app, "AIRSPEED & DA", "");
    snprintf(val, sizeof(val), "%d ft", c->elev);
    tools_field(canvas, app, 0, 11, 63, "Alt", val, s->field == 0);
    snprintf(val, sizeof(val), "%u", c->qnh);
    tools_field(canvas, app, 64, 11, 64, "QNH", val, s->field == 1);
    snprintf(val, sizeof(val), "%d", c->oat);
    tools_field_deg(canvas, app, 0, 20, 63, "OAT", val, s->field == 2);
    snprintf(val, sizeof(val), "%u kt", c->ias);
    tools_field(canvas, app, 64, 20, 64, "IAS", val, s->field == 3);

    float pa = aero_pressure_alt_ft(c->elev, c->qnh);
    float da = aero_density_alt_ft(pa, c->oat);
    float mach;
    float tas = aero_tas_kt(c->ias, pa, c->oat, &mach);
    float dev = c->oat - aero_isa_temp_c(pa);
    canvas_set_font(canvas, FontSecondary);
    snprintf(buf, sizeof(buf), "Press alt %ld ft", lroundf(pa));
    canvas_draw_str(canvas, 2, 37, buf);
    snprintf(buf, sizeof(buf), "ISA %s%ld", dev >= 0.0f ? "+" : "-", lroundf(fabsf(dev)));
    canvas_draw_str_aligned(canvas, 126, 37, AlignRight, AlignBottom, buf);
    canvas_set_font(canvas, FontPrimary);
    snprintf(buf, sizeof(buf), "Density alt %ld ft", lroundf(da));
    canvas_draw_str(canvas, 2, 47, buf);
    tools_fixed(a, sizeof(a), mach, 2);
    snprintf(buf, sizeof(buf), "TAS %ld kt  M %s", lroundf(tas), a);
    canvas_draw_str(canvas, 2, 57, buf);
    tools_hint(canvas, app, "IAS taken as CAS");
}

static void input_airspeed(App* app, InputKey key, InputType type) {
    SquawkState* s = &app->s.squawk;
    SquawkPrefs* c = &app->cfg.squawk;
    if(key == InputKeyOk) key = InputKeyDown;
    if(field_move(s, key, 4)) return;
    int32_t d = lr(key);
    if(!d) return;
    if(s->field == 0) c->elev = (int16_t)clamp_add(c->elev, d * step(type, 100, 500), -1000, 30000);
    if(s->field == 1) c->qnh = (uint16_t)clamp_add(c->qnh, d * step(type, 1, 5), 940, 1060);
    if(s->field == 2) c->oat = (int8_t)clamp_add(c->oat, d * step(type, 1, 5), -60, 50);
    if(s->field == 3) c->ias = (uint16_t)clamp_add(c->ias, d * step(type, 1, 10), 30, 400);
    prefs_touch(app);
}

/* =====================================================================
 * Fuel
 * ===================================================================== */

static void draw_fuel(Canvas* canvas, App* app) {
    SquawkState* s = &app->s.squawk;
    SquawkPrefs* c = &app->cfg.squawk;
    char buf[64], val[24], a[16], b[16];
    const char* unit = c->fuel_unit ? "gal" : "L";
    tools_header(canvas, app, "FUEL", c->fuel_unit ? "US gallons" : "litres");
    snprintf(val, sizeof(val), "%u %s", c->fuel, unit);
    tools_field(canvas, app, 0, 11, 63, "Fuel", val, s->field == 0);
    tools_fixed(a, sizeof(a), c->burn10 / 10.0f, 1);
    snprintf(val, sizeof(val), "%s/h", a);
    tools_field(canvas, app, 64, 11, 64, "Burn", val, s->field == 1);
    snprintf(val, sizeof(val), "%u min", c->reserve);
    tools_field(canvas, app, 0, 20, 63, "Resv", val, s->field == 2);
    snprintf(val, sizeof(val), "%u kt", c->fuel_gs);
    tools_field(canvas, app, 64, 20, 64, "GS", val, s->field == 3);
    tools_field(canvas, app, 0, 29, 63, "Unit", c->fuel_unit ? "US gal" : "litre", s->field == 4);

    float burn = c->burn10 / 10.0f;
    float endurance = c->fuel / burn;
    float reserve_fuel = burn * c->reserve / 60.0f;
    float usable = endurance - c->reserve / 60.0f;
    canvas_set_font(canvas, FontPrimary);
    fmt_hm(a, sizeof(a), endurance);
    snprintf(buf, sizeof(buf), "Endurance %s", a);
    canvas_draw_str(canvas, 2, 48, buf);
    canvas_set_font(canvas, FontSecondary);
    if(usable <= 0.0f) {
        canvas_draw_str(canvas, 2, 57, "Below the reserve!");
    } else {
        fmt_hm(a, sizeof(a), usable);
        snprintf(buf, sizeof(buf), "To reserve %s  %ld NM", a, lroundf(usable * c->fuel_gs));
        canvas_draw_str(canvas, 2, 57, buf);
    }
    tools_fixed(b, sizeof(b), reserve_fuel, 1);
    tools_fixed(a, sizeof(a), burn / c->fuel_gs * 100.0f, 1);
    snprintf(buf, sizeof(buf), "resv %s %s, %s %s/100 NM", b, unit, a, unit);
    tools_hint(canvas, app, buf);
}

static void input_fuel(App* app, InputKey key, InputType type) {
    SquawkState* s = &app->s.squawk;
    SquawkPrefs* c = &app->cfg.squawk;
    if(key == InputKeyOk) key = InputKeyDown;
    if(field_move(s, key, 5)) return;
    int32_t d = lr(key);
    if(!d) return;
    if(s->field == 0) c->fuel = (uint16_t)clamp_add(c->fuel, d * step(type, 1, 10), 1, 9999);
    if(s->field == 1) c->burn10 = (uint16_t)clamp_add(c->burn10, d * step(type, 1, 10), 10, 9999);
    if(s->field == 2) c->reserve = (uint8_t)clamp_add(c->reserve, d * 5, 0, 120);
    if(s->field == 3) c->fuel_gs = (uint16_t)clamp_add(c->fuel_gs, d * step(type, 1, 10), 20, 600);
    if(s->field == 4) c->fuel_unit ^= 1;
    prefs_touch(app);
}

/* =====================================================================
 * Atmosphere standard
 * ===================================================================== */

static void draw_atmos(Canvas* canvas, App* app) {
    SquawkState* s = &app->s.squawk;
    SquawkPrefs* c = &app->cfg.squawk;
    char buf[48], val[24], a[16], b[16];
    float alt = c->isa_alt100 * 100.0f;
    tools_header(canvas, app, "ATMOSPHERE", "ICAO standard");
    snprintf(val, sizeof(val), "FL%03u  %lu ft", c->isa_alt100, (unsigned long)c->isa_alt100 * 100UL);
    tools_field(canvas, app, 0, 11, 116, "Alt", val, s->field == 0);

    float t = aero_isa_temp_c(alt);
    float p = aero_isa_pressure_hpa(alt);
    float rho = aero_isa_density(alt);
    float sound = aero_speed_of_sound_kt(t);
    canvas_set_font(canvas, FontSecondary);
    tools_fixed(a, sizeof(a), t, 1);
    snprintf(buf, sizeof(buf), "Temp %s", a);
    int32_t x = 2 + canvas_string_width(canvas, buf);
    canvas_draw_str(canvas, 2, 29, buf);
    x = tools_degree_mark(canvas, x, 29, 7);
    canvas_draw_str(canvas, x, 29, "C");
    tools_fixed(a, sizeof(a), p, 1);
    tools_fixed(b, sizeof(b), p * 0.0295300f, 2);
    snprintf(buf, sizeof(buf), "Press %s hPa %s\"", a, b);
    canvas_draw_str(canvas, 2, 39, buf);
    tools_fixed(a, sizeof(a), rho, 3);
    tools_fixed(b, sizeof(b), rho / 1.225f, 3);
    snprintf(buf, sizeof(buf), "Dens %s  ratio %s", a, b);
    canvas_draw_str(canvas, 2, 49, buf);
    snprintf(buf, sizeof(buf), "Sound %ld kt %ld km/h", lroundf(sound), lroundf(sound * 1.852f));
    canvas_draw_str(canvas, 2, 59, buf);

    // Echelle d'altitude de 0 a FL650, la tropopause marquee
    int32_t top = 12, bottom = 62;
    canvas_draw_line(canvas, 124, top, 124, bottom);
    int32_t trop = bottom - (int32_t)((bottom - top) * 361 / 650);
    canvas_draw_line(canvas, 121, trop, 127, trop);
    int32_t y = bottom - (int32_t)((bottom - top) * c->isa_alt100 / 650);
    canvas_draw_box(canvas, 120, y - 1, 8, 3);
}

static void input_atmos(App* app, InputKey key, InputType type) {
    SquawkPrefs* c = &app->cfg.squawk;
    int32_t d = lr(key);
    if(key == InputKeyUp) d = 1;
    if(key == InputKeyDown) d = -1;
    if(!d) return;
    c->isa_alt100 = (uint16_t)clamp_add(c->isa_alt100, d * step(type, 5, 50), 0, 650);
    prefs_touch(app);
}

/* =====================================================================
 * Alphabet OACI et morse
 * ===================================================================== */

typedef struct {
    const char* word;
    const char* say; // syllabes, en majuscules celles qu'on appuie
    const char* morse;
} Phonetic;

static const Phonetic phonetic[36] = {
    {"ALFA", "AL fah", ".-"},         {"BRAVO", "BRAH voh", "-..."},     {"CHARLIE", "CHAR lee", "-.-."},
    {"DELTA", "DELL tah", "-.."},     {"ECHO", "ECK oh", "."},           {"FOXTROT", "FOKS trot", "..-."},
    {"GOLF", "golf", "--."},          {"HOTEL", "hoh TELL", "...."},     {"INDIA", "IN dee ah", ".."},
    {"JULIETT", "JEW lee ETT", ".---"}, {"KILO", "KEY loh", "-.-"},      {"LIMA", "LEE mah", ".-.."},
    {"MIKE", "mike", "--"},           {"NOVEMBER", "no VEM ber", "-."},  {"OSCAR", "OSS cah", "---"},
    {"PAPA", "pah PAH", ".--."},      {"QUEBEC", "keh BECK", "--.-"},    {"ROMEO", "ROW me oh", ".-."},
    {"SIERRA", "see AIR rah", "..."}, {"TANGO", "TANG go", "-"},         {"UNIFORM", "YOU nee form", "..-"},
    {"VICTOR", "VIK tah", "...-"},    {"WHISKEY", "WISS key", ".--"},    {"XRAY", "ECKS ray", "-..-"},
    {"YANKEE", "YANG key", "-.--"},   {"ZULU", "ZOO loo", "--.."},       {"ZERO", "ZE ro", "-----"},
    {"ONE", "WUN", ".----"},          {"TWO", "TOO", "..---"},           {"THREE", "TREE", "...--"},
    {"FOUR", "FOW er", "....-"},      {"FIVE", "FIFE", "....."},         {"SIX", "SIX", "-...."},
    {"SEVEN", "SEV en", "--..."},     {"EIGHT", "AIT", "---.."},         {"NINE", "NIN er", "----."},
};

#define MORSE_UNIT 2 // ticks : un point dure 100 ms (12 mots par minute)

static void draw_icao(Canvas* canvas, App* app) {
    SquawkState* s = &app->s.squawk;
    SquawkPrefs* c = &app->cfg.squawk;
    const Phonetic* p = &phonetic[c->letter];
    char glyph[2] = {c->letter < 26 ? (char)('A' + c->letter) : (char)('0' + c->letter - 26), '\0'};
    tools_header(canvas, app, "ICAO ALPHABET", c->letter < 26 ? "letters" : "digits");
    hh_big_text(canvas, 4, 15, glyph, 4);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 34, 24, p->word);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 34, 35, p->say);

    // Le morse, l'element joue en gras
    int32_t x = 34;
    for(uint8_t i = 0; p->morse[i]; i++) {
        bool now = s->play && s->play - 1 == i;
        int32_t w = p->morse[i] == '-' ? 9 : 3;
        if(now) {
            canvas_draw_box(canvas, x - 1, 39, w + 2, 6);
        } else {
            canvas_draw_box(canvas, x, 40, w, 3);
        }
        x += w + 3;
    }
    tools_hint(canvas, app, s->play ? "playing..." : "OK: play the morse code");
}

static void tick_icao(App* app) {
    SquawkState* s = &app->s.squawk;
    if(!s->play) return;
    const char* m = phonetic[app->cfg.squawk.letter].morse;
    if(s->wait) {
        s->wait--;
        // Le son tient pendant l'element, puis un silence d'une unite
        bool on = s->wait >= MORSE_UNIT;
        hh_tone(app, on ? 750.0f : 0.0f, 1.0f);
        hh_led(app, on ? HhLedGreen : HhLedOff);
        return;
    }
    if(!m[s->play - 1] || !m[s->play]) {
        s->play = 0;
        hh_tone(app, 0, 0);
        hh_led(app, HhLedOff);
        return;
    }
    s->play++;
    s->wait = (uint8_t)((m[s->play - 1] == '-' ? 3 : 1) * MORSE_UNIT + MORSE_UNIT);
}

static void input_icao(App* app, InputKey key, InputType type) {
    SquawkState* s = &app->s.squawk;
    SquawkPrefs* c = &app->cfg.squawk;
    int32_t d = lr(key);
    if(key == InputKeyUp) d = -1;
    if(key == InputKeyDown) d = 1;
    if(d) {
        c->letter = (uint8_t)wrap_add(c->letter, d * step(type, 1, 1), 36);
        s->play = 0;
        s->wait = 0;
        hh_tone(app, 0, 0);
        hh_led(app, HhLedOff);
        prefs_touch(app);
    } else if(key == InputKeyOk && type == InputTypeShort) {
        s->play = 1;
        s->wait = (uint8_t)((phonetic[c->letter].morse[0] == '-' ? 3 : 1) * MORSE_UNIT + MORSE_UNIT);
    }
}

/* =====================================================================
 * Transpondeur
 * ===================================================================== */

typedef struct {
    uint16_t code; // octal
    const char* line1;
    const char* line2;
} SquawkCode;

static const SquawkCode codes[] = {
    {07500, "Unlawful interference", "(hijack)"},
    {07600, "Radio failure", "lost communications"},
    {07700, "Emergency", "distress or urgency"},
    {07000, "VFR, no code assigned", "Europe and most of ICAO"},
    {01200, "VFR, no code assigned", "USA, Canada, Australia"},
    {02000, "No code assigned", "entering SSR airspace"},
    {01000, "Mode S: ATC uses", "the flight ID (Europe)"},
    {07400, "Lost link", "unmanned aircraft"},
    {07777, "Military interceptor", "never squawk it"},
};

static void draw_transponder(Canvas* canvas, App* app) {
    SquawkState* s = &app->s.squawk;
    SquawkPrefs* c = &app->cfg.squawk;
    char digits[5];
    for(uint8_t i = 0; i < 4; i++) digits[i] = (char)('0' + ((c->xpdr >> (9 - 3 * i)) & 7));
    digits[4] = '\0';
    tools_header(canvas, app, "TRANSPONDER", "mode C");

    // La face du transpondeur
    canvas_draw_rframe(canvas, 2, 13, 124, 30, 3);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 7, 21, "SQUAWK");
    canvas_draw_str(canvas, 7, 39, "ALT");
    bool ident = s->ident && (app->ticks / 5) % 2 == 0;
    if(ident) canvas_draw_str(canvas, 7, 30, "IDENT");
    canvas_draw_str_aligned(canvas, 121, 21, AlignRight, AlignBottom, "R");
    if(app->ticks % 20 < 2) canvas_draw_disc(canvas, 118, 28, 2); // interrogation radar
    for(uint8_t i = 0; i < 4; i++) {
        char d[2] = {digits[i], '\0'};
        hh_big_text(canvas, 40 + i * 17, 18, d, 2);
        if(i == s->field) canvas_draw_box(canvas, 39 + i * 17, 35, 12, 2);
    }

    const SquawkCode* found = NULL;
    for(size_t i = 0; i < COUNT_OF(codes); i++) {
        if(codes[i].code == c->xpdr) found = &codes[i];
    }
    canvas_set_font(canvas, found ? FontPrimary : FontSecondary);
    canvas_draw_str(canvas, 3, 53, found ? found->line1 : "Code given by ATC");
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 3, 62, found ? found->line2 : "digits 0 to 7 only");
}

static void tick_transponder(App* app) {
    SquawkState* s = &app->s.squawk;
    if(s->ident) s->ident--;
}

static void input_transponder(App* app, InputKey key, InputType type) {
    SquawkState* s = &app->s.squawk;
    SquawkPrefs* c = &app->cfg.squawk;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(key == InputKeyLeft) s->field = (uint8_t)((s->field + 3) % 4);
    if(key == InputKeyRight) s->field = (uint8_t)((s->field + 1) % 4);
    if(key == InputKeyOk) s->ident = 18 * 1000 / HH_TICK_MS; // IDENT dure environ 18 s
    int32_t d = key == InputKeyUp ? 1 : key == InputKeyDown ? -1 : 0;
    if(!d) return;
    uint8_t shift = (uint8_t)(9 - 3 * s->field);
    uint16_t digit = (uint16_t)wrap_add((c->xpdr >> shift) & 7, d, 8);
    c->xpdr = (uint16_t)((c->xpdr & ~(7u << shift)) | (uint16_t)(digit << shift));
    prefs_touch(app);
}

/* =====================================================================
 * Signaux lumineux de la tour
 * ===================================================================== */

typedef struct {
    const char* name;
    uint8_t color; // 0 vert, 1 rouge, 2 blanc, 3 rouge et vert
    uint8_t flash; // 0 fixe, 1 eclats, 2 fusee
    const char* air;
    const char* ground;
} LightSignal;

static const LightSignal lights[7] = {
    {"Steady green", 0, 0, "Cleared to land", "Cleared for take-off"},
    {"Green flashes", 0, 1, "Return for landing", "Cleared to taxi"},
    {"Steady red", 1, 0, "Give way, keep circling", "Stop"},
    {"Red flashes", 1, 1, "Airport unsafe, don't land", "Taxi clear of landing area"},
    {"White flashes", 2, 1, "Land here, go to apron", "Return to starting point"},
    {"Red flare", 1, 2, "Do not land for now", "-"},
    {"Red-green (USA)", 3, 1, "Exercise extreme caution", "Exercise extreme caution"},
};

static bool light_on(const LightSignal* l, uint32_t ticks, bool* red) {
    *red = l->color == 1;
    if(l->color == 3) *red = (ticks / 10) % 2 == 1;
    if(l->flash == 0) return true;
    if(l->flash == 2) return ticks % 40 < 12; // une fusee de temps en temps
    if(l->color == 3) return true;
    return ticks % 10 < 5;
}

static void draw_lights(Canvas* canvas, App* app) {
    SquawkPrefs* c = &app->cfg.squawk;
    const LightSignal* l = &lights[c->light];
    char buf[24];
    snprintf(buf, sizeof(buf), "%u/7", c->light + 1);
    tools_header(canvas, app, "LIGHT SIGNALS", buf);

    // La lampe de la tour, et ses rayons quand elle est allumee
    bool red;
    bool on = light_on(l, app->ticks, &red);
    canvas_draw_box(canvas, 3, 14, 13, 8);
    canvas_draw_line(canvas, 7, 22, 5, 28);
    canvas_draw_line(canvas, 12, 22, 14, 28);
    canvas_draw_frame(canvas, 16, 15, 3, 6);
    if(on) {
        for(int8_t r = -2; r <= 2; r++) canvas_draw_line(canvas, 21, 18 + r, 28, 18 + r * 3);
    }
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 33, 22, l->name);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 33, 29, on ? (l->color == 2 ? "white" : red ? "red" : "green") : "");

    canvas_draw_str(canvas, 2, 37, "IN FLIGHT");
    canvas_draw_str(canvas, 2, 53, "ON THE GROUND");
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 46, l->air);
    canvas_draw_str(canvas, 2, 62, l->ground);
}

static void tick_lights(App* app) {
    const LightSignal* l = &lights[app->cfg.squawk.light];
    bool red;
    bool on = light_on(l, app->ticks, &red);
    if(!on) {
        hh_led(app, HhLedOff);
    } else if(l->color == 2) {
        hh_led(app, HhLedWhite);
    } else {
        hh_led(app, red ? HhLedRed : HhLedGreen);
    }
}

static void input_lights(App* app, InputKey key, InputType type) {
    SquawkPrefs* c = &app->cfg.squawk;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    int32_t d = key == InputKeyDown || key == InputKeyRight ? 1 : key == InputKeyUp || key == InputKeyLeft ? -1 : 0;
    if(!d) return;
    c->light = (uint8_t)wrap_add(c->light, d, 7);
    prefs_touch(app);
}

/* =====================================================================
 * Module
 * ===================================================================== */

void squawk_enter(App* app) {
    UNUSED(app);
}

void squawk_tick(App* app) {
    if(app->mode == ModeIcao) tick_icao(app);
    if(app->mode == ModeTransponder) tick_transponder(app);
    if(app->mode == ModeLightGun) tick_lights(app);
}

void squawk_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    switch(app->mode) {
    case ModeWindTri:
        draw_wind(canvas, app);
        break;
    case ModeCrosswind:
        draw_crosswind(canvas, app);
        break;
    case ModeAirspeed:
        draw_airspeed(canvas, app);
        break;
    case ModeFuel:
        draw_fuel(canvas, app);
        break;
    case ModeAtmos:
        draw_atmos(canvas, app);
        break;
    case ModeIcao:
        draw_icao(canvas, app);
        break;
    case ModeTransponder:
        draw_transponder(canvas, app);
        break;
    default:
        draw_lights(canvas, app);
        break;
    }
}

void squawk_input(App* app, InputKey key, InputType type) {
    if(type == InputTypeRelease || type == InputTypePress) return;
    switch(app->mode) {
    case ModeWindTri:
        input_wind(app, key, type);
        break;
    case ModeCrosswind:
        input_crosswind(app, key, type);
        break;
    case ModeAirspeed:
        input_airspeed(app, key, type);
        break;
    case ModeFuel:
        input_fuel(app, key, type);
        break;
    case ModeAtmos:
        input_atmos(app, key, type);
        break;
    case ModeIcao:
        input_icao(app, key, type);
        break;
    case ModeTransponder:
        input_transponder(app, key, type);
        break;
    default:
        input_lights(app, key, type);
        break;
    }
}
