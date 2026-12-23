#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TRACY_SRC="$ROOT/external/tracy"
TRACY_PROFILER="$TRACY_SRC/profiler"
TRACY_BUILD="${TRACY_BUILD_DIR:-$ROOT/build/tracy}"
TRACY_CONFIG="${TRACY_CONFIG:-Release}"
TRACY_DEPS_PREFIX="${TRACY_DEPS_PREFIX:-$HOME/.local/opt/tracydeps/usr}"
TRACY_CPM_CACHE="${TRACY_CPM_CACHE:-$HOME/.cache/CPM}"
TRACY_NO_FILESELECTOR="${TRACY_NO_FILESELECTOR:-1}"
JOBS="${JOBS:-$(nproc)}"

if [ ! -f "$TRACY_PROFILER/CMakeLists.txt" ]; then
	echo "error: Tracy profiler source not found in external/tracy; run 'git submodule update --init external/tracy'" >&2
	exit 1
fi

for tool in cmake ninja git; do
	if ! command -v "$tool" >/dev/null 2>&1; then
		echo "error: '$tool' is required to build the Tracy profiler GUI" >&2
		exit 1
	fi
done

case "$(uname -s)" in
	Linux*)
		if [ ! -f "$TRACY_DEPS_PREFIX/include/X11/extensions/Xrandr.h" ] && [ ! -f /usr/include/X11/extensions/Xrandr.h ]; then
			echo "error: X11 development headers for GLFW are missing (Xrandr/Xinerama/Xcursor/Xi/Xxf86vm)." >&2
			echo "       Install libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libxxf86vm-dev," >&2
			echo "       or extract them into a local prefix and set TRACY_DEPS_PREFIX." >&2
			exit 1
		fi
		;;
esac

mkdir -p "$TRACY_BUILD" "$TRACY_CPM_CACHE"

cmake_args=(
	-S "$TRACY_PROFILER"
	-B "$TRACY_BUILD"
	-G Ninja
	"-DCMAKE_BUILD_TYPE=$TRACY_CONFIG"
	"-DCPM_SOURCE_CACHE=$TRACY_CPM_CACHE"
)

if [ "$(uname -s)" = "Linux" ]; then
	cmake_args+=(
		-DLEGACY=ON
		-DGLFW_BUILD_WAYLAND=OFF
		-DGLFW_BUILD_X11=ON
	)
	if [ -f "$TRACY_DEPS_PREFIX/include/X11/extensions/Xrandr.h" ]; then
		cmake_args+=(
			"-DCMAKE_PREFIX_PATH=$TRACY_DEPS_PREFIX"
			"-DCMAKE_INCLUDE_PATH=$TRACY_DEPS_PREFIX/include"
			"-DCMAKE_LIBRARY_PATH=$TRACY_DEPS_PREFIX/lib/x86_64-linux-gnu"
		)
	fi
fi

if [ "$TRACY_NO_FILESELECTOR" = "1" ]; then
	cmake_args+=(-DNO_FILESELECTOR=ON "-DCMAKE_CXX_FLAGS=-DTRACY_NO_FILESELECTOR")
else
	cmake_args+=(-DNO_FILESELECTOR=OFF)
fi

cmake "${cmake_args[@]}"
cmake --build "$TRACY_BUILD" --parallel "$JOBS"

if [ -f "$TRACY_BUILD/tracy-profiler" ]; then
	echo "Tracy profiler built: $TRACY_BUILD/tracy-profiler"
elif [ -f "$TRACY_BUILD/tracy-profiler.exe" ]; then
	echo "Tracy profiler built: $TRACY_BUILD/tracy-profiler.exe"
else
	echo "error: Tracy profiler binary not found in $TRACY_BUILD" >&2
	exit 1
fi
