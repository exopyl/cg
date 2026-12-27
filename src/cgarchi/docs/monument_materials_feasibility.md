# Matériaux par pièce dans cgarchi — faisabilité

Périmètre : `src/cgarchi`. Premier cas : le Parthénon (`src/cgarchi/data/temple_parthenon.json`,
monument/v25). Le document couvre aussi les autres configurations du temple et les autres familles
de générateurs.

Référentiel de provenance : `analyse_provenance_parthenon.md` (racine du dépôt, non suivi).

Base de lecture : `26af6c5`. Les chemins:lignes relevés sur `cd2c8fb` restent valides :
`git diff --stat cd2c8fb 26af6c5` est vide sur tous les fichiers cités. Analyse seule : aucun code
écrit, compilé ni exécuté dans le dépôt.

Statuts : **[V]** vérifié par lecture du code, **[M]** mesuré (instrument nommé), **[E]** estimé,
**[H]** hypothèse à vérifier par exécution.

## 1. Besoin

Les ids de matériau par face servent de canal unique pour deux usages principaux :

1. **Texturer les éléments géométriques** : chaque élément (colonne, triglyphe, poutre, tuile…)
   reçoit un id. Une palette associe à cet id un matériau texturé (marbre, poros…).
2. **Regrouper par source bibliographique** : toutes les pièces dont la dimension porteuse vient
   d'une même source (Penrose, Orlandos, Kouphopoulos…) reçoivent le même matériau. Ce matériau peut
   être une couleur unie ou une texture.

On veut aussi la vue par statut (lu, mesuré, déduit, restitution, convention, manquant), la vue par
matière et, plus tard, des vues sur d'autres familles que le temple. Chaque usage est une **vue**
d'un même mécanisme : classer chaque pièce, puis associer chaque classe à un matériau.

Deux conséquences :

- **Sélection et rendu sont indépendants.** La sélection, c'est l'id par face. Le rendu, c'est le
  matériau associé à l'id. Une même classe `source:P` peut recevoir une couleur unie aujourd'hui et
  une texture demain, sans changer la classification.
- **Toute texture exige des UV**, qui n'existent pas aujourd'hui (§2.3, étape C2), et une image
  embarquée dans le GLB (étape C3). Les ids seuls ne suffisent pas pour afficher une texture.

## 2. Existant

### 2.1 Provenance en mémoire [V]

- `MonumentValue` porte `status`, `sources` et `readme` (`classical_monument.h:94`, `:108-117`).
  Les suites et les polygones aussi (`classical_monument.cpp:389-403`, `:466-474`). `MonumentData`
  garde la table des sources (`classical_monument.h:725-760`).
- Rien n'est jeté au chargement. La provenance s'arrête aux `*Settings` purement géométriques
  (`classical_monument.h:854-1150`).
- La table partie → clés consommées existe, mais elle est privée : `ConsumedValuesOf`
  (`classical_monument.cpp:2973`). Sa granularité est celle des 14 `MonumentPart`
  (`classical_monument.h:1190-1196`).

### 2.2 Pièces dans le maillage du temple [V]

- `TempleMeshPart` associe une `TempleAddress` à une plage de sommets et à une plage de faces
  (`classical_temple.h:540-545`).
- `TempleAddress` est formée d'un `TempleElement` (58 valeurs, `:199-215`), d'un côté et d'un rang
  (`:220-262`).
- `MonumentBuild::parts` remonte les plages (`classical_monument.h:1216-1221`).
  `ParameterizedGreekTemple::Regenerate` les jette (`parameterized_greek_temple.cpp:128-133`).
- `Accumulator::Append` et `AppendMapped` ne recopient que positions et indices
  (`classical_temple.cpp:110-133`, `:150-182`). Les ids de matériau des pièces sont donc perdus,
  et toutes les faces finissent à `MATERIAL_NONE`. **Les ids s'affectent après l'assemblage, plage
  par plage.**
- Granularité : une plage par pièce.
  - L'anneau d'entablement (architrave, ténia, frise, corniche) est une seule pièce
    (`classical_temple.cpp:1682`).
  - Une colonne (fût et chapiteau) aussi (`classical_greek_doric_column.h:200-204`).
  - Le profil de colonne étiquette pourtant ses sommets par membre
    (`classical_greek_doric_column.h:170-178`).
  - L'anneau d'entablement a une section en bandes (`classical_greek_entablature.h:188-190`).

### 2.3 cgmesh, export, rendu [V]

- `Mesh` possède ses matériaux et un id par face (`mesh.h:958-1011` ; `m_faceMaterial` en `:1100`).
  `Mesh` n'a pas de groupes de faces : côté catalogue, cggraph et GLB, **le seul canal par face
  est l'id de matériau**. Le nom du matériau sert de clé.
