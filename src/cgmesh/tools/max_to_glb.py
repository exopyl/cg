"""Conversion d'un fichier 3ds Max R1/R2 (.max) en GLB (numpy, Pillow).

Usage :
  python -I src/cgmesh/tools/max_to_glb.py FICHIER.max DOSSIER_TEXTURES SORTIE.glb

Prototype de reference du lecteur C++ (src/cgmesh/mesh_io_max.cpp). Repere glTF
(Y vers le haut), centre au sol, unites du fichier d'origine.

Lu : maillages, transformations, UV, groupes de lissage, Multi/Sub-Object, couleur
diffuse (Bitmap, Composite, Mask) et opacite. Non converti : relief, cameras,
lumieres, animation. Les pertes rencontrees sont affichees en fin de conversion.

Conventions, non attestees par une specification : rugosite approchee depuis la
brillance, angle et centrage du placement des textures, inversion d'image. Les couches d'un Composite ou
d'un Mask sont superposees sans tenir compte de leurs placements respectifs.
"""
import collections
import io
import json
import os
import struct
import sys

import numpy as np
from PIL import Image, ImageOps

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from max_scene import Scene, get  # noqa: E402

ARRAY, ELEMENT = 34962, 34963
FLOAT, UINT = 5126, 5125
IDENTITY_PLACEMENT = (0, 0, 1, 1, 0)
Z_UP_TO_Y_UP = np.array([[1, 0, 0], [0, 0, 1], [0, -1, 0]], float)


# ---------- Transformations ----------

def rotation(q):
    """Quaternion Max -> matrice colonne. Max tourne en sens inverse de l'usage : conjugue."""
    x, y, z, w = np.array(q) / np.linalg.norm(q)
    x, y, z = -x, -y, -z
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def transform(position, quat, scale):
    axis = rotation(scale[3:])
    m = np.eye(4)
    m[:3, :3] = rotation(quat) @ axis @ np.diag(scale[:3]) @ axis.T
    m[:3, 3] = position
    return m


def world(s, i):
    if s.cls(i) != 'Node':
        return np.eye(4)
    tm = s.refs(i)[0]
    if s.cls(tm) != 'Position/Rotation/Scale':
        return np.eye(4)
    r = s.refs(tm)
    local = transform(s.floats(r[0], 0x2503, 3), s.floats(r[1], 0x2504, 4), s.floats(r[2], 0x2505, 7))
    return world(s, s.parent(i)) @ local


def object_offset(s, i):
    return transform(s.floats(i, 0x096A, 3) or (0, 0, 0),
                     s.floats(i, 0x096B, 4) or (0, 0, 0, 1),
                     s.floats(i, 0x096C, 7) or (1, 1, 1, 0, 0, 0, 1))


def corner_normals(p, f, groups):
    """Normale par coin : somme des faces du sommet partageant un groupe de lissage."""
    fn = np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]])
    cg, cn = np.repeat(groups, 3), np.repeat(fn, 3, 0)
    key = f.ravel().astype(np.uint64) << np.uint64(32) | cg.astype(np.uint64)
    uniq, inv = np.unique(key, return_inverse=True)
    acc = np.zeros((len(uniq), 3))
    np.add.at(acc, inv, cn)
    vert = (uniq >> np.uint64(32)).astype(np.int64)
    grp = (uniq & np.uint64(0xFFFFFFFF)).astype(np.int64)
    start = np.flatnonzero(np.r_[True, vert[1:] != vert[:-1]])
    out = acc.copy()
    for a, b in zip(start, np.r_[start[1:], len(vert)]):
        if b - a > 1:
            for x in range(a, b):
                if grp[x]:
                    out[x] = acc[a:b][(grp[a:b] & grp[x]) != 0].sum(0)
    n = out[inv]
    flat = (cg == 0) | (np.linalg.norm(n, axis=1) < 1e-6 * np.linalg.norm(cn, axis=1))
    n[flat] = cn[flat]
    length = np.linalg.norm(n, axis=1)
    length[length == 0] = 1
    return n / length[:, None]


# ---------- GLB ----------

