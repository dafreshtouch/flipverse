/*
 * Flipverse - src/sonde.c
 * Utilise par : Sonde Hunter
 *
 * La chasse aux ballons-sondes meteo (Vaisala RS41) avec la radio Sub-GHz du Flipper :
 * - Receiver : frequence (400 a 406 MHz), niveau du signal, trames decodees ; OK balaye la
 *   bande et trouve la sonde ;
 * - Track : ou elle est par rapport a moi : cap, distance, altitude, montee ou descente ;
 * - Data : tout ce que dit la derniere trame ;
 * - Landing : le vent mesure par la sonde, tranche par tranche, et le point de chute prevu ;
 * - Setup : ma position, l'altitude d'eclatement, la vitesse de descente, les bips de chasse.
 * Reception asynchrone : l'interruption du recepteur ne fait que ranger les durees dans un
 * tampon ; le decodage (rs41.c) se fait a chaque tick, quel que soit l'ecran.
 * Experimental : a valider sur une vraie sonde. Reglages dans sondehunter.bin.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <furi_hal.h>
#include <lib/subghz/devices/cc1101_configs.h>
#include <math.h>

#define SONDE_MAGIC 0x534E4431 // "SND1"
#define RAD         (3.14159265f / 180.0f)
#define EARTH_R     6371000.0f
#define TICKS_PER_S (1000 / HH_TICK_MS)
#define F_MIN       400000 // kHz
#define F_MAX       406000
#define SCAN_COLS   120
#define SCAN_PER_TICK 15
#define LAYERS      80 // vent par tranches de 500 m, jusqu'a 40 km
#define LAYER_M     500.0f

typedef struct {
    bool started;
    uint8_t preset[64];
    FuriStreamBuffer* runs;
    uint32_t dropped;
    Rs41 rs41;
    Rs41Frame last;
    bool have;
    uint32_t last_tick; // tick de la derniere trame
    uint32_t frames_ok, frames_bad;
    float rssi;
    // Balayage de la bande
    bool scanning;
    uint32_t scan_khz;
    int8_t scan_dbm[SCAN_COLS];
    uint32_t peak_khz;
    int8_t peak_dbm;
    // Vent mesure par tranche d'altitude
    float wind_e[LAYERS], wind_n[LAYERS];
    uint16_t wind_count[LAYERS];
    float ground_alt;
    bool ground_known;
    float max_alt;
    // Prevision
    bool pred_ok;
    float pred_lat, pred_lon;
    int32_t pred_seconds;
    bool burst_seen;
} SondeHw;

static SondeHw sh;

void sonde_prefs_init(App* app) {
    SondePrefs* c = &app->cfg.sonde;
    c->freq_khz = 404100;
    c->burst_km = 30;
    c->descent10 = 50;
    c->hunt = 0;
    prefs_open(app, "sondehunter.bin", SONDE_MAGIC, sizeof(SondePrefs));
    if(c->freq_khz < F_MIN || c->freq_khz > F_MAX) c->freq_khz = 404100;
    if(c->burst_km < 10 || c->burst_km > 40) c->burst_km = 30;
    if(c->descent10 < 20 || c->descent10 > 150) c->descent10 = 50;
    if(c->lat1000 < -90000 || c->lat1000 > 90000) c->lat1000 = 50850;
    if(c->lon1000 < -180000 || c->lon1000 > 180000) c->lon1000 = 4350;
    c->manual = c->manual ? 1 : 0;
    c->hunt = c->hunt ? 1 : 0;
}

static void my_position(const App* app, float* lat, float* lon) {
    const SondePrefs* c = &app->cfg.sonde;
    if(c->manual) {
        *lat = c->lat1000 / 1000.0f;
        *lon = c->lon1000 / 1000.0f;
    } else {
        const Zone* z = zone_get(app->zone_home);
        *lat = z->lat / 100.0f;
        *lon = z->lon / 100.0f;
    }
}

// Distance (m) et cap (degres) d'un point a un autre, sur une sphere
static void distance_bearing(float lat1, float lon1, float lat2, float lon2, float* dist, float* bearing) {
    float p1 = lat1 * RAD, p2 = lat2 * RAD, dl = (lon2 - lon1) * RAD;
    float s1 = sinf((p2 - p1) / 2.0f), s2 = sinf(dl / 2.0f);
    float h = s1 * s1 + cosf(p1) * cosf(p2) * s2 * s2;
    *dist = 2.0f * EARTH_R * asinf(sqrtf(h < 1.0f ? h : 1.0f));
    float b = atan2f(sinf(dl) * cosf(p2), cosf(p1) * sinf(p2) - sinf(p1) * cosf(p2) * cosf(dl)) / RAD;
    *bearing = b < 0.0f ? b + 360.0f : b;
}

/* ---------- Radio ---------- */

