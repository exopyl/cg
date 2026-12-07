#!/usr/bin/env python3
"""Derivation de temple_parthenon.json depuis le README du Parthenon.

Source : README du Parthenon, tenu hors du depot dans les documents de l'utilisateur
(Architecture/Antique/Parthenon/README.md). Ce module porte les tables du monument
(selecteurs, blocs documentes) ; les regles de lecture, le rendu et les modes
--write et --check sont ceux du moteur, monument_from_readme.py, dont la
documentation fait foi. Blocs documentes : krepis, peristyle, colonnes, entablement, fronton,
raffinements, cella generalisee (cellaPlan) et porches prostyles (prostylePorches), dont la frise
continue de la cella (prostylePorches.frieze, section 7.4, registre PA-30 a PA-33), et colonnade
du naos (naosColonnade, sections 7.3 et 7.4, registre PA-35 a PA-41), et plafonds des ptera est
et ouest (ceilings.pteronEastWest, section 7.3, registre PA-44 a PA-51) et nord et sud (ceilings.pteronFlanks,
section 7.3, registre PA-52 a PA-56), et plafonds des porches (ceilings.porches, section 7.3, registre PA-46, PA-47,
PA-57 a PA-60), et sima rampante (roof.sima, section 9, registre PA-61 a PA-63) et couverture (roof.tiles,
section 9, registre PA-64 a PA-67) et egout (roof.eaves, section 9, registre PA-73 a PA-75) ; controles
de la krepis et du peristyle ; les controles de l'entablement, du fronton et des
raffinements sont absents (mode partiel, registre MO-P2). Raffinements : fleches communes des
facades et des flancs retenues par le README (D11), inclinaison sur la colonne entiere, en pieds
de [P] (registre RF13). Cella et porches : sections 7.1, 7.2 et 7.4 du README (decision P6-15),
est = avant, ouest = arriere ; la cella ne prend aucun raffinement (registre PA-14).

Les cotes de Penrose ([P]) sont lues en pieds anglais decimaux, entre parentheses
apres le metre de conversion (regle R2), celles de la colonne et de l'entablement
comprises, deduites de [P] ou non (registre PA-3) ; le debord du stylobate, en
metres, est deduit de la pl. IV de [P], et les entraxes d'angle en sont deduits
(decisions D1 et D4 du README). Valeurs en metres : profondeur des cannelures de [Z]
(D3), hauteur et profondeur de la rainure de [Or] (D27) ; a l'entablement, toute
valeur sans pieds entre parentheses ([Or], [W], regula et gouttes), et, par exception,
la largeur du triglyphe et la hauteur de son chapiteau, que la conversion compare a
des valeurs de [Or] en metres (registre PA-11) ; au fronton, la saillie de la corniche
rampante lue dans [Or] (registre PA-12 (1')), la suite de ses hauteurs et son polygone ; a la
cella, les girons des degres aux facades, les portes, les antes, les entraxes et l'axe des
porches, le diametre superieur ([Z]), l'abaque, le chapiteau et l'architrave des porches,
l'assise des murs longs, la frise et le thranos de la cella, lus en metres au README ; en pieds
de [P] : hauteurs des degres, giron des flancs, ptera, murs, salle donnee, diametre inferieur
et hauteur des colonnes des porches (PA-3). Colonnade du naos : diametre inferieur de l'etage
inferieur et entraxe moyen des flancs en pieds de [P] ; le reste en metres (entraxes d'extremite,
du retour et elevation de [Or], ecart des flancs deduit de [P], conventions P8-5, P8-7, P8-8).
Plafonds des ptera : en metres ([F], [K], [Or] et conventions PA-44 a PA-51) ; la longueur des blocs et le niveau du
dessous des poutres sont des controles, absents du document (registre PA-50, PA-51).

Usage :
    python -I temple_parthenon_from_readme.py --readme <README.md> --write [--out <json>]
    python -I temple_parthenon_from_readme.py --readme <README.md> --check [--out <json>]
"""

from __future__ import annotations

import sys
from pathlib import Path

# python -I n'ajoute pas le repertoire du script au chemin d'import : le moteur, voisin, y est mis explicitement.
sys.path.insert(0, str(Path(__file__).resolve().parent))

from monument_from_readme import (
    NUM,
    RATIO,
    TIMES,
    AxesSelector,
    PolygonSelector,
    ResultSelector,
    RowSelector,
    SeriesSelector,
    main,
)

MONUMENT = "temple-parthenon"
DOCUMENT = "Architecture/Antique/Parthenon/README.md"
DERIVED_BY = "src/cgarchi/data/temple_parthenon_from_readme.py"
DEFAULT_OUT = Path(__file__).resolve().with_name("temple_parthenon.json")

# Cote de [P] en pieds decimaux, entre parentheses dans la cellule de valeur.
FEET = rf"\({NUM} ft"
# Metre de conversion en gras, puis la cote de [P] en pieds entre parentheses : « **0,269 m** (0,881 ft) ».
METRE_FEET = rf"\*\*\d+,\d+ m\*\* \({NUM} ft\)"
# Valeur metrique en gras, sans cote en pieds de [P] : [Z], [Or].
METRE = rf"\*\*{NUM} m\*\*"


def feet(keys: tuple[str, ...], section: str, label: str, status: str, sources: tuple[str, ...],
         exact: bool = False) -> RowSelector:
    return RowSelector(keys, section, label, FEET, "ft", status, sources, anchored=False, exact=exact)


# Lignes du README qui portent plusieurs cles de l'entablement.
AXIS = "Saillies depuis l'axe des colonnes"
GUTTAE = "— gouttes des regulae, retenues (D17)"
FILLET = "— filet sous le bec-de-corbin, selon [W]"
CORNICE = "— larmier et lèvre : un seul membre (D32)"
CAPITAL = "Chapiteau du triglyphe : partage, selon [Or]"
REGULA_GUTTAE = "Gouttes des regulae : nombre, pas, largeur, selon [W]"
MUTULE_GUTTAE = "Gouttes des mutules, selon [Or]"
MUTULES = "Mutules : épaisseur, profondeur, pente, selon [Or]"
# Ligne du README qui porte la suite et le polygone de la corniche rampante.
MEMBERS = "Corniche rampante : membres et section"


def entablature(key: str, section: str, label: str, pattern: str, unit: str, status: str,
                sources: tuple[str, ...], status_label: str = "", anchored: bool = False,
                exact: bool = False) -> RowSelector:
    return RowSelector(("entablature." + key,), section, label, pattern, unit, status, sources, anchored=anchored,
                       status_label=status_label, exact=exact)


