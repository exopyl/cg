# Relief des tuiles romanes pour l'impression 3D

L'église et la basilique romanes portent leurs tuiles en image, sur des toits lisses : c'est ce qu'il faut à
l'affichage, et rien ne s'en imprime. À l'export, et sur demande seulement, `AddTileRelief`
(`src/cgarchi/romanesque_tile_relief.h`) donne à chaque pan la géométrie de ses tuiles canal. Ni les grammaires, ni
l'affichage ne le connaissent ; sans l'option, les fichiers sont les mêmes à l'octet.

Prototype : tuiles seules. Les pierres restent lisses.

## 1. Usage

    cgarchi-cli grammar romanesque-church/v2 --glb eglise.glb --stl eglise.stl \
        --print-relief tuiles --print-scale 100 --min-detail 0.2

| Option | Sens | Défaut |
|---|---|---|
| `--stl <chemin.stl>` | STL binaire de la pièce imprimée, en millimètres, à l'échelle `--print-scale` ; avec ou sans `--glb` | aucun |
| `--print-scale N` | échelle 1/N, de 1 à 1000 ; demande `--stl` ou `--print-relief` | 100 |
| `--print-relief tuiles` | relief des tuiles, dans le GLB et dans le STL | aucun |
| `--min-detail d` | plus petit détail imprimé, en mm, de 0,01 à 2 ; demande `--print-relief` | 0,2 |

Le GLB reste à la taille de l'édifice, en mètres. La réponse JSON donne sous `print_relief` les pans couverts, les coques,
les triangles et le ressaut imprimé (`lap_mm`), avec `lap_bounded` si celui-ci est plus petit que le détail demandé.

Une option hors de ses bornes, non finie, donnée deux fois ou sans effet est refusée (code 2), sans fichier ; une grammaire sans
toit de tuiles aussi (code 1).

Dans `maker`, les pages `church.html` et `basilica.html` ont un groupe « Export pour impression 3D »
(`maker/web/js/print_export.js`) : relief, échelle, détail minimal, STL ou GLB. Le binding `exportPrint` de `cgwasm/wasm_api.cpp`
passe par `BuildPrintFile` (`src/cgarchi/romanesque_print.h`), qui dérive la forme une seconde fois par `RomanesquePrintable::DeriveForPrint`, sans
toucher au maillage affiché. Un refus revient avec son motif, sans fichier. La dérivation et les mises à l'échelle sont celles de la
CLI, hors matières : elle garde sa propre pose.

Le GLB d'impression est en mètres une fois lu. Le GLB ordinaire de ces pages porte des sommets en mètres sous un nœud à l'échelle 0,001 : il se lit
mille fois trop petit. Celui de la tholos a le même défaut ; le GLB du temple grec, dont le maillage est en millimètres, est juste.

Un modèle qui ne tient pas en mémoire est refusé avec le moyen de l'alléger (`PrintTooLarge`) : basilique de 12 travées de 8 m, 512 segments,
détail de 0,05 mm au 1/100, 5,0 millions de triangles, le STL (249 Mo) passe et le GLB est refusé.

## 2. Construction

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

## 3. Registre des conventions

Aucune n'a de source. Hauteurs perpendiculaires au pan, comptées du toit lisse.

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

## 4. Mesures

Réglages par défaut, 1/100, détail de 0,2 mm, réponse et fichiers de `cgarchi-cli` (Release, MSVC), le 2026-12-30.

| Variante | Triangles, sans puis avec | dont relief | GLB, sans puis avec | STL | Durée de la commande, sans puis avec |
|---|---|---|---|---|---|
| Église, `clocher=mur` (défaut) | 26 030 → 269 094 | 243 064 | 0,96 → 11,7 Mo | 13,5 Mo | 0,08 → 0,39 s |
| Église, `clocher=tour` | 30 262 → 318 916 | 288 654 | 1,15 → 13,9 Mo | 15,9 Mo | 0,09 → 0,45 s |
| Basilique | 17 096 → 939 980 | 922 884 | 0,61 → 41,4 Mo | 47,0 Mo | 0,06 → 0,95 s |

La durée avec relief comprend l'écriture du STL. Église par défaut, triangles de tuiles selon le détail au 1/100 : 356 962 à 0,05 mm, 287 266 à
0,1 mm, 217 700 à 0,4 mm.

