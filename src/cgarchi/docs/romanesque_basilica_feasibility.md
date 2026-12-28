# Basilique romane charpentée : étude de faisabilité

> Étude du 2026-12-28. **Décisions de l'utilisateur (2026-12-28)** : piste B (nouvelle grammaire) et les quatre défauts du § 7 : pente 0,4, une seule abside, pas de clocher, dosserets présents et réglables à 0. Première version : lots B0 à B4.

Statuts : [V] lu dans le code ou la source, avec référence ; [M] mesuré, instrument nommé ; [H] hypothèse à exécuter ; [E] estimation. **R** = `C:\home\doc\papers\Architecture\Roman\README.md`, dont les statuts propres ([T] texte, [F] figure, [D] déduit) sont notés R[T], R[F], R[D].

## 1. Résumé

**Verdict : faisable. L'essentiel s'assemble déjà avec la bibliothèque `roman` actuelle, sans C++.**

Une grammaire d'essai de 50 pièces et 11 148 faces donne :
- nef, grandes arcades, bas-côtés, appentis, solins ;
- façade à épaules, abside, contreforts.

Résultats [M], avec `cgarchi-cli` Release du 28/12 et deux scripts de contrôle sur le GLB :
- aucune arête ouverte et aucune face coplanaire superposée de même sens aux valeurs par défaut ;
- sur 700 tirages de réglages, 120 maillages, tous fermés et sans superposition. Les 580 autres sont des refus : 572 par `require`, 8 par le terminal `roman.abside`, parce que l'essai avait omis deux contraintes de l'église.

**Un manque bloque le MVP** : la matière. Dans le bas-côté, le mur de nef montre du moellon au lieu d'enduit. Il faut une clé facultative de plus sur `roman.mur`.

**Recommandation** : une nouvelle grammaire, `romanesque-basilica/v2`, sur la même bibliothèque `roman` étendue (piste B). Le suffixe `/v2` est obligatoire : `/v1` est refusé [M] (`shape_grammar_core_language.cpp:301`).

**Effort** [E] : environ 1 500 lignes pour le MVP (lots B0 à B4), tests compris, puis 700 à 900 pour les suites (B5 à B7).

**Quatre questions** (§ 7) : pente des toits, trois absides, clocher, dosserets.

## 2. Ce que fixe la source

### 2.1 Relecture de la figure 3 B

J'ai relu la planche `p0209_01.jpeg` (940 × 1536 px), sur agrandissement et par balayage de colonnes. L'échelle est d'environ 181 px pour 10 m (R dit 185).

**Les largeurs sont lisibles, contrairement à ce que dit R l. 1748 pour les figures 3 à 26.**
- Les deux axes du plan font 29,8° et 59,3° avec l'horizontale, soit 89° entre eux. Le plan est donc tourné, non déformé [M].
- Une grande arcade a une flèche d'environ 1,1 fois sa demi-portée. Les échelles du plan et de la hauteur sont donc égales à 10 % près, si l'arc est en plein cintre et si ma lecture de la naissance est juste [H].

**Limite** : une seule gravure de petite taille. Compter ± 10 % en hauteur et ± 10 à 15 % en plan. Ce sont des ordres de grandeur, pas un relevé.

