# ST3 Clone Plan

## Goal

Build a Scream Tracker 3-inspired tracker application that uses:

- **Playback engine**: [8bitbubsy/st3play](https://github.com/8bitbubsy/st3play), pinned at `c29e95de164a089e62b7c74c0214e302c7a5c1e7`.
- **GUI architecture**: lightweight custom SDL2 80x25 character-grid UI (`src/app/`). [schismtracker/schismtracker](https://github.com/schismtracker/schismtracker) (pinned at `5c96862b2796f7ec950404412fa384a19f27859b`) is used strictly as a UX/architecture reference; no Schism Tracker code is vendored or forked.
- **Behavior/UI reference**: original Scream Tracker 3.21 package from [archive.org scrmt321_zip](https://archive.org/details/scrmt321_zip) (`ST3.EXE`, `ST3.DOC`, `TECH.DOC`, sample module). Reference only; do not redistribute proprietary/original assets.

The project name in-repo is provisional: **st3-clone**.

## Research Snapshot

### st3play

- License: BSD 3-Clause (`LICENSE`).
- Scope: direct C port of Scream Tracker 3.21 S3M replayer; supports SB Pro/GUS render paths and OPL2 emulation; WAV rendering support.
- Public API (`dig.h`): `initMusic`, `load_st3`, `load_st3_from_ram`, `zplaysong`, `zgotosong`, `musmixer`, `togglePause`, `closeMusic`, etc.
- Key state: global `song_t song`, `audio_t audio` (`digdata.h`/`digdata.c`).
- Integration warning: README states it may not be 100% safe as a general replayer in other projects and recommends use as reference. Treat as vendored engine with hardening and isolation.

### Schism Tracker (reference only)

- License: GPLv2-or-later (`COPYING`).
- Used only for general tracker GUI/backend concepts (`page` separation, character-grid layout, SDL2 event/audio loop). No Schism source code is imported.
- Schism `AGENTS.md` prohibits LLM-generated code in contributions to Schism Tracker; do not submit generated patches upstream.

### Scream Tracker 3.21 reference (archive.org)

- Contains `ST3.EXE`, `ST3.DOC`, `TECH.DOC`, `EXAMPLE.SMP`, `ARMANI.S3M`, etc. Useful for exact screen/key/format behavior.
- REA/Ghidra static analysis of `ST3.EXE` (DOS MZ, x86, SHA256 `ad8af2db8a57650c149fcabdb2fa5ae525891df62f911f97d15e5a4ae17826f6`) found only a tiny entry stub and no useful strings/procedures; Ghidra reported static DOS limitations and likely packed/obfuscated content. Do not depend on ST3.EXE decompilation.
- Use `ST3.DOC`/`TECH.DOC` and DOSBox behavioral capture as authoritative UI/format references.

## Licensing and Provenance

- Project code: **GPL-2.0-or-later**.
- Vendored st3play: **BSD-3-Clause**; retain copyright/license notices and include in `THIRD_PARTY_NOTICES.md`.
- Original ST3 binaries/docs/modules: **reference only**, not redistributed in release artifacts.
- Keep a provenance manifest listing upstream commit, license, files imported, and local modifications.
- Do not submit LLM-generated patches to Schism Tracker.

## Chosen Architecture — Lightweight Custom SDL2 Text-Grid UI

Evolve the standalone SDL2 80x25 character-grid UI already implemented in `src/app/` rather than forking Schism Tracker:

```text
src/app/
  main.c         CLI (--render-wav/--save-s3m), SDL lifecycle, event/render loop
  ui_grid.{h,c}  80x25 text-grid renderer + built-in 5x7 bitmap font
  ui_state.{h,c} Pure UI state, cursors, undo/redo, cell formatting, key helpers
  ui_render.{h,c} Page views (F1-F5, F9, Shift+F9, F10), status/footer, Esc menu
  ui_input.{h,c} SDL_TEXTINPUT prompts, key dispatch, edit/reload/save wiring
        |
        +---> src/engine/st3_doc.{h,c}      S3M parse/decode/encode/write-back/save
        |
        +---> src/engine/st3_engine.{h,c}   Narrow adapter + lock discipline over st3play
                    |
                    +---> src/engine/st3_audio_sdl.c   SDL2 audio device + mixer hooks
                    +---> third_party/st3play/         Vendored ST3.21 replayer
```

**Rationale**: Zero external UI-framework coupling, fast C11 builds, pure-logic `ui_state.c` unit-testable without SDL runtime, and full control over ST3-faithful pages and keybindings.

## Core Design

### 1. Engine Adapter (`src/engine/st3_engine.h`)

Key entry points:
- `st3_engine_init(mix_rate, mix_buffer_frames, soundcard)` (supports `SOUNDCARD_GUS`, `SOUNDCARD_SBPRO`, `-1` auto-detect)
- `st3_engine_load_s3m_file(path)` / `st3_engine_load_s3m_mem(data, len)`
- `st3_engine_play(order)` / `st3_engine_play_at(order, row)` / `st3_engine_stop()` / `st3_engine_toggle_pause()` / `st3_engine_goto(order, row)`
- `st3_engine_render(stereo_interleaved, frames)` / `st3_engine_render_wav(out_path, rate, max_seconds)`
- `st3_engine_get_state(&out)` / `st3_engine_lock()` / `st3_engine_unlock()` / `st3_engine_last_error()`
- `st3_audio_rate()` / `st3_audio_frames()` / `st3_audio_device_name()` / `st3_audio_num_devices()` / `st3_audio_device_name_at(i)` / `st3_audio_set_device(name)` / `st3_audio_reopen()`

Rules:
- Vendor `st3play` under `third_party/st3play/`; compile core sources only, exclude st3play SDL frontend.
- Provide mixer-hook prototypes (`openMixer`/`closeMixer`/`lockMixer`/`unlockMixer`) via `src/engine/st3_mixer_hooks.h` without modifying `third_party/st3play/`.
- Own the SDL audio device in `src/engine/st3_audio_sdl.c` with owned device-name storage and bounded mixing chunks.
- Free prior `song.patp[]` and PCM `baseptr` allocations under lock before calling `load_st3_from_ram()` unlocked (avoiding close-under-lock deadlocks on failure), and recover cleanly via `initMusic()` on load failure.

### 2. Document / Playback Boundary (`src/engine/st3_doc.h`)

S3M bytes are the stable interchange format between editing and `st3play`.

- **v1 (current)**: `st3_doc_t` owns raw S3M bytes, parsed metadata (including `default_pan`), refreshed parapointers, and unpacked `[pat][64][32]` cells using true S3M sentinels (`0xFF` none, `0xFE` cut). `st3_doc_write_back()` rebuilds a valid paragraph-aligned S3M buffer for save/reload. `st3_doc_load_mem()` and `st3_doc_new_empty()` support in-memory loads and `Ctrl+N`.
- **v2 optimization**: patch packed pattern/sample metadata in-memory under lock for glitch-free live editing while keeping `st3_doc_write_back()` as source of truth for save/export.

### 3. GUI System (`src/app/`)

80x25 character-grid UI with per-page cursors (`ord_row`, `ins_row`, F2 `cur_pat`/`cur_row`/`cur_ch`/`cur_field`), `SDL_TEXTINPUT` prompts, and Esc main menu:

| Screen | ST3 key | Notes |
|---|---|---|
| Order List / Global Vars | F1 | Orders, `Enter` open pattern, `Ins/Del`, speed/tempo/global vol (`Shift` increments). |
| Pattern Editor | F2 | 32 channels (4 visible, 13-char cells, active sub-field highlight), qwerty notes, `.` cut, `A-Z` cmd, `[/]`/`Ctrl+Left/Right` pattern switch. |
| Instrument List | F3 | S3M instruments/samples/AdLib details, `Enter` rename. |
| Instrument Library | F4 | Stub; navigable file browser planned. |
| Info / Play | F5 / Shift+F5 | Song info and song playback. |
| Play controls | F6/F7/F8 | From order (pattern-only loop planned) / from mark or cursor / stop. |
| Status / Setup | F9 / Shift+F9 | Live status and SDL audio device selection (`1-8`). |
| Quick Help | F10 | Self-authored key summary matching actual bindings. |
| Main menu | Esc | Load/save/quit menu; full file dialogs planned. |

### 4. Validation

- **Audio smoke tests**: `tests/smoke_render.sh` renders in-repo `tests/corpus/*.s3m` (`note.s3m` 8 s full-pattern + non-silence + rewrite SHA-256 parity; `empty.s3m`/`adlib.s3m` rewrite parity) plus optional external fixtures (`ST3_TEST_S3M`, `ST3_TEST_ARMANI`).
- **Unit & fuzz tests**: `doc_unit` (`tests/test_doc.c`), `doc_unit_roundtrip` (`tests/test_doc_roundtrip.c`), `ui_unit` (`tests/test_ui.c`), `engine_unit` (`tests/test_engine.c`, headless dummy SDL driver), and `fuzz_doc_smoke` (`tests/run_fuzz_smoke.sh`, corpus + random + SCRM-stamped buffers).
- **Sanitizers**: `ST3_SANITIZE=ON` instruments all targets including test executables; CI runs `doc_unit|ui_unit|fuzz_doc_smoke` under ASan+UBSan+LSan (`engine_unit` can be run with `ASAN_OPTIONS=detect_leaks=0` due to upstream `st3play/load.c` `mopen()` leak).
- **UI reference capture**: DOSBox screenshots of ST3 3.21 screens stored under gitignored `reference/screenshots/`.

## Milestones

### Phase 0 — Legal/provenance scaffold

- [x] Create `docs/PLAN.md`.
- [x] Add GPL-2.0-or-later project license.
- [x] Add `THIRD_PARTY_NOTICES.md` with st3play BSD notice and upstream pins.
- [x] Add `reference/README.md` describing reference-only materials and gitignore policy.
- [x] Add initial directory layout and build scaffold.

### Phase 1 — Runnable shell + engine vendor

- [x] Vendor st3play pinned source files needed for playback/rendering.
- [x] Add CMake build for SDL2 app.
- [x] Implement minimal ST3-style text-grid shell window using SDL2.
- [x] Add engine adapter skeleton and compile st3play sources.
- [x] Provide CLI args for loading an S3M, `--save-s3m`, and `--render-wav`.

### Phase 2 — Playback MVP

- [x] SDL audio callback calling `st3_engine_render`/`musmixer` (SDL audio device).
- [x] Load/play/pause/stop/seek S3M files (`F5`/`F6`/`F7`/`Space`/`F8`, `Left`/`Right`/`Home`).
- [x] Mirror order/pattern/row/speed/tempo/voices in status UI (live state).
- [x] WAV render parity check against st3play reference harness (fixed-window; `ARMANI.S3M` loops, so renders are capped/loop-detected).

### Phase 3 — Document/editing MVP

- [x] S3M load/save through document model (`st3_doc`: true S3M note/volume sentinels, SCRM validation, `defaultpan252` preservation, spec-compliant `patDataLen`, refreshed parapointers after `st3_doc_write_back`, typed block layout, safe PCM copy bounds, `st3_doc_load_mem`, `st3_doc_new_empty`).
- [x] Pattern editor: qwerty note entry + note cut, `A-Z` effect command entry, hex ins/vol/info with field guards/highlighting, full 13-char cell render, pattern switching (`F1 Enter`, `[/]`, `Ctrl+Left/Right`), 32-channel windowed view, octave/step controls.
- [x] Order editing: hex edit, insert/delete, live reload, undo for value edits.
- [x] Instrument list: type/name view, rename prompt.
- [x] Global/header editing: song name, speed/tempo/global vol edits, save-as.
- [x] Undo/redo command stack (`Ctrl+Z`/`Ctrl+Y`) for cell, order, and global edits.
- [x] Live edit while playing: reload frees prior allocations, recovers cleanly from load failures, preserves order/row via `st3_engine_play_at`, tracks explicit pause state, honors soundcard selection, and owns audio device names (`engine_unit` test added; in-memory patching still pending).

### Phase 4 — ST3 UI coverage

- [x] F1-F5/F9/F10 pages present and modularized under `src/app/` (`ui_grid`, `ui_state`, `ui_render`, `ui_input`, `main`) with `ui_unit` coverage.
- [~] Global keys largely implemented per ST3.DOC 3.6 (`F1-F10`, `Shift+F5/F6/F7/F9`, `Space`/`F8`, `Esc` main menu, `Ctrl+R/P/N/W/S/Q/Z/Y`, `Ctrl+Shift+N` song name, mark set/clear); full menu/file-dialog parity pending.
- [~] Setup screen split from status and includes audio device enumeration/selection; soundcard selector and palette/font/persistent config deferred.
- [~] Instrument details shown on F3 (sample len/loop/c2/vol/flags; AdLib type/vol/c2); full AdLib/sample editor deferred.

### Phase 5 — Quality and packaging

- [x] ASan/UBSan build option, CI workflow, CTest smoke/unit/fuzz-smoke/engine/ui tests added (mixer-hook declarations via `src/engine/st3_mixer_hooks.h` for GCC 14+ compatibility without patching `third_party/st3play`; all test binaries built via CMake and instrumented under `ST3_SANITIZE=ON`).
- [x] Seed S3M corpus and fuzz-smoke harness added; `smoke_render.sh` exercises the in-repo S3M corpus (`note.s3m`, `empty.s3m`, `adlib.s3m`) plus optional external fixtures (long-running fuzzer still optional).
- [~] Linux packaging script/release workflow added; macOS/Windows packaging pending.
- [x] README/plan/notices updated; user guide added (`docs/USER_GUIDE.md`).

## Risks

| Risk | Impact | Mitigation |
|---|---|---|
| st3play globals/not reentrant | Crashes/races during edit+play | Single engine owner, recursive SDL lock discipline, narrow adapter. |
| st3play "reference only" quality | Playback bugs/sanitizer findings | Fuzzing, bounds checks, golden audio tests, isolate failures. |
| Upstream st3play leaks/UB | Cannot run full LSan/UBSan on playback in CI | Track separately; keep `doc_unit`/`ui_unit`/`fuzz_doc_smoke` strict under ASan+UBSan+LSan. |
| ST3.EXE packed binary | Hard to use as implementation reference | Use `ST3.DOC`/`TECH.DOC` and DOSBox behavior capture, not static decomp. |
| Scope creep | Never ships | v1 target: load/play/edit/save S3M with ST3-style core screens on custom SDL2 grid UI. |

## Immediate Next Implementation Steps

1. Implement true ST3 `F6` pattern-only loop playback.
2. Add pattern add/clone/delete and F2 block editing (mark/copy/paste/clear/transpose), plus channel mute/solo and note audition.
3. Build a navigable file browser for `F4` Library and `Esc` Load/Save dialogs.
4. Add `F3` sample loading/editing (`.wav`/`.smp`, loop/vol/`c2spd`/flags) and AdLib OPL2 parameter editing.
5. Expose soundcard selection (GUS/SB Pro/Auto) and persistent config on `Shift+F9`, and patch patterns in-memory under lock for glitch-free live edits.
6. Fix hardcoded paths in `scripts/capture_st3_dosbox.sh`, capture verified DOSBox ST3.21 screens, and add macOS/Windows CI/packaging jobs.
