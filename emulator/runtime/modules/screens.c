/*
 * Flipverse - emulator/runtime/modules/screens.c
 *
 * Popup, DialogEx, TextBox, Loading and EmptyScreen, drawn like the firmware's modules.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <string.h>

#include <gui/elements.h>
#include <gui/modules/dialog_ex.h>
#include <gui/modules/empty_screen.h>
#include <gui/modules/loading.h>
#include <gui/modules/popup.h>
#include <gui/modules/text_box.h>

#include "../runtime.h"

typedef struct {
    const char* text;
    uint8_t x;
    uint8_t y;
    Align horizontal;
    Align vertical;
} TextElement;

typedef struct {
    const Icon* icon;
    uint8_t x;
    uint8_t y;
} IconElement;

static void draw_text_element(Canvas* canvas, const TextElement* t, Font font) {
    if(!t->text) return;
    canvas_set_font(canvas, font);
    elements_multiline_text_aligned(canvas, t->x, t->y, t->horizontal, t->vertical, t->text);
}

/* ---------- Popup ---------- */

typedef struct {
    TextElement header;
    TextElement text;
    IconElement icon;
} PopupModel;

struct Popup {
    View* view;
    PopupCallback callback;
    void* context;
    FuriTimer* timer;
    uint32_t timeout_ms;
    bool timer_enabled;
};

static void popup_draw(Canvas* canvas, void* _model) {
    PopupModel* model = _model;
    canvas_clear(canvas);
    if(model->icon.icon) canvas_draw_icon(canvas, model->icon.x, model->icon.y, model->icon.icon);
    draw_text_element(canvas, &model->header, FontPrimary);
    draw_text_element(canvas, &model->text, FontSecondary);
}

static bool popup_input(InputEvent* event, void* context) {
    Popup* popup = context;
    if(event->type == InputTypeShort && popup->callback) {
        popup->callback(popup->context);
        return true;
    }
    return false;
}

static void popup_timer(void* context) {
    Popup* popup = context;
    if(popup->callback) popup->callback(popup->context);
}

static void popup_enter(void* context) {
    Popup* popup = context;
    if(popup->timer_enabled) furi_timer_start(popup->timer, furi_ms_to_ticks(popup->timeout_ms));
}

static void popup_exit(void* context) {
    Popup* popup = context;
    furi_timer_stop(popup->timer);
}

Popup* popup_alloc(void) {
    Popup* popup = calloc(1, sizeof(Popup));
    popup->view = view_alloc();
    popup->timer = furi_timer_alloc(popup_timer, FuriTimerTypeOnce, popup);
    popup->timeout_ms = 1000;
    view_set_context(popup->view, popup);
    view_allocate_model(popup->view, ViewModelTypeLocking, sizeof(PopupModel));
    view_set_draw_callback(popup->view, popup_draw);
    view_set_input_callback(popup->view, popup_input);
    view_set_enter_callback(popup->view, popup_enter);
    view_set_exit_callback(popup->view, popup_exit);
    return popup;
}

void popup_free(Popup* popup) {
    furi_timer_free(popup->timer);
    view_free(popup->view);
    free(popup);
}

View* popup_get_view(Popup* popup) {
    return popup->view;
}

void popup_set_callback(Popup* popup, PopupCallback callback) {
    popup->callback = callback;
}

void popup_set_context(Popup* popup, void* context) {
    popup->context = context;
}

void popup_set_header(Popup* popup, const char* text, uint8_t x, uint8_t y, Align horizontal, Align vertical) {
    with_view_model(popup->view, PopupModel * model, {
        model->header = ((TextElement){text, x, y, horizontal, vertical});
    }, true);
}

void popup_set_text(Popup* popup, const char* text, uint8_t x, uint8_t y, Align horizontal, Align vertical) {
    with_view_model(popup->view, PopupModel * model, {
        model->text = ((TextElement){text, x, y, horizontal, vertical});
    }, true);
}

void popup_set_icon(Popup* popup, uint8_t x, uint8_t y, const Icon* icon) {
    with_view_model(popup->view, PopupModel * model, { model->icon = ((IconElement){icon, x, y}); }, true);
}

void popup_set_timeout(Popup* popup, uint32_t timeout_in_ms) {
    popup->timeout_ms = timeout_in_ms;
}

void popup_enable_timeout(Popup* popup) {
    popup->timer_enabled = true;
}

void popup_disable_timeout(Popup* popup) {
    popup->timer_enabled = false;
}

