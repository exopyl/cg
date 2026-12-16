# Étude T3 : valeurs partagées entre les terminaux de la bibliothèque `temple` (Dt-15)

Statut : **étude de conception, soumise à l'utilisateur** (2026-12-13). Aucun code n'est modifié.
Elle tranche Dt-15 (`../../../debt_cgarchi.md` §9), traite PO-7 et Dt-16
(`temple_grammar_implementation.md` §4.6, §5.6), et doit être décidée **avant** l'écriture des
déclarations de domaine de T3 (`temple_grammar_plan.md` §8, T3).

Marques : **[V]** vérifié par lecture, avec fichier:ligne ; **[M]** mesuré, instrument nommé ;
**[E]** estimé, méthode donnée ; **[H]** hypothèse, avec ce qui la confirmerait.

---

**Numérotation (décision U-11 du 2026-12-13).** Les amendements que la première version de cette étude
appelait A-7 (genre objet de bibliothèque) et A-8 (formes déclarées) portent les numéros **A-8** et
**A-9** : A-7 était déjà la règle des bornes à 2⁵³ (U-10). Les renvois ci-dessous sont renumérotés.
Réponses de l'utilisateur aux questions du §10 : les réponses par défaut, toutes retenues (U-11 du plan).

## 0. Résumé

- Le besoin n'est **pas** d'abord numérique. Les valeurs numériques partagées (module, cotes de la
  cella, hauteur de colonne) se règlent par des `let` : c'est PO-7, et c'est sans risque pour le bit
  (§2.2). Le vrai besoin porte sur des **objets C++ dérivés** : réglages convertis, preuves de
  validation (`CheckedEntablature`, `CheckedPediment`), mises en place (`PeristyleLayout`,
  `FriezeLayout`, `OrnamentLayout`, `CellaLayout`), maillages instanciés. Ils sont aujourd'hui portés
  par `TempleWork` et `TempleLayout` (§2.1).
- Deux contraintes héritées pèsent sur toute solution. (1) `CheckedPediment` exige **l'adresse même**
  des réglages d'entablement validés : une copie égale est refusée par `std::logic_error`
  (`classical_greek_pediment_detail.h:55-58`) [V]. (2) Un terminal de suite n'admet **aucun**
  argument nommé (`shape_grammar_core_library.cpp:82-83`) [V].
- **Recommandation : piste C, des objets de bibliothèque typés, rendus par des terminaux
  constructeurs et liés par une ancre (`->`).** Ils sont passés en arguments positionnels d'un
  genre déclaré, et le chargeur vérifie leur type. Les valeurs numériques passent par des `let`
  (PO-7). Aucun contexte mutable n'est ajouté. Le flux de données est ainsi visible dans le texte et
  vérifié au chargement, sauf l'ordre, qui reste dynamique (`ancre-absente`, déjà spécifiée). Le
  noyau reste générique (un nom de type et un `std::any`), et le mécanisme `emit`/`reduce`, prévu
  pour les rosaces et la micro-architecture, reste ouvert.
- La forme du plan T3, un « contexte de dérivation de la bibliothèque », reste le **repli** si
  l'utilisateur refuse d'amender la spécification. C'est la piste A2 : elle demande moins de travail,
  mais le flux de données est caché et la vérification statique plus faible.
- Les 8 questions numérotées sont au §10, chacune avec sa réponse par défaut.

## 1. État de l'existant (lecture du 2026-12-13)

| Point | Constat | Source |
|---|---|---|
| Signature d'une implémentation | `PiecesFunction = void (const TerminalCall &, PieceOutput &)` ; `SequenceFunction = vector<SequenceElement> (const TerminalCall &)`. Aucun paramètre de contexte | `shape_grammar_core_library.h:139-140` [V] |
| Contenu d'un appel | nom, position, forme (repère), arguments positionnels (`Num`, `Str`, `Frame`), arguments nommés **donnés** | `shape_grammar_core_library.h:102-118` [V] |
| Sortie d'un terminal | pièces et champs d'ancre `double` seulement (`Anchor (field, double)`) | `shape_grammar_core_library.h:121-130` [V] |
| Liaison d'ancre | champs copiés dans `m_globals["a.f"]` comme `Value` numérique | `shape_grammar_core.cpp:504-515` [V] |
| Terminal de suite | ni argument nommé, ni ancre (refus au `Add`) | `shape_grammar_core_library.cpp:81-83` [V] |
| Registre | `shared_ptr<const LibraryRegistry>` gardé par l'arbre et partagé par toutes les dérivations (C-43) | `temple_grammar_implementation.md` l. 80 [V] ; `shape_grammar_core.cpp:202` [V] |
| État dans une fermeture | les bibliothèques d'essai capturent un journal (`[calls]`) : un état partagé entre dérivations est déjà **possible** par capture, sans être prévu | `test/tu_cgarchi_shape_grammar_libraries.h:78, 90, 108` [V] |
| Charge d'un élément de suite | `std::any`, opaque, lue par un terminal de la même bibliothèque (O-5) | spécification §8.4 ; `shape_grammar_core_library.h:132-137` [V] |
| Ancres | globales, une liaison effective, multiplicité vérifiée au chargement ; un site dans une boucle est `ancre-dupliquee` | spécification §8.3 (l. 339-355) [V] |
| Plan T3 | « Les mesures partagées […] vivent dans un **contexte de dérivation** de la bibliothèque, créé par dérivation et détruit avec elle. Il n'y a pas d'état statique » | `temple_grammar_plan.md:491-493` [V] |

