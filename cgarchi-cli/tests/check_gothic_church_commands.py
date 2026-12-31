#!/usr/bin/env python3
"""Commande `grammar` de cgarchi-cli sur la grammaire de l'eglise gothique.

    python cgarchi-cli/tests/check_gothic_church_commands.py <cgarchi-cli> [--timeout <s>]

`grammar gothic-church/v2` ecrit en un appel un GLB, un STL et un 3MF, avec le nombre de
pieces attendu, une primitive par matiere et l'encombrement connu, aux defauts et pour la nef
elancee ; `materiaux=non` rend le modele uni ; un refus de la grammaire rend sa categorie et
son sujet (code 1), comme un relief demande a l'export (code 1), et `--view element` est refusee
(code 2), sans fichier. Le nombre de faces n'est pas compare a une valeur ecrite ici. Les
fichiers sont ecrits dans un repertoire temporaire supprime a la fin. Sortie : une ligne
VERT/ROUGE par controle, puis le compte. Code de sortie : 0 si tout est vert, 1 sinon.
Bibliotheque standard seule.
"""

import argparse
import json
import os
import struct
import subprocess
import sys
import tempfile
import zipfile

GRAMMAR = "gothic-church/v2"
MATTERS = ["ardoise", "dallage", "moellon", "pierre_taillee"]
LABELS = ["Ardoise", "Dallage", "Moellon", "Pierre taillée"]
SLENDER = ("elancement=2.5", "travee=0.583", "basCote=0.583", "chapiteau=0.25", "triforium=0.42", "teteArc=0.31", "teteRampant=0.51")
# parametres -> pieces : par travee 2 rouleaux ; par ligne, travees + 1, de chaque cote une culee, un
# arc-boutant et une pile haute ; 27 hors files (sol, 2 murs de nef, 4 murs de bas-cote, facade, 3 pans,
# 8 pieces d'angle, 5 corniches, 3 toits).
PIECES = {(): 27 + 14 + 48, SLENDER: 27 + 14 + 48, ("travees=3",): 27 + 6 + 24, ("travees=9", "segments=64"): 27 + 18 + 60}
# Encombrement, en metres : du bord ouest des toits a celui du sol de l'abside, en travers du sol, du
# dessous du sol au faite de la toiture.
BOUNDS = {(): ([-1.4, -15.0, -0.4], [53.064, 15.0, 36.81])}
# parametres refuses -> sujet.
REFUSALS = {("triforium=0.45",): "triforium", ("largeur=10.179", "brisure=0.98"): "chapiteau", ("appui=0.62",): "appui",
            ("teteRampant=0.65",): "teteRampant", ("culee=0.7",): "contrefort"}


