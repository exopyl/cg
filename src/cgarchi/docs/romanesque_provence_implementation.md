# Église romane de Provence à nef unique : implémentation

Plan, décisions et journal : `regional_churches_plan.md`, lots R2a à R2d. Ce document tient les conventions propres à la grammaire (RP-n) et la carte des fichiers.
Source : `C:\home\doc\papers\Architecture\Roman\README.md`, noté **R**, cité aux lignes du plan ; [T] texte, [F] mesuré sur figure, [D] déduit. [M] : mesuré ici.

Grammaire `romanesque-provence/v2`, `uses roman`, 25 réglages, 16 contraintes. Forme « Romanesque Provencal Church », `shape.romanesque.provence`, classe `ParameterizedRomanesqueProvence`, page `maker/web/provence.html`.
Région : **Provence**. Défauts : Saint-Gabriel, près de Tarascon. Modèles de la page : Saint-Gabriel, Les Saintes-Maries-de-la-Mer, Montmajour.

## 1. Coupe

```
  faite 12,8  ____/\____     tuile 0,2 posee sur le garni, crete de pierre
  clef 12,1    /  __  \      berceau et garni : un seul prisme
  imposte 8,6 |__/  \__|     bandeau, pilastres et doubleaux a deux ressauts
              |  |  |  |
   1,5  | 1,3 |,75| 5,9 |    contrefort, mur de fond, niche, nef
```

`h = largeur/2`, `f = clef − imposte`, `rNef = (f² + h²)/(2h)` = 3,551, `cNef = rNef − h` = 0,601. Garni perpendiculaire au toit, là où il est le plus mince : 0,26 m à Saint-Gabriel, 0,67 aux Saintes-Maries, 0,52 à Montmajour ; 0,20 m au moins.

| Jeu de réglages [M] | Pièces | Triangles |
|---|---|---|
| défauts, façade de Saint-Gabriel | 229 | 17 640 |
| Saintes-Maries | 407 | 16 146 |
| Montmajour | 250 | 11 144 |
| petite église de Cannes | 209 | 9 906 |

## 2. Registre des conventions

Cotes et formes qu'aucune source ne donne. Les numéros RR-8 à RR-12 et RR-14 à RR-17 du plan les résument.

