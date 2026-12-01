/*
 * Flipverse - src/mendeleev.c
 * Utilise par : Mendeleev
 *
 * La chimie de poche :
 * - Periodic table : les 118 elements sur l'ecran entier (cases de 7 x 6 pixels, un motif par
 *   famille), puis la fiche de l'element (OK) ;
 * - Molar mass : une formule de six cases au plus, ou une formule toute faite, sa masse
 *   molaire, sa composition et la conversion grammes -> moles ;
 * - Constants : les constantes physiques (CODATA 2022) ;
 * - Units : un convertisseur d'unites.
 * Les donnees sont dans elements.c. Les choix sont gardes dans mendeleev.bin.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

#define CHEM_MAGIC 0x4D454E31 // "MEN1"

/* ---------- Formules toutes faites ---------- */

typedef struct {
    const char* name;
    uint8_t z[MOLAR_SLOTS];
    uint8_t n[MOLAR_SLOTS];
} Preset;

static const Preset presets[] = {
    {"Water", {1, 8}, {2, 1}},
    {"Carbon dioxide", {6, 8}, {1, 2}},
    {"Table salt", {11, 17}, {1, 1}},
    {"Glucose", {6, 1, 8}, {6, 12, 6}},
    {"Sucrose", {6, 1, 8}, {12, 22, 11}},
    {"Ethanol", {6, 1, 8}, {2, 6, 1}},
    {"Acetic acid", {6, 1, 8}, {2, 4, 2}},
    {"Methane", {6, 1}, {1, 4}},
    {"Ammonia", {7, 1}, {1, 3}},
    {"Sulfuric acid", {1, 16, 8}, {2, 1, 4}},
    {"Baking soda", {11, 1, 6, 8}, {1, 1, 1, 3}},
    {"Chalk", {20, 6, 8}, {1, 1, 3}},
    {"Rust", {26, 8}, {2, 3}},
    {"Ozone", {8}, {3}},
    {"Caffeine", {6, 1, 7, 8}, {8, 10, 4, 2}},
    {"Aspirin", {6, 1, 8}, {9, 8, 4}},
    {"Paracetamol", {6, 1, 7, 8}, {8, 9, 1, 2}},
};

/* ---------- Constantes ---------- */

typedef struct {
    const char* name;
    const char* value; // ecrite telle quelle : pas d'arrondi
} Constant;

static const Constant constants[] = {
    {"Speed of light c", "299792458 m/s, exact"},
    {"Planck h", "6.62607015e-34 J s, exact"},
    {"Reduced Planck h-bar", "1.054571817e-34 J s"},
    {"Elementary charge e", "1.602176634e-19 C, exact"},
    {"Boltzmann k", "1.380649e-23 J/K, exact"},
    {"Avogadro NA", "6.02214076e23 /mol, exact"},
    {"Gas constant R", "8.314462618 J/(mol K)"},
    {"Faraday F", "96485.33212 C/mol"},
    {"Molar volume (0 C, 1 atm)", "22.41396954 L/mol"},
    {"Gravitation G", "6.67430e-11 m3/(kg s2)"},
    {"Standard gravity g", "9.80665 m/s2, exact"},
    {"Stefan-Boltzmann", "5.670374419e-8 W/(m2 K4)"},
    {"Wien b", "2.897771955e-3 m K"},
    {"Electron mass", "9.1093837139e-31 kg"},
    {"Proton mass", "1.67262192595e-27 kg"},
    {"Neutron mass", "1.67492750056e-27 kg"},
    {"Atomic mass unit u", "1.66053906892e-27 kg"},
    {"Fine structure alpha", "7.2973525643e-3 = 1/137.036"},
    {"Electric constant e0", "8.8541878188e-12 F/m"},
    {"Magnetic constant u0", "1.25663706127e-6 N/A2"},
    {"Bohr radius", "5.29177210544e-11 m"},
    {"Rydberg constant", "10973731.568157 /m"},
    {"Electronvolt", "1.602176634e-19 J, exact"},
    {"Standard atmosphere", "101325 Pa, exact"},
    {"Absolute zero", "-273.15 C = 0 K, exact"},
};

/* ---------- Unites ---------- */

typedef struct {
    const char* name;
    float to_si; // valeur d'une unite en unite SI (temperatures : voir unit_to_si)
} Unit;

typedef struct {
    const char* name;
    const Unit* units;
    uint8_t count;
} UnitCategory;

static const Unit u_length[] = {{"m", 1.0f}, {"km", 1000.0f}, {"cm", 0.01f}, {"mm", 0.001f}, {"in", 0.0254f},
                                {"ft", 0.3048f}, {"yd", 0.9144f}, {"mi", 1609.344f}, {"NM", 1852.0f}};
