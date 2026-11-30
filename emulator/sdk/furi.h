/*
 * Flippywood - emulator/sdk/furi.h
 *
 * Flippywood emulator: the slice of the Flipper Zero SDK (furi) that the app uses.
 * Same names and signatures as the real SDK, implemented in emulator/src/furi.c.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COUNT_OF(x) (sizeof(x) / sizeof((x)[0]))
#define UNUSED(x)   (void)(x)
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#define CLAMP(x, upper, lower) (MIN(upper, MAX(x, lower)))
#define EXT_PATH(path)         "/ext/" path
#define furi_assert(x)         ((void)(x))
#define furi_check(x)          ((void)(x))

#define FuriWaitForever 0xFFFFFFFFU

typedef enum {
    FuriStatusOk = 0,
    FuriStatusError = -1,
    FuriStatusErrorTimeout = -2,
} FuriStatus;

typedef struct FuriMessageQueue FuriMessageQueue;
typedef struct FuriMutex FuriMutex;
typedef struct FuriTimer FuriTimer;

typedef enum {
    FuriMutexTypeNormal,
    FuriMutexTypeRecursive,
} FuriMutexType;

typedef enum {
    FuriTimerTypeOnce,
    FuriTimerTypePeriodic,
} FuriTimerType;

typedef void (*FuriTimerCallback)(void* context);

uint32_t furi_get_tick(void);
uint32_t furi_ms_to_ticks(uint32_t milliseconds);

void* furi_record_open(const char* name);
void furi_record_close(const char* name);

FuriMessageQueue* furi_message_queue_alloc(uint32_t msg_count, uint32_t msg_size);
void furi_message_queue_free(FuriMessageQueue* queue);
FuriStatus furi_message_queue_put(FuriMessageQueue* queue, const void* msg, uint32_t timeout);
FuriStatus furi_message_queue_get(FuriMessageQueue* queue, void* msg, uint32_t timeout);

FuriMutex* furi_mutex_alloc(FuriMutexType type);
void furi_mutex_free(FuriMutex* mutex);
FuriStatus furi_mutex_acquire(FuriMutex* mutex, uint32_t timeout);
FuriStatus furi_mutex_release(FuriMutex* mutex);

FuriTimer* furi_timer_alloc(FuriTimerCallback callback, FuriTimerType type, void* context);
void furi_timer_free(FuriTimer* timer);
FuriStatus furi_timer_start(FuriTimer* timer, uint32_t ticks);
FuriStatus furi_timer_stop(FuriTimer* timer);
