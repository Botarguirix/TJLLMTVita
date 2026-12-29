# Viabilidad: The Joylancer: Legendary Motor Knight en PS Vita

27-12-2026. **Viable.** Nada se ha ejecutado aún: 📏 medido en los archivos · ⚠️ estimación.

## Copia
| Dato | Valor 📏 |
|---|---|
| Tienda | Steam, App ID 315540, depot 315541, build 937390, instalada por el cliente de Steam |
| Versión | Ejecutable 1.0.1.13 |
| `data.win` (35 723 798 bytes) | `afb0d48ef43051fd3c50343a7b3d2d40ae0111bd35eff3e55ea6cd7f7ca68dc4` |
| `JOYLANCER.exe` | `91680605c499a5b94a4e997ebbc83c2f54dea0cebb2530a31b4bb8e6eae44f21` |
| `SGAudio.dll` | `e6d9505e26b4d3c07863f4cfa5a4f4fb7c7e38d03ddaba2b47048ba0351c635f` |
| `suplex.ini` | `04da8ace77eb9a5d92e77104817c8ff5a0bfc985af3f437a54220d5c95751d51` |
| Señales de copia pirata | Ninguna encontrada |

## Qué es por dentro 📏
| Pregunta | Dato |
|---|---|
| Motor | GameMaker Studio 1.0.0.1657, bytecode 14. No es YYC |
| Contenido | 1923 scripts, 623 objetos, 322 salas (varias son de desarrollo), 1780 sprites |
| Velocidad | 60 pasos por segundo en 300 salas; 30 en 22. Pendiente ver si alguna de esas 22 se usa: el juego también fija la velocidad por código |
| Imagen | 1280×720, con píxeles a ×4 en los personajes. A ×0,75 quedan a ×3 exactos: 960×540, con 2 líneas negras arriba y abajo |
| Texturas | 5 láminas de 4096×4096: 320 MiB sin comprimir |
| Colores por lámina | 117, 80, 46, 65 y 77: caben en 8 bits **sin pérdida** (80 MiB) |
| Shaders | 4 incluidos; en uso solo el cambio de paleta |
| Superficies | Una sola llamada a crearlas: lejos del límite de 48 |
| Sonido | 81 efectos (8,9 MiB) y 17 canciones Ogg estéreo de 44,1 kHz |
| DLL | `SGAudio.dll` (música): hay que rehacer sus funciones |
| Sala con más objetos | `room_stagemap_antoria`: 539 objetos y 5036 baldosas. De acción: `room_area1_stage2b_room2`, 526 y 4245 |
| Funciones que faltan en el motor de Samurai Gunn | 49 de 1163 nombres |

## Caminos
| Camino | Trabajo | Riesgo | Se puede publicar |
|---|---|---|---|
| **A. Motor propio (partiendo de una copia del de SamuraiGunnVita) + vitaGL, traduciendo la lógica en la consola** | Medio | Medio: velocidad en salas llenas | Sí |
| B. A + lógica traducida en el PC | Más | Bajo en velocidad | Ese VPK no; solo un convertidor |
| C. YoYo Loader | Incierto | Necesita un ejecutable de Android compatible | — |
| D. sceGxm directo o vkvita | Mucho más | vkvita es experimental y GPL-3.0; el juego no usa Vulkan | Sí |

**Recomendado: A**, con B de reserva si la consola no llega a 60.

## Comparativa de motores (28-12-2026)
Comparados 14 motores propios de GameMaker, Butterscotch (público) y YoYo Loader. The Joylancer usa 244 funciones de GameMaker. «Faltan» es una búsqueda por nombre en el código: que el nombre aparezca no prueba que funcione bien. No se ha ejecutado ninguno con este juego.

