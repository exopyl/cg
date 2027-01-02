# cgarchi-cli et serveur MCP `cgarchi`

Accès en ligne de commande, et pour un assistant via MCP, aux colonnes des cinq
ordres que porte `cgarchi`, d'après cinq sources (Vignole, Vitruve, Serlio,
Palladio, Scamozzi), et aux données historiques embarquées
(`src/cgarchi/data/<source>_cinq_ordres.json`, `temple_hephaistos.json`).

La source se choisit par le champ facultatif `source` du document de réglages
(`vignole` par défaut). Hors Vignole, une configuration absente des données de la
source est un refus (code 1) qui nomme la source, l'ordre et le bloc ; il n'y a pas
de repli sur Vignole. Disponible hors Vignole (données `2026-11-29.1`) : Palladio
toscan, colonne nue et piédestal ; Serlio toscan et dorique, colonne nue et
entablement. Cannelures et colonnade : Vignole seul.

## Construction

```
cmake -S . -B build/cgarchi-cli -G "Visual Studio 18 2026" -A x64 -DENABLE_CGARCHI_CLI=ON -DENABLE_SINAIA=OFF <EXTERN_*>
cmake --build build/cgarchi-cli --config Release --target cgarchi-cli
```

L'exécutable est `build/cgarchi-cli/cgarchi-cli/Release/cgarchi-cli.exe` ; les
DLL qu'importe cgmesh (OpenNURBS, lib3mf, OCCT) sont copiées à côté.

## Ligne de commande

