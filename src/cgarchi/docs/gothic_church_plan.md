# Église gothique paramétrique, étape 1 : plan, conventions et journal

Grammaire `gothic-church/v2` (`data/grammar_gothic_church.grammar`), bibliothèque `gothique` (`shape_grammar_gothic.h`).
Source : `C:\home\doc\papers\Architecture\Gothic\README.md`, noté **G** (§), lu le 2026-12-30 ; § 0.3 et § 8 relus pour le lot 5, dans la version du 2026-12-31, 19 h 43 ; version enrichie, avec les relevés de Soissons et de Longpont, relue pour le lot G0 (les numéros de ligne cités avec ce lot sont les siens). Statuts des sources : [T] texte, [F] figure, [D] déduit, [hors source] ;
**VLD I** : tome I de Viollet-le-Duc (G § 12).
Statuts de ce plan : **[M]** mesuré, **[V]** lu dans le code, **[H]** hypothèse. Aux § 3, 4, 6 et 7, une mesure sans autre mention vient du prototype numérique (§ 11).

**État** : étape 1 close ; lots 1 (gros œuvre), 2 (supports et triforium), 3 (voûtes), 4 (remplages), 5 (charpentes) et 6 (exposition) livrés, puis G0 (corrections d'après G enrichi) (§ 9). L'église est au catalogue sous « Gothic Church » (`shape.gothic.church`), dans `maker` par la page `church_gothic.html`, et se dérive par `cgarchi-cli grammar gothic-church/v2`.

Portée : nef et deux bas-côtés voûtés d'ogives, trois étages, arcs-boutants, combles, abside à cinq pans, façade provisoire.
Hors portée, à ne pas rendre impossible : transept et flèche (2), façade harmonique (3), décor et relief des pierres (4), cathédrale (5).

## 1. Décisions

| Question | Décision | Écarté, et pourquoi |
|---|---|---|
| 1 | Grammaire neuve `gothic-church/v2` (`v2` est la version du langage `.grammar`, comme pour les autres grammaires), `uses roman, gothique`. Bibliothèque neuve `gothique` : dalle percée, voûte, sommier, pile, toit à croupe. Ses pièces portent l'étiquette `RomanPiece` : matières, UV, STL, GLB et 3MF suivent sans code neuf [V]. Aucune grammaire romane modifiée ; deux ajouts au code roman : la matière `ardoise` (`romanesque_materials`, liste des objets de `romanesque_print.cpp`), en fin de liste, et le refus du relief des pierres sur les murs gothiques (`AddPrintReliefs`) | Étendre `roman` : mêle deux styles et remet en jeu ses références au bit près. Bibliothèque commune extraite : déplace du code flottant entre unités, risque FMA sous GCC, sans gain à cette étape |
| 2 | Voûte = nervures + voûtains + clef + sommiers, construits ensemble par **un seul terminal par travée** : voûtains, nervures et sommiers partagent les mêmes points, et le départ des voûtains à un coin dépend de ses trois nervures (§ 3). La construction du § 3 a changé depuis la validation du plan : le dos d'une nervure ne suit plus les voûtains voisins ; la décision reste | Un terminal par nervure : chacun devrait recalculer le départ et les points des autres. Surface réglée simple : plate, contraire à la cerce de G § 3 |
| 3 | Nouvelle **dalle percée** : un contour et des trous quelconques, extrudés ou à deux faces inégales. Elle fait murs, arcades, remplages, arcs-boutants, culées et façade. Remplage à lancettes et œil rond dès l'étape 1, sans lobes ni écoinçons | Généraliser `ArchedBay` : son code et ses UV (`BayBands`) supposent le plein cintre, et toucher ce fichier menace l'identité des octets. `buildGothicStoneRegion` : grille par défaut de 1/128 et booléen inutiles quand les trous sont disjoints ; à reprendre à l'étape 4 |
| 4 | Pile cantonnée facettée (24 et 12 côtés), base octogonale, corbeille évasée, **tailloir carré**, sans feuillage. Voûtes à 8 rangs × 3 (GE-68). Cible : 110 000 triangles au plus aux défauts | 10 rangs × 5 : 124 052 triangles, sans gain visible. 6 × 3 : 78 972, facettes visibles sur les ogives |
| 5 | 27 réglages (§ 4), dont 26 dans la grammaire et `modele`, propre à la page ; `glacis`, `brisureArcades` et `bombement` viennent du lot G0. Cotes en rapports de W et H, comme G § 0.3. Hors domaine : bornées par la forme ; combinaison impossible : refus avec motif | Culée en mètres : 42 % des tirages refusés pour elle seule. En rapport de L : aucun [M] |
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
  Q --> P[gothic_support<br/>piles, colonnettes, tables]
  D & V --> A[gothic_arc<br/>arc brise]
  Q -->|RomanPiece| X[romanesque_materials, uv, print]
  W[parameterized_gothic_church] --> G
  W --> X
  W --> C[GothicParametricShapes] --> M[wasm, page, CLI]
```

**Compromis.** Sans modifier le roman, on recopie une soixantaine de lignes de triangulation : troisième copie, inscrite à la
dette (Dt-323) ; les deux autres sont Dt-304. Le terminal de voûte est gros, mais il est le seul endroit où trois surfaces doivent s'accorder.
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
| Bombement (GE-74) | `ρ = (C²/4 + f²)/(2f)`, C = ligne de clef la plus longue, f = `bombement` = 0,50 ; bas-côté : f = 0,27 (GE-8) ; à 0, rangs droits | ρ = 7,95 |
| Dessus des voûtains hauts | réservé par la grammaire ; **[M]** sans charpente, avec (GE-68) | 25,03 ; 25,01 ; 24,96 |
| Tas de charge | `(Ri + e) sin θ`, `θ = acos(Ri/(Ri + e))` | 2,35 ; bas-côté 1,7 |
| Mur haut | y de `W/2 − 0,5` à `W/2 + 0,5` (GE-1) | 5,5 à 6,5 |
| Arcade (GE-73) | ouverture `p = t − 0,10 W − 0,10`, rayon `ka p`, `ka = brisureArcades` ; sommet `chap + p √(ka − 0,25)` | 4,70 ; 9,99 |
| Bas-côté | flèche `√((0,89 A)² + (sf + 0,20)²)/2` (GE-50) ; extrados des nervures ; dessus des voûtains **[M]** ; surhaussement si l'arcade l'exige (GE-43) | 3,85 ; 10,81 ; 11,20 ; 0 |
| Appentis, dessous (GE-2) | de `trif H` au nu extérieur du gouttereau à `appui H − 0,30` au nu du mur haut | 11,52 à 15,54 ; 31,7° |
| Fenêtre haute (GE-72) | largeur `sf − 0,40`, naissance du formeret ; baie à `appui H + 0,20`, vitrage à `appui H + glacis` | 4,94 ; 16,04 ; 17,04 |
| Remplage, d = 0 (GE-51) | sur les axes, le premier étant le bord de la baie : 2 lancettes équilatérales de `L/2` ; œil `R = L/4`, centre à `0,559 L` ; repris dans chaque lancette pour 4 | L = 4,94 : 1,24 ; 2,76 |
| Jours (GE-52) | lancette : `L/2 − 0,25` à deux, `L/4 − 0,205` à quatre ; œil : `L/4 − 0,125` de rayon ; petit œil : `L/8 − 0,125` au plus (GE-53) | fenêtre haute 1,03 ; 1,11 ; 0,48 ; basse, L = 3 : 1,25 ; 0,63 |
| Arc-boutant | G § 0.6 : `L = A − 1,3`, `Ra = 1,2 L`, centre `0,2 L` en retrait ; largeur `0,45 × 1,5` (GE-10) | 4,70 ; 5,64 ; 0,68 |
| Culée | épaisseur `culee × L` (0,49), 1,5 m le long de la nef, au moins 1,5 m | 2,30 |
| Pile (GE-31) | noyau `0,05 W`, colonnes `0,34 ×` noyau, hors tout `1,55 ×` noyau ; plinthe à 1,00 m, fûts dès 1,15 m | 0,60 ; 0,204 ; 0,93 |
| Chapiteau de pile (GE-20, GE-75) | hauteur 1,1 fois le diamètre du noyau, soit `0,11 W`, dont un quart de tailloir ; dessus à `chap H` ; demi-côté `max(1,14 × demi-pile, 0,055 W + 0,38, 0,94)` | 1,32, dont 0,33 ; 5,64 à 6,96 ; 1,06 |
| Faisceau (GE-9, GE-33) | trois colonnettes de 0,11 m de rayon, axes à 0 et ± 0,30 m ; chapiteau de 0,45 m, dessus à S ; demi-tailloir dans la nef, au bas-côté (GE-46) | 17,52 ; 0,48 ; 0,57 |
| Arcature (GE-3, GE-4) | `⌊(t − 1,2) / 1,15⌋` baies ; appui à 0,55 m, naissance à 2,60 m du sol du triforium | 4 baies |
| Abside (G § 6, A1) | centre à `W/2 (√2 − 1)` du doubleau de base ; sommets à `1,0824 W/2`, à ± 22,5, 67,5 et 112,5° ; 6 branches ; une seule clef | 2,49 ; 6,49 |
| Formeret d'abside | portée `0,89 × 0,414 W` ; naissance `S + h − (√3/2) × portée` | 4,42 ; 20,58 |
| Fermes de la nef (GE-59) | `⌈t / 3,60⌉` par travée, cinq pas de chevron chacune ; la dernière 8 cm avant le centre de l'abside | 2 par travée ; pas 0,60 |
| Faux entraits (GE-60) | deux, à 0,50 et 0,77 du comble ; trois, à 0,26, 0,50 et 0,73, quand `W − 1 > 12` | deux ; hauteur du comble 10,4 |
| Sablières, entrait (GE-61) | deux cours de 0,26 × 0,26 ; dessous de l'entrait à `arase + 0,22` | 26,38 |
| Entrait du bas-côté (GE-66) | dessous à `trif H + 0,10` | 11,62 |
| Corniche haute (GE-76) | larmier de 0,22 sur une frise de 0,44 ; saillie 0,33 ; dessous à `arase H − 0,33 comble + 0,12 − 0,66` | 25,09 à 25,75 |
| Toit | pente 1,60 (58°) ; croupe de même pente : les pans à ± 90° de l'octogone prolongent ceux de la nef | faîte 36,8 ; de la tablette du pignon (GE-77) 37,18 |
| Longueur dans œuvre, étape 1 | `7 t + 0,707 W` | 50,5 |

Les 68,5 m de G comprennent la croisée et la travée de chœur de l'étape 2 : ce n'est pas un écart.
Le langage n'a ni sinus ni tangente [V] : les pentes sont des rapports, `tan 22,5° = √2 − 1` s'écrit avec `sqrt`, et les angles restent dans les terminaux.

## 3. Voûte : construction

1. **Demi-arcs.** Chaque arc est donné par ses pieds à l'extrados, sa flèche et son relèvement. Un demi-arc a `segments / 4 + 1` parties : deux dans le sommier, puis `segments / 4 − 1` parties égales jusqu'au sommet.
2. **Voûtains.** Une pièce par voûtain : deux demi-panneaux joints sur la ligne de clef. Le voûtain est porté par les **flancs** des nervures, à la hauteur de leur extrados, et y entre de 6 cm (GE-41). Un rang joint
   les points de même rang des deux nervures, qui ne sont pas à la même hauteur, avec la flèche verticale de la cerce. Contre un mur, où le rang longe presque l'ogive, il va de flanc à flanc, puis traverse les deux nervures sur leur extrados.
3. **Épaisseur.** 0,12 m vers le haut, le long de la normale ; à un pli, le long de la bissectrice ; à la rive, dans le plan de l'arc, pour que le chant reste dans le mur. Les deux bouts d'un voûtain sont gauches ; chacun est coupé vers le dehors, sinon il passerait sous l'extrados.
4. **Dos des nervures.** À 9 cm au-delà de l'extrados, donc dans l'épaisseur des voûtains (GE-6). Aucun ajustement point par point : les 28 points d'ogive du prototype à découvert ont disparu, et aucun ne reste aux finesses de 16 à 64.
   Le prototype et un premier essai du lot relevaient le dos selon le voûtain : au tirage, des ogives d'abside sortaient en ailettes ou restaient isolées.
5. **Départ des voûtains.** À chaque coin, la plus basse hauteur où le flanc de l'ogive est dégagé de ceux de ses voisines. Plus bas, un rang irait à rebours et se replierait.
6. **Sommier.** Lits horizontaux, de la naissance au lit supérieur du tas de charge (G § 3). Leurs côtés gardent la même direction d'un lit à l'autre : ni torsion, ni repli (GE-42). Contre un mur, le flanc part du formeret et ne passe pas devant la fenêtre (GE-71).
7. **Clef.** Cylindre de 0,60 m, seule pièce qui traverse le voûtain (G § 3, cote faible).
8. **Abside.** Le même calcul, avec cinq formerets, six ogives et le doubleau ; six sommiers d'angle.

**Ce que le prototype a montré [M].** Toutes les pièces sont closes et orientées (contrôle à chaque ajout).

| Modèle | Pas | Triangles | Morceaux | Poche la plus grande |
|---|---|---|---|---|
| Travée haute, murs et sommiers | 4 cm | 4 796 | 1 | 0,6 l |
| Travée de bas-côté | 3 cm | 4 756 | 1 | 0,6 l |
| Église entière, 809 pièces | 10 cm | 124 052 | 1 | 7 l |
| 67 tirages de W, H/W, t/W, A/W et k, une travée et l'abside | 10 cm | – | 1 sur les 62 construits | 34 l |

Les 5 tirages non construits ont tous H < 18,5 m : l'arcature de hauteur fixe ne tient plus dans le triforium. C'est la règle de G § 0.3 (le triforium garde sa
hauteur absolue) ; elle devient un refus. 5 des 62 autres montrent de 1 à 12 cellules d'enroulement négatif : un voûtain s'y replie localement.
Au 1/100, 1 l fait 1 mm³. Les poches des naissances de bas-côté sont fermées au lot 3 (§ 8).
**Aucun jour, et c'est un essai qui pouvait échouer** : jours des combles bouchés, les trois combles de l'église entière restent trois vides clos distincts (4 536, 756 et 744 m³),
au pas de 10 cm, et de 5 cm sur deux travées. Un voûtain retiré, ou écarté du mur de 20 cm, et le vide de la nef disparaît. Les niveaux H, S, formeret, ogive et clef du bas-côté sont ceux de G à 0,01 m.

## 4. Réglages, domaines, refus

| Réglage | Défaut | Domaine | Source |
|---|---|---|---|
| `largeur` W | 12 | 8,4 à 14,7 m | G § 0.3 |
| `elancement` H/W | 2,0 | 1,5 à 2,9 | idem |
| `travees` | 7 | 3 à 9 ; G dit 5 à 9 (GE-14) | idem |
| `travee` t/W ; `basCote` A/W | 0,50 ; 0,50 | 0,39 à 0,59 ; 0,37 à 0,59 | idem, élargi au second jeu (§ 14) |
| `brisure` k ; `brisureArcades` ka | 0,667 ; 0,667 | 0,667 à 1, l'un et l'autre | idem ; GE-73 |
| `chapiteau`, `triforium`, `appui`, `arase` (÷ H) | 0,29 ; 0,48 ; 0,66 ; 1,09 | 0,24-0,33 ; 0,42-0,57 ; 0,59-0,68 ; 1,03-1,12 | idem ; triforium dès 0,42, contre 0,44 dans G, pour la nef élancée |
| `glacis` | 1,2 m | 1,2 à 1,7 m | GE-72 |
| `murBasCote` ; `contrefort` | 1,0 ; 1,8 m | 1,0-1,3 ; 1,4-3,0 | idem ; GE-78 |
| `teteArc`, `teteRampant` (r) ; `rampant` | 0,50 ; 0,85 ; 0,625 (32°) | 0,25-0,80 ; 0,50-1,05 ; 0,50-0,71 | idem ; GE-78 |
| `batteries` ; `teteArcBas`, `teteRampantBas` (r) | 1 ; −0,17 ; 0,23 | 1 ou 2 ; −0,20 à 0,40 ; 0,10 à 0,70 | Soissons et Longpont, G § 13.2 ; aussi Saint-Denis, Chartres, Amiens, Reims, Beauvais, G l. 3114 ; les deux derniers sans effet avec un seul arc ; GE-79 |
| `piles` | cantonnée | cantonnée, colonnette, ronde | colonnette : Soissons, G l. 3808 ; ronde : Longpont, G l. 3809, exception d'influence parisienne (l. 3258), et Braisne, pl. 365 et 381 ; GE-80 |
| `facade` | nue | nue, pignon | Braisne (école du Laonnais, G l. 3382), G § 13.5 ; GE-81 à GE-87 |
| `culee` ÷ L | 0,49 | 0,45 à 0,95 | G § 0.6, § 12 |
| `comble` | 1,60 (58°) | 1,19 à 2,15 (50 à 65°) | G § 8 |
| `bombement` | 0,50 m | 0 à 0,50 m | GE-74 |
| `voutain` | 0,12 | 0,10 à 0,20 m ; G dit 0,10-0,12 (GE-13) | G § 1 |
| `lancettes` | 0 | 0, 1, 2, 4, quatre choix nommés dans la forme et la page ; 0 choisit : 4 dès 3,5 m, 2 en dessous ; 1 : une lancette étroite, sans remplage. Le langage n'admet pas de chiffre dans une énumération | G § 4.4 ; repli : GE-54 ; 1 : Braisne, GE-88 |
| `vitrages` | non | oui, non : verre et barlotières dans toutes les fenêtres, jamais aux jours des combles | GE-55 |
| `charpente` | oui | oui, non ; les pierres sont les mêmes, au bit près | GE-68 |
| `materiaux` | oui | oui, non, textures | – |
| `modele` | courant | courant, élancé, Soissons, Longpont, Braisne : pose d'un coup l'un des cinq jeux de valeurs, dans la page seulement, et dit sa région et ses écarts. Travées, vitrages, charpente, finesse et matières restent ; « personnalisé » s'affiche dès qu'une valeur s'écarte | G § 0.3, § 12, § 13 |
| `segments` | 32 | 16 à 64 ; rangs de voûte = segments / 4 (lot 3) | – |

**Refus** (`require`), dans l'ordre de calcul ; texte destiné à la page :

| Condition | Réglage nommé | Motif |
|---|---|---|
| sommet du rouleau d'arcade + 0,10 ≤ sol du triforium | `chapiteau` | grandes arcades plus hautes que le sol du triforium |
| dessus des voûtains du bas-côté, surhaussement compris, + 0,10 ≤ sol du triforium | `triforium` | voûte du bas-côté plus haute que le sol du triforium |
| `(appui − triforium) H` ≥ hauteur de l'arcature + 0,60 | `appui` | triforium trop bas pour son arcature |
| bas du vitrage (`appui H + glacis`) + 1 ≤ naissance du formeret, nef et abside | `appui` | fenêtres hautes sans hauteur sous la voûte |
| pente de l'appentis entre 0,424 et 1,036 (23 à 46°) | `appui` | toit du bas-côté trop plat, ou trop raide |
| rampant au-dessus de l'extrados de l'arc | `teteRampant` | dessus de l'arc-boutant trop bas pour son arc |
| naissance de l'arc-boutant au-dessus du toit | `teteArc` | arc-boutant qui entre dans le toit du bas-côté |
| culée dans l'emprise mur + contrefort | `contrefort` | contreforts trop courts pour les culées |
| dessus des voûtains hauts + 0,10 ≤ dessous de l'entrait | `arase` | voûte qui touche la charpente |
| rampant au mur ≤ dessous de la corniche | `teteRampant` | arc-boutant plus haut que la corniche |
| sommet des fenêtres hautes ≤ dessous de la corniche, frise réduite (GE-76) | `arase` | corniche plus basse que le sommet des fenêtres hautes |
| avec deux arcs, rampant du bas au-dessus de l'extrados de son arc | `teteRampantBas` | dessus de l'arc-boutant du bas trop bas pour son arc |
| avec deux arcs, celui du bas au-dessus du toit, à la culée et au mur | `teteArcBas` | arc-boutant du bas qui entre dans le toit du bas-côté |
| avec deux arcs, 0,30 m de vide entre eux, aux deux bouts | `teteRampantBas` | arc-boutant du bas qui touche celui du haut |
| façade à pignon : arc du porche 0,35 m sous le gable, et 0,45 m sous le jour de la rose | `elancement` | rose trop basse pour le porche de la façade à pignon |
| `lancettes` vaut 0, 1, 2 ou 4 | `lancettes` | nombre de lancettes autre que 1, 2 et 4 |
| au moins deux baies d'arcature entre deux piles | `travee` | travée trop étroite pour son arcature |

La page complète chaque motif par le sens où changer les réglages (`ADVICE`, `gothic_church.js`) ; le premier conseil vise le réglage nommé ici.

Les fenêtres n'ont pas de refus : leur largeur se borne à la place libre (GE-5, GE-23, GE-24), et une fenêtre trop étroite garde moins de lancettes, ou aucune (GE-54). Le jeu des faisceaux non plus : les tailloirs s'arrêtent à 1,5 cm du bord des fenêtres hautes (GE-46),
à 2,5 cm aux colonnettes d'arête (calculé au lot 2 sur 1 161 jeux construits). Quand le chapiteau descend jusqu'à la bague de l'appui, elle n'est pas posée (GE-37).
Les refus de la voûte et de l'arcature valent dès le lot 1, avant qu'elles soient construites : un jeu de réglages admis le reste au lot suivant.

[M], prototype, 20 000 tirages dans les plages de G § 0.3 : 74 % admis par les seules règles de G, 67 % avec bombement, rouleau et solin.
Dans le domaine de ce tableau, arcature comprise : 43 %.

[M], grammaire, tirage uniforme : 25 % admis dans le domaine de ce tableau, 33 % dans les plages de G. Au lot 2, sans condition nouvelle : 5 039 jeux sur 20 000. Au lot 3 : 4 406, soit 22 %, par le surhaussement (GE-43) et, pour 35 jeux, le recul des pieds (GE-50). Au lot 4 : les mêmes 4 406, aucun jeu perdu. Au lot 5 : les mêmes 4 406 ; la charpente n'ajoute aucune condition. Au lot 6, dans les plages élargies : 2 125, soit 10,6 % ; les coins ajoutés sont surtout impossibles. Refus : triforium trop bas pour son arcature 7 512, grandes arcades trop hautes 4 044, voûte du bas-côté 2 463, contreforts 1 883, arc-boutant trop bas 928, toit trop raide 433, voûte contre la charpente 353, toit trop plat 151, arc-boutant dans le toit 98, travée 10.
Le refus d'`arase` compte 0,10 m au-dessus de l'arase ; l'entrait en est à 0,22. Contre la géométrie, aucun bois ne passe à moins de 0,24 m d'un voûtain, ni de 0,31 m d'une clef, sur 540 jeux construits au tirage (§ 8).

**Plages élargies au lot 6** (U5) : union des plages de G § 0.3 et des anciennes. Les zones ajoutées, H/W sous 1,95, chapiteau sous 0,25, triforium au-delà de 0,51 et arase sous 1,06, demandent plusieurs réglages à la fois ; un modèle admis par zone est au § 8.

[M], grammaire, un seul réglage écarté des défauts, bornes d'admission ; les réglages absents passent sur tout leur domaine :

| Réglage | Admis | Motif au-delà |
|---|---|---|
| `largeur` | dès 9,38 m | triforium trop bas pour son arcature |
| `elancement` | dès 1,903 | voûte du bas-côté plus haute que le sol du triforium ; plus bas, grandes arcades plus hautes que lui |
| `travee` ; `basCote` | jusqu'à 0,549 ; jusqu'à 0,551 | voûte du bas-côté plus haute que le sol du triforium |
| `chapiteau` ; `triforium` | jusqu'à 0,299 ; dès 0,471 | de même |
| `triforium` | jusqu'à 0,519 | triforium trop bas pour son arcature |
| `arase` | dès 1,048 | voûte de la nef qui touche la charpente |
| `brisureArcades` | jusqu'à 0,850 | voûte du bas-côté plus haute que le sol du triforium : l'arcade aiguë la relève |
| `teteArc` | jusqu'à 0,690 | dessus de l'arc-boutant trop bas pour son arc |
| `appui` | dès 0,621 | triforium trop bas pour son arcature |
| `teteRampant` | dès 0,660 | dessus de l'arc-boutant trop bas pour son arc |
| `culee` | jusqu'à 0,680 | contreforts trop courts pour les culées |

`brisure`, `glacis`, `bombement` et `contrefort` passent sur tout leur domaine (lot G0). Tirage uniforme de 6 000 jeux dans ce domaine : 13,1 % admis ; 10,6 % au lot 6.

Une arcade très aiguë se heurte à deux refus de suite. À `largeur=10.179`, `brisureArcades=0.98` est refusé au nom de `chapiteau` (le rouleau atteint le triforium) ; de 0,975 à 0,81, au nom de `triforium` (la voûte relevée le touche encore) ; 0,80 est admis.
Chaque condition cède quelque part dans ces domaines, et chacune a son jeu d'essai.
La page borne chaque réglage à G et affiche le motif, comme la basilique.

**Second modèle** (U3, G § 12) : `elancement=2.5 travee=0.583 basCote=0.583 chapiteau=0.25 triforium=0.42 teteArc=0.31 teteRampant=0.51`, le reste aux défauts.

**Modèle Soissons** (G, l. 3843-3846, et l. 3706, 3808) : `largeur=12.5 elancement=2.368 basCote=0.455 brisureArcades=0.78 chapiteau=0.3 triforium=0.455 appui=0.605 glacis=1.7 arase=1.065 piles=colonnette lancettes=2 contrefort=2.3 teteArc=0.59 teteRampant=0.94 batteries=2 rampant=0.7 culee=0.82`, le reste aux défauts. Vitrage de 10,06 m, soit 2,05 fois l'entre-deux des piles.

**Modèle Longpont** (G, l. 3838-3841, et l. 3706, 3809) : `largeur=13.4 elancement=2.0075 travee=0.445 brisureArcades=0.93 chapiteau=0.32 triforium=0.485 arase=1.035 piles=ronde lancettes=2 contrefort=3 teteArc=0.77 teteRampant=1.01 batteries=2 teteArcBas=0.29 teteRampantBas=0.55 rampant=0.51 culee=0.648 bombement=0`, le reste aux défauts.
Deux adaptations, sans refonte : le bombement est nul, car la voûte du bas-côté toucherait le triforium dès 0,10 m avec des arcades à 0,93 ; la frise de la corniche est réduite de 0,44 à 0,23 m, faute de place au-dessus des fenêtres. Arc haut : le dessus relevé, r 1,02, est refusé, « arc-boutant plus haut que la corniche » ; 1,01 est admis, soit 7 cm plus bas.
**Modèle Braisne** (G, § 13.5 pour la façade ; le reste mesuré pour ce lot sur Dehio, pl. 365 et 381) : `largeur=10 elancement=1.78 travee=0.55 basCote=0.55 brisureArcades=0.77 chapiteau=0.26 triforium=0.485 appui=0.68 arase=1.04 piles=ronde facade=pignon lancettes=1 teteArc=0.6 teteRampant=0.9 rampant=0.68 comble=1.43 bombement=0.03`, le reste aux défauts.
96 000 triangles. Le bombement est presque nul pour que la voûte, épaissie au 1/200, tienne sous la charpente.

| Cote de Braisne, en m | Planche | Mesure | Modèle |
|---|---|---|---|
| Largeur de la nef | 381 ; 365 | 10,0 ; 10,0 ± 0,2 | 10,0 |
| Clef de la nef | 381 | 18,1 ± 0,2 | 17,8 : compromis ; `elancement=1.81` donne 18,1 et est admis, mais porte l'arase à 18,8 pour 18,2 relevés |
| Travée | 365 | 5,5 ± 0,1 | 5,5 |
| Axe de la pile au nu intérieur du bas-côté | 381 ; 365 | 5,4 ± 0,15 ; 5,6 ± 0,2 | 5,5 |
| Dessus des chapiteaux des grandes arcades | 381 | 5,4 ± 0,15 | 4,6 : plus haut, la voûte du bas-côté touche le triforium |
| Sol du triforium | 381 | 9,2 ± 0,15 | 8,6 : plus haut, l'arcature n'a plus sa place sous l'appui |
| Bas du vitrage haut ; sommet des lancettes hautes | 381 | 13,3 ; 17,3 ± 0,2 | 13,3 ; 17,0 |
| Fût des piles, rond | 381 | 0,78 ± 0,05 | 0,82 |
| Arc-boutant, un seul : intrados, dessus (r) ; pente | 381 | 0,65 ; 0,98 ; 0,68 | 0,60 ; 0,90 ; 0,68, sous la corniche |
| Lancettes simples, largeur | 381 | 1,4 en haut ; 1,2 à 1,4 en bas | 1,4 |
| Haut du mur de la nef | 381 | 19,1 ± 0,2 ; G : 18,2 à la façade | 18,5 |

La naissance S sort à 19,61 m à Longpont et à 22,83 à Soissons, comme le script de G ; les relevés disent 19,1 et 23,2 (l. 3854).

## 5. Signatures et fichiers

Lot 1, dans `src/cgarchi/` : `gothic_arc.{h,cpp}` (arc brisé, baie), `gothic_plate.{h,cpp}` (dalle percée, contour entaillé d'arcades),
`shape_grammar_gothic.{h,cpp}`, `data/grammar_gothic_church.grammar`. Terminaux : `dalle`, `rouleau`, `arcboutant`, `croupe` ; leur contrat est dans l'en-tête.
Lot 2 : `gothic_support.{h,cpp}` (pile cantonnée, colonnette, table), renfoncements borgnes de `gothic_plate` et de `dalle`, terminaux `pile` et `faisceau`.
Une pile donne sept pièces, un faisceau six ou sept ; elles suivent celles du lot 1, dont les rangs ne changent pas.
Contrôles : `test/gothic_church_checks.h`, `test/tu_cgarchi_gothic_support.cpp`, `test/tu_cgarchi_gothic_plate.cpp`, `test/tu_cgarchi_gothic_church.cpp`, `cgarchi-cli/tests/check_gothic_church_commands.py`.

Lot 3 : `gothic_vault.{h,cpp}` (travée polygonale : nervures, voûtains, sommiers, clef), terminaux `voute` et `voute_abside`. Seize pièces par travée, vingt-cinq à l'abside, à la suite des autres : les rangs des lots 1 et 2 ne changent pas.
Contrôles : `test/gothic_vault_checks.h`, `test/tu_cgarchi_gothic_vault.cpp`.

Lot 4 : `gothic_tracery.{h,cpp}` (remplage, verre et barlotières, en dalles de `gothic_plate`), terminaux `remplage` et `vitrage`. Une pièce par fenêtre à deux lancettes, trois à quatre ;
avec `vitrages=oui`, un panneau et ses barres. Elles suivent celles des lots 1 à 3, dont les rangs ne changent pas.
Contrôles : `test/gothic_tracery_checks.h`, `test/tu_cgarchi_gothic_tracery.cpp`.

Lot 5 : terminal `bois` de la bibliothèque `gothique`, une pièce droite aux faces de `dalle`, pour les bois en long, en rayon et en pan ; les bois en travers sont des `roman.bois`, réemployé sans changement. Tout le reste est dans la grammaire.
Les bois sont les dernières pièces : les rangs des lots 1 à 4 ne changent pas.
Contrôles : `test/gothic_carpentry_checks.h`, `test/tu_cgarchi_gothic_carpentry.cpp`.

Signatures :

```cpp
// gothic_tracery.h (livre)
struct Window { double axis, sill, springing, width; };
std::vector<PiercedPlate> Tracery(const Window&, const TracerySections&, int lights, int segments);   // une dalle par ordre
std::vector<PiercedPlate> Glazing(const Window&, const GlazingParts&, int segments);                  // panneau, puis barres

// gothic_vault.h (livre)
struct VaultSide { Point2 from, to; double rise, raise; VaultSideKind kind; };      // formeret, doubleau, doubleau de la travee voisine
struct VaultBay  { std::vector<Point2> feet; Point2 key; std::vector<VaultSide> sides; double springing, rise, raise; RibSize diagonal, transverse, wall;
                   double doming, thickness, keyRadius, embedment, seat; int courses, steps; };
struct VaultPiece { VaultRole role; Solid solid; std::size_t intrados; UvMap uv; };  // nervure, voutain, sommier, clef ; RomanPiece::soffit garde `intrados`, pour ThinnestWeb
std::vector<VaultPiece> BuildVault(const VaultBay&);
```

Lot 6 : `parameterized_gothic_church.{h,cpp}` (forme « Gothic Church », sur le patron de la basilique), `gothic_church_print.{h,cpp}` (réglages d'une pièce imprimée, communs à `DeriveForPrint` et à la CLI), `notes` dans `RomanesqueDerivation` et `PrintFile`.
Page : `maker/web/church_gothic.html`, `js/pages/church_gothic.js`, `js/gothic_church.js` (libellés, modèles, motifs accentués). `buildPanel` et `createShell` acceptent des libellés, `mountPrintExport` un groupe sans relief ; les autres pages ne les emploient pas.
Contrôles : `test/gothic_print_checks.h` (épaisseur de l'union sous les faces visibles), `test/tu_cgarchi_gothic_church_shape.cpp`, `cgwasm/tools/check_gothic_church_page.mjs`, `gothicPrintFailures` de `print_export.mjs`.

- Le lot 6 modifie aussi `gothic_parametric_catalog.*`, `cgwasm/wasm_api.cpp` (`shapeError`),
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
| Chevron ; croix de Saint-André | 0,145 ; 0,09 | 1,45 ; 0,9 | 0,7 ; 0,45 |

- **Règle selon l'échelle** (GE-69) : rien sous 0,8 mm quand c'est possible, et chaque écart annoncé, dans la page, dans `print.notes` de la CLI et dans `notes` du module.

  | Élément | Règle | Bascule |
  |---|---|---|
  | Vitrages, barlotières | retirés | toute échelle |
  | Charpente | retirée en entier : elle ne se voit que par les jours de la façade, et ses bois retiendraient la résine | toute échelle |
  | Voûtains de 0,12 m | épaissis à 0,8 mm imprimés, vers le haut, 0,20 m au plus ; l'épaisseur la plus faible entre deux facettes, mesurée sur la pièce, est annoncée | au-delà du 1/150 ; annonce dès le 1/108 ; nominal sous 0,8 mm au-delà du 1/250 |
  | Toit de la nef, 0,25 m d'aplomb, 0,13 en vrai à 58° | épaissi à 0,8 mm imprimés, par-dessous, 0,20 m d'équerre au plus | au-delà du 1/165 ; sous 0,8 mm au-delà du 1/250, et signalé |
  | Toits des bas-côtés, 0,20 m d'aplomb | tels quels, signalés | selon leur pente |
  | Meneaux de 0,16 m | tels quels, signalés | au-delà du 1/200 |
  | Colonnettes de 0,22 m, ogives de 0,23 m | telles quelles, signalées | au-delà du 1/275 et du 1/287 |

- `DeriveForPrint` porte l'épaisseur du voûtain à 0,8 mm imprimés, dans la limite de 0,20 m (GE-13), soit 0,16 m au 1/200. L'épaississement va vers le haut ; les refus sont réévalués, avec leur motif.
- **Toit de la nef.** Son dessous descend, son dessus ne bouge pas : la silhouette reste, l'égout gagne 5 cm de hauteur au 1/200, 22 au plus, et couvre d'autant une corniche visible sur 0,33 m. Sans charpente à l'impression, le comble est libre ; les voûtes restent sous l'arase, et le toit ne passe sous elle qu'au-dehors du nu intérieur.
  Vers le haut, le faîte et la rive de la façade monteraient. Plafond de 0,20 m, celui des voûtains : au-delà du 1/250, l'un et l'autre passent sous le seuil ensemble. `let surepaisseurToit`, nulle dans la grammaire embarquée, est écrite par `PlanGothicPrint` dans une copie du texte : ni paramètre, ni entrée de la page, du catalogue ou du graphe.
- **Épaisseur des voûtains entre deux facettes** : `ThinnestWeb` croise chaque face du dessous avec celles du dos, et garde la plus faible distance d'équerre là où le voûtain est seul, ni caché ni doublé par une nervure, un sommier ou la clef.
  L'affichage ne change pas. Le seuil de 0,8 mm est [hors source].
- **Poches de résine.** Les combles sont fermés : au-dessus des voûtes hautes et des bas-côtés. Jours nécessaires : pignon ouest, et un par comble de bas-côté.
  Appui : bahuts « percés d'ajours pour éclairer et aérer la charpente » (VLD II, BAHUT, relu dans le texte extrait). Avec ces jours, l'église entière n'a aucun grand vide clos [M].
- Encombrement du prototype au 1/100 : 542 × 296 × 372 mm.
- Couverture : une ardoise a 10 à 15 mm d'épaisseur [VLD I, ARDOISE] [T], soit 0,1 à 0,15 mm au 1/100, sous le détail minimal de 0,2 mm. Toit lisse. Le relief existant pose des tuiles **canal**, fausses sur 58° ; l'export le refuse avec son motif, comme le relief des pierres, et la page ne l'offre pas. Les pans restent plans et convexes, ce qu'exigerait `AddTileRelief` [V].
- Barlotières de 0,03 × 0,022 m [VLD I, ARMATURE, fig. 7] [T] : 0,3 mm au 1/100. Avec les vitrages, ils ne sont que dans le GLB ordinaire : la pièce imprimée ne les a jamais.

## 7. Conventions GE (préfixe absent du dépôt suivi)

| N° | Convention |
|---|---|
| GE-1 | Mur haut de 1,0 m centré sur l'axe des piles ; nu de la pile haute à 0,9 m (G § 0.6) |
| GE-2 | Appentis arrêté 0,30 m sous `appui` : G donne la même cote au toit et à l'appui. La baie commence 0,20 m au-dessus (GE-72) |
| GE-3 | Triforium aveugle en arcature plaquée : panneau percé de 0,45 m devant un mur de 0,55 m. Le passage de 0,9 m de G § 4 n'est pas creusé |
| GE-4 | Arcature : baies de 0,84 m, au pas de 1,15 m, en nombre déduit de la travée |
| GE-5 | Fenêtres basses : la moitié de la travée, 3 m au plus, et 0,10 m au moins d'une culée à leur bord ; appui à 0,15 H, naissance 0,35 m au-dessus du chapiteau |
| GE-6 | Dos des nervures 9 cm au-delà de l'extrados, dans le voûtain ; G dit la nervure « extradossée », l'écart est invisible |
| GE-7 | Rives des voûtains 5 cm dans les murs |
| GE-8 | Bombement du bas-côté réduit au prorata de la ligne de clef |
| GE-9 | Faisceau de trois colonnettes sur un dosseret plein ; sans lui, chaque pile garde une fente close de 0,2 m³ [M] |
| GE-10 | Arc-boutant large de 0,45 fois la culée, soit 0,68 m : rapport mesuré sur un plan de VLD I (§ 14). Le prototype a 0,60 m |
| GE-11 | Première et dernière lignes : demi-piles adossées, pour ne rien laisser traverser la façade ni le mur est |
| GE-12 | Culées à travers l'appentis, avec filet de pierre (G § 8.2 [T]) : exception à la règle romane « rien ne traverse un toit » |
| GE-13 | Voutain jusqu'à 0,20 m, pour l'impression |
| GE-14 | 3 et 4 travées admises, pour des modèles légers |
| GE-15 | Abside : contreforts d'angle de 1,9 m de saillie, 1,3 m au-dessus du triforium ; larges de 1,2 m au plus, bornés par les fenêtres : 1,06 m aux défauts. Largeur et glacis sans source |
| GE-16 | Façade nue, provisoire, hors du choix `facade=pignon` (GE-81) : mur nu de 1,05 m ; portail sans ébrasement de 3,20 m, naissance à 4,20 m ; une fenêtre de 0,43 W, naissance S, appui à 0,4 H et 0,60 m au moins au-dessus du portail, qui a une cote fixe ; une fenêtre par bas-côté ; trois jours de comble : 1,0 m de large, de 2,5 à 4 m au-dessus de l'arase, naissance de l'arc ; 0,70 m, de 1,7 à 0,95 m sous l'appentis. Haut du mur : GE-77 |
| GE-17 | Remplage sans surhaussement (d = 0), sans lobes, écoinçons pleins |
| GE-19 | Tête de l'arc-boutant enfoncée de 10 cm dans la pile haute, contre VLD I, fig. 53, qui la veut libre [T] : sans prise, le modèle ferait deux morceaux |
| GE-20 | Tailloir carré, côté 1,14 fois la pile hors tout, soit 2,12 m, et assez pour porter le faisceau de la nef et la pile haute ; carré jusque vers 1250 [VLD I, ABAQUE] [T]. Profil : un bandeau et un biseau, sans source |
| GE-18 | Pas de chevrons ajusté pour diviser la travée : cinq pas par ferme, deux fermes par travée aux défauts (GE-59) |
| GE-21 | Ardoise lisse ; teinte (88, 98, 112) sans source |
| GE-22 | Rouleau des grandes arcades : 0,30 m de haut [VLD I, APPAREIL] [T], 0,52 m d'épaisseur, en retrait de 0,24 m des deux nus du mur ; épaisseur et retrait sans source |
| GE-23 | Fenêtres hautes : 0,40 m de moins que le formeret, et 0,51 m au moins de l'axe d'une pile à leur bord ; 0,44 m de l'arête des pans à l'abside |
| GE-24 | Fenêtres basses de l'abside : les trois quarts du pan intérieur au plus. Bout des bas-côtés : la moitié du bas-côté, 2,8 m au plus, et 0,10 m au moins d'une pile haute à leur bord |
| GE-25 | Culée : glacis de 1,2 m sous le sol du triforium à 0,6 m au-dessus ; tête en pente de 0,8 m autour du rampant ; 0,4 m en avant du mur dans le bas-côté, de la face que G § 0.6 donne à la culée |
| GE-26 | Pile haute : dosseret jusqu'au nu de 0,9 m (GE-1), à 0,10 m des fenêtres voisines ; pied droit, 0,10 m sous le dessus du tailloir de la pile, qui le porte ; tête en glacis de 0,3 à 1 m sous l'arase, relevée au dehors à 0,05 m au-dessus de l'arc-boutant quand il monte plus haut : elle le reçoit toujours |
| GE-27 | Toits : épaisseur verticale de 0,25 m, 0,20 m à l'appentis ; égout de 0,35 et 0,30 m ; à l'ouest, ils butent dans la façade (GE-77) |
| GE-28 | Corniche haute : saillie de 0,33 m [T, VLD VII, PROFIL, fig. 13], dos parallèle au toit ; assises : GE-76 |
| GE-29 | Prises entre pièces de 3 à 12 cm, 30 cm pour les contreforts d'angle de l'abside, 10 cm dans le sol, 2 cm de décalage aux première et dernière lignes, clef noyée de 16 cm dans l'onglet de deux pans : sans rôle architectural, pour que l'union soit d'un seul tenant et sans faces confondues |
| GE-30 | Sol : dalle de 0,40 m, qui déborde de 0,20 m au moins |
| GE-31 | Base de pile : socle octogonal de 0,65 m, glacis jusqu'à 0,80, plinthe jusqu'à 1,00 [F, Reims] ; débords de 0,19 et 0,14 m, pied des fûts en cône de 0,12 m au lieu des tores, sans source |
| GE-32 | Chapiteaux : aux piles, GE-75 ; 0,30 et 0,15 m aux faisceaux, dans un banc de 0,40 à 0,45 m [T]. Biseau de 0,08 m à 45°, ni feuillage ni astragale, sans source |
| GE-33 | Faisceau : colonnettes de 0,22 m [F, CONSTRUCTION, fig. 28], à 8 côtés ; écart de 0,30 m, dosseret à redents de 0,72 et 0,20 m de large, tailloir commun de 0,90 m, sans source |
| GE-34 | Retombées sans pile : même faisceau contre les culées dans les bas-côtés, sauf à la dernière ligne, où il serait noyé dans le mur est ; une seule colonnette par arête de l'abside. Du sol à la naissance, sur un socle de 0,45 m. Sans source |
| GE-35 | Demi-piles des deux bouts (GE-11) : coupées à 0,10 m à l'ouest et 0,46 m à l'est de leur axe ; le noyau et les colonnes s'arrêtent 5 et 10 mm avant la base et le tailloir |
| GE-36 | Panneau d'arcature en saillie de 0,03 m sur le nu du mur. Nef seule : l'abside n'a pas d'arcature |
| GE-37 | Bandeaux intérieurs au sol du triforium et à l'appui des fenêtres hautes, saillants de 0,12 m ; ils font bague sur les faisceaux [T]. Cote et profil sans source. La bague de l'appui manque quand le chapiteau l'atteint |
| GE-38 | Larmier sous les fenêtres basses, saillant de 0,12 m, à 55° (G : 50 à 70° [T]) ; corniche des bas-côtés de 0,20 × 0,32 m. Saillies sans source |
| GE-39 | Filets de pierre sur l'appentis : 0,15 m contre le mur de la nef, colliers de 0,12 × 0,10 m autour des piles hautes et des culées. Cotes sans source ; ni caniveau ni gargouille |
| GE-40 | Nervures à section rectangulaire, sans moulure : doubleaux 0,40 × 0,40 m, ogives 0,23 × 0,33 m, formerets de la moitié d'une ogive. Leur dos déborde les flancs de 2 cm. Cotes de G, sections sans source |
| GE-41 | Voûtains portés par les flancs des nervures, où ils entrent de 6 cm ; à leur croisement sur une ogive, l'épaisseur tombe à 0,6 fois la leur. Sans rôle architectural ; la source les dit seulement portés, jamais liés (§ 14) |
| GE-42 | Sommier : lits fermés par cinq faces de direction fixe, sauf contre un mur (GE-71), 2 cm devant les nervures, rentrés de 4 cm en haut ; il passe derrière un pied d'ogive pris dans le mur. Les voûtains partent 0,30 m sous le lit supérieur, ou plus haut, dès que l'ogive est à 12 cm de ses voisines. Cotes sans source |
| GE-43 | Voûte du bas-côté surhaussée quand la grande arcade, rouleau compris, passerait à moins de 0,10 m sous elle : les arcs partent d'aplomb. Admis par le tas de charge, sans cote de source |
| GE-44 | Clef : cylindre de 0,60 m à 12 côtés, 5 cm sous les ogives, 15 cm au-dessus du voûtain. Saillies sans source |
| GE-45 | Bombement compté sur la plus longue ligne de clef construite, prise des nervures comprise ; elle passe 1 à 3 cm sous l'extrados de l'ogive. Les voûtains restent donc sous le niveau que la grammaire réserve, de 9 cm au plus (GE-68) |
| GE-46 | Tailloir des faisceaux de la nef élargi jusqu'à 1,5 cm du bord des fenêtres hautes, et tailloir du bas-côté assez large pour ses ogives ; les pieds des nervures s'y resserrent, au quart de leur largeur au plus. Largeurs sans source |
| GE-47 | Ligne de clef : aucun rang à moins de 0,20 m d'elle, le long de l'ogive. Cote sans source, contre les replis |
| GE-48 | Sommier : 0,12 m au-dessus du lit supérieur du tas de charge, le temps que son dernier lit rentre dans les nervures. Cote sans source |
| GE-49 | Départ des voûtains : 0,30 m sous le lit supérieur, mais jamais plus bas que les deux tiers de sa hauteur, pour les petits sommiers. Règle sans source |
| GE-50 | Bas-côtés : pieds des ogives reculés de 0,10 m vers l'axe des piles, le long de la nef, pour dégager la grande arcade. G les met au pied du formeret ; la clef monte de 7 cm. Le formeret et le doubleau ne bougent pas. Recul sans source, choisi par l'utilisateur |

| GE-51 | Épure des remplages tracée sur les axes des membres, l'axe du plus grand arc étant le bord de la baie ; la demi-section se porte de part et d'autre (G § 4.4). La moitié du cadre est donc dans le mur, où la pièce n'entre que de 0,06 m. Prise sans source |
| GE-52 | Sections rectangulaires, sans moulure : premier ordre 0,25 × 0,50 m, second ordre 0,16 × 0,36 m (G § 0.3 et 4), au milieu de l'épaisseur du mur. Une fenêtre à deux lancettes n'a que le premier ordre. Place dans le mur sans source |
| GE-53 | À quatre lancettes, le second ordre est une dalle plus mince prise dans les grandes lancettes du premier. Les membres se pénètrent [G § 9, Choisy, « ils ne s'accolent pas », T] : le premier ordre mord de 4,5 cm sur le côté des petites lancettes voisin de ses membres, mais laisse les petits œils entiers (choix de l'utilisateur, sans source). Leur rayon se compte depuis la demi-section du premier ordre, `L/8 − 0,125` au lieu de `L/8 − 0,08`, centre inchangé : ils sont tangents au jour de la grande lancette. Ce jour étant tracé en cordes, le rayon s'y réduit encore de ce qu'il faut : 0,482 m pour 0,493 aux défauts, 0,423 à 16 segments |
| GE-54 | Aucun jour de lancette à moins de 0,50 m : quatre lancettes dès 2,82 m, deux dès 1,50 m, sinon pas de remplage. Vaut aussi quand `lancettes` demande plus. Cote sans source ; G compte une seule lancette sous 1,55 m |
| GE-55 | Vitrages absents par défaut. Un panneau de verre de 0,01 m, d'un seul tenant sur la baie, au milieu des meneaux, où G § 4.4 met la feuillure ; Choisy veut le vitrage haut près du nu intérieur. Ni plombs, ni vergettes, ni montants |
| GE-56 | Barlotières de 0,03 m de haut et 0,022 de large, scellées de 0,04 m : une à la naissance des lancettes [T], les autres au même pas, 0,80 m au plus, sur toute la hauteur, œils compris ; pas de fer cintré dans les œils. Contre le verre, dedans aux fenêtres hautes et dehors aux basses : G dit la pose par le dehors en haut, par le dedans en bas [T] ; le côté des barres en est déduit |
| GE-57 | Les meneaux posent sur l'appui, sans base, chapiteau ni seuil. Appui plat, sauf aux fenêtres hautes, où ils descendent dans la pente (GE-72) |
| GE-58 | Finesse : lancettes et œil gardent les trois quarts des segments dès 1,75 m de portée, la moitié en dessous ; à 32 segments, les cordes s'écartent de l'arc de 2 cm environ. Seuil sans source, pour le budget |
| GE-59 | Fermes : `⌈t / 3,60⌉` par travée, cinq pas de chevron chacune. Le pas va de 0,36 à 0,72 m ; G dit 0,62 et 3,1 m [F]. Entre la dernière travée et la croupe, un pas voisin de 0,62 m. La dernière ferme est 8 cm à l'ouest du centre de l'abside, sous le bout du faîte. Borne de 3,60 m sans source |
| GE-60 | Trois faux entraits au lieu de deux quand le vide entre les murs, `W − 1`, dépasse 12 m, donc dès `largeur > 13` [G § 8.1 ; choix de l'utilisateur] ; hauteurs de Paris, 0,26, 0,50 et 0,73 [F]. Deux : 0,50 et 0,77 [D] |
| GE-61 | Deux sablières de 0,26 × 0,26 m, enfoncées de 3 cm dans l'arase, à onglets autour de l'abside : l'une sous le pied des chevrons, l'autre à 4 cm du nu intérieur. Entraits et blochets les mordent de 4 et 5 cm. Le chevron part donc de l'arase, sans bahut ; places sans source |
| GE-62 | Sections de G : entrait 0,27, arbalétrier 0,19, faux entrait 0,22, poinçon 0,23, chevron 0,145. Sans source : chevron aussi haut que large, faux entraits des chevrons-fermes de 0,13 × 0,15, esseliers, jambettes et blochets de 0,11 à 0,20. Bois assemblés par pénétration de 4 cm, sans tenon ni cheville ; chevrons et arbalétriers entrent de 3 cm dans le toit. Les largeurs diffèrent de 1 à 3 cm d'une sorte à l'autre : aucune face confondue |
| GE-63 | Esselier du premier faux entrait aux deux tiers de sa hauteur sur le chevron, soit 0,33 du comble à deux faux entraits [F, Saint-Ouen] ; 0,17 à trois, où il devient presque plat ; jambette d'aplomb, sur le mur, à 6 cm de son nu intérieur. Pas de sous-arbalétriers ni de moises pendantes |
| GE-64 | Liens en long, dans l'axe : un sous-faîte de 0,20 m sur les derniers faux entraits, et des croix de Saint-André d'un poinçon à l'autre [F, Saint-Ouen]. Ni panne ni pièce de faîte [T]. Le plan annonçait des faîtières : aucune sur l'ardoise, où G met une crête de plomb (étape 4) |
| GE-65 | Croupe : quinze chevrons rayonnants, un tous les 11,25° ; G dit six par quart de cercle, soit 15° [T, tours rondes]. Aux quatre arêtes et dans l'axe, une demi-ferme sur un entrait rayonnant ; les huit chevrons voisins des arêtiers butent contre eux à 0,68 m du poinçon. L'enrayure est à mi-hauteur. Omise : la grande pièce inclinée en long de Paris, dont G ne donne aucune cote |
| GE-66 | Appentis : une demi-ferme par travée, en son milieu, car culées et piles hautes occupent les lignes ; l'entraxe est inconnu de G. Entrait de 0,24 × 0,25 m, 0,10 m au-dessus du sol du triforium, scellé de 0,15 m aux deux bouts ; poteau sous la panne, à 0,45 de la portée `A − 0,50` depuis le mur, mais à 0,58 m au moins de l'axe du jour de la façade, qui est à 1,60 m : panne et poteau à 2,18 m du mur pour une portée de 3,50 à 4,84 m, à 1,02 m en dessous, soit de 0,29 à 0,62 de la portée ; poteau mural, trois contre-fiches [F, Amiens], omises sous un poteau de moins de 0,80 m. Sections ajustées au comble, plus basses que celles d'Amiens |
| GE-67 | Cours de l'appentis : une panne médiane d'un tenant, scellée dans la façade et le mur est, écartée du jour d'aération ; une panne haute et une sablière de rive, coupées entre piles hautes et entre culées, où elles portent. Amiens a deux sablières de rive et des corbeaux [F] : une seule ici, et l'entrait scellé dans les murs au lieu des corbeaux : simplification. Chevrons au pas de 0,60 m environ, arrêtés aux piles hautes et aux culées |
| GE-68 | Trois pas par rang de voûtain, avec ou sans charpente [décision de l'utilisateur au lot 6] : les pierres ne dépendent pas de `charpente`. Quatre pas coûteraient 5 400 triangles. Le voûtain y perd au plus 5 cm de hauteur : aucun point n'est au milieu d'un rang |
| GE-69 | Pièce imprimée : seuil de 0,8 mm [hors source] sur l'épaisseur nominale ; vitrages et charpente toujours retirés ; voûtains épaissis vers le haut et toit de la nef par-dessous, 0,20 m au plus ; épaisseur réelle la plus faible des voûtains annoncée ; toits des bas-côtés et meneaux jamais épaissis [décisions de l'utilisateur] (§ 6) |
| GE-70 | Un chevron de bas-côté dont une joue passe à moins de 2 mm de celle d'une culée ou d'une pile haute a 4 mm de plus de chaque côté : aucune face confondue |
| GE-71 | Sommier contre un mur : son flanc part de la rive 2 cm devant l'extrados du formeret, à chaque lit, puis rejoint la face qui suit l'ogive. Aucun sommier ne passe devant une fenêtre. Forme sans source, choisie par l'utilisateur |
| GE-72 | Appui des fenêtres hautes en pente, `glacis` = 1,2 à 1,7 m [T, G l. 3627 ; F, Longpont 1,2 et Soissons 1,7, l. 3697-3705] : arête de 0,10 m sous le verre, au milieu du mur, pente des deux côtés et larmier de 0,12 m dehors [T, VLD I, APPUI, fig. 1] ; baie et meneaux commencent plus bas et s'y noient. Saillie, largeur d'arête et hauteur du nez (0,12 m) sans source ; feuillure omise. **Tension** : G l. 3517 veut une fenêtre d'au moins 2 fois l'entre-deux des piles. Le texte de VLD compte « le filet de ces combles, et l'appui » à part, donc la règle porte sur le vitrage : 7,03 m pour 4,70 aux défauts, soit 1,50 fois, contre 1,68 avec l'ancien appui de 0,35 m ; 1,77 à Longpont ; 2,05 à Soissons. Défaut à 1,2, la plus petite valeur relevée, qui ôte le moins de verre. Tenir la règle aux défauts demanderait une nef plus haute ou un triforium plus bas, donc d'autres proportions que U3 |
| GE-73 | Brisure des grandes arcades réglée à part de celle des voûtes : les arcades relevées sont plus aiguës, G le dit sans donner la brisure [T, l. 3854] ; 0,78 à Soissons et 0,93 à Longpont en sont déduits, d'après l'écart de leur sommet au relevé [D]. Défaut 0,667, comme avant |
| GE-74 | Bombement réglable, 0 admis. G se contredit : flèche de 0,50 m sur la ligne de clef (l. 143 et 571), « plus de bombement domical » (l. 3292). Lecture retenue : « domical » vise une clef plus haute que celles des formerets et doubleaux ; ici elles sont au même niveau et 0,50 est la flèche des rangs. Aucune des deux lignes ne l'emporte : défaut 0,50 gardé |
| GE-75 | Chapiteau de pile : 1,1 fois le diamètre du noyau, tailloir compris, au milieu de 0,95 à 1,25 [T, G l. 3889] ; tailloir : un quart, entre 0,2 et 0,3 [T, l. 3892]. Diamètre compté sur le noyau, sans les colonnes engagées, qui portent le même chapiteau. Aux défauts, 1,32 m au lieu de 1,14 |
| GE-76 | Corniche haute à deux assises [T, G l. 1001] : frise en gorge de 0,44 m, à deux facettes sous un listel de 0,08, larmier de 0,22 [F, Troyes] ; listel vertical, le toit s'égouttant sans chéneau [T, l. 1002]. Amiens a 0,60 et 0,30 (l. 1760), trop pour la place au-dessus des fenêtres. La frise se réduit de moitié au plus pour laisser 2 cm au-dessus des fenêtres hautes ; au-delà, refus. Dans le mur, le dessous d'une assise garde sa pente : prises de 3 mm et 8 cm pour les deux assises de la frise, 10 cm pour le larmier, afin que rien ne descende dans les baies ; la première tient surtout à la deuxième, où elle monte de 10 cm au moins. Facettes, réduction, jeu et prises sans source ; ni crochets ni feuilles. Corniche des bas-côtés inchangée (GE-38) |
| GE-77 | Façade : le mur dépasse les toits de 0,05 m, sous une tablette rampante de 0,22 m qui recouvre le toit en filet sur 0,12 m, sans solin, avec une pierre d'arrêt en bas [T, G l. 2533]. Il déborde le mur haut de 0,46 m et celui des bas-côtés de 0,35 m, pour masquer l'égout et la corniche. Cotes sans source. Les portails, les tours et la galerie restent libres : tout tient dans `Rampants` et dans le contour du mur |
| GE-78 | Domaines élargis à Soissons et à Longpont [G l. 3838-3848] : `contrefort` jusqu'à 3 m, `teteArc` de 0,25 à 0,80, `teteRampant` jusqu'à 1,05, `rampant` de 0,50 à 0,71. Les refus du § 4 gardent la géométrie, sauf en un point : l'ancienne borne de `teteRampant` évitait aussi que l'arc-boutant dépasse la pile haute, dont la tête suit maintenant (GE-26) |
| GE-79 | Deux arcs-boutants superposés (`batteries=2`) : naissance, portée et pente de Longpont et de Soissons [F, G § 13.2] ; la disposition se voit aussi hors du Soissonnais (l. 3114) ; rayon 1,1 L, centre sous la tête [F, mesuré sur la pl. 383 pour ce lot]. Vide d'au moins 0,30 m entre les deux arcs, sans source. Un seul arc garde le tracé du § 2 |
| GE-80 | Piles : fût nu de 0,082 W [F, Longpont, 1,10 pour 13,4 m] ; fût de 0,10 W à une colonnette de 0,2 diamètre, côté nef [F, Soissons, 1,23 et 0,24 m]. Colonnette prise au quart dans le fût, alors que G la dit tangente : tangente, elle ne tiendrait que par une ligne. Tailloir carré comme aux autres piles, celui de Soissons est octogonal |
| GE-81 | Façade à pignon [F, Braisne, G § 13.5] : mur de toute la largeur jusqu'à l'arase ; cotes en parts de W, W = 10 m. Entraxe des portes : celui des vaisseaux : 7,75 m au modèle, 8,0 au relevé. Mesurés sur la pl. 418 pour ce lot, sans cote dans G : arc du porche (demi-ouverture 0,412 W, naissance 0,41 W), pieds (0,69 W) et pointe (1,2 W) du gable, lancettes, toit du porche de 0,74 à 1,05 W |
| GE-82 | Rose : 8,0 m hors tout et 7,1 m de jour pour W = 10 ; douze divisions dessinées sur la pl. 418, redents émoussés à 3 cm pour rester clos. Son axe est aussi haut que le permettent la voûte et la frise. Écarts du modèle de Braisne aux cotes de G : axe à 13,68 m pour 13,5 ; arase à 18,51 pour 18,2 ; pied du pignon large de 11,42 pour 10,3, car le pignon couvre les murs de la nef, épais de 1 m ; pointe à 26,68 pour 25,4, conséquence de l'arase, de ce pied et de la pente de 55° gardée ; corps large de 23,26 pour 23,2 |
| GE-83 | Porche : 5,4 m de saillie au milieu, 3,6 sur les côtés [F]. Quatre ressauts au milieu et deux sur les côtés, colonnettes, boudins, bases et chapiteaux unis : nombre et profils sans source, sculpture absente. Derrière son gable, épais de 0,45 m, le massif du milieu descend en cuvette sous le jour de la rose, sans source : contre la façade, aucun jour n'est bouché aux défauts ni à Braisne ; sur d'autres réglages le massif reste plein et peut en boucher quelques centièmes (Dt-387) ; vu de face, la pointe du gable en couvre 9,9 %, comme elle le fait sur la pl. 418 |
| GE-84 | Contreforts de la façade : largeur 0,12 W, saillies de 0,08, 0,05 et 0,022 W, deux glacis ; corniche de 0,42 et 0,20 m ; épaisseurs des murs et des toits. Sans source : la planche est une élévation |
| GE-85 | Combles latéraux profonds d'une travée, en travers du bas-côté, à la place des premiers arcs-boutants ; crête plus basse que celle de la nef, alors que la planche les dessine de même hauteur ; la pente est celle de la nef et la largeur, celle de la travée. Sans charpente. Profondeur sans source. La première travée de la nef, prise entre eux, n'a ni fenêtre haute ni appui : mur plein |
| GE-86 | Lancettes des combles et du pignon ouvertes, sans vitrage ni remplage : elles aèrent les combles. La rose seule reçoit un verre (`vitrages=oui`) |
| GE-87 | Ardoise sur le porche et les combles latéraux, comme ailleurs ; G ne dit pas leur couverture. À l'impression, les toits des combles latéraux s'épaississent avec celui de la nef |
| GE-88 | `lancettes=1` : une lancette de 0,14 W à chaque fenêtre, sans meneau ni œil [F pour Braisne : VLD, FENÊTRE, fig. 12, G l. 1514 ; largeur mesurée sur la pl. 381]. Son sommet est à 1,1 m sous celui de l'extrados des nervures ; à l'abside, même largeur et même règle, sans source |

## 8. Contrôles

| Contrôle | Doit pouvoir échouer sur |
|---|---|
| Pièce close, orientée, volume positif (`romanesque_mesh_checks.h`) | une face retirée ; une face retournée |
| **Pas de repli** de plus de 0,1 mm : enroulement jamais négatif, pièce par pièce, aux hauteurs exactes | voûtains partant trop bas ; bout de voûtain coupé vers le dedans ; un point d'intrados poussé à travers l'extrados |
| **Pas de jour nervure-voûtain** : points des arêtes hautes dans un voûtain, un sommier ou un mur ; aucun dehors | dos des nervures 5 cm sous l'extrados : 108 603 points [M] ; une ogive descendue de 0,5 m |
| Dessus des voûtains sous le niveau réservé, nef et bas-côtés | bombement compté de flanc à flanc |
| Clef surhaussée, 0,10 m au-dessus du rouleau (GE-43) | jeu retiré de la formule |
| Grande arcade vue du bas-côté : libre sur les deux modèles, 14 cm masqués au plus à `basCote=0.37` | recul des pieds annulé ; sommier 4 cm plus en avant |
| Voutain engagé dans le mur : tout le bord de rive | rive déplacée de 6 cm vers la nef |
| **Voûtes étanches** : jours des combles bouchés, exactement trois grands vides clos | un voûtain retiré, ou écarté du mur de 20 cm [M] |
| Un seul morceau, en union au pas de 0,25 mm (1/100) | clef remontée de 1 m |
| Vides clos ≤ 1 mm³ au 1/100 | jours du comble bouchés ; dosseret retiré |
| Coplanaires superposées **visibles** | prototype : le détecteur en trouve une cinquantaine de familles, surtout enfouies [M] |
| Second jeu de valeurs (G § 12) : admis, S à 23,2 m, clef du bas-côté à 11,97 m : 7 cm au-dessus de G (GE-50) | domaine non élargi |
| **Remplage conforme à l'épure** : une grille de rayons par fenêtre ; chaque jour se traverse, chaque membre arrête le rayon, jusqu'au bord de la baie | œil bouché ; rayon d'arc sans sa demi-section ; second ordre absent d'un côté |
| **Petits œils entiers** : tous les sommets sur un cercle, tangent au plus au jour de la grande lancette et pas plus petit que ses cordes ne l'exigent ; aucun dans la pierre du premier ordre | ancien rayon, `L/8 − 0,08` ; cordes ignorées ; œil réduit d'un cinquième ; un sommet déplacé de 3 cm |
| Meneaux de 0,16 m au moins, nombre de jours, jours de 0,50 m au moins : balayage au pas de 4 mm | second ordre de 0,12 m ; seuil à 0,20 m |
| Remplages et vitrages pris de 2 cm au moins dans la pierre, aucun sommet hors du mur ; verre d'un bord à l'autre ; barres contre le verre, du bon côté, 0,80 m au plus, une à la naissance | prise de 1 cm ; barre courte, trop espacée, décollée ou du mauvais côté |
| **Aucun bois en l'air** : de proche en proche, chaque pièce atteint un mur, toit et voûtes exclus ; ses contacts vont d'un tiers extrême à l'autre | sablières 5 cm au-dessus de l'arase ; poteaux arrêtés sous la panne et sous leurs contre-fiches |
| Bois sous les toits, hors des voûtes, hors des jours ; dans un mur, pas plus loin que son scellement | chevrons 0,40 m dans le toit ; entrait du bas-côté 0,50 m plus bas ; scellement de 0,40 m ; panne dans l'axe du jour de la façade |
| Entraits à 0,10 m au moins des voûtains et des clefs, contre la géométrie | entrait du bas-côté 0,50 m plus bas |
| Nombre des faux entraits, des sablières et des fermes ; pas des chevrons | seuil de 12 m déplacé |
| Niveaux : ceux du script de G, à 0,01 m, relevés **sur le maillage** | `brisure` fixée dans le terminal |
| Refus du § 4 : un jeu de réglages par motif, et son voisin admis | condition retirée |
| Tirage : 200 jeux ; maillage clos ou refus motivé, jamais une exception | refus de triforium retiré : H = 17,5 m échoue [M] |
| Octets des formes et fichiers existants, avant et après | un épsilon ajouté au mur roman |
| Module : 36 et 5 ; page : 60 ms à l'inactivité, message de refus lisible | compte laissé à 35 |

Au lot 1 : pièces closes, un seul morceau, vides clos, coplanaires visibles, second jeu, baies libres, niveaux, refus, tirage, octets. Au lot 3 : les lignes de voûte. Les autres attendent la page.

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

### Résultats du lot 2 [M]

| Contrôle | Défaut | Nef élancée |
|---|---|---|
| Triangles ; pièces | 29 984 ; 486 | 30 544 ; 486 |
| Morceaux ; vides clos, union au pas de 0,25 mm au 1/100 | 1 ; aucun | 1 ; aucun |
| Vides autour d'un support de chaque sorte, pas de 0,1 mm au 1/100, 3 travées | aucun de plus de 1 mm³ | aucun de plus de 1 mm³ |
| Coplanaires superposées visibles ; enfouies | 0 ; 71,5 m² | 0 ; 72,2 m² |
| Niveaux de G (8), à 0,01 m, plus les dessus des chapiteaux à S et `chap H` | tous | tous |
| Encombrement au 1/100 | 545 × 300 × 372 mm | 614 × 320 × 438 mm |

- Répartition aux défauts : piles 10 304, faisceaux 8 792, dalles 7 748 (arcature, bandeaux et larmiers compris), le reste 3 140.
- Tirage de 1 500 jeux, à 16, 23 et 32 segments, 3 et 4 travées : 1 161 construits, 339 refusés par une contrainte, aucune autre exception ; un seul morceau, aucun enroulement négatif, aucun vide au pas de 0,5 mm au 1/100, aucune coplanaire visible.
- Piles, faisceaux, arcatures et bandeaux restent dans la façade, le mur est, les murs latéraux et les pans : marge de 2 cm au moins sur trois jeux, 5 mm au moins sur ceux du tirage de la suite.
- Le premier tirage, 54 jeux fautifs, a fait corriger trois défauts que les réglages par défaut cachaient : noyau et tailloir coupés dans le même plan (dès W ≈ 13 m), bague de l'appui dans le chapiteau, larmier de l'abside entré dans la dernière grande arcade.
- Cas négatifs vus, dans la grammaire ou le code : panneau d'arcature au nu du mur ; demi-piles non coupées, à l'ouest et à l'est ; dosseret de l'abside à 3 cm devant l'arête (fente close) ;
  tailloir de faisceau élargi de 0,30 m (baie masquée) ; chapiteau 5 cm sous S ; renfoncement de 0,40 m ; larmier non arrêté ; coupe commune au noyau et au tailloir (0,029 m² visible) ;
  bague gardée dans le chapiteau (0,83 m²) ; un fond de pièce retourné ; pile en moellon ; refus de la corbeille retiré.
- Formes existantes : 90 fichiers, identiques à l'octet avant et après ; un débord de toit de la basilique changé de 0,1 mm en fait différer 12.
- Pas refait : l'union par un second programme.

### Résultats du lot 3 [M]

| Contrôle | Défaut | Nef élancée |
|---|---|---|
| Triangles ; pièces | 86 224 ; 847 | 86 784 ; 847 |
| Pièces closes, orientées, de volume positif ; repli d'une pièce de voûte, colonnes au pas de 2 cm | toutes ; aucun | toutes ; aucun |
| Dos des nervures à découvert vers le vaisseau, points au pas de 5 cm | 0 sur 614 748 | 0 sur 642 116 |
| Rives des voûtains hors du mur | 0 sur 82 247 | 0 sur 112 305 |
| Union entière au pas de 2,5 cm, 0,25 mm au 1/100 : morceaux ; vides clos | 1 ; aucun | 1 ; aucun |
| Même union, jours des combles bouchés | 3 vides : 4 531, 739 et 736 m³ | 3 vides : 5 543, 1 520 et 1 511 m³ |
| Coplanaires superposées visibles ; enfouies | 0 ; 74,5 m² | 0 ; 74,8 m² |
| Dessus des voûtains : nef ; abside ; bas-côté | 25,010 ; 25,002 ; 11,195 | 31,016 ; 31,002 ; 12,407 |

- **Niveaux** relevés sur le maillage, à 0,01 m : H, S, formeret, ogive, clef du bas-côté, aux défauts, sur la nef élancée et avec `brisure=0.71`, la valeur du second jeu de G. S = 23,2 m demande cette brisure ; à 0,667, S = 23,5 m. La clef du bas-côté est 7 cm au-dessus de celle de G, par le recul des pieds (GE-50) : 11,97 m au lieu de 11,9.
- **Finesse** : 0 repli, 0 jour, 0 rive dehors, 0 coplanaire visible à 16, 20, 24, 32, 48 et 64 segments. Triangles : 59 128, 66 080, 72 656, 86 224, 113 384 et 137 904.
- **Répartition** aux défauts : voûtes des 21 travées 52 080 (2 480 chacune), abside 4 160, piles 10 304, faisceaux 8 792, dalles 7 748, le reste 3 140.
- **Tirage final** : 900 jeux, 16 à 64 segments, 517 construits, 383 refus de contrainte, aucune autre exception. Aucun fautif pour les dos, rives, replis, morceaux et vides (0,50 mm³ au plus au 1/100) ; trois jeux montrent une coplanaire visible (Dt-332) ; trois grands vides jours bouchés ; union au pas de 5 cm.
  Avant lui, 1 191 autres jeux construits ont fait corriger les coplanaires des tailloirs.
- **Admission** : 4 406 jeux sur 20 000, 22,0 % contre 25,2 % au lot 2. La baisse vient du surhaussement des voûtes de bas-côté (GE-43) et, pour 35 jeux, du recul des pieds (GE-50). Les refus propres aux terminaux de voûte n'ont jamais cédé au tirage. « Rang plus long que le cercle des rangs » est une garde : sur 12 436 travées quelconques, le bombement est toujours refusé avant.
- **Formes existantes** : 90 fichiers et réponses, identiques à l'octet avant et après ; un débord de toit de la basilique changé de 0,1 mm en fait différer 12.
- **Cas négatifs**, une faute à la fois dans le code ou la grammaire :
  voûtain arrêté 3 cm avant le flanc (2 286 points de bout libres ; 1 grand vide au lieu de 3) ; dos des nervures 5 cm sous l'extrados (108 603 points) ; voûtains partant trop bas (replis, vide de 1,6 l) ;
  voûtains de même épaisseur au croisement sur l'ogive (0,62 m² visibles) ; ogives 3 cm trop hautes ; clefs relevées (24 morceaux) ; rive à 2 cm devant le mur (77 185 points) ; pièces retournées ; image en miroir ; bout de voûtain coupé vers le dedans (repli) ; arc de 10¹⁶ m admis ; recul des pieds annulé (arcade masquée) ;
  enduit du côté du comble ; refus de l'épaisseur retiré ; sommier non enfoncé derrière le pied d'ogive (poche de 0,5 l) ; tailloir trop large (baie masquée) ; rives des bas-côtés et de l'abside à 6 cm devant le mur (aucun grand vide clos).
- **Dessus des voûtains de bas-côté** : jamais au-dessus du niveau réservé, sur les 4 388 jeux admis d'un tirage uniforme de 20 000 ; au plus près, 2 mm dessous.
- **Grande arcade vue du bas-côté**, jusqu'à 0,6 m du mur et à 1 m au-dessus du chapiteau : libre aux défauts (marge de 7,6 cm) et sur la nef élancée (2,7 cm). Un bas-côté étroit devant la travée en laisse masquer les bords : 7 cm de chaque côté à `basCote=0.4`, 13 à `basCote=0.37`.
  Sur 4 388 jeux admis d'un tirage uniforme de 20 000 : libre pour plus de la moitié, un sur dix au-delà de 15 cm, 43 au plus (Dt-329). Dans l'épaisseur du mur, l'arcade est toujours libre.
  Décision de l'utilisateur, 2026-12-31 : pieds des ogives reculés de 0,10 m (GE-50). Sans recul : 1,7 et 7,0 cm masqués sur les deux modèles, 50 au plus. Écartés : garder ces débords ; reculer de 0,20 m (voûte 14 cm plus haute, encore 36 cm au plus) ; refuser les bas-côtés étroits.

### Résultats du lot 4 [M]

| Contrôle | Défaut | Nef élancée | `lancettes=2` | `lancettes=4` | `vitrages=oui` |
|---|---|---|---|---|---|
| Triangles ; pièces | 101 164 ; 930 | 101 724 ; 930 | 94 604 ; 890 | 107 092 ; 968 | 107 964 ; 1 339 |
| dont remplages ; vitrages | 14 940 ; 0 | 14 940 ; 0 | 8 380 ; 0 | 20 868 ; 0 | 14 940 ; 6 800 |
| Pièces closes, orientées, de volume positif | toutes | toutes | toutes | toutes | toutes |
| Union entière au pas de 2,5 cm : morceaux ; vides clos | 1 ; aucun | 1 ; aucun | 1 ; aucun | 1 ; aucun | 1 ; aucun |
| Même union, jours des combles bouchés : grands vides, m³ | 3 : 4 531, 739 et 736 | 3 : 5 543, 1 520 et 1 511 | 3 : 4 531, 739 et 736 | 3 : 4 531, 739 et 736 | 3 : 4 531, 739 et 736 |
| Coplanaires superposées visibles ; enfouies, m² | 0 ; 76,1 | 0 ; 76,4 | 0 ; 74,5 | 0 ; 77,6 | 0 ; 76,1 |
| Points de l'épure jugés, au pas de 4 cm : jours ; pleins ; faux | 424 422 ; 189 245 ; 0 | 544 266 ; 219 151 ; 0 | 474 363 ; 152 288 ; 0 | 393 224 ; 210 525 ; 0 | – ; 661 524 ; 0 |

- **Devis**, calculé avant le code : une dalle de V sommets et T trous a `4 V + 4 T − 4` triangles. À 32 segments : 540 pour une fenêtre à quatre lancettes, 180 à deux ; 20 fenêtres hautes et 23 basses, soit 14 940. Mesuré : 14 940. Les voûtes gardent leurs 4 pas par rang.
- **Union avec vitrages** : le verre et les barres, plus minces que le pas, s'y émiettent dans les pans obliques ; l'union les écarte, et le contrôle de prise les juge un à un. À 4 mm, verre et barres compris, autour des fenêtres d'un pan oblique de l'abside, d'une fenêtre haute et d'une basse : un morceau, aucun vide.
- **Jours et meneaux** aux défauts : 1,03 m au moins aux fenêtres de la nef, 0,80 à l'abside, 1,25 aux fenêtres basses ; meneaux de 0,16 et 0,25 m. Avec `lancettes=4`, 0,54 m aux fenêtres de 3 m ; les bouts des bas-côtés, larges de 2,80 m, gardent deux lancettes.
- **Finesse** : épure respectée à 16, 20, 24, 32 et 64 segments, avec `lancettes=4`. Triangles alors : 74 452, 82 388, 88 964, 107 092 et 174 940.
- **Tirage final** : 900 jeux, 16 à 64 segments, `lancettes` 0, 2 et 4, avec et sans vitrages : 531 construits, 369 refus de contrainte, aucune autre exception. Aucun fautif pour les fenêtres (épure, meneaux, prises), les dos, rives, replis, morceaux et vides (0,50 mm³ au plus au 1/100) ; trois grands vides jours bouchés ; union au pas de 5 cm. Quatre jeux montrent une coplanaire visible, sans remplage ni vitrage ; l'outil du lot 3 retrouve les quatre sur l'église sans remplages (Dt-332).
- **Admission** : 4 406 jeux sur 20 000, comme au lot 3 : aucune condition nouvelle ne porte sur les cotes.
- **Formes existantes** : 90 fichiers et réponses, identiques à l'octet avant et après.
- **Durée**, en natif : 0,04 à 0,07 s la dérivation, 0,24 s l'appel de la CLI, écriture du GLB comprise.
- **Cas négatifs**, une faute à la fois dans le code ou la grammaire : œil bouché ; arc sans sa demi-section ; œil trop bas ; second ordre levé de 0,10 m au-dessus de l'appui, posé deux fois du même côté, au nu du premier (coplanaires) ; corde du bord caché trop longue (refus à 16 segments) ; refus du nombre de lancettes, dans le code et dans la grammaire, et du second ordre trop mince, retirés ; barre arrêtée 0,10 m avant le mur, barres à plus de 0,80 m, du mauvais côté, décollées du verre ; barres de verre ; remplage de l'abside en moellon, ou absent ; petit œil à l'ancien rayon, taillé sans tenir compte des cordes, trop petit, ou à un sommet déplacé ; seuil de quatre lancettes doublé ; jour minimal ramené à 0,20 m.

### Résultats du lot 5 [M]

| Contrôle | Défaut | Nef élancée | `largeur=14` | `vitrages=oui` | `charpente=non` |
|---|---|---|---|---|---|
| Triangles ; pièces | 108 832 ; 2 019 | 109 728 ; 2 047 | 110 764 ; 2 132 | 115 632 ; 2 428 | 101 164 ; 930 |
| dont bois : triangles ; pièces | 13 068 ; 1 089 | 13 404 ; 1 117 | 14 424 ; 1 202 | 13 068 ; 1 089 | 0 ; 0 |
| Faux entraits | 2 | 2 | 3 | 2 | – |
| Pièces closes, orientées, de volume positif | toutes | toutes | toutes | toutes | toutes |
| Bois en l'air, en porte-à-faux, au jour, dans une voûte, trop loin dans un mur, dans un jour de façade | 0 | 0 | 0 | 0 | – |
| Plus petit vide d'aplomb sur un voûtain ; sur une clef, m | 0,47 ; 0,54 | 0,34 ; 0,45 | 0,60 ; 0,67 | 0,47 ; 0,54 | – |
| Union entière au pas de 2,5 cm : morceaux ; plus grand vide clos | 1 ; 0,03 l | 1 ; 0,03 l | 1 ; 0,03 l | 1 ; 0,03 l | 1 ; aucun |
| Même union, jours des combles bouchés : grands vides, m³ | 3 : 4 427, 719 et 716 | 3 : 5 434, 1 488 et 1 480 | 3 : 7 070, 1 184 et 1 180 | 3 : 4 427, 719 et 716 | 3 : 4 531, 739 et 736 |
| Coplanaires superposées visibles ; enfouies, m² | 0 ; 76,8 | 0 ; 77,3 | 0 ; 83,5 | 0 ; 76,8 | 0 ; 76,1 |
| Voûtes : dos à découvert, rives hors du mur, replis | 0 ; 0 ; 0 | 0 ; 0 ; 0 | 0 ; 0 ; 0 | 0 ; 0 ; 0 | 0 ; 0 ; 0 |
| Dessus des voûtains : nef ; abside ; bas-côté | 24,964 ; 24,958 ; 11,166 | 30,967 ; 30,958 ; 12,373 | 28,963 ; 28,958 ; 12,952 | 24,964 ; 24,958 ; 11,166 | 25,010 ; 25,002 ; 11,195 |

- **Devis et budget.** G fixe les pièces d'un chevron-ferme, dix, et le pas, 0,62 m. Les seules fermes de la nef font 740 pièces, 8 880 triangles, plus que la marge de 8 836. Retirer les esseliers des chevrons-fermes n'en rend que 1 416, et G les demande. Aucune simplification permise ne suffit : les voûtes passent à trois pas par rang (GE-68).
  Prévu avant le code : 1 091 pièces, 13 092 triangles, 108 856 en tout ; mesuré : 1 089, 13 068 et 108 832.
- **Le budget ne vaut qu'aux défauts** : 114 760 avec `lancettes=4`, 115 632 avec `vitrages=oui`, 110 764 à `largeur=14`, 208 384 à neuf travées et 64 segments.
- **Bois par ouvrage**, aux défauts : fermes et chevrons-fermes 740 pièces, sablières 10, sous-faîte et croix 29, croupe 60, appentis 250.
- **`charpente=non`** : GLB, STL et 3MF identiques à l'octet à ceux du lot 4.
- **Tirage final** : 900 jeux, 16 à 64 segments, `lancettes` et `vitrages` variés : 540 construits, 360 refus de contrainte, aucune autre exception. Aucun fautif pour la charpente, points au pas de 10 cm, ni pour les dos, rives, replis, morceaux, vides (0,63 mm³ au plus au 1/100) et grands vides.
  Neuf jeux fautifs, chacun de la même façon sans charpente : huit coplanaires de 0,006 à 0,073 m² entre un sommier de bas-côté et le mur est (Dt-332), et un jeu où un sommier masque un point du bord d'une fenêtre haute étroite (GE-71) ; l'outil du lot 4 retrouve ce dernier.
- **Admission** : 4 406 jeux sur 20 000, comme au lot 4.
- **Formes existantes** : 90 fichiers et réponses, identiques à l'octet avant et après.
- **Durée**, en natif : 0,09 à 0,14 s la dérivation, 0,05 à 0,07 sans charpente (V1).
- **Corrigé en route** : panne haute de la dernière travée enfoncée dans le mur est au-delà de son scellement, vue à `largeur=9.5 comble=1.19` et non aux défauts.
- **Limite du contrôle de portée** : il voit qu'une pièce est tenue de part et d'autre de son milieu, non que chaque assemblage est à sa place. Un poteau 0,60 m trop court, encore tenu par ses contre-fiches, lui échappe.
- **Cas négatifs**, une faute à la fois dans le code ou la grammaire : ceux du § 8 ; bois en moellon ; image en miroir ; fil nul admis ; une seule sablière ; quatre pas par rang sous la charpente (budget), trois sans elle ; poinçon large comme l'entrait (coplanaires, 0,18 et 0,26 m²).

### Lot 6

[M], outils des lots 1 à 5, grammaire du dépôt. Un modèle par zone de plage nouvelle, réglages écartés des défauts :
A `elancement=1.6 basCote=0.392 brisure=0.669 chapiteau=0.258 murBasCote=1.031` ; B `elancement=2.192 travee=0.504 brisure=0.711 chapiteau=0.243 contrefort=1.432` ;
C `elancement=2.828 triforium=0.55 arase=1.072 rampant=0.529 voutain=0.158` ; D `elancement=2.895 basCote=0.493 arase=1.035 voutain=0.153`.

| Contrôle | Défaut | Élancé | `largeur=14` | Vitré | Sans charpente | A | B | C | D |
|---|---|---|---|---|---|---|---|---|---|
| Triangles | 108 832 | 109 728 | 110 764 | 115 632 | 95 764 | 108 512 | 108 856 | 108 832 | 108 832 |
| Pièces closes ; morceaux | toutes ; 1 | toutes ; 1 | toutes ; 1 | toutes ; 1 | toutes ; 1 | toutes ; 1 | toutes ; 1 | toutes ; 1 | toutes ; 1 |
| Dos, rives, replis, coplanaires visibles, bois en faute, fenêtres fausses | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Plus grand vide clos au 1/100, mm³, pas de 5 cm | 0,5 | 0,4 | 0,1 | 0,5 | – | 0,3 | 0,1 | 0,1 | 0,1 |
| Combles, jours bouchés : trois grands vides, m³ | 4 417, 718 et 713 | 5 433, 1 492 et 1 473 | 7 056, 1 184 et 1 176 | 4 417, 718 et 713 | 4 531, 741 et 735 | 4 188, 472 et 470 | 4 591, 1 148 et 1 145 | 4 547, 1 580 et 1 575 | 3 886, 1 388 et 1 387 |
| Faces visibles devant moins de 0,8 mm : au 1/100 ; au 1/200 | 0,02 % ; 2 % | 0,04 % ; 9 % | 0,02 % ; 2 % | 0,02 % ; 2 % | 0,02 % ; 2 % | 0,02 % ; 2 % | 0,02 % ; 2 % | 0,01 % ; 2 % | 0,02 % ; 6 % |
| Voûtains, plus faible épaisseur visible au 1/200, mm | 0,59 | 0,59 | 0,59 | 0,59 | 0,59 | 0,59 | 0,58 | 0,59 | 0,59 |

- **Au 1/200**, il reste 11 à 13 % du dessous des voûtains, nominaux à 0,8 mm, qui descendent à 0,59 mm là où deux facettes se croisent, et les toits des bas-côtés, à 0,74 mm sur la nef élancée. Avec le toit de la nef tel quel, à 0,66 mm, 14 à 20 % des faces seraient sous le seuil ; sans aucune règle, 23 %. Au 1/100, il ne reste que des arêtes vives.
- **Tirages** : 900 jeux uniformes et centrés, 476 construits ; 600 jeux tirés dans les zones nouvelles, tous construits. Aucune exception. Sept jeux fautifs : cinq chevrons dans le plan d'une joue de culée, corrigés (GE-70), une coplanaire de sommier (Dt-332), un point de fenêtre masqué par un sommier (Dt-341).
  Après correction, 660 jeux, 489 construits : plus aucun chevron ; quatre coplanaires de sommier et deux bords masqués, du même genre qu'aux lots 3 à 5. Aucune faute propre aux zones nouvelles : aucune plage resserrée.
- **Natif et wasm** : STL identiques au bit près sur six modèles ; GLB à 2 µm.
- **Formes existantes** : ancien et nouveau modules, 35 formes et 373 empreintes, exports romans compris, sans différence.
- **Durée** : § 10, V1.
- **Cas négatifs**, vus rouges puis restaurés. Natif : quatre pas par rang sans charpente, chevron sans son retrait, vitrages gardés à l'impression, charpente gardée, voûtains non épaissis, écarts non annoncés, borne d'`appui` décalée, `lancettes` interverties. Page : motif, libellé ou choix retiré, valeur du modèle élancé changée. Exports du module : écarts perdus, STL amputé d'un triangle, matière étrangère au 3MF, refus sans cause.
- **Contrôles ajoutés à la revue** : sections, niveaux des faux entraits et pied d'esselier des fermes (GE-60, 62, 63) ; place du poteau des appentis (GE-66) ; remplages de part et d'autre des largeurs 3,50, 2,82 et 1,50 m (GE-54) ; jour des fenêtres hautes caché par les sommiers (GE-71). Chacun vu rouge.
- **Sommiers rognés** (GE-71), à 5 cm devant le nu intérieur et dans le tableau : débord nul sur 300 jeux admis. Avant : tous touchés, jusqu'à 2,9 m² par fenêtre et 0,92 dans le tableau ; aux défauts 0,21 m² par fenêtre d'abside. Sur les mêmes jeux : pièces closes, un morceau, aucun vide clos, aucune coplanaire visible, aucun repli.
  Contact, à tous les lits : chaque nervure du coin a son dos dans le sommier, et le bord du flanc est dans le mur, sauf dans l'ouverture d'une grande arcade, comme avant, à 5 jeux. Triangles inchangés ; dans le GLB ordinaire, seuls 62 sommiers sur 90 diffèrent, 908 triangles.
- **Impression** : un morceau, aucun vide clos et aucune coplanaire visible au 1/50, 1/100, 1/200 et 1/250, `comble` à ses deux bornes compris.
- **Page** : ouverte dans Chrome 159 ; rendu, deux modèles, refus, six exports téléchargés, lien direct, huit autres pages ; console sans autre erreur que l'icône de site absente, commune à toutes les pages.

### Lot R3 [M]

- **Défauts** : même fichier GLB, à l'octet, qu'avant le lot ; 109 332 triangles, 2 051 pièces. Modèles : Soissons 99 148, Longpont 98 140, Braisne 96 000. `facade=pignon` sur d'autres réglages dépasse 110 000 : 115 644 aux défauts, 129 748 au pire trouvé sans vitrage (14,7 m de large, quatre lancettes, deux arcs-boutants), 137 148 vitré.
- **Huit édifices à trois travées**, dont la façade à pignon sur une nef de 8,4 et de 14,7 m, et sur les modèles de Soissons et de Longpont : pièces fermées, un seul morceau, aucune coplanaire visible, charpente saine.
- **Tirage** : 300 jeux des réglages neufs et des proportions ; chacun est un édifice sain ou un refus motivé.
- **Façade de Braisne contre G § 13.5** : diamètre hors tout de la rose, saillie du porche, passage et linteau de la porte à 5 cm près ; les autres cotes aux écarts de GE-82, tenus à 5 cm.
- **Fenêtres hautes** : avec le pignon, la première travée est un mur plein aux deux nus, la deuxième voit le dehors ; rayons lancés sur les défauts, Braisne et Soissons.
- **Rose** : 25 jours sur 1 500 tailles ; les rayons lancés par les jours passent, ceux lancés sur les pierres non.
- **Impression** : STL et 3MF au 1/100 fermés aux défauts et aux trois modèles ; les modèles tiennent aussi au 1/200. Les reliefs restent refusés avec leur motif.
- **Chaque essai neuf vu rouge** sur une grammaire ou un remplage faussés.

### Lot G0 [M]

| Contrôle | Défaut | Élancé | Soissons | Longpont | `largeur=14` | Vitré | Sans charpente |
|---|---|---|---|---|---|---|---|
| Triangles ; pièces | 109 332 ; 2 051 | 110 228 ; 2 079 | 109 356 ; 2 053 | 109 884 ; 2 125 | 111 264 ; 2 164 | 115 904 ; 2 441 | 96 264 ; 962 |
| Vitrage des fenêtres hautes ÷ entre-deux des piles | 1,50 | – | 2,05 | 1,77 | – | 1,50 | 1,50 |

- **Autres budgets** : `lancettes=4` 115 260 ; neuf travées à 64 segments 208 948 ; pire cas trouvé 245 164.
- **Ce que chaque point coûte** : 32 pièces de plus, trois tablettes, dix dalles de corniche, dix-neuf appuis ; une barlotière de moins par fenêtre haute.
- **Tirages**, refaits après la revue : 1 080 jeux, trois graines, domaine élargi, 615 construits : pièces closes, rien hors des murs, aucune coplanaire visible ; sur une partie d'entre eux, fenêtres, dos, rives, bouts, replis et charpente sans défaut. Union de 22 jeux en plusieurs morceaux au pas de 8 cm ; les mêmes, pierres seules, au pas de 3 cm : un morceau, vide de 0,3 l au plus. Le pas était plus grossier que les croix de 9 cm.
- **Formes existantes** : ancien et nouveau modules, 36 formes et 180 empreintes, exports d'impression compris, sans différence.
- **Page** : ouverte dans Edge sans tête, modèles courant, Soissons et Longpont ; console sans autre erreur que l'icône de site absente.
- **Cas négatifs**, vus rouges puis restaurés : glacis ignoré ; larmier au nu ; appui sans prise ; brisure des arcades liée à celle des voûtes ; bombement nul refusé, ou rendu courbe ; bombement négatif admis ; chapiteau à 1,3 ; tailloir à 0,35 ; frise trop saillante, ou de hauteur fixe ; condition de la corniche retirée ; tablette sous le toit ; chacune des deux pierres d'arrêt réduite à 2 cm ; anciennes bornes de `teteArc`, `teteRampant` et `contrefort` ; à la revue : prises longues ou nulles des assises, vide entre elles, première assise descendue, tête de pile fixe, glacis trop bas, trop haut ou trop doux, bombement infime non traité.

## 9. Lots

Chaque lot laisse un édifice entier, clos, dérivable par la CLI. La forme entre au catalogue au lot 6. Triangles : ordre de grandeur aux défauts.

| Lot | Contenu | Accepté si | Triangles | Risque |
|---|---|---|---|---|
| **1. Gros œuvre** (livré) | `gothic_arc`, `gothic_plate`, bibliothèque, matière `ardoise`, grammaire : murs, arcades à rouleaux, baies sans remplage, abside, façade, contreforts, culées, arcs-boutants, toits, sol ; tous les refus | un morceau ; niveaux ; refus ; vides ≤ 1 mm³ ; octets romans inchangés | 7 580 (15 000 prévus) | Église sans voûte : combles ouverts sur la nef |
| **2. Supports et triforium** (livré) | piles, demi-piles, faisceaux sur dosseret, responds, arcature, corniches, filets | rien ne ressort de la façade ; fente close des faisceaux absente | 29 984 (27 000 prévus) | Coplanaires aux chapiteaux |
| **3. Voûtes** (livré) | `gothic_vault` : nef, bas-côtés aux pieds d'ogive reculés (GE-50), abside ; jours des combles, déjà ouverts au lot 1 | § 8, lignes 2 à 6 ; tirage de 200 | 86 224 (95 000 prévus) | Pied d'ogive de bas-côté pris dans le mur ; voûtains de mur presque parallèles à l'ogive |
| **4. Remplages** (livré) | `gothic_tracery` : 2 et 4 lancettes, œils ; vitrages et barlotières en option, absents par défaut | chaque jour traversé, chaque membre plein ; meneaux ≥ 0,16 m | 101 164 (101 224 prévus) | Budget tenu sans toucher aux voûtes |
| **5. Charpentes** (livré) | terminal `bois` ; chevrons-fermes, fermes maîtresses, sous-faîte et croix, croupe, demi-fermes ; réglage `charpente` ; pas de faîtières (GE-64) | chaque bois porté, sous les toits, hors des voûtes et des jours ; entrait au-dessus du voûtain ; mêmes pierres, au bit près, avec et sans charpente (GE-68) | 108 832 (108 164 prévus) ; bois 13 068 et 1 089 pièces (7 000 et 500 prévus) | Budget tenu en ôtant un pas par rang aux voûtes : marge de 1 168 |
| **6. Exposition** (livré) | catalogue, CLI, wasm, page, CI, STL, GLB, 3MF, pièce imprimée selon l'échelle ; plages élargies ; trois pas par rang partout | 36 / 5 ; les trois fichiers relus ; durée ≤ 0,3 s dans la page | 108 832 ; 95 764 sans charpente | Voûtains à 0,59 mm par endroits au 1/200 |
| **G0. Corrections d'après G enrichi** (livré) | appui en pente, `brisureArcades`, `bombement`, chapiteau proportionné, corniche à deux assises, pignon et tablettes, domaines ; modèles Soissons et Longpont | § 8, lot G0 ; autres formes inchangées ; budget tenu | 109 332 (109 300 prévus) ; 96 264 sans charpente | Marge de budget réduite à 668 |
| **R3. Soissonnais et Braisne** (livré ; `regional_churches_plan.md`) | `batteries`, `piles`, `facade=pignon` ; `lancettes=1` ; terminaux `gothique.rose` et `gothique.disque` ; modèles Soissons et Longpont à deux arcs, modèle Braisne | § 8, lot R3 ; défauts identiques à l'octet ; budget tenu | 109 332 aux défauts ; 99 148, 98 140 et 96 000 aux modèles | `facade=pignon` hors des modèles dépasse 110 000 |

Une revue après les lots 1, 3 et 6. Pas de lot de tuiles plates : la couverture est d'ardoise lisse (U1).

## 10. Réserves et journal

| Réserve | Levée par | Sens du biais |
|---|---|---|
| V1. **Levée au lot 6** (i5-13450HX, 17 Go ; 15 essais, médiane ; dérivation, sommets dédoublés et envoi au viewer, dessin GPU non compris). Chrome 159, textures : défauts 0,24 s, `vitrages=oui` 0,25, `lancettes=4` 0,25, `largeur=14` 0,25, neuf travées à 64 segments 0,42, pire cas trouvé, 244 576 triangles, 0,53 ; en couleurs : 0,15 à 0,17, 0,27 et 0,33. Node, textures : 0,21 à 0,25, et 0,46 au pire | – | – |
| V2. **Levée au lot 5** : 108 832 triangles aux défauts [M], marge de 1 168, le recours employé : trois pas par rang (GE-68). Au lot G0 : 109 332, marge de 668. Tout détail de plus aux défauts demande une décision : option absente par défaut, ou budget relevé. Dépassé hors des défauts, où le budget ne vaut pas (U7) | – | – |
| V3. **Levée au lot 3** : union de l'église entière au pas de 2,5 cm, un morceau, aucun vide clos, sur les deux modèles ; naissances au pas de 2 cm, aucune poche de plus de 0,2 l | – | – |
| V4. Relief des tuiles et des pierres jamais lancé sur ces formes | étape 4 | inconnu |
| V5. **Levée au lot 2** : le contrôle échantillonne chaque recouvrement et sépare le visible de l'enfoui ; repris sur les voûtes au lot 3 | – | – |
| V6. **Levée au lot 5** : 1 089 pièces, deux fois la prévision ; un morceau, chaque pièce portée jusqu'à un mur | – | – |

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
| Lot 2 | 30 000 triangles, dont 12 000 pour les piles, 8 600 pour les faisceaux, 2 600 pour l'arcature | CLI | 29 984 ; piles 10 304, faisceaux 8 792 ; arcature non comptée à part | total juste ; piles − 14 % : les colonnes coupées et les socles comptent moins que prévu | 6 |
| Lot 2 | un morceau | union au pas de 0,25 mm au 1/100 | 1 morceau, deux jeux ; 1 sur 1 161 tirages | aucun | |
| Lot 2 | aucun vide clos, fentes des faisceaux comprises | union, puis pas fin autour d'un faisceau | aucun | aucun | |
| Lot 2 | aucune coplanaire visible du premier coup, chapiteaux compris | contrôle étendu | une aux défauts (larmiers), 54 jeux fautifs au premier tirage | faux ; coupes et niveaux égaux par construction, vus à certains réglages seulement | 1 |
| Lot 2 | les faisceaux laissent 6 cm au moins aux fenêtres hautes : aucun refus nouveau, taux d'admission inchangé (25 %) | rayons au bord des baies, tirage | 6,0 cm dans la nef ; 5 039 admis sur 20 000 | juste dans la nef ; 1 cm au bord de l'abside, non prévu | 1 |
| Lot 3 | 81 000 triangles en tout, dont 51 000 pour les voûtes : 2 270 par travée, 3 600 à l'abside | CLI | 86 224 ; voûtes 56 240 : 2 480 par travée, 4 160 à l'abside | + 6 % : deux colonnes de plus aux voûtains de mur | 1 |
| Lot 3 | aucun point du dos des nervures à découvert aux défauts, dès le premier essai ; quelques jeux fautifs au tirage | faces du dos échantillonnées | premier essai propre aux défauts, mauvais au tirage : ogives d'abside en ailettes, morceaux isolés | faux au tirage ; construction refaite, voûtains portés par les flancs | 1 |
| Lot 3 | aucun repli aux défauts ; quelques-uns au tirage | enroulement pièce par pièce | aucun aux défauts ; 9 jeux sur 110, puis aucun sur 510 | juste ; levé par le départ dégagé, l'écart à la ligne de clef et la borne du pli | |
| Lot 3, revue | aucun repli : 0 jeu sur 510 au tirage, colonnes au pas de 3 cm | la suite, après un autre changement | un repli de 2,4 mm de haut et 1,7 cm² au bas d'un voûtain de 0,20 m, à 16 segments ; il existait avant ce changement | faux : la grille le manquait. Coupe du bout corrigée , et contrôle aux hauteurs exactes : 0 repli de plus de 0,1 mm sur 173 jeux, au pas de 1 cm | 2 |
| Lot 3 | des poches de plus de 1 mm³ aux naissances des bas-côtés au premier essai | union au pas fin, par fenêtres | poche de 0,9 l quand le pied d'ogive est pris dans le mur, à un jeu sur 103 ; aucune aux défauts | plus rare et plus petit que prévu ; fermé par le sommier enfoncé | 6 |
| Lot 3 | trois grands vides clos jours bouchés, aucun avec les jours | union | 3 et 0 aux défauts ; 18 jeux sur 110 fuyaient avant correction, 0 sur 510 à la fin | faux au premier tirage : voûtain et doubleau de deux travées ne partaient pas des mêmes points | 1 |
| Lot 3 | dessus des voûtains égal à la formule de la grammaire, à 5 mm près | sommets du maillage | nef : 25,010 pour 25,034 ; bas-côté : 11,136 pour 11,126 | faux : la nef 2,4 cm trop bas, le bas-côté 1 cm trop haut, et jusqu'à 4,8 cm à d'autres réglages. L'arrondi à 11,13 avait caché le second ; le bombement est compté depuis sur la ligne construite (GE-45) : 11,124 | 2 |
| Lot 3, revue | le sommier masque l'arcade de 6 cm au plus | rayons, sur les deux modèles seulement | 7,0 cm sur la nef élancée, 50 au tirage | faux : une borne tirée de deux jeux ne vaut pas pour le domaine ; le contrôle de baie s'arrêtait à l'épaisseur du mur | 2 |
| Lot 3 | les arcades aiguës traversent la voûte du bas-côté dès k ≈ 0,74 aux défauts ; un surhaussement la relève, et le taux d'admission descend de 25 à 22 % | tirage de 20 000 | 4 441 admis, 22,2 % ; aux défauts, `brisure` admise jusqu'à 0,850 | aucun | |
| Lot 3, recul | arcade libre sur les deux modèles, 13 cm à `basCote=0.37`, voûte 7 cm plus haute, 4 388 admis, triangles inchangés | mêmes contrôles, grammaire du dépôt | les cinq valeurs retrouvées ; aucun repli sur 167 jeux, au pas de 1 cm | aucun sur les cotes ; mais deux cas négatifs (repli du bout, poche du sommier) ne rougissaient plus, leur jeu de réglages dépendant de l'ancienne géométrie : refaits | 2 |
| Lot 3 | dérivation native de moins de 0,3 s | chronomètre, CLI | 0,03 à 0,04 s la dérivation, 0,12 à 0,16 s l'appel de la CLI | aucun | |
| Lot 4 | 14 940 triangles de remplages, compte fait sur les sommets | CLI | 14 940 | aucun | |
| Lot 4 | aucun jeu perdu à l'admission | tirage de 20 000 | 4 406, comme avant | aucun | |
| Lot 4 | les mêmes segments conviennent au bord caché du second ordre et au jour qui le porte | terminal, à 16 segments | refusé, « baie hors du mur » : la corde passait dans l'œil | faux ; le bord caché a sa propre flèche, 2,5 cm au plus | 1 |
| Lot 4 | un rayon qui ne croise aucune face est libre | grille de rayons, à 16 segments | 63 faux jours au bord d'une fenêtre de la nef | faux : un rayon entier dans le mur ne croise rien ; son bout est jugé aussi | 2 |
| Lot 4 | l'union au pas de 5 cm vaut pour les vitrages | union | 651 morceaux avec le verre, 1 sans | faux : des barres de 2 cm, obliques, sont plus minces que le pas | 2 |
| Lot 4 | 4,5 cm de moins au rayon des petits œils suffisent | sommets de l'œil contre les cordes du premier ordre | encore mordu : 1 cm aux défauts, 7 cm à 16 segments | faux : le jour est un polygone ; le rayon s'y ajuste | 1 |
| Lot 5 | 7 000 triangles, 500 pièces | CLI | 13 068 ; 1 089 | faux d'un facteur 2 : la prévision n'avait pas de détail par pièce ; les fermes de la nef seules en font 740 | 1 |
| Lot 5 | devis détaillé, avant le code : 1 091 pièces, 13 092 triangles | CLI | 1 089 ; 13 068 | aucun, à deux chevrons près | |
| Lot 5 | le bois ne touche aucun mur au-delà de son scellement | points au pas de 10 cm, plusieurs jeux | panne haute trop loin dans le mur est à `largeur=9.5 comble=1.19` | faux ; juste aux défauts | 1 |
| Lot 5 | un pas de 30 cm suffit au contrôle de portée | tirage | 54 jeux fautifs, tous faux ; 0 au pas de 10 cm | faux : un contact de 5 cm passe entre les points | 2 |
| Lot 5 | trois pas par rang ne changent rien aux contrôles des voûtes | la suite | dos, bouts, rives et replis sans défaut ; dessus des voûtains 9 cm sous le niveau réservé au lieu de 6 | faux pour ce niveau : un nombre impair de pas n'a pas de point au milieu du rang | 1 |
| Lot 5 | aucun jeu perdu à l'admission | tirage de 20 000 | 4 406, comme avant | aucun | |
| Lot 6 | ≤ 0,3 s aux défauts | page, Chrome sans tête, 15 essais, médiane | 0,24 s avec textures, 0,15 en couleurs | aucun | |
| Lot 6 | sans charpente, 95 764 triangles à trois pas par rang | CLI | 95 764 | aucun | |
| Lot 6 | les plages élargies ne montrent aucune géométrie fausse | tirage dans les zones | aucune faute propre aux zones ; des chevrons dans le plan d'une culée, possibles aussi dans les anciennes plages et manqués par le tirage du lot 5 | faux pour les chevrons : une bande de 1 cm de travée | 1 |
| Lot 6 | un voûtain de 0,16 m fait 0,8 mm partout au 1/200 | épaisseur de l'union sous les faces visibles | 0,65 mm au plus mince | faux : l'épaisseur vaut aux sommets, pas entre deux facettes coupées autrement | 1 |
| Après le lot 6 | les voûtains descendent à 0,65 mm au 1/200, au plus mince | croisement exact des faces, puis sonde à 160 points par côté | 0,59 mm aux défauts ; 0,50 à 16 segments | faux : quatre points par face manquaient le croisement | 1 |
| Après le lot 6 | l'épaisseur la plus faible se lit sur toutes les faces du dessous | même croisement, sans et avec les faces cachées | 0,30 mm dans les sommiers et les nervures, où la matière est doublée | faux : seule la part visible et non doublée compte | 1 |
| Après le lot 6 | le toit épaissi par-dessous ne touche ni voûte, ni façade | sommets des voûtes, coplanaires, union, pentes 1,19 à 2,15 | aucun contact, un morceau | aucun | |
| Lot G0 | 500 triangles de plus, soit 109 300 | CLI | 109 332 | aucun | |
| Lot G0 | la voûte empêche Longpont, le bombement nul l'admet | CLI | admis, mais la corniche neuve, haute de 0,66 m, coupait les fenêtres de 0,19 m sans refus | faux : aucun refus ne portait sur le sommet des fenêtres ; frise réductible et condition ajoutées (GE-76) | 1 |
| Lot G0 | changer la grammaire suffit à changer la CLI et les tests | numéro de ligne d'un refus | exécutables non refaits : MSBuild, sous le dossier temporaire, ne voit pas la bibliothèque neuve | faux ; exécutable supprimé avant chaque compilation, essais antérieurs refaits | 3 |
| Lot G0, revue | la corniche réduite laisse les fenêtres libres | rayons sous la clef, à 1, 5, 9 et 11,5 cm du nu | un coin de pierre de 0,1 m dans les fenêtres de Longpont | faux : le refus jugeait la corniche au nu du mur, non le dos en pente de sa première assise ; visible sur la première image, et manqué | 2 |
| Lot G0, revue | les bornes élargies ne protégeaient aucune géométrie | tête de l'arc-boutant contre pile haute | l'arc la dépasse de 0,26 m au plus | faux pour `teteRampant` (GE-26, GE-78) | 1 |
| Lot G0 | deux conditions restent hors d'atteinte du domaine | tirage uniforme | elles cèdent | faux depuis l'élargissement ; leurs essais ne demandent plus une grammaire retouchée | 1 |

**Charge.** Opération la plus fréquente : la régénération à chaque réglage. Le coût suit le nombre de triangles, dominé par `(4 (travees × 3) + 6) × 2 × rangs × pas`.
Rien n'est quadratique dans la voûte. La triangulation d'une dalle l'est en nombre de sommets : couper les murs par travée si un contour dépasse 500 sommets.

## 11. Prototype

Les cotes et les mesures [M] des voûtes viennent d'un prototype numérique hors du dépôt : une église entière de 809 pièces, ses travées isolées, et un tirage de 67 jeux de réglages.
Il ne sert pas de référence ; chaque lot refait ses mesures sur la grammaire. Ses piles des lignes 0 et 7 perçaient la façade et le mur est : GE-11.

## 12. Contradictions relevées dans G

1. **Brisure du doubleau** : 0,667 au § 0.3 et dans le script ; le § 3 recommande pour T0 l'équilatéral, et son code l'emploie. Retenu : 0,667, réglable jusqu'à 1.
2. **Travée** : t/W = 0,50 (§ 0.3), 0,577 dans le « choix proposé pour T0 » du § 3, qui mène aussi à H/W ≈ 3,1. Retenu : 0,50.
3. **Lancettes** : 2 au § 0.3 ; le § 4.4 en demande 4 dès 3,5 m, et le § 4 limite le vide entre meneaux à 1,30 m. La baie par défaut fait 4,9 m. Retenu : 4, par la règle. La règle générale de G, `2^round(log2(largeur / 1,1))`, met 4 dès 3,11 m ; retenu : 3,5 m, la cote du § 4.4.
4. **Œil** : rayon 0,25 L au § 0.3 ; 0,324 L (surhaussement 0,20 L) au § 4.4. Retenu : 0,25, sans les lobes que le § 4.4 demande (GE-17).
5. **Appentis** : 23 à 46° admis au § 0.4 ; le § 8.2 demande d'ajuster hors de 40 à 55°. Le défaut, 34°, sort de la seconde plage. Retenu : § 0.4.
6. **Appui des fenêtres hautes** = haut de l'appentis, exactement : ni tuile, ni filet, ni glacis n'y tiennent (GE-2).
7. **Bombement** : 0,50 m aux l. 143 et 571, « plus de bombement domical » à la l. 3292 ; retenu : réglable, 0,50 par défaut (GE-74). Il est oublié par les tests du script : la voûte monte à 25,03 m et non 24,52, celle du bas-côté à 11,13 et non 10,86. Les défauts passent encore.
8. **Comble** : 58° au § 0.3, 60° au § 8. **Chevrons** : 0,62 et 3,1 m ne divisent pas la travée de 6 m ; le § 8 dit lui-même 0,60 et 3,0.
9. **Chéneau** au § 0.3, mais « sans rigole » sur l'arc-boutant : l'eau n'a pas de chemin. Chéneau laissé à l'étape 4.
10. **Naissance S** : 0,73 H au § 0.3, 0,75 au § 4. Elle est calculée, donc sans effet.
11. **Culée** : 2,3 m en valeur fixe ; le même script la refuse dès W > 12,8 m. À lire comme 0,49 L.

## 13. Décisions de l'utilisateur

- **U1. Couverture : ardoise lisse**, le défaut de G § 0.5. Écartée : la tuile plate à crochet, variante de Champagne et de Bourgogne, avec un relief neuf à l'export.
- **U2. Triforium : arcature plaquée**, sans passage. Écartée : la galerie creuse de 0,9 m, qui ajoute un vide étroit à purger et change le mur haut.
- **U3. Proportions : H/W = 2,0 par défaut** (T0-a) ; la nef type de VLD I, H/W = 2,5 et W = 12 m, offerte comme second modèle. Les deux passent tous les refus [M].
- **U4. Charpente** : trois faux entraits au lieu de deux quand le vide entre les murs dépasse 12 m ; deux sablières parallèles sous les fermes (GE-60, GE-61).
- **U5. Plages** : élargies au lot 6 à l'union des plages de G § 0.3 et des anciennes (§ 4) ; les combinaisons impossibles sont refusées avec leur motif.
- **U6. Finesse des voûtes** : trois pas par rang partout (GE-68).
- **U7. Budget** : 110 000 triangles aux défauts seulement ; ailleurs, la durée dans la page fait foi.
- **U8. Impression** : vitrages, barlotières et charpente retirés de la pièce imprimée à toute échelle, gardés dans le GLB ordinaire ; toit de la nef épaissi sous 0,8 mm ; épaisseur réelle la plus faible des voûtains annoncée (GE-69).
- **U9. Sommiers** : rognés au droit du formeret, pour laisser libres les fenêtres hautes (GE-71).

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
11. **Fenêtre haute, l. 3517** : préciser que « deux fois l'entre-deux des piles » se compte sans l'appui, que VLD range avec le filet des combles ; sinon la règle contredit les glacis de 1,2 à 1,7 m (l. 3627, 3705) et les défauts du § 0.3.
12. **Bombement, l. 143, 571 et 3292** : dire laquelle des deux mesures est visée, flèche des rangs ou surélévation de la clef.
13. **Préréglages, l. 3838-3854** : ajouter la brisure des grandes arcades (0,78 et 0,93, déduits de l'écart des sommets [D]), sans laquelle leur sommet sort trop bas ; à 0,93, la voûte du bas-côté de Longpont ne tient sous le triforium qu'avec un bombement presque nul.
