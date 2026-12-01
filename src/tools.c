/*
 * Flipverse - src/tools.c
 * Utilise par : Flippywood, Ohm Sweet Ohm
 *
 * Briques communes des outils de Flippywood (plateau), d'Ohm Sweet Ohm (electronique),
 * de Sextant (meridienne) et de Marlin (navigation) : bandeau, champs de formulaire, ligne d'aide,
 * formats sans virgule flottante dans printf (le firmware n'aime pas les double),
 * series E de resistances et enregistrement des choix dans tools.bin.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

#include <stddef.h>
#include <math.h>

#define TOOLBOX_MAGIC    0x544F4F33 // "TOO3" : Orbit lab ajoute
#define TOOLBOX_MAGIC_V2 0x544F4F32 // "TOO2" : meridienne et navigation ; relu sans Orbit lab
#define TOOLBOX_SAVE_DELAY 20 // ticks : 1 s apres le dernier changement

typedef struct {
    uint32_t magic;
    ToolboxSettings tb;
} ToolboxFile;

/* ---------- Reglages memorises ---------- */

void tools_load(App* app) {
    if(app->tb_loaded) return;
    app->tb_loaded = true;

    ToolboxSettings* tb = &app->tb;
    memset(tb, 0, sizeof(ToolboxSettings));
    tb->roll = 1;
    tb->scene = 1;
    tb->take = 1;
    tb->fps = 2; // 25 i/s
    tb->tl_event = 8; // 1 h
    tb->tl_clip = 1; // 10 s
    tb->tl_fps = 1; // 25 i/s
    tb->nd_shutter = 6; // 1/125 s
    tb->nd_stops = 10; // ND1000
    tb->dof_focal = 10; // 50 mm
    tb->dof_aperture = 5; // f/4
    tb->dof_distance = 5; // 2 m
    tb->res_band[0] = 4; // jaune violet rouge or : 4,7 kohm 5 %
    tb->res_band[1] = 7;
    tb->res_band[2] = 2;
    tb->res_band[3] = 10;
    tb->res_band[4] = 10;
    tb->led_supply = 4; // 5 V
    tb->led_current = 4; // 15 mA
    tb->led_count = 1;
    tb->div_vin = 3; // 12 V
    tb->div_vout = 33; // 3,3 V
    tb->t555_r1 = 6; // 1 kohm
    tb->t555_r2 = 12; // 10 kohm
    tb->t555_c = 24; // 10 uF
    tb->base_value = 65; // 'A'
    tb->noon_deg = 17; // meridienne d'hiver a Bruxelles
    tb->noon_min10 = 300;
    tb->noon_eye2 = 5; // 2,5 m
    tb->cts_track = 225; // Oostende -> Dunkerque, a peu pres
    tb->cts_speed10 = 50;
    tb->cts_set = 60;
    tb->cts_drift10 = 15;
    tb->cts_dist10 = 250;
    tb->std_speed10 = 50;
    tb->std_dist10 = 200;
    tb->std_time_min = 240;
    tb->light_eye2 = 5;
    tb->light_height = 63; // phare d'Oostende, environ
    tb->light_nominal = 27;
    tb->anchor_depth10 = 50;
    tb->anchor_rise10 = 30;
    tb->anchor_free10 = 10;
    tb->anchor_ratio = 1; // 5:1
    tb->anchor_boat = 9;
    tb->beaufort_kn = 15;

    tb->orbit_alt = 420; // ISS
    tb->hoh_from = 400;
    tb->hoh_to = 35786; // orbite geostationnaire
    tb->rocket_isp = 340;
    tb->rocket_full10 = 1000; // 100 t
    tb->rocket_empty10 = 100; // 10 t

    ToolboxFile file;
    size_t n = hh_read_data_file("tools.bin", (char*)&file, sizeof(file));
    if(n == sizeof(file) && file.magic == TOOLBOX_MAGIC) {
        *tb = file.tb; // chaque module verifie ses index a l'entree
    } else if(n >= sizeof(uint32_t) + offsetof(ToolboxSettings, orbit_body) && file.magic == TOOLBOX_MAGIC_V2) {
        // Fichier d'avant Orbit lab : ses champs sont au debut, les nouveaux gardent leur defaut
        memcpy(tb, &file.tb, offsetof(ToolboxSettings, orbit_body));
    }
}

