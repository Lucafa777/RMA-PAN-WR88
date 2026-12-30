"""The panel as a 3D scene. Needs Blender as a Python module (pip install bpy).

    for m in off on caps knobs; do python art/panel.py $m renders 3 64 > renders/$m.log; done
    python art/compose.py renders Assets/panel

off: everything out and dark. on: keys pressed, lamps lit. caps: the two sliders alone. knobs: the grips turning
by one tooth. Measures are in panel units (340 x 792) and match Source/ui/Skin.h: change both together.
"""
import bpy, bmesh, math, os, sys, random
from mathutils import Vector, Matrix
MODE,OUT=sys.argv[1:3]; SCALE=float(sys.argv[3]); SPP=int(sys.argv[4]); CROP=None; LIT=MODE=='on'; KN=[]; CAPS={'fader':[],'pan':[]}
W,H=340,792
F=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','Assets','BarlowSemiCondensed-')
random.seed(88)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene; col=sc.collection
P=lambda x,y,z=0:Vector(((x-W/2)/100,(H/2-y)/100,z/100))
fonts={k:bpy.data.fonts.load(F+v+'.ttf') for k,v in dict(b='SemiBold',m='Medium').items()}

def hexc(h):
    c=[int(h[i:i+2],16)/255 for i in (0,2,4)]
    return tuple((v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4) for v in c)+(1,)
def mat(name,color,rough=.5,metal=0,coat=0,emit=0,aniso=0,spec=.5):
    if name in bpy.data.materials: return bpy.data.materials[name]
    m=bpy.data.materials.new(name); m.use_nodes=True; b=m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value=hexc(color); b.inputs['Roughness'].default_value=rough; b.inputs['Metallic'].default_value=metal
    b.inputs['Coat Weight'].default_value=coat; b.inputs['Coat Roughness'].default_value=.08; b.inputs['Specular IOR Level'].default_value=spec
    if emit: b.inputs['Emission Color'].default_value=hexc(color); b.inputs['Emission Strength'].default_value=emit
    if aniso: b.inputs['Anisotropic'].default_value=aniso
    return m
def brushed(name,color,rough,stretch,axis,bump=.05,vary=.35):
    m=mat(name,color,rough,1); t=m.node_tree; n=t.nodes; l=t.links; b=n['Principled BSDF']
    co=n.new('ShaderNodeTexCoord'); mp=n.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value=stretch
    l.new(co.outputs['Object'],mp.inputs['Vector'])
    f=n.new('ShaderNodeTexNoise'); f.inputs['Scale'].default_value=1; f.inputs['Detail'].default_value=6; f.inputs['Roughness'].default_value=.75; l.new(mp.outputs[0],f.inputs['Vector'])
    r=n.new('ShaderNodeMapRange'); r.inputs['From Min'].default_value=.3; r.inputs['From Max'].default_value=.7
    r.inputs['To Min'].default_value=1-vary; r.inputs['To Max'].default_value=1+vary; l.new(f.outputs[0],r.inputs['Value'])
    mx=n.new('ShaderNodeVectorMath'); mx.operation='SCALE'; mx.inputs[0].default_value=hexc(color)[:3]; l.new(r.outputs[0],mx.inputs['Scale']); l.new(mx.outputs[0],b.inputs['Base Color'])
    bp=n.new('ShaderNodeBump'); bp.inputs['Strength'].default_value=bump; bp.inputs['Distance'].default_value=.01; l.new(f.outputs[0],bp.inputs['Height']); l.new(bp.outputs[0],b.inputs['Normal'])
    b.inputs['Anisotropic'].default_value=.85
    if axis=='X': tg=n.new('ShaderNodeCombineXYZ'); tg.inputs[0].default_value=1
    else: tg=n.new('ShaderNodeTangent'); tg.direction_type='RADIAL'; tg.axis='Z'
    l.new(tg.outputs[0],b.inputs['Tangent'])
    return m
STEEL=brushed('steel','3e3e40',.42,(.7,150,1),'X',.10,.62)
STEEL.node_tree.nodes['Principled BSDF'].inputs['Metallic'].default_value=.38
BLACK=mat('black','151516',.55,spec=.3); SOFT=mat('soft','1c1c1d',.7,spec=.25); GLOSS=mat('gloss','0b0b0c',.18,coat=.6); HOLE=mat('hole','020202',.9)
CHROME=mat('chrome','c9c9cc',.16,1); INK=mat('ink','ece6d8',.6,emit=.38); DIM=mat('dim','bdb8ac',.6,emit=.42); WHITE=mat('white','fbf8f0',.45); REDINK=mat('redink','e8402c',.5,emit=.3)
AMB=mat('amber','ffab38',.5,emit=.95)

