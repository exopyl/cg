**Remplacé par shape_grammar_feasibility.md (2026-12-12) : portée élargie.**

# Faisabilité : une grammaire de formes de type CGA, interprétée dans `cgarchi`

**Date** : 2026-12-12. **Recette** : `feasibility-analysis` du plugin `devagents`, agent `architect`.
**Nature** : analyse seule. Aucun code d'implémentation, aucun commit. Les pistes du §3 sont **soumises à
la validation de l'utilisateur**, et le plan du §4 est **provisoire**.

**Objet.** Faire de `src/cgarchi/data/grammar_doric_temple.txt` une vraie grammaire de formes : elle
décrirait **comment construire** le temple (krépis, colonnes, entablement, fronton, cella, plafonds,
toit), et plus seulement ses cotes. Elle serait interprétée en C++ dans `cgarchi`. Le modèle visé est
celui de CityEngine : une règle porte la construction, des attributs à défaut, éventuellement
calculés, et des contraintes ; un fichier JSON par bâtiment surcharge une partie des attributs, et les
défauts qui en dérivent sont recalculés en cascade.

**Statuts** (mémoire « mesurer avant d'affirmer ») :
- **[V]** lu dans le code ou un document, avec `chemin:ligne` ;
- **[M]** mesuré, avec l'instrument nommé ;
- **[E]** estimé, avec sa méthode et sa marge ;
- **[H]** hypothèse, avec ce qui la confirmerait.

---

## 0. Résumé

- **Réutilisable** **[V]** : la partie « attributs » de l'interprète actuel. Cela comprend le lexique,
  les expressions, les gardes « première vraie », les erreurs `grammaire, l. N`, la traçabilité par
  valeur (statut, sources, lieu) et la validation stricte par `ParseMonument`.
- **À écrire** : tout ce qui touche à la forme. Il faut un arbre de formes avec repère (*scope*), des
  opérateurs de découpage et de répétition, un registre de terminaux et un assembleur. L'interprète
  actuel n'en a aucun élément, et sa lecture ligne à ligne ne supporte pas les blocs imbriqués d'une
  règle CGA.
- **Irréductible à des opérations de forme génériques** **[V]** :
  - le tour cannelé à entasis et l'échine à lèvre en arc ;
  - l'anneau balayé à onglets ;
  - les gouttes coupées par un plan ;
  - le comble à poches et ses tranches ;
  - le raffinement (cisaillement et champ de Coons), qui re-tessèle ;
  - les règles d'arrondi (un seul arrondi `float`, produits jamais contractés en FMA) ;
  - les gardes évaluées en `float` ;
  - l'ordre des pièces, qui fixe les empreintes GLB ;
  - la liste fermée des contacts entre pièces (L1-L22, C1-C48).
- **Pistes** : A, grammaire géométrique complète ; B, terminaux grossiers ; C, extension minimale ;
  D, surcharge seule ; E, langage existant. Elles sont détaillées au §3.
- **Recommandation** : **D puis B**, avec une syntaxe inspirée de la CGA sans compatibilité CityEngine.
  - D d'abord : elle livre le modèle « règle + surcharge JSON + cascade » et garde l'identité des GLB
    par construction.
  - B ensuite : les opérations de disposition (découpage, répétition, périmètre, placement) passent
    dans la grammaire ; les pièces savantes restent des primitives C++ appelées par `insert`.
  - A et E sont écartées pour les monuments relevés.
- **MVP** (lots L0 et L1) : **5 à 9 j** **[E]**. Cible jusqu'au Parthénon en B, au bit près : **40 à
  65 j**, marge ±50 % **[E]**.
- **Mesure exploratoire** **[M]**, détaillée au §2.6 : la grammaire actuelle, sans surcharge et au
  module d'Héphaïstos, reproduit à 10 % près **100 valeurs sur 123** de son document, et à 1 % près
  **34 sur 123**. Au Parthénon : **52 sur 91** à 10 %, 20 sur 91 à 1 %. 33 valeurs de la cella in antis
  n'y ont pas d'équivalent, parce que le Parthénon a une cella généralisée.
- **Questions** : 10, au §5, chacune avec une recommandation par défaut.

---

## 1. Cadrage et entrées

### 1.1 Méthodes de référence

Il n'existe pas d'état de l'art avec une section « Méthodes retenues ». Les références sont donc les
suivantes :

1. **La CGA de CityEngine**, telle qu'analysée dans `cga_analysis.md` (règle du Parthénon reconstruite)
   et dans `cga_comparison.md`. Aucun extrait des règles de `Architecture_forbidden\` n'est repris ici.
2. **L'esquisse de l'utilisateur**, `C:\home\doc\papers\Architecture\CGA\hephaisteion.cga`, avec son
   `README.md` §1-2 **[V]**. Deux principes de cette esquisse orientent directement les pistes :
   - « Placements, pas maillages. Le seul terminal est `place(Asset, params)` » (README l. 21) ;
   - « Tailles absolues uniquement », sans `~`, sans `'` et sans `*` (l. 22).
3. **Les opérations CGA standard**, citées de **connaissance générale** sans recherche :
   - attributs : `attr` ;
   - repère : `s()`, `t()`, `r()` ;
   - découpage : `split(x|y|z)`, avec tailles absolues, relatives `'` et flottantes `~` ;
   - répétition : `{…}*` ;
   - faces et arêtes : `comp(f|e)` ;
   - volumes : `extrude`, `offset`, `roofGable`, `roofHip` ;
   - insertion : `i()` ;
   - conditions et aléatoire : `case`/`else`, `p%` stochastique.
   Leur sémantique exacte n'est pas instruite ici (§6).
4. **La note antérieure** `feasibility_shape_grammar.md`. Elle porte les pistes P1 à P6, les remontées
   R1 à R8 et les étapes E0 à E7, et les décisions D-G1 à D-G11 qui en découlent sont dans
   `plan_implementation_orders.md:110-124`. **Elle n'était pas citée dans la demande**, mais elle est
   le précédent direct de cette étude : son étape E4, « temple grec à terminaux grossiers », est
   l'ancêtre de la piste B.

### 1.2 Antériorité de `cga_comparison.md` : à relire avant de citer

**Dates.**
- `cga_comparison.md` et `cga_analysis.md` ne sont pas suivis par git ; ils sont datés du 2026-12-08
  (`ls --time-style=long-iso`) **[M]**.
- `grammar_doric_temple.txt` et `classical_temple_grammar.{h,cpp}` sont entrés dans git en une seule
  fois, au commit `3442ad1` du 2026-12-11 (`git log -- <fichiers>`) **[M]**. Leur dernière
  modification date du 2026-12-11 entre 11:50 et 11:52.

**Conclusion.** `cga_comparison.md` est **antérieur** à la grammaire du temple. Il compare la CGA à la
**grammaire de colonne** (`grammar/v2`), ce qu'il dit d'ailleurs explicitement (§2.2, « ne décrit
aujourd'hui que le profil d'une colonne »).

Plusieurs de ses constats ne valent plus pour `cgarchi` pris dans son ensemble **[V]** :

| `cga_comparison.md` | État au 2026-12-12 |
|---|---|
| « Expressions : **Aucune** » (l. 100) | Vrai pour la grammaire de colonne. Faux pour la grammaire du temple : `+ - * / %`, comparaisons, `and/or/not`, `if/then/else`, `min/max/floor/round/sqrt` (`classical_temple_grammar.h:53-57`, `classical_temple_grammar.cpp:248-406`) |
| « Attributs : aucun dans la grammaire » (l. 99) | `param` typés et bornés, `let` dérivés, `require` (`classical_temple_grammar.h:25-30`) |
| « Conditions : gardes fermées » (l. 101) | La grammaire du temple accepte toute expression booléenne comme garde (`classical_temple_grammar.cpp:827-833`) |
| « Le temple ne passe pas par elle » (l. 90-92) | Toujours vrai pour la **géométrie**. Le temple paramétrique passe désormais par la grammaire **pour ses cotes**, puis par `BuildMonumentMesh` |
| « Le Parthénon de `cgarchi` n'a ni cella ni fronton » (l. 66-67) | Faux. `temple_parthenon.json` contient `pediment`, `cellaPlan`, `prostylePorches`, `naosColonnade`, `ceilings` et `roof` (clés lues par script, §2.6) **[M]** |
| Récursion « inexprimable » (l. 108) | Toujours vrai : un symbole récursif est refusé (`classical_temple_grammar.cpp:1098-1100`) |

Les §2.3 et §3 de `cga_comparison.md` (choix opposés, priorités) restent pertinents pour la
grammaire de colonne. Ils ne sont repris ci-dessous **qu'après revérification**.

### 1.3 Écart de décision non consigné (à remonter)

D-G5 (« gardes structurées en JSON, sans chaîne d'expression à analyser ») et D-G11 (« la grammaire
n'exprime jamais une cote calculée ») ont été décidés pour la grammaire de colonne
(`plan_implementation_orders.md:119, 125`, lignes corrigées le 2026-12-12) **[V]**.

La grammaire du temple fait exactement l'inverse : son analyseur lit des chaînes d'expression, et
elle calcule chacune de ses cotes. **Aucun document de plan ne la mentionne.** Une recherche de
`doric-temple`, `grammar_doric_temple` ou `TempleGrammar` dans les `.md` du dépôt ne trouve rien ;
seuls le code, la CLI, le CMake et le test la citent **[M]**.

C'est une absence constatée par recherche. Elle reste donc un **minorant** (un document qui la
décrirait sous un autre nom échapperait à la recherche).

Selon la mémoire « registre des conventions », ce choix de méthode devrait figurer au registre §10
et en dette. **À consigner**, quelle que soit la piste retenue.

---

## 2. Cartographie de l'existant

### 2.1 L'interprète actuel (`classical_temple_grammar.{h,cpp}`, 149 + 1 258 lignes)

| Composant | Où | Ce qu'il fait | Réutilisable pour une grammaire géométrique ? |
|---|---|---|---|
| Lexique | `.cpp:48-171` | Jetons `Ident`, `Number`, `String`, `Op`. Identifiants pointés `bloc.cle`. Opérateurs longs `-->`, `=>`, `..` | **Oui, à étendre.** `Token` n'a pas de champ de ligne (`.cpp:50-55`) : le lexique travaille **ligne par ligne** (`Lex (line, lineNo)`). Une règle CGA s'étend sur plusieurs lignes avec des accolades imbriquées (`split(x){ a : A \| b : B }*`). Il faut donc un flux de jetons portant chacun sa ligne, et les opérateurs `\|`, `~`, `'`, `;` |
| Instructions | `.cpp:659-876` | Une instruction par ligne. Les blocs `=> bloc { … }` se lisent ligne à ligne (`.cpp:685-698`) | **Non pour les règles**, qui demandent un analyseur récursif. **Oui pour l'en-tête** (`grammar`, `monument`, `source`, `param`, `require`, `let`) |
| Expressions | `ExprParser`, `.cpp:248-406` | Descente récursive avec priorités ; 5 fonctions dont l'arité est vérifiée à l'analyse | **Oui, telles quelles.** Il faudra ajouter la lecture du repère (`scope.sx`…) et des indices de découpage (`split.index`) |
| Évaluateur | `Evaluator`, `.cpp:897-1036` | Parcours d'arbre ; environnement `std::map<std::string, Value>` (l. 900) ; refus des résultats non finis (l. 996-1003), de la division par zéro, de la comparaison entre chaîne et nombre | **Oui, pour les attributs.** Pour les formes, il faut un environnement **par forme**, hérité (§2.4, charge) |
| Résolution des noms | `.cpp:919-925` | Un nom inconnu n'est refusé **qu'à l'évaluation**. À l'analyse, seuls les symboles et les sources sont vérifiés (l. 857-874) | **À compléter** : une grammaire à paramètres de règle doit résoudre ses noms à l'analyse. Sinon une branche gardée rarement vraie cache une faute de frappe jusqu'au monument qui l'emprunte |
| Dérivation | `Derive`, `.cpp:1052-1183` | Paramètres, puis `let`/`require` dans l'ordre du fichier, puis développement depuis l'axiome. Première garde vraie (l. 1102-1110) ; aucune vraie : rien n'est produit. Récursion refusée (l. 1098-1100) ; bloc produit deux fois refusé (l. 1120) | **La sémantique des gardes se reprend.** Le refus de la récursion se reprend en MVP (l'esquisse déroule `Step(3)`, `Step(2)`, `Step(1)` sans récursion) |
| Traçabilité | `.cpp:1125, 1166-1171` | Chaque valeur porte `status` (déduit, convention, manquant), `sources` et `readme` = « grammaire, l. N (Symbole) ». Empreinte SHA-256 de la grammaire dans `source` (l. 1090) | **Oui, sans changement.** C'est le support naturel de la surcharge : une valeur surchargée porte le statut, les sources et le lieu du README |
| Erreurs | `TempleGrammarError`, `.h:78-86` | Message « grammaire, l. N : motif » ; l. 0 pour une erreur sans ligne | **Oui.** Il faudra une adresse de forme en plus de la ligne, comme le fait la grammaire de colonne (`<grammaire>/<règle> @ <adresse>`, `classical_grammar_column.h:53`) |
| Formes de valeur | `Assignment::Form`, `.cpp:414` | `Scalar`, `Series`, `Polygon`, `Missing`, `Control` | **Insuffisant pour le Parthénon.** `cellaPlan`, `prostylePorches`, `naosColonnade` et `ceilings` sont des **blocs imbriqués** : listes d'objets, clés à chemin du type `cellaPlan.crossWalls[1].door.width` (`data/monument_from_readme.py`, docstring l. 22-27) **[V]**. La grammaire ne sait pas les produire |
| Sortie | `.cpp:1087-1094, 1181` | Document `monument/v25` indenté, relu par `ParseMonument`, le lecteur strict (`DeriveTempleMonument`, l. 1185-1188) | **Oui.** C'est le point d'ancrage de la piste D, et celui de la phase « attributs » de la piste B |

