#!/usr/bin/env python3
# Metapad X - Copyright (C) 2026 12noon LLC - GPLv3 or later (see LICENSE.txt)
#
# Makes the MSIX package's images (package/Assets/*.png) from the app icon, metapad.ico.
# Run it after changing the icon and commit the result:  python3 package/make-assets.py
# Needs Pillow (pip install pillow).
#
# The icon holds hand-drawn images at 16, 32, 40, 48 and 64 pixels, used as they are at those
# sizes, and a 256-pixel image, scaled down for every other size. Nothing is scaled up, so
# there are no 400% images of the tiles: Windows scales the 200% ones.

import io
import os
import struct

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ICON = os.path.join(HERE, '..', 'metapad.ico')
OUT = os.path.join(HERE, 'Assets')


def load_icon_images(path):
    """The icon's 32-bit images, by size."""
    data = open(path, 'rb').read()
    images = {}
    for i in range(struct.unpack('<H', data[4:6])[0]):
        w, h, _, _, _, bpp, size, offset = struct.unpack('<BBBBHHII', data[6 + 16 * i:22 + 16 * i])
        if bpp != 32:
            continue
        w = w or 256
        blob = data[offset:offset + size]
        if blob[:4] != b'\x89PNG':
            # A DIB: wrap it in a one-image .ico so that Pillow reads its alpha channel.
            blob = struct.pack('<HHH', 0, 1, 1) + struct.pack('<BBBBHHII', w % 256, h % 256, 0, 0, 1, 32, size, 22) + blob
        image = Image.open(io.BytesIO(blob))
        image.load()
        images[w] = image.convert('RGBA')
    return images


ICONS = load_icon_images(ICON)


def icon(size):
    """The icon at size pixels: the hand-drawn image if there is one, else the 256-pixel one scaled down."""
    if size in ICONS:
        return ICONS[size]
    if size > 256:
        raise ValueError(f'{size} pixels: the icon has nothing larger than 256')
    return ICONS[256].resize((size, size), Image.LANCZOS)


def save(name, canvas, content):
    """Saves the icon at content pixels, centred on a transparent square of canvas pixels."""
    image = Image.new('RGBA', (canvas, canvas), (0, 0, 0, 0))
    offset = (canvas - content) // 2
    image.alpha_composite(icon(content), (offset, offset))
    image.save(os.path.join(OUT, name), optimize=True)


os.makedirs(OUT, exist_ok=True)
for f in os.listdir(OUT):
    if f.endswith('.png'):
        os.remove(os.path.join(OUT, f))

# App list, Start, taskbar and title bar icon (Square44x44Logo). Windows picks a targetsize image
# for the size it draws; "unplated" ones are drawn without a coloured plate behind them, which
# is what the taskbar and Start need (lightunplated: the same, for the light theme).
for size in (16, 20, 24, 30, 32, 36, 40, 48, 60, 64, 72, 80, 96, 256):
    for form in ('', '_altform-unplated', '_altform-lightunplated'):
        save(f'Square44x44Logo.targetsize-{size}{form}.png', size, size)
for scale in (100, 125, 150, 200, 400):
    size = round(44 * scale / 100)
    save(f'Square44x44Logo.scale-{scale}.png', size, size)

# Windows 10 Start tiles: the icon in the middle two thirds of the tile.
for scale in (100, 125, 150, 200):
    save(f'Square150x150Logo.scale-{scale}.png', round(150 * scale / 100), 100 * scale // 100)
    save(f'SmallTile.scale-{scale}.png', round(71 * scale / 100), 48 * scale // 100)

# The package's logo (installer, Settings > Apps).
for scale in (100, 125, 150, 200, 400):
    size = round(50 * scale / 100)
    save(f'StoreLogo.scale-{scale}.png', size, size)

print(f'{len(os.listdir(OUT))} images in {os.path.relpath(OUT)}')
