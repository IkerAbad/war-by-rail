#!/usr/bin/env python3
"""Paints the flags and emblems of docs/BADGES.md into data/ui/badges.png, in the order of enum Badge
(src/app/badges.hpp). Everything is drawn here from the words of that list; nothing is traced.
  tools/badges.py            the picture of the game
  tools/badges.py DIR        also the sheets to look at, in DIR
Each badge has two drawings: `small`, 16 x 10 pixels set one by one, and `big`, shapes on a field 100 high."""
import os, re, sys
from math import cos, hypot, pi, sin
from PIL import Image, ImageDraw, ImageFont
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
COLUMNS, STEP_X, STEP_Y, S = 7, 138, 64, 8                  # as in badges.hpp; painted S times bigger, then reduced
EDGE = '#14150f'
C = {'R': '#b5281f', 'r': '#861f2f', 'Y': '#ecbd2c', 'W': '#f4efdf', 'K': '#1a1a16', 'G': '#2c7740', 'g': '#1d5232',
     'B': '#254a94', 'b': '#74abd8', 'N': '#1b2d5c', 'O': '#e57e1e', 'P': '#5c2b70', 'M': '#6a4522', 'S': '#e2654e',
     'D': '#24261c', 'i': '#f0e8cd', 'd': '#a39a7c'}        # D, i and its shade d: a field and an emblem whose colour no source tells
ART = {}
def art(key, ratio, small):                                 # ratio: height to width
    def keep(f): ART[key] = (ratio, small, f); return f
    return keep

# --- small: letters of C, sixteen in a row, ten rows ---------------------------------------------
def rows(s): return [c * 16 for c in s]                     # lying stripes, one letter a row
def posts(s): return [s] * 10                               # upright stripes, one letter a column
def on(base, x, y, *lines):                                 # a dot lets the base through
    out = [list(r) for r in base]
    for j, l in enumerate(lines):
        for i, c in enumerate(l):
            if c != '.': out[y + j][x + i] = c
    return [''.join(r) for r in out]
def ink(c, *lines): return [l.replace('x', c) for l in lines]

# --- big: a field 100 high and p.w wide -----------------------------------------------------------
class Paint:
    def __init__(p, w_px, h_px):
        p.k = h_px * S / 100; p.w = w_px / h_px * 100; p.im = Image.new('RGB', (w_px * S, h_px * S)); p.d = ImageDraw.Draw(p.im)
    def poly(p, pts, c): p.d.polygon([(x * p.k, y * p.k) for x, y in pts], fill=C.get(c, c))
    def box(p, x0, y0, x1, y1, c): p.poly([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], c)
    def field(p, c): p.box(0, 0, p.w, 100, c)
    def disc(p, x, y, r, c, ry=None): ry = ry or r; p.d.ellipse([(x - r) * p.k, (y - ry) * p.k, (x + r) * p.k, (y + ry) * p.k], fill=C.get(c, c))
    def line(p, pts, w, c, round=False):
        for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
            l = hypot(x1 - x0, y1 - y0) or 1; nx, ny = (y0 - y1) / l * w / 2, (x1 - x0) / l * w / 2
            p.poly([(x0 + nx, y0 + ny), (x1 + nx, y1 + ny), (x1 - nx, y1 - ny), (x0 - nx, y0 - ny)], c)
        for x, y in pts if round else pts[1:-1]: p.disc(x, y, w / 2, c)
    def arc(p, x, y, r, a0, a1, w, c, ry=None, round=False): p.line(bow(x, y, r, a0, a1, ry), w, c, round)
    def star(p, x, y, r, c, n=5, inner=.382, turn=0):
        p.poly([(x + (r if i % 2 == 0 else r * inner) * sin(pi * i / n + turn), y - (r if i % 2 == 0 else r * inner) * cos(pi * i / n + turn)) for i in range(2 * n)], c)
    def lying(p, *bands):                                   # (colour, width), from the top
        y, t = 0, sum(w for _, w in bands)
        for c, w in bands: p.box(0, y / t * 100, p.w, (y + w) / t * 100, c); y += w
    def upright(p, *bands):                                 # from the staff
        x, t = 0, sum(w for _, w in bands)
        for c, w in bands: p.box(x / t * p.w, 0, (x + w) / t * p.w, 100, c); x += w
def bow(x, y, r, a0, a1, ry=None, n=40):                    # degrees, 0 to the right, clockwise on the screen
    return [(x + r * cos((a0 + (a1 - a0) * i / n) * pi / 180), y + (ry or r) * sin((a0 + (a1 - a0) * i / n) * pi / 180)) for i in range(n + 1)]
def turned(pts, x, y, angle, k=1):
    a = angle * pi / 180; return [(x + (u * cos(a) - v * sin(a)) * k, y + (u * sin(a) + v * cos(a)) * k) for u, v in pts]
def shield(x, y, w, h):                                     # from the middle of its top edge
    pts = [(x - w / 2, y), (x + w / 2, y), (x + w / 2, y + h * .5)]
    pts += [(x + w / 2 * cos(t * pi / 40), y + h * .5 + h * .5 * sin(t * pi / 40)) for t in range(1, 40)]
    return pts + [(x - w / 2, y + h * .5)]
def hammer_sickle(p, x, y, r, c):
    out, back = [], []
    for i in range(41):                                     # the blade, thin at the tip
        t = i / 40; a = (-112 + 235 * t) * pi / 180; w = .05 + .27 * sin(pi * min(1, t * 1.15) * .78)
        out.append((x + r * .95 * cos(a), y + r * .95 * sin(a))); back.append((x + r * (.95 - w) * cos(a), y + r * (.95 - w) * sin(a)))
    p.poly(out + back[::-1], c)
    p.line([(x - r * .42, y + r * .62), (x - r * .88, y + r * .98)], r * .25, c, True)
    p.line([(x - r * .38, y - r * .38), (x + r * .8, y + r * .84)], r * .2, c)
    p.poly(turned([(-.5, -.2), (.34, -.2), (.5, .0), (.5, .2), (-.5, .2)], x - r * .42, y - r * .42, -45, r), c)
def mural(p, x, y, w, c, gap):                              # a crown of towers, standing on y
    h = w * .42; p.box(x - w / 2, y - h * .6, x + w / 2, y, c)
    for i in range(5): q = x - w / 2 + w * (i + .5) / 5; p.box(q - w * .065, y - h, q + w * .065, y - h * .55, c)
    for i in range(4): q = x - w / 2 + w * (i + 1) / 5; p.box(q - w * .025, y - h * .38, q + w * .025, y - h * .12, gap)
