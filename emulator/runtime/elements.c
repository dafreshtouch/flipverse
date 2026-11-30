/*
 * Flipverse - emulator/runtime/elements.c
 *
 * The ready-made drawing elements of the Flipper GUI (gui/elements.h): buttons, scroll
 * bars, progress bars, frames, bubbles and multi-line text, laid out like the firmware's.
 * The small key glyphs of the buttons are drawn by the emulator itself.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <gui/elements.h>

#include "elements_i.h"
#include "icon_i.h"
#include "runtime.h"

/* ---------- Key glyphs ---------- */

static const uint8_t glyph_left[] = {0x08, 0x0C, 0x0E, 0x0F, 0x0E, 0x0C, 0x08};
static const uint8_t glyph_right[] = {0x01, 0x03, 0x07, 0x0F, 0x07, 0x03, 0x01};
static const uint8_t glyph_center[] = {0x1C, 0x22, 0x49, 0x5D, 0x49, 0x22, 0x1C};
static const uint8_t glyph_up[] = {0x08, 0x1C, 0x3E, 0x7F};
static const uint8_t glyph_down[] = {0x7F, 0x3E, 0x1C, 0x08};

static const uint8_t* const frames_left[] = {glyph_left};
static const uint8_t* const frames_right[] = {glyph_right};
static const uint8_t* const frames_center[] = {glyph_center};
static const uint8_t* const frames_up[] = {glyph_up};
static const uint8_t* const frames_down[] = {glyph_down};

const Icon emu_icon_button_left = {.width = 4, .height = 7, .frame_count = 1, .frames = frames_left};
const Icon emu_icon_button_right = {.width = 4, .height = 7, .frame_count = 1, .frames = frames_right};
const Icon emu_icon_button_center = {.width = 7, .height = 7, .frame_count = 1, .frames = frames_center};
const Icon emu_icon_button_up = {.width = 7, .height = 4, .frame_count = 1, .frames = frames_up};
const Icon emu_icon_button_down = {.width = 7, .height = 4, .frame_count = 1, .frames = frames_down};

/* ---------- Progress and scroll bars ---------- */

void elements_progress_bar(Canvas* canvas, int32_t x, int32_t y, size_t width, float progress) {
    if(progress < 0.0f) progress = 0.0f;
    if(progress > 1.0f) progress = 1.0f;
    const uint8_t height = 9;
    size_t fill = (size_t)roundf(progress * (float)(width - 2));
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, x + 1, y + 1, width - 2, height - 2);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rframe(canvas, x, y, width, height, 3);
    canvas_draw_box(canvas, x + 1, y + 1, fill, height - 2);
}

void elements_progress_bar_with_text(Canvas* canvas, int32_t x, int32_t y, size_t width, float progress, const char* text) {
    if(progress < 0.0f) progress = 0.0f;
    if(progress > 1.0f) progress = 1.0f;
    const uint8_t height = 11;
    size_t fill = (size_t)roundf(progress * (float)(width - 2));
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, x + 1, y + 1, width - 2, height - 2);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rframe(canvas, x, y, width, height, 3);
    canvas_draw_box(canvas, x + 1, y + 1, fill, height - 2);
    canvas_set_color(canvas, ColorXOR);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, x + (int32_t)width / 2, y + 2, AlignCenter, AlignTop, text);
    canvas_set_color(canvas, ColorBlack);
}

void elements_scrollbar_pos(Canvas* canvas, int32_t x, int32_t y, size_t height, size_t pos, size_t total) {
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, x - 3, y, 3, height);
    canvas_set_color(canvas, ColorBlack);
    for(size_t i = 0; i < height; i += 2) canvas_draw_dot(canvas, x - 2, y + (int32_t)i);
    if(total) {
        float block = (float)height / (float)total;
        canvas_draw_box(canvas, x - 3, y + (int32_t)(block * (float)pos), 3, MAX((size_t)block, 1u));
    }
}

void elements_scrollbar(Canvas* canvas, size_t pos, size_t total) {
    elements_scrollbar_pos(canvas, (int32_t)canvas_width(canvas), 0, canvas_height(canvas), pos, total);
}

/* ---------- Frames and boxes ---------- */

void elements_frame(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height) {
    int32_t w = (int32_t)width, h = (int32_t)height;
    canvas_draw_line(canvas, x + 2, y, x + w - 2, y);
    canvas_draw_line(canvas, x + 1, y + h - 1, x + w, y + h - 1);
    canvas_draw_line(canvas, x + 2, y + h, x + w - 1, y + h);
    canvas_draw_line(canvas, x, y + 2, x, y + h - 2);
    canvas_draw_line(canvas, x + w - 1, y + 1, x + w - 1, y + h - 2);
    canvas_draw_line(canvas, x + w, y + 2, x + w, y + h - 2);
    canvas_draw_dot(canvas, x + 1, y + 1);
}

