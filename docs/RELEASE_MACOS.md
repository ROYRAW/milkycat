# MilkyCat macOS release build

Release target: **v0.1.0-beta.1**, native ARM64, ad-hoc signed, not notarized.
The release uses a clean public-source export and never builds from the private
development tree.

## Automated build

```sh
JOBS=4 ./scripts/build-macos-release.sh /tmp/milkycat-release
```

The script:

1. exports a clean source tree with `scripts/export-public-source.sh`,
2. configures and builds with `-DBUILD_DMG=ON` (deployment target defaults to `11.0`),
3. verifies `CFBundleShortVersionString=0.1.0`, build `1`, CLI version
   `MilkyCat 0.1.0-beta.1 (Build 1)`,
4. ad-hoc signs the app with `codesign --force --deep --sign -`,
5. verifies the signature,
6. rejects Homebrew paths in `otool -L`,
7. checks the bundled license files,
8. creates the DMG via CPack and writes its SHA256 file.

Expected artifact:

```text
MilkyCat-0.1.0-beta.1-macos-arm64.dmg
MilkyCat-0.1.0-beta.1-macos-arm64.dmg.sha256
```

## Manual build

If CPack/`hdiutil` is blocked by the execution environment, run the same build
manually. No Gatekeeper setting is changed.

```sh
set -euo pipefail
ROOT="$PWD"   # run this from the MilkyCat repository root
EXPORT=/tmp/milkycat-public
BUILD=/tmp/milkycat-release-build
OUT=/tmp/milkycat-release

rm -rf "$EXPORT" "$BUILD" "$OUT"
mkdir -p "$OUT"
"$ROOT/scripts/export-public-source.sh" "$EXPORT"

cmake -S "$EXPORT" -B "$BUILD" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
  -DBUILD_DMG=ON
cmake --build "$BUILD" -j4

APP="$BUILD/src/tracker/MilkyCat.app"
codesign --force --deep --sign - "$APP"
codesign --verify --deep --strict --verbose=2 "$APP"
otool -L "$APP/Contents/MacOS/MilkyCat"

(cd "$BUILD" && cpack -G DragNDrop)
cp "$BUILD/MilkyCat-0.1.0-beta.1-macos-arm64.dmg" "$OUT/"
(cd "$OUT" && shasum -a 256 MilkyCat-0.1.0-beta.1-macos-arm64.dmg \
  > MilkyCat-0.1.0-beta.1-macos-arm64.dmg.sha256)

hdiutil attach -nobrowse -readonly \
  "$OUT/MilkyCat-0.1.0-beta.1-macos-arm64.dmg" \
  -mountpoint /tmp/milkycat-dmg-mount
codesign --verify --deep --strict /tmp/milkycat-dmg-mount/MilkyCat.app
hdiutil detach /tmp/milkycat-dmg-mount
```

`hdiutil` may require a normal GUI/Finder session and may fail in a sandboxed
environment. If `hdiutil create` is blocked, the CPack staging tree can instead
be packaged with `diskutil`, which also produces a valid UDIF/zlib image:

```sh
STAGE="$BUILD/_CPack_Packages/Darwin/DragNDrop/MilkyCat-0.1.0-beta.1-macos-arm64/ALL_IN_ONE"
rm -f "$STAGE/.dummy-padding-file"
diskutil image create blank --size 64m --volumeName "MilkyCat 0.1.0-beta.1" \
  --fs APFS /tmp/milkycat-rw.dmg
hdiutil attach -nobrowse -mountpoint /tmp/milkycat-mount /tmp/milkycat-rw.dmg
cp -R "$STAGE"/. /tmp/milkycat-mount/
osascript resources/packaging/osx/DMGSetup.scpt "MilkyCat 0.1.0-beta.1"
hdiutil detach /tmp/milkycat-mount
diskutil image create from /tmp/milkycat-rw.dmg \
  "$OUT/MilkyCat-0.1.0-beta.1-macos-arm64.dmg" \
  --format UDZO --volumeName "MilkyCat 0.1.0-beta.1"
```

The `osascript` step applies the Finder background and icon positions; if
Finder automation is unavailable, the DMG is still valid but uses the default
Finder layout. Validate any DMG produced this way with the same `codesign`,
`vtool` and `shasum` checks as the automated build.

## Homebrew cask

After the DMG is available in `dist/`, generate the local cask with:

```sh
scripts/generate-homebrew-cask.sh
ruby -c Casks/milkycat.rb
```

The cask is documented in [HOMEBREW_CASK.md](HOMEBREW_CASK.md). The planned
tap is `ROYRAW/homebrew-tap`; neither it nor the public GitHub release is
created by this release build.

## Signing and distribution

- Ad-hoc signing only: `codesign --sign -`.
- No Apple Developer ID and no notarization are claimed.
- Do not disable Gatekeeper globally.
- Users may need the normal macOS “Open” confirmation for an ad-hoc-signed
  app; document that rather than changing system security settings.
- Verify the DMG SHA256 before uploading or installing.

## Version contract

| Surface | Value |
|---|---|
| Release / DMG filename | `0.1.0-beta.1` |
| `CFBundleShortVersionString` | `0.1.0` |
| `CFBundleVersion` | `1` |
| About / CLI | `0.1.0-beta.1 (Build 1)` |
| Minimum macOS (deployment target) | `11.0` |
| `LSMinimumSystemVersion` | `11.0` |
| MilkyTracker upstream | `1.05.01` |

## Deployment target and tested macOS

`CMakeLists.txt` defaults `CMAKE_OSX_DEPLOYMENT_TARGET` to `11.0` on macOS.
Passing an explicit `-DCMAKE_OSX_DEPLOYMENT_TARGET=...` value overrides it.
The Mach-O `LC_BUILD_VERSION` minimum and `LSMinimumSystemVersion` both derive
from this value, so the app and CLI agree.

The release binary was built and tested on macOS 27.3. macOS versions between
11.0 and 27.x are supported by the build configuration but were not tested for
this release; no compatibility guarantee is made for them.

Verify the minimum version of the app and CLI with:

```sh
vtool -show-build MilkyCat.app/Contents/MacOS/MilkyCat
vtool -show-build bin/milkycli
otool -l MilkyCat.app/Contents/MacOS/MilkyCat | grep -A4 LC_BUILD_VERSION
```

No public release is created by these commands.