Dans `maker`, matières texturées, mêmes réglages : du clic au résultat affiché, Chrome sans fenêtre, le même jour.

| Page | STL | GLB | Durée, STL puis GLB | Tas WebAssembly, avant puis après les deux |
|---|---|---|---|---|
| Église | 13,5 Mo | 16,2 Mo | 0,7 puis 0,8 s | 21 → 142 Mo |
| Basilique | 47,0 Mo | 53,1 Mo | 1,1 puis 1,7 s | 21 → 487 Mo |

Le tas ne se réduit pas : la page garde cette taille jusqu'à sa fermeture. Quatorze exports de la basilique à la suite, nombre de travées et détail
variés, l'ont porté à 692 Mo, sans mémoire allouée en reste. Les STL sont identiques à l'octet à ceux de la CLI (MSVC) ;
les GLB aussi, à une douzaine de coordonnées de texture près, de 1,5·10⁻¹⁴ au plus.

## 5. Contrôles

`test/tu_cgarchi_romanesque_tile_relief.cpp` : coques fermées, orientées, sans triangle de moins de 10 µm de haut ; chaque morceau
connexe pris d'un centimètre au moins dans le corps ; relief de −52 à +55 mm du pan de la coque, à 95 mm au plus de ses bords en plan ; pas à
plus de 27 mm dans un mur ; sous la crête des faîtières et des arêtiers ; corps couvert à 99,5 % ; aucun vide fermé sous les faîtières et les
arêtiers, sur des verticales au pas de 5 mm ; aucune face coplanaire, de même sens ou opposée ; axes, rangs et UV de l'image ; ressaut
mesuré ; refus ; autres pièces inchangées. Clocher × faîtières × pentes 0,2, 0,4 et 1,2 ; arêtes nues de 0,4 à 1,148 ;
32, 200 et 512 segments ; basilique. Commandes : `cgarchi-cli/tests/check_romanesque_church_commands.py`.

`test/tu_cgarchi_romanesque_print.cpp` : export des deux formes avec et sans relief, STL fermé, dimensions, refus, forme inchangée.
`cgwasm/tools/print_export.mjs`, appelé par `check_module.mjs` : les mêmes par le binding, volume et normales du STL, matières et images du GLB, et les exports ordinaires inchangés.
`test/faults/tu_cgarchi_romanesque_print_faults.cpp` : manque de mémoire à chaque grande allocation.

Deux exécutions donnent le même résultat sur une même plateforme. D'un compilateur à l'autre, pas toujours : avec les multiplications-additions fusionnées
(GCC), environ 0,5 % des triangles changent.

Hors de la suite, 180 églises tirées au hasard : aucune coque ouverte ni morceau flottant. Dans l'une, huit coques ont un triangle de moins de
10 µm de haut (6 µm au plus mince) : rien ne borne cette hauteur en général.

## 6. Limites

- Coques et pièces se traversent sans être unies : le trancheur doit faire l'union. Les volumes imbriqués y sont admis d'ordinaire ;
  non vérifié ici.
- Au 1/200 et à 0,2 mm, le ressaut est borné : 0,15 mm imprimés. Au-delà de 1/300, le relief est refusé à ce détail.
- Seuls les ressauts s'élargissent. Au 1/100, un couvrant fait 1,2 mm de large et environ 0,37 mm de haut. Près du sommet du
  demi-cône, les canaux se fondent : leur relief y passe sous le détail minimal.
- Au bas de quelques arêtiers, au coin de deux égouts, il peut rester un vide de 1,5 mm d'épaisseur au plus et d'un centimètre de large
  (0,13 cm³ mesurés, soit 0,1 mm au 1/100).
- Sans faîtières, l'arête est nue, à 3 mm de croisement près : ce n'est pas un faîte de tuiles.
- Seules les tuiles sont adaptées à l'impression. Vitrages de 10 mm, barlotières, pentures : 0,08 à 0,3 mm d'épaisseur au 1/100.
  `vitrages=non` et `vantaux=non` les retirent, dans `maker` `Glazing` à `No` et `Door leaves` à `None`.
- Un pan non convexe ou percé est refusé. Aucun toit des deux grammaires n'en a.
- La triangulation d'un bout de coque est écrite ici et dans `shape_grammar_roman.cpp`.
