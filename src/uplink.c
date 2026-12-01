/*
 * Flipverse - src/uplink.c
 * Utilise par : Uplink
 *
 * Le compagnon des radioamateurs pour les satellites :
 * - Satellites : les satellites FM et a transpondeur lineaire, et leur prochain passage ;
 * - Live : ou pointer l'antenne (azimut, elevation), et les frequences corrigees de l'effet
 *   Doppler a regler sur la radio, en montee et en descente, avec un bip quand il faut
 *   changer de canal ;
 * - Passes : les passages des trois prochains jours, et leur trace dans le ciel ;
 * - Frequencies : la table des frequences, modes et sous-tons.
 * Orbites : SGP4 de sat.c, elements integres (tle_ham.inc, mis a jour chaque semaine par
 * tools/update_tle.py) ou plus recents dans tle_ham.txt sur la carte SD. Lieu : la Home zone.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>
#include <stdlib.h>

#define UPLINK_MAGIC 0x55504C31 // "UPL1"
#define RAD          (3.14159265f / 180.0f)
#define C_KMS        299792.458f
#define TRACK_PTS    24

typedef enum {
    HamFm,
    HamAprs,
    HamLinear, // transpondeur lineaire inverseur (SSB, CW)
} HamMode;

typedef struct {
    const char* label;
    uint32_t catnum;
    uint32_t up_hz, down_hz; // centre de la bande passante pour un transpondeur lineaire
    uint8_t mode;
    uint16_t ctcss10; // sous-ton, dixiemes de Hz (0 : aucun)
} HamChannel;

// Frequences publiees par AMSAT ; elles changent parfois : voir amsat.org
static const HamChannel channels[] = {
    {"ISS voice", 25544, 145990000, 437800000, HamFm, 670},
    {"ISS APRS", 25544, 145825000, 145825000, HamAprs, 0},
    {"SO-50", 27607, 145850000, 436795000, HamFm, 670},
    {"AO-91", 43017, 435250000, 145960000, HamFm, 670},
    {"PO-101", 43678, 437500000, 145900000, HamFm, 1413},
    {"RS-44", 44909, 145965000, 435640000, HamLinear, 0},
    {"AO-07", 7530, 432150000, 145950000, HamLinear, 0},
    {"FO-29", 24278, 145950000, 435850000, HamLinear, 0},
};
#define CHANNELS COUNT_OF(channels)

typedef struct {
    const char* name;
    const char* line1;
    const char* line2;
} HamTle;

static const HamTle builtin[] = {
#include "tle_ham.inc"
};
#define SATS COUNT_OF(builtin)

typedef struct {
    bool loaded;
    uint8_t zone;
    Observer obs;
    Satellite sat[SATS];
    bool ok[SATS];
    char sd[SATS][2][70]; // TLE plus recents de la carte SD
    bool from_sd[SATS];
    PassSearch search[SATS];
    int32_t searched_from[SATS];
    uint8_t turn; // satellite dont la recherche avance
    // Live
    SatView now;
    bool now_ok;
    float range_rate; // km/s, positif : il s'eloigne
    int32_t now_t;
    bool was_up;
    uint32_t last_down_khz;
} UplinkHw;

static UplinkHw uh;

void uplink_prefs_init(App* app) {
    UplinkPrefs* c = &app->cfg.uplink;
    prefs_open(app, "uplink.bin", UPLINK_MAGIC, sizeof(UplinkPrefs));
    if(c->sel >= CHANNELS) c->sel = 0;
    c->exact = c->exact ? 1 : 0;
}

static int32_t now_unix(const App* app) {
    uint8_t second;
    return hh_now_utc(app, &second) * 60 + second;
}

static int32_t local_of(const App* app, int32_t unix_s) {
    return unix_s + zone_offset_at(app->zone_home, unix_s / 60) * 60;
}

static uint8_t sat_of(uint32_t catnum) {
    for(uint8_t i = 0; i < SATS; i++) {
        if((uint32_t)atoi(builtin[i].line1 + 2) == catnum) return i;
    }
    return 0;
}

/* ---------- Elements orbitaux : integres, ou plus recents sur la carte SD ---------- */

