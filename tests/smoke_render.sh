#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/build/st3-clone"
TMP="${TMPDIR:-/tmp}/st3-clone-test"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

cmake --build "$ROOT/build" -j >/dev/null

# 1) non-looping S3M round-trip render parity
cp /tmp/user/1000/opencode/openmpt-073/test/test.s3m "$TMP/test.s3m"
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

# 2) ARMANI fixed-window render is deterministic and loop-capped
"$BIN" /tmp/user/1000/opencode/st3ref/ARMANI.S3M --render-wav "$TMP/arm1.wav" --wav-seconds 5 --wav-rate 44100 >/dev/null
"$BIN" /tmp/user/1000/opencode/st3ref/ARMANI.S3M --render-wav "$TMP/arm2.wav" --wav-seconds 5 --wav-rate 44100 >/dev/null
python3 - "$TMP/arm1.wav" "$TMP/arm2.wav" <<'PY'
import sys,wave,hashlib,numpy as np
a,b=sys.argv[1],sys.argv[2]
def h(p):
  with wave.open(p,'rb') as w: d=np.frombuffer(w.readframes(w.getnframes()),dtype=np.int16)
  return hashlib.sha256(d.tobytes()).hexdigest()
assert h(a)==h(b)
print('ok-armani')
PY
