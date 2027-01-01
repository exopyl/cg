# Église romane à trois nefs voûtées (type poitevin) : plan d'implémentation

Base : `43e0850`, worktree `C:\home\dev\github\exopyl\cg-roman-analyse`. La conception n'a modifié aucun fichier du dépôt ; la grammaire y a été copiée au lot L0.
Source : `C:\home\doc\papers\Architecture\Roman\README.md`, noté **R** ; [T] texte, [F] gravure, [D] déduit. Statuts de ce plan : [M] mesuré, [V] lu dans le code, [H] hypothèse.

**Résultat principal.** Le risque de raccord est levé : une église entière, et pas seulement une travée, se construit avec les terminaux `roman.*` actuels, sans C++. 173 pièces fermées, 0 m² de faces coplanaires superposées de même sens [M]. Cet essai est la grammaire livrée au lot L0, `src/cgarchi/data/grammar_romanesque_vaulted.grammar`, copiée de :
`C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\poitou\grammar_romanesque_vaulted.grammar`
Le scratchpad n'est pas durable. Aux lots L1 et L2 la grammaire du dépôt a perdu trois `require` (§ 4) et reçu la clé `deroule` ; après la revue de code, V28, un dosseret plus saillant et un socle qui suit la colonne : 460 lignes, sha256 `f1baaf57…c488e`. Aux défauts, le GLB a toujours 173 pièces, 59 868 faces et 30 224 sommets ; seuls les dosserets changent (sha256 `d59822e1…` → `0461098e…5be0d`).

**Finitions** (corniche, encadrements, vantaux, vitrages : quatre réglages de plus, trente et un en tout ; 843 pièces aux défauts) : `romanesque_vaulted_finishes_belfry.md`. **Clocher** (tour ouest en option, absente par défaut : six réglages de plus, trente-sept en tout) : même document. **Fenêtres, portail et grandes arcades brisés** (trois réglages de plus, quarante en tout, à 0,5 par défaut), **façade poitevine** (un de plus, quarante et un, **par défaut**), **absidioles** (trois de plus, quarante-quatre, absentes par défaut) et **voûtes d'arêtes des bas-côtés** (un de plus, quarante-cinq, demi-berceaux par défaut) : `romanesque_vaulted_extensions.md`. **Aux défauts : 950 pièces, 86 122 faces, 44 905 sommets** ; avec `corniche=arceaux`, 996 et 89 498 [M]. L'église est celle du Poitou (`regional_churches_plan.md`, R1c) : façade poitevine, colonnes de 0,40 m, corniche de pierre tendre, ni linteau ni tympan à aucun réglage.

Les comptes et mesures ci-dessous sont ceux de l'église nue, que redonnent les quatre réglages des finitions à `non`, `facade=nue` et `colonne=0.5` : même GLB, à l'octet [M].

## 1. Décisions, motifs, écarts

| Sujet | Décision | Motif |
|---|---|---|
| Nom | Grammaire `romanesque-vaulted/v2`, forme « Romanesque Vaulted Church », `shape.romanesque.vaulted`, fichier `grammar_romanesque_vaulted.grammar`, classe `ParameterizedRomanesqueVaulted` | Nomme la structure (nef voûtée), pas la province : d'autres écoles pourront s'y ajouter. Aucun réglage d'école dans ce lot |
| Bibliothèque | `uses roman` seul | `AddPrintReliefs` refuse le relief des pierres dès qu'une pièce vient de `gothique.*` (`romanesque_print.cpp`) [V] |
| Arcs | Points du cercle par `t = tan(a/2)` : `cs = (1−t²)/(1+t²)`, `sn = 2t/(1+t²)` | Exact sur le cercle, sans sinus ni série, et `brisure` reste un réglage libre |
| Berceau | `brisure` = rayon / largeur, de 0,5 (plein cintre) à 1 | 0,71 donne la clef à 15,99 m (R : ≈ 16 [F]). 0,5 et 1 construits [M] |
| Demi-berceau | Quart de cercle ; naissance déduite : `naissance − basCote` | R : sommet du demi-berceau et naissance de la nef au même niveau, 12,5-12,8 m [F]. Pas de réglage superflu |
| Appui du berceau | Lit de pose **incliné** : le mur monte de `naissance` (côté nef) à `naissance + 0,5` (côté bas-côté) | Le demi-berceau bute sur un vrai parement ; la ligne `sousToit` du mur se cache derrière lui |
| Piles | Pile carrée = reste du mur entre arcades ; colonnes engagées sous les doubleaux et au mur extérieur ; dosseret plat au dos de la pile | R [T] : colonnes engagées à Vieux-Parthenay (l. 2052) ; noyau carré cantonné en Poitou |
| Contreforts | Deux pièces : `roman.boite`, puis glacis en `roman.moulure` | Le relief des pierres ne reconnaît un contrefort que dans une `roman.boite` (`romanesque_stone_relief.cpp:429`) [V] |
| Baies et arcades | **Plein cintre** par défaut ; fenêtres, portail et grandes arcades brisés en option (`romanesque_vaulted_extensions.md`, lot A) | Voir l'écart 1 |

