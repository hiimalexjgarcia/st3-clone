# st3-clone User Guide

## Build

Dependencies: SDL2 development headers, CMake, C compiler, Python 3 (stdlib only, for smoke/fuzz tests).

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Packaging scripts:
- Linux: `bash scripts/package-linux.sh`
- macOS: `bash scripts/package-macos.sh`
- Windows (MSYS2 UCRT64): `bash scripts/package-windows.sh`

## Run

```bash
./build/st3-clone [module.s3m]
```

## CLI

```bash
./build/st3-clone module.s3m --render-wav out.wav --wav-seconds 30 --wav-rate 44100 --soundcard gus
./build/st3-clone module.s3m --save-s3m out.s3m
```

Notes:
- `--soundcard` accepts `gus` (default), `sbpro`, or `auto`.
- `--wav-seconds` defaults to 30. `ARMANI.S3M` loops infinitely; use a fixed window for comparisons.
- `ST3_AUDIO_DEVICE=name` selects an SDL audio output device at startup (overrides saved config device).
- Interactive GUI loads/saves config from `ST3_CONFIG_PATH`, else `$XDG_CONFIG_HOME/st3-clone/config.ini`, else `~/.config/st3-clone/config.ini` (not used by `--render-wav` or `--save-s3m`).
- Optional DOSBox audio parity harness (requires local `dosbox`, `Xvfb`, and `reference/scrmt321/ST3.EXE`): `python3 -B scripts/parity_audio_dosbox.py --check && python3 -B scripts/parity_audio_dosbox.py --seconds 6`.

## Keys