| Élément | Lecture sur la figure | Statut, référence |
|---|---|---|
| Trois vaisseaux charpentés, un rang d'arcades en plein cintre, fenêtres hautes, appentis | — | R[F] l. 1810 ; R[T] l. 201 |
| Piles carrées, arêtes en chanfrein | ≈ 0,95 × 1,1 m | forme R[T] § 7.1 ; cote [M] ± 15 % |
| Travée, d'axe en axe des piles | ≈ 5,3 m | [M] ± 10 % |
| Ouverture d'une arcade | ≈ 3,8 m | [M] ± 10 % |
| Naissance / clef des arcades | ≈ 3,7 / 5,8 m | [M] ± 10 % |
| Nef dans œuvre | ≈ 9 m, en doublant une demi-nef | [M] ± 15 % |
| Bas-côté dans œuvre | ≈ 4,3 m | [M] ± 15 % |
| Mur de nef / mur de bas-côté, épaisseur | ≈ 0,85 / 1,0 m | [M] ± 15 % |
| Mur de bas-côté, hauteur | ≈ 6,7 m | [M] ; R donne 6 |
| Mur de nef, hauteur | ≈ **15 m** | [M] ; R donne 16,5 |
| Haut de l'appentis, appui des fenêtres hautes | ≈ 10,9 m | [M] ± 10 % |
| Fenêtres hautes, hauteur du jour | ≈ 2,8 m | [M] ± 10 % |
| Pente de la nef / de l'appentis | ≈ 0,87 (41°) / 0,69 (35°) | [M] ± 15 % |
| Abside probable en cul-de-four ; transept inconnu | — | R[T] l. 201 |
| Trois absides sans transept | Châteauneuf | R[T] § 1, variantes de chevet |
| Abside et deux absides secondaires | Saint-Généroux ; Vignory (« sacraires ») | R[T] § 7.3 |
| Façade = section des nefs | extrusion de la coupe | R[T] § 0.1 n° 6 |
| Solin au contact de l'appentis et du mur | suit la pente | R[T] § 0.4 |
| Pignons sans croupe ; ferme à tirant | — | R[T] § 7.1 |
| Tailloir d'une assise, en saillie sur le nu de l'arcade | — | R[T] § 7.1 |
| Saint-Gall : bas-côté / largeur totale = 1/3 | — | R[T] l. 1658 |

### 2.2 Contradictions et corrections à signaler

- **16,5 m contre 6 m : c'est haut, mais pas absurde.**
  - Avec les pentes de la figure, l'appentis monte à environ 10 ou 11 m, et les fenêtres hautes tiennent au-dessus.
  - Je lis 15 m et non 16,5. L'écart s'explique si R a compté depuis le sol du bas-côté et non sous le mur de nef [H].
  - Le rapport bas-côté / nef passe de 0,37 à environ 0,44.
- **« Piles carrées avec dosserets »** (R l. 1810) : sur la figure, la pile courante est un carré simple. Seule la pile du bout est cruciforme [M]. Les dosserets courants seraient donc une convention.
- **Pente** : la figure donne 35 à 41°. RM-2 retient 0,4 (22°). R donne aussi « ≥ 45° » pour la Normandie et le Centre (§ 7.1). Reprendre 15 m de mur avec une pente de 0,4 laisserait un grand mur nu ; j'ai donc baissé le mur à 13 m.

### 2.3 Conventions sans source proposées

| Objet | Valeur |
|---|---|
| Nombre de travées | 5 |
| Pente unique | 0,4 (RM-2) |
| Épaisseur commune des murs | 0,9 m |
| Dosserets, vers la nef et vers le bas-côté | saillie 0,15 m, retrait de 0,20 m sur les bords de la pile ; 0 : aucun |
| Tailloir | hauteur 0,25 m, saillie 0,08 m |
| Solin | saillie 0,12 m ; sommet à 0,32 m au-dessus du dessous de l'appentis, au nu du mur |
| Pied des murs à arcades | 0,10 m dans la dalle, seuil des baies à −0,05 m |
| Fenêtres | un seul modèle partout, jour 0,9 × 2,16 m |
| Abside | diamètre 7 m, naissance à 6 m |
| Portail | 2 × 4 m, deux ressauts |

## 3. Cartographie de l'existant

Chemins relatifs à `C:\home\dev\github\exopyl\cg\src\cgarchi`.

### 3.1 Réponses aux points posés

| Point | Réponse |
|---|---|
| Grandes arcades jusqu'au sol | **Oui, sans terminal de piles** [M]. La clé `cloches` crée des baies droites, joues en pierre taillée (`shape_grammar_roman.cpp:194-197`). Mur descendu dans la dalle, seuil des baies caché dedans. Fenêtres hautes et arcades sont dans la même pièce. |
| `largeurPortail` pour cela | Non : une seule baie, d'axe u = 0 (`shape_grammar_roman.cpp:202`) [V] |
| Dosserets et tailloirs | **Oui**, par `roman.boite` [M]. Pas de chanfrein. |
| Appentis | **Oui**, par `roman.prisme` à quatre points [M]. Contact plan avec le mur de nef, sans pénétration : sinon le toit dépasserait dans le nu de la façade. |
| Solin | **Oui**, par `roman.prisme` [M]. Il doit entrer de 0,05 m dans le mur : posé à fleur, il superposait ses faces à celles de l'appentis (4 triangles signalés par le contrôle). |
| Façade à épaules | **Oui** : contour libre à 9 points [M] |
| Fenêtres hautes et percement ouest | **Oui** [M] |
| Mur est des bas-côtés | **Oui**, plein ou à fenêtre [M] |
| Abside unique | **Oui** [M] |
| Trois absides | **Non.** Les arcs vers les absidioles passent [M]. `roman.abside` et `roman.couronnement` n'ont pas d'axe y : une clé `axe` est refusée [M] (`:441-450`). |
| Clocher-mur sur la façade | **Oui** : essai fermé, sans superposition [M]. Il prend le groupe `cloches`, donc pas de portes latérales dans le même mur. |
| Tour à l'ouest | [H] : reprise du module de l'église, non essayée |
| Tribune | **Non** : il faut une troisième taille de baie dans le mur de nef, et des baies géminées |
| Matières | Quatre pièces sur cinq sont justes. Voir § 3.3. |