void elements_slightly_rounded_box(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height) {
    canvas_draw_rbox(canvas, x, y, width, height, 1);
}

void elements_slightly_rounded_frame(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height) {
    canvas_draw_rframe(canvas, x, y, width, height, 1);
}

void elements_bold_rounded_frame(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height) {
    canvas_draw_rframe(canvas, x, y, width, height, 3);
    canvas_draw_rframe(canvas, x + 1, y + 1, width - 2, height - 2, 2);
}

void elements_bubble(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height) {
    canvas_draw_rframe(canvas, x + 4, y, width, height, 3);
    int32_t mid = y + (int32_t)height / 2;
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_line(canvas, x + 4, mid - 2, x + 4, mid + 2);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_line(canvas, x, mid, x + 4, mid - 3);
    canvas_draw_line(canvas, x, mid, x + 4, mid + 3);
}

/* ---------- Buttons ---------- */

typedef enum {
    ButtonLeft,
    ButtonCenter,
    ButtonRight,
} ButtonSide;

static void button(Canvas* canvas, const char* str, ButtonSide side) {
    const int32_t button_height = 12, vertical_offset = 3, icon_gap = 3;
    const Icon* icon = side == ButtonLeft ? &emu_icon_button_left :
                       side == ButtonRight ? &emu_icon_button_right :
                                             &emu_icon_button_center;
    const int32_t horizontal_offset = side == ButtonCenter ? 1 : 3;
    const int32_t string_width = canvas_string_width(canvas, str);
    const int32_t icon_width = icon->width + icon_gap;
    const int32_t icon_v = icon->height + vertical_offset;
    const int32_t width = string_width + horizontal_offset * 2 + icon_width;
    const int32_t y = (int32_t)canvas_height(canvas);
    int32_t x = 0;
    if(side == ButtonRight) x = (int32_t)canvas_width(canvas) - width;
    if(side == ButtonCenter) x = ((int32_t)canvas_width(canvas) - width) / 2;

    canvas_draw_box(canvas, x, y - button_height, width, button_height);
    if(side != ButtonLeft) {
        for(int32_t i = 0; i < 3; i++) canvas_draw_line(canvas, x - 1 - i, y, x - 1 - i, y - button_height + i);
    }
    if(side != ButtonRight) {
        for(int32_t i = 0; i < 3; i++) canvas_draw_line(canvas, x + width + i, y, x + width + i, y - button_height + i);
    }
    canvas_invert_color(canvas);
    if(side == ButtonRight) {
        canvas_draw_str(canvas, x + horizontal_offset, y - vertical_offset, str);
        canvas_draw_icon(canvas, x + horizontal_offset + string_width + icon_gap, y - icon_v, icon);
    } else {
        canvas_draw_icon(canvas, x + horizontal_offset, y - icon_v, icon);
        canvas_draw_str(canvas, x + horizontal_offset + icon_width, y - vertical_offset, str);
    }
    canvas_invert_color(canvas);
}

void elements_button_left(Canvas* canvas, const char* str) {
    button(canvas, str, ButtonLeft);
}

void elements_button_right(Canvas* canvas, const char* str) {
    button(canvas, str, ButtonRight);
}

void elements_button_center(Canvas* canvas, const char* str) {
    button(canvas, str, ButtonCenter);
}

static void button_vertical(Canvas* canvas, const char* str, bool up) {
    const Icon* icon = up ? &emu_icon_button_up : &emu_icon_button_down;
    const int32_t width = canvas_string_width(canvas, str) + icon->width + 5;
    const int32_t x = ((int32_t)canvas_width(canvas) - width) / 2;
    const int32_t y = up ? 0 : (int32_t)canvas_height(canvas) - 10;
    canvas_draw_rbox(canvas, x, y, width, 10, 2);
    canvas_invert_color(canvas);
    canvas_draw_icon(canvas, x + 2, y + 3, icon);
    canvas_draw_str(canvas, x + icon->width + 4, y + 8, str);
    canvas_invert_color(canvas);
}

void elements_button_up(Canvas* canvas, const char* str) {
    button_vertical(canvas, str, true);
}

void elements_button_down(Canvas* canvas, const char* str) {
    button_vertical(canvas, str, false);
}

/* ---------- Text ---------- */

