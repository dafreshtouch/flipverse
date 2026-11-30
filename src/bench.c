/*
 * Flippywood - src/bench.c
 * Utilise par : FW Toolbox
 *
 * Calculs d'electronique pour l'etabli :
 * - Resistor colors : code couleur a 4 ou 5 bagues -> valeur, tolerance, serie E.
 * - LED resistor : resistance serie d'une ou plusieurs LED, valeur E24, courant, puissance.
 * - Voltage divider : meilleure paire E24 pour une tension de sortie voulue.
 * - 555 timer : NE555 en astable, frequence et rapport cyclique, ecoute sur le haut-parleur.
 * - Number bases : decimal, hexadecimal, octal, binaire et caractere ASCII.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

/* ---------- Code couleur ---------- */

#define COLORS 12
enum {
    ColBlack,
    ColBrown,
    ColRed,
    ColOrange,
    ColYellow,
    ColGreen,
    ColBlue,
    ColViolet,
    ColGrey,
    ColWhite,
    ColGold,
    ColSilver,
};
static const char* const color_code[COLORS] = {"BLK", "BRN", "RED", "ORG", "YEL", "GRN", "BLU", "VIO", "GRY", "WHT", "GLD", "SLV"};
static const char* const color_name[COLORS] = {
    "black", "brown", "red", "orange", "yellow", "green", "blue", "violet", "grey", "white", "gold", "silver"};

