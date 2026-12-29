# Pruebas

| Qué | Cómo |
|---|---|
| Compilar el VPK | `tools/vita.sh` |
| PC con capturas | `VS_FAKEPAD=1 VS_BOTON="170:2,230:0" tools/pc.sh NOMBRE FRAMES "f1 f2" [--warp room_splash 30 SALA]` |
| Vita3K | `tools/v3k.sh NOMBRE SEGUNDOS CADA 'captura.txt=100 27;warp.txt=room_splash 30 SALA' cap11.bmp` (acaba al salir la última captura) |
| Combate en Vita3K | `tools/combate.sh NOMBRE` |
| Mismo resultado con y sin atajos | PC con `--hash 5`, una vez normal y otra con `VS_SINATAJOS=1`; las huellas deben coincidir |
| Velocidad por partes | PC con `--profphase` |
| Datos privados o del juego en el VPK | `tools/privacidad.py build/vita/joylancer.vpk USUARIO` (el correo de Quantico es de su licencia) |

`VPKDIR=vita_aot` hace que Vita3K pruebe el VPK de `build/vita_aot`; `BIN=` cambia el ejecutable de `tools/pc.sh`.

En la Vita las mismas pruebas van en `ux0:data/joylancer/save/`: `warp.txt`, `guion.txt` y `profphase`; los tiempos salen en `vsrunner.log` (se descarga con la app cerrada).

Botones de prueba: 0 ✕, 1 ○, 2 □, 3 △, 4 L, 5 R, 8 SELECT, 9 START, 12–15 cruceta arriba, abajo, izquierda, derecha.
Las capturas van a `work/cap/` y los registros a `work/v3k/` y `work/s/`, fuera del repositorio.
