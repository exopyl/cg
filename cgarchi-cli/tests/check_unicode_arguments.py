#!/usr/bin/env python3
"""Arguments et chemins Unicode de cgarchi-cli, commandes `grammar` et `column`.

    python cgarchi-cli/tests/check_unicode_arguments.py <cgarchi-cli> [--grammar <fichier .grammar>] [--timeout <s>]

Les arguments passent par subprocess en liste : sous Windows, CreateProcessW
recoit la ligne de commande en UTF-16, comme depuis un terminal Unicode. Chaque
controle enonce le comportement attendu ; les fichiers sont ecrits dans un
repertoire temporaire supprime a la fin. Sortie, en UTF-8 vers une console, un
fichier ou un tube : une ligne VERT/ROUGE par controle, puis le compte. Chaque
appel de la CLI est borne par --timeout secondes (120 par defaut) ; un
depassement rend son controle rouge. Code de sortie : 0 si tout est vert, 1
sinon, 2 sur ligne de commande invalide.

Grammaire par defaut : src/cgarchi/data/grammar_doric_temple.grammar du depot
qui contient ce script. Bibliotheque standard seule. Registre :
src/cgarchi/docs/temple_grammar_implementation.md, C-112, C-120, C-126, C-130.
"""

import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
DEFAULT_GRAMMAR = REPO / "src" / "cgarchi" / "data" / "grammar_doric_temple.grammar"


def ansi_code_page() -> int:
    """Page de code ANSI du processus ; 65001 (UTF-8) hors de Windows."""
    if os.name != "nt":
        return 65001
    import ctypes

    return ctypes.windll.kernel32.GetACP()


class Checks:
    def __init__(self, exe: str, out_dir: str, timeout: float):
        self.exe = exe
        self.out_dir = out_dir
        self.timeout = timeout
        self.results: list[bool] = []

    def run(self, *args: str) -> tuple[int | None, dict | None]:
        """Code de sortie et JSON de la CLI ; code None si le delai est depasse."""
        try:
            p = subprocess.run([self.exe, *args], capture_output=True, timeout=self.timeout)
        except subprocess.TimeoutExpired:
            return None, {"_delai_depasse": "%s s, %s" % (self.timeout, args[0] if args else "")}
        try:
            text = p.stdout.decode("utf-8")
            j = json.loads(text) if text.strip() else None
        except (UnicodeDecodeError, json.JSONDecodeError) as e:
            j = {"_sortie_invalide": str(e)}
        return p.returncode, j

    def path(self, name: str) -> str:
        return os.path.join(self.out_dir, name)

    def check(self, name: str, ok: object, detail: str) -> None:
        """Enregistre le verdict ; `ok` est ramene a un booleen."""
        ok = bool(ok)
        self.results.append(ok)
        print(("VERT " if ok else "ROUGE") + " " + name + " : " + detail)

    def write_json(self, name: str, document: object) -> str:
        with open(self.path(name), "w", encoding="utf-8") as f:
            json.dump(document, f)
        return self.path(name)


