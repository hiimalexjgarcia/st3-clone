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
  main.c            CLI (--render-wav/--save-s3m), SDL lifecycle, event/render loop
  ui_grid.{h,c}     Text-grid renderer + built-in bitmap font (upgrading 80x25 -> 80x50 CP437)
  ui_state.{h,c}    Pure UI state, cursors, undo/redo, cell formatting, key helpers
  ui_browser.{h,c}  Cross-platform POSIX/Win32 file browser (F4 library, Load/Save/Export)
  ui_config.{h,c}   Cross-platform persistent INI configuration
  ui_render.{h,c}   Page views (F1-F5, F9, Shift+F9, F10), status/footer, Esc menu
  ui_input.{h,c}    SDL_TEXTINPUT prompts, key dispatch, edit/patch/reload/save wiring
        |
        +---> src/engine/st3_doc.{h,c}      S3M parse/decode/encode/write-back/save/in-mem load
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
- Phase 9 will extend `st3_engine` with thread-safe per-channel VU/state telemetry and waveform ring buffers to drive the `F5` InfoPage visualizations.

### 2. Document / Playback Boundary (`src/engine/st3_doc.h`)

S3M bytes remain the stable interchange format between editing, saving, and playback:

- `st3_doc_t` owns raw S3M bytes, parsed metadata (including `defaultpan252`), refreshed parapointers, and unpacked `[pat][64][32]` cells using true S3M sentinels (`0xFF` none, `0xFE` cut).
- Non-structural edits (pattern cells, orders, globals, PCM loop/vol/c2spd/name, AdLib `D00..D0B`/vol/c2spd/name) patch `st3play` in-memory under engine lock without interrupting playback.
- Structural edits (pattern/instrument add/clone/delete, sample/AdLib creation, soundcard changes) rebuild via `st3_doc_write_back()` and reload. `st3_doc_write_back()` remains the source of truth for save/export.

### 3. GUI System (`src/app/`)

Current scaffold uses an 80×25 5×7 SDL2 character grid with modular state/browser/config/render/input separation (`ui_state.c` and `ui_input.c` remain unit-testable without linking `libSDL2`/`st3play`). Phase 6 upgrades `ui_grid` to an authentic **80×50 VGA CP437 8×8 grid** with 3D beveled panels, ST3.21 tan/olive default palette, and the unified ST3 top header while keeping all cross-platform QoL features.

### 4. Validation & Parity Testing

- **Audio smoke tests**: `tests/smoke_render.sh` renders in-repo `tests/corpus/*.s3m` (`note.s3m` 8 s and `effects.s3m` 4 s non-silence + rewrite SHA-256 parity; `empty.s3m`/`adlib.s3m` rewrite parity) using Python 3 stdlib only, plus optional external fixtures (`ST3_TEST_S3M`, `ST3_TEST_ARMANI`).
- **Unit & fuzz tests (7 CTest targets)**: `smoke_render`, `doc_unit` (`tests/test_doc.c`), `doc_unit_roundtrip` (`tests/test_doc_roundtrip.c`), `fuzz_doc_smoke` (`tests/run_fuzz_smoke.sh`), `engine_unit` (`tests/test_engine.c`, headless dummy SDL driver including `Axx`/`Txx`/`Vxx`/`Bxx`/`Cxx`/`D0x`/`SBx`/`SCx`/`SDx` parity checks), `ui_unit` (`tests/test_ui.c`), and `ui_input_unit` (`tests/test_ui_input.c`, headless mocked engine/SDL event dispatch).
- **Sanitizers**: `ST3_SANITIZE=ON` instruments all targets including tests. Linux CI runs `doc_unit|ui_unit|ui_input_unit|fuzz_doc_smoke` under ASan+UBSan+LSan plus `test_engine` with `ASAN_OPTIONS=detect_leaks=0` (due to upstream `st3play/load.c` `mopen()` leak).
- **UI & playback reference testing**: `scripts/capture_st3_dosbox.sh` (`--check`, env-configurable `REF`/`ST3_REF_DIR`) captures `ST3.EXE` screens under DOSBox-X/Xvfb into `reference/screenshots/`; parity notes live in `reference/README.md`. Phase 9 adds a DOSBox / DOSBox-X WAV capture harness comparing `st3-clone` audio output against `ST3.EXE` across GUS, SB Pro, and OPL2.

