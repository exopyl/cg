#!/usr/bin/env python3
"""Commande `monument` de cgarchi-cli : vues, legende et GLB ecrit.

    python cgarchi-cli/tests/check_monument_commands.py <cgarchi-cli> [--opus <opus>] [--timeout <s>]

Critere de l'etape M4 de src/cgarchi/docs/monument_materials_feasibility.md
(par. 9). Le GLB est relu ici, octet par octet, sans la CLI : une primitive et un
materiau par classe de la legende, nomme par sa cle, a sa couleur (sRGB ->
lineaire) et avec ses faces ; memes octets de positions que sans vue, et largeur
de la krepis du Parthenon en millimetres, tiree des cotes du document.
`--view none` est compare par sha256 au GLB d'`opus --monument`, qui suit le meme
chemin sans aucun appel aux modules de materiaux ; sans --opus, ces controles ne
sont pas faits et la sortie le dit. Le releve est d'abord mis a l'epreuve sur des
GLB alteres, qu'il doit refuser. Un echec ou un delai depasse donne un ROUGE et
laisse faire les controles suivants. Fichiers dans un repertoire temporaire supprime
a la fin. Sortie : une ligne VERT/ROUGE par controle, puis le compte. Code de
sortie : 0 si tout est vert, 1 sinon, 2 sur ligne de commande invalide.
La vue matiere (etape C3) a son propre controle : images identiques a l'octet aux
PNG de src/cgarchi/data/textures, UV presents, un carreau pour 2 m.
Bibliotheque standard seule.
"""

import argparse
import array
import copy
import hashlib
import json
import math
import os
import statistics
import struct
import subprocess
import sys
import tempfile

MONUMENTS = ("hephaistos", "ares", "parthenon")

# Largeur hors tout du Parthenon, a l'euthynteria : largeur du stylobate et trois
# girons de chaque cote, en pieds de 304,8 mm (src/cgarchi/data/temple_parthenon.json, krepis).
PARTHENON_WIDTH_MM = (101.341 + 2 * (2.325 + 2.325 + 0.335)) * 304.8

# Classes du Parthenon par vue de provenance, dans l'ordre de la legende.
PROVENANCE = {
    "source": ["source:F", "source:O", "source:Or", "source:P", "source:W", "source:Or+P", "source:P+W",
               "source:sans-source"],
    "source-detail": ["source:F", "source:Or", "source:P", "source:F+Or", "source:Or+P", "source:Or+sans-source",
                      "source:P+sans-source", "source:M+Or+P", "source:O+P+sans-source", "source:Or+P+W",
                      "source:Or+P+sans-source", "source:O+Or+P+sans-source", "source:Or+P+W+sans-source",
                      "source:Or+P+Z+sans-source"],
    "statut": ["statut:mesure", "statut:lu", "statut:deduit", "statut:restitution", "statut:convention"],
    "statut-detail": ["statut:lu+deduit", "statut:lu+convention", "statut:restitution+convention",
                      "statut:mesure+lu+deduit", "statut:lu+deduit+convention", "statut:mesure+lu+deduit+convention",
                      "statut:mesure+lu+deduit+restitution+convention"],
}


# Groupes de la vue element, dans l'ordre de la legende, et ceux que construit chaque monument.
ELEMENTS = ["element:krepis", "element:colonne", "element:murs-antes", "element:entablement", "element:triglyphe",
            "element:regula-mutule", "element:architraves-interieures", "element:frise-cella",
            "element:thranos-couronnements", "element:plafonds", "element:fronton", "element:couverture"]
EXTERIOR = ["element:krepis", "element:colonne", "element:entablement", "element:triglyphe", "element:regula-mutule",
            "element:fronton"]
ELEMENT_CLASSES = {
    ("parthenon", False): ELEMENTS,
    ("parthenon", True): EXTERIOR + ["element:couverture"],
    ("hephaistos", False): ELEMENTS[:-1],
    ("hephaistos", True): EXTERIOR,
    ("ares", False): ELEMENTS[:1],
    ("ares", True): ELEMENTS[:1],
}


