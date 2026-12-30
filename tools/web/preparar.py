#!/usr/bin/env python3
"""Arma la carpeta de la pagina en build/web_site/ (lo hace quien publica la pagina, no quien la usa).

Necesita: VitaSDK; el motor ya compilado con VS_AOT=ON (build/personal/vita, lo deja tools/vpk_personal.py);
convertir.wasm y vsaot.wasm en build/web_site/ (WASI SDK); y en work/radical/dl/ los archivos de
github.com/xob0t/radical, version aot-toolchain-v2. No copia nada del juego ni de las rutinas traducidas.
"""
import json
import os
import shutil
import subprocess
import tarfile
import zipfile

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SITIO = os.path.join(RAIZ, "build", "web_site")
VITA = os.path.join(RAIZ, "build", "personal", "vita")
SDK = os.environ.get("VITASDK", "C:/vitasdk")
GCC = os.path.join(SDK, "lib", "gcc", "arm-vita-eabi")
GCC = os.path.join(GCC, sorted(os.listdir(GCC))[-1])
LIB = os.path.join(SDK, "arm-vita-eabi", "lib")
ENLAZAR = ("vitashark SceShaccCgExt mathneon taihen_stub SceShaccCg_stub vorbisfile vorbis ogg z SceKernelDmacMgr_stub "
           "SceCommonDialog_stub SceGxm_stub SceDisplay_stub SceSysmodule_stub SceAppMgr_stub SceCtrl_stub SceTouch_stub ScePvf_stub "
           "SceAudio_stub ScePower_stub SceRtc_stub SceNet_stub SceNetCtl_stub ScePspnetAdhoc_stub SceLibKernel_stub SceIofilemgr_stub").split()


def limpia(nombre):
    ruta = os.path.join(SITIO, nombre)
    if os.path.isdir(ruta):
        shutil.rmtree(ruta)
    os.makedirs(ruta)
    return ruta


def main():
    web = os.path.join(RAIZ, "tools", "web")
    for f in ("index.html", "app.js", "worker.js", "wasi.js", "fself.js", "LICENCIA-radical.txt"):
        shutil.copy(os.path.join(web, f), SITIO)

    h = limpia("herramientas")
    dl = os.path.join(RAIZ, "work", "radical", "dl")
    for f in ("llvm.wasm.gz", "headers.tar.gz", "vita-elf-create.wasm"):
        shutil.copy(os.path.join(dl, f), h)
    with tarfile.open(os.path.join(dl, "sdk-2d.tar.gz")) as t, open(os.path.join(h, "vita_lld.ld"), "wb") as s:
        s.write(t.extractfile("ld/vita_lld.ld").read())

    motor = limpia("motor")
    for sub in ("src", "obj", "lib", "base"):
        os.makedirs(os.path.join(motor, sub))
    src = os.path.join(RAIZ, "motor", "src")
    for f in os.listdir(src):
        if f.endswith(".h"):
            shutil.copy(os.path.join(src, f), os.path.join(motor, "src"))
    objetos = os.path.join(VITA, "CMakeFiles", "vsvita.dir", "src")
    for f in os.listdir(objetos):
        if f.endswith(".obj"):
            shutil.copy(os.path.join(objetos, f), os.path.join(motor, "obj"))
    for f in ("crti.o", "crtbegin.o", "crtend.o", "crtn.o", "libgcc.a"):
        shutil.copy(os.path.join(GCC, f), os.path.join(motor, "lib"))
    shutil.copy(os.path.join(LIB, "crt0.o"), os.path.join(motor, "lib"))
    for n in ENLAZAR + "pthread m c stdc++ SceSysmem_stub SceKernelThreadMgr_stub SceKernelModulemgr_stub SceProcessmgr_stub".split():
        shutil.copy(os.path.join(LIB, "lib%s.a" % n), os.path.join(motor, "lib"))
    shutil.copy(os.path.join(RAIZ, "work", "vitagl", "libvitaGL.a"), os.path.join(motor, "lib"))

    # fuera la informacion de depuracion: lleva las rutas del PC donde se compilo
    quita = os.path.join(SDK, "bin", "arm-vita-eabi-strip")
    for carpeta in ("obj", "lib"):
        for f in os.listdir(os.path.join(motor, carpeta)):
            subprocess.check_call([quita, "--strip-debug", os.path.join(motor, carpeta, f)])

    base = []   # todo lo del VPK menos el ejecutable: ficha, imagenes de la LiveArea y fuentes
    with zipfile.ZipFile(os.path.join(VITA, "joylancer.vpk")) as z:
        for n in z.namelist():
            if n != "eboot.bin" and not n.endswith("/"):
                z.extract(n, os.path.join(motor, "base"))
                base.append(n)

    lista = {k: sorted(os.listdir(os.path.join(motor, k))) for k in ("src", "obj", "lib")}
    lista.update(base=base, enlazar=ENLAZAR)
    with open(os.path.join(motor, "lista.json"), "w") as f:
        json.dump(lista, f)
    print("Pagina lista en", SITIO)


if __name__ == "__main__":
    main()
