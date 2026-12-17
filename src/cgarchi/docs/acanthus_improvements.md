# Chapiteau corinthien : plan d'amélioration de l'acanthe

Date : 2026-12-14. Périmètre : ornement du chapiteau corinthien de cgarchi (`capitalOrnaments` = `light` / `heavy`), source Vignole.

Révision du 2026-12-16 : renvois au code revérifiés après le portage de la colonne vers `.grammar` (lots C0 à C4, `61792a9`, `src/cgarchi/docs/column_grammar_implementation.md`). Aucun lot de ce plan n'est engagé. Détail des changements au § 11.

Lot 0 exécuté le 2026-12-16 (outillage et diagnostics, aucune forme changée) : résultats au § 4.4, mesures de référence au § 9, changements du plan au § 12.

Décisions de l'utilisateur du 2026-12-16 (seuils du lot 2, cuillère sur la surface moyenne, ordre S → 2, lot 1 reporté, images non versionnées) et lot S, étape 1 exécuté le même jour (niveau `sculpted` identique à `heavy`) : § 13.

Lot 2 exécuté le 2026-12-16 et 17 (bords des feuilles amincis, à tous les niveaux) : critères de murs et d'arêtes vives tenus sur F Heavy, bec non aminci, feuilles D au-dessus du seuil de murs, corbeille plus visible, captures non prises ; détail au § 14.

Lot 3 exécuté le 2026-12-17 (feuilles F et E élargies, becs en ombrelle) : part visible de la corbeille 0,0650 (heavy) contre 0,1165 au lot 0, critère révisé par l'utilisateur (≈ 0,065 au lieu de ≤ 0,058), J6 relâché sur le bec, écarts aux pl. XXV et XXVI acceptés par l'utilisateur le 2026-12-17 et gardés en dette comme écarts connus ; détail au § 15.

Lot P (`beakOverhang`) exécuté le 2026-12-17 : borne aux plans verticaux des cornes de l'abaque (décision de l'utilisateur, lecture A), F au jeu c de ces plans à 1, E sans effet (déjà au-delà), défaut identique à l'octet ; temps hors de 0 au-dessus du plafond `heavy` (Dt-88) ; détail au § 16. Décisions de l'utilisateur après le lot P : § 16.9.

Lot 5 (volutes et hélices) exécuté le 2026-12-17 : section en U (listel et canal), œil en saillie, hélices plus grosses et jointives (jour de la paire 0,025 p), `sculpted` plus fin sur V et H ; volutes portées à 31,16 p vers la corne sans l'atteindre (Dt-90) ; budgets et temps tenus ; détail et décisions à soumettre au § 17.

Lot 6 (caulicoles et feuilles de calice) exécuté le 2026-12-17 : caulicole en cornet, bords des tiges en chanfrein (marches adoucies seulement, Dt-103), feuilles D posées sur les tiges de la volute et de l'hélice qu'elles enveloppent (naissance cachée vue de face 1,000 et 0,969) ; aucune garde du produit relâchée (une assertion de test, l'ordre radial de K36, l'est en attente de décision), budgets et temps tenus ; D hors des cotes de la pl. XXV et cornet par défaut, contre le § 2 (Dt-97, Dt-98) ; détail et décisions à soumettre au § 18.

Lot 7 et lot P (`cornerTendrils`) exécutés le 2026-12-17 : fleuron à cinq pétales charnus et bouton, posé d'après son contour, haut à haut du chapiteau − c (pas de débord au-dessus de l'abaque au défaut, contrat de boîte de la colonne, Dt-104) ; vrille facultative sous chaque corne (`cornerTendrils`, false par défaut, sortie identique à l'octet sans elle) ; aucune garde géométrique relâchée ; la garde de domaine « petals pair » de `BuildFleuron` (`CheckSpec`) l'est (Dt-106), des assertions de test réécrites pour la nouvelle forme ; budgets et temps tenus ; détail et décisions à soumettre au § 19.

Lot correctif des décisions de l'utilisateur (2026-12-17), passé avant le lot 4 : hélices au relevé de la pl. XXVI par défaut (jour de la paire 2,12 p), jointives par le réglage `jointHelices` désactivé par défaut (géométrie du lot 5) ; D enveloppantes et cornet gardés, écart au § 2 accepté ; fleuron à cinq pétales larges, plats et ondulés, mesuré par des instruments réels ; aucune garde ni assertion relâchée ; détail au § 20.

Lot 4, phase 1, exécutée le 2026-12-18 : primitive `eye` et cuillère par lobe au compilateur (format du gabarit et lecteur C++ inchangés) ; une grappe d'`olive` redessinée en trois lobes, avec un œil ; aucun pli de plus de 22° à l'intérieur de la grappe en F et E, mais des plis restent aux marches, au bord et à l'œil ; E change avec F, D figée ; aucune garde ni assertion de garde relâchée ; détail et questions de forme pour la phase 2 au § 21.

Lot 4, phase 2, exécutée le 2026-12-18 sur les décisions de l'utilisateur du même jour (§ 21.8) : feuille `olive` entière en quatre grappes de deux grands lobes en cuillère, œillets en goutte à côté des marches, E = F, D à son échelle, `sculpted` à 20 600 triangles (colonne 570 176 faces) ; aucun pli de plus de 22° à l'intérieur des feuilles F, E et D aux trois niveaux hors des empreintes d'œil (les creux y plient jusqu'à 34,5°), plis au bord en recul de 60 à 65 % en Heavy ; light sans dessin propre, écart à la décision 3 à soumettre ; œillets peu lisibles et côte moins marquée [V] ; aucune garde relâchée, trois assertions de test changées à soumettre ; Dt-118 soldée ; détail au § 21.10 à § 21.17.

Décisions de l'utilisateur après le lot 4 (2026-12-18) : tout accepté tel quel (valeurs de l'exécutant validées, `light` sans dessin propre, pas de plafond de temps pour `sculpted`, défauts visibles gardés en dette ouverte) ; § 21.18.

Lot 8 (2026-12-18) : d'abord mesuré et arrêté avant implémentation (construction du tour partagée par tous les ordres), puis **fait** sur la décision de l'utilisateur du même jour (option 4 : toute la mouluration haute de l'abaque corinthien, membres A et B, dessus compris, corinthien seul, `none` compris). Grille fine sur la cimaise et le haut de l'abaque, dessus en anneaux : **aucun triangle sous 5°** sur A et B (min 7,91°, 244 avant) aux 13 colonnes au défaut, 0 arête non manifold avant et après `Repair` ; ornement identique à l'octet, autres ordres et temples identiques à l'octet ; colonne `light` 98 936 faces (+2 760) ; colonne `heavy` +1,4 ms ; aucune assertion relâchée, valeurs figées corinthiennes mises à jour ; critère non tenu hors réglages par défaut (Dt-132) ; § 22. Revue du 2026-12-18 (WARNING) : profils partiels de la grammaire non raffinés, bornes et messages, fermeture du dessus isolée, nouveaux tests, documents corrigés ; sorties par défaut identiques à l'octet ; § 22.12.

Décisions de l'utilisateur après le lot 8 (2026-12-18) : tout accepté tel quel (valeurs AC-125 à AC-129 validées ; Dt-132, Dt-133 et Dt-135 closes, acceptées en l'état) ; Dt-134 (portabilité GCC) reste ouverte jusqu'à lecture du job `ci-linux` ; § 22.13.

**Plan clos le 2026-12-18** (§ 23) : tous les lots faits sauf le lot 1, reporté ; décisions de l'utilisateur sur les lots 5 à 7 et le lot correctif consignées (§ 23.2) ; restent ouvertes, sur recommandation de l'orchestrateur appliquée par délégation de l'utilisateur, Dt-68, Dt-91, Dt-108, Dt-109, Dt-120, Dt-124, Dt-125 et Dt-134 (§ 23.3).

## 1. Contexte

### 1.1 Références

Les images de référence sont dans `src/cgarchi/docs/acanthus_improvements/`, sur le poste de l'utilisateur : elles **ne sont pas versionnées** (choix de l'utilisateur, 2026-12-16). Le plan les cite par leur nom.

| Fichier | Contenu | Usage dans ce plan |
|---|---|---|
| `01.png` | Chapiteau très ornementé, maillage quad en fil de fer | modelé de la feuille (volume, bec enroulé), densité du feuillage, topologie |
| `02.png` | Chapiteau d'esprit vignolien, rendu pierre | **cible principale** : même composition que la nôtre (F, E, caulicoles, volutes, hélices, fleuron) |
| `03.png` | Chapiteau sculpté, rendu clair | lobes en cuillère, becs en ombrelle, hélices en gros rouleaux jointifs, volutes à listel et canal |

Source architecturale : Vignole, *Regola delli cinque ordini d'architettura*, Rome 1562 (témoin de référence, planche n → page 9 + 2n) :
- pl. XXV : profil et plan du chapiteau, rangs F et E en parties, abaque « Parte 72 », corbeille « Parte 30 » ;
- pl. XXVI : chapiteau de face, forme de la feuille « olive », feuilles D (*foglie minori*), caulicoles.

Les sections 2.1, 2.3 et 2.4 de `02.png` / `03.png` ne remplacent pas Vignole : elles disent **comment rendre** ce que les planches dessinent. Toute proportion (hauteurs des rangs, saillies, taille des volutes) reste lue dans `src/cgarchi/data/vignole_cinq_ordres.json`.

### 1.2 État actuel

Colonne de référence : `cgarchi-cli defaults --order corinthien`, plus `"capitalOrnaments": "heavy"`, puis `cgarchi-cli column`.

| Niveau | Faces | Sommets |
|---|---|---|
| none | 13 648 | 6 826 |
| light | 92 880 | 46 602 |
| heavy | 343 472 | 171 898 |

Faces remesurées le 2026-12-16 sur `61792a9` (`cgarchi-cli column`, Release) : 13 648, 92 880 et 343 472, inchangées par le portage. Sommets remesurés au lot 0 (même commande, 2026-12-16) : 6 826, 46 602 et 171 898, inchangés.

Constats (gros plans dans sinaia) :

1. **Effet de peigne** : les feuilles se lisent comme des plaques à bords en dents fines, avec des marches et des reflets en lanières.
2. **Lobes en plume** : demi-feuilles faites de dents parallèles, sans grappes ni œillets.
3. **Becs étroits** : languettes plates qui s'écartent à l'horizontale, au lieu d'un éventail retombant.
4. **Corbeille visible** entre les feuilles et entre les rangs F et E.
5. **Volutes et hélices plates** : spirales gravées sur un disque ; hélices petites et séparées par un vide.
6. **Caulicoles nus** : pas de feuilles de calice autour de la naissance des volutes ; tiges des volutes en ruban dentelé.
7. **Fleuron plat** : marguerite à pétales fins collée sur l'abaque.
8. **Maillage** : triangles seulement ; éventail de triangles effilés sur le dessus de l'abaque.

### 1.3 Modèle actuel (rappel)

- Une feuille (F, E, D) est un **gabarit plan** (`LeafTemplate`) compilé depuis un dessin, **plaqué** sur une porteuse (`LeafBend`) : coque fermée, murs sur le bord (`BuildLeafSheet`, `classical_acanthus.cpp`). Faces à `S + (H + t/2) n_S` et `S + (β (H + δ) − t/2 − Hb) n_S` depuis le lot 2 (AC-85 à AC-88 ; au lot 0 : `S + (t/2 + H) n_S` et `S − (t/2 + Hb) n_S`).
- Le gabarit vient de `data/acanthus_drawing.json` (contour, régions, lignes `step` / `vein` / `veinlet` / `flute` / `ridge`, champ `cup` par région), compilé par `data/acanthus_leaves_from_drawing.py` en `data/acanthus_leaves.json`. Le relief H est une **fonction de la distance aux lignes**.
- Volutes et hélices : ruban balayé sur une spirale à douze centres (`classical_acanthus_volute.cpp`).
- Fleuron : rosace de pétales et tige (`classical_acanthus_fleuron.cpp`).
- Assemblage : `BuildCorinthianOrnamentGeometry` (`classical_acanthus.cpp`), puis `AppendCorinthianOrnament` (`parameterized_classical.cpp`).
- Appel : la colonne est dérivée par la grammaire `colonne-cinq-ordres/v2` (`data/grammar_column_orders.grammar`). L'ornement y est le terminal de clôture `colonne.acanthe (p, ornements)` (règle `Acanthe`, l. 121), avec le paramètre `ornements` ∈ { `aucun`, `leger`, `lourd`, `sculpte` } (l. 43 ; `sculpte` depuis le lot S, étape 1). `ColumnMeshParameters` (`shape_grammar_column.h`) traduit `capitalOrnaments` en ce mot, et le terminal le relit (`shape_grammar_column.cpp`, l. 340-345 et table `kOrnaments` l. 490).
- Valeurs par défaut tracées dans le registre `classical_orders_implementation.md` (entrées AC-1 à AC-83 ; AC-84 : niveau `sculpted`, lot S ; AC-85 à AC-88 : lot 2).

## 2. Décisions

| # | Question | Décision | Conséquence |
|---|---|---|---|
| 1 | Becs plus saillants que la pl. XXV (`02.png`, `03.png`) ? | **Non par défaut** ; proposé comme paramètre | lot P : réglage `beakOverhang`, valeur par défaut = saillie de Vignole |
| 2 | Troisième niveau de détail plutôt qu'alourdir `heavy` ? | **Oui** | lot S : niveau `sculpted` ; `light` et `heavy` gardent leur budget |
| 3 | Vrille sous la corne (`02.png`) ? | **Optionnelle**, comme le point 1 | lot P : réglage `cornerTendrils`, désactivé par défaut |

Conséquence générale : **les réglages par défaut restent fidèles à Vignole**. Tout écart de rendu inspiré des images (débord des becs, vrille) passe par un paramètre explicite, désactivé par défaut.

## 3. Principes

- **Vignole d'abord** : les proportions ne changent que si une planche le justifie ; chaque nouvelle valeur par défaut reçoit une entrée de registre (AC-84 et suivantes), avec sa source (planche, ou image de référence pour un choix de rendu).
- **Gardes conservées** : coques fermées et orientées, pas de pli (`CheckFaceFold`), pied au-dessus du plancher, `CoreClearance` ≥ 0, `EnvelopeExcess` ≤ 0. Un lot qui doit relâcher une garde le dit et le justifie.
- **Niveaux** : `light` reste léger (affichage interactif) ; `heavy` garde son budget actuel à +20 % près ; le modelé le plus riche (lot 4 complet, subdivisions) va au nouveau niveau `sculpted` (lot S). Un budget de faces est fixé par niveau (§ 6).
- **Déterminisme** : sortie identique d'un appel à l'autre ; le gabarit compilé reste commité.
- **Non-régression** : les colonnes non corinthiennes, `capitalOrnaments = none` et les monuments (Parthénon, Héphaïstos) restent identiques à l'octet.
- **Références figées de la colonne** : un lot qui change la forme de l'ornement change les empreintes des lignes corinthiennes ornées de la table de 22 lignes (`the_fingerprints_of_the_column_matrix_are_frozen`, `test/tu_cgarchi_column_grammar_references.cpp` ; lignes 21 et 22, `light` et `heavy`), et elles seules. La table des autres sources (`the_fingerprints_of_the_configurations_of_the_other_sources_are_frozen`, `tu_cgarchi_classical_column_sources.cpp`, 34 lignes) n'a **aucune configuration ornée** (vérifié au lot 0, [V] par lecture) : ses 8 lignes corinthiennes (Scamozzi, ordre 3 : 4 combinaisons piédestal × entablement, avec et sans enveloppe d'ornement) sont construites par `Settings`, qui laisse `capitalOrnaments` à 0 ; et aucune source autre que Vignole ne porte de données d'acanthe (`HasAcanthusData` vrai pour le seul corinthien de Vignole, `the_data_capabilities_are_computed_from_the_loaded_data`), un réglage `heavy` y rend le même maillage que `none` (`flutes_are_refused_and_volutes_absent_outside_vignole`). Un lot de forme ne doit donc changer aucune de ces 34 lignes. Le lot régénère les lignes 21 et 22, en disant pourquoi ; toute autre ligne doit rester identique. L'oracle codé à la main (`the_meshes_of_the_profile_matrix_and_ornaments_equal_the_hand_coded_oracle`) appelle le même `AppendCorinthianOrnament` : il suit le changement sans régénération. Les empreintes du domaine (K-25) ne portent que sur les profils et ne bougent pas.
- **Un lot = une livraison** testable seule, avec captures avant/après.

## 4. Outillage de vérification (lot 0)

À faire avant tout changement de forme.

### 4.1 Mesures de référence

Un test (ou un mode de `cgarchi-cli`) qui imprime, pour `light` et `heavy` :
- faces et sommets, par type de pièce (`CapitalPiece::kind`) ;
- `BellCoverage(…, 1.0, 23.0)` et `VisibleBellFraction(…, 10.0, 1.0, 23.0)` (définis dans `classical_acanthus_detail.h`, déjà utilisés par `tu_cgarchi_classical_acanthus_measures.cpp`) ;
- `CoreClearance` et `EnvelopeExcess` minimaux par type de pièce ;
- temps de construction.

Ces valeurs, consignées dans ce fichier (§ 9), servent de référence aux critères d'acceptation.

### 4.2 Captures normalisées

Protocole sinaia (console sur le port 7787) : `hover off`, `shading neutral`, puis pour chaque vue `camera orient AZ EL`, `camera pivot 0 0 18.7`, `camera dist D`, `screenshot`.

| Vue | orient | dist | Pour |
|---|---|---|---|
| face | 0 5 | 6.5 | comparaison avec `02.png` |
| diagonale | 45 5 | 6.5 | volutes, cornes |
| gros plan feuilles | 20 15, pivot z 18.3 | 3 | bords, lobes, becs |
| contre-plongée | 0 -25, pivot z 18.9 | 3.2 | hélices, fleuron, dessous des becs |
| fil de fer | 45 5 + `toggle wireframe on` | 6.5 | maillage |

Un script `tools/capital_captures.py` (ou équivalent) enchaîne ces vues pour produire des planches avant/après comparables.

Livré au lot 0 : `python -I tools/capital_captures.py --out <dossier> [--port 7787] [--launch <sinaia.exe>] [--views …] [--scale S] [--pivot-auto] <étiquette=fichier.glb> …`. Sans `--launch`, il pilote l'instance qui écoute sur `--port` ; avec `--launch`, il démarre sinaia sur ce port (`SINAIA_CONSOLE_PORT`), refuse si le port est déjà pris, et n'arrête que ce processus. Une planche `<étiquette>_<vue>.png` par vue. La taille des images est celle de la vue de sinaia (395 × 350 dans la session du lot 0, fenêtre par défaut) : deux planches ne sont comparables que prises dans une même session. `--scale 18` ou `--pivot-auto` servent aux pièces isolées en parties (instrument D2).

### 4.3 Diagnostics à trancher

- **D1 – normales** : le GLB de `cgarchi-cli column` est écrit sans `BuildCreaseSplitMesh` : `CmdColumn` et `CmdColonnade` appellent `WriteMesh` sur le maillage brut (`cgarchi-cli/main.cpp:328` et `:396`) ; seule la commande `grammar` (temple) l'appelle (`CmdGrammar`, `:527`). Vérifier si le GLB contient des normales et si sinaia les utilise ou recalcule les siennes (angle de pli `SetCreaseAngle`). Conclure : les facettes viennent-elles des normales ou de la géométrie ?
- **D2 – marches** : vérifier si l'effet de peigne vient (a) des lignes `step` du dessin, qui créent des sauts de relief entre régions, (b) des murs du bord à pleine épaisseur, (c) de l'échantillonnage du contour. Méthode : construire une feuille seule avec les lignes `step` neutralisées, puis avec `thickness` réduite, et comparer les captures.
- **D3 – support du gabarit** : le format porte déjà `cup` (cuillère) et `vein` (nervure) par région. Mesurer ce que le dessin actuel en fait : si les grappes et les nervures sont absentes du dessin plutôt que du code, le lot 4 est d'abord un travail de dessin.

Les résultats de D1 à D3 fixent le contenu exact des lots 1 et 4.

### 4.4 Résultats du lot 0 (2026-12-16)

Niveaux de preuve : [V] lu dans le code, [M] mesuré (instrument nommé), [H] hypothèse. Instruments jetables du lot dans le scratchpad de la session (`glb_inspect.py`, `template_relief.py`, `png_diff.py`) ; instruments gardés dans le dépôt : `test/tu_cgarchi_classical_acanthus_reference.cpp` (comptes figés, temps) et `test/tu_cgarchi_classical_acanthus_leaf_edges.cpp` (`DISABLED_leaf_edge_diagnostics`, murs et dièdres d'une feuille, variantes).

#### D1 – normales

**Réponse : le GLB de `cgarchi-cli column` ne contient pas de normales, et sinaia ne lit pas celles d'un fichier en ombrage lisse. Les facettes et les lanières vues dans sinaia viennent de la géométrie.**

- [M] GLB `column` (none, light) : attribut `POSITION` seul, 6 826 et 46 602 sommets, autant que de positions distinctes. Instrument validé sur un GLB du temple (`cgarchi-cli grammar`, passé par `BuildCreaseSplitMesh`) qui porte `NORMAL`.
- [V] `MeshIO::export_glb_bytes` n'écrit `NORMAL` que si le maillage porte des normales par sommet ; `CmdColumn` écrit le maillage de la grammaire tel quel.
- [V] sinaia, ombrage lisse (défaut) : le tampon de sommets est rempli par `Mesh::BuildCreaseRenderData (crease_angle_deg)` (`src/cgre/vertex_buffer_manager.cpp`, `uploadMesh`), qui calcule ses propres normales à angle de pli, 22° par défaut (`kDefaultCreaseAngleDeg`). Les normales du maillage ne sont lues qu'avec le seuil désactivé (`kCreaseAngleMeshNormals` : réglage de la vue, ou après Traitements > Normales).
- [M] Captures (`tools/capital_captures.py`, 5 vues du § 4.2) : la colonne light brute et la même passée par `BuildCreaseSplitMesh` (GLB avec `NORMAL`, 97 822 sommets) donnent des images **identiques au pixel**. Contrôle négatif : light et heavy diffèrent sur 54 % des pixels du gros plan.
- [M] Géométrie : sur la face extérieure d'une feuille F heavy, 1 039 arêtes intérieures sur 6 736 (15 %, 331 p de longueur cumulée) ont un dièdre de plus de 22° ; sinaia les trace en arêtes vives.
- [H] Un lecteur glTF conforme rend un GLB sans `NORMAL` en facettes plates (exigence de la spécification glTF 2.0, à relire) : le défaut de D1 touche les autres lecteurs, pas sinaia.

Conséquence : le lot 1 ne retire pas les lanières des captures sinaia. Il reste utile pour l'interopérabilité du GLB (Dt-68) ; son acceptation porte sur le contenu du fichier. Les lanières relèvent de la loi de relief (lots 2 et 4).

#### D2 – marches

Instrument : `TEST_cgarchi_classical_acanthus_leaf_edges.DISABLED_leaf_edge_diagnostics` (feuilles F et E de la pièce 0, light et heavy ; variantes construites dans le test, valeurs du dépôt inchangées). Feuille F heavy :

| Variante | Murs : aire (p²), part de la face extérieure | Hauteur moyenne des murs (p) | Dièdres > 22°, frontières de région : arêtes (longueur) | Dièdres > 22°, intérieur : arêtes (longueur) |
|---|---|---|---|---|
| référence | 59,3 ; 0,45 | 0,86 | 178 (37,4 p) | 1 039 (330,7 p) |
| couches égalisées (sauts de couche retirés) | 70,8 ; 0,57 | 1,02 | 142 (30,0 p) | 945 (266,2 p) |
| sans relief (`reliefScale` 0) | 13,1 ; 0,13 | 0,20 | 0 | 0 |
| épaisseur 0,05 (au lieu de 0,2) | 49,4 ; 0,37 | 0,71 | 178 (37,2 p) | 1 045 (330,8 p) |
| bord sans relief (H = 0 sur le seul bord) | 13,3 ; 0,09 | 0,20 | 174 (38,8 p) | 1 379 (496,5 p) |

**Réponse : l'effet de peigne vient d'abord des murs du bord, mais par le relief, pas par l'épaisseur ; les lignes `step` sont une cause secondaire ; l'échantillonnage du contour n'est pas en cause.**

- (b) Murs [M, V] : un mur a la hauteur t + H + Hb du bord, et la loi `cup` met H à son maximum sur le contour (ρ = 1, `relief` du compilateur). Mur moyen 0,86 p, dont 0,2 d'épaisseur ; aire des murs = 45 % de la face extérieure. Réduire t à 0,05 retire 17 % de cette aire ; retirer le relief, 78 %.
- (a) Lignes `step` [M] : 10 % de la longueur des arêtes vives (37 p sur 368). Égaliser les couches retire 20 % des arêtes vives de frontière, mais relève les murs (+19 % d'aire).
- (c) Échantillonnage [M] : bord de même longueur (68,5 et 70,2 p) et murs de même aire (60,2 et 59,3 p²) en light et en heavy, pour un pas deux fois plus fin. Les dents fines sont celles **du dessin** : 12 pointes `rim` et 12 échancrures `notch` par côté sur le corps, visibles sur la capture « sans relief ».
- Lanières [M] : 90 % de la longueur des arêtes vives est intérieure aux régions : cuvette de chaque grappe et sillons de nervure (rayon 0,35 p).
- Bord [M] : annuler H sur la seule rangée du bord supprime les murs (0,09 de la face) mais allonge de 50 % les arêtes vives intérieures (330 → 496 p) : la décroissance doit s'étaler sur une bande.

Conséquence : le lot 2 amincit d'abord le relief (H, Hb) au bord, l'épaisseur ensuite, sur une bande ; il reçoit des critères chiffrés par l'instrument (§ 5, lot 2). Adoucir les lignes `step` devient secondaire. Point de conception ouvert (§ 10) : la cuillère actuelle est un rebord haut ; amincir le bord l'efface, tant que le relief ne décale que la face extérieure (Dt-69). Tranché le 2026-12-16 : voie (b), le relief déplace la surface moyenne (§ 10, lot 2).

#### D3 – support du gabarit

**Réponse : les grappes (`cup`) et les nervures (`vein`) sont déjà dans le dessin et dans le code. Ce qui manque, ce sont les lobes comme unités de relief et l'œillet, et il manque à la fois dans le dessin et dans le compilateur.**

- [V] Dessin `olive` : 5 régions, `rib` (tige, sans nervure) et 4 grappes (`grappe0` à `grappe3`, couches 4 à 1, `cup` 1,0, une nervure `vein` N0 à N3 de niveau light chacune) ; 8 veinules (2 par grappe, heavy seul) ; 1 cannelure (côte) ; 3 crêtes (revers du bec) ; 5 lignes `step` (R, T0 à T3). `oliveMinor` dérive d'`olive`. Aucune étiquette `tip` (`tips` vide dans le gabarit compilé) ; `relief.tip.height` = 0.
- [M] Relief compilé (`acanthus_leaves.json`, olive heavy) : H sur la nervure 0,68 / 0,48 / 0,28 / 0,08 et au contour 1,20 / 1,00 / 0,80 / 0,60, de `grappe0` à `grappe3` : une cuvette par grappe, rebord haut. Sur le corps, pointes `rim` et échancrures `notch` à la même hauteur (médianes 0,90 et 0,86 p ; light 0,90 et 0,98) : les lobes n'existent que dans le contour.
- [V] Loi (`relief`, `acanthus_leaves_from_drawing.py`) : H d'un sommet = maximum, sur ses régions, de couche + `cup` ρ² − sillon de nervure − veinules + bosse radiale autour des points `tip` du contour, avec ρ = d_nervure / (d_nervure + d_bord), une seule nervure par région.
- Œillet [V] : la loi ne peut pas en produire. Le seul terme radial est la bosse `tip`, centrée sur des points du contour, d'une hauteur et d'un rayon communs à tous ces points ; une hauteur négative (non refusée par le compilateur) creuserait tous les `tip` à la fois, au bord seulement. Le contour est un polygone simple sans trou : pas d'œillet percé non plus.

Conséquence : le lot 4 n'est pas d'abord un travail de dessin. Il demande (1) au dessin, les lobes en régions ; (2) au compilateur, une cuillère par lobe et la primitive `eye` (point intérieur, profondeur, rayon), qui n'est plus conditionnelle ; le gabarit compilé porte H par sommet, si bien que le format du gabarit et le lecteur C++ ne changent pas ; (3) la réponse au point ouvert du § 10 sur la cuillère (donnée le 2026-12-16 : voie (b)).

## 5. Lots

Chaque lot indique : objectif, références, fichiers, travail, critères d'acceptation, tests.

### Lot 1 – Normales lissées à angle de pli

- **Reporté** (décision de l'utilisateur, 2026-12-16) : sans effet sur le rendu sinaia (D1), utile seulement à l'interopérabilité du GLB (Dt-68). Il n'a plus de place dans l'ordre du § 7 ; il reste prêt à exécuter tel que décrit ci-dessous.
- **Objectif** (révisé après D1) : écrire des normales à angle de pli dans le GLB des colonnes, pour les lecteurs qui les lisent (Dt-68). **Sans effet sur sinaia**, qui calcule ses propres normales à 22° en ombrage lisse (§ 4.4, D1) : les lanières des captures sinaia viennent de la géométrie et relèvent des lots 2 et 4.
- **Références** : toutes (`03.png` montre que même un modèle soigné en a besoin).
- **Fichiers** : `cgarchi-cli/main.cpp` (`CmdColumn`, `CmdColonnade`) ; `src/cgmesh/mesh_crease_normals.h` (réutilisé, pas modifié). `ParameterizedClassical*` (`ComputeNormals()`, `parameterized_classical.cpp` l. 302 et 433) sort du lot : sinaia n'en lit pas les normales en ombrage lisse.
- **Travail** : écrire les colonnes avec `BuildCreaseSplitMesh(mesh, kDefaultCreaseAngleDeg)`, comme `CmdGrammar`. Exposer l'angle de pli comme option du CLI si nécessaire.
- **Acceptation** : GLB de `column` et `colonnade` avec `NORMAL` ; arêtes de l'abaque toujours vives (normales distinctes de part et d'autre) ; aller-retour GLB sans perte de normales ; captures sinaia identiques au pixel à celles d'avant le lot (contrôle de D1).
- **Tests** : test CLI `column` (présence de normales, nombre de sommets après coupure aux plis) ; non-régression des monuments.

### Lot 2 – Bords des feuilles amincis et arrondis

- **État** : exécuté le 2026-12-16 et 17, aux trois niveaux (§ 14). Tenu : critères chiffrés sur F Heavy (murs 0,071 de la face, hauteur 0,152 p, arêtes vives inchangées), gardes de jeu, budget de faces. Écarts : bec non aminci (AC-88, Dt-77) ; feuilles D extérieures à 0,176 de murs (Dt-75) ; captures « gros plan » non prises (Dt-74) ; travaux 3 (anneau d'arrondi) et 5 (lignes `step`) non faits, aucune mesure ne les demande.
- **Objectif** : supprimer l'effet de peigne ; un bord de feuille qui s'amincit au lieu d'un mur dentelé à pleine épaisseur.
- **Références** : `01.png`, `03.png`.
- **Fichiers** : `src/cgarchi/classical_acanthus.cpp` (`BuildLeafSheet` : placage du relief sur S et construction des murs) ; `src/cgarchi/classical_acanthus_detail.h` (`LeafSpec`) ; `DefaultLeafSpec`, `DefaultMinorLeafSpec`.
- **Travail** (précisé par D2, § 4.4 ; voie (b) du § 10 retenue par l'utilisateur le 2026-12-16) :
  1. **la cuillère sur la surface moyenne** : la part « couche + cuillère » du relief déplace la surface moyenne S de la feuille, faces intérieure et extérieure ensemble ; seule une part d'épaisseur reste un décalage de la face extérieure (ce qu'elle contient, sillons de nervure et de veinule, revers Hb, se fixe au début du lot). Bord mince et lobe creux deviennent compatibles : amincir le bord n'efface plus la cuvette. `BuildLeafSheet` (`classical_acanthus.cpp`) change de loi de placage ; le plafond du relief (`reliefShare`, place libre le long de la normale) s'applique désormais au déplacement de S ;
  2. nouveau paramètre `LeafSpec::edgeTaper` (largeur, en parties, de la bande de bord sur laquelle l'épaisseur décroît) : la part du relief restée sur la face extérieure, puis Hb, puis l'épaisseur, ramenée à `edgeThickness` sur le contour ; smootherstep sur la distance au bord dans le repère (u, y). Le relief fait 77 % de la hauteur des murs (0,66 p sur 0,86, § 4.4) : la part portée par S en sort, celle restée en H décroît sur la bande. La bande couvre plusieurs rangées de triangles : annuler H sur la seule rangée du bord allonge de 50 % les arêtes vives intérieures (§ 4.4) ;
  3. murs du bord bas (épaisseur minimale) et éventuellement arrondis par un anneau de sommets intermédiaire ;
  4. **gardes de jeu** : déplacer S déplace la face intérieure. Contrôler `CoreClearance` (≥ 0 sur F, E et D : la face intérieure ne doit pas entrer dans le noyau) et les jeux entre feuilles voisines (jour minimal des représentantes aux autres pièces, `PieceGap` de `DISABLED_ornament_measures_by_rank` ; heavy, mesuré au lot S : F 0,516 p, E 0,581 p, D 0,059 p), ainsi que `CheckFaceFold` ;
  5. adoucir les lignes `step` (pente au lieu de saut) : secondaire, 10 % de la longueur des arêtes vives ; à faire seulement si les captures le demandent après 1 à 3.
- **Acceptation** : plus de dents en marches sur les captures « gros plan » ; lobes toujours creusés près du bord (la cuvette survit à l'amincissement) ; gardes de pli et de jeu respectées : `CoreClearance` ≥ 0 sur F, E et D, aucune interpénétration entre pièces voisines (jour > 0) ; budget faces `heavy` +10 % au plus. Chiffres de `DISABLED_leaf_edge_diagnostics` sur F heavy (référence du lot 0 entre parenthèses) : aire des murs ≤ 0,15 de la face extérieure (0,45) et hauteur moyenne des murs ≤ 0,3 p (0,86), **seuils acceptés par l'utilisateur le 2026-12-16** ; longueur des arêtes vives intérieures (dièdre > 22°) non accrue (330,7 p).
- **Tests** : `tu_cgarchi_classical_acanthus_sheet.cpp` (épaisseur au bord, coque fermée, pas de pli, face intérieure déplacée avec S), `…_template.cpp` si le format change ; mesures de `tu_cgarchi_classical_acanthus_leaf_edges.cpp` et jours de `DISABLED_ornament_measures_by_rank` avant et après.

### Lot 3 – Feuilles plus larges, chevauchement, becs en ombrelle

- **Objectif** : couvrir la corbeille et faire retomber les becs en éventail.
- **Références** : `02.png` (cible), `03.png` (becs débordants), `01.png` (densité).
- **Fichiers** : `src/cgarchi/classical_acanthus.cpp` (`DefaultLeafPlacement`, `DefaultLeafSpec`, porteuse `LeafBend` pour le bec) ; réglage du débord : voir lot P ; `src/cgarchi/classical_acanthus_detail.h` (`LeafPlacement`) ; `data/acanthus_drawing.json` (zone du bec, y ∈ [1, 2]) ; registre `classical_orders_implementation.md`.
- **Travail** :
  1. augmenter `halfWidth` de F et E jusqu'au chevauchement latéral des feuilles d'un même rang (le pied de F reste sur l'astragale) ; vérifier que les becs de E passent entre ceux de F ;
  2. bec en ombrelle : élargir la demi-largeur du gabarit au-delà de y = 1 (éventail), augmenter `tipTurn` pour une retombée vers le bas, ajuster `bendRadius` ; **la saillie par défaut reste celle de la pl. XXV** (décision 1) : l'éventail s'obtient par la largeur et la retombée, pas par le débord ; le débord au-delà passe par `beakOverhang` (lot P) ;
  3. vérifier les interférences F/E/D et caulicoles (`CoreClearance`, `EnvelopeExcess`, absence d'interpénétration grossière entre pièces voisines).
- **Acceptation** : `VisibleBellFraction` réduite d'au moins moitié par rapport à la référence du lot 0 ; capture « face » comparable à `02.png` (corbeille masquée entre les rangs) ; saillie des becs dans l'enveloppe de la pl. XXV avec les réglages par défaut (`EnvelopeExcess` ≤ 0).
- **Tests** : `…_measures.cpp` (nouveaux seuils de couverture), `…_bend.cpp` (bec), `…_ornament.cpp` (nombre et ordre des pièces inchangés).
- **État** : exécuté le 2026-12-17 (§ 15). Tenu : `VisibleBellFraction` 0,1165 → **0,0650** (heavy, −44 %), 0,0669 (light), critère révisé par l'utilisateur à ≈ 0,065 ; gardes K21, J21′ / K7, AC-8, `CoreClearance`, `EnvelopeExcess`, jours ≥ c, `CheckFaceFold` ; pièces et ordre inchangés ; faces −0,2 %. Écarts : critère ≤ 0,058 non atteint sans relâcher trois gardes (Dt-79) ; J6 relâché sur le bec en éventail (AC-93) ; retombée hors des cotes de la pl. XXV (AC-90, Dt-80) ; capuchon de E au-delà de la pl. XXVI (AC-91, Dt-81) ; ces deux écarts sont acceptés par l'utilisateur (2026-12-17, § 15.1).

### Lot 4 – Gabarit de feuille : grappes en cuillère, nervures, œillets

- **Objectif** : remplacer les dents en plume par des grappes de lobes arrondis, creusés en cuillère, avec nervures rayonnantes et œillets entre grappes.
- **Références** : `02.png` (grappes et nervures), `03.png` (cuillères, lobes étagés), `01.png` (œillets), pl. XXVI (nombre de grappes).
- **Fichiers** : `data/acanthus_drawing.json` (styles `olive` et `oliveMinor`) ; `data/acanthus_leaves_from_drawing.py` ; `data/acanthus_leaves.json` (régénéré) ; si le format évolue : `src/cgarchi/classical_acanthus_template.cpp/.h` et le placage dans `classical_acanthus.cpp`.
- **Travail** :
  1. redessiner la demi-feuille : 4 à 5 grappes par côté (pl. XXVI), chaque grappe = une région avec `cup` > 0 et une nervure `vein` vers la pointe de chaque lobe ; œillet = creux local au point de jonction de deux grappes ;
  2. relief : côte centrale en saillie à deux sillons (lignes `ridge` + `flute`), qui s'élargit vers le pied ;
  3. D3 montre que la loi de relief ne peut pas produire un œillet (§ 4.4) : ajouter la primitive `eye` (point intérieur, profondeur, rayon : creux radial) au compilateur et au format du dessin ; le gabarit compilé porte H par sommet, son format et le lecteur C++ ne changent pas. Le compilateur reçoit aussi une cuillère par lobe : aujourd'hui une seule cuvette par grappe, centrée sur sa nervure, et les lobes n'existent que dans le contour (Dt-70) ;
  4. régénérer `light`, `heavy` et `sculpted` (lot S), avec l'option `--overlay` du script pour superposer le gabarit à l'image de référence ; `light` et `heavy` reçoivent une version simplifiée du même dessin (grappes et côte, sans veinules ni œillets fins), `sculpted` le dessin complet. Depuis le lot S (AC-84), le niveau `sculpted` existe dans le dessin (`budget`, `minAngle`, `stem.rows`, aujourd'hui ceux de `heavy`) et dans le gabarit compilé ; une ligne de niveau `sculpted` n'est compilée que pour `sculpted` (`LEVELS`, `build_polylines`) : le lot 4 n'a qu'à changer des données.
- **Acceptation** : lecture en grappes sur la capture « gros plan » à tous les niveaux ; contour toujours triangulé exactement ; budgets du § 6.
- **Tests** : `…_template.cpp` (lecture, comptes), `…_sheet.cpp`, `…_minor.cpp` ; contrôles du script (`--check`) ; déterminisme de la compilation.
- **Risque** : lot le plus long ; travail de dessin. Prévoir une itération courte sur une seule grappe avant de redessiner la feuille entière.
- **État (2026-12-18)** : phase 1 faite (travail 3 ; travail 1 et 4 sur une seule grappe d'`olive`), § 21.1 à § 21.9. **Phase 2 faite** sur les décisions de l'utilisateur du 2026-12-18 (§ 21.8) : travail 1, 2 et 4 sur toute la feuille, E = F, D à son échelle, `sculpted` à budget propre ; § 21.10 à § 21.17. Restent ouverts : lecture des œillets (Dt-120), côte peu marquée (Dt-125), marches en dents de scie (Dt-124), `light` sans dessin propre, écart à la décision 3 à soumettre (Dt-128).

### Lot 5 – Volutes et hélices

- **État** : exécuté le 2026-12-17 (§ 17). Tenu : section en U (AC-98), œil en saillie (AC-99), hélices jointives à 0,025 p (AC-101), gardes, budgets et temps. Non atteint : volutes jusqu'à la corne de l'abaque (portée 31,16 p, Dt-90). Écarts : relevés de la pl. XXVI sous la contrainte « jointives » (Dt-91), tige du fleuron masquée par la paire (Dt-92), canal peu marqué aux captures (Dt-95).
- **Objectif** : rubans à listel et canal ; hélices plus grosses, montant jusqu'à l'abaque et jointives au milieu de la face.
- **Références** : `02.png`, `03.png`.
- **Fichiers** : `src/cgarchi/classical_acanthus_volute.cpp` (`Section`, `BuildStemZero`, `DefaultVoluteSpec`, `DefaultHelixSpec`) ; `src/cgarchi/classical_acanthus_detail.h` (`VoluteSpec`) ; registre.
- **Travail** :
  1. section en U : bord relevé (listel) des deux côtés, canal creux au milieu, paramètres `rimWidth`, `rimHeight`, `channelDepth` dans `VoluteSpec` ;
  2. œil cylindrique en saillie (la pièce œil existe déjà) ;
  3. hélices : rayon et épaisseur augmentés, enroulement final tangent à l'axe de face pour que les deux hélices d'une face se touchent sous le fleuron ;
  4. volutes d'angle : saillie jusqu'à la corne coupée de l'abaque (plan pl. XXV).
- **Acceptation** : listel et canal lisibles sur les captures « diagonale » et « contre-plongée » ; hélices jointives (écart ≤ c) ; pas d'entrée dans le noyau ni l'abaque.
- **Tests** : `…_volute.cpp`, `…_helix.cpp`, `tu_cgarchi_classical_volute.cpp`.

### Lot 6 – Caulicoles et feuilles de calice

- **État** : exécuté le 2026-12-17 (§ 18). Tenu : naissance des volutes couverte sur la capture « face » (K70 : 1,000 ; hélices 0,969), cornet (AC-104), 16 D dans le même ordre, gardes, budgets et temps. Partiel : bords des tiges, chanfrein de 0,35 p mais face latérale encore raide (72 à 76°, Dt-103). Non fait : éventail des D (Dt-102). Écarts : D hors des cotes de la pl. XXV (Dt-97), cornet contre la pl. XXVI (Dt-98), contour du D extérieur au-delà du plan de sa tige (Dt-100), spirale des hélices devant le bec du D intérieur (Dt-101).
- **Objectif** : cornet cannelé évasé à lèvre, d'où sortent des feuilles de calice qui enveloppent la naissance de la volute et de l'hélice.
- **Références** : `01.png`, `02.png`, `03.png` ; pl. XXVI.
- **Fichiers** : `src/cgarchi/classical_acanthus.cpp` (`BuildCauliculusSheet`, `DefaultCauliculusSpec`, `DefaultMinorLeafPlacement(s)`, `DefaultMinorLeafSpec`) ; `classical_acanthus_detail.h` (`CauliculusSpec`).
- **Travail** :
  1. tube cannelé → cornet : rayon croissant vers le haut, lèvre (cordon) au sommet à la place de la bague actuelle, ou au-dessus ;
  2. feuilles D (calice) : agrandies et posées pour envelopper la tige de la volute (D extérieur) et de l'hélice (D intérieur), bec sous l'enroulement ;
  3. tiges de volute : supprimer les marches des bords (mêmes causes que lot 2).
- **Acceptation** : naissance des volutes couverte sur la capture « face » ; gardes respectées ; pièces D toujours 16, dans le même ordre.
- **Tests** : `…_cauliculus.cpp`, `…_minor.cpp`, `…_minor_ornament.cpp`.

### Lot 7 – Fleuron et vrille

- **Objectif** : fleuron en volume à cheval sur l'abaque ; petite vrille sous chaque corne, **construite seulement si `cornerTendrils` est activé** (décision 3, lot P).
- **Références** : `02.png`.
- **Fichiers** : `src/cgarchi/classical_acanthus_fleuron.cpp` (`PetalGeometry`, `PetalAt`, `Button`, `DefaultFleuronSpec`) ; pour la vrille : `classical_acanthus_volute.cpp` (nouvelle pièce) et `CapitalPieceKind` dans `classical_acanthus.h` ; `BuildCorinthianOrnamentGeometry`.
- **Travail** :
  1. fleuron : 4 à 5 pétales charnus (épaisseur et bombement), bouton central, débordement au-dessus et au-dessous de l'abaque ;
  2. vrille : petite spirale balayée, attachée sous la corne, réutilisant le ruban de volute avec une section ronde ;
  3. vrille : nouvelle valeur `CapitalPieceKind::Tendril` en fin d'énumération, pièces ajoutées après les fleurons, seulement si `AcanthusOptions::cornerTendrils` ; mettre à jour le commentaire d'ordre des pièces de `classical_acanthus.h`.
- **Acceptation** : fleuron lisible en volume sur la capture « face » ; ordre des pièces existantes inchangé ; sans `cornerTendrils`, sortie identique à celle sans le code de la vrille.
- **Tests** : `…_fleuron.cpp`, `…_ornament.cpp` (nouvelles pièces).
- **État** : exécuté le 2026-12-17 (§ 19) : pétales charnus et bouton faits, débord sous l'abaque fait (bas 1,84 p sous le bas de B), **débord au-dessus non fait au défaut** (Dt-104) ; vrille faite (`Tendril`, rangs 60 à 63), tracé à douze centres et section ronde, pas le ruban en U (Dt-107) ; tests de la vrille dans `…_tendril.cpp`.

### Lot S – Nouveau niveau de détail `sculpted`

- **État** : étape 1 (plomberie) exécutée le 2026-12-16 (§ 13) ; étape 2 à venir avec les lots 2 à 7.
- **Objectif** : un troisième niveau, au-dessus de `heavy`, qui porte le modelé le plus riche sans alourdir `light` ni `heavy` (décision 2).
- **Fichiers** (tous les endroits qui énumèrent les niveaux) :
  - `src/cgarchi/classical_acanthus.h` : `OrnamentDetail { None, Light, Heavy, Sculpted }` ;
  - `src/cgarchi/data/grammar_column_orders.grammar` : `param ornements enum { aucun, leger, lourd }` (l. 43) reçoit un quatrième mot (par ex. `sculpte`) ; la règle `Acanthe` (l. 121) n'a pas à changer ;
  - `src/cgarchi/shape_grammar_column.cpp` : lecture du mot par `colonne.acanthe` (l. 340-345, message de refus compris) et table `kOrnaments[kCapitalOrnamentsCount]` (l. 490) ; commentaire de `shape_grammar_column.h` (l. 45) ;
  - une grammaire utilisateur passée par `--grammar` déclare elle-même `ornements` (Dt-55) : elle n'accepte `sculpte` que si elle l'ajoute à son énumération ; à dire dans `cgarchi-cli/README.md` ;
  - `src/cgarchi/parameterized_classical.h` : `kCapitalOrnamentsCount` = 4, commentaire de `capitalOrnaments` ;
  - `src/cgarchi/parameterized_classical.cpp` : choix de « Capital ornaments » (`{"None", "Light", "Heavy", "Sculpted"}`), `CapitalOrnamentsAdvice` (Sculpted → conseiller Heavy) ;
  - `src/cgarchi/parameterized_classical_json.cpp` : `kCapitalOrnamentNames` + `"sculpted"` ;
  - `src/cgarchi/schemas/classical-column-v1.schema` : enum de `capitalOrnaments` ;
  - `src/cgarchi/classical_acanthus.cpp` (`DefaultLeafSpec`, `DefaultCauliculusSpec`, garde « detail Light ou Heavy » ligne 1453, garde des niveaux de `BuildCorinthianOrnamentGeometry` lignes 1571-1572), `classical_acanthus_volute.cpp` (`DefaultVoluteSpec`, `DefaultHelixSpec`), `classical_acanthus_fleuron.cpp` (`DefaultFleuronSpec`) : une branche Sculpted ;
  - `src/cgarchi/classical_acanthus_template.cpp` (lignes 314-315) et `data/acanthus_leaves_from_drawing.py` (`LEVELS`) : niveau `sculpted` du gabarit ;
  - `cgarchi-cli/main.cpp` (aide), `cgarchi-cli/mcp/cgarchi_mcp.py` si les niveaux y sont listés.
- **Travail** :
  1. ajouter le niveau partout, d'abord **identique à `heavy`** (même gabarit, mêmes échantillonnages) : livraison sans changement de forme, qui vérifie la plomberie ;
  2. puis, au fil des lots 2 à 7, donner à `sculpted` les échantillonnages plus fins (tiges, rubans, pétales) et le gabarit complet du lot 4.
- **Compatibilité** : le schéma reste `classical-column/v1` (ajout d'une valeur à une énumération) ; un ancien lecteur refuse `sculpted` avec un message clair. Les documents existants ne changent pas.
- **Acceptation** : `none`, `light`, `heavy` identiques à l'octet après l'étape 1 ; `sculpted` = `heavy` à l'étape 1.
- **Tests** : lecture et écriture JSON (`sculpted` aller-retour), schéma, paramètre « Capital ornaments », mot `sculpte` accepté par `colonne.acanthe` et mot inconnu refusé, `tu_cgarchi_classical_acanthus_template.cpp` (niveau présent dans le gabarit compilé). Les tests de référence de la colonne qui bouclent sur `kCapitalOrnamentsCount` (oracle des 768 maillages, qui passe à 1 024 ; `the_corinthian_ornament_is_built_only_when_volutes_and_detail_allow`) couvrent le nouveau niveau sans modification ; le test d'ordre strict des faces (`EXPECT_GT (count, previous)`) devra admettre l'égalité `sculpted` = `heavy` de l'étape 1.

### Lot P – Paramètres optionnels : débord des becs et vrilles

- **Objectif** : permettre les écarts de rendu inspirés de `02.png` et `03.png`, désactivés par défaut (décisions 1 et 3).
- **Réglages** ajoutés à `ClassicalColumnSettings` (`parameterized_classical.h`) :

  | Clé JSON | Paramètre UI | Type | Défaut | Effet |
  |---|---|---|---|---|
  | `beakOverhang` | « Leaf tip overhang » | réel ∈ [0, 1] | 0 | 0 : saillie de la pl. XXV ; 1 : becs de F au jeu c des plans verticaux des cornes de l'abaque (AC-94) ; interpolation linéaire du départ du bec (off_b, AC-95) ; sans effet sur E, déjà au-delà (AC-96). **Fait le 2026-12-17 (§ 16)** |
  | `cornerTendrils` | « Corner tendrils » | booléen | false | construit la vrille sous chaque corne (lot 7, AC-109) ; JSON écrit seulement si vrai ; paramètre de grammaire `vrilles` (0 ou 1, AC-110). **Fait le 2026-12-17 (§ 19)** |

- **Fichiers** : `parameterized_classical.h/.cpp` (réglages, `Parameter::MakeDouble` / `MakeBool`, transmission à `AcanthusOptions`) ; `parameterized_classical_json.cpp` (lecture, écriture seulement si différent du défaut, comme `capitalOrnaments`) ; `schemas/classical-column-v1.schema` ; `classical_acanthus.h` (`AcanthusOptions::beakOverhang`, `cornerTendrils`) ; `classical_acanthus.cpp` (`DefaultLeafPlacement` : saillie interpolée ; garde `EnvelopeExcess` relâchée de la quantité demandée seulement) ; transmission par la grammaire : `ColumnMeshParameters` (`shape_grammar_column.h`/`.cpp`) ajoute les deux paramètres, `grammar_column_orders.grammar` les déclare et les passe à `colonne.acanthe` ; `cgarchi-cli/main.cpp` (aide). Compatibilité : une grammaire utilisateur doit déclarer tous les paramètres de `ColumnMeshParameters` (Dt-55) ; ajouter ces deux paramètres rend refusées les grammaires `--grammar` existantes. **Tranché par l'utilisateur le 2026-12-17 : un paramètre n'est transmis à la grammaire que s'il diffère de sa valeur par défaut.** Une grammaire `--grammar` qui ne déclare ni `beakOverhang` ni `cornerTendrils` reste acceptée avec les défauts ; elle n'est refusée que si l'un d'eux est demandé (à dire dans `cgarchi-cli/README.md`).
- **Avertissements** : `ClassicalColumnWarnings` signale un écart à la source quand `beakOverhang` > 0 ou `cornerTendrils` est activé (« écart à Vignole : … »), et que les deux réglages sont sans effet hors du corinthien ou avec `capitalOrnaments` = none.
- **Acceptation** : avec les défauts, sortie identique à l'octet à celle sans ces réglages ; avec `beakOverhang` = 1, becs comparables à `03.png` sans entrer dans l'abaque ni la feuille voisine ; documents JSON existants inchangés.
- **Tests** : JSON (défauts non écrits, aller-retour, bornes), paramètres UI, avertissements, mesures d'enveloppe à 0 et 1.
- **Débord maximal (constat du lot 3, § 15.6)** : avec les réglages par défaut, les becs dépassent déjà l'arête supérieure de l'abaque construit A (F +2,33, E +7,86 p, heavy). **Tranché par l'utilisateur le 2026-12-17** (lecture A) : la borne est formée par les plans verticaux qui passent par les cornes de l'abaque ; E, déjà au-delà, garde sa saillie. Exécution au § 16 : paramètre `Parameter::MakeFloat` (pas de `MakeDouble`, Dt-87), paramètre de grammaire `debord_becs` (AC-97).

### Lot 8 (optionnel) – Topologie et maillage

- **Objectif** : supprimer l'éventail de triangles effilés du dessus de l'abaque ; préparer un maillage plus propre pour la décimation et l'impression.
- **Fichiers** : construction du tour de l'abaque (profil et révolution, `src/cgarchi/`) ; `Mesh::Repair` (cgmesh) pour la vérification.
- **Travail** : trianguler le dessus de l'abaque en anneaux (ou par une triangulation contrainte) au lieu d'un éventail central ; vérifier que la colonne complète passe `Repair` sans arête non manifold.
- **Acceptation** : plus de triangle d'angle < 5° sur l'abaque ; `Repair` : 0 arête non manifold après passage.
- **Hors périmètre** : un maillage quad comme `01.png` demanderait de reconstruire toutes les pièces ; non prévu.
- **État (2026-12-18, § 22)** : fait. Mesuré et arrêté une première fois (fermeture partagée), puis implémenté sur la décision de l'utilisateur (option 4, AC-124) : réglage `LatheOptions::refinement` posé pour le seul corinthien de Vignole, grille fine sur les anneaux du haut de B au dessus, bandes à angle minimal maximal, dessus en anneaux décalés (AC-125 à AC-128) ; acceptation tenue aux réglages par défaut (min 7,91°, 0 non manifold avant et après `Repair`) ; Dt-130 et Dt-131 soldées, Dt-132 à Dt-134 ouvertes. Tout accepté par l'utilisateur (2026-12-18, § 22.13) : Dt-132, Dt-133 et Dt-135 closes, Dt-134 ouverte jusqu'à lecture du job `ci-linux`.

## 6. Budgets

| Niveau | Référence (faces) | Plafond après le lot 7 |
|---|---|---|
| light | 92 880 | 110 000 (+20 %) |
| heavy | 343 472 | 410 000 (+20 %) |
| sculpted | = heavy à sa création : 343 472 (mesuré, lot S) | 1 500 000 |

Temps de construction (mesuré au lot 0, § 9) : plafond `heavy` à +50 % de la référence, soit **30,6 ms** pour l'ornement (`BuildCorinthianOrnamentGeometry`, référence 20,4 ms) et **47,8 ms** pour la colonne entière (`BuildClassicalColumnMesh`, référence 31,9 ms) ; médianes de 31 appels après chauffe, Release MSVC, poste de l'utilisateur, instrument `TEST_cgarchi_classical_acanthus_reference.DISABLED_build_time_distribution`. Un plafond ne se juge que sur la même machine, avec la même médiane de médianes de 5 processus. `sculpted` : à fixer d'après la première mesure. Première mesure (lot S, étape 1, § 9) : 20,7 ms pour l'ornement, comme `heavy` (même maillage) ; le plafond se fixera quand `sculpted` divergera. `sculpted` diverge au lot 5 (V et H plus fines, AC-102) : 392 800 faces, ornement 22,49 ms, colonne 37,62 ms (§ 17.4) ; plafond de temps à fixer par l'utilisateur (Dt-94). Après le lot 7 (§ 19.4) : `light` 94 560 faces, `heavy` 350 368, `sculpted` 403 744 (96 736, 359 072 et 412 448 avec `cornerTendrils`) ; ornement `heavy` 19,87 ms (20,31 avec vrilles), colonne 31,00 ms (31,61). Après le lot 4, phase 2 (§ 21.12) : `light` 96 176 faces, `heavy` 350 096, `sculpted` 570 176 (`olive` `sculpted` à 20 600 triangles, AC-120) ; ornement `heavy` 20,47 ms, colonne 31,27 ms ; `sculpted` : ornement 26,18 ms, colonne 44,14 ms, toujours sans plafond (Dt-94, Dt-121). Pas de plafond de temps pour `sculpted` : décision de l'utilisateur (2026-12-18), § 21.18 ; Dt-94 close, Dt-121 soldée. Après le lot 8 (§ 22.5, § 22.7) : `light` 98 936 faces, `heavy` 352 856, `sculpted` 572 936 (+2 760 chacune, tour de la colonne ; 101 288, 361 832 et 582 312 au plus avec `cornerTendrils` et `jointHelices`) ; ornement `heavy` 19,75 ms (19,79 avant), colonne 32,18 ms (30,75 avant) ; `sculpted` : ornement 25,46 ms, colonne 44,32 ms ; plafonds tenus.

## 7. Ordre et dépendances

```
Lot 0 (mesures, captures, D1-D3)
  ├── Lot S (niveau sculpted)       étape 1 faite (2026-12-16) : plomberie seule
  ├── Lot 1 (normales)              reporté (2026-12-16, reconduit le 2026-12-18, § 23.3) ; sans effet sur les captures sinaia (D1)
  ├── Lot 2 (bords)                 fait (2026-12-17, § 14) : voie (b), bec non aminci
  │     └── Lot 4 (gabarit)         fait (2026-12-18, § 21) ; tout accepté par l'utilisateur (§ 21.18)
  ├── Lot 3 (largeur, becs)         fait (2026-12-17, § 15) : critère révisé à ≈ 0,065, J6 relâché
  ├── Lot 5 (volutes, hélices)      fait (2026-12-17, § 17) : hélices jointives, corne non atteinte
  ├── Lot 6 (caulicoles, calice)    fait (2026-12-17, § 18) : D enveloppantes, cornet, contre le § 2
  ├── Lot 7 (fleuron, vrille)       fait (2026-12-17, § 19) : cinq pétales, pas de débord au-dessus au défaut
  └── Lot P (réglages optionnels)   fait : beakOverhang (§ 16), cornerTendrils avec le lot 7 (§ 19)
Lot correctif (décisions du 2026-12-17) fait (§ 20) : hélices au relevé, jointives par réglage ; fleuron plat ondulé
Lot 8 (optionnel)                   fait (2026-12-18, § 22) : option 4, mouluration haute raffinée, corinthien seul ; tout accepté par l'utilisateur (§ 22.13)
Plan clos (2026-12-18, § 23) : décisions des lots 5 à 7 consignées ; lot 1 reste reporté
```

Ordre décidé par l'utilisateur le 2026-12-16 : 0 → S (étape 1) → 2 → 3 + P (`beakOverhang`) → 5 → 6 → 7 + P (`cornerTendrils`) → 4 → 8. **Le lot 1 est reporté**, hors de cet ordre : D1 a montré qu'il est sans effet sur le rendu sinaia, utile seulement à l'interopérabilité du GLB (Dt-68). Le lot 4 vient tard : c'est le plus coûteux et il profite de tous les réglages de pose ; c'est aussi lui qui donne à `sculpted` l'essentiel de sa différence.

(Ordre proposé avant cette décision : 0 → S (étape 1) → 1 → 2 → … ; inchangé ailleurs.)

Après le lot 0 (§ 4.4), l'ordre est inchangé, deux contenus changent. Le lot 1 ne traite plus les lanières vues dans sinaia (D1) : il n'en attend aucun gain visuel, et peut glisser sans retarder les autres. Le lot 4 ajoute au compilateur la primitive `eye` et une cuillère par lobe (D3) : charge estimée portée à 4 à 6 j (estimation, sans mesure), et sa loi de cuillère dépend de la réponse donnée au début du lot 2 (§ 10).

| Lot | Charge estimée |
|---|---|
| 0 | 0,5 j |
| S | 1 j (plomberie, faite), puis inclus dans les lots 2 à 7 |
| P | 1 à 1,5 j |
| 1 | 0,5 j (reporté) |
| 2 | 2 à 3 j (1 à 2 j avant la voie (b) : placage sur S et gardes de jeu ; estimation, sans mesure) |
| 3 | 1 à 2 j |
| 4 | 4 à 6 j (3 à 5 j avant le lot 0) |
| 5 | 2 j |
| 6 | 2 j |
| 7 | 1 à 2 j |
| 8 | 1 j |

## 8. Hors périmètre

- Abaque sculpté (oves, perles) de `01.png` : absent de Vignole ; option possible plus tard.
- Autres sources (Vitruve, Serlio, Palladio, Scamozzi) : leurs données d'acanthe ne sont pas traitées ici.
- Chapiteau composite : il réutilisera les feuilles F et E améliorées, sans travail spécifique dans ce plan.
- Maillage quad.

## 9. Journal des mesures

Rempli au lot 0, puis après chaque lot. Faces : colonne entière (`cgarchi-cli column`). Couverture et part visible : toutes les pièces, `BellCoverage (…, 1.0, 23.0)` et `VisibleBellFraction (…, 10.0, 1.0, 23.0)`. `CoreClearance` minimal et `EnvelopeExcess` maximal (surcharge par pièce, borne du rang) : sur les rangs F, E, C, D, V et H ; G est hors du domaine de ces mesures (Dt-71). Temps : `BuildCorinthianOrnamentGeometry`, médiane des médianes de 5 processus (31 appels chacun).

| Lot | Niveau | Faces | BellCoverage | VisibleBellFraction | min CoreClearance | max EnvelopeExcess | Temps |
|---|---|---|---|---|---|---|---|
| référence | light | 92 880 | 0,8755 | 0,1192 | 0,0500 p (E) | −0,2765 p (F) | 9,95 ms |
| référence | heavy | 343 472 | 0,8801 | 0,1165 | 0,0500 p (E) | −0,2741 p (F) | 20,4 ms |
| S, étape 1 | sculpted | 343 472 | 0,8801 | 0,1165 | 0,0500 p (E) | −0,2741 p (F) | 20,7 ms |
| 2 | light | 92 880 | 0,8519 | 0,1557 | 0,0506 p (V) | −0,2765 p (F) | +4 % (voir ci-dessous) |
| 2 | heavy | 343 472 | 0,8528 | 0,1525 | 0,0506 p (V) | −0,2741 p (F) | +6,9 % |
| 2 | sculpted | 343 472 | 0,8528 | 0,1525 | 0,0506 p (V) | −0,2741 p (F) | = heavy |
| 3 | light | 92 624 | 0,9463 | 0,0669 | 0,0506 p (V) | −0,3138 p (E) | 10,55 ms |
| 3 | heavy | 342 768 | 0,9491 | 0,0650 | 0,0506 p (V) | −0,2305 p (F) | 21,07 ms |
| 3 | sculpted | 342 768 | 0,9491 | 0,0650 | 0,0506 p (V) | −0,2305 p (F) | = heavy |
| 5 | light | 92 768 | 0,9463 | 0,0669 | 0,0506 p (V) | −0,0626 p (V) | 10,37 ms |
| 5 | heavy | 343 008 | 0,9491 | 0,0650 | 0,0506 p (V) | −0,0551 p (V) | 21,80 ms |
| 5 | sculpted | 392 800 | 0,9491 | 0,0650 | 0,0506 p (V) | −0,0551 p (V) | 22,49 ms |
| 6 | light | 96 992 | 0,9495 | 0,0670 | 0,0587 p (H) | −0,0626 p (V) | 10,59 ms |
| 6 | heavy | 354 976 | 0,9495 | 0,0649 | 0,0587 p (H) | −0,0551 p (V) | 21,22 ms |
| 6 | sculpted | 408 352 | 0,9495 | 0,0649 | 0,0587 p (H) | −0,0551 p (V) | 22,09 ms |
| 7 | light | 94 560 | 0,9495 | 0,0670 | 0,0587 p (H) | −0,0626 p (V) | 9,60 ms |
| 7 | heavy | 350 368 | 0,9495 | 0,0649 | 0,0587 p (H) | −0,0551 p (V) | 19,87 ms |
| 7 | sculpted | 403 744 | 0,9495 | 0,0649 | 0,0587 p (H) | −0,0551 p (V) | 20,83 ms |

Détail de la référence (2026-12-16, sur `1de775c` plus l'arbre de travail du lot 0 ; Release MSVC). Instruments : `TEST_cgarchi_classical_acanthus_measures.DISABLED_ornament_measures_by_rank` (mesures par rang ; couverture et part visible **cumulées** de F au rang courant) et `TEST_cgarchi_classical_acanthus_reference` (comptes figés par le test actif `the_counts_by_piece_kind_of_the_reference_ornament_are_frozen`, temps).

| Niveau | Rang | Pièces | Faces | Sommets | min CoreClearance (p) | max EnvelopeExcess (p) | Couverture cumulée | Part visible cumulée |
|---|---|---|---|---|---|---|---|---|
| light | F | 8 | 14 400 | 7 216 | 0,0563 | −0,2765 | 0,2819 | 0,6532 |
| light | E | 8 | 15 296 | 7 664 | 0,0500 | −0,2833 | 0,7097 | 0,3106 |
| light | C | 8 | 5 760 | 2 896 | 0,3515 | −0,9131 | 0,7523 | 0,2560 |
| light | D | 16 | 20 800 | 10 432 | 0,4500 | −2,6327 | 0,8755 | 0,1192 |
| light | V | 8 | 7 232 | 3 648 | 0,0506 | −0,4592 | 0,8755 | 0,1192 |
| light | H | 8 | 7 088 | 3 576 | 0,0710 | −6,6347 | 0,8755 | 0,1192 |
| light | G | 4 | 8 656 | 4 344 | (−4,5369, hors domaine) | −∞ | 0,8755 | 0,1192 |
| heavy | F | 8 | 82 368 | 41 200 | 0,0563 | −0,2741 | 0,2838 | 0,6503 |
| heavy | E | 8 | 88 128 | 44 080 | 0,0500 | −0,2833 | 0,7116 | 0,3091 |
| heavy | C | 8 | 24 576 | 12 304 | 0,3500 | −0,9114 | 0,7569 | 0,2532 |
| heavy | D | 16 | 47 936 | 24 000 | 0,4500 | −2,6159 | 0,8801 | 0,1165 |
| heavy | V | 8 | 28 800 | 14 432 | 0,0506 | −0,4529 | 0,8801 | 0,1165 |
| heavy | H | 8 | 28 080 | 14 072 | 0,0710 | −6,6097 | 0,8801 | 0,1165 |
| heavy | G | 4 | 29 936 | 14 984 | (−4,5369, hors domaine) | −∞ | 0,8801 | 0,1165 |

Ornement : light 60 pièces, 79 232 faces, 39 776 sommets ; heavy 60 pièces, 329 824 faces, 165 072 sommets ; colonne sans ornement 13 648 faces, 6 826 sommets. Leur somme est la colonne ornée (test actif).

Temps (ms, médianes de 31 appels de 5 processus ; entre crochets, étendue des 5 médianes) :

| Niveau | Ornement (`BuildCorinthianOrnamentGeometry`) | Colonne (`BuildClassicalColumnMesh`) |
|---|---|---|
| light | 9,95 [9,89 – 10,13] | 13,91 [13,64 – 14,07] |
| heavy | 20,39 [20,15 – 20,72] | 31,86 [31,28 – 34,02] |

Bruit : entre processus, étendue des médianes 2,4 % (ornement light), 2,8 % (ornement heavy), 3,1 % (colonne light), 8,6 % (colonne heavy) ; dans un processus, écart interquartile de 1 à 10 % de la médiane, et des appels isolés jusqu'à +78 % (colonne light, 24,98 ms pour 14,07 de médiane ; ornement heavy, 34,98 ms pour 20,39). Le plafond de +50 % du § 6 est au-dessus de ce bruit pour les médianes, pas pour un appel isolé.

Lot S, étape 1 (2026-12-16, arbre de travail du lot sur `1de775c` ; Release MSVC ; même poste, une VM de l'utilisateur en marche). Mesures par rang de `sculpted` (`DISABLED_ornament_measures_by_rank`, étendu à `Sculpted`) : comptes, `CoreClearance`, `EnvelopeExcess`, couvertures, parts visibles et débords de l'abaque égaux à ceux de `heavy` sur les sept rangs, au dernier chiffre imprimé ; le maillage est égal par valeur (test actif `the_sculpted_level_builds_the_heavy_mesh`). Temps (`DISABLED_build_time_distribution`, étendu à `Sculpted` ; médiane des médianes de 5 processus, étendue entre crochets) :

| Niveau | Ornement | Colonne |
|---|---|---|
| light | 10,10 [9,97 – 10,29] | 14,07 [13,85 – 14,45] |
| heavy | 20,96 [20,34 – 21,57] | 35,04 [31,51 – 35,99] |
| sculpted | 20,74 [20,18 – 22,19] | 34,25 [31,11 – 39,73] |

`heavy` mesuré dans la même session que `sculpted` : 20,96 ms contre 20,39 au lot 0 (+2,8 %), colonne 35,04 contre 31,86 (+10 %) ; le code de construction n'a pas changé (maillages identiques à l'octet), l'écart est attribué au bruit de la session [H : la relance des deux binaires en alternance le confirmerait]. Les deux restent sous les plafonds du § 6. Jour minimal des représentantes aux autres pièces (même instrument, `heavy` et `sculpted`) : F 0,5156, E 0,5811, C 0,0587, D 0,0587, V 0,1249, H 0,1310, G 1,2086 p.

Lot 2 (2026-12-17, même poste ; Release MSVC). Faces et sommets inchangés à tous les rangs (topologie du gabarit inchangée). Par rang, `heavy` (`DISABLED_ornament_measures_by_rank`) : jeu au noyau F 0,8407, E 0,6750, C 0,3500, D 0,5513, V 0,0506, H 0,0710 p (référence F 0,0563, E 0,0500, D 0,4500) ; `EnvelopeExcess` et débords de l'abaque inchangés ; jour minimal des représentantes F 0,5156, E 0,6153, C 0,0587, D 0,0587, V 0,1645, H 0,1821, G 1,2765 p. Couverture cumulée F + E 0,6801 (0,7116), toutes pièces 0,8528 (0,8801) ; part visible 0,1525 (0,1165) : la lame des feuilles ne masque plus la corbeille (Dt-76). `light` : jeu au noyau F 0,9193, E 0,7514, D 0,5571 p ; couverture F + E 0,6819, toutes 0,8519, part visible 0,1557. Temps : la session était environ deux fois plus lente que celle du lot 0 (le binaire qui rend la loi du lot 0 y prend 41,03 ms pour l'ornement `heavy`, contre 20,39). Le coût du lot se lit donc en relatif, binaires alternés, 5 processus chacun (`DISABLED_build_time_distribution`) : ornement `heavy` 41,03 → 43,87 ms (+6,9 %), `light` 22,30 → 23,20 (+4 %), `sculpted` 42,10 → 45,12 ; colonne `heavy` 64,25 et 64,14 ms, `light` 28,03 et 28,10 (dans le bruit). Estimé sur le poste du lot 0 : ornement `heavy` ≈ 21,8 ms, sous le plafond de 30,6 ms du § 6 [estimation : référence du lot 0 × rapport mesuré].

Lot P (2026-12-17, même poste ; Release MSVC ; `DISABLED_overhang_measures`). Au défaut, toutes les mesures sont celles du lot 3 (maillage identique à l'octet). À `beakOverhang` = 1, `heavy` : faces et sommets inchangés ; F au jeu c des plans des cornes (−0,0500 p), `EnvelopeExcess` de F +4,3886 p (borne relevée de δ₁ 4,6191 p), jeu au noyau F 0,8591 p ; `VisibleBellFraction` 0,1039, `BellCoverage` 0,9194 ; ornement 29,88 ms à 1 et 32,98 ms à 0,5 (médiane des médianes de 5 processus, après la revue, § 16.8), au-dessus du plafond de 30,6 ms du § 6 à 0,5 (Dt-88). Tableau complet (0, 0,5 et 1, `light` et `heavy`) au § 16.3.

Lot 5 (2026-12-17, même poste ; Release MSVC ; `DISABLED_ornament_measures_by_rank`, `timing_ab5.py` du scratchpad : binaires d'avant et d'après le lot en alternance, 5 processus chacun). Couverture et part visible inchangées ; le maximum d'`EnvelopeExcess` passe de F à V (−0,0551 p `heavy`) : la volute s'approche du cône pour gagner de la portée (AC-100). Jour minimal des représentantes aux autres pièces : V 0,2606, H 0,0250 (l'autre hélice de la paire, AC-101 ; 0,2751 aux pièces autres que les H), G 1,2765 p. Temps, ornement `heavy` 21,53 → 21,80 ms (+1,3 %), colonne 34,89 → 34,96 ms ; `light` inchangé ; `sculpted` 21,53 → 22,49 ms, colonne 34,98 → 37,62 ms. Tableau complet au § 17.4.

Lot 6 (2026-12-17, même poste ; Release MSVC ; `DISABLED_ornament_measures_by_rank`, `timing_ab6.py` du scratchpad : binaires d'avant et d'après le lot en alternance, 5 processus chacun). Couverture 0,9495 à tous les niveaux (0,9463 `light`, 0,9491 `heavy`) ; part visible 0,0670 `light`, 0,0649 `heavy` (0,0669 / 0,0650). Lignes du tableau : mesures après la revue (§ 18.8). Le minimum de `CoreClearance` passe de V à H (0,0632 p à la livraison, 0,0587 p après la revue) : `stemLift` des volutes relève V à 0,0749 ; les points du dos ajoutés à la tige des hélices sont plus près du noyau que les coins (AC-105). Jour minimal des représentantes D et V 0,0894 (`light`), 0,0703 (`heavy`). Temps, ornement `heavy` 21,17 → 21,30 ms (+0,6 %), colonne 31,80 → 31,99 ms ; `light` inchangé ; `sculpted` 21,95 → 22,02 ms, colonne 34,01 → 34,84 ms. Tableau complet au § 18.4.

Lot 7 (2026-12-17, même poste ; Release MSVC ; `DISABLED_ornament_measures_by_rank`, `timing_ab7.py` du scratchpad : binaires d'avant et d'après le lot en alternance, 5 processus chacun). Seul G change parmi les rangs mesurés : 6 224 faces `light` (8 656), 25 328 `heavy` et `sculpted` (29 936) ; couverture et part visible inchangées (G hors de la corbeille). Jour minimal des représentantes G 2,0424 (`light`) / 2,0323 p (`heavy`) (1,2765). Débord de l'abaque B / arête de A de G +1,75 / +3,41 p (`light`), +1,78 / +3,41 (`heavy`) (+1,98 / +3,47 ; K60). Temps au défaut, ornement `heavy` 21,37 → 19,87 ms, colonne 32,58 → 31,00 ms (fleuron moins échantillonné) ; avec `cornerTendrils`, 20,31 et 31,61 ms ; `light` 10,59 → 9,60 (9,76 avec vrilles) ; `sculpted` 22,13 → 20,83 (21,06). Tableau complet au § 19.4.

## 10. Questions tranchées

Voir § 2 (décisions du 2026-12-14). Question de la révision du 2026-12-16, compatibilité des grammaires utilisateur au lot P (§ 11) : **tranchée le 2026-12-17**, un paramètre n'est transmis à la grammaire que s'il diffère de sa valeur par défaut (§ 5, lot P).

- Borne du débord du lot P (Dt-82) : **tranchée le 2026-12-17**, plans verticaux passant par les cornes de l'abaque (lecture A) ; E garde sa saillie (§ 16.1).

Question ouverte au lot 0 (D2, D3 ; Dt-69) : la cuillère actuelle est un **rebord haut** (H maximal sur le contour), porté par la seule face extérieure ; amincir le bord l'efface. Deux voies : (a) le lot 2 amincit H et t au bord et accepte une cuillère aplatie près du bord jusqu'au lot 4 ; (b) la part « couche + cuillère » du relief déplace la surface moyenne S (les deux faces), et seule une part d'épaisseur reste en H ; bord mince et lobe creux deviennent compatibles, au prix d'un changement de `BuildLeafSheet` et des gardes de pli et de jeu. **Tranchée le 2026-12-16 par l'utilisateur : voie (b).** Le relief déplace la surface moyenne de la feuille, faces intérieure et extérieure ensemble ; le lot 2 contrôle `CoreClearance` et les jeux entre feuilles voisines (§ 5, lot 2, travail 1 et 4).

Seuils d'acceptation du lot 2 proposés au lot 0 : aire des murs ≤ 0,15 de la face extérieure et hauteur moyenne des murs ≤ 0,3 p, **acceptés le 2026-12-16** ; le troisième critère (arêtes vives intérieures non accrues) n'a pas fait l'objet de la décision et reste celui du plan.

Ordre des lots : **lot S (étape 1), puis lot 2 ; le lot 1 est reporté** (2026-12-16, § 7).

## 11. Révision du 2026-12-16

Renvois au code revérifiés par lecture sur `61792a9` ; comptes de faces de § 1.2 remesurés. Aucun lot du plan n'est engagé (aucun des noms `Sculpted`, `beakOverhang`, `cornerTendrils`, `edgeTaper` dans le code ; `tools/capital_captures.py` absent).

| Lieu | Changement | Cause |
|---|---|---|
| § 1.2 | Faces remesurées : inchangées | contrôle |
| § 1.3 | Appel de l'ornement par la grammaire (`colonne.acanthe`, paramètre `ornements`) | portage de la colonne, C2 et C3 |
| § 3 | Principe ajouté : références figées de la colonne à régénérer par les lots de forme | tables de `tu_cgarchi_column_grammar_references.cpp`, créées en C3 |
| § 4.3, D1 | `main.cpp:466` → `:527` (`CmdGrammar`) ; écriture brute de `column` et `colonnade` située (`:328`, `:396`) | CLI réécrite en C3 et C4 |
| Lot 1 | `ComputeNormals` l. 382 et 513 → 302 et 433 | code déplacé |
| Lot S | `classical_grammar_column.h/.cpp` et `classical_grammar.cpp` (retirés en C4) remplacés par `grammar_column_orders.grammar` et `shape_grammar_column.cpp` ; grammaires utilisateur ; tests qui bouclent sur `kCapitalOrnamentsCount` | retrait de l'ancienne voie, C4 |
| Lot P | Transmission par `ColumnMeshParameters` et la grammaire ; question de compatibilité des grammaires `--grammar` (Dt-55) | portage de la colonne |

Question ouverte, à trancher au début du lot P (voir lot P, « Compatibilité ») : refuser les grammaires utilisateur qui ne déclarent pas `beakOverhang` et `cornerTendrils`, ou ne transmettre ces paramètres que hors de leur valeur par défaut.

## 12. Lot 0 – exécution (2026-12-16)

Outillage et diagnostics, sans changement de forme : sorties de colonne, de monument et de temple identiques à l'octet (critères de sortie dans le rapport du lot). Livré :

- `test/tu_cgarchi_classical_acanthus_reference.cpp` : comptes de pièces, de faces et de sommets par type de pièce figés pour light et heavy (test actif), rapportés à la colonne de la grammaire ; contrôle négatif : aucun type n'a les comptes de l'autre niveau. Instrument `DISABLED_build_time_distribution` (temps, quartiles) ;
- `test/tu_cgarchi_classical_acanthus_leaf_edges.cpp` : instrument `DISABLED_leaf_edge_diagnostics` (D2), contrôlé par les variantes (chacune change la mesure qu'elle vise) ;
- `tools/capital_captures.py` : captures du § 4.2, exécuté dans une instance de sinaia lancée par le script.

| Lieu | Changement | Cause |
|---|---|---|
| § 1.2 | Sommets remesurés : inchangés | contrôle |
| § 3 | Table des autres sources : aucune configuration ornée | point « à vérifier au lot 0 » |
| § 4.2 | Usage du script de captures | livraison |
| § 4.4 | Résultats de D1 à D3 | lot 0 |
| § 5, lot 1 | Objectif, fichiers et acceptation révisés : sans effet sur sinaia | D1 |
| § 5, lot 2 | Relief avant épaisseur, bande de décroissance, lignes `step` secondaires, critères chiffrés | D2 |
| § 5, lot 4 | Primitive `eye` requise, cuillère par lobe ; format du gabarit et lecteur C++ inchangés | D3 |
| § 6 | Plafond de temps de `heavy` en valeur absolue | mesure de référence |
| § 7 | Ordre inchangé ; dépendances et charge du lot 4 révisées | D1, D3 |
| § 9 | Lignes « référence » remplies, détail par type de pièce | mesure de référence |
| § 10 | Question ouverte : cuillère sur la surface moyenne ou rebord aplati | D2, D3 |

Dette ajoutée : `debt_cgarchi.md` § 12, Dt-68 à Dt-71.

## 13. Décisions du 2026-12-16 et lot S, étape 1 – exécution

### 13.1 Décisions de l'utilisateur (2026-12-16)

| Sujet | Décision | Lieux mis à jour |
|---|---|---|
| Seuils du lot 2 proposés au lot 0 | aire des murs ≤ 0,15 de la face extérieure, hauteur moyenne des murs ≤ 0,3 p : acceptés | § 5 lot 2, § 10 |
| Cuillère au bord (§ 10, Dt-69) | voie (b) : le relief déplace la surface moyenne, faces intérieure et extérieure ensemble ; contrôler `CoreClearance` et les jeux entre feuilles voisines | § 4.4 D2 et D3, § 5 lot 2, § 7, § 10 |
| Ordre | lot S (étape 1), puis lot 2 ; lot 1 reporté (D1, Dt-68) | § 5 lot 1, § 7, § 10 |
| Images de référence | `01.png` à `03.png` non versionnées, sur le poste de l'utilisateur | § 1.1 |

### 13.2 Lot S, étape 1 : plomberie

Niveau `Sculpted` (indice 3) ajouté partout où les niveaux sont énumérés, **construit comme `Heavy`** (registre AC-84). Lieux, trouvés par recherche de `Heavy`, `heavy`, `lourd`, `kCapitalOrnamentsCount`, `OrnamentDetail`, `capitalOrnaments`, `Capital ornaments` dans tout le dépôt (inventaire textuel : un minorant) :

- `classical_acanthus.h` : `OrnamentDetail { None, Light, Heavy, Sculpted }` ; commentaire de `BuildCorinthianOrnament` ;
- `classical_acanthus.cpp` : `DefaultCauliculusSpec` (branche Heavy), garde de `BuildCauliculusShell`, garde de `BuildCorinthianOrnamentGeometry` ; `classical_acanthus_volute.cpp` (`DefaultVoluteSpec`, donc `DefaultHelixSpec`) et `classical_acanthus_fleuron.cpp` (`DefaultFleuronSpec`) : branche Heavy ; `DefaultLeafSpec` et `DefaultMinorLeafSpec` ne dépendent pas du niveau (inchangés) ; commentaires de registre de `classical_acanthus_detail.h` ;
- gabarit : `classical_acanthus_template.cpp` lit la clé `sculpted` (requise) ; `acanthus_leaves_from_drawing.py` (`LEVELS` à trois niveaux, une ligne compilée pour son niveau et les suivants) ; `acanthus_drawing.json` (`budget`, `minAngle`, `stem.rows` de `sculpted` = ceux de `heavy`) ; `acanthus_leaves.json` régénéré (`--write`, puis `--check` conforme ; deux compilations identiques à l'octet) ;
- `parameterized_classical.h/.cpp` : `kCapitalOrnamentsCount` = 4, choix « Sculpted » des deux formes paramétrées, conseil Sculpted → « a Heavy » ; `parameterized_classical_json.cpp/.h` : `"sculpted"` ; `schemas/classical-column-v1.schema` : énumération ;
- grammaire : `grammar_column_orders.grammar` (`ornements` reçoit `sculpte`, règle `Acanthe` inchangée) ; `shape_grammar_column.cpp` (mot `sculpte` lu par `colonne.acanthe`, message de refus, table `kOrnaments` gardée par `static_assert`) ; commentaire de `shape_grammar_column.h` ;
- `cgarchi-cli/README.md` : correspondance des mots, et une grammaire `--grammar` n'accepte `sculpted` que si elle déclare `sculpte` (refus `parametre-domaine`, vérifié par la CLI). L'aide de `cgarchi-cli/main.cpp` n'énumère pas les niveaux et le serveur MCP n'expose pas `capitalOrnaments` : inchangés.

Choix (a) pour le gabarit (niveau réellement compilé, pas d'alias C++) : justification et coûts dans AC-84 et Dt-72.

Hors du périmètre, non modifiés (Dt-73) : `opus.cli` (`--ornements none|light|heavy`), maquette opus (`aucun`, `leger`, `riche`), registre K-17 de `column_grammar_implementation.md`. Aucun n'est nécessaire au build.

### 13.3 Critères d'acceptation

| Critère | Résultat | Instrument |
|---|---|---|
| `none`, `light`, `heavy` identiques à l'octet | 8 GLB de monuments et de temples identiques ; colonne et colonnade corinthiennes (3 colonnes) `none`, `light`, `heavy` identiques ; blocs `light` et `heavy` du gabarit identiques ; empreintes figées des trois tables vertes [M] | `glb.sh`, `cgarchi-cli column` / `colonnade` + `cmp`, `cmp_levels.py` (instrument jetable, validé sur un gabarit altéré), `tu_cgarchi_column_grammar_references`, `tu_cgarchi_classical_column_sources`, `tu_cgarchi_classical_acanthus_reference` |
| `sculpted` = `heavy` | colonne de référence et ornement égaux par valeur, pièces comprises ; GLB de colonne et de colonnade identiques à l'octet ; comptes par type de pièce égaux à ceux de `heavy` [M] | `the_sculpted_level_builds_the_heavy_mesh`, `the_counts_by_piece_kind_of_the_reference_ornament_are_frozen` |
| Oracle étendu | 1 024 maillages égaux à l'oracle codé à la main ; 12,3 à 12,7 s (2 exécutions) contre 9,0 à 9,4 s pour 768 avec l'ancien binaire, en alternance [M] | `the_meshes_of_the_profile_matrix_and_ornaments_equal_the_hand_coded_oracle` (label slow) |
| Ordre des faces | strict de None à Light puis Heavy, `Sculpted` ≥ `Heavy` | `the_corinthian_ornament_is_built_only_when_volutes_and_detail_allow` |
| Build et suite | Release MSVC sans avertissement (build complet) ; suite TU complète : 3 759 tests, 3 747 réussis, 12 sautés (`ImportScad`, comme au lot 0), aucun échec, 457 s [M] | `TU.exe` lancé depuis la racine |

Tests ajoutés ou étendus : JSON (aller-retour des quatre noms, grille de réglages, message de refus, énumération du schéma), paramètres « Capital ornaments » des deux formes et bornage, bannière de la colonnade (Sculpted → « a Heavy »), terminal `colonne.acanthe` (`sculpte` lu, mot inconnu refusé avec la liste, grammaire externe à trois mots refusant Sculpted et acceptant Heavy), gabarit compilé (niveau présent, lu comme gabarit propre, égal à `heavy`, clé absente refusée), valeur 4 de `OrnamentDetail` refusée. Chaque nouvelle assertion vue rouge sur un cas négatif (mutations du code, du gabarit embarqué ou du schéma), puis code restauré et vérifié par `cmp`.

### 13.4 Changements du plan

| Lieu | Changement | Cause |
|---|---|---|
| en-tête | renvoi au § 13 | décisions, lot S |
| § 1.1 | images non versionnées | décision |
| § 1.3 | mot `sculpte` ; AC-84 | lot S |
| § 4.4 | point ouvert de D2 et D3 tranché | décision |
| § 5, lot 1 | reporté | décision |
| § 5, lot 2 | voie (b) : cuillère sur S, gardes de jeu, seuils acceptés | décisions |
| § 5, lot 4 | niveau `sculpted` déjà dans le dessin et le gabarit | lot S |
| § 5, lot S | état : étape 1 faite | lot S |
| § 6 | budget et premier temps de `sculpted` | mesure |
| § 7 | ordre sans le lot 1 ; charge du lot 2 révisée (estimation) | décisions |
| § 9 | ligne « S, étape 1 », temps et jours | mesure |
| § 10 | questions tranchées | décisions |

Dette : `debt_cgarchi.md` § 12.1, Dt-72 (taille du gabarit et premier appel) et Dt-73 (consommateurs hors de cgarchi) ; statut de Dt-68 et Dt-69.

## 14. Lot 2 – exécution (2026-12-16 et 17)

Niveaux de preuve : [V] lu dans le code, [M] mesuré (instrument nommé), [H] hypothèse. Release MSVC, `build/windows-perso`. Le lot s'applique aux trois niveaux `light`, `heavy` et `sculpted` : le plan ne le réserve à aucun, et `DefaultLeafSpec` et `DefaultMinorLeafSpec` ne dépendent pas du niveau [V] ; `sculpted` reste égal à `heavy` (`the_sculpted_level_builds_the_heavy_mesh` vert).

### 14.1 État trouvé

Une première session avait engagé le lot sans le consigner ni le mesurer : `BuildLeafShell` (poids β, bande de bord `BandDistances`, δ), `LeafSpec::edgeTaper` et `edgeThickness`, `LeafBend::Developed` rendu public, deux tests de la feuille (`the_sheet_thins_to_its_edge`, `the_relief_moves_both_faces_with_the_mid_surface`), les gardes des deux paramètres, l'instrument `DISABLED_edge_taper_sweep` et le test `the_leaf_edges_are_thin`.

- [M] Au début de cette exécution, 9 tests `*acanthus*` étaient rouges. Le code retirait δ au revers **sans le poids β** (`ei = β H + δ − t/2 − Hb`), alors que le commentaire de `BuildLeafSheet` et les deux tests de la feuille attendaient `β (H + δ)`. Sur le bec (β = 0), le revers, c'est-à-dire la silhouette posée par `LeafBend`, reculait de t − edgeThickness = 0,15 p : contact J16' −0,274 → −0,412 p, K60 F −0,14 p, K39 0,649 → 0,324 (light). Le reste des rouges : empreintes figées (attendu) et le jeu au noyau exact de `the_instruments_read_known_surfaces`.
- [V] **Point d'attention du lancement** (le plan dit « la part couche + cuillère déplace S, seule une part d'épaisseur reste un décalage de la face extérieure » ; le code place la face extérieure à S + (H + t/2) n_S et fait suivre la face intérieure). C'est la même géométrie : avec S' = S + β H n_S, la face extérieure est S' + ((1 − β) H + t/2) n_S et la face intérieure S' + (β δ − t/2 − Hb) n_S. Là où β = 1, les deux faces sont à ± t/2 de S' (moins Hb, plus δ au revers) : la surface moyenne est déplacée de H, les deux faces ensemble, et seule l'épaisseur t/2 reste un décalage de la face extérieure. Là où β < 1, la part (1 − β) H reste sur la seule face extérieure. Le choix qui restait ouvert (« ce qu'elle contient se fixe au début du lot ») : **tout H** déplace S, sillons de nervure et de veinule compris, et Hb reste au revers (AC-85).

### 14.2 Travail

1. **Loi de placage** (`BuildLeafShell`, travail 1) : faces à S + (H + t/2) n_S et S + (β (H + δ) − t/2 − Hb) n_S, avec β = (1 − smootherstep (fade[0], fade[1], y)) · smootherstep (cos 75°, cos 45°, −b_r) (AC-85). Le seul changement de code de cette exécution est le poids β sur δ ; le reste est celui de l'état trouvé, revu et mesuré.
2. **Bande de bord** (travail 2) : w = smootherstep (0, edgeTaper, d), d la distance au bord dans le développé de S ; δ = (t − edgeThickness)(1 − w) (AC-86, AC-87). **Écart au plan** : sur le bec (β = 0), ni l'épaisseur, ni la part de H restée sur la face extérieure, ni Hb ne décroissent (AC-88). Lois mesurées dans un même binaire, par un commutateur temporaire retiré ensuite (`DISABLED_leaf_edge_diagnostics`, `the_leaf_edges_are_thin`, F Heavy) :

   | Loi sur le bec (β < 1) | Murs / face ext. | Hauteur moy. (p) | Arêtes vives int. (p) | Silhouette du bec |
   |---|---|---|---|---|
   | lot 0 (relief sur la face extérieure seule) | 0,446 | 0,864 | 330,66 | — |
   | **retenue** : bec inchangé (β (H + δ)) | **0,071** | **0,152** | **330,66** | inchangée |
   | δ retiré au revers sans β (état trouvé) | 0,046 | 0,098 | 330,66 | recule de 0,14 à 0,15 p |
   | δ retiré à la face extérieure | 0,048 | 0,098 | 339,66 (+2,7 %) | inchangée |
   | δ et (1 − w) H retirés à la face extérieure | 0,026 | 0,050 | 373,06 (+13 %) | inchangée |

   La bande n'agit que sur la lame : murs de F Heavy 0,0710 de 0,25 à 2 p (`DISABLED_edge_taper_sweep`). Avec δ retiré à la face extérieure, aucune largeur ne ramène les arêtes vives au plafond (330,69 p à 1,25 p ; De +3 %).
3. **Murs bas** (travail 3) : ils le sont par les travaux 1 et 2 (corps : edgeThickness + Hb). L'anneau intermédiaire d'arrondi n'est pas fait : aucune mesure ne le demande, et le seul critère qui pourrait le demander, les captures « gros plan », n'a pas été pris (Dt-74).
4. **Gardes de jeu** (travail 4) : la face extérieure ne bouge pas et la face intérieure s'éloigne du noyau, le long de +n_S, de β (H + δ) ≥ 0 [V]. La nouvelle coque est donc contenue dans l'ancienne, à la normale près. Les gardes sont mesurées au § 14.3. `CheckFaceFold` s'applique aux deux faces, sans relâchement.
5. **Lignes `step`** (travail 5) : non fait, rien ne le demande (frontières : 37,43 p d'arêtes vives, inchangé).

Tests modifiés, avec la raison de chaque changement :

- `tu_cgarchi_classical_acanthus_leaf_edges.cpp`, `the_leaf_edges_are_thin` : les seuils de 0,15 et 0,3 p restent pour F et E. Pour Di et De, la part des murs est figée à la mesure arrondie par excès (0,11 et 0,18) au lieu de 0,15, parce que les seuils acceptés portent sur F Heavy et que De les dépasse (Dt-75). Les plafonds des arêtes vives sont ceux de la loi du lot 0 plus 1 % (revue du lot) : la grandeur saute d’une arête entière au seuil de 22°, et ci-linux contracte en FMA ; la loi en vigueur reste égale à la référence.
- `tu_cgarchi_classical_acanthus.cpp`, `the_instruments_read_known_surfaces` : le minimum du jeu au noyau de l'ornement à l'échelle 2 n'est plus exactement c = 0,05 (une feuille E le touchait ; le revers relevé s'en écarte, et le minimum est maintenant celui des volutes, 0,0506 p). L'assertion devient : même jeu à l'échelle 1 et 2 (1e-4), et au moins c.
- Empreintes de préfixe (feuilles comprises) K56 (`…_fleuron.cpp`), K40 hélice et volute (`…_helix.cpp`, `…_volute.cpp`) : seuls `weighted` et `bits` changent ; topologie, comptes et boîtes sont identiques (la face extérieure porte la boîte).
- `tu_cgarchi_column_grammar_references.cpp`, `the_fingerprints_of_the_column_matrix_are_frozen` : seules les lignes 21 et 22 (corinthien `light` et `heavy`) changent, en `vertexBytes` et en volume (light 66,3669 → 66,0560, heavy 66,3669 → 66,0749 : les feuilles perdent environ la moitié de leur volume). Comptes, indices des faces et boîtes sont identiques. Les 20 autres lignes, les 34 lignes des autres sources (`tu_cgarchi_classical_column_sources`) et le compte des −0,0 (26 et 60) sont inchangés [M].
- `DISABLED_ornament_measures_by_rank` : couvertures de référence remplacées (§ 9, Dt-76).
- Le commentaire de `the_sheet_thins_to_its_edge` énonce la règle (t + H + Hb sur le bec) au lieu d'un renvoi à « l'avant du lot ».
- Revue du lot : nouveau test `the_blade_follows_the_edge_band_law` (`…_sheet.cpp`). Il porte sur F et E, light et heavy, aux sommets où β = 1 : d est calculé par force brute sur les segments du bord et leurs miroirs, dans (u hw, `Developed (y)`), et la face intérieure est comparée à H − t/2 − Hb + (t − edgeThickness)(1 − smootherstep (0, edgeTaper, d)). Écart 6e-6 à 1e-5 p, pour 24, 305, 18 et 270 sommets dans la bande [M]. Avec edgeTaper = 0, la lame vaut t + Hb partout (écart ≤ 1,9e-5 p). `Build` du test accepte un réglage de `LeafSpec`. Commentaires : `edgeTaper` = 0 signifie pas d'amincissement, edgeThickness ignoré ; le développé est approché pour les feuilles D (`axisLean`, Dt-78).

### 14.3 Critères d'acceptation

| Critère | Avant (lot 0) | Après | Instrument |
|---|---|---|---|
| Murs / face extérieure, F Heavy ≤ 0,15 | 0,446 | **0,071** [M] | `DISABLED_leaf_edge_diagnostics`, `the_leaf_edges_are_thin` |
| Hauteur moyenne des murs, F Heavy ≤ 0,3 p | 0,864 p | **0,152 p** [M] | idem |
| Arêtes vives intérieures (> 22°), F Heavy, non accrues | 330,66 p | **330,66 p** (face extérieure inchangée) [M] | idem |
| Mêmes mesures, autres feuilles | F/E/Di/De Light 0,476/0,489/0,449/0,360 ; Heavy E/Di/De 0,465/0,435/0,353 | Light 0,074/0,066/0,104/**0,179** ; Heavy E/Di/De 0,064/0,103/**0,176** ; hauteurs ≤ 0,215 p ; arêtes vives inchangées [M] | `the_leaf_edges_are_thin` |
| Lobes creusés près du bord (cuvette conservée) | — | face extérieure à H + t/2 partout, écart ≤ 1,5e-5 p [M] | `the_relief_moves_both_faces_with_the_mid_surface` |
| Lame au contour du corps = edgeThickness + Hb | — | 0,0500 p en moyenne sur 126 des 201 sommets du bord de F Heavy (β = 1) ; écart à la loi ≤ 2,7e-5 p [M] | `the_sheet_thins_to_its_edge` |
| `CoreClearance` ≥ 0 sur F, E, D (Heavy) | 0,0563 / 0,0500 / 0,4500 p | 0,8407 / 0,6750 / 0,5513 p [M] | `DISABLED_ornament_measures_by_rank` |
| Jour minimal des représentantes > 0 (Heavy) | F 0,5156, E 0,5811, C 0,0587, D 0,0587 p | F 0,5156, E 0,6153, C 0,0587, D 0,0587 p (V 0,1645, H 0,1821, G 1,2765) [M] | idem (`PieceGap`) |
| `EnvelopeExcess` ≤ 0, débord de l'abaque K60 | F −0,2741 p | inchangés [M] | idem, `the_abacus_excess_is_measured_rank_by_rank` |
| Pas de pli, coques fermées et orientées | — | `CheckFaceFold` sans relâchement ; tests de coque de `…_sheet.cpp` verts [M] | `tu_cgarchi_classical_acanthus_sheet` |
| Faces `heavy` ≤ +10 % | 343 472 | 343 472 (+0 %) [M] | `the_counts_by_piece_kind_of_the_reference_ornament_are_frozen`, ligne 22 |
| Temps ornement `heavy` ≤ 30,6 ms (§ 6) | 20,4 ms | **non jugeable en absolu dans cette session** : le binaire de la loi du lot 0 y prend 41,0 ms. En alternance, le lot 2 coûte +6,9 % (41,03 → 43,87 ms) ; light +4 % (22,30 → 23,20) ; colonne dans le bruit (64,25 et 64,14 ms) [M]. Estimé sur le poste du lot 0 : 20,4 × 1,069 ≈ 21,8 ms, sous le plafond | `DISABLED_build_time_distribution`, 5 processus par binaire, alternés |
| Plus de dents en marches sur les captures « gros plan » | — | **non mesuré** : aucune capture prise (Dt-74) | `tools/capital_captures.py` |
| Non-régression : autres colonnes, `none`, monuments | — | 20 lignes non ornées et 34 lignes des autres sources identiques ; `BuildLeafShell` n'est atteint que par l'ornement corinthien orné [V] ; suite complète au § 14.4 [M] | tables figées, suite TU |

La corbeille est plus visible : `VisibleBellFraction` heavy 0,1165 → 0,1525 (Dt-76). Ce n'est pas une garde du § 3, mais le critère du lot 3 en dépend.

### 14.4 Fautes injectées et suite

Chaque nouvelle assertion a été vue rouge sur une faute du produit, puis les sources restaurées et vérifiées identiques (sha256 `0902b33d…` pour `classical_acanthus.cpp`, `2fa1d92d…` pour `classical_acanthus_volute.cpp`) [M] :

| Faute (produit) | Rougit |
|---|---|
| δ sans β (état trouvé) | `the_sheet_thins_to_its_edge`, `the_relief_moves_both_faces_with_the_mid_surface` (bec 0,15 p), contact J16' (`the_sheet_follows_its_template_and_carrier`), K60, K39 |
| δ et (1 − w) H pris à la face extérieure du bec | `the_leaf_edges_are_thin` (arêtes vives, 373,06 > 330,67 p), `the_sheet_thins_to_its_edge`, `the_relief_moves_both_faces_with_the_mid_surface` |
| loi du lot 0 (revers à −t/2 − Hb) | `the_leaf_edges_are_thin` (murs 0,446), `the_sheet_thins_to_its_edge`, `the_relief_moves_both_faces_with_the_mid_surface` |
| garde `edgeTaper` retirée | `the_sheet_guards_are_seen` |
| garde `edgeThickness` retirée | `the_sheet_guards_are_seen` |
| revers reculé de 0,7 p | `the_leaf_edges_are_thin`, `the_sheet_thins_to_its_edge`, `the_relief_moves_both_faces_with_the_mid_surface` ; `the_instruments_read_known_surfaces` par la garde de pli, avant son assertion (d'où les deux fautes suivantes) |
| volutes rentrées de 0,01 p | `the_instruments_read_known_surfaces` : `EXPECT_GE` (0,0406 < 0,0499) |
| volutes rentrées de 0,01 (s − 1) p | `the_instruments_read_known_surfaces` : `EXPECT_NEAR` échelle 1 / 2 (écart 0,0100) |
| revue : w en palier (`rimDistance > 0 ? 1 : 0`) | `the_blade_follows_the_edge_band_law` : écart 0,12 à 0,14 p à la loi, et lame à edgeTaper 0 décalée de 0,15 p |
| revue : segments rangés dans la grille sans l'élargissement ± band (`BandDistances`) | `the_blade_follows_the_edge_band_law` : écart 0,05 à 0,12 p (le cas edgeTaper 0 reste vert, comme attendu) |
| revue : δ retiré à la face extérieure du bec (arêtes vives +1,8 à +7,2 %) | `the_leaf_edges_are_thin` avec la marge de 1 % : 8 cas sur 8 (F Heavy 339,66 > 333,98 p ; E Heavy 368,19 > 365,31 p) |

Sources de la revue restaurées et vérifiées identiques (sha256 `3b0f2894…` pour `classical_acanthus.cpp`) [M].

Suite TU complète (binaire `TU.exe` du 2026-12-17 00:09, lancé depuis un dossier qui copie `test/data` et `src/cgarchi/schemas`) : 3 762 tests, 3 750 réussis, 12 sautés (`ImportScad`, comme aux lots 0 et S), aucun échec, 968 s [M]. Build Release MSVC sans avertissement (builds incrémentaux). Le commentaire de `BuildLeafSheet` a été retouché après ce binaire (commentaire seul).

### 14.5 Changements du plan

| Lieu | Changement | Cause |
|---|---|---|
| en-tête | renvoi au § 14 | lot 2 |
| § 1.3 | loi des faces de la feuille ; AC-85 à AC-88 | lot 2 |
| § 7 | lot 2 fait | lot 2 |
| § 5, lot 2 | état : exécuté ; écarts (bec non aminci, D au-dessus de 0,15, captures non prises) | lot 2 |
| § 9 | ligne « 2 » ; couverture et part visible changées | mesure |
| § 14 | exécution du lot 2 | lot 2 |

Registre : AC-85 à AC-88 (`classical_orders_implementation.md` § 10.17). Dette : `debt_cgarchi.md` § 12.2, Dt-74 à Dt-78 (Dt-78 : bande approchée des feuilles D, axe incliné) ; Dt-69 résolue pour le corps des feuilles.

Décisions à soumettre à l'utilisateur : (1) seuils de murs pour les feuilles D (Dt-75) ; (2) bec non aminci ou aminci par la face extérieure au prix de +2,7 % d'arêtes vives (AC-88, Dt-77) ; (3) référence du critère de couverture du lot 3, lot 0 ou lot 2 (Dt-76).

## 15. Lot 3 – exécution (2026-12-17)

Niveaux de preuve : [V] lu dans le code, [M] mesuré (instrument nommé), [H] hypothèse. Release MSVC, `build/windows-perso`, arbre de travail du lot 2 non commité. Le lot s'applique aux trois niveaux : `DefaultLeafPlacement` ne dépend pas du niveau [V], `sculpted` reste égal à `heavy`.

### 15.1 Décisions de l'utilisateur (2026-12-17)

Transmises par le coordinateur, après un premier arrêt de l'exécution sur la règle « une garde à relâcher » :

1. **Critère révisé** : la référence est le lot 0 (0,1165) ; la cible « au moins moitié » (≤ 0,058) n'est pas atteignable sans relâcher K21, J21′/K7 et la marge de courbure (§ 15.3). **Compromis accepté : environ 0,065 en `heavy`** (−44 % contre le lot 0, −57 % contre le lot 2).
2. **J6 relâché** au minimum nécessaire (§ 15.4).
3. K21, J21′/K7 et la marge de courbure AC-8 passent **sans modification**.
4. Feuilles D sans éventail (hors lot 3) ; seuils de murs limités à F, bec non aminci (lot 2) : inchangés.
5. Borne du débord du lot P : non tranchée (§ 15.6).

Décisions du 2026-12-17 prises après l'exécution :

| Sujet | Décision | Lieux mis à jour |
|---|---|---|
| Écarts de la retombée à la pl. XXV (J18, R_S de E, J17 : corps de E raccourci, bec de E × 1,39 ; K12) | **acceptés** : écart connu à Vignole ; les bornes recentrées sur la mesure garantissent la forme retenue | § 15.2, § 15.7 ; AC-90 ; Dt-80 ; commentaires de `…_bend.cpp`, `…_sheet.cpp`, `…_ornament.cpp` |
| Écart de l'éventail à la pl. XXVI (J12′ (b) : capuchon de E 5,60 p contre 4 ± 1) | **accepté** : écart connu à Vignole | § 15.2 ; AC-91 ; Dt-81 ; commentaire de `…_sheet.cpp` |
| Compatibilité des grammaires au lot P | un paramètre n'est transmis à la grammaire que s'il diffère de son défaut | § 5 lot P, § 10 |

### 15.2 Travail

1. **Largeurs** (travail 1) : `halfWidth` F 4,85 → **6,46** p, E 5,25 → **5,63** p (AC-89). Chaque F chevauche ses deux E voisines en projection ; les jours entre voisines restent ≥ c = 0,05 p [M, `PieceGap`, K21, J21′]. Pied de F inchangé (`hStem`, `hFoot` 0,70, `footLean` 25°) : K39 et K10 (pieds sur l'astragale) verts. Les becs de E passent entre ceux de F : azimuts entrelacés (`RankTheta`, F à π/8 + kπ/4, E à kπ/4) et crêtes à 12 et 24 p [V].
2. **Bec en ombrelle** (travail 2) :
   - dessin : contour d'`olive` élargi au-delà de y = 1, u × (1 + 0,6 smootherstep (1,0 ; 1,3 ; y)), arrondi à 1e-3, crêtes r1 à r3 inchangées ; `oliveMinor` garde le contour du lot 0 par une clé `contour` dérivée (`DERIVED_KEYS` du script) (AC-91). Gabarit régénéré (`--write`, puis `--check` conforme ; deux compilations identiques à l'octet) ; `oliveMinor` identique à tous les niveaux [M] ;
   - retombée : `tipTurn` F 169,6° → **191,5°**, E 172,3° → **189°** ; `bendRadius` F 2,44 → **2,56**, E 3,23 → **3,99** (AC-90) ;
   - dôme plafonné : `LeafSpec::domeHalfWidth` = 0,625 (demi-largeur du bec du dessin) règle l'amplitude du dôme, u_d = min (u_cap, domeHalfWidth) ; sans plafond, le dôme suit u_cap = 1 et la garde de courbure refuse le bec de F (rayon 0,185 < 0,52 p) (AC-92).
3. **Interférences** (travail 3) : gardes et jours au § 15.3 ; `CheckFaceFold` sans relâchement dans le produit ; ornement et colonne valides (K9, K10 : 81 composantes, aucune auto-intersection) [M].
4. **Saillie** : la pointe reste posée par off_b sous `LeafBoundRadius − margin` (cône) [V] ; `EnvelopeExcess` ≤ 0 avec les réglages par défaut [M]. Décision 1 tenue : l'éventail vient de la largeur et de la retombée.
5. **Rampe de β au pied de F** (mesure demandée, commutateur temporaire retiré) : sur le placement du lot 2, `CoreClearance` F 0,8407 → 0,0563 dès 0,1, part visible 0,1525 → 0,1521 au mieux, murs de F hors seuil dès 0,2 (part 0,154, hauteur 0,304 p) ; sur le placement du lot 3, part visible ≈ 0,0550 inchangée, jour F–E 0,075 → 0,030 à 0,3. Aucun gain : **non retenue** [M].

Tests modifiés, avec la raison de chaque changement :

Les bornes de J18, de R_S de E (J13′), de J17, de J12′ (b) et de K12 sont recentrées sur la mesure : elles portent les écarts acceptés par l'utilisateur le 2026-12-17 (Dt-80, Dt-81) et garantissent la forme retenue, pas les cotes des planches.

- `…_bend.cpp`, `the_axis_meridian_meets_plate_XXV` : tangente finale mesurée dans [−90 ; 270[ (au-delà de 180°, `atan2` la rendait négative) ; R_S de E admis jusqu'à 3,7 p (3,64 mesuré) ; J18 décalé de l'écart admis par pose (`crestShift`, `tipShift`) : F pointe y −1,1 ; E crête x −1,8, pointe (−0,8 ; −1,8) p, tolérances 0,6 / 0,5 inchangées (AC-90, Dt-80). J13′ (150 à 200°, tangente 160 à 195°) inchangé.
- `…_bend.cpp`, `the_dome_lowers_the_cap_edges_and_stays_inside` : d_max = κ u_d hw (AC-92) au lieu de κ u_cap hw.
- `…_bend.cpp`, nouveau `the_dome_is_capped_by_the_drawn_beak` : u_d = 0,625 par défaut ; abaissement du bord à la crête proportionnel à u_d (rapport 0,5000 à u_d / 2 ; 0,8075 p pour F, 0,7037 p pour E) ; sans plafond (0) ou au-delà de u_cap (2), refus « rayon de courbure » ; domeHalfWidth négatif, NaN ou infini refusé ; à chaque niveau, le défaut est égal au `capHalfWidth` du gabarit `oliveMinor` compilé (les deux ne divergent pas en silence).
- `…_sheet.cpp` : hw des cas (6,46 / 5,63) ; J17 corps / hw rapporté au décalque 0,57 (F) et 0,82 (E) au lieu de 0,84 et 1,0 : F garde presque son corps (9,69 → 9,40 p) sur une feuille plus large, E a une feuille plus large et un corps raccourci de 13 % par la retombée (13,43 → 11,69 p ; mesures du § 15.5) ; bec / bec nominal centré sur 1,39 pour E (retombée, mesuré 1,386), 1,0 pour F (1,096), ± 0,15 inchangé ; J12′ (b) demi-largeur à la crête ≤ 1,05 hw au lieu de 0,80 (éventail : 0,995 hw, 5,60 p pour E contre 4 ± 1 p sur la pl. XXVI, écart accepté, Dt-81) ; bande de bord : au moins 8 sommets échantillonnés au lieu de plus de 10 (E Light en garde 10 : la bande, de largeur fixe en p, couvre une part de u plus petite) ; J6 (§ 15.4).
- `…_ornament.cpp` : K8 dans [0,79 ; 0,85] au lieu de [0,60 ; 0,80] (0,8032 mesuré ; le plancher rougit sur E à la largeur du lot 2, 0,7801 ; le plafond sur des feuilles au contact de leurs voisines, F 6,95 et E 6,3 p, 0,8514) ; K12, borne basse des pointes de E 26,4 → 26,3 p (26,383 Light, 26,504 Heavy : la retombée rapproche la pointe de l'axe ; écart accepté, Dt-80).
- `…_template.cpp` : comptes du gabarit `olive` (F 10 300 / 5 152 en `heavy`, E avec bande 1 880 / 942 en `light` et 10 924 / 5 464 en `heavy`, F `light` inchangé 1 800 / 902) ; `capHalfWidth` d'`olive` 1 à tous les niveaux, d'`oliveMinor` 0,625 ; la garde « plus de deux triangles » se voit par le doublon d'un triangle dont la première arête est intérieure (le triangle 0 du nouveau maillage a une arête de bord : son doublon déclenchait d'abord « parcourue deux fois dans le même sens »).
- `…_leaf_edges.cpp`, `the_leaf_edges_are_thin` : plafonds des arêtes vives de F et E recalculés sur les feuilles élargies, loi de référence (= loi sans bande, mesurée égale) : Light F 151,88 → 167,97, E 156,85 → 153,86 ; Heavy F 330,67 → 342,83, E 361,69 → 360,53 p (+1 % de marge inchangé). L'allongement de F vient de la surface, pas de la loi. Murs F et E : 0,069 à 0,072 de la face, hauteurs ≤ 0,164 p, seuils 0,15 et 0,3 p inchangés.
- `…_measures.cpp` : K60, débords de F et E (Light F +3,28 / +2,22, E +8,78 / +7,74 ; Heavy F +3,39 / +2,33, E +8,90 / +7,86 p) ; nouveau K62 `the_widened_leaves_hide_the_bell_with_open_gaps` ; références de `DISABLED_ornament_measures_by_rank`.
- Comptes et empreintes figés (une F `heavy` gagne 4 faces et 2 sommets, une E perd 32 / 16 en `light` et 92 / 46 en `heavy`) : K1 et colonne de `…_acanthus.cpp`, comptes par type de `…_reference.cpp`, colonnade (`…_colonnade.cpp`), K40 volute et hélice, K56 fleuron (préfixes et empreintes : topologie, octets, somme pondérée, boîte), lignes 21 et 22 de `…_column_grammar_references.cpp` (indices, octets, boîte ± 1,4657 / 1,4723 p, volume 66,1313 / 66,1557) et leurs comptes de sommets (`column_grammar_reference_rows.h`). Les 20 autres lignes, les 34 lignes des autres sources et le compte des −0,0 (26 et 60) sont inchangés [M].

### 15.3 Critères d'acceptation

Mesures `heavy` sauf mention ; instruments : `DISABLED_ornament_measures_by_rank`, K62, K21, J21′, K7, `the_curvature_guard_keeps_its_margin_at_any_sampling`, K9 et K10.

| Critère | Lot 0 | Lot 2 | Après | Statut |
|---|---|---|---|---|
| `VisibleBellFraction` heavy, cible révisée ≈ 0,065 | 0,1165 | 0,1525 | **0,0650** (−44 % / −57 %) | tenu, révisé [M] |
| `VisibleBellFraction` light | 0,1192 | 0,1557 | **0,0669** | [M] |
| `BellCoverage` F + E (K8) / toutes pièces | 0,7116 / 0,8801 | 0,6801 / 0,8528 | **0,8032 / 0,9491** (light 0,8032 / 0,9463) | [M] |
| `CoreClearance` F / E ≥ 0 | 0,0563 / 0,0500 | 0,8407 / 0,6750 | 0,8394 / 0,6096 (light 0,9114 / 0,6523) | tenu [M] |
| `EnvelopeExcess` F / E ≤ 0 | −0,2741 / — | −0,2741 / — | −0,2305 / −0,2844 (light −0,3164 / −0,3138) | tenu [M] |
| Jours (`PieceGap`) ≥ c | — | F 0,5156, E 0,6153, D–C 0,0587 | F–F 0,5979, F–E 0,1343, C–F 0,3153, C–E 0,2942 ; light F–E 0,2354, C–E 0,3004 ; minimum D–C 0,0587 inchangé | tenu [M] |
| K21 : tige C entre deux E, jour latéral ≥ c | vert | vert | **0,0737** (aucun nœud commun) | tenu, sans modification [M] |
| J21′ / K7 : E derrière F, marge ≥ 0,05 | 0,77 | vert | **0,109** heavy, 0,168 light | tenu, sans modification [M] |
| Marge de courbure AC-8 ≥ 0,1 p | vert | vert | **0,1178** (F), 1,032 (E) | tenu, sans modification [M] |
| J6 (relief exagéré) | — | vert | vert après relâchement (§ 15.4) | **relâché, décision de l'utilisateur** [M] |
| `CheckFaceFold`, maillage valide | — | — | K9 / K10 valides, 81 composantes | tenu [M] |
| Nombre et ordre des pièces | 60 | 60 | 60, ordre inchangé (K1) | tenu [M] |
| Faces colonne ≤ budget du § 6 | 92 880 / 343 472 | idem | **92 624 / 342 768** (−0,3 % / −0,2 %) | tenu [M] |
| Temps ornement `heavy` ≤ 30,6 ms | 20,4 ms | +6,9 % | **21,07 ms** (colonne 31,40 ≤ 47,8 ms), session aussi rapide que celle du lot 0 | tenu [M] |
| Capture « face » comparable à `02.png` | — | — | partielle (§ 15.5) | [V] captures |
| Non-régression autres colonnes, `none`, monuments | — | — | tables figées inchangées hors lignes 21 et 22 ; suite complète au § 15.5 | [M] |

Recherche du réglage [M, scripts du scratchpad, 100 tirages sur six paramètres, puis réglage retenu mesuré seul] : sous toutes les gardes existantes, le meilleur `VisibleBellFraction` est 0,0650 ; il ne casse que J6. Le meilleur sous 0,058 (0,0557, F 6,5 / 2,55 / 204°, E 5,95 / 3,8 / 193°) casse K21 (jour latéral −0,074 p), la marge AC-8 (0,027 p) et J6 ; une E plus large que 5,6 p touche la tige C au pied (h 12,4). La part visible restante vient en partie des feuilles D et du haut de E (≈ 0,05 dans h 14 à 23, |y| 6 à 10 ; Dt-79).

### 15.4 J6 relâché

J6 exagère le relief (H × 4 sur y ∈ [0,3 ; 0,8], Hb × 10) pour vérifier que le plafond bilatéral tient la borne. Sur le bec élargi, Hb × 10 replie la face intérieure (`CheckFaceFold`, y ≈ 1,41 à 1,45) : la feuille est refusée avant la borne. Relâchement le plus étroit trouvé [M] : **Hb × 10 jusqu'à y = 1,3, × 5 au-delà** (bec en éventail achevé, AC-91). Plus étroit : × 6 ou × 7 au-delà de 1,0 replient encore ; Hb × 1 au-delà de 1,0 laisse Hb sans plafond qui morde. Avec ce relâchement, le plafond mord sur H et sur Hb dans les quatre cas (H 47 / 214 / 7 / 25, Hb 4 / 52 / 1 / 18 sommets) et le débord maximal reste −0,113 à −0,191 p. Décision de l'utilisateur du 2026-12-17 (AC-93). Fragilité connue : pour E `light`, le plafond de Hb ne mord que sur un sommet ; le seuil y = 1,3 recopie la fin de la rampe de l'éventail du dessin (`data/acanthus_drawing.json`, AC-91), que le gabarit compilé ne porte pas (commentaire du test).

### 15.5 Fautes injectées, captures, suite

Chaque assertion nouvelle ou modifiée a été vue rouge sur une faute du produit, sources restaurées à l'octet (sha256 `9eaf460f…` `classical_acanthus.cpp` avant la revue, `5be5ab05…` après ses commentaires, `31a5e460…` `classical_acanthus_detail.h`, `f462fb70…` `classical_acanthus_template.cpp`) [M] :

| Faute (produit) | Rougit |
|---|---|
| plafond de H retiré (`H = Hwanted`) | J6 : débord +2,7 / +2,8 p, aucun H plafonné |
| plafond de Hb retiré | J6 : débord +0,40 à +1,32 p, Hb non plafonné pour E |
| E à la largeur du lot 2 (5,25) | K62 (part visible 0,0855 / 0,0828), K8 (0,7801 < 0,79) |
| F à 6,95 p | K62 : jours F–F 2e-4, F–E 0,029 p |
| `DomeHalfWidth` ignore le plafond | `the_dome_is_capped_by_the_drawn_beak` (refus « rayon de courbure ») |
| garde de `domeHalfWidth` retirée | `the_dome_is_capped_by_the_drawn_beak` (trois refus manquants) |
| E `tipTurn` du lot 2 (172,3°) | J18 (pointe de E à 1,19 p de la cote décalée) |
| F `tipTurn` 170° | J18 (pointe de F à 0,93 p) |
| E `hTop` 23 | K12 (pointes de E à 25,95 / 26,07 p) |
| E `bendRadius` du lot 2 (3,23) | J17 bec de E (1,097 < 1,24) et corps (0,925 > 0,92) |
| F `hTop` 14 | J17 corps de F (0,705 > 0,67) |
| `edgeTaper` 0,2 | bande de bord : 4 et 6 sommets échantillonnés (< 8) |
| arc latéral × 1,06 | J12′ (b) : 1,054 à 1,056 hw > 1,05 |
| garde « plus de deux triangles » à 3 | `every_guard_is_seen` |
| `domeHalfWidth` par défaut 0,6 | `the_dome_is_capped_by_the_drawn_beak` : égalité au `capHalfWidth` d'`oliveMinor` (0,625) aux trois niveaux, défaut ≠ 0,625, rapport des abaissements à 0,021 de 0,5 |
| F 6,95 et E 6,3 p (au contact des voisines) | K8 : 0,8514 > 0,85 (plafond) |

Mesures de J17 (sortie de `the_axis_meridian_meets_plate_XXV`, longueurs développées rapportées au nominal du dessin, réglage du lot 2 rétabli par une faute temporaire, sources restaurées à l'octet) [M] :

| Feuille | Corps lot 2 | Corps lot 3 | Bec lot 2 | Bec lot 3 |
|---|---|---|---|---|
| F | 9,69 p (0,941) | 9,40 p (0,913), −3 % | 6,19 p (0,923) | 7,39 p (1,102), × 1,19 |
| E | 13,43 p (1,304) | 11,69 p (1,135), −13 % | 8,66 p (1,293) | 12,01 p (1,792), × 1,39 |

Plafonds des arêtes vives : le contrôle de l'instrument (H annulé sur la rangée du bord de F Heavy) reste au-dessus du nouveau plafond (test vert).

Captures (même session sinaia, port 7797, `tools/capital_captures.py`, GLB de `cgarchi-cli column`, `capitalOrnaments` heavy ; avant = GLB du lot 2) : `avant_*.png` et `apres_*.png` dans le dossier `captures_lot3` du scratchpad de la session (non versionnées, décision du 2026-12-16). Constat [V] : les F et E sont nettement plus larges, leurs becs s'ouvrent en éventail et retombent ; la corbeille ne se voit plus entre les F (h 1 à 11) et beaucoup moins entre E et tiges. Écart restant à `02.png` : les feuilles restent des lames fines et ajourées à folioles en peigne, sans le volume ni la nervure centrale forte de la cible ; les têtes d'ombrelle sont des disques lisses à doigts pendants, pas des grappes festonnées ; des fentes sombres restent sous les becs et au-dessus des F, et la zone des D et du haut de E (h 14 à 23) laisse voir la corbeille. Écart à `01.png` bien plus grand : feuilles massives à cuillères creusées, volutes épaisses, recouvrement dense (lots 4 à 7).

Temps (`DISABLED_build_time_distribution`, médiane des médianes de 5 processus, binaire final) [M] : ornement `light` 10,55 ms, `heavy` 21,07 ms, `sculpted` 21,11 ms ; colonne 14,12, 31,40 et 31,40 ms. La session est aussi rapide que celle du lot 0 (ornement `heavy` 20,4 ms) : plafonds du § 6 tenus. Pas de comparaison en alternance avec le binaire du lot 2 (Dt-83).

Suite TU complète (binaire `TU.exe` du 2026-12-17 09:46, lancé depuis `tu_run` du scratchpad) : 3 765 tests, 3 753 réussis, 12 sautés (`ImportScad`, comme aux lots précédents), aucun échec, 426 s [M]. Build Release MSVC sans avertissement (builds incrémentaux). Le test temporaire d'exploration du lot (`tu_tmp_lot3_explore.cpp`) est supprimé, ainsi que tous les commutateurs temporaires du produit.

Après la revue (commentaires, test d'égalité du plafond du dôme) : binaire `TU.exe` du 2026-12-17 10:06, filtre `*acanthus*:*classical*` lancé depuis `tu_run` : 616 tests réussis, aucun échec, 238 s ; build Release MSVC sans avertissement [M]. La suite complète n'a pas été relancée : seuls des commentaires du produit ont changé, et un test.

### 15.6 Lot P : débord maximal

Constat [M, K60, arête supérieure de l'abaque construit A, en plan] : les becs dépassent déjà l'arête de l'abaque avec les réglages par défaut : lot 2 F +1,88, E +8,36 p (`heavy`) ; lot 3 F +2,33, E +7,86 p. « Débord maximal borné par l'abaque » est donc ambigu (Dt-82) : la borne est à trancher au lot P (abaque B des données, arête de A, ou marge au-delà de la saillie actuelle). **Point d'interpolation prévu**, non implémenté : constructeur de `LeafBend`, au calcul de `offB_` (le plus grand écart qui garde l'extrados sous `LeafBoundRadius − margin`) ; un futur `LeafPlacement::beakOverhang` y interpolerait entre cette saillie (0) et le débord maximal (1), la garde `EnvelopeExcess` n'étant relâchée que de la quantité demandée.

### 15.7 Changements du plan

| Lieu | Changement | Cause |
|---|---|---|
| en-tête | renvoi au § 15 | lot 3 |
| § 5, lot 3 | état : exécuté ; critère révisé ; écarts | lot 3 |
| § 5, lot P | valeur du débord maximal : constat et point d'interpolation | lot 3 |
| § 7 | lot 3 fait | lot 3 |
| § 9 | ligne « 3 » | mesure |
| § 15 | exécution du lot 3 | lot 3 |
| § 15.1 | décisions du 2026-12-17 : écarts de retombée et d'éventail acceptés ; transmission des paramètres du lot P | décision de l'utilisateur |
| § 15.2, § 15.4, § 15.5 | bornes recentrées présentées comme garanties de la forme retenue ; mesures de J17 ; fragilités de J6 ; fautes sur le plafond du dôme et sur le plafond de K8 | revue du lot 3 |

Registre : AC-89 à AC-93 (`classical_orders_implementation.md` § 10.17). Dette : `debt_cgarchi.md` § 12.3, Dt-79 à Dt-83.

Décisions à soumettre à l'utilisateur : (1) borne du débord maximal du lot P (Dt-82) ; (2) éventail des feuilles D, s'il est voulu au lot 6. Les écarts aux planches (Dt-80, Dt-81) sont acceptés (§ 15.1).

## 16. Lot P (beakOverhang) – exécution (2026-12-17)

Réglage `beakOverhang` seul ; `cornerTendrils` reste au lot 7. Conventions AC-94 à AC-97 (registre § 10.17 de `classical_orders_implementation.md`), dette Dt-84 à Dt-88 (`debt_cgarchi.md` § 12.4), Dt-82 résolue.

### 16.1 Borne : décision de l'utilisateur (2026-12-17)

Première exécution arrêtée avant toute livraison : la borne lue comme un **cylindre** passant par les cornes de l'abaque (lecture B, r ≤ 36 − c) n'était pas tenable [M, sonde temporaire du lot, retirée] : la garde de courbure (AC-8) refusait F dès s ≈ 0,60 (marge sous 0,1 p dès s = 0,40), et E, face au creux, aurait débordé de +10,44 p au-delà des plans des cornes à 1 (r 35,90). La lecture C (poses distinctes de E face au creux et face à la corne) touchait AC-46. **Décision de l'utilisateur (lecture A)** : la borne est formée par les **plans verticaux passant par les cornes** de l'abaque, max (\|x\|, \|y\|) ≤ a − c, a = demi-côté du carré des cornes lu sur les données (36 cos 45° = 25,4558 p) ; à 1, chaque rang atteint cette borne au jeu c ; interpolation linéaire entre 0 et 1 ; E, déjà au-delà au défaut, garde sa saillie ; feuilles D et autres rangs inchangés.

### 16.2 Travail

- **Saillie** (`classical_acanthus.cpp`) : `LeafPlacement::beakShift` δ avance le départ du bec (`offB_` += δ) ; la borne des feuilles de la porteuse devient `LeafBoundRadius` + δ (`LeafBend::BoundRadius`), lue par la garde du corps et par le plafond bilatéral du relief (`Free`). Les autres gardes sont inchangées. Refus : δ négatif ou non fini, δ non nul en pose explicite (D).
- **Débord** (`BeakShift`) : δ₁ résolu par la sécante sur la coque construite, contre le carré des cornes moins c, sur les huit copies du rang ; rang déjà au-delà à δ = 0 : δ₁ = 0 ; δ = s δ₁ (interpolation sur off_b, AC-95). s = 0 : rien de construit en plus.
- **Instruments** : `HornPlaneHalfSide`, `HornPlaneExcess` (`classical_acanthus_detail.h`).
- **Plomberie** (AC-97) : `ClassicalColumnSettings::beakOverhang` (float, borné), paramètre « Leaf tip overhang », JSON facultatif écrit hors de 0, schéma, `ColumnMeshParameters` (`debord_becs` seulement hors de 0), `grammar_column_orders.grammar` (`param debord_becs real 0..1 = 0`, argument de `colonne.acanthe`), refus clair d'une grammaire externe qui ne le déclare pas quand un débord est demandé, `cgarchi-cli/main.cpp` (colonnade), `cgarchi-cli/README.md`.
- **Avertissements** (AC-96) : « ecart a Vignole : debord des becs … ; sans effet sur les feuilles E, deja au-dela de ces plans », ou « Leaf tip overhang sans effet : <raison> ».

### 16.3 Mesures

`DISABLED_overhang_measures` (`test/tu_cgarchi_classical_acanthus_overhang.cpp`), binaire `TU.exe` du 2026-12-17 [M]. Écart au plan des cornes (`HornPlaneExcess`, maximum sur les huit pièces) et débord de l'arête supérieure de A (en plan), en p :

| Mesure | Heavy 0 | Heavy 0,5 | Heavy 1 | Light 0 | Light 0,5 | Light 1 |
|---|---|---|---|---|---|---|
| saillie de F δ (p) | 0 | 2,3095 | 4,6191 | 0 | 2,3706 | 4,7412 |
| off_b de F (p) | 2,0040 | 4,3136 | 6,6231 | 2,0040 | 4,3746 | 6,7452 |
| F, plan des cornes | −4,4303 | −2,2436 | **−0,0500** | −4,5481 | −2,2942 | **−0,0500** |
| F, arête A | +2,3312 | +4,5454 | +6,7616 | +2,2187 | +4,4866 | +6,7612 |
| E, plan des cornes (inchangé) | +1,0448 | +1,0448 | +1,0448 | +0,9271 | +0,9271 | +0,9271 |
| E, arête A (inchangé) | +7,8608 | +7,8608 | +7,8608 | +7,7430 | +7,7430 | +7,7430 |
| `EnvelopeExcess` F | −0,2305 | +2,0790 | +4,3886 | −0,3164 | +2,0542 | +4,4247 |
| `EnvelopeExcess` E | −0,2844 | −0,2844 | −0,2844 | −0,3138 | −0,3138 | −0,3138 |
| `CoreClearance` F | 0,8394 | 0,8439 | 0,8591 | 0,9114 | 0,9351 | 0,9735 |
| `CoreClearance` E | 0,6096 | 0,6096 | 0,6096 | 0,6523 | 0,6523 | 0,6523 |
| jour F0–F1 | 0,5979 | 1,4264 | 2,0519 | 0,5979 | 1,4478 | 2,0776 |
| jour F0–E0 (= F0–E1) | 0,1343 | 0,4273 | 0,5213 | 0,2354 | 0,4390 | 0,5590 |
| jour C0–F0 | 0,3153 | 1,3105 | 2,8723 | 0,3227 | 1,3890 | 2,9728 |
| marge de courbure F / E | 0,1178 / 1,0324 | 0,1178 / 1,0324 | 0,1178 / 1,0324 | 0,1178 / 1,0324 | 0,1178 / 1,0324 | 0,1178 / 1,0324 |
| `VisibleBellFraction` | 0,0650 | 0,0808 | 0,1039 | 0,0669 | 0,0834 | 0,1075 |
| `BellCoverage` | 0,9491 | 0,9361 | 0,9194 | 0,9463 | 0,9333 | 0,9157 |
| ornement (ms, médiane de 11, un processus, avant la revue ; après : § 16.8) | 21,12 | 36,45 | 35,52 | 10,39 | 17,80 | 18,16 |

Lecture [M] : les jours s'ouvrent (le bec de F avance en tournant autour du pied, loin de E et de C) ; la marge de courbure ne dépend pas d'off_b ; la part visible de la corbeille **remonte** de 0,0650 à 0,1039 (heavy) : le bec de F qui avance découvre la corbeille sous lui. À 0, la marge de courbure de F (0,1178 p) est celle qu'estimait la première exécution (≈ 0,117). **Temps** : hors de 0, l'ornement `heavy` passe de 21,1 à ≈ 36 ms, au-dessus du plafond de 30,6 ms du § 6 (pour le défaut, inchangé) : la sécante reconstruit la coque de F à chaque pas (Dt-88) ; mesure d'un seul processus, pas le protocole des 5 processus.

Rangs C, D, V, H et G : mêmes valeurs à 0, 0,5 et 1 (sommets identiques au bit près, test actif). G est hors du domaine d'`EnvelopeExcess` et de `CoreClearance` (Dt-71).

### 16.4 Critères d'acceptation

| Critère | Résultat |
|---|---|
| Défaut identique à l'octet | **tenu** [M, `outputs.py` du scratchpad, `cgarchi-cli` d'avant le lot contre celui du lot] : 11 sorties identiques (sha256) : colonnes et colonnades corinthiennes `light`, `heavy`, `sculpted`, colonnes ionique et toscane, temples `doric-temple/v2` à 6 et 8 colonnes, grammaire `colonne-cinq-ordres` corinthien lourd ; `beakOverhang` 0 écrit explicitement : mêmes sha256 ; tables d'empreintes figées vertes (suite) |
| F à 1 au jeu c des plans des cornes | **tenu** : −0,0500 p (Light, Heavy) |
| Toutes les gardes de F à 1 | **tenues** : marge de courbure 0,1178 p (≥ 0,1 ; inchangée, la courbure ne dépend pas d'off_b), jeu au noyau ≥ 0,84 p, jours F–F ≥ 2,05, F–E ≥ 0,52, C–F ≥ 2,87 p ; K21 et J21′ dans la suite |
| `EnvelopeExcess` relâché de la seule saillie | **tenu** : F +4,39 p pour δ₁ 4,62 p (Heavy) ; plafond du relief relevé de δ : relief du bec inchangé |
| E inchangé | **tenu** : δ₁ = 0, sommets identiques au bit près ; avertissement « sans effet sur les feuilles E » |
| Comparable à `03.png` | voir § 16.5 |

### 16.5 Captures

Même session sinaia (binaire du 2026-12-16 17:44 : il ne fait qu'afficher le GLB), port 7797, `tools/capital_captures.py`, GLB de `cgarchi-cli column` (réglages `corinthien_heavy.json`, `beakOverhang` 0 et 1) : `debord0_*.png` et `debord1_*.png` dans le dossier `captures_lotP` du scratchpad de la session (non versionnées). Constat [V] : à 1, les becs de F forment une couronne d'ombrelles horizontale à mi-hauteur de la corbeille, aussi large que celle de E, et la silhouette s'élargit au niveau de F ; la corbeille reste couverte. Par rapport à `03.png`, les becs du rang bas saillent désormais comme ceux de la cible ; restent les écarts déjà connus (lames fines, têtes d'ombrelle lisses ; lots 4 à 7).

### 16.6 Fautes injectées et suite

Chaque assertion nouvelle a été vue rouge sur une faute du produit (une faute par build ; `faults.py` du dossier `lotP` du scratchpad) ; sources restaurées et vérifiées par sha256 après chaque faute (`classical_acanthus.cpp` `f9211acf…`, `parameterized_classical.cpp` `d5a1dabf…`, `parameterized_classical_json.cpp` `6062db84…`, `shape_grammar_column.cpp` `c7f80464…`, schéma `ec453c7a…`) [M] : 29 fautes, 29 rouges.

| Faute (produit) | Rougit |
|---|---|
| plan des cornes lu au milieu de face | `the_horn_planes_…`, `the_overhang_brings_…` |
| `HornPlaneExcess` en rayon | `the_horn_planes_…` |
| cible sans le jeu c | `the_overhang_brings_…` (F à 0 au lieu de −c) |
| saillie non interpolée (δ₁ à toute valeur) | `the_overhang_brings_…` |
| rang déjà au-delà non gardé (E déplacé) | `the_overhang_brings_…` |
| off_b non avancé ; borne non relevée ; garde du corps non relevée | les quatre tests actifs du lot (refus de la garde de la borne) |
| plafond du relief non relevé | `the_bound_is_relaxed_…` (relief du bec) |
| gardes de pose (`beakShift` négatif, en pose explicite), des options, du rang, du domaine de `BeakShift` | `the_overhang_is_refused_…` |
| avertissement sur NaN ; raison « Volutes » retirée ; avertissements collés | `the_overhang_is_reported_…` |
| transmission à `AcanthusOptions` retirée | `the_parameterized_column_builds_what_the_pure_builder_builds` |
| bornage retiré | `the_settings_are_clamped_to_the_bounds_of_their_parameters` |
| borne haute du paramètre à 2 | `the_parameter_surface_…`, `the_schema_file_…` |
| JSON : défaut écrit ; borne de lecture à 2 ; garde d'écriture retirée | `beak_overhang_is_optional_and_round_trips`, tests du défaut non écrit, `the_writer_refuses_…` |
| schéma : maximum 2 | `the_schema_file_has_the_fields_and_domains_of_the_parameters` |
| grammaire : transmission inconditionnelle ; contrôle de déclaration retiré ; garde du terminal ; garde de `ColumnMeshParameters` ; terminal qui ignore `debord_becs` | `the_beak_overhang_reaches_the_grammar_only_when_requested` |

Suite TU complète (binaire `TU.exe` du 2026-12-17 10:56, lancé depuis `tu_run` du scratchpad) : 3 772 tests, 3 760 réussis, 12 sautés (`ImportScad`, comme aux lots précédents), aucun échec, 427 s [M]. Une première passe (binaire de 10:46) a montré deux tests épinglés à mettre à jour, tous deux par l'ajout du paramètre : `the_parameterized_column_follows_its_parameters` (16 paramètres au lieu de 15) et `the_catalogue_document_is_written_byte_for_byte_as_before` (« Leaf tip overhang » ajouté aux clés postérieures à la fixture gelée, 10 retraits au lieu de 8). Build Release MSVC sans avertissement (`TU`, `cgarchi-cli` ; builds incrémentaux). Copie du schéma dans `tu_run` mise à jour (sha256 égal à celui du dépôt).

### 16.7 Changements du plan

| Section | Changement | Raison |
|---|---|---|
| en-tête | lot P (`beakOverhang`) exécuté | exécution |
| § 5, lot P | borne tranchée, interpolation, E sans effet, nom du paramètre de grammaire, `MakeFloat` | décision de l'utilisateur, exécution |
| § 7 | lot P : `beakOverhang` fait | exécution |
| § 9 | mesures du lot P | exécution |
| § 16 | nouveau | exécution |

Décisions à soumettre à l'utilisateur : voir le rapport du lot (avertissement de la colonnade, Dt-85 ; MCP, Dt-86) ; tranchées le 2026-12-17 (§ 16.9).

### 16.8 Revue du lot P (code-reviewer, 2026-12-17) et corrections

Avertissement, aucun constat critique ni haut. Corrections :

| Constat | Correction | Preuve |
|---|---|---|
| M1 : grammaire qui déclare `debord_becs` sans le passer à `colonne.acanthe` : `ok`, avertissement d'écart, maillage du défaut | `ColumnDerivationContext::beakOverhangs` (valeur reçue par chaque appel de `colonne.acanthe` qui construit un ornement) ; refus après la dérivation si une valeur diffère du réglage (« … demande, mais colonne.acanthe recoit debord_becs <w> : … ») ; une grammaire sans un tel appel n'est pas refusée (Dt-89). Contrôle dynamique plutôt qu'introspection de l'arbre : il voit aussi une valeur constante passée à la place du paramètre | [M] CLI, grammaire embarquée sans l'argument, réglages `heavy` : code 0 au défaut, code 1 et ce message à 0,5 ; test `the_beak_overhang_reaches_the_grammar_only_when_requested` (non passé, valeur fixe 0,25, ionique non refusé) |
| L1 : transmission non testée hors des dyadiques | cas 0,1f : chaîne `0.10000000149011612`, relue au bit près en double ; dérivation acceptée (le contrôle M1 compare au bit près) | faute `Real` en `%g` rouge |
| L2 : relâchement uniforme en hauteur | mesure [M] : somme des H du corps (y ≤ 1) de F identique au bit près à 0 et à 1 (Heavy 1254,126070 ; Light 239,241540), comme celle du bec (208,757920 ; 33,653040) : le relâchement n'agit pas hors du bec ; écrit dans AC-95, assertion d'égalité ajoutée | faute « plafond du relief resserré de δ » rouge sur l'assertion du corps |
| L3 : constructions redondantes | `SolveBeakShift` rend la coque déjà construite (E : coque au repos ; F : dernière coque de la sécante, à 1 seulement, la saillie à 0,5 étant une autre pose) ; `BuildCorinthianOrnamentGeometry` la reprend. Pas de cache de δ₁ (décision de l'utilisateur, § 16.9) | sorties identiques au bit près : 11 sorties au défaut, 6 sorties corinthiennes à 0,5 et à 1 (sha256 égaux à ceux d'avant la correction) ; faute « coque de δ₁ reprise à 0,5 » rouge |
| L4 : contrat de `BeakShift` | exception « la sécante sort de ]0, +inf[ » et hypothèse de croissance (sécante non encadrée) dans `classical_acanthus_detail.h` ; hypothèse ajoutée à AC-95, choix de l'exécutant | lecture [V] |

Temps de l'ornement `heavy` (`DISABLED_overhang_build_time`, médiane des médianes de 5 processus de 31 appels, même session ; « sans reprise » : faute temporaire qui rétablit la reconstruction, source restaurée à l'octet) [M] :

| Débord | Avec reprise | Sans reprise |
|---|---|---|
| 0 | 21,07 [20,96 – 21,23] | 21,16 [20,97 – 21,30] |
| 0,5 | **32,98** [32,77 – 33,09] | 36,17 [35,78 – 36,37] |
| 1 | **29,88** [29,46 – 30,17] | 35,78 [35,20 – 36,18] |

À 0,5, l'ornement reste au-dessus du plafond de 30,6 ms du § 6 ; à 1, il est juste dessous (Dt-88 ; dépassement accepté par l'utilisateur, sans cache de δ₁, § 16.9).

Fautes de la revue (`review_campaign.py` du dossier `lotP` du scratchpad), sources restaurées et vérifiées par sha256 (`classical_acanthus.cpp` `94c3acc4…`, `shape_grammar_column.cpp` `2a3d626d…`) [M] : 6 fautes, 6 rouges — contrôle après dérivation retiré, valeur reçue non enregistrée, comparaison neutralisée (`the_beak_overhang_reaches_the_grammar_only_when_requested`) ; `Real` en `%g` (même test) ; plafond du relief resserré de δ (`the_bound_is_relaxed_by_the_requested_shift_only`, corps et bec) ; coque de δ₁ reprise à 0,5 (`the_overhang_brings_the_lower_leaves_to_the_horn_planes`).

Suite TU complète après la revue (binaire `TU.exe` du 2026-12-17 11:18, lancé depuis `tu_run` du scratchpad) : 3 772 tests, 3 760 réussis, 12 sautés (`ImportScad`), aucun échec, 424 s ; build Release MSVC sans avertissement (`TU`, `cgarchi-cli` de 11:19) [M].

### 16.9 Décisions de l'utilisateur après le lot P (2026-12-17)

| Sujet | Décision | Lieux mis à jour |
|---|---|---|
| Temps de l'ornement `heavy` hors de 0 (32,98 ms à 0,5, au-dessus du plafond de 30,6 ms du § 6) | **dépassement accepté** ; pas de cache de δ₁ ; le plafond du § 6 reste jugé sur le défaut | Dt-88 (écart accepté), AC-95 |
| Dt-89 (grammaire externe sans appel de `colonne.acanthe` qui construit l'ornement) | **laissée en dette** | Dt-89 |
| Corbeille visible à 0,1039 (`heavy`) avec `beakOverhang` = 1 | **acceptée** pour ce réglage facultatif ; la cible du lot 3 (≈ 0,065) porte sur le défaut | AC-95 |
| Dt-85 (avertissements de la colonnade) et Dt-86 (serveur MCP) | **laissées en dette** | Dt-85, Dt-86 |

## 17. Lot 5 – exécution (2026-12-17)

### 17.1 Étape 0 : décisions consignées

Les quatre décisions de l'utilisateur après le lot P sont au § 16.9, au registre (AC-95) et en dette (Dt-85, Dt-86, Dt-88, Dt-89, § 12.4 de `debt_cgarchi.md`).

### 17.2 Travail

| Fichier | Changement |
|---|---|
| `classical_acanthus_detail.h` | `VoluteSpec` : `rimWidth`, `rimHeight`, `channelDepth`, `rimSegments`, `channelSegments` remplacent les bourrelets et la rainure ; `eyeProjection` ; `stemRelief` ; `faceGap` ; commentaires de `DefaultVoluteSpec` et `DefaultHelixSpec` |
| `classical_acanthus_volute.cpp` | `Section` en U (listel, mur, canal en demi-sinus, mur, listel, dos), `ChannelMiddle` pour les bouchons ; `CheckSpec` : sept gardes nouvelles ; œil en saillie ; relief du listel et du canal ramené à `stemRelief` au pied, rendu par la rampe d'épaisseur ; `BuildVoluteRibbon` : jour visé de la paire (`faceGap`) atteint en glissant l'œil en y, construction refaite, refus si le jour n'est pas atteint à 1e-9 ; défauts : volutes R 27,5 / θ 40,5°, hélices k 0,42, b 1,45, x 23,0, `faceGap` c/2 ; `Sculpted` : 12 stations par quart, tige 12 + 30, canal 12, œil 48 |
| tests | voir § 17.6 ; `test/tu_tmp_lot5_explore.cpp` (balayages) créé puis supprimé, archivé dans le dossier `lot5` du scratchpad |

Valeurs et sources : registre AC-98 à AC-103. Courbe de Vignole (AC-59) inchangée : seule l'homothétie k des hélices change, à la demande du lot.

### 17.3 Captures

Même session sinaia, port 7797, `tools/capital_captures.py --launch build/windows-perso/sinaia/Release/sinaia.exe`, GLB de `cgarchi-cli column` (réglages `corinthien_heavy.json`) avant le lot (`cgarchi-cli` du 2026-12-17 11:18) et après (12:22) : `avant_*.png`, `apres_*.png` et les agrandissements `zoom_*.png` dans le dossier `captures_lot5` du scratchpad de la session (non versionnés).

Constat [V] :

- **diagonale et face** : les volutes portent des anneaux de listel brillants le long de la spirale, l'œil ressort en bouton ; les hélices sont plus grosses et se touchent sous le fleuron ;
- **contre-plongée** : les tiges des volutes montrent une arête claire de listel le long d'un fond plus sombre ; la différence avec l'avant reste faible à cette résolution ;
- **canal** : il se devine plus qu'il ne se lit à 395 × 350 par vue ; les agrandissements le montrent (Dt-95) ;
- **contre `02.png` et `03.png`** : la composition se rapproche (rubans à listel, hélices en rouleaux jointifs), mais nos volutes et hélices restent nettement plus petites. Dans `03.png`, les volutes débordent l'abaque et les hélices montent jusqu'à lui ; chez nous, le cône, la borne en plan et les relevés de Vignole l'interdisent (Dt-90, Dt-91).

### 17.4 Mesures

Instruments [M] : `DISABLED_ornament_measures_by_rank` (binaire `TU.exe` du 2026-12-17 12:32), `cgarchi-cli column` (12:22), `timing_ab5.py` du scratchpad (binaire d'avant le lot contre celui du lot, en alternance, 5 processus de 31 appels chacun, médiane des médianes, étendue entre crochets).

| Niveau | Faces de la colonne | V (faces) | H (faces) | min `CoreClearance` | max `EnvelopeExcess` | Jour V / autres | Jour H / pièces autres que les H | Jour de la paire d'H |
|---|---|---|---|---|---|---|---|---|
| light | 92 768 (92 624) | 7 232 | 7 232 (7 088) | 0,0506 p (V) | −0,0626 p (V) | 0,2921 | 0,3103 | 0,0250 |
| heavy | 343 008 (342 768) | 28 800 | 28 320 (28 080) | 0,0506 p (V) | −0,0551 p (V) | 0,2606 | 0,2751 | 0,0250 |
| sculpted | 392 800 (342 768) | 53 760 | 53 152 | 0,0506 p (V) | −0,0551 p (V) | 0,2606 | 0,2751 | 0,0250 |

`BellCoverage` et `VisibleBellFraction` inchangées (0,9463 / 0,0669 `light`, 0,9491 / 0,0650 `heavy` et `sculpted`). Jeu au noyau des H 0,0664 p (0,0710). Débord de l'abaque B / arête de A (K60) : V +2,36 / −0,17 p (+2,44 / −0,11), H +8,40 / +7,36 p (+6,29 / +5,25 ; hélices plus grosses et plus avancées, sous le plafond du cône). Portée des volutes vers la corne 31,16 p (30,76). Hélices : V 6,72 p, œil à 2,901 p de l'axe de face, raccourci vu de face 0,895, jour entre tours ≥ 0,325 p. Volutes : pied caché 0,660 (≥ 0,63), tige 0,44 p derrière le D extérieur, jour entre tours ≥ 0,216 p.

Temps (ms) :

| Niveau | Ornement avant | Ornement après | Colonne avant | Colonne après |
|---|---|---|---|---|
| light | 10,43 [10,31 – 10,47] | 10,37 [10,35 – 10,43] | 14,56 [14,27 – 14,72] | 14,35 [14,19 – 14,42] |
| heavy | 21,53 [21,42 – 21,76] | **21,80** [21,54 – 21,98] | 34,89 [34,77 – 35,15] | **34,96** [32,53 – 35,19] |
| sculpted | 21,53 [21,35 – 21,72] | 22,49 [22,05 – 22,82] | 34,98 [34,78 – 35,12] | 37,62 [37,13 – 37,99] |

### 17.5 Critères d'acceptation

| Critère | Résultat |
|---|---|
| Listel et canal lisibles (« diagonale », « contre-plongée ») | **en partie** [V] : listel lisible ; canal visible sur les agrandissements, à peine à la résolution des captures (Dt-95). Loi de la section : K64, à 5e-14 p |
| Hélices jointives, écart ≤ c | **tenu** [M] : jour de la paire 0,0250 p à tous les niveaux (K36, K66, K68) ; aucun contact réel : le jour reste > 0, la garde des jours n'est pas relâchée |
| Pas d'entrée dans le noyau ni dans l'abaque | **tenu** [M] : `CoreClearance` ≥ 0,0506 p, cône < 0, h ≤ 36 − c (K34, K35, K68), borne en plan des volutes −0,17 p |
| Volutes jusqu'à la corne coupée de l'abaque | **non atteint** (Dt-90) : portée 31,16 p, corne à 36 p ; arrêt sur ce point, aucune garde relâchée |
| Nombre et ordre des pièces (AC-46) | **tenu** : 60 pièces, mêmes rangs, mêmes types (K1, K29, `the_sculpted_level_keeps_the_heavy_pieces_and_refines_the_volutes` (renommé `the_sculpted_level_keeps_the_d_c_g_pieces_and_refines_f_e_and_the_volutes` au lot 4, phase 2)) |
| Budgets du § 6 | **tenus** : `heavy` 343 008 ≤ 410 000 ; `light` 92 768 ≤ 110 000 ; `sculpted` 392 800 ≤ 1 500 000 |
| Temps du § 6 au défaut | **tenus** : ornement `heavy` 21,80 ms ≤ 30,6 ; colonne 34,96 ms ≤ 47,8 |
| `light` reste léger | **tenu** : +144 faces (+0,16 %), temps inchangé |
| Non-régression à l'octet | **tenue** [M, `outputs5.py`, sha256] : colonnes et colonnades `none`, colonnes ionique et toscane, temples à 6 et 8 colonnes identiques ; changent, comme attendu : colonnes et colonnades corinthiennes `light`, `heavy`, `sculpted` et la grammaire `colonne-cinq-ordres` corinthien lourd (son GLB, coupé aux plis, a 4 976 sommets de moins malgré 120 sommets de maillage de plus ; cause supposée [H] : le canal en demi-sinus remplace des bourrelets à arêtes plus vives) |
| Gardes conservées | **tenues** : coques fermées et orientées (K29, K68), courbure et torsion des tiges (gardes du produit), jeu au noyau, cône, abaque, jours > 0 entre pièces voisines et ≥ c hors de la paire d'H |
| Pieds des tiges de volute près du D extérieur | **tenu** : tige 0,44 p derrière le D extérieur (`heavy`), pied caché 0,660 ; obtenu par `stemRelief` (sans lui : 0,53 < 0,63) |

### 17.6 Tests, fautes injectées et suite

Nouveaux tests : K64 (section en U), K65 (œil en saillie), K66 (paire jointive à tous les niveaux), K67 (portée des volutes), K68 (gardes de `sculpted`), dans `tu_cgarchi_classical_acanthus_volute.cpp` ; `the_sculpted_level_keeps_the_heavy_pieces_and_refines_the_volutes` (renommé `the_sculpted_level_keeps_the_d_c_g_pieces_and_refines_f_e_and_the_volutes` au lot 4, phase 2) (remplace `the_sculpted_level_builds_the_heavy_mesh`) ; K43 complété (listel, canal, `eyeProjection`, `stemRelief`, `faceGap`).

Valeurs figées mises à jour, chacune par le changement du lot : comptes de H (K1, K29, `the_counts_by_piece_kind_…`, `DISABLED_ornament_measures_by_rank`) — stations de la spirale 34 / 86 (33 / 85) par le k des hélices ; comptes de `sculpted` — V et H plus fines ; comptes de colonne et de colonnade (`tu_cgarchi_classical_colonnade.cpp`, lignes 21 et 22 de `tu_cgarchi_column_grammar_references.cpp` et `column_grammar_reference_rows.h`) — somme des précédents ; empreintes K40 des hélices et K56 du fleuron — préfixe qui contient V et H ; K60 — débords de V et H ; K30 des volutes — pose AC-100 ; K30, K39, K44 des hélices — AC-101 ; K36 des hélices — paire jointive ; K54 du fleuron — tige masquée par la paire (Dt-92) ; K33 — bord projeté dans le plan (AC-103).

Fautes injectées (une par build, `inject.py` et `inject_b.py` du dossier `lot5` du scratchpad), source `classical_acanthus_volute.cpp` restaurée et vérifiée par sha256 après chacune (`f213e2ec…`) [M] : 18 fautes, 18 rouges, plus la refaite de la dernière (F15 puis F15b, voir sous le tableau), soit 19 builds. Correctifs de revue : 3 fautes de plus, 3 rouges (ci-dessous).

| Faute (produit) | Rougit |
|---|---|
| second listel au niveau du canal ; canal sans creux | K64 |
| œil sans saillie | K65, K30 des volutes et des hélices |
| jour visé faceGap au lieu de faceGap / 2 | K36 des hélices, K66, K68 |
| œil des hélices non déplacé | K66 (garde « jour au plan de l'axe de face non atteint ») |
| gardes retirées : `rimWidth`, `stemRelief`, `faceGap`, canal, `eyeProjection`, parité du canal, échantillonnage du listel | K43 (une faute chacune) |
| `stemRelief` 1 | K39 des volutes (pied caché 0,579) |
| volute à R 27,45 | K67 |
| hélices k 0,40 | K30 des hélices (œil à 2,788 p) |
| `sculpted` échantillonné comme `heavy` | `the_sculpted_level_keeps_…` |
| hélices à h 31,0 | K54 |
| jour de la paire 1,2 c à `sculpted` (hélices) | K66, K68 |

Une première version de la dernière faute, posée dans `DefaultVoluteSpec`, déplaçait les volutes et non les hélices : elle a rougi par la garde de courbure, pas par l'assertion visée ; refaite dans `DefaultHelixSpec`. K33 (bord projeté) n'a pas de faute dédiée : l'instrument est celui du lot A7, restreint au plan.

Correctifs de la revue du lot 5 (verdict WARNING) : documentation de `sculpted` (AC-102) dans `classical_acanthus.h`, `parameterized_classical.h`, le schéma, le README du CLI et trois tests ; `EXPECT_GT` rétabli pour `sculpted` dans `the_corinthian_ornament_is_built_only_when_volutes_and_detail_allow` ; garde `rimHeight > 0` ; écart `reached − target` affiché dans le refus du jour non atteint ; test direct de ce refus (pied de tige à 4° de l'axe, `faceGap` 2 p) ; plafond de K54 (≤ 6 sommets masqués par la paire en `light`, ≤ 70 en `heavy`, mesurés 4 et 58, h 28,70 à 31,83 en `heavy`) ; aucune valeur par défaut ni géométrie changée. Fautes (`inject_c.py`, source `33cb6d25…` restaurée et vérifiée) : paire d'hélices croisée de 0,4 p → K54 (12 > 6, 103 > 70) ; garde `rimHeight > 0` retirée → K43 ; refus du jour non atteint retiré → K43 des hélices.

Suite TU complète (binaire `TU.exe` du 2026-12-17 12:22, lancé depuis `tu_run`) : 3 777 tests, 3 765 réussis, 12 sautés (`ImportScad`), aucun échec, 441 s [M]. Après les correctifs de revue (binaire de 12:49) : `*acanthus*:*classical*:*grammar*` 880 réussis ; suite complète 3 777 tests, 3 765 réussis, 12 sautés, aucun échec, 426 s ; sorties de `outputs5.py` identiques à l'octet à celles d'avant les correctifs (`cgarchi-cli` de 12:50) [M]. Build Release MSVC sans avertissement (`TU`, `cgarchi-cli`).

### 17.7 Changements du plan

| Section | Changement | Raison |
|---|---|---|
| en-tête | lot 5 exécuté | exécution |
| § 5, lot 5 | état | exécution |
| § 6 | `sculpted` diverge : première mesure | exécution (Dt-94) |
| § 7 | lot 5 fait | exécution |
| § 9 | mesures du lot 5 | exécution |
| § 17 | nouveau | exécution |

Décisions à soumettre à l'utilisateur :

1. **Corne de l'abaque (Dt-90)** : garder la portée de 31,16 p, ou ouvrir l'une des trois voies (cône relâché sous l'abaque, plan des volutes tourné vers la diagonale contre Q6′, corne coupée puis visée).
2. **Hélices contre la pl. XXVI (Dt-91)** : quel relevé cède, sous la contrainte « jointives » ; marges actuelles de 0,001 p (œil) et 0,005 (raccourci).
3. **Tige du fleuron masquée par la paire d'hélices (Dt-92)** : à traiter au lot 7, ou à accepter.
4. **Pose des volutes (Dt-93)** : R 27,5 / ∓ 4,5° au lieu de la pose C1 (AC-81).
5. **`sculpted`** : plafond de temps à fixer (Dt-94) ; AC-84 (`sculpted` = `heavy`) cesse de valoir pour V et H (AC-102).
6. **Hélices jointives par défaut, contre le § 2** (écart de rendu = paramètre désactivé par défaut), **ou réglage désactivé par défaut comme `beakOverhang`** (Dt-91). Le débord des hélices hors de l'abaque s'élargit (+8,40 p contre B, +7,36 p contre l'arête de A ; AC-2 du lot 5).
7. **Valeurs choisies par l'exécutant** (section en U, saillie de l'œil, c/2, échantillonnage de `sculpted`) : à valider sur les captures (Dt-96).

Tranchées par décision de l'utilisateur (2026-12-17), exécution au § 20 :

- **décisions 2 et 6** : le défaut redevient fidèle à Vignole (jour de la paire 2,2 ± 0,6 p ; V ≤ 6,75 ; œil à 2,9 à 3,5 p de l'axe ; raccourci ≤ 0,9) ; les hélices jointives passent par un réglage désactivé par défaut, sur le modèle de `beakOverhang` (`jointHelices`, AC-111) ; réglage activé, géométrie du lot 5 (c/2). Mesuré au défaut : jour 2,120 p, V 5,76, œil 3,450, raccourci 0,861 (Dt-91 soldée en partie, Dt-92 soldée au défaut) ;
- c/2 gardé pour le réglage activé (géométrie du lot 5 demandée par la décision ; Dt-96 soldée pour c/2). Section en U, œil en saillie et `sculpted` plus fin gardés au défaut : consigne de l'orchestrateur (2026-12-17), non validée par l'utilisateur ; la **décision 7** reste ouverte, à soumettre.

Restent ouvertes : décisions 1, 3 (soldée au défaut par la décision 2), 4, 5 et 7. Suite : décision 5 tranchée au § 21.18 ; décisions 1, 4 et 7 tranchées par l'utilisateur le 2026-12-18 (§ 23).

## 18. Lot 6 – exécution (2026-12-17)

### 18.1 Contexte

Exécuté sur l'arbre de travail du lot 5, dont les décisions restent ouvertes (§ 17.7 : hélices jointives et `faceGap` c/2, décisions 2 et 6 ; pose des volutes R 27,5 / ∓ 4,5°, Dt-93). Les feuilles D sont posées par rapport aux tiges réelles : leurs cotes se lisent sur `stemTheta`, `stemFoot` et `stemBend` de `DefaultHelixSpec` et `DefaultVoluteSpec`, que ni `faceGap` ni la pose de l'œil ne changent. Restent absolus : les rayons des centres des becs (19,32 et 20,8 p) et la portion de tige au-dessus de `stemBend`, qui suit l'œil (Dt-100).

### 18.2 Travail

| Fichier | Changement |
|---|---|
| `classical_acanthus_detail.h` | `CauliculusSpec` : `footRadius`, `mouthRadius`, `flare`, `shaftRings` (cornet, AC-104) ; `VoluteSpec` : `stemEdgeBand`, `stemEdgeThickness` (AC-105) ; `LeafPlacement::holdRadius` ; `MinorLeafDesign`, `DefaultMinorLeafDesign`, `MinorLeafPlacement` (AC-106) ; commentaires de `DefaultCauliculusSpec`, `CauliculusRadius`, `CauliculusRings`, `DefaultVoluteSpec`, `DefaultMinorLeafPlacement` |
| `classical_acanthus.cpp` | cornet dans `CauliculusRadius`, `CauliculusRings`, `BuildCauliculusSheet` et ses gardes ; `DefaultCauliculusSpec` ; `LeafBend` : coudes du corps tenu de rayon `holdRadius` et d'angle φ, deux gardes ; `DefaultMinorLeafPlacement` découpé en `DefaultMinorLeafDesign` (cotes) et `MinorLeafPlacement` (pose ; sorties identiques à l'octet avant le changement des cotes [M]) ; point fixe du pied par la sécante, jour visé c + `footGap` |
| `classical_acanthus_volute.cpp` | `Section` : bande de bord (points du dos à e des bords, coins à z_e) ; poids de bord par station (1 à plat, smootherstep vers 0 sur l'Hermite, 0 sur la spirale) ; bouchons en éventail pour la bande ; garde ; `DefaultVoluteSpec` : `stemEdgeBand` 0,35, `stemLift` 0,03 |
| tests | § 18.6 ; `test/tu_tmp_lot6_explore.cpp` (balayages des cotes des D, carte de la naissance, auto-intersections) créé puis supprimé, archivé dans le dossier `lot6` du scratchpad |

Travail 4 du lot (éventail des D) : non fait, l'enveloppement est obtenu par la pose seule (Dt-102). Travail 5 (seuils de murs des D) : mesuré, § 18.4.

### 18.3 Captures

Même session sinaia, port 7797, `tools/capital_captures.py --launch build/windows-perso/sinaia/Release/sinaia.exe` (sinaia du 2026-12-16 17:44, simple visionneuse de GLB), GLB de `cgarchi-cli column` (réglages `corinthien_heavy.json` du scratchpad) avant le lot (`cgarchi-cli` copié au début du lot, 343 008 faces) et après (354 976 faces) : `avant_*.png`, `apres_*.png` et les agrandissements `zoom_face.png`, `zoom_face_centre.png`, `zoom_diagonale.png`, `zoom_contre_plongee.png` dans le dossier `captures_lot6` du scratchpad de la session (non versionnés).

Constat [V] :

- **face** (acceptation) : avant, les tiges des volutes sortent nues d'entre les E et montent en rubans clairs jusqu'à l'enroulement ; après, leur naissance est couverte : une feuille D sombre monte le long de chaque tige et finit en bec enroulé, clair, juste sous le départ de l'arc de la volute. Entre les deux hélices, la bande perlée (départ de la spirale des hélices, listel vu de dessus) reste visible avant comme après ; la tige de l'hélice est cachée (K70 : 0,95). **Naissance des volutes couverte sur la capture « face » : tenu**.
- **diagonale** : même lecture ; les becs des D extérieurs forment de petites crosses sous les volutes d'angle ; les D se lisent comme des gaines minces, sans le volume des calices de `02.png`.
- **contre-plongée** : le cornet se distingue à peine (il est presque entièrement derrière les E et les D) ; les D, plus hautes, montent jusque sous les volutes et masquent la corbeille entre les tiges.
- **contre `01.png` à `03.png`** : la composition se rapproche (tige qui sort d'un calice, bec sous l'enroulement), mais les calices de référence sont larges, en volume et festonnés, et le cornet de `02.png` est un fût cannelé bien visible ; chez nous, la D reste une feuille fine à cinq lobes (gabarit `OliveMinor`) et le cornet est caché. Le volume des feuilles relève du lot 4.

### 18.4 Mesures

Instruments [M] : `DISABLED_ornament_measures_by_rank` et tests actifs (binaire `TU.exe` du 2026-12-17 14:53), `cgarchi-cli column` (14:48), `timing_ab6.py` du scratchpad (binaire d'avant le lot contre celui du lot, en alternance, 5 processus de 31 appels chacun, médiane des médianes, étendue entre crochets).

| Niveau | Faces de la colonne | C (faces) | V (faces) | H (faces) | min `CoreClearance` | max `EnvelopeExcess` | Couverture / part visible | Jour minimal des représentantes |
|---|---|---|---|---|---|---|---|---|
| light | 96 992 (92 768) | 6 912 (5 760) | 8 768 (7 232) | 8 768 (7 232) | 0,0632 p (H) | −0,0626 p (V) | 0,9495 / 0,0670 | 0,0894 (D, V) ; paire d'H 0,0250 |
| heavy | 354 976 (343 008) | 29 184 (24 576) | 32 512 (28 800) | 31 968 (28 320) | 0,0632 p (H) | −0,0551 p (V) | 0,9495 / 0,0649 | 0,0703 (D, V) ; paire d'H 0,0250 |
| sculpted | 408 352 (392 800) | 29 184 | 59 264 (53 760) | 58 592 (53 152) | 0,0632 p (H) | −0,0551 p (V) | 0,9495 / 0,0649 | 0,0700 (D, V) ; paire d'H 0,0250 |

D inchangées en faces (20 800 / 47 936). Feuilles D (Light ; Heavy entre parenthèses quand il diffère) : naissance cachée vue de face, tige de volute **1,000**, tige d'hélice **0,950** (0,948) (K70 ; avant 0,012 et 0,317 / 0,348) ; apex D i. à 10,0° de la tige de caulicole, D e. à 1,0° ; D i. à 4,86° de l'axe de face, D e. à 8,12° de la corne ; D derrière E +1,131 (+1,049) p ; jour D / tige 0,161 (0,124), D / D 0,275 p ; tige de l'hélice derrière le D i. 0,534 (0,469) p (K36 restreint à la tige) ; jeu au noyau des D 0,556 (0,551), cône −7,58 p ; garde de courbure +0,126 / +0,156 p ; débord de l'abaque B / arête de A des D +3,28 / +2,08 p (+1,68 / +0,63 ; K60). Caulicoles : pied 0,831 (0,850), gorge 1,2, Ø du fût au milieu 1,88 (1,97), lèvre 1,549 ; jour latéral C / E 0,1475 p (0,0737). Tiges : mur de bord à plat 0,150 (V) et 0,1445 p (H), ≥ 1,03 / 1,48 sur la spirale (K69).

Seuils de murs des D (travail 5 ; `the_leaf_edges_are_thin`) : aire des murs / face extérieure D i. **0,0920** (Light) / **0,0905** (Heavy), D e. **0,1184** / **0,1161** (0,179 / 0,176 au lot 2, Dt-75) ; hauteur moyenne 0,121 à 0,142 p. Toutes sous 0,15 : **on peut descendre sous 0,15**. Fait : plafond du D e. 0,18 → 0,15 (celui de F et E) ; gardé : D i. 0,11 (proposé à 0,15 pour l'unifier, Dt-102). Longueurs de référence des arêtes vives (loi sans bande, `edgeTaper` = 0) remesurées sur la nouvelle pose : Light D i. 67,46 (67,84), D e. 98,37 (131,85) ; Heavy D i. 100,56 (99,59), D e. 131,24 (157,17) ; la loi en vigueur leur reste égale. Ce n'est pas un relâchement : la référence suit la pose, le critère (≤ référence + 1 %) est inchangé.

Temps (ms) :

| Niveau | Ornement avant | Ornement après | Colonne avant | Colonne après |
|---|---|---|---|---|
| light | 10,59 [10,48 – 11,13] | 10,60 [10,58 – 10,64] | 14,27 [14,09 – 14,52] | 14,30 [14,24 – 14,41] |
| heavy | 21,17 [21,00 – 21,64] | **21,30** [21,19 – 21,37] | 31,80 [31,58 – 32,29] | **31,99** [31,93 – 32,30] |
| sculpted | 21,95 [21,87 – 22,04] | 22,02 [21,97 – 22,35] | 34,01 [33,84 – 34,44] | 34,84 [34,28 – 36,27] |

### 18.5 Critères d'acceptation

| Critère | Résultat |
|---|---|
| Naissance des volutes couverte sur la capture « face » | **tenu** [V, § 18.3] ; [M] 1,000 (volute), 0,950 / 0,948 (hélice) des cellules de la tige cachées vue de face (K70) ; après la revue, 1,000 et 0,969 / 0,968 (§ 18.8) |
| Cornet (rayon croissant vers le haut, lèvre au sommet) | **tenu** [M] : 0,85 → 1,2, rayon croissant d'anneau en anneau (K25) ; à peine visible aux captures [V] |
| Tiges de volute sans marches aux bords | **partiel** [M] : mur de bord 0,150 / 0,1445 p, puis chanfrein jusqu'au dos ; à la livraison, la bande était bornée à rimWidth / 2 (0,14 p, pente 81 à 86°, paramètre inerte) ; après la revue, chanfrein de 0,35 p mais pente 72,4 / 76,1°, face latérale 1,25 / 1,56 p de haut (K69, § 18.8, Dt-103) ; non jugé à l'œil : les tiges sont cachées par les D |
| D : 16 pièces, même ordre (AC-46) | **tenu** : 60 pièces, mêmes rangs, mêmes types (K1, K29, `the_counts_by_piece_kind_…`) |
| Gardes (`CoreClearance` ≥ 0, `EnvelopeExcess` ≤ 0, `CheckFaceFold`, marge de courbure ≥ 0,1, K21, jours ≥ c hors paire d'H ; J21′/K7 ne porte que sur E derrière F, que le lot ne touche pas) | **tenues** [M] : aucune garde du produit relâchée ; une assertion de test l'est, en attente de décision : l'ordre radial « hélice derrière le D intérieur » de K36, restreint à la tige (Dt-101), le jour H / D intérieur restant gardé ≥ c (0,432 / 0,427 p) ; `the_ornament_is_a_sound_mesh`, `the_column_and_its_leaves_are_a_sound_mesh`, K21 (avec D / D ajouté), PieceGap des mesures |
| Budgets du § 6 | **tenus** : `light` 96 992 ≤ 110 000 ; `heavy` 354 976 ≤ 410 000 ; `sculpted` 408 352 ≤ 1 500 000 |
| Temps du § 6 au défaut | **tenus** : ornement `heavy` 21,30 ms ≤ 30,6 ; colonne 31,99 ms ≤ 47,8 |
| Non-régression à l'octet | **tenue** [M, `outputs6.py`, sha256] : colonnes et colonnades `none`, colonnes ionique et toscane, temples à 6 et 8 colonnes identiques ; changent, comme attendu : colonnes et colonnades corinthiennes `light`, `heavy`, `sculpted` et la grammaire `colonne-cinq-ordres` corinthien lourd |
| K62 (part visible de la corbeille ≤ 0,068) | **tenu** de peu [M] : 0,0670 (Light), 0,0649 (Heavy) ; obtenu par `footGap` −1,0 (sans lui 0,082, Dt-100) |

### 18.6 Tests, fautes injectées et suite

Nouveaux tests : K69 `the_stem_edges_are_low_walls` (`…_volute.cpp`), K70 `the_stem_births_hide_behind_the_minor_leaves_in_the_face_view` (`…_minor_ornament.cpp`), `the_held_body_turns_on_two_tangent_elbows_of_its_radius` (`…_minor.cpp`) ; assertions ajoutées : K21 jour D / D ≥ c ; K25 pied du cornet et rayon croissant ; gardes du cornet, de `shaftRings` et des coudes ; `CauliculusRadius` en cornet et en cylindre. K16 renommé `the_minor_leaves_stand_on_the_azimuths_of_the_stems_they_wrap` (apex rapportés aux tiges).

Valeurs figées mises à jour, chacune par un changement du lot : comptes de C (K15, AC-104 : anneaux du fût), de V et H (K29, `the_counts_by_piece_kind_…`, `the_ornament_is_one_mesh_tiled_by_its_pieces`, AC-105 : deux points de section de plus), de l'ornement, de la colonne et de la colonnade (`tu_cgarchi_classical_colonnade.cpp`, lignes 21 et 22 de `tu_cgarchi_column_grammar_references.cpp` et `column_grammar_reference_rows.h` : sommes des précédents ; empreintes des lignes 21 et 22) ; empreintes K40 des volutes et des hélices et K56 du fleuron (préfixe qui contient C, D, V et H) ; K60 des D (pose AC-106) ; K25 gorge 1,0 → 1,2 (embouchure) ; cotes des D (`the_minor_leaves_meet_the_plate_dimensions` : apex, crête, rayon figés sur la pose AC-106 à ± 0,05 p, Dt-97) ; pose (`the_pose_follows_the_stem_and_the_side` : D e. penché vers sa tige de volute, corps tenu 23,4, coudes 1,4) ; section en U (indices du dos, nq = 2 r + ch + 7) ; plafonds de `the_leaf_edges_are_thin` (§ 18.4) ; références de `DISABLED_ornament_measures_by_rank` (comptes, couverture 0,9495, part visible 0,0670 / 0,0649, débord des D 3,28). K36 des hélices : la garde « tige derrière le D intérieur » ne porte plus que sur la tige (la spirale passe devant le bec, Dt-101).

Fautes injectées (une par build, `faults.sh` et `subst.py` du dossier `lot6` du scratchpad ; filtre `*acanthus*:*Acanthus*`), source restaurée depuis la copie finale et vérifiée par sha256 après chacune (`classical_acanthus.cpp` `7cd90eb2…`, `classical_acanthus_volute.cpp` `83508365…`) [M] : 11 fautes, 11 rouges.

| Faute (produit) | Rougit (assertions du lot) |
|---|---|
| F1 `mouthRadius` 0 (cylindre) | K25 (pied, gorge), gardes du cornet ; empreintes K40 et K56 |
| F2 `stemEdgeBand` 0 | K69, section en U, comptes V et H |
| F3 poids de bord 1 partout (spirale comprise) | K69 (spirale), section en U, œil en saillie |
| F4 D e. hw 2,3 → 1,2 | K70, K21, pose, murs des D, K60, K62, maillage sain de l'ornement et de la colonne |
| F5 second coude du corps tenu rompu (0,9 R) | coudes tangents, murs des D |
| F6 `footGap` −1,0 → −3,0 | K21 (jour D / D 0,0001 p), K70 (volute 0,872), pose, murs des D, K60, K62, maillage sain |
| F7 garde `shaftRings` ≥ 0 retirée | gardes des caulicoles |
| F8 garde « coudes jusqu'à h » retirée | gardes de la pose |
| F9 garde footRadius ≤ mouthRadius retirée | gardes des caulicoles |
| F10 apex du D i. 0,5° → 3,0° en deçà de la tige | K16, cotes des D, K70, K21, pose, K62, maillage sain |
| F11 fût du cornet décroissant | K25 (rayon croissant, pied, gorge), C derrière F, valeurs de `CauliculusRadius` |

Suite TU complète (binaire `TU.exe` du 2026-12-17 14:56, lancé depuis `tu_run`) : 3 780 tests, 3 768 réussis, 12 sautés (`ImportScad`), aucun échec, 483 s [M]. Build Release MSVC sans avertissement (`TU`, `cgarchi-cli`).

### 18.7 Changements du plan

| Section | Changement | Raison |
|---|---|---|
| en-tête | lot 6 exécuté | exécution |
| § 5, lot 6 | état | exécution |
| § 7 | lot 6 fait | exécution |
| § 9 | mesures du lot 6 | exécution |
| § 18 | nouveau | exécution |

Décisions à soumettre à l'utilisateur :

1. **D enveloppantes et cornet par défaut, contre le § 2** (Dt-97, Dt-98) : garder par défaut, ou passer par un réglage désactivé par défaut qui rend la pose et le tube du lot 5.
2. **Contour du D extérieur au-delà du plan de sa tige** (`footGap` −1,0, Dt-100) : sans lui, K62 échoue (0,082) ; la séparation D i. / D e. n'est plus que mesurée (0,275 p).
3. **K36 des hélices restreint à la tige** (Dt-101) : la spirale passe devant le bec du D intérieur.
4. **Valeurs de l'exécutant** (cornet, bande de bord, `stemLift` des volutes, cotes des D, seuils de K69 et K70) : à valider sur les captures (Dt-99).
5. **Éventail des D** (décision 2 du § 15.7) : non fait (Dt-102) ; et plafond de murs du D intérieur à 0,15.
6. **Dépendance au lot 5** : si les décisions 2, 4 ou 6 du § 17.7 changent la pose de l'œil, les rayons 19,32 et 20,8 et la portion de tige au-dessus de `stemBend` sont à revoir (Dt-100).

Tranchée par décision de l'utilisateur (2026-12-17), exécution au § 20 :

- **décision 1** : D enveloppantes et cornet gardés par défaut ; l'écart au § 2 est accepté (Dt-97, Dt-98, AC-104, AC-106).
- **décision 3** (K36 restreint à la tige) : au défaut, l'hélice entière repasse derrière le D intérieur (0,786 / 0,783 p) et K36 l'exige de nouveau ; la restriction ne vaut plus que réglage activé (Dt-101).
- **décision 6** : l'œil change au défaut (y 3,45 au lieu de 2,901) ; le bec du D intérieur est rapporté à la tige à plat (même point au bit près dans les deux états, AC-111) ; le bec du D extérieur garde son rayon absolu 20,8 : K21, K36, K70 et PieceGap tenus dans les deux états [M] (Dt-100 reste ouverte pour une pose d'œil future).

Restent ouvertes : décisions 2, 4, 5 et 7. Suite : décisions 2, 4 et 5 tranchées par l'utilisateur le 2026-12-18 (§ 23).

### 18.8 Revue du lot 6 (code-reviewer, 2026-12-17) et corrections

Verdict WARNING. Vérifié par la revue : jour H / D intérieur 0,432 / 0,427 p, toujours gardé ≥ c ; pas d'auto-intersection (K9) ; références d'arêtes des D égales à la loi sans bande ; chiffres du § 18.4 concordants.

| Constat | Correction |
|---|---|
| M1 : `stemEdgeBand` inerte (e = min (bande / w, rimWidth / 2), la borne l'emporte partout : bande effective 0,1 w, chanfrein de 0,9 à 1,5 p de haut à 78-86°) ; K69 tautologique (il mesurait le seul mur listel – coin) | bouchons triangulés autrement (listels en éventail depuis les coins (0, z_e) et (1, z_e), canal depuis les points du dos), valables pour toute part e dans ]0, 1/2[ ; e = `stemEdgeBand` / w₀, la même à chaque station ; garde « bande de bord : … >= la demi-largeur de la tige » ; K69 mesure la course du chanfrein le long du dos (= `stemEdgeBand`), sa pente (≤ 77°) et imprime la hauteur de la face latérale. **Résultat : bande réelle, marches adoucies seulement** (pente 72,4° volute, 76,1° hélice ; face latérale 1,25 / 1,56 p) : une face latérale basse demande un chanfrein plus large que la demi-largeur ou une tige plus mince à plat (Dt-103, décision 7) |
| M2 : K36 restreint présenté comme conséquence | source « choix de l'exécutant, non validé par l'utilisateur » (AC-107) ; seul l'ordre radial est relâché, le jour H / D intérieur reste gardé ≥ c (Dt-101) ; § 12.6 de la dette et § 18.5 : aucune garde du produit relâchée, une assertion de test l'est ; J21′/K7 précisé (E derrière F) |
| M3 : commentaires et assertions du cylindre | `CauliculusSpec` et ses membres (`radius`, `fluteFade`, `lowerCordBottom`, `gorge`, `lowerCordRadius`), `BuildCauliculusSheet` (w (h)), `classical_acanthus.h` (cornet), `DefaultMinorLeafDesign` (jour D / D mesuré par `PieceDistance` dans K21) ; K25 : « cordon bas » et « bas de la bague » retirés (ils passaient par coïncidence), remplacés par le haut du cornet figé au dernier anneau sous la gorge et le pied figé (0,85 − 0,15 g (π/12) en Light, 0,85 en Heavy, à 1e-4) ; gorge à 1e-4 ; le schéma, le README de `cgarchi-cli` et `parameterized_classical.h` ne décrivent pas le caulicole (vérifié) |
| Point 5 : bec du D intérieur à 19,32 en dur | `DefaultMinorLeafDesign (env, side)` : centre à noyau (h_b) + (c + b/2 + stemLift + 3,015), h_b = 26,0 sous le stemBend de H ; noyau 15,5 exact à h 26,0, somme égale au double près à 19,32 : poses identiques [M]. Le D extérieur (20,8, sur l'Hermite) reste en dette (Dt-100 : seul lui dépend de l'œil) |
| LOW | cache des poses : `holdRadius` et `beakShift` comparés ; gardes « holdRadius fini et >= 0 » et « écart off_b − footOffset <= 0 » (avant l'arc cosinus), cas ajoutés au test des gardes ; le test du point fixe exige au plus 6 pas ; refus préfixés « MinorLeafPlacement : » ; seuils K70 0,99 / 0,94, coudes 5e-3 rad ; registre : `DISABLED_d_sweep` de `tu_tmp_lot6_explore.cpp`, renvoi au § 18.6 |

Mesures après la revue [M] (binaire `TU.exe` du 2026-12-17 15:46, `cgarchi-cli` 15:47) : faces inchangées (96 992 / 354 976 / 408 352 ; comptes de V et H inchangés, seuls les triangles des bouchons et la place des points du dos changent) ; naissance cachée vue de face : volute 1,000, hélice **0,969** (Light) / **0,968** (Heavy) ; jeu au noyau V 0,0688, H **0,0587 p** (minimum de l'ornement ; 0,0749 / 0,0632 avant la revue : les points du dos plus éloignés des bords, au milieu de la corde, sont plus près du noyau) ; couverture, part visible, `EnvelopeExcess` et jours inchangés. Temps, binaire d'avant le lot contre celui de la revue, en alternance, 5 processus (`timing_ab6.py`) : ornement `heavy` 21,20 → **21,22 ms**, colonne 31,55 → **32,03 ms** ; `light` 10,54 → 10,59 et 14,05 → 14,28 ; `sculpted` 21,92 → 22,09 et 33,77 → 34,73 : budgets du § 6 tenus.

Captures v2 (même protocole, port 7797, `avant_v2_*.png`, `apres_v2_*.png`, `zoom_v2_face.png`, `zoom_v2_diagonale.png`, `zoom_v2_face_centre_v1_v2.png` dans `captures_lot6`) [V] : l'avant / après de la vue de face est celui du § 18.3 ; entre la livraison et la revue, aucune différence visible : les bords des tiges sont cachés par les D.

Non-régression [M, `outputs6.py`, sha256] : colonnes et colonnades `none`, ionique, toscan, temples à 6 et 8 colonnes identiques à ceux d'avant le lot ; corinthiens différents, comme attendu. Valeurs figées remises à jour par la triangulation des bouchons : empreintes K40 (volutes, hélices) et K56 (fleuron), lignes 21 et 22 de la matrice des colonnes (indices de faces, octets des sommets, volume 66,139195 / 66,161616) ; indice du bord intérieur des tests de contour (dernier point de la face vue, quatre points de dos).

Fautes injectées après la revue (`faults.sh`, source restaurée et vérifiée par sha256 : `classical_acanthus.cpp` `a76971db…`, `classical_acanthus_volute.cpp` `309ba198…`, `classical_acanthus_detail.h` `12508c77…`) : 8 fautes, 8 rouges.

| Faute | Rougit |
|---|---|
| G1 part bornée à rimWidth / 2 (version livrée) | K69 (course 0,14 ≠ 0,35, pente), gardes des volutes |
| G2 garde de la demi-largeur retirée | gardes des volutes |
| G3 garde `holdRadius` retirée | gardes de la pose |
| G4 garde de l'écart off_b − footOffset retirée | gardes de la pose |
| G5 évasement 1,6 | K25 (haut du cornet) |
| G6 écart du bec du D intérieur 3,1 | cotes des D |
| G7 point fixe sans sécante | test du point fixe (31 et 50 pas) |
| G8 flèche des cannelures 0,17 | K25 (pied) |

Tests après la revue : `*acanthus*:*classical*:*grammar*` 883 réussis, sur le binaire qui précède l'ajout de trois cas de la bande au test des gardes des volutes (21 tests des volutes réussis ensuite) ; suite complète (binaire de 15:46, lancée depuis `tu_run`) : 3 780 tests, 3 768 réussis, 12 sautés (`ImportScad`), aucun échec, 433 s [M] ; build Release MSVC sans avertissement (`TU`, `cgarchi-cli`).

Décision à soumettre en plus de celles du § 18.7 :

7. **Bords des tiges** (Dt-103) : accepter les marches adoucies (bords cachés par les D au défaut), ou amincir la tige à plat.

## 19. Lot 7 et lot P (`cornerTendrils`) – exécution (2026-12-17)

### 19.1 Contexte

Exécuté sur l'arbre de travail du lot 6, dont les décisions restent ouvertes (§ 18.7, § 18.8). Le fleuron est posé par rapport au tour réel (haut du chapiteau, rangées du maillage) et à son propre contour ; il ne dépend ni de `faceGap` ni de la pose de l'œil des hélices (décisions 2 et 6 du § 17.7), ce que vérifie un test aux deux jours de la paire (c/2 et 2,12 p). La vrille ne lit que le tour, la corne de B et le bas de B.

### 19.2 Travail

| Fichier | Changement |
|---|---|
| `classical_acanthus_detail.h` | `FleuronSpec` : 5 pétales, `tipRadius` 4,15, `front` 21,4, `buttonRise` 0,65, `petalBulge`, `petalHollow`, `grooveWidth`, `tipFall`, `crownLift` (0 : haut à haut du chapiteau − c) ; échantillonnage 12 × 6 / 24 × 12 ; doc de `BuildFleuron` (axes des pétales, pose dérivée, relief, refus) ; `EnvelopeExcess` : −∞ pour la vrille ; section « Vrille sous la corne » : `kTendrils`, `TendrilSpec`, `DefaultTendrilSpec`, `TendrilPiece`, `BuildTendril` |
| `classical_acanthus_fleuron.cpp` | `PetalRelief` (bombement, nervure, retombée), `ContourSample` (pétale vers le bas) ; `BuildFleuron` : centre tel que le plus haut sommet soit à `tour.top` − c + `crownLift`, dos borné en bas au haut du tour ; gardes « petals >= 4 » (remplace « petals pair »), `grooveWidth`, `crownOverhang` |
| `classical_acanthus_volute.cpp` | `BuildTendril` (tige, spirale à douze centres, section ronde balayée, bouts en éventail, gardes dont le jour au tour dans les deux sens) et `DefaultTendrilSpec` |
| `classical_acanthus.h` | `CapitalPieceKind::Tendril` en fin d'énumération ; `AcanthusOptions::cornerTendrils` ; commentaire d'ordre des pièces (vrilles après les G, préfixe indépendant du réglage) |
| `classical_acanthus.cpp` | `BuildCorinthianOrnamentGeometry` : tour lu une fois, vrille construite et ajoutée (4 copies) après les fleurons si `cornerTendrils` ; `EnvelopeExcess` : −∞ pour `Tendril` |
| `parameterized_classical.{h,cpp}` | `ClassicalColumnSettings::cornerTendrils`, paramètre « Corner tendrils » (colonne et colonnade), transmission à `AcanthusOptions`, avertissement (`CorinthianOrnamentAbsence` partagé avec le débord) |
| `parameterized_classical_json.{h,cpp}`, `schemas/classical-column-v1.schema` | clé `cornerTendrils` booléenne facultative, écrite seulement si vraie |
| `shape_grammar_column.{h,cpp}`, `data/grammar_column_orders.grammar` | paramètre `vrilles` (0 ou 1), argument nommé de `colonne.acanthe`, transmis seulement s'il est vrai ; refus si la grammaire ne le déclare pas, ou si `colonne.acanthe` reçoit 0 |
| `cgarchi-cli/main.cpp`, `cgarchi-cli/README.md` | réglage « Corner tendrils » ; documentation du réglage et du paramètre `vrilles` |
| tests | § 19.6 ; `test/tu_tmp_lot7_explore.cpp` (sondes de l'architrave, de la diagonale et de la corne) créé puis supprimé, archivé dans le dossier `lot7` du scratchpad |

Valeurs et sources : registre AC-108 à AC-110. Dette : Dt-104 à Dt-109 (`debt_cgarchi.md` § 12.7).

### 19.3 Captures

Même session sinaia, port 7797, `shots.py` du dossier `lot7` du scratchpad (`tools/capital_captures.py`, lancement de `build/windows-perso/sinaia/Release/sinaia.exe`, arrêt à la fin), GLB de `cgarchi-cli column` en `heavy` avant le lot (`cgarchi-cli` copié au début du lot, 16:08), après (17:12) et après avec `cornerTendrils` : vues normalisées `avant_*.png`, `apres_*.png`, `vrilles_*.png` et gros plans `*_fleuron_face.png`, `*_fleuron_biais.png`, `*_fleuron_profil.png`, `*_vrille_corne.png`, `*_vrille_biais.png`, dans le dossier `captures_lot7/final` du scratchpad (non versionnés). Référence : `02.png`, recadrée en `ref02_fleuron.png` et `ref02_vrille.png` (dossier `lot7`).

Constat [V] :

- **fleuron, face** (acceptation) : avant, rosace plate de 16 cuillers rayonnantes ; après, cinq pétales bombés autour d'un bouton saillant, lisibles en volume par leurs reflets ; un pétale pointe vers le bas sur la tige, le haut est une encoche entre deux pétales. **Fleuron lisible en volume sur la capture « face » : tenu.**
- **fleuron, profil** : l'épaisseur se lit (pétales en coussins devant le tambour) ; le bas de la rosace descend sous l'abaque, devant la corbeille ; le haut reste sous le haut de l'abaque (Dt-104).
- **contre `02.png`** : la composition se rapproche (rosace à cinq pétales, bouton), mais les pétales de référence sont larges, plats et ondulés, sur une rosace plus large que haute, coiffée d'une vrille ; les nôtres sont plus ronds (« bulles ») et la nervure se lit à peine (Dt-105).
- **vrille** (`cornerTendrils`) : tige fine pendant du dessous de la corne de l'abaque, petite volute enroulée vers l'axe juste au-dessus de la volute d'angle ; vue depuis la corne, elle se présente de chant (plan diagonal) ; sur la vue diagonale, elle se lit comme un crochet sous chaque corne. Sans `cornerTendrils`, rien ne change aux cornes.

### 19.4 Mesures

Instruments [M] : tests actifs et `DISABLED_ornament_measures_by_rank` (binaire `TU.exe` du 2026-12-17 17:12), `cgarchi-cli column` (17:12) en OBJ pour les faces, `timing_ab7.py` du scratchpad (binaire d'avant le lot contre celui du lot, en alternance, 5 processus de 31 appels chacun, médiane des médianes, étendue entre crochets ; l'instrument mesure aussi chaque niveau avec `cornerTendrils`).

| Niveau | Faces de la colonne | avec `cornerTendrils` | G (faces) | vrille (faces, par corne) | Jour G / autres | Jour vrille / autres | Jour vrille / tour |
|---|---|---|---|---|---|---|---|
| light | 94 560 (96 992) | 96 736 | 6 224 (8 656) | 544 | 2,0424 (pièce 48, H) | 1,2110 (volute 41) | 0,05000 |
| heavy | 350 368 (354 976) | 359 072 | 25 328 (29 936) | 2 176 | 2,0323 (pièce 48, H) | 1,1975 (volute 40) | 0,05000 |
| sculpted | 403 744 (408 352) | 412 448 | 25 328 | 2 176 | 2,0323 | 1,1833 (volute 40) | 0,05000 |

Rangs F, E, C, D, V, H inchangés (comptes, `CoreClearance`, `EnvelopeExcess`, couverture 0,9495, part visible 0,0670 / 0,0649). Fleuron (Light ; Heavy entre parenthèses quand il diffère) : haut 41,95 (haut du chapiteau − c), bas 34,16 (1,84 sous le bas de B), centre 3,691 sous le haut, Ø 7,791 × 8,039, bord du bouton r 21,40, x max 22,05 (carré des cornes 22,58), débord sur B 4,45 (≤ 4,56) ; épaisseur minimale 0,722 (0,756) ; bouton 0,65, bombement 0,530 (0,541), retombée 0,400, nervure 0,084 (0,081) ; jour rosace / tige 1,34 (1,25) ; jour rosace / paire d'H à `faceGap` c/2 2,042 (2,032), à 2,12 2,605 (2,595) ; K54 inchangé (tige masquée par la paire entre h 30 et 31 en `light`, 28,7 et 31,8 en `heavy`, Dt-92) ; K60 de G +1,75 / +3,41 (+1,78 / +3,41) (+1,98 / +3,47 avant). À `crownLift` 0,35 et 1,05 (réglage interne, chemin des seuls tests) : haut 42,30 et 43,00, épaisseur minimale 0,613 et 0,450. Vrille : tige ρ 32,80 (corne de B 32,0, arête de A 36,0) de h 38,95 (soffite 39,0) à 35,0 ; bas 34,10, ρ min 31,12 ; section 0,2 → 0,1 ; jour au tour 0,05000 p à 8, 48, 256 secteurs et cannelé.

Temps (ms) :

| Niveau | Ornement avant | Ornement après | avec vrilles | Colonne avant | Colonne après | avec vrilles |
|---|---|---|---|---|---|---|
| light | 10,59 [10,54 – 10,60] | 9,60 [9,55 – 9,62] | 9,76 [9,69 – 9,86] | 14,34 [14,25 – 14,36] | 13,34 [13,22 – 13,62] | 13,70 [13,52 – 13,83] |
| heavy | 21,37 [21,30 – 21,52] | **19,87** [19,78 – 20,07] | 20,31 [20,09 – 20,34] | 32,58 [32,02 – 33,13] | **31,00** [30,66 – 31,18] | 31,61 [31,50 – 31,72] |
| sculpted | 22,13 [21,96 – 22,34] | 20,83 [20,67 – 20,86] | 21,06 [21,01 – 21,43] | 35,10 [34,92 – 35,17] | 33,44 [33,27 – 33,67] | 34,21 [34,10 – 34,91] |

Le fleuron coûte moins qu'avant (1 556 faces au lieu de 2 164 en `light`) : les temps baissent.

### 19.5 Critères d'acceptation

| Critère | Résultat |
|---|---|
| Fleuron lisible en volume sur la capture « face » | **tenu** [V, § 19.3] ; [M] bombement 0,53 / 0,54 p, bouton 0,65 p (`the_petals_are_fleshy`) |
| 4 à 5 pétales charnus, bouton central | **tenu** [M] : 5 maxima et 5 encoches (K53), épaisseur ≥ 0,72 p |
| Débordement au-dessus et au-dessous de l'abaque | **en partie** : au-dessous tenu (bas 1,84 p sous le bas de B) ; au-dessus **non fait au défaut** (haut à haut − c, contrat de boîte de la colonne, Dt-104) ; réglage interne testé à 0,3 et 1,0 p |
| Pose dérivée de la géométrie réelle | **tenu** [M] : centre déduit du contour et de `tour.top` (K46) ; jour à la paire d'H tenu aux deux `faceGap` |
| Ordre et nombre des pièces existantes inchangés | **tenu** : 60 pièces, mêmes rangs, mêmes types (K1, `the_counts_by_piece_kind_…`, `the_prefix_before_the_fleurons_is_unchanged`) ; vrilles aux rangs 60 à 63, préfixe identique (`the_tendrils_are_appended_only_on_request`) |
| Sans `cornerTendrils`, sortie identique à celle sans le code de la vrille | **tenu** [M, `outputs7.py`, sha256] : les 13 sorties du binaire final sont identiques à celles du binaire du fleuron seul (`out_fleuron`, avant le code de la vrille) |
| Vrille : jour ≥ c | **tenu** [M] : 0,05000 p au tour (deux sens gardés), ≥ 1,18 p aux autres pièces |
| Gardes (`CoreClearance` ≥ 0, `EnvelopeExcess` ≤ 0, `CheckFaceFold`, marge AC-8 ≥ 0,1, K21, J21′/K7, PieceGap hors paire d'H) | **tenues**, sauf une : aucune garde géométrique relâchée ; la garde de domaine « petals pair » de `BuildFleuron` (`CheckSpec`) l'est (Dt-106) ; G hors du domaine de `CoreClearance` (dans la corbeille par construction, Dt-71) ; la vrille est mesurée par la surcharge par pièce : `CoreClearance` > c exigé par `the_tendril_measures_like_a_fleuron` ; `EnvelopeExcess` −∞ pour G et la vrille (hors de la borne des feuilles) ; **des assertions de test réécrites** pour la nouvelle forme (Dt-106, choix de l'exécutant, non validé par l'utilisateur) |
| Budgets du § 6 | **tenus** : `light` 94 560 (96 736 avec vrilles) ≤ 110 000 ; `heavy` 350 368 (359 072) ≤ 410 000 ; `sculpted` 403 744 (412 448) ≤ 1 500 000 |
| Temps du § 6 | **tenus** : ornement `heavy` 19,87 ms (20,31 avec vrilles) ≤ 30,6 ; colonne 31,00 ms (31,61) ≤ 47,8 |
| Non-régression à l'octet | **tenue** [M, `outputs7.py`, sha256] : colonnes et colonnades `none`, colonnes ionique et toscane, temples à 6 et 8 colonnes identiques à ceux d'avant le lot ; changent, comme attendu : colonnes et colonnades corinthiennes `light`, `heavy`, `sculpted` et la grammaire `colonne-cinq-ordres` corinthien lourd |

### 19.6 Tests, fautes injectées et suite

Nouveaux tests : `tu_cgarchi_classical_acanthus_tendril.cpp` (10 tests : vrilles ajoutées seulement sur demande, comptes, coque fermée et orientée, pose sous la corne, symétrie exacte et rotation, jour au tour à quatre réglages, jour aux autres pièces, `EnvelopeExcess` −∞, gardes, avertissements) ; dans `…_fleuron.cpp` : `a_crown_overhang_lifts_the_rosette_above_the_capital` (0,3 et 1,0 p), `the_petals_are_fleshy`, `the_rosette_clears_the_helix_pair_at_either_face_gap` ; `corner_tendrils_is_optional_and_round_trips` (JSON) ; `the_corner_tendrils_reach_the_grammar_only_when_requested` (grammaire) ; cas « Corner tendrils » dans les tests de surface des paramètres (colonne, colonnade, identifiants).

Assertions réécrites (Dt-106, choix de l'exécutant, non validé par l'utilisateur) : garde « petals pair » remplacée par « petals >= 4 » (K55 ; cas `petals` 3 et 2 refusés, 4, 6 et 16 acceptés) ; K53 16 → 5 ; K46 (plus haut sommet sur l'axe ou en paire miroir, centre déduit du contour) ; instrument du bord du bouton de K52 (anneau entièrement à `front`), cotes et tolérances de K52 inchangées ; centre des G de l'ornement comparé à celui de la représentante au lieu de haut − c − tipRadius. K50 inchangé.

Valeurs figées mises à jour, toutes par le nouveau fleuron (G : 1 556 / 6 332 faces, 782 / 3 170 sommets ; colonne Light 94 560 / 47 442, Heavy 350 368 / 175 346, Sculpted 403 744 / 202 034) : K45 ; comptes de l'ornement et de G (`the_ornament_is_one_mesh_tiled_by_its_pieces`, `capital_ornaments_and_volutes_carry_the_corinthian_ornament`, `the_counts_by_piece_kind_…`, `DISABLED_ornament_measures_by_rank`) ; colonnade (`the_corinthian_colonnade_counts_and_banner_follow_the_level`, `kColumnFaces`) ; lignes 21 et 22 de la matrice des colonnes (sommets, faces, indices, octets des sommets, volume 66,150032 / 66,172082) et `column_grammar_reference_rows.h` ; −0,0 de l'oracle sur ces lignes 26 → 34 et 60 → 72 (axe y, `the_negative_zeros_of_the_frozen_rows_are_counted`) ; K60 de G (+1,75 / +1,78, +3,41). K56 (empreintes du préfixe F à H, avant les fleurons) inchangé. Par le nouveau paramètre : nombre de paramètres de la colonne 16 → 17 (`the_parameterized_column_follows_its_parameters`), réglages posés par paramètres 15 → 16, surface figée des paramètres et clés de `tu_cggraph_parameter_id.cpp`. Instrument de temps : chaque niveau aussi avec `cornerTendrils`.

Fautes injectées (une par build, `faults.py` et `faults_b.py` du dossier `lot7` du scratchpad), sources restaurées depuis leur copie et vérifiées par sha256 après chacune [M] : 23 fautes en 24 builds. Premier passage : 21 fautes, 19 rouges, 2 vertes (ci-dessous). Second passage : la faute du dos refaite après l'ajout du cas 1,0 p, celle du miroir remplacée, et la pose figée : 3 rouges.

| Faute (produit) | Rougit |
|---|---|
| `petalBulge` 0 | `the_petals_are_fleshy` |
| `petalHollow` 0 | `the_petals_are_fleshy` |
| `crownOverhang` −0,9 (nom d'avant la revue, aujourd'hui `crownLift`) | garde « crownOverhang >= -clearance » (tous les tests du fleuron) |
| pétale vers le haut (contour non tourné) | K46 |
| 6 pétales | K45, K52, K53, `the_petals_are_fleshy` |
| pose figée (centre à haut − c − tipRadius) | K46, K52, `a_crown_overhang_…` |
| dos non borné au haut du tour | verte au premier passage (le cas 0,3 p n'avait pas de boîte au-dessus du tour) ; le cas 1,0 p ajouté rougit |
| œil des hélices à 32,6 | tests de l'ornement du fleuron, dont le jour à la paire d'H, et ceux des hélices |
| vrilles construites sans `cornerTendrils` | `the_tendrils_are_appended_only_on_request`, avertissements |
| 5 stations par arc | comptes de la vrille |
| bout retourné | coque fermée et orientée |
| haut de la tige à soffite − 2c | pose sous la corne |
| miroir par cos / sin (π/4) | verte : sous MSVC les deux valeurs sont égales au double près [H] (Dt-109) ; refaite (sinus d'un point de section × (1 + 1e-12)) : symétrie exacte |
| haut de la tige au-dessus du soffite, gardes de jour au tour retirées | pose, jour au tour, gardes |
| `standoff` −1,6 (vrille dans les volutes) | les 10 tests de la vrille |
| vrille dans la borne de `EnvelopeExcess` | `the_tendril_measures_like_a_fleuron` |
| garde d'auto-contact retirée | gardes |
| avertissement muet | avertissements |
| `cornerTendrils` non transmis à `AcanthusOptions` | avertissements, grammaire |
| JSON toujours écrit | aller-retour, instances figées réécrites à l'octet, schéma |
| grammaire toujours transmise | grammaire |

Suite TU complète (binaire `TU.exe` du 2026-12-17 17:12, lancée depuis `tu_run`) : 3 795 tests, 3 783 réussis, 12 sautés (`ImportScad`), aucun échec, 440 s [M]. Build Release MSVC sans avertissement (`TU`, `cgarchi-cli`). Après la suite, seuls des commentaires ont changé (renvois de la plomberie au registre AC-110) : rebuild à 17:26 sans avertissement, tests de la vrille, du JSON et de la grammaire `vrilles` réussis (25).

### 19.7 Changements du plan

| Section | Changement | Raison |
|---|---|---|
| en-tête | lot 7 et lot P exécutés | exécution |
| § 5, lot 7 et lot P | état | exécution |
| § 7 | lots 7 et P faits | exécution |
| § 9 | mesures du lot 7 | exécution |
| § 19 | nouveau | exécution |

Garde relâchée, en tête : **la garde de domaine « petals pair » de `BuildFleuron` (`CheckSpec`) est remplacée par « petals >= 4 »** (Dt-106, choix de l'exécutant, non validé par l'utilisateur) ; aucune garde géométrique n'est relâchée.

Décisions à soumettre à l'utilisateur :

1. **Débord du fleuron au-dessus de l'abaque** (Dt-104) : garder le haut à haut − c, ou exposer `crownLift` (0 par défaut ; sinon le chemin est retiré) et faire porter à la colonne une boîte qui l'admette.
2. **Forme du fleuron** (Dt-105) : cinq pétales ronds et bombés, ou pétales larges, plats et ondulés comme `02.png` (contour festonné, lot 4).
3. **Assertions réécrites** (Dt-106) : rosace à nombre impair de pétales admise (encoche en haut) ; K46 et K53 adaptés.
4. **Vrille** (Dt-107) : tracé à douze centres et section ronde, dans le plan diagonal ; valeurs de l'exécutant.
5. **Dt-92** : non traitée ; décision liée aux décisions 2 et 6 du § 17.7.

Tranchées par décision de l'utilisateur (2026-12-17), exécution au § 20 :

- **décision 2** : pétales larges, plats et ondulés comme `02.png`, nervure lisible, bouton gardé, volume lisible de face, par défaut ; `the_petals_are_fleshy` remplacé par `the_petals_are_broad_flat_and_wavy` (AC-112, Dt-105 soldée, Dt-111) ; pose dérivée et 5 pétales gardés ; `crownLift` 0.
- **décision 5** : Dt-92 soldée au défaut par le jour de la paire au relevé (aucun sommet de la tige masqué, K54) ; réglage activé, la tige reste masquée entre h 28,7 et 31,8.

Restent ouvertes : décisions 1 (Dt-104), 3 et 4. Suite : tranchées par l'utilisateur le 2026-12-18 (§ 23).

### 19.8 Revue du lot 7 (code-reviewer, 2026-12-17) et corrections

Verdict WARNING, aucun CRITICAL ni HIGH.

| Constat | Correction |
|---|---|
| M1 : seuils de `the_petals_are_fleshy` absents du registre | portés à AC-108 (bombement ≥ 0,4, retombée ≥ 0,2, nervure ≥ 0,05, bouton ≥ 0,5 p ; choix a priori de l'exécutant, non validé par l'utilisateur ; `petalBulge` réglé pour franchir 0,4) et cités dans Dt-105 |
| L1 : « aucune garde du produit relâchée » inexact | « aucune garde géométrique relâchée ; la garde de domaine « petals pair » de `BuildFleuron` (`CheckSpec`) l'est (Dt-106) » (en-tête, § 19.5, § 19.7 en tête, dette § 12.7) ; § 19.5 : la vrille est mesurée par la surcharge par pièce, `CoreClearance` > c exigé |
| L2 : `crownOverhang` −0,05 recopiait clearance | `FleuronSpec::crownLift` (0 par défaut), haut à `tour.top` − c + crownLift ; garde « crownLift fini et >= 0 » ; tests à 0,35 et 1,05 (haut 42,30 et 43,00, inchangés) ; sortie au défaut identique à l'octet [M, 21 sorties de `outputs7.py`, défaut et `cornerTendrils`, comparées à celles d'avant la revue] |
| L3 | Dt-104 : chemin `crownLift` > 0 atteint par les seuls tests, retiré si l'utilisateur garde le fleuron sous le haut |
| L4 | cas négatif tour → vrille ajouté à `the_guards_name_their_cause` (pointe du tour à 0,025 p de la face intérieure de la spirale, à plus de 2c des sommets du tube) ; Dt-109 : jour échantillonné aux sommets, pas arête contre arête |
| L5 | AC-109 : « miroir exact ; copies tournées à 3,1e-5 p près » |
| L6 | Dt-108 : grammaire externe passant `vrilles = 1` en constante avec `cornerTendrils` = false, vrilles construites sans refus ni avertissement (comme `debord_becs`) ; code non corrigé |

Fautes injectées après la revue (`faults_c.py` du dossier `lot7`, sources restaurées et vérifiées par sha256) [M] : 2 fautes, 2 rouges. Garde tour → vrille seule retirée : `the_guards_name_their_cause` ; `crownLift` ignoré : `a_crown_overhang_lifts_the_rosette_above_the_capital`.

Tests après la revue (binaire `TU.exe` du 2026-12-17 17:41, `cgarchi-cli` 17:40, lancés depuis `tu_run`) [M] : `*acanthus*:*classical*:*grammar*:*parameter*` 976 réussis ; suite complète 3 795 tests, 3 783 réussis, 12 sautés (`ImportScad`), aucun échec, 429 s. Build Release MSVC sans avertissement.

## 20. Lot correctif des décisions du 2026-12-17 – exécution

### 20.1 Décisions

Décision de l'utilisateur (2026-12-17), passée avant le lot 4 :

1. **Hélices** (décisions 2 et 6 du § 17.7) : le défaut redevient fidèle à Vignole, jour de la paire 2,2 ± 0,6 p, V ≤ 6,75, œil à 2,9 à 3,5 p de l'axe, raccourci vu de face ≤ 0,9. Les hélices jointives passent par un réglage désactivé par défaut, sur le modèle de `beakOverhang`, avec toute la plomberie ; réglage activé, géométrie exactement celle du lot 5 (jour c/2).
2. **Calice** (décision 1 du § 18.7) : D enveloppantes et cornet gardés par défaut ; l'écart au § 2 est accepté (Dt-97, Dt-98, AC-104, AC-106).
Section en U, œil en saillie et `sculpted` plus fin des hélices gardés au défaut : consigne de l'orchestrateur (2026-12-17), non validée par l'utilisateur (décision 7 du § 17.7, ouverte).

3. **Fleuron** (décision 2 du § 19.7) : pétales larges, plats et ondulés comme `02.png`, nervure lisible, bouton gardé, volume lisible de face, par défaut ; `the_petals_are_fleshy` remplacé par des instruments réels ; pose dérivée gardée, `crownLift` 0 (Dt-104 reste ouvert), 5 pétales.

### 20.2 Travail

| Fichier | Changement |
|---|---|
| `classical_acanthus_detail.h`, `classical_acanthus_volute.cpp` | `DefaultHelixSpec (detail, joint)` : relevé au défaut (k 0,36, œil (21,5 ; 3,45 ; 30,05), largeurs 0,90 / 0,44 / 0,38, profondeur 1,0, sans amincissement de la tige, `faceGap` 0 : l'œil reste où il est posé), jointives si `joint` (AC-101 inchangé) ; `FleuronSpec` : `tipFlatten`, `scallopDepth`, `edgeWave`, `waveStart`, `waves`, relief aplati, Light 16 échantillons par pétale (12) |
| `classical_acanthus_fleuron.cpp` | `PetalRadius` (contour élargi, festons r² (1 − cos (4πr)) / 2 sur les épaules), `Petal::across`, ondulation du bord dans `PetalRelief` ; gardes : festons et ondulation finis et ≥ 0, `tipFlatten` et `waveStart` dans [0, 1[, `waves` ≥ 1, « festons sous l'encoche » |
| `classical_acanthus.{h,cpp}`, `classical_acanthus_detail.h` | `AcanthusOptions::jointHelices` ; bec du D intérieur rapporté à la tige de l'hélice à plat (noyau + c + stemLift + stemThin · b + 2,74) : même point au bit près dans les deux états |
| `parameterized_classical.{h,cpp}` | `ClassicalColumnSettings::jointHelices` (false), paramètre « Joint helices » (colonne et colonnade, après « Corner tendrils »), transmission, avertissement « ecart a Vignole : helices jointives (Joint helices), … » ou « Joint helices sans effet : <raison> » |
| `parameterized_classical_json.{h,cpp}`, `schemas/classical-column-v1.schema` | clé `jointHelices` booléenne facultative, écrite seulement si vraie |
| `shape_grammar_column.{h,cpp}`, `data/grammar_column_orders.grammar` | `param helices_jointives int 0..1 = 0`, argument nommé de `colonne.acanthe`, transmis seulement s'il est vrai ; refus si la grammaire ne le déclare pas, ou si `colonne.acanthe` reçoit 0 |
| `cgarchi-cli/main.cpp`, `cgarchi-cli/README.md` | réglage « Joint helices » ; documentation du réglage et du paramètre |
| tests | § 20.5 |

Valeurs et sources : registre AC-111 et AC-112 ; préfixes ajoutés à AC-101, AC-104, AC-106, AC-108 et AC-110. Dette : Dt-110 et Dt-111 ; Dt-91, Dt-92, Dt-96, Dt-101 et Dt-105 soldées en tout ou en partie, Dt-97 et Dt-98 acceptées (`debt_cgarchi.md` § 12.8).

**Valeurs d'avant le lot 5, reprises telles quelles** pour le défaut : k 0,36, largeurs 0,90 / 0,44 / 0,38, profondeur 1,0, œil x 21,5 (AC-59, AC-60, AC-63). L'œil est en y 3,45 (relevé, AC-63) : `faceGap` 0 le laisse en place (pas de glissement). Ces valeurs tiennent les trois relevés de la pl. XXVI que le lot 5 avait mis en conflit, sans balayage.

### 20.3 Captures

Même session sinaia, port 7797 (`shots_dec.py` du dossier `lot_decisions` du scratchpad, qui lance `build/windows-perso/sinaia/Release/sinaia.exe` et l'arrête à la fin), GLB `heavy` de `cgarchi-cli column` : avant le lot (lot 7), défaut, réglage activé. Vues normalisées et gros plans (fleuron de face et de biais, paire d'hélices de face) dans `captures_lot_decisions` du scratchpad (non versionnés).

Fichiers : `avant_*.png` (GLB du lot 7), `defaut_*.png`, `reglage_*.png` ; vues `face`, `diagonale`, `gros_plan_feuilles`, `contre_plongee`, `fil_de_fer` et gros plans `fleuron_face`, `fleuron_biais`, `helices_face`.

Constat [V] :

- **paire d'hélices, face** : au défaut, deux spirales séparées par un jour net, et la tige du fleuron se lit entre elles jusqu'à la corbeille (comme la pl. XXVI) ; réglage activé, image identique à celle du lot 7 : spirales plus grosses, jointives sur l'axe, tige masquée derrière la paire.
- **fleuron, face** : avant, cinq pétales ronds et bombés (« bulles ») ; après, cinq pétales larges et plats, bout rond, épaules ondulées (un lobe et un feston de chaque côté), nervure médiane creusée de la base au bout, bouton saillant. Le volume se lit par le bouton, les reflets de la nervure et le bord ondulé.
- **fleuron, biais** : la rosace se lit comme une plaque épaisse (le bord du tambour est visible) aux pétales plats ; des reflets blancs en coin apparaissent aux encoches, sur les faces de bord radiales que l'élargissement laisse au flanc (cause [H]).
- **contre `02.png`** [V] : la référence montre un fleuron de cinq pétales larges, au bord découpé en lobes et à la nervure creusée, autour d'un bouton : l'écriture d'ensemble est maintenant la même (pétales larges et plats, bord ondulé, nervure, bouton). Écarts restants : la référence est plus fouillée (lobes plus nombreux et plus profonds, retroussés hors du plan) et plus large que haute ; la nôtre reste une plaque en relief faible (bombement ≤ 0,35 p), de contour presque circulaire.
- **ensemble** (`defaut_face`) : aucune autre différence visible à cette échelle que les hélices et le fleuron ; les D et le cornet sont inchangés (décision 2).

### 20.4 Mesures

Hélices, Light et Heavy [M] :

| Mesure | Lot 7 (jointives) | Défaut (relevé) | Réglage activé | Relevé / critère |
|---|---|---|---|---|
| jour de la paire sur l'axe de face | 0,025 p | **2,120 p** | 0,025 p | 2,2 ± 0,6 |
| V (largeur vue de face) | 6,72 | **5,76** | 6,72 | ≤ 6,75 |
| œil à l'axe | 2,901 | **3,450** | 2,901 | 2,9 à 3,5 |
| raccourci vu de face | 0,895 | **0,861** | 0,895 | ≤ 0,9 |
| largeurs au sommet des tours (K44) | 1,05 / 0,51 / 0,44 | 0,900 / 0,438 / 0,380 | 1,05 / 0,51 / 0,44 | AC-60 |
| K36 : tige derrière le D intérieur | 0,534 / 0,469 | 0,786 / 0,783 | 0,534 / 0,469 | > 0 |
| K36 : hélice entière derrière le D intérieur | Light oui (0,534), Heavy non (−4,77) (Dt-101) | **0,786 / 0,783 (rétabli)** | Light oui (0,534), Heavy non (−4,77) | > 0 au défaut |
| K54 : sommets de la tige du fleuron masqués | 4 / 58 | **0** | 4 / 58 | ≤ 0 au défaut ; ≤ 6 / 70 réglage activé |
| K70 : naissance de la tige d'hélice cachée | 0,969 / 0,968 | 0,989 / 0,987 | 0,969 / 0,968 | ≥ 0,94 |
| débord des H, B / arête de A (K60) | +8,40 / +7,36 | **+6,39 / +5,34** | +8,40 / +7,36 | mesure |
| jeu au noyau (minimum de l'ornement) | 0,0587 | 0,0649 | 0,0587 | ≥ 0 |

Empreintes jointives (K40, K56 jointives) identiques au bit près à celles d'avant ce lot : la géométrie du réglage activé est celle du lot 5.

Fleuron, Light / Heavy [M] (`the_petals_are_broad_flat_and_wavy`, K46, K49, K52) :

| Mesure | Lot 7 | Ce lot | Critère |
|---|---|---|---|
| bombement (plus saillant des pétales devant le bord du bouton) | 0,530 / 0,541 | 0,082 / 0,166 (0,082 / 0,088 après la revue, § 20.8) | ≤ 0,35 (plats) |
| festons : creux sous l'enveloppe convexe du pétale | — | 2 par pétale, 0,147 / 0,160 p | 2 creux > 0,05, le plus profond ≥ 0,1 |
| ondes du bord (maxima de x de proéminence ≥ 0,05) | — | 2 par pétale, 0,107 p | 2 |
| nervure à mi-longueur | 0,084 / 0,081 | 0,200 / 0,197 | ≥ 0,15 |
| bouton | 0,65 | 0,65 | ≥ 0,5 |
| maxima du contour (K53) | 5 | 15 (bout et deux lobes d'épaule par pétale) | 15 |
| haut / bas | 41,95 / 34,16 | 41,95 / 33,98 | haut − c |
| Ø (y × h) | 7,791 × 8,039 | 7,967 × 8,071 / 8,082 | AC-66 ± 0,4 |
| épaisseur minimale | 0,722 / 0,756 | 0,7325 / 0,7578 | ≥ 0,3 |
| jour aux autres pièces (K49) | 2,042 / 2,032 | 1,837 / 1,782 | ≥ c |
| jour rosace / paire d'H, défaut ; réglage activé | — ; 2,042 / 2,032 | 1,837 / 1,782 ; 1,645 / 1,619 | ≥ c |

Faces des colonnes (GLB ; lot 7 : GLB d'avant ce lot ; les comptes « lot 7 » par pièce s'en déduisent, colonne moins colonne `none`, 13 648 faces et 6 826 sommets) [M] :

| Niveau | Lot 7 | Défaut | Réglage activé | Budget |
|---|---|---|---|---|
| Light | 94 560 | 96 304 | 96 480 | ≤ 110 000 |
| Heavy | 350 368 | 350 096 | 350 368 | ≤ 410 000 |
| Sculpted | 403 744 | 403 072 | 403 744 | ≤ 1 500 000 |

Temps de construction [M] (`timing_ab_dec.py` : `DISABLED_build_time_distribution`, médiane de 31 appels, 5 processus par binaire, binaires alternés ; avant = `TU` copié au début du lot, après = `TU` final de 21:10) :

| Cas | Avant | Après, défaut | Après, réglage activé | Plafond |
|---|---|---|---|---|
| Heavy, ornement | 20,38 | 20,12 | 20,21 | ≤ 30,6 |
| Heavy, colonne | 33,23 | 33,60 | 31,17 | ≤ 47,8 |
| Light, ornement | 9,71 | 10,05 | 10,11 | — |
| Light, colonne | 13,60 | 13,94 | 13,92 | — |
| Sculpted, ornement | 20,72 | 20,84 | 21,04 | — |
| Sculpted, colonne | 33,99 | 33,27 | 33,64 | — |

L'écart de Light (+0,3 à +0,4 ms) suit les 16 échantillons par pétale du fleuron ; ailleurs, les écarts sont dans la dispersion entre processus (Heavy colonne : 30,5 à 34,1 ms avant).

Non-régression [M, `outputs.py`, sha256] : colonne et colonnade `none`, ionique, toscan, temples à 6 et 8 colonnes identiques à l'octet à ceux d'avant le lot, au défaut ; `none` identique aussi réglage activé ; corinthiens différents, comme attendu.

### 20.5 Critères, instruments et valeurs figées

Gardes tenues dans les deux états : `CoreClearance` ≥ 0, `EnvelopeExcess` ≤ 0, `CheckFaceFold`, marge de courbure ≥ 0,1 (F 0,1178, D 0,1256 / 0,1563), K21, J21′/K7 (+0,168 / +0,109), PieceGap (jours ≥ c hors de la paire d'H réglage activé ; au défaut, la paire elle-même est à 2,12 p). **Aucune garde ni assertion relâchée.** K36 redevient plus strict au défaut (hélice entière derrière le D intérieur) ; K54 aussi (aucun sommet masqué).

Instruments du fleuron (`the_petals_are_broad_flat_and_wavy`, remplace `the_petals_are_fleshy`) : bombement ≤ 0,35 p ; festons comptés sous l'enveloppe convexe du contour de chaque pétale, centre compris (contrôle négatif : un arc de cercle n'a aucun creux) ; ondes du bord comptées par proéminence ; nervure ≥ 0,15 p ; bouton ≥ 0,5 p. Seuils fixés après mesure de la forme retenue, choix de l'exécutant, non validé par l'utilisateur (AC-112, Dt-111).

Valeurs figées changées, et pourquoi :

| Valeur | Avant | Après | Cause |
|---|---|---|---|
| comptes de l'ornement (`tu_cgarchi_classical_acanthus.cpp`) | Light 80 912 / 40 616, Heavy 336 720 / 168 520, Sculpted 390 096 / 195 208 | 82 656 / 41 488, 336 448 / 168 384, 389 424 / 194 872 | H au relevé (tige sans rampe d'amincissement : 22, 34 et 84 faces de moins par H), G Light à 16 échantillons par pétale (480 faces de plus par G) |
| H, G par niveau (`…_reference.cpp`) | H 8 × 1 096 / 3 996 / 7 324, G Light 4 × 1 556 | H 8 × 1 074 / 3 962 / 7 240 (8 592, 31 696, 57 920), G Light 4 × 2 036 (8 144) ; G Heavy inchangé | idem |
| faces des colonnes et colonnades (`…_reference.cpp`, `…_colonnade.cpp`, `column_grammar_reference_rows.h`) | 94 560 / 350 368 / 403 744 | 96 304 / 350 096 / 403 072 | idem |
| lignes 21 et 22 de la matrice des colonnes | — | indices et octets de sommets, volumes 66,122689 / 66,144125 | idem, et forme du fleuron |
| K40 (volutes, hélices), K56 | empreintes du lot 7 | au défaut : nouvelles ; jointives : celles du lot 7, au bit près | relevé au défaut |
| K60 H (B / A) | +8,40 / +7,36 | +6,39 / +5,34 | hélices au relevé |
| K60 G (B) | 2,09 | 1,88 | bas du fleuron descendu (33,98 au lieu de 34,16) ; lecture de la cause [H] |
| K45 (G Light) | 1 556 faces | 2 036 / 1 022 | 16 échantillons par pétale |
| K53 | 5 maxima | 15 (bout et deux lobes d'épaule par pétale) | festons |
| K70 | 0,969 / 0,968 seulement | aux deux états : 0,989 / 0,987 au défaut | relevé |
| nombre de paramètres de la colonne corinthienne | 17 | 18 | « Joint helices » |

Tests ajoutés ou réécrits : K40, K44, K66, K68 et K70 aux deux états ; `the_joint_helices_are_reported_as_a_departure_or_as_without_effect` ; `the_joint_helices_reach_the_grammar_only_when_requested` ; `joint_helices_is_optional_and_round_trips` (JSON) ; jour rosace / paire d'H aux deux états réels (au lieu de deux `faceGap` forcés) ; `the_petals_are_broad_flat_and_wavy` ; K53 (`the_contour_has_three_lobes_per_petal`) ; six refus nouveaux dans `the_guards_name_their_cause` ; `DISABLED_build_time_distribution` mesure aussi l'état jointives.

### 20.6 Fautes injectées

Script `faults_dec.py` du dossier `lot_decisions` du scratchpad : chaque faute appliquée, `TU` reconstruit, test ciblé lancé, source restaurée puis vérifiée par sha256 (OK pour `classical_acanthus.cpp`, `classical_acanthus_fleuron.cpp`, `classical_acanthus_volute.cpp`, `parameterized_classical.cpp`, `parameterized_classical_json.cpp`, `shape_grammar_column.cpp`). Toutes rouges [M] :

| Faute | Rougit |
|---|---|
| `petalBulge` 0,75 (pétales bombés du lot 7) | bombement |
| `scallopDepth` 0 | K53, nombre et creux des festons |
| festons sans le poids r² (marguerite à 15 lobes égaux) | K53, nombre des festons |
| `edgeWave` 0 ; `edgeWave` 0,07 | nombre des ondes du bord |
| `petalHollow` 0,12 | nervure |
| `buttonRise` 0,3 | bouton |
| `tipFlatten` 0 (pétale au bout circulaire ; revue, § 20.8) | largeur, festons, K53 |
| fenêtre des flancs retirée (lèvre de 0,2 p ; revue) | encoches |
| ondulation parasite de 0,015 p (revue) | ondes au plancher de 0,02 p |
| gardes des festons et de `tipFlatten` retirées | `the_guards_name_their_cause` |
| hélices toujours au relevé ; JSON écrit `false` | tests du réglage, JSON |
| hélices toujours jointives ; avertissement muet | idem, avertissements |
| géométrie qui ignore l'option ; paramètre absent | tests du réglage, colonne |
| réglage non transmis à l'acanthe ; JSON non lu | idem |
| refus après dérivation retiré ; refus de déclaration retiré | grammaire |
| paramètre toujours transmis ; terminal qui ignore la valeur | grammaire |

Le creux minimal des festons (≥ 0,1 p) rougit seul sur une forme intermédiaire mesurée (`scallopDepth` 0,3 : 2 creux comptés, le plus profond 0,063 p). Une assertion « proéminence des ondes ≥ 0,05 » distincte du compte ne rougissait que dans une fenêtre étroite (proéminences de 0,03 à 0,05) : elle est fusionnée dans le compte (seuil de comptage 0,05).

Tests (binaire `TU.exe` du 2026-12-17 21:10:01, `cgarchi-cli` 21:10:09, lancés depuis `tu_run`) [M] : `*acanthus*:*classical*:*grammar*:*parameter*` 977 réussis (binaire de la forme finale avant la fusion du seuil des ondes ; `*acanthus_fleuron*` 33 réussis sur celui de 21:10) ; suite complète 3 798 tests, 3 786 réussis, 12 sautés (`ImportScad`), aucun échec, 455 s. Build Release MSVC sans avertissement (`TU`, `cgarchi-cli`).

### 20.7 Changements du plan

| Section | Changement | Raison |
|---|---|---|
| en-tête | lot correctif exécuté | exécution |
| § 7 | lot correctif fait | exécution |
| §§ 17.7, 18.7, 19.7 | décisions tranchées | décision de l'utilisateur (2026-12-17) |
| § 20 | nouveau | exécution |

Décisions à soumettre à l'utilisateur :

1. **Forme du fleuron** (Dt-111) : valeurs de l'exécutant (`tipFlatten` 0,65, festons 0,5 sur 4 demi-ondes pondérés par r², ondulation 0,2 au-delà de u 0,8, relief aplati) et seuils des instruments, fixés après mesure ; à valider sur les captures du § 20.3.
2. **Nom et place du réglage** (Dt-110) : « Joint helices » / `jointHelices` / `helices_jointives`, après « Corner tendrils » ; le CLI n'a pas de test.
3. **Dt-104** (débord du fleuron au-dessus de l'abaque) reste ouvert.
4. **Décision 7 du § 17.7** (section en U, œil en saillie, `sculpted` plus fin, gardés au défaut sur consigne de l'orchestrateur, non validée par l'utilisateur) : reste ouverte.

### 20.8 Revue du lot correctif (code-reviewer, 2026-12-17) et corrections

Verdict WARNING : 2 MEDIUM, 5 LOW.

| Constat | Correction |
|---|---|
| M1 : lèvre de 0,2 p à chaque encoche (`across` = ±1 et `lobe` = 0 aux encoches : seule l'ondulation restait, +0,2 en \|r\| = 1, marche d'environ 70° entre u 0,75 et 1) | ondulation multipliée par la fenêtre min (1, (1 − \|r\|) / 0,15) (`kWaveFade`), nulle aux flancs et continue ; instrument « encoches » : aucun sommet des colonnes d'encoche à plus de 0,02 p devant le bord du bouton, **rouge sur la version livrée (0,200 p)** [M], 0,0000 p après ; bombement Heavy 0,166 → **0,088** (l'ancien maximum était l'échantillon voisin de la lèvre) ; ondes inchangées (2 par pétale, proéminence 0,107) |
| M2 : « larges » non mesuré | instrument « largeur » : part des échantillons du contour au-delà de 0,8 tipRadius ≥ 0,85 par pétale ; mesuré 0,938 / 0,958 (pétale au bout circulaire : 0,69 / 0,63, simulation `fleuron_broad.py`) ; rouge sur la faute `tipFlatten` = 0 ; seuil fixé après mesure (Dt-111) |
| L1 : maxima parasites | les ondes comptées au plancher de 0,02 p valent toujours 2 ; rouge sur une faute qui ajoute une ondulation parasite de 0,015 p (cos 6πr) sur le pétale, seul cet instrument rougit ; des maxima de 0,006 p, dus à la retombée près de l'axe, restent sous le plancher [M, simulation `fleuron_sim3.py`] (Dt-111) |
| L2 : sources | préfixe d'AC-106 : l'écriture du bec sort de la décision de l'utilisateur (« choix de l'exécutant, AC-111, Dt-110 ») ; section en U, œil en saillie et `sculpted` plus fin gardés au défaut : consigne de l'orchestrateur (2026-12-17), non validée par l'utilisateur (§ 17.7, § 20.1, AC-111, Dt-96, Dt-110) ; la décision 7 du § 17.7 reste ouverte |
| L3 : K36 du lot 7 au § 20.4 | « Light oui (0,534), Heavy non (−4,77) » |
| L4 : pas de test de fumée de `cgarchi-cli colonnade` | non fait dans `TU` : `cgarchi-cli` est une cible facultative (`ENABLE_CGARCHI_CLI` Off par défaut), son code est dans `main.cpp`, et `TU` dépendrait d'un exécutable que la CI ne construit pas (Dt-110). Contrôle ponctuel hors suite [M, `outputs.py`] : `cgarchi-cli colonnade` avec `jointHelices`, `cornerTendrils` ou `beakOverhang` donne des colonnades corinthiennes différentes de celles du défaut et des colonnades `none` identiques à l'octet ; l'égalité à `BuildClassicalColonnadeMesh` n'est pas vérifiée |
| L5 : commentaire de la pose du D intérieur | « cotes lues sur la spec au relevé (joint faux) : la pose ne dépend pas de jointHelices » (`classical_acanthus.cpp`, `DefaultMinorLeafDesign` dans `classical_acanthus_detail.h`) ; jour à la tige jointive, plus épaisse dans sa rampe [M, réglage activé] : H / autres pièces 0,432 / 0,427 p, tige derrière le D intérieur 0,534 / 0,469 p |

Captures [V] (même session sinaia, port 7797, `shots_quick.py`) : `defaut_fleuron_face_v2.png`, `defaut_fleuron_biais_v2.png` et, pour comparaison, `defaut_fleuron_face_v1_meme_session.png`, `defaut_fleuron_biais_v1_meme_session.png` dans `captures_lot_decisions`. De face, aucune différence visible. De biais, **les reflets blancs en coin aux encoches restent** : la lèvre n'en était pas la cause, ou pas la seule ; cause non établie [H : faces de bord du tambour, côté radial des flancs] (Dt-111).

Valeurs figées changées : octets des sommets des lignes 21 et 22 de la matrice des colonnes (fenêtre de l'ondulation) ; indices et volumes inchangés à la tolérance du test (1e-6 relatif).

Fautes injectées après la revue (`faults_dec.py`, sources restaurées et vérifiées par sha256) [M] : 3 fautes, 3 rouges. `tipFlatten` 0 : largeur, festons, K53 ; fenêtre des flancs retirée : encoches ; ondulation parasite : ondes au plancher de 0,02. Les fautes du fleuron du § 20.6 ont été vues rouges sur la forme d'avant la fenêtre ; elles n'ont pas été rejouées.

Non-régression [M, `outputs.py`, sha256] : colonne et colonnade `none`, ionique, toscan, temples à 6 et 8 colonnes identiques à l'octet à ceux d'avant le lot ; `none` identique aussi avec chacun des trois réglages.

Tests après la revue (binaire `TU.exe` du 2026-12-17 21:44:55, `cgarchi-cli` 21:45:04, lancés depuis `tu_run`) [M] : `*acanthus*:*classical*:*grammar*:*parameter*` 979 réussis ; suite complète 3 798 tests, 3 786 réussis, 12 sautés (`ImportScad`), aucun échec, 439 s. Build Release MSVC sans avertissement. Temps non remesurés (la fenêtre ne change ni les comptes ni le nombre d'opérations par sommet au-delà d'un min et d'une valeur absolue).

### 20.9 Reflets du fleuron (debugger puis developer, 2026-12-17)

**Cause [M]** : la nervure des pétales, de profil g = max (0, 1 − r² / w²) avec `grooveWidth` w 0,12 et `petalHollow` 0,2, a une demi-largeur angulaire de 4,1°, plus étroite que le pas des échantillons (4,5° en Light, 3° en Heavy). Elle est donc maillée en V de deux facettes, avec un pli de 77 à 87° sur l'axe. sinaia lisse les normales sous 22° (`kDefaultCreaseAngleDeg`, `mesh_crease_normals.h`) : chaque flanc du V est rendu comme un plan, qui s'allume d'un bloc vu de biais. Ce sont les traits blancs sur l'axe des pétales. Ni le tambour ni le bord n'en sont la cause : l'hypothèse de la Dt-111 est écartée.

**Preuve** : captures du debugger `captures_reflets/planche_s3_preuve.png`, scripts et sorties dans `reflets/` (dièdres mesurés par `dihedral.py`, maillage corrigé dans `out_fix/`).

**Correctif** (forme validée par l'utilisateur le 2026-12-17 : vallée douce au lieu d'une fente incisée) : la nervure suit la loi g², de pente nulle à son bord, et `grooveWidth` passe de 0,12 à 0,5. Le choix de 0,5 revient à l'exécutant (debugger). `petalHollow` reste à 0,2. Code : `PetalRelief` (`classical_acanthus_fleuron.cpp`), `FleuronSpec` et son commentaire (`classical_acanthus_detail.h`). Comptes de sommets et de faces inchangés.

**Instrument** : `the_petal_bodies_shade_smoothly`. Dans le corps des pétales, deux faces avant voisines font entre leurs normales un angle inférieur à `kDefaultCreaseAngleDeg`. Le corps va du bord du bouton à l'anneau u = `waveStart`, sans les deux derniers intervalles d'échantillons de chaque flanc. Mesures [M] :

| | avant | après |
|---|---|---|
| Light : dièdre max (555 paires) | **86,6°** (rouge) | **18,8°** |
| Heavy : dièdre max (2 135 paires) | **77,3°** (rouge) | **13,6°** |

Rouge vu sur l'état d'avant le correctif, test déjà écrit (binaire `TU.exe` 22:49:17), puis vert après le correctif (22:50:05).

Le bord ondulé (u > `waveStart`), les deux derniers intervalles des flancs et le bord du bouton (u = 0 : arêtes entre la calotte du bouton et le premier anneau des pétales, non mesurées) sont **volontairement hors de l'instrument**. Le bord ondulé et les flancs gardent des plis, mesurés par le debugger [M, `dihedral.py` sur `reflets/out_fix`, dont `column_light.glb` et `column_heavy.glb` sont identiques à l'octet à ceux d'`out_v3`] : 45 à 49° dans l'anneau ondulé, 39 à 56° aux éclats près de l'encoche. La marge de l'instrument en Light est de 3,2° (18,8 contre 22) (Dt-111).

**Mesures de `the_petals_are_broad_flat_and_wavy` [M]**, Light / Heavy, avant → après :
- nervure : 0,200 / 0,197 → 0,192 / 0,192 p (seuil ≥ 0,15) ;
- bombement : 0,082 / 0,088 → 0,075 / 0,079 p (≤ 0,35), la nervure plus large abaisse le point le plus saillant ;
- inchangés : largeur 0,938 / 0,958, festons 2 de creux 0,147 / 0,160 p, ondes 2 de proéminence 0,107 p, encoches 0,0000 p, bouton 0,650 p, épaisseur minimale 0,7325 / 0,7578 p, tambour 2,35 p.

**Valeurs figées changées** : lignes 21 et 22 de la matrice des colonnes (`tu_cgarchi_column_grammar_references.cpp`), octets des sommets et volume :
- ligne 21 : `0x4cc1b521c62d2740`, 66,121904043092968 ;
- ligne 22 : `0x62ee62bc242e5480`, 66,14337738414892.

Les valeurs mesurées sous MSVC Release sont identiques à celles du debugger. Sommets, faces, indices de faces et boîte sont inchangés. K40, K56 et les autres empreintes sont inchangés (tous verts sans retouche).

**Non-régression [M, `outputs.py`, sha256, sorties `lot_decisions/out_v3`]** :
- colonne et colonnade `none`, ionique, toscan, temples à 6 et 8 colonnes : identiques à l'octet à `out_v2` ;
- colonnes et colonnades `light`, `heavy` et `sculpted`, et grammaire corinthienne lourde : changées, comme attendu. Les colonnes et colonnades gardent leur taille.

L'export de grammaire, seul à passer par `BuildCreaseSplitMesh`, compte 400 sommets dédoublés de moins aux plis (296 774 → 296 374, indices 1 050 288 inchangés, `glb_info.py`). C'est une confirmation indépendante du recul des plis de plus de 22°.

**Captures [V]** : `captures_reflets/final/`, avant et après dans une même session sinaia (port 7797, `reflets/shots.py` sur `tools/capital_captures.py`), en Light et en Heavy, de face, de biais, en biais opposé et en biais rapproché. Constats :
- les traits blancs en aplat sur l'axe des pétales ont disparu ;
- le corps des pétales est ombré en dégradé continu, et la nervure se lit comme une vallée douce ;
- de face, la lecture des cinq pétales larges et ondulés est conservée ;
- restent les fentes sombres et quelques liserés clairs aux encoches (éclats des flancs), ainsi que les reflets des ondes du bord, hors de l'instrument.

Non vérifiés visuellement : mode PBR, colonnades, `sculpted`.

Tests (binaire `TU.exe` du 2026-12-17 22:57:22, `cgarchi-cli` 22:50:14, lancés depuis `tu_run`) [M] :
- `*acanthus*:*classical*:*grammar*:*parameter*` : 980 réussis ;
- suite complète : 3 799 tests, 3 787 réussis, 12 sautés (`ImportScad`), aucun échec, 471 s.

Build Release MSVC sans avertissement. Après un reformatage des seuls commentaires, la reconstruction (`TU.exe` 23:13:15, `cgarchi-cli` 23:13:24) donne une `column_heavy.glb` identique à l'octet, et les suites du fleuron et des références de la grammaire passent (53 réussis).

Revue (code-reviewer, 2026-12-17, verdict WARNING : 3 MEDIUM, 3 LOW), corrections :
- commentaire du test : « plis voulus » remplacé par « exclus de l'instrument : plis restants, Dt-111 » ;
- nombre de paires figé à 555 en Light (180 diagonales + 195 radiales + 180 annulaires) et à 2 135 en Heavy (700 + 735 + 700), décomposition vérifiée sur la construction ;
- garde contre une face dégénérée (`len` > 0, angle fini) ;
- `|r|` échappés dans AC-112 et Dt-111, chaque ligne à 6 séparateurs ; la ligne 1029 du registre l'était déjà (`\|x\|, \|y\|`, 6 séparateurs) ;
- commentaire de `FleuronSpec` restreint au défaut ;
- bord du bouton ajouté aux exclusions ci-dessus.

Tests [M] (`TU.exe` du 2026-12-17 23:21:08, `cgarchi-cli` 23:21:17, depuis `tu_run`) : fleuron et références de la grammaire, 53 réussis ; suite complète 3 799 tests, 3 787 réussis, 12 sautés (`ImportScad`), aucun échec, 477 s. Build sans avertissement.

## 21. Lot 4 – phase 1 (une grappe en lobes, cuillères et œillet) et phase 2 (feuille entière), 2026-12-18

### 21.1 Périmètre

Phase 1 du lot 4 (consigne du 2026-12-17) : au compilateur, la primitive `eye` et une cuillère par lobe ; dans le dessin, **une seule grappe** de la demi-feuille `olive` redessinée en lobes arrondis creusés en cuillère, avec une nervure par lobe et un œillet à la jonction avec la grappe voisine ; tracés `--overlay` sur `02.png`, `03.png` et `01.png` ; captures avant et après. Le reste de la feuille, E, D (`oliveMinor`) et les niveaux simplifiés relèvent de la phase 2. Le format du gabarit compilé et le lecteur C++ ne changent pas.

**Aucune garde ni assertion de garde relâchée.** Une assertion de contrôle de l'instrument neuf (grappe1 au-delà de 22° en Light) a été retirée après mesure, avant d'être livrée (§ 21.5, AC-117, Dt-117).

### 21.2 Travail

Compilateur (`acanthus_leaves_from_drawing.py`, AC-113, AC-114) :
- clé `lobes` d'une région à nervure : lignes `vein` du style, chacune propre à une région ;
- loi d'une région à lobes : distance d'axe = minimum adouci (Σ d_k^−2)^(−1/2) sur la nervure et les lobes compilés au niveau ; cuvette cup ρ² (une cuillère par lobe, relevée vers le contour et vers la crête entre deux lobes) ; sillon de profil (1 − (d / r)²)², de pente nulle, réglé par `relief.lobe.vein`. Les régions sans lobes gardent leur loi, à l'octet ;
- liste `eyes` d'un style : creux radial depth (1 − (r / radius)²)² retranché avant le fondu, aux niveaux qui suivent le sien ; rayon ≥ `EYE_MIN_STEPS` (2) pas h ;
- contrôles : chaque segment compilé d'une ligne de lobe borde un triangle de sa région ; formats de `lobes`, de `eyes` et de `relief.lobe` ;
- `DERIVED_KEYS` admet `regions`, `lines` et `eyes`, pour figer `oliveMinor` (AC-116) ;
- `--overlay` trace les yeux en cercles magenta.

Avec le dessin d'avant, le compilateur modifié redonne le gabarit d'avant à l'octet (`--check` conforme).

Dessin (`acanthus_drawing.json`, AC-115, AC-116) : grappe2 d'`olive` en trois lobes (19 points du contour à la place des dents en plume), N2 prolongée, lignes de lobe N2a et N2c, veinules n20 et n21 retirées, `cup` 0,3, `relief.lobe.vein` 0,06 / 0,5, œil O2 (0,79 ; 0,479), depth 0,2, radius 0,6, `heavy` ; calages `02`, `03` et `01` ; `oliveMinor` porte les régions et les lignes d'avant, sans œil.

Gabarit régénéré (`acanthus_leaves.json`) : comptes de coque inchangés à tous les niveaux (olive 1 800 / 902 en light, 10 300 / 5 152 en heavy et sculpted ; avec la bande 1 880 / 942, 10 924 / 5 464). Demi-feuille light : 352 → 347 triangles. `oliveMinor` identique à l'octet aux trois niveaux. Deux compilations successives identiques à l'octet.

Test (`tu_cgarchi_classical_acanthus_leaf_edges.cpp`, AC-117) : instrument `the_lobed_grappe_shades_smoothly_inside`.

### 21.3 Mesures

**Dièdres de grappe2 sur la feuille plaquée** [M, `the_lobed_grappe_shades_smoothly_inside`, face extérieure, corps y ≤ 0,98, seuil de lissage de sinaia 22°] :

| | arêtes | > 22° (près d'une marche / au bord) | intérieur : arêtes, max | grappe1 (ancienne loi) : intérieur max, > 22° | disque O2 : arêtes, max, > 22° (hors marche et bord : arêtes, max, > 22°) |
|---|---|---|---|---|---|
| F Light | 132 | 42 (34 / 8) | 8, 2,45° | 2,81°, 0 | 2, 56,7°, 2 (0) |
| E Light | 132 | 42 (34 / 8) | 8, 1,24° | 1,58°, 0 | 2, 48,7°, 2 (0) |
| F Heavy | 850 | 142 (102 / 40) | 502, **20,74°** | 50,50°, 78 | 72, 69,9°, 32 (16, 49,6°, 4) |
| E Heavy | 850 | 150 (108 / 42) | 502, **21,28°** | 54,48°, 80 | 72, 75,2°, 34 (16, 46,9°, 4) |
| F, E Sculpted | identiques à Heavy | | | | |

Réponse à la consigne : **aucun pli de plus de 22° à l'intérieur de la grappe**, nervures et cuillères comprises. **Des plis de plus de 22° restent** : près des marches de couche (102 en F Heavy), au bord (40) et dans le disque de l'œil (32, max 69,9°). Ceux de l'œil sont surtout ceux de la marche T1 / grappe1 sur laquelle il est posé. Sur une sonde à plat (`grappe_probe.py`), l'œil seul fait passer 3 arêtes au-delà de 22° (hausse max 28°, 79,4° → 70,7° de max du disque sans et avec l'œil, Dt-114).

Avant le lot, sur la sonde à plat, la grappe en plume avait 103 arêtes de plus de 22° (max 117°), dont 44 hors marche et bord (max 58,9°). La marge en Heavy est mince : 1,26° en F (20,74 contre 22), 0,72° en E (Dt-113).

Longueur des arêtes vives intérieures du lot 2 après le lot, plafond entre parenthèses [M, `the_leaf_edges_are_thin`] : Light F 158,96 p (plafond 169,65), E 154,03 (155,40) ; Heavy F 319,20 (346,26), E 341,18 (364,14). Murs : 0,0691 à 0,0724 de la face (plafond 0,15) pour F et E. D inchangée. Sonde à plat, demi-corps : F Heavy 153,10 → 141,98 p, E Heavy 150,63 → 141,86, F Light 63,77 → 61,12, E Light 67,54 → 65,76.

Export de la grammaire (seul à passer par `BuildCreaseSplitMesh`) : 296 374 → 294 118 sommets dédoublés aux plis, indices 1 050 288 inchangés (`glb_info.py`). C'est une confirmation indépendante du recul des plis.

**Garde-fous** [M, binaire d'avant (copie de 23:37) contre `TU.exe` du 2026-12-18 00:04:23] :

| garde | avant | après | seuil |
|---|---|---|---|
| `CoreClearance` F / E (heavy) | 0,8394 / 0,6096 | 0,8394 / 0,6096 | ≥ 0 |
| `EnvelopeExcess` F / E (heavy) | −0,2305 / −0,2844 | −0,2305 / −0,2844 | ≤ 0 |
| marge de courbure (AC-8), F Light et Heavy | +0,117816 | +0,117816 | ≥ 0,1 |
| K21, F devant C (heavy ; light sans nœud commun) | +1,3779 p | +1,3933 p | ≥ 0 |
| J21′ light / heavy | +0,168 / +0,109 p | +0,137 / +0,109 p | ≥ 0,05 |
| K7 light / heavy | +0,1678 / +0,1091 p | +0,1370 / +0,1091 p | ≥ 0,05 |
| part visible de la corbeille (K62) light / heavy | 0,0670 / 0,0649 | 0,0657 / 0,0636 | ≤ 0,068 |
| PieceGap min F, E (K62) light / heavy | 0,2354 / 0,1343 | 0,1467 / 0,1343 | ≥ 0,05 |
| couverture F + E (heavy) | 0,8032 | 0,8042 | — |

`CheckFaceFold` : tenu, les tests de pose et de feuille sont verts. Budgets : faces des colonnes inchangées, 96 304 / 350 096 / 403 072 (light / heavy / sculpted, `glb_info.py`).

`DISABLED_ornament_measures_by_rank` échoue avant comme après, sur des références de H et G périmées depuis le lot correctif (Dt-118). Ce n'est pas un effet du lot.

Temps [M, `DISABLED_build_time_distribution`, médiane de 5 processus en alternance, `lot4/timing_ab_lot4.py`], avant → après : colonne Light 14,21 → 14,12 ms, Heavy 31,75 → 31,46, Sculpted 33,57 → 33,84 ; géométrie Light 10,27 → 10,22, Heavy 20,16 → 20,05, Sculpted 21,40 → 20,64. Les écarts restent dans les plages des cinq mesures : rien n'est mesurable, ce qui est attendu puisque le relief est figé dans le gabarit.

### 21.4 Tracés et captures [V]

Tracés : `captures_lot4/phase1/overlay_02.png`, `overlay_03.png` et `overlay_01.png` (scratchpad de la session). Calages approximatifs, à trois ancres posées à l'œil (Dt-115). Constats :
- `02.png` : la grappe tombe à la place d'une grappe de la référence. Les yeux de la référence sont des fentes allongées à la base des grappes (u ≈ 0,6 à 0,8) ; le nôtre est rond, à u 0,79 sur la marche T1 ;
- `03.png` : les lobes de la référence sont beaucoup plus grands, en doigts arrondis profondément séparés ; nos trois lobes sont petits et peu échancrés ;
- `01.png` : les yeux sont des gouttes sombres entre les grappes ; le nôtre est à la bonne jonction, mais trop petit et rond.

Captures : `captures_lot4/phase1/`, avant (`out_before/column_heavy.glb`) et après (`out_v1/column_heavy.glb`), deux sessions sinaia sur le port 7797 : l'une pour les cinq vues normalisées (`tools/capital_captures.py`, gros plan des feuilles inclus), l'autre pour les agrandissements de la grappe (`lot4/zoom_shots.py`, avant et après dans la même session). Planches : `planche_grappe_face.png` (de face, puis côtés droit et gauche rapprochés), `planche_grappe_biais.png` (biais à 60° et à −15°). Constats :
- gros plan des feuilles : à cette échelle, la différence est à peine visible ;
- agrandissements de face : les dents en plume de grappe2, à facettes claires et sombres, laissent place à trois lobes au dégradé plus continu ; les liserés clairs du bord restent ;
- de biais : les lobes se lisent comme des surfaces creuses, avec un dégradé ; le bord reste dentelé de facettes vives (Dt-113) ;
- l'œil ne se lit pas comme un creux distinct (Dt-114).

Non vérifiés visuellement : light, sculpted, colonnades, mode PBR.

### 21.5 Critères d'acceptation

| critère | état |
|---|---|
| primitive `eye` et cuillère par lobe au compilateur ; format du gabarit et lecteur C++ inchangés | tenu |
| une grappe redessinée, contour triangulé exactement, `--check` vert, compilation déterministe | tenu [M] |
| tracés sur `02.png`, `03.png` et `01.png` | faits, calages approximatifs [V] |
| captures avant / après dans une même session, agrandissements de face et de biais | faites [V] |
| aucun pli de plus de 22° à l'intérieur de la grappe | tenu en F et E, Light, Heavy et Sculpted [M] ; plis restants aux marches, au bord et à l'œil |
| garde-fous et budgets | tenus [M] |
| sorties non corinthiennes et corinthiennes `none` identiques à l'octet | tenu [M, `outputs.py`] |

Instrument neuf : `the_lobed_grappe_shades_smoothly_inside` (AC-117). Le seuil (22°) est celui du rendu, fixé a priori, tout comme les planchers de 3 et 100 arêtes intérieures. Le contrôle « grappe1 dépasse 22° » avait d'abord été écrit pour tous les niveaux. Il a échoué en Light, où grappe1 ne dépasse que 2,81° parce que le sillon n'y est pas résolu (8 arêtes intérieures), et il a été restreint à Heavy et Sculpted **après mesure** (Dt-117).

### 21.6 Fautes injectées

Chaque contrôle neuf a été vu rouge, puis la restauration a été vérifiée par sha256 (script, dessin, gabarit, test : identiques au relevé d'avant les fautes ; `--check` conforme).

Compilateur (`lot4/faults_drawing.py`, mutations en mémoire du dessin, contrôle positif d'abord) : **23 fautes, 23 refus au bon motif**. Fautes : `lobes` vide, non liste, en double, sur la tige ; lobe qui n'est pas une `vein`, inconnu, nervure d'une autre région, sa propre nervure ; `relief.lobe` absent, rayon nul, profondeur négative ; ligne de lobe hors de sa région ; `eyes` non liste ; œil à clé inconnue, de profondeur nulle, de rayon négatif, de niveau inconnu, hors du contour, sur l'axe ; identifiant en double ; rayon < 2 h en heavy ; œil `light` < 2 h light ; clé non admise dans un style dérivé.

Instrument C++ (`lot4/faults_law.py` : faute dans le compilateur, `--write`, build, test, puis restauration) :

| faute | intérieur de grappe2, F Heavy |
|---|---|
| minimum simple au lieu du minimum adouci | 25,70°, **rouge** |
| sillon de lobe en V (loi des régions sans lobes) | 47,75°, **rouge** |
| lobes ignorés (une cuvette par grappe) | 62,22°, **rouge** |
| état livré | 20,74°, vert |

### 21.7 Valeurs figées changées

Toutes changent parce que le relief de F et E change (grappe2, œil). Comptes de sommets et de faces, topologies de F seules et boîtes : inchangés.
- Lignes 21 et 22 de la matrice des colonnes (`tu_cgarchi_column_grammar_references.cpp`) : indices des faces et octets des sommets, ligne 21 `0x288ce1d0ecf9d0cb`, `0xd2c4c3a077728474`, volume 66,121398988176338 (avant `0x56b97fcab6f8dd14`, `0x4cc1b521c62d2740`, 66,121904043092968) ; ligne 22 `0xa2aecddcd47c9b62`, `0xb922d08ebc4da5c0`, volume 66,143224293392564 (avant `0xa72c6581a096cc6c`, `0x62ee62bc242e5480`, 66,14337738414892). Sommets (48 314, 175 210), faces (96 304, 350 096) et boîtes sont inchangés. L'empreinte des indices de faces change à comptes égaux ; cause supposée, non vérifiée : un ordre ou une fusion des sommets qui dépend de leurs positions [H].
- K56 (`the_prefix_before_the_fleurons_is_unchanged`), K40 de l'hélice (`the_leaves_stems_and_volutes_are_unchanged`) et K40 de la volute (`the_leaves_and_stems_are_unchanged`) : topologie, bits et somme pondérée de chaque ligne. Ces empreintes portent F et E.

### 21.8 Questions de forme pour la phase 2

1. **Nombre et taille des lobes** : trois lobes de 0,6 p environ par grappe, ou deux plus grands, comme les doigts de `03.png` ? À 0,6 p, un lobe n'a que deux triangles de part et d'autre de sa ligne en `heavy`, et la cuillère est un V au bord (Dt-113).
2. **Profondeur des cuillères** : `cup` 0,3 laisse 24 plis au bord à 0,35, 10 à 0,2 et 1 à 0,1. Faut-il des cuillères plus creuses au prix des plis, ou plus plates ?
3. **Œillets** : ronds (comme aujourd'hui) ou allongés en fente et en goutte (`02.png`, `01.png`) ? Leur taille ? Faut-il les poser hors de la marche de couche, ou adoucir la marche au point de jonction (Dt-114) ?
4. **Light** : la grappe y reste une seule cuvette, faute d'échantillons. Faut-il un dessin simplifié propre à `light` (deux lobes en régions séparées), ou accepter cet état ?
5. **E et D** : E suit F aujourd'hui (Dt-116). Faut-il à E un dessin propre ? Pour D (`oliveMinor`), la même grappe à l'échelle ?
6. **`sculpted`** : lui donner un budget de triangles propre (plus fin que `heavy`) pour résoudre les lobes ?

**Décisions de l'utilisateur (2026-12-18)**, transmises par l'orchestrateur avec la consigne de la phase 2 :
1. **Lobes** : deux grands lobes par grappe, profondément séparés, comme sur `03.png`. Les trois lobes de 0,6 p sont abandonnés.
2. **Œillets** : en goutte, creux plus long et plus profond, posés **à côté** de la marche et non dessus (`01.png`). La primitive `eye` s'étend à la goutte (axe, longueur, largeur, profondeur) dans le format du dessin ; le format compilé et le lecteur C++ ne changent pas.
3. **Light** : dessin propre et simplifié, grappes et côte lisibles, peu de lobes, sans veinules ni œillets ; `heavy` simplifié lui aussi selon le plan ; `sculpted` reçoit le dessin complet.
4. **E et D** : E garde le dessin de F ; D (`oliveMinor`) reçoit la même grappe ramenée à son échelle.

Laissés à l'exécutant, mesurés et inscrits comme ses choix : la profondeur des cuillères (question 2) et le budget de `sculpted` (question 6), dans le plafond du § 6 (`sculpted` ≤ 1 500 000 faces).

### 21.9 Changements du plan

| § | changement | raison |
|---|---|---|
| en-tête | résumé de la phase 1 du lot 4 | ce § |
| § 5, lot 4 | état : phase 1 faite, phase 2 à engager après les réponses du § 21.8 | ce § |

Tests [M] (binaire `TU.exe` du 2026-12-18 00:04:23, `cgarchi-cli` du 2026-12-17 23:51:02, lancés depuis `tu_run`) :
- suite complète : 3 800 tests, 3 788 réussis, 12 sautés (`ImportScad`), aucun échec, 454 s ;
- build Release MSVC sans avertissement ;
- non-régression [M, `outputs.py`, sha256, contre les sorties d'avant le lot] : colonne et colonnade `none`, ionique, toscan, temples à 6 et 8 colonnes identiques à l'octet ; colonnes et colonnades `light`, `heavy` et `sculpted`, grammaire corinthienne lourde : changées, comme attendu, à taille de fichier égale sauf la grammaire (sommets dédoublés aux plis, § 21.3).

**Lot 4, phase 2 – feuille entière, œillets en goutte, niveaux (2026-12-18)** : § 21.10 à § 21.17.

### 21.10 Périmètre

Consigne de la phase 2, sur les décisions de l'utilisateur du 2026-12-18 (§ 21.8) : redessiner toute la demi-feuille `olive` (4 à 5 grappes, deux lobes en cuillère par grappe, une nervure vers la pointe de chaque lobe, œillets en goutte aux jonctions, côte à deux sillons qui s'élargit vers le pied), puis `oliveMinor`, puis les niveaux `light`, `heavy` et `sculpted` ; viser un bord de lobe arrondi ; compter les plis de plus de 22° au bord et dans les œils, avant et après ; étendre l'instrument `the_lobed_grappe_shades_smoothly_inside` à toute la feuille, en disant ce qu'il exclut ; solder Dt-118.

**Aucune garde relâchée.** Trois assertions de test changent, à soumettre (§ 21.14) :
1. `sculpted` d'`olive` n'est plus le gabarit de `heavy` (AC-84, AC-102), dans la latitude laissée sur le budget de `sculpted` ;
2. le plancher du nombre d'arêtes intérieures passe de 3 et 100 arêtes de grappe2 (AC-117) à **la moitié du compte mesuré, par feuille et par niveau** (0 pour D Light, qui n'en a aucune), **fixé après mesure** ;
3. la classe « pose » de l'instrument (arêtes déjà vives sur la feuille posée sans relief, dont le relief n'accroît pas le dièdre de plus de 3°) est **ajoutée après mesure**, pour le D extérieur, seuil de 3° compris.

Revue du 2026-12-18 (verdict WARNING, aucun BLOCKER) : correctifs W1 à W5 et N1 à N11 appliqués le même jour, intégrés aux sections qui suivent (empreinte effilée des œils, planchers par cas, borne de la classe « pose », compilateur, renommages). Le dessin et le gabarit ne changent pas.

### 21.11 Travail

Compilateur (`acanthus_leaves_from_drawing.py`, AC-119, AC-123) :
- œil en goutte : clés `axis`, `length`, `width`, exclusives de `radius` ; creux = maximum sur 65 centres le long de l'axe (`EYE_SAMPLES` 64), rayon de width / 2 à un quart de cela (`EYE_TIP_RATIO`), profondeur décroissante vers la pointe ; tracé `--overlay` de la goutte ;
- `_dish` devient le profil à deux paraboles (1 − 2r², puis 2 (1 − r)²) : pente nulle au centre et au bord, dérivée seconde bornée par 4 au lieu de 8 ;
- `relief.lobe.veinlet` (veinules des grappes à lobes), `relief.flute.profile` (`bump` ou `dish`) ;
- refus d'un relief négatif (H < 0 ou Hb < 0), que le lecteur C++ refuse aussi ;
- tête d'œil refusée hors du corps (y > 1) : tête, axe et pointe sont dans la métrique du corps ; seul le rayon de tête est soumis à `EYE_MIN_STEPS`, pas celui de la pointe ;
- refus d'une grappe sans nervure ni ligne de lobe compilée au niveau (le minimum adouci d'une liste vide lève une erreur de dessin, non une `IndexError`) ; `eye_reach`, inutilisée, retirée.

Le dessin de 2e6e82d, compilé par le compilateur modifié, redonne son gabarit à l'octet (`--check` conforme).

Dessin (`acanthus_drawing.json`, AC-118, AC-120, AC-121), produit par un générateur hors dépôt (`lot4/p2/gen_olive.py`, Dt-127), puis mis en forme :
- `olive` : quatre grappes de deux lobes, nervure principale et deux lignes de lobe par grappe, compilées dès `light` ; veinules en `sculpted` ; trois œils en goutte (O1 à O3, `heavy`) à côté des marches T0 à T2 ; sillon de côte `dish` décalé de l'axe ; budget `sculpted` 20 600 ;
- `oliveMinor` : corps du contour d'`olive` jusqu'à l'échancrure (0,464 ; 0,92), son propre bec ensuite ; lignes d'`olive` sans les veinules, sans œil ; budget inchangé.

Gabarit régénéré (`acanthus_leaves.json`, 433 810 octets, deux compilations identiques à l'octet, `--check` conforme) :

| style, niveau | coque (triangles / sommets) | avec la bande | avant (2e6e82d) | h |
|---|---|---|---|---|
| `olive` Light | 1 796 / 900 | 1 876 / 940 | 1 800 / 902, 1 880 / 942 | 0,741 p |
| `olive` Heavy | 10 296 / 5 150 | 10 920 / 5 462 | 10 300 / 5 152, 10 924 / 5 464 | 0,252 p |
| `olive` Sculpted | 20 596 / 10 300 | 21 508 / 10 756 | = Heavy | 0,179 p |
| `oliveMinor` Light | 1 296 / 650 | — | 1 300 / 652 | |
| `oliveMinor` Heavy et Sculpted | 3 000 / 1 502 | — | 2 996 / 1 500 | 0,480 p |

Test (`tu_cgarchi_classical_acanthus_leaf_edges.cpp`, AC-122) : `MeasureLeaf` classe chaque arête de la feuille entière ; `the_lobed_grappe_shades_smoothly_inside` réécrit sur F, E, D intérieur et D extérieur aux trois niveaux ; `DISABLED_leaf_dihedrals_of_a_template_file` mesure un gabarit donné par `CG_ACANTHUS_TEMPLATES` (comptes avant / après).

### 21.12 Mesures

**Plis de plus de 22° par classe** [M, `DISABLED_leaf_dihedrals_of_a_template_file`, classement de la revue (empreinte effilée des œils sans marge, classe « pose » bornée à 3°), mêmes empreintes (`kOliveEyes`) appliquées aux trois gabarits et à tous les niveaux, poses courantes] : 2e6e82d → phase 1 → phase 2.

| feuille | intérieur (max) | bord | empreintes d'œil | marches | bec |
|---|---|---|---|---|---|
| F Heavy | 223 (69,4°) → 203 → **0 (19,9°)** | 187 → 193 → **66** | 190 → 124 → **76** | 400 → 404 → **384** | 82 → 80 → 80 |
| E Heavy | 255 (68,8°) → 237 → **0 (19,7°)** | 179 → 195 → **70** | 190 → 122 → **74** | 402 → 406 → **384** | 64 → 64 → 62 |
| F Sculpted | = Heavy → = Heavy → **0 (17,6°)** | 187 → **94** | 190 → **54** | 400 → **618** | 82 → 112 |
| E Sculpted | = Heavy → **0 (16,9°)** | 179 → **88** | 190 → **70** | 402 → **634** | 64 → 4 |
| F Light | 0 (2,4°) → **0 (2,6°)** | 96 → **60** | 42 → **36** | 78 → **76** | 40 → 38 |
| E Light | 0 (5,5°) → **0 (5,9°)** | 94 → **58** | 44 → **34** | 76 → **70** | 34 → 36 |
| D int. Heavy | 52 (52,2°) → **0 (16,4°)** | 110 → **35** | — | 160 → **112** | 39 → 30 |
| D ext. Heavy | 67 (47,6°) → **0 (21,4°)** | 93 → **37** | — | 160 → **125** | 18 → 8 |
| D int. / ext. Light | 0 → 0 (aucune arête intérieure) | 78 / 73 → **28 / 34** | — | 78 / 86 → **46 / 55** | 25 / 29 → 16 / 19 |

Part des arêtes dans les empreintes d'œil : F / E Heavy 0,112 / 0,106, Sculpted 0,104 / 0,100 (Light, dans l'instrument hors suite seulement, 0,124 / 0,118). Le D extérieur garde 24 arêtes « pose » (aucune à 2e6e82d avec la borne de 3°), déjà vives sur la feuille posée sans relief (38,58° au plus) et accrues d'au plus 2,18° par le relief. En Sculpted, les comptes croissent avec le nombre d'arêtes (14 375 contre 6 994 en F).

Lecture : **hors des empreintes d'œil, l'intérieur de la feuille ne plie plus** (cuillères, sillons, côte, couture de l'axe) ; **dans les empreintes, les creux plient** : sans elles, l'intérieur de F Heavy monte à 34,51° (36 arêtes, grappe1 à grappe3). **Les plis du bord reculent de 60 à 65 %** en Heavy. Les plis des marches baissent un peu en Heavy (400 → 384) et croissent en Sculpted avec le maillage (400 → 618). Sans les creux des œils (gabarit compilé avec `eyes: []`), les empreintes portent 56 / 56 plis en F / E Heavy et 46 / 54 en Sculpted : **les creux en goutte ajoutent 20 / 18 plis en Heavy, 8 / 16 en Sculpted** ; le reste vient des marches que les empreintes recouvrent.

**Ce que l'instrument ne mesure pas** : les fourches de nervure de grappe2 et grappe3 sont dans le creux des œils O2 et O3 (0,26 et 0,49 p de leur tête, rayon de tête 0,7 p) ; celle de grappe1 est à 0,77 p de O1, au bord de son empreinte (`lot4/p2/fork_eye.py`). La goutte effilée ne les en sort pas : ce sont les têtes des œils, posées près des fourches, qui les recouvrent. Faute « minimum simple » (§ 21.15) : les plis qu'elle crée dans grappe1 tombent dans l'empreinte de O1.

Dièdre max de l'intérieur, instrument du test (empreintes en Heavy et Sculpted seulement) : Heavy F 19,90°, E 19,68°, D int. 16,35°, D ext. 21,41° ; Sculpted F 17,64°, E 16,92° ; Light F 2,55° (30 arêtes), E 5,92° (50 arêtes). **Marge mince sur le D extérieur Heavy : 0,59°.** Arêtes intérieures (planchers du test, moitié de ces comptes) : Heavy F 1 738, E 2 082, Di 328, De 304 ; Sculpted F 4 567, E 5 123, Di 328, De 304.

Les comptes du rapport de la phase 2 antérieurs à la revue (capsules de rayon width / 2 + 0,25 p, classe « pose » sans borne) donnaient une hausse des plis aux marches (164 → 188 en F Heavy) : c'était un effet du classement, les capsules recouvrant une partie des marches, plus ou moins selon le gabarit.

Export de la grammaire (`BuildCreaseSplitMesh`, `glb_info.py`) : 296 374 → 269 054 sommets dédoublés aux plis (−9,2 %), indices 1 050 288 inchangés. Confirmation indépendante du recul des plis.

Arêtes vives intérieures du lot 2, plafond entre parenthèses [M, `the_leaf_edges_are_thin`] : Light F 167,97 → 136,45 p (169,65), E 153,86 → 119,98 (155,40) ; Heavy F 342,83 → 186,82 (346,26), E 360,53 → 177,89 (364,14). Murs 0,0705 à 0,0737 de la face (plafond 0,15).

**Garde-fous** [M, binaire de 2e6e82d (copie de 23:37) contre `TU.exe` de la phase 2, même suite `*acanthus*`] :

| garde | avant | après | seuil |
|---|---|---|---|
| `CoreClearance` F / E (heavy) | 0,8394 / 0,6096 | 0,9903 / 0,7701 | ≥ 0 |
| `EnvelopeExcess` F / E (heavy) | −0,231 / −0,284 | −0,230 / −0,283 | ≤ 0 |
| marge de courbure (AC-8), Light / Heavy | 0,1178 / 0,1178 | 0,1178 / **0,1063** | ≥ 0,1 |
| K21, F devant C (heavy) | +1,3779 p | +1,3229 p | ≥ 0 |
| K21, jour latéral C/E | 0,1475 p | **0,0737 p** | ≥ 0,05 |
| J21′ light / heavy | +0,168 / +0,109 p | **+0,088 / +0,097 p** | ≥ 0,05 |
| K7 light / heavy | +0,1678 / +0,1091 p | +0,0876 / +0,0971 p | ≥ 0,05 |
| part visible de la corbeille (K62) light / heavy | 0,0670 / 0,0649 | 0,0671 / 0,0657 | ≤ 0,068 |
| PieceGap min F, E (K62) light / heavy | 0,2354 / 0,1343 | **0,1359** / 0,1433 | ≥ 0,05 |
| K19, `CoreClearance` des D (heavy) | 0,5513 | 0,5983 | ≥ 0 |
| couverture F + E (heavy) | 0,8032 | 0,8023 | — |
| J6, débord max du relief exagéré, F / E Heavy | −0,113 / −0,124 p | −0,113 / −0,124 p | ≤ 0 |

Toutes tenues, sans relâchement. Les marges amincies (J21′ Light, PieceGap Light, jour latéral C/E, marge de courbure Heavy) sont en dette (Dt-126). `CheckFaceFold` : tenu, les tests de pose et de feuille sont verts.

**Budgets** [M, `glb_info.py`, faces des colonnes] : light 96 304 → **96 176** (≤ 110 000), heavy 350 096 → **350 096** (≤ 410 000), sculpted 403 072 → **570 176** (≤ 1 500 000).

**Temps** [M, `DISABLED_build_time_distribution`, médiane de 5 processus en alternance, `lot4/p2/timing_ab_p2.py`], avant → après :

| | Light | Heavy | Sculpted |
|---|---|---|---|
| géométrie de l'ornement | 10,15 → 10,21 ms | 20,05 → 20,47 ms (plafond 30,6) | 20,62 → **26,18** ms |
| colonne | 13,99 → 13,90 ms | 31,07 → 31,27 ms (plafond 47,8) | 33,68 → **44,14** ms |

Light et Heavy : écarts dans les plages des cinq mesures. Sculpted : +5,6 ms d'ornement et +10,5 ms de colonne, coût du gabarit à 20 600 triangles ; pas de plafond `sculpted` (Dt-94, Dt-121).

### 21.13 Captures [V]

Une session sinaia (port 7797, lancée et arrêtée par le script) pour les vues normalisées (`tools/capital_captures.py`, gros plan des feuilles, face, diagonale), une autre pour les agrandissements (`lot4/zoom_shots.py`, avant et après dans la même session) ; avant = `lot4/out_before` (2e6e82d), après = `lot4/p2/out_final` ; colonnes Light, Heavy et Sculpted. Dossier : `captures_lot4/phase2/` (scratchpad de la session). Planches : `planche_gros_plan.png`, `planche_grappe_face.png`, `planche_grappe_biais.png`.

Constats, contre `01.png`, `02.png` et `03.png` :
- **gros plan des feuilles, trois niveaux** : les dents en plume laissent place à des grappes de grands lobes arrondis, quatre par côté, lisibles dès Light. La silhouette se rapproche des doigts arrondis et séparés de `03.png`. En Light, les lobes sont facettés mais se lisent ;
- **agrandissements de face** : les lobes sont des surfaces creuses au dégradé continu ; les facettes claires et sombres de la plume ont disparu de l'intérieur. Les marches de couche restent des murs en dents de scie claires le long de chaque grappe (Dt-124) ;
- **de biais** : les cuillères se lisent comme des creux ; le bord des lobes est arrondi ; les dents de scie des marches restent le défaut le plus visible ;
- **œillets** : on ne les distingue pas comme des gouttes sombres, à la différence de `01.png` (Dt-120) ;
- **côte** : les deux sillons nets de 2e6e82d deviennent un sillon peu marqué ; la côte se lit moins qu'avant, et moins que la côte large à canal de `01.png` (Dt-125) ;
- **Sculpted contre Heavy** : quelques reflets de plus dans les lobes (veinules) ; à l'échelle du gros plan, la différence est faible.

Non vérifiés visuellement : tracés `--overlay` de la feuille entière, colonnades, mode PBR.

### 21.14 Critères d'acceptation

| critère | avant (2e6e82d) | après | preuve |
|---|---|---|---|
| 4 à 5 grappes, deux lobes en cuillère par grappe | 4 grappes en plume | 4 grappes de 2 lobes | [M] dessin, `--check` ; [V] § 21.13 |
| une nervure vers chaque lobe | une nervure par grappe | nervure et deux lignes de lobe, dès `light` | [M] dessin |
| œillets en goutte à côté des marches | aucun | 3 gouttes, à côté de T0 à T2 | [M] dessin ; lecture **non tenue** [V], Dt-120 |
| côte à deux sillons, plus large au pied | deux sillons nets | deux sillons (miroir) qui s'écartent vers le pied, peu marqués | [M] dessin ; lecture **affaiblie** [V], Dt-125 |
| bord de lobe arrondi | dents | arcs tangents ; plis au bord F Heavy 187 → 66 | [M] ; [V] |
| aucun pli de plus de 22° à l'intérieur de la feuille | 223 en F Heavy | 0, F, E, D, trois niveaux, **hors empreintes d'œil, où les creux plient jusqu'à 34,5°** (F Heavy) ; fourches de grappe2 et grappe3 dans ces empreintes, non mesurées | [M] instrument AC-122 |
| plis comptés au bord et dans les œils, avant et après | — | § 21.12 | [M] |
| lecture en grappes au gros plan, trois niveaux | plume | grappes | [V] |
| E = F, D à son échelle | — | tenu | [M] gabarit |
| light : dessin propre et simplifié (décision 3) ; sculpted complet | — | **écart, à soumettre** : `light` n'a pas de dessin propre. C'est le même dessin moins les œils (niveau `heavy`) et les veinules ; `heavy` est `sculpted` moins les veinules ; la simplification ne vient que du filtrage par niveau et du budget (Dt-128) | [M] dessin, gabarit |
| garde-fous | — | tenus, aucun relâchement | [M] § 21.12 |
| budgets | 96 304 / 350 096 / 403 072 | 96 176 / 350 096 / 570 176 | [M] |
| sorties non corinthiennes et corinthiennes `none` identiques à l'octet | — | tenu | [M, `outputs.py`, sha256] |
| contour triangulé exactement, compilation déterministe | — | tenu | [M] |

Assertions changées, à soumettre :
1. `the_compiled_document_has_a_sculpted_level_per_style` (renommé) : `olive` `sculpted` a plus de triangles que `heavy`, le même bec (`capHalfWidth`, `backHeight`) et ses veinules (les extrémités de n0a0 et n3b1 sont des sommets du gabarit `sculpted`, d'aucun gabarit `heavy`) ; `oliveMinor` `sculpted` reste égal à `heavy` (AC-120, AC-121). L'ancienne assertion « `sculpted` = `heavy` » vient de l'étape 1 du lot S (AC-84) ;
2. plancher de l'instrument : de 3 et 100 arêtes intérieures de grappe2 (AC-117) à la moitié du compte intérieur mesuré, par feuille et par niveau, arrondie par défaut, **fixé après mesure** (`InnerFloor`) : Light F 15, E 25, D 0 (aucune arête intérieure) ; Heavy F 869, E 1 041, Di 164, De 152 ; Sculpted F 2 283, E 2 561, Di 164, De 152 (comptes mesurés : Light 30 / 50 / 0 / 0, Heavy 1 738 / 2 082 / 328 / 304, Sculpted 4 567 / 5 123 / 328 / 304) ;
3. classe « pose » : ajoutée après avoir mesuré des arêtes intérieures du D extérieur de plus de 22° sans relief ; bornée à une hausse de 3° au plus avec le relief (`kPoseSlackDeg`, **fixé après mesure** : hausse max 2,18° sur les 24 arêtes concernées), au-delà l'arête reste intérieure.

### 21.15 Fautes injectées

Restauration vérifiée par sha256 après chaque série (dessin 706120da…, gabarit 35e379fb…, compilateur, test de l'instrument : identiques au relevé d'avant les fautes).

Compilateur (`lot4/p2/faults_p2.py`, mutations en mémoire du dessin, contrôle positif d'abord) : **36 fautes, 36 refus au bon motif** (34 avant la revue, plus la tête d'œil dans le bec, à l'intérieur du contour, et la grappe sans nervure ni ligne de lobe compilée). Fautes de la phase 1 reprises, plus : `relief.lobe.veinlet` absent, rayon de veinule nul, profil de sillon inconnu ; goutte avec `radius` en plus, sans `width`, sans `axis`, d'axe nul, de longueur nulle, de largeur négative, à pointe hors du corps, plus étroite que 2 h, œil `light` plus étroit que 2 h light ; relief négatif (œil trop profond) ; `relief` dans un style dérivé.

Instrument (`lot4/p2/guard_loop.py fault`, faute dans le dessin, compilation, build, test, puis restauration ; mesuré avec le classement d'avant la revue) :

| faute | effet mesuré | état |
|---|---|---|
| sillon de côte sur l'axe (`fpad` −1) | intérieur E Heavy 22,18°, D ext. Heavy 29,81°, E Sculpted 24,12° | **rouge** |
| lignes de lobe arrêtées avant le centre, sillon étroit (`lend` 0,35, `vradius` 0,5) | intérieur F Heavy 25,88°, E 26,83°, D ext. 31,26° | **rouge** |
| veinules sur D (`minor_veinlets` 1) | intérieur D ext. Sculpted 22,74° | **rouge** |
| état livré | max 21,41° (D ext. Heavy) | vert |

Contrôles intégrés au test, rouges à chaque passage : F Heavy sans empreinte d'œil, 34,51° (22, 12 et 2 arêtes vives dans grappe1, grappe2, grappe3) ; pointe de 0,5 p sur grappe0, 88,39° (F Heavy), 90,07° (F Sculpted), 52,11° (D ext. Heavy) ; pointe de 0,5 p sur l'arête « pose » la plus pliée sans relief, 72,10° (D ext. Heavy et Sculpted).

Fautes de la revue (`lot4/p2/faults_review.py` et `faults_review2.py` : remplacement dans le compilateur ou le dessin, `--write`, build, test, restauration ; compilateur, dessin, gabarit et test identiques au relevé sha256 d'avant les fautes, puis build final vert) :

| faute | effet mesuré | état |
|---|---|---|
| minimum simple au lieu du minimum adouci (faute de la phase 1, feuille entière) | intérieur F Heavy 22,27° (2 arêtes, grappe3), D ext. Heavy et Sculpted 42,45° (grappe2) ; E Heavy 21,98° ; sans empreinte, 6 plis de plus dans grappe1, recouverts par l'empreinte de O1 | **rouge**, par grappe3 et le D extérieur seulement |
| `olive` Light plus grossier (budget 960, le plus bas accepté ; 900 est refusé) | arêtes intérieures F / E Light 0 / 0 (planchers 15 / 25) | **rouge** |
| `oliveMinor` Heavy et Sculpted deux fois plus grossiers (budget 1 500) | arêtes intérieures Di / De 41 / 38 (planchers 164 / 152) ; De 52,40° | **rouge** |
| œil O2 déplacé de 0,05 en y (0,52 p) dans le dessin, empreinte du test inchangée | intérieur F Heavy 20,91°, E 21,79° | vert : **non vu** |
| œil O2 déplacé de 0,15 en y (1,55 p) | intérieur F Heavy 24,55° | **rouge** |

### 21.16 Valeurs figées changées

Le relief et les comptes de F, E et D changent (dessin neuf), et `sculpted` d'`olive` a son propre gabarit (AC-120) :
- comptes des gabarits et des pièces (`…_template.cpp`, `…_sheet.cpp`, `tu_cgarchi_classical_acanthus.cpp`, `…_reference.cpp`) : valeurs du § 21.11 ; ornement Light 82 656 / 41 488 → 82 528 / 41 424, Sculpted 389 424 / 194 872 → 556 528 / 278 424 ; Heavy inchangé (336 448 / 168 384 : F et E perdent 4 triangles chacune, D en gagne 4) ;
- colonnes et colonnades (`…_reference.cpp`, `…_colonnade.cpp`, `column_grammar_reference_rows.h`) : 96 304 → 96 176 faces Light (48 314 → 48 250 sommets), 403 072 → 570 176 Sculpted ; Heavy inchangé ;
- matrice des colonnes (`tu_cgarchi_column_grammar_references.cpp`) : ligne 21 (Light) faces 96 176, sommets 48 250, indices `0xd32aa1a29c2925e0`, octets des sommets `0xa29c78f18d4f70a9`, volume 66,122277985469083 ; ligne 22 (Heavy) indices `0x1c1a4396ae97f403`, octets `0xb4019305957e0e17`, volume 66,143739844074275, comptes et boîte inchangés ;
- K56 (fleuron), K40 de l'hélice et de la volute : topologie, bits et somme pondérée de chaque ligne (ces empreintes portent F, E et D) ; préfixes Light de l'hélice 33 008 / 65 792 et de la volute 28 592 / 57 024. Les lignes K40 jointives et au relevé sont identiques : le préfixe ne dépend pas du réglage `jointHelices` ;
- **Dt-118** (`DISABLED_ornament_measures_by_rank`), chaque valeur :
  - faces de F, E et D : gabarits de la phase 2 (§ 21.11) ;
  - faces de H, Light 1 096 → 1 074, Heavy 3 996 → 3 962, Sculpted 7 324 → 7 240 : hélices au relevé du lot correctif (AC-111), référence périmée depuis ce lot ;
  - faces de G, Light 1 556 → 2 036 : fleuron du lot correctif (AC-112), même cause ;
  - Sculpted de F et E, 10 300 / 10 924 → 20 596 / 21 508 : AC-120 ;
  - abaque de H, 8,4 → 6,39 p : hélices au relevé (AC-111) ; mesuré +6,3888 p avant et après le lot. Ce contrôle compare désormais H à une mesure, non à une valeur du registre (AC-2 portait 8,4) : Dt-129 ;
  - couverture angulaire totale, 0,9495 → 0,9477 (Light, Sculpted) et 0,9468 (Heavy) : contours de F, E et D de la phase 2 ; couverture F + E Heavy 0,8032 → 0,8023 ;
  - part visible de la corbeille, 0,0670 / 0,0649 → 0,0671 / 0,0657 : idem.

  L'instrument passe (Light, Heavy, Sculpted).
- renommage (revue, N9) : `the_sculpted_level_keeps_the_heavy_pieces_and_refines_the_volutes` devient `the_sculpted_level_keeps_the_d_c_g_pieces_and_refines_f_e_and_the_volutes`, puisque F et E sont aussi affinées (AC-120).

### 21.17 Changements du plan et tests

| § | changement | raison |
|---|---|---|
| en-tête | résumé de la phase 2 du lot 4 | ce § |
| § 5, lot 4 | état : phases 1 et 2 faites | ce § |
| § 6 | budgets et temps après la phase 2 | § 21.12 |
| § 21.8 | décisions de l'utilisateur du 2026-12-18 | consigne de la phase 2 |

Tests [M] (binaire `TU.exe` du 2026-12-18 08:02:16, `cgarchi-cli` 08:02:24, lancés depuis `tu_run`) :
- suite complète : 3 800 tests, 3 788 réussis, 12 sautés (`ImportScad`), aucun échec, 460 s ; après les correctifs de la revue (`TU.exe` du 2026-12-18 08:31:45, `cgarchi-cli` 08:34:51) : 3 800 tests, 3 788 réussis, 12 sautés, aucun échec, 452 s ; dessin et gabarit inchangés (sha256), captures et colonne de référence non refaites ;
- hors suite : `DISABLED_ornament_measures_by_rank` vert (Dt-118 soldée), `DISABLED_leaf_dihedrals_of_a_template_file` (§ 21.12), `DISABLED_build_time_distribution` (§ 21.12) ;
- non-régression [M, `outputs.py`, sha256, contre `lot4/out_before` (2e6e82d)] : colonne et colonnade `none`, ionique, toscan, temples à 6 et 8 colonnes identiques à l'octet ; colonnes et colonnades `light`, `heavy` et `sculpted`, grammaire corinthienne lourde : changées, comme attendu. Colonne de référence par défaut régénérée dans `lot_decisions/out_v4/` (identique à `lot4/p2/out_final/`).

### 21.18 Décisions de l'utilisateur après le lot 4 (2026-12-18)

Sur le rapport de la phase 2, l'utilisateur a tout accepté tel quel :
- **`light` sans dessin propre** (le dessin complet moins les œils et les veinules) : écart à la décision 3 accepté ; Dt-128 close ;
- **valeurs de l'exécutant validées** : quatre grappes par côté, `cup` 0,3, budget `sculpted` 20 600, D sans veinules ni œils, seuils de l'instrument AC-122 (planchers à la moitié du compte mesuré, classe « pose » bornée à 3°). Au registre, AC-118 à AC-123 portent la source « décision de l'utilisateur (2026-12-18) » pour ces valeurs ; Dt-119, Dt-121 et Dt-122 sont soldées. Seules les valeurs sont validées : les exclusions et les limites connues de l'instrument (fourches de nervure dans les empreintes d'œil, petit déplacement d'œil non vu, plis exclus non vérifiés) restent en dette (Dt-123) ;
- **pas de plafond de temps pour `sculpted`** : Dt-94 close, Dt-121 soldée ;
- **défauts visibles acceptés en l'état**, en dette ouverte : œillets peu lisibles (Dt-120), côte peu marquée (Dt-125), marches en dents de scie (Dt-124).

Les assertions 1 à 3 du § 21.14 portent sur des valeurs ainsi validées (AC-120, AC-122). Les autres décisions ouvertes des lots 5 à 7 (§ 17.7, § 18.7, § 19.7) restent ouvertes.

## 22. Lot 8 – mesure, arrêt, puis mouluration haute de l'abaque corinthien (2026-12-18)

### 22.1 Périmètre et décision

Consigne du plan (§ 5, lot 8) : supprimer l'éventail de triangles effilés du dessus de l'abaque (anneaux ou triangulation contrainte) ; acceptation : « plus de triangle d'angle < 5° sur l'abaque » et 0 arête non manifold après `Repair`. Consigne de l'orchestrateur pour le premier passage : mesurer d'abord, sur la colonne complète (`light`, `heavy`, `sculpted`, avec et sans `cornerTendrils` et `jointHelices`), et s'arrêter avant d'implémenter si la construction de l'abaque est partagée avec les autres ordres.

**Premier passage : arrêt.** La construction est partagée (§ 22.2) ; mesures au § 22.3, captures de ce passage dans `captures_lot8/` (scratchpad, session sinaia distincte de celle du § 22.9). Questions soumises : (1) portée d'une nouvelle fermeture : tous les tours, réglage du tour pour le seul corinthien, ou réglage seulement quand l'ornement est construit ; (2) sens de « l'abaque » dans le critère des 5° : dessus seul (16 triangles) ou membres A et B entiers (244) ; (3) test de non-régression `Repair`, le critère étant déjà tenu.

**Décision de l'utilisateur (2026-12-18)** : l'option 4 telle que présentée, « traiter toute la mouluration haute de l'abaque (244 triangles) ; resserrer la grille de révolution », avec le critère du plan (§ 5) : plus de triangle d'angle < 5° sur l'abaque (AC-124).

**Consigne d'exécution de l'orchestrateur**, non validée par l'utilisateur : membres A et B entiers, dessus compris ; corinthien seulement, par un réglage du tour, `none` compris ; toscan, dorique, ionique, composite et temples identiques à l'octet ; aucun triangle < 5° sur A et B (dessus, talon, ressaut du listel, flancs, dessous) à tous les niveaux d'ornement, avec et sans `cornerTendrils` et `jointHelices` (les 13 colonnes) ; 0 arête non manifold avant et après `Repair` ; gardes de l'ornement tenues, arrêt si l'une doit céder ou si l'ornement se déforme visiblement ; budgets du § 6. Ce critère vise les niveaux et réglages d'ornement, non la segmentation ni l'entablement : il est tenu pour eux (§ 22.5) ; la segmentation hors défaut et la colonne avec entablement restent en dette (Dt-132), à soumettre. Tout le reste de ce paragraphe (§ 22.4 et suivants) est **choix de l'exécutant, non validé par l'utilisateur**.

### 22.2 Où l'abaque est construit [V, lecture]

- L'abaque n'est pas une pièce de l'ornement. Ses membres B (`abaco`) et A (cimaise : listel et talon) sont des sommets du profil de la colonne, maillés par le tour `LatheColumnProfile` (`classical_lathe.cpp`). Le dessus est la fermeture du dernier anneau « en éventail depuis l'axe » (bloc « Fermetures en éventail » du même fichier), la même pour tout profil.
- Appelants du tour : `detail::LatheColumn` (`parameterized_classical.cpp`), via le terminal `tour` de la grammaire de la colonne (`DoLathe`, `shape_grammar_column.cpp`), pour les cinq ordres et tous les niveaux d'ornement, `none` compris ; `BuildGreekDoricColumnMesh` (`classical_greek_doric_column.cpp`) pour la colonne dorique grecque des temples (`classical_temple.cpp`). La borne RF5 du raffinement du temple (`RequireAbacusCapWithinBound`, `classical_temple.cpp`) est écrite pour un dessus d'abaque « en éventail que les stations ne raffinent pas ».
- L'ornement lit la grille angulaire du tour (`ReadCapitalTour (profile, LatheAngles (…))`, `classical_acanthus.cpp`), pas la fermeture : changer la seule fermeture ne change pas l'ornement ; changer la grille angulaire le change.

Conséquence : une nouvelle fermeture change le corinthien `none`, les autres ordres et les temples, sauf à la réserver par un réglage du tour (question 1 de l'arrêt, § 22.1).

### 22.3 Mesures avant le changement

Instrument : sonde GoogleTest hors dépôt (`lot8/tu_cgarchi_lot8_probe.cpp`, scratchpad de la session), compilée dans `TU.exe` le temps de la mesure puis retirée ; colonnes par `BuildClassicalColumnMesh` (voie de `cgarchi-cli column`), réglages par défaut (48 segments radiaux, module 1, sans entablement). Angle minimal de chaque triangle en double depuis les sommets float ; triangles du tour classés par bande (z min, z max) à 10⁻³ p près ; dessus = triangles qui portent le dernier sommet du tour (l'axe), valable seulement pour une colonne sans pièce ajoutée.

**Angles, corinthien** [M] (le tour est le même à tous les niveaux : les 6 826 premiers sommets des 12 colonnes ornées sont ceux de la colonne `none`, comparés au bit) :

| bande (y en parties) | membre | angle min | triangles < 5° |
|---|---|---|---|
| 354 (jonction plate C / B) | dessous de B | 8,45° | 0 |
| 354 → 357 | B, flancs | 20,68° | 0 |
| 357 (jonction plate B / A) | ressaut du listel | 2,30° | 20 |
| 357 → 358 | A, listel | 6,57° | 0 |
| 358 → 360, six bandes | A, talon | 1,25° | 208 (16, 32, 56, 56, 32, 16) |
| 360, dessus (éventail, 56 triangles) | A | **3,70°** | **16** |

Tout le tour : 0,43°. Contour du dessus : 56 sommets, angle intérieur minimal **41,27°** (aux cornes, r 36 p), les autres au-delà de 180° (côtés concaves) : rien dans le contour n'interdit une triangulation du dessus à angles ≥ 5° [M pour les angles du contour ; H pour la triangulation, non construite]. Les triangles effilés des flancs viennent des bandes du tour : vers la corne, deux angles consécutifs de la grille (37,5° et 45°, r 26,90 et 36,00 p) sont à 9,97 p l'un de l'autre [M, calcul sur ces rayons], contre 0,18 à 0,47 p de hauteur pour les bandes du talon ; un nouveau dessus ne les retire pas.

Autres ordres [M, même sonde] : toscan et dorique, dessus en éventail de 48 triangles, angle min 7,50°, aucun < 5° ; tout le tour 3,56° (toscan) et 0,63° (dorique). Ionique et composite : la colonne porte des pièces ajoutées après le tour (volutes), si bien que le dernier sommet n'est pas l'axe ; leurs chiffres de dessus ne sont pas valables et ne sont pas rapportés.

**Non manifold** [M, `Mesh::CountNonManifold` (par indices) puis `Mesh::Repair ()` (soudure à `DefaultWeldTolerance`), `GetTopologicIssues` après] :

| colonne | faces | avant, par indices | avant, sommets soudés | après `Repair` | bords après |
|---|---|---|---|---|---|
| `none` | 13 648 | 0 | 0 | 0 | 0 |
| `light` (vrilles 0/1 × jointives 0/1) | 96 176 à 98 528 | 0 | 0 | 0 | 0 |
| `heavy` (idem) | 350 096 à 359 072 | 0 | 0 | 0 | 0 |
| `sculpted` (idem) | 570 176 à 579 552 | 0 | 0 | 0 | 0 |

Aucune face dégénérée, en double ou opposée retirée ; l'ornement seul (sommets après ceux du tour) rend aussi 0 partout. **Le critère `Repair` est déjà tenu** : aucune arête non manifold à corriger, ni sur l'abaque ni ailleurs. Contrôle positif de la sonde : une face ajoutée sur une arête du tour rend 1 arête non manifold avant et après `Repair` (2 bords).

### 22.4 Implémentation (AC-125 à AC-128)

- **Réglage** : `LatheOptions::refinement`, `std::optional<LatheRefinement>` (premier et dernier anneau fins, corde maximale `maxChord`, pas du dessus `topStep`, `classical_lathe.h`). Absent, `LatheColumnProfile` suit son chemin d'avant (le binaire « avant » du § 22.7, même source avec le réglage retiré, rend les empreintes corinthiennes d'avant au bit [M]). `detail::LatheColumn` le pose par `AbacusMouldingRefinement (order, profile)` (`classical_acanthus.cpp`) : du dernier sommet de B (`B · abaco`) au dernier sommet de A (talon de la cimaise) si `HasAcanthusData (order)`, c'est-à-dire pour le corinthien de Vignole ; `std::nullopt` sinon. `BuildGreekDoricColumnMesh` ne le pose pas. Le terminal `tour` de la grammaire reçoit des réglages sans niveau d'ornement (`CloseSettings`) : le tour est le même à tous les niveaux, `none` compris [V, faute F8 du § 22.8].
- **Grille fine** (`RefinedLatheAngles`) : chaque secteur de la grille grossière (`LatheAngles`) est coupé en n parts égales en angle, n = max sur les anneaux fins de ⌈corde / `maxChord` − 10⁻⁹⌉ ; les angles grossiers restent ; 168 angles au lieu de 56 au défaut. `maxChord` borne la corde du secteur divisée par n (1,47 p au plus au défaut), pas chaque sous-corde : les parts étant égales en angle, les sous-cordes vont jusqu'à 2,26 p (anneau du dessus, vers les cornes ; 1,61 p sur l'anneau du haut de B) [M, § 22.12]. Le pied de B reste grossier : le flanc de B se gauchit vers les cornes (haut sur l'arc jusqu'à 0,32 p en retrait de la corde du pied, sur 3 p ; triangles inclinés au plus de 2,82° sur la verticale), sans effet visible au rendu ombré [M, V, § 22.12].
- **Bandes** : entre deux anneaux grossiers, triangulation d'avant ; sinon, secteur grossier par secteur, programmation dynamique qui maximise l'angle minimal (`TriangulateStrip`), égalités à 10⁻⁹ près pour que la topologie ne dépende pas du dernier bit (AC-126, Dt-134). Les flancs de B (pied grossier, haut fin) font la transition ; les jonctions plates partagent leurs sommets entre grilles différentes.
- **Dessus** : anneaux décalés vers l'intérieur, de pas `topStep`, une chaîne par face de corne à corne, éventail final depuis l'axe ; un dessus raffiné qui n'est pas un carré concave creusé est refusé (AC-127). Rotations exactes d'un quart de tour, zéros rendus +0,0 (sinon l'oracle codé à la main compte 10 −0,0 de plus par ligne corinthienne, § 22.6).
- **Ornement** : il lit toujours le tour sur la grille grossière (`ReadCapitalTour (profile, LatheAngles (…))`) : octets inchangés (§ 22.5). Le commentaire de `CapitalTour` (`classical_acanthus_detail.h`) le dit, avec la position relative des deux surfaces.
- **Valeurs** (AC-125), fixées après balayage du prototype `lot8/proto2.py` (hors dépôt ; ses comptes de zone égalent ceux du C++ pour le couple retenu, 3 920) :

| corde (p) | pas du dessus (p) | triangles A + B | angle min | remarque |
|---|---|---|---|---|
| 1,5 | 1,5 | 4 544 | 7,91° | essayé en C++ : colonne `light` 99 560, colonnade `light` à 3 colonnes 300 996 > 300 000, le bandeau K61 apparaîtrait |
| 1,6 | 1,92 | 4 160 | 7,91° | |
| **1,5** | **2,0** | **3 920** | **7,91°** | **retenu** : corde de secteur / n ≤ 1,5 p (sous-cordes jusqu'à 2,26 p), dessus 912 triangles à 8,61° |
| 1,5 | 2,2 | 3 792 | 7,65° | |
| 1,5 | 2,5 | 3 640 | 6,57° | |
| 1,7 | 1,7 | 3 952 | 6,64° | grille latérale plus grossière |

Le minimum de 7,91° vient du talon (bande 359,0 → 359,18) et ne dépend que de la corde. Le pas du dessus est choisi pour que la colonnade `light` à 3 colonnes reste sous le seuil du bandeau (3 × 98 936 + 2 316 = 299 124, marge 876 faces).

### 22.5 Mesures après le changement

Instrument : sonde du § 22.3 (`lot8/tu_cgarchi_lot8_probe_after.cpp`, hors dépôt, compilée le temps de la mesure puis retirée), même classement par bande ; zone A + B = triangles du tour entièrement à la hauteur du pied de B ou au-dessus.

**Angles, corinthien** [M] (le tour est le même aux 13 colonnes : préfixe égal au bit à la colonne `none`) :

| bande (y en parties) | membre | triangles | angle min avant | angle min après | < 5° après |
|---|---|---|---|---|---|
| 354 (jonction plate C / B) | dessous de B | 96 | 8,45° | 8,45° | 0 |
| 354 → 357 | B, flancs | 224 | 20,68° | 9,57° | 0 |
| 357 (jonction plate B / A) | ressaut du listel | 336 | 2,30° | 17,71° | 0 |
| 357 → 358 | A, listel | 336 | 6,57° | 28,67° | 0 |
| 358 → 360, six bandes | A, talon | 6 × 336 | 1,25° | 7,91° (16,75 ; 13,50 ; 8,48 ; 7,91 ; 11,52 ; 13,64) | 0 |
| 360, dessus | A | 912 | 3,70° | 8,61° | 0 |

Zone : 1 160 triangles, min 1,25°, 244 sous 5° avant ; **3 920 triangles, min 7,91°, aucun sous 5° après**, aux 13 colonnes (`none`, puis `light`, `heavy`, `sculpted` × `cornerTendrils` × `jointHelices`).

**Non manifold** [M, puis test du § 22.8] : 0 arête par indices, 0 avant et 0 après `Repair` (sommets soudés), aucune face retirée, aucun bord, sur les 13 colonnes.

**Faces** [M] :

| colonne | avant | après |
|---|---|---|
| `none` | 13 648 (6 826 sommets) | 16 408 (8 206 sommets) |
| `light` (vrilles × jointives) | 96 176 à 98 528 | 98 936 à 101 288 |
| `heavy` | 350 096 à 359 072 | 352 856 à 361 832 |
| `sculpted` | 570 176 à 579 552 | 572 936 à 582 312 |

+2 760 faces et +1 380 sommets par colonne corinthienne, tous dans le tour ; plafonds du § 6 tenus (110 000, 410 000, 1 500 000).

**Ornement et gardes** : octets de l'ornement (sommets après ceux du tour, indices de faces ramenés au tour) identiques entre le binaire « avant » et le binaire « après » sur 24 configurations (piédestal 0 / 1 × `light`, `heavy`, `sculpted` × vrilles × jointives) [M, sonde `DISABLED_ornament_bytes`] ; l'ornement n'a donc pas bougé et ses gardes (CoreClearance, EnvelopeExcess, CheckFaceFold, marge de courbure, K21, J21′ / K7, K62, PieceGap) rendent les mêmes valeurs ; leurs tests passent dans la suite finale [V, § 22.11]. Aucune garde n'a cédé. Position des surfaces : aucun sommet fin devant la corde grossière que lit l'ornement (écart max 7·10⁻¹⁵ p) ; retrait du maillage fin jusqu'à 0,61 p dans le secteur 37,5° → 45° vers les cornes, au plus 0,024 p ailleurs [M, prototype `lot8/front_check.py`, `lot8/front_by_angle.py`] ; sous les sommets de l'ornement à moins de 0,25 p de la surface grossière (288 en `light`, 440 en `heavy` et `sculpted`, tous au fleuron), retrait supplémentaire au plus 0,0104 p [M, sonde `DISABLED_ornament_gap`, surface fine approchée par interpolation des anneaux] (Dt-133).

**Hors réglages par défaut** [M, même sonde, zone par hauteur, avant → après ; Dt-132] :

| réglage | angle min avant | angle min après | < 5° après |
|---|---|---|---|
| 8 ou 16 segments radiaux, 2 ou 6 segments de courbe | 0,75° à 1,31° | 3,91° | 24 |
| 8 à 48 segments radiaux, 12 segments de courbe | 0,32° à 0,54° | 2,10° à 3,05° | 408 à 656 |
| 8 à 256 segments radiaux, 32 segments de courbe | 0,05° à 0,42° | 0,40° à 1,38° | 7 472 à 9 960 |
| 96 segments radiaux | 0,05° | 0,40° | 200 à 9 960 |
| 256 segments radiaux, 2 à 12 segments de courbe | 0,42° | 2,50° | 72 à 136 |
| entablement (avec ou sans piédestal) | 1,25° | 2,87° | 40 |
| piédestal et cannelures (toutes pièces de la tranche) | 0,03° | 0,08° | 3 020 |

Partout mieux qu'avant, nulle part tenu hors du défaut. Avec l'entablement, le dessus de l'abaque n'est pas le dernier anneau : pas de dessus en anneaux, la jonction avec l'architrave mêle les deux grilles.

**Autres ordres et temples** [M] : lignes figées non corinthiennes de la matrice des colonnes (comptes, FNV des indices, octets des sommets sous MSVC) inchangées et vertes ; sorties de `lot_decisions/out_v6/` (`outputs.py`, 13 sorties) : `column_ionique`, `column_toscan`, `temple_6` et `temple_8` identiques à l'octet à `out_v5/` (sha256), les 9 sorties corinthiennes changent. Le test `only_the_vignole_corinthian_refines_its_lathe` compare au bit le tour de chaque colonne non raffinée (toutes sources et ordres disponibles) et de la colonne dorique grecque au tour sans réglage.

### 22.6 Valeurs figées changées

Aucune assertion relâchée ni réécrite : seules des valeurs changent, toutes pour la même cause (tour corinthien de Vignole : +1 380 sommets, +2 760 faces sans entablement ; +1 008 sommets, +2 016 faces avec entablement, où le dessus de l'abaque n'est pas fermé en anneaux ; coordonnées et volume du tour) ; les comptes de l'ornement par type de pièce et par niveau (82 528, 336 448, 556 528 faces) sont inchangés.

| fichier | valeurs | avant → après |
|---|---|---|
| `tu_cgarchi_classical_acanthus.cpp` | colonne `none` (5 assertions) | 13 648 faces / 6 826 sommets → 16 408 / 8 206 |
| `tu_cgarchi_classical_acanthus_reference.cpp` | `kColumnNone`, colonnes ornées (et leur commentaire) | {13 648, 6 826} → {16 408, 8 206} ; 96 176 / 48 250 → 98 936 / 49 630 ; 350 096 / 175 210 → 352 856 / 176 590 ; 570 176 / 285 250 → 572 936 / 286 630 |
| `tu_cgarchi_classical_colonnade.cpp` | 8 empreintes de l'ordre 3 (comptes, volume, boîte, somme pondérée) ; `kColumnFaces` de K61 et son commentaire | p. ex. 6 826 / 13 648 → 8 206 / 16 408 ; {96 176, 350 096, 570 176} → {98 936, 352 856, 572 936} ; bandeau K61 inchangé (absent à N = 3 `light`, 299 124 faces) |
| `tu_cgarchi_classical_column.cpp` | colonne corinthienne de référence | {6 826, 13 648, 65,7266} → {8 206, 16 408, 65,7183} |
| `tu_cgarchi_column_grammar_references.cpp` | lignes corinthiennes de Vignole de la matrice (sans ornement × piédestal × entablement, `light`, `heavy`) : comptes, FNV des indices et des sommets, volume | 6 lignes |
| `column_grammar_reference_rows.h` | comptes de sommets des mêmes 6 lignes | 6 826 → 8 206 ; 10 186 → 11 566 ; 11 194 → 12 202 ; 14 554 → 15 562 ; 48 250 → 49 630 ; 175 210 → 176 590 |

Le test des −0,0 de l'oracle codé à la main (`the_negative_zeros_of_the_frozen_rows_are_counted`) a d'abord compté 10 −0,0 de plus par ligne corinthienne (rotations d'un quart de tour du dessus) : corrigé dans le produit (zéros rendus +0,0), ses valeurs attendues (34 et 72) sont inchangées.

### 22.7 Temps [M]

Protocole du § 6 : `DISABLED_build_time_distribution`, médiane de 31 appels, 5 processus par binaire en alternance ; binaire « avant » = même source avec le réglage retiré de `detail::LatheColumn` (empreintes d'avant vérifiées au bit), binaire « après » = produit livré. Script `lot8/timing_ab8.py` (hors dépôt). Médiane des médianes [min – max] :

| niveau | ornement avant | ornement après | colonne avant | colonne après |
|---|---|---|---|---|
| `light` | 10,06 | 10,11 | 13,74 | 15,38 |
| `light`, vrilles | 10,22 | 10,32 | 13,98 | 15,59 |
| `heavy` | 19,79 [19,72 – 19,84] | 19,75 [19,70 – 20,00] | 30,75 [30,57 – 31,93] | 32,18 [32,05 – 32,65] |
| `heavy`, vrilles | 20,19 | 20,20 | 31,50 | 32,87 |
| `heavy`, jointives | 19,95 | 19,91 | 30,80 | 32,13 |
| `sculpted` | 25,62 | 25,46 | 43,03 | 44,32 |
| `sculpted`, vrilles | 25,82 | 25,75 | 43,41 | 44,53 |

ms. L'ornement ne change pas ; la colonne prend 1,0 à 1,6 ms (tour raffiné). Plafonds `heavy` tenus : ornement 19,75 ≤ 30,6 ms, colonne 32,18 ≤ 47,8 ms ; `sculpted` sans plafond (§ 21.18).

### 22.8 Tests et fautes injectées

Nouveau fichier `test/tu_cgarchi_classical_abacus_moulding.cpp` :
- `the_abacus_moulding_has_no_triangle_under_five_degrees` : 13 colonnes, préfixe du tour égal au bit à la colonne `none`, zone A + B non vide, des triangles sur le dessus, angle min ≥ 5° ;
- `the_columns_have_no_non_manifold_edge_before_and_after_repair` : 0 arête non manifold par indices, avant et après `Repair`, aucune face retirée, aucun bord ;
- `only_the_vignole_corinthian_refines_its_lathe` : réglage présent pour le seul corinthien de Vignole, tour des autres colonnes (toutes sources et ordres disponibles, au moins 10) et de la colonne dorique grecque égal au bit au tour sans réglage ;
- `an_invalid_refinement_is_refused` : anneaux hors du profil, premier anneau 0, premier après le dernier, corde et pas du dessus nuls, négatifs, NaN ou infinis, dessus carré du toscan.

Fautes injectées dans le produit, une à la fois (script `lot8/faults8.py`, hors dépôt), chacune reconstruite et suivie des quatre tests, source restaurée et vérifiée par sha256 (trois fichiers, identiques au relevé d'avant les fautes) [M] :

| faute | tests rouges (lignes) |
|---|---|
| F1 dessus en éventail malgré le raffinement | 5° (160), non manifold (bords, 182), refus du dessus carré (278) |
| F2 réglage retiré de `LatheColumn` | 5° (160), partage (216) |
| F3 réglage posé sur tous les ordres | partage (216, 12 colonnes) |
| F4 réglage posé sur la colonne dorique grecque | partage (226) |
| F5 triangle dupliqué dans une bande raffinée | non manifold : par indices (174), avant `Repair` (177), faces retirées (179) |
| F6 premier anneau 0 accepté | refus (255) |
| F7 troisième face sur une arête d'une bande raffinée | 5° (160), non manifold (174, 177, **après `Repair` 178**, 182) |
| F8 réglage conditionné au niveau d'ornement | 5° (160), partage (216) : jamais actif, le terminal `tour` ne voit pas le niveau |
| F9 dessus raffiné hors du plan du dessus | dessus présent (159) |
| F10 dernier anneau du profil refusé | les trois tests qui construisent la colonne (exception) |
| F11 dernier anneau hors du profil accepté | refus (258) |
| F12 premier anneau après le dernier accepté | refus (261) |
| F13 corde non finie ou ≤ 0 acceptée | refus (266, 4 valeurs) |
| F14 pas du dessus non fini ou ≤ 0 accepté | refus (269, 4 valeurs) |
| F15 colonne dorique grecque raffinée (corde fine) | partage (226, 227) |

Assertions **non vues rouges** par une faute du produit, toutes préconditions de l'instrument : réglage présent pour la colonne `none` (129 ; F2 retire le réglage de `LatheColumn`, pas d'`AbacusMouldingRefinement`) ; préfixe du tour égal entre niveaux (138 ; F8 montre que le niveau n'atteint pas le tour) ; zone non vide (158) ; au moins 10 colonnes comparées (219) ; réglage valide accepté (252 ; F10 fait lever la construction avant). Un triangle dupliqué (F5) ne rend pas l'assertion « après `Repair` » rouge : `Repair` le retire, l'assertion des faces retirées (179) le voit ; une troisième face distincte (F7) la rend rouge.

### 22.9 Captures [V]

Une session sinaia (port 7797, lancée et arrêtée par `lot8/top_shots8.py`, hors dépôt ; la session de l'utilisateur n'est pas touchée) ; colonnes `none` et `heavy` de `lot_decisions/out_v5/` (avant) et `out_v6/` (après) ; vues : dessus, dessus en fil de fer, corne en fil de fer, fil de fer normalisé, gros plan des feuilles, cimaise à la corne en fil de fer. Dossier : `captures_lot8/session2/` (scratchpad de la session).

Constats : en fil de fer, l'éventail de 56 rayons du dessus devient des anneaux concentriques réguliers ; en ombrage neutre, le dessus reste une surface plane uniforme, indiscernable de l'avant ; **gros plan des feuilles identique à l'octet avant et après** (PNG, `none` et `heavy`) : l'ornement n'a pas bougé.

### 22.10 Décisions à soumettre

1. **Valeurs de la grille** (AC-125) : corde 1,5 p, pas du dessus 2,0 p ; le pas a été choisi pour garder la colonnade `light` à 3 colonnes sous le seuil du bandeau K61 (marge 876 faces).
2. **Critère tenu seulement aux réglages par défaut** (Dt-132) : faut-il l'étendre aux autres segmentations et à la colonne avec entablement ?
3. **Raffinement réservé à Vignole, ornement sur la grille grossière** (AC-128, Dt-133).
4. **Portabilité GCC** (Dt-134) : à lire sur le job `ci-linux` après le commit.
5. **Critère d'exécution** (§ 22.1) : il venait de la consigne de l'orchestrateur ; faut-il l'étendre à la segmentation et à l'entablement (Dt-132) ?
6. **Bornes** AC-128 (retrait 0,011 p sous l'ornement) et AC-129 (65 536 angles, 4 194 304 sommets au dessus), fixées par l'exécutant.

Dette : Dt-130 et Dt-131 soldées ; Dt-132 à Dt-135 ouvertes (`debt_cgarchi.md` § 12.11). Registre : AC-124 (décision de l'utilisateur pour l'option 4 et le critère du plan ; périmètre d'exécution : consigne de l'orchestrateur), AC-125 à AC-129 (choix de l'exécutant, non validés). Réponses de l'utilisateur au § 22.13.

### 22.11 Changements du plan et vérifications

| § | changement | raison |
|---|---|---|
| en-tête | résumé du lot 8 fait | ce § |
| § 5, lot 8 | état : fait | ce § |
| § 6 | faces et temps après le lot 8 | § 22.5, § 22.7 |
| § 7 | lot 8 fait | ce § |

Vérifications [M] : sonde retirée (`TU.exe` et `cgarchi-cli` reconstruits deux fois, aucune entrée `lot8_probe` dans `--gtest_list_tests`). Suite complète (`TU.exe` sans la sonde, lancé depuis `tu_run`) : `TU.exe` du 2026-12-18 19:36:10, 3 804 tests (3 800 et les 4 du nouveau fichier), 3 792 réussis, 12 sautés (`ImportScad`), aucun échec, 446 s.

### 22.12 Revue du 2026-12-18 et correctifs

Verdict WARNING, aucun BLOCKER. Tout est traité ; **aucune assertion relâchée ni réécrite**, aucune valeur figée changée ; les sorties par défaut sont identiques à l'octet (valeurs figées vertes au bit sous MSVC ; `lot_decisions/out_v6r/` identique à `out_v6/`, et ses sorties non corinthiennes à `out_v5/`, sha256) [M].

| point | correctif | mesure ou preuve |
|---|---|---|
| W1 | `AbacusMouldingRefinement` rend `std::nullopt` si le profil ne porte pas exactement une fois chacun des membres B et A avec un sommet, ou si A précède B : le terminal `tour` ne lève plus sur un profil partiel et rend le tour d'avant | test `a_partial_vignole_corinthian_profile_keeps_the_plain_lathe` (chapiteau absent, filtré `hors_module`, empilé deux fois) ; rouge sur la version qui lève (R1) |
| W2 | commentaire de `maxChord` et doc de `RefinedLatheAngles` corrigés ; § 22.4 corrigé | sous-corde max 2,26 p (anneau 360, vers 224°), 1,61 p au haut de B, 1,83 p sur le listel, 1,87 à 2,26 p sur le talon ; corde de secteur / n ≤ 1,47 p [M, sonde] |
| W3 | règle d'orientation des bandes planes dans `TriangulateStrip` (AC-126) ; test de validité | `the_refined_lathe_is_valid_in_every_segmentation` : `ValidateMesh` valide (auto-intersections comprises) et 0 non manifold après `Repair`, 8 / 16 / 48 / 256 segments × piédestal × entablement ; la règle ne change aucune sortie (R2 sans effet, Dt-135) |
| W4 | mesuré, dit dans AC-125 et au § 22.4 | flanc de B : triangles inclinés au plus de 2,82° sur la verticale, haut de B jusqu'à 0,32 p en retrait de la corde du pied sur 3 p (6,2° si l'on rapporte ce retrait à la hauteur) [M] ; captures ombrées et fil de fer de la corne, avant / après, une session (`captures_lot8/session3/`) : rien de visible ; 200 à 330 pixels sur 138 250 diffèrent de plus de 16 niveaux, au bord des silhouettes [V, M] |
| W5 | § 22.1 et AC-124 réécrits : l'utilisateur a choisi l'option 4 telle que présentée, avec le critère du plan ; le reste vient de la consigne de l'orchestrateur | — |
| W6 | test `the_refined_lathe_stays_close_under_the_ornament`, borne 0,011 p (AC-128, Dt-133) | 288 (`light`) et 440 (`heavy`, `sculpted`) sommets d'ornement à moins de 0,25 p, tous au fleuron ; retrait max 0,01041 p ; rouge si le pied de B est raffiné (R3, 12 colonnes) |
| W7 | marges de 10⁻⁹ xc sur les arrêts du dessus ; risque FMA consigné (AC-127, Dt-134) | au défaut : comptes bruts 21,56 ; 17,81 ; 14,69 ; 11,92 ; 9,40 ; 7,05 ; 4,82 ; 2,69 ; 0,64 (arrêt), xc − R = 0,64 p au 9e anneau [M] |
| N1 | bornes `kMaxRefinedAngles` (65 536) et `kMaxRefinedTopVertices` (4 194 304), testées avant toute conversion ou allocation (AC-129) ; plus de `long` | refus testés : corde 10⁻³ et 10⁻¹² p, pas 0,01 et 10⁻¹² p ; R7 (borne de la grille retirée) : `bad_alloc` et test rouge ; R8 : rouge ; R9 (total du dessus retiré) : délai de 300 s dépassé |
| N2 | messages préfixés par l'appelant (`RefineAngles` interne reçoit son nom) ; premier anneau 0, premier après le dernier, dernier hors du profil, corde, pas : un message chacun | messages exacts au test des refus ; rouge sur R5 (préfixe) et R6 (premier après le dernier) |
| N3 | fermeture du dessus isolée (`CloseRefinedTop`, anneaux comptés puis construits) ; `fineToCoarse` en `std::optional<std::size_t>` ; sortie de `RefinedLatheAngles` en `RefinedAngles` | sorties identiques à l'octet |
| N4 | § 22.6 : lignes avec entablement à +1 008 sommets / +2 016 faces | 12 202 − 11 194 et 24 400 − 22 384 |
| N5 | Dt-132 harmonisée avec le § 22.5 | remesuré : 32 segments de courbe, 0,68° (8, 16), 0,98° (48), 0,40° (96), 1,38° (256) ; valeurs inchangées par la revue |
| N6 | Dt-133 : seul le corinthien de Scamozzi est concerné ; Palladio, Serlio et Vitruve corinthiens ne se construisent pas | liste figée au test du partage |
| N7 | liste des configurations figée : constructibles Vignole et Scamozzi (cinq ordres), Serlio (toscan, dorique), Palladio (toscan) = 13 ; les 11 autres refusées ; pas de composite chez Vitruve | `only_the_vignole_corinthian_refines_its_lathe` |

Fautes injectées (script `lot8r/faultsR.py`, hors dépôt ; chaque source restaurée et vérifiée par sha256) :

| faute | tests rouges |
|---|---|
| R1 profil partiel refusé (version qui lève) | profil partiel |
| R2 règle d'orientation des bandes planes retirée | **aucun** (Dt-135) |
| R3 pied de B raffiné | 5° ; retrait sous l'ornement (12 colonnes) |
| R4 corde fine 0,5 p | 5° |
| R5 préfixe de l'appelant perdu | refus |
| R6 premier après le dernier non distingué | refus |
| R7 borne de la grille fine retirée | refus (`bad_alloc`) |
| R8 borne de segments par face retirée | refus |
| R9 borne du total du dessus retirée | délai de 300 s dépassé (construction de plus de 4 millions de sommets) |

Assertions neuves non vues rouges par une faute du produit : `near > 0` du test de retrait (précondition de l'instrument) ; sous R1, chacune des trois variantes du profil partiel est rouge (exception de la version qui lève).

Temps (même protocole que le § 22.7, binaire du § 22.7 contre binaire révisé) : ornement `heavy` 20,05 → 19,75 ms, colonne `heavy` 32,31 → 31,91 ms, colonne `sculpted` 44,39 → 44,47 ms : pas d'écart au-delà de la dispersion [M].

Suite complète après la revue (`TU.exe` sans sonde, lancé depuis `tu_run`) : `TU.exe` du 2026-12-18 20:32:58, 3 807 tests (3 804 et les 3 nouveaux de la revue), 3 795 réussis, 12 sautés (`ImportScad`), aucun échec, 466 s.

### 22.13 Décisions de l'utilisateur après le lot 8 (2026-12-18)

Sur le rapport du lot 8 (§ 22.10), l'utilisateur a tout accepté tel quel :
- **critère tenu seulement aux réglages par défaut** (questions 2 et 5) : accepté en l'état ; Dt-132 close ;
- **valeurs de l'exécutant validées** (questions 1 et 6) : grille (corde de secteur / n ≤ 1,5 p, pas du dessus 2,0 p, AC-125), bandes (AC-126), dessus en anneaux (AC-127), borne de 0,011 p sous l'ornement (AC-128), bornes de 65 536 angles et 4 194 304 sommets et messages (AC-129). Au registre, AC-125 à AC-129 portent la source « décision de l'utilisateur (2026-12-18) » ;
- **raffinement réservé à Vignole, ornement sur la grille grossière** (question 3) : accepté en l'état ; Dt-133 close ;
- **pas de test direct de la règle d'orientation des bandes planes** : accepté en l'état ; Dt-135 close.

**Dt-134 (portabilité GCC, question 4) reste ouverte** jusqu'à lecture du job `ci-linux`. Les décisions des lots 5 à 7 sont consignées au § 23.

## 23. Clôture du plan (2026-12-18)

### 23.1 État des lots

| lot | état |
|---|---|
| 0, S (étape 1), 2, 3, P, 5, 6, 7, correctif, 4, 8 | faits (§ 12 à § 22) ; décisions de l'utilisateur consignées (§ 13.1, § 15.1, § 16.9, § 20.1, § 21.18, § 22.13, § 23.2) |
| 1 (normales) | reporté (§ 7) |

### 23.2 Décisions de l'utilisateur (2026-12-18) sur les lots 5 à 7 et le lot correctif

Réponses explicites aux questions des § 17.7, § 18.7 et § 19.7 :
- **lot 5** : volutes à 31,16 p, corne non atteinte, écart accepté (décision 1, Dt-90 close) ; pose de l'exécutant R 27,5 / ∓ 4,5° au lieu de C1 validée (décision 4, AC-100, Dt-93 close) ; section en U (`rimWidth` 0,2, `rimHeight` 0,175, `channelDepth` 0,2, `stemRelief` 0,1), `eyeProjection` 0,3 et `sculpted` plus fin validés (décision 7 close, AC-98, AC-99, AC-102, Dt-96 soldée) ; listel et canal peu marqués acceptés en l'état (Dt-95 close) ;
- **lot 6** : valeurs AC-104 à AC-106 et seuils K69 / K70 validés (décision 4, Dt-99 soldée) ; `footGap` −1 du D extérieur accepté, le jour D / D restant couvert par les tests (décision 2, Dt-100 close) ; pas d'éventail des D, plafond du mur du D intérieur gardé à 0,11 (décision 5, Dt-102 close, Dt-75) ; bords des tiges raides mais cachés acceptés (Dt-103 close) ;
- **lot 7 et lot correctif** : fleuron sans débord au-dessus de l'abaque accepté (décision 1, Dt-104 close) ; assertions réécrites du fleuron validées (décision 3, Dt-106 soldée) ; forme de la vrille validée (décision 4, AC-109, Dt-107 soldée) ; réglage `jointHelices` (noms, textes, valeurs, AC-111) et fleuron plat et ondulé (loi, valeurs, seuils, AC-112) validés (Dt-110, Dt-111 soldées).

Au registre, AC-98, AC-99, AC-100, AC-102, AC-104, AC-105, AC-106, AC-108, AC-109, AC-111 et AC-112 portent en tête « validé par décision de l'utilisateur (2026-12-18) ».

### 23.3 Ce qui reste ouvert

Recommandation de l'orchestrateur, appliquée sur délégation de l'utilisateur (2026-12-18) :
- **Dt-91** (reste, réglage `jointHelices` activé seulement : marges minces de K30 et K39, débord) : ouverte, sans travail, le réglage étant désactivé par défaut ;
- **lot 1** (normales) : reporté, sans effet sur le rendu sinaia ; Dt-68 ouverte ;
- **Dt-134** (portabilité GCC) : ouverte jusqu'à lecture du job `ci-linux` ;
- **Dt-108, Dt-109, Dt-120, Dt-124, Dt-125** : dette ouverte.

Dette : `debt_cgarchi.md` § 12.12.
