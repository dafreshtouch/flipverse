/*
 * Flipverse - emulator/runtime/notification.c
 *
 * Notification service: plays sequences of messages (LED, vibration, speaker notes,
 * delays, backlight) in its own thread, then undoes what the sequence changed unless it
 * ends with message_do_not_reset, like the firmware. Same messages and sequences.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>

#include <notification/notification_messages.h>

#include "runtime.h"

/* ---------- Messages ---------- */

#define MSG(t)        {.type = NotificationMessageType##t}
#define LED(t, v)     {.type = NotificationMessageTypeLed##t, .data.led.value = (v)}
#define DELAY(ms)     {.type = NotificationMessageTypeDelay, .data.delay.length = (ms)}
#define NOTE(f)       {.type = NotificationMessageTypeSoundOn, .data.sound = {.frequency = (f), .volume = 1.0f}}
#define BLINK(on, p)  {.type = NotificationMessageTypeLedBlinkStart, .data.led_blink = {.on_time = (on), .period = (p)}}
#define BCOLOR(c)     {.type = NotificationMessageTypeLedBlinkColor, .data.led_blink.color = (c)}

const NotificationMessage message_display_backlight_on = LED(DisplayBacklight, 255);
const NotificationMessage message_display_backlight_off = LED(DisplayBacklight, 0);
const NotificationMessage message_display_backlight_enforce_on = LED(DisplayBacklightEnforceOn, 255);
const NotificationMessage message_display_backlight_enforce_auto = LED(DisplayBacklightEnforceAuto, 0);
const NotificationMessage message_red_255 = LED(Red, 255);
const NotificationMessage message_green_255 = LED(Green, 255);
const NotificationMessage message_blue_255 = LED(Blue, 255);
const NotificationMessage message_red_0 = LED(Red, 0);
const NotificationMessage message_green_0 = LED(Green, 0);
const NotificationMessage message_blue_0 = LED(Blue, 0);
const NotificationMessage message_blink_start_10 = BLINK(10, 100);
const NotificationMessage message_blink_start_100 = BLINK(100, 1000);
const NotificationMessage message_blink_stop = MSG(LedBlinkStop);
const NotificationMessage message_blink_set_color_red = BCOLOR(LightRed);
const NotificationMessage message_blink_set_color_green = BCOLOR(LightGreen);
const NotificationMessage message_blink_set_color_blue = BCOLOR(LightBlue);
const NotificationMessage message_blink_set_color_cyan = BCOLOR(LightGreen | LightBlue);
const NotificationMessage message_blink_set_color_magenta = BCOLOR(LightRed | LightBlue);
const NotificationMessage message_blink_set_color_yellow = BCOLOR(LightRed | LightGreen);
const NotificationMessage message_blink_set_color_white = BCOLOR(LightRed | LightGreen | LightBlue);
const NotificationMessage message_delay_1 = DELAY(1);
const NotificationMessage message_delay_10 = DELAY(10);
const NotificationMessage message_delay_25 = DELAY(25);
const NotificationMessage message_delay_50 = DELAY(50);
const NotificationMessage message_delay_100 = DELAY(100);
const NotificationMessage message_delay_250 = DELAY(250);
const NotificationMessage message_delay_500 = DELAY(500);
const NotificationMessage message_delay_1000 = DELAY(1000);
const NotificationMessage message_sound_off = MSG(SoundOff);
const NotificationMessage message_vibro_on = {.type = NotificationMessageTypeVibro, .data.vibro.on = true};
const NotificationMessage message_vibro_off = {.type = NotificationMessageTypeVibro, .data.vibro.on = false};
const NotificationMessage message_do_not_reset = MSG(DoNotReset);
const NotificationMessage message_force_speaker_volume_setting_1f = {
    .type = NotificationMessageTypeForceSpeakerVolumeSetting, .data.forced_settings.speaker_volume = 1.0f};
const NotificationMessage message_force_vibro_setting_on = {
    .type = NotificationMessageTypeForceVibroSetting, .data.forced_settings.vibro = true};
const NotificationMessage message_force_vibro_setting_off = {
    .type = NotificationMessageTypeForceVibroSetting, .data.forced_settings.vibro = false};
const NotificationMessage message_force_display_brightness_setting_1f = {
    .type = NotificationMessageTypeForceDisplayBrightnessSetting, .data.forced_settings.display_brightness = 1.0f};
const NotificationMessage message_lcd_contrast_update = MSG(LcdContrastUpdate);

#include "notes.inc"

