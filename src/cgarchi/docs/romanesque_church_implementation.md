# Petite église romane : contrat, conventions, contrôles

Grammaire `romanesque-church/v2` (`data/grammar_romanesque_church.grammar`), bibliothèque `roman`
(`shape_grammar_roman.h`), murs percés (`romanesque_wall.h`), matières (`romanesque_materials.h`), coordonnées de texture (`romanesque_uv.h`), forme « Romanesque Church » du catalogue
(`parameterized_romanesque_church.h`, `shape.romanesque.church`), page `maker/web/church.html`.

Source : `C:\home\doc\papers\Architecture\Roman\README.md`, noté **R** ; statuts de R : [T] dit par le texte, [F] lu sur
une gravure (± 5 à 10 %), [D] déduit. Charpente : `C:\home\doc\papers\Architecture\General`, Viollet-le-Duc,
*Dictionnaire*, III, CHARPENTE, noté **VLD III**, et Choisy, *Histoire de l'architecture*, II, noté **Choisy II**, avec les
mêmes statuts [T] et [F]. Statuts des résultats de ce document : [M] mesuré, [H] hypothèse.

## 1. Contrat

Une église rurale à nef unique, sous toit à deux versants, à abside semi-circulaire, dans l'esprit des XIe-XIIe s. ;
elle ne reproduit aucun édifice. Elle comprend une dalle de sol, quatre murs de nef creux percés de fenêtres
ébrasées, un portail ouest à ressauts, un arc triomphal, une abside voûtée en cul-de-four sous un demi-cône de toit,
une charpente apparente, des contreforts plats et un clocher au choix : clocher-mur (défaut), tour carrée à l'ouest, ou aucun.

- Chaque pièce est un volume fermé, à normales sortantes. Les pièces se touchent par des faces opposées ou se
  pénètrent franchement ; elles ne sont pas fusionnées.
- Aucune paire de pièces ne montre deux faces coplanaires superposées tournées du même côté.
- Une combinaison impossible est refusée par une contrainte (`require`) qui nomme le paramètre et le motif. Dans tout
  le domaine des réglages, le résultat est un maillage fermé ou un tel refus.
- Chaque face porte une matière, une couleur unie (§ 5) ; `materiaux = textures` y ajoute coordonnées de texture et images
  (§ 5.3) ; `materiaux = non` rend le modèle uni.
- Hors du lot : bas-côtés, transept, voûte de nef, coupole, tour de croisée, sculpture, charpente de l'abside et des clochers, cartes de relief.

## 2. Repère, pièces

+X à l'est (chevet), +Y au nord, Z vertical, sol à z = 0, origine au centre de la nef dans œuvre, mètres.

Ordre des pièces : sol ; murs sud, nord, ouest, est ; mur de l'abside ; couronnement (cul-de-four et toit) ;
contreforts, par paires sud-nord d'ouest en est ; toit de la nef ; clocher (couverture du clocher-mur, ou quatre murs et
pyramide de la tour) ; charpente : fermes d'ouest en est (entrait, arbalétriers sud et nord, poinçon, entrait retroussé, quatre
chantignoles), faîtage, pannes, chevrons par paires d'ouest en est.

| Clocher | Pièces | Faces | Sommets | Encombrement x × y × z (m) |
|---|---|---|---|---|
| `mur` | 107 | 8 278 | 4 325 | −8,40..11,55 × ±4,40 × −0,20..11,29 |
| `tour` | 111 | 9 202 | 4 783 | −12,65..11,55 × ±4,40 × −0,20..11,64 |
| `aucun` | 106 | 8 012 | 4 194 | −8,40..11,55 × ±4,40 × −0,20..7,76 |

(aux défauts, [M] ; sans matériaux, 8 170, 9 100 et 7 910 faces : RM-20). La charpente compte 88 pièces et 1 056 faces : trois
fermes de 9 pièces, faîtage, 4 pannes, 56 chevrons. `charpente = non` : 19, 23 et 18 pièces, 7 222, 8 146 et 6 956 faces ;
l'encombrement ne change pas.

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
| Appui de la fenêtre de façade | 4,015 | arc extérieur + 0,40 + élargissement |
| Appui des fenêtres d'abside | 1,925 | naissance − 0,30 − élargissement − hauteur du jour |
| Naissance du cul-de-four et de l'arc triomphal | 3,60 | `hauteurAbside` |
| Clef de l'arc triomphal / du cul-de-four | 5,60 / 5,85 | naissance + rayon |
| Sommet du toit de l'abside | 6,32 | naissance + `r √(1 + pente²)` + 0,30 |
| Dessus des murs, au nu extérieur / intérieur | 6,00 / 6,36 | `hauteur`, + `epaisseur × pente` |
| Faîte, dessous / dessus de la couverture | 7,56 / 7,76 | `hauteur + (largeur / 2 + epaisseur) × pente`, + 0,20 |
| Entrait, dessous / dessus | 5,55 / 5,80 | dessus : dessous de la tuile au nu intérieur − 0,52 × `√(1 + pente²)` |
| Entrait retroussé, axe | 6,40 | entrait + `largeur / 2 × pente` / 2 |
| Tête du poinçon, dessous du faîtage | 7,23 | faîte, dessous − 0,12 × `√(1 + pente²)` − 0,20 |
| Appui des baies de cloches | 8,11 | faîte + 0,35 |
| Sommet des baies de cloches | 10,27 | + `2,7 × baie` |
| Épaules du clocher | 10,52 | + 0,25 |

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

