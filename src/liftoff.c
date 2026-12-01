/*
 * Flipverse - src/liftoff.c
 * Utilise par : Liftoff
 *
 * Outils de fusee modele reduit :
 * - Motors : les moteurs courants (Estes, AeroTech), leur classe et leur courbe de poussee ;
 * - Apogee : le vol simule jusqu'a l'apogee (OK : la courbe), le retard d'ejection conseille ;
 * - Parachute : le diametre pour une vitesse de descente ;
 * - Range safety : taille du terrain et distance des spectateurs (code de securite de la NAR) ;
 * - Countdown : un compte a rebours avec la LED et le buzzer. Il n'allume rien : la mise a feu
 *   reste sur le boitier de lancement, avec sa cle de securite.
 * Les calculs sont dans rocket.c. Les choix sont gardes dans liftoff.bin.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

#define LIFTOFF_MAGIC 0x4C4F4631 // "LOF1"

void liftoff_prefs_init(App* app) {
    LiftoffPrefs* c = &app->cfg.liftoff;
    c->motor = 4; // C6
    c->dry_g = 60;
    c->diam_mm = 25;
    c->cd100 = 75;
    c->rod_dm = 9;
    c->descent10 = 45;
    c->chute_cd100 = 80;
    c->safety_class = 4;
    c->count_s = 10;
    prefs_open(app, "liftoff.bin", LIFTOFF_MAGIC, sizeof(LiftoffPrefs));
    if(c->motor >= rocket_motor_count) c->motor = 4;
    if(c->dry_g < 5 || c->dry_g > 2000) c->dry_g = 60;
    if(c->diam_mm < 10) c->diam_mm = 25;
    if(c->cd100 < 20 || c->cd100 > 200) c->cd100 = 75;
    if(c->descent10 < 20) c->descent10 = 45;
    if(c->chute_cd100 < 30) c->chute_cd100 = 80;
    if(c->safety_class >= rocket_class_count()) c->safety_class = 4;
    if(c->count_s < 3 || c->count_s > 60) c->count_s = 10;
}

/* ---------- Petits outils ---------- */

static int32_t clamp_add(int32_t value, int32_t delta, int32_t lo, int32_t hi) {
    value += delta;
    return value < lo ? lo : value > hi ? hi : value;
}

static int32_t wrap_add(int32_t value, int32_t delta, int32_t modulo) {
    value = (value + delta) % modulo;
    return value < 0 ? value + modulo : value;
}

static int32_t step(InputType type, int32_t fine, int32_t fast) {
    return type == InputTypeRepeat ? fast : fine;
}

static const Motor* motor_of(const App* app) {
    return &rocket_motors[app->cfg.liftoff.motor];
}

static void spec_of(const App* app, RocketSpec* r) {
    const LiftoffPrefs* c = &app->cfg.liftoff;
    r->dry_g = c->dry_g;
    r->diam_mm = c->diam_mm;
    r->cd = c->cd100 / 100.0f;
    r->rod_m = c->rod_dm / 10.0f;
}

static void ensure_flight(App* app) {
    LiftoffState* s = &app->s.liftoff;
    if(s->valid) return;
    RocketSpec r;
    spec_of(app, &r);
    rocket_simulate(motor_of(app), &r, &s->flight);
    s->valid = true;
}

static void fmt_motor(char* out, size_t size, const Motor* m) {
    snprintf(out, size, "%s %s", m->maker, m->name);
}

// Courbe de poussee d'un moteur dans un cadre
static void draw_curve(Canvas* canvas, const Motor* m, int32_t x, int32_t y, int32_t w, int32_t h, float peak) {
    canvas_draw_line(canvas, x, y + h, x + w, y + h);
    canvas_draw_line(canvas, x, y, x, y + h);
    int32_t px = x, py = y + h;
    for(int32_t i = 0; i <= w; i++) {
        float t = m->curve_s * i / w;
        int32_t yy = y + h - (int32_t)lroundf(rocket_thrust(m, t) / peak * h);
        if(i) canvas_draw_line(canvas, px, py, x + i, yy);
        px = x + i;
        py = yy;
    }
}

/* =====================================================================
 * Moteurs
 * ===================================================================== */

