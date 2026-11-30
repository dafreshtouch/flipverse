/*
 * Widgets Tour - scenes/widgets_tour_scene_text.c
 *
 * A TextBox: long text, wrapped and scrolled with Up and Down.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "../widgets_tour.h"

static const char text[] =
    "This text box wraps long lines and scrolls with Up and Down.\n\n"
    "The Flipverse emulator runs the same C code as the Flipper: threads, queues, "
    "timers, the GUI and its modules, notifications and the SD card.\n\n"
    "Edit the app, save, and the page reloads it.";

void widgets_tour_scene_text_on_enter(void* context) {
    WidgetsTour* app = context;
    text_box_set_font(app->text_box, TextBoxFontText);
    text_box_set_text(app->text_box, text);
    view_dispatcher_switch_to_view(app->view_dispatcher, WidgetsTourViewText);
}

bool widgets_tour_scene_text_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void widgets_tour_scene_text_on_exit(void* context) {
    WidgetsTour* app = context;
    text_box_reset(app->text_box);
}
