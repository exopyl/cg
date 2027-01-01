# Église romane voûtée : lots F (finitions) et C (clocher)

Base : worktree `C:\home\dev\github\exopyl\cg-roman-analyse`, HEAD 43e0850 + version 1 non commitée. La conception n'y a rien modifié ; les lots F et C y sont réalisés (§ 10).
Source : `C:\home\doc\papers\Architecture\Roman\README.md`, noté **R**. [T] texte, [F] gravure, [D] déduit ; [M] mesuré, [V] lu dans le code, [H] hypothèse.

**Résultat.** Les deux lots se construisent avec les terminaux `roman.*` actuels.
- Le C++ de géométrie se limite à deux corrections courtes : la corbeille de `DoCapital` (lot F) et l'image à la pointe d'un cône (lot C).
- Les deux grammaires d'essai sont complètes et prêtes à copier. Les deux corrections sont prototypées, compilées et mesurées hors du dépôt.
- Les deux lots sont réalisés : tests, module wasm et page `maker` contrôlés (§ 8, § 10).

## 1. Décisions et motifs

| Sujet | Décision | Motif |
|---|---|---|
| Finitions par défaut | Actives : `corniche`, `encadrements`, `vitrages` = oui, `vantaux` = ouverts | Comme l'église rurale. La basilique les a éteintes pour garder un maillage déjà livré ; ici la version 1 n'est pas commitée |
| Retour à la version 1 | Les quatre à `non` et `clocher = aucun` | GLB **identique à l'octet** (`0461098e…5be0d`) avec la CLI actuelle, aussi avec `materiaux=non` et `textures` [M]. Après la correction des chapiteaux : mêmes sommets, 2 944 triangles changés sur 59 868, tous dans les corbeilles [M] |
| Corniche | Tablette sur modillons, aux bas-côtés et à l'abside | R se contredit. § 14.3 [T] : Poitou « comme l'Auvergne », corbeaux jusqu'à la fin du XIIe s. § 7.1 [T] : corniche supprimée au profit de chéneaux à parapet. La version 1 est à égout libre : le premier cas s'applique |
| Contreforts | Inchangés, têtes 0,165 m sous la tablette | Garde les pièces de la version 1. L'église rurale, elle, les monte jusqu'à la tablette |
| Bandeaux, chaînes, colonnettes, tympan | Hors lot | Non demandés ; suites possibles |
| Emplacement du clocher | **À l'ouest, hors œuvre, dans l'axe**, devant la façade | Voir ci-dessous |
| `clocher` par défaut | **`aucun`** | R § 9.1 [T] : le porche ouest est la position la plus ancienne, abandonnée vers le début du XIIe s. car elle bouche les jours et l'entrée. Une église à berceau brisé est plus tardive, et la tour cacherait la façade, coupe des nefs |
| Côté de la tour | 0 = murs dans le prolongement de ceux de la nef, 7,0 m | « Un clocher roman monte de fond » (R § 9.1 [T]) ; Roulet : 6,6 m [F]. Cette largeur respecte par construction les contraintes de largeur et de fenêtres |
| Couronnement | `fleche = cone` par défaut, `pavillon` en variante | **Le cône poitevin est faisable à bas coût**, avec `roman.tournee` : R § 9.2 [T], cône posé directement sur le carré au XIIe s., quatre pinacles d'angle |

**Autres emplacements écartés**
- Sur une travée ou un bas-côté : il faut trouer le toit unique et poser la tour sur une pile isolée, parti gothique selon R § 9.1 [T].
- Sur la dernière travée de la nef : usage poitevin, mais pour les nefs uniques [T], et la tour traverserait la voûte.
- Au flanc de la façade : bouche les fenêtres de la première travée.

**Effet de la tour sur l'existant**
- Elle prend le portail et la fenêtre de façade. La façade garde le passage et ses deux fenêtres de bout.
- La nef perd son jour ouest : c'est voulu, sourcé, et à dire dans l'aide de la page.
- Les deux contreforts de façade au droit des murs de nef disparaissent : la tour en tient lieu. Les garder donne 13,1 m² de faces confondues visibles pour une tour de 6,9 m [M].
- Les faîtières s'arrêtent au mur est de la tour. Le toit et la voûte ne changent pas.

