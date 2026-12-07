"""Validate the runtime atlas contract and unchanged frame registration."""
import hashlib
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
ART = ROOT / "Assets/ArtV15"
manifest = json.loads((ART / "manifest.json").read_text(encoding="utf-8"))
assert len(manifest["assets"]) == 19
frames = 0
for name, entry in manifest["assets"].items():
    path = ART / name
    assert hashlib.sha256(path.read_bytes()).hexdigest() == entry["sha256"], name
    image = Image.open(path).convert("RGBA")
    assert list(image.size) == entry["size"]
    if entry.get("opaque"):
        assert image.size == (256, 256)
        assert image.getchannel("A").getextrema() == (255, 255), name
    if "columns" not in entry:
        continue
    columns, rows = entry["columns"], entry["rows"]
    base = Image.open(ROOT / entry["base"])
    assert image.size == base.size, name
    cw, ch = image.width // columns, image.height // rows
    for e in entry["cells"]:
        pic = image.crop((e["column"] * cw, e["row"] * ch, (e["column"] + 1) * cw, (e["row"] + 1) * ch))
        alpha = pic.getchannel("A")
        box = alpha.point(lambda a: 255 if a > 32 else 0).getbbox()
        assert box, (name, e)
        assert all(abs(a - b) <= 1 for a, b in zip(box, e["reference_bounds"])), (name, e, box)
        for area in [(0, 0, 2, ch), (cw - 2, 0, cw, ch), (0, 0, cw, 2), (0, ch - 2, cw, ch)]:
            assert alpha.crop(area).getextrema()[1] == 0, (name, e, "gutter")
        frames += 1
assert manifest["assets"]["walk.png"]["columns"] == 5
assert manifest["assets"]["run.png"]["columns"] == 4
print(f"PASS: 19 runtime images; {frames} isolated cells; original frame bounds; opaque tiles; SHA-256.")
