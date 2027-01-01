# Petite église romane : contrat, conventions, contrôles

Grammaire `romanesque-church/v2` (`data/grammar_romanesque_church.grammar`), bibliothèque `roman`
(`shape_grammar_roman.h`), murs percés (`romanesque_wall.h`), matières (`romanesque_materials.h`), coordonnées de texture (`romanesque_uv.h`), forme « Romanesque Church » du catalogue
(`parameterized_romanesque_church.h`, `shape.romanesque.church`), page `maker/web/church.html`.

Source : `C:\home\doc\papers\Architecture\Roman\README.md`, noté **R** ; statuts de R : [T] dit par le texte, [F] lu sur
une gravure (± 5 à 10 %), [D] déduit. Charpente : `C:\home\doc\papers\Architecture\General`, Viollet-le-Duc,
*Dictionnaire*, III, CHARPENTE, noté **VLD III**, et Choisy, *Histoire de l'architecture*, II, noté **Choisy II**, avec les
mêmes statuts [T] et [F] ; décor : même *Dictionnaire*, tome et article nommés. Pages : toujours les pages imprimées, sauf mention « du PDF » ; pour Choisy II, page du PDF = page imprimée + 18. Statuts des résultats de ce document : [M] mesuré, [H] hypothèse.

## 1. Contrat

Une église rurale à nef unique du Beauvaisis, sous toit à deux versants, dans l'esprit des XIe-XIIe s. ;
elle ne reproduit aucun édifice. Son sanctuaire est une salle carrée voûtée en berceau, ou, au choix, une abside semi-circulaire. Elle comprend une dalle de sol, quatre murs de nef creux percés de fenêtres
ébrasées, un portail ouest à ressauts, orné de colonnettes, d'archivoltes et d'un tympan sur linteau, un arc triomphal, une abside voûtée en cul-de-four sous un demi-cône de toit,
une charpente apparente, des contreforts plats, un décor extérieur de pierre (corniches à modillons, bandeaux, chaperon, encadrements des baies, chaînes d'angle), deux vantaux de bois au portail, des vitrages, et un clocher au choix : clocher-mur (défaut), tour carrée à l'ouest, ou aucun, avec ses cloches.

- Chaque pièce est un volume fermé, à normales sortantes. Les pièces se touchent par des faces opposées ou se
  pénètrent franchement ; elles ne sont pas fusionnées.
- Aucune paire de pièces ne montre deux faces coplanaires superposées tournées du même côté.
- Une combinaison impossible est refusée par une contrainte (`require`) qui nomme le paramètre et le motif. Dans tout
  le domaine des réglages, le résultat est un maillage fermé ou un tel refus.
- Chaque face porte une matière, une couleur unie (§ 5) ; `materiaux = textures` y ajoute coordonnées de texture et images
  (§ 5.3) ; `materiaux = non` rend le modèle uni.
- Hors du lot : bas-côtés, transept, voûte de nef, coupole, tour de croisée, sculpture, charpente de l'abside et des clochers, cartes de relief.

## 2. Repère, pièces

**Deux formes.** Les défauts donnent l'église du Beauvaisis : sanctuaire carré, sol relevé de deux marches, corniche à petite arcature, contreforts de façade en
équerre, corbeaux sous le linteau, flèche de pierre sur une tour. La **forme ronde** est celle de `chevet=rond fleche=pavillon contrefortsAngle=non marches=0 tympan=nu corniche=modillons`.
Les comptes, la coupe et le plan détaillés aux § 2 et 3 sont ceux de la forme ronde, sauf mention ; avec `corniche = non`, son modèle est à l'octet près celui d'avant
les détails du Beauvaisis.

| Défauts du Beauvaisis, clocher | Pièces | Faces | Sommets | Encombrement x × y × z (m) |
|---|---|---|---|---|
| `mur` | 738 | 26 168 | 14 532 | −8,40..13,80 × ±4,40 × −0,20..11,37 |
| `tour`, flèche de pierre | 887 | 29 374 | 16 421 | −12,65..13,80 × ±4,40 × −0,20..14,35 |
| `aucun` | 606 | 21 594 | 11 985 | −8,40..13,80 × ±4,40 × −0,20..7,84 |

[M] Un détail changé seul, clocher-mur : `chevet = rond`, 696 et 29 074 ; `corniche = modillons`, 712 et 22 200 ; `marches = 0`, `contrefortsAngle = non` ou `tympan = nu`, deux pièces de moins ;
`pignonPortail = oui`, 739 et 26 388. Tour : `fleche = batiere`, 894 et 29 810 ; `pavillon`, 920 et 30 400.
Pièces du sanctuaire carré, à la place du mur de l'abside et du couronnement : flancs sud et nord, mur est, berceau, toit. Après les cloches viennent les contreforts de façade, les corbeaux du linteau,
le pignon du portail, puis les marches, d'ouest en est, et le sol du sanctuaire.

+X à l'est (chevet), +Y au nord, Z vertical, sol à z = 0, origine au centre de la nef dans œuvre, mètres.

Ordre des pièces : sol ; murs sud, nord, ouest, est ; mur de l'abside ; couronnement (cul-de-four et toit) ;
contreforts, par paires sud-nord d'ouest en est ; toit de la nef ; clocher (couverture du clocher-mur, ou quatre murs et
pyramide de la tour) ; charpente : fermes d'ouest en est (entrait, arbalétriers sud et nord, poinçon, entrait retroussé, quatre
chantignoles), faîtage, pannes, chevrons par paires d'ouest en est ; décor : corniche sud, puis nord (tablette, modillons d'ouest en
est), corniche de l'abside, chaperon, bandeaux sud, nord, de la façade, du clocher et de l'abside ; encadrements des fenêtres sud, nord, de la façade, de l'abside,
puis des cloches (jambages, puis claveaux) ; chaînes de la nef, puis du clocher ; portail : colonnettes sud et nord, du passage au
dehors (socle, base, fût, chapiteau), impostes sud et nord, archivoltes du passage au dehors, linteau, tympan ; tuiles faîtières de la nef, d'ouest en est, puis
celles du clocher-mur, ou les quatre arêtiers de la tour, du sommet à l'égout, et leur chapeau ; vantaux sud, puis nord (planches, traverses,
deux paires de bandes de penture), et leurs quatre yeux et gonds ; vitrages sud, nord, de la façade, de l'abside (panneau, barlotières, montant) ; cloches (mouton, cloche, battant), précédées dans
la tour des poutres, solives et planches du plancher, puis des deux pans du beffroi et de leurs deux liernes. Tuiles faîtières, vantaux, vitrages et cloches viennent après tout le reste : sans eux, les
autres pièces sont les mêmes, au bit près.

| Clocher | Pièces | Faces | Sommets | Encombrement x × y × z (m) |
|---|---|---|---|---|
| `mur` | 670 | 26 038 | 14 331 | −8,40..11,55 × ±4,40 × −0,20..11,37 |
| `tour` | 852 | 30 270 | 16 799 | −12,65..11,55 × ±4,40 × −0,20..11,78 |
| `aucun` | 538 | 21 464 | 11 784 | −8,40..11,55 × ±4,40 × −0,20..7,84 |

(forme ronde, [M] ; les comptes de faces du reste de ce paragraphe ont été relevés avec des tablettes de corniche à quatre côtés : avec elles à cinq, 8 faces de plus partout où il y a une corniche). Tuiles faîtières, 60 faces chacune : nef, 22 avec le clocher-mur, 23 sinon ; clocher-mur, 2 ;
tour : 32 tuiles d'arêtier de 28 faces et un chapeau de 128. En tout 1 440, 2 404 et 1 380 faces. `faitieres = non` : 646, 796 et 515 pièces, 24 590, 27 858 et
20 076 faces, et les comptes qui suivent valent sans elles. Vantaux, ouverts ou fermés : 36 pièces et 640 faces ; vitrages : 24 et 1 392 ; cloches du
clocher-mur : 6 et 2 200, dont 896 par cloche et 192 par battant ; cloches, plancher et beffroi de la tour : 38 et 2 584. `vantaux = non`, `vitrages = non` et `cloches = non` : 580, 698 et
455 pièces, 20 358, 23 242 et 18 044 faces, et les comptes qui suivent valent sans ces trois-là. Le portail compte 22 pièces et 3 912 faces : archivoltes, 1 492 ; bases et fûts, 1 408 ;
chapiteaux, 752 ; socles et impostes, 160 ; linteau et tympan, 100. À 0, 1 et 3 ressauts, clocher-mur : 16 330, 18 352 et 22 364 faces. Le reste du décor compte 451 pièces et 8 168 faces avec le
clocher-mur : corniches et chaperon, 65 et 1 494 ; bandeaux, 40 et 954 ; encadrements, 318 et 5 160 ; chaînes, 28 et 560.
`colonnettes = non` et `tympan = non` : 558, 676 et 433 pièces, 16 446, 19 330 et 14 132 faces ; avec `encadrements = non` et `chaines = non` : 212, 216 et 205 pièces, 10 726, 11 650 et 10 388 faces. Sans aucun décor : 107, 111 et 106 pièces,
8 278, 9 202 et 8 012 faces. La charpente compte 88 pièces et 1 056 faces : trois
fermes de 9 pièces, faîtage, 4 pannes, 56 chevrons. Sans décor ni charpente : 19, 23 et 18 pièces, 7 222, 8 146 et 6 956 faces.
L'encombrement ne change pas.

## 3. Plan et coupe cotés, valeurs par défaut

Plan (x vers la droite, y vers le haut) :

```
 x : -7,9 -7,0                                       7,0  7,9            11,05
       |   |                                          |    |               |
       +-[]+--------[]--------[]--------[]----------+-[]+              y = +3,9
       |   +----==------==--------==--------==------+   |___
       | O |                                        |    ___`.          y = +3,15
 ----->|   |        nef 14,0 x 6,0 dans oeuvre       arc    \ \
portail|   |        4 travees de 3,5                 4,0  abside == axe  y = 0
 1,5   | O |                                        |     _ / /
       |   +----==------==--------==--------==------+   |___,'          y = -3,15
       +-[]+--------[]--------[]--------[]----------+-[]+              y = -3,9

 == fenetre, jour 0,50, ebrase a 0,85      [] contrefort 0,60 x 0,30
 abside : rayons 2,25 et 3,15, centre (7,9 ; 0), fenetres a -45, 0 et 45 degres
