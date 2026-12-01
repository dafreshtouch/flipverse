/*
 * Flipverse - emulator/sdk/furi.h
 *
 * The Flipper Zero core API (furi) as the emulator provides it: same names, types and
 * signatures as the firmware SDK, written for the emulator. Implemented in
 * emulator/runtime/core.c. Threads are cooperative: a thread runs until it waits
 * (message queue, delay, flags...), which is how most apps behave anyway.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---------- Common macros ---------- */

#ifndef COUNT_OF
#define COUNT_OF(x) (sizeof(x) / sizeof((x)[0]))
#endif
#define UNUSED(x) (void)(x)
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#ifndef ABS
#define ABS(a) ((a) < 0 ? -(a) : (a))
#endif
#define CLAMP(x, upper, lower) (MIN(upper, MAX(x, lower)))
#define FURI_BIT(x)            (1UL << (x))
#define FURI_PACKED            __attribute__((packed))
#define FURI_WEAK              __attribute__((weak))
#define FURI_NORETURN          __attribute__((noreturn))
#define FURI_ALWAYS_INLINE     inline __attribute__((always_inline))
#define EXT_PATH(path)         "/ext/" path
#define INT_PATH(path)         "/int/" path
#define ANY_PATH(path)         "/any/" path

FURI_NORETURN void furi_crash(const char* message);
FURI_NORETURN void furi_halt(const char* message);
#define furi_check(x, ...)  ((x) ? (void)0 : furi_crash("furi_check failed: " #x))
#define furi_assert(x, ...) furi_check(x)
#define furi_break(x)       ((void)(x))

/* ---------- Status, waits, kernel ---------- */

typedef enum {
    FuriWaitForever = 0xFFFFFFFFU,
} FuriWait;

typedef enum {
    FuriFlagWaitAny = 0x00000000U,
    FuriFlagWaitAll = 0x00000001U,
    FuriFlagNoClear = 0x00000002U,
    FuriFlagError = 0x80000000U,
    FuriFlagErrorUnknown = 0xFFFFFFFFU,
    FuriFlagErrorTimeout = 0xFFFFFFFEU,
    FuriFlagErrorResource = 0xFFFFFFFDU,
    FuriFlagErrorParameter = 0xFFFFFFFCU,
    FuriFlagErrorISR = 0xFFFFFFFAU,
} FuriFlag;

typedef enum {
    FuriStatusOk = 0,
    FuriStatusError = -1,
    FuriStatusErrorTimeout = -2,
    FuriStatusErrorResource = -3,
    FuriStatusErrorParameter = -4,
    FuriStatusErrorNoMemory = -5,
    FuriStatusErrorISR = -6,
    FuriStatusReserved = 0x7FFFFFFF,
} FuriStatus;

uint32_t furi_get_tick(void);
uint32_t furi_ms_to_ticks(uint32_t milliseconds);
uint32_t furi_kernel_get_tick_frequency(void);
void furi_delay_tick(uint32_t ticks);
void furi_delay_ms(uint32_t milliseconds);
void furi_delay_us(uint32_t microseconds);
FuriStatus furi_delay_until_tick(uint32_t tick);
bool furi_kernel_is_irq_or_masked(void);
int32_t furi_kernel_lock(void);
int32_t furi_kernel_unlock(void);

/* ---------- Logs ---------- */

typedef enum {
    FuriLogLevelDefault = 0,
    FuriLogLevelNone = 1,
    FuriLogLevelError = 2,
    FuriLogLevelWarn = 3,
    FuriLogLevelInfo = 4,
    FuriLogLevelDebug = 5,
    FuriLogLevelTrace = 6,
} FuriLogLevel;

void furi_log_print_format(FuriLogLevel level, const char* tag, const char* format, ...)
    __attribute__((format(printf, 3, 4)));
