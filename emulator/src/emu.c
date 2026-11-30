/*
 * Flipverse - emulator/src/emu.c
 *
 * Emulator entry points. This file includes the app's real main.c, so the
 * emulator uses the same settings, SD card files, sound and LED code as the
 * Flipper. Only the event loop of hh_main() is replaced: the host calls
 * emu_tick() every 50 ms, emu_input() on each key event and emu_draw() to
 * get the screen.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "main.c"

#include "host.h"

static Platform* emu_platform;
static Canvas* emu_canvas;

/* Same steps as the start of hh_main(), without the GUI thread and timer */
EMU_EXPORT(emu_start) void emu_start(void) {
    if(emu_platform) return;
    Platform* p = malloc(sizeof(Platform));
    memset(p, 0, sizeof(Platform));
    hh_init(&p->app);
    srand(furi_hal_random_get());
    migrate_old_data();
    settings_load(&p->app);
    load_custom_lines(&p->app);
    p->notifications = furi_record_open(RECORD_NOTIFICATION);
    notification_message(p->notifications, &sequence_display_backlight_enforce_on);
    if(!emu_canvas) emu_canvas = emu_canvas_init();
    emu_platform = p;
}

/* Same steps as the end of hh_main() */
EMU_EXPORT(emu_stop) void emu_stop(void) {
    Platform* p = emu_platform;
    if(!p) return;
    hh_beep_stop(&p->app);
    if(p->deck) deck_stop(p->deck);
    settings_save(&p->app);
    notification_message(p->notifications, &sequence_reset_rgb);
    notification_message(p->notifications, &sequence_display_backlight_enforce_auto);
    free(p);
    emu_platform = NULL;
}

EMU_EXPORT(emu_running) int32_t emu_running(void) {
    return emu_platform != NULL;
}

/* One timer event (HH_TICK_MS) */
EMU_EXPORT(emu_tick) void emu_tick(void) {
    Platform* p = emu_platform;
    if(!p) return;
    if(p->speaker && furi_get_tick() >= p->beep_until) hh_beep_stop(&p->app);
    hh_tick(&p->app);
    deck_sync(p); // grand ecran : le boitier de deck_stub.c est toujours branche
}

/* One input event; returns 0 when the app has exited */
EMU_EXPORT(emu_input) int32_t emu_input(int32_t key, int32_t type) {
    Platform* p = emu_platform;
    if(!p) return 0;
    if(!hh_input(&p->app, (InputKey)key, (InputType)type)) {
        emu_stop();
        return 0;
    }
    return 1;
}

/* Redraws the screen like the GUI service does and returns the frame buffer */
EMU_EXPORT(emu_draw) const uint8_t* emu_draw(void) {
    if(!emu_canvas) emu_canvas = emu_canvas_init();
    emu_canvas_reset(emu_canvas);
    if(emu_platform) hh_draw(emu_canvas, &emu_platform->app);
    return emu_canvas_buffer();
}

EMU_EXPORT(emu_set_clock)
void emu_set_clock(uint32_t tick_ms, int32_t year, int32_t month, int32_t day, int32_t hour, int32_t minute, int32_t second) {
    emu_clock_set(tick_ms, (uint16_t)year, (uint8_t)month, (uint8_t)day, (uint8_t)hour, (uint8_t)minute, (uint8_t)second);
}

/* Small helpers so the host can pass strings */
EMU_EXPORT(emu_alloc) void* emu_alloc(int32_t size) {
    return malloc((size_t)size);
}

EMU_EXPORT(emu_free) void emu_free(void* ptr) {
    free(ptr);
}
