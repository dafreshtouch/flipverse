/*
 * Flipverse - emulator/sdk/furi_hal_resources.h
 *
 * The pins of the GPIO header of the Flipper (numbers of the header in brackets):
 * A7 (2), A6 (3), A4 (4), B3 (5), B2 (6), C3 (7), C1 (15, I2C SDA), C0 (16, I2C SCL).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <furi_hal_gpio.h>

#ifdef __cplusplus
extern "C" {
#endif

extern const GpioPin gpio_ext_pc0;
extern const GpioPin gpio_ext_pc1;
extern const GpioPin gpio_ext_pc3;
extern const GpioPin gpio_ext_pb2;
extern const GpioPin gpio_ext_pb3;
extern const GpioPin gpio_ext_pa4;
extern const GpioPin gpio_ext_pa6;
extern const GpioPin gpio_ext_pa7;

#ifdef __cplusplus
}
#endif