class Glb:
    def __init__(self):
        self.bin = bytearray()
        self.json = dict(asset=dict(version='2.0', generator='max_to_glb'), scene=0,
                         scenes=[dict(nodes=[0])], nodes=[], meshes=[], materials=[], textures=[], images=[],
                         samplers=[dict(wrapS=10497, wrapT=10497, magFilter=9729, minFilter=9987)],
                         accessors=[], bufferViews=[])
        self.texture_of = {}

    def view(self, data, target=None):
        self.bin.extend(b'\0' * (-len(self.bin) % 4))
        v = dict(buffer=0, byteOffset=len(self.bin), byteLength=len(data))
        if target:
            v['target'] = target
        self.json['bufferViews'].append(v)
        self.bin.extend(data)
        return len(self.json['bufferViews']) - 1

    def accessor(self, a, component, kind, target, bounds=False):
        d = dict(bufferView=self.view(a.tobytes(), target), componentType=component, count=len(a), type=kind)
        if bounds:
            d.update(min=a.min(0).tolist(), max=a.max(0).tolist())
        self.json['accessors'].append(d)
        return len(self.json['accessors']) - 1

    def texture(self, image, name):
        alpha = image.mode == 'RGBA'
        buf = io.BytesIO()
        image.save(buf, 'PNG' if alpha else 'JPEG', **({} if alpha else dict(quality=95)))
        data = buf.getvalue()
        if data not in self.texture_of:
            self.json['images'].append(dict(name=name, mimeType='image/png' if alpha else 'image/jpeg',
                                            bufferView=self.view(data)))
            self.json['textures'].append(dict(sampler=0, source=len(self.json['images']) - 1))
            self.texture_of[data] = len(self.json['textures']) - 1
        return self.texture_of[data]

    def write(self, path):
        self.bin.extend(b'\0' * (-len(self.bin) % 4))
        self.json['buffers'] = [dict(byteLength=len(self.bin))]
        j = json.dumps({k: v for k, v in self.json.items() if v != []}, separators=(',', ':')).encode()
        j += b' ' * (-len(j) % 4)
        with open(path, 'wb') as f:
            f.write(struct.pack('<III', 0x46546C67, 2, 28 + len(j) + len(self.bin)))
            f.write(struct.pack('<II', len(j), 0x4E4F534A) + j)
            f.write(struct.pack('<II', len(self.bin), 0x004E4942) + self.bin)


# ---------- Materiaux ----------

