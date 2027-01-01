# Relief des tuiles et des pierres romanes pour l'impression 3D

L'église, la basilique et l'église voûtée romanes portent leurs tuiles et leurs pierres en image, sur des toits et des murs lisses : c'est ce
qu'il faut à l'affichage, et rien ne s'en imprime. À l'export, et sur demande seulement, `AddTileRelief`
(`src/cgarchi/romanesque_tile_relief.h`) donne à chaque pan la géométrie de ses tuiles canal, et `AddStoneRelief`
(`src/cgarchi/romanesque_stone_relief.h`) à chaque mur celle de ses moellons. Ni les grammaires, ni
l'affichage ne les connaissent ; sans l'option, les fichiers sont les mêmes à l'octet.

Tuiles et pierres sont offertes par la CLI, par `BuildPrintFile` et par les pages de `maker`.

## 1. Usage

    cgarchi-cli grammar romanesque-church/v2 --glb eglise.glb --stl eglise.stl \
        --3mf eglise.3mf --print-relief tout --print-scale 100 --min-detail 0.2

| Option | Sens | Défaut |
|---|---|---|
| `--stl <chemin.stl>` | STL binaire de la pièce imprimée, en millimètres, à l'échelle `--print-scale` ; avec ou sans `--glb` | aucun |
| `--3mf <chemin.3mf>` | la même pièce que le STL, avec une couleur unie par matière et un objet par matière principale (§ 4) ; avec ou sans les deux autres | aucun |
| `--print-scale N` | échelle 1/N, de 1 à 1000 ; demande `--stl`, `--3mf` ou `--print-relief` | 100 |
| `--print-relief tuiles\|pierres\|tout` | relief des tuiles, des pierres ou des deux, dans tous les fichiers écrits | aucun |
| `--min-detail d` | plus petit détail imprimé, en mm, de 0,01 à 2 ; demande `--print-relief` | 0,2 |

Le GLB reste à la taille de l'édifice, en mètres. La réponse JSON donne sous `print_relief` les pans couverts, les coques,
les triangles et le ressaut imprimé (`lap_mm`), avec `lap_bounded` si celui-ci est plus petit que le détail demandé. Avec des pierres,
`print_relief.stones` donne les parements, les pierres posées, cachées (`hidden`) et les fragments omis (`dropped`), les triangles, la saillie et le
joint imprimés (`relief_mm`, `joint_mm`), avec `relief_bounded` si la saillie est plus petite que le détail et `joint_widened` si les
joints sont plus larges que ceux de l'image ; ces joints sont ceux du moellon, ou de la pierre taillée si aucun mur n'est de moellon. `3mf.matters` donne les matières du 3MF : clé, nom, triangles de cette couleur,
pièces de l'objet et leurs triangles.

Une option hors de ses bornes, non finie, donnée deux fois ou sans effet est refusée (code 2), sans fichier ; une grammaire sans
toit de tuiles, ou sans mur de pierre, aussi (code 1), comme le relief des pierres sur l'église gothique (« non posé sur les murs gothiques »).

Dans `maker`, les pages `church.html`, `basilica.html` et `vaulted.html` ont un groupe « Export pour impression 3D »
(`maker/web/js/print_export.js`) : relief des tuiles, relief des pierres, tous deux cochés au départ, échelle, détail minimal, STL, GLB ou 3MF. Avec des pierres, le
nom du fichier finit par `-pierres` ou `-tout`, et le compte rendu en donne le nombre, la saillie et les joints des murs imprimés, de moellon ou, sans aucun moellon, de pierre taillée, avec un avertissement si la
saillie est plus fine que le détail. Au-delà de D = 40 mm (PR-27), l'export est refusé tant que les pierres sont cochées. Le binding `exportPrint` de `cgwasm/wasm_api.cpp`
passe par `BuildPrintFile` (`src/cgarchi/romanesque_print.h`), qui dérive la forme une seconde fois par `RomanesquePrintable::DeriveForPrint`, sans
toucher au maillage affiché. Son argument `relief` vaut `aucun`, `tuiles`, `pierres` ou `tout`. Un refus revient avec son motif, sans fichier.
La réponse rend le relief appliqué : une page qui ne l'y retrouve pas refuse le fichier, venu d'un module d'une autre version ; de même si le module ne connaît pas un format
qu'elle offre ; le module refuse un
relief qui n'est pas un texte, venu d'une page d'une autre version. La dérivation et les mises à l'échelle sont celles de la
CLI, hors matières : elle garde sa propre pose.