/* ---------- Sequences ---------- */

const NotificationSequence sequence_reset_red = {&message_red_0, NULL};
const NotificationSequence sequence_reset_green = {&message_green_0, NULL};
const NotificationSequence sequence_reset_blue = {&message_blue_0, NULL};
const NotificationSequence sequence_reset_rgb = {&message_red_0, &message_blue_0, &message_green_0, NULL};
const NotificationSequence sequence_reset_display = {&message_display_backlight_off, NULL};
const NotificationSequence sequence_reset_sound = {&message_sound_off, NULL};
const NotificationSequence sequence_reset_vibro = {&message_vibro_off, NULL};
const NotificationSequence sequence_set_vibro_on = {&message_vibro_on, &message_do_not_reset, NULL};
const NotificationSequence sequence_display_backlight_on = {&message_display_backlight_on, NULL};
const NotificationSequence sequence_display_backlight_off = {&message_display_backlight_off, NULL};
const NotificationSequence sequence_display_backlight_off_delay_1000 = {&message_delay_1000, &message_display_backlight_off, NULL};
const NotificationSequence sequence_display_backlight_enforce_on = {&message_display_backlight_enforce_on, NULL};
const NotificationSequence sequence_display_backlight_enforce_auto = {&message_display_backlight_enforce_auto, NULL};
const NotificationSequence sequence_charging = {&message_red_255, &message_green_0, &message_blue_0, NULL};
const NotificationSequence sequence_charged = {&message_green_255, &message_red_0, &message_blue_0, NULL};
const NotificationSequence sequence_not_charging = {&message_red_0, &message_green_0, &message_blue_0, NULL};
const NotificationSequence sequence_set_only_red_255 = {&message_red_255, &message_green_0, &message_blue_0, &message_do_not_reset, NULL};
const NotificationSequence sequence_set_only_green_255 = {&message_red_0, &message_green_255, &message_blue_0, &message_do_not_reset, NULL};
const NotificationSequence sequence_set_only_blue_255 = {&message_red_0, &message_green_0, &message_blue_255, &message_do_not_reset, NULL};
const NotificationSequence sequence_set_red_255 = {&message_red_255, &message_do_not_reset, NULL};
const NotificationSequence sequence_set_green_255 = {&message_green_255, &message_do_not_reset, NULL};
const NotificationSequence sequence_set_blue_255 = {&message_blue_255, &message_do_not_reset, NULL};
const NotificationSequence sequence_solid_yellow = {&message_red_255, &message_green_255, &message_blue_0, &message_do_not_reset, NULL};
const NotificationSequence sequence_blink_blue_10 = {&message_blue_255, &message_delay_10, NULL};
const NotificationSequence sequence_blink_red_10 = {&message_red_255, &message_delay_10, NULL};
const NotificationSequence sequence_blink_green_10 = {&message_green_255, &message_delay_10, NULL};
const NotificationSequence sequence_blink_yellow_10 = {&message_red_255, &message_green_255, &message_delay_10, NULL};
const NotificationSequence sequence_blink_cyan_10 = {&message_green_255, &message_blue_255, &message_delay_10, NULL};
const NotificationSequence sequence_blink_magenta_10 = {&message_red_255, &message_blue_255, &message_delay_10, NULL};
const NotificationSequence sequence_blink_red_100 = {&message_red_255, &message_delay_100, NULL};
const NotificationSequence sequence_blink_green_100 = {&message_green_255, &message_delay_100, NULL};
const NotificationSequence sequence_blink_blue_100 = {&message_blue_255, &message_delay_100, NULL};
const NotificationSequence sequence_blink_yellow_100 = {&message_red_255, &message_green_255, &message_delay_100, NULL};
const NotificationSequence sequence_blink_cyan_100 = {&message_green_255, &message_blue_255, &message_delay_100, NULL};
const NotificationSequence sequence_blink_magenta_100 = {&message_red_255, &message_blue_255, &message_delay_100, NULL};
const NotificationSequence sequence_blink_white_100 = {&message_red_255, &message_green_255, &message_blue_255, &message_delay_100, NULL};
const NotificationSequence sequence_blink_start_blue = {&message_blink_start_10, &message_blink_set_color_blue, &message_do_not_reset, NULL};
const NotificationSequence sequence_blink_start_red = {&message_blink_start_10, &message_blink_set_color_red, &message_do_not_reset, NULL};
const NotificationSequence sequence_blink_start_green = {&message_blink_start_10, &message_blink_set_color_green, &message_do_not_reset, NULL};
const NotificationSequence sequence_blink_start_yellow = {&message_blink_start_10, &message_blink_set_color_yellow, &message_do_not_reset, NULL};
const NotificationSequence sequence_blink_start_cyan = {&message_blink_start_10, &message_blink_set_color_cyan, &message_do_not_reset, NULL};
const NotificationSequence sequence_blink_start_magenta = {&message_blink_start_10, &message_blink_set_color_magenta, &message_do_not_reset, NULL};
const NotificationSequence sequence_blink_stop = {&message_blink_stop, NULL};
const NotificationSequence sequence_single_vibro = {&message_vibro_on, &message_delay_100, NULL};
const NotificationSequence sequence_double_vibro = {
    &message_vibro_on, &message_delay_100, &message_vibro_off, &message_delay_100, &message_vibro_on, &message_delay_100, NULL};
