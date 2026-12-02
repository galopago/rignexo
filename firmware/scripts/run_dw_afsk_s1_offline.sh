#!/usr/bin/env bash
# D44/D75 S1 — Direwolf Profile A offline → FCS ok≥1 (host gcc).
# Accepts WAV or AIRREC .u16 (adc12→pcm16 same as device). Metric: dw_s1_gate.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${ROOT}/build-host/dw_afsk_s1_offline"
IN="${1:-${ROOT}/agent-workspaces/tester/fixtures/afsk_rx_bench_2min.wav}"
shift || true
mkdir -p "${ROOT}/build-host"
gcc -O2 -std=gnu11 -Wall -Wextra \
  -I"${ROOT}/src/direwolf_afsk/host" \
  -I"${ROOT}/src/direwolf_afsk/vendor" \
  -I"${ROOT}/src/direwolf_afsk" \
  -I"${ROOT}/src" \
  "${ROOT}/tools/dw_afsk_s1_offline.c" \
  "${ROOT}/src/bitcap.c" \
  "${ROOT}/src/direwolf_afsk/dw_afsk.c" \
  "${ROOT}/src/direwolf_afsk/host/hdlc_bridge.c" \
  "${ROOT}/src/direwolf_afsk/vendor/demod_afsk.c" \
  "${ROOT}/src/direwolf_afsk/vendor/dsp.c" \
  "${ROOT}/src/hdlc_ax25.c" \
  -lm -o "${OUT}"
cd "${ROOT}"
exec "${OUT}" "${IN}" "$@"
