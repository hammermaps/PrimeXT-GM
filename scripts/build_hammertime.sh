#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
HAMMERTIME="$ROOT/utils/hammertime"
HAMMERTIME_BUILD="${HAMMERTIME_BUILD_DIR:-$ROOT/build/hammertime}"
HAMMERTIME_CONFIG="${HAMMERTIME_CONFIG:-Release}"
JOBS="${JOBS:-$(nproc)}"

detect_rid()
{
	case "$(uname -s)" in
		Linux*) echo "linux-x64" ;;
		MINGW*|MSYS*|CYGWIN*) echo "win-x64" ;;
		*)
			echo "error: unsupported host for HammerTime build; set HAMMERTIME_RID=linux-x64 or win-x64" >&2
			exit 1
			;;
	esac
}

RID="${HAMMERTIME_RID:-$(detect_rid)}"
case "$RID" in
	linux-x64|win-x64) ;;
	*)
		echo "error: unsupported HammerTime RID '$RID' (supported: linux-x64, win-x64)" >&2
		exit 1
		;;
esac

PROJECT="$HAMMERTIME/HammerTime.Desktop/HammerTime.Desktop.csproj"
if [ ! -f "$PROJECT" ]; then
	echo "error: HammerTime.Desktop project not found in utils/hammertime ($PROJECT)" >&2
	exit 1
fi

if ! command -v dotnet >/dev/null 2>&1; then
	echo "error: dotnet not found; install the .NET 10 SDK to build HammerTime" >&2
	exit 1
fi
if ! dotnet --list-sdks 2>/dev/null | grep -Eq '^10\.'; then
	echo "error: HammerTime needs the .NET 10 SDK (global.json in utils/hammertime)" >&2
	exit 1
fi

OUTPUT="$HAMMERTIME_BUILD/$RID"
mkdir -p "$HAMMERTIME_BUILD"
rm -rf "$OUTPUT"

SELF_CONTAINED="false"
if [ "${HAMMERTIME_SELF_CONTAINED:-0}" = "1" ]; then
	SELF_CONTAINED="true"
fi

export DOTNET_CLI_TELEMETRY_OPTOUT=1
export DOTNET_NOLOGO=1

echo "Publishing HammerTime.Desktop ($HAMMERTIME_CONFIG, $RID, self-contained=$SELF_CONTAINED) to $OUTPUT"
dotnet publish "$PROJECT" \
	-c "$HAMMERTIME_CONFIG" \
	-r "$RID" \
	--self-contained "$SELF_CONTAINED" \
	-p:UseSharedCompilation=false \
	-o "$OUTPUT"

case "$RID" in
	win-x64) EXPECTED="$OUTPUT/HammerTime.Desktop.exe" ;;
	*) EXPECTED="$OUTPUT/HammerTime.Desktop" ;;
esac

if [ ! -f "$EXPECTED" ]; then
	echo "error: HammerTime binary not found at $EXPECTED" >&2
	exit 1
fi

echo "HammerTime built: $EXPECTED"
