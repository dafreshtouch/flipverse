/*
 * Flipverse - emulator/runtime/view.c
 *
 * Views, ViewDispatcher, ViewHolder and SceneManager, with the firmware's rules: the
 * dispatcher's event loop runs in the thread that calls view_dispatcher_run(), Back goes
 * to the view's previous callback then to the navigation callback, custom events go to
 * the view first then to the app, and a scene stack drives the scenes.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <string.h>

#include <gui/scene_manager.h>
#include <gui/view_dispatcher.h>
#include <gui/view_holder.h>

#include "runtime.h"

/* ---------- View ---------- */

struct View {
    ViewDrawCallback draw_callback;
    ViewInputCallback input_callback;
    ViewCustomCallback custom_callback;
    ViewNavigationCallback previous_callback;
    ViewCallback enter_callback;
    ViewCallback exit_callback;
    ViewUpdateCallback update_callback;
    void* update_callback_context;
    ViewOrientation orientation;
    ViewModelType model_type;
    void* model;
    FuriMutex* model_mutex;
    void* context;
};

View* view_alloc(void) {
    View* view = calloc(1, sizeof(View));
    return view;
}

void view_free(View* view) {
    if(!view) return;
    view_free_model(view);
    free(view);
}

static void view_icon_animation_callback(IconAnimation* animation, void* context) {
    UNUSED(animation);
    View* view = context;
    if(view->update_callback) view->update_callback(view, view->update_callback_context);
}

void view_tie_icon_animation(View* view, IconAnimation* icon_animation) {
    icon_animation_set_update_callback(icon_animation, view_icon_animation_callback, view);
}

void view_set_draw_callback(View* view, ViewDrawCallback callback) {
    view->draw_callback = callback;
}

void view_set_input_callback(View* view, ViewInputCallback callback) {
    view->input_callback = callback;
}

void view_set_custom_callback(View* view, ViewCustomCallback callback) {
    view->custom_callback = callback;
}

void view_set_previous_callback(View* view, ViewNavigationCallback callback) {
    view->previous_callback = callback;
}

void view_set_enter_callback(View* view, ViewCallback callback) {
    view->enter_callback = callback;
}

void view_set_exit_callback(View* view, ViewCallback callback) {
    view->exit_callback = callback;
}

void view_set_update_callback(View* view, ViewUpdateCallback callback) {
    view->update_callback = callback;
}

void view_set_update_callback_context(View* view, void* context) {
    view->update_callback_context = context;
}

void view_set_context(View* view, void* context) {
    view->context = context;
}

void view_set_orientation(View* view, ViewOrientation orientation) {
    if(orientation != ViewOrientationHorizontal) emu_stub("view_set_orientation (vertical or flipped screens)");
    view->orientation = orientation;
}

void view_allocate_model(View* view, ViewModelType type, size_t size) {
    furi_check(view->model_type == ViewModelTypeNone);
    view->model_type = type;
    view->model = calloc(1, size);
    if(type == ViewModelTypeLocking) view->model_mutex = furi_mutex_alloc(FuriMutexTypeRecursive);
}

void view_free_model(View* view) {
    if(view->model_type == ViewModelTypeNone) return;
    if(view->model_mutex) furi_mutex_free(view->model_mutex);
    free(view->model);
    view->model = NULL;
    view->model_mutex = NULL;
    view->model_type = ViewModelTypeNone;
}

void* view_get_model(View* view) {
    if(view->model_type == ViewModelTypeLocking) furi_mutex_acquire(view->model_mutex, FuriWaitForever);
    return view->model;
}

void view_commit_model(View* view, bool update) {
    if(view->model_type == ViewModelTypeLocking) furi_mutex_release(view->model_mutex);
    if(update && view->update_callback) view->update_callback(view, view->update_callback_context);
}

static void view_draw(View* view, Canvas* canvas) {
    if(!view->draw_callback) return;
    if(view->model_type == ViewModelTypeLocking) {
        void* model = view_get_model(view);
        view->draw_callback(canvas, model);
        view_commit_model(view, false);
    } else {
        view->draw_callback(canvas, view->model);
    }
}

static bool view_input(View* view, InputEvent* event) {
    return view->input_callback ? view->input_callback(event, view->context) : false;
}

static bool view_custom(View* view, uint32_t event) {
    return view->custom_callback ? view->custom_callback(event, view->context) : false;
}

static uint32_t view_previous(View* view) {
    return view->previous_callback ? view->previous_callback(view->context) : VIEW_IGNORE;
}

static void view_enter(View* view) {
    if(view->enter_callback) view->enter_callback(view->context);
}

