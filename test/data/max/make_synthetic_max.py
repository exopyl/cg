"""Genere les fichiers .max SYNTHETIQUES de tu_cgmesh_io_max.cpp, et leurs textures.

Ecrit a la main (aucun logiciel Autodesk) selon la structure lue par
src/cgmesh/mesh_io_max.cpp : conteneur OLE2 version 3 (secteurs de 512 octets,
mini-flux pour les petits flux), flux ClassDirectory3 et Scene.

pyramid.max :
  * noeud "Pyramid" : Editable Poly, 5 sommets, base carree (quadrangle a
    diagonale explicite) + 4 triangles (ID de materiau, groupe de lissage),
    materiau Standard "Stone" (diffuse 0.25 0.5 0.75 dans le ParamBlock2 du
    shader Blinn) ;
  * noeud "Ball" : objet d'une classe non geree (Sphere) -> doit etre ignore ;
  * un objet de remplissage de 6000 octets, pour que le flux Scene depasse le
    seuil du mini-flux et soit lu par la FAT.

legacy_r1.max (ClassDirectory) et legacy_r2.max (ClassDirectory2), la meme scene
selon max_legacy.cpp et max_legacy_materials.cpp ; un cube [0, 2]^3 commun a :
  * "Slab", enfant de "Pivot" (Dummy, tourne de +90 degres autour de Z) : rotation
    de +90 degres autour de X, echelle (-1, 2, 1), decalage d'objet, materiau
    Multi/Sub-Object ;
  * "Wall", materiau "Brick" direct ;
  * "Orphan", son propre parent, texture absente.
  Le quaternion du fichier est l'INVERSE de la rotation (max_quat).
maps/brick.png et maps/grille.png : leurs textures, de casse differente dans le .max.

legacy_maps.max (R2) : un carre [0, 1]^2 par materiau, UV = (x, y) a un facteur pres,
chaque noeud portant le nom de son materiau (Composite, Mask, inversion, quantites partielles,
miroir, placements differents, cuissons hors gabarit). Le maillage partage a un
sommet non designe et non fini.
legacy_repeated.max (R1) : 60 ko, un maillage de 2000 faces repete 1001 fois, au-dela
du plafond de triangles repetes.

legacy_edit_mesh.max (R2) : un noeud "X" par effet d'un Edit Mesh, suivi de "X=", le
maillage attendu ecrit sans modificateur ; puis un noeud par motif de refus.
legacy_repeated_edit.max (R2) : legacy_repeated.max, le maillage sous un Edit Mesh.

Usage : python make_synthetic_max.py [dossier_de_sortie]
"""
import math
import os
import struct
import sys
import zlib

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

# ---------- scene R1 / R2 ----------

LEGACY = [  # (nom, ClassID a, ClassID b, SuperClassID)
    ('Node', 1, 0, 0x0001), ('RootNode', 2, 0, 0x0001), ('MeshObject', 9, 0, 0x0010),
    ('Dummy', 0x876234, 0, 0x0050), ('PRS', 0x2005, 0, 0x9008),
    ('Position', 0x2002, 0, 0x9003), ('Rotation', 0x2003, 0, 0x9004), ('Scale', 0x2004, 0, 0x9005),
    ('Float', 0x2001, 0, 0x9007), ('Standard', 2, 0, 0x0C00), ('Multi', 0x200, 0, 0x0C00),
    ('Texmaps', 0x1200, 0, 0x1080), ('Bitmap', 0x240, 0, 0x0C10), ('Placement', 0x100, 0, 0x0C20),
    ('Output', 0x100, 0, 0x0C40), ('ParamBlock', 8, 0, 8),
    ('Mask', 0x220, 0, 0x0C10), ('Composite', 0x280, 0, 0x0C10),
]
L = {name: i for i, (name, *_rest) in enumerate(LEGACY)}


def max_quat(axis, degrees):
    """Rotation usuelle (vecteurs colonnes, sens direct) -> quaternion du fichier."""
    h = math.radians(degrees) / 2
    return tuple(-math.sin(h) * a for a in axis) + (math.cos(h),)


def cube():
    V = [(x, y, z) for z in (0, 2) for y in (0, 2) for x in (0, 2)]
    # (4 sommets en sens direct vus de l'exterieur, groupes de lissage, ID)
    quads = [((1, 3, 7, 5), 1, 0), ((3, 2, 6, 7), 3, 0), ((2, 0, 4, 6), 2, 0),
             ((0, 1, 5, 4), 0, 0), ((4, 5, 7, 6), 0, 3), ((0, 2, 3, 1), 0, 0)]
    faces, tfaces = [], []
    for q, smoothing, mid in quads:
        for t in ((0, 1, 2), (0, 2, 3)):
            faces.append(u32s(*[q[i] for i in t], smoothing, mid << 16 | 7))
            tfaces.append(u32s(*t))
    T = [(0, 0, 0), (1, 0, 0), (1, 1, 0), (0, 1, 0)]
    return node(L['MeshObject'], node(0x08FE,
                leaf(0x0914, u32s(len(V)) + b''.join(f32s(*v) for v in V)),
                leaf(0x0912, u32s(len(faces)) + b''.join(faces)),
                leaf(0x0916, u32s(len(T)) + b''.join(f32s(*t) for t in T)),
                leaf(0x0918, b''.join(tfaces))))


