#!/usr/bin/env python3
"""Procedural sprites (original artwork) and package icon. Output: premultiplied RGBA."""
import sys, struct, os
import numpy as np
from PIL import Image
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
N = 512
y, x = np.mgrid[0:N, 0:N].astype(np.float32)
u, v = (x - N / 2) / (N / 2), (y - N / 2) / (N / 2)
r = np.sqrt(u * u + v * v); a = np.arctan2(v, u)
edge = np.clip((1.0 - r) * 6.0, 0, 1)          # fade to nothing before the quad border
def save(i, rgb, alpha):
    alpha = np.clip(alpha * edge, 0, 1)
    px = np.zeros((N, N, 4), np.float32)
    for k in range(3): px[..., k] = np.clip(rgb[k] * alpha, 0, 1)
    px[..., 3] = alpha
    data = (px * 255 + 0.5).astype(np.uint8)
    with open(f"{out}/sprite{i}.bin", "wb") as f:
        f.write(b"FSPR" + struct.pack("<II", N, N) + data.tobytes())
    return data
# 0: ember glow, deep orange
s0 = save(0, (1.0, 0.42 + 0.2 * (1 - r), 0.08), np.exp(-(r * 2.2) ** 2) * 0.9)
# 1: flame ring with petals, red-orange
ring = np.exp(-((r - 0.62 - 0.07 * np.sin(a * 7)) / 0.09) ** 2)
s1 = save(1, (1.0, 0.25 + 0.3 * ring, 0.05), ring * 0.85)
# 2: spiral arms, amber to pale
sp = 0.5 + 0.5 * np.sin(a * 3 + r * 9.0)
s2 = save(2, (1.0, 0.62, 0.18 + 0.4 * sp), (sp ** 3) * np.exp(-(r * 1.5) ** 2) * 0.8)
# 3: core placeholder (replaced by the Blender render when available): hot faceted disc
facets = 0.75 + 0.25 * np.sign(np.sin(a * 6 + 0.4)) * (r > 0.2)
core = np.clip((0.55 - r) * 14, 0, 1)
s3 = save(3, (1.0 * facets, 0.78 * facets, 0.45 * facets), core)
# Package icon 512x512: dark tile, ember, name
from PIL import ImageDraw, ImageFont
icon = np.zeros((N, N, 3), np.float32) + np.array([0.05, 0.035, 0.03], np.float32)
for s in (s0, s1, s2):
    icon += s[..., :3].astype(np.float32) / 255.0 * 0.8
img = Image.fromarray((np.clip(icon, 0, 1) * 255).astype(np.uint8))
d = ImageDraw.Draw(img)
font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf", 64)
label = sys.argv[2] if len(sys.argv) > 2 else ""
d.text((N / 2, 400), "FOURNAISE", font=font, fill=(255, 240, 225), anchor="mm", stroke_width=4, stroke_fill=(20, 10, 5))
if label:
    f2 = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf", 44)
    d.text((N / 2, 462), label, font=f2, fill=(255, 150, 40), anchor="mm", stroke_width=3, stroke_fill=(20, 10, 5))
img.save(f"{out}/icon0.png")