// Couleurs permises pour chaque type de bague, dans l'ordre de defilement
static const uint8_t first_digit[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
static const uint8_t other_digit[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
static const uint8_t multiplier[] = {ColSilver, ColGold, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
static const uint8_t tolerance[] = {ColBrown, ColRed, ColGreen, ColBlue, ColViolet, ColGrey, ColGold, ColSilver};
static const char* const tolerance_text[COLORS] = {
    "", "1%", "2%", "", "", "0.5%", "0.25%", "0.1%", "0.05%", "", "5%", "10%"};

typedef enum {
    BandFirst,
    BandDigit,
    BandMult,
    BandTol,
} BandKind;

static BandKind band_kind(bool five, uint8_t band) {
    uint8_t count = five ? 5 : 4;
    if(band == 0) return BandFirst;
    if(band == count - 1) return BandTol;
    if(band == count - 2) return BandMult;
    return BandDigit;
}

static const uint8_t* band_colors(BandKind kind, uint8_t* count) {
    switch(kind) {
    case BandFirst:
        *count = sizeof(first_digit);
        return first_digit;
    case BandDigit:
        *count = sizeof(other_digit);
        return other_digit;
    case BandMult:
        *count = sizeof(multiplier);
        return multiplier;
    default:
        *count = sizeof(tolerance);
        return tolerance;
    }
}

static int8_t color_position(const uint8_t* list, uint8_t count, uint8_t color) {
    for(uint8_t i = 0; i < count; i++)
        if(list[i] == color) return (int8_t)i;
    return -1;
}

static int32_t mult_exponent(uint8_t color) {
    return color == ColGold ? -1 : color == ColSilver ? -2 : color;
}

static uint8_t exponent_color(int32_t e) {
    return e == -1 ? ColGold : e == -2 ? ColSilver : (uint8_t)e;
}

static void resistor_fix(ToolboxSettings* tb) {
    tb->res_five = tb->res_five ? 1 : 0;
    for(uint8_t b = 0; b < 4u + tb->res_five; b++) {
        uint8_t count;
        const uint8_t* list = band_colors(band_kind(tb->res_five, b), &count);
        if(tb->res_band[b] >= COLORS || color_position(list, count, tb->res_band[b]) < 0) tb->res_band[b] = list[0];
    }
}

static float resistor_value(const ToolboxSettings* tb, uint16_t* significant) {
    uint8_t digits = tb->res_five ? 3 : 2;
    uint16_t sig = 0;
    for(uint8_t i = 0; i < digits; i++) sig = (uint16_t)(sig * 10 + tb->res_band[i]);
    *significant = sig;
    float value = sig;
    int32_t e = mult_exponent(tb->res_band[digits]);
    for(; e > 0; e--) value *= 10.0f;
    for(; e < 0; e++) value /= 10.0f;
    return value;
}

// Passe de 4 a 5 bagues (ou l'inverse) en gardant la valeur quand c'est possible
static void resistor_toggle(ToolboxSettings* tb) {
    uint8_t* b = tb->res_band;
    if(!tb->res_five) {
        int32_t e = mult_exponent(b[2]);
        uint8_t tol = b[3];
        if(e - 1 >= -2) {
            b[3] = exponent_color(e - 1);
            b[2] = 0;
        } else {
            b[3] = b[2];
            b[2] = 0;
        }
        b[4] = tol;
        tb->res_five = 1;
    } else {
        int32_t e = mult_exponent(b[3]);
        uint8_t tol = b[4];
        b[2] = (b[2] == 0 && e + 1 <= 9) ? exponent_color(e + 1) : b[3];
        b[3] = tol;
        tb->res_five = 0;
    }
    resistor_fix(tb);
}

static void draw_resistor(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    uint8_t bands = 4 + tb->res_five;
    char buf[64], val[32];

    uint16_t sig;
    float ohms = resistor_value(tb, &sig);
    const char* series = tools_e_label(sig, tb->res_five ? 3 : 2);
    snprintf(buf, sizeof(buf), "%s  %u bands", series ? series : "not E96", (unsigned)bands);
    tools_header(canvas, app, "RESISTOR", buf);

    // Le composant : pattes, corps arrondi, bagues
    canvas_draw_line(canvas, 2, 21, 17, 21);
    canvas_draw_line(canvas, 110, 21, 125, 21);
    canvas_draw_rframe(canvas, 17, 14, 94, 15, 5);
    static const int32_t pos4[4] = {30, 44, 58, 94};
    static const int32_t pos5[5] = {27, 39, 51, 63, 95};
    const int32_t* pos = tb->res_five ? pos5 : pos4;
    for(uint8_t b = 0; b < bands; b++) {
        canvas_draw_box(canvas, pos[b], 14, 6, 15);
        if(b == t->field) canvas_draw_box(canvas, pos[b] + 1, 30, 4, 2); // repere sous la bague
    }

    // Codes des couleurs, la bague choisie en inverse
    canvas_set_font(canvas, FontBatteryPercent);
    int32_t x = 4;
    for(uint8_t b = 0; b < bands; b++) {
        int32_t w = canvas_string_width(canvas, color_code[tb->res_band[b]]) + 3;
        if(b == t->field) {
            canvas_draw_box(canvas, x - 2, 33, w, 9);
            hh_bg(canvas, app);
        }
        canvas_draw_str(canvas, x, 41, color_code[tb->res_band[b]]);
        hh_fg(canvas, app);
        x += w + 2;
    }

    tools_si(val, sizeof(val), ohms, "ohm");
    snprintf(buf, sizeof(buf), "%s  %s", val, tolerance_text[tb->res_band[bands - 1]]);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 53, buf);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str_aligned(canvas, 126, 53, AlignRight, AlignBottom, color_name[tb->res_band[t->field]]);
    tools_hint(canvas, app, "<> band  ^v color  OK 4/5");
}

static void resistor_input(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    uint8_t bands = 4 + tb->res_five;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(key == InputKeyOk && type == InputTypeShort) {
        resistor_toggle(tb);
        t->field = 0;
        tools_touch(app);
        return;
    }
    if(key == InputKeyLeft) t->field = (uint8_t)((t->field + bands - 1) % bands);
    if(key == InputKeyRight) t->field = (uint8_t)((t->field + 1) % bands);
    int32_t delta = key == InputKeyUp ? 1 : key == InputKeyDown ? -1 : 0;
    if(!delta) return;
    uint8_t count;
    const uint8_t* list = band_colors(band_kind(tb->res_five, t->field), &count);
    int8_t p = color_position(list, count, tb->res_band[t->field]);
    tb->res_band[t->field] = list[(p + count + delta) % count];
    tools_touch(app);
}

/* ---------- Resistance de LED ---------- */

#define SUPPLIES 11
static const uint16_t supply_dv[SUPPLIES] = {30, 33, 37, 45, 50, 60, 74, 90, 120, 138, 240}; // dixiemes de V
#define LEDS 9
static const char* const led_name[LEDS] = {"Red", "Yellow", "Orange", "Green", "Green 3V", "Blue", "White", "UV", "Infrared"};
static const uint8_t led_vf_dv[LEDS] = {20, 21, 21, 22, 30, 31, 31, 33, 13}; // tension directe typique
#define CURRENTS 9
static const uint8_t current_ma[CURRENTS] = {1, 2, 5, 10, 15, 20, 25, 30, 50};
#define LED_MAX_COUNT 6

static void draw_led(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    char buf[64], val[32], val2[32];
    float vs = supply_dv[tb->led_supply] / 10.0f;
    float vf = led_vf_dv[tb->led_color] / 10.0f * tb->led_count;
    float i = current_ma[tb->led_current] / 1000.0f;

    tools_fixed(val, sizeof(val), led_vf_dv[tb->led_color] / 10.0f, 1);
    snprintf(buf, sizeof(buf), "Vf %s V", val);
    tools_header(canvas, app, "LED RESISTOR", buf);
    tools_fixed(val2, sizeof(val2), vs, 1);
    snprintf(val, sizeof(val), "%s V", val2);
    tools_field(canvas, app, 0, 11, 63, "Supply", val, t->field == 0);
    tools_field(canvas, app, 64, 11, 64, "LED", led_name[tb->led_color], t->field == 1);
    snprintf(val, sizeof(val), "%u mA", (unsigned)current_ma[tb->led_current]);
    tools_field(canvas, app, 0, 20, 63, "Current", val, t->field == 2);
    snprintf(val, sizeof(val), "%u", (unsigned)tb->led_count);
    tools_field(canvas, app, 64, 20, 64, "In series", val, t->field == 3);

    if(vs - vf < 0.2f) {
        canvas_set_font(canvas, FontSecondary);
        tools_fixed(val, sizeof(val), vf + 0.2f, 1);
        snprintf(buf, sizeof(buf), "Supply too low: needs > %s V", val);
        canvas_draw_str(canvas, 2, 40, buf);
        canvas_draw_str(canvas, 2, 50, "Fewer LEDs in series?");
        return;
    }
    float exact = (vs - vf) / i;
    float r = tools_e_series(exact, 24, 1); // valeur juste au-dessus : courant un peu plus faible
    float ia = (vs - vf) / r, p = ia * ia * r;
    static const uint16_t rating_mw[] = {125, 250, 500, 1000, 2000, 5000};
    static const char* const rating_name[] = {"1/8 W", "1/4 W", "1/2 W", "1 W", "2 W", "5 W"};
    const char* rating = "> 5 W";
    for(uint8_t k = 0; k < 6; k++) {
        if(p * 2.0f <= rating_mw[k] / 1000.0f) {
            rating = rating_name[k];
            break;
        }
    }
    tools_si(val, sizeof(val), r, "ohm");
    canvas_set_font(canvas, FontPrimary);
    snprintf(buf, sizeof(buf), "R = %s", val);
    canvas_draw_str(canvas, 2, 41, buf);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str_aligned(canvas, 126, 41, AlignRight, AlignBottom, "E24");
    canvas_set_font(canvas, FontSecondary);
    tools_si(val, sizeof(val), exact, "ohm");
    tools_si(val2, sizeof(val2), ia, "A");
    snprintf(buf, sizeof(buf), "exact %s, gives %s", val, val2);
    canvas_draw_str(canvas, 2, 51, buf);
    tools_si(val, sizeof(val), p, "W");
    snprintf(buf, sizeof(buf), "Power %s: use %s", val, rating);
    canvas_draw_str(canvas, 2, 60, buf);
}

static void led_input(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(key == InputKeyUp) t->field = (uint8_t)((t->field + 3) % 4);
    if(key == InputKeyDown || key == InputKeyOk) t->field = (uint8_t)((t->field + 1) % 4);
    int32_t delta = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!delta) return;
    if(t->field == 0) tb->led_supply = tools_step(tb->led_supply, SUPPLIES, delta);
    if(t->field == 1) tb->led_color = tools_step(tb->led_color, LEDS, delta);
    if(t->field == 2) tb->led_current = tools_step(tb->led_current, CURRENTS, delta);
    if(t->field == 3) tb->led_count = (uint8_t)CLAMP((int32_t)tb->led_count + delta, LED_MAX_COUNT, 1);
    tools_touch(app);
}

/* ---------- Pont diviseur ---------- */

#define DIV_INPUTS 8
static const uint16_t div_vin_dv[DIV_INPUTS] = {33, 50, 90, 120, 138, 150, 240, 480};

typedef struct {
    float r1, r2, vout;
} Divider;

// Meilleure paire E24 : R2 parcourt 1 k a 91 k, R1 est la valeur E24 la plus proche de l'ideal
static Divider divider_best(float vin, float vout) {
    Divider best = {0.0f, 0.0f, 0.0f};
    float best_err = 1e9f, best_total = 1e9f;
    for(float r2 = 1000.0f; r2 < 99000.0f; r2 = tools_e_series(r2 * 1.02f, 24, 1)) {
        float r1 = tools_e_series(r2 * (vin / vout - 1.0f), 24, 0);
        if(r1 < 100.0f || r1 > 1e6f) continue;
        float v = vin * r2 / (r1 + r2);
        float err = fabsf(v - vout) / vout;
        float total = fabsf(logf((r1 + r2) / 47000.0f)); // a erreur egale : proche de 47 k
        if(err < best_err - 1e-5f || (err < best_err + 1e-5f && total < best_total)) {
            best_err = err;
            best_total = total;
            best.r1 = r1;
            best.r2 = r2;
            best.vout = v;
        }
    }
    return best;
}

static void draw_divider(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    char buf[64], val[32], val2[32];
    float vin = div_vin_dv[tb->div_vin] / 10.0f, vout = tb->div_vout / 10.0f;

    tools_header(canvas, app, "DIVIDER", "E24 pair");
    tools_fixed(val2, sizeof(val2), vin, 1);
    snprintf(val, sizeof(val), "%s V", val2);
    tools_field(canvas, app, 0, 11, 63, "Vin", val, t->field == 0);
    tools_fixed(val2, sizeof(val2), vout, 1);
    snprintf(val, sizeof(val), "%s V", val2);
    tools_field(canvas, app, 64, 11, 64, "Vout", val, t->field == 1);

    Divider d = divider_best(vin, vout);
    // Schema : IN -[R1]-+-[R2]- GND, la sortie au point milieu
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 0, 36, "IN");
    canvas_draw_str_aligned(canvas, 127, 36, AlignRight, AlignBottom, "GND");
    canvas_draw_line(canvas, 11, 32, 109, 32);
    hh_bg(canvas, app);
    canvas_draw_box(canvas, 22, 28, 28, 9);
    canvas_draw_box(canvas, 74, 28, 28, 9);
    hh_fg(canvas, app);
    canvas_draw_frame(canvas, 22, 28, 28, 9);
    canvas_draw_frame(canvas, 74, 28, 28, 9);
    canvas_draw_disc(canvas, 62, 32, 1);
    canvas_draw_line(canvas, 62, 33, 62, 39);
    tools_si(val, sizeof(val), d.r1, "");
    canvas_draw_str_aligned(canvas, 36, 36, AlignCenter, AlignBottom, val);
    tools_si(val, sizeof(val), d.r2, "");
    canvas_draw_str_aligned(canvas, 88, 36, AlignCenter, AlignBottom, val);
    canvas_draw_str(canvas, 20, 27, "R1");
    canvas_draw_str(canvas, 72, 27, "R2");
    canvas_draw_str_aligned(canvas, 62, 47, AlignCenter, AlignBottom, "OUT");

    canvas_set_font(canvas, FontSecondary);
    tools_fixed(val, sizeof(val), d.vout, 2);
    tools_fixed(val2, sizeof(val2), (d.vout - vout) / vout * 100.0f, 1);
    snprintf(buf, sizeof(buf), "Out %s V (%s%s%%)", val, d.vout >= vout ? "+" : "", val2);
    canvas_draw_str(canvas, 2, 56, buf);
    tools_si(val, sizeof(val), vin / (d.r1 + d.r2), "A");
    snprintf(buf, sizeof(buf), "Current %s", val);
    canvas_draw_str(canvas, 2, 64, buf);
}