def param_block(*values):
    return node(L['ParamBlock'], *[
        node(0x0002, leaf(0x0003, u32s(i)),
             leaf(0x0102, f32s(*v)) if isinstance(v, tuple) else leaf(0x0100, f32s(v)))
        for i, v in enumerate(values)])


def legacy_tools(r2):
    """Liste des objets d'une scene, et fonctions qui y ajoutent en rendant l'index."""
    objects = [node(L['RootNode'], leaf(0x2034, b''))]

    def add(cls, *children):
        objects.append(children[0] if cls is None else node(L[cls], *children))
        return len(objects) - 1

    def bitmap(path, offset=(0.0, 0.0), scale=(1.0, 1.0), angle=0.0, inverted=False, tiling=3, relief=None):
        """`relief` : quantite de relief, parametre 2 de l'Output en R1, 2 et 3 en R2."""
        u, v = offset
        su, sv = scale
        pb = add(None, param_block(u, v, su, sv, *((0.0, 0.0, angle) + (1.0, 0.0, 1.0, 1.0, 0.0, 0.0) if r2
                                                   else (angle, 1.0, 0.0, 1.0, 1.0, 0.0, 0.0))))
        placement = add('Placement', leaf(0x2034, u32s(pb)), leaf(0x9002, u32s(0x40000000 | tiling)))
        amounts = (1.0,) if relief is None else (relief, relief) if r2 else (relief,)
        out_pb = add(None, param_block(1.0, 0.0, *amounts))
        output = add('Output', leaf(0x2034, u32s(out_pb)), leaf(0x0002, u32s(2 if inverted else 0)))
        return add('Bitmap', leaf(0x2034, u32s(placement, output)), node(0x5010, leaf(0x1230, utf16(path))))

    def standard(name, diffuse, channels):
        slots, amounts = [-1] * 24, []
        for c, m, *rest in channels:
            amount = rest[0] if rest else 1.0
            slots[2 * c], slots[2 * c + 1] = add('Float', leaf(0x2501, f32s(amount))), m
            amounts.append(leaf(0x5100 + c, f32s(amount)))
        maps = add('Texmaps', leaf(0x2034, u32s(*slots)),
                   leaf(0x5003, u32s(sum(1 << c for c, *_ in channels))), *amounts)
        pb = add(None, param_block((0.1, 0.1, 0.1), diffuse, (0.9, 0.9, 0.9), 0.4, 0.5, 0.0, 1.0))
        return add('Standard', leaf(0x2034, u32s(pb, maps)), node(0x4000, leaf(0x4001, utf16(name))),
                   leaf(0x5000, u32s(0x10 if name == 'Grille' else 0)))

    def legacy_node(name, parent, obj, mtl, pos, quat=(0, 0, 0, 1), scale=(1, 1, 1), offset=(0, 0, 0)):
        prs = add('PRS', leaf(0x2034, u32s(add('Position', leaf(0x2503, f32s(*pos))),
                                           add('Rotation', leaf(0x2504, f32s(*quat))),
                                           add('Scale', leaf(0x2505, f32s(*scale, 0, 0, 0, 1))))))
        me = len(objects)
        refs = leaf(0x2035, u32s(16, 0, prs, 1, obj, 3, mtl)) if r2 else leaf(0x2034, u32s(prs, obj, -1, mtl))
        return add('Node', refs, leaf(0x0960, u32s(me if parent is None else parent, 0)),
                   leaf(0x0962, utf16(name)), leaf(0x096A, f32s(*offset)),
                   leaf(0x096B, f32s(0, 0, 0, 1)), leaf(0x096C, f32s(1, 1, 1, 0, 0, 0, 1)))

    return objects, add, bitmap, standard, legacy_node


def legacy_scene(r2):
    objects, add, bitmap, standard, legacy_node = legacy_tools(r2)
    brick_map = bitmap('C:\\OLD\\MAPS\\BRICK.PNG', (0.25, 0.0), (2.0, 1.0), 0.0, False)
    brick = standard('Brick', (0.5, 0.5, 0.5), [(1, brick_map), (8, brick_map)])
    grille = standard('Grille', (1.0, 0.5, 0.0),
                      [(6, bitmap('Grille.png', (0.0, 0.0), (1.0, 1.0), math.pi / 2, True))])
    lost = standard('Lost', (1.0, 0.0, 0.0), [(1, bitmap('D:\\absent.jpg', (0.0, 0.0), (1.0, 1.0), 0.0, False))])
    multi = add('Multi', leaf(0x2034, u32s(brick, grille)), leaf(0x4002, u32s(2)))
    mesh = add(None, cube())
    pivot = legacy_node('Pivot', 0, add('Dummy', leaf(0x0100, f32s(1.0))), -1, (100, 0, 0), max_quat((0, 0, 1), 90))
    legacy_node('Slab', pivot, mesh, multi, (10, 20, 30), max_quat((1, 0, 0), 90), (-1, 2, 1), (1, 0, 0))
    legacy_node('Wall', 0, mesh, brick, (0, 100, 0))
    legacy_node('Orphan', None, mesh, lost, (-50, 0, 0))
    return node(0x2003 if r2 else 0x2001, *objects)