// Epoque comparable : annee * 1000 + jour
static double epoch_key(const char* line1) {
    char yy[3] = {line1[18], line1[19], '\0'};
    int32_t y = atoi(yy);
    return (y < 57 ? 2000 + y : 1900 + y) * D(1000.0) + strtod(line1 + 20, NULL);
}

typedef struct {
    char line1[70];
    bool have1;
} SdReader;

static bool sd_line(const char* text, void* ctx) {
    SdReader* r = ctx;
    if(text[0] == '1' && text[1] == ' ' && strlen(text) >= 69) {
        memcpy(r->line1, text, 69);
        r->line1[69] = '\0';
        r->have1 = true;
    } else if(text[0] == '2' && text[1] == ' ' && strlen(text) >= 69 && r->have1) {
        r->have1 = false;
        uint32_t cat = (uint32_t)atoi(r->line1 + 2);
        for(uint8_t i = 0; i < SATS; i++) {
            if((uint32_t)atoi(builtin[i].line1 + 2) != cat) continue;
            const char* current = uh.from_sd[i] ? uh.sd[i][0] : builtin[i].line1;
            if(epoch_key(r->line1) > epoch_key(current)) {
                memcpy(uh.sd[i][0], r->line1, 70);
                memcpy(uh.sd[i][1], text, 69);
                uh.sd[i][1][69] = '\0';
                uh.from_sd[i] = true;
            }
        }
    } else {
        r->have1 = false;
    }
    return true;
}

static void load(App* app) {
    uh.loaded = true;
    SdReader reader = {{0}, false};
    hh_read_data_lines("tle_ham.txt", sd_line, &reader);
    for(uint8_t i = 0; i < SATS; i++) {
        const char* l1 = uh.from_sd[i] ? uh.sd[i][0] : builtin[i].line1;
        const char* l2 = uh.from_sd[i] ? uh.sd[i][1] : builtin[i].line2;
        uh.ok[i] = tle_parse(&uh.sat[i], builtin[i].name, l1, l2);
    }
    uh.zone = 0xFF;
    UNUSED(app);
}

/* ---------- Passages, un peu a chaque tick ---------- */

static void restart_searches(App* app) {
    const Zone* z = zone_get(app->zone_home);
    sat_observer(&uh.obs, z->lat / 100.0f, z->lon / 100.0f);
    uh.zone = app->zone_home;
    int32_t now = now_unix(app);
    for(uint8_t i = 0; i < SATS; i++) {
        pass_search_start(&uh.search[i], now);
        uh.searched_from[i] = now;
    }
}

// Prochain passage d'un satellite (NULL : pas encore trouve)
static const Pass* next_pass(uint8_t s) {
    return uh.search[s].count ? &uh.search[s].passes[0] : NULL;
}

void uplink_background(App* app) {
    UplinkPrefs* c = &app->cfg.uplink;
    prefs_background(app);
    if(!uh.loaded) load(app);
    if(uh.zone != app->zone_home) restart_searches(app);
    int32_t now = now_unix(app);
    uint8_t selected = sat_of(channels[c->sel].catnum);
    // Le satellite choisi cherche ses passages des 3 jours ; les autres, juste le prochain
    for(uint8_t k = 0; k < SATS; k++) {
        const Pass* p = next_pass(k);
        if(p && p->los < now) {
            pass_search_start(&uh.search[k], now);
            uh.searched_from[k] = now;
        }
    }
    int32_t budget = 40;
    if(uh.ok[selected] && uh.search[selected].running) {
        pass_search_step(&uh.sat[selected], &uh.obs, &uh.search[selected], budget);
        budget = 0;
    }
    for(uint8_t n = 0; n < SATS && budget > 0; n++) {
        uint8_t k = (uint8_t)((uh.turn + n) % SATS);
        if(!uh.ok[k] || !uh.search[k].running || uh.search[k].count) continue;
        pass_search_step(&uh.sat[k], &uh.obs, &uh.search[k], budget);
        uh.turn = (uint8_t)(k + 1);
        budget = 0;
    }
}

/* ---------- Doppler ---------- */

