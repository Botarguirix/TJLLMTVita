#!/bin/bash
# Compila el conversor y el traductor para el navegador (dentro de Linux/WSL). Uso: tools/web/wasm.sh RUTA_WASI_SDK
set -e
P="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$P/build/web_site"
C="$1/bin/clang++ --target=wasm32-wasip1 -std=c++17 -O2 -fno-exceptions -I$P/motor/src -z stack-size=8388608 -Wl,--max-memory=2147483648"
$C "$P/motor/src/convert_vsd.cpp" "$P/motor/src/stbimpl.cpp" "$P/tools/web/convertir.cpp" -o "$P/build/web_site/convertir.wasm"
$C "$P/motor/src/vsd.cpp" "$P/motor/tools/vsaot.cpp" -o "$P/build/web_site/vsaot.wasm"