**Conséquence.** Le seul moyen actuel de partager un objet C++ entre deux exécutions d'une même
dérivation est l'état capturé dans une fermeture. Le registre étant partagé et `const` (C-43), cet
état serait commun à toutes les dérivations, et périmé de l'une à la suivante. Il serait aussi
exposé à une course si deux dérivations s'exécutaient en parallèle : le noyau, lui, est réentrant
(`Deriver` local à `Derive`, `shape_grammar_core.cpp:198-207`) [V]. Cette voie est écartée (piste E).

## 2. Cartographie des besoins

### 2.1 Par terminal prévu (plan §6, 13 terminaux)

« Bloc » désigne un bloc de clés du txt (`grammar_doric_temple.txt`). Nombre de clés par bloc
[M, `awk` sur le txt, comptage des lignes `clé =` entre `=> bloc {` et `}`] : krepis 11, peristyle 6,
controls 2, columns 22, entablature 50, pediment 7, cella 32, soit 130. Ce total recoupe le §3.2 du
document d'exécution : 125 scalaires, plus 2 suites, 1 polygone et 2 contrôles.

| Terminal | Primitive appelée | Données lues, hors de ses propres arguments | Source |
|---|---|---|---|
| `krepisCourse` (B-2) | extrusion d'un rectangle, `float(halfWidth)`, `extrudeToMesh (zBottom, zTop)` | aucune : boîte et cotes calculées par la grammaire | `classical_krepis.cpp:136-146` [V] |
| `column(kind)` | `BuildGreekDoricColumnMesh (MonumentColumnSettings (data, corner))`, construite **une fois par sorte** | bloc columns (22 clés) ; z = `stylobateTop` de `LayoutKrepis` (bloc krepis) ; ancre EN10 `double(float(height)) + T.z` | `classical_temple.cpp:817-818, 1255, 1267-1270` ; `classical_monument.cpp:2081-2144` [V] |
| `ring` | `SweepRectangularRing (SectionOnce (work), halfWidth, halfDepth, entablatureFoot)` | `MeasuredEntablature` (bloc entablature, 50 clés) ; `PeristyleLayout::halfWidth/halfDepth` (bloc peristyle) ; pied EN10 (blocs columns et krepis, ou ancre) ; contrôle d'égalité float des deux hauteurs de colonne | `classical_temple.cpp:257-262, 851-852, 1263-1272` [V] |
| `frieze()` (suite) | `PlaceFrieze (MeasuredEntablature, PeristyleLayout)` | entablature, `PeristyleLayout` **complète** (`SideAxes` parcourt `p.columns`) | `classical_temple.cpp:1273` ; `classical_greek_entablature.cpp:150-162, 1783-1806` [V] |
| `regulae()`, `mutules()` (suites) | `PlaceOrnaments (measured, peristyle, frieze)` | entablature, peristyle, `FriezeLayout` | `classical_temple.cpp:1274-1275` [V] |
| `triglyph(p)` | `TriglyphMeshOf (settings, peristyle, piece, zFoot)` | réglages d'entablement, `PeristyleLayout`, pied | `classical_greek_entablature.cpp:1251, 2004-2005` [V] |
| `regula(p)`, `mutule(p)` | `OrnamentMeshOf (settings, peristyle, ornaments, piece, zFoot, scratch)` | idem, plus l'**`OrnamentLayout` entière** : la pièce ne porte qu'une plage (`firstGutta`, `guttaCount`) dans `guttae` ou `mutuleGuttae` | `classical_greek_entablature.cpp:1307, 2006-2009` ; `classical_greek_entablature.h:459, 479-484` [V] |
| `rakingCornice(Front\|Back)`, `roofPocket()` | `BuildPedimentPieces (CheckedPediment, CheckedEntablature, peristyle, zFoot, …)`, qui rend les trois pièces d'un coup | `CheckPediment (pediment, CheckedEntablature)` : **même adresse** de réglages d'entablement ; peristyle ; pied ; contrôle `RequirePedimentTopWithinCrown` | `classical_temple.cpp:865-866, 1281-1282` ; `classical_greek_pediment_detail.h:31-58` [V] |
| `cellaPieces` | `LayoutGreekCella (cella, KrepisLayout)`, puis `BuildGreekCellaPieces` | bloc cella ; `KrepisLayout` (`steps[0].halfDepth`, `halfWidth`, `stylobateTop`) ; **toutes** les colonnes placées et leurs étendues (contrôle de contact) ; face intérieure de l'anneau (peristyle, `innerFace`) ; dessus de l'anneau (pied + `Bounds ().back ()`) | `classical_temple.cpp:870, 974-1003` ; `classical_greek_cella.cpp:48-78, 130-138, 199-209` [V] |
| `porchAxes()` (suite) | `CellaLayout::porchColumns` | la `CellaLayout` du terminal précédent | `classical_temple.cpp:1684-1685` ; `classical_greek_cella.cpp:223` [V] |
| colonne de porche | `BuildGreekDoricColumnMesh (MonumentPorchSettings (data).column)` | **deux blocs** : `MonumentPorchSettings` lit cella **et** columns (`MonumentColumnSettings (data, false)`) | `classical_monument.cpp:2480-2497` ; `classical_temple.cpp:875` [V] |

