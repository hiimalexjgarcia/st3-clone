#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$ROOT/dist/linux"
rm -rf "$OUT"
mkdir -p "$OUT"
cmake -S "$ROOT" -B "$ROOT/build-pkg" -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT/build-pkg" -j
cp "$ROOT/build-pkg/st3-clone" "$OUT/"
cp "$ROOT/README.md" "$ROOT/LICENSE" "$ROOT/THIRD_PARTY_NOTICES.md" "$OUT/"
cp -r "$ROOT/docs" "$OUT/docs"
tar -C "$ROOT/dist" -czf "$ROOT/dist/st3-clone-linux-x86_64.tar.gz" linux
echo "packaged: $ROOT/dist/st3-clone-linux-x86_64.tar.gz"
