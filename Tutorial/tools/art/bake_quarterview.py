"""Deterministic orthographic sprite bake. Run with Blender 4.5 --background --python this.py.
All geometry/materials are authored here; no downloaded assets or generative image edits.
"""
import bpy, math, json, os, sys
from pathlib import Path
from mathutils import Vector, Matrix
from PIL import Image
ROOT=Path(__file__).resolve().parents[2]
OUT=ROOT/'Assets/Characters/V8'; OUT.mkdir(parents=True,exist_ok=True)
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
scene=bpy.context.scene
scene.render.engine='BLENDER_WORKBENCH'
scene.render.film_transparent=True
scene.render.image_settings.file_format='PNG'
scene.render.resolution_x=96;scene.render.resolution_y=120;scene.render.resolution_percentage=100
scene.display.shading.light='FLAT'
scene.view_settings.view_transform='Standard';scene.display.shading.studio_light='paint.sl'
scene.display.shading.color_type='MATERIAL';scene.display.shading.show_shadows=False
scene.display.shading.show_cavity=True;scene.display.shading.cavity_type='BOTH'
scene.display.shading.show_object_outline=True;scene.display.shading.object_outline_color=(.045,.065,.10)
scene.display.shading.show_specular_highlight=False
scene.display.render_aa='16'
scene.world.color=(.2,.2,.2)
MAT={}
def mat(name,color):
 if name not in MAT:
  m=bpy.data.materials.new(name);m.diffuse_color=(*color,1);MAT[name]=m
 return MAT[name]
navy=mat('ink_cloak',(.025,.035,.07));gold=mat('old_gold',(.68,.48,.20));ivory=mat('ivory',(.78,.75,.66));skin=mat('skin',(.68,.46,.32));hair=mat('silver',(.79,.80,.86));leather=mat('leather',(.22,.15,.105));ink=mat('ink',(.025,.035,.06));steel=mat('steel',(.46,.61,.66));blue=mat('ice',(.25,.64,.78))
COLORS=[(.21,.28,.32),(.29,.19,.13),(.26,.34,.23),(.31,.28,.21),(.18,.28,.38),(.24,.35,.26),(.50,.32,.17),(.55,.53,.48)]
BODY=[]
def finish(o,m):
 o.data.materials.append(m);BODY.append(o);return o

def ell(name,p,s,m):
 bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=8,location=p)
 o=bpy.context.object;o.name=name;o.scale=s;return finish(o,m)
def box(name,p,s,m):
 bpy.ops.mesh.primitive_cube_add(size=1,location=p);o=bpy.context.object;o.name=name;o.scale=s
 bevel=o.modifiers.new('soft_bevel','BEVEL');bevel.width=.035;bevel.segments=1
 o.modifiers.new('weighted_normals','WEIGHTED_NORMAL');return finish(o,m)
def bone(name,a,b,r,m):
 a,b=Vector(a),Vector(b);d=b-a
 bpy.ops.mesh.primitive_cone_add(vertices=10,radius1=r*.92,radius2=r,depth=d.length,location=(a+b)*.5)
 o=bpy.context.object;o.name=name;o.rotation_euler=d.to_track_quat('Z','Y').to_euler();return finish(o,m)
def cloak(phase):
 verts=[];n=15
 for z,r in [(.68,.32),(1.22,.22)]:
  for j in range(n):
   a=math.radians(-130+j*260/(n-1));verts.append((math.sin(a)*r,math.cos(a)*r+.05,z+.018*math.sin(phase+a)))
 mesh=bpy.data.meshes.new('cloak');mesh.from_pydata(verts,[],[(j,j+1,n+j+1,n+j) for j in range(n-1)])
 o=bpy.data.objects.new('hooded_mantle',mesh);scene.collection.objects.link(o);finish(o,navy)
 for j in range(n-1):bone('gold_hem',verts[j],verts[j+1],.008,gold)