static void capture(bool level, uint32_t duration, void* context) {
    // Interruption : on range la duree, avec le niveau dans le bit de poids fort
    UNUSED(context);
    uint32_t v = (duration & 0x7FFFFFFFu) | (level ? 0x80000000u : 0u);
    if(furi_stream_buffer_send(sh.runs, &v, sizeof(v), 0) != sizeof(v)) sh.dropped++;
}

// Le preset 2-FSK 2,38 kHz du firmware (4800 bauds), filtre de reception ramene a 68 kHz
static void build_preset(void) {
    const uint8_t* src = subghz_device_cc1101_preset_2fsk_dev2_38khz_async_regs;
    size_t i = 0;
    while(i + 1 < sizeof(sh.preset) - 10 && (src[i] || src[i + 1])) {
        sh.preset[i] = src[i];
        sh.preset[i + 1] = src[i] == 0x10 ? 0xE7 : src[i + 1];
        i += 2;
    }
    sh.preset[i] = 0;
    sh.preset[i + 1] = 0;
    for(size_t k = 0; k < 8; k++) sh.preset[i + 2 + k] = src[i + 2 + k];
}

static void radio_tune(uint32_t khz, bool capture_on) {
    furi_hal_subghz_stop_async_rx();
    furi_hal_subghz_idle();
    furi_hal_subghz_set_frequency_and_path(khz * 1000u);
    furi_hal_subghz_rx();
    if(capture_on) furi_hal_subghz_start_async_rx(capture, NULL);
}

static void session_start(App* app) {
    if(sh.started) return;
    sh.started = true;
    sh.runs = furi_stream_buffer_alloc(4096, sizeof(uint32_t));
    rs41_init(&sh.rs41);
    build_preset();
    furi_hal_subghz_reset();
    furi_hal_subghz_idle();
    furi_hal_subghz_load_custom_preset(sh.preset);
    radio_tune(app->cfg.sonde.freq_khz, true);
}

static void session_stop(void) {
    if(!sh.started) return;
    furi_hal_subghz_stop_async_rx();
    furi_hal_subghz_idle();
    furi_hal_subghz_sleep();
    furi_stream_buffer_free(sh.runs);
    sh.runs = NULL;
    sh.started = false;
}

/* ---------- Vent et point de chute ---------- */

static int32_t layer_of(float alt) {
    int32_t k = (int32_t)(alt / LAYER_M);
    return k < 0 ? 0 : k >= LAYERS ? LAYERS - 1 : k;
}

// Vent d'une tranche ; une tranche vide prend la plus proche qui a ete mesuree
static void layer_wind(int32_t k, float* e, float* n) {
    for(int32_t d = 0; d < LAYERS; d++) {
        for(int32_t s = -1; s <= 1; s += 2) {
            int32_t j = k + s * d;
            if(j >= 0 && j < LAYERS && sh.wind_count[j]) {
                *e = sh.wind_e[j] / sh.wind_count[j];
                *n = sh.wind_n[j] / sh.wind_count[j];
                return;
            }
        }
    }
    *e = *n = 0.0f;
}

// Descente sous parachute : plus rapide la ou l'air est rare (masse volumique ~ e^(-h/7300))
static float descent_at(float v0, float alt) {
    return v0 * expf(alt / 14600.0f);
}

