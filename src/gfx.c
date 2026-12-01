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
  "\71\12\64\261SQ\246\235\24\0:\7j\261\31q\4;\10\63\257\263\221*\1<\7k\261Mu\1"
  "=\10\34\263\31\31\215\0>\7k\261\311U\11\77\11s\261k\246\14\23\0@\11\64\261SQ\335H"
  "\1A\11\64\261SQ\216)\3B\12\64\261Yq\244(G\2C\11\64\261SQ\227I\1D\11\64"
  "\261Y\321\71\22\0E\11\64\261\31z\345<\2F\10\64\261\31z\345\32G\11\64\261SQ\247\231\6"
  "H\10\64\261\211rL\63I\7s\261Y\261\65J\10\64\261o\313\244\0K\12\64\261\211*I\231\312"
  "\0L\7\64\261\311\335#M\11\64\261\211\343\210f\0N\10\64\261\211k\251\63O\11\64\261S\321\231"
  "\24\0P\12\64\261YQ\216\224\63\0Q\12<\257S\321\134I\243\0R\11\64\261YQ\216\324\14S"
  "\12\64\261S\61eT&\5T\7s\261Y\261\13U\10\64\261\211\236I\1V\11\64\261\211\316$\25"
  "\0W\11\64\261\211\346\70b\0X\12\64\261\211\62I\25e\0Y\10s\261IVY\1Z\11\64\261"
  "\31\71\266G\0[\7s\261\31\261\71\134\11$\263\311(\243\214\2]\7s\261\231\315\21^\5S\271"
  "k_\6\14\261\31\1`\6R\271\211\1a\10$\261\33Q\251\2b\12\64\261\311yE\71\22\0c"
  "\6#\261\233Yd\10\64\261\257F\224ie\10$\261Sid\5f\11\64\261\255\312\231#\0g\11"
  ",\257\33\61\251\214\6h\10\64\261\311yE\63i\10s\261\313HV\3j\11{\257\315\260T\25\0"
  "k\11\64\261\311U\222\251\14l\7s\261\221]\3m\10$\261IiH\31n\7$\261Y\321\14o"
  "\10$\261SQ&\5p\11,\257YQ\216\224\1q\10,\257\33Q\246\35r\10$\261YQg\0"
  "s\10$\261\33\32\15\5t\11\64\261\313q\346\214\4u\7$\261\211f\32v\7c\261IV\5w"
  "\7$\261\211r\34x\10$\261\211I\252\30y\11,\257\211\62\225%\0z\10$\261\31\261\34\1{"
  "\10s\261MI\326\1|\5\261\261\71}\11s\261\311Q\305\24\1~\7\24\271K*\1\240\5\0\275"
  "\1\241\6\261\261I#\242\11\64\257\215#\65g\2\243\10,\261UqV\2\244\12-\261\311i\246\270"
  "r\0\245\11s\261I\252Z\61\1\246\6\251\261Q\2\247\10{\257\233\252\222\13\250\6K\273I\1\251"
  "\13=\257[Y\245\251\222N\13\252\6\33\267[I\253\7\35\263\213\262\1\254\6\24\263\31\71\255\5K"
  "\265\31\256\13=\257[y\244\71uZ\0\257\6\14\273\31\1\260\6[\267\353\2\261\13\65\261\315(\16"
  "\231Q\34\2\262\6b\265Q\6\263\6b\265\31i\264\6R\271S\0\265\10,\257\211\346H\31\266\10"
  "\64\261\33j\365\3\267\6R\265\31\1\270\6R\257S\0\271\7c\265K\62\15\272\6\33\267\353\2\273"
  "\10\35\263\211\245L\0\274\11<\257\311\315\250v\0\275\11<\257\311-\35\263\0\276\12<\257\221:\252"
  "\250v\0\277\11s\261\313\60\305T\1\300\11\64\261SQ\216)\3\301\11\64\261SQ\216)\3\302\11"
  "\64\261SQ\216)\3\303\11\64\261SQ\216)\3\304\12\64\261\211I\305\61e\0\305\11\64\261\223*"
  "\216)\3\306\11\64\261\33\251\32\252%\307\12<\257SQ\227IF\0\310\11\64\261\31z\345<\2\311"
  "\11\64\261\31z\345<\2\312\11\64\261\31z\345<\2\313\11\64\261\31z\345<\2\314\7s\261Y\261"
  "\65\315\7s\261Y\261\65\316\7s\261Y\261\65\317\7s\261Y\261\65\320\11\64\261\231iu\215\4\321"
  "\10\64\261Is\251\63\322\11\64\261S\321\231\24\0\323\11\64\261S\321\231\24\0\324\11\64\261S\321\231"
  "\24\0\325\11\64\261S\321\231\24\0\326\12\64\261\211IE\63)\0\327\10$\261\211I\252\30\330\11\64"
  "\261\33\351HG\2\331\10\64\261\211\236I\1\332\10\64\261\211\236I\1\333\10\64\261\211\236I\1\334\12"
  "\64\261\211\31E\63)\0\335\10s\261IVY\1\336\12\64\261\311+\216\224\63\0\337\11\64\261SQ"
  "\225V\2\340\12\64\261\313(\216\250T\1\341\11\64\261\255GT\252\0\342\11\64\261\255\322\210J\25\343"
  "\12\64\261K*\216\250T\1\344\11\64\261\253\341\210J\25\345\11\64\261\223rD\245\12\346\10$\261\33"
  "i\305\1\347\10k\257\233Y%\0\350\12\64\261\313(\252\64\262\2\351\11\64\261\255U\32Y\1\352\12"
  "\64\261\213)\252\64\262\2\353\12\64\261I\31\253\64\262\2\354\10s\261\311IV\3\355\7s\261+e"
  "\65\356\7s\261\253f\65\357\10s\261IYV\3\360\12\64\261\313\310\212\62)\0\361\11\64\261K*"
  "\255h\6\362\12\64\261\313(\252(\223\2\363\11\64\261\255U\224I\1\364\12\64\261\323XE\231\24\0"
  "\365\12\64\261K*\252(\223\2\366\12\64\261\253\241\212\62)\0\367\11,\261\323pd\250\0\370\11$"
  "\261\33i\244\221\0\371\11\64\261\313\250\64\323\0\372\7\64\261m\232i\373\10\64\261\323\60\232i\374\11"
  "\64\261\253Q\64\323\0\375\11<\257m\312T\226\0\376\12\64\257\311+\312\221\62\0\377\12<\257\253Q"
  "\224\251,\1\0\0\0\4\377\377\0";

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
