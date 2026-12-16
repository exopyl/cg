# Faisabilité : grammaire de colonne des cinq ordres en `.grammar`

Date : 2026-12-16. Statut : **piste B retenue par l'utilisateur le 2026-12-16, plan figé (§9).**
Rôle : `architect`, en lecture seule (aucun fichier modifié, aucun build, aucun test lancé).
Périmètre : `src/cgarchi`, et les consommateurs de la grammaire de colonne dans tout le dépôt.

Statuts des affirmations :
- **[V]** vérifié par lecture, avec sa référence ;
- **[M]** mesuré par une commande de lecture nommée (`wc`, `grep`) ;
- **[E]** estimé, avec sa méthode ;
- **[H]** hypothèse, avec ce qui la lèverait.

Un inventaire par `grep` est un **minorant** : les indirections, les macros et les chaînes construites lui échappent.

Méthode imposée, non rediscutée ici : porter la grammaire de colonne (`grammar/v2`, `vignole-column`) vers le langage `.grammar` du noyau `shape_grammar_core`, avec une bibliothèque de terminaux dédiée, puis retirer l'ancienne voie.

---

## 0. Résumé

- La grammaire `grammar/v2` n'est pas une grammaire de volumes. Elle concatène des bandes le long de Z en lisant les données d'auteur, pose six ancrages, puis fait **un seul tour** à la clôture. Le noyau `.grammar` dérive des volumes placés par translation : il n'a ni curseur 1D, ni état mutable, ni opérateur de découpage (§1.3).
- L'écart se franchit **sans nouvelle sorte de forme**, en chaînant des **objets de profil immuables**, un par bloc : `colonne.bloc(p1, "base", …) -> p2`. Cette construction ne demande que des mécanismes existants : objets [A-8], alternatives gardées, ancres. Elle se heurte toutefois à deux contraintes héritées du noyau : la multiplicité des liaisons, et l'absence de canal de sortie autre que le puits (§2).
- Chaque nombre du profil reste calculé par le code C++ actuel, dans le même ordre. La parité au bit des profils est donc acquise **par construction** ([H], levée en C1). Deux catégories cassent par nature l'égalité à l'octet des maillages : le signe des zéros dans le puits, et l'aller-retour en texte des paramètres réels. Elles sont exclues nommément du critère (§4.2).
- Je recommande la piste **B** (§4). Coût : 5 lots, 2,75 à 5 jours calendaires [E].

---

## 1. Cartographie de l'existant

### 1.1 Ancienne voie : fichiers et volumes

| Élément | Chemin | Volume |
|---|---|---|
| Grammaire | `src/cgarchi/data/grammar_vignole_column.json` | 126 lignes [M] |
| Structures, chargeur, export | `src/cgarchi/classical_grammar.{h,cpp}` | 212 + 1 318 lignes [M] |
| Interprète du profil | `src/cgarchi/classical_grammar_column.{h,cpp}` | 61 + 280 lignes [M] |
| Texte embarqué | `src/cgarchi/classical_grammar_data.h`, plus le fichier généré par `src/cgarchi/CMakeLists.txt:51-63` | 10 lignes [M] |
| Clôture et cotes | `src/cgarchi/parameterized_classical.cpp:206-249` (`BuildClassicalColumnMeshFromGrammar`) et `:293-331` (`ComputeClassicalColumnLevelsFromGrammar`) | ~95 lignes [V] |
| Schémas | `src/cgarchi/schemas/grammar-v1.schema`, `grammar-v2.schema` | 68 + 70 lignes [M] |
| Tests propres | `test/tu_cgarchi_classical_grammar_{column,json,sources,v2}.cpp`, `test/classical_grammar_test_support.h` | 1 130 + 931 + 307 + 296 + 359 = 3 023 lignes [M] ; 22 + 27 + 9 + 7 = 65 `TEST` [M, `grep -c ^TEST`] |

Documents de plan de cette grammaire [V] :
- `plan_implementation_orders.md:115-125` : décisions D-G1 à D-G11. D-G4 fixe les deux phases d'environnement, D-G5 les gardes JSON structurées, D-G11 l'interdiction de toute cote calculée.
- `plan_implementation_sources.md:132-185, 211-213` : passage à `grammar/v2` multi-source, lot E4.
- `src/cgarchi/docs/shape_grammar_feasibility.md:533-539, 556, 650` : Q11. La grammaire y est « conservée ; migration éventuelle (sorte `Profile`) hors de ce plan ».
- `src/cgarchi/docs/cga_grammar_feasibility.md:167-196` : `stack_z` n'est pas un `split`.
- `src/cgarchi/docs/temple_grammar_plan.md:142` : la grammaire de colonne est hors du périmètre du temple.

Le contournement par la grammaire est **le chemin de production**, pas une option.
- `BuildColumnProfile` et `BuildEntablatureProfile` sont définis dans `classical_grammar_column.cpp:262-278`. Ils appellent `DeriveColumnProfile (ColumnGrammar (order.source), …)` [V].
- `BuildClassicalColumnMesh` (`parameterized_classical.cpp:251-258`) et `ComputeClassicalColumnLevels` (`:287-291`) font de même [V].

### 1.2 Opérations de `grammar/v2` et leur équivalent `.grammar`

Légende de la colonne « Équivalent » :
- **existant** : le langage le fait déjà ;
- **bibliothèque** : à mettre dans la bibliothèque `colonne` ;
- **noyau** : extension du noyau ;
- **perdu** : sans équivalent, consigné en dette.

