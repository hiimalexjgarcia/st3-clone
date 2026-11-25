#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TMP="${TMPDIR:-/tmp}/st3-clone-fuzz-$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT
gcc -I"$ROOT" -I"$ROOT/src" -I"$ROOT/third_party/st3play" -o "$TMP/fuzz_doc" "$ROOT/tests/fuzz_doc.c" "$ROOT/src/engine/st3_doc.c"
# smoke known files/corpus
for f in "$ROOT"/tests/corpus/*.s3m /tmp/user/1000/opencode/openmpt-073/test/test.s3m /tmp/user/1000/opencode/st3ref/ARMANI.S3M; do
  [ -f "$f" ] && "$TMP/fuzz_doc" "$f"
done
# random bytes
python3 - <<'PY' "$TMP/fuzz_doc"
import os,random,subprocess,sys,tempfile
exe=sys.argv[1]
for n in [0,1,2,16,64,256,1024,4096]:
  d=os.urandom(n)
  with tempfile.NamedTemporaryFile(delete=False) as tf: tf.write(d); name=tf.name
  subprocess.run([exe,name], check=True)
  os.unlink(name)
print('ok-fuzz-smoke')
PY
