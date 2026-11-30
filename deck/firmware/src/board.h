#pragma once

/*
 * Cablage du boitier Flippywood Deck.
 * Broches choisies pour exister a la fois sur l'ESP32-S3 Super Mini (GPIO 1 a 13, 43, 44)
 * et sur l'ESP32-S3 DevKitC-1.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

// Ecran SPI (11 et 12 sont les broches SPI natives de l'ESP32-S3 : jusqu'a 80 MHz)
#define PIN_TFT_SCLK 12
#define PIN_TFT_MOSI 11
#define PIN_TFT_CS   10
#define PIN_TFT_DC   9
#define PIN_TFT_RST  8
#define PIN_TFT_BL   7

// Boutons : entre la broche et GND (resistances de tirage internes)
#define PIN_BTN_UP    1
#define PIN_BTN_DOWN  2
#define PIN_BTN_LEFT  3
#define PIN_BTN_RIGHT 4
#define PIN_BTN_OK    5
#define PIN_BTN_BACK  6
#define PIN_BTN_MODE  13 // bouton lateral : couleurs, style, luminosite

// Liaison avec le Flipper (port GPIO du Flipper)
#define PIN_LINK_RX 44 // <- broche 13 du Flipper (TX)
#define PIN_LINK_TX 43 // -> broche 14 du Flipper (RX)

#ifndef DECK_PANEL_INVERT
#define DECK_PANEL_INVERT 0
#endif
#ifndef DECK_PANEL_BGR
#define DECK_PANEL_BGR 0
#endif
#ifndef DECK_ROTATION
#define DECK_ROTATION 1
#endif

class LGFX : public lgfx::LGFX_Device {
#if defined(DECK_PANEL_ILI9341)
    lgfx::Panel_ILI9341 _panel;
    static constexpr int PANEL_W = 240, PANEL_H = 320;
    static constexpr uint32_t SPI_HZ = 40000000;
#else
    lgfx::Panel_ST7796 _panel;
    static constexpr int PANEL_W = 320, PANEL_H = 480;
    static constexpr uint32_t SPI_HZ = 40000000;
#endif
    lgfx::Bus_SPI _bus;
    lgfx::Light_PWM _light;

public:
    LGFX(void) {
        {
            auto cfg = _bus.config();
            cfg.spi_host = SPI2_HOST;
            cfg.spi_mode = 0;
            cfg.freq_write = SPI_HZ;
            cfg.freq_read = 16000000;
            cfg.spi_3wire = false;
            cfg.use_lock = true;
            cfg.dma_channel = SPI_DMA_CH_AUTO;
            cfg.pin_sclk = PIN_TFT_SCLK;
            cfg.pin_mosi = PIN_TFT_MOSI;
            cfg.pin_miso = -1;
            cfg.pin_dc = PIN_TFT_DC;
            _bus.config(cfg);
            _panel.setBus(&_bus);
        }
        {
            auto cfg = _panel.config();
            cfg.pin_cs = PIN_TFT_CS;
            cfg.pin_rst = PIN_TFT_RST;
            cfg.pin_busy = -1;
            cfg.panel_width = PANEL_W;
            cfg.panel_height = PANEL_H;
            cfg.offset_x = 0;
            cfg.offset_y = 0;
            cfg.offset_rotation = 0;
            cfg.readable = false;
            cfg.invert = DECK_PANEL_INVERT;
            cfg.rgb_order = DECK_PANEL_BGR;
            cfg.dlen_16bit = false;
            cfg.bus_shared = false;
            _panel.config(cfg);
        }
        {
            auto cfg = _light.config();
            cfg.pin_bl = PIN_TFT_BL;
            cfg.invert = false;
            cfg.freq = 44100;
            cfg.pwm_channel = 7;
            _light.config(cfg);
            _panel.setLight(&_light);
        }
        setPanel(&_panel);
    }
};