Le GLB d'impression est en mètres une fois lu. Le GLB ordinaire de ces pages porte des sommets en mètres sous un nœud à l'échelle 0,001 : il se lit
mille fois trop petit. Celui de la tholos a le même défaut ; le GLB du temple grec, dont le maillage est en millimètres, est juste.

Un modèle qui ne tient pas en mémoire est refusé avec le moyen de l'alléger (`PrintTooLarge`) : basilique de 12 travées de 8 m, 512 segments,
détail de 0,05 mm au 1/100, le STL et le 3MF passent, le GLB est refusé. Avec `tuiles`, 5,0 millions de triangles et 249 Mo ; avec `tout`, 6 529 508 triangles et
326,5 Mo (55,3 Mo en 3MF, 26 s sous Node au lieu de 14), un tas de 1,8 Go sous Node et de 2,1 Go sous Chrome, où la page est figée 17 s. Avec des pierres, le motif propose aussi de les retirer.

## 2. Construction des tuiles

1. **Pans.** Faces de matière `tuile`, voisines, d'un même plan, tournées vers le haut, d'une pièce dont aucune face de tuile
   n'est courbée (`RidgeUv`, `CylinderUv` : faîtières, arêtiers, chapeau). Rien n'est propre à l'église : nef, clocher-mur,
   pyramide de la tour, facettes du demi-cône et appentis de la basilique passent par le même code.
2. **Repère.** Celui de l'image du pan : U, V de `DevelopUv`, et la normale. Canaux, rangs et texture coïncident
   par construction.
3. **Files.** Une coque par file de tuiles, de l'égout au faîte : deux coupes par rang, la tête et le bout bas ; le bout bas
   d'un rang et la tête du suivant sont au même V, et la bande qui les joint est le ressaut. Aucune face n'est cachée
   entre deux rangs.
4. **Coupe.** Chaque file, plus longue que le pan, est coupée par un plan par bord, refermée, puis débarrassée des arêtes et des
   triangles minuscules que la coupe laisse. Un morceau que la coupe détache sans prise dans le corps, comme le bout d'un rang au-dessus
   du ressaut, est retiré.
5. **Corps.** Le dessus du toit descend sous les courants. Les coques y entrent ; elles ne lui sont pas unies.
6. **Arêtes.** Les coques s'arrêtent sous les faîtières et les arêtiers, plus haut que le corps abaissé : une pièce pleine, `relief.arete`,
   comble l'intervalle le long de chaque arête couverte. Sans elle, il resterait des poches fermées, où la résine d'impression serait prise.

## 3. Construction des pierres

1. **Appareil.** `src/cgarchi/data/romanesque_stones.json` donne la case de chaque pierre que dessinent les images `moellon` et
   `pierre_taillee`. Le script des images l'écrit et contrôle son calage sur elles.
2. **Parements.** Faces verticales de même matière et de même plan, toutes pièces réunies, ou d'un même cylindre pour l'abside
   et son couronnement. Le rôle de chaque face d'un mur (`RomanPiece::roles`) écarte l'intérieur et les tableaux des baies.
3. **Contour.** Rentré à un bord libre, prolongé à un angle saillant : les pierres des deux faces s'y croisent, et leurs assises, qui sont
   à la même hauteur, se suivent.
