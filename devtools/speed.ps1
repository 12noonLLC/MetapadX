# Compares how fast two builds of Metapad X start and open files, so that a change that makes
# it slower is found before it ships. CI runs it on every push (see BUILDING.md).
#
#   pwsh devtools/speed.ps1                                  # the Release build against the last release
#   pwsh devtools/speed.ps1 -Baseline <exe> -Candidate <exe>
#
# Each scenario starts Metapad X, with a file on its command line or none, and measures:
#   - the time from creating the process until it waits for input (WaitForInputIdle): the
#     window is up and the file has loaded, and
#   - the most memory it held at once (its peak working set).
# The two builds take turns, run after run, so a busy machine slows both alike, and the
# medians are compared. A scenario that looks slower is measured again before it counts.
#
# Metapad X runs on a hidden desktop (devtools/HiddenDesktop.cs), from a copy of each exe in a
# folder of its own with a MetapadX.ini, so it uses no settings of yours and shows no window.
# Each run is ended rather than closed, so no run changes the settings the next one reads.
#
# The baseline is by default the portable edition of the last published GitHub release,
# downloaded with the GitHub CLI (gh) once into WorkDir.
#
# Exit code 1 if the candidate is slower or uses more memory in any scenario, past the
# tolerance, unless -ReportOnly.

