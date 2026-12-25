#!/usr/bin/env bash
# Build pxterrain and pxmap2mdl (utils/pxmaptools, .NET 10) into build/pxmaptools.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUTPUT="${PXMAPTOOLS_BUILD_DIR:-$ROOT/build/pxmaptools}"

if ! command -v dotnet >/dev/null 2>&1 || ! dotnet --list-sdks 2>/dev/null | grep -Eq '^10\.'; then
	echo "error: pxmaptools needs the .NET 10 SDK" >&2
	exit 1
fi

export DOTNET_CLI_TELEMETRY_OPTOUT=1
export DOTNET_NOLOGO=1

# global.json is looked up from the working directory
cd "$ROOT/utils/pxmaptools"
for project in Terrain/PxTerrain.csproj Map2Mdl/PxMap2Mdl.csproj; do
	dotnet publish "$project" -c "${PXMAPTOOLS_CONFIG:-Release}" --self-contained false -p:UseSharedCompilation=false -o "$OUTPUT"
done
echo "pxmaptools: $OUTPUT"