void tools_touch(App* app) {
    app->tb_dirty = TOOLBOX_SAVE_DELAY;
}

static void tools_save(App* app) {
    app->tb_dirty = 0;
    ToolboxFile file = {TOOLBOX_MAGIC, app->tb};
    hh_write_data_file("tools.bin", &file, sizeof(file));
}

void tools_background(App* app) {
    if(app->tb_dirty && --app->tb_dirty == 0) tools_save(app);
}

void tools_flush(App* app) {
    if(app->tb_dirty) tools_save(app);
}

/* ---------- Reglages d'une app dans son propre fichier ---------- */

typedef struct {
    uint32_t magic;
    uint16_t size; // octets de reglages qui suivent
    uint16_t reserved;
} PrefsHeader;

void prefs_open(App* app, const char* file, uint32_t magic, size_t size) {
    furi_check(size <= sizeof(app->cfg));
    app->cfg_file = file;
    app->cfg_magic = magic;
    app->cfg_size = (uint16_t)size;
    app->cfg_dirty = 0;

    uint8_t buf[sizeof(PrefsHeader) + sizeof(app->cfg)];
    size_t n = hh_read_data_file(file, (char*)buf, sizeof(buf));
    PrefsHeader header;
    if(n < sizeof(header)) return;
    memcpy(&header, buf, sizeof(header));
    if(header.magic != magic) return;
    size_t len = n - sizeof(header);
    if(len > header.size) len = header.size;
    if(len > size) len = size;
    memcpy(&app->cfg, buf + sizeof(header), len);
}

static void prefs_save(App* app) {
    app->cfg_dirty = 0;
    if(!app->cfg_file) return;
    uint8_t buf[sizeof(PrefsHeader) + sizeof(app->cfg)];
    PrefsHeader header = {app->cfg_magic, app->cfg_size, 0};
    memcpy(buf, &header, sizeof(header));
    memcpy(buf + sizeof(header), &app->cfg, app->cfg_size);
    hh_write_data_file(app->cfg_file, buf, sizeof(header) + app->cfg_size);
}

void prefs_touch(App* app) {
    app->cfg_dirty = TOOLBOX_SAVE_DELAY;
}

void prefs_background(App* app) {
    if(app->cfg_dirty && --app->cfg_dirty == 0) prefs_save(app);
}

void prefs_flush(App* app) {
    if(app->cfg_dirty) prefs_save(app);
}

/* ---------- Dessin ---------- */

void tools_header(Canvas* canvas, App* app, const char* title, const char* right) {
    hh_fg(canvas, app);
    canvas_draw_box(canvas, 0, 0, HH_W, 10);
    hh_bg(canvas, app);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 9, title);
    int32_t used = 2 + canvas_string_width(canvas, title);
    canvas_set_font(canvas, FontBatteryPercent);
    if(right && used + 4 + canvas_string_width(canvas, right) <= 126) {
        canvas_draw_str_aligned(canvas, 126, 8, AlignRight, AlignBottom, right);
    }
    hh_fg(canvas, app);
    canvas_set_font(canvas, FontSecondary);
}

// Une ligne de formulaire de 9 pixels : libelle a gauche, valeur a droite
void tools_field(Canvas* canvas, App* app, int32_t x, int32_t y, int32_t w, const char* label, const char* value, bool selected) {
    canvas_set_font(canvas, FontSecondary);
    hh_fg(canvas, app);
    if(selected) {
        canvas_draw_rbox(canvas, x, y, w, 9, 1);
        hh_bg(canvas, app);
    }
    canvas_draw_str(canvas, x + 2, y + 8, label);
    canvas_draw_str_aligned(canvas, x + w - 2, y + 8, AlignRight, AlignBottom, value);
    hh_fg(canvas, app);
}