**Écarts à la source**
1. À Vieux-Parthenay l'arc brisé passe aussi aux baies [T], « par pure raison de goût ». Aux défauts, seules les voûtes sont brisées, comme à Saint-Eutrope de Saintes [T] ; `brisureFenetres`, `brisurePortail` et `brisureArcades` brisent les baies.
2. Pente de 0,72 (35,8°), alors que R donne 18 à 26° pour la tuile : c'est celle qu'imposent le mur à 11,8 m et le faîte à 17,4 m [F]. Sous 0,63, le toit coupe le berceau [M].
3. Chéneaux, parapets et gargouilles poitevins [T] absents : égout libre.
4. Comble fermé, donc sans charpente construite.
5. Chevet à une abside. Le déambulatoire, courant en Poitou, est hors lot.

## 2. Plan et coupe par défaut

```
 y=  7,6 +--[]------[]------[]------[]------[]--+   mur exterieur 1,0 ; contreforts 0,9 x 0,6
     6,6 |   o  =   o   =   o   =   o  (fenetres)|   colonnes engagees o
         |      bas-cote 3,1                     |
     3,5 |---##------##------##------##---       |
     2,5 |   o       o  pile 1,1 x 1,0           |--.
 porte 2 |        nef 5,0 (6,0 entre axes)      arc  ) abside r 2,3 / 3,3
     0   +-- x -12,5 / -11,5 ........ 11,5 / 12,5 --+- 15,8
```

| z (m) | Cote | Formule |
|---|---|---|
| 17,47 / 17,27 | faîte, dessus / dessous | `zFaite = hauteur + yBExt × pente`, + 0,20 |
| 15,99 | clef du berceau | `naissance + √(rNef² − cNef²)` ; `rNef = largeur × brisure` = 3,55 ; `cNef = rNef − largeur/2` = 1,05 |
| 13,10 | haut du lit de pose | `naissance + 0,5` |
| 12,60 | naissance du berceau, sommet des demi-berceaux | `naissance` |
| 11,80 | mur extérieur, au nu | `hauteur` |
| 11,35 / 9,60 | clef / naissance des arcades | `arcade + (travee − pile)/2` |
| 11,21 / 10,61 | glacis des contreforts, haut / bas | `hauteur − 0,4 × pente − 0,3`, puis − `saillie` |
| 10,90 | dos du demi-berceau au mur | `naissanceBas + √((basCote+0,3)² − basCote²)` |
| 9,50 | naissance des demi-berceaux | `naissance − basCote` |
| 10,80 / 8,40 | jour de façade | `appuiFacade` |
| 8,00 / 5,60 | jour des bas-côtés | `appui`, + `elancement × fenetre` |
| 10,45 / 8,40 | clef de l'arc triomphal / naissance du cul-de-four | `hauteurAbside + abside/2 − 0,25` |
| 11,53 | sommet du toit de l'abside | `zAbside` |

`yInt` 2,5 ; `yExt` 3,5 ; `yBInt` 6,6 ; `yBExt` 7,6. De l'axe de la pile au parement extérieur : 4,6 m (R : ≈ 4,6 [F]).
Encombrement [M] : x −13,30..16,60 ; y ± 8,40 ; z −0,20..17,532.

## 3. Pièces, terminaux, matières

Ordre d'émission :

| Pièce | Terminal | Matière |
|---|---|---|
| Sol | `roman.sol` | dallage |
| Murs de nef S, N | `roman.mur` : `arcades`, `contourInterieur`, `sousToit = naissance + 0,15` | enduit des deux côtés |
| Murs extérieurs S, N ; façade | `roman.mur` | moellon / enduit |
| Mur est, abside, couronnement | `roman.mur`, `roman.abside`, `roman.couronnement` | comme la basilique |
| Berceau ; demi-berceaux S, N | `roman.prisme` | enduit |
| Par ligne de piles, d'ouest en est : 2 tailloirs ; 2 colonnes de nef ; doubleau ; puis S et N : colonne du mur, dosseret, arceau | `roman.boite`, `roman.tournee` × 2 et `roman.chapiteau` (colonne = socle, base, fût, chapiteau), `roman.prisme` | pierre taillée |
| Contreforts : paires S-N, puis 4 en façade | `roman.boite` + `roman.moulure` | pierre taillée |
| Toit ; faîtières | `roman.prisme`, `roman.faitiere` | tuile |

Compte : `12 + 23(travees−1) + 2(2(travees+1)+4) + 1 + faîtières` = 12 + 92 + 32 + 1 + 36 = **173** [M]. `imposte = 0` : 165 ; `saillie = 0` : 141 ; `travees = 4` : 140 [M].

