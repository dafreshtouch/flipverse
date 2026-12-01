/*
 * Flipverse Deck : grand ecran pour les apps Flipverse du Flipper Zero.
 *
 * L'app Flipper envoie son ecran (128 x 64, 1 bit) par l'USART du port GPIO ; on l'affiche
 * agrandi x3 sur un ecran 3,5" (x2 sur un 2,8"), avec des couleurs facon ecran phosphore.
 * Les boutons du boitier repartent vers l'app comme les touches du Flipper.
 * Protocole : src/deck_proto.h (racine du depot), partage avec l'app.
 *
 * Bouton MODE (sur le cote) :
 *   appui court          couleurs suivantes (memorisees pour chaque app)
 *   MODE + Haut / Bas    luminosite
 *   MODE + Gauche/Droite style des pixels : plats, lignes de balayage, points LCD
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <Arduino.h>
#include <Preferences.h>

#include "board.h"
#include "deck_proto.h"

static LGFX lcd;
static LGFX_Sprite strip(&lcd); // une bande de 8 lignes du Flipper, agrandie
static HardwareSerial& link_uart = Serial1;
static Preferences prefs;

/* ---------- Couleurs ---------- */

struct Palette {
    const char* name;
    uint32_t lit; // pixel eteint du Flipper = fond eclaire
    uint32_t ink; // pixel allume du Flipper = encre
};

static const Palette PALETTES[] = {
    {"PHOSPHOR", 0x6CFF3C, 0x031203},
    {"AMBER", 0xFFB020, 0x160A00},
    {"FLIPPER", 0xFF8C1A, 0x1A0C00},
    {"ICE", 0x7FE3FF, 0x02121A},
    {"PAPER", 0xE6E0CC, 0x1C1A16},
    {"SYNTH", 0xFF5AD2, 0x12001C},
};
static const int PALETTE_COUNT = sizeof(PALETTES) / sizeof(PALETTES[0]);

// Couleurs par defaut selon l'app (titre de son menu principal)
struct AppDefault {
    const char* name;
    uint8_t palette;
};
static const AppDefault APP_DEFAULTS[] = {
    {"FLIPPYWOOD", 0},
    {"SKYWAVE", 1},
    {"SPACE SHUTTLE", 0},
    {"MARLIN", 3},
    {"AFTERGLOW", 5},
    {"CHRONOFLIP", 1},
    {"OHM SWEET OHM", 2},
    {"SEXTANT", 3},
    {"SQUAWK", 1},
    {"MENDELEEV", 4},
    {"LIFTOFF", 2},
    {"TOUCHDOWN", 1},
    {"SLINGSHOT", 5},
    {"THERMAL", 2},
    {"RICHTER", 4},
    {"BECQUEREL", 0},
    {"UPLINK", 3},
    {"SONDE HUNTER", 0},
};

enum Style { StyleFlat, StyleScanlines, StyleDots, StyleCount };
static const char* const STYLE_NAMES[] = {"FLAT PIXELS", "SCANLINES", "LCD DOTS"};
static const uint8_t BRIGHTNESS[] = {255, 190, 130, 80, 40};
static const int BRIGHTNESS_COUNT = sizeof(BRIGHTNESS);

static uint8_t cur_palette = 0;
static uint8_t cur_style = StyleScanlines;
static uint8_t cur_bright = 0;

static uint32_t mix(uint32_t a, uint32_t b, int t) { // t/256 de a, le reste de b
    uint32_t out = 0;
    for(int shift = 0; shift <= 16; shift += 8) {
        int ca = (a >> shift) & 0xFF, cb = (b >> shift) & 0xFF;
        out |= (uint32_t)((ca * t + cb * (256 - t)) >> 8) << shift;
    }
    return out;
}

static uint32_t col_lit() { return PALETTES[cur_palette].lit; }
static uint32_t col_ink() { return PALETTES[cur_palette].ink; }
static uint32_t col_dim() { return mix(col_lit(), 0x000000, 96); }

/* ---------- Mise en page ---------- */

static int S = 3; // un pixel du Flipper = S x S pixels
static int SW, SH, X0, Y0; // zone de l'ecran du Flipper
static int TS = 2; // taille du texte des bandeaux

static void layout() {
    int w = lcd.width(), h = lcd.height();
    S = min(w / DECK_FB_W, (h - 64) / DECK_FB_H);
    S = constrain(S, 1, 4);
    SW = DECK_FB_W * S;
    SH = DECK_FB_H * S;
    X0 = (w - SW) / 2;
    Y0 = (h - SH) / 2;
    TS = h >= 300 ? 2 : 1;
}

