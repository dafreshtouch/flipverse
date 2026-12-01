/*
 * Flipverse - emulator/sdk/furi_hal_serial_types.h
 *
 * Identifiers of the two serial ports of the Flipper: USART on pins 13 (TX) and 14 (RX) of
 * the GPIO header, LPUART on pins 15 and 16. Same names as the SDK.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <furi.h>

typedef enum {
    FuriHalSerialIdUsart,
    FuriHalSerialIdLpuart,
    FuriHalSerialIdMax,
} FuriHalSerialId;

typedef struct FuriHalSerialHandle FuriHalSerialHandle;
