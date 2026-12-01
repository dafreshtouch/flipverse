/*
 * Flipverse - emulator/runtime/hw.c
 *
 * The hardware of the GPIO header, with simulated devices (sim.h):
 * - I2C: the external bus (C0 SCL, C1 SDA) with a BMP280 at 0x76 and an MPU6050 at 0x68.
 *   As in the firmware the bus must be acquired, and addresses are 7-bit << 1;
 * - GPIO: pin modes, reads, writes, and interrupt callbacks. A Geiger tube on A7 pulses it
 *   when the 5 V output is on;
 * - power: the 5 V output (OTG), from furi_hal_power or the power service;
 * - Sub-GHz: the CC1101 receiver with its asynchronous capture; an RS41 radiosonde
 *   (sim_rs41.c) transmits on its frequency, elsewhere the demodulator gives noise;
 * - the serial ports are in serial.c, which this thread also runs.
 * Interrupt callbacks run in the HwSim thread in "interrupt mode": a blocking call, a mutex
 * or a log there crash the app, as they would on a Flipper. The thread starts only when an
 * app registers a callback, so apps without hardware keep exactly the same threads.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <lib/subghz/devices/cc1101_configs.h>
#include <power/power_service/power.h>
#include <expansion/expansion.h>

#include "runtime.h"
#include "sim.h"

static uint8_t hw_wake; // objet d'attente du thread HwSim

static void hw_changed(void) {
    emu_wake(&hw_wake);
}

/* ---------- Alimentation 5 V ---------- */

struct Power {
    int unused;
};

static Power power_record;
static bool otg;

static void otg_set(bool on) {
    otg = on;
    sim_set(SimOtg, on ? 1.0 : 0.0);
    sim_mark_used(SIM_USED_OTG);
    emu_wake(&hw_wake);
}

bool furi_hal_power_enable_otg(void) {
    otg_set(true);
    return true;
}

void furi_hal_power_disable_otg(void) {
    otg_set(false);
}

bool furi_hal_power_is_otg_enabled(void) {
    return otg;
}

void power_enable_otg(Power* power, bool enable) {
    UNUSED(power);
    otg_set(enable);
}

bool power_is_otg_enabled(Power* power) {
    UNUSED(power);
    return otg;
}

/* ---------- I2C ---------- */

struct FuriHalI2cBusHandle {
    int bus; // 0 alimentation (interne), 1 externe
};

const FuriHalI2cBusHandle furi_hal_i2c_handle_power = {0};
const FuriHalI2cBusHandle furi_hal_i2c_handle_external = {1};

static const FuriHalI2cBusHandle* bus_owner;
static const SimI2cDevice* const devices[] = {&sim_bmp280, &sim_mpu6050};
static bool was_connected[COUNT_OF(devices)];

void furi_hal_i2c_acquire(const FuriHalI2cBusHandle* handle) {
    furi_check(handle);
    if(bus_owner == handle) furi_crash("furi_hal_i2c_acquire twice without release (deadlock on a Flipper)");
    bus_owner = handle;
    sim_mark_used(SIM_USED_I2C);
}

void furi_hal_i2c_release(const FuriHalI2cBusHandle* handle) {
    if(bus_owner != handle) furi_crash("furi_hal_i2c_release of a bus that is not acquired");
    bus_owner = NULL;
}

// Le peripherique qui repond a cette adresse (8 bits, comme dans le firmware), ou NULL
static const SimI2cDevice* device_at(const FuriHalI2cBusHandle* handle, uint8_t address) {
    if(bus_owner != handle) furi_crash("I2C transfer without furi_hal_i2c_acquire (crashes on a Flipper)");
    emu_preempt_point();
    if(handle->bus != 1) return NULL;
    const SimI2cDevice* found = NULL;
    for(size_t i = 0; i < COUNT_OF(devices); i++) {
        bool connected = sim_connected(devices[i]->param);
        // Rebranche : il redemarre comme a la mise sous tension
        if(connected && !was_connected[i]) devices[i]->reset();
        was_connected[i] = connected;
        if(connected && devices[i]->address == address >> 1) found = devices[i];
        if(connected && devices[i]->address == address && !found) {
            static bool hinted;
            if(!hinted) {
                hinted = true;
                emu_logf(FuriLogLevelWarn, "no I2C device at 0x%02X, but one at 0x%02X: addresses are 7-bit << 1",
                         address >> 1, address);
            }
        }
    }
    return found;
}