def square(uv_scale=1.0, mapped=True, folded=False):
    """`folded` : le second triangle est parametre en miroir du premier."""
    V = [(0, 0, 0), (1, 0, 0), (1, 1, 0), (0, 1, 0), (float('nan'),) * 3]
    T = [(x * uv_scale, y * uv_scale, 0) for x, y, _ in V[:4]]
    if folded:
        T[3] = T[1]
    F = [(0, 1, 2), (0, 2, 3)]
    return node(L['MeshObject'], node(0x08FE,
                leaf(0x0914, u32s(len(V)) + b''.join(f32s(*v) for v in V)),
                leaf(0x0912, u32s(len(F)) + b''.join(u32s(*f, 0, 0) for f in F)),
                *([leaf(0x0916, u32s(len(T)) + b''.join(f32s(*t) for t in T)),
                   leaf(0x0918, b''.join(u32s(*f) for f in F))] if mapped else [])))


def maps_scene():
    objects, add, bitmap, standard, legacy_node = legacy_tools(True)

    def composite(*layers):
        return add('Composite', leaf(0x2034, u32s(*layers)))

    def mask(image, stencil):
        return add('Mask', leaf(0x2034, u32s(image, stencil)))

    def quad():
        return bitmap('quad.png')

    def masked(**placement):
        """quad.png sous flat.png, celle-ci vue par le pochoir grille.png."""
        return [(1, composite(quad(), mask(bitmap('flat.png'), bitmap('grille.png', **placement))))]

    unit, twice, wide, huge = [add(None, square(s)) for s in (1.0, 2.0, 4000.0, 3e38)]
    red = (1.0, 0.0, 0.0)
    slant = math.radians(30)
    for i, (name, mesh, channels) in enumerate([
            ('Layers', unit, masked()),
            ('LayersInverted', unit, masked(inverted=True)),
            ('SoftMask', unit, [(1, composite(quad(), mask(bitmap('flat.png'), bitmap('soft.png'))))]),
            ('MaskOnly', unit, [(1, mask(quad(), bitmap('soft.png')))]),
            ('Half', unit, [(1, quad(), 0.5)]),
            ('HalfOpacity', unit, [(1, quad()), (6, bitmap('soft.png'), 0.5)]),
            ('Mirror', twice, [(1, bitmap('quad.png', tiling=6))]),
            ('Scaled', unit, masked(scale=(0.5, 1.0))),
            ('Slanted', unit, masked(angle=slant)),
            ('Reduced', unit, masked(scale=(2000.0, 1.0))),
            ('Unrepeatable', wide, masked(angle=slant)),
            ('Overflow', huge, [(1, bitmap('quad.png', scale=(1000.0, 1000.0)))])]):
        legacy_node(name, 0, mesh, standard(name, red, channels), (2.0 * i, 0, 0))
    return node(0x2003, *objects)


def relief_scene(r2):
    objects, add, bitmap, standard, legacy_node = legacy_tools(r2)

    def soft(**k):
        return bitmap('soft.png', **k)

    unit, twice, bare, folded = [add(None, square(**k)) for k in (
        {}, {'uv_scale': 2.0}, {'mapped': False}, {'folded': True})]
    tiled = add(None, square(3.9))
    def mask(image, **k):
        return add('Mask', leaf(0x2034, u32s(image, bitmap('grille.png', **k))))

    masked = add('Composite', leaf(0x2034, u32s(
        soft(), add('Mask', leaf(0x2034, u32s(bitmap('flat.png'), bitmap('grille.png')))))))
    for i, (name, mesh, channels) in enumerate([
            ('Alone', unit, [(8, soft(), 0.5)]),
            ('Inverted', unit, [(8, soft(inverted=True))]),
            ('Gain', unit, [(8, soft(relief=0.5))]),
            ('Constant', unit, [(8, bitmap('flat.png'))]),
            ('Same', unit, [(1, bitmap('soft.png')), (8, soft(), 0.25)]),
            ('Tight', unit, [(1, bitmap('quad.png')), (8, soft(scale=(2.0, 1.0)))]),
            ('Turned', unit, [(1, bitmap('quad.png')), (8, soft(angle=math.pi / 2))]),
            ('ColourTurned', unit, [(1, bitmap('quad.png', angle=math.pi / 2)), (8, soft())]),
            ('ColourFlipped', unit, [(1, bitmap('quad.png', scale=(-1.0, 1.0), angle=math.pi / 2)), (8, soft())]),
            ('Mirror', twice, [(1, bitmap('quad.png')), (8, soft(tiling=6))]),
            ('Masked', unit, [(8, masked)]),
            ('Cut', unit, [(8, mask(soft()))]),
            ('MaskGain', unit, [(8, mask(soft(), relief=0.5))]),
            ('Rows', unit, [(8, bitmap('rows.png'))]),
            ('Negative', unit, [(8, soft(), -0.5)]),
            ('TooHigh', unit, [(8, soft(), 50.0)]),
            ('TooLow', unit, [(8, soft(), -50.0)]),
            ('Single', unit, [(1, bitmap('quad.png')), (8, soft(tiling=0))]),
            ('Far', tiled, [(8, soft(tiling=0))]),
            ('Wide', tiled, [(1, bitmap('wide.png')), (8, soft(scale=(1.37, 1.37)))]),
            ('Small', tiled, [(1, bitmap('quad.png')), (8, soft(scale=(1.37, 1.37)))]),
            ('Bare', bare, [(8, soft())]),
            ('Folded', folded, [(8, soft())])]):
        legacy_node(name, 0, mesh, standard(name, (1.0, 0.0, 0.0), channels), (2.0 * i, 0, 0))
    return node(0x2003 if r2 else 0x2001, *objects)


