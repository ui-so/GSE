"""Pack the forest paintings and bake the full character frames onto a fixed pixel grid."""
from pathlib import Path
import hashlib
import json

from PIL import Image

import import_cartoon3d_v16 as pack


OUT = pack.ROOT / "Assets/ArtV18"
MATERIALS = ("grass", "paving", "path", "snow", "sandstone", "wood")
SPRITES = {
    "walk": (17, 5, 8),
    "run": (17, 4, 8),
    "attack": (17, 8, 8),
    "npca": (16, 10, 16),
    "npcb": (16, 10, 16),
    "hwa": (16, 9, 8),
    "monsters": (17, 4, 4),
    "wildlife": (16, 4, 3),
}


def pixel_atlas(name, version, columns, rows):
    with Image.open(pack.ROOT / f"Assets/ArtV{version}" / f"{name}.png") as old:
        result = old.convert("RGBA")
    if name == "walk":
        source = pack.source(name)
        art = Image.new("RGBA", result.size)
        for row in range(rows):
            for col in range(columns):
                frame, _ = pack.register(
                    pack.cell(source, col, row, columns, rows),
                    pack.cell(result, col, row, columns, rows),
                )
                art.paste(frame, (col * 96, row * 120))
    else:
        art = result
    assert art.size == (columns * 96, rows * 120)
    # Box sampling keeps each 2x2 block inside its source cell. Use one palette
    # for the entire animation, so crossing a frame boundary cannot shift colors.
    reduced = art.resize((columns * 48, rows * 60), Image.Resampling.BOX)
    alpha = reduced.getchannel("A").point(lambda value: 255 if value >= 128 else 0)
    reduced = reduced.convert("RGB").quantize(colors=112, dither=Image.Dither.NONE).convert("RGBA")
    reduced.putalpha(alpha)
    art = reduced.resize(art.size, Image.Resampling.NEAREST)
    for row in range(rows):
        for col in range(columns):
            cell = pack.cell(art, col, row, columns, rows)
            before = pack.bounds(pack.cell(result, col, row, columns, rows))
            after = pack.bounds(cell)
            assert after and before and abs(after[3] - before[3]) <= 3, (name, col, row, before, after)
            assert after[0] >= 2 and after[1] >= 2 and after[2] <= 94 and after[3] <= 118
    art.save(OUT / f"{name}.png")


def blend_tile_edges(tile):
    """Crossfade opposite edge strips before uploading the repeating texture."""
    for _ in range(2):
        for y in range(14):
            opposite = tile.height - y - 1
            top = tile.crop((0, y, tile.width, y + 1))
            bottom = tile.crop((0, opposite, tile.width, opposite + 1))
            blend = .5 * (1 - y / 14) ** 2
            tile.paste(Image.blend(top, bottom, blend), (0, y))
            tile.paste(Image.blend(bottom, top, blend), (0, opposite))
        tile = tile.transpose(Image.Transpose.TRANSPOSE)
    return tile


def main():
    pack.OUT = OUT
    pack.SOURCE = OUT / "Source"
    pack.MANIFEST = {"version": 18, "assets": {}}
    for name, (version, columns, rows) in SPRITES.items():
        pixel_atlas(name, version, columns, rows)
        pack.MANIFEST["assets"][f"{name}.png"] = {
            "source": f"ArtV{version}/{name}.png" if name != "walk" else "Source/walk.png",
            "columns": columns,
            "rows": rows,
            "logical_cell": [48, 60],
        }
    for name, columns, rows in (("buildings", 5, 3), ("props", 6, 3)):
        pack.atlas(name, f"Assets/ArtV17/{name}.png", columns, rows)
    with Image.open(pack.ROOT / "Assets/ArtV16/tree.png") as reference:
        tree, _ = pack.register(pack.source("tree"), reference.convert("RGBA"))
        tree.save(OUT / "tree.png")
    pack.MANIFEST["assets"]["tree.png"] = {"source": "Source/tree.png"}
    terrain = pack.source("terrain")
    for index, name in enumerate(MATERIALS):
        tile = pack.cell(terrain, index % 3, index // 3, 3, 2).convert("RGB")
        tile = tile.resize((256, 256), Image.Resampling.LANCZOS)
        if name == "grass":
            tile = blend_tile_edges(tile)
        tile.convert("RGBA").save(OUT / f"{name}.png")
        pack.MANIFEST["assets"][f"{name}.png"] = {"source": "Source/terrain.png", "opaque": True}
    if (pack.SOURCE / "waystone.png").exists():
        _, shape = pack.principal_bounds(pack.source("waystone"))
        shape = shape.crop(pack.bounds(shape))
        shape.thumbnail((384, 384), Image.Resampling.LANCZOS)
        shape.save(OUT / "waystone.png")
        pack.MANIFEST["assets"]["waystone.png"] = {"source": "Source/waystone.png"}
    for name, entry in pack.MANIFEST["assets"].items():
        path = OUT / name
        entry["sha256"] = hashlib.sha256(path.read_bytes()).hexdigest()
        with Image.open(path) as asset:
            entry["size"] = list(asset.size)
    pack.MANIFEST["sources"] = {
        path.name: hashlib.sha256(path.read_bytes()).hexdigest()
        for path in sorted(pack.SOURCE.glob("*.png"))
    }
    (OUT / "manifest.json").write_text(json.dumps(pack.MANIFEST, indent=2) + "\n", encoding="utf-8")
    print("PASS: fixed pixel grids, foot registration, atlas packing and metadata")


if __name__ == "__main__":
    main()
