/*
 * Flipverse - src/thermal.c
 * Utilise par : Thermal
 *
 * Un variometre de parapente ou de planeur avec un capteur de pression BMP280 sur l'I2C :
 * - Vario : vitesse verticale en grand, altitude, moyenne de la thermique ; bips de plus en
 *   plus aigus et rapides en montee, son grave en descente rapide ;
 * - Graph : les deux dernieres minutes, altitude et montee seconde par seconde ;
 * - Flight log : enregistrement du vol sur la carte SD (une ligne CSV par seconde) ;
 * - Setup : QNH ou altitude connue, seuils des sons, metres ou pieds ;
 * - Wiring : le branchement, et ce que le Flipper trouve sur le bus.
 * La mesure tourne quel que soit l'ecran (le journal continue dans le menu) ; le son ne se
 * fait entendre que dans Vario et Graph. Reglages dans thermal.bin.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <furi_hal.h>
#include <math.h>

#define THERMAL_MAGIC 0x54484D31 // "THM1"
#define HIST          120 // secondes de graphique
#define TICKS_PER_S   (1000 / HH_TICK_MS)
#define FT            0.3048f

typedef struct {
    Bmp280 bmp;
    uint32_t next_probe; // tick du prochain essai si le capteur manque
    bool probed;
    Vario k;
    float pressure, temp;
    bool have;
    uint32_t sub; // ticks dans la seconde
    // Une valeur par seconde
    int16_t alt[HIST];
    int8_t climb[HIST]; // dixiemes de m/s
    uint8_t hist_n, hist_head;
    float avg20;
    float max_alt, min_alt, max_climb, max_sink;
    bool extremes;
    // Journal
    bool logging;
    char log_name[32];
    uint32_t log_seconds;
    uint32_t log_lines;
    char buf[480];
    uint16_t buf_len;
    float log_start_alt;
    uint32_t beep_phase;
} ThermalHw;

static ThermalHw th;

void thermal_prefs_init(App* app) {
    ThermalPrefs* c = &app->cfg.thermal;
    c->qnh10 = 10132;
    c->climb_thr10 = 2;
    c->sink_thr10 = 20;
    prefs_open(app, "thermal.bin", THERMAL_MAGIC, sizeof(ThermalPrefs));
    if(c->qnh10 < 9000 || c->qnh10 > 10900) c->qnh10 = 10132;
    if(c->climb_thr10 > 10) c->climb_thr10 = 2;
    if(c->sink_thr10 < 5 || c->sink_thr10 > 60) c->sink_thr10 = 20;
    c->feet = c->feet ? 1 : 0;
}

static float qnh_pa(const App* app) {
    return app->cfg.thermal.qnh10 * 10.0f;
}

static void fmt_alt(const App* app, char* out, size_t size, float m) {
    if(app->cfg.thermal.feet) {
        snprintf(out, size, "%ld ft", lroundf(m / FT));
    } else {
        snprintf(out, size, "%ld m", lroundf(m));
    }
}

static void fmt_climb(char* out, size_t size, float v) {
    long d = lroundf(v * 10.0f);
    snprintf(out, size, "%s%ld.%ld", d < 0 ? "-" : "+", (d < 0 ? -d : d) / 10, (d < 0 ? -d : d) % 10);
}

/* ---------- Journal sur la carte SD ---------- */

static void log_flush(void) {
    if(!th.buf_len) return;
    hh_append_data_file(th.log_name, th.buf, th.buf_len);
    th.buf_len = 0;
}

static void log_start(App* app) {
    uint8_t h, m, s, mo, d;
    uint16_t y;
    hh_clock(&h, &m, &s, &y, &mo, &d);
    snprintf(th.log_name, sizeof(th.log_name), "thermal_%04u%02u%02u_%02u%02u.csv", y, mo, d, h, m);
    th.logging = true;
    th.log_seconds = 0;
    th.log_lines = 0;
    th.log_start_alt = th.k.h;
    th.buf_len = (uint16_t)snprintf(th.buf, sizeof(th.buf), "time,altitude_m,climb_ms,pressure_pa,temp_c\n");
    UNUSED(app);
}

static void log_stop(void) {
    log_flush();
    th.logging = false;
}

