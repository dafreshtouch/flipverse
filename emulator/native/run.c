/*
 * Flipverse - emulator/native/run.c
 *
 * Native runner: runs one app on the Flipverse runtime (emulator/runtime), plays a script
 * of key presses and saves screenshots as PNG. Threads are ucontext coroutines and time is
 * virtual, so a run is the same every time. Built with AddressSanitizer and UBSan by
 * `python3 emulator/build.py --native` (Flipverse apps) or `python3 emulator/flipemu.py run`
 * (any app); it is also the smoke test.
 *
 *   run [--time "YYYY-MM-DD HH:MM:SS"] [--seed N] [--sd DIR] [--scale N] [--quiet] STEP...
 *
 * Steps:
 *   up down left right ok back   short press (50 ms in all)
 *   long:KEY                     long press (held 350 ms)
 *   hold:KEY:MS                  held MS milliseconds, with repeats
 *   wait:TICKS                   let the app run (1 tick = 50 ms)
 *   shot:FILE.png                save the screen
 *   dump:FILE                    save the frame buffer (1024 bytes, u8g2 layout)
 *   fuzz:N                       N random key presses with pauses in between
 *   restart                      start the app again if it has exited
 *   sim:KEY=VALUE                simulated hardware (emulator/runtime/sim.c), e.g. sim:cpm=500
 *   expect:KEY=VALUE             stop with exit code 3 unless the simulated hardware parameter has
 *   expect:KEY>=VALUE            this value (or at least this value), e.g. expect:deck_link=1
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>

#include "host.h"

/* Simulated hardware (runtime/sim.c) */
int32_t sim_find(const char* key);
void emu_sim_set(int32_t id, float value);
float emu_sim_get(int32_t id);

#if defined(__SANITIZE_ADDRESS__)
#define FIBER_ASAN 1
void __sanitizer_start_switch_fiber(void** fake_stack_save, const void* bottom, size_t size);
void __sanitizer_finish_switch_fiber(void* fake_stack_save, const void** bottom_old, size_t* size_old);
#endif

#define FIBER_STACK (512 * 1024)

static const char* sd_dir = "build/sd";
static time_t clock_base;
static uint32_t now_ms;
static int scale = 4;
static uint32_t rng = 12345;
static bool quiet;

static uint8_t frame[1024];
static bool backlight = true;
static bool app_exited;
static int32_t exit_code;

/* ---------- Coroutines ---------- */

typedef struct {
    ucontext_t ctx;
    uint8_t* stack;
    void* fake_stack;
} Fiber;

static ucontext_t sched_ctx;
static Fiber* current_fiber;
static FuriThread* current_thread;
#ifdef FIBER_ASAN
static void* sched_fake_stack;
static const void* main_stack_bottom;
static size_t main_stack_size;
#endif

static void fiber_entry(void) {
#ifdef FIBER_ASAN
    __sanitizer_finish_switch_fiber(NULL, &main_stack_bottom, &main_stack_size);
#endif
    emu_thread_run(current_thread);
#ifdef FIBER_ASAN
    __sanitizer_start_switch_fiber(NULL, main_stack_bottom, main_stack_size); // le fil se termine
#endif
}

void host_yield(void) {
    Fiber* f = current_fiber;
#ifdef FIBER_ASAN
    __sanitizer_start_switch_fiber(&f->fake_stack, main_stack_bottom, main_stack_size);
#endif
    swapcontext(&f->ctx, &sched_ctx);
#ifdef FIBER_ASAN
    __sanitizer_finish_switch_fiber(f->fake_stack, &main_stack_bottom, &main_stack_size);
#endif
}

static void run_thread(FuriThread* t) {
    void** slot = emu_thread_host_slot(t);
    Fiber* f = *slot;
    if(!f) {
        f = calloc(1, sizeof(Fiber));
        f->stack = malloc(FIBER_STACK);
        getcontext(&f->ctx);
        f->ctx.uc_stack.ss_sp = f->stack;
        f->ctx.uc_stack.ss_size = FIBER_STACK;
        f->ctx.uc_link = &sched_ctx;
        makecontext(&f->ctx, fiber_entry, 0);
        *slot = f;
    }
    current_fiber = f;
    current_thread = t;
#ifdef FIBER_ASAN
    __sanitizer_start_switch_fiber(&sched_fake_stack, f->stack, FIBER_STACK);
#endif
    swapcontext(&sched_ctx, &f->ctx);
#ifdef FIBER_ASAN
    __sanitizer_finish_switch_fiber(sched_fake_stack, NULL, NULL);
#endif
    current_fiber = NULL;
    current_thread = NULL;
    if(emu_thread_finished(t)) {
        free(f->stack);
        free(f);
        *slot = NULL;
    }
}

static void run_slice(void) {
    emu_sched_slice();
    FuriThread* t;
    for(int guard = 0; guard < 20000 && (t = emu_sched_next()); guard++) run_thread(t);
}