## ST3.21 Parity Gap Matrix (Current State vs Target Parity)

| Screen / Area | Current `st3-clone` | ST3.21 Parity Target |
|---|---|---|
| **Display Grid & Theme** | 80×25, built-in 5×7 font, ST3 Blue default + 3 presets | 80×50 CP437 8×8 font, 3D beveled tan/olive default palette (preserving presets & thin/bold option), unified top header (`Song`/`Instrument`/`Order`/`Pattern`/`Row`/`Channel`/`File`/`Chord`/`C.Tempo`/`C.Speed`/`Baseoctave`, memory readout, 3-line shortcut strip) |
| **F1 — Order List & Variables** | Order list + 3 globals (`speed`/`tempo`/`global_vol`) | 32-row orders, 32 channel mappings (`L1..R8`, `A1..A9`, `--`) + per-channel default pan (`defaultpan252`), full `Init`/`Current` Global Variables (`Tempo`, `Speed`, `GlobalVol`, `MasterVol`, `Vol0 Optimizations`, `Force Amiga Limits`, `Fast volumeslides`, `MOD edit mode`, `UltraClick-removal`, `Enable Stereo`), inline `Song` box, `G` jump-to-pattern |
| **F2 — Pattern Editor** | 4 ch × 15 rows, 13-char cells, mute marker `*` | 5 ch (`01: L1`..`05: L3`) × 32 rows, configurable beat shading (`Ctrl+1..9`/`Ctrl+B`), bottom edit mask (`^^^ ^^`) & polychannel `M`, stationary channels (`Alt+T`/`Alt+R`), `MOD edit mode` red warning highlight |
| **F2 — Editing & Area Commands** | Basic QWERTY notes, `.`, `A-Z`, `[/]`, 9 block ops, `Alt+M/S/0` mute/solo | Full `ST3.DOC` §§ 3.2.2–3.2.4 set: `,`, `.`, `1` key-off, `*`/`/`, `<`/`>`, keypad `+/-`, `{`/`}`, `Alt+0..8` skip, `Ins`/`Del` & `Shift+Ins`/`Shift+Del`, `Enter` pick up, `4`/`8` note/row audition, 3-stage `Home`/`End`, `Ctrl+Home`/`Ctrl+End`, Chord mode, Default note playing (`Shift+Q..L`), Polychannel (`Alt+N`/`Bksp`), full `Alt+D`/`L`/`M`/`H`/`Y`/`X`/`V`/`W`/`S`/`I`/`J`/`F`/`G`/`K` area ops, `Alt+F1..F8`/`Alt+F9`/`Alt+F10` mutes, `Ctrl+Enter`/`Ctrl+Bksp` pattern snapshot undo alongside `Ctrl+Z`/`Ctrl+Y` |
| **F3 — Instrument List** | 10-row list + bottom PCM/AdLib editor, `Ins`/`Del`/`Ctrl+Del`/`Ctrl+A`/`Ctrl+L`/`T`/`Shift+T`/`.` | 32-row list + right subwindow (`Tab`), `T`/`TM` test columns, ST3 `.SMP`/`.S3I` (`SCRS`/`SCRI`) save (`Alt+O`/`Alt+W`), sample tools (`Alt+M` maximize, `Alt+A` flip, `Alt+X`/`Alt+S` exchange/swap, `Alt+V` text view, cut at loop end, C4Spd `+ - * /`), full OPL2 FM bitfield editor |
| **F4 — Instrument Library** | Full-page `.wav`/`.smp` POSIX/Win32 browser | Dual-pane ST3 library with `SCRS`/`SCRI` header inspection, `Alt+G` cd, `F3 -> Enter`/`F4` workflow (keeping direct `F4` as QoL) |
| **F5 — InfoPage** | Static module metadata | Live 4/8/16 VU equalizers (`4`/`8`/`6`, `Up`/`Down`) + bottom modes (`PgUp`/`PgDn`: `None`, `Track-5`, `Track-8`, `Track-18`, `ChannelScope`, `SOutputScope`, `NoteSpectrum`, `NoteDots8`, `Values`), `Ctrl+T`, `Alt+S`, `Left`/`Right`, `+/-` |
| **F9 / Shift+F9 / F10 / Esc** | Basic status, Setup (6 rows + device), single help screen, 6-item Esc menu | `F9` song memory breakdown + engine status; `Shift+F9` 13-color RGB (`0..63`) palette editor, Editing Chords table, default Song/Instrument dirs + SDL audio/scale/preset QoL; context-sensitive `F10` Quickhelp pages; authentic `Esc` Main Menu + confirmation dialogs + UI `Ctrl+P` length dialog stopping playback per `WHATSNEW.321` |
| **Playback & S3M Format** | 9-effect parity checks on vendored `st3play` | Full S3M header flags/channels/panning, `.SMP`/`.S3I` (`SCRS`/`SCRI`) I/O, complete `A`–`Z`/`S1x`–`SEx` parity matrix, DOSBox/DOSBox-X golden WAV comparisons (`ARMANI.S3M`, `EXAMPLE.SMP`, synthetic test modules across GUS, SB Pro, OPL2), and evaluation of `st3play` hardening vs native replayer work (including AdLib percussion drums 3–7) |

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
- [ ] Re-run `scripts/capture_st3_dosbox.sh` against local `reference/scrmt321/ST3.EXE` to replace the 3 duplicate draft captures (`esc-menu`, `f5-shift-play`, `f8-stop`) and verify the full screen manifest.
- [ ] Use REA MCP server + DOSBox-X dumps/captures as needed to extract exact ST3.21 default palette RGB values, CP437 bevel geometry, and undocumented UI details.
- [ ] Upgrade `ui_grid` to an 80×50 VGA text grid with CP437 8×8 font, 3D beveled panels, authentic ST3.21 tan/olive default palette (retaining presets & thin/bold option), and the unified ST3 top header + shortcut strip.