def obj(name,me,m,loc=(0,0,0),smooth=True):
    o=bpy.data.objects.new(name,me); o.location=loc; col.objects.link(o)
    if m: me.materials.append(m)
    if smooth:
        for p in me.polygons: p.use_smooth=True
    return o
def lathe(name,prof,m,loc,seg=128,flute=None,sharp=35):
    """prof: list of (r,z) in px, outside bottom to centre top. flute(angle, r, z)->r"""
    bm=bmesh.new(); rings=[]
    for r,z in prof:
        if r<=0: rings.append([bm.verts.new((0,0,z/100))]); continue
        rings.append([bm.verts.new(((flute(a,r,z) if flute else r)/100*math.cos(a),(flute(a,r,z) if flute else r)/100*math.sin(a),z/100)) for a in (2*math.pi*i/seg for i in range(seg))])
    for A,B in zip(rings,rings[1:]):
        for i in range(seg):
            j=(i+1)%seg
            if len(B)==1: bm.faces.new((A[i],A[j],B[0]))
            else: bm.faces.new((A[i],A[j],B[j],B[i]))
    bm.normal_update(); me=bpy.data.meshes.new(name); bm.to_mesh(me); bm.free(); o=obj(name,me,m,loc)
    me.set_sharp_from_angle(angle=math.radians(sharp)); return o
def box(name,x,y,w,h,z0,z1,m,bev=1.2,seg=3,loc=None):
    bpy.ops.mesh.primitive_cube_add(size=1); o=bpy.context.object; o.name=name
    o.scale=(w/100,h/100,(z1-z0)/100); o.location=P(x+w/2,y+h/2,(z0+z1)/2)
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    o.data.materials.append(m)
    if bev:
        b=o.modifiers.new('b','BEVEL'); b.width=bev/100; b.segments=seg; b.limit_method='NONE'
        for p in o.data.polygons: p.use_smooth=True
        o.modifiers.new('n','WEIGHTED_NORMAL')
    return o
def text(s,x,y,size,m=INK,font='m',al='CENTER',z=.25,track=1.0):
    if size<12: size=size*1.1
    c=bpy.data.curves.new('t','FONT'); c.body=s; c.font=fonts[font]; c.size=size/100*1.0; c.align_x=al; c.align_y='CENTER'; c.space_character=track; c.materials.append(m)
    o=bpy.data.objects.new('t',c); o.location=P(x,y,z); col.objects.link(o); return o
def bar(x,y,l,w,ang,m,z=.2):
    """printed line centred at x,y, long axis at ang (0 = up, clockwise)"""
    me=bpy.data.meshes.new('bar'); a=w/200; b=l/200
    me.from_pydata([(-a,-b,0),(a,-b,0),(a,b,0),(-a,b,0)],[],[(0,1,2,3)]); o=obj('bar',me,m,P(x,y,z),False); o.rotation_euler=(0,0,-ang); return o
polar=lambda x,y,r,a:(x+r*math.sin(a),y-r*math.cos(a))
SW=math.radians(135)

def ticks(x,y,r,n=11,major=5,l=(4,6.5)):
    for i in range(n):
        a=-SW+2*SW*i/(n-1); big=i%major==0; L=l[1] if big else l[0]
        px,py=polar(x,y,r+L/2,a); bar(px,py,L,1.3 if big else .9,a,INK if big else DIM)
def knob(x,y,r,cap,val,big=True):
    ang=0; loc=P(x,y,0); teeth=16 if r>18 else 14
    lathe('washer',[(r*1.03,0),(r*1.03,.8),(r*.9,1.2),(0,1.2)],HOLE,loc)
    fl=lambda a,rr,z:rr-(.5+.5*math.cos(teeth*a))**4*r*.085*min(1,max(0,(rr-r*.7)/(r*.2)))
    k=lathe('skirt',[(r*.99,1.2),(r,2.2),(r*.975,r*.5),(r*.95,r*.58),(r*.90,r*.63),(r*.74,r*.65),(0,r*.65)],BLACK,loc,teeth*18,fl); KN.append((x,y,r,teeth,k))
    if cap:
        cm=mat('cap'+cap,cap,.72,spec=.18)
        lathe('cap',[(r*.70,r*.60),(r*.70,r*.74),(r*.68,r*.775),(r*.655,r*.785),(r*.62,r*.782),(r*.59,r*.765),(0,r*.765)],cm,loc)
    else:
        lathe('top',[(r*.72,r*.60),(r*.71,r*.80),(r*.66,r*.86),(r*.58,r*.87),(0,r*.84)],SOFT,loc)
