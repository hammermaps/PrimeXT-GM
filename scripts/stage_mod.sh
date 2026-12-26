#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CONFIG="${CONFIG:-Debug}"
for arg in "$@"; do
	case "$arg" in
		--release) CONFIG=RelWithDebInfo ;;
		--debug) CONFIG=Debug ;;
		*)
			echo "usage: $(basename "$0") [--release|--debug]" >&2
			exit 2
			;;
	esac
done
MOD="$ROOT/mod"

# Check before mod/ is wiped.
if [ ! -d "$ROOT/build/$CONFIG/primext/bin" ]; then
	echo "error: no $CONFIG build in $ROOT/build/$CONFIG; run build_primext.sh first" >&2
	exit 1
fi

# Keep a user-provided mod/valve directory (base game assets) across restaging.
VALVE_STASH=""
if [ -e "$MOD/valve" ] || [ -L "$MOD/valve" ]; then
	VALVE_STASH="$(mktemp -d "${TMPDIR:-/tmp}/primext_valve_stage.XXXXXX")"
	mv "$MOD/valve" "$VALVE_STASH/valve"
fi
restore_valve()
{
	if [ -n "$VALVE_STASH" ] && { [ -e "$VALVE_STASH/valve" ] || [ -L "$VALVE_STASH/valve" ]; }; then
		mkdir -p "$MOD"
		rm -rf "$MOD/valve"
		mv "$VALVE_STASH/valve" "$MOD/valve"
		rmdir "$VALVE_STASH" 2>/dev/null || true
		VALVE_STASH=""
	fi
}
trap restore_valve EXIT

rm -rf "$MOD"
mkdir -p "$MOD/primext/bin" "$MOD/sdk"

# PrimeXT game directory, excluding SDK-only files moved to mod/sdk.
cp -a "$ROOT/game_dir/." "$MOD/primext/"
rm -rf "$MOD/primext/devkit" "$MOD/primext/primext.fgd"

# License and third-party notices required for staged distributions.
for doc in LICENSE NOTICE THIRD_PARTY_NOTICES.md CREDITS.md; do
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
# When Tracy profiling is enabled, Windows resolves tracy-client.dll from the
# engine/application directory; keep a copy next to the loaders in mod root.
if [ -f "$ROOT/build/$CONFIG/primext/bin/tracy-client.dll" ]; then
	cp -a "$ROOT/build/$CONFIG/primext/bin/tracy-client.dll" "$MOD/"
fi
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

# SDL3 runtime for engine: from build_sdl3.sh, otherwise from ~/.local/opt/xashdeps.
DEPS="${XASHDEPS_ROOT:-$HOME/.local/opt/xashdeps}"
SDL3_PREFIX="${SDL3_PREFIX:-$ROOT/build/sdl3/install}"
if [ -e "$SDL3_PREFIX/lib/libSDL3.so.0" ]; then
	cp -a "$SDL3_PREFIX/lib/libSDL3.so.0"* "$MOD/"
elif [ -e "$DEPS/usr/lib/x86_64-linux-gnu/libSDL3.so.0" ]; then
	cp -a "$DEPS/usr/lib/x86_64-linux-gnu/libSDL3.so.0"* "$MOD/"
fi

# Vulkan renderer shaders and map data. Shaders are loaded by ref_vk through
# the game filesystem, so stage them into the active gamedir.
if [ -d "$XASH/ref/vk/shaders" ]; then
	cp -a "$XASH/ref/vk/shaders/." "$MOD/primext/"
fi
if [ -d "$ROOT/xash3d/ref/vk/data" ]; then
	cp -a "$ROOT/xash3d/ref/vk/data/." "$MOD/"
fi

# XashMS masterserver is a server tool, not a runtime mod/engine file.
MS_BIN="$ROOT/xash3d/masterserver/build/bin/$CONFIG/xash-ms"
# build_masterserver.sh only builds Debug.
[ -f "$MS_BIN" ] || MS_BIN="$ROOT/xash3d/masterserver/build/bin/Debug/xash-ms"
if [ -f "$MS_BIN" ]; then
	cp -a "$MS_BIN" "$MOD/sdk/"
fi

# HLAM (Half-Life Asset Manager) is a complete MDL viewer/editor tool from
# the utils/hlam submodule. Ship a runnable folder with its runtime libraries
# and Qt plugins instead of copying only the bare executable.
HLAM_SRC="$ROOT/utils/hlam"
HLAM_BUILD="${HLAM_BUILD_DIR:-$ROOT/build/hlam}"
QT5_PREFIX="${QT5_PREFIX:-$HOME/.local/opt/qt5/usr}"
if [ -f "$HLAM_BUILD/hlam" ]; then
	HLAM_DST="$MOD/sdk/hlam"
	mkdir -p "$HLAM_DST"
	cp -a "$HLAM_BUILD/hlam" "$HLAM_DST/hlam.bin"
	cat > "$HLAM_DST/hlam" <<'EOF'