bool furi_hal_i2c_tx(const FuriHalI2cBusHandle* handle, uint8_t address, const uint8_t* data, size_t size, uint32_t timeout) {
    UNUSED(timeout);
    const SimI2cDevice* dev = device_at(handle, address);
    if(!dev) return false;
    dev->write(data, size, furi_get_tick());
    return true;
}

bool furi_hal_i2c_rx(const FuriHalI2cBusHandle* handle, uint8_t address, uint8_t* data, size_t size, uint32_t timeout) {
    UNUSED(timeout);
    const SimI2cDevice* dev = device_at(handle, address);
    if(!dev) return false;
    dev->read(data, size, furi_get_tick());
    return true;
}

bool furi_hal_i2c_tx_ext(const FuriHalI2cBusHandle* handle, uint16_t address, bool ten_bit, const uint8_t* data, size_t size,
                         FuriHalI2cBegin begin, FuriHalI2cEnd end, uint32_t timeout) {
    UNUSED(ten_bit);
    UNUSED(begin);
    UNUSED(end);
    return furi_hal_i2c_tx(handle, (uint8_t)address, data, size, timeout);
}

bool furi_hal_i2c_rx_ext(const FuriHalI2cBusHandle* handle, uint16_t address, bool ten_bit, uint8_t* data, size_t size,
                         FuriHalI2cBegin begin, FuriHalI2cEnd end, uint32_t timeout) {
    UNUSED(ten_bit);
    UNUSED(begin);
    UNUSED(end);
    return furi_hal_i2c_rx(handle, (uint8_t)address, data, size, timeout);
}

bool furi_hal_i2c_trx(const FuriHalI2cBusHandle* handle, uint8_t address, const uint8_t* tx_data, size_t tx_size,
                      uint8_t* rx_data, size_t rx_size, uint32_t timeout) {
    return furi_hal_i2c_tx(handle, address, tx_data, tx_size, timeout) &&
           furi_hal_i2c_rx(handle, address, rx_data, rx_size, timeout);
}

bool furi_hal_i2c_is_device_ready(const FuriHalI2cBusHandle* handle, uint8_t i2c_addr, uint32_t timeout) {
    UNUSED(timeout);
    return device_at(handle, i2c_addr) != NULL;
}

bool furi_hal_i2c_read_reg_8(const FuriHalI2cBusHandle* handle, uint8_t i2c_addr, uint8_t reg_addr, uint8_t* data,
                             uint32_t timeout) {
    return furi_hal_i2c_trx(handle, i2c_addr, &reg_addr, 1, data, 1, timeout);
}

bool furi_hal_i2c_read_reg_16(const FuriHalI2cBusHandle* handle, uint8_t i2c_addr, uint8_t reg_addr, uint16_t* data,
                              uint32_t timeout) {
    uint8_t buf[2];
    if(!furi_hal_i2c_trx(handle, i2c_addr, &reg_addr, 1, buf, 2, timeout)) return false;
    *data = (uint16_t)((buf[0] << 8) | buf[1]);
    return true;
}

bool furi_hal_i2c_read_mem(const FuriHalI2cBusHandle* handle, uint8_t i2c_addr, uint8_t mem_addr, uint8_t* data,
                           size_t len, uint32_t timeout) {
    return furi_hal_i2c_trx(handle, i2c_addr, &mem_addr, 1, data, len, timeout);
}

