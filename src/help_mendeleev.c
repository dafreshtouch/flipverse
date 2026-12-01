/*
 * Flipverse - src/help_mendeleev.c
 * Utilise par : Mendeleev
 *
 * Textes d'aide de Mendeleev, en anglais comme le reste de l'interface. Dans le menu,
 * maintenir OK sur une entree affiche son texte ; l'entree "Guide" affiche le guide general.
 * Ligne qui commence par '#' : intertitre. Caracteres ASCII seulement (polices du Flipper).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const char guide[] =
    "Mendeleev puts the periodic table, a molar mass calculator, the physical constants "
    "and a unit converter in your pocket.\n"
    "\n"
    "# Keys\n"
    "Hold OK on a menu entry to read what it does, then OK to open it. Back returns to "
    "the menu.\n"
    "\n"
    "# Data\n"
    "Atomic weights from IUPAC, other data from the mendeleev database, constants from "
    "CODATA 2022. Your choices are kept on the SD card (mendeleev.bin).";

static const char table[] =
    "The 118 elements on one screen, one cell each, the lanthanides and actinides on the "
    "two bottom rows.\n"
    "\n"
    "# Keys\n"
    "Arrows: move. OK: the element's sheet, then Left/Right for the previous or next "
    "element, and OK again for the table.\n"
    "\n"
    "# Patterns\n"
    "Solid: alkali metal. Solid with a gap on top: transition metal. Stripes: alkaline "
    "earth metal. Half filled: post-transition metal. Dots: metalloid. Frame: nonmetal. "
    "Frame with a line: halogen. Frame with a dot: noble gas. Lines: lanthanide. Dotted "
    "frame: actinide.\n"
    "\n"
    "# Sheet\n"
    "Atomic number, symbol, molar mass (in brackets: mass number of the most stable "
    "isotope, for elements without a standard atomic weight), family, group and period, "
    "state at 20 C, Pauling electronegativity (EN), melting and boiling points, density "
    "(g/L for gases), year of discovery, electron configuration.";

static const char molar[] =
    "The molar mass of a formula, its composition by mass, and how many moles are in a "
    "mass.\n"
    "\n"
    "# Keys\n"
    "Left/Right: move along the line: the ready-made formulas (<), each element of the "
    "formula, and the mass in grams at the bottom.\n"
    "On <: Up/Down choose a ready-made formula (water, glucose, caffeine...).\n"
    "On an element: Up/Down change the number of atoms (0 removes it), OK picks another "
    "element in the periodic table.\n"
    "On +: OK adds an element.\n"
    "On the mass: Up/Down change it.\n"
    "\n"
    "Up to 6 parts: for Ca(OH)2 enter Ca, O2, H2.";

static const char constants[] =
    "Physical constants, CODATA 2022 values. Since 2019 the SI fixes c, h, e, k and NA "
    "exactly: the constants made from them are exact too.\n"
    "\n"
    "Up/Down: scroll.";

static const char units[] =
    "Converts a value into the other units of the same quantity.\n"
    "\n"
    "# Keys\n"
    "Up/Down: field. Left/Right: change it, hold to go faster.\n"
    "Qty: length, mass, temperature, pressure, energy, speed, volume, power. From: the unit "
    "of the value. Value and x10^: the value is the number times 10 to that power, for "
    "big and small numbers.\n"
    "\n"
    "Mach is taken at sea level in the standard atmosphere (340.3 m/s), hp is the "
    "mechanical horsepower and PS the metric one.";

const HelpTopic help_topics[] = {
    {HelpGuide, 0, "MENDELEEV GUIDE", guide},
    {HelpMode, ModeElements, "PERIODIC TABLE", table},
    {HelpMode, ModeMolar, "MOLAR MASS", molar},
    {HelpMode, ModeConstants, "CONSTANTS", constants},
    {HelpMode, ModeUnits, "UNITS", units},
};
const uint8_t help_topic_count = COUNT_OF(help_topics);
