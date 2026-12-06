#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=${1:-_site}
mkdir -p "$out"
em++ -std=c++17 -O2 -fexceptions pages/browser.cpp commands.cpp --no-entry \
  --embed-file data/campus.txt -sMODULARIZE=1 -sEXPORT_NAME=createCampus \
  -sENVIRONMENT=web -sALLOW_MEMORY_GROWTH=1 \
  -sEXPORTED_FUNCTIONS='["_campus_init","_campus_query"]' \
  -sEXPORTED_RUNTIME_METHODS='["ccall"]' -o "$out/campus.js"
cp web/style.css web/app.js pages/transport.js "$out/"
python3 - "$out" <<'PY'
from pathlib import Path
import sys
root=Path(sys.argv[1])
page=Path('web/index.html').read_text().replace('href="/style.css"', 'href="./style.css"')
page=page.replace('<script defer src="/app.js"></script>', '<script defer src="./campus.js"></script><script defer src="./transport.js"></script><script defer src="./app.js"></script>')
assert './transport.js' in page
page=page.replace('Workspace <span', 'Browser demo · Changes saved in this tab <span')
(root/'index.html').write_text(page)
PY
