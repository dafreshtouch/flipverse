/*
 * Flipverse - src/slingshot.c
 * Utilise par : Slingshot
 *
 * Un jeu de puzzle d'assistance gravitationnelle : lancer une sonde, froler les planetes
 * pour atteindre la cible avec le moins de carburant possible. Douze niveaux, des planetes
 * fixes ou en orbite (le bon moment compte), une trajectoire en pointilles pour viser.
 * Gauche / Droite : direction, Haut / Bas : puissance, OK : tir, puis OK : une poussee
 * en vol (quand le niveau en donne). Les etoiles de chaque niveau sont gardees dans
 * slingshot.bin. La physique et les niveaux sont dans sling.c.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

#define SLING_MAGIC 0x534C4731 // "SLG1"
#define RAD         (3.14159265f / 180.0f)
#define BOOST       0.3f // pixels par tick
#define BOOST_FUEL  3

enum {
    PhaseLevels,
    PhaseAim,
    PhaseFlight,
    PhaseWon,
    PhaseLost,
};

void slingshot_prefs_init(App* app) {
    SlingPrefs* c = &app->cfg.sling;
    prefs_open(app, "slingshot.bin", SLING_MAGIC, sizeof(SlingPrefs));
    for(uint8_t i = 0; i < SLING_LEVELS; i++) {
        if(c->stars[i] > 3) c->stars[i] = 0;
    }
    if(c->level >= SLING_LEVELS) c->level = 0;
}

// Un niveau est ouvert si le precedent est reussi
static bool unlocked(const App* app, uint8_t level) {
    return level == 0 || app->cfg.sling.stars[level - 1] > 0;
}

static void start_level(App* app, uint8_t level) {
    SlingState* s = &app->s.sling;
    const SlingLevel* lv = sling_level(level);
    memset(s, 0, sizeof(SlingState));
    s->level = level;
    s->phase = PhaseAim;
    s->power = 10;
    // Vise d'abord vers la cible
    s->angle = atan2f(lv->ty - lv->sy, lv->tx - lv->sx) / RAD;
    if(s->angle < 0.0f) s->angle += 360.0f;
    s->angle = (float)(((int32_t)lroundf(s->angle) + 1) / 2 * 2);
    s->boosts = lv->boosts;
    app->cfg.sling.level = level;
    prefs_touch(app);
}

static int8_t clamp8(float v) {
    return (int8_t)(v < -127.0f ? -127 : v > 127.0f ? 127 : lroundf(v));
}

static void update_preview(App* app) {
    SlingState* s = &app->s.sling;
    const SlingLevel* lv = sling_level(s->level);
    float px = lv->sx, py = lv->sy, vx, vy;
    sling_launch(s->power, s->angle, &vx, &vy);
    uint8_t n = 0;
    uint8_t want = lv->preview < SLING_PREVIEW ? lv->preview : SLING_PREVIEW;
    for(uint32_t k = 0; n < want; k++) {
        if(sling_step(lv, s->t * 4 + k, &px, &py, &vx, &vy)) break;
        if(k % 8 == 7) {
            s->preview_x[n] = clamp8(px);
            s->preview_y[n] = clamp8(py);
            n++;
        }
    }
    s->preview_n = n;
}

static void launch(App* app) {
    SlingState* s = &app->s.sling;
    const SlingLevel* lv = sling_level(s->level);
    s->px = lv->sx;
    s->py = lv->sy;
    sling_launch(s->power, s->angle, &s->vx, &s->vy);
    s->fuel = sling_launch_speed_fuel(s->power);
    s->phase = PhaseFlight;
    s->flight_t = 0;
    s->trail_n = 0;
    s->trail_head = 0;
    hh_beep(app, 440.0f + s->power * 30.0f, 80);
}

static void end_flight(App* app, uint8_t result) {
    SlingState* s = &app->s.sling;
    const SlingLevel* lv = sling_level(s->level);
    if(result == 1) {
        s->phase = PhaseWon;
        s->stars = s->fuel <= lv->par + 2 ? 3 : s->fuel <= lv->par * 2 + 4 ? 2 : 1;
        SlingPrefs* c = &app->cfg.sling;
        if(s->stars > c->stars[s->level]) {
            c->stars[s->level] = s->stars;
            prefs_touch(app);
        }
        hh_beep(app, 1320.0f, 200);
        hh_led(app, HhLedGreen);
    } else {
        s->phase = PhaseLost;
        s->reason = result;
        hh_beep(app, 150.0f, 300);
        if(result == 2) hh_vibro(app);
        hh_led(app, HhLedRed);
    }
}

/* ---------- Dessin ---------- */