static void log_second(void) {
    uint8_t h, m, s, mo, d;
    uint16_t y;
    hh_clock(&h, &m, &s, &y, &mo, &d);
    char a[16], c[16], t[16];
    tools_fixed(a, sizeof(a), th.k.h, 1);
    tools_fixed(c, sizeof(c), th.k.v, 2);
    tools_fixed(t, sizeof(t), th.temp, 1);
    int n = snprintf(th.buf + th.buf_len, sizeof(th.buf) - th.buf_len, "%02u:%02u:%02u,%s,%s,%ld,%s\n", h, m, s, a, c,
                     lroundf(th.pressure), t);
    if(n > 0 && th.buf_len + n < (int)sizeof(th.buf)) th.buf_len = (uint16_t)(th.buf_len + n);
    th.log_lines++;
    th.log_seconds++;
    if(th.log_seconds % 10 == 0 || th.buf_len > sizeof(th.buf) - 64) log_flush();
}

/* ---------- Mesure, a chaque tick ---------- */

static void per_second(void) {
    th.alt[th.hist_head] = (int16_t)lroundf(th.k.h);
    float v = th.k.v * 10.0f;
    th.climb[th.hist_head] = (int8_t)(v > 127.0f ? 127.0f : v < -127.0f ? -127.0f : lroundf(v));
    th.hist_head = (uint8_t)((th.hist_head + 1) % HIST);
    if(th.hist_n < HIST) th.hist_n++;
    // Moyenne de la montee sur 20 s : la force de la thermique
    float sum = 0.0f;
    uint8_t n = th.hist_n < 20 ? th.hist_n : 20;
    for(uint8_t i = 0; i < n; i++) sum += th.climb[(th.hist_head + HIST - 1 - i) % HIST] / 10.0f;
    th.avg20 = n ? sum / n : 0.0f;
    if(th.logging) log_second();
}

void thermal_background(App* app) {
    prefs_background(app);
    if(!th.bmp.ok) {
        if(!th.probed || (int32_t)(app->ticks - th.next_probe) >= 0) {
            th.probed = true;
            th.next_probe = app->ticks + TICKS_PER_S;
            bmp280_begin(&th.bmp);
        }
        if(!th.bmp.ok) {
            th.have = false;
            return;
        }
    }
    float p, t;
    if(!bmp280_read(&th.bmp, &p, &t)) return;
    th.pressure = p;
    th.temp = t;
    vario_update(&th.k, vario_altitude(p, qnh_pa(app)), HH_TICK_MS / 1000.0f);
    th.have = true;
    if(!th.extremes) {
        th.extremes = true;
        th.max_alt = th.min_alt = th.k.h;
    }
    if(th.k.h > th.max_alt) th.max_alt = th.k.h;
    if(th.k.h < th.min_alt) th.min_alt = th.k.h;
    if(th.k.v > th.max_climb) th.max_climb = th.k.v;
    if(th.k.v < th.max_sink) th.max_sink = th.k.v;
    if(++th.sub >= TICKS_PER_S) {
        th.sub = 0;
        per_second();
    }
}

void thermal_exit(App* app) {
    if(th.logging) log_stop();
    prefs_flush(app);
}

/* ---------- Son du variometre ---------- */

static void vario_sound(App* app) {
    ThermalPrefs* c = &app->cfg.thermal;
    if(!th.have) {
        hh_tone(app, 0, 0);
        return;
    }
    float v = th.k.v;
    if(v >= c->climb_thr10 / 10.0f) {
        // Bips : plus aigus et plus rapides quand ca monte plus fort
        float f = 700.0f + 160.0f * v;
        if(f > 1800.0f) f = 1800.0f;
        uint32_t period = (uint32_t)(12.0f - 1.6f * v);
        if(period < 3) period = 3;
        th.beep_phase = (th.beep_phase + 1) % period;
        hh_tone(app, th.beep_phase < (period + 1) / 2 ? f : 0.0f, 1.0f);
    } else if(v <= -c->sink_thr10 / 10.0f) {
        // Descente rapide : son continu et grave
        float f = 420.0f + 40.0f * v;
        hh_tone(app, f < 180.0f ? 180.0f : f, 1.0f);
        th.beep_phase = 0;
    } else {
        hh_tone(app, 0, 0);
        th.beep_phase = 0;
    }
}