// Petit cercle de degre apres un texte dont la ligne de base est y_base ; renvoie l'abscisse suivante
int32_t tools_degree_mark(Canvas* canvas, int32_t x, int32_t y_base, int32_t cap) {
    canvas_draw_circle(canvas, x + 2, y_base - cap + 1, 1);
    return x + 5;
}

// Champ de formulaire dont la valeur est en degres (les polices du Flipper n'ont pas le signe)
void tools_field_deg(Canvas* canvas, App* app, int32_t x, int32_t y, int32_t w, const char* label, const char* number, bool selected) {
    canvas_set_font(canvas, FontSecondary);
    hh_fg(canvas, app);
    if(selected) {
        canvas_draw_rbox(canvas, x, y, w, 9, 1);
        hh_bg(canvas, app);
    }
    canvas_draw_str(canvas, x + 2, y + 8, label);
    canvas_draw_str_aligned(canvas, x + w - 6, y + 8, AlignRight, AlignBottom, number);
    canvas_draw_circle(canvas, x + w - 4, y + 2, 1);
    hh_fg(canvas, app);
}

void tools_hint(Canvas* canvas, App* app, const char* text) {
    hh_fg(canvas, app);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str_aligned(canvas, HH_W / 2, 63, AlignCenter, AlignBottom, text);
    canvas_set_font(canvas, FontSecondary);
}

/* ---------- Formats ---------- */

void tools_fixed(char* out, size_t size, float value, uint8_t decimals) {
    static const int32_t scales[4] = {1, 10, 100, 1000};
    if(decimals > 3) decimals = 3;
    int32_t scale = scales[decimals];
    long v = lroundf(value * (float)scale);
    const char* sign = v < 0 ? "-" : "";
    if(v < 0) v = -v;
    long whole = v / scale, frac = v % scale;
    if(decimals == 0) {
        snprintf(out, size, "%s%ld", sign, whole);
    } else if(decimals == 1) {
        snprintf(out, size, "%s%ld.%01ld", sign, whole, frac);
    } else if(decimals == 2) {
        snprintf(out, size, "%s%ld.%02ld", sign, whole, frac);
    } else {
        snprintf(out, size, "%s%ld.%03ld", sign, whole, frac);
    }
}

// Retire les zeros inutiles : "4.70" -> "4.7", "2.00" -> "2"
static void trim_zeros(char* s) {
    char* dot = strchr(s, '.');
    if(!dot) return;
    char* end = s + strlen(s) - 1;
    while(end > dot && *end == '0') *end-- = '\0';
    if(end == dot) *end = '\0';
}

void tools_si(char* out, size_t size, float value, const char* unit) {
    static const char* const prefixes[] = {"p", "n", "u", "m", "", "k", "M", "G"};
    float v = fabsf(value);
    if(v < 1e-12f) {
        snprintf(out, size, "0 %s", unit);
        return;
    }
    int32_t p = 4;
    while(v >= 999.5f && p < 7) {
        v /= 1000.0f;
        p++;
    }
    while(v < 0.9995f && p > 0) {
        v *= 1000.0f;
        p--;
    }
    char num[16];
    tools_fixed(num, sizeof(num), v, v >= 99.95f ? 0 : v >= 9.995f ? 1 : 2);
    trim_zeros(num);
    snprintf(out, size, "%s%s %s%s", value < 0 ? "-" : "", num, prefixes[p], unit);
}

void tools_duration(char* out, size_t size, float seconds) {
    if(seconds < 0.0f) seconds = 0.0f;
    if(seconds < 0.95f) {
        long den = lroundf(1.0f / (seconds > 1e-6f ? seconds : 1e-6f));
        snprintf(out, size, "1/%ld s", den);
    } else if(seconds < 9.95f) {
        char num[12];
        tools_fixed(num, sizeof(num), seconds, 1);
        trim_zeros(num);
        snprintf(out, size, "%s s", num);
    } else if(seconds < 59.5f) {
        snprintf(out, size, "%ld s", lroundf(seconds));
    } else if(seconds < 3599.5f) {
        long s = lroundf(seconds);
        snprintf(out, size, "%ld min %02ld s", s / 60, s % 60);
    } else {
        long m = lroundf(seconds / 60.0f);
        snprintf(out, size, "%ld h %02ld min", m / 60, m % 60);
    }
}