#!/bin/sh
DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
LD_LIBRARY_PATH="$DIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export LD_LIBRARY_PATH
exec "$DIR/hlam.bin" "$@"
EOF
	chmod +x "$HLAM_DST/hlam"
	for lib in "$HLAM_BUILD"/libQt5*.so.* "$HLAM_BUILD"/libopenal.so.*; do
		if [ -f "$lib" ]; then
			cp -a "$lib" "$HLAM_DST/"
		fi
	done
	# Plugin dependencies not copied by HLAM's own post-build step.
	for pattern in "libQt5XcbQpa.so.5.*" "libQt5DBus.so.5.*"; do
		for lib in "$QT5_PREFIX"/lib/x86_64-linux-gnu/$pattern; do
			if [ -f "$lib" ]; then
				cp -a "$lib" "$HLAM_DST/"
			fi
		done
	done
	for dir in platforms imageformats xcbglintegrations platforminputcontexts generic egldeviceintegrations bearer styles; do
		if [ -d "$HLAM_BUILD/$dir" ]; then
			cp -a "$HLAM_BUILD/$dir" "$HLAM_DST/"
		fi
	done
	if command -v readelf >/dev/null 2>&1; then
		for lib in "$HLAM_DST"/lib*.so.*; do
			[ -f "$lib" ] || continue
			soname="$(readelf -d "$lib" 2>/dev/null | sed -n 's/.*(SONAME).*\[\(.*\)\].*/\1/p' | head -n 1 || true)"
			if [ -n "$soname" ] && [ ! -e "$HLAM_DST/$soname" ]; then
				ln -s "$(basename "$lib")" "$HLAM_DST/$soname"
			fi
		done
	fi
	if [ -f "$HLAM_SRC/docs/manual/HalfLifeAssetManagerManual.pdf" ]; then
		mkdir -p "$HLAM_DST/manual"
		cp -a "$HLAM_SRC/docs/manual/HalfLifeAssetManagerManual.pdf" "$HLAM_DST/manual/"
	fi