/* ---------- Ecrans ---------- */

static void draw_no_sensor(Canvas* canvas, App* app) {
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 64, 26, AlignCenter, AlignBottom, "No BMP280 found");
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 38, AlignCenter, AlignBottom, "SDA pin 15, SCL pin 16");
    canvas_draw_str_aligned(canvas, 64, 48, AlignCenter, AlignBottom, "VCC pin 9, GND pin 18");
    tools_hint(canvas, app, "OK: wiring help");
}

static void draw_vario(Canvas* canvas, App* app) {
    char buf[32], a[24];
    snprintf(buf, sizeof(buf), "QNH %u", (app->cfg.thermal.qnh10 + 5) / 10);
    tools_header(canvas, app, th.logging ? "VARIO  REC" : "VARIO", buf);
    if(!th.have) {
        draw_no_sensor(canvas, app);
        return;
    }
    // Barre de vitesse verticale, +-5 m/s
    int32_t mid = 37;
    canvas_draw_frame(canvas, 1, 12, 9, 51);
    canvas_draw_line(canvas, 0, mid, 10, mid);
    float v = th.k.v;
    int32_t len = (int32_t)lroundf(v * 5.0f);
    if(len > 24) len = 24;
    if(len < -24) len = -24;
    if(len > 0) canvas_draw_box(canvas, 3, mid - len, 5, len);
    if(len < 0) canvas_draw_box(canvas, 3, mid, 5, -len);
    for(int32_t m = -4; m <= 4; m += 2) canvas_draw_dot(canvas, 11, mid - m * 5);

    // Vitesse verticale en grand
    fmt_climb(buf, sizeof(buf), v);
    canvas_set_font(canvas, FontBigNumbers);
    canvas_draw_str_aligned(canvas, 92, 31, AlignRight, AlignBottom, buf);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 95, 30, "m/s");
    // Fleche de tendance
    if(v > 0.2f) canvas_draw_triangle(canvas, 117, 19, 8, 6, CanvasDirectionBottomToTop);
    if(v < -0.2f) canvas_draw_triangle(canvas, 117, 19, 8, 6, CanvasDirectionTopToBottom);

    canvas_set_font(canvas, FontPrimary);
    fmt_alt(app, buf, sizeof(buf), th.k.h);
    canvas_draw_str(canvas, 16, 46, buf);
    canvas_set_font(canvas, FontSecondary);
    fmt_climb(a, sizeof(a), th.avg20);
    snprintf(buf, sizeof(buf), "avg %s", a);
    canvas_draw_str_aligned(canvas, 126, 46, AlignRight, AlignBottom, buf);
    canvas_set_font(canvas, FontBatteryPercent);
    fmt_alt(app, a, sizeof(a), th.max_alt);
    tools_fixed(buf, sizeof(buf), th.temp, 1);
    char line[96];
    snprintf(line, sizeof(line), "max %s  air %sC", a, buf);
    canvas_draw_str(canvas, 16, 55, line);
    fmt_climb(a, sizeof(a), th.max_climb);
    fmt_climb(buf, sizeof(buf), th.max_sink);
    snprintf(line, sizeof(line), "up %s  down %s", a, buf);
    canvas_draw_str(canvas, 16, 62, line);
}

