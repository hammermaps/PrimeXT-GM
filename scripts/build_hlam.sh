#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
HLAM="$ROOT/utils/hlam"
HLAM_BUILD="${HLAM_BUILD_DIR:-$ROOT/build/hlam}"
HLAM_CONFIG="${HLAM_CONFIG:-Release}"
QT5_PREFIX="${QT5_PREFIX:-$HOME/.local/opt/qt5/usr}"
AUTOTOOLS_PREFIX="${AUTOTOOLS_PREFIX:-$HOME/.local/opt/autotools/usr}"
JOBS="${JOBS:-$(nproc)}"

# vcpkg's alsa port (Linux) needs the autotools suite. Prefer the system
# tools, but pick up the optional user-local prefix when present.
if [ -d "$AUTOTOOLS_PREFIX/bin" ]; then
	export PATH="$AUTOTOOLS_PREFIX/bin:$PATH"
fi
if [ -d "$QT5_PREFIX/lib/x86_64-linux-gnu" ]; then
	export LD_LIBRARY_PATH="$QT5_PREFIX/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi

if [ ! -f "$HLAM/vcpkg/scripts/buildsystems/vcpkg.cmake" ]; then
	git -C "$HLAM" submodule update --init --recursive
fi
if [ ! -x "$HLAM/vcpkg/vcpkg" ]; then
	if [ -f "$HLAM/vcpkg/bootstrap-vcpkg.sh" ]; then
		"$HLAM/vcpkg/bootstrap-vcpkg.sh" -disableMetrics
	else
		cmd //c "$(cygpath -w "$HLAM/vcpkg/bootstrap-vcpkg.bat")" -disableMetrics
	fi
fi

cmake_args=(
	-S "$HLAM"
	-B "$HLAM_BUILD"
	-G Ninja
	"-DCMAKE_BUILD_TYPE=$HLAM_CONFIG"
	"-DCMAKE_TOOLCHAIN_FILE=$HLAM/vcpkg/scripts/buildsystems/vcpkg.cmake"
)
if [ -d "$QT5_PREFIX" ]; then
	cmake_args+=("-DCMAKE_PREFIX_PATH=$QT5_PREFIX")
fi
if [ -d "$QT5_PREFIX/lib/x86_64-linux-gnu/cmake/Qt5" ]; then
	cmake_args+=("-DQt5_DIR=$QT5_PREFIX/lib/x86_64-linux-gnu/cmake/Qt5")
fi
if [ -n "${QT5_DIR:-}" ]; then
	cmake_args+=("-DQt5_DIR=$QT5_DIR")
fi
if [ "$(uname -s)" = "Linux" ]; then
	cmake_args+=("-DCMAKE_BUILD_RPATH=\$ORIGIN" "-DCMAKE_INSTALL_RPATH=\$ORIGIN")
fi

# Vendored map decompiler (tools/mapdecompiler, C#/.NET). Built when a .NET SDK
# is available; HLAM_MAPDECOMPILER=0 skips it, HLAM_MAPDECOMPILER=1 forces it.
HLAM_MAPDECOMPILER="${HLAM_MAPDECOMPILER:-auto}"
if [ "$HLAM_MAPDECOMPILER" = "auto" ]; then
	if command -v dotnet >/dev/null 2>&1; then
		HLAM_MAPDECOMPILER=ON
	else
		HLAM_MAPDECOMPILER=OFF
		echo "note: no dotnet SDK found, building without the map decompiler" >&2
	fi
fi
case "$HLAM_MAPDECOMPILER" in
	0|off|OFF|false) HLAM_MAPDECOMPILER=OFF ;;
	*) HLAM_MAPDECOMPILER=ON ;;
esac
cmake_args+=("-DHLAM_MAPDECOMPILER=$HLAM_MAPDECOMPILER")

# Vendored MDL tools (tools/mdldec, tools/studiomdl). studiomdl is 1998 code that
# needs 32 bit builds, so it is only enabled when the compiler can do -m32.
# HLAM_MDLTOOLS=0 skips them, HLAM_MDLTOOLS=1 forces them.
HLAM_MDLTOOLS="${HLAM_MDLTOOLS:-auto}"
if [ "$HLAM_MDLTOOLS" = "auto" ]; then
	if echo 'int main(void){return 0;}' | ${CC:-cc} -m32 -x c - -o /dev/null >/dev/null 2>&1; then
		HLAM_MDLTOOLS=ON
	else
		HLAM_MDLTOOLS=OFF
		echo "note: no 32 bit compiler support, building without the MDL tools" >&2
	fi
fi
case "$HLAM_MDLTOOLS" in
	0|off|OFF|false) HLAM_MDLTOOLS=OFF ;;
	*) HLAM_MDLTOOLS=ON ;;
esac
cmake_args+=("-DHLAM_MDLTOOLS=$HLAM_MDLTOOLS")


cmake "${cmake_args[@]}"
cmake --build "$HLAM_BUILD" --config "$HLAM_CONFIG" --parallel "$JOBS"

if [ -f "$HLAM_BUILD/hlam" ]; then
	echo "HLAM built: $HLAM_BUILD/hlam"
elif [ -f "$HLAM_BUILD/HLAM.exe" ]; then
	echo "HLAM built: $HLAM_BUILD/HLAM.exe"
else
	echo "error: HLAM binary not found in $HLAM_BUILD" >&2
	exit 1
fi