**Règles de raccord à conserver**
- Contact par faces opposées : berceau sur mur, demi-berceau contre les deux murs, voûtes contre façade et mur est.
- Doubleaux et arceaux entrent de 0,05 m dans leur voûte.
- Pour éviter deux plans confondus : bout haut des arceaux 0,03 m dans le mur ; socles à −0,07 m alors que les murs sont à −0,10 ; dosseret (0,50 m) plus étroit que l'arceau (0,60 m), et saillant de 0,32 m, plus que tout tailloir (`imposte` ≤ 0,30).
- `PrismMesh` bascule les diagonales des abouts où la découpe d'oreilles laisse un triangle de 10 µm de haut ou moins (sommets non voisins alignés) ; nombre et rang des triangles inchangés, donc `deroule` aussi.

**Une seule clé C++, au lot L2**, pour les textures :
`roman.prisme (matiere) { section polygone m, debut m, fin m [, deroule 1] }`
- `deroule = 1` : l'image des faces latérales se développe sans rupture le long du contour, couture sur l'arête qui ferme la section ; abouts inchangés. `0` ou absent : comportement actuel, à l'octet.
- Besoin mesuré : avec `textures`, 106 arêtes courbes d'enduit et 590 de pierre taillée ont une rupture d'UV (24 et 70 dans la basilique) [M]. `DoPrism` pose chaque facette dans son propre plan.
- Réalisation : une `AffineUv` par arête, sans type nouveau. `PrismMesh` émet `2(n−2)` triangles d'abouts, puis deux par arête (`classical_greek_prism.cpp:102-110`) ; ses `n` premiers sommets sont la section nettoyée, sens direct. Affecter les surfaces par ce rang, pas par la normale. `alongV` = direction de l'arête ; `alongU = normale × alongV` (pas de miroir) ; `at[1]` = longueur cumulée.
- Dans la grammaire : la clé va sur berceau, demi-berceaux, doubleaux, arceaux ; pas sur le toit. Leurs coutures tombent déjà sur un lit ou un pied caché.

## 4. Réglages et contraintes

| Forme | Grammaire | Domaine | Défaut |
|---|---|---|---|
| Nave width | `largeur` | 3..10 m | 5 |
| Aisle width | `basCote` | 1,5..6 m | 3,1 |
| Bay length | `travee` | 2,5..8 m | 4,6 |
| Bays | `travees` | 2..12 | 5 |
| Wall thickness | `epaisseur` | 0,6..2 m | 1 |
| Outer wall height | `hauteur` | 5..20 m | 11,8 |
| Roof slope | `pente` | 0,3..1,2 | 0,72 |
| Vault springing | `naissance` | 4..18 m | 12,6 |
| Vault pointedness | `brisure` | 0,5..1 | 0,71 |
| Rib projection | `doubleau` | 0,1..0,5 m | 0,25 |
| Pier width | `pile` | 0,6..2,5 m | 1,1 |
| Arcade springing | `arcade` | 2..15 m | 9,6 |
| Impost projection | `imposte` | 0, ou 0,01..0,3 m | 0,08 |
| Column diameter | `colonne` | 0,2..0,6 m | 0,4 |
| Apse diameter | `abside` | 2..9 m | 4,6 |
| Apse height | `hauteurAbside` | 2..14 m | 8,4 |
| Apse windows | `fenetresAbside` | 0..3 | 3 |
| Window width | `fenetre` | 0,15..2 m | 0,8 |
| Window ratio | `elancement` | 1..5 | 3 |
| Window splay | `ebrasement` | 1..2,5 | 1,7 |
| Aisle window sill | `appui` | 0,5..15 m | 5,6 |
| Facade window sill | `appuiFacade` | 2..16 m | 8,4 |
| Portal width | `portail` | 0,8..4 m | 2 |
| Portal orders | `ressauts` | 0..3 | 2 |
| Buttress projection | `saillie` | 0, ou 0,01..1,5 m | 0,6 |
| Segments | `segments` | 32..512 | 96 |
| Materials | `materiaux` | oui, non, textures | oui |

27 réglages. Les 26 autres que `travees`, comme lui, changent tous le GLB [M].

Contraintes : 27 `require`, dont 2 pour `imposte` et `saillie` (0, ou ≥ 0,01). V3, V17 et V27 ont été **retirées** au lot L1, faute de pouvoir être violées seules [M] : V3 et V27 sont toujours vraies dans les domaines (0,5 + 0,1 ≤ 1,5 ; pied du glacis ≥ 2,72 m) ; V17 est dominée par V7, V14 et V16. Chacune des 27 présentes a un réglage qu'elle est seule à refuser, dans le test. Notations : `jeu` = 0,1 ; `dE` = demi-largeur ébrasée 0,68 ; `g` = élargissement 0,28 ; `hF` = 2,4.

