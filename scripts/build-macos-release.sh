#!/usr/bin/env bash
#
# Reproducible MilkyCat macOS ARM64 release build. The build source is always
# a fresh public-source export; the development checkout is never used as the
# build tree. The script does not publish or create a Git repository.
#
set -euo pipefail
umask 022

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUTPUT_DIR="$ROOT/dist"
NO_DMG=0
if [ "$#" -gt 0 ] && [ "${1#-}" = "$1" ]; then
    OUTPUT_DIR="$1"
    shift
fi
for arg in "$@"; do
    case "$arg" in
        --no-dmg) NO_DMG=1 ;;
        *) echo "Unknown argument: $arg" >&2; exit 2 ;;
    esac
done

BASE_VERSION="$(sed -n 's/^project(MilkyCat VERSION \([0-9.]*\)).*/\1/p' "$ROOT/CMakeLists.txt" | head -1)"
PRERELEASE="$(sed -n 's/^set(MILKYCAT_VERSION_PRERELEASE "\(.*\)").*/\1/p' "$ROOT/CMakeLists.txt" | head -1)"
[ -n "$BASE_VERSION" ] && [ -n "$PRERELEASE" ] || { echo "cannot derive version from CMakeLists.txt" >&2; exit 1; }
BUILD_NUMBER="$(sed -n 's/^set(MILKYCAT_BUILD_NUMBER \([0-9]*\))/\1/p' "$ROOT/CMakeLists.txt" | head -1)"
[ -n "$BUILD_NUMBER" ] || { echo "cannot derive build number from CMakeLists.txt" >&2; exit 1; }
VERSION="$BASE_VERSION-$PRERELEASE"

JOBS="${JOBS:-4}"
if ! [[ "$JOBS" =~ ^[1-4]$ ]]; then
    echo "JOBS must be between 1 and 4" >&2
    exit 2
fi

die() { echo "build-macos-release: $*" >&2; exit 1; }
require() { command -v "$1" >/dev/null 2>&1 || die "required command not found: $1"; }
require cmake
require codesign
require otool
require shasum
require rsync

WORK="$(mktemp -d "${TMPDIR:-/tmp}/milkycat-release.XXXXXX")"
SOURCE="$WORK/source"
BUILD="$WORK/build"
APP="$BUILD/src/tracker/MilkyCat.app"
DMG_NAME="MilkyCat-${VERSION}-macos-arm64.dmg"
SUCCESS=0
cleanup() {
    if [ "$SUCCESS" -eq 1 ] && [ "${MILKYCAT_KEEP_RELEASE_WORK:-0}" != "1" ]; then
        rm -rf "$WORK"
    fi
}
trap cleanup EXIT HUP INT TERM

mkdir -p "$OUTPUT_DIR"
[ ! -e "$OUTPUT_DIR/$DMG_NAME" ] || die "output already exists: $OUTPUT_DIR/$DMG_NAME"

# Use the checked-in public-source exporter as the only build source.
"$ROOT/scripts/export-public-source.sh" "$SOURCE"

cmake -S "$SOURCE" -B "$BUILD" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DBUILD_DMG=ON >"$WORK/configure.log" 2>&1 || {
        echo "CMake configure failed; see $WORK/configure.log" >&2
        exit 1
    }
cmake --build "$BUILD" -j"$JOBS" >"$WORK/build.log" 2>&1 || {
    echo "Build failed; see $WORK/build.log" >&2
    exit 1
}

[ "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$APP/Contents/Info.plist")" = "0.1.0" ] || die "unexpected CFBundleShortVersionString"
[ "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleVersion' "$APP/Contents/Info.plist")" = "$BUILD_NUMBER" ] || die "unexpected CFBundleVersion"
"$BUILD/src/tools/milkycli/milkycli" --version | grep -Fq "MilkyCat $VERSION (Build $BUILD_NUMBER)" || die "CLI version mismatch"

# Ad-hoc signing only; no Developer ID or notarization is claimed.
codesign --force --deep --sign - "$APP" >"$WORK/sign.log" 2>&1
codesign --verify --deep --strict --verbose=2 "$APP" 2>>"$WORK/sign.log" || die "codesign verification failed"

if otool -L "$APP/Contents/MacOS/MilkyCat" | grep -q '/opt/homebrew'; then
    die "Homebrew runtime path found in app binary"
fi
for f in COPYING AUTHORS THIRD_PARTY_NOTICES.md LICENSE.md OFL-Geist.txt OFL-JetBrainsMono.txt FTL.TXT; do
    find "$APP/Contents/Resources/licenses" -name "$f" -print -quit | grep -q . || die "missing license in bundle: $f"
done

if [ "$NO_DMG" -eq 1 ]; then
    echo "Build completed; DMG skipped (--no-dmg). Work: $WORK"
    SUCCESS=1
    exit 0
fi

(cd "$BUILD" && cpack -G DragNDrop) >"$WORK/cpack.log" 2>&1 || {
    cat "$WORK/cpack.log" >&2
    echo "DMG generation failed. The build and staged DMG content remain in: $WORK" >&2
    echo "Use the manual commands in docs/RELEASE_MACOS.md." >&2
    exit 1
}
DMG="$BUILD/$DMG_NAME"
[ -f "$DMG" ] || die "expected DMG not found: $DMG"
cp "$DMG" "$OUTPUT_DIR/$DMG_NAME"
(cd "$OUTPUT_DIR" && shasum -a 256 "$DMG_NAME" > "$DMG_NAME.sha256")

# Verify the app signature inside the finished image, not only the build tree.
MOUNT="$(mktemp -d "$WORK/mount.XXXXXX")"
if hdiutil attach -nobrowse -readonly "$OUTPUT_DIR/$DMG_NAME" -mountpoint "$MOUNT" >"$WORK/mount.log" 2>&1; then
    codesign --verify --deep --strict "$MOUNT/MilkyCat.app" 2>>"$WORK/sign.log" || {
        hdiutil detach "$MOUNT" >/dev/null 2>&1 || true
        die "codesign verification failed inside DMG"
    }
    hdiutil detach "$MOUNT" >/dev/null 2>&1 || die "could not detach DMG"
    rmdir "$MOUNT" 2>/dev/null || true
else
    echo "Warning: DMG mount/signature check could not run; see $WORK/mount.log" >&2
fi

SUCCESS=1
echo "Built: $OUTPUT_DIR/$DMG_NAME"
echo "SHA256: $(cut -d' ' -f1 "$OUTPUT_DIR/$DMG_NAME.sha256")"
echo "SHA256 file: $OUTPUT_DIR/$DMG_NAME.sha256"