static void predict(App* app) {
    const SondePrefs* c = &app->cfg.sonde;
    const Rs41Frame* f = &sh.last;
    sh.pred_ok = false;
    if(!sh.have || !f->pos_ok) return;
    float ground = sh.ground_known ? sh.ground_alt : 0.0f;
    float alt = f->alt, e = 0.0f, n = 0.0f, t = 0.0f;
    float v0 = c->descent10 / 10.0f;
    bool falling = f->vu < -1.0f || sh.burst_seen;
    if(falling && f->vu < -1.0f) v0 = -f->vu / expf(alt / 14600.0f); // vitesse mesuree, ramenee au sol
    // Montee jusqu'a l'eclatement prevu, a la vitesse du moment
    if(!falling) {
        float burst = c->burst_km * 1000.0f;
        float up = f->vu > 1.0f ? f->vu : 5.0f;
        while(alt < burst) {
            float we, wn;
            layer_wind(layer_of(alt), &we, &wn);
            float dt = 100.0f / up;
            e += we * dt;
            n += wn * dt;
            t += dt;
            alt += 100.0f;
        }
    }
    // Descente par pas de 100 m
    while(alt > ground) {
        float we, wn;
        layer_wind(layer_of(alt), &we, &wn);
        float step = alt - ground < 100.0f ? alt - ground : 100.0f;
        float dt = step / descent_at(v0, alt);
        e += we * dt;
        n += wn * dt;
        t += dt;
        alt -= step;
    }
    sh.pred_lat = f->lat + n / EARTH_R / RAD;
    sh.pred_lon = f->lon + e / (EARTH_R * cosf(f->lat * RAD)) / RAD;
    sh.pred_seconds = (int32_t)t;
    sh.pred_ok = true;
}

static void new_frame(App* app, const Rs41Frame* f) {
    sh.last = *f;
    sh.have = true;
    sh.last_tick = app->ticks;
    sh.frames_ok++;
    if(!f->pos_ok) return;
    if(!sh.ground_known || f->alt < sh.ground_alt) {
        sh.ground_alt = f->alt < 0.0f ? 0.0f : f->alt;
        sh.ground_known = true;
    }
    if(f->alt > sh.max_alt) sh.max_alt = f->alt;
    if(sh.max_alt - f->alt > 300.0f && f->vu < -2.0f) sh.burst_seen = true;
    int32_t k = layer_of(f->alt);
    sh.wind_e[k] += f->ve;
    sh.wind_n[k] += f->vn;
    if(sh.wind_count[k] < 60000) sh.wind_count[k]++;
    predict(app);
}

/* ---------- A chaque tick ---------- */

static void scan_step(App* app) {
    // Mesure du niveau sur quelques canaux de 10 kHz, le plus fort par colonne
    for(int32_t i = 0; i < SCAN_PER_TICK; i++) {
        radio_tune(sh.scan_khz, false);
        furi_delay_us(1500);
        float dbm = furi_hal_subghz_get_rssi();
        int32_t col = (int32_t)(sh.scan_khz - F_MIN) * SCAN_COLS / (F_MAX - F_MIN);
        if(col >= SCAN_COLS) col = SCAN_COLS - 1;
        int8_t v = (int8_t)(dbm < -127.0f ? -127.0f : dbm > 0.0f ? 0.0f : dbm);
        if(v > sh.scan_dbm[col]) sh.scan_dbm[col] = v;
        if(v > sh.peak_dbm) {
            sh.peak_dbm = v;
            sh.peak_khz = sh.scan_khz;
        }
        sh.scan_khz += 10;
        if(sh.scan_khz > F_MAX) {
            // Fin du balayage : retour a la frequence d'ecoute
            sh.scanning = false;
            radio_tune(app->cfg.sonde.freq_khz, true);
            hh_beep(app, 1760.0f, 80);
            return;
        }
    }
}

void sonde_background(App* app) {
    prefs_background(app);
    if(!sh.started) return;
    if(sh.scanning) {
        scan_step(app);
        return;
    }
    // Decodage de ce que l'interruption a range
    uint32_t v;
    while(furi_stream_buffer_receive(sh.runs, &v, sizeof(v), 0) == sizeof(v)) {
        if(rs41_feed(&sh.rs41, (v & 0x80000000u) != 0, v & 0x7FFFFFFFu)) {
            Rs41Frame f;
            if(rs41_parse(sh.rs41.frame, &f)) {
                new_frame(app, &f);
                if(app->cfg.sonde.hunt == 0 && app->mode != ModeMenu) hh_beep(app, 2400.0f, 15);
            } else {
                sh.frames_bad++;
            }
        }
    }
    if(app->ticks % 5 == 0) sh.rssi = furi_hal_subghz_get_rssi();
    // Chasse : un bip par seconde, plus aigu quand le signal est plus fort
    if(app->cfg.sonde.hunt && app->ticks % TICKS_PER_S == 0) {
        float f = 400.0f + (sh.rssi + 120.0f) * 40.0f;
        hh_beep(app, f < 200.0f ? 200.0f : f > 3000.0f ? 3000.0f : f, 60);
    }
}

