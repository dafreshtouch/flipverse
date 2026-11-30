/*
 * Flippywood - emulator/sdk/furi_hal.h
 *
 * Flippywood emulator: RTC, random and speaker from the Flipper Zero HAL.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <furi.h>

typedef struct {
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint8_t day;
    uint8_t month;
    uint16_t year;
    uint8_t weekday; // 1 = Monday ... 7 = Sunday
} DateTime;

void furi_hal_rtc_get_datetime(DateTime* datetime);
uint32_t furi_hal_random_get(void);

bool furi_hal_speaker_acquire(uint32_t timeout);
void furi_hal_speaker_release(void);
void furi_hal_speaker_start(float frequency, float volume);
void furi_hal_speaker_stop(void);
