/*
 * Widgets Tour - scenes/widgets_tour_scene_menu.c
 *
 * The main menu: a Submenu that remembers the last item.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "../widgets_tour.h"

enum {
    MenuSettings,
    MenuKeyboard,
    MenuDialog,
    MenuText,
    MenuWidget,
    MenuOrbit,
    MenuFiles,
    MenuAbout,
};

static void menu_callback(void* context, uint32_t index) {
    WidgetsTour* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void widgets_tour_scene_menu_on_enter(void* context) {
    WidgetsTour* app = context;
    submenu_reset(app->submenu);
    submenu_set_header(app->submenu, "Widgets Tour");
    submenu_add_item(app->submenu, "Settings list", MenuSettings, menu_callback, app);
    submenu_add_item(app->submenu, "Keyboard", MenuKeyboard, menu_callback, app);
    submenu_add_item(app->submenu, "Dialog", MenuDialog, menu_callback, app);
    submenu_add_item(app->submenu, "Text box", MenuText, menu_callback, app);
    submenu_add_item(app->submenu, "Widget", MenuWidget, menu_callback, app);
    submenu_add_item(app->submenu, "Custom view", MenuOrbit, menu_callback, app);
    submenu_add_item(app->submenu, "File browser", MenuFiles, menu_callback, app);
    submenu_add_item(app->submenu, "About", MenuAbout, menu_callback, app);
    submenu_set_selected_item(app->submenu, scene_manager_get_scene_state(app->scene_manager, WidgetsTourSceneMenu));
    view_dispatcher_switch_to_view(app->view_dispatcher, WidgetsTourViewSubmenu);
}

static void show_about(WidgetsTour* app) {
    DialogMessage* message = dialog_message_alloc();
    dialog_message_set_header(message, "Widgets Tour", 64, 2, AlignCenter, AlignTop);
    dialog_message_set_icon(message, &I_planet_24x24, 4, 18);
    dialog_message_set_text(message, "The SDK modules,\none scene each.", 32, 22, AlignLeft, AlignTop);
    dialog_message_set_buttons(message, NULL, "OK", NULL);
    dialog_message_show(app->dialogs, message);
    dialog_message_free(message);
}

static void browse_files(WidgetsTour* app) {
    DialogsFileBrowserOptions options;
    dialog_file_browser_set_basic_options(&options, "*", NULL);
    options.base_path = EXT_PATH("");
    FuriString* path = furi_string_alloc_set_str(EXT_PATH(""));
    if(dialog_file_browser_show(app->dialogs, path, path, &options)) {
        furi_string_printf(app->popup_text, "You picked\n%s", furi_string_get_cstr(path));
        scene_manager_next_scene(app->scene_manager, WidgetsTourScenePopup);
    }
    furi_string_free(path);
}

bool widgets_tour_scene_menu_on_event(void* context, SceneManagerEvent event) {
    WidgetsTour* app = context;
    if(event.type != SceneManagerEventTypeCustom) return false;
    scene_manager_set_scene_state(app->scene_manager, WidgetsTourSceneMenu, event.event);
    switch(event.event) {
    case MenuSettings:
        scene_manager_next_scene(app->scene_manager, WidgetsTourSceneSettings);
        break;
    case MenuKeyboard:
        scene_manager_next_scene(app->scene_manager, WidgetsTourSceneKeyboard);
        break;
    case MenuDialog:
        scene_manager_next_scene(app->scene_manager, WidgetsTourSceneDialog);
        break;
    case MenuText:
        scene_manager_next_scene(app->scene_manager, WidgetsTourSceneText);
        break;
    case MenuWidget:
        scene_manager_next_scene(app->scene_manager, WidgetsTourSceneWidget);
        break;
    case MenuOrbit:
        scene_manager_next_scene(app->scene_manager, WidgetsTourSceneOrbit);
        break;
    case MenuFiles:
        browse_files(app);
        break;
    case MenuAbout:
        show_about(app);
        break;
    default:
        return false;
    }
    return true;
}

void widgets_tour_scene_menu_on_exit(void* context) {
    WidgetsTour* app = context;
    submenu_reset(app->submenu);
}
