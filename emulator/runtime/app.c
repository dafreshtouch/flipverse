/*
 * Flipverse - emulator/runtime/app.c
 *
 * Boot: starts the services the firmware would have running (timers, input, GUI,
 * notifications, storage, dialogs), then the app's entry point in its own thread, like
 * the loader does on a Flipper.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>

#include <dialogs/dialogs.h>
#include <storage/storage.h>

#include "runtime.h"

static FuriThread* app_thread;
static bool app_running;

static int32_t app_main(void* context) {
    UNUSED(context);
    int32_t code = emu_app_main(NULL);
    emu_hw_app_exited();
    app_running = false;
    host_exit(code);
    return code;
}

static void start_app(void) {
    app_thread = furi_thread_alloc_ex(emu_appid, emu_app_stack_size ? emu_app_stack_size : 4096, app_main, NULL);
    furi_thread_set_appid(app_thread, emu_appid);
    app_running = true;
    furi_thread_start(app_thread);
}

EMU_EXPORT(emu_boot) void emu_boot(void) {
    static bool booted;
    if(booted) {
        // Relance de l'app, les services tournent deja
        if(!app_running) start_app();
        return;
    }
    booted = true;
    furi_record_create(RECORD_STORAGE, emu_storage_record());
    furi_record_create(RECORD_DIALOGS, emu_dialogs_record());
    emu_hw_boot();
    emu_timer_service_start();
    emu_input_service_start();
    emu_gui_service_start();
    emu_notification_service_start();
    start_app();
}

EMU_EXPORT(emu_app_running) int32_t emu_app_running(void) {
    return app_running;
}

/* Small helpers so the JavaScript host can pass strings and buffers */
EMU_EXPORT(emu_alloc) void* emu_alloc(int32_t size) {
    return malloc((size_t)size);
}

EMU_EXPORT(emu_free) void emu_free(void* ptr) {
    free(ptr);
}