def selector(x,y,r,cap,labels,idx,step=36):
    n=len(labels)
    for i,s in enumerate(labels):
        a=math.radians((i-(n-1)/2)*step); bx,by=polar(x,y,r+5,a); bar(bx,by,4.5,1.2,a,INK)
    val=.5+math.radians((idx-(n-1)/2)*step)/(2*SW); knob(x,y,r,cap,val)
def led(x,y,r,color,on,w=None):
    lathe('bez',[(r+1.7,0),(r+1.7,1.0),(r+1.1,1.5),(r+.3,1.3),(r+.2,0)],mat('bez','2a2a2b',.3,1),P(x,y,0),48)
    m=mat(f'led{color}{on}',color,.2,coat=.6,emit=1.15) if on else mat(f'led{color}{on}',{'ff3b26':'3c0c08','ffa52e':'3d2608','4fe06a':'0c3214'}[color],.18,coat=1)
    lathe('dome',[(r,.2)]+[(r*math.cos(t),.2+r*.55*math.sin(t)) for t in (math.pi/2*i/8 for i in range(1,8))]+[(0,.2+r*.55)],m,P(x,y,0),48)
    if on: glow(x,y,r*4.2,color)
def glow(x,y,R,color,s=.55):
    m=bpy.data.materials.get('glow'+color)
    if not m:
        m=bpy.data.materials.new('glow'+color); m.use_nodes=True; t=m.node_tree; n=t.nodes; n.clear(); l=t.links
        o=n.new('ShaderNodeOutputMaterial'); mix=n.new('ShaderNodeAddShader'); e=n.new('ShaderNodeEmission'); tr=n.new('ShaderNodeBsdfTransparent'); e.inputs[0].default_value=hexc(color)
        co=n.new('ShaderNodeTexCoord'); g=n.new('ShaderNodeTexGradient'); g.gradient_type='QUADRATIC_SPHERE'; mu=n.new('ShaderNodeMath'); mu.operation='MULTIPLY'; mu.inputs[1].default_value=s
        l.new(co.outputs['Object'],g.inputs[0]); l.new(g.outputs[1],mu.inputs[0]); l.new(mu.outputs[0],e.inputs[1]); l.new(e.outputs[0],mix.inputs[0]); l.new(tr.outputs[0],mix.inputs[1]); l.new(mix.outputs[0],o.inputs[0])
    bpy.ops.mesh.primitive_circle_add(vertices=48,radius=1,fill_type='NGON'); o=bpy.context.object; o.scale=(R/100,)*3; o.location=P(x,y,4); o.data.materials.append(m)
    o.visible_shadow=False; o.visible_glossy=False; o.visible_diffuse=False
def button(x,y,w,h,label,on=None,color='ffa52e',size=11):
    box('well',x-1.8,y-1.8,w+3.6,h+3.6,-1,.5,HOLE,1.2)
    top=2.4 if LIT else 5
    box('key',x,y,w,h,-1,top,mat('key','242425',.45,coat=.1),1.5,4)
    if on is None: text(label,x+w/2,y+h/2,size,INK,'b',z=top+.12)
    else:
        text(label,x+w/2,y+h/2+4.2,size,INK,'b',z=top+.12)
        m=mat(f'pip{color}{on}',color if on else '3a2a12',.3,emit=1.3 if on else 0); box('pip',x+w/2-6,y+4.5,12,2.6,top-.5,top+.5,m,.6)
        if on: glow(x+w/2,y+6,13,color,.4)
def screw(x,y,a):
    lathe('scr',[(6.4,0),(6.4,1.0),(5.6,2.0),(3.4,2.7),(0,2.9)],mat('screw','8c8d92',.42,.6),P(x,y,0),64)
    for d in (0,math.pi/2): bar(x,y,7.4,1.7,a+d,HOLE,3.3)
