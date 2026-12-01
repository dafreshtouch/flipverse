/*
 * Flipverse - src/help_squawk.c
 * Utilise par : Squawk
 *
 * Textes d'aide de Squawk, en anglais comme le reste de l'interface. Dans le menu, maintenir
 * OK sur une entree affiche son texte ; l'entree "Guide" affiche le guide general.
 * Ligne qui commence par '#' : intertitre. Caracteres ASCII seulement (polices du Flipper).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const char guide[] =
    "Squawk is a pilot's flight computer, the electronic cousin of the E6B, with a quick "
    "reference for the radio and the tower. Everything is computed on the Flipper.\n"
    "\n"
    "# Keys\n"
    "Hold OK on a menu entry to read what it does, then OK to open it.\n"
    "In the calculators: Up/Down pick a field, Left/Right change it, hold to go faster.\n"
    "Back returns to the menu.\n"
    "\n"
    "# Units\n"
    "Feet, knots, nautical miles, hectopascals and degrees Celsius, as on the charts. "
    "Your values are kept on the SD card (squawk.bin).\n"
    "\n"
    "# Safety\n"
    "Squawk is a training and planning aid, not a certified instrument. Check your results "
    "with the flight manual and the official documents before you fly.";

static const char wind[] =
    "The wind triangle: which heading to fly to follow a track over the ground, and the "
    "speed you will make good.\n"
    "\n"
    "# Fields\n"
    "Track: the true course drawn on the chart.\n"
    "TAS: your true airspeed.\n"
    "Wind: where the wind comes FROM, and its speed (true, as in forecasts).\n"
    "Dist: length of the leg. Var: magnetic variation, east or west.\n"
    "\n"
    "# Results\n"
    "HDG: heading to fly, true (T) and magnetic (M = T - east variation). WCA: wind "
    "correction angle, to the Right or Left of the track. GS: ground speed. Then the time "
    "for the leg.\n"
    "\n"
    "OK draws the triangle: the air vector (heading, TAS), plus the wind, gives the ground "
    "vector (track, ground speed), the thick arrow.";

static const char crosswind[] =
    "Splits the wind into a headwind (or tailwind) and a crosswind on a runway.\n"
    "\n"
    "# Fields\n"
    "Runway: its number, the magnetic heading divided by 10. Wind: direction it comes from "
    "and speed, magnetic as given by the tower or the ATIS. Gust: the gusts, if any.\n"
    "\n"
    "# Reading\n"
    "HW: headwind, TW: tailwind, XW: crosswind from the Right or Left. The small line gives "
    "the components in the gusts, or for the other end of the runway.\n"
    "\n"
    "Compare the crosswind with the maximum demonstrated crosswind of your aircraft, and "
    "avoid tailwind landings.";

static const char airspeed[] =
    "Pressure altitude, density altitude and true airspeed.\n"
    "\n"
    "# Fields\n"
    "Alt: altitude of the airfield, or your altitude on the altimeter set to QNH. QNH: the "
    "local pressure. OAT: outside air temperature. IAS: indicated airspeed.\n"
    "\n"
    "# Results\n"
    "Press alt: the altitude in the standard atmosphere with the same pressure (what the "
    "altimeter shows on 1013). ISA: how much warmer or colder than standard.\n"
    "Density alt: the altitude your wings and engine feel. A hot day on a high field can "
    "add thousands of feet: longer take-off run, slower climb.\n"
    "TAS: true airspeed from the compressible formula, and the Mach number. The instrument "
    "and position errors are left out (IAS = CAS).";

static const char fuel[] =
    "Endurance and range from the fuel on board.\n"
    "\n"
    "# Fields\n"
    "Fuel: usable fuel on board. Burn: fuel flow per hour. Resv: the final reserve, in "
    "minutes (45 min is common for VFR). GS: expected ground speed. Unit: litres or US "
    "gallons.\n"
    "\n"
    "# Results\n"
    "Endurance: time until the tanks are dry. To reserve: flying time before you dig into "
    "the reserve, and the distance at that ground speed. The bottom line gives the reserve "
    "quantity and the fuel used per 100 NM.\n"
    "\n"
    "Add taxi, climb and contingency fuel to your plan.";

static const char atmos[] =
    "The ICAO standard atmosphere (ISA), the reference of altimeters and performance "
    "tables, from sea level to FL650.\n"
    "\n"
    "Up/Down or Left/Right: altitude, by 500 ft (hold: 5000 ft).\n"
    "\n"
    "# Reading\n"
    "Temp: 15 C at sea level, minus 1.98 C per 1000 ft, then -56.5 C above the "
    "tropopause (36089 ft, the tick on the scale). Press: in hPa and inches of mercury. "
    "Dens: air density in kg/m3 and its ratio to sea level. Sound: the speed of sound.";

static const char icao[] =
    "The radiotelephony alphabet of ICAO, used by pilots, controllers and sailors, with "
    "the stressed syllables in capitals and the Morse code.\n"
    "\n"
    "Left/Right or Up/Down: letter, then the digits. OK: plays the Morse code on the buzzer "
    "and the green LED, at 12 words per minute.\n"
    "\n"
    "Digits are said one by one: 7500 is SEVEN FIVE ZERO ZERO. TREE, FIFE and NINER avoid "
    "confusions on a noisy radio.";

static const char transponder[] =
    "A transponder to play with, and what the special codes mean.\n"
    "\n"
    "# Keys\n"
    "Left/Right: digit. Up/Down: change it (0 to 7, the code is octal: 4096 codes). OK: "
    "IDENT, which makes your blip flash on the controller's screen for about 18 seconds.\n"
    "\n"
    "# Codes\n"
    "7500 hijack, 7600 radio failure, 7700 emergency. 7000 is the VFR code in Europe, 1200 "
    "in North America. When changing code in flight, avoid passing through 7500, 7600 "
    "and 7700.";

static const char lights[] =
    "Light signals from the tower, used when the radio fails. The Flipper's LED shows the "
    "signal, steady or flashing.\n"
    "\n"
    "Up/Down: signal.\n"
    "\n"
    "# Answering\n"
    "In flight, by day: rock the wings. By night: flash the landing lights twice (or the "
    "navigation lights). On the ground: move the ailerons or the rudder.\n"
    "\n"
    "Set 7600 on the transponder when the radio fails. The red-green alternating signal "
    "exists in the USA only.";

static const char reference_page[] =
    "The quick reference: the ICAO alphabet with Morse code, the transponder codes and "
    "the light signals of the tower.";

const HelpTopic help_topics[] = {
    {HelpGuide, 0, "SQUAWK GUIDE", guide},
    {HelpMode, ModeWindTri, "WIND TRIANGLE", wind},
    {HelpMode, ModeCrosswind, "CROSSWIND", crosswind},
    {HelpMode, ModeAirspeed, "AIRSPEED & DA", airspeed},
    {HelpMode, ModeFuel, "FUEL", fuel},
    {HelpMode, ModeAtmos, "ATMOSPHERE", atmos},
    {HelpPage, 1, "REFERENCE", reference_page},
    {HelpMode, ModeIcao, "ICAO ALPHABET", icao},
    {HelpMode, ModeTransponder, "TRANSPONDER", transponder},
    {HelpMode, ModeLightGun, "LIGHT SIGNALS", lights},
};
const uint8_t help_topic_count = COUNT_OF(help_topics);