/* ---------- Rendu de l'image du Flipper ---------- */

static uint16_t pat_lit[16], pat_ink[16]; // un pixel agrandi, deja au format du tampon
static uint8_t fb[DECK_FB_SIZE]; // derniere image recue
static uint8_t shown[DECK_FB_SIZE]; // image a l'ecran
static bool redraw_all = true;

// Valeur brute d'une couleur dans le tampon du sprite (evite de deviner l'ordre des octets)
static uint16_t raw_color(uint32_t rgb) {
    strip.drawPixel(0, 0, rgb);
    return ((uint16_t*)strip.getBuffer())[0];
}

static void build_patterns() {
    uint32_t lit = col_lit(), ink = col_ink();
    for(int r = 0; r < S; r++) {
        for(int c = 0; c < S; c++) {
            uint32_t a = lit, b = ink;
            bool edge = S > 1 && (r == S - 1 || (cur_style == StyleDots && c == S - 1));
            if(cur_style == StyleScanlines && edge) a = mix(lit, ink, 150);
            if(cur_style == StyleDots && edge) {
                a = mix(lit, ink, 90);
                b = mix(lit, ink, 12);
            }
            pat_lit[r * S + c] = raw_color(a);
            pat_ink[r * S + c] = raw_color(b);
        }
    }
    redraw_all = true;
}

static void draw_page(int page) {
    uint16_t* buf = (uint16_t*)strip.getBuffer();
    const uint8_t* src = fb + page * DECK_FB_W;
    for(int x = 0; x < DECK_FB_W; x++) {
        uint8_t bits = src[x];
        for(int bit = 0; bit < 8; bit++) {
            const uint16_t* pat = ((bits >> bit) & 1) ? pat_ink : pat_lit;
            uint16_t* dst = buf + bit * S * SW + x * S;
            for(int r = 0; r < S; r++) {
                for(int c = 0; c < S; c++) dst[c] = pat[r * S + c];
                dst += SW;
            }
        }
    }
    strip.pushSprite(X0, Y0 + page * 8 * S);
}

static void render_frame() {
    for(int page = 0; page < DECK_FB_H / 8; page++) {
        int off = page * DECK_FB_W;
        if(!redraw_all && memcmp(fb + off, shown + off, DECK_FB_W) == 0) continue;
        draw_page(page);
        memcpy(shown + off, fb + off, DECK_FB_W);
    }
    redraw_all = false;
}

/* ---------- Ecrans du boitier (sans Flipper) ---------- */

// Coordonnees en pixels du Flipper, comme si on dessinait sur son ecran
static void fbox(int x, int y, int w, int h, uint32_t color) {
    lcd.fillRect(X0 + x * S, Y0 + y * S, w * S, h * S, color);
}

static void ftext(int x, int y, const char* str, int scale, uint32_t color) {
    lcd.setFont(&fonts::Font0);
    lcd.setTextSize(scale * S);
    lcd.setTextColor(color);
    lcd.setCursor(X0 + x * S, Y0 + y * S);
    lcd.print(str);
}

static void ftext_center(int y, const char* str, int scale, uint32_t color) {
    int w = strlen(str) * 6 * scale;
    ftext((DECK_FB_W - w) / 2, y, str, scale, color);
}

// La station spatiale, centree en (cx, cy)
static void draw_station(int cx, int cy, uint32_t color, uint32_t bg) {
    fbox(cx - 29, cy, 59, 1, color); // poutre
    static const int panel_x[] = {-29, -18, 9, 20};
    for(int i = 0; i < 4; i++) {
        int px = cx + panel_x[i];
        fbox(px, cy - 8, 9, 6, color); // panneaux solaires
        fbox(px, cy + 3, 9, 6, color);
        for(int k = 2; k < 9; k += 3) {
            fbox(px + k, cy - 8, 1, 6, bg);
            fbox(px + k, cy + 3, 1, 6, bg);
        }
    }
    fbox(cx - 7, cy - 2, 15, 5, color); // modules
    fbox(cx - 2, cy - 6, 5, 13, color);
    fbox(cx - 1, cy - 1, 3, 3, bg);
}

// Les animations ne redessinent que ce qui bouge : pas de scintillement
static void draw_idle_cursor(bool on) {
    fbox(4 + 19 * 6 + 1, 44, 5, 8, on ? col_lit() : col_ink());
}