def limits_scene():
    """Cinq couleurs a cuire de 16 pixels ; reliefs de 16 (soft.png) et 32 (rows.png)."""
    objects, add, bitmap, standard, legacy_node = legacy_tools(True)
    unit = add(None, square())
    for i, (name, colour, relief) in enumerate([
            ('First', 'quad.png', 'soft.png'), ('Late', 'soft.png', 'soft.png'),
            ('Second', 'quad.png', 'rows.png'), ('Third', 'quad.png', 'soft.png'),
            ('Fourth', 'quad.png', 'soft.png')]):
        channels = [(1, bitmap(colour, inverted=True)), (8, bitmap(relief))]
        legacy_node(name, 0, unit, standard(name, (1.0, 0.0, 0.0), channels), (2.0 * i, 0, 0))
    return node(0x2003, *objects)


def repeated_scene():
    objects, add, *_ = legacy_tools(False)
    mesh = add('MeshObject', node(0x08FE, leaf(0x0914, u32s(3) + f32s(0, 0, 0, 1, 0, 0, 0, 1, 0)),
                                  leaf(0x0912, u32s(2000) + u32s(0, 1, 2, 0, 0) * 2000)))
    for _ in range(1001 + 1):
        add('Node', leaf(0x2034, u32s(-1, mesh)))
    return node(0x2001, *objects)


# ---------- Edit Mesh (max_legacy_edit_mesh.cpp) ----------

EDIT_CLASSES = [('Edit Mesh', 0x50, 0, 0x0810), ('XForm', 0x25216824, 0, 0x0810)]
EDIT_MESH, XFORM = len(LEGACY), len(LEGACY) + 1
SAME = 0xFFFFFFFF


def ridge(**changes):
    """Toit de deux pans : 6 sommets, 4 faces d'ID 0 a 3, un groupe de lissage par pan."""
    m = {'V': [(0, 0, 0), (1, 0, 1), (2, 0, 0), (0, 1, 0), (1, 1, 1), (2, 1, 0)],
         'F': [(0, 1, 4, 1, 0), (0, 4, 3, 1, 1), (1, 2, 5, 2, 2), (1, 5, 4, 2, 3)],
         'T': [(0, 0, 0), (0.5, 0, 0), (1, 0, 0), (0, 1, 0), (0.5, 1, 0), (1, 1, 0)],
         'TF': [(0, 1, 4), (0, 4, 3), (1, 2, 5), (1, 5, 4)]}
    m.update(changes)
    return m


def triples(rows, pack):
    return b''.join(pack(*r) for r in rows)


def stored(m):
    mapped = []
    if m['T'] is not None:
        mapped = [leaf(0x0916, u32s(len(m['T'])) + triples(m['T'], f32s)), leaf(0x0918, triples(m['TF'], u32s))]
    return node(L['MeshObject'], node(0x08FE,
                leaf(0x0914, u32s(len(m['V'])) + triples(m['V'], f32s)),
                leaf(0x0912, u32s(len(m['F'])) + b''.join(u32s(a, b, c, g, i << 16 | 7) for a, b, c, g, i in m['F'])),
                *mapped))


