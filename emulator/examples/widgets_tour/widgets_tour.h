/*
 * Widgets Tour - emulator/examples/widgets_tour/widgets_tour.h
 *
 * The app's state, shared by the scenes.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <dialogs/dialogs.h>
#include <furi.h>
#include <gui/gui.h>
#include <gui/modules/dialog_ex.h>
#include <gui/modules/popup.h>
#include <gui/modules/submenu.h>
#include <gui/modules/text_box.h>
#include <gui/modules/text_input.h>
#include <gui/modules/variable_item_list.h>
#include <gui/modules/widget.h>
#include <gui/scene_manager.h>
#include <gui/view_dispatcher.h>
#include <notification/notification_messages.h>
#include <storage/storage.h>

#include "scenes/widgets_tour_scene.h"
#include "widgets_tour_icons.h"

typedef enum {
    WidgetsTourViewSubmenu,
    WidgetsTourViewSettings,
    WidgetsTourViewKeyboard,
    WidgetsTourViewPopup,
    WidgetsTourViewDialog,
    WidgetsTourViewText,
    WidgetsTourViewWidget,
    WidgetsTourViewOrbit,
} WidgetsTourView;

typedef enum {
    WidgetsTourEventNameEntered = 100,
    WidgetsTourEventPopupDone,
    WidgetsTourEventDialogYes,
    WidgetsTourEventDialogNo,
    WidgetsTourEventWidgetLess,
    WidgetsTourEventWidgetMore,
} WidgetsTourEvent;

typedef struct {
    uint32_t angle;
} OrbitModel;

typedef struct {
    Gui* gui;
    NotificationApp* notifications;
    DialogsApp* dialogs;
    ViewDispatcher* view_dispatcher;
    SceneManager* scene_manager;
    Submenu* submenu;
    VariableItemList* settings;
    TextInput* keyboard;
    Popup* popup;
    DialogEx* dialog;
    TextBox* text_box;
    Widget* widget;
    View* orbit;
    IconAnimation* orbit_animation;

    char name[24];
    FuriString* popup_text;
    uint8_t speed;
    uint8_t led;
    bool sound;
    int32_t widget_value;
} WidgetsTour;
