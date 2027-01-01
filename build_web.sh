#!/bin/bash
# Tarayici surumunu derler: web/page.html + WASM -> web/index.html (pip install ziglang)
set -e
cd "$(dirname "$0")"; W=$(mktemp -d)
${ZIG:-python3 -m ziglang} cc -target wasm32-freestanding -O2 -s -nostdlib -Wl,--no-entry src/wasm.c src/core.c -o "$W/s.wasm"
python3 - "$W/s.wasm" <<'P'
import base64, sys
h = open("web/page.html", encoding="utf-8").read()
open("web/index.html", "w", encoding="utf-8").write(h.replace("@@WASM@@", base64.b64encode(open(sys.argv[1], "rb").read()).decode()))
P
echo "tamam: web/index.html"
