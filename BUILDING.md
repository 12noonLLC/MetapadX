# Building metapad

## Requirements

- Visual Studio 2026 (MSVC v145 toolset) with the **Desktop development with C++** workload.
- A Windows 10/11 SDK. The project uses the newest SDK installed (`WindowsTargetPlatformVersion` = `10.0`).
- For ARM64 builds, the **MSVC v145 ARM64/ARM64EC build tools** component.

## Build

Open `metapad-master.sln`, pick a configuration and platform, and build. Or from a Developer PowerShell:

```powershell
msbuild metapad-master.sln -p:Configuration=Release -p:Platform=x64
```

Output: `bin\<Platform>\<Configuration>\metapad.exe` (plus `metapad.pdb`).

The C runtime is linked statically, so the executable runs without the Visual C++ Redistributable.

## Configurations

| Configuration | Subsystem |
|---------------|-----------|
| `Release`     | Windows   |
| `Debug`       | Console (shows debug output) |

There is one edition, built on the RichEdit control. (The former Light Edition, built on
the plain Edit control, and the ANSI builds were removed.) All builds are Unicode and open
and save ANSI and other code-page files through the Encoding menu.

Platforms: `x64` and `ARM64`.

## Supported Windows versions

64-bit Windows 10 and Windows 11 (x64 and ARM64), and Windows Server 2016 and later.
The code targets the Windows 10 API level (`_WIN32_WINNT` = `0x0A00`). 32-bit Windows
and Windows 95 to 8.1 are not supported.

## Editions: Microsoft Store and portable

The same `metapad.exe` serves both. At startup it checks whether it runs from an MSIX
package (`GetCurrentPackageFullName`):

- **Microsoft Store (packaged).** The install folder is read-only, so portable mode is
  off: a `metapad.ini` next to the .exe is ignored, and the `/i` and `/m` switches do
  nothing. Settings live in the registry (which Windows keeps per package), and the
  favourites file defaults to `%APPDATA%\Metapad X\metafav.ini`.
- **Portable (not packaged).** As before: if `metapad.ini` sits next to the .exe, or with
  `/i`, settings are kept in that INI file instead of the registry, and favourites are
  kept next to the .exe.

## Continuous integration and releases

`.github/workflows/build-windows.yml` builds Debug and Release for both platforms on every
push to `dev` (and on demand from the **Actions** tab). To test a build, open the run and
download the `metapad-x64` or `metapad-arm64` artifact.

To publish a release, push a tag such as `v3.8.0`. The workflow then also creates a
**draft** GitHub release containing, for each platform:

- `MetapadX-<tag>-portable-<arch>.zip`: `metapad.exe`, `LICENSE.txt` and an empty
  `metapad.ini` (UTF-16 byte-order mark only, so settings are written as Unicode), which
  puts metapad in portable mode.
- `MetapadX-<tag>-symbols-<arch>.zip`: `metapad.pdb`, for debugging crash dumps.

Review the draft on GitHub and publish it.

## Compile check on Linux (MinGW-w64)

`unix/mingw-build.sh` cross-compiles with MinGW-w64 to catch compile and link errors
without Windows. It covers x64 only (MinGW has no ARM64 target here). MSVC remains
the release compiler.

```bash
unix/mingw-build.sh
```
