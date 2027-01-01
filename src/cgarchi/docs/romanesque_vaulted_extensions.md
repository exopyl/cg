# Église romane voûtée : arcs brisés, façade poitevine, absidioles, voûtes d'arêtes

Plan d'exécution. Suite de `romanesque_vaulted_implementation.md` (V1 à V28, RV-1 à RV-21) et de
`romanesque_vaulted_finishes_belfry.md` (V29 à V32, RV-22 à RV-33). Contraintes à partir de **V33**, conventions à partir de **RV-34**.

Statuts. Sources : **[T]** texte, **[F]** mesuré sur une figure, **[D]** déduit ; « README » = `Architecture/Roman/README.md`.
Dépôt : **[V]** lu dans le code ; **[M]** calculé ou exécuté pour ce plan (§ 9) ; **[H]** supposé, à vérifier à l'étape.

État de départ : `main`, `ab53188` [V]. Grammaire `romanesque-vaulted/v2`, 37 réglages, 843 pièces, 72 186 faces aux défauts [M].

**État des lots** : **A, B, C et D exécutés** (45 réglages ; résultats et écarts au § 10).

## 1. Décisions

| # | Décision | Motif et source |
|---|---|---|
| D1 | **Les quatre ajouts sont inactifs par défaut.** Aux défauts, GLB identique à l'octet | Contrainte de la demande. Activer un ajout par défaut est un choix soumis au § 8 |
| D2 | Trois réglages de brisure, séparés : fenêtres, portail, grandes arcades. Même convention que `brisure` (rayon / largeur ; 0,5 = plein cintre ; 1 = tiers-point) | En Anjou-Poitou l'usage diffère selon la baie : grandes arcades fin XIIe s., portails vers 1150, fenêtres sans date [T, README § 8.3] |
| D3 | Restent en plein cintre : arc triomphal, arcs des absidioles, baies de cloches, arcatures de façade, arêtes et leurs doubleaux | Arcs du chevet : même cintre que leur cul-de-four, sphérique. Arcatures en plein cintre à Cluny [T, README l. 2061] ; pour le Poitou, convention |
| D4 | Arcs brisés d'une même baie : **centres communs**, rayons décalés (arcs parallèles), et non homothétiques | Épaisseur constante des claveaux et des ressauts ; au plein cintre, redonne les arcs concentriques actuels |
| D5 | Les terminaux reçoivent l'**écart `c` du centre à l'axe, en mètres**, pas la brisure | Deux arcs parallèles ont le même `c` et des brisures différentes. À 0,5, `c = h (2 x 0,5 - 1) = 0` exactement [M] : la valeur 0 prend le chemin actuel |
| D6 | Arc brisé : nombre **pair** de claveaux, joint vertical à la clef | README l. 1528-1529 [T] |
| D7 | Façade poitevine : un seul réglage à deux choix, écrit **dans la grammaire seule**, avec les terminaux existants | Essai exécuté [M] : aucune pièce ouverte, 0 m2 coplanaire visible, aucune pièce flottante, avec et sans tour |
| D8 | La façade poitevine est admise avec la tour : registre haut et portail sur la tour, registre bas sur les bouts des bas-côtés | Rien ne l'interdit géométriquement [M] : pas de refus à motiver |
| D9 | Absidioles : murs et toits **interpénétrés** avec ceux de l'abside, sans opération booléenne | Aux défauts, les murs se recouvrent de 0,45 m [M] : c'est le massif commun de trois absides de front. Les vides ne sont jamais entamés (V35) |
| D10 | Ouvertures des absidioles par le groupe `arcades` de `roman.mur`, pas par une généralisation de `door` | Évite de réécrire l'entaille du pied, faite pour une seule porte (`romanesque_wall.cpp`, l. 531-690). Le pied du mur est descend de `ancrage`, comme aux murs de nef |
| D11 | Voûte d'arêtes : **nouveau terminal `roman.aretes`**, pas `gothique.voute` | `BuildVault` exige nervures, clef et bombement, et rend des quartiers bombés [V] ; Saint-Savin a des « berceaux exactement cylindriques » [T]. Le relief de pierre refuse en outre toute pièce `gothique.*` [V] |
| D12 | `roman.aretes` construit **une file entière de travées en un seul volume** | « Aucun ressaut n'interrompt la continuité de l'intrados » [T] ; ni face interne ni joint entre travées |
| D13 | Lunettes de **même rayon** que le berceau, clefs de niveau ; le surplus de travée reste en berceau | Arêtes planes, en diagonale ; règle de la travée à peu près carrée. Le surplus (1,50 m aux défauts) tombe au droit de la pile (1,10 m) |
| D14 | Trois choix : demi-berceaux, arêtes sans doubleau (Saint-Savin), arêtes avec doubleaux (Notre-Dame de Poitiers, Chauvigny) | Les deux dispositions d'arêtes sont attestées [T] |
| D15 | Hauteur des voûtes d'arêtes **déduite**, sans réglage | Aussi haut que le toit le permet, sans dépasser la naissance de la nef, qu'elles contrebutent |

## 2. Réglages

Huit de plus : 37, puis **40, 41, 44, 45** à la fin des lots A, B, C et D. Nouvelles clés facultatives des terminaux : `Key (nom, unité, false)`.

| Lot | Nom affiché | Clé | Domaine | Défaut | Place |
|---|---|---|---|---|---|
| A | Arcade pointedness | `brisureArcades` | 0,5..1 | 0,5 | après Arcade springing |
| A | Window pointedness | `brisureFenetres` | 0,5..1 | 0,5 | après Window splay |
| A | Portal pointedness | `brisurePortail` | 0,5..1 | 0,5 | après Portal orders |
| B | Facade | `facade` : `nue` (Plain), `poitevine` (Poitevin) | choix | `poitevine` (`nue` à la livraison du lot B ; R1c) | dans « Finitions », après Cornices |
| C | Aisle apses | `absidioles` : `oui`, `non` | choix | `non` | après Apse windows |
| C | Aisle apse diameter | `absidiole` | 1,2..4 m | 2,4 | suivant ; sans effet si `non` |
| C | Aisle apse height | `hauteurAbsidioles` | 2..12 m | 6,6 | suivant ; sans effet si `non` |
| D | Aisle vaults | `voutesBasCotes` : `demiBerceaux` (Half-barrel), `aretes` (Groin), `aretesDoubleaux` (Groin with ribs) | choix | `demiBerceaux` | après Vault pointedness |

`brisureFenetres` commande les fenêtres des bas-côtés, des bouts, de la façade, de l'abside et des absidioles. `brisurePortail` commande
aussi le passage derrière la tour, qui a la même ouverture.

## 3. Lot A : arcs brisés

### 3.1 Formules

Ouverture de demi-largeur `h`, brisure `b` ; contour parallèle à la distance `d` (ébrasement, ressaut, claveau, verre ; `d` signé).

    ecart(h, b)      = h * (2 * b - 1)                 -- c, du centre à l'axe
    rayon            = h + c + d                       -- même c pour tout d
    fleche(h, b)     = h * sqrt(4 * b - 1)
    flecheA(h, b, d) = sqrt((h + c + d)^2 - c^2)
    gain(h, b, d)    = flecheA - fleche                -- >= d
    distanceSous(h, b, g) = sqrt((fleche + g)^2 + c^2) - h - c   -- inverse : d dont le gain est g
    naissance        = appui + hauteur - fleche(h, b)  -- la hauteur d'une baie reste mesurée à la clef

| Baie aux défauts [M] | b = 0,5 | 0,71 | 1 |
|---|---|---|---|
| Fenêtre, h = 0,40 : flèche | 0,400 | 0,543 | 0,693 |
| Fenêtre, ébrasement d = 0,28 : gain à la clef | 0,280 | 0,289 | 0,310 |
| Portail, h = 1 : flèche | 1,000 | 1,356 | 1,732 |
| Portail, ressauts d = 0,44 : gain | 0,440 | 0,456 | 0,494 |
| Arcade, h = 1,75 : flèche | 1,750 | 2,374 | 3,031 |
| Arcade, clef, naissance à 9,6 | 11,350 | 11,974 | **12,631 : refusée par V4** |

