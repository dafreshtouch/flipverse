/*
 * Flipverse - emulator/runtime/dialogs.c
 *
 * Dialogs service: dialog_message_show() puts a DialogEx in front of the app and waits
 * for a button, dialog_file_browser_show() lists the SD card and returns the chosen file.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include <dialogs/dialogs.h>
#include <gui/elements.h>
#include <gui/modules/dialog_ex.h>
#include <gui/view_holder.h>
#include <storage/storage.h>

#include "runtime.h"

struct DialogsApp {
    int unused;
};

static DialogsApp dialogs_instance;

void* emu_dialogs_record(void) {
    return &dialogs_instance;
}

/* ---------- Message box ---------- */

typedef struct {
    const char* text;
    uint8_t x, y;
    Align horizontal, vertical;
} DialogText;

struct DialogMessage {
    DialogText header;
    DialogText text;
    const Icon* icon;
    uint8_t icon_x, icon_y;
    const char* left;
    const char* center;
    const char* right;
};

DialogMessage* dialog_message_alloc(void) {
    return calloc(1, sizeof(DialogMessage));
}

void dialog_message_free(DialogMessage* message) {
    free(message);
}

void dialog_message_set_text(DialogMessage* message, const char* text, uint8_t x, uint8_t y, Align horizontal, Align vertical) {
    message->text = (DialogText){text, x, y, horizontal, vertical};
}

void dialog_message_set_header(DialogMessage* message, const char* text, uint8_t x, uint8_t y, Align horizontal, Align vertical) {
    message->header = (DialogText){text, x, y, horizontal, vertical};
}

void dialog_message_set_icon(DialogMessage* message, const Icon* icon, uint8_t x, uint8_t y) {
    message->icon = icon;
    message->icon_x = x;
    message->icon_y = y;
}

void dialog_message_set_buttons(DialogMessage* message, const char* left, const char* center, const char* right) {
    message->left = left;
    message->center = center;
    message->right = right;
}

static void dialog_result(DialogExResult result, void* context) {
    DialogMessageButton button = result == DialogExResultLeft  ? DialogMessageButtonLeft :
                                 result == DialogExResultRight ? DialogMessageButtonRight :
                                                                 DialogMessageButtonCenter;
    furi_message_queue_put(context, &button, 0);
}

static void dialog_back(void* context) {
    DialogMessageButton button = DialogMessageButtonBack;
    furi_message_queue_put(context, &button, 0);
}

DialogMessageButton dialog_message_show(DialogsApp* context, const DialogMessage* message) {
    UNUSED(context);
    FuriMessageQueue* queue = furi_message_queue_alloc(1, sizeof(DialogMessageButton));
    DialogEx* dialog = dialog_ex_alloc();
    dialog_ex_set_result_callback(dialog, dialog_result);
    dialog_ex_set_context(dialog, queue);
    if(message->header.text) dialog_ex_set_header(dialog, message->header.text, message->header.x, message->header.y, message->header.horizontal, message->header.vertical);
    if(message->text.text) dialog_ex_set_text(dialog, message->text.text, message->text.x, message->text.y, message->text.horizontal, message->text.vertical);
    if(message->icon) dialog_ex_set_icon(dialog, message->icon_x, message->icon_y, message->icon);
    dialog_ex_set_left_button_text(dialog, message->left);
    dialog_ex_set_center_button_text(dialog, message->center);
    dialog_ex_set_right_button_text(dialog, message->right);

    Gui* gui = furi_record_open(RECORD_GUI);
    ViewHolder* holder = view_holder_alloc();
    view_holder_attach_to_gui(holder, gui);
    view_holder_set_back_callback(holder, dialog_back, queue);
    view_holder_set_view(holder, dialog_ex_get_view(dialog));
    view_holder_start(holder);

    DialogMessageButton button = DialogMessageButtonBack;
    furi_message_queue_get(queue, &button, FuriWaitForever);

    view_holder_stop(holder);
    view_holder_set_view(holder, NULL);
    view_holder_free(holder);
    furi_record_close(RECORD_GUI);
    dialog_ex_free(dialog);
    furi_message_queue_free(queue);
    return button;
}

void dialog_message_show_storage_error(DialogsApp* context, const char* error_text) {
    DialogMessage* message = dialog_message_alloc();
    dialog_message_set_header(message, "SD card error", 64, 2, AlignCenter, AlignTop);
    dialog_message_set_text(message, error_text, 64, 32, AlignCenter, AlignCenter);
    dialog_message_set_buttons(message, "Back", NULL, NULL);
    dialog_message_show(context, message);
    dialog_message_free(message);
}