static void update_now(App* app) {
    UplinkPrefs* c = &app->cfg.uplink;
    uint8_t s = sat_of(channels[c->sel].catnum);
    int32_t now = now_unix(app);
    // Vitesse radiale : difference centree sur une seconde (pres du satellite elle change vite)
    SatView before, after;
    uh.now_ok = uh.ok[s] && sat_state(&uh.sat[s], &uh.obs, now, 0, &uh.now) &&
                sat_state(&uh.sat[s], &uh.obs, now, -0.5f, &before) && sat_state(&uh.sat[s], &uh.obs, now, 0.5f, &after);
    uh.now_t = now;
    uh.range_rate = uh.now_ok ? after.range - before.range : 0.0f;
}

// Frequence a regler : on recoit f (1 - v/c) ; on emet f / (1 - v/c) pour que le satellite recoive f
static uint32_t doppler(uint32_t f, float rr, bool uplink) {
    float k = rr / C_KMS;
    // Le firmware compile avec -fsingle-precision-constant : D() garde les constantes en double
    double out = uplink ? (double)f / (D(1.0) - (double)k) : (double)f * (D(1.0) - (double)k);
    return (uint32_t)(out + D(0.5));
}

static void fmt_mhz(char* out, size_t size, uint32_t hz, bool exact) {
    if(exact) {
        snprintf(out, size, "%lu.%05lu", (unsigned long)(hz / 1000000), (unsigned long)(hz % 1000000 / 10));
    } else {
        uint32_t khz = (hz + 2500) / 5000 * 5; // canal de 5 kHz le plus proche
        snprintf(out, size, "%lu.%03lu", (unsigned long)(khz / 1000), (unsigned long)(khz % 1000));
    }
}

static void fmt_hm(const App* app, char* out, size_t size, int32_t unix_s) {
    int32_t l = local_of(app, unix_s);
    int32_t day_min = ((l / 60) % 1440 + 1440) % 1440;
    snprintf(out, size, "%02ld:%02ld", (long)(day_min / 60), (long)(day_min % 60));
}

static void fmt_wait(char* out, size_t size, int32_t seconds) {
    if(seconds < 3600) {
        snprintf(out, size, "%ld:%02ld", (long)(seconds / 60), (long)(seconds % 60));
    } else {
        snprintf(out, size, "%ldh%02ld", (long)(seconds / 3600), (long)(seconds / 60 % 60));
    }
}

/* ---------- Ecrans ---------- */

static void draw_sats(Canvas* canvas, App* app) {
    UplinkPrefs* c = &app->cfg.uplink;
    SensorScreenState* s = &app->s.sensor;
    char buf[40], a[16];
    tools_header(canvas, app, "SATELLITES", zone_get(app->zone_home)->name);
    int32_t now = now_unix(app);
    if(c->sel < s->top) s->top = c->sel;
    if(c->sel >= s->top + 5) s->top = (uint8_t)(c->sel - 4);
    for(uint8_t i = 0; i < 5 && s->top + i < CHANNELS; i++) {
        uint8_t ch = (uint8_t)(s->top + i);
        uint8_t k = sat_of(channels[ch].catnum);
        int32_t y = 11 + i * 10;
        hh_fg(canvas, app);
        if(ch == c->sel) {
            canvas_draw_rbox(canvas, 0, y, 124, 10, 2);
            hh_bg(canvas, app);
        }
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 3, y + 8, channels[ch].label);
        const Pass* p = next_pass(k);
        if(!uh.ok[k]) {
            snprintf(buf, sizeof(buf), "no orbit");
        } else if(!p) {
            snprintf(buf, sizeof(buf), "%s", uh.search[k].running ? "..." : "none in 3 days");
        } else if(p->aos <= now) {
            snprintf(buf, sizeof(buf), "UP NOW, max %d", p->max_el);
        } else {
            fmt_wait(a, sizeof(a), p->aos - now);
            snprintf(buf, sizeof(buf), "in %s, max %d", a, p->max_el);
        }
        canvas_draw_str_aligned(canvas, 121, y + 8, AlignRight, AlignBottom, buf);
    }
    hh_fg(canvas, app);
}

