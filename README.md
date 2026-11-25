# st3-clone

A planned Scream Tracker 3 clone.

- **Replayer engine**: [st3play](https://github.com/8bitbubsy/st3play) (BSD-3-Clause, vendored in `third_party/st3play/`)
- **GUI architecture reference**: [Schism Tracker](https://github.com/schismtracker/schismtracker) (GPL-2.0-or-later)
- **Behavior/UI reference**: Scream Tracker 3.21 (`ST3.DOC`/`TECH.DOC`/DOSBox captures), reference only

## Status

- Planning document: [docs/PLAN.md](docs/PLAN.md)
- Vendored st3play core + engine adapter + SDL audio playback
- WAV render with fixed-window/loop-aware behavior; parity checked against st3play reference
- SDL2 text-grid shell with F1-F5/F9/F10 pages, seek/play keys, pattern/order/instrument/global editing, undo/redo, save/save-as/reload, setup/device info
- Smoke tests: `bash tests/smoke_render.sh`

## Build

Dependencies: SDL2, CMake, a C compiler, Python 3/NumPy for tests.

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/st3-clone [path/to/module.s3m]
./build/st3-clone module.s3m --render-wav out.wav --wav-seconds 30 --wav-rate 44100
./build/st3-clone module.s3m --save-s3m out.s3m
```

See [docs/USER_GUIDE.md](docs/USER_GUIDE.md) for keys and CLI notes.

## License

Project code is GPL-2.0-or-later. See [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
