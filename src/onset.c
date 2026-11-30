/*
 * Flippywood - src/onset.c
 * Utilise par : FW Toolbox
 *
 * Outils de tournage et de photo :
 * - Slate : clap numerique. Bobine, sequence, prise, cadence, et timecode a l'heure du jour
 *   (23.976, 24, 25, 29.97 drop frame, 30). OK = clap : bip de 1 kHz, eclair de l'ecran et
 *   de la LED, timecode fige 2 s. Le timecode suit l'horloge du Flipper : il ne se cale pas
 *   sur un enregistreur, la synchro se fait sur le bip et l'eclair.
 * - Timelapse : intervalle et nombre de photos pour une duree d'evenement et une duree de
 *   clip, avec un minuteur qui bipe a chaque photo.
 * - ND filter : temps de pose avec un filtre gris neutre, et compte a rebours pour la pose B.
 * - Depth of field : limites de nettete et distance hyperfocale.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

/* ---------- Tables ---------- */

#define FPS_COUNT 5
#define FPS_DF 3 // 29.97 drop frame
static const char* const fps_label[FPS_COUNT] = {"23.98", "24", "25", "29.97", "30"};
static const uint8_t fps_nominal[FPS_COUNT] = {24, 24, 25, 30, 30};

#define SLATE_CLAP_TICKS 40 // 2 s de timecode fige apres le clap
#define SLATE_FLASH_TICKS 3

#define TL_EVENTS 17
static const uint16_t tl_event_min[TL_EVENTS] = {1, 2, 5, 10, 15, 20, 30, 45, 60, 90, 120, 180, 240, 360, 480, 720, 1440};
#define TL_CLIPS 9
static const uint8_t tl_clip_s[TL_CLIPS] = {5, 10, 15, 20, 30, 45, 60, 90, 120};
#define TL_RATES 3
static const uint8_t tl_rate[TL_RATES] = {24, 25, 30};

#define SHUTTERS 19
static const uint16_t shutter_den[SHUTTERS] = {8000, 4000, 2000, 1000, 500, 250, 125, 60, 30, 15, 8, 4, 2, 1, 1, 1, 1, 1, 1};
static const uint8_t shutter_num[SHUTTERS] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4, 8, 15, 30};
#define ND_MAX_STOPS 16

#define SENSORS 5
static const char* const sensor_name[SENSORS] = {"FF", "APS-C", "S35", "M4/3", "1in"};
static const uint8_t sensor_coc_um[SENSORS] = {30, 20, 25, 15, 11}; // cercle de confusion
#define FOCALS 19
static const uint16_t focal_mm[FOCALS] = {8, 10, 12, 14, 16, 18, 20, 24, 28, 35, 50, 70, 85, 100, 135, 200, 300, 400, 600};
#define APERTURES 11
static const uint8_t aperture_x10[APERTURES] = {12, 14, 18, 20, 28, 40, 56, 80, 110, 160, 220};
#define DISTANCES 15
static const uint16_t distance_cm[DISTANCES] = {30, 50, 70, 100, 150, 200, 300, 500, 700, 1000, 1500, 2000, 3000, 5000, 10000};

/* ---------- Entree ---------- */

void onset_enter(App* app) {
    tools_load(app);
    ToolboxSettings* tb = &app->tb;
    if(tb->roll < 1 || tb->roll > 999) tb->roll = 1;
    if(tb->scene < 1 || tb->scene > 999) tb->scene = 1;
    if(tb->take < 1 || tb->take > 99) tb->take = 1;
    if(tb->fps >= FPS_COUNT) tb->fps = 2;
    if(tb->tl_event >= TL_EVENTS) tb->tl_event = 8;
    if(tb->tl_clip >= TL_CLIPS) tb->tl_clip = 1;
    if(tb->tl_fps >= TL_RATES) tb->tl_fps = 1;
    if(tb->nd_shutter >= SHUTTERS) tb->nd_shutter = 6;
    if(tb->nd_stops < 1 || tb->nd_stops > ND_MAX_STOPS) tb->nd_stops = 10;
    if(tb->dof_sensor >= SENSORS) tb->dof_sensor = 0;
    if(tb->dof_focal >= FOCALS) tb->dof_focal = 10;
    if(tb->dof_aperture >= APERTURES) tb->dof_aperture = 5;
    if(tb->dof_distance >= DISTANCES) tb->dof_distance = 5;
    app->s.tool.last_second = 0xFF;
}