**Charge de l'évaluateur.**
- L'opération la plus fréquente est l'évaluation d'un nom : une recherche dans un `std::map` de
  chaînes, en O(log n) comparaisons.
- Viennent ensuite les opérateurs binaires, comparés comme chaînes par `if (op == "+") …`
  (`.cpp:1007-1034`).
- Aujourd'hui, la charge est d'environ 250 valeurs pour une dérivation. Elle est négligeable.
- Pour une grammaire géométrique, la charge devient (nombre de formes) × (expressions par forme).
  Le Parthénon compte environ 600 pièces : 601 au lot P9c, 597 au lot P9b
  (`classical_orders_implementation.md:1163`) **[V]**.
- Avec environ 10 expressions par forme, on reste sous 10⁵ évaluations **[E]**. C'est négligeable
  devant le maillage (2,87 M faces).
- Le coût à surveiller n'est pas là : c'est la **copie de l'environnement à chaque forme créée**
  (§2.4).

### 2.2 La grammaire de colonne (`classical_grammar*.{h,cpp}`, `grammar-v2.schema`, `grammar_vignole_column.json`)

**Ce qu'elle est** **[V]**.
- Opérateurs : `StackZ`, `SplitFromData`, `Select`, `Insert` (`classical_grammar.h:37`).
- Terminaux : `ProfileMember`, `ProfileShaft`, `Lathe`, `IonicVolutes`, `CorinthianOrnament` (l. 38).
- Bornes : profondeur au plus 64, formes au plus 100 000, règles au plus 1 024 (l. 33-35).
- Validation au chargement de toute dérivation vouée à l'échec (l. 173-194).

**Est-ce déjà un `split` ?** Partiellement, et seulement au sens 1D.
- `stack_z` **n'est pas** un découpage CGA. Il n'y a pas de forme parente dont on partagerait
  l'étendue : chaque enfant avance un curseur de hauteur selon sa **hauteur propre**, prise dans les
  données (`assembler.Y ()`, `classical_grammar_column.cpp:178, 183-208`). C'est une **concaténation**
  le long de Z, et non un partage d'une longueur donnée.
- `split_from_data` est plus proche du `split` CGA à tailles absolues : il énumère les membres d'un
  bloc de données, filtrés et dans l'ordre inverse (l. 209-224). Mais rien ne vérifie que la somme
  des tailles égale un parent, puisqu'il n'y a pas de parent.
- Il n'y a **pas de repère**. La seule coordonnée est la cote le long du profil ; les six ancrages
  nommés (`mark`) en sont des lectures. Le résultat est **un profil 2D**, transformé en maillage par
  **un seul tour** à la clôture (`close`, CLO-1).

**Ce qui se transpose** : la discipline (bornes, adresses de dérivation, refus au chargement, trace
`DerivationStep {rule, address, block, member, y0, y1}`, `classical_grammar_column.h:15-25`) et le
principe du terminal accumulant suivi d'une clôture.

**Ce qui ne se transpose pas** : le format JSON, les gardes fermées (D-G5), l'environnement à deux
phases propre à la colonne (D-G4), et l'unité « module-parts ».

**Conséquence.** Les deux grammaires coexisteraient. La colonne dorique **grecque** du temple ne
passe pas par la grammaire de colonne (`BuildGreekDoricColumnMesh`, `classical_greek_doric_column.h:203`).
Les cinq ordres de Vignole, eux, y passent.

