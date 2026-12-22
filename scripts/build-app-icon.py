import argparse
from io import BytesIO
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont, ImageStat
from PIL.JpegImagePlugin import get_sampling


root = Path(__file__).resolve().parents[1]
LOGO = root / "resources/img/opennow-logo-mark.png"
FONT = root / "resources/font/Nunito-ExtraBold.ttf"
JPEG_TARGETS = (
    root / "resources/icon/icon.jpg",
    root / "tools/opennow-forwarder-installer/icon.jpg",
)
PNG_TARGET = root / "resources/icon/icon.png"

MASTER_SIZE = 1024
ICON_SIZE = 256
LOGO_WIDTH = 800
# The icon of an NRO and of a HOME title must stay below 128 KiB.
BYTE_LIMIT = 128 * 1024
# Pillow and FreeType versions differ in single pixels, not in the picture.
MEAN_TOLERANCE = 2.0


def compose():
    size = (MASTER_SIZE, MASTER_SIZE)
    glow = Image.new("L", size, 0)
    ImageDraw.Draw(glow).ellipse((140, 60, 900, 640), fill=70)
    glow = glow.filter(ImageFilter.GaussianBlur(120))
    master = Image.composite(
        Image.new("RGB", size, (30, 110, 40)), Image.new("RGB", size, (10, 14, 12)), glow
    )

    with Image.open(LOGO) as image:
        height = round(image.height * LOGO_WIDTH / image.width)
        logo = image.convert("RGBA").resize((LOGO_WIDTH, height), Image.Resampling.LANCZOS)
    # 10 px to the left: the speed lines make the mark look off center.
    master.paste(logo, ((MASTER_SIZE - LOGO_WIDTH) // 2 - 10, 130), logo)

    draw = ImageDraw.Draw(master)
    # The basic layout engine is in every Pillow build, Raqm is not.
    font = ImageFont.truetype(str(FONT), 190, layout_engine=ImageFont.Layout.BASIC)
    left, _, right, _ = draw.textbbox((0, 0), "OpenNOW", font=font)
    position = ((MASTER_SIZE - (right - left)) // 2 - left, 660)
    draw.text(position, "OpenNOW", font=font, fill=(255, 255, 255))
    return master.resize((ICON_SIZE, ICON_SIZE), Image.Resampling.LANCZOS)


def encode(icon):
    jpeg = BytesIO()
    icon.save(jpeg, "JPEG", quality=95, subsampling=0, progressive=False)
    if jpeg.tell() >= BYTE_LIMIT:
        raise ValueError(f"The icon has {jpeg.tell()} bytes, the limit is {BYTE_LIMIT}")
    png = BytesIO()
    icon.save(png, "PNG", optimize=True)
    files = {target: jpeg.getvalue() for target in JPEG_TARGETS}
    files[PNG_TARGET] = png.getvalue()
    return files


def difference(committed, expected):
    """Returns why the committed file is not the expected one, or None."""
    if len(committed) >= BYTE_LIMIT:
        return f"{len(committed)} bytes, the limit is {BYTE_LIMIT}"
    with Image.open(BytesIO(committed)) as actual, Image.open(BytesIO(expected)) as wanted:
        for name in ("format", "size", "mode"):
            if getattr(actual, name) != getattr(wanted, name):
                return f"{name} is {getattr(actual, name)}, expected {getattr(wanted, name)}"
        if actual.format == "JPEG":
            if actual.info.get("progressive"):
                return "the JPEG is progressive, expected baseline"
            if get_sampling(actual) != 0:
                return "the JPEG has reduced colour resolution, expected 4:4:4"
        mean = ImageStat.Stat(ImageChops.difference(actual, wanted)).mean
        if max(mean) > MEAN_TOLERANCE:
            return f"the picture differs by a mean of {max(mean):.2f} per channel"
    return None


def check(files):
    failed = False
    for target, expected in files.items():
        name = target.relative_to(root).as_posix()
        reason = difference(target.read_bytes(), expected) if target.is_file() else "missing"
        print(f"FAIL {name}: {reason}" if reason else f"PASS {name}")
        failed = failed or reason is not None
    if JPEG_TARGETS[0].is_file() and JPEG_TARGETS[1].is_file():
        if JPEG_TARGETS[0].read_bytes() != JPEG_TARGETS[1].read_bytes():
            print("FAIL the app and the forwarder installer have different icons")
            failed = True
    return not failed


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Build the HOME menu icon from the bundled logo and font.")
    parser.add_argument("--check", action="store_true",
                        help="compare the committed files with a fresh render and write nothing")
    arguments = parser.parse_args()
    rendered = encode(compose())
    if arguments.check:
        raise SystemExit(0 if check(rendered) else 1)
    for path, content in rendered.items():
        path.write_bytes(content)
        print(f"Generated {path.relative_to(root).as_posix()}: {ICON_SIZE}x{ICON_SIZE}, {len(content)} bytes")
