"""Genera las imagenes de la interfaz a partir de la imagen de referencia.
Uso: python preparar_assets.py docs/referencia.png assets/
Solo se borran las partes que el plugin dibuja en vivo (punteros, textos variables)."""
import sys
import numpy as np
from PIL import Image, ImageFilter

src = Image.open(sys.argv[1]).convert("RGB")
out = sys.argv[2]
OX, OY, W, H = 27, 55, 1481, 909
a = np.array(src).astype(np.float32)

def erase_rows(x0, y0, x1, y1):
    """Rellena cada fila interpolando entre los pixeles de sus bordes."""
    left = np.median(a[y0:y1, x0-4:x0], axis=1)
    right = np.median(a[y0:y1, x1:x1+4], axis=1)
    t = np.linspace(0, 1, x1 - x0)[None, :, None]
    a[y0:y1, x0:x1] = left[:, None, :] * (1 - t) + right[:, None, :] * t

# textos de las 5 cajas de valor
for x0, x1 in [(195, 330), (452, 582), (708, 832), (956, 1084), (1210, 1336)]:
    erase_rows(x0, 573, x1, 607)
# nombre del preset
erase_rows(668, 243, 1030, 286)
# interior de la lista de presets
a[710:918, 1025:1415] = a[905, 1330]

# punteros: se sustituyen con la misma tapa girada (conserva la textura)
base = Image.fromarray(a.astype(np.uint8))
for cx, cy, ang in [(262,471,0),(517,471,0),(770,470,0),(1023,471,135),(1274,470,0)]:
    r = 62
    crop = base.crop((cx-r, cy-r, cx+r+1, cy+r+1))
    donor = crop.rotate(-100 if ang == 0 else 110, resample=Image.BICUBIC, center=(r, r))
    yy, xx = np.mgrid[-r:r+1, -r:r+1]
    th = np.radians(ang)
    ux, uy = np.sin(th), -np.cos(th)
    along = xx*ux + yy*uy
    perp = np.abs(xx*uy - yy*ux)
    mask = ((along > -4) & (along < 60) & (perp < 15)).astype(np.uint8) * 255
    mask = Image.fromarray(mask).filter(ImageFilter.GaussianBlur(1.5))
    crop.paste(donor, (0, 0), mask)
    # centro de la tapa: color plano tomado del anillo que lo rodea
    c = np.array(crop)
    d = np.hypot(xx, yy)
    fill = np.median(c[(d > 16) & (d < 24)], axis=0)
    w = np.clip((17 - d) / 5, 0, 1)[..., None]
    crop = Image.fromarray((c*(1-w) + fill*w).astype(np.uint8))
    base.paste(crop, (cx-r, cy-r))

base.crop((OX, OY, OX+W, OY+H)).save(out + "panel.png", optimize=True)

# boton STUTTER encendido (original) y apagado (colores invertidos)
on = src.crop((638, 694, 909, 894))
on.save(out + "boton_on.png")
b = np.array(on).astype(np.float32)
lum = np.clip((b @ np.array([0.299, 0.587, 0.114]) - 25) / 165, 0, 1)[..., None]
off = lum * np.array([30, 29, 24]) + (1 - lum) * np.array([214, 180, 20])
h, w = off.shape[:2]
al = np.zeros((h, w), np.uint8); al[7:h-7, 7:w-7] = 255
al = Image.fromarray(al).filter(ImageFilter.GaussianBlur(1.2))
img = Image.fromarray(off.astype(np.uint8)).convert("RGBA"); img.putalpha(al)
img.save(out + "boton_off.png")

# resplandor de las ondas laterales (se enciende con el nivel de audio)
for name, box in [("onda_izq.png", (34, 305, 168, 625)), ("onda_der.png", (1368, 305, 1502, 625))]:
    c = np.array(src.crop(box)).astype(np.float32)
    m = np.clip((c[..., 0] - 90) / 140, 0, 1) * np.clip((c[..., 0] - c[..., 2] - 40) / 120, 0, 1)
    gl = np.array(Image.fromarray((m*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(5))).astype(np.float32)
    alpha = np.clip(gl * 1.5 + m * 90, 0, 255)
    rgba = np.dstack([np.full_like(m, 255), np.full_like(m, 232), np.full_like(m, 60), alpha])
    Image.fromarray(rgba.astype(np.uint8), "RGBA").save(out + name)
