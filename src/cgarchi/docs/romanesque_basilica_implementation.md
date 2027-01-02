# Basilique romane charpentée : contrat, conventions, contrôles

Grammaire `romanesque-basilica/v2` (`data/grammar_romanesque_basilica.grammar`), bibliothèque `roman`
(`shape_grammar_roman.h`), forme « Romanesque Basilica » du catalogue (`parameterized_romanesque_basilica.h`,
`shape.romanesque.basilica`), page `maker/web/basilica.html`. Étude préalable et lecture de la source :
`romanesque_basilica_feasibility.md`. Église à nef unique, sur la même bibliothèque : `romanesque_church_implementation.md`.

Source : `C:\home\doc\papers\Architecture\Roman\README.md`, noté **R** ; statuts de R : [T] dit par le texte, [F] lu sur
une gravure, [D] déduit. **FB** : lecture de la figure 3 B de R (Basse-Œuvre de Beauvais) faite dans l'étude, § 2.1, à
± 10 % en hauteur et ± 10 à 15 % en plan. Charpente et décor : **VLD** et **Choisy II**, comme dans le document de l'église.
Statuts des résultats de ce document : [M] mesuré, [H] hypothèse.

## 1. Contrat

Une basilique à trois vaisseaux charpentés, sans clocher, avec un transept en option, dans l'esprit des Xe-XIe s. et des basiliques du Beauvaisis ; elle ne reproduit
aucun édifice. Elle comprend une dalle de sol, deux murs de nef ouverts de grandes arcades en plein cintre et percés de
fenêtres hautes, deux bas-côtés sous appentis, une façade et un mur est à épaules, un portail à ressauts, un arc triomphal, une
abside voûtée en cul-de-four, des dosserets et des tailloirs, une charpente apparente, des solins, des contreforts plats et un sanctuaire relevé de deux marches ; en option, un linteau et un tympan au portail, des corniches à modillons, des bandeaux, des encadrements de fenêtres et des chaînes d'angle, deux vantaux au portail et des vitrages.

- Chaque pièce est un volume fermé, à normales sortantes. Les pièces se touchent par des faces opposées ou se pénètrent
  franchement ; elles ne sont pas fusionnées.
- Aucune paire de pièces ne montre deux faces coplanaires superposées tournées du même côté ; rien ne traverse un toit.
- Une combinaison impossible est refusée par une contrainte (`require`) qui nomme le paramètre et le motif. Dans tout le
  domaine des réglages, le résultat est un maillage fermé ou un tel refus.
- Chaque face porte une matière, une couleur unie (§ 6) ; `materiaux = textures` y ajoute coordonnées de texture et images ;
  `materiaux = non` rend le modèle uni.
- Files de colonnes, appentis de pente propre, plafond et cadres des arcades : options, absentes aux défauts, pour les basiliques d'autres régions (Toscane, Allemagne).
- Transept en option, absent par défaut (RB-49 à RB-58) : croisée carrée entre quatre arcs, bras de la hauteur de la nef, chœur, absidioles aux bras. L'édifice ne change pas d'un octet sans lui.
- Hors du lot : clochers et tour de croisée, tribune, collatéraux du chœur, transept plus bas ou plus étroit que la nef, sculpture.

## 2. Repère, pièces

+X à l'est (chevet), +Y au nord, Z vertical, sol à z = 0, origine au centre de la nef dans œuvre, mètres.

Ordre des pièces : sol ; murs de nef sud et nord ; murs de bas-côté sud et nord ; façade ; mur est ; mur de l'abside ;
couronnement (cul-de-four et toit) ; piles libres, file sud puis file nord, d'ouest en est (dosseret vers la nef, dosseret
vers le bas-côté, tailloir) ; contreforts, par paires sud-nord d'ouest
en est ; toit de la nef ; appentis et solin sud ; appentis et solin nord ; charpente de la nef, dans l'ordre de l'église ;
charpente du bas-côté sud, puis nord (demi-fermes d'ouest en est : entrait, arbalétrier, contrefiche, chantignoles ; muraillère, pannes,
chevrons) ; décor : corniches de la nef, des bas-côtés et de l'abside, bandeaux de la nef, des bas-côtés et de l'abside,
encadrements (fenêtres hautes, façade, bas-côtés, murs de bout, abside), chaînes de la nef et des bas-côtés ; tuiles faîtières de la nef, d'ouest en est ; vantaux sud et nord, leurs gonds ; vitrages, dans l'ordre des encadrements ; linteau et tympan ; marches d'ouest en est, puis sol du sanctuaire.

Aux défauts [M] : 387 pièces, 17 260 faces, 9 328 sommets (17 150 faces sans matériaux) ; encombrement
x −14,40..18,80 ; y ± 11,00 ; z −0,20..18,94. Tuiles faîtières : 40, de 60 faces ; `faitieres = non` : 347 pièces, 14 860 faces. Sanctuaire : une marche et le sol, 164 faces ; `marches = 0` : 385 pièces, 17 096 faces. La charpente compte 295 pièces, de 12 faces : nef, 4 fermes de 9 pièces, faîtage, 4 pannes, 104 chevrons ;
par bas-côté, 4 demi-fermes de 5 pièces, muraillère, 2 pannes, 52 chevrons. Décor, absent aux défauts : corniches, 206 pièces
et 3 750 faces ; bandeaux, 50 et 1 074 ; les deux, 643 pièces et 22 084 faces en tout ;
encadrements, 676 pièces et 10 464 faces ; chaînes, 76 et 1 520 ; les quatre, 1 387 pièces et 33 908 faces en tout ; linteau et tympan, 2 et 100 ;
vantaux, absents aux défauts, 46 pièces et 864 faces ; vitrages, 134 et 4 320 ; les deux, 567 pièces et 22 444 faces en tout. `charpente = non` : 92 pièces, 13 720 faces,
même encombrement. Nombre de pièces hors charpente et faîtières : 14, plus `marches`, plus 3 par pile libre (2 `(travees − 1)` piles) et
2 par ligne de contreforts (`travees + 1` lignes) ; 2 de moins par pile sans dosseret, 1 de moins sans tailloir.

Avec un transept, le mur est cède la place, dans cet ordre, aux murs ouest et est du transept, aux deux murs de croisée, aux deux pignons, aux deux murs du chœur et au mur qui porte l'abside ; suivent les impostes de la croisée et les absidioles. Plafond, charpente, toits, solins, décor, faîtières et vitrages du transept suivent ceux de la nef. Aux défauts avec `transept = oui` [M] : 23 228 triangles ; Paulinzella, 97 204.

## 3. Plan et coupe cotés, valeurs par défaut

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

 ## pile (demi-pile aux bouts, sans dosseret ni tailloir)     == ou = fenetre, jour 0,9
```

Coupe transversale (moitié, y vers la droite) :

```
 z 18,86  faite, dessus
 z 18,66  .  faite, dessous
             `  .
 z 16,50          `|  dessus du mur de nef, nu exterieur
 z 13,78           =  sommet du jour
 z 10,90           =  appui des fenetres hautes
 z  8,64           |`  appentis, dessus au nu du mur
 z  8,44           |  `  .  appentis, dessous
 z  6,40           |        `  |  dessus du mur de bas-cote
 z  5,90          ( )          |  clef des arcades
 z  5,20           :           =  sommet du jour
 z  3,85          [_]          |  naissance, dessus du tailloir
 z  3,40           #           =  appui du bas-cote
 z  0,00  _________#___________|___
 y =  0        4,5   5,4     9,6  10,5
```

