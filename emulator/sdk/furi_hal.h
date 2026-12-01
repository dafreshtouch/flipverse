/*
 * Flipverse - emulator/sdk/furi_hal.h
 *
 * The parts of the Flipper Zero HAL the emulator does: clock and calendar, random numbers,
 * speaker, vibration motor, LED, battery level, the 5 V output (OTG), version, and the GPIO
 * and I2C buses and the Sub-GHz receiver with simulated devices (emulator/runtime/hw.c). Other buses (SPI, NFC,
 * infrared...) are not emulated: apps that include their headers will not build for the
 * emulator.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <furi.h>
#include <datetime/datetime.h>
#include <furi_hal_gpio.h>
#include <furi_hal_i2c.h>
#include <furi_hal_resources.h>
#include <furi_hal_subghz.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Clock */
void furi_hal_rtc_get_datetime(DateTime* datetime);
void furi_hal_rtc_set_datetime(DateTime* datetime);
uint32_t furi_hal_rtc_get_timestamp(void);
uint32_t furi_hal_rtc_datetime_to_timestamp(DateTime* datetime);

/* Random */
uint32_t furi_hal_random_get(void);
void furi_hal_random_fill_buf(uint8_t* buf, uint32_t len);

/* Speaker */
bool furi_hal_speaker_acquire(uint32_t timeout);
void furi_hal_speaker_release(void);
bool furi_hal_speaker_is_mine(void);
void furi_hal_speaker_start(float frequency, float volume);
void furi_hal_speaker_set_volume(float volume);
void furi_hal_speaker_stop(void);

/* Vibration motor, LED, display backlight */
void furi_hal_vibro_on(bool value);

typedef enum {
    LightRed = (1 << 0),
    LightGreen = (1 << 1),
    LightBlue = (1 << 2),
    LightBacklight = (1 << 3),
} Light;
void furi_hal_light_set(Light light, uint8_t value);

/* Power */
uint8_t furi_hal_power_get_pct(void);
bool furi_hal_power_is_charging(void);
float furi_hal_power_get_battery_voltage(int ic);
bool furi_hal_power_enable_otg(void); // 5 V on pin 1 of the GPIO header
void furi_hal_power_disable_otg(void);
bool furi_hal_power_is_otg_enabled(void);

/* Version and identity */
const char* furi_hal_version_get_name_ptr(void);
const char* furi_hal_version_get_model_name(void);

#ifdef __cplusplus
}
#endif
