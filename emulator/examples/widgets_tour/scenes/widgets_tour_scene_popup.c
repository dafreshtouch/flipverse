/*
 * Widgets Tour - scenes/widgets_tour_scene_popup.c
 *
 * A Popup that closes itself after three seconds.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "../widgets_tour.h"

static void popup_done(void* context) {
    WidgetsTour* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, WidgetsTourEventPopupDone);
}

void widgets_tour_scene_popup_on_enter(void* context) {
    WidgetsTour* app = context;
    popup_set_icon(app->popup, 6, 20, &I_planet_24x24);
    popup_set_header(app->popup, "Widgets Tour", 64, 4, AlignCenter, AlignTop);
    popup_set_text(app->popup, furi_string_get_cstr(app->popup_text), 36, 30, AlignLeft, AlignCenter);
    popup_set_timeout(app->popup, 3000);
    popup_set_context(app->popup, app);
    popup_set_callback(app->popup, popup_done);
    popup_enable_timeout(app->popup);
    notification_message(app->notifications, &sequence_blink_green_100);
    view_dispatcher_switch_to_view(app->view_dispatcher, WidgetsTourViewPopup);
}

bool widgets_tour_scene_popup_on_event(void* context, SceneManagerEvent event) {
    WidgetsTour* app = context;
    if(event.type == SceneManagerEventTypeCustom && event.event == WidgetsTourEventPopupDone) {
        scene_manager_search_and_switch_to_previous_scene(app->scene_manager, WidgetsTourSceneMenu);
        return true;
    }
    return false;
}

void widgets_tour_scene_popup_on_exit(void* context) {
    WidgetsTour* app = context;
    popup_reset(app->popup);
}
