# Flipverse emulator

*[Version française](README.fr.md)*

Runs Flipper Zero apps away from the Flipper, from their own C code: the Flipverse apps of
this repository, and **your app too**. The code is compiled against a runtime that does what
the firmware does (threads, timers, the GUI and its modules, notifications, the SD card), so
an app runs unchanged, with its real `main` loop:

- **in a browser**, compiled to WebAssembly, on a page with the screen, the keys, the LED,
  the sound, the SD card, the clock and the app's logs;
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
`fuzz:500` (random presses), `restart`. Options: `--time "2026-12-24 21:00:00"` for the
clock, `--sd folder` for the SD card (default: `my_app/build/emulator/<appid>/sd`). A crash,
a memory error or undefined behaviour stops the run with a non-zero exit code, which makes
it a test for CI:

```yaml
- run: sudo apt-get install -y clang lld wasi-libc binaryen "libclang-rt-$(clang -dumpversion | cut -d. -f1)-dev-wasm32"
- run: git clone --depth 1 https://github.com/dafreshtouch/flipverse /tmp/flipverse
- run: python3 /tmp/flipverse/emulator/flipemu.py run . fuzz:300 shot:screen.png
```

When `application.fam` holds several apps, choose one with `--appid`.

The two apps of [examples/](examples/) are templates to start from, and they build with ufbt
as well:

| Example | Shows |
| --- | --- |
| [hello_flipper](examples/hello_flipper/) | The classic loop: view port, message queue fed by the input callback and a timer, mutex, notifications, a file in the app's data folder, an icon from `fap_icon_assets` |
| [widgets_tour](examples/widgets_tour/) | A bigger app: ViewDispatcher and SceneManager, Submenu, VariableItemList (with a locked row), TextInput, Popup with a timeout, DialogEx, TextBox, Widget, a custom View with an animated icon, the file browser and a message box |

### In the page

- **Keys**: arrows, Enter or Space (OK), Escape or Backspace (Back), or the buttons of the
  handheld. The input service produces the Flipper's events: `Press`, `Short` on release,
  `Long` at 300 ms, then `Repeat` every 150 ms, then `Release`.
- **Logs**: `FURI_LOG_*`, `printf`, and every call the emulator does not do.
- **SD card**: shared by every app and kept in the browser; files can be read, edited, added
  and deleted. `/data` and `/assets` are the app's folders, as on the Flipper.
- **Clock**: the computer's local time, or a chosen time that runs at × 1 to × 3600.
- **Run**: sound (a square wave, like the piezo), pause, steps of 50 ms, restart, screenshots.
- A crash (`furi_crash`, `furi_check`, a WebAssembly trap) shows its message on the screen,
  with the C function names in the browser console.

## What the runtime does

| Part | In the emulator |
| --- | --- |
| furi | threads (`furi_thread_*`, flags, join), message queues, mutexes (recursive too), semaphores, event flags, timers (one timer thread, as FreeRTOS), records, pubsub, `FuriString`, logs, `furi_delay_*`, `furi_get_tick` |
| HAL | RTC and `DateTime`, random numbers, speaker, vibration motor, LEDs and backlight, battery and version information |
| GUI | `Gui` layers (Desktop, Window under the status bar, Fullscreen), view ports, canvas (fonts, alignment, frames, discs, triangles, XBM, icons, rotations, bitmap mode), `elements_*`, direct draw |
| Views | `View` with models (`with_view_model`), `ViewDispatcher` (custom, navigation and tick events), `ViewHolder`, `SceneManager` |
| Modules | Submenu, VariableItemList, TextInput (the firmware's keyboard), ByteInput (simplified), Popup, DialogEx, TextBox, Widget, Loading, EmptyScreen |
| Notifications | the firmware's messages and sequences (LED, vibration, notes, delays, backlight), played by their own thread and reset at the end unless `message_do_not_reset` |
| Storage | files, folders, `stat`, copy, rename, remove, migrate, `/ext`, `/int`, `/any`, `/data`, `/assets`; `fap_file_assets` are copied to `/ext/apps_assets/<appid>` |
| Dialogs | `dialog_message_show`, `dialog_file_browser_show` |
| Icons | PNG files of `fap_icon_assets` become `I_<name>`, folders of frames with `frame_rate` become `A_<name>`, as with fbt |
| libc | wasi-libc in the browser, glibc natively; `rand()` is newlib's, the Flipper's, so a seed gives the same numbers everywhere |

**Not emulated**: GPIO, Sub-GHz, NFC, RFID, infrared, iButton, Bluetooth, USB, the loader,
the CLI, `FlipperFormat` and streams. Their calls still link: they log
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
- Not there: vertical screen orientation, status bar icons, LED blinking (the colour stays
  on), backlight timeout.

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
2. `tests/celestial_test.py` and `tests/moon_test.py`: Sextant's sky maths, and the Moon, Sun
   and eclipses of Space Shuttle, against PyEphem (`pip install ephem`) and NASA's eclipse catalogue;
3. a **smoke test** of each app: 800 random key presses natively, three seeds, with
   AddressSanitizer and UBSan;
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
| `sdk/` | The SDK headers an app includes (`furi.h`, `gui/…`, `notification/…`, `storage/storage.h`…), same names and signatures |
| `runtime/` | The runtime: `sched.c` threads, `sync.c` queues and mutexes, `timer.c`, `string.c`, `hal.c`, `canvas.c`, `elements.c`, `gui.c` (GUI and input services), `view.c`, `modules/`, `notification.c`, `storage.c`, `dialogs.c`, `app.c` |
| `runtime/host.h` | The line between the runtime and its host (browser or native) |
| `web/runtime.js` | Browser host: Asyncify scheduler, SD card, imports; also runs in Node |
| `web/index.html` | The page |
| `native/run.c` | Native host: coroutines, virtual clock, key script, PNG |
| `examples/` | Example apps |
| `tests/` | `wasm_run.js` (headless WebAssembly runner), `celestial_test.py`, `moon_test.py` and their drivers |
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
```

The emulator is under the MIT licence like the rest of Flipverse. The runtime was written
for the emulator from the SDK's documented behaviour; it contains no firmware code.
