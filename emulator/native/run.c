/*
 * Flippywood - emulator/native/run.c
 *
 * Native runner: plays a script of key presses on one app and saves
 * screenshots as PNG. Built with AddressSanitizer and UBSan by
 * `python3 emulator/build.py --native`, it is also the smoke test.
 *
 *   run [--time "YYYY-MM-DD HH:MM:SS"] [--seed N] [--sd DIR] [--scale N] STEP...
 *
 * Steps:
 *   up down left right ok back   short press (press, short, release, one tick)
 *   long:KEY                     long press (press, long, release)
 *   hold:KEY:MS                  hold with repeats, like a held key on the Flipper
 *   wait:TICKS                   let the app run (1 tick = 50 ms)
 *   shot:FILE.png                save the screen
 *   fuzz:N                       N random key events with ticks in between
 *   restart                      start the app again if it has exited
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "host.h"

void emu_start(void);
void emu_stop(void);
int32_t emu_running(void);
void emu_tick(void);
int32_t emu_input(int32_t key, int32_t type);
const uint8_t* emu_draw(void);
void emu_set_clock(uint32_t tick_ms, int32_t year, int32_t month, int32_t day, int32_t hour, int32_t minute, int32_t second);

static const char* sd_dir = "build/sd";
static time_t clock_base;
static uint32_t tick_ms;
static int scale = 4;
static uint32_t rng = 12345;

/* ---------- Host ---------- */

void host_tone(float frequency, float volume) {
    (void)frequency;
    (void)volume;
}

void host_notify(int32_t event) {
    (void)event;
}

uint32_t host_random(void) {
    rng = rng * 1103515245u + 12345u;
    return rng;
}

static void sd_path(const char* path, char* out, size_t size) {
    if(strncmp(path, "/ext/", 5) == 0) path += 5;
    snprintf(out, size, "%s/%s", sd_dir, path);
}

static void mkdirs(const char* file) {
    char tmp[512];
    snprintf(tmp, sizeof(tmp), "%s", file);
    for(char* p = tmp + 1; *p; p++) {
        if(*p == '/') {
            *p = '\0';
            mkdir(tmp, 0755);
            *p = '/';
        }
    }
}

int32_t host_file_size(const char* path) {
    char full[512];
    sd_path(path, full, sizeof(full));
    struct stat st;
    if(stat(full, &st) != 0) return -1;
    return (int32_t)st.st_size;
}

int32_t host_file_read(const char* path, uint8_t* buffer, int32_t size) {
    char full[512];
    sd_path(path, full, sizeof(full));
    FILE* f = fopen(full, "rb");
    if(!f) return 0;
    size_t n = fread(buffer, 1, (size_t)size, f);
    fclose(f);
    return (int32_t)n;
}

int32_t host_file_write(const char* path, const uint8_t* data, int32_t size) {
    char full[512];
    sd_path(path, full, sizeof(full));
    mkdirs(full);
    FILE* f = fopen(full, "wb");
    if(!f) return 0;
    size_t n = fwrite(data, 1, (size_t)size, f);
    fclose(f);
    return (int32_t)n;
}

/* ---------- PNG (stored deflate, no dependency) ---------- */

static uint32_t crc_table[256];

