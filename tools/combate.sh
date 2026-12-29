#!/bin/bash
# combate con botones en Vita3K, 12 capturas; resumen en work/v3k_NOMBRE.txt
cd "$(dirname "$0")/.."; S=work/vita3k/storage/ux0/data/joylancer/save
for e in 170:2 185:3 230:0 245:2 280:0 300:1 330:4 360:5; do echo "${e%:*} 6 b ${e#*:}"; done > $S/guion.txt
L=60 bash tools/v3k.sh $1 ${2:-170} 4 'captura.txt=100 27;warp.txt=room_splash 30 room_challenge_world1_1' cap11.bmp > work/v3k_$1.txt 2>&1; rm $S/guion.txt
