"""Mechanical cutout packing only; all artwork was edited using built-in image_gen."""
import json,hashlib
from pathlib import Path
from PIL import Image
import import_cartoon_v10 as old
ROOT=old.ROOT
OUT=ROOT/'Assets/ArtV13';SOURCE=OUT/'Source'
manifest={'version':13,'assets':{},'parts':['walk_torso','run_torso','left_thigh','right_thigh','left_calf','right_calf','left_boot','right_boot']}
atlas=Image.new('RGBA',(1024,1024))
for group,name in enumerate(['puppet-cardinal','puppet-diagonal']):
    source=old.clean(Image.open(SOURCE/(name+'.png')))
    lanes=old.silhouettes(source,6,4)
    for row in range(4):
        for part in range(8):
            col=part if part<4 else 4+(part%2)
            pic=lanes[col][row];pic=pic.crop(old.bounds(pic))
            if part>=4:
                cut=round(pic.height*.58)
                pic=pic.crop((0,0,pic.width,cut+2)) if part<6 else pic.crop((0,cut-2,pic.width,pic.height))
                pic=pic.crop(old.bounds(pic))
            if part in [2,3]:
                pic=pic.crop((0,round(pic.height*.10),pic.width,round(pic.height*.92)))
            elif part in [4,5]:
                pic=pic.crop((0,round(pic.height*.08),pic.width,pic.height))
            pic.thumbnail((124,124),Image.Resampling.LANCZOS)
            x=part*128+(128-pic.width)//2;y=(group*4+row)*128+(128-pic.height)//2
            atlas.alpha_composite(pic,(x,y))
atlas.save(OUT/'puppet.png')
old.OUT=OUT;old.SOURCE=SOURCE;old.MANIFEST=manifest
old.props('buildings',5,3);old.props('props',6,3)
for name in ['tree','cave']:
    pic=old.clean(Image.open(SOURCE/(name+'.png')));pic=pic.crop(old.bounds(pic));pic.thumbnail((384,384),Image.Resampling.LANCZOS);pic.save(OUT/(name+'.png'))
image=Image.open(SOURCE/'terrain.png').convert('RGBA')
for i,name in enumerate(['grass','paving','path','snow','sandstone','wood']):
    pic=old.cell(image,i%3,i//3,3,2);pic=pic.crop((2,2,pic.width-2,pic.height-2));pic.resize((256,256),Image.Resampling.LANCZOS).save(OUT/(name+'.png'))
Image.open(SOURCE/'water.png').convert('RGBA').resize((256,256),Image.Resampling.LANCZOS).save(OUT/'water.png')
for path in OUT.glob('*.png'):manifest['assets'].setdefault(path.name,{})['sha256']=hashlib.sha256(path.read_bytes()).hexdigest()
manifest['assets']['puppet.png'].update(columns=8,rows=8,cell_size=[128,128])
manifest['sources']={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in SOURCE.glob('*.png')}
(OUT/'manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
print('Packed 64 articulated parts and thin-outline background assets.')