4. **Faces cachées.** Les autres pièces sont coupées par deux plans parallèles au parement, l'un au ras du mur, l'autre au-delà des
   pierres. Ce qui est plein dans les deux cache. Une pierre est posée entière, ou omise.
5. **Pierre.** Tronc de pyramide de 12 triangles, du mur, où elle entre, à sa face. Coupée par un bord, elle en suit le contour. Le mur ne
   change pas.
6. **Abside.** La pierre est construite dans l'image déroulée, puis coupée et pliée aux arêtes des facettes : une seule coque.
7. **Décor.** La face des claveaux, des piédroits et des harpes avance (`RomanPiece::lift`) ; leur dos ne bouge pas.

Les tuiles sont posées d'abord. Une pièce `relief.pierres` par parement.

## 4. Fichier 3MF

`cg3mf::export_bytes` (`src/cgmesh/mesh_io_3mf.h`) écrit le 3MF, sans rien savoir de l'architecture ; `BuildThreeMf`
(`src/cgarchi/romanesque_print.h`) lui donne les matières et les pièces.

- 3MF Core seul, sans extension ni texture, en millimètres. Une liste `basematerials` : une entrée par matière présente, avec son nom et sa
  couleur unie, celle de `materiaux=oui`, y compris avec `textures`.
- Un objet par matière principale. Un objet parent, sans propriété comme la norme l'exige, les réunit ; il est seul sur le plateau, posé par la
  transformation de son `item` : z minimal nul, coordonnées positives. Les sommets sont ceux du STL.
- **Une pièce close n'est jamais coupée.** Un mur porte le moellon dehors, l'enduit dedans et la pierre à ses baies : le découper par faces donnerait des
  surfaces ouvertes. Il va entier dans l'objet de sa matière principale (PR-28) ; ses triangles d'une autre matière portent leur couleur.
  Un trancheur qui ignore les couleurs au triangle montre donc le mur entier en moellon.
- L'enduit n'a jamais d'objet : il n'est que peint, sur l'intérieur des murs et la voûte de l'abside. Aucun filament ne peut lui être donné par objet.
- L'écrivain refuse une pièce ouverte ou mal orientée. `--3mf` est offert à toute grammaire, mais celle du temple dorique, faite de surfaces
  ouvertes, est refusée ; celle de la tholos passe.
- Avec `materiaux=non`, un seul objet, « Sans matière », gris.
- XML comprimé au fil de l'écriture (`src/cgmesh/deflate.h`) : jamais entier en mémoire. Pas de Zip64 : au-delà de 4 Go, XML non comprimé compris, le
  fichier est refusé, avec un motif qui nomme cette limite et non la mémoire.

| 1/100, détail de 0,2 mm | Triangles | dont peints | XML | 3MF | STL | Durée, CLI, 3MF seul |
|---|---|---|---|---|---|---|
| Église, sans relief | 26 030 | 5 257 | 1,8 Mo | 0,22 Mo | 1,3 Mo | 0,09 s |
| Église, `tout` | 361 568 | 5 257 | 25,9 Mo | 2,99 Mo | 18,1 Mo | 1,2 s |
| Basilique, sans relief | 17 096 | 8 477 | 1,2 Mo | 0,15 Mo | 0,9 Mo | 0,06 s |
| Basilique, `tout` | 1 257 160 | 8 477 | 92,8 Mo | 9,37 Mo | 62,9 Mo | 2,7 s |

Dans `maker`, du clic au résultat affiché, Chrome sans fenêtre : église `tout` en 2,0 s, basilique `tout` en 4,0 s. Quatorze 3MF de la basilique `tout` à la suite, sous
Node, laissent le tas à 349 Mo, comme autant de STL (718 Mo pour le GLB).

## 5. Registre des conventions

Aucune n'a de source. Hauteurs perpendiculaires au pan ou au mur, comptées du toit ou du mur lisse. D : détail minimal à l'échelle de l'édifice.

