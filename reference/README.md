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

Visual audit of local gitignored captures in `reference/screenshots/` (2026-12-27):

- **Verified genuine ST3 3.21 screens**: `startup.png` (splash screen), `f1-orders.png` (Order List & Variables), `f2-pattern.png` (Pattern Editor), `f3-instruments.png` (Instrument List), `f4-library.png` (Instrument Library), `f5-info.png` (InfoPage), `f9-status.png` (memory/status screen), `f9-setup-shift.png` (`Shift+F9` Configuration), and `f10-help.png` (Quickhelp).
- **Duplicate draft captures identified**: `esc-menu.png` duplicated `f9-setup-shift.png` (pressing `Esc` from `F10` Quickhelp returned to the previous `Shift+F9` screen instead of opening the Main Menu), and `f5-shift-play.png` / `f8-stop.png` duplicated `f1-orders-cursor.png`. Fixed in `scripts/capture_st3_dosbox.sh` by dismissing the startup splash with `SPACE`, switching to `F2` before `Esc`, and deduplicating `capture-manifest.tsv`.
- **Key ST3 3.21 parity observations**:
  - Header shows Song/Instrument/Order/Pattern/Row/Channel/Tempo/Speed/Baseoctave and shortcut summary (`ESC`, `F1..F4`, `F10`, `CTRL-L`, `CTRL-Q`, `F5/F8`).
  - `F2` displays 5 channels (`01: L1`..`05: L3`) with beat-row shading every 4 rows; `st3-clone` uses a 4-channel 80×25 text-grid layout with full 13-character cells.
  - `F3` shows a 32-row instrument list with type/vol/c2spd/flags and right-side details; `F4` opens the file/sample browser for the active instrument slot.
  - `Shift+F9` exposes soundcard selection, mono/stereo mixing rates, screen color palette editor, directories, and editing chords.
  - `F10` Quickhelp documents `Alt+F1..F8` channel toggles, `Alt+F9` mute current channel, and `Alt+F10` toggle all channels.
