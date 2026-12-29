#!/usr/bin/env python3
"""Generates the models and images of this folder (not video.mp4). Only needed to change them."""
import math, struct, zlib

def png(name, w, h, channels, pixel):
    """pixel(x, y) returns the channels of a pixel, from 0 to 1"""
    kind = {1: 0, 3: 2, 4: 6}[channels]
    chunk = lambda n, d: struct.pack('>I', len(d)) + n + d + struct.pack('>I', zlib.crc32(n + d))
    byte = lambda c: max(0, min(255, round(c * 255)))
    rows = b''.join(b'\0' + bytes(byte(c) for x in range(w) for c in pixel(x, y)) for y in range(h))
    with open(name, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, kind, 0, 0, 0))
                + chunk(b'IDAT', zlib.compress(rows, 9)) + chunk(b'IEND', b''))

def mix(a, b, t):
    t = max(0, min(1, t))
    return tuple(i + (j - i) * t for i, j in zip(a, b))

# ---- Models ----------------------------------------------------------------------------------------

def obj(name, mtl, material, vertices, triangles):
    """vertices: (position, uv, normal). The engine draws the counterclockwise side of the triangles"""
    with open(name, 'w') as f:
        f.write('mtllib %s\no %s\n' % (mtl, name.split('.')[0]))
        for kind, i in (('v', 0), ('vt', 1), ('vn', 2)):
            for v in vertices: f.write(kind + ''.join(' %g' % round(c, 4) for c in v[i]) + '\n')
        f.write('usemtl %s\n' % material)
        for t in triangles: f.write('f' + ''.join(' %d/%d/%d' % (i + 1, i + 1, i + 1) for i in t) + '\n')

def cube(name, mtl, material):
    faces = [((0, 0, 1), (1, 0, 0), (0, 1, 0)), ((0, 0, -1), (-1, 0, 0), (0, 1, 0)), ((1, 0, 0), (0, 0, -1), (0, 1, 0)),
             ((-1, 0, 0), (0, 0, 1), (0, 1, 0)), ((0, 1, 0), (1, 0, 0), (0, 0, -1)), ((0, -1, 0), (1, 0, 0), (0, 0, 1))]
    v, t = [], []
    for n, r, u in faces:
        a = len(v)
        for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            v.append(([n[k] + i * r[k] + j * u[k] for k in range(3)], ((i + 1) / 2, (j + 1) / 2), n))
        t += [(a, a + 1, a + 2), (a, a + 2, a + 3)]
    obj(name, mtl, material, v, t)

def sphere(name, mtl, material, slices, stacks, width=1, height=1, y=0):
    """Radius 1, optionally squashed and raised"""
    v, t = [], []
    for i in range(stacks + 1):
        for j in range(slices + 1):
            a, b = math.pi * i / stacks, 2 * math.pi * j / slices
            n = (math.sin(a) * math.sin(b), math.cos(a), math.sin(a) * math.cos(b))
            v.append(((n[0] * width, n[1] * height + y, n[2] * width), (j / slices, 1 - i / stacks), n))
    for i in range(stacks):
        for j in range(slices):
            a = i * (slices + 1) + j
            b = a + slices + 1
            if i > 0: t.append((a, b, a + 1))
            if i < stacks - 1: t.append((a + 1, b, b + 1))
    obj(name, mtl, material, v, t)

cube('cube.obj', 'models.mtl', 'crate')
sphere('sphere.obj', 'models.mtl', 'plain', 32, 16)

# A jump: one model per frame
FRAMES = 24
for i in range(FRAMES):
    t = i / FRAMES
    squash = max(0, 1 - 8 * min(t, 1 - t))              # On the ground
    air = max(0, (t - 0.1) / 0.8) if t < 0.9 else 0
    up = 4 * air * (1 - air)
    height = 1 - 0.4 * squash + 0.12 * up
    sphere('jump_%02d.obj' % i, 'jump.mtl', 'jumper', 16, 10, 1 / math.sqrt(height), height, height + 2.5 * up)

def mtl(name, materials):
    with open(name, 'w') as f:
        for material, kd, ks, ns, maps in materials:
            f.write('newmtl %s\nNs %d\nKa 1 1 1\nKd %g %g %g\nKs %g %g %g\n%s\n' % ((material, ns) + kd + (ks,) * 3 + (maps,)))