def letter_c(p, x, y, r, w, c): p.arc(x, y, r * .8, -48, -312, w, c, r)
def letter_g(p, x, y, r, w, c): letter_c(p, x, y, r, w, c); p.line([(x + r * .1, y + r * .12), (x + r * .68, y + r * .12), (x + r * .68, y + r * .8)], w * .9, c)
def letter_s(p, x, y, r, w, c): p.line(bow(x, y - r * .5, r * .62, -25, -270, r * .5)[:-1] + bow(x, y + r * .5, r * .62, -90, 155, r * .5), w, c)
def rifle(p, x, y, angle, l, c, mirror=1):                  # muzzle away from the angle's start; stock at the far end
    f = lambda pts: turned([(u, v * mirror) for u, v in pts], x, y, angle, l)
    p.poly(f([(-.5, -.018), (.16, -.022), (.16, .03), (-.5, .018)]), c); p.poly(f([(-.3, -.03), (.2, -.03), (.2, .035), (-.3, .025)]), c)
    p.poly(f([(.14, -.03), (.27, -.01), (.5, .03), (.5, .15), (.24, .05), (.14, .04)]), c); p.poly(f([(.1, .03), (.2, .03), (.19, .075), (.12, .075)]), c)
def yoke_arrows(p, x, y, r, c, back):
    for a in (-34, -17, 0, 17, 34):
        d = lambda t, s=0: (x + sin(a * pi / 180) * t * r + cos(a * pi / 180) * s * r, y + r * .72 - cos(a * pi / 180) * t * r + sin(a * pi / 180) * s * r)
        p.line([d(-.28), d(1.45)], r * .075, c); p.poly([d(1.8), d(1.42, .13), d(1.42, -.13)], c)
        p.line([d(-.3, .07), d(-.12, 0), d(-.3, -.07)], r * .06, c)
    yoke = bow(x - r * .46, y + r * .34, r * .32, 200, 350, r * .3) + bow(x + r * .46, y + r * .34, r * .32, 190, 340, r * .3)
    p.line([(x - r * .98, y + r * .44)] + yoke + [(x + r * .98, y + r * .44)], r * .27, back); p.line([(x - r * .98, y + r * .44)] + yoke + [(x + r * .98, y + r * .44)], r * .15, c, True)

# --- Spain ----------------------------------------------------------------------------------------
def spanish_shield(p, x, y, w, h):                          # castle, lion, bars, chains and the pomegranate
    outline = shield(x, y, w, h); m = y + h * .48
    p.poly(shield(x, y - 1, w + 2.4, h + 2.2), 'K')
    under = Paint(1, 1); under.im = p.im.copy(); under.d = ImageDraw.Draw(under.im); under.k = p.k
    under.box(x - w, y - 2, x, m, 'R'); under.box(x, y - 2, x + w, m, 'W'); under.box(x - w, m, x, y + h + 2, 'Y'); under.box(x, m, x + w, y + h + 2, 'R')
    for i in range(4): under.box(x - w * (.45 - i * .115), m, x - w * (.39 - i * .115), y + h, 'R')
    a, t = x - w * .25, y + h * .24; under.box(a - w * .13, t - h * .03, a + w * .13, t + h * .14, 'Y')
    for q in (-.11, 0, .11): under.box(a + (q - .035) * w, t - h * (.15 if q == 0 else .1), a + (q + .035) * w, t, 'Y')
    a = x + w * .25; under.line([(a - w * .1, t + h * .14), (a - w * .05, t), (a + w * .06, t - h * .05), (a + w * .1, t + h * .14)], w * .07, 'r', True); under.disc(a + w * .07, t - h * .1, w * .06, 'r')
    a, t = x + w * .24, m + h * .18
    for q in range(4): under.line([(a - cos(q * pi / 4) * w * .17, t - sin(q * pi / 4) * h * .15), (a + cos(q * pi / 4) * w * .17, t + sin(q * pi / 4) * h * .15)], w * .035, 'Y')
    under.poly([(x - w * .1, y + h * 1.0), (x, y + h * .8), (x + w * .1, y + h * 1.0)], 'W'); under.disc(x, y + h * .9, w * .05, 'R')
    mask = Image.new('L', p.im.size); ImageDraw.Draw(mask).polygon([(u * p.k, v * p.k) for u, v in outline], fill=255); p.im.paste(under.im, mask=mask)
def pillars(p, x, y, gap, h):
    for s in (-1, 1):
        a = x + s * gap; p.box(a - 1.7, y, a + 1.7, y + h, 'W'); p.box(a - 2.8, y - 1.8, a + 2.8, y + .6, 'M'); p.box(a - 2.8, y + h - .6, a + 2.8, y + h + 1.8, 'M')
        p.line([(a - 3, y + h * .62), (a + 3, y + h * .4)], 2, 'R')
@art('SpainRepublic', 3 / 5, rows('RRRYYYYPPP'))
def _(p):
    p.lying(('R', 1), ('Y', 1), ('P', 1)); x = p.w / 2
    spanish_shield(p, x, 42, 17, 21); pillars(p, x, 44, 13.5, 17); mural(p, x, 41, 17, 'M', 'Y')
@art('SpainNational', 2 / 3, rows('RRYYYYYYRR'))
def _(p): p.lying(('R', 1), ('Y', 2), ('R', 1))
@art('SpainNationalEagle', 2 / 3, rows('RRYYYYYYRR'))
def _(p):
    p.lying(('R', 1), ('Y', 2), ('R', 1)); x = p.w / 2; p.disc(x, 27, 7, 'K'); p.disc(x, 27, 6.2, 'Y'); eagle(p, x, 50, 27, 1)
    spanish_shield(p, x, 43, 17, 22); pillars(p, x, 52, 21, 17); p.poly([(x - 8, 42), (x - 9, 37), (x - 4, 39.5), (x, 35.5), (x + 4, 39.5), (x + 9, 37), (x + 8, 42)], 'M')
def eagle(p, x, y, r, heads):                               # spread wings, legs and tail; no other sign on it
    for s in (-1, 1):
        f = lambda *q: [(x + s * u * r, y + v * r) for u, v in q]
        p.poly(f((0, -.3), (.25, -.42), (.5, -.72), (.72, -.78), (.9, -.5), (.95, 0), (.82, -.02), (.84, .32), (.7, .2), (.68, .5), (.54, .32), (.48, .62), (.36, .36), (0, .5)), 'K')
        p.line(f((.12, .4), (.3, .72)), r * .1, 'K'); p.line(f((.3, .72), (.46, .68)), r * .07, 'K'); p.line(f((.3, .72), (.36, .88)), r * .07, 'K')
        if heads == 2: p.line(f((.06, -.2), (.14, -.55), (.24, -.72)), r * .16, 'K', True); p.poly(f((.2, -.84), (.5, -.68), (.24, -.6)), 'K')
    p.poly([(x - .2 * r, y - .4 * r), (x + .2 * r, y - .4 * r), (x + .22 * r, y + .45 * r), (x + .3 * r, y + .98 * r), (x, y + 1.06 * r), (x - .3 * r, y + .98 * r), (x - .22 * r, y + .45 * r)], 'K')
    if heads == 1: p.line([(x, y - .3 * r), (x + .02 * r, y - .78 * r)], r * .2, 'K', True); p.poly([(x - .02 * r, y - .94 * r), (x - .32 * r, y - .76 * r), (x - .02 * r, y - .68 * r)], 'K')