### 4.2 Conventions sans source

| N° | Convention |
|---|---|
| RM-5 | Nef de 6 × 14 m dans œuvre, 4 travées, une fenêtre par travée de chaque côté |
| RM-6 | Murs de 0,9 m, tous de même épaisseur, hauts de 6 m au nu extérieur. R donne 0,85 à 1,15 m sur d'autres édifices |
| RM-7 | Couverture lisse, 0,20 m d'épaisseur verticale ; débords : 0,40 m à l'égout, 0,25 m sur un pignon, 0,30 m à l'abside |
| RM-8 | Abside de 4,5 m de diamètre, naissance à 3,6 m ; même pente que la nef ; sommet du toit à 0,30 m au-dessus de la tangente au cul-de-four. Arc triomphal concentrique au cul-de-four, en retrait de 0,25 m |
| RM-9 | Fenêtres : jour de 0,5 m, 2,4 fois plus haut que large : un choix, un peu au-dessus des rapports lus sur des fenêtres d'église, 2,1 à Vézelay et 2,3 au Puy [F] (VLD V, FENÊTRE, fig. 6 et 8) ; appui à 3 m ; partie droite sur 0,30 de l'épaisseur (R lit 0,43 sur une figure sans échelle) ; appui intérieur abaissé de l'élargissement latéral. À l'abside : trois fenêtres du même modèle, au pas de 180° / (n + 1), sommet de l'ébrasement à 0,30 m sous la naissance |
| RM-10 | Portail : passage de 1,5 m, deux fois plus haut que large ; deux ressauts de 0,22 m en largeur et en profondeur ; pas de vantail, de colonnette ni de tympan |
| RM-11 | Fenêtre de façade du modèle de la nef, 0,40 m au-dessus de l'arc extérieur du portail |
| RM-12 | Contreforts saillants de 0,30 m, aux séparations de travées et aux quatre angles des murs latéraux, dessus plat à 0,20 m sous le toit ; aucun à l'abside, à la façade ni à la tour |
| RM-13 | Clocher : baies de 0,80 m, trumeau de 0,45 m, appui à 0,35 m au-dessus du faîte, 0,25 m de mur au-dessus des baies. Largeurs déduites : clocher-mur, emprise des baies + 1,20 m ; tour, le plus grand de deux besoins, baies (ou portail et fenêtre) entre les murs latéraux + 0,40 m, arc extérieur du portail + 0,80 m. Façade du clocher-mur relevée à 0,15 m au-dessus du toit, sa couverture épaisse de 0,12 m et débordant de 0,15 m ; pyramide de la tour à la pente du toit, débord de 0,30 m, bandeau de 0,15 m |
| RM-14 | Dalle de 0,20 m, au-delà des murs du plus grand de 0,50 m et de la saillie + 0,20 m ; plein minimal de 0,10 m entre une baie et un bord, valeur de construction et non de stabilité |
| RM-15 | Tolérances : une contrainte est satisfaite à 1 µm près ; une tour dont la demi-largeur est à 1 mm au plus de celle de la façade prend celle-ci ; un contrefort saille d'au moins 0,01 m, ou il n'y en a pas |
| RM-18 | Intérieur de la tour en moellon nu : ses baies de cloches ne sont pas closes, et il n'y a pas de plancher entre le porche et les cloches. Face commune avec la nef : moellon des deux côtés, passage en pierre taillée |
| RM-19 | Teintes, sRGB : pierre taillée 214, 197, 160 ; moellon 166, 148, 124 ; enduit 243, 234, 210 ; tuile 178, 94, 64 ; dallage 156, 156, 152. R ne donne aucune valeur chiffrée ; seul le fond jaunâtre de l'enduit en vient. Choisies pour se distinguer en éclairage simple |
| RM-20 | Deux parements vus en partie dehors et en partie dedans sont partagés par une ligne cachée sous une autre pièce (§ 5.2) : revers du clocher-mur, à mi-épaisseur de la couverture de la nef ; pignon est, à 0,10 m au-delà du cul-de-four, d'un cintre aux mêmes segments : les deux lignes brisées sont homothétiques, et l'écart ne descend pas sous 0,10 × cos(180° / `segments`), soit 99,5 mm à 32 segments. Sans objet si `materiaux = non` |
| RM-21 | Tranches des murs en moellon, rampants du clocher-mur compris (pas de chaperon) ; dessous des toits en tuile, visible entre les chevrons ; dalle entière en dallage ; contreforts entiers en pierre taillée |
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

