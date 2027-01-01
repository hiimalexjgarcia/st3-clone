# st3-clone User Guide

Complete user manual for **st3-clone**, a cross-platform Scream Tracker 3.21 clone built with C11, SDL2, and vendored [st3play](https://github.com/8bitbubsy/st3play).

---

## 1. Overview, Parity Scope & Exceptions

**st3-clone** targets UI and playback parity with Scream Tracker 3.21 (`ST3.DOC`, `TECH.DOC`, `WHATSNEW.321`, and verified DOSBox captures), with explicit cross-platform exceptions and non-breaking quality-of-life (QoL) enhancements.

### Cross-Platform Exceptions
- **Audio hardware**: SDL2 software audio output replaces DOS Sound Blaster IRQ/DMA/IO switches (`-a`/`-i`/`-c`), GUS onboard DRAM limits, and EMS memory management (`Shift+F8` re-syncs/reloads the in-memory engine).
- **Display**: SDL2 integer-scaled (`1x–3x`) `640×400` (`80×50` × `8×8`) VGA CP437 text grid with 3D beveled panels instead of DOS VGA registers.
- **Filesystem & OS**: Native POSIX/Win32 paths (no 8.3 limits, no `########.ST3` temp cache, no `Ctrl+D` DOS shell escape).
- **Configuration**: Cross-platform INI config file instead of mutating `ST3.CFG` next to the executable.
- **Secondary legacy formats**: `.S3M`, `.SMP`, and `.S3I` (`SCRS`/`SCRI`) are first-class; `.WAV` import is supported; Amiga `.MOD`, `STMIK300`, `STIMPORT`, and `S3Y` remain out of scope.

### Additive QoL Features
- **Multi-step undo/redo** (`Ctrl+Z`/`Ctrl+Y`/`Ctrl+Shift+Z`) alongside ST3 pattern snapshot undo (`Ctrl+Enter`/`Ctrl+Backspace`).
- **Live non-destructive editing** during playback via locked in-memory patching (reload fallback only for structural changes).
- **Built-in WAV export** in both GUI (`Esc -> E` / `Ctrl+E`) and CLI (`--render-wav`).
- **Modern sample import**: 8/16-bit mono/stereo `.wav` alongside native ST3 `.smp`/`.s3i` and raw samples, plus looped audition (`Shift+T`) and `.`/`Space` stop-audition.
- **Themes & display**: authentic ST3.21 tan/olive default palette (`ST3 Classic`) with full 13-color RGB (`0..63`) customization, 4 alternate presets (`ST3 Blue`, `Dark Slate`, `Amber CRT`, `Green CRT`), and thin/bold font toggle.
- **Safety & shortcuts**: unsaved-changes `*` indicator, dirty/overwrite confirmation prompts, direct `F4` Library access, and modern `Ctrl+S`/`Ctrl+W`/`Ctrl+R` shortcuts alongside ST3 bindings.

---

## 2. Building, Testing & Packaging

Dependencies: SDL2 development headers, CMake (>= 3.16), a C11 compiler, and Python 3 (stdlib only).

### Debug Build & Full Test Suite
```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

This runs all 7 CTest targets: `smoke_render`, `doc_unit`, `doc_unit_roundtrip`, `fuzz_doc_smoke`, `engine_unit`, `ui_unit`, and `ui_input_unit`.

### ASan + UBSan Build
```bash
cmake -S . -B build-asan -DST3_SANITIZE=ON
cmake --build build-asan -j
ctest --test-dir build-asan -R "doc_unit|ui_unit|ui_input_unit|fuzz_doc_smoke" --output-on-failure
ASAN_OPTIONS=detect_leaks=0 ./build-asan/test_engine tests/corpus/note.s3m
```
(`detect_leaks=0` suppresses a known upstream 40-byte `mopen()` leak in `third_party/st3play/load.c`.)

### Release Build (`-O3`)
```bash
cmake -S . -B build-rel -DCMAKE_BUILD_TYPE=Release
cmake --build build-rel -j
ctest --test-dir build-rel --output-on-failure
```

### Release Packaging Scripts
- **Linux**: `bash scripts/package-linux.sh` -> `dist/st3-clone-linux-x86_64.tar.gz`
- **macOS**: `bash scripts/package-macos.sh` -> `dist/st3-clone-macos-<arch>.tar.gz` (bundles non-system `libSDL2*.dylib` and ad-hoc signs)
- **Windows (MSYS2 UCRT64)**: `bash scripts/package-windows.sh` -> `dist/st3-clone-windows-x86_64.zip` (bundles `SDL2.dll` and MinGW runtime DLLs)

All packages include `README.md`, `LICENSE`, `THIRD_PARTY_NOTICES.md`, and `docs/`.

---

## 3. CLI & Configuration

### Interactive Launch
```bash
./build/st3-clone [module.s3m]
```

### Headless CLI Modes
```bash
./build/st3-clone module.s3m --render-wav out.wav --wav-seconds 30 --wav-rate 44100 --soundcard gus
./build/st3-clone module.s3m --save-s3m out.s3m
./build/st3-clone --help
```

Flags:
- `--render-wav <path>`: render stereo 16-bit PCM WAV offline and exit.
- `--wav-seconds <N>`: maximum render length in seconds (default `30`; required safety bound for looping songs such as `ARMANI.S3M`).
- `--wav-rate <Hz>`: output sample rate (default `44100`).
- `--soundcard <gus|sbpro|auto>`: select playback mixer (`gus` default, `sbpro` Sound Blaster Pro + OPL2, or `auto`).
- `--save-s3m <path>`: round-trip parse and save S3M via `st3_doc_save_file()`.

### Environment Variables & INI Config Paths
- `ST3_AUDIO_DEVICE=<name>`: overrides the configured SDL output device at startup.
- `ST3_CONFIG_PATH=<path>`: overrides the persistent INI config file path (ignored by `--render-wav` / `--save-s3m`).
- Default config locations:
  - **Linux**: `$XDG_CONFIG_HOME/st3-clone/config.ini` (fallback `~/.config/st3-clone/config.ini`)
  - **macOS**: `~/Library/Application Support/st3-clone/config.ini`
  - **Windows**: `%APPDATA%\st3-clone\config.ini`

---

## 4. Global Keys, Main Menu & File Dialogs

### Global Navigation & Transport
| Key | Action |
|---|---|
| `F1` / `F2` / `F3` / `F4` | Order List & Variables / Pattern Editor / Instrument List / Instrument Library |
| `F5` / `Shift+F5` | Open `F5` InfoPage (starts song if stopped) / Restart & play song from order `0` |
| `F6` / `Shift+F6` | Play current pattern (looped) / Play song from current order |
| `F7` / `Shift+F7` | Play from mark or cursor (preserves pattern loop) / Set or clear playback mark |
| `F8` / `Shift+F8` | Stop playback / Reload sounds into engine |
| `F9` / `Shift+F9` | Status & memory screen / Configuration screen |
| `F10` | Open context-sensitive Quickhelp (or cycle `F2` help pages / close) |
| `Space` | Pause/resume playback (or stop active audition) |
| `Esc` | Open Main Menu (or close active modal/help) |
| `Ctrl+R` / `Ctrl+N` | Retrieve/Load module dialog / New empty song (confirms if dirty) |
| `Ctrl+Shift+N` | Rename current song |
| `Ctrl+S` / `Ctrl+W` (`Ctrl+Shift+S`) | Save in-place (keeps playback running) / Save As dialog |
| `Ctrl+E` | Export WAV dialog |
| `Ctrl+P` | Approximate song length modal (stops playback first per `WHATSNEW.321`) |
| `Ctrl+T` | Cycle `F5` track viewer mode (`Track-5 -> Track-8 -> Track-18`) |
| `Ctrl+Z` / `Ctrl+Y` (`Ctrl+Shift+Z`) | Multi-step Undo / Redo (QoL) |
| `Ctrl+Q` | Quit (confirms if dirty) |

### Global Channel Mute / Solo
| Key | Action |
|---|---|
| `Alt+F1`..`Alt+F8` | Toggle mute on channels 1–8 |
| `Alt+F9` | Toggle mute on current channel |
| `Alt+F10` | Toggle solo on current channel |
| `Ctrl+Shift+M` | Unmute all channels (QoL) |

### Main Menu (`Esc`) & Confirmations
- Authentic 10-item ST3.2 menu: `File...`, `Play...`, `Miscellaneous...`, `Status (F9)`, `Settings (SF9)`, `View Order/Variables (F1)`, `View Patterns (F2)`, `View Instruments (F3)`, `View Instrument library (F4)`, and `Help (F10)`.
- Quick letter shortcuts remain active: `N` new, `L` load, `S` save, `W` save as, `E` export WAV, `Q` quit.
- Dirty-state (`Quit`/`New`/`Load`) and overwrite (`Save As`/`Export WAV`) prompts use `Yes`/`No` confirmation modals (`Enter`, `Y`/`N`, `Esc`).

### File Dialogs (`Ctrl+R`, `Ctrl+W`, `Ctrl+E`)
- `Up`/`Down`/`PgUp`/`PgDn`/`Home`/`End`: move selection
- `Enter`: open directory or select file
- `Backspace`: parent directory
- `R`: refresh directory
- `N`: filename prompt (Save As / Export WAV)
- `T`: direct path text prompt
- `Esc`: cancel

---

## 5. Screen-by-Screen Reference

### `F1` — Order List and Variables
Press `Tab` / `Shift+Tab` to cycle zones: **Orders**, **Channels**, **Globals**, and **Song**.
- **Orders**: `0–9` decimal pattern number, `+`/`-` (`++`/`--`), `Ins`/`Del` insert/delete order, `Enter`/`G` jump to pattern in `F2`, `S`/`s` speed, `T`/`t` tempo.
- **Channels** (32 channels): `Left`/`Right` switch map vs default pan, `+`/`-`/`Enter`/`Space` cycle mapping (`L1..L8`, `R1..R8`, `A1..A9`, `--`), `0–F` hex default pan (`defaultpan252`), `Del`/`.` clear.
- **Globals**: `+`/`-`/`Enter`/`Space` adjust/toggle `Tempo`, `Speed`, `GlobalVol`, `MasterVol`, `Vol0 Optimizations`, `Force Amiga Limits`, `Fast volumeslides`, `MOD edit mode`, `UltraClick-removal` (`16`/`24`/`32`), `Enable Stereo`; hex `0–F` direct entry on rows `0–3`.
- **Song**: type inline with `Backspace` (or `Ctrl+Shift+N` modal from any screen).

All non-structural `F1` edits patch the live engine immediately (changing `UltraClick` reloads).

### `F2` — Pattern Editor

#### Entry, Navigation & Modes
| Key | Action |
|---|---|
| QWERTY piano | Enter note (auto-fills active `Ins` and masked `Vol`/`Cmd`; auditions) |
| `1` | Note cut / AdLib note-off (`^^.`) |
| `.` | Clear field respecting edit mask |
| `A–Z` / `0–F` | Effect command / hex `Ins`, `Vol`, and `Info` entry |
| `,` | Toggle edit mask for current column (`Ins`/`Vol`/`Cmd`, `▲` markers) |
| `<` / `>` | Decrement / increment active instrument |
| `*` / `/` (or `F11`/`F12`) | Raise / lower base octave |
| `{` / `}` (or `Shift+[/]`) | Adjust global speed |
| `+` / `-` (or `[/]`, `Ctrl+Lt/Rt`) | Switch pattern (`Shift+`/`-`: `±4`) |
| `Alt+0..8` | Set cursor skip (affects `Up`/`Down`/`Backspace`) |
| `Up` / `Down` | Step by skip value (`Ctrl+Home`/`Ctrl+End` step by 1 row) |
| `Home` / `End` | 3-stage jump: `field -> row -> first/last channel` |
| `Backspace` | Step backward by skip (and polychannel channel) |
| `Tab` / `Shift+Tab` | Move to next / previous channel |
| `Enter` | Pick up note/ins/vol/cmd defaults from current cell |
| `4` / `8` | Audition note / entire row under cursor |
| `Ins` / `Del` | Insert / delete row (`Shift`: all channels; Chord mode: chord channels) |
| `Ctrl+Ins` / `Ctrl+D` / `Ctrl+Del` | Add / clone / delete pattern |
| `Ctrl+Enter` / `Ctrl+Backspace` | Store / restore pattern undo snapshot (auto-saved on area ops) |
| `Shift+Q..P`, `Shift+A..L` | Enter default note with instrument `1..19` |
| `Shift+Z..M` / `:` | Select Editing Chord `0..6` / disable Chord mode |
| `Alt+N` | Toggle Polychannel mode (`M` indicator) |
| `Alt+T` / `Alt+R` | Pin stationary channel (up to 4) / reset pinned channels |
| `Ctrl+1..9` / `Ctrl+0` / `Ctrl+B` | Beat bar spacing (`0` off; `Ctrl+B` prompt; sets `PgUp`/`PgDn` step) |

When `MOD edit mode` is enabled on `F1`, incompatible pattern cells are highlighted in red.

#### Area / Block Commands
| Key | Action |
|---|---|
| `Alt+D` | Quick `16`/`32`/`64` (`beat*4`) area select |
| `Alt+B` / `Alt+E` | Mark area begin / end |
| `Alt+L` | Mark whole channel (`2×`: whole pattern) |
| `Alt+U` | Unmark area (`2×`: empty clipboard) |
| `Alt+C` | Copy area to clipboard |
| `Alt+P` / `Alt+O` | Paste non-empty fields / overwrite verbatim (channel/pattern aligned) |
| `Alt+M` / `Alt+H` | Mix paste (fill empty fields) / overwrite notes & ins keeping vol/cmd |
| `Alt+Y` | Swap marked area with area at cursor |
| `2×Alt+Z` / `2×Alt+X` | Erase (Zap) area / erase command & infobyte from area |
| `Alt+Q` / `Alt+A` | Transpose area notes `+1` / `-1` semitone |
| `Alt+V` / `Alt+W` | Set area volume to default (`W`: notes only) |
| `Alt+S` | Set area instrument to default |
| `Alt+I` / `Alt+J` | Multiply area volumes by `3/2` / `2/3` |
| `Alt+F` / `Alt+G` | Double / halve area length |
| `Alt+K` | Linear volume slide across area |

### `F3` — Instrument List
32-row instrument list (`Name`, `Type`, `Vol`, `C4Spd`, `TM`, `T`) with an interactive right subwindow (`Tab` toggles list vs subwindow).
- **PCM samples**: green waveform preview with loop ticks, filename, `Loop` toggle, `Loop start`, `Loop end`, and `Cut sample at loop end` (`Space`/`Enter` or `Alt+L`).
- **OPL2/AdLib FM instruments**: 12-row Mod/Car bitfield editor with live `D00..D0B` display (public ST3.21 leaves drums `3–7` muted).
- **Keys**: type inline + `Backspace` in `Name` (auto-allocates empty slots) or subwindow `Filename:`; `Enter` open `F4` Library (returns to `F3` on load) or edit numeric field; `Shift+Enter` modal rename; `Ins` add slot; `Del`/`Alt+D` clear slot; `Ctrl+Del` delete slot & remap patterns; `a` (on `Type`) / `Ctrl+A` init AdLib melody; `Ctrl+L` open `F4` directly; `C4Spd` `+`/`-` (`2×`/`/2`, `Shift` `±50`), `*` reset `8363`, `/` tune from note; `T`/`Shift+T` audition/loop `C-4`, `.`/`Space` stop audition; `TM`/`T` piano audition (rotating ch `0..7` / ch `0`).
- **Tools & I/O**: `Alt+O` save `.smp`/`.s3i` with header, `Alt+W` save raw PCM, `Alt+M` maximize volume, `Alt+A` flip Amiga/PC signedness, `Alt+L` cut to loop end, `Alt+X` exchange slots (list only), `Alt+S` swap slots (remaps patterns), `Alt+V` sample text/ASCII dump (`Esc`/`Alt+V` close, `Alt+A` flip).

### `F4` — Instrument Library
Dual-pane 28-row file browser with `SCRS`, `SCRI`, and `WAV` header inspection.
- `Up`/`Down`/`PgUp`/`PgDn`/`Home`/`End`: navigate
- `Enter`: enter directory or load `.smp`/`.s3i`/`.wav` into target slot
- `Alt+G`: change directory prompt
- `Backspace`: parent directory; `R`: refresh
- `Left`/`Right`: change target instrument slot

### `F5` — InfoPage
Live playback monitor matching ST3.21's upper equalizers and 9 bottom viewers:
- `4` / `8` / `6`: set upper VU channel count to `4` / `8` / `16`
- `Up` / `Down`: adjust upper VU channel count (`4..16`)
- `PgUp` / `PgDn`: select bottom mode (`None`, `Track-5`, `Track-8`, `Track-18`, `ChannelScope`, `SOutputScope`, `NoteSpectrum`, `NoteDots8`, `Values`)
- `Ctrl+T` (global): cycle `Track-5 -> Track-8 -> Track-18`
- `Left` / `Right`: scroll visible channels
- `+` / `-`: seek playing order forward / backward
- `Home`: restart at order `0`
- `Alt+S`: toggle stereo live

Upper panel displays channel labels (dimmed with `*` when muted), segmented VU meters, live hex pan column, active instrument names (with red colon when sounding), and the mode selector. Header Row 8 reports `loop`, `order`, `pat`, `row`, and `played%`.

### `F9` — Status Screen
Shows song memory breakdown (`Patterns`, `Samples`, `Instruments`, `Song`, `S3M File`), live engine/audio status, active voices, and SDL output device selection (`1–8`).

### `Shift+F9` — Configuration
Use `Tab` / `Shift+Tab` to switch between:
- **Settings**: `Soundcard` (`GUS`/`SBPRO`/`Auto`), `Mix Rate`, `Buffer`, `Palette`, `Font` (thin/bold), `Win Scale` (`1x–3x`), audio device (`0` default, `1–8` device list).
- **Screen colors**: 13-color VGA RGB (`0..63`) palette editor (`0–9` decimal entry, `+`/`-` brightness, `[/]`/`Enter` channel adjust, `D` default palette).
- **Directories**: default `Instrument dir` and `Song directory` (type inline + `Backspace`, `Del` clear, `Enter` applies `Instrument dir` to `F4`).
- **Editing Chords**: 7 customizable chord slots (type chord name inline + `Backspace`, `Del` clear; note cols: `Enter` edit note, `+`/`-`/`Space` cycle note, `Del`/`.` clear).

Press `S` to save config INI, `R` to restore all defaults.

### `F10` — Context-Sensitive Quickhelp
Opens help matching the active screen across 6 pages (`Global`/`F5`/`Shift+F9`, `F1`, `F2` Effects, `F2` Keys 1, `F2` Keys 2, `F3`/`F4`). `PgUp`/`PgDn`/`Left`/`Right` browse all pages; `F10` cycles `F2` pages or closes; `Esc` returns.

---

## 6. S3M Effects Reference

| Effect | Description |
|---|---|
| `Axx` | Set speed to `xx` (default `06`) |
| `Bxx` | Jump to order `xx` (hex) |
| `Cxx` | Pattern break to row `xx` (decimal BCD) |
| `D0y` / `Dx0` | Volume slide down `y` / up `x` |
| `DFy` / `DxF` | Fine volume slide down `y` / up `x` (`DFF` slides up) |
| `Exx` / `Fxx` | Pitch slide down / up by `xx` (`00..DF`) |
| `EFx` / `FFx` | Fine pitch slide down / up by `x` |
| `EEx` / `FEx` | Extra-fine pitch slide down / up by `x` |
| `Gxx` | Tone portamento, speed `xx` |
| `Hxy` / `Uxx` | Vibrato / fine vibrato (speed `x`, depth `y`) |
| `Ixy` | Tremor (ontime `x`, offtime `y`) |
| `Jxy` | Arpeggio (semitones `x`, `y`, `0`) |
| `Kxy` | Dual: `H00` + `Dxy` |
| `Lxy` | Dual: `G00` + `Dxy` |
| `Oxx` | Set sample offset `xx00h` |
| `Qxy` | Retrig note every `y` ticks with volume change `x` |
| `Rxy` | Tremolo (speed `x`, depth `y`) |
| `S1x` / `S2x` | Glissando control / set finetune |
| `S3x` / `S4x` | Vibrato / tremolo waveform (`0–3`, `+4` hold) |
| `S8x` | Set channel pan (`0..F`) |
| `SBx` | Pattern loop (`x=0` start, `x>0` loop `x` times) |
| `SCx` / `SDx` | Note cut / note delay at tick `x` |
| `SEx` | Pattern delay for `x` rows |
| `Txx` | Set tempo (`20..FF`, default `7D`) |
| `Vxx` | Set global volume (`00..40`) |

---

## 7. Parity Testing & Legal

- **DOSBox-X screen captures**: `REF=/path/to/scrmt321 bash scripts/capture_st3_dosbox.sh` (add `--check` to verify tools only; writes gitignored captures to `reference/screenshots/`).
- **DOSBox audio parity harness**: `python3 -B scripts/parity_audio_dosbox.py --check && python3 -B scripts/parity_audio_dosbox.py --seconds 6` (compares `ST3.EXE` `-s5 -x` / `-s2 -x` output against `st3-clone --render-wav` across SB Pro, GUS, OPL2, effects, and `EXAMPLE.SMP`).
- **Legal**: original Scream Tracker 3 binaries, docs, and demo modules are reference-only and are never committed or redistributed. See [reference/README.md](../reference/README.md), [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md), and [LICENSE](../LICENSE).
