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
echo "featureful content: $copied files copied, $kept already there"
