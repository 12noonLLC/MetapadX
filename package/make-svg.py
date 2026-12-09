#!/usr/bin/env python3
# Metapad X - Copyright (C) 2026 12noon LLC - GPLv3 or later (see LICENSE.txt)
#
# Writes the app icon, metapad.svg. The shapes are worked out here (the cover's rounded
# corners, the m centred on the cover, the rings ending in their holes), so change this
# script, not the SVG, then run it and make-assets.py and commit the results:
#
#   python3 package/make-svg.py && python3 package/make-assets.py

import math
import os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'metapad.svg')

# Cover: a slanted card, wider at the bottom. Corners as points; bottom corners rounded.
TL = (62.0, 15.0)
TR = (235.0, 15.0)
R_TOP = 10.0
right_dir = (-30.0, 180.0)        # down the right edge
left_dir = (-49.0, 184.0)         # down the left edge
BOTTOM = 215.0
R_BOTTOM = 22.0
K = 0.5523                        # cubic handle for a quarter circle


def unit(v):
    n = math.hypot(*v)
    return (v[0] / n, v[1] / n)


def add(p, v, s=1.0):
    return (p[0] + v[0] * s, p[1] + v[1] * s)


def lerp(a, b, t):
    return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)


def fmt(p):
    return f'{p[0]:.2f} {p[1]:.2f}'


TRe = (233.0, 25.0)               # where the right edge leaves the top-right corner
BR = (TRe[0] + right_dir[0] * (BOTTOM - TRe[1]) / right_dir[1], BOTTOM)
BL = (TL[0] + left_dir[0] * (BOTTOM - TL[1]) / left_dir[1], BOTTOM)

ur, ul = unit(right_dir), unit(left_dir)
br_s = add(BR, ur, -R_BOTTOM)     # on the right edge, before the corner
br_e = (BR[0] - R_BOTTOM, BOTTOM)  # on the bottom edge, after it
bl_s = (BL[0] + R_BOTTOM, BOTTOM)
bl_e = add(BL, ul, -R_BOTTOM)     # on the left edge, above the corner


def corner(s, p, e):
    return f'C{fmt(lerp(s, p, K))} {fmt(lerp(e, p, K))} {fmt(e)}'


cover = (f'M{fmt(TL)} H{TR[0] - R_TOP:.2f} Q{fmt(TR)} {fmt(TRe)} '
         f'L{fmt(br_s)} {corner(br_s, BR, br_e)} '
         f'L{fmt(bl_s)} {corner(bl_s, BL, bl_e)} Z')


def cover_x(y):
    """The cover's left and right edges at height y."""
    xl = TL[0] + left_dir[0] * (y - TL[1]) / left_dir[1]
    xr = TRe[0] + right_dir[0] * (y - TRe[1]) / right_dir[1]
    return xl, xr


# The m: a bold lowercase m, 148 x 75 units upright, slanted and narrowed.
M_PATH = ('M0 75 V2 H26 V13 C34 3 46 -2 58 -2 C71 -2 80 5 84 15 C92 4 104 -2 118 -2 '
          'C138 -2 148 11 148 32 V75 H120 V37 C120 25 115 20 107 20 C96 20 89 28 87 39 V75 H60 '
          'V37 C60 25 55 20 47 20 C36 20 29 28 27 39 V75 H0 Z')
M_W, M_H, M_SX, M_SKEW, M_TOP = 148.0, 75.0, 0.76, 16.0, 64.0
# Centred between the cover's edges at the m's mid-height.
mid_y = M_TOP + M_H / 2
xl, xr = cover_x(mid_y)
m_mid = (M_W * M_SX) / 2 - (M_H / 2) * math.tan(math.radians(M_SKEW))
m_x = (xl + xr) / 2 - m_mid

# Rings: open coils, each wire going into a hole in the cover at its lower right.
RING_CX, RING_CY, RING_R, RING_STEP = 72.0, 20.5, 10.5, 28.4


def ring_point(deg):
    a = math.radians(deg)
    return (RING_CX + RING_R * math.cos(a), RING_CY + RING_R * math.sin(a))


ring_start, ring_end = ring_point(-35), ring_point(70)
ring_arc = f'M{fmt(ring_start)} A{RING_R} {RING_R} 0 1 0 {fmt(ring_end)}'
hole = (ring_end[0] + 0.6, ring_end[1] + 0.4)   # the wire's end disappears into it

lines = ''.join(f'<line x1="64" x2="238" y1="{27 + 15.5 * k:.2f}" y2="{27 + 15.5 * k:.2f}"/>' for k in range(14))

svg = f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 256 256" width="256" height="256">
  <!-- Metapad X icon. Copyright (C) 2026 12noon LLC. GPLv3 or later. -->
  <defs>
    <linearGradient id="paper" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0" stop-color="#FBFAFE"/>
      <stop offset="1" stop-color="#E9E4F6"/>
    </linearGradient>
    <linearGradient id="cover" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0" stop-color="#B27BFB"/>
      <stop offset="0.5" stop-color="#9161F6"/>
      <stop offset="1" stop-color="#6E55F2"/>
    </linearGradient>
    <linearGradient id="coverLow" x1="0" y1="0" x2="1" y2="0">
      <stop offset="0" stop-color="#7C34F8"/>
      <stop offset="0.45" stop-color="#5A2CF2"/>
      <stop offset="1" stop-color="#4A30EA"/>
    </linearGradient>
    <linearGradient id="wire" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0" stop-color="#E6E6E6"/>
      <stop offset="0.45" stop-color="#8A8A8A"/>
      <stop offset="1" stop-color="#2A2A2A"/>
    </linearGradient>
    <clipPath id="coverClip">
      <path d="{cover}"/>
    </clipPath>
  </defs>

  <!-- pages -->
  <rect x="66" y="23" width="180" height="226" rx="18" fill="#DAD5E8" stroke="#A9A3C2" stroke-width="1"/>
  <rect x="62" y="19" width="177" height="223" rx="18" fill="url(#paper)" stroke="#B4AED0" stroke-width="1"/>
  <g stroke="#C4C0E7" stroke-width="1">{lines}</g>
  <!-- the cover's shadow on the pages -->
  <rect x="61" y="15" width="162" height="223" rx="18" fill="#6F63A8" opacity="0.55"/>

  <!-- cover -->
  <g opacity="0.9">
    <path d="{cover}" fill="url(#cover)"/>
    <!-- below the gloss curve -->
    <path clip-path="url(#coverClip)" d="M0 205 C40 150 120 122 240 112 L240 230 L0 230 Z" fill="url(#coverLow)" opacity="0.95"/>
  </g>

  <!-- m, centred on the cover -->
  <g transform="translate({m_x:.2f} {M_TOP:.0f}) skewX(-{M_SKEW:.0f}) scale({M_SX} 1)" fill="#2A0E78" opacity="0.32">
    <path d="{M_PATH}"/>
  </g>

  <!-- spiral binding -->
  <g fill="none" stroke-linecap="round">
    <g id="ring">
      <path d="{ring_arc}" stroke="#333333" stroke-width="4.4" opacity="0.85"/>
      <path d="{ring_arc}" stroke="url(#wire)" stroke-width="3"/>
      <ellipse cx="{hole[0]:.2f}" cy="{hole[1]:.2f}" rx="4.6" ry="2.7" fill="#0E0E0E"/>
    </g>
''' + ''.join(f'    <use href="#ring" x="{RING_STEP * k:.1f}"/>\n' for k in range(1, 6)) + '''  </g>
</svg>
'''
with open(OUT, 'w', newline='\n') as f:
    f.write(svg)
print(os.path.relpath(OUT))
