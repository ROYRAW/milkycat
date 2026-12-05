#!/usr/bin/env bash
#
# Export a clean, standalone MilkyCat source tree for the future public
# repository. This script only reads the development tree and writes to a new
# target directory. It never creates a Git repository or modifies the source.
#
set -euo pipefail
umask 022

usage() {
    echo "Usage: $0 <new-target-directory>" >&2
    exit 2
}

die() {
    echo "export-public-source: $*" >&2
    exit 1
}

[ "$#" -eq 1 ] || usage
command -v rsync >/dev/null 2>&1 || die "rsync is required"

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source_dir="$(cd "$script_dir/.." && pwd)"
target_input="$1"

# Resolve the target parent without creating anything. Reject an existing
# target and any target inside the development tree before touching the disk.
[ -n "$target_input" ] || usage
target_parent="$(cd "$(dirname "$target_input")" 2>/dev/null && pwd)" || \
    die "target parent directory does not exist"
target="$target_parent/$(basename "$target_input")"
[ ! -e "$target" ] || die "target already exists: $target"
case "$target" in
    "$source_dir"/*) die "target must not be inside the source tree" ;;
esac

tmp_target="${target}.tmp.$$"
cleanup() {
    if [ -e "$tmp_target" ]; then
        rm -rf -- "$tmp_target"
    fi
}
trap cleanup EXIT HUP INT TERM
mkdir "$tmp_target"

# rsync reads the source only. Include rules for the few legacy graphics that
# are still required by the Windows resource/CI paths; all other historical
# pictures and the demo/reference material are excluded.
rsync -a \
    --exclude='/.git/' \
    --exclude='/.freebuff/' \
    --exclude='/AGENTS.md' \
    --exclude='/build/' \
    --exclude='/build-*/' \
    --exclude='/cmake-build-*/' \
    --exclude='/.cache/' \
    --exclude='/.dsh/' \
    --exclude='/.vscode/' \
    --exclude='/.idea/' \
    --exclude='.DS_Store' \
    --exclude='*.dSYM/' \
    --exclude='*.o' \
    --exclude='*.a' \
    --exclude='*.dylib' \
    --exclude='*.so' \
    --exclude='*.log' \
    --exclude='*.tmp' \
    --exclude='*.swp' \
    --exclude='*.tar' \
    --exclude='*.tar.*' \
    --exclude='*.zip' \
    --exclude='__pycache__/' \
    --exclude='*.pyc' \
    --exclude='.env' \
    --exclude='.env.*' \
    --exclude='.netrc' \
    --exclude='.npmrc' \
    --exclude='*.pem' \
    --exclude='*.key' \
    --exclude='id_rsa*' \
    --exclude='/dist/' \
    --exclude='/resources/music/' \
    --exclude='/resources/reference/' \
    --exclude='/docs/TiTAN.nfo' \
    --exclude='/resources/packaging/osx/DMGBackground*' \
    --include='/resources/pictures/' \
    --include='/resources/pictures/carton.ico' \
    --include='/resources/pictures/carton.png' \
    --exclude='/resources/pictures/**' \
    "$source_dir/" "$tmp_target/"

# Everything below is a hard requirement for a standalone source export.
required=(
    CMakeLists.txt
    COPYING
    AUTHORS
    THIRD_PARTY_NOTICES.md
    README.md
    docs/MilkyTracker.html
    docs/ASSETS.md
    docs/FREETYPE_BUILD.md
    docs/PUBLIC_SOURCE_EXPORT.md
    docs/RELEASE_MACOS.md
    docs/HOMEBREW_CASK.md
    docs/WEBSITE_DEPLOY.md
    docs/screenshots/main.png
    docs/screenshots/sample-editor.png
    docs/screenshots/sample-zoom.png
    branding/LICENSE.md
    branding/MilkyCat.icns
    branding/icon-256.png
    resources/fonts/Geist-Regular.ttf
    resources/fonts/Geist-Medium.ttf
    resources/fonts/Geist-SemiBold.ttf
    resources/fonts/JetBrainsMono-Regular.ttf
    resources/fonts/OFL-Geist.txt
    resources/fonts/OFL-JetBrainsMono.txt
    resources/freetype/LICENSE.TXT
    resources/freetype/FTL.TXT
    resources/pictures/carton.ico
    resources/pictures/carton.png
    resources/packaging/osx/MilkyCat-DMGBackground.png
    resources/packaging/osx/MilkyCat-DMGBackground@2x.png
    resources/packaging/osx/MilkyCat-DMGBackground.tif
    resources/packaging/osx/DMGSetup.scpt
    scripts/export-public-source.sh
    scripts/build-macos-release.sh
    scripts/generate-dmg-background.py
    scripts/generate-homebrew-cask.sh
    Casks/milkycat.rb
    website/index.html
    website/styles.css
    website/script.js
    website/.nojekyll
    website/robots.txt
    website/sitemap.xml
    website/assets/favicon.png
    website/assets/icon-128.png
    website/assets/fonts/Geist-Regular.ttf
    website/assets/fonts/Geist-Medium.ttf
    website/assets/fonts/Geist-SemiBold.ttf
    website/assets/fonts/JetBrainsMono-Regular.ttf
    website/assets/fonts/OFL-Geist.txt
    website/assets/fonts/OFL-JetBrainsMono.txt
    website/assets/screenshots/pattern-editor.png
    website/assets/screenshots/instrument-editor.png
    website/assets/screenshots/sample-editor.png
    .github/workflows/pages.yml
)
for path in "${required[@]}"; do
    [ -e "$tmp_target/$path" ] || die "required file missing from export: $path"
done

# These must not leak into the public source tree.
forbidden=(
    .git
    AGENTS.md
    build
    resources/music
    resources/reference
    docs/TiTAN.nfo
    resources/packaging/osx/DMGBackground.tif
    resources/packaging/osx/DMGBackground.png
    resources/packaging/osx/DMGBackground@2x.png
)
for path in "${forbidden[@]}"; do
    [ ! -e "$tmp_target/$path" ] || die "forbidden path present in export: $path"
done

# Fail closed on obvious credential material rather than silently exporting it.
if grep -RInE --exclude='*.md' --exclude='CMakeLists.txt' \
    --exclude='*.sh' --exclude='*.html' --exclude='*.txt' \
    '(-----BEGIN [A-Z ]*PRIVATE KEY-----|sk-[A-Za-z0-9]{16,}|ghp_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]{20,}|AKIA[0-9A-Z]{16})' \
    "$tmp_target" >/dev/null 2>&1; then
    die "possible credential material found in export"
fi

# Normalize owner/group metadata and remove Finder metadata. Content and
# permissions are preserved; timestamps are intentionally not normalized.
find "$tmp_target" -name '.DS_Store' -delete
find "$tmp_target" -name '._*' -delete

mv "$tmp_target" "$target"
trap - EXIT HUP INT TERM
echo "Exported clean public source to: $target"
echo "Files: $(find "$target" -type f | wc -l | tr -d ' ')"
