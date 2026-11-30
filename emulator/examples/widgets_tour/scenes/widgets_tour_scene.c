/*
 * Widgets Tour - scenes/widgets_tour_scene.c
 *
 * Handler tables for the SceneManager.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "widgets_tour_scene.h"

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_enter,
void (*const widgets_tour_on_enter_handlers[])(void*) = {
#include "widgets_tour_scene_config.h"
};
#undef ADD_SCENE

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_event,
bool (*const widgets_tour_on_event_handlers[])(void* context, SceneManagerEvent event) = {
#include "widgets_tour_scene_config.h"
};
#undef ADD_SCENE

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_exit,
void (*const widgets_tour_on_exit_handlers[])(void* context) = {
#include "widgets_tour_scene_config.h"
};
#undef ADD_SCENE

const SceneManagerHandlers widgets_tour_scene_handlers = {
    .on_enter_handlers = widgets_tour_on_enter_handlers,
    .on_event_handlers = widgets_tour_on_event_handlers,
    .on_exit_handlers = widgets_tour_on_exit_handlers,
    .scene_num = WidgetsTourSceneNum,
};
