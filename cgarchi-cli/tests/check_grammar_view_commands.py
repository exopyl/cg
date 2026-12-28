#!/usr/bin/env python3
"""Option `--view` de la commande `grammar` de cgarchi-cli : vue, legende et GLB ecrit.

    python cgarchi-cli/tests/check_grammar_view_commands.py <cgarchi-cli> [--reference <cgarchi-cli>] [--timeout <s>]

Critere de l'etape G2 de src/cgarchi/docs/monument_materials_feasibility.md
(par. 9). Le GLB est relu ici, octet par octet, par le lecteur de
check_monument_commands.py : une primitive et un materiau par classe de la
legende, nomme par sa cle, a sa couleur et avec ses faces ; memes octets de
positions que sans vue. Le releve est d'abord mis a l'epreuve sur des GLB
alteres, qu'il doit refuser. `--view none` rend les octets de la commande sans
`--view`, pour les six grammaires embarquees ; avec --reference, un cgarchi-cli
anterieur a l'option, ces octets sont aussi compares aux siens, et sans elle la
sortie dit que ces controles ne sont pas faits. Fichiers dans un repertoire
temporaire supprime a la fin. Sortie : une ligne VERT/ROUGE par controle, puis
le compte. Code de sortie : 0 si tout est vert, 1 sinon, 2 sur ligne de commande
invalide.
Bibliotheque standard seule.
"""

import argparse
import os
import sys
import tempfile

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from check_monument_commands import Checks, Glb, alterations, mismatches, moved, position_gaps, sha256  # noqa: E402

MESH = ("sortie=maillage",)

# (grammaire, parametres) -> pieces, puis (classe, pieces, faces) dans l'ordre de la legende.
VIEWS = {
    ("doric-temple/v2", ()): (337, [
        ("element:krepis", 6, 72), ("element:colonne", 38, 1121760), ("element:murs-antes", 9, 172),
        ("element:entablement", 1, 192), ("element:triglyphe", 68, 5184), ("element:regula-mutule", 208, 96992),
        ("element:architraves-interieures", 2, 24), ("element:frise-cella", 2, 24), ("element:fronton", 3, 216)]),
    ("doric-temple/v2", ("cella=aucune",)): (318, [
        ("element:krepis", 4, 48), ("element:colonne", 34, 1003680), ("element:entablement", 1, 192),
        ("element:triglyphe", 68, 5184), ("element:regula-mutule", 208, 96992), ("element:fronton", 3, 216)]),
    ("colonne-cinq-ordres/v2", MESH): (1, [("element:corps-tourne", 1, 6712)]),
    ("colonne-cinq-ordres/v2", MESH + ("ordre=ionique",)): (2, [
        ("element:corps-tourne", 1, 12864), ("element:volutes", 1, 4440)]),
    ("colonne-cinq-ordres/v2", MESH + ("ordre=corinthien", "ornements=leger")): (2, [
        ("element:corps-tourne", 1, 16408), ("element:acanthe", 1, 82528)]),
    ("rose-roue/v2", MESH): (1, [("element:pierre", 1, 2304)]),
    ("rose-zones/v2", MESH): (1, [("element:pierre", 1, 8880)]),
}

# Cas de `--view none` : ceux de la vue, et les grammaires qui posent leurs propres matieres.
PLAIN = list(VIEWS) + [("tholos/v2", ()), ("tholos/v2", ("materiaux=oui",)), ("romanesque-church/v2", ()),
                       ("romanesque-church/v2", ("materiaux=non",))]

# Sans `sortie=maillage`, la derivation n'emet aucune piece.
EMPTY = ("colonne-cinq-ordres/v2", "rose-roue/v2", "rose-zones/v2")