bool furi_hal_i2c_write_reg_8(const FuriHalI2cBusHandle* handle, uint8_t i2c_addr, uint8_t reg_addr, uint8_t data,
                              uint32_t timeout) {
    uint8_t buf[2] = {reg_addr, data};
    return furi_hal_i2c_tx(handle, i2c_addr, buf, 2, timeout);
}

bool furi_hal_i2c_write_reg_16(const FuriHalI2cBusHandle* handle, uint8_t i2c_addr, uint8_t reg_addr, uint16_t data,
                               uint32_t timeout) {
    uint8_t buf[3] = {reg_addr, (uint8_t)(data >> 8), (uint8_t)(data & 0xFF)};
    return furi_hal_i2c_tx(handle, i2c_addr, buf, 3, timeout);
}

bool furi_hal_i2c_write_mem(const FuriHalI2cBusHandle* handle, uint8_t i2c_addr, uint8_t mem_addr, const uint8_t* data,
                            size_t len, uint32_t timeout) {
    uint8_t buf[64];
    if(len + 1 > sizeof(buf)) return false;
    buf[0] = mem_addr;
    memcpy(buf + 1, data, len);
    return furi_hal_i2c_tx(handle, i2c_addr, buf, len + 1, timeout);
}

/* ---------- GPIO ---------- */

static uint8_t gpio_port; // marque les broches du connecteur
const GpioPin gpio_ext_pc0 = {&gpio_port, 0};
const GpioPin gpio_ext_pc1 = {&gpio_port, 1};
const GpioPin gpio_ext_pc3 = {&gpio_port, 2};
const GpioPin gpio_ext_pb2 = {&gpio_port, 3};
const GpioPin gpio_ext_pb3 = {&gpio_port, 4};
const GpioPin gpio_ext_pa4 = {&gpio_port, 5};
const GpioPin gpio_ext_pa6 = {&gpio_port, 6};
const GpioPin gpio_ext_pa7 = {&gpio_port, 7};
#define PIN_GEIGER 7

typedef struct {
    GpioMode mode;
    GpioPull pull;
    bool out;
    GpioExtiCallback callback;
    void* context;
    bool enabled;
} PinState;

static PinState pins[8];

/* Lignes d'interruption (EXTI) : le STM32 n'en a qu'une par numero de broche (A7, B7, C7...
 * partagent la ligne 7), et le firmware en tient deja plusieurs : les boutons OK (H3) et Down
 * (C6), Up, Left, Right et Back (lignes 10 a 13), et le service Expansion qui ecoute l'UART
 * (RX = B7, broche 14) tant qu'on ne l'a pas desactive. Une seconde inscription sur une ligne
 * prise fait planter le Flipper (furi_check dans furi_hal_gpio_add_int_callback) : on fait de
 * meme. */
static const uint8_t pin_exti[8] = {0, 1, 3, 2, 3, 4, 6, 7}; // C0 C1 C3 B2 B3 A4 A6 A7

struct Expansion {
    bool disabled;
};
static Expansion expansion_record;

void expansion_enable(Expansion* instance) {
    furi_check(instance);
    instance->disabled = false;
}

void expansion_disable(Expansion* instance) {
    furi_check(instance);
    instance->disabled = true;
}

bool expansion_is_connected(Expansion* instance) {
    furi_check(instance);
    return false;
}

// Qui tient la ligne EXTI `line` dans le firmware (NULL : libre)
static const char* firmware_exti_owner(uint8_t line) {
    switch(line) {
    case 3:
        return "the OK button (H3)";
    case 6:
        return "the Down button (C6)";
    case 7:
        return expansion_record.disabled ? NULL : "the Expansion service (USART RX, pin 14): call expansion_disable() first";
    default:
        return line >= 10 && line <= 13 ? "a button" : NULL;
    }
}

