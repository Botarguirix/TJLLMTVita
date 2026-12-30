# The Joylancer PS Vita — Roadmap

✅ visto en la Vita · 🖥️ solo en PC o Vita3K · ⬜ pendiente. Los estudios sobre archivos se marcan «hecho».

## Ahora
**0.2.0** (30-12-2026, publicada: release v0.2.0, descargada y comprobada por SHA-256; página `ecacadb3…`): la página `tools/web/` saca el VPK personal en el navegador. El VPK público es el mismo de la 0.1.0 (baja a 40 en `area3_stage1`). Falta jugarlo a mano, el sonido, la memoria total y la carga por núcleo.

## Hitos
| # | Hito | Estado |
|---|---|---|
| H0 | Copia comprobada, viabilidad y ruta elegida (copia del motor de Samurai Gunn, reforzada) | hecho |
| H1 | PC: lee `data.win`, título y menús | 🖥️ |
| H2 | PC: fase con colores, música y controles | 🖥️ (la música suena según el registro; nadie la ha escuchado) |
| H3 | Vita3K propio (`work/vita3k/`): prepara los datos, arranca y se combate | 🖥️ |
| H4 | Vita3K: todas las salas, modos, guardado tras jugar y segundo arranque | ⬜ (🖥️ las 322 salas en PC, guardado y segundo arranque; faltan los modos) |
| H5 | Vita: arranca, prepara los datos y se juega | ⬜ (✅ arranca, prepara y combate automático; falta jugarlo a mano) |
| H6 | Vita: 60 fps en las salas pesadas, con RAM, VRAM, audio y núcleos medidos | ⬜ |
| H7 | Vita: partida completa por el usuario | ⬜ |
| H8 | Extras: MODS con fuentes, táctil, logros locales, arte propio definitivo | ⬜ |
| H9 | Publicación del VPK con solo el motor | ✅ 29-12-2026 |
| H10 | Herramienta del VPK personal, README y release según las reglas [35](https://github.com/Botarguirix/VitaComun4Claude/blob/main/conocimiento/35_HERRAMIENTA_DEL_VPK_PERSONAL.md) y [36](https://github.com/Botarguirix/VitaComun4Claude/blob/main/conocimiento/36_RELEASE_VPK_PUBLICO_HERRAMIENTA_Y_README.md) de VitaComun (leídas el 28-12-2026) | ✅ 29-12-2026 |

## Hecho para los 60 fps
- 🖥️ Láminas de 8 bits: 80 MB en vez de 320. La paleta la aplica la GPU de la Vita sola.
- 🖥️ Imagen a 960×540 desde los 1280×720 del juego.
- 🖥️ Los ~300 bloques rompibles de una sala ya no revisan los golpes uno a uno: esa fase pasa de ~2,0 a ~0,7 ms en PC. 360 huellas de estado iguales con y sin el atajo (`VS_SINATAJOS=1`).
- 🖥️ El paso final de los bloques rompibles se resuelve en código propio (`natBloque`): esa fase −45 % y la lógica −30 % en PC. 5 salas con 360 huellas iguales con y sin él (`VS_SINBLOQUES=1`). ✅ En la consola de pruebas: lógica 29 → 22 ms, 23 → 26 pasos.
- 🖥️ Arreglado un bloqueo total: una bomba que agota sus rebotes se quedaba en bucle (una instancia destruida ya no choca). Visto en `room_area2_stage2_room1` y `room_area1_stage2a_room1`.

- ✅ `scr_draw_painting` en código propio (`natPintura`, se apaga con `VS_SINPINTURA=1`): en PC, 480 huellas y 4 fotos iguales con y sin él; en la consola de pruebas el convoy de solo motor pasa de 30–36 a 44–55.
- 🖥️ Arreglado: el atajo de bloques no respetaba la pausa ni el efecto de "ASTRAL EYES" (leía mal dos variables globales).
- 🖥️ Traductor en la consola (`save/vaot_arm`): sin errores en Vita3K; en la consola de pruebas, ganancia poco clara. Sigue apagado.

## Lo siguiente
- ⬜ Medir sin el medidor: solo `save/sampler` y las líneas `[imagenes]`. `profphase` y `profdibujo` frenan más del doble en la Vita; las cifras antiguas de esta lista (22 ms de lógica, 15 de dibujo, código nativo «peor», dibujo a la mitad) se tomaron con ellos y no valen.
- ⬜ Tirones sueltos en combate: pasos de 31 a 57 ms (frames 32, 106, 107 y 204) al aparecer cosas.
- ⬜ Probar salas más cargadas y con enemigos en pantalla.
- ⬜ Baldosas agrupadas (0,3 ms).
- ⬜ Creación de la primera sala: ~10–20 s en Vita3K. Ver qué lee y repartirlo.
- ⬜ Audio: picos de mezcla de hasta 93 ms en el emulador al empezar una canción. El tope es 1 ms: medir en la Vita.
- ⬜ Entrar andando en `room_area1_stage2b_room2` y `room_area1_stage1_room3`; con el salto de pruebas no se ve al personaje.
- ✅ Código nativo generado desde el juego (`vsaot`, `build/vita_aot`): en la consola de pruebas quita la bajada del convoy (30 → 60). Lo descartado el 28-12 estaba mal medido. No puede ir en el VPK público.
- ✅ Compilar con lo aprendido (PGO, `-DVS_PGO=gen` y `use`): el VPK de solo motor pasa de 30–59 a 60 casi siempre. No lleva nada del juego.
- ⬜ Bajadas sueltas (48–59): hay pasos de 25 a 62 ms al aparecer cosas (`[tiron]`), sobre todo en `areaa_stage2` y `area2_stage2`.

## Builds
| Fecha | VPK (SHA-256) | RAM | VRAM | Audio | Núcleos 0/1/2/3 | fps | Relojes | Estado |
|---|---|---|---|---|---|---|---|---|
| 28-12-2026 | 00.01 `066161ed…` | sin medir | sin medir (láminas: 80 MB) | sin medir | sin medir | 29–56 en Vita3K, no vale como medida | — | 🖥️ |
| 28-12-2026 | 00.01 solo motor | heap 62 MB (total sin medir) | 15 MB libres en combate (láminas: 80 MB) | mezcla peor 8–20 ms (tope 1) | sin medir por núcleo | combate: 22–25 pasos, 11–12 imágenes | 444/222 | ✅ arranca; no llega a 60 |
| 28-12-2026 | 00.01 `fc2b138c…` solo motor, bloques en nativo | heap 62 MB (total sin medir) | 15 MB libres en combate | mezcla peor 10 ms (un pico de 118) | sin medir por núcleo | combate: 26 pasos, 14 imágenes (28 y 28 sin dibujo a la mitad) | 444/222 | ✅ no llega a 60 |
| 28-12-2026 | el mismo `fc2b138c…`, sin medidor (solo muestreo) | heap 62 MB (total sin medir) | 15 MB libres en combate (láminas: 80 MB) | mezcla peor 9–13 ms (tope 1) | sin medir por núcleo | combate: **60 pasos, 60 imágenes**; espera libre 19–26 % | 444/222 | ✅ una sala, automático |
| 29-12-2026 | 00.01 compilada `ca5e35e4…` (personal), sin medidor | heap 59–60 MB (total sin medir) | 15 MB libres (láminas: 80 MB) | mezcla peor 9–11 ms (tope 1) | sin medir por núcleo | 8 fases: 60; bajadas sueltas a 56 | 444/222 | ✅ automático |
| 29-12-2026 | 00.01 solo motor `c0e2b00b…`, cuadros en nativo | heap 61–64 MB (total sin medir) | 15 MB libres (láminas: 80 MB) | mezcla peor 9–11 ms (tope 1) | sin medir por núcleo | 4 de 8 fases a 60; convoy 44–55, `areaa_stage2` 30–59, `area2_stage2` 47–58, `area2_stage4` 56–60 | 444/222 | ✅ no llega a 60 |
| 29-12-2026 | 00.01 compilada `6693d2b5…` (personal) | sin mirar | sin mirar | sin mirar | sin medir por núcleo | 3 fases duras: 60, bajadas sueltas a 55 | 444/222 | ✅ automático |
| 29-12-2026 | 00.01 solo motor PGO | sin mirar | sin mirar (láminas: 80 MB) | sin mirar | sin medir por núcleo | 8 fases: 60 casi siempre, peor tramo 48 | 444/222 | ✅ automático |

## Cambios respecto al original
- Mando: ✕ saltar y aceptar, □ lanza, ○ esquivar y volver, △ cargar motor, L deslizar, R objeto y burla, START pausa. Las combinaciones originales siguen valiendo y todo se puede cambiar en el juego.
- El cuestionario inicial resume estos controles en lugar de preguntar por teclado o mando.
| 29-12-2026 | **0.1.0 público** (release) | heap 76 MB (total sin medir) | sin mirar (láminas: 80 MB) | sin mirar | sin medir por núcleo | peor tramo 40 (`area3_stage1`), 52–53 en otras dos; resto 59–60 | 444/222 | ✅ automático |
| 29-12-2026 | 0.1.0 personal de la herramienta | heap 61 MB (total sin medir) | sin mirar (láminas: 80 MB) | sin mirar | sin medir por núcleo | 8 fases: peor tramo 56 | 444/222 | ✅ automático |
| 29-12-2026 | VPK de la página web `76cd3ae8…` (personal, compilado en el navegador) | heap 55–59 MB (total sin medir) | 15 MB libres (láminas: 80 MB) | mezcla: ~10–17 ms, picos sueltos de hasta 116 (tope 1) | sin medir por núcleo | 7 de 8 fases: peor tramo 54–60; `area2_stage2` 48,7 y al repetir 54,9 y 58,8 | 444/222 | ✅ automático |

Vita3K no se ha repetido con los VPK de la 0.1.0.
