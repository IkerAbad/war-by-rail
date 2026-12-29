#!/usr/bin/env python3
"""Builds data/fonts/icons.ttf from the icon paths below (24 x 24 grid).
f: filled path, s: stroked line that adds ink, c: stroked line that cuts, h: circle that cuts."""
import math, sys
import pathops
from fontTools.svgLib.path import parse_path
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.pens.transformPen import TransformPen

circle = lambda x, y, r: f'M{x-r} {y}a{r} {r} 0 1 0 {2*r} 0a{r} {r} 0 1 0 {-2*r} 0z'
I = {
 # goods
 'a': [('f','M3 17l3-8 6-4 7 3 2 7-4 5H7z'),('c','M6 9l6 3 7-4'),('c','M12 12l-2 8')],
 'b': [('f','M9 3h6v6l5 9a2 2 0 0 1-2 3H6a2 2 0 0 1-2-3l5-9z'),('c','M7 15h10')],
 'c': [('s','M12 22V8'),('f','M12 9c-4 0-5-3-5-5 3 0 5 2 5 5z'),('f','M12 9c4 0 5-3 5-5-3 0-5 2-5 5z'),('f','M12 15c-4 0-6-2-6-5 4 0 6 2 6 5z'),('f','M12 15c4 0 6-2 6-5-4 0-6 2-6 5z')],
 'd': [('f','M5 9h14l3 9H2z'),('f','M5 9l2-3h10l2 3z'),('c','M5.500 9.200h13'),('c','M7 13.500h10')],
 'e': [('f','M8 21V10c0-4 2-7 4-8 2 1 4 4 4 8v11z'),('c','M8 17h8')],
 'f': [('f','M3 13c0-5 4-7 9-7s9 2 9 7v5H3z'),('c','M8 9l2 4'),('c','M13 8l2 4')],
 'g': [('f',circle(12,7,4)),('f','M4 21c0-6 3-8 8-8s8 2 8 8z')],
 'h': [('f','M2 17l3 3 5-4 12-10-2-3L9 13z'),('s','M11 14l1 4')],
 'i': [('f','M2 9h13v5H2z'),('f','M15 10.500h7v2h-7z'),('s','M7 14l-3 7'),('s','M9 14l4 7')],
 'j': [('f','M4 12L20 4l2 4L8 16z'),('f',circle(8,16,5)),('h',circle(8,16,1.7))],
 'k': [('f','M2 14h20l-3 6H5z'),('f','M7 9h8v5H7z'),('s','M15 10.500h7')],
 'l': [('f','M3 16l4-7 5 2 4-5 5 7-1 7H5z'),('c','M7 9.500l3 5'),('c','M12 11l5 4')],
 # buildings: A.. in the order of enum Building
 'A': [('f','M4 9c4-5 12-5 16 0-4-2-7-2-8-2s-4 0-8 2z'),('s','M12 6v16')],
 'B': 'b', 'C': 'c',
 'D': [('f','M12 2c1 5 6 6 6 12a6 6 0 0 1-12 0c0-3 2-4 3-7 1 2 2 2 3-5z')],
 'E': 'f', 'F': 'e',
 'G': [('f','M3 20V11l5 3v-3l5 3V6h3v5h5v9z')],
 'H': [('f','M5 22V3h2v2h12l-3 4 3 4H7v9z')],
 'I': [('f','M12 2l9 5-9 5-9-5z'),('f','M4 12l8 4 8-4v3l-8 5-8-5z')],
 'J': [('f','M3 9l9-6 9 6v12H3z'),('c','M8 21v-8h8v8'),('c','M8 17h8')],
 'K': [('f','M9 3h6v6h6v6h-6v6H9v-6H3V9h6z')],
 'L': [('f','M3 9h10V4l8 8-8 8v-5H3z')],
 'M': [('f','M12 2c3 4 6 6 6 10a6 5 0 0 1-12 0c0-2 1-3 2-5 1 2 2 2 2 2 1-2 1-4 2-7z'),('s','M4 21l16-3'),('s','M4 18l16 3')],
 'N': [('f','M3 8h11V4h7v13H3z'),('f','M5 3h4v5H5z'),('f',circle(7,18.5,3)),('f',circle(16,18.5,3)),('h',circle(7,18.5,1.1)),('h',circle(16,18.5,1.1)),('c','M16 7h3v4h-3z')],
 'O': [('s','M9 15L18 3'),('s','M13 17l8-9'),('f','M4 21l3-7h8l3 7z')],
 's': [('f','M12 21C4 15 2 11 2 8a5 5 0 0 1 10-1.500A5 5 0 0 1 22 8c0 3-2 7-10 13z')],
 't': [('f',circle(12,12,9.5)),('h',circle(12,12,6.6)),('f',circle(12,12,4.6))],
 'y': [('f','M4 4h13l3 4-3 1-1 1H4z'),('f','M8 10h4v12H8z')],
 # reports: explosion, crossed swords, truck, grave cross, aircraft
 '1': [('f','M12 1l2.500 6 5.500-3-2 6 5 2-5 2.500 3 5.500-6-2-2 5-2.500-5-6 3 2.500-6L1 12l6-2-3-6 6 3z')],
 '2': [('s','M4 4l13 13'),('s','M20 4L7 17'),('s','M14 19l5-5'),('s','M5 14l5 5'),('s','M17.500 17.500l3 3'),('s','M6.500 17.500l-3 3')],
 '3': [('f','M1 5h13v11H1z'),('f','M15 8h4l4 4v4h-8z'),('f',circle(6,17,3)),('f',circle(18,17,3)),('h',circle(6,17,1.1)),('h',circle(18,17,1.1))],
 '4': [('f','M10 2h4v5h5v4h-5v11h-4V11H5V7h5z')],
 '5': [('f','M12 1c1.500 0 2 2 2 4v3l9 5v3l-9-3v5l3 2v2l-5-1-5 1v-2l3-2v-5l-9 3v-3l9-5V5c0-2 .5-4 2-4z')],
 # tools
 'r': [('s','M8 3L5 21'),('s','M16 3l3 18'),('s','M7 8h10'),('s','M6 13h12'),('s','M5 18h14')],
 'w': [('f','M3 20h18v-3H3z'),('f','M7 15l10-11 3 3L10 17z')],
 'x': [('s','M6 6l12 12'),('s','M18 6L6 18')],
 'v': [('s','M5 13l5 5L19 7')],
 '+': [('s','M12 5v14'),('s','M5 12h14')], '-': [('s','M5 12h14')],
 'u': [('s','M5 9l7 7 7-7')],
 'z': [('s','M4 9V4h5'),('s','M15 4h5v5'),('s','M20 15v5h-5'),('s','M9 20H4v-5')],
 'm': [('f','M3 5l6-2v16l-6 2z'),('f','M10 3l5 2v16l-5-2z'),('f','M16 5l5-2v16l-5 2z')],
 'n': [('f',circle(5,6,3)),('f',circle(5,18,3)),('f',circle(19,12,3)),('s','M5 6L19 12L5 18')],
 'o': [('f','M12 2l8 3v6c0 6-3 9-8 11-5-2-8-5-8-11V5z')],
 'p': [('f','M8 3h8v2h-1v5l5 9c1 1 0 3-2 3H6c-2 0-3-2-2-3l5-9V5H8z')],
 'q': [('f','M4 3h7v17H4z'),('f','M13 3h7v17h-7z'),('c','M6.500 8h2'),('c','M15.500 8h2')],
}
E, S = 1000, 1000 / 24
def outline(spec):
    if isinstance(spec, str): return outline(I[spec])
    ink, cut = pathops.Path(), pathops.Path()
    for kind, d in spec:
        p = pathops.Path(); parse_path(d, p.getPen())
        if kind == 's': p.stroke(2.3, pathops.LineCap.ROUND_CAP, pathops.LineJoin.ROUND_JOIN, 4)
        if kind == 'c': p.stroke(1.5, pathops.LineCap.BUTT_CAP, pathops.LineJoin.ROUND_JOIN, 4)
        p.convertConicsToQuads()
        if kind in 'fs': ink = pathops.op(ink, p, pathops.PathOp.UNION)
        else: cut = pathops.op(cut, p, pathops.PathOp.UNION)
    return pathops.op(ink, cut, pathops.PathOp.DIFFERENCE)
glyphs = {'.notdef': TTGlyphPen(None).glyph(), 'space': TTGlyphPen(None).glyph()}; cmap = {32: 'space'}
for ch, spec in I.items():
    pen = TTGlyphPen(None)
    p = outline(spec); p.convertConicsToQuads()
    p.draw(TransformPen(Cu2QuPen(pen, 0.6, reverse_direction=False), (S, 0, 0, -S, 0, 880)))
    n = 'u%04X' % ord(ch); glyphs[n] = pen.glyph(); cmap[ord(ch)] = n
fb = FontBuilder(E, isTTF=True); order = list(glyphs)
fb.setupGlyphOrder(order); fb.setupCharacterMap(cmap); fb.setupGlyf(glyphs)
fb.setupHorizontalMetrics({g: (E, getattr(glyphs[g], 'xMin', 0) or 0) for g in order})
fb.setupHorizontalHeader(ascent=880, descent=-120); fb.setupNameTable({'familyName': 'Icons', 'styleName': 'Regular'}); fb.setupOS2(sTypoAscender=880, sTypoDescender=-120, usWinAscent=880, usWinDescent=120); fb.setupPost()
fb.save(sys.argv[1]); print(len(I), 'icons')