/* ---------- File browser ---------- */

#define BROWSER_ROWS     4
#define BROWSER_ROW_H    12
#define BROWSER_ENTRIES  128

typedef struct {
    char name[64];
    bool dir;
} BrowserEntry;

typedef struct {
    char dir[256];
    BrowserEntry* entries;
    size_t count;
    size_t position;
    size_t window;
    const DialogsFileBrowserOptions* options;
} BrowserModel;

typedef enum {
    BrowserEventPick,
    BrowserEventCancel,
} BrowserEvent;

static bool browser_keep(const BrowserModel* model, const char* name, bool dir) {
    const DialogsFileBrowserOptions* o = model->options;
    if(o && o->hide_dot_files && name[0] == '.') return false;
    if(dir) return true;
    if(!o || !o->extension || strcmp(o->extension, "*") == 0 || !o->extension[0]) return true;
    size_t n = strlen(name), e = strlen(o->extension);
    return n > e && strcmp(name + n - e, o->extension) == 0 && name[n - e - 1] == '.';
}

static int browser_compare(const void* a, const void* b) {
    const BrowserEntry *x = a, *y = b;
    if(x->dir != y->dir) return x->dir ? -1 : 1;
    return strcasecmp(x->name, y->name);
}

static void browser_load(BrowserModel* model) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* dir = storage_file_alloc(storage);
    model->count = 0;
    model->position = 0;
    model->window = 0;
    if(storage_dir_open(dir, model->dir)) {
        FileInfo info;
        char name[64];
        while(model->count < BROWSER_ENTRIES && storage_dir_read(dir, &info, name, sizeof(name))) {
            bool is_dir = file_info_is_dir(&info);
            if(!browser_keep(model, name, is_dir)) continue;
            BrowserEntry* entry = &model->entries[model->count++];
            snprintf(entry->name, sizeof(entry->name), "%s", name);
            entry->dir = is_dir;
        }
    }
    storage_dir_close(dir);
    storage_file_free(dir);
    furi_record_close(RECORD_STORAGE);
    qsort(model->entries, model->count, sizeof(BrowserEntry), browser_compare);
}

static void browser_draw(Canvas* canvas, void* _model) {
    BrowserModel* model = _model;
    canvas_clear(canvas);
    canvas_set_font(canvas, FontSecondary);
    const char* title = strrchr(model->dir, '/');
    title = title && title[1] ? title + 1 : model->dir;
    canvas_draw_box(canvas, 0, 0, 128, 11);
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_str(canvas, 3, 9, title);
    canvas_set_color(canvas, ColorBlack);
    if(model->count == 0) {
        canvas_draw_str_aligned(canvas, 64, 36, AlignCenter, AlignCenter, "Empty folder");
        return;
    }
    for(size_t i = model->window; i < model->count && i < model->window + BROWSER_ROWS; i++) {
        int32_t y = 13 + (int32_t)(i - model->window) * BROWSER_ROW_H;
        BrowserEntry* e = &model->entries[i];
        if(i == model->position) {
            elements_slightly_rounded_box(canvas, 0, y, 123, BROWSER_ROW_H);
            canvas_set_color(canvas, ColorWhite);
        }
        if(e->dir) {
            canvas_draw_frame(canvas, 3, y + 4, 9, 6);
            canvas_draw_line(canvas, 3, y + 3, 6, y + 3);
        } else {
            canvas_draw_frame(canvas, 4, y + 2, 7, 9);
        }
        FuriString* name = furi_string_alloc_set_str(e->name);
        if(!e->dir && model->options && model->options->hide_ext) {
            size_t dot = furi_string_search_rchar(name, '.', 0);
            if(dot != FURI_STRING_FAILURE && dot > 0) furi_string_left(name, dot);
        }
        elements_string_fit_width(canvas, name, 104);
        canvas_draw_str(canvas, 15, y + 9, furi_string_get_cstr(name));
        furi_string_free(name);
        canvas_set_color(canvas, ColorBlack);
    }
    elements_scrollbar_pos(canvas, 128, 12, 52, model->position, model->count);
}

typedef struct {
    View* view;
    FuriMessageQueue* queue;
    char base[256];
} Browser;

static void browser_trim(char* path) {
    size_t n = strlen(path);
    while(n > 1 && path[n - 1] == '/') path[--n] = '\0';
}