static void draw_motors(Canvas* canvas, App* app) {
    const Motor* m = motor_of(app);
    const RocketClass* cls = rocket_class(rocket_class_of(m->impulse));
    char buf[64], a[16], b[16], c[16];
    snprintf(buf, sizeof(buf), "%u/%u", app->cfg.liftoff.motor + 1, rocket_motor_count);
    tools_header(canvas, app, "MOTORS", buf);

    canvas_set_font(canvas, FontPrimary);
    fmt_motor(buf, sizeof(buf), m);
    canvas_draw_str(canvas, 2, 20, buf);
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(buf, sizeof(buf), "class %s, delays %s", cls->name, m->delays);
    canvas_draw_str(canvas, 2, 27, buf);

    float peak = 0.0f;
    for(uint8_t i = 0; i < MOTOR_CURVE; i++) {
        if(m->curve[i] / 10.0f > peak) peak = m->curve[i] / 10.0f;
    }
    canvas_set_font(canvas, FontSecondary);
    tools_fixed(a, sizeof(a), m->impulse, 1);
    tools_fixed(b, sizeof(b), m->avg_thrust, 1);
    tools_fixed(c, sizeof(c), peak, 0);
    snprintf(buf, sizeof(buf), "%s Ns, avg %s N, peak %s", a, b, c);
    canvas_draw_str(canvas, 2, 36, buf);
    tools_fixed(a, sizeof(a), m->burn_s, 2);
    snprintf(buf, sizeof(buf), "burn %s s, %u mm, %ld g", a, m->diameter_mm, lroundf(m->total_g));
    canvas_draw_str(canvas, 2, 45, buf);

    // La courbe de poussee sur toute la largeur
    draw_curve(canvas, m, 2, 48, 124, 15, peak);
}

static void input_motors(App* app, InputKey key, InputType type) {
    LiftoffPrefs* c = &app->cfg.liftoff;
    UNUSED(type);
    int32_t d = key == InputKeyRight || key == InputKeyDown ? 1 : key == InputKeyLeft || key == InputKeyUp ? -1 : 0;
    if(!d) return;
    c->motor = (uint8_t)wrap_add(c->motor, d, rocket_motor_count);
    app->s.liftoff.valid = false;
    prefs_touch(app);
}

/* =====================================================================
 * Apogee
 * ===================================================================== */

static void draw_apogee_graph(Canvas* canvas, App* app) {
    LiftoffState* s = &app->s.liftoff;
    const RocketFlight* f = &s->flight;
    char buf[40], a[16];
    tools_header(canvas, app, "FLIGHT", "OK: numbers");
    if(!f->ok || f->trace_n < 2) {
        canvas_draw_str(canvas, 2, 36, "No liftoff: too heavy");
        return;
    }
    int32_t x0 = 4, y0 = 61, w = 120, h = 44;
    canvas_draw_line(canvas, x0, y0, x0 + w, y0);
    canvas_draw_line(canvas, x0, y0 - h, x0, y0);
    float top = f->apogee_m > 1.0f ? f->apogee_m : 1.0f;
    int32_t px = x0, py = y0;
    for(uint8_t i = 1; i < f->trace_n; i++) {
        int32_t x = x0 + i * w / (f->trace_n - 1);
        int32_t y = y0 - (int32_t)lroundf(f->trace[i] / top * h);
        canvas_draw_line(canvas, px, py, x, y);
        px = x;
        py = y;
    }
    // Fin de poussee : un trait, apogee : un point et sa hauteur
    const Motor* m = motor_of(app);
    int32_t xb = x0 + (int32_t)lroundf(m->curve_s / f->apogee_s * w);
    for(int32_t y = y0 - h; y < y0; y += 3) canvas_draw_dot(canvas, xb, y);
    canvas_draw_disc(canvas, px, py, 2);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, xb + 2, y0 - 2, "burnout");
    tools_fixed(a, sizeof(a), f->apogee_s, 1);
    snprintf(buf, sizeof(buf), "apogee %ld m at %s s", lroundf(f->apogee_m), a);
    canvas_draw_str(canvas, x0 + 4, 21, buf);
}