| N° | Condition | Sujet | Aux défauts |
|---|---|---|---|
| V1 | `travee − pile − 2 imposte ≥ 0,8` | pile | 3,34 |
| V2 | `pile/2 ≥ 0,36 + jeu` | pile | 0,55 ≥ 0,46 |
| V3 | retirée | — | — |
| V4 | clef d'arcade + `jeu ≤ naissance` | arcade | 11,45 ≤ 12,6 |
| V5 | `naissance − basCote ≥ 2` | naissance | 9,5 |
| V6 | écart du dos du berceau au toit ≥ `jeu` | pente | 0,68 |
| V7 | écart du dos des demi-berceaux et du rein au toit ≥ `jeu` | hauteur | 1,06 |
| V8 | dos du demi-berceau au mur + `jeu ≤ hauteur` | hauteur | 11,0 ≤ 11,8 |
| V9 | `appui − g ≥ 2 jeu` | appui | 5,32 |
| V10 | `appui + hF + g + jeu ≤ naissanceBas` | appui | 8,38 ≤ 9,5 |
| V11 | `dE + jeu ≤ travee/2 − 0,36` | fenetre | 0,78 ≤ 1,94 |
| V12 | `dE + jeu ≤ basCote/2` | fenetre | 0,78 ≤ 1,55 |
| V13 | `fenetre + 0,9 + 2 jeu ≤ travee`, si contreforts | fenetre | 1,9 ≤ 4,6 |
| V14 | `abside ≤ largeur` | abside | 4,6 ≤ 5 |
| V15 | toit de l'abside + `jeu` avant le jour des fenêtres est | abside | 3,7 ≤ 4,65 |
| V16 | clef de l'arc triomphal + `jeu ≤ naissance` | hauteurAbside | 10,55 ≤ 12,6 |
| V17 | retirée | — | — |
| V18, V19 | fenêtres de l'abside, largeur puis hauteur | fenetre, hauteurAbside | 0,78 ≤ 0,88 ; 5,14 ≥ 0,2 |
| V20 | `0,22 ressauts + jeu ≤ epaisseur` | ressauts | 0,54 ≤ 1 |
| V21, V22 | portail dans la nef ; entre les contreforts de façade | portail | 1,1 ≤ 2,5 ; 1,54 ≤ 2,55 |
| V23 | arc extérieur du portail + `jeu ≤ appuiFacade − g` | appuiFacade | 4,54 ≤ 8,12 |
| V24 | fenêtre de façade + `jeu ≤ naissance` (prudent) | appuiFacade | 11,18 ≤ 12,6 |
| V25 | `dE + jeu ≤ largeur/2` | fenetre | 0,78 ≤ 2,5 |
| V26 | fenêtres de bout entre les contreforts de façade | fenetre | 0,5 ≤ 1,6 |
| V27 | retirée | — | — |
| V28 | `doubleau ≤ 0,36`, demi-côté du chapiteau ; au-delà, le pied des doubleaux et des arceaux porte à faux. Domaine du réglage inchangé (0,1..0,5) | doubleau | 0,25 ≤ 0,36 |

Écart de V6, avec `s = √(1+p²)` : si `rDos·p/s > cNef`, `zFaite + p·cNef − naissance − rDos·s` ; sinon l'écart à la clef.

Limites, un seul réglage bougé [M] : `pente` ≥ 0,630 ; `naissance` 11,48..13,18 ; `hauteur` ≥ 11,22 ; `brisure` ≤ 0,938 ; `largeur` ≤ 6,61 ; `basCote` ≤ 4,22 ; `travee` ≤ 6,90 ; `pile` ≥ 0,92 ; `arcade` ≤ 10,75 ; `fenetre` ≤ 0,917 ; `hauteurAbside` ≤ 10,45 ; `portail` ≤ 3,79 ; `doubleau` ≤ 0,36.

## 5. Fichiers

**À créer**
- `src/cgarchi/data/grammar_romanesque_vaulted.grammar` (fait, L0)
- `src/cgarchi/parameterized_romanesque_vaulted.{h,cpp}`, sur le modèle de la basilique ; `kProjections` = `imposte`, `saillie`
- `test/tu_cgarchi_romanesque_vaulted.cpp` (ramassé par le GLOB, `test/CMakeLists.txt:11`)
- `cgarchi-cli/tests/check_romanesque_vaulted_commands.py`
- `maker/web/vaulted.html`, `maker/web/js/pages/vaulted.js`
- ce document

**À modifier**

| Fichier | Changement |
|---|---|
| `src/cgarchi/CMakeLists.txt:158-174` | Bloc d'embarquement de même forme, fonction `RomanesqueVaultedGrammarText` |
| `shape_grammar_roman.h:9-13, 78, 226, 236` ; `.cpp:379, 1512, 1615` | Accesseurs `RomanesqueVaultedGrammarText()` et `RomanesqueVaultedGrammar()` ; clé `deroule` |
| `romanesque_parametric_catalog.cpp:17` | Troisième entrée, **en dernier** |
| `cgarchi-cli/main.cpp:21, 764` | Identifiant et chargement |
| `src/cggraph/nodes/shapes/parametric_shape.cpp:242-258` | Note de la forme, après la basilique |
| `cgwasm/wasm_api.cpp:78, 333, 350` | Inclusion ; branche de `shapeError`. `exportPrint` passe par `RomanesquePrintable` : rien à faire |
| `cgwasm/tools/check_module.mjs`, `material_groups.mjs:64-79` | Voir L4 |
| `.github/workflows/build.yml:553` | `MAKER_EXPECTED_SHAPES` 35 → 36 |
| `maker/web/index.html:67` ; `maker/ANALYSE.md:433-451` | Carte ; 14 → 15 générateurs |
| `src/cgarchi/README.md:63`, `cgarchi-cli/README.md:44, 53`, `cgwasm/package/README.md:61-64` | Une entrée chacun. Le `README.md` de la racine ne cite aucune forme : inchangé |
| `maker/web/js/print_export.js`, `maker/web/style.css` | Note d'impression sans `Glazing` ni `Door leaves` ; marge des intertitres |