**Chapiteaux rayés : cause exacte.** `DoCapital` relie chaque point du cercle au point du carré de même angle polaire. Les tangentes aux deux bouts d'une même génératrice diffèrent alors de 0° au milieu d'un côté à 45° à l'angle. Chaque quadrilatère est donc gauche, et ses deux triangles font un pli qui **ne diminue pas** quand on augmente `segments`.
**Correction** : corbeille développable, soit un triangle plan par côté du carré (sommet au milieu de l'arc) et un secteur de cône par angle. Mêmes sommets, même nombre de faces.

| Pli maximal [M] | 32 segments | 96 | 256 |
|---|---|---|---|
| Église voûtée, avant | 37,7° | 40,2° | 40,9° |
| Église voûtée, après | 12,1° | 4,4° | 1,7° |
| Église rurale (16 pans, quel que soit `segments`) | 34,1° → 22,1° | idem | idem |

Après correction, plus aucune arête rentrante. Les 22° restants de l'église rurale sont l'angle des 16 pans, comme son fût.

## 2. Réglages, pièces, matières, contraintes

### Lot F : 27 → 31 réglages

| Grammaire | Forme | Domaine | Défaut |
|---|---|---|---|
| `corniche` | Cornices | oui (Yes), arceaux (Arches), non (No) | oui |
| `encadrements` | Opening surrounds | oui, non | oui |
| `vantaux` | Door leaves | ouverts (Open), fermes (Closed), non (None) | ouverts |
| `vitrages` | Glazing | oui, non | oui |

Pièces, ajoutées **après** les faîtières dans cet ordre, donc rangs de la version 1 inchangés :

| Groupe | Terminaux | Matière | Pièces |
|---|---|---|---|
| Corniche | `roman.moulure`, `roman.anneau`, `roman.corbeau` | pierre taillée | 84 |
| Encadrements | `roman.piedroit`, `roman.claveau` | pierre taillée | 450 |
| Vantaux | `roman.panneau`, `roman.tournee` | bois, fer | 46 |
| Vitrages | `roman.panneau` | verre, fer | 90 |

Total : 173 + 670 = **843 pièces**, 72 186 faces, à façade nue. La façade poitevine, le défaut, en ajoute 107 : 950 pièces, 86 122 faces.

Formules propres à cette église (le reste vient de la basilique) :
- `zTablette = hauteur − 0,21 pente − epTablette`, `epTablette = max(0,2 ; (avantToit − 0,21) pente + 0,1)`, 0,237 m aux défauts : la tablette touche la tuile, faute de chevrons.
- Largeur des encadrements : entre les contreforts de façade, et hors du portail et du toit de l'abside. Faute de place, les pierres raccourcissent, puis l'encadrement est omis.
- Vantaux ouverts : rabattus si `rabattuVantail ≤ largeur/2` et s'ils évitent le socle et le tailloir de la première pile ; sinon d'équerre ; sinon omis.
- Aucun `require` nouveau.

### Lot C : 31 → 37 réglages

| Grammaire | Forme | Domaine | Défaut |
|---|---|---|---|
| `clocher` | Belfry | aucun (None), tour (Tower), dans cet ordre | aucun |
| `fleche` | Spire | cone (Cone), pavillon (Pyramid roof) | cone |
| `baies` | Bell openings | 1..3 | 2 |
| `baie` | Bell opening width | 0,3..2 m | 1,4 |
| `largeurClocher` | Belfry width | 0..12 m | 0 (déduit) |
| `cloches` | Bells | oui, non | oui |

Pièces de la tour, après les vitrages, les cloches en dernier ; les encadrements des baies de cloches vont avec les autres :

| Pièce | Terminal | Matière |
|---|---|---|
| Quatre murs percés de baies | `roman.mur` | moellon des deux côtés |
| Dalle | `roman.boite` | pierre taillée |
| Cône, quatre pinacles | `roman.tournee` × 5 | pierre taillée |
| ou pavillon | `roman.pyramide` | tuile |
| Encadrements des baies de cloches | si `encadrements = oui` | pierre taillée |
| Plancher, beffroi, cloches | `roman.bois`, `roman.tournee` | bois, bronze, fer |

Total : **1 053 pièces**, 82 934 faces (pavillon : 1 048 et 78 584).

| Cote aux défauts | Valeur | Formule |
|---|---|---|
| Appui des baies | 17,82 m | faîte + 0,20 + 0,35 |
| Haut des murs | 21,85 | appui + 2,7 `baie` + 0,25 ; étage de 4,03 m, soit 0,58 du côté (R : 0,6 à 1,1 ; Roulet 4,1 m) |
| Base du cône | 22,45 | dalle 0,30 + tambour 0,30 |
| Pointe | 35,68 | hauteur 2,1 × diamètre ; diamètre 0,9 × côté (Roulet [F]) |

Encombrement : x −20,30..16,60 ; y ± 8,40 ; z −0,20..35,68.

Contraintes, avec `D` = demi-côté de la tour :

| N° | Condition, si `clocher = tour` | Sujet | Refusée seule par |
|---|---|---|---|
| V29 | emprise des baies + 2 jeu ≤ 2 (D − epaisseur) | baie | `baies=3` ou `largeurClocher=5` ; le motif nomme les deux remèdes |
| V30 | demi-portail extérieur + 3 jeu ≤ D | portail | `largeur=3 abside=2.6 epaisseur=0.8 ressauts=3 portail=2.75 fenetre=0.4 baie=0.8` |
| V31 | max (portail/2, demi-fenêtre ébrasée) + jeu ≤ D − epaisseur | largeurClocher | `largeurClocher=4 baie=0.5` |
| V32 | D + jeu ≤ axe du bas-côté − demi-jour | largeurClocher | `largeurClocher=9.6` ; 9,1 admis |
| V22, V26 | modifiées : la partie qui vise les contreforts centraux ne vaut que sans tour | | |

27 → 31 `require`. Les quatre nouvelles sont chacune seules à refuser leur cas [M].

**Raccord propre à ce lot** : la semelle du beffroi est **posée** sur le plancher (`zSemelle = zPlancher`), au lieu d'y entrer de 0,01 m comme dans l'église rurale. Avec l'entaille, sa face tombait parfois dans le plan d'une rive de planche : 0,034 m² par contact, vu une fois au balayage puis corrigé [M].

## 3. Changements C++

| Fichier | Changement | Effet sur les autres formes |
|---|---|---|
| `src/cgarchi/shape_grammar_roman.cpp:877-910` | `Loft` reçoit une bande à triangles fournis (`strip`, `stripFaces`) ; `turned` n'a plus d'utilisateur, à retirer | Aucun |
| idem, `:1283-1285` (`DoCapital`) | Corbeille développable | Église rurale avec `colonnettes = oui` et `ressauts > 0` : 96 triangles changés, mêmes sommets. Avec `colonnettes=non` ou `ressauts=0` : identique à l'octet |
| `src/cgarchi/romanesque_uv.cpp:111-125` (`Develop (CylinderUv)`), **lot C** | Un coin sur l'axe prend l'angle moyen des deux autres ; aujourd'hui il reçoit l'angle 0, et l'image vrille autour du cône | Église, basilique, voûtée et gothique texturées : identiques à l'octet |
| `shape_grammar_roman.h` | Commentaire de `roman.chapiteau` | — |
| `parameterized_romanesque_vaulted.{h,cpp}` | Choix nommés sur le modèle de `parameterized_romanesque_church.cpp:31-44` ; 4 réglages (F), puis 6 (C) | — |
| `src/cggraph/nodes/shapes/parametric_shape.cpp:256-266` | Note de la forme (elle dit « sans … clocher ») | — |

Identité à l'octet contrôlée pour la correction du chapiteau : basilique et gothique, unies et texturées ; temple et tholos. Les grammaires de rose et de colonne n'utilisent pas `roman` [V] ; sans sortie GLB par défaut, elles restent à contrôler avec `sortie=maillage`.

L'image du cône est en bandes de deux assises, 0,6 m, limitées aux cotes multiples de 0,6 m : à 2 cm près, ce sont des joints d'assise de l'image. La dernière bande, de 2,4 à 3 m, va à la pointe, comme l'unique bande d'un pinacle. Étirement : cône de 0,996 à 1,224, au plus 1,25 pour toutes les tours admises ; pinacles 1,00 [M].

## 4. Fichiers et tests

**À modifier, en plus du § 3** : la grammaire ; `cgarchi-cli/tests/check_romanesque_vaulted_commands.py` ; `maker/web/vaulted.html` ; `maker/web/js/pages/vaulted.js` ; carte dans `maker/web/index.html` ; `cgwasm/tools/{check_module,material_groups}.mjs` ; `maker/web/maker.{js,wasm}` reconstruits ; `src/cgarchi/README.md:63-67` ; `maker/ANALYSE.md` si le nombre de réglages y figure ; `romanesque_vaulted_implementation.md`. Aucun fichier source nouveau, donc rien à changer dans CMake.

| Fichier | Changement attendu |
|---|---|
| `test/tu_cgarchi_romanesque_vaulted.cpp` | Ajouter un jeu « nu » (finitions à `non`) et y rattacher les tests écrits sur 173 pièces. Défaut : 843 pièces. Ligne 1217 : 27 → 31 → 37. Lignes 1174 et 1246 : 173 → 843. Matières ligne 1268 : 5 → 8. Les réglages de la tour se testent avec Belfry = Tower |
| `test/tu_cgarchi_romanesque_uv.cpp` | **Rouge prévu** : limite `Round` 1,40. La corbeille de l'église rurale passe de 1,393 à 1,453 [M] ; 1,46 pour les seules corbeilles, `Round` restant à 1,40. `IsVaulted` suppose « ni vantaux » : à revoir. Ajouter un cas avec tour |
| `test/tu_cgarchi_romanesque_print.cpp:317` | Ajouter bois, verre, fer |
| `..._stone_relief.cpp:1028`, `..._tile_relief.cpp:562` | Rejouer avec finitions, puis avec tour. Pans de tuiles : 50, ou 54 avec le pavillon |
| `test/tu_cgarchi_romanesque_church.cpp:1187-1212` | Symétries de la corbeille : doivent rester vertes ; ajouter le contrôle du pli |
| `cgwasm/tools/check_module.mjs` | Ligne 170 : entrée `DECORS[VAULTED]`. Ligne 178 : `romanMatters` sans charpente. Ligne 267 : 27 → 31 → 37. `ADMITTED` complété. Ligne 317 : `glazed` à `true` |
| `cgwasm/tools/material_groups.mjs:79, 263` | dallage, pierre_taillee, enduit, moellon, tuile, bois, fer, verre ; avec cloches, + bronze |

Inchangés : 36 formes au catalogue, comptes de `tu_cggraph_*`, `MAKER_EXPECTED_SHAPES`.

**Page `maker`** : retirer `fittings: false` ; compléter `MATTERS` (bois, verre, fer, puis bronze) ; intertitres « Finitions » (premier réglage : Cornices) et « Clocher » (Belfry). Ordre de `GetParameters` : …, Buttress projection, Belfry, Spire, Bell openings, Bell opening width, Belfry width, Bells, Cornices, Opening surrounds, Door leaves, Glazing, Segments, Materials.

## 5. Étapes

**F0. Copie.** Mettre à l'abri les fichiers du § 8 (le scratchpad n'est pas durable) et relever les sha256 des GLB de toutes les grammaires.

