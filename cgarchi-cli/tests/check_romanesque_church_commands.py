#!/usr/bin/env python3
"""Commande `grammar` de cgarchi-cli sur la grammaire de l'eglise romane.

    python cgarchi-cli/tests/check_romanesque_church_commands.py <cgarchi-cli> [--timeout <s>]

`grammar romanesque-church/v2 --glb` rend `ok` pour les trois clochers, avec le
nombre de pieces et de faces des defauts, pour chaque detail du Beauvaisis change seul, et un GLB d'une primitive par matiere,
materiaux nommes ; `materiaux=non` rend le modele uni, d'une seule primitive ; `materiaux=textures`, les memes faces
avec des UV et un PNG par matiere qui a une image ; `faitieres=non` retire les tuiles faitieres et d'aretier ; `corniche=non`, `bandeaux=non`, `encadrements=non`, `chaines=non`,
`colonnettes=non` et `tympan=non` retirent le decor, chacun le sien ; `vantaux=non`, `vitrages=non` et `cloches=non`, leurs
pieces et leurs matieres ; `charpente=non` en plus les bois et leur matiere ; un refus de la grammaire rend sa
categorie et son sujet (code 1), sans GLB. Impression : `--stl` rend le modele en millimetres a l'echelle demandee, et
`--print-relief tuiles` y ajoute les tuiles sans changer le GLB des autres commandes ; `--3mf` rend la meme piece, une couleur par
matiere et un objet par matiere principale ; options refusees : code 2, sans fichier. Les fichiers sont ecrits dans un
repertoire temporaire supprime a la fin. Sortie : une ligne VERT/ROUGE par
controle, puis le compte. Code de sortie : 0 si tout est vert, 1 sinon.
Bibliotheque standard seule.
"""

import argparse
import ctypes
import json
import os
import re
import struct
import subprocess
import sys
import tempfile
import zipfile

GRAMMAR = "romanesque-church/v2"
# clocher -> (pieces, faces) aux defauts (romanesque_church_implementation.md, par. 2).
DEFAULTS = {"mur": (738, 26168), "tour": (887, 29374), "aucun": (606, 21594)}
# Le meme, sans les details du Beauvaisis : (pieces, faces), pour tous les comptes qui suivent, hors PLAIN et VARIANTS.
ROUND = ("chevet=rond", "fleche=pavillon", "contrefortsAngle=non", "marches=0", "tympan=nu", "corniche=modillons")
ROUNDED = {"mur": (670, 26038), "tour": (852, 30270), "aucun": (538, 21464)}
# Un detail a la fois : reglages -> (pieces, faces).
VARIANTS = {("chevet=rond",): (696, 29074), ("corniche=modillons",): (712, 22200), ("marches=0",): (736, 26128), ("contrefortsAngle=non",): (736, 26144), ("tympan=nu",): (736, 26136),
            ("pignonPortail=oui",): (739, 26388), ("clocher=tour", "fleche=batiere"): (894, 29810), ("clocher=tour", "fleche=pavillon"): (920, 30400)}
# De meme, sans tuiles faitieres, comme tous les comptes qui suivent, hors PLAIN.
NO_RIDGES = {"mur": (646, 24598), "tour": (796, 27866), "aucun": (515, 20084)}
# clocher -> (pieces, faces) sans vantaux, sans vitrages, sans cloches, sans aucun des trois.
NO_DOORS = {"mur": (610, 23958), "tour": (760, 27226), "aucun": (479, 19444)}
NO_GLAZING = {"mur": (622, 23206), "tour": (772, 26474), "aucun": (491, 18692)}
NO_BELLS = {"mur": (640, 22398), "tour": (758, 25282), "aucun": (515, 20084)}
UNFURNISHED = {"mur": (580, 20366), "tour": (698, 23250), "aucun": (455, 18052)}
NO_FITTINGS = ("vantaux=non", "vitrages=non", "cloches=non")
# De meme, sans vantaux, vitrages ni cloches :
# clocher -> (pieces, faces) sans l'un des six decors, sans la pierre des baies et des angles, sans le portail, sans aucun. Sans clocher,
# un contrefort est a chaque angle : aucune chaine.
NO_CORNICES = {"mur": (519, 18944), "tour": (635, 21772), "aucun": (392, 16574)}
NO_COURSES = {"mur": (544, 19492), "tour": (656, 22272), "aucun": (419, 17146)}
NO_SURROUNDS = {"mur": (262, 15206), "tour": (306, 16930), "aucun": (227, 14308)}
NO_QUOINS = {"mur": (552, 19806), "tour": (630, 21890), "aucun": (455, 18052)}
NO_COLUMNS = {"mur": (560, 16554), "tour": (678, 19438), "aucun": (435, 14240)}
NO_TYMPANUM = {"mur": (578, 20266), "tour": (696, 23150), "aucun": (453, 17952)}
NO_DRESSINGS = {"mur": (234, 14646), "tour": (238, 15570), "aucun": (227, 14308)}
NO_PORTAL = {"mur": (558, 16454), "tour": (676, 19338), "aucun": (433, 14140)}
UNDECORATED = {"mur": (107, 8278), "tour": (111, 9202), "aucun": (106, 8012)}
NO_DECOR = ("corniche=non", "bandeaux=non", "encadrements=non", "chaines=non", "colonnettes=non", "tympan=non")
# clocher -> (pieces, faces) sans decor ni charpente.
BARE = {"mur": (19, 7222), "tour": (23, 8146), "aucun": (18, 6956)}
# faces sans materiaux.
PLAIN = {"mur": 26060, "tour": 29272, "aucun": 21492}
MATTERS = ["bois", "dallage", "enduit", "moellon", "pierre_taillee", "tuile"]


