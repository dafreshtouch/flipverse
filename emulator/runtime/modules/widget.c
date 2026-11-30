/*
 * Flipverse - emulator/runtime/modules/widget.c
 *
 * Widget: a screen made of elements (strings, multi-line strings, text boxes, a scrolling
 * text, icons, frames and up to three buttons).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <gui/elements.h>
#include <gui/modules/widget.h>

#include "../runtime.h"

typedef enum {
    ElementString,
    ElementStringMultiline,
    ElementTextBox,
    ElementTextScroll,
    ElementButton,
    ElementIcon,
    ElementFrame,
} ElementType;

struct WidgetElement {
    ElementType type;
    uint8_t x, y, width, height, radius;
    Align horizontal, vertical;
    Font font;
    FuriString* text;
    bool strip_to_dots;
    const Icon* icon;
    GuiButtonType button;
    ButtonCallback callback;
    void* context;
    size_t scroll;
    size_t lines;
};

typedef struct {
    WidgetElement* elements[32];
    size_t count;
} WidgetModel;

struct Widget {
    View* view;
};

static void draw_scroll(Canvas* canvas, WidgetElement* e) {
    canvas_set_font(canvas, FontSecondary);
    // Retour a la ligne a la largeur de l'element
    FuriString* wrapped = furi_string_alloc();
    FuriString* line = furi_string_alloc();
    size_t lines = 0;
    for(const char* s = furi_string_get_cstr(e->text);; s++) {
        if(*s == '\n' || !*s) {
            furi_string_cat(wrapped, line);
            furi_string_cat_str(wrapped, "\n");
            furi_string_reset(line);
            lines++;
            if(!*s) break;
            continue;
        }
        furi_string_push_back(line, *s);
        if(canvas_string_width(canvas, furi_string_get_cstr(line)) > (uint16_t)(e->width - 4)) {
            furi_string_left(line, furi_string_size(line) - 1);
            furi_string_cat(wrapped, line);
            furi_string_cat_str(wrapped, "\n");
            furi_string_set_str(line, (char[]){*s, '\0'});
            lines++;
        }
    }
    e->lines = lines;
    size_t visible = e->height / 10;
    if(visible == 0) visible = 1;
    const char* text = furi_string_get_cstr(wrapped);
    for(size_t i = 0; i < e->scroll && text; i++) {
        text = strchr(text, '\n');
        if(text) text++;
    }
    int32_t y = e->y + 8;
    for(size_t i = 0; i < visible && text && *text; i++) {
        const char* end = strchr(text, '\n');
        size_t n = end ? (size_t)(end - text) : strlen(text);
        char buf[96];
        snprintf(buf, sizeof(buf), "%.*s", (int)n, text);
        canvas_draw_str(canvas, e->x, y, buf);
        y += 10;
        text = end ? end + 1 : NULL;
    }
    if(lines > visible) elements_scrollbar_pos(canvas, e->x + e->width, e->y, e->height, e->scroll, lines - visible + 1);
    furi_string_free(line);
    furi_string_free(wrapped);
}

static void widget_draw(Canvas* canvas, void* _model) {
    WidgetModel* model = _model;
    canvas_clear(canvas);
    for(size_t i = 0; i < model->count; i++) {
        WidgetElement* e = model->elements[i];
        canvas_set_color(canvas, ColorBlack);
        switch(e->type) {
        case ElementString:
            canvas_set_font(canvas, e->font);
            canvas_draw_str_aligned(canvas, e->x, e->y, e->horizontal, e->vertical, furi_string_get_cstr(e->text));
            break;
        case ElementStringMultiline:
            canvas_set_font(canvas, e->font);
            elements_multiline_text_aligned(canvas, e->x, e->y, e->horizontal, e->vertical, furi_string_get_cstr(e->text));
            break;
        case ElementTextBox:
            elements_text_box(canvas, e->x, e->y, e->width, e->height, e->horizontal, e->vertical, furi_string_get_cstr(e->text), e->strip_to_dots);
            break;
        case ElementTextScroll:
            draw_scroll(canvas, e);
            break;
        case ElementButton:
            canvas_set_font(canvas, FontSecondary);
            if(e->button == GuiButtonTypeLeft) elements_button_left(canvas, furi_string_get_cstr(e->text));
            else if(e->button == GuiButtonTypeRight) elements_button_right(canvas, furi_string_get_cstr(e->text));
            else elements_button_center(canvas, furi_string_get_cstr(e->text));
            break;
        case ElementIcon:
            canvas_draw_icon(canvas, e->x, e->y, e->icon);
            break;
        case ElementFrame:
            canvas_draw_rframe(canvas, e->x, e->y, e->width, e->height, e->radius);
            break;
        }
    }
}

static bool widget_input(InputEvent* event, void* context) {
    Widget* widget = context;
    WidgetElement* target = NULL;
    bool consumed = false;
    with_view_model(widget->view, WidgetModel * model, {
        for(size_t i = 0; i < model->count; i++) {
            WidgetElement* e = model->elements[i];
            if(e->type == ElementButton && e->callback &&
               ((e->button == GuiButtonTypeLeft && event->key == InputKeyLeft) ||
                (e->button == GuiButtonTypeCenter && event->key == InputKeyOk) ||
                (e->button == GuiButtonTypeRight && event->key == InputKeyRight))) {
                target = e;
            }
            if(e->type == ElementTextScroll && (event->type == InputTypeShort || event->type == InputTypeRepeat)) {
                size_t visible = e->height / 10 ? e->height / 10 : 1;
                if(event->key == InputKeyUp && e->scroll > 0) {
                    e->scroll--;
                    consumed = true;
                } else if(event->key == InputKeyDown && e->lines > visible && e->scroll < e->lines - visible) {
                    e->scroll++;
                    consumed = true;
                }
            }
        }
    }, true);
    if(target) {
        target->callback(target->button, event->type, target->context);
        consumed = true;
    }
    return consumed;
}

Widget* widget_alloc(void) {
    Widget* widget = calloc(1, sizeof(Widget));
    widget->view = view_alloc();
    view_set_context(widget->view, widget);
    view_allocate_model(widget->view, ViewModelTypeLocking, sizeof(WidgetModel));
    view_set_draw_callback(widget->view, widget_draw);
    view_set_input_callback(widget->view, widget_input);
    return widget;
}

void widget_reset(Widget* widget) {
    with_view_model(widget->view, WidgetModel * model, {
        for(size_t i = 0; i < model->count; i++) {
            if(model->elements[i]->text) furi_string_free(model->elements[i]->text);
            free(model->elements[i]);
        }
        model->count = 0;
    }, true);
}

void widget_free(Widget* widget) {
    widget_reset(widget);
    view_free(widget->view);
    free(widget);
}

View* widget_get_view(Widget* widget) {
    return widget->view;
}

static WidgetElement* widget_add(Widget* widget, ElementType type, const char* text) {
    WidgetElement* e = calloc(1, sizeof(WidgetElement));
    e->type = type;
    if(text) e->text = furi_string_alloc_set_str(text);
    with_view_model(widget->view, WidgetModel * model, {
        if(model->count < COUNT_OF(model->elements)) model->elements[model->count++] = e;
        else furi_crash("widget: too many elements");
    }, true);
    return e;
}

void widget_add_string_multiline_element(Widget* widget, uint8_t x, uint8_t y, Align horizontal, Align vertical, Font font, const char* text) {
    WidgetElement* e = widget_add(widget, ElementStringMultiline, text);
    e->x = x, e->y = y, e->horizontal = horizontal, e->vertical = vertical, e->font = font;
}

void widget_add_string_element(Widget* widget, uint8_t x, uint8_t y, Align horizontal, Align vertical, Font font, const char* text) {
    WidgetElement* e = widget_add(widget, ElementString, text);
    e->x = x, e->y = y, e->horizontal = horizontal, e->vertical = vertical, e->font = font;
}

void widget_add_text_box_element(Widget* widget, uint8_t x, uint8_t y, uint8_t width, uint8_t height, Align horizontal, Align vertical, const char* text, bool strip_to_dots) {
    WidgetElement* e = widget_add(widget, ElementTextBox, text);
    e->x = x, e->y = y, e->width = width, e->height = height;
    e->horizontal = horizontal, e->vertical = vertical, e->strip_to_dots = strip_to_dots;
}

void widget_add_text_scroll_element(Widget* widget, uint8_t x, uint8_t y, uint8_t width, uint8_t height, const char* text) {
    WidgetElement* e = widget_add(widget, ElementTextScroll, text);
    e->x = x, e->y = y, e->width = width, e->height = height;
}

void widget_add_button_element(Widget* widget, GuiButtonType button_type, const char* text, ButtonCallback callback, void* context) {
    WidgetElement* e = widget_add(widget, ElementButton, text);
    e->button = button_type, e->callback = callback, e->context = context;
}

void widget_add_icon_element(Widget* widget, uint8_t x, uint8_t y, const Icon* icon) {
    WidgetElement* e = widget_add(widget, ElementIcon, NULL);
    e->x = x, e->y = y, e->icon = icon;
}

void widget_add_frame_element(Widget* widget, uint8_t x, uint8_t y, uint8_t width, uint8_t height, uint8_t radius) {
    WidgetElement* e = widget_add(widget, ElementFrame, NULL);
    e->x = x, e->y = y, e->width = width, e->height = height, e->radius = radius;
}
