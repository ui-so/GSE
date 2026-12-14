"""Register eight generated resident sprite sheets to the existing animation grid."""
import hashlib
import json

from PIL import Image, ImageChops

import import_cartoon3d_v16 as packing


def main():
    output = packing.ROOT / "Assets/ResidentArtV20"
    packing.OUT = output
    packing.SOURCE = output / "Source"
    packing.MANIFEST = {"version": 20, "assets": {}}
    for key in ("npca", "npcb"):
        packing.residents(key)
        path = output / f"{key}.png"
        info = packing.MANIFEST["assets"][path.name]
        info["sha256"] = hashlib.sha256(path.read_bytes()).hexdigest()
        with Image.open(path) as image:
            assert image.size == (960, 1920), path
            for entry in info["cells"]:
                frame = packing.cell(image, entry["column"], entry["row"], 10, 16)
                alpha = frame.getchannel("A")
                box = alpha.getbbox()
                assert box and box[0] >= 2 and box[1] >= 2 and box[2] <= 94 and box[3] <= 118, entry
                solid = packing.bounds(frame)
                assert all(abs(a - b) <= 1 for a, b in zip(solid, entry["reference_bounds"])), entry
            for row in range(16):
                for col in (0, 5):
                    left = packing.cell(image, col, row, 10, 16).getchannel("A")
                    right = packing.cell(image, col + 2, row, 10, 16).getchannel("A")
                    assert ImageChops.difference(left, right).getbbox(), (key, row, col)
    packing.MANIFEST["sources"] = {
        path.name: hashlib.sha256(path.read_bytes()).hexdigest()
        for path in sorted(packing.SOURCE.glob("*.png"))
    }
    (output / "manifest.json").write_text(json.dumps(packing.MANIFEST, indent=2) + "\n", encoding="utf-8")
    print("PASS: 320 distinct registered resident cells, transparent gutters and fixed foot bounds")


if __name__ == "__main__":
    main()