/* ---------- Slate ---------- */

// Timecode a l'heure du jour, a la cadence choisie
static void slate_timecode(App* app, char* out, size_t size) {
    ToolState* t = &app->s.tool;
    uint8_t h, m, s, mo, d;
    uint16_t y;
    hh_clock(&h, &m, &s, &y, &mo, &d);
    uint32_t ms = s == t->last_second ? furi_get_tick() - t->second_tick : 0;
    if(ms > 999) ms = 999;
    if(app->tb.fps == FPS_DF) {
        // 29.97 i/s depuis minuit, puis numerotation drop frame : on saute les images 0 et 1
        // de chaque minute, sauf toutes les 10 minutes
        uint32_t day_ms = ((uint32_t)h * 3600u + (uint32_t)m * 60u + s) * 1000u + ms;
        uint32_t frames = day_ms * 30u / 1001u;
        uint32_t tens = frames / 17982u, rest = frames % 17982u;
        frames += 18u * tens + (rest >= 2u ? 2u * ((rest - 2u) / 1798u) : 0u);
        snprintf(
            out,
            size,
            "%02lu:%02lu:%02lu;%02lu",
            (unsigned long)((frames / 108000u) % 24u),
            (unsigned long)((frames / 1800u) % 60u),
            (unsigned long)((frames / 30u) % 60u),
            (unsigned long)(frames % 30u));
    } else {
        uint32_t ff = ms * fps_nominal[app->tb.fps] / 1000u;
        snprintf(out, size, "%02u:%02u:%02u:%02lu", (unsigned)h, (unsigned)m, (unsigned)s, (unsigned long)ff);
    }
}

static void slate_tick(App* app) {
    ToolState* t = &app->s.tool;
    uint8_t h, m, s, mo, d;
    uint16_t y;
    hh_clock(&h, &m, &s, &y, &mo, &d);
    if(s != t->last_second) {
        t->last_second = s;
        t->second_tick = furi_get_tick();
    }
    if(t->clap && --t->clap == SLATE_CLAP_TICKS - SLATE_FLASH_TICKS) hh_led(app, HhLedOff);
}

