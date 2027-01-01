#!/usr/bin/env python3
"""Commande `grammar` de cgarchi-cli sur la grammaire de l'eglise romane de Provence.

    python cgarchi-cli/tests/check_romanesque_provence_commands.py <cgarchi-cli> [--timeout <s>]

`grammar romanesque-provence/v2 --glb` rend `ok`, avec le nombre de pieces attendu,
et un GLB d'une primitive par matiere, materiaux nommes, d'encombrement connu aux
defauts ; `materiaux=non` rend le modele uni, d'une seule primitive, et
`materiaux=textures` des UV et un PNG par matiere ; un refus de la
grammaire rend sa categorie et son sujet (code 1), et `--view element` est refusee
(code 2), sans GLB. Le nombre de faces n'est pas compare a une valeur ecrite ici.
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

GRAMMAR = "romanesque-provence/v2"
MATTERS = ["bois", "dallage", "enduit", "fer", "pierre_taillee", "tuile"]
# parametres -> pieces, matieres. Facade de Saint-Gabriel : couche avant, corniche, quatre demi-anneaux, deux colonnes de quatre
# pieces, entablement et fronton de deux, deux marches. Vantaux : quatre planches, trois languettes, trois traverses et quatre
# pentures chacun, et huit pieces de gonds. Vitrages : un panneau et trois barlotieres par fenetre, celle de l'abside comprise, et l'oculus.
# Un doubleau a un seul ressaut : un rouleau, deux blocs et huit moulures de moins.
FRONT, LEAVES, GLAZING, STEPS, ONE_ORDER = 20, 36, 4 * 4 + 1, 5, 11
ALL = 229
BARE = [m for m in MATTERS if m not in ("bois", "fer")]
SAINTES_MARIES = ("largeur=8.8", "travees=6", "travee=6.3", "imposte=8.8", "clef=13.9", "faite=15.2", "niche=0.55", "murFond=1.4",
                  "contrefort=1.1", "largeurContrefort=1.6", "abside=6.4", "facade=nue")
MONTMAJOUR = ("largeur=11.5", "imposte=9.7", "clef=16.3", "faite=17.5", "pente=0.51", "niche=1.05", "murFond=1.5", "contrefort=1.25",
              "abside=9.2", "hauteurAbside=4.9", "facade=nue")
CANNES = ("largeur=5.9", "travees=4", "niche=0", "murFond=1", "contrefort=0", "pilastre=0.12", "abside=4.4", "imposte=8.55", "clef=12.1", "faite=12.98", "facade=nue")
PIECES = {
    (): (ALL, MATTERS),
    ("facade=nue",): (ALL - FRONT, MATTERS),
    ("vantaux=fermes",): (ALL, MATTERS),
    ("vantaux=non",): (ALL - LEAVES, BARE),
    ("vitrages=oui",): (ALL + GLAZING, MATTERS + ["verre"]),
    ("marches=0",): (ALL - STEPS, MATTERS),
    ("niche=0",): (ALL + 16, MATTERS),
    ("pilastre=0.3",): (ALL - 2 * ONE_ORDER, MATTERS),
    ("facade=nue", "vantaux=non", "marches=0"): (ALL - FRONT - LEAVES - STEPS, BARE),
    SAINTES_MARIES: (407, MATTERS),
    MONTMAJOUR: (250, MATTERS),
    CANNES: (209, MATTERS),
}
# Encombrement aux defauts, en metres : marches du parvis, dalle au-dela des contreforts et de l'abside ; crete.
BOUNDS = ([-10.89, -6.7, -0.48], [13.8, 6.7, 13.2])
# parametres refuses -> sujet.
REFUSALS = {("faite=12.3",): "faite", ("clef=11.4",): "clef", ("abside=6",): "abside", ("hauteurAbside=3.3",): "marches", ("largeurNiche=4.8",): "largeurNiche",
            ("niche=0.2",): "niche", ("largeur=4", "niche=0", "murFond=0.9", "abside=2.2", "fenetre=0.3"): "facade"}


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
    parser = argparse.ArgumentParser(description="Controle de la commande grammar de cgarchi-cli sur l'eglise romane de Provence.")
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

    with tempfile.TemporaryDirectory(prefix="cgarchi_cli_provence_") as out:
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
        check("%s materiaux=textures : memes faces, 6 UV, 5 PNG" % GRAMMAR,
              code == 0 and j.get("faces") == faces and primitive_materials(d) == MATTERS and (uvs, pngs) == (6, 5),
              "code %s, %s faces, %d UV, %d PNG" % (code, j.get("faces"), uvs, pngs))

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