def run(exe: str, timeout: float, params: tuple[str, ...], files: dict[str, str], extra: tuple[str, ...] = ()) -> tuple[int, dict]:
    args = [exe, "grammar", GRAMMAR]
    for p in params:
        args += ["--param", p]
    for option, path in files.items():
        args += ["--" + option, path]
    done = subprocess.run(args + list(extra), capture_output=True, stdin=subprocess.DEVNULL, timeout=timeout)
    try:
        return done.returncode, json.loads(done.stdout.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as e:
        return done.returncode, {"_sortie_invalide": str(e), "stderr": done.stderr.decode("utf-8", "backslashreplace")}


def document(glb: str) -> dict:
    """JSON d'un GLB ; vide si le fichier est absent."""
    if not os.path.exists(glb):
        return {}
    with open(glb, "rb") as f:
        data = f.read()
    return json.loads(data[20:20 + struct.unpack("<I", data[12:16])[0]])


def primitives(doc: dict) -> list[dict]:
    return [p for m in doc.get("meshes", []) for p in m["primitives"]]


def primitive_materials(doc: dict) -> list[str]:
    return sorted(doc["materials"][p["material"]].get("name", "") for p in primitives(doc) if "material" in p)


def stl_extent(path: str) -> tuple[int, list[float]]:
    """Triangles et cotes d'un STL binaire, en unites du fichier."""
    with open(path, "rb") as f:
        data = f.read()
    count = struct.unpack("<I", data[80:84])[0]
    if len(data) != 84 + 50 * count:
        return -1, []
    points = [v for t in range(count) for v in struct.iter_unpack("<3f", data[84 + 50 * t + 12:84 + 50 * t + 48])]
    return count, [max(p[k] for p in points) - min(p[k] for p in points) for k in range(3)]


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
    parser = argparse.ArgumentParser(description="Controle de la commande grammar de cgarchi-cli sur l'eglise gothique.")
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

    with tempfile.TemporaryDirectory(prefix="cgarchi_cli_gothique_") as out:
        def paths(name: str) -> dict[str, str]:
            return {option: os.path.join(out, name + "." + option) for option in ("glb", "stl", "3mf")}

        def written(files: dict[str, str]) -> list[str]:
            return [option for option, path in files.items() if os.path.exists(path)]

        for i, (params, pieces) in enumerate(PIECES.items()):
            files = paths("ok%d" % i)
            code, j = run(exe, args.timeout, params, files, ("--print-scale", "200"))
            doc = document(files["glb"])
            check("%s %s : %d pieces, %d matieres" % (GRAMMAR, " ".join(params), pieces, len(MATTERS)),
                  code == 0 and j.get("ok") is True and j.get("grammar") == GRAMMAR and j.get("pieces") == pieces
                  and primitive_materials(doc) == MATTERS and written(files) == ["glb", "stl", "3mf"],
                  "code %s, %s pieces, %s faces, %s" % (code, j.get("pieces"), j.get("faces"), primitive_materials(doc)))
            if len(written(files)) != 3:
                continue
            accessors = [doc["accessors"][p["attributes"]["POSITION"]] for p in primitives(doc)]
            low, high = ([f(a[side][k] for a in accessors) / 1000 for k in range(3)] for f, side in ((min, "min"), (max, "max")))
            if params in BOUNDS:
                check("%s : encombrement" % GRAMMAR, all(abs(a - b) < 2e-3 for a, b in zip(low + high, BOUNDS[params][0] + BOUNDS[params][1])), (low, high))
            count, extent = stl_extent(files["stl"])
            check("%s %s : STL au 1/200, memes triangles" % (GRAMMAR, " ".join(params)),
                  count == j.get("faces") and all(abs(e - 5 * (b - a)) < 2e-3 for e, a, b in zip(extent, low, high)), (count, extent))
            with zipfile.ZipFile(files["3mf"]) as z:
                model = z.read("3D/3dmodel.model").decode("utf-8")
            labels = sorted(m["label"] for m in j["3mf"]["matters"])
            check("%s %s : 3MF, une couleur et un objet par matiere" % (GRAMMAR, " ".join(params)),
                  labels == LABELS and model.count("<object ") >= len(LABELS) and all(label in model for label in LABELS), labels)

        files = {"glb": os.path.join(out, "uni.glb")}
        code, j = run(exe, args.timeout, ("materiaux=non",), files)
        names = primitive_materials(document(files["glb"]))
        check("%s materiaux=non : une primitive sans matiere" % GRAMMAR,
              code == 0 and j.get("pieces") == PIECES[()] and len(primitives(document(files["glb"]))) == 1 and not set(names) & set(MATTERS),
              "code %s, %s" % (code, names))

        for i, (params, subject) in enumerate(REFUSALS.items()):
            files = paths("refus%d" % i)
            code, j = run(exe, args.timeout, params, files)
            check("%s %s : contrainte (%s)" % (GRAMMAR, " ".join(params), subject),
                  code == 1 and j.get("ok") is False and j.get("category") == "contrainte" and j.get("subject") == subject
                  and not written(files), "code %s, %s" % (code, j.get("error")))

        for relief in ("tuiles", "pierres", "tout"):
            files = paths("relief_" + relief)
            code, j = run(exe, args.timeout, (), files, ("--print-relief", relief))
            check("%s --print-relief %s : refuse" % (GRAMMAR, relief), code == 1 and j.get("ok") is False and not written(files),
                  "code %s, %s" % (code, j.get("error")))

        files = paths("element")
        code, j = run(exe, args.timeout, (), files, ("--view", "element"))
        check("%s --view element : refusee" % GRAMMAR,
              code == 2 and "n'a pas de vue par element" in j.get("stderr", "") and not written(files), "code %s, %s" % (code, j))
    print(sum(results), "verts sur", len(results))
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