### 3.2 Réutilisable tel quel

- `StraightWallMesh`, `ApseWallMesh` (`romanesque_wall.cpp:485`, `:645`).
- Terminaux `prisme`, `boite`, `sol`, `pyramide`, `couronnement`.
- Matières et palette (`romanesque_materials.h`), `ApplyRomanMaterials` (`shape_grammar_roman.cpp:508`).
- Contrôles de maillage `test/romanesque_mesh_checks.h`.
- `cgarchi-cli grammar <fichier>`, qui a permis l'essai.

### 3.3 À étendre

1. **`roman.mur`, clé facultative `sousToit`** (MVP).
   - Le parement extérieur est toujours en moellon (`shape_grammar_roman.cpp:152-154`). Environ 235 m² de moellon sont ainsi visibles dans les bas-côtés [E, calculé].
   - Le partage d'un parement existe déjà : `StraightWall::outerInset` (`romanesque_wall.h`, struct `StraightWall`). Mais la partie basse, qui porte le sommet 0, garde le rôle `Outer`, donc moellon. La table des matières doit être inversée dans le terminal ; `romanesque_wall` ne change pas.
   - Ligne à `zAppui + tuile / 2` : elle est cachée par le bout de l'appentis.
2. **`roman.mur`, groupe `arcades`** (souhaitable). Employer `cloches` pour les arcades est un détournement de nom et bloque un groupe. Clés : `arcades`, `largeurArcade`, `hauteurArcade`. Il sert aussi aux portes et aux arcs latéraux.
3. **`roman.abside`, `roman.couronnement`, clé facultative `axe`** (trois absides).
4. **`roman.prisme`, clé facultative d'axe Y** (transept). `Extrusion::AlongY` existe déjà (`classical_greek_prism_detail.h:26`).

Toutes sont facultatives : la sortie de l'église ne doit pas changer d'un octet [H], à prouver en B0.

### 3.4 Transept et tour de croisée

Rien ne les bloque [V] : un mur accepte un pied à toute hauteur (`romanesque_wall.cpp:497`), et `pyramide` est centrée sur l'axe y = 0. Il manquera la clé d'axe du prisme. Condition : garder l'abscisse du chevet dans un seul `let`, distinct du bout de la nef.

## 4. Contraintes

Notations : `e` épaisseur, `p` pente, `t = 0,2` tuile, `jeu = 0,1`, `o = travee − pile`, `yExt = largeur/2 + e`, `yBInt = yExt + basCote`, `yBExt = yBInt + e`, `g = fenetre × (ebrasement − 1) / 2`, `hF = elancement × fenetre`, `dE = fenetre/2 + g`.

Cotes dérivées :
- `clef = naissance + o/2`
- `zAppui = hauteurBasCote + (yBExt − yExt) × p` : dessous de l'appentis au nu du mur de nef
- `zFaite = hauteur + yExt × p`

