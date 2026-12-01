/*
 * Flipverse - src/richter.c
 * Utilise par : Richter
 *
 * Un sismographe avec un accelerometre MPU6050 sur l'I2C, 100 mesures par seconde :
 * - Drum : le trace qui defile, comme le tambour d'un sismographe, gain automatique ;
 * - Detector : le detecteur STA/LTA, son seuil et l'alarme ;
 * - Events : les seismes detectes, avec l'acceleration maximale et l'intensite ;
 * - Level : un niveau a bulle, avec la gravite mesuree ;
 * - Wiring : le branchement, et ce que le Flipper trouve.
 * La mesure tourne quel que soit l'ecran. Chaque seisme est ajoute a richter.csv sur la
 * carte SD. Les calculs sont dans seismo.c, le pilote dans mpu6050.c. Reglages dans richter.bin.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <furi_hal.h>
#include <math.h>

#define RICHTER_MAGIC 0x52435431 // "RCT1"
#define COLS          128
#define PER_COL       10 // echantillons par colonne du trace : 10 colonnes par seconde
#define TICKS_PER_S   (1000 / HH_TICK_MS)

typedef struct {
    Mpu6050 mpu;
    bool probed;
    uint32_t next_probe;
    Seismo seis;
    // Trace : minimum et maximum de chaque colonne, en mg
    int16_t col_min[COLS], col_max[COLS];
    uint8_t col_head, col_n;
    uint8_t col_fill;
    int16_t cur_min, cur_max;
    Quake events[QUAKE_MAX];
    uint8_t ev_count;
    uint32_t alarm_ticks;
    uint16_t now_mg; // agitation horizontale du moment
} RichterHw;

static RichterHw rh;

void richter_prefs_init(App* app) {
    RichterPrefs* c = &app->cfg.richter;
    c->threshold10 = 40;
    c->axis = 0;
    c->alarm = 1;
    prefs_open(app, "richter.bin", RICHTER_MAGIC, sizeof(RichterPrefs));
    if(c->threshold10 < 15 || c->threshold10 > 200) c->threshold10 = 40;
    if(c->axis > 3) c->axis = 0;
    if(c->gain > 10) c->gain = 0;
    c->alarm = c->alarm ? 1 : 0;
    seismo_init(&rh.seis);
}

static void fmt_time(char* out, size_t size, uint32_t ts) {
    DateTime dt;
    datetime_timestamp_to_datetime(ts, &dt);
    snprintf(out, size, "%02u/%02u %02u:%02u", dt.day, dt.month, dt.hour, dt.minute);
}

static void save_event(const Quake* q) {
    char line[80], mmi[8];
    tools_fixed(mmi, sizeof(mmi), q->mmi10 / 10.0f, 1);
    int n = snprintf(line, sizeof(line), "%lu,%u,%u,%u.%u,%s\n", (unsigned long)q->start, q->duration_s, q->pga_mg,
                     q->freq10 / 10, q->freq10 % 10, mmi);
    if(n > 0) hh_append_data_file("richter.csv", line, (size_t)n);
}

/* ---------- Mesure, a chaque tick ---------- */

static void push_column_sample(const RichterPrefs* c) {
    const float* hp = rh.seis.hp;
    float v = c->axis < 3 ? hp[c->axis] : sqrtf(hp[0] * hp[0] + hp[1] * hp[1] + hp[2] * hp[2]);
    int32_t mg = (int32_t)lroundf(v * 1000.0f);
    if(mg > 32000) mg = 32000;
    if(mg < -32000) mg = -32000;
    if(rh.col_fill == 0) {
        rh.cur_min = rh.cur_max = (int16_t)mg;
    } else {
        if(mg < rh.cur_min) rh.cur_min = (int16_t)mg;
        if(mg > rh.cur_max) rh.cur_max = (int16_t)mg;
    }
    if(++rh.col_fill >= PER_COL) {
        rh.col_fill = 0;
        rh.col_min[rh.col_head] = rh.cur_min;
        rh.col_max[rh.col_head] = rh.cur_max;
        rh.col_head = (uint8_t)((rh.col_head + 1) % COLS);
        if(rh.col_n < COLS) rh.col_n++;
    }
}

