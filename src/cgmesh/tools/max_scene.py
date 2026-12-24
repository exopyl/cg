"""Lecture brute d'une scene 3ds Max R1/R2 (.max, 1997-1999). Bibliotheque standard seule.

Prototype de reference du lecteur C++ (src/cgmesh/mesh_io_max.cpp), etabli par
observation de fichiers. Module partage par max_inspect.py et max_to_glb.py.

Conteneur : Compound File Binary (OLE2). Flux utilises :
  ClassDirectory (R1), ClassDirectory2 (R2), ClassDirectory3 (suivantes) : classes ;
  Scene : un bloc racine dont chaque enfant est un objet ; l'id du bloc enfant est
          l'index de sa classe, son rang est son index d'objet.

Bloc : u16 id, u32 taille (en-tete compris, bit 31 = conteneur) ; une taille nulle
annonce un u64 (bit 63 = conteneur).

Outil d'analyse, pas un lecteur durci : un fichier corrompu leve une exception, et
une chaine de secteurs cyclique ne se termine pas.
"""
import struct

END_OF_CHAIN = 0xFFFFFFFA  # premiere valeur reservee de la FAT


class CompoundFile:
    def __init__(self, path):
        with open(path, 'rb') as f:
            d = self.data = f.read()
        if d[:8] != bytes.fromhex('d0cf11e0a1b11ae1'):
            raise ValueError('%s : pas un conteneur OLE2' % path)
        self.sector = 1 << struct.unpack_from('<H', d, 0x1E)[0]
        n_fat, first_dir = struct.unpack_from('<II', d, 0x2C)
        self.cutoff, first_mini, n_mini, difat, n_difat = struct.unpack_from('<5I', d, 0x38)
        per_sector = self.sector // 4

        fat_sectors = [x for x in struct.unpack_from('<109I', d, 0x4C) if x < END_OF_CHAIN]
        while difat < END_OF_CHAIN and n_difat:
            v = struct.unpack_from('<%dI' % per_sector, d, (difat + 1) * self.sector)
            fat_sectors += [x for x in v[:-1] if x < END_OF_CHAIN]
            difat = v[-1]
            n_difat -= 1
        self.fat = []
        for s in fat_sectors[:n_fat]:
            self.fat += struct.unpack_from('<%dI' % per_sector, d, (s + 1) * self.sector)

        self.entries = {}  # nom -> (type, premier secteur, taille)
        root = (0, 0)
        directory = self._chain(first_dir)
        for off in range(0, len(directory), 128):
            name_len = struct.unpack_from('<H', directory, off + 64)[0]
            if not name_len:
                continue
            name = directory[off:off + name_len - 2].decode('utf-16le')
            start, size = struct.unpack_from('<II', directory, off + 116)
            if directory[off + 66] == 5:
                root = (start, size)
            self.entries[name] = (directory[off + 66], start, size)

        mini = self._chain(first_mini) if n_mini else b''
        self.mini_fat = struct.unpack('<%dI' % (len(mini) // 4), mini)
        self.mini_stream = self._chain(root[0]) if root[1] else b''

    def _chain(self, s):
        out = []
        while s < END_OF_CHAIN:
            out.append(self.data[(s + 1) * self.sector:(s + 2) * self.sector])
            s = self.fat[s]
        return b''.join(out)

    def read(self, name):
        _, s, size = self.entries[name]
        if size >= self.cutoff:
            return self._chain(s)[:size]
        out = []
        while s < END_OF_CHAIN:
            out.append(self.mini_stream[s * 64:s * 64 + 64])
            s = self.mini_fat[s]
        return b''.join(out)[:size]


def chunks(b, a=0, e=None):
    """[(id, bytes ou sous-liste)]"""
    e = len(b) if e is None else e
    out = []
    while a < e:
        cid, size = struct.unpack_from('<HI', b, a)
        header, container, size = 6, size >> 31, size & 0x7FFFFFFF
        if size == 0:
            size = struct.unpack_from('<Q', b, a + 6)[0]
            header, container, size = 14, size >> 63, size & ((1 << 63) - 1)
        if size < header or a + size > e:
            raise ValueError('bloc %04x invalide, taille %d, position %d' % (cid, size, a))
        out.append((cid, chunks(b, a + header, a + size) if container else b[a + header:a + size]))
        a += size
    return out


def get(chunk_list, cid):
    for k, v in chunk_list:
        if k == cid:
            return v
    return None


def text(b):
    return b.decode('utf-16le') if b else ''


class Scene:
    def __init__(self, path):
        self.file = CompoundFile(path)
        name = next(n for n in ('ClassDirectory', 'ClassDirectory2', 'ClassDirectory3')
                    if n in self.file.entries)
        self.classes = []  # (nom, a, b, superclasse)
        for _, e in chunks(self.file.read(name)):
            _, a, b, sup = struct.unpack('<iIII', get(e, 0x2060)[:16])
            self.classes.append((text(get(e, 0x2042)), a, b, sup))
        self.objects = chunks(self.file.read('Scene'))[0][1]

    def cls(self, i):
        return self.classes[self.objects[i][0]][0]

    def body(self, i):
        return self.objects[i][1]

    def floats(self, i, cid, n):
        d = get(self.body(i), cid)
        return struct.unpack('<%df' % n, d) if d else None

    def refs(self, i):
        """{emplacement: index d'objet}, depuis la liste 0x2034 ou la liste creuse 0x2035."""
        d = get(self.body(i), 0x2034)
        if d is not None:
            return {k: x for k, x in enumerate(struct.unpack('<%di' % (len(d) // 4), d)) if x >= 0}
        d = get(self.body(i), 0x2035)
        if d is None:
            return {}
        u = struct.unpack('<%di' % (len(d) // 4), d)
        return {u[k]: u[k + 1] for k in range(1, len(u) - 1, 2) if u[k + 1] >= 0}

    def params(self, i):
        """Valeurs d'un ParamBlock : {index: float | int | (r, g, b) | None si anime ou inconnu}."""
        out = {}
        for cid, e in self.body(i):
            if cid != 0x0002:
                continue
            n = struct.unpack('<I', get(e, 0x0003))[0]
            out[n] = None
            for t, d in e:
                if t == 0x0100:
                    out[n] = struct.unpack('<f', d)[0]
                elif t == 0x0101:
                    out[n] = struct.unpack('<i', d)[0]
                elif t == 0x0102:
                    out[n] = struct.unpack('<3f', d)
        return out

    def node_name(self, i):
        return text(get(self.body(i), 0x0962))

    def parent(self, i):
        return struct.unpack('<I', get(self.body(i), 0x0960)[:4])[0]

    def material_name(self, i):
        return text(get(get(self.body(i), 0x4000) or [], 0x4001))

    def bitmap_path(self, i):
        return text(get(get(self.body(i), 0x5010) or [], 0x1230))
