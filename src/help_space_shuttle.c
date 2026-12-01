/*
 * Flipverse - src/help_space_shuttle.c
 * Utilise par : Space Shuttle
 *
 * Textes d'aide de Space Shuttle, en anglais comme le reste de l'interface. Dans le menu,
 * maintenir OK sur une entree affiche son texte ; l'entree "Guide" affiche le guide general.
 * Ligne qui commence par '#' : intertitre. Caracteres ASCII seulement (polices du Flipper).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const char guide[] =
    "Space Shuttle follows satellites, planets and probes, predicts eclipses and the Moon, "
    "and works out orbits, with no internet: everything is computed on the Flipper.\n"
    "\n"
    "# Keys\n"
    "Hold OK on a menu entry to read what it does, then OK to open it.\n"
    "In a screen, Back returns to the menu.\n"
    "\n"
    "# Where you are\n"
    "The Home zone (last entry of the menu) gives the time zone and the place you watch "
    "from: passes over your head, tonight's sky, moonrise and what you see of an eclipse "
    "are worked out for that city.\n"
    "\n"
    "# Orbits\n"
    "Satellites move along orbital elements (TLE) built into the app and updated regularly "
    "in the repository. A newer apps_data/flipverse/tle.txt on the SD card replaces them and can add "
    "up to 5 satellites (CelesTrak format). The older the elements, the further off the "
    "position: the Data view shows their age.";

static const char tracker[] =
    "Where the ISS, the Chinese station Tiangong and Hubble are, and when they pass over "
    "you.\n"
    "\n"
    "# Keys\n"
    "Up/Down: view.\n"
    "Left/Right: satellite.\n"
    "OK: zoom x2 (map), next pass (passes, sky), home or satellite (globe).\n"
    "\n"
    "# Map\n"
    "The world by day and night (dotted line: sunrise and sunset), the satellite with the "
    "circle of places that see it, the ground track ahead (solid in sunlight, dashed in the "
    "shadow), and your home.\n"
    "\n"
    "# Data\n"
    "Position, altitude, speed, the place below, orbit number and period, elevation and "
    "direction seen from home, age of the elements.\n"
    "\n"
    "# Passes\n"
    "The passes of the next 3 days: day, time it rises, highest elevation in degrees, "
    "duration. A star marks the ones you can see.\n"
    "\n"
    "# Sky\n"
    "One pass drawn on your sky, North at the top, East at the right, the centre straight "
    "up, with its rise, highest and set times and directions.\n"
    "\n"
    "# Globe\n"
    "The Earth as seen from the satellite, or turned towards your home.\n"
    "\n"
    "# Seeing it\n"
    "A pass is visible when the satellite is in sunlight, your sky is dark (Sun more than 6 "
    "degrees below the horizon) and it climbs above 10 degrees: a bright star gliding "
    "across the sky without blinking, for a few minutes. When a visible pass starts while "
    "the tracker is open, the Flipper beeps, vibrates and lights the LED green.";

static const char planets[] =
    "The planets, seen from above and in tonight's sky.\n"
    "\n"
    "# Keys\n"
    "Up/Down: view.\n"
    "Left/Right: travel in time, hold to speed up.\n"
    "OK: back to today; on today, inner or outer planets.\n"
    "\n"
    "# Solar system\n"
    "The orbits around the Sun with each planet where it is on that date, its distance from "
    "Earth in AU and the time its light takes to reach us. 1 AU = 149.6 million km, the "
    "Earth-Sun distance.\n"
    "\n"
    "# Tonight\n"
    "For each planet: its elevation and direction now (or down, below the horizon), and the "
    "best time to look tonight, with its height and direction then.\n"
    "\n"
    "Venus and Jupiter are the brightest; Mercury stays low in the twilight.";

static const char mars[] =
    "The time on Mars.\n"
    "\n"
    "MTC: Coordinated Mars Time, the solar time at Mars' prime meridian, and the sol number "
    "since 1873 (Mars Sol Date). A sol lasts 24 h 39 min 35 s.\n"
    "\n"
    "MY and Ls: the Mars year and the season: Ls is the position of Mars on its orbit, 0 "
    "for the northern spring equinox, 90 summer, 180 autumn, 270 winter.\n"
    "\n"
    "Rovers: the sol of the mission and the local time at Curiosity (Gale crater) and "
    "Perseverance (Jezero crater). Mission teams plan each day on that clock.\n"
    "\n"
    "Light: how long a radio signal takes from Earth to Mars now, 3 to 22 minutes.";

static const char voyager[] =
    "The two Voyager probes, launched in 1977, now beyond the edge of the Solar System.\n"
    "\n"
    "# Keys\n"
    "Left/Right or OK: Voyager 1 or Voyager 2.\n"
    "\n"
    "# Reading\n"
    "Time since launch, the distance from Earth in km as it grows, and how fast it changes: "
    "the probes recede from the Sun at 15 to 17 km/s, and the Earth's own trip around the "
    "Sun adds or takes up to 30 km/s over the year.\n"
    "Light time: how long a signal takes, nearly a day for Voyager 1.\n"
    "The distance in AU from Earth and from the Sun.\n"
    "Sent now: when a command sent this second would arrive.\n"
    "\n"
    "Computed from the trajectory, set on NASA's published distances.";

static const char moon[] =
    "The Moon on that day: how it looks, its phase, the lit part of the disc, its age since "
    "new moon, and the time until the next full or new moon.\n"
    "\n"
    "# Keys\n"
    "Left/Right: day before, day after.\n"
    "Up/Down: one week.\n"
    "OK: today.\n"
    "\n"
    "The best nights for faint satellites and stars are around new moon.";

static const char eclipses[] =
    "The next 16 eclipses of the Sun and the Moon, computed on the Flipper, and what you see "
    "of them from the Home zone.\n"
    "\n"
    "# List\n"
    "Date, type, and for you: the part of the Sun hidden (~ if the Sun rises or sets during "
    "it), or for the Moon: seen, part (it rises or sets during it), or - (below the horizon).\n"
    "\n"
    "# Keys\n"
    "Up/Down: eclipse. OK: its page, OK again: the list. On a page, Left/Right: previous, "
    "next.\n"
    "\n"
    "# Solar eclipse page\n"
    "The Sun and the Moon at the maximum, as you see them (north up, east left), the type "
    "worldwide, your time of maximum, the part hidden, start and end, the Sun's height, and "
    "where the eclipse is greatest (Peak).\n"
    "\n"
    "# Lunar eclipse page\n"
    "The Earth's shadow: dotted penumbra, shaded umbra, and the Moon crossing it. The "
    "magnitude says how deep the Moon goes into the shadow (over 1: total, a red Moon). "
    "Times of the main phase, the Moon's height here, and the place where it is overhead: "
    "the whole night side of the Earth sees it.\n"
    "\n"
    "# Types\n"
    "Total: the Moon covers the Sun, or the Moon is fully in the umbra. Annular: a ring of "
    "Sun around the Moon. Hybrid: total in places, annular in others. Partial. Penumbral: a "
    "faint shading, hard to see below magnitude 0.6.\n"
    "\n"
    "# Safety\n"
    "Never look at the Sun without eclipse glasses (ISO 12312-2), even when 90% is hidden: "
    "the rest burns the eye. A lunar eclipse is safe to watch.\n"
    "\n"
    "Within about 2 minutes of the published times. Dates up to 2037: the Flipper's clock "
    "stops in 2038.";

static const char moontrack[] =
    "The Moon from the Home zone: when it rises and sets, how high it climbs, how far it is.\n"
    "\n"
    "# Keys\n"
    "Up/Down: view.\n"
    "Left/Right: day.\n"
    "OK: today.\n"
    "\n"
    "# Sky\n"
    "The curve is the Moon's height over the day, from midnight to midnight, dotted below "
    "the horizon; the vertical dots mark now. Rise and set, the time it is highest (due "
    "south) and how high, then its height and direction now and the lit part of the disc.\n"
    "The Moon rises about 50 minutes later each day, so some days have no rise or no set.\n"
    "\n"
    "# Distance\n"
    "Its distance now and apparent size in minutes of arc, on a bar from perigee (closest, "
    "about 356 000 km) to apogee (farthest, about 407 000 km), then the next perigee, "
    "apogee and full moon. A full moon near perigee, a supermoon, looks about 14% bigger "
    "and 30% brighter than one near apogee.\n"
    "\n"
    "Rise and set within about a minute.";

static const char orbit_page[] =
    "Three calculators of space flight, for the Earth, the Moon and Mars.\n"
    "\n"
    "Orbit: how fast and how long one turn takes at a given altitude.\n"
    "Hohmann transfer: the two engine burns to go from one orbit to another.\n"
    "Rocket equation: how much speed a rocket can gain.\n"
    "\n"
    "# Keys\n"
    "Up/Down or OK: field. Left/Right: value, hold to go faster. The values stay for next "
    "time.";

static const char orbit[] =
    "A circular orbit at a given altitude.\n"
    "\n"
    "# Fields\n"
    "Body: Earth, Moon or Mars. Alt: altitude above the equator.\n"
    "\n"
    "# Result\n"
    "Period: one turn. Speed = root of (GM / r). Escape speed, 1.41 times more, leaves for "
    "good. Turns per day, and how far west the ground track moves each turn, as the planet "
    "turns underneath.\n"
    "\n"
    "# Examples\n"
    "ISS, 420 km: 93 minutes, 7.66 km/s.\n"
    "GPS, 20 200 km: 12 hours.\n"
    "Geostationary, 35 786 km: one turn per sidereal day (23h56m), so the satellite stays "
    "over one spot.\n"
    "\n"
    "Lower orbits are faster: to catch up with a spacecraft ahead, you brake.";

static const char hohmann[] =
    "The cheapest way between two circular orbits in the same plane: two burns and half an "
    "ellipse.\n"
    "\n"
    "# Fields\n"
    "Around: Earth, Moon or Mars. From, To: altitudes.\n"
    "\n"
    "# Result\n"
    "Burn 1 stretches the orbit until its far point reaches the target altitude. The craft "
    "then coasts half an ellipse (Coast), and Burn 2 rounds the orbit off there. Total: the "
    "delta-v the engines must give.\n"
    "\n"
    "Example: from 400 km to geostationary orbit, 2.40 + 1.46 = 3.85 km/s, 5 h 17 min. Real "
    "flights also tilt the orbit to the equator, which costs more.";

static const char rocket[] =
    "Tsiolkovsky's rocket equation (1903): the speed a rocket can gain by burning its "
    "propellant.\n"
    "delta-v = Isp x g0 x ln(full mass / dry mass)\n"
    "\n"
    "# Fields\n"
    "Engine Isp: specific impulse in seconds, how efficient the engine is. About 250 s for "
    "a solid booster, 300 to 350 s for kerosene, 450 s for hydrogen, thousands for an ion "
    "engine.\n"
    "Full: mass with propellant. Dry: mass when empty.\n"
    "\n"
    "# Result\n"
    "Delta-v, mass ratio and the share of propellant, exhaust speed (Isp x 9.81 m/s2), and "
    "what that delta-v is enough for: about 9.4 km/s from the ground to low orbit with the "
    "losses to gravity and air, 3.9 km/s from low orbit to geostationary.\n"
    "\n"
    "One stage rarely reaches orbit: rockets drop empty stages to start again lighter.";

static const char globe[] =
    "A screensaver: the Earth turns among the stars, with the ISS where it really is and "
    "your home.\n"
    "\n"
    "No keys: Back returns to the menu.";

static const char docking[] =
    "Dock a spacecraft with the station: reach the port (distance 0) centred, straight and "
    "slowly.\n"
    "\n"
    "# Physics\n"
    "Each press fires a thruster pulse that adds a little speed. Nothing slows down by "
    "itself: to stop a motion, pulse the other way.\n"
    "\n"
    "# Keys\n"
    "OK switches what the arrows do:\n"
    "MOVE: slide left, right, up, down.\n"
    "TURN: Left/Right yaw, Up/Down pitch.\n"
    "FWD: Up forward, Down brake or back, Left/Right roll.\n"
    "\n"
    "# Screen\n"
    "Top: distance, closing speed, fuel (Hard) and the key mode. Bottom: offsets and "
    "angles, or turn rates.\n"
    "\n"
    "# Levels\n"
    "Easy: 50 m, lined up, contact within 0.35 m, 3 degrees, 0.30 m/s.\n"
    "Normal: 80 m, offset and angle on all 6 axes, 0.25 m, 2 degrees, 0.25 m/s.\n"
    "Hard: 120 m, drift and spin, 500 pulses of fuel, 0.20 m, 1 degree, 0.20 m/s.\n"
    "\n"
    "The score rewards speed, few pulses and a centred contact. After a docking or a "
    "crash, OK plays again.\n"
    "\n"
    "Tip: kill every drift first, line up, then come in slowly in FWD.";

const HelpTopic help_topics[] = {
    {HelpGuide, 0, "SPACE GUIDE", guide},
    {HelpMode, ModeSatTracker, "ISS TRACKER", tracker},
    {HelpMode, ModePlanets, "PLANETS", planets},
    {HelpMode, ModeMars, "MARS CLOCK", mars},
    {HelpMode, ModeVoyager, "VOYAGER", voyager},
    {HelpMode, ModeMoon, "MOON PHASE", moon},
    {HelpMode, ModeMoonTrack, "MOON TRACKER", moontrack},
    {HelpMode, ModeEclipses, "ECLIPSES", eclipses},
    {HelpMode, ModeGlobe, "EARTH GLOBE", globe},
    {HelpPage, 2, "ORBIT LAB", orbit_page},
    {HelpMode, ModeOrbit, "ORBIT", orbit},
    {HelpMode, ModeHohmann, "HOHMANN TRANSFER", hohmann},
    {HelpMode, ModeRocket, "ROCKET EQUATION", rocket},
    {HelpPage, 1, "DOCKING GAME", docking},
    {HelpMode, ModeDockEasy, "DOCKING: EASY", docking},
    {HelpMode, ModeDockNormal, "DOCKING: NORMAL", docking},
    {HelpMode, ModeDockHard, "DOCKING: HARD", docking},
};
const uint8_t help_topic_count = COUNT_OF(help_topics);
