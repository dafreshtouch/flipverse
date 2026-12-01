/*
 * Flipverse - src/help_richter.c
 * Utilise par : Richter
 *
 * Textes d'aide de Richter, en anglais comme le reste de l'interface. Dans le menu, maintenir
 * OK sur une entree affiche son texte ; l'entree "Guide" affiche le guide general.
 * Ligne qui commence par '#' : intertitre. Caracteres ASCII seulement (polices du Flipper).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const char guide[] =
    "Richter is a seismograph: an MPU6050 accelerometer (about 3 euros) on the GPIO header "
    "feels the ground move, 100 times a second.\n"
    "\n"
    "# Use\n"
    "Screw or glue the sensor to the floor or a wall, away from footsteps and machines. "
    "Leave the Flipper on and still: the detector learns the background noise first.\n"
    "\n"
    "# Magnitude or intensity\n"
    "The Richter magnitude needs the distance to the earthquake and calibrated "
    "instruments at several stations. One sensor measures what the ground does where you "
    "are: the peak acceleration (PGA), turned into an intensity on the Mercalli scale (I to "
    "X) with the relation of Wald et al. (1999). Footsteps and doors also shake the floor!\n"
    "\n"
    "# Keys\n"
    "Hold OK on a menu entry to read what it does. The detector keeps watching on every "
    "screen.";

static const char drum[] =
    "The trace scrolling as on the drum of a seismograph, 12.8 seconds wide, a tick per "
    "second. Gravity is taken out: only the movement stays.\n"
    "\n"
    "Left/Right or OK: axis X, Y, Z or all together. Up/Down: fixed scale (Down to the end "
    "goes back to the automatic scale). The header gives the full scale in mg (thousandths "
    "of g).";

static const char detector[] =
    "The STA/LTA detector of seismic stations: the average energy of the last second (STA) "
    "over the average of the last 30 seconds (LTA). A sudden shaking raises the ratio; it "
    "triggers above the threshold, and the event ends when it falls under 1.5.\n"
    "\n"
    "Trigger: 4 is a good start; lower is more sensitive (and catches more footsteps). "
    "Alarm: beep, red LED and vibration when it triggers.\n"
    "\n"
    "Up/Down: field. Left/Right: change.";

static const char events[] =
    "The last 8 events, newest first: the intensity in Roman numerals, the date, the peak "
    "horizontal acceleration in mg and cm/s2, how long it lasted and its main frequency.\n"
    "\n"
    "Each event is added to richter.csv on the SD card (start time, seconds, mg, Hz, "
    "intensity).\n"
    "\n"
    "Intensity: III felt indoors, IV dishes rattle, V felt by nearly everyone, VI some "
    "damage, VII and more: damage to buildings.";

static const char level[] =
    "A bubble level from the gravity the sensor measures: tilt around X and Y in degrees. "
    "Handy to set the sensor flat before a long recording.";

static const char wiring[] =
    "Connect an MPU6050 breakout (GY-521) to the GPIO header:\n"
    "pin 9 (3V3) to VCC\n"
    "pin 18 (GND) to GND\n"
    "pin 15 (C1) to SDA\n"
    "pin 16 (C0) to SCL\n"
    "\n"
    "AD0 to GND gives address 0x68, to 3V3 0x69. Richter looks at both every second. "
    "MPU6500 and MPU9250 boards work too.";

const HelpTopic help_topics[] = {
    {HelpGuide, 0, "RICHTER GUIDE", guide},
    {HelpMode, ModeSeismo, "DRUM", drum},
    {HelpMode, ModeQuakeDetect, "DETECTOR", detector},
    {HelpMode, ModeQuakeLog, "EVENTS", events},
    {HelpMode, ModeLevel, "LEVEL", level},
    {HelpMode, ModeAccelWiring, "WIRING", wiring},
};
const uint8_t help_topic_count = COUNT_OF(help_topics);
