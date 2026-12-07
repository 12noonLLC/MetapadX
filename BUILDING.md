# Building metapad X

metapad X is 12noon's continuation of [metapad](https://github.com/sobitcorp/metapad)
(GPLv3), forked from metapad 3.71.

## Requirements

- Visual Studio 2026 (MSVC v145 toolset) with the **Desktop development with C++** workload.
- A Windows 10/11 SDK. The project uses the newest SDK installed (`WindowsTargetPlatformVersion` = `10.0`).
- For ARM64 builds, the **MSVC v145 ARM64/ARM64EC build tools** component.

## Build

Open `metapad-master.sln`, pick a configuration and platform, and build. Or from a Developer PowerShell:

```powershell
msbuild metapad-master.sln -p:Configuration=Release -p:Platform=x64
```

Output: `bin\<Platform>\<Configuration>\metapadX.exe` (plus `metapadX.pdb`).

The C runtime is linked statically, so the executable runs without the Visual C++ Redistributable.

## Configurations

| Configuration | Subsystem |
|---------------|-----------|
| `Release`     | Windows   |
| `Debug`       | Console (shows debug output) |

There is one edition, built on the Rich Edit 4.1+ control (`msftedit.dll`, class
`RICHEDIT50W`), which is part of Windows and is loaded from System32 only. (metapad used
Rich Edit 2.0/3.0, `riched20.dll`. The former Light Edition, built on the plain Edit
control, and the ANSI builds were removed.) All builds are Unicode and open
and save ANSI and other code-page files through the Encoding menu.

Platforms: `x64` and `ARM64`.

## Supported Windows versions

64-bit Windows 10 and Windows 11 (x64 and ARM64), and Windows Server 2016 and later.
The code targets the Windows 10 API level (`_WIN32_WINNT` = `0x0A00`). 32-bit Windows
and Windows 95 to 8.1 are not supported.

## Editions: Microsoft Store and portable

The same `metapadX.exe` serves both. At startup it checks whether it runs from an MSIX
package (`GetCurrentPackageFullName`):

- **Microsoft Store (packaged).** The install folder is read-only, so portable mode is
  off: a `metapadX.ini` next to the .exe is ignored, and the `/i` and `/m` switches do
  nothing. Settings live in the registry (which Windows keeps per package), and the
  favourites file defaults to `%APPDATA%\metapad X\metafav.ini`.
- **Portable (not packaged).** As before: if `metapadX.ini` sits next to the .exe, or with
  `/i`, settings are kept in that INI file instead of the registry, and favourites are
  kept next to the .exe.

## Settings

| | metapad X | original metapad |
|---|---|---|
| Registry key | `HKCU\SOFTWARE\12noon\metapad X` | `HKCU\SOFTWARE\metapad` |
| Portable INI file | `metapadX.ini` | `metapad.ini` |
| Favourites file | `metafav.ini` (unchanged) | `metafav.ini` |

The first time metapad X runs with registry settings, it copies the original metapad's
registry settings to its own key, so metapad users keep their preferences. It does this only
while metapad X has no key of its own. Portable users rename `metapad.ini` to
`metapadX.ini` to keep theirs.

metapad 3.7 saved the secondary font under the registry value `PrimaryFont` (its string
table paired the names wrongly). metapad X uses `PrimaryFontU` and `SecondaryFontU`, and
the import moves a 3.7 secondary font to the right name. A 3.7 portable INI file keeps the
secondary font under `PrimaryFont`, so after renaming it the secondary font resets to the
default once.

## Continuous integration and releases

`.github/workflows/build-windows.yml` builds Debug and Release for both platforms on every
push to `dev` (and on demand from the **Actions** tab). To test a build, open the run and
download the `metapadX-x64` or `metapadX-arm64` artifact.

To publish a release, push a tag such as `v4.0.0`. The workflow then also creates a
**draft** GitHub release containing, for each platform:

- `metapadX-<tag>-portable-<arch>.zip`: `metapadX.exe`, `LICENSE.txt` and an empty
  `metapadX.ini` (UTF-16 byte-order mark only, so settings are written as Unicode), which
  puts metapad X in portable mode.
- `metapadX-<tag>-symbols-<arch>.zip`: `metapadX.pdb`, for debugging crash dumps.

Review the draft on GitHub and publish it.

## Compile check on Linux (MinGW-w64)

`unix/mingw-build.sh` cross-compiles with MinGW-w64 to catch compile and link errors
without Windows. It covers x64 only (MinGW has no ARM64 target here). MSVC remains
the release compiler.

```bash
unix/mingw-build.sh
```

## Version and name

The product name, version and copyright notices are defined once, in `include/consts.h`
(`VI_NAME`, `VI_FILENAME`, `VI_VER`, `VI_VERVI`, ...). The version resource, window
titles and About box use them. The release tag should match `VI_VER`.

`VI_VERSYNC` stays `3.7`: it is the string-table version that metapad language plugins are
checked against, and plugins built for metapad 3.7 still fit.

## String table

The built-in strings live in `strings.c`, in one array, with a delta-encoded list of their
IDs (`stringsidx`) beside it. The two must stay in step. After adding, removing or
renumbering a string, regenerate the list:

```bash
unix/strings-index.py
```

`unix/mingw-build.sh` runs `unix/strings-index.py --check` and fails if the list is out of date.

## About box logo

`12noon.ico` is rendered from `12noon.svg` (the 12noon logo) at 32, 40, 48, 64 and 96
pixels, with 32-bit BMP frames (PNG frames are only documented for 256-pixel images):

```bash
for z in 32 40 48 64 96; do rsvg-convert -w $z -h $z 12noon.svg -o /tmp/l$z.png; done
python3 -c "from PIL import Image; s=[32,40,48,64,96]; i=[Image.open(f'/tmp/l{z}.png') for z in s]; i[-1].save('12noon.ico', sizes=[(z,z) for z in s], append_images=i[:-1], bitmap_format='bmp')"
```