| Opération `grammar/v2` | Définition et usage | Équivalent `.grammar` | Statut |
|---|---|---|---|
| `stack_z` (`Op::StackZ`) | `classical_grammar.h:37` ; interprète `classical_grammar_column.cpp:183-208` ; règles COL-1 (`grammar_vignole_column.json:16-33`), SHAFT-1 (`:44-51`), ENT-1 (`:71-80`). Concaténation : chaque enfant avance `assembler.Y ()` | Suite d'étapes d'un corps de règle, exécutées dans l'ordre du texte (spécification §7). L'accumulation passe par des **objets de profil chaînés** : chaque terminal reçoit l'objet précédent et en rend un nouveau, `-> pN`. L'immuabilité est imposée par [A-8] (`temple_grammar_language.md:234-241`) | existant pour la séquence ; bibliothèque pour l'accumulation |
| `split_from_data` (`Op::SplitFromData`) | `.cpp:209-224`. Énumère les membres d'un bloc, filtrés par `MemberFilter` (`All`, `InModule`, `OutsideModule`, `classical_grammar.h:39, 88-89`), ordre inversé (`reverse`, `:81`). Règles BASE-1, BASE-2, BLOCK-1 (`json:35-69`) | Interne au terminal `colonne.bloc(p, "<clé>", "<filtre>")`. L'énumération des membres n'est plus visible dans la grammaire. Une énumération par `each` ne peut pas chaîner d'objet : une liaison dans une boucle est refusée, `ancre-dupliquee` (`shape_grammar_core_language.cpp:1647-1649`) [V] | bibliothèque ; visibilité perdue (Dt-58) |
| `select` (`Op::Select`, `SelectCase`) | `.h:66-70` ; `.cpp:225-235` ; règle COR-1 (`json:82-98`). Un select sans cas applicable est une faute (`.cpp:230`) | Alternatives d'une règle, la première dont la garde est vraie (spécification §6, l. 295-298). Différence : aucune alternative vraie ne produit **rien, sans faute**. La dernière alternative doit donc rester non gardée | existant |
| `insert profile.member` (MEM-1) | `.cpp:53-57, 236-242` | Interne à `colonne.bloc` | bibliothèque |
| `insert profile.shaft` (enfant de SHAFT-1) | `.cpp:45-51`. Lit l'ancrage `shaftFoot`, appelle `detail::AppendShaft` | Terminal `colonne.fut(p, pied)`. Le pied est un champ d'ancre (`p2.haut`) de l'objet de la base dans le module | bibliothèque |
| `mark` (`Child::Kind::Mark`, `Anchor` à 6 valeurs) | `.h:41, 55` ; `.cpp:192-197`. Six ancrages `pedestalTop` … `entablatureFoot`, lus par `ComputeClassicalColumnLevelsFromGrammar` (`parameterized_classical.cpp:306-329`) | Champs d'ancre numériques des objets (`pN.haut`), avec l'arrondi du producteur (spécification §8.3, C-4). La sortie vers le C++ demande un canal : voir §2, contrainte K3 | existant pour la lecture ; noyau ou convention pour la sortie |
| Garde `when` sur un enfant | `.h:61` ; `.cpp:189` | Symbole gardé, avec une alternative de **passage** `colonne.passe(p) -> pN`. Un objet ne peut pas être choisi par un `if`, LOW-c de U-12 (`temple_grammar_plan.md:50`) [V] | existant ; un terminal de passage dans la bibliothèque |
| Gardes `param`, `eq`, `not`, `all`, `any` | `.h:42-51` ; `classical_grammar_column.cpp:90-126` | Expressions `==`, `not`, `and`, `or` sur des paramètres `enum` ou `int` (spécification §3, l. 147-156) | existant |
| `has_block`, `has_data` (volute, flutes, acanthus) | `.cpp:122-123` ; `classical_grammar.h:150-153` ; clés utilisées : `corniche_mutules`, `corniche_denticules`, `volute`, `acanthus` (`json:87, 92, 111, 118`) [V] | Champs d'ancre d'un constructeur `colonne.ordre(source, ordre) -> od` (`od.mutules`, `od.volute`…), lus dans les gardes (spécification §6, l. 299). Un `has_block` sur un bloc en lacune rend aujourd'hui l'assignation inadmissible (`classical_grammar.h:157-159`) : ce cas devient un refus du constructeur ou du bloc | bibliothèque ; perte de généralité, D-G6 (Dt-59) |
| Étapes `close` (CLO-1 à CLO-3) | `.h:91-96` ; exécution `parameterized_classical.cpp:226-245` ; `json:106-124` | Règles gardées après le profil : `colonne.tour(p)`, `colonne.volutes(p)`, `colonne.acanthe(p)`, qui émettent des pièces dans le puits | bibliothèque |
| Deux phases D-G4 (profil, puis clôture) | `classical_grammar_column.h:30-42` ; `RequireClose` `.cpp:28-34` | Sans objet : tous les paramètres sont globaux. La raison de D-G4 (`BuildColumnProfile (order, ColumnOptions)` sans réglages) est traitée par le contexte (QC-2) | disparaît |
| `BandOverride` | `classical_profile.h:250-255` ; appliqué dans `ProfileAssembler::AppendMember` (`classical_profile.cpp:433-436`) ; seul producteur `OrnamentBackOverrides` (`classical_entablature.cpp:13`), seul appel `:47` [V, grep] | Une liste (bloc, membre, saillie) ne s'exprime pas en paramètre texte. Recommandé : `BuildEntablatureProfile` repasse par la séquence C++ (`detail::AppendEntablature`, `classical_profile.cpp:481-491`). Son seul consommateur est la colonnade, réservée à Vignole (`parameterized_classical.cpp:471-474`) [V] | hors grammaire (Dt-60) |
| Axiome alternatif | Paramètre `axiom` de `DeriveColumnProfile` (`classical_grammar_column.h:57-59`), utilisé par `BuildEntablatureProfile` (`.cpp:276-277`) [V] | Le noyau ne dérive que depuis l'axiome (`Derive`, `shape_grammar_core.h:154`) [V]. L'équivalent est un paramètre `partie` ou `sortie` qui garde les règles | existant (par paramètre) |
| `Limits` (`maxDepth` ≤ 64, `maxShapes` ≤ 100 000, 1 024 règles) | `classical_grammar.h:32-35, 106-110` | Limites du noyau : profondeurs 64 au chargement, 10⁷ développements, 10⁶ exécutions de terminaux, 2²⁴ faces (spécification §7) | existant |
| Disponibilité au chargement (`OrderAvailability`, 64 assignations) | `classical_grammar.h:115-128, 160` ; contrôle `.cpp:153-168` | Aucun contrôle au chargement. Le refus a lieu à la dérivation, au premier bloc en lacune atteint. La garantie statique est remplacée par un test exhaustif sur le domaine discret embarqué (QC-6) | perdu, compensé par un test (Dt-55) |
| Refus de la grammaire au chargement (terminal hors contexte, bloc absent atteignable, lathe gardé…) | `classical_grammar.h:173-194` | Seule une partie existe : noms, genres, arités et unités sont vérifiés par le registre. Le reste devient des refus `primitive` à la dérivation | partiel (Dt-55) |
| Trace `Derivation::trace` (`rule`, `address`, `block`, `member`, `y0`, `y1`) | `classical_grammar_column.h:15-25` ; émise `.cpp:240-244` ; consommée par `cgarchi-cli column --trace` (`cgarchi-cli/main.cpp:242, 302-318`) | Aucune trace dans le noyau. Une trace de bibliothèque reste possible, par le contexte | perdu par défaut (QC-4, Dt-57) |
| `units: "module-parts"` | `json:4` ; échelle `module / partsPerModule` (`parameterized_classical.cpp:136-139`) | L'échelle est calculée en C++ dans le terminal de tour. `module` est un paramètre `real` | bibliothèque |
| `data` (5 marqueurs), `covers` (5 ordres) | `json:5-13` | Domaines des paramètres `enum source { … }` et `enum ordre { … }`. Une source ou un ordre absent devient `parametre-domaine` ou un refus du constructeur | existant |
| Export `grammar/v2` (`ExportGrammarJson`) | `classical_grammar.h:201` | Aucun équivalent nécessaire : le texte `.grammar` est la source | perdu sans regret |

### 1.3 Écart de modèle géométrique

- **Colonne** [V] : un profil 2D, des sommets `(y, anneau)` dont l'anneau est un cercle, un carré ou un carré concave (`classical_profile.h:225-240`). Il est obtenu par concaténation de bandes, avec fusion des sommets consécutifs identiques (`ProfileAssembler::Push`, `classical_profile.cpp:416-425`). La géométrie 3D naît d'**un seul tour** (`LatheColumnProfile`, `classical_lathe.cpp:127`), puis s'y ajoutent les volutes et l'acanthe.
- **Noyau** [V] : la seule sorte de forme est `Volume`, un repère réduit à une translation (`shape_grammar_core_library.h:59-88`). Chaque terminal émet des pièces maillées, ajoutées au puits par `float(double(v) + t)` (`shape_grammar_core.cpp:194-196`).

