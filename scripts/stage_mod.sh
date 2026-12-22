#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CONFIG="${CONFIG:-Debug}"
MOD="$ROOT/mod"

rm -rf "$MOD"
mkdir -p "$MOD/primext/bin" "$MOD/sdk"

# PrimeXT game directory, excluding SDK-only files moved to mod/sdk.
cp -a "$ROOT/game_dir/." "$MOD/primext/"
rm -rf "$MOD/primext/devkit" "$MOD/primext/primext.fgd"

# License and third-party notices required for staged distributions.
for doc in LICENSE NOTICE THIRD_PARTY_NOTICES.md; do
	if [ -f "$ROOT/$doc" ]; then
		cp -a "$ROOT/$doc" "$MOD/primext/"
	fi
done
if [ -d "$ROOT/LICENSES" ]; then
	mkdir -p "$MOD/primext/LICENSES"
	cp -a "$ROOT/LICENSES/." "$MOD/primext/LICENSES/"
fi

# PrimeXT client/server libraries and loader.
cp -a "$ROOT/build/$CONFIG/primext/bin/." "$MOD/primext/bin/"
for loader in primext_run primext.exe primext; do
	if [ -f "$ROOT/build/$CONFIG/$loader" ]; then
		cp -a "$ROOT/build/$CONFIG/$loader" "$MOD/"
	fi
done

# PrimeXT developer tools and SDK files.
if [ -d "$ROOT/build/$CONFIG/primext/devkit" ]; then
	cp -a "$ROOT/build/$CONFIG/primext/devkit/." "$MOD/sdk/"
fi
cp -a "$ROOT/game_dir/primext.fgd" "$MOD/sdk/"
if [ -d "$ROOT/game_dir/devkit" ]; then
	cp -a "$ROOT/game_dir/devkit/." "$MOD/sdk/"
fi

# xash3d loader and engine libraries stay in mod root.
XASH="$ROOT/xash3d/build"
if [ -f "$XASH/game_launch/xash3d" ]; then
	cp -a "$XASH/game_launch/xash3d" "$MOD/"
elif [ -f "$XASH/game_launch/xash" ]; then
	cp -a "$XASH/game_launch/xash" "$MOD/"
fi
for artifact in \
	"engine/libxash.so" \
	"engine/libxash_ded.so" \
	"ref/gl/libref_gl.so" \
	"filesystem/filesystem_stdio.so" \
	"3rdparty/mainui/libmenu.so" \
	"3rdparty/extras/extras.pk3"; do
	if [ -f "$XASH/$artifact" ]; then
		cp -a "$XASH/$artifact" "$MOD/"
	fi
done
for ref in "$XASH"/ref/*/libref*.so; do
	if [ -f "$ref" ]; then
		cp -a "$ref" "$MOD/"
	fi
done

# XashMS masterserver is a server tool, not a runtime mod/engine file.
MS_BIN="$ROOT/xash3d/masterserver/build/bin/$CONFIG/xash-ms"
if [ -f "$MS_BIN" ]; then
	cp -a "$MS_BIN" "$MOD/sdk/"
fi

echo "Staged into $MOD"
