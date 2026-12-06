#!/bin/bash
# Compile check with the MinGW-w64 cross-compiler on Linux.
#
# The release compiler is MSVC (see BUILDING.md). This script exists so that
# compile and link errors can be caught without a Windows machine. The .exe it
# produces is not the shipping build.
#
# Usage: unix/mingw-build.sh [x86_64|i686] [unicode|ansi] [rich|lite]
# Output: obj/mingw-<arch>-<charset>-<edition>/metapad.exe
set -euo pipefail

arch=${1:-x86_64}
charset=${2:-unicode}
edition=${3:-rich}

case "$arch" in x86_64|i686) ;; *) echo "arch must be x86_64 or i686" >&2; exit 2 ;; esac
case "$charset" in
	unicode) defs=(-DUNICODE -D_UNICODE -DBUILD_METAPAD_UNICODE); entry=(-municode) ;;
	ansi)    defs=(); entry=() ;;
	*) echo "charset must be unicode or ansi" >&2; exit 2 ;;
esac
case "$edition" in
	rich) defs+=(-DUSE_RICH_EDIT) ;;
	lite) defs+=(-DNO_RICH_EDIT) ;;
	*) echo "edition must be rich or lite" >&2; exit 2 ;;
esac

root=$(cd "$(dirname "$0")/.." && pwd)
out="$root/obj/mingw-$arch-$charset-$edition"
mkdir -p "$out"

cc="$arch-w64-mingw32-gcc"
# -fcommon:        globals are defined (not just declared) in shared headers, as MSVC allows.
# -fgnu89-inline:  match MSVC's __inline semantics (an out-of-line copy is always emitted).
cflags=(-O1 -fcommon -fgnu89-inline -I"$root/include" -DNDEBUG "${defs[@]}")

objs=()
for src in "$root"/*.c; do
	obj="$out/$(basename "${src%.c}").o"
	"$cc" -c "${cflags[@]}" "$src" -o "$obj"
	objs+=("$obj")
done
"$arch-w64-mingw32-windres" -I"$root" "${defs[@]}" -DBUILD_ICON_SMALL "$root/metapad.rc" -O coff -o "$out/metapad.res.o"
"$cc" "${entry[@]}" -mwindows -o "$out/metapad.exe" "${objs[@]}" "$out/metapad.res.o" -lcomctl32 -lcomdlg32

echo "OK: $out/metapad.exe"
