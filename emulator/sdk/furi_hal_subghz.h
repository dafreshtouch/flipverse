/*
 * Flipverse - emulator/sdk/furi_hal_subghz.h
 *
 * The Sub-GHz radio (CC1101), reception side: reset, presets, frequency, and the
 * asynchronous capture of the demodulated signal (level and duration of each run, in us).
 * In the emulator a simulated RS41 radiosonde transmits near 404 MHz (runtime/sim_rs41.c);
 * transmitting is not emulated.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    FuriHalSubGhzPathIsolate,
    FuriHalSubGhzPath433,
    FuriHalSubGhzPath315,
    FuriHalSubGhzPath868,
} FuriHalSubGhzPath;

typedef void (*FuriHalSubGhzCaptureCallback)(bool level, uint32_t duration, void* context);

void furi_hal_subghz_reset(void);
void furi_hal_subghz_idle(void);
void furi_hal_subghz_sleep(void);
void furi_hal_subghz_rx(void);
void furi_hal_subghz_flush_rx(void);
/* Pairs register, value; then 0x00, 0x00; then the 8 bytes of the PA table */
void furi_hal_subghz_load_custom_preset(const uint8_t* preset_data);
bool furi_hal_subghz_is_frequency_valid(uint32_t value);
uint32_t furi_hal_subghz_set_frequency(uint32_t value);
uint32_t furi_hal_subghz_set_frequency_and_path(uint32_t value);
void furi_hal_subghz_set_path(FuriHalSubGhzPath path);
float furi_hal_subghz_get_rssi(void); // dBm
uint8_t furi_hal_subghz_get_lqi(void);
void furi_hal_subghz_start_async_rx(FuriHalSubGhzCaptureCallback callback, void* context);
void furi_hal_subghz_stop_async_rx(void);

#ifdef __cplusplus
}
#endif
