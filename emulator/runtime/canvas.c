/*
 * Flipverse - emulator/runtime/canvas.c
 *
 * The Flipper Zero canvas on top of u8g2, set up like the firmware: 128 x 64 full buffer,
 * transparent fonts, the same five fonts, the same alignment rules, bitmaps drawn opaque
 * unless canvas_set_bitmap_mode(canvas, true). Coordinates are relative to the frame of the
 * view port being drawn (below the status bar for the Window layer).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <string.h>

#include <gui/icon_animation.h>

#include "icon_i.h"
#include "runtime.h"
#include "u8g2.h"

struct Canvas {
    u8g2_t fb;
    uint8_t buffer[128 * 64 / 8];
    int32_t offset_x;
    int32_t offset_y;
    size_t width;
    size_t height;
};

static const u8x8_display_info_t display_info = {
    .chip_enable_level = 0,
    .chip_disable_level = 1,
    .tile_width = 16,
    .tile_height = 8,
    .default_x_offset = 0,
    .flipmode_x_offset = 0,
    .pixel_width = 128,
    .pixel_height = 64,
};

static uint8_t display_cb(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr) {
    (void)arg_int;
    (void)arg_ptr;
    if(msg == U8X8_MSG_DISPLAY_SETUP_MEMORY) u8x8_d_helper_display_setup_memory(u8x8, &display_info);
    return 1;
}

Canvas* emu_canvas_alloc(void) {
    Canvas* canvas = calloc(1, sizeof(Canvas));
    u8g2_t* fb = &canvas->fb;
    u8x8_Setup(u8g2_GetU8x8(fb), display_cb, u8x8_cad_empty, u8x8_byte_empty, u8x8_dummy_cb);
    u8g2_SetupBuffer(fb, canvas->buffer, 8, u8g2_ll_hvline_vertical_top_lsb, U8G2_R0);
    u8g2_SetFontMode(fb, 1);
    u8g2_SetFontDirection(fb, 0);
    emu_canvas_frame_set(canvas, 0, 0, 128, 64);
    emu_canvas_reset(canvas);
    return canvas;
}

/* Done by the GUI service before every frame */
void emu_canvas_reset(Canvas* canvas) {
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontSecondary);
    canvas_set_font_direction(canvas, CanvasDirectionLeftToRight);
    canvas_set_bitmap_mode(canvas, false);
}

void emu_canvas_frame_set(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height) {
    canvas->offset_x = x;
    canvas->offset_y = y;
    canvas->width = width;
    canvas->height = height;
}

void canvas_reset(Canvas* canvas) {
    emu_canvas_reset(canvas);
}

void canvas_commit(Canvas* canvas) {
    emu_gui_frame(canvas->buffer);
}

const uint8_t* emu_canvas_buffer(Canvas* canvas) {
    return canvas->buffer;
}

size_t canvas_width(const Canvas* canvas) {
    return canvas->width;
}

size_t canvas_height(const Canvas* canvas) {
    return canvas->height;
}

size_t canvas_current_font_height(const Canvas* canvas) {
    const u8g2_t* fb = &canvas->fb;
    int h = fb->font_info.ascent_A - fb->font_info.descent_g;
    return h > 0 ? (size_t)h : 8;
}

static const CanvasFontParameters font_params[FontTotalNumber] = {
    [FontPrimary] = {.leading_default = 12, .leading_min = 11, .height = 8, .descender = 2},
    [FontSecondary] = {.leading_default = 11, .leading_min = 9, .height = 7, .descender = 2},
    [FontKeyboard] = {.leading_default = 11, .leading_min = 9, .height = 7, .descender = 2},
    [FontBigNumbers] = {.leading_default = 18, .leading_min = 16, .height = 15, .descender = 0},
    [FontBatteryPercent] = {.leading_default = 11, .leading_min = 9, .height = 6, .descender = 0},
};

const CanvasFontParameters* canvas_get_font_params(const Canvas* canvas, Font font) {
    UNUSED(canvas);
    furi_check(font < FontTotalNumber);
    return &font_params[font];
}

void canvas_clear(Canvas* canvas) {
    u8g2_ClearBuffer(&canvas->fb);
}

void canvas_set_color(Canvas* canvas, Color color) {
    u8g2_SetDrawColor(&canvas->fb, color);
}

void canvas_set_font_direction(Canvas* canvas, CanvasDirection dir) {
    u8g2_SetFontDirection(&canvas->fb, dir);
}

void canvas_invert_color(Canvas* canvas) {
    canvas->fb.draw_color = !canvas->fb.draw_color;
}

