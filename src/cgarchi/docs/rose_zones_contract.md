# Contrat de `rose-zones/v2` et de l'extension R4 de la bibliothèque `rose` (lot R4-0)

**Plan** : `rose_r4_plan.md`, validé par l'utilisateur le 2026-12-19 : piste P1, F0 puis F1, T0,
défauts recommandés de QR4-1 à QR4-9, R4-4 inclus.
**Exécution** : `gothic_rose_windows_implementation.md` (journal §1.16, prédictions §2, registre §3,
dette §4.9).
**Contrat de base** : `rose_grammar_contract.md` (RG0), qui reste en vigueur pour tout ce que ce
document ne modifie pas : repère et unités (§1), contexte de dérivation (§3), ordre des appels et
refus RF-1 à RF-10 (§4), règle d'arrondi RC-3 (§5), `DeriveRose` et traduction RC-6 (§6).
**Langage** : `temple_grammar_language.md`. Ce contrat n'ajoute au langage aucun mot, aucune
construction, aucune catégorie d'erreur ; le noyau (`shape_grammar_core*`) n'est pas modifié.
**Base** : `a3017dc` + MVP de la rose (R0, RG0 à RG4, R3), non commités.

**Statuts** : **[V]** lu, avec `chemin:ligne` ; **[M]** mesuré, avec l'instrument ; **[E]** estimé,
avec la méthode et la marge ; **[H]** hypothèse, avec ce qui la confirmerait.

**Pourquoi un document distinct.** `rose_grammar_contract.md` est le contrat d'une grammaire
arrêtée, `rose-roue/v2`, dont le texte et les sorties ne doivent pas changer en R4 (critère R4-k).
Écrire R4 dans ce même document mêlerait deux grammaires dans chaque tableau et ferait relire la
roue à chaque lot de R4. Ce document-ci ne décrit que ce que R4 ajoute ou étend, et renvoie au
contrat de base pour le reste. Les deux amendements qu'il apporte au contrat de base (rôle
`RoseFieldRole::Spandrel`, identifiant `ecoincon`, et objet `secteur` à plusieurs anneaux, §3.3)
sont signalés dans l'en-tête de celui-ci.

---

## 1. Ce qui ne change pas (R4-k)

- `data/grammar_rose_wheel.grammar` : texte inchangé ; ses 30 cas de `DISABLED_dump_layers`
  identiques à 17 chiffres.
- `shape_grammar_core*` et `parameterized_gothic_rose*` : `git diff --stat` vide à chaque lot.
  **Réserve** : tant que `data/grammar_rose_wheel.grammar` et `parameterized_gothic_rose.{h,cpp}`
  ne sont pas suivis (`??`), `git diff --stat` ne peut pas échouer sur eux. Pour ces trois
  fichiers, le contrôle est leur empreinte sha256, consignée au journal (§1.16 de
  `gothic_rose_windows_implementation.md`) et recalculée à chaque lot.
- Le catalogue n'est pas touché en R4 (QR4-6) : `shape.gothic.rose_window` reste sur
  `rose-roue/v2`.
- Après R4, `rose-zones/v2` a sa propre entrée de catalogue, `shape.gothic.rose_zones` (RC-20,
  RC-21 ; journal §1.29). `parameterized_gothic_rose*` y gagne une base commune aux deux roses.
- Les extensions de la bibliothèque (§3) sont **compatibles** avec `rose-roue/v2` : clés
  facultatives nouvelles, valeur d'énumération nouvelle, terminaux nouveaux. La roue n'en emploie
  aucune.

---

## 2. Paramètres de `rose-zones/v2`

Repère canonique : cadre de diamètre 200, R = 100. Une unité canonique vaut 0,005 Ø, soit 0,048 m
à Ø 9,60 m.

### 2.1 Déclarations

