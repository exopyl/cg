# Église gothique paramétrique, étape 1 : plan, conventions et journal

Grammaire `gothic-church/v2` (`data/grammar_gothic_church.grammar`), bibliothèque `gothique` (`shape_grammar_gothic.h`).
Source : `C:\home\doc\papers\Architecture\Gothic\README.md`, noté **G** (§), lu le 2026-12-30. Statuts des sources : [T] texte, [F] figure, [D] déduit, [hors source] ;
**VLD I** : tome I de Viollet-le-Duc (G § 12).
Statuts de ce plan : **[M]** mesuré, **[V]** lu dans le code, **[H]** hypothèse. Aux § 3, 4, 6 et 7, une mesure sans autre mention vient du prototype numérique (§ 11).

**État** : lot 1 (gros œuvre) livré ; lots 2 à 6 à faire (§ 9). L'église se dérive par `cgarchi-cli grammar gothic-church/v2` ; elle n'est ni au catalogue, ni dans `maker`, avant le lot 6.

Portée : nef et deux bas-côtés voûtés d'ogives, trois étages, arcs-boutants, combles, abside à cinq pans, façade provisoire.
Hors portée, à ne pas rendre impossible : transept et flèche (2), façade harmonique (3), décor et relief des pierres (4), cathédrale (5).

## 1. Décisions

| Question | Décision | Écarté, et pourquoi |
|---|---|---|
| 1 | Grammaire neuve `gothic-church/v2` (`v2` est la version du langage `.grammar`, comme pour les autres grammaires), `uses roman, gothique`. Bibliothèque neuve `gothique` : dalle percée, voûte, sommier, pile, toit à croupe. Ses pièces portent l'étiquette `RomanPiece` : matières, UV, STL, GLB et 3MF suivent sans code neuf [V]. Aucune grammaire romane modifiée ; deux ajouts au code roman : la matière `ardoise` (`romanesque_materials`, liste des objets de `romanesque_print.cpp`), en fin de liste, et le refus du relief des pierres sur les murs gothiques (`AddPrintReliefs`) | Étendre `roman` : mêle deux styles et remet en jeu ses références au bit près. Bibliothèque commune extraite : déplace du code flottant entre unités, risque FMA sous GCC, sans gain à cette étape |
| 2 | Voûte = nervures + voûtains + clef + sommiers, construits ensemble par **un seul terminal par travée**, car le dos d'une nervure dépend des voûtains voisins (§ 3) | Un terminal par nervure : il devrait recalculer les voûtains. Surface réglée simple : plate, contraire à la cerce de G § 3 |
| 3 | Nouvelle **dalle percée** : un contour et des trous quelconques, extrudés ou à deux faces inégales. Elle fait murs, arcades, remplages, arcs-boutants, culées et façade. Remplage à lancettes et œil rond dès l'étape 1, sans lobes ni écoinçons | Généraliser `ArchedBay` : son code et ses UV (`BayBands`) supposent le plein cintre, et toucher ce fichier menace l'identité des octets. `buildGothicStoneRegion` : grille par défaut de 1/128 et booléen inutiles quand les trous sont disjoints ; à reprendre à l'étape 4 |
| 4 | Pile cantonnée facettée (24 et 12 côtés), base octogonale, corbeille évasée, **tailloir carré**, sans feuillage. Voûtes à 8 rangs × 4. Cible : 110 000 triangles au plus aux défauts | 10 rangs × 5 : 124 052 triangles, sans gain visible. 6 × 3 : 78 972, facettes visibles sur les ogives |
| 5 | 23 réglages (§ 4). Cotes en rapports de W et H, comme G § 0.3. Hors domaine : bornées par la forme ; combinaison impossible : refus avec motif | Culée en mètres : 42 % des tirages refusés pour elle seule. En rapport de L : aucun [M] |
| 6 | La forme réalise `RomanesquePrintable` tel quel : seul le nom est roman. Toits d'ardoise lisses, donc export sans relief de couverture (U1) | Renommer l'interface : touche wasm, CLI et tests sans effet pour l'utilisateur ; à noter en dette |
| 7 | Contrôles du § 8, chacun avec son cas négatif | – |
| 8 | Page neuve `church_gothic.html` sur le modèle de `basilica.html`. Catalogue : 36 formes, 5 gothiques. `windowShapes` doit écarter la nouvelle forme, sinon elle paraît sur la page des fenêtres [V] | Page `gothic.html` : faite pour une fenêtre et son JSON |

### Structure

```mermaid
flowchart TD
  G[grammar_gothic_church.grammar<br/>plan, niveaux, refus] --> R[bibliotheque roman<br/>boite, bois, prisme, faitiere, tournee]
  G --> Q[bibliotheque gothique<br/>shape_grammar_gothic]
  Q --> D[gothic_plate<br/>dalle percee]
  Q --> V[gothic_vault<br/>arcs, voutains, sommiers]
  Q --> P[gothic_support / gothic_roof<br/>piles, croupe]
  D & V --> A[gothic_arc<br/>arc brise]
  Q -->|RomanPiece| X[romanesque_materials, uv, print]
  W[parameterized_gothic_church] --> G
  W --> X
  W --> C[GothicParametricShapes] --> M[wasm, page, CLI]
```

**Compromis.** Sans modifier le roman, on recopie une soixantaine de lignes de triangulation : troisième copie, inscrite à la
dette (Dt-318) avec Dt-304. Le terminal de voûte est gros, mais il est le seul endroit où trois surfaces doivent s'accorder.
**Étapes suivantes** : plan décrit en réseau de piles d'abord (G § 11) ; la voûte reçoit des demi-arcs quelconques, ce qui couvre
déjà l'abside et couvrira croisée, déambulatoire et voûtes trapézoïdales ; la file de travées s'arrête à une ligne nommée `finNef`.

## 2. Cotes et formules

Repère : +X est, +Y nord, z = 0 au sol, mètres ; x = 0 à la première ligne de piles. Les cotes du script de G § 0.6 sont reprises telles quelles,
sauf les lignes marquées GE. Défauts entre parenthèses.

