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
./build/st3-clone module.s3m --render-wav out.wav --wav-seconds 30 --wav-rate 44100
./build/st3-clone module.s3m --save-s3m out.s3m
```

Notes:
- `--wav-seconds` defaults to 30. `ARMANI.S3M` loops infinitely; use a fixed window for comparisons.
- `ST3_AUDIO_DEVICE=name` selects an SDL audio output device at startup (overrides saved config device).
- Interactive GUI loads/saves config from `ST3_CONFIG_PATH`, else `$XDG_CONFIG_HOME/st3-clone/config.ini`, else `~/.config/st3-clone/config.ini` (not used by `--render-wav` or `--save-s3m`).

## Keys

- `F1` Orders/Globals, `F2` Pattern, `F3` Instruments, `F4` Instrument Library, `F5` Info, `F9` Status, `Shift+F9` Setup, `F10` Help
- `F5`/`Shift+F5` Play song, `F6` Play current pattern (looped), `Shift+F6` Play from current order
- `F7` Play from mark/cursor (keeps pattern loop when active), `Shift+F7` Set/clear mark, `Space` Pause / stop active audition, `F8` Stop, `Esc` Main menu (`N` New, `L` Load, `S` Save, `W` Save As, `E` Export WAV, `Q` Quit)
- `Left/Right` Order seek (non-pattern/instrument/library/setup pages), `Home` Restart (non-pattern/instrument/library/setup pages)
- `Ctrl+R` Load module dialog, `Ctrl+N` New/clear song, `Ctrl+Shift+N` Song name, `Ctrl+S` Save (without interrupting live playback), `Ctrl+W`/`Ctrl+Shift+S` Save As dialog, `Ctrl+E` Export WAV dialog, `Ctrl+Q` Quit
- `Ctrl+Z` Undo, `Ctrl+Y` or `Ctrl+Shift+Z` Redo, `Ctrl+P` Approx length (stderr)
- File dialogs (`Ctrl+R`/`Ctrl+W`/`Ctrl+E`/`Esc`): `Up/Dn/PgUp/PgDn/Home/End` move, `Enter` open dir/select file, `Bksp` parent dir, `R` refresh, `N` filename prompt (Save As / Export WAV), `T` path text prompt, `Esc` cancel
- Pattern (`F2`): qwerty note (auto-fills active `Ins` and masked `Vol`/`Cmd` when enabled, auditions), `.` note cut (`^^.`), `A-Z` effect command, hex ins/vol/info (`.00` empty), `,` toggle edit mask on `Ins`/`Vol`/`Cmd` (bottom `▲` markers), `Alt+N` toggle polychannel (`M`), `Alt+T`/`Alt+R` pin/reset up to 4 stationary channels, `Ctrl+1..9`/`Ctrl+0`/`Ctrl+B` beat bar spacing (and `PgUp`/`PgDn` step), `MOD edit mode` (from `F1`) highlights incompatible cells red, `[/]` or `Ctrl+Left/Right` switch pattern, `Ctrl+Ins` add pattern, `Alt+D` clone pattern, `Ctrl+Del` delete pattern, `Tab`/`Shift+Tab` channel, `F11/F12` octave, `+/-` edit step (note/order/global/instrument edits patch live in-memory)
- Pattern blocks (`F2`): `Alt+B` begin, `Alt+E` end, `Alt+U` unmark, `Alt+C` copy, `Alt+O` overwrite paste, `Alt+P` mix paste, `Alt+Z` clear, `Alt+Q` transpose +1 semitone, `Alt+A` transpose -1 semitone
- Pattern channels (`F2`): `Alt+M`/`Alt+F9` toggle mute, `Alt+S`/`Alt+F10` solo/unsolo channel, `Alt+0` clear all mutes
- `F1`: `Tab`/`Shift+Tab` switch zone (`Orders`/`Channels`/`Globals`/`Song`); **Orders**: `0-9` decimal pattern order, `+/-` (`++`/`--`), `Ins/Del` insert/delete, `Enter`/`G` open pattern in `F2`, `S/s` speed, `T/t` tempo; **Channels**: `Left/Right` switch map/pan, `+/-`/`Enter`/`Space` cycle mapping (`L1..R8`/`R1..R8`/`A1..A9`/`--`), `0-F` set default pan, `Del`/`.` clear; **Globals**: `+/-`/`Enter`/`Space` adjust/toggle `Tempo`, `Speed`, `GlobalVol`, `MasterVol`, `Vol0 Opt`, `Amiga Limits`, `Fast Volslides`, `MOD edit mode`, `UltraClick` (`16/24/32`), `Stereo`, hex `0-F` on rows `0-3`; **Song**: `Enter` rename song (all live-patched except `UltraClick` reload)
- `F3`: 32-row list (`Name`/`Type`/`Vol`/`C4Spd`/`TM`/`T`) + `Tab` right subwindow (PCM waveform preview + loop markers, or 12-row OPL2 Mod/Car bitfield editor; drums `3-7` note ST3.21 silence); `Enter` opens `F4` library (returns to `F3` on load) or edits numeric `Vol`/`C4Spd`/`LBeg`/`LEnd`, `Shift+Enter` rename slot, `Ins` add slot, `Del`/`Alt+D` clear slot, `Ctrl+Del` delete + remap, `a` on `Type` / `Ctrl+A` init AdLib, `Ctrl+L` open `F4` directly, `C4Spd`: `+`/`-` (`2x`/`/2`, `Shift` `±50`), `*` reset `8363`, `/` tune from note; `TM`/`T` piano keys audition (rotating ch `0..7` / ch `0`), `T`/`Shift+T` play/loop `C-4`, `.`/`Space` stop audition; `Alt+O`/`Alt+W` save `.smp`/`.s3i` header or raw, `Alt+M` maximize, `Alt+A` flip Amiga/PC, `Alt+X`/`Alt+S` exchange/swap instruments, `Alt+V` sample text view (`Esc`/`Alt+V` close, arrows/`PgUp`/`PgDn` scroll, `Alt+A` flip)
- `F4`: dual-pane browser with `SCRS`/`SCRI`/`WAV` header inspection; `Up/Dn/PgUp/PgDn/Home/End` navigate, `Enter` open dir or load `.smp`/`.s3i`/`.wav` into target slot, `Alt+G` change directory, `Bksp` parent dir, `R` refresh, `Left/Right` select target slot
- `F9`: `1-8` select audio device
- `Shift+F9` Setup: `Up/Dn` select option (`Soundcard`, `Mix Rate`, `Buffer`, `Palette` [`ST3 Classic` default, `ST3 Blue`, `Dark Slate`, `Amber CRT`, `Green CRT`], `Font` [`8x8 Thin`/`8x8 Bold`], `Win Scale` [`1x`-`3x` on an 80×50 640×400 grid]), `Left/Right`/`Enter` change, `0` default audio device, `1-8` select audio device, `S` save config, `R` restore defaults

## Reference / Legal

Original Scream Tracker 3 binaries/docs/modules are reference-only and not redistributed. See [reference/README.md](../reference/README.md), [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md), and [LICENSE](../LICENSE).
