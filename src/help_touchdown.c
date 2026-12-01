/*
 * Flipverse - src/help_touchdown.c
 * Utilise par : Touchdown
 *
 * Textes d'aide de Touchdown, en anglais comme le reste de l'interface. Dans le menu, maintenir
 * OK sur une entree affiche son texte ; l'entree "Guide" affiche le guide general.
 * Ligne qui commence par '#' : intertitre. Caracteres ASCII seulement (polices du Flipper).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const char guide[] =
    "Touchdown puts you in the cockpit of a light aircraft on final approach. Land on the "
    "runway as softly, as straight and as close to the aiming point as you can.\n"
    "\n"
    "# Controls\n"
    "Down: pull, the nose rises. Up: push, the nose drops.\n"
    "Left/Right: bank, the aircraft turns.\n"
    "Below 30 ft the power goes to idle and Left/Right become the rudder: yaw the nose onto "
    "the runway axis just before touching down.\n"
    "OK: go around (start again).\n"
    "\n"
    "# PAPI\n"
    "The four lights at the top (and the LED) show the glide slope: two white and two red "
    "is on the 3 degree slope, more white is too high, more red too low. The LED is green "
    "on the slope and red when too low.\n"
    "\n"
    "# Score\n"
    "Out of 1000: sink rate at touchdown, landing in the touchdown zone (150 to 450 m), "
    "distance from the centreline and alignment of the nose. Best scores are kept.";

static const char calm[] =
    "No wind. Learn the picture: keep the aiming point fixed in the windscreen, the PAPI on "
    "two white two red, and the speed near 65 kt. Flare at 30 ft by pulling gently.";

static const char crosswind[] =
    "A steady 12 kt crosswind. The aircraft drifts: turn into the wind and fly with a crab "
    "angle to stay on the centreline. In the flare, kick the rudder to line the nose up "
    "with the runway, or the gear takes the side load.";

static const char gusty[] =
    "A 10 kt crosswind with gusts and turbulence: the wings rock and the slope wanders. "
    "Small, early corrections.";

static const char short_field[] =
    "A 550 m runway: land early in the first third and slowly, or you will overrun the end. "
    "Aim for the threshold, cross it low and touch down soon after.";

const HelpTopic help_topics[] = {
    {HelpGuide, 0, "TOUCHDOWN GUIDE", guide},
    {HelpMode, ModeLandCalm, "CALM DAY", calm},
    {HelpMode, ModeLandCrosswind, "CROSSWIND", crosswind},
    {HelpMode, ModeLandGusty, "GUSTY", gusty},
    {HelpMode, ModeLandShort, "SHORT FIELD", short_field},
};
const uint8_t help_topic_count = COUNT_OF(help_topics);