static void draw_body(Canvas* canvas, const SlingBody* b, uint32_t t) {
    float fx, fy;
    sling_body_pos(b, t, &fx, &fy);
    int32_t x = lroundf(fx), y = lroundf(fy), r = b->radius;
    switch(b->style) {
    case 1: // anneau
        canvas_draw_disc(canvas, x, y, r);
        canvas_draw_line(canvas, x - r - 4, y + 1, x + r + 4, y - 1);
        break;
    case 2: // rayee
        canvas_draw_circle(canvas, x, y, r);
        for(int32_t dy = -r + 2; dy < r; dy += 3) {
            int32_t w = (int32_t)sqrtf((float)(r * r - dy * dy));
            canvas_draw_line(canvas, x - w + 1, y + dy, x + w - 1, y + dy);
        }
        break;
    case 3: // tramee
        canvas_draw_circle(canvas, x, y, r);
        for(int32_t dy = -r + 1; dy < r; dy++) {
            for(int32_t dx = -r + 1; dx < r; dx++) {
                if(dx * dx + dy * dy < r * r && ((dx + dy) & 1) == 0) canvas_draw_dot(canvas, x + dx, y + dy);
            }
        }
        break;
    default:
        canvas_draw_disc(canvas, x, y, r);
        break;
    }
    // Orbite en pointilles
    if(b->orbit_r > 0.0f) {
        for(int32_t a = 0; a < 360; a += 15) {
            canvas_draw_dot(canvas, lroundf(b->x + b->orbit_r * cosf(a * RAD)), lroundf(b->y + b->orbit_r * sinf(a * RAD)));
        }
    }
}

static void draw_field(Canvas* canvas, App* app) {
    SlingState* s = &app->s.sling;
    const SlingLevel* lv = sling_level(s->level);
    // Etoiles du fond, toujours les memes pour un niveau
    uint32_t seed = 977u * (s->level + 1);
    for(uint8_t i = 0; i < 18; i++) {
        seed = seed * 1103515245u + 12345u;
        canvas_draw_dot(canvas, (int32_t)((seed >> 16) % HH_W), (int32_t)((seed >> 8) % HH_H));
    }
    for(uint8_t i = 0; i < lv->bodies; i++) draw_body(canvas, &lv->body[i], s->t);
    // Cible : un cercle qui respire, et son centre
    int32_t tr = lv->target_r + ((s->t / 4) % 2);
    canvas_draw_circle(canvas, lroundf(lv->tx), lroundf(lv->ty), tr);
    canvas_draw_dot(canvas, lroundf(lv->tx), lroundf(lv->ty));
    // Pas de tir
    int32_t sx = lroundf(lv->sx), sy = lroundf(lv->sy);
    canvas_draw_frame(canvas, sx - 2, sy - 2, 5, 5);
}

static void draw_levels(Canvas* canvas, App* app) {
    SlingPrefs* c = &app->cfg.sling;
    char buf[24];
    uint8_t total = 0;
    for(uint8_t i = 0; i < SLING_LEVELS; i++) total += c->stars[i];
    snprintf(buf, sizeof(buf), "%u/%u stars", total, SLING_LEVELS * 3);
    tools_header(canvas, app, "SLINGSHOT", buf);
    canvas_set_font(canvas, FontSecondary);
    for(uint8_t i = 0; i < SLING_LEVELS; i++) {
        int32_t x = 2 + (i % 4) * 31, y = 12 + (i / 4) * 13;
        bool sel = i == c->level;
        if(sel) {
            canvas_draw_rbox(canvas, x, y, 29, 12, 2);
            hh_bg(canvas, app);
        } else {
            canvas_draw_rframe(canvas, x, y, 29, 12, 2);
        }
        if(unlocked(app, i)) {
            snprintf(buf, sizeof(buf), "%u", i + 1);
            canvas_draw_str(canvas, x + 3, y + 9, buf);
            for(uint8_t k = 0; k < 3; k++) {
                int32_t sx = x + 15 + k * 4;
                if(k < c->stars[i]) {
                    canvas_draw_box(canvas, sx, y + 4, 3, 3);
                } else {
                    canvas_draw_dot(canvas, sx + 1, y + 5);
                }
            }
        } else {
            canvas_draw_str(canvas, x + 3, y + 9, "--");
        }
        hh_fg(canvas, app);
    }
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 2, 63, sling_level(c->level)->name);
    canvas_draw_str_aligned(canvas, 126, 63, AlignRight, AlignBottom, unlocked(app, c->level) ? "OK: play" : "locked");
}