def edit(m, clones=(), del_v=(), new_v=(), moves=None, del_f=(), corners=None, uv_corners=None, ids=None,
         groups=None, new_f=(), new_t=(), new_tf=(), kind=5, flags=0x14000000, selected=None, topology=None, data=None,
         matrix_flags=0, context=None):
    """Contexte d'un Edit Mesh pour le maillage `m`, comptes deduits. `groups` : liste, ou
    entier commun. `topology`, `data` et `context` remplacent ({id: octets}) ou retirent
    (None) des blocs."""
    nv = len(m['V']) + len(clones) - len(del_v) + len(new_v)
    nk = len(m['F']) - len(del_f)
    t = {0x2820: u32s(len(m['V'])), 0x2810: u32s(len(m['F']))}
    for cid, rows, pack in ((0x2790, [(x,) for x in del_v], u32s), (0x2800, [(x,) for x in del_f], u32s),
                            (0x2770, [(x,) for x in clones], u32s), (0x2771, new_v, f32s), (0x2772, new_t, f32s),
                            (0x2775, [(a, b, c, g, i << 16 | 7) for a, b, c, g, i in new_f], u32s),
                            (0x2776, new_tf, u32s)):
        if rows:
            t[cid] = triples(rows, pack)
    if nk:
        t.update([(0x3010, u32s(nk)) if corners is None else (0x2780, triples(corners, u32s)),
                  (0x3030, u32s(nk)) if ids is None else (0x2830, u32s(*ids)),
                  (0x2840, u32s(*[f[3] for f in m['F']][:nk])) if groups is None
                  else (0x3040, u32s(nk, groups)) if isinstance(groups, int) else (0x2840, u32s(*groups))])
        if m['T'] is not None:
            t.update([(0x3020, u32s(nk)) if uv_corners is None else (0x2781, triples(uv_corners, u32s))])
    d = {0x2740: u32s(kind)}
    if nv:
        d.update([(0x3000, u32s(nv)) if moves is None else (0x2760, triples(moves, f32s))])
    t.update(topology or {})
    d.update(data or {})
    # Une matrice et une boite sans rapport avec l'objet : elles ne servent pas.
    around = {0x2510: f32s(0, 9, 0, -9, 0, 0, 0, 0, 9, 50, 60, 70) + u32s(matrix_flags), 0x2511: f32s(*[1] * 6),
              0x2513: u32s(flags)}
    around.update(context or {})
    return node(0x2500, *[leaf(k, around[k]) for k in (0x2510, 0x2511) if around[k] is not None],
                node(0x2512, *[leaf(k, v) for k, v in d.items() if v is not None],
                     *([node(0x2750, leaf(0x2700, selected))] if selected else []),
                     *([] if data and 0x2765 in data else [node(0x2765, *[leaf(k, v) for k, v in t.items() if v is not None])])),
                leaf(0x2513, around[0x2513]))


def edit_modifier(inner=((0x0100, b''),), level=b'\1\0', *more):
    """Edit Mesh : contenu de 0x39BF, niveau d'edition 0x2800, blocs de plus."""
    return node(EDIT_MESH, node(0x39BF, *[leaf(*x) for x in inner]), leaf(0x2800, level), *more)


