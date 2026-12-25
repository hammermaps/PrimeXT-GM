#!/usr/bin/env bash
# Downloads the content of the halflife-featureful release for local tests:
# models, sounds, sprites, scripts and demo maps of the monsters and weapons.
# It belongs to other authors (see CREDITS.txt in it), so it is kept out of the repository.
# stage_featureful.sh copies it to mod/. The game libraries of the release are not unpacked.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEST="$ROOT/external/featureful-release"
TAG="featureful-2026-12-24"
URL="https://github.com/FreeSlave/halflife-featureful/releases/download/$TAG"
FILES=(
	"halflife_featureful-2026-12-24.zip 205d72cd66b388c36c264d5c4c4619692b0b5ae70343b3dc48e7e63102f21872 mod"
	"hl-featureful-editor-fgd.zip 87f60a35cf97982e97727efaf7bed5267face68ceb476c7a0666a31e862e121e editor"
)

if [ "$(cat "$DEST/release.txt" 2>/dev/null)" = "$TAG" ]; then
	echo "$TAG is already in $DEST"
	exit 0
fi

TMP="$(mktemp -d "$ROOT/external/.featureful.XXXXXX")"
trap 'rm -rf "$TMP"' EXIT
for entry in "${FILES[@]}"; do
	read -r name sum folder <<< "$entry"
	# FEATUREFUL_ZIPS: folder with files that were downloaded before
	if [ -f "${FEATUREFUL_ZIPS:-}/$name" ]; then
		cp "$FEATUREFUL_ZIPS/$name" "$TMP/$name"
	else
		curl -fL --retry 3 -o "$TMP/$name" "$URL/$name"
	fi
	echo "$sum  $TMP/$name" | sha256sum -c --quiet
	mkdir -p "$TMP/out/$folder"
	unzip -q "$TMP/$name" -x '*.dll' '*.so' -d "$TMP/out/$folder"
done
mv "$TMP/out/mod/featureful" "$TMP/out/game"
rmdir "$TMP/out/mod"
echo "$TAG" > "$TMP/out/release.txt"
rm -rf "$DEST"
mv "$TMP/out" "$DEST"
echo "$TAG unpacked to $DEST"