static void draw_slate(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    char buf[64];

    // Eclair du clap : ecran plein, visible par la camera
    if(t->clap > SLATE_CLAP_TICKS - SLATE_FLASH_TICKS) {
        hh_fg(canvas, app);
        canvas_draw_box(canvas, 0, 0, HH_W, HH_H);
        hh_bg(canvas, app);
        hh_big_center(canvas, 18, "CLAP", 4);
        hh_fg(canvas, app);
        return;
    }

    static const int32_t col_x[4] = {0, 26, 64, 94};
    static const int32_t col_w[4] = {26, 38, 30, 34};
    static const char* const labels[4] = {"ROLL", "SCENE", "TAKE", "FPS"};
    for(uint8_t i = 0; i < 4; i++) {
        int32_t x = col_x[i];
        hh_fg(canvas, app);
        if(t->field == i) {
            canvas_draw_box(canvas, x, 0, col_w[i], 26);
            hh_bg(canvas, app);
        }
        canvas_set_font(canvas, FontBatteryPercent);
        canvas_draw_str(canvas, x + 2, 7, i == 3 && tb->fps == FPS_DF ? "FPS DF" : labels[i]);
        if(i == 1 || i == 2) {
            snprintf(buf, sizeof(buf), "%u", (unsigned)(i == 1 ? tb->scene : tb->take));
            hh_big_text(canvas, x + 2, 10, buf, 2);
        } else {
            canvas_set_font(canvas, FontPrimary);
            if(i == 0) {
                snprintf(buf, sizeof(buf), "%03u", (unsigned)tb->roll);
            } else {
                snprintf(buf, sizeof(buf), "%s", fps_label[tb->fps]);
            }
            canvas_draw_str(canvas, x + 2, 21, buf);
        }
        hh_fg(canvas, app);
    }
    canvas_draw_line(canvas, 0, 27, HH_W - 1, 27);

    // Timecode : HH:MM:SS en grand, les images a cote
    if(t->clap) {
        snprintf(buf, sizeof(buf), "%s", t->clap_tc);
    } else {
        slate_timecode(app, buf, sizeof(buf));
    }
    char frames[4] = {buf[8], buf[9], buf[10], '\0'};
    buf[8] = '\0';
    canvas_set_font(canvas, FontBigNumbers);
    int32_t wm = canvas_string_width(canvas, buf);
    canvas_set_font(canvas, FontKeyboard);
    int32_t wf = canvas_string_width(canvas, frames);
    int32_t x0 = (HH_W - wm - wf - 1) / 2;
    canvas_set_font(canvas, FontBigNumbers);
    canvas_draw_str(canvas, x0, 46, buf);
    canvas_set_font(canvas, FontKeyboard);
    canvas_draw_str(canvas, x0 + wm + 1, 46, frames);

    canvas_set_font(canvas, FontBatteryPercent);
    if(t->clap) {
        snprintf(buf, sizeof(buf), "CLAP  S%u T%u", (unsigned)tb->scene, (unsigned)tb->take);
        canvas_draw_str_aligned(canvas, HH_W / 2, 55, AlignCenter, AlignBottom, buf);
    } else {
        uint8_t h, m, s, mo, d;
        uint16_t y;
        hh_clock(&h, &m, &s, &y, &mo, &d);
        snprintf(buf, sizeof(buf), "TIME OF DAY  %02u.%02u.%04u", (unsigned)d, (unsigned)mo, (unsigned)y);
        canvas_draw_str_aligned(canvas, HH_W / 2, 55, AlignCenter, AlignBottom, buf);
    }
    tools_hint(canvas, app, "OK clap   long OK: take+1");
}

static void slate_input(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(key == InputKeyOk && type == InputTypeShort) {
        slate_timecode(app, t->clap_tc, sizeof(t->clap_tc));
        t->clap = SLATE_CLAP_TICKS;
        hh_beep(app, 1000.0f, 100); // le "pop" de synchro
        hh_led(app, HhLedGreen);
        return;
    }
    if(key == InputKeyOk && type == InputTypeLong) {
        tb->take = tb->take >= 99 ? 1 : tb->take + 1;
        hh_beep(app, 1760.0f, 50);
        tools_touch(app);
        return;
    }
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(key == InputKeyLeft) t->field = (uint8_t)((t->field + 3) % 4);
    if(key == InputKeyRight) t->field = (uint8_t)((t->field + 1) % 4);
    int32_t delta = key == InputKeyUp ? 1 : key == InputKeyDown ? -1 : 0;
    if(!delta) return;
    if(t->field == 0) tb->roll = (uint16_t)CLAMP((int32_t)tb->roll + delta, 999, 1);
    if(t->field == 1) {
        tb->scene = (uint16_t)CLAMP((int32_t)tb->scene + delta, 999, 1);
        tb->take = 1; // nouvelle sequence : on repart a la prise 1
    }
    if(t->field == 2) tb->take = (uint16_t)CLAMP((int32_t)tb->take + delta, 99, 1);
    if(t->field == 3) tb->fps = tools_step(tb->fps, FPS_COUNT, delta);
    tools_touch(app);
}

/* ---------- Timelapse ---------- */

static uint32_t tl_photos(const ToolboxSettings* tb) {
    return (uint32_t)tl_clip_s[tb->tl_clip] * tl_rate[tb->tl_fps];
}

static uint32_t tl_interval_ms(const ToolboxSettings* tb) {
    return (uint32_t)tl_event_min[tb->tl_event] * 60000u / tl_photos(tb);
}

