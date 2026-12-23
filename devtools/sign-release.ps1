<#
.SYNOPSIS
	Signs MetapadX.exe in a draft GitHub release and replaces the release's zip files with
	signed ones.

.DESCRIPTION
	CI builds the release's files, but it cannot sign them: the code-signing certificate
	(12NOON LLC, from SSL.com) is on a YubiKey. Run this on the machine the YubiKey is plugged
	into, after the tagged build has created the draft release and before publishing it.

	For each platform (x64, arm64) it:
	1. downloads MetapadX-<tag>-portable-<arch>.zip from the release;
	2. checks that the MetapadX.exe in it has the tag's version;
	3. signs that MetapadX.exe, with an RFC 3161 timestamp, and verifies the signature;
	4. makes MetapadX-<tag>-portable-<arch>.zip (MetapadX.exe, MetapadX.ini, LICENSE.txt) and
	   MetapadX-<tag>-winget-<arch>.zip (MetapadX.exe, LICENSE.txt) with the signed .exe;
	5. with -Upload, replaces those zip files in the draft release.

	Both executables are signed in one call to SignTool, so the YubiKey asks for its PIN once.
	An .exe that already has a valid signature by the certificate (because the release's files
	were already replaced) is not signed again.

	The files go in <OutRoot>\<tag>: download\ for the release's zip files, <arch>\ for the
	files to zip, and the signed zip files themselves.

	The symbols zip files stay valid: signing does not change how a .pdb matches its .exe.
	The .msixupload is not touched: the Microsoft Store signs the package.

.PARAMETER Tag
	The release's tag, such as v4.4.2.

.PARAMETER Upload
	Replace the zip files in the release on GitHub. The release must still be a draft.
	Without -Upload, the script only makes the signed zip files, to look at first.

.PARAMETER Thumbprint
	The SHA-1 thumbprint of the code-signing certificate, in Cert:\CurrentUser\My.

.PARAMETER OutRoot
	Where to put the files.

.EXAMPLE
	devtools\sign-release.ps1 -Tag v4.4.2
	devtools\sign-release.ps1 -Tag v4.4.2 -Upload

.EXAMPLE
	devtools\sign-release.ps1 -Tag v4.4.1 -WhatIf
	Does everything but sign and upload: the zip files hold the unsigned .exe.