static void divider_input(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(key == InputKeyUp || key == InputKeyDown || key == InputKeyOk) t->field = (uint8_t)(1 - t->field);
    int32_t delta = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!delta) return;
    if(t->field == 0) tb->div_vin = tools_step(tb->div_vin, DIV_INPUTS, delta);
    if(t->field == 1) tb->div_vout = (uint16_t)CLAMP((int32_t)tb->div_vout + delta, (int32_t)div_vin_dv[tb->div_vin] - 1, 1);
    tb->div_vout = (uint16_t)CLAMP((int32_t)tb->div_vout, (int32_t)div_vin_dv[tb->div_vin] - 1, 1);
    tools_touch(app);
}

/* ---------- NE555 astable ---------- */

static const uint8_t e6[6] = {10, 15, 22, 33, 47, 68};
#define R555_VALUES 25 // 100 ohm a 680 kohm, puis 1 Mohm
#define C555_VALUES 30 // 1 nF a 68 uF

static float r555(uint8_t i) {
    if(i >= R555_VALUES - 1) return 1e6f;
    float v = e6[i % 6] * 10.0f; // 100 ohm pour la premiere decade
    for(uint8_t d = 0; d < i / 6; d++) v *= 10.0f;
    return v;
}

static float c555(uint8_t i) {
    float v = e6[i % 6] * 1e-10f; // 1 nF pour la premiere decade
    for(uint8_t d = 0; d < i / 6; d++) v *= 10.0f;
    return v;
}