| N° | Convention |
|---|---|
| PR-1 | Pas des canaux de 0,20 m, rangs de 1/3 m, axes, décalage d'un demi-rang des courants et flèche de 0,1 rang du bord bas : ceux de l'image `tuile` (RM-23, RM-24, `tools/make_romanesque_textures.py`) |
| PR-2 | Demi-cône : les canaux de son image (`ConeUv`), de largeur constante et coupés aux arêtes de leur groupe, qui se resserrent en se recouvrant vers le sommet. Des canaux de largeur variable, en nombre réduit vers le haut, ne coïncideraient plus avec la texture |
| PR-3 | Ressaut au bord bas d'un rang : 17,5 mm, milieu de 15 à 20 mm ; élargi au détail minimal à l'échelle, jusqu'à 30 mm. Au-delà de 20 mm, la moitié de l'élargissement est prise en tête du rang |
| PR-4 | Couvrant : demi-ellipse de 0,108 m de large en tête et 0,12 m au bout bas, sommet de +27 à +47 mm au ressaut de 20 mm. L'image les dessine de largeur constante |
| PR-5 | Courant : parabole, fond de −10 à +10 mm au même ressaut, bords 12 mm plus haut, cachés sous les couvrants |
| PR-6 | Creux d'environ 37 mm entre couvrant et courant, moins qu'une tuile réelle : au-delà, les couvrants dépasseraient les arêtiers de RM-66 |
| PR-7 | Corps du toit abaissé de 15 mm ; coques pleines, dessous de −40 à −50 mm |
| PR-8 | Facettes : flèche d'un dixième du détail minimal à l'échelle, de 6 à 24 par couvrant, de 4 à 12 par courant |
| PR-9 | Débords : 40 mm à l'égout, 15 à une rive ; 2 mm de plus pour un pan sur deux et 4 mm de plus pour les couvrants, pour qu'aucun about ne soit dans le plan d'un autre. La coupe d'égout est perpendiculaire à la pente : au coin de deux égouts, une tuile avance d'au plus 93 mm en plan |
| PR-10 | Contre un mur, les tuiles y entrent de 20 mm ; de même dans les contreforts d'angle, qui l'affleurent, quand le toit de l'abside est aussi large que la nef |
| PR-11 | Sous des faîtières ou des arêtiers, elles s'arrêtent à 50 mm de l'arête, dans la tuile qui la couvre ; sans eux, les deux pans se croisent de 3 mm, 2 mm de plus pour un pan sur deux |
| PR-12 | Une file de moins de 10 mm de large ou de long sur le pan n'est pas posée ; un morceau coupé est gardé s'il a un point sous 10 mm de corps |
| PR-13 | Refus si le détail minimal, à l'échelle, dépasse la demi-largeur d'un couvrant, 60 mm : au 1/100, 0,6 mm |
| PR-14 | Remplissage d'une arête couverte : 70 mm de part et d'autre, de −5,5 à −30 mm, 1,5 mm plus bas pour un voisin du même pan ; 10 mm au-delà du sommet où des arêtes se croisent, 10 mm en deçà du coin de deux égouts, 3 mm en deçà d'une rive et 3 mm dans un mur. Visible au joint de deux faîtières, sous le niveau du pan |
| PR-15 | Pointe d'un pan de moins de 30° : tuiles coupées d'aplomb à 10 mm au-delà. Les deux bords prolongés ne se rejoindraient que bien plus loin |
| PR-16 | Courant large de 0,166 m en tête et 0,17 m au bout bas ; dessous des coques 2 mm plus bas au bout bas |
| PR-17 | Appareil : cases des images `moellon` et `pierre_taillee`, arrondies à 0,1 mm. Le tremblé des bords de l'image, 3,5 mm d'écart-type environ, n'est pas rendu |
| PR-18 | Saillie d'une pierre : D borné de 15 à 30 mm, plus 1 mm, plus 0 à 4 mm selon le tirage qui fait sa teinte ; prise de 30 mm dans le mur |
| PR-19 | Joints : ceux de l'image (moellon 18 mm, pierre taillée 5 mm), élargis à D ; 1 mm de plus aux faces est et ouest, dont les lits ne sont pas dans le plan des autres |
| PR-20 | Fruit : dessus rentré de la moitié de la saillie ou du quart du joint, le plus petit des deux ; aucun si une arête s'y retournerait. Angles à pan coupé si 0,41 fois leur rayon atteint D |
| PR-21 | Claveaux, piédroits et harpes : face avancée de la saillie plus 2 mm. Ils restent devant les pierres, de 18 à 22 mm |
| PR-22 | Contour rentré de 2 mm à un bord libre. À l'abside, 2 mm aussi du mur coupé à la profondeur du dos des pierres : leur flanc suit le rayon, le jambage d'une baie son axe. Au bord d'une baie, la pierre recule alors de 30 mm fois la tangente de l'angle de ce bord, 13 mm pour une baie de 1,2 m dans une abside de 1,5 m de rayon. Contour prolongé de la saillie moins 2 mm à un angle saillant, sauf où une autre matière affleure |
| PR-23 | Reçoivent des pierres : les faces verticales des murs, de moellon ou de pierre taillée (`exterieur = 1`, en Provence), hors intérieur et tableaux (sauf avec `materiaux=non`, § 8) ; le mur et le couronnement de l'abside ; les boîtes de pierre taillée d'au moins 1 m de haut (contreforts, dosserets). Le reste, claveaux, corniches, bandeaux, linteau, portail, est lisse : chaque pièce est une pierre |
| PR-24 | Pierre omise si sa part visible, hors des bandes d'angle, disparaît à une érosion de 10 mm. Cache une pièce pleine à 5 mm du mur et à 4,5 mm au-delà de la saillie |
| PR-25 | Fragment omis s'il ne contient pas un disque de diamètre D, 1 mm au moins ; pierre percée coupée d'aplomb, d'un joint, au milieu de son premier trou ; moellon refendu réuni si le dessus d'une moitié a moins de D de haut. Contour d'un fragment simplifié à 0,4 mm, et privé de ses languettes de moins de 2 mm de large s'il ne peut être construit avec elles |
| PR-26 | Abside : arêtes prises parmi celles du mur, aussi espacées que possible sans que la flèche d'une facette passe 2 mm ; une facette du mur plus large est gardée, et sa flèche avec elle. Dernière facette de moins de 40 mm réunie à la précédente. Un sommet proche d'une arête y est ramené : à moins de 1 mm, ou du quart de D sous 4 mm, 0,25 mm au moins |
| PR-27 | Refus au-delà de D = 40 mm : les joints y prennent le tiers du mur |
| PR-28 | 3MF, matière principale d'une pièce : la tuile si elle en porte ; sinon celle de la plus grande aire, faces cachées comprises, l'enduit ne comptant que s'il est seul. Sans la première règle, le toit de l'abside irait à la tuile dans l'église (25,6 m² contre 25,5) et au moellon dans la basilique (44,9 contre 49,3), à cause de son lit et de ses bouts cachés. Sans la seconde, les murs de la nef de la basilique iraient à l'enduit (328,8 m² contre 179,2) |
| PR-29 | 3MF, noms des matières : « Pierre taillée », « Moellon », « Enduit », « Tuile », « Dallage », « Bois », « Verre », « Fer », « Bronze », « Ardoise » ; sans matériau, « Sans matière », gris 128 |
| PR-30 | 3MF, ordre des objets : dallage, moellon, enduit, bois, tuile, pierre taillée, verre, fer, bronze, ardoise, du corps aux détails. Hypothèse non vérifiée : là où des pièces se recouvrent, le trancheur garde la dernière |
| PR-31 | 3MF, verre : opacité de sa couleur unie écrite dans `displaycolor` (`#BACDC466`) |