**Le gain dépasse `d`.** Toute expression qui prend aujourd'hui `elargissement`, `ressauts * ressaut` ou `hArc` pour une hauteur *à la clef*
doit prendre `gain`. Garder `elargissement` latéralement et à l'appui. Réciproquement, une place libre *au-dessus de la clef* se convertit en épaisseur
de claveau par `distanceSous`.

Dans la grammaire, `fleche` est déjà le nom du couronnement de la tour : la fonction s'y appelle `flecheArc`.

**Ébrasement.** Les sommets `j` de deux contours ne sont plus sur un même rayon : l'angle à la clef, `acos(c / rayon)`, dépend de `d`. Le lien
indice à indice reste valable [M] : sur 702 combinaisons (h de 0,075 à 1 m, b de 0,5 à 1, d de 0,01 h à 1,5 h, 8 à 128 segments), aucun triangle
de bande ne se replie. Le sommet `n / 2` est toujours la clef, `n` étant pair (segments multiples de 8).

**Claveaux.** Égaux à l'intrados sur chaque branche ; flancs vers le centre de leur branche, joint vertical à la clef : les deux pierres de tête sont donc
plus larges à l'extrados, environ du double. `nClaveaux` reste tel quel à 0,5. Sinon `max(6, 2 * round(s / pas))`, `s` étant la longueur d'une moitié d'extrados. Sans
trigonométrie : `s = corde * (1 + (corde / rayon)^2 / 24)`, juste à 2,5 % près [M], ce qui suffit à un compte.

**Jambage le plus court** : `elancement = 1` et `brisureFenetres = 1` laissent 0,107 m sous la naissance [M] : baie valide.

### 3.2 Ce qui dépend du cintre

