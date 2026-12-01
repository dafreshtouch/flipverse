/*
 * Flipverse - emulator/sdk/power/power_service/power.h
 *
 * The power service: here only the 5 V output of the GPIO header (pin 1), switched by OTG.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RECORD_POWER "power"

typedef struct Power Power;

void power_enable_otg(Power* power, bool enable);
bool power_is_otg_enabled(Power* power);

#ifdef __cplusplus
}
#endif