| Cote | Valeur | Formule |
|---|---|---|
| Pied des murs de nef / seuil des arcades | −0,10 / −0,05 | dans la dalle |
| Clef des arcades | 5,90 | `naissance + (travee − pile) / 2` |
| Dessous de l'appentis au nu du mur de nef, `zAppui` | 8,44 | `hauteurBasCote + (basCote + epaisseur) × pente` |
| Solin, au nu du mur | 8,59..8,76 | `zAppui + 0,15` à `zAppui + 0,32` |
| Dessus des murs de nef, au nu extérieur / intérieur | 16,50 / 16,86 | `hauteur`, + `epaisseur × pente` |
| Entrait de nef, dessous / dessus | 16,05 / 16,30 | dessus : dessous de la tuile au nu intérieur − 0,52 × `√(1 + pente²)` |
| Entrait de bas-côté, dessous / dessus | 5,95 / 6,20 | même règle, au nu intérieur du mur de bas-côté |
| Faîte, dessous / dessus | 18,66 / 18,86 | `hauteur + (largeur / 2 + epaisseur) × pente`, + 0,20 |
| Appui des fenêtres hautes et de celle de la façade ; sommet de leur jour | 10,90 ; 13,78 | `appuiHaut` |
| Sommet du portail, passage / arc extérieur | 4,00 / 4,44 | `2 × portail`, + `ressauts × 0,22` |
| Sol du sanctuaire ; giron des marches | 0,32 ; 0,32 | `marches × 0,16` |
| Naissance / clef du cul-de-four, clef de l'arc | 6,00 / 9,50, 9,25 | `hauteurAbside`, + rayon |

## 4. Registre des conventions

Numérotation propre à la basilique ; les règles communes à l'église gardent leur numéro RM.

### 4.1 Valeurs appuyées par une source

| N° | Valeur | Source |
|---|---|---|
| RB-1 | Trois vaisseaux charpentés, un rang d'arcades en plein cintre, fenêtres hautes, bas-côtés en appentis | La Basse-Œuvre de Beauvais : R l. 1928-1930 [T, F], l. 318 [T] |
| RB-2 | Façade ouest : la section des trois vaisseaux | R § 0.1 n° 6 [T] |
| RB-3 | Solin au contact de l'appentis et du mur, parallèle à la pente | R § 0.4 [T] ; ses cotes : RB-14 |
| RB-4 | Piles carrées ; tailloir d'une assise, en saillie sur le nu de l'arcade | R § 7.1 [T] ; cotes : RB-6, RB-13. Le chanfrein que R décrit n'est pas construit |
| RB-5 | Pignons sans croupe | R § 7.1 [T] |
| RB-6 | Pile de 1,1 m sur 0,9 ; travée de 5,2 m ; arcades de 4,1 m, naissance à 3,85 m, clef à 5,9 m | FB : pile 0,95 × 1,1, travée 5,3, ouverture 3,8, naissance 3,7, clef 5,8. Ces lectures, à ± 10 à 15 %, ne concordent pas entre elles : travée moins ouverture donne une pile de 1,5 m, naissance plus demi-ouverture une clef à 5,6 m. La pile suit sa lecture directe |
| RB-7 | Nef de 9 m, bas-côtés de 4,2 m dans œuvre ; murs de bas-côté de 6,4 m | FB : 9 (une demi-nef doublée), 4,3 et 6,7 ; R donne 6 m de haut |
| RB-8 | Une abside en cul-de-four | R l. 318 [T], donnée comme probable ; nombre fixé par l'utilisateur |
| RB-37 | Nef élancée : entrait à 1,75 fois la largeur de la nef au moins, murs de la nef 2,4 à 2,8 fois plus hauts que ceux des bas-côtés. Aux défauts, 1,78 et 2,58 [M] ; murs de 16,5 m, fenêtres hautes : RB-11 | R § 7.1 [F] ; lectures et sources : `regional_churches_plan.md`, R1a ; cotes exactes : convention |
| RB-38 | Linteau et tympan du portail, absents aux défauts : règles de l'église (`romanesque_church_implementation.md`), omis si le passage serait plus bas que 1,9 m | comme l'église |
| RB-23 | Fermes de la nef et couverture : RM-27 et RM-28, entrait retroussé et deux pannes par versant compris ; comble à deux versants à entrait sur la nef, appentis sur les bas-côtés | Choisy II, p. 25 du PDF, fig. 3 [F] ; VLD III, CHARPENTE, p. 3-5 |
| RB-24 | Demi-ferme d'appentis au droit de chaque pile : entrait et arbalétrier, du mur de nef au mur de bas-côté | Choisy II, fig. 3 [F] ; contrefiche : RB-35 ; cotes : RM-28 à RM-31 |
| RB-27 | Ni corniche ni bandeau aux défauts : les monuments romans des bords de l'Oise « ne présentent ni corniches ni bandeaux saillants » [T], et la Basse-Œuvre n'a au pignon que des croix et « quelques imbrications » [T]. Aucun texte lu ne décrit ses égouts ; ses « cordons de brique » [T] ne sont pas construits. Quand ils sont demandés, profils et cotes de l'église : RM-35 à RM-40 | VLD IV, CORNICHE, p. 323 ; VLD VII, PIGNON, p. 133 ; cordons : R, « Matériaux, appareil, décor » (VLD V, ÉGLISE, p. 163) |
| RB-30 | Ni encadrement ni chaîne aux défauts : la Basse-Œuvre a des murs nus, et les jambages des Xe et XIe s. sont « dépourvus de toute décoration » [T]. Quand ils sont demandés, formes et cotes de l'église : RM-41 à RM-46. Les claveaux de pierre alternés de briques de la Basse-Œuvre [T] et [F] ne sont pas construits | VLD V, FENÊTRE, p. 371-372 ; VLD III, CLAVEAU, p. 252-253, fig. 2 |
| RB-32 | Ni vantaux ni vitrages aux défauts, pour que l'édifice reste celui des lots précédents. Vantaux : RM-56 à RM-58, cintrés, ou droits sous le linteau si `tympan = oui` | Choisy II et VLD IX : RM-56 |
| RB-33 | Vitrages : RM-59 et RM-63, absents aux défauts, ce que VLD V dit de la plupart des églises de la date de la Basse-Œuvre. **Écart :** les fenêtres hautes sont vitrées comme les basses, barlotières dehors, alors que « généralement les fenêtres hautes sont vitrées du dehors » | VLD V, FENÊTRE, p. 370, du VIIIe au XIe s., « les vitraux étaient une exception » ; p. 379 [T] |
| RB-35 | Contrefiche oblique de chaque demi-ferme : du dessus de l'entrait, dans l'angle du mur de nef et sans corbeau, elle monte vers le bas-côté et porte sous l'arbalétrier, au tiers de la portée depuis ce mur | Choisy II, p. 7, fig. 3 [F] : basilique à cinq nefs des premiers siècles, non romane ; même tracé dans ses quatre demi-fermes, à 42 ou 43 degrés mesurés sur la gravure, tête à 0,33 à 0,36 de la portée. Le texte, p. 6-7, n'en parle pas. L'inclinaison suit ici la pente : 39 degrés aux défauts, 22 à 0,2, 67 à 1,2. **Sans source :** 0,16 × 0,18 m ; bouts pris de 0,05 m ; écartée de 0,10 m d'un tailloir placé entre les deux bois ; course horizontale de 0,20 m au moins ; omise des deux côtés si les bois sont à moins de 0,60 m l'un de l'autre, comptés au nu du mur même quand un tailloir en éloigne le pied. Dans un bas-côté étroit à fort tailloir, elle peut donc se réduire à un moignon : 0,40 m de face haute pour 0,16 m d'épaisseur, avec 1,5 m de bas-côté, 0,58 m de dosseret et de tailloir et une pente de 0,55. **Encore absents :** corbeaux sous les deux bouts des entraits des bas-côtés et de la nef, poinçon qui descend sous l'entrait de la nef, couronnement au-dessus du faîte, corbelets d'égout, pannes bien plus serrées (9 ou 10 par versant de bas-côté), doubles bas-côtés |
| RB-36 | Tuiles faîtières : RM-64 et RM-66, sur la nef, seul faîte sans transept (RB-57). Les appentis finissent contre le mur de nef, sous leur solin, et le demi-cône de l'abside contre le mur est | VLD V, FAÎTIÈRE, p. 360 [T] |

