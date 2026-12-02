#!/usr/bin/env bash
# D68 / RXPLAN_F2_WA8LMF1 — WA8LMF corpus offline (host). Probe only (D51).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${ROOT}/build-host/rxplan_wa8lmf_corpus"
CORPUS="${ROOT}/agent-workspaces/tester/fixtures/wa8lmf_tnc_test"
mkdir -p "${ROOT}/build-host"

# Large bit ring for multi-minute tracks (not device default 8192).
gcc -O2 -std=gnu11 -Wall -Wextra -DAFSK_BITS_HOST=1 -DAFSK_BITS_NBITS=2097152u \
  -I"${ROOT}/src/aprs_rx/capture" \
  -I"${ROOT}/src/aprs_rx/hdlc" \
  "${ROOT}/tools/rxplan_wa8lmf_corpus.c" \
  "${ROOT}/src/aprs_rx/capture/afsk_bits.c" \
  "${ROOT}/src/aprs_rx/capture/tone_burst.c" \
  "${ROOT}/src/aprs_rx/hdlc/nrzi.c" \
  "${ROOT}/src/aprs_rx/hdlc/hdlc_frame.c" \
  -lm -o "${OUT}"

cd "${ROOT}"
echo "=== WA8LMF corpus P0 (default discr CORR, gate ALL, Fs→26400) ==="
"${OUT}" --root "${CORPUS}" "$@"