**Validations croisées de `LayoutWithColumns`.** Elles s'exécutent toutes **avant** la première
pièce : TE4 sur les rangées et les voisines d'angle, TE3 (pieds sur le stylobate), égalité float des
deux hauteurs de colonne, sommet du fronton sous le couronnement, cella hors des colonnes, dans
l'anneau et sous son dessus (`classical_temple.cpp:1239-1243, 1259, 1268-1269, 1282, 983-1003`) [V].
Chacune lit au moins deux familles. Dans la voie `.grammar`, il faut leur trouver un terminal
porteur (question Q-4). Aucune ne se déclenche sur les 140 cas admis [M, T0-g].

### 2.2 Valeurs numériques partagées : PO-7

Les références entre blocs du txt ont été inventoriées par `grep -oE
"\b(krepis|peristyle|columns|entablature|pediment|cella)\.[A-Za-z]+"` [M] : **32 occurrences de 23
clés distinctes sur 18 lignes**. L'instrument est un majorant pour les homonymes (aucun dans le txt
à la relecture des 18 lignes) et un minorant pour les indirections, que le txt n'a pas. Les clés
visées sont `columns.height` (3), `entablature.*` (13 clés, 16 occurrences ; « 14 clés, 17 occurrences » à l'origine, recompté en T4 [M], les totaux 23 et 32 étant justes), `cella.*` (7 clés,
10 occurrences), `krepis.stylobateLength` (2), `pediment.rakingRun` (1).

**Pourquoi le passage en `let` garde le bit [V].** Le txt évalue la clé dans l'`Evaluator`, garde le
`double` **avant** `JsonNumber` (`stored.number = x`, `classical_temple_grammar.cpp:688-692`) et le
relit par son nom. Un `let` évalue la même expression, dans le même évaluateur extrait (DT-1) : il
produit le même `double`. Aucune des 23 clés n'est un compte (unité `1`) : l'arrondi de `JsonNumber`
ne s'applique à aucune.

**Règle de réécriture, condition du bit.** Il faut copier l'arbre d'expression tel quel et ne
remplacer que le nom :

- `0.43 * columns.height` devient `0.43 * hauteurColonne`, avec `let hauteurColonne = 11.1 * M` ;
- jamais `0.43 * 11.1 * M`, qui change l'arbre ;
- jamais de factorisation par `M`.

L'ordre gauche-droite des additions de `wallTop` et de `corniceHeight` est conservé. C'est une
contrainte de **relecture**, pas d'outil : un test de parité des valeurs (F-data) la vérifie.

**Piège de nom.** `cella` est un paramètre (`param cella`) : ni un `let`, ni une ancre ne doit
reprendre les préfixes de bloc. La spécification §4 sépare les espaces de noms des valeurs et des
ancres ; un lecteur, lui, ne les séparerait pas.

### 2.3 Charge : l'opération la plus fréquente

Par dérivation, les terminaux s'exécutent ainsi [M, T0 §3.5, comptes de parties] :

- ornements : triglyphes 12c − 4, regulae 12c − 4, mutules 24c − 4, soit **48c − 12** exécutions ;
- colonnes du péristyle : 6c − 2 exécutions.

À c = 12, cela fait **564 + 70 = 634 exécutions**. L'opération la plus fréquente est donc
« exécuter un terminal d'élément qui lit une mise en place commune ».

- **Recalcul par appel** (piste B pure) : chaque exécution recalcule `CheckEntablature`,
  `MeasureEntablature`, `LayoutPeristyle`, `PlaceFrieze` et, pour une regula ou une mutule,
  `PlaceOrnaments`. Chacun est en O(c), d'où un total en **O(c²)**. Les colonnes reconstruiraient
  leur tour à chaque pose : 70 constructions au lieu de 2 à c = 12. Ordre de grandeur [E, sans
  mesure du coût unitaire] : de quelques dizaines à quelques centaines de ms par temple. Une
  construction complète coûte aujourd'hui environ 70 ms [M, PO-5]. La suite de parité (M et K,
  plusieurs centaines de constructions) en serait multipliée. **Réserve R-1**, §9.
- **Partage** (pistes A et C) : O(1) par exécution, soit une recherche plus une copie de
  `shared_ptr`. Total en O(c), comme `BuildTempleMesh`.

La mémoïsation est donc **nécessaire** : la piste B pure est écartée par la charge, non par goût.
Reste à savoir où vit l'objet mémoïsé : dans un contexte caché (A) ou dans une valeur nommée de la
grammaire (C).

## 3. Contraintes que toute piste doit respecter

| Réf. | Contrainte | Origine |
|---|---|---|
| K-1 | Parité au bit : chaque valeur garde son **lieu de calcul**. Ce que le txt calcule dans l'`Evaluator` reste dans l'`Evaluator` (`let`) ; ce que le C++ calcule (conversions, `Layout*`) reste dans les mêmes fonctions C++. Déplacer un calcul de l'un vers l'autre change l'exposition à la contraction FMA sous GCC (ci-linux) | plan §4, R-FMA ; mémoire `ci-linux-gcc-fma` |
| K-2 | Les réglages d'entablement validés gardent une adresse fixe, au moins aussi longtemps que les preuves `CheckedEntablature` et `CheckedPediment` qui les désignent. Le fronton exige l'**identité** d'adresse | `classical_greek_entablature_detail.h:30-45` ; `classical_greek_pediment_detail.h:31-58` [V] |
| K-3 | Aucun état statique, aucun état partagé entre dérivations ; le noyau reste réentrant | plan T3 ; §1 |
| K-4 | Noyau sans en-tête de domaine (Q8, détecteur de T2) | plan §1 ; implémentation §5.3 |
| K-5 | Vérification au chargement autant que possible (U-7, PO-6) | implémentation §5.0 |
| K-6 | Conversion `Monument*Settings` commune, sans comparateur de `*Settings` (C-10) ; l'adaptateur remplit `MonumentData` sans document (§3.2) | implémentation C-10, §3.2 |
| K-7 | Ne pas préempter `emit`/`reduce` (F-6), prévus pour la pierre des rosaces et `BuildNetwork` | plan §7 ; `shape_grammar_feasibility.md` §2.3 |