// Fleche d'azimut sur une rose, et barre d'elevation
static void draw_pointing(Canvas* canvas, float az, float el, bool up) {
    int32_t cx = 22, cy = 37, r = 18;
    canvas_draw_circle(canvas, cx, cy, r);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str_aligned(canvas, cx, cy - r - 1, AlignCenter, AlignBottom, "N");
    float ex = sinf(az), ey = -cosf(az);
    canvas_draw_line(canvas, cx, cy, cx + lroundf(ex * (r - 2)), cy + lroundf(ey * (r - 2)));
    canvas_draw_disc(canvas, cx + lroundf(ex * (r - 2)), cy + lroundf(ey * (r - 2)), up ? 2 : 1);
    // Elevation : 0 en bas, 90 en haut
    canvas_draw_frame(canvas, 44, 19, 4, 37);
    int32_t h = up ? (int32_t)(el / (90.0f * RAD) * 35.0f) : 0;
    if(h > 0) canvas_draw_box(canvas, 45, 55 - h, 2, h);
}

static void draw_live(Canvas* canvas, App* app) {
    UplinkPrefs* c = &app->cfg.uplink;
    const HamChannel* ch = &channels[c->sel];
    uint8_t k = sat_of(ch->catnum);
    char buf[48], a[24], b[16];
    if(ch->ctcss10) {
        snprintf(buf, sizeof(buf), "FM, tone %u.%u", ch->ctcss10 / 10, ch->ctcss10 % 10);
    } else {
        snprintf(buf, sizeof(buf), "%s", ch->mode == HamLinear ? "SSB/CW, inverting" : ch->mode == HamAprs ? "APRS 1200" : "FM");
    }
    tools_header(canvas, app, ch->label, buf);
    if(!uh.now_ok) {
        canvas_draw_str(canvas, 2, 30, "No orbit for this satellite");
        return;
    }
    float el = uh.now.el;
    bool up = el > 0.0f;
    draw_pointing(canvas, uh.now.az, el, up);
    canvas_set_font(canvas, FontSecondary);
    int32_t x = 54;
    if(up) {
        snprintf(buf, sizeof(buf), "AZ %ld", lroundf(uh.now.az / RAD));
        canvas_draw_str(canvas, x, 20, buf);
        snprintf(buf, sizeof(buf), "EL %ld", lroundf(el / RAD));
        canvas_draw_str(canvas, x + 38, 20, buf);
    } else {
        const Pass* p = next_pass(k);
        if(p) {
            fmt_wait(a, sizeof(a), p->aos - uh.now_t);
            snprintf(buf, sizeof(buf), "AOS in %s", a);
            canvas_draw_str(canvas, x, 20, buf);
        } else {
            canvas_draw_str(canvas, x, 20, "searching...");
        }
    }
    tools_fixed(a, sizeof(a), uh.range_rate, 2);
    snprintf(buf, sizeof(buf), "%ld km  %s km/s", lroundf(uh.now.range), a);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, x, 28, buf);

    // Frequences a regler, corrigees du Doppler
    bool exact = c->exact || ch->mode == HamLinear;
    uint32_t down = doppler(ch->down_hz, uh.range_rate, false);
    uint32_t upf = doppler(ch->up_hz, uh.range_rate, true);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, x, 38, "RX");
    canvas_draw_str(canvas, x, 56, "TX");
    canvas_set_font(canvas, FontPrimary);
    fmt_mhz(a, sizeof(a), down, exact);
    canvas_draw_str(canvas, x + 11, 39, a);
    fmt_mhz(a, sizeof(a), upf, exact);
    canvas_draw_str(canvas, x + 11, 57, a);
    canvas_set_font(canvas, FontBatteryPercent);
    int32_t shift = (int32_t)down - (int32_t)ch->down_hz;
    snprintf(b, sizeof(b), "%+ld Hz", (long)shift);
    canvas_draw_str(canvas, x + 11, 47, b);
    if(!exact) canvas_draw_str(canvas, x + 11, 63, "OK: exact");
}

