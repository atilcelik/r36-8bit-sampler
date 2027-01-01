#!/bin/bash
# 8 Bit Sampler kurulumu. Konsolda 'ark' kullanicisiyla bu klasorun icinden: ./install.sh
# Home Assistant paneline dokunmaz; ARCADE ana ekranina kendi sistemini ekler.
set -e
SRC="$(cd "$(dirname "$0")" && pwd)"; DIR=/home/ark/sampler8
say() { printf "\e[36m==>\e[0m %s\n" "$*"; }
[ "$(id -un)" = "ark" ] || { echo "Lutfen 'ark' kullanicisiyla calistirin."; exit 1; }
[ "$(uname -m)" = "aarch64" ] || { echo "Bu paket 64 bit ARM konsol icindir."; exit 1; }
if ldd "$SRC/sampler" | grep -q "not found"; then echo "Eksik kutuphane:"; ldd "$SRC/sampler" | grep "not found"; exit 1; fi
say "Dosyalar $DIR klasorune kopyalaniyor"
mkdir -p "$DIR/menu"
cp "$SRC/sampler" "$DIR/sampler.yeni"; mv -f "$DIR/sampler.yeni" "$DIR/sampler"
cp "$SRC/run.sh" "$SRC/uninstall.sh" "$DIR/"; cp "$SRC"/menu/* "$DIR/menu/"
chmod +x "$DIR/sampler" "$DIR"/*.sh
mkdir -p /roms/sampler/samples /roms/sampler/songs /roms/sampler8
cp "$SRC/8 Bit Sampler.sh" "/roms/sampler8/8 Bit Sampler.sh"; chmod +x "/roms/sampler8/8 Bit Sampler.sh"
say "ARCADE ana ekranina '8 Bit Sampler'"
python3 "$DIR/menu/menu.py" ekle
THEME=$(grep -o 'name="ThemeSet" value="[^"]*' /home/ark/.emulationstation/es_settings.cfg 2>/dev/null | sed 's/.*value="//' || true)
T="/roms/themes/$THEME/_inc/systems"; M="$DIR/menu"
if [ -n "$THEME" ] && [ -d "$T/logo-white/system" ]; then
  say "Tema gorselleri ($THEME)"
  cp "$M/sampler8.svg" "$T/logo-white/system/sampler8.svg"
  if [ -d "$T/logo-color/system" ]; then cp "$M/sampler8-color.svg" "$T/logo-color/system/sampler8.svg"; fi
  if [ -d "$T/fullscreen" ]; then cp "$M/art.jpg" "$T/fullscreen/sampler8-art-fs.jpg"; fi
  if [ -d "$T/fullscreen-bg/basic" ]; then cp "$M/art.jpg" "$T/fullscreen-bg/basic/sampler8-gamelist-basic.jpg"; fi
  if [ -d "$T/fullscreen-bg/metadata" ]; then cp "$M/art.png" "$T/fullscreen-bg/metadata/sampler8-gamelist-metadata.png"; fi
else
  say "Tema '$THEME' taninmadi: logo yerine '8 Bit Sampler' yazisi gorunecek"
fi
say "Ekran yeniden baslatiliyor"
sudo systemctl restart emulationstation
say "Tamam. WAV dosyalarini /roms/sampler/samples icine koyun. Kaldirmak icin: $DIR/uninstall.sh"