# Vue matiere : classes dans l'ordre de la legende, teintes moyennes des images (registre MT-22),
# fichiers des images, cote d'un carreau.
MATTERS = ["matiere:marbre-pentelique", "matiere:marbre-paros", "matiere:pierre-piree"]
TINTS = [(234, 231, 223), (241, 240, 236), (208, 193, 160)]
TEXTURES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "src", "cgarchi", "data", "textures")
TILE_MM = 2000.0


class Glb:
    """GLB 2.0 : bloc JSON et bloc binaire."""

    def __init__(self, path: str):
        with open(path, "rb") as f:
            data = f.read()
        magic, version, length = struct.unpack_from("<4sII", data, 0)
        size, kind = struct.unpack_from("<I4s", data, 12)
        if magic != b"glTF" or version != 2 or kind != b"JSON" or length != len(data):
            raise ValueError("GLB invalide : " + path)
        self.doc = json.loads(data[20:20 + size].decode("utf-8"))
        bin_size, bin_kind = struct.unpack_from("<I4s", data, 20 + size)
        if bin_kind != b"BIN\0":
            raise ValueError("GLB sans bloc binaire : " + path)
        self.bin = data[28 + size:28 + size + bin_size]

    def primitives(self) -> list:
        return [p for m in self.doc["meshes"] for p in m["primitives"]]

    def positions(self) -> bytes:
        """Octets de l'accesseur POSITION, commun a toutes les primitives."""
        used = {p["attributes"]["POSITION"] for p in self.primitives()}
        if len(used) != 1:
            raise ValueError("%d accesseurs POSITION" % len(used))
        a = self.doc["accessors"][used.pop()]
        view = self.doc["bufferViews"][a["bufferView"]]
        if a["componentType"] != 5126 or a["type"] != "VEC3" or view.get("byteStride", 12) != 12:
            raise ValueError("POSITION : trois float contigus attendus")
        start = view.get("byteOffset", 0) + a.get("byteOffset", 0)
        return self.bin[start:start + 12 * a["count"]]

    def values(self, accessor: int, kind: str, code: str) -> array.array:
        """Valeurs contigues d'un accesseur, de type `kind` et de code `array` donne."""
        a = self.doc["accessors"][accessor]
        view = self.doc["bufferViews"][a["bufferView"]]
        n = {"SCALAR": 1, "VEC2": 2, "VEC3": 3}[kind]
        out = array.array(code)
        if a["type"] != kind or view.get("byteStride", n * out.itemsize) != n * out.itemsize:
            raise ValueError("accesseur %d : %s contigus attendus" % (accessor, kind))
        start = view.get("byteOffset", 0) + a.get("byteOffset", 0)
        out.frombytes(self.bin[start:start + n * out.itemsize * a["count"]])
        if sys.byteorder == "big":
            out.byteswap()
        return out

    def image(self, index: int) -> bytes:
        view = self.doc["bufferViews"][self.doc["images"][index]["bufferView"]]
        start = view.get("byteOffset", 0)
        return self.bin[start:start + view["byteLength"]]

    def width(self) -> float:
        """Etendue en X des positions, sans l'echelle du noeud."""
        values = array.array("f")
        values.frombytes(self.positions())
        if sys.byteorder == "big":
            values.byteswap()
        x = values[0::3]
        return max(x) - min(x)


def linear(hex_color: str) -> list[float]:
    """Couleur "#rrggbb" sRGB en facteurs lineaires."""
    out = []
    for i in (1, 3, 5):
        v = int(hex_color[i:i + 2], 16) / 255
        out.append(v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4)
    return out


