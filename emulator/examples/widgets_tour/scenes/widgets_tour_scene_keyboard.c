/*
 * Widgets Tour - scenes/widgets_tour_scene_keyboard.c
 *
 * The on-screen keyboard (TextInput), then a greeting.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "../widgets_tour.h"

static void keyboard_done(void* context) {
    WidgetsTour* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, WidgetsTourEventNameEntered);
}

void widgets_tour_scene_keyboard_on_enter(void* context) {
    WidgetsTour* app = context;
    text_input_reset(app->keyboard);
    text_input_set_header_text(app->keyboard, "What is your name?");
    text_input_set_result_callback(app->keyboard, keyboard_done, app, app->name, sizeof(app->name), true);
    view_dispatcher_switch_to_view(app->view_dispatcher, WidgetsTourViewKeyboard);
}

bool widgets_tour_scene_keyboard_on_event(void* context, SceneManagerEvent event) {
    WidgetsTour* app = context;
    if(event.type == SceneManagerEventTypeCustom && event.event == WidgetsTourEventNameEntered) {
        furi_string_printf(app->popup_text, "Hello,\n%s!", app->name);
        scene_manager_next_scene(app->scene_manager, WidgetsTourScenePopup);
        return true;
    }
    return false;
}

void widgets_tour_scene_keyboard_on_exit(void* context) {
    WidgetsTour* app = context;
    text_input_reset(app->keyboard);
}
