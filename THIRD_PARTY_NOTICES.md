# Third-Party Notices

MilkyCat is based on MilkyTracker and is distributed under the GNU General
Public License, version 3 or later. The complete MilkyCat source code for a
release is made available from the corresponding public repository tag.

This file distinguishes components compiled into the macOS application,
resources shipped with it, and source-only/optional material.

## Project and compiled-in components

| Component | Version / origin | License | Where used |
|---|---|---|---|
| MilkyTracker / MilkyCat | MilkyCat 0.1.0-beta.1; upstream MilkyTracker 1.05.01 | GPL-3.0-or-later | Application code |
| MilkyPlay | MilkyTracker player library | BSD-3-Clause | Audio playback/mixing |
| FreeType | 2.15.0, https://download.savannah.gnu.org/releases/freetype/freetype-2.15.0.tar.xz | FreeType License (FTL); alternative GPLv2 option in `LICENSE.TXT` | Static font rasterizer |
| zlib | 1.2.12, macOS system library | zlib License | GZIP decompression |
| SynthPL | 2024, based on Sonant | MIT/Expat | Synth engine |
| PP20 / PowerPacker depacker | Stuart Caie / Claudio Matsuoka lineage | Public Domain (source notice) | PowerPacker modules |
| Geist | Geist Project / Vercel | SIL OFL 1.1 | UI typography |
| JetBrains Mono | JetBrains Mono Project Authors | SIL OFL 1.1 | Pattern editor |
| MilkyCat / WaveCat branding | MilkyCat project contributors, with OpenAI Codex assistance | CC BY 4.0, to the extent the project holds the necessary rights | App icon, About logo, wordmark and banner |

The macOS application links Apple system frameworks (Cocoa, CoreAudio,
CoreMIDI, CoreVideo, OpenGL, Foundation, AppKit). These are supplied by macOS
and are not redistributed inside the application bundle.

## Source-only or optional components

These are present in the source tree or optional build paths but are **not
linked into the current macOS build**:

- RtAudio, RtMidi and PortAudio — MIT-licensed upstream audio/MIDI libraries;
  used only by the corresponding optional backends.
- zziplib and lhasa — optional ZIP/LHA support; not enabled in the current
  macOS configuration. Their licenses must be reviewed and included before
  enabling those decoders in a release.
- SDL2 — optional `FORCESDL` backend; not part of the default macOS build.
- Windows MIDI helper code under `src/midi/win32` — LGPL-2.1-or-later; not
  compiled for macOS.

The removed LZX decoder (`unlzx`) is not part of the current source tree or
application.

## Bundled resources

The following resources are distributed with the app or its documentation:

- Geist and JetBrains Mono font files, under SIL OFL 1.1.
- `resources/freetype/LICENSE.TXT` and `FTL.TXT` for the statically linked
  FreeType library.
- `AUTHORS`, `COPYING`, this notice, and the full license texts under
  `Contents/Resources/licenses`.

## Asset rights and release status

- **Bitmap fonts:** The original font files are part of the upstream
  MilkyTracker repository and are listed by Debian under its blanket
  GPL-3+ file section. No separate per-file grant from the credited font
  authors (`kruze`, `idc`, `Rez et al.`) was found. They remain in the beta
  under the project’s GPL and Debian evidence; this is a documented residual
  uncertainty, not a confirmed conflicting license.
- **Manual and help:** The manual is project-maintained and the upstream
  repository plus Debian treat the documentation under GPL-3+. No explicit
  document-local notice was found. It remains in the beta on that evidence.
  `docs/TiTAN.nfo` remains excluded because its rights are undocumented.
- **MilkyCat / WaveCat branding:** Original branding assets are offered under
  CC BY 4.0 **to the extent the project holds the necessary rights**. See
  [`branding/LICENSE.md`](branding/LICENSE.md). Geist remains separately
  licensed under OFL 1.1; this does not relicense Geist font software. No
  exclusive copyright, trademark or endorsement claim is made.
  `src/tracker/MilkyCatBrandMask.h` is a derived branding asset covered by the
  same branding license.
- **Legacy graphics:** `resources/pictures` and `resources/reference` remain
  excluded from public release packages because their per-file rights are
  undocumented.
- **DMG background:** The old MilkyTracker-branded `DMGBackground*` files
  remain excluded from the public export. The new
  `MilkyCat-DMGBackground.*` files are generated from project branding and are
  covered by `branding/LICENSE.md` to the extent the project holds the rights.

The planned beta keeps the original bitmap fonts and manual/help. This notice
does not assert any permission beyond the upstream GPL and Debian evidence.
Unresolved legacy graphics remain release blockers for a public distribution
that includes them. The old DMG background is excluded from the public export;
the new generated MilkyCat background is covered by the branding license.

## Full license texts

The canonical texts are provided in the following files:

- `COPYING` — GNU GPL v3.
- `AUTHORS` — upstream copyright and attribution.
- `branding/LICENSE.md` — CC BY 4.0 branding terms.
- `resources/licenses/LICENSE-BSD-3-Clause-MilkyPlay.txt`
- `resources/licenses/LICENSE-MIT-SynthPL.txt`
- `resources/licenses/LICENSE-Zlib.txt`
- `resources/licenses/LICENSE-PublicDomain-PP20.txt`
- `resources/freetype/LICENSE.TXT` and `resources/freetype/FTL.TXT`
- `resources/fonts/OFL-Geist.txt`
- `resources/fonts/OFL-JetBrainsMono.txt`

## Source code availability

For every public binary release, the corresponding MilkyCat source code —
including build instructions and the pinned FreeType source reference — will
be available from the public repository/tag. FreeType's complete corresponding
source is the official 2.15.0 archive referenced in
[`docs/FREETYPE_BUILD.md`](docs/FREETYPE_BUILD.md); MilkyCat does not vendor
that archive.

No additional restrictions are placed on the GPL-covered application code.