def ceiling_rows() -> tuple[RowSelector, ...]:
    """Plafonds des ptera est et ouest, section 7.3 (registre PA-44 a PA-51) : est = avant."""
    p = "ceilings.pteronEastWest."
    beams = "Poutres du ptéron ouest : section retenue"
    slabs = "Dalles du ptéron ouest : dimensions retenues"
    grid = "Caissons des ptéra est et ouest : grille retenue"
    count = r"\*\*(\d+)\*\* "

    def row(key, label, pattern, status, sources, unit="m", **kw):
        return RowSelector((p + key,), "7.3", label, pattern, unit, status, sources, **kw)

    return (
        row("eastBeamCount", "Plafond du ptéron est, selon [K]", count + "poutres", "lu", ("K",), "1"),
        row("westBeamCount", "Plafond du ptéron ouest : poutres, selon [F]", count + "poutres", "lu", ("F",), "1"),
        row("beamSpacing", "Plafond du ptéron ouest : pas des poutres, selon [F]", METRE, "mesuré", ("F",)),
        row("beamWidth", beams, rf"largeur {METRE}", "lu", ("F",)),
        row("beamHeight", beams, rf"hauteur {METRE}", "lu", ("F",), anchored=False),
        row("beamLength", "Poutres des ptéra est et ouest : longueur retenue", METRE, "convention", ("F",)),
        row("blockWidth", "Blocs intermédiaires du ptéron : largeur", METRE, "lu", ("F",)),
        row("blockHeight", "Blocs intermédiaires du ptéron : hauteur", METRE, "convention", ("F",)),
        row("slabLength", slabs, rf"longueur {METRE}", "lu", ("F",)),
        row("slabOuterWidth", slabs, rf"largeurs {METRE}", "lu", ("F",), anchored=False),
        row("slabMiddleWidth", slabs, rf", {METRE} et", "lu", ("F",), anchored=False),
        row("slabInnerWidth", slabs, rf"et {METRE},", "lu", ("F",), anchored=False),
        row("eastInnerSlabWidth", "Ptéron est : dalle intérieure", METRE, "convention", ("F",)),
        row("slabThickness", "Dalles des ptéra est et ouest : épaisseur", METRE, "convention", ("Or",)),
        row("cofferOpening", grid, rf"ouverture {METRE}", "convention", ("F",)),
        row("cofferFloor", grid, rf"fond {METRE}", "convention", ("F",), anchored=False),
        row("cofferMargin", grid, rf"marge {METRE}", "convention", ("F",), anchored=False),
        row("cofferDepth", "Caissons du ptéron ouest : profondeur retenue", METRE, "lu", ("F",)),
        row("cofferRows", grid, count + "caissons par dalle", "convention", ("F",), "1", anchored=False),
        row("cofferColumns", grid, count + "caissons en travers", "convention", ("F",), "1", anchored=False),
    )


def flank_rows() -> tuple[RowSelector, ...]:
    """Plafonds des ptera nord et sud, section 7.3 (registre PA-52 a PA-56) : ligne [Or] (D39) et conventions."""
    p = "ceilings.pteronFlanks."
    read = "Plafonds des ptéra nord et sud, retenus (D39)"
    count = r"\*\*(\d+)\*\* "

    def row(key, label, pattern, status, unit="m", **kw):
        return RowSelector((p + key,), "7.3", label, pattern, unit, status, ("Or",), **kw)

    return (
        row("slabPitch", read, rf"au pas de {METRE}", "lu", anchored=False),
        row("slabThickness", read, rf"épaisseur {METRE}", "lu", anchored=False),
        row("cofferOpening", read, rf"caissons de {METRE} de côté", "lu", anchored=False),
        row("cofferFloor", read, rf"\(fond {NUM} m\)", "lu", anchored=False),
        row("cofferDepth", read, rf"profonds de {METRE}", "lu", anchored=False),
        row("cofferRows", "Caissons des ptéra nord et sud : grille retenue", count + "caissons par dalle-poutre",
            "convention", "1"),
        row("blockWidth", read, rf"blocs de \d+,\d+ {TIMES} {NUM} m", "lu", anchored=False),
        row("blockHeight", "Ptéra nord et sud : blocs côté mur, retenus", rf"hauteur {METRE}", "convention"),
    )


def porch_rows() -> tuple[RowSelector, ...]:
    """Plafonds des porches, section 7.3 (registre PA-46, PA-47, PA-57 a PA-60) : lignes [Or] et conventions."""
    p = "ceilings.porches."
    place = "Plafonds des porches : poutres, pas et place retenus"
    half = "Plafonds des porches : demi-poutres"
    coffers = "Plafonds des porches : caissons"
    grid = "Plafonds des porches : caissons, grille retenue"
    count = r"\*\*(\d+)\*\* "

    def row(key, label, pattern, status, sources, unit="m", **kw):
        return RowSelector((p + key,), "7.3", label, pattern, unit, status, sources, **kw)

    return (
        row("beamCount", place, count + "poutres au pas", "convention", (), "1"),
        row("beamSpacing", place, rf"au pas de {METRE}", "convention", (), anchored=False),
        row("beamWidth", "Plafonds des porches : poutres, largeur", METRE, "restitution", ("Or",)),
        row("beamHeight", "Plafonds des porches : poutres, hauteur", METRE, "convention", ("Or",)),
        row("halfBeamWidth", half, rf"largeur {METRE}", "lu", ("Or",)),
        row("halfBeamOverhang", half, rf"saillie {METRE}", "lu", ("Or",), anchored=False),
        row("wallBearing", "Plafonds des porches : bouts des poutres, retenus", rf"appui de \*\*1 : {NUM}\*\*",
            "convention", (), RATIO, anchored=False),
        row("slabThickness", "Plafonds des porches : dalles, épaisseur", METRE, "convention", ("Or",)),
        row("slabRib", "Plafonds des porches : dalles, emprise retenue", rf"nervure découverte de {METRE}", "convention",
            (), anchored=False),
        row("cofferOpening", coffers, rf"côté {METRE}", "lu", ("Or",), exact=True),
        row("cofferFloor", grid, rf"fond {METRE}", "convention", ("Or",), anchored=False),
        row("cofferDepth", coffers, rf"profondeur {METRE}", "lu", ("Or",), anchored=False, exact=True),
        row("cofferRows", grid, count + "caissons en travers", "convention", ("Or",), "1"),
        row("cofferColumns", grid, r"et \*\*(\d+)\*\* en long", "convention", ("Or",), "1", anchored=False),
    )


