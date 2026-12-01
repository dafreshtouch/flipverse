/*
 * Hardware Tour - emulator/examples/hardware_tour/hardware_tour.c
 *
 * The GPIO header of the Flipper in three screens:
 * - I2C: scans the external bus (pins 15 SDA and 16 SCL) and names the sensors it knows
 *   (BMP280, BME280, MPU6050...) by reading their identity register;
 * - 5 V: switches the 5 V output of pin 1 (OTG) through the power service;
 * - Pulses: counts falling edges on pin A7 (pin 2) with an interrupt callback, for a Geiger
 *   counter for instance. The callback only counts: an interrupt must never wait, lock or log.
 *   A7 shares interrupt line 7 with the UART RX (pin 14), where the firmware's Expansion service
 *   listens for modules: the app calls expansion_disable() first, or the Flipper crashes.
 *
 * Left/Right: screen. OK: scan again (I2C) or switch the 5 V output. Back: quit, which also
 * switches the 5 V off, removes the callback and turns the Expansion service back on: all three
 * would outlive the app otherwise.
 *
 * In the emulator, a BMP280 and an MPU6050 answer on the bus and a Geiger tube pulses A7 when
 * the 5 V is on: change them in the Sensors panel of the page, or with sim:KEY=VALUE steps.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <input/input.h>
#include <power/power_service/power.h>
#include <expansion/expansion.h>
#include <stdio.h>

typedef enum {
    ScreenI2c,
    ScreenPower,
    ScreenPulses,
    ScreenCount,
} Screen;

typedef struct {
    FuriMutex* mutex;
    Screen screen;
    uint8_t found[8]; // adresses 7 bits
    uint8_t found_count;
    uint8_t id[8]; // registre d'identite de chacun
    bool otg_mine; // on a allume le 5 V nous-memes
    Power* power;
    volatile uint32_t pulses; // ecrit par l'interruption
    uint32_t pulses_shown;
    uint32_t cpm_start_tick;
    uint32_t cpm_start_pulses;
    uint32_t cpm;
} AppState;

/* ---------- I2C ---------- */

static const char* sensor_name(uint8_t address, uint8_t id) {
    if((address == 0x76 || address == 0x77) && id == 0x58) return "BMP280 pressure";
    if((address == 0x76 || address == 0x77) && id == 0x60) return "BME280 pressure";
    if((address == 0x68 || address == 0x69) && id == 0x68) return "MPU6050 motion";
    if(address == 0x3C) return "SSD1306 display";
    return "unknown device";
}

static void i2c_scan(AppState* state) {
    state->found_count = 0;
    furi_hal_i2c_acquire(&furi_hal_i2c_handle_external);
    for(uint8_t a = 0x08; a < 0x78 && state->found_count < COUNT_OF(state->found); a++) {
        // Le firmware attend l'adresse 7 bits decalee d'un bit vers la gauche
        if(furi_hal_i2c_is_device_ready(&furi_hal_i2c_handle_external, a << 1, 2)) {
            uint8_t id = 0;
            uint8_t reg = (a == 0x68 || a == 0x69) ? 0x75 : 0xD0; // WHO_AM_I ou chip id
            furi_hal_i2c_read_reg_8(&furi_hal_i2c_handle_external, a << 1, reg, &id, 5);
            state->found[state->found_count] = a;
            state->id[state->found_count++] = id;
        }
    }
    furi_hal_i2c_release(&furi_hal_i2c_handle_external);
}

/* ---------- Impulsions sur A7 ---------- */

static void pulse_isr(void* context) {
    // Interruption : on compte, rien d'autre
    AppState* state = context;
    state->pulses++;
}

/* ---------- Ecran et touches ---------- */

