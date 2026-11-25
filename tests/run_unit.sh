#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TMP="${TMPDIR:-/tmp}/st3-clone-unit-$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

gcc -I"$ROOT" -I"$ROOT/src" -I"$ROOT/third_party/st3play" -o "$TMP/test_doc" "$ROOT/tests/test_doc.c" "$ROOT/src/engine/st3_doc.c"
"$TMP/test_doc" >/dev/null
echo ok-doc
