/*
 * Flipverse - emulator/sdk/gui/gui.h
 *
 * The GUI service: layers of view ports. Fullscreen covers everything; Window sits under\n * the status bar.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gui/canvas.h>
#include <gui/view_port.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RECORD_GUI "gui"

typedef enum {
    GuiLayerDesktop,
    GuiLayerWindow,
    GuiLayerStatusBarLeft,
    GuiLayerStatusBarRight,
    GuiLayerFullscreen,
    GuiLayerMAX,
} GuiLayer;

typedef struct Gui Gui;

void gui_add_view_port(Gui* gui, ViewPort* view_port, GuiLayer layer);
void gui_remove_view_port(Gui* gui, ViewPort* view_port);
void gui_view_port_send_to_front(Gui* gui, ViewPort* view_port);
void gui_view_port_send_to_back(Gui* gui, ViewPort* view_port);
Canvas* gui_direct_draw_acquire(Gui* gui);
void gui_direct_draw_release(Gui* gui);

/* Every frame the GUI sends to the screen: 1024 bytes in the u8g2 layout (8 bands of 8 rows,
 * byte = band * 128 + x, bit n = row band * 8 + n, 1 = black). Called in the GUI thread. */
typedef void (*GuiCanvasCommitCallback)(uint8_t* data, size_t size, CanvasOrientation orientation, void* context);
void gui_add_framebuffer_callback(Gui* gui, GuiCanvasCommitCallback callback, void* context);
void gui_remove_framebuffer_callback(Gui* gui, GuiCanvasCommitCallback callback, void* context);

#ifdef __cplusplus
}
#endif
