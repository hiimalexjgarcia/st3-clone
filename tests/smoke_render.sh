#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TMP="${TMPDIR:-/tmp}/st3-clone-test-$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

PYTHON="${PYTHON:-$(command -v python3 || command -v python)}"

if [ "$#" -ge 1 ]; then
  BIN="$1"
else
  BIN="$ROOT/build/st3-clone"
  cmake --build "$ROOT/build" -j >/dev/null
fi

check_corpus_file() {
  local name="$1"
  local expect_audio="$2"
  local wav_seconds="$3"
  local src="$ROOT/tests/corpus/$name.s3m"
  local rewritten="$TMP/$name-rewrite.s3m"
  local wava="$TMP/$name-a.wav"
  local wavb="$TMP/$name-b.wav"
  "$BIN" "$src" --save-s3m "$rewritten" >/dev/null
  "$BIN" "$src" --render-wav "$wava" --wav-seconds "$wav_seconds" --wav-rate 44100 >/dev/null
  "$BIN" "$rewritten" --render-wav "$wavb" --wav-seconds "$wav_seconds" --wav-rate 44100 >/dev/null
  "$PYTHON" - "$wava" "$wavb" "$expect_audio" "$name" <<'PY'
import array, hashlib, sys, wave
a, b, expect_audio, name = sys.argv[1], sys.argv[2], sys.argv[3] == '1', sys.argv[4]
def read_wav(p):
  with wave.open(p, 'rb') as w:
    assert w.getnchannels() == 2, w.getnchannels()
    assert w.getsampwidth() == 2, w.getsampwidth()
    assert w.getframerate() == 44100, w.getframerate()
    frames = w.getnframes()
    raw = w.readframes(frames)
  samples = array.array('h')
  samples.frombytes(raw)
  if sys.byteorder == 'big':
    samples.byteswap()
  return frames, raw, samples
fa, ra, sa = read_wav(a)
fb, rb, sb = read_wav(b)
if expect_audio:
  assert fa > 0 and fb > 0, (fa, fb)
  assert len(sa) > 0, len(sa)
  peak = max(abs(min(sa)), abs(max(sa)))
  assert peak > 100, peak
ha = hashlib.sha256(ra).hexdigest()
hb = hashlib.sha256(rb).hexdigest()
assert ha == hb, (name, ha, hb)
print(f'ok-corpus-{name}')
PY
}

check_corpus_file note 1 8
check_corpus_file empty 0 2
check_corpus_file adlib 0 2
check_corpus_file effects 1 4

FIXTURE="${ST3_TEST_S3M:-}"
ARMANI="${ST3_TEST_ARMANI:-$ROOT/reference/scrmt321/ARMANI.S3M}"

if [ -n "$FIXTURE" ] && [ -f "$FIXTURE" ]; then
  cp "$FIXTURE" "$TMP/test.s3m"
  "$BIN" "$TMP/test.s3m" --save-s3m "$TMP/test-rewrite.s3m" >/dev/null
  "$BIN" "$TMP/test.s3m" --render-wav "$TMP/a.wav" --wav-seconds 10 --wav-rate 44100 >/dev/null
  "$BIN" "$TMP/test-rewrite.s3m" --render-wav "$TMP/b.wav" --wav-seconds 10 --wav-rate 44100 >/dev/null
  "$PYTHON" - "$TMP/a.wav" "$TMP/b.wav" <<'PY'
import hashlib, sys, wave
a, b = sys.argv[1], sys.argv[2]
def h(p):
  with wave.open(p, 'rb') as w:
    return hashlib.sha256(w.readframes(w.getnframes())).hexdigest()
ha, hb = h(a), h(b)
assert ha == hb, (ha, hb)
print('ok-roundtrip')
PY
else
  echo "skip-roundtrip (set ST3_TEST_S3M)"
fi

if [ -n "$ARMANI" ] && [ -f "$ARMANI" ]; then
  "$BIN" "$ARMANI" --render-wav "$TMP/arm1.wav" --wav-seconds 5 --wav-rate 44100 >/dev/null
  "$BIN" "$ARMANI" --render-wav "$TMP/arm2.wav" --wav-seconds 5 --wav-rate 44100 >/dev/null
  "$PYTHON" - "$TMP/arm1.wav" "$TMP/arm2.wav" <<'PY'