static PinState* pin_of(const GpioPin* gpio) {
    if(!gpio || gpio->port != &gpio_port || gpio->pin >= COUNT_OF(pins)) return NULL;
    return &pins[gpio->pin];
}

void furi_hal_gpio_init(const GpioPin* gpio, const GpioMode mode, const GpioPull pull, const GpioSpeed speed) {
    UNUSED(speed);
    PinState* p = pin_of(gpio);
    if(!p) return;
    p->mode = mode;
    p->pull = pull;
    emu_wake(&hw_wake);
}

void furi_hal_gpio_init_simple(const GpioPin* gpio, const GpioMode mode) {
    furi_hal_gpio_init(gpio, mode, GpioPullNo, GpioSpeedLow);
}

static void hw_thread_start(void);

void furi_hal_gpio_add_int_callback(const GpioPin* gpio, GpioExtiCallback cb, void* ctx) {
    PinState* p = pin_of(gpio);
    if(!p) return;
    if(p->callback) furi_crash("furi_hal_gpio_add_int_callback: this pin already has a callback");
    static char why[200];
    uint8_t line = pin_exti[gpio->pin];
    const char* owner = firmware_exti_owner(line);
    for(size_t i = 0; i < COUNT_OF(pins) && !owner; i++) {
        if(pins[i].callback && pin_exti[i] == line) owner = "another pin of the app";
    }
    if(owner) {
        snprintf(why, sizeof(why), "furi_check failed: EXTI line %u is used by %s (this crashes a real Flipper)",
                 (unsigned)line, owner);
        furi_crash(why);
    }
    p->callback = cb;
    p->context = ctx;
    p->enabled = true;
    sim_mark_used(SIM_USED_GPIO);
    hw_thread_start();
    emu_wake(&hw_wake);
}

void furi_hal_gpio_enable_int_callback(const GpioPin* gpio) {
    PinState* p = pin_of(gpio);
    if(p && p->callback) p->enabled = true;
}

void furi_hal_gpio_disable_int_callback(const GpioPin* gpio) {
    PinState* p = pin_of(gpio);
    if(p) p->enabled = false;
}

void furi_hal_gpio_remove_int_callback(const GpioPin* gpio) {
    PinState* p = pin_of(gpio);
    if(!p) return;
    p->callback = NULL;
    p->context = NULL;
    p->enabled = false;
}

void furi_hal_gpio_write(const GpioPin* gpio, const bool state) {
    PinState* p = pin_of(gpio);
    if(p) p->out = state;
}

bool furi_hal_gpio_read(const GpioPin* gpio) {
    PinState* p = pin_of(gpio);
    if(!p) return false;
    if(p->mode == GpioModeOutputPushPull || p->mode == GpioModeOutputOpenDrain) return p->out;
    // La sortie du compteur Geiger est haute au repos (ses impulsions durent ~100 us)
    if(gpio->pin == PIN_GEIGER && otg && sim_connected(SimGeiger)) return true;
    return p->pull == GpioPullUp;
}

/* ---------- Compteur Geiger ---------- */

static uint32_t geiger_next;
static uint32_t geiger_index;
static uint32_t geiger_since; // mise sous tension
static bool geiger_powered;

uint32_t sim_geiger_next(uint32_t now, bool powered) {
    double cpm = sim_get(SimCpm);
    if(!powered || !sim_connected(SimGeiger) || cpm <= 0.0) {
        geiger_powered = false;
        geiger_next = 0;
        return 0;
    }
    if(!geiger_powered) {
        // La haute tension du tube met environ une seconde a monter
        geiger_powered = true;
        geiger_since = now;
        geiger_next = 0;
    }
    if(!geiger_next) {
        uint32_t base = now > geiger_since + 1000 ? now : geiger_since + 1000;
        double interval = -sim_log(sim_uniform(0x6E16u, geiger_index)) * 60000.0 / cpm;
        geiger_next = base + (uint32_t)(interval < 1.0 ? 1.0 : interval);
    }
    return geiger_next;
}

