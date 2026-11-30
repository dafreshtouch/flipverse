/*
 * Flipverse - emulator/runtime/modules/menus.c
 *
 * Submenu and VariableItemList: lists of 16 px rows with a rounded selection box and a
 * scroll bar, four rows on screen (three under a submenu header), same keys as the
 * firmware (Up/Down wrap around, Left/Right change a value, Ok selects).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <string.h>

#include <gui/elements.h>
#include <gui/modules/submenu.h>
#include <gui/modules/variable_item_list.h>

#include "../runtime.h"

#define ITEM_HEIGHT 16
#define ITEM_WIDTH  123

/* Window logic shared by both lists */
static void list_up(size_t* position, size_t* window, size_t count, size_t on_screen) {
    if(!count) return;
    if(*position > 0) {
        (*position)--;
        if(*position == *window && *window > 0) (*window)--;
    } else {
        *position = count - 1;
        if(*position > on_screen - 1) *window = *position - (on_screen - 1);
    }
}

static void list_down(size_t* position, size_t* window, size_t count, size_t on_screen) {
    if(!count) return;
    if(*position < count - 1) {
        (*position)++;
        if(*position - *window > on_screen - 2 && count > on_screen && *window < count - on_screen) (*window)++;
    } else {
        *position = 0;
        *window = 0;
    }
}

static void list_set(size_t* position, size_t* window, size_t count, size_t on_screen, size_t index) {
    if(index >= count) index = count ? count - 1 : 0;
    *position = index;
    if(count <= on_screen) *window = 0;
    else if(index < *window) *window = index;
    else if(index >= *window + on_screen) *window = index - on_screen + 1;
    if(count > on_screen && *window > count - on_screen) *window = count - on_screen;
}

/* ---------- Submenu ---------- */

typedef struct {
    FuriString* label;
    uint32_t index;
    SubmenuItemCallback callback;
    void* context;
} SubmenuItem;

typedef struct {
    SubmenuItem* items;
    size_t count;
    size_t capacity;
    size_t position;
    size_t window;
    FuriString* header;
} SubmenuModel;

struct Submenu {
    View* view;
};

static void submenu_draw(Canvas* canvas, void* _model) {
    SubmenuModel* model = _model;
    canvas_clear(canvas);
    canvas_set_font(canvas, FontSecondary);
    bool header = model->header && !furi_string_empty(model->header);
    size_t on_screen = header ? 3 : 4;
    int32_t y_offset = header ? 16 : 0;
    for(size_t i = 0; i < model->count; i++) {
        if(i < model->window || i - model->window >= on_screen) continue;
        int32_t row = (int32_t)(i - model->window);
        if(i == model->position) {
            canvas_set_color(canvas, ColorBlack);
            elements_slightly_rounded_box(canvas, 0, y_offset + row * ITEM_HEIGHT + 1, ITEM_WIDTH, ITEM_HEIGHT - 2);
            canvas_set_color(canvas, ColorWhite);
        } else {
            canvas_set_color(canvas, ColorBlack);
        }
        FuriString* label = furi_string_alloc_set(model->items[i].label);
        elements_string_fit_width(canvas, label, ITEM_WIDTH - 20);
        canvas_draw_str(canvas, 6, y_offset + row * ITEM_HEIGHT + ITEM_HEIGHT - 4, furi_string_get_cstr(label));
        furi_string_free(label);
    }
    canvas_set_color(canvas, ColorBlack);
    if(header) {
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str(canvas, 4, 11, furi_string_get_cstr(model->header));
    }
    elements_scrollbar(canvas, model->position, model->count);
}

static bool submenu_input(InputEvent* event, void* context) {
    Submenu* submenu = context;
    if(event->type != InputTypeShort && event->type != InputTypeRepeat) return false;
    bool consumed = false;
    SubmenuItem selected = {0};
    bool call = false;
    with_view_model(
        submenu->view,
        SubmenuModel * model,
        {
            bool header = model->header && !furi_string_empty(model->header);
            size_t on_screen = header ? 3 : 4;
            if(event->key == InputKeyUp) {
                list_up(&model->position, &model->window, model->count, on_screen);
                consumed = true;
            } else if(event->key == InputKeyDown) {
                list_down(&model->position, &model->window, model->count, on_screen);
                consumed = true;
            } else if(event->key == InputKeyOk && event->type == InputTypeShort && model->count) {
                selected = model->items[model->position];
                call = true;
                consumed = true;
            }
        },
        true);
    if(call && selected.callback) selected.callback(selected.context, selected.index);
    return consumed;
}