**Comptes de tests**

| Fichier | Avant → après |
|---|---|
| `test/tu_cggraph_nodes.cpp:286-288, 326, 327` | 35 → 36 (et commentaire) ; 71 → 72 ; 78 → 79 |
| `test/tu_cggraph_nodes_shapes.cpp:162, 163, 168-180, 198` | 35 → 36 ; 34 → 35 ; romanes 2 → 3 ; ajouter `roman[2].name` |
| `test/tu_cggraph_shape_catalog_id.cpp:47, 82, 167` | `kTypesAfterQ3` ; 35 → 36 ; catégorie `romanesque` 2 → 3 |
| `test/tu_cggraph_parameter_id.cpp:191` | `kTypesAfterQ3` |
| `test/tu_cgarchi_romanesque_church.cpp:2703` | 2 → 3 |

Étendre à la nouvelle forme, sans changer l'existant : `tu_cgarchi_romanesque_print.cpp:197, 305, 385`, `..._uv.cpp:165, 320`, `..._stone_relief.cpp:1021`, `..._tile_relief.cpp:542`.

⚠ **Fusion.** L'arbre principal a des changements non commités dans `README.md`, `cgarchi-cli/README.md`, `src/cgarchi/README.md` et `debt_cgarchi.md`. Les ajouts du lot L5 évitent leurs lignes : fusion à trois simulée sans conflit [M] ; ne pas toucher `debt_cgarchi.md` ici (voir § 8). Ne pas toucher `shape_grammar_gothic.*`.

## 6. Lots

**L0. La grammaire donne une église.** Réalisé (§ 10). Copier la grammaire dans `data/`, puis :
`cgarchi-cli.exe grammar <chemin de la grammaire> --glb eglise.glb` avec `C:\home\dev\github\exopyl\cg\build\windows-perso\cgarchi-cli\Release\cgarchi-cli.exe`. Aucune compilation.
*Accepté si* : `ok`, 173 pièces, 59 868 faces, encombrement du § 2 à 1 mm près ; `abside=8` rendu en `contrainte (abside)`.

**L1. Embarquement et tests.** CMake, accesseurs, CLI, `tu_cgarchi_romanesque_vaulted.cpp`, script de commandes. Le worktree n'a pas de build : y copier `CMakeUserPresets.json` depuis l'arbre principal (ignoré par git), preset `windows-perso`. Dans la copie, corriger les chemins `EXTERN_*` (versions installées dans `C:\home\dev\extern`) et ajouter `ENABLE_CGARCHI_CLI=ON`, éteint par défaut.
*Accepté si* : GLB de `romanesque-vaulted/v2` identique à l'octet à celui du fichier ; contrôles 1 à 9 du § 7 verts, chacun vu rouge sur son cas négatif ; GLB des 8 autres grammaires embarquées de même sha256 avant et après (rose et colonne avec `sortie=maillage`).

**L2. `deroule` et textures.**
*Accepté si* : même maillage, au bit près, avec et sans la clé (positions, faces, matières) ; aucune rupture d'UV entre facettes voisines des quatre familles de voûtes et d'arcs, hors couture ; aucun miroir ; sha256 inchangés pour église, basilique et gothique, `materiaux=textures` compris pour les deux premières. *Exclus par construction* : les ruptures sur tuiles, chapiteaux et bases, qui existent déjà ailleurs.

**L3. Forme au catalogue.** Enveloppe, catalogue, cggraph, `shapeError`, impression 3D, comptes du § 5.
*Accepté si* : la suite complète est verte ; aux défauts, la forme rend le maillage de la grammaire au bit près ; un réglage refusé donne un maillage vide et un `LastError()` qui commence par `contrainte (…)` ; STL et 3MF s'exportent avec et sans reliefs.