# --- countries with people in Spain ---------------------------------------------------------------
@art('GermanyCross', 5 / 8, on(rows('WWWWWWWWWW'), 4, 1, *ink('K', *['...xx...'] * 3, *['xxxxxxxx'] * 2, *['...xx...'] * 3)))
def _(p):                                                   # four equal arms, white along their sides, open at their ends
    p.field('#b9b6a4'); x = p.w / 2
    for s in (1, 0):
        a, b, c = 11 + 6 * s, 40, 'W' if s else 'K'; p.box(x - a, 50 - b, x + a, 50 + b, c); p.box(x - b, 50 - a, x + b, 50 + a, c)
@art('GermanyTricolour', 3 / 5, rows('KKKRRRRYYY'))
def _(p): p.lying(('K', 1), ('R', 1), ('Y', 1))
def italy(p): p.upright(('G', 1), ('W', 1), ('R', 1))
@art('ItalyArms', 2 / 3, on(posts('GGGGWWWWWWWWRRRR'), 4, 1, 'BBBBBBBB', 'BRRWWRRB', 'BRRWWRRB', 'BWWWWWWB', 'BWWWWWWB', 'BRRWWRRB', '.BRWWRB.', '..BBBB..'))
def _(p):
    italy(p); x, w, h = p.w / 2, 32, 42; y = 50 - h / 2; p.poly(shield(x, y, w, h), 'B'); inner = shield(x, y + 3.4, w - 6.8, h - 7.6); p.poly(inner, 'R')
    top = Image.new('L', p.im.size); ImageDraw.Draw(top).polygon([(u * p.k, v * p.k) for u, v in inner], fill=255); q = Paint(1, 1); q.im = p.im.copy(); q.d = ImageDraw.Draw(q.im); q.k = p.k
    q.box(x - 3.2, 0, x + 3.2, 100, 'W'); q.box(x - w, y + 15.5, x + w, y + 21.9, 'W'); p.im.paste(q.im, mask=top)
@art('ItalyPlain', 2 / 3, posts('GGGGGWWWWWWRRRRR'))
def _(p): italy(p)
@art('SovietUnion', 1 / 2, on(rows('RRRRRRRRRR'), 1, 1, '..Y...', '.YYY..', '......', '..YY..', 'Y..YY.', '.Y..Y.', '.YYYY.', 'Y...YY'))
def _(p): p.field('R'); hammer_sickle(p, 34, 36, 12.5, 'Y'); p.star(34, 15, 7.6, 'Y'); p.star(34, 15, 4.6, 'R')
@art('Portugal', 2 / 3, on(posts('GGGGGGRRRRRRRRRR'), 3, 2, '.YYYY.', 'YYRRYY', 'YRWWRY', 'YRWWRY', 'YYRRYY', '.YYYY.'))
def _(p):
    p.upright(('g', 2), ('R', 3)); x, y = p.w * .4, 50; p.arc(x, y, 23, 0, 360, 4, 'Y'); p.arc(x, y, 23, 0, 360, 3, 'Y', 9); p.arc(x, y, 9, 0, 360, 3, 'Y', 23)
    p.line(bow(x, y, 23, 205, 385, 14), 3, 'Y'); p.line([(x - 17, y + 15), (x + 17, y - 15)], 4, 'Y'); p.box(x - 23, y - 1.5, x + 23, y + 1.5, 'Y')
    p.poly(shield(x, y - 15, 25, 31), 'W'); p.poly(shield(x, y - 13.8, 22.6, 28.4), 'R'); p.poly(shield(x, y - 9, 14, 19.5), 'W')
    for a, b in ((-9, -11.3), (0, -11.3), (9, -11.3), (-9, -2), (9, -2), (-7, 8), (7, 8)): p.box(x + a - 1.5, y + b - 1.5, x + a + 1.5, y + b + 1.5, 'Y')
    for a, b in ((0, -5.4), (-4.3, -.8), (0, -.8), (4.3, -.8), (0, 4)): p.box(x + a - 1.5, y + b - 1.7, x + a + 1.5, y + b + 1.7, 'B')
@art('France', 2 / 3, posts('BBBBBWWWWWWRRRRR'))
def _(p): p.upright(('B', 1), ('W', 1), ('R', 1))
@art('Mexico', 4 / 7, on(posts('GGGGGWWWWWWRRRRR'), 5, 2, '..MM..', '.MMMM.', 'M.MMMM', '..MMM.', '.G.M..', '..GGG.'))
def _(p):
    p.upright(('G', 1), ('W', 1), ('R', 1)); x, y = p.w / 2, 50; p.arc(x, y + 1, 20, 20, 160, 3, 'G')
    p.line([(x + 1, y + 18), (x + 1, y + 9)], 6, 'g', True); p.line([(x - 9, y + 11), (x - 2, y + 15)], 5, 'g', True); p.line([(x + 11, y + 10), (x + 3, y + 15)], 5, 'g', True)
    q = lambda *v: [(x + a, y + b) for a, b in v]
    p.poly(q((-4, -11), (1, -13), (5, -8), (14, -17), (19, -6), (17, 4), (12, 9), (4, 9), (-3, 5), (-6, -2)), 'M'); p.poly(q((6, -4), (14, -11), (15, 1), (8, 5)), '#8a6234')
    p.poly(q((4, 6), (15, 7), (17, 14), (7, 10)), 'M'); p.disc(x - 4, y - 11, 4.6, 'M'); p.poly(q((-8, -13), (-13, -9), (-7, -8)), 'Y'); p.line(q((-2, 5), (-6, 9)), 2, 'Y'); p.line(q((3, 7), (3, 11)), 2, 'Y')
    p.line(q((-12, -9), (-15, -4), (-10, 0), (-14, 5), (-9, 8)), 2, 'g', True)