static void view_exit(View* view) {
    if(view->exit_callback) view->exit_callback(view->context);
}

/* ---------- ViewDispatcher ---------- */

typedef enum {
    DispatcherEventInput,
    DispatcherEventCustom,
    DispatcherEventStop,
} DispatcherEventType;

typedef struct {
    DispatcherEventType type;
    union {
        InputEvent input;
        uint32_t custom;
    };
} DispatcherEvent;

#define DISPATCHER_VIEWS_MAX 64

struct ViewDispatcher {
    Gui* gui;
    ViewPort* view_port;
    uint32_t ids[DISPATCHER_VIEWS_MAX];
    View* views[DISPATCHER_VIEWS_MAX];
    size_t count;
    View* current_view;
    View* ongoing_input_view;
    uint8_t ongoing_input;
    FuriMessageQueue* queue;
    bool running;
    ViewDispatcherCustomEventCallback custom_event_callback;
    ViewDispatcherNavigationEventCallback navigation_event_callback;
    ViewDispatcherTickEventCallback tick_event_callback;
    uint32_t tick_period;
    void* event_context;
};

static void dispatcher_draw_callback(Canvas* canvas, void* context) {
    ViewDispatcher* vd = context;
    if(vd->current_view) view_draw(vd->current_view, canvas);
}

static void dispatcher_input_callback(InputEvent* event, void* context) {
    ViewDispatcher* vd = context;
    DispatcherEvent e = {.type = DispatcherEventInput, .input = *event};
    furi_message_queue_put(vd->queue, &e, FuriWaitForever);
}

static void dispatcher_view_update(View* view, void* context) {
    ViewDispatcher* vd = context;
    if(vd->current_view == view) view_port_update(vd->view_port);
}

ViewDispatcher* view_dispatcher_alloc(void) {
    ViewDispatcher* vd = calloc(1, sizeof(ViewDispatcher));
    vd->view_port = view_port_alloc();
    view_port_draw_callback_set(vd->view_port, dispatcher_draw_callback, vd);
    view_port_input_callback_set(vd->view_port, dispatcher_input_callback, vd);
    view_port_enabled_set(vd->view_port, false);
    vd->queue = furi_message_queue_alloc(16, sizeof(DispatcherEvent));
    vd->tick_period = FuriWaitForever;
    return vd;
}

void view_dispatcher_free(ViewDispatcher* vd) {
    if(!vd) return;
    if(vd->gui) gui_remove_view_port(vd->gui, vd->view_port);
    if(vd->count) emu_logf(FuriLogLevelError, "view_dispatcher_free: %u views were not removed (a crash on a Flipper)", (unsigned)vd->count);
    view_port_free(vd->view_port);
    furi_message_queue_free(vd->queue);
    free(vd);
}

void view_dispatcher_enable_queue(ViewDispatcher* vd) {
    UNUSED(vd); // toujours active, comme dans les firmwares recents
}

void view_dispatcher_set_event_callback_context(ViewDispatcher* vd, void* context) {
    vd->event_context = context;
}

void view_dispatcher_set_custom_event_callback(ViewDispatcher* vd, ViewDispatcherCustomEventCallback callback) {
    vd->custom_event_callback = callback;
}

void view_dispatcher_set_navigation_event_callback(ViewDispatcher* vd, ViewDispatcherNavigationEventCallback callback) {
    vd->navigation_event_callback = callback;
}

void view_dispatcher_set_tick_event_callback(ViewDispatcher* vd, ViewDispatcherTickEventCallback callback, uint32_t tick_period) {
    vd->tick_event_callback = callback;
    vd->tick_period = tick_period;
}

void view_dispatcher_send_custom_event(ViewDispatcher* vd, uint32_t event) {
    DispatcherEvent e = {.type = DispatcherEventCustom, .custom = event};
    furi_message_queue_put(vd->queue, &e, FuriWaitForever);
}

static void dispatcher_set_current_view(ViewDispatcher* vd, View* view) {
    if(vd->current_view == view) return;
    if(vd->current_view) view_exit(vd->current_view);
    vd->current_view = view;
    if(view) {
        view_enter(view);
        view_port_enabled_set(vd->view_port, true);
        view_port_update(vd->view_port);
    } else {
        view_port_enabled_set(vd->view_port, false);
    }
}

void view_dispatcher_switch_to_view(ViewDispatcher* vd, uint32_t view_id) {
    if(view_id == VIEW_IGNORE) return;
    if(view_id == VIEW_NONE) {
        dispatcher_set_current_view(vd, NULL);
        return;
    }
    for(size_t i = 0; i < vd->count; i++) {
        if(vd->ids[i] == view_id) {
            dispatcher_set_current_view(vd, vd->views[i]);
            return;
        }
    }
    furi_crash("view_dispatcher_switch_to_view: unknown view id");
}

