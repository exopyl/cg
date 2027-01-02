#!/usr/bin/env python3
"""Commande `grammar` de cgarchi-cli sur la grammaire de la basilique romane.

    python cgarchi-cli/tests/check_romanesque_basilica_commands.py <cgarchi-cli> [--timeout <s>]

`grammar romanesque-basilica/v2 --glb` rend `ok`, avec le nombre de pieces attendu,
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

GRAMMAR = "romanesque-basilica/v2"
MATTERS = ["bois", "dallage", "enduit", "moellon", "pierre_taillee", "tuile"]
# parametres -> pieces : 2 de dallage au sanctuaire, 14 hors files (sol, 6 murs, abside, couronnement, 5 toits
# et solins), 2 dosserets et 1 tailloir par pile libre, 2 contreforts par ligne. Sur colonnes : 5 pieces par support
# (plinthe, base, fut, chapiteau, tailloir), et une demi-pile et son tailloir a chaque bout de file. Cadres, par file : un
# montant par ligne de supports et un bandeau.
# Charpente, avec C = arrondi(longueur / 0,5) chevrons par versant : nef, 9 par ferme, 5 et
# 2 C ; par bas-cote, 5 par demi-ferme, avec sa contrefiche, 3 et C. Tuiles faitieres : une par 0,7 m de faite, au plus pres. Decor : 206 pieces de corniche, 50 de bandeau,
# 29 par fenetre haute encadree, 21 par fenetre basse, 76 pierres d'angle ; 23 par vantail, avec ses gonds, 6 par fenetre haute vitree, 4 par fenetre basse ; un linteau et un tympan.
PIECES = {
    (): 52 + 295 + 40,
    ("charpente=non",): 52 + 40,
    ("faitieres=non",): 52 + 295,
    ("faitieres=non", "charpente=non"): 52,
    ("marches=0",): 50 + 295 + 40,
    ("tympan=oui",): 52 + 295 + 40 + 2,
    ("travees=2",): 28 + 17 + 11 + 4 * 21 + 2 + 18,
    ("travees=12", "travee=3.2", "segments=32"): 108 + 17 * 11 + 11 + 4 * 77 + 22 + 58,
    ("dosseret=0", "imposte=0", "saillie=0"): 16 + 295 + 40,
    ("corniche=oui",): 52 + 295 + 40 + 206,
    ("bandeaux=oui",): 52 + 295 + 40 + 50,
    ("corniche=oui", "bandeaux=oui"): 52 + 295 + 40 + 206 + 50,
    ("encadrements=oui",): 52 + 295 + 40 + 11 * 29 + 17 * 21,
    ("chaines=oui",): 52 + 295 + 40 + 76,
    ("corniche=oui", "encadrements=oui"): 52 + 295 + 40 + 206 + 11 * 29 + 17 * 21,
    ("vantaux=ouverts",): 52 + 295 + 40 + 2 * 23,
    ("vantaux=fermes",): 52 + 295 + 40 + 2 * 23,
    ("supports=colonnes",): 52 - 8 * 3 + 8 * 5 + 4 * 2 + 295 + 40,
    ("supports=colonnes", "chapiteau=cubique"): 52 - 8 * 3 + 8 * 5 + 4 * 2 + 295 + 40,
    ("plafond=oui", "hauteur=17"): 52 + 295 + 40 + 1,
    ("dosseret=0", "cadres=oui"): 52 - 16 + 295 + 40 + 2 * 7,
    ("fenetresBasCote=non",): 52 + 295 + 40,
    ("fenetresBasCote=non", "vitrages=oui"): 52 + 295 + 40 + 11 * 6 + 3 * 4,
    ("vitrages=oui",): 52 + 295 + 40 + 11 * 6 + 17 * 4,
}
# Edifices dont on ne verifie que l'encombrement, en metres : transept aux defauts, et avec absidioles. Le chevet recule du
# transept, large de 2 (largeur / 2 + epaisseur), et du choeur ; les bras debordent de leur saillie.
TRANSEPTS = {
    ("transept=oui",): ([-14.4, -15.0, -0.2], [35.6, 15.0, 18.94075]),
    ("transept=oui", "bras=5", "choeur=8", "absidiole=2.5"): ([-14.4, -16.0, -0.2], [37.6, 16.0, 18.94075]),
}
# Encombrement aux defauts, en metres (romanesque_basilica_implementation.md, par. 2).
BOUNDS = ([-14.4, -11.0, -0.2], [18.8, 11.0, 18.94075])
# parametres refuses -> sujet.
REFUSALS = {("transept=oui", "arcCroisee=12"): "arcCroisee", ("transept=oui", "bras=2"): "bras", ("transept=oui", "absidiole=4"): "absidiole",
            ("supports=colonnes", "imposte=0"): "imposte", ("plafond=oui", "appuiHaut=12.8"): "plafond", ("abside=9",): "abside", ("naissance=7",): "naissance", ("appuiHaut=8",): "appuiHaut", ("hauteur=11",): "hauteur",
            ("naissance=6",): "naissance", ("marches=3", "fenetresAbside=0", "hauteurAbside=2"): "marches"}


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
    parser = argparse.ArgumentParser(description="Controle de la commande grammar de cgarchi-cli sur la basilique romane.")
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

    with tempfile.TemporaryDirectory(prefix="cgarchi_cli_basilique_") as out:
        faces = 0
        for i, (params, pieces) in enumerate(PIECES.items()):
            glb = os.path.join(out, "ok%d.glb" % i)
            code, j = run(exe, args.timeout, glb, params)
            doc = document(glb)
            matters = [m for m in MATTERS if m != "bois" or "charpente=non" not in params]
            matters += ["fer"] if any(p.startswith(("vantaux=", "vitrages=")) for p in params) else []
            matters = sorted(matters + (["verre"] if "vitrages=oui" in params else []))
            check("%s %s : %d pieces, %d matieres" % (GRAMMAR, " ".join(params), pieces, len(matters)),
                  code == 0 and j.get("ok") is True and j.get("grammar") == GRAMMAR and j.get("pieces") == pieces
                  and j.get("faces", 0) > 0 and primitive_materials(doc) == matters,
                  "code %s, %s pieces, %s faces, %s" % (code, j.get("pieces"), j.get("faces"), primitive_materials(doc)))
            if not params:
                faces = j.get("faces", 0)
                low, high = bounds(doc) if doc else ([], [])
                check("%s : encombrement" % GRAMMAR,
                      len(low) == 3 and all(abs(a - b) < 1e-4 for a, b in zip(low + high, BOUNDS[0] + BOUNDS[1])), (low, high))

        for i, (params, expected) in enumerate(TRANSEPTS.items()):
            glb = os.path.join(out, "transept%d.glb" % i)
            code, j = run(exe, args.timeout, glb, params)
            doc = document(glb)
            low, high = bounds(doc) if doc else ([], [])
            check("%s %s : encombrement, matieres" % (GRAMMAR, " ".join(params)),
                  code == 0 and j.get("faces", 0) > faces and primitive_materials(doc) == MATTERS
                  and len(low) == 3 and all(abs(a - b) < 1e-4 for a, b in zip(low + high, expected[0] + expected[1])), (code, low, high))

        glb = os.path.join(out, "uni.glb")
        code, j = run(exe, args.timeout, glb, ("materiaux=non",))
        names = primitive_materials(document(glb))
        check("%s materiaux=non : une primitive, moins de faces" % GRAMMAR,
              code == 0 and j.get("pieces") == PIECES[()] and 0 < j.get("faces", 0) < faces and len(names) == 1 and names[0] not in MATTERS,
              "code %s, %s faces contre %s, %s" % (code, j.get("faces"), faces, names))

        glb = os.path.join(out, "textures.glb")
        code, j = run(exe, args.timeout, glb, ("materiaux=textures",))
        d = document(glb)
        uvs = sum("TEXCOORD_0" in p["attributes"] for m in d.get("meshes", []) for p in m["primitives"])
        pngs = sum(i.get("mimeType") == "image/png" for i in d.get("images", []))
        check("%s materiaux=textures : memes faces, 6 UV, 6 PNG" % GRAMMAR,
              code == 0 and j.get("faces") == faces and primitive_materials(d) == MATTERS and (uvs, pngs) == (6, 6),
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
