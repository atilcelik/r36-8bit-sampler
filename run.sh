#!/bin/bash
# Sampler'i baslatir (ARCADE ana ekranindaki 8 Bit Sampler'dan).
DIR=/home/ark/sampler8
printf "\033c" > /dev/tty1 2>/dev/null
export SDL_ASSERT="always_ignore"
"$DIR/sampler" /roms/sampler > /tmp/sampler8.log 2>&1
rc=$?
printf "\033c" > /dev/tty1 2>/dev/null
exit $rc
