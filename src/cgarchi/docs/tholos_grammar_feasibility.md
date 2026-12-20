# Faisabilité : grammaire de la tholos (temple rond de Vitruve) dans `cgarchi`

Date : 2026-12-18, mise à jour le 2026-12-20 avec la rose gothique par grammaire. Recette : `feasibility-analysis` du plugin `devagents`, agent `architect`.
Statut : **piste B et plan du §5 validés par l'utilisateur le 2026-12-20**, défauts de QH-1 à QH-11 retenus (§6). Exécution : `tholos_grammar_implementation.md`.
Aucun fichier de code modifié, aucun build ni aucun test lancé.
Périmètre : `src/cgarchi`, plus ses points d'exposition (`cgarchi-cli`, `cggraph` et leurs tests).
État lu : HEAD `2be0eb1` (« rose gothique par grammaire »). Parent stable cité : `9df80ec` (« acanthus 2 »). Un amend peut remplacer le HEAD.
Depuis l'état lu en premier (`a3017dc`, remplacé par amend), le noyau des grammaires (`shape_grammar_core*`) n'a pas changé [M `git diff --stat a3017dc HEAD` : 0 ligne] ; seul `classical_lathe.h` a changé parmi les en-têtes cités (§1.4).

Méthodes retenues, en entrée, non réinstruites ici :
- `C:\home\doc\papers\Architecture\Antique\Tholos\README.md`, §9 « Fiche de construction » et §9.6 « Variantes à prévoir comme paramètres » ;
- §7 et §8 du même fichier pour les points ouverts.

Statuts des affirmations :
- **[V]** vérifié par lecture, avec la référence `chemin:ligne` ;
- **[M]** mesuré par une commande nommée (`grep`, `diff`, `python -I` sur les JSON) ;
- **[R]** calculé à partir de valeurs [V] ou [M] ;
- **[E]** estimé, avec la méthode employée ;
- **[H]** hypothèse, avec ce qui la lèverait (exécution).

Un inventaire par `grep` est un **minorant** : les indirections et les chaînes construites lui échappent.

---

## 0. Résumé

- **Le langage `.grammar` n'est pas rectangulaire dans ses opérateurs, mais son noyau l'est.**
  - Il n'a ni `split`, ni `repeat`, ni scope à la CGA. Il enchaîne des terminaux de bibliothèque, avec des boucles `for` et `each`, des gardes, des ancres et des objets.
  - Ce qui est rectangulaire :
    - le **repère**, une translation seule, sans rotation (`temple_grammar_language.md:375-376`, `shape_grammar_core_library.h:64-73`) ;
    - le **puits**, qui n'ajoute qu'une translation (`shape_grammar_core.h:107-114`) ;
    - les **expressions**, sans trigonométrie : seules `min`, `max`, `floor`, `round` et `sqrt` existent (`shape_grammar_core_expr.h:165-167`) ;
    - toutes les **primitives de la bibliothèque `temple`**.
  - Une disposition polaire s'écrit donc sans toucher au noyau. La grammaire calcule des coordonnées polaires `(r, θ, z)` comme de simples nombres. Les terminaux de la bibliothèque les convertissent, tournent la pièce et la construisent dans le repère du temple. Le temple fait déjà ainsi pour la frise (`shape_grammar_temple.h:42-44`).
- **La rose gothique applique déjà ce patron** (bibliothèque `rose`, §1.1 et §1.2).
  - Sa grammaire calcule l'angle (`phi0 + 360 * k / n deg`) ; un constructeur rend un objet une seule fois (`rose.compartiment -> s`), puis `rose.pose(s)` le tourne de `angle − 90°` en `double` dans une boucle (`grammar_rose_wheel.grammar:39-46`, `gothic_rose.h:332-339`).
  - Elle a été construite sans toucher au noyau, et son plan a renvoyé à la tholos la décision d'y ajouter une rotation et `sin`/`cos` (piste I3, `rose_grammar_plan.md:196-205`) : la rotation du repère n'aurait rien apporté à la rose, dont la sortie est 2D.
  - Conséquences : la piste B a un précédent livré et ses conventions d'angle (RC-1, RC-5) ; la piste A n'a plus que la tholos pour client (§3).
- **Brique manquante principale : la révolution d'une section fermée autour de l'axe du temple.**
  - Le tour existant (`LatheColumnProfile`) ferme le profil sur son propre axe par un éventail (`classical_lathe.h:21-22`). Il ne fait donc pas d'anneau.
  - L'entablement filé n'existe qu'en ligne droite (`classical_entablature.h:19-27`).
  - Une seule primitive, « révolution d'un polygone `(r, z)` », couvre les marches, le disque du tribunal, l'entablement en anneau, le mur, le tambour, la coupole, le toit conique, le socle, l'autel et le plafond.
- **Deux constats sur les données des ordres** (§1.3) :
  - **L'ionique de Vitruve n'est pas constructible aujourd'hui.** Le fût est en lacune (« fut_haut sans listel au bas », `test/tu_cgarchi_classical_column_sources.cpp:253-254`), et les volutes ne sont lues pour aucune source autre que Vignole (`classical_orders.h:52`).
  - **L'ionique de Vignole, étiré à 10 d, reproduit exactement les cotes globales de la fiche §9.2** [R] : base `d/2`, chapiteau `d/3`, haut du fût `⅚ d`.
  - **L'entablement ionique de Vitruve, multiplié par 13/17, donne exactement les membres de la fiche** [R] : architrave `½`, frise `3/8`, corniche `13/42`, total `199/168 d`.
- **Une incohérence de la fiche bloque une cote** : le nombre de marches du monoptère (§9.4). Aucune lecture ne satisfait à la fois le tiers, le nombre impair, le giron, `z sol = −3/2 d` et `Ø = 16⅔ d`. Remontée S-1 (§9).
- **Recommandation : piste B** (§4), sur le modèle de la bibliothèque `rose`.
  - Une bibliothèque `tholos` et une grammaire `tholos/v2`, sans modification du noyau.
  - De nouvelles briques C++ dans `cgarchi` : révolution, mur à baie, colonne posée en polaire.
  - La colonne est reprise par l'API existante `BuildClassicalColumnMesh`.
  - Coût : **6,5 à 10,5 jours** [E, ±50 %], en 8 jalons H0 à H7.
  - La tholos est le déclencheur prévu de deux décisions laissées ouvertes par la rose : la rotation dans le noyau (piste A) et la forme générique `ParameterizedGrammarShape` du catalogue (Dt-142, QH-11).

---

## 1. Cartographie de l'existant

### 1.1 Langage et noyau : ce qui empêche une disposition polaire