- Export GLB : une primitive par matériau, matériaux nommés, conversion sRGB → linéaire, gris
  explicite pour `MATERIAL_NONE`, un seul nœud `model`, aucune extension
  (`mesh_io_gltf.cpp:246-437`).
- Rendu :
  - cgre dessine plusieurs matériaux (`vertex_buffer_manager.cpp:689-700`) ;
  - maker : `meshDataCreased` ne rend ni couleurs ni matériaux (`maker/wasm_api.cpp:1213-1245`), et
    aucune page ne sert le temple (GT-5) ;
  - `thumbnail_raster` ne mentionne pas les matériaux : les vignettes resteraient grises [H].
- Textures :
  - aucune pièce de cgarchi n'a d'UV : `MakeTriangleMesh` n'écrit que sommets et triangles
    (`classical_mesh.h:16-27`), et `texcoord` n'apparaît nulle part dans `src/cgarchi` ;
  - le GLB n'embarque pas d'images (`mesh_io_gltf.cpp:43-46`), faute d'encodeur
    (`image_io_png.cpp:52-58`) ;
  - cgre sait créer des textures GL pour `MaterialTexture` (`material_renderer.cpp:40-46`).
- `cgarchi-cli` n'a pas de commande `monument`. Les commandes existantes sont `column`, `colonnade`,
  `levels`, `defaults`, `data`, `grammar` et `rose` (`cgarchi-cli/main.cpp:830-836`). La commande
  `grammar` garde déjà les pièces du puits jusqu'à l'export (`main.cpp:549-596`), mais n'en écrit
  que le nombre.

### 2.4 `parthenon.glb` de la racine [M]

Instrument : `glbinfo.py`. Le fichier compte 64 sommets, 48 triangles, aucune normale et un seul
matériau gris : c'est la krépis seule. Il ne représente pas le modèle actuel (2 870 480 faces selon
le plan P9d, chiffre non remesuré).

## 3. Mesure de la provenance par bloc [M]

Instrument : `prov.py`, comptage par bloc JSON. Sur 236 valeurs à statut : lu 128, convention 50,
déduit 45, mesuré 6, restitution 6, manquant 1. 32 valeurs n'ont pas de source.

- Règle « statut le plus faible » : 6 blocs sur 11 tombent en « convention », la vue serait
  presque uniforme. **Écartée.**
- Égalités de sources : P 9 / Or 9 sur `prostylePorches`, Or 19 / F 18 sur `ceilings`. La règle
  « source dominante » exigerait un départage. **Écartée.**
- Héritage : les colonnes des porches et du naos dérivent de la colonne du péristyle
  (`classical_monument.h:1075-1112`). La table des clés d'appui se construit donc en lisant les
  conversions, pas les noms de blocs.

## 4. Pistes d'intégration explorées

| Piste | Verdict | Raison |
|---|---|---|
| a) Classification et palettes dans cgarchi, ids affectés après l'assemblage | **Retenue** (utilisateur) | La logique reste dans cgarchi ; cgmath et cgmesh sont intacts ; le résultat est visible dans le GLB et dans sinaia ; le mode `none` est identique à l'octet |
| b) Post-traitement du GLB par noms de nœuds | Écartée | Le GLB n'a qu'un nœud, c'est infaisable. La variante avec un fichier annexe de plages reste hors du moteur et invisible dans sinaia |
| c) Couleurs par sommet | Écartée | `COLOR_0` est multiplié par le gris de repli (≈ ×1/4,7) ; aucun nom de classe ; incompatible avec les textures |
| d) `KHR_materials_variants` | Cible (C4) | Change l'écrivain de cgmesh ; prise en charge par les visionneuses [H] |
| e) Provenance propagée paramètre par paramètre jusqu'aux faces | Écartée en entier ; la version réduite devient C1 | Toucherait une quinzaine de modules ; les membres de colonne et les bandes d'entablement suffisent |
| f) Un nœud glTF par pièce | Écartée | Plus de 1000 nœuds ; change l'écrivain ; coût de rendu |

## 5. Décisions de l'utilisateur

- Piste a), **généralisée** : les ids servent à texturer les éléments, à regrouper par source
  bibliographique, à la vue par statut et à la vue par matière.
- **D1** : un paramètre porteur déclaré par pièce pour la vue par défaut ; le jeu exact des sources
  ou des statuts pour la vue détaillée. En vue porteur, chaque pièce reçoit exactement une source :
  **toutes les pièces d'une même source partagent un matériau**, comme demandé.
- **D5** : l'héritage suit le code (colonnes dérivées → `columns.*`).
- **D7** : `cgarchi-cli` d'abord, sinaia ensuite.
- **D2** (2026-12-22) : mesuré > lu > déduit > restitution > convention > manquant.
- **D3** (2026-12-22) : une teinte stable par source, gris nommé « sans source », une couleur commune aux
  classes multi-source.
- **D4** (2026-12-22) : les paramètres de placement ne comptent pas parmi les clés d'appui.
- **D10** (2026-12-22) : les douze groupes du §6.1.