static void draw_play(Canvas* canvas, App* app) {
    SlingState* s = &app->s.sling;
    const SlingLevel* lv = sling_level(s->level);
    char buf[32];
    draw_field(canvas, app);

    if(s->phase == PhaseAim) {
        for(uint8_t i = 0; i < s->preview_n; i++) canvas_draw_dot(canvas, s->preview_x[i], s->preview_y[i]);
        // Canon : un trait dans la direction de tir
        canvas_draw_line(canvas, lroundf(lv->sx), lroundf(lv->sy), lroundf(lv->sx + 7.0f * cosf(s->angle * RAD)),
                         lroundf(lv->sy + 7.0f * sinf(s->angle * RAD)));
    } else {
        // Trainee de la sonde, puis la sonde
        for(uint8_t i = 0; i < s->trail_n; i++) {
            uint8_t k = (uint8_t)((s->trail_head + SLING_TRAIL - 1 - i) % SLING_TRAIL);
            if(i % 2 == 0) canvas_draw_dot(canvas, s->trail_x[k], s->trail_y[k]);
        }
        if(s->phase == PhaseFlight || s->phase == PhaseWon) {
            canvas_draw_disc(canvas, lroundf(s->px), lroundf(s->py), 1);
        }
    }

    // Bandeau : niveau, carburant, puissance
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(buf, sizeof(buf), "%u %s", s->level + 1, lv->name);
    canvas_draw_str(canvas, 1, 6, buf);
    if(s->phase == PhaseAim) {
        snprintf(buf, sizeof(buf), "power %u", s->power);
        canvas_draw_str_aligned(canvas, 127, 6, AlignRight, AlignBottom, buf);
        canvas_draw_frame(canvas, 96, 59, 31, 5);
        canvas_draw_box(canvas, 97, 60, s->power, 3);
        snprintf(buf, sizeof(buf), "par %u", lv->par);
        canvas_draw_str(canvas, 1, 63, buf);
    } else if(s->phase == PhaseFlight) {
        snprintf(buf, sizeof(buf), "fuel %u", s->fuel);
        canvas_draw_str_aligned(canvas, 127, 6, AlignRight, AlignBottom, buf);
        if(s->boosts) {
            snprintf(buf, sizeof(buf), "OK: boost (%u)", s->boosts);
            canvas_draw_str(canvas, 1, 63, buf);
        }
    }

    if(s->phase == PhaseWon || s->phase == PhaseLost) {
        hh_bg(canvas, app);
        canvas_draw_box(canvas, 14, 18, 100, 30);
        hh_fg(canvas, app);
        canvas_draw_rframe(canvas, 14, 18, 100, 30, 3);
        canvas_set_font(canvas, FontPrimary);
        if(s->phase == PhaseWon) {
            canvas_draw_str_aligned(canvas, 64, 29, AlignCenter, AlignBottom, "ON TARGET");
            for(uint8_t k = 0; k < 3; k++) {
                int32_t x = 52 + k * 10;
                if(k < s->stars) {
                    canvas_draw_disc(canvas, x, 34, 3);
                } else {
                    canvas_draw_circle(canvas, x, 34, 3);
                }
            }
            canvas_set_font(canvas, FontBatteryPercent);
            snprintf(buf, sizeof(buf), "fuel %u, par %u  OK: next", s->fuel, lv->par);
        } else {
            static const char* const why[] = {"", "", "CRASHED", "LOST IN SPACE", "OUT OF TIME"};
            canvas_draw_str_aligned(canvas, 64, 31, AlignCenter, AlignBottom, why[s->reason < 5 ? s->reason : 3]);
            canvas_set_font(canvas, FontBatteryPercent);
            snprintf(buf, sizeof(buf), "OK: try again");
        }
        canvas_draw_str_aligned(canvas, 64, 45, AlignCenter, AlignBottom, buf);
    }
}