void popup_reset(Popup* popup) {
    with_view_model(popup->view, PopupModel * model, { memset(model, 0, sizeof(PopupModel)); }, false);
    popup->callback = NULL;
    popup->context = NULL;
    popup->timer_enabled = false;
    popup->timeout_ms = 0;
}

/* ---------- DialogEx ---------- */

typedef struct {
    TextElement header;
    TextElement text;
    IconElement icon;
    const char* left_text;
    const char* center_text;
    const char* right_text;
} DialogExModel;

struct DialogEx {
    View* view;
    DialogExResultCallback callback;
    void* context;
    bool extended_events;
};

static void dialog_ex_draw(Canvas* canvas, void* _model) {
    DialogExModel* model = _model;
    canvas_clear(canvas);
    if(model->icon.icon) canvas_draw_icon(canvas, model->icon.x, model->icon.y, model->icon.icon);
    draw_text_element(canvas, &model->header, FontPrimary);
    draw_text_element(canvas, &model->text, FontSecondary);
    canvas_set_font(canvas, FontSecondary);
    if(model->left_text) elements_button_left(canvas, model->left_text);
    if(model->center_text) elements_button_center(canvas, model->center_text);
    if(model->right_text) elements_button_right(canvas, model->right_text);
}

static bool dialog_ex_input(InputEvent* event, void* context) {
    DialogEx* dialog = context;
    if(!dialog->callback) return false;
    const char *left = NULL, *center = NULL, *right = NULL;
    with_view_model(dialog->view, DialogExModel * model, {
        left = model->left_text;
        center = model->center_text;
        right = model->right_text;
    }, false);
    if(event->type == InputTypeShort) {
        if(event->key == InputKeyLeft && left) {
            dialog->callback(DialogExResultLeft, dialog->context);
            return true;
        }
        if(event->key == InputKeyOk && center) {
            dialog->callback(DialogExResultCenter, dialog->context);
            return true;
        }
        if(event->key == InputKeyRight && right) {
            dialog->callback(DialogExResultRight, dialog->context);
            return true;
        }
    }
    if(dialog->extended_events && event->key == InputKeyOk && center) {
        if(event->type == InputTypePress) {
            dialog->callback(DialogExPressCenter, dialog->context);
            return true;
        }
        if(event->type == InputTypeRelease) {
            dialog->callback(DialogExReleaseCenter, dialog->context);
            return true;
        }
    }
    return false;
}

DialogEx* dialog_ex_alloc(void) {
    DialogEx* dialog = calloc(1, sizeof(DialogEx));
    dialog->view = view_alloc();
    view_set_context(dialog->view, dialog);
    view_allocate_model(dialog->view, ViewModelTypeLocking, sizeof(DialogExModel));
    view_set_draw_callback(dialog->view, dialog_ex_draw);
    view_set_input_callback(dialog->view, dialog_ex_input);
    return dialog;
}

void dialog_ex_free(DialogEx* dialog) {
    view_free(dialog->view);
    free(dialog);
}

View* dialog_ex_get_view(DialogEx* dialog) {
    return dialog->view;
}

void dialog_ex_set_result_callback(DialogEx* dialog, DialogExResultCallback callback) {
    dialog->callback = callback;
}

void dialog_ex_set_context(DialogEx* dialog, void* context) {
    dialog->context = context;
}

void dialog_ex_set_header(DialogEx* dialog, const char* text, uint8_t x, uint8_t y, Align horizontal, Align vertical) {
    with_view_model(dialog->view, DialogExModel * model, {
        model->header = ((TextElement){text, x, y, horizontal, vertical});
    }, true);
}

void dialog_ex_set_text(DialogEx* dialog, const char* text, uint8_t x, uint8_t y, Align horizontal, Align vertical) {
    with_view_model(dialog->view, DialogExModel * model, {
        model->text = ((TextElement){text, x, y, horizontal, vertical});
    }, true);
}

void dialog_ex_set_icon(DialogEx* dialog, uint8_t x, uint8_t y, const Icon* icon) {
    with_view_model(dialog->view, DialogExModel * model, { model->icon = ((IconElement){icon, x, y}); }, true);
}

void dialog_ex_set_left_button_text(DialogEx* dialog, const char* text) {
    with_view_model(dialog->view, DialogExModel * model, { model->left_text = text; }, true);
}

void dialog_ex_set_center_button_text(DialogEx* dialog, const char* text) {
    with_view_model(dialog->view, DialogExModel * model, { model->center_text = text; }, true);
}

void dialog_ex_set_right_button_text(DialogEx* dialog, const char* text) {
    with_view_model(dialog->view, DialogExModel * model, { model->right_text = text; }, true);
}