| Commande | Effet |
|---|---|
| `defaults [--order <ordre>] [--source <source>]` | Réglages par défaut, document `classical-column/v1` (`source` écrit hors Vignole) |
| `column --settings <fichier\|-> --out <chemin> [--grammar <fichier.grammar>]` | Colonne en `.obj`, `.glb` ou `.stl`, plus ses cotes ; grammaire externe facultative |
| `colonnade --settings <fichier\|-> --out <chemin> [--columns N] [--no-ornaments]` | Colonnade sous entablement filé |
| `levels --settings <fichier\|-> [--grammar <fichier.grammar>]` | Cotes z sans maillage, calculées avec la grammaire choisie |
| `data orders [--source <source>]\|hephaistos` | JSON embarqué, tel quel (`orders` : Vignole par défaut) |
| `grammar <id\|fichier> [--param nom=valeur]... --glb <chemin.glb> [--view none\|element]` | Dérivation d'une grammaire `.grammar` (bibliothèques `temple`, `colonne`, `rose`, `tholos`, `roman` et `gothique`) en GLB millimétrique ; `<id>` : identifiant complet d'une grammaire embarquée, `doric-temple/v2`, `colonne-cinq-ordres/v2` (avec `--param sortie=maillage`), `rose-roue/v2` ou `rose-zones/v2` (avec `--param sortie=maillage`), `tholos/v2` (`--param type=periptere` pour le périptère, `--param materiaux=oui` pour un matériau nommé par matière), `romanesque-church/v2` (`--param clocher=mur\|tour\|aucun` ; un matériau nommé par matière, aucun avec `--param materiaux=non`, avec coordonnées de texture et images PNG avec `--param materiaux=textures`), `romanesque-basilica/v2` ou `gothic-church/v2` (mêmes matières, l'ardoise en plus pour la dernière, et même `materiaux` ; `--param lancettes=2\|4` pour les remplages, 0 par défaut, qui choisit selon la largeur ; verre et fer avec `--param vitrages=oui` ; `--param charpente=non` retire les charpentes) ; tout autre argument est un chemin de fichier : `tholos` ou `rose` seuls rendent « lecture impossible » |
| `monument hephaistos\|ares\|parthenon --glb <chemin.glb> [--view <vue>] [--exterieur]` | Monument embarqué en GLB millimétrique, coloré par `<vue>` ; `--exterieur` omet la cella et ce qui en dépend ; `--out` est accepté pour `--glb` |

Impression 3D, avec `grammar` : `--stl <chemin.stl>` écrit, en plus du GLB ou sans lui, un STL binaire en millimètres
à l'échelle 1/`--print-scale` (100 par défaut), `--3mf <chemin.3mf>` la même pièce avec une couleur par matière et un objet par
matière principale (l'enduit, seulement peint, n'en a pas ; pièces closes seulement : le temple dorique est refusé) ; `--print-relief` donne aux grammaires romanes la géométrie de leurs
tuiles (`tuiles`), de leurs moellons et pierres de taille (`pierres`) ou des deux (`tout`), pour un détail imprimé d'au moins
`--min-detail` mm (0,2 par défaut) ; il est refusé pour `gothic-church/v2`, dont le STL et le 3MF sont sans vitrages ni charpente, à voûtains et toit de la nef épaissis à 0,8 mm imprimés, dans la limite de 0,20 m ; chaque écart est sous `print.notes`, et le GLB garde les réglages demandés. Options, cotes et limites :
`src/cgarchi/docs/romanesque_print_relief.md`.

Autre grammaire embarquée de `grammar` : `romanesque-vaulted/v2`, église à trois nefs voûtées, avec les mêmes matières et le
même `materiaux` que `romanesque-basilica/v2`. `romanesque-provence/v2` : église de Provence à nef unique, de même ; verre avec
`--param vitrages=oui`, façade nue avec `--param facade=nue`.
`gothic-small-church/v2` : petite église gothique d'Île-de-France, d'après Nesles-la-Vallée ; mur plein au lieu du triforium avec
`--param triforium=non`. Sa pièce imprimée accepte `--print-relief tuiles`, refuse `pierres` et `tout`, et perd ses vitrages et sa charpente.

Vues de `grammar` : `none` (défaut) laisse à la grammaire les matières de son
propre paramètre `materiaux`, s'il y en a un ; `element` donne un matériau par
classe rencontrée, nommé par sa clé, et une primitive du GLB par matériau :

| Grammaire | Classes de `element` |
|---|---|
| `doric-temple/v2` | celles de la vue `element` de `monument` : neuf sont rencontrées avec la cella, six avec `--param cella=aucune` |
| `colonne-cinq-ordres/v2` | `element:corps-tourne` (tout le profil tourné, piédestal et entablement compris), `element:volutes` (ionique), `element:acanthe` (corinthien, avec `--param ornements=leger\|lourd\|sculpte`) ; ces deux dernières si les données de l'auteur les ont (Vignole, par défaut) et sans `--param volutes=0` |
| `rose-roue/v2`, `rose-zones/v2` | `element:pierre`, la seule pièce |
| `tholos/v2`, `romanesque-church/v2`, `romanesque-basilica/v2`, `romanesque-vaulted/v2`, `romanesque-provence/v2`, `gothic-church/v2`, `gothic-small-church/v2` | aucune : refus, code 2 |

Une grammaire de fichier est jugée pièce par pièce, sur son terminal et son
étiquette : une pièce sans classe est refusée (code 2) et nommée, sans écrire de
fichier. Une vue inconnue ou `--view` donnée deux fois est refusée (code 2). La
réponse porte `view` et `legend`, comme celle de `monument` ; `legend` est vide
pour `none`. `--view` ne change pas `sortie` : la colonne et la rose sans
`--param sortie=maillage` rendent toujours « maillage vide » (code 1). Contrôle :
`python cgarchi-cli/tests/check_grammar_view_commands.py <cgarchi-cli>`.

Vues de `monument` : chaque classe rencontrée donne un matériau, nommé par la clé
de la classe, et une primitive du GLB. Une option donnée deux fois est refusée
(code 2).

| Vue | Classe d'une pièce | Exemple |
|---|---|---|
| `none` (défaut) | aucune : toutes les pièces au gris par défaut de l'export GLB | |
| `element` | groupe d'éléments, parmi douze : krépis, colonne, murs et antes, entablement, triglyphe, regula et mutule, architraves intérieures, frise de la cella, thranos et couronnements, plafonds, fronton, couverture | `element:colonne`, `element:murs-antes` |
| `source` | sources de sa dimension porteuse | `source:P`, `source:P+W`, `source:sans-source` |
| `source-detail` | sources de toutes ses dimensions ; `sans-source` si l'une n'en cite aucune | `source:Or+P+sans-source` |
| `statut` | statut de sa dimension porteuse | `statut:lu` |
| `statut-detail` | statuts de toutes ses dimensions, du plus sûr au moins sûr | `statut:lu+convention` |
| `matiere` | pierre, texturée ; Parthénon seul, dans son état d'origine | `matiere:marbre-pentelique`, `matiere:marbre-paros` (tuiles et couvre-joints), `matiere:pierre-piree` (euthyntéria) |

La réponse porte `view`, `pieces` et `legend`, une entrée par classe rencontrée :
`{"class", "color", "pieces", "faces"}`, couleur sRGB `#rrggbb`. La vue `matiere`
y ajoute `"image"`, le nom de l'image du GLB (celui du PNG de
`src/cgarchi/data/textures`, sans extension) ; `color` est alors la moyenne de ses
pixels, et le facteur de couleur du matériau est blanc. Cette vue embarque les
PNG dans le GLB et y écrit des coordonnées de texture, un carreau pour 2 m ; elle
est refusée (code 1) pour l'Héphaïstéion et le temple d'Arès, dont le document ne
donne pas les matières. `vertices` compte
les sommets avant dédoublement aux arêtes vives : le GLB en a davantage. Dans
`source`, les classes à plusieurs sources partagent une couleur. Dans
`source-detail`, une source avec `sans-source` a la teinte de la source,
éclaircie. Dans `source-detail` et `statut-detail`, la couleur d'une combinaison
de plusieurs sources ou statuts suit son rang dans la légende : elle dépend du
document, et `--exterieur` la change aussi ; lire la légende. L'Héphaïstéion complet n'a pas de table de
provenance : ses quatre vues de source et de statut sont refusées (code 1), aucun fichier
n'est écrit ; `--exterieur` les accepte. `element` vaut pour les trois monuments,
avec les mêmes couleurs. Contrôle :
`python cgarchi-cli/tests/check_monument_commands.py <cgarchi-cli> --opus <opus>`,
où `<opus>` se construit avec `-DENABLE_OPUS=ON` ; sans `--opus`, les 6
comparaisons de `none` aux octets d'opus ne sont pas faites, et la sortie le dit.

