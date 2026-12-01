# Flipverse

**English** · [Français](README.fr.md)

[![Build](https://github.com/dafreshtouch/flipverse/actions/workflows/build.yml/badge.svg?branch=dev)](https://github.com/dafreshtouch/flipverse/actions/workflows/build.yml)
[![Version](https://img.shields.io/badge/version-0.9.0-ff8c28)](CHANGELOG.md)
[![License MIT](https://img.shields.io/badge/license-MIT-1b130b)](LICENSE)
![Flipper Zero](https://img.shields.io/badge/Flipper%20Zero-Momentum%20%7C%20official-1b130b)

**Flipverse** is an ecosystem of apps for the Flipper Zero: one app per domain, each with a
name that tells what it does. Cinema with **Flippywood**, radio with **Skywave**, space with
**Space Shuttle**, the sea with **Marlin**, the night sky and celestial navigation with
**Sextant**, screensavers with **Afterglow**, clocks with **Chronoflip** and electronics with
**Ohm Sweet Ohm**. Everything is drawn in 1 bit,
128 × 64, and computed on the Flipper, offline.

Install them all or one at a time: they live in the same folder (`Apps > Flipverse`) and
share their settings. To try them without a Flipper, the **emulator** runs their real code
in a browser, and it runs **your own Flipper app** too (see [Emulator](#emulator)).

## Contents

- [The apps](#the-apps) · [Installation](#installation) · [Settings and SD card](#settings-and-sd-card) · [Controls](#controls)
- Apps in detail: [Flippywood](#flippywood) · [Skywave](#skywave) ·
  [Space Shuttle](#space-shuttle) · [Marlin](#marlin) · [Sextant](#sextant) ·
  [Afterglow](#afterglow) · [Chronoflip](#chronoflip) · [Ohm Sweet Ohm](#ohm-sweet-ohm)
- [Development](#development): [repository](#repository-layout) ·
  [code](#code-layout) · [building](#building) · [emulator](#emulator) ·
  [versions and releases](#versions-and-releases) · [automatic updates](#automatic-updates)
- [Troubleshooting](#troubleshooting) · [License and credits](#license-and-credits)

## The apps

One app per domain, so each one stays light in memory and you only install what you use.
They share the same engine, the same settings and the same version (see
[CHANGELOG.md](CHANGELOG.md), in French).

| App | Domain | File | What's inside | .fap |
| --- | --- | --- | --- | --- |
| **Flippywood** | Cinema | `flippywood.fap` | Fake movie screens, retro boot sequences, digital slate, timelapse, ND filter, depth of field, golden hour | 52 KB |
| **Skywave** | Radio | `skywave.fap` | 30 legendary shortwave stations: receiver, decoder, schedules, fact sheets | 57 KB |
| **Space Shuttle** | Space | `space_shuttle.fap` | ISS tracker and passes, planets, Mars time, Voyager, moon, globe, docking game | 90 KB |
| **Marlin** | Sea | `marlin.fap` | Tides of the Belgian coast and the Scheldt, depth, springs and neaps, course and distance, course to steer, lights range, anchoring, Beaufort, moon, sun | 62 KB |
| **Sextant** | Night sky | `sextant.fap` | 57 navigational stars and Polaris with a sky chart, noon sight latitude, astro clock, meteor showers, moon | 48 KB |
| **Afterglow** | Screensavers | `afterglow.fap` | 15 retro, demoscene and space screensavers | 46 KB |
| **Chronoflip** | Clocks | `chronoflip.fap` | Binary, Nixie, flip and analog clocks, stopwatch, Pomodoro, calendar, moon, sun | 37 KB |
| **Ohm Sweet Ohm** | Electronics | `ohm_sweet_ohm.fap` | Resistor color code, LED resistor, voltage divider, 555 timer, number bases | 28 KB |

The last column is the size of the file built for Momentum. Screenshots and one brief per
app (for branding and promotion, in French) are in [docs/APPS.md](docs/APPS.md) and
[docs/screens/](docs/screens/).

## Installation

**The whole ecosystem**: download `flipverse-X.Y.Z-sd-card.zip` from the
[latest release](https://github.com/dafreshtouch/flipverse/releases/latest) and unzip it at the root of the Flipper's
SD card. It holds `apps/Flipverse/` (the eight apps) and `apps_data/flipverse/tle.txt`
(fresh orbits for Space Shuttle).

**One app**: download just its `.fap` from the release and copy it to
`SD Card/apps/Flipverse/` (Flipper mobile app over Bluetooth, qFlipper, or an SD card
reader).

The apps show up in `Apps > Flipverse`. Until the first release, the `.fap` files are in
the repository's **Actions** tab (latest *Build* run, *Artifacts* section).

The `.fap` files are built for the **Momentum** firmware. A `.fap` must match the API
version of the installed firmware: if the Flipper shows an API version error on launch,
update the firmware or [rebuild](#building) (also for the official firmware).

## Settings and SD card

Settings in each app's menu: **Sound** (beeps and vibration, to switch off during a sound
take), **Theme** (Dark = lit text on a dark screen, Light = the opposite) and **Home zone**
(the city the Flipper is in, see [Binary clock and time zones](#binary-clock-and-time-zones);
Afterglow and Ohm Sweet Ohm don't need it). Settings are **shared by all apps**: the city
chosen in one applies to the others.

The backlight stays on while an app is open.

All files live in `SD Card/apps_data/flipverse/`:

| File | Purpose | Created by |
| --- | --- | --- |
| `settings.bin` | Sound, theme, Home zone, countdown, Pomodoro and binary clock settings | The apps, on exit |
| `marine.bin` | Marlin settings: port, chart datum, draft, chart depth, safety margin, magnetic variation, route and speed | Marlin |
| `tools.bin` | Slate numbers, the noon sight and the values of the Flippywood, Ohm Sweet Ohm and Marlin navigation tools | Flippywood, Ohm Sweet Ohm, Sextant, Marlin |
| `terminal.txt` | Custom text for the Hacker terminal (optional) | You, see [Movie props](#movie-props) |
| `tle.txt` | Fresh orbital elements for Space Shuttle (optional) | You, the SD card pack or the [weekly update](#automatic-updates) |

Before Flipverse (version 0.8), this folder was `apps_data/flippywood/`. On first launch,
the apps copy its files to `apps_data/flipverse/` without overwriting anything; the old
folder can then be deleted.

## Controls

| Screen | Keys |
| --- | --- |
| Everywhere | **Back**: return to the menu (exit from the main menu) |
| Menu of Marlin and Space Shuttle | **Hold OK** on an entry: its guide, what the screen shows and how to use it (**Up / Down** scroll, **Left / Right** page, **OK** opens the screen). The **Guide** entry explains the app |
| Hacker terminal | **OK**: auto / manual. Auto: **Up / Down** = speed. Manual: each arrow press types some text, so the actor can mash the keys |
| Access granted / denied, Download bar | **OK**: replay |
| Countdown | Setup: **Up / Down** = 10 s, **Left / Right** = 1 min, **OK** = start. Then **OK** = pause, and back to setup at the end |
| Boot simulator | **OK**: replay the sequence |
| Starfield, Fire, Tunnel, Plasma | **Up / Down**: speed or flame height |
| Game of life | **Up**: drop a glider. **OK**: new population |
| Other screensavers | **OK**: restart |
| Binary clock | **Left / Right**: change city. **OK**: single city / world view |
| Stopwatch | **OK**: start / stop. **Down**: lap (running) or reset (stopped) |
| Pomodoro | Before starting: **Up / Down** = focus length (5 min steps). **OK**: start / pause. **Right**: next phase. **Down**: reset everything |
| Calendar | **Left / Right**: month. **Up / Down**: year. **OK**: today |
| Moon phase | **Left / Right**: day. **Up / Down**: week. **OK**: today |
| Sun & golden hour | **Left / Right**: day. **Up / Down**: city. **OK**: today, home city |
| Eclipses | **Up / Down**: eclipse. **OK**: its page, then back to the list. On a page, **Left / Right**: previous, next |
| Moon tracker | **Up / Down**: sky or distance. **Left / Right**: day. **OK**: today |
| Orbit, Hohmann transfer, Rocket equation | **Up / Down** or **OK**: field. **Left / Right**: value, hold to go faster |
| ISS tracker | **Left / Right**: satellite. **Up / Down**: map → data → passes → sky → globe. **OK**: zoom ×2 (map), next pass (passes, sky), center on the Home zone or the satellite (globe) |
| Planets | **Up / Down**: solar system / tonight's sky. **Left / Right**: move forward or back in time (hold to scroll). **OK**: inner / outer planets, or back to today |
| Voyager | **Left / Right / OK**: Voyager 1 or 2 |
| Rocket launch, Docking | **OK**: start over |
| Hyperspace | **OK**: jump right now |
| Starship | **Arrows**: rotate the ship. **OK**: shaded / wireframe |
| Star finder | **Up / Down**: star. **OK**: list / sky chart |
| Noon sight, navigation and electronics tools | **Up / Down**: field. **Left / Right**: value (hold to go faster) |
| Meteor showers | **Left / Right**: shower. **OK**: the next one |
| Skywave stations | **Left / Right**: previous / next station. **OK**: mute / unmute. **Down**: receiver → decoder → schedule → fact sheet; in the schedule and the fact sheet, **Up / Down** scroll the text, then move to the next view |

## Flippywood

`flippywood.fap`: cinema. Screens that look good in a close-up, boot sequences of old
machines, and tools for the set.

### Movie props

Screens made for close-ups: a hacker terminal that types by itself (or as fast as the
actor mashes the keys), ACCESS GRANTED, ACCESS DENIED, a countdown and a download bar.
The texts are in English, as movies usually are.

**Custom terminal text.** To match a script, create
`SD Card/apps_data/flipverse/terminal.txt`: one line of text per line, 21 characters max,
32 lines max, no accented characters. The terminal types them in order, in a loop.
Example: [data/terminal_example.txt](data/terminal_example.txt).

### Boot simulator

Imaginary machines starting up: PC BIOS with memory test, DOS prompt, 8-bit BASIC
computer, Unix console, then a 1990s desktop. **OK** replays the sequence.

### On set

Unless stated otherwise, in these tools: **Up / Down** selects the field, **Left / Right**
changes the value (hold to scroll). Choices are saved on the SD card, in `tools.bin`.

- **Slate**: a digital clapperboard. At the top, the roll, scene, take and frame rate; in
  the middle, time-of-day timecode at 23.976, 24, 25, 29.97 drop frame or 30 frames per
  second. **Left / Right**: field. **Up / Down**: value (a new scene starts again at
  take 1). **OK**: clap, with a 1 kHz beep, the screen lit for three frames and the green
  LED, then the clap's timecode held for 2 seconds. **Long OK**: next take.
  The timecode comes from the Flipper's clock, within a frame or two: it does not sync to a
  recorder. To sync picture and sound, use the beep and the flash like a regular clap;
  with **Sound** off, the flash remains.
- **Timelapse**: for the length of the event (1 min to 24 h), the clip length (5 s to
  2 min) and the frame rate (24, 25 or 30 fps), the interval between shots and how many
  shots; the speed-up factor is at the top right. **OK** starts a timer that beeps and
  lights the LED at each shot, with the progress. It stops if you leave the screen.
- **ND filter**: the exposure time with a neutral density filter (ND2 to ND64000, that is
  1 to 16 stops), from the shutter speed metered without the filter. **OK** starts the
  exposure countdown (from one second): red LED during the exposure, a beep on each of
  the last three seconds, then a long beep and a vibration.
- **Depth of field**: the sharp zone, the depth of field and the hyperfocal distance, for
  the sensor (full frame, APS-C, Super 35, Micro 4/3, 1 inch), the focal length (8 to
  600 mm), the aperture (f/1.2 to f/22) and the focus distance (30 cm to 100 m). The scale
  at the bottom shows the sharp zone from 25 cm to infinity. Circles of confusion: 30, 20,
  25, 15 and 11 µm.
- **Sun & golden hour**: sunrise and sunset, golden hour and blue hour, the same screen as
  in [Chronoflip](#clocks-and-tools).

## Skywave

`skywave.fap`: radio. A small encyclopedia of famous radio signals, presented as a ham
radio receiver. **The Flipper cannot receive these frequencies** (its radio covers 300 to
928 MHz): the sounds and the decoder are simulations, true to each station's format. To
hear them for real, a WebSDR such as `websdr.ewi.utwente.nl` covers 0 to 29 MHz from a
browser.

Four views per station:

- **Receiver**: frequency (VFO), band and wavelength, mode (USB, AM, CW, FM…), S-meter and
  waterfall moving with the simulated signal. The label at the top right gives the live
  status: `TX NOW` (on air according to the schedule), `IN 2H13` (next broadcast within
  24 h), `NEXT TUE`, `IRREG` (active without a fixed schedule), `ON AIR` (continuous),
  `ARCHIVE`, `DORMANT` or `EVENTS`.
- **Decoder**: the signal envelope and what is being "said" (number groups, decoded Morse,
  a sample weather report…). SIM label: everything is simulated.
- **Schedule**: the next broadcast (or the current one) in UTC and in your **Home zone**
  time, the countdown, the frequency, then the full schedule: days, UTC time, local time
  (`+1` = next day), frequency. For stations without a fixed schedule, the recently logged
  slots and frequencies.
- **Fact sheet**: frequencies, mode, origin, years of activity and description.

| Category | Stations |
| --- | --- |
| Russian markers | UVB-76 "The Buzzer", The Pip, The Squeaky Wheel |
| Numbers stations | Lincolnshire Poacher, Cherry Ripe, Swedish Rhapsody, E06 English Man, E07 English Man 000, V07 Spanish Lady, S06 Russian Man, E11 Oblique, S11a Cherta, M12, M14, M01 (Morse), V13 New Star (Taiwan), V28 The Parrot (North Korea), V32 (Persian, 2026), HM01 and V02a Atencion (Cuba), E10 NATO Alphabet (Israel) |
| Time signals | DCF77, WWV, CHU (Canada) |
| Ham & utility | NCDXF/IARU beacons, ISS (ARISS), Shannon VOLMET, HFGCS (US Air Force) |
| Cold War legends | Russian Woodpecker (Duga radar), SAQ Grimeton |

### Station schedules

The schedules come from the October 2026 logs published in the *Numbers & Oddities*
newsletter no. 349 (based on Priyom and other listeners). Days and times are fairly stable,
but the Russian stations change frequency almost every month: the frequency shown is the
latest one logged. A Russian slot often has three identical broadcasts 20 minutes apart,
each on its own frequency; the receiver switches frequency by itself between them.

To update a schedule, edit the `sched_…` tables at the top of `src/radio.c`: each line gives
the days (`MON | THU`, `WEEKDAYS`, `DAILY`…), the UTC time of the first broadcast
(`HM(15, 0)`) and up to three frequencies in kHz.

Four stations run **in real time** from the Flipper's clock (LIVE SIM label):

- **DCF77**: the actual time code of the current minute (German legal time of the next
  minute, parity bits included), bit by bit, with the current second.
- **WWV**: the tick of each second, the minute (and hour) tone, the UTC time announcement.
- **CHU**: 300 ms pulses, silent seconds 29 and 51 to 59, minute (0.5 s) and hour (1 s,
  then 9 s of silence) marks, FSK code in seconds 31 to 39, bilingual announcement.
- **NCDXF beacons**: the beacon actually transmitting on 14.100 MHz at this moment
  (3-minute cycle), its call sign in Morse, then the four dashes from 100 W down to 0.1 W.

The interval tunes (Lincolnshire Poacher, Cherry Ripe) are public domain melodies; the New
Star chime is an original tune. The simulated messages (groups, EAM, Skyking) are made up.
The Russian marker sounds are evocations: faithful rhythm, approximate timbre.

## Space Shuttle

`space_shuttle.fap`: space. Everything is computed on the Flipper, offline, from the clock
and the **Home zone**. Every screen explains itself on the Flipper: hold **OK** on its menu
entry, or open **Guide**.

### ISS tracker

Live position of the ISS, the Chinese Tiangong station and the Hubble telescope, computed
with SGP4, the model used by NORAD and tracking websites. Checked against the reference
library: a few meters off on position, and ±1 s on pass times.

- **Map**: the ground track (fine dots: past orbit; solid line: upcoming orbit in sunlight;
  dashes: in the Earth's shadow), the area from which the satellite is above the horizon,
  the day / night terminator, your city. The symbol at the bottom right tells whether the
  satellite is lit by the Sun. **OK** zooms ×2 around the satellite.
- **Data**: latitude, longitude, altitude, speed, what it is flying over (nearby city or
  ocean), orbit number, period, elevation and azimuth from your city, age of the elements.
- **Passes**: the next 8 passes over your city (over 3 days), in local time: day, rise
  time, maximum elevation, arrival and departure directions, duration. `*` = visible to the
  naked eye: satellite lit, dark sky (Sun below −6°), more than 10° up. A beep, a vibration
  and the green LED warn one minute before a visible pass if the screen is open.
- **Sky**: the selected pass on a sky chart (horizon as a circle, north up, zenith at the
  center), rise, peak and set times, countdown, then the live position during the pass.
- **Globe**: the Earth seen from space, centered on the satellite or on your city, with
  real day and night.

The built-in orbital elements (TLE) date from **30 November 2026**. Accuracy drops over time
(a few kilometers per day, more after an ISS maneuver): the Data screen shows their age and
"UPDATE" after two weeks. To update them, or to track other satellites, create the file
`SD Card/apps_data/flipverse/tle.txt` and paste TLEs in CelesTrak format (name on one
line, then lines 1 and 2), for example from
`celestrak.org/NORAD/elements/gp.php?CATNR=25544&FORMAT=TLE` for the ISS. Up to 5
satellites; a TLE newer than a built-in satellite replaces it. Only orbits shorter than
225 minutes are supported (no geostationary or GPS satellites).

### Planets

- **Solar system** seen from above, today's positions (inner or outer planets), with each
  planet's distance from Earth and the light travel time. The arrows move time forward or
  back.
- **Tonight**: Mercury, Venus, Mars, Jupiter and Saturn, their altitude and direction now,
  and the best time to see them during the coming night.

JPL orbital elements (Standish), accurate to a few arcminutes.

### Mars clock

Mars time (MTC, like NASA's Mars24 clock), the sol number, the Mars year and season (Ls),
the mission sol and local time of the Curiosity and Perseverance rovers, and the Earth-Mars
radio delay. Checked against the sols published by NASA.

### Voyager

The distance of Voyager 1 or 2 from Earth, counting live to the kilometer, the time their
signal takes to reach us (Voyager 1 passed one light-day on 18 November 2026), the distance
from the Sun, and the arrival time of a command sent now. Model fitted to NASA's published
distances, to about 0.1 %.

### Moon phase and Earth globe

The moon phase, as in [Chronoflip](#clocks-and-tools). The Earth spins, lit as it is right
now, with the real position of the ISS and its orbit.

### Eclipses

The next 16 eclipses of the Sun and the Moon, found lunation by lunation on the Flipper, with
what you see of them from the **Home zone**: the part of the Sun hidden, or whether the Moon
is up. **OK** opens an eclipse's page: for a solar eclipse, the Sun and the Moon drawn at the
maximum as you see them, the type worldwide (total, annular, hybrid, partial), your time of
maximum, the part hidden, start and end, the Sun's height and the place where the eclipse
peaks; for a lunar eclipse, the Moon crossing the Earth's shadow, its magnitude, the times
of the main phase, the Moon's height here and the place where it is overhead.

The Moon and Sun come from a lunar theory (Meeus, chapter 47) whose 200 or so terms are fitted to
PyEphem by `tools/gen_moon.py`: about 3" for the Moon and 2" for the Sun. Checked by
`emulator/tests/moon_test.py`: every eclipse from 2024 to 2030 matches NASA's catalogue
(type, magnitude to 0.025, time to a few minutes), and what Brussels sees of each solar
eclipse matches PyEphem to 90 s and 0.012 of magnitude. Never look at the Sun without
eclipse glasses (ISO 12312-2), even when 90 % of it is hidden.

### Moon tracker

Moonrise, moonset, the time the Moon is highest and how high, on a curve of its height over
the day, seen from the **Home zone**, to about a minute. A second view gives its distance
and apparent size, on a bar from perigee to apogee, then the next perigee, apogee and full
moon, and flags a supermoon.

### Orbit lab

Three calculators of space flight around the Earth, the Moon or Mars, whose values stay on
the SD card:

| Calculator | Gives |
| --- | --- |
| **Orbit** | Period, speed and escape speed at an altitude, turns per day, westward shift of the ground track; flags a stationary orbit (35 786 km for the Earth) |
| **Hohmann transfer** | The two burns between two circular orbits, their total and the coast time, with a drawing (400 km to geostationary: 2.40 + 1.46 = 3.85 km/s, 5 h 17 min) |
| **Rocket equation** | Tsiolkovsky's delta-v from the engine's Isp and the full and dry masses, mass ratio, exhaust speed, and what it is enough for |

### Docking game

The **Docking game** menu of Space Shuttle. Dock your capsule to a space station's port,
on six axes. The physics is Newtonian: each press fires a pulse that adds a little speed,
and nothing slows down by itself. You must arrive at 0 m, centered, straight and slowly.

**OK** changes which group the arrows control (shown at the top right):

| Group | Left / Right | Up / Down |
| --- | --- | --- |
| **MOVE** | slide left / right | move up / down |
| **TURN** | yaw (turn the nose) | pitch (nose up / down) |
| **FWD** | roll | forward / brake |

Holding an arrow fires pulses in bursts. **Back**: menu.

On screen: the fixed reticle is your camera, the cross is fixed to the port. The top bar
gives distance and speed (negative = closing in). The six lights under the bar fill in
when an axis is within tolerance: approach, Y, Z, roll, pitch, yaw. The bottom line details
the current group, with speeds. A blinking dot at the edge shows where the port is when it
leaves the field of view.

| Level | Start | Tolerances at contact |
| --- | --- | --- |
| **Easy** | 50 m, offset, already straight | 0.35 m, 0.30 m/s |
| **Normal** | 80 m, offset and rotated on all three axes | 0.25 m, 2°, 0.25 m/s |
| **Hard** | 120 m, drifting and spinning, 500 pulses of fuel | 0.20 m, 1°, 0.20 m/s |

The score rewards speed, fuel economy and precision; the best score is kept until the app
closes.

## Marlin

`marlin.fap`: the sea. Everything is computed on the Flipper, offline. Every screen explains
itself on the Flipper (fields, keys, how to read the result, limits): hold **OK** on its menu
entry, or open **Guide**.

**Read before use.** These are astronomical predictions: wind and air pressure can shift the
actual level by several decimeters, and a storm surge by much more. The depth calculation
starts from the chart depth you read on your chart: it knows nothing about silting, swell or
the boat's squat underway. The course is a straight line that ignores sandbanks, channels,
traffic and currents. The tool replaces neither official tide tables nor nautical charts.

### Ports

| Ports | What is computed | Difference with official tables |
| --- | --- | --- |
| Nieuwpoort, Oostende, Zeebrugge | Times and heights, full curve (49 harmonic constituents) | ≈ 4 min and 4-5 cm standard deviation; worst case 18 min and 13 cm (January and June 2025) |
| Blankenberge | Same, interpolated between Oostende and Zeebrugge | not compared |
| Vlissingen, Prosperpolder, Antwerpen | Times and heights derived from Zeebrugge (secondary ports), half-sine curve | ≈ 5-7 min and 5 cm standard deviation; worst case 28 min and 13 cm (January 2025, the month used for fitting) |
| Terneuzen, Hansweert, Dunkerque, Gravelines, Calais, Boulogne | **High water time only**, from the official mean difference with Antwerpen or Oostende | approximate: the real difference varies by a few tens of minutes |

For the secondary ports, the fit relies on January 2025 only; a three-day check in June at
Antwerpen gives up to 17 minutes and 15 cm of difference. For the last row there is no
height, no curve and no depth calculation: I found no freely usable tidal constants for
inland Zeeland and the French coast.

### Screens

- **Tide table**: the day's high and low waters, local time, and the current level with the
  tide's direction. **Left / Right**: port. **Up / Down**: day. **OK**: today.
- **Tide curve**: the 24-hour curve. **Left / Right** moves the cursor in 10-minute steps
  to read the height at a given time (it moves to the next day at the end of the curve).
  **Up / Down**: port. **OK**: back to now.
- **Depth & draft**: depth calculation. You enter the **draft**, the **chart depth** at the
  spot (Chart, in meters below chart datum; negative for an area that dries out) and the
  **safety margin** you want (Margin). The screen gives the water depth and the clearance
  under the keel now, the tide height needed (draft + margin − chart depth), the verdict
  (`OK UNTIL 22:36`, `TOO SHALLOW NOW`, `AGROUND NOW`…) and the windows of the day with
  enough water. **Up / Down** (or OK): field. **Left / Right**: value, in 10 cm steps (hold
  to scroll), or port. The values are saved on the SD card (`marine.bin`).
- **Springs & neaps**: the tidal range for each of the next 16 days, with the date of the
  next spring tide (S) and the next neap tide (N).
- **Course & distance**: true and magnetic course, distance in nautical miles, time at the
  chosen speed and return course between Nieuwpoort, Oostende, Blankenberge, Zeebrugge,
  Vlissingen, Breskens, Dunkerque, Gravelines, Calais, Boulogne and Ramsgate (harbor
  entrances, entered to the arcminute: check them on your chart). No route to Antwerp or
  Terneuzen: a straight line makes no sense on the Scheldt.
  **Up / Down**: departure. **Left / Right**: destination. **OK**: speed (4 to 25 knots).
  **Long OK**: magnetic variation, 2° E by default, to set from your chart.
- **Moon phase** and **Sun & golden hour**: the same screens as in Chronoflip.
- **Navigation**: the tools of the [Navigation](#navigation) section below.

In the tide screens, **long OK** switches the reference level: **LAT** (nautical chart
datum, the default; renamed ALAT in 2026) or **TAW** (as in the public tide tables). The
depth calculation always works relative to chart datum.

### Method

Nieuwpoort, Oostende, Zeebrugge: harmonic prediction with 49 constituents, using the
constants published for these tide gauges ("Harmonic tidal predictions", Infrastructuur in
het Leefmilieu 1/99, analyses 1978-1996), then fitted to the official tables of January and
June 2025: adjusted mean level, annual constituent halved, two small constituents flipped,
one very uncertain constituent dropped. Vlissingen, Prosperpolder, Antwerpen: for high and
low water, time and height offsets computed from the Zeebrugge tide (linear relations
fitted on the 2025 Getijtafels). The other ports: mean high water differences published in
the Getijtafels of the Vlaamse Hydrografie.

### Navigation

The **Navigation** page of Marlin. **Up / Down**: field, **Left / Right**: value (hold to go
faster). The values are saved in `tools.bin`.

- **Course to steer**: the heading to hold a track over the ground despite a current. Enter
  the track you want, the boat speed through the water, the current's set (the direction it
  flows to) and drift, and the distance. Gives the true and magnetic course to steer (with
  the magnetic variation set in Course & distance), the speed over ground, the time and the
  arrival time. Leeway is not included.
- **Speed / time / distance**: choose what to find; enter the other two. When finding the
  time, the arrival time if you leave now.
- **Lights & horizon**: the distance to your horizon, the distance at which a light of a
  given height rises over the horizon (2.08 × √h, standard refraction) and the distance at
  which you will see it, limited by its nominal range.
- **Anchoring**: the rode to let out (scope 3:1, 5:1 or 7:1 of the depth at high water plus
  the bow height) and the swing radius.
- **Beaufort**: Beaufort force and name from the wind in knots, in m/s and km/h, and the
  probable wave height in the open sea (WMO).

## Sextant

`sextant.fap`: the night sky and celestial navigation, from the **Home zone**. Everything is
computed on the Flipper, offline; the sky maths are checked against PyEphem (see
[Emulator](#emulator)).

### Star finder

The 57 navigational stars of the Nautical Almanac and Polaris, with their altitude and
direction right now. The **list** shows the stars above the horizon, brightest first, with
magnitude, altitude and compass direction; the header says "daylight" while the Sun is
higher than −6°. **OK** switches to the **sky chart**: horizon as a circle, north up, east on
the right, zenith in the center, bright stars drawn bigger, with the selected star's
constellation, magnitude, altitude to the arcminute and azimuth. **Up / Down**: previous /
next star.

Positions are precessed to the date and accurate to about 2 arcminutes (no nutation or
aberration): enough to find a star, not to reduce a star sight.

### Noon sight

Latitude from the Sun's altitude at local noon, the classic sextant fix. Enter the
sextant reading of the Sun's lower limb (**Hs**, degrees then minutes: a press changes
0.1′, holding changes 1′ per step), the index correction (**IC**, to add: + when the index
error is off the arc), your height of eye and whether the Sun is south or north of you.
The app applies dip, refraction, parallax and semi-diameter, takes the Sun's declination
at local apparent noon and gives the observed altitude **Ho** and the **latitude**. The
header shows the time of local apparent noon at the Home zone's longitude; the bottom line
gives the altitude expected at the Home zone, to check a reading.

Take the highest altitude the Sun reaches: it stops rising at noon. The Sun is computed to
about 0.01° (Meeus), so a good sight gives the latitude to about one nautical mile. A
backup and a way to learn, not a replacement for the Nautical Almanac.

### Astro clock

UTC, Julian date and MJD, day of year, Greenwich mean sidereal time and local sidereal
time at the Home zone, equation of time and local apparent (sundial) time, GPS week and
seconds (GPS = UTC + 18 s), Unix time.

### Meteor showers

The 13 main meteor showers, starting with the current or next one: peak date and activity
period (mean values from the International Meteor Organization calendar; the peak can move
by a day), ZHR, speed, the radiant's altitude and direction now, the Moon's illumination on
the night of the peak, and the parent comet or asteroid. **Left / Right**: shower. **OK**:
back to the next one.

**Moon phase**: the same screen as in Chronoflip.

## Afterglow

`afterglow.fap`: screensavers. They all run by themselves; **OK** restarts the animation.

### Retro

- **Starfield**: a trip through the stars, **Up / Down** sets the speed.
- **Code rain**: falling characters, hacker-movie style.
- **Pipes**: pipes that build themselves until the screen is full.
- **3D maze**: a walk through a wireframe maze.
- **Flying floppies**: floppy disks flying across the screen.

### Demoscene

- **Bouncing logo**: the FLIPVERSE logo bounces and changes style at each edge. When it
  hits a corner exactly, the screen celebrates ("CORNER!", beep, green LED) and counts the
  corners.
- **Game of life**: Conway's automaton on a 64 × 32 torus. It starts again by itself when
  the population dies out or freezes.
- **Fire**, **Tunnel**, **Plasma**: effects computed pixel by pixel, dithered to 1 bit to
  fake shades of gray.
- **Lissajous**: oscilloscope figures on a graticule, rotating and changing every
  15 seconds.

### Space

- **Rocket launch**: countdown, ignition, liftoff, max-Q, booster and first stage
  separation, orbit insertion, with telemetry (accelerated flight time).
- **Hyperspace**: cruise, hyperdrive charging, jump, tunnel, then exit near a planet.
- **Starship**: a 3D ship with shaded facets, to rotate with the arrows.
- **Docking**: approach to a station until docking, seen from the alignment camera, with
  distance, speed and offsets.

The ships, the rocket and the station are original drawings.

## Chronoflip

`chronoflip.fap`: geek clocks and time tools.

### Binary clock and time zones

The Flipper's clock gives local time, with no notion of time zone. So set **Home zone** in
the app's menu to the city whose time your Flipper shows (Brussels by default): the time in
the other cities follows, daylight saving time included.

- **Single city view**: hours, minutes and seconds in binary, with the city name, its
  current UTC offset and `+1d` / `-1d` when it is already the next day or still the
  previous day.
- **World view**: four cities at once, hours (5 bits) and minutes (6 bits). A `+` or a `-`
  after the city code marks the next or the previous day.

Cities: Los Angeles, New York, São Paulo, UTC, London, Brussels, Dubai, Delhi, Bangkok,
Hong Kong, Tokyo, Sydney. To add one, add a line to the `zones` table in `src/zones.c`
(with its coordinates, used by the sun screen) and increase `ZONE_COUNT` in `src/app.h`.

The daylight saving rules (Europe, United States, Australia) are hard-coded: if a country
changes them one day, `src/zones.c` will need an update.

### Clocks and tools

- **Flip clock**: a split-flap clock, the flaps turn over at each new minute.
- **Analog clock**: a dial with hands, with the time, the date and the city.
- **Stopwatch**: to the hundredth of a second, with the last two laps.
- **Pomodoro**: 4 focus sessions (25 min by default), 5-minute breaks, then a 15-minute
  long break. Each phase ends with a beep, a vibration and the LED, even if another screen
  of the app is shown.
- **Calendar**: the month with ISO week numbers and today highlighted.
- **Moon phase**: the moon's appearance, phase, illuminated percentage, age and next full
  or new moon. The picture is flipped if the home city is in the southern hemisphere.
- **Sun & golden hour**: sunrise and sunset, golden hour (sun between −4° and +6°) and blue
  hour (between −6° and −4°), morning and evening, for the 12 cities. The bottom line says
  live whether it is golden hour or blue hour and how long is left, or how long until the
  next golden hour.

The stopwatch and the Pomodoro keep running when you go back to the menu or switch screens;
they stop when you exit the app.

Accuracy: sun times within 3 minutes, moon phase within a few tenths of a percent of
illumination, and phase dates within about half an hour.

## Ohm Sweet Ohm

`ohm_sweet_ohm.fap`: electronics for the workbench. Unless stated otherwise, in these
tools: **Up / Down** selects the field, **Left / Right** changes the value (hold to
scroll). Choices are saved on the SD card, in `tools.bin`.

- **Resistor colors**: the color code of 4- or 5-band resistors. **Left / Right**: band.
  **Up / Down**: color (only the colors allowed for that band). **OK**: 4 or 5 bands,
  keeping the value. Shows the value, the tolerance and the standard series that contains
  it (E12, E24 or E96). The Flipper's screen has no colors: the bands are named under the
  drawing (BLK, BRN, RED, ORG, YEL, GRN, BLU, VIO, GRY, WHT, GLD, SLV).
- **LED resistor**: the series resistor for 1 to 6 LEDs (red, yellow, orange, green,
  3 V green, blue, white, UV, infrared, with their typical forward voltage), depending on
  the supply (3 to 24 V) and the current (1 to 50 mA). Gives the exact value, the next E24
  value up, the resulting current, the power dissipated and the resistor power rating to
  pick (at least twice as much).
- **Voltage divider**: for an input voltage and a target output voltage (in 0.1 V steps),
  the best pair of E24 resistors, the resulting voltage with its error, and the divider
  current. Handy to bring a voltage down to an analog input.
- **555 timer**: the NE555 in astable mode. For R1, R2 (100 Ω to 1 MΩ) and C (1 nF to
  68 µF): frequency, high and low times, duty cycle, and the waveform drawn. **OK** plays
  the frequency on the speaker (from 20 Hz to 8 kHz), or blinks the LED with the output
  when it is slower.
- **Number bases**: an 8- or 16-bit number in decimal, signed, hexadecimal, octal and
  binary, with its ASCII character or the name of the control character. **Up / Down**:
  ±1. **Left / Right**: bit under the cursor. **OK**: flip that bit. **Long OK**: 8 or
  16 bits.

The calculations use the usual formulas: hyperfocal distance H = f² / (N × c) + f; NE555:
high time 0.693 × (R1 + R2) × C, low time 0.693 × R2 × C. The results are indicative: check
the components' datasheets.

## Development

### Repository layout

```text
flipverse/
├── application.fam         the apps: sources, icon, category, version of each
├── VERSION                 project version (MAJOR.MINOR.PATCH)
├── CHANGELOG.md            version history (in French)
├── LICENSE                 MIT license
├── AUTHORS.md              author, the part written by Claude, contributions
├── THIRD_PARTY_NOTICES.md  code, fonts and data by other authors
├── CONTRIBUTING.md         how to contribute
├── README.md               this file (English); README.fr.md in French
├── src/                    the apps' C code (see the table below)
├── icons/                  10 × 10 app icons (icon_<appid>.png)
├── data/                   files for the SD card: tle.txt, example terminal.txt
├── docs/                   app briefs and screenshots
├── emulator/               emulator: Flipper runtime, flipemu.py, page, examples, tests
├── tools/                  update_tle.py (TLE), gen_stars.py (star catalog), gen_moon.py (Moon series), version.py (versions)
├── .editorconfig           editor settings (UTF-8, LF, indentation)
└── .github/                workflows (build, release, update-data), issue and PR templates,
                            Dependabot
```

### Code layout

Each file in `src/` starts with a header: what it does and which apps compile it. Code
comments are in French.

| File | Purpose | Apps |
| --- | --- | --- |
| `app.h` | Single header: modes, per-screen state, menus, modules, prototypes | all |
| `main.c` | Flipper glue: screen, timer, sound, LED, vibration, SD card, settings, old folder migration | all |
| `core.c` | Menu engine and mode dispatch | all |
| `help.c` | Help screens: wrapped, scrolling text opened from the menu (hold OK) | all |
| `help_marlin.c`, `help_space_shuttle.c` | Help texts of Marlin and Space Shuttle (`help_none.c`: the apps without help yet) | Marlin, Space Shuttle |
| `gfx.c` | Theme, clipped boxes, big text, sprites, dithering, framebuffer, mini terminal | all |
| `zones.c` | Time zones, daylight saving time, calendar, city coordinates | all |
| `app_flippywood.c` | Entry point, menus and modules of Flippywood | Flippywood |
| `app_skywave.c` | Entry point and menu of Skywave | Skywave |
| `app_space_shuttle.c` | Entry point, menus and modules of Space Shuttle | Space Shuttle |
| `app_marlin.c` | Entry point and menu of Marlin | Marlin |
| `app_afterglow.c` | Entry point, menus and modules of Afterglow | Afterglow |
| `app_chronoflip.c` | Entry point and menu of Chronoflip | Chronoflip |
| `app_ohm_sweet_ohm.c` | Entry point and menu of Ohm Sweet Ohm | Ohm Sweet Ohm |
| `props.c` | Movie props | Flippywood |
| `boot.c` | Boot simulator (script engine + desktop) | Flippywood |
| `onset.c` | Slate, timelapse, ND filter, depth of field | Flippywood |
| `tools.c` | Tools: header bar, fields, number formats, E series, `tools.bin` settings | Flippywood, Ohm Sweet Ohm, Sextant, Marlin |
| `bench.c` | Resistor color code, LED resistor, voltage divider, NE555, bases | Ohm Sweet Ohm |
| `radio.c` | Shortwave stations: data, schedules, simulated sounds, receiver, decoder, fact sheets | Skywave |
| `sat.c` | Orbital calculations: TLE, SGP4, reference frames, Sun, pass search | Space Shuttle |
| `space.c` | Satellite tracker (map, data, passes, sky, globe) | Space Shuttle |
| `astro.c` | Planets, Mars time, Voyager | Space Shuttle |
| `moon.c` | Precise Moon and Sun, parallax, new and full moons, eclipses with local circumstances | Space Shuttle |
| `moon_terms.inc` | Periodic terms of the Moon and the Sun, fitted to PyEphem by `tools/gen_moon.py` | Space Shuttle |
| `eclipse.c` | Eclipses and Moon tracker screens | Space Shuttle |
| `orbit.c` | Orbit lab: orbit, Hohmann transfer, rocket equation | Space Shuttle |
| `worldmap.c` | Land / sea masks for the map and the globe | Space Shuttle |
| `tle_builtin.inc` | Built-in TLEs, generated by `tools/update_tle.py` | Space Shuttle |
| `docking.c` | Docking game | Space Shuttle |
| `marine.c` | Tides, depth, course and distance | Marlin |
| `nav.c` | Course to steer, speed/time/distance, lights, anchoring, Beaufort | Marlin |
| `tide_table.inc` | Harmonic tidal constants | Marlin |
| `savers.c` | Retro screensavers (stars, code rain, pipes, maze, floppies) | Afterglow |
| `demo.c` | Demoscene screensavers (logo, life, fire, tunnel, plasma, Lissajous) | Afterglow |
| `ships.c` | Space screensavers (rocket, hyperspace, ship, docking) | Afterglow |
| `app_sextant.c` | Entry point and menu of Sextant | Sextant |
| `sextant.c` | Star finder, noon sight, astro clock, meteor showers | Sextant |
| `celestial.c` | Sky maths with no display: sidereal time, precession, Sun, refraction, dip, Moon (tested against PyEphem) | Sextant |
| `stars.inc` | The 57 navigational stars and Polaris, generated by `tools/gen_stars.py` | Sextant |
| `clocks.c` | Clocks, stopwatch, Pomodoro, calendar | Chronoflip |
| `sky.c` | Moon and sun (phase, sunrise, sunset, golden hour) | Flippywood, Space Shuttle, Marlin, Sextant, Chronoflip |

Each screen is a **module** (`enter`, `tick`, `draw`, `input`) declared in `app.h` and
plugged into its app's `app_*.c`. The timer calls `tick` 20 times per second
(`HH_TICK_MS` = 50 ms).

A few recipes:

- **Add a machine to the boot simulator**: a `BootStep` table in `src/boot.c` and a menu
  line in `src/app_flippywood.c`.
- **Add an app to the ecosystem**: a `src/app_<appid>.c` (menus and modules), an icon
  `icons/icon_<appid>.png` and an `App(...)` block in `application.fam` with
  `fap_category="Flipverse"`. The emulator, the tests and the releases pick it up
  automatically.
- **Add a city**: a line in the `zones` table of `src/zones.c` (with its coordinates) and
  `ZONE_COUNT` in `src/app.h`.
- **Update a radio schedule**: the `sched_…` tables at the top of `src/radio.c`.
- **Track other satellites**: the `SATELLITES` list in `tools/update_tle.py`.
- **Change the star catalog**: the `STARS` list in `tools/gen_stars.py`, then run it
  (needs PyEphem).

Firmware functions marked `-` in `api_symbols.csv` (such as `atof` or `abs`) are not
available to apps: using them gives a "Missing Imports" error on launch, even if the build
succeeds.

### Building

With [ufbt](https://pypi.org/project/ufbt/), for the Momentum firmware:

```sh
pip install ufbt
ufbt update --index-url=https://up.momentum-fw.dev/firmware/directory.json
ufbt                                  # the eight .fap files land in dist/
ufbt launch APPID=space_shuttle       # build, upload and start one app (Flipper over USB)
```

For the official firmware, just run `ufbt update` instead of the second line.

Without installing anything: the `build.yml` workflow builds the `.fap` files on every
push. Download them from the repository's **Actions** tab, *Artifacts* section.

### Emulator

`emulator/` runs Flipper Zero apps outside the Flipper, from their **own C code**: the
Flipverse apps, and any other app with an `application.fam`. The code is compiled against a
runtime that does what the firmware does: furi threads, queues, mutexes and timers, the GUI
with view ports, ViewDispatcher, SceneManager and the usual modules, notifications, the SD
card, dialogs. Each app runs its real `main` loop, and the screen is drawn with u8g2 and the
firmware's five fonts, pixel for pixel.

**In a browser**: a standalone page in the style of the Flipverse posters, with the handheld
(screen, D-pad, Back; keyboard: arrows, Enter, Escape), long press and repeat as on the
Flipper, sound, LED, vibration, the app's logs, an adjustable clock (up to × 3600) and an
editable SD card. A `.wasm` built by `flipemu.py` can be dropped on it.

```sh
sudo apt install clang lld wasi-libc binaryen gcc-multilib "libclang-rt-$(clang -dumpversion | cut -d. -f1)-dev-wasm32"   # once
python3 emulator/build.py        # creates emulator/dist/flipverse-emulator.html
```

Without installing anything: every push produces the page in the **Actions** tab
(`flipverse-emulator` artifact), and every release attaches it to its files.

**Your own app**: `emulator/flipemu.py` takes any app folder, as ufbt does.

```sh
python3 emulator/flipemu.py serve path/to/my_app    # http://localhost:8000, rebuilt and reloaded on save
python3 emulator/flipemu.py build path/to/my_app    # a page and a .wasm to share
python3 emulator/flipemu.py run path/to/my_app ok down shot:menu.png   # native, sanitizers, screenshots
```

Two example apps in `emulator/examples/` (Hello Flipper, Widgets Tour) are templates to start
from; CI builds them with ufbt too.

**Tests**: `python3 emulator/build.py --test` compiles every source like ufbt (32 bits,
`-Werror`), checks Sextant's sky maths against PyEphem (`pip install ephem`), runs each app
natively with AddressSanitizer and UBSan under random key presses, and checks that
WebAssembly and native draw identical frames. `python3 emulator/screens.py` then regenerates
the screenshots in `docs/screens/`.

Everything else (supported API, limits, architecture, runtime.js API) is in
[emulator/README.md](emulator/README.md) ([en français](emulator/README.fr.md)).

### Versions and releases

The project follows [semantic versioning](https://semver.org/): `MAJOR.MINOR.PATCH`.
MAJOR goes up when a change breaks something (settings format, SD card files), MINOR for a
new feature (a screen, an app, a station), PATCH for a fix.

- **One version for all apps**, in the `VERSION` file. `fap_version`, in
  `application.fam`, takes `MAJOR.MINOR` from it (the firmware only accepts two numbers).
- Every visible change goes into the **[Non publié]** (unreleased) section of
  [CHANGELOG.md](CHANGELOG.md), as you go.
- `python3 tools/version.py check` checks that everything agrees. CI runs it on every push.

Branches: **`dev`** for development, **`main`** for released code. Versions are `vX.Y.Z`
tags on `main`.

Releasing a version:

```sh
python3 tools/version.py release minor     # or major, patch, or a number: 0.9.0
git commit -am "release: v0.10.0"
# merge dev into main (pull request), then on main:
git tag -a v0.10.0 -m "Flipverse 0.10.0"
git push origin v0.10.0
```

`tools/version.py release` updates `VERSION`, `application.fam` and the version badges of
both READMEs, then turns the [Non publié] section of the CHANGELOG into a dated section.
The tag triggers `release.yml`, which checks the version, builds the `.fap` files and the
emulator, and creates the GitHub release with the CHANGELOG notes.

### Automatic updates

The Flipper has no internet access: automation happens on GitHub, and the files still have
to be copied to the SD card.

| Workflow | When | What it does |
| --- | --- | --- |
| `build.yml` | Every push and pull request | Checks the version, builds the `.fap` files, tests the apps in the emulator, publishes the emulator as an artifact |
| `release.yml` | `vX.Y.Z` tag | Publishes the release: SD card pack, `.fap` files, `tle.txt`, emulator, CHANGELOG notes |
| `update-data.yml` | Every Monday, or **Actions** > *Weekly data update* > *Run workflow* | Downloads fresh TLEs from CelesTrak (`tools/update_tle.py`), saves them to `data/tle.txt` and `src/tle_builtin.inc`, rebuilds and refreshes the `data` release |

Stable links to the week's data, worth bookmarking on your phone:
[`…/releases/download/data/tle.txt`](https://github.com/dafreshtouch/flipverse/releases/download/data/tle.txt) and
[`…/releases/download/data/space_shuttle.fap`](https://github.com/dafreshtouch/flipverse/releases/download/data/space_shuttle.fap).
`tle.txt` goes to `SD Card/apps_data/flipverse/`, the `.fap` files to `SD Card/apps/Flipverse/`.

Tides, planets, Mars and Voyager need no updates. The radio schedules are updated by hand,
with a change to the repository; the build follows automatically.

## Troubleshooting

If the Flipper shows "Not enough RAM" on launch, restart it and launch the app again: free
memory gets fragmented with use.

If Momentum's global "Dark Mode" is on, the firmware inverts the colors: set **Theme** to
the other value.

## License and credits

Flipverse is free software, under the [MIT license](LICENSE): you can use, modify and
redistribute it, including in a commercial project, as long as you keep the copyright
notice. Each source file carries its license identifier (`SPDX-License-Identifier: MIT`).

- **Author**: dafreshtouch, rights holder.
- **Written with Claude** (Anthropic), under the author's direction: code, tools and
  documentation. Details in [AUTHORS.md](AUTHORS.md) (in French).
- **Work by other authors**: u8g2 (BSD 2-clause) and the Flipper's five fonts in the
  emulator, the land / sea mask from global-land-mask (MIT), and the sources of the
  calculations and data (SGP4, tides, planets, radio schedules, star catalog, meteor
  showers). Licenses and notices in
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) (in French).
- **Contributing**: [CONTRIBUTING.md](CONTRIBUTING.md) (in French).

Flipper Zero is a trademark of Flipper Devices Inc. Flipverse is an independent project,
not affiliated with Flipper Devices.
