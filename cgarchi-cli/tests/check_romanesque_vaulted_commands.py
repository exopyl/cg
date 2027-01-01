#!/usr/bin/env python3
"""Commande `grammar` de cgarchi-cli sur la grammaire de l'eglise romane voutee.

    python cgarchi-cli/tests/check_romanesque_vaulted_commands.py <cgarchi-cli> [--timeout <s>]

`grammar romanesque-vaulted/v2 --glb` rend `ok`, avec le nombre de pieces attendu,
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

GRAMMAR = "romanesque-vaulted/v2"
MATTERS = ["bois", "dallage", "enduit", "fer", "moellon", "pierre_taillee", "tuile", "verre"]
TOWER_MATTERS = ["bois", "bronze"] + MATTERS[1:]
NUE = ("facade=nue",)
BARE = NUE + ("corniche=non", "encadrements=non", "vantaux=non", "vitrages=non")
BARE_MATTERS = ["dallage", "enduit", "moellon", "pierre_taillee", "tuile"]
# parametres -> pieces : 12 hors files (sol, 6 murs, abside, couronnement, 3 voutes), 23 par ligne de
# piles, dont 2 tailloirs, contreforts de 2 pieces, une paire par ligne et par bout et 4 en facade,
# toit, et une tuile faitiere par 0,7 m de faite, au plus pres. Finitions, aux defauts : corniches 84, encadrements 450,
# vantaux 46, vitrages 90. Facade poitevine, le defaut : 107. Un reglage qui ne nomme pas de facade est joue a facade nue (faced).
PIECES = {
    (): 173 + 84 + 450 + 46 + 90 + 107,
    ("corniche=arceaux",): 996,
    ("vantaux=fermes",): 173 + 84 + 450 + 46 + 90,
    # Dix-huit fenetres de 15 claveaux en plein cintre, de 16 puis de 18 en arc brise ; un vantail en tiers-point a une traverse de moins.
    ("brisureFenetres=0.71",): 843 + 18,
    ("brisureFenetres=1",): 843 + 18 * 3,
    ("brisurePortail=1",): 843 - 2,
    ("brisureArcades=0.71",): 843,
    # Facade : registres de 3, 5 et 3 arcs (5 pieces par colonnette, une par arc), 2 bancs, 4 bandeaux, portail de 20 pieces.
    ("facade=poitevine",): 843 + 5 * 14 + 11 + 2 + 4 + 20,
    ("facade=poitevine", "ressauts=0"): 843 + 5 * 14 + 11 + 2 + 4,
    # Absidioles : mur, couronnement et trois enduits chacune, leur tablette et dix modillons ; une fenetre chacune, au lieu de celle
    # du bout du bas-cote.
    ("absidioles=oui",): 843 + 2 * (5 + 1 + 10),
    ("absidioles=oui", "corniche=non"): 843 - 84 + 2 * 5,
    ("absidioles=oui", "absidiole=1.86"): 871,   # la plus etroite qui garde sa fenetre
    # Sans fenetre, un modillon de plus chacune.
    ("absidioles=oui", "fenetresAbside=0"): 725,
    # Voutes d'aretes : une piece par file, comme les demi-berceaux ; par ligne de piles et par file, ni colonne (quatre pieces), ni dosseret,
    # ni arceau ; ou deux colonnes et un doubleau.
    ("voutesBasCotes=aretes",): 843 - 4 * 2 * 6,
    ("voutesBasCotes=aretesDoubleaux",): 843 + 4 * 2 * 3,
    ("voutesBasCotes=aretesDoubleaux", "facade=poitevine", "absidioles=oui"): 843 + 4 * 2 * 3 + 107 + 2 * 16,
}
# Tour : quatre murs, dalle, cone et quatre pinacles, ou pavillon ; elle retire deux contreforts de facade (quatre pieces).
TOWER_PIECES = {
    ("clocher=tour",): 1053,
    ("clocher=tour", "fleche=pavillon"): 1048,
    ("clocher=tour", "brisureFenetres=1", "brisurePortail=1", "brisureArcades=1", "arcade=9.4"): 1053 + 18 * 3 - 2,
    # Un arc et une colonnette de plus, sur la tour.
    ("clocher=tour", "facade=poitevine"): 1053 + 107 + 6,
    ("clocher=tour", "facade=poitevine", "absidioles=oui"): 1053 + 107 + 6 + 2 * 16,
    ("clocher=tour", "voutesBasCotes=aretesDoubleaux", "facade=poitevine", "absidioles=oui"): 1053 + 4 * 2 * 3 + 107 + 6 + 2 * 16,
    ("clocher=tour", "cloches=non") + BARE: 173 - 4 + 4 + 6,
}
BARE_PIECES = {
    (): 12 + 4 * 23 + 2 * 16 + 1 + 36,
    ("imposte=0",): 12 + 4 * 21 + 2 * 16 + 1 + 36,
    ("saillie=0",): 12 + 4 * 23 + 1 + 36,
    ("travees=2", "segments=32"): 12 + 23 + 2 * 10 + 1 + 17,
    ("travees=4",): 12 + 3 * 23 + 2 * 14 + 1 + 30,
    ("brisure=0.5",): 173,
    ("brisure=1", "pente=0.8"): 173,
    ("absidioles=oui",): 173 + 2 * 5,
    ("voutesBasCotes=aretes",): 173 - 4 * 2 * 6,
}
# Encombrement aux defauts, en metres (romanesque_vaulted_implementation.md, par. 2).
BOUNDS = ([-13.3, -8.4, -0.2], [16.6, 8.4, 17.532])
# parametres refuses -> sujet.
REFUSALS = {("abside=8",): "abside", ("pente=0.6",): "pente", ("basCote=4.4",): "appui", ("naissance=13.5",): "pente",
            ("brisureArcades=1",): "arcade", ("facade=poitevine", "portail=4"): "appuiFacade", ("pile=0.8",): "pile", ("absidioles=oui", "absidiole=2.6"): "absidiole", ("absidioles=oui", "absidiole=1.85"): "absidiole",
            ("voutesBasCotes=aretes", "basCote=4.7"): "basCote", ("voutesBasCotes=aretes", "brisureArcades=0.71"): "arcade", ("voutesBasCotes=aretes", "appui=8.4"): "appui",
            ("absidioles=oui", "hauteurAbsidioles=7.55"): "hauteurAbsidioles", ("clocher=tour", "baies=3"): "baie", ("clocher=tour", "largeurClocher=9.6"): "largeurClocher"}


def faced(params: tuple[str, ...]) -> tuple[str, ...]:
    """`params`, a facade nue s'il ne nomme ni facade ni corniche a arceaux ; les defauts restent les defauts."""
    return params if not params or "corniche=arceaux" in params or any(p.startswith("facade=") for p in params) else params + NUE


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
    parser = argparse.ArgumentParser(description="Controle de la commande grammar de cgarchi-cli sur l'eglise romane voutee.")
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

    with tempfile.TemporaryDirectory(prefix="cgarchi_cli_voutee_") as out:
        faces = 0
        cases = [(faced(params), pieces, MATTERS) for params, pieces in PIECES.items()]
        cases += [(faced(params), pieces, BARE_MATTERS if "cloches=non" in params else TOWER_MATTERS) for params, pieces in TOWER_PIECES.items()]
        cases += [(BARE + params, pieces, BARE_MATTERS) for params, pieces in BARE_PIECES.items()]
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
        check("%s materiaux=non : une primitive, moins de faces" % GRAMMAR,
              code == 0 and j.get("pieces") == PIECES[()] and 0 < j.get("faces", 0) < faces and len(names) == 1 and names[0] not in MATTERS,
              "code %s, %s faces contre %s, %s" % (code, j.get("faces"), faces, names))

        glb = os.path.join(out, "textures.glb")
        code, j = run(exe, args.timeout, glb, ("materiaux=textures",))
        d = document(glb)
        uvs = sum("TEXCOORD_0" in p["attributes"] for m in d.get("meshes", []) for p in m["primitives"])
        pngs = sum(i.get("mimeType") == "image/png" for i in d.get("images", []))
        check("%s materiaux=textures : memes faces, 8 UV, 6 PNG" % GRAMMAR,
              code == 0 and j.get("faces") == faces and primitive_materials(d) == MATTERS and (uvs, pngs) == (8, 6),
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