static void set_clock(void) {
    emu_clock(now_ms, (uint32_t)(clock_base + now_ms / 1000));
}

/* Runs the threads while virtual time goes forward by ms */
static void advance(uint32_t ms) {
    uint32_t target = now_ms + ms;
    run_slice();
    for(;;) {
        uint32_t next = emu_sched_next_wake();
        if(next == UINT32_MAX || (int32_t)(next - target) > 0) break;
        now_ms = (int32_t)(next - now_ms) > 0 ? next : now_ms + 1;
        set_clock();
        run_slice();
    }
    now_ms = target;
    set_clock();
    run_slice();
}

/* ---------- Host ---------- */

void host_frame(const uint8_t* buffer) {
    memcpy(frame, buffer, sizeof(frame));
}

void host_tone(float frequency, float volume) {
    (void)frequency;
    (void)volume;
}

void host_led(int32_t red, int32_t green, int32_t blue) {
    (void)red;
    (void)green;
    (void)blue;
}

void host_vibro(int32_t on) {
    (void)on;
}

void host_backlight(int32_t on) {
    backlight = on != 0;
}

void host_log(int32_t level, const char* line) {
    static const char* names = "??EWIDT";
    if(quiet && level > 3) return;
    fprintf(stderr, "%c %s\n", level >= 0 && level <= 6 ? names[level] : '?', line);
}

uint32_t host_random(void) {
    rng = rng * 1103515245u + 12345u;
    return rng;
}

void host_exit(int32_t code) {
    app_exited = true;
    exit_code = code;
}

void host_crash(const char* message) {
    fprintf(stderr, "CRASH (furi_crash): %s\n", message);
    exit(3);
}

static void sd_path(const char* path, char* out, size_t size) {
    if(strncmp(path, "/ext", 4) == 0) path += 4;
    snprintf(out, size, "%s%s", sd_dir, path);
}

static void mkdirs(const char* dir) {
    char tmp[512];
    snprintf(tmp, sizeof(tmp), "%s", dir);
    for(char* p = tmp + 1; *p; p++) {
        if(*p == '/') {
            *p = '\0';
            mkdir(tmp, 0755);
            *p = '/';
        }
    }
    mkdir(tmp, 0755);
}

int32_t host_file_size(const char* path) {
    char full[512];
    sd_path(path, full, sizeof(full));
    struct stat st;
    if(stat(full, &st) != 0 || S_ISDIR(st.st_mode)) return -1;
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
    char dir[512];
    snprintf(dir, sizeof(dir), "%s", full);
    char* slash = strrchr(dir, '/');
    if(slash) {
        *slash = '\0';
        mkdirs(dir);
    }
    FILE* f = fopen(full, "wb");
    if(!f) return 0;
    size_t n = size ? fwrite(data, 1, (size_t)size, f) : 0;
    fclose(f);
    return (int32_t)n;
}

int32_t host_file_remove(const char* path) {
    char full[512];
    sd_path(path, full, sizeof(full));
    return (unlink(full) == 0 || rmdir(full) == 0) ? 0 : -1;
}

int32_t host_is_dir(const char* path) {
    char full[512];
    sd_path(path, full, sizeof(full));
    struct stat st;
    return stat(full, &st) == 0 && S_ISDIR(st.st_mode);
}

int32_t host_mkdir(const char* path) {
    char full[512];
    sd_path(path, full, sizeof(full));
    mkdirs(full);
    return host_is_dir(path) ? 0 : -1;
}

static int name_compare(const void* a, const void* b) {
    return strcmp(*(char* const*)a, *(char* const*)b);
}

