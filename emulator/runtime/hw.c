/*
 * Flipverse - emulator/runtime/hw.c
 *
 * The hardware of the GPIO header, with simulated devices (sim.h):
 * - I2C: the external bus (C0 SCL, C1 SDA) with a BMP280 at 0x76 and an MPU6050 at 0x68.
 *   As in the firmware the bus must be acquired, and addresses are 7-bit << 1;
 * - GPIO: pin modes, reads, writes, and interrupt callbacks. A Geiger tube on A7 pulses it
 *   when the 5 V output is on;
 * - power: the 5 V output (OTG), from furi_hal_power or the power service.
 * Interrupt callbacks run in the HwSim thread in "interrupt mode": a blocking call, a mutex
 * or a log there crash the app, as they would on a Flipper. The thread starts only when an
 * app registers a callback, so apps without hardware keep exactly the same threads.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <power/power_service/power.h>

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

static int32_t hw_thread(void* context);

void furi_hal_gpio_add_int_callback(const GpioPin* gpio, GpioExtiCallback cb, void* ctx) {
    PinState* p = pin_of(gpio);
    if(!p) return;
    if(p->callback) furi_crash("furi_hal_gpio_add_int_callback: this pin already has a callback");
    p->callback = cb;
    p->context = ctx;
    p->enabled = true;
    sim_mark_used(SIM_USED_GPIO);
    static bool started;
    if(!started) {
        started = true;
        emu_thread_spawn("HwSim", 1024, hw_thread, NULL);
    }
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
        emu_block(&hw_wake, next ? next - now : FuriWaitForever);
    }
    return 0;
}

/* ---------- Demarrage et fin de l'app ---------- */

void emu_hw_boot(void) {
    furi_record_create(RECORD_POWER, &power_record);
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
}
