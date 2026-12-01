/*
 * Flipverse - emulator/runtime/gui.c
 *
 * The GUI and input services. The input service turns key presses and releases into the
 * Flipper's events (Press, Short, Long after 300 ms, Repeat every 150 ms, Release) and
 * publishes them on RECORD_INPUT_EVENTS. The GUI service draws the view ports layer by
 * layer (Fullscreen covers everything, Window sits under the status bar, Desktop below)
 * and sends each input event to the top enabled view port, all in its own thread. Every
 * frame also goes to the framebuffer callbacks (gui_add_framebuffer_callback), as in the
 * firmware: that is how an app mirrors the screen elsewhere (the Flipverse Deck, deck.c).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <string.h>

#include <gui/gui.h>

#include "runtime.h"

#define STATUS_BAR_HEIGHT 13
#define LONG_PRESS_MS     300
#define REPEAT_MS         150

#define GUI_FLAG_DRAW  (1u << 0)
#define GUI_FLAG_INPUT (1u << 1)

struct ViewPort {
    Gui* gui;
    bool enabled;
    uint8_t width;
    uint8_t height;
    ViewPortOrientation orientation;
    ViewPortDrawCallback draw_callback;
    void* draw_context;
    ViewPortInputCallback input_callback;
    void* input_context;
};

#define LAYER_MAX 8
#define FB_CALLBACK_MAX 4

typedef struct {
    GuiCanvasCommitCallback callback;
    void* context;
} FbCallback;

struct Gui {
    FuriThread* thread;
    Canvas* canvas;
    ViewPort* layers[GuiLayerMAX][LAYER_MAX];
    uint8_t count[GuiLayerMAX];
    FuriMessageQueue* input_queue;
    uint32_t ongoing_input;
    ViewPort* ongoing_input_view_port;
    bool direct_draw;
    // Tenu pendant les appels : une fois gui_remove_framebuffer_callback revenu, plus d'appel
    FuriMutex* fb_mutex;
    FbCallback fb_callbacks[FB_CALLBACK_MAX];
    uint8_t fb_count;
    uint8_t last_frame[1024];
};

static Gui* gui_instance;

/* ---------- View ports ---------- */

ViewPort* view_port_alloc(void) {
    ViewPort* vp = calloc(1, sizeof(ViewPort));
    vp->enabled = true;
    return vp;
}

void view_port_free(ViewPort* vp) {
    if(!vp) return;
    if(vp->gui) furi_crash("view_port_free: the view port is still in the GUI (call gui_remove_view_port first)");
    free(vp);
}

void view_port_set_width(ViewPort* vp, uint8_t width) {
    vp->width = width;
}

uint8_t view_port_get_width(const ViewPort* vp) {
    return vp->width;
}

void view_port_set_height(ViewPort* vp, uint8_t height) {
    vp->height = height;
}

uint8_t view_port_get_height(const ViewPort* vp) {
    return vp->height;
}

void view_port_enabled_set(ViewPort* vp, bool enabled) {
    if(vp->enabled == enabled) return;
    vp->enabled = enabled;
    if(vp->gui) view_port_update(vp);
    if(vp->gui) furi_thread_flags_set(furi_thread_get_id(vp->gui->thread), GUI_FLAG_DRAW);
}

bool view_port_is_enabled(const ViewPort* vp) {
    return vp->enabled;
}

void view_port_draw_callback_set(ViewPort* vp, ViewPortDrawCallback callback, void* context) {
    vp->draw_callback = callback;
    vp->draw_context = context;
}

void view_port_input_callback_set(ViewPort* vp, ViewPortInputCallback callback, void* context) {
    vp->input_callback = callback;
    vp->input_context = context;
}

void view_port_update(ViewPort* vp) {
    if(vp && vp->gui && vp->enabled) furi_thread_flags_set(furi_thread_get_id(vp->gui->thread), GUI_FLAG_DRAW);
}

void view_port_set_orientation(ViewPort* vp, ViewPortOrientation orientation) {
    if(orientation != ViewPortOrientationHorizontal) emu_stub("view_port_set_orientation (vertical or flipped screens)");
    vp->orientation = orientation;
}

ViewPortOrientation view_port_get_orientation(const ViewPort* vp) {
    return vp->orientation;
}

/* ---------- Layers ---------- */

static ViewPort* layer_top(Gui* gui, GuiLayer layer) {
    for(int i = gui->count[layer] - 1; i >= 0; i--)
        if(gui->layers[layer][i]->enabled) return gui->layers[layer][i];
    return NULL;
}

