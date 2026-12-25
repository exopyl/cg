# cgmesh-cli et serveur MCP `cgmesh`

Conversion de modèles 3D (3ds Max, OBJ, glTF, FBX, STEP…) en `.glb`, `.obj` ou
`.stl`, et inventaire d'un fichier, en ligne de commande ou par un assistant via
MCP. Toute la logique est dans `cgmesh` ; `main.cpp` ne fait que la câbler.

## Construction

```
cmake -S . -B build/cgmesh-cli -G "Visual Studio 18 2026" -A x64 -DENABLE_CGMESH_CLI=ON -DENABLE_SINAIA=OFF <EXTERN_*>
cmake --build build/cgmesh-cli --config Release --target cgmesh-cli
```

L'option peut aussi s'ajouter à un arbre existant (`cmake build/<arbre>
-DENABLE_CGMESH_CLI=ON`). L'exécutable est
`build/<arbre>/cgmesh-cli/Release/cgmesh-cli.exe`, les DLL qu'importe cgmesh
(OpenNURBS, lib3mf, OCCT) à côté. Sans ces dépendances, les formats concernés
(3DM, 3MF, STEP, IGES) disparaissent de `formats` et sont refusés.

## Ligne de commande

| Commande | Effet |
|---|---|
| `convert [--scale S] [--overwrite] [--] <entrée> <sortie>` | Convertit ; format de sortie selon l'extension, `.glb`, `.obj` (et son `.mtl`) ou `.stl` binaire |
| `info [--] <entrée>` | Maillages, compteurs, dimensions, matériaux, textures, relief ; n'écrit rien |
| `formats` | Formats lus et écrits par cette construction |

Un nom de fichier qui commence par `-` se donne après `--`.

**Écrasement.** Une sortie existante est refusée sans `--overwrite`, `.mtl` d'un
OBJ compris. Une sortie qui désigne le fichier d'entrée, ou le `.mtl` que l'OBJ
d'entrée cite, l'est toujours. Un échec d'écriture laisse le fichier présent
intact.

**Unité et échelle.** cgmesh compte en millimètres. `dimensions` donne les
valeurs du fichier sous cette convention, même si le modèle a été fait dans une
autre unité ; un glTF et un FBX, qui portent leur unité, sont convertis (1 m
donne 1000). Le GLB est en mètres. `--scale` multiplie l'échelle de son nœud,
sans toucher à la géométrie ; `written_dimensions` donne la taille obtenue, dans
les axes du modèle (Z vers le haut). Pour un modèle en pouces : `--scale 25.4`.
L'OBJ et le STL n'ont pas d'échelle : un facteur autre que 1 y est refusé. Un
facteur qui sort de la plage d'un `float` l'est aussi.

**Chemins.** Relatifs au répertoire courant, en UTF-8, accents et autres écritures
admis à partir de Windows 10 1903. Sous Windows sont refusés un `:` ailleurs
qu'après la lettre de lecteur (flux NTFS) et un chemin de plus de 259 caractères,
nom temporaire compris pour une sortie.

**Fichiers lus.** Un modèle nomme d'autres fichiers, que l'importeur ouvre et dont
les images sont embarquées dans un GLB. L'OBJ et le `.max` s'en tiennent au
dossier du modèle ; un FBX, un 3DM ou un 3DS (chemin absolu) et un glTF (`../`)
peuvent en désigner **hors de ce dossier**, partage réseau compris. Une telle
lecture est signalée dans `warnings` (« fichier lu hors du dossier du modele »),
pas empêchée : regarder ce message avant de diffuser le GLB d'un modèle reçu.

**Sortie.** Un seul objet JSON sur stdout, rien sur stderr : `{"ok": true, …}`
ou `{"ok": false, "reason": …, "error": …}`, `reason` étant un identifiant
stable.

- `warnings` : messages des importeurs (texture introuvable, objet ignoré…),
  chacun une fois, 200 au plus ;
- `losses` : ce que le fichier écrit ne porte pas (`ExportReport`), jointes aussi à
  une erreur d'écriture si elles sont déjà connues ;
- `triangles` : ceux du modèle, une face de n sommets en comptant n - 2 ;
  `written_triangles` : ceux du GLB ou du STL écrit, lus dans le fichier ;
- `textures[].origin` : `embedded` (contenue dans le modèle), `file` (fichier à
  côté du modèle), `generated` (calculée par l'importeur : couches cuites, relief
  converti en normales), `loaded` (chargée, sans que l'importeur dise d'où :
  FBX, 3DM, glTF non binaire), `missing` (nommée, non chargée). Certains
  importeurs ne signalent une texture absente que dans `warnings`, ou pas du tout.

| Code | Sens |
|---|---|
| 0 | succès |
| 1 | refus ou échec : fichier absent ou illisible, sortie existante, écriture impossible… |
| 2 | ligne de commande invalide ; `usage` la rappelle |
| autre | plantage d'un importeur, stdout vide : par exemple un glTF aux objets imbriqués sur des milliers de niveaux |

Un `.scad` n'est pas lu : son import lance OpenSCAD.

## Serveur MCP

`mcp/cgmesh_mcp.py`, bibliothèque standard Python seule (transport stdio,
JSON-RPC 2.0), déclaré pour Claude Code dans `.mcp.json` à la racine du dépôt.
Outils `convert` (`input`, `output`, `scale`, `overwrite`), `info` (`input`) et
`formats` : mêmes règles et mêmes objets JSON que la ligne de commande.

- Exécutable : variable `CGMESH_CLI`, sinon celui de
  `build/<arbre>/cgmesh-cli/<config>/`, Release d'abord, puis le plus récent.
  `formats` rend son chemin sous `executable`.
- Un appel d'outil à la fois ; `ping` et l'annulation sont traités pendant ce
  temps. Le processus est arrêté sur annulation, au bout de `CGMESH_MCP_TIMEOUT`
  secondes (300 par défaut), à la fermeture de la session et à la mort du serveur
  (Windows et Linux). Ses fichiers temporaires `<sortie>.<n>.part` sont alors
  supprimés, sauf si le serveur a lui-même été tué pendant l'écriture.
- Réponse d'au plus 60 000 caractères : une liste trop longue est coupée, le
  nombre d'éléments omis sous `<liste>_omitted`.

## Contrôles

```
python -I cgmesh-cli/tests/check_cgmesh_cli.py <chemin de cgmesh-cli>
```

Lance l'exécutable et des sessions stdio du serveur, interruptions comprises, sur des
modèles écrits dans un répertoire temporaire. Code de retour 0 si tout est vert.
