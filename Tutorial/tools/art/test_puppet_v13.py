import csv,hashlib,json,unittest
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[2]
ART=ROOT/'Assets/ArtV13'
class PuppetTests(unittest.TestCase):
    def test_all_part_cells_have_alpha_gutters(self):
        image=Image.open(ART/'puppet.png').convert('RGBA')
        self.assertEqual(image.size,(1024,1024))
        for row in range(8):
            for col in range(8):
                a=image.crop((col*128,row*128,(col+1)*128,(row+1)*128)).getchannel('A')
                b=a.point(lambda v:255 if v>32 else 0).getbbox()
                self.assertIsNotNone(b)
                self.assertGreaterEqual(b[0],2);self.assertGreaterEqual(b[1],2)
                self.assertLessEqual(b[2],126);self.assertLessEqual(b[3],126)
                self.assertEqual(a.getpixel((0,0)),0)
    def test_manifest_and_required_world_tiles(self):
        m=json.loads((ART/'manifest.json').read_text())
        self.assertEqual(len(m['assets']),12)
        for name,info in m['assets'].items():
            self.assertEqual(hashlib.sha256((ART/name).read_bytes()).hexdigest(),info['sha256'])
        for name in ['grass','paving','path','sandstone','snow','wood','water']:
            im=Image.open(ART/(name+'.png')).convert('RGBA')
            self.assertEqual(im.size,(256,256));self.assertEqual(im.getchannel('A').getextrema(),(255,255))
    def test_actual_captured_foot_traces(self):
        path=ROOT.parent/'outputs/StrideArtV13/motion-final/locomotion-foot-trace.csv'
        if not path.exists():self.skipTest('run --capture-natural to produce the actual rig trace')
        with path.open(encoding='utf-8') as stream:
            rows=list(csv.DictReader(stream))
        self.assertEqual(len(rows),2000)
        for mode in ['0','1']:
            samples=[r for r in rows if r['mode']==mode]
            self.assertTrue(any(float(r['left_forward'])>float(r['right_forward'])+.2 for r in samples))
            self.assertTrue(any(float(r['right_forward'])>float(r['left_forward'])+.2 for r in samples))
            flight=any(r['left_contact']=='0' and r['right_contact']=='0' for r in samples)
            self.assertEqual(flight,mode=='1')
            for r in samples:
                if r['left_contact']=='1':self.assertEqual(float(r['left_lift']),0)
                if r['right_contact']=='1':self.assertEqual(float(r['right_lift']),0)
        walk=max(float(r['left_lift']) for r in rows if r['mode']=='0')
        run=max(float(r['left_lift']) for r in rows if r['mode']=='1')
        self.assertGreater(run,walk*3)
if __name__=='__main__':unittest.main()