static void draw_graph(Canvas* canvas, App* app) {
    char buf[32];
    tools_header(canvas, app, "GRAPH", "2 min");
    if(!th.have) {
        draw_no_sensor(canvas, app);
        return;
    }
    if(th.hist_n < 2) {
        canvas_draw_str_aligned(canvas, 64, 40, AlignCenter, AlignBottom, "Filling up...");
        return;
    }
    // Altitude en haut, mise a l'echelle de la fenetre
    int16_t lo = INT16_MAX, hi = INT16_MIN;
    for(uint8_t i = 0; i < th.hist_n; i++) {
        int16_t a = th.alt[(th.hist_head + HIST - th.hist_n + i) % HIST];
        if(a < lo) lo = a;
        if(a > hi) hi = a;
    }
    if(hi - lo < 10) hi = (int16_t)(lo + 10);
    int32_t x0 = 128 - th.hist_n, px = 0, py = 0;
    for(uint8_t i = 0; i < th.hist_n; i++) {
        uint8_t k = (uint8_t)((th.hist_head + HIST - th.hist_n + i) % HIST);
        int32_t x = x0 + i, y = 34 - (th.alt[k] - lo) * 20 / (hi - lo);
        if(i) canvas_draw_line(canvas, px, py, x, y);
        px = x;
        py = y;
        // Montee en bas : barres de part et d'autre de la ligne du zero
        int32_t c = th.climb[k] / 4; // 2 px par m/s
        if(c > 12) c = 12;
        if(c < -12) c = -12;
        if(c > 0) canvas_draw_line(canvas, x, 50 - c, x, 50);
        if(c < 0) canvas_draw_line(canvas, x, 50, x, 50 - c);
    }
    for(int32_t x = 0; x < 128; x += 4) canvas_draw_dot(canvas, x, 50);
    canvas_set_font(canvas, FontBatteryPercent);
    fmt_alt(app, buf, sizeof(buf), hi);
    canvas_draw_str(canvas, 1, 19, buf);
    fmt_alt(app, buf, sizeof(buf), lo);
    canvas_draw_str(canvas, 1, 36, buf);
    canvas_draw_str(canvas, 1, 46, "+5");
    canvas_draw_str(canvas, 1, 63, "-5 m/s");
}

static void draw_log(Canvas* canvas, App* app) {
    char buf[48], a[16], b[16];
    tools_header(canvas, app, "FLIGHT LOG", th.logging ? "recording" : "");
    canvas_set_font(canvas, FontSecondary);
    if(!th.logging && !th.log_lines) {
        canvas_draw_str(canvas, 2, 24, "Records your flight on the");
        canvas_draw_str(canvas, 2, 34, "SD card, a line per second:");
        canvas_draw_str(canvas, 2, 44, "apps_data/flipverse/");
        tools_hint(canvas, app, th.have ? "OK: start recording" : "No sensor: check the wiring");
        return;
    }
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 2, 18, th.log_name);
    canvas_set_font(canvas, FontPrimary);
    snprintf(buf, sizeof(buf), "%lu:%02lu", (unsigned long)(th.log_seconds / 60), (unsigned long)(th.log_seconds % 60));
    canvas_draw_str(canvas, 2, 30, buf);
    canvas_set_font(canvas, FontSecondary);
    fmt_alt(app, a, sizeof(a), th.k.h - th.log_start_alt);
    snprintf(buf, sizeof(buf), "gain %s", a);
    canvas_draw_str(canvas, 48, 30, buf);
    fmt_alt(app, a, sizeof(a), th.max_alt);
    fmt_alt(app, b, sizeof(b), th.min_alt);
    snprintf(buf, sizeof(buf), "Highest %s, lowest %s", a, b);
    canvas_draw_str(canvas, 2, 41, buf);
    fmt_climb(a, sizeof(a), th.max_climb);
    fmt_climb(b, sizeof(b), th.max_sink);
    snprintf(buf, sizeof(buf), "Climb %s, sink %s m/s", a, b);
    canvas_draw_str(canvas, 2, 51, buf);
    tools_hint(canvas, app, th.logging ? "OK: stop" : "OK: record a new flight");
}

static void draw_setup(Canvas* canvas, App* app) {
    SensorScreenState* s = &app->s.sensor;
    ThermalPrefs* c = &app->cfg.thermal;
    char val[24], a[16];
    tools_header(canvas, app, "SETUP", "");
    tools_fixed(a, sizeof(a), c->qnh10 / 10.0f, 1);
    snprintf(val, sizeof(val), "%s hPa", a);
    tools_field(canvas, app, 0, 11, HH_W, "QNH", val, s->field == 0);
    if(th.have) {
        fmt_alt(app, val, sizeof(val), th.k.h);
    } else {
        snprintf(val, sizeof(val), "no sensor");
    }
    tools_field(canvas, app, 0, 20, HH_W, "Altitude now", val, s->field == 1);
    tools_fixed(a, sizeof(a), c->climb_thr10 / 10.0f, 1);
    snprintf(val, sizeof(val), "+%s m/s", a);
    tools_field(canvas, app, 0, 29, HH_W, "Climb beeps from", val, s->field == 2);
    tools_fixed(a, sizeof(a), c->sink_thr10 / 10.0f, 1);
    snprintf(val, sizeof(val), "-%s m/s", a);
    tools_field(canvas, app, 0, 38, HH_W, "Sink tone below", val, s->field == 3);
    tools_field(canvas, app, 0, 47, HH_W, "Units", c->feet ? "feet" : "metres", s->field == 4);
    tools_hint(canvas, app, s->field == 1 ? "Set a known altitude: QNH follows" : "Left/Right: change");
}