def rule(x0,x1,y): 
    bar((x0+x1)/2,y,x1-x0,.8,math.pi/2,mat('rule','77746c',.7))
def title(s,x,y): text(s,x,y,10.5,DIM,'b',track=1.12)

# ---- chassis: outer frame and face
box('frame',-1,-1,W+2,H+2,-14,-5,mat('frame','0c0c0d',.4,1),3)
box('face',5,5,W-10,H-10,-6,0,STEEL,1.6,4)
for sx in (17,W-17):
    for sy in (17,H-17): screw(sx,sy,random.random()*3)
# name
text('RMA',32,25,25,REDINK,'b','LEFT'); text('PAN-WR88',78,25,25,INK,'b','LEFT')
text('CHANNEL STRIP',W-32,27,9.2,DIM,'m','RIGHT',track=1.1)
# preset window
button(16,46,24,24,'<',size=14); button(248,46,24,24,'>',size=14); button(280,46,44,24,'SAVE',size=11)
box('winrim',45,45,198,26,-1,1.4,mat('rim','151516',.3,1),1.4); box('win',48,48,192,20,-1,1.6,mat('glass','0c0905',.35,spec=.2),.6)


A0,A1,B0,B1=18,146,162,322; AC=(A0+A1)/2; BC=(B0+B1)/2
bar(154,(86+774)/2,774-86,1.2,0,mat('rule','77746c',.7))
IVORY=mat('ivory','bfb59c',.62,spec=.25); PRINT=mat('print','1d1a17',.7)
def ikey(cx,cy,w,h,label,on,color='ffa52e',size=10.5):
    """ivory console key in a black frame, lamp above; an engaged key sits lower"""
    led(cx,cy-h/2-10,3.0,color,on)
    box('kwell',cx-w/2-2.4,cy-h/2-2.4,w+4.8,h+4.8,-1,1.6,mat('kframe','0d0d0e',.5),1.4)
    top=4.6 if on else 9
    box('ikey',cx-w/2,cy-h/2,w,h,-1,top,IVORY,1.6,4); text(label,cx,cy,size,PRINT,'b',z=top+.1)
# ---- INPUT
title('INPUT',BC,90)
for i,t in enumerate(('LINE','PAD','MIC')): ikey(BC+(i-1)*52,128,42,20,t,LIT)
rule(B0,B1,154)
# ---- BIAS
title('BIAS',BC,170); ticks(BC,214,25.5); knob(BC,214,23,'d8d0bf',.5)
text('COLD',BC-28,243,8.8,DIM); text('HOT',BC+28,243,8.8,DIM)
rule(B0,B1,260)
# ---- EQ
text('EQUALIZER',B0,284,10.5,DIM,'b','LEFT',track=1.12); ikey(B1-22,289,42,18,'EQ IN',LIT,size=10)
for y,name,c,v,labs,i in ((350,'HIGH','3f78a8',.62,('4','8','12'),1),(443,'MID','4c8f63',.44,None,0),(536,'LOW','c98a2c',.58,('60','120','240'),0)):
    x=B0+36; title(name,x,y-42); ticks(x,y,27.5); knob(x,y,25,c,v)
    text('-12',x-27,y+29,8.8,DIM); text('+12',x+27,y+29,8.8,DIM)
    fx=B1-34
    if labs: selector(fx,y+6,16,c,labs,i,48); text('kHz' if name=='HIGH' else 'Hz',fx,y+31,8.8,DIM)
    else:
        ticks(fx,y+4,18.5,7,3,(3,5)); knob(fx,y+4,16,c,.55); text('.4',fx-19,y+25,8.8,DIM); text('6.3',fx+19,y+25,8.8,DIM); text('kHz',fx,y+32,8.8,DIM)
rule(B0,B1,580)
# ---- LOW CUT, PHASE
title('LOW CUT',BC-40,595); ikey(BC-40,630,46,20,'80 Hz',LIT)
title('PHASE',BC+40,595); ikey(BC+40,630,46,20,'Ø',LIT,size=13)
rule(B0,B1,656)
# ---- OVERSAMPLING
title('OVERSAMPLING',BC,672); selector(BC,728,16,None,('OFF','2x','4x','8x'),2,46)
import bisect
T=[(-70,0),(-60,.04),(-40,.14),(-30,.25),(-20,.38),(-10,.55),(0,.78),(10,1)]
def pos(db):
    for (a,p),(b,q) in zip(T,T[1:]):
        if db<=b: return p+(q-p)*(db-a)/(b-a)
