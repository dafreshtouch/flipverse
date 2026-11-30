/*
 * Flipverse - emulator/sdk/input/input.h
 *
 * Input keys and event types, same values as the Flipper Zero SDK. The emulator sends
 * Press, then Short on release or Long after 300 ms and Repeat every 150 ms, then Release,
 * like the firmware's input service.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <furi.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RECORD_INPUT_EVENTS "input_events"

typedef enum {
    InputKeyUp,
    InputKeyDown,
    InputKeyRight,
    InputKeyLeft,
    InputKeyOk,
    InputKeyBack,
    InputKeyMAX,
} InputKey;

typedef enum {
    InputTypePress,
    InputTypeRelease,
    InputTypeShort,
    InputTypeLong,
    InputTypeRepeat,
    InputTypeMAX,
} InputType;

typedef struct {
    uint32_t sequence;
    InputKey key;
    InputType type;
} InputEvent;

const char* input_get_key_name(InputKey key);
const char* input_get_type_name(InputType type);

#ifdef __cplusplus
}
#endif