def edit_scene():
    """Chaque noeud "X" converti a son double "X=", le maillage attendu ecrit tel quel."""
    objects, add, _bitmap, standard, legacy_node = legacy_tools(True)
    multi = add('Multi', leaf(0x2034, u32s(*[standard('M%d' % i, (0.2 * i, 0.5, 0.5), []) for i in range(4)])),
                leaf(0x4002, u32s(4)))
    dummy = add('Dummy', leaf(0x0100, f32s(1.0)))
    editor = add(None, edit_modifier())
    odd_editor = add(None, edit_modifier([(0x0110, b'')]))
    xform = add(None, node(XFORM, node(0x39BF, leaf(0x0100, b''))))
    empty = node(0x2500, node(0x2512))

    def derived(modifiers, contexts, base, sparse=False, end=leaf(0x2501, b'')):
        refs = [*modifiers, base]
        return add(None, node(0x2032, leaf(0x2035, u32s(len(refs), *[x for p in enumerate(refs) for x in p])) if sparse
                              else leaf(0x2034, u32s(*refs)), *contexts, end))

    def put(name, obj):
        legacy_node(name, 0, obj, multi, (3.0, 0, 0))

    def case(name, base, contexts, expected=None, **k):
        """`contexts` : le dernier applique en tete, comme dans le fichier."""
        put(name, derived([editor] * len(contexts), contexts, add(None, stored(base)), **k))
        if expected:
            put(name + '=', add(None, stored(expected)))

    r = ridge()
    V, F, T, TF = r['V'], r['F'], r['T'], r['TF']
    bare = ridge(T=None)

    case('Selection', r, [edit(r, kind=4, selected=u32s(6, 0x15), matrix_flags=6)], r)
    moves = [(0, 0, 0), (0, 0, 1), (0, 0, 0), (-1, 0, 0.5), (0, 0, 0), (0.25, 0, 0)]
    case('Moved', r, [edit(r, moves=moves)],
         ridge(V=[tuple(a + b for a, b in zip(v, d)) for v, d in zip(V, moves)]))
    # Diagonale du second pan retournee : seuls les coins qui changent sont ecrits.
    keep = (SAME,) * 3
    case('Turned', r, [edit(r, corners=[keep, keep, (SAME, SAME, 4), (2, SAME, SAME)],
                            uv_corners=[keep, keep, (SAME, SAME, 4), (2, SAME, SAME)])],
         ridge(F=F[:2] + [(1, 2, 4, 2, 2), (2, 5, 4, 2, 3)], TF=TF[:2] + [(1, 2, 4), (2, 5, 4)]))
    # ID en forme courte (marques 29 et 30 comprises) puis longue ; groupes reecrits.
    case('Painted', r, [edit(r, ids=[3 << 5, 1 << 29, 2 << 5 | 1 << 30, 1 << 31 | 1 << 16 | 0x17], groups=[1, 1, 1, 4])],
         ridge(F=[(0, 1, 4, 1, 3), (0, 4, 3, 1, 0), (1, 2, 5, 1, 2), (1, 5, 4, 4, 1)]))
    case('OneGroup', r, [edit(r, groups=8)], ridge(F=[(a, b, c, 8, i) for a, b, c, _g, i in F]))
    # Faces 1 et 2, sommets 2 et 3 : a chaque suppression les suivants descendent. Les
    # groupes sont ranges par face recue : 2 pour la face 0, 1 pour la 1, disparue ; la
    # face 3 n'en a pas et garde les siens.
    case('Deleted', r, [edit(r, del_f=[1, 1], del_v=[2, 2], corners=[(0, 1, 2), (1, 3, 2)], groups=[2, 1])],
         ridge(V=[V[0], V[1], V[4], V[5]], F=[(0, 1, 2, 2, 0), (1, 3, 2, 2, 3)], TF=[TF[0], TF[3]]))
    # Meme defaut, les groupes ranges etant ceux de la base.
    case('Trimmed', r, [edit(r, del_f=[0], ids=[3 << 5, 0, 0], matrix_flags=4)],
         ridge(F=[(0, 4, 3, 1, 3), (1, 2, 5, 2, 0), (1, 5, 4, 2, 0)], TF=TF[1:]))
    # La face 2, sans groupe dans le premier Edit Mesh, en recoit un du second.
    case('Regrouped', r, [edit(ridge(F=F[1:], TF=TF[1:]), groups=8), edit(r, del_f=[0], groups=[1, 1, 1])],
         ridge(F=[(a, b, c, 8, i) for a, b, c, _g, i in F[1:]], TF=TF[1:]))
    fin = {'new_v': [(1, 0, 3), (1, 1, 3)], 'new_f': [(1, 6, 7, 1, 3), (1, 7, 4, 4, 2)],
           'new_t': [(0.25, 0.5, 0), (0.75, 0.5, 0)], 'new_tf': [(1, 6, 7), (1, 7, 4)]}
    finned = ridge(V=V + fin['new_v'], F=F + fin['new_f'], T=T + fin['new_t'], TF=TF + fin['new_tf'])
    case('Attached', r, [edit(r, **fin)], finned)
    case('AttachedBare', bare, [edit(bare, new_v=fin['new_v'], new_f=fin['new_f'])],
         ridge(V=finned['V'], F=finned['F'], T=None))
    # L'arete du faite est dedoublee (sommets 6 et 7), le sommet 0 supprime avec la face
    # 0, puis un sommet cree : numeros 0 a 4 recus, 5 et 6 dupliques, 7 cree.
    case('Split', bare, [edit(bare, clones=[1, 4], del_f=[0, 0], del_v=[0], new_v=[(1, 0.5, 5)],
                              corners=[(5, 1, 4), (5, 4, 6)], new_f=[(5, 7, 6, 0, 1)],
                              moves=[(0, 0, 0)] * 5 + [(0.5, 0, 0)] * 2 + [(0, 0, 1)])],
         ridge(V=V[1:] + [(1.5, 0, 1), (1.5, 1, 1), (1, 0.5, 6)], T=None,
               F=[(5, 1, 4, 2, 2), (5, 4, 6, 2, 3), (5, 7, 6, 0, 1)]))
    # Le second Edit Mesh recoit ce que rend le premier.
    lift = [(0, 0, 0)] * 6 + [(0, 0, 1), (0, 0, 2)]
    lifted = dict(finned, V=V + [(1, 0, 4), (1, 1, 5)])
    case('Stacked', r, [edit(finned, moves=lift), edit(r, **fin)], lifted, sparse=True)
    put('Nested', derived([editor], [edit(finned, moves=lift)],
                          derived([editor], [edit(r, **fin)], add(None, stored(r)))))
    put('Nested=', add(None, stored(lifted)))

    # Refus. Le motif attendu est dans tu_cgmesh_io_max.cpp.
    plain = add(None, stored(r))
    put('XForm', derived([xform], [empty], plain))
    put('XFormOverEdit', derived([xform, editor], [empty, edit(r)], plain))
    put('EditOverDummy', derived([editor], [edit(r)], dummy))
    put('XFormOverDummy', derived([xform], [empty], dummy))
    put('OddModifier', derived([odd_editor], [edit(r)], plain))
    put('LostContext', derived([editor, editor], [edit(r)], plain))
    put('Cyclic', derived([editor], [edit(r)], len(objects)))
    put('CyclicBare', derived([], [], len(objects)))
    put('TooManyBlocks', derived([editor], [empty] * 100, plain))
    put('TooDeep', derived([editor] * 65, [edit(r)] * 65, plain))
    for name, base, k in (
            ('UnknownTopology', r, {'topology': {0x2799: b''}}),
            ('UnknownData', r, {'data': {0x2799: b''}}),
            ('UnknownFlags', r, {'flags': 0x15000000}),
            ('UnknownKind', r, {'kind': 6}),
            ('UnknownAttributes', r, {'ids': [0, 0, 1 << 21, 0]}),
            ('NoTopology', r, {'data': {0x2765: None}}),
            ('OtherVertices', r, {'topology': {0x2820: u32s(7)}}),
            ('OtherFaces', r, {'topology': {0x2810: u32s(5)}}),
            ('RaggedMoves', r, {'data': {0x3000: None, 0x2760: bytes(6 * 12 - 4)}}),
            ('ShortMoves', r, {'moves': moves[:5]}),
            ('WrongVertexCount', r, {'data': {0x3000: u32s(5)}}),
            ('ShortCorners', r, {'corners': [keep] * 3}),
            ('WrongFaceCount', r, {'topology': {0x3010: u32s(3)}}),
            ('ShortGroups', r, {'groups': [1, 1, 2]}),
            ('ShortIds', r, {'ids': [0, 0, 0]}),
            ('TwoForms', r, {'topology': {0x2780: triples([keep] * 4, u32s)}}),
            ('NoForm', r, {'topology': {0x3010: None}}),
            ('BadClone', r, {'clones': [6]}),
            ('BadVertexRank', bare, {'del_v': [5, 5], 'corners': [(0, 1, 2)] * 4}),
            ('BadFaceRank', r, {'del_f': [3, 3]}),
            ('BadCorner', r, {'corners': [keep, keep, keep, (6, SAME, SAME)]}),
            ('BadUvCorner', r, {'uv_corners': [keep, keep, keep, (6, SAME, SAME)]}),
            ('BadNewCorner', r, dict(fin, new_f=[(1, 6, 8, 0, 0)] * 2)),
            ('BadNewUv', r, dict(fin, new_tf=[(1, 6, 8)] * 2)),
            ('Renumbered', r, {'del_v': [5], 'del_f': [2, 2]}),
            ('UvAfterDelete', r, {'del_f': [3], 'uv_corners': [keep] * 3}),
            ('UvOnBare', bare, {'topology': {0x3020: u32s(4)}}),
            ('NewFaceWithoutUv', r, {'new_f': [(0, 1, 2, 0, 0)]}),
            ('NotFinite', r, {'moves': [(float('nan'), 0, 0)] + moves[1:]}),
            ('AllDeleted', r, {'del_f': [0] * 4, 'del_v': [0] * 6}),
            ('AllOnes', r, {'ids': [0, 0, SAME, 0]}),
            ('OtherMatrixFlags', r, {'matrix_flags': 2}),
            ('LongMatrix', r, {'context': {0x2510: bytes(56)}}),
            ('NoMatrix', r, {'context': {0x2510: None}}),
            ('ShortBox', r, {'context': {0x2511: bytes(20)}})):
        case(name, base, [edit(base, **k)])
    case('BadBaseUv', ridge(TF=[(0, 1, 6)] * 4), [edit(r)])
    for name, modifier in (('FullInner', edit_modifier([(0x0100, bytes(2))])),
                           ('NoInner', edit_modifier([])),
                           ('LeafInner', node(EDIT_MESH, leaf(0x39BF, bytes(6)), leaf(0x2800, bytes(2)))),
                           ('LongLevel', edit_modifier(level=bytes(4))),
                           ('OtherLevel', edit_modifier(level=b'\3\0')),
                           ('CrowdedModifier', edit_modifier((), b'\0\0', leaf(0x2800, bytes(2))))):
        put(name, derived([add(None, modifier)], [edit(r)], plain))
    bare_context = edit(r)[6:]
    put('CrowdedContext', derived([editor], [node(0x2500, bare_context, leaf(0x2513, u32s(0)))], plain))
    # Deux topologies : la seconde rendrait un autre maillage.
    twice = [leaf(0x2740, u32s(5)), leaf(0x3000, u32s(6))] + [node(0x2765, leaf(0x2820, u32s(6)), leaf(0x2810, u32s(4)),
             leaf(0x3010, u32s(4)), leaf(0x3020, u32s(4)), leaf(0x3030, u32s(4)), leaf(0x3040, u32s(4, g))) for g in (1, 8)]
    put('RepeatedBlock', derived([editor], [node(0x2500, leaf(0x2510, bytes(52)), leaf(0x2511, bytes(24)),
                                                 node(0x2512, *twice), leaf(0x2513, u32s(0)))], plain))
    put('OddStack', derived([editor], [edit(r)], plain, end=leaf(0x2502, b'')))
    put('FullEnd', derived([editor], [edit(r)], plain, end=leaf(0x2501, bytes(4))))
    put('NoReferences', add(None, node(0x2032, edit(r), leaf(0x2501, b''))))
    hollow = node(L['MeshObject'], node(0x08FE))
    put('NoBase', derived([editor], [edit(r)], add(None, hollow)))
    verts, faces = leaf(0x0914, u32s(6) + triples(V, f32s)), leaf(0x0912, u32s(4) + bytes(80))
    for name, blocks in (('ShortBase', (verts, leaf(0x0912, u32s(4) + bytes(79)))),
                         ('ShortBaseVertices', (leaf(0x0914, u32s(6) + bytes(71)), faces)),
                         ('ShortBaseUv', (verts, faces, leaf(0x0916, u32s(6) + bytes(71)), leaf(0x0918, bytes(48)))),
                         ('ShortBaseUvFaces', (verts, faces, leaf(0x0916, u32s(6) + bytes(72)), leaf(0x0918, bytes(47))))):
        put(name, derived([editor], [edit(r)], add(None, node(L['MeshObject'], node(0x08FE, *blocks)))))
    return node(0x2003, *objects)


