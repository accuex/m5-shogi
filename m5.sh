#!/usr/bin/env bash

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEFAULT_ENV="m5stack-core2"
ACTION="${1:-upload}"
PORT_ARG="${2:-${M5_PORT:-}}"

usage() {
  cat <<'EOF'
Usage:
  ./m5.sh [build|upload|monitor|all] [serial-port]

Examples:
  ./m5.sh upload
  ./m5.sh upload /dev/cu.usbserial-0001
  ./m5.sh monitor
  ./m5.sh all

Env:
  M5_PORT=/dev/cu.usbserial-0001 ./m5.sh upload
EOF
}

detect_port() {
  local candidates=(
    /dev/cu.usbserial*
    /dev/cu.usbmodem*
    /dev/cu.wchusbserial*
    /dev/cu.SLAB_USBtoUART*
  )
  local matches=()
  local candidate

  shopt -s nullglob
  for candidate in "${candidates[@]}"; do
    matches+=($candidate)
  done
  shopt -u nullglob

  if [[ "${#matches[@]}" -eq 0 ]]; then
    echo ""
    return 1
  fi

  printf '%s\n' "${matches[0]}"
}

require_port() {
  local port="${PORT_ARG}"

  if [[ -n "$port" ]]; then
    printf '%s\n' "$port"
    return 0
  fi

  port="$(detect_port || true)"
  if [[ -z "$port" ]]; then
    echo "No M5/ESP32 serial port found on macOS." >&2
    echo "Try reconnecting the device or pass the port explicitly." >&2
    echo "Detected ports:" >&2
    ls /dev/cu.* 2>/dev/null || true
    exit 1
  fi

  printf '%s\n' "$port"
}

run_build() {
  (
    cd "$SCRIPT_DIR" &&
      pio run -e "$DEFAULT_ENV" &&
      pio run -e "$DEFAULT_ENV" -t compiledb &&
      python3 tools/generate_editor_compile_db.py
  )
}

run_upload() {
  local port
  port="$(require_port)"
  echo "Uploading to $port"
  (
    cd "$SCRIPT_DIR" &&
      pio run -e "$DEFAULT_ENV" -t upload --upload-port "$port" &&
      pio run -e "$DEFAULT_ENV" -t compiledb &&
      python3 tools/generate_editor_compile_db.py
  )
}

run_monitor() {
  local port
  port="$(require_port)"
  echo "Opening monitor on $port"
  (cd "$SCRIPT_DIR" && pio device monitor -b 115200 -p "$port")
}

case "$ACTION" in
  build)
    run_build
    ;;
  upload)
    run_upload
    ;;
  monitor)
    run_monitor
    ;;
  all)
    run_build
    run_upload
    ;;
  -h|--help|help)
    usage
    ;;
  *)
    echo "Unknown action: $ACTION" >&2
    usage >&2
    exit 1
    ;;
esac
