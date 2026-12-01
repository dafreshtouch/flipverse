/*
 * Widgets Tour - scenes/widgets_tour_scene_settings.c
 *
 * A VariableItemList: each row has values changed with Left and Right.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "../widgets_tour.h"

static const char* const speed_names[] = {"Slow", "Normal", "Fast"};
static const char* const led_names[] = {"Off", "Red", "Green", "Blue"};
static const NotificationSequence* const led_sequences[] = {
    &sequence_reset_rgb, &sequence_set_only_red_255, &sequence_set_only_green_255, &sequence_set_only_blue_255};

static void speed_changed(VariableItem* item) {
    WidgetsTour* app = variable_item_get_context(item);
    app->speed = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, speed_names[app->speed]);
}

static void sound_changed(VariableItem* item) {
    WidgetsTour* app = variable_item_get_context(item);
    app->sound = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, app->sound ? "On" : "Off");
    if(app->sound) notification_message(app->notifications, &sequence_success);
}

static void led_changed(VariableItem* item) {
    WidgetsTour* app = variable_item_get_context(item);
    app->led = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, led_names[app->led]);
    notification_message(app->notifications, led_sequences[app->led]);
}

void widgets_tour_scene_settings_on_enter(void* context) {
    WidgetsTour* app = context;
    VariableItemList* list = app->settings;
    VariableItem* item = variable_item_list_add(list, "Speed", COUNT_OF(speed_names), speed_changed, app);
    variable_item_set_current_value_index(item, app->speed);
    variable_item_set_current_value_text(item, speed_names[app->speed]);
    item = variable_item_list_add(list, "Sound", 2, sound_changed, app);
    variable_item_set_current_value_index(item, app->sound);
    variable_item_set_current_value_text(item, app->sound ? "On" : "Off");
    item = variable_item_list_add(list, "LED", COUNT_OF(led_names), led_changed, app);
    variable_item_set_current_value_index(item, app->led);
    variable_item_set_current_value_text(item, led_names[app->led]);
    // Pas de ligne verrouillee (variable_item_set_locked) : le firmware officiel ne l'a pas,
    // seuls Momentum et Unleashed l'ajoutent, et l'exemple doit compiler partout
    view_dispatcher_switch_to_view(app->view_dispatcher, WidgetsTourViewSettings);
}

bool widgets_tour_scene_settings_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void widgets_tour_scene_settings_on_exit(void* context) {
    WidgetsTour* app = context;
    variable_item_list_reset(app->settings);
    notification_message(app->notifications, &sequence_reset_rgb);
}