def foot_pose(phase,stride):
 t=(phase/(2*math.pi))%1
 if t<.6:return stride*(.3-t),0.0,True
 u=(t-.6)/.4
 return stride*(-.3+.6*(u*u*(3-2*u))),.12*math.sin(math.pi*u),False
def human(kind,phase,attack=False,rest=False):
 outfit=navy if kind==0 else mat('outfit'+str(kind),COLORS[kind-1])
 for side in [-1,1]:
  p=phase+(math.pi if side==1 else 0)
  forward,lift,contact=foot_pose(p,1.6 if kind==0 else .9)
  if attack:forward,lift=.07*side,0
  if rest:forward,lift=0,0
  x=side*.10
  ankle_y=-forward;ankle_z=.15+lift;dy=ankle_y;dz=ankle_z-.76
  distance=math.hypot(dy,dz);bend=math.sqrt(max(0,.4*.4-distance*distance*.25))
  foot=(x,ankle_y-.045,.075+lift)
  knee=(x,ankle_y*.5+dz/distance*bend,(.76+ankle_z)*.5-dy/distance*bend)
  bone('left_thigh' if side<0 else 'right_thigh',(x,0,.76),knee,.075,leather)
  bone('shin',knee,(x,-forward,.15+lift),.07,leather)
  ell('left_boot' if side<0 else 'right_boot',foot,(.09,.16,.075),leather)
 ell('tunic',(0,0,.98),(.215,.145,.27),ivory if kind==0 else outfit)
 box('belt',(0,-.015,.80),(.43,.31,.055),leather);box('buckle',(0,-.185,.80),(.065,.028,.07),gold)
 ell('head',(0,-.02,1.48),(.235,.20,.265),skin)
 if kind in [0,6]:
  ell('hood_back',(0,.045,1.52),(.295,.27,.33),navy if kind==0 else outfit)
  ell('face',(0,-.205,1.48),(.21,.075,.24),skin)
  for j in range(4):
   x=-.17+j*.105
   bone('silver_fringe',(x,-.252,1.70),(x-.03,-.285,1.57+(j%2)*.05),.049,hair)
  for side in [-1,1]:bone('hood_gold_edge',(side*.215,-.24,1.28),(side*.25,-.22,1.68),.012,gold)
 else:
  ell('hair',(0,.015,1.67),(.24,.205,.12),hair if kind in [4,8] else leather)
  if kind in [1,3,4]:
   ell('cap',(0,.02,1.70),(.27,.24,.13),ivory if kind==1 else outfit)
  if kind==5:
   ell('helmet',(0,0,1.69),(.25,.23,.16),steel)
 for x in [-.075,.075]:
  ell('eye',(x,-.284,1.50),(.021,.012,.028),ink)
  ell('eye_light',(x-.006,-.296,1.513),(.006,.004,.008),ivory)
 ell('nose',(0,-.293,1.43),(.022,.026,.025),skin)
 if kind==0:cloak(phase)
 for side in [-1,1]:
  swing=0 if rest else -.15*math.cos(phase+(math.pi if side==1 else 0))
  hand=(side*.25,swing-.015,.80); elbow=(side*.27,swing*.5,.99)
  if attack and side==1:
   t=(phase/(2*math.pi))%1;angle=-1.6+3.4*t
   hand=(.23+math.sin(angle)*.20,-.12-math.cos(angle)*.22,1.02)
   elbow=(.30,-.03,1.07)
  bone('sleeve',(side*.20,0,1.15),elbow,.083,ivory if kind==0 else outfit)
  bone('forearm',elbow,hand,.065,ivory if kind==0 else outfit);ell('glove',hand,(.068,.064,.071),leather)
  if side==1 and (kind in [0,2,5,8]):
   tip=(hand[0]+(.25*math.sin(phase) if attack else .03),hand[1]-.36,hand[2]+(.12 if attack else -.20))
   if kind==2:
    bone('hammer_handle',hand,tip,.024,leather);box('hammer_head',tip,(.15,.07,.09),steel)
   else:bone('steel_blade',hand,tip,.024,steel)
   bone('gold_guard',(hand[0]-.075,hand[1]-.045,hand[2]),(hand[0]+.075,hand[1]-.045,hand[2]),.018,gold)
 if kind in [3,6]:
  ell('basket',(-.29,-.10,.83),(.13,.12,.14),gold)
  for j in range(3):ell('herb',(-.32+j*.04,-.10,.97),(.035,.045,.05),mat('leaf',(.20,.38,.22)))
 if kind==4:bone('staff',(-.32,-.03,.10),(-.32,-.03,1.30),.018,leather)
 if kind==8:bone('staff',(-.32,-.03,.10),(-.32,-.03,1.30),.022,gold)
 ell('clasp',(0,-.18,1.16),(.044,.022,.045),gold)
