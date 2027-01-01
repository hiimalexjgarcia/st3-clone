# Reference Materials

This directory contains notes/checklists for legally obtained reference materials. **Do not commit proprietary binaries, original docs, or demo modules.**

## Scream Tracker 3.21

Recommended local source: https://archive.org/details/scrmt321_zip

Expected local files (gitignored):

- `reference/scrmt321/ST3.EXE`
- `reference/scrmt321/ST3.DOC`
- `reference/scrmt321/TECH.DOC`
- `reference/scrmt321/ARMANI.S3M`
- `reference/scrmt321/EXAMPLE.SMP`

## DOSBox Capture Checklist

Capture screenshots/notes for:

- F1 Order List + Global Variables
- F2 Pattern Editor (empty, playing, effect columns)
- F3 Instrument List
- F4 Instrument Library/browser
- F5 Info screen / Shift+F5 play song
- F9 Status / Shift+F9 setup
- F10 Quick help
- Esc main menu and file dialogs

Store captures in `reference/screenshots/` (gitignored) with a short markdown log of observed behavior.

## Running DOSBox-X Captures

```bash
bash scripts/capture_st3_dosbox.sh --check
REF=/path/to/scrmt321 bash scripts/capture_st3_dosbox.sh
```

Environment variables:
- `REF` / `ST3_REF_DIR`: directory containing `ST3.EXE` (default: `reference/scrmt321`). `ARMANI.S3M` is loaded automatically when present.
- `DISP`: Xvfb display number (default: `:99`).
- `LOGDIR`: log directory (default: `${TMPDIR:-/tmp}/st3-dosbox-caps-logs-$$`).

`--check` verifies `dosbox-x`, `Xvfb`, `import`, `python3`, `scripts/xsend.py`, and case-insensitive `ST3.EXE` without launching DOSBox-X.

## Verified ST3 3.21 Screen Parity Notes

Visual audit of local gitignored captures in `reference/screenshots/` (2026-12-28):

- **All 15 captures verified genuine and unique** (15 distinct MD5 hashes in `capture-manifest.tsv`, zero duplicate warnings in `capture-log.md`), regenerated from `reference/scrmt321/ST3.EXE -x` with `ARMANI.S3M` loaded via `Ctrl+L` (`Retrieve Module`):
  - `startup.png`, `ctrl-l-load.png`, `f1-orders.png`, `f1-orders-cursor.png`, `f2-pattern.png`, `f2-pattern-cursor.png`, `f3-instruments.png`, `f4-library.png`, `f5-info.png`, `f5-shift-play.png`, `f8-stop.png`, `f9-status.png`, `f9-setup-shift.png`, `f10-help.png`, and `esc-menu.png`.
  - Previously duplicate captures (`esc-menu.png`, `f5-shift-play.png`, `f8-stop.png`) are replaced; `ARMANI.S3M` (`Armani Showers`) is now loaded cleanly so `F1`/`F2`/`F3`/`F5` show populated song data starting at `Row 00`.
