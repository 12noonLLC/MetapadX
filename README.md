# Metapad X

A Notepad replacement for Windows 10 and 11, by [12noon LLC](https://12noon.com): a
modernized fork of [metapad](https://github.com/sobitcorp/metapad).

- Product page: https://12noon.com/apps/metapad-x/
- License: GPLv3 or later ([LICENSE.txt](LICENSE.txt)). Based on metapad,
  © 1999-2011 Alexander Davidson, © 2013 Mario Rugiero, © 2021 SoBiT Corp.
  [README.txt](README.txt) is metapad's own readme.

## Branches

- `main`: Metapad X, as released.
- `dev`: work in progress, merged into `main` for a release. CI builds every push to it.
- `master`: the original metapad, as [sobitcorp/metapad](https://github.com/sobitcorp/metapad)'s
  `master` has it, to compare with or take fixes from. Metapad X starts from its v3.71 release.

## Building

See [BUILDING.md](BUILDING.md): Visual Studio 2026 (`MetapadX.slnx`), or MinGW-w64 on Linux,
and how the Microsoft Store package is made.

## Regenerating the icon images

`package/make-svg.py` draws the icon and writes `metapad.svg`. `package/make-assets.py`
renders everything else from it: the MSIX package's images (`package/Assets/`), the Store
listing's app tile icon (`package/store/AppTileIcon.png`) and the large images in
`metapad.ico`. After changing the icon, regenerate them all and commit the results:

```bash
python3 package/make-svg.py && python3 package/make-assets.py
```

This needs Python 3 with Pillow (`pip install pillow`) and `rsvg-convert`
(`apt install librsvg2-bin`). On Windows, run it in WSL. See
[BUILDING.md](BUILDING.md#app-icon) for which sizes stay hand-drawn.