void furi_log_print_raw_format(FuriLogLevel level, const char* format, ...) __attribute__((format(printf, 2, 3)));
void furi_log_set_level(FuriLogLevel level);
FuriLogLevel furi_log_get_level(void);
#define FURI_LOG_E(tag, format, ...) furi_log_print_format(FuriLogLevelError, tag, format, ##__VA_ARGS__)
#define FURI_LOG_W(tag, format, ...) furi_log_print_format(FuriLogLevelWarn, tag, format, ##__VA_ARGS__)
#define FURI_LOG_I(tag, format, ...) furi_log_print_format(FuriLogLevelInfo, tag, format, ##__VA_ARGS__)
#define FURI_LOG_D(tag, format, ...) furi_log_print_format(FuriLogLevelDebug, tag, format, ##__VA_ARGS__)
#define FURI_LOG_T(tag, format, ...) furi_log_print_format(FuriLogLevelTrace, tag, format, ##__VA_ARGS__)
#define FURI_LOG_RAW_E(format, ...)  furi_log_print_raw_format(FuriLogLevelError, format, ##__VA_ARGS__)
#define FURI_LOG_RAW_I(format, ...)  furi_log_print_raw_format(FuriLogLevelInfo, format, ##__VA_ARGS__)

/* ---------- Records (services by name) ---------- */

void* furi_record_open(const char* name);
void furi_record_close(const char* name);
bool furi_record_exists(const char* name);
void furi_record_create(const char* name, void* data);
bool furi_record_destroy(const char* name);

/* ---------- Stream buffer (bytes from an interrupt to a thread) ---------- */

typedef struct FuriStreamBuffer FuriStreamBuffer;
FuriStreamBuffer* furi_stream_buffer_alloc(size_t size, size_t trigger_level);
void furi_stream_buffer_free(FuriStreamBuffer* stream_buffer);
bool furi_stream_set_trigger_level(FuriStreamBuffer* stream_buffer, size_t trigger_level);
size_t furi_stream_buffer_send(FuriStreamBuffer* stream_buffer, const void* data, size_t length, uint32_t timeout);
size_t furi_stream_buffer_receive(FuriStreamBuffer* stream_buffer, void* data, size_t length, uint32_t timeout);
size_t furi_stream_buffer_bytes_available(FuriStreamBuffer* stream_buffer);
size_t furi_stream_buffer_spaces_available(FuriStreamBuffer* stream_buffer);
bool furi_stream_buffer_is_full(FuriStreamBuffer* stream_buffer);
bool furi_stream_buffer_is_empty(FuriStreamBuffer* stream_buffer);
FuriStatus furi_stream_buffer_reset(FuriStreamBuffer* stream_buffer);

/* ---------- Message queue ---------- */

typedef struct FuriMessageQueue FuriMessageQueue;
FuriMessageQueue* furi_message_queue_alloc(uint32_t msg_count, uint32_t msg_size);
void furi_message_queue_free(FuriMessageQueue* instance);
FuriStatus furi_message_queue_put(FuriMessageQueue* instance, const void* msg_ptr, uint32_t timeout);
FuriStatus furi_message_queue_get(FuriMessageQueue* instance, void* msg_ptr, uint32_t timeout);
uint32_t furi_message_queue_get_capacity(FuriMessageQueue* instance);
uint32_t furi_message_queue_get_message_size(FuriMessageQueue* instance);
uint32_t furi_message_queue_get_count(FuriMessageQueue* instance);
uint32_t furi_message_queue_get_space(FuriMessageQueue* instance);
FuriStatus furi_message_queue_reset(FuriMessageQueue* instance);

/* ---------- Mutex, semaphore, event flags ---------- */

typedef enum {
    FuriMutexTypeNormal,
    FuriMutexTypeRecursive,
} FuriMutexType;

typedef struct FuriMutex FuriMutex;
FuriMutex* furi_mutex_alloc(FuriMutexType type);
void furi_mutex_free(FuriMutex* instance);
FuriStatus furi_mutex_acquire(FuriMutex* instance, uint32_t timeout);
FuriStatus furi_mutex_release(FuriMutex* instance);
void* furi_mutex_get_owner(FuriMutex* instance);

typedef struct FuriSemaphore FuriSemaphore;
FuriSemaphore* furi_semaphore_alloc(uint32_t max_count, uint32_t initial_count);
void furi_semaphore_free(FuriSemaphore* instance);
FuriStatus furi_semaphore_acquire(FuriSemaphore* instance, uint32_t timeout);
FuriStatus furi_semaphore_release(FuriSemaphore* instance);
uint32_t furi_semaphore_get_count(FuriSemaphore* instance);

