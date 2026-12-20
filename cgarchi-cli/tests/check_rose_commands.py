#!/usr/bin/env python3
"""Commandes `rose` et `grammar` de cgarchi-cli sur les grammaires de rose.

    python cgarchi-cli/tests/check_rose_commands.py <cgarchi-cli> [--timeout <s>]

Critere R4-l de src/cgarchi/docs/rose_r4_plan.md, codes de sortie
de src/cgarchi/docs/rose_zones_contract.md, par. 6.3 et 8 : `rose svg --grammar
rose-zones/v2` ecrit une pierre d'autant de sous-chemins que de trous plus un
(1 + n_int + n_ext trous, plus n_ext ecoincons sous `fond = decale` et
`ecoincons = ajoures`, ses defauts), en fond en arc (F0) comme en fond
decale (F1) ; une grammaire inconnue est une ligne de commande invalide
(code 2) ; sans `--grammar` comme avec `--grammar rose-roue/v2`, la
commande ecrit le SVG de rose-roue/v2 d'empreinte WHEEL_DEFAULT_SHA256 ;
`--preset paris-ouest` derive rose-zones/v2, porte « restitution approchée » et
les sources dans le <title> du SVG et dans le JSON ; un prereglage inconnu,
contradictoire, lu sur l'entree standard (`-`) ou refuse par le chargeur
(cle repetee, UTF-8 invalide) est un code 2 ; des ecoincons dont les tetes
dilatees se rejoignent sur le cercle de la cle tombent (code 0, chute nommee). Chaque
controle enonce le comportement attendu ; les fichiers sont ecrits dans un
repertoire temporaire supprime a la fin. Sortie : une ligne
VERT/ROUGE par controle, puis le compte. Chaque appel de la CLI est borne par
--timeout secondes (120 par defaut). Code de sortie : 0 si tout est vert, 1
sinon, 2 sur ligne de commande invalide.

Grammaire et prereglage lus par chemin : src/cgarchi/data/grammar_rose_zones.grammar
et src/cgarchi/data/rose_preset_paris_ouest.params du depot qui contient ce
script. Bibliotheque standard seule.
"""

import argparse
import hashlib
import html
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
ZONES_GRAMMAR = REPO / "src" / "cgarchi" / "data" / "grammar_rose_zones.grammar"
PARIS_PRESET = REPO / "src" / "cgarchi" / "data" / "rose_preset_paris_ouest.params"

# Mention en clair d'un prereglage `restitution = approchee`.
MENTION = "restitution approch\u00e9e"

# sha256 du SVG de `rose svg` sans option : celui de rose-roue/v2 a ses
# parametres par defaut, tel que le rendait la commande avant l'option --grammar
# (lot R3, src/cgarchi/docs/gothic_rose_windows_implementation.md, par. 1.13).
# Empreinte de MSVC Release sous Windows : GCC peut contracter en FMA et changer
# les derniers chiffres (Dt-149). Toute autre difference est un changement du
# comportement par defaut.
WHEEL_DEFAULT_SHA256 = "3c5db69753fecac52f7e67c9cbf0cebc29004d63dd0b175956b1dab7a42685f4"


class Checks:
    def __init__(self, exe: str, out_dir: str, timeout: float):
        self.exe = exe
        self.out_dir = out_dir
        self.timeout = timeout
        self.results: list[bool] = []
        self.stderr = ""

    def run(self, *args: str) -> tuple[int | None, dict | None]:
        """Code de sortie et JSON de la CLI ; code None si le delai est depasse.

        Entree standard vide ; la sortie d'erreur du dernier appel est gardee
        dans `self.stderr`."""
        self.stderr = ""
        try:
            p = subprocess.run([self.exe, *args], capture_output=True, stdin=subprocess.DEVNULL, timeout=self.timeout)
        except subprocess.TimeoutExpired:
            return None, {"_delai_depasse": "%s s, %s" % (self.timeout, args[0] if args else "")}
        self.stderr = p.stderr.decode("utf-8", errors="backslashreplace")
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


