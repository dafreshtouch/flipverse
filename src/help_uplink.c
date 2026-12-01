/*
 * Flipverse - src/help_uplink.c
 * Utilise par : Uplink
 *
 * Textes d'aide d'Uplink, en anglais comme le reste de l'interface. Dans le menu, maintenir
 * OK sur une entree affiche son texte ; l'entree "Guide" affiche le guide general.
 * Ligne qui commence par '#' : intertitre. Caracteres ASCII seulement (polices du Flipper).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const char guide[] =
    "Uplink is a companion for working amateur radio satellites: when they pass, where to "
    "point the antenna, and which frequencies to set on the radio, corrected for the "
    "Doppler effect.\n"
    "\n"
    "# You need\n"
    "An amateur radio licence to transmit, a dual band radio (VHF and UHF), and a small "
    "handheld antenna such as an Arrow or a home made Yagi. Listening needs no licence.\n"
    "\n"
    "# Orbits\n"
    "Computed on the Flipper with SGP4 from orbital elements built into the app and "
    "updated each week in the source. Newer ones: copy tle_ham.txt (from the data release, "
    "or AMSAT's nasabare.txt renamed) to apps_data/flipverse/. The place is the Home zone, "
    "last entry of the menu.\n"
    "\n"
    "# Frequencies\n"
    "From AMSAT. Satellites age and change: check amsat.org before a pass.";

static const char sats[] =
    "The satellites of Uplink and their next pass over the Home zone: the time left before "
    "it rises (AOS) and its highest elevation. Passes above 30 degrees are the easy ones.\n"
    "\n"
    "Up/Down: satellite. OK: Live.";

static const char live[] =
    "# Pointing\n"
    "The arrow on the compass rose is the azimuth (N on top), the bar the elevation. Point "
    "the antenna there, and follow the satellite across the sky.\n"
    "\n"
    "# Doppler\n"
    "A satellite at 7 km/s shifts its frequency: up to 10 kHz on 70 cm. RX: the frequency "
    "to listen to now. TX: the frequency to transmit on, so that the satellite hears its "
    "own. The shift goes from + (approaching) to - (leaving).\n"
    "For FM satellites the frequencies are rounded to the 5 kHz channels of most radios, "
    "and a short beep tells you when to change channel. OK: exact frequencies.\n"
    "\n"
    "Left/Right: satellite. A long beep when it rises.";

static const char passes[] =
    "The passes of the next three days for the chosen satellite, and the track of each in "
    "the sky: horizon on the circle, zenith in the middle, north on top, the dot where it "
    "rises.\n"
    "\n"
    "Up/Down: pass. Left/Right: satellite.";

static const char freqs[] =
    "Uplink and downlink of each satellite, and the access tone (CTCSS) of the FM "
    "repeaters. LIN: linear transponder, SSB and CW, inverting (the higher you transmit, "
    "the lower it comes down); the frequencies are the middle of the passband. PKT: APRS "
    "packet on the same frequency.\n"
    "\n"
    "Up/Down: scroll.";

const HelpTopic help_topics[] = {
    {HelpGuide, 0, "UPLINK GUIDE", guide},
    {HelpMode, ModeUplinkSats, "SATELLITES", sats},
    {HelpMode, ModeUplinkLive, "LIVE", live},
    {HelpMode, ModeUplinkPasses, "PASSES", passes},
    {HelpMode, ModeUplinkFreqs, "FREQUENCIES", freqs},
};
const uint8_t help_topic_count = COUNT_OF(help_topics);
