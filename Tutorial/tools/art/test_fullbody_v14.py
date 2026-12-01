from pathlib import Path
from PIL import Image
import json
root=Path(__file__).resolve().parents[2];p=root/'Assets/ArtV14'
old=Image.open(root/'Assets/ArtV11/hero.png').convert('RGBA')
m=json.loads((p/'manifest.json').read_text())
for mode,cols in [('walk',5),('run',4)]:
 im=Image.open(p/(mode+'.png')).convert('RGBA')
 assert im.size==(96*cols,960)
 for face in range(8):
  if mode=='walk':assert im.crop((384,face*120,480,(face+1)*120)).tobytes()==old.crop((768,face*120,864,(face+1)*120)).tobytes()
  frames=[x for x in m['frames'] if x['face']==face and x['mode']==mode]
  assert len(frames)==4 and frames[0]['source']!=frames[2]['source']
  for frame in range(4):
   pic=im.crop((frame*96,face*120,(frame+1)*96,(face+1)*120))
   assert pic.getchannel('A').getbbox()
   assert not pic.getchannel('A').crop((0,0,2,120)).getbbox()
   assert not pic.getchannel('A').crop((94,0,96,120)).getbbox()
print('PASS: 64 full-body cells; gutters; opposite-half selection; 8 original idle cells exact.')

