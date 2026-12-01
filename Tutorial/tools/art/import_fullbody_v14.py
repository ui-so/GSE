"""Extract and register complete image_gen drawings; never composite body parts."""
from pathlib import Path
from PIL import Image,ImageDraw
import sys,json,hashlib
sys.path.insert(0,str(Path('Tutorial/tools/art').resolve()))
from import_cartoon_v10 import clean,silhouettes,bounds,cell
root=Path(__file__).resolve().parents[2]
out=root/'Assets/ArtV14'
old=Image.open(root/'Assets/ArtV11/hero.png').convert('RGBA')
walk=Image.new('RGBA',(480,960));run=Image.new('RGBA',(384,960))
preview=Image.new('RGB',(640,8*150),(37,45,58));draw=ImageDraw.Draw(preview)
manifest={'version':14,'full_body':True,'cell_size':[96,120],'frames':[]}
for face in range(8):
 a=silhouettes(clean(Image.open(out/f'Source/face-{face}-a.png')),4,2)
 b=silhouettes(clean(Image.open(out/f'Source/face-{face}-b.png')),2,2)
 idle=cell(old,8,face,9,8);ib=bounds(idle);height=ib[3]-ib[1]
 seq=[('a',0),('a',1),('b',0),('b',1)]
 if face in (2,5,7):seq=seq[2:]+seq[:2]
 for mode,atlas in enumerate((walk,run)):
  for frame,(half,col) in enumerate(seq):
   src=(a if half=='a' else b)[col][mode];pic=src.crop(bounds(src))
   h=height if mode==0 else round(height*(.96 if frame%2==0 else .90))
   w=min(90,round(pic.width*h/pic.height));pic=pic.resize((w,h),Image.Resampling.LANCZOS)
   # Register the same head center for all complete drawings, without moving body parts.
   head=pic.getchannel('A').crop((0,round(h*.12),w,round(h*.36)))
   mass=sum(head.getdata());cx=sum((i%w)*v for i,v in enumerate(head.getdata()))/max(1,mass)
   x=max(2,min(94-w,round(47.5-cx)));foot=98-(6 if mode and frame%2 else 0)
   atlas.alpha_composite(pic,(frame*96+x,face*120+foot-h))
   manifest['frames'].append({'face':face,'mode':['walk','run'][mode],'frame':frame,'source':f'face-{face}-{half}.png','source_column':col,'source_row':mode,'support':'flight' if mode and frame%2 else 'left' if frame<2 else 'right','foot_bottom':foot})
 walk.alpha_composite(idle,(384,face*120))
 for j,source in enumerate((a[0][0],b[0][0])):
  pic=source.crop(bounds(source));pic.thumbnail((140,140))
  preview.paste(pic,(20+j*170,face*150),pic)
 draw.text((355,face*150+60),f'face {face}: A contact / B contact',fill='white')
walk.save(out/'walk.png');run.save(out/'run.png')
manifest['sha256']={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in [out/'walk.png',out/'run.png']}
(out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
review=root.parent/'outputs/FullBodyV14'
review.mkdir(parents=True,exist_ok=True)
preview.save(review/'ab-contacts.png')
print('Packed 64 full-body movement drawings + 8 original idle drawings')

