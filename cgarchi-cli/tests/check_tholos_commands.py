#!/usr/bin/env python3
"""Commande `grammar` de cgarchi-cli sur la grammaire de la tholos.

    python cgarchi-cli/tests/check_tholos_commands.py <cgarchi-cli> [--timeout <s>]

Critere (1) du jalon H7 de src/cgarchi/docs/tholos_grammar_feasibility.md
(par. 5) : `grammar tholos/v2 --glb` rend `ok` pour les deux types, et les deux
ordres, avec le nombre de pieces et de faces des defauts et le GLB d'empreinte
DEFAULT_MD5 ; l'identifiant est celui de la grammaire (`tholos/v2`) : `tholos`
seul est un chemin de fichier, illisible (code 1) ; un refus de la grammaire
rend sa categorie et son sujet (code 1) ; `materiaux=oui` nomme une matiere par
materiau du GLB, sans changer le nombre de faces. Chaque controle enonce le
comportement attendu ; les fichiers sont ecrits dans un repertoire temporaire
supprime a la fin, et la CLI est lancee dans un sous-repertoire vide de
celui-ci (un chemin relatif n'y designe aucun fichier). Sortie : une ligne
VERT/ROUGE par controle, puis le compte. Chaque appel de la CLI est borne par
--timeout secondes (120 par defaut). Code de sortie : 0 si tout est vert, 1
sinon, 2 sur ligne de commande invalide.
Bibliotheque standard seule.
"""

import argparse
import hashlib
import json
import os
import struct
import subprocess
import sys
import tempfile

# md5 des GLB de `grammar tholos/v2` aux defauts, par (type, ordre), et nombre
# de pieces et de faces (src/cgarchi/docs/tholos_grammar_implementation.md,
# par. 11.7 et 12). Empreintes de MSVC Release sous Windows : GCC peut contracter
# en FMA et changer les derniers chiffres. Toute autre difference est un
# changement de la geometrie par defaut.
DEFAULTS = {
    ("monoptere", "ionique"): ("a634706c415eb591ff167056bc27b54e", 23, 422304),
    ("monoptere", "corinthien"): ("a0a0626adbd5eb291c42a462e6758c8a", 23, 414240),
    ("periptere", "ionique"): ("37971084e7f006d440cd16f10c5f9678", 31, 554264),
    ("periptere", "corinthien"): ("1f3d87b2cab3fba5ab32f880f39b9d4d", 31, 540824),
}


# Un sol d'eglise et un tambour de marbre a dessus dalle.
MIXED_GRAMMAR = """grammar melange/v2
uses tholos
uses roman
param materiaux enum { non, oui } = non
axiom A
A --> {
    roman.sol {
        ouest = -9 m
        est = 7 m
        demiLargeur = 4 m
        rayon = 3 m
        centre = 7 m
        tourOuest = -9 m
        demiTour = 4 m
        epaisseur = 0.2 m
        segments = 32 1
    }
    tholos.colonne("ionique") {
        module = 0.5 m
        elancement = 1 ratio
    } -> co
    tholos.anneau(co) {
        rayon = 4.3 m
        colonnes = 12 1
        phase = 285 deg
    } -> an
    tholos.revolution(an, "marbre marbre dallage marbre") {
        section = polygone u [0, 1, 1, 0] h [0, 0, 1, 1] m
        segments = 32 1
    }
}
"""


class Checks:
    def __init__(self, exe: str, out_dir: str, work_dir: str, timeout: float):
        self.exe = exe
        self.out_dir = out_dir
        self.work_dir = work_dir
        self.timeout = timeout
        self.results: list[bool] = []

    def run(self, *args: str) -> tuple[int | None, dict | None]:
        """Code de sortie et JSON de la CLI, lancee dans le repertoire vide work_dir
        (un chemin relatif comme `tholos` n'y designe aucun fichier) ; code None si
        le delai est depasse."""
        try:
            p = subprocess.run([self.exe, *args], capture_output=True, stdin=subprocess.DEVNULL, timeout=self.timeout,
                               cwd=self.work_dir)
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
        ok = bool(ok)
        self.results.append(ok)
        print(("VERT " if ok else "ROUGE") + " " + name + " : " + detail)


def md5(p: str) -> str:
    with open(p, "rb") as f:
        return hashlib.md5(f.read()).hexdigest()


def gltf(p: str) -> dict:
    """Partie JSON d'un GLB."""
    with open(p, "rb") as f:
        data = f.read()
    return json.loads(data[20:20 + struct.unpack_from("<I", data, 12)[0]])


def material_faces(g: dict) -> dict[str, int]:
    """Triangles de chaque materiau nomme, une primitive par materiau."""
    faces: dict[str, int] = {}
    for mesh in g["meshes"]:
        for primitive in mesh["primitives"]:
            name = g["materials"][primitive["material"]].get("name", "") if "material" in primitive else ""
            if name in faces:
                raise ValueError("deux primitives pour " + name)
            faces[name] = g["accessors"][primitive["indices"]]["count"] // 3
    return faces