**F1. Chapiteau.** *Accepté si* : pli maximal < 13° à 32 segments, < 5° à 96, < 2° à 256 ; aucune arête rentrante ; mêmes sommets et même nombre de faces ; seules changent la voûtée et l'église rurale à colonnettes.

**F2. Grammaire F, forme et tests.** *Accepté si* : 843 pièces et 72 186 faces ; toutes fermées ; 0 m² coplanaire visible ; finitions à `non` : même GLB que la version 1 après F1 (`6ee6e8ea…a4902`) ; forme = grammaire au bit près.

**F3. Impression, wasm, page.** *Accepté si* : STL fermé et 3MF avec et sans reliefs ; `check_module.mjs` vert avec 36 formes et 4 gothiques ; page regardée, chapiteaux de près compris.

**F4. Documents.** Plan, registre, journal, README ; liste des fichiers à stager et message de commit. **Le lot F est livrable ici.**

**C1. Pointe du cône** (`romanesque_uv.cpp`). *Accepté si* : étirement du cône entre 0,95 et 1,26 ; GLB texturés des quatre édifices inchangés.

**C2. Grammaire C, forme et tests.** *Accepté si* : `clocher=aucun` donne le GLB du lot F à l'octet ; tour : 1 053 pièces au cône, 1 048 au pavillon ; les quatre contraintes vues chacune seules ; baies, passage du portail et voûtes libres.

