<p align="center">
  <img src="branding/github-readme-banner.png" alt="MilkyCat — original WaveCat branding" width="100%">
</p>

<p align="center">
  <strong>Classic tracking. Modern feeling.</strong>
</p>

<p align="center">
  <a href="ROADMAP.md"><img src="https://img.shields.io/badge/version-0.1.0--beta.1-CBA6F7?style=flat-square" alt="Version 0.1.0-beta.1"></a>
  <img src="https://img.shields.io/badge/macOS-89B4FA?style=flat-square" alt="macOS">
  <img src="https://img.shields.io/badge/Apple%20Silicon-arm64-89B4FA?style=flat-square" alt="Apple Silicon arm64">
  <a href="COPYING"><img src="https://img.shields.io/badge/license-GPL--3.0--or--later-A6E3A1?style=flat-square" alt="GPL-3.0-or-later"></a>
</p>

MilkyCat is a modernized, open-source music tracker for macOS on Apple
Silicon. It keeps the speed and directness of the classic FastTracker II
workflow while bringing the interface, typography and editing experience into
the present.

MilkyCat is based on [MilkyTracker](https://github.com/milkytracker/MilkyTracker)
and remains compatible with its module formats and tracker workflow.

## A closer look

<p align="center">
  <img src="docs/screenshots/main.png" alt="MilkyCat pattern editor, instrument list and sample preview" width="100%">
</p>

## Features

- **Classic tracker workflow** — pattern editing, order list, instruments and samples stay close at hand.
- **Catppuccin Mocha** — a calm, consistent dark palette with semantic accent colors.
- **Native Retina rendering** — sharp UI and pattern rendering on high-density displays.
- **Geist and JetBrains Mono** — modern interface type and a precise monospaced pattern editor.
- **Responsive desktop layout** — the workspace adapts when the window is resized.
- **Adjustable UI scaling** — 100–200 % interface scaling for different displays.
- **Smooth pattern scrolling** — playback follows the song without abrupt row jumps.
- **Dynamic sample preview** — a live waveform preview for the selected sample.
- **Modern instrument and sample editors** — focused controls for envelopes, samples and editing.
- **Native Apple Silicon** — a native arm64 macOS build.
- **Free and open source** — GPL-3.0-or-later, with upstream attribution preserved.

## Screenshots

| Sample editor | Zoomed waveform |
|:---:|:---:|
| <img src="docs/screenshots/sample-editor.png" alt="MilkyCat sample editor with a selection" width="100%"> | <img src="docs/screenshots/sample-zoom.png" alt="MilkyCat sample editor at 150% UI scale" width="100%"> |
| Sample selection and waveform overview. | The same workspace with a closer waveform view. |

## Download

The first public beta, **MilkyCat v0.1.0-beta.1**, is available now.

- [Download MilkyCat for Apple Silicon (DMG)](https://github.com/ROYRAW/milkycat/releases/download/v0.1.0-beta.1/MilkyCat-0.1.0-beta.1-macos-arm64.dmg)
- [SHA256 checksum file](https://github.com/ROYRAW/milkycat/releases/download/v0.1.0-beta.1/MilkyCat-0.1.0-beta.1-macos-arm64.dmg.sha256)
- [Release notes and all downloads](https://github.com/ROYRAW/milkycat/releases/tag/v0.1.0-beta.1)

**Requirements:** Apple Silicon (arm64). The deployment target is macOS 11.0
or newer; this beta was built and tested on macOS 27.3. Compatibility with
older macOS versions has not been verified.

The app is **ad-hoc signed and not notarized**. macOS may therefore ask for
confirmation before opening it. Do not disable Gatekeeper globally; use the
normal macOS confirmation flow.

The public source repository is [ROYRAW/milkycat](https://github.com/ROYRAW/milkycat).

## Homebrew

A dedicated Homebrew tap is planned at
[ROYRAW/homebrew-tap](https://github.com/ROYRAW/homebrew-tap). The tap is not available yet. Once the tap is published, install with:

```sh
brew tap ROYRAW/homebrew-tap
brew install --cask milkycat
```

Update with:

```sh
brew update
brew upgrade --cask milkycat
```

Uninstalling removes the application only; personal settings, autosaves and
music projects are not removed automatically.

## System requirements

- macOS on **Apple Silicon (arm64)**. Intel Macs are not supported by this release.
- **Deployment target: macOS 11.0 (Big Sur) or newer.** The build is configured
  for macOS 11.0 on Apple Silicon.
- No Homebrew installation is required to run the app itself.
- This release was built and tested on macOS 27.3 only. macOS versions between
  11.0 and 27.x are supported by the build configuration but have not been
  verified for this release.
- Building from source requires Xcode/Command Line Tools, CMake 3.14 or newer,
  and network access while CMake fetches the pinned FreeType source.

## Build from source

```sh
git clone https://github.com/ROYRAW/milkycat.git
cd milkycat

cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build -j4

open build/src/tracker/MilkyCat.app
```

The macOS build fetches and statically links FreeType 2.15.0; it has no
Homebrew runtime dependency. See [docs/FREETYPE_BUILD.md](docs/FREETYPE_BUILD.md)
for the pinned source and build details.

For a reproducible release build from a clean public-source export:

```sh
JOBS=4 ./scripts/build-macos-release.sh /tmp/milkycat-release
```

The release process, ad-hoc signing and DMG instructions are documented in
[docs/RELEASE_MACOS.md](docs/RELEASE_MACOS.md). Public-source export rules are
in [docs/PUBLIC_SOURCE_EXPORT.md](docs/PUBLIC_SOURCE_EXPORT.md).

Release packages intentionally do not contain the upstream MilkyTracker demo
songs. Load your own `.xm` or `.mod` files from the application.

## Beta status

MilkyCat is in its first public beta preparation cycle. The planned release is
**v0.1.0-beta.1**. The application is ad-hoc signed, not notarized, and not
distributed through the Mac App Store.

The project is being prepared as a clean public source release. Until the
public repository and GitHub release are available, no download is assumed to
exist.

## Roadmap

See [ROADMAP.md](ROADMAP.md) for the detailed project history and open work.
The next steps are the public beta release, the Homebrew tap and continued
polish of the tracker workflow. No release date or performance guarantee is
implied.

## Credits

MilkyCat builds on the work of the
[MilkyTracker project](https://github.com/milkytracker/MilkyTracker), originally
created by Peter “pailes” Barth, with contributions from the MilkyTracker team
and community. Original copyright notices and attribution are retained in
[AUTHORS](AUTHORS).

Typography uses Geist and JetBrains Mono under the SIL Open Font License 1.1.
FreeType is statically linked under the FreeType License; the complete source
and licenses are included in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md),
[docs/ASSETS.md](docs/ASSETS.md) and the bundled license directory.

MilkyCat/WaveCat branding is documented in
[branding/LICENSE.md](branding/LICENSE.md) and is offered under CC BY 4.0 to
the extent the project holds the necessary rights.

## License

MilkyCat is distributed under **GPL-3.0-or-later**. See [COPYING](COPYING) and
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for the application,
third-party and asset notices.

---

<p align="center">
  <img src="branding/icon-128.png" width="64" alt="WaveCat">
</p>

<p align="center">
  Made for people who love tracking.
</p>