def matters(params: tuple[str, ...]) -> list[str]:
    """Matieres d'un modele a charpente : les six de l'edifice, celles qu'ajoutent les vantaux, les vitrages et les cloches."""
    return sorted(MATTERS + (["fer"] if not all(p in params for p in NO_FITTINGS) else []) + (["verre"] if "vitrages=non" not in params else [])
                  + (["bronze"] if "cloches=non" not in params and "clocher=aucun" not in params else []))


# parametres refuses -> sujet.
REFUSALS = {("abside=6",): "abside", ("hauteurAbside=6",): "hauteurAbside", ("pignonPortail=oui", "ressauts=3", "portail=1.2"): "pignonPortail",
            ("marches=2", "hauteurAbside=2.2", "fenetresAbside=0"): "marches", ("travees=10", "fenetre=1"): "fenetre", ("portail=4",): "portail",
            ("largeur=3", "epaisseur=0.5", "hauteur=3", "pente=0.2", "ressauts=0", "fenetreFacade=non", "abside=2",
             "hauteurAbside=1.5", "fenetresAbside=0", "appui=1", "portail=1.5"): "portail"}


def rounded(params: tuple[str, ...]) -> tuple[str, ...]:
    """`params`, et les valeurs de ROUND des reglages qu'il ne nomme pas."""
    named = {p.split("=")[0] for p in params}
    return params + tuple(p for p in ROUND if p.split("=")[0] not in named)


