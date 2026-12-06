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

| Configuration | Edition                              | Subsystem |
|---------------|--------------------------------------|-----------|
| `Release`     | Regular (RichEdit control)           | Windows   |
| `Release_LE`  | Light Edition (plain Edit control)   | Windows   |
| `Debug`       | Regular, debug                       | Console (debug output) |
| `Debug_LE`    | Light Edition, debug                 | Console (debug output) |

All builds are Unicode. They open and save ANSI and other code-page files through
the Encoding menu; the old ANSI builds existed only for Windows 9x/Me.

Platforms: `x64` and `ARM64`.

## Supported Windows versions

64-bit Windows 10 and Windows 11 (x64 and ARM64), and Windows Server 2016 and later.
The code targets the Windows 10 API level (`_WIN32_WINNT` = `0x0A00`). 32-bit Windows
and Windows 95 to 8.1 are not supported.

## Continuous integration

`.github/workflows/build-windows.yml` builds every configuration for both platforms
on each push. To get the executables, open the run on the repository's **Actions** tab
and download the `metapad-x64` or `metapad-arm64` artifact.

## Compile check on Linux (MinGW-w64)

`unix/mingw-build.sh` cross-compiles with MinGW-w64 to catch compile and link errors
without Windows. It covers x64 only (MinGW has no ARM64 target here). MSVC remains
the release compiler.

```bash
unix/mingw-build.sh rich
```