static void fmt_minutes(char* out, size_t size, uint32_t minutes) {
    if(minutes < 60) {
        snprintf(out, size, "%lu min", (unsigned long)minutes);
    } else if(minutes % 60) {
        snprintf(out, size, "%lu h %02lu", (unsigned long)(minutes / 60), (unsigned long)(minutes % 60));
    } else {
        snprintf(out, size, "%lu h", (unsigned long)(minutes / 60));
    }
}

static void timelapse_tick(App* app) {
    ToolState* t = &app->s.tool;
    if(t->flash && --t->flash == 0) hh_led(app, HhLedOff);
    if(!t->running) return;
    uint32_t photos = tl_photos(&app->tb), interval = tl_interval_ms(&app->tb);
    uint32_t elapsed = furi_get_tick() - t->start;
    // Photo n a l'instant (n - 1) x intervalle, la premiere tout de suite
    while(t->running && elapsed >= (uint32_t)t->shots * interval) {
        t->shots++;
        t->flash = 2;
        hh_led(app, HhLedGreen);
        if(t->shots >= photos) {
            t->running = false;
            hh_beep(app, 1046.0f, 400);
            hh_vibro(app);
        } else {
            hh_beep(app, 2093.0f, 40);
        }
    }
}

static void draw_timelapse(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    char buf[64], val[32];
    uint32_t photos = tl_photos(tb), interval = tl_interval_ms(tb);

    snprintf(buf, sizeof(buf), "x%lu", (unsigned long)(tl_event_min[tb->tl_event] * 60u / tl_clip_s[tb->tl_clip]));
    tools_header(canvas, app, "TIMELAPSE", buf);
    fmt_minutes(val, sizeof(val), tl_event_min[tb->tl_event]);
    tools_field(canvas, app, 0, 11, HH_W, "Event lasts", val, t->field == 0);
    snprintf(val, sizeof(val), "%u s", (unsigned)tl_clip_s[tb->tl_clip]);
    tools_field(canvas, app, 0, 20, HH_W, "Clip length", val, t->field == 1);
    snprintf(val, sizeof(val), "%u fps", (unsigned)tl_rate[tb->tl_fps]);
    tools_field(canvas, app, 0, 29, HH_W, "Frame rate", val, t->field == 2);

    canvas_set_font(canvas, FontPrimary);
    tools_duration(val, sizeof(val), (float)interval / 1000.0f);
    if(interval >= 9950 && interval < 59500) {
        tools_fixed(val, sizeof(val), (float)interval / 1000.0f, 1);
        snprintf(val + strlen(val), sizeof(val) - strlen(val), " s");
    }
    snprintf(buf, sizeof(buf), "Every %s", val);
    canvas_draw_str(canvas, 2, 47, buf);
    canvas_set_font(canvas, FontSecondary);
    snprintf(buf, sizeof(buf), "%lu photos", (unsigned long)photos);
    canvas_draw_str_aligned(canvas, 126, 47, AlignRight, AlignBottom, buf);

    if(t->running || t->shots) {
        uint32_t elapsed = furi_get_tick() - t->start;
        uint32_t next = (uint32_t)t->shots * interval;
        snprintf(buf, sizeof(buf), "Shot %u/%lu", (unsigned)t->shots, (unsigned long)photos);
        canvas_set_font(canvas, FontBatteryPercent);
        canvas_draw_str(canvas, 2, 55, buf);
        if(t->running) {
            tools_duration(val, sizeof(val), (float)(next - elapsed) / 1000.0f);
            snprintf(buf, sizeof(buf), "next in %s", val);
        } else {
            snprintf(buf, sizeof(buf), "done");
        }
        canvas_draw_str_aligned(canvas, 126, 55, AlignRight, AlignBottom, buf);
        canvas_draw_frame(canvas, 2, 57, 124, 3);
        canvas_draw_box(canvas, 2, 57, (size_t)(124u * t->shots / photos), 3);
        if(t->flash) canvas_draw_box(canvas, 0, 38, 4, 12); // repere visuel de declenchement
        return;
    }
    tools_hint(canvas, app, "OK start interval timer");
}

