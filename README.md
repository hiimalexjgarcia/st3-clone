# st3-clone

A planned Scream Tracker 3 clone.

- **Replayer engine**: [st3play](https://github.com/8bitbubsy/st3play) (BSD-3-Clause, vendored in `third_party/st3play/`)
- **GUI architecture reference**: [Schism Tracker](https://github.com/schismtracker/schismtracker) (GPL-2.0-or-later)
- **Behavior/UI reference**: Scream Tracker 3.21 (`ST3.DOC`/`TECH.DOC`/DOSBox captures), reference only

## Status

Phase 1 scaffold implemented:

- Planning document: [docs/PLAN.md](docs/PLAN.md)
- Vendored st3play core sources + engine adapter skeleton
- Minimal SDL2/SDL_ttf shell with F1-F5/F9/F10 placeholder pages
- CMake build

Audio playback, editing, and full ST3 page behavior are planned next.

## Build

Dependencies: SDL2, SDL2_ttf, CMake, a C compiler.

```bash
cmake -S . -B build
cmake --build build -j
./build/st3-clone [path/to/module.s3m]
```

## License

Project code is GPL-2.0-or-later. See [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