### 4.2 Conventions sans source

| N° | Convention |
|---|---|
| RB-40 | Supports : piles, celles du Beauvaisis, ou colonnes, celles de Santi Apostoli (R § 18.8) et de Paulinzella (R § 18.7). Le mur de nef est alors ouvert au pied et pose sur les tailloirs, de 0,4 fois la hauteur de ceux-ci ; `pile` est la largeur du mur entre deux arcades. Ni dosseret ni contrefort intérieur |
| RB-41 | Base : plinthe carrée, deux tores et une scotie, rapportés au diamètre. À corbeille, plinthe de 1,33 ⌀ × 0,15 ⌀, base de 0,35 ⌀, **mesurées** à Santi Apostoli (0,8 × 0,09 et 0,3 m en tout) ; cubique, 1,54 ⌀ × 0,28 ⌀ et 0,53 ⌀, mesurées à Paulinzella. Fût aminci à 0,9 ⌀ : mesuré entre 0,83 et 0,87 à Santi Apostoli, 0,92 à Paulinzella |
| RB-42 | Chapiteau et tailloir tiennent dans `hauteurChapiteau` ; part du tailloir : 0,13 à corbeille, 0,25 cubique. Tailloir carré, du plus grand de la pile et du mur, débordant de `imposte`, chanfreiné sur sa moitié basse : il suit donc aussi `epaisseur`, ce que disent les refus C28 et C29. Corbeille lisse, sans feuillage |
| RB-43 | Chapiteau cubique, `roman.cubique` : intersection d'un dé et d'une sphère qui passe par les quatre angles de sa face basse ; quatre écussons demi-circulaires, non divisés. Forme [T] : R § 18.7 ; tracé : géométrie. Coupes en angles égaux de l'écusson, et une de plus à un pas de cercle de sa pointe : plis de 5,7° au plus à 96 segments et de 14,7° à 32 [M], sous les 22° du lissage de la page |
| RB-44 | Bouts d'une file : demi-pile plate et son tailloir, pris dans les murs de bout. Le plan de Santi Apostoli (pl. 66) montre des demi-colonnes |
| RB-45 | `penteBasCote` : pente des appentis, 0 pour celle de la nef. Solin, charpente, tuiles et contraintes la suivent |
| RB-46 | Plafond de planches de 0,05 m sous les entraits de la nef, rives prises dans les murs. R § 18.7 dit « haut du mur (plafond) » ; son épaisseur et l'absence de caissons ou de peinture sont des conventions |
| RB-47 | Cadres des arcades : montants d'un tiers de `pile` au-dessus de chaque support, bandeau de 0,3 m à 0,8 m de la clef, d'un bout à l'autre ; saillie de 0,05 m vers la nef, sans mouluration. La planche 57 en montre à Paulinzella (mesuré : montants de 0,33 m, bandeau de 9,0 à 9,3 m) ; R ne les cite qu'à Saint-Godehard, Maulbronn et Seckau. Omis avec des dosserets, ou si le bandeau touche les fenêtres hautes. Un montant entre de 1 cm dans son tailloir, ou se pose dessus si leurs nus se confondent |
| RB-9 | Cinq travées ; une fenêtre haute et une fenêtre basse dans l'axe de chaque arcade |
| RB-10 | Pente unique de 0,4 (RM-2), choix de l'utilisateur ; FB donne 0,87 pour la nef et 0,69 pour l'appentis |
| RB-11 | Fenêtres hautes : appui à 10,9 m, lu sur FB, jour de 3,2 largeurs. « Les appuis les moins relevés » (R l. 1723 [T]) ; Choisy II, p. 191, fig. 3 B, les pose presque au ras de l'appentis. Ici restent 2,26 m de mur nu, du dessus de la tuile à l'appui : l'appentis, de pente 0,4 (RB-10), monte moins haut que le sien. **Lectures divergentes** du mur de nef : 16,5 m dans R (l. 1930 [F]), environ 15 m dans FB et à la relecture de la figure ; 16,5 est gardé. L'élancement est déduit de la place sous l'égout ; la hauteur d'abside de 6 m n'a pas de source régionale |
| RB-12 | Épaisseur commune des murs, 0,9 m (FB : 0,85 et 1,0) ; elle est donc aussi celle des piles |
| RB-13 | Dosserets de 0,15 m vers la nef et vers le bas-côté, à 0,20 m des bords de la pile, jusqu'à 0,20 m sous le toit ; 0 : aucun. Choix de l'utilisateur : sur FB, seule la pile du bout en a. Tailloir : 0,25 m de haut, 0,08 m de saillie sur la pile et ses dosserets ; aucun sur les demi-piles des bouts |
| RB-14 | Solin : 0,12 m de saillie, 0,05 m de prise dans le mur, de 0,15 à 0,32 m au-dessus du dessous de l'appentis au nu du mur, arrêté à 0,05 m des nus de la façade et du mur est |
| RB-15 | Pied des murs de nef à 0,10 m dans la dalle, seuil des arcades à 0,05 m sous le sol : l'ouverture descend au dallage |
| RB-16 | Fenêtres d'une seule largeur, 0,9 m, et d'un seul ébrasement, 1,7 (RM-9) ; hautes et façade : 2,16 m de jour ; bas-côtés, murs de bout et abside : élancement propre, 2,0, soit 1,80 m ; une dans l'axe de chaque bas-côté, à l'ouest et à l'est ; celle de la façade à l'appui des fenêtres hautes |
| RB-17 | Abside de 7 m, naissance à 6 m ; arc triomphal, toit et fenêtres : règles RM-8 et RM-9 |
| RB-18 | Portail de 2 m, deux ressauts (RM-10) ; contreforts des murs de bas-côté, couverture, débords, dalle : RM-7, RM-12, RM-14 ; les deux toits latéraux débordent comme celui de la nef |
| RB-19 | Tolérances : contrainte satisfaite à 1 µm près ; dosserets, tailloirs et contreforts saillent d'au moins 0,01 m, ou il n'y en a pas (RM-15) |
| RB-20 | Deux parements vus en partie dehors et en partie dedans, partagés par une ligne cachée (§ 6.2) : murs de nef, à mi-épaisseur de l'appentis au nu du mur ; mur est, comme RM-20 |
| RB-21 | Mur est : la même section des trois vaisseaux que la façade ; R ne la donne que pour la façade |
| RB-22 | Images, carreaux et développement : RM-22 à RM-26. Appentis comme les pans de la nef ; piles et arcades comme les baies ; dosserets, tailloirs et solin comme toute face plane |
| RB-25 | Bas-côtés : muraillère prise de 0,05 m dans le mur de nef, saillante de 0,15 m, haute de 0,12 m au moins ; deux pannes aux tiers de la portée, une seule au milieu si le bas-côté a moins de 3 m ; chevrons pris de 0,04 m dans le mur de nef |
| RB-26 | Dosserets arrêtés sous les entraits, qu'ils portent ; sans charpente, sous les toits (RB-13). Implantation, encastrements, chevrons, bois : RM-29 à RM-34 |
| RB-28 | Corniches sous les égouts de la nef, des bas-côtés et de l'abside ; modillons de la nef répartis d'axe en axe des piles, ceux des bas-côtés entre contreforts, qui montent alors sous la tablette |
| RB-29 | Bandeaux à l'appui des fenêtres. Celui des bas-côtés tourne sur la façade, arrêté à 0,05 m de l'arc extérieur du portail ou d'un seul tenant au-dessus de lui, et sur le mur est, jusqu'au mur de l'abside ; si quelque chose en saille à sa hauteur, à 0,05 m près, il s'arrête à 0,05 m de cette saillie : bandeau, 0,14 m du nu (cas des défauts, les deux bandeaux étant décalés de 0,185 m) ; corniche, 0,27 m ; toit, 0,35 m. Plus haut que l'égout de l'abside, il va jusqu'à la pente de son toit, ou d'un bout à l'autre au-dessus de son sommet. Contreforts trop bas : règle RM-40 ; quand il s'arrête contre leurs joues, ses retours commencent à l'angle du mur. Celui de la nef tourne sur la façade s'il passe au-dessus du portail ; il est omis à moins de 0,05 m du solin |
| RB-31 | Une taille d'encadrement par étage sur les murs latéraux, sous leur corniche, une par étage sur les murs de bout, où C7 et C8 lui laissent toujours sa place sous les rampants ; celle des bas-côtés aux murs de bout tient compte du portail et du toit de l'abside. Avec `corniche = oui` et `elancementBas = 2.4`, les fenêtres latérales des bas-côtés n'ont pas la place d'un encadrement, leur cintre étant à 0,07 m des modillons ; aux défauts, elles l'ont. Chaînes aux quatre angles de la nef, au-dessus du solin ; à l'ouest, à 0,05 m d'un portail qui monte plus haut que lui, C18 leur laissant au moins 0,25 m ; à l'est, à 0,05 m du toit de l'abside ; et, si `saillie = 0`, à ceux des bas-côtés |
| RB-34 | Place des vantaux ouverts, celle de RM-58, dont la course évite aussi, à 0,05 m près, le dosseret de la première pile et son tailloir, s'il n'est pas au-dessus du vantail : rabattus contre la façade si toute la course est libre ; d'équerre si elle ne l'est que jusque-là ; omis sinon |
| RB-39 | Marches de 0,16 m sur 0,32 m de giron, de 0 à 3, d'un bord à l'autre de l'arc triomphal : la première est à 0,05 m dans l'arc, et le sol recule d'un giron par marche ; si le mur est trop mince, le sol commence à 0,10 m de son nu extérieur et les marches avancent dans la nef. Sol de l'abside d'un seul tenant, à leur hauteur. Dallage ; pièces prises de 0,05 m dans les murs et de 0,07 m dans la dalle |
| RB-48 | `fenetresBasCote = non` : ni fenêtre ni bandeau aux murs des bas-côtés, façade et mur est compris ; la fenêtre haute de la façade et celles de l'abside restent. Présentes au Beauvaisis ; absentes à Santi Apostoli, dont le plan (pl. 66) n'en montre à aucun mur et la coupe (pl. 72) aucune au fond des bas-côtés |
| RB-49 | Transept en option de la basilique, dérogation à la décision 2 de `regional_churches_plan.md` (RR-26). Bras, croisée et chœur ont le vide, la hauteur, la pente et l'épaisseur de mur de la nef : même largeur et même faîte à Paulinzella, d'après R § 18.7 ; pente et épaisseur, conventions. C'est ce qui donne des noues à 45°. Un transept plus bas ou plus étroit n'est pas rendu |
| RB-50 | Un transept impose le plafond, d'un seul tenant par vaisseau, même si `plafond = non` : une charpente visible demanderait une ferme de croisée, qu'aucune source lue ne montre |
| RB-51 | Quatre arcs de croisée pareils, surhaussés comme les grandes arcades ; retrait `retraitCroisee` sur le nu de la nef, porté à la saillie de l'imposte du bout des files plus 0,05 m si elle est plus grande. Impostes de 0,4 m, mesurées à 0,45 m sur la planche 54 ; leur dessus ou leur dessous descend de 1 cm s'il est dans le plan de celui d'un tailloir, du mur sur colonnes ou d'un cadre qu'elles traversent, et leur bout s'allonge de 5 mm s'il est au bord du dernier montant des cadres ou au nu du bout de file |
| RB-52 | Arc entre chaque bas-côté et son bras : clef à celle des grandes arcades, ouverture du vide du bas-côté moins 0,3 m de chaque côté, ou la saillie d'une imposte plus 0,05 m (piles) ou 0,1 m (colonnes) si elle est plus grande ; sans imposte. À Paulinzella, mesuré 3,4 m d'ouverture et clef à 8,2 ou 8,3 m |
| RB-53 | `bras` : du nu du mur de bas-côté au nu du pignon. Fenêtre haute à l'ouest de chaque bras, au milieu de ce qui dépasse du bas-côté ; aucune à l'est ni au chœur, faute de source. Chaîne d'angle ouest à 0,05 m au moins de l'égout du bas-côté, omise faute de place |
| RB-54 | `fenetresPignon` : 0, 1 ou 2 fenêtres par pignon, à l'appui et à la taille de celles des bas-côtés ; deux à Paulinzella, au sud |
| RB-55 | Absidioles : `absidiole` en est le diamètre, 0 pour aucune ; mur de 0,55 `epaisseur`, naissance à celle des grandes arcades. Une fenêtre du cinquième du diamètre, deux fois plus haute que large, omise faute de hauteur. Plan mesuré à Paulinzella, élévation sans source |
| RB-56 | Panneau à petits arcs à l'ouest de chaque bras, creux de 0,1 m au plus : arcs au pas d'environ 0,47 m, retombées d'un cinquième d'arc ; de l'aplomb du bas-côté à 0,4 m de l'angle. Mesuré à Paulinzella (pl. 54) ; omis s'il ne contient pas la fenêtre |
| RB-57 | Toits : huit versants coupés aux noues ; le faîte de la nef court jusqu'au chevet, ceux des bras s'arrêtent à lui. Chevrons arrêtés dans le mur près des noues |
| RB-58 | Parements vus en partie dedans et en partie dehors : partage caché sous l'appentis et dans le plafond, par `sousLigne` ; les bouts des murs qui traversent un parement y sont entourés d'un anneau. Pied des murs à arcs à 0,09 m dans la dalle, pour 0,10 m à ceux de la nef |

