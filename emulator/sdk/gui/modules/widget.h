/*
 * Flipverse - emulator/sdk/gui/modules/widget.h
 *
 * Widget: a screen made of elements (strings, text boxes, icons, frames, buttons).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gui/view.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Widget Widget;
typedef struct WidgetElement WidgetElement;

typedef enum {
    GuiButtonTypeLeft,
    GuiButtonTypeCenter,
    GuiButtonTypeRight,
} GuiButtonType;

typedef void (*ButtonCallback)(GuiButtonType result, InputType type, void* context);

Widget* widget_alloc(void);
void widget_free(Widget* widget);
void widget_reset(Widget* widget);
View* widget_get_view(Widget* widget);
void widget_add_string_multiline_element(Widget* widget, uint8_t x, uint8_t y, Align horizontal, Align vertical, Font font, const char* text);
void widget_add_string_element(Widget* widget, uint8_t x, uint8_t y, Align horizontal, Align vertical, Font font, const char* text);
void widget_add_text_box_element(Widget* widget, uint8_t x, uint8_t y, uint8_t width, uint8_t height, Align horizontal, Align vertical, const char* text, bool strip_to_dots);
void widget_add_text_scroll_element(Widget* widget, uint8_t x, uint8_t y, uint8_t width, uint8_t height, const char* text);
void widget_add_button_element(Widget* widget, GuiButtonType button_type, const char* text, ButtonCallback callback, void* context);
void widget_add_icon_element(Widget* widget, uint8_t x, uint8_t y, const Icon* icon);
void widget_add_frame_element(Widget* widget, uint8_t x, uint8_t y, uint8_t width, uint8_t height, uint8_t radius);

#ifdef __cplusplus
}
#endif
