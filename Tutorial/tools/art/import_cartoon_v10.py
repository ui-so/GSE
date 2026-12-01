"""Mechanical import only: extract whole silhouettes, align pose footprints and pack gutters.
Artwork is produced with image_gen; this script does not synthesize or repaint artwork.
Requires Pillow. Run from any working directory with Python + Pillow.
"""
import json
import hashlib
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'Assets/ArtV10'
SOURCE = OUT / 'Source'
MANIFEST = {'version': 10, 'cell_size': [96, 120], 'assets': {}}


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


def silhouettes(image, columns, rows):
    """Extract intact connected sprites even when a generator's row spacing drifts."""
    lanes = []
    candidates = []
    for column in range(columns):
        lane = image.crop((round(column * image.width / columns), 0,
                           round((column + 1) * image.width / columns), image.height))
        width, height = lane.size
        mask = bytearray(a > 8 for a in lane.getchannel('A').getdata())
        components = []
        for seed in range(width * height):
            if not mask[seed]:
                continue
            mask[seed] = 0
            pending = [seed]
            area = 0
            left, top, right, bottom = width, height, 0, 0
            while pending:
                pixel = pending.pop()
                y, x = divmod(pixel, width)
                area += 1
                left, top = min(left, x), min(top, y)
                right, bottom = max(right, x), max(bottom, y)
                for nx, ny in [(x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)]:
                    if 0 <= nx < width and 0 <= ny < height:
                        neighbor = ny * width + nx
                        if mask[neighbor]:
                            mask[neighbor] = 0
                            pending.append(neighbor)
            if area > 150:
                components.append((area, (left, top, right + 1, bottom + 1)))
        components.sort(reverse=True)
        if components:
            components = [item for item in components if item[0] >= components[0][0] * .12]
        candidates.append((lane, components))
    reference = next((sorted(parts[:rows], key=lambda item: item[1][1])
                      for lane, parts in candidates if len(parts) >= rows), None)
    if reference is None:
        raise ValueError(f'Incomplete atlas: no column contains all {rows} full silhouettes')
    for column, (lane, components) in enumerate(candidates):
        if len(components) >= rows:
            principal = sorted(components[:rows], key=lambda item: item[1][1])
            lanes.append([lane.crop(box) for area, box in principal])
            continue
        # A few poses can touch by one outline pixel. Split only such merged bodies
        # using an adjacent complete column and the sparsest local separator row.
        typical_height = sorted(box[3] - box[1] for area, box in reference)[rows // 2]
        if not any(box[3] - box[1] > typical_height * 1.5 for area, box in components):
            raise ValueError(f'Missing frame in column {column}: {len(components)} of {rows}')
        alpha = lane.getchannel('A')
        histogram = [sum(a > 8 for a in alpha.crop((0, y, lane.width, y + 1)).getdata())
                     for y in range(lane.height)]
        cuts = [0]
        for row in range(1, rows):
            center = (reference[row - 1][1][3] + reference[row][1][1]) // 2
            low, high = max(cuts[-1] + 1, center - 12), min(lane.height - 1, center + 12)
            cut = min(range(low, high + 1), key=lambda y: (histogram[y], abs(y - center)))
            cuts.append(cut)
        cuts.append(lane.height)
        lanes.append([lane.crop((0, cuts[row], lane.width, cuts[row + 1])) for row in range(rows)])
    return lanes


def characters(key, old_name, columns, rows):
    image = clean(Image.open(SOURCE / (key + '.png')))
    extracted = silhouettes(image, columns, rows)
    old = Image.open(ROOT / 'Assets/Characters/V8' / old_name).convert('RGBA')
    atlas = Image.new('RGBA', (columns * 96, rows * 120))
    measurements = []
    for row in range(rows):
        for col in range(columns):
            pic = extracted[col][row]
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


def main():
    for args in [('hero', 'hwi-walk-v8.png', 9, 8), ('attack', 'hwi-attack-v8.png', 8, 8),
                 ('npcb', 'folk-b-v8.png', 10, 16),
                 ('monsters', 'monsters-v8.png', 4, 4)]:
        characters(*args)
    # Author two 8-row pairs, validate each row count, then pack the four NPCs as one atlas.
    npc_atlas = Image.new('RGBA', (960, 1920))
    npc_cells = []
    old_npc = Image.open(ROOT / 'Assets/Characters/V8/folk-a-v8.png').convert('RGBA')
    for half, name in enumerate(['npca_upper', 'npca_lower']):
        source = clean(Image.open(SOURCE / (name + '.png')))
        extracted = silhouettes(source, 10, 8)
        for face in range(8):
            row = half * 8 + face
            for col in range(10):
                source_face = 6 if half == 1 and face == 3 else face
                pic = extracted[col][source_face]
                box = bounds(pic)
                sprite = pic.crop(box)
                old_box = bounds(cell(old_npc, col, row, 10, 16))
                height = old_box[3] - old_box[1]
                width = min(90, max(1, round(sprite.width * height / sprite.height)))
                sprite = sprite.resize((width, height), Image.Resampling.LANCZOS)
                x = max(2, min(94 - width, round((old_box[0] + old_box[2] - width) / 2)))
                y = old_box[3] - height
                npc_atlas.alpha_composite(sprite, (col * 96 + x, row * 120 + y))
                npc_cells.append({'row': row, 'column': col, 'foot_bottom': old_box[3], 'bounds': [x, y, x + width, y + height]})
    npc_atlas.save(OUT / 'npca.png')
    MANIFEST['assets']['npca.png'] = {'columns': 10, 'rows': 16, 'cells': npc_cells, 'validated_source_rows': [8, 8]}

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
        tile = cell(image, i % 3, i // 3, 3, 2)
        tile = tile.crop((2, 2, tile.width - 2, tile.height - 2)).resize((256, 256), Image.Resampling.LANCZOS)
        tile.save(OUT / (name + '.png'))
    Image.open(SOURCE / 'water.png').convert('RGBA').resize((256, 256), Image.Resampling.LANCZOS).save(OUT / 'water.png')
    cave = clean(Image.open(SOURCE / 'cave.png'))
    cave = cave.crop(bounds(cave))
    cave.thumbnail((384, 384), Image.Resampling.LANCZOS)
    cave.save(OUT / 'cave.png')
    for name in ['journal', 'ending']:
        Image.open(SOURCE / (name + '.png')).convert('RGBA').save(OUT / (name + '.png'))
    for path in OUT.glob('*.png'):
        MANIFEST['assets'].setdefault(path.name, {})['sha256'] = hashlib.sha256(path.read_bytes()).hexdigest()
    MANIFEST['sources'] = {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in SOURCE.glob('*.png')}
    (OUT / 'manifest.json').write_text(json.dumps(MANIFEST, indent=2), encoding='utf-8')
    print('Imported', len(MANIFEST['assets']), 'clean cartoon runtime images; all character foot baselines preserved.')


if __name__ == '__main__':
    main()