void sonde_exit(App* app) {
    session_stop();
    prefs_flush(app);
}

/* ---------- Ecrans ---------- */

static void fmt_khz(char* out, size_t size, uint32_t khz) {
    snprintf(out, size, "%lu.%03lu", (unsigned long)(khz / 1000), (unsigned long)(khz % 1000));
}

static void fmt_dist(char* out, size_t size, float m) {
    if(m < 1000.0f) {
        snprintf(out, size, "%ld m", lroundf(m));
    } else {
        char a[12];
        tools_fixed(a, sizeof(a), m / 1000.0f, m < 10000.0f ? 2 : 1);
        snprintf(out, size, "%s km", a);
    }
}

static uint32_t age_s(const App* app) {
    return (app->ticks - sh.last_tick) / TICKS_PER_S;
}

static void draw_signal_bar(Canvas* canvas, int32_t x, int32_t y, int32_t w) {
    canvas_draw_frame(canvas, x, y, w, 6);
    float level = (sh.rssi + 125.0f) / 75.0f; // -125 a -50 dBm
    if(level < 0.0f) level = 0.0f;
    if(level > 1.0f) level = 1.0f;
    canvas_draw_box(canvas, x + 1, y + 1, (int32_t)(level * (w - 2)), 4);
}

static void draw_receiver(Canvas* canvas, App* app) {
    char buf[48], a[16];
    tools_header(canvas, app, "RECEIVER", app->cfg.sonde.hunt ? "hunt beeps" : "RS41");
    if(sh.scanning || sh.peak_khz) {
        // Spectre de 400 a 406 MHz
        for(int32_t c = 0; c < SCAN_COLS; c++) {
            int32_t h = (sh.scan_dbm[c] + 125) / 3;
            if(h > 20) h = 20;
            if(h > 0) canvas_draw_line(canvas, 4 + c, 33 - h, 4 + c, 33);
        }
        canvas_draw_line(canvas, 4, 34, 4 + SCAN_COLS, 34);
        canvas_set_font(canvas, FontBatteryPercent);
        canvas_draw_str(canvas, 4, 41, "400");
        canvas_draw_str_aligned(canvas, 124, 41, AlignRight, AlignBottom, "406 MHz");
        canvas_set_font(canvas, FontSecondary);
        if(sh.scanning) {
            fmt_khz(a, sizeof(a), sh.scan_khz);
            snprintf(buf, sizeof(buf), "Scanning %s...", a);
        } else {
            fmt_khz(a, sizeof(a), sh.peak_khz);
            snprintf(buf, sizeof(buf), "Peak %s, %d dBm", a, sh.peak_dbm);
        }
        canvas_draw_str(canvas, 2, 52, buf);
        tools_hint(canvas, app, sh.scanning ? "" : "OK: tune to the peak");
        return;
    }
    fmt_khz(a, sizeof(a), app->cfg.sonde.freq_khz);
    canvas_set_font(canvas, FontBigNumbers);
    canvas_draw_str_aligned(canvas, 100, 30, AlignRight, AlignBottom, a);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 103, 29, "MHz");
    draw_signal_bar(canvas, 2, 33, 78);
    snprintf(buf, sizeof(buf), "%ld dBm", lroundf(sh.rssi));
    canvas_draw_str_aligned(canvas, 126, 39, AlignRight, AlignBottom, buf);
    if(sh.have) {
        canvas_set_font(canvas, FontPrimary);
        snprintf(buf, sizeof(buf), "%s #%u", sh.last.serial, sh.last.frame_nb);
        canvas_draw_str(canvas, 2, 51, buf);
        canvas_set_font(canvas, FontBatteryPercent);
        snprintf(buf, sizeof(buf), "%lu ok, %lu bad, %lus ago", (unsigned long)sh.frames_ok, (unsigned long)sh.frames_bad,
                 (unsigned long)age_s(app));
        canvas_draw_str(canvas, 2, 58, buf);
    } else {
        canvas_draw_str(canvas, 2, 51, "Listening for an RS41...");
    }
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 2, 64, "OK: scan the band");
}

