# Metapad X

A Notepad replacement for Windows 10 and 11, by [12noon LLC](https://12noon.com): a
modernized fork of [metapad](https://github.com/sobitcorp/metapad).

- Product page: https://12noon.com/apps/metapad-x/
- License: GPLv3 or later ([LICENSE.txt](LICENSE.txt)). Based on metapad,
  © 1999-2011 Alexander Davidson, © 2013 Mario Rugiero, © 2021 SoBiT Corp.
  [README.txt](README.txt) is metapad's own readme.

## Installing

From the [Microsoft Store](https://apps.microsoft.com/detail/9NKCWH2T8JJW), or with
[WinGet](https://learn.microsoft.com/windows/package-manager/winget/):

```powershell
winget install 12noonLLC.MetapadX
```

WinGet installs the signed executable from the GitHub release and keeps your settings in the
registry, so `winget upgrade 12noonLLC.MetapadX` keeps them. For the portable edition, which
keeps its settings in `MetapadX.ini` next to the executable, download
`MetapadX-<version>-portable-<arch>.zip` from the
[releases](https://github.com/12noonLLC/MetapadX/releases).

## Branches

- `main`: Metapad X. CI builds every push to it.
- `master`: the original metapad, as [sobitcorp/metapad](https://github.com/sobitcorp/metapad)'s
  `master` has it, to compare with or take fixes from. Metapad X starts from its v3.71 release.

## Building

See [BUILDING.md](BUILDING.md): Visual Studio 2026 (`MetapadX.slnx`), and how the Microsoft
Store package is made.

## Releasing on WinGet

The WinGet package `12noonLLC.MetapadX` is a manifest in the
[WinGet Community Repository](https://github.com/microsoft/winget-pkgs) that points at the
`MetapadX-<tag>-winget-<arch>.zip` files of a GitHub release. Each zip holds `MetapadX.exe` and
`LICENSE.txt`, and no INI file, so a WinGet install isn't in portable mode. For each release:

1. Push the tag, such as `v4.4.3`, on a commit on `main`. CI builds the release and creates a
   **draft** GitHub release with the zip files (see [BUILDING.md](BUILDING.md#continuous-integration-and-releases)).
2. With the YubiKey that holds the code-signing certificate plugged in, sign the executables and
   replace the zip files in the draft:

   ```powershell
   devtools\sign-release.ps1 -Tag v4.4.3 -Upload
   ```

3. Review the draft on GitHub and publish it. The manifest must point at published files.
4. Make the new version's manifest with
   [WinGet Create](https://github.com/microsoft/winget-create) (`winget install Microsoft.WingetCreate`).
   It starts from the newest manifest in winget-pkgs and changes the version, the installers'
   URLs, and their SHA-256:

   ```powershell
   $tag = 'v4.4.3'
   $url = "https://github.com/12noonLLC/MetapadX/releases/download/$tag/MetapadX-$tag-winget"
   wingetcreate update 12noonLLC.MetapadX --version $tag.TrimStart('v') `
       --urls "$url-x64.zip|x64" "$url-arm64.zip|arm64" --out C:\VSIntermediate\MetapadX\winget
   ```

   Look over the manifest it writes in `C:\VSIntermediate\MetapadX\winget\manifests\`. To test it
   in Windows Sandbox, run winget-pkgs'
   [`Tools/SandboxTest.ps1`](https://github.com/microsoft/winget-pkgs/blob/master/Tools/SandboxTest.ps1)
   on its folder. WinGet Create doesn't check signatures: submit only after step 2 has replaced
   the zip files.

5. Submit it. WinGet Create opens the pull request from your fork of winget-pkgs (it makes one in
   your GitHub account if there is none), and asks you to sign in to GitHub the first time:

   ```powershell
   wingetcreate submit C:\VSIntermediate\MetapadX\winget\manifests\1\12noonLLC\MetapadX\4.4.3
   ```

6. WinGet's automated checks run on the pull request, and a moderator merges it, usually within
   a few days. `winget show 12noonLLC.MetapadX` then lists the new version.

The first version, 4.4.2, was written by hand, tested with `SandboxTest.ps1`, and submitted as
[microsoft/winget-pkgs#512034](https://github.com/microsoft/winget-pkgs/pull/512034).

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