static void draw_apogee(Canvas* canvas, App* app) {
    LiftoffState* s = &app->s.liftoff;
    LiftoffPrefs* c = &app->cfg.liftoff;
    const Motor* m = motor_of(app);
    char buf[64], val[32], a[16];
    ensure_flight(app);
    if(s->view == 1) {
        draw_apogee_graph(canvas, app);
        return;
    }
    tools_header(canvas, app, "APOGEE", "");
    tools_field(canvas, app, 0, 11, 63, "Motor", m->name, s->field == 0);
    snprintf(val, sizeof(val), "%u g", c->dry_g);
    tools_field(canvas, app, 64, 11, 64, "Mass", val, s->field == 1);
    snprintf(val, sizeof(val), "%u mm", c->diam_mm);
    tools_field(canvas, app, 0, 20, 63, "Diam", val, s->field == 2);
    tools_fixed(val, sizeof(val), c->cd100 / 100.0f, 2);
    tools_field(canvas, app, 64, 20, 64, "Cd", val, s->field == 3);
    tools_fixed(a, sizeof(a), c->rod_dm / 10.0f, 1);
    snprintf(val, sizeof(val), "%s m", a);
    tools_field(canvas, app, 0, 29, 63, "Rod", val, s->field == 4);

    const RocketFlight* f = &s->flight;
    canvas_set_font(canvas, FontSecondary);
    tools_fixed(a, sizeof(a), f->thrust_weight, 1);
    snprintf(buf, sizeof(buf), "T/W %s", a);
    canvas_draw_str(canvas, 68, 37, buf);
    if(!f->ok) {
        canvas_draw_str(canvas, 2, 50, "Too heavy for this motor:");
        canvas_draw_str(canvas, 2, 59, "it stays on the pad");
        return;
    }
    canvas_set_font(canvas, FontPrimary);
    snprintf(buf, sizeof(buf), "%ld m  %ld ft", lroundf(f->apogee_m), lroundf(f->apogee_m / 0.3048f));
    canvas_draw_str(canvas, 2, 48, buf);
    canvas_set_font(canvas, FontSecondary);
    float ideal = f->apogee_s - m->curve_s;
    uint8_t delay = rocket_best_delay(m, ideal);
    tools_fixed(a, sizeof(a), ideal, 1);
    if(delay == 255) {
        snprintf(buf, sizeof(buf), "Delay %s s: none fits", a);
    } else {
        snprintf(buf, sizeof(buf), "Use %s-%u (ideal %s s)", m->name, delay, a);
    }
    canvas_draw_str(canvas, 2, 57, buf);
    canvas_set_font(canvas, FontBatteryPercent);
    const char* warn = f->rod_speed < 13.7f ? "!" : "";
    snprintf(buf, sizeof(buf), "top %ld m/s, rod %ld m/s%s", lroundf(f->max_speed), lroundf(f->rod_speed), warn);
    canvas_draw_str(canvas, 2, 63, buf);
}

static void input_apogee(App* app, InputKey key, InputType type) {
    LiftoffState* s = &app->s.liftoff;
    LiftoffPrefs* c = &app->cfg.liftoff;
    if(key == InputKeyOk) {
        if(type == InputTypeShort) s->view ^= 1;
        return;
    }
    if(s->view == 1) return;
    if(key == InputKeyUp) s->field = (uint8_t)((s->field + 4) % 5);
    if(key == InputKeyDown) s->field = (uint8_t)((s->field + 1) % 5);
    int32_t d = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!d) return;
    if(s->field == 0) c->motor = (uint8_t)wrap_add(c->motor, d, rocket_motor_count);
    if(s->field == 1) c->dry_g = (uint16_t)clamp_add(c->dry_g, d * step(type, 1, 10), 5, 2000);
    if(s->field == 2) c->diam_mm = (uint8_t)clamp_add(c->diam_mm, d * step(type, 1, 5), 10, 120);
    if(s->field == 3) c->cd100 = (uint8_t)clamp_add(c->cd100, d * step(type, 1, 5), 20, 200);
    if(s->field == 4) c->rod_dm = (uint8_t)clamp_add(c->rod_dm, d, 3, 30);
    s->valid = false;
    prefs_touch(app);
}

/* =====================================================================
 * Parachute
 * ===================================================================== */

static void draw_chute(Canvas* canvas, App* app) {
    LiftoffState* s = &app->s.liftoff;
    LiftoffPrefs* c = &app->cfg.liftoff;
    const Motor* m = motor_of(app);
    char buf[64], val[32], a[16];
    ensure_flight(app);
    // Masse a la descente : la fusee et le moteur vide
    float mass = c->dry_g + m->total_g - m->prop_g;
    float v = c->descent10 / 10.0f;
    float cd = c->chute_cd100 / 100.0f;
    float d = rocket_chute_diameter_m(mass, v, cd);
    tools_header(canvas, app, "PARACHUTE", m->name);
    snprintf(val, sizeof(val), "%ld g", lroundf(mass));
    tools_field(canvas, app, 0, 11, 63, "Mass", val, false);
    tools_fixed(a, sizeof(a), v, 1);
    snprintf(val, sizeof(val), "%s m/s", a);
    tools_field(canvas, app, 64, 11, 64, "Fall", val, s->field == 0);
    tools_fixed(val, sizeof(val), cd, 2);
    tools_field(canvas, app, 0, 20, 63, "Cd", val, s->field == 1);
    const char* kind = cd < 0.7f ? "streamer?" : cd < 1.0f ? "flat sheet" : cd < 1.3f ? "hemisphere" : "toroidal";
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 68, 27, kind);

    canvas_set_font(canvas, FontPrimary);
    snprintf(buf, sizeof(buf), "Diameter %ld cm", lroundf(d * 100.0f));
    canvas_draw_str(canvas, 2, 41, buf);
    canvas_set_font(canvas, FontSecondary);
    tools_fixed(a, sizeof(a), 0.5f * mass / 1000.0f * v * v, 1);
    snprintf(buf, sizeof(buf), "%ld in, lands with %s J", lroundf(d / 0.0254f), a);
    canvas_draw_str(canvas, 2, 51, buf);
    if(s->flight.ok) {
        canvas_set_font(canvas, FontBatteryPercent);
        snprintf(buf, sizeof(buf), "Descent from %ld m: %ld s", lroundf(s->flight.apogee_m), lroundf(s->flight.apogee_m / v));
        canvas_draw_str(canvas, 2, 57, buf);
        snprintf(buf, sizeof(buf), "4 m/s wind: drift %ld m", lroundf(s->flight.apogee_m / v * 4.0f));
        canvas_draw_str(canvas, 2, 63, buf);
    }
}