void tools_distance(char* out, size_t size, float mm) {
    char num[16];
    if(mm < 995.0f) {
        snprintf(out, size, "%ld cm", lroundf(mm / 10.0f));
        return;
    }
    float m = mm / 1000.0f;
    tools_fixed(num, sizeof(num), m, m < 9.995f ? 2 : m < 99.95f ? 1 : 0);
    snprintf(out, size, "%s m", num);
}

/* ---------- Series E ---------- */

static const uint8_t e12[12] = {10, 12, 15, 18, 22, 27, 33, 39, 47, 56, 68, 82};
static const uint8_t e24[24] = {10, 11, 12, 13, 15, 16, 18, 20, 22, 24, 27, 30,
                                33, 36, 39, 43, 47, 51, 56, 62, 68, 75, 82, 91};
static const uint16_t e96[96] = {
    100, 102, 105, 107, 110, 113, 115, 118, 121, 124, 127, 130, 133, 137, 140, 143,
    147, 150, 154, 158, 162, 165, 169, 174, 178, 182, 187, 191, 196, 200, 205, 210,
    215, 221, 226, 232, 237, 243, 249, 255, 261, 267, 274, 280, 287, 294, 301, 309,
    316, 324, 332, 340, 348, 357, 365, 374, 383, 392, 402, 412, 422, 432, 442, 453,
    464, 475, 487, 499, 511, 523, 536, 549, 562, 576, 590, 604, 619, 634, 649, 665,
    681, 698, 715, 732, 750, 768, 787, 806, 825, 845, 866, 887, 909, 931, 953, 976};

// Valeur de la serie E12 ou E24 la plus proche (direction 0) ou juste au-dessus (1)
float tools_e_series(float value, uint8_t series, int8_t direction) {
    if(value <= 0.0f) return 0.0f;
    const uint8_t* table = series == 12 ? e12 : e24;
    uint8_t count = series == 12 ? 12 : 24;
    float decade = 1.0f;
    while(value >= decade * 10.0f) decade *= 10.0f;
    while(value < decade) decade /= 10.0f;
    float mant = value / decade * 10.0f; // 10 a 100
    if(direction > 0) {
        for(uint8_t i = 0; i < count; i++) {
            if(table[i] >= mant * 0.9999f) return table[i] * decade / 10.0f;
        }
        return decade * 10.0f;
    }
    // Plus proche en rapport (echelle logarithmique), y compris 100 = decade suivante
    float best = 0.0f, best_ratio = 1e9f;
    for(uint8_t i = 0; i <= count; i++) {
        float candidate = i < count ? table[i] : 100.0f;
        float ratio = candidate > mant ? candidate / mant : mant / candidate;
        if(ratio < best_ratio) {
            best_ratio = ratio;
            best = candidate;
        }
    }
    return best * decade / 10.0f;
}

// Serie la plus courante qui contient ces chiffres significatifs (2 ou 3 chiffres)
const char* tools_e_label(uint16_t significant, uint8_t digits) {
    uint16_t two = 0;
    if(digits == 2) two = significant;
    if(digits == 3 && significant % 10 == 0) two = significant / 10;
    if(two) {
        for(uint8_t i = 0; i < 12; i++)
            if(e12[i] == two) return "E12";
        for(uint8_t i = 0; i < 24; i++)
            if(e24[i] == two) return "E24";
    }
    uint16_t three = digits == 3 ? significant : (uint16_t)(significant * 10);
    for(uint8_t i = 0; i < 96; i++)
        if(e96[i] == three) return "E96";
    return NULL;
}

uint8_t tools_step(uint8_t index, uint8_t count, int32_t delta) {
    int32_t i = (int32_t)index + delta;
    if(i < 0) i = 0;
    if(i >= count) i = count - 1;
    return (uint8_t)i;
}