const NotificationSequence sequence_success = {
    &message_display_backlight_on, &message_green_255, &message_vibro_on, &message_note_c5, &message_delay_50,
    &message_vibro_off, &message_note_e5, &message_delay_50, &message_note_g5, &message_delay_50,
    &message_note_c6, &message_delay_50, &message_sound_off, NULL};
const NotificationSequence sequence_semi_success = {
    &message_display_backlight_on, &message_green_255, &message_vibro_on, &message_note_c5, &message_delay_50,
    &message_vibro_off, &message_note_e5, &message_delay_50, &message_sound_off, NULL};
const NotificationSequence sequence_error = {
    &message_display_backlight_on, &message_red_255, &message_vibro_on, &message_note_c5, &message_delay_100,
    &message_vibro_off, &message_sound_off, &message_delay_10, &message_note_c5, &message_delay_100,
    &message_sound_off, NULL};
const NotificationSequence sequence_audiovisual_alert = {
    &message_force_speaker_volume_setting_1f, &message_force_vibro_setting_on,
    &message_force_display_brightness_setting_1f, &message_vibro_on, &message_display_backlight_on,
    &message_note_c7, &message_delay_250, &message_display_backlight_off, &message_note_c4, &message_delay_250,
    &message_display_backlight_on, &message_note_c7, &message_delay_250, &message_display_backlight_off,
    &message_note_c4, &message_delay_250, &message_display_backlight_on, &message_note_c7, &message_delay_250,
    &message_display_backlight_off, &message_note_c4, &message_delay_250, &message_sound_off, &message_vibro_off,
    NULL};
const NotificationSequence sequence_lcd_contrast_update = {&message_lcd_contrast_update, NULL};
const NotificationSequence sequence_empty = {NULL};

/* ---------- Service ---------- */

struct NotificationApp {
    FuriMessageQueue* queue;
    uint8_t led[3];       // couleur affichee
    uint8_t led_base[3];  // couleur gardee (message_do_not_reset)
    bool vibro;
    bool backlight;
    bool backlight_enforced;
    uint16_t blink_on;
    uint16_t blink_period;
    uint32_t blink_color;
};

typedef struct {
    const NotificationSequence* sequence;
    FuriSemaphore* done;
} NotificationQueued;

static NotificationApp* notification_instance;

static void led_apply(NotificationApp* app) {
    host_led(app->led[0], app->led[1], app->led[2]);
}