Inscrites au registre §10.26 de `classical_orders_implementation.md` (MT-1 à MT-4), avec D9 (palettes en
code, MT-5) et D16 (refus d'une clé absente, MT-6), qui suivent le plan.

## 6. Architecture retenue

```text
famille ─► L0 étiquettes propres à la famille
             temple : TempleMeshPart / TempleAddress      [existe]
             grammaires : MeshPart{terminal, tag, symbole} [symbole à ajouter, G1]
             acanthe : CapitalPiece ; colonnade : à conserver [G3]
        ─► L1 vue propre à la famille : étiquette → clé de classe
             ElementView (vers un vocabulaire commun) · ProvenanceView · MatterView
        ─► liste de ClassifiedRange { firstFace, faceCount, key }  ◄── contrat générique
        ─► L2 palette générique : clé → fabrique de Material (couleur | PBR | texture), needsUV
        ─► L3 application générique : ApplyClassMaterials(Mesh&, ranges, palette)
             (+ génération d'UV si needsUV, C2)
```

**Le contrat générique se place entre la vue et l'application, pas dans l'étiquette.** En C++17,
les plages passent sous forme de pointeur et de taille :

```cpp
struct ClassifiedRange { unsigned firstFace, faceCount; std::string key; };
void ApplyClassMaterials (Mesh &, const ClassifiedRange *ranges, std::size_t count, const MaterialPalette &);
```

- **L0.** Chaque famille garde son étiquette. `TempleAddress` reste celle du temple : elle n'est pas
  trop spécifique, tant qu'aucune signature de L2 ou L3 ne la nomme. On ne stocke pas d'étiquette
  par face : cela coûterait environ 46 Mo [E] pour une information déjà portée par les plages. En
  C1, les membres se stockent par gabarit de pièce et se réappliquent par décalage.
- **L1.** Interface `PieceView` propre à chaque famille : `ClassOf(étiquette)` et `Classes()`
  (pour la légende). Les clés sont stables et préfixées : `element:colonne`, `source:P`,
  `source:P+Or`, `statut:convention`, `matiere:marbre-pentelique`. La vue ignore les couleurs ; la
  palette ignore les étiquettes.
- **L2.** Une clé est associée à une fabrique qui rend un `Material` neuf, puisque le `Mesh`
  possède ses matériaux. Une clé absente de la palette est refusée et nommée, ou envoyée vers un
  repli nommé, jamais vers le gris silencieux (D16). La palette des sources est **générée à partir
  de `MonumentData::sources`** : le Parthénon cite P, Or, F…, la grammaire `doric-temple/v2` cite
  V, C, H (D3 révisée).
- **L3.** Un matériau par classe rencontrée, nommé par sa clé, et un id par face, en O(F) sur un
  vecteur déjà alloué. La vue `none` n'appelle rien.
- **Ajouter une vue** revient à écrire une classe de vue, une palette et son enregistrement dans la
  CLI, sans toucher L2 ni L3 (critère M5).

**Vocabulaire commun des groupes d'éléments (D18).** Colonne, entablement, degré, mur, couverture,
plafond, ornement, sculpture, pierre, verre… Chaque famille a sa table et sa palette ;
une clé commune à deux familles a la même teinte partout (registre MT-30). La **provenance reste propre aux familles
documentées** : monuments, et `doric-temple/v2` si son `MonumentData` est exposé (D20).

Fichiers proposés, tous dans cgarchi :
- `classical_material_palettes.{h,cpp}` : `ClassifiedRange`, `MaterialPalette`, `ApplyClassMaterials` ;
  ce fichier n'inclut aucun en-tête de famille ;
- `classical_temple_labels.{h,cpp}` ;
- `classical_material_views.{h,cpp}` ;
- `classical_monument_provenance.{h,cpp}` ;
- plus tard, `classical_temple_uv.{h,cpp}`.

cgmesh n'est pas touché tant que D15 n'est pas tranchée.

### 6.1 Vue élément du temple

Regroupement proposé des 58 `TempleElement`, à couvrir en entier et pas seulement pour les éléments
émis par le Parthénon : krépis, colonne, entablement, triglyphe, regula/mutule, architraves
intérieures, frise de la cella, thranos/couronnements, murs et antes, fronton, plafonds,
couverture. C'est une convention (D10). Le `switch` est exhaustif et n'a pas de `default`.

**Exclusions nommées à la granularité de la pièce** : métope, architrave extérieure, corniche,
chapiteau, fût. C1 les rend accessibles, sauf les métopes : la bande de frise est continue derrière
les triglyphes [H].

### 6.2 Textures

| Option UV | Verdict | Coût et risques |
|---|---|---|
| U1 — projection par élément après l'assemblage (cylindre pour les colonnes, boîte pour les blocs), en mètres, avant `BuildCreaseSplitMesh` | Recommandée (C2) | Coût moyen, O(F) ; ≈ 70 Mo transitoires ; GLB plus lourd d'au moins 17 Mo [E] ; les coutures dédoublent des sommets |
| U2 — UV calculés dans chaque constructeur | Écartée | Une quinzaine de modules ; touche la géométrie de référence |
| U3 — projection triplanaire au rendu (cgre) | Complément éventuel | N'atteint pas le GLB |
| U4 — PBR par matière, sans image | Palier intermédiaire (C3) | Ni UV ni image |

Avec des UV, `SplitVerticesByUVSeams` renumérote les sommets. Les comparaisons par préfixe de
sommets ne valent alors plus en mode texturé.

Images dans le GLB (changement générique dans cgmesh, D13) :
- T1 : embarquer les octets du fichier source, sans réencodage ([V] C3 : l'image désigne une vue de
  tampon, sans `uri` ; l'écrivain de tinygltf la sérialise par référence et n'emploie pas `as_is`) ;
- T2 : vendre `stb_image_write` ;
- T3 : `.gltf` avec des URI externes.

Le dépôt ne contient aucune texture de marbre (D12).

## 7. Configurations du temple classique

**Réponse : oui pour la vue élément ; oui pour la provenance, à condition d'indexer la table par
variante de document.**

| Configuration | Adresses | Vue élément | Provenance |
|---|---|---|---|
| Héphaïsteion | Mêmes types, autre ensemble d'éléments (`Interior*`, `Epicranitis*`, `Extension*`…) [M] | Stable si le regroupement couvre les 58 éléments | Table propre à la variante de bloc (`cella` au lieu de `cellaPlan`/`prostylePorches`, `interior` au lieu de `naosColonnade`, `eastCeiling`/`flankCeilings` au lieu de `ceilings`). Les colonnes de porche lisent `cella.porchColumn*` (`classical_monument.h:1232-1235`) |
| Arès | `KrepisStep` seul [M] | Une classe | Facile |
| Intérieur ou extérieur | Sous-ensemble. Les tranches du comble changent de rang (`classical_temple.h:230-232`) | Inchangée | Inchangée |
| Raffinements activés ou non | Mêmes adresses, dans le même ordre (`classical_temple.h:626-627`) | Inchangée | Inchangée |
| Nombre de colonnes | Les rangs changent avec les comptes (DG-4) | Inchangée | Inchangée |
| `ParameterizedGreekTemple` | N'expose que `Monument` et `Interior` ; ses plages sont jetées | Après C5 | Après C5 |
| Grammaire `doric-temple/v2` | Chaque pièce porte sa `TempleAddress` en étiquette (`shape_grammar_temple.cpp:520-645`) | Même vue que le monument | Possible : l'adaptateur reconstruit un `MonumentData` avec statuts et sources (`:167-249`), mais cet objet est détruit avec la dérivation (D20) [H] |

Les plages n'ont pas besoin d'être stables : on les relit à chaque construction. Seule la clé de
classe doit l'être. **Une vue indexée par rang (« colonne n° 3 ») n'est pas stable : elle est
exclue nommément.** Les éléments communs aux deux variantes (`LongWall`, `CrossWall`, `Anta`,
`PorchArchitrave`) sont lus dans des blocs différents (`classical_temple.cpp:1481-1529`), d'où une
table indexée par (élément, variante).

## 8. Autres familles de cgarchi

**Réponse : oui pour les familles dont les pièces restent séparées, une fois le contrat L3
généralisé et les plages conservées. Pour le gothique, la granularité s'arrête par construction à
« pierre / verre ».**

| Famille | Identité produite | Perdue à l'assemblage ? |
|---|---|---|
| Tholos (grammaire tholos/v2) | `MeshPart` étiqueté de la matière de chaque face (`TholosFaceMatters`, TH-36). Le terminal `tholos.revolution` sert à au moins six pièces (stylobate, marche, autel, toit, socle, fleuron) : l'étiquette donne leur matière, pas leur rôle | Non pour la matière : `ApplyTholosMaterials` la lit avant `MoveInto` [V] |
| Grammaire de colonnes | Trois terminaux (tour, volutes, acanthe) ; `member` par sommet du profil | Oui, par `MoveInto` (`shape_grammar_column.cpp:~624`) |
| Acanthe et chapiteaux | `CapitalPiece{kind ∈ 8 familles}` (`classical_acanthus.h:22-66`) | Oui : `AppendOrnament` ne recopie que la géométrie (`parameterized_classical.cpp:236-259`) |
| Colonne et colonnade isolées | Colonne, entablement, ornements (`OrnamentKind`, 10 sortes) | Oui : `AssembleColonnadeMesh` ne garde pas les plages (`:383-423`) |
| Rose par grammaire | Rôles `Eye`, `Compartment`, `Spandrel` en 2D ; une seule pièce 3D | Par construction : la pierre est une réunion de régions avant extrusion, et le verre n'est pas maillé |
| Remplage, microarchitecture | Plaque, barres, perles ; identifiants de courbes | Par construction : réunions Clipper et isosurface |
| `style.stone.textureType` (gothique) | Déclaré dans le schéma | Lu puis ignoré : « not modelled by the generator » (`parameterized_gothic_json.cpp:705-709`) [V]. Candidat naturel pour une clé de matière |

Point d'ancrage commun aux grammaires : `shape_grammar::MeshPart { terminal, std::any tag, plages }`
(`shape_grammar_core.h:96-102`) [V]. Il lui manque le symbole de la règle qui a émis la pièce.
`Expand` le connaît (`shape_grammar_core.cpp:418`), mais `Body` ne le transmet pas (`:286-291`).

## 9. Plan incrémental

Périmètre du MVP : le Parthénon, pour la provenance et la vue élément du temple. Les autres
documents sont refusés nommément pour la provenance. La vue élément couvre tous les documents
monument.

| Étape | Contenu | Critère réfutable |
|---|---|---|
| M0 | Décisions D2, D3, D9, D10, D16 inscrites au registre (§10.26 de `classical_orders_implementation.md`) et dans `debt_cgarchi.md` ; test vérifiant que les ids survivent à `BuildCreaseSplitMesh` ; sonde de contiguïté des faces par membre | Le test échoue sur un mutant qui remet les ids à `MATERIAL_NONE` |
| M1 | L2 et L3 génériques (`ClassifiedRange`, `MaterialPalette`) ; la vue temple produit les plages classées | GLB identique à l'octet en `none` ; id exact sur chaque face ; nombre de matériaux = nombre de classes rencontrées ; clé absente refusée (détecteur validé sur une palette amputée) ; les en-têtes de L2 et L3 n'incluent pas `classical_temple.h` (détecteur validé sur un en-tête qui l'inclut) ; test de contrat avec une famille fictive à deux plages |
| M2 | Table des clés d'appui indexée par (`TempleElement`, variante de bloc), héritage compris ; seule la variante Parthénon est remplie | Tout élément émis a une entrée ; toute clé est consommée par sa partie ou par une partie héritée déclarée (détecteur validé sur une clé inventée) ; l'Héphaïsteion est refusé en nommant la variante `cella` (mutant : retirer la variante de l'index fait passer le test au rouge) |
| M3 | `ProvenanceView` (porteur et jeu exact) ; palettes statut et source, générées depuis `MonumentData::sources` | ≤ 10 classes en vue porteur-source ; les classes du jeu exact égalent un calcul indépendant fait depuis le JSON ; la colonne de porche contient une clé `columns.echinus*` ; une source inconnue du code produit une clé sans modification |
| M4 | Commande `cgarchi-cli monument <nom> --glb <out> --view …` (à créer, D22) | `glbinfo.py` relève N primitives et N matériaux nommés par leur clé ; `--view none` identique à l'octet |
| M5 | `ElementView` sur les 58 éléments | Aucun fichier de M1 à M3 modifié, hors enregistrement dans la CLI ; pour 3 documents × {intérieur, extérieur}, chaque plage reçoit une clé présente dans la palette ; le Parthénon raffiné garde les mêmes classes |
| C1 | Membres sous la pièce (colonne, anneau d'entablement) | Toute face de colonne a un membre ; la somme par membre égale le nombre de faces du gabarit |
| C2 | UV U1 | `none` inchangé ; `TEXCOORD_0` présent ; aucun UV non fini ; densité de texels à ±1 % |
| C3 | Palette matière : U4, puis images (T1, T2 ou T3) ; palette source texturée possible | Validateur glTF ; l'image embarquée est identique à l'octet à son fichier source |
| C4 | `KHR_materials_variants` (cgmesh) | Prise en charge vérifiée dans les visionneuses visées |
| C5 | sinaia : paramètre « Vue » sur `ParameterizedGreekTemple` (garder `build.parts`), puis toute forme du catalogue | — |
| G2 | `cgarchi-cli grammar --view element` (temple, colonne, rose) | Nombre de primitives = nombre de classes rencontrées ; `--view none` identique à l'octet |
| G1 | Symbole de règle dans `MeshPart` ; décision sur `MoveInto` (D19) | GLB identiques à l'octet (sha256) pour les 5 grammaires embarquées ; la tholos par défaut expose les symboles de ses 15 pièces |
| G3 | Plages conservées dans `ParameterizedTholos`, `BuildColumnGrammarMesh`, `AppendOrnament` et `AssembleColonnadeMesh` | Pour chaque famille, la somme des faces des plages égale les faces du maillage |
| G4 | Gothique : classe « pierre », puis `textureType` → clé de matière | L'avertissement « ignoré » du lecteur n'est retiré que si la clé est réellement consommée |

Ordre : M0 à M5, puis G2 avant G1 (G1 ne sert qu'à la tholos), puis G3 et G4. Les étapes C
s'intercalent selon le besoin de textures.

### Journal de prédictions

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| M0 | Les ids survivent à `BuildCreaseSplitMesh` | test + mutant | [M] Oui : `TEST_cgmesh_crease_normals.split_mesh_keeps_the_material_of_each_face`, 12 triangles sur 12 portent l'id de leur face source (deux matériaux et `MATERIAL_NONE`, 8 → 24 sommets) ; matériaux recopiés (nom, couleur, objet distinct). ROUGE sous deux mutants du produit : ids remis à `MATERIAL_NONE` dans `SplitVerticesByCornerNormals` (10 échecs), puis dans `Triangulate` (8 échecs) | Aucun | [V] `Triangulate` émet dans l'ordre des faces source n − 2 triangles par polygone convexe et recopie l'id ; `SplitVerticesByCornerNormals` ne réécrit que les indices de sommets. Polygone concave (glutess) non couvert par le test |
| M0 | Les faces d'un gabarit de colonne sont contiguës par membre [H] | sonde | [M] Non pour le fût et l'abaque, oui pour les 6 autres membres. Sonde temporaire sur `BuildGreekDoricColumnMesh` (péristyle, angle, porche est) : chaque bande du tour forme une plage, dans l'ordre du profil ; les deux éventails de fermeture sont entrelacés en fin de gabarit, d'où 321 plages pour le fût et pour l'abaque (péristyle, 29 520 faces, 320 secteurs ; porche : 281 plages, 26 880 faces). 8 bandes sur 47 sont à cheval sur deux membres : 7 plates (marches), 1 inclinée (dernier annelet → échine, 640 faces) | Prédiction fausse pour 2 membres sur 8 ; la règle d'attribution d'une bande à cheval change les comptes (gorgerin 680 ou 1 280 faces, abaque 1 600 ou 960) | [V] `LatheColumnProfile` pousse les deux éventails dans la même boucle (`classical_lathe.cpp:581-586`). L'attribution des bandes à cheval n'est pas portée par le code : elle reste à fixer pour C1 |
| M1 | `none` : GLB identique à l'octet | sha256, `check_monument_commands.py --opus` (M4) | [M] Oui : `cgarchi-cli monument <nom> --view none` égale `opus --monument <nom>`, qui n'appelle aucun module de matériaux, pour les trois monuments, complets et `--exterieur` (6 comparaisons) | Aucun | [V] La vue `none` n'appelle rien |
| M1 | Affectation < 5 % du temps de `BuildMonumentMesh` [E] | chronométrage Release | [M] Non : 19 %, soit 18 à 19 ms pour 95 à 101 ms, destruction du maillage précédent exclue (Parthénon, 2 873 562 faces, 864 plages, MSVC, médianes de 5, 5 exécutions ; `TEST_cgarchi_classical_temple_labels.DISABLED_assignment_cost_on_the_parthenon`) | Prédiction fausse, d'un facteur 4 environ | [M] Sonde temporaire : `Mesh::IncrementRevision` seule, appelée une fois par face, prend 17 à 21 ms, soit la quasi-totalité ; le classement des plages, 0,02 ms. [V] `SetFaceMaterialId` avance un compteur atomique global à chaque face, et `Mesh` n'a pas d'écriture par plage |
| M2 | 30 à 40 éléments distincts émis par le Parthénon [E] | énumération des `parts` | [M] 37 éléments sur 864 plages ; 13 sur 653 plages pour le temple extérieur (`MonumentExterior`). Assertions de `TEST_cgarchi_classical_monument_provenance.every_emitted_piece_of_the_parthenon_has_one_entry_and_no_entry_is_idle` | Aucun | [V] 13 éléments viennent de la krépis, des colonnes, de l'entablement, du fronton et de la couverture ; les 24 autres, de `cellaPlan`, `prostylePorches`, `naosColonnade` et `ceilings`. La table a 39 entrées : `CeilingBlock` et `CeilingSlab` en ont une par paire de côtés (MT-11) |
| M2 | 20 à 25 éléments de plus pour couvrir l'Héphaïsteion [E] | énumération des `parts` | [M] 21 de plus : l'Héphaïsteion émet 36 éléments sur 507 plages, dont 15 communs avec le Parthénon | Aucun, mais le compte minore le travail | [V] Des 15 éléments communs, 7 sont construits par d'autres blocs dans cette variante (`LongWall`, `CrossWall`, `Anta`, `PorchArchitrave`, `PorchColumn`, `CeilingBeam`, `CeilingSlab`) : ils demandent aussi une entrée propre, soit 28 entrées à écrire |
| M3 | ≤ 10 classes en vue porteur-source ; quelques dizaines en jeu exact [E] | `TempleProvenanceView::Classes`, puis GLB de M4 relu par `cgarchi-cli/tests/check_monument_commands.py` au lieu de `glbinfo.py` | [M] Porteur : 8 classes de source (F, O, Or, P, W, Or+P, P+W, sans source), 5 de statut. Jeu exact : 14 classes de source, dont 7 avec « sans-source », et 7 de statut. Sur 864 plages, assertions de `TEST_cgarchi_classical_material_views.the_classes_of_the_parthenon_are_listed_in_legend_order` ; égales au calcul fait depuis le JSON embarqué (`each_piece_has_the_class_computed_from_the_embedded_json`) | Porteur : aucun. Jeu exact : prédiction fausse, 14 et 7 au lieu de quelques dizaines | [V] Au plus une classe par entrée de la table (39), et les colonnes intérieures héritent toutes de `columns.*`. [M] Aucune pièce n'a un jeu d'un seul statut : la palette donne donc une couleur par ensemble rencontré |
| M4 | N primitives et N matériaux nommés par leur clé ; `--view none` identique à l'octet | `check_monument_commands.py`, relecture du GLB écrit (au lieu de `glbinfo.py`), validée sur 7 GLB altérés, dont deux en position | [M] Parthénon : 8, 14, 5 et 7 primitives et matériaux pour `source`, `source-detail`, `statut` et `statut-detail`, chacun avec la couleur et le nombre de faces de sa légende ; octets de l'accesseur POSITION égaux à ceux de `none` ; largeur de la krépis 33 927,59 mm, celle des cotes du document | Aucun | [V] `BuildCreaseSplitMesh` recopie matériaux et ids (M0) ; l'export écrit une primitive par matériau |
| M5 | Aucun fichier de M1 à M3 modifié | md5 des fichiers avant et après le lot | [M] Aucun : `classical_element_view.{h,cpp}` et leur test sont neufs ; hors d'eux, seuls `cgarchi-cli/main.cpp` (deux fabriques et une ligne de `kMonumentViews`), son README et `check_monument_commands.py` changent. Classes rencontrées, complet / `--exterieur` : Parthénon 12 / 7, Héphaïsteion 11 / 6, Arès 1 / 1 ; Parthénon raffiné (extérieur, sans sima ni couverture) : 6, les mêmes que sans raffinement, pièce par pièce | Aucun | [V] La vue ne lit que l'élément de l'adresse ; `TemplePieceView`, `ApplyClassMaterials` et la table de la CLI suffisent |
| G2 | Nombre de primitives = nombre de classes rencontrées | `cgarchi-cli/tests/check_grammar_view_commands.py`, relecture du GLB écrit | [M] Oui : `doric-temple/v2` 9 classes (6 sans cella), `colonne-cinq-ordres/v2` 1 (toscan), 2 (ionique : corps tourné et volutes) ou 2 (corinthien avec ornement : corps tourné et acanthe), `rose-roue/v2` et `rose-zones/v2` 1. Matériaux, couleurs et faces de la légende retrouvés dans le GLB ; octets de POSITION égaux à ceux de `none` | Temple : le test attendait 8 classes avec cella, il y en a 9 | [V] La cella in antis pose deux frises de porche (`PorchFrieze`), donc `element:frise-cella`, oubliée dans l'attente |
| G2 | `--view none` : GLB identique à l'octet | sha256, binaire d'avant le lot (`--reference` du même script) | [M] Oui : 11 cas sur les 6 grammaires embarquées, matières de la tholos et de l'église comprises, sans `--view` et avec `--view none` | Aucun | [V] Hors vue `element`, les mêmes appels posent les mêmes matières |
| G1 | Sommets et faces inchangés pour les 5 grammaires | sha256 | | | |
| G3 | 4 sites, 10 à 50 lignes chacun [E] | `git diff --stat` | | | |
| C2 | GLB plus lourd d'au moins 17 Mo ; sommets exportés + 10 à 40 % [E] | sonde temporaire et relecture du GLB par un script temporaire (au lieu de `glbinfo.py`), Parthénon complet, vue `none`, carreau de 1 m | [M] 85,06 Mo et 2 107 288 sommets sans UV ; colonnes sur un cylindre : 106,96 Mo (+ 21,9) et 2 264 796 sommets (+ 7,5 %) ; colonnes développées : 107,39 Mo (+ 22,3) et 2 278 242 sommets (+ 8,1 %). `TEXCOORD_0` présent, 2 873 562 faces, positions par coin identiques | Poids : aucun. Sommets : prédiction trop haute | [V] Les arêtes vives dédoublaient déjà les sommets par leurs normales, et les coutures d'UV y tombent presque toutes (0,63 % puis 0,27 % de la longueur des arêtes douces des colonnes). Poids : 8 octets d'UV par sommet (18,1 Mo) et 24 octets par sommet ajouté (3,8 Mo) |
| C2 | Mémoire transitoire + ~70 Mo [E] | pic de mémoire engagée du processus (`PeakPagefileUsage`, et non le jeu de travail), un processus par cas, 2 exécutions, MSVC Release | [M] Pic de la chaîne construction → UV → `BuildCreaseSplitMesh` → export : 763 Mo sans UV, 997 Mo sur un cylindre, 1 000 Mo développé, soit + 234 à + 238 Mo. Les UV posés sur le maillage gardent 60 Mo. Temps : pose 0,36 s (cylindre) ou 1,04 s (développé) ; `BuildCreaseSplitMesh` 0,65 → 1,8 s | Prédiction fausse, d'un facteur 3 | [V] `Mesh::SplitVerticesByUVSeams` passe par une `std::map` d'un nœud par couple (sommet, UV), environ 2,2 M de nœuds, et refait positions, normales, couleurs et UV avant de libérer les anciens ; la part de chacun n'est pas mesurée |
| C3 | T1 : tinygltf embarque des octets inchangés (mode `as_is` [H]) | tests de l'export, contrôle de la CLI, relecture du GLB par un script indépendant et par l'importeur du dépôt | [M] Vue `matiere` du Parthénon : 3 matériaux, 3 images, 1 échantillonneur ; chaque image a le sha256 de son PNG et revient pixel pour pixel par `VMeshesIO`. 109,80 Mo, dont 2,84 Mo d'images ; 2 264 794 sommets. Pentélique 766 pièces, Paros 97, Pirée 1. Carreau de 2 m à 1 % près sur Paros et le Pirée, médiane à 10 % près sur le pentélique (colonnes). Vues `element`, `source`, `source-detail` et `statut` identiques à l'octet à leurs GLB d'avant C3 ; `none` identique à `opus`. Validateur Khronos non installé : contrôle structurel seulement | `as_is` n'a pas servi | [V] `TINYGLTF_NO_STB_IMAGE_WRITE` : pas de rappel d'écriture ; `UpdateImageObject` laisse une image qui a une vue de tampon et pas d'`uri`, `SerializeGltfImage` écrit alors `bufferView` et `mimeType`. tinygltf n'écrit pas un facteur blanc, valeur par défaut de la norme |

## 10. Décisions ouvertes

- **D8** — périmètre : Parthénon pour la provenance ; vue élément pour toutes les familles ?
- **D9** — format des clés de classe ; palettes en code (MVP, retenu) ; passer ou non à un fichier JSON (cible).
- **D11** — table des matières physiques par monument (convention ; citer le README quand il en
  parle).
- **D12** — origine et licence des textures.
- **D13** — images dans le GLB : T1, T2 ou T3.
- **D14** — stratégie et densité des UV.
- **D15** — promouvoir un jour la projection d'UV et l'application par plages dans cgmesh (code
  générique).
- **D17** — **tranchée le 2026-12-28 (G2)** : la vue lit `MeshPart::terminal` et `MeshPart::tag` tels qu'ils sont ; ni le noyau ni
  le symbole de règle ne changent (G1). Registre MT-30.
- **D18** — **tranchée le 2026-12-28 (G2)** : clés préfixées `element:`, une palette par famille ; une clé commune à deux familles
  a la même teinte partout. Registre MT-30.
- **D19** — `MoveInto` vide la liste des pièces : changer le contrat (`TakeParts()`) ou copier
  avant l'appel.
- **D20** — exposer ou non la provenance de `doric-temple/v2`.
- **D21** — gothique : accepter « pierre / verre » comme seule granularité.
- **D22** — créer `cgarchi-cli monument` ou étendre d'abord `grammar`, qui garde déjà les pièces.

## 11. Non examiné

- `opus/` et `opus.cli/` : on ignore comment les GLB de référence sont produits.
- L'ordre des faces de `SweepRectangularRing`. (Lus à C2 : `SplitVerticesByCornerNormals`,
  `SplitVerticesByUVSeams`, l'ordre des faces de `LatheColumnProfile`.)
- La prise en charge de `KHR_materials_variants` par les visionneuses.
- Le rendu PBR texturé de 2,9 M faces dans sinaia ; la transmission des matériaux à travers cggraph ;
  la mémoire WASM de maker.
- `gothic_rose.cpp` (chemin hors grammaire), `gothic_microarchitecture_tubes`, le détail de
  `fuseBarsOnPlate`.
- L'accès réel au `MonumentData` de l'adaptateur `doric-temple/v2` après la dérivation.
- Les commandes `column` et `colonnade` de `cgarchi-cli` ; les scripts `*_from_readme.py`.
- Les valeurs de l'Héphaïsteion et de l'Arès : seuls les noms de blocs ont été relevés.
- Aucun build, test ni mesure de temps ou de mémoire. Les charges viennent du plan P9d.

## 12. Suite

L'implémentation passe par l'agent `developer`, étape par étape à partir de M0, puis par une revue
de code obligatoire. Les points [H] sont levés par exécution, en M0 et au début de chaque étape
concernée, pas par lecture.