typedef struct FuriEventFlag FuriEventFlag;
FuriEventFlag* furi_event_flag_alloc(void);
void furi_event_flag_free(FuriEventFlag* instance);
uint32_t furi_event_flag_set(FuriEventFlag* instance, uint32_t flags);
uint32_t furi_event_flag_clear(FuriEventFlag* instance, uint32_t flags);
uint32_t furi_event_flag_get(FuriEventFlag* instance);
uint32_t furi_event_flag_wait(FuriEventFlag* instance, uint32_t flags, uint32_t options, uint32_t timeout);

/* ---------- Timers ---------- */

typedef enum {
    FuriTimerTypeOnce = 0,
    FuriTimerTypePeriodic = 1,
} FuriTimerType;

typedef void (*FuriTimerCallback)(void* context);
typedef struct FuriTimer FuriTimer;
FuriTimer* furi_timer_alloc(FuriTimerCallback func, FuriTimerType type, void* context);
void furi_timer_free(FuriTimer* instance);
FuriStatus furi_timer_start(FuriTimer* instance, uint32_t ticks);
FuriStatus furi_timer_restart(FuriTimer* instance, uint32_t ticks);
FuriStatus furi_timer_stop(FuriTimer* instance);
uint32_t furi_timer_is_running(FuriTimer* instance);
uint32_t furi_timer_get_expire_time(FuriTimer* instance);
typedef void (*FuriTimerPendigCallback)(void* context, uint32_t arg);
void furi_timer_pending_callback(FuriTimerPendigCallback callback, void* context, uint32_t arg);

/* ---------- Threads (cooperative in the emulator) ---------- */

typedef struct FuriThread FuriThread;
typedef void* FuriThreadId;
typedef int32_t (*FuriThreadCallback)(void* context);

typedef enum {
    FuriThreadStateStopped,
    FuriThreadStateStarting,
    FuriThreadStateRunning,
} FuriThreadState;

typedef enum {
    FuriThreadPriorityNone = 0,
    FuriThreadPriorityIdle = 1,
    FuriThreadPriorityLowest = 14,
    FuriThreadPriorityLow = 15,
    FuriThreadPriorityNormal = 16,
    FuriThreadPriorityHigh = 17,
    FuriThreadPriorityHighest = 18,
    FuriThreadPriorityIsr = 32,
} FuriThreadPriority;

FuriThread* furi_thread_alloc(void);
FuriThread* furi_thread_alloc_ex(const char* name, uint32_t stack_size, FuriThreadCallback callback, void* context);
void furi_thread_free(FuriThread* thread);
void furi_thread_set_name(FuriThread* thread, const char* name);
void furi_thread_set_appid(FuriThread* thread, const char* appid);
void furi_thread_set_stack_size(FuriThread* thread, size_t stack_size);
void furi_thread_set_callback(FuriThread* thread, FuriThreadCallback callback);
void furi_thread_set_context(FuriThread* thread, void* context);
void furi_thread_set_priority(FuriThread* thread, FuriThreadPriority priority);
typedef void (*FuriThreadStateCallback)(FuriThreadState state, void* context);
void furi_thread_set_state_callback(FuriThread* thread, FuriThreadStateCallback callback);
void furi_thread_set_state_context(FuriThread* thread, void* context);
FuriThreadState furi_thread_get_state(FuriThread* thread);
void furi_thread_start(FuriThread* thread);
bool furi_thread_join(FuriThread* thread);
FuriThreadId furi_thread_get_id(FuriThread* thread);
int32_t furi_thread_get_return_code(FuriThread* thread);
FuriThreadId furi_thread_get_current_id(void);
FuriThread* furi_thread_get_current(void);
const char* furi_thread_get_name(FuriThreadId thread_id);
const char* furi_thread_get_appid(FuriThreadId thread_id);
void furi_thread_yield(void);
uint32_t furi_thread_flags_set(FuriThreadId thread_id, uint32_t flags);
uint32_t furi_thread_flags_clear(uint32_t flags);
uint32_t furi_thread_flags_get(void);
uint32_t furi_thread_flags_wait(uint32_t flags, uint32_t options, uint32_t timeout);
size_t furi_thread_get_stack_space(FuriThreadId thread_id);

/* ---------- Publish / subscribe ---------- */