| Grandeur | Formule | Valeur |
|---|---|---|
| Portées à l'extrados | `sd = 0,89 W`, `sf = 0,89 t`, `D = √(sd² + sf²)` | 10,68 ; 5,34 ; 11,94 |
| Doubleau | `R = k sd`, `c = R − sd/2`, `h = √(R² − c²)`, `hi = √((R − 0,40)² − c²)` | 7,12 ; 6,89 ; 6,48 |
| Naissance S | `H − hi` | 17,52 |
| Ogive | `Ro = (h² + D²/4)/D` : même flèche que le doubleau | 6,97 |
| Formeret | équilatéral, naissance `S + h − (√3/2) sf` | 19,79 |
| Ligne de rive du voûtain (GE-7) | 5 cm dans le mur | y = 5,55 |
| Bombement | `ρ = (C²/4 + f²)/(2f)`, C = ligne de clef la plus longue, f = 0,50 ; bas-côté : f = 0,27 (GE-8) | ρ = 7,95 |
| Dessus des voûtains hauts | **[M]** | 25,03 |
| Tas de charge | `(Ri + e) sin θ`, `θ = acos(Ri/(Ri + e))` | 2,35 ; bas-côté 1,7 |
| Mur haut | y de `W/2 − 0,5` à `W/2 + 0,5` (GE-1) | 5,5 à 6,5 |
| Arcade | ouverture `p = t − 0,10 W − 0,10`, rayon `k p` ; sommet `chap + p √(k − 0,25)` | 4,70 ; 9,99 |
| Bas-côté | flèche `√((0,89 A)² + sf²)/2` ; extrados des nervures ; dessus des voûtains **[M]** | 3,78 ; 10,74 ; 11,13 |
| Appentis, dessous (GE-2) | de `trif H` au nu extérieur du gouttereau à `appui H − 0,30` au nu du mur haut | 11,52 à 15,54 ; 31,7° |
| Fenêtre haute | largeur `sf − 0,40`, naissance du formeret, appui `appui H + 0,35` | 4,94 ; 16,19 |
| Remplage, d = 0 | 2 lancettes équilatérales ; œil `R = L/4`, centre à `0,559 L` ; récursion pour 4 | 1,24 ; 2,76 |
| Arc-boutant | G § 0.6 : `L = A − 1,3`, `Ra = 1,2 L`, centre `0,2 L` en retrait ; largeur `0,45 × 1,5` (GE-10) | 4,70 ; 5,64 ; 0,68 |
| Culée | épaisseur `culee × L` (0,49), 1,5 m le long de la nef, au moins 1,5 m | 2,30 |
| Abside (G § 6, A1) | centre à `W/2 (√2 − 1)` du doubleau de base ; sommets à `1,0824 W/2`, à ± 22,5, 67,5 et 112,5° ; 6 branches ; une seule clef | 2,49 ; 6,49 |
| Formeret d'abside | portée `0,89 × 0,414 W` ; naissance `S + h − (√3/2) × portée` | 4,42 ; 20,58 |
| Toit | pente 1,60 (58°) ; croupe de même pente : les pans à ± 90° de l'octogone prolongent ceux de la nef | faîte 36,8 |
| Longueur dans œuvre, étape 1 | `7 t + 0,707 W` | 50,5 |

Les 68,5 m de G comprennent la croisée et la travée de chœur de l'étape 2 : ce n'est pas un écart.
Le langage n'a ni sinus ni tangente [V] : les pentes sont des rapports, `tan 22,5° = √2 − 1` s'écrit avec `sqrt`, et les angles restent dans les terminaux.

## 3. Voûte : construction démontrée

1. **Demi-arcs.** Chaque arc est donné par sa naissance à l'extrados, sa direction vers la clef, sa portée, sa flèche et son relèvement. Il est divisé en `n` parties
   égales, relèvement compris.
2. **Voûtains.** Une pièce par voûtain : deux demi-panneaux joints sur la ligne de clef. Le rang `i` joint le point `i` de la rive au point `i` de la
   diagonale, avec la flèche verticale de la cerce. Épaisseur 0,12 m vers le haut.
3. **Bord commun de deux voûtains.** À la rive et à la diagonale, l'épaisseur est prise **dans le plan vertical de l'arc** :
   `r × 0,12 / max(n·r, 0,5)`. Deux voisins s'y touchent face à face. Avec la normale ordinaire, l'épaisseur s'ouvre en V et laisse une vingtaine de poches le long
   des ogives d'une travée ; avec la règle, il en reste une, à une naissance [M]. Un plancher de 0,35 replie la surface.
4. **Dos des nervures.** Un dos plat laisse une feuillure sous le voûtain, qui s'en écarte aussitôt. Le dos a cinq points, relevés
   jusqu'à 3 cm dans l'épaisseur du voûtain, rang par rang (jusqu'à 0,75 m sur l'ogive, là où le voûtain se gauchit le long du formeret relevé). Sur une travée haute, 512 points
   d'arête : sans la règle, 412 sont hors des voûtains, des sommiers et des murs ; avec elle, 28, tous sur les ogives [M]. **Reste à annuler au lot 3** ; ces 28 points ne font
   aucun trou dans l'union au pas de 4 cm. G dit la nervure « extradossée » :
   l'écart, invisible, est GE-6. Le doubleau commun à deux travées prend le relèvement symétrique.
5. **Sommier.** Il remplace les rangs sous le lit supérieur du tas de charge (G § 3). Polygone horizontal passant par les arcs à chaque hauteur, 2 cm devant leur dos,
   puis rentré de 6 cm au-dessus. Les voûtains partent un rang plus bas que son sommet. Partir de la naissance replie le voûtain du bas-côté, côté nef [M].
6. **Clef.** Cylindre de 0,60 m, seule pièce qui traverse le voûtain (G § 3, cote faible).
7. **Abside.** Le même terminal, avec cinq formerets, six ogives et le doubleau ; sommiers d'angle propres.