void richter_background(App* app) {
    RichterPrefs* c = &app->cfg.richter;
    prefs_background(app);
    if(rh.alarm_ticks && --rh.alarm_ticks == 0) hh_led(app, HhLedOff);
    if(!rh.mpu.ok) {
        if(!rh.probed || (int32_t)(app->ticks - rh.next_probe) >= 0) {
            rh.probed = true;
            rh.next_probe = app->ticks + TICKS_PER_S;
            if(mpu6050_begin(&rh.mpu)) seismo_init(&rh.seis);
        }
        if(!rh.mpu.ok) return;
    }
    float samples[24][3];
    int32_t n = mpu6050_read(&rh.mpu, samples, 24);
    if(n < 0) return;
    uint32_t now = furi_hal_rtc_get_timestamp();
    float peak = 0.0f;
    for(int32_t i = 0; i < n; i++) {
        if(seismo_push(&rh.seis, samples[i], c->threshold10 / 10.0f, now) && c->alarm) {
            hh_beep(app, 1975.0f, 400);
            hh_led(app, HhLedRed);
            hh_vibro(app);
            rh.alarm_ticks = 3 * TICKS_PER_S;
        }
        push_column_sample(c);
        float h = sqrtf(rh.seis.hp[0] * rh.seis.hp[0] + rh.seis.hp[1] * rh.seis.hp[1]);
        if(h > peak) peak = h;
    }
    if(n) rh.now_mg = (uint16_t)(peak * 1000.0f > 65000.0f ? 65000.0f : peak * 1000.0f);
    if(rh.seis.event_ready) {
        rh.seis.event_ready = false;
        // Le plus recent en tete
        memmove(&rh.events[1], &rh.events[0], sizeof(Quake) * (QUAKE_MAX - 1));
        rh.events[0] = rh.seis.current;
        if(rh.ev_count < QUAKE_MAX) rh.ev_count++;
        save_event(&rh.seis.current);
    }
}

void richter_exit(App* app) {
    prefs_flush(app);
}

/* ---------- Ecrans ---------- */

static void draw_no_sensor(Canvas* canvas, App* app) {
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 64, 26, AlignCenter, AlignBottom, "No MPU6050 found");
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 38, AlignCenter, AlignBottom, "SDA pin 15, SCL pin 16");
    canvas_draw_str_aligned(canvas, 64, 48, AlignCenter, AlignBottom, "VCC pin 9, GND pin 18");
    tools_hint(canvas, app, "OK: wiring help");
}

// Pleine echelle 1-2-5 qui contient le trace
static int32_t trace_scale(const RichterPrefs* c) {
    if(c->gain) return 1 << c->gain;
    int32_t big = 2;
    for(uint8_t i = 0; i < rh.col_n; i++) {
        uint8_t k = (uint8_t)((rh.col_head + COLS - 1 - i) % COLS);
        int32_t a = rh.col_min[k] < 0 ? -rh.col_min[k] : rh.col_min[k];
        int32_t b = rh.col_max[k] < 0 ? -rh.col_max[k] : rh.col_max[k];
        if(a > big) big = a;
        if(b > big) big = b;
    }
    static const int32_t steps[] = {2, 5, 10, 20, 50, 100, 200, 500, 1000, 2000};
    for(size_t i = 0; i < COUNT_OF(steps); i++) {
        if(big <= steps[i]) return steps[i];
    }
    return 2000;
}

static void draw_drum(Canvas* canvas, App* app) {
    RichterPrefs* c = &app->cfg.richter;
    static const char* const axes[] = {"X", "Y", "Z", "all"};
    char buf[32];
    int32_t scale = trace_scale(c);
    snprintf(buf, sizeof(buf), "%s  +-%ld mg", axes[c->axis], (long)scale);
    tools_header(canvas, app, rh.seis.triggered ? "QUAKE!" : "DRUM", buf);
    if(!rh.mpu.ok) {
        draw_no_sensor(canvas, app);
        return;
    }
    bool magnitude = c->axis == 3;
    int32_t mid = magnitude ? 62 : 37, half = magnitude ? 50 : 25;
    // Graduations : une par seconde
    for(int32_t x = 127; x >= 0; x -= 10) canvas_draw_dot(canvas, x, magnitude ? 63 : mid);
    for(uint8_t i = 0; i < rh.col_n; i++) {
        uint8_t k = (uint8_t)((rh.col_head + COLS - rh.col_n + i) % COLS);
        int32_t x = 128 - rh.col_n + i;
        int32_t y0 = mid - rh.col_max[k] * half / scale, y1 = mid - rh.col_min[k] * half / scale;
        if(y0 < 11) y0 = 11;
        if(y1 > 63) y1 = 63;
        canvas_draw_line(canvas, x, y0, x, y1 < y0 ? y0 : y1);
    }
}