static uint32_t crc32_update(uint32_t crc, const uint8_t* data, size_t len) {
    if(!crc_table[1]) {
        for(uint32_t n = 0; n < 256; n++) {
            uint32_t c = n;
            for(int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            crc_table[n] = c;
        }
    }
    crc ^= 0xFFFFFFFFu;
    for(size_t i = 0; i < len; i++) crc = crc_table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

static void put32(uint8_t* p, uint32_t v) {
    p[0] = v >> 24;
    p[1] = v >> 16;
    p[2] = v >> 8;
    p[3] = v;
}

static void png_chunk(FILE* f, const char* type, const uint8_t* data, uint32_t len) {
    uint8_t head[8];
    put32(head, len);
    memcpy(head + 4, type, 4);
    fwrite(head, 1, 8, f);
    if(len) fwrite(data, 1, len, f);
    uint32_t crc = crc32_update(0, (const uint8_t*)type, 4);
    crc = crc32_update(crc ^ 0, data, len);
    uint8_t tail[4];
    put32(tail, crc);
    fwrite(tail, 1, 4, f);
}

static void save_png(const char* file, const uint8_t* fb) {
    const uint8_t on[3] = {0x14, 0x0A, 0x00}; // pixel allume = noir de l'ecran
    const uint8_t off[3] = {0xFF, 0x8C, 0x28}; // fond orange retroeclaire
    uint32_t w = 128 * scale, h = 64 * scale, row = 1 + w * 3;
    size_t raw_len = (size_t)row * h;
    uint8_t* raw = malloc(raw_len);
    for(uint32_t y = 0; y < h; y++) {
        uint8_t* r = raw + (size_t)y * row;
        r[0] = 0;
        for(uint32_t x = 0; x < w; x++) {
            uint32_t px = x / scale, py = y / scale;
            int bit = (fb[(py / 8) * 128 + px] >> (py % 8)) & 1;
            memcpy(r + 1 + x * 3, bit ? on : off, 3);
        }
    }
    size_t blocks = (raw_len + 65534) / 65535;
    size_t z_len = 2 + raw_len + blocks * 5 + 4;
    uint8_t* z = malloc(z_len);
    size_t o = 0;
    z[o++] = 0x78;
    z[o++] = 0x01;
    uint32_t a = 1, b = 0;
    for(size_t i = 0; i < raw_len; i += 65535) {
        size_t n = raw_len - i < 65535 ? raw_len - i : 65535;
        z[o++] = (i + n == raw_len);
        z[o++] = n & 0xFF;
        z[o++] = n >> 8;
        z[o++] = ~n & 0xFF;
        z[o++] = (~n >> 8) & 0xFF;
        memcpy(z + o, raw + i, n);
        o += n;
    }
    for(size_t i = 0; i < raw_len; i++) {
        a = (a + raw[i]) % 65521;
        b = (b + a) % 65521;
    }
    put32(z + o, (b << 16) | a);
    o += 4;

    mkdirs(file);
    FILE* f = fopen(file, "wb");
    if(!f) {
        fprintf(stderr, "cannot write %s\n", file);
        exit(1);
    }
    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    fwrite(sig, 1, 8, f);
    uint8_t ihdr[13];
    put32(ihdr, w);
    put32(ihdr + 4, h);
    ihdr[8] = 8;
    ihdr[9] = 2;
    ihdr[10] = ihdr[11] = ihdr[12] = 0;
    png_chunk(f, "IHDR", ihdr, 13);
    png_chunk(f, "IDAT", z, (uint32_t)o);
    png_chunk(f, "IEND", NULL, 0);
    fclose(f);
    free(raw);
    free(z);
}

/* ---------- Script ---------- */

static void tick(void) {
    tick_ms += 50;
    time_t now = clock_base + tick_ms / 1000;
    struct tm tm;
    gmtime_r(&now, &tm);
    emu_set_clock(tick_ms, tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    emu_tick();
    emu_draw(); // chaque image est dessinee, comme sur le Flipper
}

static int key_of(const char* name) {
    static const char* names[] = {"up", "down", "right", "left", "ok", "back"};
    for(int i = 0; i < 6; i++)
        if(strcmp(name, names[i]) == 0) return i;
    return -1;
}

static void input(int key, int type) {
    if(emu_running()) emu_input(key, type);
    emu_draw();
}

static void press(int key, int kind, int hold_ms) {
    input(key, 0); // press
    if(kind == 0) {
        input(key, 2); // short
    } else {
        tick();
        tick();
        tick();
        tick();
        tick();
        tick();
        input(key, 3); // long, 300 ms
        for(int t = 300 + 150; t <= hold_ms; t += 150) {
            tick();
            tick();
            tick();
            input(key, 4); // repeat, toutes les 150 ms
        }
    }
    input(key, 1); // release
    tick();
}

int main(int argc, char** argv) {
    struct tm tm = {.tm_year = 126, .tm_mon = 10, .tm_mday = 30, .tm_hour = 21, .tm_min = 0, .tm_sec = 0};
    int i = 1;
    for(; i < argc && strncmp(argv[i], "--", 2) == 0; i += 2) {
        if(i + 1 >= argc) break;
        if(strcmp(argv[i], "--time") == 0) {
            sscanf(argv[i + 1], "%d-%d-%d %d:%d:%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour, &tm.tm_min, &tm.tm_sec);
            tm.tm_year -= 1900;
            tm.tm_mon -= 1;
        } else if(strcmp(argv[i], "--seed") == 0) {
            rng = (uint32_t)strtoul(argv[i + 1], NULL, 10);
        } else if(strcmp(argv[i], "--sd") == 0) {
            sd_dir = argv[i + 1];
        } else if(strcmp(argv[i], "--scale") == 0) {
            scale = atoi(argv[i + 1]);
            if(scale < 1) scale = 1;
        }
    }
    clock_base = timegm(&tm);
    tick_ms = 0;
    tick();
    emu_start();

    for(; i < argc; i++) {
        char* step = argv[i];
        int key = key_of(step);
        if(key >= 0) {
            press(key, 0, 0);
        } else if(strncmp(step, "long:", 5) == 0 && key_of(step + 5) >= 0) {
            press(key_of(step + 5), 1, 300);
        } else if(strncmp(step, "hold:", 5) == 0) {
            char name[16] = {0};
            int ms = 0;
            sscanf(step + 5, "%15[a-z]:%d", name, &ms);
            if(key_of(name) < 0) goto bad;
            press(key_of(name), 1, ms);
        } else if(strncmp(step, "wait:", 5) == 0) {
            for(int n = atoi(step + 5); n > 0; n--) tick();
        } else if(strncmp(step, "shot:", 5) == 0) {
            save_png(step + 5, emu_draw());
        } else if(strncmp(step, "fuzz:", 5) == 0) {
            for(int n = atoi(step + 5); n > 0; n--) {
                if(!emu_running()) emu_start();
                int k = (int)(host_random() >> 8) % 6;
                if(k == 5 && (host_random() >> 8) % 4) k = 4; // moins de retours, pour explorer
                int kind = (host_random() >> 8) % 8 == 0;
                press(k, kind, 300 + (int)((host_random() >> 8) % 600));
                for(int t = (int)((host_random() >> 8) % 12); t > 0; t--) tick();
            }
        } else if(strcmp(step, "restart") == 0) {
            if(!emu_running()) emu_start();
        } else {
        bad:
            fprintf(stderr, "unknown step: %s\n", step);
            return 2;
        }
    }
    if(emu_running()) emu_stop();
    return 0;
}
