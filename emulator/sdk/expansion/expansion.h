/*
 * Flipverse - emulator/sdk/expansion/expansion.h
 *
 * The Expansion service of the firmware: it listens on the USART (RX = pin 14, PB7) for an
 * expansion module, with an interrupt on EXTI line 7, which A7 (pin 2) shares. An app that
 * needs an interrupt on A7 (or the UART) calls expansion_disable() first and
 * expansion_enable() when it is done, as on a real Flipper. Same signatures as the SDK
 * (expansion_set_listen_serial is left out).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RECORD_EXPANSION "expansion"

typedef struct Expansion Expansion;

void expansion_enable(Expansion* instance);
void expansion_disable(Expansion* instance);
bool expansion_is_connected(Expansion* instance);

#ifdef __cplusplus
}
#endif