def repeated_edit_scene():
    objects, add, *_ = legacy_tools(True)
    m = {'V': [(0, 0, 0), (1, 0, 0), (0, 1, 0)], 'F': [(0, 1, 2, 0, 0)] * 2000, 'T': None}
    mesh = add(None, stored(m))
    editor = add(None, edit_modifier())
    obj = add(None, node(0x2032, leaf(0x2034, u32s(editor, mesh)), edit(m, groups=0)))
    for _ in range(1001 + 1):
        add('Node', leaf(0x2034, u32s(-1, obj)))
    return node(0x2003, *objects)


def legacy_directory(classes=LEGACY):
    return b''.join(node(0x2040, leaf(0x2060, struct.pack('<iIII', -1, a, b, sc)), leaf(0x2042, utf16(name)))
                    for name, a, b, sc in classes)


def png(width, height, pixel):
    """RGB, 8 bits."""
    raw = b''.join(b'\0' + bytes(c for x in range(width) for c in pixel(x, y)) for y in range(height))

    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data))
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0))
            + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))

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

    for name, directory, content in (('legacy_r1.max', 'ClassDirectory', legacy_scene(False)),
                                     ('legacy_r2.max', 'ClassDirectory2', legacy_scene(True)),
                                     ('legacy_maps.max', 'ClassDirectory2', maps_scene()),
                                     ('legacy_relief_r1.max', 'ClassDirectory', relief_scene(False)),
                                     ('legacy_relief_r2.max', 'ClassDirectory2', relief_scene(True)),
                                     ('legacy_relief_limits.max', 'ClassDirectory2', limits_scene()),
                                     ('legacy_repeated.max', 'ClassDirectory', repeated_scene())):
        data = compound_file({directory: legacy_directory(), 'Scene': content})
        with open(os.path.join(outdir, name), 'wb') as f:
            f.write(data)
        print(name, len(data), 'bytes')
    for name, content in (('legacy_edit_mesh.max', edit_scene()), ('legacy_repeated_edit.max', repeated_edit_scene())):
        data = compound_file({'ClassDirectory2': legacy_directory(LEGACY + EDIT_CLASSES), 'Scene': content})
        with open(os.path.join(outdir, name), 'wb') as f:
            f.write(data)
        print(name, len(data), 'bytes')
    os.makedirs(os.path.join(outdir, 'maps'), exist_ok=True)
    with open(os.path.join(outdir, 'maps', 'brick.png'), 'wb') as f:
        f.write(png(4, 2, lambda x, y: (200, 40 * x, 90 * y)))
    # Moitie gauche blanche, moitie droite noire.
    with open(os.path.join(outdir, 'maps', 'grille.png'), 'wb') as f:
        f.write(png(8, 8, lambda x, y: (255, 255, 255) if x < 4 else (0, 0, 0)))
    # Quadrants : rouge et vert en haut, bleu et gris en bas.
    with open(os.path.join(outdir, 'maps', 'quad.png'), 'wb') as f:
        f.write(png(4, 4, lambda x, y: ((200, 0, 0), (0, 160, 0), (0, 0, 240), (80, 80, 80))[y // 2 * 2 + x // 2]))
    with open(os.path.join(outdir, 'maps', 'flat.png'), 'wb') as f:
        f.write(png(4, 4, lambda x, y: (250, 240, 10)))
    # Gris 0,2 0,4 0,6 0,8 de gauche a droite.
    with open(os.path.join(outdir, 'maps', 'soft.png'), 'wb') as f:
        f.write(png(4, 4, lambda x, y: (51 * (x + 1),) * 3))
    # Gris 0,2 0,4 0,6 0,8 de haut en bas, deux fois plus large que haut.
    with open(os.path.join(outdir, 'maps', 'rows.png'), 'wb') as f:
        f.write(png(8, 4, lambda x, y: (51 * (y + 1),) * 3))
    # Assez grande pour que la recuire sur 4 x 4 tuiles soit refuse.
    with open(os.path.join(outdir, 'maps', 'wide.png'), 'wb') as f:
        f.write(png(300, 300, lambda x, y: (x // 30 * 20, y // 30 * 20, 100)))
