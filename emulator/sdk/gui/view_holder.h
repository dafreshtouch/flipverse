/*
 * Flipverse - emulator/sdk/gui/view_holder.h
 *
 * ViewHolder: shows one view without a dispatcher (used by some system apps).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gui/gui.h>
#include <gui/view.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ViewHolder ViewHolder;
typedef void (*BackCallback)(void* context);

ViewHolder* view_holder_alloc(void);
void view_holder_free(ViewHolder* view_holder);
void view_holder_set_view(ViewHolder* view_holder, View* view);
void view_holder_set_free_callback(ViewHolder* view_holder, void (*free_callback)(void*), void* free_context);
void* view_holder_get_free_context(ViewHolder* view_holder);
void view_holder_set_back_callback(ViewHolder* view_holder, BackCallback back_callback, void* context);
void view_holder_attach_to_gui(ViewHolder* view_holder, Gui* gui);
void view_holder_start(ViewHolder* view_holder);
void view_holder_stop(ViewHolder* view_holder);
void view_holder_update(View* view, void* context);
void view_holder_send_to_front(ViewHolder* view_holder);

#ifdef __cplusplus
}
#endif