`column` et `levels` dérivent la grammaire embarquée `colonne-cinq-ordres/v2`
(`src/cgarchi/data/grammar_column_orders.grammar`, langage décrit dans
`src/cgarchi/docs/temple_grammar_language.md`). Une grammaire externe
(`--grammar`) est chargée contre la seule bibliothèque `colonne` et instanciée
avec les paramètres que fixent les réglages : elle doit tous les déclarer (sauf
`debord_becs`, `vrilles` et `helices_jointives` aux réglages par défaut, voir
plus bas), et
n'a pas d'autre garantie que celles du chargeur. Son refus, au chargement ou à
la dérivation, rend la catégorie, le sujet et la ligne. Un fichier JSON (format
`grammar/v2`, retiré) est refusé (« grammaire JSON grammar/v2 non
acceptée : fichier .grammar attendu », code 1) ; l'option `--trace` de `column`
est retirée et refusée (code 2). Exemple :
`cgarchi-cli column --settings colonne.json --out colonne.obj --grammar colonne.grammar`.

Le réglage `capitalOrnaments` (`none`, `light`, `heavy`, `sculpted`) devient le
paramètre `ornements` de la grammaire (`aucun`, `leger`, `lourd`, `sculpte`).
`sculpted` : F, E, C, D, G et vrilles de `heavy` ; V et H plus fines (registres AC-84
et AC-102 de `classical_orders_implementation.md`). Une grammaire externe déclare elle-même
l'énumération de `ornements` : elle n'accepte `sculpted` que si elle y ajoute le
mot `sculpte` ; sinon le réglage est refusé à l'instanciation du paramètre
(catégorie `parametre-domaine`, « 'sculpte' hors de {aucun, leger, lourd} »,
code 1).

Le réglage facultatif `beakOverhang` (réel de [0, 1], absent : 0) avance les becs
des feuilles F du chapiteau corinthien, de la saillie de Vignole (0) jusqu'aux
plans verticaux qui passent par les cornes de l'abaque (1) ; les feuilles E, déjà
au-delà de ces plans, ne bougent pas (registre AC-94 à AC-97 de
`classical_orders_implementation.md`). La réponse de `column` porte alors
l'avertissement « ecart a Vignole : debord des becs … », ou « Leaf tip overhang
sans effet : … » si l'ornement n'est pas construit. Il devient le paramètre
`debord_becs` de la grammaire, **transmis seulement s'il n'est pas 0** : une
grammaire externe qui ne déclare pas `debord_becs` reste acceptée au réglage par
défaut, et n'est refusée que si un débord est demandé (« Leaf tip overhang
(beakOverhang <v>) demande, mais la grammaire ne declare pas le parametre
'debord_becs' : le declarer (param debord_becs real 0..1 = 0) et le passer a
colonne.acanthe, ou laisser beakOverhang a 0 », code 1). Une grammaire qui le
déclare sans le passer à `colonne.acanthe` (argument nommé
`debord_becs = debord_becs ratio`), ou qui lui passe une autre valeur, est
refusée après la dérivation quand l'ornement est construit (« … demande, mais
colonne.acanthe recoit debord_becs <w> : lui passer debord_becs = debord_becs
ratio, ou laisser beakOverhang a 0 », code 1). Une grammaire qui n'appelle pas
`colonne.acanthe` pour construire l'ornement n'est pas refusée.