def animal(kind,phase):
 coat=ivory if kind==9 else mat('boar',(.31,.20,.14)) if kind==10 else navy
 if kind==13:
  ell('stone_body',(0,0,.38),(.27,.23,.33),navy)
  for x in [-.22,.22]:ell('stone_hand',(x,-.10,.25),(.12,.12,.12),steel)
  for x in [-.08,.08]:ell('rune_eye',(x,-.22,.50),(.03,.02,.035),blue)
  return
 if kind==11:
  bpy.ops.mesh.primitive_cone_add(vertices=12,radius1=.27,radius2=.12,depth=.65,location=(0,0,.38));finish(bpy.context.object,navy)
  ell('wraith_head',(0,0,.75),(.17,.16,.22),navy)
  for x in [-.055,.055]:ell('wraith_eye',(x,-.15,.77),(.025,.018,.025),blue)
  return
 ell('body',(0,0,.36),(.18,.31,.20),coat)
 ell('head',(0,-.32,.51),(.18,.18,.19),coat)
 ell('muzzle',(0,-.46,.44),(.10,.12,.08),coat)
 ell('nose',(0,-.56,.46),(.035,.026,.025),ink)
 for x in [-.10,.10]:
  ell('eye',(x,-.46,.56),(.02,.015,.024),blue if kind==9 else ink)
  bpy.ops.mesh.primitive_cone_add(vertices=4,radius1=.09,radius2=0,depth=.24,location=(x,-.28,.76));finish(bpy.context.object,coat)
 for side in [-1,1]:
  for rear in [-1,1]:
   a=phase+(math.pi if side*rear>0 else 0);dy=.07*math.cos(a);lift=.05*max(0,math.sin(a))
   bone('animal_leg',(side*.12,rear*.20,.32),(side*.12,rear*.20+dy,.06+lift),.045,coat)
   ell('paw',(side*.12,rear*.20+dy-.03,.05+lift),(.05,.08,.05),coat)
 if kind==9:
  ell('tail',(0,.33,.36),(.15,.29,.17),coat);ell('tail_tip',(0,.53,.42),(.10,.13,.13),blue)
  ell('crystal',(0,-.31,.29),(.04,.025,.07),blue)
 elif kind==10:
  for x in [-.11,.11]:bone('tusk',(x,-.45,.36),(x,-.49,.48),.022,ivory)
