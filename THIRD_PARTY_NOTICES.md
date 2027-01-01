# Third-Party Notices

This project is licensed under GPL-2.0-or-later. It includes or derives work from third-party projects with compatible licenses. Retain these notices in source and binary distributions as applicable.

## st3play

- Upstream: https://github.com/8bitbubsy/st3play
- Pinned commit: `c29e95de164a089e62b7c74c0214e302c7a5c1e7`
- License: BSD 3-Clause
- Used for: S3M playback/replay engine reference and vendored core implementation.
- Local modifications in `third_party/st3play/dig.c`: fixed unsigned 32-bit shift overflow in `setspd()` (when `hz >= 65536` and `remainder >= 32768`), and guarded/remapped `loadheaderpans()` to require `defaultpan252 == 252` and index `song._zchn` by `song.header.channel[i]` instead of track index `i`.

Copyright (c) 2023-2026, Olav Sørensen
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

## Schism Tracker (UX/architecture reference only)

- Upstream: https://github.com/schismtracker/schismtracker
- Reference commit: `5c96862b2796f7ec950404412fa384a19f27859b`
- License: GPL-2.0-or-later
- Used for: tracker GUI/backend design reference only. No Schism Tracker source files are currently vendored or forked; `src/app/` uses a standalone custom SDL2 text-grid UI. If any Schism source files are ever copied or adapted later, retain their copyright and GPL license headers and document them here.

## Scream Tracker 3.21 reference materials

- Source: https://archive.org/details/scrmt321_zip
- Contents used as reference: `ST3.EXE`, `ST3.DOC`, `TECH.DOC`, sample modules.
- Status: proprietary/abandonware reference materials. Not redistributed by this project. Use for behavioral/format reference and private local capture only.