**C3. Impression, wasm, page ; C4. Documents.** Mêmes critères que F3 et F4, avec les deux couronnements.

## 6. Contrôles et cas négatifs

| Contrôle | Doit échouer sur | Vu |
|---|---|---|
| Pli de la corbeille | ancien `DoCapital` | 40,2° |
| Faces confondues | contreforts centraux gardés, `largeurClocher=6.9` | 13,1 m² visibles |
| Rayons à travers chaque baie | V32 retirée, `largeurClocher=9.6` | 23 rayons sur 106 arrêtés à chaque fenêtre de bout |
| Pièces reliées au sol | `axePinacle = 1.2 * demiClocher` | 4 pièces isolées |
| Semelle du beffroi | entaille de 0,01 m, réglages de `cas.sh` | 0,068 m² |
| Chaque contrainte seule | la contrainte retirée | V30, V31, V32 : le cas passe ; V29 : `roman.mur` refuse, motif moins clair |
| Étirement de l'image du cône | ancien `Develop` | 1,43 à la pointe |
| Balayage, valeurs rondes comprises | — | § 8 |

Rayons verticaux sous les voûtes : mêmes comptes avec et sans tour (11 226 enduit, 3 174 pierre).

## 7. Registre, limites, réserves, questions

**Conventions, à la suite de RV-21**
- RV-22 cotes des encadrements, des vantaux et des vitrages reprises de l'église (RM-35 à RM-46, RM-56 à RM-59) ; celles de la corniche sont en RV-53.
- RV-23 finitions actives par défaut ; vitrage plus courant à l'époque gothique [T].
- RV-24 têtes de contreforts à 0,2 m sous la tablette.
- RV-25 tour ouest dans l'axe ; fenêtre de façade reportée sur elle ; pas de contreforts centraux.
- RV-26 côté égal à la largeur hors œuvre de la nef ; épaisseur des murs commune.
- RV-27 deux baies de 1,4 m, trumeau de 0,45 ; élancement 2,7 pris à Spire [F].
- RV-28 cône droit, proportions de Roulet [F] ; dalle 0,30 en débord de 0,15 et tambour 0,30 sans source.
- RV-29 pinacles : présence sourcée, cotes sans source (rayon 0,12 D, axe à 0,85 D).
- RV-30 cône plein, alors que R donne 0,3 à 0,5 m d'épaisseur.
- RV-31 pavillon à la pente du toit.
- RV-32 image du cône en bandes de deux assises, limites aux cotes multiples de 0,6 m ; pinacles d'une seule bande.
- RV-33 semelle du beffroi posée.