Conséquences, évaluées honnêtement :
1. **Une bande ne peut pas être une pièce.** Tourner chaque bande à part donnerait des coutures, des sommets dupliqués et une perte de la fusion de `Push` : un autre maillage. Le profil doit donc s'accumuler hors du puits, dans des objets, et le tour se fait une fois.
2. **Le noyau n'a pas de curseur.** La cote courante vit dans l'objet de profil, pas dans le repère. La grammaire ne voit les cotes que comme des champs d'ancre en lecture.
3. **La grammaire ne porte que la structure au grain du bloc.** Ce grain est celui où `grammar/v2` prend effectivement des décisions : gardes de zones, corniche, clôture. Au grain du membre, elle ne fait qu'une énumération générique (`split_from_data`). Porter ce grain-là demanderait une sorte `Profil` dans le noyau (piste F), ce que `shape_grammar_feasibility.md:537-539` réserve à une décision ultérieure.
4. **Aucune cote n'est recalculée par l'évaluateur.** D-G11 est tenu de fait, sans être exigé (C-1). Le risque de contraction FMA qui a structuré T4 à T7 (R-FMA, QB-1) **n'existe pas** pour la colonne [V par construction : la grammaire ne transmet que des paramètres et des clés].

### 1.4 Consommateurs de l'ancienne voie

Recherche par `grep` sur les symboles `BuildClassicalColumnMeshFromGrammar`, `ComputeClassicalColumnLevelsFromGrammar`, `ColumnGrammar`, `VignoleColumnGrammar`, `LoadGrammarFromJson`, `ExportGrammarJson`, `DeriveColumnProfile`, `classical_grammar*.h`, `grammar_vignole_column`. Puis sur les points d'entrée publics qui passent par la grammaire, et sur le texte des messages. Hors `build/` et `.agents/` [M, minorant].

| Consommateur | Référence | Ce qui casserait au retrait |
|---|---|---|
| `cgarchi-cli` | `main.cpp:43-45` (inclusions) ; `:231-240` (`LoadGrammar` JSON) ; `:242` (`TraceJson`) ; `:302-318` (`column --grammar`, `--trace`) ; `:397-403` (`levels --grammar`) ; `:440-441` (`data grammar` imprime le JSON) ; aide `:4-9, 92-98` [V] | Les options `--grammar` (JSON) et `--trace`, et la sous-commande `data grammar`. La commande `grammar <id\|fichier>` n'enregistre que la bibliothèque `temple` (`:481-494`) [V] |
| Serveur MCP | `.mcp.json` lance `cgarchi-cli/mcp/cgarchi_mcp.py` ; argument `grammar` des outils de colonne et de cotes (`:269-275, 296-299, 329-358`, description « grammar/v2 ou grammar/v1 ») ; `availability()` renvoie le **texte du refus** de `levels` (`:211-227`) [V] | L'argument `grammar` et le texte des descriptions. Le format du message de refus devient un contrat |
| opus (maquette, planches) | `opus/planches/planches.js:132` extrait « `configuration indisponible : ` » et le pointeur JSON final ; `opus/maquette/src/tests/wasm-generator.test.ts:307, 396`, dont un test sur le moteur réel : `/…configuration indisponible : bloc fut…/` [V] | **Contrat de message** : la sous-chaîne « `configuration indisponible : bloc <clé> : <raison> (<pointeur>)` » doit survivre (QC-5) |
| maker (WASM) | `maker/wasm_api.cpp:70, 298-323` : `shapeWarnings` et `shapeError` par `dynamic_cast` sur `ParameterizedClassicalColumn` et `ParameterizedClassicalColonnade` [V] | Rien si l'API C++ est conservée. Les messages y transitent |
| opus.cli | `opus.cli/main.cpp:472` : `BuildClassicalColumnMesh (settings)` [V] | Rien (même signature) |
| Catalogue et cggraph | `classical_parametric_catalog.cpp:27-28` ; `src/cggraph/nodes/shapes/parametric_shape.cpp:172-178` ; `shape_catalog.cpp:15` [V] | Rien. La surface `Parameter` est figée (H7, `test/tu_cgarchi_classical_column.cpp:351`) et reste inchangée |
| Colonnade | `parameterized_classical.cpp:481` (`BuildClassicalColumnMesh`), `:488` (`BuildEntablatureSection`, puis `BuildEntablatureProfile` à `classical_entablature.cpp:47`) [V] | Le chemin de l'entablement seul, axiome `Entablature` avec `BandOverride` |
| Banc | `bench/bench_classical.cpp:38-72` [V] | Rien. Il sert d'instrument de charge (§2) |
| sinaia, sulina, vecna | `sinaia/CMakeLists.txt:67` lie `cgimg cgmath cgmesh cgnet cgre`, pas `cgarchi` [V]. Aucun lien `cgarchi` ni `cggraph` trouvé pour sulina et vecna [M, minorant] | Non consommateurs |
| API publique propre | `parameterized_classical.h:91-95, 156-158` (`*FromGrammar`) [V] | Supprimée |
| Tests hors grammaire | `tu_cgarchi_classical_shaft_shape.cpp:12-13, 99` (`ColumnGrammar`, `Derivation`) ; `tu_cgarchi_classical_column_sources.cpp:19` (inclusion) [V] | À adapter |
| Commentaires | `classical_acanthus.h:95` ; `classical_profile.h:243-246` ; `classical_orders.h:433` [V] | À réécrire (règle en vigueur) |
| Documentation | `src/cgarchi/README.md`, `cgarchi-cli/README.md`, `opus.cli/README.md` (grep « grammar/v2 ») [M] | À mettre à jour. Les plans historiques ne se modifient pas |

Fonctions de `classical_grammar.h` utilisées **hors** de la grammaire, à déplacer avant le retrait : `OrderHasData` (`parameterized_classical.cpp:272, 276`, dans `ClassicalColumnWarnings`) et `RetainsMember` (filtre de membres, nécessaire à la bibliothèque) [V].

Défaut de traçabilité relevé en passant : `test/tu_cgarchi_classical_grammar_column.cpp:996` renvoie à `debt_cgarchi.md §2.23`. Aucun titre §2.23 n'existe : les sections §2.x s'arrêtent à §2.15 [M, `grep "^###"`].

### 1.5 Données des cinq auteurs

- Elles restent des **données**, embarquées et lues par `ClassicalOrders (source)` (`parameterized_classical.cpp:93`) [V]. D-G2 (« liaison, pas copie », `plan_implementation_orders.md:116`) reste valable : la grammaire désigne un bloc par sa clé.
- **Le temple ne lit aucune donnée externe.**
  - `grammar_doric_temple.grammar` porte ses rapports en `let`, avec des provenances `source V/C/H` (l. 29-31, 51-107) [V].
  - `temple_*.json` sont hors de son périmètre (`temple_grammar_plan.md:131-133`) [V].
  - Ses constructeurs convertissent des arguments nommés en blocs `MonumentData` (DT-3, `shape_grammar_temple.h:12-31`) [V].
  - **La colonne introduit donc un motif nouveau** : un constructeur `colonne.ordre(source, ordre)` qui lie des données embarquées par clé. Ce choix est à inscrire au registre (K-2).
- Transcrire les membres des 25 ordres en `let` (piste écartée, §3) dupliquerait plusieurs centaines de membres. Cela violerait D-G2 et ferait de chaque correction amont une édition de grammaire.
- La disponibilité par source est figée **côté données**, indépendamment de la grammaire, par `TEST_cgarchi_classical_orders_sources.the_availability_matrix_is_frozen_for_the_embedded_versions` (`test/tu_cgarchi_classical_orders_sources.cpp:202`). Ce test donne, pour chaque bloc en lacune, sa raison et son pointeur [V].

### 1.6 Tests actuels et références de parité

