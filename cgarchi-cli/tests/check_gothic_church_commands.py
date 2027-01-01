#!/usr/bin/env python3
"""Commande `grammar` de cgarchi-cli sur la grammaire de l'eglise gothique.

    python cgarchi-cli/tests/check_gothic_church_commands.py <cgarchi-cli> [--timeout <s>]

`grammar gothic-church/v2` ecrit en un appel un GLB, un STL et un 3MF, avec le nombre de
pieces attendu, une primitive par matiere et l'encombrement connu, aux defauts, pour la nef
elancee et pour les prereglages de Soissons, de Longpont et de la facade de Braisne ; `charpente=non` retire le bois et lui seul ; `lancettes` change le compte des remplages, `vitrages=oui` ajoute verre et fer ; `materiaux=non` rend le modele uni ; un refus de la grammaire rend sa categorie et
son sujet (code 1), comme un relief demande a l'export (code 1), et `--view element` est refusee
(code 2), sans fichier. Le STL et le 3MF sont la piece imprimee : sans vitrages ni charpente, voutains et toit de la nef
epaissis au 1/200, chaque ecart sous `print.notes` ; le GLB garde le modele demande. Le nombre de faces n'est pas compare a une valeur ecrite ici. Les
fichiers sont ecrits dans un repertoire temporaire supprime a la fin. Sortie : une ligne
VERT/ROUGE par controle, puis le compte. Code de sortie : 0 si tout est vert, 1 sinon.
Bibliotheque standard seule.
"""

import argparse
import json
import os
import struct
import subprocess
import sys
import tempfile
import zipfile

GRAMMAR = "gothic-church/v2"
MATTERS = ["ardoise", "bois", "dallage", "enduit", "moellon", "pierre_taillee"]
STONES = ["Ardoise", "Dallage", "Enduit", "Moellon", "Pierre taillée"]   # de la piece imprimee
SLENDER = ("elancement=2.5", "travee=0.583", "basCote=0.583", "chapiteau=0.25", "triforium=0.42", "teteArc=0.31", "teteRampant=0.51")
SOISSONS = ("largeur=12.5", "elancement=2.368", "basCote=0.455", "brisureArcades=0.78", "chapiteau=0.3", "triforium=0.455", "appui=0.605", "glacis=1.7", "arase=1.065",
            "piles=colonnette", "lancettes=2", "contrefort=2.3", "teteArc=0.59", "teteRampant=0.94", "batteries=2", "rampant=0.7", "culee=0.82")
LONGPONT = ("largeur=13.4", "elancement=2.0075", "travee=0.445", "brisureArcades=0.93", "chapiteau=0.32", "triforium=0.485", "arase=1.035", "piles=ronde", "lancettes=2",
            "contrefort=3", "teteArc=0.77", "teteRampant=1.01", "batteries=2", "teteArcBas=0.29", "teteRampantBas=0.55", "rampant=0.51", "culee=0.648", "bombement=0")
BRAISNE = ("largeur=10", "elancement=1.78", "travee=0.55", "basCote=0.55", "brisureArcades=0.77", "chapiteau=0.26", "triforium=0.485", "appui=0.68", "arase=1.04", "piles=ronde",
           "facade=pignon", "lancettes=1", "teteArc=0.6", "teteRampant=0.9", "rampant=0.68", "comble=1.43", "bombement=0.03")


def timbers_of(bays: int, rafters: int = 10) -> int:
    """Pieces de la charpente pour `bays` travees de 6 a 7,2 m, a deux faux entraits ; `rafters` : chevrons d'un appentis par travee."""
    trusses = 2 * bays
    nave = (trusses + 1 + 4 * trusses + 3) * 10 + 11 + 2 * trusses   # fermes et chevrons-fermes, sablieres et sous-faite, croix
    hip = 5 * 5 + 10 * 3 + 5   # demi-fermes, chevrons, enrayure
    aisle = bays * (6 + 2 + rafters) + 1 - 2   # demi-fermes, cours de rive, chevrons, panne ; deux chevrons pris dans les murs de bout
    return nave + hip + 2 * aisle


