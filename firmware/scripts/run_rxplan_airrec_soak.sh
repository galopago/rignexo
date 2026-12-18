#!/usr/bin/env bash
# D72 / RXPLAN_AIRREC1B — host soak (reader-before-ARM, incremental write).
# Usage: ./scripts/run_rxplan_airrec_soak.sh [/dev/ttyACM*] [seconds]
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PORT="${1:-}"
SECONDS_ARG="${2:-120}"

if [[ -z "${PORT}" ]]; then
  PORT="$(ls /dev/serial/by-id/usb-RIGNEXO_RIGNEXO_KISS_TNC_*-if00 2>/dev/null | head -1 || true)"
fi
if [[ -z "${PORT}" ]]; then
  PORT="$(ls /dev/ttyACM* 2>/dev/null | head -1 || true)"
fi
if [[ -z "${PORT}" ]]; then
  echo "No CDC port. Pass explicitly: $0 /dev/ttyACM0 120" >&2
  exit 2
fi

exec python3 "${ROOT}/tools/rxplan_airrec_soak.py" "${PORT}" \
  --seconds "${SECONDS_ARG}" \
  --drain-margin 30 \
  --out-dir "${ROOT}/agent-workspaces/tester/live_logs"