typedef struct {
    float freq, high, low;
} Astable;

static Astable astable(const ToolboxSettings* tb) {
    float r1 = r555(tb->t555_r1), r2 = r555(tb->t555_r2), c = c555(tb->t555_c);
    Astable a;
    a.high = 0.693f * (r1 + r2) * c;
    a.low = 0.693f * r2 * c;
    a.freq = 1.0f / (a.high + a.low);
    return a;
}

static void timer555_tick(App* app) {
    ToolState* t = &app->s.tool;
    if(!t->running) return;
    Astable a = astable(&app->tb);
    if(a.freq >= 20.0f && a.freq <= 8000.0f) {
        hh_tone(app, a.freq, 0.5f);
        return;
    }
    // Trop lent pour l'oreille : la LED clignote au rythme de la sortie
    float period_ms = (a.high + a.low) * 1000.0f;
    if(period_ms < 100.0f || period_ms > 600000.0f) return;
    uint32_t phase = (furi_get_tick() - t->start) % (uint32_t)period_ms;
    uint8_t on = phase < (uint32_t)(a.high * 1000.0f);
    if(on != t->flash) {
        t->flash = on;
        hh_led(app, on ? HhLedGreen : HhLedOff);
    }
}

static void draw_555(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    char buf[64], val[32], val2[32];
    Astable a = astable(tb);

    tools_header(canvas, app, "555 TIMER", "astable");
    tools_si(val, sizeof(val), r555(tb->t555_r1), "ohm");
    tools_field(canvas, app, 0, 11, 63, "R1", val, t->field == 0);
    tools_si(val, sizeof(val), r555(tb->t555_r2), "ohm");
    tools_field(canvas, app, 64, 11, 64, "R2", val, t->field == 1);
    tools_si(val, sizeof(val), c555(tb->t555_c), "F");
    tools_field(canvas, app, 0, 20, 63, "C", val, t->field == 2);
    float duty = a.high / (a.high + a.low) * 100.0f;
    tools_fixed(val2, sizeof(val2), duty, 0);
    snprintf(val, sizeof(val), "%s%%", val2);
    tools_field(canvas, app, 64, 20, 64, "Duty", val, false);

    canvas_set_font(canvas, FontPrimary);
    tools_si(val, sizeof(val), a.freq, "Hz");
    snprintf(buf, sizeof(buf), "f = %s", val);
    canvas_draw_str(canvas, 2, 38, buf);
    canvas_set_font(canvas, FontSecondary);
    tools_duration(val, sizeof(val), a.high);
    tools_duration(val2, sizeof(val2), a.low);
    if(a.high < 0.95f) tools_si(val, sizeof(val), a.high, "s");
    if(a.low < 0.95f) tools_si(val2, sizeof(val2), a.low, "s");
    snprintf(buf, sizeof(buf), "high %s  low %s", val, val2);
    canvas_draw_str(canvas, 2, 46, buf);

    // Trois periodes du signal de sortie
    int32_t period = 40, high = (int32_t)(period * a.high / (a.high + a.low));
    if(high < 1) high = 1;
    if(high > period - 1) high = period - 1;
    for(int32_t p = 0; p < 3; p++) {
        int32_t x = 4 + p * period;
        canvas_draw_line(canvas, x, 49, x, 54);
        canvas_draw_line(canvas, x, 49, x + high, 49);
        canvas_draw_line(canvas, x + high, 49, x + high, 54);
        canvas_draw_line(canvas, x + high, 54, x + period, 54);
    }
    if(t->running && t->flash) canvas_draw_disc(canvas, 122, 34, 3);
    tools_hint(canvas, app, t->running ? "OK stop" : (a.freq >= 20.0f && a.freq <= 8000.0f) ? "OK listen" : "OK blink LED");
}

