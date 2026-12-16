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
| `grammar <id\|fichier> [--param nom=valeur]... --glb <chemin.glb>` | Dérivation d'une grammaire `.grammar` (bibliothèques `temple` et `colonne`) en GLB millimétrique ; `<id>` : `doric-temple/v2` ou `colonne-cinq-ordres/v2` (avec `--param sortie=maillage`) |

`column` et `levels` dérivent la grammaire embarquée `colonne-cinq-ordres/v2`
(`src/cgarchi/data/grammar_column_orders.grammar`, langage décrit dans
`src/cgarchi/docs/temple_grammar_language.md`). Une grammaire externe
(`--grammar`) est chargée contre la seule bibliothèque `colonne` et instanciée
avec les paramètres que fixent les réglages : elle doit tous les déclarer, et
n'a pas d'autre garantie que celles du chargeur. Son refus, au chargement ou à
la dérivation, rend la catégorie, le sujet et la ligne. Un fichier JSON (format
`grammar/v2`, retiré) est refusé (« grammaire JSON grammar/v2 non
acceptée : fichier .grammar attendu », code 1) ; l'option `--trace` de `column`
est retirée et refusée (code 2). Exemple :
`cgarchi-cli column --settings colonne.json --out colonne.obj --grammar colonne.grammar`.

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