static void draw_arrow(Canvas* canvas, int32_t cx, int32_t cy, int32_t r, float bearing) {
    canvas_draw_circle(canvas, cx, cy, r);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str_aligned(canvas, cx, cy - r - 1, AlignCenter, AlignBottom, "N");
    float x = sinf(bearing * RAD), y = -cosf(bearing * RAD);
    int32_t tx = cx + lroundf(x * (r - 2)), ty = cy + lroundf(y * (r - 2));
    canvas_draw_line(canvas, cx - lroundf(x * (r - 6)), cy - lroundf(y * (r - 6)), tx, ty);
    canvas_draw_line(canvas, tx, ty, tx - lroundf(x * 5 + y * 3), ty - lroundf(y * 5 - x * 3));
    canvas_draw_line(canvas, tx, ty, tx - lroundf(x * 5 - y * 3), ty - lroundf(y * 5 + x * 3));
}

static void draw_track(Canvas* canvas, App* app) {
    char buf[48], a[24];
    tools_header(canvas, app, "TRACK", sh.have ? sh.last.serial : "no sonde");
    if(!sh.have || !sh.last.pos_ok) {
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 2, 30, "No position yet: tune to");
        canvas_draw_str(canvas, 2, 40, "the sonde in Receiver");
        return;
    }
    float my_lat, my_lon, dist, bearing;
    my_position(app, &my_lat, &my_lon);
    distance_bearing(my_lat, my_lon, sh.last.lat, sh.last.lon, &dist, &bearing);
    draw_arrow(canvas, 24, 38, 21, bearing);
    int32_t x = 52;
    canvas_set_font(canvas, FontPrimary);
    fmt_dist(a, sizeof(a), dist);
    canvas_draw_str(canvas, x, 22, a);
    canvas_set_font(canvas, FontSecondary);
    snprintf(buf, sizeof(buf), "bearing %03ld", lroundf(bearing) % 360);
    canvas_draw_str(canvas, x, 31, buf);
    snprintf(buf, sizeof(buf), "alt %ld m", lroundf(sh.last.alt));
    canvas_draw_str(canvas, x, 41, buf);
    tools_fixed(a, sizeof(a), sh.last.vu, 1);
    snprintf(buf, sizeof(buf), "%s %s m/s", sh.last.vu >= 0.0f ? "up" : "down", a);
    canvas_draw_str(canvas, x, 51, buf);
    float hs = sqrtf(sh.last.ve * sh.last.ve + sh.last.vn * sh.last.vn);
    float course = atan2f(sh.last.ve, sh.last.vn) / RAD;
    snprintf(buf, sizeof(buf), "%ld km/h to %03ld, %lus", lroundf(hs * 3.6f), lroundf(course < 0 ? course + 360.0f : course) % 360,
             (unsigned long)age_s(app));
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, x, 60, buf);
}

static void draw_data(Canvas* canvas, App* app) {
    char buf[64], a[16], b[16];
    tools_header(canvas, app, "DATA", sh.have ? sh.last.serial : "");
    if(!sh.have) {
        canvas_draw_str(canvas, 2, 30, "No frame decoded yet");
        return;
    }
    const Rs41Frame* f = &sh.last;
    canvas_set_font(canvas, FontSecondary);
    if(f->time_ok) {
        DateTime dt;
        datetime_timestamp_to_datetime(f->unix_s, &dt);
        snprintf(buf, sizeof(buf), "#%u  %02u:%02u:%02u UTC", f->frame_nb, dt.hour, dt.minute, dt.second);
    } else {
        snprintf(buf, sizeof(buf), "#%u  no GPS time", f->frame_nb);
    }
    canvas_draw_str(canvas, 2, 20, buf);
    if(f->pos_ok) {
        tools_fixed(a, sizeof(a), f->lat, 3);
        tools_fixed(b, sizeof(b), f->lon, 3);
        snprintf(buf, sizeof(buf), "%s N  %s E", a, b);
        canvas_draw_str(canvas, 2, 30, buf);
        snprintf(buf, sizeof(buf), "alt %ld m, %u sats", lroundf(f->alt), f->sats);
        canvas_draw_str(canvas, 2, 40, buf);
        tools_fixed(a, sizeof(a), f->ve, 1);
        tools_fixed(b, sizeof(b), f->vn, 1);
        char c[16];
        tools_fixed(c, sizeof(c), f->vu, 1);
        snprintf(buf, sizeof(buf), "E %s N %s up %s m/s", a, b, c);
        canvas_set_font(canvas, FontBatteryPercent);
        canvas_draw_str(canvas, 2, 48, buf);
    } else {
        canvas_draw_str(canvas, 2, 30, "No GPS position in this frame");
    }
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(buf, sizeof(buf), "frames %lu ok, %lu bad", (unsigned long)sh.frames_ok, (unsigned long)sh.frames_bad);
    canvas_draw_str(canvas, 2, 56, buf);
    snprintf(buf, sizeof(buf), "max alt %ld m%s", lroundf(sh.max_alt), sh.burst_seen ? ", BURST" : "");
    canvas_draw_str(canvas, 2, 63, buf);
}