static void input_chute(App* app, InputKey key, InputType type) {
    LiftoffState* s = &app->s.liftoff;
    LiftoffPrefs* c = &app->cfg.liftoff;
    if(key == InputKeyUp || key == InputKeyDown || key == InputKeyOk) s->field ^= 1;
    int32_t d = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!d) return;
    if(s->field == 0) c->descent10 = (uint8_t)clamp_add(c->descent10, d * step(type, 1, 5), 20, 120);
    if(s->field == 1) c->chute_cd100 = (uint8_t)clamp_add(c->chute_cd100, d * step(type, 5, 10), 30, 220);
    prefs_touch(app);
}

/* =====================================================================
 * Securite du terrain
 * ===================================================================== */

static void draw_safety(Canvas* canvas, App* app) {
    LiftoffPrefs* c = &app->cfg.liftoff;
    const RocketClass* cls = rocket_class(c->safety_class);
    char buf[64], a[16];
    tools_header(canvas, app, "RANGE SAFETY", "NAR code");
    if(cls->name[1]) {
        // 1/4A, 1/2A : les grandes lettres n'ont pas de barre de fraction
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str(canvas, 4, 28, cls->name);
    } else {
        hh_big_text(canvas, 8, 14, cls->name, 3);
    }
    canvas_set_font(canvas, FontBatteryPercent);
    tools_fixed(a, sizeof(a), cls->max_ns, cls->max_ns < 1.0f ? 2 : cls->max_ns < 10.0f ? 1 : 0);
    snprintf(buf, sizeof(buf), "<=%s Ns", a);
    canvas_draw_str(canvas, 3, 43, buf);

    int32_t x = 40;
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, x, 19, "Site, smallest side");
    canvas_set_font(canvas, FontPrimary);
    snprintf(buf, sizeof(buf), "%u ft  %ld m", cls->site_ft, lroundf(cls->site_ft * 0.3048f));
    canvas_draw_str(canvas, x, 29, buf);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, x, 39, "Spectators at least");
    canvas_set_font(canvas, FontPrimary);
    snprintf(buf, sizeof(buf), "%u ft  %ld m", cls->distance_ft, lroundf(cls->distance_ft * 0.3048f));
    canvas_draw_str(canvas, x, 49, buf);
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(buf, sizeof(buf), "cluster/staged: %u ft", cls->complex_ft);
    canvas_draw_str(canvas, 3, 57, buf);
    canvas_draw_str(canvas, 3, 63, "Local rules come first");
}

static void input_safety(App* app, InputKey key, InputType type) {
    LiftoffPrefs* c = &app->cfg.liftoff;
    UNUSED(type);
    int32_t d = key == InputKeyRight || key == InputKeyDown ? 1 : key == InputKeyLeft || key == InputKeyUp ? -1 : 0;
    if(!d) return;
    c->safety_class = (uint8_t)clamp_add(c->safety_class, d, 0, rocket_class_count() - 1);
    prefs_touch(app);
}

/* =====================================================================
 * Compte a rebours
 * ===================================================================== */

#define COUNT_TICKS_PER_S (1000 / HH_TICK_MS)

static int32_t count_left(const App* app) {
    const LiftoffState* s = &app->s.liftoff;
    if(!s->running) return app->cfg.liftoff.count_s;
    int32_t elapsed = (int32_t)(app->ticks - s->start) / COUNT_TICKS_PER_S;
    return app->cfg.liftoff.count_s - elapsed;
}