| Fichier | Couverture (lue sur les noms et les en-têtes) | Sort |
|---|---|---|
| `tu_cgarchi_classical_grammar_column.cpp` (22 `TEST`) | Profil et maillage égaux à l'oracle codé à la main (`BuildColumnProfileHandCoded`, `classical_profile.cpp:630-651`) sur 36 configurations toscanes et les cinq ordres. Couvre aussi : `select` de la corniche, membres hors module, conflits de plan, terminaux de clôture, gardes de l'ornement, ancrages égaux aux cotes, **empreintes figées de 22 lignes** (`:921-990`, octets des sommets comparés sous MSVC seulement, `:972-974`), points d'entrée publics égaux à la dérivation embarquée [V] | Les empreintes, les ancrages et l'égalité à l'oracle sont **à déplacer** (références de parité) ; le reste disparaît |
| `tu_cgarchi_classical_grammar_json.cpp` (27) | Format, lecteur strict, schéma JSON, refus au chargement, aller-retour d'export, borne de temps `:900` [V, nom de fichier et dette §2.15] | Disparaît avec le format. Les refus du langage sont couverts par les tests du noyau |
| `tu_cgarchi_classical_grammar_sources.cpp` (9) | Chargement par source, table de disponibilité, dérivation si et seulement si disponible, bloc mal orthographié, autre axiome [V] | Remplacé par le test exhaustif de C1 |
| `tu_cgarchi_classical_grammar_v2.cpp` (7) | Marqueurs `data`, alias v1, capacité acanthe, `has_block` sur une lacune, export [V] | La capacité acanthe et `has_block` sur une lacune sont repris dans les tests de la bibliothèque ; le reste disparaît |
| `tu_cgarchi_classical_column_sources.cpp` (16) | Empreintes hors Vignole (`:92-110, 643, 799`), cotes égales au maillage [V] | Conservé, référence de parité |
| `tu_cgarchi_classical_orders_sources.cpp` | Matrice de disponibilité figée (`:202`) [V] | Conservé, référence des refus |
| 43 appels de `BuildColumnProfile` dans 17 fichiers de tests (acanthe, cannelures, volutes, ordres…) [M, grep, hors `HandCoded`] | Profils sous des `ColumnOptions` arbitraires (`shaftFillets`, `fluteSamples`… absents des réglages, `classical_profile.h:144-172`) [V] | Doivent rester verts sans modification : critère de C3 |

**Ce qu'on peut figer comme référence de parité, sans rien écrire de nouveau** :
- les 22 empreintes Vignole et celles des autres sources ;
- la matrice de disponibilité ;
- les 43 appels de profils ;
- le test sur moteur réel d'opus (message).

Pendant la coexistence s'y ajoute la comparaison en mémoire nouvelle voie / ancienne voie sur le domaine discret entier (C1, C2). Elle disparaît au retrait, comme au temple.

### 1.7 Ce qui n'a pas été examiné

- Le corps de `classical_grammar.cpp` (chargeur, passe de disponibilité, 1 318 lignes) : seul l'en-tête a été lu.
- Le contenu des 65 tests de grammaire, au-delà de leurs noms et de quelques en-têtes.
- La présence effective de coordonnées `−0,0` dans les maillages de colonne (réserve R-Z0).
- Le format exact de `GrammarError::what ()`, donc le préfixe que prendraient les messages de refus [H].
- Le comportement du noyau, à l'exécution, pour un même nom d'ancre lié dans deux alternatives d'un même symbole. Le chargeur l'admet : la multiplicité est calculée par symbole (`shape_grammar_core_language.cpp:1622-1656`) [V]. Aucun test existant de ce cas n'a été cherché.
- Le contenu de `OrderData::gaps` et l'ordre des contrôles de `AppendShaft` (congés impossibles).
- `.github/workflows`, les journaux de CI, le code TypeScript d'opus au-delà du `grep`, `maker/web/*`.
- La vitesse actuelle (aucun banc lancé).

---

## 2. Contraintes de conception relevées

Ces contraintes sont inventoriées par lecture des déclarations du noyau et de la spécification, contraintes héritées comprises.

| Réf. | Contrainte | Source | Conséquence pour la colonne |
|---|---|---|---|
| K1 | Un objet est immuable, n'entre dans aucune expression ni aucun `if`, n'est pas un paramètre formel | spécification §5, l. 234-241 [V] | Accumulation par copie, un objet par bloc. Les gardes de zone passent par des alternatives et un terminal de passage |
| K2 | Une liaison `-> a` est refusée dans une boucle, ou dans un symbole de multiplicité > 1. La multiplicité additionne **les sites d'appel de toutes les alternatives** de l'appelant (gardes ignorées) | `shape_grammar_core_language.cpp:1622-1656` [V] | Un symbole qui lie ne doit être appelé que depuis **un seul** site. Le même nom d'ancre peut être lié dans plusieurs alternatives de ce symbole [V, chargeur] |
| K3 | La dérivation n'a pas d'autre sortie que le puits. Un objet ne survit pas à la dérivation, et la convention temple interdit de le mettre dans une étiquette | `shape_grammar_core.h:154` ; `shape_grammar_core_library.h:24-28` [V] | `ColumnProfile`, cotes et conflits doivent sortir par un **contexte** (extension du noyau, QC-2) ou par une copie de valeur dans l'étiquette d'une pièce vide (convention) |
| K4 | Les paramètres arrivent **en texte** (`GrammarParameters = map<string,string>`), lus par `strtod` | `shape_grammar_core.h:65` ; spécification §6, l. 281-283 [V] | `module` est un `float` (`parameterized_classical.h:39`) [V] et `shaftHeightFactor` un `double` : il faut les écrire avec `max_digits10`, sinon le profil change. Dt-13 (locale de `strtod`) passe sur le chemin de production de maker, opus.cli et cgarchi-cli. Aucun `setlocale` n'y a été trouvé [M, minorant] |
| K5 | Un argument nommé d'unité `1` est **arrondi à l'entier** | spécification §5, l. 256-261 [V] | `module`, élancement, facteurs : unité `m` ou `ratio`, jamais `1`. Piège à inscrire au registre |
| K6 | Le puits fait `float(double(v) + t)`, addition faite même pour une translation nulle | `MeshSink::Append` (`shape_grammar_core.cpp`) ; spécification §8.2 [V] | `−0,0 + 0,0 = +0,0` : un sommet de coordonnée `−0,0` change d'octets. Les empreintes `vertexBytes` peuvent rougir sans que le maillage change de valeur (R-Z0) |
| K7 | Pas d'axiome secondaire | `shape_grammar_core.h:154` [V] | Paramètres `sortie` et `partie` |
| K8 | `BuildColumnProfile (const OrderData &, const ColumnOptions &)` reçoit une donnée **par valeur**, éventuellement une copie (`test/tu_cgarchi_classical_volute.cpp:469-478`) [V], et des options plus fines que les réglages | `classical_profile.h:144-172, 247` [V] | La liaison par clé ne suffit pas. Deux options : un contexte qui injecte l'`OrderData` (QC-2), ou une séquence C++ conservée pour cette API, ce qui écrit la structure deux fois |
| K9 | Le message de refus est un contrat externe (opus) | §1.4 [V] | Le constructeur et les blocs reproduisent « `configuration indisponible : bloc <clé> : <raison> (<pointeur>)` » |

