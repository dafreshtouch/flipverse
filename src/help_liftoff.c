/*
 * Flipverse - src/help_liftoff.c
 * Utilise par : Liftoff
 *
 * Textes d'aide de Liftoff, en anglais comme le reste de l'interface. Dans le menu, maintenir
 * OK sur une entree affiche son texte ; l'entree "Guide" affiche le guide general.
 * Ligne qui commence par '#' : intertitre. Caracteres ASCII seulement (polices du Flipper).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const char guide[] =
    "Liftoff is a field kit for model rocketry: motor data, a flight simulator, parachute "
    "sizing, the safety distances and a countdown.\n"
    "\n"
    "# Keys\n"
    "Hold OK on a menu entry to read what it does, then OK to open it.\n"
    "In the calculators: Up/Down pick a field, Left/Right change it, hold to go faster.\n"
    "\n"
    "# Motors\n"
    "Certified data of 13 common Estes and AeroTech motors, from thrustcurve.org. A motor "
    "code like C6-5 reads: class C (total impulse 5 to 10 Ns), average thrust 6 N, "
    "ejection 5 s after burnout.\n"
    "\n"
    "# Safety\n"
    "Liftoff never fires anything. Use a launch controller with a safety key, follow the "
    "safety code of your national association and your local rules. Your values are kept "
    "on the SD card (liftoff.bin).";

static const char motors[] =
    "The motors in Liftoff, one by one, with their thrust curve.\n"
    "\n"
    "Left/Right or Up/Down: motor.\n"
    "\n"
    "# Reading\n"
    "Total impulse (Ns): the motor's power, which gives its class letter; each letter "
    "doubles the impulse. Average thrust, burn time, diameter and loaded mass. Delays: the "
    "ejection delays sold for this motor, 0 is a booster without ejection. Peak: the "
    "highest thrust, at ignition for black powder motors.";

static const char apogee[] =
    "Simulates the flight up to the highest point, and picks the ejection delay.\n"
    "\n"
    "# Fields\n"
    "Motor. Mass: the rocket ready to fly, without the motor. Diam: body diameter. Cd: "
    "drag coefficient, 0.75 is typical for a small rocket with a round nose. Rod: length of "
    "the launch rod or rail.\n"
    "\n"
    "# Results\n"
    "Apogee in metres and feet. Use: the delay closest to the ideal one, which is the time "
    "from burnout to apogee. Max: top speed. Off rod: speed leaving the rod; under about "
    "14 m/s the rocket may weathercock or tumble. T/W: thrust to weight ratio, 5 or more "
    "for a safe liftoff.\n"
    "\n"
    "OK shows the altitude curve. The flight is vertical, without wind, in the standard "
    "atmosphere: real flights reach a bit less.";

static const char chute[] =
    "The size of a round parachute for a gentle landing.\n"
    "\n"
    "# Fields\n"
    "Mass: the rocket after the flight (from Apogee, empty motor). Fall: descent speed, "
    "3.5 to 5 m/s for a model rocket. Cd: 0.75 flat sheet, 1.0 hemisphere, 1.5 toroidal.\n"
    "\n"
    "The time from apogee and the drift in a 4 m/s wind tell you how far to walk.";

static const char safety[] =
    "Minimum launch site size and spectator distance for a motor class, from the NAR Model "
    "Rocket Safety Code.\n"
    "\n"
    "Left/Right: class (total impulse of all the motors in the rocket).\n"
    "\n"
    "Complex rockets (clusters, multi-stage) need the larger distance. National and local "
    "rules come first: in many countries flying needs the landowner's permission and a "
    "clear airspace.";

static const char countdown[] =
    "A countdown for the launch, with beeps and the red LED, then LIFTOFF in green.\n"
    "\n"
    "Up/Down: seconds. OK: start, and OK again to abort.\n"
    "\n"
    "It does not fire the motor: press the button of your launch controller at zero. "
    "Before starting: range clear, sky clear, everyone at the safe distance.";

const HelpTopic help_topics[] = {
    {HelpGuide, 0, "LIFTOFF GUIDE", guide},
    {HelpMode, ModeMotors, "MOTORS", motors},
    {HelpMode, ModeApogee, "APOGEE & DELAY", apogee},
    {HelpMode, ModeChute, "PARACHUTE", chute},
    {HelpMode, ModeRangeSafety, "RANGE SAFETY", safety},
    {HelpMode, ModeLaunchCount, "COUNTDOWN", countdown},
};
const uint8_t help_topic_count = COUNT_OF(help_topics);
