"""Run from VF3 repository root with fontTools installed."""
from pathlib import Path
import ast
import re
from fontTools.ttLib import TTFont

text = Path('src/host/menu_languages.h').read_text()
rows = [re.findall(r'"(?:[^"\\]|\\.)*"', line) for line in text.splitlines() if line.startswith('  {"')]
fonts = Path('assets/fonts')
base = set(TTFont(fonts / 'BarlowCondensed-Medium.ttf').getBestCmap())
for column, name in [(5, 'JP'), (8, 'Cyr'), (10, 'SC'), (11, 'TC')]:
    wanted = {ord(c) for row in rows for c in ast.literal_eval(row[column]) if ord(c) > 32}
    for variation in ['Medium', 'SemiBold' if name == 'Cyr' else 'Bold']:
        glyphs = set(TTFont(fonts / f'NotoSans{name}-{variation}.ttf').getBestCmap())
        assert wanted <= base | glyphs, (name, variation, wanted - base - glyphs)
korean = {ord(c) for path in ['src/host/menu_ko.h', 'src/host/menu.cpp', 'src/host/main.cpp']
          for c in Path(path).read_text() if '가' <= c <= '힣'}
for variation in ['Medium', 'Bold']:
    glyphs = set(TTFont(fonts / f'VF3MenuKR-{variation}.ttf').getBestCmap())
    assert korean <= glyphs, (variation, korean - glyphs)
print(f'{len(rows)} shared rows and {len(korean)} custom Hangul glyphs covered')
