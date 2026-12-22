# Building Metapad X

Metapad X is 12noon's continuation of [metapad](https://github.com/sobitcorp/metapad)
(GPLv3), forked from metapad 3.71.

## Requirements

- Visual Studio 2026 (MSVC v145 toolset) with the **Desktop development with C++** workload.
- A Windows 10/11 SDK. The project uses the newest SDK installed (`WindowsTargetPlatformVersion` = `10.0`).
- For ARM64 builds, the **MSVC Build Tools for ARM64/ARM64EC (Latest)** component.

The workload's default selection installs much more than this project uses. Instead of the
workload, these components are enough:

- **MSVC Build Tools for x64/x86 (Latest)**
- **MSVC Build Tools for ARM64/ARM64EC (Latest)**, for ARM64 builds
- **Windows 11 SDK (10.0.26100)**, or a newer one
- **C++ core desktop features**, for the unit tests. The installer doesn't list it under
  Individual components, only in the workload's details.

To add them to Visual Studio 2026, run this in PowerShell. The installer asks for
administrator permission if PowerShell isn't running as administrator.

```powershell
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -version "[18.0,19.0)" -latest -property installationPath
& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\setup.exe" modify --installPath $vs `
    --add Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
    --add Microsoft.VisualStudio.Component.VC.Tools.ARM64 `
    --add Microsoft.VisualStudio.Component.Windows11SDK.26100 `
    --add Microsoft.VisualStudio.ComponentGroup.NativeDesktop.Core
