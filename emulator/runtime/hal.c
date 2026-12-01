/*
 * Flipverse - emulator/runtime/hal.c
 *
 * Logs, crashes, clock and RTC, random numbers, speaker, vibration motor, LEDs, power and
 * version information: the parts of furi_hal an app talks to, backed by the host.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <dolphin/dolphin.h>
#include <furi_hal.h>

#include "runtime.h"

/* ---------- Logs ---------- */

static FuriLogLevel log_level = FuriLogLevelDebug;

static void log_line(FuriLogLevel level, const char* tag, const char* format, va_list args) {
    char line[320];
    int n = 0;
    if(tag) n = snprintf(line, sizeof(line), "[%s] ", tag);
    if(n < 0 || (size_t)n >= sizeof(line)) n = 0;
    vsnprintf(line + n, sizeof(line) - (size_t)n, format, args);
    host_log(level, line);
}

static void isr_log_check(void) {
    // Le log du firmware prend un mutex : interdit dans une interruption
    if(emu_in_isr()) furi_crash("FURI_LOG in an interrupt callback (crashes on a Flipper)");
}

void furi_log_print_format(FuriLogLevel level, const char* tag, const char* format, ...) {
    isr_log_check();
    if(level > log_level) return;
    va_list args;
    va_start(args, format);
    log_line(level, tag, format, args);
    va_end(args);
}

void furi_log_print_raw_format(FuriLogLevel level, const char* format, ...) {
    isr_log_check();
    if(level > log_level) return;
    va_list args;
    va_start(args, format);
    log_line(level, NULL, format, args);
    va_end(args);
}

void furi_log_set_level(FuriLogLevel level) {
    log_level = level == FuriLogLevelDefault ? FuriLogLevelInfo : level;
}

FuriLogLevel furi_log_get_level(void) {
    return log_level;
}

void emu_logf(FuriLogLevel level, const char* format, ...) {
    va_list args;
    va_start(args, format);
    log_line(level, "emulator", format, args);
    va_end(args);
}

void emu_stub(const char* name) {
    // Une fois par fonction : la liste est courte
    static const char* seen[64];
    for(size_t i = 0; i < COUNT_OF(seen); i++) {
        if(seen[i] == name) return;
        if(!seen[i]) {
            seen[i] = name;
            break;
        }
    }
    emu_logf(FuriLogLevelWarn, "%s is not emulated (does nothing here)", name);
}

/* Native builds: the functions an app calls that the runtime lacks (see flipemu.py) */
void emu_stub_missing(const char* name) {
    static const char* seen[128];
    for(size_t i = 0; i < COUNT_OF(seen); i++) {
        if(seen[i] == name) return;
        if(!seen[i]) {
            seen[i] = name;
            break;
        }
    }
    emu_logf(FuriLogLevelWarn, "%s() is not emulated: it does nothing and returns 0", name);
}

void furi_crash(const char* message) {
    host_crash(message ? message : "furi_crash");
    abort();
}

void furi_halt(const char* message) {
    furi_crash(message);
}

/* ---------- Clock and RTC ---------- */

void emu_clock_tick_set(uint32_t tick);
static uint32_t rtc_host;  // heure du systeme hote (secondes, heure locale)
static int64_t rtc_offset; // reglage fait par l'app

EMU_EXPORT(emu_clock) void emu_clock(uint32_t tick_ms, uint32_t unix_time) {
    emu_clock_tick_set(tick_ms);
    rtc_host = unix_time;
}

uint32_t emu_rtc_timestamp(void) {
    return (uint32_t)((int64_t)rtc_host + rtc_offset);
}

uint32_t furi_hal_rtc_get_timestamp(void) {
    return emu_rtc_timestamp();
}

void furi_hal_rtc_get_datetime(DateTime* datetime) {
    datetime_timestamp_to_datetime(emu_rtc_timestamp(), datetime);
}

void furi_hal_rtc_set_datetime(DateTime* datetime) {
    rtc_offset = (int64_t)datetime_datetime_to_timestamp(datetime) - rtc_host;
}

uint32_t furi_hal_rtc_datetime_to_timestamp(DateTime* datetime) {
    return datetime_datetime_to_timestamp(datetime);
}

/* ---------- Date and time (lib/datetime) ---------- */

static const uint8_t days_per_month[2][12] = {
    {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31},
    {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31},
};