# --- corps, on the field where their emblem was worn ------------------------------------------------
# No source tells the colour of some emblems: those are pale on a dark plate, and the crowns that changed on an unknown day are left out.
plate = rows('DDDDDDDDDD')
@art('Legion', 5 / 8, on(plate, 2, 0, 'dd...ii...dd', '.dd.iii..dd.', '..diiii.dd..', '...diii.d...', '....diid....', '....diid....', '...d.ii.d...', '..dd.ii.dd..', '.ddd.ii.ddd.', 'dd...ii...dd'))
def _(p):
    p.field('D'); x, y = p.w / 2, 50
    f = lambda pts: turned(pts, x, y, 45); p.poly(f([(-34, -2.2), (40, -2.2), (40, 2.2), (-34, 2.2)]), 'i')          # crossbow, from upper left to lower right
    p.poly(f([(6, -3.4), (40, -3.4), (43, 5), (20, 4.4)]), 'i'); bowed = f([(-26 - 10 * (1 - (i / 10) ** 2), i * 2.3) for i in range(-10, 11)]); p.line(bowed, 4.4, 'i', True); p.line([bowed[0], f([(-8, 0)])[0], bowed[-1]], 1.3, 'i')
    p.line([(x + 34, y - 34), (x, y)], 4, 'i'); p.poly(turned([(-46, -2), (10, -2.6), (26, -3.4), (44, -1), (46, 11), (26, 6), (10, 3), (-46, 2)], x, y, 135), 'i'); p.poly(turned([(8, -6.5), (15, -6.5), (13, -2), (9, -2)], x, y, 135), 'i')
    p.box(x - 4, 8, x + 4, 97, 'D'); p.box(x - 2, 10, x + 2, 96, 'i'); p.poly([(x, 1), (x + 4.6, 15), (x, 25), (x - 4.6, 15)], 'i')
    moon = bow(x - 7, 27, 12, 100, 260) + bow(x - 2, 27, 11.5, 242, 118); p.poly(moon, 'i'); p.box(x - 12, 24.5, x, 29.5, 'i'); p.poly([(x, 23), (x + 14, 24), (x + 11, 29), (x, 31)], 'i')
@art('Regulares', 5 / 8, on(plate, 2, 0, '.d........d.', 'i.d......d.i', 'ii.d....d.ii', 'ii..d..d..ii', 'ii...dd...ii', 'iii..dd..iii', '.iiid..diii.', '..iiiiiiii..', '...iiiiii...'))
def _(p):
    p.field('D'); x = p.w / 2
    rifle(p, x, 42, 48, 92, 'D'); rifle(p, x, 42, 132, 92, 'D')
    horns = bow(x, 46, 42, -28, 208) + bow(x, 34, 34.5, 190, -10); p.poly(horns, 'i')
    for a, m in ((48, 1), (132, -1)):
        for c, l in (('D', 4), ('i', 0)):
            if l: p.line(turned([(-42, 0), (42, 0)], x, 42, a), 9, c)
            else: rifle(p, x, 42, a, 88, c, m)
@art('Ifni', 5 / 8, on(plate, 0, 0, '.......RR.......', '.....RRRRRR.....', '...RRRRYYRRRR...', '.RRRRRRYYRRRRRR.', 'RRRRYYYYYYYYRRRR', 'RRRRRYYRRYYRRRRR', '.RRRRYYYYYYRRRR.', '...RRYYRRYYRR...', '.....RRRRRR.....', '.......RR.......'))
def _(p):
    p.field('D'); x = p.w / 2; p.poly([(x, 2), (x + 70, 50), (x, 98), (x - 70, 50)], 'R'); pts = [(x + 31 * sin(4 * pi * i / 5), 53 - 31 * cos(4 * pi * i / 5)) for i in range(6)]; p.line(pts, 4.6, 'Y', True)
@art('Requete', 5 / 8, on(rows('WWWWWWWWWW'), 0, 0, *ink('R', 'xxx..........xxx', '.xxx........xxx.', '...xxx....xxx...', '....xxx..xxx....', '......xxxx......', '......xxxx......', '....xxx..xxx....', '...xxx....xxx...', '.xxx........xxx.', 'xxx..........xxx')))
def _(p):                                                   # two lopped branches
    p.field('W'); x = p.w / 2
    for s in (-1, 1):
        a = (x - s * 66, 8); b = (x + s * 66, 92); p.line([a, b], 10, 'R'); dx, dy = b[0] - a[0], b[1] - a[1]; l = hypot(dx, dy); dx, dy = dx / l, dy / l
        for i, t in enumerate((.1, .27, .43, .57, .73, .9)):
            m = 1 if i % 2 else -1; q = (a[0] + dx * l * t, a[1] + dy * l * t); f = 1 if t < .5 else -1
            p.line([q, (q[0] - dy * m * 9.5 - dx * 5 * f, q[1] + dx * m * 9.5 - dy * 5 * f)], 6.6, 'R')
@art('Falange', 2 / 3, on(posts('RRRRKKKKKKKKRRRR'), 4, 1, *ink('S', 'x..xx..x', '.x.xx.x.', '.x.xx.x.', '..xxxx..', 'x..xx..x', 'xxxxxxxx', '...xx...', '..x..x..')))
def _(p): p.upright(('R', 1), ('K', 1), ('R', 1)); yoke_arrows(p, p.w / 2, 52, 22, 'S', 'K')
@art('CntFai', 2 / 3, ['R' * (15 - int(j * 1.6)) + 'K' * (1 + int(j * 1.6)) for j in range(10)])
def _(p): p.field('K'); p.poly([(0, 0), (p.w, 0), (0, 100)], 'R')
SICKLE = '....xxx...', '.xx...xxx.', 'xxxx...xx.', '.xxxx..xxx', '..x.xx..xx', '.....xx.xx', '......xxx.', '.xx..xxxx.', 'xx.xxxx.xx'
@art('Poum', 2 / 3, on(rows('RRRRRRRRRR'), 3, 1, *ink('W', *SICKLE)))
def _(p): p.field('R'); hammer_sickle(p, p.w / 2, 50, 30, 'W')
@art('Pce', 2 / 3, on(rows('RRRRRRRRRR'), 3, 1, *ink('Y', *SICKLE)))
def _(p): p.field('R'); hammer_sickle(p, p.w / 2, 50, 30, 'Y')
@art('Psoe', 2 / 3, on(rows('RRRRRRRRRR'), 2, 2, *ink('W', 'xxxxxxxxxxxx', '.xxxxxxxxx..', '...xxxxxx...', '....xxxx....', '...xxxxxx...', '..xxxxxxxx..')))
def _(p):                                                   # anvil, and on it the book, the inkpot and the pen
    p.field('R'); x = p.w / 2; q = lambda *v: [(x + a, b) for a, b in v]
    p.poly(q((-40, 50), (-22, 50), (-22, 47), (30, 47), (30, 58), (16, 64), (11, 72), (14, 79), (24, 84), (24, 91), (-24, 91), (-24, 84), (-14, 79), (-11, 72), (-16, 64), (-26, 60)), 'W')
    for s in (-1, 1): p.poly([(x - 3, 43), (x - 3 + s * 9, 39), (x - 3 + s * 20, 41), (x - 3 + s * 20, 17), (x - 3 + s * 9, 15), (x - 3, 19)], 'W')
    p.line([(x - 3, 19), (x - 3, 43)], 1.6, 'R')
    for s in (-1, 1):
        for y in (23, 29, 35): p.line([(x - 3 + s * 5, y), (x - 3 + s * 16, y - .5)], 1.5, 'R')
    p.poly(q((21, 44), (23, 36), (26, 34), (26, 31), (33, 31), (33, 34), (36, 36), (38, 44)), 'W'); p.line(q((29, 32), (40, 8)), 2.2, 'W'); p.poly(q((32, 25), (37, 8), (45, 3), (42, 14), (35, 25)), 'W')