static const Unit u_mass[] = {{"kg", 1.0f}, {"g", 0.001f}, {"mg", 1e-6f}, {"t", 1000.0f}, {"lb", 0.45359237f},
                              {"oz", 0.028349523f}, {"ct", 0.0002f}};
static const Unit u_temp[] = {{"C", 1.0f}, {"F", 1.0f}, {"K", 1.0f}};
static const Unit u_pressure[] = {{"Pa", 1.0f}, {"hPa", 100.0f}, {"kPa", 1000.0f}, {"bar", 1e5f}, {"atm", 101325.0f},
                                  {"psi", 6894.7573f}, {"mmHg", 133.32239f}, {"inHg", 3386.389f}};
static const Unit u_energy[] = {{"J", 1.0f}, {"kJ", 1000.0f}, {"cal", 4.184f}, {"kcal", 4184.0f}, {"Wh", 3600.0f},
                                {"kWh", 3.6e6f}, {"eV", 1.602176634e-19f}, {"BTU", 1055.0559f}};
static const Unit u_speed[] = {{"m/s", 1.0f}, {"km/h", 0.27777778f}, {"kt", 0.51444444f}, {"mph", 0.44704f},
                               {"ft/min", 0.00508f}, {"Mach", 340.294f}};
static const Unit u_volume[] = {{"L", 0.001f}, {"mL", 1e-6f}, {"m3", 1.0f}, {"US gal", 0.0037854118f},
                                {"UK gal", 0.00454609f}, {"US fl oz", 2.9573530e-5f}, {"ft3", 0.028316847f}};
static const Unit u_power[] = {{"W", 1.0f}, {"kW", 1000.0f}, {"hp", 745.69987f}, {"PS", 735.49875f}, {"BTU/h", 0.29307107f}};

static const UnitCategory categories[] = {
    {"Length", u_length, COUNT_OF(u_length)},       {"Mass", u_mass, COUNT_OF(u_mass)},
    {"Temperature", u_temp, COUNT_OF(u_temp)},      {"Pressure", u_pressure, COUNT_OF(u_pressure)},
    {"Energy", u_energy, COUNT_OF(u_energy)},       {"Speed", u_speed, COUNT_OF(u_speed)},
    {"Volume", u_volume, COUNT_OF(u_volume)},       {"Power", u_power, COUNT_OF(u_power)},
};

#define CAT_TEMPERATURE 2

static float unit_to_si(uint8_t cat, uint8_t unit, float v) {
    if(cat == CAT_TEMPERATURE) return unit == 0 ? v + 273.15f : unit == 1 ? (v - 32.0f) * 5.0f / 9.0f + 273.15f : v;
    return v * categories[cat].units[unit].to_si;
}

static float unit_from_si(uint8_t cat, uint8_t unit, float si) {
    if(cat == CAT_TEMPERATURE) return unit == 0 ? si - 273.15f : unit == 1 ? (si - 273.15f) * 9.0f / 5.0f + 32.0f : si;
    return si / categories[cat].units[unit].to_si;
}

/* ---------- Reglages ---------- */

static void load_preset(ChemPrefs* c, uint8_t index) {
    const Preset* p = &presets[index];
    for(uint8_t i = 0; i < MOLAR_SLOTS; i++) {
        c->slot_z[i] = p->z[i];
        c->slot_n[i] = p->z[i] ? p->n[i] : 0;
    }
    c->preset = index;
}

void mendeleev_prefs_init(App* app) {
    ChemPrefs* c = &app->cfg.chem;
    c->z = 26;
    load_preset(c, 3);
    c->grams10 = 100;
    c->unit_value10 = 10;
    prefs_open(app, "mendeleev.bin", CHEM_MAGIC, sizeof(ChemPrefs));
    if(c->z < 1 || c->z > 118) c->z = 26;
    for(uint8_t i = 0; i < MOLAR_SLOTS; i++) {
        if(c->slot_z[i] > 118 || c->slot_n[i] > 99) {
            load_preset(c, 3);
            break;
        }
    }
    if(c->preset >= COUNT_OF(presets)) c->preset = 0;
    if(c->unit_cat >= COUNT_OF(categories)) c->unit_cat = 0;
    if(c->unit_from >= categories[c->unit_cat].count) c->unit_from = 0;
    if(c->unit_exp < -12 || c->unit_exp > 12) c->unit_exp = 0;
}

/* ---------- Petits outils ---------- */