static void timer555_input(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(key == InputKeyOk && type == InputTypeShort) {
        t->running = !t->running;
        t->start = furi_get_tick();
        t->flash = 0;
        if(!t->running) {
            hh_tone(app, 0.0f, 0.0f);
            hh_led(app, HhLedOff);
        }
        return;
    }
    if(key == InputKeyUp) t->field = (uint8_t)((t->field + 2) % 3);
    if(key == InputKeyDown) t->field = (uint8_t)((t->field + 1) % 3);
    int32_t delta = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!delta) return;
    if(t->field == 0) tb->t555_r1 = tools_step(tb->t555_r1, R555_VALUES, delta);
    if(t->field == 1) tb->t555_r2 = tools_step(tb->t555_r2, R555_VALUES, delta);
    if(t->field == 2) tb->t555_c = tools_step(tb->t555_c, C555_VALUES, delta);
    tools_touch(app);
}

/* ---------- Bases ---------- */

static const char* const control_names[33] = {
    "NUL", "SOH", "STX", "ETX", "EOT", "ENQ", "ACK", "BEL", "BS",  "TAB", "LF",
    "VT",  "FF",  "CR",  "SO",  "SI",  "DLE", "DC1", "DC2", "DC3", "DC4", "NAK",
    "SYN", "ETB", "CAN", "EM",  "SUB", "ESC", "FS",  "GS",  "RS",  "US",  "SPACE"};

