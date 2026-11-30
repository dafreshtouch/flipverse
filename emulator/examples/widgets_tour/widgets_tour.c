/*
 * Widgets Tour - emulator/examples/widgets_tour/widgets_tour.c
 *
 * The usual skeleton of a bigger Flipper Zero app: one ViewDispatcher holding a view per
 * module, a SceneManager that moves between scenes (see scenes/), custom events from the
 * views to the scenes, and Back handled by the scene stack.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "widgets_tour.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- The custom view: a moon on its orbit, Left/Right turn it ---------- */

static void orbit_draw(Canvas* canvas, void* model) {
    OrbitModel* orbit = model;
    canvas_clear(canvas);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 10, "Custom view");
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 22, "Left / Right: turn");
    canvas_draw_circle(canvas, 92, 40, 16);
    // La lune a l'angle du modele (pas de 30 degres)
    static const int8_t dx[12] = {16, 14, 8, 0, -8, -14, -16, -14, -8, 0, 8, 14};
    static const int8_t dy[12] = {0, 8, 14, 16, 14, 8, 0, -8, -14, -16, -14, -8};
    uint32_t a = orbit->angle % 12;
    canvas_draw_disc(canvas, 92 + dx[a], 40 + dy[a], 3);
    canvas_draw_disc(canvas, 92, 40, 6);
    char text[16];
    snprintf(text, sizeof(text), "%lu deg", (unsigned long)(a * 30));
    canvas_draw_str(canvas, 2, 40, text);
}

static bool orbit_input(InputEvent* event, void* context) {
    WidgetsTour* app = context;
    if(event->type != InputTypeShort && event->type != InputTypeRepeat) return false;
    if(event->key != InputKeyLeft && event->key != InputKeyRight) return false;
    with_view_model(
        app->orbit,
        OrbitModel * model,
        { model->angle = (model->angle + (event->key == InputKeyRight ? 1 : 11)) % 12; },
        true);
    return true;
}

static IconAnimation* orbit_animation_for_draw;

static void orbit_draw_with_animation(Canvas* canvas, void* model) {
    orbit_draw(canvas, model);
    canvas_draw_icon_animation(canvas, 4, 46, orbit_animation_for_draw);
}

/* ---------- Navigation ---------- */

static bool custom_event_callback(void* context, uint32_t event) {
    WidgetsTour* app = context;
    return scene_manager_handle_custom_event(app->scene_manager, event);
}

static bool back_event_callback(void* context) {
    WidgetsTour* app = context;
    return scene_manager_handle_back_event(app->scene_manager);
}

/* ---------- App ---------- */

static WidgetsTour* widgets_tour_alloc(void) {
    WidgetsTour* app = malloc(sizeof(WidgetsTour));
    memset(app, 0, sizeof(WidgetsTour));
    app->speed = 1;
    app->popup_text = furi_string_alloc();
    app->gui = furi_record_open(RECORD_GUI);
    app->notifications = furi_record_open(RECORD_NOTIFICATION);
    app->dialogs = furi_record_open(RECORD_DIALOGS);

    app->view_dispatcher = view_dispatcher_alloc();
    app->scene_manager = scene_manager_alloc(&widgets_tour_scene_handlers, app);
    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);
    view_dispatcher_set_custom_event_callback(app->view_dispatcher, custom_event_callback);
    view_dispatcher_set_navigation_event_callback(app->view_dispatcher, back_event_callback);
    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    app->submenu = submenu_alloc();
    view_dispatcher_add_view(app->view_dispatcher, WidgetsTourViewSubmenu, submenu_get_view(app->submenu));
    app->settings = variable_item_list_alloc();
    view_dispatcher_add_view(app->view_dispatcher, WidgetsTourViewSettings, variable_item_list_get_view(app->settings));
    app->keyboard = text_input_alloc();
    view_dispatcher_add_view(app->view_dispatcher, WidgetsTourViewKeyboard, text_input_get_view(app->keyboard));
    app->popup = popup_alloc();
    view_dispatcher_add_view(app->view_dispatcher, WidgetsTourViewPopup, popup_get_view(app->popup));
    app->dialog = dialog_ex_alloc();
    view_dispatcher_add_view(app->view_dispatcher, WidgetsTourViewDialog, dialog_ex_get_view(app->dialog));
    app->text_box = text_box_alloc();
    view_dispatcher_add_view(app->view_dispatcher, WidgetsTourViewText, text_box_get_view(app->text_box));
    app->widget = widget_alloc();
    view_dispatcher_add_view(app->view_dispatcher, WidgetsTourViewWidget, widget_get_view(app->widget));

    app->orbit = view_alloc();
    view_set_context(app->orbit, app);
    view_allocate_model(app->orbit, ViewModelTypeLocking, sizeof(OrbitModel));
    view_set_draw_callback(app->orbit, orbit_draw_with_animation);
    view_set_input_callback(app->orbit, orbit_input);
    app->orbit_animation = icon_animation_alloc(&A_orbit_16x16);
    orbit_animation_for_draw = app->orbit_animation;
    view_tie_icon_animation(app->orbit, app->orbit_animation);
    view_dispatcher_add_view(app->view_dispatcher, WidgetsTourViewOrbit, app->orbit);
    return app;
}

static void widgets_tour_free(WidgetsTour* app) {
    view_dispatcher_remove_view(app->view_dispatcher, WidgetsTourViewSubmenu);
    view_dispatcher_remove_view(app->view_dispatcher, WidgetsTourViewSettings);
    view_dispatcher_remove_view(app->view_dispatcher, WidgetsTourViewKeyboard);
    view_dispatcher_remove_view(app->view_dispatcher, WidgetsTourViewPopup);
    view_dispatcher_remove_view(app->view_dispatcher, WidgetsTourViewDialog);
    view_dispatcher_remove_view(app->view_dispatcher, WidgetsTourViewText);
    view_dispatcher_remove_view(app->view_dispatcher, WidgetsTourViewWidget);
    view_dispatcher_remove_view(app->view_dispatcher, WidgetsTourViewOrbit);
    submenu_free(app->submenu);
    variable_item_list_free(app->settings);
    text_input_free(app->keyboard);
    popup_free(app->popup);
    dialog_ex_free(app->dialog);
    text_box_free(app->text_box);
    widget_free(app->widget);
    icon_animation_free(app->orbit_animation);
    view_free(app->orbit);
    scene_manager_free(app->scene_manager);
    view_dispatcher_free(app->view_dispatcher);
    furi_record_close(RECORD_DIALOGS);
    furi_record_close(RECORD_NOTIFICATION);
    furi_record_close(RECORD_GUI);
    furi_string_free(app->popup_text);
    free(app);
}

int32_t widgets_tour_app(void* p) {
    UNUSED(p);
    WidgetsTour* app = widgets_tour_alloc();
    scene_manager_next_scene(app->scene_manager, WidgetsTourSceneMenu);
    view_dispatcher_run(app->view_dispatcher);
    widgets_tour_free(app);
    return 0;
}
