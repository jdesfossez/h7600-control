# H7600 Control

[![Build](https://github.com/jdesfossez/h7600-control/actions/workflows/build.yml/badge.svg)](https://github.com/jdesfossez/h7600-control/actions/workflows/build.yml)

A remote control for the **Eventide H7600** Ultra-Harmonizer (firmware 5.22), as an AU / VST3
plugin and a standalone app. It talks to the unit over MIDI SysEx: browse and load the factory
presets, tweak the loaded program's parameters live, see how the program is built (X-ray), and
watch a mirror of the unit's screen.

Everything it sends is run time only. It never saves, overwrites or uploads anything on the unit.

No Eventide files are included: the app reads what it needs from your own H7600 into a folder you
choose (see [Your unit's data](#your-units-data)).

![Preset browser](docs/screenshots/browse.png)

![X-ray of the loaded program](docs/screenshots/xray.png)

## Features

* **Browse** the 1114 factory presets by bank family, with instant ranked search (typo tolerant),
  effect and source filters with live counts, an LCD-style detail panel, favorites, your own tags
  and recently loaded presets. Enter, double-click or **Load** loads the preset on the unit, and
  the app reads it back to confirm.
* **Parameters**: controls built from the loaded program itself (its own menu pages, ranges and
  value formats). Moves are sent live (coalesced, up to about 140 per second); a moment after you
  stop, the app reads the program back and tells you if the unit kept a different value, since its
  acknowledgement alone does not prove a value was taken. Knobs turned on the front panel move the
  controls. With the module database, each control also shows its range and what it drives.
* **Module database**: the unit's list of modules and their parameters, fetched once from your own
  H7600 (read-only, about 2 minutes, the unit answers nothing else meanwhile) into a data folder
  you choose, or read from a folder that already has it. It is Eventide's data, so it is not
  included here (see [Your unit's data](#your-units-data)).
* **X-ray** (needs the module database): a picture of the loaded program on a sage LCD panel.
  Audio modules sit in columns by signal depth from IN to OUT, control modules (knobs, control
  math) in lanes under what they steer, feedback as dotted arcs; "aud only", "aud+ctrl" and
  "ctrl only" views. Click a module to see its inputs and settings and a control for every knob
  that steers it, directly or through control math (changes are sent live, run time only).
* **Editing** (first version, X-ray tab): "Edit a copy" edits the program on your computer:
  module settings and unconnected control values, add a module from the database (by class) or
  delete one, connect or unplug inputs, rename, undo/redo. Errors (wrong connection kinds, values
  out of range, duplicate names, more than two inputs or outputs) are listed and block sending.
  **Run on unit** sends the edited sigfile (`0A`): the unit runs it in place of the current
  program, nothing is saved on it, and loading any program brings the stored ones back. The app
  reads the program back to confirm and keeps every sent sigfile in the `sent` folder of your
  data folder.
* **LCD**: a mirror of the unit's 240 x 64 screen, refreshed after activity.
* Follows program changes made on the front panel, and recovers when the unit is power-cycled or
  the MIDI interface is unplugged and plugged back in.

The plugin does no audio processing (audio passes through untouched). It opens the MIDI interface
wired to the H7600 itself, because hosts are unreliable at passing large SysEx messages, so it
works the same in any host and as a standalone app.

| Parameters | Editing a copy (X-ray) |
|---|---|
| ![Parameters](docs/screenshots/parameters.png) | ![Editing a copy](docs/screenshots/xray_edit.png) |

![LCD mirror](docs/screenshots/lcd.png)

### Not yet checked on the unit

Written while the unit was offline (2026-11-27), tested only against captured messages:

* fetching the module database from the app (progress, nothing else sent meanwhile);
* parameter sends at up to about 140 per second with several waiting for acks, and the read-back
  after a change (and its "kept a different value" message);
* Run on unit from the editor: the `0A` frame the app builds (the rack test sent the same format
  by hand), the read-back comparison, and what the unit shows for a sigfile it rejects (5.22 sent
  neither `00` nor `0D` for a valid one); editing knobs, menus and text modules on the unit after a
  run; adding modules other than HIGHCUT.

## Setting up the H7600

On the unit, in **SETUP > MIDI**:

| Setting | Value | Why |
|---|---|---|
| MIDI | enabled | |
| SYSTEM EXCLUSIVE | on | all communication is SysEx |
| DEVICE ID | note it (default 1) | enter the same id in the app's header |
| MIDI map | `none` | so a bank change + program change loads the preset you picked |
| SEQUENCE OUT | `new` | optional: front-panel knobs and keys update the app |

Connect a MIDI interface both ways (unit MIDI OUT to interface IN, interface OUT to unit MIDI IN),
then pick the interface in the app's header. A Roland UM-ONE is selected automatically.

## Your unit's data

The X-ray tab, the editor and the range information on the Parameters tab need the H7600's
**module database**. It belongs to Eventide, so neither this repository nor the downloads contain
it (or any factory sigfile). You get it from your own unit, once:

1. Open **Parameters > Module database**.
2. Choose **Fetch from the unit**. The first time, the app asks for a **data folder**: any folder
   of yours, for example `Documents/H7600 Control`. The fetch only reads from the unit and takes
   about 2 minutes; the database is saved there as `sigdbase.txt`.

If you already have the database (from an earlier fetch, another computer, or
`tools/rack/step1_sigdbase.py`), choose **Choose the data folder** and pick the folder that holds
it, or **Import a database file** to copy a `.txt` or `.syx` file into your data folder.

The app remembers the folder and never writes Eventide data anywhere else. Browsing and loading
presets, the Parameters controls and the LCD mirror work without it.

| In the data folder | What | Written by |
|---|---|---|
| `sigdbase.txt` | module database (any `sigdbase*.txt`, or a raw `0C` capture `sigdbase*.syx`, is read too) | the app, `step1_sigdbase.py` |
| `sent/` | a copy of every sigfile sent with Run on unit | the app |
| `sigfiles/` | sigfiles of factory presets read from the unit (`.sig`, `.syx`) | `tools/rack/fetch_sigfiles.py` |

The same folder serves the developer tools: set the `H7600_DATA_DIR` environment variable to it
for the tests, `tools/rack` and the snapshot tool (when set, the app uses it too, instead of the
remembered folder).

## Download

Get the zip for your platform from the
[latest release](https://github.com/jdesfossez/h7600-control/releases/latest). The macOS build is a
universal binary (Apple silicon and Intel) with the standalone app, AU and VST3; Windows and Linux
have the standalone app and VST3. Each zip has a short README with where to install each file.

The builds are not signed or notarized. On macOS, right-click the app and choose Open the first
time, or run `xattr -dr com.apple.quarantine "H7600 Control.app"` (same for the plugins).

Builds of every push to `main` are also available as artifacts of the
[Build workflow](https://github.com/jdesfossez/h7600-control/actions/workflows/build.yml).

### Publishing a release

Set the version in `CMakeLists.txt` (`project(... VERSION x.y.z)`), commit, then push a tag:

```bash
git tag v0.1.0
git push origin v0.1.0
```

The Build workflow then builds and tests the three platforms and publishes a GitHub release with
one zip per platform and notes generated from the commits.

## Building

Requirements on every platform: CMake 3.24 or newer, a C++20 compiler and Git. CMake downloads
[JUCE](https://github.com/juce-framework/JUCE) 8.0.15, Catch2 3.16.1 and nlohmann/json 3.12.0 on
the first configure.

### macOS

Xcode or just the Command Line Tools (`xcode-select --install`), plus Ninja (`brew install ninja`).

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

The results are in `build/plugin/H7600Control_artefacts/Release/`:

| Format | Path | Install to |
|---|---|---|
| Standalone | `Standalone/H7600 Control.app` | `/Applications` |
| AU (Logic, GarageBand...) | `AU/H7600 Control.component` | `~/Library/Audio/Plug-Ins/Components` |
| VST3 | `VST3/H7600 Control.vst3` | `~/Library/Audio/Plug-Ins/VST3` |

After installing the AU, check that Logic will accept it:

```bash
auval -v aufx H76c H7ct
```

To build a universal binary (Apple silicon and Intel), add `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"`
to the first command. With full Xcode you can also generate a project with `-G Xcode`.

### Windows

Visual Studio 2022 or newer with the "Desktop development with C++" workload. CMake picks the
newest Visual Studio it finds.

```bash
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The standalone `.exe` and the `.vst3` are in `build\plugin\H7600Control_artefacts\Release\`.
Copy the `.vst3` folder to `C:\Program Files\Common Files\VST3`.

### Linux

On Debian or Ubuntu, install the JUCE dependencies first:

```bash
sudo apt install build-essential cmake git ninja-build pkg-config libasound2-dev libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libgl1-mesa-dev
```

Then build as on macOS. The standalone app and the `.vst3` are in
`build/plugin/H7600Control_artefacts/Release/`; copy the `.vst3` to `~/.vst3`.

### Core library and tests only

The protocol library and its tests do not need JUCE, which makes for a quick build:

```bash
cmake -S . -B build-tests -DH7600_BUILD_PLUGIN=OFF
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

### Tests and Eventide's data

The tests in the repository use only hand-written data (`tests/fixtures/handmade`) and a few raw
messages with no Eventide content, so they pass on a fresh clone. Some extra tests check the real
module database and factory sigfiles; they are skipped unless `H7600_DATA_DIR` names a
[data folder](#your-units-data) that has them:

```bash
H7600_DATA_DIR="$HOME/Documents/H7600 Control" ctest --test-dir build --output-on-failure
```

## Project layout

| Path | What |
|---|---|
| `core/` | Plain C++20 library, no JUCE: SysEx framing, nibble encoding, message codes, request/reply matching with timeouts, quick-sigfile parser and menu pages, parameter sends, bank change, key-press decoding, LCD screen dump decoding, preset catalog and search. |
| `plugin/Source/` | JUCE plugin and standalone app. `H7600Link` owns the MIDI ports; `ModuleDbStore` owns the data folder; `ui/` holds the browser, parameter, X-ray and LCD pages. |
| `plugin/tools/Snapshot.cpp` | `H7600Snapshot`, a developer tool that renders the editor to PNG files (see below). |
| `tests/` | Catch2 unit tests. `tests/fixtures/*.syx` are raw messages captured from an H7600 running 5.22 (no programs); `tests/fixtures/handmade` is hand-written test data. |
| `resources/presets.json` | Factory preset catalog (75 banks, 1114 presets) parsed from the 5.22 Presets Manual. |
| `tools/parse_presets.py` | Regenerates the catalog. |
| `tools/rack/` | Python scripts that read the module database and sigfiles from a unit, and the protocol checks made at the rack. |
| `docs/screenshots/` | The screenshots in this README. |

### Snapshot tool

`build/plugin/H7600Snapshot_artefacts/Release/H7600Snapshot <out-dir> [mode]` renders the editor
at 2x without needing screen-recording permission:

| Mode | Talks to the unit | What it does |
|---|---|---|
| *(none)* | no | browser views from the catalog |
| `--fixtures tests/fixtures <sigfile> [search]` | no | the README screenshots, from a sigfile of your data folder (`.sig` or `.syx`) and a captured screen |
| `--screenshots [search]` | reads only | the screenshots from the program loaded on the unit (one screen dump) |
| `--live <number>...` | loads programs | loads each program through the browser and snapshots it |
| `--param <knob> <value>` | changes a parameter | moves a control through the UI and reads the value back |
| `--lcd <seconds>` | reads only | counts screen dumps while the LCD page sits idle |

The X-ray pages need the module database, so set `H7600_DATA_DIR` to your data folder. Live
(read-only), or without a unit from a sigfile saved by `tools/rack/fetch_sigfiles.py`:

```bash
export H7600_DATA_DIR="$HOME/Documents/H7600 Control"
build/plugin/H7600Snapshot_artefacts/Release/H7600Snapshot docs/screenshots --screenshots
build/plugin/H7600Snapshot_artefacts/Release/H7600Snapshot docs/screenshots --fixtures tests/fixtures "$H7600_DATA_DIR/sigfiles/0513_Ducked_Delays.sig"
```

## Protocol notes (verified on firmware 5.22)

Frame: `F0 1C 70 <device id> <code> <payload> F7` (device id 0 is broadcast; the test unit uses 1).
The reference is Eventide's Tech Note 34 (MIDI SysEx) and the H7600 Programming Manual.

| Request | Reply | Notes |
|---|---|---|
| `1A` info want | `19` | ASCII, NUL-terminated |
| `06` program want | `15` | nibblized binary, about 10.8 KB, about 4.5 s |
| `0B` sigfile want quick | `0A` | ASCII sigfile of the loaded program, about 2.3 s |
| `07` setup want | `16` | nibblized |
| `18` screen want | `17` | nibblized: width, height, size (32-bit big-endian each), 240 x 64 1-bpp bitmap, checksum |
| `3C` parameter set | `2E` ack | ASCII `"<param id> <value> "`, e.g. `1e0001 50 ` |
| `0E` sigfile database want | `0C` | plain ASCII (not nibblized), about 286 KB, arrives after about 122 s as one message; the unit answers nothing else meanwhile |
| `0A` sigfile load (run time) | none on 5.22 | compiles and runs the sent sigfile as the current program, not saved; Tech Note 34 promises `00`/`0D` but 5.22 sends neither, so confirm with `0B` |

* **Parameter id** = the 1-based index of the module in the quick sigfile as two lowercase hex
  digits, then `0001` (the meaning of `0001` is not known yet). Changes are run time only.
* **`3C` acks are not proof.** The unit acks any subfield (`0001` to `0004` were all acked on a MIX
  line and a KNOB line) even when it ignores it; only `0001` on a knob changed anything. Read `0B`
  back to confirm a value.
* **`3C` rate.** One `3C` is about 16 bytes, about 5 ms on the MIDI cable, so about 190 messages/s
  is the cable limit. The unit kept up at that rate with no drops (800 messages, every one acked,
  the final value always the last one sent). Waiting for each ack gives about 70/s (median ack
  latency 10 ms).
* **Module database (`0C`).** A sequence of module groups `{ ... }`, each holding field records
  `{ KEY:VALUE ... }` (CR LF lines). A module opens with `TYPE:OPERATOR` (`OPERATOR_NAME`,
  `OPERATOR_CLASS`) and closes with `TYPE:OPERATOREND`; repeating fields sit between `MULTIPLE` and
  `MULTIPLEEND` (`ACTION_SPECIFIER:@count`), alternatives between `SWITCH`/`CASE`/`SWITCHEND`.
  Firmware 5.22 lists 225 modules, 11 more than Eventide's `sigdbase.sbs` (audiomux, c_log,
  c_power, compressor2, cyclecount, delay_xf, eqs, h3000osc, moddetun, overload, smonitor). It is
  Eventide's data and is not in this repository; the app fetches it from your unit into your
  data folder.
* With SEQUENCE OUT = `new`, the unit sends `3C` messages when knobs are turned and `01` key-press
  messages (an active-low 32-bit key mask, as nibbles) for front-panel keys.
* **Loading a program by number** (`makeProgramSelect`): SysEx bank change `03` (nibblized
  `00 00 <bank>`), then a MIDI Program Change `<slot>`. For example `F0 1C 70 01 03 00 00 02 0A F7`
  then `C0 0A` loads 4210. This needs MIDI map = `none`; with a map (the default "Factory" is user
  group 1) the Program Change goes through the map and the bank is ignored.
* **Screen dumps** make the unit briefly show "sending screen bitmap", so the LCD page never polls:
  it asks for one dump when it opens and one about 400 ms after anything that can change the screen.

**Safety:** the core library has no builders for the codes that write the unit's memory (`08`,
`0F`, `11`, `13`, `15`, `16`), and `makeWant` rejects them. The one exception to "read or tweak
only" is `makeSigfileLoad` (`0A`), which runs an edited sigfile in place of the current program
without saving it; the app sends it only from the X-ray editor's Run on unit button, after a
confirmation, a validation with no errors and a copy saved in the data folder. Key presses (`01`) can only be
built for navigation keys (`SafeKey`: PROGRAM, 0-9, ENTER, SELECT, CXL). Value formats read from the
unit are applied without passing them to `printf` unchecked.

`makeLoadProgram` (key-press emulation) is a fallback for when a MIDI map is active: PROGRAM,
digits, ENTER moves the list cursor to the program; the final load key is unconfirmed. Replaying the
panel's `3C 4005xxxx` messages does not load a given number (they are list-cursor actions relative
to the list on screen).

## Regenerating the preset catalog

```bash
pdftotext -layout H7600V522PresetsManual.pdf presets.txt
python3 tools/parse_presets.py presets.txt resources/presets.json   # prints "75 banks, 1114 presets"
```

## License

The code in this repository is under the [MIT License](LICENSE).

The plugins and app are built with [JUCE](https://juce.com) 8, used here under the
[AGPLv3](https://www.gnu.org/licenses/agpl-3.0.html), so the released binaries as a whole are
AGPLv3 (their full source is this repository plus JUCE). If you hold a commercial JUCE licence,
your own builds are covered by that licence instead.

Other third-party components:

* [Catch2](https://github.com/catchorg/Catch2) (BSL-1.0, tests only),
  [nlohmann/json](https://github.com/nlohmann/json) (MIT) and the Steinberg VST3 SDK bundled with
  JUCE (MIT).
* `resources/fonts/VT323-Regular.ttf`: VT323 by The VT323 Project Authors, from
  [google/fonts](https://github.com/google/fonts/tree/main/ofl/vt323), under the SIL Open Font
  License 1.1 (`resources/fonts/OFL.txt`). Used for the LCD-style text.

Eventide and H7600 are trademarks of Eventide Inc. This project is not affiliated with or endorsed
by Eventide.
