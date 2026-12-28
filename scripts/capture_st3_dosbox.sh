#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
XSEND="$SCRIPT_DIR/xsend.py"

usage() {
  cat <<EOF
Usage: $(basename "$0") [--help] [--check] [OUT_DIR]

Capture Scream Tracker 3.21 reference screenshots via DOSBox-X + Xvfb.

Environment variables:
  REF / ST3_REF_DIR  Directory containing ST3.EXE (default: \$ROOT/reference/scrmt321)
  DISP               X11 display for Xvfb (default: :99)
  LOGDIR             Log directory (default: \${TMPDIR:-/tmp}/st3-dosbox-caps-logs-\$\$)
EOF
}

CHECK_ONLY=0
OUT=""
while [ "$#" -gt 0 ]; do
  case "$1" in
    -h|--help)
      usage
      exit 0
      ;;
    --check)
      CHECK_ONLY=1
      shift
      ;;
    *)
      if [ -z "$OUT" ]; then
        OUT="$1"
      else
        echo "Unexpected argument: $1" >&2
        usage >&2
        exit 2
      fi
      shift
      ;;
  esac
done

DISP="${DISP:-:99}"
OUT="${OUT:-$ROOT/reference/screenshots}"
REF="${REF:-${ST3_REF_DIR:-$ROOT/reference/scrmt321}}"
LOGDIR="${LOGDIR:-${TMPDIR:-/tmp}/st3-dosbox-caps-logs-$$}"