## 6. Mesures

Réglages par défaut, 1/100, détail de 0,2 mm, réponse et fichiers de `cgarchi-cli` (Release, MSVC), le 2026-12-30.

| Variante | Triangles, sans puis avec | dont relief | GLB, sans puis avec | STL | Durée de la commande, sans puis avec |
|---|---|---|---|---|---|
| Église, `clocher=mur` (défaut) | 26 030 → 269 094 | 243 064 | 0,96 → 11,7 Mo | 13,5 Mo | 0,08 → 0,39 s |
| Église, `clocher=tour` | 30 262 → 318 916 | 288 654 | 1,15 → 13,9 Mo | 15,9 Mo | 0,09 → 0,45 s |
| Basilique | 17 096 → 939 980 | 922 884 | 0,61 → 41,4 Mo | 47,0 Mo | 0,06 → 0,95 s |

Avec `pierres`, puis `tout`, mêmes réglages :

| Variante | Pierres | Triangles des pierres | Total `pierres`, `tout` | GLB | STL | Durée |
|---|---|---|---|---|---|---|
| Église, `clocher=mur` (défaut) | 6 819 | 92 414 | 118 444, 361 568 | 6,4, 17,0 Mo | 5,9, 18,1 Mo | 0,54, 0,86 s |
| Église, `clocher=tour` | 8 233 | 109 278 | 139 540, 428 278 | 7,6, 20,3 Mo | 7,0, 21,4 Mo | non relevée, 0,95 s |
| Basilique | 24 710 | 317 136 | 334 232, 1 257 160 | 19,2, 60,0 Mo | 16,7, 62,9 Mo | non relevée, 1,6 s |

