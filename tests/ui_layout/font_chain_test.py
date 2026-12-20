from pathlib import Path
import re
import runpy

root = Path(__file__).resolve().parents[2]
asset_check = runpy.run_path(str(root / "tests/ui_font_assets_test.py"))
tables = asset_check["tables"]
has_glyph = asset_check["has_glyph"]
font_dir = root / "resources/font"
fallback = tables(font_dir / "OpenNOW-CJK.ttf")
source = (root / "app/src/localization.cpp").read_text()
literals = re.findall(r'"((?:\\.|[^"\\])*)"', source)
characters = set("".join(literals))
characters.update("OpenNOW Жї 玩家设置游戏 123.45%")
characters = sorted(character for character in characters if ord(character) > 32)
for filename in ("Nunito-Medium.ttf", "Nunito-SemiBold.ttf", "Nunito-Bold.ttf", "Nunito-ExtraBold.ttf", "IBMPlexMono-Medium.ttf"):
    base = tables(font_dir / filename)
    missing = [character for character in characters
               if not has_glyph(base, ord(character)) and not has_glyph(fallback, ord(character))]
    assert not missing, f"{filename} direct bundled fallback misses: {missing}"
    print(f"PASS {filename} + direct OpenNOW-CJK: {len(characters)} UI codepoints")

# Symbols that the sources write as \u escapes (stars, arrows, the minus sign,
# the Material check mark). The font chain of ui_theme.cpp puts OpenNOW-CJK
# first, then the Switch icon and Material fonts and last the shared Switch font,
# which switch_font.ttf stands in for.
symbols = set()
for path in sorted((root / "app/src").rglob("*.[ch]pp")):
    for short, long in re.findall(r"\\u([0-9A-Fa-f]{4})|\\U([0-9A-Fa-f]{8})", path.read_text(encoding="utf-8")):
        symbols.add(int(short or long, 16))
assert symbols, "no escaped UI symbols found in app/src"
switch_font = tables(font_dir / "switch_font.ttf")
switch_icons = tables(font_dir / "switch_icons.ttf")
material = tables(root / "resources/material/MaterialIcons-Regular.ttf")
for filename in ("Nunito-Medium.ttf", "Nunito-SemiBold.ttf", "Nunito-Bold.ttf", "Nunito-ExtraBold.ttf", "IBMPlexMono-Medium.ttf"):
    base = tables(font_dir / filename)
    for codepoint in sorted(symbols):
        name = f"U+{codepoint:04X}"
        if 0xE000 <= codepoint <= 0xF8FF:
            # A private-use glyph must come from Material Icons and no font
            # earlier in the chain may draw another glyph in its place.
            assert has_glyph(material, codepoint), f"MaterialIcons misses {name}"
            shadow = [font for font, data in ((filename, base), ("OpenNOW-CJK.ttf", fallback), ("switch_icons.ttf", switch_icons))
                      if has_glyph(data, codepoint)]
            assert not shadow, f"{name} is shadowed by {shadow} before MaterialIcons"
        else:
            assert any(has_glyph(data, codepoint) for data in (base, fallback, switch_font)), \
                f"{filename} font chain misses the escaped symbol {name}"
    print(f"PASS {filename} font chain: {len(symbols)} escaped UI symbols")
