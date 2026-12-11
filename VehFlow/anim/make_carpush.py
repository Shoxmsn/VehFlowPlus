"""Gera carpush.ifp procedural para empurrar carros (Stage 2).
Versao sem numpy - usa math puro.
"""
import struct as s
import math
from pathlib import Path

def name(n): return n.encode().ljust(24, b'\0')

def pack_frame(typ, vals):
    if typ == 3:
        return s.pack('<5h', *[int(round(v)) for v in vals[:5]])
    else:
        return s.pack('<8h', *[int(round(v)) for v in vals[:8]])

def quat_from_euler(x, y, z):
    cx, sx = math.cos(x/2), math.sin(x/2)
    cy, sy = math.cos(y/2), math.sin(y/2)
    cz, sz = math.cos(z/2), math.sin(z/2)
    w = cx*cy*cz + sx*sy*sz
    qx = sx*cy*cz - cx*sy*sz
    qy = cx*sy*cz + sx*cy*sz
    qz = cx*cy*sz - sx*sy*cz
    return [w*4096, qx*4096, qy*4096, qz*4096]

def make_clip(name_str, duration, keyframes_fn):
    times = list(range(0, duration, 2)) + [duration]
    tracks = {}
    all_bids = set()
    for t in times:
        kf = keyframes_fn(t / duration)
        all_bids.update(kf.keys())
    
    for bid in sorted(all_bids):
        frames = []
        prev_quat = None
        for t in times:
            kf = keyframes_fn(t / duration)
            if bid in kf:
                typ, vals = kf[bid]
            else:
                typ = 3
                vals = [0, 0, 0, 4096, 0]
            
            if typ in (3, 4):
                q = vals[:4]
                if prev_quat is not None:
                    dot = sum(a*b for a,b in zip(prev_quat, q))
                    if dot < 0:
                        q = [-v for v in q]
                prev_quat = q[:]
                vals[:4] = q
            
            frames.append(pack_frame(typ, vals))
        
        data = b''.join(frames)
        track_name = f'bone_{bid:02d}'.encode().ljust(24, b'\0')
        typ = 3
        num = len(frames)
        tracks[bid] = (track_name + s.pack('<III', typ, num, bid), data)
    
    clip_data = b''.join(h + d for h, d in tracks.values())
    return name(name_str) + s.pack('<III', len(tracks), len(clip_data), 1) + clip_data

# ============================================================
# CLIPE - CARPUSH
# ============================================================

def clip_push_start(t):
    env = math.sin(math.pi * t)
    kf = {}
    
    kf[0] = (3, [0, 0, int(-0.05*env*4096), 4096, 0])
    
    q = quat_from_euler(0.3*env, 0, 0)
    kf[2] = (3, q + [0])
    q = quat_from_euler(0.2*env, 0, 0)
    kf[3] = (3, q + [0])
    
    for bid in [7, 8, 9, 11, 12, 13]:
        side = 1 if bid >= 11 else -1
        q = quat_from_euler(-0.5*env, 0.1*side*env, 0)
        kf[bid] = (3, q + [0])
    
    q = quat_from_euler(0, 0, -0.3*env)
    kf[9] = (3, q + [0])
    q = quat_from_euler(0, 0, 0.3*env)
    kf[13] = (3, q + [0])
    
    q = quat_from_euler(0.1*env, -0.1*env, 0)
    kf[14] = (3, q + [0])
    q = quat_from_euler(0.1*env, 0.1*env, 0)
    kf[18] = (3, q + [0])
    
    return kf

def clip_push_idle(t):
    env = 0.1 * math.sin(2*math.pi*t) + 0.05 * math.sin(4*math.pi*t)
    kf = {}
    
    kf[0] = (3, [0, 0, int(-0.05*4096), 4096, 0])
    q = quat_from_euler(0.3, 0, 0)
    kf[2] = (3, q + [0])
    q = quat_from_euler(0.2, 0, 0)
    kf[3] = (3, q + [0])
    
    for bid in [7, 8, 9, 11, 12, 13]:
        side = 1 if bid >= 11 else -1
        q = quat_from_euler(-0.5 + env*side, 0.1*side, 0)
        kf[bid] = (3, q + [0])
    
    q = quat_from_euler(0, 0, -0.3)
    kf[9] = (3, q + [0])
    q = quat_from_euler(0, 0, 0.3)
    kf[13] = (3, q + [0])
    
    return kf