static void draw_bases(Canvas* canvas, App* app) {
    ToolboxSettings* tb = &app->tb;
    char buf[64], chr[12];
    uint16_t v = tb->base_value;
    uint8_t bits = tb->base_wide ? 16 : 8;

    tools_header(canvas, app, "NUMBER BASES", tb->base_wide ? "16 bit" : "8 bit");
    snprintf(buf, sizeof(buf), "%u", (unsigned)v);
    hh_big_text(canvas, 2, 13, buf, 2);
    canvas_set_font(canvas, FontBatteryPercent);
    int32_t sv = tb->base_wide ? (int16_t)v : (int8_t)v;
    snprintf(buf, sizeof(buf), "signed %ld", (long)sv);
    canvas_draw_str_aligned(canvas, 126, 19, AlignRight, AlignBottom, buf);
    uint8_t low = (uint8_t)(v & 0xFF);
    if(tb->base_wide && v > 0xFF) {
        snprintf(chr, sizeof(chr), "U+%04X", (unsigned)v);
    } else if(low <= 32) {
        snprintf(chr, sizeof(chr), "%s", control_names[low]);
    } else if(low == 127) {
        snprintf(chr, sizeof(chr), "DEL");
    } else if(low > 127) {
        snprintf(chr, sizeof(chr), "--");
    } else {
        snprintf(chr, sizeof(chr), "'%c'", (char)low);
    }
    snprintf(buf, sizeof(buf), "char %s", chr);
    canvas_draw_str_aligned(canvas, 126, 27, AlignRight, AlignBottom, buf);

    canvas_set_font(canvas, FontKeyboard);
    if(tb->base_wide) {
        snprintf(buf, sizeof(buf), "HEX 0x%04X  OCT %o", (unsigned)v, (unsigned)v);
    } else {
        snprintf(buf, sizeof(buf), "HEX 0x%02X  OCT %03o", (unsigned)v, (unsigned)v);
    }
    canvas_draw_str(canvas, 2, 37, buf);

    // Binaire par groupes de 4, le bit sous le curseur en inverse
    int32_t cw = canvas_string_width(canvas, "0");
    int32_t width = bits * cw + (bits / 4 - 1) * (cw / 2);
    int32_t x = (HH_W - width) / 2;
    for(int8_t b = (int8_t)(bits - 1); b >= 0; b--) {
        char digit[2] = {(v >> b) & 1 ? '1' : '0', '\0'};
        if(b == tb->base_bit) {
            canvas_draw_box(canvas, x - 1, 39, cw + 1, 11);
            hh_bg(canvas, app);
        }
        canvas_draw_str(canvas, x, 48, digit);
        hh_fg(canvas, app);
        x += cw;
        if(b % 4 == 0) x += cw / 2;
    }
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(buf, sizeof(buf), "bit %u = %u", (unsigned)tb->base_bit, (unsigned)(1u << tb->base_bit));
    canvas_draw_str(canvas, 2, 56, buf);
    canvas_draw_str_aligned(canvas, 126, 56, AlignRight, AlignBottom, tb->base_wide ? "long OK: 8 bit" : "long OK: 16 bit");
    tools_hint(canvas, app, "^v +-1   <> bit   OK flip");
}

