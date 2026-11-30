/*
 * Flippywood - emulator/src/host.h
 *
 * What the emulator core needs from its host.
 * In the browser these functions are imported from JavaScript (module "host"),
 * in the native runner they are plain C functions (emulator/native/run.c).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#if defined(__wasm__)
#define HOST_IMPORT(name) __attribute__((import_module("host"), import_name(#name)))
#define EMU_EXPORT(name)  __attribute__((export_name(#name)))
#else
#define HOST_IMPORT(name)
#define EMU_EXPORT(name)
#endif

/* Events forwarded from notification_message() */
typedef enum {
    EmuNotifyLedOff = 0,
    EmuNotifyLedRed = 1,
    EmuNotifyLedGreen = 2,
    EmuNotifyVibro = 3,
    EmuNotifyBacklightOn = 4,
    EmuNotifyBacklightAuto = 5,
} EmuNotify;

/* Square wave on the speaker; frequency 0 = silence. Volume 0..1 */
HOST_IMPORT(tone) void host_tone(float frequency, float volume);
HOST_IMPORT(notify) void host_notify(int32_t event);
HOST_IMPORT(random) uint32_t host_random(void);

/* SD card. Paths are Flipper paths such as /ext/apps_data/flippywood/settings.bin */
HOST_IMPORT(file_size) int32_t host_file_size(const char* path); // -1 = no such file
HOST_IMPORT(file_read) int32_t host_file_read(const char* path, uint8_t* buffer, int32_t size);
HOST_IMPORT(file_write) int32_t host_file_write(const char* path, const uint8_t* data, int32_t size);

/* Implemented by the core (canvas.c, furi.c), used by the hosts */
typedef struct Canvas Canvas;
Canvas* emu_canvas_init(void);
void emu_canvas_reset(Canvas* canvas);
const uint8_t* emu_canvas_buffer(void); // 128 x 64, u8g2 layout: 8 pages of 128 bytes, bit 0 on top
void emu_clock_set(uint32_t tick_ms, uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second);
