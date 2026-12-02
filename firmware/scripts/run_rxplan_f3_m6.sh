#!/usr/bin/env bash
# F3_M6 — NRZI vectors + ingest real BITS1 air dump (host only).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LOG="${1:-${ROOT}/agent-workspaces/tester/live_logs/bits1_stats_20261124_230912.log}"
mkdir -p "${ROOT}/build-host"
INC=(-I"${ROOT}/src/aprs_rx/hdlc")
SRC_NRZI="${ROOT}/src/aprs_rx/hdlc/nrzi.c"

gcc -O2 -std=gnu11 -Wall -Wextra "${INC[@]}" \
  "${ROOT}/tools/rxplan_f3_m6_vectors.c" "${SRC_NRZI}" \
  -o "${ROOT}/build-host/rxplan_f3_m6_vectors"
"${ROOT}/build-host/rxplan_f3_m6_vectors"

gcc -O2 -std=gnu11 -Wall -Wextra "${INC[@]}" \
  "${ROOT}/tools/rxplan_f3_m6_ingest.c" "${SRC_NRZI}" \
  -o "${ROOT}/build-host/rxplan_f3_m6_ingest"
cd "${ROOT}"
"${ROOT}/build-host/rxplan_f3_m6_ingest" "${LOG}"