static void draw_idle(bool cursor) {
    uint32_t lit = col_lit(), ink = col_ink();
    fbox(0, 0, DECK_FB_W, DECK_FB_H, ink);
    draw_station(64, 11, lit, ink);
    ftext_center(24, "FLIPVERSE", 2, lit);
    ftext(4, 44, "WAITING FOR FLIPPER", 1, lit);
    draw_idle_cursor(cursor);
    ftext_center(55, "Menu > Big screen: ON", 1, mix(lit, ink, 150));
}

static void draw_docking_title(int dots) {
    char title[12] = "DOCKING";
    for(int i = 0; i < dots; i++) strcat(title, ".");
    fbox(0, 0, DECK_FB_W, 21, col_ink());
    ftext(4, 4, title, 2, col_lit());
}

static void draw_docking(int dots) {
    uint32_t lit = col_lit(), ink = col_ink();
    fbox(0, 0, DECK_FB_W, DECK_FB_H, ink);
    draw_docking_title(dots);
    draw_station(64, 31, lit, ink);
    // La Terre en bas de l'ecran
    lcd.setClipRect(X0, Y0, SW, SH);
    for(int r = 0; r < 3 * S; r += S) {
        lcd.drawCircle(X0 + 64 * S, Y0 + 190 * S, 136 * S - r, lit);
    }
    lcd.clearClipRect();
}

/* ---------- Bandeaux autour de l'ecran ---------- */

enum LinkState { LinkIdle, LinkDocking, LinkLive };
static LinkState state = LinkIdle;
static char app_name[DECK_NAME_MAX + 1];
static char toast[48];
static uint32_t toast_until = 0;

static void draw_chrome() {
    int w = lcd.width();
    uint32_t lit = col_lit(), dim = col_dim();
    int ty = max(4, (Y0 - 8 * TS) / 2 - 2);

    lcd.fillRect(0, 0, w, Y0 - 6, 0x000000u);
    lcd.setFont(&fonts::Font0);
    lcd.setTextSize(TS);
    lcd.setTextColor(lit);
    lcd.setCursor(X0, ty);
    lcd.print("FLIPVERSE");
    // Les quatre traits du logo
    int sx = X0 + 10 * 6 * TS;
    for(int i = 0; i < 4; i++) {
        int x = sx + i * 4 * TS;
        for(int k = 0; k < 8 * TS; k++) lcd.drawFastHLine(x + (8 * TS - k) / 3, ty + k, TS + 1, 0xFF8C1Au);
    }

    const char* status = state == LinkLive ? app_name : (state == LinkDocking ? "DOCKING" : "NO LINK");
    int dot = 3 * TS;
    int sx2 = X0 + SW - lcd.textWidth(status) - dot * 2 - 4 * TS;
    lcd.setTextColor(state == LinkIdle ? dim : lit);
    lcd.setCursor(sx2, ty);
    lcd.print(status);
    int cx = X0 + SW - dot, cy = ty + 4 * TS - 1;
    if(state == LinkLive) {
        lcd.fillCircle(cx, cy, dot, lit);
    } else {
        lcd.drawCircle(cx, cy, dot, dim);
    }

    lcd.drawRoundRect(X0 - 5, Y0 - 5, SW + 10, SH + 10, 5, dim);
}

static void draw_footer() {
    int w = lcd.width(), h = lcd.height();
    int y = Y0 + SH + 6;
    lcd.fillRect(0, y, w, h - y, 0x000000u);
    const char* text = NULL;
    uint32_t color = col_dim();
    if(millis() < toast_until) {
        text = toast;
        color = col_lit();
    } else if(state == LinkIdle) {
        text = "MODE: colors   MODE+UP/DOWN: light   MODE+L/R: style";
    }
    if(!text) return;
    lcd.setFont(&fonts::Font0);
    lcd.setTextSize(1);
    lcd.setTextColor(color);
    int ty = y + (h - y - 8) / 2;
    lcd.setCursor((w - lcd.textWidth(text)) / 2, ty);
    lcd.print(text);
}

/* ---------- Reglages memorises ---------- */

static uint32_t name_hash(const char* s) {
    uint32_t h = 2166136261u;
    while(*s) h = (h ^ (uint8_t)*s++) * 16777619u;
    return h;
}

static void palette_key(char* key) { // une cle par app (15 caracteres au plus)
    snprintf(key, 12, "p%08lx", (unsigned long)name_hash(state == LinkIdle ? "" : app_name));
}

