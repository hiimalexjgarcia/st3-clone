# AGENTS.md

Guidance for agents working in `st3-clone`, a Scream Tracker 3-inspired tracker.

## Project context

- **Playback engine**: vendored [st3play](https://github.com/8bitbubsy/st3play) in `third_party/st3play/` (BSD-3-Clause). Keep upstream notices intact; treat as vendored dependency with minimal, deliberate changes.
- **GUI/architecture reference**: [Schism Tracker](https://github.com/schismtracker/schismtracker) (GPL-2.0-or-later). This repo may derive/reference its patterns, but do **not** submit LLM-generated patches to Schism Tracker upstream.
- **Behavior/UI reference**: Scream Tracker 3.21 (`ST3.DOC`, `TECH.DOC`, DOSBox captures). Original ST3 binaries/docs/modules are reference-only; never redistribute, commit, or package them.
- **License**: project code is GPL-2.0-or-later. See [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Build and test

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Useful commands:

```bash
bash tests/smoke_render.sh                  # render/save smoke; uses ST3_TEST_S3M/ST3_TEST_ARMANI if set
cmake -S . -B build-asan -DST3_SANITIZE=ON  # ASan+UBSan build
cmake --build build-asan -j
ctest --test-dir build-asan -R "doc_unit|fuzz_doc_smoke" --output-on-failure
./build/st3-clone [module.s3m]
./build/st3-clone module.s3m --render-wav out.wav --wav-seconds 30 --wav-rate 44100
./build/st3-clone module.s3m --save-s3m out.s3m
```

Dependencies: SDL2, CMake, C compiler; Python 3 + NumPy for smoke/render tests.

## Key paths

- [docs/PLAN.md](docs/PLAN.md) - roadmap, phase status, risks, next steps. Update when completing meaningful work.
- [docs/USER_GUIDE.md](docs/USER_GUIDE.md) - user-facing keys and CLI.
- [src/app/main.c](src/app/main.c) - SDL2 text-grid UI, input handling, page rendering.
- [src/engine/st3_engine.c](src/engine/st3_engine.c) / [src/engine/st3_engine.h](src/engine/st3_engine.h) - st3play adapter, playback state, lock/render/WAV.
- [src/engine/st3_audio_sdl.c](src/engine/st3_audio_sdl.c) - SDL audio device/callback; honors `ST3_AUDIO_DEVICE`.
- [src/engine/st3_doc.c](src/engine/st3_doc.c) / [src/engine/st3_doc.h](src/engine/st3_doc.h) - S3M parse/decode/encode/write-back/save.
- [tests/](tests/) - `smoke_render.sh`, `test_doc.c`, `fuzz_doc.c`, `run_fuzz_smoke.sh`, `tests/corpus/`.
- [scripts/capture_st3_dosbox.sh](scripts/capture_st3_dosbox.sh) + [scripts/xsend.py](scripts/xsend.py) - draft DOSBox-X/Xvfb ST3 reference capture automation; writes gitignored captures to `reference/screenshots/`.
- [reference/README.md](reference/README.md) - reference-only materials checklist.

## Constraints and gotchas

- **st3play is global-stateful/not reentrant**. Preserve engine/audio lock discipline. Avoid widening global-state assumptions; symbol/global isolation is still required before deeper Schism integration.
- **`ARMANI.S3M` loops infinitely**. Never use unbounded WAV render for it; use fixed-window/capped comparisons.
- **Edits currently apply via write-back + engine reload**. Preserve playback order/row/playing state where practical. Safer live-apply lock discipline is future work.
- **Reference captures are drafts unless verified**. DOSBox automation can produce duplicate/wrong state captures; sanity-check before using as parity truth.
- **Do not commit reference-only artifacts**. `reference/screenshots/`, original ST3 files, and local build/dist dirs are gitignored by policy.
- **Keep changes narrow and testable**. Prefer adding/updating tests in `tests/` for parser/edit/render behavior.

## Validation expectations

- For code changes, run build + `ctest --test-dir build --output-on-failure`.
- For UI/parity changes, cross-check `ST3.DOC`/`TECH.DOC` and verified DOSBox captures; document observed behavior when relevant.
- For packaging/CI changes, keep license/notice files included in artifacts.