bool datetime_is_leap_year(uint16_t year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

uint16_t datetime_get_days_per_year(uint16_t year) {
    return datetime_is_leap_year(year) ? 366 : 365;
}

uint8_t datetime_get_days_per_month(bool leap_year, uint8_t month) {
    return days_per_month[leap_year ? 1 : 0][(month - 1) % 12];
}

bool datetime_validate_datetime(DateTime* dt) {
    if(dt->second > 59 || dt->minute > 59 || dt->hour > 23) return false;
    if(dt->year < 2000 || dt->year > 2099) return false;
    if(dt->month < 1 || dt->month > 12) return false;
    if(dt->day < 1 || dt->day > datetime_get_days_per_month(datetime_is_leap_year(dt->year), dt->month)) return false;
    if(dt->weekday < 1 || dt->weekday > 7) return false;
    return true;
}

uint32_t datetime_datetime_to_timestamp(DateTime* dt) {
    uint32_t days = 0;
    for(uint16_t y = 1970; y < dt->year; y++) days += datetime_get_days_per_year(y);
    bool leap = datetime_is_leap_year(dt->year);
    for(uint8_t m = 1; m < dt->month; m++) days += datetime_get_days_per_month(leap, m);
    days += dt->day - 1u;
    return days * 86400u + dt->hour * 3600u + dt->minute * 60u + dt->second;
}

void datetime_timestamp_to_datetime(uint32_t timestamp, DateTime* dt) {
    uint32_t days = timestamp / 86400u, secs = timestamp % 86400u;
    dt->hour = secs / 3600u;
    dt->minute = (secs / 60u) % 60u;
    dt->second = secs % 60u;
    dt->weekday = (uint8_t)(((days + 3u) % 7u) + 1u); // 1970-01-01 = jeudi ; 1 = lundi
    uint16_t year = 1970;
    while(days >= datetime_get_days_per_year(year)) days -= datetime_get_days_per_year(year++);
    bool leap = datetime_is_leap_year(year);
    uint8_t month = 1;
    while(days >= datetime_get_days_per_month(leap, month)) days -= datetime_get_days_per_month(leap, month++);
    dt->year = year;
    dt->month = month;
    dt->day = (uint8_t)(days + 1u);
}

/* ---------- Random ---------- */

uint32_t furi_hal_random_get(void) {
    return host_random();
}

void furi_hal_random_fill_buf(uint8_t* buf, uint32_t len) {
    for(uint32_t i = 0; i < len; i++) buf[i] = (uint8_t)(host_random() >> 8);
}

/* ---------- rand(): the generator of newlib, the Flipper's C library ----------
 * The same sequence as the Flipper for a given srand(), and the same in WebAssembly
 * (musl) and natively (glibc), whose own generators differ. */

static uint64_t rand_state = 1;

void srand(unsigned int seed) {
    rand_state = seed;
}

int rand(void) {
    rand_state = rand_state * 6364136223846793005ULL + 1;
    return (int)((rand_state >> 32) & 0x7FFFFFFF);
}

/* ---------- Speaker ---------- */

static FuriThreadId speaker_owner;
static bool speaker_taken;
static float speaker_frequency;

bool furi_hal_speaker_acquire(uint32_t timeout) {
    FuriThreadId me = furi_thread_get_current_id();
    EMU_WAIT_UNTIL(!speaker_taken, &speaker_taken, timeout, return false);
    speaker_taken = true;
    speaker_owner = me;
    return true;
}

void furi_hal_speaker_release(void) {
    furi_check(furi_hal_speaker_is_mine());
    furi_hal_speaker_stop();
    speaker_taken = false;
    speaker_owner = NULL;
    emu_wake(&speaker_taken);
}

bool furi_hal_speaker_is_mine(void) {
    return speaker_taken && speaker_owner == furi_thread_get_current_id();
}

void furi_hal_speaker_start(float frequency, float volume) {
    if(!furi_hal_speaker_is_mine()) {
        emu_logf(FuriLogLevelError, "furi_hal_speaker_start without furi_hal_speaker_acquire (crashes on a Flipper)");
    }
    speaker_frequency = frequency;
    host_tone(frequency, volume);
}

void furi_hal_speaker_set_volume(float volume) {
    host_tone(speaker_frequency, volume);
}

void furi_hal_speaker_stop(void) {
    speaker_frequency = 0.0f;
    host_tone(0.0f, 0.0f);
}

/* ---------- Vibration, lights ---------- */

void furi_hal_vibro_on(bool value) {
    host_vibro(value);
}

static uint8_t light_rgb[3];

void furi_hal_light_set(Light light, uint8_t value) {
    if(light & LightRed) light_rgb[0] = value;
    if(light & LightGreen) light_rgb[1] = value;
    if(light & LightBlue) light_rgb[2] = value;
    if(light & (LightRed | LightGreen | LightBlue)) host_led(light_rgb[0], light_rgb[1], light_rgb[2]);
    if(light & LightBacklight) host_backlight(value > 0);
}

/* ---------- Power, version ---------- */

uint8_t furi_hal_power_get_pct(void) {
    return 87;
}

bool furi_hal_power_is_charging(void) {
    return false;
}

float furi_hal_power_get_battery_voltage(int ic) {
    UNUSED(ic);
    return 4.05f;
}

const char* furi_hal_version_get_name_ptr(void) {
    return "Emulator";
}

const char* furi_hal_version_get_model_name(void) {
    return "Flipper Zero (Flipverse emulator)";
}

/* ---------- Dolphin ---------- */

void dolphin_deed(DolphinDeed deed) {
    UNUSED(deed);
}

/* ---------- Input names ---------- */

const char* input_get_key_name(InputKey key) {
    static const char* names[] = {"Up", "Down", "Right", "Left", "Ok", "Back"};
    return key < InputKeyMAX ? names[key] : "Unknown";
}

const char* input_get_type_name(InputType type) {
    static const char* names[] = {"Press", "Release", "Short", "Long", "Repeat"};
    return type < InputTypeMAX ? names[type] : "Unknown";
}
