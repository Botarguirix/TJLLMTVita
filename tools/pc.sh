#!/bin/bash
# tools/pc.sh NOMBRE FRAMES "f1 f2 ..." [args] : ejecuta en PC y saca capturas PNG en work/cap/NOMBRE_F.png
cd "$(dirname "$0")/.."; PYC=$(command -v python); export PATH=/c/msys64/ucrt64/bin:$PATH; mkdir -p work/cap work/s
N=$1; F=$2; S=$3; shift 3; A=(); for f in $S; do A+=(--shot $f work/cap/${N}_$f.bmp); done
SV=${SAVE:-work/s/$N}; mkdir -p $SV
timeout ${T:-55} ${BIN:-build/pc/vsrunner} work/datos/vsdata "C:/Program Files (x86)/Steam/steamapps/common/Joylancer" $SV --turbo --det 1 --frames $F "${A[@]}" "$@" > work/s/$N.log 2>&1; echo "$N rc $?"
for f in $S; do [ -f work/cap/${N}_$f.bmp ] && "${PYREAL:-$PYC}" tools/bmp2png.py work/cap/${N}_$f.bmp && rm work/cap/${N}_$f.bmp; done
grep -vE '^\[(gfx|arranque|shader|falta|paths|vaot)' work/s/$N.log | cut -c1-230 | head -${L:-40}
