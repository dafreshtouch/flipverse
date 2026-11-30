/*
 * Flipverse - emulator/sdk/dolphin/dolphin.h
 *
 * The dolphin's experience points: accepted and ignored by the emulator.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <furi.h>

typedef enum {
    DolphinDeedSubGhzReceiverInfo,
    DolphinDeedRfidRead,
    DolphinDeedNfcRead,
    DolphinDeedIrSend,
    DolphinDeedIbuttonRead,
    DolphinDeedBadUsbPlayScript,
    DolphinDeedU2fAuthorized,
    DolphinDeedGpioUartBridge,
    DolphinDeedPluginStart,
    DolphinDeedPluginGameStart,
    DolphinDeedPluginGameWin,
    DolphinDeedMAX,
} DolphinDeed;

void dolphin_deed(DolphinDeed deed);