void dialog_ex_reset(DialogEx* dialog) {
    with_view_model(dialog->view, DialogExModel * model, { memset(model, 0, sizeof(DialogExModel)); }, true);
    dialog->callback = NULL;
    dialog->context = NULL;
}

void dialog_ex_enable_extended_events(DialogEx* dialog) {
    dialog->extended_events = true;
}

void dialog_ex_disable_extended_events(DialogEx* dialog) {
    dialog->extended_events = false;
}

/* ---------- TextBox ---------- */

#define TEXT_BOX_LINES 5

typedef struct {
    const char* source;
    FuriString* wrapped;
    TextBoxFont font;
    TextBoxFocus focus;
    size_t scroll;
    size_t lines;
    bool formatted;
} TextBoxModel;

struct TextBox {
    View* view;
};

static void text_box_format(Canvas* canvas, TextBoxModel* model) {
    furi_string_reset(model->wrapped);
    model->lines = 0;
    if(!model->source) return;
    const size_t width = 116;
    FuriString* line = furi_string_alloc();
    for(const char* s = model->source;; s++) {
        if(*s == '\n' || *s == '\0') {
            furi_string_cat(model->wrapped, line);
            furi_string_reset(line);
            model->lines++;
            if(!*s) break;
            furi_string_push_back(model->wrapped, '\n');
            continue;
        }
        furi_string_push_back(line, *s);
        if(canvas_string_width(canvas, furi_string_get_cstr(line)) > width) {
            // Coupe au dernier espace de la ligne, sinon au caractere
            size_t space = furi_string_search_rchar(line, ' ', 0);
            FuriString* rest = furi_string_alloc();
            if(space != FURI_STRING_FAILURE && space > 0) {
                furi_string_set(rest, line);
                furi_string_right(rest, space + 1);
                furi_string_left(line, space);
            } else {
                furi_string_set_str(rest, (char[]){*s, '\0'});
                furi_string_left(line, furi_string_size(line) - 1);
            }
            furi_string_cat(model->wrapped, line);
            furi_string_push_back(model->wrapped, '\n');
            model->lines++;
            furi_string_set(line, rest);
            furi_string_free(rest);
        }
    }
    furi_string_free(line);
    size_t max_scroll = model->lines > TEXT_BOX_LINES ? model->lines - TEXT_BOX_LINES : 0;
    model->scroll = model->focus == TextBoxFocusEnd ? max_scroll : 0;
}

static void text_box_draw(Canvas* canvas, void* _model) {
    TextBoxModel* model = _model;
    canvas_clear(canvas);
    canvas_set_font(canvas, model->font == TextBoxFontHex ? FontKeyboard : FontSecondary);
    if(!model->formatted) {
        text_box_format(canvas, model);
        model->formatted = true;
    }
    elements_slightly_rounded_frame(canvas, 0, 0, 124, 64);
    const char* text = furi_string_get_cstr(model->wrapped);
    for(size_t i = 0; i < model->scroll && text; i++) {
        text = strchr(text, '\n');
        if(text) text++;
    }
    if(text) elements_multiline_text(canvas, 3, 11, text);
    size_t max_scroll = model->lines > TEXT_BOX_LINES ? model->lines - TEXT_BOX_LINES : 0;
    elements_scrollbar(canvas, model->scroll, max_scroll + 1);
}

static bool text_box_input(InputEvent* event, void* context) {
    TextBox* box = context;
    if(event->type != InputTypeShort && event->type != InputTypeRepeat) return false;
    if(event->key != InputKeyUp && event->key != InputKeyDown) return false;
    with_view_model(box->view, TextBoxModel * model, {
        size_t max_scroll = model->lines > TEXT_BOX_LINES ? model->lines - TEXT_BOX_LINES : 0;
        if(event->key == InputKeyUp && model->scroll > 0) model->scroll--;
        if(event->key == InputKeyDown && model->scroll < max_scroll) model->scroll++;
    }, true);
    return true;
}

TextBox* text_box_alloc(void) {
    TextBox* box = calloc(1, sizeof(TextBox));
    box->view = view_alloc();
    view_set_context(box->view, box);
    view_allocate_model(box->view, ViewModelTypeLocking, sizeof(TextBoxModel));
    view_set_draw_callback(box->view, text_box_draw);
    view_set_input_callback(box->view, text_box_input);
    with_view_model(box->view, TextBoxModel * model, { model->wrapped = furi_string_alloc(); }, false);
    return box;
}

void text_box_free(TextBox* box) {
    with_view_model(box->view, TextBoxModel * model, { furi_string_free(model->wrapped); }, false);
    view_free(box->view);
    free(box);
}

