#!/usr/bin/env bash
# Builds cold_start.map from the descriptions in this folder, and with "all" also the sky, the textures and the WAD.
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
PXTERRAIN="${PXTERRAIN:-$ROOT/build/pxmaptools/pxterrain}"
GAME="$ROOT/game_dir"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

if [ "${1:-}" = "all" ]; then
	"$PXTERRAIN" sky "$HERE/sky.json" "$GAME/gfx/env" cs_dusk
	"$PXTERRAIN" textures "$HERE/textures.json" "$GAME/textures" "$GAME/coldstart.wad" "$GAME/scripts/cold_start.mat"
fi
"$PXTERRAIN" heights "$HERE/terrain.json" "$TMP/heights.csv"
python3 "$HERE/make_scene.py" "$TMP/heights.csv" "$TMP/scene.map"
"$PXTERRAIN" build "$HERE/terrain.json" "$TMP/scene.map" "$HERE/../cold_start.map"