static void draw_track(Canvas* canvas, App* app, const Pass* p, uint8_t k) {
    // Trace du passage dans le ciel : horizon en cercle, zenith au centre, nord en haut
    int32_t cx = 26, cy = 37, r = 25;
    canvas_draw_circle(canvas, cx, cy, r);
    canvas_draw_circle(canvas, cx, cy, r / 2);
    canvas_draw_dot(canvas, cx, cy);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str_aligned(canvas, cx, cy - r - 1, AlignCenter, AlignBottom, "N");
    int32_t px = 0, py = 0;
    for(int32_t i = 0; i <= TRACK_PTS; i++) {
        SatView v;
        int32_t t = p->aos + (p->los - p->aos) * i / TRACK_PTS;
        if(!sat_state(&uh.sat[k], &uh.obs, t, 0, &v)) continue;
        float rr = (90.0f - v.el / RAD) / 90.0f * r;
        if(rr > r) rr = (float)r;
        int32_t x = cx + lroundf(sinf(v.az) * rr), y = cy - lroundf(cosf(v.az) * rr);
        if(i) canvas_draw_line(canvas, px, py, x, y);
        if(i == 0) canvas_draw_disc(canvas, x, y, 2);
        px = x;
        py = y;
    }
    UNUSED(app);
}

static void draw_passes(Canvas* canvas, App* app) {
    UplinkPrefs* c = &app->cfg.uplink;
    SensorScreenState* s = &app->s.sensor;
    const HamChannel* ch = &channels[c->sel];
    uint8_t k = sat_of(ch->catnum);
    char buf[40], a[16], b[16];
    PassSearch* ps = &uh.search[k];
    snprintf(buf, sizeof(buf), "%u found%s", ps->count, ps->running ? "..." : "");
    tools_header(canvas, app, ch->label, buf);
    if(!ps->count) {
        canvas_draw_str(canvas, 2, 30, ps->running ? "Searching the next 3 days" : "No pass in 3 days");
        return;
    }
    if(s->sel >= ps->count) s->sel = 0;
    const Pass* p = &ps->passes[s->sel];
    draw_track(canvas, app, p, k);
    int32_t x = 58;
    canvas_set_font(canvas, FontSecondary);
    int32_t days = local_of(app, p->aos) / 86400 - local_of(app, uh.now_t ? uh.now_t : now_unix(app)) / 86400;
    fmt_hm(app, a, sizeof(a), p->aos);
    snprintf(buf, sizeof(buf), "%s%s", days == 0 ? "today " : days == 1 ? "tomorrow " : "in 2 days ", a);
    canvas_draw_str(canvas, x, 20, buf);
    snprintf(buf, sizeof(buf), "max %d, %ld min", p->max_el, (long)((p->los - p->aos + 30) / 60));
    canvas_draw_str(canvas, x, 30, buf);
    canvas_set_font(canvas, FontBatteryPercent);
    fmt_hm(app, a, sizeof(a), p->aos);
    fmt_hm(app, b, sizeof(b), p->los);
    snprintf(buf, sizeof(buf), "AOS %s %u", a, p->az_aos);
    canvas_draw_str(canvas, x, 40, buf);
    snprintf(buf, sizeof(buf), "LOS %s %u", b, p->az_los);
    canvas_draw_str(canvas, x, 47, buf);
    snprintf(buf, sizeof(buf), "%u/%u", s->sel + 1, ps->count);
    canvas_draw_str_aligned(canvas, 127, 63, AlignRight, AlignBottom, buf);
}