| Mécanisme | État | Référence | Conséquence pour la tholos |
|---|---|---|---|
| Repère | translation `(x, y, z)` dans les axes du monde, « la rotation n'est pas construite (F-6) » | [V] `temple_grammar_language.md:375-376` ; `shape_grammar_core_library.h:59-73` | aucune pièce ne peut être tournée par le noyau |
| Portée déclarée du langage | « ni rotation, ni groupe C_n/D_n, ni `repeat` par longueur » | [V] `temple_grammar_language.md:49-50` ; DT-7 et F-6 dans `temple_grammar_plan.md:111, 321` | les opérateurs polaires sont prévus par `shape_grammar_feasibility.md` (lot G2, l. 589) mais **non construits** |
| Puits | `float(double(v) + T)`, translation seule | [V] `shape_grammar_core.h:107-114` | une rotation doit être faite par le terminal, avant l'émission |
| Fonctions | `min max floor round sqrt` | [V] `shape_grammar_core_expr.h:165-167` | ni `sin` ni `cos` : la grammaire ne peut pas calculer `x = r cos θ`. Elle peut calculer `θ = 360 k / n` et `r` |
| Suites | éléments à translation **et charge opaque**, lue par un terminal de la même bibliothèque ; la composition ne reporte pas la charge | [V] `temple_grammar_language.md:433-437` ; `shape_grammar_core_library.h:66-67, 149-154` | une suite peut porter l'angle dans sa charge ; l'élément doit alors aussi être passé en argument `frame` (patron `temple.porchColumn(ce, p) @ p`, `grammar_doric_temple.grammar:357`) |
| Pièces dans le repère du temple | précédent : suites de translation nulle, pièces construites dans le repère du temple | [V] `shape_grammar_temple.h:42-44` | patron à reprendre : rotation et translation en `double` par le terminal, un seul arrondi `float` au puits |
| Disposition polaire par une bibliothèque | précédent livré : la rose. Constructeur à objet `rose.compartiment(tete) {…} -> s`, puis `for k in 0 .. n − 1 : rose.pose(s) { angle = phi0 + 360 * k / n deg }` ; le terminal tourne l'objet construit sur l'axe +Y de ψ = θ − 90°, réduit par `std::fmod` et converti par π / 180 en `double` ; tout autre repère que l'identité est refusé | [V] `grammar_rose_wheel.grammar:39-46` ; `shape_grammar_rose.cpp:77-81, 289, 515` ; `gothic_rose.h:332-339` ; convention RC-5, `gothic_rose_windows_implementation.md:2598` | même découpage que `tholos.colonne -> co` puis `tholos.pose(co) { rayon, angle }` (H2). Différence : la rose tourne des anneaux 2D (`RoseRing`), la tholos tourne des maillages 3D ; la fonction de rotation n'est pas réutilisable, la convention l'est |
| Contexte de dérivation [A-10] | une bibliothèque reçoit un `std::any` (pointeur de contexte) où ses terminaux écrivent des sorties hors puits | [V] `shape_grammar_rose.h` (`RoseDerivationContext`) ; `shape_grammar_rose.cpp:70-74` ; `rose_grammar_plan.md:70` | la tholos, 3D, n'en a pas besoin pour sa sortie ; il peut porter des mesures (comptes de construction de colonnes pour le critère H2 (5)) sans ancre |
| Objets [A-8] | type **local à la bibliothèque** ; un argument objet doit être d'un type rendu par la même bibliothèque | [V] `shape_grammar_core_library.h:184-185, 215-222` | un terminal `tholos.*` ne peut pas recevoir un profil `colonne.*` |
| Plusieurs bibliothèques | `uses` répétable | [V] `temple_grammar_language.md:112-113` ; registre `temple` + `colonne` dans la CLI, `cgarchi-cli/main.cpp:506-508` | `uses colonne` et `uses tholos` sont possibles, mais sans échange d'objets (ligne précédente) |
| Ancres | une seule liaison effective, pas de liaison dans une boucle ; `let` et `require` ne lisent pas d'ancre | [V] `temple_grammar_language.md:415-420, 205-206` | une cote mesurée par le C++ (demi-plinthe, chapiteau) passe en argument d'un symbole, jamais par un `let` |
| Arguments nommés | formes `expr`, `manquant`, `serie`, `polygone u [...] h [...]` ; unités `m 1 ratio deg` obligatoires ; unité `1` arrondie à l'entier | [V] `temple_grammar_language.md:144-151, 255-267` | une section `(r, z)` s'écrit en `polygone` ; un angle s'écrit en `deg` |
| Limites | 10⁵ itérations par boucle, 10⁶ terminaux, 2²⁴ faces, 10⁷ développements | [V] `shape_grammar_core.h:152-158` | largement suffisant (§2, charge) |

### 1.2 Bibliothèques de grammaire existantes

- **`temple`** (doric-temple/v2) : constructeurs à clés `monument/v25`, toutes requises (`shape_grammar_temple.h:13-29`).
  - Krépis rectangulaire : `temple.krepisCourse(demiLargeur, demiProfondeur, …)`, `grammar_doric_temple.grammar:314-319`.
  - Péristyle sur un rectangle : axes en `let`, l. 144-145 et 324-333.
  - Anneau d'entablement rectangulaire (`temple.ring`).
  - Rien n'est réutilisable tel quel pour un plan circulaire [V par lecture des en-têtes et de la grammaire ; corps des constructeurs non lus].
- **`colonne`** (colonne-cinq-ordres/v2) :
  - profil par blocs, puis clôture `colonne.tour`, `colonne.volutes` et `colonne.acanthe` (`shape_grammar_column.h:25-44`) ;
  - la colonne entière est accessible en C++ par `BuildClassicalColumnMesh` (`parameterized_classical.h:97`), qui dérive la grammaire embarquée ;
  - ses cotes s'obtiennent par `ComputeClassicalColumnLevels` (`parameterized_classical.h:143-174`), par exemple `capitalBottom` et `capitalTop`, d'où la hauteur du fleuron.