static int32_t wrap_add(int32_t value, int32_t delta, int32_t modulo) {
    value = (value + delta) % modulo;
    return value < 0 ? value + modulo : value;
}

static int32_t clamp_add(int32_t value, int32_t delta, int32_t lo, int32_t hi) {
    value += delta;
    return value < lo ? lo : value > hi ? hi : value;
}

// Nombre a `digits` chiffres significatifs : 1234, 0.01234, 1.234e-19
static void fmt_sig(char* out, size_t size, float v, uint8_t digits) {
    float a = fabsf(v);
    if(a < 1e-30f) {
        snprintf(out, size, "0");
        return;
    }
    int32_t e = (int32_t)floorf(log10f(a));
    if(e >= -3 && e < 7) {
        int32_t decimals = (int32_t)digits - 1 - e;
        if(decimals < 0) decimals = 0;
        if(decimals > 3) decimals = 3;
        tools_fixed(out, size, v, (uint8_t)decimals);
        // Zeros inutiles apres la virgule
        char* dot = strchr(out, '.');
        if(dot) {
            char* end = out + strlen(out) - 1;
            while(end > dot && *end == '0') *end-- = '\0';
            if(end == dot) *end = '\0';
        }
        return;
    }
    float m = v / powf(10.0f, (float)e);
    if(fabsf(m) >= 9.9995f) {
        m /= 10.0f;
        e++;
    }
    char mant[16];
    tools_fixed(mant, sizeof(mant), m, (uint8_t)(digits > 1 ? digits - 1 : 0));
    snprintf(out, size, "%se%ld", mant, (long)e);
}

static void fmt_mass(char* out, size_t size, const Element* e) {
    if(e->bracket) {
        snprintf(out, size, "[%ld]", lroundf(e->mass));
    } else {
        tools_fixed(out, size, e->mass, 3);
        char* dot = strchr(out, '.');
        if(dot) {
            char* end = out + strlen(out) - 1;
            while(end > dot && *end == '0') *end-- = '\0';
            if(end == dot) *end = '\0';
        }
    }
}

/* =====================================================================
 * Tableau periodique
 * ===================================================================== */

#define CELL_W 7
#define CELL_H 6

static int32_t cell_x(uint8_t col) {
    return 1 + col * CELL_W;
}

static int32_t cell_y(uint8_t row) {
    return row < 7 ? 9 + row * CELL_H : 10 + row * CELL_H;
}

// Une case : un motif par famille, pour reconnaitre les blocs d'un coup d'oeil
static void draw_cell(Canvas* canvas, int32_t x, int32_t y, uint8_t category) {
    const int32_t w = CELL_W - 1, h = CELL_H - 1;
    switch(category) {
    case ChemAlkali:
        canvas_draw_box(canvas, x, y, w, h);
        break;
    case ChemAlkaline:
        for(int32_t i = 0; i < w; i += 2) canvas_draw_line(canvas, x + i, y, x + i, y + h - 1);
        canvas_draw_frame(canvas, x, y, w, h);
        break;
    case ChemTransition:
        canvas_draw_box(canvas, x, y, w, h);
        canvas_draw_line(canvas, x, y, x + w - 1, y);
        break;
    case ChemPostTransition:
        canvas_draw_frame(canvas, x, y, w, h);
        canvas_draw_box(canvas, x, y + 2, w, h - 2);
        break;
    case ChemMetalloid:
        for(int32_t j = 0; j < h; j++) {
            for(int32_t i = (j & 1); i < w; i += 2) canvas_draw_dot(canvas, x + i, y + j);
        }
        break;
    case ChemNonmetal:
        canvas_draw_frame(canvas, x, y, w, h);
        break;
    case ChemHalogen:
        canvas_draw_frame(canvas, x, y, w, h);
        canvas_draw_line(canvas, x + 1, y + 2, x + w - 2, y + 2);
        break;
    case ChemNoble:
        canvas_draw_frame(canvas, x, y, w, h);
        canvas_draw_dot(canvas, x + 2, y + 2);
        canvas_draw_dot(canvas, x + 3, y + 2);
        break;
    case ChemLanthanide:
        for(int32_t j = 0; j < h; j += 2) canvas_draw_line(canvas, x, y + j, x + w - 1, y + j);
        break;
    default: // actinides
        for(int32_t j = 0; j < h; j += 2) {
            for(int32_t i = (j & 2) ? 1 : 0; i < w; i += 2) canvas_draw_dot(canvas, x + i, y + j);
        }
        canvas_draw_frame(canvas, x, y, w, h);
        break;
    }
}