**L4. Page `maker`.** Réalisé (§ 10). Page, carte, contrôles, puis `cgwasm\build.ps1` (emsdk 6.0.8 de `C:\home\dev\extern\emsdk` ; 9 min 43 s depuis zéro, 51 s après une correction de `src/cgarchi` [M]). Après toute correction de `src/`, reconstruire et recontrôler : `node cgwasm/tools/check_module.mjs cgwasm/dist 36 4`.
*Accepté si* : `check_module.mjs` passe avec 36 formes et 4 gothiques. Pièges :
- la boucle OBJ des formes romanes appelle `graphSetInt("Glazing")`, réglage absent ici : la boucle porte un drapeau `glazed`, et exige sans lui l'absence de verre ;
- `decorFailures` ne s'applique pas ;
- matières attendues : `romanMatters(nom, { framing: false })`, ordre vérifié [M] ;
- `printExportFailures` : abside de 5,5 ;
- `Rib projection` va à 0,5 mais V28 le refuse au-delà de 0,36 : dit dans l'aide de la page, et contrôlé des deux côtés de la limite.

**L5. Documents.** Réalisé (§ 10). Ce document mis à jour (mesuré et non prévu), README, journal du § 10. Livrer la liste des fichiers à stager et un message de commit ; ne pas commiter.

## 7. Contrôles et cas négatifs

Utilitaires : `test/romanesque_mesh_checks.h`, `test/romanesque_matter_checks.h`.

| N° | Contrôle | Doit échouer sur |
|---|---|---|
| 1 | Chaque pièce fermée (`Defect`) | une face retirée |
| 2 | `CoplanarOverlap` nul | `demiDosseret = 0,3` : 0,128 m² **visibles** [M] |
| 3 | Volumes du berceau et des demi-berceaux contre l'aire de section exacte, à 1 %, avec `segments = 256` (à 96, les facettes prennent déjà 1,04 % aux demi-berceaux ; à 32, 2,3 %) | `epVoute` changée |
| 4 | Contacts : pieds de voûte sur les murs, demi-berceau contre les deux, à 10 µm | voûte montée de 5 mm |
| 5 | Dos des voûtes sous le toit, mesuré sur le maillage, égal à V6 et V7 à la flèche des facettes près | `require` V6 retirée, `pente` = 0,6 |
| 6 | Rayons verticaux depuis z = 1 : première face en enduit ou pierre, jamais tuile ni ciel | un demi-berceau retiré |
| 7 | Rayons à travers chaque baie et le portail : passage libre | V26 retirée, `epaisseur` 0,6, `basCote` 1,6, `fenetre` 1,4, `ebrasement` 1 |
| 8 | Symétrie nord-sud des sommets et des matières ; limites enduit / moellon cachées | `sousToit` à `naissance − 0,3` |
| 9 | Un refus par contrainte (sujet et motif), limites exactes ; balayage des bornes + 1 000 tirages à graine fixe : maillage fermé ou refus de catégorie `contrainte` | une contrainte desserrée |
| 10 | Continuité des UV (L2) ; effet de chaque réglage ; `brisure` 0,5 et 1 | `deroule = 0` ; réglage non transmis |
| 11 | Pieds des doubleaux et des arceaux : tout le pied sur une pierre, 5 mm dessous | V28 retirée, `doubleau` 0,4 |
| 12 | Base de chaque colonne dans l'emprise de son socle | socle au demi-côté du chapiteau, `colonne` 0,6 |
| 13 | 12 000 tirages arrondis à 0,05 ou 0,1, à 32 et 96 segments : contrôles 1, 2, 11 et 12 | code d'avant la revue |

Une contrainte que rien ne peut violer seule (une autre la domine) est à signaler et à retirer, pas à contourner. Aucun nombre de faces figé dans les tests C++.

## 8. Registre, limites, réserves, questions

**Appuyé par R**
- RV-1 trois vaisseaux, nef aveugle, berceau brisé, bas-côtés en demi-berceaux [T] ; RV-2 toit unique à deux versants [T] ; RV-3 hauteurs 11,8 / 12,6 / 16 / 17,4 [F] ; RV-4 largeurs 6 et 4,6 m, **indicatives** [F] ; RV-5 arceaux au droit des contreforts et des piles [T] ; RV-6 contreforts à parement vertical [T] ; RV-7 colonnes engagées [T] ; RV-8 façade = coupe des nefs [T] ; RV-9 comble au-dessus de voûtes légères [T].

**Conventions sans source pour cet édifice**
- RV-10 travée de 4,6 m, prise à Saint-Savin [F] ; 5 travées.
- RV-11 murs et piles de 1,0 m, pile de 1,1 m ; partage 5,0 / 3,1 m dans œuvre.
- RV-12 voûtes de 0,30 m ; rein de 0,50 m ; demi-berceau en quart de cercle exact.
- RV-13 naissance des arcades à 9,6 m (rapport 0,6 de Saint-Savin [F]) ; tailloir 0,25 × 0,08 m.
- RV-14 doubleaux et arceaux de 0,60 × 0,25 m ; prise 0,05 m.
- RV-15 colonne de 0,40 m (0,33 à 0,40 m [T], donné comme général) ; mesures données pour 0,50 : socle 0,25, base `0,45 d + 0,1`, chapiteau épannelé `1,1 d` + dé de 0,14, tailloir de 0,72 m ; socle de 0,72 m, ou `colonne + 0,22` au-delà de 0,50 m ; dosseret 0,50 × 0,32 m. V2 et V11 gardent le demi-côté du chapiteau (0,36) : le socle, large de 0,82 m au plus, reste sur la pile et sous les fenêtres.
- RV-16 contreforts larges de 0,9 m, saillants de 0,6, glacis à 45° ; les 4 de façade.
- RV-17 fenêtres de 0,8 × 2,4 m, un seul modèle, une par travée ; appuis 5,6 et 8,4 m.
- RV-18 abside de 4,6 m, naissance à 8,4 m, même pente que le toit.
- RV-19 portail, couverture, débords, faîtières, dalle, tolérances, images : règles RM et RB existantes.
- RV-20 plans décalés pour éviter les faces confondues (§ 3).
- RV-21 image des voûtes et des arcs développée le long du contour (`deroule`) : les assises y suivent la courbe, à partir de l'arête cachée ; aucun appareil de voûte n'est sourcé.