| Motor | Faltan | A favor | En contra |
|---|---|---|---|
| **Samurai Gunn** | 49 | El único propio ya visto en la Vita con esta misma versión (bytecode 14), con el fallo de `with` anidados corregido; traduce la lógica en la consola | Sin 8 bits ni dibujo en otro núcleo |
| Star of Providence | 45 | Baldosas agrupadas; guardado en segundo plano | Hecho para bytecode 17; sin la corrección de `with` |
| Ringo Ishikawa | 45 | Láminas de 8 bits con paleta | Bytecode 17; sin traducción de la lógica |
| Castle of No Escape 2 · 12B6 · Luna Nights · Sea Salt | 50 · 52 · 55 · 58 | Misma familia que Samurai | Sin ventaja clara aquí |
| Disc Room · Rusted Moss · Dead Estate | 54 · 58 · 64 | Dead Estate dibuja desde otro núcleo | Bytecode 17; otra base |
| Aquatic · Fighties · Momodora · Valdis | 73 · 77 · 86 · 170 | — | Les falta más |
| Butterscotch | 18 | Admite bytecode 14 y Vita; ya trae los giros `d3d_*` | Sin traducción de la lógica ni reparto en núcleos a la vista; su README avisa de lentitud con muchos objetos en máquinas modestas; fallos de imagen abiertos en Vita; licencia AGPL-3.0; le falta `external_call`, que usa la música |
| YoYo Loader | — | Usa el motor oficial de Android | Necesita un ejecutable compatible; sin ficha de este juego en su lista de GitHub |

**Decisión propuesta:** base de Samurai Gunn, más estas piezas propias: láminas de 8 bits (`paleta.h`, Ringo), dibujo desde otro núcleo (`glcola.h`, Dead Estate), baldosas agrupadas y guardado en segundo plano (Star of Providence).
Butterscotch solo como **referencia en el PC** para comparar comportamientos, si el usuario aprueba descargarlo. No copiar su código: la AGPL obligaría a publicar el port con esa licencia.

## Presupuesto a 500/222 MHz
| Recurso | Previsto | Tope |
|---|---|---|
| CPU | ⚠️ Lo más justo. 16,7 ms por frame; Samurai Gunn gastó 6–8 ms de lógica con 4 jugadores a 444 MHz, pero es un juego más pequeño | 16,7 ms |
| GPU | ⚠️ Holgada si el cambio de colores se hace por tabla y no como en el original, que busca color a color en cada píxel | 16,7 ms |
| RAM | ⚠️ 120–180 MiB | 381 MiB |
| VRAM | ⚠️ 88–95 MiB con todas las láminas; ~63 MiB quitando las zonas vacías | 112 MiB |
| Audio | ⚠️ 0,3–0,9 ms; canción leída en otro núcleo | 1 ms |

Reparto: núcleo 0 lógica · 1 dibujo · 2 sonido y carga · 3 (CapUnlocker) guardado y apoyo.

## Riesgos
1. Lógica del juego con muchos enemigos y objetos [CPU-bound].
2. La compresión habitual (DXT5) cambia los colores y **rompería** el cambio de paleta: usar 8 bits con paleta. Hay que comprobarlo pronto en Vita3K y en la Vita.
3. Rehacer la DLL de música sin que falle el bucle ni los fundidos.
4. Dibujo con giros y 3D sencillo (`d3d_*`), que el motor aún no tiene.
5. Leer pinturas, escenas y `suplex.ini` (290 KB) sin tirones.

## Controles propuestos (a confirmar jugando)
El juego solo permite asignar acciones a 4 botones extra; los de L2 y R2 no se ofrecen en esas listas, así que en la Vita no se pierde nada.
| Vita | Acción |
|---|---|
| Cruceta y stick izquierdo | Moverse |
| ✕ / □ | Saltar / Atacar |
| ○ / △ | Esquivar / Cargar motor |
| L / R | Deslizarse / Objeto |
| START / SELECT | Pausa / Burla |
| Táctil | Menús; nada táctil en combate |

Las combinaciones originales se mantienen y todo se podrá cambiar.

## Qué se podrá publicar
Un VPK con solo el motor, que lee la copia de Steam de cada persona y prepara los datos en la propia consola. Nunca datos, música, textos ni código del juego.
