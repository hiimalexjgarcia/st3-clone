#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/build/st3-clone"
TMP="${TMPDIR:-/tmp}/st3-clone-test-$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

cmake --build "$ROOT/build" -j >/dev/null

FIXTURE="${ST3_TEST_S3M:-/tmp/user/1000/opencode/openmpt-073/test/test.s3m}"
ARMANI="${ST3_TEST_ARMANI:-/tmp/user/1000/opencode/st3ref/ARMANI.S3M}"

if [ -f "$FIXTURE" ]; then
  cp "$FIXTURE" "$TMP/test.s3m"
  "$BIN" "$TMP/test.s3m" --save-s3m "$TMP/test-rewrite.s3m" >/dev/null
  "$BIN" "$TMP/test.s3m" --render-wav "$TMP/a.wav" --wav-seconds 10 --wav-rate 44100 >/dev/null
  "$BIN" "$TMP/test-rewrite.s3m" --render-wav "$TMP/b.wav" --wav-seconds 10 --wav-rate 44100 >/dev/null
  python3 - "$TMP/a.wav" "$TMP/b.wav" <<'PY'
import sys,wave,hashlib,numpy as np
a,b=sys.argv[1],sys.argv[2]
def h(p):
  with wave.open(p,'rb') as w: d=np.frombuffer(w.readframes(w.getnframes()),dtype=np.int16)
  return hashlib.sha256(d.tobytes()).hexdigest()
ha,hb=h(a),h(b)
assert ha==hb, (ha,hb)
print('ok-roundtrip')
PY
else
  echo "skip-roundtrip (set ST3_TEST_S3M)"
fi

if [ -f "$ARMANI" ]; then
  "$BIN" "$ARMANI" --render-wav "$TMP/arm1.wav" --wav-seconds 5 --wav-rate 44100 >/dev/null
  "$BIN" "$ARMANI" --render-wav "$TMP/arm2.wav" --wav-seconds 5 --wav-rate 44100 >/dev/null
  python3 - "$TMP/arm1.wav" "$TMP/arm2.wav" <<'PY'
import sys,wave,hashlib,numpy as np
a,b=sys.argv[1],sys.argv[2]
def h(p):
  with wave.open(p,'rb') as w: d=np.frombuffer(w.readframes(w.getnframes()),dtype=np.int16)
  return hashlib.sha256(d.tobytes()).hexdigest()
assert h(a)==h(b)
print('ok-armani')
PY
else
  echo "skip-armani (set ST3_TEST_ARMANI)"
fi