- **`rose`** (rose-roue/v2 et rose-zones/v2) : terminaux `rose.cadre`, `rose.oeil`, `rose.compartiment`, `rose.pose`, `rose.couple`, `rose.ecoincon`, `rose.pierre`, `rose.extrusion` (`shape_grammar_rose.h`, commentaire d'en-tête).
  - Sortie 2D (calques pierre et verre) dans le contexte, puis une seule pièce extrudée dans le puits.
  - Aucune pièce 3D de révolution : rien n'est réutilisable tel quel pour la géométrie de la tholos, mais le patron de la bibliothèque (déclaration hors du noyau, texte embarqué, refus préfixés du terminal, enveloppe de catalogue) se copie.

### 1.3 Données des ordres comparées à la fiche §9.2 et §9.6

- **Fichiers.** Les répertoires `Antique/Ordres/` (README, `vitruve_cinq_ordres.json`, `releve_vitruve.md`) existent [M `ls`].
  - `src/cgarchi/data/vitruve_cinq_ordres.json` est **identique** au JSON du relevé aux fins de ligne près [M, `diff` après suppression des CR : sortie vide]. Il est embarqué (`classical_orders.h:32-34`, `CMakeLists.txt:16-26`).
  - Le README et `releve_vitruve.md` ne sont lus par aucun code [M `grep`, minorant].

| Fait | Statut | Effet sur la tholos |
|---|---|---|
| Vitruve ionique : colonne refusée, « bloc fut : fut_haut sans listel au bas » | [V] `test/tu_cgarchi_classical_column_sources.cpp:253-254` | l'ordre retenu par la fiche (§9.1) n'est pas constructible |
| Hors Vignole, « ornements non lus » : les volutes ne sont jamais construites | [V] `classical_orders.h:52` ; test, commentaire l. 284-286 | même si le fût était levé, l'ionique de Vitruve n'aurait pas de volutes |
| Le JSON de Vitruve ionique est au cas « colonne de 15 à 20 pieds » : architrave `17/26 D`, diminution `11/13`, colonne `17/2 D` ; il donne aussi `entablement_12_15_pieds_D = 199/168` | [M] `python -I` sur `general` | la fiche est au cas 12-15 pieds (`d/2`) |
| Règle de Vitruve : tous les membres sont proportionnels à l'architrave A ; colonne de 12-15 pieds : A = ½ D, d'où 199/168 D | [V] `Ordres/releve_vitruve.md:88, 111` | **×13/17 sur les hauteurs** : `17/26·13/17 = ½`, `51/104·13/17 = 3/8`, `17/42·13/17 = 13/42`, total `199/168` [R], identique à la fiche §9.2 |
| Blocs `architrave`, `frise` et `corniche` de Vitruve ionique : dans `blocs_complets` | [M] JSON | `BuildEntablatureProfile` (`classical_profile.h:259-270`) devrait les construire [H, réserve R-T2] |
| Vignole ionique : colonne `18 M = 9 d`, base `1 M = d/2`, chapiteau `2/3 M = d/3`, `diam_sup/diam_inf = 30/36 = ⅚` | [M] JSON | avec un élancement de `55/49` (fût `49/3 → 55/3 M`) : **10 d, base `d/2`, chapiteau `d/3`, haut du fût `⅚ d`**, soit exactement la fiche §9.2 [R] ; `55/49 ≈ 1,122` est dans les bornes `[0,85 ; 1,2]` (`parameterized_classical.h:66`) |
| Plinthe de Vignole ionique et corinthienne : `18 + 7 = 25` parties, soit un côté de `25/18 d ≈ 1,389 d` | [M] JSON (base, `plinthe`, `s = 7`, `distance_axe = 18`) | la fiche donne `1⅜ d` ; rayon d'axe `5 − 25/36 = 4,3056 d` au lieu de `4,3125 d` [R] |
| Vitruve corinthien : `chapiteau` dans `blocs_incomplets` | [M] JSON | variante §9.6 impossible avec les données de Vitruve ; colonne refusée [H, déduit de la règle de `classical_orders.h:44-49`] |
| Vignole corinthien : colonne `20 M = 10 d`, chapiteau `7/3 M = 7/6 d` | [M] JSON | 10 d sans élancement ; chapiteau `7/6 d` au lieu de `d` (fiche §9.6), fût `8⅓ d` au lieu de `8½ d` [R] |

### 1.4 Géométrie disponible dans `cgarchi` et `cgmesh`

| Brique | Référence | Réemploi |
|---|---|---|
| Tour d'un profil sur son propre axe, éventail aux extrémités, segments multiples de 8 ; raffinement optionnel d'une plage d'anneaux (`LatheRefinement`), dessus fermé par anneaux décalés puis éventail | [V] `classical_lathe.h:17-23, 63-89` | fleuron et socle (solides sur l'axe) ; **pas** d'anneau : le raffinement ferme toujours le profil sur son axe |
| Section d'entablement (architrave, frise, corniche) en `ColumnProfile`, anneaux carrés | [V] `classical_profile.h:259-270` ; `classical_entablature.h:35-37` | section à faire tourner : rayon extérieur `R_axe + ring.radius(y)` |
| Entablement filé droit | [V] `classical_entablature.h:19-27, 49-50` | non : ligne droite seulement |
| Colonnade : copies translatées en x | [V] `parameterized_classical.h:253-261` ; Vignole seulement, l. 274-276 | non |
| Chapiteau ionique : coussinets sur ±X, faces à volutes en Y = ±F | [V] `classical_ionic_capital.h:54-55` | une colonne en anneau **doit être tournée** |
| Colonne : coques fermées concaténées sans union (tour, volutes, acanthe) | [V] `parameterized_classical.h:193-194, 205-210` | `ValidateMesh` par pièce n'est pas applicable aux colonnes (§8, R-T6) |
| Face arrière de l'entablement : `coupe_symetrique` recommandée, `dos_simplifie` sans appui | [M] JSON de Vignole, `conventions.plans.face_arriere_entablement` | monoptère : coupe symétrique ; périptère : à décider (QH-4) |
| Porte de la cella grecque : baie dans un mur plan | [V] `classical_greek_cella.h:77-79` | non : mur plan, pas de porte ionique IV.6 |
| Fleuron G de l'acanthe : fleur de l'abaque, une par face | [V] `classical_acanthus.h:28, 84-85` | non : ce n'est pas un amortissement de coupole |
| Sphère paramétrique fermée | [V] `cgmesh/surface_parametric.h:42` | non : il faut une calotte creuse |
| `Mesh::transform(float[9])` | [V] `cgmesh/mesh.h:1021` | possible, mais en `float` : on préfère la rotation en `double` dans le terminal |
| `ValidateMesh` | [V] `cgmesh/mesh_validation.h:162` | critère de fermeture des pièces de révolution |
| CSG ou booléens | aucun trouvé [M `grep`, **minorant**] | la baie dans le mur cylindrique demande un maillage dédié |

### 1.5 Exposition

- **CLI.** `CmdGrammar` enregistre `temple`, `colonne` et `rose`, puis compare l'identifiant aux quatre grammaires embarquées (`cgarchi-cli/main.cpp:548-559`). Il faut y ajouter la bibliothèque `tholos` et le texte embarqué. La CLI fournit un contexte par bibliothèque, au cas par cas (dette notée par la rose, `rose_grammar_plan.md:361`) : la tholos n'en demande pas si elle n'écrit que dans le puits.
- **Catalogue.** `ClassicalParametricShapes()` (`classical_parametric_catalog.cpp:24-32`) est réuni par `CatalogShapes()` (`cggraph/nodes/shapes/shape_catalog.cpp:14-15`) [V]. Le catalogue compte **31 formes** et 30 liaisons depuis la rose (`tu_cggraph_nodes_shapes.cpp:161-162`).
  - Précédent mesuré : l'entrée `shape.gothic.rose_window` a modifié **12 assertions dans 4 fichiers de test** [M `git show 2be0eb1`] :
    - `tu_cggraph_nodes.cpp` (3 : formes portables, catalogue Emscripten, compte de formes) ;
    - `tu_cggraph_nodes_shapes.cpp` (5 : `CatalogShapes`, `ShapeBindings`, liste complète, liste de la famille, nom) ;
    - `tu_cggraph_shape_catalog_id.cpp` (3 : `kTypesAfterQ3`, compte des identifiants, compte de la famille `gothic`) ;
    - `tu_cggraph_parameter_id.cpp` (1 : `kTypesAfterQ3`).
  - Elle a aussi demandé une note `ShapeNotes` dans `src/cggraph/nodes/shapes/parametric_shape.cpp`, comptée par `ShapeBindings ().size () == ShapeNoteCount ()` (`tu_cggraph_nodes_shapes.cpp:146`).
  - Ajouter `shape.classical.tholos` touchera **au moins les mêmes sites**, littéraux portés à `32u` ; la prédiction initiale de 5 sites était un minorant.
  - L'enveloppe de catalogue de la rose est **dédiée** (`ParameterizedGothicRose`, `parameterized_gothic_rose.h:44`) ; la forme générique `ParameterizedGrammarShape` est différée, avec pour déclencheur « une seconde grammaire au catalogue (tholos, temple générique) » (Dt-142, `gothic_rose_windows_implementation.md:2651`). La tholos atteint ce déclencheur : QH-11.
  - La rose est aussi exposée dans `maker` (`maker/wasm_api.cpp:72, 313`, page `gothic.js`) ; le plan de la tholos ne prévoit pas `maker` (QH-8).
- **Embarquement.** Patron à copier : celui des grammaires du temple, de la colonne et de la rose dans `src/cgarchi/CMakeLists.txt` (`embed_file.cmake`, une commande par texte). Les sources sont prises par `GLOB` : un nouveau `.cpp` n'exige aucune liste.

### 1.6 Correspondance élément par élément de la fiche §9

