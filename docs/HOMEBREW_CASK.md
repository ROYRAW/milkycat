# Homebrew Cask preparation

The local cask is generated from the actual release DMG:

- Cask: `Casks/milkycat.rb`
- Generator: `scripts/generate-homebrew-cask.sh`
- Tap repository (planned): `ROYRAW/homebrew-tap`
- Homepage: https://royraw.github.io/milkycat/
- Release asset:
  `https://github.com/ROYRAW/milkycat/releases/download/v0.1.0-beta.1/MilkyCat-0.1.0-beta.1-macos-arm64.dmg`

The cask is Apple Silicon only (`depends_on arch: :arm64`), has no Homebrew
runtime dependencies and installs `MilkyCat.app` into Applications. It has no
`zap` stanza: uninstalling the cask removes the app but not personal settings,
autosaves or music projects.

## Generate and check

```sh
scripts/generate-homebrew-cask.sh
ruby -c Casks/milkycat.rb
```

The generator refuses to run without
`dist/MilkyCat-0.1.0-beta.1-macos-arm64.dmg` and verifies its SHA256 against
the recorded `.sha256` file. It never invents a checksum.

## Planned public tap usage

```sh
brew tap ROYRAW/homebrew-tap
brew install --cask milkycat
```

Update:

```sh
brew update
brew upgrade --cask milkycat
```

Reinstall:

```sh
brew reinstall --cask milkycat
```

Uninstall:

```sh
brew uninstall --cask milkycat
```

The uninstall command removes the application. It does not remove personal
configuration or music projects.

## Public availability

The GitHub release and `ROYRAW/homebrew-tap` do **not** exist yet. The cask is
prepared locally only. The URL above will return 404 until the public release
is published, so `brew install` and online cask audit are not yet runnable.

The app is ad-hoc signed, not Developer-ID signed or notarized. Do not disable
Gatekeeper globally; use the normal macOS confirmation flow when needed.