static void draw_detector(Canvas* canvas, App* app) {
    SensorScreenState* s = &app->s.sensor;
    RichterPrefs* c = &app->cfg.richter;
    char buf[40], a[16];
    tools_header(canvas, app, "DETECTOR", "STA/LTA");
    if(!rh.mpu.ok) {
        draw_no_sensor(canvas, app);
        return;
    }
    float ratio = seismo_ratio(&rh.seis);
    float thr = c->threshold10 / 10.0f;
    // Barre du rapport, echelle 0 a 2 x seuil
    canvas_draw_frame(canvas, 2, 13, 124, 9);
    int32_t w = (int32_t)(ratio / (2.0f * thr) * 122.0f);
    if(w > 122) w = 122;
    if(w > 0) canvas_draw_box(canvas, 3, 14, w, 7);
    canvas_draw_line(canvas, 64, 11, 64, 23);
    canvas_set_font(canvas, FontPrimary);
    bool blink = (app->ticks / 5) % 2 == 0;
    if(rh.seis.triggered) {
        if(blink) canvas_draw_str(canvas, 2, 34, "SHAKING!");
    } else {
        canvas_draw_str(canvas, 2, 34, rh.seis.n < 2 * SEISMO_RATE ? "Learning..." : "Quiet");
    }
    canvas_set_font(canvas, FontSecondary);
    tools_fixed(a, sizeof(a), ratio, 1);
    snprintf(buf, sizeof(buf), "ratio %s", a);
    canvas_draw_str_aligned(canvas, 126, 33, AlignRight, AlignBottom, buf);
    tools_fixed(a, sizeof(a), thr, 1);
    tools_field(canvas, app, 0, 37, 63, "Trigger", a, s->field == 0);
    tools_field(canvas, app, 64, 37, 64, "Alarm", c->alarm ? "on" : "off", s->field == 1);
    canvas_set_font(canvas, FontBatteryPercent);
    if(rh.ev_count) {
        const Quake* q = &rh.events[0];
        fmt_time(a, sizeof(a), q->start);
        snprintf(buf, sizeof(buf), "last %s, %u mg, %s", a, q->pga_mg, seismo_roman(q->mmi10 / 10.0f));
        canvas_draw_str(canvas, 2, 55, buf);
    } else {
        canvas_draw_str(canvas, 2, 55, "No quake detected yet");
    }
    snprintf(buf, sizeof(buf), "now %u mg, %lu samples", rh.now_mg, (unsigned long)rh.mpu.samples);
    canvas_draw_str(canvas, 2, 62, buf);
}

static void draw_events(Canvas* canvas, App* app) {
    SensorScreenState* s = &app->s.sensor;
    char buf[48], a[16];
    snprintf(buf, sizeof(buf), "%u", rh.ev_count);
    tools_header(canvas, app, "EVENTS", buf);
    if(!rh.ev_count) {
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 2, 26, "No quake yet. Each one is");
        canvas_draw_str(canvas, 2, 36, "saved in richter.csv on");
        canvas_draw_str(canvas, 2, 46, "the SD card.");
        return;
    }
    if(s->sel >= rh.ev_count) s->sel = 0;
    const Quake* q = &rh.events[s->sel];
    hh_big_text(canvas, 2, 14, seismo_roman(q->mmi10 / 10.0f), 3);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 2, 43, "intensity");
    canvas_set_font(canvas, FontSecondary);
    fmt_time(a, sizeof(a), q->start);
    canvas_draw_str(canvas, 56, 20, a);
    snprintf(buf, sizeof(buf), "PGA %u mg", q->pga_mg);
    canvas_draw_str(canvas, 56, 30, buf);
    tools_fixed(a, sizeof(a), q->pga_mg * 0.980665f, 0);
    snprintf(buf, sizeof(buf), "%s cm/s2", a);
    canvas_draw_str(canvas, 56, 39, buf);
    snprintf(buf, sizeof(buf), "%u s, %u.%u Hz", q->duration_s, q->freq10 / 10, q->freq10 % 10);
    canvas_draw_str(canvas, 56, 48, buf);
    snprintf(buf, sizeof(buf), "Up/Down: %u of %u", s->sel + 1, rh.ev_count);
    tools_hint(canvas, app, buf);
}

