#!/usr/bin/env bash
# D83 — OpenTNC demod-4 offline → FCS ok≥1 (host gcc).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${ROOT}/build-host/otnc_s1_offline"
IN="${1:-${ROOT}/agent-workspaces/tester/live_logs/airrec_20261126_040303.wav}"
shift || true
mkdir -p "${ROOT}/build-host"
gcc -O2 -std=gnu11 -Wall -Wextra \
  -I"${ROOT}/src/opentnc_rx" \
  -I"${ROOT}/src" \
  "${ROOT}/tools/otnc_s1_offline.c" \
  "${ROOT}/src/opentnc_rx/biquad.c" \
  "${ROOT}/src/opentnc_rx/otnc_demod.c" \
  "${ROOT}/src/opentnc_rx/otnc_hdlc.c" \
  "${ROOT}/src/opentnc_rx/otnc_rx.c" \
  -lm -o "${OUT}"
cd "${ROOT}"
exec "${OUT}" "${IN}" "$@"