static void timelapse_input(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(key == InputKeyOk && type == InputTypeShort) {
        t->running = !t->running;
        if(t->running) {
            t->start = furi_get_tick();
            t->shots = 0;
        } else {
            hh_led(app, HhLedOff);
        }
        return;
    }
    if(key == InputKeyUp) t->field = (uint8_t)((t->field + 2) % 3);
    if(key == InputKeyDown) t->field = (uint8_t)((t->field + 1) % 3);
    int32_t delta = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!delta || t->running) return;
    if(t->field == 0) tb->tl_event = tools_step(tb->tl_event, TL_EVENTS, delta);
    if(t->field == 1) tb->tl_clip = tools_step(tb->tl_clip, TL_CLIPS, delta);
    if(t->field == 2) tb->tl_fps = tools_step(tb->tl_fps, TL_RATES, delta);
    t->shots = 0;
    tools_touch(app);
}

/* ---------- Filtre ND ---------- */

static float nd_exposure(const ToolboxSettings* tb) {
    float base = (float)shutter_num[tb->nd_shutter] / (float)shutter_den[tb->nd_shutter];
    return base * (float)(1u << tb->nd_stops);
}

static void nd_name(char* out, size_t size, uint8_t stops) {
    // Noms du commerce : ND1000 pour 10 diaphragmes (2^10 = 1024)
    static const uint16_t names[ND_MAX_STOPS + 1] = {
        1, 2, 4, 8, 16, 32, 64, 128, 256, 500, 1000, 2000, 4000, 8000, 16000, 32000, 64000};
    snprintf(out, size, "ND%u", (unsigned)names[stops]);
}

static void nd_tick(App* app) {
    ToolState* t = &app->s.tool;
    if(t->flash) t->flash--;
    if(!t->running) return;
    uint32_t total = (uint32_t)(nd_exposure(&app->tb) * 1000.0f);
    uint32_t elapsed = furi_get_tick() - t->start;
    if(elapsed >= total) {
        t->running = false;
        t->flash = 60; // "DONE" pendant 3 s
        hh_led(app, HhLedGreen);
        hh_beep(app, 1046.0f, 600);
        hh_vibro(app);
        return;
    }
    uint32_t left_s = (total - elapsed + 999u) / 1000u;
    if(left_s <= 3 && left_s != t->beeped) {
        t->beeped = (uint8_t)left_s;
        hh_beep(app, 1568.0f, 60);
    }
}

static void draw_nd(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    char buf[64], val[32];
    float exposure = nd_exposure(tb);

    snprintf(buf, sizeof(buf), "%u stops", (unsigned)tb->nd_stops);
    tools_header(canvas, app, "ND FILTER", buf);
    tools_duration(val, sizeof(val), (float)shutter_num[tb->nd_shutter] / (float)shutter_den[tb->nd_shutter]);
    tools_field(canvas, app, 0, 11, HH_W, "Metered, no filter", val, t->field == 0);
    nd_name(val, sizeof(val), tb->nd_stops);
    tools_field(canvas, app, 0, 20, HH_W, "Filter", val, t->field == 1);

    if(t->running) {
        uint32_t total = (uint32_t)(exposure * 1000.0f);
        uint32_t left = total - (furi_get_tick() - t->start);
        uint32_t left_s = (left + 999u) / 1000u;
        if(left_s >= 3600) {
            snprintf(buf, sizeof(buf), "%lu:%02lu:%02lu", (unsigned long)(left_s / 3600), (unsigned long)(left_s / 60 % 60), (unsigned long)(left_s % 60));
        } else {
            snprintf(buf, sizeof(buf), "%02lu:%02lu", (unsigned long)(left_s / 60), (unsigned long)(left_s % 60));
        }
        canvas_set_font(canvas, FontBigNumbers);
        canvas_draw_str_aligned(canvas, HH_W / 2, 49, AlignCenter, AlignBottom, buf);
        canvas_draw_frame(canvas, 2, 52, 124, 4);
        canvas_draw_box(canvas, 2, 52, (size_t)(124.0f * (float)(total - left) / (float)total), 4);
        tools_hint(canvas, app, "EXPOSING   OK stop");
        return;
    }
    if(t->flash) {
        hh_big_center(canvas, 34, "DONE", 2);
        tools_hint(canvas, app, "close the shutter");
        return;
    }
    tools_duration(val, sizeof(val), exposure);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 2, 37, "EXPOSURE WITH THE FILTER");
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 49, val);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 126, 49, AlignRight, AlignBottom, exposure > 30.5f ? "Bulb mode" : "Set on camera");
    tools_hint(canvas, app, exposure >= 1.0f ? "OK start countdown" : "^v field   </> change");
}