#### Phase 7 — Screen-by-Screen UI Parity (`F1`, `F2`, `F3`, `F4`, `F9`, `Shift+F9`, `F10`, `Esc`)
- [ ] `F1` Order List & Variables: 32-row orders, 32-channel mapping (`L1..R8`/`A1..A9`/`--`) + default pan (`defaultpan252`), full `Init`/`Current` Global Variables + header flags, inline `Song` box, `G` jump-to-pattern, and live engine sync.
- [ ] `F2` Pattern Editor layout: 5-channel × 32-row grid, configurable beat shading (`Ctrl+1..9`/`Ctrl+B`), bottom edit mask & polychannel indicators, stationary channels (`Alt+T`/`Alt+R`), and `MOD edit mode` highlight.
- [ ] `F3` Instrument List & `F4` Library: 32-row list + right subwindow (`Tab`), `T`/`TM` test columns, ST3 `.SMP`/`.S3I` (`SCRS`/`SCRI`) load/save (`Alt+O`/`Alt+W`), sample tools (`Alt+M`/`A`/`X`/`S`/`V`, loop-end cut, C4Spd `+ - * /`), full OPL2 FM bitfield editor, and dual-pane `F4` Library (`Alt+G`).
- [ ] `Shift+F9` 13-color RGB (`0..63`) palette editor, Editing Chords table, default Song/Instrument dirs + SDL audio/scale/preset QoL; `F9` memory/engine stats; context-sensitive `F10` Quickhelp pages; authentic `Esc` Main Menu + confirmations + UI `Ctrl+P` length dialog (stopping playback per `WHATSNEW.321`).

#### Phase 8 — ST3 Keybinding & Pattern Editing Parity
- [ ] Complete `F2` entry/navigation bindings: edit mask (`,`, `.`, `1` key-off), `*`/`/`, `<`/`>`, keypad `+/-`, `{`/`}`, `Alt+0..8` skip, `Ins`/`Del` & `Shift+Ins`/`Shift+Del`, `Enter` pick up, `4`/`8` note/row audition, 3-stage `Home`/`End`, `Ctrl+Home`/`Ctrl+End`.
- [ ] Complete ST3 area/block commands (`Alt+D`/`L`/`M`/`H`/`Y`/`X`/`V`/`W`/`S`/`I`/`J`/`F`/`G`/`K`), align channel muting to `Alt+F1..F8`/`Alt+F9`/`Alt+F10` (with non-colliding QoL solo), and add Chord mode, Default note playing (`Shift+Q..L`), Polychannel mode (`Alt+N`, `Bksp`), and pattern snapshot undo (`Ctrl+Enter`/`Ctrl+Bksp`) alongside `Ctrl+Z`/`Ctrl+Y`.
- [ ] Expand `ui_unit` and `ui_input_unit` to cover every screen layout rule and ST3 keybinding.

