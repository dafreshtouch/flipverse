/*
 * Flipverse - emulator/sdk/notification/notification.h
 *
 * Notification service: sequences of messages for the LED, vibration motor, speaker and\n * backlight, played by the notification thread like on the Flipper.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <furi.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RECORD_NOTIFICATION "notification"

typedef struct NotificationApp NotificationApp;

typedef struct {
    float frequency;
    float volume;
} NotificationMessageDataSound;

typedef struct {
    uint8_t value;
} NotificationMessageDataLed;

typedef struct {
    bool on;
} NotificationMessageDataVibro;

typedef struct {
    uint32_t length;
} NotificationMessageDataDelay;

typedef struct {
    float speaker_volume;
    bool vibro;
    float display_brightness;
} NotificationMessageDataForcedSettings;

typedef struct {
    uint16_t on_time;
    uint16_t period;
    uint32_t color; /* Light bits */
} NotificationMessageDataLedBlink;

typedef union {
    NotificationMessageDataSound sound;
    NotificationMessageDataLed led;
    NotificationMessageDataLedBlink led_blink;
    NotificationMessageDataVibro vibro;
    NotificationMessageDataDelay delay;
    NotificationMessageDataForcedSettings forced_settings;
} NotificationMessageData;

typedef enum {
    NotificationMessageTypeVibro,
    NotificationMessageTypeSoundOn,
    NotificationMessageTypeSoundOff,
    NotificationMessageTypeLedRed,
    NotificationMessageTypeLedGreen,
    NotificationMessageTypeLedBlue,
    NotificationMessageTypeLedBlinkStart,
    NotificationMessageTypeLedBlinkStop,
    NotificationMessageTypeLedBlinkColor,
    NotificationMessageTypeDelay,
    NotificationMessageTypeLedDisplayBacklight,
    NotificationMessageTypeLedDisplayBacklightEnforceOn,
    NotificationMessageTypeLedDisplayBacklightEnforceAuto,
    NotificationMessageTypeDoNotReset,
    NotificationMessageTypeForceSpeakerVolumeSetting,
    NotificationMessageTypeForceVibroSetting,
    NotificationMessageTypeForceDisplayBrightnessSetting,
    NotificationMessageTypeLedBrightnessSettingApply,
    NotificationMessageTypeLcdContrastUpdate,
} NotificationMessageType;

typedef struct {
    NotificationMessageType type;
    NotificationMessageData data;
} NotificationMessage;

typedef const NotificationMessage* NotificationSequence[];

void notification_message(NotificationApp* app, const NotificationSequence* sequence);
void notification_message_block(NotificationApp* app, const NotificationSequence* sequence);
void notification_internal_message(NotificationApp* app, const NotificationSequence* sequence);
void notification_internal_message_block(NotificationApp* app, const NotificationSequence* sequence);

#ifdef __cplusplus
}
#endif
