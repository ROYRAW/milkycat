#!/usr/bin/env bash
#
# Generate the local Homebrew cask from the actual release DMG. The checksum is
# calculated from the file, never copied from a stale hand-written value.
#
set -euo pipefail
umask 022

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BASE_VERSION="$(sed -n 's/^project(MilkyCat VERSION \([0-9.]*\)).*/\1/p' "$ROOT/CMakeLists.txt" | head -1)"
PRERELEASE="$(sed -n 's/^set(MILKYCAT_VERSION_PRERELEASE "\(.*\)").*/\1/p' "$ROOT/CMakeLists.txt" | head -1)"
[ -n "$BASE_VERSION" ] && [ -n "$PRERELEASE" ] || {
    echo "cannot derive version from CMakeLists.txt" >&2
    exit 1
}
VERSION="$BASE_VERSION-$PRERELEASE"
DMG="$ROOT/dist/MilkyCat-${VERSION}-macos-arm64.dmg"
[ -f "$DMG" ] || {
    echo "missing release DMG: $DMG" >&2
    exit 1
}

SHA="$(shasum -a 256 "$DMG" | awk '{print $1}')"
if [ -f "$DMG.sha256" ]; then
    RECORDED="$(awk '{print $1}' "$DMG.sha256")"
    [ "$SHA" = "$RECORDED" ] || {
        echo "SHA256 mismatch between DMG and .sha256 file" >&2
        exit 1
    }
fi

mkdir -p "$ROOT/Casks"
TMP="$(mktemp "$ROOT/Casks/.milkycat.rb.XXXXXX")"
trap 'rm -f "$TMP"' EXIT HUP INT TERM
cat >"$TMP" <<CASK
cask "milkycat" do
  version "${VERSION}"
  sha256 "${SHA}"

  url "https://github.com/ROYRAW/milkycat/releases/download/v#{version}/MilkyCat-#{version}-macos-arm64.dmg"
  name "MilkyCat"
  desc "Modern FastTracker II-compatible music tracker"
  homepage "https://royraw.github.io/milkycat/"

  depends_on arch: :arm64

  app "MilkyCat.app"

  # Intentionally no zap stanza: uninstalling MilkyCat must not remove
  # personal settings, autosaves or music projects.
end
CASK
mv "$TMP" "$ROOT/Casks/milkycat.rb"
ruby -c "$ROOT/Casks/milkycat.rb"
echo "Generated $ROOT/Casks/milkycat.rb"
echo "Version: $VERSION"
echo "SHA256:  $SHA"