**Ce que le prototype a montré [M].** Toutes les pièces sont closes et orientées (contrôle à chaque ajout).

| Modèle | Pas | Triangles | Morceaux | Poche la plus grande |
|---|---|---|---|---|
| Travée haute, murs et sommiers | 4 cm | 4 796 | 1 | 0,6 l |
| Travée de bas-côté | 3 cm | 4 756 | 1 | 0,6 l |
| Église entière, 809 pièces | 10 cm | 124 052 | 1 | 7 l |
| 67 tirages de W, H/W, t/W, A/W et k, une travée et l'abside | 10 cm | – | 1 sur les 62 construits | 34 l |

Les 5 tirages non construits ont tous H < 18,5 m : l'arcature de hauteur fixe ne tient plus dans le triforium. C'est la règle de G § 0.3 (le triforium garde sa
hauteur absolue) ; elle devient un refus. 5 des 62 autres montrent de 1 à 12 cellules d'enroulement négatif : un voûtain s'y replie localement.
Au 1/100, 1 l fait 1 mm³. **Les poches des naissances de bas-côté restent à fermer** (lot 3).
**Aucun jour, et c'est un essai qui pouvait échouer** : jours des combles bouchés, les trois combles de l'église entière restent trois vides clos distincts (4 536, 756 et 744 m³),
au pas de 10 cm, et de 5 cm sur deux travées. Un voûtain retiré, ou écarté du mur de 20 cm, et le vide de la nef disparaît. Les niveaux H, S, formeret, ogive et clef du bas-côté sont ceux de G à 0,01 m.

## 4. Réglages, domaines, refus

| Réglage | Défaut | Domaine | Source |
|---|---|---|---|
| `largeur` W | 12 | 8,4 à 14,7 m | G § 0.3 |
| `elancement` H/W | 2,0 | 1,95 à 2,9 | idem |
| `travees` | 7 | 3 à 9 ; G dit 5 à 9 (GE-14) | idem |
| `travee` t/W ; `basCote` A/W | 0,50 ; 0,50 | 0,39 à 0,59 ; 0,37 à 0,59 | idem, élargi au second jeu (§ 14) |
| `brisure` k | 0,667 | 0,667 à 1 | idem |
| `chapiteau`, `triforium`, `appui`, `arase` (÷ H) | 0,29 ; 0,48 ; 0,66 ; 1,09 | 0,25-0,33 ; 0,42-0,51 ; 0,59-0,68 ; 1,06-1,12 | idem |
| `murBasCote` ; `contrefort` | 1,0 ; 1,8 m | 1,0-1,3 ; 1,4-2,0 | idem |
| `teteArc`, `teteRampant` (r) ; `rampant` | 0,50 ; 0,85 ; 0,625 (32°) | 0,30-0,55 ; 0,50-0,88 ; 0,51-0,70 | idem |
| `culee` ÷ L | 0,49 | 0,45 à 0,95 | G § 0.6, § 12 |
| `comble` | 1,60 (58°) | 1,19 à 2,15 (50 à 65°) | G § 8 |
| `voutain` | 0,12 | 0,10 à 0,20 m ; G dit 0,10-0,12 (GE-13) | G § 1 |
| `lancettes` (lot 4) | auto | auto, 2, 4 ; auto : 4 dès 3,5 m | G § 4.4 |
| `charpente` (lot 5) | oui | oui, non | – |
| `materiaux` | oui | oui, non, textures | – |
| `modele` (lot 6) | courant | courant, élancé : pose d'un coup l'un des deux jeux de valeurs, dans la page seulement | G § 0.3, § 12 |
| `segments` | 32 | 16 à 64 ; rangs de voûte = segments / 4 (lot 3) | – |

**Refus** (`require`), dans l'ordre de calcul ; texte destiné à la page :

| Condition | Réglage nommé | Motif |
|---|---|---|
| dessus des voûtains du bas-côté + 0,10 ≤ sol du triforium | `triforium` | voûte du bas-côté plus haute que le sol du triforium |
| sommet du rouleau d'arcade + 0,10 ≤ sol du triforium | `chapiteau` | grandes arcades plus hautes que le sol du triforium |
| `(appui − triforium) H` ≥ hauteur de l'arcature + 0,60 | `appui` | triforium trop bas pour son arcature |
| appui de fenêtre + 1 ≤ naissance du formeret, nef et abside | `appui` | fenêtres hautes sans hauteur sous la voûte |
| pente de l'appentis entre 0,424 et 1,036 (23 à 46°) | `appui` | toit du bas-côté trop plat, ou trop raide |
| rampant au-dessus de l'extrados de l'arc | `teteRampant` | dessus de l'arc-boutant trop bas pour son arc |
| naissance de l'arc-boutant au-dessus du toit | `teteArc` | arc-boutant qui entre dans le toit du bas-côté |
| culée dans l'emprise mur + contrefort | `contrefort` | contreforts trop courts pour les culées |
| dessus des voûtains hauts + 0,10 ≤ dessous de l'entrait | `arase` | voûte qui touche la charpente |
| rampant au mur ≤ dessous de la corniche | `teteRampant` | arc-boutant plus haut que la corniche |
| au moins deux baies d'arcature entre deux piles | `travee` | travée trop étroite pour son arcature |

Les fenêtres n'ont pas de refus : leur largeur se borne à la place libre (GE-5, GE-23, GE-24). Le jeu des faisceaux se juge au lot 2.
Les refus de la voûte et de l'arcature valent dès le lot 1, avant qu'elles soient construites : un jeu de réglages admis le reste au lot suivant.

[M], prototype, 20 000 tirages dans les plages de G § 0.3 : 74 % admis par les seules règles de G, 67 % avec bombement, rouleau et solin.
Dans le domaine de ce tableau, arcature comprise : 43 %.

[M], grammaire, tirage uniforme : 25 % admis dans le domaine de ce tableau, 33 % dans les plages de G.