## 5. Contraintes

Notations : `e` épaisseur, `p` pente, `jeu` = 0,1, `o = travee − pile`, `yExt = largeur / 2 + e`,
`g = fenetre × (ebrasement − 1) / 2`, `hF = elancement × fenetre`, `hB = elancementBas × fenetre`, `dE = fenetre / 2 + g`, `rExt = abside / 2 + e`,
`s = dosseret + imposte`. Chacune est tolérée à `arrondi` près.

| N° | Condition | Sujet du refus |
|---|---|---|
| — | `dosseret`, `imposte`, `saillie` : 0, ou au moins 0,01 | lui-même |
| C1 | `o − 2 × imposte ≥ 0,8` | `pile` |
| C2 | `pile / 2 − 0,20 ≥ jeu`, si dosseret | `pile` |
| C3 | tailloir au-dessus du sol : tenue par `naissance ≥ 1` | — |
| C4 | `clef + jeu ≤ zAppui` | `naissance` |
| C5 | `appuiHaut ≥ zAppui + 0,32 + jeu` | `appuiHaut` |
| C6 | `appuiHaut − g ≥ clef + 2 jeu` | `appuiHaut` |
| C7 | `appuiHaut + hF + g + 2 jeu ≤ hauteur` | `hauteur` |
| C8 | `appuiBasCote + hB + g + 2 jeu ≤ hauteurBasCote` | `hauteurBasCote` |
| C9 | `appuiBasCote − g ≥ 2 jeu` | `appuiBasCote` |
| C10 | `2 dE + 2 jeu ≤ travee` | `fenetre` |
| C11 | `dE + jeu ≤ travee / 2 − (pile / 2 − 0,20)`, si dosseret | `fenetre` |
| C12 | `fenetre + 0,6 + 2 jeu ≤ travee`, si contreforts | `fenetre` |
| C13 | `dE + jeu ≤ basCote / 2` | `fenetre` |
| C14 | `rExt + 0,3 ≤ yExt` | `abside` |
| C15 | sommet du toit de l'abside + `jeu ≤` faîte | `hauteurAbside` |
| C16, C17 | fenêtres de l'abside, en largeur et en hauteur, comme l'église | `fenetre` |
| C18 | `ressauts × 0,22 + jeu ≤ e` ; `portail / 2 + jeu ≤ largeur / 2` ; `portail / 2 + ressauts × 0,22 + 3 jeu ≤ yExt` ; arc extérieur + `jeu ≤ appuiHaut − g` ; `dE + jeu ≤ largeur / 2` | `ressauts`, `portail` (3), `fenetre` |
| C19 | `naissance + 0,2 + jeu ≤ zAppui − s × p`, si `s > 0` | `naissance` |
| C20 | cintre intérieur des fenêtres hautes à `jeu` des entraits et des arbalétriers de la nef, dans le plan du mur | `fenetre` |
| C21 | fenêtre de bas-côté, même règle avec les demi-fermes | `fenetre` |
| C22 | `naissance + jeu ≤` dessous des entraits de bas-côté, ou tailloir entre eux et les arbalétriers, à `jeu` des deux, si `imposte > 0` | `naissance` |
| C23 | `clef + jeu ≤` dessous de la muraillère | `naissance` |