// Petite case du lanthane et de l'actinium dans le groupe 3 : renvoi vers les lignes du bas
static void draw_f_marker(Canvas* canvas, uint8_t row) {
    int32_t x = cell_x(2), y = cell_y(row);
    canvas_draw_dot(canvas, x + 2, y + 2);
    canvas_draw_dot(canvas, x + 3, y + 2);
}

static void draw_table(Canvas* canvas, App* app) {
    ChemPrefs* c = &app->cfg.chem;
    const Element* sel = chem_element(c->z);
    char buf[48], mass[16];

    for(uint8_t z = 1; z <= 118; z++) {
        uint8_t r, col;
        chem_position(z, &r, &col);
        draw_cell(canvas, cell_x(col), cell_y(r), chem_elements[z - 1].category);
    }
    draw_f_marker(canvas, 5);
    draw_f_marker(canvas, 6);

    // Le curseur clignote : la case de l'element choisi s'eteint et s'entoure d'un cadre
    uint8_t r, col;
    chem_position(c->z, &r, &col);
    int32_t x = cell_x(col), y = cell_y(r);
    if((app->ticks / 6) % 2 == 0) {
        hh_bg(canvas, app);
        canvas_draw_box(canvas, x - 1, y - 1, CELL_W + 1, CELL_H + 1);
        hh_fg(canvas, app);
        canvas_draw_frame(canvas, x - 1, y - 1, CELL_W + 1, CELL_H + 1);
    }

    // En haut : l'element choisi ; dans le creux du tableau (groupes 3 a 12, periodes 1 a 3) :
    // sa famille et son etat
    static const char* const short_names[] = {
        "Nonmetal", "Noble gas", "Alkali metal", "Alkaline earth", "Metalloid",
        "Halogen", "Post-transition", "Transition metal", "Lanthanide", "Actinide",
    };
    static const char* const states[] = {"solid", "liquid", "gas", "state unknown"};
    fmt_mass(mass, sizeof(mass), sel);
    canvas_set_font(canvas, FontSecondary);
    snprintf(buf, sizeof(buf), "%u %s %s", (unsigned)c->z, sel->symbol, sel->name);
    canvas_draw_str(canvas, 2, 7, buf);
    canvas_draw_str_aligned(canvas, 127, 7, AlignRight, AlignBottom, mass);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, cell_x(2) + 1, 16, short_names[sel->category < 10 ? sel->category : 0]);
    if(sel->en100) {
        char en[12];
        tools_fixed(en, sizeof(en), sel->en100 / 100.0f, 2);
        snprintf(buf, sizeof(buf), "%s, EN %s", states[sel->state], en);
    } else {
        snprintf(buf, sizeof(buf), "%s", states[sel->state]);
    }
    canvas_draw_str(canvas, cell_x(2) + 1, 23, buf);
}

static void fmt_celsius(char* out, size_t size, uint16_t kelvin) {
    snprintf(out, size, "%ld", lroundf(kelvin - 273.15f));
}

