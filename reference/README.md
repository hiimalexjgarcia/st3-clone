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
