# FreeType build for macOS

MilkyCat links FreeType statically on macOS. The source is not vendored in the
repository and no Homebrew FreeType is used.

## Source

- Version: **2.15.0**
- URL: https://download.savannah.gnu.org/releases/freetype/freetype-2.15.0.tar.xz
- SHA256: `93cd47eb719c325107f2d3cf087d06299e944c3b48a40b55537302304dea1dd5`

The CMake build fetches this exact archive into the build tree and verifies the
SHA256 before building.

## Configuration

The upstream FreeType CMake project is configured by `CMakeLists.txt` with:

- `BUILD_SHARED_LIBS=OFF`
- `FT_DISABLE_ZLIB=ON`
- `FT_DISABLE_BZIP2=ON`
- `FT_DISABLE_PNG=ON`
- `FT_DISABLE_BROTLI=ON`
- `FT_DISABLE_HARFBUZZ=ON`
- `FT_DISABLE_HVF=ON`

The build uses the host CMake toolchain, the configured macOS deployment
target, and defaults to `CMAKE_OSX_ARCHITECTURES=arm64` when no architecture is
specified. No Homebrew paths are searched on macOS.

## Licensing and source availability

FreeType is used under the FreeType License (FTL). The complete corresponding
source is the official 2.15.0 archive above; this satisfies the source
availability requirement for the static library. The build instructions are
this file and the FreeType section in `CMakeLists.txt`.

`resources/freetype/LICENSE.TXT` and `resources/freetype/FTL.TXT` are bundled
with the application under `Contents/Resources/licenses`.
