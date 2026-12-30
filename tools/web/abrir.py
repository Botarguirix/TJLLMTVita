#!/usr/bin/env python3
"""Abre la pagina en tu navegador, servida solo para este PC. Ctrl+C para cerrarla.

La primera vez baja el compilador (unos 23 MB) de github.com/xob0t/radical y comprueba que es el esperado.
"""
import functools
import hashlib
import http.server
import os
import urllib.request
import webbrowser

AQUI = os.path.dirname(os.path.abspath(__file__))
SITIO = os.path.join(AQUI, "sitio")   # en el paquete publicado
if not os.path.isdir(SITIO):          # en el repositorio
    SITIO = os.path.join(os.path.dirname(os.path.dirname(AQUI)), "build", "web_site")

ORIGEN = os.environ.get("JOY_HERRAMIENTAS", "https://github.com/xob0t/radical/releases/download/aot-toolchain-v2/")
HERRAMIENTAS = {
    "llvm.wasm.gz": "d3fe605e4eb67992ccc4d98f7507bc45df706ec5c17d0762e855344771f269e9",
    "headers.tar.gz": "7ea33b5bb6034dc774ba010fd68b1ff231b237e645dd8b38399627ab8ce0f6fb",
    "vita-elf-create.wasm": "2f6eb72aa5a28287cdc754de7f3b32a9c256f405552dc43cdd5cadea5e3a2b47",
}


def huella(ruta):
    h = hashlib.sha256()
    with open(ruta, "rb") as f:
        for trozo in iter(lambda: f.read(1 << 20), b""):
            h.update(trozo)
    return h.hexdigest()


def bajar():
    carpeta = os.path.join(SITIO, "herramientas")
    os.makedirs(carpeta, exist_ok=True)
    for nombre, esperada in HERRAMIENTAS.items():
        ruta = os.path.join(carpeta, nombre)
        if os.path.isfile(ruta) and huella(ruta) == esperada:
            continue
        print("Bajando", nombre, "de", ORIGEN)
        urllib.request.urlretrieve(ORIGEN + nombre, ruta + ".parte")
        if huella(ruta + ".parte") != esperada:
            os.remove(ruta + ".parte")
            raise SystemExit("%s no es el archivo esperado; no se usa." % nombre)
        os.replace(ruta + ".parte", ruta)


class Manejador(http.server.SimpleHTTPRequestHandler):
    extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map, ".js": "text/javascript", ".wasm": "application/wasm",
                      ".gz": "application/octet-stream"}

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def log_message(self, *a):
        pass


if __name__ == "__main__":
    if not os.path.isfile(os.path.join(SITIO, "motor", "lista.json")):
        raise SystemExit("Falta preparar la pagina: python tools/web/preparar.py")
    bajar()
    servidor = http.server.ThreadingHTTPServer(("127.0.0.1", 8767), functools.partial(Manejador, directory=SITIO))
    print("Pagina en http://localhost:8767  (deja esta ventana abierta; Ctrl+C para cerrar)")
    webbrowser.open("http://localhost:8767")
    try:
        servidor.serve_forever()
    except KeyboardInterrupt:
        pass