@art('International', 5 / 8, on(rows('iiiiiiiiii'), 3, 0, *ink('R', '..........', '....xx....', '....xx....', '....xx....', '...xxxx...', '...xxxx...', '..xxxxxx..', '.xxx..xxx.', 'xx......xx', '..........')))
def _(p): p.field('i'); p.star(p.w / 2, 62, 54, 'R', 3, .24)
@art('Asalto', 5 / 8, on(rows('NNNNNNNNNN'), 1, 1, *ink('i', '.xxxx...xxxx..', 'xx..xx.xx..xx.', 'xx.....xx.....', 'xx......xxxx..', 'xx.........xx.', 'xx..xx.xx..xx.', '.xxxx...xxxx..')))
def _(p):
    p.field('N'); x = p.w / 2; letter_c(p, x - 8, 63, 27, 7, 'i'); letter_s(p, x + 9, 63, 30, 10.5, 'N'); letter_s(p, x + 9, 63, 30, 7, 'i'); p.line(bow(x - 8, 63, 21.6, -75, -48, 27), 7, 'i'); mural(p, x, 27, 50, 'i', 'N')
@art('GuardiaCivil', 5 / 8, on(plate, 1, 1, *ink('i', '.xxxxx..xxxx..', 'xx...x.xx..xx.', 'xx.....xx.....', 'xx.xxx.xx.....', 'xx..xx.xx.....', 'xx..xx.xx..xx.', '.xxxxx..xxxx..')))
def _(p):
    p.field('D'); x = p.w / 2
    for s in (-1, 1):                                       # the wreath
        p.arc(x, 48, 43 * s, 82, -62, 1.8, 'i', 43)
        for i in range(10):
            a = (78 - i * 14.5) * pi / 180; cx, cy = x + s * 43 * cos(a), 48 + 43 * sin(a)
            for m in (-1, 1): t = (-a + pi / 2 + m * .5); p.poly([(cx, cy), (cx + s * (sin(-a) * -8 + m * 4.5 * cos(a)), cy - 7 * cos(a) + m * 4.5 * sin(a)), (cx + s * sin(a) * 10, cy - 10 * cos(a))], 'i')
    letter_g(p, x - 8, 48, 25, 6.4, 'i'); letter_c(p, x + 9, 48, 25, 10, 'D'); letter_c(p, x + 9, 48, 25, 6.4, 'i'); p.line(bow(x - 8, 48, 20, -75, -50, 25), 6.4, 'i')
@art('Carabineros', 5 / 8, on(plate, 1, 0, '......dd......', 'ii..d....d..ii', '.ii..dddd..ii.', '..iiddddddii..', '.d..iiddii..d.', '.d..ddiidd..d.', '...ddiiiidd...', '..iiidddiii...', '.iii.d..d.iii.', 'iii........iii'))
def _(p):
    p.field('D'); x = p.w / 2
    for i in range(16): a = i * pi / 8; r = 47 if i % 2 == 0 else 40; p.poly([(x + 21 * cos(a - .13), 50 + 21 * sin(a - .13)), (x + r * cos(a), 50 + r * sin(a)), (x + 21 * cos(a + .13), 50 + 21 * sin(a + .13))], 'i')
    p.disc(x, 50, 23, 'i')
    for a, m in ((38, 1), (142, -1)): p.line(turned([(-52, 0), (30, 0)], x, 50, a), 9, 'D'); p.poly(turned([(10, -7 * m), (52, -4 * m), (52, 20 * m), (10, 9 * m)], x, 50, a), 'D'); rifle(p, x, 50, a, 100, 'i', m)
@art('Euzkadi', 14 / 25, on(rows('RRRRRRRRRR'), 0, 0, 'GGR....WW....RGG', 'RGGR...WW...RGGR', 'RRGGR..WW..RGGRR', 'RRRGGR.WW.RGGRRR', 'WWWWWWWWWWWWWWWW', 'WWWWWWWWWWWWWWWW', 'RRRGGR.WW.RGGRRR', 'RRGGR..WW..RGGRR', 'RGGR...WW...RGGR', 'GGR....WW....RGG'))
def _(p): p.field('R'); p.line([(-20, -20 / p.w * 100), (p.w + 20, 100 + 20 / p.w * 100)], 15.4, 'G'); p.line([(-20, 100 + 20 / p.w * 100), (p.w + 20, -20 / p.w * 100)], 15.4, 'G'); p.box(0, 42.3, p.w, 57.7, 'W'); p.box(p.w / 2 - 7.7, 0, p.w / 2 + 7.7, 100, 'W')
@art('Catalonia', 2 / 3, rows('YRYRYYRYRY'))
def _(p): p.lying(*[('R' if i % 2 else 'Y', 1) for i in range(9)])

# --- the other countries: trade, ships, volunteers, diplomacy ---------------------------------------
# Where the list has no proportions for a flag (Netherlands, Denmark, Australia, New Zealand) it takes those of the box, 5 to 8.
WEDGE = 1, 3, 5, 6, 8, 8, 6, 5, 3, 1
def wedge(base, c): return [c * n + r[n:] for n, r in zip(WEDGE, base)]
def triangle(p, x, c): p.poly([(0, 0), (x, 50), (0, 100)], c)
def cross(p, c, x, w, y, h): p.box(x, 0, x + w, 100, c); p.box(0, y, p.w, y + h, c)
def lines_star(p, x, y, r, w, c): p.line([(x + r * sin(4 * pi * i / 5), y - r * cos(4 * pi * i / 5)) for i in range(7)], w, c, True)
def union(p, x, y, w, h):                                   # the red saltire turns around the white one
    q = Paint(round(w / h * 60), 60); W = q.w; l = hypot(W, 100); q.field('N')
    for s in (-1, 1): a, b = (-W * .1, 50 - s * 60), (W * 1.1, 50 + s * 60); q.line([a, b], 20, 'W')
    for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
        o, e = (W / 2, 50), (W / 2 + sx * W * .6, 50 + sy * 60)
        m = ((e[1] - o[1]) / l / .6 * 3.4, (o[0] - e[0]) / l / .6 * 3.4)      # towards the arm that follows it, against the clock
        q.line([(o[0] + m[0], o[1] + m[1]), (e[0] + m[0], e[1] + m[1])], 6.7, 'R')
    q.box(W / 2 - 16.7, 0, W / 2 + 16.7, 100, 'W'); q.box(0, 33.3, W, 66.7, 'W'); q.box(W / 2 - 10, 0, W / 2 + 10, 100, 'R'); q.box(0, 40, W, 60, 'R')
    p.im.paste(q.im.resize((round(w * p.k), round(h * p.k)), Image.BOX), (round(x * p.k), round(y * p.k)))