void view_dispatcher_add_view(ViewDispatcher* vd, uint32_t view_id, View* view) {
    furi_check(view);
    for(size_t i = 0; i < vd->count; i++)
        if(vd->ids[i] == view_id) furi_crash("view_dispatcher_add_view: view id already used");
    if(vd->count >= DISPATCHER_VIEWS_MAX) furi_crash("view_dispatcher_add_view: too many views");
    vd->ids[vd->count] = view_id;
    vd->views[vd->count] = view;
    vd->count++;
    view_set_update_callback(view, dispatcher_view_update);
    view_set_update_callback_context(view, vd);
}

void view_dispatcher_remove_view(ViewDispatcher* vd, uint32_t view_id) {
    for(size_t i = 0; i < vd->count; i++) {
        if(vd->ids[i] != view_id) continue;
        View* view = vd->views[i];
        if(vd->current_view == view) dispatcher_set_current_view(vd, NULL);
        if(vd->ongoing_input_view == view) vd->ongoing_input_view = NULL;
        view_set_update_callback(view, NULL);
        memmove(&vd->ids[i], &vd->ids[i + 1], sizeof(uint32_t) * (vd->count - i - 1));
        memmove(&vd->views[i], &vd->views[i + 1], sizeof(View*) * (vd->count - i - 1));
        vd->count--;
        return;
    }
    furi_crash("view_dispatcher_remove_view: unknown view id");
}

void view_dispatcher_attach_to_gui(ViewDispatcher* vd, Gui* gui, ViewDispatcherType type) {
    furi_check(!vd->gui);
    GuiLayer layer = type == ViewDispatcherTypeDesktop ? GuiLayerDesktop :
                     type == ViewDispatcherTypeWindow  ? GuiLayerWindow :
                                                         GuiLayerFullscreen;
    gui_add_view_port(gui, vd->view_port, layer);
    vd->gui = gui;
}

void view_dispatcher_send_to_front(ViewDispatcher* vd) {
    if(vd->gui) gui_view_port_send_to_front(vd->gui, vd->view_port);
}

void view_dispatcher_send_to_back(ViewDispatcher* vd) {
    if(vd->gui) gui_view_port_send_to_back(vd->gui, vd->view_port);
}

static void dispatcher_handle_input(ViewDispatcher* vd, InputEvent* event) {
    uint8_t key_bit = (uint8_t)(1u << event->key);
    if(event->type == InputTypePress) vd->ongoing_input |= key_bit;
    else if(event->type == InputTypeRelease) vd->ongoing_input &= (uint8_t)~key_bit;
    else if(!(vd->ongoing_input & key_bit)) return;

    if(!(vd->ongoing_input & ~key_bit) && event->type == InputTypePress) vd->ongoing_input_view = vd->current_view;

    bool consumed = false;
    if(vd->current_view && vd->ongoing_input_view == vd->current_view) {
        consumed = view_input(vd->current_view, event);
        if(!consumed && (event->type == InputTypeShort || event->type == InputTypeLong)) {
            uint32_t view_id = VIEW_IGNORE;
            if(event->key == InputKeyBack) {
                view_id = view_previous(vd->current_view);
                if(view_id == VIEW_IGNORE && vd->navigation_event_callback) {
                    consumed = vd->navigation_event_callback(vd->event_context);
                    if(!consumed) {
                        view_dispatcher_stop(vd);
                        return;
                    }
                }
            }
            if(!consumed) view_dispatcher_switch_to_view(vd, view_id);
        }
    } else if(vd->ongoing_input_view && event->type == InputTypeRelease) {
        // La vue a change pendant l'appui : le relachement va a l'ancienne vue
        view_input(vd->ongoing_input_view, event);
    }
}

void view_dispatcher_run(ViewDispatcher* vd) {
    vd->running = true;
    uint32_t last_tick = furi_get_tick();
    while(vd->running) {
        uint32_t wait = FuriWaitForever;
        if(vd->tick_event_callback && vd->tick_period != FuriWaitForever) {
            uint32_t spent = furi_get_tick() - last_tick;
            wait = spent >= vd->tick_period ? 0 : vd->tick_period - spent;
        }
        DispatcherEvent e;
        if(furi_message_queue_get(vd->queue, &e, wait) == FuriStatusOk) {
            if(e.type == DispatcherEventInput) {
                dispatcher_handle_input(vd, &e.input);
            } else if(e.type == DispatcherEventCustom) {
                bool consumed = vd->current_view ? view_custom(vd->current_view, e.custom) : false;
                if(!consumed && vd->custom_event_callback) vd->custom_event_callback(vd->event_context, e.custom);
            }
        }
        if(vd->tick_event_callback && vd->tick_period != FuriWaitForever &&
           furi_get_tick() - last_tick >= vd->tick_period) {
            last_tick = furi_get_tick();
            vd->tick_event_callback(vd->event_context);
        }
    }
    // Les evenements restants sont jetes, comme sur le Flipper
    DispatcherEvent e;
    while(furi_message_queue_get(vd->queue, &e, 0) == FuriStatusOk) {
    }
}