| C24 | `hauteurAbside − 0,16 × marches ≥ 1,9`, si `marches > 0` | `marches` |
| C25 | appui des fenêtres de l'abside − `g ≥ 0,16 × marches + 2 jeu`, si `marches > 0` et fenêtres | `marches` |
| C26 | `imposte > 0`, sur colonnes | `imposte` |
| C27 | fût d'au moins 2 diamètres | `naissance` |
| C28 | astragale dans le dé du chapiteau | `colonne` |
| C29 | chapiteau cubique : astragale et sphère sous le tailloir | `hauteurChapiteau` |
| C30 | `max (sommet des fenêtres hautes, clef de l'arc triomphal) + jeu ≤` dessous du plafond, s'il y en a un | `plafond` |
| C31 | avec un transept : C30, le plafond étant toujours posé | `hauteur` |
| C32 | clef des arcs de croisée + `jeu ≤` dessous du plafond | `arcCroisee` |
| C33 | arc entre bas-côté et bras à `jeu` de l'appentis et de sa charpente | `hauteurBasCote` |
| — | `absidiole` : 0, ou au moins 1,5 | lui-même |
| C34 | absidiole, débord de son toit compris, entre le mur du chœur et l'angle du bras | `absidiole` |
| C35 | sommet du toit de l'absidiole + `jeu ≤` égout du transept, corniche comprise | `absidiole` |
| C36 | fenêtre haute d'un bras entre l'appentis et le pignon | `bras` |
| C37 | fenêtres d'un pignon, en largeur | `fenetresPignon` |
| C38 | fenêtres d'un pignon, du sol au plafond | `fenetresPignon` |
| — | `penteBasCote` : 0, ou au moins 0,2 | lui-même |

C8, C9, C12, C13 et C21 ne valent que si `fenetresBasCote = oui`.
Sur colonnes, C1 compte le tailloir et la plinthe, C19 le débord du tailloir sur le mur, C13 et C18 la saillie des impostes de bout. C4, C19 à C23 suivent la pente de l'appentis.
C31 à C38 ne valent que si `transept = oui` ; C36 à C38, s'il y a les fenêtres nommées.
C20 à C23 ne valent que si `charpente = oui`. L'arc triomphal et la fenêtre de façade sont tenus loin des bois par C7, C8, C15.
C19 manquait à l'étude : sans elle, un tailloir saillant sous un appentis raide en traverse la couverture. Le pignon au-dessus de la
fenêtre de façade et de l'arc du portail, contrôlé dans l'église, est tenu ici par C7 et C18.

## 6. Matières

### 6.1 Matière par type de face

Matériaux et teintes de l'église (RM-16 à RM-21, RM-34 et RM-68, `romanesque_materials.h`).

| Pièce | Face | Matière | Vue |
|---|---|---|---|
| Sol | toutes | dallage | dessus et chant |
| Murs de nef | parement vers la nef | enduit | nef |
| | parement vers le bas-côté, sous l'appentis | enduit | bas-côté |
| | parement extérieur, au-dessus | moellon | dehors |
| | joues, intrados et seuils des arcades et des fenêtres | pierre taillée | dedans et dehors |
| | dessus, pied, abouts | moellon | cachés |
| Murs de bas-côté | parement extérieur / intérieur | moellon / enduit | dehors / bas-côté |
| Façade, mur est | parement intérieur | enduit | nef et bas-côtés |
| | parement extérieur, épaules et rampants | moellon | dehors |
| | mur est, anneau de 0,35 m autour de l'arc triomphal | enduit | abside, sur 0,25 m |
| Abside, couronnement | comme l'église | | |
| Dosserets, tailloirs, solins, contreforts | toutes | pierre taillée | dedans et dehors |
| Toits, tuiles faîtières | toutes, dessous compris | tuile | dehors ; nef et bas-côtés pour le dessous |
| Charpente | toutes | bois | nef et bas-côtés ; dehors pour les bouts des chevrons |
| Vantaux ; ferrures, barlotières ; vitrages | toutes | bois ; fer ; verre, translucide (RM-68) | dehors et dedans |