void canvas_set_font(Canvas* canvas, Font font) {
    u8g2_SetFontMode(&canvas->fb, 1);
    switch(font) {
    case FontPrimary:
        u8g2_SetFont(&canvas->fb, u8g2_font_helvB08_tr);
        break;
    case FontSecondary:
        u8g2_SetFont(&canvas->fb, u8g2_font_haxrcorp4089_tr);
        break;
    case FontKeyboard:
        u8g2_SetFont(&canvas->fb, u8g2_font_profont11_mr);
        break;
    case FontBigNumbers:
        u8g2_SetFont(&canvas->fb, u8g2_font_profont22_tn);
        break;
    case FontBatteryPercent:
        u8g2_SetFont(&canvas->fb, u8g2_font_5x7_tf);
        break;
    default:
        furi_crash("canvas_set_font: invalid font");
    }
}

void canvas_set_custom_u8g2_font(Canvas* canvas, const uint8_t* font) {
    u8g2_SetFontMode(&canvas->fb, 1);
    u8g2_SetFont(&canvas->fb, font);
}

void canvas_set_bitmap_mode(Canvas* canvas, bool alpha) {
    u8g2_SetBitmapMode(&canvas->fb, alpha ? 1 : 0);
}

void canvas_draw_str(Canvas* canvas, int32_t x, int32_t y, const char* str) {
    if(!str) return;
    u8g2_DrawStr(&canvas->fb, x + canvas->offset_x, y + canvas->offset_y, str);
}

void canvas_draw_str_aligned(Canvas* canvas, int32_t x, int32_t y, Align horizontal, Align vertical, const char* str) {
    if(!str) return;
    x += canvas->offset_x;
    y += canvas->offset_y;
    switch(horizontal) {
    case AlignRight:
        x -= u8g2_GetStrWidth(&canvas->fb, str);
        break;
    case AlignCenter:
        x -= (u8g2_GetStrWidth(&canvas->fb, str) / 2);
        break;
    default:
        break;
    }
    switch(vertical) {
    case AlignTop:
        y += u8g2_GetAscent(&canvas->fb);
        break;
    case AlignCenter:
        y += (u8g2_GetAscent(&canvas->fb) / 2);
        break;
    default:
        break;
    }
    u8g2_DrawStr(&canvas->fb, x, y, str);
}

uint16_t canvas_string_width(Canvas* canvas, const char* str) {
    if(!str) return 0;
    return u8g2_GetStrWidth(&canvas->fb, str);
}

size_t canvas_glyph_width(Canvas* canvas, uint16_t symbol) {
    return u8g2_GetGlyphWidth(&canvas->fb, symbol);
}

void canvas_draw_glyph(Canvas* canvas, int32_t x, int32_t y, uint16_t ch) {
    u8g2_DrawGlyph(&canvas->fb, x + canvas->offset_x, y + canvas->offset_y, ch);
}

void canvas_draw_dot(Canvas* canvas, int32_t x, int32_t y) {
    u8g2_DrawPixel(&canvas->fb, x + canvas->offset_x, y + canvas->offset_y);
}

void canvas_draw_box(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height) {
    u8g2_DrawBox(&canvas->fb, x + canvas->offset_x, y + canvas->offset_y, width, height);
}

void canvas_draw_rbox(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height, size_t radius) {
    u8g2_DrawRBox(&canvas->fb, x + canvas->offset_x, y + canvas->offset_y, width, height, radius);
}

void canvas_draw_frame(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height) {
    u8g2_DrawFrame(&canvas->fb, x + canvas->offset_x, y + canvas->offset_y, width, height);
}

void canvas_draw_rframe(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height, size_t radius) {
    u8g2_DrawRFrame(&canvas->fb, x + canvas->offset_x, y + canvas->offset_y, width, height, radius);
}

void canvas_draw_line(Canvas* canvas, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    u8g2_DrawLine(
        &canvas->fb, x1 + canvas->offset_x, y1 + canvas->offset_y, x2 + canvas->offset_x, y2 + canvas->offset_y);
}

void canvas_draw_circle(Canvas* canvas, int32_t x, int32_t y, size_t radius) {
    u8g2_DrawCircle(&canvas->fb, x + canvas->offset_x, y + canvas->offset_y, radius, U8G2_DRAW_ALL);
}

void canvas_draw_disc(Canvas* canvas, int32_t x, int32_t y, size_t radius) {
    u8g2_DrawDisc(&canvas->fb, x + canvas->offset_x, y + canvas->offset_y, radius, U8G2_DRAW_ALL);
}

