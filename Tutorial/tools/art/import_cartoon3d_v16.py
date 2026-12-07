"""Mechanical packing of image_gen artwork. No painting or body-part composition."""
from pathlib import Path
import hashlib
import json
from PIL import Image, ImageChops, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "Assets/ArtV16"
SOURCE = OUT / "Source"
MANIFEST = {"version": 16, "style": "approved_cartoon_3d", "source_registration_alpha": 160, "alpha_isolation": "main_component_plus_2px_antialias", "direction_reference": "References/cartoon-3d-direction.png", "assets": {}}


def bounds(image):
    return image.getchannel("A").point(lambda a: 255 if a > 32 else 0).getbbox()


def cell(image, column, row, columns, rows):
    return image.crop((round(column * image.width / columns), round(row * image.height / rows),
                       round((column + 1) * image.width / columns), round((row + 1) * image.height / rows)))


def source(name):
    image = Image.open(SOURCE / (name + ".png")).convert("RGBA")
    # Discard invisible export noise, preserving genuine antialiased model edges.
    image.putalpha(image.getchannel("A").point(lambda a: 0 if a < 24 else a))
    return image


def principal_bounds(image):
    """Find the main connected opaque figure, ignoring detached export specks."""
    width, height = image.size
    mask = bytearray(a > 160 for a in image.getchannel("A").getdata())
    largest_area, best = 0, None
    best_pixels = []
    for seed in range(width * height):
        if not mask[seed]:
            continue
        mask[seed] = 0
        pending = [seed]
        area = 0
        component_pixels = []
        left, top, right, bottom = width, height, 0, 0
        while pending:
            pixel = pending.pop()
            y, x = divmod(pixel, width)
            area += 1
            component_pixels.append(pixel)
            left, top = min(left, x), min(top, y)
            right, bottom = max(right, x), max(bottom, y)
            for nx, ny in [(x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)]:
                if 0 <= nx < width and 0 <= ny < height:
                    neighbor = ny * width + nx
                    if mask[neighbor]:
                        mask[neighbor] = 0
                        pending.append(neighbor)
        if area > largest_area:
            largest_area = area
            best = (left, top, right + 1, bottom + 1)
            best_pixels = component_pixels
    if largest_area < 25:
        raise ValueError("Missing opaque figure")
    alpha_mask = bytearray(width * height)
    for pixel in best_pixels:
        alpha_mask[pixel] = 255
    support = Image.frombytes("L", (width, height), bytes(alpha_mask)).filter(ImageFilter.MaxFilter(5))
    isolated = image.copy()
    isolated.putalpha(ImageChops.multiply(image.getchannel("A"), support))
    return best, isolated


def register(pic, reference):
    target = bounds(reference)
    # Register the opaque modeled silhouette, excluding low-alpha export haze.
    box, pic = principal_bounds(pic)
    if box is None or target is None:
        raise ValueError("Missing complete sprite")
    # Match the existing full-frame footprint, never manipulate individual limbs.
    whole = pic.crop(box).resize((target[2] - target[0], target[3] - target[1]), Image.Resampling.LANCZOS)
    result = Image.new("RGBA", reference.size)
    result.alpha_composite(whole, target[:2])
    return result, list(target)


def atlas(key, base, columns, rows):
    old = Image.open(ROOT / base).convert("RGBA")
    image = source(key)
    result = Image.new("RGBA", old.size)
    cw, ch = old.width // columns, old.height // rows
    entries = []
    for row in range(rows):
        for col in range(columns):
            pic, target = register(cell(image, col, row, columns, rows), cell(old, col, row, columns, rows))
            result.alpha_composite(pic, (col * cw, row * ch))
            entries.append({"row": row, "column": col, "reference_bounds": target})
    result.save(OUT / (key + ".png"))
    MANIFEST["assets"][key + ".png"] = {"base": base, "columns": columns, "rows": rows, "cells": entries}