Submenu* submenu_alloc(void) {
    Submenu* submenu = calloc(1, sizeof(Submenu));
    submenu->view = view_alloc();
    view_set_context(submenu->view, submenu);
    view_allocate_model(submenu->view, ViewModelTypeLocking, sizeof(SubmenuModel));
    view_set_draw_callback(submenu->view, submenu_draw);
    view_set_input_callback(submenu->view, submenu_input);
    with_view_model(submenu->view, SubmenuModel * model, { model->header = furi_string_alloc(); }, false);
    return submenu;
}

void submenu_free(Submenu* submenu) {
    submenu_reset(submenu);
    with_view_model(submenu->view, SubmenuModel * model, {
        furi_string_free(model->header);
        free(model->items);
    }, false);
    view_free(submenu->view);
    free(submenu);
}

View* submenu_get_view(Submenu* submenu) {
    return submenu->view;
}

void submenu_add_item(Submenu* submenu, const char* label, uint32_t index, SubmenuItemCallback callback, void* callback_context) {
    with_view_model(
        submenu->view,
        SubmenuModel * model,
        {
            if(model->count == model->capacity) {
                model->capacity = model->capacity ? model->capacity * 2 : 8;
                model->items = realloc(model->items, model->capacity * sizeof(SubmenuItem));
            }
            SubmenuItem* item = &model->items[model->count++];
            item->label = furi_string_alloc_set_str(label);
            item->index = index;
            item->callback = callback;
            item->context = callback_context;
        },
        true);
}

void submenu_change_item_label(Submenu* submenu, uint32_t index, const char* label) {
    with_view_model(
        submenu->view,
        SubmenuModel * model,
        {
            for(size_t i = 0; i < model->count; i++)
                if(model->items[i].index == index) furi_string_set_str(model->items[i].label, label);
        },
        true);
}

void submenu_reset(Submenu* submenu) {
    with_view_model(
        submenu->view,
        SubmenuModel * model,
        {
            for(size_t i = 0; i < model->count; i++) furi_string_free(model->items[i].label);
            model->count = 0;
            model->position = 0;
            model->window = 0;
            furi_string_reset(model->header);
        },
        true);
}

uint32_t submenu_get_selected_item(Submenu* submenu) {
    uint32_t index = 0;
    with_view_model(submenu->view, SubmenuModel * model, {
        if(model->count) index = model->items[model->position].index;
    }, false);
    return index;
}

void submenu_set_selected_item(Submenu* submenu, uint32_t index) {
    with_view_model(
        submenu->view,
        SubmenuModel * model,
        {
            bool header = !furi_string_empty(model->header);
            for(size_t i = 0; i < model->count; i++) {
                if(model->items[i].index == index) {
                    list_set(&model->position, &model->window, model->count, header ? 3 : 4, i);
                    break;
                }
            }
        },
        true);
}

void submenu_set_header(Submenu* submenu, const char* header) {
    with_view_model(submenu->view, SubmenuModel * model, {
        if(header) furi_string_set_str(model->header, header);
        else furi_string_reset(model->header);
    }, true);
}

/* ---------- VariableItemList ---------- */

struct VariableItem {
    FuriString* label;
    uint8_t current_value_index;
    FuriString* current_value_text;
    uint8_t values_count;
    VariableItemChangeCallback change_callback;
    void* context;
    bool locked;
    FuriString* locked_message;
};

typedef struct {
    VariableItem** items;
    size_t count;
    size_t capacity;
    size_t position;
    size_t window;
    FuriString* header;
    uint32_t locked_until;
    FuriString* locked_message;
} VariableItemListModel;

struct VariableItemList {
    View* view;
    VariableItemListEnterCallback callback;
    void* context;
};

