#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TMP="${TMPDIR:-/tmp}/st3-clone-fuzz-$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

PYTHON="${PYTHON:-$(command -v python3 || command -v python)}"

if [ "$#" -ge 1 ]; then
  EXE="$1"
elif [ -x "$ROOT/build/fuzz_doc" ]; then
  EXE="$ROOT/build/fuzz_doc"
else
  EXE="$TMP/fuzz_doc"
  ${CC:-gcc} ${CFLAGS:-} -I"$ROOT" -I"$ROOT/src" -I"$ROOT/third_party/st3play" -o "$EXE" "$ROOT/tests/fuzz_doc.c" "$ROOT/src/engine/st3_doc.c"
fi

# smoke known corpus files plus optional external fixtures
for f in "$ROOT"/tests/corpus/*.s3m; do
  [ -f "$f" ] && "$EXE" "$f"
done
for f in "${ST3_TEST_S3M:-}" "${ST3_TEST_ARMANI:-}"; do
  [ -n "$f" ] && [ -f "$f" ] && "$EXE" "$f"
done
MODULES_DIR="${ST3_TEST_MODULES_DIR:-$ROOT/reference/modules}"
if [ -d "$MODULES_DIR" ]; then
  while IFS= read -r f; do
    [ -n "$f" ] && [ -f "$f" ] && "$EXE" "$f"
  done < <(find "$MODULES_DIR" -maxdepth 1 -type f -iname '*.s3m' | sort)
fi
# random bytes + SCRM-stamped buffers to exercise decode/write_back past magic check
"$PYTHON" - <<'PY' "$EXE"
import os,struct,subprocess,sys,tempfile
exe=sys.argv[1]
for n in [0,1,2,16,64,256,1024,4096]:
  d=os.urandom(n)
  with tempfile.NamedTemporaryFile(delete=False) as tf: tf.write(d); name=tf.name
  subprocess.run([exe,name], check=True)
  os.unlink(name)
for n in [96,128,256,512,1024,2048]:
  buf=bytearray(os.urandom(n))
  buf[0x2C:0x30]=b'SCRM'
  struct.pack_into('<HHH', buf, 0x20, buf[0x20] % 32, buf[0x22] % 8, buf[0x24] % 8)
  with tempfile.NamedTemporaryFile(delete=False) as tf: tf.write(buf); name=tf.name
  subprocess.run([exe,name], check=True)
  os.unlink(name)
print('ok-fuzz-smoke')
PY