La pile est ce qui reste du mur : ses joues sont en pierre taillée, ses deux nus en enduit, de part et d'autre des dosserets.

### 6.2 Clés ajoutées à `roman.mur`

- `arcades`, `largeurArcade`, `hauteurArcade` : groupe de baies droites, comme `cloches`, qui reste libre pour un clocher-mur.
- `fenetresHautes`, `hauteurFenetreHaute` : les premières fenêtres de la liste ont cette hauteur, les autres `hauteurFenetre` ; à la façade, celle de la nef.
- `sousToit` : hauteur sous laquelle le parement extérieur est en enduit ; 0 : nulle part. La ligne va d'un about du pied à
  l'autre ; elle ajoute 2 sommets et 4 faces, sans changer le volume. Elle est refusée avec `abside` > 0, qui partage déjà ce
  parement.

- `arcadesOuvertes` : 1, les arcades descendent jusqu'au pied du mur, qui n'a plus de matière entre elles ; seuil nul exigé, portail exclu.

Toutes sont facultatives. Les GLB de l'église, trois clochers avec et sans matériaux, sont identiques à l'octet avant et
après leur ajout [M, sha256, `cgarchi-cli` Release].

Clés du transept, absentes ailleurs : `sousLigne` et `nombreSousLigne`, ligne brisée de partage du parement extérieur ; `anneauArcades`, `champs`, `nombreChamps`, `largeurChamp`, `hauteurChamp`, `arceaux`, `retraitChamp`, panneaux en creux bordés de petits arcs ; et `versNord` sur `roman.bois`, pièces en long dans l'axe Y.

### 6.3 Coordonnées de texture et images

Celles de l'église : `romanesque_church_implementation.md`, § 5.3, étirements de la basilique compris.

## 7. Réglages

| Forme | Grammaire | Bornes | Défaut |
|---|---|---|---|
| Nave width | `largeur` | 4 à 14 m | 9 |
| Aisle width | `basCote` | 1,5 à 8 m | 4,2 |
| Bay length | `travee` | 2 à 8 m | 5,2 |
| Bays | `travees` | 2 à 12 | 5 |
| Wall thickness | `epaisseur` | 0,5 à 2 m | 0,9 |
| Nave wall height | `hauteur` | 6 à 25 m | 16,5 |
| Aisle wall height | `hauteurBasCote` | 3 à 14 m | 6,4 |
| Roof slope | `pente` | 0,2 à 1,2 | 0,4 |
| Aisle roof slope | `penteBasCote` | 0 : celle de la nef, ou 0,2 à 1,2 | 0 |
| Supports | `supports` | `piles`, `colonnes` | `piles` |
| Column diameter | `colonne` | 0,3 à 1,2 m | 0,8 |
| Capital | `chapiteau` | `corbeille`, `cubique` | `corbeille` |
| Capital height | `hauteurChapiteau` | 0,3 à 2 m, tailloir compris | 1 |
| Arcade stilting | `surhaussement` | 0 à 1 m, de l'imposte au cintre | 0 |
| Arcade frames | `cadres` | `oui`, `non` ; sans dosseret seulement | `non` |
| Flat ceiling | `plafond` | `oui`, `non` | `non` |
| Pier width | `pile` | 0,5 à 3 m | 1,1 |
| Arcade springing | `naissance` | 1 à 10 m | 3,85 |
| Pilaster projection | `dosseret` | 0 : aucun, ou 0,01 à 0,5 m | 0,15 |
| Impost projection | `imposte` | 0 : aucun, ou 0,01 à 0,3 m | 0,08 |
| Apse diameter | `abside` | 2 à 12 m | 7 |
| Apse height | `hauteurAbside` | 1,5 à 14 m | 6 |
| Apse windows | `fenetresAbside` | 0 à 3 | 3 |
| Aisle windows | `fenetresBasCote` | `oui`, `non` | `oui` |
| Transept | `transept` | `oui`, `non` ; `oui` impose le plafond | `non` |
| Transept projection | `bras` | 0,5 à 10 m, au-delà du bas-côté | 4 |
| Choir length | `choeur` | 2 à 12 m | 6 |
| Crossing springing | `arcCroisee` | 3 à 18 m | 10 |
| Crossing set-back | `retraitCroisee` | 0,1 à 0,6 m | 0,2 |
| Transept apses | `absidiole` | 0 : aucune, ou 1,5 à 5 m | 0 |
| Transept windows | `fenetresBras` | `oui`, `non` | `oui` |
| Gable windows | `fenetresPignon` | 0 à 2 | 0 |
| Lombard panels | `panneaux` | `oui`, `non` ; omis faute de place | `non` |
| Window width | `fenetre` | 0,15 à 2 m | 0,9 |
| Window ratio | `elancement` | 1 à 4 ; fenêtres hautes et façade | 3,2 |
| Lower window ratio | `elancementBas` | 1 à 4 ; bas-côtés, murs de bout, abside | 2 |
| Clerestory sill | `appuiHaut` | 2 à 20 m | 10,9 |
| Aisle window sill | `appuiBasCote` | 0,5 à 12 m | 3,4 |
| Window splay | `ebrasement` | 1 à 2,5 | 1,7 |
| Portal width | `portail` | 0,8 à 4 m | 2 |
| Portal orders | `ressauts` | 0 à 3 | 2 |
| Tympanum | `tympan` | `oui`, `non` ; omis si le passage serait trop bas | `non` |
| Sanctuary steps | `marches` | 0 à 3 | 2 |
| Door leaves | `vantaux` | `ouverts`, `fermes`, `non` ; ouverts, omis faute de place pour pivoter | `non` |
| Glazing | `vitrages` | `oui`, `non` | `non` |
| Buttress projection | `saillie` | 0 : aucun, ou 0,01 à 1 m | 0,3 |
| Roof framing | `charpente` | `oui`, `non` ; contrefiches comprises, omises faute de hauteur | `oui` |
| Ridge tiles | `faitieres` | `oui`, `non` | `oui` |
| Cornices | `corniche` | `oui`, `non` | `non` |
| String courses | `bandeaux` | `oui`, `non` | `non` |
| Opening surrounds | `encadrements` | `oui`, `non` | `non` |
| Quoins | `chaines` | `oui`, `non` | `non` |
| Segments | `segments` | 32 à 512, au multiple de 8 supérieur | 96 |
| Materials | `materiaux` | `oui`, `non`, `textures` | `oui` ; la page s'ouvre sur `textures` |

Un réel non fini reprend son défaut, une valeur hors bornes est ramenée à la borne, une saillie entre 0 et 0,01 m est portée
à 0,01 m. Un refus vide le maillage ; `LastError ()` en donne « catégorie (sujet) : message ».

Beaucoup de cotes se tiennent : relever la pente ou élargir un bas-côté monte l'appentis, et demande de relever `appuiHaut`,
puis `hauteur`. Aux défauts, `appuiHaut` peut descendre à 8,86 m et la pente monter à 1,05 sans autre changement [M].

## 8. Contrôles

