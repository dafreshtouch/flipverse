/*
 * Widgets Tour - scenes/widgets_tour_scene_widget.c
 *
 * A Widget built from elements, rebuilt when a button changes the value.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "../widgets_tour.h"

#include <stdio.h>

static void widget_button(GuiButtonType button, InputType type, void* context) {
    WidgetsTour* app = context;
    if(type != InputTypeShort) return;
    view_dispatcher_send_custom_event(
        app->view_dispatcher, button == GuiButtonTypeLeft ? WidgetsTourEventWidgetLess : WidgetsTourEventWidgetMore);
}

static void widget_build(WidgetsTour* app) {
    widget_reset(app->widget);
    widget_add_frame_element(app->widget, 0, 0, 128, 51, 3);
    widget_add_icon_element(app->widget, 4, 4, &I_planet_24x24);
    widget_add_string_element(app->widget, 32, 6, AlignLeft, AlignTop, FontPrimary, "Widget");
    widget_add_string_multiline_element(app->widget, 32, 18, AlignLeft, AlignTop, FontSecondary, "Strings, icons,\nframes, buttons");
    char value[16];
    snprintf(value, sizeof(value), "%ld", (long)app->widget_value);
    widget_add_string_element(app->widget, 108, 30, AlignCenter, AlignCenter, FontBigNumbers, value);
    widget_add_button_element(app->widget, GuiButtonTypeLeft, "Less", widget_button, app);
    widget_add_button_element(app->widget, GuiButtonTypeRight, "More", widget_button, app);
}

void widgets_tour_scene_widget_on_enter(void* context) {
    WidgetsTour* app = context;
    widget_build(app);
    view_dispatcher_switch_to_view(app->view_dispatcher, WidgetsTourViewWidget);
}

bool widgets_tour_scene_widget_on_event(void* context, SceneManagerEvent event) {
    WidgetsTour* app = context;
    if(event.type != SceneManagerEventTypeCustom) return false;
    if(event.event == WidgetsTourEventWidgetLess) app->widget_value--;
    else if(event.event == WidgetsTourEventWidgetMore) app->widget_value++;
    else return false;
    widget_build(app);
    return true;
}

void widgets_tour_scene_widget_on_exit(void* context) {
    WidgetsTour* app = context;
    widget_reset(app->widget);
}