void sim_geiger_fired(void) {
    double interval = -sim_log(sim_uniform(0x6E16u, ++geiger_index)) * 60000.0 / sim_get(SimCpm);
    geiger_next += (uint32_t)(interval < 1.0 ? 1.0 : interval);
    sim_set(SimPulses, sim_get(SimPulses) + 1.0);
}

static void run_interrupt(PinState* p) {
    emu_isr_enter();
    p->callback(p->context);
    emu_isr_leave();
}

static void geiger_pulse(void) {
    PinState* p = &pins[PIN_GEIGER];
    if(p->callback && p->enabled) {
        // Impulsion basse : front descendant puis montant
        if(p->mode == GpioModeInterruptFall || p->mode == GpioModeInterruptRiseFall) run_interrupt(p);
        if(p->mode == GpioModeInterruptRise || p->mode == GpioModeInterruptRiseFall) run_interrupt(p);
    }
    sim_geiger_fired();
}

/* ---------- Radio Sub-GHz ---------- */

// Presets du firmware (registre, valeur, ..., 0, 0, table PA)
const uint8_t subghz_device_cc1101_preset_2fsk_dev2_38khz_async_regs[] = {
    0x02, 0x0D, 0x0B, 0x06, 0x08, 0x32, 0x07, 0x04, 0x14, 0x00, 0x13, 0x02, 0x12, 0x04, 0x11, 0x83, 0x10, 0x67, 0x15, 0x04,
    0x18, 0x18, 0x19, 0x16, 0x1D, 0x91, 0x1C, 0x00, 0x1B, 0x07, 0x20, 0xFB, 0x22, 0x10, 0x21, 0x56, 0x00, 0x00, 0xC0, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
const uint8_t subghz_device_cc1101_preset_ook_650khz_async_regs[] = {
    0x02, 0x0D, 0x03, 0x07, 0x08, 0x32, 0x0B, 0x06, 0x14, 0x00, 0x13, 0x00, 0x12, 0x30, 0x11, 0x32, 0x10, 0x17, 0x18, 0x18,
    0x19, 0x18, 0x1D, 0x91, 0x1C, 0x00, 0x1B, 0x07, 0x20, 0xFB, 0x22, 0x11, 0x21, 0xB6, 0x00, 0x00, 0x00, 0xC0, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};

static struct {
    bool rx;
    uint32_t freq;
    double bw_hz; // bande passante du filtre de reception (MDMCFG4)
    FuriHalSubGhzCaptureCallback callback;
    void* context;
    uint32_t boot_unix; // instant du tick 0
    uint64_t bit; // prochain bit du signal (4800 par seconde depuis le tick 0)
    uint64_t cursor_us; // fin de ce qui a deja ete livre
    uint32_t noise_n;
    bool noise_level;
    uint64_t cached_sec;
    uint8_t frame[RS41_FRAME];
    double p_err;
} radio = {.bw_hz = 270833.0, .cached_sec = UINT64_MAX};

void furi_hal_subghz_reset(void) {
    radio.rx = false;
}

void furi_hal_subghz_idle(void) {
    radio.rx = false;
}

void furi_hal_subghz_sleep(void) {
    radio.rx = false;
}

void furi_hal_subghz_rx(void) {
    radio.rx = true;
    sim_mark_used(SIM_USED_SUBGHZ);
}

void furi_hal_subghz_flush_rx(void) {
}

void furi_hal_subghz_load_custom_preset(const uint8_t* preset) {
    furi_check(preset);
    for(size_t i = 0; i < 128 && (preset[i] || preset[i + 1]); i += 2) {
        if(preset[i] == 0x10) {
            // Bande passante : 26 MHz / (8 (4 + CHANBW_M) 2^CHANBW_E)
            uint8_t e = preset[i + 1] >> 6, m = (preset[i + 1] >> 4) & 3;
            radio.bw_hz = 26e6 / (8.0 * (4 + m) * (double)(1 << e));
        }
    }
}

bool furi_hal_subghz_is_frequency_valid(uint32_t value) {
    return (value >= 300000000 && value <= 348000000) || (value >= 387000000 && value <= 464000000) ||
           (value >= 779000000 && value <= 928000000);
}

uint32_t furi_hal_subghz_set_frequency(uint32_t value) {
    radio.freq = value;
    return value;
}

uint32_t furi_hal_subghz_set_frequency_and_path(uint32_t value) {
    return furi_hal_subghz_set_frequency(value);
}

void furi_hal_subghz_set_path(FuriHalSubGhzPath path) {
    UNUSED(path);
}

static uint32_t now_unix_s(void) {
    if(!radio.boot_unix) radio.boot_unix = emu_rtc_timestamp() - furi_get_tick() / 1000;
    return radio.boot_unix + furi_get_tick() / 1000;
}

// Ecart entre la radio et la sonde (Hz), et le niveau recu
static double sonde_offset(void) {
    double f = sim_get(SimSondeMhz) * 1e6;
    return radio.freq > f ? radio.freq - f : f - radio.freq;
}

float furi_hal_subghz_get_rssi(void) {
    double rssi = -118.0 + 2.0 * sim_noise(0x5155u, furi_get_tick() / 50);
    if(radio.rx && sim_connected(SimSonde) && sonde_offset() < radio.bw_hz / 2.0) {
        // Le niveau baisse vers les bords du filtre : le pic est sur la frequence de la sonde
        double k = sonde_offset() / (radio.bw_hz / 2.0);
        double s = sim_rs41_rssi(now_unix_s()) - 20.0 * k * k;
        if(s > rssi) rssi = s;
    }
    sim_set(SimRssi, rssi);
    return (float)rssi;
}

uint8_t furi_hal_subghz_get_lqi(void) {
    return 0;
}

static int32_t hw_thread(void* context);
static void hw_thread_start(void);

void furi_hal_subghz_start_async_rx(FuriHalSubGhzCaptureCallback callback, void* context) {
    radio.callback = callback;
    radio.context = context;
    radio.rx = true;
    radio.cursor_us = (uint64_t)furi_get_tick() * 1000;
    radio.bit = radio.cursor_us * 3 / 625 + 1;
    sim_mark_used(SIM_USED_SUBGHZ);
    hw_thread_start();
    emu_wake(&hw_wake);
}

void furi_hal_subghz_stop_async_rx(void) {
    radio.callback = NULL;
}

static uint64_t bit_time_us(uint64_t n) {
    return n * 625 / 3; // 4800 bits par seconde
}

static int bit_at(uint64_t n) {
    uint64_t sec = n / RS41_BAUD;
    uint32_t i = (uint32_t)(n % RS41_BAUD);
    if(sec != radio.cached_sec) {
        radio.cached_sec = sec;
        uint32_t unix_s = radio.boot_unix + (uint32_t)sec;
        sim_rs41_frame(unix_s, radio.frame);
        // Taux d'erreur selon le niveau recu : presque nul au-dessus de -108 dBm, la moitie vers -118
        double rssi = sim_rs41_rssi(unix_s);
        radio.p_err = 0.5 / (1.0 + sim_exp((rssi + 116.0) / 1.2));
    }
    // La trame occupe le debut de chaque seconde, puis des bits alternes
    int b = i < RS41_FRAME * 8 ? (radio.frame[i / 8] >> (i % 8)) & 1 : (int)(i & 1);
    if(sim_uniform(0x4141u, (uint32_t)n) < radio.p_err) b ^= 1;
    return b;
}

static void deliver(bool level, uint32_t duration) {
    emu_isr_enter();
    radio.callback(level, duration, radio.context);
    emu_isr_leave();
}

// Livre au callback tout ce que le demodulateur a sorti jusqu'a maintenant
static void radio_run(void) {
    uint64_t now_us = (uint64_t)furi_get_tick() * 1000;
    now_unix_s();
    bool signal = radio.rx && sim_connected(SimSonde) && sonde_offset() < radio.bw_hz / 4.0;
    while(radio.callback && radio.cursor_us < now_us) {
        if(signal) {
            if(bit_time_us(radio.bit) < radio.cursor_us) radio.bit = radio.cursor_us * 3 / 625 + 1;
            int level = bit_at(radio.bit);
            uint64_t end = radio.bit + 1;
            while(end - radio.bit < 64 && bit_at(end) == level) end++;
            if(bit_time_us(end) > now_us) break; // la suite n'est pas encore arrivee
            uint64_t start = radio.cursor_us > bit_time_us(radio.bit) ? radio.cursor_us : bit_time_us(radio.bit);
            deliver(level != 0, (uint32_t)(bit_time_us(end) - start));
            radio.bit = end;
            radio.cursor_us = bit_time_us(end);
        } else {
            // Rien a recevoir : le demodulateur bascule au hasard
            uint32_t d = 40 + (uint32_t)(460.0 * sim_uniform(0x9015u, radio.noise_n++));
            if(radio.cursor_us + d > now_us) break;
            radio.noise_level = !radio.noise_level;
            deliver(radio.noise_level, d);
            radio.cursor_us += d;
        }
    }
}

/* ---------- Thread du materiel ---------- */

static int32_t hw_thread(void* context) {
    UNUSED(context);
    for(;;) {
        uint32_t now = furi_get_tick();
        uint32_t next = sim_geiger_next(now, otg);
        if(next && (int32_t)(next - now) <= 0) {
            geiger_pulse();
            continue;
        }
        uint32_t wait = next ? next - now : FuriWaitForever;
        uint32_t serial = emu_serial_run(now);
        if(serial < wait) wait = serial;
        if(radio.callback) {
            radio_run();
            if(wait > 5) wait = 5; // le recepteur livre toutes les 5 ms
        }
        emu_block(&hw_wake, wait);
    }
    return 0;
}

void emu_hw_thread_start(void) {
    hw_thread_start();
}

void emu_hw_wake(void) {
    emu_wake(&hw_wake);
}

static void hw_thread_start(void) {
    static bool started;
    if(!started) {
        started = true;
        emu_thread_spawn("HwSim", 1024, hw_thread, NULL);
    }
}

/* ---------- Demarrage et fin de l'app ---------- */

void emu_hw_boot(void) {
    furi_record_create(RECORD_POWER, &power_record);
    furi_record_create(RECORD_EXPANSION, &expansion_record);
    sim_on_change = hw_changed;
}

void emu_hw_app_exited(void) {
    for(size_t i = 0; i < COUNT_OF(pins); i++) {
        if(pins[i].callback) {
            emu_logf(FuriLogLevelError, "a GPIO interrupt callback is still set after the app exit (crashes on a Flipper)");
            pins[i].callback = NULL;
            pins[i].enabled = false;
        }
    }
    if(bus_owner) {
        emu_logf(FuriLogLevelError, "the I2C bus is still acquired after the app exit (other apps would hang)");
        bus_owner = NULL;
    }
    if(otg) {
        emu_logf(FuriLogLevelWarn, "the 5 V output (OTG) is still on after the app exit");
        otg_set(false);
    }
    if(radio.callback) {
        emu_logf(FuriLogLevelError, "Sub-GHz async reception still running after the app exit (crashes on a Flipper)");
        radio.callback = NULL;
    }
    radio.rx = false;
    emu_serial_app_exited();
    if(expansion_record.disabled) {
        emu_logf(FuriLogLevelWarn, "the Expansion service is still disabled after the app exit (call expansion_enable())");
        expansion_record.disabled = false;
    }
}