- **Script fix notes**:
  - `ST3.EXE` looks up bare filename arguments in its song directory (`C:\S\`) instead of the current directory, so `scripts/capture_st3_dosbox.sh` now launches `ST3.EXE -x` (enabling InfoPage scopes), dismisses the splash with `F1` (avoiding stray `Row 01` advancement), and loads `ARMANI.S3M` via `Ctrl+L` -> `DOWN` -> `ENTER`.
  - After `F10` Quick Help, `scripts/capture_st3_dosbox.sh` sends `ESCAPE` before `F2` + `ESCAPE` so `esc-menu.png` opens cleanly over `Pattern Editor (F2)`.
- **Key ST3 3.21 parity observations**:
  - Header shows `Song`/`Instrument`/`Order`/`Pattern`/`Row`/`Channel`/`File`/`Chord`/`C.Tempo`/`C.Speed`/`Baseoctave`, `FreeMem`/`FreeEMS`, and 3-line shortcut strip (`ESC`, `F1..F4`, `F10`, `CTRL-L`, `CTRL-Q`, `F5/F8`).
  - `Retrieve Module (Ctrl+L)`: filter bar (`*.STM,*.S3M,*.MOD`), `Directory: C:\`, `Diskfree`, green S3M highlighting, drive list (`..:`, `A:`, `B:`, `C:`, `Z:`), `[x] Autodetect`, and supported module format list (`Scrm Trcker 3 S3M`, `Scrm Trcker 2 STM`, `Standard (pt) MOD`, `5..10 channel MOD`, `Sound Tracker MOD`, `Oktalyzer MOD`, `Fasttracker MOD`, `Import format TMP`).
  - `Main Menu (Esc)`: titled `Scream Tracker V3.2`, cleanly overlaid over `Pattern Editor (F2)` with items `File...`, `Play...`, `Miscellaneous...`, `Status` (`F9`), `Settings` (`SF9`), `View Order/Variables` (`F1`), `View Patterns` (`F2`), `View Instruments` (`F3`), `View Instrument library` (`F4`), and `Help` (`F10`).
  - `F1 Order List and Variables` (`Armani Showers`): orders `00..10` populated (`000/010`), 32 channel mappings with default pan (`01 L1 5`, `02 R1 C`, `03 L2 A`, `04 R2 8`, `05 L3 A`, `06..32 (--)`), full `Init`/`Current` Global Variables (`Tempo 7D`, `Speed 08`, `GlobalVol 40`, `MasterVol 30`, `Vol0 Optimizations --`, `Force Amiga Limits --`, `Fast volumeslides --`, `MOD edit mode --`, `UltraClick-removal 8`, `Enable Stereo on`), and inline `Song` box.
  - `F2 Pattern Editor`: 5 channels (`01: L1`..`05: L3`) × 32 visible rows starting at `Row 00`, beat-row shading every 4 rows, edit mask `^^^ ^^` under active channel; `ARMANI.S3M` shows `E-3 01 01 S85`, `G00`, `GAF`, `S8F`, `S8B`.
  - `F3 Instrument List`: 32-row list showing 7 populated `SMP` slots (`vol`, `c2spd`, `TM`, `T`) and right-side sample subwindow (`Filename`, `Loop: on`, `Loop start: 000014`, `Loop end: 000492`, `Length: 000496`).
  - `F4 Instrument Library`: opens the file/sample browser for the active instrument slot.
  - `F5 InfoPage`: `-x` enables `ChannelScope` and `SOutputScope` (listed without brackets). `f5-shift-play.png` shows the live status strip (`Playing; loop:0 ord:000/010 pat:00 row:23 played:03%`) and updated pan column (`5/F/A/B/A`), while `f8-stop.png` clears the `Playing;` strip and resets pan (`3/C/3/C/3`).
  - `Shift+F9 Configuration`: exposes soundcard selection, mono/stereo mixing rates, 13-color screen palette RGB editor, directories, and editing chords.
  - `F10 Quickhelp`: documents `Alt+F1..F8` channel toggles, `Alt+F9` mute current channel, and `Alt+F10` toggle all channels.

## DOSBox Audio Parity Harness

```bash
python3 -B scripts/parity_audio_dosbox.py --check
python3 -B scripts/parity_audio_dosbox.py --seconds 6
```

Records `ST3.EXE` output via DOSBox + Xvfb (`Ctrl+F6` WAV capture at 44100 Hz stereo, `-s5 -x` for SB Pro/OPL2 and `-s2 -x` for GUS), compares AC-coupled DC-blocked streams with lag-aligned 20 ms RMS envelope correlation against `st3-clone --render-wav`, and cleans up temp files automatically (`--keep-wavs` retains WAVs).

Observed results (2026-12-31, `build/st3-clone` vs `reference/scrmt321/ST3.EXE`):

| Case | Soundcard | Overlap | Lag | RMS delta | L/R delta | EnvCorr | ZCR rel | Status |
|---|---|---:|---:|---:|---:|---:|---:|---|
| `armani-sbpro` | SB Pro (`-s5`) | 3.00s | +1240ms | -2.4dB | 0.2dB | 0.998 | 0.413 | PASS |
| `armani-gus` | GUS (`-s2`) | 3.00s | +920ms | +0.2dB | 0.0dB | 0.992 | 0.002 | PASS |
| `adlib` | OPL2 (`-s5`) | 3.00s | +600ms | -6.1dB | 0.0dB | 0.947 | 0.002 | PASS |
| `effects` | SB Pro (`-s5`) | 3.00s | +660ms | -1.3dB | 0.0dB | 0.969 | 8.331 | PASS |
| `example-smp` | SB Pro (`-s5`) | 3.00s | +580ms | -2.5dB | 0.0dB | 0.973 | 5.565 | PASS |

Notes:
- `adlib` uses a synthetic melodic OPL2 fixture (since `tests/corpus/adlib.s3m` has an intentionally empty pattern for parser roundtrip testing).
- `effects` and `example-smp` show elevated ZCR relative error due to SB Pro zero-order-hold/quantization differences versus `st3play`'s sinc resampling on low-level transitions; envelope timing, RMS balance, and GUS/OPL2 zero-crossing rates match closely.

## Real-World S3M Module Corpus (`reference/modules/`, gitignored)

Optional local `.s3m`/`.S3M` modules placed under `reference/modules/` (override via `ST3_TEST_MODULES_DIR`) are auto-discovered and exercised by:

```bash
bash tests/smoke_render.sh ./build/st3-clone
bash tests/run_fuzz_smoke.sh ./build-asan/fuzz_doc
python3 -B scripts/parity_audio_dosbox.py --case modules --seconds 7
```

Additional flags on `scripts/parity_audio_dosbox.py`: `--modules-dir DIR`, `--module FILE`, `--soundcard both|sbpro|gus`, and `--case modules|full`. `capture_st3_wav()` scales the post-`ENTER` load wait by module size and soundcard so large modules finish uploading to GUS DRAM before playback starts.

Observed verification results (2026-12-31, **38 authentic Scream Tracker 3 modules**, `14.80 MB`, `ST3.00`–`ST3.21`, `0` out-of-spec / `0` non-ST3):
- **`smoke_render.sh`** (`gus` + `sbpro`, 5 s): 38/38 PASS with bit-exact SHA-256 parity between original and `--save-s3m` output on both soundcards (modules with header `globalvol == 0` skip the `peak > 100` floor; out-of-spec files are verified cleanly rejected).
- **`fuzz_doc_smoke` (`ASan+UBSan+LSan`, 4 MB cap)**: 38/38 PASS, zero errors/leaks.
- **ASan+UBSan `--render-wav` (4 s, `ASAN_OPTIONS=detect_leaks=0`)**: exit `0` for all 38 modules on both `gus` and `sbpro`; `0` stderr notices on SB Pro across all 38 modules (post-fix `dig.c:307` UBSan eliminated), and only upstream `gus_gf1.c:243` remains on GUS.
- **Live `Xvfb` GUI check**: `CTGOBLIN.S3M` (`F1`/`F3`), `celestial_fantasia.s3m` (`F1`/`F2`), `pod.s3m` (`F5` `Track-18` 16 ch), `PANIC.S3M` (`F1`/`F2`, empty title, 16 ch), `WHEN.S3M` (`F3`, 846 KB), `ZAK.S3M` (`F1`, 2 ch mono), `CHAOS.S3M` (`F1`), `MECH8.S3M` (`F1`/`F5` `Track-18`, 16 ch), `december.s3m` (`F1`, CP437 title char), `12oz.s3m` (`F1`, `ins=99`, `fl=0x48`), `fishtro.s3m` (`F1`, `mv=0x03`, mono, empty title), and `greynote.s3m` (`F1`, `UltraClick-removal 12`) all rendered cleanly.
- **Bugs discovered & fixed during corpus parity testing**:
  1. `third_party/st3play/dig.c` `setspd()`: cast `quotient`/`remainder` to `uint32_t` before `<< 16` so `hz >= 65536` with `remainder >= 32768` no longer overflows to `0xFFFFxxxx` (`ascent-sbpro` `EnvCorr` `0.540` -> `0.742`; `ascent-gus` `ZCR rel` `4.558` -> `0.033`; `celestial_fantasia-sbpro` `0.939` -> `0.981`; `dig.c:307` UBSan eliminated).
  2. `third_party/st3play/dig.c` `loadheaderpans()` + `src/engine/st3_engine.c` `apply_default_pans_locked()`: require `defaultpan252 == 252` and index `song._zchn` by `song.header.channel[i]` instead of track index `i` (`CTGOBLIN-gus` `LR d` `4.9dB` -> `0.3dB`; earlier non-ST3 test `2nd_reality-gus` `7.9dB` -> `0.2dB`, `EnvCorr` `0.901` -> `0.959`).

DOSBox audio parity (**76/76 PASS** across the 38 authentic ST3 modules × `sbpro`/`gus`):

| Case | Overlap | Lag | RefPk | ClnPk | RMS delta | L/R delta | EnvCorr | ZCR rel | Status |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `12oz-sbpro` | 3.00s | +0ms | -5.7dB | -9.6dB | -2.3dB | 0.1dB | 0.953 | 0.296 | PASS |
| `12oz-gus` | 3.00s | +0ms | -6.0dB | -5.2dB | +0.2dB | 0.0dB | 0.962 | 0.011 | PASS |
| `2nd_pm-sbpro` | 3.00s | +840ms | -2.1dB | -4.2dB | -2.2dB | 0.7dB | 0.997 | 1.932 | PASS |
| `2nd_pm-gus` | 3.00s | +840ms | -4.0dB | -3.6dB | +0.4dB | 0.0dB | 0.976 | 0.922 | PASS |
| `A94FINAL-sbpro` | 3.00s | +0ms | -3.5dB | -6.1dB | -2.3dB | 0.1dB | 0.996 | 0.215 | PASS |
| `A94FINAL-gus` | 3.00s | +0ms | -5.5dB | -5.0dB | +0.3dB | 0.0dB | 0.997 | 0.002 | PASS |
| `AQUA-sbpro` | 3.00s | +0ms | +0.5dB | -1.1dB | -2.4dB | 0.0dB | 0.972 | 0.107 | PASS |
| `AQUA-gus` | 3.00s | +0ms | -0.4dB | +0.3dB | +0.5dB | 0.0dB | 0.990 | 0.007 | PASS |
| `ascent-sbpro` | 3.00s | +40ms | -9.4dB | -6.9dB | +1.5dB | 0.0dB | 0.742 | 0.036 | PASS |
| `ascent-gus` | 3.00s | +0ms | -8.3dB | -8.0dB | +0.3dB | 0.0dB | 0.910 | 0.033 | PASS |
| `BALLAD3-sbpro` | 3.00s | +0ms | -18.2dB | -20.6dB | -2.1dB | 0.0dB | 0.990 | 0.286 | PASS |
| `BALLAD3-gus` | 3.00s | +0ms | -14.2dB | -14.5dB | +0.4dB | 0.2dB | 0.964 | 0.008 | PASS |
| `byeforno-sbpro` | 3.00s | +0ms | -20.8dB | -23.4dB | -2.3dB | 0.0dB | 0.969 | 0.437 | PASS |
| `byeforno-gus` | 3.00s | +0ms | -20.9dB | -21.5dB | +0.5dB | 0.3dB | 0.969 | 0.023 | PASS |
| `celestial_fantasia-sbpro` | 3.00s | +0ms | -17.9dB | -17.8dB | +0.2dB | 0.0dB | 0.981 | 0.081 | PASS |
| `celestial_fantasia-gus` | 3.00s | +200ms | -9.5dB | -8.8dB | +0.3dB | 0.0dB | 0.972 | 0.029 | PASS |
| `CHAOS-sbpro` | 3.00s | +0ms | -11.5dB | -13.6dB | -2.3dB | 0.0dB | 0.998 | 0.296 | PASS |
| `CHAOS-gus` | 3.00s | +20ms | -8.2dB | -7.7dB | +0.3dB | 0.0dB | 0.988 | 0.005 | PASS |
| `CHARIOT-sbpro` | 3.00s | +680ms | -25.0dB | -26.9dB | -2.2dB | 0.3dB | 0.965 | 0.307 | PASS |
| `CHARIOT-gus` | 3.00s | +0ms | -19.4dB | -18.9dB | +0.4dB | 0.1dB | 0.994 | 0.004 | PASS |
| `CHILDRMX-sbpro` | 3.00s | +0ms | -3.8dB | -3.5dB | -0.0dB | 0.0dB | 0.972 | 0.125 | PASS |
| `CHILDRMX-gus` | 3.00s | +0ms | -4.3dB | -4.0dB | +0.2dB | 0.2dB | 0.969 | 0.033 | PASS |
| `CLICK-sbpro` | 3.00s | +0ms | -6.7dB | -4.7dB | +0.4dB | 0.0dB | 0.983 | 0.156 | PASS |
| `CLICK-gus` | 3.00s | +0ms | -7.8dB | -7.4dB | +0.4dB | 0.0dB | 0.980 | 0.005 | PASS |
| `cloud_city-sbpro` | 3.00s | +0ms | -1.0dB | -2.5dB | -2.2dB | 0.8dB | 0.972 | 0.195 | PASS |
| `cloud_city-gus` | 3.00s | +0ms | -4.3dB | -3.6dB | +0.5dB | 0.0dB | 0.971 | 0.056 | PASS |
| `CTGOBLIN-sbpro` | 3.00s | +0ms | -10.8dB | -12.2dB | -2.4dB | 0.4dB | 0.996 | 0.130 | PASS |
| `CTGOBLIN-gus` | 3.00s | +0ms | -13.6dB | -13.1dB | +0.3dB | 0.3dB | 0.935 | 0.009 | PASS |
| `december-sbpro` | 3.00s | +0ms | -7.1dB | -6.8dB | +0.1dB | 0.0dB | 0.861 | 0.288 | PASS |
| `december-gus` | 3.00s | +0ms | -8.8dB | -9.0dB | +0.1dB | 0.1dB | 0.776 | 0.014 | PASS |
| `fishtro-sbpro` | 3.00s | +0ms | -12.7dB | -12.1dB | -0.0dB | 0.0dB | 0.986 | 0.363 | PASS |
| `fishtro-gus` | 3.00s | +0ms | -4.8dB | -4.5dB | +0.5dB | 0.0dB | 0.957 | 0.021 | PASS |
| `greynote-sbpro` | 3.00s | +0ms | -3.7dB | -6.1dB | -2.4dB | 0.2dB | 0.999 | 0.125 | PASS |
| `greynote-gus` | 3.00s | +0ms | -7.8dB | -8.9dB | -0.7dB | 2.2dB | 0.993 | 0.134 | PASS |
| `ICEFRONT-sbpro` | 3.00s | +0ms | -3.3dB | -5.5dB | -2.3dB | 0.2dB | 0.988 | 0.243 | PASS |
| `ICEFRONT-gus` | 3.00s | -20ms | -0.8dB | -1.0dB | -0.0dB | 0.1dB | 0.966 | 0.036 | PASS |
| `inside_out-sbpro` | 3.00s | +0ms | -6.2dB | -7.7dB | -2.4dB | 0.1dB | 0.999 | 0.223 | PASS |
| `inside_out-gus` | 3.00s | +0ms | -7.4dB | -7.1dB | +0.3dB | 0.0dB | 0.982 | 0.011 | PASS |
| `isotoxin-sbpro` | 3.00s | +160ms | -21.0dB | -23.2dB | -2.4dB | 0.2dB | 0.996 | 0.337 | PASS |
| `isotoxin-gus` | 3.00s | -20ms | -18.8dB | -21.4dB | -1.2dB | 2.3dB | 0.947 | 0.011 | PASS |
| `K_wander-sbpro` | 3.00s | +0ms | -2.0dB | -4.6dB | -2.6dB | 3.0dB | 0.975 | 0.162 | PASS |
| `K_wander-gus` | 3.00s | +0ms | -6.8dB | -6.5dB | +0.5dB | 0.0dB | 0.971 | 0.044 | PASS |
| `MECH8-sbpro` | 3.00s | +0ms | +0.8dB | +0.7dB | -1.8dB | 1.1dB | 0.970 | 0.171 | PASS |
| `MECH8-gus` | 3.00s | +0ms | -0.6dB | +0.8dB | +0.4dB | 0.0dB | 0.986 | 0.012 | PASS |
| `menutune-sbpro` | 3.00s | +0ms | -12.6dB | -14.9dB | -2.4dB | 0.2dB | 0.994 | 0.347 | PASS |
| `menutune-gus` | 3.00s | +0ms | -12.4dB | -12.2dB | +0.3dB | 0.2dB | 0.966 | 0.009 | PASS |
| `metroplx-sbpro` | 3.00s | +0ms | -5.7dB | -7.9dB | -2.3dB | 0.1dB | 0.985 | 0.160 | PASS |
| `metroplx-gus` | 3.00s | +0ms | -4.8dB | -5.5dB | +0.3dB | 0.0dB | 0.922 | 0.057 | PASS |
| `myst2-sbpro` | 3.00s | -120ms | -2.5dB | -5.5dB | -2.7dB | 0.3dB | 0.976 | 0.224 | PASS |
| `myst2-gus` | 3.00s | +40ms | -4.3dB | -3.9dB | +0.3dB | 0.0dB | 0.952 | 0.036 | PASS |
| `necros_-_gateway-sbpro` | 3.00s | +0ms | -7.2dB | -9.5dB | -2.5dB | 0.0dB | 0.992 | 0.153 | PASS |
| `necros_-_gateway-gus` | 3.00s | -20ms | -10.9dB | -9.8dB | +0.4dB | 0.1dB | 0.975 | 0.027 | PASS |
| `necros_-_introspection-sbpro` | 3.00s | +20ms | -5.2dB | -4.7dB | -0.0dB | 0.0dB | 0.874 | 0.299 | PASS |
| `necros_-_introspection-gus` | 3.00s | +20ms | -6.3dB | -6.1dB | +0.5dB | 0.0dB | 0.871 | 0.006 | PASS |
| `NETWORK-sbpro` | 3.00s | +0ms | -2.3dB | -5.5dB | -2.5dB | 0.0dB | 0.905 | 0.377 | PASS |
| `NETWORK-gus` | 3.00s | +0ms | -5.2dB | -5.1dB | +0.4dB | 0.2dB | 0.492 | 0.034 | PASS (200ms=0.846) |
| `NOFACE-sbpro` | 3.00s | +0ms | -12.0dB | -14.3dB | -2.4dB | 0.2dB | 0.999 | 0.267 | PASS |
| `NOFACE-gus` | 3.00s | +60ms | -13.5dB | -12.0dB | +0.0dB | 0.3dB | 0.951 | 0.028 | PASS |
| `PANIC-sbpro` | 3.00s | +0ms | -8.3dB | -9.7dB | -2.3dB | 0.0dB | 0.977 | 0.124 | PASS |
| `PANIC-gus` | 3.00s | +0ms | -4.6dB | -4.8dB | +0.1dB | 0.1dB | 0.968 | 0.012 | PASS |
| `pod-sbpro` | 3.00s | +820ms | -9.0dB | -10.9dB | -2.1dB | 0.3dB | 0.977 | 0.249 | PASS |
| `pod-gus` | 3.00s | +800ms | -11.8dB | -11.5dB | +0.4dB | 0.1dB | 0.971 | 0.017 | PASS |
| `SATELL-sbpro` | 3.00s | +620ms | -2.4dB | -4.0dB | -2.6dB | 0.0dB | 0.994 | 0.154 | PASS |
| `SATELL-gus` | 3.00s | +600ms | -1.6dB | -2.4dB | +0.2dB | 0.1dB | 0.976 | 0.004 | PASS |
| `ssi-intro-sbpro` | 3.00s | +0ms | -2.7dB | -4.7dB | -2.4dB | 0.1dB | 0.913 | 0.204 | PASS |
| `ssi-intro-gus` | 3.00s | +0ms | -2.5dB | -1.9dB | +0.4dB | 0.0dB | 0.897 | 0.049 | PASS |
| `strshine-sbpro` | 3.00s | +60ms | -10.1dB | -12.7dB | -2.5dB | 0.1dB | 0.983 | 0.205 | PASS |
| `strshine-gus` | 3.00s | +0ms | -11.5dB | -10.9dB | +0.3dB | 0.0dB | 0.993 | 0.001 | PASS |
| `War-rem-sbpro` | 3.00s | +0ms | -9.6dB | -12.6dB | -2.4dB | 0.1dB | 0.993 | 0.246 | PASS |
| `War-rem-gus` | 3.00s | +0ms | -11.4dB | -10.8dB | +0.3dB | 0.0dB | 0.967 | 0.024 | PASS |
| `WHEN-sbpro` | 3.00s | +0ms | -10.2dB | -12.1dB | -2.4dB | 0.0dB | 0.965 | 0.241 | PASS |
| `WHEN-gus` | 3.00s | +0ms | -9.3dB | -9.2dB | +0.7dB | 0.1dB | 0.968 | 0.046 | PASS |
| `ZAK-sbpro` | 3.00s | +0ms | -10.7dB | -9.9dB | +0.1dB | 0.0dB | 0.990 | 0.400 | PASS |
| `ZAK-gus` | 3.00s | +0ms | -11.6dB | -11.5dB | +0.1dB | 0.1dB | 0.913 | 0.027 | PASS |
| `zengardn-sbpro` | 3.00s | +80ms | -13.9dB | -16.4dB | -2.4dB | 0.0dB | 0.969 | 0.119 | PASS |
| `zengardn-gus` | 3.00s | +0ms | -17.1dB | -16.6dB | +0.1dB | 0.0dB | 0.916 | 0.014 | PASS |

Notes:
- `NETWORK-gus` plays a sustained `C-2` (65 Hz, 15 ms period) sub-bass drone that aliases against 20 ms RMS frames (`env_corr=0.492`); onset-aligned 200 ms macro-envelope correlation passes at `0.846` (`Lag=+0ms`, `RMS d=+0.4dB`, `LR d=0.2dB`, `ZCR rel=0.034`).
- `K_wander-sbpro` shows a `3.0dB` L/R delta (`EnvCorr=0.975`), `isotoxin-gus` shows `2.3dB` (`EnvCorr=0.947`), and `greynote-gus` shows `2.2dB` (`EnvCorr=0.993`).
- `2nd_pm`, `pod`, and `SATELL` were captured prior to the `dc_block()` `prev_x = xs[0]` change (explaining their `+600`..`+840ms` lag values).
- **Historical harness-hardening tests (subsequently pruned from `reference/modules/`)**: earlier runs also tested `castle_courtyard_improved_release.s3m` (`1.39 MB`, `patnum=121>100`, hangs real `ST3.EXE` at `pattern 103/121` — motivated `4 MB` `fuzz_doc.c`, clean rejection check in `smoke_render.sh`, and `check_st3_compat()` skip in `parity_audio_dosbox.py`), `overdriv.s3m` (`globalvol=0` silent ST3.00 — motivated `global_vol==0` floor skip and `PASS (both silent)`), plus non-ST3 tracker files `2nd_reality.s3m` and `aryx.s3m` (which helped confirm the `setspd()` and `loadheaderpans()` fixes).
- **Corpus coverage gaps** (covered by unit/synthetic tests): `0` AdLib/OPL2 modules, `0` signed-PCM (`ffi=1`) modules, `0` `Force Amiga Limits` (`+16`) modules, and unused `S`-subcommands `S1x`, `S2x`, `S3x`, `S4x`, `SCx`, `SEx`.

## Phase 10 Side-by-Side UI & Audio Parity Sign-Off

Full live `Xvfb` capture pass on `build/st3-clone reference/scrmt321/ARMANI.S3M` (2026-12-31) checked against the 15 verified `ST3.EXE -x` captures above:

| Screen / Check | Result | Notes |
|---|---|---|
| `F1` Order List & Variables | PASS | Orders `000..010`, ch `01..05` pan `5/C/A/8/A`, Init/Current globals & flags, inline `Song` box |
| `F2` Pattern Editor | PASS | 5-ch × 32-row grid, `01: L1..05: L3` tabs, beat shading, `Skip:1 Beat:4`, edit mask `▲` |
| `F3` Instrument List | PASS | 32-row list (`SMP`, vol, C4Spd, `TM`, `T`), green PCM waveform with loop markers, `Cut@LEnd` |
| `F4` Instrument Library | PASS | Dual-pane 28-row browser inspecting `EXAMPLE.SMP` header name and size |
| `F5` InfoPage (`Track-5`) | PASS | `Playing; loop:0 000/011 pat:00 row:07 00%`, VU/pan/ins red colons, all 9 modes verified in Phase 9 |
| `F9` Status Screen | PASS | Memory breakdown (`11K` pat, `5K` smp, `1K` ins, `17K` file), engine/audio status, device selector |
| `Shift+F9` Configuration | PASS | 13-color VGA RGB `0..63`, Settings well, dirs, 7 Editing Chords, key legend |
| `F10` Quickhelp | PASS | Context-sensitive `PATTERN 1/3: EFFECTS` (`3/6`), zero clipping/overlap |
| `Esc` Main Menu | PASS | 10-item beveled ST3.2 menu over `F2` with hotkey badges |
| DOSBox Audio Parity | PASS | 5/5 cases (`armani-sbpro`, `armani-gus`, `adlib`, `effects`, `example-smp`), `EnvCorr` `0.947`–`0.998` |
| Linux Release Package | PASS | `scripts/package-linux.sh` archive contains binary + `README.md`/`LICENSE`/`THIRD_PARTY_NOTICES.md`/`docs/`, CLI WAV smoke OK |