import hashlib, sys, wave
a, b = sys.argv[1], sys.argv[2]
def h(p):
  with wave.open(p, 'rb') as w:
    return hashlib.sha256(w.readframes(w.getnframes())).hexdigest()
assert h(a) == h(b)
print('ok-armani')
PY
else
  echo "skip-armani (set ST3_TEST_ARMANI)"
fi

MODULES_DIR="${ST3_TEST_MODULES_DIR:-$ROOT/reference/modules}"
found_ref_modules=0
if [ -d "$MODULES_DIR" ]; then
  while IFS= read -r src; do
    [ -n "$src" ] || continue
    found_ref_modules=1
    base="$(basename "$src")"
    rewritten="$TMP/refmod-$base"
    compat="$("$PYTHON" -B - "$src" <<'PY'
import struct, sys
with open(sys.argv[1], 'rb') as sf:
  hdr = sf.read(96)
if len(hdr) < 96:
  print("header-too-short")
elif hdr[44:48] != b'SCRM':
  print("bad-signature")
else:
  ordnum, insnum, patnum = struct.unpack_from('<HHH', hdr, 32)
  if ordnum > 256:
    print(f"ordnum={ordnum}>256")
  elif insnum > 99:
    print(f"insnum={insnum}>99")
  elif patnum > 100:
    print(f"patnum={patnum}>100")
  else:
    print("ok")
PY
)"
    if [ "$compat" != "ok" ]; then
      rc_save=0
      "$BIN" "$src" --save-s3m "$rewritten" >/dev/null 2>&1 || rc_save=$?
      rc_rend=0
      "$BIN" "$src" --render-wav "$TMP/reject.wav" --wav-seconds 1 --wav-rate 44100 >/dev/null 2>&1 || rc_rend=$?
      if [ "$rc_save" -eq 0 ] || [ "$rc_save" -ge 128 ] || [ "$rc_rend" -eq 0 ] || [ "$rc_rend" -ge 128 ]; then
        echo "FAIL reject-check $base ($compat): rc_save=$rc_save rc_rend=$rc_rend" >&2
        exit 1
      fi
      echo "ok-ref-module-reject-$base ($compat)"
      continue
    fi
    "$BIN" "$src" --save-s3m "$rewritten" >/dev/null
    for sc in gus sbpro; do
      wava="$TMP/refmod-${base}-${sc}-a.wav"
      wavb="$TMP/refmod-${base}-${sc}-b.wav"
      "$BIN" "$src" --render-wav "$wava" --wav-seconds 5 --wav-rate 44100 --soundcard "$sc" >/dev/null
      "$BIN" "$rewritten" --render-wav "$wavb" --wav-seconds 5 --wav-rate 44100 --soundcard "$sc" >/dev/null
      "$PYTHON" -B - "$wava" "$wavb" "$base" "$sc" "$src" <<'PY'
import array, hashlib, sys, wave
a, b, base, sc, src = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], sys.argv[5]
with open(src, 'rb') as sf:
  hdr = sf.read(49)
global_vol = hdr[48] if len(hdr) >= 49 else 64
def read_wav(p):
  with wave.open(p, 'rb') as w:
    assert w.getnchannels() == 2, (base, sc, w.getnchannels())
    assert w.getsampwidth() == 2, (base, sc, w.getsampwidth())
    assert w.getframerate() == 44100, (base, sc, w.getframerate())
    frames = w.getnframes()
    raw = w.readframes(frames)
  samples = array.array('h')
  samples.frombytes(raw)
  if sys.byteorder == 'big':
    samples.byteswap()
  return frames, raw, samples
fa, ra, sa = read_wav(a)
fb, rb, sb = read_wav(b)
assert fa > 0 and fb > 0 and len(sa) > 0, (base, sc, fa, fb)
peak = max(abs(min(sa)), abs(max(sa)))
if global_vol != 0:
  assert peak > 100, (base, sc, peak)
ha = hashlib.sha256(ra).hexdigest()
hb = hashlib.sha256(rb).hexdigest()
assert ha == hb, (base, sc, ha, hb)
PY
    done
    echo "ok-ref-module-$base (gus+sbpro)"
  done < <(find "$MODULES_DIR" -maxdepth 1 -type f -iname '*.s3m' | sort)
fi
if [ "$found_ref_modules" -eq 0 ]; then
  echo "skip-ref-modules (add .s3m files to reference/modules or set ST3_TEST_MODULES_DIR)"
fi