param(
	[string] $Candidate,
	[string] $Baseline,
	[int] $Runs = 7,
	[double] $Tolerance = 0.25,		# slower by more than this fraction...
	[double] $SlackMs = 25,			# ...and by more than this many milliseconds
	[double] $SlackMB = 8,			# memory: more than Tolerance, and more than this many MB
	[string] $WorkDir = (Join-Path ([IO.Path]::GetTempPath()) 'MetapadX-speed'),
	[string] $Json,					# also write the results to this file
	[switch] $ReportOnly
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$root = Split-Path $PSScriptRoot
$platform = if ($env:PROCESSOR_ARCHITECTURE -eq 'ARM64') { 'ARM64' } else { 'x64' }
if (-not $Candidate) {
	$artifacts = ([xml](Get-Content (Join-Path $root 'Directory.Build.props') -Raw)).SelectSingleNode('/Project/PropertyGroup/ArtifactsPath').InnerText.TrimEnd('\')
	$Candidate = "$artifacts\bin\MetapadX\$platform\Release\MetapadX.exe"
}
if (-not (Test-Path $Candidate)) { throw "No candidate exe at ${Candidate}: build Release first, or pass -Candidate." }
New-Item -ItemType Directory -Force $WorkDir | Out-Null

if (-not ('HiddenDesktop' -as [type])) {
	Add-Type -Path (Join-Path $PSScriptRoot 'HiddenDesktop.cs')
}

# The last published release's portable exe, downloaded once.
function Get-ReleaseExe {
	$repo = if ($env:GITHUB_REPOSITORY) { @('--repo', $env:GITHUB_REPOSITORY) } else { @() }
	$tag = gh release list @repo --exclude-drafts --exclude-pre-releases --limit 1 --json tagName --jq '.[0].tagName'
	if ($LASTEXITCODE -or -not $tag) { throw 'Could not find the last release with gh: pass -Baseline.' }
	$folder = Join-Path $WorkDir "release-$tag"
	$exe = Join-Path $folder 'MetapadX.exe'
	if (-not (Test-Path $exe)) {
		$zip = "MetapadX-$tag-portable-$($platform.ToLower()).zip"
		gh release download $tag @repo --pattern $zip --dir $folder --clobber
		if ($LASTEXITCODE) { throw "Could not download $zip from $tag." }
		Expand-Archive (Join-Path $folder $zip) $folder -Force
	}
	return @{ Exe = $exe; Label = $tag }
}

if ($Baseline) {
	$base = @{ Exe = (Resolve-Path $Baseline).Path; Label = 'baseline' }
} else {
	$base = Get-ReleaseExe
}
$cand = @{ Exe = (Resolve-Path $Candidate).Path; Label = 'candidate' }

# Settings for a scenario, in the portable INI file (UTF-16 so that Windows keeps it Unicode).
$settings = @{
	default = ''
	wrap = "m_WordWrap=1`r`n"
}

# A copy of each exe for each group of settings, with its own MetapadX.ini (INI mode).
function New-Copy($build, $name) {
	$folder = Join-Path $WorkDir "$($build.Label -replace '[^\w.-]', '_')-$name"
	Remove-Item $folder -Recurse -Force -ErrorAction SilentlyContinue
	New-Item -ItemType Directory $folder | Out-Null
	Copy-Item $build.Exe $folder
	[IO.File]::WriteAllText((Join-Path $folder 'MetapadX.ini'), "[Options]`r`n$($settings[$name])", [Text.Encoding]::Unicode)
	return (Join-Path $folder 'MetapadX.exe')
}

# The files to open: log-like text, UTF-8 without a byte-order mark, some of it not ASCII.
$files = Join-Path $WorkDir 'files'
New-Item -ItemType Directory -Force $files | Out-Null
function New-Sample($name, $characters, $newline) {
	$path = Join-Path $files $name
	if (-not (Test-Path $path)) {
		[IO.File]::WriteAllText($path, [SampleText]::Make($characters, $newline, 1), [Text.UTF8Encoding]::new($false))
	}
	return $path
}
$oneMB = New-Sample '1mb.txt' 1MB "`r`n"
$tenMB = New-Sample '10mb.txt' 10MB "`r`n"
$tenMBLF = New-Sample '10mb-lf.txt' 10MB "`n"

$scenarios = @(
	@{ Name = 'Start, no file';               Settings = 'default'; Arguments = '' }
	@{ Name = 'Open 1 MB';                    Settings = 'default'; Arguments = "`"$oneMB`"" }
	@{ Name = 'Open 10 MB';                   Settings = 'default'; Arguments = "`"$tenMB`"" }
	@{ Name = 'Open 10 MB, Unix line ends';   Settings = 'default'; Arguments = "`"$tenMBLF`"" }
	@{ Name = 'Open 10 MB at its end (/e)';   Settings = 'default'; Arguments = "/e `"$tenMB`"" }
	@{ Name = 'Open 10 MB, word wrap';        Settings = 'wrap';    Arguments = "`"$tenMB`"" }
)

$exes = @{}
foreach ($name in $settings.Keys) {
	$exes["base-$name"] = New-Copy $base $name
	$exes["cand-$name"] = New-Copy $cand $name
}

$desktop = [HiddenDesktop]::new()

# One run: the milliseconds until Metapad X waits for input, and its peak memory in MB.
function Measure-Run($exe, $arguments) {
	$p = $desktop.Start($exe, $arguments, (Split-Path $exe))
	try {
		$ms = $p.WaitUntilReady(60000)
		if ($ms -lt 0) { throw "Metapad X didn't become ready: $exe $arguments" }
		return @{ Ms = $ms; MB = $p.PeakWorkingSet() / 1MB }
	} finally {
		$p.Dispose()
	}
}

function Get-Median($values) {
	$sorted = @($values | Sort-Object)
	$n = $sorted.Count
	if ($n % 2) { return $sorted[($n - 1) / 2] }
	return ($sorted[$n / 2 - 1] + $sorted[$n / 2]) / 2
}

# Runs a scenario: one warm-up run each (file cache, the virus scan of a new exe), then the
# builds take turns, each going first every other time.
function Measure-Scenario($scenario, $runs) {
	$b = $exes["base-$($scenario.Settings)"]
	$c = $exes["cand-$($scenario.Settings)"]
	Measure-Run $b $scenario.Arguments | Out-Null
	Measure-Run $c $scenario.Arguments | Out-Null
	$bs = @(); $cs = @()
	for ($i = 0; $i -lt $runs; $i++) {
		if ($i % 2) { $cs += Measure-Run $c $scenario.Arguments; $bs += Measure-Run $b $scenario.Arguments }
		else { $bs += Measure-Run $b $scenario.Arguments; $cs += Measure-Run $c $scenario.Arguments }
	}
	return [pscustomobject]@{
		Scenario = $scenario.Name
		BaseMs = [Math]::Round((Get-Median ($bs | ForEach-Object { $_.Ms })), 1)
		CandMs = [Math]::Round((Get-Median ($cs | ForEach-Object { $_.Ms })), 1)
		BaseMB = [Math]::Round((Get-Median ($bs | ForEach-Object { $_.MB })), 1)
		CandMB = [Math]::Round((Get-Median ($cs | ForEach-Object { $_.MB })), 1)
	}
}

function Test-Slower($r) {
	$time = $r.CandMs -gt $r.BaseMs * (1 + $Tolerance) -and $r.CandMs - $r.BaseMs -gt $SlackMs
	$memory = $r.CandMB -gt $r.BaseMB * (1 + $Tolerance) -and $r.CandMB - $r.BaseMB -gt $SlackMB
	return $time -or $memory
}

try {
	Write-Host "Baseline:  $($base.Label) ($($base.Exe))"
	Write-Host "Candidate: $($cand.Exe)"
	Write-Host "$Runs runs of each build per scenario, medians:"
	$results = foreach ($scenario in $scenarios) {
		$r = Measure-Scenario $scenario $Runs
		if (Test-Slower $r) {
			Write-Host "  $($scenario.Name) looks slower ($($r.BaseMs) ms -> $($r.CandMs) ms, $($r.BaseMB) MB -> $($r.CandMB) MB): measuring again"
			$r = Measure-Scenario $scenario ($Runs * 2)
		}
		$r | Add-Member Change ('{0:+0;-0;0}%' -f (100 * ($r.CandMs - $r.BaseMs) / $r.BaseMs))
		$r | Add-Member Slower (Test-Slower $r)
		$r
	}
} finally {
	$desktop.Dispose()
}

$results | Format-Table -AutoSize | Out-String -Width 200 | Write-Host
if ($Json) {
	[ordered]@{
		baseline = $base.Label; candidate = $cand.Exe; runs = $Runs; machine = "$env:PROCESSOR_IDENTIFIER"
		results = $results
	} | ConvertTo-Json -Depth 4 | Set-Content $Json -Encoding utf8
}
if ($env:GITHUB_ACTIONS) {
	foreach ($r in $results) {
		Write-Host "::notice title=Speed: $($r.Scenario)::$($r.CandMs) ms ($($r.Change) against $($base.Label), $($r.BaseMs) ms) | $($r.CandMB) MB ($($r.BaseMB) MB)"
	}
}

$slower = @($results | Where-Object Slower)
if ($slower) {
	foreach ($r in $slower) {
		$msg = "$($r.Scenario): $($r.BaseMs) ms -> $($r.CandMs) ms, $($r.BaseMB) MB -> $($r.CandMB) MB"
		if ($env:GITHUB_ACTIONS) { Write-Host "::error title=Slower than $($base.Label)::$msg" } else { Write-Host "Slower than $($base.Label): $msg" }
	}
	if (-not $ReportOnly) { exit 1 }
}
