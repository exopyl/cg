"""Genere test/data/max/pyramid.max, fichier .max SYNTHETIQUE pour tu_cgmesh_io_max.cpp.

Ecrit a la main (aucun logiciel Autodesk) selon la structure lue par
src/cgmesh/mesh_io_max.cpp : conteneur OLE2 version 3 (secteurs de 512 octets,
mini-flux pour les petits flux), flux ClassDirectory3 et Scene.

Contenu :
  * noeud "Pyramid" : Editable Poly, 5 sommets, base carree (quadrangle a
    diagonale explicite) + 4 triangles (ID de materiau, groupe de lissage),
    materiau Standard "Stone" (diffuse 0.25 0.5 0.75 dans le ParamBlock2 du
    shader Blinn) ;
  * noeud "Ball" : objet d'une classe non geree (Sphere) -> doit etre ignore ;
  * un objet de remplissage de 6000 octets, pour que le flux Scene depasse le
    seuil du mini-flux et soit lu par la FAT.

Usage : python make_synthetic_max.py [dossier_de_sortie]
"""
import os
import struct
import sys

# ---------- blocs Max ----------

def leaf(cid, data):
    return struct.pack('<HI', cid, 6 + len(data)) + data


def node(cid, *children):
    body = b''.join(children)
    return struct.pack('<HI', cid, (6 + len(body)) | 0x80000000) + body


def utf16(s):
    return s.encode('utf-16-le')


def u32s(*v):
    return struct.pack('<%dI' % len(v), *[x & 0xFFFFFFFF for x in v])


def f32s(*v):
    return struct.pack('<%df' % len(v), *v)


CLASSES = [  # (nom, dll, ClassID a, ClassID b, SuperClassID)
    ('Node', -1, 1, 0, 0x0001),
    ('Editable Poly', 7, 0x1BF8338D, 0x192F6098, 0x0010),
    ('Standard', 0, 2, 0, 0x0C00),
    ('Blinn', 0, 0x38, 0, 0x10B0),
    ('ParamBlock2', -1, 0x82, 0, 0x0082),
    ('Sphere', -1, 0x11, 0, 0x0010),
    ('RootNode', -1, 2, 0, 0x0001),
]
C = {name: i for i, (name, *_rest) in enumerate(CLASSES)}


def class_directory():
    return b''.join(node(0x2040, leaf(0x2060, struct.pack('<iIII', dll, a, b, sc)), leaf(0x2042, utf16(name)))
                    for name, dll, a, b, sc in CLASSES)


def pb2_color(param, rgb):
    # u16 index de parametre, 13 octets de description, puis 3 x f32 (27 octets).
    return leaf(0x100E, struct.pack('<H', param) + bytes.fromhex('02000000010082000000000000c0')[:13] + f32s(*rgb))


def editable_poly():
    V = [(-10, -10, 0), (10, -10, 0), (10, 10, 0), (-10, 10, 0), (0, 0, 15)]
    verts = u32s(len(V)) + b''.join(u32s(0) + f32s(*v) for v in V)
    faces = [u32s(5)]
    # base : quadrangle oriente vers -Z, drapeaux 0x10 (lissage) | 0x20 (diagonales)
    faces.append(u32s(4, 0, 3, 2, 1) + struct.pack('<H', 0x30) + u32s(1) + u32s(0, 2))
    for a, b in ((0, 1), (1, 2), (2, 3), (3, 0)):
        # drapeaux 0x08 (ID materiau, u16) | 0x10 (lissage, u32)
        faces.append(u32s(3, a, b, 4) + struct.pack('<H', 0x18) + struct.pack('<H', 0) + u32s(2))
    return node(C['Editable Poly'], node(0x08FE, leaf(0x0100, verts), leaf(0x011A, b''.join(faces))))


def max_node(name, refs):
    pairs = []
    for slot, idx in refs:
        pairs += [slot, idx]
    return node(C['Node'],
                leaf(0x2035, u32s(16, *pairs)),
                leaf(0x0962, utf16(name)),
                leaf(0x096A, f32s(0, 0, 0)),
                leaf(0x096B, f32s(0, 0, 0, 1)),
                leaf(0x096C, f32s(1, 1, 1, 0, 0, 0, 1)))