| Élément de la fiche | Existant réutilisable | Manque | Brique nécessaire |
|---|---|---|---|
| Marches circulaires (3 au monoptère, 2 au périptère), giron `10/9 d`, hauteur `d/2` | aucun (krépis rectangulaire) | anneau plein | **B1 révolution** d'un rectangle `(r, z)` |
| Disque du tribunal / stylobate continu (Ø `10 d` / `20 d`) | aucun | disque | B1, section qui touche l'axe (`r = 0`) |
| Colonnes en anneau (12 / 20, axe à `R − demi-plinthe`) | `BuildClassicalColumnMesh` (Vignole ionique ou corinthien) [V] ; cotes par `ComputeClassicalColumnLevels` [V] | rotation autour de Z ; placement polaire ; construction unique puis copies | **B2 colonne posée** : objet colonne construit une fois, copies tournées de `θ_k` puis translatées, en `double` |
| Entablement en anneau, `z = 10 d` à `11,185 d` | `BuildEntablatureProfile` (Vitruve ionique) [H R-T2] | révolution autour de l'axe du temple ; échelle 13/17 ; face intérieure | B1 sur la section `R_axe ± ring.radius(y)` (coupe symétrique) ou dos plan ; **B3 adaptateur de section** |
| Denticules et sima à têtes de lion | ornements de Vignole seulement, entablement droit | répétition angulaire de blocs en coin | hors MVP (cible H6+) |
| Mur de cella cylindrique (`r` de 5 à 6 d) | aucun | anneau | B1 |
| Porte ionique IV.6 (baie `7½ × 3 d`, rétrécie en haut, chambranle, hyperthyrum) | aucun | baie dans un cylindre, jambages parallèles puis inclinés | **B4 mur cylindrique à baie** (maillage dédié ; pas de CSG) |
| Tambour (`z` de 11,185 à 15,185 d) | aucun | anneau | B1 |
| Coupole hémisphérique (ext. `r = 6`, int. `r = 5` au périptère ; ext. `r = 5` au monoptère) | aucun | calotte creuse | B1 sur une section en quart de couronne échantillonnée en C++ (pas de `cos` dans la grammaire) |
| Toit conique du portique (pente `2/9`, de `r ≈ 10,1` à 6 d) | aucun (toit grec à deux pentes) | anneau conique | B1, trapèze |
| Plafond du portique (`z = 10,5 d`, [H] de la fiche) | aucun | anneau plat | B1 |
| Fleuron `d/3` et socle (« pyramide ») `d/3` | tour `LatheColumnProfile` [V] | profil du fleuron (forme non fixée, §9.7) | **B5 tour d'un profil libre** (`(r, z)` en `polygone`) |
| Autel sur 3 marches | aucun | dimensions libres [H] | B1 (marches) et B5 ou boîte |
| Piédestaux séparés (cubes `1⅜ d`, `2 d` de haut) | aucun en polaire | boîte tournée | **B6 boîte posée** en polaire (même placement que B2) |
| Variante corinthienne | Vignole corinthien [M] | chapiteau `7/6 d` au lieu de `d` | aucune (choix de données, QH-7) |
| Frise sculptée (`5/8 d`) | `BandOverride` ne change que la saillie [V `classical_profile.h:251-257`] | facteur de hauteur du bloc frise | B3 (facteur par bloc) |
| Diamètre de référence de la coupole, nombre de colonnes, montée centrale | — | — | `let` et gardes de la grammaire seulement |

### 1.7 Ce qui n'a pas été examiné

- Les corps des constructeurs de `shape_grammar_temple.cpp`, `classical_greek_roof*`, `classical_greek_ceiling*`, `classical_monument*` et `classical_colonnade*` (ornements droits), ainsi que la géométrie du fleuron G de l'acanthe.
- `temple_grammar_implementation.md` et `column_grammar_implementation.md` : seulement leurs titres et quelques passages. `temple_grammar_t3_context.md` et `cga_grammar_feasibility.md` : non lus en entier.
- `maker` (WASM), `sinaia`, `sulina`, `opus`, les descriptions MCP, les liaisons de nœuds de `cggraph` (`ShapeBindings`) au-delà des tests cités.
- `Ordres/README.md` : non lu. `releve_vitruve.md` : lu par `grep` seulement.
- Toute exécution : aucun profil, maillage, temps ni compte de faces n'a été produit. Les comptes cités viennent des documents ou du `grep`.
- Le comportement sous GCC (contraction FMA). Il est sans objet tant qu'aucune parité au bit n'est exigée (§4).
- De la rose : la géométrie (`gothic_rose.cpp`), la rugosité, les dessins SVG et la grammaire `rose-zones/v2` ne sont pas lus ; seuls l'en-tête de la bibliothèque, la grammaire `rose-roue/v2`, la pose et les documents de plan et d'implémentation l'ont été, par passages. La durée réelle des lots de la rose n'a pas été relevée : elle n'est pas utilisée pour recalibrer les estimations du §5.

---

## 2. Contraintes héritées et charge

**Inventaire**, par lecture des déclarations, y compris celles héritées du noyau :

| Réf. | Contrainte | Source | Traitement |
|---|---|---|---|
| K-H1 | Repère en translation seule | [V] spécification §8.1 | rotation par le terminal, pièce construite dans le repère du temple |
| K-H2 | Pas de trigonométrie | [V] `shape_grammar_core_expr.h:165-167` | la grammaire donne `(r, θ)` ; la conversion se fait dans la bibliothèque |
| K-H3 | Objets locaux à la bibliothèque | [V] `shape_grammar_core_library.h:184-185` | la colonne est construite par un constructeur `tholos.*` qui appelle l'API C++ de colonne |
| K-H4 | `let` et `require` ne lisent pas d'ancre | [V] spécification §4 | une contrainte qui dépend d'une mesure C++ (vide entre fûts > 0, plinthes disjointes) devient un **refus `primitive`** de la bibliothèque |
| K-H5 | Une ancre ne se lie pas dans une boucle | [V] spécification §8.3 | constructeur hors boucle (`-> co`), pose dans la boucle sans liaison |
| K-H6 | Unité `1` arrondie à l'entier | [V] spécification §5 | angles en `deg`, rayons en `m`, facteurs en `ratio`, jamais en `1` |
| K-H7 | La charge d'un élément de suite n'est pas reportée par `@` | [V] `shape_grammar_core_library.h:66-67` | inutile si l'on passe `(r, θ)` en arguments nommés (piste B) |
| K-H8 | Colonne hors Vignole : pas d'ornements ; Vitruve ionique en lacune | [V] §1.3 | QH-1 |
| K-H9 | `ClassicalColumnSettings::slenderness` est un `float` | [V] `parameterized_classical.h:45` | haut de colonne à 10 d à l'arrondi `float` près (R-T1) |
| K-H10 | Le tour ferme le profil sur l'axe | [V] `classical_lathe.h:21-22` | B1 est une primitive nouvelle, pas une option du tour |

**Charge.** L'opération la plus fréquente sur le chemin réel est l'**ajout d'un sommet au puits** (`Append` : une translation, un arrondi). Son coût total est O(V).

- Révolution : O(N·S) sommets, avec N les segments angulaires et S les sommets de la section.
- Colonnes : O(n·V_col) en copie et rotation, la colonne étant **construite une seule fois** (objet du constructeur).
- **Piège à éviter** : appeler `BuildClassicalColumnMesh` dans la boucle de pose. Cela ferait n dérivations de la grammaire de colonne et n tours, soit environ ×20 sur le temps de colonne. Le coût reste linéaire, mais inutile.

