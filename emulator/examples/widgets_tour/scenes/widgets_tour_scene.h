/*
 * Widgets Tour - scenes/widgets_tour_scene.h
 *
 * The scene list, generated from widgets_tour_scene_config.h like the firmware apps do.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gui/scene_manager.h>

#define ADD_SCENE(prefix, name, id) WidgetsTourScene##id,
typedef enum {
#include "widgets_tour_scene_config.h"
    WidgetsTourSceneNum,
} WidgetsTourScene;
#undef ADD_SCENE

extern const SceneManagerHandlers widgets_tour_scene_handlers;

#define ADD_SCENE(prefix, name, id) void prefix##_scene_##name##_on_enter(void*);
#include "widgets_tour_scene_config.h"
#undef ADD_SCENE

#define ADD_SCENE(prefix, name, id) bool prefix##_scene_##name##_on_event(void* context, SceneManagerEvent event);
#include "widgets_tour_scene_config.h"
#undef ADD_SCENE

#define ADD_SCENE(prefix, name, id) void prefix##_scene_##name##_on_exit(void* context);
#include "widgets_tour_scene_config.h"
#undef ADD_SCENE