class Materials:
    def __init__(self, scene, texture_dir, glb, losses):
        self.s, self.glb, self.losses = scene, glb, losses
        self.files = {f.lower(): os.path.join(texture_dir, f) for f in os.listdir(texture_dir)}
        self.done = {}

    def bitmap(self, i, mode='RGB'):
        name = self.s.bitmap_path(i).replace('/', '\\').split('\\')[-1].lower()
        if name not in self.files:
            self.losses['texture absente : ' + name] += 1
            return None
        image = Image.open(self.files[name]).convert(mode)
        return ImageOps.invert(image) if self.inverted(i) else image

    def inverted(self, i):
        """Bloc 0x0002 de l'objet Output : drapeaux, bit de valeur 2 = image inversee."""
        for r in self.s.refs(i).values():
            if self.s.cls(r) == 'Output':
                flags = get(self.s.body(r), 0x0002)
                return bool(flags and struct.unpack('<I', flags)[0] & 2)
        return False

    def placement(self, i):
        """(decalage U, decalage V, echelle U, echelle V, angle)"""
        p = self.s.params(self.s.refs(self.s.refs(i)[0])[0])
        return p[0], p[1], p[2], p[3], p[6] if len(p) >= 13 else p[4]  # R2 : angles U, V, W

    def flatten(self, i):
        """-> image, masque, placement"""
        c, r = self.s.cls(i), self.s.refs(i)
        if c == 'Bitmap':
            return self.bitmap(i), None, self.placement(i)
        if c == 'Mask':
            image, _, place = self.flatten(r[0])
            if self.placement(r[1]) != place:
                self.losses['Mask : placements differents'] += 1
            return image, self.bitmap(r[1], 'L'), place
        if c == 'Composite':
            base = base_place = None
            for k in sorted(r):
                image, mask, place = self.flatten(r[k])
                if image is None:
                    continue
                if base is None:
                    base, base_place = image, place
                    continue
                if place != base_place:
                    self.losses['Composite : placements differents'] += 1
                size = max(base.size, image.size)
                mask = mask.resize(size) if mask else Image.new('L', size, 255)
                base = Image.composite(image.resize(size), base.resize(size), mask)
            return base, None, base_place
        self.losses['carte non geree : ' + c] += 1
        return None, None, None

    def convert(self, i):
        """-> index de materiau glTF, placement a cuire dans les UV"""
        if i in self.done:
            return self.done[i]
        pbr = dict(metallicFactor=0, roughnessFactor=.9)
        out, place = dict(name='defaut', pbrMetallicRoughness=pbr), None
        if i is None:
            pbr['baseColorFactor'] = [.6, .6, .6, 1]
        elif self.s.cls(i) != 'Standard':
            self.losses['materiau non gere : ' + self.s.cls(i)] += 1
            pbr['baseColorFactor'] = [.6, .6, .6, 1]
        else:
            place = self.standard(i, out)
        self.glb.json['materials'].append(out)
        self.done[i] = len(self.glb.json['materials']) - 1, place
        return self.done[i]

    def standard(self, i, out):
        s, r = self.s, self.s.refs(i)
        p, maps = s.params(r[0]), s.refs(r[1]) if 1 in r else {}
        color, pbr = p[1], out['pbrMetallicRoughness']
        flat = tuple(int(round(c * 255)) for c in color)
        out['name'] = s.material_name(i)
        pbr['roughnessFactor'] = round(max(.3, 1 - p[3] * p[4] * 3), 3)
        image = place = None
        # Canal c : quantite a l'emplacement 2c, carte a l'emplacement 2c + 1.
        if 3 in maps:
            amount = s.floats(maps[2], 0x2501, 1)[0]
            image, _, place = self.flatten(maps[3])
            if image and amount < .999:
                image = Image.blend(Image.new('RGB', image.size, flat), image, amount)
        if 13 in maps:
            image, place = self.opacity(maps[13], image, place, flat, out)
        if 17 in maps:
            self.losses['relief non converti'] += 1
        if image:
            pbr['baseColorTexture'] = dict(index=self.glb.texture(image, out['name']))
        else:
            pbr['baseColorFactor'] = [c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4
                                      for c in color] + [1]
        if struct.unpack('<I', get(s.body(i), 0x5000))[0] & 0x10:
            out['doubleSided'] = True
        return place

    def opacity(self, m, image, place, flat, out):
        alpha = self.bitmap(m, 'L')
        if alpha is None:
            return image, place
        alpha_place = self.placement(m)
        if image is None:
            image, place = Image.new('RGB', alpha.size, flat), alpha_place
        if (alpha_place != place and alpha_place == IDENTITY_PLACEMENT and place[:2] == (0, 0)
                and place[4] == 0 and max(place[2:4]) <= 1):
            # Couleur agrandie autour du centre : recadrage valable pour des UV dans [0, 1].
            w, h = image.size
            a, b = place[2] / 2, place[3] / 2
            image = image.crop((round(w * (.5 - a)), round(h * (.5 - b)), round(w * (.5 + a)), round(h * (.5 + b))))
            place = alpha_place
        if alpha_place != place:
            self.losses['opacite : placement different (%s)' % out['name']] += 1
            return image, place
        size = max(alpha.size, image.size)
        image = image.resize(size).convert('RGBA')
        image.putalpha(alpha.resize(size))
        out['alphaMode'], out['alphaCutoff'] = 'MASK', .5
        return image, place


def place_uv(uv, place):
    x = (uv[:, 0] - .5 - place[0]) * place[2]
    y = (uv[:, 1] - .5 - place[1]) * place[3]
    c, s = np.cos(place[4]), np.sin(place[4])
    return np.c_[x * c - y * s + .5, x * s + y * c + .5]


# ---------- Scene -> GLB ----------

