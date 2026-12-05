#!/usr/bin/env python3
"""Generate the MilkyCat DMG background from existing branding assets.

Output is deterministic for the checked-in branding files and the version
derived from CMakeLists.txt. The 1x and @2x PNGs are combined into a Retina
multi-page TIFF for CPack/Finder.
"""
from pathlib import Path
import re
import shutil
import subprocess
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "resources" / "packaging" / "osx"
W, H = 640, 406
SCALE = 2
CRUST = (17, 17, 27)
TEXT = (205, 214, 244)
SUBTEXT = (166, 173, 200)
MUTED = (108, 112, 134)
ARROW = (88, 91, 112)


def project_version() -> str:
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    base = re.search(r"project\(\s*MilkyCat\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)", cmake)
    pre = re.search(r'set\(\s*MILKYCAT_VERSION_PRERELEASE\s+"([^"]*)"', cmake)
    if not base:
        raise SystemExit("cannot derive MilkyCat version from CMakeLists.txt")
    suffix = f"-{pre.group(1)}" if pre and pre.group(1) else ""
    return base.group(1) + suffix


def font(name: str, size: int) -> ImageFont.FreeTypeFont:
    path = ROOT / "resources" / "fonts" / name
    if not path.exists():
        raise SystemExit(f"missing font: {path}")
    return ImageFont.truetype(str(path), size)


def centered(draw: ImageDraw.ImageDraw, text: str, fnt, y: int, fill) -> None:
    width = draw.textlength(text, font=fnt)
    draw.text(((W * SCALE - width) / 2, y), text, font=fnt, fill=fill)


def render() -> Image.Image:
    im = Image.new("RGB", (W * SCALE, H * SCALE), CRUST)
    draw = ImageDraw.Draw(im)

    # The upstream horizontal brand banner is already rendered on Crust. Crop
    # the cat mark + wordmark without its baked-in tagline.
    banner = Image.open(ROOT / "branding" / "github-readme-banner.png").convert("RGB")
    logo = banner.crop((190, 70, 1240, 290))
    logo.thumbnail((310 * SCALE, 122 * SCALE), Image.Resampling.LANCZOS)
    im.paste(logo, ((W * SCALE - logo.width) // 2, 56))

    centered(draw, "Classic tracking. Modern feeling.", font("Geist-Regular.ttf", 32), 218, TEXT)

    # Subtle horizontal arrow between the Finder icons.
    ax1, ax2, ay = 590, 690, 420
    draw.line((ax1, ay, ax2, ay), fill=ARROW, width=4)
    draw.line((ax2 - 22, ay - 15, ax2, ay), fill=ARROW, width=4)
    draw.line((ax2 - 22, ay + 15, ax2, ay), fill=ARROW, width=4)

    centered(draw, "Drag MilkyCat into Applications to install.", font("Geist-Regular.ttf", 24), 668, SUBTEXT)
    centered(draw, f"v{project_version()} · macOS · Apple Silicon", font("Geist-Regular.ttf", 20), 758, MUTED)
    return im


def main() -> None:
    if shutil.which("tiffutil") is None:
        raise SystemExit("tiffutil is required to build the Retina DMG TIFF")
    OUT.mkdir(parents=True, exist_ok=True)
    im2 = render()
    im1 = im2.resize((W, H), Image.Resampling.LANCZOS)
    png1 = OUT / "MilkyCat-DMGBackground.png"
    png2 = OUT / "MilkyCat-DMGBackground@2x.png"
    tif = OUT / "MilkyCat-DMGBackground.tif"
    im1.save(png1, "PNG")
    im2.save(png2, "PNG")
    subprocess.run(["tiffutil", "-cathidpicheck", str(png1), str(png2), "-out", str(tif)], check=True)
    print(f"wrote {png1.relative_to(ROOT)}")
    print(f"wrote {png2.relative_to(ROOT)}")
    print(f"wrote {tif.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