static void gui_update(Gui* gui) {
    furi_thread_flags_set(furi_thread_get_id(gui->thread), GUI_FLAG_DRAW);
}

void gui_add_view_port(Gui* gui, ViewPort* vp, GuiLayer layer) {
    furi_check(gui && vp && layer < GuiLayerMAX);
    if(vp->gui) furi_crash("gui_add_view_port: the view port is already in the GUI");
    if(gui->count[layer] >= LAYER_MAX) furi_crash("gui_add_view_port: too many view ports");
    gui->layers[layer][gui->count[layer]++] = vp;
    vp->gui = gui;
    gui_update(gui);
}

void gui_remove_view_port(Gui* gui, ViewPort* vp) {
    furi_check(gui && vp);
    for(int l = 0; l < GuiLayerMAX; l++) {
        for(int i = 0; i < gui->count[l]; i++) {
            if(gui->layers[l][i] == vp) {
                memmove(&gui->layers[l][i], &gui->layers[l][i + 1], sizeof(ViewPort*) * (size_t)(gui->count[l] - i - 1));
                gui->count[l]--;
                i--;
            }
        }
    }
    if(gui->ongoing_input_view_port == vp) gui->ongoing_input_view_port = NULL;
    vp->gui = NULL;
    gui_update(gui);
}

static void move_in_layer(Gui* gui, ViewPort* vp, bool front) {
    for(int l = 0; l < GuiLayerMAX; l++) {
        for(int i = 0; i < gui->count[l]; i++) {
            if(gui->layers[l][i] != vp) continue;
            int n = gui->count[l];
            memmove(&gui->layers[l][i], &gui->layers[l][i + 1], sizeof(ViewPort*) * (size_t)(n - i - 1));
            if(front) {
                gui->layers[l][n - 1] = vp;
            } else {
                memmove(&gui->layers[l][1], &gui->layers[l][0], sizeof(ViewPort*) * (size_t)(n - 1));
                gui->layers[l][0] = vp;
            }
            gui_update(gui);
            return;
        }
    }
}

void gui_view_port_send_to_front(Gui* gui, ViewPort* vp) {
    move_in_layer(gui, vp, true);
}

void gui_view_port_send_to_back(Gui* gui, ViewPort* vp) {
    move_in_layer(gui, vp, false);
}

Canvas* gui_direct_draw_acquire(Gui* gui) {
    gui->direct_draw = true;
    emu_canvas_frame_set(gui->canvas, 0, 0, 128, 64);
    emu_canvas_reset(gui->canvas);
    return gui->canvas;
}

void gui_direct_draw_release(Gui* gui) {
    gui->direct_draw = false;
    gui_update(gui);
}

/* ---------- Framebuffer callbacks ---------- */

void gui_add_framebuffer_callback(Gui* gui, GuiCanvasCommitCallback callback, void* context) {
    furi_check(gui && callback);
    furi_mutex_acquire(gui->fb_mutex, FuriWaitForever);
    for(uint8_t i = 0; i < gui->fb_count; i++) {
        if(gui->fb_callbacks[i].callback == callback && gui->fb_callbacks[i].context == context) {
            furi_crash("gui_add_framebuffer_callback: this callback is already added");
        }
    }
    if(gui->fb_count >= FB_CALLBACK_MAX) furi_crash("gui_add_framebuffer_callback: too many callbacks");
    gui->fb_callbacks[gui->fb_count++] = (FbCallback){callback, context};
    furi_mutex_release(gui->fb_mutex);
    gui_update(gui); // le firmware redessine aussi : le nouvel abonne recoit l'ecran tout de suite
}

void gui_remove_framebuffer_callback(Gui* gui, GuiCanvasCommitCallback callback, void* context) {
    furi_check(gui && callback);
    furi_mutex_acquire(gui->fb_mutex, FuriWaitForever);
    for(uint8_t i = 0; i < gui->fb_count; i++) {
        if(gui->fb_callbacks[i].callback == callback && gui->fb_callbacks[i].context == context) {
            memmove(&gui->fb_callbacks[i], &gui->fb_callbacks[i + 1], sizeof(FbCallback) * (gui->fb_count - i - 1u));
            gui->fb_count--;
            break;
        }
    }
    furi_mutex_release(gui->fb_mutex);
}

