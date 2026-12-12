# Metapad X - Copyright (C) 2026 12noon LLC - GPLv3 or later (see LICENSE.txt)
#
# Makes the MSIX package of Metapad X for one platform from its Release build, in the build's
# artifacts folder (ArtifactsPath in Directory.Build.props):
#   obj\msix\<arch>\              the package's files (its layout), which Windows can install
#                                 as they are in Developer Mode (Add-AppxPackage -Register)
#   package\MetapadX_<version>_<arch>.msix
#
# Needs the Windows SDK (MakeAppx.exe, MakePri.exe). The package is not signed: the Store
# signs what it publishes.

param(
	[Parameter(Mandatory)] [ValidateSet('x64', 'ARM64')] [string] $Platform
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent

# The package version is VersionPrefix in Directory.Build.props, A.B.C, and a fourth part of 0,
# which the Store keeps for itself.
$props = [xml](Get-Content "$root\Directory.Build.props" -Raw)
$prefix = $props.SelectSingleNode('/Project/PropertyGroup/VersionPrefix').InnerText
if ($prefix -notmatch '^\d+\.\d+\.\d+$') { throw "VersionPrefix in Directory.Build.props is '$prefix', not A.B.C" }
$version = "$prefix.0"
$artifacts = $props.SelectSingleNode('/Project/PropertyGroup/ArtifactsPath').InnerText.TrimEnd('\')

$sdk = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin" -Directory |
	Where-Object { $_.Name -match '^10\.' -and (Test-Path "$($_.FullName)\x64\makeappx.exe") } |
	Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
if (-not $sdk) { throw 'MakeAppx.exe not found: install the Windows SDK' }
$makeappx = "$($sdk.FullName)\x64\makeappx.exe"
$makepri = "$($sdk.FullName)\x64\makepri.exe"

function Invoke-Tool {
	param([string] $Tool)
	& $Tool @args
	if ($LASTEXITCODE -ne 0) { throw "$(Split-Path $Tool -Leaf) failed with exit code $LASTEXITCODE" }
}

$arch = $Platform.ToLower()
$exe = "$artifacts\bin\MetapadX\$Platform\Release\MetapadX.exe"
if (-not (Test-Path $exe)) { throw "$exe not found: build Release|$Platform first" }
$vi = (Get-Item $exe).VersionInfo
$built = "$($vi.FileMajorPart).$($vi.FileMinorPart).$($vi.FileBuildPart).$($vi.FilePrivatePart)"
if ($built -ne $version) { throw "$exe is version $built, not $version (Directory.Build.props): build it again" }

# The layout: the program, its licence, the images and the manifest.
$layout = "$artifacts\obj\msix\$arch"
if (Test-Path $layout) { Remove-Item $layout -Recurse -Force }
New-Item -ItemType Directory $layout | Out-Null
Copy-Item $exe, "$root\LICENSE.txt" $layout
Copy-Item "$root\package\Assets" "$layout\Assets" -Recurse
$manifest = (Get-Content "$root\package\AppxManifest.xml" -Raw).Replace('$VERSION$', $version).Replace('$ARCH$', $arch)
[IO.File]::WriteAllText("$layout\AppxManifest.xml", $manifest, [Text.UTF8Encoding]::new($false))

# resources.pri lets Windows pick the image for each scale and size (Assets\*.scale-200.png...).
# One file: no separate resource packages for each scale.
$priconfig = "$artifacts\obj\msix\priconfig-$arch.xml"
Invoke-Tool $makepri createconfig /cf $priconfig /dq en-US /pv 10.0.0 /o | Out-Null
$xml = [xml](Get-Content $priconfig -Raw)
$packaging = $xml.SelectSingleNode('/resources/packaging')
if ($packaging) { [void]$packaging.ParentNode.RemoveChild($packaging) }
$xml.Save($priconfig)
Invoke-Tool $makepri new /pr $layout /cf $priconfig /mn "$layout\AppxManifest.xml" /of "$layout\resources.pri" /o

$out = "$artifacts\package"
New-Item -ItemType Directory $out -Force | Out-Null
$msix = "$out\MetapadX_${version}_$arch.msix"
Invoke-Tool $makeappx pack /d $layout /p $msix /o
Write-Host "::notice title=MSIX package $Platform::$(Split-Path $msix -Leaf), $([Math]::Round((Get-Item $msix).Length / 1KB)) KB, version $version"
