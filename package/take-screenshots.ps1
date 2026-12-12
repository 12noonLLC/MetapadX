# Takes screenshots of Metapad X's main window with a sample text file open, for the
# Store listing and the website. CI runs it on a manual run of the Windows build
# (see BUILDING.md); it needs an interactive desktop.
#
#   .\package\take-screenshots.ps1 -Exe C:\VSIntermediate\MetapadX\artifacts\bin\MetapadX\x64\Release\MetapadX.exe -OutDir screenshots
#
# Writes to OutDir:
#   main-window.png               the window, with the editor font set to Consolas 11 pt
#   main-window-default-font.png  the window, with the default font (the system fixed font)
#   desktop.png                   the whole screen, to see what went wrong if a shot looks off
#
# It changes Metapad X's settings in HKCU\SOFTWARE\12noon\Metapad X and deletes them
# afterwards: run it only where those settings don't matter.

param(
	[Parameter(Mandatory)] [string] $Exe,
	[Parameter(Mandatory)] [string] $OutDir,
	[int] $Width = 880,
	[int] $Height = 580
)
$ErrorActionPreference = 'Stop'

Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class ShotWin {
	[StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
	[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
	[DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hwnd, int cmd);
	[DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr hwnd, IntPtr after, int x, int y, int cx, int cy, uint flags);
	[DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hwnd);
	[DllImport("dwmapi.dll")] public static extern int DwmGetWindowAttribute(IntPtr hwnd, int attr, out RECT rect, int size);
}
'@
[ShotWin]::SetProcessDPIAware() | Out-Null

$Exe = (Resolve-Path $Exe).Path
New-Item -ItemType Directory -Force $OutDir | Out-Null
$OutDir = (Resolve-Path $OutDir).Path
$regKey = 'HKCU:\SOFTWARE\12noon\Metapad X'

# The sample text: UTF-8 without a BOM, Windows line endings. (The script itself stays
# ASCII: Windows PowerShell reads a script without a BOM in the ANSI code page.)
$sampleDir = Join-Path $env:TEMP 'metapadx-screenshots'
New-Item -ItemType Directory -Force $sampleDir | Out-Null
$sample = Join-Path $sampleDir 'Garden plan.txt'
$text = @(
	"Garden plan $([char]0x2014) spring 2027"
	''
	'Order by March 1'
	'  - Tomatoes: Sungold, Cherokee Purple, San Marzano'
	'  - Basil (Genovese), parsley, chives'
	'  - Seed-starting mix and two 72-cell trays'
	''
	'Start indoors'
	"  Feb 15`tPeppers, eggplant"
	"  Mar 1`tTomatoes"
	"  Mar 15`tBasil"
	''
	'Plant outside after the last frost (about May 10)'
	''
	'Raised bed 1: tomatoes, basil'
	'Raised bed 2: peppers, onions, carrots'
	'Raised bed 3: beans, and cucumbers on the trellis'
	''
	'Forecast: https://www.weather.gov/'
) -join "`r`n"
[IO.File]::WriteAllText($sample, $text + "`r`n", (New-Object Text.UTF8Encoding $false))

# LOGFONTW for Consolas, 11 pt: Metapad X stores the height in pixels at 96 DPI.
function New-LogFont([string] $face, [int] $height) {
	$lf = New-Object byte[] 92
	[BitConverter]::GetBytes([int]$height).CopyTo($lf, 0)	# lfHeight
	[BitConverter]::GetBytes([int]400).CopyTo($lf, 16)		# lfWeight: normal
	$lf[23] = 1												# lfCharSet: DEFAULT_CHARSET
	$lf[26] = 5												# lfQuality: CLEARTYPE_QUALITY
	$lf[27] = 0x31											# lfPitchAndFamily: FIXED_PITCH | FF_MODERN
	[Text.Encoding]::Unicode.GetBytes($face).CopyTo($lf, 28)	# lfFaceName
	return ,$lf
}

function Save-Screen([string] $file) {
	$b = [Windows.Forms.Screen]::PrimaryScreen.Bounds
	$bmp = New-Object Drawing.Bitmap $b.Width, $b.Height
	$g = [Drawing.Graphics]::FromImage($bmp)
	$g.CopyFromScreen($b.Left, $b.Top, 0, 0, $bmp.Size)
	$bmp.Save($file, [Drawing.Imaging.ImageFormat]::Png)
	$g.Dispose(); $bmp.Dispose()
}

function Save-Shot([string] $file) {
	$p = Start-Process -FilePath $Exe -ArgumentList "`"$sample`"" -PassThru
	try {
		$hwnd = [IntPtr]::Zero
		for ($i = 0; $i -lt 60 -and $hwnd -eq [IntPtr]::Zero; $i++) {
			Start-Sleep -Milliseconds 500
			$p.Refresh()
			$hwnd = $p.MainWindowHandle
		}
		if ($hwnd -eq [IntPtr]::Zero) { throw 'Metapad X showed no window' }
		[ShotWin]::ShowWindow($hwnd, 1) | Out-Null								# SW_SHOWNORMAL
		[ShotWin]::SetWindowPos($hwnd, [IntPtr]::Zero, 40, 40, $Width, $Height, 0x0040) | Out-Null	# SWP_SHOWWINDOW
		[ShotWin]::SetForegroundWindow($hwnd) | Out-Null
		Start-Sleep -Seconds 2

		# The window as it's drawn, without the invisible resize borders.
		$r = New-Object ShotWin+RECT
		if ([ShotWin]::DwmGetWindowAttribute($hwnd, 9, [ref]$r, 16) -ne 0) { throw 'DWMWA_EXTENDED_FRAME_BOUNDS failed' }
		$bmp = New-Object Drawing.Bitmap ($r.Right - $r.Left), ($r.Bottom - $r.Top)
		$g = [Drawing.Graphics]::FromImage($bmp)
		$g.CopyFromScreen($r.Left, $r.Top, 0, 0, $bmp.Size)
		$bmp.Save($file, [Drawing.Imaging.ImageFormat]::Png)
		$g.Dispose(); $bmp.Dispose()
		Write-Host "$file`: $($r.Right - $r.Left) x $($r.Bottom - $r.Top)"
	} finally {
		Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
		Start-Sleep -Seconds 1
	}
}

try {
	Remove-Item $regKey -Recurse -Force -ErrorAction SilentlyContinue
	Save-Shot (Join-Path $OutDir 'main-window-default-font.png')

	New-Item $regKey -Force | Out-Null
	New-ItemProperty $regKey -Name nPrimaryFont -PropertyType DWord -Value 1 -Force | Out-Null
	New-ItemProperty $regKey -Name PrimaryFontU -PropertyType Binary -Value (New-LogFont 'Consolas' -15) -Force | Out-Null
	Save-Shot (Join-Path $OutDir 'main-window.png')
} finally {
	Save-Screen (Join-Path $OutDir 'desktop.png')
	Remove-Item $regKey -Recurse -Force -ErrorAction SilentlyContinue
}
