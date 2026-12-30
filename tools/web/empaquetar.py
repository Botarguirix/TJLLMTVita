#!/usr/bin/env python3
"""Hace el zip de la pagina para la release, a partir de build/web_site/ (antes: preparar.py).

Solo mete la lista cerrada de abajo; el compilador no va dentro (lo baja abrir.py). Se niega si ve algo del juego o del autor.
Uso: python tools/web/empaquetar.py VERSION [palabra a buscar...]
"""
import json
import os
import re
import sys
import zipfile

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(os.path.dirname(AQUI))
SITIO = os.path.join(RAIZ, "build", "web_site")
version, palabras = sys.argv[1], [p.encode() for p in sys.argv[2:]]

PAGINA = "index.html app.js worker.js wasi.js fself.js LICENCIA-radical.txt convertir.wasm vsaot.wasm herramientas/vita_lld.ld motor/lista.json".split()
with open(os.path.join(SITIO, "motor", "lista.json")) as f:
    lista = json.load(f)
archivos = PAGINA + ["motor/%s/%s" % (k, n) for k in ("src", "obj", "lib", "base") for n in lista[k]]

LEEME = """The Joylancer PS Vita %s - pagina para sacar tu VPK personal
1. Hace falta Python 3 y Chrome o Edge recientes, con unos 3 GB de memoria libre.
2. Ejecuta:  python abrir.py
   La primera vez baja el compilador (unos 23 MB) de github.com/xob0t/radical.
3. Elige el data.win de TU copia (Steam, build 937390). Tarda unos 15 minutos.
4. Guarda joylancer.vpk. Es solo para ti: no lo compartas.
""" % version

# rutas de usuario, IP privadas, correos personales y lo que se pida; y cabeceras de datos del juego
R = re.compile(rb"(?:[A-Z]:[\\/]+Users[\\/]+\w+|/mnt/c/Users/\w+|/c/Users/\w+|192\.168\.\d+\.\d+|[\w.]+@(?:gmail|hotmail|outlook)\.\w+"
               + b"".join(b"|" + re.escape(p) for p in palabras) + rb")", re.I)
AJENOS = {b"mattdesmond@gmail.com"}   # autor de la fuente Quantico, va en su licencia
destino = os.path.join(RAIZ, "build", "release_" + version, "joylancer-pagina-%s.zip" % version)
os.makedirs(os.path.dirname(destino), exist_ok=True)
mal, datos = [], {}
for a in archivos:
    with open(os.path.join(SITIO, a), "rb") as f:
        d = f.read()
    if d[:4] in (b"FORM", b"OggS"):
        mal.append("%s: parece un dato del juego" % a)
    mal += ["%s: %s" % (a, m.decode("latin1")) for m in {m.group() for m in R.finditer(d)} - AJENOS]
    datos["sitio/" + a] = d
for nombre, ruta in (("abrir.py", os.path.join(AQUI, "abrir.py")),):
    with open(ruta, "rb") as f:
        datos[nombre] = f.read()
datos["LEEME.txt"] = LEEME.encode()
if mal:
    raise SystemExit("No se empaqueta:\n" + "\n".join(mal))
with zipfile.ZipFile(destino, "w", zipfile.ZIP_DEFLATED) as z:
    for n, d in sorted(datos.items()):
        z.writestr("joylancer-pagina/" + n, d)
print(destino, len(datos), "archivos,", os.path.getsize(destino), "bytes")