void view_dispatcher_stop(ViewDispatcher* vd) {
    vd->running = false;
    // Reveille la boucle si elle attend dans un autre thread
    DispatcherEvent e = {.type = DispatcherEventStop};
    furi_message_queue_put(vd->queue, &e, 0);
}

/* ---------- ViewHolder ---------- */

struct ViewHolder {
    View* view;
    ViewPort* view_port;
    Gui* gui;
    void (*free_callback)(void*);
    void* free_context;
    BackCallback back_callback;
    void* back_context;
    uint8_t ongoing_input;
};

static void holder_draw(Canvas* canvas, void* context) {
    ViewHolder* h = context;
    if(h->view) view_draw(h->view, canvas);
}

static void holder_input(InputEvent* event, void* context) {
    ViewHolder* h = context;
    uint8_t key_bit = (uint8_t)(1u << event->key);
    if(event->type == InputTypePress) h->ongoing_input |= key_bit;
    else if(event->type == InputTypeRelease) h->ongoing_input &= (uint8_t)~key_bit;
    else if(!(h->ongoing_input & key_bit)) return;
    bool consumed = h->view ? view_input(h->view, event) : false;
    if(!consumed && event->type == InputTypeShort && event->key == InputKeyBack && h->back_callback) {
        h->back_callback(h->back_context);
    }
}

ViewHolder* view_holder_alloc(void) {
    ViewHolder* h = calloc(1, sizeof(ViewHolder));
    h->view_port = view_port_alloc();
    view_port_draw_callback_set(h->view_port, holder_draw, h);
    view_port_input_callback_set(h->view_port, holder_input, h);
    view_port_enabled_set(h->view_port, false);
    return h;
}

void view_holder_free(ViewHolder* h) {
    if(!h) return;
    if(h->gui) gui_remove_view_port(h->gui, h->view_port);
    view_port_free(h->view_port);
    if(h->free_callback) h->free_callback(h->free_context);
    free(h);
}

void view_holder_set_view(ViewHolder* h, View* view) {
    if(h->view) {
        view_exit(h->view);
        view_set_update_callback(h->view, NULL);
    }
    h->view = view;
    if(view) {
        view_set_update_callback(view, view_holder_update);
        view_set_update_callback_context(view, h);
        view_enter(view);
    }
    view_port_enabled_set(h->view_port, view != NULL);
}

void view_holder_set_free_callback(ViewHolder* h, void (*free_callback)(void*), void* free_context) {
    h->free_callback = free_callback;
    h->free_context = free_context;
}

void* view_holder_get_free_context(ViewHolder* h) {
    return h->free_context;
}

void view_holder_set_back_callback(ViewHolder* h, BackCallback back_callback, void* context) {
    h->back_callback = back_callback;
    h->back_context = context;
}

void view_holder_attach_to_gui(ViewHolder* h, Gui* gui) {
    gui_add_view_port(gui, h->view_port, GuiLayerFullscreen);
    h->gui = gui;
}

void view_holder_start(ViewHolder* h) {
    view_port_enabled_set(h->view_port, true);
}

void view_holder_stop(ViewHolder* h) {
    view_port_enabled_set(h->view_port, false);
}

void view_holder_update(View* view, void* context) {
    UNUSED(view);
    ViewHolder* h = context;
    view_port_update(h->view_port);
}

void view_holder_send_to_front(ViewHolder* h) {
    if(h->gui) gui_view_port_send_to_front(h->gui, h->view_port);
}

/* ---------- SceneManager ---------- */

#define SCENE_STACK_MAX 32

struct SceneManager {
    const SceneManagerHandlers* handlers;
    void* context;
    uint32_t* states;
    uint32_t stack[SCENE_STACK_MAX];
    size_t depth;
};

SceneManager* scene_manager_alloc(const SceneManagerHandlers* handlers, void* context) {
    furi_check(handlers);
    SceneManager* sm = calloc(1, sizeof(SceneManager));
    sm->handlers = handlers;
    sm->context = context;
    sm->states = calloc(handlers->scene_num ? handlers->scene_num : 1, sizeof(uint32_t));
    return sm;
}

