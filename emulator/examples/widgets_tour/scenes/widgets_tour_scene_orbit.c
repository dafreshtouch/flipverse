/*
 * Widgets Tour - scenes/widgets_tour_scene_orbit.c
 *
 * A custom View: its own model, draw and input callbacks, and an animated icon.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "../widgets_tour.h"

void widgets_tour_scene_orbit_on_enter(void* context) {
    WidgetsTour* app = context;
    icon_animation_start(app->orbit_animation);
    view_dispatcher_switch_to_view(app->view_dispatcher, WidgetsTourViewOrbit);
}

bool widgets_tour_scene_orbit_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void widgets_tour_scene_orbit_on_exit(void* context) {
    WidgetsTour* app = context;
    icon_animation_stop(app->orbit_animation);
}