static void draw_sheet(Canvas* canvas, App* app) {
    ChemPrefs* c = &app->cfg.chem;
    const Element* e = chem_element(c->z);
    char buf[64], a[16], b[16];
    static const char* const states[] = {"Solid", "Liquid", "Gas", "State unknown"};

    snprintf(buf, sizeof(buf), "%u / 118", (unsigned)c->z);
    tools_header(canvas, app, e->name, buf);

    // La case de l'element, comme sur une affiche de classe
    canvas_draw_rframe(canvas, 2, 12, 30, 29, 2);
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(buf, sizeof(buf), "%u", (unsigned)c->z);
    canvas_draw_str(canvas, 5, 19, buf);
    fmt_mass(a, sizeof(a), e);
    canvas_draw_str_aligned(canvas, 17, 38, AlignCenter, AlignBottom, a);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 17, 31, AlignCenter, AlignBottom, e->symbol);

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 36, 20, chem_category_name(e->category));
    if(e->group) {
        snprintf(buf, sizeof(buf), "Group %u, period %u", e->group, e->period);
    } else {
        snprintf(buf, sizeof(buf), "f-block, period %u", e->period);
    }
    canvas_draw_str(canvas, 36, 29, buf);
    if(e->en100) {
        tools_fixed(a, sizeof(a), e->en100 / 100.0f, 2);
        snprintf(buf, sizeof(buf), "%s, EN %s", states[e->state], a);
    } else {
        snprintf(buf, sizeof(buf), "%s", states[e->state]);
    }
    canvas_draw_str(canvas, 36, 38, buf);

    // Fusion et ebullition en degres Celsius
    if(e->sublimes) {
        fmt_celsius(a, sizeof(a), e->boil_k);
        snprintf(buf, sizeof(buf), "Sublimes at %s", a);
    } else if(e->melt_k && e->boil_k) {
        fmt_celsius(a, sizeof(a), e->melt_k);
        fmt_celsius(b, sizeof(b), e->boil_k);
        snprintf(buf, sizeof(buf), "Melt %s, boil %s", a, b);
    } else if(e->boil_k) {
        fmt_celsius(b, sizeof(b), e->boil_k);
        snprintf(buf, sizeof(buf), "Boils at %s", b);
    } else {
        snprintf(buf, sizeof(buf), "Melting point unknown");
    }
    int32_t x = 2 + canvas_string_width(canvas, buf);
    canvas_draw_str(canvas, 2, 49, buf);
    if(e->melt_k || e->boil_k) {
        x = tools_degree_mark(canvas, x, 49, 7);
        canvas_draw_str(canvas, x, 49, "C");
    }

    canvas_set_font(canvas, FontBatteryPercent);
    if(e->density > 0.0f) {
        fmt_sig(a, sizeof(a), e->density, 4);
        snprintf(b, sizeof(b), "%s", e->state == 2 ? "g/L" : "g/cm3");
    } else {
        snprintf(a, sizeof(a), "?");
        b[0] = '\0';
    }
    char year[24];
    if(e->year) {
        snprintf(year, sizeof(year), "found %d", e->year);
    } else {
        snprintf(year, sizeof(year), "antiquity");
    }
    snprintf(buf, sizeof(buf), "%s %s", a, b);
    canvas_draw_str(canvas, 2, 56, buf);
    canvas_draw_str_aligned(canvas, 127, 56, AlignRight, AlignBottom, year);
    canvas_draw_str(canvas, 2, 63, e->config);
}

// Case voisine dans une direction ; Haut / Bas : l'element de la ligne voisine le plus proche
static uint8_t table_move(uint8_t z, InputKey key) {
    uint8_t row, col;
    chem_position(z, &row, &col);
    if(key == InputKeyLeft || key == InputKeyRight) {
        int32_t d = key == InputKeyRight ? 1 : -1;
        for(int32_t i = 1; i <= 18; i++) {
            uint8_t found = chem_at(row, (uint8_t)wrap_add(col, d * i, 18));
            if(found) return found;
        }
        return z;
    }
    int32_t d = key == InputKeyDown ? 1 : -1;
    uint8_t target = (uint8_t)wrap_add(row, d, 9);
    uint8_t best = z;
    int32_t best_dist = 99;
    for(uint8_t c = 0; c < 18; c++) {
        uint8_t found = chem_at(target, c);
        int32_t dist = c > col ? c - col : col - c;
        if(found && dist < best_dist) {
            best = found;
            best_dist = dist;
        }
    }
    return best;
}

static void input_table(App* app, InputKey key, InputType type) {
    ChemState* s = &app->s.chem;
    ChemPrefs* c = &app->cfg.chem;
    if(key == InputKeyOk) {
        if(type == InputTypeShort) s->view ^= 1;
        return;
    }
    if(s->view == 1) {
        // Fiche : element precedent ou suivant
        int32_t d = key == InputKeyRight || key == InputKeyDown ? 1 : key == InputKeyLeft || key == InputKeyUp ? -1 : 0;
        if(d) c->z = (uint8_t)(wrap_add(c->z - 1, d, 118) + 1);
    } else {
        c->z = table_move(c->z, key);
    }
    prefs_touch(app);
}

/* =====================================================================
 * Masse molaire
 * ===================================================================== */

// Position du curseur : 0 formule toute faite, 1..6 cases, 7 masse en grammes
#define POS_PRESET 0
#define POS_GRAMS  (MOLAR_SLOTS + 1)

static uint8_t slots_used(const ChemPrefs* c) {
    uint8_t n = 0;
    for(uint8_t i = 0; i < MOLAR_SLOTS; i++) {
        if(c->slot_z[i] && c->slot_n[i]) n = (uint8_t)(i + 1);
    }
    return n;
}