int32_t host_file_list(const char* path, char* buffer, int32_t size) {
    char full[512];
    sd_path(path, full, sizeof(full));
    DIR* dir = opendir(full);
    if(!dir) return 0;
    char* names[512];
    int count = 0;
    struct dirent* e;
    while((e = readdir(dir)) && count < 512) {
        if(strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        names[count++] = strdup(e->d_name);
    }
    closedir(dir);
    qsort(names, (size_t)count, sizeof(char*), name_compare);
    int32_t len = 0;
    for(int i = 0; i < count; i++) {
        char child[1024], line[600];
        snprintf(child, sizeof(child), "%s/%s", full, names[i]);
        struct stat st;
        stat(child, &st);
        int n = snprintf(line, sizeof(line), "%s\t%lld\t%c\n", names[i], (long long)(S_ISDIR(st.st_mode) ? 0 : st.st_size), S_ISDIR(st.st_mode) ? 'd' : 'f');
        if(buffer && len + n < size) memcpy(buffer + len, line, (size_t)n + 1);
        len += n;
        free(names[i]);
    }
    if(buffer && size > 0 && len >= size) buffer[size - 1] = '\0';
    return len;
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

static void save_png(const char* file, const uint8_t* fb, bool lit) {
    const uint8_t on[3] = {0x14, 0x0A, 0x00}; // pixel allume = noir de l'ecran
    const uint8_t off_lit[3] = {0xFF, 0x8C, 0x28}; // fond orange retroeclaire
    const uint8_t off_dark[3] = {0x8A, 0x50, 0x1C}; // retroeclairage eteint
    const uint8_t* off = lit ? off_lit : off_dark;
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

    char dir[512];
    snprintf(dir, sizeof(dir), "%s", file);
    char* slash = strrchr(dir, '/');
    if(slash) {
        *slash = '\0';
        mkdirs(dir);
    }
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

static int key_of(const char* name) {
    static const char* names[] = {"up", "down", "right", "left", "ok", "back"};
    for(int i = 0; i < 6; i++)
        if(strcmp(name, names[i]) == 0) return i;
    return -1;
}

static void press(int key, uint32_t hold_ms) {
    emu_key(key, 1);
    advance(hold_ms);
    emu_key(key, 0);
    advance(hold_ms < 50 ? 50 - hold_ms : 50);
}

int main(int argc, char** argv) {
    struct tm tm = {.tm_year = 126, .tm_mon = 10, .tm_mday = 30, .tm_hour = 21, .tm_min = 0, .tm_sec = 0};
    int i = 1;
    for(; i < argc && strncmp(argv[i], "--", 2) == 0; i++) {
        if(strcmp(argv[i], "--quiet") == 0) {
            quiet = true;
            continue;
        }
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
        i++;
    }
    mkdirs(sd_dir);
    clock_base = timegm(&tm);
    now_ms = 0;
    set_clock();
    emu_boot();
    advance(100); // l'app s'installe et dessine son premier ecran

    for(; i < argc; i++) {
        char* step = argv[i];
        int key = key_of(step);
        if(key >= 0) {
            press(key, 20);
        } else if(strncmp(step, "long:", 5) == 0 && key_of(step + 5) >= 0) {
            press(key_of(step + 5), 350);
        } else if(strncmp(step, "hold:", 5) == 0) {
            char name[16] = {0};
            int ms = 0;
            sscanf(step + 5, "%15[a-z]:%d", name, &ms);
            if(key_of(name) < 0) goto bad;
            press(key_of(name), (uint32_t)ms);
        } else if(strncmp(step, "wait:", 5) == 0) {
            advance((uint32_t)atoi(step + 5) * 50);
        } else if(strncmp(step, "shot:", 5) == 0) {
            save_png(step + 5, frame, backlight);
        } else if(strncmp(step, "dump:", 5) == 0) {
            FILE* f = fopen(step + 5, "wb");
            if(!f || fwrite(frame, 1, sizeof(frame), f) != sizeof(frame)) {
                fprintf(stderr, "cannot write %s\n", step + 5);
                return 1;
            }
            fclose(f);
        } else if(strncmp(step, "fuzz:", 5) == 0) {
            for(int n = atoi(step + 5); n > 0; n--) {
                if(!emu_app_running()) {
                    emu_boot();
                    advance(100);
                }
                int k = (int)(host_random() >> 8) % 6;
                if(k == 5 && (host_random() >> 8) % 4) k = 4; // moins de retours, pour explorer
                bool held = (host_random() >> 8) % 8 == 0;
                press(k, held ? 300 + (uint32_t)((host_random() >> 8) % 600) : 20);
                advance((uint32_t)((host_random() >> 8) % 12) * 50);
            }
        } else if(strncmp(step, "sim:", 4) == 0) {
            char key[32] = {0};
            float value = 0;
            if(sscanf(step + 4, "%31[a-z0-9_]=%f", key, &value) != 2 || sim_find(key) < 0) {
                fprintf(stderr, "unknown sim parameter: %s\n", step + 4);
                return 2;
            }
            emu_sim_set(sim_find(key), value);
        } else if(strncmp(step, "expect:", 7) == 0) {
            char key[32] = {0}, op[3] = {0};
            float want = 0;
            if(sscanf(step + 7, "%31[a-z0-9_]%2[>=]%f", key, op, &want) != 3 || sim_find(key) < 0 ||
               (strcmp(op, "=") != 0 && strcmp(op, ">=") != 0)) {
                fprintf(stderr, "bad expect step: %s\n", step + 7);
                return 2;
            }
            float got = emu_sim_get(sim_find(key));
            bool ok = op[0] == '>' ? got >= want : (got - want < 1e-4f && want - got < 1e-4f);
            if(!ok) {
                fprintf(stderr, "expect failed: %s is %g, want %s%g\n", key, (double)got, op, (double)want);
                return 3;
            }
        } else if(strcmp(step, "restart") == 0) {
            if(!emu_app_running()) {
                emu_boot();
                advance(100);
            }
        } else {
        bad:
            fprintf(stderr, "unknown step: %s\n", step);
            return 2;
        }
    }
    if(app_exited && exit_code != 0 && !quiet) fprintf(stderr, "app returned %d\n", exit_code);
    return 0;
}
