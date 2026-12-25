#!/usr/bin/env bash
# Builds the SDL3 library of the engine with every driver of the desktop (X11 with
# XRandR, Wayland, PulseAudio, PipeWire, ALSA, udev, D-Bus) into build/sdl3/install.
# build_xash3d.sh and stage_mod.sh use it when it exists. SDL loads these system
# libraries at run time, so the result also starts where some of them are missing.
#
# On Debian and Ubuntu missing headers are fetched as packages and only unpacked
# below build/sdl3/deps, nothing is installed. Elsewhere install them yourself.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION=3.4.22
SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
BUILD="${SDL3_BUILD_DIR:-$ROOT/build/sdl3}"
JOBS="${JOBS:-$(nproc)}"
LIBDIR=usr/lib/x86_64-linux-gnu
PACKAGES=(libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxtst-dev
	libxkbcommon-dev libwayland-dev libwayland-bin libdecor-0-dev libegl-dev libgl-dev libgles-dev libdrm-dev libgbm-dev
	libasound2-dev libpulse-dev libpipewire-0.3-dev libudev-dev libdbus-1-dev)
# libraries that have to be in the result
REQUIRED=(libXrandr libXcursor libXfixes libXi libXss libxkbcommon libwayland-client libpulse libpipewire libasound libudev)

mkdir -p "$BUILD"
cd "$BUILD"

if [ ! -f "SDL3-$VERSION/CMakeLists.txt" ]; then
	curl -fL --retry 3 -o "SDL3-$VERSION.tar.gz" "https://github.com/libsdl-org/SDL/releases/download/release-$VERSION/SDL3-$VERSION.tar.gz"
	echo "$SHA256  SDL3-$VERSION.tar.gz" | sha256sum -c -
	tar -xzf "SDL3-$VERSION.tar.gz"
fi

args=()
if command -v apt-get >/dev/null 2>&1 && command -v dpkg-deb >/dev/null 2>&1; then
	if [ ! -f deps/.complete ]; then
		rm -rf deps packages
		mkdir -p deps packages
		mapfile -t all < <(apt-cache depends --recurse --no-recommends --no-suggests --no-conflicts --no-breaks --no-replaces --no-enhances "${PACKAGES[@]}" \
			| grep -E '^[a-z0-9]' | grep -E -- '-dev(:amd64)?$|^x11proto|^libwayland-bin$|^wayland-protocols$' | grep -vE '^(libc6|libstdc|libgcc|linux-libc)|:i386' | sort -u)
		(cd packages && apt-get download "${all[@]}")
		for package in packages/*.deb; do
			dpkg-deb -x "$package" deps
		done
		# the packages with the headers only have links to the libraries
		find "deps/$LIBDIR" -maxdepth 1 -name '*.so' -xtype l | while read -r link; do
			target="$(basename "$(readlink "$link")")"
			installed="$(ls "/$LIBDIR/${target%%.so*}.so."* 2>/dev/null | head -n 1 || true)"
			if [ -n "$installed" ]; then
				ln -sfn "$installed" "$link"
			fi
		done
		touch deps/.complete
	fi
	export PATH="$BUILD/deps/usr/bin:$PATH"
	export PKG_CONFIG_SYSROOT_DIR="$BUILD/deps"
	export PKG_CONFIG_LIBDIR="$BUILD/deps/$LIBDIR/pkgconfig:$BUILD/deps/usr/share/pkgconfig"
	export LIBRARY_PATH="$BUILD/deps/$LIBDIR"
	args+=(-DCMAKE_PREFIX_PATH="$BUILD/deps/usr" -DCMAKE_LIBRARY_ARCHITECTURE=x86_64-linux-gnu
		-DCMAKE_C_FLAGS="-isystem $BUILD/deps/usr/include")
fi

cmake -S "SDL3-$VERSION" -B out -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$BUILD/install" -DCMAKE_INSTALL_LIBDIR=lib \
	-DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_TEST_LIBRARY=OFF "${args[@]}"
cmake --build out -j "$JOBS"
cmake --install out

library="$BUILD/install/lib/libSDL3.so.0"
missing=()
for name in "${REQUIRED[@]}"; do
	grep -qa "$name[-.0-9]*\.so" "$library" || missing+=("$name")
done
if [ "${#missing[@]}" -gt 0 ]; then
	echo "error: SDL3 was built without ${missing[*]}, install the development packages and remove $BUILD/out" >&2
	exit 1
fi
cp "SDL3-$VERSION/LICENSE.txt" install/
echo "SDL3 built: $library"
