#!/usr/bin/env python3
"""Commande `grammar` de cgarchi-cli sur la grammaire de la petite eglise gothique.

    python cgarchi-cli/tests/check_gothic_small_church_commands.py <cgarchi-cli> [--timeout <s>]

`grammar gothic-small-church/v2 --glb` rend `ok`, avec le nombre de pieces attendu,
et un GLB d'une primitive par matiere, materiaux nommes, d'encombrement connu aux
defauts ; `materiaux=non` rend le modele uni, d'une seule primitive, et
`materiaux=textures` des UV et un PNG par matiere ; un refus de la
grammaire rend sa categorie et son sujet (code 1), et `--view element` est refusee
(code 2), sans GLB. La piece imprimee, STL et 3MF, prend le relief des tuiles,
annonce ce qu'elle retire et refuse le relief des pierres. Le nombre de faces n'est pas compare a une valeur ecrite ici.
Les fichiers sont ecrits dans un repertoire temporaire supprime a la fin. Sortie :
une ligne VERT/ROUGE par controle, puis le compte. Code de sortie : 0 si tout est
vert, 1 sinon. Bibliotheque standard seule.
"""

import argparse
import json
import os
import struct
import subprocess
import sys
import tempfile

GRAMMAR = "gothic-small-church/v2"
MATTERS = ["bois", "dallage", "enduit", "fer", "moellon", "pierre_taillee", "tuile"]
# parametres -> pieces, matieres. Triforium : quatre arcs et deux colonnettes par travee double et par cote, six arcs et quatre colonnettes au choeur ; fermes : une a
# chaque pile et au milieu de chaque travee.
ALL, TRIFORIUM, LEAVES, FRAMING = 799, 72, 16, 63
PIECES = {
    (): (ALL, MATTERS),
    ("triforium=non",): (ALL - TRIFORIUM, MATTERS),
    ("vantaux=fermes",): (ALL, MATTERS),
    ("vantaux=non",): (ALL - LEAVES, [m for m in MATTERS if m != "fer"]),
    ("vitrages=oui",): (939, MATTERS + ["verre"]),
    ("charpente=non",): (ALL - FRAMING, MATTERS),
    ("charpente=non", "vantaux=non"): (ALL - FRAMING - LEAVES, [m for m in MATTERS if m not in ("bois", "fer")]),
    ("travees=2",): (563, MATTERS),
}
# Encombrement aux defauts, en metres : dalle au-dela des contreforts ; pignon de la facade.
BOUNDS = ([-3.22, -8.65, -0.4], [30.3844, 8.65, 14.9837])
# parametres refuses -> sujet.
REFUSALS = {("hauteur=10",): "hauteur", ("solTriforium=6.5",): "solTriforium", ("travee=4.7",): "solTriforium", ("basCote=2.6",): "travee", ("choeur=8.5",): "choeur"}


def run(exe: str, timeout: float, glb: str, params: tuple[str, ...], extra: tuple[str, ...] = ()) -> tuple[int, dict]:
    args = [exe, "grammar", GRAMMAR]
    for p in params:
        args += ["--param", p]
    done = subprocess.run(args + ["--glb", glb, *extra], capture_output=True, stdin=subprocess.DEVNULL, timeout=timeout)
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
    return sorted(doc["materials"][p["material"]].get("name", "") for p in primitives(doc))