static void load_palette() {
    uint8_t def = state == LinkIdle ? 0 : 2;
    for(const AppDefault& d : APP_DEFAULTS) {
        if(state != LinkIdle && strcmp(d.name, app_name) == 0) def = d.palette;
    }
    char key[12];
    palette_key(key);
    cur_palette = prefs.getUChar(key, def) % PALETTE_COUNT;
    build_patterns();
}

static void show_toast(const char* fmt, const char* value) {
    snprintf(toast, sizeof(toast), fmt, value);
    toast_until = millis() + 1500;
    draw_footer();
}

/* ---------- Affichage global ---------- */

static bool need_chrome = true;
static bool need_screen = true; // ecran d'attente ou d'amarrage a redessiner
static bool need_anim = false; // seulement la partie animee
static uint32_t anim_at = 0;
static int anim_step = 0;

static void refresh() {
    if(need_chrome) {
        draw_chrome();
        draw_footer();
        need_chrome = false;
    }
    if(state == LinkLive) {
        render_frame();
    } else if(need_screen) {
        if(state == LinkIdle) draw_idle(anim_step & 1);
        if(state == LinkDocking) draw_docking(anim_step % 4);
        need_screen = false;
        need_anim = false;
    } else if(need_anim) {
        if(state == LinkIdle) draw_idle_cursor(anim_step & 1);
        if(state == LinkDocking) draw_docking_title(anim_step % 4);
        need_anim = false;
    }
}

static void set_state(LinkState s) {
    if(s == state) return;
    state = s;
    if(s != LinkLive) memset(shown, 0, sizeof(shown));
    load_palette();
    need_chrome = true;
    need_screen = true;
    redraw_all = true;
}

/* ---------- Liaison avec le Flipper ---------- */

static uint32_t rx_at = 0; // dernier paquet valide recu
static uint32_t docking_at = 0;
static uint32_t req_at = 0;
static bool have_frame = false;
static uint8_t last_seq = 0;

static void send_packet(uint8_t type, const uint8_t* data, uint16_t len) {
    uint8_t head[5] = {DECK_SYNC0, DECK_SYNC1, type, (uint8_t)(len & 0xFF), (uint8_t)(len >> 8)};
    uint8_t crc = deck_crc8(0, head + 2, 3);
    crc = deck_crc8(crc, data, len);
    link_uart.write(head, sizeof(head));
    if(len) link_uart.write(data, len);
    link_uart.write(crc);
}

static void request_full() {
    if(millis() - req_at < 150) return;
    req_at = millis();
    send_packet(DECK_PKT_REQ_FULL, NULL, 0);
}

static void send_input(uint8_t key, uint8_t type) {
    if(state == LinkIdle) return;
    uint8_t data[2] = {key, type};
    send_packet(DECK_PKT_INPUT, data, 2);
}

static bool apply_delta(const uint8_t* data, size_t len) {
    size_t pos = 0, i = 0;
    while(i < len) {
        uint8_t c = data[i++];
        size_t n = (c & 0x7F) + 1;
        if(c & 0x80) {
            pos += n;
        } else {
            if(i + n > len || pos + n > DECK_FB_SIZE) return false;
            memcpy(fb + pos, data + i, n);
            i += n;
            pos += n;
        }
        if(pos > DECK_FB_SIZE) return false;
    }
    return true;
}

static void on_packet(uint8_t type, const uint8_t* data, size_t len) {
    rx_at = millis();
    switch(type) {
    case DECK_PKT_HELLO: {
        // Aussi envoye de temps en temps pour dire que le lien vit
        char name[DECK_NAME_MAX + 1] = {0};
        if(len > 1) memcpy(name, data + 1, min(len - 1, (size_t)DECK_NAME_MAX));
        if(state == LinkIdle || strcmp(name, app_name) != 0) {
            strcpy(app_name, name);
            have_frame = false;
            if(state == LinkIdle) {
                docking_at = millis();
                set_state(LinkDocking);
            } else {
                load_palette();
                need_chrome = true;
            }
            request_full();
        }
        break;
    }
    case DECK_PKT_FULL:
        if(len != 1 + DECK_FB_SIZE) break;
        last_seq = data[0];
        memcpy(fb, data + 1, DECK_FB_SIZE);
        have_frame = true;
        if(state == LinkIdle) {
            // Le boitier a redemarre en cours de route : pas de salut, on affiche directement
            set_state(LinkLive);
        }
        break;
    case DECK_PKT_DELTA:
        if(len < 1) break;
        if(!have_frame || data[0] != (uint8_t)(last_seq + 1) || !apply_delta(data + 1, len - 1)) {
            have_frame = false;
            request_full();
            break;
        }
        last_seq = data[0];
        break;
    case DECK_PKT_BYE:
        set_state(LinkIdle);
        app_name[0] = 0;
        have_frame = false;
        break;
    default:
        break;
    }
}

