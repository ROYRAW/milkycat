# MilkyCat asset inventory

Status: release cleanup. Licenses marked "unclear" are **not** assumed to be
GPL merely because a file exists in the upstream repository.

## Shipped in the macOS app bundle

| Path | Origin / use | License status |
|---|---|---|
| `branding/MilkyCat.icns` | MilkyCat app icon | CC BY 4.0 to the extent the project holds the rights; see `branding/LICENSE.md` |
| `branding/icon-256.png` | About-dialog logo | CC BY 4.0 to the extent the project holds the rights; see `branding/LICENSE.md` |
| `resources/fonts/Geist-Regular.ttf` | Geist UI font | OFL 1.1 — confirmed (`OFL-Geist.txt`) |
| `resources/fonts/Geist-Medium.ttf` | Geist UI buttons | OFL 1.1 — confirmed |
| `resources/fonts/Geist-SemiBold.ttf` | Geist headings | OFL 1.1 — confirmed |
| `resources/fonts/JetBrainsMono-Regular.ttf` | Pattern-editor font | OFL 1.1 — confirmed (`OFL-JetBrainsMono.txt`) |
| `resources/freetype/LICENSE.TXT` | FreeType dual-license notice | FTL / GPLv2 alternative — confirmed |
| `resources/freetype/FTL.TXT` | FreeType License | FTL — confirmed |
| `resources/freetype/README.md` | FreeType provenance | Project documentation |

Bitmap fonts in `resources/fonts/*.8X8` and `*.12X12` remain source assets for
the compiled Classic/UI font tables and are not shipped as separate files.
They are retained in the beta under the upstream GPL and Debian GPL-3+
evidence; no separate per-file grant from the credited font authors was
found. This is a documented residual uncertainty, not a confirmed conflicting
license.

## Shipped documentation

| Path | Origin / use | License status |
|---|---|---|
| `docs/MilkyTracker.html` | Integrated help, based on MilkyTracker Manual v1.06 | GPL-3+ evidence via upstream project and Debian; no separate document notice; retained for beta with residual uncertainty |
| `docs/ChangeLog.html` | Historical upstream changelog | GPL-3+ evidence via Debian; no separate notice |
| `docs/FAQ.html` | Upstream help/FAQ | GPL-3+ evidence via Debian; no separate notice |
| `docs/FREETYPE_BUILD.md` | MilkyCat build/source-offer instructions | Project documentation |
| `branding/LICENSE.md` | MilkyCat/WaveCat branding terms and attribution | CC BY 4.0 to the extent the project holds the rights |
| `docs/ASSETS.md` | This inventory | Project documentation |
| `AUTHORS` / `Copying.txt` / `COPYING` | Upstream attribution and GPLv3 text | GPL-3+ and upstream credits — confirmed |

## Source-only, not shipped

| Path | Origin / use | License status |
|---|---|---|
| `resources/pictures/*` | Legacy MilkyTracker graphics, fonts sources and icons | Unclear; Debian classifies the package as GPL-3+, but no per-file upstream grant — do not assume |
| `resources/reference/*` | Historic technical references and test data | Unclear; excluded from release packages |
| `docs/TiTAN.nfo` | Historic ASCII art/release notes | Unclear; excluded from release packages |
| `resources/music/*.xm` | Upstream demo songs | CC BY-NC-SA 3.0 — confirmed; excluded from installation |
| `branding/logo-*`, `logo-*`, `github-readme-banner.*`, unused icon sizes | Branding/readme variants | CC BY 4.0 to the extent the project holds the rights; not part of the app bundle |
| `src/tracker/MilkyCatBrandMask.h` | Rasterisierte Ableitung aus Branding-Icon und Wordmark | CC BY 4.0 to the extent the project holds the rights; see `branding/LICENSE.md` |
| `resources/pictures/carton.ico` | Windows resource icon | Legacy; only relevant to Win32 build |
| `resources/pictures/carton.png` | Legacy AppImage/CI icon | Legacy; not macOS release asset |

## Packaging assets

| Path | Origin / use | License status |
|---|---|---|
| `resources/packaging/osx/MilkyCat-DMGBackground.tif` | New MilkyCat DMG Retina TIFF (1x/2x pages) | CC BY 4.0 to the extent the project holds the rights; derived from branding |
| `resources/packaging/osx/MilkyCat-DMGBackground.png` | New MilkyCat DMG 1x background | CC BY 4.0 to the extent the project holds the rights |
| `resources/packaging/osx/MilkyCat-DMGBackground@2x.png` | New MilkyCat DMG 2x background | CC BY 4.0 to the extent the project holds the rights |
| `resources/packaging/osx/DMGSetup.scpt` | DMG Finder layout | Project build tooling |
| `resources/packaging/osx/DMGBackground*` | Old upstream DMG background | Excluded from public export; rights unclear; do not use |

## Release policy

- Only `branding/MilkyCat.icns`, `branding/icon-256.png`, the bundled TTF/OFL
  files and the FreeType license files are macOS app assets. The branding
  license is `branding/LICENSE.md` and is included in the license bundle.
- `resources/music`, `resources/reference`, `docs/TiTAN.nfo` and legacy
  `resources/pictures` entries are excluded from release packages.
- Bitmap fonts and the manual/help remain in the beta scope by release
  decision; their GPL/Debian evidence is documented above. Other files with
  unresolved rights may remain only as source-history material and must not
  be added to the install manifest or app bundle.
- The old upstream DMG background is excluded from the public export. The
  new MilkyCat DMG background is generated from branding assets by
  `scripts/generate-dmg-background.py` and wired through CPack.

## Known license questions

- MilkyCat/WaveCat branding: CC BY 4.0 only to the extent the project holds
  the rights; no exclusive copyright or trademark claim.
- Bitmap fonts: upstream GPL/Debian evidence retained, but no separate grant
  from the credited font authors; residual uncertainty.
- Legacy `resources/pictures`: per-file rights remain unresolved; exclude.
- Old upstream DMG background: excluded; replaced by generated MilkyCat
  background.
- Manual/FAQ/ChangeLog: upstream GPL/Debian evidence retained; no separate
  document notice; residual uncertainty.
- Demo songs: CC BY-NC-SA 3.0 permits noncommercial redistribution only.
