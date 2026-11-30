/*
 * Flippywood - emulator/src/furi.c
 *
 * The Flipper Zero services used by main.c, backed by the emulator host:
 * tick counter and RTC set by the host, speaker -> host_tone, notifications ->
 * host_notify, SD card files -> host_file_*. Threads, queues and view ports are
 * not needed (the host calls tick, input and draw itself) and are no-ops.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <notification/notification_messages.h>
#include <storage/storage.h>

#include "host.h"

/* ---------- Time ---------- */

static uint32_t clock_tick_ms;
static DateTime clock_now = {.hour = 12, .minute = 0, .second = 0, .day = 1, .month = 1, .year = 2026, .weekday = 4};

void emu_clock_set(uint32_t tick_ms, uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second) {
    clock_tick_ms = tick_ms;
    clock_now.year = year;
    clock_now.month = month;
    clock_now.day = day;
    clock_now.hour = hour;
    clock_now.minute = minute;
    clock_now.second = second;
    // Sakamoto, 1 = lundi ... 7 = dimanche comme le firmware
    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    int y = year - (month < 3);
    int w = (y + y / 4 - y / 100 + y / 400 + t[(month - 1) % 12] + day) % 7; // 0 = dimanche
    clock_now.weekday = (uint8_t)(w == 0 ? 7 : w);
}

uint32_t furi_get_tick(void) {
    return clock_tick_ms;
}

uint32_t furi_ms_to_ticks(uint32_t milliseconds) {
    return milliseconds; // le noyau du Flipper tourne a 1000 Hz
}

void furi_hal_rtc_get_datetime(DateTime* datetime) {
    *datetime = clock_now;
}

uint32_t furi_hal_random_get(void) {
    return host_random();
}

/* ---------- Speaker ---------- */

static bool speaker_owned;

bool furi_hal_speaker_acquire(uint32_t timeout) {
    (void)timeout;
    if(speaker_owned) return false;
    speaker_owned = true;
    return true;
}

void furi_hal_speaker_release(void) {
    speaker_owned = false;
}

void furi_hal_speaker_start(float frequency, float volume) {
    host_tone(frequency, volume);
}

void furi_hal_speaker_stop(void) {
    host_tone(0.0f, 0.0f);
}

/* ---------- Notifications ---------- */

const NotificationSequence sequence_reset_rgb = {EmuNotifyLedOff};
const NotificationSequence sequence_set_only_red_255 = {EmuNotifyLedRed};
const NotificationSequence sequence_set_only_green_255 = {EmuNotifyLedGreen};
const NotificationSequence sequence_single_vibro = {EmuNotifyVibro};
const NotificationSequence sequence_display_backlight_enforce_on = {EmuNotifyBacklightOn};
const NotificationSequence sequence_display_backlight_enforce_auto = {EmuNotifyBacklightAuto};

void notification_message(NotificationApp* app, const NotificationSequence* sequence) {
    (void)app;
    if(sequence) host_notify(sequence->id);
}

/* ---------- Records ---------- */

static int record_dummy;

void* furi_record_open(const char* name) {
    (void)name;
    return &record_dummy;
}

void furi_record_close(const char* name) {
    (void)name;
}

/* ---------- Storage ---------- */

struct File {
    char path[128];
    uint8_t* data;
    size_t size;
    size_t capacity;
    size_t pos;
    bool open;
    bool writable;
    bool dirty;
};

File* storage_file_alloc(Storage* storage) {
    (void)storage;
    return calloc(1, sizeof(File));
}

void storage_file_free(File* file) {
    if(!file) return;
    storage_file_close(file);
    free(file);
}

bool storage_file_open(File* file, const char* path, FS_AccessMode access_mode, FS_OpenMode open_mode) {
    storage_file_close(file);
    if(strlen(path) >= sizeof(file->path)) return false;
    strcpy(file->path, path);
    file->writable = (access_mode & FSAM_WRITE) != 0;
    file->pos = 0;
    file->size = 0;

    int32_t size = (open_mode & FSOM_CREATE_ALWAYS) ? -1 : host_file_size(path);
    if(size < 0) {
        if(open_mode & FSOM_OPEN_EXISTING) return false;
        size = 0;
        file->dirty = true; // le fichier est cree, meme vide
    } else if(open_mode & FSOM_CREATE_NEW) {
        return false;
    }

    file->capacity = (size_t)size + 64;
    file->data = malloc(file->capacity);
    if(!file->data) return false;
    if(size > 0) file->size = (size_t)host_file_read(path, file->data, size);
    if(open_mode & FSOM_OPEN_APPEND) file->pos = file->size;
    file->open = true;
    return true;
}

