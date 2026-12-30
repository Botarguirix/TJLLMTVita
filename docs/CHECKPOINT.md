# Punto de guardado — 29-12-2026

✅ Vita · 🖥️ PC y Vita3K.

## En la Vita (PCH-1001, 444/222 MHz)
- Prepara los datos en la consola en unos 3 minutos y llega al registro.
- Combate con pulsaciones automáticas, **sin medidor: 60 imágenes y 60 pasos por segundo** (`work/muestreo73.sh`). Con `profphase` + `profdibujo` salen 14 y 26: el medidor era el freno.
- Al repetir pruebas, `fs upload` de un archivo ya subido y borrado falla en silencio: usar `--transfer-state` propio y comprobar que está. Sin perfil, el juego sale en verde.
- **Instalada en la consola de pruebas la de solo motor con PGO** (29-12, `build/vita_pgo`): traduce las 5631 rutinas al cargar (1,9 s, +11 MB) y ya no hay parones en plena partida. 6 fases a 58–60; `areaa_stage2` baja hasta 53 y `area3_stage1` hasta 52 en momentos cargados. Arranque: pantalla inicial 6,7 s (antes 16). ✅ En la consola: 444/222.
- Datos en `ux0:data/joylancer/`; sin perfiles de prueba.
- La consola de pruebas no tiene plugin para subir a 500 MHz.

## Página web para sacar el VPK (29-12-2026)
- `python tools/web/abrir.py`; sin guardar en el repositorio ni publicar. `build/web_site/` se rehace con `tools/web/preparar.py`.
- ✅ Su VPK, en la consola de pruebas (444/222): 5631/5631 rutinas, 8 fases; `area2_stage2` baja a veces (48,7 en una de tres pasadas) por los choques (`scr_phys_move_x`).
- Instalado ahora en la consola de pruebas; atajo quitado, quedan los perfiles de prueba (y lo que el usuario haya jugado con ellos). Consola libre.

## Visto funcionando
- Vita3K, desde cero: prepara los datos en ~16 s (idénticos a los del PC) y entra al juego.
- Vita3K: logos, introducción, título, menú principal, opciones y un combate con salto, lanza, esquiva, motor y deslizamiento.
- PC: además, cuestionario inicial, tutorial, mapa, dos fases y los tres modos de color.
- PC: las 322 salas cargan sin cierres ni errores. Vita3K: al terminar una fase se guarda el progreso.
- El perfil guardado se carga al volver a abrir. Copia de partidas y perfiles en `save/respaldo/` (3 últimas).

## Juego automático (28-12-2026)
- 🖥️ 178 salas con pulsaciones al azar (`work/recorre.sh`) y las 28 fases entrando por su título (`work/juega_fases.sh`): sin cierres ni avisos. Se ven combates, jefes y «stage complete». No prueba que las fases se puedan terminar.
- Para que aparezca el personaje hay que saltar a `room_..._titlecard`, no a la sala.
- `area4_stage3` y `area4_stage4` acaban en `room_area4_template` (no hay salas en el juego).

## Checkpoint 29-12-2026
- 6 rutinas pequeñas hechas en el motor (`atajosHojas` en `motor/src/fn_joylancer.cpp`; apagar con `save/sinhojas`). 🖥️ PC, 6 fases: mismo estado y mismas fotos que las originales (`work/huellas2.sh`).
- ✅ En la consola: 444/222, PGO regrabado: 8 fases a 60 casi siempre. Tramos sueltos bajos: `area3_stage1` 52, `area2_stage2` 55–57, `areaa_stage2` y `arean_stage1` 57. Heap 76 MB, audio peor 24 ms.
- Instalada en la consola de pruebas esta versión; sin archivos de prueba; consola libre. Grabar: `work/graba.sh`; medir: `work/mide.sh`.

## Siguientes pasos, en orden
1. El usuario lo juega a mano en la Vita y escucha el sonido.
2. Audio (peor mezcla 10–17 ms, tope 1), RAM total y carga por núcleo.
3. Tirones de `area2_stage2` (cientos de `instance_place` en un paso; dos intentos de acelerarlo el 29-12 no ganaban nada) y `areaa_stage2`.
4. Release 0.2.0 publicada el 30-12-2026. Para rehacer el paquete: `python tools/web/preparar.py` y `python tools/web/empaquetar.py 0.2.0 <palabras privadas>`; los `.wasm` con `tools/web/wasm.sh`.

## Compilar con lo aprendido (PGO)
Siempre en `build/vita_pgo`. Repetir entero si cambia el motor.
1. `cmake -S motor -B build/vita_pgo -DVS_AOT=OFF -DVS_PGO=gen` y compilar; instalar con `work/instala73pgo.sh`.
2. `TAG=gen_ work/fases73pgo.sh` con las 8 fases (la versión que graba arranca lenta: el guion espera 90 s por fase; comprobar que salen los 8 `.bin`) (deja `work/vita/pgo_gen_*.bin`).
3. Apartar los `.gcda` viejos y, por cada `.bin`: `arm-vita-eabi-gcov-tool merge-stream archivo.bin`.
4. Mismo `cmake` con `-DVS_PGO=use`, compilar, instalar y medir.

## Sin comprobar
- Sonido de oído, jugarlo a mano en la Vita, salas en Vita3K o Vita, dos jugadores, RAM total y carga por núcleo.

## Cosas que cuestan tiempo si se olvidan
- **En la Vita no medir velocidad con `save/profphase` ni `save/profdibujo`**: frenan más del doble. Usar `save/sampler`.
- **Vita3K lee dos `config.yml`**: el de `work/vita3k/` y el de `work/vita3k/emu/`. Tienen que ser iguales. Con OpenGL el emulador se cae; usar Vulkan.
- `disable-surface-sync: false` es lo que permite sacar capturas. Las tres primeras lecturas salen negras (el motor ya las descarta).
- Vita3K descomprime 64 MB por cada paleta y lámina (parones de 3 s). `save/vita3k` activa otra vía solo para el emulador; lo pone `tools/vita3k.ps1`. **En la consola ese archivo no debe existir.**
- `vglMemFree` no vale en Vita3K: da siempre 2,7 MB o cifras absurdas.
- `--profcode` apaga los atajos nativos; para medir con ellos, `--profphase`.
- En el logo de Digerati faltan letras también en los datos originales: son blancas sobre blanco.
- vitaGL sin logo de arranque en `work/vitagl/` (biblioteca y su `vitaGL.h`).

## Release 0.1.0 (29-12-2026)
- El usuario eligió publicar sin las rutinas del juego rehechas a mano y dar la herramienta para generarlas desde la copia propia.
- Las rutinas a mano viven en `privado/atajos_joylancer.inc` (git lo ignora); se compilan con `-DVS_ATAJOS=ON`. Sin copia en GitHub público: guardar aparte.
- VPK público: `-DVS_AOT=OFF -DVS_PGO=use -DVS_ATAJOS=OFF` en `build/vita_pgo`. Personal: `python tools/vpk_personal.py "<juego>"`.
- El historial anterior quedó en el repositorio privado `TJLLMTVita-privado` y en `work/`.