static void draw_count(Canvas* canvas, App* app) {
    LiftoffState* s = &app->s.liftoff;
    char buf[16];
    tools_header(canvas, app, "COUNTDOWN", s->running ? "OK: abort" : "no ignition");
    if(s->done) {
        hh_big_center(canvas, 20, "LIFTOFF", 2);
        // La fusee qui part, en dessin
        int32_t t = (int32_t)(app->ticks - s->start) - app->cfg.liftoff.count_s * COUNT_TICKS_PER_S;
        int32_t y = 52 - t;
        if(y > 36) {
            canvas_draw_box(canvas, 62, y, 4, 8);
            canvas_draw_line(canvas, 64, y + 9, 63 + (t & 1), y + 13);
        }
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str_aligned(canvas, 64, 63, AlignCenter, AlignBottom, "OK: again");
        return;
    }
    int32_t left = count_left(app);
    snprintf(buf, sizeof(buf), "%ld", (long)(left < 0 ? 0 : left));
    hh_big_center(canvas, 16, buf, 4);
    canvas_set_font(canvas, FontSecondary);
    if(!s->running) {
        canvas_draw_str_aligned(canvas, 64, 55, AlignCenter, AlignBottom, "Range clear? Sky clear?");
        canvas_set_font(canvas, FontBatteryPercent);
        canvas_draw_str_aligned(canvas, 64, 63, AlignCenter, AlignBottom, "Up/Down: time  OK: start");
    } else {
        canvas_draw_str_aligned(canvas, 64, 55, AlignCenter, AlignBottom, left <= 3 ? "Arm the launcher" : "Counting down");
    }
}

static void tick_count(App* app) {
    LiftoffState* s = &app->s.liftoff;
    if(!s->running || s->done) {
        if(!s->done) hh_led(app, HhLedOff);
        return;
    }
    int32_t left = count_left(app);
    uint32_t in_second = (app->ticks - s->start) % COUNT_TICKS_PER_S;
    if(left != s->last_second) {
        s->last_second = (int8_t)left;
        if(left > 0) {
            hh_beep(app, left <= 3 ? 1760.0f : 880.0f, 120);
        } else {
            s->done = true;
            hh_beep(app, 1320.0f, 900);
            hh_led(app, HhLedGreen);
            hh_vibro(app);
            return;
        }
    }
    // LED rouge : un eclat par seconde, deux dans les trois dernieres
    bool on = in_second < 3 || (left <= 3 && in_second >= 10 && in_second < 13);
    hh_led(app, on ? HhLedRed : HhLedOff);
}

static void input_count(App* app, InputKey key, InputType type) {
    LiftoffState* s = &app->s.liftoff;
    LiftoffPrefs* c = &app->cfg.liftoff;
    if(key == InputKeyOk && type == InputTypeShort) {
        if(s->running && !s->done) {
            s->running = false; // abandon
            hh_led(app, HhLedOff);
            hh_beep(app, 220.0f, 400);
        } else {
            s->running = true;
            s->done = false;
            s->start = app->ticks;
            s->last_second = (int8_t)(c->count_s + 1);
            hh_led(app, HhLedOff);
        }
        return;
    }
    if(s->running) return;
    int32_t d = key == InputKeyUp || key == InputKeyRight ? 1 : key == InputKeyDown || key == InputKeyLeft ? -1 : 0;
    if(!d) return;
    c->count_s = (uint8_t)clamp_add(c->count_s, d * step(type, 1, 5), 3, 60);
    prefs_touch(app);
}

/* =====================================================================
 * Module
 * ===================================================================== */

void liftoff_enter(App* app) {
    app->s.liftoff.valid = false;
}

void liftoff_tick(App* app) {
    if(app->mode == ModeLaunchCount) tick_count(app);
}

void liftoff_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    switch(app->mode) {
    case ModeMotors:
        draw_motors(canvas, app);
        break;
    case ModeApogee:
        draw_apogee(canvas, app);
        break;
    case ModeChute:
        draw_chute(canvas, app);
        break;
    case ModeRangeSafety:
        draw_safety(canvas, app);
        break;
    default:
        draw_count(canvas, app);
        break;
    }
}

void liftoff_input(App* app, InputKey key, InputType type) {
    if(type == InputTypeRelease || type == InputTypePress) return;
    switch(app->mode) {
    case ModeMotors:
        input_motors(app, key, type);
        break;
    case ModeApogee:
        input_apogee(app, key, type);
        break;
    case ModeChute:
        input_chute(app, key, type);
        break;
    case ModeRangeSafety:
        input_safety(app, key, type);
        break;
    default:
        input_count(app, key, type);
        break;
    }
}