**Limites** : ni écailles, ni arcature aveugle, ni étages en retraite, ni voûte ou escalier dans la tour ; ni bandeaux, ni chaînes d'angle ; cloches et beffroi repris de l'église.

**Réserves**

| Réserve | Sens | Levée |
|---|---|---|
| Image du cône : joint d'assise doublé, de 1 à 3 cm, à certaines limites de bande ; joints verticaux décalés d'une bande à l'autre | visible de près seulement [M] | la table des assises n'est pas exactement au pas de 0,3 m : au besoin, limites lues dans l'image |
| Image étirée sur les chapiteaux des colonnes minces : 4,74 à `colonne=0.2`, 1,55 aux défauts ; antérieur aux lots F et C | pierre de la corbeille déformée | dette : image propre à la corbeille. Limite de 1,55 aux défauts tenue par `tu_cgarchi_romanesque_uv.cpp` |
| Église rurale : pli de 22,1°, juste au-dessus du seuil de 22° de sa page | arêtes des corbeilles nettes, comme le fût à 16 pans | page regardée en F3 : corbeilles à facettes, sans rayures |
| Poids : +21 % de faces au lot F, +39 % avec la tour | affichage plus long : 143 ms contre 90 sans finitions, au premier affichage de la page ; 883 ms du clic à l'image (une mesure) [M] | avec la tour : 144 à 192 ms, contre 125 à 138 sans tour, quatre mesures [M] |
| Bas-côtés : les gardes `cornicheBasCote`, `horsBaie` et le cas à deux modillons de `nModillons` sont toujours satisfaits, car V8 et V10 tiennent le cintre à environ 1,2 m sous l'égout | garde inutile, sans effet | retirées au lot C, GLB inchangés ; `horsBaie` ne sert plus qu'à l'abside |
| La hauteur des encadrements des bas-côtés dépend de `corniche` | les finitions ne sont pas toutes indépendantes | voulu : l'encadrement s'arrête sous la tablette |
| Image d'un chapiteau vu de près : un joint oblique court sur un pan de la corbeille | trait isolé, vu à 2,7 m | au besoin, image propre à la corbeille |
| Beffroi de l'église rurale : même entaille | risque rare de faces confondues ; aucun cas parmi ceux essayés | dette, hors lot |
| Fusion avec le chantier gothique, qui modifie `src/cgarchi/README.md` | conflit possible | `git merge-file` sur des copies |

