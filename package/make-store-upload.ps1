# Metapad X - Copyright (C) 2026 12noon LLC - GPLv3 or later (see LICENSE.txt)
#
# Makes the file to upload to Partner Center from the packages make-msix.ps1 made:
#   MetapadX_<version>_x64_arm64.msixbundle    both packages in one bundle
#   MetapadX_<version>_x64_arm64.msixupload    the bundle and the symbols (.appxsym) of each
#                                              package, for the crash reports in Partner Center
#
# -Artifacts holds the build's artifacts: msix-<arch>\*.msix and metapadX-<arch>\metapadX.pdb.

param(
	[Parameter(Mandatory)] [string] $Artifacts,
	[Parameter(Mandatory)] [string] $OutDir
)
$ErrorActionPreference = 'Stop'

$sdk = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin" -Directory |
	Where-Object { $_.Name -match '^10\.' -and (Test-Path "$($_.FullName)\x64\makeappx.exe") } |
	Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
if (-not $sdk) { throw 'MakeAppx.exe not found: install the Windows SDK' }
$makeappx = "$($sdk.FullName)\x64\makeappx.exe"

$packages = @(Get-ChildItem $Artifacts -Recurse -Filter 'MetapadX_*.msix')
if ($packages.Count -ne 2) { throw "Expected the x64 and ARM64 packages, found: $($packages.Name -join ', ')" }
$versions = @($packages | ForEach-Object { ($_.BaseName -split '_')[1] } | Sort-Object -Unique)
if ($versions.Count -ne 1) { throw "The packages have different versions: $($versions -join ', ')" }
$version = $versions[0]

$work = Join-Path $OutDir 'work'
if (Test-Path $work) { Remove-Item $work -Recurse -Force }
New-Item -ItemType Directory "$work\packages", "$work\upload" -Force | Out-Null
$packages | Copy-Item -Destination "$work\packages"

$name = "MetapadX_${version}_x64_arm64"
& $makeappx bundle /d "$work\packages" /p "$work\upload\$name.msixbundle" /bv $version /o
if ($LASTEXITCODE -ne 0) { throw "makeappx bundle failed with exit code $LASTEXITCODE" }

# An .appxsym is a zip file holding the package's .pdb.
foreach ($package in $packages) {
	$arch = ($package.BaseName -split '_')[2]
	$pdb = Get-ChildItem $Artifacts -Recurse -Filter metapadX.pdb | Where-Object { $_.Directory.Name -eq "metapadX-$arch" } | Select-Object -First 1
	if (-not $pdb) { throw "metapadX.pdb for $arch not found under $Artifacts" }
	Compress-Archive -Path $pdb.FullName -DestinationPath "$work\$($package.BaseName).zip" -Force
	Move-Item "$work\$($package.BaseName).zip" "$work\upload\$($package.BaseName).appxsym"
}

# An .msixupload is a zip file holding the bundle and the .appxsym files.
Compress-Archive -Path "$work\upload\*" -DestinationPath "$work\$name.zip" -Force
New-Item -ItemType Directory $OutDir -Force | Out-Null
Move-Item "$work\$name.zip" (Join-Path $OutDir "$name.msixupload") -Force
Move-Item "$work\upload\$name.msixbundle" $OutDir -Force
Remove-Item $work -Recurse -Force

Get-ChildItem $OutDir | ForEach-Object {
	Write-Host "::notice title=Store upload::$($_.Name), $([Math]::Round($_.Length / 1KB)) KB"
}
