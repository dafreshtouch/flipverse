/*
 * Flippywood - src/deck.h
 * Utilise par : les cinq apps (moteur commun)
 *
 * Grand ecran : lien avec le boitier Flippywood Deck (voir deck.c et deck/README.md).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <furi.h>
#include <gui/gui.h>
#include <input/input.h>

typedef struct Deck Deck;

// Appele depuis le thread du lien quand une touche du boitier est actionnee
typedef void (*DeckInputCallback)(InputKey key, InputType type, void* context);

// NULL si le port serie est deja utilise par autre chose
Deck* deck_start(Gui* gui, const char* name, DeckInputCallback input_cb, void* input_ctx);
void deck_stop(Deck* deck);
bool deck_is_linked(const Deck* deck);