ROWS = (
    RowSelector(("peristyle.frontColumns", "peristyle.flankColumns"), "2.", "Colonnes du péristyle",
                rf"\*\*(\d+) {TIMES} (\d+)\*\*", "1", "lu", ("D",)),
    feet(("krepis.stylobateWidth",), "3.2", "Stylobate, largeur", "lu", ("P",)),
    feet(("krepis.stylobateLength",), "3.2", "Stylobate, longueur", "lu", ("P",)),
    RowSelector(("krepis.stepCount",), "3.2", "Degrés", r"\*\*(\d+)\*\*", "1", "lu", ("P",), exact=True),
    feet(("krepis.stylobateHeight",), "3.2", "Stylobate (degré supérieur) : hauteur", "lu", ("P",)),
    feet(("krepis.secondStepHeight",), "3.2", "Deuxième degré : hauteur", "lu", ("P",)),
    feet(("krepis.thirdStepHeight",), "3.2", "Troisième degré : hauteur", "lu", ("P",)),
    feet(("krepis.secondStepTread",), "3.2", "Giron des degrés, deuxième degré", "lu", ("P",)),
    feet(("krepis.thirdStepTread",), "3.2", "Giron des degrés, troisième degré", "lu", ("P",)),
    RowSelector(("krepis.cornerMargin",), "3.2", "Débord du stylobate au-delà du fût", rf"\*\*{NUM} m\*\*", "m", "déduit",
                ("P",)),
    feet(("krepis.euthynteriaHeight",), "3.2", "Euthyntéria (assise de réglage) : hauteur retenue", "convention", ()),
    feet(("krepis.euthynteriaTread",), "3.2", "Euthyntéria (assise de réglage) : giron", "déduit", ("P",)),
    feet(("peristyle.frontSpacing",), "4.1", "Entraxe courant, façades", "lu", ("P",)),
    feet(("peristyle.flankSpacing",), "4.1", "Entraxe courant, flancs", "lu", ("P",)),
    feet(("peristyle.frontCornerSpacing",), "4.1", "Entraxe d'angle, façades", "déduit", ("P",)),
    feet(("peristyle.flankCornerSpacing",), "4.1", "Entraxe d'angle, flancs", "déduit", ("P",)),
    # Colonnes (lot P2a du plan 4). Une seule hauteur, celle des angles ; la colonne d'angle ne differe que par son
    # diametre inferieur (registre PA-8). Demi-abaque : demi-largeur retenue de la ligne de largeur (PA-9).
    feet(("columns.lowerDiameter",), "4.1", "Diamètre inférieur D", "lu", ("P",)),
    feet(("columns.cornerLowerDiameter",), "4.1", "Diamètre des colonnes d'angle", "lu", ("P",)),
    feet(("columns.height",), "4.1", "Hauteur des colonnes", "lu", ("P",)),
    RowSelector(("columns.upperDiameter",), "5.", "Diamètre supérieur", FEET, "ft", "lu", ("P",), anchored=False,
                exact=True),
    RowSelector(("columns.fluteCount",), "5.", "Cannelures", r"\*\*(\d+)\*\*,", "1", "lu", ("P",), exact=True),
    RowSelector(("columns.fluteDepth",), "5.", "Profondeur des cannelures au pied, selon [Z]", METRE, "m", "lu",
                ("Z",)),
    RowSelector(("columns.entasisSagitta",), "5.", "Entasis : flèche", rf"{METRE_FEET} à", "ft", "lu", ("P",)),
    RowSelector(("columns.entasisHeight",), "5.", "Entasis : flèche", rf"à {METRE_FEET}", "ft", "lu", ("P",),
                anchored=False),
    feet(("columns.abacusHeight",), "5.", "Abaque : hauteur", "lu", ("P",)),
    RowSelector(("columns.abacusHalfWidth",), "5.", "Abaque : largeur", rf"demi-largeur retenue : {METRE_FEET}", "ft",
                "déduit", ("P",), anchored=False, status_label="demi-largeur retenue"),
    RowSelector(("columns.echinusHeight",), "5.1", "Échine : hauteur", METRE_FEET, "ft", "déduit", ("P",)),
    RowSelector(("columns.echinusJunctionDepth",), "5.1", "Échine dans le modèle", rf"jonction à {METRE_FEET}", "ft",
                "convention", (), anchored=False),
    RowSelector(("columns.echinusJunctionRetreat",), "5.1", "Échine dans le modèle", rf"{METRE_FEET} de retrait",
                "ft", "convention", (), anchored=False),
    RowSelector(("columns.echinusTopRetreat",), "5.1", "Échine : retrait au lit", METRE_FEET, "ft", "déduit", ()),
    RowSelector(("columns.echinusLipRadius",), "5.1", "Échine dans le modèle", rf"lèvre de rayon {METRE_FEET}", "ft",
                "convention", (), anchored=False),
    RowSelector(("columns.annuletCount",), "5.1", "Annelets : nombre", r"\*\*(\d+)\*\*", "1", "mesuré", ("P",),
                exact=True),
    RowSelector(("columns.annuletsHeight",), "5.1", "Annelets : hauteur", METRE_FEET, "ft", "déduit", ()),
    RowSelector(("columns.annuletsTopRetreat",), "5.1", "Annelets : retraits", rf"{METRE_FEET} en haut", "ft",
                "déduit", ()),
    RowSelector(("columns.annuletsBottomRetreat",), "5.1", "Annelets : retraits", rf"→ {METRE_FEET}", "ft", "déduit",
                (), anchored=False),
    RowSelector(("columns.hypotrachelionHeight",), "5.1", "Gorgerin (hypotrachélion) : hauteur", METRE_FEET, "ft",
                "déduit", ()),
    RowSelector(("columns.grooveHeight",), "5.1", "Rainure au pied du chapiteau, retenue", rf"hauteur {METRE}", "m",
                "lu", ("Or", "P"), anchored=False, status_label="hauteur"),
    RowSelector(("columns.grooveDepth",), "5.1", "Rainure au pied du chapiteau, retenue", rf"profondeur {METRE}", "m",
                "mesuré", ("Or",), anchored=False, status_label="profondeur"),
    # Entablement (lot P3 du plan 4). Hauteurs : face sous les gouttes (3,665 ft), regula, gouttes et tenia font
    # l'architrave ; corniche partagee en levre, larmier et filet pris dans les 1,223 ft de [P], de meme saillie.
    feet(("entablature.architraveHeight",), "6.1", "Architrave", "lu", ("P",), exact=True),
    feet(("entablature.taeniaHeight",), "6.1", "— ténia (bandeau de l'architrave)", "lu", ("P",)),
    feet(("entablature.regulaHeight",), "6.1", "— regula, retenue (D17)", "lu", ("P", "W")),
    entablature("guttaeHeight", "6.1", GUTTAE, rf"^{METRE_FEET}", "ft", "lu", ("P", "W")),
    entablature("architraveFaceHeight", "6.1", GUTTAE, rf"sous les gouttes : {METRE_FEET}", "ft", "lu", ("P",),
                status_label="face sous les gouttes"),
    feet(("entablature.friezeHeight",), "6.1", "Frise", "lu", ("P",), exact=True),
    entablature("triglyphCapitalHeight", "6.1", "— chapiteau du triglyphe", METRE, "m", "lu", ("P",), anchored=True,
                exact=True),
    feet(("entablature.corniceHeight",), "6.1", "Corniche horizontale", "lu", ("P",)),
    feet(("entablature.mutulePlateHeight",), "6.2", "Plaque des mutules (reste sous la lèvre)", "convention",
         ("P", "W")),
    entablature("dripHeight", "6.1", CORNICE, rf"lèvre retenue : {METRE_FEET}", "ft", "convention", ("Or",),
                status_label="lèvre retenue"),
    entablature("coronaHeight", "6.1", CORNICE, rf"larmier retenu : {METRE_FEET}", "ft", "déduit", ("P",),
                status_label="larmier retenu"),
    entablature("filletHeight", "6.1", FILLET, rf"^{METRE_FEET}", "ft", "mesuré", ("W",)),
    feet(("entablature.crownHeight",), "6.1", "— bec-de-corbin (couronnement de la corniche)", "mesuré", ("P",)),
    # Saillies depuis la ligne des axes, coupe de la pl. VII de [P].
    entablature("architraveTopProjection", "6.2", AXIS, rf"architrave {METRE_FEET} en haut", "ft", "déduit", ("P",)),
    entablature("architraveFootProjection", "6.2", AXIS, rf"{METRE_FEET} en bas ; ténia", "ft", "déduit", ("P",)),
    entablature("taeniaProjection", "6.2", AXIS, rf"ténia {METRE_FEET}", "ft", "déduit", ("P",)),
    entablature("triglyphFace", "6.2", AXIS, rf"face retenue, verticale : {METRE_FEET}", "ft", "déduit", ("P",),
                status_label="face retenue"),
    # Chapiteau devant la face retenue du debord de la tete de [Or] ; la cote de la pl. VII reste une mesure.
    entablature("triglyphCapitalBandProjection", "6.2", AXIS, rf"chapiteau retenu, devant la face : {METRE_FEET}",
                "ft", "déduit", ("P", "Or"), status_label="chapiteau retenu"),
    entablature("triglyphCapitalListelProjection", "6.2", CAPITAL, rf"astragale au nu de la bande : {METRE_FEET}",
                "ft", "convention", ("P", "Or"), status_label="astragale au nu de la bande"),
    entablature("triglyphCapitalListelHeight", "6.2", CAPITAL, rf"astragale perlé {METRE}", "m", "lu", ("Or",)),
    entablature("triglyphCapitalBandHeight", "6.2", CAPITAL, rf"bande {METRE}", "m", "lu", ("Or",), anchored=True),
    entablature("metopeFace", "6.2", "Métope : retrait sur le triglyphe, recalculé (D16)",
                rf"nu retenu : {METRE_FEET}", "ft", "convention", ("P", "Or"), status_label="nu retenu"),
    entablature("mutulePlateProjection", "6.2", "Mutules : retrait de leur face sous la face du larmier, retenu (D33)",
                rf"saillie retenue : {METRE_FEET}", "ft", "déduit", ("P", "Or"), status_label="saillie retenue"),
    entablature("dripProjection", "6.2", "Dessous du larmier (bas de la lèvre) : saillie, selon [Or]",
                rf"saillie retenue : {METRE_FEET}", "ft", "convention", (), status_label="saillie retenue"),
    feet(("entablature.coronaProjection",), "6.2", "Larmier : saillie depuis l'axe des colonnes (D16)", "déduit",
         ("P",)),
    entablature("filletProjection", "6.1", FILLET, rf"saillie retenue : {METRE_FEET}", "ft", "déduit", ("P", "W"),
                status_label="saillie retenue"),
    entablature("crownProjection", "6.2", AXIS, rf"bec-de-corbin {METRE_FEET}", "ft", "déduit", ("P",)),
    entablature("innerFace", "6.2", "Face intérieure de l'entablement", r"non cotée", "m", "manquant", (),
                anchored=True),
    # Triglyphe : largeur en metres (PA-11), division de [Or] en suite R5 (SERIES).
    entablature("triglyphWidth", "6.2", "Triglyphe", METRE, "m", "lu", ("P",), anchored=True, exact=True),
    entablature("metopeWidth", "6.2", "Métopes de la façade est", rf"m, {NUM} ft\)", "ft", "lu", ("P",)),
    entablature("channelDepth", "6.2", "Division du triglyphe, retenue (D30)", rf"profondeur des glyphes {METRE}",
                "m", "lu", ("Or",)),
    # Regulae et leurs gouttes, engagees dans la face de la bande (EN19 revisee) ; diametre de [Or] (0,068 m).
    entablature("regulaProjection", "6.2", AXIS, rf"regula \*\*{NUM} m\*\* =", "m", "déduit", ("P", "Or"),
                status_label="regula"),
    entablature("regulaGuttaCount", "6.1", GUTTAE, r"\*\*(\d+)\*\* par regula", "1", "lu", ("P", "W")),
    entablature("regulaGuttaDiameter", "6.2", REGULA_GUTTAE, rf"Ø au pied retenu : {METRE}", "m", "lu", ("Or",),
                status_label="Ø au pied retenu"),
    entablature("regulaGuttaGap", "6.2", REGULA_GUTTAE, rf"vide retenu : {METRE}", "m", "déduit", ("W",),
                status_label="vide retenu"),
    entablature("regulaGuttaTopProjection", "6.2", AXIS, rf"avant de leur tête {METRE}", "m", "déduit", ("P", "Or"),
                status_label="avant de leur tête"),
    entablature("regulaGuttaFootProjection", "6.2", AXIS, rf"avant du pied des gouttes de la regula {METRE}", "m",
                "déduit", ("P", "Or"), status_label="avant du pied"),
    # Mutules et leurs gouttes : [Or], largeur et pas de D19.
    entablature("mutuleWidth", "6.2", "Mutule : largeur", METRE, "m", "convention", ("W",), anchored=True,
                exact=True),
    entablature("mutuleDepth", "6.2", MUTULES, rf"profondeur {METRE}", "m", "lu", ("Or",)),
    entablature("soffitSlope", "6.2", MUTULES, rf"inclinée de \*\*{NUM}°", "°", "lu", ("Or",)),
    entablature("mutuleGuttaFrontDiameter", "6.2", MUTULE_GUTTAE, rf"{METRE} en haut", "m", "lu", ("Or",)),
    entablature("mutuleGuttaMiddleDiameter", "6.2", MUTULE_GUTTAE, rf"Ø de tête retenu aux trois rangs : {METRE}",
                "m", "convention", ("Or",), status_label="Ø de tête retenu aux trois rangs"),
    entablature("mutuleGuttaRearDiameter", "6.2", MUTULE_GUTTAE, rf"Ø de tête retenu aux trois rangs : {METRE}",
                "m", "convention", ("Or",), status_label="Ø de tête retenu aux trois rangs"),
    entablature("mutuleGuttaFrontGap", "6.2", MUTULE_GUTTAE, rf"vides retenus entre têtes : {METRE} puis", "m",
                "déduit", ("Or",), status_label="vides retenus entre têtes"),
    entablature("mutuleGuttaRearGap", "6.2", MUTULE_GUTTAE, rf"puis {METRE}", "m", "déduit", ("Or",),
                status_label="vides retenus entre têtes"),
    entablature("mutuleGuttaHeight", "6.2", MUTULE_GUTTAE, rf"hauteur {METRE}", "m", "lu", ("Or",)),
    entablature("mutuleGuttaEdgeAxis", "6.2", "Gouttes des mutules : pas", rf"axe extrême retenu : {METRE}", "m",
                "déduit", ("W",), status_label="axe extrême retenu"),
    entablature("mutuleGuttaPerRow", "6.2", MUTULE_GUTTAE, r"\*\*3 rangs de (\d+)\*\*", "1", "lu", ("Or",)),
    entablature("mutuleGuttaFootFlare", "6.2", MUTULE_GUTTAE, rf"évasement retenu : {METRE}", "m", "déduit",
                ("Or",), status_label="évasement retenu"),
    # Fronton (section 9) : pieds de [P] par le motif ancre (la cellule du nu du tympan porte deux cotes en pieds) ;
    # rapport retenu 52,317 / 12,643 (decision P4-1) ; saillie lue au metre de [Or] (registre PA-12 (1')) ; hauteur de
    # la sima lue, controle de sa section (registre PA-61).
    RowSelector(("pediment.apexRise",), "9.", "Hauteur du fronton, larmier compris", rf"^{METRE_FEET}", "ft", "lu",
                ("P",), anchored=False),
    RowSelector(("pediment.rakingRun",), "9.", "Pente : rapport", rf"rapport retenu : \*\*1 : {NUM}\*\*", RATIO,
                "déduit", ("P",), anchored=False, status_label="rapport retenu"),
    RowSelector(("pediment.rakingProjection",), "9.",
                "Corniche rampante : saillie du larmier sur le tympan, retenue (D34 bis)", METRE, "m", "lu", ("Or",)),
    RowSelector(("pediment.tympanumFace",), "9.", "Nu du tympan", rf"^{METRE_FEET}", "ft", "déduit", ("P",),
                anchored=False),
    RowSelector(("pediment.sima",), "9.", "Sima rampante : hauteur", rf"^{METRE_FEET}", "ft", "lu", ("P",),
                anchored=False),
    # Sima rampante (section 9, registre PA-61) : saillie du haut sur le tympan, deduite (decision P10-12).
    RowSelector(("roof.sima.projection",), "9.", "Sima rampante : saillie sur le tympan, retenue (D34 bis)", METRE, "m",
                "déduit", ("P", "Or")),
    # Couverture (section 9, registre PA-64 a PA-67, decisions P10-5, P10-14 a P10-17) : tuiles plates et couvre-joints
    # de [Or] ; 3 rangs pour 2 intervalles d'antefixes de [P].
    RowSelector(("roof.tiles.tileThickness",), "9.", "Tuiles plates : dimensions retenues", rf"épaisseur {METRE}",
                "m", "lu", ("Or",), anchored=False),
    RowSelector(("roof.tiles.rowCount",), "9.", "Tuiles plates : dimensions retenues", r"\*\*(\d+)\*\* rangs par flanc",
                "1", "lu", ("Or",), anchored=False),
    RowSelector(("roof.tiles.tileRows",), "9.", "Toit", r"\*\*(\d+) rangs de tuiles pour", "1", "lu", ("P",),
                anchored=False),
    RowSelector(("roof.tiles.antefixIntervals",), "9.", "Toit", r"pour (\d+) intervalles d'antéfixes\*\*", "1", "lu",
                ("P",), anchored=False),
    RowSelector(("roof.tiles.coverWidth",), "9.", "Couvre-joints : sections retenues", rf"étroits {METRE} de large",
                "m", "lu", ("Or",), anchored=False),
    RowSelector(("roof.tiles.coverHeight",), "9.", "Couvre-joints : sections retenues", rf"× {METRE} de haut", "m",
                "lu", ("Or",), anchored=False),
    RowSelector(("roof.tiles.wideCoverWidth",), "9.", "Couvre-joints : sections retenues", rf"larges {METRE} ×", "m",
                "lu", ("Or",), anchored=False),
    RowSelector(("roof.tiles.wideCoverHeight",), "9.", "Couvre-joints : sections retenues",
                rf"larges \*\*[0-9,]+ m\*\* × {METRE}", "m", "lu", ("Or",), anchored=False),
    RowSelector(("roof.tiles.wideCoverEvery",), "9.", "Couvre-joints : sections retenues", r"rang sur \*\*(\d+)\*\*",
                "1", "lu", ("Or",), anchored=False),
    # Egout (section 9, registre PA-73 a PA-75, decisions P10-18 a P10-21) : tuile d'egout et antefixes de [Or] ; le
    # compte de 65 par flanc n'est pas lu (63 interieurs, ceux des bouts omis : PA-75).
    RowSelector(("roof.eaves.face",), "9.", "Tuile d'égout : section retenue", rf"face {METRE}", "m", "lu", ("Or",),
                anchored=False),
    RowSelector(("roof.eaves.back",), "9.", "Tuile d'égout : section retenue", rf"épaisseur au dos {METRE}", "m", "lu",
                ("Or",), anchored=False),
    RowSelector(("roof.eaves.rebate",), "9.", "Tuile d'égout : section retenue", rf"feuillure {METRE}", "m", "lu",
                ("Or",), anchored=False),
    RowSelector(("roof.eaves.antefixHeight",), "9.", "Antéfixes : dimensions retenues", rf"hauteur {METRE}", "m", "lu",
                ("Or",), anchored=False),
    RowSelector(("roof.eaves.antefixPlinthWidth",), "9.", "Antéfixes : dimensions retenues", rf"plinthe {METRE} ×",
                "m", "lu", ("Or",), anchored=False),
    RowSelector(("roof.eaves.antefixPlinthHeight",), "9.", "Antéfixes : dimensions retenues",
                rf"plinthe \*\*[0-9,]+ m\*\* × {METRE}", "m", "lu", ("Or",), anchored=False),
    RowSelector(("roof.eaves.antefixDepth",), "9.", "Antéfixes : dimensions retenues", rf"épaisseur à la base {METRE}",
                "m", "lu", ("Or",), anchored=False),
    # Raffinements (section 8) : fleches communes retenues par le README (D11, decision P5-5), facades pour l'est et
    # l'ouest, flancs pour le nord et le sud, deux selecteurs par ligne ; inclinaison sur la colonne entiere, libelle
    # exact (la ligne « … selon [Z] » le prolonge). Pieds de [P] (PA-3).
    feet(("refinements.eastSagitta",), "8.", "Courbure du stylobate, façades", "lu", ("P",)),
    feet(("refinements.westSagitta",), "8.", "Courbure du stylobate, façades", "lu", ("P",)),
    feet(("refinements.northSagitta",), "8.", "Courbure du stylobate, flancs", "lu", ("P",)),
    feet(("refinements.southSagitta",), "8.", "Courbure du stylobate, flancs", "lu", ("P",)),
    feet(("refinements.columnInclination",), "8.", "Inclinaison des colonnes", "lu", ("P",), exact=True),
    # Cella generalisee (sections 7.1, 7.2 et 7.4) : est = avant, ouest = arriere. Pieds de [P] (PA-3) pour les cotes
    # qui en ont ; metres pour les girons des degres lus en metres, les portes, les antes et les porches.
    RowSelector(("cellaPlan.stepHeights[0]",), "7.4", "Degrés de la cella : hauteur de chaque degré", METRE_FEET, "ft",
                "convention", ()),
    RowSelector(("cellaPlan.stepHeights[1]",), "7.4", "Degrés de la cella : hauteur de chaque degré", METRE_FEET, "ft",
                "convention", ()),
    RowSelector(("cellaPlan.treads[0].east",), "7.1", "Degrés de la cella", rf"{NUM} m au pronaos", "m", "lu", ("P",),
                anchored=False, exact=True),
    RowSelector(("cellaPlan.treads[0].west",), "7.1", "Degrés de la cella", rf"giron {NUM} m au porche ouest", "m",
                "lu", ("P",), anchored=False, exact=True),
    RowSelector(("cellaPlan.treads[0].flank",), "7.4", "Giron des flancs", METRE_FEET, "ft", "déduit", ("P",)),
    RowSelector(("cellaPlan.pteronEast",), "7.1", "Cella, degré inférieur : longueur",
                rf"galerie des façades de \d+,\d+ m \({NUM} ft\)", "ft", "lu", ("P",), anchored=False),
    RowSelector(("cellaPlan.pteronWest",), "7.1", "Cella, degré inférieur : longueur",
                rf"galerie des façades de \d+,\d+ m \({NUM} ft\)", "ft", "lu", ("P",), anchored=False),
    RowSelector(("cellaPlan.wallRetreat",), "7.4", "Murs latéraux : retrait sur le degré supérieur", METRE_FEET, "ft",
                "déduit", ("P",)),
    RowSelector(("cellaPlan.sideWallThickness",), "7.1", "Murs latéraux", METRE_FEET, "ft", "lu", ("P",), exact=True),
    RowSelector(("cellaPlan.roomLengths[0]", "cellaPlan.sideWallSpan"), "7.1", "Naos, intérieur",
                rf"\({NUM} {TIMES} {NUM} ft\)", "ft", "lu", ("P",), anchored=False),
    RowSelector(("cellaPlan.wallTop",), "7.4", "Murs : dessus", METRE_FEET, "ft", "déduit", ("P",)),
    RowSelector(("cellaPlan.eastWallPosition",), "7.1", "Du degré inférieur au socle du mur",
                rf"pronaos \d+,\d+ m \({NUM} ft\)", "ft", "lu", ("P",), anchored=False),
    RowSelector(("cellaPlan.westWallPosition",), "7.1", "Du degré inférieur au socle du mur",
                rf"porche ouest \d+,\d+ m \({NUM} ft\)", "ft", "lu", ("P",), anchored=False),
    feet(("cellaPlan.crossWalls[0].thickness",), "7.1", "Murs à porte (est et ouest)", "lu", ("P",)),
    RowSelector(("cellaPlan.crossWalls[0].door.width",), "7.4", "Porte est : baie", METRE, "m", "lu", ("Or",)),
    RowSelector(("cellaPlan.crossWalls[0].door.lintelHeight",), "7.4", "Porte est : hauteur", METRE, "m", "lu",
                ("Or", "M")),
    feet(("cellaPlan.crossWalls[1].thickness",), "7.1", "Mur entre naos et salle ouest", "lu", ("P",)),
    feet(("cellaPlan.crossWalls[2].thickness",), "7.1", "Murs à porte (est et ouest)", "lu", ("P",)),
    RowSelector(("cellaPlan.crossWalls[2].door.width",), "7.2", "Porte ouest, retenue (D37)",
                rf"baie \*\*{NUM} m\*\* en bas", "m", "lu", ("M",), anchored=False),
    RowSelector(("cellaPlan.crossWalls[2].door.lintelHeight",), "7.2", "Porte ouest, retenue (D37)",
                rf"\*\*{NUM} m\*\* de haut", "m", "lu", ("M",), anchored=False),
    RowSelector(("cellaPlan.naosRoom",), "7.4", "Naos : rang", r"\*\*(\d+)\*\*", "1", "déduit", ("P",)),
    RowSelector(("cellaPlan.deducedRoom",), "7.4", "Salle déduite de la chaîne : rang", r"\*\*(\d+)\*\*", "1",
                "convention", ()),
    RowSelector(("cellaPlan.antae.innerProjection",), "7.4", "Antes : débord intérieur", METRE, "m", "convention", ()),
    RowSelector(("cellaPlan.antae.outerProjection",), "7.4", "Antes : saillie extérieure", METRE, "m", "convention",
                ()),
    RowSelector(("cellaPlan.antae.headLength",), "7.2", "Antes du porche ouest (ante nord)", rf"{NUM} m \(sud\)", "m",
                "lu", ("P",), anchored=False),
    # Porches prostyles : pronaos = est, porche ouest = ouest ; diametres et abaques de [P], diametre superieur de
    # [Z], hauteur, chapiteau, cannelures et architrave communs aux deux porches (section 7.4) ; profondeur de
    # l'architrave en convention : celle du porche ouest de [P], appliquee au pronaos (registre PA-29).
    RowSelector(("prostylePorches.east.columnCount",), "7.4", "Porches : colonnes par porche", r"\*\*(\d+)\*\*", "1",
                "lu", ("P",)),
    RowSelector(("prostylePorches.east.endSpacing",), "7.4", "Pronaos : entraxe des bouts", METRE, "m", "lu",
                ("Or",)),
    RowSelector(("prostylePorches.east.meanSpacing",), "7.4", "Pronaos : entraxe moyen", METRE, "m", "déduit",
                ("Or",)),
    RowSelector(("prostylePorches.east.axisPosition",), "7.4", "Pronaos : axe des colonnes", METRE, "m", "convention",
                ()),
    RowSelector(("prostylePorches.east.column.lowerDiameter",), "7.2", "Colonnes du pronaos", rf"Ø {METRE_FEET}",
                "ft", "lu", ("P",), exact=True),
    RowSelector(("prostylePorches.east.column.upperDiameter",), "7.2", "Colonnes du pronaos selon [Z]",
                rf"{NUM} m en haut", "m", "lu", ("Z",), anchored=False),
    RowSelector(("prostylePorches.east.column.height",), "7.4", "Colonnes des porches : hauteur", METRE_FEET, "ft",
                "déduit", ("P",)),
    RowSelector(("prostylePorches.east.column.capitalHeight",), "7.4", "Colonnes des porches : chapiteau", METRE, "m",
                "lu", ("Or",)),
    RowSelector(("prostylePorches.east.column.abacus",), "7.2", "Colonnes du pronaos", rf"abaque {NUM} m", "m", "lu",
                ("P",), anchored=False, exact=True),
    RowSelector(("prostylePorches.east.column.fluteCount",), "7.4", "Colonnes des porches : cannelures",
                r"\*\*(\d+)\*\*", "1", "lu", ("Or",)),
    RowSelector(("prostylePorches.west.columnCount",), "7.4", "Porches : colonnes par porche", r"\*\*(\d+)\*\*", "1",
                "lu", ("P",)),
    RowSelector(("prostylePorches.west.endSpacing",), "7.4", "Porche ouest : entraxe des bouts", METRE, "m", "lu",
                ("Or",)),
    RowSelector(("prostylePorches.west.meanSpacing",), "7.4", "Porche ouest : entraxe moyen", METRE, "m", "déduit",
                ("Or",)),
    RowSelector(("prostylePorches.west.axisPosition",), "7.4", "Porche ouest : axe des colonnes", METRE, "m",
                "convention", ()),
    RowSelector(("prostylePorches.west.column.lowerDiameter",), "7.2", "Colonnes du porche ouest", rf"Ø {METRE_FEET}",
                "ft", "lu", ("P",), exact=True),
    RowSelector(("prostylePorches.west.column.upperDiameter",), "7.2", "Colonnes du porche ouest selon [Z]",
                rf"{NUM} m en haut", "m", "lu", ("Z",), anchored=False),
    RowSelector(("prostylePorches.west.column.height",), "7.4", "Colonnes des porches : hauteur", METRE_FEET, "ft",
                "déduit", ("P",)),
    RowSelector(("prostylePorches.west.column.capitalHeight",), "7.4", "Colonnes des porches : chapiteau", METRE, "m",
                "lu", ("Or",)),
    RowSelector(("prostylePorches.west.column.abacus",), "7.2", "Colonnes du porche ouest", rf"abaque {NUM} m", "m",
                "lu", ("P",), anchored=False, exact=True),
    RowSelector(("prostylePorches.west.column.fluteCount",), "7.4", "Colonnes des porches : cannelures",
                r"\*\*(\d+)\*\*", "1", "lu", ("Or",)),
    RowSelector(("prostylePorches.architraveHeight",), "7.4", "Architrave des porches : hauteur", METRE, "m", "lu",
                ("Or",)),
    RowSelector(("prostylePorches.architraveDepth",), "7.4", "Architrave des porches : profondeur", METRE, "m",
                "convention", ("P",)),
    # Frise continue de la cella (objet prostylePorches.frieze, registre MO-P8) : assise des murs longs en convention
    # (continuite de l'architrave des porches, PA-31), frise lue dans [O] (PA-30), thranos deduit de 13,20 (PA-33).
    RowSelector(("prostylePorches.frieze.wallArchitraveHeight",), "7.4", "Architrave des murs longs : hauteur", METRE,
                "m", "convention", ()),
    RowSelector(("prostylePorches.frieze.friezeHeight",), "7.4", "Frise de la cella : hauteur", METRE, "m", "lu",
                ("O",)),
    RowSelector(("prostylePorches.frieze.thranosHeight",), "7.4", "Thranos de la cella : hauteur", METRE, "m",
                "déduit", ()),
    # Colonnade du naos (bloc naosColonnade, registre MO-P9, PA-35 a PA-41) : plan de [P] (section 7.3, comptes,
    # diametre inferieur, cannelures et entraxe moyen des flancs, en pieds), le reste a la section 7.4 : entraxes
    # d'extremite et du retour de [Or], elevation restituee de [Or], chapiteaux, abaques et sous-faces en convention.
    RowSelector(("naosColonnade.flank.columnCount",), "7.3", "Colonnade intérieure", rf"{NUM} colonnes par flanc", "1",
                "lu", ("P",), anchored=False, exact=True),
    RowSelector(("naosColonnade.flank.firstAxis",), "7.4", "Colonnade intérieure : premier axe des flancs", METRE, "m",
                "convention", ("Or",), exact=True),
    feet(("naosColonnade.flank.meanSpacing",), "7.3", "— entraxe", "lu", ("P",), exact=True),
    RowSelector(("naosColonnade.flank.backSpacing",), "7.4", "Colonnade intérieure : entraxe du bout ouest des flancs",
                METRE, "m", "lu", ("Or",), exact=True),
    RowSelector(("naosColonnade.back.columnCount",), "7.3", "Colonnade intérieure", rf"et {NUM} au retour ouest", "1",
                "lu", ("P",), anchored=False, exact=True),
    RowSelector(("naosColonnade.back.meanSpacing",), "7.4", "Colonnade intérieure : entraxe moyen du retour ouest",
                METRE, "m", "déduit", ("Or",), exact=True),
    RowSelector(("naosColonnade.axisSpan",), "7.4", "Colonnade intérieure : axes des flancs, d'axe en axe", METRE, "m",
                "déduit", ("P",), exact=True),
    feet(("naosColonnade.lowerColumn.lowerDiameter",), "7.3", "— diamètre, cannelures", "lu", ("P",), exact=True),
    RowSelector(("naosColonnade.lowerColumn.upperDiameter",), "7.4", "Colonnes de l'étage inférieur : diamètre supérieur",
                METRE, "m", "lu", ("Or",), exact=True),
    RowSelector(("naosColonnade.lowerColumn.height",), "7.4", "Colonnes de l'étage inférieur : hauteur", METRE, "m",
                "restitution", ("Or",), exact=True),
    RowSelector(("naosColonnade.lowerColumn.capitalHeight",), "7.4", "Colonnes de l'étage inférieur : chapiteau", METRE,
                "m", "convention", (), exact=True),
    RowSelector(("naosColonnade.lowerColumn.abacus",), "7.4", "Colonnes de l'étage inférieur : abaque", METRE, "m",
                "convention", (), exact=True),
    RowSelector(("naosColonnade.lowerColumn.fluteCount",), "7.3", "— diamètre, cannelures", r"\*\*(\d+)\*\* cannelures",
                "1", "lu", ("P",), anchored=False, exact=True),
    RowSelector(("naosColonnade.upperColumn.lowerDiameter",), "7.4", "Colonnes de l'étage supérieur : diamètre inférieur",
                METRE, "m", "lu", ("Or",), exact=True),
    RowSelector(("naosColonnade.upperColumn.upperDiameter",), "7.4", "Colonnes de l'étage supérieur : diamètre supérieur",
                METRE, "m", "convention", (), exact=True),
    RowSelector(("naosColonnade.upperColumn.height",), "7.4", "Colonnes de l'étage supérieur : hauteur", METRE, "m",
                "restitution", ("Or",), exact=True),
    RowSelector(("naosColonnade.upperColumn.capitalHeight",), "7.4", "Colonnes de l'étage supérieur : chapiteau", METRE,
                "m", "convention", (), exact=True),
    RowSelector(("naosColonnade.upperColumn.abacus",), "7.4", "Colonnes de l'étage supérieur : abaque", METRE, "m",
                "convention", (), exact=True),
    RowSelector(("naosColonnade.upperColumn.fluteCount",), "7.4", "Colonnes de l'étage supérieur : cannelures",
                r"\*\*(\d+)\*\*", "1", "convention", (), exact=True),
    RowSelector(("naosColonnade.lowerArchitraveHeight",), "7.4", "Architrave intermédiaire : hauteur", METRE, "m",
                "restitution", ("Or",), exact=True),
    RowSelector(("naosColonnade.lowerArchitraveSoffit",), "7.4", "Architrave intermédiaire : sous-face", METRE, "m",
                "convention", (), exact=True),
    RowSelector(("naosColonnade.upperArchitraveHeight",), "7.4", "Architrave supérieure : hauteur", METRE, "m",
                "restitution", ("Or",), exact=True),
    RowSelector(("naosColonnade.upperArchitraveSoffit",), "7.4", "Architrave supérieure : sous-face", METRE, "m",
                "convention", (), exact=True),
    RowSelector(("naosColonnade.thranos.height",), "7.4", "Thranos de la colonnade : hauteur", METRE, "m",
                "restitution", ("Or",), exact=True),
    *ceiling_rows(),
    *flank_rows(),
    *porch_rows(),
)

