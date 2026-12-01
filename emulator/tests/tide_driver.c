/*
 * Flipverse - emulator/tests/tide_driver.c
 *
 * Expose les marees de Marlin (src/marine.c) a tide_test.py :
 *   data DOSSIER         ->  ok           dossier des donnees (tables de tides/)
 *   ports                ->  une ligne par port : numero|nom|region|fuseau|niveau de reference
 *   day NUMERO JOUR      ->  debut du jour (minute UTC), marees "minute:cm:H/L" (minute locale),
 *                            puis la courbe toutes les heures (cm, niveau interne du port)
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "../../src/marine.c"

#include <dirent.h>

/* ---------- Remplacants du moteur et de l'ecran ---------- */

static char data_dir[400] = ".";

void hh_clock(uint8_t* hour, uint8_t* minute, uint8_t* second, uint16_t* year, uint8_t* month, uint8_t* day) {
    *hour = 12;
    *minute = *second = 0;
    *year = 2026;
    *month = 11;
    *day = 7;
}

size_t hh_read_data_file(const char* name, char* buf, size_t size) {
    UNUSED(name);
    UNUSED(buf);
    UNUSED(size);
    return 0;
}

bool hh_write_data_file(const char* name, const void* buf, size_t size) {
    UNUSED(name);
    UNUSED(buf);
    UNUSED(size);
    return true;
}

// Meme decoupage en lignes que src/main.c (lignes de 95 caracteres au plus)
bool hh_read_data_lines(const char* name, bool (*line)(const char* text, void* ctx), void* ctx) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", data_dir, name);
    FILE* f = fopen(path, "rb");
    if(!f) return false;
    char text[96];
    size_t len = 0;
    bool more = true;
    int ch;
    while(more && (ch = fgetc(f)) != EOF) {
        if(ch == '\n' || ch == '\r') {
            if(len) {
                text[len] = '\0';
                more = line(text, ctx);
            }
            len = 0;
        } else if(len < sizeof(text) - 1) {
            text[len++] = (char)ch;
        }
    }
    if(more && len) {
        text[len] = '\0';
        line(text, ctx);
    }
    fclose(f);
    return true;
}

bool hh_list_data_dir(const char* dir, bool (*file)(const char* name, void* ctx), void* ctx) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", data_dir, dir);
    DIR* d = opendir(path);
    if(!d) return false;
    struct dirent* e;
    while((e = readdir(d))) {
        if(e->d_name[0] == '.') continue;
        if(!file(e->d_name, ctx)) break;
    }
    closedir(d);
    return true;
}

void hh_enter(App* app, Mode mode) {
    app->mode = mode;
}

void hh_fg(Canvas* canvas, const App* app) {
    UNUSED(canvas);
    UNUSED(app);
}

void hh_bg(Canvas* canvas, const App* app) {
    UNUSED(canvas);
    UNUSED(app);
}

uint8_t hh_bayer(int32_t x, int32_t y) {
    UNUSED(x);
    UNUSED(y);
    return 0;
}

void canvas_draw_box(Canvas* c, int32_t x, int32_t y, size_t w, size_t h) {
    UNUSED(c), UNUSED(x), UNUSED(y), UNUSED(w), UNUSED(h);
}
void canvas_draw_frame(Canvas* c, int32_t x, int32_t y, size_t w, size_t h) {
    UNUSED(c), UNUSED(x), UNUSED(y), UNUSED(w), UNUSED(h);
}
void canvas_draw_circle(Canvas* c, int32_t x, int32_t y, size_t r) {
    UNUSED(c), UNUSED(x), UNUSED(y), UNUSED(r);
}
void canvas_draw_disc(Canvas* c, int32_t x, int32_t y, size_t r) {
    UNUSED(c), UNUSED(x), UNUSED(y), UNUSED(r);
}
void canvas_draw_dot(Canvas* c, int32_t x, int32_t y) {
    UNUSED(c), UNUSED(x), UNUSED(y);
}
void canvas_draw_line(Canvas* c, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    UNUSED(c), UNUSED(x1), UNUSED(y1), UNUSED(x2), UNUSED(y2);
}
void canvas_draw_str(Canvas* c, int32_t x, int32_t y, const char* s) {
    UNUSED(c), UNUSED(x), UNUSED(y), UNUSED(s);
}
void canvas_draw_str_aligned(Canvas* c, int32_t x, int32_t y, Align h, Align v, const char* s) {
    UNUSED(c), UNUSED(x), UNUSED(y), UNUSED(h), UNUSED(v), UNUSED(s);
}
void canvas_set_font(Canvas* c, Font f) {
    UNUSED(c), UNUSED(f);
}
void hh_font_small(Canvas* c) {
    UNUSED(c);
}
uint16_t canvas_string_width(Canvas* c, const char* s) {
    UNUSED(c);
    return (uint16_t)(strlen(s) * 6);
}

/* ---------- Commandes ---------- */

int main(void) {
    static App app;
    char line[600];
    app.zone_home = ZONE_BRUSSELS;
    while(fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\n")] = '\0';
        if(strncmp(line, "data ", 5) == 0) {
            snprintf(data_dir, sizeof(data_dir), "%.300s", line + 5);
            tables_scanned = false;
            table_cache_port = -1;
            tables_scan(&app);
            printf("ok\n");
        } else if(strcmp(line, "ports") == 0) {
            for(uint8_t p = 0; p < port_count(); p++) {
                printf("%u|%s|%s|%s|%s%s", (unsigned)p, port_name(p), tide_regions[port_region(p)],
                       zone_get(port_zone(p))->code, datum_name(&app, p), p + 1 < port_count() ? "\t" : "");
            }
            printf("\n");
        } else if(strncmp(line, "day ", 4) == 0) {
            unsigned port;
            long day;
            if(sscanf(line + 4, "%u %ld", &port, &day) != 2 || port >= port_count()) return 1;
            static TideState t;
            memset(&t, 0, sizeof(t));
            app.tide_port = (uint8_t)port;
            t.day = (int32_t)day;
            compute_day(&app, &t);
            printf("%ld", (long)day_start_utc(&app, t.day));
            for(uint8_t i = 0; i < t.event_count; i++) {
                printf(" %d:%d:%c", t.event_min[i], t.event_cm[i] == TIDE_NO_HEIGHT ? -32768 : t.event_cm[i],
                       t.event_high[i] ? 'H' : 'L');
            }
            printf(" |");
            for(int32_t i = 0; i < TIDE_SAMPLES; i += 10) printf(" %d", t.curve[i]);
            printf("\n");
        } else {
            return 1;
        }
        fflush(stdout);
    }
    return 0;
}