const uint8_t* emu_gui_last_frame(void) {
    return gui_instance ? gui_instance->last_frame : NULL;
}

// Une image part vers l'ecran : la page (ou le runner) et les abonnes
void emu_gui_frame(const uint8_t* buffer) {
    host_frame(buffer);
    Gui* gui = gui_instance;
    if(!gui) return;
    memcpy(gui->last_frame, buffer, sizeof(gui->last_frame));
    furi_mutex_acquire(gui->fb_mutex, FuriWaitForever);
    for(uint8_t i = 0; i < gui->fb_count; i++) {
        uint8_t copy[1024]; // l'abonne recoit un tampon qu'il peut lire sans se soucier du suivant
        memcpy(copy, buffer, sizeof(copy));
        gui->fb_callbacks[i].callback(copy, sizeof(copy), CanvasOrientationHorizontal, gui->fb_callbacks[i].context);
    }
    furi_mutex_release(gui->fb_mutex);
}

/* ---------- Drawing ---------- */

static void draw_view_port(Gui* gui, ViewPort* vp, int32_t x, int32_t y, size_t width, size_t height) {
    if(vp->width) width = vp->width;
    if(vp->height) height = vp->height;
    emu_canvas_frame_set(gui->canvas, x, y, width, height);
    if(vp->draw_callback) vp->draw_callback(gui->canvas, vp->draw_context);
    emu_canvas_frame_set(gui->canvas, 0, 0, 128, 64);
}

static void draw_status_bar(Canvas* canvas) {
    // Barre d'etat simplifiee : batterie a droite, filet gras dessous
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_frame(canvas, 104, 1, 21, 8);
    canvas_draw_box(canvas, 125, 3, 2, 4);
    canvas_draw_box(canvas, 106, 3, 15, 4);
    canvas_draw_line(canvas, 0, 10, 127, 10);
    canvas_draw_line(canvas, 0, 11, 127, 11);
}

static void draw_idle(Canvas* canvas) {
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 64, 26, AlignCenter, AlignBottom, "Flipverse");
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 40, AlignCenter, AlignBottom, "No app on screen");
}

static void gui_redraw(Gui* gui) {
    if(gui->direct_draw) return;
    Canvas* canvas = gui->canvas;
    emu_canvas_reset(canvas);
    ViewPort* vp = layer_top(gui, GuiLayerFullscreen);
    if(vp) {
        draw_view_port(gui, vp, 0, 0, 128, 64);
    } else {
        vp = layer_top(gui, GuiLayerWindow);
        if(vp) {
            draw_view_port(gui, vp, 0, STATUS_BAR_HEIGHT, 128, 64 - STATUS_BAR_HEIGHT);
        } else {
            vp = layer_top(gui, GuiLayerDesktop);
            if(vp) draw_view_port(gui, vp, 0, 0, 128, 64);
            else draw_idle(canvas);
        }
        if(!vp || layer_top(gui, GuiLayerWindow)) draw_status_bar(canvas);
    }
    emu_gui_frame(emu_canvas_buffer(canvas));
}

/* ---------- Input dispatch (same rules as the firmware) ---------- */

static void gui_input(Gui* gui, InputEvent* event) {
    uint32_t key_bit = 1u << event->key;
    if(event->type == InputTypePress) {
        gui->ongoing_input |= key_bit;
    } else if(event->type == InputTypeRelease) {
        gui->ongoing_input &= ~key_bit;
    } else if(!(gui->ongoing_input & key_bit)) {
        return; // evenement d'une touche enfoncee avant l'app
    }
    if(gui->direct_draw && !gui->ongoing_input_view_port) return;

    ViewPort* vp = layer_top(gui, GuiLayerFullscreen);
    if(!vp) vp = layer_top(gui, GuiLayerWindow);
    if(!vp) vp = layer_top(gui, GuiLayerDesktop);

    if(!(gui->ongoing_input & ~key_bit) && event->type == InputTypePress) gui->ongoing_input_view_port = vp;

    ViewPort* target = NULL;
    if(vp && vp == gui->ongoing_input_view_port) {
        target = vp;
    } else if(gui->ongoing_input_view_port && event->type == InputTypeRelease) {
        target = gui->ongoing_input_view_port; // la vue a change pendant l'appui
    }
    if(target && target->input_callback) target->input_callback(event, target->input_context);
}

static void gui_input_events_callback(const void* value, void* context) {
    Gui* gui = context;
    furi_message_queue_put(gui->input_queue, value, FuriWaitForever);
    furi_thread_flags_set(furi_thread_get_id(gui->thread), GUI_FLAG_INPUT);
}

