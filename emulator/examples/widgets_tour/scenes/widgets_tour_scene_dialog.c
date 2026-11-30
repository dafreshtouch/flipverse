/*
 * Widgets Tour - scenes/widgets_tour_scene_dialog.c
 *
 * A DialogEx with two buttons.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "../widgets_tour.h"

static void dialog_result(DialogExResult result, void* context) {
    WidgetsTour* app = context;
    if(result == DialogExResultRight) view_dispatcher_send_custom_event(app->view_dispatcher, WidgetsTourEventDialogYes);
    if(result == DialogExResultLeft) view_dispatcher_send_custom_event(app->view_dispatcher, WidgetsTourEventDialogNo);
}

void widgets_tour_scene_dialog_on_enter(void* context) {
    WidgetsTour* app = context;
    dialog_ex_set_header(app->dialog, "Launch?", 64, 4, AlignCenter, AlignTop);
    dialog_ex_set_text(app->dialog, "Start the\ncountdown now?", 64, 26, AlignCenter, AlignCenter);
    dialog_ex_set_left_button_text(app->dialog, "No");
    dialog_ex_set_right_button_text(app->dialog, "Yes");
    dialog_ex_set_result_callback(app->dialog, dialog_result);
    dialog_ex_set_context(app->dialog, app);
    view_dispatcher_switch_to_view(app->view_dispatcher, WidgetsTourViewDialog);
}

bool widgets_tour_scene_dialog_on_event(void* context, SceneManagerEvent event) {
    WidgetsTour* app = context;
    if(event.type != SceneManagerEventTypeCustom) return false;
    if(event.event == WidgetsTourEventDialogYes) {
        notification_message(app->notifications, &sequence_success);
        furi_string_set_str(app->popup_text, "Lift-off!\n3, 2, 1...");
        scene_manager_next_scene(app->scene_manager, WidgetsTourScenePopup);
        return true;
    }
    if(event.event == WidgetsTourEventDialogNo) {
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }
    return false;
}

void widgets_tour_scene_dialog_on_exit(void* context) {
    WidgetsTour* app = context;
    dialog_ex_reset(app->dialog);
}