static void draw_molar(Canvas* canvas, App* app) {
    ChemState* s = &app->s.chem;
    ChemPrefs* c = &app->cfg.chem;
    char buf[64], a[16];

    if(s->view == 1) {
        // Choix de l'element d'une case dans le tableau
        draw_table(canvas, app);
        canvas_set_font(canvas, FontBatteryPercent);
        hh_bg(canvas, app);
        canvas_draw_box(canvas, 90, 0, 38, 8);
        hh_fg(canvas, app);
        canvas_draw_str_aligned(canvas, 126, 7, AlignRight, AlignBottom, "OK: pick");
        return;
    }

    bool custom = true;
    const Preset* p = &presets[c->preset];
    if(memcmp(p->z, c->slot_z, MOLAR_SLOTS) == 0) {
        custom = false;
        for(uint8_t i = 0; i < MOLAR_SLOTS; i++) {
            if(p->z[i] && p->n[i] != c->slot_n[i]) custom = true;
        }
    }
    tools_header(canvas, app, "MOLAR MASS", custom ? "your formula" : p->name);

    // La formule : symboles et indices, une case de plus pour en ajouter une
    uint8_t used = slots_used(c);
    uint8_t shown = used < MOLAR_SLOTS ? used + 1 : MOLAR_SLOTS;
    int32_t x = 4;
    canvas_set_font(canvas, FontSecondary);
    if(s->field == POS_PRESET) canvas_draw_frame(canvas, 0, 12, 5, 13);
    canvas_draw_str(canvas, 1, 22, "<");
    x = 9;
    for(uint8_t i = 0; i < shown; i++) {
        int32_t x0 = x;
        if(c->slot_z[i] && c->slot_n[i]) {
            canvas_set_font(canvas, FontPrimary);
            const char* sym = chem_element(c->slot_z[i])->symbol;
            canvas_draw_str(canvas, x, 22, sym);
            x += canvas_string_width(canvas, sym) + 1;
            if(c->slot_n[i] > 1) {
                canvas_set_font(canvas, FontBatteryPercent);
                snprintf(a, sizeof(a), "%u", c->slot_n[i]);
                canvas_draw_str(canvas, x, 24, a);
                x += canvas_string_width(canvas, a) + 1;
            }
        } else {
            canvas_set_font(canvas, FontSecondary);
            canvas_draw_str(canvas, x, 22, "+");
            x += 6;
        }
        if(s->field == i + 1) canvas_draw_frame(canvas, x0 - 2, 12, x - x0 + 3, 13);
        x += 3;
    }

    // Ce que le curseur montre, et ce que font les touches
    canvas_set_font(canvas, FontBatteryPercent);
    if(s->field == POS_PRESET) {
        snprintf(buf, sizeof(buf), "Up/Down: formulas");
    } else if(s->field == POS_GRAMS) {
        snprintf(buf, sizeof(buf), "Up/Down: mass to convert");
    } else if(c->slot_z[s->field - 1] && c->slot_n[s->field - 1]) {
        snprintf(buf, sizeof(buf), "%s x%u  OK: element", chem_element(c->slot_z[s->field - 1])->name,
                 c->slot_n[s->field - 1]);
    } else {
        snprintf(buf, sizeof(buf), "OK: add an element");
    }
    canvas_draw_str(canvas, 2, 32, buf);

    float m = chem_molar_mass(c->slot_z, c->slot_n, MOLAR_SLOTS);
    canvas_set_font(canvas, FontPrimary);
    tools_fixed(a, sizeof(a), m, 3);
    snprintf(buf, sizeof(buf), "M = %s g/mol", a);
    canvas_draw_str(canvas, 2, 43, buf);

    // Composition en masse, chaque element une seule fois
    canvas_set_font(canvas, FontBatteryPercent);
    buf[0] = '\0';
    if(m > 0.0f) {
        for(uint8_t i = 0; i < MOLAR_SLOTS; i++) {
            if(!c->slot_z[i] || !c->slot_n[i]) continue;
            bool seen = false;
            for(uint8_t j = 0; j < i; j++) {
                if(c->slot_z[j] == c->slot_z[i] && c->slot_n[j]) seen = true;
            }
            if(seen) continue;
            float part = 0.0f;
            for(uint8_t j = 0; j < MOLAR_SLOTS; j++) {
                if(c->slot_z[j] == c->slot_z[i]) part += chem_element(c->slot_z[j])->mass * c->slot_n[j];
            }
            tools_fixed(a, sizeof(a), part / m * 100.0f, 1);
            size_t len = strlen(buf);
            snprintf(buf + len, sizeof(buf) - len, "%s%s %s%%", len ? "  " : "", chem_element(c->slot_z[i])->symbol, a);
        }
    }
    canvas_draw_str(canvas, 2, 51, buf);

    // Grammes -> moles
    canvas_set_font(canvas, FontSecondary);
    char g[16], mol[16];
    tools_fixed(g, sizeof(g), c->grams10 / 10.0f, 1);
    if(m > 0.0f) {
        fmt_sig(mol, sizeof(mol), c->grams10 / 10.0f / m, 4);
    } else {
        snprintf(mol, sizeof(mol), "-");
    }
    snprintf(buf, sizeof(buf), "%s g = %s mol", g, mol);
    canvas_draw_str(canvas, 4, 62, buf);
    if(s->field == POS_GRAMS) canvas_draw_frame(canvas, 1, 54, canvas_string_width(canvas, buf) + 6, 10);
}