- `F1` Orders/Globals, `F2` Pattern, `F3` Instruments, `F4` Instrument Library, `F5` Info, `F9` Status, `Shift+F9` Setup, `F10` Help
- `F5`/`Shift+F5` Play song, `F6` Play current pattern (looped), `Shift+F6` Play from current order
- `F7` Play from mark/cursor (keeps pattern loop when active), `Shift+F7` Set/clear mark, `Space` Pause / stop active audition, `F8` Stop, `Shift+F8` Reload sounds, `Esc` Main Menu (`File...`, `Play...`, `Miscellaneous...`, `Status`, `Settings`, Views, `Help`; quick keys `N`/`L`/`S`/`W`/`E`/`Q`)
- `Left/Right` Order seek (Status/other pages; on `F5` InfoPage scrolls channels), `Home` Restart (non-pattern/instrument/library/setup/help pages)
- `Ctrl+R` Load module dialog, `Ctrl+N` New/clear song, `Ctrl+Shift+N` Song name, `Ctrl+S` Save (without interrupting live playback), `Ctrl+W`/`Ctrl+Shift+S` Save As dialog, `Ctrl+E` Export WAV dialog, `Ctrl+Q` Quit (dirty/overwrite actions open `Yes`/`No` confirmation dialogs)
- `Ctrl+Z` Undo, `Ctrl+Y` or `Ctrl+Shift+Z` Redo, `Ctrl+P` Approximate song length dialog (stops playback first per `WHATSNEW.321`)
- File dialogs (`Ctrl+R`/`Ctrl+W`/`Ctrl+E`/`Esc`): `Up/Dn/PgUp/PgDn/Home/End` move, `Enter` open dir/select file, `Bksp` parent dir, `R` refresh, `N` filename prompt (Save As / Export WAV), `T` path text prompt, `Esc` cancel
- Pattern (`F2`): qwerty note (auto-fills active `Ins` and masked `Vol`/`Cmd` when enabled, auditions), `1` note cut/off (`^^.`), `.` clear field respecting edit mask, `A-Z` effect command, hex ins/vol/info (`.00` empty), `,` toggle edit mask on `Ins`/`Vol`/`Cmd` (bottom `▲` markers), `<`/`>` instrument, `*`/`/` (or `F11`/`F12`) base octave, `{`/`}` global speed, `+/-` (or `[/]` / `Ctrl+Left/Right`) switch pattern (`Shift+`/`-` ±4), `Alt+0..8` cursor skip (affects `Up`/`Down`/`Bksp`), `Ctrl+Home`/`Ctrl+End` 1-row step, 3-stage `Home`/`End` (`field -> row -> first/last ch`), `Ins`/`Del` insert/delete row (`Shift`: all channels, chord mode: chord channels), `Enter` pick up defaults, `4`/`8` audition note/row, `Shift+Q..L` enter default note with ins `1..19`, `Shift+Z..M` select chord (`:` disable), `Alt+N` toggle polychannel (`M`, `Bksp` steps back), `Alt+T`/`Alt+R` pin/reset up to 4 stationary channels, `Ctrl+1..9`/`Ctrl+0`/`Ctrl+B` beat bar spacing (and `PgUp`/`PgDn` step), `MOD edit mode` (from `F1`) highlights incompatible cells red, `Ctrl+Ins` add pattern, `Ctrl+D` clone pattern, `Ctrl+Del` delete pattern, `Ctrl+Enter`/`Ctrl+Bksp` pattern snapshot undo (auto-saved on area ops), `Tab`/`Shift+Tab` channel (note/order/global/instrument edits patch live in-memory)
- Pattern areas (`F2`): `Alt+D` quick 16/32/64 (`beat*4`) select, `Alt+B`/`Alt+E` begin/end, `Alt+L` whole channel (`2×`: whole pattern), `Alt+U` unmark (`2×`: empty clipboard), `Alt+C` copy, `Alt+P` paste non-empty fields, `Alt+O` overwrite verbatim (ch/pat aligned), `Alt+M` mix paste (empty fields), `Alt+H` overwrite notes/ins keeping vol/cmd, `Alt+Y` swap area with cursor, `2×Alt+Z` erase area, `2×Alt+X` erase cmd/info, `Alt+Q`/`Alt+A` transpose ±1 semitone, `Alt+V`/`Alt+W` set vol (`W`: notes only), `Alt+S` set ins, `Alt+I`/`Alt+J` scale vol `3/2`/`2/3`, `Alt+F`/`Alt+G` double/halve length, `Alt+K` linear volume slide
- Global channels (any screen): `Alt+F1..F8` toggle channel 1..8 mute, `Alt+F9` toggle current channel mute, `Alt+F10` solo/unsolo current channel, `Ctrl+Shift+M` unmute all
- `F1`: `Tab`/`Shift+Tab` switch zone (`Orders`/`Channels`/`Globals`/`Song`); **Orders**: `0-9` decimal pattern order, `+/-` (`++`/`--`), `Ins/Del` insert/delete, `Enter`/`G` open pattern in `F2`, `S/s` speed, `T/t` tempo; **Channels**: `Left/Right` switch map/pan, `+/-`/`Enter`/`Space` cycle mapping (`L1..R8`/`R1..R8`/`A1..A9`/`--`), `0-F` set default pan, `Del`/`.` clear; **Globals**: `+/-`/`Enter`/`Space` adjust/toggle `Tempo`, `Speed`, `GlobalVol`, `MasterVol`, `Vol0 Opt`, `Amiga Limits`, `Fast Volslides`, `MOD edit mode`, `UltraClick` (`16/24/32`), `Stereo`, hex `0-F` on rows `0-3`; **Song**: `Enter` rename song (all live-patched except `UltraClick` reload)
- `F3`: 32-row list (`Name`/`Type`/`Vol`/`C4Spd`/`TM`/`T`) + `Tab` right subwindow (PCM waveform preview + loop markers, or 12-row OPL2 Mod/Car bitfield editor; drums `3-7` note ST3.21 silence); `Enter` opens `F4` library (returns to `F3` on load) or edits numeric `Vol`/`C4Spd`/`LBeg`/`LEnd`, `Shift+Enter` rename slot, `Ins` add slot, `Del`/`Alt+D` clear slot, `Ctrl+Del` delete + remap, `a` on `Type` / `Ctrl+A` init AdLib, `Ctrl+L` open `F4` directly, `C4Spd`: `+`/`-` (`2x`/`/2`, `Shift` `±50`), `*` reset `8363`, `/` tune from note; `TM`/`T` piano keys audition (rotating ch `0..7` / ch `0`), `T`/`Shift+T` play/loop `C-4`, `.`/`Space` stop audition; `Alt+O`/`Alt+W` save `.smp`/`.s3i` header or raw, `Alt+M` maximize, `Alt+A` flip Amiga/PC, `Alt+L` cut sample to loop end, `Alt+X`/`Alt+S` exchange/swap instruments, `Alt+V` sample text view (`Esc`/`Alt+V` close, arrows/`PgUp`/`PgDn` scroll, `Alt+A` flip)
- `F4`: dual-pane browser with `SCRS`/`SCRI`/`WAV` header inspection; `Up/Dn/PgUp/PgDn/Home/End` navigate, `Enter` open dir or load `.smp`/`.s3i`/`.wav` into target slot, `Alt+G` change directory, `Bksp` parent dir, `R` refresh, `Left/Right` select target slot
- `F5` InfoPage: `4`/`8`/`6` upper VU channel presets (`4`/`8`/`16`), `Up`/`Down` adjust VU height (`4..16`), `PgUp`/`PgDn` select bottom mode (`None`, `Track-5`, `Track-8`, `Track-18`, `ChannelScope`, `SOutputScope`, `NoteSpectrum`, `NoteDots8`, `Values`), global `Ctrl+T` cycles `Track-5`/`Track-8`/`Track-18`, `Left`/`Right` scroll visible channels, `+/-` seek playing order, `Home` restart order `0`, `Alt+S` toggle stereo
- `F9` Status: song memory breakdown (`Patterns`, `Samples`, `Instruments`, `Song`, `S3M File`) + engine/audio status; `1-8` select audio device
- `F10` Quickhelp: context-sensitive help matching the active screen (`F1`, `F2` 3 pages cycled by `F10`, `F3`/`F4`, Global/`F5`/`Shift+F9`); `PgUp`/`PgDn`/`Left`/`Right` browse all 6 pages, `Esc`/`F10` return
- `Shift+F9` Configuration: `Tab`/`Shift+Tab` switch zones (**Settings**: `Soundcard`, `Mix Rate`, `Buffer`, `Palette`, `Font`, `Win Scale`, `0`/`1-8` audio device; **Screen colors**: 13-color VGA RGB `0..63` editor with `0-9` decimal entry, `+/-` brightness, `[/]`/`Enter` channel adjust, `D` default palette; **Dirs**: default `Instrument dir` and `Song directory`, `Enter` edit, `Del`/`Bksp` clear; **Editing Chords**: 7 chord slots, `Enter` edit name/note, `+/-`/`Space` cycle note, `Del`/`.` clear); `S` save config INI, `R` restore all defaults

## Reference / Legal

Original Scream Tracker 3 binaries/docs/modules are reference-only and not redistributed. See [reference/README.md](../reference/README.md), [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md), and [LICENSE](../LICENSE).