La durée avec relief comprend l'écriture du STL. Église par défaut, triangles de tuiles selon le détail au 1/100 : 356 962 à 0,05 mm, 287 266 à
0,1 mm, 217 700 à 0,4 mm.

Aux défauts régionaux du 2027-01-01 (`regional_churches_plan.md`), mêmes échelle et détail, GLB et STL écrits ensemble :

| Variante | Triangles, sans, `tuiles`, `pierres`, `tout` | Pierres avec `tout` | GLB, STL avec `tout` | Durée, sans puis `tout` |
|---|---|---|---|---|
| Église, `clocher=mur` | 26 168, 259 608, 116 120, 349 608 | 7 406 | 16,9, 17,5 Mo | 0,14, 1,1 s |
| Église, `clocher=tour` | 29 374, 268 600, 136 190, 375 488 | 8 822 | 18,3, 18,8 Mo | 0,15, 1,2 s |
| Basilique | 17 260, 930 488, 407 548, 1 320 820 | 30 799 | 64,0, 66,0 Mo | 0,14, 2,4 s |
| Église voûtée | 86 122, 741 316, 380 710, 1 035 976 | 23 132 | 49,5, 51,8 Mo | 0,18, 3,8 s |

Les deux tableaux qui précèdent et ceux du § 4 sont ceux des défauts du 2026-12-30.

Dans `maker`, matières texturées, réglages du 2026-12-30 : du clic au résultat affiché, Chrome sans fenêtre, le même jour.

| Page, relief | STL | GLB | Durée, STL puis GLB | Tas WebAssembly, avant puis après les deux |
|---|---|---|---|---|
| Église, `tuiles` | 13,5 Mo | 16,2 Mo | 0,7 puis 0,8 s | 21 → 142 Mo |
| Église, `tout` | 18,1 Mo | 22,9 Mo | 1,2 puis 1,3 s | 21 → 189 Mo (Node) |
| Basilique, `tuiles` | 47,0 Mo | 53,1 Mo | 1,1 puis 1,7 s | 21 → 487 Mo |
| Basilique, `tout` | 62,9 Mo | 76,5 Mo | 1,6 puis 2,4 s | 21 → 733 Mo (Node) |

