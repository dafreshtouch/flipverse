/*
 * Flipverse - emulator/runtime/serial.c
 *
 * The two serial ports of the Flipper. An app acquires a port (NULL while another app has
 * it), initialises it at a baud rate, sends bytes and receives them in an interrupt
 * callback, as with furi_hal_serial. A simulated Flipverse Deck (sim_deck.c) is plugged
 * into the USART of the GPIO header (pins 13 and 14): it hears the Flipper at the baud rate
 * of src/deck_proto.h only. Reception runs in the HwSim thread (hw.c), in interrupt mode.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include <furi_hal_serial.h>
#include <furi_hal_serial_control.h>

#include "../../src/deck_proto.h"
#include "runtime.h"
#include "sim.h"

#define RX_SIZE 512 // comme la file de reception du firmware, a peu pres

struct FuriHalSerialHandle {
    FuriHalSerialId id;
    bool acquired;
    bool init;
    uint32_t baud;
    FuriHalSerialAsyncRxCallback callback;
    void* context;
    uint8_t rx[RX_SIZE];
    size_t rx_head, rx_tail; // tete : prochain octet a lire
};

static FuriHalSerialHandle ports[FuriHalSerialIdMax] = {{.id = FuriHalSerialIdUsart}, {.id = FuriHalSerialIdLpuart}};
static bool deck_was_connected;

FuriHalSerialHandle* furi_hal_serial_control_acquire(FuriHalSerialId serial_id) {
    furi_check(serial_id < FuriHalSerialIdMax);
    FuriHalSerialHandle* h = &ports[serial_id];
    if(h->acquired) return NULL;
    h->acquired = true;
    sim_mark_used(SIM_USED_SERIAL);
    return h;
}

void furi_hal_serial_control_release(FuriHalSerialHandle* handle) {
    furi_check(handle && handle->acquired);
    if(handle->callback) furi_crash("furi_hal_serial_control_release with the async reception still running");
    handle->acquired = false;
    handle->init = false;
}

static void check_owned(FuriHalSerialHandle* handle) {
    furi_check(handle);
    if(!handle->acquired) furi_crash("serial port used without furi_hal_serial_control_acquire");
}

void furi_hal_serial_init(FuriHalSerialHandle* handle, uint32_t baud) {
    check_owned(handle);
    handle->init = true;
    handle->baud = baud;
    handle->rx_head = handle->rx_tail = 0;
}

void furi_hal_serial_deinit(FuriHalSerialHandle* handle) {
    check_owned(handle);
    handle->init = false;
}

void furi_hal_serial_suspend(FuriHalSerialHandle* handle) {
    check_owned(handle);
}

void furi_hal_serial_resume(FuriHalSerialHandle* handle) {
    check_owned(handle);
}

bool furi_hal_serial_is_baud_rate_supported(FuriHalSerialHandle* handle, uint32_t baud) {
    furi_check(handle);
    return baud >= 9600 && baud <= (handle->id == FuriHalSerialIdUsart ? 4000000u : 115200u);
}

void furi_hal_serial_set_br(FuriHalSerialHandle* handle, uint32_t baud) {
    check_owned(handle);
    handle->baud = baud;
}

// Le boitier entend-il ce port ? Branche, sur l'USART, a la bonne vitesse
static bool deck_hears(const FuriHalSerialHandle* h) {
    bool connected = sim_connected(SimDeck);
    if(connected != deck_was_connected) sim_deck_reset(); // debranche, rebranche : il redemarre
    deck_was_connected = connected;
    return connected && h->id == FuriHalSerialIdUsart && h->init && h->baud == DECK_BAUD;
}

static void deck_publish(void) {
    sim_set(SimDeckLink, sim_deck_live() ? 1.0 : 0.0);
    sim_set(SimDeckFrames, (double)sim_deck_frames());
    const uint8_t* screen = emu_gui_last_frame();
    bool match = sim_deck_live() && screen && memcmp(screen, sim_deck_screen(), DECK_FB_SIZE) == 0;
    sim_set(SimDeckMatch, match ? 1.0 : 0.0);
}

void furi_hal_serial_tx(FuriHalSerialHandle* handle, const uint8_t* buffer, size_t buffer_size) {
    check_owned(handle);
    if(!handle->init) furi_crash("furi_hal_serial_tx before furi_hal_serial_init");
    emu_preempt_point();
    if(deck_hears(handle)) {
        sim_deck_receive(buffer, buffer_size, furi_get_tick());
        deck_publish();
        emu_hw_wake(); // le boitier a peut-etre quelque chose a repondre
    }
}

void furi_hal_serial_tx_wait_complete(FuriHalSerialHandle* handle) {
    check_owned(handle);
}

void furi_hal_serial_async_rx_start(FuriHalSerialHandle* handle, FuriHalSerialAsyncRxCallback callback, void* context,
                                    bool report_errors) {
    UNUSED(report_errors);
    check_owned(handle);
    furi_check(callback);
    if(!handle->init) furi_crash("furi_hal_serial_async_rx_start before furi_hal_serial_init");
    handle->callback = callback;
    handle->context = context;
    emu_hw_thread_start();
    emu_hw_wake();
}

void furi_hal_serial_async_rx_stop(FuriHalSerialHandle* handle) {
    check_owned(handle);
    handle->callback = NULL;
    handle->context = NULL;
}

bool furi_hal_serial_async_rx_available(FuriHalSerialHandle* handle) {
    furi_check(handle);
    return handle->rx_head != handle->rx_tail;
}

uint8_t furi_hal_serial_async_rx(FuriHalSerialHandle* handle) {
    furi_check(handle);
    if(!emu_in_isr()) furi_crash("furi_hal_serial_async_rx outside the reception callback");
    if(handle->rx_head == handle->rx_tail) return 0;
    uint8_t byte = handle->rx[handle->rx_head];
    handle->rx_head = (handle->rx_head + 1) % RX_SIZE;
    return byte;
}

/* ---------- Dans le thread HwSim ---------- */

