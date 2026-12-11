#!/bin/bash
# Compile check with the MinGW-w64 cross-compiler on Linux.
#
# The release compiler is MSVC (see BUILDING.md). This script exists so that
# compile and link errors can be caught without a Windows machine. The .exe it
# produces is not the shipping build.
#
# Usage: unix/mingw-build.sh
# Output: obj/mingw/MetapadX.exe
set -euo pipefail

defs=(-DUNICODE -D_UNICODE -DBUILD_METAPAD_UNICODE)

root=$(cd "$(dirname "$0")/.." && pwd)
out="$root/obj/mingw"
mkdir -p "$out"
# The version and company macros, which MSBuild takes from Directory.Build.props.
python3 -I "$root/unix/version-macros.py" > "$out/version-macros.h"

cc=x86_64-w64-mingw32-gcc
# -fcommon:        globals are defined (not just declared) in shared headers, as MSVC allows.
# -Werror=implicit-function-declaration: a function called from another source file needs
#                  its prototype in metapad.h.
cflags=(-O1 -fcommon -Werror=implicit-function-declaration -I"$root/include" -include "$out/version-macros.h" -DNDEBUG "${defs[@]}")

objs=()
for src in "$root"/*.c; do
	obj="$out/$(basename "${src%.c}").o"
	"$cc" -c "${cflags[@]}" "$src" -o "$obj"
	objs+=("$obj")
done
python3 -I "$root/unix/strings-index.py" --check
python3 -I "$root/unix/lng-template.py" --check
# MinGW-w64's libuser32.a predates some Windows 10 exports that the Windows SDK's user32.lib has.
printf 'LIBRARY user32.dll\nEXPORTS\nSetDialogControlDpiChangeBehavior\n' > "$out/user32-win10.def"
x86_64-w64-mingw32-dlltool -d "$out/user32-win10.def" -l "$out/libuser32-win10.a"
x86_64-w64-mingw32-windres -I"$root" "${defs[@]}" --preprocessor-arg=-include --preprocessor-arg="$out/version-macros.h" "$root/metapad.rc" -O coff -o "$out/metapad.res.o"
"$cc" -municode -mwindows -o "$out/MetapadX.exe" "${objs[@]}" "$out/metapad.res.o" -lcomctl32 -lcomdlg32 -ldwmapi "$out/libuser32-win10.a"

echo "OK: $out/MetapadX.exe"
