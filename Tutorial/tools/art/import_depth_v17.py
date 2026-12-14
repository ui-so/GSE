"""Register complete v17 artwork using the existing alpha and footprint rules."""
import hashlib
import json

from PIL import Image

import import_cartoon3d_v16 as pack

OUT = pack.ROOT / "Assets/ArtV17"
ATLASES = {
    "walk": (5, 8),
    "run": (4, 8),
    "attack": (8, 8),
    "buildings": (5, 3),
    "props": (6, 3),
    "monsters": (4, 4),
}
MATERIALS = ("grass", "paving", "path", "snow", "sandstone", "wood")


def main():
    pack.OUT = OUT
    pack.SOURCE = OUT / "Source"
    pack.MANIFEST = {"version": 17, "assets": {}}
    for name, (columns, rows) in ATLASES.items():
        pack.atlas(name, f"Assets/ArtV16/{name}.png", columns, rows)

    terrain = pack.source("terrain")
    for index, name in enumerate(MATERIALS):
        tile = pack.cell(terrain, index % 3, index // 3, 3, 2).convert("RGB")
        tile.resize((256, 256), Image.Resampling.LANCZOS).convert("RGBA").save(OUT / f"{name}.png")
        pack.MANIFEST["assets"][f"{name}.png"] = {"opaque": True}

    for name, entry in pack.MANIFEST["assets"].items():
        path = OUT / name
        entry["sha256"] = hashlib.sha256(path.read_bytes()).hexdigest()
        with Image.open(path) as image, Image.open(pack.ROOT / "Assets/ArtV16" / name) as previous:
            entry["size"] = list(image.size)
            assert image.size == previous.size, name
            alpha = image.getchannel("A")
            if entry.get("opaque"):
                assert alpha.getextrema() == (255, 255), name
                continue
            for cell in entry["cells"]:
                frame = pack.cell(image, cell["column"], cell["row"], entry["columns"], entry["rows"])
                bounds = pack.bounds(frame)
                assert bounds and all(abs(a - b) <= 1 for a, b in zip(bounds, cell["reference_bounds"])), (
                    name, cell, bounds
                )
                w, h = frame.size
                assert bounds[0] >= 2 and bounds[1] >= 2 and bounds[2] <= w - 2 and bounds[3] <= h - 2
                mask = frame.getchannel("A").crop(bounds)
                assert mask.histogram()[0] >= mask.width * mask.height * .015, (name, cell, "matte")

    pack.MANIFEST["sources"] = {
        path.name: hashlib.sha256(path.read_bytes()).hexdigest()
        for path in sorted(pack.SOURCE.glob("*.png"))
    }
    (OUT / "manifest.json").write_text(json.dumps(pack.MANIFEST, indent=2) + "\n", encoding="utf-8")
    print("PASS: v17 atlas footprints, transparent gutters, opaque terrain and asset hashes")


if __name__ == "__main__":
    main()