bool storage_file_close(File* file) {
    if(!file) return false;
    if(file->open && file->writable && file->dirty) {
        host_file_write(file->path, file->data, (int32_t)file->size);
    }
    free(file->data);
    file->data = NULL;
    file->open = false;
    file->dirty = false;
    return true;
}

size_t storage_file_read(File* file, void* buff, size_t bytes_to_read) {
    if(!file->open || file->pos >= file->size) return 0;
    size_t n = file->size - file->pos;
    if(n > bytes_to_read) n = bytes_to_read;
    memcpy(buff, file->data + file->pos, n);
    file->pos += n;
    return n;
}

size_t storage_file_write(File* file, const void* buff, size_t bytes_to_write) {
    if(!file->open || !file->writable) return 0;
    size_t end = file->pos + bytes_to_write;
    if(end > file->capacity) {
        size_t capacity = end * 2;
        uint8_t* data = realloc(file->data, capacity);
        if(!data) return 0;
        file->data = data;
        file->capacity = capacity;
    }
    memcpy(file->data + file->pos, buff, bytes_to_write);
    file->pos = end;
    if(end > file->size) file->size = end;
    file->dirty = true;
    return bytes_to_write;
}

bool storage_simply_mkdir(Storage* storage, const char* path) {
    (void)storage;
    (void)path;
    return true; // les dossiers existent implicitement
}

/* ---------- Threads, queues, view ports: unused by the emulator loop ---------- */

struct FuriMessageQueue {
    int unused;
};
struct FuriMutex {
    int unused;
};
struct FuriTimer {
    int unused;
};
struct ViewPort {
    int unused;
};

FuriMessageQueue* furi_message_queue_alloc(uint32_t msg_count, uint32_t msg_size) {
    (void)msg_count;
    (void)msg_size;
    return calloc(1, sizeof(FuriMessageQueue));
}

void furi_message_queue_free(FuriMessageQueue* queue) {
    free(queue);
}

FuriStatus furi_message_queue_put(FuriMessageQueue* queue, const void* msg, uint32_t timeout) {
    (void)queue;
    (void)msg;
    (void)timeout;
    return FuriStatusOk;
}

FuriStatus furi_message_queue_get(FuriMessageQueue* queue, void* msg, uint32_t timeout) {
    (void)queue;
    (void)msg;
    (void)timeout;
    return FuriStatusErrorTimeout;
}

FuriMutex* furi_mutex_alloc(FuriMutexType type) {
    (void)type;
    return calloc(1, sizeof(FuriMutex));
}

void furi_mutex_free(FuriMutex* mutex) {
    free(mutex);
}

FuriStatus furi_mutex_acquire(FuriMutex* mutex, uint32_t timeout) {
    (void)mutex;
    (void)timeout;
    return FuriStatusOk;
}

FuriStatus furi_mutex_release(FuriMutex* mutex) {
    (void)mutex;
    return FuriStatusOk;
}

FuriTimer* furi_timer_alloc(FuriTimerCallback callback, FuriTimerType type, void* context) {
    (void)callback;
    (void)type;
    (void)context;
    return calloc(1, sizeof(FuriTimer));
}

void furi_timer_free(FuriTimer* timer) {
    free(timer);
}

FuriStatus furi_timer_start(FuriTimer* timer, uint32_t ticks) {
    (void)timer;
    (void)ticks;
    return FuriStatusOk;
}

FuriStatus furi_timer_stop(FuriTimer* timer) {
    (void)timer;
    return FuriStatusOk;
}

ViewPort* view_port_alloc(void) {
    return calloc(1, sizeof(ViewPort));
}

void view_port_free(ViewPort* view_port) {
    free(view_port);
}

void view_port_draw_callback_set(ViewPort* view_port, ViewPortDrawCallback callback, void* context) {
    (void)view_port;
    (void)callback;
    (void)context;
}

void view_port_input_callback_set(ViewPort* view_port, ViewPortInputCallback callback, void* context) {
    (void)view_port;
    (void)callback;
    (void)context;
}

void view_port_update(ViewPort* view_port) {
    (void)view_port;
}

void gui_add_view_port(Gui* gui, ViewPort* view_port, GuiLayer layer) {
    (void)gui;
    (void)view_port;
    (void)layer;
}

void gui_remove_view_port(Gui* gui, ViewPort* view_port) {
    (void)gui;
    (void)view_port;
}