**Validation contre la charge.**
- L'opération la plus fréquente du chemin réel est `Regenerate` de `ParameterizedClassicalColumn` (`parameterized_classical.cpp:371`) : un appel par changement de paramètre dans maker, et par colonne dans opus.
- Coût actuel : dérivation du profil, puis tour, volutes et acanthe. Les maillages vont jusqu'à 171 898 sommets et 343 472 faces (corinthien Heavy, ligne figée `tu_cgarchi_classical_grammar_column.cpp`, l. 955) [V]. `AppendOrnament` recopie déjà tout le maillage (`parameterized_classical.cpp:141-166`) [V].
- Surcoût de la piste B :
  - instanciation d'une vingtaine de paramètres texte ;
  - environ 10 copies d'objets de profil de 10² à 10³ sommets, en O(B·P) avec B ≈ 10 blocs ;
  - une copie du maillage dans le puits, puis une conversion en `Mesh`, en O(V) chacune.
- Estimation [E] : moins de 5 ms au pire cas Heavy, à comparer au coût du tour et de l'acanthe. Méthode : 2 × 171 898 × 12 octets de copie, à quelques Go/s.
- La grammaire est chargée **une fois**, statique locale comme aujourd'hui.
- Instrument de levée : `bench/bench_classical`, avant et après (C0, C3).

---

## 3. Pistes d'intégration

**Méthode d'estimation.** Calibrage sur T0–T9 [V] :
- effort planifié : 18,5 à 32 j-dev, somme des fourchettes des titres de `temple_grammar_plan.md:339-671` ;
- durée réelle : exécution du 2026-12-12 au 2026-12-16, soit **5 jours calendaires pour 10 lots** ;
- processus associé : 23 décisions U-1 à U-23, une revue par lot, 133 conventions, 54 dettes ; document d'exécution de 3 415 lignes [M].

Donc 1 lot avec sa revue ≈ 0,5 jour calendaire. Une partie importante du temps est allée aux revues, aux mutations et aux revérifications, pas au code.

Lots de taille comparable : T3 (bibliothèque `temple`, 763 lignes, 1 jour avec revue) et le retrait de T9 (1 jour avec revue). Les durées ci-dessous sont **calendaires**, revue unique comprise pour B. Marge ±40 % : c'est la réserve R-EF du temple, qui reste valable pour un deuxième client.

### Piste A — Portage complet au bit près, à la manière de T0–T9

- **Principe** : la structure de B (§4), avec le contrat et la vérification du temple :
  - P1-P3 à l'octet sur les maillages, les profils et les parties ;
  - égalité exacte des messages ;
  - références figées indépendantes avant le retrait ;
  - campagnes de mutation à chaque lot ;
  - une revue et une décision utilisateur par lot.
- **Ancrages** : ceux de B.
- **Coût** : 8 à 10 lots (référence, spécification, bibliothèque, profil, clôture, refus, CLI et MCP, retrait, revues), **6 à 9 j** [E, ×1,8 à ×2 de B ; facteur observé entre lots avec revue et sans revue sur T3/T4].
- **Risques** :
  - le critère à l'octet est rendu impossible **par construction** par K6 (zéros signés), si R-Z0 ≠ 0 ;
  - une campagne de mutations sur des terminaux qui appellent le même C++ teste surtout le C++ déjà testé.
