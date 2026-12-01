# Flipverse

**English** · [Français](README.fr.md)

[![Build](https://github.com/dafreshtouch/flipverse/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/dafreshtouch/flipverse/actions/workflows/build.yml)
[![Version](https://img.shields.io/badge/version-0.10.0-ff8c28)](CHANGELOG.md)
[![License MIT](https://img.shields.io/badge/license-MIT-1b130b)](LICENSE)
![Flipper Zero](https://img.shields.io/badge/Flipper%20Zero-official%20%7C%20Unleashed%20%7C%20Momentum-1b130b)

**Flipverse** is an ecosystem of 18 apps for the Flipper Zero: each app has its domain and a
name that tells what it does. Cinema with **Flippywood**, radio with **Skywave**, space with
**Space Shuttle**, the sea with **Marlin**, the night sky and celestial navigation with
**Sextant**, screensavers with **Afterglow**, clocks with **Chronoflip**, electronics with
**Ohm Sweet Ohm**, the pilot's flight computer with **Squawk**, chemistry with **Mendeleev**,
model rocketry with **Liftoff**, amateur radio satellites with **Uplink** and weather balloons
with **Sonde Hunter**. Two games, **Touchdown** (land a plane) and **Slingshot** (gravity
assists), and three instruments to wire to the GPIO header: a variometer (**Thermal**), a
seismograph (**Richter**) and a Geiger counter (**Becquerel**). Everything is drawn in 1 bit,
128 × 64, and computed on the Flipper, offline.

Install them all or one at a time: they live in the same folder (`Apps > Flipverse`) and
share their settings. To try them without a Flipper, the **emulator** runs their real code
in a browser, and it runs **your own Flipper app** too (see [Emulator](#emulator)).

## Contents

- [The apps](#the-apps) · [Installation](#installation) · [Settings and SD card](#settings-and-sd-card) · [Controls](#controls)
- Apps in detail: [Flippywood](#flippywood) · [Skywave](#skywave) ·
  [Space Shuttle](#space-shuttle) · [Marlin](#marlin) · [Sextant](#sextant) ·
  [Afterglow](#afterglow) · [Chronoflip](#chronoflip) · [Ohm Sweet Ohm](#ohm-sweet-ohm) ·
  [Squawk](#squawk) · [Mendeleev](#mendeleev) · [Liftoff](#liftoff) · [Touchdown](#touchdown) ·
  [Slingshot](#slingshot) · [Thermal](#thermal) · [Richter](#richter) ·
  [Becquerel](#becquerel) · [Uplink](#uplink) · [Sonde Hunter](#sonde-hunter)
- [Hardware](#hardware): the modules to wire for Thermal, Richter and Becquerel
- [Big screen: the Deck](#big-screen-the-deck): an ESP32 case with a 3.5" screen and buttons
  for every app
- [Development](#development): [repository](#repository-layout) ·
  [code](#code-layout) · [building](#building) · [emulator](#emulator) ·
  [versions and releases](#versions-and-releases) · [automatic updates](#automatic-updates)
- [Troubleshooting](#troubleshooting) · [License and credits](#license-and-credits)

## The apps

Each app keeps to its domain, so it stays light in memory and you only install what you use.
They share the same engine, the same settings and the same version (see
[CHANGELOG.md](CHANGELOG.md), in French).

| App | Domain | File | What's inside | .fap |
| --- | --- | --- | --- | --- |
| **Flippywood** | Cinema | `flippywood.fap` | Fake movie screens, retro boot sequences, digital slate, timelapse, ND filter, depth of field, golden hour | 52 KB |
| **Skywave** | Radio | `skywave.fap` | 30 legendary shortwave stations: receiver, decoder, schedules, fact sheets | 57 KB |
| **Space Shuttle** | Space | `space_shuttle.fap` | ISS tracker and passes, planets, Mars time, Voyager, moon, globe, docking game | 90 KB |
| **Marlin** | Sea | `marlin.fap` | Tides of 82 ports from Belgium to the Mediterranean and the UK, your own tide tables, depth, springs and neaps, course and distance, course to steer, lights range, anchoring, Beaufort, moon, sun | 104 KB |
| **Sextant** | Night sky | `sextant.fap` | 57 navigational stars and Polaris with a sky chart, noon sight latitude, astro clock, meteor showers, moon | 48 KB |
| **Afterglow** | Screensavers | `afterglow.fap` | 15 retro, demoscene and space screensavers | 46 KB |
| **Chronoflip** | Clocks | `chronoflip.fap` | Binary, Nixie, flip and analog clocks, stopwatch, Pomodoro, calendar, moon, sun | 37 KB |
| **Ohm Sweet Ohm** | Electronics | `ohm_sweet_ohm.fap` | Resistor color code, LED resistor, voltage divider, 555 timer, number bases | 28 KB |
| **Squawk** | Aviation | `squawk.fap` | Pilot's flight computer (E6B): wind triangle with a drawing, crosswind, pressure and density altitude, true airspeed, fuel, standard atmosphere; ICAO alphabet with Morse, transponder codes, tower light signals on the LED | 51 KB |
| **Mendeleev** | Chemistry | `mendeleev.fap` | The 118 elements on one screen with a sheet for each, molar mass with ready-made formulas, CODATA 2022 constants, unit converter | 46 KB |
| **Liftoff** | Model rocketry | `liftoff.fap` | 13 certified Estes and AeroTech motors with their thrust curves, apogee simulator with ejection delay, parachute size, NAR safety distances, countdown | 34 KB |
| **Touchdown** | Landing game | `touchdown.fap` | Final approach in a cockpit view: perspective runway, PAPI on the screen and the LED, 4 levels, flare with the rudder, score out of 1000 | 31 KB |
| **Slingshot** | Puzzle game | `slingshot.fap` | 12 levels of gravity assists: fixed and orbiting planets, dotted aim, boosts, three stars per level | 29 KB |
| **Thermal** | Variometer | `thermal.fap` | BMP280 pressure sensor on the GPIO: climb beeps, altitude, thermal average, 2-minute graph, CSV flight log | 33 KB |
| **Richter** | Seismograph | `richter.fap` | MPU6050 accelerometer on the GPIO: scrolling drum, STA/LTA detector with alarm, peak acceleration and Mercalli intensity, event log, bubble level | 31 KB |
| **Becquerel** | Geiger counter | `becquerel.fap` | Geiger tube module on the GPIO: counts per minute, µSv/h, clicks and LED, alarm, history, dose since start, minute log | 28 KB |
| **Uplink** | Ham satellites | `uplink.fap` | ISS, SO-50, AO-91, PO-101, RS-44, AO-07, FO-29: next passes, antenna pointing, Doppler-corrected frequencies, pass tracks in the sky, frequency table | 55 KB |
| **Sonde Hunter** | Weather balloons | `sonde_hunter.fap` | **Experimental.** Receives RS41 radiosondes (400 to 406 MHz) with the built-in radio: bearing and distance, wind layers, landing prediction | 39 KB |

The last column is the size of the file built for Momentum. Screenshots and one brief per
app (for branding and promotion, in French) are in [docs/APPS.md](docs/APPS.md) and
[docs/screens/](docs/screens/).

## Installation

Each release is built three times, once per firmware: a `.fap` only runs on a firmware with
the same API version as the one it was built for, and the firmwares are not all at the same
API version (in December 2026, Momentum is at API 87, the official firmware and Unleashed at
API 88). First find your firmware: its version shows in the Flipper mobile app, in qFlipper,
or on the Flipper in `Settings > About`. A version starting with `mntm-` is Momentum, one
starting with `unlshd-` is Unleashed, a plain number such as `1.3.4` is the official firmware.

| Firmware | Whole ecosystem | One app |
| --- | --- | --- |
| Official | `flipverse-X.Y.Z-official-sd-card.zip` | `<app>-official.fap` |
| Unleashed | `flipverse-X.Y.Z-unleashed-sd-card.zip` | `<app>-unleashed.fap` |
| Momentum | `flipverse-X.Y.Z-momentum-sd-card.zip` | `<app>-momentum.fap` |

The release notes give the API version of each build.

**The whole ecosystem**: download the SD card pack for your firmware from the
[latest release](https://github.com/dafreshtouch/flipverse/releases/latest) and unzip it at the root of the Flipper's
SD card, replacing the existing files. It holds `apps/Flipverse/` (the eighteen apps), `apps_data/flipverse/tle.txt` (fresh
orbits for Space Shuttle), `apps_data/flipverse/tle_ham.txt` (fresh orbits for Uplink) and
`apps_data/flipverse/tides/README.txt` (how to add your own tide tables to Marlin).

**One app**: download just its `.fap` for your firmware from the release (for example
`space_shuttle-momentum.fap`) and copy it to `SD Card/apps/Flipverse/` (Flipper mobile app
over Bluetooth, qFlipper, or an SD card reader). You can rename it `space_shuttle.fap`; delete
any older copy of the same app first, so that it does not show up twice.

The apps show up in `Apps > Flipverse`. Builds of the latest commit, for each firmware, are
also in the repository's **Actions** tab (latest *Build* run, *Artifacts* section, for example
`flipverse-flipverse-momentum-api87.1`).

If the Flipper shows an API version error on launch, the `.fap` does not match the firmware:
take the build for your firmware, update the firmware if it is older than the release, or
[rebuild](#building) for it. Other firmwares (based on one of these three) usually take the
build of the firmware they follow, as long as the API version is the same.

## Settings and SD card

Settings in each app's menu: **Sound** (beeps and vibration, to switch off during a sound
take), **Theme** (Dark = lit text on a dark screen, Light = the opposite), **Big screen** (see
[Big screen: the Deck](#big-screen-the-deck)) and **Home zone**
(the city the Flipper is in, see [Binary clock and time zones](#binary-clock-and-time-zones);
only in the apps that use it: Flippywood, Skywave, Space Shuttle, Marlin, Sextant,
Chronoflip, Uplink and Sonde Hunter). Settings are **shared by all apps**: the city chosen in
one applies to the others. The values entered in the newer apps (from Squawk to Sonde Hunter)
are kept in one file per app.

The backlight stays on while an app is open.

All files live in `SD Card/apps_data/flipverse/`:

| File | Purpose | Created by |
| --- | --- | --- |
| `settings.bin` | Sound, theme, big screen, Home zone, countdown, Pomodoro and binary clock settings | The apps, on exit |
| `marine.bin` | Marlin settings: port, chart datum, draft, chart depth, safety margin, magnetic variation, route and speed | Marlin |
| `tools.bin` | Slate numbers, the noon sight and the values of the Flippywood, Ohm Sweet Ohm and Marlin navigation tools | Flippywood, Ohm Sweet Ohm, Sextant, Marlin |
| `terminal.txt` | Custom text for the Hacker terminal (optional) | You, see [Movie props](#movie-props) |
| `tle.txt` | Fresh orbital elements for Space Shuttle (optional) | You, the SD card pack or the [weekly update](#automatic-updates) |
| `squawk.bin`, `mendeleev.bin`, `liftoff.bin`, `touchdown.bin`, `slingshot.bin`, `thermal.bin`, `richter.bin`, `becquerel.bin`, `uplink.bin`, `sondehunter.bin` | Settings of the newer apps, one file each: values of the calculators, best scores, stars, sensor setup, tube, position | Each app, a second after a change and on exit |
| `tle_ham.txt` | Fresh orbital elements for Uplink (optional) | You, the SD card pack or the [weekly update](#automatic-updates) |
| `thermal_YYYYMMDD_HHMM.csv` | Thermal flight log, one line per second: time, altitude, vertical speed, pressure, temperature | Thermal, **Flight log** |
| `richter.csv` | Earthquakes detected by Richter: start time, seconds, mg, Hz, intensity | Richter |
| `geiger.csv` | Becquerel counts, one line per minute: date, counts per minute, µSv/h | Becquerel |
| `tides/*.csv` | Your own tide tables for Marlin (optional), up to 12; `tides/README.txt` explains their format | You (see [Your own tide tables](#your-own-tide-tables)) or `tools/tides.py`; `README.txt` comes with the SD card pack |

Before Flipverse (version 0.8), this folder was `apps_data/flippywood/`. On first launch,
the apps copy its files to `apps_data/flipverse/` without overwriting anything; the old
folder can then be deleted.

## Controls

| Screen | Keys |
| --- | --- |
| Everywhere | **Back**: return to the menu (exit from the main menu) |
| Menu of Space Shuttle, Marlin, Squawk, Mendeleev, Liftoff, Touchdown, Slingshot, Thermal, Richter, Becquerel, Uplink and Sonde Hunter | **Hold OK** on an entry: its guide, what the screen shows and how to use it (**Up / Down** scroll, **Left / Right** page, **OK** opens the screen). The **Guide** entry explains the app |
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
| Tide port (Marlin) | **Up / Down**: move. **Right** or **OK** on a region: its ports. **Left**: back to the regions. **OK** on a port: pick it and open its Tide table |
| Noon sight, navigation and electronics tools | **Up / Down**: field. **Left / Right**: value (hold to go faster) |
| Meteor showers | **Left / Right**: shower. **OK**: the next one |
| Skywave stations | **Left / Right**: previous / next station. **OK**: mute / unmute. **Down**: receiver → decoder → schedule → fact sheet; in the schedule and the fact sheet, **Up / Down** scroll the text, then move to the next view |
| Squawk, Liftoff and Mendeleev calculators | **Up / Down**: field. **Left / Right**: value (hold to go faster). **OK**: the drawing (Wind triangle), the altitude curve (Apogee & delay) |
| Standard atmosphere | **Up / Down** or **Left / Right**: altitude, 500 ft steps (hold: 5000 ft) |
| ICAO alphabet | **Left / Right** or **Up / Down**: letter, then the digits. **OK**: play the Morse code on the buzzer and the green LED |
| Transponder codes | **Left / Right**: digit. **Up / Down**: change it (0 to 7). **OK**: IDENT |
| Light signals | **Up / Down**: signal |
| Periodic table | **Arrows**: move. **OK**: the element's sheet; on the sheet, **Left / Right**: previous / next element, **OK**: back to the table |
| Molar mass | **Left / Right**: move along the line (ready-made formulas, each element, the mass). **Up / Down**: change the formula, the number of atoms (0 removes the element) or the mass. **OK**: pick another element in the table, or add one (on **+**) |
| Constants, Frequencies (Uplink) | **Up / Down**: scroll |
| Motors | **Left / Right** or **Up / Down**: motor |
| Range safety | **Left / Right**: motor class |
| Liftoff countdown | **Up / Down**: seconds. **OK**: start, **OK** again to abort |
| Touchdown | **Down**: pull (nose up). **Up**: push (nose down). **Left / Right**: bank, then rudder below 30 ft. **OK**: go around; after the landing, start again |
| Slingshot | Level grid: **arrows** and **OK**. Aiming: **Left / Right** turn the launcher (hold: faster), **Up / Down** power, **OK** launch. In flight: **OK** fires a boost. At the end: **OK** = next level, or try again |
| Setup (Thermal, Sonde Hunter), Detector (Richter), Tube & alarm (Becquerel) | **Up / Down** (or **OK**): field. **Left / Right**: value |
| Vario and Graph (Thermal), Drum, Detector and Level (Richter), Counter (Becquerel) | Without a sensor (for Becquerel: before the first pulse), **OK** opens the Wiring screen |
| Wiring (Thermal, Richter) | **OK**: look for the sensor again now |
| Flight log | **OK**: start / stop recording |
| Drum | **Left / Right** or **OK**: axis X, Y, Z or all three. **Up / Down**: fixed scale (**Down** to the end: automatic scale) |
| Events | **Up / Down**: event |
| History (Becquerel) | **OK**: last minute / last two hours |
| Satellites (Uplink) | **Up / Down**: satellite. **OK**: Live |
| Live: Doppler & antenna | **Left / Right**: satellite. **OK**: exact frequencies / 5 kHz channels |
| Passes (Uplink) | **Up / Down**: pass. **Left / Right**: satellite |
| Receiver (Sonde Hunter) | **Left / Right**: 10 kHz (hold: faster). **Up / Down**: 1 MHz. **OK**: scan 400 to 406 MHz, then **OK** again tunes to the strongest signal |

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
traffic and currents. Marlin is a help, not a navigation instrument: it replaces neither
official tide tables nor nautical charts.

### Ports

Marlin predicts the tides of 82 ports: the 9 ports of the Belgian coast and the Scheldt, with
a model fitted to the official Belgian tables, and 73 big ports of Western Europe, from
Dunkerque to Trieste and from Newlyn to Cuxhaven. **Tide port** lists them by region, in this
order (names as on the Flipper, without accents):

| Region | Ports | Datum |
| --- | --- | --- |
| Belgium | Nieuwpoort, Oostende, Blankenberge, Zeebrugge | LAT (or TAW) |
| Scheldt | Vlissingen, Prosperpolder, Antwerpen, Terneuzen, Hansweert | LAT (or TAW) |
| Hauts-de-France | Dunkerque, Calais, Boulogne | CD |
| Normandy | Dieppe, Le Havre, Ouistreham, Cherbourg | CD |
| Brittany | Saint-Malo, Roscoff, Brest, Concarneau, Port-Tudy, Le Crouesty | CD |
| Bay of Biscay | Saint-Nazaire, Les Sables, La Rochelle, Arcachon, Boucau-Bayonne, Socoa | CD |
| North Spain | Bilbao, Santander, Gijon, A Coruna, Vigo | LAT |
| Portugal | Leixoes, Cascais, Lagos | LAT |
| Gulf of Cadiz | Huelva, Cadiz, Tarifa, Algeciras, Ceuta | LAT |
| Spain (Med) | Malaga, Almeria, Cartagena, Alicante, Valencia, Barcelona, Palma | LAT |
| France (Med) | Port-Vendres, Sete, Marseille, Toulon, Nice, Ajaccio | CD |
| Italy | Genova, Livorno, Civitavecchia, Napoli, Palermo, Cagliari, Venezia, Trieste | LAT |
| UK South | Dover, Newhaven, Portsmouth, Weymouth, Plymouth, Newlyn, St Helier | CD (St Helier: LAT) |
| UK East | Sheerness, Harwich, Lowestoft, Immingham, North Shields | CD (North Shields: LAT) |
| UK West | Avonmouth, Milford Haven, Holyhead, Liverpool | CD |
| North Sea | Hoek v Holland, IJmuiden, Den Helder, Cuxhaven | LAT |
| My tables | Your own tables, see [Your own tide tables](#your-own-tide-tables) | Named in the file |

Tide times are the port's local time, summer time included, as in its official tables: UK
time for the UK and Portugal, Central European time everywhere else. The Moon and Sun screens
still use the Home zone. The datums are explained under [Screens](#screens).

| Ports | What is computed | Accuracy |
| --- | --- | --- |
| Nieuwpoort, Oostende, Zeebrugge | Times and heights, full curve (49 harmonic constituents) | ≈ 4 min and 4-5 cm standard deviation against the official tables; worst case 18 min and 13 cm (January and June 2025) |
| Blankenberge | Same, interpolated between Oostende and Zeebrugge | not compared |
| Vlissingen, Prosperpolder, Antwerpen | Times and heights derived from Zeebrugge (secondary ports), half-sine curve | ≈ 5-7 min and 5 cm standard deviation; worst case 28 min and 13 cm (January 2025, the month used for fitting) |
| Terneuzen, Hansweert | **High water time only**, from the official mean difference with Antwerpen | approximate: the real difference varies by a few tens of minutes |
| Channel, Atlantic and North Sea: from Hauts-de-France to the Gulf of Cadiz, the three UK regions, North Sea | Times and heights, full curve (harmonic prediction, see [Method](#method)) | Against the official predictions of the UK Hydrographic Office for 17 UK ports: median time error 2 to 10 min, height bias within about 11 cm. Against measured high and low waters in France and Spain (September to November 2026, weather surge included): median 4 to 13 min and 5 to 15 cm. Where high water lasts (Le Havre, Ouistreham, Portsmouth, Weymouth), its time is less sharp: up to 30 to 60 min |
| Mediterranean: Spain (Med), France (Med), Italy | Same | The tide is only 10 to 40 cm, and wind and air pressure often move the sea more: times are only good to about half an hour |
| My tables | The tides of the file, half-sine curve between them | as good as your table |

For the secondary ports, the fit relies on January 2025 only; a three-day check in June at
Antwerpen gives up to 17 minutes and 15 cm of difference. For Terneuzen and Hansweert there is
no height, no curve and no depth calculation: I found no freely usable tidal constants for
inland Zeeland.

**Double high waters.** In the Channel the high water often lasts, or comes twice (the tidal
stand of Le Havre, Portsmouth…). Marlin shows it as one high water, at the higher top: two
high waters less than 4 hours apart, with a dip between them of less than 20% of the range,
are merged. Double low waters follow the same rule. The curve still shows both tops.

Southampton is not in the list: its only usable record is old (1935-1990), and its double
high water came out about an hour off the official times.

### Screens

- **Tide table**: the day's high and low waters, in the port's local time, and the current
  level with the tide's direction. **Left / Right**: port (all the ports, in region order).
  **Up / Down**: day. **OK**: today.
- **Tide port**: picks the port, region by region. The list of regions gives the number of
  ports of each. **Up / Down**: move. **Right** or **OK**: open a region. **Left**: back to
  the regions. **OK** on a port: pick it and open its Tide table. A dot marks the port in use
  and its region.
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

In the tide screens, **long OK** switches the reference level of the heights:

- Belgium and the Scheldt: **LAT** (nautical chart datum, the default; renamed ALAT in 2026)
  or **TAW** (as in the public tide tables).
- The other ports: their chart datum (the default) or **MSL** (mean sea level). **CD** is the
  chart datum of the official tables (zero hydrographique in France, Admiralty chart datum in
  the UK), for the French and British ports that have recent observations. **LAT** is the
  lowest astronomical tide computed by Marlin over 2020-2038; it stands in for the chart
  datum in Spain, Portugal, Italy, the Netherlands, Germany, at St Helier and North Shields.
  It is close to the chart datum, but check the datum of your chart.
- Your tables: the heights of the file, above the datum it names.

The depth calculation always works relative to chart datum (for your tables, the file's
datum).

### Your own tide tables

Marlin can also show tide tables that you copy to the SD card: the official tables of a port
it does not know, or of a port whose official figures you want to follow exactly. Each CSV
file in `apps_data/flipverse/tides/` becomes a port of the region **My tables** (up to 12
files, read when Marlin starts, sorted by name). The SD card pack puts a `README.txt` there
that explains the format. A table looks like this:

```text
# name: Saint-Malo
# zone: BRU
# times: local
# datum: ZH
2027-01-05,03:12,HW,10.85
2027-01-05,09:40,LW,2.10
```

- The header lines are optional. `name`: the name shown (15 characters at most; default: the
  file name). `zone`: the port's time zone: `BRU` (Central European time), `LON` (UK time),
  `UTC`, another Flipverse city code, or a name such as `Europe/Paris` (default: the Home
  zone). `times`: `local` (default) or `UTC`. `datum`: the name of the datum shown with the
  heights, 5 characters at most (default: `CD`).
- Then one tide per line: date, time, `HW` or `LW`, height in meters (optional). Also
  accepted: semicolons (then decimal commas, `10,85`), tabs or spaces between the fields;
  dates written `05/01/2027`; `High`/`Low`, `PM`/`BM`, `Pleamar`/`Bajamar`, `HW`/`NW`.
  Without a type, the higher tides are the high waters. A table with times only works too,
  without heights.
- The Tide table shows "From your table"; a day missing from the file shows "No tide this
  day in your table". The curve is drawn in half-sines between the tides of the file.
- Marlin keeps the chosen port by its number in `marine.bin`: adding or removing table files
  can shift it to another port.

In the [emulator](#emulator), the SD card already holds `Example.csv`, a Saint-Malo
prediction by Marlin (December 2026 to January 2028) named "Example", to show **My tables**.

**On a computer**, `tools/tides.py` makes these files. It needs only the Python standard
library; zone names such as `Europe/Paris` need Python 3.9 or later, and on Windows
`pip install tzdata`.

```sh
python3 tools/tides.py convert table.xlsx -o Saint-Malo.csv --tz Europe/Paris
python3 tools/tides.py export Brest --from 2027-01-01 --days 365 -o brest-2027.xlsx
python3 tools/tides.py ports
```

- `convert` turns official tables saved as CSV or Excel `.xlsx` into the Flipper's CSV: one
  tide per row or one day per row, column titles such as PM/BM or High/Low, decimal commas,
  day-first dates, month names in several languages. Options: `--name`, `--zone` (the port's
  zone on the Flipper, `BRU` by default), `--tz` (the zone of the times in the table: `local`,
  `UTC`, `+01:00` or a name such as `Europe/Paris`), `--datum`, `--feet`, `--sheet`.
- `export` writes Marlin's predictions for one of its European ports, as CSV (the Flipper's
  format) or XLSX. Options: `--from YYYY-MM-DD`, `--days`, `--datum CD` or `MSL`, `--utc`,
  `-o file`.
- `ports` lists the European ports.

Copy the CSV to `apps_data/flipverse/tides/` on the SD card and restart Marlin.

### Method

Nieuwpoort, Oostende, Zeebrugge: harmonic prediction with 49 constituents, using the
constants published for these tide gauges ("Harmonic tidal predictions", Infrastructuur in
het Leefmilieu 1/99, analyses 1978-1996), then fitted to the official tables of January and
June 2025: adjusted mean level, annual constituent halved, two small constituents flipped,
one very uncertain constituent dropped. Vlissingen, Prosperpolder, Antwerpen: for high and
low water, time and height offsets computed from the Zeebrugge tide (linear relations
fitted on the 2025 Getijtafels). Terneuzen and Hansweert: mean high water differences
published in the Getijtafels of the Vlaamse Hydrografie.

The European ports use a generic harmonic prediction (Doodson numbers and nodal
corrections), the same in the C code and in `tools/tide_model.py`:

- **Constants**: TICON-3 (Hart-Davis, Dettmering, Seitz 2022, DGFI-TUM, CC BY 4.0,
  doi:10.1594/PANGAEA.951610), 39 constituents analysed from the GESLA-3 tide gauge records
  (M1 is left out). Each port takes the TICON-3 gauge within 2.5 km that best matches recent
  observations (without them, the longest coastal record). Two conventions of TICON-3 were
  checked against NOAA's published constants at the same US gauges (SA counted from the solar
  perigee, S1 = T); the astronomical arguments agree with pyTMD within 0.1°.
- **Shallow-water constituents**: ten constituents missing from TICON-3 (MO3, 2SM2, MSN2,
  3MS4, 2MN6, 2MS6, MSN6, 2SM6, 3MS8, 2MS8), which shape the double high waters of the
  Channel, are fitted on three months of observations (1 September to 30 November 2026) of
  the IOC Sea Level Station Monitoring Facility (VLIZ / UNESCO-IOC, doi:10.14284/482), once
  the weather surge is removed. They are kept only where they improve the prediction of
  November when fitted on September and October: 22 ports, mostly in the Channel and the UK.
- **Chart datum**: the IOC observations of the French and British gauges are heights above
  the chart datum of the official tables. The mean level above it is the median of
  observation minus prediction over September to November 2026, less 0.09 m: the autumn
  excess measured on 13 UK ports against the Admiralty values. After that correction the
  datum agrees with the official one within about 5 cm. Elsewhere, the datum is the lowest
  astronomical tide (LAT): the lowest level predicted over 2020-2038, a full nodal cycle.

The UK Hydrographic Office's EasyTide predictions were only used to check the results, not
as data. The constants of `src/tide_ports.inc` and `data/tide_ports.json` are adapted from
TICON-3 under the CC BY 4.0 license (rounded, with the shallow-water constituents, mean level
and datum added); `tools/gen_tides.py` makes them (see [Code layout](#code-layout)).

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

## Squawk

`squawk.fap`: aviation. The pilot's flight computer, the electronic cousin of the E6B, with a
quick reference for the radio and the tower. Everything is computed on the Flipper. Every
screen explains itself on the Flipper: hold **OK** on its menu entry, or open **Guide**.
Units are those of the charts: feet, knots, nautical miles, hectopascals, degrees Celsius.
The values stay on the SD card (`squawk.bin`).

**A training and planning aid**, not a certified instrument: check the results with the
flight manual and the official documents before you fly.

### Flight computer

**Up / Down**: field. **Left / Right**: value (hold to go faster).

- **Wind triangle**: from the track drawn on the chart, the true airspeed, the wind (where it
  comes from, and its speed), the length of the leg and the magnetic variation: the heading
  to fly, true and magnetic, the wind correction angle, the ground speed and the time for the
  leg. **OK** draws the triangle: the air vector plus the wind gives the ground vector.
- **Crosswind**: the headwind (or tailwind) and the crosswind on a runway, from its number and
  the wind given by the tower or the ATIS, also in the gusts or for the other end of the
  runway. Compare it with the maximum demonstrated crosswind of your aircraft.
- **Airspeed & density alt**: from the altitude, the QNH, the outside air temperature and the
  indicated airspeed: the pressure altitude, the difference with the standard atmosphere,
  the density altitude (what the wings and the engine feel: a hot day on a high field adds
  thousands of feet), the true airspeed (compressible formula) and the Mach number.
  Instrument and position errors are left out.
- **Fuel**: endurance, flying time and distance before the final reserve (45 min is common
  for VFR), the reserve quantity and the fuel used per 100 NM, in litres or US gallons.
- **Standard atmosphere**: the ICAO standard atmosphere from sea level to FL650, in 500 ft
  steps: temperature, pressure in hPa and inches of mercury, density and its ratio to sea
  level, speed of sound.

Checked by `emulator/tests/squawk_test.py`: the atmosphere against the ICAO table (Doc 7488),
the other formulas against an independent version written from the textbooks.

### Reference

- **ICAO alphabet**: the radiotelephony alphabet and digits (TREE, FIFE, NINER), with the
  stressed syllables and the Morse code. **OK** plays the Morse code on the buzzer and the
  green LED, at 12 words per minute.
- **Transponder codes**: a transponder to set (octal: 4096 codes) with its **IDENT** button,
  and what the special codes mean: 7500 hijack, 7600 radio failure, 7700 emergency, 7000 VFR
  in Europe, 1200 in North America.
- **Light signals**: the light signals of the tower, used when the radio fails, shown by the
  LED, steady or flashing, with how to answer them.

## Mendeleev

`mendeleev.fap`: chemistry. The periodic table, a molar mass calculator, the physical
constants and a unit converter. Every screen explains itself on the Flipper: hold **OK** on
its menu entry, or open **Guide**. The choices stay on the SD card (`mendeleev.bin`).

- **Periodic table**: the 118 elements on one screen, one cell each, the lanthanides and
  actinides on the two bottom rows. Each family has its pattern (solid: alkali metal,
  stripes: alkaline earth metal, dots: metalloid, frame: nonmetal, frame with a dot: noble
  gas…; the guide lists them all). **OK** opens the element's sheet: atomic number, symbol,
  molar mass (or the mass number of the most stable isotope), family, group and period,
  state at 20 °C, Pauling electronegativity, melting and boiling points, density, year of
  discovery and electron configuration.
- **Molar mass**: a formula of up to 6 parts (for Ca(OH)2, enter Ca, O2, H2), or one of
  17 ready-made formulas (water, glucose, caffeine, aspirin…): its molar mass, its
  composition by mass, and how many moles are in a given mass.
- **Constants**: 25 physical constants, CODATA 2022 values. Since 2019 the SI fixes c, h, e,
  k and NA exactly: the constants made from them are exact too.
- **Unit converter**: a value in every other unit of its quantity (length, mass,
  temperature, pressure, energy, speed, volume, power), with a power of ten for big and small
  numbers.

Atomic weights from IUPAC, the other data from the `mendeleev` Python package, written to
`src/elements.inc` by `tools/gen_elements.py`. Checked by `emulator/tests/mendeleev_test.py`:
the layout of the table, well-known elements, and the molar masses of common compounds.

## Liftoff

`liftoff.fap`: model rocketry. A field kit: motor data, a flight simulator, parachute sizing,
the safety distances and a countdown. Every screen explains itself on the Flipper: hold
**OK** on its menu entry, or open **Guide**. The values stay on the SD card (`liftoff.bin`).

**Liftoff never fires anything.** Use a launch controller with a safety key, and follow the
safety code of your national association and your local rules.

- **Motors**: 13 common certified motors (Estes A3, A8, B4, B6, C6, C11, D12, E9, E12, F15;
  AeroTech F39, G40, G80) with their thrust curve: total impulse and class, average and peak
  thrust, burn time, diameter, loaded mass and the ejection delays sold. A code like C6-5
  reads: class C (5 to 10 Ns), 6 N of average thrust, ejection 5 s after burnout.
- **Apogee & delay**: simulates the flight up to the highest point, for a motor, the mass of
  the rocket without its motor, its diameter, its drag coefficient and the length of the
  launch rod. Gives the apogee in metres and feet, the ejection delay to use (the one closest
  to the time from burnout to apogee), the top speed, the speed off the rod (under about
  14 m/s the rocket may weathercock or tumble) and the thrust to weight ratio. **OK** shows
  the altitude curve. The flight is vertical, without wind, in the standard atmosphere: real
  flights reach a bit less.
- **Parachute**: the diameter of a round parachute for a descent speed (3.5 to 5 m/s for a
  model rocket), the time from apogee and the drift in a 4 m/s wind.
- **Range safety**: the minimum launch site size and the spectator distance for a motor class,
  from the NAR Model Rocket Safety Code. National and local rules come first.
- **Countdown**: beeps and the red LED, then LIFTOFF in green. It does not fire the motor:
  press the button of your launch controller at zero.

The motor data comes from the certifications published by thrustcurve.org, written to
`src/motors.inc` by `tools/gen_motors.py`. Checked by `emulator/tests/liftoff_test.py`: each
thrust curve delivers the certified total impulse, and the apogees match an independent
Runge-Kutta integration.

## Touchdown

`touchdown.fap`: a landing game. In the cockpit of a light aircraft on final approach, with
the runway in perspective and a horizon that banks: land as softly, as straight and as close
to the aiming point as you can.

- **Down**: pull, the nose rises. **Up**: push, the nose drops. **Left / Right**: bank, the
  aircraft turns.
- Below 30 ft the power goes to idle and **Left / Right** become the rudder: yaw the nose onto
  the runway axis just before touching down.
- **OK**: go around (start again).

The **PAPI**, four lights at the top of the screen, shows the glide slope: two white and two
red on the 3° slope, more white too high, more red too low. The LED repeats it: green on the
slope, red when too low.

| Level | Conditions |
| --- | --- |
| **Calm day** | No wind: learn the picture, about 65 kt, flare at 30 ft by pulling gently |
| **Crosswind** | A steady 12 kt crosswind: fly with a crab angle, then kick the rudder in the flare |
| **Gusty** | A 10 kt crosswind with gusts and turbulence |
| **Short field** | A 550 m runway: touch down early in the first third, and slowly |

The score, out of 1000, counts the sink rate at touchdown, landing in the touchdown zone (150
to 450 m), the distance from the centreline and the alignment of the nose. The best scores
stay on the SD card (`touchdown.bin`).

## Slingshot

`slingshot.fap`: a puzzle game of gravity assists. Launch a probe from the square pad and
reach the target circle, bending its path around the planets, with as little fuel as
possible.

- **Level grid**: 12 levels, from *First light* to *Deep space*. A level opens when the
  previous one is won.
- **Aiming**: **Left / Right** turn the launcher (hold: faster), **Up / Down** set the power,
  **OK** launches. The dotted line shows the start of the path.
- **In flight**: **OK** fires a boost along the path, when the level gives you one (3 fuel).
  Flights end after 15 seconds.

Each planet pulls the probe with the inverse square law. A planet on an orbit moves while you
aim: fly behind it as it passes and it throws the probe forward, as Voyager did at Jupiter.
The fuel is the launch power plus the boosts: three stars at par plus 2 or less. The par is
the least power that wins, found by `emulator/tests/slingshot_test.py`, which tries every
shot and checks that every level can be won without boosts. The stars stay on the SD card
(`slingshot.bin`).

## Thermal

`thermal.fap`: a variometer for paragliding, hang gliding or gliders, with a BMP280 pressure
sensor (about 3 euros) on the GPIO header. Four wires, no soldering on most breakout boards:
3V3 (pin 9), GND (pin 18), SDA (pin 15), SCL (pin 16); details in [Hardware](#hardware).
Every screen explains itself on the Flipper: hold **OK** on its menu entry, or open
**Guide**.

The sensor measures the air pressure 23 times a second. Pressure drops by about 12 Pa per
metre of climb; a Kalman filter turns the noisy altitude into a smooth vertical speed.
Rising air: beeps, higher and faster as it climbs. Fast sink: a low tone. The measurement and
the flight log run on every screen; the sound plays on Vario and Graph only, and the global
**Sound** setting mutes it.

- **Vario**: the vertical speed in big digits, with a bar from −5 to +5 m/s; the altitude, the
  average climb of the last 20 seconds (the strength of the thermal), the highest altitude,
  the temperature of the sensor, the best and worst vertical speeds.
- **Graph**: the last two minutes, one point per second: the altitude on top, the vertical
  speed as bars below. Circling in a thermal shows as a staircase going up.
- **Flight log**: **OK** starts or stops the recording, one CSV line per second (time,
  altitude, vertical speed, pressure, temperature) in
  `SD Card/apps_data/flipverse/thermal_YYYYMMDD_HHMM.csv`, which opens in any spreadsheet.
  The recording goes on in the other screens and stops when you quit the app.
- **Setup**: the QNH of the day (from the airfield, the METAR or a weather app), or the
  altitude of the take-off, and Thermal finds the QNH; the climb beeps threshold (0.2 m/s) and
  the sink tone threshold (−2 m/s); metres or feet. Saved in `thermal.bin`.
- **Wiring**: the connections, and what the Flipper finds on the bus.

**A toy-grade instrument**: keep your certified vario and altimeter. Shield the sensor from
the wind and the sun, in a small box with a hole. Checked by `emulator/tests/thermal_test.py`:
the BMP280 compensation on the datasheet's example and through the emulator's sensor model
from 300 to 1100 hPa, the standard atmosphere and its QNH inverse, the lag and noise of the
Kalman filter.

## Richter

`richter.fap`: a seismograph. An MPU6050 accelerometer (about 3 euros) on the GPIO header
feels the ground move, 100 times a second, read through its FIFO so that no sample is lost.
The same four wires as Thermal: 3V3 (pin 9), GND (pin 18), SDA (pin 15), SCL (pin 16);
details in [Hardware](#hardware). Every screen explains itself on the Flipper: hold **OK** on
its menu entry, or open **Guide**.

Screw or glue the sensor to the floor or a wall, away from footsteps and machines. Leave the
Flipper on and still: the detector learns the background noise first, and keeps watching on
every screen.

- **Drum**: the trace scrolling as on the drum of a seismograph, 12.8 seconds wide, a tick per
  second, gravity taken out. **Left / Right** or **OK**: axis X, Y, Z or all three. **Up /
  Down**: fixed scale (**Down** to the end: automatic scale). The header gives the full scale
  in mg (thousandths of g).
- **Detector**: the STA/LTA detector of seismic stations: the average energy of the last
  second (STA) over that of the last 30 seconds (LTA). It triggers above the threshold (4 is
  a good start; lower catches more footsteps), and the event ends when the ratio falls under
  1.5. **Alarm**: beep, red LED and vibration.
- **Events**: the last 8 events, newest first: the intensity in Roman numerals, the date, the
  peak horizontal acceleration in mg and cm/s², the duration and the main frequency. Each one
  is added to `richter.csv` on the SD card (start time, seconds, mg, Hz, intensity).
- **Level**: a bubble level from the gravity the sensor measures, tilt around X and Y in
  degrees, to set the sensor flat before a long recording.
- **Wiring**: the connections, and what the Flipper finds on the bus.

**Why not the Richter magnitude?** The magnitude needs the distance to the earthquake and
calibrated instruments at several stations. One sensor measures what the ground does where you
are: the peak ground acceleration (PGA), turned into an intensity on the Mercalli scale (I to
X) with the relation of Wald et al. (1999). III is felt indoors, V by nearly everyone, VII
and more damages buildings. Footsteps and doors shake the floor too. Checked by
`emulator/tests/richter_test.py`: the intensity bands of the USGS ShakeMap scale, a detector
that stays quiet on ten minutes of noise and triggers within a second on a synthetic
earthquake.

## Becquerel

`becquerel.fap`: a Geiger counter. A Geiger-Müller tube module (about 25 euros, such as the
RadiationD board with a J305 or M4011 tube) on the GPIO header: the Flipper powers it from its
5 V output, counts its pulses on pin A7 with an interrupt, clicks, and turns them into a dose
rate. Three wires: 5V (pin 1), GND (pin 8), and the pulse output to A7 (pin 2), **through a
divider if the module's output is at 5 V**: the Flipper's pins are rated 3.3 V (see
[Hardware](#hardware)). Every screen explains itself on the Flipper: hold **OK** on its menu
entry, or open **Guide**.

Opening Counter, History or Dose switches the 5 V output on and starts counting; it goes on
on every screen until you quit the app, which switches it off. While it counts, Becquerel also
pauses the detection of expansion modules (Settings > Expansion Modules): A7 shares its
interrupt line with the UART RX (pin 14) that this detection listens on, and two interrupts on
one line crash the Flipper. Your setting comes back when you quit; a module on the UART cannot
be used at the same time.

- **Counter**: the counts per minute over the last minute (`est.` before the first full
  minute), the dose rate in µSv/h and its statistical uncertainty (about 1 / √N: 100 counts
  give ±10 %), on a logarithmic bar. Natural background is about 0.05 to 0.3 µSv/h, depending
  on the rocks and the altitude; above 1 µSv/h is high. A click and a green flash for each
  count; red LED and beeps above the alarm level.
- **History**: bars of the counts, per second over the last minute or per minute over the
  last two hours (**OK** switches). Each minute is written to `geiger.csv` on the SD card
  (date, counts per minute, µSv/h).
- **Dose**: the dose received since the counting started, compared with doses of everyday
  life: a banana (0.1 µSv), a dental X-ray (5 µSv), a flight from Paris to New York (40 µSv),
  a chest CT scan (7 mSv). The yearly dose from natural sources is about 2 to 3 mSv.
- **Tube & alarm**: the sensitivity of the tube, in counts per minute for 1 µSv/h (cesium
  137): J305 123, M4011 151, SBM-20 and STS-5 175, or a custom value from the datasheet; the
  alarm level; the clicks and the LED flash. Saved in `becquerel.bin`.
- **Wiring**: the connections and the signal level.

**A hobby instrument** for natural radioactivity, not a dosimeter: its reading depends on the
type and the energy of the radiation. Never open a source, never eat a sample.

## Uplink

`uplink.fap`: amateur radio satellites. When they pass, where to point the antenna, and which
frequencies to set on the radio, corrected for the Doppler effect. Every screen explains
itself on the Flipper: hold **OK** on its menu entry, or open **Guide**. The place is the
**Home zone**.

The satellites: the ISS (FM voice repeater and APRS), SO-50, AO-91 and PO-101 (FM), RS-44,
AO-07 and FO-29 (linear transponders, SSB and CW). The frequencies come from AMSAT; satellites
age and change, so check amsat.org before a pass.

- **Satellites**: the next pass of each one over the Home zone, the time left before it rises
  (AOS) and its highest elevation; passes above 30° are the easy ones. **OK**: Live.
- **Live: Doppler & antenna**: the azimuth on a compass rose (north on top) and the elevation
  on a bar, to follow the satellite with the antenna. RX: the frequency to listen to now; TX:
  the frequency to transmit on, so that the satellite hears its own. The shift goes from +
  (approaching) to − (leaving), up to 10 kHz on 70 cm. For FM satellites the frequencies are
  rounded to the 5 kHz channels of most radios, and a short beep tells you when to change
  channel (**OK**: exact frequencies). A long beep when the satellite rises.
- **Passes**: the passes of the next three days and the track of each one in the sky (horizon
  on the circle, zenith in the middle, north on top, a dot where it rises).
- **Frequencies**: the uplink, downlink and access tone (CTCSS) of each satellite. LIN: linear
  transponder, inverting, middle of the passband; PKT: APRS packet.

The orbits are computed on the Flipper with SGP4 (`src/sat.c`, as in Space Shuttle), from
elements built into the app and updated each week in the source. For newer ones, copy
`tle_ham.txt` from the [data release](#automatic-updates) (or AMSAT's `nasabare.txt`, renamed)
to `SD Card/apps_data/flipverse/`. Checked against PyEphem by `emulator/tests/uplink_test.py`:
range rate within 5 m/s (the Doppler shift), pass times to the second.

Transmitting needs an amateur radio licence, a dual band radio (VHF and UHF) and a small
handheld antenna such as an Arrow or a home made Yagi. Listening needs no licence.

## Sonde Hunter

`sonde_hunter.fap`: weather balloons. **Experimental.** Twice a day, hundreds of stations
launch a radiosonde that measures the atmosphere up to 30 km and sends its GPS position
every second, between 400 and 406 MHz. Then the balloon bursts and the sonde falls under a
small parachute: hunters go and find it. Sonde Hunter decodes the Vaisala RS41, the most
common sonde in Europe, with the Flipper's own CC1101 radio and antenna: nothing to wire.
Every screen explains itself on the Flipper: hold **OK** on its menu entry, or open **Guide**.

**Tested in the emulator only**, against a simulated RS41 (see [Emulator](#emulator)) and the
frames of `emulator/tests/rs41_test.py`: it needs a real sonde to be confirmed. Tell us how it
does. The small antenna hears a sonde high in the sky from tens of km, a landed one from a few
hundred metres.

- **Receiver**: the frequency, the signal strength and the frames decoded (serial number of
  the sonde, frame number, one per second), with a tick on every good frame. **Left /
  Right**: 10 kHz (hold: faster). **Up / Down**: 1 MHz. **OK**: scan 400 to 406 MHz, the
  strongest signal shows as a peak, and **OK** again tunes to it.
- **Track**: where the sonde is from you: arrow and bearing (north on top: turn so that the
  top of the Flipper points north), distance, altitude, climbing or falling, how fast the
  wind carries it, and the age of the position.
- **Data**: everything the last frame said: frame number, GPS time, latitude, longitude,
  altitude, GPS satellites, speed east, north and up; the frames decoded, the highest
  altitude, and BURST when the sonde starts to fall.
- **Landing**: the wind measured by the sonde on its way up (a bar per 2 km), and where it
  will land: it climbs at its current speed to the burst altitude of Setup, then falls under
  its parachute through the same winds, faster where the air is thin; once it falls, the
  measured descent is used. The prediction gets better as the sonde comes down.
- **Setup**: my position (the Home zone, or a latitude and longitude entered here), the burst
  altitude (usually 25 to 35 km), the fall speed at the ground (5 m/s is typical for an
  RS41), the hunt beeps (a beep every second, higher when the signal is stronger). Saved in
  `sondehunter.bin`.

Opening any screen but Setup starts the receiver; frames are decoded on every screen until
you quit the app. Under the hood: the firmware's 2-FSK 4800 baud preset with a narrower
receive filter, asynchronous capture, and a decoder (`src/rs41.c`) that looks for the header
in both polarities, removes the XOR whitening, checks the CRC of the blocks 0x79, 0x7C and
0x7B, and turns the ECEF position into latitude, longitude and altitude (WGS84).

**Receive only.** Receiving is legal in most countries; Sonde Hunter never transmits. Do not
trespass to recover a sonde, and give it back to the weather service if its label asks so.
Launch times and frequencies: SondeHub (sondehub.org) and radiosondy.info; in Belgium, Uccle
launches at about 11:00 and 23:00 UTC.

## Hardware

Thermal, Richter and Becquerel need a small module on the Flipper's GPIO header. Sonde Hunter
uses the Flipper's own radio; the other apps need nothing.

| App | Module | Price |
| --- | --- | --- |
| **Thermal** | BMP280 or BME280 pressure sensor breakout, 3.3 V | about 3 euros |
| **Richter** | MPU6050 accelerometer breakout (GY-521); MPU6500 and MPU9250 boards work too | about 3 euros |
| **Becquerel** | Geiger-Müller tube module, such as the RadiationD board with a J305 or M4011 tube | about 25 euros |
| **Sonde Hunter** | None: the built-in CC1101 radio and its antenna | |

Wiring, with the pin numbers printed on the Flipper:

| Flipper pin | Thermal (BMP280) | Richter (MPU6050) | Becquerel (Geiger) |
| --- | --- | --- | --- |
| 1 (5V) | | | 5V or VCC |
| 2 (A7) | | | pulse output (OUT, VIN or INT) |
| 8 (GND) | | | GND |
| 9 (3V3) | VCC | VCC | |
| 15 (C1) | SDA | SDA | |
| 16 (C0) | SCL | SCL | |
| 18 (GND) | GND | GND | |

- **I2C addresses**: BMP280 at 0x76 (SDO to GND) or 0x77 (SDO to 3V3); on boards with a CSB
  pin, CSB to 3V3 selects I2C. MPU6050 at 0x68 (AD0 to GND) or 0x69 (AD0 to 3V3). The apps
  try both addresses.
- **3.3 V only**: the Flipper's pins are rated 3.3 V. Power the sensors from pin 9 (3V3), not
  from pin 1, which gives 5 V. Many Geiger modules pull their output up to 5 V: put a divider
  between the output and A7, 10 kΩ from the output to A7 and 20 kΩ from A7 to GND. An open
  collector output can go straight to A7 (the Flipper pulls it up). Becquerel counts the
  falling edges.
- **Interrupts**: the STM32 has one interrupt line per pin number (A7, B7, C7... share line
  7), and the firmware already holds some of them: line 3 (the OK button, so B3 and C3), line 6
  (the Down button, so A6), and line 7 while Expansion Modules listens on the USART (so A7).
  An app that puts an interrupt on a line in use crashes the Flipper (`furi_check failed`). For
  A7, call `expansion_disable()` first and `expansion_enable()` when done, as Becquerel and the
  Hardware Tour example do.
- Thermal and Richter look for their sensor every second and show what they found on their
  Wiring screen, so a sensor can be plugged in with the app open. Becquerel switches the 5 V
  output (OTG) on when it starts counting. On exit, each app switches off what it switched on
  (5 V output, pulse interrupt, radio), turns expansion module detection back on and leaves
  the bus free.
- The [emulator](#emulator) simulates these devices, so the apps can be tried without them.

## Big screen: the Deck

A 3D-printed case with a 3.5" colour screen and an ESP32-S3 plugs into the Flipper's GPIO
port (pins 1, 11, 13 and 14: 5 V, GND and the USART). Every Flipverse app shows its screen on
it three times larger, in phosphor green or other colours, and the case's D-pad, OK and Back
buttons drive the app exactly like the Flipper's own (short, long and repeated presses); the
Flipper's keys keep working. The side MODE button stays in the case: colours, brightness and
pixel style. Switch it on with **Big screen** in the app's main menu:

| Value | Meaning |
| --- | --- |
| OFF | The GPIO port is not used |
| Wait | The Flipper listens; no case has answered yet. Nothing is sent until one does |
| ON | The case shows the app's screen and its buttons drive the app |
| Busy | Another app holds the serial port: close it and switch Big screen off and on |

The choice is remembered with the other settings. While the link is open, the Expansion
Modules service is paused and the 5 V output stays on (shared with Becquerel's Geiger tube:
the last one to stop switches it off). Thermal and Richter sensors (pins 9, 15, 16) and the
Becquerel tube (pin 2) can stay plugged in at the same time.

![The Deck](deck/img/deck_front.png)

Parts, printing, wiring, assembly, firmware and protocol (in French):
[`deck/README.md`](deck/README.md). The [emulator](#emulator) has a simulated Deck on its
USART, with buttons in the Sensors panel.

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
├── data/                   files for the SD card: tle.txt, tle_ham.txt, example terminal.txt,
│                           tides/ (README.txt and Example.csv for Marlin); tide_ports.json
│                           (constants of Marlin's European ports)
├── docs/                   app briefs and screenshots
├── emulator/               emulator: Flipper runtime, simulated hardware, flipemu.py, page,
│                           examples, tests
├── deck/                   big screen case: ESP32 firmware, 3D parts, previews, docs
├── tools/                  update_tle.py (TLE), gen_stars.py (star catalog), gen_moon.py
│                           (Moon series), gen_elements.py (elements), gen_motors.py (rocket
│                           motors), gen_tides.py and tide_model.py (tide constants and
│                           prediction), tides.py (tide tables), version.py (versions)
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
| `main.c` | Flipper glue: screen, timer, sound, LED, vibration, SD card, settings, old folder migration, data files (`hh_append_data_file`, `hh_read_data_lines`, `hh_list_data_dir` to list a data sub-folder), Geiger click (`hh_click`) | all |
| `core.c` | Menu engine and mode dispatch | all |
| `deck.c`, `deck.h` | Big screen: sends each frame to the Deck case, replays its buttons as key presses | all |
| `deck_proto.h` | Big screen serial protocol, shared with the case firmware (`deck/firmware`) | all |
| `help.c` | Help screens: wrapped, scrolling text opened from the menu (hold OK) | all |
| `help_<appid>.c` | Help texts of Space Shuttle, Marlin and the ten apps from Squawk to Sonde Hunter (`help_none.c`: the apps without help yet) | each of these apps |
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
| `tools.c` | Tools: header bar, fields, number formats, E series, `tools.bin` settings; settings of the newer apps in their own file (`prefs_open`, `prefs_touch`, `prefs_background`, `prefs_flush`) | all but Skywave, Afterglow and Chronoflip |
| `bench.c` | Resistor color code, LED resistor, voltage divider, NE555, bases | Ohm Sweet Ohm |
| `radio.c` | Shortwave stations: data, schedules, simulated sounds, receiver, decoder, fact sheets | Skywave |
| `sat.c` | Orbital calculations: TLE, SGP4, reference frames, Sun, pass search | Space Shuttle, Uplink |
| `space.c` | Satellite tracker (map, data, passes, sky, globe) | Space Shuttle |
| `astro.c` | Planets, Mars time, Voyager | Space Shuttle |
| `moon.c` | Precise Moon and Sun, parallax, new and full moons, eclipses with local circumstances | Space Shuttle |
| `moon_terms.inc` | Periodic terms of the Moon and the Sun, fitted to PyEphem by `tools/gen_moon.py` | Space Shuttle |
| `eclipse.c` | Eclipses and Moon tracker screens | Space Shuttle |
| `orbit.c` | Orbit lab: orbit, Hohmann transfer, rocket equation | Space Shuttle |
| `worldmap.c` | Land / sea masks for the map and the globe | Space Shuttle |
| `tle_builtin.inc` | Built-in TLEs, generated by `tools/update_tle.py` | Space Shuttle |
| `docking.c` | Docking game | Space Shuttle |
| `marine.c` | Tides: the Belgian model, the generic harmonic model of the European ports (same as `tools/tide_model.py`), the port picker, the SD card tide tables; depth, course and distance | Marlin |
| `nav.c` | Course to steer, speed/time/distance, lights, anchoring, Beaufort | Marlin |
| `tide_table.inc` | Harmonic tidal constants of the Belgian ports | Marlin |
| `tide_ports.inc` | Tide constants of the 73 European ports, generated by `tools/gen_tides.py` (adapted from TICON-3, `MIT AND CC-BY-4.0`) | Marlin |
| `savers.c` | Retro screensavers (stars, code rain, pipes, maze, floppies) | Afterglow |
| `demo.c` | Demoscene screensavers (logo, life, fire, tunnel, plasma, Lissajous) | Afterglow |
| `ships.c` | Space screensavers (rocket, hyperspace, ship, docking) | Afterglow |
| `app_sextant.c` | Entry point and menu of Sextant | Sextant |
| `sextant.c` | Star finder, noon sight, astro clock, meteor showers | Sextant |
| `celestial.c` | Sky maths with no display: sidereal time, precession, Sun, refraction, dip, Moon (tested against PyEphem) | Sextant |
| `stars.inc` | The 57 navigational stars and Polaris, generated by `tools/gen_stars.py` | Sextant |
| `clocks.c` | Clocks, stopwatch, Pomodoro, calendar | Chronoflip |
| `sky.c` | Moon and sun (phase, sunrise, sunset, golden hour) | Flippywood, Space Shuttle, Marlin, Sextant, Chronoflip |
| `app_squawk.c`, `squawk.c` | Entry point and menus; wind triangle, crosswind, airspeed, fuel, atmosphere, ICAO alphabet, transponder, light signals | Squawk |
| `aero.c` | Aviation formulas with no display: wind triangle, runway components, ICAO standard atmosphere, pressure and density altitude, true airspeed (tested) | Squawk, Liftoff |
| `app_mendeleev.c`, `mendeleev.c` | Entry point and menu; periodic table and element sheet, molar mass, constants, unit converter | Mendeleev |
| `elements.c` | Periodic table with no display: layout, element data, molar mass of a formula (tested) | Mendeleev |
| `elements.inc` | The 118 elements, generated by `tools/gen_elements.py` | Mendeleev |
| `app_liftoff.c`, `liftoff.c` | Entry point and menu; motors, apogee, parachute, range safety, countdown | Liftoff |
| `rocket.c` | Rocket flight with no display: thrust curves, vertical flight to apogee, NAR classes and safety distances (tested) | Liftoff |
| `motors.inc` | 13 certified motors and their thrust curves, generated by `tools/gen_motors.py` | Liftoff |
| `app_touchdown.c`, `touchdown.c` | Entry point and menu; the landing game | Touchdown |
| `app_slingshot.c`, `slingshot.c` | Entry point and menu; level grid, aiming, flight, stars | Slingshot |
| `sling.c` | Game physics with no display: levels, fixed and orbiting planets, probe integration (each level solved by the tests) | Slingshot |
| `hw.c` | GPIO header: external I2C bus (taken and released at each call), 5 V output (OTG) and Expansion pause, counted so the big screen and Becquerel can share them | all |
| `app_thermal.c`, `thermal.c` | Entry point and menu; vario, graph, flight log, setup, wiring | Thermal |
| `bmp280.c` | BMP280 / BME280 driver (I2C) | Thermal |
| `vario.c` | Altitude from the pressure and the QNH, Kalman filter of the vertical speed | Thermal |
| `app_richter.c`, `richter.c` | Entry point and menu; drum, detector, events, level, wiring | Richter |
| `mpu6050.c` | MPU6050 driver (I2C, FIFO at 100 Hz) | Richter |
| `seismo.c` | Seismograph with no display: gravity and motion, STA/LTA detector, peak acceleration, Mercalli intensity (tested) | Richter |
| `app_becquerel.c`, `becquerel.c` | Entry point and menu; counter, history, dose, tube, wiring; pulses on A7 counted by an interrupt | Becquerel |
| `app_uplink.c`, `uplink.c` | Entry point and menu; satellites, live pointing and Doppler, passes, frequencies | Uplink |
| `tle_ham.inc` | Built-in TLEs of the ham satellites, generated by `tools/update_tle.py` | Uplink |
| `app_sonde_hunter.c`, `sonde.c` | Entry point and menu; receiver and band scan, track, data, landing, setup; Sub-GHz asynchronous reception | Sonde Hunter |
| `rs41.c` | RS41 decoder with no display: header search, XOR whitening, CRC blocks, ECEF to WGS84 (tested) | Sonde Hunter |

Each screen is a **module** (`enter`, `tick`, `draw`, `input`) declared in `app.h` and
plugged into its app's `app_*.c`. The timer calls `tick` 20 times per second
(`HH_TICK_MS` = 50 ms). Each `app_*.c` also has three hooks: `app_init` (once at launch,
after the shared settings are read), `app_background` (every tick, whatever the screen: the
sensors and the logs of Thermal, Richter and Becquerel, the decoder of Sonde Hunter) and
`app_exit` (on exit: switches the hardware off and saves the settings still pending).

A few recipes:

- **Add a machine to the boot simulator**: a `BootStep` table in `src/boot.c` and a menu
  line in `src/app_flippywood.c`.
- **Add an app to the ecosystem**: a `src/app_<appid>.c` (menus, modules and the three
  hooks), its help texts in `src/help_<appid>.c` (or `src/help_none.c`), an icon
  `icons/icon_<appid>.png` and an `App(...)` block in `application.fam` with
  `fap_category="Flipverse"`. Its settings go in their own file with `prefs_open`
  (`src/tools.c`). The emulator, the tests and the releases pick it up automatically.
- **Give a new app the big screen**: `src/deck.c` and `src/hw.c` in its `sources` in
  `application.fam` (`main.c` does not link without them) and `{"Big screen", ActDeck, 0}` in
  its main menu. The case's buttons take the same path as the Flipper's keys, so every screen
  of the app answers them with nothing more to write. For default colours of its own on the
  case, add its menu title to `APP_DEFAULTS` in `deck/firmware/src/main.cpp`.
- **Add a city**: a line in the `zones` table of `src/zones.c` (with its coordinates) and
  `ZONE_COUNT` in `src/app.h`.
- **Update a radio schedule**: the `sched_…` tables at the top of `src/radio.c`.
- **Track other satellites**: the `SATELLITES` list in `tools/update_tle.py` (Space Shuttle);
  for Uplink, the `HAM` list there and the frequency table at the top of `src/uplink.c`, in
  the same order.
- **Change the motors of Liftoff** or **the element data of Mendeleev**: the `MOTORS` list of
  `tools/gen_motors.py` (reads thrustcurve.org), or `tools/gen_elements.py` (needs
  `pip install mendeleev`), then run it.
- **Change the star catalog**: the `STARS` list in `tools/gen_stars.py`, then run it
  (needs PyEphem).
- **Change Marlin's European ports**: the `PORTS` list in `tools/gen_tides.py` (region,
  name, position of the tide gauge, IOC station code), then run it (needs
  `pip install numpy`). It downloads TICON-3 from PANGAEA and the IOC observations into
  `.cache/tides`, which git ignores, and writes `src/tide_ports.inc` and
  `data/tide_ports.json`. `tools/tide_model.py` is the shared Python prediction, with the
  same formulas as the C code.

Firmware functions marked `-` in `api_symbols.csv` (such as `atof` or `abs`) are not
available to apps: using them gives a "Missing Imports" error on launch, even if the build
succeeds.

### Building

With [ufbt](https://pypi.org/project/ufbt/), for the Momentum firmware:

```sh
pip install ufbt
ufbt update --index-url=https://up.momentum-fw.dev/firmware/directory.json
ufbt                                  # the eighteen .fap files land in dist/
ufbt launch APPID=space_shuttle       # build, upload and start one app (Flipper over USB)
```

For the official firmware, just run `ufbt update` instead of the second line; for Unleashed,
`ufbt update --index-url=https://up.unleashedflip.com/directory.json`.

Without installing anything: the `build.yml` workflow builds the `.fap` files for the three
firmwares on every push. Download them from the repository's **Actions** tab, *Artifacts* section.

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

Three example apps in `emulator/examples/` (Hello Flipper, Widgets Tour, Hardware Tour) are
templates to start from; CI builds them with ufbt too.

**Hardware**: the GPIO header and the radio are simulated, register by register: a BMP280
pressure sensor that follows a glider flying thermals, an MPU6050 accelerometer with an
earthquake now and then, a Geiger tube on A7 (with the 5 V output on) and an RS41 radiosonde in
flight. When an app touches them, a **Sensors** panel appears in the page, with sliders,
switches and live readings; the native runner takes `sim:KEY=VALUE` steps (`sim:cpm=500`,
`sim:unplug=1`). Hardware Tour shows the API: I2C scanner, 5 V switch, pulse counter with an
interrupt.

**Tests**: `python3 emulator/build.py --test` compiles every source like ufbt (32 bits,
`-Werror`), runs every `emulator/tests/*_test.py` (the maths of the apps against references:
PyEphem for Sextant, Space Shuttle and Uplink with `pip install ephem`, the ICAO table for
Squawk, published molar masses, certified motor impulses, every Slingshot level solved, the
BMP280 datasheet, the ShakeMap scale, RS41 frames, Marlin's tides against
`tools/tide_model.py`), runs each app natively with AddressSanitizer and UBSan under random
key presses, unplugging the simulated hardware halfway, and checks that WebAssembly and
native draw identical frames. `python3 emulator/screens.py` then regenerates the screenshots
in `docs/screens/`.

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

Pushing the tag is optional: when `main` receives a `VERSION` that has no release yet,
`release.yml` publishes it all the same and creates the `vX.Y.Z` tag on that commit of
`main`. Merging `dev` into `main` after `tools/version.py release` is then enough.

### Automatic updates

The Flipper has no internet access: automation happens on GitHub, and the files still have
to be copied to the SD card.

| Workflow | When | What it does |
| --- | --- | --- |
| `build.yml` | Every push and pull request | Checks the version, builds the `.fap` files for each firmware, tests the apps in the emulator, publishes the emulator as an artifact |
| `release.yml` | `vX.Y.Z` tag, or a push to `main` whose `VERSION` has no release yet (it then creates the tag) | Publishes the release: one SD card pack and one set of `.fap` files per firmware, `tle.txt`, emulator, CHANGELOG notes |
| `deck.yml` | Pushes and pull requests that touch `deck/` or `src/deck_proto.h` | Builds the Deck firmware (3.5" and 2.8" screens) and exports its 3D parts as artifacts |
| `update-data.yml` | Every Monday, or **Actions** > *Weekly data update* > *Run workflow* | Downloads fresh TLEs (`tools/update_tle.py`): from CelesTrak for Space Shuttle, saved to `data/tle.txt` and `src/tle_builtin.inc`; from AMSAT's `nasabare.txt` (CelesTrak's amateur group as a fallback) for Uplink, saved to `data/tle_ham.txt` and `src/tle_ham.inc`. Then rebuilds for each firmware and refreshes the `data` release |

Stable links to the week's data, worth bookmarking on your phone:
[`…/releases/download/data/tle.txt`](https://github.com/dafreshtouch/flipverse/releases/download/data/tle.txt),
[`…/releases/download/data/tle_ham.txt`](https://github.com/dafreshtouch/flipverse/releases/download/data/tle_ham.txt) and
[`…/releases/download/data/space_shuttle-momentum.fap`](https://github.com/dafreshtouch/flipverse/releases/download/data/space_shuttle-momentum.fap)
(`-official` and `-unleashed` for the other firmwares, `uplink-<firmware>.fap` likewise). `tle.txt` and `tle_ham.txt` go to `SD Card/apps_data/flipverse/`, the
`.fap` files to `SD Card/apps/Flipverse/`.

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
notice. Each source file carries its license identifier (`SPDX-License-Identifier: MIT`;
`MIT AND CC-BY-4.0` for `src/tide_ports.inc`, whose tide constants are adapted from TICON-3).

- **Author**: dafreshtouch, rights holder.
- **Written with Claude** (Anthropic), under the author's direction: code, tools and
  documentation. Details in [AUTHORS.md](AUTHORS.md) (in French).
- **Work by other authors**: u8g2 (BSD 2-clause) and the Flipper's five fonts in the
  emulator, the land / sea mask from global-land-mask (MIT), and the sources of the
  calculations and data (SGP4, tides, planets, radio schedules, star catalog, meteor
  showers). The tide constants of Marlin's European ports come from TICON-3 (Hart-Davis,
  Dettmering, Seitz 2022, DGFI-TUM, CC BY 4.0, doi:10.1594/PANGAEA.951610), with
  observations of the IOC Sea Level Station Monitoring Facility (VLIZ / UNESCO-IOC,
  doi:10.14284/482). Licenses and notices in
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) (in French).
- **Contributing**: [CONTRIBUTING.md](CONTRIBUTING.md) (in French).

Flipper Zero is a trademark of Flipper Devices Inc. Flipverse is an independent project,
not affiliated with Flipper Devices.