FX=70; top,bot=128,578; fy=lambda db:bot-pos(db)*(bot-top)
title('VOLUME',FX,90); title('dB',122,90)
box('slotrim',FX-6,top-22,12,bot-top+44,-1,.5,mat('slotrim','303133',.3,1),1.2)
box('slot',FX-3.6,top-19,7.2,bot-top+38,-1,.8,HOLE,1)
for db in (10,5,0,-5,-10,-15,-20,-25,-30,-40,-60,-70):
    big=db%10==0 and db!=-60; L=9 if big else 6; m=REDINK if db==0 else INK if big else DIM
    bar(FX-17-L/2,fy(db),L,1.6 if db==0 else 1.1,math.pi/2,m); bar(FX+17+L/2,fy(db),L,1.6 if db==0 else 1.1,math.pi/2,m)
    if big: text('OFF' if db==-70 else str(abs(db)),FX-28,fy(db),10 if db!=-70 else 8.6,m,'b' if db==0 else 'm','RIGHT')
# cap, side profile extruded across the width
def fadercap(x,y,w,h,color):
    prof=[(-h/2,4),(-h/2,15),(-h/2+2,18.5),(-h/2+6,20)]
    n=5
    for i in range(n):   # ribs
        a=-h/2+7+i*4.1; prof+= [(a,20-i*.7),(a+2.3,19.8-i*.7),(a+2.7,18-i*.7),(a+3.7,17.9-i*.7)]
    prof+=[(-3.6,16),(-2.2,14.4),(0,13.9)]
    prof=prof+[(-a,z) for a,z in reversed(prof[:-1])]
    me=bpy.data.meshes.new('cap'); N=len(prof); V=[(s*w/200,-a/100,z/100) for s in (-1,1) for a,z in prof]
    Fs=[(i,i+1,N+i+1,N+i) for i in range(N-1)]+[tuple(range(N-1,-1,-1)),tuple(range(N,2*N))]
    me.from_pydata(V,[],Fs); me.update(); bm=bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); bm.to_mesh(me); bm.free()
    o=obj('fader',me,mat('faderred',color,.6,spec=.25),P(x,y,0),False); b=o.modifiers.new('b','BEVEL'); b.width=.009; b.segments=3; b.angle_limit=math.radians(30); 
    for p in me.polygons: p.use_smooth=True
    me.set_sharp_from_angle(angle=math.radians(50)); o.modifiers.new('w','WEIGHTED_NORMAL'); CAPS['fader'].append(o)
    ln=box('line',x-w/2+.2,y-1.3,w-.4,2.6,13,14.6,WHITE,.3)
    CAPS['fader'].append(ln)
fadercap(FX,fy(0),30,58,'b3150f')
# meter
lv=[0,-2,-4,-6,-9,-12,-15,-18,-22,-26,-30,-36,-42,-50]
for i,d in enumerate(lv):
    y=top+(bot-top)*i/(len(lv)-1); c='ff3b26' if d>=0 else 'ffa52e' if d>=-9 else '4fe06a'
    for x,th in ((110,-9),(134,-12)): led(x,y,3.6,c,LIT and x<120)
    text(str(abs(d)),122,y,9,INK)
text('L',110,594,9.5,DIM,'b'); text('R',134,594,9.5,DIM,'b')
# ---- PAN: small horizontal fader
rule(A0,A1,610)
title('PAN',AC,624)
PY=650
box('ptrim',AC-46,PY-4.6,92,9.2,-1,.5,mat('slotrim','303133',.3,1),1.2); box('pslot',AC-43.5,PY-2.4,87,4.8,-1,.8,HOLE,1)
for i in range(11):
    big=i in(0,5,10); bar(AC-36+7.2*i,PY-12.5+(0 if big else 1),6 if big else 4,1.2 if big else .9,0,INK if big else DIM)
