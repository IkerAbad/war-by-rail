#!/usr/bin/env python3
"""Paints the materials of the interface into data/ui: olive steel, paper, canvas and the plates
and keys cut from them. Everything comes from noise made here, so it is all ours."""
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy.ndimage import gaussian_filter
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data', 'ui'); os.makedirs(OUT, exist_ok=True)
R = np.random.default_rng(1936); N = 512
def noise(*sigma):                                          # wraps around, so the tile has no seams; about -1..1
    n = gaussian_filter(R.standard_normal((N, N)), sigma if len(sigma) > 1 else sigma[0], mode='wrap'); return n / (np.abs(n).max() + 1e-9)
def save(name, rgb): Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8)).save(f'{OUT}/{name}.png', optimize=True)
def scratches(n, longest):                                  # thin worn lines, mostly along the sheet
    im = Image.new('L', (N * 3, N * 3)); d = ImageDraw.Draw(im)
    for _ in range(n):
        x, y = R.uniform(0, N, 2); a = R.normal(0, .25); l = R.uniform(8, longest); v = int(R.uniform(50, 190))
        for i in range(3):
            for j in range(3): d.line([x + i * N, y + j * N, x + i * N + np.cos(a) * l, y + j * N + np.sin(a) * l], fill=v)
    return np.asarray(im.crop((N, N, 2 * N, 2 * N)), float) / 255

def steel(name, colour, wear):
    v = noise(60) * 7 + noise(14) * 4 + noise(.8, 7) * 5 + noise(.5) * 3
    rgb = np.array(colour, float) + v[..., None]
    chips = np.clip((noise(5) + noise(1.2) * .5 - .62) * 6, 0, 1) * wear; bare = np.array([104, 99, 78.])
    rgb = rgb * (1 - chips[..., None] * .55) + bare * chips[..., None] * .55
    save(name, rgb + scratches(int(70 * wear), 70)[..., None] * 26 * wear)
steel('steel', (58, 64, 45), 1); steel('steeldark', (35, 39, 29), .6)

v = noise(70) * 9 + noise(18) * 5 + noise(2) * 4 + noise(.6) * 5
fibres = gaussian_filter(scratches(500, 26), .5)
paper = np.array([217, 204, 168.]) + v[..., None] * [1, 1.05, 1.25] - fibres[..., None] * 9
spots = np.clip((noise(9) - .6) * 3, 0, 1); paper -= spots[..., None] * [12, 20, 30]
save('paper', paper)
weave = (np.sin(np.arange(N) * 2 * np.pi / 4)[:, None] + np.sin(np.arange(N) * 2 * np.pi / 4)[None, :]) * 2.2
save('canvas', np.array([150, 144, 108.]) + (weave + noise(50) * 9 + noise(10) * 5 + noise(.7) * 6)[..., None])

# --- plates and keys: borders that stretch around a see-through middle --------------------------
S = 4                                                       # painted four times bigger, then reduced
sheet = Image.new('RGBA', (256, 128))
def put(x, y, w, h, paint):
    im = Image.new('RGBA', (w * S, h * S)); paint(ImageDraw.Draw(im), w * S, h * S, im); sheet.paste(im.resize((w, h), Image.LANCZOS), (x, y))
def rivet(im, cx, cy, r):
    d = ImageDraw.Draw(im); d.ellipse([cx - r - 3, cy - r - 1, cx + r + 5, cy + r + 7], fill=(0, 0, 0, 120))
    for i in range(r, 0, -1): t = 1 - i / r; d.ellipse([cx - i - t * 4, cy - i - t * 4, cx + i - t * 4, cy + i - t * 4], fill=(int(70 + 90 * t), int(74 + 88 * t), int(54 + 72 * t), 255))
def edge(im, w, h, t, light, dark, inset=0):
    over = Image.new('RGBA', im.size); d = ImageDraw.Draw(over)
    for i in range(t):
        a = 1 - i / t; l, k = (*light[:3], int(light[3] * a)), (*dark[:3], int(dark[3] * a)); q = i + inset
        d.line([q, q, w - q, q], fill=l); d.line([q, q, q, h - q], fill=l); d.line([q, h - 1 - q, w - q, h - 1 - q], fill=k); d.line([w - 1 - q, q, w - 1 - q, h - q], fill=k)
    im.alpha_composite(over)
def plate(d, w, h, im):
    d.rectangle([0, 0, w - 1, h - 1], outline=(12, 14, 9, 255), width=S); edge(im, w, h, 3 * S, (190, 190, 150, 150), (0, 0, 0, 190), S)
    for x in (9, 64 - 10): 
        for y in (9, 64 - 10): rivet(im, x * S, y * S, 3 * S)
put(0, 0, 64, 64, plate)
def frame(d, w, h, im): d.rectangle([0, 0, w - 1, h - 1], outline=(12, 14, 9, 255), width=S); edge(im, w, h, 3 * S, (190, 190, 150, 130), (0, 0, 0, 170), S)
put(64, 0, 32, 32, frame)
def key(top, low, pressed):
    def paint(d, w, h, im):
        for y in range(h): t = y / h; d.line([0, y, w, y], fill=tuple(int(a + (b - a) * t) for a, b in zip(top, low)) + (255,))
        d.rectangle([0, 0, w - 1, h - 1], outline=(14, 15, 10, 255), width=S)
        edge(im, w, h, 2 * S, (0, 0, 0, 150) if pressed else (255, 250, 210, 110), (255, 250, 210, 40) if pressed else (0, 0, 0, 150), S)
    return paint
put(96, 0, 32, 32, key((88, 95, 66), (64, 70, 47), False)); put(128, 0, 32, 32, key((105, 113, 79), (78, 85, 57), False)); put(160, 0, 32, 32, key((44, 48, 33), (56, 62, 42), True))
put(96, 32, 32, 32, key((163, 56, 38), (122, 36, 24), False)); put(128, 32, 32, 32, key((185, 70, 48), (140, 45, 31), False))
put(160, 32, 32, 32, key((232, 222, 188), (211, 198, 158), False)); put(192, 32, 32, 32, key((243, 235, 206), (224, 212, 174), False))
def card(d, w, h, im): d.rectangle([0, 0, w - 1, h - 1], outline=(120, 106, 66, 255), width=S); edge(im, w, h, 3 * S, (255, 252, 228, 130), (90, 74, 36, 110), S)
put(192, 0, 32, 32, card)
def tape(d, w, h, im):                                     # black and ochre, for what is dangerous
    for x in range(-h, w + h, 16 * S): d.polygon([(x, h), (x + 8 * S, h), (x + 8 * S + h, 0), (x + h, 0)], fill=(178, 142, 52, 255))
im = Image.new('RGBA', (64 * S, 8 * S), (24, 25, 18, 255)); tape(ImageDraw.Draw(im), 64 * S, 8 * S, im); sheet.paste(im.resize((64, 8), Image.LANCZOS), (0, 64))
sheet.save(f'{OUT}/ui.png', optimize=True)