**Limites du lot** : ni voûte d'arêtes (venue ensuite, en option, aux bas-côtés), ni transept, ni coupole de croisée, ni déambulatoire, ni absidioles, ni sculpture de façade ; ni charpente visible ni bandeaux ; corniche, encadrements, vantaux et vitrages sont venus avec les finitions, le clocher ensuite ; pas de colonnes aux demi-piles des bouts ; une seule épaisseur et une seule pente.

**Réserves**

| Réserve | Sens du biais | Levée |
|---|---|---|
| 59 868 faces, 3,5 fois la basilique, surtout les colonnes | reconstruction et préparation à l'affichage : 70 à 110 ms texturé, contre 31 à 45 pour la basilique ; 0,7 à 2,5 s du clic à l'affichage [M]. Fluidité sur une carte graphique non mesurée | au besoin, moins de segments aux fûts |
| Modèle imprimé avec tous les reliefs : 1 025 652 triangles | depuis la page, au 1/100 : STL de 51 Mo en 1,6 s, GLB de 63 Mo en 2,1 s, 3MF de 8,4 Mo en 3,4 s [M] | — |
| Largeurs R[F] peut-être raccourcies par l'axonométrie | nef trop étroite | relevé de Vieux-Parthenay |
| GCC (FMA) | inconnu ; WebAssembly contrôlé en L4 | CI |
| `roman.couronnement`, commun aux trois édifices : rares triangles de 5 à 8 µm de haut (`epaisseur` = 0,84 à 256 segments ; 1 cas sur 2 646 tirages ronds) | maillage fermé, triangles très fins | au besoin, reprendre la coupe par le plan du mur |
| `roman.chapiteau` : corbeille plissée de 38 à 41° | rayures aux angles des 16 chapiteaux | **levée** au lot F : corbeille développable, pli de 12,1°, 4,4° et 1,7° à 32, 96 et 256 segments, aucune arête rentrante [M] |
| Naissance du cul-de-four, entre `roman.abside` et `roman.couronnement` | pointillé sombre d'un pixel le long du joint, dans la basilique aussi | au besoin, mêmes sommets des deux côtés du joint |

**À reporter plus tard dans `debt_cgarchi.md`**
- conventions RV-10 à RV-21, sans source pour cet édifice ;
- quatrième copie des `let` et `require` communs aux grammaires romanes ;
- enveloppe `Parameterized…` écrite une troisième fois ;
- script `check_romanesque_vaulted_commands.py` hors CI ;
- `roman.couronnement` : rares triangles de 5 à 8 µm de haut, dans les trois édifices ;
- pointillé à la naissance du cul-de-four ;
- domaine de `Rib projection` (0,5) plus large que ce que V28 admet (0,36).

**Questions à l'utilisateur** : aucune n'est bloquante. À confirmer à la vue de la page : pente de 36°.

**Suite** : `romanesque_vaulted_extensions.md`, dont les voûtes d'arêtes des bas-côtés (Saint-Savin), lot D.

## 9. Résultat de l'essai

Dossier : `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\poitou`
- `eglise.glb` (1,8 Mo), `tex.glb`, `rond.glb` ; vues `facade.png`, `chevet.png`, `coupe.png`, `nef.png`, `bascote.png` (le rouge de la coupe est l'intérieur des pièces tranchées ; `chevet.png` et `bascote.png` datent d'un état antérieur, aux couleurs fausses)
- outils : `check.py`, `sweep.py`, `uv.py`, `rays.py`, `effect.py`, `render.py`

| Mesure [M] | Résultat |
|---|---|
| Défauts | 173 pièces, toutes fermées, volumes > 0 ; coplanaire superposé 0 m² |
| Premier jet | 2,5 m² superposés, tous cachés : socles contre pieds de murs, arceaux contre demi-berceaux. Corrigé (RV-20) |
| Cas négatif | 0,128 m² visibles détectés |
| Balayage, version finale | 552 cas : 150 maillages sans défaut, 402 refus, tous des contraintes |
| Rayons verticaux | 14 400 : 11 226 sur enduit, 3 174 sur pierre taillée, aucun sur tuile ou ciel |
| Reliefs d'impression au 1/100 | acceptés ensemble : 50 pans de tuiles, 40 pans de pierres |