def run_checks(c: Checks) -> None:
    run, path, check = c.run, c.path, c.check

    # 1. Les deux types et les deux ordres aux defauts : code 0, ok, grammaire
    #    tholos/v2, pieces, faces et empreinte du GLB.
    for (kind, order), (digest, pieces, faces) in DEFAULTS.items():
        glb = path("%s_%s.glb" % (kind, order))
        code, j = run("grammar", "tholos/v2", "--param", "type=" + kind, "--param", "ordre=" + order, "--glb", glb)
        ok = code == 0 and j and j.get("ok") is True and os.path.exists(glb)
        got = md5(glb) if ok else None
        check("grammar tholos/v2 %s %s : ok, %d pieces, %d faces, md5 %s" % (kind, order, pieces, faces, digest[:8]),
              ok and j.get("grammar") == "tholos/v2" and j.get("pieces") == pieces and j.get("faces") == faces and got == digest,
              "code %s, grammaire %s, pieces %s, faces %s, md5 %s"
              % (code, j and j.get("grammar"), j and j.get("pieces"), j and j.get("faces"), got))

    # 2. Sans parametre : le monoptere ionique.
    glb = path("defaut.glb")
    code, j = run("grammar", "tholos/v2", "--glb", glb)
    digest = DEFAULTS[("monoptere", "ionique")][0]
    got = md5(glb) if code == 0 and os.path.exists(glb) else None
    check("grammar tholos/v2 sans parametre : le monoptere ionique", code == 0 and got == digest,
          "code %s, md5 %s" % (code, got))

    # 3. `tholos` seul n'est pas un identifiant : chemin de fichier illisible, code 1, aucun GLB.
    glb = path("nom_seul.glb")
    code, j = run("grammar", "tholos", "--glb", glb)
    check("grammar tholos : lecture impossible, code 1",
          code == 1 and j and j.get("ok") is False and j.get("error") == "lecture impossible : tholos"
          and not os.path.exists(glb),
          "code %s, %s" % (code, j))

    # 4. Refus de la grammaire : categorie et sujet, code 1, aucun GLB.
    glb = path("refus.glb")
    code, j = run("grammar", "tholos/v2", "--param", "colonnes=2", "--glb", glb)
    check("grammar tholos/v2 colonnes=2 : contrainte (colonnes), code 1",
          code == 1 and j and j.get("ok") is False and j.get("category") == "contrainte" and j.get("subject") == "colonnes"
          and not os.path.exists(glb),
          "code %s, %s" % (code, j))

    # 5. materiaux=oui : un materiau et une primitive par matiere, memes faces qu'aux
    #    defauts ; materiaux=non : le GLB des defauts.
    for kind, order in (("monoptere", "ionique"), ("periptere", "ionique")):
        digest, _, faces = DEFAULTS[(kind, order)]
        glb = path("matieres_%s.glb" % kind)
        code, j = run("grammar", "tholos/v2", "--param", "type=" + kind, "--param", "materiaux=oui", "--glb", glb)
        found = material_faces(gltf(glb)) if code == 0 and os.path.exists(glb) else {}
        check("grammar tholos/v2 %s materiaux=oui : cinq matieres, %d faces" % (kind, faces),
              set(found) == {"pierre_taillee", "dallage", "marbre", "enduit", "tuile"}
              and min(found.values()) > 0 and sum(found.values()) == faces,
              "code %s, %s" % (code, found))
        glb = path("sans_matieres_%s.glb" % kind)
        code, j = run("grammar", "tholos/v2", "--param", "type=" + kind, "--param", "materiaux=non", "--glb", glb)
        got = md5(glb) if code == 0 and os.path.exists(glb) else None
        check("grammar tholos/v2 %s materiaux=non : le GLB des defauts" % kind, got == digest, "code %s, md5 %s" % (code, got))

    # 6. Grammaire qui melange les bibliotheques tholos et roman : une matiere commune
    #    aux deux donne un seul materiau.
    source, glb = path("melange.grammar"), path("melange.glb")
    with open(source, "w", encoding="utf-8", newline="\n") as f:
        f.write(MIXED_GRAMMAR)
    code, j = run("grammar", source, "--param", "materiaux=oui", "--glb", glb)
    found = material_faces(gltf(glb)) if code == 0 and os.path.exists(glb) else {}
    check("grammaire tholos et roman materiaux=oui : une primitive par matiere",
          set(found) == {"dallage", "marbre"} and sum(found.values()) == j.get("faces"),
          "code %s, %s" % (code, found or j))


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
    sys.stderr.reconfigure(encoding="utf-8", errors="backslashreplace")

    parser = argparse.ArgumentParser(description="Controle de la commande grammar de cgarchi-cli sur la tholos.")
    parser.add_argument("exe", help="chemin de cgarchi-cli (ou cgarchi-cli.exe)")
    parser.add_argument("--timeout", type=float, default=120.0, help="delai maximal d'un appel de la CLI, en secondes (defaut : 120)")
    args = parser.parse_args()
    if not args.timeout > 0:
        parser.error("--timeout doit etre positif")
    exe = os.path.abspath(args.exe)
    if not os.path.isfile(exe):
        parser.error("executable introuvable : " + exe)

    with tempfile.TemporaryDirectory(prefix="cgarchi_cli_tholos_") as out_dir:
        work_dir = os.path.join(out_dir, "cwd")
        os.mkdir(work_dir)
        checks = Checks(exe, out_dir, work_dir, args.timeout)
        run_checks(checks)
    passed = sum(checks.results)
    print(passed, "verts sur", len(checks.results))
    return 0 if passed == len(checks.results) else 1


if __name__ == "__main__":
    sys.exit(main())
