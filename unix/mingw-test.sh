#!/bin/bash
# Builds the unit tests with the MinGW-w64 cross-compiler and runs them under Wine.
#
# Visual Studio builds and runs the same tests with Microsoft's C++ Unit Test Framework
# (tests/MetapadX.Tests.vcxproj, run in CI). This script is for Linux, where neither is
# available: it builds the tests into a console program with a stand-in for the framework's
# header (tests/shim/) and runs it with Wine.
#
# Usage: unix/mingw-test.sh [filter]
#   filter: run only the tests whose "Class::Method" name contains this text.
# Needs: x86_64-w64-mingw32-gcc/g++, and wine64 (Debian/Ubuntu package wine64).
set -euo pipefail

defs=(-DUNICODE -D_UNICODE -DBUILD_METAPAD_UNICODE)

root=$(cd "$(dirname "$0")/.." && pwd)
out="$root/obj/mingw-test"
mkdir -p "$out"
# The version and company macros, which MSBuild takes from Directory.Build.props.
python3 -I "$root/unix/version-macros.py" > "$out/version-macros.h"

cc=x86_64-w64-mingw32-gcc
cxx=x86_64-w64-mingw32-g++
# As in mingw-build.sh. -include: record metapad's message boxes instead of showing them.
cflags=(-O1 -g -fcommon -I"$root/include" -include "$out/version-macros.h" -include "$root/tests/test_hooks.h" "${defs[@]}")
cxxflags=(-O1 -g -std=c++17 -Wall -I"$root/tests/shim" -include "$out/version-macros.h" -include "$root/tests/test_hooks.h" "${defs[@]}")

objs=()
for src in "$root"/encoding.c "$root"/dpi.c "$root"/strings.c "$root"/file_utils.c "$root"/lines.c "$root"/menus.c "$root"/settings_load.c "$root"/settings_save.c "$root"/tests/stubs.c; do
	obj="$out/$(basename "${src%.c}").o"
	"$cc" -c "${cflags[@]}" "$src" -o "$obj"
	objs+=("$obj")
done
for src in "$root"/tests/*.cpp "$root"/tests/shim/runner.cpp; do
	obj="$out/$(basename "${src%.cpp}").o"
	"$cxx" -c "${cxxflags[@]}" "$src" -o "$obj"
	objs+=("$obj")
done

# MinGW-w64's libuser32.a predates some Windows 10 exports (see mingw-build.sh).
printf 'LIBRARY user32.dll\nEXPORTS\nSetDialogControlDpiChangeBehavior\n' > "$out/user32-win10.def"
x86_64-w64-mingw32-dlltool -d "$out/user32-win10.def" -l "$out/libuser32-win10.a"
x86_64-w64-mingw32-windres -I"$root/tests" "$root/tests/TestResources.rc" -O coff -o "$out/TestResources.res.o"
objs+=("$out/TestResources.res.o")
"$cxx" -municode -static -o "$out/MetapadX.Tests.exe" "${objs[@]}" -lcomctl32 -lcomdlg32 -lgdi32 "$out/libuser32-win10.a"

wine=$(command -v wine64 || command -v wine || echo /usr/lib/wine/wine64)
if [ ! -x "$wine" ]; then
	echo "Built $out/MetapadX.Tests.exe; Wine not found, so not run." >&2
	exit 0
fi
# Wine 9 crashes ("free(): invalid pointer") when the user's runtime directory is missing,
# as it is in some containers.
runtime="/run/user/$(id -u)"
if [ ! -d "$runtime" ]; then
	mkdir -p "$runtime" 2>/dev/null && chmod 700 "$runtime" || true
fi
export WINEDEBUG="${WINEDEBUG:--all}"
export WINEDLLOVERRIDES="${WINEDLLOVERRIDES:-mscoree,mshtml=}"
if [ -z "${WINEPREFIX:-}" ]; then
	export WINEPREFIX="$out/wineprefix"
	# Some tests create windows, never shown. Wine's null graphics driver lets them do that
	# without a display (with no X server, Wine cannot create windows at all). Only in this
	# private prefix: a WINEPREFIX of your own is left as it is.
	if ! grep -qs '"Graphics"="null"' "$WINEPREFIX/user.reg"; then
		"$wine" reg add 'HKCU\Software\Wine\Drivers' /v Graphics /d null /f >/dev/null
		# It takes effect when the Wine server next starts: wait for this one to stop.
		"$(command -v wineserver || echo "$(dirname "$wine")/wineserver")" -w
	fi
fi
"$wine" "$out/MetapadX.Tests.exe" "$@"
