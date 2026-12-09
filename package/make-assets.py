#!/usr/bin/env python3
# Metapad X - Copyright (C) 2026 12noon LLC - GPLv3 or later (see LICENSE.txt)
#
# Makes the app's icon images from the icon, metapad.svg (written by make-svg.py):
#
#   package/Assets/*.png        the MSIX package's images
#   package/store/AppTileIcon.png   the Store listing's 1:1 app tile icon (300 x 300), which
#                               is uploaded in Partner Center (Store listings > Store logos)
#   metapad.ico                 its 32-bit images at 40, 48, 64 and 256 pixels
#
# Run it after changing the icon and commit the results:  python3 package/make-assets.py
# Needs Pillow (pip install pillow) and rsvg-convert (apt install librsvg2-bin).
#
# At 32 pixels and below the drawing is too fine to scale, so those sizes come from the
# hand-drawn 16- and 32-pixel images in metapad.ico instead: as they are at 16 and 32, and
# scaled down from 32 for 20, 24 and 30. The icon's other images (those two, and its 16- and
# 256-colour ones) are hand-drawn and left as they are.

import io
import os
import struct
import subprocess

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
SVG = os.path.join(HERE, '..', 'metapad.svg')
ICON = os.path.join(HERE, '..', 'metapad.ico')
ASSETS = os.path.join(HERE, 'Assets')
STORE = os.path.join(HERE, 'store')

FROM_SVG_IN_ICON = (40, 48, 64, 256)    # the icon's 32-bit images that are rendered from the SVG


def read_icon(path):
    """The icon's images: a list of (width, height, colours, bits per pixel, data)."""
    data = open(path, 'rb').read()
    entries = []
    for i in range(struct.unpack('<H', data[4:6])[0]):
        w, h, colours, _, _, bpp, size, offset = struct.unpack('<BBBBHHII', data[6 + 16 * i:22 + 16 * i])
        entries.append((w or 256, h or 256, colours, bpp, data[offset:offset + size]))
    return entries


def write_icon(path, entries):
    out = struct.pack('<HHH', 0, 1, len(entries))
    offset = 6 + 16 * len(entries)
    for w, h, colours, bpp, blob in entries:
        out += struct.pack('<BBBBHHII', w % 256, h % 256, colours, 0, 1, bpp, len(blob), offset)
        offset += len(blob)
    with open(path, 'wb') as f:
        f.write(out + b''.join(e[4] for e in entries))


def decode(w, h, blob):
    """A 32-bit icon image (PNG or DIB) as an RGBA image."""
    if blob[:4] != b'\x89PNG':
        # A DIB: wrap it in a one-image .ico so that Pillow reads its alpha channel.
        blob = struct.pack('<HHH', 0, 1, 1) + struct.pack('<BBBBHHII', w % 256, h % 256, 0, 0, 1, 32, len(blob), 22) + blob
    image = Image.open(io.BytesIO(blob))
    image.load()
    return image.convert('RGBA')


def dib(image):
    """A 32-bit icon image as a DIB, like the icon's hand-drawn ones (PNG is only for 256 pixels)."""
    w, h = image.size
    header = struct.pack('<IiiHHIIiiII', 40, w, 2 * h, 1, 32, 0, 0, 0, 0, 0, 0)
    rows = [image.crop((0, y, w, y + 1)).tobytes('raw', 'BGRA') for y in range(h - 1, -1, -1)]
    stride = (w + 31) // 32 * 4
    mask = b''
    for y in range(h - 1, -1, -1):          # 1 where the image is transparent
        bits = bytearray(stride)
        for x in range(w):
            if image.getpixel((x, y))[3] == 0:
                bits[x // 8] |= 0x80 >> (x % 8)
        mask += bytes(bits)
    return header + b''.join(rows) + mask


def png(image):
    buffer = io.BytesIO()
    image.save(buffer, 'PNG', optimize=True)
    return buffer.getvalue()


_renders = {}


def render(size):
    """The SVG at size pixels."""
    if size not in _renders:
        result = subprocess.run(['rsvg-convert', '-w', str(size), '-h', str(size), SVG],
                                capture_output=True, check=True)
        _renders[size] = Image.open(io.BytesIO(result.stdout)).convert('RGBA')
    return _renders[size]


entries = read_icon(ICON)
HAND_DRAWN = {w: decode(w, h, blob) for w, h, _, bpp, blob in entries if bpp == 32 and w in (16, 32)}


def icon(size):
    """The icon at size pixels."""
    if size in HAND_DRAWN:
        return HAND_DRAWN[size]
    if size < 32:
        return HAND_DRAWN[32].resize((size, size), Image.LANCZOS)
    return render(size)


def save(folder, name, canvas, content):
    """Saves the icon at content pixels, centred on a transparent square of canvas pixels."""
    image = Image.new('RGBA', (canvas, canvas), (0, 0, 0, 0))
    offset = (canvas - content) // 2
    image.alpha_composite(icon(content), (offset, offset))
    image.save(os.path.join(folder, name), optimize=True)


# metapad.ico: its large 32-bit images, from the SVG.
entries = [(w, h, c, bpp, (png if w == 256 else dib)(render(w)) if bpp == 32 and w in FROM_SVG_IN_ICON else blob)
           for w, h, c, bpp, blob in entries]
write_icon(ICON, entries)

os.makedirs(ASSETS, exist_ok=True)
for f in os.listdir(ASSETS):
    if f.endswith('.png'):
        os.remove(os.path.join(ASSETS, f))

# App list, Start, taskbar and title bar icon (Square44x44Logo). Windows picks a targetsize image
# for the size it draws; "unplated" ones are drawn without a coloured plate behind them, which
# is what the taskbar and Start need (lightunplated: the same, for the light theme).
for size in (16, 20, 24, 30, 32, 36, 40, 48, 60, 64, 72, 80, 96, 256):
    for form in ('', '_altform-unplated', '_altform-lightunplated'):
        save(ASSETS, f'Square44x44Logo.targetsize-{size}{form}.png', size, size)
for scale in (100, 125, 150, 200, 400):
    size = round(44 * scale / 100)
    save(ASSETS, f'Square44x44Logo.scale-{scale}.png', size, size)

# Windows 10 Start tiles: the icon in the middle two thirds of the tile.
for scale in (100, 125, 150, 200, 400):
    save(ASSETS, f'Square150x150Logo.scale-{scale}.png', round(150 * scale / 100), 100 * scale // 100)
    save(ASSETS, f'SmallTile.scale-{scale}.png', round(71 * scale / 100), 48 * scale // 100)

# The package's logo (installer, Settings > Apps).
for scale in (100, 125, 150, 200, 400):
    size = round(50 * scale / 100)
    save(ASSETS, f'StoreLogo.scale-{scale}.png', size, size)

# The Store listing's app tile icon. The Store shows it instead of the package's images.
os.makedirs(STORE, exist_ok=True)
save(STORE, 'AppTileIcon.png', 300, 300)

print(f'{os.path.relpath(ICON)}, {len(os.listdir(ASSETS))} images in {os.path.relpath(ASSETS)}, '
      f'{os.path.relpath(STORE)}/AppTileIcon.png')
