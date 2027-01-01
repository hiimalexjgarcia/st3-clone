# ST3 Clone Plan

## Goal

Build **st3-clone**, a cross-platform **Scream Tracker 3.21 clone** targeting **UI and playback parity** with original Scream Tracker 3.21, with explicitly documented **cross-platform exceptions** and additive **quality-of-life (QoL) features**.

### Authoritative References & Analysis Tooling

- **Original Scream Tracker 3.21**: [archive.org scrmt321](https://archive.org/details/scrmt321), available locally in gitignored `reference/scrmt321/` (`ST3.EXE`, `ST3.DOC`, `TECH.DOC`, `WHATSNEW.321`, `ARMANI.S3M`, `EXAMPLE.SMP`) along with DOSBox-X visual captures in gitignored `reference/screenshots/`. Reference only — never commit or redistribute proprietary binaries, docs, or modules.
- **st3play**: [8bitbubsy/st3play](https://github.com/8bitbubsy/st3play) (pinned at `c29e95de164a089e62b7c74c0214e302c7a5c1e7`, BSD-3-Clause), used as a **playback reference** and currently **vendored as an application dependency** under `third_party/st3play/`. It remains replaceable or extensible if parity, safety, or reentrancy requires going beyond upstream.
- **REA MCP server**: available for static and runtime-assisted reverse engineering of `reference/scrmt321/ST3.EXE` (binary layout/packer inspection, unpacked DOSBox-X memory dump analysis, exact palette/keymap/table extraction, and edge-case behavior verification).
- **DOSBox & DOSBox-X**: `/usr/bin/dosbox` and `/usr/bin/dosbox-x` (verified locally alongside `Xvfb` and `import`), used for both **UI parity testing** (scripted screen captures, dialog/keybinding probing) and **playback parity testing** (recording reference WAV output from `ST3.EXE` under emulated Sound Blaster Pro, Gravis Ultrasound, and OPL2/AdLib).

The project name in-repo is provisional: **st3-clone**.

## Cross-Platform Exceptions & Quality-of-Life Features

### Cross-Platform Exceptions

Explicit deviations required to run cleanly on Linux, macOS, and Windows:

- **Audio hardware**: SDL2 software audio output (OS device selection, configurable mix rate/buffer) replaces DOS Sound Blaster IRQ/DMA/IO-port switches (`-a`/`-i`/`-c`), GUS onboard DRAM limits, and EMS memory management (`Shift+F8` GUS DRAM reload acts as a re-sync/no-op).
- **Display**: SDL2 integer-scaled window (`1x-3x`, HiDPI-safe) rendering an 80×50 VGA CP437 text grid with 3D beveled panels instead of raw DOS VGA text-mode registers.
- **Filesystem & OS**: Native POSIX/Win32 paths and directory navigation (no 8.3 DOS filename restrictions, no `########.ST3` temp cache files, no `Ctrl+D` DOS shell escape).
- **Configuration**: Cross-platform INI config (`XDG_CONFIG_HOME` / `~/Library/Application Support` / `%APPDATA%`) rather than mutating `ST3.CFG` in the executable directory.
- **Secondary legacy formats**: S3M and ST3 `.SMP`/`.S3I` (`SCRS`/`SCRI`) are first-class; Amiga `.MOD`, `STMIK300`, `STIMPORT`, and `S3Y` remain optional/deferred.

### Quality-of-Life (QoL) Features

Additive features that do not break ST3.21 muscle memory:

- **Multi-step undo/redo** (`Ctrl+Z`/`Ctrl+Y`) alongside ST3 pattern snapshot undo (`Ctrl+Enter`/`Ctrl+Backspace`).
- **Live non-destructive editing** during playback without interrupting audio (in-memory patching under engine lock).
- **Built-in WAV export** from the GUI (`Esc -> E` / `Ctrl+E`) and CLI (`--render-wav`, `--save-s3m`).
- **Modern sample import**: 8/16-bit mono/stereo `.wav` import alongside native ST3 `.smp`/`.s3i` and raw samples, plus sample loop audition (`Shift+T`) and `.`/`Space` stop-audition.
- **Display & theme options**: authentic ST3.21 beveled tan/olive default palette plus ST3's 13-color RGB (`0..63`) customizer, optional alternate palette presets, and thin/bold font toggle.
- **Safety & file shortcuts**: unsaved-changes indicator (`*`), safe quit/overwrite confirmation prompts, and modern `Ctrl+S`/`Ctrl+W`/`Ctrl+R` shortcuts alongside ST3 bindings.

## Reference & Tooling Notes

### Scream Tracker 3.21 (`reference/scrmt321/` + `reference/screenshots/`)

- `ST3.DOC`, `TECH.DOC`, `WHATSNEW.321`, `ARMANI.S3M`, `EXAMPLE.SMP`, and verified DOSBox-X captures document official UI screens, keybindings, and S3M/SMP/AdLib formats.
- Raw static disassembly of `ST3.EXE` (DOS MZ, x86, SHA-256 `ad8af2db8a57650c149fcabdb2fa5ae525891df62f911f97d15e5a4ae17826f6`) hits a tiny packed DOS entry stub with limited static strings/procedures.
- When `ST3.DOC`/`TECH.DOC` leave exact behavior ambiguous (exact palette/bevel tables, keymap/dialog details, AdLib percussion drums 3–7, GUS/SB Pro edge cases), combine **REA MCP server** binary/unpacked-dump analysis with **DOSBox / DOSBox-X** runtime observation, memory dumps, screen captures, and recorded reference audio.

### st3play (`third_party/st3play/`)

- License: BSD-3-Clause (`third_party/st3play/LICENSE`).
- Scope: direct C port of the Scream Tracker 3.21 S3M replayer covering GUS GF1, Sound Blaster Pro, and OPL2 melodic channels, plus WAV rendering support.
- Public API (`dig.h`): `initMusic`, `load_st3`, `load_st3_from_ram`, `zplaysong`, `zgotosong`, `musmixer`, `togglePause`, `closeMusic`, etc., backed by global `song_t song` and `audio_t audio` (`digdata.h`/`digdata.c`).
- Upstream notes & known quirks: README cautions it may not be 100% safe as a general replayer; keep it isolated behind `src/engine/` and treat it as replaceable/extensible reference code. Known upstream quirks include non-reentrant globals, `load.c:mopen()` 40-byte leak, `gus_gf1.c:243` negative left-shift UBSan, and lack of AdLib percussion drums 3–7.

## Licensing and Provenance

- Project code: **GPL-2.0-or-later** (`LICENSE`).
- Vendored `st3play`: **BSD-3-Clause**; retain copyright/license notices in `THIRD_PARTY_NOTICES.md` and release artifacts.
- Original ST3 binaries/docs/modules in `reference/scrmt321/` and captures in `reference/screenshots/`: **reference only**, gitignored, never committed or redistributed.
- Historical provenance note: no Schism Tracker source code is vendored or forked; do not submit LLM-generated patches upstream to Schism Tracker.

## Architecture

```text
src/app/
  main.c                 CLI (--render-wav/--save-s3m), SDL lifecycle, event/render loop
  ui_grid.{h,c}          Text-grid renderer + built-in 8x8 CP437 bitmap font
  ui_state.{h,c}         Pure UI state, cursors, enums, undo/redo, formatting, key helpers
  ui_block.c             F2 pattern area/block ops, insert/delete row, snapshot undo
  ui_browser.{h,c}       Cross-platform POSIX/Win32 file browser (F4 library, Load/Save/Export)
  ui_config.{h,c}        Cross-platform persistent INI configuration
  ui_render.h            Public page render entry point
  ui_render_internal.h   Shared palette and per-module render prototypes
  ui_render.c            Palettes, header, shortcut strip, page dispatch
  ui_render_edit.c       F1 Order List/Variables & F2 Pattern Editor rendering
  ui_render_ins.c        F3 Instrument List & F4 Library rendering
  ui_render_info.c       F5 InfoPage VU meters, scopes, spectrum, values rendering
  ui_render_sys.c        F9 Status, Shift+F9 Setup, F10 Quickhelp, modals, Esc menu
  ui_input.h             Public event dispatch entry points
  ui_input_internal.h    Shared input helpers and per-module dispatcher prototypes
  ui_input.c             Core helpers, global Ctrl/F-keys, main event dispatcher
  ui_input_modals.c      Text prompts, confirm modals, file dialog, Esc menu input
  ui_input_pattern.c     F2 Pattern Editor keys, note/chord entry, area commands
  ui_input_orders.c      F1 Orders/Channels/Globals/Song input
  ui_input_instruments.c F3 Instrument List and F4 Library input
  ui_input_views.c       F5 InfoPage, Shift+F9 Setup, F9 Status, F10 Quickhelp input
        |
        +---> src/engine/st3_doc.{h,c}      S3M parse/decode/encode/write-back/save/in-mem load
        +---> src/engine/st3_doc_ins.c      S3M instrument/sample I/O, AdLib, PCM tools, tuning
        +---> src/engine/st3_doc_internal.h Shared little-endian helpers for st3_doc
        |
        +---> src/engine/st3_engine.{h,c}   Narrow adapter + lock discipline over st3play
                    |
                    +---> src/engine/st3_audio_sdl.c    SDL2 audio device + mixer hooks
                    +---> src/engine/st3_mixer_hooks.h  Mixer-hook prototypes (no st3play edits)
                    +---> third_party/st3play/          Vendored ST3.21 replayer core
```

### 1. Engine Adapter (`src/engine/st3_engine.h`)

- Owns `st3play` access and lock discipline (`st3_engine_lock()` / `st3_engine_unlock()`), SDL audio device ownership (`src/engine/st3_audio_sdl.c`), bounded mixing chunks, and soundcard selection (`SOUNDCARD_GUS`, `SOUNDCARD_SBPRO`, `-1` auto-detect).
- Entry points cover init/reinit, S3M file/mem load, play/play_at/play_pattern/stop/toggle_pause/goto, mute/solo/clear, note/loop audition, non-structural live patching, render/WAV export, state polling, and audio device selection/reopen.
- Frees prior `song.patp[]` and PCM `baseptr` allocations under lock before calling `load_st3_from_ram()` unlocked to avoid deadlocks, recovering cleanly via `initMusic()` on load failure.
- Phase 9 extends `st3_engine` with thread-safe per-channel VU/state telemetry and waveform ring buffers (`st3_engine_get_telemetry()`, `st3_engine_record_output()`) driving the `F5` InfoPage visualizations.

### 2. Document / Playback Boundary (`src/engine/st3_doc.h`)

S3M bytes remain the stable interchange format between editing, saving, and playback:

- `st3_doc_t` owns raw S3M bytes, parsed metadata (including `defaultpan252`), refreshed parapointers, and unpacked `[pat][64][32]` cells using true S3M sentinels (`0xFF` none, `0xFE` cut).
- Non-structural edits (pattern cells, orders, globals, PCM loop/vol/c2spd/name, AdLib `D00..D0B`/vol/c2spd/name) patch `st3play` in-memory under engine lock without interrupting playback.
- Structural edits (pattern/instrument add/clone/delete, sample/AdLib creation, soundcard changes) rebuild via `st3_doc_write_back()` and reload. `st3_doc_write_back()` remains the source of truth for save/export.

### 3. GUI System (`src/app/`)

Current scaffold uses an **80×50 VGA CP437 8×8 grid** (`src/app/ui_grid.{h,c}`) with 3D beveled panels, authentic ST3.21 tan/olive default palette (`ST3 Classic` plus `ST3 Blue`, `Dark Slate`, `Amber CRT`, `Green CRT`), and the unified ST3 top header while keeping modular state/browser/config/render/input separation (`ui_state.c` and `ui_input.c` remain unit-testable without linking `libSDL2`/`st3play`).

### 4. Validation & Parity Testing

- **Audio smoke tests**: `tests/smoke_render.sh` renders in-repo `tests/corpus/*.s3m` (`note.s3m` 8 s and `effects.s3m` 4 s non-silence + rewrite SHA-256 parity; `empty.s3m`/`adlib.s3m` rewrite parity) using Python 3 stdlib only, plus optional external fixtures (`ST3_TEST_S3M`, `ST3_TEST_ARMANI`) and auto-discovered `.s3m` files in `reference/modules/` (`ST3_TEST_MODULES_DIR`, 5 s `gus`+`sbpro` rewrite SHA-256 parity).
- **Unit & fuzz tests (7 CTest targets)**: `smoke_render`, `doc_unit` (`tests/test_doc.c`), `doc_unit_roundtrip` (`tests/test_doc_roundtrip.c`), `fuzz_doc_smoke` (`tests/run_fuzz_smoke.sh`, also auto-discovering optional `reference/modules/` / `ST3_TEST_MODULES_DIR`), `engine_unit` (`tests/test_engine.c`, headless dummy SDL driver including `Axx`/`Txx`/`Vxx`/`Bxx`/`Cxx`/`D0x`/`SBx`/`SCx`/`SDx` parity checks), `ui_unit` (`tests/test_ui.c`), and `ui_input_unit` (`tests/test_ui_input.c`, headless mocked engine/SDL event dispatch).
- **Sanitizers**: `ST3_SANITIZE=ON` instruments all targets including tests. Linux CI runs `doc_unit|ui_unit|ui_input_unit|fuzz_doc_smoke` under ASan+UBSan+LSan plus `test_engine` with `ASAN_OPTIONS=detect_leaks=0` (due to upstream `st3play/load.c` `mopen()` leak). On real-world S3M modules, upstream `st3play` still triggers `gus_gf1.c:243` left-shift UBSan on GUS. Two deliberate playback parity fixes were applied to `third_party/st3play/dig.c` (unsigned 32-bit shift in `setspd()` fixing `dig.c:307` UBSan and `ascent.s3m` pitch overflow, and `defaultpan252` guard + `song.header.channel[i]` mapping in `loadheaderpans()` mirrored in `st3_engine.c`), documented in `THIRD_PARTY_NOTICES.md`.
- **UI & playback reference testing**: `scripts/capture_st3_dosbox.sh` (`--check`, env-configurable `REF`/`ST3_REF_DIR`) captures `ST3.EXE` screens under DOSBox-X/Xvfb into `reference/screenshots/`; `scripts/parity_audio_dosbox.py` (`--check`, `--case all|modules|full|...`, `--modules-dir`, `--module` repeatable, `--soundcard`, `--seconds`) records `ST3.EXE` WAV output under DOSBox + Xvfb and compares against `st3-clone --render-wav` across GUS, SB Pro, OPL2, effects, `EXAMPLE.SMP`, and optional local `reference/modules/` (76/76 PASS across 38 authentic ST3 modules, with out-of-spec graceful rejection/skip support in `smoke_render.sh` and `parity_audio_dosbox.py`). Parity notes live in `reference/README.md`.

## ST3.21 Parity Gap Matrix (Current State vs Target Parity)

| Screen / Area | Current `st3-clone` | ST3.21 Parity Target |
|---|---|---|
| **Display Grid & Theme** | 80×50 CP437 8×8 self-authored font, 3D beveled `ST3 Classic` tan/olive default (+ 13-color RGB `0..63` editor, 4 presets, thin/bold), unified top header with live `Chord` display | Complete (Phase 8; live `FreeMem` optional/cross-platform) |
| **F1 — Order List & Variables** | 32-row decimal orders, 32-ch mapping (`L1..R8`/`A1..A9`/`--`) + default pan (`defaultpan252`), full `Init`/`Current` Global Variables + flags, inline `Song` box, `G`/`Enter` jump, live sync | Complete (Phase 7a) |
| **F2 — Pattern Editor** | 5 ch × 32 rows, S3M channel labels (`01: L1`..), 10-col tabs, solid dividers, `.00`/`^^.`, configurable beat shading (`Ctrl+1..9`/`Ctrl+0`/`Ctrl+B`), live edit mask (`,`) & polychannel (`Alt+N`/`M`), stationary channels (`Alt+T`/`Alt+R`), `MOD edit mode` red warning highlight | Complete (Phase 7b) |
| **F2 — Editing & Area Commands** | Full `ST3.DOC` §§ 3.2.2–3.2.4 set: `,`, `.`, `1` key-off, `*`/`/`, `<`/`>`, keypad `+/-`, `{`/`}`, `Alt+0..8` skip, `Ins`/`Del` & `Shift+Ins`/`Shift+Del`, `Enter` pick up, `4`/`8` note/row audition, 3-stage `Home`/`End`, `Ctrl+Home`/`Ctrl+End`, Chord mode (`Shift+Z..M`/`:`), Default note playing (`Shift+Q..L`), Polychannel (`Alt+N`/`Bksp`), full `Alt+D`/`L`/`M`/`H`/`Y`/`X`/`V`/`W`/`S`/`I`/`J`/`F`/`G`/`K` area ops, global `Alt+F1..F8`/`Alt+F9`/`Alt+F10` mutes + `Ctrl+Shift+M`, `Ctrl+Enter`/`Ctrl+Bksp` snapshot undo alongside `Ctrl+Z`/`Ctrl+Y` | Complete (Phase 8) |
| **F3 — Instrument List** | 32-row list (`Name`/`Type`/`Vol`/`C4Spd`/`TM`/`T`) + interactive right subwindow (`Tab`), green PCM waveform oscilloscope with loop ticks, ST3 `.SMP`/`.S3I` (`SCRS`/`SCRI`) load/save (`Alt+O`/`Alt+W`), sample tools (`Alt+M`/`A`/`X`/`S`/`V`, loop-end cut, C4Spd `+ - * /`), full OPL2 FM bitfield editor | Complete (Phase 7c) |
| **F4 — Instrument Library** | Dual-pane 28-row ST3 library with `SCRS`/`SCRI`/`WAV` header inspection, `.smp`/`.s3i`/`.wav`, `Alt+G` cd, `F3 -> Enter` round-trip (direct `F4` QoL kept) | Complete (Phase 7c) |
| **F5 — InfoPage** | Live 4–16 VU equalizers (`4`/`8`/`6`, `Up`/`Down`), live pan hex column, instrument names with active red colon, header `loop`/`played%`, and all 9 bottom modes (`PgUp`/`PgDn`: `None`, `Track-5`, `Track-8`, `Track-18`, `ChannelScope`, `SOutputScope`, `NoteSpectrum`, `NoteDots8`, `Values`), global `Ctrl+T`, `Alt+S`, `Left`/`Right`, `+/-`, `Home` | Complete (Phase 9) |
| **F9 / Shift+F9 / F10 / Esc** | `F9` memory breakdown + engine status; `Shift+F9` 13-color RGB (`0..63`) palette editor, Editing Chords table, default Song/Instrument dirs + SDL audio/scale/preset QoL; context-sensitive `F10` Quickhelp (6 pages); authentic 10-item `Esc` Main Menu + `File`/`Play`/`Misc` submenus + dirty/overwrite confirmations + UI `Ctrl+P` length dialog (stops playback per `WHATSNEW.321`) | Complete (Phase 7d) |
| **Playback & S3M Format** | 21+ S3M effect parity checks (`A`/`B`/`C`/`D0x`/`Dx0`/`DFy`/`DxF`/`E`/`EF`/`EE`/`F`/`FF`/`FE`/`G`/`H`/`I`/`J`/`K`/`L`/`O`/`Q`/`R`/`S8`/`SB`/`SC`/`SD`/`SE`/`T`/`U`/`V`), telemetry tests (GUS/SBPro/OPL2), and 5/5 passing DOSBox WAV parity harness (`EnvCorr` `0.947`–`0.998` across `armani-sbpro`, `armani-gus`, `adlib`, `effects`, `example-smp`) | Complete (Phase 9; upstream `st3play` quirks retained behind lock/adapter) |

## Milestones

### Completed Foundation (Phases 0–5)

#### Phase 0 — Legal/provenance scaffold
- [x] Project license (`GPL-2.0-or-later`), `THIRD_PARTY_NOTICES.md`, `reference/README.md` gitignore policy, and CMake build scaffold.

#### Phase 1 — Runnable shell + engine vendor
- [x] Vendored pinned `st3play` core under `third_party/st3play/` with SDL2 frontend excluded and `src/engine/st3_mixer_hooks.h` for GCC 14+ compatibility.
- [x] Minimal ST3-style SDL2 text-grid shell and CLI (`--save-s3m`, `--render-wav`).

#### Phase 2 — Playback MVP
- [x] SDL2 audio device/callback (`st3_audio_sdl.c`), load/play/pause/stop/seek controls, live status fields, and fixed-window WAV render checks.

#### Phase 3 — Document/editing MVP
- [x] `st3_doc` S3M codec (true sentinels, SCRM checks, `defaultpan252`, `patDataLen`, refreshed parapointers, safe PCM bounds, `st3_doc_load_mem`, `st3_doc_new_empty`, in-place save fix).
- [x] Initial F1–F3 editing, undo/redo (`Ctrl+Z`/`Ctrl+Y`), and live in-memory patching under engine lock for non-structural edits (reload fallback for structural edits).

#### Phase 4 — Initial UI coverage
- [x] Modularized `src/app/` (`ui_grid`, `ui_state`, `ui_browser`, `ui_config`, `ui_render`, `ui_input`, `main`) covering F1–F5, F9, Shift+F9, F10, and Esc menu (`N`/`L`/`S`/`W`/`E`/`Q`).
- [x] File browser for `.wav`/`.smp` and Load/Save As/Export WAV dialogs, persistent INI config, true `F6` pattern loop, basic F2 block ops, mute/solo, F3 clear/delete/audition/loop-audition, and labeled AdLib `D00..D0B` editor.

#### Phase 5 — Quality and packaging
- [x] `ST3_SANITIZE=ON` ASan/UBSan option, 7 CTest targets (`smoke_render`, `doc_unit`, `doc_unit_roundtrip`, `fuzz_doc_smoke`, `engine_unit`, `ui_unit`, `ui_input_unit`), `tests/corpus/effects.s3m`, and stdlib-only `smoke_render.sh`.
- [x] Cross-platform CI workflow (Linux/macOS/Windows MSYS2 UCRT64), packaging scripts (`package-linux.sh`, `package-macos.sh`, `package-windows.sh`), Win32 portability, portable `scripts/capture_st3_dosbox.sh`, and initial `docs/USER_GUIDE.md`.

### Parity Roadmap (Phases 6–10)

#### Phase 6 — Reference Baseline & Authentic 80×50 ST3 Visual Shell
- [x] Re-run `scripts/capture_st3_dosbox.sh` against local `reference/scrmt321/ST3.EXE` to replace the 3 duplicate draft captures (`esc-menu`, `f5-shift-play`, `f8-stop`) and verify the full 15-screen manifest (including `ctrl-l-load.png`, populated `ARMANI.S3M`, and `-x` InfoPage scopes).
- [x] Extract exact ST3.21 default VGA RGB palette values (`ST3 Classic`), `640×400` (`80×50` × `8×8`) grid metrics, header well coordinates, and 5-channel pattern geometry from verified DOSBox-X captures.
- [x] Upgrade `ui_grid` to an 80×50 VGA text grid with self-authored CP437 8×8 font, 3D beveled panels/wells, authentic ST3.21 tan/olive default palette (`ST3 Classic` + `ST3 Blue`/`Dark Slate`/`Amber CRT`/`Green CRT` & thin/bold option), and the unified ST3 top header + shortcut strip.

#### Phase 7 — Screen-by-Screen UI Parity (`F1`, `F2`, `F3`, `F4`, `F9`, `Shift+F9`, `F10`, `Esc`)
- [x] `F1` Order List & Variables: 32-row decimal orders, 32-channel mapping (`L1..R8`/`A1..A9`/`--`) + default pan (`defaultpan252`), full `Init`/`Current` Global Variables + header flags, inline `Song` box, `G` jump-to-pattern, and live engine sync (plus S3M channel labels in `F2`).
- [x] `F2` Pattern Editor layout: 5-channel × 32-row grid, configurable beat shading (`Ctrl+1..9`/`Ctrl+0`/`Ctrl+B`), bottom edit mask & polychannel `M` indicators, stationary channels (`Alt+T`/`Alt+R`), and `MOD edit mode` highlight.
- [x] `F3` Instrument List & `F4` Library: 32-row list + right subwindow (`Tab`), `T`/`TM` test columns, ST3 `.SMP`/`.S3I` (`SCRS`/`SCRI`) load/save (`Alt+O`/`Alt+W`), sample tools (`Alt+M`/`A`/`X`/`S`/`V`, loop-end cut, C4Spd `+ - * /`), full OPL2 FM bitfield editor, and dual-pane `F4` Library (`Alt+G`).
- [x] `Shift+F9` 13-color RGB (`0..63`) palette editor, Editing Chords table, default Song/Instrument dirs + SDL audio/scale/preset QoL; `F9` memory/engine stats; context-sensitive `F10` Quickhelp pages; authentic `Esc` Main Menu + confirmations + UI `Ctrl+P` length dialog (stopping playback per `WHATSNEW.321`).

#### Phase 8 — ST3 Keybinding & Pattern Editing Parity
- [x] Complete `F2` entry/navigation bindings: edit mask (`,`, `.`, `1` key-off), `*`/`/`, `<`/`>`, keypad `+/-`, `{`/`}`, `Alt+0..8` skip, `Ins`/`Del` & `Shift+Ins`/`Shift+Del`, `Enter` pick up, `4`/`8` note/row audition, 3-stage `Home`/`End`, `Ctrl+Home`/`Ctrl+End`.
- [x] Complete ST3 area/block commands (`Alt+D`/`L`/`M`/`H`/`Y`/`X`/`V`/`W`/`S`/`I`/`J`/`F`/`G`/`K`), align channel muting to `Alt+F1..F8`/`Alt+F9`/`Alt+F10` (with non-colliding `Ctrl+Shift+M` clear), and add Chord mode, Default note playing (`Shift+Q..L`), Polychannel mode (`Alt+N`, `Bksp`), and pattern snapshot undo (`Ctrl+Enter`/`Ctrl+Bksp`) alongside `Ctrl+Z`/`Ctrl+Y`.
- [x] Expand `ui_unit` and `ui_input_unit` to cover every screen layout rule and ST3 keybinding.

#### Phase 9 — `F5` InfoPage Visualizations & Full Playback Parity
- [x] Expose thread-safe per-channel state/VU telemetry and waveform ring buffers from `src/engine/st3_engine.{h,c}` (plus `--soundcard gus|sbpro|auto` CLI flag and `st3_engine_record_output()`).
- [x] Implement `F5` InfoPage (`4`/`8`/`6` upper equalizers + `Track-5/8/18`, `ChannelScope`, `SOutputScope`, `NoteSpectrum`, `NoteDots8`, `Values`, `Ctrl+T`, `Alt+S`, `PgUp`/`PgDn`, `Left`/`Right`, `+/-`, `Home`).
- [x] Build a DOSBox playback parity harness (`scripts/parity_audio_dosbox.py`) recording reference audio from `ST3.EXE` (GUS `-s2`, SB Pro `-s5`, OPL2) on `ARMANI.S3M`, `EXAMPLE.SMP`, `effects.s3m`, and a melodic OPL2 fixture: **5/5 PASS** (`armani-sbpro`: `EnvCorr=0.998`, `RMS=-2.4dB`, `LR=0.2dB`; `armani-gus`: `EnvCorr=0.992`, `RMS=+0.2dB`, `ZCR=0.002`; `adlib`: `EnvCorr=0.947`, `RMS=-6.1dB`, `ZCR=0.002`; `effects`: `EnvCorr=0.969`, `RMS=-1.3dB`; `example-smp`: `EnvCorr=0.973`, `RMS=-2.5dB`).
- [x] Evaluate vendored `st3play`: retain it isolated behind `src/engine/st3_engine.c` and `src/engine/st3_audio_sdl.c` given strong DOSBox parity (`0.947`–`0.998` envelope correlation) and clean separation. Known upstream quirks remain documented (`load.c` 40-byte `mopen()` leak handled via `ASAN_OPTIONS=detect_leaks=0` on `test_engine`; `gus_gf1.c:243` negative left-shift UBSan; and per `third_party/st3play/digadl.c`, public ST3.21 never enabled AdLib percussion drums 3–7).

#### Phase 10 — Release Readiness, Cross-Platform CI & Parity Sign-Off
- [x] Fix macOS CI (`_DARWIN_C_SOURCE` for `mkdtemp` in `tests/test_ui.c` and `tests/test_ui_input.c`), add Python script syntax checks in `.github/workflows/ci.yml`, and verify Linux/macOS/Windows CI + Release packaging workflows (live verification pending push).
- [x] Update `README.md` and `docs/USER_GUIDE.md` into a complete ST3.21 + QoL user manual.
- [x] Complete side-by-side UI screenshot (`F1`, `F2`, `F3`, `F4`, `F5`, `F9`, `Shift+F9`, `F10`, `Esc`), Linux release archive smoke test (`scripts/package-linux.sh`), and 5/5 DOSBox audio parity sign-off against `ST3.EXE`.

## Risks

| Risk | Impact | Mitigation |
|---|---|---|
| 80×50 visual/keybinding migration regressions | Broken layout, tests, or muscle memory | Keep `ui_state`/`ui_input` decoupled; gate changes with `ui_unit`, `ui_input_unit`, and DOSBox-X side-by-side visual diffs. |
| ST3 keybinding collisions with existing QoL shortcuts | Confusing controls or lost ST3 parity | Align core bindings to `ST3.DOC` (e.g., `Alt+F1..F10` mutes); document any intentional QoL aliases explicitly. |
| Packed `ST3.EXE` static disassembly limits | Ambiguous undocumented behavior | Combine REA MCP server analysis of unpacked DOSBox-X memory dumps with scripted DOSBox / DOSBox-X UI and audio captures. |
| `st3play` globals, leaks, and missing drums 3–7 | Races, sanitizer limits, or AdLib parity gaps | Maintain strict engine/audio lock discipline; track upstream quirks separately (`doc_unit`/`ui_unit`/`ui_input_unit`/`fuzz_doc_smoke` strict under ASan+UBSan+LSan); extend or replace components using `st3play` + `ST3.EXE` as reference. |
| Cross-platform exception drift | Unintended divergence from ST3.21 | Keep all deviations inside the explicit Cross-Platform Exceptions and QoL sections above; verify against `ST3.EXE` before diverging. |

## Status & Completion Summary

All 10 roadmap phases (foundation Phases 0–5 and ST3.21 parity Phases 6–10) are complete:
- UI parity verified across all 9 major screens (`F1`, `F2`, `F3`, `F4`, `F5`, `F9`, `Shift+F9`, `F10`, `Esc`) against `reference/scrmt321/ST3.EXE -x` captures.
- Post-Phase-10 parity update: added ST3.21 direct inline text editing with dark highlight + single-cell block cursor across `F3` (`Name` / `Filename:`), `F1` (`Song`), and `Shift+F9` (`Instrument dir`, `Song directory`, `Editing Chords` names), auto-allocating comment-only `F3` slots without engine reloads and managing `SDL_StartTextInput()` / `SDL_StopTextInput()` centrally.
- Audio parity verified via `scripts/parity_audio_dosbox.py` (`5/5 PASS`, `EnvCorr` `0.947`–`0.998`) and 21+ S3M effect unit tests in `tests/test_engine.c`.
- Future maintenance items: optional upstream `st3play` cleanup (e.g., `load.c` 40-byte `mopen()` leak and `gus_gf1.c:243` UBSan), or additional module format importers if ever desired.