Ordre de grandeur [E] pour un périptère de 20 colonnes ioniques :
- colonnes : 20 × 17 304 faces, soit environ 0,35 M (compte d'une colonne ionique **lu** dans `column_grammar_implementation.md:501`, non remesuré) ;
- entablement en anneau : section de 60 à 100 sommets en coupe symétrique, N = 400, soit environ 0,1 à 0,15 M ;
- autres anneaux : moins de 0,1 M ;
- **total de 0,5 à 0,7 M faces**, loin de 2²⁴.

Le corinthien Heavy ×20 n'est pas chiffré : réserve R-T4.

---

## 3. Pistes d'intégration

### Piste A — Opérateurs polaires dans le noyau

**Principe.** Amender le langage (A-11 et suivants) :
- repère avec rotation autour de Z (`@ (x, y, z) rot θ`) ;
- fonctions `sin`, `cos` et `pi` ;
- répétition angulaire (C_n) ;
- éventuellement une sorte « révolution ».

**Ancrages.** Spécification §1, §3, §5, §8 ; `shape_grammar_core*` ; puits (`Append` avec rotation) ; tests du noyau et du temple.

**Implications.**
- La règle d'arrondi du puits change pour un repère tourné.
- Les parités au bit du temple doivent rester intactes (chemin identité inchangé), ce qui demande de nouveaux tests du noyau.
- La rose n'en profite pas : elle est construite sans ces opérateurs, et une rotation du repère n'agit que sur les pièces du puits maillage, pas sur ses calques 2D (`rose_grammar_plan.md:196-205`, piste I3, « renvoyée à la tholos »).

**Trade-offs.**
- Grammaire très expressive.
- Coût le plus élevé : de 3 à 5 j pour le noyau seul [E, par analogie avec la moitié du lot G2, 6-10 j].
- Risque sur l'existant : noyau partagé, désormais par quatre grammaires embarquées (temple, colonne, deux roses).
- `sin` dépend de la libm : il faut une tolérance dans les tests entre plateformes.
- La règle F-6 (« pas de construction sans client ») est satisfaite par la tholos seule : c'est son unique client.

### Piste B — Bibliothèque `tholos` et grammaire `tholos/v2`, coordonnées polaires évaluées par la grammaire (**recommandée**)

**Principe.**
- La grammaire porte la structure et les cotes de la fiche, en multiples de `d`, sous forme de `let`. Elle porte aussi :
  - les gardes `type` (monoptère ou périptère) et les variantes du §9.6 ;
  - les boucles `for k in 0 .. n − 1` avec `angle = phase + 360 * k / n deg`.
- La bibliothèque convertit `(r, θ, z)`, tourne et construit chaque pièce dans le repère du temple, avec un seul arrondi `float`, comme le fait `temple.frieze`.
- Les briques géométriques vivent dans de nouveaux fichiers `cgarchi/classical_*`. Le noyau ne change pas.

Esquisse (pseudocode de conception, les noms restent à arrêter en H0) :

```text
grammar tholos/v2
uses tholos
param type enum { monoptere, periptere } = monoptere
param ordre enum { ionique, corinthien } = ionique
param d real 0.1..3 m = 0.444 "diametre du bas du fut"
param colonnes int 6..32 = 12
param segments int 64..2048 = 384
let Hc = 10 * d
let rStyl = if type == "monoptere" then Hc / 2 else Hc        # [V] D = Hc ; [R] D = 20 d
axiom Tholos
Tholos --> Soubassement Colonnade Entablement Cella Couverture
Colonnade --> {
    tholos.colonne(ordre) { module = d / 2 m  elancement = 55 / 49 ratio } -> co
    Anneau(rStyl - co.demiPlinthe)
}
Anneau(r: num) --> for k in 0 .. colonnes - 1 : tholos.pose(co) {
    rayon = r m
    angle = 360 * k / colonnes deg
}
Soubassement --> tholos.revolution {
    section = polygone u [0, rStyl, rStyl, 0] h [-d / 2, -d / 2, 0, 0] m
    segments = segments 1
}
```

**Ancrages.**
- Nouveaux fichiers :
  - `shape_grammar_tholos.{h,cpp}` (déclaration, terminaux, adaptateurs) ;
  - `classical_revolve.{h,cpp}` (B1) ;
  - `classical_tholos.{h,cpp}` (B2 à B6, section de l'entablement) ;
  - `data/grammar_tholos.grammar`.
- Fichiers existants touchés : `CMakeLists.txt` (embarquement), `cgarchi-cli/main.cpp` (registre), `classical_parametric_catalog.cpp` (H7).
- APIs consommées : `BuildClassicalColumnMesh`, `ComputeClassicalColumnLevels`, `BuildEntablatureProfile`, `LatheColumnProfile`, `ValidateMesh`.

**Implications.**
- Aucun amendement du langage.
- La contrainte « vide entre fûts » devient un refus de la bibliothèque (K-H4).
- La phase et la rotation des colonnes sont des conventions (QH-3).

**Précédent.** La bibliothèque `rose` suit ce découpage (§1.1) : objet construit une fois, posé par un terminal qui reçoit un angle en `deg` et tourne en `double` ; noyau inchangé, contrôlé à chaque lot par `git diff --stat src/cgarchi/shape_grammar_core*` = 0 ligne (`rose_grammar_plan.md:261`).

**Trade-offs.**
- Coût moyen.
- Risque sur l'existant faible : seuls la CLI, le CMake et le catalogue sont touchés.
- Réemploi maximal du code de colonne et des données.
- La grammaire garde la logique de disposition (nombre, rayon, angle, cotes), comme pour les axes du péristyle du temple (U-13).
- Limite : la conversion polaire est invisible dans le texte, et chaque nouvelle pièce polaire demande un terminal.

### Piste C — B, plus `sin`, `cos` et `pi` dans le noyau

**Principe.** Comme B. La grammaire calcule en plus `x`, `y` et les contrôles d'entraxe ; la rotation reste dans les terminaux.

**Ancrages.** `kCoreFunctions` et la branche correspondante de `Evaluator::Eval` (`shape_grammar_core_expr.h:165-167`, `.cpp:440-442`), les mots réservés, la spécification §2 et §5.

**Trade-offs.**
- Gain modeste : les `require` ne lisent toujours pas d'ancre, donc les contrôles fondés sur les mesures restent en C++.
- Coût :
  - un amendement de la spécification ;
  - `sin` et `cos` deviennent réservés, ce qui casserait une grammaire externe qui les emploie comme noms (aucune dans les deux grammaires embarquées [M `grep`], minorant) ;
  - le déterminisme dépend de la libm.
- À garder en option, après B, si l'utilisateur veut voir la disposition dans le texte.

### Piste D — Générateur C++ paramétrique `ParameterizedTholos`, sans grammaire

**Principe.** Une forme du catalogue classique, assemblée en C++.

**Trade-offs.**
- La moins coûteuse : environ −1,5 j sur B [E].
- Mais **ne répond pas à la demande** (« par une grammaire »).
- Ses briques sont exactement la couche basse de B : D n'est donc pas une alternative, c'est le socle de B.
- **Écartée comme fin.** Conservée comme découpage interne de B : briques C++ testées seules (H1).

### Piste E — Composition `uses colonne` + `uses tholos`, réemploi direct des terminaux de colonne

**Principe.** La grammaire tholos appelle les règles de la colonne (profil, puis `colonne.tour @ (x, y, z)`) pour chaque colonne.

**Blocages** [V] :
- objets locaux à la bibliothèque (K-H3) ;
- `colonne.tour` est en translation seule : volutes toutes orientées sur X ;
- reconstruction du profil et du tour pour chaque colonne ;
- duplication des règles de la colonne dans le texte de la tholos, faute d'appel de sous-grammaire.

**Écartée.** Elle deviendrait viable avec deux ajouts au noyau : un appel de sous-grammaire et des types d'objets qualifiés.

### Piste F — Étendre la bibliothèque `temple` et le schéma `monument/v25`

**Principe.** Variantes « rondes » des constructeurs du temple.

**Blocages** [V] :
- les clés `monument/v25` sont toutes requises et propres au temple dorique rectangulaire (`shape_grammar_temple.h:26-29`) ;
- modifier le schéma toucherait la voie des monuments relevés, dont les GLB doivent rester inchangés à l'octet (décision D2, `shape_grammar_feasibility.md`).

**Écartée.**

### Tableau comparatif

| Piste | Répond à la demande | Noyau modifié | Coût [E] | Risque sur l'existant | Réemploi | Décision |
|---|---|---|---|---|---|---|
| A | oui | oui (repère, puits, fonctions) | 9 à 15 j | moyen (noyau partagé par quatre grammaires) | aucun pour la rose (I3) | écartée pour le MVP ; la tholos en est l'unique client |
| **B** | **oui** | **non** | **6,5 à 10,5 j** | **faible** | **colonne, entablement, tour, catalogue ; patron de la rose** | **recommandée** |
| C | oui | oui (fonctions seulement) | B + 1 à 1,5 j | faible à moyen | idem B | option après H7 |
| D | non | non | 5 à 9 j | faible | idem | socle interne de B |
| E | partiellement | non, mais bloquée | — | — | — | écartée (K-H3, rotation) |
| F | oui | non | élevé | élevé (D2) | — | écartée |

Méthode des estimations : analogie avec les lots C0 à C4 de la colonne (2,75 à 5 j pour une bibliothèque de 9 terminaux, `column_grammar_feasibility.md:369-377`), et avec G2 pour A. Marge ±50 %.

---

## 4. Piste recommandée : B

- **Elle répond à la demande sans toucher au noyau.** Le noyau est clos et vert (T0-T9, C0-C4). B ne remet en jeu aucune de ses parités au bit, alors que A touche le puits et l'évaluateur partagés.
- **Le point critique, la disposition polaire, se règle par un patron qui existe déjà** : pièces construites dans le repère du temple (`shape_grammar_temple.h:42-44`). La grammaire calcule ce qu'elle sait calculer (`r`, `θ` en degrés, `z`), comme elle calcule les axes du péristyle.
- **Ce patron est éprouvé en polaire** : la rose pose un objet construit une fois, à des angles calculés par sa grammaire, sans changer le noyau (§1.1). La tholos en reprend le découpage et les conventions d'angle (RC-1, RC-5).
- **Elle réutilise ce qui marche** :
  - la colonne entière par son API publique ;
  - la section d'entablement de Vitruve ;
  - le tour pour le fleuron.
- **Une seule primitive nouvelle (B1) couvre neuf éléments de la fiche sur seize.**
- **Pas d'exigence de parité au bit** : la tholos n'a pas de voie antérieure. Les critères portent sur des cotes avec tolérance, des comptes de pièces, des volumes et des symétries. Les règles R-FMA et QB-1 du temple ne s'appliquent pas.
- **Elle n'interdit pas A ni C plus tard.** La rose n'a pas amené la rotation dans le noyau et a renvoyé cette décision à la tholos (I3). Si elle est prise après H7, les terminaux `tholos.pose` pourront s'y appuyer sans changer le texte de la grammaire.

Pistes écartées et raisons : voir le §3 (A : coût et risque sur le noyau pour un client unique ; C : gain faible ; D : hors demande ; E : bloquée par K-H3 et la rotation ; F : schéma partagé et D2).

---

## 5. Plan incrémental (piste B) — **validé par l'utilisateur le 2026-12-20**

Règles communes :
- chaque jalon passe par `developer`, puis par `/code-review` ;
- contrôle de non-régression à chaque jalon, repris de la rose : suites du temple, de la colonne et de la rose vertes **sans modification** ; `git diff --stat src/cgarchi/shape_grammar_core*` : 0 ligne ;
- aucun commit : l'utilisateur stage lui-même ;
- documents tenus à jour : `src/cgarchi/docs/tholos_grammar_implementation.md` (décisions, registre TH-n des conventions de grammaire, journal), `classical_orders_implementation.md` §10.25 (conventions géométriques), `debt_cgarchi.md` §13.

| Jalon | Contenu | Critère de sortie (falsifiable) | Durée [E] |
|---|---|---|---|
| **H0** Décisions et levée des réserves | Réponses QH-1 à QH-10. Ouverture des trois documents. Trois mesures par exécution (test désactivé ou outil) : R-T1, R-T2, R-T3 si possible sans bibliothèque | (1) `ComputeClassicalColumnLevels` (Vignole ionique, élancement `55/49`) : `top = 10 d` à 1e-6 d près, `capitalTop − capitalBottom = d/3` à 1e-6 près. (2) `BuildEntablatureProfile` (Vitruve ionique) se construit, et sa hauteur ×13/17 vaut `199/168 d` à 1e-9 près. **Si (2) échoue**, QH-1 est rouvert avant H3. (3) Réponses consignées | 0,5 j |
| **H1** Primitive de révolution (B1) | `classical_revolve.{h,cpp}` : polygone `(r, z)` fermé, `r ≥ 0`, sommets à `r = 0` sur l'axe ; tour complet ou secteur `[θ0, θ1]` à faces radiales ; N arrondi à un multiple de `lcm(8, n)` (convention TH) ; refus d'une section qui croise l'axe, dégénérée ou auto-intersectée | (1) `ValidateMesh` sans défaut sur un rectangle, un disque, un quart de couronne et la section d'entablement H0. (2) Volume = `(N sin(2π/N) / 2π) × V_Pappus` à 1e-5 relatif près (identité exacte pour une section polygonale ; écart dû à l'arrondi `float`). (3) Invariance : la rotation de 2π/N envoie l'ensemble des sommets sur lui-même à 1e-6 × R près. (4) Cas négatifs : `r < 0`, section non simple, `N < 8` refusés avec motif ; **détecteur vu rouge** sur une section qui croise l'axe | 0,75 à 1,25 j |
| **H2** Bibliothèque `tholos`, soubassement et colonnes du monoptère | `shape_grammar_tholos.{h,cpp}` : `tholos.revolution { section, segments }` ; constructeur `tholos.colonne(ordre) { module, elancement } -> co` (une seule construction ; ancres `hauteur`, `demiPlinthe`, `hauteurChapiteau`, `rayonHaut`) ; `tholos.pose(co) { rayon, angle }` (rotation `θ − 90°`, QH-3, comme `rose.pose`) ; refus si les plinthes se recouvrent. `grammar_tholos.grammar` : marches (QH-2), stylobate, colonnes. Embarquement CMake | (1) Nombre de pièces **prédit avant exécution** : `marches + 1 + n` (16 pour le défaut). (2) Colonne k : chaque sommet vaut `R(θ_k) v₀ + t_k` à 1e-5 × d près, `v₀` étant la colonne seule de `BuildClassicalColumnMesh`. (3) Pieds des colonnes à `z = 0` à 1e-6 près, plinthes tangentes au bord du stylobate à 1e-6 près. (4) `n = 40` à `d = 1` sur le stylobate du monoptère : refus `primitive` qui nomme les plinthes. (5) `BuildClassicalColumnMesh` appelé **une seule fois** par dérivation (compteur de test). **Exclusion nommée** : `ValidateMesh` ne s'applique pas aux colonnes (coques concaténées, R-T6) | 1 à 1,5 j |
| **H3** Entablement en anneau | B3 : section de `BuildEntablatureProfile`, ×13/17 en hauteur et en saillie (TH), référence au rayon du haut du fût réel ; `tholos.entablement(co) { rayon, segments, face }` ; coupe symétrique (monoptère) | (1) Pied à `z = 10 d`, sommet à `z = 11,185 d` (`10 + 199/168`) à 1e-5 près. (2) Rayon intérieur minimal > 0 et supérieur au rayon du haut du fût de chaque colonne (pas de pénétration dans le chapiteau, à vérifier par la cote). (3) Volume H1 (2). (4) Coupe à `θ_k` égale à la section ×13/17 à 1e-6 près sur tous ses sommets | 0,75 à 1,25 j |
| **H4** Couverture du monoptère (MVP complet) | Coupole (B1, quart de couronne, intrados QH-5) ; socle et fleuron (B5, profil [H]) ; autel sur 3 marches [H] | (1) Sommet de la coupole à `z = 16,185 d` (fiche §9.4) à 1e-4 près (flèche de l'échantillonnage). (2) Fleuron et socle de `d/3` chacun, lus sur l'ancre `hauteurChapiteau`. (3) Invariance C_n de tout le monoptère : la rotation de 360°/n envoie l'ensemble des sommets sur lui-même à 1e-5 × d près. (4) Nombre de pièces prédit. **MVP = H0 à H4** | 0,5 à 0,75 j |
| **H5** Périptère | Garde `type == "periptere"` : stylobate continu Ø `20 d` et 2 marches ; mur cylindrique à baie (B4 : jambages **parallèles et verticaux** au MVP, QH-6) ; plafond à `10,5 d` ; tambour ; coupole extérieure et intérieure ; toit conique de pente `2/9` ; face arrière de l'entablement selon QH-4 | (1) Déambulatoire `2,625 d` (de la plinthe au mur) à 1e-5 près. (2) Hauteur libre / diamètre intérieur = `2,02` à 0,01 près (contrôle [R] de la fiche §9.5). (3) Baie : largeur `3 d` mesurée au nu extérieur **et** au nu intérieur (jambages parallèles), hauteur `7½ d`. (4) `ValidateMesh` sans défaut sur mur, tambour, coupoles et toit. (5) Invariance C_n de tout **sauf** le mur à baie (exclusion nommée) | 1,5 à 2,5 j |
| **H6** Variantes du §9.6 | Corinthien (Vignole, QH-7) ; piédestaux séparés (B6, orientation et rayon selon S-6) ; montée centrale du monoptère ; diamètre de référence de la coupole (`let`) ; n ∈ {8, 10, 12, 20, 24} ; frise sculptée (facteur du bloc frise) | Matrice de dérivations : chaque variante se dérive, et sa cote de contrôle **prédite** est vérifiée : coupole à `8,33 d` / `12,22 d` avec les marches ; entablement `+d/4` avec la frise sculptée ; corinthien de 10 d ; etc. Compte de faces mesuré pour corinthien Light et Heavy ×20 (R-T4) | 1 à 1,5 j |
| **H7** Exposition | CLI : `grammar tholos/v2` ; catalogue : `shape.classical.tholos`, par une enveloppe dédiée sur le modèle de `ParameterizedGothicRose`, ou par `ParameterizedGrammarShape` (QH-11) ; note `ShapeNotes` ; README de `cgarchi` | (1) `cgarchi-cli grammar tholos/v2 --glb` rend `ok` pour les deux types. (2) Tests de `cggraph` mis à jour : la liste des sites qui rougissent est **prédite** sur le précédent de la rose (§1.5 : 12 assertions dans 4 fichiers, littéraux à `32u`) ; tout autre rouge est un écart du journal. (3) `TU` complet vert | 0,5 à 1 j (enveloppe dédiée) ; + 1,5 à 3 j avec `ParameterizedGrammarShape` (Dt-142) |

Total : **6,5 à 10,5 j** [E, ±50 %], sans `ParameterizedGrammarShape`. Chemin critique : H0 (R-T2, QH-1, QH-2), puis H1.

**Journal de prédictions initial** (colonne Cause : liste fermée de 1 à 7 de l'agent `architect`)

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| H0 | Vignole ionique, élancement `55/49` : haut à `10 d` ± 1e-6 [R depuis le JSON, H sur le code] | `ComputeClassicalColumnLevels` | | | |
| H0 | `BuildEntablatureProfile` (Vitruve ionique) se construit [H] | test d'exécution | | | |
| H1 | Volume = `k_N × V_Pappus` à 1e-5 relatif près | test, vu rouge sur N + 1 | | | |
| H2 | 16 pièces au monoptère par défaut (3 marches, stylobate, 12 colonnes) | `sink.Parts ().size ()` | | | |
| H2 | Une dérivation de colonne imbriquée dans un terminal fonctionne [H, R-T3] | test | | | |
| H3 | Sommet de l'entablement à `11,185 d` ± 1e-5 | cote lue sur le maillage | | | |
| H4 | Moins de 0,4 M faces pour le monoptère ionique à N = 384 [E] | `FaceCount ()` | | | |
| H5 | Rapport hauteur / diamètre intérieur de `2,02 ± 0,01` | cotes | | | |
| H7 | Les 12 assertions des 4 fichiers modifiés par la rose rougissent, et elles seules, dans `cggraph` [M sur `2be0eb1`] | `TU` | | | |

---

## 6. Questions bloquantes

| Réf. | Question | Défaut recommandé | Bloque |
|---|---|---|---|
| QH-1 | Ordre des colonnes au MVP. (a) **Vignole ionique étiré à 10 d** : cotes globales de la fiche exactes [R], volutes construites. (b) Ionique de Vitruve : lever d'abord la lacune du fût et faire lire les volutes hors Vignole (chantier des données et du lecteur, hors tholos). L'entablement est dans les deux cas celui de Vitruve ×13/17 | **(a)**, convention TH et dette ; (b) en remontée S-2 | H2 |
| QH-2 | Marches du monoptère : incohérence de la fiche (S-1). Options : (a') 3 contremarches dont le bord du stylobate, 2 girons de `5/3 d` (tiers, impair, sol à `−3/2`, Ø `16⅔` respectés ; giron au-delà du maximum de III.4.4) ; (b) 4 contremarches, giron `10/9` (nombre pair, sol à `−2 d`) ; (c) règle du périptère, 2 girons de `10/9` (Ø `14,44 d`, montée de `20/9` au lieu du tiers) | **(a')** : il ne viole que la seule règle [V+] du giron et conserve les deux cotes écrites dans la fiche ; les trois options deviennent des valeurs des paramètres `marches` et `giron` | H2 |
| QH-3 | Orientation et phase. Volutes : faces tournées vers l'extérieur (rotation `θ − 90°`, objet construit sur +Y, angle compté depuis +X en sens direct, comme la rose : RC-1, RC-5) ? Phase : porte du périptère à `−Y` (convention du temple, `parameterized_greek_temple.h:51`), au milieu d'un entrecolonnement ? | **Oui et oui** | H2 |
| QH-4 | Face intérieure de l'entablement : coupe symétrique au monoptère (convention du JSON de Vignole) ; au périptère, coupe symétrique ou dos plan sous le plafond ? | Monoptère : symétrique. Périptère : **dos plan** (caché par le plafond, solution d'atelier) | H3, H5 |
| QH-5 | Coupole du monoptère : intrados non donné par la fiche. Épaisseur `d` comme au périptère ? | **`d`** (S-4) | H4 |
| QH-6 | Porte IV.6 au MVP : baie à jambages parallèles et verticaux, sans chambranle ; rétrécissement, chambranle, hyperthyrum et vantaux en cible | **Oui** | H5 |
| QH-7 | Corinthien : chapiteau de Vignole (`7/6 d`, fût `8⅓ d`) au lieu de `d` et `8½ d` ? Fleuron de la coupole : `d/3` ou hauteur du chapiteau réel (§9.6 : `d`) ? | **Vignole** ; fleuron = **hauteur du chapiteau construit** (ancre) | H6 |
| QH-8 | Exposition : CLI seule, ou CLI et catalogue (`shape.classical.tholos`, tests de `cggraph` à mettre à jour) ? `maker`, comme la rose ? | **CLI et catalogue, en H7** ; `maker` hors plan | H7 |
| QH-9 | Identifiants : `tholos/v2`, `data/grammar_tholos.grammar`, bibliothèque `tholos` ? | **Oui** | H2 |
| QH-10 | Une seule grammaire à garde `type` (comme `cella` dans le temple), ou deux grammaires ? | **Une** | H2 |
| QH-11 | Catalogue : enveloppe dédiée (patron `ParameterizedGothicRose`, QR-5 de la rose), ou forme générique `ParameterizedGrammarShape`, dont la tholos est le déclencheur prévu (Dt-142 : traduction des `param` en `Parameter`, crochet de contexte par grammaire) ? | **Enveloppe dédiée** au MVP ; Dt-142 reste ouverte, avec la tholos comme second client constaté | H7 |

---

## 7. Conventions et dettes prévues

**Où les inscrire.**
- Conventions géométriques prises sans appui des sources : `classical_orders_implementation.md` §10 (« Registre des conventions prises sans appui des sources », l. 304), dans une nouvelle sous-section **§10.25 Tholos**.
- Conventions du langage et de la bibliothèque : registre **TH-n** de `tholos_grammar_implementation.md`.
- Dettes : `debt_cgarchi.md`, dans la première section libre après le report des entrées de la rose, à partir de **Dt-200**. `debt_cgarchi.md` s'arrête à Dt-135, mais la rose a réservé Dt-140 à Dt-199 dans `gothic_rose_windows_implementation.md` §4, entrées « à reporter » [M `grep` sur `debt_cgarchi.md` et `src/cgarchi/docs/*.md`].

**Conventions [H] prévues :**
1. Colonne de Vignole sous un entablement de Vitruve (QH-1). Écart : plinthe de `25/18 d` contre `1⅜ d`, rayon d'axe `4,3056` contre `4,3125 d` [R].
2. Entablement de Vitruve multiplié par 13/17 en hauteur **et en saillie**, rapporté au rayon du haut du fût réel. La règle des hauteurs est [V+] (`releve_vitruve.md:111`) ; l'extension aux saillies et à la référence est [H].
3. Marches du monoptère (QH-2).
4. Rotation des colonnes `θ − 90°` et phase (QH-3).
5. Face intérieure de l'entablement (QH-4).
6. Intrados de la coupole du monoptère (QH-5).
7. Coupole hémisphérique échantillonnée en C++ ; N multiple de `lcm(8, n)`.
8. Plafond du portique à `10,5 d` (déjà [H] dans la fiche).
9. Profil du fleuron et du socle (§9.7).
10. Autel : dimensions [H].
11. Porte du MVP sans rétrécissement ni chambranle (QH-6).
12. Corinthien de Vignole (QH-7).
13. Frise sculptée par facteur de bloc.
14. Piédestaux : orientation et rayon (S-6).

**Dettes prévues :**
- ionique de Vitruve non constructible (dépend de S-2) ;
- ornements d'entablement en anneau absents (denticules, sima à têtes de lion) ;
- porte IV.6 incomplète ;
- vide entre fûts contrôlé en C++ et non par `require` (K-H4) ;
- `slenderness` en `float` (R-T1) ;
- pas de rotation dans le noyau (piste A différée ; décision renvoyée par la rose, I3) ;
- catalogue par enveloppe dédiée si QH-11 garde le défaut (Dt-142 de la rose, second client).

---

## 8. Réserves

| Réf. | Réserve | Sens du biais | Levée |
|---|---|---|---|
| R-T1 | Haut de colonne à 10 d : l'élancement `55/49` passe par un `float` | erreur de l'ordre de 1e-7 relatif, de signe inconnu | H0, mesure |
| R-T2 | `BuildEntablatureProfile` accepte Vitruve ionique | si elle refuse : coût de H3 **minoré** (lever une lacune) | H0, exécution |
| R-T3 | Une dérivation de la grammaire de colonne appelée depuis un terminal pendant la dérivation de la tholos est réentrante (statiques locales, limites propres) | si non : coût de H2 minoré | H2, test |
| R-T4 | Faces du corinthien Heavy ×20 non chiffrées | charge **minorée** | H6, mesure |
| R-T5 | Les critères de volume et d'invariance sont en `float` : les tolérances (1e-5, 1e-6) sont des estimations | tolérances possiblement trop strictes | H1, valider sur un cas positif connu puis un cas rouge |
| R-T6 | `ValidateMesh` signalerait des intersections sur les colonnes (coques concaténées sans union, `parameterized_classical.h:193-194`) : c'est une **catégorie qui casse par nature**, exclue nommément des critères de H2 à H6 | — | lu ; à confirmer en H2 |
| R-T7 | Compte de 17 304 faces de l'ionique lu dans un document, non remesuré | estimation de charge | H4 |

---

## 9. Remontées vers l'état de l'art (`Tholos/README.md`)

- **S-1 (bloquant) — §9.4, marches du monoptère.** La fiche donne 3 marches de giron `10/9 d` et de hauteur `d/2`, le sol à `z = −3/2 d` et un Ø au sol de `16⅔ d`. Or :
  - 3 girons de `10/9` hors du stylobate exigent 4 contremarches si le bord du stylobate en est une (sol à `−2 d`, nombre pair, contre III.4.4) ;
  - avec 3 contremarches, on n'a que 2 girons (Ø `14,44 d`, montée de `20/9`, contre le tiers [V]).
  - Le périptère (§9.5) compte bien le stylobate comme 3ᵉ contremarche, avec 2 girons. Les deux règles diffèrent.
  - Aucune lecture ne respecte à la fois le tiers, l'imparité, le giron, `−3/2 d` et `16⅔ d` [R]. Options et défaut en QH-2.
- **S-2 — §9.1, profils ionique de Vitruve.** Le JSON est au cas « 15 à 20 pieds ».
  - L'entablement se ramène au cas 12-15 pieds par ×13/17 [R]. Le fût (diminution `11/13` contre `⅚`) et le chapiteau ne se ramènent pas par la même règle.
  - Surtout, la colonne ionique de Vitruve est en lacune dans `cgarchi` (fût) et ses volutes ne sont pas lues.
  - À trancher par l'auteur du relevé : compléter le fût dans le relevé ou le lecteur, ou accepter la colonne de Vignole.
- **S-3 — §9.6, corinthien.** Le chapiteau de Vitruve est incomplet dans le relevé : la variante ne peut pas se faire avec les données de Vitruve.
- **S-4 — §9.4, coupole du monoptère.** L'intrados et l'épaisseur ne sont pas donnés (le périptère en a un, de rayon `5 d`). L'appui de la demi-sphère de rayon `5 d` sur la corniche se vérifie en H4 (bord extérieur de la corniche estimé vers `5,2 d` [E]).
- **S-5 — §9.7, fleuron et pyramide.** Pas de forme : la tholos aura un profil tourné paramétrique, signalé comme [H].
- **S-6 — §9.6, piédestaux séparés.** « Posés en biais, diagonale radiale » (§4, lecture de Perrault) ou faces tangentielles ? Le rayon d'axe en dépend : `5 − 0,6875` ou `5 − 0,6875·√2` (côté `1⅜ d`).

---

## Sources lues

- `C:\home\doc\papers\Architecture\Antique\Tholos\README.md`
- `C:\home\doc\papers\Architecture\Antique\Ordres\releve_vitruve.md` (`grep` seulement)
- `src/cgarchi/docs/` : `temple_grammar_language.md`, `shape_grammar_feasibility.md`, `column_grammar_feasibility.md`, `temple_grammar_plan.md` (passages)
- `src/cgarchi/` : `shape_grammar_core.h`, `shape_grammar_core_library.h`, `shape_grammar_core_language.h`, `shape_grammar_core_expr.h`, `shape_grammar_temple.h`, `shape_grammar_column.h`, `classical_lathe.h`, `classical_profile.h`, `classical_entablature.h`, `classical_ionic_capital.h`, `classical_orders.h`, `classical_mesh.h`, `classical_parametric_catalog.{h,cpp}`, `parameterized_classical.h`, `CMakeLists.txt`
- `src/cgarchi/data/` : `grammar_doric_temple.grammar`, `grammar_column_orders.grammar`, `vitruve_cinq_ordres.json`, `vignole_cinq_ordres.json`
- `cgarchi-cli/main.cpp`
- `test/` : `tu_cgarchi_classical_column_sources.cpp`, `tu_cggraph_nodes_shapes.cpp`, `tu_cggraph_shape_catalog_id.cpp`
- `classical_orders_implementation.md` (§10, titres), `debt_cgarchi.md` (titres)
- Rose : `src/cgarchi/shape_grammar_rose.h`, `shape_grammar_rose.cpp` (passages), `gothic_rose.h` (pose), `parameterized_gothic_rose.h` (déclaration), `data/grammar_rose_wheel.grammar` ; `docs/rose_grammar_plan.md` et `docs/gothic_rose_windows_implementation.md` (passages : RC-5, Dt-142, §4) ; `git show --stat 2be0eb1` et ses modifications des tests de `cggraph`
- `classical_lathe.h` : `git diff a3017dc HEAD`
