#!/usr/bin/env bash
# D60 BITS1 — host offline raw bits from Mode1 WAV (same afsk_bits.c).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${ROOT}/build-host/rxplan_bits1_offline"
WAV="${1:-${ROOT}/agent-workspaces/tester/live_logs/mode1_adc_capture_20261122_192633.wav}"
shift || true
mkdir -p "${ROOT}/build-host"
gcc -O2 -std=gnu11 -Wall -Wextra -DAFSK_BITS_HOST=1 \
  -I"${ROOT}/src/aprs_rx/capture" \
  "${ROOT}/tools/rxplan_bits1_offline.c" \
  "${ROOT}/src/aprs_rx/capture/afsk_bits.c" \
  "${ROOT}/src/aprs_rx/capture/tone_burst.c" \
  -lm -o "${OUT}"
cd "${ROOT}"
exec "${OUT}" "${WAV}" "$@"
