/*
 * Flippywood - emulator/src/deck_stub.c
 *
 * Stand-in for src/deck.c, which drives the Flipper's GPIO serial port to mirror
 * the screen on the Flippywood Deck case. The emulator has no serial port: it
 * behaves as if a case were plugged in, so "Big screen" shows ON once switched on
 * (the 3D prototype, deck/prototype, shows the screen on its virtual case).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "deck.h"

struct Deck {
    int unused;
};

static Deck emu_deck;

Deck* deck_start(Gui* gui, const char* name, DeckInputCallback input_cb, void* input_ctx) {
    (void)gui;
    (void)name;
    (void)input_cb;
    (void)input_ctx;
    return &emu_deck;
}

void deck_stop(Deck* deck) {
    (void)deck;
}

bool deck_is_linked(const Deck* deck) {
    (void)deck;
    return true;
}