static void vil_draw(Canvas* canvas, void* _model) {
    VariableItemListModel* model = _model;
    canvas_clear(canvas);
    bool header = !furi_string_empty(model->header);
    size_t on_screen = header ? 3 : 4;
    int32_t y_offset = header ? 16 : 0;
    for(size_t i = 0; i < model->count; i++) {
        if(i < model->window || i - model->window >= on_screen) continue;
        VariableItem* item = model->items[i];
        int32_t item_y = y_offset + (int32_t)(i - model->window) * ITEM_HEIGHT;
        int32_t text_y = item_y + ITEM_HEIGHT - 4;
        if(i == model->position) {
            canvas_set_color(canvas, ColorBlack);
            elements_slightly_rounded_box(canvas, 0, item_y + 1, ITEM_WIDTH, ITEM_HEIGHT - 2);
            canvas_set_color(canvas, ColorWhite);
        } else {
            canvas_set_color(canvas, ColorBlack);
        }
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 6, text_y, furi_string_get_cstr(item->label));
        if(item->values_count > 1 || !furi_string_empty(item->current_value_text)) {
            if(item->current_value_index > 0) canvas_draw_str(canvas, 73, text_y, "<");
            FuriString* value = furi_string_alloc_set(item->current_value_text);
            elements_string_fit_width(canvas, value, 40);
            canvas_draw_str_aligned(canvas, (115 + 73) / 2 + 1, text_y, AlignCenter, AlignBottom, furi_string_get_cstr(value));
            furi_string_free(value);
            if(item->current_value_index + 1 < item->values_count) canvas_draw_str(canvas, 115, text_y, ">");
        }
        if(item->locked) {
            canvas_draw_frame(canvas, 110, item_y + 4, 7, 6);
            canvas_draw_frame(canvas, 111, item_y + 2, 5, 4);
        }
    }
    canvas_set_color(canvas, ColorBlack);
    if(header) {
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str(canvas, 4, 11, furi_string_get_cstr(model->header));
    }
    elements_scrollbar(canvas, model->position, model->count);
    if(model->locked_until && (int32_t)(model->locked_until - furi_get_tick()) > 0) {
        canvas_set_font(canvas, FontSecondary);
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, 10, 14, 108, 36);
        canvas_set_color(canvas, ColorBlack);
        canvas_draw_rframe(canvas, 10, 14, 108, 36, 3);
        elements_multiline_text_aligned(canvas, 64, 32, AlignCenter, AlignCenter, furi_string_get_cstr(model->locked_message));
    }
}

static bool vil_input(InputEvent* event, void* context) {
    VariableItemList* list = context;
    if(event->type != InputTypeShort && event->type != InputTypeRepeat && event->type != InputTypeLong) return false;
    bool consumed = false;
    VariableItem* changed = NULL;
    bool enter = false;
    uint32_t enter_index = 0;
    with_view_model(
        list->view,
        VariableItemListModel * model,
        {
            size_t on_screen = furi_string_empty(model->header) ? 4 : 3;
            VariableItem* item = model->count ? model->items[model->position] : NULL;
            if(event->type == InputTypeLong) {
                // Appui long : rien de special ici
            } else if(event->key == InputKeyUp) {
                list_up(&model->position, &model->window, model->count, on_screen);
                consumed = true;
            } else if(event->key == InputKeyDown) {
                list_down(&model->position, &model->window, model->count, on_screen);
                consumed = true;
            } else if((event->key == InputKeyLeft || event->key == InputKeyRight) && item) {
                consumed = true;
                if(item->locked) {
                    furi_string_set(model->locked_message, item->locked_message);
                    model->locked_until = furi_get_tick() + 1500;
                } else if(event->key == InputKeyLeft && item->current_value_index > 0) {
                    item->current_value_index--;
                    changed = item;
                } else if(event->key == InputKeyRight && item->current_value_index + 1 < item->values_count) {
                    item->current_value_index++;
                    changed = item;
                }
            } else if(event->key == InputKeyOk && event->type == InputTypeShort && item) {
                consumed = true;
                if(item->locked) {
                    furi_string_set(model->locked_message, item->locked_message);
                    model->locked_until = furi_get_tick() + 1500;
                } else {
                    enter = true;
                    enter_index = (uint32_t)model->position;
                }
            }
        },
        true);
    if(changed && changed->change_callback) changed->change_callback(changed);
    if(changed) with_view_model(list->view, VariableItemListModel * model, { UNUSED(model); }, true);
    if(enter && list->callback) list->callback(list->context, enter_index);
    return consumed;
}