void scene_manager_free(SceneManager* sm) {
    if(!sm) return;
    free(sm->states);
    free(sm);
}

void scene_manager_set_scene_state(SceneManager* sm, uint32_t scene_id, uint32_t state) {
    furi_check(scene_id < sm->handlers->scene_num);
    sm->states[scene_id] = state;
}

uint32_t scene_manager_get_scene_state(const SceneManager* sm, uint32_t scene_id) {
    furi_check(scene_id < sm->handlers->scene_num);
    return sm->states[scene_id];
}

static void scene_enter(SceneManager* sm, uint32_t id) {
    sm->handlers->on_enter_handlers[id](sm->context);
}

static void scene_exit(SceneManager* sm, uint32_t id) {
    sm->handlers->on_exit_handlers[id](sm->context);
}

bool scene_manager_handle_custom_event(SceneManager* sm, uint32_t custom_event) {
    if(!sm->depth) return false;
    SceneManagerEvent event = {.type = SceneManagerEventTypeCustom, .event = custom_event};
    return sm->handlers->on_event_handlers[sm->stack[sm->depth - 1]](sm->context, event);
}

bool scene_manager_handle_back_event(SceneManager* sm) {
    if(!sm->depth) return false;
    SceneManagerEvent event = {.type = SceneManagerEventTypeBack, .event = 0};
    bool consumed = sm->handlers->on_event_handlers[sm->stack[sm->depth - 1]](sm->context, event);
    if(!consumed) consumed = scene_manager_previous_scene(sm);
    return consumed;
}

void scene_manager_handle_tick_event(SceneManager* sm) {
    if(!sm->depth) return;
    SceneManagerEvent event = {.type = SceneManagerEventTypeTick, .event = 0};
    sm->handlers->on_event_handlers[sm->stack[sm->depth - 1]](sm->context, event);
}

void scene_manager_next_scene(SceneManager* sm, uint32_t next_scene_id) {
    furi_check(next_scene_id < sm->handlers->scene_num);
    if(sm->depth >= SCENE_STACK_MAX) furi_crash("scene_manager_next_scene: scene stack is full");
    if(sm->depth) scene_exit(sm, sm->stack[sm->depth - 1]);
    sm->stack[sm->depth++] = next_scene_id;
    scene_enter(sm, next_scene_id);
}

bool scene_manager_previous_scene(SceneManager* sm) {
    if(!sm->depth) return false;
    uint32_t current = sm->stack[--sm->depth];
    if(!sm->depth) {
        scene_exit(sm, current); // sortie de la premiere scene : l'app se ferme
        return false;
    }
    scene_exit(sm, current);
    scene_enter(sm, sm->stack[sm->depth - 1]);
    return true;
}

bool scene_manager_has_previous_scene(const SceneManager* sm, uint32_t scene_id) {
    for(size_t i = 0; i + 1 < sm->depth; i++)
        if(sm->stack[i] == scene_id) return true;
    return false;
}

bool scene_manager_search_and_switch_to_previous_scene(SceneManager* sm, uint32_t scene_id) {
    if(!scene_manager_has_previous_scene(sm, scene_id)) return false;
    uint32_t current = sm->stack[sm->depth - 1];
    while(sm->depth && sm->stack[sm->depth - 1] != scene_id) sm->depth--;
    scene_exit(sm, current);
    scene_enter(sm, scene_id);
    return true;
}

bool scene_manager_search_and_switch_to_previous_scene_one_of(SceneManager* sm, const uint32_t* scene_ids, size_t scene_ids_size) {
    for(size_t i = 0; i < scene_ids_size; i++) {
        if(scene_manager_search_and_switch_to_previous_scene(sm, scene_ids[i])) return true;
    }
    return false;
}

bool scene_manager_search_and_switch_to_another_scene(SceneManager* sm, uint32_t scene_id) {
    if(!sm->depth) return false;
    uint32_t current = sm->stack[sm->depth - 1];
    sm->depth = 1; // garde la scene de depart
    scene_exit(sm, current);
    sm->stack[sm->depth++] = scene_id;
    scene_enter(sm, scene_id);
    return true;
}

uint32_t scene_manager_get_current_scene(SceneManager* sm) {
    return sm->depth ? sm->stack[sm->depth - 1] : 0;
}

void scene_manager_stop(SceneManager* sm) {
    if(sm->depth) {
        scene_exit(sm, sm->stack[sm->depth - 1]);
        sm->depth = 0;
    }
}
