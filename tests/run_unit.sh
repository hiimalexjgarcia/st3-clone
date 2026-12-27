#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TMP="${TMPDIR:-/tmp}/st3-clone-unit-$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

if [ "$#" -ge 1 ]; then
  EXE="$1"
elif [ -x "$ROOT/build/test_doc" ]; then
  EXE="$ROOT/build/test_doc"
else
  EXE="$TMP/test_doc"
  ${CC:-gcc} ${CFLAGS:-} -I"$ROOT" -I"$ROOT/src" -I"$ROOT/third_party/st3play" -o "$EXE" "$ROOT/tests/test_doc.c" "$ROOT/src/engine/st3_doc.c"
fi

"$EXE" >/dev/null
echo ok-doc