cam_data=bpy.data.cameras.new('quarterview');cam=bpy.data.objects.new('quarterview',cam_data);scene.collection.objects.link(cam);scene.camera=cam
cam_data.type='ORTHO';cam_data.ortho_scale=2.30
focus=Vector((0,0,.85));cam.location=focus+Vector((6,6,math.sqrt(24)))
cam.rotation_euler=(focus-cam.location).to_track_quat('-Z','Y').to_euler()
REPORT=[]
def bake(name,actors,cols,rows,frames,attack=False):
 atlas=Image.new('RGBA',(cols*96,rows*120))
 for actor_index,kind in enumerate(actors):
  for face,angle in enumerate([135,225,45,315,180,90,270,0]):
   for frame in range(frames):
    for o in list(BODY):bpy.data.objects.remove(o,do_unlink=True)
    BODY.clear()
    for mesh in list(bpy.data.meshes):
     if mesh.users==0:bpy.data.meshes.remove(mesh)
    phase=frame/frames*2*math.pi
    human(kind,phase,attack) if kind<9 else animal(kind,phase)
    rot=math.radians(angle)
    for o in BODY:
     o.matrix_world = Matrix.Rotation(rot,4,'Z') @ Matrix.LocRotScale(o.location.copy(),o.rotation_euler.to_quaternion(),o.scale.copy())
     base=o.data.materials[0];rgb=base.diffuse_color[:3]
     for factor in [.62,.84,1.0]:o.data.materials.append(mat(base.name+'_cel'+str(factor),tuple(c*factor for c in rgb)))
     light=Vector((-.4,-.6,1)).normalized()
     for poly in o.data.polygons:
      n=(o.matrix_world.to_3x3() @ poly.normal).normalized();v=n.dot(light)
      poly.material_index=1 if v<-.05 else 2 if v<.55 else 3
    tmp=OUT/'_frame.png';scene.render.filepath=str(tmp);bpy.ops.render.render(write_still=True)
    pic=Image.open(tmp).convert('RGBA').transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    row=(actor_index//2)*8+face if cols==8 and frames==4 else actor_index*8+face
    col=(actor_index%2)*4+frame if frames==4 else frame
    atlas.paste(pic,(col*96,row*120))
    if kind==0:
     lf,ll,lc=foot_pose(phase,1.6);rf,rl,rc=foot_pose(phase+math.pi,1.6)
     if attack:lf,ll,lc,rf,rl,rc=-.07,0,True,.07,0,True
     REPORT.append(dict(action='attack' if attack else 'walk',face=face,frame=frame,left_forward=lf,right_forward=rf,left_lift=ll,right_lift=rl,left_contact=lc,right_contact=rc))
 atlas.save(OUT/name)
def monsters():
 atlas=Image.new('RGBA',(4*96,4*120))
 for row,kind in enumerate([10,11,12,13]):
  for frame in range(4):
   for o in list(BODY):bpy.data.objects.remove(o,do_unlink=True)
   BODY.clear();animal(kind,frame/4*2*math.pi)
   for o in BODY:o.matrix_world=Matrix.Rotation(math.radians(45),4,'Z') @ Matrix.LocRotScale(o.location.copy(),o.rotation_euler.to_quaternion(),o.scale.copy())
   scene.render.filepath=str(OUT/'_frame.png');bpy.ops.render.render(write_still=True)
   atlas.paste(Image.open(OUT/'_frame.png').convert('RGBA').transpose(Image.Transpose.FLIP_LEFT_RIGHT),(frame*96,row*120))
 atlas.save(OUT/'monsters-v8.png')
def idle_frames():
 for name,kinds,frames in [('hwi-walk-v8.png',[0],8),('folk-a-v8.png',[1,2,3,4],4),('folk-b-v8.png',[5,6,7,8],4),('hwa-v8.png',[9],8)]:
  source=Image.open(OUT/name).convert('RGBA');across=2 if len(kinds)>1 else 1
  oldspan=source.width//96//across;span=frames+1
  atlas=Image.new('RGBA',(span*across*96,source.height))
  for actor,kind in enumerate(kinds):
   for face,angle in enumerate([135,225,45,315,180,90,270,0]):
    row=(actor//across)*8+face;group=actor%across
    for frame in range(frames):
     pic=source.crop(((group*oldspan+frame)*96,row*120,(group*oldspan+frame+1)*96,(row+1)*120))
     atlas.paste(pic,((group*span+frame)*96,row*120))
    for o in list(BODY):bpy.data.objects.remove(o,do_unlink=True)
    BODY.clear()
    human(kind,0,rest=True) if kind<9 else animal(kind,0)
    rot=math.radians(angle)
    for o in BODY:
     o.matrix_world=Matrix.Rotation(rot,4,'Z') @ Matrix.LocRotScale(o.location.copy(),o.rotation_euler.to_quaternion(),o.scale.copy())
     base=o.data.materials[0];rgb=base.diffuse_color[:3]
     for factor in [.62,.84,1.0]:o.data.materials.append(mat(base.name+'_cel'+str(factor),tuple(c*factor for c in rgb)))
     light=Vector((-.4,-.6,1)).normalized()
     for poly in o.data.polygons:
      v=(o.matrix_world.to_3x3() @ poly.normal).normalized().dot(light)
      poly.material_index=1 if v<-.05 else 2 if v<.55 else 3
    scene.render.filepath=str(OUT/'_frame.png');bpy.ops.render.render(write_still=True)
    atlas.paste(Image.open(OUT/'_frame.png').convert('RGBA').transpose(Image.Transpose.FLIP_LEFT_RIGHT),((group*span+frames)*96,row*120))
  atlas.save(OUT/name)
def metadata():
 bpy.context.view_layer.update()
 from bpy_extras.object_utils import world_to_camera_view
 p=world_to_camera_view(scene,cam,Vector((0,0,0)))
 q=world_to_camera_view(scene,cam,Vector((1,0,0)))
 r=world_to_camera_view(scene,cam,Vector((0,1,0)))
 data=json.loads((OUT/'rig-validation.json').read_text())
 data['root_pixel']=[p.x*96,(1-p.y)*120]
 for record in data['frames']:
  if record.get('action')=='attack':record.update(left_forward=-.07,right_forward=.07,left_lift=0,right_lift=0,left_contact=True,right_contact=True)
 data['projection']={'raw_x_pixels_per_world':(q.x-p.x)*96,'x_pixels_per_world':-(q.x-p.x)*96,'x_slope':abs((q.y-p.y)*120/((q.x-p.x)*96)),'y_slope':abs((r.y-p.y)*120/((r.x-p.x)*96)),'root_y_normalized':1-p.y}
 data['atlases']={'hwi-walk-v8.png':[9,8,8],'folk-a-v8.png':[10,16,4],'folk-b-v8.png':[10,16,4],'hwa-v8.png':[9,8,8],'hwi-attack-v8.png':[8,8,None],'monsters-v8.png':[4,4,None]}
 (OUT/'rig-validation.json').write_text(json.dumps(data,indent=2))
if '--metadata' in sys.argv:
 pass
elif '--idle-only' in sys.argv:
 idle_frames()
elif '--probe' in sys.argv:
 bake('probe.png',[0],8,8,8)
else:
 bake('hwi-walk-v8.png',[0],8,8,8)
 bake('folk-a-v8.png',[1,2,3,4],8,16,4)
 bake('folk-b-v8.png',[5,6,7,8],8,16,4)
 bake('hwa-v8.png',[9],8,8,8)
 bake('hwi-attack-v8.png',[0],8,8,8,True)
 monsters()
 idle_frames()
 (OUT/'rig-validation.json').write_text(json.dumps(dict(camera_elevation_deg=30,ground_axis_slope=.5,hero_stride_m=1.6,npc_stride_m=.9,stance_duty=.6,root_pixel=[48,98.406],directions=8,mirror_x_applied=True,frames=REPORT),indent=2))
 for o in list(BODY):bpy.data.objects.remove(o,do_unlink=True)
 BODY.clear()
 for kind in range(10):
  start=len(BODY)
  human(kind,0) if kind<9 else animal(kind,0)
  for o in BODY[start:]:o.location.x+=(kind%5)*2.5;o.location.y+=(kind//5)*3
 bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'character-source-v8.blend'),compress=True)


metadata()