```

Coupe longitudinale, cotes z :

| Cote | Valeur | Formule |
|---|---|---|
| Dessous de dalle | −0,20 | |
| Appui des fenêtres de nef, dehors / dedans | 3,00 / 2,825 | `appui`, moins l'élargissement `fenetre × (ebrasement − 1) / 2` |
| Sommet du jour, dehors / dedans | 4,20 / 4,375 | `appui + elancement × fenetre` |
| Sommet du passage du portail / de l'arc extérieur | 3,00 / 3,44 | `2 × portail` / + `ressauts × 0,22` |
| Naissance du portail ; dessous du linteau | 2,25 | `1,5 × portail` |
| Imposte, dessous ; chapiteau, dessous ; socle, dessus | 2,12 ; 1,88 ; 0,22 | naissance − 0,13 ; − 0,24 |
| Linteau, dessus dans l'axe | 2,55 | naissance + `0,2 × portail` |
| Vantaux, de 0,015 à | 2,24 | dessous du linteau − 0,01 ; sans tympan, cintrés, à 0,01 du passage |
| Traverses et pentures, axes | 0,20 ; 1,12 ; 2,04 | la dernière à 0,20 sous le haut droit du vantail ; pentures sur la première et la dernière |
| Appui de la fenêtre de façade | 4,015 | arc extérieur + 0,40 + élargissement |
| Appui des fenêtres d'abside | 1,925 | naissance − 0,30 − élargissement − hauteur du jour |
| Naissance du cul-de-four et de l'arc triomphal | 3,60 | `hauteurAbside` |
| Clef de l'arc triomphal / du cul-de-four | 5,60 / 5,85 | naissance + rayon |
| Sommet du toit de l'abside | 6,32 | naissance + `r √(1 + pente²)` + 0,30 |
| Dessus des murs, au nu extérieur / intérieur | 6,00 / 6,36 | `hauteur`, + `epaisseur × pente` |
| Faîte, dessous / dessus de la couverture | 7,56 / 7,76 | `hauteur + (largeur / 2 + epaisseur) × pente`, + 0,20 |
| Tablette de la nef, dessous ; pied des modillons | 5,57 ; 5,32 | contre les chevrons, saillie 0,21, épaisseur 0,21 (RM-69) |
| Corniche beauvaisine, dessous de la tablette ; de l'arcature ; pied des corbeaux | 5,57 ; 5,21 ; 4,96 | k = 0,25 : 0,85 k, 1,45 k, k |
| Sanctuaire carré : clef du berceau ; faîte, dessus ; égout au nu du mur | 5,85 ; 6,52 ; 5,06 | naissance 3,60 ; RR-1 |
| Sol du sanctuaire | 0,32 | `marches` × 0,16 |
| Tablette de l'abside, dessous ; pied des modillons | 4,58 ; 4,26 | contre la tuile, saillie 0,22, épaisseur 0,20 |
| Bandeaux, dessus | 3,00 ; 4,015 ; 1,915 ; 8,11 | nef ; façade ; abside, 0,01 sous l'appui ; cloches |
| Entrait, dessous / dessus | 5,55 / 5,80 | dessus : dessous de la tuile au nu intérieur − 0,52 × `√(1 + pente²)` |
| Entrait retroussé, axe | 6,40 | entrait + `largeur / 2 × pente` / 2 |
| Tête du poinçon, dessous du faîtage | 7,23 | faîte, dessous − 0,12 × `√(1 + pente²)` − 0,20 |
| Appui des baies de cloches | 8,11 | faîte + 0,35 |
| Sommet des baies de cloches | 10,27 | + `2,7 × baie` |
| Épaules du clocher | 10,52 | + 0,25 |
| Clocher-mur : mouton, dessous ; bord des cloches | 9,67 ; 9,20 | sous la naissance des baies ; − 0,98 × 0,48 |
| Tour : plancher, dessus ; chapeau du beffroi, dessus ; bord des cloches | 8,06 ; 9,19 ; 8,70 | appui − 0,05 ; + `1,35 × baie` ; mouton − 0,47 |

Largeurs : clocher-mur 3,25 (deux baies de 0,80, trumeau de 0,45, 1,20 en tout pour les bords) ; tour 4,25 de côté.

## 4. Registre des conventions

### 4.1 Valeurs appuyées par une source

| N° | Valeur | Source |
|---|---|---|
| RM-1 | Plan : salle rectangulaire et abside semi-circulaire en cul-de-four, nef sous charpente ; abside en demi-cylindre au dehors | R § 0.1, § 1 [T] (VLD V, ÉGLISE ; Choisy II, p. 231) |
| RM-2 | Pente 0,4 (21,8°), dans l'intervalle 18 à 26° de la tuile creuse, soit 0,32 à 0,49 | R § 0.3 [F] (Choisy II, p. 162-163, fig. 4 et 17) |
| RM-3 | Contreforts plats, larges de 0,6 m, de faible saillie, sans retraite | R § 0.3 [F] pour la largeur (Choisy II, p. 171, fig. 9) ; R § 7 [T] pour la forme (p. 159) |
| RM-4 | Fenêtres en plein cintre, ébrasées vers l'intérieur : ×1,7, dans ×1,5 à ×1,9 | R § 0.3 et § 2 [T] pour la forme, [F] pour l'ébrasement (VLD V, FENÊTRE, fig. 1-2) |
| RM-4a | Baies de cloches 2,7 fois plus hautes que larges | R § 2 [F] (VLD V, FENÊTRE, fig. 9, clochers de Spire) : rapport de fenêtres d'un autre type de clocher |
| RM-16 | Joues des baies en pierre taillée apparente, tableau et ébrasement : arc de l'ébrasement appareillé, jambages « de grandes pierres en délit » ; la pierre de taille n'est pas enduite | R § 2 [T] (VLD V, FENÊTRE, p. 367) ; R § 3 [T] (VLD V, ENDUIT, p. 209) |
| RM-17 | Murs de moellon ; dedans, enduits lisses, à fond jaunâtre ; dehors, le moellon reste nu. « À partir du XIIe s. on n'enduit que le moellon » : la pierre taillée reste apparente dedans | R § 0.3 [T] pour le moellon (Arques) ; § 0.4, § 7.1 et § 3 [T] pour l'enduit (VLD V, ENDUIT ; Choisy II, p. 181). Le moellon nu dehors est un choix, non une lecture |
| RM-4b | Clocher-mur : pignon percé de baies, deux par défaut | R § 7 [T] (Choisy II, école toulousaine, clocher H ; deux baies sur le dessin [F]) |
| RM-27 | Charpente de la nef : fermes à tirant, un entrait, deux arbalétriers, un entrait retroussé vers mi-hauteur, un poinçon ; deux pannes par versant [F] sur les arbalétriers, retenues par des chantignoles ; faîtage sur la tête du poinçon ; chevrons sur les pannes | VLD III, p. 3-5 [T] et fig. 1 à 3 [F] ; entrait retroussé DE : p. 3 [T], sa hauteur fig. 1 et 2 [F] ; pannes I : fig. 2 [F] ; Choisy II, p. 179 du PDF, « la ferme romane est à tirant » [T] |
| RM-28 | Équarrissages : arbalétriers et pannes 0,20 m, chevrons 0,12 m ; entrait haut de 0,25 m | VLD III, p. 3-4 [T], pour une portée de 7,60 m ; entrait : fig. 3 [F]. Ils ne varient pas avec la portée |
| RM-35 | Corniche à modillons sous l'égout de la nef et de l'abside : une tablette saillante sur un rang de corbeaux, qui passe sur la tête des contreforts, et courbe à l'abside. Cotes : RM-36 | VLD IV, CORNICHE, p. 320-321 et fig. 1 (Léognan, XIe s.) [T] et [F] ; p. 326, corniche à corbeaux partout avant le XIIIe s. [T] ; p. 327, fig. 6, abside [F] ; Choisy II, p. 190-191 du PDF, fig. 10 B [T] et [F]. Les 0,10 à 0,15 m d'épaisseur de VLD IV, p. 330, décrivent la « simple tablette » normande, sans corbeaux : ils ne valent pas ici. VLD IV, p. 323 : ni corniche ni bandeau saillant sur les bords de l'Oise ; ce décor n'est donc pas général |
| RM-37 | Bandeaux à l'appui des baies, contournant les contreforts ; chute en biseau sous une face verticale | VLD II, BANDEAU, p. 110, appuis devenant bandeaux autour des contreforts [T] ; p. 104, fig. 1 A, profil [F]. VLD II, p. 103, et IV, CORDON, p. 319 : un bandeau marque un plancher ; ceux-ci, sans plancher derrière eux, sont en rigueur des cordons. VLD III, CLOCHER, fig. 80 [F] : sur une façade du début du XIe s., un cordon s'arrête contre les contreforts et contourne la fenêtre par le haut, à la naissance de son cintre ; aucun à son appui |
| RM-38 | Tablettes de pierre sur les rampants d'un pignon | VLD VII, PIGNON, p. 134-136 [T] et [F]. Clocher-mur : VLD III, CLOCHER, p. 401, à Rue-Saint-Pierre, « la tête de ce mur est couverte par des assises de pierre en talus » [T], en débord sur la fig. 80 [F]. La couverture de pierre y est donc attestée à la tête du mur ; elle est transposée ici aux rampants, la tête gardant sa tuile (RM-13). Proposition de l'assistant, acceptée par l'utilisateur. Le même passage dit ces clochers « sans nulle décoration » : le bandeau sous les cloches est un choix ; à cette hauteur, la figure ne montre qu'un ressaut en tête des contreforts |
| RM-41 | Encadrement des baies : jambages de pierres basses à longue queue et de pierres hautes à queue courte, en alternance, une basse au pied et une sous l'arc ; arc de claveaux de même forme, à lits normaux à l'intrados, extradossé ; assises du trumeau de cloches d'une seule pierre | Pierre de taille « pour les angles […], les tableaux de fenêtre », le reste en moellon : VLD VI, MOELLON, p. 401 [T] ; VLD V, DONJON, p. 63, « arcs et pieds-droits en pierre de taille » [T]. Jambages : VLD V, FENÊTRE, p. 367, « de grandes pierres en délit avec liaisons au-dessus de l'appui et sous l'arc », du VIIIe au XIe s. [T], et fig. 1 [F] ; claveaux : VLD III, CLAVEAU, p. 252-253, et Choisy II, p. 163 du PDF [T]. **Écart :** VLD V, p. 366-367, donne aux baies étroites, dehors, une seule pierre taillée en cintre, l'arc appareillé étant alors réservé à l'ébrasement ; le modèle a des claveaux à toutes les largeurs, selon la demande |
| RM-42 | Chaînes d'angle : assises en harpe, longue et courte queue alternant d'une face à l'autre, sans pierre dans un angle tenu par un contrefort | VLD III, CLOCHER, « en moellons, avec angles de pierre » : p. 315 et fig. 23, p. 316 (Ainay) ; p. 328 et fig. 33 (Châteauneuf) [T] et [F] ; VLD IV, CONSTRUCTION, p. 12, points d'appui « posés en besace » [T]. **Écarts :** VLD II, CHAÎNE, p. 405-406, dit ce procédé rare au moyen âge [T], sans contredire ces clochers. Choisy II, p. 162 du PDF, dit les angles romans « souvent marqués par des chaînes de gros blocs », mais sur un revêtement de minces pierres de taille, non sur du moellon, et juge la disposition « vicieuse », les tassements y étant inégaux [T] : il atteste l'usage, non ce mur-ci |
| RM-47 | Portail : une colonnette dans l'angle rentrant de chaque ressaut, de chaque côté, sur socle et base, avec chapiteau, indépendante du mur ; fût cylindrique de 0,16 m ; socles et dés des chapiteaux au nu de la maçonnerie | VLD VII, PORTE, p. 406-407 et fig. 60 : colonnes « variant de 0m,33 (un pied) de diamètre à 0m,16 (six pouces) », « posées en délit et monolithes, indépendantes de la bâtisse » ; « les nus des tailloirs des chapiteaux et les plinthes des bases suivaient exactement les nus de la maçonnerie pleine » [T]. Portes à colonnettes à ressauts : fig. 52, p. 395 (Saint-Étienne de Nevers) et fig. 53, p. 396 (Saint-Genest) [F]. Fût cylindrique : Choisy II, p. 167 [T]. Fût posant « à cru sur la base », sans congé ni listel : VLD II, BASE, p. 125, pour le moyen âge [T]. Plinthe, tore, scotie, tore : la même page le dit de la base romaine, tradition « conservée pendant les premiers siècles du moyen âge » [T] ; les fig. 52 et 53 montrent des bases moulurées sur plinthe, sans qu'on en lise le profil [F]. **Portée :** ces portes sont celles de grands édifices, de la fin du XIe et du XIIe s. ; VLD VII, p. 386-387, dit celles d'avant le XIIe « d'une forme très-simple », qui « ne paraissent avoir été décorées que par des moulures, des tympans imbriqués ou couverts de peinture » [T] : la page ne nomme pas de colonnettes. Aucune source lue ne montre un portail de petite église rurale |
| RM-48 | Imposte continue sur les chapiteaux, d'une assise distincte ; chapiteau à dé carré, qui reçoit l'archivolte, sous cette tablette saillante ; corbeille épannelée, sans feuillage | Double tailloir : VLD II, CHAPITEAU, p. 486, « le premier tenant à l'assise même du chapiteau, et le second formant tablette saillante » ; du cylindre au carré par un encorbellement, p. 482 ; chapiteaux souvent laissés épannelés, p. 485, dit du Xe s. [T]. Imposte continue : VLD VII, fig. 52 et 53 [F]. Chapiteaux tournés sans sculpture, tailloirs d'une autre assise, à Saint-Étienne de Nevers : VLD VII, p. 394 [T]. Saillie d'un seul côté, ici nulle vers le passage : Choisy II, fig. 5 E [F] |
| RM-49 | Archivolte de section carrée dans chaque ressaut, portée par l'imposte, un boudin sur l'arête | VLD VII, PORTE, p. 406-407 et tracé P de la fig. 60 [T] et [F] ; Choisy II, p. 174, « voussure » d'arcs emboîtés [T]. **Date :** VLD III, CLAVEAU, p. 252 : les claveaux reçoivent souvent des moulures « à dater du XIIe siècle ; jusqu'à cette époque, ils sont généralement taillés à vives arêtes, ou parfois en demi-cylindres » [T] ; mais la porte de Saint-Étienne de Nevers, « des dernières années du XIe siècle » (VLD VII, p. 394 [T]), a déjà un boudin sur l'arête de ses archivoltes (fig. 52, profil A [F]). Le boudin va donc à un portail de la fin du XIe s. ou du XIIe, non à un plus ancien |
| RM-50 | Linteau d'une pièce, plus haut au milieu, sous un tympan plein | Choisy II, p. 174 : « toujours la porte romane présente, au-dessous de la voussure, un linteau droit », « une pierre plus épaisse en son milieu qu'à ses extrémités » [T] ; VLD VII, p. 400 et fig. 56 (Notre-Dame-du-Port), linteau « renforcé dans son milieu » [T] ; tympan : VLD IX, TYMPAN, p. 332 [T]. **Contradiction :** VLD VII, p. 400, dit les portes de Saintonge et d'Angoumois « habituellement dépourvues de linteau et de tympan » [T], contre le « toujours » de Choisy : le tympan a son réglage. **Écarts :** Choisy place la porte à l'affleurement du parement intérieur, sur des corbeaux ; ici le linteau est près des ressauts et sans corbeaux, qui rétréciraient le passage |
| RM-55 | Matières des vantaux, des vitrages et des cloches : bois, fer, verre, bronze. Les quatre baies de cloches restent ouvertes | Bois et pentures de fer : RM-56. Panneaux de verre et barres de fer : RM-59. Cloches de bronze : VLD III, CLOCHE, p. 283-285 [T] |
| RM-56 | Deux vantaux de planches jointives, languette au fond d'une rainure à chaque joint, sur des traverses horizontales ; deux pentures par vantail, bande dehors et bande sur la traverse, œil et gond. Sous le linteau, vantaux droits ; sans tympan, vantaux cintrés | Choisy II, p. 392 : « Les plus anciens vantaux consistent en des planches jointives, rainées à grains d'orge et clouées sur des traverses horizontales », les écharpes n'étant ordinaires qu'au XIIIe s. ; la languette, droite, tient lieu du grain d'orge ; p. 175 : la menuiserie « se réduit à des traverses et des bracons avec panneaux en madriers » [T] : les bracons, d'un côté dits ordinaires, de l'autre tardifs, ne sont pas construits. VLD IX, VANTAIL, p. 346-347 et fig. 1 : les vantaux « doubles habituellement » [T], et cintrés [F], y sont de grossiers vantaux à tourillons de bois, sans pentures ; le même article, p. 347, dit les pentures en usage « Dès l'époque gallo-romaine » et ce moyen « généralement adopté à dater de la période carlovingienne », et p. 348 « ou apparentes à l'extérieur sur les frises, ou prises entre celles-ci et la membrure » [T]. Deux vantaux, et deux pentures portantes : VLD VIII, SERRURERIE, p. 293-295, Ébreuil, « Chaque vantail n'est suspendu que par deux pentures; sept fausses pentures… » [T] ; pentures « munies d'un œil entrant dans un gond », p. 293 [T], et fig. 1, p. 294 : œil b au bout de la bande, gond H, mamelon vertical sur une barre scellée dans le jambage [F] |
| RM-59 | Vitrage : un panneau de verre par fenêtre, maintenu par des barres de fer horizontales, au dehors du panneau ; un montant de fer si le jour passe 1 m | **Contradiction, d'où le réglage `vitrages` :** VLD V, FENÊTRE, p. 370, dit que, dans les églises du VIIIe au XIe s., « les vitraux étaient une exception », les fenêtres étant « béantes ou fermées, pour briser le vent, par des claires-voies en pierre, en bois ou en métal », et qu'en haute Bourgogne « les églises clunisiennes n'admettaient aucune fermeture à leurs fenêtres jusqu'au XIIIe siècle » [T] ; Choisy II, p. 177, dit à l'inverse : « Le vitrage paraît s'introduire dans l'architecture clunisienne; son application générale, et surtout sa décoration colorée, n'appartiendra qu'à l'époque gothique » [T] ; Choisy II, p. 176 : « Primitivement, les fenêtres romanes n'avaient point de vitrage : tout au plus étaient-elles garnies de claires-voies », et p. 401 : « Au 12e siècle, lorsqu'on commença à vitrer les baies, on se contenta tout d'abord de vitraux incolores » [T]. Pour : VLD V, p. 372, les fenêtres de Notre-Dame-du-Port et de Saint-Étienne de Nevers « furent toujours fermées par des panneaux de morceaux de verres enchâssés dans du plomb et maintenus au moyen de barres de fer » [T]. Le vitrage va donc à une église de la fin du XIe s. ou du XIIe. Barres dehors : VLD V, p. 379, « généralement les fenêtres hautes sont vitrées du dehors, tandis que celles des collatéraux plus près du sol sont vitrées de l'intérieur » ; celles d'une petite église sont basses. Montant : p. 391, « il ne fallait pas laisser plus d'un mètre environ de vide entre les meneaux, à moins d'être entraîné à placer des montants en fer » [T], dit du XIIIe s. |
| RM-60 | Clocher-mur : une cloche par baie, dans la baie même | Choisy II, p. 237, clocher-pignon « percé de baies, H, où se logent les cloches » ; VLD III, CLOCHER, p. 288, petites cloches dans des « arcatures ménagées au sommet des pignons » [T] |
| RM-61 | Tour : un plancher à l'appui des baies porte un beffroi de charpente, qui porte les cloches et ne touche pas les murs ; deux pans parallèles à semelle, poteaux, poinçon, arbalétriers et chapeau | Plancher : une hypothèse de VLD III, CLOCHER, p. 353, sur Thaon, où « Il est assez embarrassant de savoir comment était disposé le beffroi de bois » : « Nous serions assez porté à croire qu'un plancher de bois était posé au niveau de l'appui des baies supérieures, d'autant que les trous de scellement des poutres de ce plancher existent encore, et que les cloches étaient suspendues à ces poutres et peut-être à deux pièces de bois en croix » [T] ; p. 293, Brantôme, « un plancher qui portait évidemment le beffroi de charpente » [T]. Pans et isolement : VLD II, BEFFROI, p. 186-189 [T] et fig. 2 [F], d'après un beffroi du XIVe s. : « Il ne nous reste pas une seule de ces charpentes antérieures au XVIe siècle ». **Écarts :** cette hypothèse suspend les cloches aux poutres du plancher ; Choisy II, p. 236, les fait porter par « Une simple retraite, ou bien des corbeaux encastrés dans la maçonnerie », et VLD II, p. 186, pose les beffrois sur les mêmes appuis : ici, sur le plancher, comme à Brantôme |
| RM-62 | Solives de 0,20 m, autant de plein que de vide, sous des planches ; poutres au-delà de 4,5 m de portée. Cloche : profil d'une cloche de Moissac de 1273, bord de 0,6 baie | VLD VIII, SOLIVE, p. 440 : « poser les solives tant plein que vide », de 0,164 à 0,22 m [T]. Profil : VLD III, CLOCHE, p. 285, fig. 1 [F], de 1,46 m de diamètre [T] ; plus ancienne figure lue, postérieure à l'édifice. Taille : Choisy II, p. 236, « Les cloches paraissent avoir été de faible dimension », « sans doute elles étaient assez légères pour être montées après coup par les baies de la tour » [T], donc plus étroites qu'une baie |
| RM-64 | Faîtières demi-rondes, d'environ 0,70 m, posées bout à bout, les bords des deux bouts relevés | VLD V, FAÎTIÈRE, p. 360 : « Les tuiles faîtières de l'époque romane sont généralement d'une très-grande dimension, posées jointives, et souvent ornées de boutons servant à les poser facilement » ; Vézelay, des débris « (du XIIe siècle probablement) », « pas moins de 0,70 c. de longueur », « et qui devaient être posées jointives avec un calfeutrage en mortier entre-deux » : la pose y est déduite, non constatée ; fig. 1, « Les bords A extrêmes étaient légèrement relevés pour éloigner l'eau de pluie du joint » [T], [F]. **Écart à la demande**, qui les voulait à recouvrement : « Plus tard on reconnut que ces tuiles faîtières jointives [...] laissaient passer l'humidité dans les charpentes, et on chevaucha ces faîtières » ; p. 361, le recouvrement est du commencement du XIIIe s. **Écart à la source :** pas de boutons, « souvent » n'étant pas toujours |
| RM-65 | Arêtiers de la tour : une tuile par rang des pans, chacune recouvrant la tête de la suivante, le bout large en bas | VLD IX, TUILE, p. 324-325, fig. 3 [T], [F] : sur un toit de charpente sans voûte, « pour les constructions faites avec soin » (p. 323), tuiles d'arêtier de terre cuite faites pour la pente, à oreillons emboîtés sur les couvre-joints ; seule date, note p. 324 : « Dès le XIIe siècle on employait ces tuiles d'arêtiers dans les provinces méridionales et de l'Ouest ». Aux XIe et XIIe s., sur les édifices voûtés, p. 323 donne des « arêtiers de pierre très-puissants » ; la tour est sous charpente, d'où la terre cuite. **Réserve**, p. 323 : sur des pans de tuiles creuses, « C'est à l'aide du mortier que l'on parvient à retenir tant bien que mal ces tuiles d'arêtiers ». **Écart :** oreillons non construits. Choisy II, p. 162, « Le comble à croupes [...] paraît inusité : partout le comble se termine en pignon » : la pyramide de la tour est le seul toit à arêtiers |
| RM-69 | Corniche beauvaisine : petite arcature double sur corbeaux, tablette chanfreinée ; arcature 1,45, tablette 0,85, entraxe 3,2 et saillie totale 0,85 hauteurs de corbeau | VLD IV, CORNICHE, p. 329, fig. 8, Francastel, début du XIIe s. [F] (R 4383). Calcaire tendre : faible saillie, blocs de 0,22 à 0,33 m de haut (p. 323 [T], R 4374) : d'où la saillie ramenée à 0,21 m, modillons compris, contre 0,31 à Vézelay. **Contradiction** : p. 323, ni corniche ni bandeau saillant sur les bords de l'Oise (RM-35). Sans source : hauteur de corbeau de 0,25 m (RR-3), corbeaux de 0,22 m de large et 0,17 de saillie, arcature en saillie de 0,14, pendentif de 0,08 m, chanfrein de 0,04 ; entraxe ajusté à la travée, omis au profit de modillons sous 0,45 m. Les modillons gardent ces cotes neuves sans valeur de retour : seule `corniche = non` rend l'ancien modèle |
| RM-70 | Contreforts de façade en équerre avec ceux des flancs, mêmes cotes | « Deux contreforts en retour d'équerre », Allonne, Oise (R 3730 [T]). Omis contre la tour, le portail, son avant-corps à pignon ou sa fenêtre : convention |
| RM-71 | Tour sous une flèche de pierre à quatre pans, haute de 0,9 fois son côté | Île-de-France, « pyramide de pierre trapue à quatre pans » (R 3319 [T]) ; rapport du XIe s. à Brantôme et Thaon, faces à 61° (R 3357 [D]) : RR-2. Elle est pleine, du nu des murs à un carré de 0,10 m |
| RM-72 | Tour en bâtière : deux pignons et un toit | « Un plus grand nombre encore » de petits clochers d'Île-de-France (R 3280 [T]). Pignons à l'ouest et à l'est, pente de la nef : convention |
| RM-73 | Deux corbeaux sous les bouts du linteau | R 1706 et 4395 [T]. Cotes 0,20 m de haut, 0,10 de saillie : convention. Omis avant le linteau, pour garder 1,90 m de passage |
| RM-74 | Portail sous pignon : trois passages de large, sommet à 3,08, pente de 42° | Villers-Saint-Paul, début du XIIe s. : 1,8 ; pignon 5,4 ; sommet 5,55 m (R 3751 [F]). Saillie de 0,30 m et cintre concentrique à celui du portail : convention ; option absente aux défauts, plan régional § 3 |

### 4.2 Conventions sans source

| N° | Convention |
|---|---|
| RM-5 | Nef de 6 × 14 m dans œuvre, 4 travées, une fenêtre par travée de chaque côté |
| RM-6 | Murs de 0,9 m, tous de même épaisseur, hauts de 6 m au nu extérieur. R donne 0,85 à 1,15 m sur d'autres édifices |
| RM-7 | Couverture lisse, 0,20 m d'épaisseur verticale ; débords : 0,40 m à l'égout, 0,25 m sur un pignon, 0,30 m à l'abside |
| RM-8 | Abside de 4,5 m de diamètre, naissance à 3,6 m ; même pente que la nef ; sommet du toit à 0,30 m au-dessus de la tangente au cul-de-four. Arc triomphal concentrique au cul-de-four, en retrait de 0,25 m |
| RM-9 | Fenêtres : jour de 0,5 m, 2,4 fois plus haut que large : un choix, un peu au-dessus des rapports lus sur des fenêtres d'église, 2,1 à Vézelay et 2,3 au Puy [F] (VLD V, FENÊTRE, fig. 6 et 8) ; appui à 3 m ; partie droite sur 0,30 de l'épaisseur (R lit 0,43 sur une figure sans échelle) ; appui intérieur abaissé de l'élargissement latéral. À l'abside : trois fenêtres du même modèle, au pas de 180° / (n + 1), sommet de l'ébrasement à 0,30 m sous la naissance |
| RM-10 | Portail : passage de 1,5 m, deux fois plus haut que large ; deux ressauts de 0,22 m en largeur et en profondeur (0,32 et 0,33 m sur les fig. 52 et 53 de VLD VII, PORTE [F]) ; ses vantaux : RM-56 à RM-58. Ce qui l'orne : RM-47 à RM-54 |
| RM-11 | Fenêtre de façade du modèle de la nef, 0,40 m au-dessus de l'arc extérieur du portail |
| RM-12 | Contreforts saillants de 0,30 m, aux séparations de travées et aux quatre angles des murs latéraux, dessus plat sous la tablette de la corniche, sinon à 0,20 m sous le toit ; aucun à l'abside, à la façade ni à la tour |
| RM-13 | Clocher : baies de 0,80 m, trumeau de 0,45 m, appui à 0,35 m au-dessus du faîte, 0,25 m de mur au-dessus des baies. Largeurs déduites : clocher-mur, emprise des baies + 1,20 m ; tour, le plus grand de deux besoins, baies (ou portail et fenêtre) entre les murs latéraux + 0,40 m, arc extérieur du portail + 0,80 m. Façade du clocher-mur relevée à 0,15 m au-dessus du toit, sa couverture épaisse de 0,12 m et débordant de 0,15 m ; pyramide de la tour à la pente du toit, débord de 0,30 m, bandeau de 0,15 m |
| RM-14 | Dalle de 0,20 m, au-delà des murs du plus grand de 0,50 m et de la saillie + 0,20 m ; plein minimal de 0,10 m entre une baie et un bord, valeur de construction et non de stabilité |
| RM-15 | Tolérances : une contrainte est satisfaite à 1 µm près ; une tour dont la demi-largeur est à 1 mm au plus de celle de la façade prend celle-ci ; un contrefort saille d'au moins 0,01 m, ou il n'y en a pas |
| RM-18 | Intérieur de la tour en moellon nu : ses baies de cloches ne sont pas closes ; son plancher : RM-61 à RM-63. Face commune avec la nef : moellon des deux côtés, passage en pierre taillée |
| RM-19 | Teintes, sRGB : pierre taillée 214, 197, 160 ; moellon 166, 148, 124 ; enduit 243, 234, 210 ; tuile 178, 94, 64 ; dallage 156, 156, 152. R ne donne aucune valeur chiffrée ; seul le fond jaunâtre de l'enduit en vient. Choisies pour se distinguer en éclairage simple |
| RM-20 | Deux parements vus en partie dehors et en partie dedans sont partagés par une ligne cachée sous une autre pièce (§ 5.2) : revers du clocher-mur, à mi-épaisseur de la couverture de la nef ; pignon est, à 0,10 m au-delà du cul-de-four, d'un cintre aux mêmes segments : les deux lignes brisées sont homothétiques, et l'écart ne descend pas sous 0,10 × cos(180° / `segments`), soit 99,5 mm à 32 segments. Sans objet si `materiaux = non` |
| RM-21 | Tranches des murs en moellon, rampants du clocher-mur compris, sous leur chaperon ; dessous des toits en tuile, visible entre les chevrons ; dalle entière en dallage ; contreforts entiers en pierre taillée |
| RM-22 | Images synthétiques, produites par `tools/make_romanesque_textures.py` : couleur de base seule, état d'origine, sans salissure ni mousse ; teinte moyenne de RM-19. Seules les tuiles portent une ombre cuite, sous chaque rang et dans les courants |
| RM-23 | Appareil dessiné. Moellon : assises de 0,12 à 0,23 m, pierres de 0,17 à 0,42 m, joints de 18 mm. Pierre taillée : assises de 0,28 à 0,33 m, blocs de 0,42 à 0,85 m, joints de 5 mm. Tuiles canal : couvrants au pas de 0,20 m, rangs de 0,33 m. Dalles : rangs de 0,42 à 0,62 m, longueurs de 0,45 à 0,95 m. Tirées dans ces intervalles puis ajustées au carreau ; aucune mesure de R |
| RM-24 | Carreaux : moellon et dallage 3 m, pierre taillée et enduit 2,4 m, tuile 2 m. UV en mètres, divisées par ce côté |
| RM-25 | Développement ancré au repère de l'édifice : V = −z sur toute face verticale, U horizontal ; toits, V dans la pente ; face horizontale, U selon x. Cylindres au rayon de la face. Cintre : bande déroulée d'une naissance à l'autre, U gardant son sens, joints rayonnants, au rayon moyen des bandes qui se suivent ; la rupture d'image est à l'une des deux naissances, là où l'œil attend un joint |
| RM-26 | Demi-cône : groupes de secteurs portant un nombre entier de canaux parallèles, raccordés en noue sur l'axe d'un canal ; le pas à l'égout s'écarte de 0,20 m. Cul-de-four : projection azimutale équivalente de Lambert, d'axe à 45° |
| RM-29 | Entrait retroussé haut de 0,16 m ; aucun si la hauteur entre l'entrait et les arbalétriers est sous 0,60 m à l'axe. Largeurs le long de la nef : entrait 0,25, poinçon 0,22, arbalétrier 0,20, entrait retroussé 0,16, chantignole 0,14, chevron 0,12 ; toutes différentes, pour que deux joues ne soient pas dans un même plan |
| RM-30 | Une ferme par séparation de travées, aucune contre les pignons, donc aucune pour une travée ; pannes exactement aux tiers de la demi-portée ; chevrons au pas de 0,50 m environ, ajusté à la longueur |
| RM-31 | Appuis dans les murs : 0,30 m pour l'entrait, le faîtage et les pannes, 0,27 m pour les arbalétriers. Assemblages rendus par des pénétrations de 0,05 m, sans tenon ni cheville dessinés. Chantignole : trapèze de 0,18 m de pied et 0,06 m de tête |
| RM-32 | Chevrons d'un seul tenant du faîte à l'avant-toit, pris de 0,03 m dans la tuile, arrêtés à 0,08 m de l'égout ; ni voliges ni liteaux |
| RM-33 | Dessus de l'entrait là où le dessous de l'arbalétrier rencontre le nu intérieur du mur : le toit et les murs ne bougent pas. Une baie reste à 0,10 m des bois encastrés, mesurés dans le plan du mur contre son cintre réel, ou la combinaison est refusée. Contre un arbalétrier, l'écart est vérifié à quatre profondeurs réparties dans son encastrement ; entre elles, il peut manquer environ 2 mm (estimé, non mesuré). Du portail ne comptent que les ressauts assez profonds pour atteindre les bois. Les chevrons passent sur la crête des murs : le plein de 0,20 m gardé au-dessus d'une fenêtre les en sépare, de 1 cm au moins à la pente 1,2, sans ébrasement |
| RM-34 | Bois : teinte 140, 104, 68 ; image au carreau de 1,6 m, fil dans la longueur de chaque pièce, décalée d'une pièce à l'autre |
| RM-36 | Cotes des corniches, d'après Choisy II, fig. 10 B (Vézelay), mesurée contre sa barre d'échelle marquée « 1 », prise pour un mètre [H] ; lecture à ± 0,02 m, hors déformation de la gravure [F]. Tablette : épaisseur 0,21 m, ici 0,20 ; saillie 0,57 m en haut et 0,49 en bas, ici 0,31 à la nef et 0,22 à l'abside, les toits ne débordant que de 0,40 et 0,30 m. Corbeau : hauteur 0,32 m, reprise ; saillie 0,49 m, soit 0,86 de celle de la tablette, ici 0,27 et 0,19, même rapport. Pas : 0,63 m si la fuyante n'est pas réduite, davantage sinon ; ici 0,60, ajusté entre deux contreforts. Sans source : modillons larges de 0,15 m, taillés en biseau, sans sculpture ; dessus de la tablette contre les chevrons, ou contre la tuile s'il n'y en a pas, et tablette plus épaisse quand la pente l'exige sans charpente. Vézelay est un grand édifice bourguignon ; aucune corniche d'église rurale cotée n'a été trouvée |
| RM-39 | Cotes et place des bandeaux et du chaperon. Bandeau : 0,15 m de haut, 0,09 m de saillie, face verticale de 0,04 m ; dessus à l'appui des baies de la nef, de la façade, des cloches et de l'abside, ici 0,01 m plus bas, le bord arrondi des appuis débordant des facettes du mur. La joue d'un contrefort d'angle dans le plan d'un pignon reste nue. Chaperon : 0,12 m d'épaisseur, 0,10 m de débord sur les deux parements et au pied. Moulures droites posées contre le mur, onglets à 45° ; anneaux de l'abside pris de 0,05 m dans son mur et de 0,005 m dans le pignon |
| RM-40 | Le décor ne refuse aucun réglage : une pièce est omise si elle passe à moins de 0,05 m d'une baie, d'un toit ou d'une autre pièce du décor. Une corniche est omise en entier si sa tablette toucherait les baies ; un modillon l'est seul, d'après le cintre réel de la fenêtre. Un modillon unique, dans l'axe d'une travée étroite, fait place à deux s'il toucherait ce cintre ; si les deux le touchent aussi, la tablette n'est portée dans cette travée que par les contreforts (`travees = 10`, `appui` de 4,1 à 4,25 m : huit travées sur dix). Pas de bandeau sans fenêtre à souligner. Contrefort trop bas pour être contourné : le bandeau passe d'un seul tenant au-dessus de sa tête, à 0,05 m, ou s'arrête contre ses joues. La corniche, qui relève les contreforts, change donc le tracé du bandeau ; elle ne le supprime que s'il toucherait ses modillons |
| RM-43 | Relief : pierres en saillie de 0,02 m sur le mur, séparées par des joints ouverts de 0,015 m. **Écart aux sources :** elles décrivent des chaînes « ne présentant pas de saillies sur le nu des murs » (VLD II, p. 405) et des encadrements au nu (VLD V, FENÊTRE, fig. 1). L'affleurement demanderait de redécouper les parements, ne se verrait pas sans matériaux ni à l'impression, et rendrait les murs dépendants du décor ; le relief laisse les autres pièces inchangées et montre chaque joint. Joint : 0,01 à 0,03 m au XIIIe s., plus épais avant (VLD VI, LIT, p. 178). Les pierres touchent le mur par leur dos ; dans l'abside, plates sur un parement courbe, elles y entrent de 0,05 m, le dos à 0,005 m du jour |
| RM-44 | Cotes des encadrements, `W` étant la largeur du jour. Hauteur des claveaux et queue courte : 0,30 W entre 0,15 et 0,35 m ; relevés : 0,32 W (VLD V, FENÊTRE, fig. 1), 0,16 W (fig. 6, Vézelay), 0,27 à 0,29 W (VLD III, CLOCHER, fig. 80) [F]. Longue queue : 1,5 fois la courte. Pierres basses et hautes : 0,24 W et 0,67 W (VLD V, fig. 1 [F]), au moins 0,12 et 0,25 m, étirées pour finir sous l'arc. Claveaux en nombre impair, 5 au moins, au pas de 0,17 W à l'extrados, entre 0,13 et 0,25 m : 9 aux fenêtres, 15 aux cloches ; environ 15 sur les fig. 1 et 80 [F]. Intrados sur les facettes de la baie ; extrados droit entre deux joints |
| RM-45 | Cotes des chaînes : assises d'environ 0,40 m, ajustées à la hauteur libre ; longue queue 0,60 m, courte 0,58 de la longue. Relevé à Châteauneuf : 0,42 à 0,44 m, queues de 0,34 à 0,76 m [F] |
| RM-46 | Place. Encadrements dehors seulement, clocher-mur sur ses deux parements, tour sur ses quatre faces ; ni portail, ni arc triomphal. Chaînes aux angles du clocher et, si `saillie = 0`, de la nef ; tour à l'est, et souche du clocher-mur, au-dessus de la tuile et du chaperon ; coupées par les bandeaux. Une même taille par mur ou par étage, réduite à la place libre : contrefort, baie ou chaîne voisine (la moitié du plein), corniche, rampant, bandeau, portail, tour, toit de l'abside, à 0,05 m. Encadrement omis si ses claveaux feraient moins de 0,08 m, chaîne si sa longue queue ferait moins de 0,12 m. Aucun refus. Une corniche peut donc priver d'encadrement les fenêtres trop hautes : aux défauts, dès `appui` ≈ 3,9 m |
| RM-51 | Cotes des colonnettes, `d` = 0,16 m étant le diamètre du fût, soit 0,73 du ressaut (0,70 sur la fig. 52 de VLD VII, 0,63 à 0,71 sur la fig. 53 [F], ± 10 %). Socle 0,22 m (0,22 sur les deux [F]) ; base 0,9 d (0,94 et 0,78 d [F]) ; chapiteau 1,5 d (1,3 à 1,7 et 1,6 d [F]), dont un dé de 0,05 m et un astragale. Base : tores de 0,105 et 0,094 m de rayon, scotie de 0,086 ; astragale de 0,095 m de rayon, haut de 0,032 m avec ses congés. Sans source : ces profils, la hauteur du dé, les 16 pans. Ces cotes ne varient pas avec le portail ; seul le fût s'allonge : 9 diamètres et demi aux défauts, 33 à `portail` = 4 |
| RM-52 | Imposte haute de 0,13 m (0,15 et 0,13 [F]), biseau de 0,06 m, parti à 0,01 m du nu, sous une face verticale de 0,07 m, en saillie de 0,04 m vers le dehors et vers l'axe, jamais dans le passage ; elle tourne de 0,04 m sur la façade et n'y court pas, alors que celle de la fig. 53 s'y prolonge : les chaînes d'angle viennent à 0,05 m. Archivolte : boudin de 0,09 m entre deux gorges de 0,025 m. Un seul rouleau par ressaut, et non des claveaux séparés : l'image en dessine les joints |
| RM-53 | Linteau haut de 0,20 fois le passage dans l'axe (0,20, 0,31, 0,12 et 0,40 relevés sur les fig. 52, 53, 55 et 56 de VLD VII [F]) et de 0,7 fois autant au bord du jour (fig. 56 [F]) ; dessous à la naissance (fig. 55 [F] ; plus bas sur la fig. 52, plus haut sur la fig. 53) ; il entre de 0,10 m dans les jambages. Épais de 0,30 m, à 0,05 m en arrière du dernier ressaut ; tympan de 0,15 m, 0,04 m plus en arrière, entré de 0,05 m dans le mur ; tous réduits dans un passage peu profond : au plus, à `portail` = 4, `ressauts` = 3, `epaisseur` = 0,76, un linteau de 0,06 m et un tympan de 0,03 m [M] |
| RM-54 | Place. Le mur garde ses ressauts et son passage : les pièces occupent les carrés des ressauts, sans rien prendre au passage. Le linteau en ramène la hauteur de 2 à 1,5 largeurs ; linteau et tympan sont omis s'il restait moins de 1,9 m, soit sous `portail` = 1,27 environ. Sans ressaut, ni colonnette, ni imposte, ni archivolte. Tour : dans sa porte, non dans celle de la nef derrière elle. Aucun refus |
| RM-57 | Cotes des vantaux. Jeu de 0,01 m au jambage, au cintre ou au linteau, 0,015 au sol, 0,006 entre les deux, les planches s'arrêtant à 0,001 des rives. Planches de 0,20 m environ, deux au moins, de 0,035 m, à joints de 0,002, ouverts dehors sur 0,012 et fermés au fond par une languette de 0,018 d'épaisseur, prise de 0,003 dans chaque planche et arrêtée à 0,003 de leurs bouts ; traverses de 0,14 × 0,053 m, à 0,03 m des bords, au pas de 1 m environ, et une ou deux sous le cintre, selon que le passage a moins de 2 m ou non. Pentures : bandes de 0,05 m, de 0,8 et 0,7 de la largeur du vantail, sans volutes ; œil de 0,014 m de rayon ; gond scellé de 0,12 m, ou des 0,6 de la profondeur du passage si elle est moindre. Tout le bois est entre les deux bandes |
| RM-58 | Pose. `ouverts` : chaque vantail tourne sur son gond, dans le nu du jambage, à 0,01 m du jour et 0,02 m en deçà du parement intérieur. Rabattu contre ce parement si toute sa course, de la fermeture à cette pose, est libre à 0,05 m près : murs, pannes, chevrons, premier entrait ; sinon d'équerre avec lui, si sa course jusque-là est libre ; sinon les deux sont omis. La course est comptée par le cercle que décrit le coin du vantail le plus loin du gond. Les vantaux s'ouvrent l'un après l'autre : ensemble, leurs rives se toucheraient sous 2,45 m de portail : à 1,5 m, chacune passe l'axe de 2,5 mm, à 0,8 m de 7,9 mm [M]. D'équerre, un vantail avance de 0,097 m au plus dans l'alignement du passage, au-delà du mur : le passage lui-même reste entier. Aux défauts, rabattus dans la nef, d'équerre dans le porche de la tour, qui n'a que 1,225 m de part et d'autre de l'axe. `fermes` : à fleur du parement intérieur, donc derrière le linteau. Tour : dans sa porte, seule munie de vantaux. Aucun refus |
| RM-63 | Cotes des vitrages, du plancher et des cloches. Verre de 0,010 m, d'un seul tenant, sans plombs, pris de 0,02 m dans la pierre, 0,02 m avant la fin de la part droite de l'épaisseur ; barres de 30 × 12 mm, scellées de 0,04 m, au pas de 0,50 m environ, une au moins. Abside : panneaux plans dans un mur courbe, omis si leurs bords viennent à moins de 0,03 m du dehors. Plancher 0,05 m sous l'appui, planches de 0,04 m et 0,25 environ ; solives scellées de 0,15 m, poutres de 0,30 × 0,35 scellées de 0,25. Mouton de 0,22 baie, entre 0,10 et 0,22 m, pris de 0,10 m dans les jambages. Beffroi : bois de 0,2 baie, entre 0,08 et 0,20 m ; 0,06 m entre une cloche au repos et le bois voisin ; une cloche par baie d'une face, chapeau à 1,35 baie au-dessus de l'appui. Anses réduites à un tenon tourné, battant fixe. Verre 186, 205, 196 ; fer 62, 60, 60 ; bronze 134, 108, 58, sans image. Une cloche au repos ne touche rien ; sa volée n'est pas étudiée |
| RM-66 | Cotes des faîtières et arêtiers. Faîtière large de 0,30 m, 0,34 aux bords relevés, longs de 0,05 ; longueur ajustée au faîte, de 0,52 à 1,05 m ; joints de 0,015 m, et autant contre le mur et à la rive. Arêtier large de 0,20 m en haut et 0,26 en bas, recouvrant de 0,06 m en plan, le dernier coupé d'aplomb des deux égouts. Section pleine à six pans, demi-cercle aux pentes faibles, demi-ellipse au-delà pour que la crête passe l'arête de 0,35 demi-largeur ; pied enfoncé d'un huitième de demi-largeur dans les pans, dont l'image donne les tuiles sans relief |
| RM-67 | Chapeau rond de la tour, à seize pans, de 0,24 m de rayon : les quatre arêtiers se rencontrent au sommet, et leurs bouts y resteraient ouverts. Sans ornement : « Les épis de l'époque romane ne se sont pas conservés jusqu'à nos jours » (VLD V, ÉPI, p. 272). Faîtes et arêtes traités : nef, clocher-mur, quatre arêtes de la pyramide. Non traités, n'étant pas des arêtes saillantes : jonctions de la nef avec le clocher, du demi-cône avec le pignon ; facettes du demi-cône, qui est un cône |
| RM-68 | Verre translucide : opacité 0,4 (alpha 102 sur 255), sur la teinte de RM-63. Choisie à l'œil entre 0,25, 0,35 et 0,5, sur des vues de `maker` : la charpente et le jour se voient au travers, et le panneau reste visible. Un seul alpha par matière, sans réfraction ni reflet ; toutes les autres matières sont opaques |
| RM-75 | Sanctuaire carré : ses tuiles faîtières manquent si son faîte est à moins de 0,25 m de celui de la nef, dont le débord du toit le couvre |

## 5. Matières

### 5.1 Matière par type de face

Le constructeur de la pièce donne la matière ; aucune n'est déduite d'une normale. Matériaux du maillage, du GLB et du
MTL : `pierre_taillee`, `moellon`, `enduit`, `tuile`, `dallage`, `bois`, `verre`, `fer`, `bronze` (`MaterialColor` ; `MaterialPbr` avec les images, sauf les trois derniers, unis partout : `MatterHasImage`). Un modèle ne porte que les matériaux de ses faces.

| Pièce | Face | Matière | Vue |
|---|---|---|---|
| Sol | toutes | dallage | dessus et chant |
| Murs sud et nord | parement extérieur | moellon | dehors |
| | parement intérieur | enduit | nef |
| | dessus, pied, abouts | moellon | cachés (toit, dalle, pignons) |
| Toutes les baies | tableau, ébrasement, appui, baie de cloches | pierre taillée | dehors et dedans |
| Portail, passage de la tour | jambages, intrados, faces annulaires des ressauts | pierre taillée | dehors et dedans |
| Façade ouest | parement extérieur ; autour de la tour, le reste du pignon | moellon | dehors ; caché contre la tour |
| | revers, sans clocher ou avec tour | enduit | nef |
| | revers du clocher-mur, sous la couverture de la nef | enduit | nef |
| | revers du clocher-mur, au-dessus | moellon | dehors |
| | épaules et côtés du clocher-mur ; rampants | moellon | dehors ; rampants cachés sous le chaperon |
| Pignon est | parement côté nef, haut du pignon compris | enduit | nef |
| | parement est, anneau de 0,35 m autour de l'arc triomphal | enduit | abside, sur 0,25 m |
| | parement est, au-delà | moellon | dehors ; caché contre l'abside |
| | arc triomphal | pierre taillée | dedans |
| Mur de l'abside | parement extérieur / intérieur | moellon / enduit | dehors / abside |
| | lits et abouts | moellon | cachés |
| Couronnement | parement vertical, du mur au débord | moellon | dehors |
| | dessous du débord, égout, pan du cône | tuile | dehors |
| | cul-de-four | enduit | abside |
| | lit de pose, abouts contre le pignon | moellon | cachés |
| Contreforts, corniches, bandeaux, chaperon, encadrements, chaînes, colonnettes, impostes, archivoltes | toutes | pierre taillée | dehors |
| Linteau et tympan | toutes | pierre taillée | dehors, et nef ou porche |
| Toits de la nef et du clocher | toutes, dessous compris | tuile | dehors ; nef et tour pour le dessous |
| Tuiles faîtières, d'arêtier, chapeau de la tour | toutes | tuile | dehors ; dessous caché dans le toit |
| Murs de la tour | parements extérieur et intérieur, tranches | moellon | dehors ; porche et cloches |
| Charpente | toutes | bois | nef ; dehors pour les bouts des chevrons |
| Planches et traverses des vantaux ; plancher, beffroi, moutons | toutes | bois | dehors et dedans |
| Pentures, yeux et gonds ; barlotières, montants ; battants | toutes | fer | dehors et dedans |
| Vitrages | toutes | verre, translucide (RM-68) | dehors et dedans |
| Cloches | toutes | bronze | dehors |

### 5.2 Chaîne, et exception de géométrie

- `StraightWallMesh` et `ApseWallMesh` rendent le rôle de chaque face (`WallFace`) ; les terminaux de `roman` en font une
  matière, dans l'étiquette de la pièce (`RomanPiece`) ; `ApplyRomanMaterials` pose les matériaux sur le maillage
  assemblé, car le puits des grammaires ne recopie pas les ids. Forme du catalogue et `cgarchi-cli grammar` y passent.
- `maker` affiche par `meshDataCreased`, qui rend des groupes d'index et des matériaux ; exports OBJ, avec son MTL, et GLB
  par le maillage lui-même. Le STL n'a pas de matière.
- Géométrie : positions et faces de `materiaux = non` sont celles du modèle sans matières, au bit près. Avec matières, deux
  parements sont triangulés autrement, sans que le volume change : une face y irait de la nef au clocher, ou de l'arc au
  dehors, et n'aurait pas une seule matière. Revers du clocher-mur : 3 sommets et 6 faces de plus. Pignon est :
  `segments / 2 + 3` sommets, 102 faces de plus aux défauts.
- Une ligne de partage qui sort du contour du parement, ou en touche un bord ailleurs qu'à ses extrémités, est refusée.
  Le signe des aires des deux parties ne suffit pas : une ligne qui traverse le portail les laisse positives.

### 5.3 Coordonnées de texture et images

- Chaque constructeur rend, avec la matière, la surface où chaque face se développe (`UvMap`) ; `ApplyRomanUv` en tire les UV
  du maillage assemblé, si `materiaux = textures`. Géométrie, matières et ordre des faces sont ceux de `oui`.
- U va vers la droite et V vers le bas, vus de dehors de la pièce ; aucune face n'est en miroir.
- Étirement mesuré, plus petit et plus grand facteur sur chaque triangle [M], avant les encadrements et les chaînes, défauts de l'église / de la basilique, hors charpente
  (bois : développements plans, à l'échelle à 2 % près) :

| Surface | Part de l'aire | Étirement |
|---|---|---|
| Plans, cylindres, jambages | 90 % / 92 % | 1,000 à 1,003 / 1,000 à 1,017 |
| Appuis et cintres des baies | 7,7 % / 7,2 % | 0,79 à 1,35 |
| Demi-cône : pan, dessous, égout | 1,6 % / 0,7 % | 0,89 à 1,00 / 0,97 à 1,01 |
| Cul-de-four | 1,0 % / 0,6 % | 0,70 à 1,38 (0,693 à 32 segments) ; bornes 0,71 à 1,41 et aires exactes sur la sphère, non sur ses facettes |

- Bois : U suit le fil, que la grammaire donne à chaque pièce (`fil` de `roman.bois`, X par défaut) ; les bouts, faces
  que le fil traverse d'aplomb ou en biais, prennent le développement des autres plans.
- Images : six PNG à palette, 1 521 961 octets, dans la cible `cgarchi_romanesque_textures`. `cgarchi` n'en contient aucune :
  `maker`, `cgarchi-cli` et les tests les enregistrent (`UseRomanesqueTextures`). Un programme qui ne le fait pas, comme
  `sinaia`, obtient les UV et les couleurs unies.
- Verre, fer et bronze ont des UV et pas d'image : leur matériau est une couleur unie, comme en `oui`.
- GLB : PNG embarqués tels quels et `TEXCOORD_0`. OBJ : `cgmesh` n'y écrit pas d'image ; `maker` remplace alors les matières
  par leur couleur unie et la page le dit. Les `vt` sont écrits sans retourner V, comme pour tout export OBJ de `cgmesh`.

## 6. Réglages

| Forme | Grammaire | Bornes | Défaut |
|---|---|---|---|
| Width | `largeur` | 3 à 12 m | 6 |
| Length | `longueur` | 5 à 40 m | 14 |
| Wall height | `hauteur` | 3 à 14 m | 6 |
| Bays | `travees` | 1 à 10 | 4 |
| Wall thickness | `epaisseur` | 0,5 à 2 m | 0,9 |
| Roof slope | `pente` | 0,2 à 1,2 | 0,4 |
| Apse diameter | `abside` | 2 à 10 m | 4,5 |
| Apse height | `hauteurAbside` | 1,5 à 10 m | 3,6 |
| Apse windows | `fenetresAbside` | 0 à 3 | 3 |
| Window width | `fenetre` | 0,15 à 2 m | 0,5 |
| Window ratio | `elancement` | 1 à 4 | 2,4 |
| Window sill | `appui` | 0,5 à 12 m | 3 |
| Window splay | `ebrasement` | 1 à 2,5 | 1,7 |
| Facade window | `fenetreFacade` | `oui`, `non` | `oui` |
| Portal width | `portail` | 0,8 à 4 m | 1,5 |
| Portal orders | `ressauts` | 0 à 3 | 2 |
| Portal columns | `colonnettes` | `oui`, `non` ; imposte et archivoltes comprises ; sans effet si `ressauts` = 0 | `oui` |
| Tympanum | `tympan` | `oui` : linteau sur corbeaux ; `nu` : sans eux ; `non` ; omis sous 1,9 m de passage | `oui` |
| Door leaves | `vantaux` | `ouverts`, `fermes`, `non` ; ouverts, omis faute de place pour pivoter | `ouverts` |
| Glazing | `vitrages` | `oui`, `non` ; jamais aux baies de cloches | `oui` |
| Buttress projection | `saillie` | 0 : aucun, ou 0,01 à 1 m | 0,3 |
| Belfry | `clocher` | `mur`, `tour`, `aucun` | `mur` |
| Bell openings | `baies` | 1 à 3 | 2 |
| Bell opening width | `baie` | 0,3 à 2 m | 0,8 |
| Belfry width | `largeurClocher` | 0 à 12 m, 0 : déduite | 0 |
| Bells | `cloches` | `oui`, `non` ; plancher et beffroi de la tour compris ; sans effet si `clocher = aucun` | `oui` |
| Roof framing | `charpente` | `oui`, `non` | `oui` |
| Ridge tiles | `faitieres` | `oui`, `non` ; arêtiers et chapeau de la tour compris | `oui` |
| Cornices | `corniche` | `beauvaisine`, `modillons`, `non` ; chaperon compris ; l'abside ronde a toujours des modillons | `beauvaisine` |
| Sanctuary | `chevet` | `carre`, `rond` | `carre` |
| Sanctuary steps | `marches` | 0 à 3 | 2 |
| Spire | `fleche` | `pierre`, `batiere`, `pavillon` ; sans effet hors d'une tour | `pierre` |
| Corner buttresses | `contrefortsAngle` | `oui`, `non` ; sans effet si `saillie = 0` | `oui` |
| Gabled portal | `pignonPortail` | `oui`, `non` | `non` |
| String courses | `bandeaux` | `oui`, `non` | `oui` |
| Opening surrounds | `encadrements` | `oui`, `non` | `oui` |
| Quoins | `chaines` | `oui`, `non` | `oui` |
| Segments | `segments` | 32 à 512, au multiple de 8 supérieur | 96 |
| Materials | `materiaux` | `oui`, `non`, `textures` | `oui` ; la page s'ouvre sur `textures` |

Un réglage pour toutes les tuiles faîtières, comme pour la charpente : c'est la couverture elle-même, non un décor. Quatre pour le décor des murs, un par sujet : les sources séparent les corniches, générales avant le XIIIe s., des bandeaux ; le chaperon, qui
couvre un mur comme elles, suit les corniches ; encadrements et chaînes se rencontrent l'un sans l'autre. Deux pour le portail : les archivoltes n'ont de sens que portées par les colonnettes (RM-47) ;
le tympan, lui, abaisse le passage, et des écoles entières s'en passent (RM-50). Un seul pour les cloches et le plancher de la tour : les cloches pendent au beffroi, que le
plancher porte ; l'un sans l'autre laisserait des bois sans objet, ou des cloches sans appui.

Un réel non fini reprend son défaut, une valeur hors bornes est ramenée à la borne ; une saillie
entre 0 et 0,01 m est portée à 0,01 m par la forme (le curseur de la page avance de 5 mm) et refusée par la grammaire. Un refus vide le maillage ;
`LastError ()` en donne « catégorie (sujet) : message ».

## 7. Contrôles

Détails du Beauvaisis : `test/tu_cgarchi_romanesque_church_beauvaisis.cpp` (9 tests), dont dix-huit variantes jugées en entier : pièces fermées, aucune face coplanaire superposée, décor, portail, faîtières et baies.
Cotes lues sur le maillage : salle de 4,5 m et berceau, marches, corniche (saillie 0,21 m au plus, entraxe de 0,70 à 0,90), flèche de 0,9 côté sans tuile, bâtière, contreforts, corbeaux, pignon, clé `profondeur` de `roman.sol`.
Les suites qui suivent jugent la forme ronde (`test/romanesque_church_forms.h`) ; matières, UV, reliefs et 3MF jugent aussi les défauts ; le balayage tire toutes les options.

`test/tu_cgarchi_romanesque_wall.cpp` (9 tests), `test/tu_cgarchi_romanesque_church.cpp` (47 tests, dont le balayage en 4 parties),
`test/tu_cgarchi_romanesque_materials.cpp` (11 tests), `test/tu_cgarchi_romanesque_uv.cpp` (17 tests, église et basilique),
`cgarchi-cli/tests/check_romanesque_church_commands.py` (99 contrôles, hors CI) ; groupes de matériau de `maker` : `cgwasm/tools/material_groups.mjs`, appelé par `check_module.mjs`
(CI, job `maker-wasm`).

- Fermeture : chaque arête orientée portée une fois et son opposée une fois ; volume positif ; aucun triangle de hauteur
  inférieure à 0,01 mm (0,001 mm dans le balayage, sur ses tirages seulement : voir § 8) ; le contrôle est vu en échec sur des pièces cassées.
- Volume analytique des murs droits percés ; volume exact du mur d'abside sans fenêtre, encadré avec fenêtres.
- Cotes par défaut et effet de chacun des 39 réglages, mesurés sur les sommets.
- Tour de la largeur exacte de la façade : tous les couples largeur et épaisseur au dixième de mètre ; limites exactes
  de l'abside et du clocher-mur, valeurs presque nulles, saillies de tous les pas du curseur.
- Symétrie nord-sud, murs au contact du dessous du toit sans le traverser, faces coplanaires superposées.
- Un refus par contrainte de la grammaire (29), sujet et motif compris.
- Balayage, en 4 parties indépendantes : bornes de chaque réglage pour les trois clochers, puis 1 500 tirages à graine fixe ; 436 maillages, dont 338
  avec charpente, 434 avec décor, 353 avec des encadrements, 306 avec des colonnettes et 314 avec un tympan, tous fermés, 1 184 refus, tous des contraintes de la grammaire [M].
- Charpente : cotes, contacts et comptes par défaut ; maçonnerie et toit identiques avec et sans elle ; aucun bois à plus de 3 cm
  dans la tuile, sous les entraits, hors des murs (bouts des chevrons exceptés) ni dans une baie, par des points sur chaque face, sur
  26 jeux de réglages et tout le balayage. Chaque bois touche un mur ou un autre bois à ses deux bouts, et reste à 0,10 m des baies.
  Refus dus à la charpente : le modèle, dérivé sans ces contraintes, a bien un bois à moins de 0,10 m d'une baie, sur 2 400 tirages, les trois quarts
  serrés autour des limites. Ce contrôle est vu en échec sur des bois relevés, abaissés, allongés ou amenés
  dans les fenêtres. `charpente = non` : GLB identiques à l'octet à ceux d'avant la charpente, 15 réglages [M].
- Décor (`test/romanesque_decor_checks.h`), 24 jeux de réglages et tout le balayage, par des points sur chaque face : dos de chaque
  pièce à 1 mm au plus de la maçonnerie ; rien dans la tuile, toit de l'abside compris, le bois, le mur, le solin ni une autre pièce du décor ; aucune baie masquée. Vu en
  échec sur un décor relevé, abaissé, écarté, enfoncé ou doublé. Cotes et comptes par défaut ; pièces omises faute de place ; les autres
  pièces ne changent pas, contreforts exceptés. Un refus du balayage a lieu aussi sans décor. `corniche = non` et `bandeaux = non` : GLB
  identiques à l'octet à ceux d'avant le décor, 15 réglages [M].
- Encadrements et chaînes : mêmes contrôles, le dos de chaque pierre, ou les deux dos d'une équerre, jugé en entier. Rayons normaux au
  mur à travers chaque baie, retrouvée sur le maillage des murs : 325 par baie, jusqu'à 4 mm des bords, tous libres, sur 24 jeux de réglages et tout
  le balayage ; un tirage admis sur trois y est repris sans contrefort, avec les chaînes de la nef. Cotes, comptes, alternance des
  queues, pièces omises. Portail : 1 525 rayons devant son ouverture au nu extérieur, ressauts compris, et 325 à travers son passage, sur les mêmes
  réglages et 120 tirages de nefs et de tours étroites à grand portail (86 maillages) [M]. `encadrements = non` et `chaines = non` : GLB identiques à l'octet à ceux d'avant, 20 réglages de l'église et 18 de la basilique,
  corniches et bandeaux compris [M].
- Portail (`PortalFaultsOf`, `LookThroughBays`), 156 tirages serrés (largeurs de 0,8 à 4 m, 0 à 3 ressauts, murs au plus mince, façades basses, trois
  clochers) et tout le balayage : chaque pièce porte sur la précédente, son dos touche le mur, le linteau y entre par ses bouts et le tympan par son
  bord ; aucune n'entre dans le mur, une autre pièce, un bois ni la tuile. Passage : sous le linteau, tous les rayons passent ; au-dessus, tous sont
  arrêtés ; linteau présent si, et seulement si, il laisse 1,9 m. Cotes pour chaque nombre de ressauts et chaque clocher ; indépendance des deux
  réglages. Vu en échec sur des pièces décalées, un linteau baissé, un tympan ôté. `colonnettes = non` et `tympan = non` : GLB identiques à
  l'octet à ceux d'avant, 27 réglages de l'église, et 9 de la basilique, qui n'a pas ces réglages [M]. Triangles des bouts, symétriques du nord au
  sud ; plus petite hauteur : tympan 94 mm, imposte 7,1, de un à trois ressauts, archivolte 6,0 ; tympan à `segments` = 512, 5,9 mm ; à `segments` = 96
  et `portail` = 1,312, 2,1 mm, sa première facette n'ayant que 2,3 mm [M].
- Vantaux, vitrages, cloches (`test/romanesque_fitting_checks.h`, `romanesque_fitting_measures.h`) : ils n'ajoutent que leurs pièces, et tous les contrôles précédents
  jugent le reste du modèle, au bit près celui de `non`. Eux-mêmes, par des points sur chaque face, sur tout le balayage et 180 tirages serrés (portail de 0,8 à 4 m, 0 à 3 ressauts, murs
  minces, une à trois baies, tours étroites, petites fenêtres) : ni dans le mur, hors des scellements, ni dans une autre pièce, hors des prises ; chaque pièce tient à une autre ou
  au mur ; bords du verre et bouts des barres cachés dans la pierre ; 3 cm libres autour de chaque cloche. Cotes du registre mesurées sur le maillage, pour les trois poses des vantaux, droits et cintrés, à trois largeurs de
  portail, les fenêtres larges et étroites, les trois clochers. `LookThroughBays` distingue ce que chaque rayon rencontre : une fenêtre vitrée doit être libre de toute autre pièce et close par
  le verre ou ses barres sur tous ses rayons ; des vantaux fermés arrêtent tout rayon hors de leurs jeux de pose, à 1 mm de chaque bord de planche compris ; ouverts, aucun rayon du passage ne les rencontre ; une cloche ne bouche qu'une part de sa baie. Vu en échec sur 26
  pièces déplacées ou manquantes. Place des vantaux ouverts, dans le balayage et ces tirages : les sommets du vantail fermé tournent autour de son gond, et sont cherchés dans le
  maillage ; une pose rendue tourne à 0,04 m au moins de tout, une pose écartée rencontre quelque chose à moins de 0,07 m. Vitrage de l'abside omis : ses barres seraient à moins de
  0,05 m du dehors. Profil de la cloche, sommet par sommet. Plancher de la tour, poutres comprises, au-dessus des passages et des vantaux. Les trois réglages à `non` : GLB identiques à l'octet à ceux d'avant, 73 réglages de l'église et de la basilique [M].
- Tuiles faîtières (`test/romanesque_ridge_checks.h`), 40 jeux de réglages extrêmes (pentes de 0,2 à 1,2, nef de 5 et 40 m, tours et clochers-murs étroits et larges, avec et sans
  pierre) et tout le balayage. Les arêtes saillantes des toits sont cherchées sur leur maillage, non dans la grammaire : une avec `aucun`, deux avec `mur`, cinq avec `tour` ; aucune n'est à nu
  sur plus de 2,6 cm. Par des points sur chaque face : dessous des tuiles dans les pans ; aucune dans un mur, une pierre ou un bois, ni à moins de 5 cm sous eux ; aucune dans une autre, hors du recouvrement
  des arêtiers ; bouts hauts des arêtiers couverts ; 3 cm au moins au-dessus de l'arête. Cotes de RM-64 à RM-67 mesurées à trois pentes ; mêmes autres pièces, au bit près, avec et sans elles. Vu en échec sur des
  tuiles relevées, abaissées, écartées, glissées, doublées, et sans chapeau. `faitieres = non` : GLB identiques à l'octet à ceux d'avant, 18 réglages [M].
- Matières, trois clochers et six jeux de réglages : une matière par face, chacune sur plus de 1 m² ; par un rayon vertical
  depuis des points espacés de 0,3 m au plus, aucun enduit visible dehors ou sous le ciel, aucun moellon visible dans la nef
  ni l'abside ; limite entre enduit et moellon d'un même plan toujours cachée ; au
  pignon est, 99 mm au moins entre cette limite et le cul-de-four maillé, 0,10 m sous le dessus du toit de l'abside ; symétrie nord-sud ; pièces inchangées
  hors des deux parements partagés ; ids gardés par la fusion, la copie à arêtes vives et le GLB.
- UV, cinq réglages de l'église et trois de la basilique : une par coin, finie ; étirement borné et sens direct sur chaque
  triangle ; V = −z et U commun sur les faces verticales ; V dans la pente des quatre types de toit, et le long des faîtières et des arêtiers, l'axe d'un couvrant sur leur crête ; raccord du demi-cône ;
  cintres sans rupture d'une naissance à l'autre ; aucune UV en `oui` et `non` ; GLB à six images ; fil du bois dans la longueur de chaque pièce. `oui` et `non` donnent les mêmes GLB qu'avant, à l'octet, sur 12 réglages.
- Images : `tools/make_romanesque_textures.py --check` (hors CI) contrôle format, raccord, uniformité, teinte, poids et
  déterminisme, et soumet à chacun une image fautive ; pour le raccord, douze rognages par matière et par sens, refusés sauf au
  plus un en hauteur, qui tombe dans l'axe d'un joint d'assise.

## 8. Limites

- Détails du Beauvaisis : tour sans contreforts ; flèche pleine, sans lits ni baies ; corniche beauvaisine aux seuls murs droits, à corbeaux sans sculpture ; arcature omise, modillons à sa place, dans une travée trop courte ;
  pignon du portail en dalle, sans couverture propre. La fenêtre de façade passe toujours au-dessus du pignon : elle est refusée si le pignon de la nef est trop bas, jamais trop basse.
- Sous un toit raide, l'égout de la nef descend devant le cintre de ses fenêtres, à 0,40 m du mur, sans que la grammaire le refuse (forme ronde comprise).

- Les pièces ne sont pas fusionnées : l'union n'est pas un volume unique, ce qu'un logiciel d'impression doit faire.
- Le mur de l'abside et le couronnement n'ont pas les mêmes facettes au droit des fenêtres : à leur joint, l'écart
  est d'une flèche de facette au plus (rayon 3,15 m : 1,7 mm à 96 segments, 15 mm à 32).
- Hors des tirages du balayage, un triangle de 0,2 à 0,7 µm de haut peut subsister dans la face cachée du couronnement,
  contre le mur de l'abside ou le pignon est : 2 cas sur 44 110 maillages d'une relecture [relecteur, non reproduit
  ici]. Le volume reste fermé.
- Charpente : assemblages non dessinés, ni contreventement ni sablière ; équarrissages fixes, sans calcul de résistance. L'abside, le
  clocher-mur et la tour n'en ont pas.
- Épaisseur des murs : selon VLD III, p. 4 [T], ce système sous un comble peu incliné « exige des murs d'une grande épaisseur »,
  1,10 m pour 7,60 m de portée, pour que la rencontre des arbalétriers et de l'entrait ne porte pas à faux. Le modèle admet des
  murs dès 0,50 m (0,90 m pour 6 m aux défauts) et coupe l'arbalétrier dans le mur, à 0,27 m du nu.
- Vantaux : ni bracons, ni serrure, ni barre, ni feuillure dans la pierre ; pentures droites, sans volutes. Ouverts, omis si rien ne les laisse tourner. D'équerre, ils
  avancent un peu dans l'alignement du passage ; sous 2,45 m de portail, ils ne s'ouvrent pas ensemble (RM-58). La porte entre la tour et la nef n'en a pas.
- Verre translucide dans `maker`, qui n'en dessine que les faces avant : un panneau est un volume fermé, qui se teinterait deux fois. Le GLB le donne en `BLEND`, à deux faces : un lecteur qui dessine les deux le montre plus dense, 0,64 au lieu de 0,4. `sinaia` ne mélange pas et le montre opaque.
  Ni plombs ni verres séparés ; ni claires-voies de pierre, que les sources donnent aux fenêtres les plus anciennes (RM-59). Panneaux plans à l'abside.
- Cloches : volée non étudiée ; ni cordes, ni ferrures du mouton, ni trappe ni échelle dans le plancher. La pyramide de la tour est pleine.
- Le plein minimal de 0,10 m est géométrique : un réglage admis n'est pas forcément constructible ni vraisemblable.
- La pente vaut pour tous les toits ; au-dessus de 0,49 elle sort du domaine de la tuile creuse de R.
- `baies`, `baie` et `largeurClocher` sont sans effet si `clocher = aucun`.
- Cintres : l'image se rompt à la naissance de l'un des deux jambages. Baies de l'abside : sur l'arête vive entre deux bandes
  d'ébrasement différent, décalage de 9 mm au plus, le mur étant courbe. Demi-cône : aux noues, les tuiles se raccordent par leur
  dessin, non par leur teinte, tirée par tuile : le changement de couleur suit la ligne de pente.
- Textures : couleur de base seule, sans relief. Les assises ne s'arrêtent pas aux angles ni aux baies : une pierre peut être
  coupée par une arête, aux contreforts et aux jambages. Sur une pierre d'encadrement ou de chaîne, l'image garde ses propres joints, en plus des joints réels. Rangs de tuiles coupés à l'égout ;
  rives et égouts montrent la même image. Répétition visible de loin sur un grand mur.
- Tuiles faîtières : sans les boutons que VLD V leur donne souvent (RM-64), ni oreillons aux arêtiers (RM-65) ; pleines ; le mortier des joints n'est pas construit. Elles portent l'image
  des tuiles du toit, dont les canaux, plus petits qu'elles, se voient de près sur leur dos. Pas de solin contre le clocher-mur ni la tour. Pente forte : la tuile se cintre en ellipse pour couvrir l'arête.
- Décor : modillons tous semblables, sans sculpture ; bandeaux droits, sans larmier ni archivolte ; ni corniche ni bandeau sur le pignon est,
  ni corniche à la tour. La tablette s'arrête au nu des pignons. Cotes fixes, quelle que soit la taille de l'édifice.
- Portail : fût de même diamètre quelle que soit la hauteur, donc très élancé sous un grand passage (RM-51) ; ni corbeaux, ni gâble, ni
  sculpture ; les deux archivoltes ont le même profil. Fûts à 16 pans, archivoltes aux facettes du cintre. L'image garde ses joints : sur un fût, que la source
  dit monolithe, elle dessine des assises ; sur la corbeille d'un chapiteau, elle s'étire de 0,67 à 1,39 fois [M], et se rompt derrière le fût.
- Encadrements : pas autour du portail, l'arc triomphal ne montrant sa pierre que par son intrados ; rien dedans ; claveaux même aux baies étroites, où
  VLD V donne une seule pierre (RM-41). La pierre du tableau et celle de l'encadrement sont deux pièces : un joint ne se prolonge pas dans
  l'épaisseur. Relief de 0,02 m contre l'affleurement des sources (RM-43) : à petite échelle d'impression, il peut disparaître.
- Chaînes : aucune sur la nef aux défauts, les contreforts tenant ses angles. Sur les côtés d'un clocher-mur, les deux longues queues sont à la même
  assise, l'épaisseur ne laissant pas la place d'une alternance complète. Avec `saillie = 0`, celles de l'est raccourcissent près d'une abside large,
  puis manquent, celles de l'ouest restant : longue queue de 0,40 m aux défauts, de 0,15 m à `abside` = 5, aucune chaîne à 5,1 [M].
- Le dessous des toits est en tuile, sans voliges. Sans décor, la tranche du mur sous l'égout de l'abside et les
  rampants du clocher-mur restent en moellon nu.
- `meshData` (`cgwasm`) donne une couleur par sommet : elle bave là où deux matières partagent un sommet ; lire les matières
  par `meshDataCreased`.
- Exactitude sous GCC (contraction FMA) : les tests comparent à tolérance ; non lancés sous GCC [H].

## 9. À reporter dans debt_cgarchi.md

À numéroter à la suite des entrées du registre de dette :

- conventions RM-5 à RM-15, RM-18 à RM-26, RM-29 à RM-34, RM-39, RM-40, RM-43, RM-46, RM-54, RM-57, RM-58, RM-63, RM-66 à RM-68 et RM-75 sans source, RM-69 à RM-74 en partie, RM-36, RM-44, RM-45 et RM-51 à RM-53 en partie : à confronter à un relevé d'église rurale romane ;
- rapport des baies de cloches (RM-4a) repris de clochers rhénans, faute de mesure d'un clocher-mur ;
- joint du mur d'abside et du couronnement à facettes différentes (§ 8) ;
- `check_romanesque_church_commands.py` n'est lancé par aucun job de la CI, comme les autres `check_*.py` ;
- charpente sans assemblages ni contreventement, équarrissages et épaisseur des murs indépendants de la portée (§ 8) ;
- verre sans plombs, opaque dans `sinaia` ; vantaux sans bracons ni feuillure ; volée des cloches non étudiée (§ 8) ;
- matières : couleurs par sommet de `meshData`
  inexactes pour l'église ;
- tuiles faîtières sans boutons, sans mortier et sans image propre (§ 8) ;
- textures : relief (carte de normales), joints accordés aux pierres à faire (§ 8) ; côté des carreaux écrit deux fois, dans le
  script et dans `romanesque_materials.cpp`, sans contrôle croisé ;
- export OBJ de `cgmesh` : `vt` écrits sans retourner V, alors que l'import le retourne ;
- `maker`, reliefs d'image : texture déclarée `SRGBColorSpace` dans un rendu sans gestion des couleurs, donc sans doute trop
  sombre [H, non mesuré] ;
- `make_romanesque_textures.py --check` n'est lancé par aucun job de la CI.

## 10. Journal

- **2026-12-27** — Première version : mur percé, nef, abside, clochers, catalogue, CLI, page. Choix du plan retenus :
  clocher-mur par défaut, intérieur complet, toit de tuiles peu pentu, dimensions du plan. 22 réglages au lieu des 15
  environ prévus.
- **2026-12-27** — Trouvé par le balayage : `fenetreFacade = non` échouait en catégorie `evaluation`, une liste de
  points vide n'étant pas admise par le langage. Le terminal `roman.mur` a reçu `nombreFenetres`.
- **2026-12-27** — Mutations volontaires, sources restaurées et comparées à l'octet : 13 essayées, 11 rouges au premier
  passage. Deux survivaient (jambages de l'abside sans arc sinus ; distance minimale entre deux baies ignorée) : test
  `an_apse_window_keeps_its_width_on_both_faces` et cas à 0,05 mm ajoutés, puis les deux rouges. Les autres : sens des
  triangles, appui intérieur, réel non fini, mur nord décalé, toit dans le clocher-mur, mur traversant le toit,
  contrefort dans le mur, deux contraintes desserrées, fenêtre de façade toujours percée, défaut changé.
- **2026-12-27** — Relecture. Tour aussi large que la façade : l'arrondi décidait du refus ou d'une dalle à triangles nuls ;
  tolérance `affleurement`, commune à la grammaire et à `roman.sol`. La même fragilité touchait les limites exactes des
  autres contraintes (vue sur l'abside ou le clocher-mur) : tolérance `arrondi` sur chacune. Saillie presque nulle : minimum de
  0,01 m. Tests vus rouges avant correction. RM-4 citait les fig. 1-2 pour le rapport des fenêtres : il passe en RM-9,
  comme choix.
- **2026-12-27** — Matières. Répartition fixée par la demande ; ébrasement en pierre taillée (RM-16) et intérieur de
  la tour en moellon (RM-18) décidés ici. Géométrie comparée à celle de `4e83614` par les deux modules `maker.wasm`, trois
  clochers et deux jeux de réglages : `materiaux = non` identique au bit près ; avec matières, seuls changent les triangles des
  plans du revers du clocher-mur et du parement du pignon est, avec les bords qui les touchent [M].
- **2026-12-27** — Mutations volontaires des matières : 15 essayées, 14 rouges au premier passage. La survivante, une coupe du
  revers 5 cm au-dessus du toit, passait entre les points de l'échantillon : test
  `plaster_meets_rubble_in_a_plane_only_where_it_is_hidden` ajouté, puis rouge.
- **2026-12-27** — Relecture des matières. Ligne de partage contrôlée contre le contour (`RequireWithin`) : un mur de 20 m³ en
  rendait 20,667. Écart du pignon est au cul-de-four : 2,0 mm à `abside = 10`, `segments = 32` ; cintre passé de
  `segments / 4` à `segments / 2`, d'où 48 faces de plus aux défauts. `nombreHorsToit` différent de 0 et du nombre de points
  refusé. Tests vus rouges avant chaque correction ; `material_groups.mjs` vu rouge sur quatre mutations de `groupByMaterial`.
- **2026-12-28** — Textures, église et basilique : troisième valeur de `materiaux`, UV par pièce, cinq images. Vu sur les captures de
  `maker` : images trop sombres, le rendu d'o3dv n'ayant pas de gestion des couleurs ; texels désormais pris tels quels. Le premier
  contrôle de raccord des images acceptait une image rognée d'un demi-rang : il compare maintenant le bord à ses lignes voisines.
- **2026-12-28** — Mutations volontaires des textures, sources restaurées : 11 essayées, 11 rouges (plans, cylindres, cintres, joues,
  appuis, cul-de-four, demi-cône, pool d'UV). Cinq prévues, non lancées faute de place sur le disque : développement des jambages
  ébrasés, UV posées en `oui`, normale de la pyramide, image manquante ou illisible admise.
- **2026-12-28** — Relecture des textures. U changeait de signe à la clé des cintres, d'où une couture au milieu des intrados :
  cintre déroulé d'un seul tenant. Le contrôle des assises classait les faces d'après leur propre V, donc ne pouvait échouer sur
  un jambage décalé : classement par la matière et la forme. Le contrôle de raccord des images acceptait la plupart des
  rognages de la pierre taillée : médiane des écarts lissés. Export OBJ d'un graphe : matières blanches, sans perte déclarée ;
  même mise en couleur unie que l'export d'une forme, et copie du maillage seulement s'il y a une image.
  Dix-neuf mutations des textures vues rouges.
- **2026-12-28** — Charpente, église et basilique : réglage `charpente`, terminal `roman.bois`, matière `bois`. Murs et toits
  inchangés : la charpente se loge sous la tuile. Le fil est une donnée de la grammaire : la plus longue arête ne le donne pas pour
  une chantignole, plus haute que large. Six
  mutations volontaires, sources restaurées et comparées par sha256 : pannes qui dépassent des pignons, joues d'arbalétrier et
  d'entrait dans un même plan, deux contraintes neutralisées, image non décalée, faîtage raccourci. La dernière survivait dans la
  basilique : contrôle des deux bouts des pièces longues ajouté, puis rouge.
- **2026-12-28** — Relecture de la charpente. Le portail et la fenêtre de façade étaient jugés sur leur rectangle, ressauts compris :
  `portail = 3` sans fenêtre était refusé à 0,6 m des bois. Écart au cintre réel, pour toutes les contraintes de la charpente ;
  dans la basilique, C22 refusait aussi sans tailloir, ou avec un tailloir au-dessus de l'entrait. Pannes parallèles : même image,
  le décalage ignorait leur place dans la section. Bouts des chevrons au-delà d'une pente de 1 : pris pour des faces de long. Sept
  mutations volontaires, toutes rouges ; un faîtage sans appui passait d'abord, les chevrons qu'il porte comptant comme appuis.
- **2026-12-29** — Décor de pierre, église et basilique : réglages `corniche` et `bandeaux`, terminaux `roman.moulure`,
  `roman.corbeau` et `roman.anneau`. Les deux derniers suivent la courbe de l'abside ; le premier existe parce que `roman.prisme` est
  d'axe X et sans onglet, alors que les bandeaux tournent aux angles. Trouvé par les contrôles : tablette de 0,28 m dépassée par les
  contreforts de 0,30 m (portée à 0,31) ; anneaux posés au contact du mur de l'abside décollés de ses facettes quand elles sont peu nombreuses
  (52 maillages du balayage de l'église et 18 de celui de la basilique), d'où leur prise de 0,05 m.
- **2026-12-29** — Mutations volontaires du décor, sources restaurées et comparées par sha256 : 19 essayées, 18 rouges au premier
  passage (modillons, tablette ou bandeau devant les baies, tablette dans les chevrons, chaperon enfoncé, modillon décollé, bandeau
  dans l'abside, le portail ou le solin, matière, sens des onglets et des sections, UV du biseau, réglages non transmis…). La
  survivante, les onglets des contreforts oubliés des deux côtés, laissait une encoche aux arêtes : cotes des bandeaux de contrefort
  ajoutées dans les deux suites, puis rouge dans chacune.
- **2026-12-29** — Relecture du décor. Bandeau du mur est de la basilique dans la tuile de l'abside, que le contrôle ne cherchait que
  pour les pièces courbes : contrôle étendu à toutes, solin compris, vu rouge sur trois réglages, puis grammaire corrigée. Bandeaux qui
  disparaissaient avec la corniche, les contreforts étant alors plus bas : trois tracés (RM-40). Cotes de corniche ramenées à la seule
  figure à l'échelle, avant → après : épaisseur 0,14 → 0,20 ; modillon 0,25 × 0,21 → 0,32 × 0,27 ; pas 0,38 → 0,60 ; saillie de
  tablette inchangée, bornée par le toit. RM-38 disait à tort le chaperon contraire à VLD III. Balayages partagés en tests indépendants, mêmes tirages et mêmes totaux.
- **2026-12-29** — Mutations volontaires de cette reprise, sources restaurées et comparées par sha256 : 12 essayées, 9 rouges au premier
  passage. Les trois survivantes : onglet de l'angle quand le bandeau s'arrête contre les contreforts, cote ajoutée ; détecteur privé
  du toit de l'abside, ou du solin, les décors déplacés des contrôles négatifs tombant aussi dans d'autres pièces : déplacements
  réécrits pour ne toucher que la pièce visée. Toutes rouges ensuite.
- **2026-12-29** — Encadrements des baies et chaînes d'angle, église et basilique : réglages `encadrements` et `chaines`, terminaux
  `roman.claveau`, `roman.piedroit` et `roman.harpe`. Le premier suit les facettes du cintre, les deux premiers la courbe de l'abside, ce que
  `roman.prisme` ne fait pas. Première règle de la basilique abandonnée : une taille par étage, murs latéraux et de bout ensemble ; sous une
  corniche, elle ôtait aussi les encadrements de la façade.
- **2026-12-29** — Mutations volontaires des encadrements et des chaînes, sources restaurées et comparées par sha256 : 29 essayées, 24 rouges
  au premier passage (pierres dans le jour, corniche, contrefort, tuile, bandeau, tour, prise, matière, UV, sens des faces, réglages non transmis,
  détecteurs neutralisés…). Deux survivantes montraient des bornes sans effet, le rampant du clocher-mur et ceux des murs de bout de la basilique, que
  d'autres règles rendent toujours assez lointains : bornes retirées, GLB inchangés. Les trois autres, rampants de la façade, fenêtres voisines de l'abside
  et alternance des queues : cas ajoutés, puis rouges, ainsi que trois mutations nouvelles (trumeau, pyramide de la tour, portail et abside aux
  murs de bout).
- **2026-12-29** — Relecture des encadrements et des chaînes. Basilique : les chaînes de la façade passaient devant un portail large et haut,
  que les rayons ne regardaient pas. Portail ajouté au contrôle, vu rouge sur ce réglage (`portail` 3,8, `largeur` 4), puis chaînes bornées à 0,05 m de lui
  (RB-31). L'église les bornait déjà. `roman.claveau` refuse un extrados qui coupe le jour et une pierre qui déborde du cylindre de l'abside. RM-42 :
  Choisy ne parle pas d'un mur de moellon ; pages d'Ainay et de Châteauneuf rectifiées. Neuf mutations nouvelles
  (portail ignoré dans chaque grammaire, ou à jeu nul, refus retirés, contrôle du portail neutralisé) : huit rouges au premier passage ; la dernière,
  chaînes raccourcies même par un portail plus bas que les solins, après l'ajout de deux cas de part et d'autre de leur dessus.
- **2026-12-29** — Portail : réglages `colonnettes` et `tympan`, terminaux `roman.tournee`, `roman.chapiteau`, `roman.assise`,
  `roman.archivolte`, `roman.linteau` et `roman.tympan`. L'ouverture du mur ne change pas ; tout s'y ajoute. Imposte d'un seul tenant par côté :
  des tailloirs séparés, tous en saillie, se recouvriraient dans un même plan. Trouvé par les contrôles : lit d'attente du chapiteau triangulé
  en éventail le long de ses côtés, donc à triangles nuls ; triangles presque nuls de l'imposte, dont les angles rentrants sont alignés à 45 degrés. `LookThroughBays` sépare maintenant les rayons du dessous et du dessus du linteau.
- **2026-12-29** — Mutations volontaires du portail, sources restaurées et comparées par sha256 : 38 essayées, 37 rouges (passage, appuis, prises,
  cotes, matière, réglages, UV, refus, détecteurs neutralisés). La survivante, la première oreille venue au lieu de la plus haute, montrait un
  choix qu'aucun contrôle ne jugeait ; entrée suivante.
- **2026-12-29** — Relecture du portail. L'oreille la plus haute, prise pour une marge contre les triangles étroits, les créait : plus petite hauteur de 6,8 mm
  au tympan par défaut, contre 94 pour la première oreille venue, et de 0,077 mm à `segments` = 512. Remplacée par un éventail du milieu
  pour le linteau et le tympan, et, pour les autres contours, par la triangulation dont le plus petit triangle est le plus haut, bornée à 256 sommets ; hauteurs
  et symétrie contrôlées. `roman.assise` refuse des contours aux arêtes non parallèles, qui donnaient un solide vrillé. Contrôles : les rayons devant la
  façade ignoraient les socles avec l'imposte, et les cotes de la base, de l'astragale, du dé, du biseau, du linteau et du tympan n'étaient pas toutes
  mesurées. Citations de RM-47 et RM-49 reprises sur les pages : le boudin ne date plus le portail du seul XIIe s.
- **2026-12-29** — Mutations volontaires de cette reprise, sources restaurées et comparées par sha256 : 25 essayées, 25 rouges, dont l'ancienne triangulation,
  un socle avancé de 4 cm ou reculé de 3 cm, une assise vrillée et neuf cotes changées. `OverlapArea` écarte d'abord les triangles aux boîtes
  éloignées, avec une marge de 1 mm : sans marge, deux faces confondues à un arrondi près ne se voyaient plus, ce qu'un contrôle négatif de la
  basilique a montré.
- **2026-12-29** — Vantaux, vitrages, cloches : réglages `vantaux`, `vitrages` et `cloches`, matières `verre`, `fer` et `bronze`, terminal `roman.panneau` (plaque droite, coupée au
  besoin par un cintre, contre un mur droit ou dans une baie de l'abside) ; cloches et yeux des pentures par `roman.tournee`, bois du plancher et du beffroi par `roman.bois`. Trouvé par les
  contrôles : gond scellé de 0,12 m qui perçait le dernier ressaut d'un mur mince ; bouts des traverses cintrées dans le plan du haut des planches ; montant enfoncé de 5 mm
  dans le verre. Contrôles du reste du modèle repris sans ces pièces, qui ont les leurs. Durées, 5 shards : balayage de l'église, de 14 à 20 s par quart à 19 à 27 s ; de la basilique, de
  10 à 24 s par partie à 11 à 28 s ; 180 tirages serrés, 11 s [M]. Le surcoût vient des points de chaque pièce nouvelle et des rayons qui la distinguent.
- **2026-12-29** — Mutations volontaires de ces pièces, sources restaurées et comparées par sha256 : 26 essayées, 24 rouges au premier passage. Survivaient la teinte du verre et la règle
  qui écarte les vantaux des piles de la basilique ; un contrôle ajouté pour chacune, rouge, puis vert sur les sources restaurées.
- **2026-12-29** — Reprise après relecture. Joints des planches fermés par une languette : le jour y passait sur 2 mm. Place des vantaux jugée sur toute leur course, et non à l'arrivée : l'un
  heurtait un entrait en tournant, un autre un tailloir, et d'autres étaient omis sans raison près d'une pile sans tailloir. Les contrôles recopiaient la règle : ils font maintenant tourner le
  vantail dans le maillage, et toute pose écartée doit y trouver son obstacle. De même pour les vitrages de l'abside, le profil des cloches et la hauteur sous le plancher de la tour.
  Citations de RM-56, RM-59 et RM-61 relues sur les pages : Thaon est une hypothèse, et les vantaux doubles de VLD IX n'ont pas de pentures. Verre : l'export GLB écrit bien l'alpha.
  Durées, 5 shards : balayage de l'église, 21 à 25 s par quart ; de la basilique, 11 à 25 s par partie ; tirages serrés, 19 s [M].
- **2026-12-29** — Mutations volontaires de cette reprise, sources restaurées et comparées par sha256 : 22 essayées, 19 rouges au premier passage. Survivaient, à la basilique, la règle du dosseret
  et 0,75 m de hauteur libre en trop, et la fusion des sommets à moins de 2 mm d'un panneau ; un cas ajouté pour chacune, rouge, puis vert sur les sources restaurées.
- **2026-12-29** — Tuiles faîtières et d'arêtier : réglage `faitieres` et terminal `roman.faitiere`, section demi-ronde dilatée le long d'une arête donnée, coupée au besoin d'aplomb des deux égouts ; chapeau de la tour
  par `roman.tournee`. Demandées à recouvrement, posées bout à bout : c'est ce que VLD V dit de l'époque romane (RM-64). Contrefiches des demi-fermes de la basilique (RB-35), dans `charpente`. À 1,2 de pente,
  un demi-cercle laisserait l'arête à nu, d'où la demi-ellipse. Trouvé par les contrôles : premier profil du chapeau, trop conique, qui étirait l'image 2,55 fois, ramené sous 1,4. Une contrefiche ne compte pas comme
  appui de l'arbalétrier qu'elle soulage, qui garde les siens. Balayages, mêmes maillages et mêmes refus. Durées, 5 shards : balayage de l'église, 22 à 29 s par quart ; de la basilique, 12 à 28 s par partie.
  À charge égale, tuiles et contrôles nouveaux y ajoutent 3 à 6 s par partie, soit 9 à 17 % [M].
- **2026-12-29** — Mutations volontaires de ces pièces, sources restaurées et comparées par sha256 : 24 essayées, 22 rouges au premier passage. Survivaient un chapeau abaissé de 8 cm et une contrefiche sans
  prise dans l'arbalétrier ; la hauteur du bord du chapeau et la profondeur des bouts sont depuis mesurées : rouges, puis vertes sur les sources restaurées.
- **2026-12-29** — Relecture de ces pièces, modèles inchangés. Pages et portée de VLD IX, TUILE, et V, ÉPI, et de Choisy II rectifiées (RM-64, RM-65, RM-67) ; longueur des faîtières de 0,52 à 1,05 m (RM-66).
  Trois mutations de la basilique survivaient : largeur du corps, longueur du bord relevé, course minimale de la contrefiche. Les deux premières sont mesurées par un contrôle commun aux deux édifices, la troisième
  par un cas où elle joue : rouges, puis vertes sur les sources restaurées.
- **2026-12-30** — Verre translucide (RM-68) : alpha dans la table des matières, transmis par `DescribeMaterial`, mélangé par la vue des pages et par celle du graphe. GLB vitrés : seuls l'`alphaMode` et l'alpha du verre changent ; les autres sont identiques à l'octet [M]. Le MTL d'un OBJ donne `d 0.4` au verre et `d 1` aux autres matières [M]. Quatre mutations volontaires, quatre rouges ; une cinquième, `d` toujours à 1 dans le MTL, rouge aussi.
- **2027-01-01** — Détails du Beauvaisis (lot R1b du plan `regional_churches_plan.md`) : réglages `chevet`, `marches`, `fleche`, `contrefortsAngle` et `pignonPortail`, valeurs neuves de `corniche` et `tympan`, clé facultative `profondeur` de
  `roman.sol`. Identité à l'octet avec la base, `corniche = non`, sur six groupes de réglages [M]. Trouvé par le balayage : les bouts du berceau, qui entrait de 0,05 m dans les flancs, étaient dans le plan des leurs ; il s'arrête à leurs parements.
- **2027-01-01** — Mutations volontaires de ces détails, sources restaurées et comparées par sha256 : 8 essayées, 7 rouges au premier passage. Survivait la pente du pignon de portail, mesurée depuis : rouge, puis verte sur les
  sources restaurées.