**Questions bloquantes** : aucune. Les deux choix qui restaient à confirmer le sont : § 9.

## 8. Mesures et fichiers

| Mesure [M] | Résultat |
|---|---|
| F, tour au cône, tour au pavillon | 843, 1 053, 1 048 pièces : toutes fermées, 0 m² coplanaire, toutes reliées au sol |
| Baies et portail, aux défauts | 16 baies (F) et 24 (tour) : aucun rayon arrêté, sans vitrages, vantaux ni cloches |
| Balayage F | 2 062 cas : 802 maillages sains, 1 260 refus, tous des contraintes |
| Balayage F + C, version finale, tour | 756 cas : 278 sains, 478 refus, tous des contraintes |
| Balayages des versions précédentes de C | 4 780 cas : un seul défaut, la semelle, corrigé depuis |
| Impression au 1/100, tous reliefs | F : 1 022 740 triangles, STL de 51 Mo. Tour au cône : 1 121 932 triangles, STL de 56 Mo, fermé. Reliefs acceptés pour les deux couronnements |
| Dérivation par la CLI, écriture du GLB comprise | 140 à 166 ms, avec ou sans tour |

**Grammaires et prototypes**
- `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\finitions\f.grammar` (lot F, 929 lignes, sha256 `a1cbf731…5c1ea3`)
- `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\finitions\fc.grammar` (lots F + C, 1 192 lignes, sha256 `55629233…9ee33eba`)
- `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\finitions\patched.cpp` (`shape_grammar_roman.cpp` corrigé)
- `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\finitions\patched_uv.cpp` (`romanesque_uv.cpp` corrigé)
- `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\finitions\cli3.exe` (CLI avec les deux corrections)

Ne pas utiliser `fc_v1_obsolete.grammar` ni `fc_v2_obsolete.grammar`, du même dossier.

**Modèles**
- `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\finitions\eglise_finitions.glb`
- `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\finitions\eglise_clocher.glb`

**Vues** (bois, fer, verre et bronze y sont gris : `render.py` ne connaît pas leurs couleurs)
- `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\finitions\vue_finitions_facade_chevet.png`
- `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\finitions\vue_chapiteau_avant_apres.png`
- `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\finitions\vue_clocher_cone.png`
- `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\finitions\vue_clocher_pavillon.png`
- `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\finitions\vue_coupe_axe.png`
- `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\finitions\vue_portail_beffroi.png`

