"""Estende bikepush13.ifp com 4 clipes (13..16) usando clipes reais do ped.ifp do GTA SA:
13 push_step_in  (passo de caminhada ate a moto, WALK_start)
14 push_exit_step (passo para tras ao sair)
15 push_walkin   (parado -> empurrando)
16 push_walkout  (empurrando -> parado)
uso: make_more.py ped.ifp bikepush13.ifp out.ifp"""
import struct as s, numpy as np, sys
from pathlib import Path
def parse(path):
 b=Path(path).read_bytes(); assert b[:4]==b'ANP3'; p=36; clips={}; raw={}; order=[]
 for i in range(s.unpack_from('<I',b,32)[0]):
  st0=p; n=b[p:p+24].split(b'\0')[0].decode(); cnt,sz,fl=s.unpack_from('<III',b,p+24); p+=36; tracks={}
  for j in range(cnt):
   name=b[p:p+24].split(b'\0')[0].decode(); typ,num,bid=s.unpack_from('<III',b,p+24); p+=36; st={3:10,4:16}[typ]; r=b[p:p+num*st];p+=num*st
   tracks[bid]=(name,typ,np.array(list(s.iter_unpack('<5h' if typ==3 else '<8h',r)),dtype=float))
  clips[n]=tracks; raw[n]=b[st0:p]; order.append(n)
 assert p==len(b); return clips,raw,order
ped,_,_=parse(sys.argv[1]); mine,raw,order=parse(sys.argv[2])
assert len(order)==13
walk=ped['WALK_shuffle']; wstart=ped['WALK_start']; template=ped['WALK_civi']; standing=ped['Turn_L']; grip=ped['DRIVE_BOAT']
arms=set(range(21,27))|set(range(31,37)); lower={41,42,43,44,51,52,53,54,0,1}
def mix(x,y,f):
 x=x.copy(); y=y.copy()
 if np.dot(x[:4],y[:4])<0:y[:4]*=-1
 r=x*(1-f)+y*f; r[:4]*=4096/np.linalg.norm(r[:4]); return r
def sample(track,t):
 a=track[2]; t=np.clip(t,0,a[-1,4]); j=min(np.searchsorted(a[:,4],t,side='right'),len(a)-1); i=max(0,j-1); f=(t-a[i,4])/(a[j,4]-a[i,4]) if a[j,4]>a[i,4] else 0
 return mix(a[i],a[j],f)
def rest(bid,held):
 x=sample(standing.get(bid,template[bid]),0)
 if held and bid in arms and bid in grip: x[:4]=sample(grip[bid],0)[:4]
 if held and bid in {2,3} and bid in grip: x[:4]=mix(x,sample(grip[bid],0),0.30)[:4]
 return x
def name(n):return n.encode().ljust(24,b'\0')
def sm(f):return f*f*(3-2*f)
def make(n,dur,mode):
 times=sorted(set(range(0,dur,2))|{dur}); ts=[]
 for bid,(bn,typ,a) in template.items():
  frames=[];prev=None
  for t in times:
   f=t/dur; env=np.sin(np.pi*f)
   x=rest(bid,False)
   wsT=lambda ph: sample(wstart[bid],wstart[bid][2][-1,4]*ph) if bid in wstart else x
   if mode=='stepin':          # um passo de caminhada ate a moto, volta a pose parada (bracos balancam junto)
    w=wsT(0.55*f)
    if bid in lower or bid in {2,3,4,5} or bid in arms: x=mix(x,w,0.9*env if bid in lower else 0.5*env)
   elif mode=='exitstep':      # passo para tras ao se afastar da moto
    w=wsT(0.55*(1-f))
    if bid in lower or bid in {2,3,4,5} or bid in arms: x=mix(x,w,0.9*env if bid in lower else 0.5*env)
   elif mode=='walkin':        # parado segurando o guidao -> pernas entram no ciclo de caminhada
    h=rest(bid,True); x=h
    if bid in lower and bid in walk: x=mix(h,sample(walk[bid],72*(0.0+0.30*f)),sm(f))
    elif bid in {2,3,4,5} and bid in walk: x=mix(h,sample(walk[bid],72*0.3*f),0.2*sm(f))
   elif mode=='walkout':       # caminhada -> parado segurando o guidao
    h=rest(bid,True); x=h
    if bid in lower and bid in walk: x=mix(h,sample(walk[bid],72*(0.70+0.30*f)),1-sm(f))
    elif bid in {2,3,4,5} and bid in walk: x=mix(h,sample(walk[bid],72*(0.70+0.30*f)),0.2*(1-sm(f)))
   if bid==0:x[5:7]=0
   if prev is not None and np.dot(prev,x[:4])<0:x[:4]*=-1
   prev=x[:4].copy();x[4]=t
   frames.append(s.pack('<8h' if typ==4 else '<5h',*np.rint(x[:8 if typ==4 else 5]).astype(int)))
  data=b''.join(frames);ts.append((name(bn)+s.pack('<III',typ,len(times),bid),data))
 return name(n)+s.pack('<III',len(ts),sum(len(d) for h,d in ts),1)+b''.join(h+d for h,d in ts)
new=[make('push_step_in',48,'stepin'),make('push_exit_step',48,'exitstep'),make('push_walkin',30,'walkin'),make('push_walkout',30,'walkout')]
out=[raw[n] for n in order]+new
body=name('bikepush')+s.pack('<I',len(out))+b''.join(out)
f=b'ANP3'+s.pack('<I',len(body))+body
Path(sys.argv[3]).write_bytes(f)
chk,_,o2=parse(sys.argv[3]); print(len(f),o2)
for n in o2[13:]:
 assert set(chk[n].keys())==set(template.keys())
