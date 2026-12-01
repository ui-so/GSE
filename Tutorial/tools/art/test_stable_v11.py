"""Regression checks on packed pixels and journal content, not just importer metadata."""
import hashlib
import json
import unittest
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / 'Assets/ArtV11'

class StableArtTests(unittest.TestCase):
    def test_integrity(self):
        manifest = json.loads((ASSETS / 'manifest.json').read_text())
        self.assertEqual(len(manifest['assets']), 5)
        for name, entry in manifest['assets'].items():
            self.assertEqual(hashlib.sha256((ASSETS / name).read_bytes()).hexdigest(), entry['sha256'])

    def test_fixed_contact_head_and_height_across_all_facings(self):
        for name, cols, rows, block in [('hero', 9, 8, 9), ('npca', 10, 16, 5), ('npcb', 10, 16, 5)]:
            image = Image.open(ASSETS / (name + '.png')).convert('RGBA')
            for br in range(rows // 8):
                for bc in range(cols // block):
                    tops = []
                    for row in range(br * 8, br * 8 + 8):
                        centers = []
                        for col in range(bc * block, (bc + 1) * block):
                            alpha = image.crop((col * 96, row * 120, (col + 1) * 96, (row + 1) * 120)).getchannel('A')
                            box = alpha.point(lambda a: 255 if a > 32 else 0).getbbox()
                            self.assertIsNotNone(box)
                            self.assertAlmostEqual(box[3], 98, delta=1)
                            self.assertGreaterEqual(box[0], 2)
                            self.assertLessEqual(box[2], 94)
                            tops.append(box[1])
                            h = 98 - box[1]
                            pts = [(x, alpha.getpixel((x,y))) for y in range(box[1] + max(1,int(h*.12)), box[1] + max(2,int(h*.38))) for x in range(96) if alpha.getpixel((x,y)) > 96]
                            centers.append(sum(x*a for x,a in pts)/sum(a for _,a in pts))
                        self.assertLessEqual(max(centers)-min(centers), 1.2, (name,row,centers))
                    self.assertLessEqual(max(tops)-min(tops), 1, (name,br,bc))

    def test_walking_frames_remain_distinct(self):
        image = Image.open(ASSETS / 'hero.png')
        for row in range(8):
            frames = [image.crop((c*96,row*120,(c+1)*96,(row+1)*120)).tobytes() for c in range(8)]
            self.assertGreaterEqual(len(set(frames)), 4)

    def test_attack_has_no_neighbor_row_spill(self):
        image = Image.open(ASSETS / 'attack.png').convert('RGBA')
        for row in range(8):
            for col in range(8):
                alpha = image.crop((col*96,row*120,(col+1)*96,(row+1)*120)).getchannel('A')
                self.assertIsNotNone(alpha.getbbox())
                self.assertEqual(alpha.crop((0,116,96,120)).getextrema()[1], 0)

    def test_painterly_journal_layout_and_stillness(self):
        image = Image.open(ASSETS / 'journal.png').convert('RGB')
        w,h = image.size
        self.assertGreaterEqual(w, 1024)
        self.assertEqual(w,h)
        panels = [image.crop((c*w//2,r*h//3,(c+1)*w//2,(r+1)*h//3)) for r in range(3) for c in range(2)]
        self.assertEqual(len({p.tobytes() for p in panels}), 6)
        gray = list(panels[2].getdata())
        self.assertGreater(sum(max(rgb)-min(rgb)<12 for rgb in gray)/len(gray), .90)

if __name__ == '__main__':
    unittest.main()
