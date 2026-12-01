/*
 * Flipverse - src/help_marlin.c
 * Utilise par : Marlin
 *
 * Textes d'aide de Marlin, en anglais comme le reste de l'interface. Dans le menu, maintenir
 * OK sur une entree affiche son texte ; l'entree "Guide" affiche le guide general.
 * Ligne qui commence par '#' : intertitre. Caracteres ASCII seulement (polices du Flipper).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const char guide[] =
    "Marlin is a chart table for the Belgian coast, the Scheldt and the big ports of "
    "Western Europe: the Channel, the Atlantic, the Mediterranean and the North Sea. "
    "Everything is computed on the Flipper, offline.\n"
    "\n"
    "# Keys\n"
    "Hold OK on a menu entry to read what it does, then OK to open it.\n"
    "In a screen, Back returns to the menu.\n"
    "In the calculators: Up/Down pick a field, Left/Right change it, hold to go faster.\n"
    "\n"
    "# Time\n"
    "Tide times are those of the port, summer time included: UK time for the UK and "
    "Portugal, Central European time elsewhere. Moon and sun use the Home zone (last entry "
    "of the menu). Your choices (port, draft, speeds...) are kept on the SD card.\n"
    "\n"
    "# Ports\n"
    "Tide port lists them by region. Belgium: Nieuwpoort, Oostende, Blankenberge, "
    "Zeebrugge. Scheldt: Vlissingen, Prosperpolder, Antwerpen from Zeebrugge's tide, "
    "Terneuzen and Hansweert with the high water time only. Then 73 big ports from "
    "Dunkerque to Trieste and from Newlyn to Cuxhaven.\n"
    "\n"
    "# Your tables\n"
    "Put official tide tables on the SD card, in apps_data/flipverse/tides/, as CSV files: "
    "they appear in the region My tables. One tide per line: date, time, HW or LW, height "
    "in metres. tools/tides.py (on a computer) converts CSV and Excel files to this form.\n"
    "\n"
    "# Sources\n"
    "Belgium: Harmonic tidal predictions (VLIZ), checked against the 2025 Getijtafels. "
    "Europe: TICON-3 constants (DGFI-TUM, CC BY 4.0), with shallow-water constituents "
    "fitted on observations of the IOC Sea Level Monitoring Facility (VLIZ/UNESCO-IOC).\n"
    "\n"
    "# Safety\n"
    "Tides are astronomical predictions: wind and air pressure can move the real water "
    "level by several decimetres. Marlin is a help, not a navigation instrument: check the "
    "official tide tables and the charts.";

static const char tide_table[] =
    "High and low waters of one day, with their heights.\n"
    "\n"
    "# Keys\n"
    "Left/Right: previous or next port (Tide port in the menu picks by region).\n"
    "Up/Down: day before, day after.\n"
    "OK: back to today.\n"
    "Hold OK: change the datum of the heights.\n"
    "\n"
    "# Datum\n"
    "CD is the chart datum of the official tables (zero hydrographique in France): add the "
    "tide to the depth written on the chart. LAT, the lowest astronomical tide computed by "
    "Marlin, stands in for it where the local datum is not known: Spain, Portugal, Italy, "
    "the Netherlands, Germany, Jersey, North Shields. On Belgian charts the datum is LAT.\n"
    "Hold OK to read the heights above mean sea level (MSL) or, in Belgium, above TAW, the "
    "land datum, 0.2 to 0.8 m above LAT.\n"
    "\n"
    "# Accuracy\n"
    "Belgium: about 4 minutes and 5 cm against the official tables, at worst about 20 "
    "minutes and 15 cm.\n"
    "Channel, Atlantic, North Sea: checked against the UK Hydrographic Office (17 ports) "
    "and against measured tides: usually within 5 to 10 minutes and 10 to 15 cm. Where the "
    "high water lasts (Le Havre, Portsmouth, Weymouth) its time is less sharp: up to 30 to "
    "60 minutes. Such a double high water is shown as one, at its top.\n"
    "Mediterranean: the tide is only 10 to 40 cm; wind and pressure often move the sea "
    "more, so times are only good to about half an hour.\n"
    "Your tables are shown as they are in the file.";

static const char tide_port[] =
    "Pick the port of the tide screens, region by region.\n"
    "\n"
    "# Keys\n"
    "Up/Down: move.\n"
    "Right or OK on a region: its ports.\n"
    "Left: back to the regions.\n"
    "OK on a port: pick it and open its tide table.\n"
    "\n"
    "The dot marks the port in use and its region. The number on the right of a region is "
    "how many ports it has.\n"
    "\n"
    "# My tables\n"
    "This region lists the CSV files of apps_data/flipverse/tides/ on the SD card. Their "
    "first lines can give the port's name, its time zone and the datum, each line "
    "starting with a hash sign:\n"
    " # name: Saint-Malo\n"
    " # zone: BRU (or LON, UTC...)\n"
    " # times: local (or UTC)\n"
    " # datum: ZH\n"
    "Then one tide per line, for example:\n"
    " 2027-01-05,03:12,HW,10.85\n"
    "Separators: comma, semicolon (then 10,85 works) or tab. Dates as 2027-01-05 or "
    "05/01/2027; HW/LW, High/Low, PM/BM, Pleamar/Bajamar; the height is optional. Without "
    "HW or LW, the higher tides are the high waters. Up to 12 files.";

static const char tide_curve[] =
    "The height of the water over the day, from midnight to midnight, with the high and "
    "low waters.\n"
    "\n"
    "The cursor follows the time (NOW). The bottom line gives its time, the height and "
    "whether the tide is RISING or FALLING.\n"
    "\n"
    "# Keys\n"
    "Left/Right: move the cursor by 10 minutes, on to the next or previous day.\n"
    "Up/Down: port.\n"
    "OK: back to now.\n"
    "Hold OK: datum of the heights (see Tide table).\n"
    "\n"
    "Near high or low water the level hardly moves for an hour: the stand. It changes "
    "fastest halfway, in the third and fourth hours.";

static const char depth[] =
    "Is there enough water for your boat here, and when?\n"
    "\n"
    "# Fields\n"
    "Port: the tide used.\n"
    "Draft: how deep your boat goes.\n"
    "Chart: the depth written on the chart at that spot, below chart datum (negative for a "
    "drying height, underlined on the chart).\n"
    "Margin: the water you want under the keel.\n"
    "\n"
    "# Result\n"
    "Water = chart + tide now.\n"
    "Under keel = water - draft.\n"
    "Need = draft + margin - chart: the height of tide you need.\n"
    "The last line says until when you have enough water, or when the next window opens.\n"
    "\n"
    "# Keys\n"
    "Up/Down or OK: field. Left/Right: value, in steps of 10 cm.\n"
    "\n"
    "Swell makes a boat go deeper in the troughs: keep more margin at sea.";

static const char springs[] =
    "The tidal range, high water minus low water, day by day over about two weeks.\n"
    "\n"
    "S marks spring tides: the biggest range, a day or two after full and new moon. N marks "
    "neap tides: the smallest, after the quarters.\n"
    "\n"
    "The bottom lines give today's range, whether it is growing or easing, and the dates of "
    "the next spring and neap tides.\n"
    "\n"
    "# Keys\n"
    "Left/Right or Up/Down: port.\n"
    "\n"
    "At springs, high water is higher, low water lower and the streams stronger.";

static const char course[] =
    "Course and distance from one port to another along a rhumb line: a constant heading.\n"
    "\n"
    "# Keys\n"
    "Up/Down: departure port.\n"
    "Left/Right: destination.\n"
    "OK: boat speed for the time on passage.\n"
    "Hold OK: magnetic variation, -3 to +5 degrees (east is +).\n"
    "\n"
    "# Reading\n"
    "T is the true course, M the magnetic course: M = T - variation (east). Distance in "
    "nautical miles (1 NM = 1852 m), the time at the chosen speed, the course back, and the "
    "position of the destination.\n"
    "\n"
    "It is a straight line: banks, traffic separation schemes and buoyage are not taken "
    "into account. Plot it on the chart.";

static const char moon[] =
    "The Moon on that day: how it looks, its phase, the lit part of the disc, its age since "
    "new moon, and the time until the next full or new moon.\n"
    "\n"
    "# Keys\n"
    "Left/Right: day before, day after.\n"
    "Up/Down: one week.\n"
    "OK: today.\n"
    "\n"
    "Spring tides come a day or two after full and new moon, neap tides after the quarters.";

static const char sun[] =
    "Sunrise and sunset, golden hour and blue hour, morning and evening, plus solar noon "
    "and the length of the day.\n"
    "\n"
    "Golden hour: the Sun between -4 and +6 degrees, warm low light. Blue hour: between -6 "
    "and -4 degrees, the end of civil twilight. Navigation lights from sunset to sunrise.\n"
    "\n"
    "# Keys\n"
    "Left/Right: day.\n"
    "Up/Down: city.\n"
    "OK: today, at home.\n"
    "\n"
    "Accurate to about a minute.";

static const char nav_page[] =
    "Five calculators for the chart table, no GPS needed: course to steer across a "
    "current, speed-time-distance, range of lights, anchoring, Beaufort.\n"
    "\n"
    "# Keys\n"
    "Up/Down or OK: field.\n"
    "Left/Right: value; hold for big steps.\n"
    "Back: menu.\n"
    "\n"
    "The values stay for next time. Hold OK on each entry for its guide.";

static const char cts[] =
    "Which heading to steer so that the boat makes good the track you want, across a "
    "current: the current triangle.\n"
    "\n"
    "# Fields\n"
    "Track: course over ground wanted, true.\n"
    "Speed: boat speed through the water, knots.\n"
    "Set: where the current flows TO, true.\n"
    "Drift: current speed, knots.\n"
    "Dist: distance to go, NM.\n"
    "\n"
    "# Result\n"
    "Steer: heading to steer, true (T) and magnetic (M), with the variation set in Course "
    "& distance.\n"
    "SOG: speed over ground, and the time on passage.\n"
    "ETA: arrival time if you leave now, and the drift angle: how far to starboard or port "
    "of the track you point.\n"
    "\n"
    "If the current across the track is faster than the boat, the track cannot be held.\n"
    "\n"
    "Tidal streams turn every hour: work it out again for each hour, with the stream from "
    "the tidal stream atlas or the chart diamonds.";

static const char std[] =
    "The navigator's rule of three: distance = speed x time.\n"
    "\n"
    "# Fields\n"
    "Find: what to work out, time, distance or speed.\n"
    "The two other fields are what you know.\n"
    "\n"
    "1 NM = 1852 m and 1 knot = 1 NM per hour. When it works out a time, it also gives the "
    "arrival time if you leave now.\n"
    "\n"
    "Example: 18 NM at 5 kn take 3h36.";

static const char lights[] =
    "How far you can see the horizon, and from how far a light shows.\n"
    "\n"
    "# Fields\n"
    "Eye: height of your eye above the water.\n"
    "Light: height of the light, from the chart or the list of lights (above high water).\n"
    "Nominal range: its range in clear weather, from the chart.\n"
    "\n"
    "# Result\n"
    "Your horizon = 2.08 x root of eye height (m), in NM.\n"
    "The light rises above the horizon at 2.08 x (root of eye + root of light height): its "
    "geographic range.\n"
    "You see it from the smaller of that and its nominal range: limited by the horizon, or "
    "by its brightness.\n"
    "\n"
    "With standard refraction. Haze or rain shortens the range.";

static const char anchor[] =
    "How much chain or rope to let out, and how much room the boat needs around the "
    "anchor.\n"
    "\n"
    "# Fields\n"
    "Depth: depth here now.\n"
    "Tide +: how much the tide will still rise (to high water).\n"
    "Bow: height of the bow roller above the water.\n"
    "Scope: 3:1 chain in calm weather, 5:1 chain in wind, 7:1 rope or storm.\n"
    "Boat: length of the boat.\n"
    "\n"
    "# Result\n"
    "Let out = scope x (depth + tide + bow).\n"
    "Swing radius: how far the boat can lie from the anchor now, plus its length. Keep that "
    "much clear water all round: other boats, the shore, the shallows.\n"
    "The last line gives the depth at high water.";

static const char beaufort[] =
    "The wind on the Beaufort scale.\n"
    "\n"
    "# Keys\n"
    "Left/Right or Up/Down: wind speed in knots, hold to go faster.\n"
    "\n"
    "# Reading\n"
    "The force (0 to 12) and its name, the speed in m/s and km/h, and the probable height "
    "of the waves in the open sea (WMO).\n"
    "\n"
    "Near the coast the waves are lower, with less sea room for them to grow; wind against "
    "the tide makes them shorter and steeper.";

const HelpTopic help_topics[] = {
    {HelpGuide, 0, "MARLIN GUIDE", guide},
    {HelpMode, ModeTideTable, "TIDE TABLE", tide_table},
    {HelpMode, ModeTidePort, "TIDE PORT", tide_port},
    {HelpMode, ModeTideCurve, "TIDE CURVE", tide_curve},
    {HelpMode, ModeDepth, "DEPTH & DRAFT", depth},
    {HelpMode, ModeTideSprings, "SPRINGS & NEAPS", springs},
    {HelpMode, ModeCourse, "COURSE & DISTANCE", course},
    {HelpMode, ModeMoon, "MOON PHASE", moon},
    {HelpMode, ModeSun, "SUN", sun},
    {HelpPage, 1, "NAVIGATION", nav_page},
    {HelpMode, ModeCourseToSteer, "COURSE TO STEER", cts},
    {HelpMode, ModeSpeedTime, "SPEED TIME DIST", std},
    {HelpMode, ModeLights, "LIGHTS & HORIZON", lights},
    {HelpMode, ModeAnchor, "ANCHORING", anchor},
    {HelpMode, ModeBeaufort, "BEAUFORT", beaufort},
};
const uint8_t help_topic_count = COUNT_OF(help_topics);
