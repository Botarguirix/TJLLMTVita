#!/bin/bash
# tools/v3k.sh NOMBRE SEGUNDOS CADA [pruebas] [archivo que marca el final] : ejecuta el VPK en el Vita3K propio y resume
cd "$(dirname "$0")/.."; rm -f work/v3k/$1/f*.png work/v3k/$1/cap* work/v3k/$1/*.log work/cap/vi.png
pwsh -NoProfile -File tools/vita3k.ps1 -Tag $1 -Segundos $2 -Cada $3 -Pruebas "$4" -Hasta "$5" | tail -20
grep '|C|' work/v3k/$1/vita3k.log | head -5 | cut -c1-200
[ -f work/v3k/$1/vsrunner.log ] && grep -vE '^\[(shader|falta|paths|vaot)' work/v3k/$1/vsrunner.log | tail -${L:-25} | cut -c1-280
python tools/mos.py work/cap/v.png 3 $(ls -v work/v3k/$1/f*.png); ls work/v3k/$1 | wc -l
# capturas internas (save/captura.txt): mosaico en work/cap/vi.png
S=work/vita3k/storage/ux0/data/joylancer/save; if ls $S/cap*.bmp >/dev/null 2>&1; then for f in $S/cap*.bmp; do mv $f work/v3k/$1/; done; python tools/mos.py work/cap/vi.png 3 $(ls -v work/v3k/$1/cap*.bmp); echo "capturas: $(ls work/v3k/$1/cap*.bmp | wc -l)"; fi