**Outils**, même dossier : `sweep4.py` (balayage), `baies.py` (rayons), `appuis.py` (pièces reliées), `bell.py` (plis), `etire.py` et `etire_chap.py` (étirement des images), `cmpglb.py`, `stlclosed.py`, `isole.sh` (contraintes une à une ; y remplacer `fc2.grammar` par `fc.grammar`), `cas3.sh` (cas de la semelle ; y remplacer `fc3.grammar` par `fc.grammar`).

**Non vérifié**
- Reliefs d'impression exportés et contrôlés fermés, mais non regardés ; aucun trancheur essayé ; page vue dans Edge sans interface seulement.
- GCC : non essayé.

## 9. Choix confirmés par l'utilisateur

| Choix | Retenu | Écarté |
|---|---|---|
| Clocher par défaut | `clocher = aucun` | `clocher = tour` par défaut |
| Rive des toits | corniche à modillons (`corniche = oui`) | parapet à chéneau |

## 10. Journal de prédictions

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| F0 | GLB de l'église voûtée de la version 1 : `0461098e…5be0d` | sha256 de 23 GLB, toutes les grammaires | conforme | aucun | — |
| F1 | pli de 12,1°, 4,4°, 1,7° à 32, 96, 256 segments ; seules changent la voûtée et l'église rurale à colonnettes | `bell.py`, `cmpglb.py`, sha256 | conforme : 12,12°, 4,37°, 1,68° ; 2 944 triangles (voûtée) et 96 (rurale) changés, mêmes sommets [M] | aucun | — |
| F2 | 843 pièces, 72 186 faces ; rouges : `Round` 1,453, matières 3MF, comptes | `TU.exe`, `check.py`, sha256 | conforme : toutes fermées, 0 m² coplanaire ; finitions à `non` = F1 à l'octet ; 409 maillages et 643 refus au balayage, tous des contraintes [M] | un test réécrit | hauteur des encadrements des bas-côtés liée à la corniche |
| F3 | STL fermé, 3MF avec et sans reliefs ; module vert ; rayures disparues | `stlclosed.py`, `check_module.mjs`, page dans Edge sans interface | 12 exports fermés (jusqu'à 1 024 530 triangles) ; 36 formes, 4 gothiques, aucun échec ; vues conformes [M] | aucun | — |
| F4 | sha256 finaux = ceux de F2 | `glbs.sh` | 23 identiques à F2 ; 6 différents de F0, ceux qu'annonce le § 3 [M] ; suite de tests : 5 048 verts, 0 rouge, 56 désactivés | aucun | — |
| C1 | étirement de 0,95 à 1,26 ; aucun GLB changé | `etire.py`, sha256, test | cône 0,996 à 1,200, pinacles 0,990 à 1,253 ; 23 GLB identiques ; ancien `Develop` vu rouge [M] | aucun | — |
| C2 | 1 053 pièces (pavillon 1 048) ; `clocher=aucun` = lot F à l'octet ; quatre contraintes seules | `TU.exe`, sha256 | conforme ; GLB au cône identique au prototype ; 400 tirages propres à la tour : 172 maillages sains, 228 refus, tous des contraintes [M] | aides de test revues | elles supposaient la maçonnerie avant les vantaux ; or la tour vient après |
| C3 | exports fermés, module vert, vues conformes | `stlclosed.py`, `check_module.mjs`, page | 4 exports fermés (jusqu'à 1 218 368 triangles) ; 36 formes, 4 gothiques, aucun échec ; vues conformes, joint entre bandes consigné [M] | aucun | — |
| C4 | sha256 finaux = ceux du lot F | `glbs.sh`, suite de tests | 23 identiques ; suite de tests : 0 rouge sur 5 062, dont 13 sautés (OpenSCAD absent, une rosace), et 56 désactivés | aucun | — |
| Revue | limites de bandes sur les joints, en grammaire seule, étirement de 0,95 à 1,26 | captures, `etire.py`, sha256 | plus d'assise coupée à mi-hauteur ; 0,996 à 1,224 ; 82 934 faces au lieu de 83 126 ; 23 GLB identiques ; corbeilles de la voûtée jugées, de 0,520 à 1,548 [M] | leur étirement n'était pas contrôlé | règle sautée faute d'archivolte |