static int32_t gui_service(void* context) {
    Gui* gui = context;
    for(;;) {
        uint32_t flags = furi_thread_flags_wait(GUI_FLAG_DRAW | GUI_FLAG_INPUT, FuriFlagWaitAny, FuriWaitForever);
        if(flags & FuriFlagError) continue;
        if(flags & GUI_FLAG_INPUT) {
            InputEvent event;
            while(furi_message_queue_get(gui->input_queue, &event, 0) == FuriStatusOk) gui_input(gui, &event);
        }
        if(flags & GUI_FLAG_DRAW) {
            furi_thread_flags_clear(GUI_FLAG_DRAW);
            gui_redraw(gui);
        }
    }
    return 0;
}

void emu_gui_service_start(void) {
    Gui* gui = calloc(1, sizeof(Gui));
    gui->canvas = emu_canvas_alloc();
    gui->input_queue = furi_message_queue_alloc(16, sizeof(InputEvent));
    gui->fb_mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    gui->thread = emu_thread_spawn("GuiSrv", 2048, gui_service, gui);
    furi_pubsub_subscribe(emu_input_pubsub(), gui_input_events_callback, gui);
    gui_instance = gui;
    furi_record_create(RECORD_GUI, gui);
    gui_update(gui);
}

void* emu_gui_record(void) {
    return gui_instance;
}

/* ---------- Input service ---------- */

typedef struct {
    int32_t key;
    int32_t pressed;
} RawKey;

typedef struct {
    bool pressed;
    bool long_sent;
    uint32_t press_tick;
    uint32_t next_event;
    uint32_t sequence;
} KeyState;

static FuriMessageQueue* raw_keys;
static FuriPubSub* input_pubsub;

FuriPubSub* emu_input_pubsub(void) {
    return input_pubsub;
}

static void publish(InputKey key, InputType type, uint32_t sequence) {
    InputEvent event = {.sequence = sequence, .key = key, .type = type};
    furi_pubsub_publish(input_pubsub, &event);
}

static int32_t input_service(void* context) {
    UNUSED(context);
    KeyState keys[InputKeyMAX] = {0};
    uint32_t counter = 0;
    uint32_t wait = FuriWaitForever;
    for(;;) {
        RawKey raw;
        if(furi_message_queue_get(raw_keys, &raw, wait) == FuriStatusOk) {
            if(raw.key >= 0 && raw.key < InputKeyMAX) {
                KeyState* k = &keys[raw.key];
                if(raw.pressed && !k->pressed) {
                    k->pressed = true;
                    k->long_sent = false;
                    k->press_tick = furi_get_tick();
                    k->next_event = k->press_tick + LONG_PRESS_MS;
                    k->sequence = ++counter;
                    publish((InputKey)raw.key, InputTypePress, k->sequence);
                } else if(!raw.pressed && k->pressed) {
                    k->pressed = false;
                    if(!k->long_sent) publish((InputKey)raw.key, InputTypeShort, k->sequence);
                    publish((InputKey)raw.key, InputTypeRelease, k->sequence);
                }
            }
        }
        uint32_t now = furi_get_tick();
        wait = FuriWaitForever;
        for(int i = 0; i < InputKeyMAX; i++) {
            KeyState* k = &keys[i];
            if(!k->pressed) continue;
            if((int32_t)(now - k->next_event) >= 0) {
                publish((InputKey)i, k->long_sent ? InputTypeRepeat : InputTypeLong, k->sequence);
                k->long_sent = true;
                k->next_event += REPEAT_MS;
                if((int32_t)(now - k->next_event) >= 0) k->next_event = now + REPEAT_MS;
            }
            uint32_t left = k->next_event - now;
            if(left < wait) wait = left;
        }
    }
    return 0;
}

void emu_input_service_start(void) {
    raw_keys = furi_message_queue_alloc(32, sizeof(RawKey));
    input_pubsub = furi_pubsub_alloc();
    furi_record_create(RECORD_INPUT_EVENTS, input_pubsub);
    emu_thread_spawn("InputSrv", 1024, input_service, NULL);
}

EMU_EXPORT(emu_key) void emu_key(int32_t key, int32_t pressed) {
    RawKey raw = {.key = key, .pressed = pressed};
    if(raw_keys) furi_message_queue_put(raw_keys, &raw, 0);
}