Les défauts sont les valeurs du préréglage `paris-ouest` (§6), pour que la grammaire seule dérive la
rose de référence (D-5 ; D-27, option (b), **validée par l'utilisateur le 2026-12-20**). Un test
vérifie que le préréglage et les défauts coïncident (`preset_values_are_the_grammar_defaults`,
16 paramètres, `fond` et `ecoincons` compris **[M]**).

| Paramètre | Type, domaine | Défaut | Sens |
|---|---|---|---|
| `n_int` | `int` 3..24 | 12 | compartiments de la zone intérieure |
| `n_ext` | `int` 6..48 | 24 | compartiments de la zone extérieure ; `require n_ext == 2 * n_int` |
| `phase` | `enum { vide_sur_axe, rayon_sur_axe }` | `vide_sur_axe` | zone intérieure : compartiment, ou colonnette, sur l'axe vertical (RC-1). La zone extérieure suit : φ₀ ext = φ₀ int + 180°/n_ext |
| `tete` | `enum { plein_cintre, brisee, trilobee, trilobee_piedroits }` | `trilobee_piedroits` | tête des compartiments **des deux zones** (C2, C1, C1-P) |
| `lobe` | `real` 0,2..0,5 | 0,35 | C1-P : ρ = r / W, rayon des lobes rapporté à la demi-largeur de la tête à la naissance |
| `recouvrement` | `real` 0..1,5 | 1,06 | C1-P : κ = d / 2r, distance des centres de deux lobes voisins rapportée à deux rayons. κ < 1 : lobes sécants ; κ = 1 : tangents ; κ > 1 : non sécants, joints par un raccord (§4.2, Dt-177). Défaut : relevé de Paris, décision D-3 (c). Borne haute 1,5 sans source (RC-14) |
| `diametre` | `real` 0,01..1 000 `m` | 9,6 | diamètre du cadre, en mètres |
| `oeil` | `real` 0..0,45 | 0,078 | rayon du verre de l'œil, fraction de Ø (C4-P) ; 0 : pas d'œil |
| `anneau_oeil` | `real` 0,001..0,1 | 0,024 | largeur de l'anneau de l'œil, fraction de Ø |
| `colonnette` | `real` 0,001..0,1 | 0,0135 | largeur des colonnettes (membres radiaux des deux zones), fraction de Ø |
| `cle_interieure` | `real` 0..0,5 | 0,265 | rayon de la clé des têtes intérieures, fraction de Ø |
| `arcature` | `real` 0,001..0,1 | 0,0255 | largeur de l'arcature entre les zones (`fond = decale`), fraction de Ø |
| `fond_exterieur` | `real` 0..0,5 | 0,27 | rayon du fond en arc des compartiments extérieurs (`fond = arc`), fraction de Ø |
| `bord` | `real` 0,001..0,1 | 0,02 | largeur de l'anneau extérieur à la clé, fraction de Ø ; clé extérieure à 0,5 − `bord` |
| `fond` | `enum { arc, decale }` | `decale` | fond des compartiments extérieurs : arc (F0, R4-2) ou décalé de la tête intérieure (F1, R4-4) |
| `ecoincons` | `enum { aveugles, ajoures }` | `ajoures` | écoinçons extérieurs ; `ajoures` exige `fond = decale` |
| `epaisseur` | `real` 0,001..10 `m` | 0,3 | épaisseur de l'extrusion (RC-8 ; les profondeurs de Paris relèvent de R7) |
| `sortie` | `enum { region, maillage }` | `region` | comme `rose-roue/v2` |

Le préréglage et les défauts sont en F1 : `fond = decale`, `ecoincons = ajoures` (QR4-1, QR4-4,
D-27). F0 se demande explicitement (`fond = arc`, `ecoincons = aveugles`) ; `fond = arc` seul est
refusé par la contrainte de `ecoincons` (§2.2). Aux défauts, `rose svg --grammar rose-zones/v2`
écrit les mêmes calques que `--preset paris-ouest`, au `<title>` près **[M]** (journal §1.27).

**Unités.** Un paramètre `real` n'admet que l'unité `m` ou aucune [V]
`shape_grammar_core_language.cpp:1051-1057` : les rapports s'écrivent sans unité.
`lobe` et `recouvrement` sont passés aux terminaux sous l'unité `ratio`, et non `1` : le noyau
arrondit à l'entier toute valeur d'unité `1` et refuse en `evaluation` au-delà de 1e-9
[V] `shape_grammar_core.cpp:493-499`. `ratio` désigne alors un rapport sans dimension dont le
dénominateur est nommé par la clé (W, 2r), et non une fraction de Ø : c'est la convention RC-12 du
registre. Le noyau ne lit pas `ratio` : il ne fait que comparer l'unité écrite à l'unité déclarée.
La bibliothèque de la colonne emploie déjà `ratio` pour un rapport sans dimension (`elancement`)
[V] `shape_grammar_column.cpp:447`.

### 2.2 Contraintes

Dans l'ordre du fichier (le noyau rend la première en défaut, sujet nommé) :

| `require` | Sujet | Pourquoi |
|---|---|---|
| `n_ext == 2 * n_int` | `n_ext` | QR4-8 : les colonnettes intérieures tombent sur des colonnettes extérieures, une colonnette extérieure sur l'axe de chaque compartiment intérieur |
| `tete != "trilobee_piedroits" or lobe > 1 / (1 + 2 * recouvrement)` | `lobe` | lobe de tête au-dessus des lobes latéraux, condition **suffisante** pour tout κ (flancs parallèles, 1/cos α ≥ 1) ; voir §4.2 |
| `tete != "trilobee_piedroits" or n_int > 3 or recouvrement > 1` | `n_int` | à n = 3 et κ ≤ 1, C1-P n'a aucun ρ admis : la borne basse du `require` précédent atteint ou dépasse la borne haute de RF-12 (§3.4) |
| `r_oeil < cle_interieure`, `r_oeil = oeil + anneau_oeil` | `anneau_oeil` | zone intérieure non vide |
| `fond == "decale" or (cle_interieure < fond_exterieur and fond_exterieur < r_cle)`, `r_cle = 0.5 - bord` | `fond_exterieur` | F0 : fond extérieur entre la clé intérieure et la clé extérieure |
| `fond == "arc" or cle_interieure + arcature < r_cle` | `arcature` | F1 : zone extérieure non vide |
| `ecoincons == "aveugles" or fond == "decale"` | `ecoincons` | les écoinçons se construisent sur la paire décalée (§4.4) |

**Domaine inexprimable en `require`.** Le langage n'a ni `sin` ni `cos` : les conditions qui
dépendent de l'angle d'un compartiment (faisabilité de C2, contrat de base §2.1 ; bornes exactes
de C1-P, §4.2) sont refusées par le terminal en `primitive`, comme pour la roue (RC-8, Dt-145).

---

## 3. Bibliothèque `rose` étendue

### 3.1 Terminaux

« Lot » : lot qui l'implémente. Les terminaux inchangés ne sont pas répétés (contrat de base §2).

| Terminal | Positionnels | Clés nommées (unité, requis) | Objet rendu | Lot | Changement |
|---|---|---|---|---|---|
| `rose.compartiment` | `tete` : `str` | `compte` (1), `rayon_interieur` (ratio), `rayon_exterieur` (ratio), `membre` (ratio), **`lobe` (ratio, facultatif)**, **`recouvrement` (ratio, facultatif)** | `rose.secteur` | R4-1 | valeur `trilobee_piedroits` (C1-P, §4.2) ; clés `lobe` et `recouvrement`, requises pour cette tête et ignorées pour les autres |
| `rose.pose` | `s` : `rose.secteur` | `angle` (deg), `niveau` (1, facultatif) | — | R4-1 | ajoute **un champ par anneau** du secteur, chacun avec le rôle porté par le secteur (§3.3) |
| `rose.couple` | `si` : `rose.secteur`, `tete` : `str` | `compte` (1), `rayon_exterieur` (ratio), `arcature` (ratio), `membre` (ratio), `lobe` (ratio, facultatif), `recouvrement` (ratio, facultatif) | `rose.secteur` | déclaré en R4-2, **construit en R4-4** (RF-19 retiré) | nouveau (F1, §4.3) : paire de compartiments extérieurs dans le repère de l'axe de `si`, fond décalé de la tête de `si` |
| `rose.ecoincon` | `sp` : `rose.secteur` | `rayon_exterieur` (ratio), `membre` (ratio) | `rose.secteur` | déclaré en R4-2, **construit en R4-4** (RF-19 retiré) | nouveau (§4.4) : les deux écoinçons d'une paire, rôle `RoseFieldRole::Spandrel` (identifiant `ecoincon`) |

`rose.cadre`, `rose.oeil`, `rose.pierre` et `rose.extrusion` sont inchangés. `rose.oeil` admet déjà
`niveau` et un nombre d'appels non borné [V] `rose_grammar_contract.md:182-183`. Le cadre n'a pas
de règle de PPCM : la grammaire lui passe `compte = n_ext`, multiple de `n_int` ; RC-2 donne alors
un cercle invariant par les rotations des deux zones.

### 3.2 Rôles et niveaux

| Rôle (`RoseFieldRole`) | Écrit par | Nouveau |
|---|---|---|
| `Eye` (`oeil`) | `rose.oeil` | — |
| `Compartment` (`compartiment`) | `rose.pose` d'un secteur rendu par `rose.compartiment` ou `rose.couple` | — |
| `Spandrel` (`ecoincon`) | `rose.pose` d'un secteur rendu par `rose.ecoincon` | **oui** (R4-4) |

**`niveau`** est donné par la grammaire ; la bibliothèque le recopie dans `RoseField.level` sans
l'interpréter. Convention de `rose-zones/v2` :

| `niveau` | Champs |
|---|---|
| 0 | œil |
| 1 | compartiments de la zone intérieure |
| 2 | compartiments de la zone extérieure (F0 : `rose.compartiment` ; F1 : paires de `rose.couple`) |
| 3 | écoinçons (R4-4) |

`rose-roue/v2` ne passe pas `niveau` : tous ses champs restent au niveau 0, sans changement.
Le niveau marque la **zone** d'un champ. Les niveaux des membres (R7) se déduiront des champs
qu'ils séparent **[H]**, à confirmer en R7.

### 3.3 Objet `rose.secteur` (amendement du contrat de base, §2)

L'objet devient : une liste d'anneaux `double` dans le repère local d'axe +Y, un rôle, le `compte`
qui l'a construit, et, pour une tête, ses cercles de construction (`RoseArc`) et l'anneau dont le
décalage F1 a besoin. Un secteur de `rose.compartiment` a un anneau ; une paire de `rose.couple`,
deux ; un secteur de `rose.ecoincon`, deux (§4.4). `rose.pose` tourne chaque anneau de
`angle − 90°` (RC-5) et l'ajoute à `champs`, dans l'ordre de la liste. Aucun objet n'entre dans le
contexte (contrat de base §3).

**Implémenté en R4-1** : `rose::RoseSector` (liste d'anneaux, chaque anneau avec ses `RoseArc`) et
`rose::posed (const RoseSector &, double)`, qui pose chaque anneau comme seul, dans l'ordre, et
refuse un secteur sans anneau, un anneau de moins de 3 sommets ou un angle non fini ; l'objet de
la bibliothèque porte en plus le rôle et le `compte`. L'anneau dont F1 a besoin n'est pas désigné :
un secteur de `rose.compartiment` n'en a qu'un ; `rose.couple` (R4-4) fixera ce qu'il lit.

**Implémenté en R4-4** (journal §1.25, registre RC-19) : l'objet porte son genre (compartiment,
paire, écoinçons) et la forme du compartiment de sa couronne (`rose::CompartmentShape` : tête après
la chute, compte, rayons, membre). `rose.couple` lit la forme de `si`, pas un anneau : le décalage F1
est analytique. `rose.ecoincon` lit la tête et le compte de la paire. Un secteur d'écoinçons peut être
vide (chute) ; `rose.pose` n'en pose alors aucun champ.

### 3.4 Domaines vérifiés par les terminaux

En plus du contrat de base §2.1 :

| Terminal | Contrôle (refus si faux) |
|---|---|
| `rose.compartiment`, tête `trilobee_piedroits` | `lobe` et `recouvrement` présents (RF-11) ; finis ; κ > 0 (κ ≥ 1 admis, D-3) ; ρ > 0 ; ρ (2κ + 1 / cos α) > 1, lobe de tête au-dessus des lobes latéraux ; ρ < cos α / (1 + cos α), lobes latéraux disjoints l'un de l'autre (RF-12) ; α = 180°/`compte`. Puis les refus de C2 sur la naissance (au-dessus du fond, corde ≥ `kMinHeadWidth`), et le point de tangence T+ = (x_l + r cos α, y_n − r sin α) strictement au-dessus du coin du fond, sinon refus « naissance de la tête sous le fond : point de tangence… » (R4-1, **D-14, validée par l'utilisateur le 2026-12-19** : le flanc de C1-P monte jusqu'à T+, sous la naissance). Puis, dans la géométrie (`gothic_rose.cpp`, `jambGeometry`), en `double` : lobe latéral entier dans le cercle de la clé, \|c±\| + r ≤ `rayon_exterieur` + `kJambContainmentTolerance` (1e-12 Ø), sinon « lobe lateral au-dela du rayon exterieur » (**RF-17**) ; contour de tête (lobes et raccords C13) à une distance de l'origine ≥ `rayon_interieur`, sinon « contour de la tete sous le rayon interieur » (**RF-18**) (R4-1, revue, **D-17, validée par l'utilisateur le 2026-12-19**) |
| `rose.couple` | `si` rendu par `rose.compartiment` (RF-14) ; `compte` = 2 × compte de `si` (RF-13) ; `tete` comme `rose.compartiment` (RF-11, chute) ; 0 < `rayon_exterieur` ≤ 0,5 ; `arcature` > 0 et `membre` ≥ 0, finis ; `membre` = membre de `si` ; décalage de la tête de `si` sous les têtes extérieures (RF-15) ; redent à intersection unique ; fond coupé une fois par chaque flanc (R4-4, `rose::offsetPair`) |
| `rose.ecoincon` | `sp` rendu par `rose.couple` (RF-16) ; 0 < `rayon_exterieur` ≤ 0,5 ; `membre` ≥ 0 ; `membre` > membre de la paire / 2 ; tête dilatée qui coupe l'axe de la colonnette et atteint le cercle (R4-4, `rose::pairSpandrels`) ; chutes : §4.4 |

**Les deux conditions de RF-12 sont nécessaires, pas suffisantes**, pour tout κ, κ ≥ 1 compris.
Entre la borne basse de RF-12 et ρ = 1/(1 + 2κ), le lobe de tête descend au niveau des lobes
latéraux : ceux-ci sortent du cercle de la clé (et du cadre pour n ≤ 6), et le contour de tête peut
descendre sous le fond, qui le coupe alors. Cas mesurés en revue de R4-1, sans refus avant RF-17 et
RF-18 **[M]** (`tu_cgarchi_gothic_rose.cpp`, `jamb_trefoil_out_of_its_domain_is_refused_by_name`) :
(n = 3, 54..96, ρ = 0,2445, κ = 1,06), \|c±\| + r = 106,71 ; (4, 42,096721..53, 0,2856, 1,06) et
(5, 81,781479..96, 0,2403, 1,5), anneau non simple. RF-17 et RF-18 complètent le domaine :
- RF-17, lobe latéral dans le cercle de la clé : \|c±\| + r ≤ `rayon_exterieur`. Le lobe de tête
  y est par construction (clé à `rayon_exterieur`), les raccords C13 aussi (segments entre points du
  disque) ;
