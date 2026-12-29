# Icono y LiveArea a partir de imagenes propias: PNG de 8 bits con paleta completa (256), que es lo que acepta la Vita.
# Uso: python tools/make_livearea.py ICONO ARRANQUE FONDO BOTON
import os, sys
from PIL import Image

D = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'motor', 'vita', 'sce_sys')
SALIDAS = [('icon0.png', (128, 128), 0.5), ('pic0.png', (960, 544), 0.5),
           ('livearea/contents/bg.png', (840, 500), 1.0),   # 1.0: recorta por la izquierda, para no cortar la moto
           ('livearea/contents/startup.png', (280, 158), 0.5)]

if len(sys.argv) != 5:
    sys.exit('uso: make_livearea.py ICONO ARRANQUE FONDO BOTON')
for origen, (nombre, (w, h), lado) in zip(sys.argv[1:], SALIDAS):
    img = Image.open(origen)
    if img.mode == 'RGBA' and nombre.endswith('startup.png'):   # logo con transparencia: entero, arriba, sobre fondo oscuro
        logo = img.resize((264, round(264 * img.height / img.width)), Image.LANCZOS)
        img = Image.new('RGB', (w, h), (19, 14, 44))
        img.paste(logo, ((w - logo.width) // 2, 50), logo)
    img = img.convert('RGB')
    escala = max(w / img.width, h / img.height)
    img = img.resize((round(img.width * escala), round(img.height * escala)), Image.LANCZOS)
    x, y = round((img.width - w) * lado), (img.height - h) // 2
    q = img.crop((x, y, x + w, y + h)).quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
    pal = q.getpalette()[:768]
    q.putpalette(pal + [0] * (768 - len(pal)))
    q.save(os.path.join(D, nombre), optimize=True)
    print(nombre, q.size, q.mode)