static void nd_input(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(key == InputKeyOk && type == InputTypeShort) {
        if(t->running) {
            t->running = false;
            hh_led(app, HhLedOff);
        } else if(nd_exposure(tb) >= 1.0f) {
            t->running = true;
            t->start = furi_get_tick();
            t->beeped = 0;
            t->flash = 0;
            hh_led(app, HhLedRed);
            hh_beep(app, 1568.0f, 60);
        }
        return;
    }
    if(t->running) return;
    if(key == InputKeyUp || key == InputKeyDown) t->field = (uint8_t)(1 - t->field);
    int32_t delta = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!delta) return;
    if(t->field == 0) tb->nd_shutter = tools_step(tb->nd_shutter, SHUTTERS, delta);
    if(t->field == 1) tb->nd_stops = (uint8_t)CLAMP((int32_t)tb->nd_stops + delta, ND_MAX_STOPS, 1);
    t->flash = 0;
    hh_led(app, HhLedOff);
    tools_touch(app);
}

/* ---------- Profondeur de champ ---------- */

typedef struct {
    float near, far, hyperfocal; // mm, far < 0 = infini
} Dof;

static Dof dof_compute(const ToolboxSettings* tb) {
    float f = focal_mm[tb->dof_focal];
    float n = aperture_x10[tb->dof_aperture] / 10.0f;
    float c = sensor_coc_um[tb->dof_sensor] / 1000.0f;
    float s = distance_cm[tb->dof_distance] * 10.0f;
    Dof d;
    d.hyperfocal = f * f / (n * c) + f;
    d.near = s * (d.hyperfocal - f) / (d.hyperfocal + s - 2.0f * f);
    d.far = s < d.hyperfocal ? s * (d.hyperfocal - f) / (d.hyperfocal - s) : -1.0f;
    return d;
}

// Echelle logarithmique de 25 cm a 100 m, puis l'infini au bout
static int32_t dof_x(float mm) {
    if(mm < 0.0f || mm > 100000.0f) return 124;
    if(mm < 250.0f) mm = 250.0f;
    return 2 + (int32_t)(114.0f * logf(mm / 250.0f) / logf(400.0f));
}