#>
[CmdletBinding(SupportsShouldProcess)]
param(
	[Parameter(Mandatory)]
	[ValidatePattern('^v\d+\.\d+\.\d+$')]
	[string]$Tag,

	[switch]$Upload,

	[string]$Thumbprint = '5B058DA2EAA0F76713858FBE2886DF985BC96B9E',

	[string]$OutRoot = 'C:\VSIntermediate\MetapadX\winget'
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$Repo = '12noonLLC/MetapadX'
$TimestampUrl = 'http://ts.ssl.com'
$Architectures = 'x64', 'arm64'

function Invoke-Native
{
	param([string]$Exe, [string[]]$Arguments)
	& $Exe @Arguments
	if ($LASTEXITCODE -ne 0)
	{
		throw "$(Split-Path $Exe -Leaf) failed (exit code $LASTEXITCODE): $($Arguments -join ' ')"
	}
}

# The newest x64 SignTool in the Windows SDK.
function Find-SignTool
{
	$kits = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\bin'
	$found = Get-ChildItem $kits -Directory -ErrorAction SilentlyContinue |
		Where-Object { $_.Name -as [version] } |
		Sort-Object { [version]$_.Name } -Descending |
		ForEach-Object { Join-Path $_.FullName 'x64\signtool.exe' } |
		Where-Object { Test-Path $_ } |
		Select-Object -First 1
	if (-not $found)
	{
		throw "SignTool isn't in $kits. Install the Windows SDK."
	}
	$found
}

function Test-SignedByUs
{
	param([string]$Path)
	$sig = Get-AuthenticodeSignature $Path
	$sig.Status -eq 'Valid' -and $sig.SignerCertificate.Thumbprint -eq $Thumbprint
}

# Zips the files in the order given, each at the root of the archive.
function New-Zip
{
	param([string]$Path, [string[]]$Files)
	Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
	if (Test-Path $Path)
	{
		Remove-Item $Path -WhatIf:$false
	}
	$zip = [System.IO.Compression.ZipFile]::Open($Path, 'Create')
	try
	{
		foreach ($file in $Files)
		{
			[void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
				$zip, $file, (Split-Path $file -Leaf), [System.IO.Compression.CompressionLevel]::Optimal)
		}
	}
	finally
	{
		$zip.Dispose()
	}
}

$version = $Tag.TrimStart('v')
$outDir = Join-Path $OutRoot $Tag
$downloadDir = Join-Path $outDir 'download'

# The release
$release = gh release view $Tag --repo $Repo --json isDraft,assets | ConvertFrom-Json
if ($LASTEXITCODE -ne 0)
{
	throw "There is no release $Tag in $Repo."
}
if ($Upload -and -not $release.isDraft)
{
	throw "Release $Tag is published. Only a draft release's files are replaced."
}

$certificate = Get-Item "Cert:\CurrentUser\My\$Thumbprint" -ErrorAction SilentlyContinue
if (-not $certificate)
{
	throw "The code-signing certificate $Thumbprint isn't in Cert:\CurrentUser\My."
}
Write-Host "Certificate: $($certificate.Subject), valid until $($certificate.NotAfter.ToString('yyyy-MM-dd'))"
if ($certificate.NotAfter -lt (Get-Date))
{
	throw 'The code-signing certificate has expired.'
}

# 1. Download the portable zip files and take out their files.
# -WhatIf skips signing and uploading, not making the local files.
if (Test-Path $outDir)
{
	Remove-Item $outDir -Recurse -Force -WhatIf:$false
}
New-Item -ItemType Directory $downloadDir -WhatIf:$false | Out-Null

$exes = @()
foreach ($arch in $Architectures)
{
	$name = "MetapadX-$Tag-portable-$arch.zip"
	if ($name -notin $release.assets.name)
	{
		throw "Release $Tag has no $name."
	}
	Invoke-Native gh @('release', 'download', $Tag, '--repo', $Repo, '--pattern', $name, '--dir', $downloadDir)

	$stage = Join-Path $outDir $arch
	Expand-Archive (Join-Path $downloadDir $name) -DestinationPath $stage -WhatIf:$false
	foreach ($file in 'MetapadX.exe', 'MetapadX.ini', 'LICENSE.txt')
	{
		if (-not (Test-Path (Join-Path $stage $file)))
		{
			throw "$name has no $file."
		}
	}

	# 2. The version
	$exe = Join-Path $stage 'MetapadX.exe'
	$info = (Get-Item $exe).VersionInfo
	$fileVersion = '{0}.{1}.{2}.{3}' -f $info.FileMajorPart, $info.FileMinorPart, $info.FileBuildPart, $info.FilePrivatePart
	if ($fileVersion -ne "$version.0")
	{
		throw "MetapadX.exe in $name is version $fileVersion, not $version.0."
	}
	$exes += $exe
}

# 3. Sign
$toSign = @($exes | Where-Object { -not (Test-SignedByUs $_) })
if ($toSign.Count -eq 0)
{
	Write-Host 'Both executables are already signed.'
}
elseif ($PSCmdlet.ShouldProcess(($toSign -join ', '), 'Sign'))
{
	$signTool = Find-SignTool
	Write-Host "Signing with $signTool. The YubiKey asks for its PIN."
	Invoke-Native $signTool (@('sign', '/sha1', $Thumbprint, '/fd', 'SHA256', '/tr', $TimestampUrl, '/td', 'SHA256') + $toSign)
	Invoke-Native $signTool (@('verify', '/pa') + $toSign)
	foreach ($exe in $toSign)
	{
		if (-not (Test-SignedByUs $exe))
		{
			throw "$exe isn't signed by $Thumbprint."
		}
	}
}

# 4. The zip files
$zips = @()
foreach ($arch in $Architectures)
{
	$stage = Join-Path $outDir $arch
	$exe = Join-Path $stage 'MetapadX.exe'
	$license = Join-Path $stage 'LICENSE.txt'

	$portable = Join-Path $outDir "MetapadX-$Tag-portable-$arch.zip"
	New-Zip $portable @($exe, (Join-Path $stage 'MetapadX.ini'), $license)

	$winget = Join-Path $outDir "MetapadX-$Tag-winget-$arch.zip"
	New-Zip $winget @($exe, $license)

	$zips += $portable, $winget
}

Write-Host ''
$rows = foreach ($zip in Get-Item $zips)
{
	[pscustomobject]@{
		File   = $zip.Name
		Size   = $zip.Length
		SHA256 = (Get-FileHash $zip.FullName -Algorithm SHA256).Hash
	}
}
$rows | Format-Table -AutoSize | Out-String | Write-Host

$unsigned = @($exes | Where-Object { -not (Test-SignedByUs $_) })
if ($unsigned.Count -gt 0)
{
	Write-Warning "Not signed: $($unsigned -join ', ')"
}

# 5. Upload
if (-not $Upload)
{
	Write-Host "The zip files are in $outDir. To replace the release's files with them, run again with -Upload."
	return
}
if ($unsigned.Count -gt 0)
{
	throw 'An executable is not signed, so nothing is uploaded.'
}
if ($PSCmdlet.ShouldProcess("release $Tag", 'Replace the zip files'))
{
	Invoke-Native gh (@('release', 'upload', $Tag, '--repo', $Repo, '--clobber') + $zips)
	Write-Host "Release $Tag has the signed zip files. Review the draft on GitHub and publish it."
}
