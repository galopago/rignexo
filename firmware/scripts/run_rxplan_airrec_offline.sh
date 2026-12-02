#!/usr/bin/env bash
# D73 / RXPLAN_AIRREC_OFF1 — re-demod AIRREC .u16 on device CORR path.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${ROOT}/build-host/rxplan_airrec_offline"
U16="${1:-${ROOT}/agent-workspaces/tester/live_logs/airrec_20261126_040303.u16}"
shift || true
mkdir -p "${ROOT}/build-host"

gcc -O2 -std=gnu11 -Wall -Wextra -DAFSK_BITS_HOST=1 \
  -I"${ROOT}/src/aprs_rx/capture" \
  -I"${ROOT}/src/aprs_rx/hdlc" \
  "${ROOT}/tools/rxplan_airrec_offline.c" \
  "${ROOT}/src/aprs_rx/capture/afsk_bits.c" \
  "${ROOT}/src/aprs_rx/capture/tone_burst.c" \
  "${ROOT}/src/aprs_rx/hdlc/nrzi.c" \
  "${ROOT}/src/aprs_rx/hdlc/hdlc_frame.c" \
  -lm -o "${OUT}"

cd "${ROOT}"
echo "=== AIRREC_OFF1 re-demod ${U16} ==="
"${OUT}" "${U16}" --ab "$@"
