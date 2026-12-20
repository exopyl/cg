# Rosaces gothiques dans `cgarchi` — étude de faisabilité

Statut : **analyse seule**, aucun code écrit (recette `feasibility-analysis` du plugin `devagents`). **Plan arrêté le 2026-12-11** sur la piste B + E après décision de l'utilisateur (§4, §5).
Base lue : `main` à `cecd1bc` (arbre de travail, fichiers non commités compris). Date : 2026-12-11.

Statuts employés : **[V]** vérifié par lecture du code (chemin et ligne) ; **[M]** mesuré par un
instrument nommé ; **[E]** estimé (méthode et marge données) ; **[H]** hypothèse, avec ce qui la
confirmerait. Une absence constatée par recherche textuelle est un **minorant** de ce qui existe.

Sources de méthode : `C:\home\doc\papers\Architecture\Gothic\GothicRosaces` (`references.md`,
`Sources/`). Il n'existe **pas** de document d'état de l'art avec une section « Méthodes retenues » :
les méthodes de la §1 sont extraites ici, directement des quatre sources, sans recherche extérieure.
Les méthodes jugées trop floues sont signalées et remontées vers un futur `/sota` (§8), sans
réinstruire leur choix.

---

## 0. Cadrage

- **Périmètre** : `src/cgarchi` (C++17, `namespace cgarchi`). Le code gothique vit uniquement là ;
  `cgmath` et `cgmesh` fournissent les primitives génériques (`Circle`, `Arc`, `Polygon2`,
  extrusions, Clipper2).
- **But** : produire des rosaces (roses) gothiques — tracé 2D (pierre, verre, lignes de dessin) puis
  maillage 3D — exposables par le catalogue `GothicParametricShapes()`.