View* text_box_get_view(TextBox* box) {
    return box->view;
}

void text_box_reset(TextBox* box) {
    with_view_model(box->view, TextBoxModel * model, {
        model->source = NULL;
        furi_string_reset(model->wrapped);
        model->font = TextBoxFontText;
        model->focus = TextBoxFocusStart;
        model->scroll = 0;
        model->lines = 0;
        model->formatted = false;
    }, true);
}

void text_box_set_text(TextBox* box, const char* text) {
    with_view_model(box->view, TextBoxModel * model, {
        model->source = text;
        model->formatted = false;
    }, true);
}

void text_box_set_font(TextBox* box, TextBoxFont font) {
    with_view_model(box->view, TextBoxModel * model, {
        model->font = font;
        model->formatted = false;
    }, true);
}

void text_box_set_focus(TextBox* box, TextBoxFocus focus) {
    with_view_model(box->view, TextBoxModel * model, {
        model->focus = focus;
        model->formatted = false;
    }, true);
}

/* ---------- Loading ---------- */

typedef struct {
    uint32_t frame;
} LoadingModel;

struct Loading {
    View* view;
    FuriTimer* timer;
};

static void loading_draw(Canvas* canvas, void* _model) {
    LoadingModel* model = _model;
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_rbox(canvas, 38, 16, 52, 32, 4);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rframe(canvas, 38, 16, 52, 32, 4);
    // Sablier : le sable passe d'un cone a l'autre
    int32_t cx = 64, top = 21;
    canvas_draw_line(canvas, cx - 6, top, cx + 6, top);
    canvas_draw_line(canvas, cx - 6, top + 16, cx + 6, top + 16);
    canvas_draw_line(canvas, cx - 5, top + 1, cx, top + 8);
    canvas_draw_line(canvas, cx + 5, top + 1, cx, top + 8);
    canvas_draw_line(canvas, cx - 5, top + 15, cx, top + 8);
    canvas_draw_line(canvas, cx + 5, top + 15, cx, top + 8);
    uint32_t level = model->frame % 7;
    for(uint32_t i = 0; i < 6 - level; i++) canvas_draw_line(canvas, cx - (int32_t)(5 - i) + 1, top + 2 + (int32_t)i, cx + (int32_t)(5 - i) - 1, top + 2 + (int32_t)i);
    for(uint32_t i = 0; i < level; i++) canvas_draw_line(canvas, cx - (int32_t)i, top + 14 - (int32_t)i, cx + (int32_t)i, top + 14 - (int32_t)i);
}

static void loading_timer(void* context) {
    Loading* loading = context;
    with_view_model(loading->view, LoadingModel * model, { model->frame++; }, true);
}

static void loading_enter(void* context) {
    Loading* loading = context;
    furi_timer_start(loading->timer, 150);
}

static void loading_exit(void* context) {
    Loading* loading = context;
    furi_timer_stop(loading->timer);
}

static bool loading_input(InputEvent* event, void* context) {
    UNUSED(event);
    UNUSED(context);
    return true; // comme le firmware : on attend
}

Loading* loading_alloc(void) {
    Loading* loading = calloc(1, sizeof(Loading));
    loading->view = view_alloc();
    loading->timer = furi_timer_alloc(loading_timer, FuriTimerTypePeriodic, loading);
    view_set_context(loading->view, loading);
    view_allocate_model(loading->view, ViewModelTypeLocking, sizeof(LoadingModel));
    view_set_draw_callback(loading->view, loading_draw);
    view_set_input_callback(loading->view, loading_input);
    view_set_enter_callback(loading->view, loading_enter);
    view_set_exit_callback(loading->view, loading_exit);
    return loading;
}

void loading_free(Loading* loading) {
    furi_timer_free(loading->timer);
    view_free(loading->view);
    free(loading);
}

View* loading_get_view(Loading* loading) {
    return loading->view;
}

/* ---------- EmptyScreen ---------- */

struct EmptyScreen {
    View* view;
};

static void empty_draw(Canvas* canvas, void* model) {
    UNUSED(model);
    canvas_clear(canvas);
}

EmptyScreen* empty_screen_alloc(void) {
    EmptyScreen* screen = calloc(1, sizeof(EmptyScreen));
    screen->view = view_alloc();
    view_set_draw_callback(screen->view, empty_draw);
    return screen;
}

void empty_screen_free(EmptyScreen* screen) {
    view_free(screen->view);
    free(screen);
}

View* empty_screen_get_view(EmptyScreen* screen) {
    return screen->view;
}