| N° | `require` | Aux défauts |
|---|---|---|
| C1 | `o − 2 × imposte ≥ 0,8` | 3,94 ≥ 0,8 |
| C2 | `pile/2 − 0,20 ≥ jeu` (si dosseret) | 0,35 ≥ 0,1 |
| C3 | `naissance − 0,25 ≥ jeu` | 3,60 ≥ 0,1 |
| C4 | `clef + jeu ≤ zAppui` : arcades sous l'appentis | 6,00 ≤ 8,44 |
| C5 | `appuiHaut ≥ zAppui + 0,32 + jeu` : fenêtres hautes au-dessus du solin | 9,10 ≥ 8,86 |
| C6 | `appuiHaut − g ≥ clef + 2 jeu` | 8,785 ≥ 6,10 |
| C7 | `appuiHaut + hF + g + 2 jeu ≤ hauteur` | 11,775 ≤ 13 |
| C8 | `appuiBasCote + hF + g + 2 jeu ≤ hauteurBasCote` | 6,075 ≤ 6,4 |
| C9 | `appuiBasCote − g ≥ 2 jeu` | 3,085 ≥ 0,2 |
| C10 | `2 dE + 2 jeu ≤ travee` | 1,73 ≤ 5,2 |
| C11 | `dE + jeu ≤ travee/2 − (pile/2 − 0,20)` (si dosseret) | 0,865 ≤ 2,25 |
| C12 | `fenetre + 0,6 + 2 jeu ≤ travee` (si contreforts) | 1,70 ≤ 5,2 |
| C13 | `dE + jeu ≤ basCote/2` : fenêtres ouest et est des bas-côtés | 0,865 ≤ 2,1 |
| C14 | `abside/2 + e + 0,3 ≤ yExt` | 4,70 ≤ 5,4 |
| C15 | `zAbside + jeu ≤ zFaite` (formule de l'église, l. 89) | 10,17 ≤ 15,16 |
| C16-C17 | fenêtres de l'abside : reprises de l'église, l. 96-97 | 0,865 ≤ 1,339 ; 2,91 ≥ 0,2 |
| C18 | portail et fenêtre de façade : reprises de l'église, l. 108-113 | conforme |

- L'essai portait C4, C6 à C8, C10, C14, C15, et des formes proches de C1 et C5 [M]. Les autres sont calculées.
- L'oubli de C16-C17 explique les 8 refus venus du terminal.
- Chaque `require` reçoit la tolérance `arrondi`, comme dans l'église (RM-15).

## 5. Pistes d'intégration

| | A. Paramètre de plan dans `romanesque-church/v2` | B. Nouvelle grammaire `romanesque-basilica/v2` | C. Constructeur C++ hors grammaire |
|---|---|---|---|
| Ancrages | la grammaire, `parameterized_romanesque_church.cpp:52-81`, 3 suites de tests | nouveau `.grammar`, `CMakeLists.txt:140-156`, `shape_grammar_roman.{h,cpp}`, `main.cpp:657`, nouvelle forme | nouvelle classe sur `romanesque_wall.h` |
| Coût [E] | ≈ 1 200 lignes | ≈ 1 500 lignes | ≈ 1 800 lignes |
| Réglages | 23, puis environ 33, dont une dizaine sans effet selon le plan | environ 25, tous utiles | libres |
| Église existante | touchée : défauts, balayage, 21 refus testés | intacte, hors clés facultatives | intacte |
| Duplication | faible | ≈ 120 lignes de `let` et `require` (pas d'inclusion dans le langage) | forte : contraintes, refus, matières |
| Catalogue, maker | rien à ajouter, page à revoir | une forme et une page | idem |
| Risque | moyen : gardes croisés | faible | moyen : sort de la pratique du dépôt |

Autre piste, **D : un terminal `roman.arcade`** qui bâtit les files de piles. Elle est inutile pour le MVP, puisque le mur percé suffit [M]. À revoir pour des colonnes rondes ou des piles alternées.

**Recommandation : B.** Les deux édifices n'ont ni le même contrat ni les mêmes défauts, et B laisse l'église stable.

**Ce qui la réfuterait :**
- une clé facultative change la sortie de l'église ;
- plus de la moitié des lignes de la basilique sont identiques à celles de l'église : A redevient préférable ;
- l'utilisateur veut un seul formulaire avec un choix de plan.

**Sites à ajuster pour une forme de plus** [V] :
- `parametric_shape.cpp:222` (note de la forme) et `wasm_api.cpp:338` (`shapeError`) ;
- `tu_cggraph_nodes.cpp:286`, `tu_cggraph_nodes_shapes.cpp:169-196`, `tu_cggraph_shape_catalog_id.cpp:47` et `:167`, `tu_cggraph_parameter_id.cpp:191` ;
- `cgwasm/tools/material_groups.mjs:63`.

Attention : `tu_cggraph_nodes_shapes.cpp:196` exige que l'église soit la **dernière** entrée de la réunion.

## 6. Plan incrémental

### 6.1 Valeurs par défaut

| Réglage | Défaut | | Réglage | Défaut |
|---|---|---|---|---|
| `largeur` (nef) | 9 | | `naissance` | 3,85 |
| `basCote` | 4,2 | | `fenetre`, `elancement` | 0,9 ; 2,4 |
| `travee`, `travees` | 5,2 ; 5 | | `appuiHaut`, `appuiBasCote` | 9,1 ; 3,4 |
| `pile` | 1,1 | | `abside`, `hauteurAbside` | 7 ; 6 |
| `epaisseur` | 0,9 | | `portail`, `ressauts` | 2 ; 2 |
| `hauteur`, `hauteurBasCote` | 13 ; 6,4 | | `saillie`, `dosseret` | 0,3 ; 0,15 |

Encombrement mesuré : x −14,40..18,80 ; y ± 11,00 ; z −0,20..15,36 [M].

Plan (moitié nord, x vers l'est) :

```
 x: -13,9 -13,0                                       13,0  13,9     18,3
      +-----==-------==-------==-------==-------==-----+               y = 10,5
      |                                                |               y =  9,6
      =     bas-cote 4,2    (5 travees de 5,2)         =
      |                                                |               y =  5,4
      |##        ##       ##       ##       ##       ##|---.           y =  4,5
      |    4,1      pile 1,1 x 0,9                     |    `.
 porte|                                              arc      \  abside
  2,0 |     nef 9,0                                   6,5      |  r 3,5 / 4,4
 -----+------------------------------------------------+-------+---    y =  0
 ## pile (demi-pile aux bouts)     == ou = fenetre, jour 0,9
```

Coupe transversale (moitié, y vers la droite) :

```
 z 15,36  faite, dessus
 z 15,16  .  faite, dessous
             `  .
 z 13,00          `|  dessus du mur de nef, nu exterieur
 z 11,26           =  sommet du jour
 z  9,10           =  appui des fenetres hautes
 z  8,64           |`  appentis, dessus au nu du mur
 z  8,44           |  `  .  appentis, dessous
 z  6,40           |        `  |  dessus du mur de bas-cote
 z  5,90          ( )          |  clef des arcades
 z  5,56           :           =  sommet du jour
 z  3,85          [_]          |  naissance, dessus du tailloir
 z  3,40           #           =  appui du bas-cote
 z  0,00  _________#___________|___
 y =  0        4,5   5,4     9,6  10,5
```

### 6.2 Lots

| Lot | Contenu | Critère d'acceptation falsifiable | Taille [E] |
|---|---|---|---|
| **B0** Bibliothèque | `roman.mur` : `sousToit` et groupe `arcades` | Sortie de l'église identique à l'octet avant et après, pour 3 clochers × `materiaux` oui et non. Mur à arcades au volume analytique. Clé incomplète refusée. | ≈ 250 lignes, tests compris |
| **B1** Grammaire | `grammar_romanesque_basilica.grammar`, contraintes C1-C18, embarquement CMake, CLI | Aux défauts : 50 pièces, fermées, encombrement ci-dessus. Balayage de 1 500 tirages : tout refus est de catégorie `contrainte`. | ≈ 400 lignes |
| **B2** Géométrie et matières testées | suite `tu_cgarchi_romanesque_basilica` | Aucune superposition coplanaire. Aucun moellon visible dans les bas-côtés, aucun enduit dehors, par rayon vertical. Contrôles vus rouges sur cas cassés. Symétrie nord-sud. | ≈ 450 lignes |
| **B3** Forme | `ParameterizedRomanesqueBasilica`, catalogue, note, `shapeError` | La forme reflète la grammaire (domaines et défauts comparés). Catalogue à une forme de plus, suites cggraph vertes. | ≈ 300 lignes |
| **B4** Page et contrat | `maker/web/basilica.html`, `check_*.py`, document | La page affiche 5 matières et un motif de refus | ≈ 200 lignes |
| **B5** Chevet à trois absides | clé `axe` ; dalle élargie | Fermeture ; `absidioles = non` identique à B4 à l'octet | ≈ 250 lignes |
| **B6** Clochers | clocher-mur, puis tour | Baies de cloches au-dessus du faîte ; revers du clocher-mur sans enduit au-dessus du toit | ≈ 250 lignes |
| **B7** Fausse tribune (Vignory) | 3e taille de baie, baies géminées, sans plancher | Rang de tribune entre la clef et l'appentis, vérifié par contrainte | ≈ 300 lignes, **à étudier avant** |

B0 exclut nommément les matières de la basilique : elles ne sont vérifiées qu'en B2.

**Note sur B7** : une tribune ouvre sous l'appentis. Il faut donc un mur de bas-côté d'environ 9 m (R[F], Montier-en-Der) et d'autres défauts.

**Coût de calcul** : l'opération la plus chère est le test de distance entre baies d'un même mur, quadratique en nombre de baies et en segments. Au cas extrême (12 travées, 512 segments), la commande prend 1,1 s pour 136 484 faces [M]. C'est acceptable.

### 6.3 Journal de prédictions

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| Étude | assemblable avec les terminaux actuels | grammaire d'essai | oui, sauf matière du bas-côté | — | — |
| B0 | église inchangée à l'octet | md5 des GLB | | | |
| B1 | 50 pièces ; ≈ 11 200 faces | CLI | | | |
| B1 | 15 à 25 % des tirages donnent un maillage (essai : 17 %, 120 sur 700) | balayage | | | |
| B3 | 4 fichiers de test cggraph à modifier | compilation et tests | | | |
| B5 | dalle : pas de nouveau terminal | contrôle de fermeture | | | |

## 7. Questions à l'utilisateur

1. **Pente des toits ?** Défaut recommandé : 0,4, comme l'église. La figure de Beauvais donne plutôt 0,7 à 0,9 ; les hauteurs monteraient alors vers 15 m.
2. **Chevet : une abside, ou trois ?** Défaut : une seule dans le MVP, trois en B5.
3. **Clocher dans le MVP ?** Défaut : aucun, car R n'en signale pas pour ce type. Le clocher-mur est déjà prouvé par l'essai et peut venir en B6.
4. **Dosserets ?** Défaut : présents (0,15 m), selon la demande, et réglables à 0. À 0, la pile se rapproche de celle que montre la figure.

## 8. Conventions, dettes, réserves

**Au registre** : les valeurs du § 2.3, numérotées dans une série propre à la basilique (par exemple RB-1 et suivantes), pour ne pas toucher à RM-1 à RM-21.

**Dettes prévues :**
- environ 120 lignes communes aux deux grammaires, faute d'inclusion dans le langage ;
- intérieur sans fermes : plus gênant ici que dans l'église, car R décrit une charpente apparente ;
- pile sans chanfrein, bien que R[T] le décrive ;
- un seul modèle de fenêtre pour toute l'église ;
- script `check_*.py` hors CI, comme les autres.

**Réserves :**

| Réserve | Sens du biais | Levée par |
|---|---|---|
| Échelle du plan égale à celle des hauteurs (fig. 3 B) | inconnu, ± 10 % | un relevé coté de la Basse-Œuvre |
| Largeur de nef lue sur une moitié | inconnu | idem |
| Contrôle coplanaire fait par points échantillonnés sur le GLB fusionné | peut manquer de petites superpositions | `rc::CoplanarOverlap` en B2 |
| Fermeture vérifiée sur l'ensemble, non par pièce | peut masquer deux défauts qui se compensent | `rc::Defect` en B2 |
| Tour à l'ouest | non essayée | B6 |
| GCC et contraction FMA | non testé | CI Linux |

**À corriger dans R, si vous êtes d'accord** : hauteur du mur de nef (≈ 15 m), dosserets limités à la pile du bout, largeurs lisibles sur la figure 3.

**Non examiné** : figures 27 et 28 de Choisy (Saint-Généroux, Vignory) ; figure 3 M au-delà d'un coup d'œil ; suites de tests existantes, non lancées ; module WASM et page, non exécutés ; rendu dans sinaia ; stabilité réelle de l'édifice.

**Traces** : aucun fichier du dépôt modifié. Les grammaires d'essai et scripts restent dans `C:\Users\c_lau\AppData\Local\Temp\claude\s\540847210608\scratchpad\basilique` : `b2.grammar` (référence), `b3.grammar` (clocher-mur), `b6.grammar` (clocher-mur et arcs latéraux au mur est), `check.py`, `sweep.py`, images `b1_w.png`, `b1_c.png`, `b1_e.png`, `b3.png`. Tous les GLB sont effacés.
