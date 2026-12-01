/*
 * Flipverse - src/help_sonde_hunter.c
 * Utilise par : Sonde Hunter
 *
 * Textes d'aide de Sonde Hunter, en anglais comme le reste de l'interface. Dans le menu,
 * maintenir OK sur une entree affiche son texte ; l'entree "Guide" affiche le guide general.
 * Ligne qui commence par '#' : intertitre. Caracteres ASCII seulement (polices du Flipper).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const char guide[] =
    "Sonde Hunter listens to weather balloons. Twice a day, hundreds of stations launch a "
    "radiosonde that measures the atmosphere up to 30 km and sends its GPS position every "
    "second, between 400 and 406 MHz. Then the balloon bursts and the sonde falls under a "
    "small parachute: hunters go and find it.\n"
    "\n"
    "# Experimental\n"
    "Sonde Hunter decodes the Vaisala RS41, the most common sonde in Europe, with the "
    "Flipper's own CC1101 radio and antenna. It has been tested in the emulator only: tell "
    "us how it does with a real sonde. The small antenna hears a sonde high in the sky from "
    "tens of km, a landed one from a few hundred metres.\n"
    "\n"
    "# Rules\n"
    "Receiving is legal in most countries; Sonde Hunter never transmits. Do not trespass "
    "to recover a sonde, and give it back to the weather service if its label asks so.\n"
    "\n"
    "# Finding sondes\n"
    "Station times and frequencies: SondeHub (sondehub.org) and radiosondy.info. In "
    "Belgium, Uccle launches at about 11:00 and 23:00 UTC.";

static const char receiver[] =
    "The frequency, the signal strength and the frames decoded: the serial number of the "
    "sonde and the frame number, one per second.\n"
    "\n"
    "# Keys\n"
    "Left/Right: 10 kHz (hold: faster). Up/Down: 1 MHz.\n"
    "OK: scan 400 to 406 MHz; the strongest signal shows as a peak; OK again tunes to it.\n"
    "\n"
    "A tick on every good frame. Bad frames: the radio heard something but the checksums "
    "failed: a weak signal, or another transmitter.";

static const char track[] =
    "Where the sonde is from you: the arrow and the bearing (north on top: turn so that "
    "the top of the Flipper points north), the distance, its altitude, whether it goes up "
    "or down, and how fast the wind carries it.\n"
    "\n"
    "Your position is the Home zone, or the one entered in Setup. The last number is the "
    "age of the position, in seconds.";

static const char data[] =
    "Everything the last frame said: frame number, GPS time, latitude and longitude, "
    "altitude, GPS satellites, speed east, north and up. Below: frames decoded, highest "
    "altitude, and BURST when the sonde started to fall.";

static const char landing[] =
    "Where the sonde will land.\n"
    "\n"
    "On the way up the sonde measures the wind at every altitude (the bars on the left, a "
    "bar per 2 km). Sonde Hunter makes it climb at its current speed to the burst altitude "
    "of Setup, then fall under its parachute through the same winds, faster where the air "
    "is thin. Once it falls, it uses the measured descent.\n"
    "\n"
    "The prediction gets better as the sonde comes down. Go to the area, then use Track "
    "and the hunt beeps.";

static const char setup[] =
    "# Fields\n"
    "My position: the Home zone, or entered here (latitude and longitude, north and east "
    "positive).\n"
    "Burst altitude: usually 25 to 35 km for weather balloons.\n"
    "Fall speed at ground: 5 m/s is typical under the parachute of an RS41.\n"
    "Hunt beeps: a beep every second, higher when the signal is stronger: walk where it "
    "rises, with the Flipper's back shielding one side.\n"
    "\n"
    "Up/Down: field. Left/Right: change.";

const HelpTopic help_topics[] = {
    {HelpGuide, 0, "SONDE HUNTER GUIDE", guide},
    {HelpMode, ModeSondeRx, "RECEIVER", receiver},
    {HelpMode, ModeSondeTrack, "TRACK", track},
    {HelpMode, ModeSondeData, "DATA", data},
    {HelpMode, ModeSondeLanding, "LANDING", landing},
    {HelpMode, ModeSondeSetup, "SETUP", setup},
};
const uint8_t help_topic_count = COUNT_OF(help_topics);