static void play(NotificationApp* app, const NotificationSequence* sequence) {
    bool reset = true;
    bool led_changed[3] = {false, false, false};
    bool vibro_changed = false, sound_changed = false, backlight_changed = false;
    for(const NotificationMessage* const* m = *sequence; *m; m++) {
        const NotificationMessage* msg = *m;
        switch(msg->type) {
        case NotificationMessageTypeLedRed:
        case NotificationMessageTypeLedGreen:
        case NotificationMessageTypeLedBlue: {
            int i = msg->type - NotificationMessageTypeLedRed;
            app->led[i] = msg->data.led.value;
            led_changed[i] = true;
            led_apply(app);
            break;
        }
        case NotificationMessageTypeLedBlinkStart:
            app->blink_on = msg->data.led_blink.on_time;
            app->blink_period = msg->data.led_blink.period;
            break;
        case NotificationMessageTypeLedBlinkColor:
            app->blink_color = msg->data.led_blink.color;
            // Clignotement simplifie : la couleur reste allumee
            app->led[0] = (app->blink_color & LightRed) ? 255 : 0;
            app->led[1] = (app->blink_color & LightGreen) ? 255 : 0;
            app->led[2] = (app->blink_color & LightBlue) ? 255 : 0;
            led_changed[0] = led_changed[1] = led_changed[2] = true;
            led_apply(app);
            break;
        case NotificationMessageTypeLedBlinkStop:
            app->blink_color = 0;
            app->led[0] = app->led[1] = app->led[2] = 0;
            led_changed[0] = led_changed[1] = led_changed[2] = true;
            led_apply(app);
            break;
        case NotificationMessageTypeVibro:
            app->vibro = msg->data.vibro.on;
            vibro_changed = true;
            host_vibro(app->vibro);
            break;
        case NotificationMessageTypeSoundOn:
            if(furi_hal_speaker_is_mine() || furi_hal_speaker_acquire(0)) {
                furi_hal_speaker_start(msg->data.sound.frequency, msg->data.sound.volume);
                sound_changed = true;
            }
            break;
        case NotificationMessageTypeSoundOff:
            if(furi_hal_speaker_is_mine()) furi_hal_speaker_release();
            break;
        case NotificationMessageTypeDelay:
            furi_delay_ms(msg->data.delay.length);
            break;
        case NotificationMessageTypeLedDisplayBacklight:
            app->backlight = msg->data.led.value > 0 || app->backlight_enforced;
            backlight_changed = true;
            host_backlight(app->backlight);
            break;
        case NotificationMessageTypeLedDisplayBacklightEnforceOn:
            app->backlight_enforced = true;
            app->backlight = true;
            host_backlight(1);
            break;
        case NotificationMessageTypeLedDisplayBacklightEnforceAuto:
            app->backlight_enforced = false;
            break;
        case NotificationMessageTypeDoNotReset:
            reset = false;
            break;
        default:
            break; // reglages forces, contraste : sans effet ici
        }
    }
    if(reset) {
        bool any_led = false;
        for(int i = 0; i < 3; i++) {
            if(led_changed[i]) {
                app->led[i] = app->led_base[i];
                any_led = true;
            }
        }
        if(any_led) led_apply(app);
        if(vibro_changed && app->vibro) {
            app->vibro = false;
            host_vibro(0);
        }
        if(sound_changed && furi_hal_speaker_is_mine()) furi_hal_speaker_release();
        UNUSED(backlight_changed);
    } else {
        for(int i = 0; i < 3; i++) app->led_base[i] = app->led[i];
    }
}

static int32_t notification_service(void* context) {
    NotificationApp* app = context;
    for(;;) {
        NotificationQueued item;
        if(furi_message_queue_get(app->queue, &item, FuriWaitForever) != FuriStatusOk) continue;
        play(app, item.sequence);
        if(item.done) furi_semaphore_release(item.done);
    }
    return 0;
}

static void backlight_on_input(const void* message, void* context) {
    UNUSED(message);
    NotificationApp* app = context;
    if(!app->backlight) {
        app->backlight = true;
        host_backlight(1);
    }
}

void emu_notification_service_start(void) {
    NotificationApp* app = calloc(1, sizeof(NotificationApp));
    app->queue = furi_message_queue_alloc(16, sizeof(NotificationQueued));
    app->backlight = true;
    notification_instance = app;
    emu_thread_spawn("NotificationSrv", 1536, notification_service, app);
    furi_pubsub_subscribe(emu_input_pubsub(), backlight_on_input, app);
    furi_record_create(RECORD_NOTIFICATION, app);
}

void* emu_notification_record(void) {
    return notification_instance;
}

void notification_message(NotificationApp* app, const NotificationSequence* sequence) {
    if(!app || !sequence) return;
    NotificationQueued item = {.sequence = sequence, .done = NULL};
    furi_message_queue_put(app->queue, &item, FuriWaitForever);
}

void notification_internal_message(NotificationApp* app, const NotificationSequence* sequence) {
    notification_message(app, sequence);
}

void notification_message_block(NotificationApp* app, const NotificationSequence* sequence) {
    if(!app || !sequence) return;
    if(!emu_in_thread()) {
        notification_message(app, sequence);
        return;
    }
    FuriSemaphore* done = furi_semaphore_alloc(1, 0);
    NotificationQueued item = {.sequence = sequence, .done = done};
    furi_message_queue_put(app->queue, &item, FuriWaitForever);
    furi_semaphore_acquire(done, FuriWaitForever);
    furi_semaphore_free(done);
}

void notification_internal_message_block(NotificationApp* app, const NotificationSequence* sequence) {
    notification_message_block(app, sequence);
}
