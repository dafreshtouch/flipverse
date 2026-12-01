/*
 * Flipverse - emulator/sdk/furi_hal_serial.h
 *
 * The serial ports, with asynchronous reception (the callback runs in interrupt mode, as on
 * a Flipper). On the USART of the GPIO header the emulator plugs a simulated Flipverse Deck,
 * the big screen case (emulator/runtime/serial.c, sim_deck.c); the LPUART has nothing on it.
 * Same signatures as the SDK (the DMA reception is left out).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <furi_hal_serial_types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    FuriHalSerialRxEventData = (1 << 0),
    FuriHalSerialRxEventIdle = (1 << 1),
    FuriHalSerialRxEventFrameError = (1 << 2),
    FuriHalSerialRxEventNoiseError = (1 << 3),
    FuriHalSerialRxEventOverrunError = (1 << 4),
} FuriHalSerialRxEvent;

typedef void (*FuriHalSerialAsyncRxCallback)(FuriHalSerialHandle* handle, FuriHalSerialRxEvent event, void* context);

void furi_hal_serial_init(FuriHalSerialHandle* handle, uint32_t baud);
void furi_hal_serial_deinit(FuriHalSerialHandle* handle);
void furi_hal_serial_suspend(FuriHalSerialHandle* handle);
void furi_hal_serial_resume(FuriHalSerialHandle* handle);
bool furi_hal_serial_is_baud_rate_supported(FuriHalSerialHandle* handle, uint32_t baud);
void furi_hal_serial_set_br(FuriHalSerialHandle* handle, uint32_t baud);
void furi_hal_serial_tx(FuriHalSerialHandle* handle, const uint8_t* buffer, size_t buffer_size);
void furi_hal_serial_tx_wait_complete(FuriHalSerialHandle* handle);
void furi_hal_serial_async_rx_start(FuriHalSerialHandle* handle, FuriHalSerialAsyncRxCallback callback, void* context,
                                    bool report_errors);
void furi_hal_serial_async_rx_stop(FuriHalSerialHandle* handle);
bool furi_hal_serial_async_rx_available(FuriHalSerialHandle* handle);
uint8_t furi_hal_serial_async_rx(FuriHalSerialHandle* handle);

#ifdef __cplusplus
}
#endif
