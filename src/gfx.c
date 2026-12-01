/*
 * Flipverse - src/gfx.c
 * Utilise par : toutes les apps (moteur commun)
 *
 * Helpers de dessin communs : theme clair / sombre, rectangles rognes a l'ecran,
 * gros texte et sprites, tables de sinus, tramage de Bayer, framebuffer 1 bit
 * pour les effets plein ecran et mini terminal texte (21 colonnes x 6 lignes).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

// Petite police 5x7 (X11 misc-fixed, domaine public ; donnees u8g2 de u8g2_font_5x7_tf,
// voir THIRD_PARTY_NOTICES.md). C'est la police FontBatteryPercent de Momentum et
// d'Unleashed, que le firmware officiel n'a pas : l'embarquer donne le meme rendu partout.
static const uint8_t hh_font_5x7[1612] =
  "\277\0\2\2\3\3\3\4\4\5\7\0\377\6\377\6\0\1\12\2\26\6/ \5\0\275\1!\6\261\261"
  "\31)\42\7[\267IV\0#\12-\261\253\206\252\206\252\0$\11-\261[\365Ni\1%\10\64\261"
  "\311\261w\0&\11,\261\213)V\61\5'\5\231\267\31(\7r\261S\315\0)\10r\261\211\251R"
  "\0*\7k\261I\325j+\12-\261\315(\16\231Q\4,\7[\257S%\0-\6\14\265\31\1."
  "\6R\261\31\1/\7$\263\217m\0\60\10s\261\253\134\25\0\61\7s\261K\262\65\62\11\64\261S"
  "\61\307r\4\63\12\64\261\31\71i$\223\2\64\12\64\261\215\252\32\61'\0\65\12\64\261\31z#\231"
  "\24\0\66\12\64\261SyE\231\24\0\67\12\64\261\31\71\346\230#\0\70\12\64\261S\61\251(\223\2"
  "\71\12\64\261SQ\246\235\24\0:\7j\261\31q\4;

void hh_font_small(Canvas* canvas) {
    canvas_set_custom_u8g2_font(canvas, hh_font_5x7);
}

/* ---------- Theme ---------- */

void hh_fg(Canvas* canvas, const App* app) {
    canvas_set_color(canvas, app->dark ? ColorWhite : ColorBlack);
}

void hh_bg(Canvas* canvas, const App* app) {
    canvas_set_color(canvas, app->dark ? ColorBlack : ColorWhite);
}

static int32_t clip_y0 = 0;
static int32_t clip_y1 = HH_H;

void hh_clip(int32_t y0, int32_t y1) {
    clip_y0 = y0 < 0 ? 0 : y0;
    clip_y1 = y1 > HH_H ? HH_H : y1;
}

void hh_clip_reset(void) {
    clip_y0 = 0;
    clip_y1 = HH_H;
}

void hh_box(Canvas* canvas, int32_t x, int32_t y, int32_t w, int32_t h) {
    if(y < clip_y0) {
        h -= clip_y0 - y;
        y = clip_y0;
    }
    if(y + h > clip_y1) h = clip_y1 - y;
    if(x < 0) {
        w += x;
        x = 0;
    }
    if(y < 0) {
        h += y;
        y = 0;
    }
    if(x + w > HH_W) w = HH_W - x;
    if(y + h > HH_H) h = HH_H - y;
    if(w <= 0 || h <= 0) return;
    canvas_draw_box(canvas, x, y, (size_t)w, (size_t)h);
}

/* ---------- Gros texte : police 5x7 agrandie ---------- */