## 5. Matières

### 5.1 Matière par type de face

Le constructeur de la pièce donne la matière ; aucune n'est déduite d'une normale. Matériaux du maillage, du GLB et du
MTL : `pierre_taillee`, `moellon`, `enduit`, `tuile`, `dallage`, `bois` (`MaterialColor` ; `MaterialPbr` avec les images).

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
| | rampants, épaules et côtés du clocher-mur | moellon | dehors |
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
| Contreforts | toutes | pierre taillée | dehors |
| Toits de la nef et du clocher | toutes, dessous compris | tuile | dehors ; nef et tour pour le dessous |
| Murs de la tour | parements extérieur et intérieur, tranches | moellon | dehors ; porche et cloches |
| Charpente | toutes | bois | nef ; dehors pour les bouts des chevrons |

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
- Étirement mesuré, plus petit et plus grand facteur sur chaque triangle [M], défauts de l'église / de la basilique, hors charpente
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
| Buttress projection | `saillie` | 0 : aucun, ou 0,01 à 1 m | 0,3 |
| Belfry | `clocher` | `mur`, `tour`, `aucun` | `mur` |
| Bell openings | `baies` | 1 à 3 | 2 |
| Bell opening width | `baie` | 0,3 à 2 m | 0,8 |
| Belfry width | `largeurClocher` | 0 à 12 m, 0 : déduite | 0 |
| Roof framing | `charpente` | `oui`, `non` | `oui` |
| Segments | `segments` | 32 à 512, au multiple de 8 supérieur | 96 |
| Materials | `materiaux` | `oui`, `non`, `textures` | `oui` ; la page s'ouvre sur `textures` |

Un réel non fini reprend son défaut, une valeur hors bornes est ramenée à la borne ; une saillie
entre 0 et 0,01 m est portée à 0,01 m par la forme (le curseur de la page avance de 5 mm) et refusée par la grammaire. Un refus vide le maillage ;
`LastError ()` en donne « catégorie (sujet) : message ».

## 7. Contrôles

`test/tu_cgarchi_romanesque_wall.cpp` (9 tests), `test/tu_cgarchi_romanesque_church.cpp` (22 tests),
`test/tu_cgarchi_romanesque_materials.cpp` (11 tests), `test/tu_cgarchi_romanesque_uv.cpp` (16 tests, église et basilique),
`cgarchi-cli/tests/check_romanesque_church_commands.py` (18 contrôles, hors CI) ; groupes de matériau de `maker` : `cgwasm/tools/material_groups.mjs`, appelé par `check_module.mjs`
(CI, job `maker-wasm`).

- Fermeture : chaque arête orientée portée une fois et son opposée une fois ; volume positif ; aucun triangle de hauteur
  inférieure à 0,01 mm (0,001 mm dans le balayage, sur ses tirages seulement : voir § 8) ; le contrôle est vu en échec sur des pièces cassées.
- Volume analytique des murs droits percés ; volume exact du mur d'abside sans fenêtre, encadré avec fenêtres.
- Cotes par défaut et effet de chacun des 24 réglages, mesurés sur les sommets.
- Tour de la largeur exacte de la façade : tous les couples largeur et épaisseur au dixième de mètre ; limites exactes
  de l'abside et du clocher-mur, valeurs presque nulles, saillies de tous les pas du curseur.
- Symétrie nord-sud, murs au contact du dessous du toit sans le traverser, faces coplanaires superposées.
- Un refus par contrainte de la grammaire (24), sujet et motif compris.
- Balayage : bornes de chaque réglage pour les trois clochers, puis 1 500 tirages à graine fixe ; 436 maillages, dont 338
  avec charpente, tous fermés, 1 184 refus, tous des contraintes de la grammaire [M].
- Charpente : cotes, contacts et comptes par défaut ; maçonnerie et toit identiques avec et sans elle ; aucun bois à plus de 3 cm
  dans la tuile, sous les entraits, hors des murs (bouts des chevrons exceptés) ni dans une baie, par des points sur chaque face, sur
  26 jeux de réglages et tout le balayage. Chaque bois touche un mur ou un autre bois à ses deux bouts, et reste à 0,10 m des baies.
  Refus dus à la charpente : le modèle, dérivé sans ces contraintes, a bien un bois à moins de 0,10 m d'une baie, sur 2 400 tirages, les trois quarts
  serrés autour des limites. Ce contrôle est vu en échec sur des bois relevés, abaissés, allongés ou amenés
  dans les fenêtres. `charpente = non` : GLB identiques à l'octet à ceux d'avant la charpente, 15 réglages [M].