static void draw_freqs(Canvas* canvas, App* app) {
    SensorScreenState* s = &app->s.sensor;
    char buf[48], a[16], b[16];
    snprintf(buf, sizeof(buf), "%u/%u", s->top + 1, (unsigned)CHANNELS);
    tools_header(canvas, app, "FREQUENCIES", buf);
    if(s->top > CHANNELS - 3) s->top = CHANNELS - 3;
    for(uint8_t i = 0; i < 3; i++) {
        const HamChannel* ch = &channels[s->top + i];
        int32_t y = 11 + i * 18;
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 2, y + 8, ch->label);
        if(ch->ctcss10) {
            snprintf(buf, sizeof(buf), "FM, tone %u.%u Hz", ch->ctcss10 / 10, ch->ctcss10 % 10);
        } else {
            snprintf(buf, sizeof(buf), "%s", ch->mode == HamLinear ? "SSB/CW inverting" : ch->mode == HamAprs ? "APRS packet" : "FM");
        }
        canvas_draw_str_aligned(canvas, 126, y + 8, AlignRight, AlignBottom, buf);
        fmt_mhz(a, sizeof(a), ch->up_hz, false);
        fmt_mhz(b, sizeof(b), ch->down_hz, false);
        snprintf(buf, sizeof(buf), "up %s  down %s", a, b);
        canvas_set_font(canvas, FontBatteryPercent);
        canvas_draw_str(canvas, 2, y + 15, buf);
        if(i < 2) {
            for(int32_t x = 0; x < 128; x += 2) canvas_draw_dot(canvas, x, y + 17);
        }
    }
}

/* ---------- Module ---------- */

void uplink_enter(App* app) {
    if(!uh.loaded) load(app);
    if(uh.zone != app->zone_home) restart_searches(app);
    update_now(app);
    uh.was_up = uh.now_ok && uh.now.el > 0.0f;
    uh.last_down_khz = 0;
}

void uplink_tick(App* app) {
    if(app->mode != ModeUplinkLive || app->ticks % 4) return;
    update_now(app);
    if(!uh.now_ok) return;
    // Bip a l'apparition du satellite, et quand le canal FM a regler change
    bool up = uh.now.el > 0.0f;
    if(up && !uh.was_up) hh_beep(app, 1760.0f, 300);
    uh.was_up = up;
    const HamChannel* ch = &channels[app->cfg.uplink.sel];
    if(up && ch->mode == HamFm && !app->cfg.uplink.exact) {
        uint32_t khz = (doppler(ch->down_hz, uh.range_rate, false) + 2500) / 5000 * 5;
        if(uh.last_down_khz && khz != uh.last_down_khz) hh_beep(app, 1320.0f, 60);
        uh.last_down_khz = khz;
    }
}

void uplink_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    switch(app->mode) {
    case ModeUplinkSats:
        draw_sats(canvas, app);
        break;
    case ModeUplinkLive:
        draw_live(canvas, app);
        break;
    case ModeUplinkPasses:
        draw_passes(canvas, app);
        break;
    default:
        draw_freqs(canvas, app);
        break;
    }
}

void uplink_input(App* app, InputKey key, InputType type) {
    UplinkPrefs* c = &app->cfg.uplink;
    SensorScreenState* s = &app->s.sensor;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    int32_t d = key == InputKeyDown ? 1 : key == InputKeyUp ? -1 : 0;
    switch(app->mode) {
    case ModeUplinkSats:
        if(d) {
            c->sel = (uint8_t)((c->sel + CHANNELS + d) % CHANNELS);
            prefs_touch(app);
        }
        if(key == InputKeyOk) hh_enter(app, ModeUplinkLive);
        break;
    case ModeUplinkLive:
        if(key == InputKeyLeft || key == InputKeyRight) {
            c->sel = (uint8_t)((c->sel + CHANNELS + (key == InputKeyRight ? 1 : -1)) % CHANNELS);
            update_now(app);
            uh.last_down_khz = 0;
            prefs_touch(app);
        }
        if(key == InputKeyOk) {
            c->exact ^= 1;
            prefs_touch(app);
        }
        break;
    case ModeUplinkPasses: {
        uint8_t n = uh.search[sat_of(channels[c->sel].catnum)].count;
        if(d && n) s->sel = (uint8_t)((s->sel + n + d) % n);
        if(key == InputKeyLeft || key == InputKeyRight) {
            c->sel = (uint8_t)((c->sel + CHANNELS + (key == InputKeyRight ? 1 : -1)) % CHANNELS);
            s->sel = 0;
            prefs_touch(app);
        }
        break;
    }
    default:
        if(d) {
            int32_t top = s->top + d, last = (int32_t)CHANNELS - 3;
            s->top = (uint8_t)(top > last ? last : top < 0 ? 0 : top);
        }
        break;
    }
}