Le réglage facultatif `cornerTendrils` (booléen, absent : false) ajoute une
vrille sous chaque corne de l'abaque du chapiteau corinthien, absente des
planches de Vignole (registre AC-109). La réponse de `column` porte alors
l'avertissement « ecart a Vignole : vrille sous chaque corne de l'abaque … », ou
« Corner tendrils sans effet : … » si l'ornement n'est pas construit. Il devient
le paramètre `vrilles` de la grammaire (entier 0 ou 1), **transmis seulement
s'il est true**, sur le modèle de `debord_becs` : une grammaire externe qui ne le
déclare pas reste acceptée au réglage par défaut, et n'est refusée que si les
vrilles sont demandées (« Corner tendrils (cornerTendrils) demande, mais la
grammaire ne declare pas le parametre 'vrilles' : le declarer (param vrilles int
0..1 = 0) et le passer a colonne.acanthe, ou laisser cornerTendrils a false »,
code 1) ; une grammaire qui ne le passe pas à `colonne.acanthe` (argument nommé
`vrilles = vrilles 1`) est refusée après la dérivation quand l'ornement est
construit (« … demande, mais colonne.acanthe recoit vrilles 0 : lui passer
vrilles = vrilles 1, ou laisser cornerTendrils a false », code 1).

Le réglage facultatif `jointHelices` (booléen, absent : false) rend jointives les
deux hélices de chaque face du chapiteau corinthien : hélices plus grosses, jour
de la paire c / 2 sur l'axe de face, au lieu du relevé de la pl. XXVI de Vignole
(2,2 ± 0,6 p ; registres AC-101 et AC-111). La réponse de `column` porte alors
l'avertissement « ecart a Vignole : helices jointives … », ou « Joint helices
sans effet : … » si l'ornement n'est pas construit. Il devient le paramètre
`helices_jointives` de la grammaire (entier 0 ou 1), **transmis seulement s'il
est true**, sur le modèle de `vrilles` : une grammaire externe qui ne le déclare
pas reste acceptée au réglage par défaut, et n'est refusée que si les hélices
jointives sont demandées (« Joint helices (jointHelices) demande, mais la
grammaire ne declare pas le parametre 'helices_jointives' : le declarer (param
helices_jointives int 0..1 = 0) et le passer a colonne.acanthe, ou laisser
jointHelices a false », code 1) ; une grammaire qui ne le passe pas à
`colonne.acanthe` (argument nommé `helices_jointives = helices_jointives 1`) est
refusée après la dérivation quand l'ornement est construit (« … demande, mais
colonne.acanthe recoit helices_jointives 0 : lui passer helices_jointives =
helices_jointives 1, ou laisser jointHelices a false », code 1).

Les réglages suivent `src/cgarchi/schemas/classical-column-v1.schema`. Toute
sortie (sauf `defaults` et `data`) est un JSON `{"ok": true, ...}` ou
`{"ok": false, "error": ..., "report": ...}`. Codes de retour : 0 succès, 1 refus
ou échec, 2 ligne de commande invalide.

Unités : `module` est le demi-diamètre inférieur du fût en unités de scène.
L'OBJ porte les coordonnées brutes, Z vers le haut. Le GLB de cgmesh suppose des
millimètres (nœud à l'échelle 0,001, Y vers le haut) : pour une scène en mètres,
préférer l'OBJ. Import Blender :
`bpy.ops.wm.obj_import(filepath=..., forward_axis='Y', up_axis='Z')`.

## Serveur MCP

`mcp/cgarchi_mcp.py`, bibliothèque standard Python seule (transport stdio,
JSON-RPC 2.0). Déclaré pour Claude Code dans `.mcp.json` à la racine du dépôt.
Il trouve l'exécutable par la variable `CGARCHI_CLI`, sinon dans
`build/cgarchi-cli/cgarchi-cli/<config>/`.

| Outil | Effet |
|---|---|
| `list_orders` | Ordres d'une source (`source`, défaut `vignole`), proportions générales, éditions de référence, et disponibilité de chaque configuration (colonne, piédestal, entablement, les deux) : `true` ou le refus de cgarchi ; ordre absent : `{"absent": true}` |
| `get_data` | Sous-arbre des données par chemin pointé (`ordres.corinthien.blocs.chapiteau`) ; `dataset` : `vignole`, `vitruve`, `serlio`, `palladio`, `scamozzi`, `orders` (= `vignole`) ou `hephaistos` ; aperçu si trop gros |
| `build_column` | Colonne écrite sur disque, cotes en retour ; propriété `source` ; propriété `grammar` facultative pour un chemin `.grammar` externe |
| `build_colonnade` | Colonnade de 1 à 12 colonnes |
| `column_levels` | Cotes seules ; propriété `grammar` facultative pour un chemin `.grammar` externe |

Hors périmètre de cgarchi : acanthe, caulicoles, fleurons, volutes composites
(rendus par leur noyau ou leur enveloppe).
