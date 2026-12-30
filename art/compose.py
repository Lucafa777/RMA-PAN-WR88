"""Turns the renders of panel.py into the pictures that the plugin embeds. Usage: compose.py <renders> <Assets/panel>"""
import sys, numpy as np, re
from PIL import Image
R,O=sys.argv[1:3]; D=3
L=lambda n:np.asarray(Image.open(f'{R}/{n}.png').convert('RGBA')).astype(np.float32)/255
def jpg(a,n): Image.fromarray((np.clip(a,0,1)*255+.5).astype('uint8')[...,:3]).save(f'{O}/{n}.jpg',quality=93,subsampling=0,optimize=True)
def png(a,n): Image.fromarray((np.clip(a,0,1)*255+.5).astype('uint8')).save(f'{O}/{n}.png',optimize=True)
off,on=L('off')[...,:3],L('on')[...,:3]; jpg(off,'panel')
def feather(h,w,m=9):
    f=lambda n:np.clip(np.minimum(np.arange(n)+.5,n-np.arange(n)-.5)/m,0,1); a=np.minimum.outer(f(h),f(w)); return (a*a*(3-2*a))[...,None]
# lit keys: only the areas in use, the rest black
keys=np.zeros_like(off)
for x,y,w,h in ((164,96,52,57),(216,96,52,57),(268,96,56,57),(268,255,60,58),(166,600,75,55),(246,600,78,55),(13,43,31,33),(245,43,31,33),(277,43,53,33)):
    s=np.s_[y*D:(y+h)*D,x*D:(x+w)*D]; f=feather(h*D,w*D,6); keys[s]=off[s]*(1-f)+on[s]*f
jpg(keys,'keys')
# lamps: the light they add, as a picture with transparency
cells=[]
for cx,cy,reach in ((110,128+450*8/13,16),(110,128+450*2/13,16),(110,128,16),(124,726,18.5)):
    x0,y0=round((cx-19)*D),round((cy-19)*D); s=np.s_[y0:y0+38*D,x0:x0+38*D]; a,b=off[s],np.maximum(on[s],off[s])
    al=((b-a)/np.maximum(1-a,1e-3)).max(-1); yy,xx=np.mgrid[:38*D,:38*D]; rr=np.hypot(xx/D+x0/D-cx,yy/D+y0/D-cy); al*=np.clip((reach-rr)/2.5,0,1); al[al<.012]=0
    b=b*1.0; far=rr>(6.4 if cy>700 else 5.4)      # the print beside a lamp leaves traces: use the clean half of the glow for both
    if cy>700: al,b,a=[np.where(far if q.ndim==2 else far[...,None],np.where((yy<19*D) if q.ndim==2 else (yy<19*D)[...,None],q,q[::-1]),q) for q in (al,b,a)]
    else: al,b,a=[np.where(far if q.ndim==2 else far[...,None],np.where((xx<19*D) if q.ndim==2 else (xx<19*D)[...,None],q,q[:,::-1]),q) for q in (al,b,a)]
    c=np.where(al[...,None]>0,(b-a*(1-al[...,None]))/np.maximum(al[...,None],1e-3),0); cells.append(np.dstack([np.clip(c,0,1),al]))
png(np.hstack(cells),'lamps')
# knobs
for l in open(f'{R}/knobs.log'):
    m=re.match(r'KNOB (\d+) .*\((\d+), (\d+), (\d+), (\d+)\)',l)
    if not m: continue
    i,x0,y0,x1,y1=map(int,m.groups()); base=off[y0*D:y1*D,x0*D:x1*D]; f=feather(*base.shape[:2]); fr=[base]
    for k in range(1,8):
        t=L(f'k{i}_{k}')[...,:3]; assert t.shape==base.shape,(t.shape,base.shape); fr.append(base*(1-f)+t*f)
    jpg(np.hstack(fr),f'knob{i}'); print(i,(x0,y0,x1,y1))
# caps with their own shadow
for n,o in (('fader','volume'),('pan','pan')):
    a,b,m=L(n+'_none')[...,:3],L(n+'_with')[...,:3],L(n+'_mask'); al=m[...,3]
    from scipy.ndimage import gaussian_filter
    sh=1-np.clip((gaussian_filter(b,(1.5,1.5,0)).mean(-1)+.004)/(gaussian_filter(a,(1.5,1.5,0)).mean(-1)+.004),0,1); sh=np.clip((sh-.03)/.97,0,1)
    f=feather(*al.shape,8)[...,0]; sh*=f; A=al+(1-al)*sh; c=m[...,:3]*al[...,None]/np.maximum(A[...,None],1e-3)
    png(np.dstack([c,A]),o); print(o,al.shape,sh.max())
