#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
MS="$ROOT/xash3d/masterserver"
PRESET="${PRESET:-linux-x64-debug}"
JOBS="${JOBS:-$(nproc)}"

cd "$MS"
if [ ! -x external/vcpkg/vcpkg ]; then
	if [ ! -d external/vcpkg/scripts ]; then
		git submodule update --init external/vcpkg
	fi
	./external/vcpkg/bootstrap-vcpkg.sh -disableMetrics
fi

cmake -E make_directory build
cd build
cmake .. --preset "$PRESET"
cmake --build . --parallel "$JOBS"
echo "XashMS built: $MS/build/bin/Debug/xash-ms"