VariableItemList* variable_item_list_alloc(void) {
    VariableItemList* list = calloc(1, sizeof(VariableItemList));
    list->view = view_alloc();
    view_set_context(list->view, list);
    view_allocate_model(list->view, ViewModelTypeLocking, sizeof(VariableItemListModel));
    view_set_draw_callback(list->view, vil_draw);
    view_set_input_callback(list->view, vil_input);
    with_view_model(list->view, VariableItemListModel * model, {
        model->header = furi_string_alloc();
        model->locked_message = furi_string_alloc();
    }, false);
    return list;
}

static void vil_clear(VariableItemListModel* model) {
    for(size_t i = 0; i < model->count; i++) {
        furi_string_free(model->items[i]->label);
        furi_string_free(model->items[i]->current_value_text);
        furi_string_free(model->items[i]->locked_message);
        free(model->items[i]);
    }
    model->count = 0;
    model->position = 0;
    model->window = 0;
}

void variable_item_list_free(VariableItemList* list) {
    with_view_model(list->view, VariableItemListModel * model, {
        vil_clear(model);
        free(model->items);
        furi_string_free(model->header);
        furi_string_free(model->locked_message);
    }, false);
    view_free(list->view);
    free(list);
}

void variable_item_list_reset(VariableItemList* list) {
    with_view_model(list->view, VariableItemListModel * model, {
        vil_clear(model);
        furi_string_reset(model->header);
    }, true);
}

View* variable_item_list_get_view(VariableItemList* list) {
    return list->view;
}

VariableItem* variable_item_list_add(VariableItemList* list, const char* label, uint8_t values_count, VariableItemChangeCallback change_callback, void* context) {
    VariableItem* item = calloc(1, sizeof(VariableItem));
    item->label = furi_string_alloc_set_str(label);
    item->current_value_text = furi_string_alloc();
    item->locked_message = furi_string_alloc();
    item->values_count = values_count;
    item->change_callback = change_callback;
    item->context = context;
    with_view_model(
        list->view,
        VariableItemListModel * model,
        {
            if(model->count == model->capacity) {
                model->capacity = model->capacity ? model->capacity * 2 : 8;
                model->items = realloc(model->items, model->capacity * sizeof(VariableItem*));
            }
            model->items[model->count++] = item;
        },
        true);
    return item;
}

VariableItem* variable_item_list_get(VariableItemList* list, uint8_t position) {
    VariableItem* item = NULL;
    with_view_model(list->view, VariableItemListModel * model, {
        if(position < model->count) item = model->items[position];
    }, false);
    return item;
}

void variable_item_list_set_enter_callback(VariableItemList* list, VariableItemListEnterCallback callback, void* context) {
    list->callback = callback;
    list->context = context;
}

void variable_item_list_set_selected_item(VariableItemList* list, uint8_t index) {
    with_view_model(list->view, VariableItemListModel * model, {
        list_set(&model->position, &model->window, model->count, furi_string_empty(model->header) ? 4 : 3, index);
    }, true);
}

uint8_t variable_item_list_get_selected_item_index(VariableItemList* list) {
    uint8_t index = 0;
    with_view_model(list->view, VariableItemListModel * model, { index = (uint8_t)model->position; }, false);
    return index;
}

void variable_item_list_set_header(VariableItemList* list, const char* header) {
    with_view_model(list->view, VariableItemListModel * model, {
        if(header) furi_string_set_str(model->header, header);
        else furi_string_reset(model->header);
    }, true);
}

void variable_item_set_current_value_index(VariableItem* item, uint8_t current_value_index) {
    item->current_value_index = current_value_index;
}

void variable_item_set_values_count(VariableItem* item, uint8_t values_count) {
    item->values_count = values_count;
}

void variable_item_set_current_value_text(VariableItem* item, const char* current_value_text) {
    furi_string_set_str(item->current_value_text, current_value_text);
}

void variable_item_set_locked(VariableItem* item, bool locked, const char* locked_message) {
    item->locked = locked;
    if(locked_message) furi_string_set_str(item->locked_message, locked_message);
}

uint8_t variable_item_get_current_value_index(VariableItem* item) {
    return item->current_value_index;
}

void* variable_item_get_context(VariableItem* item) {
    return item->context;
}
