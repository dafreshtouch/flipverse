/*
 * Flippywood - emulator/sdk/notification/notification_messages.h
 *
 * Flippywood emulator: the notification sequences the app sends (LED, vibro, backlight).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <furi.h>

#define RECORD_NOTIFICATION "notification"

typedef struct NotificationApp NotificationApp;

typedef struct {
    int32_t id; // EmuNotify value, see emulator/src/host.h
} NotificationSequence;

void notification_message(NotificationApp* app, const NotificationSequence* sequence);

extern const NotificationSequence sequence_reset_rgb;
extern const NotificationSequence sequence_set_only_red_255;
extern const NotificationSequence sequence_set_only_green_255;
extern const NotificationSequence sequence_single_vibro;
extern const NotificationSequence sequence_display_backlight_enforce_on;
extern const NotificationSequence sequence_display_backlight_enforce_auto;
