#!/usr/bin/env python3
"""Generates the models and images of this folder. Only needed to change them."""
import math, struct, zlib

def png(name, w, h, channels, pixel):
    kind = {1: 0, 2: 4, 3: 2, 4: 6}[channels]
    chunk = lambda n, d: struct.pack('>I', len(d)) + n + d + struct.pack('>I', zlib.crc32(n + d))
    rows = b''.join(b'\0' + bytes(c for x in range(w) for c in pixel(x, y)) for y in range(h))
    with open(name, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, kind, 0, 0, 0))
                + chunk(b'IDAT', zlib.compress(rows, 9)) + chunk(b'IEND', b''))

# 5 pixels wide: rows that are not a multiple of 4 bytes
for c in range(1, 5):
    png('gray%d.png' % c if c < 3 else 'color%d.png' % c, 5, 3, c, lambda x, y: [40 * x + 20] * c)
png('checker.png', 32, 32, 3, lambda x, y: (230, 220, 90) if (x // 4 + y // 4) % 2 else (40, 70, 160))
# map_d: white is transparent
png('holes.png', 32, 32, 1, lambda x, y: [150 if (x // 8 + y // 8) % 2 else 40])
png('height.png', 32, 32, 1, lambda x, y: [int(127 + 60 * math.sin(x / 4) + 50 * math.cos(y / 5))])
# Not square, and different in each direction
png('wide.png', 40, 20, 1, lambda x, y: [int(127 + 70 * math.sin(x / 3) + 50 * math.cos(y / 2))])
png('sky.png', 16, 16, 3, lambda x, y: (20, 8 * y, 15 * x))

FACES = [((0, 0, 1), (1, 0, 0), (0, 1, 0)), ((0, 0, -1), (-1, 0, 0), (0, 1, 0)), ((1, 0, 0), (0, 0, -1), (0, 1, 0)),
         ((-1, 0, 0), (0, 0, 1), (0, 1, 0)), ((0, 1, 0), (1, 0, 0), (0, 0, -1)), ((0, -1, 0), (1, 0, 0), (0, 0, 1))]

def cube(name, mtl, materials):
    """A cube of side 2, with one material per group of faces"""
    v, faces = [], []
    for i, (n, r, u) in enumerate(FACES):
        for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            v.append('v ' + ' '.join(str(n[k] + s * r[k] + t * u[k]) for k in range(3)))
        a = 4 * i
        faces.append(['f ' + ' '.join('%d/%d/%d' % (a + k, k, i + 1) for k in tri) for tri in ((1, 2, 3), (1, 3, 4))])
    out = ['mtllib ' + mtl, 'o cube'] + v + ['vt 0 0', 'vt 1 0', 'vt 1 1', 'vt 0 1']
    out += ['vn %d %d %d' % n for n, _, _ in FACES]
    per = len(FACES) // len(materials)
    for i, f in enumerate(faces):
        if i % per == 0: out.append('usemtl ' + materials[i // per])
        out += f
    with open(name, 'w') as f: f.write('\n'.join(out) + '\n')

cube('cube.obj', 'cube.mtl', ['checker', 'plain'])
cube('glass.obj', 'cube.mtl', ['glass'])
# One group with more than two materials
cube('multi.obj', 'cube.mtl', ['checker', 'plain', 'green', 'white', 'pink', 'gray'])
with open('cube.mtl', 'w') as f:
    for name, kd, extra in (('checker', '1 1 1', 'map_Kd checker.png'), ('plain', '0.9 0.3 0.2', ''), ('glass', '0.3 0.8 0.9', 'map_d holes.png'),
                            ('green', '0.2 0.8 0.2', ''), ('white', '1 1 1', ''), ('pink', '1 0.5 0.7', ''), ('gray', '1 1 1', 'map_Kd gray1.png')):
        f.write('newmtl %s\nNs 20\nKa 1 1 1\nKd %s\nKs 0.4 0.4 0.4\n%s\n\n' % (name, kd, extra))