[M], grammaire, un seul réglage écarté des défauts, bornes d'admission ; les réglages absents passent sur tout leur domaine :

| Réglage | Admis | Motif au-delà |
|---|---|---|
| `largeur` | dès 9,38 m | triforium trop bas pour son arcature |
| `travee` ; `basCote` | jusqu'à 0,566 | voûte du bas-côté plus haute que le sol du triforium |
| `chapiteau` ; `triforium` | jusqu'à 0,302 ; dès 0,468 | de même |
| `appui` | dès 0,621 | triforium trop bas pour son arcature |
| `teteRampant` | dès 0,660 | dessus de l'arc-boutant trop bas pour son arc |
| `culee` | jusqu'à 0,680 | contreforts trop courts pour les culées |

Deux conditions n'ont jamais cédé dans ces domaines : fenêtres hautes sans hauteur, arc-boutant plus haut que la corniche. Le test les éprouve dans une grammaire aux domaines élargis.
La page borne chaque réglage à G et affiche le motif, comme la basilique.

**Second modèle** (U3, G § 12) : `elancement=2.5 travee=0.583 basCote=0.583 chapiteau=0.25 triforium=0.42 teteArc=0.31 teteRampant=0.51`, le reste aux défauts.

## 5. Signatures et fichiers

Lot 1, dans `src/cgarchi/` : `gothic_arc.{h,cpp}` (arc brisé, baie), `gothic_plate.{h,cpp}` (dalle percée, contour entaillé d'arcades),
`shape_grammar_gothic.{h,cpp}`, `data/grammar_gothic_church.grammar`. Terminaux : `dalle`, `rouleau`, `arcboutant`, `croupe` ; leur contrat est dans l'en-tête.
Contrôles : `test/gothic_church_checks.h`, `test/tu_cgarchi_gothic_plate.cpp`, `test/tu_cgarchi_gothic_church.cpp`, `cgarchi-cli/tests/check_gothic_church_commands.py`.

Lots suivants :

```cpp
// gothic_plate.h
PiercedPlate Tracery(double width, double springing, double sill, int lights, double main, double secondary, int n);

// gothic_vault.h
struct VaultArch { Point2 foot, toward; PointedArc arc; double springing; RibSection section; bool built; };
struct VaultWeb  { std::size_t edgeA, diagA, edgeB, diagB; };          // rangs dans arches
struct VaultBay  { std::vector<VaultArch> arches; std::vector<VaultWeb> webs; double doming, thickness, springerHeight; int courses, steps; };
struct VaultPiece { std::unique_ptr<Mesh> mesh; VaultRole role; };     // nervure, voûtain, sommier, clef
std::vector<VaultPiece> BuildVault(const VaultBay&);
VaultLevels LevelsOf(const VaultBay&);                                  // dessus, pour les tests ; la grammaire a sa propre formule
```

- Terminaux à venir : `remplage`, `voute`, `voute_abside`, `pile`, `faisceau`.
- `parameterized_gothic_church.h/.cpp`, sur le patron de la basilique (lot 6). Le lot 6 modifie aussi `gothic_parametric_catalog.*`, `cgwasm/wasm_api.cpp` (`shapeError`),
  `cgwasm/tools/check_module.mjs`, `material_groups.mjs`, `print_export.mjs`, `maker/web/index.html`, `js/gothic_catalog.js`, `.github/workflows/build.yml`,
  les tests de catalogue de `cggraph` et `maker.wasm`.

UV : murs en plan ; voûtains par triangle, avec la forme affine existante, abscisse le long du rang et longueur cumulée en travers.
Matières : pierre taillée pour piles, nervures, tableaux, arcs et contreforts ; moellon pour murs et dos des voûtes ; enduit pour l'intrados des voûtains ; ardoise, bois, dallage.
`ardoise` : couleur unie, sans image, même avec `materiaux=textures`. Un édifice roman ne la demande jamais ; ses fichiers ne changent pas, ce que le contrôle des octets vérifie.

## 6. Impression

| Pièce | Réelle | 1/100 | 1/200 |
|---|---|---|---|
| Voutain | 0,12 m | 1,2 mm | **0,6 mm** |
| Meneau principal ; secondaire | 0,25 ; 0,16 | 2,5 ; 1,6 | 1,25 ; 0,8 |
| Anneau, largeur de l'arc-boutant | 0,45 ; 0,68 | 4,5 ; 6,8 | 2,25 ; 3,4 |
| Chevron | 0,145 | 1,45 | 0,7 |

- `DeriveForPrint` porte l'épaisseur du voûtain à 0,8 mm imprimés, dans la limite de 0,20 m (GE-13), soit 0,16 m au 1/200. L'épaississement va vers le haut ; les refus sont réévalués, avec leur motif.
  L'affichage ne change pas. Le seuil de 0,8 mm est [hors source].
- **Poches de résine.** Les combles sont fermés : au-dessus des voûtes hautes et des bas-côtés. Jours nécessaires : pignon ouest, et un par comble de bas-côté.
  Appui : bahuts « percés d'ajours pour éclairer et aérer la charpente » (VLD II, BAHUT, relu dans le texte extrait). Avec ces jours, l'église entière n'a aucun grand vide clos [M].
- Encombrement du prototype au 1/100 : 542 × 296 × 372 mm.
- Couverture : une ardoise a 10 à 15 mm d'épaisseur [VLD I, ARDOISE] [T], soit 0,1 à 0,15 mm au 1/100, sous le détail minimal de 0,2 mm. Toit lisse. Le relief existant pose des tuiles **canal**, fausses sur 58° ; l'export le refuse avec son motif, comme le relief des pierres, et la page ne l'offre pas. Les pans restent plans et convexes, ce qu'exigerait `AddTileRelief` [V].
- Barlotières de 0,03 × 0,022 m [VLD I, ARMATURE, fig. 7] [T] : 0,3 mm au 1/100. Avec les vitrages, jamais dans l'export.

## 7. Conventions GE (préfixe absent du dépôt suivi)

| N° | Convention |
|---|---|
| GE-1 | Mur haut de 1,0 m centré sur l'axe des piles ; nu de la pile haute à 0,9 m (G § 0.6) |
| GE-2 | Appentis arrêté 0,30 m sous `appui`, fenêtre 0,35 m au-dessus : G donne la même cote au toit et à l'appui |
| GE-3 | Triforium aveugle en arcature plaquée : panneau percé de 0,45 m devant un mur de 0,55 m. Le passage de 0,9 m de G § 4 n'est pas creusé |
| GE-4 | Arcature : baies de 0,84 m, au pas de 1,15 m, en nombre déduit de la travée |
| GE-5 | Fenêtres basses : la moitié de la travée, 3 m au plus, et 0,10 m au moins d'une culée à leur bord ; appui à 0,15 H, naissance 0,35 m au-dessus du chapiteau |
| GE-6 | Dos des nervures relevé de 3 cm dans le voûtain |
| GE-7 | Rives des voûtains 5 cm dans les murs |
| GE-8 | Bombement du bas-côté réduit au prorata de la ligne de clef |
| GE-9 | Faisceau de trois colonnettes sur un dosseret plein ; sans lui, chaque pile garde une fente close de 0,2 m³ [M] |
| GE-10 | Arc-boutant large de 0,45 fois la culée, soit 0,68 m : rapport mesuré sur un plan de VLD I (§ 14). Le prototype a 0,60 m |
| GE-11 | Première et dernière lignes : demi-piles adossées, pour ne rien laisser traverser la façade ni le mur est |
| GE-12 | Culées à travers l'appentis, avec filet de pierre (G § 8.2 [T]) : exception à la règle romane « rien ne traverse un toit » |
| GE-13 | Voutain jusqu'à 0,20 m, pour l'impression |
| GE-14 | 3 et 4 travées admises, pour des modèles légers |
| GE-15 | Abside : contreforts d'angle de 1,9 m de saillie, 1,3 m au-dessus du triforium ; larges de 1,2 m au plus, bornés par les fenêtres : 1,06 m aux défauts. Largeur et glacis sans source |
| GE-16 | Façade provisoire : mur nu de 1,05 m ; portail sans ébrasement de 3,20 m, naissance à 4,20 m ; une fenêtre de 0,43 W, naissance S, appui à 0,4 H et 0,60 m au moins au-dessus du portail, qui a une cote fixe ; une fenêtre par bas-côté ; trois jours de comble : 1,0 m de large, de 2,5 à 4 m au-dessus de l'arase, naissance de l'arc ; 0,70 m, de 1,7 à 0,95 m sous l'appentis |
| GE-17 | Remplage sans surhaussement (d = 0), sans lobes, écoinçons pleins |
| GE-19 | Tête de l'arc-boutant enfoncée de 10 cm dans la pile haute, contre VLD I, fig. 53, qui la veut libre [T] : sans prise, le modèle ferait deux morceaux |
| GE-20 | Tailloir carré, côté 1,14 fois la pile hors tout, soit 2,12 m ; carré jusque vers 1250 [VLD I, ABAQUE] [T]. Profil : un bandeau et un biseau, sans source |
| GE-18 | Pas de chevrons ajusté pour diviser la travée : cinq pas par ferme, deux fermes par travée |
| GE-21 | Ardoise lisse ; teinte (88, 98, 112) sans source |
| GE-22 | Rouleau des grandes arcades : 0,30 m de haut [VLD I, APPAREIL] [T], 0,52 m d'épaisseur, en retrait de 0,24 m des deux nus du mur ; épaisseur et retrait sans source |
| GE-23 | Fenêtres hautes : 0,40 m de moins que le formeret, et 0,51 m au moins de l'axe d'une pile à leur bord ; 0,44 m de l'arête des pans à l'abside |
| GE-24 | Fenêtres basses de l'abside : les trois quarts du pan intérieur au plus. Bout des bas-côtés : la moitié du bas-côté, 2,8 m au plus, et 0,10 m au moins d'une pile haute à leur bord |
| GE-25 | Culée : glacis de 1,2 m sous le sol du triforium à 0,6 m au-dessus ; tête en pente de 0,8 m autour du rampant ; 0,4 m en avant du mur dans le bas-côté, de la face que G § 0.6 donne à la culée |
| GE-26 | Pile haute : dosseret jusqu'au nu de 0,9 m (GE-1), à 0,10 m des fenêtres voisines ; pied droit, 0,5 m sous le chapiteau, visible dans le bas-côté ; tête en glacis de 0,3 à 1 m sous l'arase |
| GE-27 | Toits : épaisseur verticale de 0,25 m, 0,20 m à l'appentis ; égout de 0,35 et 0,30 m ; débord de 0,25 m sur la façade |
| GE-28 | Corniche : dalle nue de 0,33 × 0,45 m, au dos parallèle au toit |
| GE-29 | Prises entre pièces de 3 à 12 cm, 30 cm pour les contreforts d'angle de l'abside, 10 cm dans le sol, 2 cm de décalage aux première et dernière lignes, clef noyée de 16 cm dans l'onglet de deux pans : sans rôle architectural, pour que l'union soit d'un seul tenant et sans faces confondues |
| GE-30 | Sol : dalle de 0,40 m, qui déborde de 0,20 m au moins |

## 8. Contrôles

| Contrôle | Doit pouvoir échouer sur |
|---|---|
| Pièce close, orientée, volume positif (`romanesque_mesh_checks.h`) | une face retirée ; une face retournée |
| **Pas de repli** : enroulement jamais négatif, pièce par pièce | voûtains partant de la naissance ; plancher de 0,35 |
| **Pas de jour nervure-voûtain** : points des arêtes hautes dans un voûtain, un sommier ou un mur ; aucun dehors | relèvement nul : 412 points sur 512 [M] |
| Voutain engagé dans le mur : tout le bord de rive | rive déplacée de 6 cm vers la nef |
| **Voûtes étanches** : jours des combles bouchés, exactement trois grands vides clos | un voûtain retiré, ou écarté du mur de 20 cm [M] |
| Un seul morceau, en union au pas de 0,25 mm (1/100) | clef remontée de 1 m |
| Vides clos ≤ 1 mm³ au 1/100 | jours du comble bouchés ; dosseret retiré |
| Coplanaires superposées **visibles** | prototype : le détecteur en trouve une cinquantaine de familles, surtout enfouies [M] |
| Second jeu de valeurs (G § 12) : admis, S à 23,2 m, clef du bas-côté à 11,9 m | domaine non élargi |
| Baies libres : rayon à travers chaque lancette et chaque œil | un trou bouché |
| Niveaux : ceux du script de G, à 0,01 m, relevés **sur le maillage** | `brisure` fixée dans le terminal |
| Refus du § 4 : un jeu de réglages par motif, et son voisin admis | condition retirée |
| Tirage : 200 jeux ; maillage clos ou refus motivé, jamais une exception | refus de triforium retiré : H = 17,5 m échoue [M] |
| Octets des formes et fichiers existants, avant et après | un épsilon ajouté au mur roman |
| Module : 36 et 5 ; page : 60 ms à l'inactivité, message de refus lisible | compte laissé à 35 |

Au lot 1 : pièces closes, un seul morceau, vides clos, coplanaires visibles, second jeu, baies libres, niveaux, refus, tirage, octets. Les autres lignes attendent les voûtes et la page.

Tests au bit près seulement à l'intérieur d'une même unité de compilation : `ci-linux` contracte en FMA.
Union : enroulement cumulé sur des colonnes verticales, dans `test/gothic_church_checks.h`, au pas de 5 cm, soit 0,5 mm au 1/100.

### Résultats du lot 1 [M]

| Contrôle | Défaut | Nef élancée |
|---|---|---|
| Triangles ; pièces | 7 580 ; 89 | 7 580 ; 89 |
| Morceaux, union au pas de 0,25 mm au 1/100 | 1 | 1 |
| Vides clos, même pas | aucun | aucun |
| Même union par un second programme, au pas de 0,25 mm au 1/250 | 1 morceau, aucun vide | 1 morceau, aucun vide |
| Niveaux du script de G § 0.6 retrouvés dans le STL (8) | tous, à 2,7 mm près | tous, à 2,7 mm près |
| Encombrement du sol et des toits, au 1/100 | 545 × 300 × 372 mm | 614 × 320 × 438 mm |

- Tirages, dont une bonne moitié resserrée autour des défauts pour en admettre assez : 911, 526 construits, tous d'un morceau, sans enroulement négatif ni vide de plus de 1 mm³ au 1/100 (pas de 0,5 mm) ; 385 refus, tous motivés par une contrainte. La suite en refait 400, plus de 200 construits, pièces closes.
- Cas négatifs vus : toit relevé de 1 m (deux morceaux, par les deux programmes et par le tirage) ; cavité de 27 mm³ dans un cube ; condition `teteRampant` retirée (le tirage rend une erreur de terminal) ; naissance d'arcade relevée de 5 cm ; rouleau au nu du mur ; pile haute élargie ; bords de baies en moellon ; image en miroir ; faces non réorientées ; refus du relief des pierres retiré.
- Églises romanes, tholos, temple, roses et colonne : 75 fichiers GLB, STL, 3MF et réponses, identiques à l'octet avant et après la matière ardoise. Une teinte du bronze changée d'une unité en fait différer 6.
- Durée d'un appel de la CLI aux défauts, écriture comprise : 0,11 s.

## 9. Lots

Chaque lot laisse un édifice entier, clos, dérivable par la CLI. La forme n'entre au catalogue qu'au lot 6. Triangles : ordre de grandeur aux défauts.

| Lot | Contenu | Accepté si | Triangles | Risque |
|---|---|---|---|---|
| **1. Gros œuvre** (livré) | `gothic_arc`, `gothic_plate`, bibliothèque, matière `ardoise`, grammaire : murs, arcades à rouleaux, baies sans remplage, abside, façade, contreforts, culées, arcs-boutants, toits, sol ; tous les refus | un morceau ; niveaux ; refus ; vides ≤ 1 mm³ ; octets romans inchangés | 7 580 (15 000 prévus) | Église sans voûte : combles ouverts sur la nef |
| **2. Supports et triforium** | piles, demi-piles, faisceaux sur dosseret, responds, arcature, corniches, filets | rien ne ressort de la façade ; fente close des faisceaux absente | 27 000 | Coplanaires aux chapiteaux |
| **3. Voûtes** | `gothic_vault` : nef, bas-côtés, abside, jours des combles | § 8, lignes 2 à 6 ; tirage de 200 | 95 000 | **Le plus fort** : poches des naissances de bas-côté, replis (5 tirages sur 62), 28 points d'arête d'ogive |
| **4. Remplages** | 2 et 4 lancettes, œils ; vitrages en option, absents par défaut | chaque vide traversé ; meneaux ≥ 0,16 m | 110 000 | Budget : descendre à 3 pas par rang si besoin |
| **5. Charpentes** | chevrons-fermes, fermes maîtresses, croupe, demi-fermes, faîtières | entrait au-dessus du voûtain ; bois sous les toits | + 7 000, 500 pièces | Nombre de pièces, non mesuré |
| **6. Exposition** | catalogue, CLI, wasm, page, CI, STL, GLB, 3MF, épaississement du voûtain | 36 / 5 ; les trois fichiers relus ; durée ≤ 0,3 s dans la page | – | Durée |

Une revue après les lots 1, 3 et 6. Pas de lot de tuiles plates : la couverture est d'ardoise lisse (U1).

## 10. Réserves et journal

| Réserve | Levée par | Sens du biais |
|---|---|---|
| V1. Durée dans la page, estimée à 0,15 s : la basilique prend 25 ms pour 17 000 triangles sous Node [M], extrapolé en proportion | mesure au lot 3 sous Node, au lot 6 dans Chrome | minorant : la voûte calcule plus par triangle |
| V2. Budget de 110 000 : prototype à 99 708 avec 8 × 4, remplages à 2 lancettes, sans charpente | compte au lot 4 | minorant |
| V3. Union de l'église entière vue au pas de 10 cm seulement ; 2 travées au pas de 5 cm : 178 petites poches, 6 l au plus | pas de 2,5 cm travée par travée, au lot 3 | optimiste |
| V4. Relief des tuiles et des pierres jamais lancé sur ces formes | étape 4 | inconnu |
| V5. Coplanaires visibles non triées des enfouies | contrôle au lot 2 | pessimiste |
| V6. Charpente comptée, non construite | lot 5 | inconnu |

Journal de prédictions. Causes : 1 affirmation non vérifiée ; 2 instrument biaisé ; 3 environnement ; 4 structure sans charge ; 5 critère non falsifiable ; 6 excès de pessimisme ; 7 contrôle neutralisé par le code.

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| Prototype | un dos de nervure plat suffit | points d'arête hors des voûtains | 412 sur 512 | faux | 1 |
| Prototype | normale ordinaire aux bords | poches en union | une vingtaine | faux | 1 |
| Prototype | cotes fixes de l'arcature | tirage | 5 échecs, H < 18,5 | faux | 1 |
| Lot 1 | 15 000 triangles | CLI | 7 580 | moitié moins : une dalle percée n'a que ses propres sommets | 6 |
| Lot 1 | un morceau, vides ≤ 1 mm³ | deux programmes d'union | 1 morceau, aucun vide | aucun | |
| Lot 1 | niveaux de G à 0,01 m | sommets du maillage | 2,7 mm au plus | aucun | |
| Lot 1 | seuls quatre réglages, écartés des défauts, sont refusés | CLI, dichotomie | huit | faux : `largeur`, `travee`, `basCote` et `culee` aussi (§ 4) | 1 |
| Lot 1 | roses et colonne identiques à l'octet | empreintes | identiques | la première série comparait des refus « maillage vide » ; il y faut `sortie=maillage` et un contrôle de présence des fichiers | 2 |
| Lot 1 | un sommet non fini est refusé comme tel | test | refusé comme « sommets confondus » | faux ; la finitude se juge avant les distances | 1 |
| Lot 1 | une matière ajoutée en fin de liste ne touche rien au roman | TU complète | fichiers identiques, mais deux tests des UV romans en échec | faux pour les tests : ils comptaient `kMatters` entier ; ils comparent maintenant les noms, sans l'ardoise | 1 |
| Lot 3 | 95 000 triangles, vides ≤ 1 mm³ | CLI, union | | | |
| Lot 6 | ≤ 0,3 s | page | | | |

**Charge.** Opération la plus fréquente : la régénération à chaque réglage. Le coût suit le nombre de triangles, dominé par `(4 (travees × 3) + 6) × 2 × rangs × pas`.
Rien n'est quadratique dans la voûte. La triangulation d'une dalle l'est en nombre de sommets : couper les murs par travée si un contour dépasse 500 sommets.

## 11. Prototype

Les cotes et les mesures [M] des voûtes viennent d'un prototype numérique hors du dépôt : une église entière de 809 pièces, ses travées isolées, et un tirage de 67 jeux de réglages.
Il ne sert pas de référence ; chaque lot refait ses mesures sur la grammaire. Ses piles des lignes 0 et 7 perçaient la façade et le mur est : GE-11.

## 12. Contradictions relevées dans G

1. **Brisure du doubleau** : 0,667 au § 0.3 et dans le script ; le § 3 recommande pour T0 l'équilatéral, et son code l'emploie. Retenu : 0,667, réglable jusqu'à 1.
2. **Travée** : t/W = 0,50 (§ 0.3), 0,577 dans le « choix proposé pour T0 » du § 3, qui mène aussi à H/W ≈ 3,1. Retenu : 0,50.
3. **Lancettes** : 2 au § 0.3 ; le § 4.4 en demande 4 dès 3,5 m, et le § 4 limite le vide entre meneaux à 1,30 m. La baie par défaut fait 4,9 m. Retenu : 4, par la règle.
4. **Œil** : rayon 0,25 L au § 0.3 ; 0,324 L (surhaussement 0,20 L) au § 4.4. Retenu : 0,25.
5. **Appentis** : 23 à 46° admis au § 0.4 ; le § 8.2 demande d'ajuster hors de 40 à 55°. Le défaut, 34°, sort de la seconde plage. Retenu : § 0.4.
6. **Appui des fenêtres hautes** = haut de l'appentis, exactement : ni tuile, ni filet, ni glacis n'y tiennent (GE-2).
7. **Bombement** de 0,50 m oublié par les tests du script : la voûte monte à 25,03 m et non 24,52, celle du bas-côté à 11,13 et non 10,86. Les défauts passent encore.
8. **Comble** : 58° au § 0.3, 60° au § 8. **Chevrons** : 0,62 et 3,1 m ne divisent pas la travée de 6 m ; le § 8 dit lui-même 0,60 et 3,0.
9. **Chéneau** au § 0.3, mais « sans rigole » sur l'arc-boutant : l'eau n'a pas de chemin. Chéneau laissé à l'étape 4.
10. **Naissance S** : 0,73 H au § 0.3, 0,75 au § 4. Elle est calculée, donc sans effet.
11. **Culée** : 2,3 m en valeur fixe ; le même script la refuse dès W > 12,8 m. À lire comme 0,49 L.

## 13. Décisions de l'utilisateur

- **U1. Couverture : ardoise lisse**, le défaut de G § 0.5. Écartée : la tuile plate à crochet, variante de Champagne et de Bourgogne, avec un relief neuf à l'export.
- **U2. Triforium : arcature plaquée**, sans passage. Écartée : la galerie creuse de 0,9 m, qui ajoute un vide étroit à purger et change le mur haut.
- **U3. Proportions : H/W = 2,0 par défaut** (T0-a) ; la nef type de VLD I, H/W = 2,5 et W = 12 m, offerte comme second modèle. Les deux passent tous les refus [M].

## 14. Ce que le tome I change

Lu dans le texte extrait et sur les gravures ; édition sans pages.

| Sujet | Apport | Statut, référence | Effet sur le plan |
|---|---|---|---|
| **Largeur de l'arc-boutant** | Aucune cote. Mais le plan des transepts de Paris montre l'arc et la culée : 9 px sur 19 et 20, soit **0,45 à 0,47** ; 0,64 contre la partie rétrécie d'une culée. Schéma de 300 px, ± 1 px, donc ± 15 %. À la même échelle réduite, le plan d'Amiens donne des arcs presque aussi larges que leurs culées (7 px pour 8) | [F], ARC-BOUTANT, fig. 71 ; fig. 72 | **Comble** : GE-10. Arcs de Paris refaits au XIVe s. selon VLD |
| Tracé | Centre en dedans des piles de la nef | [T], fig. 57 | Confirme `0,2 L` |
| Rayon, anneau | ≈ 1,0 à 1,07 L ; 0,43 m | [F], fig. 55 (G § 12) | Confirme l'anneau de 0,45 ; rayon gardé à 1,2 L |
| Pente du rampant | 32° ; 27 et 28° à Saint-Denis | [F], fig. 23 et 55 | Confirme 32° contre les 43 à 54° de CONSTRUCTION |
| Niveau de la tête | r = 0,31 et 0,51, plus bas que les plages de Choisy ; poussée de la naissance à la mi-hauteur de la voûte | [F], ARCHITECTURE RELIGIEUSE, fig. 23 ; [T], fig. 51 | Domaines élargis ; défauts gardés |
| Tête libre dans la pile | L'arc doit pouvoir glisser | [T], fig. 52, 53 | Contredit la fusion : écart GE-19 |
| Culée | 0,8 à 0,95 L à Saint-Denis | [F], fig. 55 | Domaine jusqu'à 0,95 |
| Moulures de l'arc | Aucune avant 1250 environ | [T] | Confirme l'arc nu |
| Tailloir | Carré jusque vers 1250, débordant, assise distincte | [T], ABAQUE, fig. 3 et 4 | Corrige le tailloir octogonal du prototype : GE-20. Profils dessinés sans échelle |
| Abside à pans | Le plan polygonal remplace le demi-cercle à cause des nervures et des grandes fenêtres à meneaux, « lesquelles ne peuvent s'appareiller sur un plan circulaire » | [T], ABSIDE | Confirme le parti. Ni nombre de pans, ni cote |
| Hauteur de la nef | W = 12, bas-côté 7, H = 30 m, fenêtre deux fois l'entre-deux des piles | [T], ARCHITECTURE RELIGIEUSE, fig. 23 | Second modèle, U3 |
| Bahut | 0,60 m | [T], même figure | Contre 1,25 m au § 8 de G ; compris ici dans l'arase |
| Couverture | 45° est « la pente la plus roide pour de la tuile » ; au-delà, ardoise clouée | [T], ARDOISE | Matière du toit : U1 |
| Arcs brisés | Joint vertical au sommet, sans clef ; rangs de 0,30 à 0,40 m | [T], APPAREIL, fig. 16 et 17 | Confirme les nervures coupées d'aplomb au sommet et le rouleau de 0,30 m |
| Voûtains et arcs | Jamais liés, seulement portés | [T], ARC | Écart invisible GE-6 |
| Formeret | Traverse souvent le mur et sert d'archivolte à la fenêtre haute | [T], fig. 44 | Confirme la fenêtre concentrique au formeret |
| Barlotières | 0,03 × 0,022 m ; panneaux de 0,60 à 0,80 m | [T], ARMATURE, fig. 7 ; [D] pour le sens de la seconde cote | Comble : lot 4, option vitrages |

## 15. Corrections à porter dans le README

Le § 12 y est déjà ; ces points restent, dans l'état lu le 2026-12-30.

1. **§ 12, « Manques », et § 13** : « le tome I ne la donne pas » reste vrai pour une cote ; ajouter la mesure de la fig. 71 (rapport arc / culée de 0,45 environ, ± 15 %) et la remarque sur la fig. 72. Même renvoi dans les manques des § 1, 2 et 9.
2. **§ 0.3, plages** : le jeu de la fig. 23, dit « utilisable » au § 12, en sort : t/W et A/W = 0,583 (plages jusqu'à 0,57 et 0,58), chapiteau 0,25 (dès 0,27), triforium 0,42 (dès 0,44), intrados r = 0,31 (dès 0,43), rampant r = 0,51 (dès 0,63). Élargir, ou marquer ces plages comme celles de Choisy.
3. **§ 0.3, fenêtre haute** : donner le seuil de 3,5 m du § 4.4 ; la travée par défaut relève alors de 4 lancettes.
4. **§ 8, table des paramètres** : « Couverture par défaut : tuile plate » contredit l'ardoise des § 0.3 et 0.5.
5. **§ 8, bahut** : ajouter 0,60 m [VLD I, ARCHITECTURE RELIGIEUSE, fig. 23] à côté de 1,25 m.
6. **§ 0.3, appui et appentis** : écrire une réserve de 0,30 m entre le haut du toit et l'appui ; VLD I compte 1 m pour « le filet de ces combles, et l'appui ».
7. **§ 0.6, script** : compter le bombement dans les deux tests de voûte ; donner la culée en part de L.
8. **§ 3** : « recommandée pour T0 » (Reims, équilatéral) et « choix proposé pour T0 » (t = W/√3) contredisent le § 0.3.
9. **§ 8.2** : plage d'appentis de 40 à 55° contre 23 à 46° au § 0.4 ; la fig. 23 donne 32°, comme Choisy.
10. **§ 12, abside** : ajouter la raison du plan polygonal donnée par ABSIDE.
