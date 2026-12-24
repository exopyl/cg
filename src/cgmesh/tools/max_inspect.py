"""Inspection d'un fichier 3ds Max R1/R2 (.max). Bibliotheque standard seule.

Usage :
  python -I src/cgmesh/tools/max_inspect.py classes   FICHIER.max
  python -I src/cgmesh/tools/max_inspect.py stats     FICHIER.max
  python -I src/cgmesh/tools/max_inspect.py materials FICHIER.max
  python -I src/cgmesh/tools/max_inspect.py config    FICHIER.max
  python -I src/cgmesh/tools/max_inspect.py dump      FICHIER.max --class NOM [--count N]

classes   : flux du conteneur, table des classes et nombre d'objets de chacune.
stats     : integrite des maillages (tailles, index hors bornes, UV), objets animes.
materials : arbre des materiaux affectes aux noeuds.
config    : blocs du flux Config.
dump      : blocs bruts des N premiers objets d'une classe.
"""
import argparse
import collections
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from max_scene import Scene, chunks, get  # noqa: E402


def dump(chunk_list, indent=0, depth=6, limit=60):
    for k, (cid, v) in enumerate(chunk_list):
        pad = ' ' * indent
        if k >= limit:
            print('%s... +%d' % (pad, len(chunk_list) - limit))
            break
        if isinstance(v, list):
            print('%s%04x {' % (pad, cid))
            if depth:
                dump(v, indent + 2, depth - 1, limit)
        else:
            ascii_ = ''.join(chr(c) if 32 <= c < 127 else '.' for c in v[:48])
            print('%s%04x [%d] %s %s' % (pad, cid, len(v), v[:32].hex(), ascii_))


def cmd_classes(s, _):
    for name, (_, _, size) in s.file.entries.items():
        print('flux %-20s %d octets' % (name, size))
    count = collections.Counter(cid for cid, _ in s.objects)
    for k, (name, a, b, sup) in enumerate(s.classes):
        print('%02x %-26s (%08x, %08x) super %-8x x%d' % (k, name, a, b, sup, count[k]))


def cmd_stats(s, _):
    n = collections.Counter()
    for i in range(len(s.objects)):
        body = s.body(i)
        if isinstance(body, list) and any(cid in (0x2522, 0x2524) for cid, _ in body):
            print('anime : #%d %s' % (i, s.cls(i)))
        if s.cls(i) != 'MeshObject':
            continue
        m = get(body, 0x08FE)
        v, f, tv, tf = (get(m, c) for c in (0x0914, 0x0912, 0x0916, 0x0918))
        nv, nf = struct.unpack_from('<I', v)[0], struct.unpack_from('<I', f)[0]
        if len(v) != 4 + 12 * nv or len(f) != 4 + 20 * nf:
            raise ValueError('maillage #%d : taille incoherente' % i)
        n['maillages'] += 1
        n['sommets'] += nv
        n['triangles'] += nf
        n['index hors bornes'] += sum(x >= nv for q in struct.iter_unpack('<5I', f[4:]) for x in q[:3])
        if tv and tf and len(tf) == 12 * nf:
            nt = struct.unpack_from('<I', tv)[0]
            n['UV'] += nt
            n['index UV hors bornes'] += sum(x[0] >= nt for x in struct.iter_unpack('<I', tf))
        else:
            n['maillages sans UV'] += 1
    for k, v in n.items():
        print('%-22s %d' % (k, v))


def cmd_materials(s, _):
    def show(i, depth, tag, ancestors):
        c = s.cls(i)
        line = '%s%s#%d %s "%s"' % (' ' * depth, tag, i, c, s.material_name(i))
        if c == 'Bitmap':
            line += ' ' + s.bitmap_path(i)
        elif c == 'ParamBlock':
            line += ' %s' % s.params(i)
        elif c == 'Bezier Float':
            line += ' %.3f' % s.floats(i, 0x2501, 1)
        elif c in ('Placement', 'Standard'):
            cid = 0x9002 if c == 'Placement' else 0x5000
            line += ' drapeaux=%x' % struct.unpack('<I', get(s.body(i), cid))[0]
        print(line)
        if i not in ancestors:
            for k, r in s.refs(i).items():
                show(r, depth + 3, '[%d] ' % k, ancestors | {i})

    use = collections.Counter(s.refs(i).get(3) for i in range(len(s.objects)) if s.cls(i) == 'Node')
    for m in sorted(k for k in use if k is not None):
        print('--- %d noeud(s)' % use[m])
        show(m, 0, '', frozenset())


def cmd_config(s, _):
    dump(chunks(s.file.read('Config')))


def cmd_dump(s, args):
    left = args.count
    for i in range(len(s.objects)):
        if left and s.cls(i) == args.cls:
            left -= 1
            print('#%d %s "%s"' % (i, s.cls(i), s.node_name(i)))
            dump(s.body(i), 2)


def main():
    commands = dict(classes=cmd_classes, stats=cmd_stats, materials=cmd_materials,
                    config=cmd_config, dump=cmd_dump)
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('command', choices=commands)
    p.add_argument('file')
    p.add_argument('--class', dest='cls', default='MeshObject')
    p.add_argument('--count', type=int, default=1)
    args = p.parse_args()
    commands[args.command](Scene(args.file), args)


if __name__ == '__main__':
    main()
