/*
 * Flipverse - emulator/sdk/furi_hal_serial_control.h
 *
 * Who owns a serial port: an app acquires it, and gets NULL while another owner has it
 * (the emulator's own runtime/serial.c). Same signatures as the SDK.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <furi_hal_serial_types.h>

#ifdef __cplusplus
extern "C" {
#endif

FuriHalSerialHandle* furi_hal_serial_control_acquire(FuriHalSerialId serial_id);
void furi_hal_serial_control_release(FuriHalSerialHandle* handle);

#ifdef __cplusplus
}
#endif