- Matières, trois clochers et six jeux de réglages : une matière par face, chacune sur plus de 1 m² ; par un rayon vertical
  depuis des points espacés de 0,3 m au plus, aucun enduit visible dehors ou sous le ciel, aucun moellon visible dans la nef
  ni l'abside ; limite entre enduit et moellon d'un même plan toujours cachée ; au
  pignon est, 99 mm au moins entre cette limite et le cul-de-four maillé, 0,10 m sous le dessus du toit de l'abside ; symétrie nord-sud ; pièces inchangées
  hors des deux parements partagés ; ids gardés par la fusion, la copie à arêtes vives et le GLB.
- UV, cinq réglages de l'église et trois de la basilique : une par coin, finie ; étirement borné et sens direct sur chaque
  triangle ; V = −z et U commun sur les faces verticales ; V dans la pente des quatre types de toit ; raccord du demi-cône ;
  cintres sans rupture d'une naissance à l'autre ; aucune UV en `oui` et `non` ; GLB à six images ; fil du bois dans la longueur de chaque pièce. `oui` et `non` donnent les mêmes GLB qu'avant, à l'octet, sur 12 réglages.
- Images : `tools/make_romanesque_textures.py --check` (hors CI) contrôle format, raccord, uniformité, teinte, poids et
  déterminisme, et soumet à chacun une image fautive ; pour le raccord, douze rognages par matière et par sens, refusés sauf au
  plus un en hauteur, qui tombe dans l'axe d'un joint d'assise.

## 8. Limites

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
- Pas de plancher de cloches, de cloches, de vantaux ni de vitrages ; la pyramide de la tour est pleine.
- Le plein minimal de 0,10 m est géométrique : un réglage admis n'est pas forcément constructible ni vraisemblable.
- La pente vaut pour tous les toits ; au-dessus de 0,49 elle sort du domaine de la tuile creuse de R.
- `baies`, `baie` et `largeurClocher` sont sans effet si `clocher = aucun`.
- Cintres : l'image se rompt à la naissance de l'un des deux jambages. Baies de l'abside : sur l'arête vive entre deux bandes
  d'ébrasement différent, décalage de 9 mm au plus, le mur étant courbe. Demi-cône : aux noues, les tuiles se raccordent par leur
  dessin, non par leur teinte, tirée par tuile : le changement de couleur suit la ligne de pente.
- Textures : couleur de base seule, sans relief. Les assises ne s'arrêtent pas aux angles ni aux baies : une pierre peut être
  coupée par une arête, sans harpage ni claveaux taillés à la largeur de l'arc. Rangs de tuiles coupés à l'égout et au faîte, sans
  faîtière ; rives et égouts montrent la même image. Répétition visible de loin sur un grand mur.
- Matières : pas de bandeau de pierre taillée autour des baies, ni de chaîne
  d'angle : les baies ne montrent leur pierre que par leurs joues, l'arc triomphal que par son intrados.
- Le dessous des toits est en tuile, sans voliges. La tranche du mur sous l'égout de l'abside et les rampants du
  clocher-mur sont en moellon, sans corniche ni chaperon.
- `meshData` (`cgwasm`) donne une couleur par sommet : elle bave là où deux matières partagent un sommet ; lire les matières
  par `meshDataCreased`.
- Exactitude sous GCC (contraction FMA) : les tests comparent à tolérance ; non lancés sous GCC [H].

## 9. À reporter dans debt_cgarchi.md

À numéroter à la suite des entrées du registre de dette :

- conventions RM-5 à RM-15, RM-18 à RM-26 et RM-29 à RM-34 sans source : à confronter à un relevé d'église rurale romane ;
- rapport des baies de cloches (RM-4a) repris de clochers rhénans, faute de mesure d'un clocher-mur ;
- joint du mur d'abside et du couronnement à facettes différentes (§ 8) ;
- `check_romanesque_church_commands.py` n'est lancé par aucun job de la CI, comme les autres `check_*.py` ;
- charpente sans assemblages ni contreventement, équarrissages et épaisseur des murs indépendants de la portée ; tour sans plancher (§ 8) ;
- matières : encadrements en relief, chaînes d'angle, chaperons à faire (§ 8) ; couleurs par sommet de `meshData`
  inexactes pour l'église ;
- textures : relief (carte de normales), claveaux, faîtières et harpage à faire (§ 8) ; côté des carreaux écrit deux fois, dans le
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