static void input_molar(App* app, InputKey key, InputType type) {
    ChemState* s = &app->s.chem;
    ChemPrefs* c = &app->cfg.chem;
    if(s->view == 1) {
        if(key == InputKeyOk) {
            if(type != InputTypeShort) return;
            uint8_t i = (uint8_t)(s->field - 1);
            c->slot_z[i] = c->z;
            if(!c->slot_n[i]) c->slot_n[i] = 1;
            s->view = 0;
            prefs_touch(app);
        } else {
            c->z = table_move(c->z, key);
        }
        return;
    }
    uint8_t used = slots_used(c);
    uint8_t last_slot = used < MOLAR_SLOTS ? used + 1 : MOLAR_SLOTS;
    if(key == InputKeyLeft || key == InputKeyRight) {
        // Preset, les cases montrees, puis les grammes
        int32_t pos = s->field;
        if(pos == POS_GRAMS) pos = last_slot + 1;
        pos = wrap_add(pos, key == InputKeyRight ? 1 : -1, last_slot + 2);
        s->field = (uint8_t)(pos == last_slot + 1 ? POS_GRAMS : pos);
        return;
    }
    if(key == InputKeyOk) {
        if(type == InputTypeShort && s->field >= 1 && s->field <= MOLAR_SLOTS) {
            uint8_t zz = c->slot_z[s->field - 1];
            if(zz) c->z = zz;
            s->view = 1;
        }
        return;
    }
    int32_t d = key == InputKeyUp ? 1 : key == InputKeyDown ? -1 : 0;
    if(!d) return;
    if(s->field == POS_PRESET) {
        load_preset(c, (uint8_t)wrap_add(c->preset, -d, COUNT_OF(presets)));
    } else if(s->field == POS_GRAMS) {
        c->grams10 = (uint16_t)clamp_add(c->grams10, d * (type == InputTypeRepeat ? 10 : 1), 1, 9999);
    } else {
        uint8_t i = (uint8_t)(s->field - 1);
        if(!c->slot_z[i]) {
            s->view = 1; // case vide : on choisit d'abord l'element
            return;
        }
        c->slot_n[i] = (uint8_t)clamp_add(c->slot_n[i], d * (type == InputTypeRepeat ? 5 : 1), 0, 99);
        if(!c->slot_n[i]) {
            // Case videe : les suivantes se decalent
            for(uint8_t j = i; j + 1 < MOLAR_SLOTS; j++) {
                c->slot_z[j] = c->slot_z[j + 1];
                c->slot_n[j] = c->slot_n[j + 1];
            }
            c->slot_z[MOLAR_SLOTS - 1] = 0;
            c->slot_n[MOLAR_SLOTS - 1] = 0;
        }
    }
    prefs_touch(app);
}

/* =====================================================================
 * Constantes
 * ===================================================================== */

#define CONST_VISIBLE 3

static void draw_constants(Canvas* canvas, App* app) {
    ChemState* s = &app->s.chem;
    char buf[16];
    snprintf(buf, sizeof(buf), "%u/%u", s->field + 1, (unsigned)COUNT_OF(constants));
    tools_header(canvas, app, "CONSTANTS", buf);
    for(uint8_t i = 0; i < CONST_VISIBLE && s->top + i < COUNT_OF(constants); i++) {
        const Constant* k = &constants[s->top + i];
        int32_t y = 11 + i * 17;
        bool sel = s->top + i == s->field;
        hh_fg(canvas, app);
        if(sel) {
            canvas_draw_rbox(canvas, 0, y, 123, 17, 2);
            hh_bg(canvas, app);
        }
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 3, y + 8, k->name);
        canvas_set_font(canvas, FontBatteryPercent);
        canvas_draw_str(canvas, 3, y + 15, k->value);
    }
    hh_fg(canvas, app);
    int32_t track = HH_H - 12;
    int32_t size = track * CONST_VISIBLE / (int32_t)COUNT_OF(constants);
    int32_t offset = (track - size) * s->top / ((int32_t)COUNT_OF(constants) - CONST_VISIBLE);
    canvas_draw_line(canvas, 126, 11, 126, HH_H - 1);
    canvas_draw_box(canvas, 125, 11 + offset, 3, size);
}

