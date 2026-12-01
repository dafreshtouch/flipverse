/*
 * Flipverse - emulator/sdk/furi_hal_i2c_config.h
 *
 * The I2C bus handles. The external bus is the one of the GPIO header: SCL on C0 (pin 16),
 * SDA on C1 (pin 15). In the emulator simulated sensors answer on it (emulator/runtime/hw.c).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FuriHalI2cBusHandle FuriHalI2cBusHandle;

extern const FuriHalI2cBusHandle furi_hal_i2c_handle_power;
extern const FuriHalI2cBusHandle furi_hal_i2c_handle_external;

#ifdef __cplusplus
}
#endif
