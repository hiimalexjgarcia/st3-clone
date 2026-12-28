#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ARCH="$(uname -m)"
OUT="$ROOT/dist/macos"
rm -rf "$OUT"
mkdir -p "$OUT"

cmake -S "$ROOT" -B "$ROOT/build-pkg" -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT/build-pkg" -j

BIN="$OUT/st3-clone"
cp "$ROOT/build-pkg/st3-clone" "$BIN"
cp "$ROOT/README.md" "$ROOT/LICENSE" "$ROOT/THIRD_PARTY_NOTICES.md" "$OUT/"
cp -r "$ROOT/docs" "$OUT/docs"

# Bundle non-system libSDL2 dylib(s) when linked from Homebrew/custom prefix.
if command -v otool >/dev/null 2>&1 && command -v install_name_tool >/dev/null 2>&1; then
  while IFS= read -r dep; do
    case "$dep" in
      /System/*|/usr/lib/*|"") continue ;;
    esac
    if [[ "$dep" == *libSDL2*.dylib ]] && [ -f "$dep" ]; then
      mkdir -p "$OUT/lib"
      base="$(basename "$dep")"
      cp "$dep" "$OUT/lib/$base"
      chmod u+w "$OUT/lib/$base" "$BIN"
      install_name_tool -id "@executable_path/lib/$base" "$OUT/lib/$base"
      install_name_tool -change "$dep" "@executable_path/lib/$base" "$BIN"
      if command -v codesign >/dev/null 2>&1; then
        codesign --force --sign - "$OUT/lib/$base"
      fi
    fi
  done < <(otool -L "$BIN" | awk 'NR>1 {print $1}')
  if command -v codesign >/dev/null 2>&1; then
    codesign --force --sign - "$BIN"
  fi
fi

ARCHIVE="$ROOT/dist/st3-clone-macos-${ARCH}.tar.gz"
tar -C "$ROOT/dist" -czf "$ARCHIVE" macos
echo "packaged: $ARCHIVE"
