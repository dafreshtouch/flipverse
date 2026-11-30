/*
 * Hello Flipper - emulator/examples/hello_flipper/hello_flipper.c
 *
 * The classic structure of a Flipper Zero app: a view port for the screen, a message
 * queue fed by the input callback and a timer, a mutex around the state, notifications
 * (LED, vibration, sound) and a file in the app's data folder on the SD card.
 *
 * Up/Down change the counter, Ok plays a sound, a long Ok resets, Back quits.
 * The counter is saved in /ext/apps_data/hello_flipper/counter.txt.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <furi.h>
#include <furi_hal.h>
#include <gui/elements.h>
#include <gui/gui.h>
#include <input/input.h>
#include <notification/notification_messages.h>
#include <storage/storage.h>
#include <stdio.h>
#include <stdlib.h>

#include "hello_flipper_icons.h"

#define TAG          "HelloFlipper"
#define COUNTER_PATH APP_DATA_PATH("counter.txt")

typedef enum {
    EventTypeTick,
    EventTypeInput,
} EventType;

typedef struct {
    EventType type;
    InputEvent input;
} AppEvent;

typedef struct {
    FuriMutex* mutex;
    int32_t counter;
    uint32_t beeps;
    bool blink;
} AppState;

static void draw_callback(Canvas* canvas, void* context) {
    AppState* state = context;
    furi_mutex_acquire(state->mutex, FuriWaitForever);

    canvas_clear(canvas);
    canvas_draw_icon(canvas, 1, 0, &I_planet_24x24);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 28, 11, "Hello, Flipper!");
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 28, 21, "Up / Down to count");

    FuriString* text = furi_string_alloc_printf("%ld", (long)state->counter);
    canvas_set_font(canvas, FontBigNumbers);
    canvas_draw_str_aligned(canvas, 64, 38, AlignCenter, AlignCenter, furi_string_get_cstr(text));
    furi_string_free(text);

    // Le point clignote au rythme du timer
    if(state->blink) canvas_draw_disc(canvas, 121, 5, 3);
    else canvas_draw_circle(canvas, 121, 5, 3);

    canvas_set_font(canvas, FontSecondary);
    elements_button_center(canvas, "Beep");
    furi_mutex_release(state->mutex);
}

static void input_callback(InputEvent* input, void* context) {
    FuriMessageQueue* queue = context;
    AppEvent event = {.type = EventTypeInput, .input = *input};
    furi_message_queue_put(queue, &event, FuriWaitForever);
}

static void timer_callback(void* context) {
    FuriMessageQueue* queue = context;
    AppEvent event = {.type = EventTypeTick};
    furi_message_queue_put(queue, &event, 0);
}

static void counter_load(AppState* state) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);
    if(storage_file_open(file, COUNTER_PATH, FSAM_READ, FSOM_OPEN_EXISTING)) {
        char buffer[16] = {0};
        storage_file_read(file, buffer, sizeof(buffer) - 1);
        state->counter = (int32_t)strtol(buffer, NULL, 10);
        FURI_LOG_I(TAG, "counter loaded: %ld", (long)state->counter);
    }
    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
}

static void counter_save(AppState* state) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);
    if(storage_file_open(file, COUNTER_PATH, FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        char buffer[16];
        int length = snprintf(buffer, sizeof(buffer), "%ld\n", (long)state->counter);
        storage_file_write(file, buffer, (size_t)length);
    }
    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
}

int32_t hello_flipper_app(void* p) {
    UNUSED(p);
    AppState* state = malloc(sizeof(AppState));
    state->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    state->counter = 0;
    state->beeps = 0;
    state->blink = false;
    counter_load(state);

    FuriMessageQueue* queue = furi_message_queue_alloc(8, sizeof(AppEvent));
    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, draw_callback, state);
    view_port_input_callback_set(view_port, input_callback, queue);
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    NotificationApp* notifications = furi_record_open(RECORD_NOTIFICATION);
    FuriTimer* timer = furi_timer_alloc(timer_callback, FuriTimerTypePeriodic, queue);
    furi_timer_start(timer, furi_ms_to_ticks(500));

    AppEvent event;
    bool running = true;
    while(running) {
        if(furi_message_queue_get(queue, &event, FuriWaitForever) != FuriStatusOk) continue;
        furi_mutex_acquire(state->mutex, FuriWaitForever);
        if(event.type == EventTypeTick) {
            state->blink = !state->blink;
        } else if(event.input.type == InputTypeShort || event.input.type == InputTypeRepeat) {
            switch(event.input.key) {
            case InputKeyUp:
                state->counter++;
                break;
            case InputKeyDown:
                state->counter--;
                break;
            case InputKeyOk:
                state->beeps++;
                notification_message(notifications, &sequence_success);
                break;
            case InputKeyBack:
                running = false;
                break;
            default:
                break;
            }
        } else if(event.input.type == InputTypeLong && event.input.key == InputKeyOk) {
            state->counter = 0;
            notification_message(notifications, &sequence_single_vibro);
            notification_message(notifications, &sequence_blink_red_100);
        }
        furi_mutex_release(state->mutex);
        view_port_update(view_port);
    }

    counter_save(state);
    furi_timer_stop(timer);
    furi_timer_free(timer);
    gui_remove_view_port(gui, view_port);
    view_port_free(view_port);
    furi_record_close(RECORD_GUI);
    furi_record_close(RECORD_NOTIFICATION);
    furi_message_queue_free(queue);
    furi_mutex_free(state->mutex);
    free(state);
    return 0;
}