def pieces_of(bays: int) -> int:
    """Nombre de pieces pour `bays` travees, sans la charpente."""
    lines = bays + 1
    works = 40 + 2 * bays + 6 * lines   # sol, murs, facade et ses trois tablettes, abside, corniches a trois dalles, toits ; rouleaux ; culees, arcs-boutants, piles hautes
    sills = 2 * bays + 5   # appuis en pente des fenetres hautes
    piers = 2 * (7 * (lines - 2) + 6 * 2)   # base, noyau, 4 colonnes, tailloir ; une colonne de moins aux deux bouts
    shafts = 2 * 7 * lines + 2 * 6 * bays + 4 * 6   # faisceaux de la nef, des bas-cotes, de l'abside
    courses = 2 * bays + 10 + 9 + 2 + 2 + 4 * lines   # arcatures, bandeaux, larmiers, corniches, filets, colliers
    vaults = 16 * 3 * bays + 25   # nervures, voutains, sommiers et clef : une travee de nef ou de bas-cote ; l'abside
    tracery = 3 * (2 * bays + 6) + 2 * bays + 9   # quatre lancettes, un ordre puis un par grande lancette : nef, abside, facade ; deux lancettes : bas-cotes, leurs bouts, abside
    return works + sills + piers + shafts + courses + vaults + tracery


# parametres -> pieces.
PIECES = {(): pieces_of(7) + timbers_of(7), SLENDER: pieces_of(7) + timbers_of(7, 12),
          # deux lancettes, 16 arcs-boutants de plus ; colonnes des 12 piles et des 4 demi-piles ; aucun second chevron pris dans les murs de bout
          SOISSONS: pieces_of(7) + timbers_of(7) - 2 * 20 + 16 - 3 * 12 - 2 * 4 + 2,
          LONGPONT: pieces_of(7) + timbers_of(7) - 2 * 20 + 16 - 4 * 12 - 3 * 4 + 74,   # de meme ; trois faux entraits aux 74 fermes et chevrons-fermes
          BRAISNE: pieces_of(7) + timbers_of(7) - 158,   # compte : facade ouvragee, mais ni remplages, ni premiers arcs-boutants, ni charpente de bas-cote a la premiere travee
          ("travees=3",): pieces_of(3) + timbers_of(3),
          ("travees=9", "segments=64"): pieces_of(9) + timbers_of(9),
          ("lancettes=2",): pieces_of(7) + timbers_of(7) - 2 * 20,   # 20 fenetres hautes, un ordre au lieu de deux
          ("lancettes=4",): pieces_of(7) + timbers_of(7) + 2 * 19}   # 19 fenetres basses, deux ordres ; les 4 des bouts, trop etroites, en gardent un
GLAZING = 43 + 347   # un panneau par fenetre, et leurs barlotieres, aux defauts
# Encombrement, en metres : d'un bord a l'autre du sol, du dessous du sol au faite de la tablette du pignon.
BOUNDS = {(): ([-1.4, -15.0, -0.4], [53.064, 15.0, 37.175])}
# parametres refuses -> sujet.
REFUSALS = {("triforium=0.45",): "triforium", ("largeur=10.179", "brisureArcades=0.98"): "chapiteau", ("appui=0.62",): "appui",
            ("teteRampant=0.65",): "teteRampant", ("culee=0.7",): "contrefort", ("elancement=1.5",): "chapiteau", ("triforium=0.57",): "appui", ("arase=1.03",): "arase",
            ("lancettes=3",): "lancettes"}


def run(exe: str, timeout: float, params: tuple[str, ...], files: dict[str, str], extra: tuple[str, ...] = ()) -> tuple[int, dict]:
    args = [exe, "grammar", GRAMMAR]
    for p in params:
        args += ["--param", p]
    for option, path in files.items():
        args += ["--" + option, path]
    done = subprocess.run(args + list(extra), capture_output=True, stdin=subprocess.DEVNULL, timeout=timeout)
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
    return sorted(doc["materials"][p["material"]].get("name", "") for p in primitives(doc) if "material" in p)


