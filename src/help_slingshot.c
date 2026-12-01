/*
 * Flipverse - src/help_slingshot.c
 * Utilise par : Slingshot
 *
 * Textes d'aide de Slingshot, en anglais comme le reste de l'interface. Dans le menu, maintenir
 * OK sur une entree affiche son texte ; l'entree "Guide" affiche le guide general.
 * Ligne qui commence par '#' : intertitre. Caracteres ASCII seulement (polices du Flipper).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const char guide[] =
    "Slingshot is a puzzle game of gravity assists. Launch a probe from the square pad and "
    "reach the target circle, bending its path around the planets, with as little fuel as "
    "possible.\n"
    "\n"
    "# Keys\n"
    "On the level grid: arrows and OK.\n"
    "Aiming: Left/Right turn the launcher (hold: faster), Up/Down set the power, OK "
    "launches. The dotted line shows the start of the path.\n"
    "In flight: OK fires a boost along the path, when the level gives you one (3 fuel).\n"
    "\n"
    "# Stars\n"
    "Fuel is the launch power plus the boosts. Three stars at par plus 2 or less, par is "
    "the least power that wins, found by a computer that tried every shot. A level opens "
    "when the previous one is won.\n"
    "\n"
    "# Physics\n"
    "Each planet pulls the probe with the inverse square law. A planet on an orbit moves "
    "while you aim: fly behind it as it passes and it throws the probe forward, as Voyager "
    "did at Jupiter. Flights end after 15 seconds.";

const HelpTopic help_topics[] = {
    {HelpGuide, 0, "SLINGSHOT GUIDE", guide},
    {HelpMode, ModeSlingshot, "SLINGSHOT", guide},
};
const uint8_t help_topic_count = COUNT_OF(help_topics);
