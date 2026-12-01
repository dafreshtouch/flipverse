# Flipverse emulator

*[Version française](README.fr.md)*

Runs Flipper Zero apps away from the Flipper, from their own C code: the Flipverse apps of
this repository, and **your app too**. The code is compiled against a runtime that does what
the firmware does (threads, timers, the GUI and its modules, notifications, the SD card), so
an app runs unchanged, with its real `main` loop:

- **in a browser**, compiled to WebAssembly, on a page with the screen, the keys, the LED,
  the sound, the SD card, the clock and the app's logs, and the simulated sensors when the
  app uses the GPIO header or the Sub-GHz radio;
- **natively**, with AddressSanitizer and UBSan, driven by a key script that saves
  screenshots: for tests and CI.

The screen is drawn with u8g2 and the firmware's five fonts, pixel for pixel.

## Your app in the emulator

You need `clang` and `lld` with the wasm32 target, a WASI sysroot, Binaryen, Python 3, and
`gcc` for native runs. On Debian or Ubuntu:

```sh
sudo apt install clang lld wasi-libc binaryen gcc "libclang-rt-$(clang -dumpversion | cut -d. -f1)-dev-wasm32"
git clone https://github.com/dafreshtouch/flipverse
```

Then point `flipemu.py` at your app's folder, the one with `application.fam` (as for
`ufbt`). Nothing to change in the app.

```sh
python3 flipverse/emulator/flipemu.py serve path/to/my_app
```

opens a server on <http://localhost:8000>: the emulator page with your app. Every time you
save a file of the app, it is rebuilt and the page restarts it; compiler errors show up in
the page's log.

```sh
python3 flipverse/emulator/flipemu.py build path/to/my_app
```

writes `my_app/dist/emulator/<appid>.html` (a standalone page to open or share) and
`<appid>.wasm`. A `.wasm` built this way can also be dropped on any Flipverse emulator page,
for instance the one attached to each release: it runs right away, in the browser.

```sh
python3 flipverse/emulator/flipemu.py run path/to/my_app ok down down ok wait:20 shot:result.png
```

