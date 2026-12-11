"""Deriva clipes de transicao extras a partir do bikepush.ifp (7 clipes) -> 13 clipes."""
import struct as s, numpy as np, sys
from pathlib import Path
b=Path(sys.argv[1]).read_bytes(); assert b[:4]==b'ANP3'; p=36; clips={}; order=[]
for i in range(s.unpack_from('<I',b,32)[0]):
 n=b[p:p+24].split(b'\0')[0].decode(); cnt,sz,fl=s.unpack_from('<III',b,p+24); p+=36; tracks={}
 for j in range(cnt):
  name=b[p:p+24].split(b'\0')[0].decode(); typ,num,bid=s.unpack_from('<III',b,p+24); p+=36; st={3:10,4:16}[typ]; raw=b[p:p+num*st];p+=num*st
  tracks[bid]=(name,typ,np.array(list(s.iter_unpack('<5h' if typ==3 else '<8h',raw)),dtype=float))
 clips[n]=tracks; order.append(n)
assert p==len(b) and len(order)==7
def mix(x,y,f):
 x=x.copy(); y=y.copy()
 if np.dot(x[:4],y[:4])<0:y[:4]*=-1
 r=x*(1-f)+y*f; r[:4]*=4096/np.linalg.norm(r[:4]); return r
def sample(track,t):
 a=track[2]; t=np.clip(t,0,a[-1,4]); j=min(np.searchsorted(a[:,4],t,side='right'),len(a)-1); i=max(0,j-1); f=(t-a[i,4])/(a[j,4]-a[i,4]) if a[j,4]>a[i,4] else 0
 return mix(a[i],a[j],f)
def name(n):return n.encode().ljust(24,b'\0')
def dur(c): return int(next(iter(clips[c].values()))[2][-1,4])
def make(n,dur_,src,p0,p1,blend_from=None):
 """amostra clipe src de fase p0..p1 em dur_ ticks; blend_from=(clip,fase,k): mistura inicial com pose de outro clipe"""
 d=dur(src); times=sorted(set(range(0,dur_,2))|{dur_}); ts=[]
 for bid,(bn,typ,a) in clips[src].items():
  frames=[];prev=None
  for t in times:
   f=t/dur_; ph=p0+(p1-p0)*f; sm=f*f*(3-2*f)
   x=sample(clips[src][bid],ph*d)
   if blend_from:
    c,phase,k=blend_from; y=sample(clips[c][bid],phase*dur(c)); x=mix(y,x,min(1,f*k))
   if bid==0:x[5:7]=0
   if prev is not None and np.dot(prev,x[:4])<0:x[:4]*=-1
   prev=x[:4].copy();x[4]=t
   frames.append(s.pack('<8h' if typ==4 else '<5h',*np.rint(x[:8 if typ==4 else 5]).astype(int)))
  data=b''.join(frames);ts.append((name(bn)+s.pack('<III',typ,len(times),bid),data))
 return name(n)+s.pack('<III',len(ts),sum(len(d_) for h,d_ in ts),1)+b''.join(h+d_ for h,d_ in ts)
def keep(n):
 t=clips[n]; ts=[]
 for bid,(bn,typ,a) in t.items():
  data=b''.join(s.pack('<8h' if typ==4 else '<5h',*np.rint(r[:8 if typ==4 else 5]).astype(int)) for r in a)
  ts.append((name(bn)+s.pack('<III',typ,len(a),bid),data))
 return name(n)+s.pack('<III',len(ts),sum(len(d_) for h,d_ in ts),1)+b''.join(h+d_ for h,d_ in ts)
out=[
 make('push_start',60,'push_start',0.5,1.0),      # metade final: apoia as maos no guidao
 keep('push_idle'),keep('push_walk'),keep('push_back'),keep('push_left'),keep('push_right'),
 make('push_end',54,'push_end',0.5,1.0),          # metade final: volta ao normal
 make('push_reach',66,'push_start',0.0,0.5),      # parado -> estica o braco
 make('push_leave',48,'push_end',0.0,0.5),        # solta o guidao
 make('push_lin_l',28,'push_left',0.0,0.25),      # entra na inclinacao esquerda
 make('push_lin_r',28,'push_right',0.0,0.25),
 make('push_lout_l',28,'push_left',0.75,1.0),     # sai da inclinacao esquerda
 make('push_lout_r',28,'push_right',0.75,1.0),
]
body=name('bikepush')+s.pack('<I',len(out))+b''.join(out)
f=b'ANP3'+s.pack('<I',len(body))+body
Path(sys.argv[2]).write_bytes(f)
# valida
p=36; names=[]
for i in range(len(out)):
 names.append(f[p:p+24].split(b'\0')[0].decode()); cnt,sz,fl=s.unpack_from('<III',f,p+24); p+=36; tot=0
 for j in range(cnt):
  typ,num,bid=s.unpack_from('<III',f,p+24); p+=36; st={3:10,4:16}[typ]; tot+=num*st; p+=num*st
 assert tot==sz
assert p==len(f); print(len(f),names)