- **Dette** : faible côté code, forte côté documentation (registre et journal à l'échelle du temple).
- **Écartée** : le coût de vérification est disproportionné au risque, puisque la grammaire ne recalcule aucune cote (§1.3, point 4).

### Piste B — Portage au grain du bloc, parité par valeur, vérification proportionnée (**recommandée**)

- **Principe** : détaillé au §4. La grammaire porte :
  - les paramètres ;
  - l'ordre des zones (piédestal, base, fût, haut du fût, chapiteau, entablement) ;
  - les gardes de zone et le choix de la corniche ;
  - les marques, comme champs d'ancre ;
  - la clôture.

  La bibliothèque `colonne` porte l'accumulation (objets chaînés), l'énumération des membres et les calculs C++ existants.
- **Ancrages** :
  - nouveau `src/cgarchi/shape_grammar_column.{h,cpp}` ;
  - nouveau `src/cgarchi/data/grammar_column_orders.grammar`, embarqué comme le temple (`CMakeLists.txt:67-82`) ;
  - `parameterized_classical.cpp` (points d'entrée) ;
  - `classical_grammar_column.cpp:262-278`, à déplacer ;
  - `cgarchi-cli/main.cpp` (enregistrement de `colonne`, `--grammar`) ;
  - `cgarchi_mcp.py` ;
  - extension du noyau (contexte, QC-2) : `shape_grammar_core.{h,cpp}`, `shape_grammar_core_library.h`, spécification [A-10].
- **Coût** : 5 lots C0–C4, **2,75 à 5 j** [E].
- **Risques** : R-Z0, R-TXT, R-MSG, R-ORD (§8).
- **Dette** : Dt-55 à Dt-62 (§7). Elle lève E8, M4, M7, R2 et le §2.15 partiel du `debt_cgarchi.md` §7.

### Piste C — Façade : `.grammar` compilé vers `grammar/v2`, ou l'inverse

- **c1** : un frontal `.grammar` qui produit les structures `classical::grammar::Grammar`. Il ne retire **pas** l'interprète, ce qui contredit la méthode, et ajoute un deuxième frontal.
- **c2** : la grammaire `grammar/v2` lue et traduite en arbre du noyau. Elle exige que le noyau sache concaténer en 1D, ce qui est la sorte `Profil` de la piste F.
- **Coût** : c1 de 2 à 3 j, sans retrait possible ; c2, le coût de F plus 1 j.
- **Dette** : c1 garde deux langages pour un interprète.
- **Écartée.**

### Piste D — Coexistence sans retrait

- **Principe** : bibliothèque `colonne` et `.grammar` pour la CLI et le MCP seulement. `grammar/v2` reste sur le chemin de production.
- **Coût** : 2 lots, **1,5 à 2 j** [E].
- **Risques** : deux descriptions de la même colonne divergent sans test qui les relie, sauf à garder une comparaison permanente (Dt-5 du temple).
- **Dette** : permanente. Elle contredit la méthode.
- **Écartée**, mais **repli** si C1 révèle un blocage du noyau.

### Piste E — Grammaire mince : profil entier en un terminal

- **Principe** :
  - un constructeur `colonne.profil(od) { options } -> pr` qui appelle une séquence C++, la généralisation de `BuildColumnProfileHandCoded` avec la sélection de corniche de COR-1 et les messages de lacune ;
  - la grammaire ne porte que les paramètres, les gardes de clôture et l'émission du tour, des volutes et de l'acanthe.
- **Ancrages** : `classical_profile.cpp:630-651`, plus ceux de B, sans contexte de noyau.
- **Coût** : 4 lots, **2 à 3 j** [E].
- **Risques** : faibles, parité acquise par construction.
- **Dette** : la structure de la colonne quitte la grammaire. C'est un retrait de la grammaire de colonne plus qu'un portage, et le `.grammar` n'apporte presque rien sur une fonction C++.
- **Écartée** : elle satisfait la lettre de la méthode et en manque l'objet. Elle reste le **repli** naturel si l'utilisateur répond « non » à QC-1.

### Piste F — Nouvelle sorte `Profil` dans le noyau

- **Principe** : quatrième sorte de forme (`shape_grammar_feasibility.md:537-539`) :
  - une concaténation native le long de Z ;
  - une énumération des membres depuis les données, avec accumulation ;
  - des marques en ancres ;
  - un puits « profil » puis un tour.

  La grammaire exprimerait le grain du membre, comme `grammar/v2`.
- **Ancrages** :
  - variante `Shape` (`shape_grammar_core_library.h:88`, prévue pour être étendue) ;
  - amendements de la spécification (sorte, opérateur, règle d'arrondi du puits profil) ;
  - chargeur et dérivation ;
  - puis tous les ancrages de B.
- **Coût** : **7 à 12 j** [E, T1 + T2 du temple, de 6 à 10 j planifiés, ramenés à une extension partielle, plus B].
- **Risques** : premier client unique d'un opérateur de noyau (règle F-6 « pas de construction sans client ») ; refonte de la spécification.
- **Dette** : la plus faible à terme, la plus forte en surface de noyau.
- **Écartée pour maintenant**, consignée comme cible si une deuxième grammaire à profil apparaît (moulures gothiques, balustres).

### Tableau comparatif

| Piste | Retrait | Structure dans la grammaire | Lots | Durée [E] | Risque de parité | Dette |
|---|---|---|---|---|---|---|
| A | oui | bloc | 8-10 | 6-9 j | faible ; critère à l'octet impossible si R-Z0 | doc lourde |
| **B** | **oui** | **bloc** | **5** | **2,75-5 j** | **faible** | **Dt-55 à Dt-62** |
| C | non (c1) / via F (c2) | — | 2-3 / F+1 | 2-3 j / 8-13 j | moyen | deux langages |
| D | non | bloc (CLI seule) | 2 | 1,5-2 j | divergence silencieuse | permanente |
| E | oui | clôture seule | 4 | 2-3 j | nul | structure hors grammaire |
| F | oui | membre | 10-14 | 7-12 j | faible | noyau élargi |

---

## 4. Piste recommandée : B

### 4.1 Pourquoi B

1. **Elle porte ce que `grammar/v2` décide vraiment.** Les seules décisions de la grammaire actuelle se situent au grain du bloc et de la clôture (§1.2). Au grain du membre, elle ne fait que de l'énumération. B garde donc la totalité des choix de la grammaire dans `.grammar`, et ne délègue que ce qui est déjà du calcul C++.
2. **Elle n'ajoute au noyau qu'une extension générique et petite** : le contexte de dérivation (QC-2). Sans elle, B tient encore : la sortie passe par l'étiquette d'une pièce vide, et `BuildColumnProfile (order, options)` reste sur une séquence C++ (K8), au prix d'une structure écrite deux fois (Dt-61b).
3. **Le risque de parité est concentré en quatre points nommés** (§8), et aucun n'est arithmétique. La vérification se proportionne donc à ces quatre points, pas au volume de code.

Esquisse de structure, non normative, à figer en C1 :

```mermaid
flowchart LR
  P[params texte] --> O["colonne.ordre(source, ordre) -> od<br/>champs : mutules, denticules, volute, acanthe"]
  O --> D["colonne.depart(od) {options} -> p0"]
  D --> PI{Piedestal}
  PI -- "piedestal == 1" --> B1["colonne.bloc(p0, piedestal) -> p1"]
  PI -- sinon --> B1p["colonne.passe(p0) -> p1"]
  B1 --> BA["bloc base, dans le module -> p2 ; p2.haut = shaftFoot"]
  B1p --> BA
  BA --> F["bloc base, hors module -> p3 ; colonne.fut(p3, p2.haut) -> p4"]
  F --> H["bloc fut_haut -> p5 ; bloc chapiteau -> p6"]
  H --> E{Entablement}
  E -- "entablement == 1" --> EN["architrave, frise, Corniche (3 alternatives) -> p9"]
  E -- sinon --> EP["passe -> p9"]
  EN --> C{"sortie == maillage"}
  EP --> C
  C --> T["colonne.tour(p9) ; Volutes : garde ; Acanthe : garde"]
  C --> R["colonne.resultat(p9) : profil, cotes, conflits vers le contexte"]
```

```text
grammar colonne-cinq-ordres/v1            # identifiant : QC-9
uses colonne
param source enum { vignole, vitruve, serlio, palladio, scamozzi } = vignole
param ordre  enum { toscan, dorique, ionique, corinthien, composite } = toscan
param piedestal int 0..1 = 0
param entablement int 0..1 = 0
param corniche enum { denticules, mutules } = denticules
...                                        # paramètres au grain de ColumnOptions, plus la clôture
param sortie enum { maillage, profil } = maillage
axiom Colonne
Colonne --> Ordre Depart Piedestal Base Fut Haut Entablement Sortie
Corniche : od.mutules == 1 and corniche == "mutules" --> colonne.bloc(p7, "corniche_mutules", "tous") -> p8
Corniche : od.denticules == 1 --> colonne.bloc(p7, "corniche_denticules", "tous") -> p8
Corniche --> colonne.bloc(p7, "corniche", "tous") -> p8
```

Les paramètres de la grammaire sont au **grain de `ColumnOptions`** (`classical_profile.h:144-172`) plus ceux de la clôture, et non au grain des réglages. Ainsi `BuildColumnProfile (order, options)` passe aussi par la grammaire, et la structure n'est écrite qu'une fois. `ColumnOptionsOf (settings)` (`parameterized_classical.cpp:110-134`) reste en C++ en amont.

### 4.2 Critère de parité, proportionné et dit explicitement

| Objet | Critère | Ce qu'il exclut nommément | Pourquoi pas plus |
|---|---|---|---|
| Profils (`ColumnProfile` : sommets, membres, zone du fût, hauteur), cotes et conflits | **Égalité par valeur** (`==` sur chaque `double` et chaque anneau) avec l'ancienne voie, en mémoire, sur **tout** le domaine discret : 5 sources × 5 ordres × 64 assignations de profil, ≤ 1 600 cas, compte exact mesuré en C1 [E]. Paramètres continus : la grille actuelle (3 modules × 3 couples de segments) | — | Même code C++, même ordre : l'égalité par valeur vaut ici l'égalité au bit, sans en payer l'instrument |
| Refus | Même ensemble de configurations refusées ; même `bloc <clé>` dans le message, et même pointeur JSON | Le préfixe du message (`GrammarError`) et l'ordre entre deux refus de natures différentes (cannelures hors Vignole contre lacune), consignés | Le contrat externe est la sous-chaîne (opus, §1.4) |
| Maillages | **Égalité par valeur des `float`** (`==`, donc ±0 confondus) avec l'ancienne voie sur les 22 lignes figées, les lignes des autres sources, et Light/Heavy. Puis la **table d'empreintes existante**, verte sans régénération si R-Z0 = 0 | Les zéros signés (K6). Si R-Z0 > 0, la table est régénérée une fois, avec le compte des `−0,0` comme justification (QC-3) | Une tolérance ne coûterait pas moins cher à mettre en place, et prouverait moins. Le seul écart possible est le signe de zéro |
| Paramètres réels en texte | Aller-retour `float` → texte → `double` exact | — | Un seul cas négatif : une écriture en `%g` doit faire rougir le test de C1 |

**Allègements par rapport à T0–T9, et leur raison** :
- **Une revue**, à la fin de C3, avant le retrait. Pas une par lot. Les lots C0–C2 n'atteignent pas la production : l'ancienne voie reste le chemin réel jusqu'à C3.
- **Pas de campagne de mutations.** Chaque **nouveau** comparateur est vu rouge **une fois** sur un cas négatif connu (bloc permuté, `%g`, ±0). Les mutations de T4–T7 prouvaient la sensibilité d'une arithmétique de grammaire qui n'existe pas ici.
- **Pas de revérification des invariants à chaque lot** au-delà de la suite `TU` habituelle. Les références (empreintes, matrice, 43 profils) sont déjà dans `TU`.
- **Pas de table Linux ni de documents figés supplémentaires.** Aucune valeur n'est calculée par l'évaluateur, et les tests existants jouent déjà sous `ci-linux`, avec les octets des sommets jugés sous MSVC seulement (`tu_cgarchi_classical_grammar_column.cpp:972-974`) [V].
- **Registre léger** : une convention K-n seulement pour un choix sans source. Journal de prédictions : une ligne par lot.

---

## 5. Plan incrémental provisoire (piste B)

Base citée : le parent stable `3442ad1`. L'état analysé est celui du HEAD `5167c08` (2026-12-16), qu'un amend peut remplacer. Aucun commit : l'utilisateur stage lui-même.

| Lot | Contenu | Critère de sortie (falsifiable) | Durée [E] |
|---|---|---|---|
| **C0** Références et décisions | Réponses QC-1 à QC-9. Mesure R-Z0 : nombre de coordonnées `−0,0` dans les maillages des 22 lignes figées et des lignes des autres sources (instrument désactivé, comptage). Temps de base de `bench_classical`. Ouverture de `column_grammar_implementation.md` (registre K-n, journal) et de `debt_cgarchi.md` §10 | Le compte R-Z0 est un nombre, et l'instrument trouve au moins 1 `−0,0` sur un maillage où l'on en a injecté un. Temps de base consignés (médiane de 3). Réponses consignées | 0,25-0,5 j |
| **C1** Bibliothèque `colonne` et grammaire, profil | Extension du contexte si QC-2 est oui (amendement [A-10]). `shape_grammar_column.{h,cpp}` : `ordre`, `depart`, `bloc`, `fut`, `passe`, `resultat`. `grammar_column_orders.grammar` en mode `sortie = profil`. Test exhaustif de profil et de refus en mémoire contre `DeriveColumnProfile` | 0 différence sur N cas, N mesuré (prédit ≤ 1 600). Ensemble des refus égal, et `bloc <clé>` égal dans chaque message. Comparateur vu rouge sur une grammaire à deux blocs permutés. Aller-retour texte rouge sous `%g`. Noyau sans en-tête de domaine (grep = 0, vu à 1 sur une copie altérée) | 0,75-1,25 j |
| **C2** Clôture et maillage | `colonne.tour`, `colonne.volutes`, `colonne.acanthe`. Adaptateur C++ du puits vers `Mesh`, profil et cotes | Maillages égaux par valeur des `float` à l'ancienne voie sur les 22 lignes figées, les autres sources, Light et Heavy. Table d'empreintes verte sous MSVC si R-Z0 = 0 (sinon décision QC-3 appliquée). Comparateur rouge sur un tour à `radialSegments + 1` | 0,5-1 j |
| **C3** Bascule | `BuildClassicalColumnMesh`, `ComputeClassicalColumnLevels` et `BuildColumnProfile` passent par `.grammar`. `BuildEntablatureProfile` passe par la séquence C++ avec `BandOverride` (QC-7). CLI : `colonne` enregistrée, `column` et `levels --grammar <.grammar>`, `--trace` selon QC-4. Descriptions MCP. Références (empreintes, ancrages) déplacées hors des fichiers à retirer. **Revue unique** | `TU` complet sans échec. Les 43 appels de `BuildColumnProfile` inchangés et verts. Surface `Parameter` figée verte. Test opus sur moteur réel vert (`bloc fut`), statut rapporté par l'utilisateur si le build WASM n'est pas local. Banc à moins de +10 % de C0 [E] | 0,5-1 j, plus la revue 0,25-0,5 j |
| **C4** Retrait | Supprimer `classical_grammar*`, le JSON, les schémas v1 et v2, l'embarquement CMake, l'API `*FromGrammar`, `data grammar`, les 4 fichiers de tests et l'en-tête de support. Déplacer `OrderHasData` et `RetainsMember`. Mettre à jour les README. Recherche des dépendances avant suppression (règle d'arrêt de U-23) | `grep` des symboles retirés = 0 hors des plans historiques, détecteur validé sur une copie qui en contient un. `TU` vert. `cgarchi-cli` sans avertissement. `ci-linux` vert rapporté par l'utilisateur (QC-8) | 0,5-0,75 j |

Total : **2,75 à 5 jours calendaires** [E, §3]. Chemin critique : C1, et en particulier K2 et K8.

**Amendement du critère de vitesse de C3 (décision de l'utilisateur, 2026-12-16, sur la
recommandation faite après C0).** « Banc à moins de +10 % de C0 » est remplacé par : ancienne et
nouvelle voie mesurées **dans le même lancement, en alternance**, médiane ; seuil **+10 % en médiane
OU +5 ms en absolu**, la plus permissive des deux limites. Motif : le bruit entre deux lancements va
de 13 à 16 % (`column_grammar_implementation.md` §5.4), et l'estimation de +5 ms sur Heavy (§2)
contredisait le seuil de +10 %. Le critère amendé fait foi dans `column_grammar_implementation.md`
(§2, §4) ; le tableau ci-dessus et le journal initial restent l'état du plan figé.

Journal de prédictions initial (colonne Cause : liste fermée 1 à 7) :

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| C0 | R-Z0 = 0 sur les lignes figées [H, faible confiance] | comptage des `−0,0`, vu rouge sur une injection | | | |
| C1 | 0 différence de profil au premier build, N ≤ 1 600 | test exhaustif en mémoire | | | |
| C1 | Une liaison du même objet dans 3 alternatives de `Corniche` se charge et se dérive | test de la bibliothèque | | | |
| C2 | Maillages égaux par valeur, 100 % des lignes | comparaison en mémoire | | | |
| C3 | Banc à moins de +10 % ; amendé (V-C3) | `bench_classical`, médiane de 3 ; remplacé par K-23 | 12 points sur 12 OK après une modification du puits du noyau ; Heavy +3,7 ms (`column_grammar_implementation.md` §8.2) | Heavy au-delà du seuil avant la modification | 4 (même document, §4) |
| C4 | Environ 1 900 lignes de `src` et 3 000 lignes de tests retirées [M sur l'existant] | `git diff --stat` lu par l'utilisateur | | | |

---

## 6. Questions bloquantes

| Réf. | Question | Réponse par défaut recommandée | Bloque |
|---|---|---|---|
| QC-1 | Granularité : bloc (B), profil entier en C++ (E) ou membre avec une sorte `Profil` (F) ? | **Bloc (B)** | C1 |
| QC-2 | Ajouter au noyau un **contexte de dérivation opaque**, entrée et sortie (`Derive (…, std::any context)`, transmis aux terminaux), amendement [A-10] ? Sans lui, la sortie passe par l'étiquette d'une pièce vide, et `BuildColumnProfile` reste sur une séquence C++ (structure écrite deux fois) | **Oui** | C1 |
| QC-3 | Critère des maillages : égalité par valeur des `float`, ±0 confondus, et régénération de la table d'empreintes autorisée si R-Z0 > 0, avec le compte comme justification ? | **Oui** | C2 |
| QC-4 | `cgarchi-cli column --trace` : retiré ou réécrit en trace de bibliothèque ? Aucun appelant MCP de la trace n'a été trouvé [M, minorant] | **Retiré** (Dt-57) | C3 |
| QC-5 | Contrat de message : la sous-chaîne « `configuration indisponible : bloc <clé> : <raison> (<pointeur>)` » est conservée, et le préfixe peut changer ? | **Oui** | C1 |
| QC-6 | Les garanties du chargement (table de disponibilité, refus statiques) sont remplacées par le test exhaustif sur les données embarquées. Une grammaire de colonne externe n'a plus de garantie statique | **Oui** (Dt-55) | C1 |
| QC-7 | L'entablement seul de la colonnade (`BandOverride`) passe par la séquence C++ et non par la grammaire ? | **Oui** (Dt-60) | C3 |
| QC-8 | Condition du retrait : statut `ci-linux` vert rapporté par l'utilisateur, **sans** table Linux ? | **Oui** | C4 |
| QC-9 | Identifiant et fichier : `colonne-cinq-ordres/v1`, `grammar_column_orders.grammar`. Le nom `classical-column/v1` est déjà celui du schéma des réglages | **Oui** | C1 |

---

## 7. Dettes et conventions prévues

**Numérotation.**
- Les dettes continuent la série du document : **Dt-55 et suivantes**, dans un nouveau `debt_cgarchi.md` §10 « Grammaire `.grammar` de la colonne ». Une seule série par document évite les collisions avec Dt-1 à Dt-54.
- Les conventions vont dans un registre propre, **K-1 et suivantes**, dans `src/cgarchi/docs/column_grammar_implementation.md`.
- Tout ce qui touche le noyau ou le langage partagé passe par la spécification : **[A-10]** et suivants, **[O-11]** et suivants.

**Dettes prévues.**

| Réf. | Dette | Lot | Levée |
|---|---|---|---|
| Dt-55 | Garanties du chargement perdues (disponibilité, refus statiques), compensées par un test exhaustif limité aux données embarquées | C1 | Contrôle statique de bibliothèque, si des grammaires externes de colonne apparaissent |
| Dt-56 | Sortie de résultat par contexte (QC-2), ou par étiquette de pièce vide sans contexte (contraire à l'esprit de la convention temple « pas d'objet dans l'étiquette ») | C1 | Un canal de résultat générique du noyau |
| Dt-57 | Trace de dérivation perdue (QC-4) | C3 | Trace de bibliothèque par le contexte |
| Dt-58 | Grain du membre non exprimé : l'énumération est cachée dans `colonne.bloc` | C1 | Piste F |
| Dt-59 | `has_block` et `has_data` deviennent des champs fixes de `od` : une nouvelle clé de bloc gardée demande une modification de la bibliothèque (généralité D-G6 réduite) | C1 | Fonction de bibliothèque dans les expressions, extension du noyau |
| Dt-60 | Entablement seul (colonnade) hors grammaire | C3 | Paramètres de surcharge dans la grammaire, si un besoin apparaît |
| Dt-61 | (a) Paramètres réels en texte, et Dt-13 (locale) sur le chemin de production de maker, opus.cli et cgarchi-cli. (b) Sans contexte, structure écrite deux fois (grammaire et séquence C++) | C1 | (a) `from_chars` (Dt-13). (b) QC-2 |
| Dt-62 | Zéros signés normalisés par le puits, si R-Z0 > 0 : empreintes régénérées | C2 | Puits qui saute l'addition pour une translation identité, amendement du noyau, à peser contre DT-6 |

**Liens avec l'existant.**
- **Dt-1** : inchangée. La bibliothèque `colonne` lit `OrderData`, pas `MonumentData`.
- **Dt-4** : aggravée, les GLOB captent `shape_grammar_column.*`.
- **Dt-7** : le motif « référence figée après retrait » s'étend à la colonne, avec la table d'empreintes existante.
- **Dt-10** : les nouvelles conventions sans source vont à K-n.
- **Dt-12** : sans effet, la grammaire est courte.
- **Dt-13** : devient active (Dt-61a).
- **Dt-45 et Dt-51** : même situation pour la colonne, avec les octets des sommets jugés sous MSVC seulement.
- **Dt-54** : sans effet si aucun fichier n'est ajouté sous `test/data`.
- Entrées levées ou réduites dans le §7 de `debt_cgarchi.md` :
  - **E8** (nom « vignole ») levée ;
  - **E9** réduite (la grammaire ne produit plus de `GothicBuildReport`) ;
  - **M4** (fonction longue du chargeur) levée ;
  - **M7** réduite à un seul validateur de schéma ;
  - **R2** (passe de disponibilité) levée ;
  - la borne de temps du §2.15 dans `tu_cgarchi_classical_grammar_json.cpp:900` disparaît.
- **E2** (refus par identité de source, `CheckSourceOrnaments`) inchangée.
- **C-1** du registre temple est à amender au retrait : D-G1 à D-G11 deviennent historiques.
- Renvoi mort `debt_cgarchi.md §2.23` (§1.4) : à corriger avec le retrait du fichier qui le porte.

**Conventions prévues (K-n).**
- K-1 : granularité au bloc.
- K-2 : données d'auteur liées par clé par le constructeur `colonne.ordre`.
- K-3 : unités des arguments (`m` ou `ratio`, jamais `1` pour un réel, K5).
- K-4 : écriture des réels en `max_digits10`.
- K-5 : critère de parité du §4.2.
- K-6 : contrat de message opus.
- K-7 : symbole lieur appelé depuis un seul site (K2).

---

## 8. Réserves

| Réf. | Réserve | Sens du biais | Levée |
|---|---|---|---|
| R-Z0 | Des coordonnées `−0,0` existent dans les maillages actuels et sont normalisées par le puits (K6) [H] | Effort majoré de 0,25 j (régénération de la table, QC-3) | C0, comptage |
| R-TXT | L'aller-retour texte de `module` (`float`) ou de `shaftHeightFactor` perd un bit [H] | Le profil diffère : visible en C1 | C1, cas négatif `%g` |
| R-MSG | Le préfixe de `GrammarError` casse un motif d'opus moins tolérant que les deux qui ont été lus [H] | Risque minoré : seuls deux sites ont été lus, par grep | C3, test sur moteur réel. **C3** : motifs vérifiés par node sur 6 refus réels, verts ; moteur réel non lancé, WASM non reconstruit (`column_grammar_implementation.md` §8.4) |
| R-ORD | L'ordre des refus change entre deux causes (cannelures hors Vignole contre lacune) : l'ancienne voie contrôle `CheckSourceOrnaments` après la dérivation (`parameterized_classical.cpp:219-220`) [V] | Message différent, même ensemble de refus | C1, consigné |
| R-K2 | Un même objet lié dans plusieurs alternatives : admis par le chargeur [V], non vérifié à la dérivation [H] | Repli sur la piste D ou E si le noyau le refuse | C1, premier test |
| R-EF | Deuxième client du noyau : effort souvent sous-estimé | Durée minorée (marge ±40 %) | Fin de C1 : réestimer C2 à C4 |

---

## 9. Décision de l'utilisateur (2026-12-16)

- **Piste retenue : B**, la grammaire au niveau du bloc. Les pistes A, C, D, E et F sont écartées pour les raisons données au §3 et au §4.1.
- **QC-1 à QC-9 : les réponses par défaut du §6 sont adoptées sans modification.** QC-1 bloc ; QC-2 contexte de dérivation opaque dans le noyau (amendement [A-10]) ; QC-3 égalité par valeur, ±0 confondus, table d'empreintes régénérable si R-Z0 > 0 ; QC-4 `--trace` retiré ; QC-5 sous-chaîne du message conservée ; QC-6 test exhaustif à la place des garanties du chargement ; QC-7 entablement de la colonnade en C++ ; QC-8 retrait sur un statut `ci-linux` vert rapporté par l'utilisateur ; QC-9 `colonne-cinq-ordres/v1`, `grammar_column_orders.grammar`.
- Le plan du §5 (lots C0 à C4) devient le plan d'exécution. Le journal d'exécution s'ouvre en C0 dans `column_grammar_implementation.md`.
