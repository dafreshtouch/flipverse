/*
 * Flipverse - src/help_becquerel.c
 * Utilise par : Becquerel
 *
 * Textes d'aide de Becquerel, en anglais comme le reste de l'interface. Dans le menu,
 * maintenir OK sur une entree affiche son texte ; l'entree "Guide" affiche le guide general.
 * Ligne qui commence par '#' : intertitre. Caracteres ASCII seulement (polices du Flipper).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const char guide[] =
    "Becquerel is a Geiger counter: a Geiger-Muller tube module (about 25 euros, such as "
    "the RadiationD board with a J305 or M4011 tube) on the GPIO header. The Flipper powers "
    "it, counts its pulses, clicks and turns them into a dose rate.\n"
    "\n"
    "# How it works\n"
    "Each particle of radiation that crosses the tube makes a pulse. The Flipper counts "
    "them with an interrupt on pin A7. The counts per minute (CPM), divided by the "
    "sensitivity of the tube, give microsieverts per hour.\n"
    "\n"
    "# Starting\n"
    "Opening Counter, History or Dose switches the 5 V output on (pin 1) and starts "
    "counting; it goes on on every screen until you quit the app, which switches it off.\n"
    "While counting, expansion module detection (Settings, Expansion Modules) is paused: "
    "pin A7 shares its interrupt with the UART it listens on. It comes back when you quit.\n"
    "\n"
    "# Safety\n"
    "A hobby instrument for natural radioactivity, not a dosimeter: its reading depends on "
    "the type and energy of the radiation. Never open a source, never eat a sample.";

static const char counter[] =
    "Counts per minute over the last minute (est.: less than a minute so far), the dose "
    "rate, and its statistical uncertainty: with N counts it is about 1 / square root of N, "
    "so 100 counts give +-10%.\n"
    "\n"
    "The bar is logarithmic: natural background is about 0.05 to 0.3 uSv/h, depending on "
    "the rocks and the altitude; above 1 uSv/h is high.\n"
    "\n"
    "A click and a green flash for each count (see Tube). Red LED and beeps above the "
    "alarm level.";

static const char history[] =
    "Bars of the counts: per minute over the last two hours, or per second over the last "
    "minute (OK switches). Each minute is also written to geiger.csv on the SD card: date, "
    "counts per minute, uSv/h.";

static const char dose[] =
    "The dose received since the counting started, and how it compares with doses of "
    "everyday life: eating a banana (0.1 uSv, from its potassium 40), a dental X-ray "
    "(5 uSv), a flight from Paris to New York (40 uSv), a chest CT scan (7 mSv).\n"
    "\n"
    "The yearly dose from natural sources is about 2 to 3 mSv.";

static const char tube[] =
    "# Fields\n"
    "Tube: the tube of your module. The sensitivity (counts per minute for 1 uSv/h) is the "
    "usual one for cesium 137: J305 123, M4011 151, SBM-20 and STS-5 175. Custom: enter "
    "the value of your tube's datasheet.\n"
    "Alarm above: dose rate that turns the LED red and beeps.\n"
    "Clicks and LED flash: one per count.\n"
    "\n"
    "Up/Down: field. Left/Right: change.";

static const char wiring[] =
    "Connect the module to the GPIO header:\n"
    "pin 1 (5V) to 5V or VCC\n"
    "pin 8 (GND) to GND\n"
    "pin 2 (A7) to the pulse output (OUT, VIN or INT)\n"
    "\n"
    "# Signal level\n"
    "The pins of the Flipper are rated 3.3 V. Many modules pull their output up to 5 V: put "
    "a divider in between, 10 kOhm from the output to A7 and 20 kOhm from A7 to GND. An "
    "open collector output can go straight to A7 (the Flipper pulls it up).\n"
    "\n"
    "The pulses are low going: Becquerel counts falling edges.\n"
    "\n"
    "# Expansion modules\n"
    "A7 shares its interrupt line with the UART RX (pin 14), where the Flipper listens for "
    "expansion modules. Becquerel pauses that listening while it counts, so a module on the "
    "UART cannot be used at the same time.";

const HelpTopic help_topics[] = {
    {HelpGuide, 0, "BECQUEREL GUIDE", guide},
    {HelpMode, ModeGeiger, "COUNTER", counter},
    {HelpMode, ModeGeigerHistory, "HISTORY", history},
    {HelpMode, ModeGeigerDose, "DOSE", dose},
    {HelpMode, ModeGeigerTube, "TUBE & ALARM", tube},
    {HelpMode, ModeGeigerWiring, "WIRING", wiring},
};
const uint8_t help_topic_count = COUNT_OF(help_topics);
