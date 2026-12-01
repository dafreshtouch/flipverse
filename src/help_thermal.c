/*
 * Flipverse - src/help_thermal.c
 * Utilise par : Thermal
 *
 * Textes d'aide de Thermal, en anglais comme le reste de l'interface. Dans le menu, maintenir
 * OK sur une entree affiche son texte ; l'entree "Guide" affiche le guide general.
 * Ligne qui commence par '#' : intertitre. Caracteres ASCII seulement (polices du Flipper).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const char guide[] =
    "Thermal turns the Flipper into a variometer for paragliding, hang gliding or gliders, "
    "with a BMP280 pressure sensor (about 3 euros) on the GPIO header.\n"
    "\n"
    "# How it works\n"
    "The sensor measures the air pressure 23 times a second. Pressure drops by about 12 Pa "
    "per metre of climb; a Kalman filter turns the noisy altitude into a smooth vertical "
    "speed. Rising air: beeps, higher and faster as it climbs. Fast sink: a low tone.\n"
    "\n"
    "# Wiring\n"
    "See Wiring. Four wires, no soldering on most breakout boards: 3V3 (pin 9), GND "
    "(pin 18), SDA (pin 15), SCL (pin 16).\n"
    "\n"
    "# Keys\n"
    "Hold OK on a menu entry to read what it does. The measurement and the flight log run "
    "on every screen; the sound plays on Vario and Graph only.\n"
    "\n"
    "# Safety\n"
    "A toy-grade instrument: keep your certified vario and altimeter. The sensor needs to "
    "be shielded from wind and sun, in a small box with a hole.";

static const char vario[] =
    "The vertical speed in big digits, in metres per second, with a bar from -5 to +5.\n"
    "\n"
    "Altitude (from the QNH of Setup), avg: the average climb of the last 20 seconds, the "
    "strength of the thermal. Max: highest altitude, air: temperature of the sensor, best "
    "and worst vertical speeds.\n"
    "\n"
    "# Sound\n"
    "From the climb threshold of Setup (0.2 m/s): beeps, pitch and rate rising with the "
    "climb. Below the sink threshold (-2 m/s): a continuous low tone. The global Sound "
    "setting mutes it.";

static const char graph[] =
    "The last two minutes, one point per second: the altitude on top, scaled to fit, and "
    "the vertical speed as bars below, 2 pixels per m/s. Circling in a thermal shows as a "
    "staircase going up.";

static const char flight_log[] =
    "Records the flight on the SD card, in apps_data/flipverse/, one CSV line per second: "
    "time, altitude, vertical speed, pressure, temperature. Opens in any spreadsheet.\n"
    "\n"
    "OK: start or stop. The recording goes on when you leave this screen, and stops when "
    "you quit the app.";

static const char setup[] =
    "# Fields\n"
    "QNH: the sea level pressure of the day (from the airfield, the METAR or a weather "
    "app). Altitude now: or set the altitude of the take-off, and Thermal finds the QNH. "
    "Climb beeps from, sink tone below: the sound thresholds. Units: metres or feet.\n"
    "\n"
    "Up/Down: field. Left/Right: change, hold to go faster.";

static const char wiring[] =
    "Connect a BMP280 (or BME280) breakout to the GPIO header:\n"
    "pin 9 (3V3) to VCC\n"
    "pin 18 (GND) to GND\n"
    "pin 15 (C1) to SDA\n"
    "pin 16 (C0) to SCL\n"
    "\n"
    "On boards with CSB and SDO pins: CSB to 3V3 selects I2C, SDO to GND gives address "
    "0x76, to 3V3 0x77. Thermal looks at both, every second, and says what it found. Use "
    "a 3.3 V board: pin 1 gives 5 V.";

const HelpTopic help_topics[] = {
    {HelpGuide, 0, "THERMAL GUIDE", guide},
    {HelpMode, ModeVario, "VARIO", vario},
    {HelpMode, ModeVarioGraph, "GRAPH", graph},
    {HelpMode, ModeVarioLog, "FLIGHT LOG", flight_log},
    {HelpMode, ModeVarioSetup, "SETUP", setup},
    {HelpMode, ModeVarioWiring, "WIRING", wiring},
};
const uint8_t help_topic_count = COUNT_OF(help_topics);
