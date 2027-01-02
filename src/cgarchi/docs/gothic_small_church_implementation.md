# Petite église gothique d'Île-de-France : implémentation

Plan, décisions et journal : `regional_churches_plan.md`, lot R5. Ce document tient les cotes, les conventions propres à la grammaire (GP-n) et la carte des fichiers.
Sources : `C:\home\doc\papers\Architecture\Gothic\README.md`, noté **G** (§ 13.3, l. 1467 à 1480, 2476, 3732-3755) ; Dehio et Bezold, pl. 366 fig. 4 (plan) et 391 fig. 5 et 6 (travée, coupe), noté **D** ; Viollet-le-Duc, *Dictionnaire*, noté **V** : TRAVÉE fig. 6, PORTE fig. 62, CLOCHER fig. 48.
Statuts : [T] texte, [F] relevé par G, [M] mesuré sur planche pour ce lot, à 3 à 5 % près, [D] déduit, [C] convention.

Grammaire `gothic-small-church/v2`, `uses roman, gothique`, 19 réglages, 18 contraintes. Forme « Gothic Small Church », `shape.gothic.small_church`, classe `ParameterizedGothicSmallChurch`, page `maker/web/church_small_gothic.html`.
Région : **Île-de-France** (« Dans l'Île-de-France, la petite église de Nesles, près l'Isle-Adam », V, PORTE). Défauts : Nesles-la-Vallée, vers 1175 (V, TRAVÉE, note). Seul modèle de la page.

## 1. Type

Trois vaisseaux sans transept. Une travée double, sous une voûte sexpartite, n'a qu'une grande arcade ; le doubleau intermédiaire descend sur une colonnette posée sur la clef de cette arcade [T, V TRAVÉE ; G 1480]. Piles rondes toutes semblables. Triforium à arcs jumelés devant un passage, sous des fenêtres hautes à une lancette par demi-travée. Un mur boutant percé d'un passage, caché sous l'appentis, tient lieu d'arc-boutant. Chœur d'une travée à murs pleins, percé d'une arcade vers chaque bas-côté ; abside de cinq pans d'octogone.

```
  hauteur 11,6  __/^\__        voutes sexpartites ; clefs d'ogives a 11,9
  naissance 8,2 |  :  |\       appentis de 7,93 a 5,8 ; mur boutant dessous
  solTriforium  |:::: | \__    passage de 0,40 m
     5,6        | /^\ |  |      bas-cote voute d'ogives
  tailloir 3,2  | | | |  |
                 5,9    3,5
```

| Jeu de réglages [M] | Pièces | Triangles |
|---|---|---|
| défauts | 799 | 101 812 |
| `travees=2` | 563 | 70 716 |
| `travees=6 segments=64 vitrages=oui` | 1 223 | 210 004 |

Le plan prévoyait 50 000 à 90 000 triangles : dépassement de 13 %, sous les 109 332 de `gothic-church`. Six voûtains et onze nervures par travée double, et seize voûtes en tout, en font l'essentiel.

## 2. Cotes de Nesles : source et modèle

Modèle lu sur le maillage par `the_dimensions_of_nesles_are_read_on_the_mesh`, à la tolérance du test (1 à 5 cm, 10 cm aux clefs des bas-côtés et de la nef).

