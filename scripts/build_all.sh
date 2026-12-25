#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

bash "$SCRIPT_DIR/build_primext.sh" "$@"
if [ "$(uname -s)" = Linux ] && [ ! -e "$SCRIPT_DIR/../build/sdl3/install/lib/libSDL3.so.0" ]; then
	bash "$SCRIPT_DIR/build_sdl3.sh"
fi
bash "$SCRIPT_DIR/build_xash3d.sh"
bash "$SCRIPT_DIR/build_masterserver.sh"
bash "$SCRIPT_DIR/build_hlam.sh"
bash "$SCRIPT_DIR/build_hammertime.sh"
bash "$SCRIPT_DIR/build_pxmaptools.sh"
bash "$SCRIPT_DIR/stage_mod.sh" "$@"
