/*
 * Flipverse - emulator/runtime/runtime.h
 *
 * Internal interface between the files of the runtime (not part of the SDK).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <furi.h>
#include <furi_hal.h>
#include <gui/canvas.h>
#include <input/input.h>

#include "host.h"

/* ---------- Scheduler (sched.c) ---------- */

typedef enum {
    EmuWaitWoken,      // emu_wake() was called on the object
    EmuWaitTimeout,    // the timeout elapsed
    EmuWaitImpossible, // not in a thread: the caller must not block
} EmuWaitResult;

/* Blocks the current thread until emu_wake(object) or the timeout (ticks, FuriWaitForever) */
EmuWaitResult emu_block(const void* object, uint32_t timeout);
/* Makes runnable every thread blocked on this object */
void emu_wake(const void* object);
/* Called by polling functions: yields now and then so that a busy loop cannot freeze the emulator */
void emu_preempt_point(void);
bool emu_in_thread(void);
/* Interrupt callbacks (GPIO, radio capture) run between these: a blocking call crashes, as on a Flipper */
void emu_isr_enter(void);
void emu_isr_leave(void);
bool emu_in_isr(void);
FuriThread* emu_thread_spawn(const char* name, uint32_t stack_size, FuriThreadCallback callback, void* context);
const char* emu_thread_name(FuriThread* thread);

/* Waits for a condition with a timeout, the loop used by every blocking call */
#define EMU_WAIT_UNTIL(condition, object, timeout, on_timeout)                                    \
    do {                                                                                         \
        uint32_t emu_start_ = furi_get_tick();                                                   \
        while(!(condition)) {                                                                    \
            uint32_t emu_left_ = FuriWaitForever;                                                \
            if((timeout) != FuriWaitForever) {                                                   \
                uint32_t emu_spent_ = furi_get_tick() - emu_start_;                              \
                if(emu_spent_ >= (timeout)) {                                                    \
                    on_timeout;                                                                  \
                }                                                                                \
                emu_left_ = (timeout) - emu_spent_;                                              \
            }                                                                                    \
            if(emu_block((object), emu_left_) == EmuWaitImpossible) {                            \
                on_timeout;                                                                      \
            }                                                                                    \
        }                                                                                        \
    } while(0)

/* ---------- Logs (hal.c) ---------- */

void emu_logf(FuriLogLevel level, const char* format, ...) __attribute__((format(printf, 2, 3)));
/* Once per name: a firmware function the emulator only pretends to do */
void emu_stub(const char* name);

/* ---------- Services ---------- */

void emu_timer_service_start(void);
void emu_gui_service_start(void);
void emu_input_service_start(void);
void emu_notification_service_start(void);
FuriPubSub* emu_input_pubsub(void);
void* emu_gui_record(void);
void* emu_notification_record(void);
void* emu_storage_record(void);
void* emu_dialogs_record(void);
uint32_t emu_rtc_timestamp(void);
void emu_hw_boot(void);       // power record (hw.c)
void emu_hw_app_exited(void); // the app returned: warns about hardware left on, and switches it off
void emu_hw_thread_start(void); // the HwSim thread (hw.c), started by the first device that needs it
void emu_hw_wake(void); // makes the HwSim thread look again at what is due
uint32_t emu_serial_run(uint32_t now); // serial.c, in the HwSim thread: returns the ticks until it is due again
void emu_serial_app_exited(void);
void emu_gui_frame(const uint8_t* buffer); // gui.c: a frame goes to the screen and the framebuffer callbacks
const uint8_t* emu_gui_last_frame(void); // the last one (1024 bytes, u8g2 layout), NULL before the GUI starts

/* Canvas (canvas.c), used by the GUI service */
Canvas* emu_canvas_alloc(void);
void emu_canvas_reset(Canvas* canvas);
void emu_canvas_frame_set(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height);
const uint8_t* emu_canvas_buffer(Canvas* canvas);

/* Text helpers shared by elements and modules (elements.c) */
void emu_draw_icon_placeholder(Canvas* canvas, int32_t x, int32_t y, int32_t width, int32_t height);