def clip_push_walk(t):
    phase = 2 * math.pi * t
    walk = 0.8 * math.sin(phase)
    
    kf = {}
    kf[0] = (3, [0, 0, int(-0.05*4096), 4096, 0])
    q = quat_from_euler(0.3 + 0.1*math.sin(phase), 0, 0)
    kf[2] = (3, q + [0])
    q = quat_from_euler(0.2 + 0.05*math.sin(phase), 0, 0)
    kf[3] = (3, q + [0])
    
    for bid in [7, 8, 9, 11, 12, 13]:
        side = 1 if bid >= 11 else -1
        q = quat_from_euler(-0.5, 0.1*side, 0)
        kf[bid] = (3, q + [0])
    q = quat_from_euler(0, 0, -0.3)
    kf[9] = (3, q + [0])
    q = quat_from_euler(0, 0, 0.3)
    kf[13] = (3, q + [0])
    
    q = quat_from_euler(0.1 + 0.8*walk, -0.1, 0)
    kf[14] = (3, q + [0])
    q = quat_from_euler(-1.2*walk, 0, 0)
    kf[15] = (3, q + [0])
    q = quat_from_euler(0.5*walk, 0, 0)
    kf[16] = (3, q + [0])
    q = quat_from_euler(0.1 - 0.8*walk, 0.1, 0)
    kf[18] = (3, q + [0])
    q = quat_from_euler(1.2*walk, 0, 0)
    kf[19] = (3, q + [0])
    q = quat_from_euler(-0.5*walk, 0, 0)
    kf[20] = (3, q + [0])
    
    return kf

def clip_push_end(t):
    return clip_push_start(1-t)

def clip_push_reach(t):
    env = math.sin(math.pi * t)
    kf = {}
    
    kf[0] = (3, [0, 0, 0, 4096, 0])
    q = quat_from_euler(0.1*env, 0, 0)
    kf[2] = (3, q + [0])
    
    q = quat_from_euler(-1.2*env, 0, 0)
    kf[7] = (3, q + [0])
    q = quat_from_euler(-0.3*env, 0, 0)
    kf[8] = (3, q + [0])
    q = quat_from_euler(0, 0, -0.5*env)
    kf[9] = (3, q + [0])
    
    q = quat_from_euler(-0.5*env, 0, 0)
    kf[11] = (3, q + [0])
    q = quat_from_euler(-0.2*env, 0, 0)
    kf[12] = (3, q + [0])
    q = quat_from_euler(0, 0, 0.3*env)
    kf[13] = (3, q + [0])
    
    return kf

def clip_push_leave(t):
    return clip_push_reach(1-t)

def clip_push_step(t):
    phase = math.pi * t
    walk = math.sin(phase)
    
    kf = {}
    kf[0] = (3, [int(0.3*walk*4096), 0, 0, 4096, 0])
    q = quat_from_euler(0.1, 0, 0)
    kf[2] = (3, q + [0])
    
    for bid in [7, 8, 9, 11, 12, 13]:
        side = 1 if bid >= 11 else -1
        q = quat_from_euler(-0.8, 0.1*side, 0)
        kf[bid] = (3, q + [0])
    
    q = quat_from_euler(0.1 + 0.6*walk, -0.1, 0)
    kf[14] = (3, q + [0])
    q = quat_from_euler(-0.8*walk, 0, 0)
    kf[15] = (3, q + [0])
    q = quat_from_euler(0.1 - 0.6*walk, 0.1, 0)
    kf[18] = (3, q + [0])
    q = quat_from_euler(0.8*walk, 0, 0)
    kf[19] = (3, q + [0])
    
    return kf

def clip_push_exit(t):
    return clip_push_step(1-t)

# ============================================================
CLIPS = [
    ('push_start', 60, clip_push_start),
    ('push_idle', 60, clip_push_idle),
    ('push_walk', 72, clip_push_walk),
    ('push_end', 54, clip_push_end),
    ('push_reach', 66, clip_push_reach),
    ('push_leave', 48, clip_push_leave),
    ('push_step', 48, clip_push_step),
    ('push_exit', 48, clip_push_exit),
]

def generate_ifp():
    out = []
    for n, dur, fn in CLIPS:
        print(f'Gerando {n} ({dur} ticks)...')
        clip = make_clip(n, dur, fn)
        out.append(clip)
        print(f'  {len(clip)} bytes')
    
    body = name('carpush') + s.pack('<I', len(out)) + b''.join(out)
    f = b'ANP3' + s.pack('<I', len(body)) + body
    
    Path('carpush.ifp').write_bytes(f)
    print(f'\nTotal: {len(f)} bytes -> carpush.ifp')
    
    # Validar
    p = 36
    names = []
    for i in range(len(out)):
        n = f[p:p+24].split(b'\0')[0].decode()
        names.append(n)
        cnt, sz, fl = s.unpack_from('<III', f, p+24)
        p += 36
        for j in range(cnt):
            typ, num, bid = s.unpack_from('<III', f, p+24)
            st = 10 if typ == 3 else 16
            p += 36 + num * st
    assert p == len(f)
    print(f'Validado: {names}')

if __name__ == '__main__':
    generate_ifp()