"""Gera carflip.ifp procedural para desvirar carros (Stage 3).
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
# CLIPE - CARFLIP
# ============================================================

def clip_flip_effort(t):
    if t < 0.3:
        phase = t / 0.3
        env = math.sin(math.pi * phase / 2)
    elif t < 0.7:
        phase = (t - 0.3) / 0.4
        env = 0.5 + 0.5 * math.sin(math.pi * phase)
    else:
        phase = (t - 0.7) / 0.3
        env = 1.0
    
    kf = {}
    
    kf[0] = (3, [0, 0, int(-0.4*env*4096), 4096, 0])
    
    q = quat_from_euler(0.1*env, 0, 0)
    kf[1] = (3, q + [0])
    q = quat_from_euler(1.0*env, 0, 0)
    kf[2] = (3, q + [0])
    q = quat_from_euler(0.8*env, 0, 0)
    kf[3] = (3, q + [0])
    q = quat_from_euler(0.3*env, 0, 0)
    kf[4] = (3, q + [0])
    
    shoulder_flex = -1.3 * env
    elbow_flex = 0.5 * env
    
    for bid in [7, 11]:
        side = 1 if bid == 11 else -1
        q = quat_from_euler(shoulder_flex, 0.3*side*env, 0)
        kf[bid] = (3, q + [0])
    
    for bid in [8, 12]:
        q = quat_from_euler(elbow_flex, 0, 0)
        kf[bid] = (3, q + [0])
    
    for bid in [9, 13]:
        side = 1 if bid == 13 else -1
        q = quat_from_euler(0, 0.2*side*env, -0.5*env)
        kf[bid] = (3, q + [0])
    
    leg_flex = 1.5 * env
    q = quat_from_euler(leg_flex, -0.2*env, 0)
    kf[14] = (3, q + [0])
    q = quat_from_euler(-1.2*env, 0, 0)
    kf[15] = (3, q + [0])
    q = quat_from_euler(0.5*env, 0, 0)
    kf[16] = (3, q + [0])
    q = quat_from_euler(leg_flex, 0.2*env, 0)
    kf[18] = (3, q + [0])
    q = quat_from_euler(-1.2*env, 0, 0)
    kf[19] = (3, q + [0])
    q = quat_from_euler(0.5*env, 0, 0)
    kf[20] = (3, q + [0])
    
    return kf

def clip_flip_push(t):
    env = math.sin(math.pi * t)
    push = 1.0 + 0.3 * env
    
    kf = {}
    
    kf[0] = (3, [0, 0, int((-0.4 + 0.15*env)*4096), 4096, 0])
    
    q = quat_from_euler(0.1*push, 0, 0)
    kf[1] = (3, q + [0])
    q = quat_from_euler(1.0*push, 0, 0)
    kf[2] = (3, q + [0])
    q = quat_from_euler(0.8*push, 0, 0)
    kf[3] = (3, q + [0])
    q = quat_from_euler(0.3*push, 0, 0)
    kf[4] = (3, q + [0])
    
    shoulder_ext = -1.3 * push
    elbow_ext = 0.2 * (1 - env)
    
    for bid in [7, 11]:
        side = 1 if bid == 11 else -1
        q = quat_from_euler(shoulder_ext, 0.4*side*push, 0)
        kf[bid] = (3, q + [0])
    
    for bid in [8, 12]:
        q = quat_from_euler(elbow_ext, 0, 0)
        kf[bid] = (3, q + [0])
    
    for bid in [9, 13]:
        side = 1 if bid == 13 else -1
        q = quat_from_euler(0.2*push, 0.3*side*push, -0.5*push)
        kf[bid] = (3, q + [0])
    
    leg_ext = 1.5 * (1 - 0.5*env)
    q = quat_from_euler(leg_ext, -0.2*push, 0)
    kf[14] = (3, q + [0])
    q = quat_from_euler(-1.2*push + 0.5*env, 0, 0)
    kf[15] = (3, q + [0])
    q = quat_from_euler(0.5*push, 0, 0)
    kf[16] = (3, q + [0])
    q = quat_from_euler(leg_ext, 0.2*push, 0)
    kf[18] = (3, q + [0])
    q = quat_from_euler(-1.2*push + 0.5*env, 0, 0)
    kf[19] = (3, q + [0])
    q = quat_from_euler(0.5*push, 0, 0)
    kf[20] = (3, q + [0])
    
    return kf

def clip_flip_end(t):
    env = 1 - math.sin(math.pi * t / 2)
    
    kf = {}
    kf[0] = (3, [0, 0, int(-0.25*env*4096), 4096, 0])
    q = quat_from_euler(0.4*env, 0, 0)
    kf[2] = (3, q + [0])
    q = quat_from_euler(0.3*env, 0, 0)
    kf[3] = (3, q + [0])
    
    for bid in [7, 11]:
        side = 1 if bid == 11 else -1
        q = quat_from_euler(-0.8*env, 0.2*side*env, 0)
        kf[bid] = (3, q + [0])
    
    for bid in [8, 12]:
        q = quat_from_euler(0.3*env, 0, 0)
        kf[bid] = (3, q + [0])
    
    for bid in [9, 13]:
        side = 1 if bid == 13 else -1
        q = quat_from_euler(0.1*env, 0.1*side*env, -0.2*env)
        kf[bid] = (3, q + [0])
    
    leg = 0.8 * env
    q = quat_from_euler(leg, -0.1*env, 0)
    kf[14] = (3, q + [0])
    q = quat_from_euler(-0.6*env, 0, 0)
    kf[15] = (3, q + [0])
    q = quat_from_euler(leg, 0.1*env, 0)
    kf[18] = (3, q + [0])
    q = quat_from_euler(-0.6*env, 0, 0)
    kf[19] = (3, q + [0])
    
    return kf

def clip_flip_recover(t):
    env = 1 - t
    
    kf = {}
    kf[0] = (3, [0, 0, 0, 4096, 0])
    
    for bid in [2, 3, 4]:
        kf[bid] = (3, [0, 0, 0, 4096, 0])
    
    for bid in [7, 8, 9, 11, 12, 13]:
        kf[bid] = (3, [0, 0, 0, 4096, 0])
    
    for bid in [14, 15, 16, 18, 19, 20]:
        kf[bid] = (3, [0, 0, 0, 4096, 0])
    
    return kf

# ============================================================
CLIPS = [
    ('flip_effort', 120, clip_flip_effort),
    ('flip_push', 90, clip_flip_push),
    ('flip_end', 60, clip_flip_end),
    ('flip_recover', 60, clip_flip_recover),
]

def generate_ifp():
    out = []
    for n, dur, fn in CLIPS:
        print(f'Gerando {n} ({dur} ticks)...')
        clip = make_clip(n, dur, fn)
        out.append(clip)
        print(f'  {len(clip)} bytes')
    
    body = name('carflip') + s.pack('<I', len(out)) + b''.join(out)
    f = b'ANP3' + s.pack('<I', len(body)) + body
    
    Path('carflip.ifp').write_bytes(f)
    print(f'\nTotal: {len(f)} bytes -> carflip.ifp')
    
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