def residents(key):
    base = "Assets/ArtV11/" + key + ".png"
    old = Image.open(ROOT / base).convert("RGBA")
    result = Image.new("RGBA", old.size)
    entries = []
    for block in range(4):
        image = source(f"{key}-{block}")
        for row in range(8):
            for col in range(5):
                dest_col = block % 2 * 5 + col
                dest_row = block // 2 * 8 + row
                pic, target = register(cell(image, col, row, 5, 8), cell(old, dest_col, dest_row, 10, 16))
                result.alpha_composite(pic, (dest_col * 96, dest_row * 120))
                entries.append({"row": dest_row, "column": dest_col, "reference_bounds": target})
    result.save(OUT / (key + ".png"))
    MANIFEST["assets"][key + ".png"] = {"base": base, "columns": 10, "rows": 16, "cells": entries}


def companion():
    old = Image.open(ROOT / "Assets/ArtV10/hwa.png").convert("RGBA")
    image = source("hwa")
    result = Image.new("RGBA", old.size)
    entries = []
    for face in range(8):
        pic, target = register(cell(image, face % 2, face // 2, 2, 4), cell(old, 0, face, 9, 8))
        for frame in range(9):
            result.alpha_composite(pic, (frame * 96, face * 120))
            entries.append({"row": face, "column": frame, "reference_bounds": target})
    result.save(OUT / "hwa.png")
    MANIFEST["assets"]["hwa.png"] = {"base": "Assets/ArtV10/hwa.png", "columns": 9, "rows": 8, "cells": entries}


def main():
    for args in [
        ("walk", "Assets/ArtV14/walk.png", 5, 8),
        ("run", "Assets/ArtV14/run.png", 4, 8),
        ("attack", "Assets/ArtV11/attack.png", 8, 8),
        ("monsters", "Assets/ArtV10/monsters.png", 4, 4),
        ("wildlife", "Assets/ArtV10/wildlife.png", 4, 3),
        ("buildings", "Assets/ArtV13/buildings.png", 5, 3),
        ("props", "Assets/ArtV13/props.png", 6, 3),
    ]:
        atlas(*args)
        print("Packed " + args[0], flush=True)
    residents("npca")
    residents("npcb")
    companion()
    for key in ["tree", "cave"]:
        base = "Assets/ArtV13/" + key + ".png"
        old = Image.open(ROOT / base).convert("RGBA")
        pic, target = register(source(key), old)
        pic.save(OUT / (key + ".png"))
        MANIFEST["assets"][key + ".png"] = {"base": base, "reference_bounds": target}
    terrain = source("terrain")
    for i, key in enumerate(["grass", "paving", "path", "snow", "sandstone", "wood"]):
        pic = cell(terrain, i % 3, i // 3, 3, 2).convert("RGB").resize((256, 256), Image.Resampling.LANCZOS)
        pic.convert("RGBA").save(OUT / (key + ".png"))
        MANIFEST["assets"][key + ".png"] = {"opaque": True}
    source("water").convert("RGB").resize((256, 256), Image.Resampling.LANCZOS).convert("RGBA").save(OUT / "water.png")
    MANIFEST["assets"]["water.png"] = {"opaque": True}
    for name, entry in MANIFEST["assets"].items():
        p = OUT / name
        entry["sha256"] = hashlib.sha256(p.read_bytes()).hexdigest()
        entry["size"] = list(Image.open(p).size)
    MANIFEST["direction_sha256"] = hashlib.sha256((OUT / "References/cartoon-3d-direction.png").read_bytes()).hexdigest()
    MANIFEST["sources"] = {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in SOURCE.glob("*.png")}
    (OUT / "manifest.json").write_text(json.dumps(MANIFEST, indent=2) + "\n", encoding="utf-8")
    print("Packed 19 cartoon3d runtime images with original footprints.")


if __name__ == "__main__":
    main()
