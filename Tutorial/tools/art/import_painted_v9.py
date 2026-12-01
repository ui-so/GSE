"""Mechanical import only: crop equal cells, align to existing pose footprints and pack gutters.
Artwork is produced with image_gen; this script does not synthesize or repaint artwork.
Requires Pillow. Run from any working directory with Python + Pillow.
"""
import json
import hashlib
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'Assets/ArtV9'
SOURCE = OUT / 'Source'
MANIFEST = {'version': 9, 'cell_size': [96, 120], 'assets': {}}


def clean(image):
    image = image.convert('RGBA')
    # Some exported transparent pixels carry arbitrary RGB at alpha 1 or 2.
    # Remove only invisible alpha noise; retain antialiased painted contours.
    alpha = image.getchannel('A').point(lambda a: 0 if a < 8 else a)
    image.putalpha(alpha)
    return image


def bounds(image):
    return image.getchannel('A').point(lambda a: 255 if a > 32 else 0).getbbox()


def cell(image, column, row, columns, rows):
    return image.crop((round(column * image.width / columns), round(row * image.height / rows),
                       round((column + 1) * image.width / columns), round((row + 1) * image.height / rows)))


def characters(key, old_name, columns, rows):
    image = clean(Image.open(SOURCE / (key + '.png')))
    old = Image.open(ROOT / 'Assets/Characters/V8' / old_name).convert('RGBA')
    atlas = Image.new('RGBA', (columns * 96, rows * 120))
    measurements = []
    for row in range(rows):
        for col in range(columns):
            pic = cell(image, col, row, columns, rows)
            box = bounds(pic)
            old_box = bounds(cell(old, col, row, columns, rows))
            if not box or not old_box:
                raise ValueError((key, row, col, 'empty cell'))
            sprite = pic.crop(box)
            height = [48, 72, 50, 68][row] if key == 'monsters' else old_box[3] - old_box[1]
            # Preserve new design proportions while retaining the old movement silhouette's foot baseline.
            width = max(1, round(sprite.width * height / sprite.height))
            width = min(width, 90)
            sprite = sprite.resize((width, height), Image.Resampling.LANCZOS)
            x = round((old_box[0] + old_box[2] - width) / 2)
            x = max(2, min(94 - width, x))
            y = old_box[3] - height
            atlas.alpha_composite(sprite, (col * 96 + x, row * 120 + y))
            measurements.append({'row': row, 'column': col, 'foot_bottom': old_box[3], 'bounds': [x, y, x + width, y + height]})
    name = key + '.png'
    atlas.save(OUT / name)
    MANIFEST['assets'][name] = {'columns': columns, 'rows': rows, 'cells': measurements}


def props(key, columns, rows):
    image = clean(Image.open(SOURCE / (key + '.png')))
    atlas = Image.new('RGBA', (columns * 256, rows * 256))
    for row in range(rows):
        for col in range(columns):
            pic = cell(image, col, row, columns, rows)
            box = bounds(pic)
            if not box:
                raise ValueError((key, row, col, 'empty cell'))
            # The geometry maps to the authored object's projected bounds; transparent gutters stay outside UVs.
            sprite = pic.crop(box).resize((252, 252), Image.Resampling.LANCZOS)
            atlas.alpha_composite(sprite, (col * 256 + 2, row * 256 + 2))
    atlas.save(OUT / (key + '.png'))
    MANIFEST['assets'][key + '.png'] = {'columns': columns, 'rows': rows, 'cell_size': [256, 256]}


for args in [('hero', 'hwi-walk-v8.png', 9, 8), ('attack', 'hwi-attack-v8.png', 8, 8),
             ('npca', 'folk-a-v8.png', 10, 16), ('npcb', 'folk-b-v8.png', 10, 16),
             ('monsters', 'monsters-v8.png', 4, 4)]:
    characters(*args)
# Companion uses eight independent hovering facings; flight animation remains in the runtime.
fox = clean(Image.open(SOURCE / 'hwa.png'))
fox_atlas = Image.new('RGBA', (9 * 96, 8 * 120))
for face in range(8):
    pic = cell(fox, face % 2, face // 2, 2, 4)
    box = bounds(pic)
    sprite = pic.crop(box)
    sprite.thumbnail((66, 48), Image.Resampling.LANCZOS)
    for frame in range(9):
        fox_atlas.alpha_composite(sprite, (frame * 96 + (96 - sprite.width) // 2,
                                         face * 120 + 98 - sprite.height))
fox_atlas.save(OUT / 'hwa.png')
MANIFEST['assets']['hwa.png'] = {'columns': 9, 'rows': 8, 'hover_facings': 8}
wild = clean(Image.open(SOURCE / 'wildlife.png'))
wild_atlas = Image.new('RGBA', (384, 360))
for row, height in enumerate([64, 40, 28]):
    for frame in range(4):
        pic = cell(wild, frame, row, 4, 3)
        sprite = pic.crop(bounds(pic))
        sprite.thumbnail((90, height), Image.Resampling.LANCZOS)
        wild_atlas.alpha_composite(sprite, (frame * 96 + (96 - sprite.width) // 2, row * 120 + 98 - sprite.height))
wild_atlas.save(OUT / 'wildlife.png')
MANIFEST['assets']['wildlife.png'] = {'columns': 4, 'rows': 3}
props('buildings', 5, 3)
props('props', 6, 3)
image = clean(Image.open(SOURCE / 'tree.png'))
image = image.crop(bounds(image))
image.thumbnail((384, 384), Image.Resampling.LANCZOS)
image.save(OUT / 'tree.png')
image = Image.open(SOURCE / 'terrain.png').convert('RGBA')
for i, name in enumerate(['grass', 'paving', 'path', 'snow', 'sandstone', 'wood']):
    tile = cell(image, i % 3, i // 3, 3, 2).resize((256, 256), Image.Resampling.LANCZOS)
    tile.save(OUT / (name + '.png'))
Image.open(SOURCE / 'water.png').convert('RGBA').resize((256, 256), Image.Resampling.LANCZOS).save(OUT / 'water.png')
cave = clean(Image.open(SOURCE / 'cave.png'))
cave = cave.crop(bounds(cave))
cave.thumbnail((384, 384), Image.Resampling.LANCZOS)
cave.save(OUT / 'cave.png')
for path in OUT.glob('*.png'):
    MANIFEST['assets'].setdefault(path.name, {})['sha256'] = hashlib.sha256(path.read_bytes()).hexdigest()
MANIFEST['sources'] = {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in SOURCE.glob('*.png')}
(OUT / 'manifest.json').write_text(json.dumps(MANIFEST, indent=2), encoding='utf-8')
print('Imported', len(MANIFEST['assets']), 'painted runtime images; all character foot baselines preserved.')