Le tas ne se réduit pas : la page garde cette taille jusqu'à sa fermeture. Quatorze exports `tuiles` de la basilique à la suite, nombre de travées et détail
variés, l'ont porté à 692 Mo. Avec `tout`, quatorze exports aux mêmes réglages le laissent à 743 Mo, sans mémoire allouée en reste ; de 4 à 8 travées,
de 0,1 à 0,3 mm, il atteint 1,28 Go. Les STL sont ceux de la CLI (MSVC) à l'octet, sauf avec les pierres de la basilique : 24 faces de
pierre y sont coupées par l'autre diagonale, sur les mêmes sommets. Les GLB `tuiles` aussi, à une douzaine de coordonnées de texture près, de
1,5·10⁻¹⁴ au plus.

## 7. Contrôles

`test/tu_cgarchi_romanesque_tile_relief.cpp` : coques fermées, orientées, sans triangle de moins de 10 µm de haut ; chaque morceau
connexe pris d'un centimètre au moins dans le corps ; relief de −52 à +55 mm du pan de la coque, à 95 mm au plus de ses bords en plan ; pas à
plus de 27 mm dans un mur ; sous la crête des faîtières et des arêtiers ; corps couvert à 99,5 % ; aucun vide fermé sous les faîtières et les
arêtiers, sur des verticales au pas de 5 mm ; aucune face coplanaire, de même sens ou opposée ; axes, rangs et UV de l'image ; ressaut
mesuré ; refus ; autres pièces inchangées. Clocher × faîtières × pentes 0,2, 0,4 et 1,2 ; arêtes nues de 0,4 à 1,148 ;
32, 200 et 512 segments ; basilique. Commandes : `cgarchi-cli/tests/check_romanesque_church_commands.py`.

`test/tu_cgarchi_romanesque_stone_relief.cpp` : pierres fermées, sans triangle de moins de 10 µm de haut, chacune prise d'un centimètre dans un
mur, de −30 à +4 mm de la saillie, hors des baies, à la place que leur donne la table ; aucune ne manque où le mur se voit ; vantaux, vitrages et
cloches à l'écart ; intérieur de la tour lisse ; décor avancé de la cote voulue, autres pièces inchangées ; aucune face coplanaire de même sens ; aucun
vide fermé de plus, sur quatre fenêtres au pas de 5 mm ; abside avec et sans fenêtres, dos des pierres hors de leur jour et aucune manquante, à 32, 96 et 512 segments ; échelles du 1/25 au 1/200 ; réglages extrêmes ; basilique.
Table et images : `tools/make_romanesque_textures.py --check`, hors CI.

`test/tu_cgarchi_romanesque_print.cpp` : export des trois formes avec et sans relief, STL fermé, dimensions, refus, forme inchangée.
`cgwasm/tools/print_export.mjs`, appelé par `check_module.mjs` : les mêmes par le binding, volume et normales du STL, matières et images du GLB, et les exports ordinaires inchangés ; les quatre reliefs, les cotes des pierres, le refus d'un relief inconnu ou booléen.
`cgwasm/tools/check_print_page.mjs` : fonctions pures de la page, dont le rejet de la réponse d'un module d'une autre version.
`test/faults/tu_cgarchi_romanesque_print_faults.cpp` : manque de mémoire à chaque grande allocation, avec les pierres aussi.

