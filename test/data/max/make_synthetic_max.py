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

legacy_mixed.max (R2) : un noeud par cas de Double Sided, Blend et Top/Bottom, puis un par
format d'image ; maps/quad.tif, ramp.cel, deflate.tif et packed.jpg leur servent.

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

    def standard(name, diffuse, channels, gloss=0.4, opacity=1.0, disabled=()):
        slots, amounts = [-1] * 24, []
        for c, m, *rest in channels:
            amount = rest[0] if rest else 1.0
            slots[2 * c], slots[2 * c + 1] = add('Float', leaf(0x2501, f32s(amount))), m
            amounts.append(leaf(0x5100 + c, f32s(amount)))
        maps = add('Texmaps', leaf(0x2034, u32s(*slots)),
                   leaf(0x5003, u32s(sum(1 << c for c, *_ in channels if c not in disabled))), *amounts)
        pb = add(None, param_block((0.1, 0.1, 0.1), diffuse, (0.9, 0.9, 0.9), gloss, 0.5, 0.0, opacity))
        return add('Standard', leaf(0x2034, u32s(pb, maps)), node(0x4000, leaf(0x4001, utf16(name))),
                   leaf(0x5000, u32s(0x10 if name == 'Grille' else 0)))

    def legacy_node(name, parent, obj, mtl, pos, quat=(0, 0, 0, 1), scale=(1, 1, 1), offset=(0, 0, 0)):
        """`scale` : trois facteurs, suivis ou non du quaternion de leur axe."""
        prs = add('PRS', leaf(0x2034, u32s(add('Position', leaf(0x2503, f32s(*pos))),
                                           add('Rotation', leaf(0x2504, f32s(*quat))),
                                           add('Scale', leaf(0x2505, f32s(*(*scale, 0, 0, 0, 1)[:7]))))))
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


MIXED_CLASSES = [('Double Sided', 0x210, 0, 0x0C00), ('Blend', 0x250, 0, 0x0C00), ('Top/Bottom', 0x100, 0, 0x0C00),
                 ('Raytrace', 0x27190FF4, 0x329B106E, 0x0C00)]
M = {name: len(LEGACY) + i for i, (name, *_rest) in enumerate(MIXED_CLASSES)}


def integer_block(*values):
    """ParamBlock dont les parametres 3 et au-dela sont entiers, comme ceux d'un Blend."""
    return node(L['ParamBlock'], *[
        node(0x0002, leaf(0x0003, u32s(i)), leaf(0x0100, f32s(v)) if i < 3 else leaf(0x0101, u32s(v)))
        for i, v in enumerate(values)])


def mixed_scene():
    """Materiaux composes : un noeud par cas, qui porte le nom de son materiau principal."""
    objects, add, bitmap, standard, legacy_node = legacy_tools(True)
    unit, bare, box = [add(None, m) for m in (square(), square(mapped=False), cube())]
    red, blue = (1.0, 0.0, 0.0), (0.0, 0.0, 1.0)

    def compound(kind, name, values, *references):
        pb = add(None, integer_block(*values))
        return add(None, node(M[kind], leaf(0x2034, u32s(pb, *references)), node(0x4000, leaf(0x4001, utf16(name)))))

    def sided(name, front, back, translucency=0.0):
        return compound('Double Sided', name, (translucency,), front, back)

    def blend(name, first, second, mask=-1, amount=0.0, curve=0):
        return compound('Blend', name, (amount, 0.25, 0.75, curve, 0), first, second, mask)

    def split(name, top, bottom, position=0.0, width=0.0):
        return compound('Top/Bottom', name, (position, width), top, bottom)

    def plain(name, colour=red, channels=(), **k):
        return standard(name, colour, channels, **k)

    def soft(**k):
        return bitmap('soft.png', **k)

    count = 0

    def put(name, mtl, mesh=unit, **k):
        nonlocal count
        legacy_node(name, 0, mesh, mtl, (4.0 * count, 0, 0), **k)
        count += 1

    quad = [(1, bitmap('quad.png'))]
    unknown = add(None, node(M['Raytrace'], leaf(0x2034, b'')))

    # Double Sided
    put('TwoSame', sided('TwoSame', plain('TwoSame'), plain('Other')))
    put('TwoColours', sided('TwoColours', plain('TwoColours'), plain('Back', blue)))
    put('TwoMaps', sided('TwoMaps', plain('TwoMaps', red, quad), plain('Back')))
    put('TwoAmounts', sided('TwoAmounts', plain('TwoAmounts', red, quad),
                            plain('Back', red, [(1, quad[0][1], 0.5)])))
    put('TwoSwitched', sided('TwoSwitched', plain('TwoSwitched', red, quad), plain('Back', red, quad, disabled=(1,))))
    put('TwoOff', sided('TwoOff', plain('TwoOff', red, quad, disabled=(1,)), plain('Back')))
    put('TwoZero', sided('TwoZero', plain('TwoZero', red, [(1, quad[0][1], 0.0)]), plain('Back')))
    put('TwoShine', sided('TwoShine', plain('TwoShine'), plain('Back', gloss=0.9)))
    put('TwoGlass', sided('TwoGlass', plain('TwoGlass'), plain('Back', opacity=0.5)))
    put('TwoNoBack', sided('TwoNoBack', plain('TwoNoBack'), -1))
    put('TwoNoFront', sided('TwoNoFront', -1, plain('TwoNoFront')))
    put('TwoNone', sided('TwoNone', -1, -1))
    put('TwoLucent', sided('TwoLucent', plain('TwoLucent'), plain('Other'), 0.5))
    put('TwoDeep', sided('TwoDeepOuter', sided('TwoDeepInner', plain('TwoDeep'), plain('Other')), plain('Back', blue)))
    put('TwoMulti', sided('TwoMultiOuter', add('Multi', leaf(0x2034, u32s(plain('TwoMulti'), plain('Unused')))),
                          plain('Back', blue)))

    # Blend : quad.png sous flat.png
    flat = [(1, bitmap('flat.png'))]
    under, over = plain('Under', red, quad), plain('Over', red, flat)
    put('MixGrey', blend('MixGrey', under, over, soft()))
    put('MixInverted', blend('MixInverted', under, over, soft(inverted=True)))
    put('MixPlaced', blend('MixPlaced', under, over, bitmap('grille.png', scale=(0.5, 1.0))))
    put('MixOutside', blend('MixOutside', under, over, bitmap('grille.png', scale=(2.0, 1.0), tiling=0)))
    put('MixOutsideInverted', blend('MixOutsideInverted', under, over,
                                    bitmap('grille.png', scale=(2.0, 1.0), tiling=0, inverted=True)))
    put('MixPlain', blend('MixPlain', plain('Red'), plain('Blue', blue), soft()))
    put('MixPart', blend('MixPart', plain('Red'), plain('Blue', blue), amount=0.25))
    put('MixPartMaps', blend('MixPartMaps', plain('Red', red, [(1, bitmap('quad.png'), 0.5)]), over, amount=0.25))
    put('MixFirst', blend('MixZero', plain('MixFirst'), plain('Blue', blue)))
    put('MixSecond', blend('MixOne', plain('Red'), plain('MixSecond', blue), amount=1.0))
    put('MixMasked', blend('MixMasked', plain('Red'), plain('Blue', blue), soft(), amount=1.0))
    put('MixEqual', blend('MixEqual', plain('Red'), plain('Also'), soft()))
    put('MixGlass', blend('MixGlass', plain('Red'), plain('Clear', blue, opacity=0.5), bitmap('grille.png')))
    put('MixGlassSmall', blend('MixGlassSmall', plain('Red'), plain('Clear', blue, opacity=0.5),
                               bitmap('grille.png', scale=(4.0, 1.0), tiling=0)))
    put('MixShine', blend('MixShine', plain('Red', gloss=0.1), plain('Blue', blue, gloss=0.9),
                          bitmap('soft.png', scale=(0.3, 1.0), tiling=0)))
    put('MixShineSecond', blend('MixShineSecond', plain('Red', gloss=0.1), plain('Blue', blue, gloss=0.9),
                                bitmap('flat.png')))
    put('MixRelief', blend('MixRelief', plain('Red', red, [(8, soft(), 0.5)]), plain('Blue', blue), bitmap('flat.png')))
    put('MixReliefs', blend('MixReliefs', plain('Red', red, [(8, soft(), 0.25)]), plain('Same', red, [(8, soft(), 1.0)]),
                            amount=0.5))
    put('MixLost', blend('MixLostOuter', plain('MixLost'), plain('Blue', blue), bitmap('absent.png')))
    put('MixBare', blend('MixBareOuter', plain('MixBare'), plain('Blue', blue), soft()), bare)
    put('MixCurve', blend('MixCurve', under, over, soft(), curve=1))
    put('MixUnknown', blend('MixUnknownOuter', unknown, plain('MixUnknown', blue), soft()))
    put('MixUnknownSecond', blend('MixUnknownSecondOuter', plain('MixUnknownSecond', blue), unknown, soft()))
    put('MixMissing', blend('MixMissingOuter', plain('MixMissing', blue), -1, soft()))
    put('MixNested', blend('MixNested', blend('Inner', plain('Red'), plain('Blue', blue), amount=0.5),
                           plain('Green', (0.0, 1.0, 0.0)), amount=0.5))
    put('MixSided', sided('MixSidedOuter', blend('MixSided', plain('Red'), plain('Blue', blue), amount=0.5),
                          plain('Back')))
    put('GreyUnknown', unknown)

    # Top/Bottom, sur le cube [0, 2]^3 : une couleur par orientation dans le monde.
    halves = [plain('Top'), plain('Bottom', blue)]
    put('Split', split('Split', *halves), box)
    put('SplitHigh', split('SplitHigh', *halves, position=0.6), box)
    put('SplitLow', split('SplitLow', *halves, position=-0.6), box)
    put('SplitTurned', split('SplitTurned', *halves, position=0.6), box, quat=max_quat((1, 0, 0), 180))
    put('SplitMirrored', split('SplitMirrored', *halves, position=0.6), box, scale=(1, 1, -1))
    put('SplitWide', split('SplitWide', *halves, position=0.6, width=0.25), box)
    put('SplitNoTop', split('SplitNoTop', -1, halves[1]), box)
    put('SplitInside', sided('SplitInside', add('Multi', leaf(0x2034, u32s(split('Inside', *halves, position=0.6)))),
                             plain('Back')), box)
    put('SplitMixed', blend('SplitMixed', split('Halves', *halves, position=0.6), plain('Green', (0.0, 1.0, 0.0)),
                            amount=0.5), box)

    # Boucles : un materiau qui se contient lui-meme.
    for kind, name in (('Double Sided', 'LoopSided'), ('Blend', 'LoopBlend'), ('Top/Bottom', 'LoopSplit')):
        pb = add(None, integer_block(0.5, 0.25, 0.75, 0, 0) if kind == 'Blend' else integer_block(0.0))
        me = len(objects)
        add(None, node(M[kind], leaf(0x2034, u32s(pb, me, me)), node(0x4000, leaf(0x4001, utf16(name)))))
        put(name, me)

    # Images : formats reconnus a leur contenu, et refus motives.
    for name, path in (('ImageTiff', 'quad.tif'), ('ImageCel', 'ramp.cel'), ('ImageDeflate', 'deflate.tif'),
                       ('ImagePacked', 'packed.jpg'), ('ImageAccent', 'C:\\OLD\\H\u00c9LICE.PNG'),
                       ('ImageOutside', '..\\outside.png'), ('ImageLink', 'link.png'),
                       ('ImageWhole', 'restart.jpg'), ('ImageLost', 'lost.jpg')):
        put(name, plain(name, red, [(1, bitmap(path))]))
    return node(0x2003, *objects)


