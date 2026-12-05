# FreeType

MilkyCat builds FreeType 2.15.0 from the official upstream release:

- Source: https://download.savannah.gnu.org/releases/freetype/freetype-2.15.0.tar.xz
- SHA256: `93cd47eb719c325107f2d3cf087d06299e944c3b48a40b55537302304dea1dd5`
- License: FreeType License (FTL), with the alternative GNU GPL v2 option
  described in `LICENSE.TXT`.

The build uses the upstream CMake project with shared libraries and all
optional dependencies disabled. The complete corresponding FreeType source is
available from the official URL above and is not stored in this repository.

The bundled `LICENSE.TXT` and `FTL.TXT` are the copyright and license notices
for the statically linked library.
