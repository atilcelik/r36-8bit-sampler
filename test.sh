#!/bin/bash
# Ekransiz testler ve ekran goruntuleri (out/)
cd "$(dirname "$0")"; mkdir -p out
gcc -O1 -g -Wall -Wextra -Wno-misleading-indentation -fsanitize=address,undefined src/test.c src/core.c -o /tmp/t && ASAN_OPTIONS=detect_leaks=0 /tmp/t out 2>&1 | tail -30