// Une colonne par octet, bit 0 = pixel du haut
static const uint8_t big_font[26][5] = {
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, // A
    {0x7F, 0x49, 0x49, 0x49, 0x36}, // B
    {0x3E, 0x41, 0x41, 0x41, 0x22}, // C
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, // D
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // E
    {0x7F, 0x09, 0x09, 0x09, 0x01}, // F
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, // G
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // H
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // I
    {0x20, 0x40, 0x41, 0x3F, 0x01}, // J
    {0x7F, 0x08, 0x14, 0x22, 0x41}, // K
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // L
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, // M
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, // N
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, // O
    {0x7F, 0x09, 0x09, 0x09, 0x06}, // P
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, // Q
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // R
    {0x46, 0x49, 0x49, 0x49, 0x31}, // S
    {0x01, 0x01, 0x7F, 0x01, 0x01}, // T
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, // U
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // V
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, // W
    {0x63, 0x14, 0x08, 0x14, 0x63}, // X
    {0x07, 0x08, 0x70, 0x08, 0x07}, // Y
    {0x61, 0x51, 0x49, 0x45, 0x43}, // Z
};

static const uint8_t big_digits[10][5] = {
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 0
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // 1
    {0x42, 0x61, 0x51, 0x49, 0x46}, // 2
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // 3
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // 4
    {0x27, 0x45, 0x45, 0x45, 0x39}, // 5
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 6
    {0x01, 0x71, 0x09, 0x05, 0x03}, // 7
    {0x36, 0x49, 0x49, 0x49, 0x36}, // 8
    {0x06, 0x49, 0x49, 0x29, 0x1E}, // 9
};

static const uint8_t big_bang[5] = {0x00, 0x00, 0x5F, 0x00, 0x00}; // !
static const uint8_t big_colon[5] = {0x00, 0x36, 0x36, 0x00, 0x00}; // :

void hh_big_text(Canvas* canvas, int32_t x, int32_t y, const char* str, uint8_t scale) {
    for(; *str; str++, x += 6 * scale) {
        const uint8_t* glyph = NULL;
        if(*str >= 'A' && *str <= 'Z') {
            glyph = big_font[*str - 'A'];
        } else if(*str >= '0' && *str <= '9') {
            glyph = big_digits[*str - '0'];
        } else if(*str == '!') {
            glyph = big_bang;
        } else if(*str == ':') {
            glyph = big_colon;
        }
        if(!glyph) continue;
        for(uint8_t col = 0; col < 5; col++) {
            for(uint8_t row = 0; row < 7; row++) {
                if(glyph[col] & (1 << row)) {
                    hh_box(canvas, x + col * scale, y + row * scale, scale, scale);
                }
            }
        }
    }
}

void hh_big_center(Canvas* canvas, int32_t y, const char* str, uint8_t scale) {
    int32_t width = (int32_t)strlen(str) * 6 * scale - scale;
    hh_big_text(canvas, (HH_W - width) / 2, y, str, scale);
}

/* ---------- Sprite 1 bit, rogne a l'ecran ---------- */

void hh_sprite(Canvas* canvas, int32_t x, int32_t y, const uint16_t* rows, uint8_t w, uint8_t h) {
    for(uint8_t r = 0; r < h; r++) {
        int32_t py = y + r;
        if(py < 0 || py >= HH_H) continue;
        for(uint8_t c = 0; c < w; c++) {
            int32_t px = x + c;
            if(px < 0 || px >= HH_W) continue;
            if(rows[r] & (1 << (w - 1 - c))) canvas_draw_dot(canvas, px, py);
        }
    }
}

/* ---------- Trigonometrie entiere et tramage ---------- */

