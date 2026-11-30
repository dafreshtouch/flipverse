/*
 * Flippywood - emulator/src/deck_stub.c
 *
 * Stand-in for src/deck.c, which drives the Flipper's GPIO serial port to mirror
 * the screen on the Flippywood Deck case. The emulator has no serial port: the
 * link never opens, so "Big screen" shows Busy once switched on.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "deck.h"

Deck* deck_start(Gui* gui, const char* name, DeckInputCallback input_cb, void* input_ctx) {
    (void)gui;
    (void)name;
    (void)input_cb;
    (void)input_ctx;
    return NULL;
}

void deck_stop(Deck* deck) {
    (void)deck;
}

bool deck_is_linked(const Deck* deck) {
    (void)deck;
    return false;
}