### 2.3 Les constructeurs du temple : opérations élémentaires et part irréductible

**Fait central.** `BuildTempleMesh` (`classical_temple.cpp:1597-1770`) fonctionne en quatre temps :
1. il appelle **une seule mise en place** (`LayoutWithColumns`, l. 1229, état partagé `TempleWork`,
   l. 239-253) ;
2. il construit toutes les pièces (`BuildPieces`, l. 811) ;
3. il les **concatène sans union**, dans un ordre fixe, par `Accumulator::Append`, qui fait un seul
   arrondi `float` par sommet (l. 103-130) ;
4. avec un raffinement, il passe par `AppendMapped` (l. 150-183).

**Seules les colonnes sont instanciées par translation.** Les deux tours courant et d'angle (et ceux
des porches, de l'intérieur et de la colonnade du naos) sont construits **une fois**, puis posés à
`(p.x, p.y, p.z)` (l. 1632-1643, 1683-1696, 1713-1731). **Toutes les autres pièces sont construites
directement dans le repère du temple**, avec une translation nulle (« pièces déjà dans le repère du
temple », l. 1644-1645, 1680-1760).

Autrement dit, la mise en place (où va chaque pièce) est aujourd'hui **calculée à l'intérieur** des
`Layout*` et des `Build*Pieces`, et non par un appelant. C'est ce qui rend difficile de la sortir
vers une grammaire sans changer les bits (§3, A et B).

| Constructeur | Opérations élémentaires **[V]** (en-têtes) | Équivalent CGA générique | Irréductible |
|---|---|---|---|
| `classical_krepis` | Un `extrudeToMesh` de rectangle par degré : boîte de 16 sommets et 12 faces ; demi-côtés et cotes **cumulés** (`classical_krepis.h:83-91, 101-102`) | `offset` + `extrude`, ou une suite de boîtes (`Step(k)`) | Sous raffinement, re-tessellation par stations (`classical_krepis.h:105-120`, `BuildKrepisMesh (…, stations, …)`). Refus si une hauteur est absorbée par l'arrondi `float` (l. 73-74) |
| `classical_peristyle` | **Aucune géométrie.** Axes des colonnes sur un rectangle, coins comptés une fois, ordre trigonométrique (`classical_peristyle.h:51-87`) | `split` + `{~s}*` par côté, mais chaque coin serait alors émis deux fois | Expression d'axe `(i − (n−1)/2)·s` exacte au bit, négations exactes (l. 55-61). Contraction d'angle à un seul arrondi (TE6) |
| `classical_greek_doric_column` | **Tour** sur un profil (`classical_lathe.h:19-36`) ; fût à entasis en deux arcs de parabole ; cannelures A, B ou à trois centres ; rainure en cylindre ou écrêtée ; annelets en gradins ; échine (droite + lèvre en arc) ; abaque carré (`classical_greek_doric_column.h:26-60`) | Aucune : la CGA insère un asset (`i()`) | **Tout le tour.** Échantillonnage angulaire (multiple de 8, coins, croisements, `MergeAngles` à 1e-9 rad), jonctions plates dégénérées, section cannelée. C'est une primitive |
| `classical_lathe` / `classical_profile` / `classical_flutes` | Tour générique ; profils assemblés ; sections de cannelure | — | Primitives partagées avec la colonne de Vignole |
| `classical_greek_entablature` | **Balayage** d'une section `(u, z)` le long du rectangle des axes, **onglets à 45°**, anneau de genre 1 (`SweepRectangularRing`, `.h:53-63`, `.cpp:1501`) ; triglyphes en **prismes** (`TriglyphMeshOf`, `.cpp:1251`) ; pièce d'angle **en L** (`BuildCornerTriglyphMesh`, l. 376) ; regulae ; gouttes en **troncs de cône coupés par un plan** (`AppendEngagedGutta`, l. 1017) ; mutules en plaques sur une sous-face horizontale ou inclinée | `comp(e)` + `extrude` par côté donnerait 4 poutres sans onglets ; frise en `split(u)` + `{…}*` | Section commune aux pièces et calculée une fois (`SectionOnce`) ; garde du pied des mutules (`MutuleFootLimit`, registre EN24) ; contacts L3-L22 au bit près ; gouttes engagées dont les sommets de coupe sont contractibles en FMA (`debt_cgarchi.md:793`) |
| `classical_greek_pediment` | Section polygonale **balayée parallèlement à la pente**, onglet au faîte, **coupe horizontale** par le plan z11 ; comble triangulaire (`.h:21-39`) ; comble à **poches** et en **tranches** (`RoofPocket`, l. 79 ; registre CE-34) | `roofGable` sur le dessus de l'anneau pour le comble ; `comp(f){vertical}` pour le fronton | Polygone simple décidé par des produits « jamais contractés en FMA » (`.h:62-63`) ; tranches et poches |
| `classical_greek_roof` | Sima : section balayée sur la pente, bout en coupe verticale ; couverture : 2 couches (boîtes inclinées) + couvre-joints **pliés au faîte** (3 anneaux, 9 sommets, 14 triangles) ; égout et antéfixes (`classical_greek_roof.h:21-31, 74-130`) | `comp(f){top}` + `split` + `{…}*` pour les rangs ; `i()` pour les antéfixes | Sommets du lit **partagés au bit** avec la corniche rampante (« mêmes expressions du repère », `.h:61-62`) ; refus sur valeurs `float` |
| `classical_greek_cella*`, `_naos_*`, `_prostyle_porches`, `_cella_plan` | **Prismes droits** d'un polygone (`PrismMesh`, `classical_greek_prism_detail.h:34`) ; **boîtes** (`BoxMesh`, l. 37) ; prismes en PI à onglets (l. 39-43) ; bandes moulées à bouts d'onglet (`StripMesh`, l. 65) ; mur de refend percé de la porte | `extrude` d'un polygone ; `split` du mur autour de la porte | « Chaque coordonnée est une somme ou une différence de deux valeurs données, **sans produit** » (`classical_greek_prism_detail.h:42-43, 58-59`). Une règle qui calcule `a·b + c` n'est plus dans ce régime |
| `classical_greek_ceiling`, `_peristyle_ceiling` | Poutres en boîtes ; dalles à **caissons** = bord d'une union de cellules d'une grille rectiligne (`GridSolidMesh`, `classical_greek_prism_detail.h:68-77`) | `split(x){…}*` + `split(y){…}*` + `extrude` en creux | Solide unique par dalle, sommets partagés sur la grille : des boîtes par case (CGA) ajouteraient des faces internes. Produits jamais contractés (`classical_greek_ceiling.h:30-31`) |
| `classical_temple_refinement` | Cisaillement de chaque colonne à pied fixe, puis relevé `TempleRefinementLift` de chaque sommet, avec un seul arrondi `float` (`classical_temple.h:86-94`, `classical_temple_refinement.h:76`) | Aucune : c'est une déformation globale après dérivation | **Totalement.** C'est une passe `post` (R4 de la note antérieure ; `Refine` de l'esquisse, hors grammaire) |
| `classical_temple.cpp` (assemblage) | Ordre fixe des pièces (l. 1619-1760) ; plages `TempleMeshPart` et adresses `TempleAddress` (`classical_temple.h:220, 540`) ; bornes de taille (`kTempleMaxFaces`) | Ordre de dérivation de gauche à droite | **L'ordre fixe les empreintes GLB.** Plusieurs propriétés de « préfixe » sont documentées : un temple sans sima est un préfixe au bit près (CG-23). Elles ne survivent qu'à ordre égal |

**Synthèse de l'irréductible** **[V]**, dans le sens « ne s'écrit pas avec scope, split, repeat, comp
et extrude sans changer les bits ni le classement des contacts » :

1. Les **sections savantes** : tour cannelé à entasis et échine, anneau à onglets, sections
   balayées sur la pente, gouttes coupées.
2. Les **règles d'arrondi** :
   - un seul arrondi `float` par sommet ;
   - « sans produit » dans les prismes ;
   - produits `volatile` ou `StrictCrossDifference`, jamais contractés en FMA ;
   - EN10, `entablatureFoot = double (float (height)) + stylobateTop`.
3. Les **gardes en `float`** : refus quand deux faces se confondent une fois arrondies (krépis,
   plafonds, sima, couverture).
4. Les **solides uniques à sommets partagés** : dalles à caissons, comble en tranches.
5. La **liste fermée des contacts** (TE5, L1-L22, C1-C48). Une forme générique qui pose deux boîtes
   bord à bord crée un contact qui n'est pas dans la liste. Les tests de classement le refuseraient,
   par exemple `the_parthenon_entablature_touches_only_by_listed_contacts`.
6. L'**ordre des pièces**, et donc les empreintes.
7. Le **raffinement**.

### 2.4 Contraintes du dépôt qu'une grammaire géométrique doit respecter

| Contrainte | Source | Ce qu'elle impose |
|---|---|---|
| Empreintes GLB à l'octet (Héphaïsteion, Parthénon, Arès) | Mesurées par `opus --monument …` et `sha256sum` dans les journaux de plan, par exemple `classical_orders_implementation.md:1428` ; en test, GLB écrit sur variable d'environnement puis comparé à une empreinte (`test/tu_cgarchi_classical_roof.cpp:413-414, 1061-1062`) **[V]** | Même suite de sommets `float` et de faces, **dans le même ordre**. Toute piste qui recalcule une coordonnée hors des constructeurs actuels doit le faire avec la même suite d'opérations en `double` |
| FMA sous GCC (ci-linux) | Mémoire « ci-linux contracte en FMA » ; `debt_cgarchi.md:793` | Une coordonnée calculée par la grammaire est évaluée nœud par nœud par l'interprète. Elle n'est **probablement** jamais contractée **[H]** : chaque opération rend sa valeur par `Num (…)` (`classical_temple_grammar.cpp:996-1003`), mais un inlining profond n'est pas exclu. **À vérifier sur ci-linux.** À l'inverse, la même expression écrite en C++ peut l'être. Une identité « grammaire = C++ » peut donc tenir sous MSVC et échouer sous GCC |
| Validation stricte des documents | `ParseMonument`, `monument-v25.schema` ; script `*_from_readme.py`, « jamais à la main » (`classical_monument.h:32-37`) | Une surcharge JSON est un document **écrit à la main** ou **par un script**. Il faut trancher (Q5) |
| Traçabilité source et statut par valeur | `MonumentValue` (`classical_monument.h:108-117`) | Une valeur surchargée garde son statut (lu, mesuré…), ses sources et son lieu. Une valeur recalculée en cascade devient « déduit », avec le lieu « grammaire, l. N » |
| Maillages fermés par pièce, contacts listés | `classical_temple.h:29-85` (TE5) | Un terminal émet une pièce fermée, et tout contact nouveau doit être enregistré |
| Mémoire | Parthénon : 2 870 480 faces, 629 Mio de jeu de travail au lot P9d (`debt_cgarchi.md:968`) **[V]** | Un arbre de formes de l'ordre de 10³ nœuds coûte peu **[E]**. La copie de maillages par forme est à proscrire : les terminaux doivent écrire directement dans l'accumulateur, comme aujourd'hui |
| Bornes | `kTempleMaxFaces = 2²⁴` (`classical_temple.h`, après l. 540) ; `kMaxShapes` de la grammaire de colonne | Bornes de dérivation : profondeur, nombre de formes, répétitions |
| CMake | Grammaires embarquées par `embed_file.cmake` (`src/cgarchi/CMakeLists.txt:67-82`) ; sources ramassées par `file(GLOB …)` (l. 11-12), contraire à `cmake-patterns` et déjà en dette (`debt_cgarchi.md:445`) | Un nouveau fichier de grammaire s'embarque comme le `.txt` actuel. Le `GLOB` est à remplacer au prochain lot qui touche ce fichier |

**Structure de données à valider contre la charge.** Dans un arbre de formes de type CGA, la
création d'une forme, qui hérite de son repère et de ses attributs, est l'opération la plus fréquente :
environ 10³ créations au Parthénon **[E]**.

Si chaque forme **copie** l'environnement actuel (`std::map` d'environ 250 entrées à clé chaîne), on
arrive à environ 2,5·10⁵ allocations de nœuds par dérivation **[E]**. C'est tolérable, mais inutile.