/* How many characters of the line fit the width left by the alignment */
size_t emu_chars_to_fit(Canvas* canvas, Align horizontal, const char* text, int32_t x) {
    const char* end = strchr(text, '\n');
    size_t len = end ? (size_t)(end - text) : strlen(text);
    int32_t width = (int32_t)canvas_width(canvas);
    int32_t available = horizontal == AlignLeft ? width - x :
                        horizontal == AlignRight ? x :
                                                   2 * MIN(x, width - x);
    char buf[128];
    size_t fit = len;
    for(;;) {
        size_t n = MIN(fit, sizeof(buf) - 1);
        memcpy(buf, text, n);
        buf[n] = '\0';
        if(fit <= 1 || canvas_string_width(canvas, buf) <= available) break;
        fit--;
    }
    // Coupe sur un espace si possible
    if(fit < len) {
        size_t space = fit;
        while(space > 0 && text[space] != ' ') space--;
        if(space > 0) fit = space + 1;
    }
    return fit;
}

void elements_multiline_text_aligned(Canvas* canvas, int32_t x, int32_t y, Align horizontal, Align vertical, const char* text) {
    if(!text) return;
    int32_t font_height = (int32_t)canvas_current_font_height(canvas);
    int32_t lines = 0;
    for(const char* s = text; *s;) {
        size_t fit = emu_chars_to_fit(canvas, horizontal, s, x);
        lines++;
        s += fit ? fit : 1;
        if(*s == '\n') s++;
    }
    if(lines == 0) return;
    if(vertical == AlignBottom) y -= font_height * (lines - 1);
    else if(vertical == AlignCenter) y -= (font_height * (lines - 1)) / 2;
    char line[130];
    for(const char* s = text; *s;) {
        size_t fit = emu_chars_to_fit(canvas, horizontal, s, x);
        if(!fit) fit = 1;
        size_t n = MIN(fit, sizeof(line) - 2);
        memcpy(line, s, n);
        while(n > 0 && line[n - 1] == ' ') n--;
        line[n] = '\0';
        canvas_draw_str_aligned(canvas, x, y, horizontal, vertical, line);
        y += font_height;
        if(y > (int32_t)canvas_height(canvas) + font_height) break;
        s += fit;
        if(*s == '\n') s++;
    }
}

void elements_multiline_text(Canvas* canvas, int32_t x, int32_t y, const char* text) {
    if(!text) return;
    int32_t font_height = (int32_t)canvas_current_font_height(canvas);
    char line[130];
    const char* start = text;
    for(;;) {
        const char* end = strchr(start, '\n');
        size_t n = end ? (size_t)(end - start) : strlen(start);
        n = MIN(n, sizeof(line) - 1);
        memcpy(line, start, n);
        line[n] = '\0';
        canvas_draw_str(canvas, x, y, line);
        y += font_height;
        if(!end || y >= 64 + font_height) break;
        start = end + 1;
    }
}

void elements_multiline_text_framed(Canvas* canvas, int32_t x, int32_t y, const char* text) {
    int32_t font_height = (int32_t)canvas_current_font_height(canvas);
    int32_t lines = 1, width = 0;
    char line[130];
    const char* start = text;
    for(;;) {
        const char* end = strchr(start, '\n');
        size_t n = MIN(end ? (size_t)(end - start) : strlen(start), sizeof(line) - 1);
        memcpy(line, start, n);
        line[n] = '\0';
        width = MAX(width, (int32_t)canvas_string_width(canvas, line));
        if(!end) break;
        lines++;
        start = end + 1;
    }
    int32_t height = font_height * lines;
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, x, y - font_height, width + 3, height + 3);
    canvas_set_color(canvas, ColorBlack);
    elements_multiline_text(canvas, x + 1, y - 1, text);
    elements_frame(canvas, x, y - font_height, width + 3, height + 3);
}

void elements_bubble_str(Canvas* canvas, int32_t x, int32_t y, const char* text, Align horizontal, Align vertical) {
    int32_t font_height = (int32_t)canvas_current_font_height(canvas);
    int32_t lines = 1, width = 0;
    char line[130];
    const char* start = text;
    for(;;) {
        const char* end = strchr(start, '\n');
        size_t n = MIN(end ? (size_t)(end - start) : strlen(start), sizeof(line) - 1);
        memcpy(line, start, n);
        line[n] = '\0';
        width = MAX(width, (int32_t)canvas_string_width(canvas, line));
        if(!end) break;
        lines++;
        start = end + 1;
    }
    int32_t w = width + 6, h = font_height * lines + 3;
    int32_t bx = horizontal == AlignRight ? x - w : (horizontal == AlignCenter ? x - w / 2 : x);
    int32_t by = vertical == AlignBottom ? y - h : (vertical == AlignCenter ? y - h / 2 : y);
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, bx, by, w, h);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rframe(canvas, bx, by, w, h, 3);
    elements_multiline_text(canvas, bx + 3, by + font_height, text);
}