static void draw_wiring(Canvas* canvas, App* app) {
    char buf[40];
    tools_header(canvas, app, "WIRING", "BMP280");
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
    canvas_draw_str(canvas, 2, 56, "SDO: GND=0x76 3V3=0x77");
    if(th.bmp.ok) {
        snprintf(buf, sizeof(buf), "Found %s at 0x%02X", th.bmp.chip == 0x60 ? "BME280" : "BMP280", th.bmp.addr);
    } else {
        snprintf(buf, sizeof(buf), "Not found yet, still looking");
    }
    canvas_draw_str(canvas, 2, 63, buf);
}

/* ---------- Module ---------- */

void thermal_enter(App* app) {
    UNUSED(app);
}

void thermal_tick(App* app) {
    if(app->mode == ModeVario || app->mode == ModeVarioGraph) vario_sound(app);
}

void thermal_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    switch(app->mode) {
    case ModeVario:
        draw_vario(canvas, app);
        break;
    case ModeVarioGraph:
        draw_graph(canvas, app);
        break;
    case ModeVarioLog:
        draw_log(canvas, app);
        break;
    case ModeVarioSetup:
        draw_setup(canvas, app);
        break;
    default:
        draw_wiring(canvas, app);
        break;
    }
}

void thermal_input(App* app, InputKey key, InputType type) {
    SensorScreenState* s = &app->s.sensor;
    ThermalPrefs* c = &app->cfg.thermal;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if((app->mode == ModeVario || app->mode == ModeVarioGraph) && !th.have && key == InputKeyOk) {
        hh_enter(app, ModeVarioWiring);
        return;
    }
    if(app->mode == ModeVarioLog && key == InputKeyOk && type == InputTypeShort) {
        if(th.logging) {
            log_stop();
        } else if(th.have) {
            log_start(app);
        }
        return;
    }
    if(app->mode == ModeVarioWiring && key == InputKeyOk) {
        th.next_probe = app->ticks; // nouvel essai tout de suite
        return;
    }
    if(app->mode != ModeVarioSetup) return;
    if(key == InputKeyUp) s->field = (uint8_t)((s->field + 4) % 5);
    if(key == InputKeyDown || key == InputKeyOk) s->field = (uint8_t)((s->field + 1) % 5);
    int32_t d = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!d) return;
    int32_t fast = type == InputTypeRepeat ? 10 : 1;
    if(s->field == 0) {
        int32_t q = c->qnh10 + d * 10 * fast;
        c->qnh10 = (uint16_t)(q < 9000 ? 9000 : q > 10900 ? 10900 : q);
    } else if(s->field == 1 && th.have) {
        // Altitude connue : le QNH qui la donne pour la pression du moment
        float step = c->feet ? 10.0f * FT : 10.0f;
        float target = th.k.h + d * step * fast;
        float q = vario_qnh_for(th.pressure, target) / 10.0f;
        c->qnh10 = (uint16_t)(q < 9000.0f ? 9000.0f : q > 10900.0f ? 10900.0f : q + 0.5f);
        th.k.init = false; // le filtre repart de la nouvelle altitude
    } else if(s->field == 2) {
        int32_t v = c->climb_thr10 + d;
        c->climb_thr10 = (uint8_t)(v < 0 ? 0 : v > 10 ? 10 : v);
    } else if(s->field == 3) {
        int32_t v = c->sink_thr10 + d * 5;
        c->sink_thr10 = (uint8_t)(v < 5 ? 5 : v > 60 ? 60 : v);
    } else if(s->field == 4) {
        c->feet ^= 1;
    }
    prefs_touch(app);
}