`test/tu_cgarchi_romanesque_basilica.cpp` (44 tests, dont le balayage en 8 parties), `cgarchi-cli/tests/check_romanesque_basilica_commands.py`
(36 contrôles, hors CI), `test/tu_cgarchi_romanesque_uv.cpp` (avec l'église), `cgwasm/tools/check_module.mjs` (matières et refus de la forme dans `maker.wasm`, CI). Contrôles
communs avec l'église : `test/romanesque_mesh_checks.h`, `test/romanesque_matter_checks.h`.

- Mur à arcades : volume et aires de parement analytiques, avec et sans `sousToit` ; mêmes baies que `cloches` ; clés
  incomplètes ou impossibles refusées.
- Fermeture de chaque pièce, aucune superposition coplanaire, symétrie nord-sud des sommets et des matières, rien au-dessus du
  dessous des toits ; douze jeux de réglages.
- Cotes par défaut, une arcade ouverte jusqu'au sol et deux fenêtres par travée et par côté, effet de chacun des 54 réglages.
- Matières vues, par un rayon vertical depuis des points espacés de 0,3 m au plus : pas de moellon dans la nef, les bas-côtés
  ni l'abside, pas d'enduit dehors ni sous le ciel ; limites entre enduit et moellon toujours cachées. Ces contrôles sont vus en
  échec sur un parement mal rangé et sur un modèle privé d'un appentis.
- Charpente : comme l'église, et dosserets au contact des entraits. Sans elle, seul le dessus des 16 dosserets change ; GLB
  identiques à l'octet à ceux d'avant la charpente, 9 réglages [M].
- Décor : contrôles de l'église, huit jeux de réglages avec et sans charpente ; aux défauts, et aux 13 réglages comparés, GLB identiques à
  l'octet à ceux d'avant le décor [M]. Encadrements et chaînes : contrôles de l'église, rayons à travers les 28 baies et devant le portail compris, 24 jeux de réglages, et 80 tirages de nefs étroites
  à grand portail et bas-côtés bas : 71 maillages, dont 17 aux chaînes de façade raccourcies [M].
- Vantaux et vitrages : contrôles de l'église, sur tout le balayage, et cotes de quatre réglages, pour les trois poses ; ils n'ajoutent que leurs pièces ; leur course, contre les dosserets, les tailloirs et les entraits, est mesurée sur le maillage, dans le balayage et huit réglages. À `non`, les défauts : GLB identiques à
  l'octet à ceux d'avant [M].
- Tuiles faîtières : contrôles de l'église, quatorze réglages et tout le balayage. Avec `charpente = non` et `faitieres = non` : GLB identiques à l'octet à ceux d'avant, 13 réglages ; avec la charpente, les
  mêmes triangles, au bit près, plus douze par contrefiche [M].
- Contrefiches, 21 jeux de réglages et tout le balayage : chaque demi-ferme est retrouvée sur le maillage, et la sienne jugée contre son entrait et son arbalétrier mesurés. Tracé, section, bouts pris
  dans les deux bois ; par des points sur chaque face, dans aucune autre pièce, mur excepté sous le dessus de l'entrait ; absente si, et seulement si, il y a moins de 0,60 m au nu du mur entre
  les deux bois, des deux côtés. Vu en échec sur une contrefiche montée, glissée, ou changée de ferme.
- Coupe : rapports de RB-37 mesurés sur le maillage ; vus en échec sur une nef de 13 m.
- Sanctuaire : hauteur et giron de chaque marche lus dans l'axe, sol continu d'un mur à l'autre par plus de 1 000 points, pour 0 à 3 marches et deux finesses ; sans ces pièces, l'édifice est identique.
- Linteau et tympan : contrôles de l'église, douze réglages, pour les trois états des vantaux ; vu en échec sur un tympan monté de 0,1 m.
- Avec `hauteur=13 appuiHaut=9.1 elancementBas=2.4 marches=0 tympan=non`, GLB identique à l'octet à celui d'avant ces réglages, sans et avec tout le décor [M].
- Un refus par contrainte (37), sujet et motif compris ; limites exactes de C1, C7, C8 et C14, cotes au dixième.
- Balayage, en 8 parties indépendantes : bornes de chaque réglage, puis 1 500 tirages à graine fixe ; 419 maillages, dont 323 avec charpente, 409 avec décor, 344 avec des encadrements, 76 à colonnes (27 à chapiteau cubique), 43 plafonnés, 70 avec des cadres et 62 sans fenêtre aux bas-côtés,
  tous fermés, 1 141 refus, tous des contraintes de la grammaire [M].
- Colonnes : cotes des deux modèles régionaux lues sur le maillage et bornées à quelques centimètres de leur source ; chaque pièce d'une colonne porte la suivante, dans l'axe de la file ; rayons à travers chaque arcade ; aucune superposition coplanaire ; balayage compris. Vu en échec sur un fût raccourci de 1 cm, une colonne avancée de 2 cm, une colonne poussée dans l'arcade, une arcade sans surhaussement.
- Chapiteau cubique : fermé, points de la sphère à 10⁻⁵ m, écussons demi-circulaires, angle entre faces voisines et écart de normale à la sphère, trois finesses ; vu en échec sur un découpage en hauteurs, plié à 65,8°. Mur ouvert au pied : volume et aires analytiques, clés impossibles refusées.
- Sans fenêtres basses : murs pleins, volume analytique, reste inchangé. Chaque réglage que conseillent C28 et C29 mène à un modèle admis.
- Plafond : place, rives, bois cachés au-dessus, baies libres.
- Aux défauts, GLB identique à l'octet à celui d'avant ces réglages [M].

- Transept (`test/tu_cgarchi_romanesque_transept.cpp`) : place et symétrie de chaque pièce, recalculées des réglages ; un déplacement de 0,5 m de chaque pièce, dans chaque sens de chaque axe, est vu ; un seul toit au-dessus de chaque point, aucun mur au-dessus des toits ; rayons à travers chaque baie et chaque arc ; ni moellon dedans ni enduit dehors ; décor, vantaux, vitrages et faîtières ; cotes de Paulinzella ; un cas par contrainte et chaque conseil essayé ; balayage des cinq cotes du transept, avec et sans les options dont un refus cache une partie du domaine. Balayage de toutes les cotes, à deux cents pas, sur quatre édifices, lancé à la main (`--gtest_also_run_disabled_tests`).

Aucun nombre de faces n'est figé dans les tests.

## 9. Limites

- Charpente : mêmes limites que l'église, épaisseur des murs comprise ; tailloir réglé plus haut que les entraits : il reste contre la pile, sans dosseret sous lui. Demi-fermes : ce que la figure de Choisy montre encore et que le modèle n'a pas est en RB-35.
- Tuiles faîtières : mêmes limites que l'église.
- Pile sans chanfrein ; demi-piles des bouts sans dosseret, alors que FB montre une pile de bout cruciforme.
- Une seule largeur de fenêtre, une seule épaisseur de mur.
- Colonnes : bouts des files en demi-piles plates ; corbeille sans feuillage ; écussons non divisés ; pas d'alternance de piles et de colonnes.
- Le mur nu entre arcades et fenêtres hautes, environ 6 m aux défauts, ne porte ni tribune ni bandeau : le décor est extérieur.
- Transept : de la coupe de la nef seulement ; ni tour de croisée, ni collatéraux du chœur, ni porte aux pignons ; arcs des bas-côtés sans imposte ; élévation des absidioles par convention ; corniche du sommet des bras sans la moulure de la planche 54. Au-dessus du plafond, ni ferme ni chevron à la croisée, et chevrons seuls aux bras et au chœur : invisible de la nef.
- Décor : mêmes limites que l'église ; bandeau du mur est interrompu à 0,14 m de l'abside aux défauts, sans raccord avec le sien (RB-29) ; rien sur le pignon est au-dessus. Encadrements dehors seulement ; portail et arcades nus.
- Vantaux et vitrages : mêmes limites que l'église. Aucune porte secondaire. Fenêtres hautes vitrées comme les basses (RB-33).
- Le jeu minimal de 0,10 m est géométrique : un réglage admis n'est pas forcément constructible ni vraisemblable.
- Joint du mur d'abside et du couronnement, triangles de la face cachée du couronnement, `meshData` et textures :
  mêmes limites que l'église.
- Exactitude sous GCC (contraction FMA) : tests à tolérance, non lancés sous GCC [H].

## 10. À reporter dans debt_cgarchi.md

- conventions RB-9 à RB-22, RB-25, RB-26, RB-28, RB-29, RB-31, RB-34, RB-39 et RB-40 à RB-58 sans source, en tout ou en partie, RB-35 en partie, et RB-6, RB-7 lues sur une seule gravure : à confronter à un relevé de la Basse-Œuvre ;
- une centaine de lignes (estimation) de `let` et de `require` communes aux deux grammaires, faute d'inclusion dans le langage ;
- enveloppes `ParameterizedRomanesqueChurch` et `ParameterizedRomanesqueBasilica` : bornage, écriture des paramètres et
  capture des refus écrits deux fois ;
- demi-fermes sans corbeaux sous les entraits (RB-35) ; pile sans chanfrein ; un seul modèle de fenêtre (§ 9) ;
- `check_romanesque_basilica_commands.py` n'est lancé par aucun job de la CI, comme les autres `check_*.py` ;
- tolérance de normale de 3 × 10⁻³ appliquée à toutes les faces, alors que 15 facettes sur 5 576 la demandent ;
- refus affiché dans la page de l'église : nom interne du réglage et chemin de la grammaire, à remplacer par le libellé du curseur, comme à la basilique (`refusals.js`) ;
- suites prévues, B5 à B7 de l'étude : clochers, fausse tribune.

## 11. Journal

Prédictions de l'étude (§ 6.3) :

| Étape | Prédiction | Résultat | Écart, cause |
|---|---|---|---|
| B0 | église inchangée à l'octet | 6 GLB sur 6 de même sha256 [M] | — |
| B1 | 50 pièces | 50 [M] | — |
| B1 | ≈ 11 200 faces | 11 156 [M] : les 11 148 de l'essai et 8 pour les deux lignes `sousToit` | − 0,4 % |
| B1 | 15 à 25 % des tirages donnent un maillage | 13 %, 206 sur 1 548 cas, bornes comprises [M] | Sous la fourchette. Autre tirage que l'essai : réels à ± 40 % du défaut, un sur cinq dans tout le domaine, entiers dans tout le leur |
| B3 | 4 fichiers de test cggraph à modifier | 4 [M] | S'y ajoutent trois suites cgarchi : catalogue de l'église, vue par élément, matières |

- **2026-12-28** — Première version, lots B0 à B4. Choix de l'utilisateur : grammaire séparée, pente 0,4, une abside, pas de
  clocher, dosserets de 0,15 m réglables à 0.
- **2026-12-28** — Écarts à l'étude : `sousToit` est une hauteur, non une ligne brisée ; C3 n'a pas de `require`, le domaine de
  `naissance` la tenant ; C19 et les saillies minimales ajoutées ; `fenetresAbside` est un réglage.
- **2026-12-28** — Mutations volontaires, sources restaurées et comparées par sha256 : 18 essayées, 18 rouges (deux clés de
  `roman.mur`, partage des parements, trois contraintes desserrées, tolérance nulle, mur décalé de 5 mm, solin à fleur, contreforts
  dans l'appentis, anneau de l'abside, seuil des arcades, tailloir tronqué, défaut changé, enveloppe). La ligne de partage montée de
  0,15 m au-dessus de sa cote n'est vue que par sa cote : elle reste cachée, derrière le solin.
- **2026-12-28** — Symétrie des matières : les appuis gauches des fenêtres de l'abside, plus grandes que celles de l'église,
  demandent une tolérance de normale plus large (3 × 10⁻³ au lieu de 10⁻³ sur le cosinus).
- **2026-12-28** — Textures : troisième valeur de `materiaux` (journal de l'église).
- **2026-12-28** — Charpente de la nef et des bas-côtés, C20 à C23 (journal de l'église).
- **2026-12-29** — Corniches et bandeaux, absents par défaut (journal de l'église).
- **2026-12-29** — Encadrements et chaînes d'angle, absents par défaut ; rayons à travers chaque baie, contrôle qui manquait (journal de l'église).
- **2026-12-29** — Chaînes de la façade écartées du portail (RB-31 ; journal de l'église).
- **2026-12-29** — Vantaux et vitrages, absents par défaut (journal de l'église).
- **2026-12-29** — Course des vantaux mesurée contre les piles et les entraits ; joints des planches fermés (journal de l'église).
- **2026-12-29** — Contrefiches des demi-fermes et tuiles faîtières, présentes par défaut (RB-35, RB-36 ; journal de l'église).
- **2026-12-30** — Verre translucide (RM-68 ; journal de l'église).
- **2027-01-01** — Lot R1a, basilique du Beauvaisis : mur de nef à 16,5 m, fenêtres hautes à 10,9 m et de rapport 3,2, fenêtres basses de rapport 2,0, sanctuaire relevé de deux marches, tympan en option. Journal dans `regional_churches_plan.md`.
- **2027-01-01** — Lot R4 : colonnes, chapiteau cubique, pente propre des appentis, surhaussement, cadres, plafond, fenêtres des bas-côtés en option (RB-40 à RB-48, C26 à C30) ; modèles de Santi Apostoli et de Paulinzella. Journal dans `regional_churches_plan.md`.
- **2027-01-02** — Lot R6 : transept en option (RB-49 à RB-58, C31 à C38), modèle de Paulinzella complété. Journal dans `regional_churches_plan.md`. Le balayage à deux cents pas a trouvé trois défauts que celui à douze ne voyait pas, chacun gardé par un cas permanent : vitrage d'absidiole devant les pierres de son encadrement (`epaisseur` = 0,575), montants des cadres au nu des tailloirs (`imposte` = 0,045 ; défaut antérieur à R6), impostes de la croisée au niveau des bouts de file ou du bandeau (`arcCroisee` = 6,3 et 9,3). La revue en a trouvé quatre autres, gardés de même : chaînes d'angle d'un bras court dans l'appentis (`bras` < 1 m sans fenêtre, domaine que le refus de C36 cachait au balayage), flanc d'une imposte de croisée au plan d'un jambage (`imposte` = 0,3), son bout au bord d'un montant (`pile` = 6 `imposte`), toit d'absidiole au-delà de l'angle du bras (C34).