static void draw_landing(Canvas* canvas, App* app) {
    char buf[64], a[24];
    const SondePrefs* c = &app->cfg.sonde;
    tools_header(canvas, app, "LANDING", sh.burst_seen ? "descending" : "ascending");
    if(!sh.pred_ok) {
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 2, 30, "Needs positions from the");
        canvas_draw_str(canvas, 2, 40, "sonde: tune in Receiver");
        return;
    }
    // Profil du vent : une barre par tranche de 2 km
    for(int32_t k = 0; k < 20; k++) {
        float e = 0, n = 0;
        uint32_t cnt = 0;
        for(int32_t j = k * 4; j < k * 4 + 4; j++) {
            if(!sh.wind_count[j]) continue;
            e += sh.wind_e[j];
            n += sh.wind_n[j];
            cnt += sh.wind_count[j];
        }
        if(!cnt) continue;
        float sp = sqrtf(e * e + n * n) / cnt;
        int32_t w = (int32_t)(sp / 2.0f);
        if(w > 30) w = 30;
        canvas_draw_line(canvas, 2, 62 - k * 2, 2 + w, 62 - k * 2);
    }
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 2, 17, "wind");
    float my_lat, my_lon, dist, bearing;
    my_position(app, &my_lat, &my_lon);
    distance_bearing(my_lat, my_lon, sh.pred_lat, sh.pred_lon, &dist, &bearing);
    int32_t x = 38;
    canvas_set_font(canvas, FontSecondary);
    tools_fixed(a, sizeof(a), sh.pred_lat, 3);
    snprintf(buf, sizeof(buf), "%s N", a);
    canvas_draw_str(canvas, x, 21, buf);
    tools_fixed(a, sizeof(a), sh.pred_lon, 3);
    snprintf(buf, sizeof(buf), "%s E", a);
    canvas_draw_str(canvas, x, 30, buf);
    canvas_set_font(canvas, FontPrimary);
    fmt_dist(a, sizeof(a), dist);
    snprintf(buf, sizeof(buf), "%s %03ld", a, lroundf(bearing) % 360);
    canvas_draw_str(canvas, x, 41, buf);
    canvas_set_font(canvas, FontSecondary);
    uint8_t h, m, s2, mo, d;
    uint16_t y;
    hh_clock(&h, &m, &s2, &y, &mo, &d);
    int32_t mins = (h * 60 + m) + sh.pred_seconds / 60;
    snprintf(buf, sizeof(buf), "lands ~%02ld:%02ld", (long)(mins / 60 % 24), (long)(mins % 60));
    canvas_draw_str(canvas, x, 51, buf);
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(buf, sizeof(buf), "burst at %u km", c->burst_km);
    canvas_draw_str(canvas, x, 60, sh.burst_seen ? "measured descent" : buf);
}

