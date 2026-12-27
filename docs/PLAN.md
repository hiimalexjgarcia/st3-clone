# ST3 Clone Plan

## Goal

Build a Scream Tracker 3-inspired tracker application that uses:

- **Playback engine**: [8bitbubsy/st3play](https://github.com/8bitbubsy/st3play), pinned at `c29e95de164a089e62b7c74c0214e302c7a5c1e7`.
- **GUI system foundation**: [schismtracker/schismtracker](https://github.com/schismtracker/schismtracker), pinned at `5c96862b2796f7ec950404412fa384a19f27859b`, used as the GUI/backend architecture reference and likely fork base.
- **Behavior/UI reference**: original Scream Tracker 3.21 package from [archive.org scrmt321_zip](https://archive.org/details/scrmt321_zip) (`ST3.EXE`, `ST3.DOC`, `TECH.DOC`, sample module). Reference only; do not redistribute proprietary/original assets.

The project name in-repo is provisional: **st3-clone**.

## Research Snapshot

### st3play

- License: BSD 3-Clause (`LICENSE`).
- Scope: direct C port of Scream Tracker 3.21 S3M replayer; supports SB Pro/GUS render paths and OPL2 emulation; WAV rendering support.
- Public API (`dig.h`): `initMusic`, `load_st3`, `load_st3_from_ram`, `zplaysong`, `zgotosong`, `musmixer`, `togglePause`, `closeMusic`, etc.
- Key state: global `song_t song`, `audio_t audio` (`digdata.h`/`digdata.c`).
- Integration warning: README states it may not be 100% safe as a general replayer in other projects and recommends use as reference. Treat as vendored engine with hardening and isolation.

### Schism Tracker

- License: GPLv2-or-later (`COPYING`).
- Architecture: SDL2-based app with video/event/timer/audio backends, `vgamem` character-grid drawing, `page`/`widget` UI framework, dialogs, file browser, config, fonts/palettes, and its own player/song model.
- Key UI integration points: `include/page.h` (`struct page`, callbacks, `ACTIVE_PAGE`), `include/widget.h`, `include/video.h`, `schism/page.c` (`set_page`, `load_pages`, `draw_page`, event/key dispatch), `schism/main.c` event loop, `include/backend/audio.h`.
- Constraint: GUI is tightly coupled to Schism internals; extraction is possible but expensive. Schism `AGENTS.md` also prohibits LLM-generated code in contributions to Schism Tracker; this project is a separate derivative app and must not upstream generated patches.

### Scream Tracker 3.21 reference (archive.org)

- Contains `ST3.EXE`, `ST3.DOC`, `TECH.DOC`, `EXAMPLE.SMP`, `ARMANI.S3M`, etc. Useful for exact screen/key/format behavior.
- REA/Ghidra static analysis of `ST3.EXE` (DOS MZ, x86, SHA256 `ad8af2db8a57650c149fcabdb2fa5ae525891df62f911f97d15e5a4ae17826f6`) found only a tiny entry stub and no useful strings/procedures; Ghidra reported static DOS limitations and likely packed/obfuscated content. Do not depend on ST3.EXE decompilation.
- Use `ST3.DOC`/`TECH.DOC` and DOSBox behavioral capture as authoritative UI/format references.

## Licensing and Provenance

- Final application: **GPL-2.0-or-later** because it will derive/integrate Schism Tracker GUI code.
- Vendored st3play: **BSD-3-Clause**; retain copyright/license notices and include in `THIRD_PARTY_NOTICES.md`.
- Original ST3 binaries/docs/modules: **reference only**, not redistributed in release artifacts.
- Keep a provenance manifest listing upstream commit, license, files imported, and local modifications.
- Do not submit LLM-generated patches to Schism Tracker.

## Recommended Architecture

### Option A — Recommended: Fork/refactor Schism shell, replace player

Start from Schism's application shell and progressively replace its playback and IT-centric UI with ST3 behavior.

```text
ST3 pages (F1 Order, F2 Pattern, F3 Instruments, F4 Inst Lib, F5 Info, F9 Status, F10 Help)
    | struct page callbacks / widgets / vgamem drawing
    v
Document model (initially Schism song_t + fmt/s3m.c + ST3 sidecar metadata)
    | serialize S3M bytes for playback / save
    v
st3_engine adapter (narrow C API, lock/isolate globals)
    | initMusic/load_st3_from_ram/zplaysong/zgotosong/musmixer/togglePause/closeMusic
    v
Audio backend (Schism backend or thin SDL2 wrapper) + SDL2 video/event/timer
```

**Pros**: fastest path to working GUI, proven SDL2 backends, file browser/config/dialog infrastructure.
**Cons**: carries Schism coupling/technical debt; requires careful separation of player/document assumptions.

### Option B — Extract minimal Schism-derived GUI into new app

Copy only needed video/vgamem/page/widget/dialog/event pieces into a new small app.

**Pros**: cleaner long-term boundary.
**Cons**: high up-front untangling cost; easy to break subtle behavior. Use only if Option A becomes unmanageable.

## Core Design

### 1. Engine Adapter

Create `src/engine/st3_engine.h`:

```c
typedef struct st3_state {
    bool playing;
    int order, pattern, row;
    int speed, tempo, global_volume;
    int pcm_voices, opl_voices;
    int soundcard;
} st3_state_t;

int  st3_engine_init(int rate, int buffer_frames, int card);
int  st3_engine_load_s3m(const uint8_t *data, size_t len);
void st3_engine_play(int order, int row);
void st3_engine_stop(void);
void st3_engine_pause_toggle(void);
void st3_engine_seek(int order, int row);
void st3_engine_render(int16_t *stereo_interleaved, int frames);
void st3_engine_get_state(st3_state_t *out);
void st3_engine_lock(void);
void st3_engine_unlock(void);
void st3_engine_close(void);
```

Rules:
- Vendor st3play under `third_party/st3play/`; compile core sources only, exclude st3play SDL frontend.
- Prefix/wrap symbols if linking alongside Schism/player code to avoid collisions with global `song`/`audio`.
- Own the audio device outside st3play; do not call st3play `closeMixer()` that may `SDL_Quit()`.
- All load/seek/edit operations take engine lock around `musmixer`.

### 2. Document / Playback Boundary

S3M bytes are the stable interchange format for st3play.

- **v1**: editable document can be Schism `song_t` plus ST3 sidecar fields (`cwtv`, `ffv`, `mastermul`, `ultraclick`, default pan, channel types, AdLib instrument metadata). Serialize with S3M writer before play/seek.
- **v2 optimization**: patch packed pattern/sample metadata in-memory under lock for live editing; keep serializer as source of truth for save/export.

### 3. GUI System

- Reuse Schism GUI concepts: 640x400 character-grid pages/widgets, `vgamem` drawing, palette/font, dialog stack, event loop.
- Implement ST3 page map first, then add ST3-specific behavior:

| Screen | ST3 key | Notes |
|---|---|---|
| Order List / Global Vars | F1 | Orders, channel map/pan, tempo/speed/global vol/master vol/stereo/Amiga/ultraclick. |
| Pattern Editor | F2 | 32 channels, ST3 effect column behavior, hex entry. |
| Instrument List | F3 | S3M instruments/samples/AdLib. |
| Instrument Library | F4 | File browser with ST3 labels/filters later. |
| Info / Play | F5 / Shift+F5 | Song info, message, scopes/meters. |
| Play controls | F6/F7/F8 | Pattern/from order/from mark/stop. |
| Status / Setup | F9 / Shift+F9 | Device/status/setup. |
| Quick Help | F10 | Context help from ST3.DOC-derived content we author ourselves. |
| Main menu | Esc | Load/new/save/save-as/quit/setup. |

### 4. Validation

- **Audio golden tests**: render known S3M modules with st3play CLI/reference and with st3-clone adapter; compare WAV hashes or tolerant PCM RMS for floating-point-safe cases.
- **Format tests**: load/save round-trip S3M files; verify key header fields and pattern/sample integrity.
- **UI reference capture**: DOSBox screenshots of ST3 3.21 screens; store under private `reference/screenshots/` (gitignored) with notes.
- **Fuzzing/hardening**: malformed S3M corpus, ASan/UBSan, loader bounds checks.

## Milestones

### Phase 0 — Legal/provenance scaffold (this implementation pass)

- [x] Create `docs/PLAN.md`.
- [x] Add GPL-2.0-or-later project license.
- [x] Add `THIRD_PARTY_NOTICES.md` with st3play BSD notice and upstream pins.
- [x] Add `reference/README.md` describing reference-only materials and gitignore policy.
- [x] Add initial directory layout and build scaffold.

### Phase 1 — Runnable shell + engine vendor (this implementation pass)

- [x] Vendor st3play pinned source files needed for playback/rendering.
- [x] Add CMake build for a small SDL2 app.
- [x] Implement minimal ST3-style text-grid shell window (F-key bar, status line, placeholder pages) using SDL2.
- [x] Add engine adapter skeleton and compile st3play sources.
- [x] Provide CLI args for loading an S3M and optional WAV render in later phase; first pass opens window and reports engine version/status.

### Phase 2 — Playback MVP

- [x] SDL audio callback calling `st3_engine_render`/`musmixer` (SDL audio device).
- [x] Load/play/pause/stop/seek S3M files (F6/F7/Space/F8, Left/Right/Home).
- [x] Mirror order/pattern/row/speed/tempo/voices in status UI (live state).
- [x] WAV render parity check against st3play reference harness (fixed-window; ARMANI.S3M loops, so renders are capped/loop-detected).

### Phase 3 — Document/editing MVP

- [x] S3M load/save through document model (`st3_doc`: true S3M note/volume sentinels, SCRM validation, `defaultpan252` preservation, spec-compliant `patDataLen`, refreshed parapointers after `st3_doc_write_back`, typed block layout, safe PCM copy bounds).
- [x] Pattern editor: qwerty note entry + note cut, `A-Z` effect command entry, hex ins/vol/info with field guards/highlighting, full 13-char cell render, pattern switching (`F1 Enter`, `[/]`, `Ctrl+Left/Right`), 32-channel windowed view, octave/step controls.
- [x] Order editing: hex edit, insert/delete, live reload, undo for value edits.
- [x] Instrument list: type/name view, rename prompt.
- [x] Global/header editing: song name, speed/tempo/global vol edits, save-as.
- [x] Undo/redo command stack (Ctrl+Z/Ctrl+Y) for cell edits.
- [x] Live edit while playing: save/reload applies via engine load; reload frees prior allocations, recovers cleanly from load failures, preserves order/row via `st3_engine_play_at`, tracks explicit pause state, honors soundcard selection, and owns audio device names (`engine_unit` test added; finer-grained live-apply lock discipline still pending).

### Phase 4 — ST3 UI coverage

- [x] F1-F5/F9/F10 pages present and functional at MVP/practical ST3-clone level (F1 orders/globals, F2 pattern, F3 instruments+details, F4 library stub, F5 info, F9 status, Shift+F9 setup, F10 help).
- [~] Global keys largely implemented per ST3.DOC 3.6 (F1-F10, Shift+F5/F6/F7/F9, Space/F8, Esc main menu, Ctrl+R/P/N/W/S/Q/Z/Y, Ctrl+Shift+N song name, mark set/clear); full menu/file-dialog parity pending.
- [~] Setup screen split from status and includes audio device enumeration/selection; palette/font/persistent config deferred.
- [~] Instrument details shown on F3 (sample len/loop/c2/vol/flags; AdLib type/vol/c2); full AdLib/sample editor deferred.

### Phase 5 — Quality and packaging

- [x] ASan/UBSan build option, CI workflow, CTest smoke/unit/fuzz-smoke tests added (mixer-hook declarations added via `src/engine/st3_mixer_hooks.h` for GCC 14+ compatibility without patching `third_party/st3play`; doc/roundtrip/fuzz tests built as CMake targets and instrumented under `ST3_SANITIZE=ON`).
- [x] Seed S3M corpus and fuzz-smoke harness added; `smoke_render.sh` now exercises the in-repo S3M corpus (`note.s3m`, `empty.s3m`, `adlib.s3m`) in addition to optional external fixtures (long-running fuzzer still optional).
- [~] Linux packaging script/release workflow added; macOS/Windows packaging pending.
- [x] README/plan/notices updated; user guide added (`docs/USER_GUIDE.md`).

## Risks

| Risk | Impact | Mitigation |
|---|---|---|
| st3play globals/not reentrant | Crashes/races during edit+play | single engine owner, lock, symbol prefix, narrow adapter. |
| st3play "reference only" quality | Playback bugs/security issues | fuzzing, bounds checks, golden audio tests, isolate failures. |
| Schism GUI coupling | Slow integration | start by forking shell; keep ST3 pages isolated; avoid deep player assumptions. |
| GPL obligations misunderstood | Legal/release problem | GPL-2.0-or-later repo license, notices, source availability, provenance. |
| ST3.EXE packed binary | Hard to use as implementation reference | use ST3.DOC/TECH.DOC and DOSBox behavior capture, not static decomp. |
| Scope creep | Never ships | v1 target: load/play/edit/save S3M with ST3-style core screens. |

## Immediate Next Implementation Steps

1. Capture DOSBox ST3.21 screenshots/behavior notes for F1-F5/F9/F10/Esc menu (gitignored reference/screenshots).
2. Implement true ST3 F6 pattern-only play and full Esc file/menu dialogs.
3. Add macOS/Windows packaging/CI artifacts and expand seeded fuzz corpus.
4. Add persistent setup (palette/font/device), full AdLib/sample editor, and safer live-apply lock discipline.
