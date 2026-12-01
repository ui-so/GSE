"""Register eight chronological walk poses; preserve the v11 idle, body size and floor pivot."""
import hashlib
import json
from pathlib import Path
from PIL import Image
import import_cartoon_v10 as legacy

OUT = legacy.ROOT / 'Assets/ArtV12'
old = Image.open(legacy.ROOT / 'Assets/ArtV11/hero.png').convert('RGBA')
atlas = Image.new('RGBA', old.size)
cells = []
for group, name in enumerate(['hero-cardinal', 'hero-diagonal']):
    source = legacy.clean(Image.open(OUT / 'Source' / (name + '.png')))
    lanes = legacy.silhouettes(source, 8, 4)
    for local_row in range(4):
        row = group * 4 + local_row
        idle = old.crop((8 * 96, row * 120, 9 * 96, (row + 1) * 120))
        target = legacy.bounds(idle)
        height = target[3] - target[1]
        for col in range(8):
            pic = lanes[col][local_row]
            sprite = pic.crop(legacy.bounds(pic))
            width = min(86, round(sprite.width * height / sprite.height))
            sprite = sprite.resize((width, height), Image.Resampling.LANCZOS)
            alpha = sprite.getchannel('A')
            pts = [(x,alpha.getpixel((x,y))) for y in range(int(height*.12),int(height*.38)) for x in range(width) if alpha.getpixel((x,y)) > 96]
            center = sum(x*a for x,a in pts)/sum(a for _,a in pts)
            left = max(2,min(94-width,round(47.5-center)))
            top = 98-height
            atlas.alpha_composite(sprite,(col*96+left,row*120+top))
            cells.append({'row':row,'column':col,'foot_bottom':98,'head_center_x':round(left+center,3),'bounds':[left,top,left+width,98]})
        atlas.alpha_composite(idle,(8*96,row*120))
atlas.save(OUT / 'hero.png')
manifest = {'version':12,'cell_size':[96,120],'walk_phases':['left_contact','left_down','right_passing','right_up','right_contact','right_down','left_passing','left_up'],'assets':{}}
for name in ['hero.png','journal.png']:
    manifest['assets'][name] = {'sha256':hashlib.sha256((OUT/name).read_bytes()).hexdigest()}
manifest['assets']['hero.png'].update(columns=9,rows=8,cells=cells)
manifest['assets']['journal.png'].update(columns=2,rows=3,characters='Hwa only; one living fox per panel; no Hwi or other people')
manifest['sources']={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in (OUT/'Source').glob('*.png')}
(OUT/'manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
print('Packed eight walk poses per direction and six Hwa-only journal illustrations.')
