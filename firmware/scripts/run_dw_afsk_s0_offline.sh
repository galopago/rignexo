#!/usr/bin/env bash
# D44 S0 self-check (host). Prefer S1 script for FCS metric.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${ROOT}/build-host/dw_afsk_s0_offline"
mkdir -p "${ROOT}/build-host"
gcc -O2 -std=gnu11 -Wall -Wextra \
  -I"${ROOT}/src/direwolf_afsk/host" \
  -I"${ROOT}/src/direwolf_afsk/vendor" \
  -I"${ROOT}/src/direwolf_afsk" \
  -I"${ROOT}/src" \
  "${ROOT}/tools/dw_afsk_s0_offline.c" \
  "${ROOT}/src/bitcap.c" \
  "${ROOT}/src/direwolf_afsk/dw_afsk.c" \
  "${ROOT}/src/direwolf_afsk/host/hdlc_bridge.c" \
  "${ROOT}/src/direwolf_afsk/vendor/demod_afsk.c" \
  "${ROOT}/src/direwolf_afsk/vendor/dsp.c" \
  "${ROOT}/src/hdlc_ax25.c" \
  -lm -o "${OUT}"
exec "${OUT}"