| Cote, en m | Source | Modèle | Écart |
|---|---|---|---|
| Nef, d'axe en axe | 5,87 [M] ; 6,0 [F] | 5,90 | +0,03 |
| Bas-côté, de l'axe de la pile au mur | 3,5 [F] ; 3,33 au nord, 3,65 au sud [M] | 3,50 | – |
| Largeur hors œuvre | 14,6 [M] | 14,6 | – |
| Longueur dans œuvre | 29,05 [M] | 28,24 | −0,81 |
| Travées doubles | trois de 4,45, celle de l'est 5,1 [M] ; 4,5 [F] | 4,50 | −0,60 à l'est |
| Chœur | 6,43 [M] | 6,40 | −0,03 |
| Diamètre des piles | 0,67 [M] | 0,65 | −0,02 |
| Tailloir des piles | 3,2 [F] | 3,20 | – |
| Grandes arcades : jour, sommet | 3,7 ; 5,19 [M] | 3,70 ; 5,19 | – |
| Mur des arcades ; mur haut | 0,57 ; 0,83 [M] | 0,57 ; 0,85 | +0,02 |
| Sol du triforium | 5,71 [M] ; 5,6 [F] | 5,60 | −0,11 |
| Naissance de la voûte | 8,24 [M] ; 8,2 [F] | 8,20 | −0,04 |
| Sommet des doubleaux ; dessous des clefs d'ogives | 11,6 [F] ; 11,9 [M] | 11,60 ; 11,9 | – |
| Fenêtres hautes : jour, sommet | 0,81 ; 10,79 [M] | 0,81 ; 10,79 | – |
| Fenêtres basses : jour, appui | 0,90 ; 2,575 [M] | 0,90 ; 2,56 | −0,015 |
| Doubleau des bas-côtés, sommet | 5,12 [M] | 5,1 | – |
| Passage des murs boutants | 0,52 × 1,2 [M] | 0,52 × 1,2 | – |
| Mur des bas-côtés | 0,93 [M] | 0,85 | −0,08 |
| Mur de façade | 1,67 [M] | 1,67 | – |
| Portail, entre tableaux | 2,3 [F] | 2,30 | – |
| Arcade du chœur | 3,25 [M] | 3,25 | – |
| Contreforts de la façade, aux piles | 1,0 au sud ; 1,6 au nord, avec la vis [M] | 1,03 | −0,55 au nord |
| Tailloir de la colonnette médiane ; du mur des bas-côtés | 0,42 ; 0,45 à 0,55 [M, V TRAVÉE fig. 6, élévation et plan] | 0,42 ; 0,50 | – |

**Clef.** G donne 11,6 m sous clef (l. 3745). Sur la coupe de D (pl. 391), à l'échelle de la naissance et du tailloir, 11,6 m tombe au dessous du doubleau, à son sommet ; les clefs d'ogives y sont à 11,9 m. `hauteur` est donc le dessous des doubleaux. Les clefs montent avec la longueur des travées : 0,3 m au-dessus des doubleaux n'est vrai que pour Nesles.

Pente du grand comble : environ 30°, 0,58, mesurée sur V TRAVÉE fig. 6, avec une ferme à chaque pile et au milieu de chaque travée. Non comparés par le test [M] : mur du chœur 0,85 au lieu de 0,48 sous l'arcade ; mur de l'abside 0,85 au lieu de 0,71 ; compartiment de l'est des bas-côtés d'environ 1,8 m pour 2,3 ; appentis à 29° pour 30 ; appui intérieur des fenêtres hautes à 8,51 pour 8,14 ; clef des voûtains des bas-côtés à 5,9 pour 5,74.

## 3. Écarts à la source

1. Non construits : la **tour** au sud du chœur (V, CLOCHER fig. 48 la montre : souche du début du XIIe siècle, flèche octogonale ; ce n'est pas un ajout simple, et Dehio n'en donne que le plan) ; la **vis**, qui est dans la façade, au nord du portail, avec une porte vers le bas-côté nord : elle y élargit le contrefort à 1,6 m, pour 1,03 dans le modèle ; la porte du sud, le perron, les sculptures des chapiteaux.
2. Travées égales ; bas-côtés égaux ; le sud est le miroir du nord, sauf la fenêtre de la façade, que le plan ne montre qu'au bas-côté sud.
3. Chœur : mur d'une seule épaisseur ; pile composée de l'entrée (1,27 m au plan) réduite à trois colonnettes et un dosseret ; même élévation que la nef.
4. Abside sans fenêtre, comme au plan, seul à la montrer ; sa hauteur est celle de la nef.
5. Linteau et trumeau du portail : restitués par Viollet-le-Duc. Le linteau pose sur des corbeaux, au piédroit et au trumeau (V, PORTE fig. 62) ; ici il pose droit.
6. Triforium : V TRAVÉE fig. 6 met une colonnette contre chaque montant, sous la retombée des arcs ; ici les arcs y retombent sur le montant nu, et seule la colonnette du milieu de chaque paire est construite.
7. Triforium du chœur : trois arcs de la largeur de ceux de la nef par demi-travée, sans source.
8. Croupe de l'abside sans charpente : ses pans ne portent que sur les murs et sur le bout des pannes.