uint32_t emu_serial_run(uint32_t now) {
    FuriHalSerialHandle* h = &ports[FuriHalSerialIdUsart];
    int key = (int)sim_get(SimDeckKey);
    if(key > 0) {
        sim_set(SimDeckKey, 0.0);
        sim_deck_press((uint8_t)(key - 1));
    }
    if(!h->callback || !deck_hears(h)) {
        deck_publish();
        return FuriWaitForever;
    }

    uint8_t buf[64];
    bool got = false;
    size_t n;
    while((n = sim_deck_send(now, buf, sizeof(buf))) > 0) {
        for(size_t i = 0; i < n; i++) {
            size_t next = (h->rx_tail + 1) % RX_SIZE;
            if(next == h->rx_head) break; // file pleine : l'app ne lit pas assez vite, octets perdus
            h->rx[h->rx_tail] = buf[i];
            h->rx_tail = next;
        }
        got = true;
    }
    if(got && h->callback) {
        emu_isr_enter();
        h->callback(h, FuriHalSerialRxEventData, h->context);
        emu_isr_leave();
    }
    deck_publish();
    uint32_t wait = sim_deck_next(now);
    return wait ? wait : 1;
}

void emu_serial_app_exited(void) {
    for(size_t i = 0; i < COUNT_OF(ports); i++) {
        FuriHalSerialHandle* h = &ports[i];
        if(h->callback) {
            emu_logf(FuriLogLevelError, "serial async reception still running after the app exit (crashes on a Flipper)");
            h->callback = NULL;
        }
        if(h->acquired) {
            emu_logf(FuriLogLevelError, "a serial port is still acquired after the app exit (other apps cannot use it)");
            h->acquired = false;
            h->init = false;
        }
    }
}
