#!/bin/bash
# Konsol icin derler. Gerekenler: pip install ziglang, libsdl2-dev (yalnizca basliklar), binutils.
# Cihazin kendi SDL2'si kullanilir; burada yalnizca baglama icin bos bir kutuphane uretilir.
set -e
cd "$(dirname "$0")"; ZIG="${ZIG:-python3 -m ziglang}"; W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
gcc -c src/main_sdl.c -o "$W/m.o"
nm -u "$W/m.o" | grep -o 'SDL_.*' | sed 's/.*/void &(void){}/' > "$W/stub.c"
T="-target aarch64-linux-gnu.2.17"
$ZIG cc $T -shared -nostdlib -Wl,-soname,libSDL2-2.0.so.0 -Wno-incompatible-library-redeclaration "$W/stub.c" -o "$W/libSDL2-2.0.so.0"
cp -rL /usr/include/SDL2 "$W/"; R=$(find /usr/include -name _real_SDL_config.h | head -1)
if [ -n "$R" ]; then mkdir -p "$W/SDL2/SDL2"; sed -E '/MMINTRIN|3DNOW/d' "$R" | tee "$W/SDL2/SDL2/_real_SDL_config.h" > "$W/SDL2/_real_SDL_config.h"; fi
N=""; for h in MMINTRIN XMMINTRIN EMMINTRIN PMMINTRIN IMMINTRIN MM3DNOW; do N="$N -DSDL_DISABLE_${h}_H"; done
$ZIG cc $T -mcpu=cortex_a35 -O2 -s $N -I"$W" src/main_sdl.c src/core.c "$W/libSDL2-2.0.so.0" -lm -o sampler
echo "tamam: $(pwd)/sampler"
