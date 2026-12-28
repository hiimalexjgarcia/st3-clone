#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$ROOT/dist/windows"
rm -rf "$OUT"
mkdir -p "$OUT"

CMAKE_ARGS=(-DCMAKE_BUILD_TYPE=Release)
if command -v ninja >/dev/null 2>&1; then
  CMAKE_ARGS+=(-G Ninja)
fi
if [ -n "${MSYSTEM:-}" ] && command -v gcc >/dev/null 2>&1; then
  CMAKE_ARGS+=(-DCMAKE_EXE_LINKER_FLAGS=-static-libgcc)
fi

cmake -S "$ROOT" -B "$ROOT/build-pkg" "${CMAKE_ARGS[@]}"
cmake --build "$ROOT/build-pkg" -j

EXE="$ROOT/build-pkg/st3-clone.exe"
if [ ! -f "$EXE" ]; then
  EXE="$ROOT/build-pkg/Release/st3-clone.exe"
fi
cp "$EXE" "$OUT/st3-clone.exe"
cp "$ROOT/README.md" "$ROOT/LICENSE" "$ROOT/THIRD_PARTY_NOTICES.md" "$OUT/"
cp -r "$ROOT/docs" "$OUT/docs"

# Bundle SDL2.dll and any non-system MSYS2/MinGW runtime DLLs.
if command -v ldd >/dev/null 2>&1; then
  while IFS= read -r dll; do
    [ -n "$dll" ] && [ -f "$dll" ] || continue
    case "$dll" in
      /ucrt64/bin/*|/mingw64/bin/*|/clang64/bin/*)
        cp -n "$dll" "$OUT/" || true
        ;;
    esac
  done < <(ldd "$OUT/st3-clone.exe" | awk '$3 ~ /^\// {print $3}')
fi

if [ ! -f "$OUT/SDL2.dll" ]; then
  for cand in /ucrt64/bin/SDL2.dll /mingw64/bin/SDL2.dll /clang64/bin/SDL2.dll; do
    if [ -f "$cand" ]; then
      cp "$cand" "$OUT/SDL2.dll"
      break
    fi
  done
fi

PYTHON="${PYTHON:-$(command -v python3 || command -v python)}"
ARCHIVE="$ROOT/dist/st3-clone-windows-x86_64.zip"
"$PYTHON" - "$OUT" "$ARCHIVE" <<'PY'
import os, sys, zipfile
src_dir, archive = sys.argv[1], sys.argv[2]
with zipfile.ZipFile(archive, 'w', compression=zipfile.ZIP_DEFLATED) as zf:
  for root, _, files in os.walk(src_dir):
    for name in sorted(files):
      full = os.path.join(root, name)
      arc = os.path.join('windows', os.path.relpath(full, src_dir))
      zf.write(full, arc)
PY
echo "packaged: $ARCHIVE"