def run(exe: str, timeout: float, glb: str, params: tuple[str, ...]) -> tuple[int, dict]:
    args = [exe, "grammar", GRAMMAR]
    for p in params:
        args += ["--param", p]
    done = subprocess.run(args + ["--glb", glb], capture_output=True, stdin=subprocess.DEVNULL, timeout=timeout)
    try:
        return done.returncode, json.loads(done.stdout.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as e:
        return done.returncode, {"_sortie_invalide": str(e)}


def textures(glb: str) -> tuple[int, int]:
    """Primitives a coordonnees de texture et materiaux a image PNG d'un GLB."""
    if not os.path.exists(glb):
        return 0, 0
    with open(glb, "rb") as f:
        data = f.read()
    j = json.loads(data[20:20 + struct.unpack("<I", data[12:16])[0]])
    uvs = sum("TEXCOORD_0" in p["attributes"] for m in j["meshes"] for p in m["primitives"])
    images = [j["images"][j["textures"][m["pbrMetallicRoughness"]["baseColorTexture"]["index"]]["source"]]
              for m in j["materials"] if "baseColorTexture" in m.get("pbrMetallicRoughness", {})]
    return uvs, sum(i.get("mimeType") == "image/png" for i in images)


def stl_size(path: str) -> tuple[int, list[float]]:
    """Triangles et dimensions d'un STL binaire."""
    with open(path, "rb") as f:
        data = f.read()
    count = struct.unpack_from("<I", data, 80)[0]
    if len(data) != 84 + 50 * count:
        return -1, []
    low, high = [1e30] * 3, [-1e30] * 3
    for i in range(count):
        corners = struct.unpack_from("<9f", data, 84 + 50 * i + 12)
        for k in range(3):
            low[k] = min(low[k], *corners[k::3])
            high[k] = max(high[k], *corners[k::3])
    return count, [high[k] - low[k] for k in range(3)]


def three_mf(path: str) -> tuple[dict[str, int], int, list[float]]:
    """Triangles de chaque objet nomme d'un 3MF, nombre de pieces posees, et coin le plus bas de la piece posee."""
    with zipfile.ZipFile(path) as z:
        if z.testzip() is not None:
            return {}, 0, []
        xml = z.read("3D/3dmodel.model").decode("utf-8")
    objects = {m[1]: m[2].count("<triangle ") for m in re.finditer(r'<object [^>]*name="([^"]*)"[^>]*>(.*?)</object>', xml, re.S) if "<mesh>" in m[2]}
    items = re.findall(r'<item [^>]*transform="1 0 0 0 1 0 0 0 1 (\S+) (\S+) (\S+)"', xml)
    vertices = re.findall(r'<vertex x="([^"]+)" y="([^"]+)" z="([^"]+)"', xml)
    return objects, len(items), [min(float(v[k]) for v in vertices) + float(items[0][k]) for k in range(3)] if items else []


def command(exe: str, timeout: float, *options: str) -> tuple[int, dict]:
    """`grammar` de l'eglise avec des options libres."""
    done = subprocess.run([exe, "grammar", GRAMMAR, *options], capture_output=True, timeout=timeout, check=False)
    return done.returncode, json.loads(done.stdout) if done.stdout.strip() else {}


def primitive_materials(glb: str) -> list[str]:
    """Nom du materiau de chaque primitive d'un GLB, tries."""
    if not os.path.exists(glb):
        return []
    with open(glb, "rb") as f:
        data = f.read()
    j = json.loads(data[20:20 + struct.unpack("<I", data[12:16])[0]])
    return sorted(j["materials"][p["material"]].get("name", "") for m in j["meshes"] for p in m["primitives"])


def interrupted_write(path: str, run):
    """Rend run() pendant qu'un verrou interdit d'ecrire dans `path` au-dela de 64 Kio, sans interdire de le supprimer. Windows."""
    kernel = ctypes.WinDLL("kernel32")
    kernel.CreateFileW.restype = ctypes.c_void_p
    # Lecture et ecriture, tout partage, creation.
    handle = ctypes.c_void_p(kernel.CreateFileW(ctypes.c_wchar_p(path), 0xC0000000, 7, None, 2, 0x80, None))
    try:
        if not kernel.LockFile(handle, 1 << 16, 0, 1 << 30, 0):
            raise OSError("verrou refuse : " + path)
        return run()
    finally:
        kernel.CloseHandle(handle)


def check_print(exe: str, args: argparse.Namespace, out: str, check) -> None:
    """Options d'impression."""
    plain, relief, stl, smooth = (os.path.join(out, name) for name in ("lisse.glb", "relief.glb", "relief.stl", "lisse.stl"))
    command(exe, args.timeout, "--glb", plain)
    code, j = command(exe, args.timeout, "--glb", relief, "--stl", stl, "--print-relief", "tuiles", "--print-scale", "100")
    report = j.get("print_relief", {})
    faces, size = stl_size(stl)
    check("%s --print-relief tuiles : %s triangles de tuiles, STL au 1/100 en mm" % (GRAMMAR, report.get("triangles")),
          code == 0 and report.get("panels") == 6 and faces == j.get("faces") == DEFAULTS["mur"][1] + report.get("triangles", 0)
          and 221.0 < size[0] < 223.0 and 114.0 < size[2] < 118.0, "code %s, %s, %s" % (code, j, size))
    for kind in ("pierres", "tout"):
        code, j = command(exe, args.timeout, "--stl", stl, "--print-relief", kind)
        both = j.get("print_relief", {})
        stones = both.get("stones", {})
        tiles = report.get("triangles", 0) if kind == "tout" else 0
        faces, size = stl_size(stl)
        check("%s --print-relief %s : %s pierres" % (GRAMMAR, kind, stones.get("stones")),
              code == 0 and both.get("kind") == kind and both.get("triangles", 0) == tiles and stones.get("panels") == 27
              and faces == DEFAULTS["mur"][1] + tiles + stones.get("triangles", 0) and 80000 < stones.get("triangles", 0) < 120000
              and 221.0 < size[0] < 223.0, "code %s, %s, %s" % (code, both, size))
    code, j = command(exe, args.timeout, "--stl", smooth, "--print-scale", "50")
    faces, size = stl_size(smooth)
    check("%s --stl sans --glb, au 1/50" % GRAMMAR, code == 0 and "print_relief" not in j and faces == DEFAULTS["mur"][1] and 443.0 < size[0] < 445.0,
          "code %s, %s, %s" % (code, j, size))
    again = os.path.join(out, "encore.glb")
    command(exe, args.timeout, "--glb", again, "--stl", smooth)
    with open(plain, "rb") as a, open(again, "rb") as b:
        check("%s : GLB inchange par --stl" % GRAMMAR, a.read() == b.read(), "octets differents")
    packed, together = os.path.join(out, "piece.3mf"), os.path.join(out, "ensemble.glb")
    code, j = command(exe, args.timeout, "--glb", together, "--stl", smooth, "--3mf", packed)
    report = j.get("3mf", {})
    objects, items, corner = three_mf(packed) if os.path.exists(packed) else ({}, 0, [])
    found = {m["label"]: m["object_triangles"] for m in report.get("matters", []) if m["pieces"]}
    check("%s --3mf : un objet par matiere principale, posee sur le plateau" % GRAMMAR,
          code == 0 and items == 1 and corner == [0.0, 0.0, 0.0] and len(objects) == 9 and objects == found
          and sum(objects.values()) == sum(m["triangles"] for m in report["matters"]) == stl_size(smooth)[0], "code %s, %s, %s" % (code, objects, report))
    with open(plain, "rb") as a, open(together, "rb") as b:
        check("%s : GLB inchange par --3mf" % GRAMMAR, a.read() == b.read(), "octets differents")
    code, j = command(exe, args.timeout, "--param", "materiaux=non", "--3mf", packed)
    check("%s materiaux=non --3mf : un seul objet" % GRAMMAR, code == 0 and [m["name"] for m in j["3mf"]["matters"]] == [""]
          and three_mf(packed)[0] == {"Sans mati\u00e8re": PLAIN["mur"]}, "code %s, %s" % (code, j))
    for options in (("--print-relief", "briques"), ("--print-relief", "pierres", "--print-scale", "250"), ("--print-relief", "tout", "--print-scale", "250"), ("--print-scale", "100"), ("--min-detail", "0.2"), ("--print-relief", "tuiles", "--print-scale", "0"),
                    ("--print-relief", "tuiles", "--print-scale", "nan"), ("--print-relief", "tuiles", "--min-detail", "-1"),
                    ("--print-relief", "tuiles", "--min-detail", "0.2mm"), ("--print-relief", "tuiles", "--print-scale", "900"),
                    ("--print-relief", "tuiles", "--print-relief", "tuiles"), ("--stl", "a.obj"), ("--3mf", "a.stl"), ("--3mf", "a.3mf", "--3mf", "b.3mf")):
        glb = os.path.join(out, "refus_impression.glb")
        code, _ = command(exe, args.timeout, "--glb", glb, *options)
        check("%s %s : refus" % (GRAMMAR, " ".join(options)), code == 2 and not os.path.exists(glb), "code %s" % code)
    glb = os.path.join(out, "3mf_impossible.glb")
    code, _ = command(exe, args.timeout, "--glb", glb, "--stl", smooth, "--3mf", os.path.join(out, "absent", "z.3mf"))
    check("%s --3mf dans un dossier absent : refus, ni GLB ni STL" % GRAMMAR, code == 1 and not os.path.exists(glb) and not os.path.exists(smooth), "code %s" % code)
    if os.name == "nt":
        glb, begun = os.path.join(out, "3mf_interrompu.glb"), os.path.join(out, "interrompu.3mf")
        code, _ = interrupted_write(begun, lambda: command(exe, args.timeout, "--glb", glb, "--stl", smooth, "--3mf", begun))
        left = [os.path.basename(f) for f in (glb, smooth, begun) if os.path.exists(f)]
        check("%s --3mf interrompu en route : refus, aucun fichier" % GRAMMAR, code == 1 and not left, "code %s, restent %s" % (code, left))
    glb = os.path.join(out, "stl_impossible.glb")
    code, _ = command(exe, args.timeout, "--glb", glb, "--stl", os.path.join(out, "absent", "z.stl"))
    check("%s --stl dans un dossier absent : refus, aucun GLB" % GRAMMAR, code == 1 and not os.path.exists(glb), "code %s" % code)


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
    parser = argparse.ArgumentParser(description="Controle de la commande grammar de cgarchi-cli sur l'eglise romane.")
    parser.add_argument("exe", help="chemin de cgarchi-cli (ou cgarchi-cli.exe)")
    parser.add_argument("--timeout", type=float, default=120.0, help="delai maximal d'un appel, en secondes (defaut : 120)")
    args = parser.parse_args()
    exe = os.path.abspath(args.exe)
    if not os.path.isfile(exe):
        parser.error("executable introuvable : " + exe)

    results = []

    def check(name: str, ok: bool, detail: object) -> None:
        results.append(bool(ok))
        print("%s %s : %s" % ("VERT " if ok else "ROUGE", name, detail))

    with tempfile.TemporaryDirectory(prefix="cgarchi_cli_eglise_") as out:
        # Portail haut, sans fenetre : a 0,6 m des bois.
        cases = [((), DEFAULTS["mur"]), (rounded(("portail=3", "fenetreFacade=non", *NO_DECOR, *NO_FITTINGS, "faitieres=non")), (107, 8112)), *VARIANTS.items()]
        cases += [(("clocher=" + b,), n) for b, n in DEFAULTS.items()] + [(rounded(("clocher=" + b,)), n) for b, n in ROUNDED.items()]
        for extra, counts in [((), NO_RIDGES), (("vantaux=non",), NO_DOORS), (("vitrages=non",), NO_GLAZING), (("cloches=non",), NO_BELLS)]:
            cases += [(rounded(("clocher=" + b, *extra, "faitieres=non")), n) for b, n in counts.items()]
        for extra, counts in [((), UNFURNISHED), (("corniche=non",), NO_CORNICES), (("bandeaux=non",), NO_COURSES),
                              (("encadrements=non",), NO_SURROUNDS), (("chaines=non",), NO_QUOINS),
                              (("colonnettes=non",), NO_COLUMNS), (("tympan=non",), NO_TYMPANUM),
                              (("encadrements=non", "chaines=non"), NO_DRESSINGS), (("colonnettes=non", "tympan=non"), NO_PORTAL), (NO_DECOR, UNDECORATED)]:
            cases += [(rounded(("clocher=" + b, *extra, *NO_FITTINGS, "faitieres=non")), n) for b, n in counts.items()]
        for i, (params, (pieces, faces)) in enumerate(cases):
            glb = os.path.join(out, "ok%d.glb" % i)
            code, j = run(exe, args.timeout, glb, params)
            check("%s %s : %d pieces, %d faces" % (GRAMMAR, " ".join(params), pieces, faces),
                  code == 0 and j.get("ok") is True and j.get("grammar") == GRAMMAR and j.get("pieces") == pieces
                  and j.get("faces") == faces and primitive_materials(glb) == matters(params) and textures(glb) == (0, 0),
                  "code %s, %s, %s" % (code, j, primitive_materials(glb)))
        for belfry, (_, faces) in DEFAULTS.items():
            glb = os.path.join(out, "textures_%s.glb" % belfry)
            code, j = run(exe, args.timeout, glb, ("clocher=" + belfry, "materiaux=textures"))
            names = matters(("clocher=" + belfry,))
            check("%s clocher=%s materiaux=textures : %d faces, %d UV, 6 PNG" % (GRAMMAR, belfry, faces, len(names)),
                  code == 0 and j.get("faces") == faces and primitive_materials(glb) == names and textures(glb) == (len(names), 6),
                  "code %s, %s, %s" % (code, j, textures(glb)))
        for belfry, (pieces, faces) in BARE.items():
            glb = os.path.join(out, "nue_%s.glb" % belfry)
            code, j = run(exe, args.timeout, glb, rounded(("clocher=" + belfry, "charpente=non", *NO_DECOR, *NO_FITTINGS, "faitieres=non")))
            check("%s clocher=%s charpente=non, sans decor, faitieres, vantaux, vitrages ni cloches : %d pieces, %d faces, sans bois" % (GRAMMAR, belfry, pieces, faces),
                  code == 0 and j.get("pieces") == pieces and j.get("faces") == faces
                  and primitive_materials(glb) == [m for m in MATTERS if m != "bois"],
                  "code %s, %s, %s" % (code, j, primitive_materials(glb)))
        for belfry, faces in PLAIN.items():
            glb = os.path.join(out, "uni_%s.glb" % belfry)
            code, j = run(exe, args.timeout, glb, ("clocher=" + belfry, "materiaux=non"))
            names = primitive_materials(glb)
            check("%s clocher=%s materiaux=non : %d faces, une primitive" % (GRAMMAR, belfry, faces),
                  code == 0 and j.get("faces") == faces and len(names) == 1 and names[0] not in matters(()),
                  "code %s, %s, %s" % (code, j, names))
        for i, (params, subject) in enumerate(REFUSALS.items()):
            glb = os.path.join(out, "refus%d.glb" % i)
            code, j = run(exe, args.timeout, glb, params)
            check("%s %s : contrainte (%s)" % (GRAMMAR, " ".join(params), subject),
                  code == 1 and j.get("ok") is False and j.get("category") == "contrainte" and j.get("subject") == subject
                  and not os.path.exists(glb), "code %s, %s" % (code, j))
        check_print(exe, args, out, check)
    print(sum(results), "verts sur", len(results))
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