- RF-18, contour de tête hors du cercle du fond : sur chaque arc de tête, le point le plus proche de
  l'origine est une extrémité, car le point du cercle le plus proche de l'origine (dans la direction
  de c± ou de c₀ vers l'origine) est hors de l'arc ; la distance minimale est donc celle de T+, de la
  fin du lobe latéral, du début du lobe de tête et, avec le raccord, des deux segments [fin, M] et
  [M, début] (projection bornée). Le fond est entre les flancs, comme la tête : un point de tête
  sous `rayon_interieur` le coupe.

Les deux conditions de RF-12 elles-mêmes restent justes pour κ ≥ 1 :
- Existence du lobe de tête : y₀ − y_n = √((2κr)² − x_l²) exige 2κr > x_l, soit ρ (2κ + 1/cos α) > 1.
  Le calcul ne suppose rien sur le signe de κ − 1 (§4.2, étape 4).
- Disjonction des lobes latéraux : 2 x_l > 2r, soit ρ < cos α / (1 + cos α). Elle ne dépend pas de κ.
- κ ne fixe que la relation entre le lobe de tête et les lobes latéraux : sécants (κ < 1), tangents
  (κ = 1) ou séparés d'un jeu 2 (κ − 1) r (κ > 1). Ce jeu est franchi par un raccord (§4.2, étape 6,
  Dt-177).

Bornes de RF-12 en fonction de n, à κ = 1,06 [E] (`d3check.py`, forme close du §4.2, chemin au §4.2) :

| n | 3 | 4 | 6 | 8 | 12 | 16 | 24 | 48 |
|---|---|---|---|---|---|---|---|---|
| ρ > | 0,2427 | 0,2829 | 0,3054 | 0,3123 | 0,3169 | 0,3185 | 0,3196 | 0,3203 |
| ρ < | 0,3333 | 0,4142 | 0,4641 | 0,4802 | 0,4913 | 0,4951 | 0,4979 | 0,4995 |

Le `require` de la grammaire, ρ > 1/(1 + 2κ) = 0,3205 à κ = 1,06, est plus strict que la borne basse
du terminal pour tout n ≥ 3 : la borne basse de RF-12 n'est atteinte que par une grammaire
externe. Il est aussi plus strict que RF-17 sur la grille n = 3 à 48, κ = 0,3 à 1,5 au pas de 0,012,
clés 53 et 96, membre 0, 2,7 et 5 : à ρ = 1/(1 + 2κ), \|c±\| + r reste sous la clé d'au moins 0,022
**[E]** (forme close, `…\scratchpad\r41fix\rf17_vs_require.py`). Borne basse admise par la
bibliothèque (RF-17), mesurée par bissection **[M]** (`jamb_trefoil_compartment_at_n3_and_at_the_lowest_admitted_lobe_is_simple`) :
0,319798 (n = 24, 54..96, κ = 1,06) ; 0,317605 (12, 20,4..53, 1,06) ; 0,330187 (6, 54..96, 0,95) ;
0,250260 (3, 20,4..53, 1,06) ; 0,249901 (48, 54..96, 1,5). RF-18 dépend de `rayon_interieur` : le
`require` sur ρ ne l'implique pas. La borne haute ne s'écrit pas en `require` : `lobe = 0,5` est refusé par le terminal pour
tout n.

