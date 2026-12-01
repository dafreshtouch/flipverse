/*
 * Flipverse - emulator/sdk/lib/subghz/devices/cc1101_configs.h
 *
 * The CC1101 presets of the firmware, as register lists for furi_hal_subghz_load_custom_preset.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern const uint8_t subghz_device_cc1101_preset_ook_650khz_async_regs[];
extern const uint8_t subghz_device_cc1101_preset_2fsk_dev2_38khz_async_regs[];

#ifdef __cplusplus
}
#endif