mtl('models.mtl', [('crate', (1, 1, 1), 0.2, 20, 'map_Kd crate.png\n'), ('plain', (0.8, 0.8, 0.8), 0.5, 60, ''),
                   ('gold', (0.9, 0.65, 0.2), 1, 30, ''), ('fence', (0.6, 0.65, 0.7), 0.5, 40, 'map_d holes.png\n')])
mtl('jump.mtl', [('jumper', (0.3, 0.8, 0.4), 0.6, 40, '')])

# ---- Textures --------------------------------------------------------------------------------------

def crate(x, y):
    edge = min(x, y, 63 - x, 63 - y)
    grain = 0.06 * math.sin(x * 0.9 + 2 * math.sin(y * 0.15)) - (0.25 if y % 16 == 0 else 0)
    return mix((0.72, 0.5, 0.28), (0.45, 0.28, 0.13), 1 if edge < 7 else 0.2 - grain)

def height(x, y, n=64):
    """Hills that go down at the edges of the map"""
    u, v = x / (n - 1), y / (n - 1)
    hills = 0.5 + 0.22 * math.sin(7 * u + 1) * math.cos(6 * v) + 0.12 * math.sin(13 * v + 4 * u) + 0.1 * math.cos(15 * u - 3 * v)
    return hills * max(0, min(1, 6 * min(u, v, 1 - u, 1 - v))) ** 0.5

def ground(x, y):
    h = height(x / 4, y / 4)
    noise = 0.04 * math.sin(x * 1.7 + 3 * math.sin(y * 0.8))
    if h < 0.35: return mix((0.76, 0.7, 0.5), (0.7, 0.65, 0.42), h * 3 + noise)
    if h < 0.65: return mix((0.35, 0.6, 0.25), (0.2, 0.42, 0.18), (h - 0.35) * 3 + noise * 4)
    return mix((0.45, 0.42, 0.4), (0.95, 0.95, 1), (h - 0.65) * 6 + noise * 4)

png('crate.png', 64, 64, 3, crate)
# map_Ka: the dark parts receive less light. map_Ks: only the white parts shine. map_d: white is transparent
png('occlusion.png', 64, 64, 1, lambda x, y: [min(1, 0.25 + min(x % 16, y % 16, 15 - x % 16, 15 - y % 16) / 5)])
png('specular.png', 64, 64, 1, lambda x, y: [(x // 8 + y // 8) % 2])
png('holes.png', 64, 64, 1, lambda x, y: [0 if min(x % 16, y % 16) < 4 else 0.85])
png('height.png', 64, 64, 1, lambda x, y: [height(x, y)])
png('ground.png', 256, 256, 3, ground)

def heart(x, y):
    u, v = (x - 31.5) / 26, (34 - y) / 26
    inside = (u * u + v * v - 0.6) ** 3 - u * u * v ** 3
    return mix((0.9, 0.15, 0.25), (1, 0.5, 0.55), (v - u) / 2) + (1 if inside < 0 else 0,)
png('heart.png', 64, 64, 4, heart)

def sky(face):
    """Direction of each pixel of the face, as OpenGL defines it, and the color of the sky there"""
    def pixel(x, y):
        s, t = 2 * (x + 0.5) / 128 - 1, 2 * (y + 0.5) / 128 - 1
        d = [(1, -t, -s), (-1, -t, s), (s, 1, t), (s, -1, -t), (s, -t, 1), (-s, -t, -1)][face]
        l = math.sqrt(sum(c * c for c in d))
        d = [c / l for c in d]
        if d[1] < 0: return mix((0.62, 0.66, 0.68), (0.25, 0.3, 0.32), -d[1] * 3)
        color = mix((0.95, 0.8, 0.65), (0.2, 0.42, 0.75), d[1] ** 0.6 * 1.3)
        sun = d[0] * 0.48 + d[1] * 0.36 - d[2] * 0.8
        return mix(mix(color, (1, 0.9, 0.7), max(0, sun) ** 60 * 0.7), (1, 1, 0.92), (sun - 0.996) * 1000)
    return pixel
for i, name in enumerate(('right', 'left', 'top', 'bottom', 'front', 'back')):
    png('sky_%s.png' % name, 128, 128, 3, sky(i))
