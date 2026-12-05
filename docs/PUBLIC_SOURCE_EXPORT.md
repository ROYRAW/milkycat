# Public Source Export

`scripts/export-public-source.sh` creates a clean, standalone MilkyCat source
tree for the future public repository. It reads the development tree only and
writes to a new target directory. It does not create a Git repository, copy Git
history, or modify the development checkout.

## Usage

```sh
./scripts/export-public-source.sh /tmp/milkycat-public
```

The target must not already exist. A target inside the development checkout is
rejected. The script writes into a temporary sibling first and only renames it
to the final path after validation succeeds.

## Exclusions

- `.git/`, `.freebuff/`, agent/local configuration and editor metadata
- `build/`, `dist/`, build caches, object files, archives and temporary files
- `resources/music/` including all demo XM files
- `resources/reference/`
- `docs/TiTAN.nfo`
- historical graphics under `resources/pictures/` except the functional
  `carton.ico` Windows resource and `carton.png` used by the existing CI
- old upstream DMG background images under `resources/packaging/osx/`

The new MilkyCat-generated DMG backgrounds and `DMGSetup.scpt` are included;
the old upstream `DMGBackground*` files remain excluded. The generated
background is derived from the project branding and is covered by
`branding/LICENSE.md`.

The export retains:

- the complete buildable source tree and CMake files,
- `COPYING`, `AUTHORS`, `THIRD_PARTY_NOTICES.md` and all license texts,
- `branding/` including `branding/LICENSE.md`,
- original bitmap fonts, Geist/JetBrains Mono and their OFL texts,
- the manual, FAQ/ChangeLog where present, integrated-help sources and the
  real MilkyCat screenshots used by the README,
- FreeType build/source instructions,
- the macOS release script and instructions (`scripts/build-macos-release.sh`,
  `docs/RELEASE_MACOS.md`),
- the local Homebrew cask and its generator (`Casks/milkycat.rb`,
  `scripts/generate-homebrew-cask.sh`, `docs/HOMEBREW_CASK.md`),
- the static product website under `website/` with its fonts, licenses,
  three real editor screenshots, robots/sitemap files and the GitHub Pages
  workflow (`.github/workflows/pages.yml`).

## Build validation

```sh
cmake -S /tmp/milkycat-public -B /tmp/milkycat-public-build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DBUILD_DMG=OFF
cmake --build /tmp/milkycat-public-build -j4
```

The build fetches the pinned FreeType 2.15.0 source into its build tree. No
downloaded archive or compiled library is written into the exported source.
For DMG generation, omit `-DBUILD_DMG=OFF`; a working Finder/hdiutil
environment is required.

## Reproducibility and review

The exclusion list is explicit in the script. `rsync -a` preserves file modes
and relative content; build products, Git metadata and local credentials are
excluded. The script validates required files, forbidden paths and obvious
credential patterns before accepting an export. Review the resulting tree
before creating a new public repository; the private `milkycat-dev` history
remains untouched.
