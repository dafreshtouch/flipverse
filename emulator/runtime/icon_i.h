/*
 * Flipverse - emulator/runtime/icon_i.h
 *
 * Icon layout. emulator/build.py writes icons in this layout from the PNG files of an
 * app's fap_icon_assets folder: one XBM bitmap per frame (rows padded to bytes, bit 0 on
 * the left, set bits are black pixels). A placeholder icon only has a size: it stands for
 * a firmware icon the emulator does not ship.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gui/icon.h>
#include <gui/icon_animation.h>

struct Icon {
    const uint16_t width;
    const uint16_t height;
    const uint8_t frame_count;
    const uint8_t frame_rate;
    const uint8_t* const* frames;
    const uint8_t placeholder;
};

const Icon* emu_icon_animation_icon(IconAnimation* animation);
uint32_t emu_icon_animation_frame(IconAnimation* animation);
