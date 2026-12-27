# st3-clone User Guide

## Build

Dependencies: SDL2 development headers, CMake, C compiler, Python 3 (tests), NumPy (smoke render tests).

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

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
- `ST3_AUDIO_DEVICE=name` selects an SDL audio output device at startup.

## Keys (MVP)

- `F1` Orders/Globals, `F2` Pattern, `F3` Instruments, `F4` Library stub, `F5` Info, `F9` Status, `Shift+F9` Setup, `F10` Help
- `F5`/`Shift+F5` Play song, `F6` Play (MVP: from current order), `Shift+F6` Play from current order
- `F7` Play from mark/cursor, `Shift+F7` Set/clear mark, `Space` Pause, `F8` Stop, `Esc` Main menu
- `Left/Right` Order seek (non-pattern pages), `Home` Restart (non-pattern pages)
- `Ctrl+R` Load module prompt, `Ctrl+N` New/clear song, `Ctrl+Shift+N` Song name, `Ctrl+S` Save, `Ctrl+W`/`Ctrl+Shift+S` Save As, `Ctrl+Q` Quit
- `Ctrl+Z` Undo, `Ctrl+Y` or `Ctrl+Shift+Z` Redo, `Ctrl+P` Approx length (stderr)
- Pattern (F2): qwerty note (note column), `.` note cut (note column), `A-Z` effect command (command column), hex ins/vol/info, `[/]` or `Ctrl+Left/Right` switch pattern, `Tab`/`Shift+Tab` channel, `F11/F12` octave, `+/-` edit step
- F1: `Enter` open pattern at order, `Ins/Del` order insert/delete, hex edit, `S/s` speed, `T/t` tempo, `G/g` global volume (`Shift` increments, lowercase decrements)
- F3: `Enter` rename instrument
- F9/Shift+F9: `1-8` select audio device

## Reference / Legal

Original Scream Tracker 3 binaries/docs/modules are reference-only and not redistributed. See [reference/README.md](../reference/README.md), [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md), and [LICENSE](../LICENSE).