UNION = 'WWNNNNWRRWNNNNWW', 'NWWNNNWRRWNNNWWN', 'NNNWWNWRRWNWWNNN', 'WWWWWWWRRWWWWWWW', 'R' * 16
CORNER = 'WNWRWNW', 'NWWRWWN', 'RRRRRRR', 'NWWRWWN', 'WNWRWNW'
@art('Morocco', 2 / 3, on(rows('RRRRRRRRRR'), 4, 1, *ink('g', '...xx...', '...xx...', 'xxxxxxxx', '.xxxxxx.', '..xxxx..', '.xxxxxx.', '.xx..xx.')))
def _(p): p.field('R'); lines_star(p, p.w / 2, 53, 27, 5, 'g')
@art('MoroccoSpanish', 2 / 3, on(rows('RRRRRRRRRR'), 0, 0, 'GGGGGGGG', 'GGGWWGGG', 'GGWWWWGG', 'GGGWWGGG', 'GGGGGGGG'))
def _(p): p.field('R'); p.box(0, 0, p.w / 2, 50, 'G'); lines_star(p, p.w / 4, 27, 18, 3, 'W')
@art('Ireland', 1 / 2, posts('GGGGGWWWWWWOOOOO'))
def _(p): p.upright(('G', 1), ('W', 1), ('O', 1))
@art('UnitedKingdom', 1 / 2, [*UNION, *UNION[::-1]])
def _(p): union(p, 0, 0, p.w, 100)
@art('UnitedStates', 10 / 19, on(rows('RWRWRWRWRW'), 0, 0, 'NWNWNWN', 'NNNNNNN', 'NWNWNWN', 'NNNNNNN', 'NWNWNWN'))
def _(p):                                                   # 48 stars: six rows of eight
    p.lying(*[('W' if i % 2 else 'R', 1) for i in range(13)]); w, h = p.w * .4, 700 / 13; p.box(0, 0, w, h, 'N')
    for i in range(8):
        for j in range(6): p.star(w * (i + .5) / 8 , h * (j + .5) / 6, 3.5, 'W')
@art('Canada', 1 / 2, on(on(rows('RRRRRRRRRR'), 0, 0, *CORNER), 10, 2, 'YYBB', 'YYBB', 'WWWW', 'WGGW', '.WW.'))
def _(p):                                                   # arms of 1921: England, Scotland, Ireland, France, and three green leaves
    p.field('R'); union(p, 0, 0, p.w / 2, 50); x, y, w, h = p.w * .75, 24, 38, 50; p.poly(shield(x, y - 1.6, w + 3.2, h + 3.4), 'W'); q = h * .3
    p.box(x - w / 2, y, x, y + q, 'r'); p.box(x, y, x + w / 2, y + q, 'Y'); p.box(x - w / 2, y + q, x, y + 2 * q, 'B'); p.box(x, y + q, x + w / 2, y + 2 * q, 'B')
    for i in range(3): p.box(x - w * .42, y + 2.4 + i * 4.4, x - w * .1, y + 4.4 + i * 4.4, 'Y')
    p.line([(x + 6, y + 12), (x + 9, y + 6), (x + 13, y + 3)], 3, 'R', True); p.line([(x + 9, y + 7), (x + 14, y + 12)], 2.4, 'R')
    p.poly([(x - 14, y + q + 3), (x - 5, y + q + 5), (x - 11, y + 2 * q - 2)], 'Y')
    for a, b in ((6, 4), (13, 4), (9.5, 10)): p.disc(x + a, y + q + b, 1.9, 'Y', 2.6)
    for a, b in ((-7, 6), (7, 6), (0, 12)): p.star(x + a, y + 2 * q + b, 5, 'G', 5, .5)
@art('Poland', 5 / 8, rows('WWWWWRRRRR'))
def _(p): p.lying(('W', 1), ('R', 1))
@art('Czechoslovakia', 2 / 3, wedge(rows('WWWWWRRRRR'), 'B'))
def _(p): p.lying(('W', 1), ('R', 1)); triangle(p, p.w / 2, 'B')
@art('Belgium', 13 / 15, posts('KKKKKYYYYYYRRRRR'))
def _(p): p.upright(('K', 1), ('Y', 1), ('R', 1))
@art('Netherlands', 5 / 8, rows('RRRWWWWNNN'))
def _(p): p.lying(('R', 1), ('W', 1), ('N', 1))
@art('Luxembourg', 3 / 5, rows('RRRWWWWbbb'))
def _(p): p.lying(('R', 1), ('W', 1), ('b', 1))
@art('Norway', 8 / 11, [r[:4] + 'WNNW' + r[8:] if r[0] == 'R' else 'WWWWWNNWWWWWWWWW' if r[0] == 'W' else r for r in rows('RRRWNNWRRR')])
def _(p): u = 100 / 16; p.field('R'); cross(p, 'W', 6 * u, 4 * u, 6 * u, 4 * u); cross(p, 'N', 7 * u, 2 * u, 7 * u, 2 * u)
@art('Denmark', 5 / 8, [r[:5] + 'WW' + r[7:] for r in rows('RRRRWWRRRR')])
def _(p): p.field('R'); cross(p, 'W', 43, 14, 43, 14)
@art('Sweden', 5 / 8, [r[:5] + 'YY' + r[7:] for r in rows('BBBBYYBBBB')])
def _(p): p.field('B'); cross(p, 'Y', 50, 20, 40, 20)
@art('Finland', 11 / 18, [r[:4] + 'BBB' + r[7:] for r in rows('WWWWBBBWWW')])
def _(p): u = 100 / 11; p.field('W'); cross(p, 'B', 5 * u, 3 * u, 4 * u, 3 * u)
@art('Switzerland', 1, [r[:10] for r in on(rows('RRRRRRRRRR'), 2, 2, '..WW..', '..WW..', 'WWWWWW', 'WWWWWW', '..WW..', '..WW..')])
def _(p): w = 62 / (1 + 2 * 7 / 6); p.field('R'); p.box(50 - w / 2, 19, 50 + w / 2, 81, 'W'); p.box(19, 50 - w / 2, 81, 50 + w / 2, 'W')
@art('Austria', 2 / 3, rows('RRRWWWWRRR'))
def _(p): p.lying(('R', 1), ('W', 1), ('R', 1))
@art('Hungary', 1 / 2, rows('RRRWWWWGGG'))
def _(p): p.lying(('R', 1), ('W', 1), ('G', 1))
@art('Yugoslavia', 2 / 3, rows('BBBWWWWRRR'))
def _(p): p.lying(('B', 1), ('W', 1), ('R', 1))
@art('Bulgaria', 3 / 5, rows('WWWGGGGRRR'))
def _(p): p.lying(('W', 1), ('G', 1), ('R', 1))
@art('Romania', 2 / 3, posts('BBBBBYYYYYYRRRRR'))
def _(p): p.upright(('B', 1), ('Y', 1), ('R', 1))
@art('Greece', 2 / 3, on(rows('BWBWBWBWBB'), 0, 0, 'BBBWBBB', 'BBBWBBB', 'WWWWWWW', 'BBBWBBB', 'BBBWBBB'))
def _(p): u = 100 / 9; p.lying(*[('W' if i % 2 else 'B', 1) for i in range(9)]); p.box(0, 0, 5 * u, 5 * u, 'B'); p.box(2 * u, 0, 3 * u, 5 * u, 'W'); p.box(0, 2 * u, 5 * u, 3 * u, 'W')
@art('Turkey', 2 / 3, on(rows('RRRRRRRRRR'), 4, 2, '.WWW...', 'WW...W.', 'W...WWW', 'W....W.', 'WW.....', '.WWW...'))
def _(p): p.field('R'); p.disc(50, 50, 25, 'W'); p.disc(56.2, 50, 20, 'R'); p.star(83, 50, 12.5, 'W', turn=-pi / 2)
@art('Albania', 5 / 7, on(rows('RRRRRRRRRR'), 3, 1, *ink('K', '..xx..xx..', 'x..xxxx..x', 'xx.xxxx.xx', 'xxxxxxxxxx', 'x.xxxxxx.x', '...xxxx...', '..x.xx.x..', '....xx....')))
def _(p): p.field('R'); eagle(p, p.w / 2, 50, 38, 2)
@art('Estonia', 7 / 11, rows('BBBKKKKWWW'))
def _(p): p.lying(('B', 1), ('K', 1), ('W', 1))
@art('Latvia', 1 / 2, rows('rrrrWWrrrr'))
def _(p): p.lying(('r', 2), ('W', 1), ('r', 2))
@art('Lithuania', 2 / 3, rows('YYYGGGGRRR'))
def _(p): p.lying(('Y', 1), ('G', 1), ('R', 1))
@art('Cuba', 1 / 2, on(wedge(rows('BBWWBBWWBB'), 'R'), 2, 4, 'WW', 'WW'))
def _(p): p.lying(*[('W' if i % 2 else 'B', 1) for i in range(5)]); triangle(p, 86.6, 'R'); p.star(29, 50, 16, 'W')
@art('Argentina', 1 / 2, rows('bbbWWWWbbb'))
def _(p): p.lying(('b', 1), ('W', 1), ('b', 1))
@art('China', 2 / 3, on(rows('RRRRRRRRRR'), 0, 0, 'BBBBBBBB', 'BBBWWBBB', 'BBWWWWBB', 'BBBWWBBB', 'BBBBBBBB'))
def _(p): p.field('R'); p.box(0, 0, p.w / 2, 50, 'B'); x = p.w / 4; p.star(x, 25, 19, 'W', 12, .58); p.disc(x, 25, 11.4, 'B'); p.disc(x, 25, 9.8, 'W')
@art('Philippines', 1 / 2, on(wedge(rows('BBBBBRRRRR'), 'W'), 2, 4, 'YY', 'YY'))
def _(p):
    p.lying(('B', 1), ('R', 1)); triangle(p, 86.6, 'W'); p.star(29, 50, 17, 'Y', 8, .45); p.disc(29, 50, 9, 'Y')
    for x, y, t in ((7, 14, .5), (7, 86, 2.6), (72, 50, -pi / 2)): p.star(x, y, 5, 'Y', turn=t)
