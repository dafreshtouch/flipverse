/*
 * Flipverse - emulator/runtime/elements_i.h
 *
 * Shared by the GUI modules: key glyphs and text fitting.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gui/canvas.h>

extern const Icon emu_icon_button_left;
extern const Icon emu_icon_button_right;
extern const Icon emu_icon_button_center;
extern const Icon emu_icon_button_up;
extern const Icon emu_icon_button_down;

size_t emu_chars_to_fit(Canvas* canvas, Align horizontal, const char* text, int32_t x);
