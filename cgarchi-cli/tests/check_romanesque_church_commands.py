#!/usr/bin/env python3
"""Commande `grammar` de cgarchi-cli sur la grammaire de l'eglise romane.

    python cgarchi-cli/tests/check_romanesque_church_commands.py <cgarchi-cli> [--timeout <s>]

`grammar romanesque-church/v2 --glb` rend `ok` pour les trois clochers, avec le
nombre de pieces et de faces des defauts ; un refus de la grammaire rend sa
categorie et son sujet (code 1), sans GLB. Les fichiers sont ecrits dans un
repertoire temporaire supprime a la fin. Sortie : une ligne VERT/ROUGE par
controle, puis le compte. Code de sortie : 0 si tout est vert, 1 sinon.
Bibliotheque standard seule.
"""

import argparse
import json
import os
import subprocess
import sys
import tempfile

GRAMMAR = "romanesque-church/v2"
# clocher -> (pieces, faces) aux defauts (romanesque_church_implementation.md, par. 6).
DEFAULTS = {"mur": (19, 7114), "tour": (23, 8044), "aucun": (18, 6854)}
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
                  and j.get("faces") == faces and os.path.exists(glb), "code %s, %s" % (code, j))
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