static void bases_input(App* app, InputKey key, InputType type) {
    ToolboxSettings* tb = &app->tb;
    uint16_t mask = tb->base_wide ? 0xFFFF : 0xFF;
    uint8_t bits = tb->base_wide ? 16 : 8;
    if(key == InputKeyOk && type == InputTypeLong) {
        tb->base_wide = !tb->base_wide;
        if(!tb->base_wide) {
            tb->base_value &= 0xFF;
            tb->base_bit %= 8;
        }
        tools_touch(app);
        return;
    }
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(key == InputKeyOk && type == InputTypeShort) tb->base_value ^= (uint16_t)(1u << tb->base_bit);
    if(key == InputKeyUp) tb->base_value = (uint16_t)((tb->base_value + 1) & mask);
    if(key == InputKeyDown) tb->base_value = (uint16_t)((tb->base_value - 1) & mask);
    if(key == InputKeyLeft) tb->base_bit = (uint8_t)((tb->base_bit + 1) % bits);
    if(key == InputKeyRight) tb->base_bit = (uint8_t)((tb->base_bit + bits - 1) % bits);
    tools_touch(app);
}

/* ---------- Aiguillage ---------- */

void bench_enter(App* app) {
    tools_load(app);
    ToolboxSettings* tb = &app->tb;
    resistor_fix(tb);
    if(tb->led_supply >= SUPPLIES) tb->led_supply = 4;
    if(tb->led_color >= LEDS) tb->led_color = 0;
    if(tb->led_current >= CURRENTS) tb->led_current = 4;
    if(tb->led_count < 1 || tb->led_count > LED_MAX_COUNT) tb->led_count = 1;
    if(tb->div_vin >= DIV_INPUTS) tb->div_vin = 3;
    tb->div_vout = (uint16_t)CLAMP((int32_t)tb->div_vout, (int32_t)div_vin_dv[tb->div_vin] - 1, 1);
    if(tb->t555_r1 >= R555_VALUES) tb->t555_r1 = 6;
    if(tb->t555_r2 >= R555_VALUES) tb->t555_r2 = 12;
    if(tb->t555_c >= C555_VALUES) tb->t555_c = 24;
    tb->base_wide = tb->base_wide ? 1 : 0;
    if(!tb->base_wide) tb->base_value &= 0xFF;
    tb->base_bit %= tb->base_wide ? 16 : 8;
}

void bench_tick(App* app) {
    if(app->mode == Mode555) timer555_tick(app);
}

void bench_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    switch(app->mode) {
    case ModeResistor:
        draw_resistor(canvas, app);
        break;
    case ModeLedResistor:
        draw_led(canvas, app);
        break;
    case ModeDivider:
        draw_divider(canvas, app);
        break;
    case Mode555:
        draw_555(canvas, app);
        break;
    default:
        draw_bases(canvas, app);
        break;
    }
}

void bench_input(App* app, InputKey key, InputType type) {
    switch(app->mode) {
    case ModeResistor:
        resistor_input(app, key, type);
        break;
    case ModeLedResistor:
        led_input(app, key, type);
        break;
    case ModeDivider:
        divider_input(app, key, type);
        break;
    case Mode555:
        timer555_input(app, key, type);
        break;
    default:
        bases_input(app, key, type);
        break;
    }
}