static void draw_setup(Canvas* canvas, App* app) {
    SensorScreenState* s = &app->s.sensor;
    SondePrefs* c = &app->cfg.sonde;
    char val[24];
    tools_header(canvas, app, "SETUP", "");
    tools_field(canvas, app, 0, 11, HH_W, "My position", c->manual ? "entered" : zone_get(app->zone_home)->name, s->field == 0);
    tools_fixed(val, sizeof(val), c->lat1000 / 1000.0f, 3);
    tools_field(canvas, app, 0, 20, 63, "Lat", c->manual ? val : "-", s->field == 1);
    tools_fixed(val, sizeof(val), c->lon1000 / 1000.0f, 3);
    tools_field(canvas, app, 64, 20, 64, "Lon", c->manual ? val : "-", s->field == 2);
    snprintf(val, sizeof(val), "%u km", c->burst_km);
    tools_field(canvas, app, 0, 29, HH_W, "Burst altitude", val, s->field == 3);
    snprintf(val, sizeof(val), "%u.%u m/s", c->descent10 / 10, c->descent10 % 10);
    tools_field(canvas, app, 0, 38, HH_W, "Fall speed at ground", val, s->field == 4);
    tools_field(canvas, app, 0, 47, HH_W, "Hunt beeps", c->hunt ? "on" : "off", s->field == 5);
    tools_hint(canvas, app, "Left/Right: change");
}

/* ---------- Module ---------- */

void sonde_enter(App* app) {
    if(app->mode != ModeSondeSetup) session_start(app);
}

void sonde_tick(App* app) {
    UNUSED(app);
}

void sonde_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    switch(app->mode) {
    case ModeSondeRx:
        draw_receiver(canvas, app);
        break;
    case ModeSondeTrack:
        draw_track(canvas, app);
        break;
    case ModeSondeData:
        draw_data(canvas, app);
        break;
    case ModeSondeLanding:
        draw_landing(canvas, app);
        break;
    default:
        draw_setup(canvas, app);
        break;
    }
}

static void retune(App* app) {
    if(sh.started && !sh.scanning) radio_tune(app->cfg.sonde.freq_khz, true);
    rs41_init(&sh.rs41);
    prefs_touch(app);
}

void sonde_input(App* app, InputKey key, InputType type) {
    SensorScreenState* s = &app->s.sensor;
    SondePrefs* c = &app->cfg.sonde;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    int32_t fast = type == InputTypeRepeat ? 10 : 1;
    if(app->mode == ModeSondeRx) {
        if(sh.scanning) return;
        if(key == InputKeyOk) {
            if(sh.peak_khz && !sh.scanning) {
                // Apres un balayage : on se cale sur le pic
                c->freq_khz = sh.peak_khz;
                sh.peak_khz = 0;
                retune(app);
            } else {
                sh.scanning = true;
                sh.scan_khz = F_MIN;
                sh.peak_dbm = -127;
                memset(sh.scan_dbm, -127, sizeof(sh.scan_dbm));
                furi_hal_subghz_stop_async_rx();
            }
            return;
        }
        int32_t d = key == InputKeyRight ? 10 : key == InputKeyLeft ? -10 : key == InputKeyUp ? 1000 : key == InputKeyDown ? -1000 : 0;
        if(!d) return;
        sh.peak_khz = 0;
        int32_t f = (int32_t)c->freq_khz + d * (key == InputKeyLeft || key == InputKeyRight ? fast : 1);
        c->freq_khz = (uint32_t)(f < F_MIN ? F_MIN : f > F_MAX ? F_MAX : f);
        retune(app);
        return;
    }
    if(app->mode != ModeSondeSetup) return;
    if(key == InputKeyUp) s->field = (uint8_t)((s->field + 5) % 6);
    if(key == InputKeyDown || key == InputKeyOk) s->field = (uint8_t)((s->field + 1) % 6);
    int32_t d = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!d) return;
    if(s->field == 0) c->manual ^= 1;
    if(s->field == 1 && c->manual) {
        int32_t v = c->lat1000 + d * 10 * fast;
        c->lat1000 = v < -90000 ? -90000 : v > 90000 ? 90000 : v;
    }
    if(s->field == 2 && c->manual) {
        int32_t v = c->lon1000 + d * 10 * fast;
        c->lon1000 = v < -180000 ? -180000 : v > 180000 ? 180000 : v;
    }
    if(s->field == 3) {
        int32_t v = c->burst_km + d;
        c->burst_km = (uint8_t)(v < 10 ? 10 : v > 40 ? 40 : v);
    }
    if(s->field == 4) {
        int32_t v = c->descent10 + d * 5;
        c->descent10 = (uint8_t)(v < 20 ? 20 : v > 150 ? 150 : v);
    }
    if(s->field == 5) c->hunt ^= 1;
    if(sh.have) predict(app);
    prefs_touch(app);
}