find_ci_file() {
  local dir="$1"
  local want_lower="$2"
  local f base base_lower
  [ -d "$dir" ] || return 1
  for f in "$dir"/*; do
    [ -f "$f" ] || continue
    base="$(basename "$f")"
    base_lower="$(printf '%s' "$base" | tr '[:upper:]' '[:lower:]')"
    if [ "$base_lower" = "$want_lower" ]; then
      printf '%s\n' "$base"
      return 0
    fi
  done
  return 1
}

missing=0
for tool in dosbox-x Xvfb import python3; do
  if ! command -v "$tool" >/dev/null 2>&1; then
    echo "Missing required tool: $tool" >&2
    missing=1
  fi
done
if [ ! -f "$XSEND" ]; then
  echo "Missing helper script: $XSEND" >&2
  missing=1
fi
ST3_EXE=""
if [ ! -d "$REF" ]; then
  echo "Missing reference directory: $REF (set REF or ST3_REF_DIR)" >&2
  missing=1
elif ! ST3_EXE="$(find_ci_file "$REF" "st3.exe")"; then
  echo "Missing ST3.EXE in reference directory: $REF" >&2
  missing=1
fi

ARMANI_FILE=""
if [ -d "$REF" ]; then
  ARMANI_FILE="$(find_ci_file "$REF" "armani.s3m" || true)"
fi

if [ "$CHECK_ONLY" -eq 1 ]; then
  if [ "$missing" -ne 0 ]; then
    exit 1
  fi
  echo "ok: dosbox-x, Xvfb, import, python3, xsend.py, and $REF/$ST3_EXE found"
  if [ -n "$ARMANI_FILE" ]; then
    echo "ok: optional module $REF/$ARMANI_FILE found (loaded via Ctrl+L)"
  else
    echo "info: optional ARMANI.S3M not found; launching $ST3_EXE -x without module"
  fi
  exit 0
fi

if [ "$missing" -ne 0 ]; then
  exit 1
fi

mkdir -p "$OUT" "$LOGDIR"
rm -f "$OUT"/*.png "$OUT"/capture-log.md "$OUT"/capture-manifest.tsv

Xvfb "$DISP" -screen 0 1024x768x24 >"$LOGDIR/xvfb.log" 2>&1 & XVFB=$!
export DISPLAY="$DISP"
sleep 1

RUN_CMD="$ST3_EXE -x"

dosbox-x -fastlaunch -nomenu -conf /dev/null \
  -c "mount c $REF" \
  -c "c:" \
  -c "$RUN_CMD" >"$LOGDIR/dosbox-x.log" 2>&1 & DBX=$!

(
  while kill -0 "$DBX" 2>/dev/null; do
    pkill -9 -f 'zenity.*Quit DOSBox-X' 2>/dev/null || true
    sleep 1
  done
) & WATCH=$!

cleanup() {
  pkill -9 -f 'zenity.*Quit DOSBox-X' 2>/dev/null || true
  kill "$DBX" 2>/dev/null || true
  sleep 1
  kill -9 "$DBX" 2>/dev/null || true
  kill "$WATCH" 2>/dev/null || true
  wait "$DBX" 2>/dev/null || true
  kill "$XVFB" 2>/dev/null || true
  wait "$XVFB" 2>/dev/null || true
}
trap cleanup EXIT

sleep 8

log() { printf '%s\n' "$1" | tee -a "$OUT/capture-log.md" >/dev/null; }
hash_file() { md5sum "$1" | awk '{print $1}'; }
declare -A SEEN_HASHES
declare -A MANIFEST_HASH
MANIFEST_ORDER=()

record_manifest() {
  local name="$1"
  local h="$2"
  if [ -z "${MANIFEST_HASH[$name]+x}" ]; then
    MANIFEST_ORDER+=("$name")
  fi
  MANIFEST_HASH["$name"]="$h"
}

flush_manifest() {
  : > "$OUT/capture-manifest.tsv"
  local name
  for name in "${MANIFEST_ORDER[@]}"; do
    printf '%s.png\t%s\n' "$name" "${MANIFEST_HASH[$name]}" >> "$OUT/capture-manifest.tsv"
  done
}

cap() {
  local name="$1"; local delay="${2:-1.2}"; local retries="${3:-4}"
  local path="$OUT/$name.png"
  local attempt=0
  while [ "$attempt" -le "$retries" ]; do
    sleep "$delay"
    import -window root -display "$DISP" "$path"
    local h; h="$(hash_file "$path")"
    if [ "$attempt" -lt "$retries" ] && [ -n "${SEEN_HASHES[$h]:-}" ] && [ "${SEEN_HASHES[$h]}" != "$name" ]; then
      log "WARN duplicate capture for $name (same as ${SEEN_HASHES[$h]}), retrying..."
      attempt=$((attempt+1))
      sleep 1.2
      continue
    fi
    SEEN_HASHES[$h]="$name"
    record_manifest "$name" "$h"
    log "- $name.png  md5=$h"
    return 0
  done
}

send() {
  local key="$1"; local mods="${2:-}"; local after="${3:-0.8}"
  python3 "$XSEND" "$DISP" "$key" ${mods:+$mods}
  sleep "$after"
}

note() { log ""; log "$1"; }

{
  echo "# ST3 3.21 DOSBox capture log"
  echo
  echo "Generated: $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "Reference: $REF/$RUN_CMD"
  echo "Capture: Xvfb $DISP 1024x768x24, DOSBox-X -fastlaunch -nomenu -conf /dev/null"
  echo "Notes: automated draft captures; duplicate hashes retried and logged."
  echo
  echo "## Captures"
} > "$OUT/capture-log.md"

note "Startup splash screen"; cap startup 2.0 4
note "Dismiss startup splash screen"; send F1 "" 1.2

if [ -n "$ARMANI_FILE" ]; then
  note "Ctrl+L Retrieve Module"; send L CTRL 1.2; cap ctrl-l-load 1.2 2
  note "Load $ARMANI_FILE"; send DOWN "" 0.6; send ENTER "" 1.8
fi

note "F1 Order List / Global Vars"; send F1; cap f1-orders 1.5 4
note "F2 Pattern Editor"; send F2; cap f2-pattern 1.5 4
note "F3 Instrument List"; send F3; cap f3-instruments 1.5 4
note "F4 Instrument Library"; send F4; cap f4-library 1.5 4
note "F5 Info Screen (stopped)"; send F5 "" 1.0; send F8 "" 0.8; cap f5-info 1.5 4
note "F9 Status Screen"; send F9; cap f9-status 1.5 4

# Ensure setup screen: go to status, then Shift+F9; if duplicate, try ESC+Shift+F9 once.
note "Shift+F9 Setup Screen"
send F9 "" 0.8
send F9 SHIFT 1.2
cap f9-setup-shift 1.8 0
h_setup=$(hash_file "$OUT/f9-setup-shift.png")
h_status=$(hash_file "$OUT/f9-status.png")
if [ "$h_setup" = "$h_status" ]; then
  log "WARN setup same as status, retrying Shift+F9"
  send ESCAPE "" 0.5
  send F9 SHIFT 1.2
  cap f9-setup-shift 1.8 2
fi

note "F10 Quick Help"; send F10; cap f10-help 1.5 4

# Close Quick Help first, then switch to Pattern Editor before Esc so Main Menu opens over F2.
note "Esc Main Menu"
send ESCAPE "" 0.8
send F2 "" 0.8
send ESCAPE "" 1.0
cap esc-menu 1.5 0
h_menu=$(hash_file "$OUT/esc-menu.png")
if [ "$h_menu" = "$h_setup" ] || [ "$h_menu" = "$h_status" ]; then
  log "WARN esc-menu duplicate, retrying Esc"
  send ESCAPE "" 0.6
  send ESCAPE "" 1.0
  cap esc-menu 1.5 2
fi

note "Esc close menu"; send ESCAPE "" 0.8

note "F2 Pattern Editor cursor moved"; send F2; send RIGHT; send RIGHT; send DOWN; send DOWN; cap f2-pattern-cursor 1.5 4
note "F1 Orders cursor moved"; send F1; send DOWN; send DOWN; cap f1-orders-cursor 1.5 4

note "F5 Info then Shift+F5 play song"
send F5 "" 0.8
send F5 SHIFT 2.8
cap f5-shift-play 1.2 0
h_play=$(hash_file "$OUT/f5-shift-play.png")
if [ "$h_play" = "$h_status" ] || [ "$h_play" = "$(hash_file "$OUT/f1-orders-cursor.png")" ]; then
  log "WARN shift+f5 capture duplicate, retrying"
  send F5 SHIFT 2.0
  cap f5-shift-play 1.2 2
fi

note "F8 stop"
send F8 "" 1.2
cap f8-stop 1.5 0
h_stop=$(hash_file "$OUT/f8-stop.png")
if [ "$h_stop" = "$h_play" ]; then
  log "WARN f8-stop duplicate of play capture, retrying after delay"
  sleep 1.0
  send F8 "" 1.2
  cap f8-stop 1.5 2
fi

flush_manifest

# Clean exit to DOS prompt
send F8 "" 0.3
send Q CTRL 1.0
send ENTER "" 0.5

echo "done"
ls -1 "$OUT"