**n = 3.** La borne haute vaut alors cos 60° / (1 + cos 60°) = 1/3. Le `require` exige ρ > 1/(1 + 2κ),
qui est ≥ 1/3 pour tout κ ≤ 1 : à κ ≤ 1, `n_int = 3` avec `trilobee_piedroits` n'a **aucun** ρ
admis, le terminal refuse toujours (RF-12). Pour κ > 1, le domaine est l'intervalle
]1/(1 + 2κ) ; 1/3[, soit ]0,3205 ; 0,3333[ à κ = 1,06 : il n'est pas vide, mais le défaut ρ = 0,35 en
sort, et `n_int = 3` aux autres défauts est refusé par le terminal. La grammaire écarte le cas
vide pour tout ρ par `require tete != "trilobee_piedroits" or n_int > 3 or recouvrement > 1 : n_int`
(§2.2), sans toucher au domaine des autres têtes ; un ρ hors de l'intervalle à κ > 1 reste refusé
par RF-12. Dans l'intervalle, D-14 et RF-18 refusent encore selon le fond : à n = 3, fond 54 et
clé 96, aucun ρ n'est admis à κ = 1,06 **[E]** (forme close, `…\scratchpad\r41fix\scan3.py`) ; à
fond 20,4 et clé 53, ρ = 0,3 est admis et le compartiment est simple **[M]**.

---

## 4. Géométrie (proposée ; arrêtée par le lot indiqué)

### 4.1 Zones, F0 (R4-1, R4-2)

- Zone intérieure : compartiment C2 inchangé, `compte` = n_int, de `r_oeil` à `cle_interieure`,
  posé à φ₀ int + 360 k / n_int.
- Zone extérieure, F0 : compartiment C2 de `compte` = n_ext, de `fond_exterieur` à 0,5 − `bord`,
  posé à φ₀ ext + 360 k / n_ext, φ₀ ext = φ₀ int + 180° / n_ext.
- Symétrie : D_{n_ext} sur la zone extérieure, D_{n_int} sur l'ensemble.
- Le fond en arc coupe l'arcature : à P, le plus petit écart entre l'arc de rayon 54 et le lobe de
  tête intérieur est de **1,17** unité, au coin de la colonnette extérieure posée sur l'axe
  (x = 1,35, à ≈ 16° de l'axe vu du centre du lobe), contre 5,1 relevés **[E]**. Méthode :
  balayage de l'arc au pas de 1e-4 pour x ≥ 1,35, distance au cercle du lobe de tête intérieur, forme
  close du §4.2 ; κ = 1,06 : centre (0 ; 49,251), r = 3,749, écart 1,172 ; κ = 0,95 : centre
  (0 ; 49,084), r = 3,916, écart 1,166. Script :
  `C:\Users\c_lau\AppData\Local\Temp\claude\s\718390378158\scratchpad\r4fix\d3check.py`. La région
  reste valide (≈ 150 pas de la grille de 1/128) ; l'écart au relevé est celui que le plan accepte
  pour F0 (jusqu'à 2,5 unités sur le fond).

### 4.2 Tête C1-P, `trilobee_piedroits` (R4-1)

Repère local du compartiment, axe +Y, α = 180°/n. Demi-largeur entre les flancs à l'ordonnée y :
h(y) = y tan α − m / (2 cos α), m = `membre` (contrat de base §2.2).

1. **Naissance** à y_n ; W = h(y_n) ; r = ρ W.
2. **Lobes latéraux** : centres c± = (±x_l, y_n), tangents aux flancs : (W − x_l) cos α = r, soit
   x_l = W − r / cos α.
3. **Lobe de tête** : centre c₀ = (0, y₀), rayon r, **clé** en y₀ + r = `rayon_exterieur` (× 200).
4. **Recouvrement** : |c₀ − c±| = 2κr, soit y₀ − y_n = √((2κr)² − x_l²). Il existe si et seulement si
   2κr > x_l, c'est-à-dire ρ (2κ + 1/cos α) > 1, quel que soit κ par rapport à 1.
5. **Forme close** : avec K = √((2κρ)² − (1 − ρ/cos α)²) + ρ, la clé donne
   y_n (1 + K tan α) = R_clé + K m / (2 cos α).
6. **Redents.** Contour : flanc jusqu'au point de tangence T± = c± + r (± cos α, − sin α), soit
   T+ = (x_l + r cos α, y_n − r sin α) et T− = (−x_l − r cos α, y_n − r sin α) ; arc du lobe latéral
   de T au redent ; arc du lobe de tête d'un redent à l'autre par la clé ; puis symétrique. Le
   redent dépend de κ :
   - κ < 1 : intersection de c₀ et de c± (lobes sécants) ;
   - κ = 1 : point de tangence des deux lobes, redent d'angle nul ;
   - κ > 1 : les lobes sont séparés d'un jeu 2 (κ − 1) r, franchi par un **raccord** entre l'arc du
     lobe latéral et celui du lobe de tête. Aucune source ne le fixe : construction **C13**, proposée
     en R4-1, **décision D-13 validée par l'utilisateur le 2026-12-19** (ci-dessous ; registre C13,
     Dt-177). À P (κ = 1,06), le
     jeu vaut 0,43 unité à l'extérieur, 0,45 à l'intérieur : 2 × 0,06 × r, r mesuré sur la géométrie
     construite et d/2r = κ vérifié à 1e-12 **[M]** (journal §1.17).

   **Raccord C13 (κ > 1), validé (D-13).** Soit M le milieu de [c±, c₀] et u le vecteur unitaire de c± vers
   c₀. De M, à la distance κr de chaque centre, on mène à chaque lobe sa tangente du côté extérieur
   (celui de la clé et du flanc). Chaque lobe s'arrête à son point de contact, à l'angle
   δ = arccos(1/κ) de u autour de son centre, et se raccorde à M par ce segment de tangente, de
   longueur r √(κ² − 1). Le redent est le sommet M, d'angle **180° − 2 arcsin(1/κ)**.
   - **Pourquoi celle-là.** C'est la seule des constructions examinées qui donne un redent pointu et
     soit continue en κ = 1 : à κ → 1⁺, les points de contact et M se confondent avec le point de
     contact des deux lobes, et l'angle tend vers 0, comme le redent sécant à κ → 1⁻
     (180° − 2 arcsin κ). La famille est symétrique en κ ↔ 1/κ : le redent C13 à κ = 1,06 (38,7°) a
     l'angle du redent sécant à κ = 1/1,06 = 0,943 ; à P, le redent sécant de κ = 0,95 en a 36,4°.
     Le contour reste tangent (G1) aux points de contact : le redent est le seul angle vif du
     raccord. Construction au compas et à la règle (tangente menée d'un point, cercle de Thalès),
     en forme close, sans résolution numérique.
   - **Écartées.** (i) Segment le long de [c±, c₀] entre les deux cercles : redent tronqué, plat de
     largeur 2 (κ − 1) r entre deux angles droits, pas pointu. (ii) Tangente commune extérieure :
     comble le creux, aucun redent. (iii) Arc tangent aux deux lobes (congé) : creux lisse, aucun
     redent. (iv) Tangentes menées d'un autre point Q de la médiatrice de [c±, c₀] : un paramètre de
     plus, sans source, et discontinu en κ = 1 sauf si Q = M. (v) Prolonger chaque lobe jusqu'à
     l'intersection de ses tangentes aux points les plus proches : ces tangentes sont parallèles
     (toutes deux perpendiculaires à u), sans intersection.
   - **Conséquences.** R4-a : le redent garde un angle aigu non nul pour κ ≠ 1 (31,9° à 1,04,
     38,7° à 1,06, 96,4° à 1,5) ; à κ = 1, angle nul, pierre accrochée valide sans garde sur une
     couronne de n = 12 et 24 **[M]** (journal §1.17), mesure à refaire sur `rose-zones/v2` en R4-2.
     R4-d : le raccord ajoute deux sommets par redent, hors des arcs : les tolérances de R4-d portent
     sur les arcs et ne changent pas ; le raccord a ses propres contrôles (M à 1e-12 Ø, segments
     tangents à 1e-9 Ø, angle à 1e-9 rad). κ = 1 relève de la branche sécante : un seul sommet de
     redent, commun aux deux arcs, sans segment de longueur nulle. Il en va de même pour κ > 1
     tant que le jeu 2 (κ − 1) r est sous `kJambJoinMinGap` = 1e-12 Ø : le sommet commun est M, à
     (κ − 1) r < 0,5e-12 Ø des deux cercles. Au-delà, l'angle du redent, 2 arcsin(√(κ² − 1)/κ),
     et l'écart entre les deux segments du raccord restent loin de l'arrondi des coordonnées. Un
     seuil sur la longueur r √(κ² − 1) des segments ne suffit pas : à 1e-9 Ø et κ = 1 + 2,2e-16, le
     raccord est posé dès r ≥ 9,5 et l'anneau se recoupe (56 cas sur le balayage de la revue)
     **[M]**.
7. **Chute** : r < `membre` / 2 → plein cintre et `FeatureDropped` (`tete`), comme C1 (Dt-155,
   critère R4-f).

La construction est symétrique par rapport à l'axe. La tête `trilobee` (C1) n'est pas modifiée :
son `static_assert` sur r/R = 1/2 reste [V] `gothic_rose.h:59`.

**Ce que donne C1-P pour P [E]** (forme close ci-dessus et bissection indépendante sur y_n, écart
≤ 2e-15 ; m = 2,7 ; script
`C:\Users\c_lau\AppData\Local\Temp\claude\s\718390378158\scratchpad\r4fix\d3check.py`). Seuil de
R4-g : lobe 3,3 ± 0,4, soit r ≤ 3,70.

| Tête | (ρ, κ) | y_n | r | flèche (clé − y_n) | Relevé (plan §1.2) | R4-g |
|---|---|---|---|---|---|---|
| extérieure, n = 24, clé 96 | (0,35 ; 1,06), **retenue (D-3 c)** | 88,65 | **3,61** | **7,35** | r ≈ 3,3 (2,7 à 3,5) ; flèche ≈ 7,2 ; centres latéraux à ≈ 88,8 | vert prédit (3,61 ≤ 3,70) |
| extérieure, n = 24, clé 96 | (0,35 ; 0,95), écartée (D-3 a) | 90,67 | 3,7015 | 5,33 | idem | **rouge** (3,7015 > 3,70) |
| extérieure, n = 24, clé 96 | (0,32 ; 1,21), ajustement libre sur (r, flèche) | 88,80 | 3,31 | 7,20 | idem | vert |
| intérieure, n = 12, clé 53 | (0,35 ; 1,06), retenue | 45,19 | **3,75** | 7,81 | r ≈ 2,7 ; lobe central surhaussé, avec un col | hors R4-g ; écart + 1,05 sur r, non corrigé (D-4, Dt-167) |
| intérieure, n = 12, clé 53 | (0,35 ; 0,95), écartée | 46,97 | 3,916 | 6,03 | idem | — |

- À κ = 1,06, la tête extérieure reproduit la naissance relevée (88,65 contre ≈ 88,8) et la flèche à
  0,15 près ; r reste au-dessus du relevé (3,61 contre 3,3), dans le seuil de R4-g.
- L'ajustement libre (moindres carrés sur r et la flèche, grille ρ au pas de 0,001 et κ au pas de
  0,001) donne ρ ≈ 0,32, κ ≈ 1,21 : κ sort alors de la plage relevée (1,04 à 1,08). La décision
  garde κ dans le relevé et ρ = 0,35.
- La flèche est mal conditionnée près de la borne de domaine : à κ = 0,95 et n = 24, elle passe de
  4,41 à 7,75 quand ρ va de 0,345 à 0,38, alors que r ne bouge que de 3,69 à 3,90.
- **D-3 tranchée par l'utilisateur le 2026-12-19 : issue (c)**, κ = 1,06, ρ = 0,35 (journal §1.16).
  C'est une convention au registre (C1-P), calée sur le relevé, pas une restitution : le raccord
  des lobes non sécants est proposé en R4-1 (C13 ci-dessus), D-13 validée par l'utilisateur le
  2026-12-19.
- **Mesuré en R4-1 [M]** sur la géométrie construite (`jambTrefoilCompartment`, cercles de
  construction émis ; test `jamb_trefoil_heads_of_paris_west_match_the_predicted_values`) : tête
  extérieure r = 3,608120, flèche 7,353266, y_n = 88,646734 ; tête intérieure r = 3,748626, flèche
  7,812389, y_n = 45,187611. Écart à la forme close de R4-0 : sous 1e-6 sur les trois grandeurs.

### 4.3 Paire extérieure F1, `rose.couple` (R4-4)

Dans le repère de l'axe de `si` (+Y), deux compartiments symétriques l'un de l'autre, d'axes à
±180°/n_ext :
- flancs : ceux d'un compartiment C2 de `compte` = n_ext ; le flanc commun est la colonnette
  extérieure posée sur l'axe de `si`, les deux autres prolongent les colonnettes intérieures ;
- tête : `tete`, clé à `rayon_exterieur`, comme `rose.compartiment` ;
- fond : décalage **analytique**, de largeur `arcature`, du contour de la tête de `si` (arcs
  concentriques de rayon r + `arcature`, droites des flancs décalées, intersections aux redents),
  coupé par les flancs.
Symétrie : D_{n_int} (et non D_{n_ext}) ; un compartiment extérieur n'est pas symétrique par rapport
à son propre axe. RC-3 reste intact : les anneaux sont `double`, l'accrochage reste dans
`rose.pierre`.

**Implémenté en R4-4** (journal §1.25, registre C16, D-29 **validée par l'utilisateur le 2026-12-20**) : décalage analytique de la
moitié droite du contour de tête ; coupe au redent par l'intersection unique des deux décalages
qui l'encadrent ; onglet à la pointe de l'arc brisé ; flancs du compartiment droit : celui qui
prolonge le flanc intérieur, puis le flanc commun x = `membre`/2 ; tête extérieure de
`rose.compartiment` sans fond. R4-e : arcature normale à 8e-15 près sur 416 sommets **[M]**. Aux
défauts, fond de 53,448 à 58,012 (R4-g, haut hors du relevé de 0,81, Dt-194).

### 4.4 Écoinçons, `rose.ecoincon` (R4-4)

Dans le repère de l'axe de la paire : deux vides, centrés l'un sur l'axe (entre les têtes de la
paire), l'autre à +180°/n_int (entre la paire et la paire voisine, obtenue par réflexion). Chaque
vide est le disque de rayon `rayon_exterieur` moins les têtes voisines dilatées de `membre`.
Posée n_int fois, la paire d'écoinçons donne n_ext vides, de rôle `RoseFieldRole::Spandrel` (identifiant `ecoincon`), niveau 3.
- Un vide vide n'est pas émis : `FeatureDropped`, paramètre `ecoincons`. **Arrêté en R4-4** (D-28,
  **validée par l'utilisateur le 2026-12-20** ; registre C17) : vide vide (têtes dilatées jointes au-delà de `rayon_exterieur`, ou sur
  lui à `kOffsetTolerance` près, journal §1.26) ou de
  moins de 0,04 de haut (diamètre de l'ouverture de la garde de `rose.pierre`) → chute ; configurations
  dégénérées (vide non simple) → refus nommés.
- `membre` reçoit `colonnette` dans la grammaire : la largeur de la pierre entre la tête et
  l'écoinçon n'a pas été relevée (Dt-170).

---

## 5. Refus nommés

Refus de terminal : `std::invalid_argument` préfixée du terminal, catégorie `primitive` (contrat
de base §4). Les refus RF-1 à RF-10 s'appliquent aux terminaux nouveaux.

| # | Situation | Détecté par | Issue |
|---|---|---|---|
| RF-11 | `trilobee_piedroits` sans `lobe` ou sans `recouvrement` | `rose.compartiment`, `rose.couple` | `primitive`, « lobe requis pour trilobee_piedroits » |
| RF-12 | C1-P hors domaine (§3.4) | idem | `primitive`, motif nommant la clé (`lobe` ou `recouvrement`) et la borne |
| RF-13 | `rose.couple` : `compte` ≠ 2 × compte de `si` | `rose.couple` | `primitive`, « compte = … different de 2 x compte du compartiment interieur (…) » (R4-4) |
| RF-14 | `rose.couple` sur un secteur qui n'est pas un compartiment | `rose.couple` | `primitive`, « si : secteur qui n'est pas un compartiment » (R4-4) |
| RF-15 | Décalage de largeur `arcature` au niveau des têtes extérieures : un point du fond à une distance de l'origine ≥ celle du sommet de tête extérieure le plus proche | `rose.couple` | `primitive`, « arcature : fond decale au niveau des tetes exterieures », avec les deux distances (R4-4) |
| RF-16 | `rose.ecoincon` sur un secteur qui n'est pas une paire | `rose.ecoincon` | `primitive`, « sp : secteur qui n'est pas une paire » (R4-4) |
| RF-17 | C1-P : lobe latéral hors du cercle de la clé, \|c±\| + r > `rayon_exterieur` + 1e-12 Ø (§3.4) | `gothic_rose` (`jambTrefoilHead`, `jambTrefoilCompartment`), donc `rose.compartiment`, `rose.couple` | `primitive`, « lobe lateral au-dela du rayon exterieur », avec \|c±\| + r et la clé |
| RF-18 | C1-P : contour de tête à une distance de l'origine < `rayon_interieur` (§3.4) | idem | `primitive`, « contour de la tete sous le rayon interieur », avec la distance et le rayon |
| RF-19 | `rose.couple` ou `rose.ecoincon` appelé avant R4-4 (`fond = decale`, avec ou sans `ecoincons = ajoures`) | `rose.couple`, `rose.ecoincon` (R4-2) | `primitive`, « fond = decale non disponible : la paire exterieure a fond decale n'est pas construite (fond = arc seul) », ou « ecoincons = ajoures non disponible… » ; `ConstructionFailed` par `DeriveRose` ; CLI : code 1. **Retiré en R4-4** (**D-18, validée par l'utilisateur le 2026-12-19**) : `rose.couple` et `rose.ecoincon` construisent |
| — | Contraintes du §2.2 | noyau (`Instantiate`) | `contrainte`, sujet du `require` ; `InvalidParameter` par `DeriveRose` (RC-6) |

Préréglage et CLI : §6.3 et §8.

---

## 6. Préréglage `data/rose_preset_paris_ouest.params` (R4-3)

### 6.1 Format

- Texte UTF-8, une entrée par ligne : `nom = valeur`. Les blancs autour du nom et de la valeur sont
  retirés ; la valeur va jusqu'à la fin de la ligne.
- Une ligne vide, ou dont le premier caractère non blanc est `#`, est ignorée. Il n'y a pas de
  commentaire en fin de ligne : une valeur peut contenir `#`.
- **Clés de description**, réservées :
  - `nom` : identifiant du préréglage, requis ;
  - `grammaire` : identifiant de la grammaire, requis ;
  - `restitution` : `approchee`, requis ; seule valeur admise en R4 ;
  - `source` : référence d'une source, au moins une, répétable, dans l'ordre du fichier.
- Toute autre clé est un **paramètre** de la grammaire, donné au plus une fois, sa valeur passée en
  texte comme `--param` (`GrammarParameters`). C'est l'instanciation qui la valide.
- Chargeur de la bibliothèque, sur le patron de `LoadRoseGrammar` :
  `RosePreset LoadRosePreset (std::string_view text, const std::string &source)`, qui rend
  `{nom, grammaire, restitution, sources, parametres}` et lève `std::invalid_argument`
  « `<source>`, l. `<n>` : motif » sur une ligne sans `=`, un nom vide, une clé répétée (hors
  `source`), une clé de description absente, ou `restitution` ≠ `approchee`. Le préréglage est
  embarqué comme les grammaires ; `RoseParisWestPreset ()` le rend.
- **Implémenté en R4-3** (`src/cgarchi/shape_grammar_rose_preset.{h,cpp}`, registre RC-17). En plus des
  refus ci-dessus, le chargeur refuse un nom qui n'est pas un identifiant (`[A-Za-z_][A-Za-z0-9_]*`),
  une valeur vide, et un `#` dans la valeur d'un **paramètre** : « pas de commentaire en fin de
  ligne » (**D-20, validée par l'utilisateur le 2026-12-19** ; une source garde le droit de contenir `#`, D-10). Il admet la
  marque d'ordre UTF-8 et les fins de ligne CRLF (**D-25, validée par l'utilisateur le 2026-12-19**). Il refuse toute ligne,
  commentaires compris, qui n'est pas de l'UTF-8 valide (RFC 3629) ou qui contient un caractère de
  contrôle C0 autre que la tabulation et CR, avec l'octet et sa position (**D-26, validée par l'utilisateur le 2026-12-19**,
  revue de R4-3) : un fichier Latin-1 rendait un SVG mal formé avec le code 0. Une clé absente rend
  « `<source>` : motif », sans ligne. Fonctions en plus du contrat : `EmbeddedRosePreset (nom)`,
  `ApplyRosePreset` (préréglage puis surcharges, noms remplacés), `RosePresetMention`
  (« restitution approchée »).