#### Phase 9 — `F5` InfoPage Visualizations & Full Playback Parity
- [ ] Expose thread-safe per-channel state/VU telemetry and waveform ring buffers from `src/engine/st3_engine.{h,c}`.
- [ ] Implement `F5` InfoPage (`4`/`8`/`6` upper equalizers + `Track-5/8/18`, `ChannelScope`, `SOutputScope`, `NoteSpectrum`, `NoteDots8`, `Values`, `Ctrl+T`, `Alt+S`, `PgUp`/`PgDn`, `Left`/`Right`, `+/-`).
- [ ] Build a DOSBox / DOSBox-X playback parity harness recording reference audio from `ST3.EXE` (GUS, SB Pro, OPL2) on `ARMANI.S3M`, `EXAMPLE.SMP`, and synthetic S3M effect test suites (`A`–`Z`, `S1x`–`SEx`), verifying `st3-clone` against both `ST3.EXE` and `st3play`.
- [ ] Evaluate hardening or extending/replacing `st3play` components (using `st3play` and REA analysis of `ST3.EXE` as references) to resolve upstream UBSan/leak issues, global state, and AdLib percussion drums 3–7 if needed for full parity.

#### Phase 10 — Release Readiness, Cross-Platform CI & Parity Sign-Off
- [ ] Push `main` and verify Linux/macOS/Windows CI workflows and release packaging (`package-*.sh`).
- [ ] Update `docs/USER_GUIDE.md` into a complete ST3.21 + QoL user manual.
- [ ] Complete side-by-side UI screenshot and audio parity sign-off against `ST3.EXE` in DOSBox / DOSBox-X.

## Risks

| Risk | Impact | Mitigation |
|---|---|---|
| 80×50 visual/keybinding migration regressions | Broken layout, tests, or muscle memory | Keep `ui_state`/`ui_input` decoupled; gate changes with `ui_unit`, `ui_input_unit`, and DOSBox-X side-by-side visual diffs. |
| ST3 keybinding collisions with existing QoL shortcuts | Confusing controls or lost ST3 parity | Align core bindings to `ST3.DOC` (e.g., `Alt+F1..F10` mutes); document any intentional QoL aliases explicitly. |
| Packed `ST3.EXE` static disassembly limits | Ambiguous undocumented behavior | Combine REA MCP server analysis of unpacked DOSBox-X memory dumps with scripted DOSBox / DOSBox-X UI and audio captures. |
| `st3play` globals, leaks, and missing drums 3–7 | Races, sanitizer limits, or AdLib parity gaps | Maintain strict engine/audio lock discipline; track upstream quirks separately (`doc_unit`/`ui_unit`/`ui_input_unit`/`fuzz_doc_smoke` strict under ASan+UBSan+LSan); extend or replace components using `st3play` + `ST3.EXE` as reference. |
| Cross-platform exception drift | Unintended divergence from ST3.21 | Keep all deviations inside the explicit Cross-Platform Exceptions and QoL sections above; verify against `ST3.EXE` before diverging. |

## Immediate Next Implementation Steps

1. Refresh DOSBox-X captures using local `reference/scrmt321/ST3.EXE` (`bash scripts/capture_st3_dosbox.sh`) to replace the 3 duplicate draft captures (`esc-menu`, `f5-shift-play`, `f8-stop`) and lock in a complete visual reference set.
2. Use REA + DOSBox-X captures as needed to confirm exact ST3.21 palette RGB values, CP437 bevel geometry, and header layout, then implement **Phase 6** (80×50 VGA grid, CP437 8×8 font, beveled tan/olive default palette, unified top header).
3. Implement **Phase 7a** (`F1` Order List, 32-channel mapping & default pan, full `Init`/`Current` Global Variables, and live engine sync).
4. Progress through **Phases 7b–9** (`F2`/`F3`/`F4`/`Shift+F9`/`F10`/`Esc` parity, full ST3 editing/area keybindings, `F5` InfoPage live visualizations, and DOSBox/DOSBox-X playback parity testing).
5. Push `main` and verify Linux/macOS/Windows GitHub Actions CI runs.
