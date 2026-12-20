# Contrat de la bibliothèque de grammaire `rose` (lot RG0)

**Plan** : `rose_grammar_plan.md` (option b, piste I2, défauts de QR-1 à QR-9 retenus le 2026-12-18).
**Exécution** : `gothic_rose_windows_implementation.md` (journal §1.2 et §2, registre §3, dette §4.3).
**Langage** : `temple_grammar_language.md` (spécification v2, amendements A-1 à A-10). Ce contrat
n'ajoute au langage aucun mot, aucune construction, aucune catégorie d'erreur ; le noyau
(`shape_grammar_core*`) n'est pas modifié.
**Base** : `a3017dc` + lot R0 non commité.
**Extension R4** : `rose_zones_contract.md` (grammaire `rose-zones/v2`). Elle amende ce contrat sur
deux points : le rôle `ecoincon` des champs, et l'objet `rose.secteur` à plusieurs anneaux, posé
avec son rôle (§3.2 et §3.3 de l'extension). Tout le reste est inchangé pour `rose-roue/v2`.

**Statuts** : **[V]** lu, avec `chemin:ligne` ; **[M]** mesuré, avec l'instrument ; **[E]** estimé,
avec la méthode ; **[H]** hypothèse, avec ce qui la confirmerait.

Ce document fixe ce que RG2 implémente. Il décrit la bibliothèque comme si son puits région était
dans le noyau (plan §3, I2) : les noms de calques et la règle d'arrondi se relèvent tels quels vers
I1 si un déclencheur de RC-7 survient.

---

## 1. Repère, unités, conventions

- **Repère canonique** : cadre de diamètre 200 (rayon R = 100), centré à l'origine, plan XY.
  Tous les calques du contexte sont exprimés dans ce repère, quel que soit le diamètre réel.
- **Angles** (RC-1) : degrés, mesurés depuis +X, sens direct ; l'axe vertical de la rose est à 90°.
- **Longueurs relatives** (RC-8) : une clé d'unité `ratio` est une **fraction du diamètre Ø**.
  Dans le repère canonique, la longueur vaut `200 × ratio`.
- **Longueurs absolues** : unité `m`, en mètres. Seuls le diamètre réel et l'épaisseur
  d'extrusion le sont.
- **Comptes** : unité `1`. Le noyau arrondit la valeur à l'entier le plus proche si l'écart est au
  plus 1e-9, et la refuse en `evaluation` au-delà [V] `shape_grammar_core.cpp:496-498`.

**Unités connues du noyau** : `m`, `1`, `ratio`, `deg`, et aucune autre
[V] `shape_grammar_core_library.cpp:14` ; spécification §5. Une déclaration `param … real` n'admet
que l'unité `m` [V] `shape_grammar_core_language.cpp:1051-1057` : un paramètre de rapport s'écrit
**sans** unité, et l'unité `ratio` apparaît seulement sur l'argument nommé (mesuré, §8.2).

**Formes admises** : la forme expression, pour toutes les clés de tous les terminaux. `manquant`,
`serie` et `polygone` sont refusés en `type` au chargement (spécification [A-9]).

---

## 2. Terminaux

Tous sont des terminaux de **pièces** (`TerminalDeclaration::Kind::Pieces`), sans champ d'ancre.
Seul `rose.compartiment` rend un objet. Aucun terminal n'est une suite.

| Terminal | Positionnels | Clés nommées (unité, requis) | Objet rendu | Rôle |
|---|---|---|---|---|
| `rose.cadre` | — | `diametre` (m, requis), `compte` (1, requis), `phase` (deg, requis) | — | Pose l'échelle `D / 200` et le calque `cadre` : cercle de rayon 100, tessellé selon RC-2 |
| `rose.oeil` | — | `rayon` (ratio, requis), `compte` (1, requis), `phase` (deg, requis), `niveau` (1, facultatif, absent : 0) | — | Ajoute au calque `champs` un champ de rôle `oeil` : cercle de rayon `200 × rayon`, tessellé selon RC-2 |
| `rose.compartiment` | `tete` : `str` | `compte` (1, requis), `rayon_interieur` (ratio, requis), `rayon_exterieur` (ratio, requis), `membre` (ratio, requis) | `rose.secteur` | Construit **une fois** l'anneau `double` d'un compartiment (C2), dans le repère local d'axe +Y (RC-4). N'écrit aucun calque |
| `rose.pose` | `s` : objet `rose.secteur` | `angle` (deg, requis), `niveau` (1, facultatif, absent : 0) | — | Tourne l'anneau du secteur de `angle − 90°` (RC-5) et l'ajoute au calque `champs` (rôle `compartiment`) |
| `rose.pierre` | — | — | — | Réduction : calques `pierre` et `verre` par un seul booléen accroché à la grille (RC-3) ; issue de la garde et rapport |
| `rose.extrusion` | — | `epaisseur` (m, requis) | — | Extrude `pierre`, mise à l'échelle, de z = 0 à z = `epaisseur` ; émet **une** pièce triangulée dans le puits maillage, sans étiquette |

### 2.1 Domaines vérifiés par les terminaux

Les terminaux valident leurs entrées **avant** tout appel à une primitive. Les primitives de R0
bornent en silence (Dt-132) : une valeur hors domaine ne doit jamais les atteindre. Les domaines
déclarés par `rose-roue/v2` (§7) sont plus étroits. Ces contrôles protègent contre une grammaire
externe.

| Terminal | Contrôle (refus si faux) |
|---|---|
| `rose.cadre` | `diametre` fini et > 0 ; `compte` ≥ 1 ; `phase` finie |
| `rose.oeil` | 0 < `rayon` < 0,5 ; `compte` ≥ 1 ; `phase` finie ; `niveau` ≥ 0 |
| `rose.compartiment` | `tete` ∈ { `plein_cintre`, `brisee`, `trilobee` } ; `compte` ≥ 3 ; 0 ≤ `rayon_interieur` < `rayon_exterieur` ≤ 0,5 ; `membre` ≥ 0 ; tout fini ; faisabilité de C2 : flancs de demi-largeur > 0 au rayon intérieur, naissance de la tête au-dessus du fond |
| `rose.pose` | `angle` fini ; `niveau` ≥ 0 |
| `rose.extrusion` | `epaisseur` finie et > 0 ; calque `pierre` non vide. Une région restée invalide après la garde est extrudée quand même ; `DeriveRose` le signale (§6, `MeshNotStrict`) |

**Domaine faisable de C2.** Les flancs ont une demi-largeur positive au rayon intérieur si et
seulement si

    sin(180° / n) > membre / (2 · rayon_interieur),   soit, dans rose-roue/v2,
    sin(180° / n) > membre / (2 · (oeil + membre)).

La borne est exacte : h(y) = 0 au point du flanc situé sur le cercle intérieur. La seconde
condition, naissance de la tête au-dessus du fond, **n'est pas** impliquée par la première : elle
échoue pour un grand œil. Le plus petit `oeil` où elle échoue, toutes valeurs de `membre` du domaine
confondues, vaut ≈ 0,107 à n = 3, 0,237 à n = 12 et 0,297 à n = 24 **[E]** (balayage
`feas.py` du scratchpad, pas de 0,001 sur oeil et membre). Les deux conditions sont contrôlées par
le terminal. Bornes de la première pour membre = 0,019 **[E]** (forme close, recoupée par
`counts_rg0.py`) :

| oeil | 0 | 0,05 | 0,1 (défaut) |
|---|---|---|---|
| n faisables | 3 à 5 | 3 à 22 | 3 à 39 |

Avec `oeil = 0`, la couronne n'est donc faisable que pour n ≤ 5. Le langage n'a pas de `sin` : la
condition ne peut pas s'écrire en `require`. Hors domaine, le refus est un refus `primitive` de
`rose.compartiment`, et non une `contrainte` (RC-8, Dt-145).

### 2.2 Géométrie produite (renvoi au registre)

- **Compartiment (C2, proposé, arrêté en RG1)**. Dans le repère local, l'axe du compartiment est
  +Y. Les deux rayons qui le bornent sont à ±180°/n de l'axe.
  - **Flancs** : droites parallèles à ces rayons, décalées vers l'intérieur de `membre / 2`. Deux
    compartiments voisins sont ainsi séparés par un rayon de pierre de largeur `membre`.
  - **Fond** : arc du cercle `rayon_interieur`, entre les deux flancs.
  - **Tête** : posée sur la corde de naissance, perpendiculaire à l'axe, dont l'ordonnée est
    choisie pour que la clé de la tête soit à `rayon_exterieur`.
    - `plein_cintre` : demi-cercle sur cette corde ;
    - `brisee` : arc brisé équilatéral, `buildArch` d'excès 1, la corde servant de base
      horizontale [V] `architecture_gothic_2d.h:38-42`, `:61`.
  - La naissance se calcule en forme close. Avec α = 180°/n et la demi-largeur
    h(y) = y·tan α − membre / (2 cos α), la clé vaut y_n + h(y_n) en plein cintre et
    y_n + √3·h(y_n) en arc brisé.
  - L'anneau obtenu est simple, en sens direct, symétrique par rapport à l'axe.
- **Cercles** (RC-2). N est le plus petit multiple de `compte` au moins égal à N(C5), avec
  N(C5) = max(3, `angularSegmentCount`(2π, δ(r))), avec δ(r) = 4 asin(√(f / 2r)), angle maximal d'un segment de flèche f, égal à 2 acos(1 − f / r) [V] `cgmath/geometry.cpp:459-469` ; la règle de `angularSegmentCount` (ceil à 1e-9 relatif près) vaut pour tous les arcs, cercles compris. Les sommets sont aux angles `phase + 360 i / N`.
- **Flèche** (C5, proposée, arrêtée en RG1) : chaque arc est tessellé de sorte que sa flèche reste
  ≤ f = 2e-4 × Ø, soit 0,04 unité canonique.
- Le module de géométrie pure (`gothic_rose.{h,cpp}`, RG1) porte ces constructions. La bibliothèque
  ne fait que les appeler.

---

## 3. Contexte de dérivation `RoseDerivationContext`

L'hôte passe le contexte par adresse : un `std::any` qui contient un `RoseDerivationContext *`, sur
le patron de la colonne [V] `shape_grammar_column.h:119-141`. La bibliothèque ne lit aucune entrée
dans le contexte : tout passe par les paramètres. Elle y écrit toutes ses sorties.

| Champ | Type | Écrit par | Contenu |
|---|---|---|---|
| `echelle` | `std::optional<double>` | `rose.cadre` | `diametre / 200`, en `double` |
| `cadre` | `GothicRing` | `rose.cadre` | Anneau direct, `double`, canonique, **non accroché** |
| `champs` | `std::vector<RoseField>` | `rose.oeil`, `rose.pose` | Un champ par appel, dans l'ordre d'appel. `RoseField` : `ring` (`GothicRing`, direct, `double`, canonique, non accroché), `role` (`oeil` ou `compartiment`), `niveau` (`int` ≥ 0, prévu pour R7), `indice` (rang d'appel, à partir de 0) |
| `pierre` | `std::vector<GothicRing>` | `rose.pierre` | Sortie de `buildGothicStoneRegion` : grille de 1/128, canonique ; enveloppes directes, trous indirects [V] `architecture_gothic_region.h:35-37` |
| `verre` | `std::vector<GothicRing>` | `rose.pierre` | `cadre − pierre`, calculé par Clipper2 sur la même grille (précision `kGothicClipperPrecision`) |
| `garde` | `std::optional<GothicGuardOutcome>` | `rose.pierre` | Issue de la garde, `NotNeeded` compris [V] `architecture_gothic_region.h:82-88` |
| `rapport` | `GothicBuildReport` | tous | Avertissements de construction ; erreurs écrites par `DeriveRose` (§6) |
| `sommets` | `RoseVertexCounts` | `rose.cadre`, `rose.oeil`, `rose.pose`, `rose.pierre`, `rose.extrusion` | `calques` : sommets de `cadre` et de `champs` (point de mesure de R1 (d)) ; `pierre` : sommets de `pierre` ; `maillage` : sommets de la pièce extrudée, 0 sans extrusion |
| `pierreFaite`, `extrusionFaite` | `bool` | `rose.pierre`, `rose.extrusion` | Contrôle de l'ordre (§4) |

Les lignes de remplage ne sont pas un calque : elles se déduisent de `pierre` (R3). Un objet
`rose.secteur` n'entre jamais dans le contexte : il ne survit pas à la dérivation (spécification
§8.3, §8.5).

**Rapport de la garde par `rose.pierre`**, sur le patron de la fenêtre
[V] `architecture_gothic.cpp:1152-1159` :

| Issue | Enregistrement |
|---|---|
| `Applied` | `MorphologicalGuard` |
| `ClosingFallback` | `MorphologicalGuard` et `GuardClosingFallback`, avec motif |
| `Insufficient` | `MorphologicalGuard` et `GuardInsufficient`, avec motif |
| (toute issue) `pierre` refusée par `ValidateContours` | `RegionInvalid`, avec les défauts |
| `NotNeeded` | aucun enregistrement ; la valeur reste lisible dans `garde` |

`RegionRepaired` n'est jamais enregistré : la rose est un booléen unique par construction
[V] `architecture_gothic.h:166`.

---

## 4. Ordre des appels et refus

Un refus est une `std::invalid_argument` dont le motif commence par le nom qualifié du terminal.
Le noyau la convertit en `GrammarError` de catégorie `primitive`, avec pour sujet le terminal et
pour position la ligne de l'appel [V] `shape_grammar_core.cpp:571-573` ; mesuré au §8.2. Les
exceptions d'une autre classe levées par une primitive sont converties en `std::invalid_argument`
par le terminal, motif conservé : `std::runtime_error` de `buildArch` et d'`extrudeToMesh`
[V] `architecture_gothic_2d.h:74`, `cgmesh/polygon_extrude.h:25-26`.

| # | Situation | Détecté par | Issue |
|---|---|---|---|
| RF-1 | Contexte vide : `Derive` sans contexte | chaque terminal `rose`, au premier appel | `primitive`, « `rose.<t>` : contexte RoseDerivationContext absent » |
| RF-2 | Contexte d'un autre type | chaque terminal | `std::logic_error`, faute de programmation de l'hôte (spécification §8.5) ; non convertie |
| RF-3 | `rose.cadre` appelé une seconde fois | `rose.cadre` | `primitive` |
| RF-4 | `rose.cadre`, `rose.oeil` ou `rose.pose` après `rose.pierre` | ce terminal | `primitive` (calques figés) |
| RF-5 | `rose.pierre` sans `rose.cadre` préalable | `rose.pierre` | `primitive` |
| RF-6 | `rose.pierre` **répété** | `rose.pierre`, au second appel | `primitive`, « rose.pierre : déjà appelé » |
| RF-7 | `rose.pierre` **absent** | `DeriveRose`, après la dérivation | `GothicBuildError::ConstructionFailed`, motif « rose.pierre absent » (pas de `GrammarError` : aucun terminal ne s'exécute) |
| RF-8 | `rose.extrusion` avant `rose.pierre`, ou répété | `rose.extrusion` | `primitive` |
| RF-9 | Repère du terminal autre que l'identité (`@` sur un terminal `rose` ou sur une règle qui le contient) | chaque terminal | `primitive`, « placement non admis » : les calques sont canoniques et centrés |
| RF-10 | Entrée hors domaine (§2.1) | le terminal | `primitive`, motif nommant la clé |

Rien n'est exigé sur l'ordre entre `rose.cadre`, `rose.oeil`, `rose.compartiment` et `rose.pose`,
tant qu'ils précèdent `rose.pierre`. `rose.compartiment` n'écrit aucun calque : il est admis
après `rose.pierre`, mais son objet ne peut plus servir. Le nombre d'appels à `rose.oeil` n'est
pas borné : zéro œil, ou plusieurs pour R4.

**Après une faute**, le contexte garde ce que les terminaux y ont écrit avant elle (spécification
§8.5). `DeriveRose` le rend tel quel, et l'hôte ne s'y fie pas.

---

## 5. Règle d'arrondi (RC-3)

1. La grammaire calcule en `double`. Le noyau arrondit seulement les comptes, à 1e-9 près.
2. La bibliothèque convertit les rapports en longueurs canoniques (`200 × ratio`) et les angles en
   radians (RC-5), en `double`.
3. Les calques `cadre` et `champs` restent en `double` et ne sont **jamais** accrochés.
4. Un **seul** accrochage, dans `rose.pierre` : `buildGothicStoneRegion` à la précision
   `kGothicClipperPrecision` = 2, soit une grille de 1/128 [V] `architecture_gothic_region.h:50-56`, `:78`.
   `verre` est calculé sur la même grille.
5. **Mise à l'échelle après l'accrochage** : longueur réelle = coordonnée canonique × `echelle`,
   en `double`. Elle est faite par le consommateur (extrusion, SVG de R3), jamais dans les
   calques. Les calques canoniques ne dépendent donc pas du diamètre, ce qui donne la covariance
   de R2 (c).
6. **`float` une seule fois** : à l'entrée de l'extrusion, `Polygon2` étant en `float`
   [V] `architecture_gothic_region.h:117-119`. Le puits fait ensuite `float(double(v) + 0)`, sans
   nouvel arrondi pour un repère identité (spécification §8.2).
7. Aucun résultat au bit près n'est promis entre plateformes : la rotation emploie `cos` et `sin`,
   que GCC contracte en FMA sous `ci-linux` (RS-2). Tous les critères sont à tolérance.

---

## 6. Point d'entrée `DeriveRose` et traduction RC-6

```text
RoseDerivation DeriveRose (const std::shared_ptr<const GrammarTree> &grammar,
                           const GrammarParameters &parameters);

struct RoseDerivation
{
    RoseDerivationContext  calques;    // sorties du contexte, rapport compris
    std::unique_ptr<Mesh>  maillage;   // puits cédé (MoveInto) si une extrusion a eu lieu ; nul sinon, et nul après toute erreur autre que MeshNotStrict
};
```

- `DeriveRose` instancie, puis dérive avec un contexte neuf. Il ne lève pas pour une faute de
  paramètre ou de dérivation : il la **traduit** en une erreur de `calques.rapport`, puis rend.
- Après une dérivation sans exception, `DeriveRose` appelle `FinishRoseDerivation (RoseDerivationContext &)`.
  Cette fonction écrit les deux lignes « après dérivation » du tableau ci-dessous, et rend vrai si
  le maillage est à garder. Tout autre hôte qui dérive avec un contexte (`cgarchi-cli grammar`)
  l'appelle de même.
- La sortie par défaut de `rose-roue/v2` est `region` : les calques restent dans le contexte, et le
  puits est vide. Il faut `sortie = maillage` (`--param sortie=maillage` pour `cgarchi-cli grammar`)
  pour obtenir un maillage. La sortie SVG des calques relève de R3.
- Le chargement est fait avant, par `RoseWheelGrammar ()` (grammaire embarquée) ou par
  `LoadRoseGrammar (text, source)`, qui lève `GrammarError`. C'est le patron de la colonne.

| Catégorie de `GrammarError` | Erreur du rapport | `parameter` | `message` |
|---|---|---|---|
| `parametre-inconnu`, `parametre-type`, `parametre-domaine`, `contrainte` | `InvalidParameter` | sujet de l'erreur (nom du paramètre) | `what()` |
| `evaluation`, `limite`, `ancre-absente`, `ancre-dupliquee`, `primitive` | `ConstructionFailed` | vide | `what()` |
| (après dérivation) `rose.pierre` absent, RF-7 | `ConstructionFailed` | vide | « rose.pierre absent » |
| (après dérivation) extrusion faite et `RegionInvalid` compté (validé par l'utilisateur, 2026-12-18) | `MeshNotStrict` | vide | « pierre invalide extrudée » ; `maillage` est **gardé**, comme pour la fenêtre gothique [V] `architecture_gothic.h:176-177`, `:187`, `parameterized_gothic.cpp:629`, `:794` |

`std::logic_error` (RF-2, faute de programmation) n'est pas traduite.

---

## 7. Esquisse de `rose-roue/v2`

C'est la grammaire de RG2. RG3 ajoute la valeur `trilobee` à `tete`. Le fichier
`data/grammar_rose_wheel.grammar` n'est pas encore créé : le texte ci-dessous est celui qui a été
chargé par le chargeur réel (§8).

```text
# Rose a roue : cadre circulaire, oeil, une couronne de n compartiments
# radiaux (rose-roue/v2, esquisse du lot RG0).
#
# Langage .grammar (src/cgarchi/docs/temple_grammar_language.md), bibliotheque
# `rose` (contrat : src/cgarchi/docs/rose_grammar_contract.md). Registre des
# conventions : src/cgarchi/docs/gothic_rose_windows_implementation.md, par. 3.
#
# Repere canonique : cadre de diametre 200, centre a l'origine. Les rayons sont
# des fractions du diametre (RC-8) ; les angles, en degres depuis +X, sens
# direct (RC-1). La grammaire calcule les angles ; la bibliotheque tourne les
# anneaux (RC-5).

grammar rose-roue/v2
uses rose

param n int 3..48 = 12 "nombre de compartiments de la couronne"
param phase enum { vide_sur_axe, rayon_sur_axe } = vide_sur_axe "compartiment, ou rayon, sur l'axe vertical (RC-1)"
param tete enum { plein_cintre, brisee } = plein_cintre "tete des compartiments (C2)"
param diametre real 0.01..1000 m = 9.6 "diametre du cadre, en metres"
param oeil real 0..0.45 = 0.1 "rayon de l'oeil, fraction du diametre (C4) ; couronne faisable si sin(180/n) > membre / (2 (oeil + membre))"
param membre real 0..0.1 = 0.019 "largeur des membres, fraction du diametre (C3)"
param epaisseur real 0.001..10 m = 0.3 "epaisseur de l'extrusion, en metres"
param sortie enum { region, maillage } = region "calques dans le contexte ; maillage : en outre, la pierre extrudee dans le puits"

let r_int = oeil + membre
let r_ext = 0.5 - membre
require r_int < r_ext : oeil "l'oeil et les membres ne laissent pas de couronne"
let phi0 = if phase == "vide_sur_axe" then 90 else 90 + 180 / n

axiom Rose

Rose --> {
    rose.cadre {
        diametre = diametre m
        compte = n 1
        phase = phi0 deg
    }
    Oeil
    rose.compartiment(tete) {
        compte = n 1
        rayon_interieur = r_int ratio
        rayon_exterieur = r_ext ratio
        membre = membre ratio
    } -> s
    for k in 0 .. n - 1 : rose.pose(s) {
        angle = phi0 + 360 * k / n deg
    }
    rose.pierre
    Cloture
}

Oeil : oeil > 0 --> rose.oeil {
    rayon = oeil ratio
    compte = n 1
    phase = phi0 deg
}

Cloture : sortie == "maillage" --> rose.extrusion {
    epaisseur = epaisseur m
}
```

### 7.1 Dérivation à la main, n = 12 (critère d'acceptation de RG0)

Instanciation (spécification §6), aux défauts sauf `phase` :
- `r_int = 0.1 + 0.019`, soit 0,119 en `double` (0.11900000000000001) ;
- `r_ext = 0.5 − 0.019`, soit 0.48099999999999998 ;
- `require 0.119 < 0.481` vrai ;
- `phi0` = 90 si `phase = vide_sur_axe`, sinon 90 + 180 / 12 = 105.

Dérivation depuis `Rose` (profondeur d'abord, ordre du texte, spécification §7). Toutes les
exécutions ont le repère identité : aucun `@`.

| # | Appel | Arguments (phase `vide_sur_axe` / `rayon_sur_axe`) |
|---|---|---|
| 1 | `rose.cadre` | `diametre` 9,6 m ; `compte` 12 ; `phase` 90° / 105° |
| 2 | `Oeil` → garde `0.1 > 0` vraie → `rose.oeil` | `rayon` 0,1 ; `compte` 12 ; `phase` 90° / 105° |
| 3 | `rose.compartiment("plein_cintre") -> s` | `compte` 12 ; `rayon_interieur` 0,119 ; `rayon_exterieur` 0,481 ; `membre` 0,019. Liaison unique, hors boucle, dans l'axiome de multiplicité 1 (spécification §8.3) |
| 4-15 | `for k in 0 .. 11 : rose.pose(s)` | `angle` = `phi0 + 360 k / 12` : 90, 120, …, 420 / 105, 135, …, 435. L'objet `s` est lu dans la boucle, ce qui est admis : seule une **liaison** y serait refusée |
| 16 | `rose.pierre` | — |
| 17 | `Cloture` → garde `sortie == "maillage"` | `region` : aucune alternative vraie, aucun appel, sans erreur (spécification §6) ; `maillage` : `rose.extrusion`, `epaisseur` 0,3 m |

Constructions employées, toutes dans l'EBNF (spécification §3) :
- `if … then … else` en tête d'un `let` ;
- `==` entre une énumération et une chaîne ;
- `for … in a .. b :` suivi d'un appel de terminal à bloc d'arguments ;
- argument positionnel `str` (valeur d'énumération) ;
- objet lié par `-> s` puis passé en positionnel ;
- gardes numériques et d'énumération.

Constructions absentes : rotation de repère, `sin`, `cos`, `pi`, récursion, ancre liée dans une
boucle. Les angles supérieurs à 360° sont admis : la bibliothèque réduit modulo 360 (RC-5).

---

## 8. Vérification contre le chargeur réel

### 8.1 Instrument

Programme hors dépôt, dans le scratchpad de la session :
`C:\Users\c_lau\AppData\Local\Temp\claude\s\718390378158\scratchpad\rg0\rg0_check.cpp`, et
l'esquisse `…\rg0\rose_roue_v2.grammar`, identique au §7.

- Le programme est compilé par MSVC 14.51 (`/std:c++17 /O2 /MD`) et lié à `cgarchi.lib` de
  `build/r0` (Release). Ce binaire a été construit le 2026-12-18 ; les fichiers
  `shape_grammar_core*` n'ont pas changé depuis leur dernier commit (`git status` vide sur ces
  fichiers).
- La bibliothèque `rose` y est **factice** : les déclarations sont celles du §2 (clés, unités,
  caractère requis, positionnels, objet `secteur`), et les implémentations se bornent à
  journaliser leurs arguments et à appliquer les refus RF-1, RF-3 à RF-6 et RF-8.
- Le programme appelle `LoadGrammar`, `Instantiate` et `Derive` (avec et sans contexte).

### 8.2 Résultats [M]

| Cas | Résultat |
|---|---|
| n = 12, `vide_sur_axe`, `region` | chargée, instanciée (`phi0` = 90) ; 16 appels, dans l'ordre et avec les arguments du §7.1 ; angles 90 à 420 par pas de 30 ; repère identité partout |
| n = 12, `rayon_sur_axe`, `region` | `phi0` = 105 ; angles 105 à 435 ; 16 appels |
| n = 12, `rayon_sur_axe`, `maillage`, `brisee` | 17 appels, `rose.extrusion` en dernier ; positionnel `"brisee"` reçu |
| n = 3, oeil 0 | garde `Oeil` fausse : pas de `rose.oeil` ; angles 90, 210, 330 |
| `niveau = 1 1` ajouté à `rose.pose` | clé facultative reçue, unité `1` |
| `membre = 0` | admis par le domaine ; dérivation sans refus |
| n = 2 | `parametre-domaine`, sujet `n` |
| diametre = `inf` | `parametre-type`, sujet `diametre` |
| oeil 0,4, membre 0,06 | `contrainte`, sujet `oeil`, l. 27 (le `require`) |
| sans contexte | `primitive`, sujet `rose.cadre`, l. 33 : le contexte vide arrive au terminal (`has_value()` faux) |
| `rose.pierre` répété | `primitive`, sujet `rose.pierre`, l. 49 (second appel) |
| `rose.pose` après `rose.pierre` | `primitive`, sujet `rose.pose` |
| `rose.compartiment("trilobee")` | `primitive`, sujet `rose.compartiment` (un littéral de chaîne est aussi admis en positionnel) |

**Cas négatifs** : chacun vérifie que le chargeur sait refuser la construction qu'il admet
ci-dessus.

| Variante de l'esquisse | Refus |
|---|---|
| `rose.compartiment(…) -> t` dans le `for` | `ancre-dupliquee`, sujet `t` |
| `angle = … ratio` | `type`, sujet `angle` (« unité attendue 'deg' ») |
| `angle = sin(phi0) deg` | `nom-inconnu`, sujet `sin` |
| `angle = pi deg` | `nom-inconnu`, sujet `pi` |
| `param oeil real 0..0.45 ratio = 0.1` | `declaration`, sujet `oeil` (« seule 'm' est admise ») |
| `angle = s deg` (objet en argument nommé) | `type`, sujet `angle` |
| clé `rotation` sur `rose.pose` | `type`, sujet `rotation` (clé inconnue) |
| `if phase == 1` | `type` (`==` sur `str` et `num`) |
| `let r_int` qui lit `phi0`, écrit après lui | `nom-inconnu`, sujet `phi0` |
| `Rose` appelé dans `Rose` | `recursion`, sujet `Rose` |
| `grammar rose-roue/v1` | `en-tete` |

### 8.3 Estimation du compte de sommets [E]

Script `…\scratchpad\rg0\counts_rg0.py`, qui applique la géométrie C2 de ce contrat, RC-2 et le
calcul de flèche du §2.2, aux défauts, pour n = 12 :

| Flèche f / Ø | 1e-3 | **2e-4 (C5 proposée)** | 5e-5 |
|---|---|---|---|
| Plein cintre : compartiment / cadre / œil / total | 15 / 60 / 24 / 264 | **31 / 120 / 60 / 552** | 58 / 228 / 108 / 1 032 |
| Brisée : total | 252 | **516** | 972 |

C'est un compte de sommets des calques `double`, sans Clipper2 : l'accrochage et le retrait des
colinéaires ne sont pas simulés.

---

## 9. Critères R1, R1b, R3 (b) et R3 (c), avec leur point de mesure

Règle de méthode (plan §2) : *un critère métrique nomme son point de mesure, calque `double` ou
région accrochée à la grille, et son référent exact.* Défauts QR-1 à QR-4 appliqués.

Notations :
- tous les cas emploient la grammaire `rose-roue/v2` embarquée, dérivée par `DeriveRose` ;
- 20 cas = n ∈ {6, 8, 12, 16, 24} × 2 phases × 2 têtes, autres paramètres aux défauts ;
- A_D = π · 100² ≈ 31 415,9 unités² (aire du disque canonique), seuil 1e-6 × A_D ≈ 0,0314 ;
- Rot(X) : rotation de 360°/n autour de l'origine ;
- les différences symétriques se calculent par `Xor` de Clipper2 (`ClipperD`) à la précision 8, la
  plus fine admise, soit une grille de 2⁻²⁷ ≈ 7,5e-9 unité. Leur biais propre est ≈ 2⁻²⁷ × le
  périmètre, soit moins de 1e-4 unité² **[E]**, négligeable devant les seuils.

| Critère | Point de mesure | Référent | Seuil |
|---|---|---|---|
| **R1 (a)** région valide | calque `pierre` (accroché), passé à `gothicRegionToPolygon2` | `ValidateContours` ; nombre d'anneaux d'aire positive et négative | sans défaut ; exactement 1 enveloppe et **n + 1** trous, sur les 20 cas |
| **R1 (b1)** symétrie | calque `champs` (`double`, non accroché) : réunion U de ses anneaux | U | aire(Xor(U, Rot(U))) < 1e-6 × A_D, sur les 20 cas |
| **R1 (b2)** symétrie | calque `pierre` (accroché) : P | périmètre total L de `pierre` × pas de grille (1/128) | aire(Xor(P, Rot(P))) ≤ L / 128, sur les 20 cas |
| **R1 (c1)** paramètres | rapport de `DeriveRose` | RC-6 | n ∈ {0, 1, 2}, `diametre` ∈ {`inf`, `-inf`, `nan`} : exactement une erreur, `InvalidParameter`, `parameter` = `n` ou `diametre` ; `maillage` nul |
| **R1 (c2)** membre nul | rapport de `DeriveRose` ; pour la garde, une grammaire de test au domaine de `membre` élargi à 0 | domaine de `membre` dans `rose-roue/v2` : 0,001..0,1 (RC-8, décision de l'utilisateur du 2026-12-18) | `membre` = 0 et `membre` juste sous 0,001 (nextafter) : exactement une erreur, `InvalidParameter`, `parameter` = `membre`, `maillage` nul ; `membre` = 0,001 : aucune erreur. Côté bibliothèque (qui admet `membre` ≥ 0), à `membre` = 0 : aucune erreur, `garde` renseigné, toute issue nommée admise, `NotNeeded` comprise ; avertissement correspondant enregistré si `garde` ≠ `NotNeeded` ; `RegionRepaired` 0 fois. Mesuré à n = 12 : plein cintre et trilobée `Insufficient` (région invalide), brisée `Applied` |
| **RC-1** phase | calques `champs` (`double`) et `pierre` (accrochée), n = 12, deux têtes, autres paramètres aux défauts | point P = (0 ; 100 (r_int + r_ext)) ; phi0 = 90° en `vide_sur_axe`, 90° + 180°/n en `rayon_sur_axe` | `vide_sur_axe` : P dans exactement un anneau de `champs` ; `rayon_sur_axe` : P dans aucun anneau de `champs` et dans `pierre` ; barycentre de surface du premier compartiment posé à l'angle phi0 ± 1e-9° |
| **R1 (d)** coût | `sommets.calques` (cadre + champs, `double`) à n = 12, défauts | — | Mesuré à la C5 **retenue** au registre. Seuil d'acceptation : ≤ 1 500. La plage [200 ; 1 500] sur C5 ∈ [5e-5 ; 1e-3] × Ø et la valeur par tête (§8.3 ; mesure de RG1 au registre, C5) sont des **prédictions**, pas des seuils. `sommets.pierre` et `sommets.maillage` rapportés à part, sans seuil |
| **R1b (a)** lobes | calque `champs` (`double`) : sommets de chaque arc de lobe | centre et rayon du cercle de lobe, calculés par la construction (C1) dans le repère local puis tournés par la même formule que l'anneau | écart \|d(sommet, centre) − rayon\| < 1e-9 × Ø = 2e-7 unité |
| **R1b (b)** tangence | **cercles de construction** (centres et rayons `double` rendus par la construction de C1), pas la polyligne : une tangence au milieu d'une corde s'écarterait de la flèche C5 (0,04 unité, ≈ 5 pas de grille) | tangence intérieure du cercle de lobe (c₂, r) au cercle de tête (c₁, R) | \|d(c₁, c₂) − (R − r)\| < 1e-9 × Ø |
| **R1b (c)** | calques `champs` et `pierre`, `tete = trilobee`, n ∈ {6, 8, 12, 16, 24} × 2 phases | — | R1 (a), (b1), (b2) et RC-1 (phase) inchangés |
| **R1b (d)** | rapport et calque `champs` | seuil **arrêté en RG3** (C1, sans source, Dt-155) : rayon de lobe < `membre` / 2 | cas reproductible : n = 12, oeil = 0,1, membre = 0,1, `tete = trilobee`, autres paramètres aux défauts (rayon de lobe 4,371 < 10 **[M]**) → exactement un `FeatureDropped`, `parameter` = `tete`, compartiment plein cintre. Témoin : défauts (membre = 0,019, lobe 9,39) avec `trilobee` → aucun `FeatureDropped` |
| **R3 (b)** détecteur | images de 1024 px : carré plein ; segments d'un pixel nommés (horizontal, vertical, diagonal, oblique de pente 0,44) | dimension de boîte de l'objet : 2 (carré), 1 (segment) | Carré plein : Ps ∈ [1,9 ; 2,05] ; chaque segment nommé : Ps ∈ [0,95 ; 1,1]. La dispersion de Ps selon l'angle d'un segment (0,949 à 1,031 mesuré de 0 à 90° ; 0,914 à 1,065 en comptage idéal) est une propriété de l'estimateur, consignée, **pas un critère** (décision de l'utilisateur, 2026-12-19) |
| **R3 (c)** partition | calques `pierre` et `verre` (accrochés) | aire du **cadre tel que tessellé**, accroché sur la même grille (QR-4) | \|aire(pierre) + aire(verre) − aire(cadre accroché)\| ≤ 1e-6 × A_D (seuil d'origine ; QR-4 ne change que le référent). Prédiction, au journal : ≤ 1e-12 × A_D, la partition étant exacte en arithmétique entière de Clipper2 **[H]**, à confirmer en R3 |

Le critère (c) d'origine prévoyait `RegionRepaired` : il est impossible par construction
[V] `architecture_gothic.h:166`. (c2) le remplace selon QR-2.

---

## 10. Ce qui reste hypothèse ou estimation

| # | Point | Statut | Ce qui le lèverait |
|---|---|---|---|
| H-1 | Domaine faisable de C2 (§2.1) : n de 3 à 39 aux défauts, 3 à 22 pour oeil = 0,05, 3 à 5 pour oeil = 0 ; seconde condition en défaut pour un grand œil | **[M] en RG1** aux bornes de la première condition et sur un cas de la seconde (`feasible_domain_of_the_compartment_matches_the_contract`) ; le balayage de la seconde reste [E] | — |
| H-2 | Compte de sommets des calques `double` à n = 12 : 552 (plein cintre), 516 (brisée) à f = 2e-4 × Ø | **[M] en RG1** sur la géométrie, **[M] en RG2** sur les calques (`sommets.calques`) | — |
| H-3 | Issue de la garde pour `membre = 0` | **[M] en RG2**, n = 12 : plein cintre `Insufficient` et région invalide (`RegionInvalid`) ; brisée `Applied` et région valide | Dt-151 (domaine de `membre`) |
| H-4 | `verre = cadre − pierre` partitionne exactement le cadre accroché | **[M] en RG2**, anticipée : écart 0 sur 10 cas, contre le cadre accroché par `Union` à la précision 2 | Instrument de R3 (c) |
| H-5 | Réduire l'angle modulo 360 avant la conversion ne dégrade pas (b1) | **[M] en RG2** : aire de Xor nulle à la précision 8 sur les 20 cas | — |
| H-6 | `extrudeToMesh` ne rend que des triangles sur une région à trous | **[M] en RG2** (RS-5) : triangles seulement à n = 12, deux têtes ; le terminal refuse toute autre face | — |
| H-7 | La garde `primitive` d'une bibliothèque réelle se comporte comme celle de la bibliothèque factice | **[M] en RG2** : `rose.pierre` répété et dérivation sans contexte donnent `primitive`, sujet = terminal | — |