elif [ -f "$HLAM_BUILD/HLAM.exe" ]; then
	HLAM_DST="$MOD/sdk/hlam"
	mkdir -p "$HLAM_DST"
	cp -a "$HLAM_BUILD/HLAM.exe" "$HLAM_DST/"
	cp -a "$HLAM_BUILD"/*.dll "$HLAM_DST/" 2>/dev/null || true
	for dir in platforms imageformats styles bearer generic; do
		if [ -d "$HLAM_BUILD/$dir" ]; then
			cp -a "$HLAM_BUILD/$dir" "$HLAM_DST/"
		fi
	done
	if [ -f "$HLAM_SRC/docs/manual/HalfLifeAssetManagerManual.pdf" ]; then
		mkdir -p "$HLAM_DST/manual"
		cp -a "$HLAM_SRC/docs/manual/HalfLifeAssetManagerManual.pdf" "$HLAM_DST/manual/"
	fi
fi

if [ -d "$MOD/sdk/hlam" ] && [ -f "$HLAM_SRC/LICENSE.md" ]; then
	cp -a "$HLAM_SRC/LICENSE.md" "$MOD/sdk/hlam/"
fi
if [ -d "$MOD/sdk/hlam" ] && [ -f "$HLAM_SRC/README.md" ]; then
	cp -a "$HLAM_SRC/README.md" "$MOD/sdk/hlam/"
fi

# Vendored Map Decompiler (C#/.NET) shipped inside the HLAM tool folder. It is a
# separate GPL-2.0-only program, so its license files travel with it.
HLAM_MAPDECOMPILER_BUILD="$HLAM_BUILD/tools/mapdecompiler"
if [ -n "${HLAM_DST:-}" ] && [ -d "$HLAM_MAPDECOMPILER_BUILD" ]; then
	mkdir -p "$HLAM_DST/tools/mapdecompiler"
	cp -a "$HLAM_MAPDECOMPILER_BUILD"/. "$HLAM_DST/tools/mapdecompiler/"
	for asset in LICENSE Sledge_LICENSE Sledge_Formats_LICENSE PROVENANCE.md; do
		if [ -f "$HLAM_SRC/tools/mapdecompiler/$asset" ]; then
			cp -a "$HLAM_SRC/tools/mapdecompiler/$asset" "$HLAM_DST/tools/mapdecompiler/"
		fi
	done
fi

# Vendored MDL tools (DecompMDL, studiomdl): separate programs shipped inside the
# HLAM tool folder, each with its own license and provenance note.
for tool in mdldec studiomdl; do
	HLAM_TOOL_BUILD="$HLAM_BUILD/tools/$tool"
	if [ -n "${HLAM_DST:-}" ] && [ -d "$HLAM_TOOL_BUILD" ]; then
		mkdir -p "$HLAM_DST/tools/$tool"
		cp -a "$HLAM_TOOL_BUILD"/. "$HLAM_DST/tools/$tool/"
		for asset in licenses/LICENSE.HalfLifeSDK.txt PROVENANCE.md; do
			if [ -f "$HLAM_SRC/tools/$tool/$asset" ]; then
				cp -a "$HLAM_SRC/tools/$tool/$asset" "$HLAM_DST/tools/$tool/$(basename "$asset")"
			fi
		done
	fi
done

# pxterrain and pxmap2mdl (.NET 10), see scripts/build_pxmaptools.sh
PXMAPTOOLS_BUILD="${PXMAPTOOLS_BUILD_DIR:-$ROOT/build/pxmaptools}"
if [ -d "$PXMAPTOOLS_BUILD" ]; then
	mkdir -p "$MOD/sdk/pxmaptools"
	cp -a "$PXMAPTOOLS_BUILD"/. "$MOD/sdk/pxmaptools/"
else
	echo "warning: $PXMAPTOOLS_BUILD missing, pxterrain and pxmap2mdl are not staged" >&2
fi

# HammerTime map editor (external utils/hammertime dependency): publish output
# is staged at the staged game root under mod/hammertime, as requested for the
# editor, rather than under mod/sdk.
detect_hammertime_rid()
{
	case "$(uname -s)" in
		Linux*) echo "linux-x64" ;;
		MINGW*|MSYS*|CYGWIN*) echo "win-x64" ;;
		*)
			echo "error: unsupported host for HammerTime staging; set HAMMERTIME_RID=linux-x64 or win-x64" >&2
			exit 1
			;;
	esac
}

HAMMERTIME_SRC="$ROOT/utils/hammertime"
HAMMERTIME_BUILD="${HAMMERTIME_BUILD_DIR:-$ROOT/build/hammertime}"
HAMMERTIME_RID="${HAMMERTIME_RID:-$(detect_hammertime_rid)}"
HAMMERTIME_OUTPUT="$HAMMERTIME_BUILD/$HAMMERTIME_RID"
if [ -d "$HAMMERTIME_OUTPUT" ]; then
	HAMMERTIME_DST="$MOD/hammertime"
	mkdir -p "$HAMMERTIME_DST"
	cp -a "$HAMMERTIME_OUTPUT/." "$HAMMERTIME_DST/"
	if [ -f "$HAMMERTIME_DST/HammerTime.Desktop" ]; then
		cat > "$HAMMERTIME_DST/hammertime" <<'EOF'
#!/bin/sh
DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
LD_LIBRARY_PATH="$DIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export LD_LIBRARY_PATH
exec "$DIR/HammerTime.Desktop" "$@"
EOF
		chmod +x "$HAMMERTIME_DST/hammertime" "$HAMMERTIME_DST/HammerTime.Desktop"
	fi
	if [ -f "$HAMMERTIME_DST/HammerTime.Desktop.exe" ]; then
		cat > "$HAMMERTIME_DST/hammertime.cmd" <<'EOF'
@echo off
"%~dp0HammerTime.Desktop.exe" %*
EOF
	fi
	for doc in LICENSE README.md; do
		if [ -f "$HAMMERTIME_SRC/$doc" ]; then
			cp -a "$HAMMERTIME_SRC/$doc" "$HAMMERTIME_DST/"
		fi
	done
fi

# Optional Tracy profiler GUI built by scripts/build_tracy.sh.
TRACY_BUILD="${TRACY_BUILD_DIR:-$ROOT/build/tracy}"
for tracy_bin in tracy-profiler tracy-profiler.exe; do
	if [ -f "$TRACY_BUILD/$tracy_bin" ]; then
		TRACY_DST="$MOD/sdk/tracy"
		mkdir -p "$TRACY_DST"
		cp -a "$TRACY_BUILD/$tracy_bin" "$TRACY_DST/"
		if [ -f "$ROOT/external/tracy/LICENSE" ]; then
			cp -a "$ROOT/external/tracy/LICENSE" "$TRACY_DST/"
		fi
		break
	fi
done

# Optional content of halflife-featureful for tests, only if it has been downloaded.
MOD="$MOD" "$ROOT/scripts/stage_featureful.sh"

# Data of Half-Life: Opposing Force for tests, only if the game is installed.
MOD="$MOD" "$ROOT/scripts/stage_opfor.sh"

echo "Staged into $MOD"