def stl_extent(path: str) -> tuple[int, list[float]]:
    """Triangles et cotes d'un STL binaire, en unites du fichier."""
    with open(path, "rb") as f:
        data = f.read()
    count = struct.unpack("<I", data[80:84])[0]
    if len(data) != 84 + 50 * count:
        return -1, []
    points = [v for t in range(count) for v in struct.iter_unpack("<3f", data[84 + 50 * t + 12:84 + 50 * t + 48])]
    return count, [max(p[k] for p in points) - min(p[k] for p in points) for k in range(3)]


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
    parser = argparse.ArgumentParser(description="Controle de la commande grammar de cgarchi-cli sur l'eglise gothique.")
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

    with tempfile.TemporaryDirectory(prefix="cgarchi_cli_gothique_") as out:
        def paths(name: str) -> dict[str, str]:
            return {option: os.path.join(out, name + "." + option) for option in ("glb", "stl", "3mf")}

        def written(files: dict[str, str]) -> list[str]:
            return [option for option, path in files.items() if os.path.exists(path)]

        for i, (params, pieces) in enumerate(PIECES.items()):
            files = paths("ok%d" % i)
            code, j = run(exe, args.timeout, params, files, ("--print-scale", "100"))
            doc = document(files["glb"])
            check("%s %s : %d pieces, %d matieres" % (GRAMMAR, " ".join(params), pieces, len(MATTERS)),
                  code == 0 and j.get("ok") is True and j.get("grammar") == GRAMMAR and j.get("pieces") == pieces
                  and primitive_materials(doc) == MATTERS and written(files) == ["glb", "stl", "3mf"],
                  "code %s, %s pieces, %s faces, %s" % (code, j.get("pieces"), j.get("faces"), primitive_materials(doc)))
            if len(written(files)) != 3:
                continue
            accessors = [doc["accessors"][p["attributes"]["POSITION"]] for p in primitives(doc)]
            low, high = ([f(a[side][k] for a in accessors) / 1000 for k in range(3)] for f, side in ((min, "min"), (max, "max")))
            if params in BOUNDS:
                check("%s : encombrement" % GRAMMAR, all(abs(a - b) < 2e-3 for a, b in zip(low + high, BOUNDS[params][0] + BOUNDS[params][1])), (low, high))
            count, extent = stl_extent(files["stl"])
            check("%s %s : STL au 1/100, piece annoncee" % (GRAMMAR, " ".join(params)),
                  count == j["print"]["faces"] < j.get("faces") and len(j["print"]["notes"]) == 1 and j["print"]["notes"][0].startswith("charpente retiree a toute echelle")
                  and all(abs(e - 10 * (b - a)) < 2e-3 for e, a, b in zip(extent, low, high)), (count, extent))
            with zipfile.ZipFile(files["3mf"]) as z:
                model = z.read("3D/3dmodel.model").decode("utf-8")
            labels = sorted(m["label"] for m in j["3mf"]["matters"])
            check("%s %s : 3MF, une couleur et un objet par matiere" % (GRAMMAR, " ".join(params)),
                  labels == STONES and model.count("<object ") >= len(STONES) and all(label in model for label in STONES), labels)

        files = {"glb": os.path.join(out, "uni.glb")}
        code, j = run(exe, args.timeout, ("materiaux=non",), files)
        names = primitive_materials(document(files["glb"]))
        check("%s materiaux=non : une primitive sans matiere" % GRAMMAR,
              code == 0 and j.get("pieces") == PIECES[()] and len(primitives(document(files["glb"]))) == 1 and not set(names) & set(MATTERS),
              "code %s, %s" % (code, names))

        files = paths("sans_charpente")
        code, j = run(exe, args.timeout, ("charpente=non",), files)
        names = primitive_materials(document(files["glb"]))
        without = [m for m in MATTERS if m != "bois"]
        check("%s charpente=non : %d pieces, sans bois" % (GRAMMAR, pieces_of(7)),
              code == 0 and j.get("pieces") == pieces_of(7) and names == without and sorted(m["label"] for m in j["3mf"]["matters"]) == STONES and j["print"]["notes"] == []
              and written(files) == ["glb", "stl", "3mf"], "code %s, %s pieces, %s" % (code, j.get("pieces"), names))

        files = paths("vitre")
        code, j = run(exe, args.timeout, ("vitrages=oui",), files)
        names = primitive_materials(document(files["glb"]))
        check("%s vitrages=oui : %d pieces, verre et fer en plus" % (GRAMMAR, PIECES[()] + GLAZING),
              code == 0 and j.get("pieces") == PIECES[()] + GLAZING and names == sorted(MATTERS + ["fer", "verre"])
              and sorted(m["label"] for m in j["3mf"]["matters"]) == STONES and j["print"]["pieces"] == pieces_of(7)
              and len(j["print"]["notes"]) == 2 and "vitrages et barlotieres retires" in j["print"]["notes"][0] and written(files) == ["glb", "stl", "3mf"],
              "code %s, %s pieces, %s, %s" % (code, j.get("pieces"), names, j.get("print")))

        files = paths("petit")
        code, j = run(exe, args.timeout, (), files, ("--print-scale", "200"))
        names, notes = primitive_materials(document(files["glb"])), j.get("print", {}).get("notes", [])
        count, extent = stl_extent(files["stl"]) if os.path.exists(files["stl"]) else (-1, [])
        size = [5 * (b - a) for a, b in zip(*BOUNDS[()])]
        check("%s au 1/200 : voutains et toit epaissis, GLB entier" % GRAMMAR,
              code == 0 and j["pieces"] == PIECES[()] and names == MATTERS and j["print"]["pieces"] == pieces_of(7) and count == j["print"]["faces"] < j["faces"]
              and "Bois" not in [m["label"] for m in j["3mf"]["matters"]] and [n.split(" ")[0] for n in notes] == ["charpente", "voutains", "toit", "voutains"]
              and notes[3].endswith("mm au plus mince, entre deux facettes")
              and all(abs(e - s) < 2e-2 for e, s in zip(extent, size)), "code %s, %s, %s triangles, %s" % (code, notes, count, extent))
        files = paths("epais")
        code, j = run(exe, args.timeout, ("voutain=0.1", "triforium=0.4715"), files, ("--print-scale", "200"))
        check("%s au 1/200, voutain qui ne tient plus : refuse avec sa cause" % GRAMMAR,
              code == 1 and j.get("subject") == "triforium" and "une fois les voutains epaissis" in j.get("error", "") and not written(files), "code %s, %s" % (code, j.get("error")))

        for i, (params, subject) in enumerate(REFUSALS.items()):
            files = paths("refus%d" % i)
            code, j = run(exe, args.timeout, params, files)
            check("%s %s : contrainte (%s)" % (GRAMMAR, " ".join(params), subject),
                  code == 1 and j.get("ok") is False and j.get("category") == "contrainte" and j.get("subject") == subject
                  and not written(files), "code %s, %s" % (code, j.get("error")))

        for relief in ("tuiles", "pierres", "tout"):
            files = paths("relief_" + relief)
            code, j = run(exe, args.timeout, (), files, ("--print-relief", relief))
            check("%s --print-relief %s : refuse" % (GRAMMAR, relief), code == 1 and j.get("ok") is False and not written(files),
                  "code %s, %s" % (code, j.get("error")))

        files = paths("element")
        code, j = run(exe, args.timeout, (), files, ("--view", "element"))
        check("%s --view element : refusee" % GRAMMAR,
              code == 2 and "n'a pas de vue par element" in j.get("stderr", "") and not written(files), "code %s, %s" % (code, j))
    print(sum(results), "verts sur", len(results))
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