# Une colonne, puis une seconde ou un tambour de tholos, dont la piece n'a pas de classe.
MIXED = """grammar melange/v2
uses colonne
uses tholos
param tambour int 0..1 = 0
axiom A
A --> {
    colonne.ordre("vignole", "toscan") -> od
    colonne.depart(od, "denticules", "segment60") {
        piedestal = 0 1
        entablement = 0 1
        enveloppe = 0 1
        segments_courbe = 6 1
        segments_fut = 24 1
        volutes_ioniques = 0 1
        conges = 1 1
        elancement = 1 ratio
        entasis = 1 1
        cannelures = 0 1
        echantillons_cannelure = 0 1
        anneaux_tete = 2 1
    } -> p0
    colonne.bloc(p0, "base", "module") -> p1
    colonne.bloc(p1, "base", "hors_module") -> p2
    colonne.fut(p2, p1.haut) -> p3
    colonne.bloc(p3, "fut_haut", "tous") -> p4
    colonne.bloc(p4, "chapiteau", "tous") -> p5
    colonne.tour(p5) {
        module = 1 m
        segments_radiaux = 48 1
    }
    Suite
}
Suite : tambour == 0 --> colonne.tour(p5) {
    module = 1 m
    segments_radiaux = 48 1
}
Suite --> {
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


def params(values: tuple) -> list[str]:
    return [a for v in values for a in ("--param", v)]


def label(grammar: str, values: tuple) -> str:
    return " ".join(("grammar", grammar) + values)


def glb_name(prefix: str, grammar: str, values: tuple) -> str:
    return "_".join((prefix, grammar.replace("/", "-")) + values).replace("=", "-") + ".glb"


def check_none(c: Checks, reference: str | None) -> None:
    """--view none : les octets de la commande sans --view, et ceux de la reference."""
    for grammar, values in PLAIN:
        absent, none = c.path(glb_name("absent", grammar, values)), c.path(glb_name("none", grammar, values))
        code, j, _ = c.run("grammar", grammar, *params(values), "--glb", absent)
        same, k, _ = c.run("grammar", grammar, *params(values), "--glb", none, "--view", "none")
        digest = sha256(none)
        ok = code == 0 and same == 0 and digest and digest == sha256(absent)
        c.check(label(grammar, values) + " : --view none et sans --view, memes octets",
                ok and all(x["view"] == "none" and x["legend"] == [] for x in (j, k)),
                "codes %s et %s, sha256 %s" % (code, same, digest and digest[:16]))
        if reference is None:
            continue
        old = c.path("reference.glb")
        p = c.launch(reference, "grammar", grammar, *params(values), "--glb", old)
        c.check(label(grammar, values) + " --view none : octets de la reference",
                p and p.returncode == 0 and digest and digest == sha256(old), "sha256 %s" % (digest and digest[:16]))
        if os.path.exists(old):
            os.remove(old)
    if reference is None:
        print("NON FAIT : %d comparaisons a une version anterieure (--reference absent)" % len(PLAIN))


def check_matters_kept(c: Checks) -> None:
    """--view none laisse a la tholos et a l'eglise les matieres de leur propre parametre."""
    for grammar, values, count in (("tholos/v2", ("materiaux=oui",), 5), ("romanesque-church/v2", (), None)):
        names = [m.get("name") for m in Glb(c.path(glb_name("none", grammar, values))).doc["materials"]]
        c.check(label(grammar, values) + " --view none : matieres de la grammaire",
                len(names) > 1 and (count is None or len(names) == count) and not any(n.startswith("element:") for n in names),
                "%s" % names)


def check_alterations(c: Checks) -> None:
    """Le releve refuse des GLB fautifs, tires d'un GLB conforme."""
    path = c.path("altere.glb")
    _, j, _ = c.run("grammar", "colonne-cinq-ordres/v2", *params(MESH + ("ordre=ionique",)), "--glb", path, "--view", "element")
    glb = Glb(path)
    found = mismatches(glb.doc, j["legend"], j["faces"])
    c.check("controles negatifs faits sur un GLB conforme", not found, "; ".join(found) or "ok")
    if found:
        return
    for defect, altered in alterations(glb.doc).items():
        found = mismatches(altered, j["legend"], j["faces"])
        c.check("controle negatif, " + defect, found, "; ".join(found) or "aucun ecart releve")
    found = position_gaps(moved(glb), glb)
    c.check("controle negatif, un sommet deplace de 1 mm", found, "; ".join(found) or "aucun ecart releve")


def check_view(c: Checks, grammar: str, values: tuple) -> None:
    """--view element : GLB conforme a la legende, positions de none, classes, pieces et faces attendues."""
    pieces, classes = VIEWS[(grammar, values)]
    path = c.path(glb_name("element", grammar, values))
    code, j, _ = c.run("grammar", grammar, *params(values), "--glb", path, "--view", "element")
    name = label(grammar, values) + " --view element : GLB conforme a la legende"
    if code != 0 or not j or not j.get("ok"):
        c.check(name, False, "code %s, %s" % (code, j))
        return
    glb = Glb(path)
    os.remove(path)
    found = mismatches(glb.doc, j["legend"], j["faces"])
    found += position_gaps(glb, Glb(c.path(glb_name("none", grammar, values))))
    if j["view"] != "element" or j["pieces"] != pieces:
        found.append("vue %s, %s pieces" % (j["view"], j["pieces"]))
    if [(e["class"], e["pieces"], e["faces"]) for e in j["legend"]] != classes:
        found.append("legende %s" % j["legend"])
    if len({e["color"] for e in j["legend"]}) != len(j["legend"]):
        found.append("couleur partagee")
    c.check(name, not found, "%d classes%s" % (len(j["legend"]), "".join("; " + f for f in found)))


def check_views(c: Checks) -> None:
    for grammar, values in VIEWS:
        c.guard(check_view, grammar, values)


