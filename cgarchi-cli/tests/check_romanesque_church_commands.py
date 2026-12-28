#!/usr/bin/env python3
"""Commande `grammar` de cgarchi-cli sur la grammaire de l'eglise romane.

    python cgarchi-cli/tests/check_romanesque_church_commands.py <cgarchi-cli> [--timeout <s>]

`grammar romanesque-church/v2 --glb` rend `ok` pour les trois clochers, avec le
nombre de pieces et de faces des defauts, et un GLB d'une primitive par matiere,
materiaux nommes ; `materiaux=non` rend le modele uni, d'une seule primitive ; `materiaux=textures`, les memes faces
avec des UV et un PNG par matiere ; un refus de la grammaire rend sa
categorie et son sujet (code 1), sans GLB. Les fichiers sont ecrits dans un
repertoire temporaire supprime a la fin. Sortie : une ligne VERT/ROUGE par
controle, puis le compte. Code de sortie : 0 si tout est vert, 1 sinon.
Bibliotheque standard seule.
"""

import argparse
import json
import os
import struct
import subprocess
import sys
import tempfile

GRAMMAR = "romanesque-church/v2"
# clocher -> (pieces, faces) aux defauts (romanesque_church_implementation.md, par. 2).
DEFAULTS = {"mur": (19, 7222), "tour": (23, 8146), "aucun": (18, 6956)}
# faces sans materiaux.
PLAIN = {"mur": 7114, "tour": 8044, "aucun": 6854}
MATTERS = ["dallage", "enduit", "moellon", "pierre_taillee", "tuile"]
# parametres refuses -> sujet.
REFUSALS = {("abside=6",): "abside", ("travees=10", "fenetre=1"): "fenetre", ("portail=4",): "portail"}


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


def primitive_materials(glb: str) -> list[str]:
    """Nom du materiau de chaque primitive d'un GLB, tries."""
    if not os.path.exists(glb):
        return []
    with open(glb, "rb") as f:
        data = f.read()
    j = json.loads(data[20:20 + struct.unpack("<I", data[12:16])[0]])
    return sorted(j["materials"][p["material"]].get("name", "") for m in j["meshes"] for p in m["primitives"])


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
        cases = [((), DEFAULTS["mur"])] + [(("clocher=" + b,), n) for b, n in DEFAULTS.items()]
        for i, (params, (pieces, faces)) in enumerate(cases):
            glb = os.path.join(out, "ok%d.glb" % i)
            code, j = run(exe, args.timeout, glb, params)
            check("%s %s : %d pieces, %d faces" % (GRAMMAR, " ".join(params), pieces, faces),
                  code == 0 and j.get("ok") is True and j.get("grammar") == GRAMMAR and j.get("pieces") == pieces
                  and j.get("faces") == faces and primitive_materials(glb) == MATTERS and textures(glb) == (0, 0),
                  "code %s, %s, %s" % (code, j, primitive_materials(glb)))
        for belfry, (_, faces) in DEFAULTS.items():
            glb = os.path.join(out, "textures_%s.glb" % belfry)
            code, j = run(exe, args.timeout, glb, ("clocher=" + belfry, "materiaux=textures"))
            check("%s clocher=%s materiaux=textures : %d faces, 5 UV, 5 PNG" % (GRAMMAR, belfry, faces),
                  code == 0 and j.get("faces") == faces and primitive_materials(glb) == MATTERS and textures(glb) == (5, 5),
                  "code %s, %s, %s" % (code, j, textures(glb)))
        for belfry, faces in PLAIN.items():
            glb = os.path.join(out, "uni_%s.glb" % belfry)
            code, j = run(exe, args.timeout, glb, ("clocher=" + belfry, "materiaux=non"))
            names = primitive_materials(glb)
            check("%s clocher=%s materiaux=non : %d faces, une primitive" % (GRAMMAR, belfry, faces),
                  code == 0 and j.get("faces") == faces and len(names) == 1 and names[0] not in MATTERS,
                  "code %s, %s, %s" % (code, j, names))
        for i, (params, subject) in enumerate(REFUSALS.items()):
            glb = os.path.join(out, "refus%d.glb" % i)
            code, j = run(exe, args.timeout, glb, params)
            check("%s %s : contrainte (%s)" % (GRAMMAR, " ".join(params), subject),
                  code == 1 and j.get("ok") is False and j.get("category") == "contrainte" and j.get("subject") == subject
                  and not os.path.exists(glb), "code %s, %s" % (code, j))
    print(sum(results), "verts sur", len(results))
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
