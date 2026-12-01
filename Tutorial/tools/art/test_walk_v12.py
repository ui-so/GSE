import hashlib
import json
import unittest
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
ART = ROOT / 'Assets/ArtV12'
class WalkTests(unittest.TestCase):
    def test_hashes(self):
        m = json.loads((ART / 'manifest.json').read_text())
        for name, info in m['assets'].items():
            self.assertEqual(hashlib.sha256((ART/name).read_bytes()).hexdigest(), info['sha256'])
        self.assertEqual(m['walk_phases'][0], 'left_contact')
        self.assertEqual(m['walk_phases'][4], 'right_contact')

    def test_eight_complete_grounded_poses_and_preserved_idle(self):
        im = Image.open(ART/'hero.png').convert('RGBA')
        old = Image.open(ROOT/'Assets/ArtV11/hero.png').convert('RGBA')
        self.assertEqual(im.size, (864,960))
        for r in range(8):
            hashes=[];centers=[]
            for c in range(8):
                frame=im.crop((c*96,r*120,(c+1)*96,(r+1)*120))
                hashes.append(hashlib.sha256(frame.tobytes()).digest())
                a=frame.getchannel('A');b=a.point(lambda x:255 if x>32 else 0).getbbox()
                self.assertIsNotNone(b)
                self.assertAlmostEqual(b[3],98,delta=1)
                self.assertGreaterEqual(b[0],2);self.assertLessEqual(b[2],94)
                h=98-b[1]
                pts=[(x,a.getpixel((x,y))) for y in range(b[1]+int(h*.12),b[1]+int(h*.38)) for x in range(96) if a.getpixel((x,y))>96]
                centers.append(sum(x*w for x,w in pts)/sum(w for _,w in pts))
            self.assertEqual(len(set(hashes)),8)
            self.assertLess(max(centers)-min(centers),1.3)
            box=(8*96,r*120,9*96,(r+1)*120)
            self.assertEqual(im.crop(box).tobytes(),old.crop(box).tobytes())

    def test_journal_has_six_illustrations_and_still_grayscale_environment(self):
        im=Image.open(ART/'journal.png').convert('RGB');w,h=im.size
        self.assertEqual(w,h);self.assertGreaterEqual(w,1024)
        panels=[im.crop((c*w//2,r*h//3,(c+1)*w//2,(r+1)*h//3)) for r in range(3) for c in range(2)]
        self.assertEqual(len({p.tobytes() for p in panels}),6)
        p=panels[2];rgb=list(p.getdata())
        self.assertGreater(sum(max(v)-min(v)<12 for v in rgb)/len(rgb),.8)

if __name__=='__main__':unittest.main()