def read_mesh(s, i, losses):
    m = get(s.body(s.refs(i)[1]), 0x08FE)
    p = np.frombuffer(get(m, 0x0914), '<f4', offset=4).reshape(-1, 3).astype(float)
    q = np.frombuffer(get(m, 0x0912), '<u4', offset=4).reshape(-1, 5)
    f, groups, ids = q[:, :3].astype(np.int64), q[:, 3], q[:, 4] >> 16
    tv, tf, uv = get(m, 0x0916), get(m, 0x0918), None
    if tv and tf and len(tf) == 12 * len(f):
        pool = np.frombuffer(tv, '<f4', offset=4).reshape(-1, 3)[:, :2].astype(float)
        uv = pool[np.frombuffer(tf, '<u4').reshape(-1, 3).astype(np.int64)]
    else:
        losses['maillage sans UV : ' + s.node_name(i)] += 1
    w = world(s, i) @ object_offset(s, i)
    p = (p @ w[:3, :3].T + w[:3, 3]) @ Z_UP_TO_Y_UP.T
    if np.linalg.det(w[:3, :3]) < 0:
        f, uv = f[:, ::-1], uv[:, ::-1] if uv is not None else None
    return p, f.copy(), groups, ids, uv.reshape(-1, 2) if uv is not None else None


def convert(src, texture_dir, dst):
    s, glb, losses = Scene(src), Glb(), collections.Counter()
    materials = Materials(s, texture_dir, glb, losses)
    nodes = [i for i in range(len(s.objects)) if s.cls(i) == 'Node' and 1 in s.refs(i)]
    for i in nodes:
        if s.cls(s.refs(i)[1]) != 'MeshObject':
            losses['objet ignore : ' + s.cls(s.refs(i)[1])] += 1
    nodes = [i for i in nodes if s.cls(s.refs(i)[1]) == 'MeshObject']
    if not nodes:
        raise SystemExit('aucun maillage dans ' + src)
    meshes = [read_mesh(s, i, losses) for i in nodes]
    lo = np.min([m[0].min(0) for m in meshes], 0)
    hi = np.max([m[0].max(0) for m in meshes], 0)
    center = np.array([(lo[0] + hi[0]) / 2, lo[1], (lo[2] + hi[2]) / 2])

    root = dict(name=os.path.splitext(os.path.basename(dst))[0], children=[])
    glb.json['nodes'].append(root)
    triangles = 0
    for i, (p, f, groups, ids, uv) in zip(nodes, meshes):
        p = p - center
        n = corner_normals(p, f, groups)
        triangles += len(f)
        material = s.refs(i).get(3)
        parts = [(material, np.ones(len(f), bool))]
        if material is not None and s.cls(material) == 'Multi/Sub-Object':
            sub = s.refs(material)
            slot = ids % (max(sub) + 1)
            parts = [(sub.get(k), slot == k) for k in np.unique(slot)]
        primitives = []
        for m, selected in parts:
            index, place = materials.convert(m)
            corners = np.repeat(selected, 3)
            t = uv[corners] if uv is not None else np.zeros((corners.sum(), 2))
            if place:
                t = place_uv(t, place)
            rec = np.c_[p[f.ravel()][corners], n[corners], t[:, 0], 1 - t[:, 1]].astype('<f4')
            v, idx = np.unique(rec, axis=0, return_inverse=True)
            attributes = dict(POSITION=glb.accessor(v[:, :3], FLOAT, 'VEC3', ARRAY, True),
                              NORMAL=glb.accessor(v[:, 3:6], FLOAT, 'VEC3', ARRAY))
            if uv is not None:
                attributes['TEXCOORD_0'] = glb.accessor(v[:, 6:8], FLOAT, 'VEC2', ARRAY)
            primitives.append(dict(attributes=attributes, material=index, indices=glb.accessor(
                idx.astype('<u4').ravel(), UINT, 'SCALAR', ELEMENT)))
        glb.json['meshes'].append(dict(name=s.node_name(i), primitives=primitives))
        glb.json['nodes'].append(dict(name=s.node_name(i), mesh=len(glb.json['meshes']) - 1))
        root['children'].append(len(glb.json['nodes']) - 1)
    glb.write(dst)
    print('%s : %d maillages, %d triangles, %d materiaux, %d images, taille %s' % (
        dst, len(nodes), triangles, len(glb.json['materials']), len(glb.json['images']), (hi - lo).round(1).tolist()))
    for k, v in losses.items():
        print('  %s (x%d)' % (k, v))


if __name__ == '__main__':
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    convert(*sys.argv[1:])