def sha(p: str) -> str:
    with open(p, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


def run_checks(c: Checks, grammar_file: str, acp: int):
    run, path, check = c.run, c.path, c.check

    # 1. Parametre accentue : refus de la grammaire, categorie et sujet conserves.
    target = path("x_fe.glb")
    code, j = run("grammar", "doric-temple/v2", "--param", "fé=1", "--glb", target)
    check("parametre 'fe' accentue",
          code == 1 and j and j.get("category") == "parametre-inconnu" and j.get("subject") == "fé" and not os.path.exists(target),
          "code %s, %s, fichier %s" % (code, j, os.path.exists(target)))

    # 2. GLB accentue (page de code ANSI) : ecrit, code 0, ok, chemin rendu tel quel.
    glb_e = path("sortie_é.glb")
    code, j = run("grammar", "doric-temple/v2", "--param", "colonnes=4", "--param", "cella=aucune", "--glb", glb_e)
    check("GLB 'sortie_e.glb'", code == 0 and j and j.get("ok") is True and j.get("out") == glb_e and os.path.exists(glb_e),
          "code %s, ok %s, out %r, fichier %s" % (code, j and j.get("ok"), j and j.get("out"), os.path.exists(glb_e)))

    # 3. GLB hors de la page de code ANSI (omega).
    glb_w = path("sortie_Ω.glb")
    code, j = run("grammar", "doric-temple/v2", "--param", "colonnes=4", "--param", "cella=aucune", "--glb", glb_w)
    check("GLB 'sortie_Omega.glb'", code == 0 and j and j.get("ok") is True and os.path.exists(glb_w),
          "code %s, ok %s, fichier %s" % (code, j and j.get("ok"), os.path.exists(glb_w)))

    # 4. Lecture d'une grammaire au nom hors ANSI.
    gram_w = path("grammaire_Ω.grammar")
    shutil.copyfile(grammar_file, gram_w)
    glb_r = path("lu_omega.glb")
    code, j = run("grammar", gram_w, "--param", "colonnes=4", "--param", "cella=aucune", "--glb", glb_r)
    check("lecture 'grammaire_Omega.grammar'", code == 0 and j and j.get("grammar") == "doric-temple/v2" and os.path.exists(glb_r),
          "code %s, %s" % (code, j if code != 0 else "ok"))

    # 5. Egalite a l'octet des trois GLB de grammar (meme cas, chemins e, Omega, grammaire lue).
    names = [n for n in (glb_e, glb_w, glb_r) if os.path.exists(n)]
    digests = {os.path.basename(n): sha(n)[:8] for n in names}
    check("GLB egaux a l'octet (grammar e, Omega, lu)", len(names) == 3 and len(set(digests.values())) == 1, str(digests))

    # 6. STL accentue, representable dans la page de code ANSI (colonne dorique par defaut).
    code, settings = run("defaults", "--order", "dorique")
    settings_file = c.write_json("reglages.json", settings) if code == 0 and isinstance(settings, dict) else None
    stl_e = path("colonne_é.stl")
    code, j = run("column", "--settings", settings_file, "--out", stl_e) if settings_file else (None, {"_reglages": settings})
    check("STL 'colonne_e.stl' (ACP %d)" % acp, code == 0 and j and j.get("ok") is True and os.path.exists(stl_e),
          "code %s, ok %s, fichier %s" % (code, j and j.get("ok"), os.path.exists(stl_e)))

    # 7. STL hors ANSI : refus nomme (code 1) sans fichier, sauf page de code UTF-8.
    stl_w = path("colonne_Ω.stl")
    code, j = run("column", "--settings", settings_file, "--out", stl_w) if settings_file else (None, {"_reglages": settings})
    if acp == 65001:
        check("STL 'colonne_Omega.stl' (page de code UTF-8)", code == 0 and os.path.exists(stl_w), "code %s" % code)
    else:
        err = (j or {}).get("error", "")
        check("STL 'colonne_Omega.stl' refuse, nomme",
              code == 1 and "page de code" in err and stl_w in err and not os.path.exists(stl_w), "code %s, %s" % (code, j))

    # 8. Octet non UTF-8 dans un message de la grammaire : categorie conservee.
    latin1 = path("latin1.grammar")
    with open(grammar_file, "rb") as f:
        text = f.read().replace(b"grammar doric-temple/v2", b"grammar doric-temple/v2\xe9", 1)
    with open(latin1, "wb") as f:
        f.write(text)
    glb_l = path("latin1.glb")
    code, j = run("grammar", latin1, "--glb", glb_l)
    check("message non UTF-8 : categorie et sujet conserves",
          code == 1 and j and "category" in j and "subject" in j and "�" in j.get("error", "") and not os.path.exists(glb_l),
          "code %s, %s" % (code, j))

    # 9. Ligne ASCII inchangee : contrainte sur colonnes = 5.
    code, j = run("grammar", "doric-temple/v2", "--param", "colonnes=5", "--glb", path("c5.glb"))
    check("refus ASCII colonnes=5", code == 1 and j and j.get("category") == "contrainte" and j.get("subject") == "colonnes",
          "code %s, %s" % (code, j and j.get("category")))


def main() -> int:
    # Hors console (fichier, tube, CI), Python ecrit dans la page de code ANSI,
    # qui ne represente ni U+03A9 ni U+FFFD des details : sortie en UTF-8.
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
    sys.stderr.reconfigure(encoding="utf-8", errors="backslashreplace")

    parser = argparse.ArgumentParser(description="Controle des arguments et chemins Unicode de cgarchi-cli.")
    parser.add_argument("exe", help="chemin de cgarchi-cli (ou cgarchi-cli.exe)")
    parser.add_argument("--grammar", default=str(DEFAULT_GRAMMAR), help="grammaire doric-temple/v2 (defaut : celle du depot)")
    parser.add_argument("--timeout", type=float, default=120.0, help="delai maximal d'un appel de la CLI, en secondes (defaut : 120)")
    args = parser.parse_args()
    if not args.timeout > 0:
        parser.error("--timeout doit etre positif")
    exe = os.path.abspath(args.exe)
    if not os.path.isfile(exe):
        parser.error("executable introuvable : " + exe)
    if not os.path.isfile(args.grammar):
        parser.error("grammaire introuvable : " + args.grammar)

    acp = ansi_code_page()
    with tempfile.TemporaryDirectory(prefix="cgarchi_cli_unicode_") as out_dir:
        checks = Checks(exe, out_dir, args.timeout)
        run_checks(checks, args.grammar, acp)
    passed = sum(checks.results)
    print("ACP", acp, "-", passed, "verts sur", len(checks.results))
    return 0 if passed == len(checks.results) else 1


if __name__ == "__main__":
    sys.exit(main())