static void draw_level(Canvas* canvas, App* app) {
    char buf[32], a[16], b[16];
    tools_header(canvas, app, "LEVEL", "");
    if(!rh.mpu.ok) {
        draw_no_sensor(canvas, app);
        return;
    }
    float x, y;
    seismo_tilt(&rh.seis, &x, &y);
    int32_t cx = 40, cy = 37, r = 24;
    canvas_draw_circle(canvas, cx, cy, r);
    canvas_draw_circle(canvas, cx, cy, 5);
    canvas_draw_line(canvas, cx - r, cy, cx + r, cy);
    canvas_draw_line(canvas, cx, cy - r, cx, cy + r);
    // 10 degres au bord ; la bulle monte du cote haut
    float bx = -x / 10.0f * (r - 4), by = y / 10.0f * (r - 4);
    float d = sqrtf(bx * bx + by * by);
    if(d > r - 4) {
        bx = bx * (r - 4) / d;
        by = by * (r - 4) / d;
    }
    canvas_draw_disc(canvas, cx + lroundf(bx), cy + lroundf(by), 3);
    canvas_set_font(canvas, FontSecondary);
    tools_fixed(a, sizeof(a), x, 1);
    tools_fixed(b, sizeof(b), y, 1);
    snprintf(buf, sizeof(buf), "X %s", a);
    canvas_draw_str(canvas, 76, 26, buf);
    snprintf(buf, sizeof(buf), "Y %s", b);
    canvas_draw_str(canvas, 76, 37, buf);
    canvas_set_font(canvas, FontPrimary);
    bool level = fabsf(x) < 0.5f && fabsf(y) < 0.5f;
    canvas_draw_str(canvas, 76, 52, level ? "LEVEL" : "tilted");
}

static void draw_wiring(Canvas* canvas, App* app) {
    char buf[40];
    tools_header(canvas, app, "WIRING", "MPU6050");
    static const char* const flip[4] = {"9  3V3", "18 GND", "15 SDA", "16 SCL"};
    static const char* const chip[4] = {"VCC", "GND", "SDA", "SCL"};
    canvas_set_font(canvas, FontSecondary);
    for(uint8_t i = 0; i < 4; i++) {
        int32_t y = 20 + i * 9;
        canvas_draw_str(canvas, 2, y, flip[i]);
        for(int32_t x = 40; x < 86; x += 2) canvas_draw_dot(canvas, x, y - 3);
        canvas_draw_str(canvas, 90, y, chip[i]);
    }
    canvas_draw_frame(canvas, 86, 12, 38, 38);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 2, 56, "AD0: GND=0x68 3V3=0x69");
    if(rh.mpu.ok) {
        snprintf(buf, sizeof(buf), "Found at 0x%02X (id 0x%02X)", rh.mpu.addr, rh.mpu.who);
    } else {
        snprintf(buf, sizeof(buf), "Not found yet, still looking");
    }
    canvas_draw_str(canvas, 2, 63, buf);
}

/* ---------- Module ---------- */

void richter_enter(App* app) {
    UNUSED(app);
}

void richter_tick(App* app) {
    UNUSED(app);
}

void richter_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    switch(app->mode) {
    case ModeSeismo:
        draw_drum(canvas, app);
        break;
    case ModeQuakeDetect:
        draw_detector(canvas, app);
        break;
    case ModeQuakeLog:
        draw_events(canvas, app);
        break;
    case ModeLevel:
        draw_level(canvas, app);
        break;
    default:
        draw_wiring(canvas, app);
        break;
    }
}

void richter_input(App* app, InputKey key, InputType type) {
    SensorScreenState* s = &app->s.sensor;
    RichterPrefs* c = &app->cfg.richter;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(!rh.mpu.ok && key == InputKeyOk && app->mode != ModeAccelWiring && app->mode != ModeQuakeLog) {
        hh_enter(app, ModeAccelWiring);
        return;
    }
    int32_t d = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    switch(app->mode) {
    case ModeSeismo:
        if(key == InputKeyOk || key == InputKeyRight) c->axis = (uint8_t)((c->axis + 1) % 4);
        if(key == InputKeyLeft) c->axis = (uint8_t)((c->axis + 3) % 4);
        if(key == InputKeyUp && c->gain < 10) c->gain = (uint8_t)(c->gain ? c->gain + 1 : 1);
        if(key == InputKeyDown && c->gain) c->gain--;
        prefs_touch(app);
        break;
    case ModeQuakeDetect:
        if(key == InputKeyUp || key == InputKeyDown || key == InputKeyOk) s->field ^= 1;
        if(!d) break;
        if(s->field == 0) {
            int32_t v = c->threshold10 + d * 5;
            c->threshold10 = (uint8_t)(v < 15 ? 15 : v > 200 ? 200 : v);
        } else {
            c->alarm ^= 1;
        }
        prefs_touch(app);
        break;
    case ModeQuakeLog:
        if(rh.ev_count && (key == InputKeyDown || key == InputKeyRight)) s->sel = (uint8_t)((s->sel + 1) % rh.ev_count);
        if(rh.ev_count && (key == InputKeyUp || key == InputKeyLeft))
            s->sel = (uint8_t)((s->sel + rh.ev_count - 1) % rh.ev_count);
        break;
    case ModeAccelWiring:
        if(key == InputKeyOk) rh.next_probe = app->ticks;
        break;
    default:
        break;
    }
}