### 6.2 Contenu prévu

```text
# Rose ouest de Notre-Dame de Paris : restitution approchee.
# Releve et statuts : src/cgarchi/docs/rose_zones_contract.md, par. 9.
nom = paris-ouest
grammaire = rose-zones/v2
restitution = approchee
source = Viollet-le-Duc 1866, Dictionnaire raisonne, article Rose, texte et fig. 4 (plan d'un quart)
source = Samper et Herrera 2016, fig. 6 et 7 (parties pleines et vitrees), tableau 1
n_int = 12
n_ext = 24
phase = vide_sur_axe
tete = trilobee_piedroits
lobe = 0.35
recouvrement = 1.06
diametre = 9.6
oeil = 0.078
anneau_oeil = 0.024
colonnette = 0.0135
cle_interieure = 0.265
arcature = 0.0255
fond_exterieur = 0.27
bord = 0.02
fond = decale
ecoincons = ajoures
```

R4-4 y a remplacé `fond = arc` par `fond = decale` et `ecoincons = aveugles` par
`ecoincons = ajoures` ; `fond_exterieur` reste écrit et n'a plus d'effet (Dt-173).

### 6.3 Refus

| Situation | Issue |
|---|---|
| Ligne mal formée, UTF-8 invalide ou contrôle C0, clé répétée, description manquante, `restitution` inconnue | `std::invalid_argument` du chargeur, avec la ligne ; CLI : code 2 |
| Paramètre inconnu de la grammaire | `parametre-inconnu` à l'instanciation ; `DeriveRose` : `InvalidParameter` ; CLI : code 1 (vu en R4-3 **[M]**) |
| Valeur hors domaine, contrainte | comme `--param` ; CLI : code 1 |

---

## 7. Esquisse de `rose-zones/v2`

**Texte : `src/cgarchi/data/grammar_rose_zones.grammar`**, embarqué dans `cgarchi` (R4-2,
`RoseZonesGrammarText`, `RoseZonesGrammar`). C'est la **seule** copie du texte (Dt-175, close en
R4-2) : le contrat ne le recopie plus, et le test `TEST_cgarchi_gothic_rose_zones_sketch` lit le
texte embarqué. À sa création, le fichier est identique à l'octet à l'esquisse de R4-0 que ce
paragraphe portait (5 651 octets, comparaison par script **[M]**,
`…\scratchpad\r42\sync.py`) ; sha256 à R4-2 :
`0f283e39dcb6bf623acea26893be7e5956f9f99df729522c5803bc6bc45db152`. Depuis D-27 (2026-12-20,
défauts `fond = decale` et `ecoincons = ajoures`, seules lignes changées ; 5 653 octets) :
`ebe3d3375fc823c059b9e29928a4677f603d343c8ad26d39815aad6e3a7e20a9`.

Ce que la bibliothèque réelle en dérive en R4-2 : la branche F0 (`fond = arc`, `ecoincons =
aveugles`) en entier. La branche F1 se charge, s'instancie et se dérive jusqu'à `rose.couple`, que
la bibliothèque déclare (§3.1) mais refuse à l'appel tant que R4-4 n'est pas livré (RF-19, §5) :
le texte n'a pas à changer en R4-4.

Repères dans le texte, pour la lecture de ce paragraphe : l'axiome `Rose` appelle `rose.cadre`
(`compte = n_ext`), `Oeil`, `ZoneInterieure`, `ZoneExterieure`, `rose.pierre`, `Cloture` ;
`ZoneInterieure` lie `si` ; `ZoneExterieure` a deux alternatives gardées par `fond`, qui lient `se`
(F0) ou `sp` (F1) ; `Ecoincons` lie `e`.

**Pourquoi une règle par zone.** Une règle `Zone(n, φ₀)` appelée deux fois ne peut pas lier son
secteur : un site de liaison dans une règle de multiplicité supérieure à 1 est `ancre-dupliquee` au
chargement [V] `temple_grammar_language.md:413-419`, et un objet n'est ni un paramètre formel ni un
argument de symbole [V] `temple_grammar_language.md:241-247`. Chaque règle de zone est appelée
**une fois** par l'axiome (multiplicité 1) et lie son secteur une fois. Les deux alternatives de
`ZoneExterieure` lient des ancres distinctes (`se`, `sp`) ; une seule est prise à la dérivation.
`Ecoincons` lit `sp`, liée plus tôt dans la même alternative ; `rose.couple` lit `si`, liée par
`ZoneInterieure`, plus tôt dans l'ordre de dérivation (ancres globales, spécification §8.3).