Baie de la façade : au plan (D pl. 366), celle du bas-côté sud a son axe à 4,7 m de celui de la nef et 0,85 m de jour ; le nord a la vis et sa porte, sans baie. Le modèle a la même baie au sud, à 4,7 m et de 0,90 m de jour, et rien au nord.

## 4. Registre des conventions

Formes et cotes qu'aucune source ne donne.

| N° | Convention |
|---|---|
| GP-1 | Couverture de tuile plate : G n'exclut la tuile qu'au-delà de 45° ; croupe à cinq pans sur l'abside ; pignon plein, sans fenêtre, 0,05 m au-dessus du toit |
| GP-2 | Abside aussi haute que la nef, mêmes murs, voûte à six branches d'ogives ; deux contreforts aux angles de l'est, relevés au plan |
| GP-3 | Élévation du chœur semblable à celle de la nef ; son arcade à 0,6 de la travée, comme au plan, sa hauteur bornée par le triforium |
| GP-4 | Supports des voûtes du chœur, vers le bas-côté : trois colonnettes de fond |
| GP-5 | Compartiment de l'est des bas-côtés, sans nervure au plan : berceau brisé |
| GP-6 | Mur boutant de 0,3 m ; le dernier, au bout de l'est, est plein et ferme le berceau |
| GP-7 | Contreforts de la façade : hauteurs ; tous ont un ressaut des trois dixièmes de la saillie et un glacis en tête |
| GP-8 | Portail réduit d'une même échelle dans une nef plus étroite ; vantaux de bois ferrés |
| GP-9 | Formeret de la nef sous la clef de 0,26 m, pour dégager les fenêtres hautes ; ogives au moins en plein cintre |
| GP-10 | Dernier rang d'un voûtain tenu à 0,2 m de la ligne de clef (`gardeClef`), chaque maille coupée selon sa diagonale la plus plate. Sans cela, le voûtain sexpartite, court et vrillé, se replie le long de la clef |
| GP-11 | Triforium de deux paires d'arcs par travée double, dans le mur de devant ; avec `triforium=non`, un mur plein du parement de la nef au dehors |
| GP-12 | Ébrasement des fenêtres basses tenu sous les formerets, quand une travée courte les baisse |
| GP-13 | Pieds des nervures et sommiers **resserrés sur leur tailloir** et non tailloirs élargis : V TRAVÉE fig. 6 montre les trois nervures réunies sur un petit tailloir carré contre le mur des bas-côtés, et sur un tailloir de 0,42 m à la colonnette médiane. Tailloir de la colonnette d'abside : celui de la médiane, faute de coupe |
| GP-14 | Tailloir des piles débordant d'au moins 0,21 m l'axe du mur des arcades, sous les ogives des bas-côtés ; sans effet aux défauts |
| GP-15 | Dessous du mur qui porte le passage du triforium : dans l'épaisseur du voûtain du bas-côté au nu extérieur du mur, à 1,5 fois la montée moyenne du voûtain de la rive à la clef. Plus bas, le mur perce la voûte ; plus haut, une fente reste close sur les sommiers |
| GP-16 | Dosseret derrière les trois colonnettes de la dernière pile, côté bas-côté, presque jointes ; arcade du chœur réduite de 6 cm au plus quand le bord de son rouleau serait dans le plan du tailloir voisin |
| GP-17 | Contrefort est des bas-côtés, dans le prolongement de leur mur : en retrait de 2,5 cm sur ses deux nus, donc large de `epaisseur` moins 5 cm (0,80 m aux défauts). Une largeur fixe mettrait une face dans le plan du mur à `epaisseur=0.82` |

