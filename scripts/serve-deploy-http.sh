#!/usr/bin/env bash
# Serve deploy/ over HTTP for KolibriOS guest download (guest uses http://10.0.2.2:PORT/...)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DEPLOY="${DEPLOY_DIR:-$ROOT/deploy}"
PORT="${HTTP_PORT:-8765}"
LOG_DIR="${LOG_DIR:-$ROOT/tmp/http-deploy-server}"
mkdir -p "$LOG_DIR"
cd "$DEPLOY"
echo "Serving $DEPLOY at http://0.0.0.0:$PORT/ (guest: http://10.0.2.2:$PORT/)"
echo "Update files in $DEPLOY then re-download in guest; no ISO remaster needed."
exec python3 -m http.server "$PORT" --bind 0.0.0.0