def bounds(doc: dict) -> tuple[list[float], list[float]]:
    """Encombrement des positions, en metres."""
    accessors = [doc["accessors"][p["attributes"]["POSITION"]] for p in primitives(doc)]
    return ([min(a["min"][k] for a in accessors) / 1000 for k in range(3)],
            [max(a["max"][k] for a in accessors) / 1000 for k in range(3)])


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
    parser = argparse.ArgumentParser(description="Controle de la commande grammar de cgarchi-cli sur la petite eglise gothique.")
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

    with tempfile.TemporaryDirectory(prefix="cgarchi_cli_small_") as out:
        faces = 0
        cases = [(params, pieces, matters) for params, (pieces, matters) in PIECES.items()]
        for i, (params, pieces, matters) in enumerate(cases):
            glb = os.path.join(out, "ok%d.glb" % i)
            code, j = run(exe, args.timeout, glb, params)
            doc = document(glb)
            check("%s %s : %d pieces, %d matieres" % (GRAMMAR, " ".join(params), pieces, len(matters)),
                  code == 0 and j.get("ok") is True and j.get("grammar") == GRAMMAR and j.get("pieces") == pieces
                  and j.get("faces", 0) > 0 and primitive_materials(doc) == matters,
                  "code %s, %s pieces, %s faces, %s" % (code, j.get("pieces"), j.get("faces"), primitive_materials(doc)))
            if not params:
                faces = j.get("faces", 0)
                low, high = bounds(doc) if doc else ([], [])
                check("%s : encombrement" % GRAMMAR,
                      len(low) == 3 and all(abs(a - b) < 1e-3 for a, b in zip(low + high, BOUNDS[0] + BOUNDS[1])), (low, high))

        glb = os.path.join(out, "uni.glb")
        code, j = run(exe, args.timeout, glb, ("materiaux=non",))
        names = primitive_materials(document(glb))
        check("%s materiaux=non : une primitive, memes faces" % GRAMMAR,
              code == 0 and j.get("pieces") == ALL and j.get("faces") == faces and len(names) == 1 and names[0] not in MATTERS,
              "code %s, %s faces contre %s, %s" % (code, j.get("faces"), faces, names))

        glb = os.path.join(out, "textures.glb")
        code, j = run(exe, args.timeout, glb, ("materiaux=textures",))
        d = document(glb)
        uvs = sum("TEXCOORD_0" in p["attributes"] for m in d.get("meshes", []) for p in m["primitives"])
        pngs = sum(i.get("mimeType") == "image/png" for i in d.get("images", []))
        check("%s materiaux=textures : memes faces, 7 UV, 6 PNG" % GRAMMAR,
              code == 0 and j.get("faces") == faces and primitive_materials(d) == MATTERS and (uvs, pngs) == (7, 6),
              "code %s, %s faces, %d UV, %d PNG" % (code, j.get("faces"), uvs, pngs))

        stl, packed = os.path.join(out, "piece.stl"), os.path.join(out, "piece.3mf")
        code, j = run(exe, args.timeout, os.path.join(out, "piece.glb"), ("vitrages=oui",), ("--stl", stl, "--3mf", packed, "--print-relief", "tuiles"))
        check("%s : STL et 3MF, tuiles en relief" % GRAMMAR,
              code == 0 and os.path.exists(stl) and os.path.exists(packed) and os.path.getsize(stl) > 50 * 2 * faces
              and all(n in json.dumps(j) for n in ("vitrages omis", "charpente omise")), "code %s, %s" % (code, j))
        stl = os.path.join(out, "pierres.stl")
        code, j = run(exe, args.timeout, os.path.join(out, "pierres.glb"), (), ("--stl", stl, "--print-relief", "pierres"))
        check("%s : relief des pierres refuse" % GRAMMAR, code != 0 and "murs gothiques" in json.dumps(j) and not os.path.exists(stl), "code %s, %s" % (code, j))

        for i, (params, subject) in enumerate(REFUSALS.items()):
            glb = os.path.join(out, "refus%d.glb" % i)
            code, j = run(exe, args.timeout, glb, params)
            check("%s %s : contrainte (%s)" % (GRAMMAR, " ".join(params), subject),
                  code == 1 and j.get("ok") is False and j.get("category") == "contrainte" and j.get("subject") == subject
                  and not os.path.exists(glb), "code %s, %s" % (code, j))

        glb = os.path.join(out, "element.glb")
        code, j = run(exe, args.timeout, glb, (), ("--view", "element"))
        check("%s --view element : refusee" % GRAMMAR,
              code == 2 and "n'a pas de vue par element" in j.get("stderr", "") and not os.path.exists(glb),
              "code %s, %s" % (code, j))
    print(sum(results), "verts sur", len(results))
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