| Élément | Changement |
|---|---|
| `roman.mur` | clés `ecartFenetres`, `ecartPortail`, `ecartArcades` (m ; absentes = 0). Écart donné sans son groupe : refus |
| `roman.abside` | clé `ecartFenetres` |
| `roman.claveau` | clé `ecart` ; `nombre` impair refusé si `ecart > 0` ; joint médian vertical ; flancs dirigés vers le centre **de leur branche** |
| `roman.panneau` (verre, barlotières, planches, traverses) | clé `ecart` ; `UnderArch` coupe par les facettes des deux branches : intersection de deux disques, convexe |
| `roman.archivolte` | clé `ecart` ; les deux branches se rejoignent à l'onglet dans le plan vertical de l'axe |
| `roman.linteau`, `roman.tympan` | **rien** : l'église voûtée n'en a pas, et Poitou-Saintonge s'en passe [T] |
| Vantaux | `zCintreVantail = hPortail - fleche` ; traverses du cintre aux mêmes fractions de la **flèche** (et non de `demiPortail`) ; rayon du vantail : même `c` |
| `horsBaie` (modillons de l'abside) | `norme(max(0, d - demiModillon) + c, dz) >= rayon + jeuDecor` ; redonne l'actuelle à `c = 0` |
| UV | `BayUv` : champ `offset` (0 par défaut) ; par branche, centre décalé de ± `offset`, V = longueur d'arc depuis la naissance. La branche se choisit par l'abscisse du **centre** de la face |
| Relief de pierre | aucun changement : les nappes lisent les contours du maillage [V, A3] |

### 3.3 Contraintes

Messages conservés, expressions corrigées : V4, V10, V19, V23, V24.

| | b = 0,5 | 0,71 | 1 | Borne [M] |
|---|---|---|---|---|
| V10, clef intérieure + jeu | 8,380 | 8,389 | 8,410 | 9,500 |
| V23, clef du ressaut extérieur + jeu | 4,540 | 4,555 | 4,594 | 8,120 |
| V24, fenêtre de façade + jeu | 11,180 | 11,189 | 11,210 | 12,600 |
| V4, clef des arcades + jeu | 11,450 | 12,074 | **12,731** | 12,600 |

Aucune contrainte nouvelle. Aux défauts, V4 admet une clef à 12,50, donc `brisureArcades` jusqu'à **0,936** [M] ; au-delà, elle répond
« grandes arcades plus hautes que la naissance du berceau ».

### 3.4 C++

- `romanesque_wall.{h,cpp}` : `ArchedBay::centerOffset = 0.0`. `UnitArch` inchangée, appelée si l'écart est exactement nul ; sinon fonction nouvelle, moitié gauche image exacte de la droite, clef en `x = 0`. Concerne `StageContour`, `OffsetArch`, `SplayedWindow`, `StraightBay`, `RecessedPortal` ; dans `ApseWallMesh`, `archAt` et le contrôle sous le sommet du mur prennent la vraie flèche.
- `shape_grammar_roman.{h,cpp}` : clés du § 3.2, en-tête tenu à jour ; `romanesque_uv.{h,cpp}` : `BayUv::offset`.
- Ne pas inclure `gothic_arc.h` : il inclut `romanesque_wall.h` [V], l'inverse ferait un cycle.
- En-tête de `parameterized_romanesque_vaulted.h` : « baies et arcades en plein cintre » devient faux.

## 4. Lot B : façade poitevine

### 4.1 Composition

Aucune source ne cote une arcature de façade poitevine. Le README donne une façade « entièrement couverte de sculptures » [T] et les
façades surchargées du Poitou [T] ; les cotes de bandeaux, de colonnettes et d'arcatures viennent d'ailleurs. **La composition est une convention (RV-38).**

| Pièce | Cote | Statut |
|---|---|---|
| Banc | 0,42 m de haut, saillie 0,15 | hauteur 0,40-0,45 [T] ; saillie : convention |
| Colonnettes | 2,00 m au plus, base et chapiteau compris ; fût de 0,16 m | 2,00 [T] ; 0,16, six pouces, aux portes [T] |
| Base, chapiteau, profils | ceux du portail de l'église rurale | RM-47, RM-51 |
| Tailloir | 0,26 x 0,08 m, saillie 0,123 | convention |
| Arcature | entraxe le plus près de 1,05 m ; rouleau de 0,10 m, en saillie de 0,10 | entraxe 1,07 à Tuscania [F] ; rouleau : convention |
| Bandeaux | 0,20 m ; saillie 0,62 et listel 0,32 fois la hauteur ; dessus horizontal | [T] et [F] |
| Portail | une colonnette par ressaut et par côté, imposte, archivolte à boudin | RM-47 à RM-49, mêmes cotes ; ressaut de 0,22 m, identique [V] |

Colonnettes engagées à mi-fût dans le nu : leur dé (0,11 m de saillie, autant dans le mur : sa base y tient) porte sur le bandeau (0,124 m). Rien ne porte à faux.
Le dé de bout d'un rang est à 0,05 m d'un contrefort ou de la tour, à 0,10 m d'un angle libre ; son tailloir, plus large, à 0,03 et 0,08 m. Les arcs sont donc entiers. Bandeaux et bancs, eux, touchent le contrefort sans y entrer.

Aux défauts [M] :

- **registre bas**, de chaque côté, entre le contrefort de nef et celui d'angle (|y| de 3,45 à 6,70) : trois arcs sur banc, naissance à 2,50 m ;
- **bandeau bas** : dessus à `zPortailExt + 0.3 + 0.2` = 4,94 m, sur toute la largeur, arrêté aux contreforts ; un cordon s'arrête contre un contrefort [F] ;
- **registre haut**, au-dessus du portail : cinq arcs, de 4,94 à 7,5 m environ ;
- **bandeau haut** : dessus à l'appui de la fenêtre de façade, 8,40 m, au centre seulement ; sur les côtés il couperait l'encadrement des fenêtres de bout.

Avec tour : registre haut, bandeaux et portail passent sur la face ouest de la tour (six arcs) ; registre bas et bandeau bas restent sur la façade, de la tour au contrefort d'angle.

### 4.2 Règles

- **Le décor ne refuse aucun réglage** (principe de RM-40) : un registre est omis si ses colonnettes auraient moins de 1,00 m, si son panneau ne tient pas un arc de 0,70 m d'entraxe, ou s'il passe à moins de 0,05 m d'une baie ; un bandeau, de même. Seule exception aux 0,05 m : le bandeau haut, dont le dessus **est** l'appui de la fenêtre de façade.
- Le bandeau bas du milieu n'est émis que s'il porte des colonnettes ou continue ceux des bouts : seul, il ferait un trait sous le bandeau haut.
- Hauteur des colonnettes : `min(2, place sous le bandeau haut)`. Le bandeau bas suit la clef extérieure du portail, brisé ou non (`gain`, lot A).
- **`saillie = 0`** : plus de contreforts pour séparer les panneaux. L'essai à trois bandeaux jointifs montre **0,030 m2 de faces coplanaires visibles** [M]. Émettre alors un seul bandeau d'un angle à l'autre. Cette surface vient du recouvrement de 0,02 m de l'essai ; bout à bout, les bandeaux n'en laissent pas.
  Les panneaux se partagent alors le mur au droit des murs de nef ; ceux des bouts commencent à 0,05 m de l'imposte si elle va plus loin. Les fenêtres de bout sont toujours au-delà [M, 1 212 réglages admis sur 5 000 tirés]. Avec la tour, le bandeau reste en trois morceaux, dans deux plans.
- Les pièces s'ajoutent **après** les cloches : les rangs actuels ne bougent pas.

### 4.3 Comptes

| | Pièces |
|---|---|
| Essai aux défauts, sans le portail [M] | 843 + 87 = **930** ; 82 310 faces |
| Essai avec tour, sans le portail [M] | 1 053 + 93 = **1 146** ; 93 818 faces |
| Portail : 4 colonnettes de 4 pièces, 2 impostes, 2 archivoltes | + 20, soit **950** et **1 166** [M] ; 86 122 et 97 630 faces |
| `saillie = 0`, sans et avec tour [M] | 948 et 1 170 |

C++ : réglage (`parameterized_romanesque_vaulted.*`), et une correction des UV de `roman.archivolte` (§ 11).

## 5. Lot C : absidioles

### 5.1 Géométrie

Axe de chaque bas-côté, `yAxe` = 5,05. Rayon intérieur `r` = 1,20, extérieur `re` = 2,20 ; arc ouvert de rayon `ra = r - 0.25` = 0,95 ; naissance `H` = 6,60.
Chevet à trois absides de front : Autun, Saint-Généroux [T], sans cote : diamètre et hauteur sont des conventions (RV-40).

    zAbsidiole = max(H + r * secante + 0.3, H + re * pente + tuile + 0.1)       -- règle de l'abside : 8,484
    appui      = min(H - 0.3 - gain(demiJour, b, elargissement) - hFenetre,     -- 3,62 : règle de l'abside
                     max(place, elargissement + 2 * jeu))                       -- 3,33 : retenu aux défauts
    place      : appui dont l'arc d'encadrement tient sous les modillons

- Une fenêtre dans l'axe, aux cotes des autres ; aucune si `fenetresAbside = 0`. Elle remplace la fenêtre est du bas-côté, avec son encadrement et son vitrage.
- **Appui.** À 3,62 m, l'arc d'encadrement n'a pas sa place sous les modillons, et les deux fenêtres restaient nues à côté de celles de l'abside. Il descend donc à 3,33 m, avec ou sans finitions, sans jamais resserrer V36 bis.
- **Mur est**, si `absidioles = oui` : pied des contours à `-ancrage`, hauteur du portail augmentée d'`ancrage`, pas de groupe `fenetres`, groupe `arcades` en ± `yAxe`, appui à `-ancrage / 2`, largeur `2 * ra`, hauteur `H + ra + ancrage / 2`.
- **Enduit du parement est, entre `ra` et `r`.** Vu du dedans de l'absidiole, il serait en moellon : `outerInset` ne sert que l'arc triomphal [V]. Une plaque d'enduit de 0,04 m le couvre : deux boîtes et une `roman.archivolte("est", "enduit")`, rayon intérieur `ra - 0.002`, extérieur `r + 0.05 + 0.02 * r`, entrées de 0,03 m dans le mur est. À `ra + 0.002`, une tranche de moellon de 2 mm restait nue ; le second terme couvre la flèche des facettes. 0,04 m dépasse la saillie des pierres imprimées (0,02 m).
- Pied du mur de l'absidiole : 0, comme l'abside. Les deux dessous se recouvrent dans un même plan, caché par la dalle. `CoplanarOverlap` les compte pourtant (7,1 m² aux défauts) : les tests des absidioles ne retiennent que les faces à découvert.
- **Corniche** : tablette et modillons de l'abside. Un modillon d'absidiole à moins de `rAbsideExt + 0.05` de l'axe de l'abside est omis. Les deux murs se croisent à y = 3,12, soit l'azimut 71 degrés de l'abside et 61 de l'absidiole, vers l'axe [M]. Ceux de l'abside sont tous au-dessus du toit de l'absidiole (V37). Azimuts sans sinus dans la grammaire : développement du sinus de l'angle moitié, à 1e-6.
- **Ordre des pièces** : les absidioles et leurs finitions viennent après toutes les autres, pour que les rangs des pièces communes ne changent pas.

### 5.2 Contraintes

Seulement si `absidioles = oui`.

| | Condition | Sujet et message | Défauts [M] |
|---|---|---|---|
| V33 | `r + debordAbside <= basCote / 2` | `absidiole` « absidioles plus larges que le bas-cote, debord du toit compris » | 1,50 <= 1,55 |
| V34 | `demiEbrase + jeu <= 0.866 * r` et `demiEbrase <= ra`, si fenêtre | `absidiole` « absidioles trop etroites pour leur fenetre » | 0,78 <= 1,039 ; 0,68 <= 0,95 |
| V35 | `rAbside + re + debordAbside + jeu <= yAxe` | `abside` « absidioles prises dans le vide de l'abside » | 4,90 <= 5,05 |
| V36 | `H + ra + jeu <= naissanceBas` (lot D : `zN`) | `hauteurAbsidioles` « arcs des absidioles plus hauts que la naissance des voutes des bas-cotes » | 7,65 <= 9,50 |
| V36 bis | `appui - elargissement >= 2 * jeu`, si fenêtre | `hauteurAbsidioles` « absidioles trop basses pour leur fenetre » | 3,34 >= 0,20 |
| V37 | si les deux toits, débords compris, peuvent se toucher (`yAxe < rAbsideExt + re + 2 * debordAbside`) : `zAbsidiole - pente * max(0, yAxe - rAbsideExt - saillieTabletteAbside) + jeuDecor` sous les modillons de l'abside, posés ou non (sous son égout s'ils n'ont pas leur place) : aucune finition n'est cause d'un refus | `hauteurAbsidioles` « toit des absidioles au-dessus de la corniche de l'abside » | 7,43 <= 8,28 |
| V38 | deux ou trois fenêtres à l'abside : du milieu de la plus proche, au nu du mur, à l'axe de l'absidiole `>= re + debordAbside + demiJour + arcVoulu(fenetre)`, encadrements posés ou non | `fenetresAbside` « fenetres de l'abside masquees par les absidioles » | 3,58 >= 3,14 |

V15 (« abside devant les fenetres est des bas-cotes ») ne vaut que sans absidioles.
Aux défauts, `absidiole` va de **1,86 à 2,50 m** et `hauteurAbsidioles` de **3,46 à 7,44 m** [M]. Elle s'ouvre avec `basCote` et `fenetre`.
Bornes relevées sur la CLI [M] : 1,8600 à 2,5000 m ; 3,4600 à 7,4473 m, et jusqu'à 7,6417 à 1,86 m.

**Borne basse** : l'ébrasement tient dans 60° de part et d'autre de l'axe (RV-51), 45° à l'abside, et ne dépasse pas la largeur de l'arc ; aux défauts, c'est l'arc qui
décide, et 60° au-delà de 0,87 m de demi-ébrasement. **Borne haute** : V33 garde l'égout de l'absidiole dans la largeur du bas-côté ; un débord propre de 0,2 m, au lieu de
0,3, donnerait 2,70 m [H], non mesuré.

### 5.3 C++

- Clé facultative **`centreY`** (m, 0) sur `roman.abside`, `couronnement`, `anneau`, `corbeau`, et sur `claveau`, `piedroit`, `panneau` quand leur face est `abside` (refusée sinon).
- `ConeUv` et `DomeUv` reçoivent `centerY`. `CylinderUv` l'a déjà, et le relief de pierre le compare déjà [V].
- `roman.sol` : clés groupées `axeLateral` et `rayonLateral`. Le contour suit le grand arc jusqu'à sa rencontre avec l'arc latéral, puis celui-ci, puis la droite est. Une seconde dalle ferait des faces coplanaires visibles : rayons 4,10 et 3,00 pour un entraxe de 5,05. Disques disjoints : deux saillies séparées.

## 6. Lot D : voûtes d'arêtes

### 6.1 Formules

Une file de bas-côté, d'axe `y0`, demi-largeur `R = basCote / 2`, naissance `zN`, lunettes d'axes `xk`. Avec `u = min |x - xk|` et `v = |y - y0|` :

    intrados(x, y) = zN + sqrt(R^2 - min(u, v, R)^2)
    extrados(x, y) = zN + sqrt((R + e)^2 - min(u, v)^2)            e = epVoute = 0.3
    emprise        : x de -xInt - prise à xInt + prise ; v jusqu'à R + prise ; prise = 0.05
    zClef          = min(naissance, sousToit(yBInt + prise) - e - jeu) ;  zN = zClef - R

L'intrados est le **plus haut** des deux berceaux. De même rayon, ils se coupent sur `u = v` : deux ellipses planes, en diagonale sur le plan.
Aux défauts [M] : `zClef` = **12,084**, `zN` = **10,534**, à 0,10 m sous le toit au point le plus serré ; c'est le toit, non la nef, qui limite.

**Maillage.** En bandes, `n` facettes par quart de cercle. Par travée, chaque lunette donne des bandes qui vont du mur à l'arête, et le berceau des
bandes qui courent d'une arête à la suivante. Chaque bande est plane. Une bande qui finit en pointe donne un triangle, pas un quadrilatère nul.
Une grille régulière `x` par `y` est **à proscrire** : juste, mais à 14 792 faces par file à 96 segments [M] ; en bandes, 3 552 faces par file [M].
Les sommets de rive sont ceux des deux nappes ; le bord se triangule entre eux.

Volume de référence aux défauts, par intégration : **26,279 m3** par file. Les mêmes formules, maillées : 26,357 à 12 facettes, 26,281 à 64 ;
maillage fermé, sans face nulle, aussi pour une travée carrée de 4,6 m et un bas-côté de 1,5 m [M]. Les facettes, cordes du cercle, descendent de 3 mm au plus sous le cylindre.

### 6.2 Conséquences sur la coupe

| Sujet | Décision |
|---|---|
| Toit unique | inchangé ; la voûte entre de 0,05 m dans les deux murs, sous leur dessus |
| Grandes arcades | les lunettes (3,10 m) sont plus étroites que les arcades (3,50 m) : l'arcade doit rester sous l'intrados. Le point critique est l'un des bouts de l'intervalle, jamais l'intérieur [M, 7 128 cas] : V40 |
| Fenêtres des bas-côtés | sous une lunette : elles peuvent monter plus haut (V10 bis), sans atteindre les modillons |
| Retombées | au nu des murs, au-dessus de la pile, sur la bande de berceau entre deux lunettes |
| `aretesDoubleaux` | doubleau en plein cintre de rayon `R - doubleau`, large de 0,60 m, entré de 0,05 m dans la voûte ; une colonne à chaque mur, montée à `zN` : un dosseret, large de 0,50 m, ne porterait pas son pied |
| Mur de nef | son parement du bas-côté est en enduit jusqu'en haut : le dos de la voûte ondule, et nulle horizontale ne se cacherait dans son épaisseur (RV-49) |
| `aretes` | ni arceau, ni colonne, ni dosseret dans les bas-côtés |
| Façade, chevet | le berceau y meurt comme aujourd'hui ; les arcs des absidioles sont bornés par `zN` (V36) |
| `naissance`, `brisure` | ne changent que la nef ; `naissance` borne encore `zClef` |

### 6.3 Contraintes

V7, pour son dos de demi-berceau, et V8 ne valent que pour les demi-berceaux ; sa moitié qui garde le rein des murs de nef reste, sous le nom de V7 bis. V39 se place avant V10 bis, pour répondre la première.

| | Condition, si arêtes | Sujet et message | Défauts [M] |
|---|---|---|---|
| V39 | `basCote <= travee` ; avec doubleaux, `basCote + 2 * demiDoubleau <= travee` | `basCote` « bas-cotes plus larges que la travee : voutes d'aretes impossibles » ; « pas de place pour les doubleaux entre les voutes d'aretes » | 3,10 ; 3,70 <= 4,60 |
| V40 | intrados moins arcade `>= 0.02` en `u = 0` et en `u = min(ouverture / 2, R)` | `arcade` « grandes arcades prises dans les voutes d'aretes des bas-cotes » | 0,122 |
| V41 | `zN >= 2` ; une naissance plus haute que `hauteur` est admise, le mur extérieur montant jusqu'au toit derrière la voûte | `hauteur` « murs exterieurs trop bas pour les voutes d'aretes » | 10,534 >= 2 |
| V5 | `naissance - R >= 2` au lieu de `naissance - basCote >= 2` | `naissance` « naissance trop basse » | 11,05 |
| V7 bis | `sousToit(yExt) - naissance - rein >= jeu` | `hauteur` « rein des murs de nef pris dans le toit » | 1,65 |
| V10 bis | clef intérieure `+ jeu <= min(zN + sqrt(R^2 - demiEbrase^2), dessous des modillons)`, corniche posée ou non | `appui` « fenetres des bas-cotes prises dans les voutes d'aretes ou la corniche » | 8,38 <= 11,0 |
| V11 | sans doubleau, `demiEbrase + jeu <= travee / 2` : aucune colonne ne borne la fenêtre | `fenetre` « fenetre trop large pour la travee ou entre deux colonnes » | 0,78 <= 2,30 |

**Interaction avec le lot A.** Avec arêtes, `brisureArcades` s'arrête à **0,62** aux défauts [M]. À 0,71, l'arcade dépasse de 0,043 m, plus le jeu
de 0,02 : baisser `arcade` à 9,5 suffit. Refus nommé, gardé comme cas négatif. Le rapport 4,7 / 4,6 de Saint-Savin, lui, est refusé de peu par V39.

**Chapiteaux au niveau des tailloirs** (RV-52). Le chapiteau d'un doubleau, au mur de nef, recouvre le tailloir de sa pile. Avec des doubleaux et des tailloirs, si `zN`
tombe à moins de 2 mm d'`arcade`, il passe à `arcade - 0.005`, et la voûte avec lui : sinon leurs deux dessus se confondent à la vue, 0,013 m² aux défauts de `imposte`,
0,13 m² à 0,3.

### 6.4 Terminal

    roman.aretes(matière)
        debut, fin      m       bouts de la file, le long de x
        axe             m       y0
        demiLargeur     m       R
        naissance       m       zN
        lunettes        m       polygone u [xk] h [0, ...] ; h réservé, 0 exigé
        epaisseur       m       e
        prise           m       entrée dans les deux murs
        segments        1

Il ne connaît ni nef ni toit : une autre église s'en sert pour une travée (une lunette) ou une file. Fichiers neufs `romanesque_groin_vault.{h,cpp}`,
au même rang que `romanesque_wall` ; les sources sont prises par motif [V], il faut reconfigurer CMake, pas l'éditer.
Refus : lunettes au pas inférieur à `2 R`, ou hors de `[debut, fin]` ; `h` non nul ; cote non finie ou nulle.
Faces d'intrados d'abord, **sans** `soffit` : cette marque promet autant de faces de dos que d'intrados, ce qui n'est pas le cas, et l'impression romane ne la lit pas. UV : une `AffineUv` par bande, déroulée le long de son propre berceau. Matière : enduit, comme les demi-berceaux.
Hors de portée, et refusé plutôt qu'approché : lunettes de rayon différent, surhaussées ou en trompe.

## 7. Lots, critères et cas négatifs

Ordre conseillé : A, B, C, D. Chaque lot se livre seul ; une formule qui croise un autre lot s'écrit dans celui qui vient en second.

**Critères communs à tout lot**

1. Aux défauts des nouveaux réglages, sommes **identiques** (CLI compilée depuis `main` [M]) :

   | Sortie GLB | sha256 |
   |---|---|
   | voûtée, `materiaux=oui` | `aea7deba6629fbfa264ac701c49630c9e2f051103a5097b4f031a72b9cdbb70d` |
   | voûtée, `textures` | `cfe2385199730aa32267ab863401f0d737c7569abe9b73ac47427f2b43b30770` |
   | voûtée, `clocher=tour` | `fa3b0a261193452c580e01f2949d2bc3df14e900b3e8d5055c27e61685ba9c3e` |
   | église rurale, `oui` | `ef55b3dab8a091099e9583df79cb61cf1e16898d3b908167dbbb0ac3c9769806` |
   | église rurale, `textures` | `e9278af628b3043cb048c26017d256d12e9571ab4d47d65007096f1514cb3dee` |
   | basilique, `oui` | `9f5fd7e938207fd3980f8c9e5300576d3c413da0d5f47c28a0bf4bdb03fe6557` |
   | basilique, `textures` | `efce7c7d3023f05fea53a0ac68b07edddf3597f16a6552b3fdb224b6a166d9e7` |

   Le développeur les relève d'abord avec sa propre CLI, avant toute modification. Elles restent hors des tests : ci-linux peut différer au dernier bit.
2. Réglage actif, avec et sans tour : toutes les pièces fermées, aucune face dégénérée, 0 m2 coplanaire visible, toutes les pièces reliées au sol.
3. STL, GLB et 3MF, sans relief et avec `tout`, réussissent ; `materiaux=textures` rend une image par matière.
4. Le balayage aléatoire du domaine ne rend que des maillages fermés ou des contraintes nommées.

| Étape | Contenu | Accepté si | Cas négatif (doit rougir) |
|---|---|---|---|
| A1 | `romanesque_wall`, `BayUv`, clés des terminaux | critère 1 ; contour à écart 0 égal **au bit** à l'actuel ; clefs à 1e-5 des valeurs du § 3.1 | contours homothétiques : l'épaisseur mesurée à la clef rougit |
| A2 | grammaire, réglages, vantaux, vitrages, encadrements | b = 0,71 et 1 : hauteur de baie inchangée à la clef ; verre et vantaux à leur jeu, mesuré normalement à l'arc ; claveaux pairs | `brisureArcades = 1` : refus `arcade` ; `demiPortail` laissé dans `zCintreVantail` : vantail dans le cintre |
| A3 | UV et relief | étirement des arcs dans les bornes `Kind::Bay` ; aucune pierre imprimée dans le vide d'une baie brisée | UV à centre unique : hors bornes à b = 1 |
| B1 | façade, sans et avec tour | 950 et 1 166 pièces ; aucune à moins de 0,05 m d'une baie | dé de 0,13 m sur le bandeau de 0,124 : porte à faux |
| B2 | `saillie = 0`, panneaux étroits, portails larges | 0 m2 visible ; registres omis, aucun refus nouveau au balayage | trois bandeaux qui se recouvrent de 0,02 m : faces coplanaires ; bout à bout, seul le compte rougit |
| C1 | `centreY`, UV, sol | pièce décalée = pièce translatée à 1e-5 près, **UV du cône et de la coupole compris** | `centerY` oublié dans `ConeUv` |
| C2 | grammaire et contraintes | rayon libre par chaque arc et par chaque fenêtre d'absidiole ; symétrie nord-sud ; V33 à V38 : un refus et un cas limite admis chacune | `absidiole = 2.6` : V33 ; `hauteurAbsidioles = 7.5` : V37 ; plaque retirée : moellon vu du dedans |
| D1 | `romanesque_groin_vault`, terminal | fermé ; volume à 1 % de la formule à 96 segments ; intrados à 5 mm de la formule en 1 000 points ; une travée isolée construite sans l'église ; moins de 6 000 faces par file | `max(u, v)` au lieu de `min` : volume et points rougissent |
| D2 | grammaire, doubleaux, contraintes | voûte sous le toit et entrée dans les murs ; pieds des doubleaux sur la pierre ; rien de la voûte devant une arcade | `brisureArcades = 0.71` avec arêtes : V40 ; `basCote = 4.7` : V39 |
| D3 | combinaisons des quatre ajouts | 8 combinaisons au moins, avec et sans tour, critères 2 et 3 | reprendre une mutation de chaque lot, ajouts réunis |

**Exclu du critère 1** : le texte de la grammaire, les comptes de réglages et les documents, qui changent à chaque lot.

### Fichiers et comptes à tenir à jour

| Fichier | À chaque lot |
|---|---|
| `data/grammar_romanesque_vaulted.grammar` | réglages, règles, contraintes ; en-tête et ordre des pièces |
| `parameterized_romanesque_vaulted.{h,cpp}` | membre, `FloatRanges` ou `kEnums`, `GetParameters` |
| `test/tu_cgarchi_romanesque_vaulted.cpp` | 37, puis 40, 41, 44, 45 réglages ; **843 et 1 053 pièces inchangées** ; effets mesurés, refus, limites, domaine |
| `test/tu_cgarchi_romanesque_{wall,uv,print,stone_relief,tile_relief}.cpp` | un cas par ajout |
| `cgwasm/tools/check_module.mjs` | l. 289 (37) ; `ADMITTED` ; un refus par lot (B n'en apporte aucun) ; `Facade` contrôlée comme les autres choix. Diamètre et hauteur des absidioles, « sans effet si », demandent le traitement d'`OF_TOWER` : sinon le contrôle les dit « maillage inchangé » |
| `cgwasm/tools/material_groups.mjs` | aucun changement attendu : pas de matière nouvelle |
| `maker/web/js/pages/vaulted.js` | `GROUPS` tient par le premier réglage de chaque groupe, qu'aucun lot ne déplace |
| `maker/web/vaulted.html`, `src/cggraph/nodes/shapes/parametric_shape.cpp` | texte d'aide des réglages |
| `.github/workflows/build.yml` | **inchangé** : `MAKER_EXPECTED_SHAPES` vaut 37 formes, non 37 réglages |
| `cgarchi-cli/tests/check_romanesque_vaulted_commands.py` | comptes des variantes, un refus par lot |
| `src/cgarchi/README.md`, `maker/ANALYSE.md`, `romanesque_vaulted_implementation.md` | nombre de réglages, renvoi à ce document |

`debt_cgarchi.md` porte des modifications de l'utilisateur : **ne pas l'éditer**. À y reporter par lui : RV-35, RV-38, RV-40, RV-42, RV-48, RV-50 et les réserves non levées du § 8 ; `Imposte`, `aretier`, `Archivolte` et la colonnette, recopiés de la grammaire de l'église rurale.

## 8. Registre, réserves, risques, questions

### Conventions

| # | Convention | Source |
|---|---|---|
| RV-34 | Arcs brisés à centres communs pour tous les étages d'une baie | extradossement parallèle [T] ; étendu à l'ébrasement : convention |
| RV-35 | Fenêtres brisées possibles, non attestées en Poitou | README § 8.3 : « — » ; Choisy : ouvertures jamais brisées, Vieux-Parthenay excepté [T] |
| RV-36 | Nombre pair de claveaux dans un arc brisé, sans clef | [T] |
| RV-37 | Traverses du cintre aux mêmes fractions de la flèche | convention |
| RV-38 | Façade : deux registres, deux bandeaux, portail à colonnettes ; ni frise, ni statues, ni tourelles d'angle | **convention** ; s'écarte de Notre-Dame-la-Grande, à tourelles à toit conique [T] |
| RV-39 | Colonnettes d'arcature engagées à mi-fût ; celles du portail dégagées | portail [T] ; arcature : convention |
| RV-40 | Absidioles de 2,4 m, naissance à 6,6 m, une fenêtre, arc en retrait de 0,25 m | **convention** ; 1 à 3 fenêtres et toit sous la corniche voisine [T] |
| RV-41 | Plaque d'enduit de 0,04 m dans l'absidiole, qui avance de 2 mm dans le passage de l'arc | convention de maillage |
| RV-47 | Fenêtre d'absidiole descendue de 0,29 m aux défauts, pour que son encadrement tienne sous la corniche : 0,32 m y sont réservés à un modillon, quelle que soit sa hauteur (RV-53) | convention |
| RV-51 | Fenêtre d'absidiole dans 60° de part et d'autre de l'axe, au lieu de 45° à l'abside, et pas plus large que l'arc | convention : ouvre les absidioles étroites ; une absidiole n'a qu'une fenêtre, sans voisine |
| RV-42 | Hauteur des voûtes d'arêtes déduite du toit | **convention** ; Saint-Savin : clef des bas-côtés vers 12 m, naissance de la nef à 13,9 [F] ; ici 12,08 et 12,6 |
| RV-52 | Voûtes d'arêtes à doubleaux baissées de 5 mm sous les tailloirs quand les deux dessus sont à moins de 2 mm | convention : ni source ni réglage ; 2 mm sépare les plans au rendu, 5 mm ne se voit pas |
| RV-43 | Lunettes de même rayon, clefs de niveau, surplus en berceau | cylindres exacts [T] ; surplus : [D] |
| RV-44 | Sans doubleau, ni colonne ni dosseret dans les bas-côtés | convention |
| RV-48 | Avec doubleaux, une colonne engagée de chaque côté, la même qu'ailleurs, et non un dosseret au mur de nef | convention : le pied du doubleau, large de 0,60 m, demande un chapiteau |
| RV-49 | Sous des voûtes d'arêtes, mur de nef enduit jusqu'en haut, dans le comble aussi | convention de maillage : invisible du dedans |
| RV-50 | Doubleau en plein cintre, naissant avec la voûte, quelle que soit la brisure de la nef | D3 ; profil des doubleaux de bas-côté non sourcé |
| RV-45 | Pas de jambage de moins de 0,06 m (arc brisé presque aussi haut que sa baie) : ses pierres seraient des lames | convention ; un plein cintre, dont le jambage fait au moins 0,075 m, n'est pas touché |
| RV-46 | Claveaux de tête d'un arc brisé plus larges à l'extrados que leurs voisins | lits normaux à l'intrados et joint de clef vertical [T] ; pierres égales à l'intrados : convention |
| RV-53 | Corniche de pierre tendre : modillons de 0,25 m de haut et 0,17 m de saillie, tablette en saillie de 0,21 m | saillie faible en Île-de-France et en Poitou (README, l. 4374 [T]), hauteur prise dans les blocs de 0,22 à 0,33 m ; cotes : convention (RR-3). Aucune valeur ne rend les anciens modillons de Vézelay, 0,32 m : exception à l'identité, qui se juge à `corniche = non` |
| RV-54 | `corniche=arceaux` : corbeaux épannelés de 0,20 m, entraxe de 0,56 à 0,85 m ajusté à la travée, et de l'un à l'autre une dalle de 0,405 × 0,14 m taillée en plein cintre | Notre-Dame-la-Grande (README, l. 4760 [T, F]), sans cotes ; **toutes les cotes : convention** (RR-7) |
| RV-55 | Arceaux aux seuls murs des bas-côtés ; l'abside, les absidioles ou des murs à fenêtres trop hautes gardent les modillons | convention : `roman.arcature` est droit ; une finition ne refuse aucun réglage |
| RV-56 | Ni linteau ni tympan, à tout réglage | README, l. 3782 [T] |

### Réserves

| Réserve | Sens du biais | Levée |
|---|---|---|
| R1. Relief de pierre juste sur deux cylindres qui se coupent (abside, absidioles) | peut omettre des pierres visibles ou en garder de noyées | **levée** en C2, sans changer le code : 0 point de mur visible sans sa pierre, 0 sommet de pierre dans le vide d'une abside ou d'un arc, sur trois réglages d'absidioles |
| R2. Tuiles du toit d'absidiole contre le mur de l'abside | trop courtes, ou noyées | **levée** en C2, sans changer le code : elles entrent dans ce mur sans atteindre son vide ; moins de 0,5 % du corps au-dessus d'elles, comme ailleurs |
| R3. Environ 2 000 faces par file d'arêtes | estimation, minorante | **levée** en D1 : 3 552 faces par file, plafond 6 000 |
| R4. Bornes d'étirement des tests UV pour arêtes et arcs brisés | inconnu ; à mesurer, non à élargir d'avance | **levée** en A3 et D2 : bornes inchangées ; les bandes des voûtes se déroulent sans étirement |
| R5. Essai de façade sans les colonnettes du portail | compte minorant | levée en B1 : 950 et 1 166, portail compris |
| R6. Durée des tests de domaine, allongés à chaque lot | lot A : 51,9 s avant, 49,8 s après ; lot B : 49,6 s avant, 67,5 s après ; lot C : 56,8 s après, dont 5,7 pour les absidioles (256 tirages, 320 depuis), la machine variant d'un passage à l'autre ; lot D et revue : 77,0 s après, dont 19,1 pour les voûtes d'arêtes (480 tirages) ; partition 0 des huit, seule | la mesurer avant et après chaque lot |

### Risques principaux

1. **Identité à l'octet** : un ordre d'opérations changé sur le chemin à 0,5. Parade : écart nul = ancien code, sans recalcul ; `h * sqrt(4 b - 1)` vaut exactement `h` à 0,5 [M].
2. **Cotes « à la clef »** oubliées : `elargissement`, `demiJour` et `demiPortail` ont deux rôles dans la grammaire. Parade : revue de toutes leurs occurrences, puis mesures à b = 1, où l'écart est le plus grand.
3. **Domaine étroit des absidioles** aux défauts, 1,86 à 2,50 m : refus fréquents, d'où des messages qui nomment le bon réglage.
4. **Arêtes et arcades brisées** se gênent aux défauts (V40).

### Questions à l'utilisateur

1. **Activer un ajout par défaut ?** Recommandation : non. À défaut, la façade poitevine, la seule sans refus nouveau ; cela changerait les sommes, les comptes et les exports de référence.
2. **La façade convient-elle sans tourelles d'angle ni frise ?** Les ajouter ferait un lot de plus, et les tourelles remplaceraient les contreforts d'angle.
3. **Garder le réglage des fenêtres brisées**, que les sources ne soutiennent pas en Poitou (RV-35) ? Recommandation : oui, à 0,5 par défaut.

## 9. Mesures et fichiers

Essais hors du dépôt, dans `scratchpad/ajouts/` : `calculs.py` et `calculs2.py` (formules), `proto_facade.py` et `facade.grammar` (façade sur une copie
de la grammaire), `f1.3mf` à `f3.3mf`, vues `f1.png` et `f2.png`. CLI : copie de celle compilée depuis `main`.

| Essai de façade [M] | Pièces | Ouvertes | Coplanaire visible | Hors du sol |
|---|---|---|---|---|
| défauts | 930 | 0 | 0 | 0 |
| tour | 1 146 | 0 | 0 | 0 |
| `saillie = 0` | 930 | 0 | **0,030 m2** | 0 |

L'export 3MF au 1:50 avec relief `tout` aboutit aussi ; avec `facade = nue`, l'essai rend le GLB de référence à l'octet.
L'exécution des quatre lots est au § 10.

## 10. Journal de prédictions

Causes : 1 affirmation non vérifiée sur l'existant ; 2 instrument biaisé ; 3 environnement ou outillage ; 4 structure conçue sans charge ;
5 critère non falsifiable ; 6 excès de pessimisme ; 7 vérification neutralisée par le code.

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| Plan | bandeaux jointifs sans face coplanaire visible à `saillie = 0` | contrôle du 3MF | 0,030 m2 visibles | règle du § 4.2 | 1 |
| Plan | une grille régulière suffit à la voûte d'arêtes | maillage Python | 14 792 faces par file | bandes exigées | 4 |
| A1 | sommes identiques ; flèches 0,543 et 0,693 | sha256, `TU.exe` | 7 sommes sur 7 ; 80 tirages sans brisure, dont 53 maillages et 27 refus, identiques à l'ancienne CLI ; flèches à 1e-12. Négatif vu : contours homothétiques, 3 tests rouges | — | — |
| A2 | 40 réglages ; arcades jusqu'à 0,936 | `TU.exe`, CLI, page réelle | 40 ; 0,936 admis, 0,937 refusé (`arcade`). 859 pièces à 0,71, 895 à 1 ; 1 069 et 1 105 avec la tour. Négatif vu : `demiPortail` dans `zCintreVantail`, 3 tests rouges | nom `fleche` déjà pris par la tour | 1 |
| A2 | revue des cotes « à la clef » (risque 2) | mesures à b = 1, une mutation par occurrence | le plan omettait la place des claveaux sous la corniche, la tête du verre (3 mm) et le haut des vantaux | `distanceSous`, `gain` | 1 |
| A2 | `horsBaie` contrôlée par les réglages existants | mutation sans `c` | aucun test ne rougissait | neuf réglages d'abside brisée ajoutés, mutation comprise | 5 |
| A3 | relief de pierre sans changement de code | 3MF `tout`, `TU.exe` | confirmé ; aucune pierre dans un jour, et la même mesure sur des baies grossies de 6 cm en trouve | — | — |
| A3 | étirement dans les bornes `Kind::Bay` (R4) | `TU.exe` | tenu à 0,71 et 1, bornes inchangées. Négatif vu : centre unique, 1,77 et 2,34 pour 1,65 admis | — | — |
| A | balayages sans défaut | tirages des cotes inchangés, brisures tirées à part | verts. Un premier tirage décalé a montré deux défauts **antérieurs**, sur des réglages en plein cintre : § 11 | — | — |
| A, revue | claveau de clef de l'abside à flanc plan | `TU.exe`, exclusion retirée | le dos reculait vers le centre de la branche, le flanc était gauche ; il recule le long du joint | l'exclusion cachait aussi des flancs en plein cintre | 7 |
| A, revue | `distanceSous` de l'abside, refus de l'abside brisée, intrados sur les facettes | une mutation par règle | aucun test ne les gardait ; trois tests et un refus ajoutés, chaque mutation vue rouge | — | 5 |
| B1 | 950 et 1 166 pièces | CLI, `TU.exe` | 950 et 1 166 ; 7 sommes sur 7 et 80 tirages (58 maillages, 22 refus) identiques à la CLI du lot A ; après la revue, qui change l'abside brisée, 80 tirages sans brisure (55 maillages). Négatif vu : dé de 0,13 m, 3 tests rouges | — | — |
| B1 | « ni terminal, ni UV » | bornes d'étirement des UV | archivolte étirée à 0,70 pour 0,79 admis : une arête à 45° y change de règle selon l'arrondi | correction du § 11 | 1 |
| B1 | socle mural entré de 0,05 m dans le mur, comme à l'essai | contrôle « base au-dessus du socle » du balayage | la base dépassait le socle de 0,055 m, dans le mur | le socle entre de 0,11 m | 1 |
| B2 | aucun refus nouveau | balayage, façade tirée une fois sur deux | vrai ; mêmes refus sans la façade. Aucun défaut sur les maillages obtenus | — | — |
| B2 | 0 m² visible à `saillie = 0` ; négatif à 0,030 m² | recouvrement coplanaire | 0 ; 0,023 m² quand les bandeaux se recouvrent, 0 quand ils se touchent | critère reformulé, § 7 | 5 |
| B2 | portails larges | image | bandeau bas seul sous le bandeau haut, à 3,8 m | omis, § 4.2 | 4 |
| B | exports | CLI, arêtes du STL appariées | 24 sur 24 : six façades, avec et sans tour, sans relief et `tout` ; une image par matière à image | — | — |
| A et B | suite complète | ctest, Release, 14 en parallèle | 5 110 passés, 0 échec. Un passage précédent avait vu rouge `duplicate_key_rejection_cost_grows_linearly_with_the_text`, qui mesure des durées ; 3 passages verts sur 3, seul | — | 3 |
| B, revue | règles et cotes gardées par les tests | une mutation par règle | registre des bouts, bandeau du milieu, `fondGorge`, `hSoclePortail`, `rouleau`, prise de l'arc mural : cas et mesures ajoutés ; chaque mutation fait rougir un test de façade | la borne du panneau du milieu par les fenêtres de bout n'agissait jamais : retirée | 4, 5 |
| C1 | UV translatés à 1e-5 | `TU.exe` | forme et UV à 1e-5 sur trois réglages, cône et coupole compris ; 7 sommes sur 7. Négatifs vus : `centerY` oublié dans `ConeUv`, puis dans `DomeUv`, 3 et 2 tests rouges | — | — |
| C2 | diamètre 2,21 à 2,50 m ; naissance 3,46 à 7,44 m | CLI | 2,2062 à 2,5000 ; 3,4600 à 7,4473. 875 pièces aux défauts. 80 tirages sans absidioles (54 maillages) identiques à la CLI du lot B. Négatifs vus : V33 et V37 relâchées, plaque retirée, modillons noyés gardés, plaque dissymétrique | — | — |
| C2 | fenêtres d'absidiole encadrées comme les autres | image | nues : l'arc n'avait pas sa place sous la corniche | appui descendu, § 5.1 | 1 |
| C2 | plaque à `ra + 0.002` | rayons tirés du dedans | 2 mm de moellon à nu le long de l'arc | débord de sens contraire | 1 |
| C2 | V37 et V38 selon la corniche et les encadrements | lecture, puis CLI | une finition décidait d'un refus | bornes prises finitions posées ou non | 4 |
| C2 | arc libre à 1 cm du bord | rayons, 32 segments | l'arc, en huit facettes, rentre de 0,019 r ; et le dessous du cul-de-four dépasse, de la flèche de ses facettes, le mur percé, plus finement facetté, à l'abside aussi | instrument corrigé ; liseré laissé | 2 |
| C2 | une mutation retirée l'est | suite complète | 2 tests rouges : source restaurée avec une date ancienne, objet non recompilé ; tout a été recompilé et rejoué | — | 3 |
| C | exports | CLI, arêtes du STL appariées | 28 sur 28 : sept églises à absidioles, avec et sans tour, sans relief et `tout` ; une image par matière à image | — | — |
| A, B et C | suite complète | ctest, Release, 14 en parallèle | 5 126 tests, 0 échec ; 13 sautés, 56 désactivés | — | — |
| C, revue | `bordAbside` sépare les chevets dans V37 | CLI, intersection des toits | à `abside = 7.56`, `largeur = 10`, toits qui se pénètrent sans refus : 944 cm³ par côté | `debordAbside` ; 7,5 admis, 7,5001 refusé | 1 |
| C, revue | V37 disjoints, V38 à deux fenêtres, `horsBaie` des modillons d'absidiole gardés par les tests | une mutation par règle | trois mutants survivaient ; un cas par règle, chacun vu rouge | — | 5 |
| C, revue | un modillon va à l'abside dont l'égout est le plus proche | tirage `absidiole=1.21071 hauteurAbsidioles=7.87548` | attribué à l'absidiole à mi-hauteur des deux égouts | `HomeOf` : égout le plus proche **au-dessus** ; l'ancienne règle, rétablie, rougit | 2 |
| C, revue | V34 à 60° : minimum de 1,86 m aux défauts | CLI | 1,8600 admis, 1,8599 refusé. Balayage élargi et 12 exports à 1,86 m sains, sans relief et `tout` | — | — |
| D1 | 26,28 m3 par file à 1 % ; environ 2 000 faces | `TU.exe` | 26,276 m3 ; 3 552 faces ; intrados et extrados à moins de 5 mm de la formule en 1 000 points ; travée isolée, lunettes jointives ou inégales. Négatifs vus : berceaux pris au plus bas (`max`), arête décalée de 1 cm, image en miroir | R3 minorante | 1 |
| D1 | faces d'intrados marquées `soffit` | lecture de `RomanPiece` | la marque suppose autant de faces de dos ; non posée | § 6.4 | 1 |
| D2 | clef 12,084, naissance 10,534 ; arcades jusqu'à 0,62 | mesures sur maillage, CLI | 12,084 et 10,534 ; 0,6252 admis, 0,6253 refusé. 795 pièces sans doubleau, 867 avec ; 1 077 avec la tour. Négatifs vus : V39, V40, V10 bis, V36, V11 relâchées, clef 0,10 m plus haut | — | — |
| D2 | dosseret au mur de nef | largeurs | 0,50 m sous un pied de 0,60 m : porte à faux | une colonne de chaque côté, RV-48 | 1 |
| D2 | `sousToit` du mur de nef inchangé | limites de matière | le dos de la voûte ondule : limite enduit-moellon à nu dans le comble | enduit jusqu'en haut, RV-49 ; `sousToit` égal au dessus du mur admis par `roman.mur` | 4 |
| D2 | V7 et V8 supprimées, V5 et V11 inchangées | lecture, cas de refus | le rein des murs de nef n'était plus gardé du toit ; V5 et V11 jugeaient des demi-berceaux et des colonnes absents | V7 bis, V5 et V11 selon les voûtes, § 6.3 | 1 |
| D2 | « 0 m2 coplanaire visible » mesuré par l'outil du lot C | murs de 0,6 m, doubleaux | 0,19 m² comptés, entièrement dans la pile : une face en partie à nu comptait en entier | l'outil juge le recouvrement, non la face | 2 |
| D3 | combinaisons saines | `TU.exe`, tirages | 16 réglages, chacun sans et avec doubleaux, et 480 tirages : pièces fermées et reliées, 0 m² visible, aucun jour. Mutations des lots A (fenêtres rondes dans des encadrements brisés), B (dé de 0,13 m), C (plaques retirées) et D, ajouts réunis : toutes rouges | — | — |
| D | identité hors voûtes d'arêtes | sha256 | 7 sommes sur 7 ; 120 tirages (73 maillages, 47 refus) identiques à la CLI du lot C | — | — |
| D | exports | CLI, arêtes du STL appariées | 44 sur 44 : huit églises à voûtes d'arêtes et trois à absidioles de 1,86 m, avec et sans tour, sans relief et `tout` ; une image par matière à image | — | — |
| A à D | suite complète | ctest, Release, 12 en parallèle | 5 202 tests, 0 échec : 5 133 passés, 13 sautés (OpenSCAD absent, planches de la rose), 56 désactivés ; 599 s | — | — |
| D, revue | les tests romans ne dépendent pas de la contraction FMA | clang, `-march=x86-64-v3 -ffp-contract=fast`, toutes les suites romanes | deux tests en NaN : racine d'un reste négatif au bord d'un cercle | reste borné à 0 | 1 |
| D, revue | voûtes à doubleaux sans faces confondues | `naissance=12 basCote=3 arcade=10.5 travee=3.7 pile=1 hauteur=12` | 0,013 m² visibles, 0,128 avec `imposte=0.3` | RV-52. Balayage de `arcade` par 5 mm de 0,6 m dessous à 0,3 m dessus, et de 0,1 à 2,1 mm de part et d'autre, quatre tailloirs : plus aucune à ce niveau, aucune déplacée ; sans tailloir, jamais. Reste 7 cm² au plus, sous l'astragale, § 11. Exports des deux réglages : 8 sur 8 | 2 |
| D, revue | V41 garde les murs extérieurs | réglage admis sans elle | `zN + jeu <= hauteur` refusait des édifices sains | clause retirée | 1 |
| D, revue | V5 et V41 gardées par les tests | une mutation par règle | survivaient ; un cas admis et un cas de refus, mutations rouges | — | 2 |
| D, revue | voûtes saines à toute finesse | `travee = basCote`, 400 à 512 segments | triangles nuls dès 400 segments à R = 0,75 m, 504 à 1,25 m : soudure de 0,1 mm plus large que la dernière bande | soudure d'un quart de cette bande ; prise au-delà de 99 %, cote au-delà de 1 000 m et segments trop fins refusés par leur nom | 1 |
| A à D | suite complète, après revue | ctest, Release, 12 en parallèle | 5 211 tests, 0 échec : 5 142 passés, 13 sautés, 56 désactivés ; 609 s | — | — |

## 11. Défauts antérieurs rencontrés

**Corrigé au lot B** : `roman.archivolte` choisissait, pour une arête de section à 45°, entre deux développements selon le dernier bit ; l'image
était alors réduite à 0,70. L'église rurale l'avait aussi, avec un portail de 2 m, ou avec `ressauts=3` et le portail par défaut. Une telle arête est désormais développée en profondeur. Les sept sommes ne changent pas.

Les suivants existent à l'identique avant le lot A : même GLB, à l'octet, que la CLI de `ab53188`. Non corrigés, et à reporter en dette.

| Réglage | Défaut [M] |
|---|---|
| `clocher=tour baies=3 baie=1.3 travees=2` | des rayons lancés par les baies de cloches rencontrent une cloche ou son mouton : 116 arrêtés |
| toute abside ou absidiole | liseré sous la naissance du cul-de-four : le lit du couronnement, moins finement facetté, dépasse le mur percé de la flèche de ses facettes, 1,2 mm au plus à 96 segments, 11 mm à 32. Ni jour, ni face double |
| `hauteur=12.7956 hauteurAbside=8.2725 pente=0.6656 appui=5.2925` | dessous des modillons de l'abside à 0,02 mm du plan de pose du couronnement : 0,12 m² coplanaires, avant tout examen de ce qui s'en voit |
| un cas relevé à la revue, couronnement d'abside | un triangle de 0,6 µm de haut ; maillage fermé |

**Propre au lot D, non corrigé.** Quand le dessous d'un tailloir tombe au niveau de celui de l'astragale d'un chapiteau de doubleau, soit `arcade = zN + 0,11 - 1,1 * colonne`, à
0,1 mm près, leurs dessous se recouvrent sur 3 à 7 cm² pour tout l'édifice de deux travées, sous le tailloir, entre 9 et 10 m de haut.
