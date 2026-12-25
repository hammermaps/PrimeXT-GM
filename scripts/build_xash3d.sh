#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
XASH="$ROOT/xash3d"
DEPS="${XASHDEPS_ROOT:-$HOME/.local/opt/xashdeps}"
JOBS="${JOBS:-$(nproc)}"
BUILD_DEDICATED="${BUILD_DEDICATED:-0}"
USE_SDL3="${USE_SDL3:-1}"
# made by build_sdl3.sh, otherwise the SDL3 of the dependencies is used
SDL3_PREFIX="${SDL3_PREFIX:-$ROOT/build/sdl3/install}"

if [ -d "$DEPS/usr/lib/x86_64-linux-gnu" ]; then
	export PKG_CONFIG_SYSROOT_DIR="$DEPS"
	export PKG_CONFIG_PATH="$DEPS/usr/lib/x86_64-linux-gnu/pkgconfig:$DEPS/usr/share/pkgconfig"
	export LIBRARY_PATH="$DEPS/usr/lib/x86_64-linux-gnu"
	export LD_LIBRARY_PATH="$DEPS/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi

if [ -z "${VULKAN_SDK:-}" ] && [ -f "$DEPS/usr/include/vulkan/vulkan.h" ]; then
	export VULKAN_SDK="$DEPS/usr"
fi

cd "$XASH"
if [ ! -f 3rdparty/mainui/miniutl/.git ] && [ ! -d 3rdparty/mainui/miniutl ]; then
	git submodule update --init --recursive --depth 1
fi
if [ ! -d 3rdparty/freetype/freetype/src ] || [ ! -d 3rdparty/mainui/miniutl ]; then
	git submodule update --init --recursive --depth 1
fi

waf_args=(-8 --enable-bundled-deps --disable-werror)
if [ "$USE_SDL3" = "1" ]; then
	waf_args+=(--use-sdl3)
	if [ -f "$SDL3_PREFIX/lib/libSDL3.so" ]; then
		waf_args+=(--sdl2 "$SDL3_PREFIX")
		export LD_LIBRARY_PATH="$SDL3_PREFIX/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
	fi
fi
if [ "$BUILD_DEDICATED" = "1" ]; then
	waf_args+=(-d)
fi
python3 waf configure "${waf_args[@]}"
python3 waf build -j "$JOBS"
echo "xash3d built: $XASH/build"
