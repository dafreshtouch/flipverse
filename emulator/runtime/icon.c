/*
 * Flipverse - emulator/runtime/icon.c
 *
 * Icons and animated icons. An animation advances one frame per 1/frame_rate s with a
 * timer and asks its view to redraw, like the firmware.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>

#include "icon_i.h"
#include "runtime.h"

uint16_t icon_get_width(const Icon* icon) {
    return icon ? icon->width : 0;
}

uint16_t icon_get_height(const Icon* icon) {
    return icon ? icon->height : 0;
}

const uint8_t* icon_get_data(const Icon* icon) {
    return icon && icon->frames ? icon->frames[0] : NULL;
}

uint32_t icon_get_frame_count(const Icon* icon) {
    return icon ? icon->frame_count : 0;
}

struct IconAnimation {
    const Icon* icon;
    uint8_t frame;
    bool animating;
    FuriTimer* timer;
    IconAnimationCallback callback;
    void* context;
};

static void icon_animation_timer(void* context) {
    IconAnimation* a = context;
    if(!a->animating || a->icon->frame_count == 0) return;
    a->frame = (uint8_t)((a->frame + 1) % a->icon->frame_count);
    if(a->callback) a->callback(a, a->context);
}

IconAnimation* icon_animation_alloc(const Icon* icon) {
    furi_check(icon);
    IconAnimation* a = calloc(1, sizeof(IconAnimation));
    a->icon = icon;
    a->timer = furi_timer_alloc(icon_animation_timer, FuriTimerTypePeriodic, a);
    return a;
}

void icon_animation_free(IconAnimation* a) {
    if(!a) return;
    icon_animation_stop(a);
    furi_timer_free(a->timer);
    free(a);
}

void icon_animation_set_update_callback(IconAnimation* a, IconAnimationCallback callback, void* context) {
    a->callback = callback;
    a->context = context;
}

uint8_t icon_animation_get_width(const IconAnimation* a) {
    return (uint8_t)a->icon->width;
}

uint8_t icon_animation_get_height(const IconAnimation* a) {
    return (uint8_t)a->icon->height;
}

void icon_animation_start(IconAnimation* a) {
    if(a->animating) return;
    a->animating = true;
    uint32_t rate = a->icon->frame_rate ? a->icon->frame_rate : 1;
    if(a->icon->frame_count > 1) furi_timer_start(a->timer, furi_ms_to_ticks(1000 / rate));
}

void icon_animation_stop(IconAnimation* a) {
    if(!a->animating) return;
    a->animating = false;
    furi_timer_stop(a->timer);
    a->frame = 0;
}

bool icon_animation_is_last_frame(const IconAnimation* a) {
    return a->icon->frame_count == 0 || a->frame + 1u == a->icon->frame_count;
}

const Icon* emu_icon_animation_icon(IconAnimation* a) {
    return a ? a->icon : NULL;
}

uint32_t emu_icon_animation_frame(IconAnimation* a) {
    return a ? a->frame : 0;
}