def repeated_scene():
    objects, add, *_ = legacy_tools(False)
    mesh = add('MeshObject', node(0x08FE, leaf(0x0914, u32s(3) + f32s(0, 0, 0, 1, 0, 0, 0, 1, 0)),
                                  leaf(0x0912, u32s(2000) + u32s(0, 1, 2, 0, 0) * 2000)))
    for _ in range(1001 + 1):
        add('Node', leaf(0x2034, u32s(-1, mesh)))
    return node(0x2001, *objects)


# ---------- Edit Mesh (max_legacy_edit_mesh.cpp) ----------

EDIT_CLASSES = [('Edit Mesh', 0x50, 0, 0x0810), ('Bend', 0x123, 0, 0x0810)]
EDIT_MESH, BEND = len(LEGACY), len(LEGACY) + 1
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
         matrix_flags=0, context=None, more=()):
    """Contexte d'un Edit Mesh pour le maillage `m`, comptes deduits. `groups` : liste, ou
    entier commun. `topology`, `data` et `context` remplacent ({id: octets}) ou retirent
    (None) des blocs ; `more` en ajoute aux donnees."""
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
                     *([node(0x2750, leaf(0x2700, selected))] if selected else []), *more,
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
    bend = add(None, node(BEND, node(0x39BF, leaf(0x0100, b''))))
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

    case('Selection', r, [edit(r, kind=4, flags=0x100, selected=u32s(6, 0x15), matrix_flags=6)], r)
    moves = [(0, 0, 0), (0, 0, 1), (0, 0, 0), (-1, 0, 0.5), (0, 0, 0), (0.25, 0, 0)]
    case('Moved', r, [edit(r, flags=0x10000000, moves=moves)],
         ridge(V=[tuple(a + b for a, b in zip(v, d)) for v, d in zip(V, moves)]))
    # Diagonale du second pan retournee : seuls les coins qui changent sont ecrits.
    keep = (SAME,) * 3
    case('Turned', r, [edit(r, flags=0x10000040, corners=[keep, keep, (SAME, SAME, 4), (2, SAME, SAME)],
                            uv_corners=[keep, keep, (SAME, SAME, 4), (2, SAME, SAME)])],
         ridge(F=F[:2] + [(1, 2, 4, 2, 2), (2, 5, 4, 2, 3)], TF=TF[:2] + [(1, 2, 4), (2, 5, 4)]))
    # ID en forme courte (marques 29 et 30 comprises) puis longue ; groupes reecrits.
    case('Painted', r, [edit(r, flags=0x10000100, ids=[3 << 5, 1 << 29, 2 << 5 | 1 << 30, 1 << 31 | 1 << 16 | 0x17], groups=[1, 1, 1, 4])],
         ridge(F=[(0, 1, 4, 1, 3), (0, 4, 3, 1, 0), (1, 2, 5, 1, 2), (1, 5, 4, 4, 1)]))
    case('OneGroup', r, [edit(r, flags=0x10000140, groups=8)], ridge(F=[(a, b, c, 8, i) for a, b, c, _g, i in F]))
    # Faces 1 et 2, sommets 2 et 3 : a chaque suppression les suivants descendent. Les
    # groupes sont ranges par face recue : 2 pour la face 0, 1 pour la 1, disparue ; la
    # face 3 n'en a pas et garde les siens.
    case('Deleted', r, [edit(r, flags=0x14000040, del_f=[1, 1], del_v=[2, 2], corners=[(0, 1, 2), (1, 3, 2)], groups=[2, 1])],
         ridge(V=[V[0], V[1], V[4], V[5]], F=[(0, 1, 2, 2, 0), (1, 3, 2, 2, 3)], TF=[TF[0], TF[3]]))
    # Meme defaut, les groupes ranges etant ceux de la base.
    case('Trimmed', r, [edit(r, flags=0x14000100, del_f=[0], ids=[3 << 5, 0, 0], matrix_flags=4)],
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

    # Valeurs rencontrees, sans effet : drapeaux, niveau d'edition, texte, bit 28 des ID.
    plain = add(None, stored(r))
    for flags in (0, 0x40, 0x04000000, 0x04000040, 0x04000100, 0x14000140):
        case('Flags%x' % flags, r, [edit(r, flags=flags)], r)
    case('MarkedIds', r, [edit(r, ids=[1 << 28 | i << 5 for i in (3, 0, 2, 1)])],
         ridge(F=[(*f[:4], i) for f, i in zip(F, (3, 0, 2, 1))]))
    for name, modifier in (('LevelThree', edit_modifier(level=b'\3\0')), ('Named', edit_modifier([(0x0100, utf16('jh'))]))):
        put(name, derived([add(None, modifier)], [edit(r)], plain))
        put(name + '=', plain)
    # Selections nommees : leurs noms dans le modificateur, leurs bits dans les donnees.
    def named(cid, *names):
        return node(cid, *[x for i, n in enumerate(names) for x in (leaf(0x2809, utf16(n)), leaf(0x2810, u32s(i)))])

    def members(cid, count, *bits):
        return node(cid, *[x for i, b in enumerate(bits) for x in (node(0x2849, leaf(0x2700, u32s(count, b))),
                                                                   leaf(0x2850, u32s(i)))])

    put('NamedSets', derived([add(None, edit_modifier(((0x0100, b''),), b'\0\0', named(0x2805, 'ridge'), named(0x2806, 'left', 'right')))],
                             [edit(r, moves=moves, more=[members(0x2845, 6, 0x12), members(0x2846, 4, 3, 12)])], plain))
    put('NamedSets=', add(None, stored(ridge(V=[tuple(a + b for a, b in zip(v, d)) for v, d in zip(V, moves)]))))
    # Edit Mesh vide : ses comptes sont quelconques.
    unused = {'kind': 0, 'data': {0x3000: None}, 'topology': {**dict.fromkeys((0x3010, 0x3020, 0x3030, 0x2840)),
                                                             0x2820: u32s(0x08279BB0), 0x2810: u32s(77)}}
    case('Unused', r, [edit(r, **unused)], r)
    case('UnusedBelow', r, [edit(r, moves=moves), edit(r, **unused)],
         ridge(V=[tuple(a + b for a, b in zip(v, d)) for v, d in zip(V, moves)]))

    # Refus. Le motif attendu est dans tu_cgmesh_io_max.cpp.
    put('Bend', derived([bend], [empty], plain))
    put('BendOverEdit', derived([bend, editor], [empty, edit(r)], plain))
    put('EditOverDummy', derived([editor], [edit(r)], dummy))
    put('BendOverDummy', derived([bend], [empty], dummy))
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
            ('UnseenFlags', r, {'flags': 0x140}),
            ('UnusedWithMoves', r, dict(unused, data={})),
            ('UnusedWithTopology', r, dict(unused, topology={**unused['topology'], 0x3010: u32s(4)})),
            ('AttributeBit27', r, {'ids': [0, 0, 1 << 27, 0]}),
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
    case('NamedEdgeBits', r, [edit(r, more=[members(0x2847, 9, 1)])])
    case('BadBaseUv', ridge(TF=[(0, 1, 6)] * 4), [edit(r)])
    for name, modifier in (('FullInner', edit_modifier([(0x0100, bytes(2))])),
                           ('NoInner', edit_modifier([])),
                           ('LeafInner', node(EDIT_MESH, leaf(0x39BF, bytes(6)), leaf(0x2800, bytes(2)))),
                           ('LongLevel', edit_modifier(level=bytes(4))),
                           ('OtherLevel', edit_modifier(level=b'\4\0')),
                           ('NamedEdges', edit_modifier(((0x0100, b''),), b'\0\0', named(0x2807, 'rim'))),
                           ('CrowdedModifier', edit_modifier((), b'\0\0', *[leaf(0x2800, bytes(2))] * 3))):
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
    obj = add(None, node(0x2032, leaf(0x2034, u32s(editor, mesh)), edit(m, groups=0), leaf(0x2501, b'')))
    for _ in range(1001 + 1):
        add('Node', leaf(0x2034, u32s(-1, obj)))
    return node(0x2003, *objects)


# ---------- XForm, UVW Map et primitives ----------

STACK_CLASSES = EDIT_CLASSES + [
    ('XForm', 0x25215824, 0, 0x0810), ('UVW Map', 0xF72B1, 0, 0x0810),
    ('Box', 0x10, 0, 0x0010), ('Tube', 0x7B21, 0, 0x0010), ('Sphere', 0x11, 0, 0x0010),
    ('Bezier Position', 0x2008, 0, 0x900B), ('TCB Rotation', 0x442313, 0, 0x900C),
    ('Linear Rotation', 0x2003, 0, 0x900C), ('Bezier Scale', 0x2010, 0, 0x900D),
    ('Normal', 0xF8614, 0, 0x0810), ('Smooth', 0xF8613, 0, 0x0810),
    ('Smooth Rotation', 0x2009, 0, 0x900C), ('TCB Position', 0x442312, 0, 0x900B),
    ('Cylinder', 0x12, 0, 0x0010), ('Boolean', 0x387BB2BB, 0, 0x0010)]
S = {name: len(LEGACY) + i for i, (name, *_rest) in enumerate(STACK_CLASSES)}


def real(v):
    return leaf(0x0100, f32s(v))


def integer(v):
    return leaf(0x0101, u32s(v))


def boolean(v):
    return leaf(0x0104, u32s(v))


def turn(axis, degrees, p):
    """Rotation usuelle de `p` autour de `axis`, unitaire (formule de Rodrigues)."""
    c, s = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
    along = sum(a * b for a, b in zip(axis, p)) * (1 - c)
    cross = (axis[1] * p[2] - axis[2] * p[1], axis[2] * p[0] - axis[0] * p[2], axis[0] * p[1] - axis[1] * p[0])
    return tuple(c * v + s * w + along * a for v, w, a in zip(p, cross, axis))


def bounds(V):
    return [min(v[k] for v in V) for k in range(3)] + [max(v[k] for v in V) for k in range(3)]


def box_mesh(length, width, height, ny=1, nx=1, nz=1):
    """Les six cotes, chacun par ses carreaux : (coins, groupe, ID). `height` negative : boite
    vers le bas, carreaux vus de l'autre cote, ID du dessus et du dessous echanges."""
    V, rank = [], {}

    def add(x, y, z):
        rank[x, y, z] = len(V)
        V.append((width * (x / nx - 0.5), length * (y / ny - 0.5), height * z / nz))

    for z in (0, nz):
        for y in range(ny + 1):
            for x in range(nx + 1):
                add(x, y, z)
    outline = ([(x, 0) for x in range(nx)] + [(nx, y) for y in range(ny)]
               + [(x, ny) for x in range(nx, 0, -1)] + [(0, y) for y in range(ny, 0, -1)])
    for z in range(1, nz):
        for x, y in outline:
            add(x, y, z)
    under, over = (0, 1) if height < 0 else (1, 0)
    tiles = [([(x, y, 0), (x, y + 1, 0), (x + 1, y + 1, 0), (x + 1, y, 0)], 2, under) for y in range(ny) for x in range(nx)]
    tiles += [([(x, y, nz), (x + 1, y, nz), (x + 1, y + 1, nz), (x, y + 1, nz)], 4, over) for y in range(ny) for x in range(nx)]
    outline.append((0, 0))
    first = 0
    for count, group, mid in ((nx, 32, 4), (ny, 16, 3), (nx, 32, 5), (ny, 64, 2)):
        for z in range(nz):
            for p, q in list(zip(outline, outline[1:]))[first:first + count]:
                tiles.append(([(*p, z), (*q, z), (*q, z + 1), (*p, z + 1)], group, mid))
        first += count
    F = []
    for corners, group, mid in tiles:
        a, b, c, d = (rank[p] for p in corners)
        F += [(b, a, c, group, mid), (d, c, a, group, mid)] if height < 0 else [(a, b, c, group, mid), (c, d, a, group, mid)]
    return {'V': V, 'F': F, 'T': None}


def around(sides, radius, z, first=0, way=1):
    """Anneau de sommets ; `first` et le tour de `way` cote en degres."""
    return [(radius * math.cos(math.radians(first + way * 360 * j / sides)),
             radius * math.sin(math.radians(first + way * 360 * j / sides)), z) for j in range(sides)]


def cylinder_mesh(radius, height, sides, caps=1, levels=1, ids=(1, 2, 0)):
    """Du centre du dessous a celui du dessus. `ids` : dessous, cotes, dessus."""
    steps = [(radius * (i + 1) / caps, 0, 1, ids[0]) for i in range(caps)]
    steps += [(radius, height * (i + 1) / levels, 8, ids[1]) for i in range(levels)]
    steps += [(radius * i / caps, height, 1, ids[2]) for i in range(caps - 1, 0, -1)]
    V, F, n = [(0, 0, 0)], [], sides
    for i, (r, z, group, mid) in enumerate(steps):
        here = len(V)
        V += around(n, r, z, way=-1 if height < 0 else 1)
        for j in range(n):
            k = (j + 1) % n
            F += [(0, here + k, here + j, group, mid)] if i == 0 else [
                (here - n + j, here + k, here + j, group, mid), (here - n + j, here - n + k, here + k, group, mid)]
    last = len(V)
    F += [(last, last - n + j, last - n + (j + 1) % n, 1, ids[2]) for j in range(n)]
    return {'V': V + [(0, 0, height)], 'F': F, 'T': None}


def dome_mesh(radius, sides, first=90, ids=(1, 0)):
    """Du sommet a l'equateur, puis au centre de la base. `ids` : dome, base."""
    V, F, n = [(0, 0, radius)], [], sides
    for i, tilt in enumerate([360 * k / n for k in range(1, n // 4 + 1)] + [90]):
        here = len(V)
        V += around(n, radius * math.sin(math.radians(tilt)), radius * math.cos(math.radians(tilt)), first)
        for j in range(n):
            k = (j + 1) % n
            F += [(0, here + j, here + k, 1, ids[0])] if i == 0 else [
                (here - n + j, here + j, here + k, 1, ids[0]), (here - n + j, here + k, here - n + k, 1, ids[0])]
    last = len(V)
    F += [(last, last - n + (j + 1) % n, last - n + j, 2, ids[1]) for j in range(n)]
    return {'V': V + [(0, 0, 0)], 'F': F, 'T': None}


def tube_mesh(outer, inner, height, sides):
    V, F = [], []
    for k in range(sides):
        a = -2 * math.pi * k / sides
        V += [(r * math.cos(a), r * math.sin(a), z)
              for r, z in ((outer, 0), (outer, height), (inner, height), (inner, 0))]
    for k in range(sides):
        a, b = 4 * k, 4 * ((k + 1) % sides)
        for c, d, group in ((0, 1, 2), (1, 2, 4), (2, 3, 2), (3, 0, 4)):   # exterieur, haut, interieur, bas
            F += [(a + c, b + d, b + c, group, 0), (a + c, a + d, b + d, group, 0)]
    return {'V': V, 'F': F, 'T': None}


def modifiers_scene():
    """Meme convention que edit_scene : "X" et son double attendu "X="."""
    objects, add, _bitmap, standard, legacy_node = legacy_tools(True)
    multi = add('Multi', leaf(0x2034, u32s(*[standard('M%d' % i, (0.1 * i, 0.5, 0.5), []) for i in range(6)])),
                leaf(0x4002, u32s(6)))
    header = node(0x39BF, leaf(0x0100, b''))
    editor = add(None, edit_modifier())
    dummy = add('Dummy', leaf(0x0100, f32s(1.0)))

    def put(name, obj, expected=None, mtl=multi):
        legacy_node(name, 0, obj, mtl, (3.0, 0, 0))
        if expected:
            legacy_node(name + '=', 0, add(None, stored(expected)), multi, (3.0, 0, 0))

    def derived(stages, base, lists=None, end=(leaf(0x2501, b''),)):
        """`stages` : (modificateur, contexte), dans l'ordre d'application. `lists` remplace
        les listes de references."""
        return add(None, node(0x2032, *([leaf(0x2034, u32s(*[m for m, _ in stages[::-1]], base))] if lists is None else lists),
                              *[c for _, c in stages[::-1]], *end))

    def controller(cls, cid, values, *more, size=None, **blocks):
        """`blocks` : {'b2035': octets} remplace un bloc de sens inconnu, None le retire."""
        known = {'b2035': u32s(2), 'b2500': bytes(8), 'b3002': u32s(0), 'b3003': u32s(0x80000000, 0x80000000)}
        known.update(blocks)
        return add(None, node(S[cls], leaf(cid, f32s(*values)[:size]),
                              *[leaf(int(k[1:], 16), b) for k, b in known.items() if b is not None], *more))

    def xform(V, move=(0, 0, 0), axis=(0, 0, 1), degrees=0, scale=(1, 1, 1), scale_axis=(0, 0, 0, 1), quat=None,
              centre=(0, 0, 0), rotation_class='TCB Rotation', box=None, flags=0x100, context=(), own=(header,),
              refs=None, third=-1, prs_refs=None, prs_more=(), prs_blocks=(u32s(0), u32s(0)), parts=None, box_size=None, flags_size=None):
        """Etage XForm pour les sommets `V`. `parts` remplace des controleurs : {rang: objet},
        3 designant le centre."""
        c = {0: lambda: controller('Bezier Position', 0x2503, move),
             1: lambda: controller(rotation_class, 0x2504, quat or max_quat(axis, degrees)),
             2: lambda: controller('Bezier Scale', 0x2505, (*scale, *scale_axis)),
             3: lambda: controller('Bezier Position', 0x2503, centre)}
        p = [(parts or {}).get(i, -2) for i in range(4)]
        p = [c[i]() if x == -2 else x for i, x in enumerate(p)]
        prs = add('PRS', leaf(0x2034, u32s(*(p[:3] if prs_refs is None else prs_refs))), *prs_more,
                  *[leaf(0x7230 + i, b) for i, b in enumerate(prs_blocks) if b is not None])
        modifier = add(None, node(S['XForm'], leaf(0x2034, u32s(*((prs, p[3], third) if refs is None else refs))), *own))
        return modifier, node(0x2500, *context, leaf(0x2511, f32s(*(bounds(V) if box is None else box))[:box_size]),
                              leaf(0x2513, u32s(flags)[:flags_size]))

    def mapping(flags=0x10000000, matrix=52, box=24, context=(), own=(header,)):
        return (add(None, node(S['UVW Map'], leaf(0x2034, u32s(-1, -1)), *own)),
                node(0x2500, leaf(0x2510, bytes(matrix)), leaf(0x2511, bytes(box)), *context, leaf(0x2513, u32s(flags))))

    def parameters(values, count=None, version=b'\1\0', cls=L['ParamBlock'], spacer=(leaf(0x0004, b''),), ranks=None):
        return add(None, node(cls, leaf(0x0001, u32s(len(values) if count is None else count)), leaf(0x0005, version), *[
            node(0x0002, leaf(0x0003, u32s(i)), *spacer, *([] if v is None else [v]))
            for i, v in zip(ranks or range(len(values)), values)]))

    def shape(cls, block, *more):
        return add(None, node(S[cls], leaf(0x2034, u32s(block)), *more))

    def box_values(length=2.0, width=3.0, height=4.0, **changed):
        """`changed` : {'p3': bloc} remplace le parametre 3."""
        v = [real(length), real(width), real(height)] + [integer(1)] * 3 + [integer(0)]
        return [changed.get('p%d' % i, x) for i, x in enumerate(v)]

    def tube_values(a=2.0, b=3.0, height=4.0, sides=5, **changed):
        v = [real(a), real(b), real(height), integer(sides), integer(1), integer(1), boolean(1), integer(0),
             real(0.0), real(0.0), integer(0)]
        return [changed.get('p%d' % i, x) for i, x in enumerate(v)]

    def cylinder(radius=2.0, height=5.0, sides=6, caps=1, levels=1, version=b'\3\0', more=(), **changed):
        v = [real(radius), real(height), integer(levels), integer(caps), integer(sides), boolean(1), integer(0),
             real(0.0), real(0.0), integer(0)]
        return shape('Cylinder', parameters([changed.get('p%d' % i, x) for i, x in enumerate(v)], version=version), *more)

    def sphere(radius=3.0, sides=16, version=b'\2\0', more=(leaf(0x0100, b''),), **changed):
        v = [real(radius), integer(sides), boolean(1), real(0.5), integer(0), integer(0), integer(0)]
        return shape('Sphere', parameters([changed.get('p%d' % i, x) for i, x in enumerate(v)], version=version), *more)

    r = ridge()
    V = r['V']
    plain = add(None, stored(r))
    diagonal = (3 ** -0.5,) * 3
    lift = [(0, 0, 0)] * 5 + [(0, 0, 1)]

    def moved(points, move=(0, 0, 0), axis=(0, 0, 1), degrees=0, scale=1.0):
        return [tuple(a + b for a, b in zip(turn(axis, degrees, [scale * x for x in v]), move)) for v in points]

    def lifted(points):
        return [tuple(a + b for a, b in zip(v, d)) for v, d in zip(points, lift)]

    # ---- XForm
    for name, k in (('Shifted', {'move': (1, -2, 3), 'flags': 0}),
                    ('Rotated', {'axis': diagonal, 'degrees': 50, 'flags': 0x10000000}),
                    ('Scaled', {'scale': 1.25, 'flags': 0x10000100}),
                    ('Composed', {'move': (1, -2, 3), 'axis': (1, 0, 0), 'degrees': 30, 'scale': 2.0})):
        put(name, derived([xform(V, **dict(k, scale=(k.get('scale', 1.0),) * 3))], plain), ridge(V=moved(V, **{a: b for a, b in k.items() if a != 'flags'})))
    put('Linear', derived([xform(V, axis=(0, 1, 0), degrees=20, rotation_class='Linear Rotation')], plain),
        ridge(V=moved(V, axis=(0, 1, 0), degrees=20)))
    # L'axe d'une echelle uniforme ne compte pas, ni un ecart d'arrondi entre ses facteurs.
    put('NoisyScale', derived([xform(V, scale=(1.2, 1.200001, 1.199999), scale_axis=max_quat((1, 0, 0), 40))], plain),
        ridge(V=moved(V, scale=1.2)))
    once = moved(V, move=(0, 5, 0))
    put('Twice', derived([xform(V, move=(0, 5, 0)), xform(once, axis=(0, 0, 1), degrees=90)], plain),
        ridge(V=moved(once, degrees=90)))
    put('EditedAfter', derived([xform(V, scale=(2, 2, 2)), (editor, edit(r, moves=lift))], plain),
        ridge(V=lifted(moved(V, scale=2.0))))
    # Un sommet a un cent-millieme de la boite : ecart d'arrondi, le maillage est le bon.
    put('NearBox', derived([xform(V, move=(1, 0, 0), box=[x + 1e-5 for x in bounds(V)])], plain),
        ridge(V=moved(V, move=(1, 0, 0))))

    # 0x2500 : l'autre valeur rencontree.
    always = controller('Bezier Position', 0x2503, (1, 0, 0), b2500=u32s(0x80000000, 0x7FFFFFFF))
    put('OtherRange', derived([xform(V, parts={0: always})], plain), ridge(V=moved(V, move=(1, 0, 0))))

    put('NamedXForm', derived([xform(V, move=(1, 0, 0), own=(node(0x39BF, leaf(0x0100, utf16('jh'))),))], plain),
        ridge(V=moved(V, move=(1, 0, 0))))

    # Echelle inegale selon des axes inclines : A S At, chaque facteur le long de son axe.
    def stretched(points, scale, axis=(0, 0, 1), degrees=0):
        return [turn(axis, degrees, [s * x for s, x in zip(scale, turn(axis, -degrees, v))]) for v in points]

    def turned(m):
        """Les memes faces, vues de l'autre cote."""
        return dict(m, F=[(a, c, b, g, i) for a, b, c, g, i in m['F']], TF=[(a, c, b) for a, b, c in m['TF']])

    tilt, uneven = {'axis': diagonal, 'degrees': 40}, (1.5, 0.5, 2.0)
    put('Uneven', derived([xform(V, move=(1, -2, 3), axis=(1, 0, 0), degrees=30, scale=uneven, scale_axis=max_quat(diagonal, 40))],
                          plain),
        ridge(V=moved(stretched(V, uneven, **tilt), move=(1, -2, 3), axis=(1, 0, 0), degrees=30)))
    put('UnevenZ', derived([xform(V, scale=(1, 1, 0.999))], plain), ridge(V=stretched(V, (1, 1, 0.999))))
    # Miroir : les sommets passent de l'autre cote, les faces regardent toujours dehors.
    through = moved(V, scale=-1.0)
    mirror = {'scale': (-1, -1, -1)}
    put('MirroredThrough', derived([xform(V, **mirror)], plain), turned(ridge(V=through)))
    put('MirroredUneven', derived([xform(V, scale=(-1.5, -0.5, -2.0), scale_axis=max_quat(diagonal, 40))], plain),
        turned(ridge(V=stretched(through, uneven, **tilt))))
    put('MirroredTwice', derived([xform(V, **mirror), xform(through, **mirror)], plain), r)
    whole_editor = add(None, edit_modifier(level=b'\0\0'))
    # Le sommet deplace sort de la boite recue : celle du XForm est celle du maillage edite.
    raise_top = [(0, 0, 0)] * 5 + [(0, 0, 3)]
    raised = V[:5] + [(V[5][0], V[5][1], V[5][2] + 3)]
    put('XFormOverEdit', derived([(whole_editor, edit(r, moves=raise_top)), xform(raised, scale=(2, 2, 2))], plain),
        ridge(V=moved(raised, scale=2.0)))
    # Une face creee apres le miroir garde l'enroulement qu'elle y a recu.
    fin = {'new_v': [(-1, 0, -3)], 'new_f': [(1, 4, 6, 4, 3)], 'new_t': [(0.25, 0.5, 0)], 'new_tf': [(1, 4, 6)]}
    flipped = turned(ridge(V=through))
    put('MirroredThenEdited', derived([xform(V, **mirror), (whole_editor, edit(r, **fin))], plain),
        ridge(V=through + fin['new_v'], F=flipped['F'] + fin['new_f'], T=r['T'] + fin['new_t'], TF=flipped['TF'] + fin['new_tf']))
    # Faces 0 et 1 remises a l'endroit par l'auteur, coins 2 et 3 simplement tournes : les
    # premieres restent telles quelles, les autres sont redressees.
    back = [(a, c, b) for a, b, c, _g, _i in r['F'][:2]] + [(b, c, a) for a, b, c, _g, _i in r['F'][2:]]
    put('MirroredThenTurned', derived([xform(V, **mirror), (whole_editor, edit(ridge(T=None), corners=back))], add(None, stored(ridge(T=None)))),
        ridge(V=through, T=None, F=[(a, c, b, g, i) for a, b, c, g, i in r['F'][:2]] + [(b, a, c, g, i) for a, b, c, g, i in r['F'][2:]]))
    # De meme quand des sommets supprimes decalent les numeros : le 0, porte par la seule face 0
    # et la face 1, disparait avec elles.
    after = [(b - 1, a - 1, c - 1) for a, b, c, _g, _i in r['F'][2:]]
    put('MirroredThenTrimmed', derived([xform(V, **mirror), (whole_editor, edit(ridge(T=None), del_f=[0, 0], del_v=[0], corners=after))],
                                       add(None, stored(ridge(T=None)))),
        ridge(V=through[1:], T=None, F=[(*c, 1, f[4]) for c, f in zip(after, r['F'][2:])]))
    # Une face degeneree est a la fois tournee et inversee : elle compte pour tournee.
    sliver = ridge(T=None, F=r['F'] + [(0, 0, 1, 4, 3)])
    put('MirroredSliver', derived([xform(V, **mirror), (whole_editor, edit(sliver, corners=[f[:3] for f in r['F']] + [(0, 1, 0)]))],
                                  add(None, stored(sliver))),
        dict(sliver, V=through, F=[(a, c, b, g, i) for a, b, c, g, i in r['F']] + [(0, 0, 1, 4, 3)]))
    # Un Edit Mesh laisse au niveau 0 leve la selection du precedent.
    put('SelectedThenWhole', derived([(editor, edit(r)), (whole_editor, edit(r)), xform(V, move=(1, 0, 0))], plain),
        ridge(V=moved(V, move=(1, 0, 0))))
    # Un Edit Mesh vide aussi.
    unused = {'kind': 0, 'data': {0x3000: None}, 'topology': dict.fromkeys((0x3010, 0x3020, 0x3030, 0x2840))}
    put('SelectedThenEmpty', derived([(editor, edit(r)), (whole_editor, edit(r, **unused)), xform(V, move=(1, 0, 0))], plain),
        ridge(V=moved(V, move=(1, 0, 0))))
    put('SmoothTurn', derived([xform(V, axis=(0, 1, 0), degrees=20, rotation_class='Smooth Rotation')], plain),
        ridge(V=moved(V, axis=(0, 1, 0), degrees=20)))
    put('TcbMove', derived([xform(V, parts={0: controller('TCB Position', 0x2503, (1, 0, 0))})], plain),
        ridge(V=moved(V, move=(1, 0, 0))))
    # Parent ecrase en Z, enfant a l'echelle inverse : le residu d'axe du parent ne compte pas.
    press = legacy_node('Press', 0, dummy, -1, (0, 0, 0), scale=(1, 1, 1e-22, 1e-15, 0, 0, 1))
    legacy_node('Pressed', press, plain, multi, (0, 0, 0), scale=(1, 1, 1e22))
    legacy_node('Pressed=', 0, plain, multi, (0, 0, 0))

    # Un axe au-dessus du bruit compte, meme infime : l'echelle inverse de l'enfant le revele.
    tiny = math.degrees(2e-9)
    lean = legacy_node('Lean', 0, dummy, -1, (0, 0, 0), scale=(1, 1, 1e-7, *max_quat((1, 0, 0), tiny)))
    legacy_node('Leaning', lean, plain, multi, (0, 0, 0), scale=(1, 1, 1e7))
    legacy_node('Leaning=', 0, add(None, stored(ridge(V=stretched([(x, y, 1e7 * z) for x, y, z in V], (1, 1, 1e-7), (1, 0, 0), tiny)))),
                multi, (0, 0, 0))

    # ---- Normal et Smooth
    def still(cls, values, flags=0x10000100, matrix=52, own=(header,), link=None, version=b'\1\0'):
        """Modificateur sans effet sur les sommets ; sa boite n'est pas celle du maillage."""
        block = parameters(values, version=version, spacer=()) if link is None else link
        return (add(None, node(S[cls], leaf(0x2034, u32s(block)), *own)),
                node(0x2500, leaf(0x2510, bytes(matrix)), leaf(0x2511, f32s(*[7] * 6)), leaf(0x2513, u32s(flags))))

    def normal(unify=0, flip=1, version=b'\0\0', **k):
        return still('Normal', [integer(unify), integer(flip)], version=version, **k)

    def smooth(**k):
        return still('Smooth', [integer(1), real(0.5236), integer(0), integer(0)], **k)

    put('NormalFlip', derived([normal()], plain), turned(r))
    put('NormalTwice', derived([normal(), normal(flags=0x14000000, version=bytes(4))], plain), r)
    put('MirroredThenNormal', derived([xform(V, **mirror), normal()], plain), turned(ridge(V=through)))
    put('NormalThenMoved', derived([normal(), (whole_editor, edit(r, moves=lift))], plain), turned(ridge(V=lifted(V))))
    put('NormalThenShifted', derived([normal(), xform(V, move=(1, 0, 0))], plain), turned(ridge(V=moved(V, move=(1, 0, 0)))))
    # Sous un noeud lui-meme en miroir.
    for name, stages in (('MirroredNode', [xform(V, **mirror)]), ('MirroredNormalNode', [xform(V, **mirror), normal()])):
        for suffix, obj in (('', derived(stages, plain)), ('=', add(None, stored(turned(ridge(V=through)))))):
            legacy_node(name + suffix, 0, obj, multi, (3.0, 0, 0), scale=(-1, 1, 1))
    put('Smoothed', derived([smooth()], plain), r)
    put('SmoothedOver', derived([smooth(), (whole_editor, edit(r, groups=8))], plain),
        ridge(F=[(a, b, c, 8, i) for a, b, c, _g, i in r['F']]))
    # La derniere face recue n'a pas de groupes dans 0x2840 : ceux du Smooth manquent encore.
    put('SmoothedPartly', derived([smooth(), (whole_editor, edit(r, del_f=[0]))], plain), ridge(F=r['F'][1:], TF=r['TF'][1:]))

    # ---- UVW Map
    put('MappedOwn', derived([mapping(flags=0x140, own=(header, leaf(0x0100, b'')))], plain), r)
    put('Mapped', derived([mapping(), mapping(flags=0x14000000), mapping(flags=0x100)], plain), r)
    put('MappedBetween', derived([(editor, edit(r, moves=lift)), mapping(flags=0x10000100),
                                  (editor, edit(r, del_f=[0]))], plain),
        ridge(V=lifted(V), F=r['F'][1:], TF=r['TF'][1:]))

    # ---- Primitives
    box = shape('Box', parameters(box_values()))
    tube = shape('Tube', parameters(tube_values()))
    b = box_mesh(2.0, 3.0, 4.0)
    put('Box', box, b)
    put('BoxBare', shape('Box', parameters(box_values(5.0, 1.0, 0.5), spacer=())), box_mesh(5.0, 1.0, 0.5))
    put('BoxLongVersion', shape('Box', parameters(box_values(), version=u32s(1))), b)
    put('Tube', tube, tube_mesh(3.0, 2.0, 4.0, 5))
    put('TubeSwapped', shape('Tube', parameters(tube_values(6.0, 1.0, 2.0, 24))), tube_mesh(6.0, 1.0, 2.0, 24))
    put('TubeTriangle', shape('Tube', parameters(tube_values(sides=3))), tube_mesh(3.0, 2.0, 4.0, 3))
    # Sous un Edit Mesh : 16 ou 24 cotes, le plus grand rayon d'abord.
    for name, sides in (('TubeEdited', 16), ('TubeEditedFine', 24)):
        c = tube_mesh(3.0, 2.0, 4.0, sides)
        put(name, derived([(editor, edit(c, moves=[(0, 0, 0)] * (4 * sides - 1) + [(0, 0, -1)]))],
                          shape('Tube', parameters(tube_values(3.0, 2.0, sides=sides)))),
            dict(c, V=c['V'][:-1] + [(*c['V'][-1][:2], -1.0)]))
    put('BoxMoved', derived([xform(b['V'], move=(0, 0, 7))], box), dict(b, V=moved(b['V'], move=(0, 0, 7))))
    keep = [(0, 0, 0)] * 7 + [(1, 1, 1)]
    put('BoxEdited', derived([(editor, edit(b, moves=keep, groups=0))], box),
        dict(b, V=b['V'][:7] + [tuple(x + 1 for x in b['V'][7])], F=[(*f[:3], 0, f[4]) for f in b['F']]))
    # La Box videe puis remplie, avec des UV qu'elle n'avait pas.
    whole = {'del_f': [0] * 12, 'del_v': [0] * 8, 'new_v': V, 'new_f': r['F']}
    put('BoxReplaced', derived([(editor, edit(b, new_t=r['T'], new_tf=r['TF'], **whole))], box), r)
    put('BoxReplacedBare', derived([(editor, edit(b, **whole))], box), ridge(T=None))

    # Hauteur negative, plusieurs segments.
    put('BoxDown', shape('Box', parameters(box_values(height=-4.0))), box_mesh(2.0, 3.0, -4.0))
    cut = {'p3': integer(2), 'p4': integer(3), 'p5': integer(3)}
    put('BoxCut', shape('Box', parameters(box_values(**cut))), box_mesh(2.0, 3.0, 4.0, 2, 3, 3))
    put('BoxCutDown', shape('Box', parameters(box_values(height=-4.0, **cut))), box_mesh(2.0, 3.0, -4.0, 2, 3, 3))
    c = box_mesh(2.0, 3.0, 4.0, 2, 3, 3)
    put('BoxCutMoved', derived([xform(c['V'], move=(0, 0, 7))], shape('Box', parameters(box_values(**cut)))),
        dict(c, V=moved(c['V'], move=(0, 0, 7))))
    d = box_mesh(2.0, 3.0, -4.0)
    put('BoxDownEdited', derived([(editor, edit(d, moves=keep))], shape('Box', parameters(box_values(height=-4.0)))),
        dict(d, V=d['V'][:7] + [tuple(x + 1 for x in d['V'][7])]))

    put('Cylinder', cylinder(), cylinder_mesh(2.0, 5.0, 6))
    put('CylinderDown', cylinder(height=-5.0, sides=7), cylinder_mesh(2.0, -5.0, 7))
    put('CylinderTriangle', cylinder(sides=3), cylinder_mesh(2.0, 5.0, 3))
    put('CylinderCaps', cylinder(caps=2), cylinder_mesh(2.0, 5.0, 6, 2))
    put('CylinderCut', cylinder(caps=3, levels=4), cylinder_mesh(2.0, 5.0, 6, 3, 4))
    put('CylinderFirst', cylinder(version=u32s(3)), cylinder_mesh(2.0, 5.0, 6, ids=(0, 0, 0)))
    c = cylinder_mesh(2.0, 5.0, 6, 2)
    lifted_top = [(0, 0, 0)] * (len(c['V']) - 1) + [(0, 0, 1)]
    put('CylinderEdited', derived([(editor, edit(c, moves=lifted_top))], cylinder(caps=2)),
        dict(c, V=c['V'][:-1] + [(0, 0, 6.0)]))
    # ID de materiau du Cylinder gardes, puis fixes par l'Edit Mesh.
    c = cylinder_mesh(2.0, 5.0, 6)
    put('CylinderUnderMap', derived([mapping()], cylinder()), c)
    put('CylinderRepainted', derived([(editor, edit(c, ids=[3 << 5] * len(c['F'])))], cylinder()),
        dict(c, F=[(*f[:4], 3) for f in c['F']]))
    grey = standard('Grey', (0.5, 0.5, 0.5), [])
    put('CylinderOneMaterial', cylinder(), mtl=grey)
    put('SphereOneMaterial', sphere(more=()), mtl=grey)
    put('Sphere', sphere(), dome_mesh(3.0, 16))
    put('SphereUneven', sphere(sides=14), dome_mesh(3.0, 14))
    put('SphereSmallest', sphere(sides=4), dome_mesh(3.0, 4))
    put('SpherePlain', sphere(more=()), dome_mesh(3.0, 16, first=0, ids=(0, 0)))
    c = dome_mesh(3.0, 16)
    put('SphereEdited', derived([(editor, edit(c, moves=[(1, 0, 0), (0, 1, 0)] + [(0, 0, 0)] * (len(c['V']) - 2)))], sphere()),
        dict(c, V=[(1, 0, 3.0), tuple(a + b for a, b in zip(c['V'][1], (0, 1, 0)))] + c['V'][2:]))

    # Refus. Le motif attendu est dans tu_cgmesh_io_max.cpp.
    nan, inf = float('nan'), float('inf')
    low, high = list(bounds(V)), list(bounds(V))
    low[1] -= 0.01
    high[5] += 0.01
    odd = add('Position', leaf(0x2503, f32s(0, 0, 0)))

    for name, k in (
            ('Centred', {'centre': (0, 0, 1)}),
            ('WithMatrix', {'context': [leaf(0x2510, bytes(52))]}),
            ('Animated', {'parts': {0: controller('Bezier Position', 0x2503, (0, 0, 0), leaf(0x2522, bytes(8)))}}),
            ('AnimatedTurn', {'parts': {1: controller('TCB Rotation', 0x2504, (0, 0, 0, 1), leaf(0x2524, bytes(8)))}}),
            ('Mirrored', {'scale': (-1, 1, 1)}),
            ('MirroredTwoAxes', {'scale': (-1, 1, -1)}),
            ('MirroredXY', {'scale': (-1, -1, 1)}),
            ('LongAxis', {'scale': (1, 2, 3), 'scale_axis': (3, 0, 0, 4)}),
            ('NullAxis', {'scale': (1, 2, 3), 'scale_axis': (0, 0, 0, 0)}),
            ('Flattened', {'scale': (0, 0, 0)}),
            ('FlattenedOneAxis', {'scale': (1, 0, 1)}),
            ('ShrunkOneAxis', {'scale': (1, 1, 1e-7)}),
            ('SwollenMirror', {'scale': (-1, -1e7, -1)}),
            ('LowBox', {'box': low}),
            ('HighBox', {'box': high}),
            ('NanBox', {'box': [nan] * 6}),
            ('NanMove', {'move': (nan, 0, 0)}),
            ('InfiniteScale', {'scale': (inf, inf, inf)}),
            ('NanScaleAxis', {'scale_axis': (0, 0, nan, 1)}),
            ('NullTurn', {'quat': (0, 0, 0, 0)}),
            ('LongTurn', {'quat': (0, 0, 0, 1.01)}),
            ('Overflowing', {'scale': (3e38,) * 3}),
            ('Shrunk', {'scale': (1e-7,) * 3}),
            ('Swollen', {'scale': (1e7,) * 3}),
            ('XFormFlags', {'flags': 0x14000000}),
            ('XFormShortBox', {'box_size': 20}),
            ('XFormShortFlags', {'flags_size': 2}),
            ('XFormContextBlock', {'context': [leaf(0x2599, b'')]}),
            ('XFormOwnBlock', {'own': [header, leaf(0x2800, bytes(2))]}),
            ('XFormFullHeader', {'own': [node(0x39BF, leaf(0x0100, bytes(2)))]}),
            ('XFormFewReferences', {'refs': (dummy, dummy)}),
            ('XFormThirdReference', {'third': dummy}),
            ('NoController', {'refs': (dummy, dummy, -1)}),
            ('ShortPrs', {'prs_refs': (-1, -1)}),
            ('OddPrs', {'prs_more': [leaf(0x7232, b'')]}),
            ('OddPosition', {'parts': {0: odd}}),
            ('OddTurn', {'parts': {1: odd}}),
            ('OddScale', {'parts': {2: odd}}),
            ('OddCentre', {'parts': {3: odd}}),
            ('LinkedController', {'parts': {0: controller('Bezier Position', 0x2503, (0, 0, 0), b2035=u32s(2, 0, dummy))}}),
            *[('%s%s' % (state, block), {'parts': {part: controller(cls, 0x2503 + part % 3, value, **{'b' + block: data})}})
              for block, wrong in (('2035', u32s(77)), ('2500', bytes(12)), ('3002', u32s(2)), ('3003', bytes(8)))
              for state, data, part, cls, value in (
                  ('Odd', wrong, 2, 'Bezier Scale', (1, 1, 1, 0, 0, 0, 1)), ('No', None, 3, 'Bezier Position', (0, 0, 0)))],
            ('OddRange', {'parts': {1: controller('TCB Rotation', 0x2504, (0, 0, 0, 1), b2500=u32s(0, 160))}}),
            ('Odd7230', {'prs_blocks': (u32s(9), u32s(0))}), ('Odd7231', {'prs_blocks': (u32s(0), u32s(0, 0))}),
            ('No7230', {'prs_blocks': (None, u32s(0))}), ('No7231', {'prs_blocks': (u32s(0), None)}),
            ('ControllerBlock', {'parts': {2: controller('Bezier Scale', 0x2505, (1, 1, 1, 0, 0, 0, 1), leaf(0x2599, b''))}}),
            ('ShortValue', {'parts': {2: controller('Bezier Scale', 0x2505, (1, 1, 1, 0, 0, 0, 1), size=12)}})):
        put(name, derived([xform(V, **k)], plain))
    spoiled = V[:5] + [(nan, 0, 0)]
    put('NanVertex', derived([xform(V)], add(None, stored(ridge(V=spoiled)))))
    put('XFormAfterEdit', derived([(editor, edit(r)), xform(V)], plain))
    put('XFormOnStaleBox', derived([(whole_editor, edit(r, moves=raise_top)), xform(V)], plain))
    far = moved(V, move=(3e38, 0, 0))
    put('OverflowingTwice', derived([xform(V, move=(3e38, 0, 0)), xform(far, move=(3e38, 0, 0))], plain))
    # Listes de references doubles, contradictoires, incoherentes ; fin de pile absente ou double.
    stage = xform(V)
    m, end = stage[0], leaf(0x2501, b'')
    dense = leaf(0x2034, u32s(m, plain))
    for name, k in (('TwoLists', {'lists': [dense, dense]}),
                    ('BothLists', {'lists': [dense, leaf(0x2035, u32s(2, 0, m, 1, plain))]}),
                    ('RaggedList', {'lists': [leaf(0x2034, u32s(m, plain) + b'\1\2\3')]}),
                    ('EmptyList', {'lists': [leaf(0x2034, b'')]}),
                    ('SparseCount', {'lists': [leaf(0x2035, u32s(9, 0, m, 1, plain))]}),
                    ('SparseTwice', {'lists': [leaf(0x2035, u32s(3, 0, m, 0, m, 1, plain))]}),
                    ('SparseOutside', {'lists': [leaf(0x2035, u32s(2, 0, m, 2, plain))]}),
                    ('SparseRagged', {'lists': [leaf(0x2035, u32s(2, 0, m, 1, plain, 7))]}),
                    ('SparseEmpty', {'lists': [leaf(0x2035, u32s(0))]}),
                    ('TwoEnds', {'end': (end, end)}), ('NoEnd', {'end': ()})):
        put(name, derived([stage], plain, **k))
    # Autant de contextes que d'emplacements annonces : seul le double est fautif.
    put('SparseDouble', derived([stage, stage], plain, lists=[leaf(0x2035, u32s(3, 0, m, 0, m, 2, plain))]))
    # Boite d'un maillage vide, telle que dans les fichiers.
    put('XFormAfterEmptied', derived([(editor, edit(r, del_f=[0] * 4, del_v=[0] * 6)),
                                      xform(V, box=[1e30] * 3 + [-1e30] * 3)], plain))
    for name, k in (('MapFlags', {'flags': 0x10000200}), ('MapText', {'own': [header, leaf(0x0100, b'jh')]}), ('MapMatrix', {'matrix': 48}), ('MapBox', {'box': 20}),
                    ('MapContextBlock', {'context': [leaf(0x2512, b'')]}), ('MapHeader', {'own': [node(0x39BF)]}),
                    ('MapOwnBlock', {'own': [leaf(0x2800, bytes(2))]})):
        put(name, derived([mapping(**k)], plain))
    put('NormalFlags', derived([normal(flags=0x10000200)], plain))
    put('NormalMatrix', derived([normal(matrix=48)], plain))
    put('NormalText', derived([normal(own=(header, leaf(0x0100, b'')))], plain))
    put('NormalUnify', derived([normal(unify=1)], plain))
    put('NormalNoFlip', derived([normal(flip=0)], plain))
    put('NormalOff', derived([normal(flags=0x10000140)], plain))
    put('NormalVersion', derived([normal(version=b'\1\0')], plain))
    put('NormalNoBlock', derived([normal(link=dummy)], plain))
    put('NormalOnSelection', derived([(editor, edit(r)), normal()], plain))
    put('NormalThenMirrored', derived([normal(), xform(V, **mirror)], plain))
    put('NormalTextOnly', derived([(add(None, node(S['Normal'], header, leaf(0x0100, b''))), normal()[1])], plain))
    put('NormalThenUvs', derived([normal(), (whole_editor, edit(r, uv_corners=r['TF']))], plain))
    # Faces inversees par l'auteur apres un miroir, mais sur d'autres sommets : toutes detachees,
    # ou un seul sommet remplace.
    bare = ridge(T=None)
    flip = [(a, c, b) for a, b, c, _g, _i in r['F']]
    put('MirroredThenDetached', derived([xform(V, **mirror), (whole_editor, edit(bare, clones=range(6), corners=[tuple(x + 6 for x in t) for t in flip]))],
                                        add(None, stored(bare))))
    put('MirroredThenWelded', derived([xform(V, **mirror), (whole_editor, edit(bare, clones=[5], corners=[tuple(6 if x == 5 else x for x in t) for t in flip]))],
                                      add(None, stored(bare))))
    put('SmoothFlags', derived([smooth(flags=1)], plain))
    put('SmoothMatrix', derived([smooth(matrix=48)], plain))
    keep = (SAME,) * 3
    put('NormalThenCorners', derived([normal(), (whole_editor, edit(r, corners=[keep, keep, keep, (2, SAME, SAME)]))], plain))
    put('UvOnKeptBox', derived([(editor, edit(b, new_v=V[:3], new_f=[(8, 9, 10, 0, 0)], new_t=r['T'],
                                              new_tf=[(0, 1, 2)]))], box))
    put('PartlyReplaced', derived([(editor, edit(b, del_f=[0] * 11, new_f=[(0, 1, 2, 0, 0)], new_t=r['T'],
                                                 new_tf=[(0, 1, 2)]))], box))

    for name, k in (('BoxNegativeWidth', {'width': -4.0}), ('BoxNegativeLength', {'length': -2.0}), ('BoxFlat', {'width': 0.0}),
                    ('BoxNan', {'length': nan}), ('BoxInfinite', {'height': inf}), ('BoxHuge', {'width': 2e7}),
                    ('BoxNoHeight', {'height': 0.0}), ('BoxNanHeight', {'height': nan}), ('BoxDeep', {'height': -2e7}),
                    ('BoxSegments3', {'p3': integer(0)}), ('BoxSegments4', {'p4': integer(1001)}),
                    ('BoxSegments5', {'p5': integer(0xFFFFFFFF)}), ('BoxCrowded', {'p3': integer(300), 'p4': integer(300)}),
                    ('BoxMapped', {'p6': integer(1)}), ('BoxAnimated', {'p1': None}), ('BoxOddType', {'p0': integer(2)}),
                    ('BoxLongValue', {'p2': leaf(0x0100, f32s(1, 1))})):
        put(name, shape('Box', parameters(box_values(**k))))
    v = box_values()
    for name, block in (('BoxFew', parameters(v[:6])), ('BoxMany', parameters(v + [integer(0)])),
                        ('BoxTwice', parameters(v, ranks=[0, 1, 2, 3, 4, 5, 5])),
                        ('BoxRank', parameters(v, ranks=[0, 1, 2, 3, 4, 5, 7])),
                        ('BoxCount', parameters(v, count=8)), ('BoxVersion', parameters(v, version=b'\2\0')),
                        ('BoxVersionSize', parameters(v, version=b'\1\0\0')), ('BoxHighVersion', parameters(v, version=u32s(0x10001))),
                        ('BoxSpacer', parameters(v, spacer=(leaf(0x0004, b'\0'),))),
                        ('BoxExtra', parameters(v, spacer=(leaf(0x0009, b''),))),
                        ('BoxNoBlock', dummy)):
        put(name, shape('Box', block))
    put('BoxOwnBlock', shape('Box', parameters(v), leaf(0x2599, b'')))
    put('BoxNoReference', add(None, node(S['Box'], leaf(0x2034, b''))))
    for name, k in (('TubeEqual', {'a': 3.0}), ('TubeNegative', {'a': -2.0}), ('TubeSolid', {'b': 0.0}),
                    ('TubeDown', {'height': -1.0}), ('TubeTwoSides', {'sides': 2}), ('TubeCrowded', {'sides': 1001}),
                    ('TubeHostile', {'sides': 0xFFFFFFFF}), ('TubeSegments4', {'p4': integer(2)}),
                    ('TubeSegments5', {'p5': integer(2)}), ('TubeFacets', {'p6': boolean(0)}),
                    ('TubeSliced', {'p7': integer(1)}), ('TubeFrom', {'p8': real(1.0)}), ('TubeTo', {'p9': real(1.0)}),
                    ('TubeMapped', {'p10': integer(1)}), ('TubeSmoothType', {'p6': integer(1)})):
        put(name, shape('Tube', parameters(tube_values(**k))))
    put('BadBoxUnderMap', derived([mapping()], shape('Box', parameters(box_values(width=-1.0)))))
    for name, k in (('CylinderNegative', {'radius': -2.0}), ('CylinderThin', {'radius': 0.0}), ('CylinderNan', {'radius': nan}),
                    ('CylinderFlat', {'height': 0.0}), ('CylinderInfinite', {'height': -inf}), ('CylinderNanHeight', {'height': nan}),
                    ('CylinderTwoSides', {'sides': 2}), ('CylinderHostile', {'sides': 0xFFFFFFFF}),
                    ('CylinderNoLevel', {'levels': 0}), ('CylinderNoCap', {'caps': 0}), ('CylinderManyCaps', {'caps': 1001}),
                    ('CylinderManyLevels', {'levels': 0xFFFFFFFF}), ('CylinderCrowded', {'sides': 1000, 'caps': 51}),
                    ('CylinderFacets', {'p5': boolean(0)}), ('CylinderSliced', {'p6': integer(1)}),
                    ('CylinderFrom', {'p7': real(1.0)}), ('CylinderTo', {'p8': real(1.0)}), ('CylinderMapped', {'p9': integer(1)}),
                    ('CylinderVersion', {'version': b'\1\0'}), ('CylinderOwnBlock', {'more': (leaf(0x0100, b''),)})):
        put(name, cylinder(**k))
    for name, k in (('SphereNegative', {'radius': -3.0}), ('SphereInfinite', {'radius': inf}), ('SphereThreeSides', {'sides': 3}),
                    ('SphereHostile', {'sides': 0xFFFFFFFF}), ('SphereCrowded', {'sides': 800}), ('SphereFacets', {'p2': boolean(0)}),
                    ('SphereWhole', {'p3': real(0.0)}), ('SphereLess', {'p3': real(0.6)}), ('SphereNan', {'p3': real(nan)}),
                    ('SphereSquashed', {'p4': integer(1)}), ('SphereBased', {'p5': integer(1)}), ('SphereMapped', {'p6': integer(1)}),
                    ('SphereVersion', {'version': b'\3\0'}), ('SphereText', {'more': (leaf(0x0100, bytes(4)),)}),
                    ('SphereTurned', {'more': (), 'sides': 14})):
        put(name, sphere(**k))
    # Rangs des sommets et des faces non etablis : rien ne peut les designer.
    put('BoxCutEdited', derived([mapping(), (editor, edit(box_mesh(2.0, 3.0, 4.0, 2, 3, 3)))], shape('Box', parameters(box_values(**cut)))))
    for name, k in (('CylinderCapsEdited', {'caps': 3}), ('CylinderLevelsEdited', {'levels': 2})):
        put(name, derived([(editor, edit(cylinder_mesh(2.0, 5.0, 6, **k)))], cylinder(**k)))
    for name, a, sides in (('TubeSidesEdited', 3.0, 20), ('TubeSwappedEdited', 2.0, 16)):
        put(name, derived([(editor, edit(tube_mesh(3.0, 2.0, 4.0, sides)))],
                          shape('Tube', parameters(tube_values(a, 5.0 - a, sides=sides)))))
    put('SpherePlainEdited', derived([(editor, edit(dome_mesh(3.0, 16)))], sphere(more=())))

    # Une Box sans materiau et au nom par defaut est un repere de construction.
    put('Box01', box, mtl=-1)
    put('Tube01', tube, mtl=-1)
    put('Cylinder01', cylinder(), mtl=-1)
    put('Sphere01', sphere(), mtl=-1)
    put('Box02', box, mtl=dummy)
    put('Box03', box, mtl=0x7FFFFFF)
    put('Box04', box, mtl=-1)
    put('Box04', box, mtl=-1)
    put('Box05', derived([mapping()], box), mtl=-1)
    # Une Box nommee, une autre primitive et un maillage ordinaire restent. "Box" sans chiffres
    # est un nom choisi.
    for name in ('Box1b', 'Box', 'BoxTop', 'Tube06'):
        put(name, box, mtl=-1)
    put('Unpainted', plain, mtl=-1)
    union = add(None, node(S['Boolean'], leaf(0x2034, u32s(dummy))))
    put('UnionEdited', derived([(editor, edit(r))], union))
    for i in range(7):
        put('Union%d' % i, union)
    return node(0x2003, *objects)


def legacy_directory(classes=LEGACY):
    return b''.join(node(0x2040, leaf(0x2060, struct.pack('<iIII', -1, a, b, sc)), leaf(0x2042, utf16(name)))
                    for name, a, b, sc in classes)


def tiff(width, height, pixel, compression=1):
    """RVB 8 bits, une bande, sans compression quoi que dise `compression`."""
    strip = b''.join(bytes(pixel(x, y)) for y in range(height) for x in range(width))
    tags = [(256, width), (257, height), (258, None), (259, compression), (262, 2), (273, 8), (277, 3),
            (278, height), (279, len(strip))]
    directory = 8 + len(strip)
    after = directory + 2 + 12 * len(tags) + 4
    return (b'II*\0' + u32s(directory) + strip + struct.pack('<H', len(tags))
            + b''.join(struct.pack('<HHII', t, 3, 3, after) if v is None else struct.pack('<HHII', t, 4, 1, v)
                       for t, v in tags) + u32s(0) + struct.pack('<HHH', 8, 8, 8))


def cel(width, height):
    """Animator, palette de gris sur 6 bits, indices croissants de gauche a droite."""
    return (struct.pack('<HHHHHBBI', 0x9119, width, height, 0, 0, 8, 0, width * height).ljust(32, b'\0')
            + bytes(i // 4 for i in range(256) for _ in range(3))
            + bytes(x * 255 // (width - 1) for _ in range(height) for x in range(width)))


def jpeg(side, lost=()):
    """Gris 200 uni, side x side blocs, un marqueur de reprise apres chaque bloc, sauf ceux de `lost`."""
    def segment(marker, data):
        return struct.pack('>BBH', 0xFF, marker, len(data) + 2) + data
    count = side * side
    # Table DC : 0 -> categorie 0, 10 -> categorie 7 ; table AC : 0 -> fin de bloc.
    head = (b'\xff\xd8' + segment(0xDB, bytes((0,)) + bytes((8,)) * 64)
            + segment(0xC0, struct.pack('>BHHBBBB', 8, 8 * side, 8 * side, 1, 1, 0x11, 0))
            + segment(0xC4, bytes((0, 1, 1)) + bytes(14) + bytes((0, 7)))
            + segment(0xC4, bytes((0x10, 1)) + bytes(15) + bytes((0,)))
            + segment(0xDD, struct.pack('>H', 1)) + segment(0xDA, bytes((1, 1, 0, 0, 63, 0))))
    block = bytes((0b10100100, 0b00111111))    # 10, puis 72 sur 7 bits, 0, bourrage
    return head + b''.join(block + (bytes((0xFF, 0xD0 + i % 8)) if i + 1 < count and i not in lost else b'')
                           for i in range(count)) + b'\xff\xd9'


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
    for name, classes, content in (('legacy_edit_mesh.max', EDIT_CLASSES, edit_scene()),
                                   ('legacy_repeated_edit.max', EDIT_CLASSES, repeated_edit_scene()),
                                   ('legacy_modifiers.max', STACK_CLASSES, modifiers_scene()),
                                   ('legacy_mixed.max', MIXED_CLASSES, mixed_scene())):
        data = compound_file({'ClassDirectory2': legacy_directory(LEGACY + classes), 'Scene': content})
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
    for name, content in (('quad.tif', tiff(4, 4, lambda x, y: ((200, 0, 0), (0, 160, 0), (0, 0, 240), (80, 80, 80))
                                            [y // 2 * 2 + x // 2])),
                          ('deflate.tif', tiff(4, 4, lambda x, y: (0, 0, 0), 8)),
                          ('ramp.cel', cel(4, 4)),
                          ('restart.jpg', jpeg(8)), ('lost.jpg', jpeg(8, (20, 21, 22))),
                          ('packed.jpg', bytes((0, 6)) + bytes(range(40)))):
        with open(os.path.join(outdir, 'maps', name), 'wb') as f:
            f.write(content)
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
