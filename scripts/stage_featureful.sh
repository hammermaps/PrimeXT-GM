#!/usr/bin/env bash
# Copies the content from fetch_featureful_assets.sh to mod/: what the game loads to
# mod/primext, the complete package with map sources, FGD and editor icons to mod/sdk/featureful.
# Files of PrimeXT are never replaced. stage_mod.sh calls it, it can run alone too.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC="$ROOT/external/featureful-release"
MOD="${MOD:-$ROOT/mod}"

if [ ! -d "$SRC/game" ]; then
	echo "note: no featureful content, run scripts/fetch_featureful_assets.sh to get it"
	exit 0
fi
if [ ! -d "$MOD/primext" ]; then
	echo "error: $MOD/primext is missing, run stage_mod.sh first" >&2
	exit 1
fi

rm -rf "$MOD/sdk/featureful"
mkdir -p "$MOD/sdk/featureful"
cp -a "$SRC/." "$MOD/sdk/featureful/"

copied=0
kept=0
while IFS= read -r -d '' file; do
	file="${file#./}"
	case "$file" in
		# for the editor, or it describes the other game library
		*.rmf | *.rmx | *.map | *.fgd | liblist.gam | delta.lst | user.scr | default_keys.cfg) continue ;;
		CREDITS.txt) target="featureful_credits.txt" ;;
		*) target="$file" ;;
	esac
	if [ -e "$MOD/primext/$target" ]; then
		kept=$((kept + 1))
		continue
	fi
	mkdir -p "$MOD/primext/$(dirname "$target")"
	cp -a "$SRC/game/$file" "$MOD/primext/$target"
	copied=$((copied + 1))
done < <(cd "$SRC/game" && find . -type f -print0)
# Our renderer draws rain and snow itself: the sprites of the weather, wind puffs
# and light modes have no effect, so neither the files nor the keys are staged.
for sprite in effects/rain.spr effects/ripple.spr effects/snowflake.spr gas_puff_01.spr; do
	rm -f "$MOD/primext/sprites/$sprite" "$MOD/sdk/featureful/game/sprites/$sprite"
done
find "$MOD/sdk/featureful" -name '*.fgd' -print0 | xargs -0 -r python3 -I -c '
import re, sys
unused = re.compile(rb"\s*(windpuff_\w+|\w+_light_mode|(raindrop|splash|ripple|snowflake)_(sprite|width|height|life|size|min_size|max_size|rendermode|renderamt))\(")
flakes = re.compile(rb"\s*snowflake_(min|max)_size\(")
for path in sys.argv[1:]:
    with open(path, "rb") as f:
        lines = f.read().split(b"\n")
    kept, skip, opened = [], False, False
    for line in lines:
        if not skip and unused.match(line) and not flakes.match(line):
            if not line.split(b"//")[0].rstrip().endswith(b"="):
                continue
            skip, opened = True, False
            continue
        if skip:
            opened = opened or line.strip() == b"["
            if line.strip() == b"]" and opened:
                skip = False
            continue
        kept.append(line)
    with open(path, "wb") as f:
        f.write(b"\n".join(kept))
'
# Our own entities for maps of the demo, the maps stay as they are.
for additions in "$(dirname "$0")"/map_additions/*.ent; do
	map="$MOD/primext/maps/$(basename "$additions" .ent)"
	[ -f "$map.bsp" ] && python3 -I "$(dirname "$0")/entity_patch.py" "$map.bsp" "$additions" "$map.ent"
done
echo "featureful content: $copied files copied, $kept already there"