text('L',AC-55,PY,11.5,INK,'b'); text('R',AC+55,PY,11.5,INK,'b')
CAPS['pan']=[box('pcap',AC-6.5,PY-10,13,20,1.5,12,mat('pcap','1a1a1b',.6,spec=.3),1.8,4),box('pcap2',AC-3.4,PY-9.4,6.8,18.8,10,13.6,mat('pcap','1a1a1b',.6),1.2,3),box('pline',AC-.9,PY-9.2,1.8,18.4,13,14.1,WHITE,.2)]
rule(A0,A1,676)
# ---- GAIN: twin of the oversampling knob
title('GAIN',66,692); ticks(66,732,18.5,9,2,(3.5,5.5)); knob(66,732,16,None,.25)
text('-12',42,757,8.8,DIM); text('+36',90,757,8.8,DIM)
led(124,726,4.4,'ff3b26',LIT); text('PEAK',124,742,9,INK,'b')

# ---- light
def area(loc,rot,sx,sy,e,c=(1,1,1)):
    L=bpy.data.lights.new('a','AREA'); L.shape='RECTANGLE'; L.size=sx; L.size_y=sy; L.energy=e; L.color=c
    o=bpy.data.objects.new('a',L); o.location=loc; o.rotation_euler=rot; col.objects.link(o); return o
def aim(loc,to,*a):
    return area(loc,(Vector(to)-Vector(loc)).to_track_quat('-Z','Y').to_euler(),*a)
aim((-4.2,12.5,10.5),(0,0,0),2.0,1.5,4100,(1,.97,.93))
aim((4.5,-3.5,7),(0,-.5,0),4,4,12,(.85,.92,1))
aim((0,2.5,11),(0,0,0),5.5,1.6,25)
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.75,.8,.9,1); w.node_tree.nodes['Background'].inputs[1].default_value=.16

cam=bpy.data.cameras.new('c'); cam.type='ORTHO'; cam.ortho_scale=(H)/100; co=bpy.data.objects.new('c',cam); co.location=(0,0,20); col.objects.link(co); sc.camera=co
sc.render.engine='CYCLES'; cy=sc.cycles; cy.device='CPU'; cy.samples=SPP; cy.use_denoising=True; cy.denoiser='OPENIMAGEDENOISE'; cy.max_bounces=6; cy.caustics_reflective=False; cy.caustics_refractive=False; cy.use_adaptive_sampling=True; cy.adaptive_threshold=.02
r=sc.render; r.resolution_x=int(W*SCALE); r.resolution_y=int(H*SCALE); r.resolution_percentage=100; r.threads_mode='AUTO'
sc.view_settings.view_transform='Standard'; sc.view_settings.look='None'; sc.view_settings.exposure=float(__import__('os').environ.get('EXPO','0'))

r.image_settings.file_format='PNG'; r.image_settings.color_mode='RGBA'; r.use_persistent_data=True
def shoot(name,crop=None):
    r.use_border=r.use_crop_to_border=bool(crop)
    if crop: r.border_min_x=crop[0]/W; r.border_max_x=crop[2]/W; r.border_min_y=1-crop[3]/H; r.border_max_y=1-crop[1]/H
    r.filepath=OUT+'/'+name+'.png'; bpy.ops.render.render(write_still=True)
allcaps=CAPS['fader']+CAPS['pan']
for o in allcaps: o.hide_render=True
if MODE in('off','on'): shoot(MODE)
if MODE=='knobs':
    for i,(x,y,rr,teeth,k) in enumerate(KN):
        m=rr*1.03; crop=(round(x-m-5),round(y-m-5),round(x+m+20),round(y+m+27)); print('KNOB',i,x,y,rr,teeth,crop,flush=True)
        for f in range(1,8): k.rotation_euler=(0,0,-2*math.pi/teeth*f/8); shoot(f'k{i}_{f}',crop)
        k.rotation_euler=(0,0,0)
if MODE=='caps':
    keep={'face','frame'}
    for o in col.objects:
        if o.type in('MESH','FONT') and o.name not in keep and o not in allcaps: o.hide_render=True
    for n,crop in (('fader',(FX-24,int(fy(0))-36,FX+44,int(fy(0))+64)),('pan',(int(AC)-16,PY-16,int(AC)+28,PY+36))):
        print('CAP',n,crop,(FX,fy(0)) if n=='fader' else (AC,PY),flush=True)
        shoot(n+'_none',crop)
        for o in CAPS[n]: o.hide_render=False
        shoot(n+'_with',crop); r.film_transparent=True
        for q in keep: bpy.data.objects[q].visible_camera=False
        shoot(n+'_mask',crop); r.film_transparent=False
        for q in keep: bpy.data.objects[q].visible_camera=True
        for o in CAPS[n]: o.hide_render=True
