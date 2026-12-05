cask "milkycat" do
  version "0.1.0-beta.1"
  sha256 "48ff1e12a660ce7a3baf2badafcd3916d6d01cfc23042ebfb07db5a70e3258a8"

  url "https://github.com/ROYRAW/milkycat/releases/download/v#{version}/MilkyCat-#{version}-macos-arm64.dmg"
  name "MilkyCat"
  desc "Modern FastTracker II-compatible music tracker"
  homepage "https://royraw.github.io/milkycat/"

  depends_on arch: :arm64

  app "MilkyCat.app"

  # Intentionally no zap stanza: uninstalling MilkyCat must not remove
  # personal settings, autosaves or music projects.
end