void canvas_draw_triangle(Canvas* canvas, int32_t x, int32_t y, size_t base, size_t height, CanvasDirection dir) {
    int32_t b = (int32_t)base / 2, h = (int32_t)height - 1;
    if(dir == CanvasDirectionBottomToTop) {
        canvas_draw_line(canvas, x - b, y, x + b, y);
        canvas_draw_line(canvas, x - b, y, x, y - h);
        canvas_draw_line(canvas, x, y - h, x + b, y);
    } else if(dir == CanvasDirectionTopToBottom) {
        canvas_draw_line(canvas, x - b, y, x + b, y);
        canvas_draw_line(canvas, x - b, y, x, y + h);
        canvas_draw_line(canvas, x, y + h, x + b, y);
    } else if(dir == CanvasDirectionRightToLeft) {
        canvas_draw_line(canvas, x, y - b, x, y + b);
        canvas_draw_line(canvas, x, y - b, x - h, y);
        canvas_draw_line(canvas, x - h, y, x, y + b);
    } else {
        canvas_draw_line(canvas, x, y - b, x, y + b);
        canvas_draw_line(canvas, x, y - b, x + h, y);
        canvas_draw_line(canvas, x + h, y, x, y + b);
    }
}

/* XBM bitmap (rows padded to bytes, bit 0 on the left), drawn like the firmware does */
static void draw_bitmap(Canvas* canvas, int32_t x, int32_t y, size_t w, size_t h, const uint8_t* bitmap, IconRotation rotation) {
    if(!bitmap) return;
    u8g2_t* fb = &canvas->fb;
    uint8_t color = fb->draw_color;
    bool opaque = fb->bitmap_transparency == 0;
    size_t row = (w + 7) / 8;
    x += canvas->offset_x;
    y += canvas->offset_y;
    for(size_t py = 0; py < h; py++) {
        for(size_t px = 0; px < w; px++) {
            bool on = (bitmap[py * row + px / 8] >> (px % 8)) & 1;
            if(!on && !opaque) continue;
            int32_t dx, dy;
            switch(rotation) {
            case IconRotation90:
                dx = (int32_t)(h - 1 - py);
                dy = (int32_t)px;
                break;
            case IconRotation180:
                dx = (int32_t)(w - 1 - px);
                dy = (int32_t)(h - 1 - py);
                break;
            case IconRotation270:
                dx = (int32_t)py;
                dy = (int32_t)(w - 1 - px);
                break;
            default:
                dx = (int32_t)px;
                dy = (int32_t)py;
                break;
            }
            int32_t sx = x + dx, sy = y + dy;
            if(sx < 0 || sy < 0 || sx >= 128 || sy >= 64) continue;
            fb->draw_color = on ? color : (color == 0 ? 1 : 0);
            u8g2_DrawPixel(fb, sx, sy);
        }
    }
    fb->draw_color = color;
}

void canvas_draw_xbm(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height, const uint8_t* bitmap) {
    draw_bitmap(canvas, x, y, width, height, bitmap, IconRotation0);
}

void canvas_draw_icon_ex(Canvas* canvas, int32_t x, int32_t y, const Icon* icon, IconRotation rotation) {
    if(!icon) {
        emu_draw_icon_placeholder(canvas, x, y, 10, 10);
        return;
    }
    if(icon->placeholder) {
        emu_draw_icon_placeholder(canvas, x, y, icon->width, icon->height);
        return;
    }
    draw_bitmap(canvas, x, y, icon->width, icon->height, icon->frames[0], rotation);
}

void canvas_draw_icon(Canvas* canvas, int32_t x, int32_t y, const Icon* icon) {
    canvas_draw_icon_ex(canvas, x, y, icon, IconRotation0);
}

void canvas_draw_icon_animation(Canvas* canvas, int32_t x, int32_t y, IconAnimation* animation) {
    const Icon* icon = emu_icon_animation_icon(animation);
    if(!icon) return;
    if(icon->placeholder) {
        emu_draw_icon_placeholder(canvas, x, y, icon->width, icon->height);
        return;
    }
    draw_bitmap(canvas, x, y, icon->width, icon->height, icon->frames[emu_icon_animation_frame(animation)], IconRotation0);
}

/* A firmware icon the app uses but the emulator does not ship: a dotted frame of its size */
void emu_draw_icon_placeholder(Canvas* canvas, int32_t x, int32_t y, int32_t width, int32_t height) {
    for(int32_t i = 0; i < width; i += 2) {
        canvas_draw_dot(canvas, x + i, y);
        canvas_draw_dot(canvas, x + i, y + height - 1);
    }
    for(int32_t j = 0; j < height; j += 2) {
        canvas_draw_dot(canvas, x, y + j);
        canvas_draw_dot(canvas, x + width - 1, y + j);
    }
    if(width >= 5 && height >= 5) {
        canvas_draw_line(canvas, x + 2, y + 2, x + width - 3, y + height - 3);
        canvas_draw_line(canvas, x + width - 3, y + 2, x + 2, y + height - 3);
    }
}
