# st3-clone

A cross-platform **Scream Tracker 3.21 clone** written in C11 and SDL2, targeting UI and playback parity with original ST3.21 alongside documented cross-platform exceptions and additive quality-of-life (QoL) features.

- **Playback engine**: vendored [st3play](https://github.com/8bitbubsy/st3play) (`third_party/st3play/`, BSD-3-Clause)
- **Behavior/UI reference**: Scream Tracker 3.21 (`ST3.DOC`, `TECH.DOC`, `WHATSNEW.321`, DOSBox captures), reference only
- **Historical provenance note**: no Schism Tracker source code is vendored or forked

## Features

- **80×50 VGA CP437 display**: 3D beveled panels, authentic ST3.21 `ST3 Classic` tan/olive palette with 13-color RGB (`0..63`) customizer, 4 alternate presets, thin/bold font toggle, and `1x–3x` HiDPI-safe scaling.
- **Full ST3.21 screen set**:
  - `F1` Order List & Global Variables (32-ch mapping, default pan, live-patched header/flags, inline song name)
  - `F2` Pattern Editor (5-ch × 32-row grid, edit mask, polychannel, stationary channels, chord mode, default note playing, full `Alt+*` area operations, snapshot undo + multi-step `Ctrl+Z`/`Ctrl+Y`, `MOD edit mode`)
  - `F3` Instrument List (32-row list, PCM waveform preview, OPL2 FM bitfield editor, `.SMP`/`.S3I` `SCRS`/`SCRI` I/O, sample tools)
  - `F4` Instrument Library (dual-pane cross-platform browser for `.smp`/`.s3i`/`.wav`)
  - `F5` InfoPage (live 4–16 VU equalizers, pan hex, instrument readout, `Track-5`/`8`/`18`, `ChannelScope`, `SOutputScope`, `NoteSpectrum`, `NoteDots8`, `Values`)
  - `F9` Status (memory stats, audio devices), `Shift+F9` Configuration (settings, colors, dirs, chords), `F10` Context-Sensitive Quickhelp (6 pages), and `Esc` Main Menu with submenus and dirty/overwrite confirmations
- **Audio & CLI**: SDL2 audio output, GUS/SB Pro/OPL2 playback via `st3play`, non-destructive live patching, built-in WAV export, and DOSBox audio parity verified across SB Pro, GUS, OPL2, S3M effects, and `EXAMPLE.SMP` (`EnvCorr` `0.947`–`0.998`).

## Build and Test

Dependencies: SDL2 development headers, CMake (>= 3.16), a C11 compiler, and Python 3 (stdlib only, for tests and parity scripts).

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/st3-clone [path/to/module.s3m]
./build/st3-clone module.s3m --render-wav out.wav --wav-seconds 30 --wav-rate 44100 --soundcard gus
./build/st3-clone module.s3m --save-s3m out.s3m
```

See [docs/USER_GUIDE.md](docs/USER_GUIDE.md) for the complete manual and [docs/PLAN.md](docs/PLAN.md) for the architecture and roadmap.

## License

Project code is **GPL-2.0-or-later**. See [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
