"""Validate the runtime atlas contract and unchanged frame registration."""
import hashlib
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
ART = ROOT / "Assets/ArtV16"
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
        if name in {"walk.png", "run.png", "attack.png", "npca.png", "npcb.png", "hwa.png", "monsters.png", "wildlife.png"}:
            inside = alpha.crop(e["reference_bounds"])
            clear = inside.histogram()[0]
            assert clear >= inside.width * inside.height * .03, (name, e, "rectangular background matte")
        frames += 1
assert manifest["assets"]["walk.png"]["columns"] == 5
assert manifest["assets"]["run.png"]["columns"] == 4
print(f"PASS: 19 runtime images; {frames} isolated cells; original frame bounds; opaque tiles; SHA-256.")

# Optional integration check: the built executable must contain these exact PNG bytes.
import sys
if "--exe" in sys.argv:
    import ctypes
    exe = Path(sys.argv[sys.argv.index("--exe") + 1]).resolve()
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.LoadLibraryExW.argtypes = [ctypes.c_wchar_p, ctypes.c_void_p, ctypes.c_uint]
    kernel.LoadLibraryExW.restype = ctypes.c_void_p
    kernel.FindResourceW.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p]
    kernel.FindResourceW.restype = ctypes.c_void_p
    kernel.SizeofResource.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
    kernel.SizeofResource.restype = ctypes.c_uint
    kernel.LoadResource.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
    kernel.LoadResource.restype = ctypes.c_void_p
    kernel.LockResource.argtypes = [ctypes.c_void_p]
    kernel.LockResource.restype = ctypes.c_void_p
    kernel.FreeLibrary.argtypes = [ctypes.c_void_p]
    module = kernel.LoadLibraryExW(str(exe), None, 2)
    assert module, ctypes.get_last_error()
    resources = {4902: "npca", 4903: "npcb", 4904: "hwa", 4905: "attack", 4906: "monsters",
                 4907: "buildings", 4908: "props", 4909: "tree", 4910: "grass", 4911: "paving",
                 4912: "path", 4913: "snow", 4914: "sandstone", 4915: "wood", 4916: "wildlife",
                 4917: "water", 4918: "cave", 4921: "walk", 4922: "run"}
    try:
        for resource, name in resources.items():
            item = kernel.FindResourceW(module, resource, 10)
            assert item, (resource, name)
            size = kernel.SizeofResource(module, item)
            raw = kernel.LockResource(kernel.LoadResource(module, item))
            assert raw and size, (resource, name)
            assert ctypes.string_at(raw, size) == (ART / (name + ".png")).read_bytes(), name
    finally:
        kernel.FreeLibrary(module)
    print("PASS: all 19 PNG resources match the built executable byte for byte.")
