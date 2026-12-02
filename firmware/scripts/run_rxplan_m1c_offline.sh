#!/usr/bin/env bash
# D56 F1_M1C — host offline tone-burst vs Mode1 WAV (same tone_burst.c).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${ROOT}/build-host/rxplan_m1c_offline"
WAV="${1:-${ROOT}/agent-workspaces/tester/live_logs/mode1_adc_capture_20261122_192633.wav}"
shift || true
mkdir -p "${ROOT}/build-host"
gcc -O2 -std=gnu11 -Wall -Wextra \
  -I"${ROOT}/src/aprs_rx/capture" \
  "${ROOT}/tools/rxplan_m1c_offline.c" \
  "${ROOT}/src/aprs_rx/capture/tone_burst.c" \
  -lm -o "${OUT}"
cd "${ROOT}"
exec "${OUT}" "${WAV}" "$@"