void elements_string_fit_width(Canvas* canvas, FuriString* string, size_t width) {
    size_t w = canvas_string_width(canvas, furi_string_get_cstr(string));
    if(w <= width) return;
    width -= canvas_string_width(canvas, "...");
    while(furi_string_size(string) > 0 && canvas_string_width(canvas, furi_string_get_cstr(string)) > width) {
        furi_string_left(string, furi_string_size(string) - 1);
    }
    furi_string_cat_str(string, "...");
}

void elements_scrollable_text_line(Canvas* canvas, int32_t x, int32_t y, size_t width, FuriString* string, size_t scroll, bool ellipsis) {
    FuriString* line = furi_string_alloc_set(string);
    size_t len = furi_string_size(line);
    if(canvas_string_width(canvas, furi_string_get_cstr(line)) > width && len > 0) {
        // Boucle de defilement : le texte, un espace, puis le debut a nouveau
        furi_string_cat_str(line, "   ");
        size_t total = furi_string_size(line);
        size_t offset = scroll % total;
        FuriString* rotated = furi_string_alloc_set(line);
        furi_string_right(rotated, offset);
        furi_string_cat(rotated, line);
        furi_string_set(line, rotated);
        furi_string_free(rotated);
        while(furi_string_size(line) > 0 && canvas_string_width(canvas, furi_string_get_cstr(line)) > width)
            furi_string_left(line, furi_string_size(line) - 1);
        if(ellipsis && scroll == 0) elements_string_fit_width(canvas, line, width);
    }
    canvas_draw_str(canvas, x, y, furi_string_get_cstr(line));
    furi_string_free(line);
}

/* Text box with the firmware's simple markup: \e# bold line, \ec centered, \er right */
void elements_text_box(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height, Align horizontal, Align vertical, const char* text, bool strip_to_dots) {
    typedef struct {
        char text[96];
        bool bold;
        Align align;
    } Line;
    Line* lines = calloc(24, sizeof(Line));
    size_t count = 0;
    const char* s = text;
    bool bold = false;
    Align align = horizontal;
    while(*s && count < 24) {
        if(s[0] == '\e' && s[1]) {
            if(s[1] == '#') bold = true;
            else if(s[1] == 'c') align = AlignCenter;
            else if(s[1] == 'r') align = AlignRight;
            else if(s[1] == 'l') align = AlignLeft;
            s += 2;
            continue;
        }
        canvas_set_font(canvas, bold ? FontPrimary : FontSecondary);
        size_t n = 0, last_space = 0;
        char buf[96];
        while(s[n] && s[n] != '\n' && s[n] != '\e' && n < sizeof(buf) - 1) {
            buf[n] = s[n];
            buf[n + 1] = '\0';
            if(canvas_string_width(canvas, buf) > width) break;
            if(s[n] == ' ') last_space = n;
            n++;
        }
        bool wrapped = s[n] && s[n] != '\n' && s[n] != '\e';
        if(wrapped && last_space) n = last_space + 1;
        if(n == 0 && *s && *s != '\n') n = 1;
        Line* l = &lines[count++];
        memcpy(l->text, s, MIN(n, sizeof(l->text) - 1));
        l->bold = bold;
        l->align = align;
        s += n;
        if(*s == '\n') {
            s++;
            bold = false;
            align = horizontal;
        }
    }
    int32_t line_height = 10;
    int32_t total = (int32_t)count * line_height;
    int32_t max_lines = (int32_t)height / line_height;
    if(strip_to_dots && (int32_t)count > max_lines && max_lines > 0) {
        count = (size_t)max_lines;
        size_t len = strlen(lines[count - 1].text);
        if(len > 3) memcpy(lines[count - 1].text + len - 3, "...", 4);
        total = (int32_t)count * line_height;
    }
    int32_t top = y;
    if(vertical == AlignCenter) top = y + ((int32_t)height - total) / 2;
    else if(vertical == AlignBottom) top = y + (int32_t)height - total;
    for(size_t i = 0; i < count; i++) {
        Line* l = &lines[i];
        canvas_set_font(canvas, l->bold ? FontPrimary : FontSecondary);
        int32_t lx = l->align == AlignCenter ? x + (int32_t)width / 2 : (l->align == AlignRight ? x + (int32_t)width : x);
        canvas_draw_str_aligned(canvas, lx, top + (int32_t)i * line_height + 8, l->align, AlignBottom, l->text);
    }
    canvas_set_font(canvas, FontSecondary);
    free(lines);
}