3MF : `test/tu_cgmesh_deflate.cpp` (relecture par zlib, découpage indifférent, empreintes figées, limites de l'archive),
`test/tu_cgmesh_io_3mf_export.cpp` (document, refus, relecture par lib3mf), `the_*_3mf_*` de `tu_cgarchi_romanesque_print.cpp` (matières, triangles et
dimensions du STL), `cgwasm/tools/three_mf.mjs` par le binding (clôture, orientation, couleurs, triangles du STL). Hors de la suite, lib3mf en mode strict :
aucun avertissement, chaque objet clos et orienté.

Deux exécutions donnent le même résultat sur une même plateforme. D'un compilateur à l'autre, pas toujours : avec les multiplications-additions fusionnées
(GCC), environ 0,5 % des triangles changent.

Hors de la suite, 270 églises tirées au hasard, de une à trois fenêtres à l'abside, larges de 0,15 à 2 m, détail de 0,05 à 0,4 mm au 1/100,
4,10 millions de pierres : aucune ouverte, flottante ou dans une baie, à l'abside non plus, où tout le dos des pierres est dans le mur ; aucune ne
manque hors de PR-24 et PR-25. Union par voxels de 0,25 mm du STL au 1/100, avec et sans décor, avec la tour, et de la basilique : un seul solide, et pas plus de vides
de 0,1 mm³ que sans relief.

Pour les tuiles, 180 églises tirées au hasard : aucune coque ouverte ni morceau flottant. Dans l'une, huit coques ont un triangle de moins de
10 µm de haut (6 µm au plus mince) : rien ne borne cette hauteur en général.

## 8. Limites

- 3MF : ouvert dans aucun trancheur. Restent à vérifier la prise en compte des couleurs au triangle, l'ordre des objets (PR-30) et la
  proposition d'un filament par objet.
- Coques et pièces se traversent sans être unies : le trancheur doit faire l'union. Les volumes imbriqués y sont admis d'ordinaire ;
  non vérifié ici.
- Au 1/200 et à 0,2 mm, le ressaut et la saillie des pierres sont bornés : 0,15 mm et 0,155 mm imprimés. Au-delà de 1/300, le relief des tuiles est refusé à ce
  détail ; celui des pierres, au-delà de 1/200.
- Seuls les ressauts s'élargissent. Au 1/100, un couvrant fait 1,2 mm de large et environ 0,37 mm de haut. Près du sommet du
  demi-cône, les canaux se fondent : leur relief y passe sous le détail minimal.
- Au bas de quelques arêtiers, au coin de deux égouts, il peut rester un vide de 1,5 mm d'épaisseur au plus et d'un centimètre de large
  (0,13 cm³ mesurés, soit 0,1 mm au 1/100).
- Sans faîtières, l'arête est nue, à 3 mm de croisement près : ce n'est pas un faîte de tuiles.
- Une saillie de 0,2 mm est fine : visible en résine, incertaine en dépôt de fil. Non essayé sur une pièce imprimée.
- Au-delà de D = 18 mm, les joints sont plus larges que ceux de l'image ; au 1/200 et à 0,2 mm, 40 mm, l'appareil est schématique.
- La pierre taillée d'une seule pièce est lisse ; dans un GLB à textures, l'image y dessine des joints que la géométrie n'a pas.
- Avec `materiaux=non` (`Materials` à `No`), les grammaires ne partagent pas les murs entre dehors et dedans. Reçoivent des pierres, à tort : dans la basilique,
  la face des murs de nef tournée vers les bas-côtés, sous leurs toits ; dans tous les édifices, l'anneau du mur est que couvre l'abside.
  29 318 pierres à la basilique au lieu de 24 710. Le revers du clocher-mur, lui, reste lisse. Avec `oui` ou `textures`, rien de cela.
- Un contrefort en saillie de moins de D est presque noyé dans les moellons voisins.
- À 32 segments, le mur de l'abside et son couronnement n'ont pas les mêmes facettes : la saillie y varie de 15 mm.
- Seules les tuiles et les pierres sont adaptées à l'impression. Vitrages de 10 mm, barlotières, pentures : 0,08 à 0,3 mm d'épaisseur au 1/100.
  `vitrages=non` et `vantaux=non` les retirent, dans `maker` `Glazing` à `No` et `Door leaves` à `None`.
- Un pan non convexe ou percé est refusé. Aucun toit des trois grammaires n'en a.
- La triangulation d'un bout de coque est écrite ici et dans `shape_grammar_roman.cpp`.
