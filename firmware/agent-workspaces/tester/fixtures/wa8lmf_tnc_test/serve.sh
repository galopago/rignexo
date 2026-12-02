#!/usr/bin/env bash
# Local test-bank HTTP server (WA8LMF TNC Test CD fixtures).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
PORT="${1:-8765}"
cd "$ROOT"
echo "Banco de pruebas → http://127.0.0.1:${PORT}/site/"
echo "WAV: ${ROOT}/tracks/wav/"
echo "Ctrl+C para parar."
exec python3 -m http.server "$PORT" --bind 127.0.0.1