static void draw_callback(Canvas* canvas, void* context) {
    AppState* state = context;
    furi_mutex_acquire(state->mutex, FuriWaitForever);
    char line[40];
    canvas_clear(canvas);
    canvas_set_font(canvas, FontPrimary);
    static const char* const titles[] = {"I2C bus", "5 V output", "Pulses on A7"};
    canvas_draw_str(canvas, 2, 10, titles[state->screen]);
    canvas_set_font(canvas, FontSecondary);
    snprintf(line, sizeof(line), "%d/3", state->screen + 1);
    canvas_draw_str_aligned(canvas, 126, 10, AlignRight, AlignBottom, line);
    canvas_draw_line(canvas, 0, 12, 127, 12);

    if(state->screen == ScreenI2c) {
        if(!state->found_count) canvas_draw_str(canvas, 2, 26, "Nothing on pins 15 and 16");
        for(uint8_t i = 0; i < state->found_count && i < 4; i++) {
            snprintf(line, sizeof(line), "0x%02X  %s", state->found[i], sensor_name(state->found[i], state->id[i]));
            canvas_draw_str(canvas, 2, 24 + i * 10, line);
        }
        canvas_draw_str(canvas, 2, 63, "OK: scan again");
    } else if(state->screen == ScreenPower) {
        bool on = furi_hal_power_is_otg_enabled();
        // La grande police n'a que des chiffres : le V est ecrit a cote
        canvas_set_font(canvas, FontBigNumbers);
        canvas_draw_str_aligned(canvas, 62, 36, AlignRight, AlignCenter, on ? "5" : "0");
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str(canvas, 65, 43, "V");
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 2, 63, on ? "OK: switch off (pin 1)" : "OK: switch on (pin 1)");
    } else {
        snprintf(line, sizeof(line), "%lu", (unsigned long)state->pulses_shown);
        canvas_set_font(canvas, FontBigNumbers);
        canvas_draw_str_aligned(canvas, 64, 32, AlignCenter, AlignCenter, line);
        canvas_set_font(canvas, FontSecondary);
        snprintf(line, sizeof(line), "%lu per minute", (unsigned long)state->cpm);
        canvas_draw_str_aligned(canvas, 64, 52, AlignCenter, AlignBottom, line);
        canvas_draw_str(canvas, 2, 63, furi_hal_power_is_otg_enabled() ? "falling edges, pin 2" : "5 V is off (screen 2)");
    }
    furi_mutex_release(state->mutex);
}

static void input_callback(InputEvent* event, void* context) {
    furi_message_queue_put(context, event, FuriWaitForever);
}

int32_t hardware_tour_app(void* p) {
    UNUSED(p);
    AppState* state = malloc(sizeof(AppState));
    memset(state, 0, sizeof(AppState));
    state->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    state->power = furi_record_open(RECORD_POWER);
    FuriMessageQueue* queue = furi_message_queue_alloc(8, sizeof(InputEvent));

    i2c_scan(state);
    // A7 partage la ligne d'interruption 7 avec l'UART (broche 14) qu'ecoute le service
    // Expansion du firmware : il faut le couper avant, sinon le Flipper plante
    Expansion* expansion = furi_record_open(RECORD_EXPANSION);
    expansion_disable(expansion);
    // A7 en entree avec tirage vers le haut : la sortie du compteur tire vers le bas a chaque coup
    furi_hal_gpio_init(&gpio_ext_pa7, GpioModeInterruptFall, GpioPullUp, GpioSpeedVeryHigh);
    furi_hal_gpio_add_int_callback(&gpio_ext_pa7, pulse_isr, state);

    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, draw_callback, state);
    view_port_input_callback_set(view_port, input_callback, queue);
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    InputEvent event;
    bool running = true;
    while(running) {
        bool got = furi_message_queue_get(queue, &event, 200) == FuriStatusOk;
        furi_mutex_acquire(state->mutex, FuriWaitForever);
        if(got && event.type == InputTypeShort) {
            if(event.key == InputKeyBack) running = false;
            if(event.key == InputKeyRight) state->screen = (state->screen + 1) % ScreenCount;
            if(event.key == InputKeyLeft) state->screen = (state->screen + ScreenCount - 1) % ScreenCount;
            if(event.key == InputKeyOk && state->screen == ScreenI2c) i2c_scan(state);
            if(event.key == InputKeyOk && state->screen == ScreenPower) {
                bool on = !power_is_otg_enabled(state->power);
                power_enable_otg(state->power, on);
                state->otg_mine = on;
                state->cpm_start_tick = furi_get_tick();
                state->cpm_start_pulses = state->pulses;
            }
        }
        // Coups par minute sur une fenetre glissante de 20 s
        uint32_t now = furi_get_tick();
        state->pulses_shown = state->pulses;
        if(now - state->cpm_start_tick >= 20000) {
            state->cpm = (state->pulses - state->cpm_start_pulses) * 3;
            state->cpm_start_tick = now;
            state->cpm_start_pulses = state->pulses;
        }
        furi_mutex_release(state->mutex);
        view_port_update(view_port);
    }

    // Tout ce qui survivrait a l'app : l'interruption, le service Expansion coupe et le 5 V
    furi_hal_gpio_remove_int_callback(&gpio_ext_pa7);
    furi_hal_gpio_init_simple(&gpio_ext_pa7, GpioModeAnalog);
    expansion_enable(expansion);
    furi_record_close(RECORD_EXPANSION);
    if(state->otg_mine) power_enable_otg(state->power, false);

    gui_remove_view_port(gui, view_port);
    view_port_free(view_port);
    furi_record_close(RECORD_GUI);
    furi_record_close(RECORD_POWER);
    furi_message_queue_free(queue);
    furi_mutex_free(state->mutex);
    free(state);
    return 0;
}