```

## Build

Open `MetapadX.slnx`, pick a configuration and platform, and build. Or from a Developer PowerShell:

```powershell
msbuild MetapadX.slnx -p:Configuration=Release -p:Platform=x64
```

Output: `C:\VSIntermediate\MetapadX\artifacts\bin\MetapadX\<Platform>\<Configuration>\MetapadX.exe`
(plus `MetapadX.pdb`). As in 12noon's other projects, the build writes outside the repository,
to `ArtifactsPath` in `Directory.Build.props`: `bin\<project>\` for the programs (the unit tests
are `MetapadX.Tests`), `obj\<project>\` for the intermediate files, and `package\` for the
Store packages.

The Visual C++ runtime is linked in, and the Universal C runtime, which is part of Windows 10
and later, is used from Windows (the "hybrid" C runtime). So the executable runs without the
Visual C++ Redistributable, and it is smaller than with the whole C runtime linked in.

## Source files

| File | What it holds |
|------|---------------|
| `metapad.c` | The main window's window procedure (menu commands), startup, the global variables |
| `chrome.c` | Toolbar, status bar, window caption; the editor's margins and zoom for the DPI |
| `editor.c` | The editor control: creation, its window procedure, fonts, tab stops, Go To |
| `find_dialog.c` | The Find and Replace dialogs |
| `highlight.c` | Highlighting every match in view while Find or Replace is open, and after Ctrl+F3 |
| `menus.c` | Main menu, recent files, favorites |
| `dialogs.c` | About, Go To, Add Favorite, code page, and changed-file dialogs |
| `settings_dialog.c` | The Settings dialog's pages |
| `print.c` | Printing and page setup |
| `file_load.c`, `file_save.c`, `file_utils.c` | Opening, saving, searching and replacing |
| `line_edit.c` | Duplicating, deleting, moving, and sorting lines |
| `brackets.c` | Going to the brackets around the caret (Ctrl+] and Ctrl+[) |
| `file_watch.c` | Noticing that the open file changed outside the window |
| `tail.c` | Tail mode: following the end of the file as it grows (File > Tail, `/t`) |
| `settings_load.c`, `settings_save.c` | Settings in the registry or the portable INI file |
| `encoding.c` | Text encodings, line endings, base-N numbers |
| `strings.c` | The string table, language plugins, escape sequences |
| `dpi.c` | High-DPI helpers |
| `external_viewers.c` | Opening the file in the external viewers, and its folder in File Explorer |
| `metapad.rc`, `menu.rc2`, `accelerators.rc2` | The resources (dialogs, icons, context menus), the menu bar, and the keyboard shortcuts |
| `pch.h` | The headers every source file includes first |

A function used by another source file is declared in `include/metapad.h`, under its file's
name. Global variables are declared in `include/globals.h`.

Every source file includes `pch.h` first. The Visual Studio project precompiles it (`pch.c`
creates the precompiled header, the other files use it), so add a header there only if most
files need it: a change to `pch.h` compiles every file again. The test project precompiles
`tests/metapad_api.h` for its C++ files in the same way (`TestModule.cpp` creates it).

## Bounded strings and copies

Every string copy, concatenation and format names the size of its destination:

- Strings: the `StringCch...` functions of `strsafe.h`. `pch.h` includes it last, which marks
  the unbounded functions (`lstrcpy`, `lstrcat`, `wsprintf`, `wcscpy`, `sprintf`...) as
  deprecated. Both projects treat warnings C4995 (a function `strsafe.h` deprecates) and C4996
  (a deprecated C runtime or Windows function) as errors.
- Memory: `memcpy_s`; a structure is copied by assignment.
- Sizes: `ARRLEN(array)` gives an array's size in characters. Never give it a pointer, whose size
  is that of the pointer, not of its buffer. A pointer's size comes from its allocation
  (`GTMPBUF_LEN` for `gTmpBuf`, for one).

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

Both configurations, and the test project, treat every warning as an error and turn on the
SDL checks (`/sdl`), which make using an uninitialized variable an error, among others.
Release is optimized for size (`/O1`, whole-program optimization, and `/Gw`), and it is built
with Control Flow Guard (`/guard:cf`) and, on x64, marked compatible with CET shadow stacks
(`/CETCOMPAT`). The executable looks for the DLLs it imports in System32 only
(`/DEPENDENTLOADFLAG:0x800`), not in its own folder. CI checks the Release executable for
these protections and stops if one is missing.

## Supported Windows versions

64-bit Windows 10 version 1703 or later and Windows 11 (x64 and ARM64), and Windows
Server 2019 and later. The code targets the Windows 10 API level (`_WIN32_WINNT` =
`0x0A00`) and calls Per-Monitor v2 DPI functions that first shipped in Windows 10 1703,
so it does not start on earlier versions. 32-bit Windows and Windows 95 to 8.1 are not
supported.

## High DPI

Metapad X is Per-Monitor v2 DPI aware (`metapad.manifest`): Windows does not stretch
it, so it stays sharp at every display scale and rescales itself when it moves to a
monitor with another scale (`WM_DPICHANGED`). The helpers are in `dpi.c`.

- **Toolbar.** The buttons are glyphs of the Windows icon font (Segoe Fluent Icons on
  Windows 11, Segoe MDL2 Assets on Windows 10; the code points are the same), drawn at
  the window's DPI into 32-bit image lists in the system text colours. There is no
  toolbar bitmap.
- **Status bar.** The system status bar font for the window's DPI; pane widths are
  measured in it.
- **Window icons.** The title bar and Alt+Tab icons are loaded at their sizes for the
  window's DPI (`SetWindowIconsForDpi`), and again when it changes; the class icon is only
  the system DPI's. Sizes between the icon's images are scaled down from the next larger
  one (`LoadIconWithScaleDown`), not up from the next smaller.
- **Dialogs.** Controls get the dialog font (MS Shell Dlg, 8 pt) at the dialog's DPI.
  On a DPI change the dialog manager lays the dialog out again and a subclass restores
  that font, which the dialog manager would otherwise replace with the bold System font.
- **Editor.** Stored font heights and the selection margin are pixels at 96 DPI, as
  metapad always saved them. The Rich Edit control lays out text at the system DPI; on a
  monitor with another DPI, `EM_SETZOOM` makes up the difference, so the text keeps its
  size without being reloaded (which would empty the undo buffer).

## Editions: Microsoft Store and portable

The same `MetapadX.exe` serves both. At startup it checks whether it runs from an MSIX
package (`GetCurrentPackageFullName`):

- **Microsoft Store (packaged).** The install folder is read-only, so portable mode is
  off: a `MetapadX.ini` next to the .exe is ignored, and the `/i` and `/m` switches do
  nothing. Settings live in the registry (which Windows keeps per package), and the
  favourites file defaults to `%APPDATA%\Metapad X\metafav.ini`.
- **Portable (not packaged).** As before: if `MetapadX.ini` sits next to the .exe, or with
  `/i`, settings are kept in that INI file instead of the registry, and favourites are
  kept next to the .exe.

## Microsoft Store package (MSIX)

`package/` holds what makes the Store package from the Release build:

| File | What it is |
|---|---|
| `AppxManifest.xml` | The package manifest: identity, Start menu entry, file types, alias |
| `Assets/` | Its images, made by `make-assets.py` (see [App icon](#app-icon)) |
| `make-msix.ps1` | Makes `package\MetapadX_<version>_<arch>.msix` in the artifacts folder for one platform |
| `make-store-upload.ps1` | Bundles both platforms and their symbols into the `.msixupload` for Partner Center |
| `store/AppTileIcon.png` | The Store listing's 1:1 app tile icon (300 × 300), uploaded in Partner Center under Store listings > Store logos; the Store shows it instead of the package's images |

The manifest's `Identity` (`12noonLLC.MetapadX` and its `Publisher`) and
`PublisherDisplayName` are the values Partner Center assigned to the app (Product
management > Product identity), and its `DisplayName` is the reserved name "Metapad X":
the Store refuses a package with any others. The package:

- installs `MetapadX.exe` and `LICENSE.txt`, and adds Metapad X to the Start menu;
- adds the alias `MetapadX.exe`, so `MetapadX [options] [file]` starts it from a command
  prompt, the Run box or another program;
- puts Metapad X in **Open with** for `.txt .text .log .ini .inf .cfg .conf .md .nfo .diz`
  (each file opens in its own window). It does not make it the default: only the user can.

The package version is `VersionPrefix` in `Directory.Build.props` with a fourth part of 0,
which the Store keeps for itself. Every submission needs a higher version than the last, so
raise `VersionPrefix` before submitting. `make-msix.ps1` stops if the program's version
resource has another version.

CI makes the packages on every push (see below). To make one yourself, build Release and run
`package\make-msix.ps1 -Platform x64` (it needs the Windows SDK).

To try the package without the Store, turn on **Developer Mode** (Settings > System > For
developers), download the `MetapadX-package-layout-x64` artifact, unzip it and run, in
PowerShell in that folder:

```powershell
Add-AppxPackage -Register .\AppxManifest.xml
```

Metapad X is then installed as the Store would install it (packaged, in the Start menu, with
its alias and file types). Uninstall it from Settings > Apps, or with
`Get-AppxPackage 12noonLLC.MetapadX | Remove-AppxPackage`.

## Settings

| | Metapad X | original metapad |
|---|---|---|
| Registry key | `HKCU\SOFTWARE\12noon\Metapad X` | `HKCU\SOFTWARE\metapad` |
| Portable INI file | `MetapadX.ini` | `metapad.ini` |
| Favourites file | `metafav.ini` (unchanged) | `metafav.ini` |

The first time Metapad X runs with registry settings, it copies the original metapad's
registry settings to its own key, so metapad users keep their preferences. It does this only
while Metapad X has no key of its own. Portable users rename `metapad.ini` to
`MetapadX.ini` to keep theirs.

metapad 3.7 saved the secondary font under the registry value `PrimaryFont` (its string
table paired the names wrongly). Metapad X uses `PrimaryFontU` and `SecondaryFontU`, and
the import moves a 3.7 secondary font to the right name. A 3.7 portable INI file keeps the
secondary font under `PrimaryFont`, so after renaming it the secondary font resets to the
default once.

metapad named eleven settings negatively (`bNoAutoSaveExt`, `bHideScrollbars`, `bNoCaptionDir`,
and others). Metapad X stores each under a positive name with the opposite value
(`bAutoSaveExt`, `bAlwaysShowScrollbars`, `bCaptionDir`), as its check box is phrased:
**Auto-save extensions**. A check box, and the setting behind it, says what happens when it is
on. `LoadOptions` reads metapad's name when the new one is missing (`LoadOptionRenamed` in
`settings_load.c`), so imported settings and a renamed `metapad.ini` keep their meaning.

## Continuous integration and releases

`.github/workflows/build-windows.yml` builds Debug and Release for both platforms on every
push to `main` (and on demand from the **Actions** tab). Each run's artifacts:

- `MetapadX-x64`, `MetapadX-arm64`: `MetapadX.exe` and `MetapadX.pdb`, to test a build.
- `msix-x64`, `msix-arm64`: the Store package for each platform (unsigned).
- `MetapadX-package-layout-x64`, `-arm64`: the package's files, to install in Developer Mode
  (see "Microsoft Store package" above).
- `MetapadX-store`: `MetapadX_<version>_x64_arm64.msixupload`, the file to upload to
  Partner Center (the `.msixbundle` inside it is there too).

The x64 job also installs the package from its layout, starts Metapad X from its Start menu
entry, checks the alias, and uninstalls it.

A manual run (Actions > Windows build > Run workflow) also takes screenshots of the main
window with a sample file open (`package/take-screenshots.ps1`), for the Store listing and
the website: the artifact `screenshots` has the window with the Consolas font and with the
default font, and the whole screen.

To publish a release, push a tag such as `v4.1.0` on a commit on `main`. The workflow then
also creates a **draft** GitHub release containing:

- `MetapadX-<tag>-portable-<arch>.zip`, for each platform: `MetapadX.exe`, `LICENSE.txt` and
  an empty `MetapadX.ini` (UTF-16 byte-order mark only, so settings are written as Unicode),
  which puts Metapad X in portable mode.
- `MetapadX-<tag>-winget-<arch>.zip`, for each platform: `MetapadX.exe` and `LICENSE.txt`, for
  the winget package `12noonLLC.MetapadX`. It has no INI file, so Metapad X keeps its settings
  in the registry, and a `winget upgrade`, which replaces the package's files, keeps them.
- `MetapadX-<tag>-symbols-<arch>.zip`, for each platform: `MetapadX.pdb`, for debugging crash
  dumps.
- `MetapadX_<version>_x64_arm64.msixupload`, from `MetapadX-store`: the file to upload to
  Partner Center.

A tag on a commit that isn't on `main` (on a pull request's branch, say) makes no release: its
run builds and tests, and its files stay in the run's artifacts.

The `MetapadX.exe` in these zip files is not signed: the code-signing certificate (12NOON LLC,
from SSL.com) is on a YubiKey. With the YubiKey plugged in, sign them:

```powershell
devtools\sign-release.ps1 -Tag v4.1.0           # signs, and makes the signed zip files
devtools\sign-release.ps1 -Tag v4.1.0 -Upload   # also replaces them in the draft release
```

The script signs both platforms' `MetapadX.exe` with one PIN prompt, with a timestamp, checks
the signatures, and rebuilds the portable and winget zip files in
`C:\VSIntermediate\MetapadX\winget\<tag>\`. It replaces files only in a draft release. `-WhatIf`
does everything but sign and upload. The symbols still match the signed executables, and the
`.msixupload` needs no signature (the Store signs the package).

Review the draft on GitHub and publish it.

## Unit tests

`tests/MetapadX.Tests.vcxproj` (in the solution) is a DLL of tests written with Microsoft's
C++ Unit Test Framework (`CppUnitTest.h`), part of Visual Studio's "Desktop development with
C++" (its "C++ core desktop features", above). Build the solution for x64, then run the tests
from **Test > Test Explorer**. CI runs them with `vstest.console.exe` on every push, for Debug
and Release; a failed test fails the build, and each failure is shown on the run's summary
page.

The tests cover text encodings and line endings (`encoding.c`), DPI scaling and fonts
(`dpi.c`), escape sequences and the string table (`strings.c`), Replace All's string
replacement, and counting matches and words (`file_utils.c`), line counting (`lines.c`), the commands that move and sort
lines (`line_edit.c`), going to brackets (`brackets.c`), the menu bar
(`menu.rc2`) and the Recent Files and Favorites menus (`menus.c`),
settings kept in an INI file (`settings_load.c` and `settings_save.c`), the check for changes
made to the open file outside the window (`file_watch.c`), tail mode (`tail.c`), and the keyboard shortcuts
(`accelerators.rc2`). The test DLL compiles those files itself, with
`tests/stubs.c` standing in for the rest of the program.
`tests/test_hooks.h` is force-included ahead of them, so that an error message box records
the message instead (a test can check it was reported) and never waits for a click.

To test another file, add it to the project's `ClCompile` items, and stub in `tests/stubs.c`
whatever it calls that the tests do not link.

Resources the tests load (the app icon) are in `tests/TestResources.rc`, compiled into the
tests' own module.

## Speed

`devtools/speed.ps1` compares how fast two builds start and open files: by default the Release
build against the portable edition of the last published GitHub release, which it downloads
with the GitHub CLI (`gh`). CI runs it on every push, after the unit tests.

```powershell
pwsh devtools/speed.ps1
pwsh devtools/speed.ps1 -Baseline <older MetapadX.exe> -Candidate <newer MetapadX.exe>
```

Each scenario starts Metapad X with no file, or with a 1 MB or 10 MB log-like file (Windows or
Unix line endings, at its end with `/e`, with word wrap on). It measures the time from
creating the process until it waits for input, by which time the file has loaded, and the
peak memory. The two builds take turns, seven runs each, and their medians are compared, so a
busy machine slows both alike. A scenario that is more than 25% and more than 25 ms slower,
or uses more than 25% and 8 MB more memory, is measured again; if it still is, the script
fails (in CI, the build fails, with the numbers on the run's summary page). `-ReportOnly`
reports without failing.

Metapad X runs on a hidden desktop (`devtools/HiddenDesktop.cs`), from a copy of each exe with
its own `MetapadX.ini`, so the script shows no window and uses no settings of yours. Its work
folder is `%TEMP%\MetapadX-speed`.

## Version and name

The version and the company's details are in `Directory.Build.props`, as in 12noon's other
projects: `VersionPrefix` (A.B.C), `Company`, `Copyright`, and `PackageProjectUrl` (the
company's web site). The copyright year runs to the year of the build. A C++ project does not
read these properties by itself, so `Directory.Build.props` passes them to the compiler and the
resource compiler as macros (`MetapadVersionMacros`: `VI_VERSION`, `VI_VERVI`, `VI_BUILDER`,
`VI_COPY_OWNER`, and `VI_URL_COMPANY`).

The product name and the program's file name are in `include/consts.h` (`VI_NAME` and
`VI_FILENAME`), with the original authors' copyright notices. The version resource, window
titles, and About box use all of these. `VI_VER` is `VersionPrefix` (`4.0.0`), and the
release tag is `v` and `VersionPrefix` (`v4.0.0`). `VersionPrefix` is also the Store
package's version, with a fourth part of 0 (see "Microsoft Store package"), and the version
in the program's manifest, which `AssemblyIdentity` in `MetapadX.vcxproj` adds.
`metapad.manifest` has no identity of its own, since the manifest tool stops when the two
versions differ. A release changes only `VersionPrefix`.

`VI_VERSYNC` stays `3.7`: it is the string-table version that metapad language plugins are
checked against, and plugins built for metapad 3.7 still fit.

## String table

The built-in strings live in `strings.c`, in one array, with a delta-encoded list of their
IDs (`stringsidx`) beside it. The two must stay in step. After adding, removing or
renumbering a string, regenerate the list:

```powershell
python devtools/strings-index.py
```

CI runs it with `--check`, and fails if the list is out of date.

`english-template.lng`, the file translators start from, lists the strings a language plugin
may replace. It is generated from the table, so after changing a string that users see, run:

```powershell
python devtools/lng-template.py
```

CI checks the template the same way.

A language plugin replaces strings by ID, and plugins made for metapad 3.7 still load. So when
a string's meaning changes, not just its wording, give it a new ID and retire the old one:
otherwise the plugin shows its translation of the old meaning. That is why the Settings check
boxes that were phrased negatively until 4.0 ("Don't auto-save extensions") have new control
IDs (see "Retired check boxes" in `include/resource.h`). With a 3.7 plugin, those check boxes
are in English.

The menus' names follow the same rule. Each submenu of the menu bar has an ID (`IDM_` in
`include/resource.h`), so it can move without losing its translation. The menus that replaced
metapad's Options menu in 4.2, View and Tools, have new IDs, and are in English with a 3.7 plugin.

## App icon

The icon is `metapad.svg`, written by `package/make-svg.py`, which works out its shapes (the
cover's rounded corners, the m centred on the cover, the rings ending in their holes): change
the script, not the SVG. Then `package/make-assets.py` makes everything else from it: the
package's images (`package/Assets/`), the Store's app tile icon (`package/store/`) and the
32-bit 40, 48, 64 and 256-pixel images in `metapad.ico`. Commit what they write:

```bash
python3 package/make-svg.py && python3 package/make-assets.py
```

They need Python with Pillow (`pip install pillow`) and `rsvg-convert` (`apt install
librsvg2-bin`; on Windows, run them in WSL).

At 32 pixels and below the SVG blurs, so the hand-drawn 16- and 32-pixel images in
`metapad.ico` are used instead, as they are and scaled down from 32 for 20, 24 and 30. Those
and the icon's 16- and 256-colour images are hand-drawn and kept as they are.
The .exe uses `metapad.ico`. `metapad.small.ico` and `metapad.legacy.ico`, the original
smaller icons (no 40- or 64-pixel images), are used only when the resources are compiled with
`BUILD_ICON_SMALL` or `BUILD_ICON_LEGACY`, and are not made from the SVG.

## About box logo

`12noon.ico` is the 12noon logo, made by the script in 12noon's Corporate Assets from the
logo SVGs kept there (the originals: this repository has no copy). Regenerate it there and
copy it here. The About box needs it at 32, 40, 48, 64 and 96 pixels (100% to 300%), with an
alpha channel: the logo's corners are rounded, and the dialog's background shows through them.
