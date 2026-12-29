#!/bin/bash
# compila el VPK: tools/vita.sh
cd "$(dirname "$0")/.."; export VITASDK=/c/vitasdk PATH=/c/msys64/ucrt64/bin:/c/vitasdk/bin:$PATH; rm -f build/vita/*.vpk*
cmake --build build/vita -j8 2>&1 | grep -E 'error|FAILED|undefined' -A3 | head -${L:-30}; ls -la build/vita/*.vpk
