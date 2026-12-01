"""Check actual painted PNG cells, alpha gutters and compatibility with movement footprints."""
import hashlib
import json
import unittest
from pathlib import Path
from PIL import Image

ASSETS = Path(__file__).resolve().parents[2] / 'Assets/ArtV10'


class CartoonArtTests(unittest.TestCase):
    def test_manifest_integrity(self):
        manifest = json.loads((ASSETS / 'manifest.json').read_text(encoding='utf-8'))
        self.assertEqual(len(manifest['assets']), 20)
        for name, entry in manifest['assets'].items():
            self.assertEqual(hashlib.sha256((ASSETS / name).read_bytes()).hexdigest(), entry['sha256'])

    def test_character_cells_and_contact_baselines(self):
        manifest = json.loads((ASSETS / 'manifest.json').read_text(encoding='utf-8'))
        for name in ['hero.png', 'attack.png', 'npca.png', 'npcb.png', 'monsters.png']:
            entry = manifest['assets'][name]
            image = Image.open(ASSETS / name).convert('RGBA')
            self.assertEqual(image.size, (entry['columns'] * 96, entry['rows'] * 120))
            for cell in entry['cells']:
                col, row = cell['column'], cell['row']
                pic = image.crop((col * 96, row * 120, (col + 1) * 96, (row + 1) * 120))
                alpha = pic.getchannel('A')
                box = alpha.point(lambda a: 255 if a > 32 else 0).getbbox()
                self.assertIsNotNone(box, (name, row, col))
                self.assertAlmostEqual(box[3], cell['foot_bottom'], delta=1)
                self.assertGreaterEqual(box[0], 2)
                self.assertLessEqual(box[2], 94)
                self.assertEqual(alpha.getpixel((0, 0)), 0)

    def test_npc_silhouettes_have_no_severed_body_gap(self):
        for name in ['npca.png', 'npcb.png']:
            image = Image.open(ASSETS / name).convert('RGBA')
            for row in range(16):
                for col in range(10):
                    alpha = image.crop((col * 96, row * 120, (col + 1) * 96, (row + 1) * 120)).getchannel('A')
                    box = alpha.point(lambda a: 255 if a > 32 else 0).getbbox()
                    empty_run = longest = 0
                    for y in range(box[1], box[3]):
                        occupied = any(alpha.getpixel((x, y)) > 32 for x in range(96))
                        empty_run = 0 if occupied else empty_run + 1
                        longest = max(longest, empty_run)
                    self.assertLessEqual(longest, 2, (name, row, col))

    def test_ending_keeps_hwi_gray_and_hwa_colored(self):
        image = Image.open(ASSETS / 'ending.png').convert('RGB')
        width, height = image.size
        for box in [(0, 0, int(width * .29), height), (int(width * .65), 0, width, height)]:
            pixels = list(image.crop(box).getdata())
            neutral = sum(max(rgb) - min(rgb) <= 5 for rgb in pixels)
            self.assertGreater(neutral / len(pixels), .97)
        self.assertGreater(sum(max(rgb) - min(rgb) > 30 for rgb in image.getdata()), width * height * .005)

    def test_world_atlas_cells(self):
        for name, columns, rows in [('buildings.png', 5, 3), ('props.png', 6, 3)]:
            image = Image.open(ASSETS / name).convert('RGBA')
            self.assertEqual(image.size, (columns * 256, rows * 256))
            for row in range(rows):
                for col in range(columns):
                    pic = image.crop((col * 256, row * 256, (col + 1) * 256, (row + 1) * 256))
                    self.assertEqual(pic.getpixel((0, 0))[3], 0)
                    self.assertGreater(sum(a > 128 for a in pic.getchannel('A').getdata()), 5000)

    def test_fox_directions_have_no_grid_or_background(self):
        image = Image.open(ASSETS / 'hwa.png').convert('RGBA')
        for face in range(8):
            pic = image.crop((8 * 96, face * 120, 9 * 96, (face + 1) * 120))
            box = pic.getchannel('A').point(lambda a: 255 if a > 32 else 0).getbbox()
            self.assertIsNotNone(box)
            self.assertLessEqual(box[3] - box[1], 48)
            self.assertLessEqual(box[2] - box[0], 66)
            self.assertEqual(pic.getpixel((0, 0))[3], 0)

    def test_all_surface_tiles_are_opaque(self):
        for name in ['grass', 'paving', 'path', 'snow', 'sandstone', 'wood', 'water']:
            image = Image.open(ASSETS / (name + '.png')).convert('RGBA')
            self.assertEqual(image.size, (256, 256))
            self.assertEqual(image.getchannel('A').getextrema(), (255, 255))


if __name__ == '__main__':
    unittest.main()