- **Langage** : C++17 uniquement (aucun script d'outillage prévu, sauf décision Q9).
- **Skills appliqués** : `global-context` (règle de mesure), `cpp-specialist` (fait foi),
  `cpp-coding-standards`, `cmake-patterns`.

---

## 1. Méthodes extraites des sources

Abréviations : **VLD** = Viollet-le-Duc 1866, article « Rose » (`.md` + 15 planches) ;
**CBB** = Charbonneau, Boulerice, Booth, ITcon 2006 (fichier « 2005 ») ; **CBBT** = même équipe,
eCAADe 2006 ; **SH** = Samper & Herrera, Nexus 2016.

CBBT reprend CBB presque mot pour mot (mêmes figures, même code Scheme en image, fig. 3) : il
n'apporte **aucune méthode supplémentaire**.

Niveau de précision : **T** = implémentable tel quel ; **C** = implémentable à condition de compléter
par une convention (à consigner au registre) ; **F** = trop flou pour être implémenté (remontée §8).

| # | Méthode | Source (section, figure) | Ce qu'elle permet de construire | Paramètres | Niveau |
|---|---|---|---|---|---|
| M1 | **Arbre de décisions typologique** (modèle procédural) | CBB p. 366-368 (§5), fig. 6 ; code Scheme p. 369 | Toute rose d'Île-de-France XIIe-XIIIe, par une suite ordonnée de choix, chaque choix conditionnant les suivants | 1. cercle d'enveloppe ; 2. taille : oculus / petite / moyenne / grande ; 3. catégorie : *flat plate* / *wheel* ; 4. nombre de lobes 3, 4, 5, 6, 8 ; 5. type de lobe : régulier / semi-circulaire / segmentaire / outrepassé (*horseshoe*) ; 6. orientation : lobe de tête sur l'axe vertical ou oblique ; 7. profil : chanfrein total / intérieur / extérieur / droit ; 8. écoinçons : rien / cercle / trèfle / trèfle renversé / quadrilobe type 1 ou 2 / ajouré | **C** : l'ordre et le domaine des choix sont donnés ; la **géométrie** de chaque option ne l'est pas (ex. : rayon d'un lobe « segmentaire ») |
| M2 | **Règles de domaine liées à la taille** | CBB p. 368 | Contraintes de cohérence du générateur | petite rose : ≤ 8 lobes ; grande : 8 à 12, jamais < 8 ; type de lobe fonction du nombre ; quadrilobe privilégié (4 variantes) | **T** (règles de validation) |
| M3 | **Variantes d'oculus** | CBB p. 369 (code), fig. 7 ; CBBT fig. 5 | Oculus nu, chanfreiné avec ou sans bandeau (*trim*), oculus quadrilobé de types Oulchy / Saint-Médor / Nanteuil × 3 moulures | `type-oculus` ∈ {0, 1, 2}, `trim-type`, `type-quatr` ∈ {0, 1, 2}, `moulding-type` ∈ {0, 1, 2} | **C** : arbre des variantes donné, procédures `quatr0..2`, `mould0..2` non publiées |
| M4 | **Quadrilobe par quadrature** | CBB fig. 3 (étude d'Oulchy-le-Château) ; CBB p. 363 (Φ, √2) | Quadrilobe : carré pivoté, quatre centres de lobes C1..C4, joints rayonnant depuis le centre d'un lobe | rapport √2 (quadrature), Φ cité ; position des centres lisible sur la figure seulement | **C** (relevé de figure, grille non cotée) |
| M5 | **Classement par appareillage** : *wheel* (joints convergeant vers un centre unique) vs *flat plate* (joints convergeant vers les centres des lobes) ; joint jamais dans un redent, toujours au milieu d'un lobe | CBB p. 365, fig. 4 ; p. 368 | Lignes de joints (stéréotomie), et la catégorie de M1 | catégorie, orientation | **T** pour les lignes de joints d'un multilobe ; sans effet sur la silhouette pierre / verre |
| M6 | **Roue rayonnante à zones concentriques** | VLD p. 44-47, fig. 2 A, fig. 3 (Mantes), fig. 4-5 (Paris ouest), fig. 6 (Braisne) | Rose à rayons : œil central renforcé, zone intérieure de n compartiments, arcature clavée, zone extérieure de 2n compartiments, arcature extérieure | division principale « du dodécagone » (12), Paris ouest 12 / 24 ; diamètre du vide (Mantes 8 m, Paris 9,60 m) ; « vides sur les axes » (roses primitives) ou « rayons sur les axes » (après le milieu du XIIIe) ; colonnettes base vers le centre ou vers la circonférence (3D) | **C** : structure et comptes donnés ; forme exacte des têtes d'arcature à relever sur fig. 4 |
| M7 | **Rose inscrite dans un carré** à écoinçons aveugles ou ajourés | VLD fig. 2 C, fig. 7 (Paris transept sud, 1257), fig. 9 (Saint-Germain-en-Laye, ≈ 1240) | Cadre carré ; écoinçons = carré − cercle ; inférieurs ajourés, supérieurs aveugles (Paris) ou tous ajourés (Saint-Germain) ; remplissage par grand cercle **B/G** + triangles curvilignes **R** / trèfles **H** | côté du carré (Saint-Germain : 10,20 m, fig. 9 A) ; 4 drapeaux ajouré / aveugle | **C** (contenu des écoinçons à relever sur figure) |
| M8 | **Rose sous arc brisé** (variante champenoise) | VLD fig. 2 B ; p. 57-58 (Reims) ; fig. 10 (Saint-Nicaise) | Cadre = arc brisé ; espace *a* au-dessus du cercle, ajouré ou non | arc du cadre ; cercle clavé épais (Reims transept 1,60 m ; Reims ouest 2,18 m) | **T** pour le cadre (réutilise l'arc brisé existant) |
| M9 | **Hiérarchie des membres et sections** | VLD fig. 5 (Paris ouest), fig. 8 (Paris transept), fig. 9 L / M, fig. 12 G / H | Trois niveaux de membres : principaux, secondaires, tertiaires (redents), chacun avec son profil ; profil intérieur plus plat que l'extérieur ; vitrail en applique (avant ≈ 1240) ou en feuillure | Paris ouest : arcatures ≤ 0,23 m, colonnettes 0,18 m renfort compris, colonnette intérieure Ø 0,14 m ; Paris transept : claire-voie de 0,47 m ; compartiments de Reims 0,24 m | **C** : cotes chiffrées pour Paris ; profils à numériser sur des planches d'environ 600 px |
| M10 | **Tracé flamboyant cellulaire** (Sainte-Chapelle du Palais, XVe) | VLD p. 62-64, fig. 12 (un douzième à 0,03 m pour m) | Six rayons rectilignes, segments remplis de deux courbes principales et d'un réseau secondaire | rayon de l'œil *ab* ; *bc* divisé en 3 ; hexagone de diamètre *ae* ; centres *f* sur ses côtés, *h* sur *ff'* ; point *j* au tiers de l'arc *cB* ; tangente de *j* à *gi* = axe ; centres *K*, *n*, *o*, *p*, *r* « cherchés » ; triangles équilatéraux pour les lobes secondaires et les pointes des redents | **C / F** : chaîne principale décrite pas à pas, mais plusieurs centres « cherchés » (par tangence, non dits), et le texte renvoie à la figure |
| M11 | **Étrésillons obliques anti-rotation** (Libergier) ; **compartiments engendrés par un pentagone** (Amiens nord, ≈ 1325) | VLD p. 59-61, fig. 10, fig. 11 ; p. 61 | Rayons non concourants : jambettes obliques, rayons dirigés vers les sommets d'un pentagone-œil | aucun chiffre | **F** (une phrase et une figure chacun) |
| M12 | **Roses à dalles et à redents** (Bourgogne, Midi) | VLD fig. 13 (Montréal, dalles de 0,13 m, trois rangs de demi-cercles ajourés), fig. 14 (Langres, redents clavés, cercle de fer), fig. 15 (Royat, six lobes, cinq rangs de claveaux) | Petites roses *plate tracery* : couronnes de demi-cercles ou de redents | rangs, nombre d'éléments par rang, épaisseur | **C** (formes simples, comptes lisibles sur les figures) |
| M13 | **Données chiffrées de roses réelles** | VLD *passim* ; voir §1.2 | Cotes de référence pour des préréglages et des contrôles d'ordre de grandeur | diamètres, épaisseurs, sections, ratio pierre / surface | **T** (données), réserve R4 sur leur mode de mesure |
| M14 | **Paramètre de rugosité par comptage de boîtes** Ps, Pr | SH p. 400-406, fig. 2, fig. 4 ; formules (5) à (8) | Mesure de complexité d'un dessin de rose : lignes de dessin, parties pleines, parties vitrées | image 1024 × v px ; grilles de 32, 16, 8, 4 px ; s5..s8 = boîtes contenant du noir ; Ps = (1 / 6h)(−2y0 + 9y1 − 18y2 + 11y3), h = ln 2, yi = ln s(5+i) ; Pr = pente de régression des 4 points (ln 2^n, ln s_n) | **T** (formule et vecteur de test complets) |
| M15 | **Statistiques de référence** sur 15 roses | SH tableau 1 (p. 407), tableau 7 (p. 415) | Bande d'acceptation pour des roses générées | pleines : Ps 1,768 (σ 0,106), Pr 1,722 (σ 0,082) ; vitrées : Ps 1,865 (σ 0,077), Pr 1,820 (σ 0,094) ; dessin : Ps 1,369 (σ 0,187), sans motif statistique | **T** (données) ; réserve R3 sur leur transposabilité |
| M16 | **Trois dessins par rose** : lignes de dessin, parties pleines, parties vitrées | SH p. 400 et 403, fig. 2, fig. 5-7 | Les trois sorties qu'un générateur doit savoir rendre pour être mesuré | — | **T** |
| M17 | **Règles structurelles qualitatives** | VLD p. 43-53 | Œil plus épais que les rayons ; coupes normales aux courbes ; cercles clavés ; écoinçons qui répartissent la charge | aucun chiffre hors M9 | **F** pour la mécanique ; **C** pour une règle de proportion (anneau de l'œil plus large qu'un rayon) |

### 1.1 Vecteur de test de M14 (recalculé ici)

Données de SH (fig. 4, Troyes) : (s5, s6, s7, s8) = (984, 3 182, 9 259, 24 426).
Recalcul **[M]** (calcul manuel, logarithmes à 5 décimales) :

- Ps = (−2 ln 984 + 9 ln 3 182 − 18 ln 9 259 + 11 ln 24 426) / (6 ln 2) = 5,5414 / 4,1589 = **1,3324** ;
  l'article donne « ≈ 1,33 » : conforme.
- Pr = Σ (i − 6,5) ln s_i / (5 ln 2) = 5,3517 / 3,4657 = **1,5442** ; l'article donne « ≈ 1,55 ».
  **Écart de 0,006**, au-delà d'un arrondi à deux décimales (1,54). Cause non établie **[H]** :
  arrondi de l'article ou variante de la régression. Le test de l'instrument doit viser la valeur
  recalculée et nommer cet écart (réserve R2).

### 1.2 Données chiffrées extraites (VLD)

| Rose | Donnée | Source |
|---|---|---|
| Oculi romans | 0,50 à 1 m de diamètre ; roses de la fin du XIIe ≤ 5 à 6 m | p. 38-39 |
| Paris, triforium du chœur (1165-1170) | vide 2,85 m ; châssis de 8 morceaux en rayons de roue | p. 40, fig. 1 |
| Mantes, façade ouest (fin XIIe) | vide 8 m ; deux ordres de colonnettes, base vers la circonférence | p. 43-45, fig. 3 |
| Paris, façade ouest (≈ 1220) | vide 9,60 m ; 24 parties (zone extérieure), 12 (zone intérieure) ; arcatures ≤ 0,23 m ; colonnettes 0,18 m ; colonnette intérieure Ø 0,14 m ; surface 71,56 m² ; 0,146 m³ de pierre par m² | p. 45-49, fig. 4-5 |
| Paris, transepts (1257) | Ø 12,90 m ; inscrite dans un carré ; claire-voie de 0,47 m ; baie de 18,50 × 13 m ; 12 rayons principaux, 12 secondaires, 24 rayons sur le cercle principal doublé ; 143 m² ; 0,38 m³ / m² ; pilettes 0,20 × 0,36 m et 0,10 × 0,15 m | p. 49-54, fig. 7-8, note 6 |
| Saint-Germain-en-Laye (≈ 1240) | carré de 10,20 m entièrement ajouré ; 12 rayons principaux ; angle dessiné à 0,02 m pour m | p. 55-56, fig. 9 |
| Reims, transepts (≈ 1230) / façade ouest (≈ 1250) | cercles clavés de 1,60 m / 2,18 m ; compartiments 0,24 m / réseau 0,82 m ; sections 0,20 à 0,25 m² (Paris : 0,06 à 0,10 m²) | p. 57-58 |
| Montréal (Yonne) | dalles de 0,13 m, trois zones | p. 66, fig. 13 |
| Œils du Midi | 1 à 2 m de vide | p. 66 |

### 1.3 Typologie par époque (synthèse de VLD et CBB)

1. **Oculus** (roman, avant ≈ 1160) : baie circulaire nue, 0,5 à 1 m (VLD p. 38 ; CBB, type 0).
2. **Petite rose à remplage plat** (*plate tracery*, 2e moitié du XIIe) : multilobe découpé dans une
   dalle, joints vers les centres des lobes (CBB *flat plate*, Châlons-sur-Marne ; VLD fig. 13-15).
3. **Roue à rayons** (*wheel*, fin XIIe – 1220) : colonnettes-rayons, arcatures, œil (VLD fig. 1, 3,
   4, 6 ; CBB Beauvais, Noyon, Paris).
4. **Rayonnant** (1240-1260) : rose inscrite dans un carré, écoinçons ajourés, réseau à courbes et
   contre-courbes, trois niveaux de membres (VLD fig. 7-9).
5. **Variante champenoise** : rose sous arc brisé, cercle clavé épais (VLD fig. 2 B, Reims, fig. 10).
6. **Flamboyant** (XVe) : quelques rayons, segments remplis d'un réseau cellulaire (VLD fig. 12).

---

## 2. Cartographie de l'existant

### 2.1 Ce qui ressemble déjà à une rose

| Élément | Emplacement | Ce qu'il fait | Réutilisable ? |
|---|---|---|---|
| `Rosace` (démonstration) | `surface_architecture.h:95-121`, `surface_architecture.cpp:559-593` **[V]** | Contour d'un multilobe à lobes ronds tangents, cercle unité, 20 points par lobe, `Polygon2*` brut, `nFoils` non validé (dette `debt_cgarchi.md` §2.3) | **Non**, sauf sa formule (déjà dans `buildFoilRing`) |
| `architecture_rosace.obj` | écrit par le test `TEST_cgarchi_surface_architecture.rosace`, `test/tu_cgarchi_surface_architecture.cpp:299-321` **[V]** (6 lobes, 120 points) | Sortie de test écrite dans le répertoire courant (dette `debt_cgarchi.md` §2.4) | Le fichier **n'est pas présent** à la racine aujourd'hui **[M]** (`ls`, 2026-12-11) : il n'apparaît que si `TU` est lancé depuis la racine |
| Rosace couronnante de la fenêtre | `buildRosette` (`architecture_gothic_2d.h:228`), `rosetteTangentToLancets` (`architecture_gothic.h:243`) **[V]** | Cercle placé dans la tête de la baie (ellipse de Havemann, ou tangence aux lancettes) | **Non** pour la rose : placement dans une baie, pas une composition |
| Motif de rosace canonique | `rosetteVoidContours`, `architecture_gothic.cpp:160-197` (`gothic::detail`, `architecture_gothic_detail.h`, depuis R0 ; espace anonyme avant) **[V]** | Anneau + multilobe connexe (pointu ou rond) + un écoinçon (*eyelet*) par lobe | **Oui** pour l'œil et les petites roses (types 1-2), **après extraction** de l'espace anonyme |
| Fleurs : `cuspedOculusCcw` (`:77`), `cuspedFlowerPointed` (`:120`), `cuspedPetals` (`:306`) **[V]** | les deux premiers dans `gothic::detail` depuis R0, `cuspedPetals` anonyme | Multilobes ronds ou pointus ; la version pointue est un profil polaire r(θ), sûr pour tout n | **Oui** (extraction) ; la version polaire n'est **pas** un tracé au compas |
| `buildRosetteStone` | `architecture_gothic.cpp:360-401`, `[[maybe_unused]]` **[V]** | Prototype abandonné de roue : anneau, rayons, moyeu, pétales, par réunions Clipper2 | **Partiellement** : premier jet de M6, constantes en dur (0,72 R, 0,16 R, 0,06 R) |

### 2.2 Briques par méthode

| Méthode | Existe et réutilisable | Manque | Briques nécessaires |
|---|---|---|---|
| M1, M2 (arbre typologique) | Lecteur JSON strict commun `json_reader.h` (champs inconnus, domaines, chemins nommés) **[V]** ; rapport `GothicBuildReport` (`architecture_gothic.h:149-235`) **[V]** | Modèle de données de la rose ; schéma `gothic-rose/v1` ; règles M2 comme validations | Structures de description + validateur + lecteur |
| M3, M4 (oculus, quadrilobe) | `buildFoilRing` : lobes ronds ou pointus, n ∈ [3, 24], `phi0`, `orientLying` = orientation de CBB (`architecture_gothic_2d.h:258-312`) **[V]** ; `Circle::intersection` (`cgmath/geometry.h:133-147`) **[V]** | Lobes semi-circulaires, segmentaires, outrepassés (convention) ; quadrature ; bandeau | Multilobe générique (centre, rayon, n, ouverture du lobe) ; anneau par décalage |
| M5 (joints) | Rien | Lignes de joints | Polylignes de joints (sortie de dessin seulement) |
| M6 (roue à zones) | Arc brisé `buildArch` / `buildArchOffset` (`architecture_gothic_2d.h:78, 117`) **[V]** — **base horizontale supposée** (`ArchGeom::height`, `:61` ; trèfle « assumes a horizontal-base arch », `:354`) ; tête festonnée `cuspedArchOutline` (`architecture_gothic.cpp:227`, anonyme, **heuristique** : profondeur de redent 0,32 × corde, `:249`) **[V]** ; unité de fenêtre récursive `collectUnitVoids` (`:610-701`, anonyme, 17 paramètres) **[V]** ; groupe C_n / D_n exact `SymmetrySpec`, `Elements`, `Apply` (`gothic_microarchitecture.h:121-153`, espace `microarch`) **[V]** | Compartiment radial (coin d'anneau à tête d'arc) ; rotation des contours ; zones concentriques ; arcatures | Construction dans un repère local (base horizontale) puis rotation des anneaux ; symétrie 2D hors de `microarch` |
| M7 (carré, écoinçons) | Champs par booléen `filletPaths` (`architecture_gothic.cpp:148`, `gothic::detail` depuis R0) **[V]** ; `buildMouchette` à position libre (`architecture_gothic_2d.h:524`) **[V]** | Cadre carré ; contenu des écoinçons | Champ = cadre − cercle, rétréci ; motif placé dans le champ |
| M8 (arc brisé) | `buildArch`, `archOutlineCcw` (`architecture_gothic.cpp:61`, `gothic::detail` depuis R0) **[V]** | — | Cadre = contour d'arc |
| M9 (hiérarchie, profils) | Extrusion plate `extrudeToMesh` (`cgmesh/polygon_extrude.h:26`) **[V]** ; ébrasement `extrudeProfiledContours` (`cgmesh/extrude_profiled.h:123`) **[V]** ; barres fusionnées `fuseBarsOnPlate` (`bar_fusion.h:186`) : **un seul profil** pour toutes les barres, mis à l'échelle par barre (`FusedBar::scale`) **[V]** | Un profil par niveau de membre ; profil intérieur ≠ extérieur | Trois passes de fusion, ou un profil par barre dans `FusedBar` (changement d'interface) |
| M10 (flamboyant) | `Arc`, `Circle` (`cgmath/geometry.h`) ; `PlanArc`, `Intersect` exacts (`gothic_microarchitecture.h:90-199`) **[V]** | Interprète de construction à la règle et au compas | Script de construction (points, cercles, intersections, tangences) |
| M14-M16 (rugosité) | Aucun comptage de boîtes ni rasteriseur de polygone trouvé : `cgimg/image.h` n'offre que `flood_fill` (`:125`) **[V]** (absence constatée par recherche : minorant) | Rasterisation pleine et au trait ; comptage ; Ps, Pr | Module de mesure indépendant de la rose (anneaux ou `Polygon2` en entrée) |
| Région de pierre (toutes) | `buildGothicStoneRegion` : pierre = cadre − ∪ vides, garde morphologique, revalidation (`architecture_gothic_region.h:111`) **[V]** ; `buildLevel0StoneRegion` (`architecture_gothic.h:277`) **[V]** ; `gothicRegionToPolygon2`, `gothicRegionToContours` (`region.h:119, 122`) **[V]** | — | Réutilisation directe : le cadre est un anneau quelconque, cercle ou carré compris |
| Exposition | `ParametricShapeEntry` + `GothicParametricShapes()` (`gothic_parametric_catalog.cpp:23-29`) **[V]** ; `CatalogShapes()` lu par `maker/wasm_api.cpp:195` **[V]** | Une forme `ParameterizedGothicRose` | Voir §2.4 |

### 2.3 Contraintes héritées (inventaire par les déclarations)

- **Repère canonique et grille.** La fenêtre calcule dans un repère de largeur 200
  (`kCanonicalWidth`, `parameterized_gothic.cpp:56`) **[V]** ; la grille de Clipper2 est au pas 1/128
  et **n'est pas covariante avec l'échelle** (`architecture_gothic_region.h:50-56`) **[V]** ; les seuils
  `GothicFeatureThresholds` sont absolus (`architecture_gothic.h:68-87`) **[V]**. Une rose en mètres
  (Ø 9,60) posée telle quelle sur cette grille aurait ses détails au pas de 8 mm : la rose doit
  calculer dans un repère canonique (diamètre fixé), être mise à l'échelle ensuite, et avoir ses
  propres seuils.
- **Tessellation à pas angulaire fixe.** `circlePathD` (`architecture_gothic.cpp:45-57`) découpe tout
  cercle en `ceil(2π / maxAngleRad)` points, soit 360 au pas par défaut de 1° (`architecture_gothic.h:91`)
  **[V]**, **quel que soit son rayon**. Voir §3, charge.
- **`buildFoilRing` borne n à [3, 24]** (`architecture_gothic_2d.h:301`) **[V]** ; CBB cite une roue
  double de 36 colonnettes (p. 366) : un compartiment de rose ne doit pas passer par `FoilsParams`.
- **Formes du catalogue** : `IParameterized` (`cgmesh/parameterized.h:87-107`) et `ParameterizedMesh`,
  qui possède un `Mesh*` brut (`parameterized_shapes.h:20-22`, dette §2.3) **[V]**. `Parameter` est
  **plat** : INT, FLOAT, BOOL, ENUM, STRING (`parameterized.h`) **[V]**. Une rose hiérarchique (zones
  imbriquées) ne tient pas dans une liste plate : il faut une description JSON en plus, comme la
  fenêtre (`LoadFromJson`, `parameterized_gothic.h:122`).
- **Tests de catalogue figés** : 30 formes et 29 liaisons attendues en dur
  (`test/tu_cggraph_nodes_shapes.cpp:161-178`, `test/tu_cggraph_shape_catalog_id.cpp:82`, plus la
  liste `kTypesAfterQ3` du même fichier) **[V]** ; une forme sans annotation `ShapeNotes`
  (`src/cggraph/nodes/shapes/parametric_shape.cpp:169`) fait échouer « forme sans noeud » **[V]**.
- **Garde d'export du maker** : `gothicExportGuard` ne juge que `ParameterizedGothicWindow`
  (`dynamic_cast`, `maker/wasm_api.cpp:561-562`) **[V]** ; une rose serait exportée **sans garde**.
- **FMA sous `ci-linux`** : toute comparaison au bit près entre une valeur de la bibliothèque et une
  expression recalculée dans le test y est exposée (mémoire projet) ; les tests d'invariance par
  rotation doivent être à tolérance.
- **CMake** : `src/cgarchi/CMakeLists.txt:11-12` collecte les sources par `file(GLOB … CONFIGURE_DEPENDS)`
  **[V]**, contraire à `cmake-patterns` et déjà en dette (§2.15). Un nouveau fichier est pris sans
  toucher CMake ; la liste explicite reste une dette, pas un préalable.

### 2.4 Consommateurs (sans analyse détaillée)

- **maker (WASM)** : lit `cggraph_nodes::CatalogShapes()` (`maker/wasm_api.cpp:195`) **[V]** ; une
  entrée de `GothicParametricShapes()` y apparaît donc. Que l'interface affiche ses paramètres sans
  code JS dédié est **[H]** (le patron `IParameterized` est générique, `gothic_ui.md` §2.2) ; à
  confirmer en lançant le maker.
- **cggraph** : une liaison par annotation `ShapeNotes` suffit pour une forme simple ; la fenêtre a un
  nœud écrit à la main (`src/cggraph/nodes/archi/gothic_window.*`).
- **sinaia** : ne lie pas `cgarchi` (`sinaia/CMakeLists.txt:67` : `cgimg cgmath cgmesh cgnet cgre`)
  **[V]** ; l'y exposer demande un lien et un menu.
- **opus / opus.cli** : `opus.cli/main.cpp:46-49` inclut des en-têtes classiques de `cgarchi` **[V]** ;
  `opus/02-plan-implementation.md:193` prévoit un booléen `rose_window` sur une église gothique **[V]**
  (document, pas de code).
- **cgarchi-cli** : sous-commande `data` seulement (`cgarchi-cli/main.cpp:373`) **[V]**.

### 2.5 Non examiné

- Le corps de `parameterized_gothic.cpp` (1 473 lignes) hors `kCanonicalWidth` ;
  `parameterized_gothic_json.cpp` ; les schémas `gothic-window-v2.schema` et `monument-v25.schema`.
- `contour_validation` (coût et budget de `ValidateContours`), `extrude_profiled` (côté de
  l'ébrasement), `profile2d.h`.
- Le code JS du maker (`maker/web/js/*`) : l'affichage générique des paramètres n'est pas vérifié.
- `classical_grammar*` : non lu ; la piste C (§3) n'est pas évaluée contre lui.
- Les documents `gothic_ui.md`, `gothic_thesis_implementation_plan.md`, `gothic_microarchitecture_plan.md`
  et `cgarchi_refacto.md` ont été parcourus par leurs titres et passages pertinents, pas lus en entier.
- Aucun test exécuté : aucune mesure de temps ni de compte dans ce document, hors le recalcul §1.1.
- Les PDF (seuls les `.md` et les figures ont été lus) ; les tableaux 2 à 6 de SH (contingence,
  inutiles au générateur).
- Rien n'a été compilé.

---

## 3. Pistes d'intégration

**Charge de référence** pour toutes les pistes : l'opération la plus fréquente est le
**`Regenerate` interactif** (un curseur bouge dans le maker) : construction des vides, booléen
Clipper2, validation des contours, tessellation, extrusion. Ordre de grandeur **[E]** (comptes lus sur
VLD fig. 4 et 7) : Paris ouest ≈ 60 à 100 anneaux de vide ; Paris transept ≈ 150 à 200. À 360 points
par cercle quel que soit le rayon (§2.3), un trilobe compte ≈ 3 × 360 points : **≈ 50 000 à 100 000
sommets** pour une grande rose, contre quelques milliers pour la fenêtre par défaut **[E]** (8 739
sommets OBJ extrudés, `debt_cgarchi.md` §3). Conséquence commune à toutes les pistes :
**tessellation à flèche bornée relative au diamètre de la rose** (le nombre de points croît avec le
rayon), sans quoi le coût est dominé par les plus petits motifs.

### Piste A — Étendre la Gothic Window d'un mode « rose »

- **Principe** : ajouter à `GothicWindowSettings` / `WindowGeometry` un cadre circulaire et une
  couronne de lancettes radiales ; même forme du catalogue, JSON v2 étendu.
- **Ancrages** : `parameterized_gothic.h:44-82`, `architecture_gothic_2d_io.h:65-99`,
  `buildBayStonePolygon` (`architecture_gothic.h:261`), `gothic-window-v2.schema`.
- **Implications** : toute la chaîne suppose une baie à arc brisé (corps, lancettes alignées, garde
  d'impression) ; le mode rose y introduirait des branches partout.
- **Trade-offs** : coût initial le plus faible (catalogue, gardes, JSON déjà là) ; **risque élevé** de
  régression sur une forme mûre (30 entrées de dette traitées, §3) ; `GothicWindowSettings` déjà à
  25 champs ; aller-retour JSON v2 déjà fragile. Couplage contraire à la priorité de modularité.
- **Verdict** : **écartée**, sauf la réutilisation de la garde d'export.

### Piste B — Module dédié `gothic_rose_window` (recommandée)

- **Principe** : un modèle de rose hiérarchique, indépendant de la fenêtre :
  `cadre (cercle | carré | arc brisé)` → `zones concentriques` (œil, couronnes de n compartiments,
  arcatures) → `compartiment` (lancette radiale à tête simple ou festonnée, multilobe, cercle à
  multilobe, unité récursive de fenêtre) → `écoinçons`. Construction **par champs** (modèle de
  Havemann déjà adopté, `gothic_tracery_plan.md` partie 1 §5-6) : chaque champ est rétréci de la
  largeur de membre de son niveau ; la pierre est `cadre − ∪ champs` par `buildGothicStoneRegion`.
  Un secteur de base est construit dans un repère local (base horizontale), puis répliqué par le
  groupe D_n. Les paramètres UI plats couvrent les cas courants ; un JSON `gothic-rose/v1` décrit
  les roses hiérarchiques et porte des **préréglages embarqués** (Paris ouest, Saint-Germain…), à la
  manière des monuments classiques (`embed_file.cmake`).
- **Ancrages** : `architecture_gothic_region.h` (booléen, garde), `architecture_gothic_2d.h` (arcs,
  lobes, mouchettes), helpers anonymes de `architecture_gothic.cpp` à extraire dans un en-tête interne
  (patron `*_detail.h` déjà employé par la famille classique), `json_reader.h`, `GothicBuildReport`,
  `gothic_parametric_catalog.cpp`.
- **Schéma de structure** :

```mermaid
flowchart TD
    subgraph cgarchi
        D[gothic_rose_window.h<br/>RoseDescription, RoseZone, RoseCompartment, RoseFrame]
        V[validation M2<br/>GothicBuildReport]
        G[gothic_rose_window.cpp<br/>secteur local -> D_n -> anneaux]
        H[architecture_gothic_detail.h<br/>helpers extraits : multilobe, motif de rosace,<br/>champs, circlePathD ; unite recursive en R4]
        R[architecture_gothic_region<br/>buildGothicStoneRegion]
        J[gothic_rose_json.cpp<br/>gothic-rose/v1, prereglages embarques]
        P[parameterized_gothic_rose.h/.cpp<br/>ParameterizedGothicRose]
        M[gothic_rose_roughness.h/.cpp<br/>Ps, Pr, comptage de boites]
        C[gothic_parametric_catalog<br/>shape.gothic.rose_window]
    end
    D --> V --> G
    H --> G
    G --> R
    J --> D
    P --> D
    P --> G
    C --> P
    G -. anneaux pierre / verre / lignes .-> M
    R --> X[cgmesh : extrudeToMesh,<br/>extrudeProfiledContours, fuseBarsOnPlate]
```

- **Implications** : extraction préalable des helpers (refactor sans effet, dans un fichier de 1 557
  lignes très testé) ; tests de catalogue mis à jour (30 → 31) ; garde d'export du maker à étendre ;
  registre de conventions (lobes segmentaires, têtes de compartiment, largeurs de membres).
- **Trade-offs** : coût moyen ; **réutilisation forte** (région, arcs, lobes, fusion) ; risque localisé
  (la fenêtre n'est touchée que par l'extraction) ; extensible vers D et C sans refonte. Contre : le
  groupe de symétrie de `microarch` n'est pas réutilisable sans le sortir de son espace (dette §2.4,
  « géométrie générique logée dans `cgarchi` ») ; une petite duplication (rotation de points) est plus
  saine qu'un couplage à `microarch`.

### Piste C — Générateur par grammaire / récursion

- **Principe** : encoder l'arbre de décisions de CBB (M1) comme une grammaire de formes : règles de
  subdivision d'un secteur, de remplissage d'un champ par un motif, récursion des compartiments.
- **Ancrages** : `classical_grammar*` (non lu, §2.5), `collectUnitVoids` (récursion existante).
- **Implications** : un interprète, un format de règles, et surtout des **règles** : les sources ne
  donnent que l'arbre de choix (M1), pas les règles géométriques (procédures `quatr0..2`, `mould0..2`
  non publiées). La grammaire serait inventée, pas extraite.
- **Trade-offs** : expressivité maximale (flamboyant, roses doubles) ; coût et risque les plus élevés ;
  validation impossible contre les sources. **Écartée pour l'instant**, remontée en §8 : la piste B
  garde une structure récursive (compartiment = unité de fenêtre) qui couvre l'essentiel sans
  interprète.

### Piste D — Reconstruction de roses réelles par script de construction

- **Principe** : décrire une rose réelle par son tracé au compas (points, cercles, intersections,
  tangences), exécuté par un petit interprète ; données relevées sur les planches de VLD.
- **Ancrages** : `Circle::intersection`, `Arc`, `PlanArc` / `Intersect` exacts ; la description serait
  un mode de la piste B (compartiment « explicite »).
- **Implications** : numérisation de planches d'environ 600 px (fig. 12 n'est qu'un douzième : la
  symétrie reste nécessaire) ; centres « cherchés » de M10 à résoudre par contraintes de tangence.