### 7.1 Dérivation à la main (critère de revue de R4-0)

**Instanciation aux défauts** (spécification §6), dans l'ordre du fichier :
1. `n_ext == 2 * n_int` : 24 == 24, vrai.
2. `recouvrement` = 1,06, dans son domaine 0..1,5 (aucun `require`).
3. `tete` = `trilobee_piedroits` ; 1 / (1 + 2 × 1,06) = 1 / 3,12 = 0,32051 ; 0,35 > 0,32051, vrai
   (marge 0,0295).
4. `tete` = `trilobee_piedroits` ; `n_int > 3` : 12 > 3, vrai.
5. `r_oeil` = 0,078 + 0,024 = 0,102 ; `r_cle` = 0,5 − 0,02 = 0,48.
6. 0,102 < 0,265, vrai.
7. `fond == "decale"` : vrai (`fond_exterieur` n'est pas lu).
8. `fond` = `decale` : 0,265 + 0,0255 = 0,2905 < 0,48, vrai.
9. `ecoincons` = `ajoures`, `fond == "decale"` : vrai.

Sous `fond = arc` et `ecoincons = aveugles` (F0), les lignes 7 à 9 deviennent : 0,265 < 0,27 et
0,27 < 0,48, vrai ; `fond == "arc"`, vrai ; `ecoincons == "aveugles"`, vrai.
10. `phi_int` = 90 ; `phi_ext` = 90 + 180 / 24 = 97,5.

**Dérivation, `fond = arc`, `ecoincons = aveugles` (F0)**, profondeur d'abord, repère identité
partout (aucun `@`) :

| # | Appel | Arguments |
|---|---|---|
| 1 | `rose.cadre` | `diametre` 9,6 m ; `compte` 24 ; `phase` 90° |
| 2 | `Oeil` → garde 0,078 > 0 vraie → `rose.oeil` | `rayon` 0,078 ; `compte` 12 ; `phase` 90° ; `niveau` 0 |
| 3 | `ZoneInterieure` → `rose.compartiment("trilobee_piedroits") -> si` | `compte` 12 ; `rayon_interieur` 0,102 ; `rayon_exterieur` 0,265 ; `membre` 0,0135 ; `lobe` 0,35 ; `recouvrement` 1,06. Liaison unique : `ZoneInterieure` a la multiplicité 1 |
| 4-15 | `for k in 0 .. 11 : rose.pose(si)` | `angle` 90 + 30 k : 90, 120, …, 420 ; `niveau` 1 |
| 16 | `ZoneExterieure` → première alternative, `fond == "arc"` vraie → `rose.compartiment("trilobee_piedroits") -> se` | `compte` 24 ; `rayon_interieur` 0,27 ; `rayon_exterieur` 0,48 ; `membre` 0,0135 ; `lobe` 0,35 ; `recouvrement` 1,06 |
| 17-40 | `for k in 0 .. 23 : rose.pose(se)` | `angle` 97,5 + 15 k : 97,5, 112,5, …, 442,5 ; `niveau` 2 |
| 41 | `rose.pierre` | — |
| — | `Cloture` → `sortie == "maillage"` faux | aucun appel, sans erreur |

41 exécutions de terminaux. Calage (critère R4-c) : un compartiment intérieur sur l'axe (90°) ; des
compartiments extérieurs à 82,5° et 97,5°, une colonnette extérieure à 90° et à 105°.

**Dérivation aux défauts, `fond = decale`, `ecoincons = ajoures` (F1, R4-4)** : appels 1 à 15
inchangés, puis

| # | Appel | Arguments |
|---|---|---|
| 16 | `ZoneExterieure` → seconde alternative → `rose.couple(si, "trilobee_piedroits") -> sp` | `si` : objet de l'appel 3 ; `compte` 24 ; `rayon_exterieur` 0,48 ; `arcature` 0,0255 ; `membre` 0,0135 ; `lobe` 0,35 ; `recouvrement` 1,06 |
| 17-28 | `for k in 0 .. 11 : rose.pose(sp)` | `angle` 90 + 30 k ; `niveau` 2 ; deux champs par pose |
| 29 | `Ecoincons` → garde vraie → `rose.ecoincon(sp) -> e` | `sp` : objet de l'appel 16 ; `rayon_exterieur` 0,48 ; `membre` 0,0135 |
| 30-41 | `for k in 0 .. 11 : rose.pose(e)` | `angle` 90 + 30 k ; `niveau` 3 ; deux champs par pose |
| 42 | `rose.pierre` | — |

42 exécutions ; 1 + 12 + 24 + 24 champs. Avec `ecoincons = aveugles`, l'appel 29 et la boucle 30-41
n'ont pas lieu (garde fausse, aucune erreur).

Constructions employées, toutes dans l'EBNF (spécification §3) : `require` à `or` et `and` entre
comparaisons de chaînes et de nombres, deux alternatives gardées d'un même symbole, objet passé en
premier positionnel suivi d'une chaîne, clés facultatives. Constructions absentes : `@`, `sin`,
`cos`, récursion, liaison dans une boucle.

### 7.2 Vérification contre le chargeur réel [M]

`test/tu_cgarchi_gothic_rose_zones_sketch.cpp`, 7 tests, MSVC Release (`build/r0`). Depuis R4-2, le
texte est celui du fichier embarqué (`RoseZonesGrammarText`), et non plus une constante du test ; la
dérivation par la bibliothèque réelle est vérifiée à part (`TEST_cgarchi_gothic_rose_zones`, journal
§1.19). La bibliothèque `rose` y est **factice** : les déclarations du §3.1 (clés, unités, caractère requis, positionnels,
type d'objet), des implémentations qui journalisent chaque appel (terminal, chaîne positionnelle,
numéro de l'objet reçu, clés nommées) et rendent comme objet leur rang parmi les terminaux qui
rendent un objet.

**Comparaison au §7.1.** Les trois tests de dérivation comparent la suite complète des appels
journalisés à la dérivation à la main du §7.1, écrite dans le test (`handDerivation`) : même
nombre d'appels, puis, pour **chaque** appel, le terminal, la tête, l'objet reçu, l'**ensemble
exact** des clés nommées (une clé en trop ou en moins échoue) et la valeur de chaque clé
(`EXPECT_DOUBLE_EQ`).

| Test | Ce qu'il vérifie |
|---|---|
| `the_sketch_loads_against_the_real_loader` | `LoadGrammar` accepte l'esquisse ; identifiant `rose-zones/v2` |
| `each_zone_rule_binds_its_sector_once_on_the_arc_bottom` | les 41 appels du §7.1, F0 demandé (`fond = arc`, `ecoincons = aveugles`), autres paramètres aux défauts, au complet |
| `the_offset_branch_binds_the_pair_and_the_spandrel_once` | les 42 appels de F1 avec écoinçons ajourés, au complet, aux défauts puis demandés (`rose.couple` reçoit l'objet de `si`, `rose.ecoincon` celui de `sp`) ; puis les 29 appels de F1 avec écoinçons aveugles, sans `rose.ecoincon` ni ses poses |
| `the_phase_rotates_both_zones_together` | `rayon_sur_axe` : les 41 appels de F0, puis les 42 de F1 aux défauts, au complet avec φ₀ int = 105°, φ₀ ext = 112,5° (cadre, œil et poses) |
| `a_zone_rule_called_twice_is_a_duplicate_binding` | cas négatifs : `ZoneInterieure` appelée deux fois → `ancre-dupliquee`, sujet `si` ; `ZoneExterieure` dans un `for` → `ancre-dupliquee`, sujet `se` |
| `the_requires_name_their_parameter` | chaque `require` du §2.2 refuse en `contrainte` avec son sujet (`ecoincons` : `fond = arc` seul, écoinçons ajourés par défaut ; `fond_exterieur` : sous F0 demandé, admis aux défauts F1) ; `lobe` : 0,3 et 0,318 refusés, 0,324 admis (0,324 sépare la borne 1/(1 + 2κ) = 0,3205 de 1/(2 + κ) = 0,3268), 0,3 admis pour une autre tête ; `recouvrement` = 1,6 → `parametre-domaine`, 1 admis ; `n_int` = 3 refusé à κ = 1, admis à κ = 1,06 et pour une autre tête |
| `a_ratio_under_the_count_unit_is_refused` | RC-12 : `lobe` et `recouvrement` sous l'unité `1` → `evaluation` (compte non entier) ; sous `1` contre une déclaration `ratio` → `type`, sujet `lobe` |

Mutations vues rouges en R4-0, une à la fois : texte de `kSketch` modifié dans le test, build, tests de
l'esquisse, original remis et contrôlé par `cmp` (scripts `mut.py` et `mutrun.sh` dans
`C:\Users\c_lau\AppData\Local\Temp\claude\s\718390378158\scratchpad\r4fix\`) :

| Mutation | Rouges |
|---|---|
| Ma : `phase = phi_ext deg` dans `rose.oeil` | 3 / 7 : les trois tests de dérivation |
| Mb : `membre = arcature ratio` dans la zone extérieure F0 | 2 / 7 : F0 et phase |
| Mc : angle des poses d'écoinçon `phi_ext + 360 * k / n_int` | 1 / 7 : F1 |
| Md : `lobe = lobe ratio` retiré de la seule zone intérieure | 4 / 7 : les trois tests de dérivation (clé manquante) et `a_ratio_under_the_count_unit_is_refused` (deux occurrences au lieu de trois) |
| M1 : `for z in 1 .. 2 : ZoneInterieure` (liaison dans une règle de multiplicité 2) | 7 / 7 : chargement refusé, « liaison de l'ancre 'si' dans 'ZoneInterieure', développé plusieurs fois », l. 79 |
| M2 : `let phi_ext = phi_int` (φ₀ extérieur à 90°) | 2 / 7 : F0 et phase |
| M3 : `require n_ext == 2 * n_int` retiré | 1 / 7 : `the_requires_name_their_parameter` |
| M4 : borne de `lobe` en 1 / (2 + `recouvrement`) | 1 / 7 : `the_requires_name_their_parameter` (0,324 refusé) |
| M5 : `require` sur `n_int` retiré | 1 / 7 : `the_requires_name_their_parameter` |
| M6 : défaut de `recouvrement` remis à 0,95 | 4 / 7 : les trois tests de dérivation, et `the_requires_name_their_parameter` (bornes de `lobe` déplacées) |

---

## 8. Interface en ligne de commande (R4-2, R4-3)

```text
cgarchi-cli rose svg <sortie.svg> [--grammar <id|chemin|->] [--preset <nom|chemin>] [--param nom=valeur]...
cgarchi-cli rose roughness       [--grammar <id|chemin|->] [--preset <nom|chemin>] [--param nom=valeur]...
cgarchi-cli grammar rose-zones/v2 <sortie.glb> [--param nom=valeur]...
```

- `--grammar` : identifiant d'une grammaire embarquée (`rose-roue/v2`, `rose-zones/v2`) ou chemin
  d'un fichier, chargé par `LoadRoseGrammar` ; `-` lit le texte de la grammaire sur l'entrée
  standard ([V] `cgarchi-cli/main.cpp:248`, `ReadText`). Absent : la grammaire du préréglage s'il y
  en a un, sinon `rose-roue/v2` (comportement d'avant l'option, [V] `cgarchi-cli/main.cpp:694`).
- `--preset` : nom d'un préréglage embarqué (`paris-ouest`) ou chemin d'un fichier `.params`. Ses
  paramètres sont appliqués d'abord ; chaque `--param` les remplace ensuite.
- Le JSON rend `grammar`, `parameters` (instanciés, défauts compris), et, avec un préréglage,
  `preset` : `{nom, restitution, sources, remplaces}`, `remplaces` listant les paramètres donnés
  par `--param` par-dessus le préréglage. Le `<title>` du SVG porte « restitution approchée » et le
  nom du préréglage.
- **Fait en R4-3** (registre RC-18) : le JSON `preset` porte en plus `mention` (« restitution
  approchée », **D-24, validée par l'utilisateur le 2026-12-19**) ; le `<title>` est le titre par défaut suivi de « ; `<nom>` :
  `<mention>` ; sources : `<source>` ; … », échappé pour XML. `--preset -` est refusé (code 2) ; la
  contradiction avec `--grammar` compare l'identifiant de la grammaire chargée (**D-23,
  validée par l'utilisateur le 2026-12-19**).
- `cgarchi-cli grammar` reconnaît `rose-zones/v2` dès que la grammaire est embarquée (R4-2).

| Code | Situation |
|---|---|
| 0 | succès ; `MeshNotStrict` seul n'empêche pas le succès (comportement actuel) |
| 1 | dérivation refusée (rapport joint) : paramètre inconnu, hors domaine, contrainte, refus de terminal |
| 2 | ligne de commande invalide : option inconnue, valeur manquante, chemin de sortie absent ; **préréglage inconnu ou illisible**, refusé par le chargeur, ou `-` ; grammaire inconnue ou fichier illisible ; `--grammar` différent de la `grammaire` du préréglage ; `--grammar` ou `--preset` donné deux fois |

**Fait en R4-2** : `cgarchi-cli grammar rose-zones/v2` ; `rose svg|roughness --grammar <id|chemin>`.
L'identifiant d'une grammaire embarquée est essayé d'abord (`EmbeddedRoseGrammar`), puis le
chemin ; un fichier illisible est un code 2, un fichier que le chargeur refuse un code 1 avec sa
catégorie (**D-19, validée par l'utilisateur le 2026-12-19** : le tableau ci-dessus ne nommait que
« fichier illisible »).
**Fait en R4-3** : `rose svg|roughness --preset <nom|chemin>`. Test :
`cgarchi-cli/tests/check_rose_commands.py <cgarchi-cli>` (20 contrôles, dont R4-l, `--preset -` et un
préréglage en Latin-1 ; Dt-164 en
partie ; Dt-154 reste ouverte). 24 contrôles depuis D-27 (journal §1.27) : le contrôle 1 dérive
les défauts F1 (61 trous), le contrôle 8 demande F0 puis F1.

---

## 9. Relevé consolidé de `paris-ouest`

Unités canoniques : R = 100 pour le vide de 9,60 m ; 1 unité = 0,005 Ø = 0,048 m. Instruments : ceux
du plan (`rose_r4_plan.md`, en-tête et §1.2), sauf mention. « VLD » : Viollet-le-Duc 1866 ; « SH » :
Samper et Herrera 2016.

| Grandeur | Retenu (unités) | Paramètre (fraction de Ø) | Source | Statut |
|---|---|---|---|---|
| Diamètre du vide | 200 | `diametre` = 9,6 m | VLD, texte p. 45-49 ; échelle de fig. 4 relue à 0,1 % | [V] texte ; [M] échelle |
| Compartiments | 12 et 24 | `n_int` = 12, `n_ext` = 24 | VLD texte ; VLD fig. 4 et SH fig. 6 (profils) | [V] ; [M] |
| Phases | intérieure : compartiment sur l'axe ; extérieure : colonnette sur l'axe | `phase` = `vide_sur_axe` ; φ₀ ext = 97,5 | VLD fig. 4, SH fig. 6 (`prof.py`) | [M] |
| Verre de l'œil | 15,6 (VLD 15,35 ; SH 16,0) | `oeil` = 0,078 | moyenne des deux relevés, ±0,65 | [M] ; valeur [E] |
| Bord extérieur de l'anneau d'œil | 20,4 (VLD 20,7 ; SH 20,1) | `anneau_oeil` = 0,024 (20,4 − 15,6 = 4,8) | idem ; anneau de 4,1 à 5,3 | [M] |
| Colonnette, largeur en plan | 2,7 (fig. 4 : 2,4 à 2,7 ; texte : 0,14 m = 2,9) | `colonnette` = 0,0135 | VLD fig. 4 (`colw.py`), texte | [M] ; texte [V] |
| Clé des têtes intérieures | 53 (VLD 52,5 ; SH 53,5) | `cle_interieure` = 0,265 | VLD fig. 4, SH fig. 6 | [M] |
| Arcature, normale à la tête | 5,1 (5,0 à 5,25 sur 22 échantillons ; SH ≈ 5,9) | `arcature` = 0,0255 | VLD fig. 4 (`band.py`) | [M] |
| Fond extérieur, F0 | 54 (relevé : courbe de 52,3 à 56,2) | `fond_exterieur` = 0,27 | VLD fig. 4 (`bottom.py`) ; arc unique = convention F0 | [M] relevé ; valeur [E], écart ≤ 2,5 ; sans effet depuis R4-4 |
| Fond extérieur, F1 (R4-4) | courbe de 52,3 à 56,2 | `fond` = `decale`, `arcature` = 0,0255 | VLD fig. 4 (`bottom.py`, `band.py`) | dérivé : 53,448 à 58,012 **[M]** ; haut hors du relevé de 0,81 (Dt-194) |
| Clé des têtes extérieures | 96 (VLD 95,8 à 96,9 ; SH 96,0 à 96,3) | 0,5 − `bord` = 0,48 | VLD fig. 4, SH fig. 6 | [M] |
| Anneau extérieur à la clé | 4, pierre pleine de 96 à 100 (VLD) ; SH : filet de pierre de 96,0 à 97,0, puis blanc (fig. 6 : 97,0-98,9 à la clé, 95,2-100,1 à 0°) ou verre (fig. 7 : 96,9-99,0 à la clé, 95,2-100,0 à 0° et 15°) jusqu'au vide | `bord` = 0,02 | VLD fig. 4 ; SH fig. 6 et 7 (`band.py`, `fig6scan.py`, revue de R4-3) | [M] ; sources **divergentes** : VLD retenu, **décision de l'utilisateur du 2026-12-19** (QR4-10, option (a) ; C15 définitive) |
| Lobes extérieurs, r/W | 0,34 (0,30 à 0,37, 5 têtes) | `lobe` = 0,35 | VLD fig. 4 (`heads2.py`), W mesuré à l'extrémité des lobes latéraux | [M] ; 0,35 retenu (décision D-3, 2026-12-19) : convention C1-P ; le relevé mesure W à l'extrémité des lobes latéraux, C1-P à la naissance entre les flancs |
| Recouvrement des lobes | d/2r ≈ 1,04 à 1,08 (lobes non sécants) | `recouvrement` = 1,06 | VLD fig. 4 (plan §1.3) | [M] relevé ; valeur : milieu de la plage relevée, décision D-3 (c) du 2026-12-19 ; raccord des lobes non sécants sans source (Dt-177) |
| Lobes intérieurs | r ≈ 2,7, r/W ≈ 0,30 ; lobe central surhaussé, avec un col | même `lobe` que l'extérieur | VLD fig. 4 (`inner2.py`) | [M] ; non représenté (Dt-167) |
| Redents de l'œil | 12 | — (œil lisse) | SH fig. 6, vu ; VLD fig. 4 r ≈ 11 à 13 | [M] SH ; [H] VLD ; reportés (Dt-166) |
| Écoinçons extérieurs | ajourés | `ecoincons` = `ajoures` depuis R4-4 (hauteur dérivée 3,34, 17 sommets) | SH fig. 6 (`shprof7.py`) ; VLD ne tranche pas | [M] SH ; une seule source (QR4-1) |
| Armature de fer | cercles à r ≈ 35 et 71 ; quadrilobe fin | exclue de la pierre | VLD fig. 4, SH fig. 6 | [M] ; lecture « fer » [H] (RR4-4) |
| Profondeurs | arcature 0,226 m ; colonnette 0,135 m (0,175 avec le renfort) ; œil 0,34 m | — (R7) | VLD fig. 5 (`f5.py`, `f5b.py`) et texte (0,23 ; 0,14 ; 0,18) | [M] ; [V] |
| Épaisseur d'extrusion | — | `epaisseur` = 0,3 m, défaut de RC-8 | aucune : une extrusion unique n'a pas de référent ; R7 | convention RC-8 |
| Ps, Pr de SH | pleines 1,79 / 1,74 ; vitrées 1,98 / 1,86 ; dessin 1,12 / 1,42 | — | SH tableau 1 | [V] |
| Ps, Pr par l'instrument C++ (R4-h) | pleines 1,7772 / 1,7296 ; vitrées 1,9759 / 1,8577 | — | bitmaps de SH, harnais R4-h (§10) | [M] |
| Cadrage de SH | le vide est à 0,884 du rayon dessiné : SH dessine le pourtour maçonné | — | SH fig. 6 (`shprof.py`) | [M] |
| Cadrage des vitrées de SH | boîte serrée du verre ≈ le vide (rapport des yeux 1,127 contre 1/0,884 = 1,131) | — | SH fig. 6 et 7 (`…\scratchpad\r43\eye.py`) | [M], approché |
| Ps, Pr du préréglage au cadrage de SH (R4-i) | pierre 1,9392 / 1,7142 ; verre 1,9585 / 1,8908 | — | `MeasureRoseRoughnessShFraming`, F0 (journal §1.22) | [M] ; prédiction [1,79 ; 1,91] **non tenue** (Dt-186) ; cause mesurée : pourtour VLD contre SH, une bande vitrée de 97 à 99,5 ramène la pierre à 1,8779 (émulation Python) |

Incertitude du relevé : ±1 unité (0,5 % Ø) en général, jusqu'à 2,5 unités sur le fond extérieur
(plan §1.2, RR4-1).

---

## 10. Harnais R4-h (hors dépôt) [M]

**Instrument** : `C:\Users\c_lau\AppData\Local\Temp\claude\s\718390378158\scratchpad\r4h\r4h.cpp`,
compilé par MSVC (`/std:c++17 /O2 /MD`), lié à `cgarchi.lib` de `build/r0` (Release) ; il appelle
`cgarchi::roughness::Measure` [V] `gothic_rose_roughness.h:86`. Aucun fichier du harnais ni aucune
image de SH n'est dans le dépôt.

**Chaîne**, reprise du prototype `r4/shps.py` : PNG de la planche → gris (formule `L` de PIL) →
recadrage → boîte englobante serrée des pixels < 128 → 1024 px de large, plus proche voisin
(centre du pixel) → noir si < 128 → `Measure`. Recadrages : fig. 6 (930, 2560)-(1640, 3270), fig. 7
(900, 2480)-(1640, 3200), ceux de `shprof.py` et `shprof7.py`.

| Dessin | Image | s5 .. s8 | Ps | Écart à SH | Pr | Écart à SH | Seuil | Verdict |
|---|---|---|---|---|---|---|---|---|
| pleines (fig. 6) | 692 × 690 → 1024 × 1021 | 822 ; 2 753 ; 9 010 ; 30 114 | 1,7772 | −0,0128 | 1,7296 | −0,0104 | ±0,02 | vert |
| vitrées (fig. 7) | 683 × 682 → 1024 × 1023 | 835 ; 3 207 ; 11 092 ; 40 377 | 1,9759 | −0,0041 | 1,8577 | −0,0023 | ±0,02 | vert |

- **Contrôle croisé** : le bitmap rendu par PIL (`dumppil.py`), relu par `Measure` (`r4h_bits.cpp`),
  donne les comptes du prototype Python au compte près : pleines 1,7772 / 1,7296, vitrées 1,9733 /
  1,8584. Sur les vitrées, l'échantillonnage du plus proche voisin de PIL (virgule fixe) et celui
  du harnais (centre exact) diffèrent sur 6 099 pixels ; Ps s'en écarte de 0,0026.
- **Mutation** : seuil inversé (noir si ≥ 128) : pleines Ps = 1,9310 (+0,141), vitrées 1,7819
  (−0,198) ; R4-h **rouge** sur les deux, code de sortie 1.
- **RR4-2 levée** : l'instrument C++ confirme le prototype.
- **En test depuis R4-3** : `TEST_cgarchi_gothic_rose_sh_plates.instrument_reproduces_sh_table_1_on_paris`,
  adaptateur `roughness::LoadGreyImage`, `CropGrey`, `BitmapFromGrey` de la bibliothèque (registre
  C14). Variable d'environnement `CGARCHI_SH_PLATES_DIR` : répertoire des planches (`fig06.png`,
  `fig07.png`) ; sans elle, le test est sauté (QR4-7). Il retrouve les comptes du tableau ci-dessus
  à l'unité **[M]**.

---

## 11. QR4-9 : figures du PDF de SH [M]

`…\scratchpad\r4h\pdfprobe.py` et `pdfext.py` (PyMuPDF), sur
`2016-A Study of the Roughness of Gothic Rose Windows.pdf` :
- **Aucune figure n'est vectorielle.** Fig. 5 : image JPEG en niveaux de gris de 1 215 × 2 185 px
  (p. 12) ; fig. 6 et 7 : masques d'un bit en CCITT de 2 630 × 4 370 et 2 599 × 4 264 px (p. 13
  et 14). Chaque page ne porte que 2 tracés vectoriels, hors figure.
- Les planches déjà extraites (2 526 × 4 196 et 2 496 × 4 094) sont ces images rééchantillonnées :
  le gain natif est de **4 %** en résolution (Paris : 720 px de large contre 692), sans perte
  (CCITT). Les masques sont en polarité inverse ; inversés, ils redonnent les planches.
- R4-h sur les images natives : pleines Ps 1,7820 / Pr 1,7309 ; vitrées 1,9815 / 1,8582. Vert, plus
  près de SH que sur les planches (−0,008 et +0,0015 pour Ps).
- **RR4-1 reste ouverte** : la précision du relevé ne gagne pas d'ordre de grandeur. Il faudrait la
  planche originale du *Dictionnaire* (Gallica) ou un relevé coté (plan §1.5).

---

## 12. Ce qui reste hypothèse ou n'est pas fait

| # | Point | Statut | Ce qui le lèverait |
|---|---|---|---|
| HZ-1 | Forme close de C1-P (§4.2) et valeurs pour P à (0,35 ; 1,06) : r = 3,61, flèche 7,35, y_n = 88,65 | **[M] en R4-1** : r = 3,608120, flèche 7,353266, y_n = 88,646734 sur la géométrie construite (§4.2) ; R4-d vert | R4-g reste à mesurer sur `champs` dérivés (R4-3) |
| HZ-2 | F0 valide à P (arcature réduite à 1,17 unité au coin de la colonnette extérieure sur l'axe, ≈ 150 pas de grille) | **[M] en R4-2** : arcature de 1,1769 unité sur les champs dérivés (polygones, flèche C5) ; pierre valide, 37 trous (R4-a) | — |
| HZ-3 | Écoinçon vide → `FeatureDropped` plutôt qu'un refus | **arrêté en R4-4**, D-28 **validée par l'utilisateur le 2026-12-20** : vide vide ou de moins de 0,04 de haut → chute ; configurations dégénérées → refus ; chutes vues **[M]** | — |
| HZ-4 | Niveaux des membres déduits des champs adjacents | [H] | R7 |
| HZ-5 | Géométrie de `rose.couple` et `rose.ecoincon` (décalage analytique) | **faite en R4-4** (C16, C17) ; R4-a, R4-b1, R4-b2, R4-e verts sur P et G ; 405 cas balayés **[M]** | GCC (Dt-149) |
| HZ-6 | Raccord C13 (§4.2) | D-13 validée par l'utilisateur le 2026-12-19, sans source ; pierre valide à κ = 1 et 1,5 sur une couronne **[M]** ; branche sécante sous un jeu de 1e-12 Ø, anneau simple à κ = 1 + 2,2e-16 à 1 + 1e-6 **[M]** | R4-a sur `rose-zones/v2` (R4-2) |
| HZ-7 | RF-17 et RF-18 suffisent, avec RF-12 et D-14, à un anneau C1-P simple | balayage de la revue de R4-1 (n = 3 à 48, 20 valeurs de κ de 0,5 à 1,5, 26 ρ sur le domaine de RF-12, clés 53 et 96, 9 fonds) : 274 324 anneaux admis, aucun non simple, hors de la clé, ni hors de leurs cercles à 1e-12 Ø **[M]** ; D-17 validée par l'utilisateur le 2026-12-19 | un contre-exemple, ou une preuve |
| — | Chargeur de préréglage, CLI `--preset` | **fait en R4-3** (§6.1, §8 ; journal §1.22) | — |
| — | GCC / `ci-linux` | non mesuré (Dt-149) | passage de la CI |