builds the app natively with the sanitizers and plays the keys: `up`, `down`, `left`,
`right`, `ok`, `back` (short press), `long:ok`, `hold:right:2000` (held 2 s, with
repeats), `wait:20` (20 × 50 ms), `shot:file.png`, `dump:file.bin` (raw frame buffer),
`fuzz:500` (random presses), `restart`, `sim:KEY=VALUE` (a parameter of the
[simulated hardware](#simulated-hardware), such as `sim:cpm=500` or `sim:unplug=1`),
`expect:KEY=VALUE` or `expect:KEY>=VALUE` (stops with exit code 3 unless that parameter has
this value, such as `expect:deck_link=1`; the WebAssembly runner `tests/wasm_run.js` takes the
same steps). Options:
`--time "2026-12-24 21:00:00"` for the clock, `--sd folder` for the SD card (default:
`my_app/build/emulator/<appid>/sd`). A crash, a memory error or undefined behaviour stops the
run with a non-zero exit code, which makes it a test for CI:

```yaml
- run: sudo apt-get install -y clang lld wasi-libc binaryen "libclang-rt-$(clang -dumpversion | cut -d. -f1)-dev-wasm32"
- run: git clone --depth 1 https://github.com/dafreshtouch/flipverse /tmp/flipverse
- run: python3 /tmp/flipverse/emulator/flipemu.py run . fuzz:300 shot:screen.png
```

When `application.fam` holds several apps, choose one with `--appid`.

The three apps of [examples/](examples/) are templates to start from, and they build with
ufbt as well:

| Example | Shows |
| --- | --- |
| [hello_flipper](examples/hello_flipper/) | The classic loop: view port, message queue fed by the input callback and a timer, mutex, notifications, a file in the app's data folder, an icon from `fap_icon_assets` |
| [widgets_tour](examples/widgets_tour/) | A bigger app: ViewDispatcher and SceneManager, Submenu, VariableItemList, TextInput, Popup with a timeout, DialogEx, TextBox, Widget, a custom View with an animated icon, the file browser and a message box |
| [hardware_tour](examples/hardware_tour/) | The GPIO header: an I2C scanner (pins 15 and 16) that names the sensors it knows from their identity register, the 5 V output of pin 1 switched through the power service, and a pulse counter on A7 (pin 2) with an interrupt callback that only counts, after pausing the firmware's Expansion service that shares its interrupt line. Back switches the 5 V off, removes the callback and turns the Expansion service back on |

### In the page

- **Keys**: arrows, Enter or Space (OK), Escape or Backspace (Back), or the buttons of the
  handheld. The input service produces the Flipper's events: `Press`, `Short` on release,
  `Long` at 300 ms, then `Repeat` every 150 ms, then `Release`.
- **Logs**: `FURI_LOG_*`, `printf`, and every call the emulator does not do.
- **SD card**: shared by every app and kept in the browser; files can be read, edited, added
  and deleted. `/data` and `/assets` are the app's folders, as on the Flipper. On the
  Flipverse page it starts with the files of the repository's `data/` folder: `tle.txt` and
  `tle_ham.txt` in `apps_data/flipverse/`, and `apps_data/flipverse/tides/` with Marlin's
  `README.txt` and an `Example.csv` tide table.
- **Clock**: the computer's local time, or a chosen time that runs at × 1 to × 3600.
- **Run**: sound (a square wave, like the piezo), pause, steps of 50 ms, restart, screenshots.
- **Sensors**: a fourth panel that appears as soon as the app touches the hardware (I2C bus,
  GPIO interrupts, 5 V output, Sub-GHz radio, serial port), with the [parameters](#simulated-hardware) of
  the devices it uses: sliders and switches for the world they measure (the glider's climb,
  the earthquakes, the radiation, the sonde…), a switch that unplugs everything, and live
  readings (altitude, pulses, the sonde's altitude and distance, the signal level).
- A crash (`furi_crash`, `furi_check`, a WebAssembly trap) shows its message on the screen,
  with the C function names in the browser console.

## What the runtime does

| Part | In the emulator |
| --- | --- |
| furi | threads (`furi_thread_*`, flags, join), message queues, stream buffers (`FuriStreamBuffer`), mutexes (recursive too), semaphores, event flags, timers (one timer thread, as FreeRTOS), records, pubsub, `FuriString`, logs, `furi_delay_*`, `furi_get_tick` |
| HAL | RTC and `DateTime`, random numbers, speaker, vibration motor, LEDs and backlight, battery and version information |
| Hardware | the GPIO header (`furi_hal_gpio.h`, the `gpio_ext_*` pins of `furi_hal_resources.h`): pin modes, reads, writes and interrupt callbacks; the external I2C bus (`furi_hal_i2c.h`): acquire and release checked, 7-bit addresses shifted left by one, with a hint in the log when an address is not shifted; the 5 V output (OTG) from `furi_hal_power` or the power service (`power/power_service/power.h`); the Expansion service (`expansion/expansion.h`), which holds interrupt line 7 until `expansion_disable()`; the Sub-GHz receiver (`furi_hal_subghz.h`, reception only): frequency, presets (`lib/subghz/devices/cc1101_configs.h`), RSSI and asynchronous capture; the serial ports (`furi_hal_serial.h`, `furi_hal_serial_control.h`): acquire and release, baud rate, sending, asynchronous reception in interrupt mode; the GUI's framebuffer callbacks (`gui_add_framebuffer_callback`), which get every frame. The devices on them are [simulated](#simulated-hardware) |
| GUI | `Gui` layers (Desktop, Window under the status bar, Fullscreen), view ports, canvas (fonts, alignment, frames, discs, triangles, XBM, icons, rotations, bitmap mode), `elements_*`, direct draw |
| Views | `View` with models (`with_view_model`), `ViewDispatcher` (custom, navigation and tick events), `ViewHolder`, `SceneManager` |
| Modules | Submenu, VariableItemList, TextInput (the firmware's keyboard), ByteInput (simplified), Popup, DialogEx, TextBox, Widget, Loading, EmptyScreen |
| Notifications | the firmware's messages and sequences (LED, vibration, notes, delays, backlight), played by their own thread and reset at the end unless `message_do_not_reset` |
| Storage | files, folders, `stat`, copy, rename, remove, migrate, `/ext`, `/int`, `/any`, `/data`, `/assets`; `fap_file_assets` are copied to `/ext/apps_assets/<appid>` |
| Dialogs | `dialog_message_show`, `dialog_file_browser_show` |
| Icons | PNG files of `fap_icon_assets` become `I_<name>`, folders of frames with `frame_rate` become `A_<name>`, as with fbt |
| libc | wasi-libc in the browser, glibc natively; `rand()` is newlib's, the Flipper's, so a seed gives the same numbers everywhere |

**Not emulated**: SPI, NFC, RFID, infrared, iButton, Bluetooth, USB, radio transmission, the
loader, the CLI, `FlipperFormat` and the toolbox streams. Their calls still link: they log
`… is not emulated` once and return 0, and the app goes on (a `FlipperFormat` file does not
open, so the app keeps its defaults). A header the emulator does not have stops the build,
and the compiler names it: `sdk/` has the headers of the parts above, and
`flipper_format/flipper_format.h`. An icon of the firmware
(`I_DolphinWait_61x59`…) is not shipped, as the firmware's art is under GPL: it is drawn as a
dotted frame of its size. `flipemu.py` lists all of these when it builds.

Differences worth knowing:

- Threads are **cooperative**: a thread runs until it waits (queue, mutex, delay, flags,
  timer). A loop that polls the SDK without waiting is paused now and then, but a pure
  computation that never calls the SDK holds the page until it ends.
- Stacks are 8 times the `stack_size` of the manifest (32 KB at least): WebAssembly frames
  are bigger than ARM ones. Stack overflows are therefore not caught.
- In the browser, time is the page's time; natively it is virtual and runs from wait to
  wait, so a run takes milliseconds and gives the same frames every time.
- GPIO interrupt callbacks and the Sub-GHz capture callback run in **interrupt mode**, as on
  a Flipper: a blocking call, a mutex or a `FURI_LOG_*` there crashes the app with a message
  (a stream buffer send does not wait). So do an I2C transfer without
  `furi_hal_i2c_acquire`, a bus acquired twice and the release of a bus not acquired.
  Hardware left on when the app exits (bus still acquired, interrupt callback still set, 5 V
  output on, Sub-GHz reception running, Expansion service still disabled) is reported in the
  log.
- Interrupt lines are shared as on the STM32: one EXTI line per pin number, and the firmware
  holds line 3 (OK button), line 6 (Down button) and line 7 (the Expansion service listening
  on the UART RX, pin 14). `furi_hal_gpio_add_int_callback` on a line in use crashes the app
  with the reason, as a real Flipper does: an interrupt on A7 needs `expansion_disable()`
  first (`expansion/expansion.h`, record `RECORD_EXPANSION`) and `expansion_enable()` after.
- Not there: vertical screen orientation, status bar icons, LED blinking (the colour stays
  on), backlight timeout.

### Simulated hardware

The devices answer register by register, as the real chips do:

- a **BMP280** pressure sensor at I2C 0x76 (`runtime/sim_bmp280.c`): its raw values are the
  exact inverse of the datasheet's compensation, so an app gets back the simulated pressure
  and temperature to the pascal. It follows a glider flying thermals, or a steady climb;
- an **MPU6050** accelerometer at I2C 0x68 (`runtime/sim_mpu6050.c`), with its FIFO: lying a
  bit tilted, with some ground noise, and an earthquake now and then (a P wave, then the
  stronger S wave);
- a **Geiger tube** on A7: random (Poisson) pulses at the chosen rate, only while the 5 V
  output is on;
- an **RS41 radiosonde** (`runtime/sim_rs41.c`): launched from Uccle 35 minutes before the
  emulator started, it climbs at 5 m/s, bursts at 30 km and comes down under its parachute,
  drifting with the jet stream. Its frames are encoded byte by byte, one per second, and sent
  in GFSK with bit errors that depend on the signal level at the receiver; tuned elsewhere,
  the receiver hears noise;
- a **Flipverse Deck**, the big screen case (`runtime/sim_deck.c`, [`deck/`](../deck/)), on
  the USART: it greets the Flipper every 500 ms at the baud rate of `src/deck_proto.h`, keeps
  its own copy of the screen from the full frames and the differences it receives (and asks
  again for a full frame when one is missing), and sends the presses of its buttons. With
  **Big screen** ON, an app shows ON in its menu and the Sensors panel says whether the case
  shows exactly the Flipper's screen; its arrow, OK and Back buttons press the case's keys.

Everything is computed from the virtual clock with its own maths and random numbers
(`runtime/sim.c`), so a native run and a WebAssembly run see the same values. The parameters
are set in the page's Sensors panel, with `sim:KEY=VALUE` steps, or from JavaScript:

| Keys | Set |
| --- | --- |
| `unplug` | 1 unplugs every device (the smoke test does it halfway) |
| `bmp280`, `vario`, `climb`, `alt0`, `qnh`, `temp` | the pressure sensor (0: absent), a steady climb instead of thermals, its rate (m/s), the start altitude (m), the sea level pressure (hPa), the air temperature (°C) |
| `mpu6050`, `pga`, `quake_every`, `noise`, `tilt_x`, `tilt_y` | the accelerometer, the peak ground acceleration of the earthquakes (g) and their period (s), the ground noise (mg), the tilt (°) |
| `geiger`, `cpm` | the Geiger tube, the radiation (counts per minute) |
| `sonde`, `sonde_mhz` | the radiosonde and its frequency (MHz) |
| `deck`, `deck_key` | the Deck (0: unplugged), a short press of one of its keys: 1 Up, 2 Down, 3 Right, 4 Left, 5 OK, 6 Back (back to 0 once sent) |
| `otg`, `alt`, `pulses`, `sonde_alt`, `sonde_km`, `rssi` | read only: the 5 V output, the glider's altitude, the pulses so far, the sonde's altitude and distance from Brussels, the signal at the Flipper (dBm) |
| `deck_link`, `deck_frames`, `deck_match` | read only: the Deck shows an app, the frames it has received, its screen is exactly the Flipper's |

## Flipverse apps

`build.py` builds this repository's apps (read from the root `application.fam`) and the
examples, with the same compiler as `flipemu.py`:

```sh
python3 emulator/build.py            # emulator/dist/flipverse-emulator.html, every app
python3 emulator/build.py --native   # emulator/build/native/<appid>
python3 emulator/build.py --test     # all the tests below
python3 emulator/screens.py          # docs/screens/*.png from the native runners (Pillow)
```

`--test` runs:

1. a **strict compile** of every source like ufbt (32 bits, `-Werror`, `-Wdouble-promotion`…);
2. every `tests/*_test.py`: the maths of the apps against references, each test compiling the
   app's code with its `*_driver.c` and skipping itself when a dependency is missing:
   - `celestial_test.py` and `moon_test.py`: Sextant's sky maths, and the Moon, Sun and
     eclipses of Space Shuttle, against PyEphem (`pip install ephem`) and NASA's eclipse
     catalogue;
   - `uplink_test.py`: Uplink's azimuth, elevation, range rate (the Doppler shift) and passes
     against PyEphem;
   - `squawk_test.py`: the standard atmosphere against the ICAO table, the wind triangle, the
     runway components and the airspeeds of Squawk;
   - `mendeleev_test.py`: the layout of the periodic table and the molar masses of common
     compounds;
   - `liftoff_test.py`: each thrust curve against its certified impulse, the apogees against a
     Runge-Kutta integration;
   - `slingshot_test.py`: every level of Slingshot can be won, and its par is the least power
     that wins;
   - `thermal_test.py`: the BMP280 compensation and the sensor model, the altitude and the
     Kalman filter of Thermal;
   - `richter_test.py`: the intensity bands of the ShakeMap scale, the STA/LTA detector on
     noise and on a synthetic earthquake;
   - `rs41_test.py`: the RS41 decoder of Sonde Hunter on frames encoded from the published
     format, with jitter, noise and bit errors, and the emulator's own encoder;
   - `tide_test.py`: Marlin's tides of the 73 European ports against `tools/tide_model.py`,
     the tide tables of the SD card in their various forms, and a table exported as XLSX by
     `tools/tides.py` then converted back;
3. a **smoke test** of each app: 800 random key presses natively, three seeds, with
   AddressSanitizer and UBSan, the simulated hardware unplugged and plugged back halfway;
4. a **comparison**: the same key script in WebAssembly (Node, `tests/wasm_run.js`) and
   natively must give identical frames, bit for bit.

## How it works

```text
my_app/application.fam ─> flipemu.py ─> app sources + generated icons and entry point
                                       + runtime/ (the SDK) + third_party/u8g2
         clang wasm32 ─> wasm-opt --asyncify ─> <appid>.wasm (+ "flipverse" metadata section)
                                               ─> web/index.html + web/runtime.js = the page
         gcc + ASan/UBSan + native/run.c ─────> native runner
```

The runtime is single-threaded underneath. Each furi thread has its own C stack. When a
thread waits, the runtime calls `host_yield()`: in the browser, `runtime.js` unwinds the
WebAssembly stack with [Binaryen Asyncify](https://github.com/WebAssembly/binaryen) and
rewinds it when the scheduler (`runtime/sched.c`) picks the thread again; natively it is a
`swapcontext`. The GUI, input, timer and notification services are threads too, so draw
and input callbacks run where the firmware runs them.

| Path | Role |
| --- | --- |
| `flipemu.py` | Builds an app (WebAssembly, native), generates its icons, serves it |
| `build.py` | Flipverse apps and examples: page, native runners, tests |
| `sdk/` | The SDK headers an app includes (`furi.h`, `furi_hal_gpio.h`, `furi_hal_i2c.h`, `furi_hal_subghz.h`, `gui/…`, `notification/…`, `storage/storage.h`…), same names and signatures |
| `runtime/` | The runtime: `sched.c` threads, `sync.c` queues and mutexes, `timer.c`, `string.c`, `hal.c`, `canvas.c`, `elements.c`, `gui.c` (GUI and input services), `view.c`, `modules/`, `notification.c`, `storage.c`, `dialogs.c`, `app.c` |
| `runtime/hw.c` | The hardware: GPIO and interrupt callbacks, external I2C bus, 5 V output, Sub-GHz receiver, checks at app exit |
| `runtime/serial.c` | The serial ports, with the Deck on the USART |
| `runtime/sim*.c` | The simulated devices: `sim.c` (parameters, maths and random numbers, the vario scenario), `sim_bmp280.c`, `sim_mpu6050.c`, `sim_rs41.c`, `sim_deck.c` |
| `runtime/host.h` | The line between the runtime and its host (browser or native) |
| `web/runtime.js` | Browser host: Asyncify scheduler, SD card, imports; also runs in Node |
| `web/index.html` | The page |
| `native/run.c` | Native host: coroutines, virtual clock, key script (with `sim:` steps), PNG |
| `examples/` | Example apps |
| `tests/` | `wasm_run.js` (headless WebAssembly runner), the `*_test.py` and their `*_driver.c` |
| `screens.py` | The screenshots of `docs/screens/` |
| `third_party/u8g2/` | u8g2 2.35.30 (BSD-2-Clause), cut down to the files and the five fonts used |

`runtime.js` can drive an app in another page:

```js
const sd = new FlipEmu.SDCard("my-storage-key");          // or null: in memory only
const app = await FlipEmu.FlipperApp.load(wasmBytes, {
  sd, onFrame: (fb) => draw(fb),                           // 1024 bytes, 8 pages of 128 columns
  onLog: (level, text) => console.log(level, text), onTone, onLed, onVibro, onBacklight, onExit, onCrash,
});
requestAnimationFrame(function loop(t) { app.step(16); requestAnimationFrame(loop); });
app.key(FlipEmu.Key.Ok, true); app.key(FlipEmu.Key.Ok, false);

app.simParams();     // simulated hardware: [{key, label, unit, group, min, max, step, ro, value}, …]
app.sim("cpm", 500); // sets a parameter (false if the key is unknown)
app.simUsed();       // what the app has touched, bits: 1 I2C, 2 GPIO interrupts, 4 5 V output, 8 Sub-GHz
```

The emulator is under the MIT licence like the rest of Flipverse. The runtime was written
for the emulator from the SDK's documented behaviour; it contains no firmware code.