## 4. Pistes

### A. Contexte de dérivation de bibliothèque (la forme du plan T3)

**Principe.** Une `LibraryDeclaration` fournit une fabrique de contexte. `Derive` crée un contexte
par bibliothèque citée par `uses`, au début de la dérivation, et le détruit à la fin. Chaque
implémentation le reçoit : un champ de `TerminalCall`, ou un troisième paramètre. Le type est une
base abstraite ou un `std::any`, que la bibliothèque convertit. Les terminaux écrivent et lisent
dans le contexte : `ring` y range `MeasuredEntablature`, la section et le pied ; `triglyph` et
`cellaPieces` les lisent.

- **A1, contexte opaque.** Le noyau ne sait rien de son contenu. Si un terminal lit avant
  l'écriture, c'est une faute de la bibliothèque (`logic_error`) ou un refus `primitive`.
- **A2, faits déclarés.** Chaque `TerminalDeclaration` déclare les faits qu'elle écrit et qu'elle
  lit (des noms). Le chargeur vérifie que tout fait lu a au moins un site d'écriture, sur le modèle
  de la règle statique des ancres (§8.3). À la dérivation, lire un fait non écrit est une faute
  nommée.

| Critère | Évaluation |
|---|---|
| Ancrage | plan T3 (l. 491-493) ; `TempleWork` (`classical_temple.cpp:239-254`) en est l'équivalent C++ |
| Spécification | A1 : aucune syntaxe, un paragraphe sur l'ordre (la dérivation porte des effets cachés). A2 : idem, plus une catégorie (`ancre-absente` étendue, ou une nouvelle catégorie) et la règle statique |
| Vérification statique | A1 : **aucune**. A2 : existence d'un producteur seulement. Ni l'une ni l'autre ne type la donnée, et le texte de la grammaire ne montre pas la dépendance : intervertir `Entablement` et `Cella` charge sans faute |
| Parité | neutre, si K-1 est respecté. Risque propre : un contexte « commode » invite à calculer en C++ ce que le txt calculait dans l'évaluateur (`wallTop` depuis la hauteur de colonne), ce qui viole K-1 |
| Grammaires futures | ouvre une **porte dérobée** : une bibliothèque de rosace ou de micro-architecture peut accumuler ses champs ou ses courbes dans son contexte et les réduire dans un terminal. C'est un `emit`/`reduce` privé, sans l'ordre ni les bornes du noyau (K-7). Les terminaux deviennent impurs : la mémoïsation par arguments, prévue au noyau (`shape_grammar_feasibility.md` §2.3, « Instanciation »), n'est plus applicable sans risque |
| Effort [E] | A1 : 0,5 j ; A2 : 1 à 1,5 j, plus les tests vus rouges |

### B. Arguments explicites seulement (`let`, arguments nommés, ancres numériques)

**Principe.** Chaque terminal reçoit tout ce qu'il lit, les blocs de clés compris, et recalcule ses
objets dérivés à chaque appel.