enum { RxSync0, RxSync1, RxType, RxLen0, RxLen1, RxData, RxCrc };
static int rx_state = RxSync0;
static uint8_t rx_type;
static uint16_t rx_len, rx_pos;
static uint8_t rx_crc;
static uint8_t rx_buf[DECK_MAX_PAYLOAD];

static void parse(uint8_t b) {
    switch(rx_state) {
    case RxSync0:
        if(b == DECK_SYNC0) rx_state = RxSync1;
        break;
    case RxSync1:
        rx_state = b == DECK_SYNC1 ? RxType : (b == DECK_SYNC0 ? RxSync1 : RxSync0);
        break;
    case RxType:
        rx_type = b;
        rx_crc = deck_crc8(0, &b, 1);
        rx_state = RxLen0;
        break;
    case RxLen0:
        rx_len = b;
        rx_crc = deck_crc8(rx_crc, &b, 1);
        rx_state = RxLen1;
        break;
    case RxLen1:
        rx_len |= b << 8;
        rx_crc = deck_crc8(rx_crc, &b, 1);
        rx_pos = 0;
        if(rx_len > DECK_MAX_PAYLOAD) {
            rx_state = RxSync0;
            request_full();
        } else {
            rx_state = rx_len ? RxData : RxCrc;
        }
        break;
    case RxData:
        rx_buf[rx_pos++] = b;
        rx_crc = deck_crc8(rx_crc, &b, 1);
        if(rx_pos >= rx_len) rx_state = RxCrc;
        break;
    case RxCrc:
        if(b == rx_crc) {
            on_packet(rx_type, rx_buf, rx_len);
        } else if(rx_type == DECK_PKT_FULL || rx_type == DECK_PKT_DELTA) {
            have_frame = false; // image perdue : la suivante ne peut pas s'appliquer
            request_full();
        }
        rx_state = RxSync0;
        break;
    }
}

/* ---------- Boutons ---------- */

struct Button {
    uint8_t pin;
    int8_t key; // -1 : bouton MODE, garde par le boitier
    bool down;
    uint8_t count;
    uint32_t pressed_at;
    bool long_sent;
    uint32_t repeat_at;
    bool captured; // appuye avec MODE : reglage du boitier, pas envoye au Flipper
};

static Button buttons[] = {
    {PIN_BTN_UP, DECK_KEY_UP},
    {PIN_BTN_DOWN, DECK_KEY_DOWN},
    {PIN_BTN_RIGHT, DECK_KEY_RIGHT},
    {PIN_BTN_LEFT, DECK_KEY_LEFT},
    {PIN_BTN_OK, DECK_KEY_OK},
    {PIN_BTN_BACK, DECK_KEY_BACK},
    {PIN_BTN_MODE, -1},
};

static bool mode_down = false;
static bool mode_used = false;

// Memes temps que le Flipper : appui long a 300 ms, puis repetition toutes les 150 ms
#define LONG_MS   300
#define REPEAT_MS 150

static void deck_setting(int8_t key) {
    char key_name[12];
    switch(key) {
    case DECK_KEY_UP:
    case DECK_KEY_DOWN:
        if(key == DECK_KEY_UP && cur_bright > 0) cur_bright--;
        if(key == DECK_KEY_DOWN && cur_bright < BRIGHTNESS_COUNT - 1) cur_bright++;
        lcd.setBrightness(BRIGHTNESS[cur_bright]);
        prefs.putUChar("bright", cur_bright);
        {
            char pct[8];
            snprintf(pct, sizeof(pct), "%d%%", BRIGHTNESS[cur_bright] * 100 / 255);
            show_toast("BRIGHTNESS %s", pct);
        }
        break;
    case DECK_KEY_LEFT:
    case DECK_KEY_RIGHT:
        cur_style = (cur_style + (key == DECK_KEY_RIGHT ? 1 : StyleCount - 1)) % StyleCount;
        prefs.putUChar("style", cur_style);
        build_patterns();
        show_toast("STYLE: %s", STYLE_NAMES[cur_style]);
        break;
    case -1: // MODE seul : couleurs suivantes
        cur_palette = (cur_palette + 1) % PALETTE_COUNT;
        palette_key(key_name);
        prefs.putUChar(key_name, cur_palette);
        build_patterns();
        need_chrome = true;
        need_screen = true;
        show_toast("COLORS: %s", PALETTES[cur_palette].name);
        break;
    default:
        break;
    }
}