static void draw_dof(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    char buf[64], val[32], val2[32];
    Dof d = dof_compute(tb);

    snprintf(buf, sizeof(buf), "CoC %u um", (unsigned)sensor_coc_um[tb->dof_sensor]);
    tools_header(canvas, app, "DEPTH OF FIELD", buf);
    tools_field(canvas, app, 0, 11, 63, "Sensor", sensor_name[tb->dof_sensor], t->field == 0);
    snprintf(val, sizeof(val), "%u mm", (unsigned)focal_mm[tb->dof_focal]);
    tools_field(canvas, app, 64, 11, 64, "Focal", val, t->field == 1);
    tools_fixed(val2, sizeof(val2), aperture_x10[tb->dof_aperture] / 10.0f, aperture_x10[tb->dof_aperture] % 10 ? 1 : 0);
    snprintf(val, sizeof(val), "f/%s", val2);
    tools_field(canvas, app, 0, 20, 63, "Aperture", val, t->field == 2);
    tools_distance(val, sizeof(val), distance_cm[tb->dof_distance] * 10.0f);
    tools_field(canvas, app, 64, 20, 64, "Focus", val, t->field == 3);

    canvas_set_font(canvas, FontSecondary);
    tools_distance(val, sizeof(val), d.near);
    if(d.far < 0.0f) {
        snprintf(val2, sizeof(val2), "infinity");
    } else {
        tools_distance(val2, sizeof(val2), d.far);
    }
    snprintf(buf, sizeof(buf), "Sharp %s to %s", val, val2);
    canvas_draw_str(canvas, 2, 38, buf);
    if(d.far < 0.0f) {
        snprintf(val, sizeof(val), "infinite");
    } else {
        tools_distance(val, sizeof(val), d.far - d.near);
    }
    tools_distance(val2, sizeof(val2), d.hyperfocal);
    snprintf(buf, sizeof(buf), "DoF %s  Hyperf. %s", val, val2);
    canvas_draw_str(canvas, 2, 47, buf);

    // Echelle des distances : zone nette en plein, mise au point en trait
    int32_t x0 = dof_x(d.near), x1 = d.far < 0.0f ? 126 : dof_x(d.far);
    canvas_draw_line(canvas, 2, 55, 125, 55);
    canvas_draw_box(canvas, x0, 51, (size_t)(x1 - x0 + 1), 4);
    int32_t xs = dof_x(distance_cm[tb->dof_distance] * 10.0f);
    canvas_draw_line(canvas, xs, 49, xs, 56);
    static const uint16_t ticks_m[] = {1, 10, 100};
    canvas_set_font(canvas, FontBatteryPercent);
    for(uint8_t i = 0; i < 3; i++) {
        int32_t x = dof_x(ticks_m[i] * 1000.0f);
        canvas_draw_line(canvas, x, 56, x, 57);
        if(i == 2) break; // pas de place pour "100m" a cote de "inf"
        snprintf(buf, sizeof(buf), "%um", (unsigned)ticks_m[i]);
        canvas_draw_str_aligned(canvas, x, 64, AlignCenter, AlignBottom, buf);
    }
    canvas_draw_str_aligned(canvas, 126, 64, AlignRight, AlignBottom, "inf");
}

static void dof_input(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(key == InputKeyUp) t->field = (uint8_t)((t->field + 3) % 4);
    if(key == InputKeyDown || key == InputKeyOk) t->field = (uint8_t)((t->field + 1) % 4);
    int32_t delta = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!delta) return;
    if(t->field == 0) tb->dof_sensor = tools_step(tb->dof_sensor, SENSORS, delta);
    if(t->field == 1) tb->dof_focal = tools_step(tb->dof_focal, FOCALS, delta);
    if(t->field == 2) tb->dof_aperture = tools_step(tb->dof_aperture, APERTURES, delta);
    if(t->field == 3) tb->dof_distance = tools_step(tb->dof_distance, DISTANCES, delta);
    tools_touch(app);
}

/* ---------- Aiguillage ---------- */

void onset_tick(App* app) {
    switch(app->mode) {
    case ModeSlate:
        slate_tick(app);
        break;
    case ModeTimelapse:
        timelapse_tick(app);
        break;
    case ModeNdFilter:
        nd_tick(app);
        break;
    default:
        break;
    }
}

void onset_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    switch(app->mode) {
    case ModeSlate:
        draw_slate(canvas, app);
        break;
    case ModeTimelapse:
        draw_timelapse(canvas, app);
        break;
    case ModeNdFilter:
        draw_nd(canvas, app);
        break;
    default:
        draw_dof(canvas, app);
        break;
    }
}

void onset_input(App* app, InputKey key, InputType type) {
    switch(app->mode) {
    case ModeSlate:
        slate_input(app, key, type);
        break;
    case ModeTimelapse:
        timelapse_input(app, key, type);
        break;
    case ModeNdFilter:
        nd_input(app, key, type);
        break;
    default:
        dof_input(app, key, type);
        break;
    }
}