| Critère | Évaluation |
|---|---|
| Spécification | amendement obligatoire : arguments nommés sur un terminal de suite (`frieze`, `regulae`, `mutules` lisent 50 clés d'entablement) |
| Volume | le bloc entablature (50 clés) répété sur `ring`, `frieze`, `regulae`, `mutules`, `triglyph`, `regula`, `mutule`, `rakingCornice` ×2, `roofPocket` et `cellaPieces` : de l'ordre de **500 lignes** d'arguments copiées [E, 50 × 10] ; chaque copie est un lieu d'écart possible |
| Vérification statique | **maximale** sur les clés (C-33 existant), mais rien ne garantit que les copies soient égales. Un écart d'un ulp entre deux copies produit un temple faux sans aucune faute |
| Parité | bit garanti par construction (recalcul déterministe dans le même binaire). K-2 est tenu dans chaque appel |
| Charge | O(c²) en exécutions, colonnes reconstruites à chaque pose (§2.3) : **écartée par la charge** sans mémoïsation, et la mémoïsation ramène à A ou à C |
| Effort [E] | 0,5 j de noyau ; coût reporté sur l'écriture et la relecture de la grammaire |

**B′, groupes d'arguments nommés.** Un bloc de clés est déclaré une fois en tête de grammaire, puis
cité par nom sur chaque terminal. Le volume et le risque de copies divergentes disparaissent. Le
recalcul (O(c²)) demeure, et sa mémoïsation demande encore un lieu de stockage par dérivation. B′
n'est donc qu'une moitié de C, sans le typage des objets dérivés.

### C. Objets de bibliothèque typés, liés par ancre (recommandée)

**Principe.** Un terminal **constructeur** ne produit aucune pièce (forme déjà admise : `essais.rien`,
`test/tu_cgarchi_shape_grammar_libraries.h:155`). Il reçoit un bloc de clés en arguments nommés
(DT-3) et rend un **objet** immuable, d'un type déclaré par la bibliothèque, lié par `-> nom`. Les
terminaux suivants reçoivent cet objet en argument positionnel du même type. L'objet porte, côté
C++ :

- les réglages convertis, à adresse fixe (K-2) ;
- les preuves de validation ;
- les mises en place ;
- les maillages construits une fois.

Côté noyau, il n'est qu'un nom de type et un `std::any` (K-4).

Esquisse, non normative (pseudocode, noms à fixer) :

    Temple  --> Donnees Krepis Peristyle Entablement Fronton Cella
    Donnees --> {
        temple.krepis { stylobateWidth = 2 * (demiFacade + Dc / 2 + margeAngle) m ... } -> kr
        temple.peristyle { frontColumns = colonnes 1 ... } -> pe
        temple.columns { height = hauteurColonne m convention @C ... } @ (0, 0, zStylobate) -> co
        temple.entablature { architraveHeight = hauteurArchitrave m convention @C ... } -> en
        temple.pediment (en) { rakingRun = pente ratio convention @C ... } -> pd
    }
    Colonne(x: num, y: num, k: str) --> temple.column (co, k) @ (x, y, zStylobate)
    Entablement --> {
        temple.ring (en, pe, co.sommet)
        each p in temple.frieze (en, pe)   : temple.triglyph (p, co.sommet)
        each p in temple.regulae (en, pe)  : temple.regula (p, co.sommet)
        each p in temple.mutules (en, pe)  : temple.mutule (p, co.sommet)
    }
    Fronton --> temple.rakingCornice (pd, pe, co.sommet, "Front") ...
    Cella : cella == "in_antis" --> {
        temple.cella (co) { longWallSpan = porteeMur m convention @H ... } -> ce
        temple.cellaPieces (ce, kr, pe, co, en, co.sommet) -> cl
        each p in temple.porchAxes (cl) : temple.porchColumn (ce, p)
    }

Points de l'esquisse :

- **Une seule copie des 130 clés**, dans six constructeurs, aux noms du txt (DT-3, C-5). Le
  couplage à `MonumentData` (Dt-1) se confine aux constructeurs.
- **Conversions à deux blocs.** `MonumentPorchSettings` lit cella et columns : `temple.cella (co)`
  reçoit l'objet des colonnes.
- **K-2.** `temple.pediment (en)` reçoit l'objet d'entablement, valide son fronton contre la preuve
  que l'objet garde, et retient l'objet (`shared_ptr`) pour que l'adresse vive autant que lui.
- **Suites sans arguments nommés.** `frieze (en, pe)` est un terminal de suite à arguments
  positionnels seulement : la restriction de `shape_grammar_core_library.cpp:82-83` **n'a pas à
  être levée**. Chaque élément porte dans sa charge (O-5) la pièce et un `shared_ptr` vers la mise
  en place commune (frise ou ornements). `regula (p)` y trouve l'`OrnamentLayout` entière.
- **EN10 reste dans la grammaire** (DT-4 et mutation de T5). Le pied `co.sommet`, `double(float(height))
  + T.z`, est un champ numérique du constructeur des colonnes, qu'on place au-dessus du stylobate. Il
  est lu comme argument par l'anneau, les ornements, le fronton et la cella, qui construisent dans le
  repère du monde. **Observation** : dans le pseudocode du plan §5 (l. 218),
  `Colonne --> temple.column(kind) @ … -> sommet` est appelé depuis une boucle `for`. Selon §8.3, ce
  site serait `ancre-dupliquee` au chargement [V par lecture de la règle]. Lier `sommet` une fois,
  sur le constructeur, règle ce point.
- **Instanciation.** `co` construit les deux tours une fois (`classical_temple.cpp:817-818`).
  `temple.column (co, k)` émet le maillage retenu : 2 constructions au lieu de 6c − 2.

| Critère | Évaluation |
|---|---|
| Ancrage | ancres DT-4 et §8.3 (liaison, multiplicité, `ancre-absente`) ; charge opaque O-5 ; constructeur sans pièce (`essais.rien`) ; `TempleWork`, dont les objets deviennent des valeurs nommées |
| Spécification | **amendement A-8** (§7) : genre « objet de bibliothèque » ; ancre pouvant porter un objet ; argument positionnel d'un type déclaré ; un objet ne se lit que comme argument de terminal, ni dans une expression, ni comme paramètre formel |
| Vérification statique | **au chargement** : type de chaque argument objet contre la déclaration (`type`) ; existence d'un site de liaison et type identique sur tous les sites (`nom-inconnu`, `type`) ; multiplicité (`ancre-dupliquee`) ; clés, unités et formes des 130 clés, une seule fois (C-33, plus Dt-16). **À la dérivation** seulement : l'ordre (`ancre-absente`, déjà spécifiée, E4b) |
| Parité | K-1 tenu par construction : les objets appellent les mêmes conversions et les mêmes `Layout*` sur des réglages égaux au bit (F-data, T0-h [M] sur 140 cas) ; les `let` gardent le calcul dans l'évaluateur. Écart **non visible par P1-P3** : l'ordre des refus change (validation à la construction de l'objet, au lieu de `LayoutWithColumns`). P5 ne compare que les catégories d'instanciation (spécification §9), donc hors critère |
| Charge | O(1) par exécution d'élément ; O(c) par dérivation (§2.3) |
| Grammaires futures | générique : une rosace peut lier un `cadre` et le passer à ses compartiments. La **collecte** (pierre = cadre − ∪ champs, `BuildNetwork`) reste l'affaire d'`emit`/`reduce` : un objet lié est immuable et à liaison unique, il ne peut pas servir d'accumulateur (K-7 respecté). Terminaux purs : la mémoïsation du noyau reste possible |
| Effort [E] | noyau 1,5 à 2,5 j : genre, déclaration des types, champ objet d'ancre, contrôles du chargeur, liaison à la dérivation, un test vu rouge par contrôle. À ajouter à T3 (2 à 4 j au plan), qui en retire la conception d'un contexte |

**C′, objets à l'instanciation** (`let en = temple.entablature { … }`). C'est la variante la plus
statique : l'ordre lui-même serait vérifié par la règle de portée des `let` (§4). Elle est écartée
pour trois raisons :

1. un constructeur sous une garde jamais vraie (cella `aucune`) serait tout de même construit et
   validé, alors que le txt ne produit pas le bloc ;
2. `primitive` deviendrait une catégorie d'instanciation (nouvel amendement) ;
3. la cella dépend du pied EN10, connu à la dérivation seulement (C-22 : pas d'ancre dans un `let`).

### D. Charge des éléments de suite seule (aucun amendement)

**Principe.** On ne fait transiter les objets que par la charge O-5, de la suite vers l'élément.

**Limite.** Le besoin n'est couvert que pour les familles itérées : triglyphes, ornements, porches.
L'anneau, le fronton et la cella ne sont pas des éléments de suite, et les suites ne reçoivent pas
d'arguments nommés. Ce n'est pas une piste complète, c'est un **sous-mécanisme** de C : la charge
porte le `shared_ptr` de la mise en place.

### E. État capturé dans les fermetures de la bibliothèque

Écartée (§1) : contraire à K-3 (registre partagé et `const`, réentrance, état périmé entre deux
dérivations), et invisible au chargeur.

### F. Terminaux grossiers (un terminal par famille, sans partage)

**Principe.** Un terminal `temple.entablement` émet l'anneau, les triglyphes, les regulae et les
mutules d'un coup (`detail::BuildEntablaturePieces`, `classical_greek_entablature.cpp:1992-2011`), un
autre le fronton entier, un autre la cella et ses porches.

**Bilan.** Le besoin de partage baisse fortement, mais pas à zéro : la cella lit encore l'entablement
et les colonnes, le fronton la preuve d'entablement. La granularité du plan (§6, 13 terminaux, DT-5)
est abandonnée, ainsi que les mutations de T5 (« regulae avant triglyphes ») portées par la
grammaire. Ce n'est qu'un **repli** si C et A sont refusés.

## 5. Compromis

| | A1 | A2 | B | B′ | **C** | F |
|---|---|---|---|---|---|---|
| Amendement de la spécification | ≈ 0 | petit | moyen (suites) | moyen | **moyen (A-8)** | 0 |
| Clés écrites une seule fois | oui | oui | **non** (≈ 500 lignes) | oui | **oui** | oui |
| Dépendances visibles dans le texte | non | non | oui | oui | **oui** | partiellement |
| Type de la donnée partagée vérifié au chargement | non | non | sans objet | non | **oui** | sans objet |
| Producteur absent vu au chargement | non | oui | sans objet | sans objet | **oui** | sans objet |
| Ordre producteur → lecteur | faute de bibliothèque | dynamique | sans objet | sans objet | **dynamique, catégorie existante** | sans objet |
| Charge par élément | O(1) | O(1) | O(c) | O(c) | **O(1)** | sans objet |
| Porte dérobée vers `emit`/`reduce` | **oui** | **oui** | non | non | **non** | non |
| Terminaux purs | non | non | oui | oui | **oui** | oui |
| Granularité du plan conservée | oui | oui | oui | oui | **oui** | non |
| Effort noyau [E] | 0,5 j | 1-1,5 j | 0,5 j | 1-1,5 j | **1,5-2,5 j** | 0 |

Le coût de C est l'amendement et environ 1 à 2 jours de plus que A1. Ce qu'il achète : les
dépendances écrites, leur type vérifié au chargement, des terminaux purs, et l'absence d'un canal
d'effets cachés que les grammaires suivantes emprunteraient faute de mieux.

## 6. Recommandation

**C, avec les valeurs numériques en `let` (PO-7) et Dt-16 levée dans le même lot.**

1. **Vérification statique (K-5).** C est la seule piste où le chargeur vérifie le type de ce qui
   circule entre terminaux. Les fautes d'ordre tombent dans une catégorie déjà spécifiée et testée
   (`ancre-absente`, E4b).
2. **Charge.** O(1) par élément et deux tours construits au lieu de 6c − 2 (§2.3). B pure est
   écartée par la charge.
3. **Contraintes héritées.** K-2, l'adresse du fronton, devient une propriété de possession :
   l'objet fronton retient l'objet entablement. Elle ne repose plus sur une discipline d'ordre
   dans un contexte mutable.
4. **Noyau générique, formalisme commun (K-4, K-7, F-3).** C étend les ancres DT-4 sans toucher à
   `emit`/`reduce`. A créerait un second mécanisme d'effets, concurrent de celui que
   `shape_grammar_feasibility.md` §2.3 réserve au noyau.
5. **Parité (K-1).** C est neutre. Ses objets rangent les résultats des mêmes fonctions, sur des
   réglages contrôlés au bit par F-data (§3.2 du document d'exécution, contrôle prévu en T3).

**Repli** : A2, si l'utilisateur refuse l'amendement A-8. Il faudrait alors au minimum les faits
déclarés (A2 plutôt qu'A1), et une convention qui interdise d'accumuler dans le contexte (K-7).

**Ce que la recommandation ne règle pas.** Le découpage de `BuildPedimentPieces` en trois
terminaux, et le lieu des validations croisées (Q-4).

## 7. Amendements et inscriptions qu'entraîne la recommandation

À appliquer **après** la décision de l'utilisateur, par l'agent chargé des documents. Rien n'est
appliqué ici.

| Document | Changement |
|---|---|
| Spécification, **A-8** | §3 : un argument positionnel de terminal peut être un nom d'objet (`a` ou `a.f`) ; §4 : l'espace des ancres porte des objets ; §5 : genre « objet `bibliotheque.Type` », non admis dans une expression, un garde, un `let` ni un paramètre formel ; §8.3 : un champ d'ancre peut être un objet, type identique sur tous les sites de liaison (`type` sinon) ; §9 : sans nouvelle catégorie (`type`, `nom-inconnu`, `ancre-absente`, `ancre-dupliquee` couvrent les cas) ; §10 : un exemple E14 (objet lié, lu, mal typé, lu avant liaison) |
| Spécification, **A-9** (Dt-16) | §5 : chaque clé nommée déclare ses formes admises (expression, série, polygone, `manquant`) ; une autre forme est `type` au chargement, sujet la clé |
| Plan T3 | remplacer « contexte de dérivation » (l. 491-493) par « objets de bibliothèque liés par ancre » ; ajouter les terminaux constructeurs (6) ; corriger le pseudocode §5 l. 218 (liaison de `sommet` hors de la boucle) |
| Registre (`temple_grammar_implementation.md` §2) | conventions : forme d'une déclaration de type d'objet ; objet immuable ; pas d'objet dans une étiquette de pièce (`MeshPart::tag`), pour qu'aucun objet ne survive à la dérivation ; validations croisées et leur terminal porteur (Q-4) |
| `debt_cgarchi.md` §9 | Dt-15 levée (renvoi à cette étude) ; Dt-16 levée si A-9 est retenu ; Dt-1 précisée : couplage à `MonumentData` confiné aux constructeurs |

## 8. Plan d'exécution proposé (pour le `developer`, après décision)

Chaque étape doit être vue rouge avant d'être déclarée verte. Les prédictions vont au journal (§9)
**avant** le build.

| # | Étape | Critère d'acceptation (falsifiable) |
|---|---|---|
| 1 | Amendements A-8 et A-9 approuvés et inscrits | texte de la spécification ; exemple E14 écrit avant le code |
| 2 | Noyau : genre objet, types déclarés par la bibliothèque, champ objet d'ancre, argument positionnel objet, formes déclarées (A-9) | un test **rouge, contrôle neutralisé** pour chacun : type d'argument objet, type divergent entre sites, champ objet lu dans une expression, objet lu avant liaison, forme non admise ; détecteur de domaine (`grep` des includes `classical_`, `gothic_` dans `shape_grammar_core*`) à 0, et à 1 sur une copie altérée |
| 3 | Bibliothèque d'essai étendue (constructeur, objet, suite qui porte l'objet dans la charge) | E14 conforme ; les 157 documents du txt égaux à l'octet avant et après (même instrument qu'en T2) |
| 4 | Constructeurs `temple.*` (6) et contrôle F-data : `MonumentData` de l'adaptateur contre `ParseMonument` du document txt, champ à champ (table `ScalarFields`) | 140 / 140 cas admis égaux ; **rouge** sur une clé altérée d'1 ulp `float` (C-6) |
| 5 | Terminaux de pièces et de suites (13) sur les objets | critère T3 du plan : chaque famille égale à l'octet à sa plage de `BuildTempleMesh` pour le cas par défaut ; sha256 des 3 GLB d'opus inchangés sous MSVC Release |
| 6 | Grammaire : `let` de PO-7 | les 23 clés référencées égales au bit à la valeur du txt sur M et K (F-data) ; **rouge** sur une réécriture fautive volontaire (`0.43 * 11.1 * M`) sur au moins un cas [H : la mutation change au moins un `double` sur 140 cas ; sinon, en choisir une autre et le noter] |

## 9. Journal de prédictions (à alimenter en T3)

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| 2 | 5 contrôles nouveaux, chacun rouge une fois neutralisé | mutation scriptée, restauration contrôlée par sha256 | 28 contrôles (17 noyau, 11 bibliothèque), 28 rouges | plus de contrôles que prévu | `Add`, fautes de bibliothèque, arguments des terminaux |
| 3 | 157 / 157 documents du txt inchangés | relevé avant / après, `cmp` | 157 / 157 | aucun | — |
| 4 | F-data 140 / 140 ; rouge sur 1 ulp `float` | comparateur champ à champ | 140 / 140 ; rouge | aucun | — |
| 5 | 7 familles sur 7 égales à l'octet au premier essai (plan T3) | test par famille | 7 / 7 | aucun | — |
| 5 | durée d'une construction par la voie `.grammar` du même ordre que la voie txt (± 50 %) à c = 12 | instrument de temps, MSVC Release | 67,6 ms contre 60,3 ms (+ 12 %) | aucun | — |
| 6 | 23 clés égales au bit ; mutation rouge | F-data | reportée en T4 (« tous les `let` du txt », plan) ; **T4 (2026-12-13)** : 23 clés égales au bit sur les 140 cas (cella : 70 cas `in_antis`) ; `0.43 * 11.1 * M` rouge sur 40 cas sur 140 (document d'exécution §7.3) | — | périmètre |

**Réserves nommées.**

- **R-1, coût unitaire des recalculs (§2.3).** La conclusion « B pure écartée par la charge »
  repose sur un coût de `PlaceFrieze`, `PlaceOrnaments` et `BuildGreekDoricColumnMesh` **non
  mesuré**. Biais : majorant de l'écart si ces fonctions sont plus rapides que supposé. Levée :
  chronométrer ces trois fonctions à c = 12 sous MSVC Release. Même levée, la recommandation tient
  par les autres critères (statique, K-7).
- **R-2, découpage du fronton.** `BuildPedimentPieces` rend trois pièces d'un coup
  (`classical_greek_pediment.cpp:949`). Trois terminaux distincts recalculeraient ou partageraient
  ce résultat ; c'est non examiné. Levée : lecture du corps de `BuildPedimentPieces` en tête de
  l'étape 5. Repli : un terminal `temple.pediment` qui émet ses trois pièces dans l'ordre Front,
  Back, comble.
- **R-3, aller-retour JSON.** Le remplissage direct de `MonumentData` suppose qu'il est
  l'identité, ce qui est [M] sur 140 cas (T0-h), mais [H] hors corpus. Levée : F-data sur K et sur
  les cas complémentaires de T8.

## 10. Questions à l'utilisateur

| # | Question | Réponse par défaut recommandée |
|---|---|---|
| Q-1 | Quel mécanisme pour les objets partagés entre terminaux : objets typés liés par ancre (C), contexte à faits déclarés (A2) ou contexte opaque (A1) ? | **C**, avec l'amendement A-8 ; A2 en repli si l'amendement est refusé ; A1 jamais |
| Q-2 | Les valeurs numériques partagées passent-elles par des `let` (PO-7), avec la règle de réécriture du §2.2 (arbre copié, nom seul remplacé, aucune factorisation) ? | **Oui** ; aucune valeur numérique dans un objet qui ne vienne d'une primitive C++ |
| Q-3 | Les objets sont-ils produits à la dérivation (ancre) ou à l'instanciation (`let`, C′) ? | **À la dérivation** : constructeurs sous garde non exécutés, comme les blocs du txt ; ordre dynamique en `ancre-absente` |
| Q-4 | Les validations croisées de `LayoutWithColumns` (TE3, TE4, hauteurs de colonne en float, sommet du fronton, cella dans l'anneau) doivent-elles être reproduites par la voie `.grammar` ? | **Oui**, chacune dans le premier terminal qui détient toutes ses entrées, refus en `primitive`. Sinon une grammaire future qui viole TE4 produirait un temple interpénétré sans faute. L'ordre des refus diffère de la voie txt, hors P5 |
| Q-5 | Dt-16 : déclarer les formes admises de chaque clé nommée (A-9) dès T3 ? | **Oui** : 130 clés, dont 2 séries, 1 polygone et 1 `manquant`. Une faute de forme est vue au chargement plutôt qu'en `primitive` à la dérivation |
| Q-6 | Un objet peut-il être passé à un paramètre formel de règle ou lu dans une expression ? | **Non** au MVP : seulement en argument de terminal (les ancres étant globales, une règle les lit directement). Porte ouverte pour la micro-architecture (portée par instance, F-3) |
| Q-7 | Le maillage de colonne est-il construit une fois par l'objet `co` (instanciation dans la bibliothèque) ou par une mémoïsation générale du noyau ? | **Par l'objet**, en T3. La mémoïsation du noyau (`shape_grammar_feasibility.md` §2.3) reste à concevoir avec un second client |
| Q-8 | Le pied EN10 (`sommet`) est-il lié une fois sur le constructeur des colonnes, plutôt que sur `temple.column` dans la boucle comme dans le pseudocode du plan §5 ? | **Oui** : la liaison dans la boucle est `ancre-dupliquee` selon §8.3 ; la mutation EN10 de T5 reste portée par la grammaire (expression du placement du constructeur) |

## 11. Ce qui n'a pas été examiné

- Le corps de `BuildPedimentPieces` et de `BuildGreekCellaPieces` : leur découpage en terminaux plus
  fins (R-2) et l'existence d'un état interne entre pièces.
- Le rôle de `OrnamentScratch` au-delà de sa déclaration (`classical_greek_entablature.cpp:1299-1303`,
  deux tampons) : présumé tampon de performance sans effet sur le bit [H]. À confirmer en relisant
  `OrnamentMeshOf`.
- Le coût mesuré de `BuildGreekDoricColumnMesh`, `PlaceFrieze` et `PlaceOrnaments` (R-1).
- La correspondance des unités du `.grammar` vers `MonumentData` dans l'adaptateur (`deg` contre le
  mot du document, `classical_temple_grammar.cpp:188, 237`), et l'écriture de `readme` (PO-2).
- Les exceptions des primitives du temple autres que `std::invalid_argument` (point ouvert du §5.6
  du document d'exécution) : non inventoriées. `CheckedPediment` lève au moins `std::logic_error`
  sur un appariement d'adresses (`classical_greek_pediment_detail.h:55-58`) ; c'est une faute de
  programme, à laisser se propager (C-42).
- Le code du noyau en cours de modification (amendement A-6, budget des fonctions `let`) : lu avant
  ce changement. Les lignes citées dans `shape_grammar_core*.{h,cpp}` peuvent avoir bougé.
- La voie des raffinements (`AppendMapped`, stations) et les familles hors périmètre (intérieur,
  plafonds, sima, couverture), qui lisent aussi `TempleWork` : la piste C s'y étend a priori, sans
  vérification.
- La contraction FMA éventuelle de GCC **dans** l'`Evaluator` : commune aux deux voies, elle ne
  menace pas la parité entre elles sur une même plateforme [H].