def check_empty(c: Checks) -> None:
    """Sans maillage : le meme refus avec et sans vue, code 1, aucun fichier."""
    glb = c.path("vide.glb")
    for grammar in EMPTY:
        for view in ([], ["--view", "none"], ["--view", "element"]):
            code, j, _ = c.run("grammar", grammar, "--glb", glb, *view)
            c.check(" ".join(["grammar", grammar, *view]) + " : maillage vide, code 1",
                    code == 1 and j and j.get("ok") is False and j.get("error") == "maillage vide" and not os.path.exists(glb),
                    "code %s, %s" % (code, j and j.get("error")))


def check_refusals(c: Checks) -> None:
    """Piece sans classe d'element : code 2, grammaire et piece nommees, fichier present intact."""
    source, glb = c.path("melange.grammar"), c.path("refus.glb")
    with open(source, "w", encoding="utf-8", newline="\n") as f:
        f.write(MIXED)
    for grammar, values, name, piece in (
            ("tholos/v2", (), "tholos/v2", "piece 0 de 'tholos.revolution'"),
            ("tholos/v2", ("materiaux=oui",), "tholos/v2", "piece 0 de 'tholos.revolution'"),
            ("romanesque-church/v2", (), "romanesque-church/v2", "piece 0 de 'roman.sol'"),
            ("romanesque-church/v2", ("materiaux=non",), "romanesque-church/v2", "piece 0 de 'roman.sol'"),
            ("romanesque-basilica/v2", (), "romanesque-basilica/v2", "piece 0 de 'roman.sol'"),
            (source, ("tambour=1",), "melange/v2", "piece 1 de 'tholos.revolution'")):
        with open(glb, "wb") as f:
            f.write(b"present")
        code, j, err = c.run("grammar", grammar, *params(values), "--glb", glb, "--view", "element")
        with open(glb, "rb") as f:
            kept = f.read() == b"present"
        first = err.splitlines()[0] if err else ""
        c.check(label(name, values) + " --view element : refus, code 2, fichier intact",
                code == 2 and j is None and kept and "la grammaire %s n'a pas de vue par element" % name in first
                and piece in first, "code %s, %s" % (code, first))
        os.remove(glb)

    code, j, _ = c.run("grammar", source, "--glb", glb, "--view", "element")
    c.check("grammaire de fichier, deux tours : une classe de deux pieces",
            code == 0 and j and j["pieces"] == 2 and [(e["class"], e["pieces"]) for e in j["legend"]] == [("element:corps-tourne", 2)]
            and not mismatches(Glb(glb).doc, j["legend"], j["faces"]),
            "code %s, %s" % (code, j and (j.get("legend") or j.get("error"))))


def check_usage(c: Checks) -> None:
    """Lignes de commande invalides : code 2, motif sur la sortie d'erreur, aucun fichier."""
    glb = c.path("invalide.glb")
    for args, reason in ((["--glb", glb, "--view"], "valeur manquante pour --view"),
                         (["--glb", glb, "--view", "source"], "vue inconnue : source (none|element)"),
                         (["--glb", glb, "--view", ""], "vue inconnue :  (none|element)"),
                         (["--view", "none", "--glb", glb, "--view", "none"], "--view donne deux fois"),
                         (["--view", "none", "--glb", glb, "--view", "element"], "--view donne deux fois"),
                         (["--glb", glb, "--glb", glb, "--view", "element"], "--glb donne deux fois"),
                         (["--view", "element"], "option requise : --glb")):
        code, j, err = c.run("grammar", "rose-roue/v2", *params(MESH), *args)
        c.check("grammar rose-roue/v2 %s : code 2" % " ".join(os.path.basename(a) for a in args),
                code == 2 and j is None and reason in err and "usage:" in err and not os.path.exists(glb),
                "code %s, %s" % (code, err.splitlines()[0] if err else ""))


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
    sys.stderr.reconfigure(encoding="utf-8", errors="backslashreplace")

    parser = argparse.ArgumentParser(description="Controle de l'option --view de la commande grammar de cgarchi-cli.")
    parser.add_argument("exe", help="chemin de cgarchi-cli (ou cgarchi-cli.exe)")
    parser.add_argument("--reference", help="cgarchi-cli anterieur a l'option, reference de --view none")
    parser.add_argument("--timeout", type=float, default=120.0, help="delai maximal d'un appel, en secondes (defaut : 120)")
    args = parser.parse_args()
    if not args.timeout > 0:
        parser.error("--timeout doit etre positif")
    for exe in filter(None, (args.exe, args.reference)):
        if not os.path.isfile(exe):
            parser.error("executable introuvable : " + exe)
    reference = os.path.abspath(args.reference) if args.reference else None

    with tempfile.TemporaryDirectory(prefix="cgarchi_cli_grammar_view_") as out_dir:
        checks = Checks(os.path.abspath(args.exe), None, out_dir, args.timeout)
        checks.guard(check_none, reference)
        for group in (check_matters_kept, check_alterations, check_views, check_empty, check_refusals, check_usage):
            checks.guard(group)
    passed = sum(checks.results)
    print(passed, "verts sur", len(checks.results))
    return 0 if passed == len(checks.results) else 1


if __name__ == "__main__":
    sys.exit(main())