- **Trade-offs** : fidélité la plus haute pour une rose donnée ; coût de relevé élevé par rose ; peu de
  réutilisation entre roses. **Retenue comme extension tardive de B** (lot R8), pas comme socle.

### Piste E — Instrument de rugosité seul (transversal)

- **Principe** : implémenter M14-M16 comme une fonction pure (anneaux ou `Polygon2` → s5..s8, Ps, Pr),
  indépendante du générateur.
- **Trade-offs** : coût faible ; donne aux autres pistes un **critère d'acceptation falsifiable** (bande
  de SH) ; ne produit aucune rose. **Retenue comme compagnon de B**, pas comme piste autonome.

### Recommandation

**Piste B, accompagnée de E**, puis D en extension. B est la seule à réutiliser la région de pierre,
les arcs et les lobes **sans** modifier la fenêtre (contre A), sans inventer de règles absentes des
sources (contre C), et en restant générique (contre D). E rend chaque lot vérifiable contre des
données publiées.

---

## 4. Décisions de l'utilisateur (2026-12-11)

L'utilisateur a validé toutes les recommandations par défaut. Ce tableau remplace celui des questions
ouvertes de la version provisoire.

| # | Décision | Options proposées | Choix retenu |
|---|---|---|---|
| Q1 | Piste | A, B, C, D, E | **B** (module dédié `gothic_rose_window`) **+ E** (instrument de rugosité) ; **D** en extension (R8) |
| Q2 | Roses de référence | Paris ouest, Paris transept sud, Mantes, Saint-Germain, Sainte-Chapelle, Châlons, Royat | MVP : **roue à une couronne de 12 compartiments** ; puis **Paris ouest** (R4), puis **Saint-Germain-en-Laye** (R5) ; Sainte-Chapelle en R8 seulement |
| Q3 | 2D ou 3D | 2D, 3D plate, 3D profilée | **2D + extrusion plate** ; profils hiérarchiques en **R7** |
| Q4 | Fidélité | rose réelle mesurée, générateur typologique | **Générateur typologique** ; préréglages étiquetés « **restitution approchée** » |
| Q5 | Exposition | catalogue, cggraph, sinaia, cgarchi-cli, autre service | **Catalogue** (donc maker) + **cgarchi-cli** (SVG des trois dessins) ; **pas sinaia** |
| Q6 | Lien avec la Gothic Window | rose autonome, couronnement de baie | **Rose autonome** ; Gothic Window **inchangée** (seule l'extraction de R0 la touche, sans effet) |
| Q7 | Unités | unités monde, mètres | **Diamètre en unités monde**, calcul canonique (Ø 200) ; **préréglages en mètres** |
| Q8 | Appareillage (M5) | ignoré, joints SVG, pièces 3D | **Ignoré** au MVP |
| Q9 | Rugosité | interne, rapport JSON, Python | **Interne aux tests + cgarchi-cli**, sans Python |
| Q10 | Registre des conventions | — | `src/cgarchi/docs/gothic_rose_windows_implementation.md` (registre) + une entrée par convention dans `debt_cgarchi.md` |
| Q11 | Têtes de compartiment | heuristique `cuspedArchOutline`, tracé au compas | **Tracé au compas** ; l'heuristique n'est pas employée par la rose |

---

## 5. Plan incrémental arrêté (piste B + E)

Effort en jours estimé **[E]** par comparaison de volume avec la fenêtre (`architecture_gothic.cpp`
1 557 lignes, `parameterized_gothic.cpp` 1 473, `wc -l`), marge ±50 %. Chaque lot passe par le
sous-agent `developer`, puis `/code-review`.

### 5.1 Ce qui a changé depuis la version provisoire

| Changement | Lot | Raison |
|---|---|---|
| Le document d'exécution et le registre sont créés **au premier pas de R0**, pas avant | R0 | Q10 ; le registre doit exister avant la première convention (R1) |
| `cuspedArchOutline` **n'est plus extrait** ; le cas négatif de R0 porte sur `rosetteRingWidth` | R0 | Q11 : la rose n'emploie pas l'heuristique ; l'extraire élargirait le refactor sans consommateur |
| La tête **festonnée** sort de R1 et devient un **lot dédié R1b**, au compas | R1, R1b | Q11 ; voir 5.2 |
| La covariance d'échelle (unités monde) devient un critère de R2 ; les préréglages sont en mètres dès R4 | R2, R4 | Q7 |
| Le **SVG des trois dessins** et la sous-commande **cgarchi-cli** passent de R9 à **R3** | R3 | Q5, Q9 : ce sont les entrées mêmes de l'instrument de rugosité |
| Saint-Germain (cadre carré) est l'acceptation de R5 ; le cadre en arc brisé devient un lot optionnel R5b | R5, R5b | Q2 : l'arc brisé n'est pas une rose de référence retenue |
| R9 ne garde que la garde d'export du maker | R9 | le SVG est parti en R3 |

### 5.2 Têtes au compas : pourquoi un lot dédié (R1b)

Une tête plein cintre ou brisée est déjà exacte au compas (`buildArch`, arcs de cercle) : R1 la
construit. Une tête **trilobée** au compas est une construction **nouvelle**. `buildTrefoilArch`
(`architecture_gothic_2d.h:363-392`) pose des lobes **hors** de la silhouette (`:345-348`) et suppose
une base horizontale (`:354`) : ce n'est pas le redent intérieur d'une tête de compartiment. Il faut
donc définir l'inscription des lobes dans la tête (centres, rayon, pointes de redent), avec au moins
une convention au registre. Garder cette construction dans R1 mêlerait deux sources d'échec : la
topologie de la couronne (n + 1 trous) et la géométrie des lobes. Le lot dédié isole la seconde et
garde R1 vérifiable seul. Le coût d'ordre est nul : R1b ne dépend que de R1.

### 5.3 MVP (R0 à R3, R1b compris)

| Lot | Contenu | Critère d'acceptation (falsifiable) | Effort [E] |
|---|---|---|---|
| **R0** | **Premier pas** : créer `src/cgarchi/docs/gothic_rose_windows_implementation.md` (journal, registre des conventions, reprise des 5 conventions du §7) et les entrées correspondantes de `debt_cgarchi.md`. Puis extraire de l'espace anonyme de `architecture_gothic.cpp` vers un en-tête interne `architecture_gothic_detail.h` : `circlePathD`, `toPathD` / `fromPathD`, `cuspedOculusCcw`, `cuspedFlowerPointed`, `rosetteRingWidth`, `rosetteVoidContours`, `filletPaths`, `archOutlineCcw`. Aucun changement de comportement | Suite `tu_cgarchi_*gothic*` verte ; maillage de la fenêtre par défaut et de 3 réglages (Récursion 2, Mouchettes, rosace ronde) **identique à l'octet** avant / après (OBJ comparé). **Cas négatif** : passer le facteur de `rosetteRingWidth` de 0,10 à 0,11 doit faire échouer la comparaison ; sinon l'instrument est aveugle | 0,5 j |
| **R1** | Cœur 2D, repère canonique Ø 200 : `RoseDescription` (cadre circulaire, œil, **une** couronne de n compartiments radiaux, tête **plein cintre ou brisée**, phase « vide sur l'axe » ou « rayon sur l'axe »), tessellation à flèche bornée, réplication D_n, région par `buildGothicStoneRegion`, validations M2 dans `GothicBuildReport` | (a) Pour n ∈ {6, 8, 12, 16, 24}, 2 phases, 2 têtes : région valide (`ValidateContours` sans défaut), **1** contour extérieur et exactement **n + 1** trous. (b) Aire de la différence symétrique entre la région et sa rotation de 2π/n < 1e-6 × aire du disque. (c) Cas négatifs : n = 0, 1, 2, diamètre non fini → `InvalidParameter` ; largeur de membre nulle → `RegionRepaired` **enregistré**. (d) Nombre de sommets de la configuration n = 12 : **prédiction ≤ 20 000** (contre ≈ 40 000 au pas fixe de 1°). **Exclu nommément** : les lobes tangents par construction (`architecture_gothic.h:40-42`) | 2 j |
| **R1b** | Tête **trilobée au compas** inscrite dans la tête de compartiment (lobes intérieurs, pointes de redent) ; conventions au registre | (a) Chaque lobe est un arc de cercle exact : écart des sommets à leur cercle < 1e-9 × Ø. (b) Lobes tangents à l'arc de tête aux points prévus : écart < 1 pas de grille. (c) Critères R1 (a) et (b) inchangés avec cette tête. (d) Cas négatif : un compartiment trop étroit pour trois lobes donne `FeatureDropped` nommé, et la tête simple | 1 j |
| **R2** | `ParameterizedGothicRose` : paramètres plats (Diameter **en unités monde**, Count, Phase, Head, Eye ratio, Member width, Extrusion) ; mise à l'échelle s = Diameter / 200 avec seuils mis à l'échelle ; extrusion plate ; entrée `shape.gothic.rose_window` dans `GothicParametricShapes()` ; annotation `ShapeNotes` ; comptes de tests mis à jour | (a) `CatalogShapes ().size () == 31`, liaisons 30, identifiants uniques (tests **en échec avant** l'annotation). (b) Matrice par paires sur les 7 paramètres : maillage strict ou erreur nommée, **aucun** maillage non strict silencieux. (c) **Covariance** : régions à Diameter 200 et 9,6 égales après mise à l'échelle, sommet par sommet, à 1e-9 près relatif. (d) `Regenerate` natif à n = 12, mesuré par banc (`bench/`) : **prédiction < 50 ms** (réserve R1) | 1,5 j |
| **R3** | Instrument de rugosité (piste E) : rasterisation pleine et au trait sur 1024 × v, comptage aux pas 32 / 16 / 8 / 4 px, Ps et Pr. **SVG des trois dessins** (lignes, pierre, verre). Sous-commande **`cgarchi-cli rose`** : `svg` (trois calques) et `roughness` (Ps, Pr par dessin) | (a) Vecteur de SH : (984, 3 182, 9 259, 24 426) → Ps = 1,3324 ± 1e-4, Pr = 1,5442 ± 1e-4 (§1.1, écart à « 1,55 » consigné). (b) **Détecteur validé** : carré plein → Ps ∈ [1,9 ; 2,05] ; segment d'un pixel → Ps ∈ [0,95 ; 1,1]. (c) SVG : trois calques non vides ; aire pierre + aire verre = aire du disque à 1e-6 près relatif. (d) Rose R2 par défaut : Ps des parties pleines et vitrées **mesuré et publié** ; hors de m ± 2σ de SH (pleines [1,556 ; 1,980], vitrées [1,711 ; 2,019]), noté comme écart, pas corrigé par réglage (réserve R3) | 1,5 j |

**Taille du MVP** : 5 lots, **≈ 6,5 jours [E]** (±50 %), de l'ordre de 1 200 à 2 400 lignes de
production et autant de tests **[E]**. Sortie : une roue à une couronne de 12 compartiments, têtes
simples ou trilobées au compas, plate, dans le catalogue (maker), exportable en SVG et mesurée.

### 5.4 Cible (R4 à R9)

| Lot | Contenu | Critère d'acceptation (falsifiable) |
|---|---|---|
| R4 | Zones multiples (œil, couronne n, arcature, couronne 2n, arcature extérieure) ; compartiment = unité récursive de fenêtre (`collectUnitVoids` extrait) ; préréglage **Paris ouest** en mètres (Ø 9,60, 12 / 24), étiqueté « restitution approchée » | Nombre de trous = 1 + 12 + 24 + motifs comptés sur VLD fig. 4, exactement ; région valide ; Ps des parties pleines de ce préréglage publié (lève ou confirme R3) |
| R5 | Cadre **carré**, écoinçons ajourés / aveugles, motifs d'écoinçon (cercle, trèfle, quadrilobe, mouchette) ; préréglage **Saint-Germain-en-Laye** (carré de 10,20 m, 12 rayons) | Écoinçons aveugles : aire de verre hors du disque = 0 ; ajourés : 4 champs distincts non vides ; Saint-Germain : 12 rayons principaux, écoinçons tous ajourés |
| R5b (optionnel) | Cadre en arc brisé (M8) | Cadre = `buildArch` à 1e-9 près |
| R6 | JSON `gothic-rose/v1` (lecteur strict, schéma) ; préréglages embarqués (Paris ouest, Saint-Germain) ; multilobes de CBB | Le préréglage JSON donne la même région que le préréglage C++ de R4 / R5, à l'octet ; aller-retour export → import exact à 1e-4 ; champ inconnu, doublon, valeur hors schéma refusés avec chemin JSON |
| R7 | 3D : profils par niveau de membre (M9), profil intérieur ≠ extérieur, fusion des barres | Coque stricte pour chaque préréglage ; volume net / surface de Paris ouest **≤ 0,146 m³ / m²** (majorant, réserve R4) |
| R8 | Piste D : compartiment explicite par script de construction ; douzième de la Sainte-Chapelle (M10) | Centres *f*, *h*, *K* construits à < 1 % du rayon de ceux relevés sur fig. 12 ; centres « cherchés » consignés au registre |
| R9 | Garde d'export du maker généralisée à la rose (`gothicExportGuard`) | Une rose à région invalide est refusée à l'export OBJ / GLB / STL |

L'appareillage (M5) reste hors du plan (Q8). sinaia n'est pas une cible (Q5).

### 5.5 Journal de prédictions

Tenu à chaque lot terminé, ici puis dans le document d'exécution dès R0.

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| Étude | `architecture_rosace.obj` est présent à la racine (énoncé de la demande) | `ls` à la racine | absent | produit seulement quand `TU` tourne depuis la racine | 1. affirmation sur l'existant, non vérifiée |
| Étude | Pr(Troyes) = 1,55 (SH, p. 406) | recalcul manuel (§1.1) | 1,544 | 0,006 | à établir (arrondi de l'article ou variante) |
| R0 | maillages identiques à l'octet ; cas négatif détecté | comparaison OBJ | voir `gothic_rose_windows_implementation.md` §2 | voir §2 | voir §2 |
| R1 | n + 1 trous, région valide sur 20 cas | test | — | — | — |
| R1 | ≤ 20 000 sommets à n = 12 | compte des anneaux | — | — | — |
| R1b | lobes exacts < 1e-9 × Ø | test | — | — | — |
| R2 | `Regenerate` < 50 ms à n = 12 | banc natif | — | — | — |
| R2 | covariance à 1e-9 relatif | test | — | — | — |
| R3 | Ps des parties pleines de la rose R2 dans [1,556 ; 1,980] | instrument R3 | — | — | — |

---

## 6. Réserves

| # | Réserve | Sens du biais | Condition de levée |
|---|---|---|---|
| R1 | Coût de `Regenerate` d'une grande rose (≈ 50 000 à 100 000 sommets **[E]**) ; coût de `ValidateContours` non lu (§2.5) | prédiction < 50 ms = **minorant** si la validation est superlinéaire | Banc natif et WASM en R2 puis R4 |
| R2 | Pr(Troyes) recalculé 1,544 contre 1,55 publié | inconnu | Relire le PDF (p. 406) ; le test vise la valeur recalculée |
| R3 | Les bandes de SH viennent de **redessins** au trait de 0,00 mm, détail homogène ; le Ps d'une rose générée dépend du détail et de la résolution (SH p. 405, citant Ostwald) | indéterminé | Mesurer une rose réelle redessinée de la même façon (Paris ouest, R4) avant d'utiliser la bande comme critère bloquant |
| R4 | Ratios de VLD (0,146 et 0,38 m³ / m²) comptés en parallélépipèdes englobants (« suivant la méthode de tout temps », p. 49) | **majorant** du volume net | Volume net du maillage ≤ ratio publié : seul sens testable |
| R5 | Planches de VLD à ≈ 600 px : relevés de figure (M4, M6, M9, M10) imprécis | ≈ 1 % du diamètre **[E]** (un pixel sur ≈ 600) | Images en haute résolution si une rose doit être reconstruite (R8) |
| R6 | Affichage générique des paramètres d'une nouvelle forme dans le maker | — | Lancer le maker après R2 |

---

## 7. Conventions déjà identifiées comme nécessaires (registre créé au premier pas de R0, Q10)

1. Géométrie des lobes « régulier / semi-circulaire / segmentaire / outrepassé » (CBB p. 368) : angle
   d'ouverture de l'arc de lobe (proposé : 180° semi-circulaire, < 180° segmentaire, > 180°
   outrepassé, « régulier » = lobes tangents de Havemann).
2. Forme d'un compartiment radial : coin d'anneau délimité par deux rayons, tête en arc sur la corde
   entre rayons (VLD fig. 4 montre des têtes trilobées, non cotées).
3. Largeurs de membres par niveau en fraction du diamètre, calées sur Paris ouest (0,23 / 9,60 ≈ 0,024
   pour les arcatures ; 0,18 / 9,60 ≈ 0,019 pour les colonnettes).
4. Rayon de l'œil (non coté par VLD pour Paris ouest ; à relever sur fig. 4).
5. Tolérance de flèche de la tessellation, relative au diamètre.

---

## 8. Remontées vers un futur `/sota`

Méthodes trop floues dans les sources lues, à documenter par d'autres sources avant implémentation :

- **Roue double** (Chartres, Paris) : CBB la laisse explicitement « en attente de définition » (p. 370).
- **Procédures de CBB non publiées** : `quatr0..2` (Oulchy, Saint-Médor, Nanteuil), `mould0..2`,
  quadrilobes de types 1 et 2 des écoinçons.
- **Réseau cellulaire flamboyant** (M10) : centres « cherchés » ; règle générale au-delà de la
  Sainte-Chapelle.
- **Étrésillons obliques** (Libergier) et **œil pentagonal** (Amiens) (M11).
- **Grammaire de roses** (piste C) : aucune source lue ne donne de règles géométriques au-delà de
  l'arbre de choix de CBB.

---


## 9. Trace des pistes et justification finale

| Piste | Statut | Raison |
|---|---|---|
| A — mode rose de la Gothic Window | écartée | couplage et risque de régression sur une forme mûre |
| **B — module `gothic_rose_window`** | **retenue** (décision du 2026-12-11) | réutilisation maximale sans toucher la fenêtre ; extensible |
| C — grammaire / récursion | écartée pour l'instant, remontée §8 | règles absentes des sources |
| D — reconstruction par script de construction | retenue en extension (R8) | fidélité, mais coût de relevé par rose |
| E — instrument de rugosité | retenue avec B (R3) | critère d'acceptation falsifiable |

**Justification finale.** B + E est retenue :

- **contre A** : la décision Q6 (rose autonome, Gothic Window inchangée) exclut de greffer la rose sur
  la fenêtre. Le seul avantage de A, une garde d'export déjà écrite, est repris par R9 sans couplage ;
- **contre C** : les sources ne donnent pas de règles géométriques, seulement l'arbre de choix de
  CBB. Q4 (générateur typologique) se satisfait de ce modèle de paramètres : un interprète de
  grammaire n'apporterait rien de vérifiable ;
- **contre D comme socle** : Q4 refuse la fidélité métrique comme objectif. D reste utile pour un
  tracé détaillé (Sainte-Chapelle), d'où sa place en R8, en mode « compartiment explicite » de B ;
- **E** n'est pas une alternative mais un instrument : avec lui, R3 à R4 ont un critère tiré de
  données publiées (SH), et non du seul jugement visuel.

Handoff : toute implémentation passe par le sous-agent `developer`, puis `/code-review` obligatoire.
Le premier pas de R0 crée le document d'exécution et les entrées de dette ; ni l'un ni les autres
n'existent encore. Aucun bug n'est affirmé ici ; les défauts cités sont ceux déjà inscrits en dette.
