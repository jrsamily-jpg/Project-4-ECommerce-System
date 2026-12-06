#!/bin/bash
set -eu
cd "$(dirname "$0")"
url=http://127.0.0.1:8765
health() { curl -fsS --max-time 2 "$url/api/health" 2>/dev/null | grep -q '"Campus Store"'; }
if health; then open "$url"; exit 0; fi
make dashboard
./dashboard &
server_pid=$!
trap 'kill "$server_pid" 2>/dev/null || true' EXIT
for attempt in {1..50}; do
    kill -0 "$server_pid" 2>/dev/null || { wait "$server_pid"; exit 1; }
    if health; then open "$url"; wait "$server_pid"; exit; fi
    sleep 0.2
done
echo "The dashboard did not start on port 8765." >&2
exit 1