| N° | Convention |
|---|---|
| RP-1 | Travées égales : Saint-Gabriel en a de 6,1 puis 4,9 m |
| RP-2 | Doubleaux et pilastres en deux ressauts à partir de 0,4 m de saillie, un seul en deçà ; chaque ressaut prend la moitié de la saillie ; demi-largeur du second : 0,6 fois celle du premier |
| RP-3 | Pilastres arrêtés exactement à l'imposte, où naissent les doubleaux ; bandeau de 0,25 m, en quart de rond sous un listel, saillant de 0,12 m |
| RP-4 | Fenêtres de 0,5 m sur 1,8 m de jour, ébrasées de 1,7 ; le cintre a le centre de l'arc de la niche, l'appui s'en déduit ; une fenêtre par travée, au sud, au fond des niches |
| RP-5 | Contreforts : retraite du dixième de la saillie, à 3,5 m ou à mi-hauteur s'ils sont bas ; tête 0,9 m au-dessus de l'imposte, ou sous la tablette ; pente du glacis de 0,8 pour 1,35 |
| RP-6 | Corniche : rapports de Montmajour (R 4387 [F]), hauteur de corbeau de 0,4 m, largeur de 0,2 m, saillie de 0,22 m. Un contrefort qui monte jusqu'aux corbeaux les interrompt ; plus bas, la file est continue |
| RP-7 | Abside ronde au-dehors, mur de 1,2 m, une fenêtre dans l'axe, appui à 0,3 m sous la naissance en comptant l'ébrasement ; toit de tuile en demi-cône, même corniche que la nef |
| RP-8 | Marches du sanctuaire de 0,2 × 0,32 m ; le mètre de dénivelé est [F], son partage non. Elles sont dans la nef, larges comme l'arc |
| RP-9 | Crête de pierre de 0,3 m à la base, 0,2 m au-dessus de la tuile |
| RP-10 | Façade rapportée à une largeur `corps` : celle de l'édifice hors œuvre, bornée par le pignon (`(faite + 0,4)/1,32`) et par la clef (`clef/1,21`), pour que l'oculus s'ouvre sous la voûte ; 10,0 m à Saint-Gabriel. Sous 6,5 m, la façade à colonnes est refusée |
| RP-11 | Arc haut brisé de rayon 0,6 fois l'ouverture ; oculus centré à 1,04 L au lieu de 1,0 |
| RP-12 | Pignon 0,4 m au-dessus de la tuile, à la pente du toit ; façade en deux couches de 0,6 m |
| RP-13 | Porte de 1,2 × 1,95 m au moins, quelle que soit la largeur ; linteau de 0,4 fois la demi-largeur, tympan nu en retrait de 0,04 m |
| RP-14 | Colonnes lisses ; base, chapiteau et socle aux rapports des autres églises romanes ; corniche du portail saillante de 0,2 diamètre |
| RP-15 | Anneaux de l'oculus plats, de 0,07 et 0,14 m de saillie ; `facade=nue` : oculus sans anneaux, à la même place |
| RP-16 | Trois marches du portail de 0,16 × 0,32 m, le bord de la dalle compris ; larges comme l'arc bas |
| RP-17 | Vantaux rabattus contre le parement intérieur de la façade, ou d'équerre si la nef est trop étroite |
| RP-18 | Matières : murs, voûte et décor en pierre taillée, dehors comme dedans (`exterieur = 1` de `roman.mur`, `roman.abside` et `roman.couronnement`) ; intérieur de l'abside en enduit. Assises de l'image des autres romanes, leur hauteur n'étant pas donnée |

## 3. Écarts à la source

1. Non construits : impostes sculptées, pilastres d'angle de la façade, cannelures des colonnes, symboles des évangélistes, corbeaux sous le linteau.
2. Oculus : centré à 10 m, l'anneau de 2,1 m passerait sous la corniche, dont le dessus est à 9,2 m. À 10,4 m, il va de 9,35 à 11,45 m, entier sous la clef de l'arc haut (12,34 m). Les deux cotes viennent de la même planche, lue à l'œil.
3. Saintes-Maries et Montmajour : façade nue, faute de relevé coté. Niches, pilastres, fenêtres et marches viennent de Saint-Gabriel, comme la hauteur de l'abside aux Saintes-Maries, les travées et la largeur des contreforts à Montmajour. L'abside de Montmajour est déduite : 0,80 fois la nef, dans la règle provençale de 0,75 à 0,93 (R § 17.5).
4. La petite église de Cannes est vérifiée par les tests, mais n'est pas un modèle de la page : elle n'a pas de hauteurs relevées, seulement déduites.

## 4. Fichiers

| Objet | Fichier |
|---|---|
| Grammaire | `data/grammar_romanesque_provence.grammar` |
| Forme | `parameterized_romanesque_provence.{h,cpp}`, `romanesque_parametric_catalog.cpp` |
| Oculus du mur | `romanesque_wall.{h,cpp}` (`Oculus`), clés `oculus`, `rayonOculus`, `nombreOculus` de `roman.mur` (`shape_grammar_roman.h`) |
| Tests | `test/tu_cgarchi_romanesque_provence.cpp`, cas provençaux des suites du mur, des UV, de l'impression et des reliefs, `cgarchi-cli/tests/check_romanesque_provence_commands.py` |
| Page et modèles | `maker/web/provence.html`, `js/pages/provence.js`, `js/church_models.js`, `js/refusals.js` (motifs des 16 contraintes, accentués et aux noms du panneau) ; contrôles : `cgwasm/tools/check_module.mjs`, `check_church_models.mjs`, `material_groups.mjs` |
