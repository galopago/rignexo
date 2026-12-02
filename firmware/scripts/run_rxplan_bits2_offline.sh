#!/usr/bin/env bash
# D63 BITS2 — host offline A/B IAD vs PLL → frame FCS on Mode1 WAV.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${ROOT}/build-host/rxplan_bits2_offline"
WAV="${1:-${ROOT}/agent-workspaces/tester/live_logs/mode1_adc_capture_20261122_192633.wav}"
mkdir -p "${ROOT}/build-host"
gcc -O2 -std=gnu11 -Wall -Wextra -DAFSK_BITS_HOST=1 \
  -I"${ROOT}/src/aprs_rx/capture" \
  -I"${ROOT}/src/aprs_rx/hdlc" \
  "${ROOT}/tools/rxplan_bits2_offline.c" \
  "${ROOT}/src/aprs_rx/capture/afsk_bits.c" \
  "${ROOT}/src/aprs_rx/capture/tone_burst.c" \
  "${ROOT}/src/aprs_rx/hdlc/nrzi.c" \
  "${ROOT}/src/aprs_rx/hdlc/hdlc_frame.c" \
  -lm -o "${OUT}"
cd "${ROOT}"
set +e
"${OUT}" "${WAV}"
rc=$?
set -e
# 0 = ok≥1 or notable gain; 2 = measured no gain
if [[ "$rc" -eq 0 || "$rc" -eq 2 ]]; then
  exit 0
fi
exit "$rc"