static bool browser_input(InputEvent* event, void* context) {
    Browser* b = context;
    if(event->type != InputTypeShort && event->type != InputTypeRepeat) return false;
    BrowserEvent result = BrowserEventCancel;
    bool send = false;
    with_view_model(b->view, BrowserModel * model, {
        if(event->key == InputKeyUp && model->count) {
            model->position = model->position ? model->position - 1 : model->count - 1;
        } else if(event->key == InputKeyDown && model->count) {
            model->position = (model->position + 1) % model->count;
        } else if(event->key == InputKeyOk && model->count && event->type == InputTypeShort) {
            BrowserEntry* e = &model->entries[model->position];
            size_t len = strlen(model->dir);
            if(e->dir) {
                snprintf(model->dir + len, sizeof(model->dir) - len, "/%s", e->name);
                browser_load(model);
            } else {
                result = BrowserEventPick;
                send = true;
            }
        } else if(event->key == InputKeyBack && event->type == InputTypeShort) {
            char* slash = strrchr(model->dir, '/');
            if(strcmp(model->dir, b->base) == 0 || !slash || slash == model->dir) {
                send = true;
            } else {
                *slash = '\0';
                browser_load(model);
            }
        }
        if(model->position < model->window) model->window = model->position;
        if(model->position >= model->window + BROWSER_ROWS) model->window = model->position - BROWSER_ROWS + 1;
    }, true);
    if(send) furi_message_queue_put(b->queue, &result, 0);
    return true;
}

void dialog_file_browser_set_basic_options(DialogsFileBrowserOptions* options, const char* extension, const Icon* icon) {
    memset(options, 0, sizeof(DialogsFileBrowserOptions));
    options->extension = extension;
    options->icon = icon;
    options->hide_dot_files = true;
    options->skip_assets = true;
    options->base_path = NULL;
}

bool dialog_file_browser_show(DialogsApp* context, FuriString* result_path, FuriString* path, const DialogsFileBrowserOptions* options) {
    UNUSED(context);
    Browser b = {0};
    b.view = view_alloc();
    b.queue = furi_message_queue_alloc(1, sizeof(BrowserEvent));
    snprintf(b.base, sizeof(b.base), "%s", options && options->base_path ? options->base_path : "/ext");
    browser_trim(b.base);
    view_set_context(b.view, &b);
    view_allocate_model(b.view, ViewModelTypeLocking, sizeof(BrowserModel));
    view_set_draw_callback(b.view, browser_draw);
    view_set_input_callback(b.view, browser_input);

    Storage* storage = furi_record_open(RECORD_STORAGE);
    with_view_model(b.view, BrowserModel * model, {
        model->entries = calloc(BROWSER_ENTRIES, sizeof(BrowserEntry));
        model->options = options;
        const char* start = path ? furi_string_get_cstr(path) : b.base;
        snprintf(model->dir, sizeof(model->dir), "%s", start);
        browser_trim(model->dir);
        if(!storage_dir_exists(storage, model->dir)) {
            char* slash = strrchr(model->dir, '/');
            if(slash && slash != model->dir) *slash = '\0';
            if(!storage_dir_exists(storage, model->dir)) snprintf(model->dir, sizeof(model->dir), "%s", b.base);
        }
        browser_load(model);
        // Selectionne le fichier de depart
        const char* name = path ? strrchr(furi_string_get_cstr(path), '/') : NULL;
        for(size_t i = 0; name && i < model->count; i++) {
            if(strcmp(model->entries[i].name, name + 1) == 0) {
                model->position = i;
                if(i >= BROWSER_ROWS) model->window = i - BROWSER_ROWS + 1;
            }
        }
    }, false);
    furi_record_close(RECORD_STORAGE);

    Gui* gui = furi_record_open(RECORD_GUI);
    ViewHolder* holder = view_holder_alloc();
    view_holder_attach_to_gui(holder, gui);
    view_holder_set_view(holder, b.view);
    view_holder_start(holder);

    BrowserEvent event = BrowserEventCancel;
    furi_message_queue_get(b.queue, &event, FuriWaitForever);
    bool picked = event == BrowserEventPick;
    if(picked) {
        with_view_model(b.view, BrowserModel * model, {
            furi_string_printf(result_path, "%s/%s", model->dir, model->entries[model->position].name);
        }, false);
    }

    view_holder_stop(holder);
    view_holder_set_view(holder, NULL);
    view_holder_free(holder);
    furi_record_close(RECORD_GUI);
    with_view_model(b.view, BrowserModel * model, { free(model->entries); }, false);
    view_free(b.view);
    furi_message_queue_free(b.queue);
    return picked;
}
