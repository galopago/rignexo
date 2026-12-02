#!/usr/bin/env bash
# F3_FRAME1 — HDLC destuff+FCS vectors + ingest BITS1 air dump (host).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LOG="${1:-${ROOT}/agent-workspaces/tester/live_logs/bits1_stats_20261124_230912.log}"
mkdir -p "${ROOT}/build-host"
INC=(-I"${ROOT}/src/aprs_rx/hdlc")
HDLC=("${ROOT}/src/aprs_rx/hdlc/hdlc_frame.c" "${ROOT}/src/aprs_rx/hdlc/nrzi.c")

gcc -O2 -std=gnu11 -Wall -Wextra "${INC[@]}" \
  "${ROOT}/tools/rxplan_f3_frame1_vectors.c" "${ROOT}/src/aprs_rx/hdlc/hdlc_frame.c" \
  -o "${ROOT}/build-host/rxplan_f3_frame1_vectors"
"${ROOT}/build-host/rxplan_f3_frame1_vectors"

gcc -O2 -std=gnu11 -Wall -Wextra "${INC[@]}" \
  "${ROOT}/tools/rxplan_f3_frame1_ingest.c" "${HDLC[@]}" \
  -o "${ROOT}/build-host/rxplan_f3_frame1_ingest"
cd "${ROOT}"
set +e
"${ROOT}/build-host/rxplan_f3_frame1_ingest" "${LOG}"
rc=$?
set -e
# rc 0 = ok≥1; rc 2 = ok=0 documented NO (still a valid measurement)
if [[ "$rc" -eq 0 || "$rc" -eq 2 ]]; then
  exit 0
fi
exit "$rc"
