# The Joylancer: Legendary Motor Knight PSVITA

**ULTRA IA VIBECODED!** · [Español](#español) · [English](#english)

## Español

Port de *The Joylancer: Legendary Motor Knight* a PS Vita. Es un motor compatible con GameMaker Studio 1 (no es un emulador) que lee los archivos de **tu copia**; parte del motor de SamuraiGunnVita.

**Versión 0.2.0, de prueba.** Añade la página para sacar tu VPK personal sin instalar herramientas de programación.

### 🤖 Proyecto 100 % "vibecoded"
El código, las herramientas, las pruebas y la documentación los ha escrito una IA (Claude Code, con Claude Opus 5.6 y Claude Sonnet 5.6). El usuario dirige y decide. Puede haber errores que nadie ha revisado a mano.

### ⚠️ Aviso legal
- **No apoya la piratería.** Hace falta tu propia copia legal del juego.
- Ni el repositorio ni el VPK publicado **incluyen el juego** ni código sacado de él.
- Proyecto de fans sin ánimo de lucro, sin relación con sus autores, Steam ni Sony. El juego, su nombre y sus personajes (también en las imágenes de la LiveArea) son de sus dueños.

### Versión de Steam necesaria
| Juego | App ID | Build | `data.win` |
|---|---|---|---|
| The Joylancer: Legendary Motor Knight | 315540 | 937390 | 35 723 798 bytes · SHA-256 `afb0d48ef43051fd3c50343a7b3d2d40ae0111bd35eff3e55ea6cd7f7ca68dc4` |

### Tres formas de tenerlo
| VPK | Cómo se consigue | Qué lleva | Se comparte |
|---|---|---|---|
| **Público** | Descargarlo de [Releases](../../releases) | Solo el motor | Sí |
| **Personal, con la página** (más rápido) | Sacarlo tú con `joylancer-pagina-0.2.0.zip` | El motor y las rutinas de tu copia traducidas a código nativo | **Nunca** |
| **Personal, a mano** | Sacarlo tú con `tools/vpk_personal.py` | El motor y las rutinas de tu copia traducidas a código nativo | **Nunca** |

### Rendimiento en una Vita real (PCH-1001, 444/222 MHz)
Medido con pulsaciones automáticas en 8 fases, en tramos de 10 segundos. Nadie lo ha jugado a mano de principio a fin y el sonido no se ha comprobado de oído.

| Fase | VPK público (peor tramo) | VPK personal (peor tramo) |
|---|---|---|
| area1_stage2b, area1_stage3, area2_stage4, area4_stage1, arean_stage1 | 59–60 | 58–60 |
| area2_stage2 | 52 | 59 |
| areaa_stage2 | 53 | 56 |
| area3_stage1 | **40** | 60 |

En imágenes por segundo. La mayor parte del tiempo ambos van a 60. Al empezar una fase puede haber un parón corto. Memoria del programa: 76 MB el público y 61 MB el personal (memoria total sin medir). El audio tarda más del objetivo de 1 ms por imagen.

### Instalar
1. Vita con HENkaku/Ensō y `libshacccg.suprx`.
2. Instala `joylancer.vpk`.
3. Copia `data.win`, `suplex.ini`, `music`, `movies` y `paintings` de tu carpeta de Steam a `ux0:data/joylancer/game/`.
4. Abre la aplicación. La primera vez prepara los datos (unos 3 minutos).

El port está pensado para 500/222 MHz; subir los relojes es decisión tuya y supone más calor y desgaste.

### Sacar tu VPK personal con la página (lo más fácil)
Hace falta Python 3, Chrome o Edge recientes y unos 3 GB de memoria libre.

1. Descarga `joylancer-pagina-0.2.0.zip` de [Releases](../../releases) y descomprímelo.
2. En esa carpeta ejecuta `python abrir.py`. La primera vez baja el compilador (unos 23 MB) de [xob0t/radical](https://github.com/xob0t/radical) y abre la página en tu navegador.
3. Elige el `data.win` de tu copia y espera (unos 15 minutos) sin cerrar la pestaña.
4. Guarda `joylancer.vpk`. Se instala igual que el público, con los mismos datos.

Todo se hace en tu PC: el juego no se sube a ningún sitio. Ese VPK es solo para ti.

En una Vita real, el VPK sacado con la página dio 54–60 imágenes por segundo de peor tramo en 7 de 8 fases; en `area2_stage2` bajó una de tres veces a 48,7.

El compilador y el empaquetado del navegador son de [xob0t/radical](https://github.com/xob0t/radical) (licencia MIT, en `tools/web/LICENCIA-radical.txt`).

### Sacar tu VPK personal a mano
Hace falta Python 3, Git, make, CMake, Ninja, un compilador de C++ para PC con zlib (en Windows, MSYS2 ucrt64) y [VitaSDK](https://vitasdk.org) con vitaShaRK, mathneon, taihen, SceShaccCgExt, libvorbis, libogg y zlib.

```
python tools/vpk_personal.py "C:/Program Files (x86)/Steam/steamapps/common/Joylancer"
```

Comprueba la versión del juego, descarga y compila la versión de [vitaGL](https://github.com/Rinnegatamante/vitaGL) que usa el port, traduce sus rutinas y deja `build/personal/joylancer.vpk`. Tarda cerca de una hora en el PC de pruebas. Se instala igual que el público, con los mismos datos.

Para usar tus propias imágenes en la burbuja y la LiveArea, ponlas en `motor/vita/sce_sys_personal/` con los mismos nombres que en `motor/vita/sce_sys/`.

### Controles
✕ saltar y aceptar · □ lanza · ○ esquivar y volver · △ cargar motor · L deslizar · R objeto y burla · START pausa. Las combinaciones del juego original también valen.

### Documentación
[Roadmap](docs/ROADMAP.md) · [Punto de guardado](docs/CHECKPOINT.md) · [Viabilidad](docs/VIABILIDAD.md) · [Pruebas](docs/TESTING.md)

## English

PS Vita port of *The Joylancer: Legendary Motor Knight*: a GameMaker Studio 1 compatible runner (not an emulator) that reads the files of **your own legal copy** (Steam App ID 315540, build 937390). **Version 0.2.0, test release.**

Written entirely by AI (Claude Code, Claude Opus 5.6 and Claude Sonnet 5.6). Unofficial non-profit fan project, not affiliated with the authors, Steam or Sony. It does not support piracy. Neither the repository nor the published VPK contains the game or code taken from it.

**Easiest personal build:** download `joylancer-pagina-0.2.0.zip` from [Releases](../../releases), run `python abrir.py` and pick your `data.win`; the VPK is built in your browser (about 15 minutes, nothing is uploaded). Compiler and packaging by [xob0t/radical](https://github.com/xob0t/radical) (MIT).

**Two kinds of build:** the public VPK ([Releases](../../releases)) contains only the engine. For more speed, `python tools/vpk_personal.py "<your Joylancer folder>"` translates the routines from your own copy into native code and builds a personal VPK, which must never be shared.

**Install:** install the VPK (needs `libshacccg.suprx`), copy `data.win`, `suplex.ini`, `music`, `movies` and `paintings` to `ux0:data/joylancer/game/`, and launch. The first run prepares the data (about 3 minutes).

The performance table above was measured on a real PS Vita at 444/222 MHz with automated input; it has not been played through by hand and sound has not been checked by ear.