static void input_constants(App* app, InputKey key, InputType type) {
    ChemState* s = &app->s.chem;
    UNUSED(type);
    int32_t n = COUNT_OF(constants);
    if(key == InputKeyDown || key == InputKeyRight) s->field = (uint8_t)wrap_add(s->field, 1, n);
    if(key == InputKeyUp || key == InputKeyLeft) s->field = (uint8_t)wrap_add(s->field, -1, n);
    if(s->field < s->top) s->top = s->field;
    if(s->field >= s->top + CONST_VISIBLE) s->top = (uint8_t)(s->field - CONST_VISIBLE + 1);
}

/* =====================================================================
 * Unites
 * ===================================================================== */

static void draw_units(Canvas* canvas, App* app) {
    ChemState* s = &app->s.chem;
    ChemPrefs* c = &app->cfg.chem;
    const UnitCategory* cat = &categories[c->unit_cat];
    char buf[40], a[20], b[12];
    tools_header(canvas, app, "UNITS", "");
    tools_field(canvas, app, 0, 11, HH_W, "Quantity", cat->name, s->field == 0);
    tools_field(canvas, app, 0, 20, 50, "", cat->units[c->unit_from].name, s->field == 1);
    tools_fixed(a, sizeof(a), c->unit_value10 / 10.0f, 1);
    tools_field(canvas, app, 51, 20, 44, "", a, s->field == 2);
    snprintf(b, sizeof(b), "x10^%d", c->unit_exp);
    tools_field(canvas, app, 96, 20, 32, "", b, s->field == 3);

    float v = c->unit_value10 / 10.0f * powf(10.0f, (float)c->unit_exp);
    float si = unit_to_si(c->unit_cat, c->unit_from, v);
    canvas_set_font(canvas, FontBatteryPercent);
    uint8_t k = 0;
    for(uint8_t u = 0; u < cat->count; u++) {
        if(u == c->unit_from) continue;
        fmt_sig(a, sizeof(a), unit_from_si(c->unit_cat, u, si), 5);
        snprintf(buf, sizeof(buf), "%s %s", a, cat->units[u].name);
        canvas_draw_str(canvas, 2 + (k % 2) * 64, 37 + (k / 2) * 7, buf);
        k++;
    }
    if(c->unit_cat == CAT_TEMPERATURE && si < 0.0f) canvas_draw_str(canvas, 2, 51, "Below absolute zero!");
}

static void input_units(App* app, InputKey key, InputType type) {
    ChemState* s = &app->s.chem;
    ChemPrefs* c = &app->cfg.chem;
    if(key == InputKeyUp) s->field = (uint8_t)((s->field + 3) % 4);
    if(key == InputKeyDown || key == InputKeyOk) s->field = (uint8_t)((s->field + 1) % 4);
    int32_t d = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!d) return;
    if(s->field == 0) {
        c->unit_cat = (uint8_t)wrap_add(c->unit_cat, d, COUNT_OF(categories));
        c->unit_from = 0;
    }
    if(s->field == 1) c->unit_from = (uint8_t)wrap_add(c->unit_from, d, categories[c->unit_cat].count);
    if(s->field == 2) c->unit_value10 = (int16_t)clamp_add(c->unit_value10, d * (type == InputTypeRepeat ? 10 : 1), -9999, 9999);
    if(s->field == 3) c->unit_exp = (int8_t)clamp_add(c->unit_exp, d, -12, 12);
    prefs_touch(app);
}

/* =====================================================================
 * Module
 * ===================================================================== */

void mendeleev_enter(App* app) {
    UNUSED(app);
}

void mendeleev_tick(App* app) {
    UNUSED(app);
}

void mendeleev_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    switch(app->mode) {
    case ModeElements:
        if(app->s.chem.view == 1) {
            draw_sheet(canvas, app);
        } else {
            draw_table(canvas, app);
        }
        break;
    case ModeMolar:
        draw_molar(canvas, app);
        break;
    case ModeConstants:
        draw_constants(canvas, app);
        break;
    default:
        draw_units(canvas, app);
        break;
    }
}

void mendeleev_input(App* app, InputKey key, InputType type) {
    if(type == InputTypeRelease || type == InputTypePress) return;
    switch(app->mode) {
    case ModeElements:
        input_table(app, key, type);
        break;
    case ModeMolar:
        input_molar(app, key, type);
        break;
    case ModeConstants:
        input_constants(app, key, type);
        break;
    default:
        input_units(app, key, type);
        break;
    }
}