static void button_changed(Button& b, uint32_t now) {
    if(b.key < 0) {
        if(b.down) {
            mode_down = true;
            mode_used = false;
        } else {
            if(!mode_used) deck_setting(-1);
            mode_down = false;
        }
        return;
    }
    if(b.down) {
        b.captured = mode_down;
        if(b.captured) {
            mode_used = true;
            deck_setting(b.key);
            return;
        }
        b.pressed_at = now;
        b.long_sent = false;
        send_input(b.key, DECK_TYPE_PRESS);
    } else if(!b.captured) {
        if(!b.long_sent) send_input(b.key, DECK_TYPE_SHORT);
        send_input(b.key, DECK_TYPE_RELEASE);
    }
}

static void scan_buttons() {
    uint32_t now = millis();
    for(Button& b : buttons) {
        bool raw = digitalRead(b.pin) == LOW;
        if(raw == b.down) {
            b.count = 0;
        } else if(++b.count >= 3) { // 3 lectures identiques : anti-rebond de 15 ms
            b.down = raw;
            b.count = 0;
            button_changed(b, now);
        }
        if(b.down && b.key >= 0 && !b.captured) {
            if(!b.long_sent && now - b.pressed_at >= LONG_MS) {
                b.long_sent = true;
                b.repeat_at = now + REPEAT_MS;
                send_input(b.key, DECK_TYPE_LONG);
            } else if(b.long_sent && (int32_t)(now - b.repeat_at) >= 0) {
                b.repeat_at += REPEAT_MS;
                send_input(b.key, DECK_TYPE_REPEAT);
            }
        }
    }
}

/* ---------- Arduino ---------- */

void setup() {
    Serial.begin(115200);

    for(Button& b : buttons) pinMode(b.pin, INPUT_PULLUP);

    prefs.begin("deck", false);
    cur_style = prefs.getUChar("style", StyleScanlines) % StyleCount;
    cur_bright = prefs.getUChar("bright", 0) % BRIGHTNESS_COUNT;

    lcd.init();
    lcd.setRotation(DECK_ROTATION);
    lcd.setBrightness(BRIGHTNESS[cur_bright]);
    lcd.fillScreen(0x000000u);
    layout();

    strip.setColorDepth(16);
    strip.createSprite(SW, 8 * S);
    load_palette();

    link_uart.setRxBufferSize(4096);
    link_uart.begin(DECK_BAUD, SERIAL_8N1, PIN_LINK_RX, PIN_LINK_TX);

    Serial.printf("Flipverse Deck : ecran %dx%d, pixels x%d\n", lcd.width(), lcd.height(), S);
}

void loop() {
    static uint32_t hello_at = 0, scan_at = 0;
    uint32_t now = millis();

    // Tout ce qui est arrive du Flipper
    int budget = 4096;
    while(link_uart.available() && budget--) parse(link_uart.read());

    // Le boitier s'annonce en permanence : le Flipper ne parle qu'apres l'avoir entendu
    if(now - hello_at >= 500) {
        hello_at = now;
        uint8_t version = DECK_PROTO_VERSION;
        send_packet(DECK_PKT_DECK_HELLO, &version, 1);
    }

    if(now - scan_at >= 5) {
        scan_at = now;
        scan_buttons();
    }

    if(state != LinkIdle && now - rx_at > DECK_TIMEOUT_MS + 1000) {
        set_state(LinkIdle); // Flipper debranche, eteint ou app fermee sans prevenir
        app_name[0] = 0;
        have_frame = false;
    }

    // L'animation d'amarrage dure au moins 800 ms, pour le plaisir
    if(state == LinkDocking && have_frame && now - docking_at >= 800) set_state(LinkLive);

    if(state != LinkLive && now - anim_at >= (state == LinkDocking ? 200u : 500u)) {
        anim_at = now;
        anim_step++;
        need_anim = true;
    }

    if(toast_until && now >= toast_until) {
        toast_until = 0;
        draw_footer();
    }

    refresh();
}