SERIES = (
    SeriesSelector("entablature.triglyphDivisions", "6.2", "Division du triglyphe, retenue (D30)", "en plan : ",
                   ("demi-canal", "bande", "canal"), 7, "m", "lu", ("Or",)),
    # Hauteurs normales de la corniche rampante, de haut en bas, mots pris par fonction (registre PA-13).
    SeriesSelector("pediment.rakingHeights", "9.", MEMBERS, "de haut en bas : ", ("listel", "larmier"), 2, "m",
                   "déduit", ("P", "Or")),
)

# Section de la corniche rampante : u depuis le nu du tympan, h normale a la pente, en metres (decision P4-5).
POLYGONS = (
    PolygonSelector("pediment.rakingSection", "9.", MEMBERS,
                    "Ordre : depuis le bas du dos, vers l'avant, puis par le dessus : ",
                    ", puis retour au premier sommet.", 28, "m", "déduit", ("P", "Or"), "section en polygone"),
    # Section de la sima : u depuis le nu du tympan, h normale a la pente depuis le lit, en metres, mesuree sur [P]
    # pl. XX fig. 7 (registre PA-61, decisions P10-2 et P10-12).
    PolygonSelector("roof.sima.section", "9.", "Sima rampante : section retenue",
                    "Ordre : depuis le bas du dos, vers l'avant, puis par le dessus : ",
                    ", puis retour au premier sommet.", 16, "m", "mesuré", ("P",), "section en polygone"),
)
PROSE = ()
BULLETS = ()
TABLES = ()

AXES = (
    AxesSelector("controls.frontAxesY", "4.2", "y"),
    AxesSelector("controls.flankAxesX", "4.2", "x"),
)

# Emprise de l'euthynteria, controles de la section 12 (« 111,311 ft = 33,928 m ✓ »), en metres.
RESULTS = (
    ResultSelector("krepisControls.footprintWidth", "12.", "Krépis, largeur", rf"\d+,\d+ ft = {NUM} m ✓"),
    ResultSelector("krepisControls.footprintLength", "12.", "Krépis, longueur", rf"\d+,\d+ ft = {NUM} m ✓"),
)

CONTROLS = ()
PROFILES = ()

BLOCKS = ("krepis", "peristyle", "columns", "entablature", "pediment", "refinements", "controls", "krepisControls",
          "cellaPlan", "prostylePorches", "naosColonnade", "ceilings", "roof")


if __name__ == "__main__":
    sys.exit(main(sys.modules[__name__]))