**Contrôle visuel de la page (L4)**, modèle texturé, fond magenta, caméra posée à l'intérieur ; captures dans `l4\vues` du même dossier :
- voûtes, arcs, dosserets, socles (`Column diameter` 0,5 et 0,6) : aucun trou, aucune pièce flottante ; le fond n'apparaît que dans les baies ;
- images continues sur le berceau, les demi-berceaux et le dessous des arcs ; sur leurs faces latérales, les joints restent droits au lieu de rayonner (abouts non déroulés, § 3) ;
- le dosseret de 0,32 m se lit comme un pilastre plat, du sol à l'arceau, sans base ni chapiteau ; l'arceau y pose sur toute la saillie et le déborde de 0,05 m de chaque côté ;
- entre la pile et la colonne ou le dosseret, le mur reste enduit jusqu'au sol, comme aux piles de la basilique ;
- deux défauts, dus à des terminaux communs : chapiteaux rayés, corrigés depuis au lot F, et pointillé de l'abside (§ 8).

**Non vérifié**
- Aucun GLB ouvert dans une visionneuse tierce ; les vues de l'essai viennent de `render.py`, celles de L4 de la page.
- Reliefs d'impression non regardés, aucun trancheur essayé.
- Page `maker` (L4) : vue dans Edge sans interface seulement ; ni la fluidité sur une vraie carte graphique, ni un autre navigateur, ni le scintillement en mouvement (images fixes, œil déplacé de 2 mm : aucune plage ne change).

## 10. Journal de prédictions

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| Essai | Le raccord demande peut-être du C++ (analyse, § 6) | `check.py` | aucun terminal nécessaire | favorable | 6. excès de pessimisme |
| L0, réalisé | 173 pièces, 59 868 faces | CLI ; vérifié par la session principale | 173 pièces, 59 868 faces, 30 224 sommets, 0 arête ouverte sur le GLB ; `abside=8` refusé en `contrainte (abside)` [M] | aucun | — |
| L1 | 8 grammaires inchangées à l'octet | sha256 de 10 GLB (8 grammaires, plus `textures` pour l'église et la basilique) | 10 identiques ; GLB de l'identifiant = GLB du fichier [M] | trois `require` retirées ; volumes contrôlés à 256 segments et non 96 | contraintes jamais violables seules ; la flèche des facettes consomme déjà la tolérance de 1 % |
| L2 | 0 rupture d'UV sur voûtes et arcs | `the_image_runs_unbroken_along_every_vault_and_arch` | une couture par pièce, toujours cachée ; aucun miroir ; même maillage sans la clé ; 10 GLB identiques [M] | aucun | — |
| L3 | 5 fichiers de tests aux comptes changés | suite complète | 5 fichiers, 9 tests ; suite de 5032 tests : 0 échec au premier passage ; au second, sur les sources finales, 1 échec d'un test de durée sans rapport (`duplicate_key_rejection_cost_grows_linearly_with_the_text`), vert rejoué seul [M] | un compte non prévu dans ces fichiers (`tu_cggraph_shape_catalog_id.cpp:167`) ; `tu_print.3mf` partagé par des tests que `ctest` lance ensemble | compte par catégorie omis à la lecture ; un fichier par test désormais |
| Revue L1-L3 | Aucune autre grammaire ne change | sha256 de 10 GLB ; empreinte de 3 156 maillages tirés de six grammaires (église, basilique, gothique, tholos, colonne, temple), avant et après | tous identiques ; 0 prisme dégénéré sur les tirages ronds, contre 57 édifices sur 5 573 ; 0 face confondue sur 6 143 réglages au pas de 0,01 [M] | le balayage de L1 n'avait vu ni les triangles dégénérés, ni `imposte` = 0,15, ni les pieds en l'air, ni les bases débordantes | tirages à quatre décimales, où rien ne s'aligne ; aucun contrôle d'appui des arcs ni des colonnes |
| L4 | 36 formes | `check_module.mjs`, page ouverte dans Edge sans interface | 36 formes, 4 gothiques, 0 échec ; copie mutée des contrôles : rouge sur chaque point nouveau ; durées au § 8 ; refus affichés, GLB, STL et 3MF téléchargés, STL fermés ; repris après la revue : `Rib projection` 0,36 admis, 0,4 refusé en `contrainte (doubleau)` ; module compressé : +8 715 octets [M] | une valeur d'essai du contrôle refusée au premier passage (abside de 4 m) ; deux défauts visuels de terminaux communs (§ 9) | V18 oubliée en choisissant la valeur ; aucun contrôle ne mesurait les plis de la corbeille |
| L5 | Conflits de fusion probables dans trois README | `git merge-file` sur des copies | aucun conflit [M] | favorable | ajouts placés hors des lignes modifiées ; README racine inchangé |
