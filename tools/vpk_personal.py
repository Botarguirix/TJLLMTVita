#!/usr/bin/env python3
"""Saca TU VPK personal desde TU copia del juego: traduce las rutinas del juego a codigo nativo y compila.

    python tools/vpk_personal.py "C:/.../steamapps/common/Joylancer"

El VPK queda en build/personal/joylancer.vpk. Lleva codigo derivado del juego: es solo para ti, no lo compartas.
Hace falta: Python 3, Git, make, CMake, Ninja, un compilador de C++ para PC con zlib (en Windows, MSYS2 ucrt64) y VitaSDK
(variable VITASDK) con vitaShaRK, mathneon, taihen, SceShaccCgExt, libvorbis, libogg y zlib.
"""
import hashlib
import os
import shutil
import subprocess
import sys

SHA256 = "afb0d48ef43051fd3c50343a7b3d2d40ae0111bd35eff3e55ea6cd7f7ca68dc4"   # Steam 315540, build 937390
RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VITAGL_URL = "https://github.com/Rinnegatamante/vitaGL"   # LGPL-3.0
VITAGL_COMMIT = "ee07531"


def falla(texto):
    sys.exit("ERROR: " + texto)


def corre(*orden, **kw):
    print(">", " ".join(orden), flush=True)
    if subprocess.run(orden, **kw).returncode:
        falla("ha fallado el paso anterior (mira los mensajes de arriba)")


def vitagl(env):
    """La version de vitaGL que usa el port (la del SDK no vale), sin logo de arranque, en work/vitagl."""
    carpeta = os.path.join(RAIZ, "work", "vitagl")
    cabecera = os.path.join(carpeta, "include", "vitaGL.h")   # donde la busca motor/CMakeLists.txt
    if os.path.isfile(os.path.join(carpeta, "libvitaGL.a")) and os.path.isfile(cabecera):
        return
    if not os.path.isfile(os.path.join(carpeta, "Makefile")):
        if not shutil.which("git"):
            falla("no encuentro git en el PATH")
        print("Descargando vitaGL de", VITAGL_URL)
        corre("git", "clone", VITAGL_URL, carpeta)
        corre("git", "-C", carpeta, "checkout", "--quiet", VITAGL_COMMIT)
    entorno = dict(env)
    make = shutil.which("make")
    if os.name == "nt":   # make de MSYS2, con su sh
        make = make or "C:/msys64/usr/bin/make.exe"
        entorno["PATH"] = os.path.dirname(os.path.abspath(make)) + os.pathsep + entorno["PATH"]
        entorno["VITASDK"] = entorno["VITASDK"].replace("\\", "/")
        entorno.pop("TMP", None)
        entorno.pop("TEMP", None)
    if not make or not os.path.isfile(make):
        falla("no encuentro make (en Windows: pacman -S make en MSYS2)")
    corre(make, "NO_DEBUG=1", "NO_SPLASHSCREEN=1", "-j6", cwd=carpeta, env=entorno)
    os.makedirs(os.path.dirname(cabecera), exist_ok=True)
    shutil.copyfile(os.path.join(carpeta, "source", "vitaGL.h"), cabecera)


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    juego = sys.argv[1]
    datos = os.path.join(juego, "data.win")
    if not os.path.isfile(datos):
        falla("no encuentro data.win en " + juego)
    h = hashlib.sha256()
    with open(datos, "rb") as f:
        for trozo in iter(lambda: f.read(1 << 20), b""):
            h.update(trozo)
    if h.hexdigest() != SHA256:
        falla("esta version del juego no es la admitida (Steam build 937390).\n  SHA-256 de tu data.win: " + h.hexdigest())

    vitasdk = os.environ.get("VITASDK", "")
    cadena = os.path.join(vitasdk, "share", "vita.toolchain.cmake")
    if not os.path.isfile(cadena):
        falla("define la variable VITASDK con la carpeta de tu VitaSDK")
    for programa in ("cmake", "ninja"):
        if not shutil.which(programa):
            falla("no encuentro " + programa + " en el PATH")

    motor = os.path.join(RAIZ, "motor")
    base = os.path.join(RAIZ, "build", "personal")
    pc, vita = os.path.join(base, "pc"), os.path.join(base, "vita")
    vsdata, aot = os.path.join(base, "vsdata"), os.path.join(base, "aot_gen")
    for carpeta in (base, vsdata, os.path.join(vsdata, "snd"), aot):   # el convertidor no crea snd/
        os.makedirs(carpeta, exist_ok=True)

    exe = ".exe" if os.name == "nt" else ""
    corre("cmake", "-S", motor, "-B", pc, "-G", "Ninja", "-DVS_TOOLS_ONLY=ON", "-DVS_AOT=OFF")
    corre("cmake", "--build", pc, "--target", "vsconv", "vsaot")
    corre(os.path.join(pc, "vsconv" + exe), "vsd", datos, vsdata)
    corre(os.path.join(pc, "vsaot" + exe), os.path.join(vsdata, "game.vsd"), aot)

    privados = os.path.isfile(os.path.join(RAIZ, "privado", "atajos_joylancer.inc"))
    env = dict(os.environ, PATH=os.path.join(vitasdk, "bin") + os.pathsep + os.environ["PATH"])
    vitagl(env)
    corre("cmake", "-S", motor, "-B", vita, "-G", "Ninja", "-DCMAKE_TOOLCHAIN_FILE=" + cadena,
          "-DVS_AOT=ON", "-DVS_AOT_DIR=" + aot.replace("\\", "/"), "-DVS_ATAJOS=" + ("ON" if privados else "OFF"), env=env)
    corre("cmake", "--build", vita, env=env)

    vpk = os.path.join(base, "joylancer.vpk")
    shutil.copyfile(os.path.join(vita, "joylancer.vpk"), vpk)
    print("\nListo:", vpk)
    print("Lleva: el motor y las rutinas de tu copia traducidas a codigo nativo"
          + (", mas los atajos privados." if privados else " (sin atajos privados)."))
    print("Solo para ti: contiene codigo derivado del juego.")


if __name__ == "__main__":
    main()
