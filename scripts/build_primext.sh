#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CONFIG="${CONFIG:-Debug}"
PRESET="${PRESET:-linux-x64-debug}"
QT5_PREFIX="${QT5_PREFIX:-$HOME/.local/opt/qt5/usr}"
JOBS="${JOBS:-$(nproc)}"

cd "$ROOT"

if [ ! -x external/vcpkg/vcpkg ]; then
	./external/vcpkg/bootstrap-vcpkg.sh -disableMetrics
fi
if [ -d "$QT5_PREFIX/lib/x86_64-linux-gnu" ]; then
	export LD_LIBRARY_PATH="$QT5_PREFIX/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi

cmake_args=(
	.. -DVCPKG_FORCE_USE_SUBMODULE_DIST=ON --preset "$PRESET"
)
if [ -d "$QT5_PREFIX" ]; then
	cmake_args+=("-DCMAKE_PREFIX_PATH=$QT5_PREFIX")
fi
if [ "${ENABLE_TRACY_PROFILER:-0}" = "1" ] || [ "${ENABLE_TRACY_PROFILER:-0}" = "ON" ]; then
	cmake_args+=("-DENABLE_TRACY_PROFILER=ON")
fi

cmake -E make_directory build
cd build
cmake "${cmake_args[@]}"
cmake --build . --parallel "$JOBS"
echo "PrimeXT built: $ROOT/build/$CONFIG/primext"
