#!/bin/bash
# Sampler'i kaldirir. /roms/sampler icindeki sesler ve sarkilar silinmez.
python3 /home/ark/sampler8/menu/menu.py cikar || exit 1
rm -f "/roms/sampler8/8 Bit Sampler.sh"; rmdir /roms/sampler8 2>/dev/null
rm -f /roms/themes/*/_inc/systems/logo-white/system/sampler8.svg
rm -f /roms/themes/*/_inc/systems/logo-color/system/sampler8.svg
rm -f /roms/themes/*/_inc/systems/fullscreen/sampler8-art-fs.jpg
rm -f /roms/themes/*/_inc/systems/fullscreen-bg/basic/sampler8-gamelist-basic.jpg
rm -f /roms/themes/*/_inc/systems/fullscreen-bg/metadata/sampler8-gamelist-metadata.png
for f in menu/menu.py menu/sampler8.svg menu/sampler8-color.svg menu/art.jpg menu/art.png sampler run.sh es_systems.cfg.orig uninstall.sh; do
  rm -f "/home/ark/sampler8/$f"
done
rmdir /home/ark/sampler8/menu /home/ark/sampler8 2>/dev/null
sudo systemctl restart emulationstation
echo "Kaldirildi. Sesler ve sarkilar: /roms/sampler"