def position_gaps(glb: Glb, reference: Glb) -> list[str]:
    """Ecarts des positions a celles de `reference`, a l'octet ; vide si elles sont les memes."""
    a, b = glb.positions(), reference.positions()
    if len(a) != len(b):
        return ["%d sommets pour %d" % (len(a) // 12, len(b) // 12)]
    return [] if a == b else ["positions differentes de celles de none"]


def width_gaps(glb: Glb, expected: float) -> list[str]:
    """Ecart de la largeur a `expected`, en millimetres (float : 0,01 mm) ; vide si elle s'accorde."""
    width = glb.width()
    return [] if abs(width - expected) <= 0.01 else ["largeur %.3f mm pour %.3f" % (width, expected)]


def mismatches(doc: dict, legend: list, faces: int) -> list[str]:
    """Ecarts entre le GLB et la legende ; vide si tout s'accorde."""
    out = []
    primitives = [p for m in doc["meshes"] for p in m["primitives"]]
    materials = doc.get("materials", [])
    expected = {entry["class"]: entry for entry in legend}
    names = [m.get("name") for m in materials]
    if len(primitives) != len(legend):
        out.append("%d primitives pour %d classes" % (len(primitives), len(legend)))
    if sorted(map(str, names)) != sorted(expected):
        out.append("materiaux %s" % names)
    drawn = 0
    used = set()
    for p in primitives:
        count = doc["accessors"][p["indices"]]["count"] // 3
        drawn += count
        index = p.get("material")
        name = names[index] if index is not None and index < len(names) else None
        if name in used:
            out.append("materiau %s sur deux primitives" % name)
        used.add(name)
        entry = expected.get(name)
        if entry is None:
            out.append("primitive au materiau %s" % name)
            continue
        if count != entry["faces"]:
            out.append("%s : %d faces pour %d" % (name, count, entry["faces"]))
        color = materials[index]["pbrMetallicRoughness"].get("baseColorFactor", [1.0] * 4)  # blanc par defaut dans la norme
        # Une classe a image : facteur blanc, la couleur de la legende est la moyenne de l'image.
        target = [1.0] * 3 if "image" in entry else linear(entry["color"])
        if any(abs(a - b) > 1e-4 for a, b in zip(color[:3], target)) or color[3] != 1.0:
            out.append("%s : couleur %s pour %s" % (name, color, entry["color"]))
    if drawn != faces:
        out.append("%d faces dessinees pour %d" % (drawn, faces))
    return out


def texture_gaps(glb: Glb, legend: list) -> list[str]:
    """Ecarts des textures aux fichiers sources, a la norme et a 2 m par carreau ; vide si tout s'accorde."""
    out = []
    doc = glb.doc
    if len(doc.get("images", [])) != len(legend) or len(doc.get("samplers", [])) != 1:
        return ["%d images, %d echantillonneurs" % (len(doc.get("images", [])), len(doc.get("samplers", [])))]
    if any(doc["samplers"][0].get(k) != v for k, v in
           (("wrapS", 10497), ("wrapT", 10497), ("magFilter", 9729), ("minFilter", 9987))):
        out.append("echantillonneur %s" % doc["samplers"][0])
    names = {entry["class"]: entry["image"] for entry in legend}
    for p in glb.primitives():
        material = doc["materials"][p["material"]]
        name = material["name"]
        pbr = material["pbrMetallicRoughness"]
        if "TEXCOORD_0" not in p["attributes"] or "baseColorTexture" not in pbr:
            out.append(name + " sans UV ou sans texture")
            continue
        if pbr.get("metallicFactor") != 0:
            out.append("%s : metal %s" % (name, pbr.get("metallicFactor")))
        source = doc["textures"][pbr["baseColorTexture"]["index"]]["source"]
        image = doc["images"][source]
        view = doc["bufferViews"][image["bufferView"]]
        if image.get("mimeType") != "image/png" or "uri" in image or "target" in view or view.get("byteOffset", 0) % 4:
            out.append("%s : image %s, vue %s" % (name, image, view))
        with open(os.path.join(TEXTURES, names[name] + ".png"), "rb") as f:
            if hashlib.sha256(f.read()).digest() != hashlib.sha256(glb.image(source)).digest():
                out.append("%s : octets differents de %s.png" % (name, names[name]))
        out += density_gaps(glb, p, name)
    return out


def density_gaps(glb: Glb, primitive: dict, name: str) -> list[str]:
    """Cote d'un carreau, racine du rapport des aires : au plus 20 000 triangles repartis.

    1 % sur chaque triangle des pierres sans colonne ; sur le pentelique, ou la projection
    cylindrique etire les colonnes, 10 % sur la mediane.
    """
    at = glb.values(primitive["attributes"]["POSITION"], "VEC3", "f")
    uv = glb.values(primitive["attributes"]["TEXCOORD_0"], "VEC2", "f")
    wide = glb.doc["accessors"][primitive["indices"]]["componentType"] == 5125
    index = glb.values(primitive["indices"], "SCALAR", "I" if wide else "H")
    sizes = []
    count = len(index) // 3
    for t in range(0, count, max(1, count // 20000)):
        i, j, k = index[3 * t:3 * t + 3]
        a = [at[3 * j + c] - at[3 * i + c] for c in range(3)]
        b = [at[3 * k + c] - at[3 * i + c] for c in range(3)]
        area = math.hypot(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
        p, q = [uv[2 * j + c] - uv[2 * i + c] for c in range(2)], [uv[2 * k + c] - uv[2 * i + c] for c in range(2)]
        # Sous 1 cm2, l'arrondi des float l'emporte.
        if area > 200.0:
            sizes.append(math.sqrt(area / max(abs(p[0] * q[1] - p[1] * q[0]), 1e-30)))
    if not sizes:
        return [name + " : aucun triangle mesurable"]
    if name == MATTERS[0]:
        found = statistics.median(sizes)
        return [] if abs(found / TILE_MM - 1) <= 0.10 else ["%s : carreau median de %.0f mm" % (name, found)]
    worst = max(sizes, key=lambda s: abs(s / TILE_MM - 1))
    return [] if abs(worst / TILE_MM - 1) <= 0.01 else ["%s : carreau de %.0f mm" % (name, worst)]


def textured_alterations(glb: Glb) -> dict[str, Glb]:
    """GLB textures fautifs, un defaut chacun."""
    out = {}

    def altered(name: str) -> Glb:
        out[name] = copy.copy(glb)
        out[name].doc = copy.deepcopy(glb.doc)
        return out[name]

    d = altered("un octet d'image change")
    view = d.doc["bufferViews"][d.doc["images"][1]["bufferView"]]
    at = view["byteOffset"] + view["byteLength"] // 2
    d.bin = glb.bin[:at] + bytes([glb.bin[at] ^ 1]) + glb.bin[at + 1:]
    d = altered("images echangees")
    t = d.doc["textures"]
    t[0]["source"], t[1]["source"] = t[1]["source"], t[0]["source"]
    altered("image etiree au bord").doc["samplers"][0]["wrapS"] = 33071
    del altered("UV absents").doc["meshes"][0]["primitives"][0]["attributes"]["TEXCOORD_0"]
    d = altered("carreau de 1 m")
    a = d.doc["accessors"][d.primitives()[0]["attributes"]["TEXCOORD_0"]]
    start = d.doc["bufferViews"][a["bufferView"]].get("byteOffset", 0)
    values = glb.values(d.primitives()[0]["attributes"]["TEXCOORD_0"], "VEC2", "f")
    d.bin = glb.bin[:start] + array.array("f", (2 * v for v in values)).tobytes() + glb.bin[start + 8 * a["count"]:]
    return out


def alterations(doc: dict) -> dict[str, dict]:
    """GLB fautifs, un defaut chacun."""
    out = {}
    d = copy.deepcopy(doc)
    d["materials"][0]["name"] = "material_0"
    out["materiau renomme"] = d
    d = copy.deepcopy(doc)
    d["meshes"][0]["primitives"].pop()
    out["primitive perdue"] = d
    d = copy.deepcopy(doc)
    p = d["meshes"][0]["primitives"]
    p[0]["material"], p[1]["material"] = p[1]["material"], p[0]["material"]
    out["materiaux echanges"] = d
    d = copy.deepcopy(doc)
    d["materials"][0]["pbrMetallicRoughness"]["baseColorFactor"][:3] = [0.2140, 0.2140, 0.2140]
    out["couleur grise"] = d
    d = copy.deepcopy(doc)
    d["materials"].append({"name": "source:X", "pbrMetallicRoughness": {"baseColorFactor": [1, 1, 1, 1]}})
    out["materiau de trop"] = d
    return out


def moved(glb: Glb) -> Glb:
    """Le meme GLB, un sommet deplace de 1 mm en X."""
    out = copy.copy(glb)
    start = glb.bin.index(glb.positions())
    x = struct.unpack_from("<f", glb.bin, start)[0]
    out.bin = glb.bin[:start] + struct.pack("<f", x + 1.0) + glb.bin[start + 4:]
    return out


def scaled(glb: Glb, factor: float) -> Glb:
    """Le meme GLB, positions multipliees par `factor`."""
    out = copy.copy(glb)
    old = glb.positions()
    values = array.array("f")
    values.frombytes(old)
    out.bin = glb.bin.replace(old, array.array("f", (v * factor for v in values)).tobytes(), 1)
    return out


def sha256(path: str) -> str | None:
    """Empreinte du fichier ; None s'il n'existe pas."""
    if not os.path.isfile(path):
        return None
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


class Checks:
    def __init__(self, exe: str, opus: str | None, out_dir: str, timeout: float):
        self.exe = exe
        self.opus = opus
        self.out_dir = out_dir
        self.timeout = timeout
        self.results: list[bool] = []

    def launch(self, exe: str, *args: str) -> subprocess.CompletedProcess | None:
        """Appel borne par le delai ; None s'il est depasse."""
        try:
            return subprocess.run([exe, *args], capture_output=True, stdin=subprocess.DEVNULL, timeout=self.timeout,
                                  cwd=self.out_dir)
        except subprocess.TimeoutExpired:
            return None

    def run(self, *args: str) -> tuple[int | None, dict | None, str]:
        """Code de sortie, JSON et sortie d'erreur de la CLI ; code None si le delai est depasse."""
        p = self.launch(self.exe, *args)
        if p is None:
            return None, None, "delai depasse"
        try:
            text = p.stdout.decode("utf-8")
            j = json.loads(text) if text.strip() else None
        except (UnicodeDecodeError, json.JSONDecodeError) as e:
            j = {"_sortie_invalide": str(e)}
        return p.returncode, j, p.stderr.decode("utf-8", "replace")

    def path(self, name: str) -> str:
        return os.path.join(self.out_dir, name)

    def check(self, name: str, ok: object, detail: str) -> None:
        ok = bool(ok)
        self.results.append(ok)
        print(("VERT " if ok else "ROUGE") + " " + name + " : " + detail)

    def guard(self, group, *args) -> None:
        """Lance un groupe de controles : un releve impossible est un ROUGE, pas la fin des controles."""
        try:
            group(self, *args)
        except Exception as e:
            self.check(" ".join([group.__name__, *map(str, args[:3])]), False, "interrompu : %s: %s" % (type(e).__name__, e))


def check_none(c: Checks) -> None:
    """Sans vue : une primitive au gris de l'export, legende vide ; memes octets qu'opus."""
    for name in MONUMENTS:
        for exterior in ([], ["--exterieur"]):
            glb = c.path("none_%s%s.glb" % (name, "_ext" if exterior else ""))
            code, j, _ = c.run("monument", name, "--glb", glb, "--view", "none", *exterior)
            ok = code == 0 and j and j.get("ok") is True and os.path.isfile(glb)
            read = Glb(glb) if ok else None
            label = "monument %s %s--view none" % (name, "--exterieur " if exterior else "")
            c.check(label + " : une primitive, un materiau gris, legende vide",
                    read and len(read.primitives()) == 1 and j["legend"] == [] and j["view"] == "none" and j["unit"] == "mm"
                    and len(read.doc["materials"]) == 1
                    and len(set(read.doc["materials"][0]["pbrMetallicRoughness"]["baseColorFactor"][:3])) == 1,
                    "code %s, faces %s" % (code, j and j.get("faces")))
            if c.opus is None:
                continue
            reference = c.path("opus_%s%s.glb" % (name, "_ext" if exterior else ""))
            p = c.launch(c.opus, "--monument", name, *exterior, "--out", reference)
            digest = sha256(glb)
            c.check(label + " : octets d'opus", p and p.returncode == 0 and digest and digest == sha256(reference),
                    "sha256 %s" % (digest and digest[:16]))
    if c.opus is None:
        print("NON FAIT : 6 comparaisons de --view none a opus (--opus absent)")


def check_defaults(c: Checks) -> None:
    """Sans --view : la vue none ; --out vaut --glb."""
    code, j, _ = c.run("monument", "ares", "--out", c.path("defaut.glb"))
    digest = sha256(c.path("defaut.glb"))
    c.check("monument ares --out, sans --view : les octets de --view none",
            code == 0 and j and j["view"] == "none" and digest and digest == sha256(c.path("none_ares.glb")),
            "code %s" % code)


def check_size(c: Checks) -> None:
    """Le fichier est en millimetres : largeur de la krepis du Parthenon."""
    glb = Glb(c.path("none_parthenon.glb"))
    found = width_gaps(glb, PARTHENON_WIDTH_MM)
    c.check("largeur de la krepis du Parthenon : %.2f mm" % PARTHENON_WIDTH_MM, not found, "; ".join(found) or "ok")
    found = width_gaps(scaled(glb, 0.001), PARTHENON_WIDTH_MM)
    c.check("controle negatif, positions en metres", found, "; ".join(found) or "aucun ecart releve")


def check_alterations(c: Checks) -> None:
    """Le releve refuse des GLB fautifs, tires d'un GLB conforme."""
    path = c.path("altere.glb")
    _, j, _ = c.run("monument", "parthenon", "--glb", path, "--view", "source")
    glb = Glb(path)
    found = mismatches(glb.doc, j["legend"], j["faces"])
    c.check("controles negatifs faits sur un GLB conforme", not found, "; ".join(found) or "ok")
    if found:
        return
    for defect, altered in alterations(glb.doc).items():
        found = mismatches(altered, j["legend"], j["faces"])
        c.check("controle negatif, " + defect, found, "; ".join(found) or "aucun ecart releve")
    found = position_gaps(moved(glb), glb)
    c.check("controle negatif, un sommet deplace de 1 mm", found, "; ".join(found) or "aucun ecart releve")


def check_view(c: Checks, name: str, exterior: list, view: str, classes: list | None) -> None:
    """Le GLB suit la legende et garde les positions de none ; `classes` : legende attendue, None si non fixee."""
    label = "monument %s %s--view %s : GLB conforme a la legende" % (name, "--exterieur " if exterior else "", view)
    path = c.path("vue_%s_%s%s.glb" % (view, name, "_ext" if exterior else ""))
    code, j, _ = c.run("monument", name, "--glb", path, "--view", view, *exterior)
    if code != 0 or not j or not j.get("ok"):
        c.check(label, False, "code %s, %s" % (code, j))
        return
    glb = Glb(path)
    os.remove(path)
    keys = [entry["class"] for entry in j["legend"]]
    found = mismatches(glb.doc, j["legend"], j["faces"])
    found += position_gaps(glb, Glb(c.path("none_%s%s.glb" % (name, "_ext" if exterior else ""))))
    if sum(e["pieces"] for e in j["legend"]) != j["pieces"]:
        found.append("%d pieces" % j["pieces"])
    if not keys or (classes is not None and keys != classes):
        found.append("classes %s" % keys)
    # Seules les classes a plusieurs sources de la vue par porteuse partagent une couleur.
    apart = [e["color"] for e in j["legend"] if view != "source" or "+" not in e["class"]]
    if len(set(apart)) != len(apart):
        found.append("couleur partagee : %s" % apart)
    c.check(label, not found, "%d classes%s" % (len(keys), "".join("; " + f for f in found)))


def check_provenance(c: Checks) -> None:
    for view, classes in PROVENANCE.items():
        c.guard(check_view, "parthenon", [], view, classes)
        c.guard(check_view, "parthenon", ["--exterieur"], view, None)
    for view in PROVENANCE:
        c.guard(check_view, "hephaistos", ["--exterieur"], view, None)


def check_elements(c: Checks) -> None:
    """La vue element vaut pour les trois monuments, l'Hephaisteion complet compris."""
    for (name, exterior), classes in ELEMENT_CLASSES.items():
        c.guard(check_view, name, ["--exterieur"] if exterior else [], "element", classes)


def check_matter(c: Checks, exterior: list) -> None:
    """Vue matiere du Parthenon : trois pierres, leurs images et leurs UV ; memes points et meme taille que none."""
    label = "monument parthenon %s--view matiere" % ("--exterieur " if exterior else "")
    path = c.path("matiere.glb")
    code, j, _ = c.run("monument", "parthenon", "--glb", path, "--view", "matiere", *exterior)
    if code != 0 or not j or not j.get("ok"):
        c.check(label, False, "code %s, %s" % (code, j))
        return
    glb = Glb(path)
    os.remove(path)
    legend = j["legend"]
    found = mismatches(glb.doc, legend, j["faces"]) + width_gaps(glb, PARTHENON_WIDTH_MM)
    if [e["class"] for e in legend] != MATTERS or sum(e["pieces"] for e in legend) != j["pieces"]:
        found.append("legende %s" % legend)
    if [e.get("image") for e in legend] != [m.split(":")[1] for m in MATTERS]:
        found.append("images %s" % [e.get("image") for e in legend])
    for entry, tint in zip(legend, TINTS):
        if any(abs(int(entry["color"][i:i + 2], 16) - v) > 2 for i, v in zip((1, 3, 5), tint)):
            found.append("%s : couleur %s pour %s" % (entry["class"], entry["color"], tint))
    if legend[-1]["pieces"] != 1:
        found.append("%d pieces en pierre du Piree, une euthynteria attendue" % legend[-1]["pieces"])
    # Les coutures d'UV dedoublent des sommets sans en deplacer.
    points = [{p[i:i + 12] for i in range(0, len(p), 12)}
              for p in (glb.positions(), Glb(c.path("none_parthenon%s.glb" % ("_ext" if exterior else ""))).positions())]
    if points[0] != points[1]:
        found.append("points differents de ceux de none")
    c.check(label + " : GLB conforme a la legende", not found, "; ".join(found) or "3 classes")
    found = texture_gaps(glb, legend)
    c.check(label + " : images a l'octet, UV, 2 m par carreau", not found, "; ".join(found) or "3 images")
    if exterior or found:
        return
    for defect, altered in textured_alterations(glb).items():
        found = texture_gaps(altered, legend)
        c.check("controle negatif, " + defect, found, "; ".join(found) or "aucun ecart releve")


def check_matters(c: Checks) -> None:
    c.guard(check_matter, [])
    c.guard(check_matter, ["--exterieur"])
    for name in ("ares", "hephaistos"):
        for exterior in ([], ["--exterieur"]):
            glb = c.path("refus.glb")
            code, j, _ = c.run("monument", name, "--glb", glb, "--view", "matiere", *exterior)
            c.check("monument %s %s--view matiere : refus, aucun fichier" % (name, "--exterieur " if exterior else ""),
                    code == 1 and j and j.get("ok") is False
                    and j.get("error") == "Matiere : aucune matiere sourcee pour 'temple-%s'" % name
                    and not os.path.exists(glb),
                    "code %s, %s" % (code, j and j.get("error")))


def check_refusals(c: Checks) -> None:
    """L'Hephaisteion complet n'a pas de table de provenance : refus nomme, aucun fichier."""
    kept = c.path("present.glb")
    with open(kept, "wb") as f:
        f.write(b"present")
    code, _, _ = c.run("monument", "hephaistos", "--glb", kept, "--view", "source")
    with open(kept, "rb") as f:
        c.check("refus : un fichier deja present est intact", code == 1 and f.read() == b"present", "code %s" % code)
    for view in PROVENANCE:
        glb = c.path("refus.glb")
        code, j, _ = c.run("monument", "hephaistos", "--glb", glb, "--view", view)
        c.check("monument hephaistos --view %s : refus, aucun fichier" % view,
                code == 1 and j and j.get("ok") is False
                and j.get("error") == "Provenance : variante 'cella' du document sans table des cles d'appui"
                and not os.path.exists(glb),
                "code %s, %s" % (code, j and j.get("error")))


def check_files(c: Checks) -> None:
    """Chemin non ASCII ecrit ; ecriture impossible : code 1."""
    glb = c.path("arès_Ω.glb")
    code, j, _ = c.run("monument", "ares", "--glb", glb)
    digest = sha256(glb)
    c.check("chemin non ASCII", code == 0 and j and j.get("out") == glb and digest and digest == sha256(c.path("none_ares.glb")),
            "code %s, %s" % (code, j and j.get("out")))
    glb = os.path.join(c.path("absent"), "ares.glb")
    code, j, _ = c.run("monument", "ares", "--glb", glb)
    c.check("repertoire absent : ecriture impossible, code 1",
            code == 1 and j and j.get("ok") is False and j.get("error") == "ecriture impossible : " + glb,
            "code %s, %s" % (code, j and j.get("error")))


def check_usage(c: Checks) -> None:
    """Lignes de commande invalides : code 2, motif sur la sortie d'erreur, aucun fichier."""
    glb = c.path("invalide.glb")
    for args, reason in ((["--glb", glb], "monument attendu"),
                         (["temple", "--glb", glb], "monument inconnu : temple"),
                         (["ares"], "option requise : --glb"),
                         (["ares", "--glb", c.path("invalide.obj")], "chemin .glb attendu"),
                         (["ares", "--glb", glb, "--out", glb], "un seul des deux"),
                         (["ares", "--glb", glb, "--glb", glb], "--glb donne deux fois"),
                         (["ares", "--out", glb, "--out", glb], "--out donne deux fois"),
                         (["ares", "--view", "none", "--glb", glb, "--view", "source"], "--view donne deux fois"),
                         (["ares", "--exterieur", "--glb", glb, "--exterieur"], "--exterieur donne deux fois"),
                         (["ares", "--glb", glb, "--view"], "valeur manquante pour --view"),
                         (["ares", "--glb", glb, "--view", "couleur"], "vue inconnue : couleur (none|element|source|"),
                         (["ares", "--glb", glb, "--param", "a=1"], "option inconnue : --param")):
        code, j, err = c.run("monument", *args)
        c.check("monument %s : code 2" % " ".join(os.path.basename(a) for a in args),
                code == 2 and j is None and reason in err and "usage:" in err and not os.path.exists(glb),
                "code %s, %s" % (code, err.splitlines()[0] if err else ""))


def run_checks(c: Checks) -> None:
    for group in (check_none, check_defaults, check_size, check_alterations, check_provenance, check_elements, check_matters,
                  check_refusals, check_files, check_usage):
        c.guard(group)


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
    sys.stderr.reconfigure(encoding="utf-8", errors="backslashreplace")

    parser = argparse.ArgumentParser(description="Controle de la commande monument de cgarchi-cli.")
    parser.add_argument("exe", help="chemin de cgarchi-cli (ou cgarchi-cli.exe)")
    parser.add_argument("--opus", help="chemin d'opus, reference de --view none")
    parser.add_argument("--timeout", type=float, default=120.0, help="delai maximal d'un appel, en secondes (defaut : 120)")
    args = parser.parse_args()
    if not args.timeout > 0:
        parser.error("--timeout doit etre positif")
    for exe in filter(None, (args.exe, args.opus)):
        if not os.path.isfile(exe):
            parser.error("executable introuvable : " + exe)

    with tempfile.TemporaryDirectory(prefix="cgarchi_cli_monument_") as out_dir:
        checks = Checks(os.path.abspath(args.exe), os.path.abspath(args.opus) if args.opus else None, out_dir, args.timeout)
        run_checks(checks)
    passed = sum(checks.results)
    print(passed, "verts sur", len(checks.results))
    return 0 if passed == len(checks.results) else 1


if __name__ == "__main__":
    sys.exit(main())
