@echo off
setlocal

rem Pass the version, for example 3.26.58. Any further options (such as --noCommit or --verbose) go to msstore.
rem Pass the .msixupload FILE to msstore, not the project folder: for a MAUI project folder,
rem msstore collects only .msix files and silently uploads an empty bundle.
if "%~1"=="" (
	echo Usage: %~n0 ^<version^> [--noCommit] [--verbose]
	echo Example: %~n0 3.26.58
	exit /b 1
)

set "PACKAGE=C:\VSIntermediate\MetapadX\AppPackages\MetapadX_%~1.0_x64_arm64.msixupload"
if not exist "%PACKAGE%" (
	echo ERROR: Package not found: %PACKAGE%
	exit /b 1
)

rem You can list apps with:
rem   msstore apps list
set AppId=9NKCWH2T8JJW

rem You can list flights with:
rem   msstore flights list AppId
set FlightId=ed21d6fd-2bac-4559-a6dd-4e8f2cf381c6

echo.
echo Publishing %PACKAGE% to the DEBUG flight.
echo.
echo Pass --noCommit to keep the flight submission as a draft.
echo.
pause
msstore publish "%PACKAGE%" --appId %AppId% --flightId %FlightId% %2 %3 %4 %5

echo.
echo If you passed --noCommit, you can submit with:
echo ^> msstore flights submission publish %AppId% %FlightId%
echo.
echo You can follow certification with:
echo ^> msstore flights submission status %AppId% %FlightId%