def scene():
    objects = [
        node(C['RootNode'], leaf(0x2035, u32s(16))),                                   # 0
        node(C['ParamBlock2'], pb2_color(0, (0.05, 0.1, 0.15)),                         # 1
             pb2_color(1, (0.25, 0.5, 0.75)), pb2_color(2, (0.9, 0.9, 0.9))),
        node(C['Blinn'], leaf(0x2034, u32s(1))),                                        # 2
        node(C['Standard'], leaf(0x2034, u32s(-1, -1, 2)),                              # 3
             node(0x4000, leaf(0x4001, utf16('Stone')))),
        editable_poly(),                                                                # 4
        max_node('Pyramid', [(1, 4), (3, 3)]),                                          # 5
        node(C['Sphere'], leaf(0x0100, f32s(5.0))),                                     # 6
        max_node('Ball', [(1, 6)]),                                                     # 7
        node(C['ParamBlock2'], leaf(0x0001, bytes(6000))),                              # 8
    ]
    return node(0x2023, *objects)

# ---------- conteneur OLE2 (version 3) ----------

SECT, MINI, CUTOFF = 512, 64, 4096
FREE, END, FATSECT = 0xFFFFFFFF, 0xFFFFFFFE, 0xFFFFFFFD


def pad(b, n):
    return b + bytes((-len(b)) % n)


def compound_file(streams):
    names = sorted(streams, key=lambda s: (len(s), s.upper()))
    mini, minifat, big = b'', [], []
    starts = {}
    for n in names:
        data = streams[n]
        if len(data) < CUTOFF:
            first = len(mini) // MINI
            k = max(1, -(-len(data) // MINI))
            minifat += [first + i + 1 for i in range(k - 1)] + [END]
            starts[n] = first
            mini += pad(data, MINI) if data else bytes(MINI)
        else:
            big.append(n)

    # directory : racine + flux, freres chaines par la droite
    def entry(name, typ, start, size, child=FREE, right=FREE):
        nm = utf16(name) + b'\0\0'
        return (nm.ljust(64, b'\0') + struct.pack('<HBB', len(nm), typ, 1) + u32s(FREE, right, child)
                + bytes(16) + bytes(4) + bytes(16) + u32s(start) + struct.pack('<Q', size))

    # plan des secteurs : [FAT][directory][minifat][mini-flux][gros flux]
    dir_count = -(-(len(names) + 1) * 128 // SECT)
    mf_bytes = pad(u32s(*minifat), SECT)
    mf_count = len(mf_bytes) // SECT
    ms_bytes = pad(mini, SECT)
    ms_count = len(ms_bytes) // SECT
    big_counts = [-(-len(streams[n]) // SECT) for n in big]
    body = dir_count + mf_count + ms_count + sum(big_counts)
    nfat = 1
    while nfat * (SECT // 4) < nfat + body:
        nfat += 1

    fat, cur = [], 0
    fat += [FATSECT] * nfat; cur += nfat

    def run(count):
        nonlocal cur
        first = cur
        fat.extend([cur + i + 1 for i in range(count - 1)] + [END])
        cur += count
        return first

    dir_first = run(dir_count)
    mf_first = run(mf_count) if minifat else END
    ms_first = run(ms_count) if mini else END
    for n, k in zip(big, big_counts):
        starts[n] = run(k)
    fat += [FREE] * (nfat * (SECT // 4) - len(fat))

    entries = [entry('Root Entry', 5, ms_first, len(mini), child=1)]
    for i, n in enumerate(names):
        entries.append(entry(n, 2, starts[n], len(streams[n]), right=(i + 2) if i + 1 < len(names) else FREE))
    dir_bytes = pad(b''.join(entries), SECT)

    header = (bytes.fromhex('D0CF11E0A1B11AE1') + bytes(16) + struct.pack('<HHHHH', 0x3E, 3, 0xFFFE, 9, 6)
              + bytes(6) + u32s(0, nfat, dir_first, 0, CUTOFF, mf_first, len(mf_bytes) // SECT if minifat else 0, END, 0)
              + u32s(*(list(range(nfat)) + [FREE] * (109 - nfat))))
    assert len(header) == 512
    out = header + u32s(*fat) + dir_bytes
    if minifat:
        out += mf_bytes
    if mini:
        out += ms_bytes
    for n in big:
        out += pad(streams[n], SECT)
    return out


if __name__ == '__main__':
    outdir = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__))
    data = compound_file({'ClassDirectory3': class_directory(), 'Scene': scene()})
    with open(os.path.join(outdir, 'pyramid.max'), 'wb') as f:
        f.write(data)
    with open(os.path.join(outdir, 'not_a_max.max'), 'w') as f:
        f.write('this is not a 3ds Max file\n')
    print('pyramid.max', len(data), 'bytes')
