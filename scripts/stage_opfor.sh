#!/usr/bin/env bash
# Copies models, sounds, sprites, maps and textures (wad) of an installed Half-Life: Opposing Force (Steam app 50) to mod/primext.
# Only files that are missing there, nothing is ever replaced. Needs the game, its data must not be committed.
# stage_mod.sh calls it. Usage: scripts/stage_opfor.sh [path to the "gearbox" folder]
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
MOD="${MOD:-$ROOT/mod}"
SRC="${1:-${OPFOR_DIR:-}}"

if [ -z "$SRC" ]; then
	for steam in "$HOME/.steam/steam" "$HOME/.steam/debian-installation" "$HOME/.local/share/Steam" \
		"$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam" "$HOME/snap/steam/common/.local/share/Steam"; do
		list="$steam/steamapps/libraryfolders.vdf"
		[ -f "$list" ] || continue
		while IFS= read -r library; do
			if [ -d "$library/steamapps/common/Half-Life/gearbox" ]; then
				SRC="$library/steamapps/common/Half-Life/gearbox"
				break 2
			fi
		done < <(sed -n 's/^[[:space:]]*"path"[[:space:]]*"\(.*\)"/\1/p' "$list")
	done
fi
if [ -z "$SRC" ] || [ ! -d "$SRC/models" ]; then
	echo "note: no Opposing Force found, its data is optional"
	exit 0
fi
if [ ! -d "$MOD/primext" ]; then
	echo "error: $MOD/primext is missing, run stage_mod.sh first" >&2
	exit 1
fi

copied=0
kept=0
while IFS= read -r -d '' file; do
	target="$file"
	case "$file" in *.WAD) target="${file,,}" ;; esac	# the tools look for small letters
	if [ -e "$MOD/primext/$target" ]; then
		kept=$((kept + 1))
		continue
	fi
	mkdir -p "$MOD/primext/$(dirname "$target")"
	cp "$SRC/$file" "$MOD/primext/$target"
	copied=$((copied + 1))
done < <(cd "$SRC" && find models sound sprites maps -type f -iregex '.*\.\(mdl\|wav\|spr\|bsp\)' -print0; find . -maxdepth 1 -type f \( -iname 'opfor.wad' -o -iname 'op4ctf.wad' -o -iname 'decals.wad' \) -printf '%P\0')
echo "Opposing Force: $copied files copied, $kept already there (from $SRC)"