static const int8_t sin_table[256] = {
    0, 3, 6, 9, 12, 16, 19, 22, 25, 28, 31, 34, 37, 40, 43, 46,
    49, 51, 54, 57, 60, 63, 65, 68, 71, 73, 76, 78, 81, 83, 85, 88,
    90, 92, 94, 96, 98, 100, 102, 104, 106, 107, 109, 111, 112, 113, 115, 116,
    117, 118, 120, 121, 122, 122, 123, 124, 125, 125, 126, 126, 126, 127, 127, 127,
    127, 127, 127, 127, 126, 126, 126, 125, 125, 124, 123, 122, 122, 121, 120, 118,
    117, 116, 115, 113, 112, 111, 109, 107, 106, 104, 102, 100, 98, 96, 94, 92,
    90, 88, 85, 83, 81, 78, 76, 73, 71, 68, 65, 63, 60, 57, 54, 51,
    49, 46, 43, 40, 37, 34, 31, 28, 25, 22, 19, 16, 12, 9, 6, 3,
    0, -3, -6, -9, -12, -16, -19, -22, -25, -28, -31, -34, -37, -40, -43, -46,
    -49, -51, -54, -57, -60, -63, -65, -68, -71, -73, -76, -78, -81, -83, -85, -88,
    -90, -92, -94, -96, -98, -100, -102, -104, -106, -107, -109, -111, -112, -113, -115, -116,
    -117, -118, -120, -121, -122, -122, -123, -124, -125, -125, -126, -126, -126, -127, -127, -127,
    -127, -127, -127, -127, -126, -126, -126, -125, -125, -124, -123, -122, -122, -121, -120, -118,
    -117, -116, -115, -113, -112, -111, -109, -107, -106, -104, -102, -100, -98, -96, -94, -92,
    -90, -88, -85, -83, -81, -78, -76, -73, -71, -68, -65, -63, -60, -57, -54, -51,
    -49, -46, -43, -40, -37, -34, -31, -28, -25, -22, -19, -16, -12, -9, -6, -3,
};

int8_t hh_sin(uint8_t angle) {
    return sin_table[angle];
}

int8_t hh_cos(uint8_t angle) {
    return sin_table[(uint8_t)(angle + 64)];
}

// Matrice de Bayer 4 x 4 : donne l'illusion de niveaux de gris avec des pixels on / off
static const uint8_t bayer4[4][4] = {
    {0, 8, 2, 10},
    {12, 4, 14, 6},
    {3, 11, 1, 9},
    {15, 7, 13, 5},
};

uint8_t hh_bayer(int32_t x, int32_t y) {
    return bayer4[y & 3][x & 3] * 16 + 8;
}

/* ---------- Image 1 bit plein ecran ---------- */

void fb_clear(uint8_t fb[HH_H][HH_W / 8]) {
    memset(fb, 0, HH_H * HH_W / 8);
}

void fb_set(uint8_t fb[HH_H][HH_W / 8], int32_t x, int32_t y) {
    if(x < 0 || x >= HH_W || y < 0 || y >= HH_H) return;
    fb[y][x >> 3] |= (uint8_t)(1 << (x & 7));
}

void fb_draw(Canvas* canvas, const App* app, uint8_t fb[HH_H][HH_W / 8]) {
    hh_fg(canvas, app);
    canvas_set_bitmap_mode(canvas, true); // seuls les pixels allumes sont dessines
    canvas_draw_xbm(canvas, 0, 0, HH_W, HH_H, &fb[0][0]);
    canvas_set_bitmap_mode(canvas, false);
}

/* ---------- Mini terminal ---------- */

void term_clear(Term* term) {
    memset(term, 0, sizeof(Term));
}

void term_newline(Term* term) {
    if(term->row < TERM_ROWS - 1) {
        term->row++;
    } else {
        memmove(term->line[0], term->line[1], (TERM_ROWS - 1) * (TERM_COLS + 1));
        memset(term->line[TERM_ROWS - 1], 0, TERM_COLS + 1);
    }
    term->col = 0;
}

void term_putc(Term* term, char ch) {
    if(term->col >= TERM_COLS) return;
    term->line[term->row][term->col++] = ch;
    term->line[term->row][term->col] = '\0';
}

void term_puts(Term* term, const char* str) {
    while(*str) term_putc(term, *str++);
}

void term_setline(Term* term, const char* str) {
    term->col = 0;
    term->line[term->row][0] = '\0';
    term_puts(term, str);
}

void term_draw(Canvas* canvas, const Term* term, bool cursor) {
    canvas_set_font(canvas, FontKeyboard);
    for(uint8_t r = 0; r < TERM_ROWS; r++) {
        if(term->line[r][0]) canvas_draw_str(canvas, 1, 9 + r * 10, term->line[r]);
    }
    if(cursor && term->col < TERM_COLS) {
        canvas_draw_box(canvas, 1 + term->col * 6, 2 + term->row * 10, 5, 8);
    }
}