def sha(p: str) -> str:
    with open(p, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


def subpaths(svg_file: str, layer: str) -> int | None:
    """Nombre de sous-chemins (commandes M) du <path> du groupe `layer` ; None s'il manque."""
    with open(svg_file, encoding="utf-8") as f:
        text = f.read()
    m = re.search(r'<g id="%s"[^>]*>\s*<path[^>]*\sd="([^"]*)"' % re.escape(layer), text)
    return None if m is None else m.group(1).count("M")


def zones_holes(p: dict) -> int:
    """Trous de la pierre de rose-zones/v2 : oeil, compartiments des deux zones, ecoincons ajoures (F1)."""
    n_int, n_ext = int(p.get("n_int", "0")), int(p.get("n_ext", "0"))
    open_spandrels = p.get("fond") == "decale" and p.get("ecoincons") == "ajoures"
    return 1 + n_int + n_ext + (n_ext if open_spandrels else 0)


def svg_title(svg_file: str) -> str | None:
    """Texte du <title> du SVG, entites XML resolues ; None s'il manque."""
    with open(svg_file, encoding="utf-8") as f:
        m = re.search(r"<title>([^<]*)</title>", f.read())
    return None if m is None else html.unescape(m.group(1))


def run_checks(c: Checks) -> None:
    run, path, check = c.run, c.path, c.check

    # 1. rose-zones/v2 aux defauts (F1, ecoincons ajoures, 61 trous) : code 0, grammaire rendue,
    #    sous-chemins de la pierre = trous + 1.
    zones_svg = path("zones.svg")
    code, j = run("rose", "svg", zones_svg, "--grammar", "rose-zones/v2")
    ok = code == 0 and j and j.get("ok") is True and os.path.exists(zones_svg)
    holes = None
    if ok:
        holes = zones_holes(j.get("parameters", {}))
    stone = subpaths(zones_svg, "pierre") if ok else None
    lines = subpaths(zones_svg, "lignes") if ok else None
    check("rose svg --grammar rose-zones/v2",
          ok and j.get("grammar") == "rose-zones/v2" and holes == 61 and stone == holes + 1 and lines == holes + 1
          and j.get("layers", {}).get("pierre") == holes + 1,
          "code %s, grammaire %s, trous %s, sous-chemins pierre %s, lignes %s"
          % (code, j and j.get("grammar"), holes, stone, lines))

    # 2. Sans --grammar : rose-roue/v2, n + 1 trous (n = 12), SVG d'empreinte WHEEL_DEFAULT_SHA256.
    wheel_svg = path("roue.svg")
    code, j = run("rose", "svg", wheel_svg)
    stone = subpaths(wheel_svg, "pierre") if code == 0 else None
    digest = sha(wheel_svg) if code == 0 and os.path.exists(wheel_svg) else None
    check("rose svg sans --grammar : rose-roue/v2, SVG de reference",
          code == 0 and j and j.get("grammar") == "rose-roue/v2" and stone == 14 and digest == WHEEL_DEFAULT_SHA256,
          "code %s, grammaire %s, sous-chemins pierre %s, sha256 %s"
          % (code, j and j.get("grammar"), stone, digest))

    # 3. --grammar rose-roue/v2 : SVG d'empreinte WHEEL_DEFAULT_SHA256.
    wheel2_svg = path("roue_explicite.svg")
    code, j = run("rose", "svg", wheel2_svg, "--grammar", "rose-roue/v2")
    digest = sha(wheel2_svg) if code == 0 and os.path.exists(wheel2_svg) else None
    check("rose svg --grammar rose-roue/v2 : SVG de reference", digest == WHEEL_DEFAULT_SHA256,
          "code %s, sha256 %s" % (code, digest))

    # 4. Grammaire par chemin : le fichier du depot donne le SVG de la grammaire embarquee.
    file_svg = path("zones_fichier.svg")
    code, j = run("rose", "svg", file_svg, "--grammar", str(ZONES_GRAMMAR))
    same = code == 0 and os.path.exists(zones_svg) and os.path.exists(file_svg) and sha(zones_svg) == sha(file_svg)
    check("rose svg --grammar <fichier rose-zones/v2> = embarquee", same and j.get("grammar") == "rose-zones/v2",
          "code %s, %s" % (code, j and j.get("grammar")))

    # 5. Grammaire inconnue : code 2, aucun fichier.
    unknown_svg = path("inconnue.svg")
    code, j = run("rose", "svg", unknown_svg, "--grammar", "rose-inconnue/v2")
    check("rose svg --grammar inconnue : code 2", code == 2 and not os.path.exists(unknown_svg),
          "code %s, fichier %s" % (code, os.path.exists(unknown_svg)))

    # 6. --grammar donne deux fois : code 2.
    code, j = run("rose", "roughness", "--grammar", "rose-zones/v2", "--grammar", "rose-roue/v2")
    check("--grammar donne deux fois : code 2", code == 2, "code %s" % code)

    # 7. Prereglage inconnu (ni embarque, ni fichier lisible) : code 2, aucun fichier.
    unknown_preset_svg = path("preset_inconnu.svg")
    code, j = run("rose", "svg", unknown_preset_svg, "--preset", "paris-inconnu")
    check("--preset inconnu : code 2", code == 2 and not os.path.exists(unknown_preset_svg),
          "code %s, fichier %s" % (code, os.path.exists(unknown_preset_svg)))

    # 8. R4-l, fond en arc (F0) a ecoincons aveugles, puis fond = decale (F1), ecoincons
    #    aveugles puis ajoures : code 0, sous-chemins de la pierre = trous + 1 (37, 37, 61 trous).
    for name, fond, spandrels, expected in (("arc.svg", "arc", "aveugles", 37), ("decale.svg", "decale", "aveugles", 37),
                                            ("decale_ajoures.svg", "decale", "ajoures", 61)):
        f_svg = path(name)
        code, j = run("rose", "svg", f_svg, "--grammar", "rose-zones/v2", "--param", "fond=" + fond,
                      "--param", "ecoincons=" + spandrels)
        ok = code == 0 and j and j.get("ok") is True and os.path.exists(f_svg)
        holes = zones_holes((j or {}).get("parameters", {})) if ok else None
        stone = subpaths(f_svg, "pierre") if ok else None
        check("R4-l : fond = %s ecoincons=%s : code 0, sous-chemins = trous + 1" % (fond, spandrels),
              ok and holes == expected and stone == holes + 1 and j.get("layers", {}).get("pierre") == holes + 1,
              "code %s, trous %s, sous-chemins pierre %s" % (code, holes, stone))

    # 9. Fichier de grammaire refuse par le chargeur : code 1, categorie rendue.
    broken = path("cassee.grammar")
    with open(ZONES_GRAMMAR, "rb") as f:
        data = f.read().replace(b"axiom Rose", b"axiom Absent", 1)
    with open(broken, "wb") as f:
        f.write(data)
    code, j = run("rose", "svg", path("cassee.svg"), "--grammar", broken)
    check("fichier refuse par le chargeur : code 1, categorie", code == 1 and j and "category" in j,
          "code %s, %s" % (code, j and j.get("category")))

    # 10. rose roughness --grammar rose-zones/v2 : code 0, trois dessins.
    code, j = run("rose", "roughness", "--grammar", "rose-zones/v2")
    check("rose roughness --grammar rose-zones/v2",
          code == 0 and j and j.get("grammar") == "rose-zones/v2" and set(j.get("drawings", {})) == {"pierre", "verre", "lignes"},
          "code %s, %s" % (code, j and j.get("grammar")))

    # 11. grammar rose-zones/v2 : identifiant embarque, maillage ecrit.
    glb = path("zones.glb")
    code, j = run("grammar", "rose-zones/v2", "--param", "sortie=maillage", "--glb", glb)
    check("grammar rose-zones/v2 --param sortie=maillage",
          code == 0 and j and j.get("grammar") == "rose-zones/v2" and os.path.exists(glb),
          "code %s, %s, fichier %s" % (code, j and j.get("grammar"), os.path.exists(glb)))

    # 12. R4-l : --grammar rose-zones/v2 --preset paris-ouest : code 0, sous-chemins = trous + 1,
    #     « restitution approchée » dans le <title> et le JSON, sources rendues.
    preset_svg = path("paris_ouest.svg")
    code, j = run("rose", "svg", preset_svg, "--grammar", "rose-zones/v2", "--preset", "paris-ouest")
    ok = code == 0 and j and j.get("ok") is True and os.path.exists(preset_svg)
    p = (j or {}).get("parameters", {}) if ok else {}
    holes = zones_holes(p) if ok else None
    stone = subpaths(preset_svg, "pierre") if ok else None
    title = svg_title(preset_svg) if ok else None
    preset = (j or {}).get("preset", {}) if ok else {}
    check("R4-l : rose svg --grammar rose-zones/v2 --preset paris-ouest",
          ok and holes == 61 and stone == holes + 1 and title is not None and MENTION in title and "paris-ouest" in title
          and preset.get("nom") == "paris-ouest" and preset.get("restitution") == "approchee"
          and preset.get("mention") == MENTION and len(preset.get("sources", [])) == 2
          and all(s in title for s in preset.get("sources", [])) and preset.get("remplaces") == [],
          "code %s, trous %s, sous-chemins pierre %s, titre %r, preset %s" % (code, holes, stone, title, preset))

    # 13. --preset sans --grammar : la grammaire du prereglage, meme SVG.
    preset2_svg = path("paris_ouest_seul.svg")
    code, j = run("rose", "svg", preset2_svg, "--preset", "paris-ouest")
    same = code == 0 and os.path.exists(preset_svg) and os.path.exists(preset2_svg) and sha(preset_svg) == sha(preset2_svg)
    check("--preset sans --grammar : rose-zones/v2, meme SVG", same and j.get("grammar") == "rose-zones/v2",
          "code %s, %s" % (code, j and j.get("grammar")))

    # 14. --grammar contraire a la grammaire du prereglage : code 2, aucun fichier.
    contrary_svg = path("contraire.svg")
    code, j = run("rose", "svg", contrary_svg, "--grammar", "rose-roue/v2", "--preset", "paris-ouest")
    check("--grammar contraire au prereglage : code 2", code == 2 and not os.path.exists(contrary_svg),
          "code %s, fichier %s" % (code, os.path.exists(contrary_svg)))

    # 15. --preset donne deux fois : code 2.
    code, j = run("rose", "roughness", "--preset", "paris-ouest", "--preset", "paris-ouest")
    check("--preset donne deux fois : code 2", code == 2, "code %s" % code)

    # 16. --param par-dessus le prereglage : valeur remplacee, nom rendu sous `remplaces`.
    code, j = run("rose", "roughness", "--preset", "paris-ouest", "--param", "lobe=0.36")
    preset = (j or {}).get("preset", {})
    check("--param remplace le prereglage (rose roughness)",
          code == 0 and j and j.get("parameters", {}).get("lobe") == "0.36" and preset.get("remplaces") == ["lobe"]
          and preset.get("mention") == MENTION and set(j.get("drawings", {})) == {"pierre", "verre", "lignes"},
          "code %s, lobe %s, remplaces %s" % (code, j and j.get("parameters", {}).get("lobe"), preset.get("remplaces")))

    # 17. Prereglage par chemin : le fichier du depot donne le SVG du prereglage embarque.
    file_svg = path("paris_ouest_fichier.svg")
    code, j = run("rose", "svg", file_svg, "--preset", str(PARIS_PRESET))
    same = code == 0 and os.path.exists(file_svg) and os.path.exists(preset_svg) and sha(file_svg) == sha(preset_svg)
    check("--preset <fichier paris-ouest> = embarque", same, "code %s" % code)

    # 18. Fichier que le chargeur refuse (cle repetee) : code 2, aucun fichier ; parametre
    #     inconnu de la grammaire : refus de l'instanciation, code 1 (contrat, par. 6.3).
    with open(PARIS_PRESET, "rb") as f:
        text = f.read()
    repeated = path("repetee.params")
    with open(repeated, "wb") as f:
        f.write(text + b"lobe = 0.36\n")
    repeated_svg = path("repetee.svg")
    code_rep, j_rep = run("rose", "svg", repeated_svg, "--preset", repeated)
    unknown = path("inconnu.params")
    with open(unknown, "wb") as f:
        f.write(text + b"inconnu = 1\n")
    code_unk, j_unk = run("rose", "svg", path("inconnu_param.svg"), "--preset", unknown)
    unk_text = json.dumps(j_unk) if j_unk else ""
    check("prereglage refuse par le chargeur : code 2 ; parametre inconnu : code 1",
          code_rep == 2 and not os.path.exists(repeated_svg) and code_unk == 1 and "inconnu" in unk_text,
          "codes %s et %s, %s" % (code_rep, code_unk, unk_text[:160]))

    # 19. --preset - : refuse comme entree standard, code 2, aucun fichier. Le motif
    #     est exige : un `-` lu (entree vide) serait aussi un code 2, par le chargeur.
    stdin_svg = path("entree_standard.svg")
    code, j = run("rose", "svg", stdin_svg, "--preset", "-")
    check("--preset - : code 2, entree standard refusee",
          code == 2 and not os.path.exists(stdin_svg) and "entree standard non admise" in c.stderr,
          "code %s, fichier %s, %r" % (code, os.path.exists(stdin_svg), c.stderr.splitlines()[:1]))

    # 20. Prereglage en Latin-1 (octet 0xE9 dans une source, l. 6) : refus du chargeur nomme
    #     avec sa ligne, code 2, aucun fichier.
    latin1 = path("latin1.params")
    with open(latin1, "wb") as f:
        f.write(text.replace(b"raisonne,", b"raisonn\xe9,", 1))
    latin1_svg = path("latin1.svg")
    code, j = run("rose", "svg", latin1_svg, "--preset", latin1)
    check("prereglage en UTF-8 invalide : code 2, ligne nommee",
          code == 2 and not os.path.exists(latin1_svg) and "l. 6 : UTF-8 invalide" in c.stderr,
          "code %s, fichier %s, %r" % (code, os.path.exists(latin1_svg), c.stderr.splitlines()[:1]))

    # 21. Ecoincons dont les tetes dilatees se rejoignent sur le cercle rayon_exterieur, a
    #     rose::kOffsetTolerance pres : code 0, chute `ecoincons` nommee, aucun ecoincon
    #     (1 + n_int + n_ext trous).
    for n_int, head, column in ((12, "plein_cintre", "0.03126483189867575"), (8, "brisee", "0.06418997433368351")):
        edge_svg = path("ecoincon_sur_cercle_%d.svg" % n_int)
        code, j = run("rose", "svg", edge_svg, "--grammar", "rose-zones/v2", "--param", "fond=decale",
                      "--param", "ecoincons=ajoures", "--param", "n_int=%d" % n_int, "--param", "n_ext=%d" % (2 * n_int),
                      "--param", "tete=" + head, "--param", "colonnette=" + column)
        entries = ((j or {}).get("rose_report") or {}).get("entries") or []
        dropped = [e for e in entries if e.get("code") == "feature_dropped" and e.get("parameter") == "ecoincons"]
        stone = subpaths(edge_svg, "pierre") if code == 0 and os.path.exists(edge_svg) else None
        holes = 1 + 3 * n_int
        check("ecoincons joints sur le cercle (n_int = %d, %s) : code 0, chute nommee, %d trous" % (n_int, head, holes),
              code == 0 and len(entries) == 1 and len(dropped) == 1 and stone == holes + 1,
              "code %s, entrees %s, sous-chemins pierre %s" % (code, [e.get("message") for e in entries], stone))


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
    sys.stderr.reconfigure(encoding="utf-8", errors="backslashreplace")

    parser = argparse.ArgumentParser(description="Controle des commandes de rose de cgarchi-cli.")
    parser.add_argument("exe", help="chemin de cgarchi-cli (ou cgarchi-cli.exe)")
    parser.add_argument("--timeout", type=float, default=120.0, help="delai maximal d'un appel de la CLI, en secondes (defaut : 120)")
    args = parser.parse_args()
    if not args.timeout > 0:
        parser.error("--timeout doit etre positif")
    exe = os.path.abspath(args.exe)
    if not os.path.isfile(exe):
        parser.error("executable introuvable : " + exe)
    if not ZONES_GRAMMAR.is_file():
        parser.error("grammaire introuvable : " + str(ZONES_GRAMMAR))
    if not PARIS_PRESET.is_file():
        parser.error("prereglage introuvable : " + str(PARIS_PRESET))

    with tempfile.TemporaryDirectory(prefix="cgarchi_cli_rose_") as out_dir:
        checks = Checks(exe, out_dir, args.timeout)
        run_checks(checks)
    passed = sum(checks.results)
    print(passed, "verts sur", len(checks.results))
    return 0 if passed == len(checks.results) else 1


if __name__ == "__main__":
    sys.exit(main())
