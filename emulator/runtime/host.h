/*
 * Flipverse - emulator/runtime/host.h
 *
 * The line between the Flipper runtime (C, this folder) and its host. In the browser the
 * host functions are imported from JavaScript (module "host", emulator/web/runtime.js);
 * in the native runner they are plain C functions (emulator/native/run.c).
 *
 * Threads are cooperative. A thread that waits calls host_yield(): in WebAssembly the
 * host unwinds its stack with Binaryen Asyncify and rewinds it later, natively it is a
 * ucontext switch. The host loop asks emu_sched_next() which thread to run and runs it
 * with emu_thread_run() until it yields or ends.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(__wasm__)
#define HOST_IMPORT(name) __attribute__((import_module("host"), import_name(#name)))
#define EMU_EXPORT(name)  __attribute__((export_name(#name), used))
#else
#define HOST_IMPORT(name)
#define EMU_EXPORT(name)
#endif

typedef struct FuriThread FuriThread;

/* ---------- Provided by the host ---------- */

HOST_IMPORT(yield) void host_yield(void);
HOST_IMPORT(frame) void host_frame(const uint8_t* buffer); // 1024 bytes, u8g2 layout
HOST_IMPORT(tone) void host_tone(float frequency, float volume); // frequency 0 = silence
HOST_IMPORT(led) void host_led(int32_t red, int32_t green, int32_t blue);
HOST_IMPORT(vibro) void host_vibro(int32_t on);
HOST_IMPORT(backlight) void host_backlight(int32_t on);
HOST_IMPORT(log) void host_log(int32_t level, const char* line);
HOST_IMPORT(random) uint32_t host_random(void);
HOST_IMPORT(exit) void host_exit(int32_t code);
HOST_IMPORT(crash) void host_crash(const char* message);

/* SD card. Paths are full Flipper paths such as /ext/apps_data/my_app/settings.txt */
HOST_IMPORT(file_size) int32_t host_file_size(const char* path); // -1 = no such file
HOST_IMPORT(file_read) int32_t host_file_read(const char* path, uint8_t* buffer, int32_t size);
HOST_IMPORT(file_write) int32_t host_file_write(const char* path, const uint8_t* data, int32_t size);
HOST_IMPORT(file_remove) int32_t host_file_remove(const char* path); // 0 = done
HOST_IMPORT(is_dir) int32_t host_is_dir(const char* path);
HOST_IMPORT(mkdir) int32_t host_mkdir(const char* path); // with its parents; 0 = done
/* Lines "name<TAB>size<TAB>d|f\n"; returns the length of the whole listing (may exceed size) */
HOST_IMPORT(file_list) int32_t host_file_list(const char* dir, char* buffer, int32_t size);

/* ---------- Provided by the runtime, used by the hosts ---------- */

void emu_boot(void);                          // services and the app thread
void emu_clock(uint32_t tick_ms, uint32_t unix_time); // sets furi_get_tick() and the RTC
FuriThread* emu_sched_next(void);             // next thread to run in this slice, or NULL
void emu_sched_slice(void);                   // starts a slice (every thread may run once more)
uint32_t emu_sched_next_wake(void);           // tick of the next timeout, UINT32_MAX if none
void emu_thread_run(FuriThread* thread);      // runs a thread from its start (or rewinds it)
bool emu_thread_finished(FuriThread* thread);
void** emu_thread_host_slot(FuriThread* thread); // host data of a thread (native contexts)
size_t emu_thread_stack_size(FuriThread* thread);
uint8_t* emu_thread_stack(FuriThread* thread); // stack memory allocated by the runtime
void emu_key(int32_t key, int32_t pressed);   // a hardware key goes down or up
int32_t emu_app_running(void);

/* Defined in the generated entry file of each app */
extern const char emu_appid[];
extern const uint32_t emu_app_stack_size;
int32_t emu_app_main(void* p);