@art('CostaRica', 3 / 5, rows('BBWRRRRWBB'))
def _(p): p.lying(('B', 1), ('W', 1), ('R', 2), ('W', 1), ('B', 1))
SOUTH = (.75, .17), (.625, .42), (.86, .37), (.75, .83)
@art('Australia', 5 / 8, on(on(rows('NNNNNNNNNN'), 0, 0, *CORNER), 2, 1, '..........W..', '.............', '.......W....W', '.............', '.............', '.W...........', 'WWW.......W..', '.W...........'))
def _(p):
    p.field('N'); union(p, 0, 0, p.w / 2, 50); p.star(p.w / 4, 75, 15, 'W', 7, .45); p.star(p.w * .805, 54, 4.5, 'W')
    for x, y in SOUTH: p.star(p.w * x, y * 100, 7.5, 'W', 7, .45)
@art('NewZealand', 5 / 8, on(on(rows('NNNNNNNNNN'), 0, 0, *CORNER), 9, 1, '..S...', '..S...', 'S....S', 'S....S', '......', '......', '..S...', '..S...'))
def _(p):
    p.field('N'); union(p, 0, 0, p.w / 2, 50)
    for x, y in SOUTH: p.star(p.w * x, y * 100, 9, 'W'); p.star(p.w * x, y * 100, 6, 'R')
@art('Panama', 2 / 3, ['W' * 8 + 'R' * 8] * 5 + ['B' * 8 + 'W' * 8] * 5)
def _(p): x = p.w / 2; p.field('W'); p.box(x, 0, p.w, 50, 'R'); p.box(0, 50, x, 100, 'B'); p.star(x / 2, 27, 13, 'B'); p.star(x * 1.5, 77, 13, 'R')
@art('Japan', 7 / 10, on(rows('WWWWWWWWWW'), 5, 2, *ink('R', '.xxxx.', 'xxxxxx', 'xxxxxx', 'xxxxxx', 'xxxxxx', '.xxxx.')))
def _(p): p.field('W'); p.disc(p.w / 2, 50, 30, 'R')
@art('Bolivia', 2 / 3, rows('RRRYYYYGGG'))
def _(p): p.lying(('R', 1), ('Y', 1), ('G', 1))
def wreath(p, x, y, r, w, c): p.arc(x, y, r, 115, 265, w, c); p.arc(x, y, r, 65, -85, w, c)
@art('Paraguay', 3 / 5, on(rows('RRRWWWWBBB'), 7, 4, 'gg', 'gg'))
def _(p): p.lying(('R', 1), ('W', 1), ('B', 1)); x = p.w / 2; p.disc(x, 50, 14, 'K'); p.disc(x, 50, 12.8, 'W'); wreath(p, x, 50, 9, 3, 'g'); p.star(x, 50, 5, 'Y')
@art('ElSalvador', 189 / 335, rows('BBBWWWWBBB'))
def _(p):
    p.lying(('B', 1), ('W', 1), ('B', 1)); x = p.w / 2; wreath(p, x, 50, 12.5, 3.4, 'g'); p.poly([(x, 39.5), (x + 9.5, 56), (x - 9.5, 56)], 'Y'); p.poly([(x, 43.5), (x + 6, 54), (x - 6, 54)], 'b'); p.poly([(x, 48), (x + 4, 54), (x - 4, 54)], 'g')