## 5. Voûte sexpartite

`gothic_vault.cpp` admet un **coin plat**, à 180°, entre deux côtés de mur seulement : le pied médian reste sur la ligne des deux autres. Les voûtes quadripartites sont inchangées à l'octet. Clés neuves de `gothique.voute` : `retraitFormeret`, `retraitDoubleau`, `gardeClef` et `demiTables`, absentes ou nulles ailleurs. `demiTables` donne le demi-tailloir de chaque pied ; les nervures et le sommier y sont ramenés, et un tailloir trop étroit est refusé. Refus neuf : « voutain trop court pour un rang ».

Avec `gardeClef`, le dos du voûtain suit la bissectrice des deux pans à la ligne de clef : il garde son épaisseur de 0,12 m sous une crête aiguë, où il s'amincissait jusqu'à se percer et se replier.

La ligne de clef d'un voûtain est une arête vive. Ailleurs, l'angle entre deux faces vues reste sous les 22° du lissage de la page, sauf à moins de 0,45 m de cette ligne, où moins de 2 % des arêtes plient jusqu'à 36°.

## 6. Refus

Chacune des 18 contraintes a un cas dans `each_refusal_names_its_subject_and_its_advice_leads_to_a_church`, qui suit chaque conseil jusqu'à un modèle admis, et son texte français dans `js/refusals.js`. `ribs_and_roofs_are_in_their_place` compare aux réglages la place des sommets de nervures, des clefs et des toits, et `FootGaps` l'appui de chaque pied.
`no_setting_fails_inside_a_piece` tire 8 000 réglages : aucun refus ne vient d'une pièce.

| Réglage | Limites |
|---|---|
| `hauteur` | entre le plein cintre et 1,5 fois la demi-largeur, voûte mesurée de sa naissance ; place pour les fenêtres hautes |
| `travee`, `choeur` | largeur des bas-côtés, dont les ogives doivent se dégager des formerets ; 3,5 fois la hauteur de la voûte |
| `solTriforium` | au-dessus des arcades et des voûtes des bas-côtés ; 0,8 m de colonnettes sous ses arcs |
| `naissance`, `basCote` | appentis de 0,35 à 1 de pente, passage des murs boutants et berceau de l'est dessous |

## 7. Impression

`DeriveGothicSmallChurchForPrint`, commune à la forme et à la CLI : vitrages et charpente retirés, et dits. Relief des tuiles admis ; celui des pierres, qui n'est pas posé sur les murs `gothique.`, refusé. Voûtains de 0,12 m non épaissis.

## 8. Fichiers

| Objet | Fichier |
|---|---|
| Grammaire | `data/grammar_gothic_small_church.grammar` |
| Forme | `parameterized_gothic_small_church.{h,cpp}`, `gothic_parametric_catalog.cpp` |
| Voûte | `gothic_vault.{h,cpp}`, clés dans `shape_grammar_gothic.{h,cpp}` |
| Tests | `test/tu_cgarchi_gothic_small_church.cpp`, `test/tu_cgarchi_gothic_vault.cpp` (coin plat), `test/gothic_vault_checks.h`, `cgarchi-cli/tests/check_gothic_small_church_commands.py` |
| Page et modèle | `maker/web/church_small_gothic.html`, `js/pages/church_small_gothic.js`, `js/church_models.js`, `js/refusals.js`, `js/print_export.js` (`stones`) ; contrôles : `cgwasm/tools/check_module.mjs`, `check_church_models.mjs`, `check_shared_rules.mjs`, `material_groups.mjs`, `print_export.mjs` |
