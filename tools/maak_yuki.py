#!/usr/bin/env python3
"""Maakt 03_Lichtkrant/YukiPlaatjes.h uit de map met animaties van Yuki (de map 'Yukibot' uit de zip, niet in de repo).
Gebruik: python3 tools/maak_yuki.py pad/naar/Yukibot    (Pillow nodig)"""
import os
import sys
from PIL import Image

SRC = sys.argv[1]
ANIMS = ["idle", "running-right", "running-left", "waving", "jumping", "failed", "waiting", "running", "review", "look-directions"]
W, H = 60, 63  # alle beelden even groot verkleind, zodat Yuki niet verspringt
SNEDE = (0, 2, 192, 202)  # de lege rand van het origineel eraf, dan is ze zo groot als het scherm toelaat

files, begin = [], []
for a in ANIMS:
    d = os.path.join(SRC, "frames", a)
    begin.append((a, len(files)))
    files += [os.path.join(d, n) for n in sorted(os.listdir(d))]
ims = [Image.open(f).convert("RGBa").crop(SNEDE).resize((W, H), Image.BOX).convert("RGBA") for f in files]

px = [im.getpixel((x, y))[:3] for im in ims for y in range(H) for x in range(W) if im.getpixel((x, y))[3] >= 128]
strook = Image.new("RGB", (len(px), 1))
strook.putdata(px)
pal = strook.quantize(15, method=Image.MEDIANCUT, kmeans=4, dither=Image.Dither.NONE).getpalette()[:45]

cache = {}
def index(c):
    if c not in cache:
        cache[c] = 1 + min(range(15), key=lambda i: sum((c[k] - pal[3 * i + k]) ** 2 for k in range(3)))
    return cache[c]

data, info, kop = bytearray(), [], []
for im in ims:
    g = [[index(p[:3]) if p[3] >= 128 else 0 for p in (im.getpixel((x, y)) for x in range(W))] for y in range(H)]
    # losse vlokjes weg: een puntje dat afwijkt van drie buren met dezelfde, bijna gelijke kleur, krijgt die kleur
    oud = [r[:] for r in g]
    for y in range(1, H - 1):
        for x in range(1, W - 1):
            c = oud[y][x]
            buren = [oud[y - 1][x], oud[y + 1][x], oud[y][x - 1], oud[y][x + 1]]
            n = max(set(buren), key=buren.count)
            if c and n and n != c and buren.count(n) >= 3 and sum((pal[3 * (c - 1) + k] - pal[3 * (n - 1) + k]) ** 2 for k in range(3)) < 5000:
                g[y][x] = n
    ys = [y for y in range(H) if any(g[y])]
    xs = [x for x in range(W) if any(g[y][x] for y in range(H))]
    x0, x1, y0, y1 = xs[0], xs[-1] + 1, ys[0], ys[-1] + 1
    flat = [g[y][x] for y in range(y0, y1) for x in range(x0, x1)]
    info.append((len(data), x0, y0, x1 - x0, y1 - y0))
    # kruin (voor het feesthoedje en de brief): het dal tussen de twee oren
    top = {x: next(y for y in range(H) if g[y][x]) for x in xs}
    p1 = min(xs, key=lambda x: top[x])
    p2 = min((x for x in xs if abs(x - p1) >= 11), key=lambda x: top[x])
    dal = max(range(min(p1, p2) + 2, max(p1, p2) - 1), key=lambda x: (top.get(x, 0), -abs(x - (p1 + p2) / 2)))
    kop.append((dal, top[dal]))
    i = 0
    while i < len(flat):  # per byte: aantal-1 (hoog) en kleur (laag); 0 = doorzichtig
        n = 1
        while i + n < len(flat) and flat[i + n] == flat[i] and n < 16:
            n += 1
        data.append((n - 1) << 4 | flat[i])
        i += n

uit = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "03_Lichtkrant", "YukiPlaatjes.h")
with open(uit, "w") as f:
    f.write("// YukiPlaatjes.h - gemaakt met tools/maak_yuki.py, niet met de hand aanpassen.\n#pragma once\n#include <stdint.h>\n\n")
    f.write("#define YB_W %d\n#define YB_H %d\n" % (W, H))
    for a, b in begin:
        f.write("#define YB_%s %d\n" % (a.upper().replace("-", "_"), b))
    f.write("struct YukiBeeld { uint32_t start; uint8_t x, y, w, h; };\n")
    f.write("static const uint8_t YUKI_PAL[15][3] = {%s};\n" % ",".join("{%d,%d,%d}" % tuple(pal[3 * i:3 * i + 3]) for i in range(15)))
    f.write("static const YukiBeeld YUKI_BEELD[%d] = {\n" % len(info))
    f.write("".join("  {%d,%d,%d,%d,%d},\n" % i for i in info) + "};\n")
    f.write("static const uint8_t YUKI_KRUIN[%d][2] = {%s};\n" % (len(kop), ",".join("{%d,%d}" % k for k in kop)))
    f.write("static const uint8_t YUKI_DATA[%d] = {\n" % len(data))
    for i in range(0, len(data), 24):
        f.write("  " + ",".join("%d" % b for b in data[i:i + 24]) + ",\n")
    f.write("};\n")
print(len(files), "beelden,", len(data), "bytes")