@art('Vatican', 1, ['YYYYYWWWWW'] * 10)
def _(p):                                                   # the keys, one of gold and one of silver, under the tiara
    p.upright(('Y', 1), ('W', 1)); x = 75
    for s, c in ((1, '#8b8878'), (-1, '#c8961c')):
        p.line([(x - s * 9, 70), (x + s * 11, 42)], 3, c); p.arc(x - s * 11, 73.5, 4, 0, 360, 2.4, c); p.line([(x + s * 9, 44), (x + s * 15, 48)], 4.4, c)
    p.poly([(x - 7, 40), (x - 8, 32), (x - 4, 24), (x, 21), (x + 4, 24), (x + 8, 32), (x + 7, 40)], '#b9b4a0')
    for y, w in ((38.5, 7.4), (33, 8), (27.6, 5.8)): p.box(x - w, y - 1.1, x + w, y + 1.1, '#c8961c')
    p.disc(x, 19.6, 1.8, '#c8961c')

# --- patrols and international bodies ---------------------------------------------------------------
@art('NonIntervention', 5 / 8, on(on(rows('WWWWWWWWWW'), 2, 3, *ink('K', '.xx.', 'xxxx', 'xxxx', '.xx.')), 10, 3, *ink('K', '.xx.', 'xxxx', 'xxxx', '.xx.')))
def _(p): p.field('W'); p.disc(p.w * .28, 50, 19, 'K'); p.disc(p.w * .72, 50, 19, 'K')
@art('League', 5 / 8, on(rows('WWWWWWWWWW'), 1, 1, *ink('N', '.xxx....x.x..x', 'x.......x.xx.x', 'x.......x.xx.x', '.xx...xxx.xxxx', '...x.x..x.x.xx', '...x.x..x.x.xx', 'x..x.x..x.x..x', '.xx...xxx.x..x')))
def _(p):                                                   # it never had a flag: its initials in French, as on the cars of its officers
    p.field('W'); x = p.w / 2; letter_s(p, x - 47, 50, 26, 8, 'N'); p.arc(x - 7, 60, 12, 0, 360, 7.5, 'N', 14.5); p.line([(x + 7, 20), (x + 7, 78)], 8, 'N')
    p.line([(x + 28, 79), (x + 28, 21)], 8, 'N'); p.line([(x + 56, 79), (x + 56, 21)], 8, 'N'); p.poly([(x + 24, 21), (x + 33, 21), (x + 60, 79), (x + 51, 79)], 'N')
@art('RedCross', 5 / 8, on(rows('WWWWWWWWWW'), 4, 1, *ink('R', '..xxxx..', '..xxxx..', 'xxxxxxxx', 'xxxxxxxx', 'xxxxxxxx', 'xxxxxxxx', '..xxxx..', '..xxxx..')))
def _(p): p.field('W'); x = p.w / 2; p.box(x - 11.5, 15, x + 11.5, 85, 'R'); p.box(x - 35, 38.5, x + 35, 61.5, 'R')

# --- the picture of the game, and the sheets to look at ---------------------------------------------
def order(): return re.findall(r'\bk([A-Z]\w+)', re.search(r'enum class Badge[^{]*{(.*?)}', open(f'{ROOT}/src/app/badges.hpp').read(), re.S)[1])[1:-1]
def small(key):
    ratio, grid, _ = ART[key]; assert len(grid) == 10 and len({len(r) for r in grid}) == 1 and len(grid[0]) in (10, 16), key
    im = Image.new('RGB', (len(grid[0]) + 2, 12), EDGE)
    for y, r in enumerate(grid):
        for x, c in enumerate(r): im.putpixel((x + 1, y + 1), tuple(bytes.fromhex(C[c][1:])))
    return im
def big(key, w, h, true):                                   # true: with the proportions of the flag; if not, as wide as the box
    ratio, _, paint = ART[key]; fw, fh = (w, h) if not true and ratio < 1 else (h, h) if ratio >= 1 else (w, round(w * ratio)) if w * ratio <= h else (round(h / ratio), h)
    p = Paint(fw, fh); paint(p); im = Image.new('RGB', (fw + 2, fh + 2), EDGE); im.paste(p.im.resize((fw, fh), Image.BOX), (1, 1)); return im
def pictures(key): return small(key), big(key, 32, 20, False), big(key, 96, 60, True)
def main():
    keys = order(); missing = [k for k in keys if k not in ART]; assert not missing, missing
    sheet = Image.new('RGBA', (COLUMNS * STEP_X, -(-len(keys) // COLUMNS) * STEP_Y))
    for i, k in enumerate(keys):
        x, y = i % COLUMNS * STEP_X + 1, i // COLUMNS * STEP_Y + 1; s, m, l = pictures(k)
        for im, cx, cy, w, h in ((l, 0, 0, 98, 62), (m, 100, 0, 34, 22), (s, 100, 24, 18, 12)): sheet.paste(im, (x + cx + (w - im.width) // 2, y + cy + (h - im.height) // 2))
    sheet.save(f'{ROOT}/data/ui/badges.png', optimize=True); print(len(keys), 'badges', sheet.size, os.path.getsize(f'{ROOT}/data/ui/badges.png'), 'bytes')
    if len(sys.argv) > 1: show(keys, sys.argv[1])
def show(keys, out):
    os.makedirs(out, exist_ok=True); names = {k: re.sub(r'(?<!^)(?=[A-Z])', ' ', k) for k in keys}
    def font(f, s): return ImageFont.truetype(f'{ROOT}/data/fonts/{f}', s)
    fonts = os.listdir(f'{ROOT}/data/fonts'); text = next(f for f in fonts if 'Barlow' in f and 'Semi' in f and f.endswith('ttf')); title = next(f for f in fonts if 'Saira' in f and f.endswith('ttf'))
    W, H, cols = 300, 176, 6; rows_ = -(-len(keys) // cols); im = Image.new('RGB', (W * cols + 40, H * rows_ + 130), '#d9cca8'); d = ImageDraw.Draw(im)
    d.rectangle([0, 0, im.width, 64], fill='#24271c'); d.text((20, 14), 'CORNER BADGES', font=font(title, 32), fill='#f0e8cd')
    d.text((20, 76), 'Each on the two side colours. Left to right: 96 x 60 in its true proportions, 32 x 20, and 16 x 10 as it will sit on a card. Below: the 16 x 10 drawing, four times bigger.', font=font(text, 17), fill='#22241a')
    for i, k in enumerate(keys):
        x, y = 20 + i % cols * W, 112 + i // cols * H; s, m, l = pictures(k)
        for j, c in enumerate(('#c08a2b', '#3f5148')):
            X = x + j * 142; d.rectangle([X, y, X + 138, y + 144], fill=c)
            im.paste(l, (X + 5 + (98 - l.width) // 2, y + 5 + (62 - l.height) // 2)); im.paste(m, (X + 104, y + 5)) ; im.paste(s, (X + 112, y + 40)); b = s.resize((s.width * 4, s.height * 4), 0); im.paste(b, (X + 33 + (72 - b.width) // 2, y + 82))
        d.text((x, y + 147), names[k], font=font(text, 17), fill='#22241a')
    im.save(f'{out}/badges.png', optimize=True)
if __name__ == '__main__': main()
