"""Offline geometric registration: constant body size, head center and floor contact.
No artwork is generated or repainted here. Sources stay in ArtV10.
"""
import hashlib
import json
import statistics
from pathlib import Path
from PIL import Image
import import_cartoon_v10 as legacy

OUT = legacy.ROOT / 'Assets/ArtV11'
OUT.mkdir(exist_ok=True)
manifest = {'version': 11, 'cell_size': [96, 120], 'assets': {}}


def pack(key, lanes, old_name, columns, rows, block_width):
    old = Image.open(legacy.ROOT / 'Assets/Characters/V8' / old_name).convert('RGBA')
    atlas = Image.new('RGBA', (columns * 96, rows * 120))
    cells = []
    for block_row in range(rows // 8):
        for block_col in range(columns // block_width):
            # One body height per person across ALL eight facings, including idle.
            heights = []
            for row in range(block_row * 8, (block_row + 1) * 8):
                for col in range(block_col * block_width, (block_col + 1) * block_width):
                    box = legacy.bounds(legacy.cell(old, col, row, columns, rows))
                    heights.append(box[3] - box[1])
            body_height = min(94, round(statistics.median(heights) * 1.10))
            for row in range(block_row * 8, (block_row + 1) * 8):
                for col in range(block_col * block_width, (block_col + 1) * block_width):
                    pic = lanes[col][row]
                    sprite = pic.crop(legacy.bounds(pic))
                    width = min(86, max(1, round(sprite.width * body_height / sprite.height / 1.10)))
                    sprite = sprite.resize((width, body_height), Image.Resampling.LANCZOS)
                    alpha = sprite.getchannel('A')
                    # Register the hood/head mass, not the bounding-box midpoint, which moves with arms/capes.
                    points = [(x, alpha.getpixel((x, y))) for y in range(max(1, int(body_height * .12)), max(2, int(body_height * .38))) for x in range(width) if alpha.getpixel((x, y)) > 96]
                    center = sum(x * a for x, a in points) / sum(a for _, a in points)
                    left = max(2, min(94 - width, round(47.5 - center)))
                    top = 98 - body_height
                    atlas.alpha_composite(sprite, (col * 96 + left, row * 120 + top))
                    cells.append({'row': row, 'column': col, 'foot_bottom': 98, 'body_height': body_height, 'head_center_x': round(left + center, 3), 'bounds': [left, top, left + width, 98]})
    atlas.save(OUT / (key + '.png'))
    manifest['assets'][key + '.png'] = {'columns': columns, 'rows': rows, 'cells': cells}


for key, old_name, cols, rows, block in [('hero', 'hwi-walk-v8.png', 9, 8, 9), ('npcb', 'folk-b-v8.png', 10, 16, 5)]:
    source = legacy.clean(Image.open(legacy.SOURCE / (key + '.png')))
    pack(key, legacy.silhouettes(source, cols, rows), old_name, cols, rows, block)
lanes = [[] for _ in range(10)]
for half, name in enumerate(['npca_upper', 'npca_lower']):
    pair = legacy.silhouettes(legacy.clean(Image.open(legacy.SOURCE / (name + '.png'))), 10, 8)
    for col in range(10):
        lanes[col].extend(pair[col][6 if half == 1 and face == 3 else face] for face in range(8))
pack('npca', lanes, 'folk-a-v8.png', 10, 16, 5)
# Attack frames retain their sword sweep extents. Apply the same modest vertical proportion around the fixed foot pivot.
image = Image.open(legacy.OUT / 'attack.png').convert('RGBA')
atlas = Image.new('RGBA', image.size)
for row in range(8):
    for col in range(8):
        pic = legacy.cell(image, col, row, 8, 8)
        pic = pic.resize((96, 132), Image.Resampling.LANCZOS)
        atlas.alpha_composite(pic.crop((0, 10, 96, 130)), (col * 96, row * 120))
atlas.save(OUT / 'attack.png')
manifest['assets']['attack.png'] = {'columns': 8, 'rows': 8}
manifest['assets']['journal.png'] = {'columns': 2, 'rows': 3, 'source_commit': 'a1433b7', 'source_asset': 'Assets/Journal/illustrations-v6.png'}
for name, entry in manifest['assets'].items():
    entry['sha256'] = hashlib.sha256((OUT / name).read_bytes()).hexdigest()
(OUT / 'manifest.json').write_text(json.dumps(manifest, indent=2), encoding='utf-8')
print('Registered 4 character atlases: fixed head center, constant body height, floor=98, +10% height.')