**Représentation recommandée** :
- les attributs globaux sont résolus **une fois** (phase « attributs ») dans une table plate indexée
  par entier ;
- une forme ne porte que ses **paramètres de règle** et un pointeur vers son parent (chaîne
  persistante).

Avec cette représentation, une recherche de nom coûte O(profondeur), avec une profondeur de 10 au
plus **[E]**, et une création coûte O(1).

### 2.5 Consommateurs

| Consommateur | Usage actuel **[V]** | Impact d'une grammaire géométrique |
|---|---|---|
| `cgarchi-cli` | `temple` (`--params`, `--grammar`, `--document`, `--out`) et `temple-params` (`cgarchi-cli/main.cpp:388-482`). Le temple passe par `Derive`, `ParseMonument` puis `BuildMonumentMesh`. **Constat du 2026-12-16** : le txt (`doric-temple/v1`), son interprète et les commandes `temple` et `temple-params` de `cgarchi-cli` sont retirés (décision U-23 de `temple_grammar_plan.md`, document d'exécution §12.9) ; dernier état qui les contient : étiquette `doric-temple-v1-last` (commit `86bcd5a`), hors de l'historique de `main`, qui passe de `3442ad1` à `9d7bc49` sans commit qui contienne les deux voies. Le temple se dérive par `cgarchi-cli grammar doric-temple/v2`, qui n'écrit pas de document `monument/v25`. | Ajouter `--override <json>`. Avec la piste B, `--document` reste la trace de la phase « attributs » |
| MCP (`cgarchi-cli/mcp/cgarchi_mcp.py`) | Outils `list_orders`, `get_data`, `build_column`, `build_colonnade`, `column_levels` (l. 303-356). **Aucun outil temple** | Outils `build_temple` et `temple_params` à ajouter. Une grammaire externe lue par le MCP reste du **texte interprété**, sans code exécutable : l'objection faite à P5 dans la note antérieure (scripts exécutables) ne s'applique pas |
| maker / WASM | `shape.classical.greek_temple` → `ParameterizedGreekTemple`, choix « Monument » (Héphaïstos, Arès, Parthénon) et « Interior » (`parameterized_greek_temple.h:11, 63-94` ; `classical_parametric_catalog.cpp:29`). **La grammaire n'y est pas exposée.** `maker.wasm` est suivi par git et en retard de schéma (`debt_cgarchi.md:738, 846`) | Une entrée « temple de grammaire » fige des noms de `Parameter` (contrainte cggraph et maker, D-G7). Il faut décider si l'on expose (Q9) |
| opus (`opus.cli`) | `--monument hephaistos\|ares\|parthenon` lit le **document embarqué** (`opus.cli/main.cpp:1-3, 65-71`) | C'est l'instrument des empreintes GLB. Si les monuments passent en « règle + surcharge », opus doit construire le **même** GLB : c'est le critère du lot L1 |
| `opus/` (maquettes, plan) | Documents seulement | Hors code |

### 2.6 Mesure exploratoire : ce que la grammaire actuelle reproduit sans surcharge **[M]**

**Instrument.**
- Script `measure.py` (bac à sable, non conservé dans le dépôt) : une **réimplémentation Python
  indépendante** de l'évaluation des `let` et des valeurs scalaires de `grammar_doric_temple.txt`.
- Il compare chaque valeur scalaire au document du monument converti en mètres, avec les mêmes
  facteurs que `MonumentLength` (1 in = 0,0254 m ; 1 ft = 0,3048 m).
- Module = demi-diamètre inférieur lu : 0,508 m pour Héphaïstos (1,016 m), 0,9524 m pour le
  Parthénon (6,249 ft).
- Colonnes 6 et 8 ; `cella = in_antis`.

**Biais connus.**
1. Ce n'est pas l'évaluateur C++. La CLI construite date du 2026-12-02 et précède la grammaire ; elle
   n'a pas été reconstruite.
2. Le module est un choix. Un module ajusté par moindres carrés améliorerait les chiffres : ils sont
   donc des **minorants** de ce qu'une seule surcharge, le module, peut atteindre.
3. Les séries, polygones et contrôles ne sont pas comparés (6 entrées).

| | Héphaïstos | Parthénon |
|---|---|---|
| Valeurs scalaires comparables | 123 (1 manquante au document) | 91 (33 absentes : cella in antis contre cellaPlan ; 1 manquante) |
| Écart ≤ 1 % | **34** | **20** |
| Écart ≤ 5 % | 76 | 34 |
| Écart ≤ 10 % | **100** | **52** |
| Écart ≤ 25 % | 113 | 78 |
| Cotes principales | stylobate −2,6 % (l.) / −2,0 % (L.) ; entraxe −1,9 % ; hauteur de colonne −1,3 % ; architrave −7,0 % | stylobate +11,9 % / +11,3 % ; entraxe **+10,8 %** ; hauteur de colonne +1,3 % |

**Statuts des valeurs des documents** (script `status.py`, hors blocs `*Controls` et `controls`)
**[M]** :

| Monument | Valeurs | Lu | Mesuré | Restitution | Déduit | Convention | Manquant | Part relevée (lu, mesuré, restitution) |
|---|---|---|---|---|---|---|---|---|
| Héphaïsteion | 189 | 127 | 9 | 0 | 22 | 27 | 4 | **72 %** |
| Parthénon | 236 | 128 | 6 | 6 | 45 | 50 | 1 | **59 %** |
| Arès | 17 | 15 | 0 | 0 | 2 | 0 | 0 | 88 % |

**Lecture.**
- **72 % des valeurs d'Héphaïstos et 59 % de celles du Parthénon sont relevées.** Par définition,
  elles ne viennent pas d'une règle. Dans un modèle « règle + surcharge » qui veut des GLB identiques,
  **chacune** de ces valeurs est une surcharge, puisque la règle ne peut pas produire le double exact
  d'une lecture de planche.
- La règle apporte donc, pour ces deux monuments, **la structure** (ce qu'on construit, dans quel
  ordre et avec quelles variantes) et **les défauts des valeurs non relevées** (conventions et
  dérivées). Elle n'apporte pas leurs cotes.
- Cela confirme le constat déjà établi (24 cotes extérieures sur 73 à 10 % près entre les deux
  temples) et donne une borne inférieure à la taille d'une surcharge : 136 valeurs au moins pour
  Héphaïstos, 140 pour le Parthénon.
- **Pour le Parthénon, la grammaire ne couvre pas la structure.** Elle ne connaît que `cella in_antis`
  ou `aucune`, alors que le document a `cellaPlan`, `prostylePorches`, `naosColonnade`, `ceilings` et
  `roof`. Elle ne sait pas non plus écrire de blocs imbriqués (§2.1).
- **Un temple réel s'écarte des règles au premier ordre.** L'entraxe du Parthénon diffère de 11 % de
  la règle de Vitruve (5 M). C'est un argument pour rendre surchargeables les **attributs dérivés**
  (`entraxe`), et pas seulement les cinq paramètres. Surcharger `entraxe` recalcule en cascade
  `demiFacade`, `stylobateWidth`, les axes et la cella.

### 2.7 Ce qui n'a pas été examiné

- **Aucune exécution de C++** : ni build, ni tests, ni GLB. Les seules exécutions sont les deux
  scripts Python du §2.6, sur les JSON du dépôt.
- **Définitions lues** : `classical_temple_grammar.cpp` en entier sauf l. 412-658 (aides d'analyse,
  lues par leurs signatures) ; `classical_grammar_column.cpp:150-279` ; `classical_temple.cpp:236-330`
  et 1597-1770.
- **Constructeurs** : lus par leurs **en-têtes** (commentaires de contrat et déclarations), pas par
  leurs définitions. C'est le cas de `classical_greek_entablature.cpp` (2 026 lignes),
  `classical_greek_pediment.cpp`, `classical_greek_roof.cpp`, `classical_greek_ceiling*.cpp`,
  `classical_greek_cella*.cpp`, `classical_greek_doric_column.cpp`, `classical_krepis.cpp`,
  `classical_lathe.cpp`, `classical_profile.cpp`, `classical_flutes.cpp` et
  `classical_temple_refinement.cpp`. La colonne « opérations élémentaires » du §2.3 repose donc sur
  les contrats écrits, **pas** sur une vérification du code.
- `classical_monument.cpp` (3 652 lignes, conversions `Monument*Settings`) : non lu. Seul l'en-tête
  est lu, par extraits (l. 1-120, 1280-1339).
- Tests : seule la liste de `test/tu_cgarchi_temple_grammar.cpp` a été lue ; les autres tests sont
  connus par grep.
- `sota_cga_shape_grammars.md` (603 lignes) : non relu. Il est connu par ce qu'en citent
  `cga_analysis.md` et `cga_comparison.md`.
- `C:\home\doc\papers\Architecture_forbidden\` : **non ouvert**, conformément à la consigne. Seul
  `cga_analysis.md` en est la source.
- `maker/wasm_api.cpp` : lu par grep. `cggraph` : non examiné.
- La syntaxe et la sémantique exactes de la CGA (CityEngine 2011 à 2024) ne sont pas vérifiées
  (§6).

---

## 3. Pistes d'intégration

> **Soumises à la validation de l'utilisateur.** Le plan du §4 suit par défaut la recommandation
> (§3.7).

**Cadre commun.** Toute piste distingue deux phases, comme le fait la CGA (attributs évalués, puis
règles) :

- **Phase « attributs »** : paramètres, attributs à défaut, surcharge, cascade, contraintes. Elle
  existe déjà (`Derive`). Sa sortie est le document `monument/v25`, validé par `ParseMonument`.
- **Phase « forme »** : ce qui est construit, où, combien de fois, dans quel ordre, et par quelle
  primitive. Elle est aujourd'hui entièrement en C++ (`BuildMonumentMesh` → `BuildTempleMesh`).

### 3.1 Piste A : grammaire géométrique complète de type CGA

- **Principe.** La phase « forme » passe dans la grammaire avec les opérations génériques :
  - `scope`, `t`, `s`, `r` ;
  - `split` (absolu, relatif, flottant), `repeat` ;
  - `comp(f|e)`, `extrude`, `offset`, `roofGable` ;
  - et, comme opérations du langage, un tour (`lathe`) et un balayage (`sweep`).
  Les constructeurs C++ disparaissent au profit de règles. La krépis devient `offset` + `extrude`
  récursif ; la frise, `split(u){T | M}*` ; la cella, `split(y)` + `extrude` ; le comble,
  `roofGable`.
- **Ancrages.**
  - Expressions et gardes de l'interprète actuel (§2.1).
  - `PrismMesh`, `BoxMesh` et `GridSolidMesh` deviendraient les noyaux d'`extrude`.
  - `SweepRectangularRing` et `BuildLathe` deviendraient des opérations du langage.
- **Ce qu'elle implique.**
  - **Empreintes GLB : rupture certaine**, et non accident. Les sommets ne sortiraient plus des
    mêmes expressions en `double` (« sans produit », §2.3), ni dans le même ordre. Les pièces
    fermées actuelles seraient redécoupées en boîtes jointives, avec des faces internes. Les contacts
    sortiraient de la liste fermée, et les tests de classement des contacts seraient à réécrire.
  - **Documents `monument/v25`** : ils restent l'entrée de la phase « attributs ».
  - **Scripts README** : inchangés.
  - **Tests** : ceux des constructeurs restent, puisque les constructeurs survivent pour les anciens
    monuments ou disparaissent avec eux. Il faut de **nouvelles références**.
- **Trade-offs.**
  - Coût : **80 à 150 j** **[E]**, par extrapolation des 26 000 lignes de `classical_*` concernées
    (`wc -l`, §2.3) et de l'histoire des lots P1 à P10.
  - Risque : très élevé. Il faut réimplémenter le savoir des registres EN, PE, CE et CG, environ 20
    lots de travail, dans un langage plus pauvre.
  - Réutilisation : faible.
  - Gain : le style devient entièrement une donnée, au sens de la CGA.
- **Surcharge JSON par bâtiment** : compatible ; c'est le modèle CGA natif.
- **Héphaïsteion et Parthénon** : ils ne pourraient passer en règle + surcharge qu'au prix de nouvelles
  empreintes. Sinon, il faut conserver le chemin C++ pour eux, et l'on aurait **deux moteurs de
  géométrie** à maintenir.
- **Verdict** : **écartée** pour les monuments relevés. À garder comme horizon pour des temples
  « libres », sans référence au bit, famille par famille (lot L7).

### 3.2 Piste B : grammaire à terminaux grossiers (disposition en grammaire, pièces savantes en C++)

- **Principe.** La grammaire décrit la **composition** : quoi, où, combien, dans quel ordre, quelle
  variante. Les **pièces savantes** restent des primitives C++ appelées par un terminal paramétré
  `insert` ; c'est le `place(Asset, params)` de l'esquisse de l'utilisateur. Croquis de syntaxe,
  illustratif et non normatif :

  ```text
  Temple     --> Krepis Peristasis Entablement Fronton Cella Plafonds Toit post Raffinement
  Peristasis --> perimeter(peristyle) { corner : Colonne(true) | side : Colonne(false) }
  Colonne(c) --> insert greek.doric.column (if c then columns.corner else columns.current)
  Entablement : has(entablature) --> insert greek.ring  insert greek.frieze  insert greek.ornaments
  ```

  - **Opérateurs de disposition**, chacun **natif** : son implémentation est la fonction C++
    existante, ce qui préserve les bits.
    - `perimeter` → `LayoutPeristyle` ;
    - `repeat` (mode « compte ») → les placements de `LayoutGreekFrieze` et `LayoutGreekOrnaments` ;
    - `split` absolu sur un axe, contrôlé à 1 mm comme le veut l'esquisse ;
    - `insert` → registre de primitives.
  - **Primitives** : une par famille de `BuildPieces`, soit environ 20 à 25 **[V]** (compte des
    champs de `Pieces`, `classical_temple.cpp:268-317`). On y trouve krépis, tour de colonne, anneau,
    triglyphe, regula, mutule, corniche rampante, comble, pièces de cella, de couronnement, de
    plafonds, de cella généralisée, de porches, de frise, de colonnade du naos, sima, couverture,
    égout.
  - **Raffinement** : passe `post`, hors des règles (R4 ; `Refine` de l'esquisse).
- **Point de conception décisif : où se calcule la mise en place ?**
  - **B-1, « layout natif »** (recommandé en MVP). La grammaire appelle une fois `LayoutTemple`,
    l'opérateur natif `layout`, puis chaque terminal consomme sa part de `TempleLayout`.
    - La grammaire fixe l'ordre, les gardes et les variantes.
    - Les coordonnées restent calculées par le C++. **Identité au bit atteignable** : mêmes appels,
      même ordre.
    - Limite : la grammaire ne « calcule » pas la disposition, elle la **désigne**.
  - **B-2, « layout en grammaire »**. Les placements (axes, rangs de triglyphes, mutules, tuiles)
    sont calculés par des expressions de la grammaire.
    - Identité au bit seulement si l'expression reproduit exactement l'ordre des opérations en
      `double` du C++. Ce n'est pas garanti sous GCC (FMA, §2.4).
    - À réserver aux familles nouvelles, ou à basculer famille par famille avec une nouvelle
      référence acceptée par l'utilisateur.
- **Ancrages.**
  - Phase « attributs » inchangée.
  - `MonumentData` → `Monument*Settings` : conversions de `classical_monument.cpp`, réutilisées
    telles quelles.
  - `Accumulator` et `AppendMapped` (`classical_temple.cpp:103-183`), à sortir de l'espace de nom
    anonyme.
  - `TempleWork` : section de l'anneau, preuves de validation, poches. **Il devient le contexte de
    dérivation partagé** entre terminaux, puisque plusieurs familles en dépendent :
    - le fronton dépend de l'entablement validé ;
    - la sima et la couverture dépendent du fronton ;
    - le comble dépend des poches de l'intérieur et des plafonds.
- **Ce qu'elle implique.**
  - **Empreintes GLB** : identiques en B-1, si l'ordre de la grammaire égale celui de
    `BuildTempleMesh`. C'est **falsifiable** : un test inverse deux terminaux et doit échouer.
  - **Documents** : inchangés, et toujours la sortie de la phase « attributs ».
  - **Scripts README** : inchangés.
  - **Tests** : les tests des constructeurs restent. S'y ajoutent des tests « grammaire = C++ »
    comparant octet par octet, dans un même binaire, les tableaux de sommets et de faces, les
    `TempleMeshPart` et les adresses (méthode de la note antérieure, §6).
  - **Ordre des refus** : `LayoutWithColumns` valide dans un ordre fixe, et les messages d'erreur des
    tests en dépendent. En B-1 l'ordre est inchangé ; en B-2 il peut changer.
- **Trade-offs.**
  - Coût : **28 à 42 j** **[E]** (lots L3 à L5).
  - Risque : moyen. Il tient aux dépendances de `TempleWork` et à l'ordre.
  - Réutilisation : maximale.
  - Gain : la grammaire décrit la **construction au niveau de la composition**. C'est le niveau de
    l'esquisse `hephaisteion.cga`, celui où les temples diffèrent par leur structure (in antis ou
    prostyle, plafonds, couverture).
  - **Limite à dire franchement** : en B-1, une partie de la « façon de construire » reste dans
    `LayoutTemple` (axes, contraction, rangs de mutules). La grammaire n'en est que la table des
    matières, tant que B-2 n'est pas engagée.
- **Surcharge JSON** : compatible, puisqu'elle porte sur la phase « attributs » (piste D).
- **Héphaïsteion et Parthénon** : règle + surcharge, au bit près, par le chemin de la grammaire.

### 3.3 Piste C : extension minimale de la grammaire actuelle

- **Principe.** On garde la sortie `monument/v25` et la géométrie C++, et l'on étend le langage pour
  qu'il couvre **la structure** des monuments existants :
  - alternatives `cellaPlan`, `prostylePorches`, `naosColonnade`, `ceilings`, `roof` ;
  - valeurs imbriquées (listes d'objets, chemins `a.b[1].c`) ;
  - `each` étendu aux blocs (rangs de murs, portes).
  Les « placements » restent des contrôles (`controls.frontAxesY`, déjà émis par `each`,
  `grammar_doric_temple.txt:108-111`).
- **Ancrages** : `Assignment::Form` (`classical_temple_grammar.cpp:414`), `Derive` et le schéma
  `monument-v25`.
- **Ce qu'elle implique.** GLB inchangés par construction : la géométrie n'est pas touchée. Aucun
  test géométrique n'est touché. Il faut écrire des règles et des conventions de rapport pour les
  blocs du Parthénon, à porter au registre.
- **Trade-offs.**
  - Coût : **6 à 10 j** **[E]**.
  - Risque : faible.
  - **Ne répond pas à la demande** : la grammaire ne décrit toujours pas la façon de construire.
  - Utile cependant comme **lot préalable** : la phase « attributs » de B en a besoin pour le
    Parthénon.
- **Surcharge** : compatible.
- **Monuments** : règle + surcharge possible, puisque la structure du Parthénon devient exprimable.

### 3.4 Piste D : couche de surcharge (modèle CityEngine), sans géométrie dans la grammaire

- **Principe.**
  - Les `let` utiles deviennent des **`attr` surchargeables** ; les `let` internes restent des
    constantes non surchargeables, comme les fonctions de la CGA.
  - Chaque clé `bloc.cle` produite est aussi surchargeable.
  - Un fichier JSON par bâtiment donne des valeurs **avec leur unité, leur statut, leurs sources et
    leur lieu**, au format d'une valeur `monument/v25`, plus les blocs que la règle ne produit pas
    (« blocs passants »).
  - La **cascade est gratuite** : l'interprète évalue déjà dans l'ordre du fichier, et chaque nom est
    défini avant usage (`classical_temple_grammar.cpp:1078-1085`, puis l'ordre de dérivation).
    Substituer la valeur surchargée au moment de son évaluation recalcule tout ce qui en dépend.
  - Une valeur surchargée garde sa représentation d'origine dans le document : `ft+in`, pouces. Sa
    conversion en mètres, pour la cascade, passe par `MonumentLength`, la même fonction que le
    lecteur.
- **Ancrages** : `Derive` (l. 1052-1183), `MonumentValue`, `ParseMonument`, `cgarchi-cli temple`.
- **Ce qu'elle implique.**
  - **Empreintes GLB identiques par construction**, dès que la surcharge reproduit le document : la
    géométrie est inchangée.
  - **Documents** : `temple_*.json` deviennent dérivés de « règle + surcharge ». Leur contenu doit
    rester égal, valeur pour valeur. L'ordre des clés n'affecte pas `ParseMonument` **[H]**, à
    vérifier par le test du lot L1.
  - **Scripts README** : ils écrivent la surcharge au lieu du document entier (Q5).
  - **Tests** : nouveaux, et sans impact sur la géométrie.
- **Trade-offs.**
  - Coût : **4 à 7 j** **[E]**.
  - Risque : faible.
  - Réutilisation : maximale.
  - **Ne met aucune géométrie dans la grammaire** : seule, elle ne répond pas à la demande. Mais elle
    livre tout de suite la moitié « attributs » du modèle CityEngine, et elle est **préalable** à B.
- **Monuments** : règle + surcharge. Selon le §2.6, la surcharge contient au moins les 136 et 140
  valeurs relevées.

### 3.5 Piste E : adopter un langage existant

- **E-1, CGA réelle compatible.**
  - Pour interpréter des `.cga` de CityEngine, il faudrait soit le moteur d'Esri, soit une
    réimplémentation de sa sémantique.
  - Le moteur est le *Procedural Runtime* (PRT SDK), propriétaire, sous licence, et son support
    Emscripten et WASM n'est pas connu **[H]**, à instruire en `/sota`.
  - La réimplémentation se heurte à des points non spécifiés publiquement : arrondi de `~` et de
    `*`, `comp(f)` enchaînés, attributs par forme (cf. `cga_analysis.md` §6.2-6.3, points restés
    **[I]**).
  - Et même compatible, la CGA ne produit que des assets ajustés au scope : on retombe sur A.
  - **Écartée.**
- **E-2, langage de script embarqué** (Lua…) : déjà écarté par la note antérieure (P5). Ses raisons
  sont inchangées : dépendance à compiler sous Emscripten, scripts exécutables lus par le MCP, fin
  de la validation stricte. **Écartée.**
- **E-3, syntaxe inspirée de la CGA, sémantique maison.** On reprend les mots de la CGA (`attr`,
  `-->`, `split`, `case`, `i()` ou `insert`) **sans prétendre** à la compatibilité. C'est le choix de
  l'esquisse de l'utilisateur (« pseudo-CGA », README §2), et c'est **la forme recommandée pour B**.
  - Coût : inclus dans B (analyseur multi-lignes).
  - Risque : faire croire à une compatibilité. D'où l'extension du fichier (Q1).

### 3.6 Comparaison

| | A | B | C | D | E-1 | E-3 |
|---|---|---|---|---|---|---|
| La grammaire décrit la construction | entière | composition (B-1), puis disposition (B-2) | non | non | entière | selon B |
| GLB des 3 monuments à l'octet | **non** | **oui** (B-1) | oui | oui | non | selon B |
| Surcharge JSON + cascade | oui | oui (via D) | oui | **oui** | partielle | oui |
| Héphaïsteion, Parthénon en règle + surcharge | au prix de nouvelles références | oui | oui | oui | non | oui |
| Coût **[E]** | 80-150 j | 28-42 j (+ D + C) | 6-10 j | 4-7 j | inconnu | inclus |
| Risque | très élevé | moyen | faible | faible | très élevé | faible |
| Réutilisation des constructeurs | faible | totale | totale | totale | nulle | — |

### 3.7 Recommandation : D, puis C limitée au besoin de B, puis B-1, puis B-2 au cas par cas

**Justification face aux autres pistes.**
1. **D d'abord.** C'est la seule piste qui livre **immédiatement** le modèle CityEngine voulu
   (attributs à défaut, surcharge par bâtiment, cascade) **sans risque sur les empreintes**. Toutes
   les autres en ont besoin : B, C et même A ont une phase « attributs ».
2. **C seulement dans la mesure où B en a besoin.** Les blocs imbriqués et les alternatives de
   structure du Parthénon sont un préalable à la phase « attributs » du Parthénon. C n'est pas un but
   en soi.
3. **B-1 ensuite**, parce que c'est la seule piste qui met la construction dans la grammaire **et**
   tient les GLB. Elle reprend le principe « placements, pas maillages » de l'esquisse de
   l'utilisateur, la recommandation P6 et l'étape E4 de la note antérieure. Elle réutilise les
   constructeurs, et donc 20 lots de savoir consigné aux registres.
4. **B-2 au cas par cas.** Le passage d'une famille de la mise en place native au calcul par la
   grammaire est une décision de l'utilisateur, prise famille par famille. Chaque passage remplace
   une empreinte par une nouvelle référence, ou montre l'identité, au moins sous MSVC.
5. **A écartée** pour les monuments relevés : rupture certaine des empreintes, et coût sans commune
   mesure. **E-1 et E-2 écartées.** **E-3 retenue comme syntaxe.**

---

## 4. Plan incrémental (PROVISOIRE, en attente de validation de l'utilisateur)

**Règle commune.**
- Tant qu'un lot n'est pas vert, le suivant ne commence pas.
- Les empreintes de référence sont celles d'`opus --monument hephaistos|parthenon|ares` **avant le
  lot L1**, relevées par `sha256sum` sur un `opus.exe` reconstruit. Les constituer est la tâche 0 de
  L0.
- Chaque lot met à jour le journal de prédictions (§4.2), le registre §10 et la dette (`debt_cgarchi.md`).
- Base du plan : commit `3442ad1` (mémoire « commits amendés » : le citer comme parent stable, pas le
  HEAD).

### 4.1 Lots

| Lot | Contenu | Critère d'acceptation, falsifiable | Effort **[E]** |
|---|---|---|---|
| **L0 Mesure** | (a) Reconstruire `cgarchi-cli` et `opus`, relever les 3 empreintes GLB de référence. (b) Refaire la mesure du §2.6 avec **l'évaluateur C++** (`cgarchi-cli temple --params … --document`), au module lu et au module ajusté. (c) Compter, par un algorithme glouton qui suppose la cascade, le **nombre minimal de surcharges** pour amener toutes les valeurs d'Héphaïstos à 1 mm, puis à 1 % : les surcharges « structurantes » (module, entraxe, hauteurs) ont-elles un effet de levier ? (d) Inventorier les blocs et formes de valeur que la grammaire ne sait pas produire (Héphaïstos : 6 blocs géométriques sur 12 ; Parthénon : 5 blocs imbriqués). **Constat du 2026-12-16** : le txt (`doric-temple/v1`), son interprète et les commandes `temple` et `temple-params` de `cgarchi-cli` sont retirés (décision U-23 de `temple_grammar_plan.md`, document d'exécution §12.9) ; dernier état qui les contient : étiquette `doric-temple-v1-last` (commit `86bcd5a`), hors de l'historique de `main`, qui passe de `3442ad1` à `9d7bc49` sans commit qui contienne les deux voies. Le temple se dérive par `cgarchi-cli grammar doric-temple/v2`, qui n'écrit pas de document `monument/v25`. | (b) reproduit les comptes du §2.6 à ±2 valeurs. **Sinon**, l'instrument Python ou l'évaluateur C++ a un écart, à expliquer avant toute suite. (c) Seuil de décision fixé **avant** la mesure : si plus de 90 % des valeurs non relevées d'Héphaïstos demandent une surcharge propre pour tenir 1 %, la cascade n'a pas d'effet de levier. La recommandation passe alors à « document complet conservé + grammaire pour les temples libres » (Q4, option b) | 0,5-1 j |
| **L1 Surcharge (D)** | `attr` surchargeable (et `let` interne) ; fichier de surcharge `monument-override/v1` (Q5), aux valeurs de forme `monument/v25` et aux blocs passants ; cascade ; refus stricts ; `cgarchi-cli temple --override` ; consignation au registre (§1.3) | (1) Pour Héphaïsteion, grammaire + surcharge **tirée de `temple_hephaistos.json`** → document égal **valeur pour valeur** (`ParseMonument` des deux, puis comparaison de `MonumentData`) **et** GLB d'opus de sha256 égal à la référence L0. (2) Cas négatif : une surcharge d'une clé inconnue est refusée avec son chemin. Une surcharge d'unité incompatible (`ft` sur un compte) est refusée. (3) Cascade : surcharger `entraxe` change `krepis.stylobateWidth`, mais pas un `stylobateWidth` lui aussi surchargé. (4) Détecteur validé sur un cas positif : une surcharge volontairement fausse d'un pouce fait **échouer** le test d'égalité du GLB | 4-7 j |
| **L2 Structure du Parthénon (C, minimale)** | Valeurs imbriquées et alternatives `cellaPlan`, `prostylePorches`, `naosColonnade`, `ceilings`, `roof`, avec des défauts conventionnels portés au registre | (1) Parthénon : grammaire (8 colonnes, `cella = prostyle`) + surcharge → GLB sha256 égal à la référence. (2) Arès : idem. (3) La grammaire **sans** surcharge, à 8 colonnes, construit sans refus. (4) Cas négatif : `cella = prostyle` avec `interior` est refusé (exclusion MO-P10), au même message que le lecteur | 5-9 j |
| **L3 Noyau de forme (B-1)** | Analyseur multi-lignes (jetons avec ligne), résolution statique des noms, arbre de formes à environnement persistant (§2.4), opérateurs natifs `layout`, `perimeter`, `repeat` (compte), `split` absolu ; registre `insert` ; `Accumulator` et `AppendMapped` partagés ; premiers terminaux `krepis` et `greek.doric.column` | (1) Temple réduit à krépis + péristyle + colonnes : tableaux de sommets et de faces, `TempleMeshPart` et adresses **égaux octet pour octet** à `BuildTempleMesh` (même binaire), pour Héphaïstos, le Parthénon et les variantes du test du temple. (2) **Cas négatif nommé** : inverser `Krepis` et `Peristasis` dans la grammaire de test **doit** faire échouer (1). (3) Bornes : une grammaire à `repeat` de 10⁶ est refusée avant toute allocation | 10-14 j |
| **L4 Entablement, fronton, cella (B-1)** | Terminaux de l'anneau, des triglyphes, regulae et mutules, du fronton (contexte `TempleWork` partagé), de la cella, de l'intérieur, du couronnement, des plafonds | (1) Héphaïsteion complet par la grammaire : GLB sha256 = référence L0. (2) Variantes : sans entablement, chaque `DoricCornerStrategy`, avec raffinement (passe `post`) : identité du maillage dans le même binaire. (3) Les tests de classement des contacts passent **sans modification** | 10-15 j |
| **L5 Parthénon et couverture (B-1)** | Cella généralisée, porches prostyles, frise de la cella, colonnade du naos, plafonds des ptéras, sima, couverture, égout | (1) Parthénon complet par la grammaire : GLB sha256 = référence. Arès idem. (2) `opus` bascule sur le chemin de la grammaire, et ses trois GLB sont inchangés. (3) Pic mémoire du Parthénon ≤ 1,05 × 629 Mio (`peak.ps1`) | 8-13 j |
| **L6 Exposition** | MCP (`build_temple`, `temple_params`), CLI documentée ; maker selon Q9 | Surface `Parameter` existante inchangée (`the_parameter_surface_of_the_classical_shapes_is_pinned`) ; `check_monuments.mjs` vert après reconstruction de maker (accord de l'utilisateur) | 2-4 j |
| **L7 B-2 au cas par cas** (hors cible) | Par famille : mise en place calculée par la grammaire (par exemple rangs de tuiles, caissons) | Par famille : identité au bit sous MSVC **et** sous ci-linux, ou nouvelle référence acceptée par écrit | non chiffré |

**Totaux** **[E]** :
- MVP (L0 + L1) : **5 à 9 j** ;
- avec la structure du Parthénon (L2) : 10 à 17 j ;
- cible B-1 au bit près sur les trois monuments (L0 à L6) : **40 à 65 j**.

Méthode : addition des lots, chacun estimé par analogie avec les lots P du plan 4 de taille
comparable. Marge **±50 %**, portée surtout par L4 et L5 (dépendances de `TempleWork`, non lues en
détail).

**Réserves nommées.**
- **R-1, instrument du §2.6.** Évaluateur Python indépendant. Levée en L0 (b). Le biais de signe est
  inconnu.
- **R-2, FMA.** Identité « grammaire = C++ » sous GCC non garantie dès qu'une coordonnée est calculée
  par la grammaire, ce qui est le cas de B-2, pas de B-1. Levée : ci-linux sur L7. Le biais attendu
  va vers l'échec.
- **R-3, ordre des clés.** L'ordre des clés du document dérivé n'affecte pas `ParseMonument` **[H]**.
  Levée en L1 (1).
- **R-4, dépendances entre terminaux.** Le nombre de dépendances de `TempleWork` entre terminaux est
  estimé d'après les commentaires de `Pieces` (§2.3), pas d'après le code. Levée en L3 et L4. Biais :
  c'est un **minorant** du coût.
- **R-5, aller-retour JSON.** Le document dérivé passe par un aller-retour `double` → JSON → `double`
  (`ordered_json::dump`) qui est supposé sans perte **[H]** (représentation la plus courte qui se
  relit à l'identique). Levée en L1 (1).

### 4.2 Journal de prédictions

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| §2.6 | L'évaluateur C++ donne les mêmes comptes que `measure.py` (34, 76, 100, 113 sur 123 pour Héphaïstos ; 20, 34, 52, 78 sur 91 pour le Parthénon) | `cgarchi-cli temple --document` + comparaison | instrument retiré, mesure non rejouable telle quelle. **Constat du 2026-12-16** : le txt (`doric-temple/v1`), son interprète et les commandes `temple` et `temple-params` de `cgarchi-cli` sont retirés (décision U-23 de `temple_grammar_plan.md`, document d'exécution §12.9) ; dernier état qui les contient : étiquette `doric-temple-v1-last` (commit `86bcd5a`), hors de l'historique de `main`, qui passe de `3442ad1` à `9d7bc49` sans commit qui contienne les deux voies. Le temple se dérive par `cgarchi-cli grammar doric-temple/v2`, qui n'écrit pas de document `monument/v25`. | | |
| L0 (c) | Moins de 60 % des valeurs non relevées d'Héphaïstos demandent une surcharge propre à 1 % (la cascade a un effet de levier) | Algorithme glouton sur l'évaluateur C++ | à remplir | | |
| L1 | GLB d'Héphaïsteion par grammaire + surcharge identique à l'octet | `sha256sum`, opus | à remplir | | |
| L1 | Surcharge d'Héphaïsteion ≥ 136 valeurs (relevées) + blocs passants | Comptage du fichier produit | à remplir | | |
| L3 | Identité octet pour octet krépis + colonnes, 3 monuments | Test dans un même binaire | à remplir | | |
| L4-L5 | Effort réel dans la fourchette 18-28 j | Journal des lots | à remplir | | |

---

## 5. Questions à l'utilisateur (avec recommandation par défaut)

| # | Question | Recommandation par défaut |
|---|---|---|
| Q1 | **Extension et nom du fichier.** `.cga`, `.txt` ou autre ? | **Pas `.cga`** : il ferait croire à une compatibilité CityEngine. Proposition : `data/grammar_doric_temple.grammar`, avec l'en-tête `grammar doric-temple/v2` (version incrémentée, puisque le langage change). `.txt` est acceptable si l'on préfère ne pas renommer |
| Q2 | **Compatibilité CityEngine visée ?** | **Non** : syntaxe inspirée (E-3), sémantique maison documentée dans l'en-tête, comme aujourd'hui. Une compatibilité demanderait PRT ou une rétro-spécification (§3.5, §6) |
| Q3 | **Granularité des primitives C++** | **Une primitive par famille de `BuildPieces`**, soit environ 20 à 25 (B-1), avec la colonne dorique grecque **entière** comme primitive. L'affinage, par exemple le chapiteau en sous-règles, est une décision ultérieure (E6 de la note antérieure) |
| Q4 | **Sort des documents complets** `temple_*.json` | **(a)** Ils deviennent des **artefacts dérivés** de « règle + surcharge », conservés et commités pour comparaison et pour maker, avec un test d'égalité. **(b)**, repli si L0 (c) montre l'absence d'effet de levier : ils restent la source, et la grammaire sert aux temples libres |
| Q5 | **Format et origine de la surcharge** | JSON `monument-override/v1` : mêmes objets de valeur que `monument/v25` (unité, statut, sources, lieu), clés à chemin comme les scripts (`cellaPlan.crossWalls[1].door.width`), plus des blocs passants. **Écrit par `*_from_readme.py`**, jamais à la main, pour garder la règle « jamais à la main » des documents |
| Q6 | **Quels noms sont surchargeables ?** | Les `attr`, et toute clé `bloc.cle` produite. Les `let` internes ne le sont pas (fonctions de la CGA). Une surcharge d'un nom non surchargeable est **refusée**, et non ignorée |
| Q7 | **Statut d'une valeur recalculée en cascade** | « déduit », avec le lieu « grammaire, l. N ». Les sources de ses entrées surchargées sont citées (union), pour que la traçabilité survive à la cascade |
| Q8 | **Contraintes (`require`) après surcharge** | Elles s'évaluent **après** la surcharge. Une contrainte de règle violée par un relevé est-elle un refus ou un avertissement consigné ? Défaut : **refus**, avec option de déclarer la contrainte `advisory` (rapport de l'écart, comme le `report gap` de l'esquisse, DG-2) |
| Q9 | **Exposition** | CLI et MCP d'abord (L6). Pas d'entrée maker nouvelle tant que la surface `Parameter` n'a pas d'annotations de groupe et d'unité (`cga_comparison.md` §3, point 1) |
| Q10 | **B-2 (mise en place calculée par la grammaire)** : l'accepte-t-on au prix de nouvelles empreintes, famille par famille ? | Pas avant la fin de L5. Ensuite, au cas par cas, pour des familles sans valeur historique au bit (rangs de tuiles, caissons) |

---

## 6. À instruire en `/sota` plutôt qu'ici

- **Sémantique exacte de la CGA** (Müller et al. 2006 ; manuel CityEngine) :
  - arrondi de `~` et de `*` ;
  - `comp(f)` enchaînés ;
  - héritage des attributs par forme ;
  - ordre d'évaluation des `attr` surchargés.
  Les points `[I]` de `cga_analysis.md` §6.2-6.3 en dépendent.
- **Procedural Runtime d'Esri** : licence, plateformes, support WASM. C'est une condition de E-1.
- **Grammaires paramétriques concurrentes** : CGA++ (formes et règles comme valeurs), *Vitruvian Shape
  Grammar*, *Shape Grammar Libraries*. Elles sont déjà partiellement couvertes par
  `sota_cga_shape_grammars.md`, à relire pour vérifier qu'aucune ne traite déjà la **cascade de
  surcharges avec traçabilité par valeur**.
- **Contraintes géométriques dans les grammaires** : sommes égales au parent, contacts entre pièces,
  conflit d'angle. `cga_analysis.md` §10 signale que l'affirmation de `sota_cga_shape_grammars.md`
  (l. 376, 380) est contredite par la règle du Parthénon.