typedef struct FuriPubSub FuriPubSub;
typedef struct FuriPubSubSubscription FuriPubSubSubscription;
typedef void (*FuriPubSubCallback)(const void* message, void* context);
FuriPubSub* furi_pubsub_alloc(void);
void furi_pubsub_free(FuriPubSub* pubsub);
FuriPubSubSubscription* furi_pubsub_subscribe(FuriPubSub* pubsub, FuriPubSubCallback callback, void* callback_context);
void furi_pubsub_unsubscribe(FuriPubSub* pubsub, FuriPubSubSubscription* subscription);
void furi_pubsub_publish(FuriPubSub* pubsub, void* message);

/* ---------- Strings ---------- */

typedef struct FuriString FuriString;
#define FURI_STRING_FAILURE ((size_t)-1)

FuriString* furi_string_alloc(void);
FuriString* furi_string_alloc_set(const FuriString* source);
FuriString* furi_string_alloc_set_str(const char cstr_source[]);
FuriString* furi_string_alloc_printf(const char format[], ...) __attribute__((format(printf, 1, 2)));
FuriString* furi_string_alloc_vprintf(const char format[], va_list args);
FuriString* furi_string_alloc_move(FuriString* source);
void furi_string_free(FuriString* string);
void furi_string_reserve(FuriString* string, size_t size);
void furi_string_reset(FuriString* string);
void furi_string_swap(FuriString* string_1, FuriString* string_2);
void furi_string_move(FuriString* string_1, FuriString* string_2);
size_t furi_string_hash(const FuriString* string);
size_t furi_string_size(const FuriString* string);
bool furi_string_empty(const FuriString* string);
char furi_string_get_char(const FuriString* string, size_t index);
const char* furi_string_get_cstr(const FuriString* string);
void furi_string_set(FuriString* string, FuriString* source);
void furi_string_set_str(FuriString* string, const char cstr[]);
void furi_string_set_strn(FuriString* string, const char cstr[], size_t n);
void furi_string_set_char(FuriString* string, size_t index, const char c);
int furi_string_cmp(const FuriString* string_1, const FuriString* string_2);
int furi_string_cmp_str(const FuriString* string_1, const char cstring[]);
int furi_string_cmpi(const FuriString* string_1, const FuriString* string_2);
int furi_string_cmpi_str(const FuriString* string_1, const char cstring[]);
size_t furi_string_search(const FuriString* string, const FuriString* needle, size_t start);
size_t furi_string_search_str(const FuriString* string, const char needle[], size_t start);
size_t furi_string_search_char(const FuriString* string, char c, size_t start);
size_t furi_string_search_rchar(const FuriString* string, char c, size_t start);
bool furi_string_equal(const FuriString* string_1, const FuriString* string_2);
bool furi_string_equal_str(const FuriString* string_1, const char cstring[]);
void furi_string_push_back(FuriString* string, char c);
void furi_string_cat(FuriString* string_1, const FuriString* string_2);
void furi_string_cat_str(FuriString* string_1, const char cstring[]);
int furi_string_printf(FuriString* string, const char format[], ...) __attribute__((format(printf, 2, 3)));
int furi_string_vprintf(FuriString* string, const char format[], va_list args);
int furi_string_cat_printf(FuriString* string, const char format[], ...) __attribute__((format(printf, 2, 3)));
int furi_string_cat_vprintf(FuriString* string, const char format[], va_list args);
bool furi_string_start_with(const FuriString* string, const FuriString* start);
bool furi_string_start_with_str(const FuriString* string, const char start[]);
bool furi_string_end_with(const FuriString* string, const FuriString* end);
bool furi_string_end_with_str(const FuriString* string, const char end[]);
void furi_string_left(FuriString* string, size_t index);
void furi_string_right(FuriString* string, size_t index);
void furi_string_mid(FuriString* string, size_t index, size_t size);
void furi_string_trim(FuriString* string, const char chars[]);
void furi_string_replace_at(FuriString* string, size_t pos, size_t len, const char replace[]);
size_t furi_string_replace_str(FuriString* string, const char needle[], const char replace[], size_t start);
void furi_string_replace_all_str(FuriString* string, const char needle[], const char replace[]);
void furi_string_replace_all(FuriString* string, const FuriString* needle, const FuriString* replace);
size_t furi_string_utf8_length(FuriString* str);

#ifdef __cplusplus
}
#endif