/* ---------- Module ---------- */

void slingshot_enter(App* app) {
    app->s.sling.phase = PhaseLevels;
}

void slingshot_tick(App* app) {
    SlingState* s = &app->s.sling;
    if(s->phase == PhaseLevels) return;
    s->t++;
    if(s->phase == PhaseAim) {
        update_preview(app);
        return;
    }
    if(s->phase != PhaseFlight) return;
    const SlingLevel* lv = sling_level(s->level);
    for(uint8_t k = 0; k < 4; k++) {
        uint8_t r = sling_step(lv, (s->t - 1) * 4 + k, &s->px, &s->py, &s->vx, &s->vy);
        if(r) {
            end_flight(app, r);
            return;
        }
    }
    s->flight_t++;
    if(s->flight_t % 2 == 0) {
        s->trail_x[s->trail_head] = clamp8(s->px);
        s->trail_y[s->trail_head] = clamp8(s->py);
        s->trail_head = (uint8_t)((s->trail_head + 1) % SLING_TRAIL);
        if(s->trail_n < SLING_TRAIL) s->trail_n++;
    }
    if(s->flight_t >= SLING_MAX_TICKS) end_flight(app, 4);
}

void slingshot_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    if(app->s.sling.phase == PhaseLevels) {
        draw_levels(canvas, app);
    } else {
        draw_play(canvas, app);
    }
}

void slingshot_input(App* app, InputKey key, InputType type) {
    SlingState* s = &app->s.sling;
    SlingPrefs* c = &app->cfg.sling;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    switch(s->phase) {
    case PhaseLevels:
        if(key == InputKeyRight) c->level = (uint8_t)((c->level + 1) % SLING_LEVELS);
        if(key == InputKeyLeft) c->level = (uint8_t)((c->level + SLING_LEVELS - 1) % SLING_LEVELS);
        if(key == InputKeyDown) c->level = (uint8_t)((c->level + 4) % SLING_LEVELS);
        if(key == InputKeyUp) c->level = (uint8_t)((c->level + SLING_LEVELS - 4) % SLING_LEVELS);
        if(key == InputKeyOk && type == InputTypeShort && unlocked(app, c->level)) start_level(app, c->level);
        break;
    case PhaseAim: {
        float step = type == InputTypeRepeat ? 4.0f : 1.0f;
        if(key == InputKeyLeft) s->angle -= step;
        if(key == InputKeyRight) s->angle += step;
        if(s->angle < 0.0f) s->angle += 360.0f;
        if(s->angle >= 360.0f) s->angle -= 360.0f;
        if(key == InputKeyUp && s->power < 30) s->power++;
        if(key == InputKeyDown && s->power > 1) s->power--;
        if(key == InputKeyOk && type == InputTypeShort) launch(app);
        break;
    }
    case PhaseFlight:
        if(key == InputKeyOk && type == InputTypeShort && s->boosts) {
            // Poussee dans le sens de la marche
            float v = sqrtf(s->vx * s->vx + s->vy * s->vy);
            if(v > 0.01f) {
                s->vx += s->vx / v * BOOST;
                s->vy += s->vy / v * BOOST;
            }
            s->boosts--;
            s->fuel += BOOST_FUEL;
            hh_beep(app, 880.0f, 40);
        }
        break;
    default:
        if(key == InputKeyOk && type == InputTypeShort) {
            hh_led(app, HhLedOff);
            if(s->phase == PhaseWon && s->level + 1 < SLING_LEVELS) {
                start_level(app, s->level + 1);
            } else if(s->phase == PhaseWon) {
                s->phase = PhaseLevels;
            } else {
                start_level(app, s->level);
            }
        }
        break;
    }
}
