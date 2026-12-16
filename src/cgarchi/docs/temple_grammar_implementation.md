# Exécution : grammaire `.grammar` du temple dorique

Document d'exécution du plan `temple_grammar_plan.md` (arrêté le 2026-12-12, décision U-3). Il porte
le **registre des conventions** (§2) et le **journal d'exécution** (§3 et suivants). Le plan garde les
décisions et le découpage ; ce document garde ce qui a été fait, mesuré et consigné.

Statuts : **[V]** vérifié par lecture ou exécution ; **[M]** mesuré, avec l'instrument ; **[E]** estimé,
avec la méthode ; **[H]** hypothèse, avec ce qui la lèverait. Causes d'écart : liste fermée de la
discipline de conception (1 affirmation sur l'existant non vérifiée ; 2 instrument de mesure biaisé ;
3 hypothèse d'environnement ou d'outillage non vérifiée ; 4 structure de données conçue sans charge ;
5 critère d'acceptation non falsifiable ; 6 excès de pessimisme ; 7 mécanisme de vérification
neutralisé par le code).

## 1. État

| Lot | État | Section |
|---|---|---|
| T0 | fait et **clos** le 2026-12-12 : la spécification `temple_grammar_language.md` est approuvée par l'utilisateur le 2026-12-12, choix O-1 à O-9 compris (U-5 du plan) | §3 |
| T1 | **fait** le 2026-12-12 (MSVC ; ci-linux à confirmer) ; correctifs de la revue (I-1, m-1 à m-7) faits le 2026-12-12 (§4.7) ; PO-6 et PO-11 tranchés le 2026-12-12 (U-7 du plan) | §4 |
| T2 | livré le 2026-12-13 (U-7) ; correctifs de la revue de T2 (U-9) faits le 2026-12-13 ; amendements A-6 et A-7 (U-10) faits le 2026-12-13 | §5, §5.7, §5.8 |
| T3 | fait le 2026-12-13 (U-11 du plan ; MSVC, ci-linux à confirmer) ; correctifs de la revue de T3 (U-12) faits le 2026-12-13 | §6, §6.7 |
| T4 | ouvert le 2026-12-13 (U-13 du plan) ; correctifs de la revue de T4 (U-14) faits le 2026-12-13 | §7, §7.7 |
| T5 | exécuté le 2026-12-13 (U-15 du plan ; MSVC, ci-linux à confirmer) ; correctifs de la revue de T5 (U-16) faits le 2026-12-13 | §8, §8.8 |
| T6 | exécuté le 2026-12-14 (U-17 du plan ; MSVC, ci-linux à confirmer) ; correctifs de la revue de T6 (U-18) faits le 2026-12-15 | §9, §10 |
| T7 | exécuté le 2026-12-15 (U-18 du plan ; MSVC, ci-linux à confirmer) ; suites différées d'un jour faute de mémoire (§10.4) | §10 |
| T8 | correctifs de la revue de T7 et T8 exécutés le 2026-12-15 (U-19 du plan ; MSVC, ci-linux et `ci-linux-clang-fma` à confirmer) ; correctifs de la revue de T8 (U-20) faits le 2026-12-15, suite longue et `TU` complet non rejoués (mémoire) | §11, §11.9 |
| T9 | ouvert le 2026-12-15 (U-21 du plan ; MSVC, ci-linux à confirmer) ; référence de remplacement figée, retrait du txt préparé et **non exécuté** (PO-1 : relevé ci-linux non fourni) ; correctifs de la revue de T9 et 140 documents figés (U-22) faits le 2026-12-16 ; **retrait du txt exécuté** le 2026-12-16 (U-23 : accord de l'utilisateur, relevé de CI vert rapporté par lui, journaux non lus), R1 à R8 ; CI verte sur `9d7bc49` (statut vert rapporté par l'utilisateur, journaux non lus) ; correctifs de la revue du retrait faits le 2026-12-16 | §12, §12.8, §12.9, §12.10 |

## 2. Registre des conventions

Inscrites en T0 (2026-12-12). Le texte ci-dessous fait foi ; le plan (§12) y renvoie.

| Réf. | Convention | Source | Inscrite |
|---|---|---|---|
| C-1 | **Portée de D-G5 et D-G11.** D-G5 (gardes structurées en JSON, sans chaîne d'expression) et D-G11 (la grammaire n'exprime jamais une cote calculée), `../../../plan_implementation_orders.md:119, 125` [V 2026-12-12], régissent la grammaire de colonne `grammar/v2` et elle seule. La famille `.grammar` (et la grammaire txt `doric-temple/v1` qui la précède) admet des expressions textuelles et des cotes calculées. La grammaire txt contredisait déjà les deux décisions sans que l'écart soit consigné (Dt-3) : il l'est ici. Ce qui reste de D-G11 : une cote qui dépend d'un arrondi de producteur se lit par une ancre (C-4), elle ne se recalcule pas. **Amendé au lot C4 de la colonne (2026-12-16)** : `grammar/v2` est retiré ; D-G1 à D-G11 deviennent historiques. La colonne `colonne-cinq-ordres/v2` tient D-G11 de fait, sans l'exiger (aucune cote recalculée par l'évaluateur, `column_grammar_feasibility.md` §1) | plan §12 ; `shape_grammar_feasibility.md` §4.6 | T0 |
| C-2 | **Parité.** P1-P3 sont comparés à l'octet (tableau de sommets `float`, tableau de faces, suite des `TempleMeshPart`) ; P4 compare les GLB à l'octet ; P5 compare la catégorie d'erreur structurée et le paramètre ou la clé identifiés, selon le §4 du plan et les catégories de la spécification (`temple_grammar_language.md` §9) | plan §4 | T0 |
| C-3 | **Ordre d'émission** = ordre de dérivation : en profondeur d'abord, de gauche à droite, itérations par indice croissant (DT-2) | plan §1 | T0 |
| C-4 | **Ancres** : valeur rendue par le terminal, avec l'arrondi de son producteur (DT-4) | plan §1 | T0 |
| C-5 | **Arguments des terminaux savants** = clés du schéma `monument/v25` (DT-3, QB-2) | plan §1, §13 | T0 |
| C-6 | **Mutation de cote dans un cas négatif** : 1 ulp `float` relatif, jamais 1 ulp `double` | plan §9 | T0 |
| C-7 | **Empreintes figées après T9** : table **MSVC seule**. Une table ci-linux n'est figée que si l'utilisateur fournit un relevé ci-linux ; jusque-là, le txt et les tests de comparaison entre les deux voies sont conservés (référence de Linux) | plan §8 (T9) ; décision de l'utilisateur du 2026-12-12 sur PO-1 | T0, amendée le 2026-12-12 |
| C-8 | **Corpus K** (cas complémentaires admis) : `colonnes` ∈ {4, 6, 8, 10, 12} × `module` ∈ {`0.10000000000000002`, `2.9999999999999996`, `0.13`, `0.25`, `0.42`, `0.7`, `1.15`, `1.9`, `2.45`} × `cella` ∈ {`in_antis`, `aucune`}, 90 cas ; R complété à 17 cas (plan §9). Les sept intermédiaires sont un choix sans source, fixé une fois pour toutes | choix de T0, sans source ; le plan (§9) demandait un ensemble « déterministe documenté » | T0 |
| C-9 | **Catégorie P5 d'une erreur du txt** : lue dans le motif du message ; le sujet d'une contrainte `require` est le premier mot de son message s'il nomme un paramètre déclaré (`ClassifyTxtError`, `test/tu_cgarchi_temple_grammar_reference.cpp`). Dette Dt-8 | choix de T0, sans source : le txt n'a pas de catégorie structurée | T0 |
| C-10 | **Frontière `Monument*Settings` sans comparateur.** La conversion est une fonction commune aux deux voies : son égalité découle de l'égalité au bit de `MonumentData` (contrôlée en T0 sur la voie txt, en T3 pour l'adaptateur), et P1-P3 la contrôlent en aval | décision de l'utilisateur du 2026-12-12 sur PO-3 (lecture proposée en T0, sans autre source) | 2026-12-12 |
| O-1 | **Syntaxe orientée lignes** : corps sur une ligne ou en bloc `{ }`, continuation dans `( )` et `[ ]` (spécification §2, §3) | spécification §12, approuvée le 2026-12-12 (U-5) | T0, à l'acceptation |
| O-2 | **Genre déclaré des paramètres formels** (`s: str`) ; paramètres des fonctions `let` de genre `num` seulement | idem | T0, à l'acceptation |
| O-3 | **Ancres globales à liaison unique**, multiplicité calculée au chargement (spécification §8.3) | idem | T0, à l'acceptation |
| O-4 | **Composition sans addition depuis l'identité** (spécification §8.1) | idem | T0, à l'acceptation |
| O-5 | **Charge opaque des éléments de suite** (spécification §8.4) | idem | T0, à l'acceptation |
| O-6 | **Forme `controle` retirée** : l'adaptateur du péristyle pose le drapeau `controls` et les axes | idem | T0, à l'acceptation |
| O-7 | **Limites** : 100 000 itérations par boucle, 10⁶ exécutions de terminaux, 2²⁴ faces | idem | T0, à l'acceptation |
| O-8 | **Faute de paramètre à la ligne de sa déclaration**, y compris pour une valeur donnée | idem | T0, à l'acceptation |
| O-9 | **Catégories d'erreur** du §9 de la spécification, noms en français sans accent : identifiants stables | idem | T0, à l'acceptation |
| C-11 | **Première faute quand plusieurs coexistent** : les phases s'enchaînent dans l'ordre de la spécification (§1) et chacune parcourt le texte dans l'ordre ; la phase des noms passe toute la grammaire avant celle des genres, et celle des genres traite les `let` et `require` avant les règles. Une faute de genre à la l. 3 cède donc devant une faute de nom à la l. 9 | choix de T1, sans source : la spécification dit « première faute » sans ordre entre phases | T1 |
| C-12 | **Identifiant de grammaire** : `<nom>/v2`, nom non vide, version exactement `v2` ; autre chose = `en-tete` (« identifiant inconnu ») | spécification §9 pour la catégorie ; la forme `<nom>/<version>` est lue de Q4 (`doric-temple/v2`) | T1 |
| C-13 | **`uses` après l'en-tête** = `syntaxe` (instruction mal placée), et non `en-tete` | choix de T1, sans source | T1 |
| C-14 | **Valeur d'énumération répétée** = `declaration` (sujet : le paramètre) | choix de T1, sans source : §9 ne liste que l'énumération vide | T1 |
| C-15 | **Unité de paramètre** autre que `m`, ou sur un paramètre non `real` = `declaration` | la règle est du §5 (F-1) ; la catégorie est un choix de T1 | T1 |
| C-16 | **Valeur d'argument nommé** de genre `num` (expression), les listes de `serie` et `polygone` de genre `num` ; une chaîne en argument = `type` | choix de T1 appuyé sur §5 (aucun argument de terminal `str` dans `boites` ni dans `monument/v25` [H, à vérifier en T3 sur les clés du document]) | T1 |
| C-17 | **Unité `1` sur une liste** (`serie`, `polygone`) et **`manquant` avec `convention` ou des sources** = `type` (sujet : la clé) | choix de T1, sans source | T1 |
| C-18 | **Terminal lu comme une valeur** (`x = boites.boite`) = `type` | choix de T1, sans source | T1 |
| C-19 | **Axiome absent** = `declaration`, ligne 0, sujet vide | choix de T1, sans source : §9 liste « axiome sans règle ou à paramètres », pas l'absence | T1 |
| C-20 | **Alternatives d'un symbole à paramètres formels différents** (nombre, noms ou genres) = `declaration` (sujet : le symbole, ligne de la première alternative divergente) | choix de T1, sans source | T1 |
| C-21 | **Cycle hors d'atteinte de l'axiome** : refusé (`recursion`) comme un cycle atteint ; le parcours reprend depuis chaque symbole non atteint, dans l'ordre du texte | §7 dit « le graphe d'appel » sans restreindre à la partie atteinte ; l'ordre de parcours au-delà de l'axiome est un choix de T1 | T1 |
| C-22 | **Champ d'ancre lu dans un `let` ou un `require`** = `nom-inconnu` : une ancre n'est liée qu'à la dérivation | choix de T1, déduit de §4 (portée) et §8.3, non écrit | T1 |
| C-23 | **Colonnes** comptées en octets depuis 1 (le texte est ASCII hors chaînes et commentaires) | choix de T1, sans source | T1 |
| C-24 | **Noms** : `shape_grammar_core_expr.{h,cpp}` (plan, T1), `shape_grammar_core_language.{h,cpp}` (choix de T1 : le plan réserve `shape_grammar_core.{h,cpp}` au noyau de T2), espace `cgarchi::shape_grammar` (choix de T1) | plan T1 et T2 | T1 |
| C-25 | **Profondeurs bornées à 64 (256 jusqu'à U-7), refus au chargement en `limite`** (expression, blocs d'étapes, chaîne d'appels de symboles ; définitions et positions : spécification §7, [A-2]). Le **décompte** est un choix : parenthèses et éléments `each` comptent un niveau, un bloc d'arguments n'en compte pas, une chaîne compte ses symboles départ compris ; une faute de profondeur d'expression est détectée à l'**ouverture** du 65e niveau (parenthèse, unaire, `not`, `if`, appel) ou à la construction du nœud qui le dépasse (opérateur binaire, élément `each`). Un cycle plus long que 64 symboles est signalé `limite` avant `recursion` (ordre du parcours). La borne vaut **aussi pour le txt**, dont l'analyseur d'expressions est le même : `TempleGrammarError` « expression trop profonde : plus de 64 niveaux imbriques », à la ligne de l'instruction ; aucun des 157 résultats du corpus ne change [M, §4.7.3 pour 256, §5 pour 64]. Borne abaissée de 256 à 64 par U-7 (PO-11, option b : marge de pile). Dette Dt-12 | décision de l'utilisateur du 2026-12-12 (I-1) pour la catégorie et le moment ; U-7 (2026-12-12) pour la valeur 64 ; décompte et application au txt : choix du correctif, sans source | 2026-12-12 |
| C-26 | **Marque d'ordre UTF-8** en tête du texte ignorée, colonnes de la ligne 1 comptées après elle ; ailleurs `lexique` | décision de l'utilisateur du 2026-12-12 (m-4), spécification §2 [A-1] ; le décompte des colonnes est un choix | 2026-12-12 |
| C-27 | **`NOMBRE` non fini** (`1e999`, valeur `strtod` infinie) = `lexique` dans le `.grammar`, à la position du nombre ; le txt n'est pas changé. Un sous-dépassement (`1e-999`, valeur 0) est admis | décision de l'utilisateur du 2026-12-12 (m-5) ; absent de la spécification (Dt-10) | 2026-12-12 |
| C-28 | **Faute de syntaxe sous une `(` ou un `[` ouvert sur une ligne antérieure** (fins de ligne ignorées) : ligne et colonne restent celles du jeton fautif ; le motif se termine par « ('(' ouverte l. N) » ou « ('[' ouvert l. N) », N la ligne de l'ouverture la plus interne encore ouverte. Rien n'est ajouté si l'ouverture est sur la ligne de la faute | décision de l'utilisateur du 2026-12-12 (m-3) pour la citation ; la forme du motif et le choix de l'ouverture la plus interne sont des choix sans source | 2026-12-12 |
| C-29 | **Variable réservée d'un élément `each` de liste** (`min max floor round sqrt`, que le noyau du txt admet) = `syntaxe`, à la position du mot `each` (l'arbre ne garde pas celle de la variable), détectée dans la **phase des noms** : elle cède donc devant une faute de syntaxe écrite plus loin (C-11) | décision de l'utilisateur du 2026-12-12 (m-1), spécification §2 pour la règle ; position et phase : choix sans source | 2026-12-12 |
| C-30 | **Position d'une expression entre parenthèses** = sa `(`, pour toute faute qui la désigne, y compris un nom inconnu écrit `(x)` | spécification §9 (« premier jeton de la construction fautive ») ; décision de l'utilisateur du 2026-12-12 (m-2) ; l'extension au nom isolé entre parenthèses est une lecture du correctif | 2026-12-12 |
| C-31 | **Fichiers de T2** : registre générique des bibliothèques dans `shape_grammar_core_library.{h,cpp}` (choix de T2) ; instanciation, dérivation et puits maillage dans `shape_grammar_core.{h,cpp}` (nom du plan) ; déclarations de domaine hors du noyau (`shape_grammar_temple*` en T3, Q8) ; bibliothèques de test `boites` (spécification §10) et `essais` (formes d'arguments, refus, pièce non triangulée, terminal sans pièce, nuage de sommets) dans `test/tu_cgarchi_shape_grammar_libraries.h` | plan T2 et Q8 ; U-7 ; noms des fichiers ajoutés et bibliothèque `essais` : choix sans source | T2 |
| C-32 | **Forme d'une déclaration** : nom, sorte (pièces ou suite), genres des arguments positionnels, arguments nommés (clé, unité, requis), champs d'ancre, implémentation. La **forme** d'un argument nommé (expression, série, polygone, `manquant`) n'est pas déclarée : une forme que le terminal ne sait pas lire est un refus de la primitive (`primitive`). `manquant` compte comme donné. Un terminal de suite n'a ni argument nommé ni ancre. Le registre refuse au `Add` (`std::invalid_argument`) un nom non identifiant ou réservé, un doublon (bibliothèque, terminal, clé, champ), une unité hors `m`, `1`, `ratio`, `deg` | U-7 (contrôles à faire) ; forme de la déclaration et refus au `Add` : choix sans source | T2 |
| C-33 | **Catégories et positions des contrôles du registre** : bibliothèque inconnue = `en-tete`, sujet vide, au nom qui suit `uses` ; terminal absent = `nom-inconnu`, sujet « x.y », au nom ; champ d'ancre absent du terminal de **chaque** site de liaison = `nom-inconnu`, sujet « a.f », à la lecture (un site dont le terminal est inconnu est ignoré, sa propre faute vient d'abord) ; sorte du terminal (pièces appelé par `each`, suite appelée comme pièce) = `type`, sujet le terminal, au nom ; arité = `type` au nom ; genre d'un argument positionnel = `type`, sujet le terminal, à l'argument ; clé inconnue = `type`, sujet la clé, à la clé ; unité autre que celle déclarée (E9) = `type`, sujet la clé, à l'unité, après les contrôles d'unité de C-17 ; argument requis absent = `type`, sujet la clé, au nom du terminal | spécification §9 (catégories `en-tete`, `nom-inconnu`, `type`) ; E9 ; affectation exacte de chaque contrôle à sa catégorie et positions : choix sans source | T2 |
| C-34 | **Profondeur d'évaluation bornée au chargement** : une fonction `let` est développée à l'appel ; un appel compte 1 + le maximum de la profondeur de ses arguments et de celle du corps ; plus de 64 = `limite` en phase 5 (graphe), avant les symboles, au premier nœud qui dépasse, sujet la fonction appelée quand c'est un appel, vide sinon. Motif « evaluation trop profonde : plus de 64 niveaux, fonctions let developpees ». Sans elle, une chaîne de fonctions `let` épuise la pile à l'évaluation, que [A-2] ne borne pas | lacune de la spécification ; amendement proposé (A-3, §5) ; Dt-12 | T2 |
| C-35 | **Dérivation itérative** (pile explicite de corps et de boucles, aucune récursion) ; « profondeur de dérivation bornée » du plan lue comme : bornée par la structure (graphe d'appel acyclique, profondeurs du chargement, limites de O-7). **Amendée le 2026-12-13 (U-9, M-3)** : la structure borne la profondeur de la pile explicite, **pas le travail** (deux boucles de 100 000 itérations imbriquées font 10¹⁰ développements sans pièce) ; le travail est borné par le budget de développements (C-49, [A-5]) | plan T2 ; lecture sans source ; U-9 pour l'amendement | T2, amendée 2026-12-13 |
| C-36 | **Repère** : les « axes » du plan sont ceux du monde et ne sont pas représentés (§8.1) ; la charge d'un élément de suite n'est pas reportée par la composition d'un placement | spécification §8.1 ; report de la charge : choix sans source | T2 |
| C-37 | **Ordre d'évaluation** : terminal = arguments positionnels, arguments nommés dans l'ordre du texte, placement, contrôle de la liaison, exécution ; symbole = arguments, placement, puis les gardes alternative par alternative ; `for` = bornes ; `each` = arguments, exécution de la suite, puis chaque élément | spécification §8 (ordre des étapes) ; ordre à l'intérieur d'une étape : choix sans source | T2 |
| C-38 | **Valeurs des arguments nommés** reprises du txt : unité `1` arrondie à l'entier le plus proche si l'écart est ≤ 1e-9, sinon `evaluation` « compte non entier » ; série : autant de valeurs que de mots, sinon `evaluation` à la clé ; polygone : listes `u` et `h` non vides et de même taille, sinon `evaluation` à la clé ; une liste `each` garde la faute du txt (plus de 100 001 valeurs = `evaluation`) | txt (`JsonNumber`, contrôles de série et de polygone) ; position à la clé : choix sans source | T2 |
| C-39 | **Limites de la dérivation (O-7)** : `for` de plus de 100 000 itérations = `limite` au mot `for`, avant la boucle ; suite de plus de 100 000 éléments = `limite` au mot `each` ; plus de 10⁶ exécutions de terminaux (pièces et suites) = `limite` au nom, avant l'exécution ; faces au-delà de 2²⁴ ou sommets au-delà de 3 × 2²⁴ = `limite` au nom, avant l'ajout de la pièce. Limites réglables par `DerivationLimits`. **Amendée le 2026-12-13 (U-9, M-2)** : faces et sommets comptent ce que **la dérivation** ajoute au puits (C-48) | spécification O-7 ; borne des sommets (indices 32 bits, comme le temple) et positions : choix sans source ; U-9 pour l'amendement | T2, amendée 2026-12-13 |
| C-40 | **Refus d'une primitive** : une `std::invalid_argument` levée par l'implémentation d'un terminal (hors `GrammarError`) = `primitive`, sujet le terminal, au nom, motif d'origine ; les autres exceptions se propagent telles quelles. Une pièce dont une face n'est pas un triangle = `primitive`, avant l'ajout | spécification §9 ; PO-8 ; type d'exception retenu et refus des faces non triangulaires : choix sans source | T2 |
| C-41 | **Positions des fautes d'instanciation** : paramètre inconnu = ligne 0 (aucune construction), noms dans l'ordre lexicographique, avant tout paramètre ; type et domaine = au mot `param` (O-8) ; `require` faux = `contrainte`, sujet le paramètre cité, au mot `require` ; borne de `for` non entière = `evaluation` à la borne | spécification §9 et O-8 ; ordre des inconnus et position de la borne : choix sans source | T2 |
| C-42 | **Faute d'une bibliothèque** (déclaration incohérente au `Add`, implémentation absente, champ d'ancre non déclaré ou non donné) = `std::invalid_argument` ou `std::logic_error`, **pas** une `GrammarError` : c'est une faute du programme, non de la grammaire | choix sans source | T2 |
| C-43 | **`LoadGrammar` reçoit le registre** (`shared_ptr<const LibraryRegistry>`, non nul), que l'arbre garde pour la dérivation | choix sans source | T2 |
| C-44 | **Liaison d'une ancre** : le terminal donne tous les champs déclarés (`logic_error` sinon), mis à la portée globale sous « a.f » ; une lecture avant la liaison = `ancre-absente`, sujet l'ancre, à la lecture ; une seconde liaison effective = `ancre-dupliquee`, au `->`, avant l'exécution | spécification §8.3 et §9 (E4b) ; positions : choix sans source | T2 |
| C-45 | **Profondeur d'évaluation, deux passes** : (1) les fonctions `let`, dans l'ordre du texte (une fonction ne voit que celles écrites avant elle, §4) : leur profondeur est retenue, non vérifiée ; (2) dans l'ordre du texte, les `let` sans paramètre, les `require`, puis gardes et étapes des règles, vérifiées contre ces profondeurs. Une règle ou une garde peut ainsi appeler une fonction écrite après elle (§4 : les règles voient toutes les valeurs globales) ; l'ordre des fautes de C-34 est inchangé, les fonctions n'étant jamais vérifiées seules | spécification §4 ; décision U-9 (H-1) ; découpage en deux passes : choix du correctif | 2026-12-13 |
| C-46 | **Bornes de boucle au-delà de 2⁵³** : une borne de `for` ou d'élément `each` de liste de valeur absolue **strictement** supérieure à 2⁵³ = 9 007 199 254 740 992 est `evaluation` ; **2⁵³ est admis** (tout entier de [−2⁵³, 2⁵³] est un `double` exact). Ordre : bornes entières (les deux), puis bornes dans [−2⁵³, 2⁵³] (la première puis la seconde), puis nombre d'itérations (`for` : `limite`, C-39 ; liste : `evaluation` « plus de 100 000 valeurs », règle du txt). Position : la borne fautive pour un `for` (comme C-41), le mot `each` pour un élément de liste (comme ses autres fautes). Motif « for : borne hors de [-2^53, 2^53] » ou « each : borne hors de [-2^53, 2^53] ». Le **compte** d'itérations est un entier 64 bits (différence des bornes converties, exacte) ; la variable vaut `a + k`, k entier, exact : aucune stagnation de `x + 1.0`. Vaut pour le txt (`Evaluator::Numbers` partagé), où la faute est une `TempleGrammarError` au même motif ; aucun des 157 documents du corpus ne change [M, §5.7]. **Reportée dans la spécification** (§5, §9, §11) par l'amendement [A-7] (U-10, 2026-12-13), inclusion de 2⁵³, ordre des contrôles, positions et motif du txt compris ; le motif du `.grammar` reste un texte de faute, non spécifié (§9 : `what()` n'est pas comparé) | décision U-9 (H-2, H-3) ; spécification [A-7] depuis U-10 | 2026-12-13 ; amendée le 2026-12-13 (U-10) |
| C-47 | **Translation et sommets hors plage** [A-4] : (1) une translation composée (§8.1) dont une composante n'est pas finie = `evaluation`, sujet vide, au `@`, contrôlée par `Place` pour tout placement (`@ (a, b, c)` et `@ p`) ; (2) une pièce dont un sommet `double(v) + T` n'est pas dans [−`FLT_MAX`, `FLT_MAX`] (NaN compris ; `FLT_MAX` admis) = `evaluation`, sujet vide, au nom du terminal, après le contrôle des triangles (`primitive`) et des limites (`limite`), avant tout ajout ; (3) `MeshSink::Append` appelé directement refuse la même pièce par `std::out_of_range`, sans rien écrire | décision U-9 (M-1), spécification [A-4] ; bornes ±`FLT_MAX`, ordre des contrôles, positions, sujet et type de l'exception directe : choix du correctif | 2026-12-13 |
| C-48 | **Limites de faces et de sommets relatives à la dérivation** : `Derive` mémorise faces et sommets déjà présents dans le puits et compare ce que la dérivation ajoute aux limites. Indépendamment, le puits refuse une pièce qui porterait le total de ses sommets ou de ses faces au-delà de 2³² − 1 (indices et plages `unsigned` 32 bits) : `limite` à la dérivation, `std::length_error` en appel direct | décision U-9 (M-2) ; garde de capacité totale : choix du correctif (non testée, Dt-21) | 2026-12-13 |
| C-49 | **Budget de développements** [A-5] : `DerivationLimits::developments`, 10⁷ par défaut. Compte 1 : le développement de l'axiome ; chaque appel de symbole (avant l'évaluation de ses arguments, qu'une garde soit vraie ou non) ; chaque itération de `for` et chaque élément de `each`, au début de l'itération. Compte n : une liste d'argument nommé de n valeurs (série ; polygone, u et h), après l'évaluation de la liste. Au-delà : `limite`, sujet vide, à la position de l'appel, du mot `for` ou `each`, ou de la clé. Ne comptent pas : les exécutions de terminaux (limite propre, C-39), l'évaluation des expressions hors appels de fonctions `let`. **Amendée par C-52** (U-10, [A-6]) : chaque appel de fonction `let` évalué pendant la dérivation compte 1 | décision U-9 (M-3), spécification [A-5] pour la borne ; ce qui compte, positions : choix du correctif | 2026-12-13 ; amendée le 2026-12-13 (U-10) |
| C-52 | **Appels de fonctions `let` à la dérivation** [A-6] : chaque appel d'une fonction `let` évalué pendant la dérivation compte 1 développement (C-49), où qu'il soit évalué (garde, argument positionnel ou nommé, placement, borne de `for`, liste, corps d'une autre fonction), quand l'évaluation atteint l'appel, **avant** l'évaluation de ses arguments. Les fonctions intégrées (`min`, `max`, `floor`, `round`, `sqrt`) ne comptent pas. Au-delà : `limite`, sujet vide, à la position de l'appel qui dépasse (son nom, `Expr::line`, `column`), y compris dans le corps d'une fonction ; motif « plus de N developpements » (celui de C-49). Mécanisme : `Functions` reçoit un compteur, appelé par `Functions::Call` ; le crochet `Evaluator::call`, que seul le `.grammar` fixe, est le seul chemin d'un appel de fonction `let` : l'évaluateur partagé avec le txt n'est pas modifié | décision U-10, spécification [A-6] ; moment du compte, motif et mécanisme : choix du correctif, sans source (Dt-23) | 2026-12-13 |
| C-53 | **Budget d'instanciation** [A-6], [O-10] : `InstantiationLimits::functionCalls`, 10⁷ par défaut, argument facultatif de `Instantiate`. Compte 1 par appel de fonction `let` évalué par un `let` sans paramètre ou un `require` de tête, au même moment que C-52 ; compteur propre à l'appel d'`Instantiate`, non transmis à l'instance ni imputé à la dérivation. Au-delà : `limite`, sujet vide, position de l'appel qui dépasse ; motif « plus de N appels de fonctions let ». Toute valeur est admise (0 : aucun appel) | décision U-10 (choix laissé au `developer`) ; budget distinct, valeur 10⁷, motif : choix du correctif, sans source, soumis à relecture comme [O-10] (Dt-23) | 2026-12-13 |
| C-50 | **Limites de dérivation valides** : `faces` ≤ ⌊(2³² − 1) / 3⌋ = 1 431 655 765, de sorte que les sommets (3 × `faces`) s'indexent en `unsigned` 32 bits et que 3 × `faces` ne déborde pas ; sinon `std::invalid_argument` à l'entrée de `Derive`, avant tout ajout. Les autres champs admettent toute valeur | décision U-9 (L-1) ; C-42 (faute de l'appelant, pas de la grammaire) ; valeur de la borne : déduite des indices 32 bits | 2026-12-13 |
| C-54 | **Déclaration d'un objet** [A-8] : `TerminalDeclaration::object`, nom de type sans préfixe, qualifié par la bibliothèque (`temple.entablature`) ; un argument positionnel se déclare `PositionalParameter {genre, object}` (`Genre::Object` et son type, ou un autre genre sans type). Les types d'objet sont locaux à une bibliothèque : un type d'argument que ne produit aucun terminal de la même bibliothèque, un argument objet sans type, un type sur un autre genre, un objet déclaré par un terminal de suite et un nom de type qui n'est pas un identifiant sont refusés par `LibraryRegistry::Add` (`std::invalid_argument`, C-42). Le noyau ne voit l'objet que comme un `std::any` | choix de T3 (U-11, étude §4 C : « un nom de type et un `std::any` ») | T3 |
| C-55 | **Objet rendu** : un terminal qui déclare un type rend exactement un objet non vide à chaque exécution, liée ou non (`PieceOutput::Object`) ; un objet donné par un terminal sans type, donné deux fois, ou non donné = `std::logic_error` (C-42) ; un objet vide compte pour non donné (un contrôle propre de l'objet vide serait incapable d'échouer, celui de l'objet non donné le couvrant) | choix de T3, sur le modèle de C-44 | T3 |
| C-56 | **Contrôles de [A-8] au chargement** : nom d'ancre nu lu hors d'un `let` / `require` = l'objet ; si le terminal de ses sites ne déclare pas d'objet, `nom-inconnu`, sujet le nom, à la lecture (phase des noms) ; un site de liaison dont le type d'objet (ou l'absence de type) diffère de celui du premier site connu dans l'ordre du texte = `type`, sujet l'ancre, au `->` du site (phase des noms) ; un argument positionnel objet qui n'est pas un nom d'ancre nu, ou dont le type diffère du type déclaré = `type`, sujet le terminal, à l'argument (phase des genres) ; un objet ailleurs = `type` par le genre « objet » (lu objet). **Précisée en T4 (U-13, C-69)** : un objet en placement `@ a` est `type` à la phase des genres, comme ailleurs | choix de T3 ; catégories de la spécification [A-8] | T3 |
| C-57 | **Formes déclarées** [A-9] : `NamedParameter::forms`, liste non vide (refus `std::invalid_argument` sinon), `{expression}` par défaut ; forme non admise = `type`, sujet la clé, à la clé, juste après le contrôle de la clé inconnue. Bibliothèque `temple` : expression pour toutes les clés, sauf `triglyphDivisions` et `rakingHeights` (`serie`), `rakingSection` (`polygone`) et `sima` (expression ou `manquant`) : les formes du txt, rien de plus | U-11 (Q-5) ; l'ouverture de `sima` à l'expression est un choix de T3 (le schéma admet une sima donnée) | T3 |
| C-58 | **Champ d'ancre de genre objet non construit** : `a.f` reste un `num` ; l'objet est l'ancre elle-même (`a`). L'étude (§7) admettait `a.f` objet ; aucun terminal de T3 n'en a besoin | choix de T3, sans source (Dt-24) | T3 |
| C-59 | **Objets immuables, durée de la dérivation** : une bibliothèque rend ses objets en `std::shared_ptr<const X>` ; une charge d'élément de suite peut retenir l'objet (`shared_ptr`), jamais une étiquette de pièce (`MeshPart::tag`) : aucun objet ne survit à la dérivation. Règle de bibliothèque, que le noyau ne vérifie pas | étude §7 ; choix de T3 pour la forme | T3 |
| C-60 | **Terminaux de `temple` (20, au lieu des 13 du plan)**. Constructeurs, sans pièce : `krepis {11 clés} -> kr` (champ `dessus` = `stylobateTop`), `peristyle {6} -> pe`, `columns (kr, pe) {22} -> co` (champ `sommet` = `double(float(column.height)) + T.z`, EN10), `entablature (pe) {50} -> en`, `pediment (en) {7} -> pd`, `cella (co) {32} -> ce`. Pièces : `krepisCourse (demiLargeur, demiProfondeur, zBas, zHaut, rang)`, `column (co, sorte, côté, rang)`, `ring (en, pied)`, `triglyph (p, pied)`, `regula (p, pied)`, `mutule (p, pied)`, `rakingCornice (pd, côté, pied)`, `roofPocket (pd, pied)`, `cellaPieces (ce, en, pied) -> cl` (pièces et objet ; krépis, colonnes et péristyle lus dans `ce`, refus si l'entablement pose sur un autre objet de péristyle que les colonnes), `porchColumn (ce, p)`. Suites : `frieze (en)`, `regulae (en)`, `mutules (en)`, `porchAxes (cl)`. Sorte : `"courante"` ou `"angle"` ; côté : `"Front"`, `"Right"`, `"Back"`, `"Left"`. `porchColumn` s'ajoute parce que `column` reçoit l'objet des colonnes du péristyle ; `porchColumn` refuse un élément d'une autre cella. Clés : celles du txt, toutes requises. **Précisée en T4 (C-70)** : `peristyle {6} -> pe` a quatre champs d'ancre, `axeXmin`, `axeXmax`, `axeYmin`, `axeYmax` | U-11 (six constructeurs) ; signatures : choix de T3 | T3 |
| C-61 | **Porteurs des validations croisées** (U-11, Q-4) : `columns` : TE4 (rangées, voisines d'angle), TE3 (pieds sur le stylobate), hauteurs courante et d'angle égales en `float` ; `entablature` : `CheckEntablature`, `MeasureEntablature`, `PlaceFrieze`, `PlaceOrnaments` ; `pediment` : `CheckPediment` (même adresse de réglages, K-2), `RequirePedimentTopWithinCrown` ; `cellaPieces` : toichobate hors des colonnes, dans la face intérieure de l'anneau et sous son dessus (`pied + Bounds().back()`) ; chaque branche a son test, sur des valeurs que les contrôles précédents admettent (C-67, U-12). Mêmes fonctions que `LayoutWithColumns`, exposées dans `classical_temple_detail.h` sans changement de calcul | U-11 ; exposition : choix de T3 | T3 |
| C-62 | **Adaptateur DT-3** (`TempleMonumentBlock`) : remplit le bloc de `MonumentData` du constructeur, sans document (§3.2) ; unités `m`, `1`, `ratio`, `deg` → `Metre`, `One`, `Ratio`, `Degree` ; statut `manquant` → `Missing`, `convention` → `Convention`, sinon `Deduced` (le txt écrit « déduit ») ; sources dans l'ordre du texte ; `readme` = « grammaire, l. N » (PO-2) ; drapeau `present` du bloc ; le péristyle pose aussi `present.controls`, **sans les axes** (O-6 disait « le drapeau et les axes » ; les axes sont des `let` de T4, aucune conversion ne les lit). **Confirmée en T4 (U-13, C-71)** : O-6 est précisé dans ce sens | §3.2 ; O-6 ; PO-2 tranché ici | T3 |
| C-63 | **F-data** : `MonumentData` de l'adaptateur contre `ParseMonument` du document txt, sur les 125 clés scalaires (valeur au bit, unité, statut, sources), les 2 suites (valeurs, mots, unité, statut, sources) et le polygone (u, h, unité, statut, sources). Exclus : `readme` (PO-2), `monument`, `source`, la table `sources` et le bloc `controls` (métadonnées du document, que l'adaptateur ne produit pas) | PO-2 ; choix de T3 | T3 |
| C-64 | **Sous-assemblages hors du repère local** : les pièces de l'anneau, de la frise, des ornements, du fronton et de la cella sont construites dans le repère du temple (pied lu en argument), comme dans `BuildTempleMesh` ; leurs suites rendent la translation nulle ; `porchAxes` rend `(x, y, z)` de `CellaPorchColumn` ; une charge d'un autre terminal de suite reçue en argument = `primitive` | O-5 ; choix de T3 | T3 |
| C-65 | **Fronton recalculé par terminal** (R-2 levée [V] : `BuildPedimentPieces` est déterministe, sans état entre pièces, `classical_greek_pediment.cpp:949-985`) : `rakingCornice` et `roofPocket` appellent chacun `BuildPedimentPieces` et gardent leur pièce ; sans poches de comble (hors du périmètre de T3). Coût mesuré à c = 12 : 8,6 µs par appel, 17 µs répétés par dérivation (§6.7.3, Dt-32) | étude R-2 ; choix de T3 | T3 |
| C-66 | **Tests de famille** : texte `.grammar` engendré depuis le document txt du cas, valeurs en `%.17g` ; positions des degrés et des colonnes prises dans `TempleLayout` (retranslation du plan) ; preuve rouge permanente : dans le même test, la grammaire à une clé altérée d'1 ulp `float` (C-6) doit différer | plan T3 ; choix de T3 | T3 |
| C-67 | **Tests de refus de la bibliothèque `temple`** : chaque refus compare la catégorie, le sujet **et** une sous-chaîne caractéristique du motif (le `what ()` sans « `<source>`, l. `<ligne>` : ») ; un refus d'une validation partagée avec `LayoutTemple` (TE3, TE4, voisines d'angle, fronton, `LayoutGreekCella`, cella dans l'anneau) est en outre comparé au message de `BuildMonumentMesh` sur le même document modifié, qui doit être **identique** ; chaque branche d'une validation croisée a son test, sur des valeurs que les contrôles qui la précèdent admettent | décision U-12 (MEDIUM-1, MEDIUM-2) ; forme : choix de la revue de T3 | 2026-12-13 |
| C-68 | **Objet porteur d'une preuve d'adresse** : un objet de bibliothèque dont un membre désigne l'adresse d'un autre membre (`EntablatureObject::measured`, `PedimentObject::checked`) n'est ni copiable ni déplaçable ; un `static_assert` le vérifie à la compilation | décision U-12 (LOW-b) | 2026-12-13 |
| C-51 | **Arbre sans registre** : `Derive` refuse une instance dont la grammaire n'a pas de registre (`libraries` nul) par `std::invalid_argument`, comme une instance sans grammaire | décision U-9 (L-2) ; C-42 | 2026-12-13 |
| C-69 | **Objet en placement `@ a`** : la phase des noms laisse passer un nom d'ancre dont les sites déclarent un objet ; la phase des genres le refuse en `type`, sujet le nom, à la position du nom, motif « `'@ a' : repere de genre frame attendu (lu objet)` ». Inchangés : une ancre sans objet reste `nom-inconnu` (« `repere inconnu 'a'` »), une valeur globale reste `type` (« `'@ a' : repere de genre frame attendu` ») | U-13 (1) ; [A-8] et §9 de la spécification ; C-56 | T4 |
| C-70 | **Axe d'angle en B-1, QB-1 appliquée par lecture** : le constructeur `temple.peristyle` rend quatre champs d'ancre lus dans `LayoutPeristyle` (`ContractedRowAxis` inchangé) : `axeXmin` = premier axe de façade, `axeXmax` = `halfWidth` (dernier), `axeYmin` = premier axe de flanc, `axeYmax` = `halfDepth` (dernier). La grammaire lit les axes d'angle dans ces champs et calcule les axes intérieurs (B-2) : `let axeFacade(i) = (i - 0.5 * (colonnes - 1)) * entraxe`, `let axeFlanc(j) = (j - 0.5 * (flanc - 1)) * entraxe`, l'expression de `RowAxis`. **Argument** : l'axe d'angle est `RowAxis (n - 2, n, s) + a` (`classical_peristyle.cpp`), un produit arrondi suivi d'une addition dans la même fonction, que GCC `-O2` (ci-linux, contraction permise par défaut hors ISO strict) peut fusionner en un FMA, un arrondi au lieu de deux ; l'évaluateur arrondit chaque nœud et ne fusionne jamais. Un écart d'1 ulp `double` sur l'axe peut changer `float (v + t)` : le risque existe, il n'est **pas mesurable localement** (aucun GCC ; le preset `ci-linux-clang-fma` est Clang, pas ci-linux). Les axes intérieurs sont sans risque [V par lecture] : `i - 0.5 * (n - 1)` est exact (petits demi-entiers), contracté ou non, et le produit par `s` est la seule opération arrondie. Les champs donnent les quatre axes d'angle sans supposer la symétrie par négation. **Précisée par la revue de T4 (U-14, LOW-1)** : la divergence est mesurée localement par simulation, non sous GCC : l'axe fusionné `std::fma ((n - 2) - 0.5 (n - 1), s, a)` diffère en `double` de celui de `LayoutPeristyle` (deux arrondis, MSVC) sur **15 rangées sur 140** (70 couples colonnes × module, façade et flanc ; par exemple façade 8 / 0.37 : 6.3062799999999992 au lieu de 6.3062800000000001), soit 30 cas sur 140 ; la grammaire dérivée avec ces axes dans les ancres rend P1 **vert sur les 140 cas** (contrôle de l'instrument : ancres décalées d'un facteur 1 + 2⁻²⁰, P1 rouge) [M] (`DISABLED_measure_fused_corner_axes`, §7.7.3). B-1 reste en place (U-13 ; la mesure ne porte que sur le corpus, et le comportement de GCC n'est pas observé) | U-13 (2) ; plan §6 « Traitement de R-FMA », QB-1, Dt-6 | T4 |
| C-71 | **O-6 précisé (Dt-26)** : l'adaptateur du péristyle pose `present.controls` sans axes ; les axes sont des `let` et des boucles qui placent les colonnes ; aucune valeur d'axe n'entre dans `MonumentData` (aucune conversion ne les lit) | U-13 (2) ; O-6 ; C-62 | T4 |
| C-72 | **Fichier de la grammaire** : `src/cgarchi/data/grammar_doric_temple.grammar`, en-tête `grammar doric-temple/v2`, embarqué par `embed_file.cmake` dans `cgarchi::shape_grammar::DoricTempleGrammarV2Text ()`, déclarée dans `shape_grammar_temple.h` (domaine, hors du noyau) ; nom de document des erreurs : `embedded:grammar_doric_temple.grammar`. En T4 : jusqu'aux colonnes (familles 1 et 2), constructeurs `krepis`, `peristyle`, `columns` | Q4 du plan ; nom de la fonction : choix de T4 | T4 |
| C-73 | **`let` de la grammaire** : (a) les 19 `let` du txt, mêmes noms, mêmes arbres, même ordre, les cinq de la cella (`nuMur` à `longueurToichobate`) en tête comme les autres ; (b) les 23 `let` de PO-7, un par clé lue par un autre bloc du txt, arbre copié, nom seul remplacé (étude T3 §2.2) : `hauteurColonne` (`columns.height`), `hauteurArchitrave`, `hauteurTenia`, `hauteurRegula`, `hauteurGouttes`, `hauteurFrise`, `hauteurListelTriglyphe`, `hauteurBandeTriglyphe`, `hauteurPlaqueMutules`, `hauteurBec` (`dripHeight`), `hauteurLarmier` (`coronaHeight`), `hauteurFilet`, `hauteurCouronnement` (`crownHeight`), `saillieCouronnement` (`crownProjection`), `penteRampant` (`pediment.rakingRun`), `longueurStylobate`, `hauteurToichobate` (`cella.toichobateRise`), `porteeMur` (`longWallSpan`), `hautMur` (`wallTop`), `epaisseurRefendEst` (`eastCrossWallThickness`), `largeurPorte` (`doorWidth`), `hauteurSolNaos` (`naosFloorHeight`), `profondeurEntablementPorche` (`porchEntablatureDepth`) ; une clé ainsi remplacée s'écrit `cle = nom` ; (c) la krépis : `largeurStylobate`, hauteurs et girons en `let`, puis un `let` par cumul, **une addition chacun**, dans l'ordre de `LayoutKrepis` (demi-côtés du stylobate vers l'euthynteria, cotes z depuis 0 vers le haut) ; le demi-côté du stylobate est `0.5 * largeurStylobate`, produit exact | étude T3 §2.2 ; plan §6 (krépis B-2) ; noms : choix de T4 | T4 |
| C-74 | **Colonnes** : quatre boucles `for` dans l'ordre de `PlaceColumns` (Front, Right, Back, Left), variable de 0 à n − 2, rang = variable ; sorte `"angle"` au rang 0, `"courante"` sinon ; terminal `temple.column` appelé directement dans la boucle ; translation `(x, y, kr.dessus)` : la cote est le champ `dessus` de la krépis (`stylobateTop` de `LayoutKrepis`), égale au bit au dernier cumul de la grammaire [V par lecture : mêmes additions, même ordre] | plan §6 ; choix de T4 | T4 |
| C-75 | **Lecture de N7** (« cumul de la krépis dans l'ordre inverse ») : **N7b**, les hauteurs cumulées dans l'ordre inverse (`0 + hauteurStylobate`, puis le deuxième degré, le troisième, l'euthynteria, sous les mêmes noms de cotes) : chaque assise prend l'épaisseur d'une autre, rouge en P1. **N7a** (mêmes termes, associations inversées, demi-côtés et cotes) est un instrument incapable d'échouer, mesuré (§7.3) : 0 cas rouge sur 140 alors que 124 cas changent au moins un cumul `double` ; elle relève de la remarque d'instrument du plan §9 (écart d'ulp `double` absorbé par l'arrondi `float`) et reste un instrument désactivé (`DISABLED_measure_reassociated_krepis_sums`) | plan §9, N7 ; mesure de T4 ; choix de T4 | T4 |
| C-76 | **Parité par préfixe (P1-P3 restreints)** : référence = `BuildMonumentMesh (ParseMonument (document txt))`, la voie de T0 ; préfixe = parties de tête de la référence d'élément `KrepisStep` ou `Column` ; P1 = même nombre de sommets que le préfixe et `memcmp` des sommets, P2 = faces du préfixe (indices absolus), P3 = parties (adresse, plages de sommets et de faces), rapportés **séparément** (N5 exige P1 et P2 verts, P3 rouge). Cas : les 140 admis (M 50, K 90), qui contiennent les 70 demandés par U-13. **Amendée en T5 (U-15, C-84)** : le préfixe s'étend aux familles 1 à 4 | plan T4, §4 ; choix de T4 | T4 |
| C-77 | **F-data de T4** : (a) chaque `let` de PO-7 lu dans `Instance::globals`, comparé au bit à la valeur de la clé qu'il remplace dans `ParseMonument` du document txt (clés de la cella sur les cas `in_antis` seulement), sur les 140 cas ; (b) blocs `krepis`, `peristyle`, `columns` de l'adaptateur contre le document (39 clés, C-63 restreinte). Preuves rouges : `0.43 * 11.1 * M` pour `entasisHeight` (étude §8, étape 6) et la factorisation par M de `hautMur`, `(11.1 + 1.530 + 1.5 - 0.04) * M`. Une factorisation par 2 (`2 * demiFlanc + Dc + 2 * margeAngle` pour `longueurStylobate`) est **exclue** des preuves : multiplier par 2 est exact et commute avec l'arrondi, elle rend les mêmes `double` (0 cas sur 140, §7.3). **Précisée par la revue de T4 (U-14)** : (a) s'étend aux `let` du txt lus par la seule cella (C-81) ; la dérivation de (b) est celle de C-80 | étude T3 §8 étape 6 ; choix de T4 | T4 |
| C-78 | **Fins de ligne** : `src/cgarchi/data/*.grammar` et `src/cgarchi/data/*.txt` sont `text eol=lf` (`.gitattributes`, à côté des `*.json`) : les octets embarqués sont LF sur toute extraction, quel que soit `core.autocrlf`. Les tests de mutation normalisent le texte qu'ils mutent (CR LF → LF, `LfText`) avant de chercher leurs motifs, écrits en LF ; le contrôle non muté (`the_mutation_cases_are_green_on_the_grammar`) est joué sur le même texte normalisé. **Normalisation plutôt que garde** : la spécification (§2) admet LF et CR LF ; une garde ferait rougir un texte valide, alors que la normalisation ne change ni le sens ni les positions (lignes et colonnes) | U-14 (HIGH) ; forme des tests : choix de la revue de T4 | 2026-12-13 |
| C-79 | **Égalité au bit des cumuls et des axes intérieurs** : sur les 140 cas, valeurs globales de l'`Instance` comparées par `memcmp` de `double` à `LayoutKrepis (MonumentKrepisSettings (document)).steps` — demi-côtés et cote du dessus des quatre assises, pied de chaque assise égal au dessus de la suivante, pied de l'euthynteria à 0, `dessusStylobate` à `stylobateTop` — et à `LayoutPeristyle (MonumentPeristyleSettings (document)).columns` : `axeFacade (i)`, i de 1 à colonnes − 2, contre l'abscisse de la colonne Front i ; `axeFlanc (j)`, j de 1 à flanc − 2, contre l'ordonnée de la colonne Right j (Back et Left reprennent ces valeurs). Les fonctions sont évaluées par l'évaluateur, au moyen de `let` sondes ajoutés en fin de texte dans le test (`let sondeAxeFacade3 = axeFacade(3)`). Preuves rouges permanentes : N7a (124 cas sur 140) et les axes redistribués `k * entraxe - 0.5 * (n - 1) * entraxe` (60 cas). Les axes d'angle (B-1) restent comparés à `LayoutPeristyle` par `the_peristyle_anchors_are_the_corner_axes`, cas par défaut | U-14 (MEDIUM) ; sondes : choix de la revue de T4 | 2026-12-13 |
| C-80 | **Partage entre les tests de `doric_temple`** : le document du txt de chaque cas est dérivé et lu une fois pour la suite (cache statique, `DocumentOf`) ; les blocs sont comparés sur une grammaire chargée une fois par test (`RecordingGrammar`), dérivée **sans pièces** : les terminaux de pièces qui ne rendent ni objet ni ancre n'émettent rien, les constructeurs s'exécutent tels quels (les blocs ne lisent que leurs appels ; les pièces sont comparées par la parité, sur les mêmes 140 cas). Les préfixes de référence ne sont **pas** mis en cache pour les 140 cas : environ 3,4 Go de sommets et de faces [E] (comptes de `kReference`) ; seuls les 10 cas de mutation le sont (`CachedPrefix`). Comptes des preuves rouges inchangés : 40, 30, 10 / 10 | U-14 (LOW-3) ; choix de la revue de T4 | 2026-12-13 |
| C-81 | **`let` du txt lus par la seule cella** : `pteronAvant` comparé au bit à `cella.pteronEast`, `pteronArriere` à `cella.pteronWest` ; `longueurToichobate`, qui n'est la valeur d'aucune clé, par ses deux lectures du txt : `0.223 × longueurToichobate` = `cella.eastCrossWallPosition`, `0.169 × longueurToichobate` = `cella.westCrossWallPosition` (un produit arrondi, mêmes opérandes que l'évaluateur, commutatif en IEEE 754) ; cas `in_antis`. Limite : un écart de `longueurToichobate` absorbé par les deux produits passerait (Dt-38) | U-14 (LOW-2) ; choix de la revue de T4 | 2026-12-13 |
| C-82 | **Grammaire de T5** : règle `Entablement`, constructeur `temple.entablature(pe) { … } -> en`, écrite après `Colonnes` et avant toute pièce (les validations de l'entablement précèdent la première pièce, comme dans `LayoutWithColumns`) ; ses 50 clés sont celles du txt, dans l'ordre du txt, mêmes unités et provenances ; les clés que lit une autre clé du txt s'écrivent `cle = nom` du `let` de PO-7 (C-73 b), et les trois clés composées copient l'arbre du txt, nom seul remplacé : `architraveFaceHeight = hauteurArchitrave - hauteurTenia - hauteurRegula - hauteurGouttes`, `triglyphCapitalHeight = hauteurListelTriglyphe + hauteurBandeTriglyphe`, `corniceHeight = hauteurPlaqueMutules + hauteurBec + hauteurLarmier + hauteurFilet + hauteurCouronnement`. Règle `AnneauEtOrnements`, après `Peristasis` : `temple.ring(en, co.sommet)`, puis `each p in temple.frieze(en) : temple.triglyph(p, co.sommet)`, de même `regulae` / `regula` et `mutules` / `mutule`, dans cet ordre (celui de `BuildEntablaturePieces`) ; le pied est partout l'ancre `co.sommet` | plan §5, §8 (T5) ; C-60, C-73 ; noms des règles : choix de T5 | T5 |
| C-83 | **R-FMA de T5, décision par lecture** : aucune expression de la grammaire ne reproduit un calcul C++ de l'entablement. (1) Le pied est l'ancre `co.sommet` = `double (float (height)) + T.z` (`DoColumns`), avec `T.z` = `kr.dessus` = `stylobateTop` exactement (placement depuis le repère identité, §8.1) : même expression que `entablatureFoot` de `LayoutWithColumns`, calculée en C++, **sans produit**, donc sans contraction possible [V par lecture]. (2) L'anneau lit les demi-côtés du péristyle dans l'objet `pe` (`LayoutPeristyle`), la frise et les ornements leurs placements dans l'objet `en` (`PlaceFrieze`, `PlaceOrnaments`) : B-1. (3) Les 50 clés sont évaluées par l'évaluateur partagé, sur les mêmes arbres que le txt (C-82) : les deux voies exécutent le même code, sans calcul C++ reproduit. Les produits contractibles de la conversion (`mutule.a - mutule.b * cos (slope)`, `MonumentEntablatureSettings`) et des primitives restent dans le C++ des deux voies. Aucune valeur n'est donc à lire en B-1 au-delà de ce que T3 a déjà construit, et **aucune simulation `std::fma` n'a d'objet** : il n'existe pas d'expression `a * b + c` de la grammaire dont le C++ ferait un FMA. Risque résiduel **[H, faible]**, précisé par la revue de T5 (U-16) : `TriglyphMeshOf`, `OrnamentMeshOf`, `BuildTriglyphMesh`, `BuildOrnamentMesh` et `detail::BuildEntablaturePieces` sont tous dans `classical_greek_entablature.cpp`, et la LTO est désactivée (`CG_ENABLE_IPO` OFF, `CMakeLists.txt:31` ; aucun preset de `CMakePresets.json` ne l'active) [V par lecture] : rien de cette unité n'est inliné dans `DoTriglyph` ni `DoOrnament` (`shape_grammar_temple.cpp`), qui appellent les fonctions exportées. L'hypothèse ouverte est **intra-unité** : GCC peut inliner `TriglyphMeshOf` ou `OrnamentMeshOf` dans `BuildEntablaturePieces` (voie monument) et non dans `BuildTriglyphMesh` ou `BuildOrnamentMesh` (voie grammaire), ou l'inverse, et contracter différemment la copie inlinée et la copie hors ligne ; de même `MonumentEntablatureSettings` (`mutule.a - mutule.b * std::cos (slope)`, `classical_monument.cpp:2220`) est inlinable dans `TempleSettingsOf` (même unité ; appelée par `MonumentTempleSettings` et par `BuildMonumentMesh`, la référence), alors que `DoEntablature` appelle la copie hors ligne. L'anneau n'est pas concerné : `SweepRectangularRing` est appelée hors ligne par les deux voies (`classical_temple.cpp`, `shape_grammar_temple.cpp`). Non observable localement ; le test de parité en mémoire le couvre sous ci-linux (Dt-34) | U-15 ; plan §6 « Traitement de R-FMA », QB-1 | T5 |
| C-84 | **Parité par préfixe de T5** (C-76 étendue) : préfixe = parties de tête de la référence d'élément `KrepisStep`, `Column`, `Entablature`, `Triglyph`, `Regula` ou `Mutule` ; 4 + (6c − 2) + 1 + (12c − 4) + (12c − 4) + (24c − 4) = **54c − 9** parties par cas (table de T0) ; P1, P2, P3 rapportés séparément ; 140 cas | plan T5 ; C-76 | T5 |
| C-85 | **Égalité au bit du pied** : sur les 140 cas, chaque valeur passée en `pied` à `temple.ring`, `temple.triglyph`, `temple.regula` et `temple.mutule` (dernier argument positionnel, relevé à la dérivation sans pièces de C-80) est comparée par `memcmp` à `LayoutTemple (MonumentTempleSettings (document)).entablatureFoot` ; 1 + (12c − 4) + (12c − 4) + (24c − 4) = 48c − 11 relevés par cas. Preuve rouge permanente : N6 (C-87) | U-15 (valeurs intermédiaires au bit) ; choix de T5 | T5 |
| C-86 | **F-data de T5** (C-77 b étendue) : bloc `entablature` de l'adaptateur contre le document, 49 clés scalaires et la série `triglyphDivisions` (valeurs au bit, mots, unité, statut, sources), drapeau `present.entablature` ; 4 constructeurs relevés. Preuve rouge permanente : `architraveFaceHeight` factorisée par M, `(1.530 - 0.134 - 0.110 - 0.045) * M` | C-77 ; choix de T5 | T5 |
| C-87 | **Mutations de T5**, sur texte normalisé LF (C-78), cas de mutation de C-76 (10 cas) : **N6** (EN10 contourné) = `co.sommet` remplacé par `hauteurColonne + kr.dessus` aux quatre sites du pied ; **ordre** = boucles `regulae` et `frieze` échangées (regulae émises avant les triglyphes) ; **N3** = `let metope = 1.5 * M` remplacé par `let metope = 1.5 * M * (1 + 1 / 8388608)` (1 ulp `float` relatif, C-6), qui atteint la frise par l'entraxe. Les quatre clés que `MonumentEntablatureSettings` ne lit pas (`architraveHeight`, `corniceHeight`, `metopeWidth`, `channelDepth`) ne sont pas des cibles : une mutation de l'une d'elles est incapable d'échouer en parité (C-88, Dt-39). **Précisée par la revue de T5 (U-16)** : N3 déplace aussi les colonnes (l'entraxe) ; la mutation propre à l'entablement est C-89. N6 est mesurée en outre sur les 140 cas par un instrument désactivé | plan §9 (N3, N6), T5 ; C-6, C-77 ; lecture de N3 : choix de T5 | T5 |
| C-88 | **Clés de contrôle de l'entablement** : `MonumentEntablatureSettings` lit 44 clés scalaires du bloc et la série `triglyphDivisions`, plus `innerFace`, facultative à repli ; elle ne lit pas `architraveHeight`, `corniceHeight`, `metopeWidth` ni `channelDepth` [V par lecture et décompte contrôlé, §8.8.0]. C'est voulu : MO-P1 (2026-11-18, `classical_orders_implementation.md`, table « entablement 45 », 44 clés et la série) et `classical_monument.h:1225-1230` ; `metopeWidth` « sert de contrôle, pas d'entrée » (relevé du README, l. 251) ; `channelDepth` est le contrôle de EN11, la profondeur du canal étant dérivée de la série ; les totaux `architraveHeight` et `corniceHeight` sont recalculés par J17 (`the_entablature_controls_of_the_readme_recompute_from_the_values`, sur le document de l'Héphaïsteion seulement). **Règle** : aucune mutation de parité (P1-P3) ne vise l'une de ces quatre clés, qui ne peuvent pas rougir P1 ; une telle mutation ne relève que du F-data des blocs (C-86). Un contrôle de cohérence de l'entablement du temple (par exemple triglyphe + métope = entraxe / 2 au monotriglyphe, cf. `classical_orders.cpp:468`) est une décision de l'utilisateur, **non prise** (Dt-39) | U-16 (MEDIUM-1) ; MO-P1 | 2026-12-13 |
| C-89 | **Mutations de T5 précisées** (C-87), cas de mutation de C-76, texte LF (C-78). (a) **Prédicats** : l'ordre des ornements exige P1 = « sommets differents » (nombre de sommets égal à celui du préfixe ; P2 et P3 y sont rouges, mesuré) ; N6, N3 et la mutation (b) exigent en outre P2 et P3 verts (`OnlyVerticesMoved`). Un nombre de sommets différent ne compte plus comme rouge : contre une référence tronquée (NE (1) de T5), ces tests rougissent. (b) **Nu des métopes** : `metopeFace = 0.829 * M` multipliée par (1 + 2⁻¹⁷), plus petit écart en puissance de 2 rouge sur les 10 cas (mesuré : 2⁻²³ 1 / 10, 2⁻²⁰ 7 / 10, 2⁻¹⁷ 10 / 10 ; `regulaProjection` 0, 6 et 10 / 10) ; clé lue (bande du corps de la frise, anneau), hors de l'entraxe. (c) **Spécificité** : la même mutation comparée aux familles 1 et 2 seules — texte dont l'axiome n'appelle plus `AnneauEtOrnements` (le constructeur de l'entablement s'exécute toujours), référence réduite à ses 6c + 2 premières parties — est verte sur 10 / 10, et N3 y est rouge sur 10 / 10 (contrôle de la comparaison restreinte : N3 déplace les colonnes par l'entraxe). C'est ce contrôle, et non une référence réduite seule (NE (1) : rouge pour tout texte, puisque la dérivation émet l'entablement), qui établit que la mutation vise l'entablement. (d) N6 au bit exige 140 cas sur 140. Instrument : `DISABLED_measure_entablature_mutation_diagnostics` (P1, P2, P3 par cas et par mutation, sur les deux préfixes) | U-16 (LOW-1, LOW-2, LOW-3) ; choix de la revue de T5 (clé, facteur, forme du contrôle) | 2026-12-13 |
| C-90 | **Coût de la suite `doric_temple`** (C-80 complétée). (1) Référence construite sans fronton ni cella (`BuildTempleMesh` des réglages de `MonumentTempleSettings`, fronton retiré) : préfixe égal à l'octet à celui de la référence complète sur 140 / 140, gain 0,57 s sur 6,82 s de références [M] (`DISABLED_measure_reference_without_pediment_and_cella`) ; **écartée** : la référence de C-76 ne resterait `BuildMonumentMesh` que si l'égalité était contrôlée en permanence sur les 140 cas, ce qui coûte une référence complète par cas, plus que le gain. (2) Arrêt de la dérivation à la première différence : **écarté par lecture** : le libellé de P1 dépend du nombre final de sommets, et N5, N6, N3 et C-89 (b) exigent P2 et P3 verts sur le préfixe entier. (3) **Retenue** : `every_block_and_the_entablature_foot_equal_the_document` remplace `every_block_equals_the_document` et `the_entablature_foot_equals_the_layout_at_the_bit` : une dérivation sans pièces par cas, blocs (C-86) et pied (C-85) comparés et rapportés séparément ; `BlockDifferences` et `FootDifferences` lisent la dernière dérivation de `RecordingGrammar`, chaque appelant dérive le cas | U-16 (LOW-4) ; choix de la revue de T5 | 2026-12-13 |
| C-91 | **Grammaire de T6** : règle `Fronton`, constructeur `temple.pediment(en) { … } -> pd`, appelée par l'axiome juste après `Entablement`, avant toute pièce (les validations du fronton précèdent la première pièce, comme dans `LayoutWithColumns`) ; ses 7 clés sont celles du txt, dans l'ordre du txt, mêmes unités, formes et provenances ; `rakingRun = penteRampant` (C-73 b) et `apexRise = 0.995 * (demiFacade + saillieCouronnement) / penteRampant`, arbre du txt, noms seuls remplacés (`entablature.crownProjection` → `saillieCouronnement`, `pediment.rakingRun` → `penteRampant`). Règle `RampantsEtComble`, appelée après `AnneauEtOrnements` : `temple.rakingCornice(pd, "Front", co.sommet)`, `temple.rakingCornice(pd, "Back", co.sommet)`, `temple.roofPocket(pd, co.sommet)`, l'ordre de `BuildPedimentPieces` ; le pied est l'ancre `co.sommet`. Axiome : `Temple --> Krepis Peristyle Colonnes Entablement Fronton Degres Peristasis AnneauEtOrnements RampantsEtComble` | plan §5, §8 (T6) ; C-60, C-65, C-73, C-82 ; noms des règles : choix de T6 | T6 |
| C-92 | **R-FMA de T6, décision par lecture** : aucune expression de la grammaire ne reproduit un calcul C++ du fronton ; tout le fronton est B-1. (1) Pente, rampant, montées, faîte, pieds, plan du tympan, avant du couronnement (`SlopeScale`, `Rises`, `FrameOf`, `classical_greek_pediment.cpp`) sont calculés par `detail::BuildPedimentPieces` à partir des objets `pd` et `en`, dans les deux voies. (2) Les deux voies appellent la **même fonction exportée** `detail::BuildPedimentPieces` (surcharge sans stations) depuis une **autre** unité de traduction (`classical_temple.cpp`, `shape_grammar_temple.cpp`), LTO désactivée (`CG_ENABLE_IPO` OFF) : aucune copie inlinée propre à une voie, contrairement à l'entablement (C-83) ; les arguments ne diffèrent que par `afterEach` (sans effet géométrique) et `pockets` (`RoofPocketsOf` vide sur le domaine du txt, ni intérieur ni plafonds, contre `{}` : même branche). (3) Les produits du repère sont déjà protégés de la contraction par `volatile` (`Rises` : `T s` et `h_k s` arrondis avant la somme) ; `foot = r · rise` est un produit seul, `ridge`, `zBase`, `depth`, `xEave` des additions. (4) `MonumentPedimentSettings` (inlinable dans `TempleSettingsOf`, appelée hors ligne par `DoPediment`) ne fait **aucune** opération sur des longueurs en mètres (`MonumentMetres` : identité ; `MonumentRatio` : identité) : rien à contracter. (5) Fonction transcendante : `std::hypot (r, 1.0)` (`SlopeScale`), dans le seul C++ commun ; la grammaire n'appelle aucune fonction trigonométrique ni `hypot` ; `r` est le même `double` dans les deux voies (F-data, C-96). (6) `apexRise` et `rakingRun` sont des clés évaluées par l'évaluateur partagé, sur l'arbre du txt (C-91) : pas de pendant C++. (7) Le pied est l'ancre `co.sommet`, déjà égale au bit à `entablatureFoot` (C-85, sans produit). **Aucune simulation `std::fma` n'a d'objet** : il n'existe pas d'expression `a * b + c` de la grammaire dont le C++ ferait un FMA, ni de copie de primitive propre à une voie. Risque résiduel : celui, commun, de l'évaluateur (Dt-34) | U-17 ; plan §6 « Traitement de R-FMA », QB-1 ; C-83 | T6 |
| C-93 | **Clés de contrôle du fronton** : `MonumentPedimentSettings` lit `apexRise`, `rakingRun`, `tympanumFace` et `rakingSection` ; elle ne lit ni `rakingProjection`, ni `rakingHeights`, ni `sima` [M, détecteur contrôlé, §9.0] ; aucun autre code de la voie monument ne les lit sur le domaine du txt (`sima` n'est lue que par `MonumentSimaSettings`, bloc `roof`, absent du txt). C'est voulu : MO-P1 (`classical_orders_implementation.md`, « fronton 4 ») et `classical_monument.h` (« La suite des hauteurs (rakingHeights) n'entre pas », « La sima […] n'entre pas ») ; `rakingProjection` est le plus grand u de la section, contrôle. **Règle** : aucune mutation de parité ne vise ces trois clés ; elles ne relèvent que du F-data des blocs (C-96). Dette Dt-40 | U-17 (C-88 étendue au fronton) ; MO-P1 | T6 |
| C-94 | **Parité par préfixe de T6** (C-84 étendue) : préfixe = parties de tête de la référence d'élément `KrepisStep`, `Column`, `Entablature`, `Triglyph`, `Regula`, `Mutule`, `RakingCornice` ou `Roof` ; (54c − 9) + 3 = **54c − 6** parties par cas (table de T0 : fronton 2 + 1) ; P1, P2, P3 rapportés séparément ; 140 cas. La comparaison restreinte aux familles 1 à 4 (C-89 c étendue) dérive un texte dont l'axiome n'appelle plus `RampantsEtComble` (le constructeur du fronton s'exécute toujours) et réduit la référence à ses 54c − 9 premières parties ; celle des familles 1 et 2 retire `AnneauEtOrnements` **et** `RampantsEtComble` | plan T6 ; C-76, C-84, C-89 | T6 |
| C-95 | **Égalité au bit du pied du fronton** (C-85 étendue) : le pied passé à `temple.rakingCornice` (deux fois) et à `temple.roofPocket` est relevé avec ceux de l'entablement ; 48c − 11 + 3 = **48c − 8** relevés par cas, chacun égal par `memcmp` à `entablatureFoot` de `LayoutTemple (MonumentTempleSettings (document))`. N6 remplace `co.sommet` aux **sept** sites du pied | U-17 (valeurs intermédiaires au bit) ; C-85, C-87 | T6 |
| C-96 | **F-data de T6** (C-86 étendue) : bloc `pediment` de l'adaptateur contre le document : 5 clés scalaires (`rakingRun`, `apexRise`, `rakingProjection`, `tympanumFace`, `sima` de statut manquant), la suite `rakingHeights` et le polygone `rakingSection` (valeurs au bit, mots, unité, statut, sources), drapeau `present.pediment` ; 5 constructeurs relevés ; 93 clés scalaires en tout. Preuve rouge permanente : `apexRise` réassocié, `0.995 / penteRampant * (demiFacade + saillieCouronnement)` (un quotient puis un produit au lieu d'un produit puis un quotient) ; une permutation des facteurs d'un produit seul serait incapable d'échouer (commutativité exacte) | C-86 ; choix de T6 (forme de la réécriture fautive) | T6 |
| C-97 | **Mutations de T6**, texte normalisé LF (C-78), cas de mutation de C-76. (a) **N9** (Front et Back échangés) : les deux appels de `temple.rakingCornice` échangés (pièce Back émise la première, à son adresse) ; prédicat P1 = « sommets differents » (`VerticesMoved`). (b) **Lecture de N1** (« Fronton avant Entablement dans l'axiome ») : la piste C sépare constructeurs et pièces ; N1 se lit deux fois. **N1a**, pièces du fronton émises avant celles de l'entablement (`RampantsEtComble` avant `AnneauEtOrnements` dans l'axiome) : P1 = « sommets differents » ; **N1b**, constructeur du fronton avant celui de l'entablement (`Fronton` avant `Entablement`) : chargement admis, dérivation refusée `ancre-absente`, sujet `en`, à la ligne de la lecture (`Fronton --> temple.pediment(en) {`), motif « lue avant sa liaison » (réserve R-CTX : « le message doit citer la ligne »). (c) **Spécificité** (C-89 c étendue) : `tympanumFace` (clé lue, qui ne déplace que le plan des corniches et du comble) multipliée par (1 + 2⁻ᵏ), k le plus grand exposant (écart le plus petit) rouge sur 10 / 10 cas mesuré par l'instrument `DISABLED_measure_pediment_mutation_diagnostics` : **k = 20** (2⁻²³ : 6 / 10 ; 2⁻²⁰ et 2⁻¹⁷ : 10 / 10) [M] ; P2 et P3 verts (`OnlyVerticesMoved`) ; verte sur les familles 1 à 4 (C-94) ; contrôle de la comparaison restreinte : la mutation du nu des métopes de C-89 (b), qui ne touche que l'entablement, y est rouge sur 10 / 10 | plan §9 (N1, N9), T6, R-CTX ; C-89 ; lecture de N1, clé et facteur : choix de T6 (Dt-41) | T6 |
| C-98 | **Revue de T6** (U-18). (a) Noms `Fronton` (constructeur) et `RampantsEtComble` (pièces) **validés** par l'utilisateur. (b) **Prédicats liés au motif P3** (LOW-1) : N1a exige `VerticesMoved` **et** P3 = `"partie " + (6c + 2) + " : adresse"` (première pièce de l'entablement, partie 26 à c = 4, 74 à c = 12) ; N9 exige `VerticesMoved` **et** P3 = `"partie " + (54c − 9) + " : adresse"` (première corniche rampante) ; le prédicat reçoit le cas (`RedCasesByCase`, `std::function<bool (const Case &, const Parity &)>`). Vu rouge en substituant au texte muté un texte qui ne déplace que des sommets (pied du fronton sans arrondi `float`, type NK) : l'ancien prédicat y est vert sur les cas où des sommets bougent, le nouveau rouge. (c) **Écart minimal** (LOW-2) : les exposants intermédiaires 2⁻²² et 2⁻²¹ sont **mesurés** par les instruments (nu des métopes, nu du tympan) ; le commentaire et le facteur des tests énoncent « plus petit écart de la grille 2⁻²³ à 2⁻¹⁷, pas de 2, rouge sur les 10 cas ». **Mesuré** (§10.5) : nu des métopes 2⁻²³ 1, 2⁻²² 1, 2⁻²¹ 4, 2⁻²⁰ 7, 2⁻¹⁹ 9, 2⁻¹⁸ 10, 2⁻¹⁷ 10 ; nu du tympan 2⁻²³ 6, 2⁻²² 8, 2⁻²¹ 10, 2⁻²⁰ 10, 2⁻¹⁷ 10 (sur 10) [M]. Les facteurs passent de 2⁻¹⁷ à **2⁻¹⁸** (métopes ; remplace C-89 b) et de 2⁻²⁰ à **2⁻²¹** (tympan ; remplace C-97 c), dénominateurs nommés `kMetopeFaceOffset` et `kTympanumFaceOffset` ; vus rouges un pas plus bas (NF : 9 et 8) | U-18 ; C-89, C-97 | revue de T6 |
| C-99 | **Grammaire de T7** : règle `Cella : cella == "in_antis" --> temple.cella(co) { … } -> ce`, constructeur appelé par l'axiome juste après `Fronton` (validations et colonne des porches construites avant toute pièce) ; règle `MursEtPorches : cella == "in_antis" --> { temple.cellaPieces(ce, en, co.sommet) -> cl ; each p in temple.porchAxes(cl) : temple.porchColumn(ce, p) @ p }`, appelée en dernier, après `RampantsEtComble` (ordre de `BuildTempleMesh` : fronton, pièces de la cella, colonnes des porches). Axiome : `Temple --> Krepis Peristyle Colonnes Entablement Fronton Cella Degres Peristasis AnneauEtOrnements RampantsEtComble MursEtPorches`. « Aucune » : les deux gardes sont faux, aucune alternative, rien n'est produit (spécification §6 ; le txt écrit `Cella : cella == "in_antis" --> CellaInAntis`, sans autre alternative). Les 32 clés du bloc `cella` du txt, dans son ordre, mêmes unités, formes et provenances ; noms réécrits par la table de C-73 b : `columns.height` → `hauteurColonne`, `entablature.architraveHeight` → `hauteurArchitrave`, `entablature.friezeHeight` → `hauteurFrise`, `krepis.stylobateLength` → `longueurStylobate`, `cella.<clé>` → le `let` de PO-7 qui la porte (`hauteurToichobate`, `porteeMur`, `hautMur`, `epaisseurRefendEst`, `largeurPorte`, `hauteurSolNaos`, `profondeurEntablementPorche`) ; la clé source d'un `let` s'écrit ce `let` (comme `architraveHeight = hauteurArchitrave`). Le pied de `cellaPieces` est l'ancre `co.sommet` | plan §5, §8 (T7) ; C-73, C-82, C-91 ; noms des règles : choix de T7 (Dt-42) | T7 |
| C-100 | **R-FMA de T7, décision par lecture** : aucune expression de la grammaire ne reproduit un calcul C++ de la cella ; toute la cella est B-1. (1) `LayoutGreekCella` et `BuildGreekCellaPieces` (`classical_greek_cella.cpp`) et `BuildGreekDoricColumnMesh` (`classical_greek_doric_column.cpp`) sont appelées hors ligne par les deux voies depuis d'autres unités (`classical_temple.cpp`, `shape_grammar_temple.cpp`), LTO désactivée : une seule copie exécutée. (2) Les axes des colonnes des porches sont lus dans l'objet `cl` (`porchAxes`) ; la translation est `float (double (v) + t)` dans les deux puits (`Accumulator::Append`, `MeshSink::Append`), le repère composé depuis l'identité valant `t` exactement : aucun produit. (3) `MonumentCellaSettings` ne fait aucune opération sur des mètres. `MonumentPorchSettings` fait des sommes (chapiteau), un quotient de différences et deux produits seuls (`entasisSagitta * scale`, `entasisHeight * scale`), sans `a * b + c` ; elle appelle `MonumentColumnSettings`, dont `foot - (steps - 1 - k) * stepRetreat` (annelets) est contractible : même hypothèse intra-unité que C-83 (copie inlinable dans `BuildMonumentMesh`, même unité `classical_monument.cpp`, contre l'appel hors ligne de `DoCella`), déjà ouverte pour les colonnes du péristyle depuis T4 (Dt-34). (4) Les 32 clés sont évaluées par l'évaluateur partagé sur les arbres du txt (C-99) : pas de pendant C++ ; F-data au bit (C-104). (5) Le pied `co.sommet` ne sert qu'au contrôle `RequireCellaInTemple` (anneau, face intérieure, dessus) : aucune géométrie ; égalité au bit (C-103). **Aucune simulation `std::fma` n'a d'objet**. **Levée de l'hypothèse intra-unité (Dt-34, revue de T7, U-19)** : statut de `TEST_cgarchi_shape_grammar_doric_temple*` rapporté par l'utilisateur sous **deux** jobs, `ci-linux` (GCC `-O2`) **et** `ci-linux-clang-fma` (Clang `-O2 -march=x86-64-v3 -ffp-contract=fast`, suites `^TEST_cgarchi_` ; `.github/workflows/build.yml`, preset de test `ci-linux-clang-fma`) : le premier ne contracte que si sa cible porte FMA, ce que rien ne fixe ; le second contracte à coup sûr | U-18 ; plan §6 « Traitement de R-FMA », QB-1 ; C-83, C-92 | T7 |
| C-101 | **Clés lues de la cella** : `MonumentCellaSettings` et `MonumentPorchSettings` lisent les **32** champs de `struct MonumentCella` [M, détecteur contrôlé, §10.0] ; aucune clé de contrôle dans ce bloc (contrairement à l'entablement, C-88, et au fronton, C-93). Toute clé du bloc est donc une cible admise d'une mutation de parité (C-88) | U-18 (C-88 étendue à la cella) | T7 |
| C-102 | **Parité du maillage entier** (remplace la parité par préfixe de C-84 et C-94) : la référence est le maillage entier de `BuildMonumentMesh`, toutes ses parties ; (54c − 6) parties pour `aucune`, (54c − 6) + 19 = **54c + 13** pour `in_antis` (table de T0 : 15 pièces de cella et 4 colonnes de porche) ; P1, P2, P3 rapportés séparément ; 140 cas. Les tests de parité sont renommés `…_equals_the_reference_mesh`. Comparaisons restreintes : familles 1 à 5 = texte dont l'axiome n'appelle plus `MursEtPorches` (le constructeur de la cella s'exécute toujours), référence réduite à ses 54c − 6 premières parties ; familles 1 à 4 et 1 et 2 retirent en outre `RampantsEtComble`, puis `AnneauEtOrnements` | plan T7 ; C-76, C-84, C-94 | T7 |
| C-103 | **Égalité au bit du pied de la cella** (C-95 étendue) : le pied passé à `temple.cellaPieces` est relevé avec les autres ; **48c − 8 + 1** relevés par cas `in_antis`, 48c − 8 pour `aucune`, chacun égal par `memcmp` à `entablatureFoot`. Ce relevé est la seule preuve de ce pied : il ne touche aucun sommet (C-100 (5)). N6 remplace `co.sommet` aux **huit** sites | U-18 (valeurs intermédiaires au bit) ; C-85, C-95 | T7 |
| C-104 | **F-data de T7** (C-96 étendue) : bloc `cella` de l'adaptateur contre le document, **32** clés scalaires (valeurs au bit, unité, statut, sources), **125** en tout ; drapeaux `present.cella` et `present.cellaControls` ; 6 constructeurs relevés pour `in_antis`, 5 pour `aucune`. Preuve rouge permanente : `lintelHeight` distribuée, `0.767 * hautMur - 0.767 * hauteurSolNaos` (deux produits et une différence au lieu d'une différence et un produit) | C-86, C-96 ; choix de T7 (forme de la réécriture fautive) | T7 |
| C-105 | **Mutations de T7**, texte normalisé LF (C-78) sauf (c). Cas : **cas de mutation de la cella**, mêmes colonnes et modules que C-76, cella `in_antis` (10 cas). (a) **N1c**, pièces de la cella émises avant celles du fronton (`MursEtPorches` avant `RampantsEtComble` dans l'axiome) : `VerticesMoved` et P3 = `"partie " + (54c − 9) + " : adresse"`. (b) **Colonnes des porches retirées** (texte) : la ligne `each p in temple.porchAxes(cl) : …` supprimée ; P3 = `"parties : " + (54c + 9) + " au lieu de " + (54c + 13)` et P1 non vide. (c) **Une colonne de porche retirée** (critère du plan) : le langage ne désigne pas un élément d'un `each` (ni indice ni champ de repère lisible, spécification §5, §6) ; la mutation est faite dans la bibliothèque du test, qui ne transmet pas la pièce d'adresse `PorchColumn`, `Front`, rang 1 ; P3 = `"parties : " + (54c + 12) + " au lieu de " + (54c + 13)` et P1 non vide. (d) **Spécificité** (C-89 c étendue) : `thresholdProjection` (clé lue, seuil de la porte seul) multipliée par (1 + 2⁻ᵏ), k le plus grand exposant de la grille 2⁻²³ à 2⁻¹⁷ rouge sur 10 / 10 mesuré par l'instrument `DISABLED_measure_cella_mutation_diagnostics` : **k = 18** (2⁻²³ 2, 2⁻²² 3, 2⁻²¹ 4, 2⁻²⁰ 6, 2⁻¹⁹ 7, 2⁻¹⁸ 10, 2⁻¹⁷ 10) [M], `kThresholdProjectionOffset` ; P2 et P3 verts (`OnlyVerticesMoved`) ; verte sur les familles 1 à 5 (C-102) ; contrôle de la comparaison restreinte : la mutation du nu du tympan de C-97 (c) y est rouge sur 10 / 10 | plan §8 (T7 : « vue rouge quand on retire une colonne de porche »), §9 ; C-89, C-97 ; lecture de la colonne retirée, clé et facteur : choix de T7 (Dt-42) | T7 |
| C-106 | **Revue de T7** (U-19). (a) **Base des tests de spécificité** (MEDIUM-1) : chacun des trois tests (nu des métopes, nu du tympan, seuil de la cella) commence par `ASSERT_EQ (RedCasesByCase (LfText (V2Text ()), cas, AnyCase (!Equal)), 0)`, sur `MutationCases ()` (métopes, tympan) ou `CellaMutationCases ()` (seuil) : leur première assertion (`OnlyVerticesMoved`) n'est une preuve que si la base est verte (NC de T7). (b) **Contiguïté de la référence** (LOW-3) : `ReferenceOf` refuse (`std::logic_error`) des parties dont la première ne commence pas à 0 ou dont une plage de sommets ou de faces ne suit pas exactement la précédente ; test sur une référence altérée (une partie décalée d'un sommet, puis d'une face, la dernière inchangée). (c) Instrument de la cella : la ligne du nu du tympan cite `kTympanumFaceOffset` (2⁻²¹, LOW-1). (d) `the_let_table_has_the_23_shared_keys` devient `the_key_tables_have_their_sizes` (LOW-2). (e) **Piste 1** : la parité des 140 cas lit la référence des 20 cas de mutation (`MutationCases`, `CellaMutationCases`) par `CachedReference`, celle des 120 autres par `ReferenceMesh` (non gardée) | U-19 ; C-89, C-98, C-102, C-105 | revue de T7 |
| C-107 | **Validation de la cella dans son constructeur** (P5, ordre des refus). `temple.cella(co)` calcule `LayoutGreekCella (réglages, co.krepis)` (toichobate sur le stylobate, contraintes propres de la cella) puis `detail::RequireCellaInTemple (disposition, co.layout, nullptr, nullptr)` : branche du contact avec une colonne du péristyle ; la disposition est gardée dans l'objet `ce`. `temple.cellaPieces` réutilise cette disposition et garde l'appel complet (`RequireCellaInTemple` avec l'entablement et le pied) : les branches « face intérieure de l'anneau » et « dessus de l'entablement » lisent l'entablement (`en`, ses réglages et ses mesures) et le pied (`co.sommet`), que `temple.cella(co)` ne reçoit pas ; les déplacer exigerait la signature `temple.cella(co, en, pied)`, décision de l'utilisateur (C-60), non prise. Refus `primitive`, sujet `temple.cella`, à la ligne de l'appel, avant toute pièce (le constructeur est appelé avant `Degres`), motif identique à `BuildMonumentMesh`. Les deux tests de T3 qui atteignent ces contrôles (`longWallSpan` 12, `toichobateOverhang` 2,3) changent de sujet (`temple.cellaPieces` → `temple.cella`) et de nom | U-19 (b) ; U-11 Q-4 (« premier terminal qui détient toutes ses entrées ») ; C-60, C-61, C-67 | T8 |
| C-108 | **P5 des deux voies sur R** : pour chacun des 17 cas de R, la voie txt (`Derive`, classée par `ClassifyTxtError`) et la voie `.grammar` (`Instantiate` puis `Derive` dans un puits, `GrammarError`) refusent dans la catégorie et sur le sujet de la table ; catégorie `.grammar` = `CategoryId`, comparée au nom de la table (`parametre-inconnu`, `parametre-type`, `parametre-domaine`, `contrainte`). Table et classement partagés par un en-tête de test (`test/tu_cgarchi_temple_grammar_refusals.h`), sans copie. **N8** : le texte LF sans la ligne `require colonnes % 2 == 0 …` admet `colonnes = 5` ; prédicat exact : issue `.grammar` « accepte » (instanciation et dérivation admises) | plan §4 (P5), §9 (R, N8) ; C-67 ; forme du partage et prédicat : choix de T8 | T8 |
| C-109 | **Commande `cgarchi-cli grammar`** : `cgarchi-cli grammar <id|fichier> [--param nom=valeur]… --glb <chemin.glb>`. `<id>` égal à l'identifiant de la grammaire embarquée (`doric-temple/v2`) la choisit, sinon l'argument est un chemin lu tel quel ; bibliothèque `temple` ; `--param` répétable, coupé au premier `=`, nom répété ou sans `=` refusé (code 2) ; seul le GLB est écrit (millimètres, `scale (1000)`, `BuildCreaseSplitMesh`, comme `temple`). La dérivation va entière dans un `MeshSink` local ; le fichier n'est ouvert qu'après elle : sur exception, aucun fichier n'est créé ni modifié. Refus de la grammaire : `{"ok": false, "error", "category", "subject", "line"}`, code 1. **P4** : GLB égal à l'octet à celui de `cgarchi-cli temple` sur 3 cas (6 / 0.5 / `in_antis`, 4 / 0.37 / `aucune`, 12 / 2.45 / `in_antis`), même binaire | plan §8 (T8), §4 (P4) ; U-19 (b) ; forme des options et du JSON : choix de T8 | T8 |
| C-110 | **Test long** (Dt-37) : suite gtest distincte `TEST_cgarchi_shape_grammar_doric_temple_long`, qui porte la parité des 140 cas et les tests de même nature, ceux qui dérivent des maillages et les comparent à la référence (mutations sur 10 cas et leurs instruments désactivés). La suite `TEST_cgarchi_shape_grammar_doric_temple` garde le reste (parité du cas par défaut, F-data, valeurs au bit, refus, P5, N8) ; critère : moins de 10 s (MSVC Release, un processus). Aucun label `slow` : les presets `ci-linux-asan` et `ci-windows-debug`, qui l'écartent, continuent d'exécuter les deux suites ; aucun fichier de CI modifié ; chaque test reste un test CTest distinct (`gtest_discover_tests`) | U-19 (a) ; C-80 ; nom et critère d'appartenance : choix de T8 | T8 |
| C-111 | **Sensibilité à 1 ulp `double`** (plan §9, remarque d'instrument) : `let metope = 1.5 * M * (1 + 1 / 4503599627370496)` (facteur 1 + 2⁻⁵², exact), P1 sur les 50 cas de M ; mesure par l'instrument désactivé `DISABLED_measure_double_ulp_sensitivity`, pas un critère | plan §9 ; N3 (C-87) ; forme : choix de T8 | T8 |
| C-112 | **Arguments et chemins Unicode de `cgarchi-cli`** (toutes les commandes). (a) Sous `_WIN32`, `main` relit les arguments depuis `GetCommandLineW` par `CommandLineToArgvW`, chacun converti par `WideCharToMultiByte (CP_UTF8)`, tableau libéré par `LocalFree` (possession par `std::unique_ptr`) ; échec du découpage : `{"ok": false}`, code 1 ; `argv` n'est plus lu sous Windows. Ailleurs, `argv` tel quel (supposé UTF-8). `shell32` lié explicitement (`cgarchi-cli/CMakeLists.txt`). (b) Fichiers lus (`ReadText`), document (`--document`) et GLB ouverts par `std::filesystem::u8path` ; le GLB est sérialisé par `MeshIO::export_glb_bytes` et écrit par la CLI (mêmes octets que `export_glb`). (c) OBJ et STL restent écrits par `MeshIO::export_obj` et `export_stl_binary`, qui ouvrent un chemin étroit (`fopen`) : sous Windows, le chemin UTF-8 est converti dans la page de code ANSI par `WideCharToMultiByte (CP_ACP, WC_NO_BEST_FIT_CHARS)` ; non représentable, il est refusé, code 1, message « chemin non representable dans la page de code ANSI (n), seul le GLB l'accepte : <chemin> » ; page de code UTF-8 (65001) : passé tel quel. (d) `Emit` : `dump (2, ' ', false, error_handler_t::replace)` ; un octet non UTF-8 d'un message devient U+FFFD, catégorie et sujet gardés | U-20 (1) ; limite (c) : `src/cgmesh` hors périmètre (Dt-43) | revue de T8 |
| C-113 | **Issue d'un cas de R sur la voie txt** (C-108 précisée) : `temple_refusals::TxtRefusalDifference`, `inline` dans `test/tu_cgarchi_temple_grammar_refusals.h`, seule définition ; utilisée par `tu_cgarchi_temple_grammar_reference.cpp` (où elle remplace `RefusalDifference`) et `tu_cgarchi_shape_grammar_doric_temple.cpp` | U-20 (2) | revue de T8 |
| C-114 | **Durée de vie des références gardées** (C-106 e précisée) : la suite `TEST_cgarchi_shape_grammar_doric_temple_long` a une fixture de même nom (`TEST_F`, noms des tests inchangés) dont `TearDownTestSuite` vide `ReferenceCache ()`, la table de `CachedReference` ; les tests de la suite et ce qu'ils vérifient sont inchangés. Le gain de la piste 1 (§11.4) n'existe que dans un processus qui exécute toute la suite : sous `ctest`, `gtest_discover_tests` lance un processus par test | U-20 (4) | revue de T8 |
| C-115 | **Table figée de la voie `.grammar`** (référence de remplacement, PO-1, C-7 du plan). `test/tu_cgarchi_shape_grammar_doric_temple_frozen_table.h` : une ligne par cas de M (50, ordre d'`AdmittedCases`) : colonnes, module, cella, sommets, faces, parties, et quatre empreintes SHA-256 en hexadécimal minuscule. *Structure* : pour chaque partie, dans l'ordre, nom du terminal et octet nul, puis `element`, `side`, `index` (int32), `firstVertex`, `vertexCount`, `firstFace`, `faceCount` (uint32). *Faces* : les indices (uint32). *Sommets* : les `float` x, y, z. *Valeurs* : pour chaque appel des six constructeurs, dans l'ordre d'émission, le terminal et octet nul, la translation de son repère (3 `double`), puis chaque argument nommé dans l'ordre des clés : clé, forme (int32), unité, valeurs et `h` (nombre en uint32 puis `double`), mots de `kinds`, `convention` (un octet), sources ; chaînes suivies d'un octet nul ; **lignes exclues** (un commentaire ajouté au `.grammar` ne change pas la table). Entiers et flottants écrits petit-boutiste octet par octet. Produite par la voie `.grammar` seule (`LoadGrammar`, `Instantiate`, `Derive` dans un `MeshSink`) ; le fichier de test n'inclut aucun en-tête du txt. Générée par `TEST_cgarchi_shape_grammar_doric_temple_frozen.DISABLED_print_the_frozen_table`, sur un binaire MSVC Release dont la parité est 140 / 140 tant que le txt existe ; après un retrait, régénérée seulement avec le lot qui change une primitive ou la grammaire, la différence justifiée (Dt-7). **Amendée** par C-123 (empreinte des valeurs) et C-124 (70 lignes) | U-21 (3), U-22 (3) | T9, revue de T9 |
| C-116 | **Portée par plateforme de la table** : comptes et structure comparés sur toutes les plateformes (entiers ; indépendance à la contraction [H], Dt-47) ; faces, sommets et valeurs comparés sous MSVC Release x64 seulement (`_MSC_VER`, `_M_X64`, `NDEBUG`, sans `__clang__`), **sautés** ailleurs par `GTEST_SKIP` avec le motif « empreintes figées sous MSVC Release x64 seulement (C-116) ». Les faces sont du côté MSVC : une triangulation de polygone peut ordonner ses faces selon des comparaisons de flottants. Pas de table Linux tant qu'un relevé ci-linux n'existe pas (Dt-45). **Amendée** par C-122 (garde partagée, exclusions ajoutées) | U-21 (3), U-22 (3) | T9, revue de T9 |
| C-117 | **Suites de T9** (C-110 prolongée) : `TEST_cgarchi_shape_grammar_doric_temple_frozen` (la table et sa sensibilité ; les empreintes des 50 cas sont calculées une fois par processus) et `TEST_cgarchi_shape_grammar_doric_temple_properties` (propriétés de la voie `.grammar`, à tolérance, toutes plateformes), dans `test/tu_cgarchi_shape_grammar_doric_temple_reference.cpp`. Aucun label `slow` (la suite longue n'en a pas). **Amendée** : 70 cas depuis C-124 | U-21 (3), U-22 (3) | T9, revue de T9 |
| C-118 | **SHA-256 des tests** : `test/sha256_test_support.h`, en-tête de test, vérifié sur les trois vecteurs de FIPS 180-4 (`abc`, vide, 448 bits) et sur un message d'un million de `a` ; indépendant de `TempleGrammarSha256`, qui part avec le txt (Dt-46) | U-21 (3) | T9 |
| C-119 | **Tolérances des propriétés** : valeurs d'un constructeur, 1e-12 (absolue, en m) ; axes des colonnes, centre de la boîte englobante des sommets de chaque partie `Column`, 1e-4 m ; rapport des étendues à deux modules, 1e-5 (relatif). Une colonne est tournée d'un ordre pair (20 cannelures) : sa boîte est centrée sur son axe aux arrondis `float` près. **Amendée** par C-125 (proportionnalité sommet par sommet) | U-21 (3), U-22 (3) | T9, revue de T9 |
| C-120 | **Contrôle Unicode de la CLI** versé : `cgarchi-cli/tests/check_unicode_arguments.py <cgarchi-cli>` (Python 3, bibliothèque standard seule), à côté du serveur MCP de la CLI ; fichiers dans un répertoire temporaire supprimé à la fin ; grammaire lue à `src/cgarchi/data/grammar_doric_temple.grammar` par rapport au script, ou `--grammar` ; code de sortie 0 si tous les contrôles sont verts, 1 sinon, 2 sur ligne de commande invalide. Pas de branchement en CI (U-21 (5)). **Amendée** par C-126 (sortie UTF-8, délai) | U-21 (5), U-22 (3) | T9, revue de T9 |
| C-121 | **Documents figés de l'option (a)** : `test/data/cgarchi_doric_temple_documents/`, les 140 documents `monument/v25` des cas admis, un fichier par cas, nommé `<M\|K>_<iii>_<colonnes>_<module>_<cella>.json` (`iii` : rang du cas dans le corpus admis, M puis K, sur trois chiffres ; module au texte de la parité, `%.17g` pour les voisins des bornes), et un `README.md`. Octets : `DoricTempleGrammar ().Derive (…).documentJson`, écrits par `TEST_cgarchi_temple_grammar_reference.DISABLED_write_the_derived_documents` sur MSVC Release, fins de ligne LF, gardées par **une** ligne `.gitattributes` (`test/data/cgarchi_doric_temple_documents/*.json text eol=lf`, `core.autocrlf` de ce poste : `true`). Ce sont des **entrées figées** : ils gardent `source.sha256` et `derivedBy` du txt et ses renvois « grammaire, l. N » ; on ne les régénère pas après le retrait du txt. Tant que le txt existe, `every_frozen_document_equals_the_document_of_the_txt` compare l'ensemble des noms partout et les octets sur la plateforme de la table (C-122) | U-22 (1) | revue de T9 |
| C-122 | **Garde de plateforme partagée** (C-116 amendée) : `test/tu_cgarchi_frozen_platform.h`, `kFrozenPlatform` vrai sous `_MSC_VER`, `_M_X64`, `NDEBUG`, sans `__clang__`, `_M_ARM64EC` (qui définit aussi `_M_X64`), `_M_FP_FAST` (`/fp:fast`) ni `_M_FP_CONTRACT` (`/fp:contract`). `NDEBUG` admet Release (`/O2`), RelWithDebInfo (`/O2`) et MinSizeRel (`/O1`) : la table est relevée sous Release ; les deux autres sont admises sous l'hypothèse que `/fp:precise` rend les résultats indépendants du niveau d'optimisation **[H]**, non mesurée. Le choix à l'exécution des chemins FMA3 de l'UCRT n'est pas gardé (Dt-44) | U-22 (3) | revue de T9 |
| C-123 | **Empreinte des valeurs** (C-115 amendée) : appels de **tous** les terminaux de pièces (les six constructeurs et `krepisCourse`, `column`, `ring`, `triglyph`, `regula`, `mutule`, `rakingCornice`, `roofPocket`, `cellaPieces`, `porchColumn`), dans l'ordre d'émission : terminal et octet nul, translation du repère (3 `double`), nombre d'arguments positionnels de genre `Num` (uint32) puis leurs `double`, puis les arguments nommés comme en C-115. Lignes et colonnes exclues (des arguments nommés comme de l'appel). Portée : sur la plateforme de la table (C-122) ; les rangs entiers (`krepisCourse`, `column`) y entrent aussi par la structure (`TempleAddress::index`), comparée partout | U-22 (3) | revue de T9 |
| C-124 | **Table de 70 lignes** (C-115 amendée) : les 50 cas de M, puis les 20 cas des bornes du module (`nextafter (0.1, 1.0)` et `nextafter (3.0, 0.0)`, textes `0.10000000000000002` et `2.9999999999999996`, ceux de la parité), ordre colonnes, module, cella. Faces et sommets ne sont hachés que sur la plateforme de la table ; l'instrument `DISABLED_print_the_frozen_table` les hache partout (relevé ci-linux, Dt-45) | U-22 (3) | revue de T9 |
| C-125 | **Proportionnalité** (C-119 amendée) : module 0,25 contre 0,5, chaque coordonnée k de chaque sommet i vérifie \|b(i, k) − 2 a(i, k)\| ≤ 1e-5 × étendue k de b ; faces égales. **Commentaire** : une ligne de commentaire insérée en tête de la grammaire laisse comptes et quatre empreintes inchangés | U-22 (3) | revue de T9 |
| C-126 | **Script de la CLI** (C-120 amendée) : sorties standard reconfigurées en UTF-8 (`errors="backslashreplace"`) au début de `main`, quelle que soit la destination (console, fichier, tube) ; chaque appel de la CLI borné par `--timeout` secondes (120 par défaut), un dépassement rend le contrôle rouge avec son motif ; le verdict d'un contrôle est toujours un booléen | U-22 (3) | revue de T9 |
| C-127 | **Référence de parité dérivée de la grammaire** (C-76, C-102 amendées) : `ReferenceMesh (c)` de `tu_cgarchi_shape_grammar_doric_temple.cpp` est la dérivation du texte embarqué `doric-temple/v2` dans un `MeshSink` ; ses parties sont des `TempleMeshPart` (adresse `TempleAddress` de l'étiquette, plages du puits), soumises aux contrôles de contiguïté et de couverture de `ReferenceOf`. Les mutations (N1 à N9, F-data rouges) comparent le texte muté à cette référence, P1 à P3 séparés comme avant. Les deux tests de parité au txt (`the_default_case_equals_the_reference_mesh`, `every_admitted_case_equals_the_reference_mesh`) sont retirés : la table figée (C-115, C-122) les remplace | U-23, plan de retrait R1 | retrait du txt |
| C-128 | **Documents des comparaisons de données** (C-63, C-80 amendées). (a) `let` et blocs (F-data) : contre le document figé du cas (C-121) lu par `ParseMonument`, sur la plateforme de la table seulement (`kFrozenPlatform`, `GTEST_SKIP` ailleurs, Dt-51) : un document rempli par l'adaptateur depuis ces mêmes `let` serait un instrument incapable d'échouer. (b) Pied de l'entablement, disposition (cumuls, axes), axes d'angle, refus d'une cella qui touche une colonne : contre le **document adapté** du cas, `MonumentData` rempli par `TempleMonumentBlock` depuis les appels des constructeurs enregistrés par `RecordingGrammar` (dérivation sans pièces), dans le processus, sur toute plateforme ; ces contrôles comparent une conversion (`LayoutTemple`, `LayoutKrepis`, `LayoutPeristyle`, `BuildMonumentMesh`) faite par deux chemins depuis les mêmes données | U-23, R1 ; F-data du §7 | retrait du txt |
| C-129 | **Lecture des documents figés** : `test/tu_cgarchi_doric_temple_documents.h`, seule définition du répertoire (`./test/data/cgarchi_doric_temple_documents`, relatif à la racine du dépôt, d'où `TU` est lancé), du nom de fichier d'un cas (C-121 : `<M\|K>_<iii>_<colonnes>_<module>_<cella>.json`, rang dans le corpus admis) et de la lecture d'un fichier à l'octet ; utilisée par `tu_cgarchi_shape_grammar_temple.cpp` (adaptateur, R2) et `tu_cgarchi_shape_grammar_doric_temple.cpp` (C-128 a). Un test (`the_frozen_documents_are_the_admitted_cases_and_their_readme`) exige exactement les 140 noms et le README, sur toute plateforme | U-23, R2 ; C-121 | retrait du txt |
| C-130 | **Script de la CLI à 9 contrôles** (C-120, C-126 amendées) : la commande `temple` retirée, les contrôles 5 (temple), 10 (P4, `grammar` contre `temple`) et la part `temple` du 6 disparaissent ; les sorties STL hors ANSI (7 et 8) passent par `column --settings … --out <chemin.stl>`, réglages écrits par `defaults --order dorique` ; P4 n'a plus de seconde voie : les trois GLB de `grammar` restent comparés à l'octet entre eux (chemins hors ANSI) | U-23, R6 ; Dt-48 | retrait du txt |
| C-131 | **Syntaxe des expressions obligatoire et garde de l'évaluateur** : `ExprSyntax` n'a pas de valeur par défaut (constructeur `explicit` à un argument, `std::invalid_argument` si la fonction des mots réservés est nulle) ; `ExprParser`, `ParseListElement`, `ParseExprList` la reçoivent toujours ; `IsExprKeyword` retirée. `Evaluator::Eval` d'un appel : nom hors de `min`, `max`, `floor`, `round`, `sqrt` → `Evaluator::call`, ou `ExprFault` Evaluation « fonction inconnue » sans résolveur ; fonction du noyau d'une autre arité que la sienne (2 pour `min` et `max`, 1 sinon) → `ExprFault` Evaluation, avant toute lecture d'argument. Le chargeur du `.grammar` refuse déjà ces cas à l'analyse (phase 4, arités) : la garde ne change aucune sortie admise | revue du retrait (2026-12-16), Dt-53 ; forme de la garde : choix de ce lot | revue du retrait |
| C-132 | **Copie des documents figés vers le répertoire d'exécution de ctest** (C-129 amendée) : `test/CMakeLists.txt` supprime `${TU_RUN_DIR}/test/data/cgarchi_doric_temple_documents` avant la copie de `test/data` (même commande POST_BUILD), pour que le test des noms y voie exactement les fichiers du dépôt. Les autres sous-répertoires de `test/data` gardent une copie qui n'efface rien. Le passage du rang d'un cas au nom de son document vit dans `test/tu_cgarchi_doric_temple_documents.h` (`FileNameOf`), seule définition | revue du retrait (2026-12-16) ; portée limitée à ce répertoire : choix de ce lot | revue du retrait |
| C-133 | **Table unique des fonctions du noyau ; syntaxe constante** (C-131 amendée) : `kCoreFunctions` (`shape_grammar_core_expr.h`, nom et arité) est la seule liste des fonctions du noyau ; `CoreFunctionArity` la lit (0 hors du noyau), `IsBuiltinFunction` et l'arité de la phase 4 du chargeur passent par elle. `Evaluator::Eval` a une branche explicite par fonction ; un nom de la table sans branche lève `ExprFault` Evaluation « fonction du noyau sans evaluation '<nom>' » (inatteignable avec la table actuelle). Le test `every_core_function_has_an_evaluation` appelle chaque nom de la table avec son arité, sans résolveur, et exige une valeur. `ExprSyntax` est une classe : constructeur `explicit constexpr`, fonction des mots réservés privée et fixée à la construction, lue par `IsReserved` ; `kGrammarExpr` est `constexpr` (initialisation constante garantie par le compilateur) | revue de §12.10 (2026-12-16) ; forme de la table et de l'accesseur : choix de ce lot | revue du retrait |
| C-7, C-9, C-108, C-113 (U-23) | **Amendées par le retrait** : C-7 : la table MSVC est la seule référence au bit ; Linux n'a que comptes, structure et propriétés (Dt-45). C-9 et C-113 : sans objet (plus de voie txt, `ClassifyTxtError` et `TxtRefusalDifference` retirées) ; C-108 : P5 sur R ne compare plus que la voie `.grammar` à la table écrite en dur. C-109 : `grammar` est la seule commande du temple de la CLI. C-121 : les documents figés ne sont plus régénérables, le README cite l'étiquette `doric-temple-v1-last`, dernier état qui contient le txt, hors de l'historique de `main` (Dt-49, §12.10) | U-23 | retrait du txt |

## 3. Lot T0 (2026-12-12)

### 3.1 Prédictions, écrites avant toute mesure

| # | Prédiction | Instrument prévu | Fondement |
|---|---|---|---|
| T0-a | sha256 des GLB d'opus sous MSVC Release égaux aux valeurs du 2026-12-11 : `hephaistos` `6d494195…`, `parthenon` `12891bd6…`, `ares` `036a7bff…` | `opus --monument <m> --out`, `sha256sum` | [E] les commits et modifications depuis (archive dans `src/cgmesh` et `sinaia`, correction d'un test) ne touchent pas, d'après leur périmètre annoncé, l'export GLB ni cgarchi ; risque : l'export GLB vit dans `cgmesh` |
| T0-b | Colonnes du péristyle = 6c − 2 (22, 34, 46, 58, 70) sur tous les cas admis | compte des `TempleMeshPart` d'élément `Column` | plan §3 [V] |
| T0-c | Krépis : 4 parties de 16 sommets et 12 faces sur tous les cas admis | idem, `KrepisStep` | plan §3 [V] |
| T0-d | Anneau 1 ; triglyphes 12c − 4 ; regulae 12c − 4 ; mutules 24c − 8 ; fronton 3 (2 corniches rampantes et 1 comble) | idem, par `TempleElement` | [H] : triglyphes = Σ par côté (2n − 1) − 4 angles partagés ; une regula par triglyphe ; une mutule au droit de chaque triglyphe et de chaque métope, angles partagés |
| T0-e | Cella `in_antis` : nombre de pièces constant (indépendant de c et de `module`), 4 colonnes de porche ; `aucune` : 0 | idem | [H] |
| T0-f | Les comptes (parties par famille, sommets, faces) ne dépendent que de (c, `cella`), pas de `module`, sur les 140 cas admis | comparaison des comptes entre modules | [H] appuyée par `the_module_scales_the_temple` (0.25 et 0.5 : mêmes faces) |
| T0-g | Aucun cas de M ni de K n'est refusé par une primitive (R-M01 non déclenchée) | construction de chaque cas, exception attrapée | [E], confiance moyenne : la gutta à `module` = 0.1 a 7,2 mm de diamètre |
| T0-h | Frontière document → `MonumentData` : aller-retour JSON exact, `MonumentData` égal au bit sur les 140 cas | comparateur au bit, document relu puis réécrit par nlohmann | [V par lecture] l'écriture de nlohmann rend un texte relu exactement |
| T0-i | Deux constructions indépendantes d'un même cas donnent P1-P3 égaux (déterminisme) | comparateur P1-P3 | [V par lecture] aucun aléa ni état global de sortie |
| T0-j | R (17 cas) : tous refusés par `TempleGrammarError` dans `Derive`, avant tout document ; catégories : `colonnes` 2, 3, 14 domaine ; 5, 7, 9, 11 valeur métier ; 6.5 type ; `module` 0.099999999999999992, 3.0000000000000004, 0 domaine ; `nan` type ; `ditriglyphe` valeur métier ; `autre`, `ionique`, `prostyle` domaine ; `foo` clé inconnue | classificateur des messages, test | lecture de `ParameterValue` et de `Derive` [V] |
| T0-k | Seuls `cgarchi-cli/main.cpp` et `test/tu_cgarchi_temple_grammar.cpp` incluent `classical_temple_grammar.h` (hors sa propre implémentation et le CMake d'embarquement) | grep des include sur tout le dépôt hors `build/` | grep du 2026-12-12 au plan |

### 3.2 Cartographie des deux voies (lecture du code, 2026-12-12)

Voie txt, référence **[V par lecture]** :

| # | Étape | Code | Sortie | Fautes levées |
|---|---|---|---|---|
| 1 | Chargement, ligne à ligne ; noms non résolus | `TempleGrammar::Parse` (`classical_temple_grammar.cpp:659-876`) | grammaire | `TempleGrammarError` (ligne du texte) |
| 2 | Valeurs de paramètres, texte → `Value` | `ParameterValue`, `ParseInteger`, `ParseReal` (`:474-531`), dans `Derive` (`:1058-1076`) | environnement | `TempleGrammarError` : l. 0 pour une valeur donnée, l. de la déclaration pour un défaut |
| 3 | `let` et `require`, ordre du fichier | `Evaluator` (`:897-1036`), `Derive` (`:1078-1085`) | `double` | `TempleGrammarError` |
| 4 | Blocs terminaux → document | `Derive` (`:1096-1181`) : valeur `double` écrite par `ordered_json` ; compte (unité `1`) arrondi à l'entier si l'écart est au plus 1e-9 (`JsonNumber`, `:1038-1048`) ; `dump (2)` | texte `monument/v25` | `TempleGrammarError` |
| 5 | Document → `MonumentData` | `ParseMonument` (lecteur strict, `json_reader::StrictReader`, nombres par nlohmann ; la précision 6 ne sert qu'aux messages, `classical_monument.cpp:37, 83`) | `MonumentData` | `std::runtime_error` « monument/v25 <chemin> : <motif> » : unités et statuts hors liste, longueur ≤ 0 ou non finie, compte non entier ou < 1, bloc exigé absent (MO-P2), axes non croissants… |
| 6 | Rapport des parties | `ReportMonumentParts` (drapeaux `present` contre la table MO-P2, `classical_monument.cpp:754` : `controls` exige `peristyle` et réciproquement) | rapport | `std::invalid_argument` |
| 7 | Conversions | `MonumentKrepisSettings`, `MonumentPeristyleSettings`, `MonumentColumnSettings`, `MonumentEntablatureSettings`, `MonumentPedimentSettings`, `MonumentCellaSettings`, `MonumentPorchSettings` ; longueurs par `MonumentLength` (mètre : identité, `MonumentMetres`, `:1955-1956`) ; replis lus sur le **statut** et la provisoire (`grooveDepth`, `:2114-2116` ; `innerFace`) | `*Settings` | `std::invalid_argument` « Monument : … » |
| 8 | Assemblage | `BuildTempleMesh` : pièces ajoutées par `Accumulator::Append` (`classical_temple.cpp:103-130`), `float(double(v) + t)`, translation nulle hors colonnes | maillage, `TempleMeshPart` | `std::invalid_argument` « Temple : … » |

Voie `.grammar`, cible (DT-1, DT-3, DT-6 ; spécification `temple_grammar_language.md`) : chargement v2
→ étape 2 (fonctions extraites, **commune**) → étape 3 (évaluateur extrait, **commun**) → terminaux :
l'adaptateur DT-3 remplit le bloc typé de `MonumentData` **sans document** (le plan ne prévoit pas de
sérialisation) → étapes 6 à 8 (**communes**), le puits reprenant la règle de `Accumulator::Append`.

Frontières et contrôles :

| Frontière | Commune ? | Contrôle en T0 | Vu rouge |
|---|---|---|---|
| F-par : valeurs de paramètres (étape 2) | oui après T1 (code extrait) | P5 sur R, voie txt : `every_refused_case_is_refused_by_derive_in_its_category` | §3.4 |
| F-eval : valeurs évaluées (étape 3) | oui après T1 | **non observable en T0** : l'`Evaluator` est dans un espace anonyme (`classical_temple_grammar.cpp:894-1050`). Mesure indirecte : B1+B2 par recalcul indépendant des clés à un seul produit (`single_product_keys_equal_their_independent_recomputation`) ; la mesure directe est le critère de T1 (50 documents égaux à l'octet avant et après l'extraction) | §3.4 |
| F-doc : document `monument/v25` (étapes 4-5) | **non** : la voie `.grammar` le contourne | B2 complet : chaque valeur du document dans son champ, au bit, avec unité, statut, sources, `readme`, drapeaux de bloc (`every_document_value_lands_bit_exact_in_its_field`). Il **ne prouve pas** la parité de la voie `.grammar`, qui ne passe pas par là : il fixe ce que l'adaptateur doit reproduire. Sa table `ScalarFields` (125 clés scalaires [V, décompte des entrées], plus 2 suites, 1 polygone, 2 listes de contrôle) est la liste des champs que l'adaptateur doit remplir | §3.4 |
| F-data : `MonumentData` (entrée de l'étape 6) | type commun, producteurs différents | contrôle dédié à écrire en T3 : `MonumentData` de l'adaptateur contre `ParseMonument` du document txt, champ à champ par la même table | — (T3) |
| F-set : `*Settings` (étape 7) | fonction commune | aucun comparateur, par décision (C-10) : égalité déduite de F-data au bit, contrôlée en aval par P1-P3 | sans objet |
| F-mesh : P1-P3 (étape 8) | code commun | `the_txt_chain_is_deterministic_on_the_admitted_corpus` et `instrument_the_mesh_comparison_sees_each_alteration` | §3.4 |

Ce que l'adaptateur contourne (R-JSON) : les validations de l'étape 5. Sur le domaine du txt, aucune
ne se déclenche sur les 140 cas admis (ils passent tous `ParseMonument`, §3.4) et tous les refus de R
précèdent le document (§3.4). Deux obligations en découlent pour l'adaptateur **[V par lecture]** :
poser `present.controls` avec `present.peristyle` (sinon l'étape 6 lève, table MO-P2), et reproduire
les statuts (`convention`, `déduit`, `manquant`), que l'étape 7 lit.

### 3.3 Corpus fixé

M (50 cas, plan §9), K (90 cas, C-8) et R (17 cas) sont écrits dans le plan (§9) et dans
`test/tu_cgarchi_temple_grammar_reference.cpp` (`MatrixModules`, `ComplementModules`,
`RefusedCorpus`). Le test `the_corpus_is_the_one_of_the_plan` vérifie les tailles et que le texte des
quatre voisins `nextafter` se relit exactement sur eux.

### 3.4 Mesures

Machine de développement, MSVC Release, `build/windows-perso`. Chaque exécution a attendu au moins
2 100 Mio de mémoire libre (script d'attente, valeur relevée avant chaque lancement : 2 666, 2 610,
2 575 pour opus ; 2 495 à 3 089 pour `TU`).

| Mesure | Instrument | Résultat **[M]** |
|---|---|---|
| sha256 des GLB d'opus | `opus.exe` reconstruit (seul `opus.cli/main.cpp` recompilé, bibliothèques à jour), `opus --monument <m> --out`, `sha256sum` | `hephaistos` `6d494195…`, `parthenon` `12891bd6…`, `ares` `036a7bff…` (valeurs complètes au plan, T0) : **identiques** au 2026-12-11 |
| Comptes, 140 cas admis | `DISABLED_print_the_counts_of_the_admitted_corpus` (6,1 s) | table du plan (T0) ; aucun refus ; aucune partie hors des six familles ; familles dans l'ordre 1 → 6 sur les 140 cas |
| Consommateurs de `classical_temple_grammar.h` | `grep -rn "#include.*classical_temple_grammar"` hors `build/` et `.git/`, puis grep des noms `TempleGrammar`, `DeriveTempleMonument`, `DoricTempleGrammar` dans les `.cpp .h .py .js .ts` | `cgarchi-cli/main.cpp:41`, `test/tu_cgarchi_temple_grammar.cpp:11`, plus le nouveau test ; aucun autre. Minorant au sens strict (grep) ; la sous-commande `temple` de la CLI n'est appelée par aucun script du dépôt (grep `"temple"`) |
| Tests de l'interprète | `TU --gtest_list_tests --gtest_filter=TEST_cgarchi_temple_grammar.*` | **14** (le critère de T1 en annonçait 15 ; corrigé au plan) |
| Clés à un seul produit `<litteral> * M` | `ProductKeys` (regex sur le txt), recoupé par `grep -cE` du même motif | 75 (80 lignes en `* M`, dont 5 composées) |
| Suite T0 | `TU --gtest_filter=TEST_cgarchi_temple_grammar_reference.*:TEST_cgarchi_temple_grammar.*` | 26 tests verts (12 nouveaux, 14 existants) ; 28,1 s pour les 12 nouveaux, dont 19,9 s pour le déterminisme (280 constructions) et 7,5 s pour les comptes |

**Contrôles vus rouges.** Deux formes, toutes deux exécutées :

1. **Permanente** : chaque comparateur a son test `instrument_*`, qui l'applique à un cas altéré et
   exige qu'il le signale (1 ulp `float` d'un sommet, indice de face, adresse seule, plage seule ;
   1 ulp `double` d'une valeur, unité, statut, drapeau de bloc, axe de contrôle, clé inconnue ; une
   partie de plus, un sommet de plus ; 1 ulp d'une clé à produit et module voisin ; catégorie et sujet
   faux, cas admis). Tous verts : les instruments savent échouer.
2. **Mutation unique** du fichier de test, construite et exécutée puis restaurée (`cp` de la copie,
   reconstruction) : ligne `6 / in_antis` à 141 mutules ; `colonnes = 5` attendu en domaine ; valeur
   attendue des clés à produit et du document décalée d'1 ulp `double` ; seconde construction du
   déterminisme à `module = 0.37` au lieu de 0.5. Résultat **[M]** : `every_admitted_case_has_the_reference_counts`
   rouge sur 14 cas (les 14 modules de `6 / in_antis`), `every_refused_case_…` sur 1, `every_document_value_…`
   sur 140, `single_product_keys_…` sur 140, `the_txt_chain_is_deterministic_…` sur 10 (les cas à 0.5).
   La même exécution a révélé une borne fausse posée avant mesure (`keys.size () >= 80`, mesuré 75) :
   corrigée en égalité à 75.

Suite complète `TU` (fin de lot, MSVC Release) : voir §3.5, dernière ligne.

### 3.5 Prédictions contre mesures

| # | Prédiction (§3.1) | Résultat | Écart | Cause |
|---|---|---|---|---|
| T0-a | sha256 inchangés | identiques | aucun | — |
| T0-b | 6c − 2 colonnes | 22, 34, 46, 58, 70 sur les 140 cas | aucun | — |
| T0-c | krépis 4 × (16, 12) | 4 parties, 64 sommets, 48 faces sur les 140 cas | aucun | — |
| T0-d | anneau 1, triglyphes et regulae 12c − 4, mutules 24c − 8, fronton 3 | anneau 1 ; 12c − 4 ; 12c − 4 ; **mutules 24c − 4** ; fronton 2 + 1 | mutules : +4 (une par angle) | 1 (hypothèse de partage aux angles non lue dans `LayoutGreekOrnaments`) |
| T0-e | cella constante, 4 colonnes de porche | 19 parties (15 pièces et 4 colonnes), 59 200 sommets, 118 324 faces, quel que soit c ; 0 sans cella | aucun | — |
| T0-f | comptes indépendants du module | vrai sur les 14 modules × 10 couples | aucun | — |
| T0-g | aucun refus de primitive | aucun sur 140 | aucun | — |
| T0-h | document → `MonumentData` exact | 140 / 140, toutes clés connues de la table | aucun | — |
| T0-i | déterminisme P1-P3 | 140 / 140 | aucun | — |
| T0-j | R : catégories prévues, refus dans `Derive` | 17 / 17, tous par `TempleGrammarError` avant document | aucun | — |
| T0-k | consommateurs | conforme | aucun | — |
| fin de lot | suite `TU` complète sans échec | `TU.exe` lancé dans `test/test-run` : 3 593 tests de 276 suites, **3 581 verts, 0 échec**, 12 sautés, 28 désactivés, 493 s (mémoire libre au lancement : 2 843 Mio). `ctest` n'a pas été lancé tel quel (même binaire, découverte test par test) ; ci-linux non jouée ici (U-1) | aucun | — |

### 3.6 Points ouverts

- **PO-1 (C-7, T9, conséquence de U-1) — tranché le 2026-12-12.** La table ci-linux des empreintes
  en mémoire de T9 ne peut pas être lue depuis la machine de développement. Décision de l'utilisateur :
  **table MSVC seule** en T9 ; le txt, son interprète, `cgarchi-cli temple` et les tests de comparaison
  entre les deux voies sont **conservés** tant que l'utilisateur n'a pas fourni de relevé ci-linux, faute
  de quoi Linux perdrait toute référence au retrait. Inscrit : C-7 amendée ; plan, T9 (contenu, critère,
  prédiction) ; Dt-5 et Dt-7 (`debt_cgarchi.md` §9).
- **PO-2 (F-data, T3).** Le comparateur document → `MonumentData` compare aussi `readme` et
  `sources`. La voie `.grammar` écrira d'autres lignes dans `readme` (« grammaire, l. N »). À trancher
  en T3 : ce que l'adaptateur écrit dans `readme`, et si la comparaison F-data l'exclut (les
  conversions ne le lisent pas [H, à vérifier par lecture en T3]).
- **PO-3 (F-set) — tranché le 2026-12-12.** Le plan demandait de comparer champ à champ « après
  chaque frontière commune », dont la conversion `Monument*Settings`, sans dire contre quoi avec une
  seule voie. Décision de l'utilisateur : la lecture proposée en T0 est **acceptée** ; aucun comparateur
  de `*Settings` n'est écrit. Inscrit : C-10 ; plan, §4 et critère de T0 ; cartographie (§3.2).
- **PO-4 (F-eval).** Non observable avant T1 (espace anonyme) ; mesurée indirectement en T0 sur les
  75 clés à un produit. Le critère de T1 (50 documents égaux à l'octet) la couvre directement.
- **PO-5 (durée).** La suite T0 dure 28 s en Release, dont 20 s de déterminisme (2 × 140
  constructions). La prédiction de T8 (« suite de parité en moins de 10 s », 100 constructions) est
  à revoir si la parité joue M et K : environ 70 ms par construction [M, 19,9 s / 280].

## 4. Lot T1 (2026-12-12)

### 4.1 Prédictions, écrites avant tout build

| # | Prédiction | Instrument prévu | Fondement |
|---|---|---|---|
| T1-a | Documents `monument/v25` dérivés par le txt **égaux à l'octet** avant et après l'extraction : **50 sur 50** sur M (critère du plan) ; en complément 90 sur 90 sur K, et les 17 messages de refus de R égaux à l'octet | instrument `DISABLED_write_the_derived_documents` (ajouté au test de référence **avant** l'extraction), exécuté sur le binaire d'avant puis sur celui d'après, `cmp` fichier à fichier ; l'instrument de comparaison est vu rouge sur un fichier altéré d'un octet | [E], confiance haute : l'extraction déplace le code sans en changer une opération ; seul le type d'exception interne change, et le txt le reconvertit en `TempleGrammarError` au même texte |
| T1-b | Les 14 tests `TEST_cgarchi_temple_grammar.*` et les tests activés de `TEST_cgarchi_temple_grammar_reference.*` restent verts | `TU --gtest_filter` | idem |
| T1-c | Au moins 12 grammaires fautives refusées au chargement avec catégorie, sujet, ligne et colonne ; prévu : **28** cas, couvrant `lexique`, `syntaxe`, `en-tete`, `nom-inconnu`, `nom-duplique`, `type`, `declaration`, `recursion`, `ancre-dupliquee` ; chacun **rouge** sur une version du chargeur privée de son contrôle | mutation scriptée du chargeur, un contrôle neutralisé à la fois, reconstruction, test ciblé, restauration | [E] ; risque nommé : deux contrôles qui se recouvrent (le test resterait vert sous la mutation de l'un, l'autre levant la même faute) — ce serait un instrument incapable d'échouer, à corriger |
| T1-d | Les exemples E1 à E13 de la spécification se chargent ou sont refusés comme elle l'écrit, **sauf E9** (unité d'argument attendue par la bibliothèque), qui demande les déclarations d'une bibliothèque (§4.2) | tests du langage | spécification §10 |
| T1-e | Aucun en-tête de domaine dans `shape_grammar_core*` : 0 ligne au `grep -nE '#include.*(classical_|gothic_)'` ; le détecteur est vu rouge sur un include ajouté | grep | Q8 du plan |
| T1-f | Aucune régression de temps mesurable sur `TEST_cgarchi_temple_grammar.*` : écart des médianes de 3 exécutions avant et après inférieur à 5 % | temps rapporté par gtest | [E] : mêmes opérations ; un `try` de plus par appel public, sans coût hors exception |
| T1-g | `cgarchi-cli` compile sans modification ; suite `TU` complète sans échec | build de la cible `cgarchi-cli` (Release) ; `TU.exe` complet | [E] |

### 4.2 Lacune rapportée : déclarations des bibliothèques au chargement

Le plan (T1, « vérification statique de **tous** les noms au chargement : […] terminaux déclarés par la
bibliothèque ») et la spécification (§5 « La bibliothèque déclare l'unité attendue de chaque clé » ;
§9, `en-tete` « bibliothèque inconnue », `type` « argument requis absent ou inconnu de la
bibliothèque, unité d'argument autre que l'unité attendue » ; E9) supposent que le chargeur connaît les
déclarations d'une bibliothèque. Le registre typé des bibliothèques n'arrive qu'en T2 (plan, T2,
« un registre typé de bibliothèques (`uses`) »), la bibliothèque `temple` en T3. Ni le plan ni la
spécification ne disent comment T1 s'en passe. **Non tranché en T1, rapporté** (consigne du lot).
**Tranché le 2026-12-12 (U-7, PO-6)** : registre des déclarations lu par le chargeur, au début de T2
(§5).

Ce que T1 fait, sans rien supposer d'une bibliothèque [V, lecture et tests] : `LoadGrammar (texte,
source)` ne reçoit aucune bibliothèque ; le préfixe d'un `QNOM` doit être une bibliothèque **déclarée
par `uses`** (`nom-inconnu` sinon), un `QNOM` dont le préfixe n'est pas une bibliothèque est un champ
d'ancre ; l'unité d'un argument doit appartenir à `m 1 ratio deg` (lexique de la syntaxe). Le
commentaire d'en-tête de `shape_grammar_core_language.h` l'énonce.

Ce que T1 ne vérifie donc pas, et qui demande les déclarations : un nom de bibliothèque inconnu
(`en-tete`) ; un terminal absent d'une bibliothèque déclarée ; l'arité positionnelle d'un terminal
(`boites.rangee(n, pas)`) ; un argument requis absent, une clé inconnue, une unité autre que l'unité
attendue (**E9**) ; le champ lu sur une ancre (`b.dessus` : champ inconnu de la bibliothèque) ; le genre
rendu par un terminal (repère, suite). Lecture proposée, à arrêter par l'utilisateur ou l'`architect` :
ces contrôles se font en T2, au moment où le registre existe, par un second passage
(`Check (arbre, registre)`) ou par un paramètre de `LoadGrammar` ; dans les deux cas, E9 devient un
test de T2.

### 4.3 Ce qui a été fait

- **Extraction (DT-1).** `shape_grammar_core_expr.{h,cpp}` (espace `cgarchi::shape_grammar`) reçoit,
  sans changement d'opération, le lexique des expressions (`Tok`, `Token` désormais avec ligne et
  colonne), `TokenCursor`, `Expr`, `Value`, `ExprParser`, `Evaluator`, `ParseInteger`, `ParseReal`,
  `ParameterValue` (sur un `ParameterDomain` propre au noyau). Les fautes du noyau sont des `ExprFault`
  (sorte, ligne, colonne, motif) ; `TempleGrammar::Parse` et `Derive` les rendent en
  `TempleGrammarError` au même texte (function-try-block). Diff de `classical_temple_grammar.cpp` :
  49 lignes ajoutées, 485 retirées, toutes des déplacements, les renommages `IsKeyword` →
  `IsExprKeyword` et l'enrobage de `ParameterValue` [V, `git diff`, relu]. `ExprSyntax` choisit la
  forme des appels : txt, fonctions intégrées seules (arité vérifiée à l'analyse, inchangé) ;
  `.grammar`, nom résolu par le chargeur, au moins un argument (EBNF, `exprs`).
- **Langage.** `shape_grammar_core_language.{h,cpp}` : lexique ligne/colonne (`TokenizeGrammar`),
  analyseur de l'EBNF (§3), arbre (`GrammarTree`), vérifications du chargement dans l'ordre de la
  spécification (§1) : lexique, syntaxe, en-tête, noms (§4), genres et unités (§5), graphe d'appel
  (récursion depuis l'axiome, puis symboles non atteints) et multiplicité des liaisons d'ancre (§8.3).
  `GrammarError` porte catégorie, sujet, source, ligne, colonne ; `what()` = `"<source>, l. <ligne> :
  <motif>"`. Instanciation et dérivation : non faites (T2).
- **Tests.** `test/tu_cgarchi_shape_grammar_language.cpp`, 52 tests : lexique (4), exemples E1 à E13
  sauf E9 (admis : 10 ; refusés : E5, E6, E7, E12 ; structure : E1, E4, E11, E13), et **78 grammaires
  fautives** avec catégorie, sujet et ligne (et colonne sur 9 d'entre elles) : `type` 26,
  `nom-duplique` 13, `nom-inconnu` 12, `declaration` 11, `en-tete` 5, `syntaxe` 4,
  `ancre-dupliquee` 3, `lexique` 2, `recursion` 2 [M, comptage des attentes].
- **Instrument T1-a.** `DISABLED_write_the_derived_documents` (test de référence de T0) écrit les 140
  documents admis et les 17 refus de R dans `$CG_TEMPLE_DOCUMENTS_DIR` ; désactivé, il ne court pas
  dans la suite.

### 4.4 Mesures (MSVC Release, `build/windows-perso`, 2026-12-12)

- **Documents (T1-a).** Instrument exécuté sur le binaire d'avant l'extraction (157 fichiers écrits)
  puis sur une copie du binaire d'après l'extraction seule (`TU_t1_extraction.exe`, construit avant
  le langage) : **157 / 157 égaux à l'octet** par `cmp` (M 50 / 50, K 90 / 90, R 17 / 17, chaque refus
  au format `type|what()`) [M]. Comparateur vu rouge : un octet altéré dans `M_017_6_1_aucune.json`
  donne 156 / 157 [M].
- **Temps (T1-f).** `TU --gtest_filter=TEST_cgarchi_temple_grammar.*`, 3 exécutions, chacune après
  2 100 Mio libres : avant 398, 376, 389 ms (médiane **389**) ; après 465, 388, 386 ms (médiane **388**),
  écart −0,3 % [M]. La première exécution d'après (465 ms) est isolée : non expliquée, non retenue par la
  médiane.
- **Builds.** Avant, extraction seule, final : aucun avertissement du compilateur sur les sources
  touchées [M, `-v:minimal`, `grep warning`]. `cgarchi-cli` (Release) compile sans modification ni
  avertissement [M].
- **En-têtes de domaine (T1-e).** `grep -nE '#include.*(classical_|gothic_)'
  src/cgarchi/shape_grammar_core*` : **0 ligne** sur les quatre fichiers ; vu rouge : 1 ligne
  (`classical_monument.h`) sur une copie de `shape_grammar_core_language.h` où l'include est ajouté [M].
  Le noyau n'inclut que la bibliothèque standard et ses propres en-têtes.
- **Suite complète (T1-b, T1-g).** `TU.exe` dans `test/test-run` : **3 645 tests de 277 suites, 3 633
  verts, 0 échec**, 12 sautés (`ImportScad`, OpenSCAD absent, comme en T0), 29 désactivés, 414 s
  (mémoire libre au lancement : 2 741 Mio) [M]. Les comptes se recoupent avec T0 : +52 tests, +1 suite
  (le langage), +1 désactivé (l'instrument T1-a). Dont `TEST_cgarchi_temple_grammar` 14 / 14 et
  `TEST_cgarchi_temple_grammar_reference` 12 / 12 [M].
- **Tests du langage.** 40 / 40 verts au premier build ; 52 / 52 au final [M]. Deux attentes fausses
  des tests (indice de jeton, ligne d'une ancre) ont été corrigées avant le premier build. La
  préparation des mutations (un contrôle par mutation, chacun relié à un test) a changé le chargeur
  trois fois : retrait de deux contrôles **incapables d'échouer** (la vérification du jeton
  d'identifiant après `grammar`, recouverte par celle de la forme `<nom>/v2` ; une branche `each` de
  la vérification des listes, recouverte par celle des expressions), et refus en `syntaxe` d'un appel
  sans argument (`f()`), que l'analyseur admettait contre l'EBNF (`exprs` exige une expression). 12
  tests ont été ajoutés pour les contrôles qui n'en avaient pas.
- **Mutations (T1-c).** Script (`mutate.py`, hors dépôt) : 54 contrôles du chargeur et de l'analyseur
  d'expressions neutralisés **un à la fois**, chacun relié aux tests qui doivent rougir ; reconstruction,
  `TU --gtest_filter=TEST_cgarchi_shape_grammar_language.*`, restauration [M]. **54 / 54 rouges sur
  leur test attendu**, et seuls des tests de refus ont rougi (aucun test d'admission ni de structure) ; sources
  restaurées égales à l'origine (sha256), puis 52 / 52 verts. Couverture par catégorie : `lexique` 2,
  `syntaxe` 4, `en-tete` 4, `nom-inconnu` 10, `nom-duplique` 8, `type` 13, `declaration` 10,
  `recursion` 1, `ancre-dupliquee` 2. Une première campagne par groupes (13 groupes de mutations de
  catégories distinctes) donnait déjà 54 / 54 mais sans attribuer chaque rouge à sa mutation ; elle
  est remplacée par la campagne unitaire. Limite : les 54 sites sont ceux que j'ai énumérés, pas une
  mutation systématique de chaque ligne ; les contrôles déplacés du txt vers le noyau des expressions
  ne sont couverts que par les tests du txt, inchangés.

### 4.5 Prédictions contre mesures

| # | Prédiction (§4.1) | Résultat | Écart | Cause |
|---|---|---|---|---|
| T1-a | 50 / 50 documents égaux (90 / 90 K, 17 refus R) | 157 / 157 égaux à l'octet ; comparateur vu rouge | aucun | — |
| T1-b | 14 tests du txt et tests de référence verts | 14 / 14 et 12 / 12 | aucun | — |
| T1-c | ≥ 12 grammaires fautives, prévu 28, chacune rouge sans son contrôle | **78** grammaires fautives (9 catégories) ; 54 contrôles, 54 / 54 rouges un à un | 78 au lieu de 28 ; deux contrôles incapables d'échouer trouvés et retirés avant la campagne | 6 pour le nombre (les catégories `type` et `nom-duplique` ont plus de sites que prévu) ; 7 pour les deux contrôles recouverts (risque nommé dans la prédiction) |
| T1-d | E1-E13 conformes sauf E9 | conformes : 10 admis, E5, E6, E7, E12 refusés comme écrits ; E9 non testé | aucun | — |
| T1-e | 0 en-tête de domaine, détecteur vu rouge | 0 ; 1 sur la copie altérée | aucun | — |
| T1-f | écart des médianes < 5 % | −0,3 % (389 → 388 ms) | aucun | — |
| T1-g | `cgarchi-cli` compile ; `TU` sans échec | compile sans avertissement ; 3 645 tests, 0 échec | aucun | — |
| hors prédiction | appel sans argument | l'analyseur admettait `f()` contre l'EBNF ; corrigé et testé | — | 1 (écart à la spécification vu par la mutation, pas par les exemples) |

### 4.6 Points ouverts pour T2

- **PO-6 (Dt-9) — tranché le 2026-12-12 (U-7).** Déclarations des bibliothèques au chargement : §4.2.
  Décision : T2 commence par le registre, une déclaration C++ par bibliothèque, lue par le chargeur
  (§5).
- **PO-7 (T3 à T5).** Les références internes à un bloc du txt (`entablature.*`, `cella.*`,
  `columns.height`) ne sont pas des ancres : en `.grammar`, `x.y` n'est un champ d'ancre que si `x`
  est lié par `->` et n'est pas une bibliothèque (spécification §4). Ces valeurs devront être
  écrites en `let` ; la traduction est à faire en T3-T5, non en T1.
- **PO-8 (T2).** Instanciation (paramètres donnés, `require`, catégories `parametre-*` et
  `contrainte`) et dérivation (`evaluation`, `ancre-absente`, `limite`, `primitive`, multiplicité
  d'ancre à la dérivation) ne sont pas faites : `LoadGrammar` rend un arbre vérifié, rien d'autre.
- **PO-9 (ci-linux, U-1).** Rien n'a été joué sous GCC : la compilation GCC du noyau
  et l'égalité des 50 documents sous Linux restent à confirmer par la CI.
- **PO-10 (Dt-4).** Reconfigurer CMake après tout ajout de fichier tant que les GLOB demeurent.

### 4.7 Correctifs de la revue de T1 (2026-12-12)

Décisions de l'utilisateur du 2026-12-12 sur la revue de T1 (U-6 du plan) :

| Réf. | Constat de la revue | Décision |
|---|---|---|
| I-1 | Récursion non bornée : 500 parenthèses imbriquées, une somme de 3 000 termes ou 5 000 `-` unaires dans un `let` font déborder la pile (0xC00000FD, MSVC Release) ; récursions dans `ExprParser`, `Checker::ExprNames`, `GenreOf`, `Block`/`LoopBody`, `Visit`, et destruction en chaîne des `shared_ptr<Expr>` | Profondeur maximale **256**, refus **au chargement** en catégorie `limite`, avec ligne et colonne. Amendement de la spécification (§7, §9, §11) |
| m-1 | `each min in 0 .. 2 : min` admis dans un élément de liste, alors que `for min in` est refusé (spécification §2) | Refus au chargeur, `syntaxe`, txt inchangé |
| m-2 | `let x = ("a") + 1` signale la colonne de `"a"` (10) au lieu de `(` (9) (spécification §9) | Le nœud rendu par `( expr )` prend la position de `(` |
| m-3 | Une parenthèse ou un crochet non fermé (`A --> B(1`, l. 4) est signalé l. 5, sans lien avec sa cause | Garder la position d'ouverture et la citer dans le motif |
| m-4 | Une marque d'ordre UTF-8 (BOM) en tête de texte est refusée (`lexique`, 0xEF) | L'ignorer en tête du texte seulement. Amendement de la spécification (§2) |
| m-5 | Un `NOMBRE` non fini (`1e999`) est admis dans le `.grammar` | Refus dans `TokenizeGrammar`, `lexique` ; txt inchangé |
| m-6 | Commentaires historiques (`test/tu_cgarchi_shape_grammar_language.cpp:4-5`, `shape_grammar_core_language.h:7-8`) | Remplacés par l'énoncé de la règle |
| m-7 | `strtod` dépend de `LC_NUMERIC` | **Non corrigé** : dette Dt-13, statut [H] |

#### 4.7.1 Prédictions, écrites avant tout build

| # | Prédiction | Instrument prévu | Fondement |
|---|---|---|---|
| R1-a | 157 / 157 documents du txt égaux à l'octet au relevé fait **avant** les correctifs (M 50, K 90, R 17) | `DISABLED_write_the_derived_documents`, binaire d'avant (`TU_before_fix.exe`, sha256 `2f92ce56…`) puis binaire final, `cmp` | [E], confiance haute : profondeur des expressions du txt très loin de 256 (au plus 2 parenthèses imbriquées par ligne et 32 opérateurs binaires sur une ligne hors commentaires [M, `awk` sur `grammar_doric_temple.txt`]) ; m-2 ne change que des colonnes, nulles dans le txt, et la ligne d'une instruction du txt est unique |
| R1-b | Les 14 tests `TEST_cgarchi_temple_grammar.*`, les 12 de référence et les 52 du langage déjà présents restent verts | `TU --gtest_filter` | [E], confiance moyenne : aucun test existant n'attend la colonne d'un opérande entre parenthèses [H, non relu test par test] |
| R1-c | Chaque nouveau test est rouge sur un build où son correctif est neutralisé, puis vert ; les trois scénarios de la revue **plantent** (0xC00000FD) sans la borne | build neutralisé, tests lancés un à un | constat de la revue |
| R1-d | La grammaire admise la plus profonde (256 blocs, expression de 256 niveaux au plus profond) se charge et se détruit dans la pile par défaut (1 Mio) de MSVC Release, avec une marge d'au moins 4 | fil d'exécution à pile réduite (mesure ponctuelle, hors dépôt) | [E], confiance basse : de l'ordre de 10 cadres par niveau d'expression, taille de cadre non mesurée |
| R1-e | `cgarchi-cli` compile ; suite `TU` complète sans échec | build ; `TU.exe` complet | [E] |

#### 4.7.2 Ce qui a été fait

- **I-1, expressions** (`shape_grammar_core_expr.{h,cpp}`, partagé avec le txt). `kMaxDepth = 256`.
  Profondeur d'un nœud (`Expr::depth`, `SetDepth`) : 0 pour une feuille, 1 + le maximum des
  enfants ; une paire de parenthèses ajoute 1 au nœud qu'elle entoure. Les constructions qui
  récursent dans l'analyseur (`(`, `-` unaire, `not`, `if`, appel) ouvrent un niveau
  (`ExprParser::Level`, RAII) **avant** de récurser : la 257e est refusée sans descendre plus bas.
  Les opérateurs binaires, construits par itération, sont bornés par la profondeur du nœud, à la
  position de l'opérateur ; l'élément `each` de liste aussi. Faute du noyau : `ExprFault::Kind::Limit`,
  rendue en `limite` par le chargeur et en `TempleGrammarError` (même texte) par le txt.
- **I-1, blocs** (`Parser::Block`) : compteur des blocs d'étapes ouverts, refus à l'accolade du 257e.
- **I-1, chaînes d'appels** (`Checker::Visit`) : `Visit` récursait sur les chaînes de symboles [V,
  lecture]. Il porte maintenant le rang du symbole dans la chaîne courante et calcule la hauteur de
  chaque symbole fini ; une chaîne de plus de 256 symboles est refusée au site d'appel qui la fait
  dépasser, que la chaîne soit parcourue (rang) ou rejointe par un symbole déjà fini (rang +
  hauteur). Le parcours ne descend jamais au-delà du 256e symbole. `Multiplicity`, qui remonte les
  chaînes d'appelants, est appelé après `Visit` : sa récursion est bornée par la même longueur.
- **Parcours bornés par construction** : `ExprNames`, `GenreOf`, `Evaluator::Eval` et la destruction
  des `shared_ptr<Expr>` suivent l'arbre (≤ 256 niveaux) ; `StepsNames`, `StepGenres`, `Sites`,
  `Bindings`, `CollectAnchors` et la destruction des `Step` suivent les blocs (≤ 256) [V, lecture].
- **m-1** : `Checker::ExprNames`, cas `Each` : `IsReservedWord` → `syntaxe` (C-29).
- **m-2** : branche `(` de `ExprParser::Primary` : le nœud rendu prend ligne et colonne de `(`
  (C-30). Dans le txt, toutes les colonnes valent 0 et une instruction tient sur une ligne : la ligne
  d'une faute n'y change pas [V, lecture de `Tokenize` du txt].
- **m-3** : le `Parser` calcule, par jeton, la `(` ou le `[` le plus interne encore ouvert ; une
  faute de `syntaxe` (du parser ou du noyau des expressions) lue sur une ligne postérieure à cette
  ouverture cite sa ligne (C-28). La conversion des `ExprFault` passe dans `Parser::Run`, où le curseur
  donne le jeton fautif.
- **m-4** : `TokenizeGrammar` saute `EF BB BF` en tête (C-26). **m-5** : `NOMBRE` non fini refusé
  (C-27). **m-6** : en-têtes réécrits. **m-7** : Dt-13.
- **Tests** : 15 nouveaux dans `test/tu_cgarchi_shape_grammar_language.cpp` (67 au total), dont un
  test du txt (la borne vaut aussi pour lui, C-25).

#### 4.7.3 Mesures (MSVC Release, `build/windows-perso`, 2026-12-12)

Chaque exécution a attendu au moins 2 100 Mio libres (valeurs relevées de 2 108 à 2 813 Mio) ; un
seul processus de test à la fois.

- **Documents (R1-a).** Relevé de référence fait **avant** toute modification, sur le binaire
  d'alors (`TU.exe` jugé à jour par MSBuild, copié, sha256 `2f92ce56…`) : 157 fichiers. Relevé sur le
  binaire final : **157 / 157 égaux à l'octet** par `cmp` (M 50, K 90, R 17) [M]. Comparateur vu
  rouge : deux octets altérés sur une copie (`R_03.txt`, `M_017_6_1_aucune.json`) donnent 2 écarts [M].
- **Suites ciblées (R1-b).** `TEST_cgarchi_shape_grammar_language` 67 / 67 (52 anciens, 15
  nouveaux), `TEST_cgarchi_temple_grammar` 14 / 14, `TEST_cgarchi_temple_grammar_reference` 12 / 12
  (2 désactivés) [M].
- **Rouge avant vert (R1-c).** Trois builds neutralisés (script hors dépôt, un remplacement contrôlé
  par occurrence unique ; restauration par copie, contrôlée par sha256), chaque nouveau test lancé
  **seul** :
  - **A**, chaque correctif retiré en entier (`kMaxDepth = 1 << 30`, contrôles m-1, m-2, m-3, m-4,
    m-5 retirés) : **14 / 15 rouges**. Les 12 tests à attentes rouges sur l'attente visée
    (« accepte » au lieu de `limite`, colonne 10 au lieu de 9, motif sans « ouverte l. 4 »,
    `lexique|1` sur la marque d'ordre, « accepte » sur `1e999`…). Les deux tests de pile **plantent**
    (code 0xC00000FD, lu par PowerShell). Nuance : sous A, les **500 parenthèses sont admises sans
    plantage** ; le plantage vient de la somme de 3 000 termes ou des 5 000 unaires (non séparés). Le
    15e, `the_deepest_admitted_grammar_loads`, reste vert : test d'admission, aucune neutralisation
    d'un refus ne peut le rougir.
  - **B**, un mécanisme de I-1 à la fois, les autres en place (niveaux ouverts `Level` sans effet ;
    profondeur des nœuds binaires non vérifiée ; blocs non bornés ; hauteur d'un symbole déjà
    parcouru ignorée ; parcours de `Visit` non arrêté au 257e symbole) : les 7 tests de limite visés
    rougissent (position 3|9 au lieu de la 257e ouverture ; « accepte » pour la somme, les blocs, la
    chaîne rejointe par un symbole fini, le txt) ; les deux tests de pile plantent (0xC00000FD).
  - **C**, décalage d'un (`kMaxDepth = 255`) : 9 / 10 tests de limite rouges, **dont**
    `the_deepest_admitted_grammar_loads` et chaque assertion « 256 admis » ; reste vert
    `deep_expressions_…`, qui n'attend que catégorie et ligne.

  Puis binaire final : 15 / 15 verts. Assertions de garde, incapables de rougir par construction
  (elles fixent ce qui ne change pas) : `for min in` refusé ; marque d'ordre hors de la tête
  refusée ; motif sans ajout quand l'ouverture est sur la ligne de la faute.
- **Pile (R1-d).** Test **temporaire** (retiré, fichier de test restauré, sha256 contrôlé) : la
  charge s'exécute dans un fil créé par `CreateThread` avec une pile **réservée** de N Kio ;
  succès ou débordement par processus. Binaire mesuré : sources finales sauf `SetDepth` encore
  exposé dans l'en-tête (rendu interne ensuite, sans changement d'opération) [M] :

  | Charge | Pile minimale |
  |---|---|
  | `.grammar` : 256 blocs imbriqués, expression de 256 parenthèses au plus profond | **> 768 et ≤ 832 Kio** |
  | txt : `let` de 256 parenthèses | > 448 et ≤ 480 Kio |
  | `.grammar` : chaîne de 256 symboles | > 64 et ≤ 96 Kio |

  Soit environ 1,8 Kio de pile par niveau de parenthèses (≈ 9 fonctions d'analyse par niveau)
  [E, 460 Kio / 256]. La pile par défaut d'un exécutable MSVC est 1 Mio : le pire cas admis passe
  dans le fil principal de `TU` [M], **avec une marge d'environ 1,2** seulement. Debug (cadres plus
  grands) et GCC ne sont pas mesurés ; un fil à pile plus petite que 832 Kio qui chargerait ce pire
  cas déborderait [M pour MSVC Release].
- **Builds.** Aucun avertissement du compilateur sur les sources touchées, ni pour `TU` ni pour
  `cgarchi-cli` (Release) [M, `-v:minimal`, `grep warning`] ; un seul avertissement dans le build
  neutralisé B (paramètre inutilisé, effet de la neutralisation).
- **Suite complète (R1-e).** `TU.exe` final dans `test/test-run` : **3 660 tests de 277 suites,
  3 648 verts, 0 échec**, 12 sautés (`ImportScad`, OpenSCAD absent), 29 désactivés, 444 s (mémoire
  libre au lancement : 2 156 Mio) [M]. Recoupement avec T1 : 3 645 + 15 nouveaux = 3 660.

#### 4.7.4 Prédictions contre mesures

| # | Prédiction (§4.7.1) | Résultat | Écart | Cause |
|---|---|---|---|---|
| R1-a | 157 / 157 documents égaux | 157 / 157 ; comparateur vu rouge | aucun | — |
| R1-b | 14 + 12 + 52 verts | 14, 12, 52 (+ 15 nouveaux) verts | aucun | — |
| R1-c | nouveaux tests rouges sans leur correctif ; les trois scénarios de la revue plantent | 14 / 15 rouges sous A (le 15e, d'admission, rouge sous C) ; plantage 0xC00000FD sous A et B | les **500 parenthèses ne plantent pas** sous A (la revue l'annonçait) | 1 (affirmation de la revue reprise sans mesure ; la taille des cadres a pu changer avec le correctif) |
| R1-d | pire cas admis dans 1 Mio avec une marge ≥ 4 | passe, marge ≈ 1,2 (768 à 832 Kio) | **marge 3 à 4 fois plus faible** | 1 (taille des cadres supposée, non mesurée avant la prédiction) |
| R1-e | `cgarchi-cli` compile ; `TU` sans échec | compile sans avertissement ; 3 660 tests, 0 échec | aucun | — |

#### 4.7.5 Point ouvert

- **PO-11 (I-1, marge de pile) — tranché le 2026-12-12 (U-7) : option (b), borne abaissée à 64**
  (spécification [A-2], C-25 ; remesure au §5). Le constat d'origine : la borne de 256 décidée tient en
  MSVC Release dans la pile par défaut, avec 20 % de marge seulement (§4.7.3). Options : (a) garder
  256 et exiger des hôtes une pile d'au moins 1 Mio, Debug à mesurer ; (b) abaisser la borne (64 :
  environ 210 Kio pour le pire cas [E, proportionnalité]), ce qui reste loin des grammaires réelles
  (2 parenthèses imbriquées au plus dans le txt) ; (c) réduire la pile par niveau de l'analyseur
  partagé (analyse par précédence, un ou deux cadres par niveau au lieu de neuf), à mesurer sur la
  parité du txt. Dette Dt-12.

## 5. Lot T2 (ouvert le 2026-12-12)

### 5.0 Étape 0 : décisions de l'utilisateur (U-7 du plan)

| Point | Décision | Inscrit |
|---|---|---|
| PO-11 | Option (b) : `kMaxDepth` = **64** (expressions, celles du txt comprises ; blocs d'étapes ; chaînes d'appels de symboles). Tests de borne à 64 admis, 65 refusé, chacun vu rouge avec la borne à 63 et à 65 ; pile minimale du pire cas admis remesurée par la méthode du §4.7.3 ; les 157 documents du txt égaux à l'octet au relevé fait **avant** toute modification, arrêt sinon | spécification [A-2] ; C-25 ; plan U-7 ; Dt-12 réduite |
| PO-6 | T2 **commence** par le registre des déclarations des bibliothèques : une déclaration C++ par bibliothèque, lue par le chargeur, qui vérifie bibliothèque inconnue, terminal absent, arité, argument absent ou inconnu, unité attendue (E9), champ d'ancre, genre rendu par un terminal ; un test vu rouge par contrôle. Registre générique dans le noyau, sans en-tête de domaine ; déclarations de domaine hors du noyau ; en T2, bibliothèque de test dans les tests | plan U-7 et critères de T2 ; Dt-9 (levée à la livraison) |
| Reste | Le reste de T2 tel que le plan le définit (§8, T2) | — |

### 5.1 Prédictions, écrites avant tout build

| # | Prédiction | Instrument prévu | Fondement |
|---|---|---|---|
| T2-a | Les **157** documents du txt (M 50, K 90, R 17) égaux à l'octet entre le binaire d'avant T2 et celui d'après (borne à 64 comprise) | `DISABLED_write_the_derived_documents` sur `TU_before_t2.exe` (relevé fait **avant** toute compilation) puis sur le nouveau `TU.exe`, `cmp` fichier à fichier, comparateur vu rouge sur un octet altéré | [E], confiance haute : la profondeur d'expression des grammaires du corpus est faible (quelques niveaux) ; les membres ajoutés à `Evaluator` sont vides pour le txt |
| T2-b | Tests existants verts : `TEST_cgarchi_temple_grammar.*` (14), référence T0 (12), tests du langage adaptés (registre passé au chargeur, attentes de borne réécrites à 64) | `TU --gtest_filter` | [E] |
| T2-c | Chaque contrôle du registre (bibliothèque inconnue, terminal absent, arité, genre positionnel, clé inconnue, requis absent, unité attendue E9, champ d'ancre, sorte du terminal) a au moins un test **rouge** quand le contrôle est neutralisé, vert sinon | mutation scriptée, un contrôle à la fois, reconstruction, restauration vérifiée par sha256 | [E] ; risque nommé : deux contrôles qui se recouvrent (bibliothèque inconnue et terminal absent) |
| T2-d | Les tests de borne (expression, unaires, binaires, `if`, appels, série, blocs, chaîne, profondeur d'évaluation des fonctions let, txt) sont **rouges** avec `kMaxDepth` à 63 et à 65 | deux builds neutralisés | [E] : attentes écrites en chiffres |
| T2-e | Pile minimale du pire cas admis (64 blocs, expression de 64 parenthèses au plus profond), MSVC Release : **≤ 256 Kio**, soit une marge **≥ 4** dans la pile par défaut de 1 Mio ; txt (`let` de 64 parenthèses) ≤ 160 Kio | fil `CreateThread` à pile réservée N Kio, un processus par taille, test temporaire retiré ensuite | [E] : mesure à 256 de 768 à 832 Kio, quasi linéaire en profondeur ; divisée par 4, plus un socle fixe |
| T2-f | La grammaire jouet (socle, 3 × 4 boîtes, toit) égale **à l'octet** à l'assemblage écrit à la main ; l'échange de deux symboles et un décalage d'un ulp float sont vus par le comparateur | test du noyau | [E] : règle du puits `float(double(v) + T)`, composition en double depuis l'identité exacte |
| T2-g | Instanciation et dérivation de la grammaire jouet en **< 1 ms** (plan) ; prévu de l'ordre de 50 µs | instrument `DISABLED_time_the_toy_grammar` | [E] : 14 pièces, quelques centaines d'évaluations |
| T2-h | Aucun en-tête de domaine dans `shape_grammar_core*` : 0 ligne au grep du critère, 1 sur une copie altérée | grep | Q8 |
| T2-i | Les catégories `parametre-inconnu/type/domaine`, `contrainte`, `evaluation`, `ancre-absente`, `ancre-dupliquee` (dérivation), `limite` (itérations, exécutions, faces, sommets), `primitive` (refus, pièce non triangulée) sont levées avec sujet et ligne attendus ; chacune vue rouge, contrôle neutralisé | tests du noyau ; mutations | [E] |
| T2-j | Exemples E1 à E13 : comportements de dérivation de la spécification §10 tenus (E4 : z = 0.100000001490116119384765625 ; E4b : `ancre-absente` sans pièce ; E10 : x = 1 + 0.1 en double) ; E9 refusé au chargement | tests du noyau et du langage | spécification §10 |
| T2-k | La dérivation la plus profonde admise (64 symboles en chaîne, 63 boucles imbriquées chacun) se dérive sans épuiser la pile | test du noyau | dérivation itérative (C-35) |
| T2-l | `cgarchi-cli` compile ; suite `TU` complète sans échec ; compilation sans nouvel avertissement | build ; `TU.exe` complet | [E] |

### 5.2 Ce qui a été fait

- **Registre des bibliothèques** (`shape_grammar_core_library.{h,cpp}`, générique) : `LibraryDeclaration`
  et `TerminalDeclaration` (C-32), `LibraryRegistry::Add` qui refuse une déclaration incohérente
  (C-42). Le genre (`Genre`) y est déplacé depuis `shape_grammar_core_language.h`. Repère
  (`Frame` : translation double, marque identité, charge opaque `std::any`), `Compose` (§8.1),
  sorte de forme `Shape = std::variant<Volume>`.
- **Chargeur** : `LoadGrammar (texte, source, registre)` (C-43). Contrôles du registre, catégories
  et positions de C-33 : bibliothèque inconnue (phase en-tête), terminal absent, sorte du terminal,
  arité, genre positionnel, clé inconnue, unité attendue (E9), argument requis absent, champ d'ancre
  lu sur chaque site de liaison. Profondeur d'évaluation des fonctions `let` bornée (C-34).
- **Borne à 64** (U-7) : `kMaxDepth = 64` ; spécification [A-2], C-25, tests réécrits en chiffres.
- **Instanciation** (`Instantiate`) : paramètres inconnus, type, domaine, `let` et `require` dans
  l'ordre du texte (C-41).
- **Dérivation** (`Derive`) itérative (C-35) : pile explicite de corps, boucles `for` et `each` ;
  première alternative dont la garde est vraie ; placements composés (§8.1) ; liaison des ancres
  (C-44) ; limites O-7 (C-39) ; refus des primitives (C-40). `Evaluator` reçoit trois membres
  (`globals`, `call`, `unbound`), vides pour le txt.
- **Puits maillage** (`MeshSink`) : chaque sommet `float(double(v) + T)`, un seul arrondi (règle de
  `Accumulator::Append`), faces décalées, une `MeshPart` par pièce (terminal, étiquette opaque).
- **Tests** : bibliothèques de test `boites` et `essais` (`test/tu_cgarchi_shape_grammar_libraries.h`) ;
  `test/tu_cgarchi_shape_grammar_core.cpp` (25 tests activés et 1 instrument de temps désactivé) ;
  13 tests ajoutés au test du langage (contrôles du registre, profondeur d'évaluation, registre au `Add`),
  qui passe de 67 à 80 tests.

### 5.3 Mesures (MSVC Release, `build/windows-perso`, 2026-12-12 et 13)

- **Documents du txt** [M] : relevé de référence fait par le binaire d'avant T2 (copie de `TU.exe`
  du 2026-12-12 22:18, sha256 `a9b5f480…`, plus récent que toute source non `.md`), **avant**
  toute compilation de T2 ; binaire final : **157 / 157 égaux à l'octet** (M 50, K 90, R 17) ;
  comparateur `cmp` vu rouge sur un octet altéré (156 égaux, 1 différent).
- **Suites** [M] : `TEST_cgarchi_shape_grammar_language.*` 80, `TEST_cgarchi_shape_grammar_core.*` 25,
  `TEST_cgarchi_temple_grammar.*` 14, `TEST_cgarchi_temple_grammar_reference.*` 12 : **131 / 131**
  verts dès le premier build, sans retouche d'attente. Deux avertissements C4456 (variable masquée)
  au premier build, corrigés.
- **Bornes** [M] : `kMaxDepth` à 63, 11 tests rouges (dont la dérivation la plus profonde) ; à 65,
  10 tests rouges ; chaque test de borne est rouge dans l'un des deux builds au moins.
  `the_evaluation_depth_is_checked_in_rules` reste vert à 63 (il ne vise que l'application du
  contrôle dans une règle, la valeur étant tenue par le test voisin) et rouge à 65.
- **Contrôles du registre** [M] : 11 mutations, une par build, chacune restaurée et contrôlée par
  sha256 ; chaque test visé rouge : bibliothèque inconnue, terminal absent (rouge **par violation
  d'accès** : sans le contrôle, le chargeur déréférence un terminal nul), arité (rouge par violation
  d'accès sur l'appel à un argument de moins, par « accepte » sur l'appel à un argument de trop),
  genre positionnel, clé inconnue, unité (E9), requis, champ d'ancre, sorte pièces, sorte suite
  (chacune rouge sur sa propre assertion), profondeur d'évaluation (2 tests).
- **Contrôles de la dérivation** [M] : 19 mutations, chacune rouge sur son test : `ancre-absente`
  (2 tests), `ancre-dupliquee`, limite `for`, limite `each`, exécutions, faces, sommets, `primitive`
  sur terminal de pièces et sur terminal de suite, face non triangulaire, compte non entier, série,
  polygone, borne de `for` non entière, paramètre inconnu, type de paramètre, `require` ; puits
  avec addition en float (jouet rouge, E10 resté vert) ; composition sans le cas identité (zéro
  négatif rouge ; E1, E4, E10 restés verts, 0 + t = t).
- **Variante** [M] : `Shape = std::variant<Volume, Translation>` : seule erreur de compilation, le
  `static_assert` du test (C2338 « une seule sorte en T2 »).
- **Pile** [M] : test temporaire (fil `CreateThread` à pile **réservée** de N Kio, un processus par
  taille, dichotomie au pas de 8 Kio entre 8 et 1 024 Kio ; fichier retiré, CMake reconfiguré,
  reconstruit) ; chargement **et** dérivation :

  | Charge | Pile minimale |
  |---|---|
  | `.grammar` : 64 blocs imbriqués, expression de 64 parenthèses au plus profond | **> 192 et ≤ 200 Kio** |
  | `.grammar` : 64 blocs, 32 `-` sous 32 parenthèses | > 128 et ≤ 136 Kio |
  | `.grammar` : 64 fonctions `let` en chaîne, appelées dans un argument | > 64 et ≤ 72 Kio |
  | `.grammar` : chaîne de 64 symboles | ≤ 8 Kio demandés (sous le minimum effectif d'une réservation Windows : non significatif) |
  | txt : `let` de 64 parenthèses | > 128 et ≤ 136 Kio |

  Pire cas admis : **marge ≈ 5,1** dans la pile par défaut de 1 Mio (contre ≈ 1,2 à 256). Debug et
  GCC non mesurés.
- **Détecteur de domaine** [M] : `grep -nE '#include.*(classical_|gothic_)' src/cgarchi/shape_grammar_core*`
  = 0 ligne ; 1 sur une copie altérée. Le noyau inclut `mesh.h` (cgmesh), qui n'est pas un en-tête
  de domaine.
- **`cgarchi-cli`** [M] : compile en Release sans erreur ni avertissement.
- **Non exécuté** : la suite `TU` complète, l'instrument `DISABLED_time_the_toy_grammar` et la
  réexécution des suites ciblées sur le binaire final (reconstruit après le retrait du test de pile,
  sources inchangées depuis l'exécution verte). Les trois commandes ont été arrêtées par le système,
  faute de mémoire libre (moins de 1 600 Mio, tenus par des processus étrangers à la session) ;
  elles sont à relancer.

### 5.4 Prédictions contre mesures

| # | Prédiction | Mesure | Écart | Erreurs de calibrage |
|---|---|---|---|---|
| T2-a | 157 / 157 documents égaux | 157 / 157 [M] | aucun | — |
| T2-b | Tests existants verts | 14 + 12 + 67 tests existants du langage (attentes adaptées), verts [M] | aucun | — |
| T2-c | Chaque contrôle du registre rouge, neutralisé | 11 / 11 [M] ; deux rouges par violation d'accès (terminal absent, arité) | rouge par plantage, et non par une attente fausse | 1 : le contrôle neutralisé laisse un déréférencement nul, ce que la prédiction n'avait pas envisagé |
| T2-d | Tests de borne rouges à 63 et à 65 | 11 rouges à 63, 10 à 65 ; chacun rouge au moins une fois [M] | un test (« checked in rules ») rouge à 65 seulement | 0 |
| T2-e | Pile ≤ 256 Kio, marge ≥ 4 ; txt ≤ 160 Kio | 192-200 Kio, marge ≈ 5,1 ; txt 128-136 Kio [M] | dans la prédiction | 0 |
| T2-f | Jouet égal à l'octet ; échange et ulp vus | égal ; échange et ulp vus ; puits en float vu [M] | aucun | — |
| T2-g | < 1 ms, de l'ordre de 50 µs | **non mesuré** (exécution arrêtée, faute de mémoire) | — | — |
| T2-h | grep 0, 1 sur copie altérée | 0 ; 1 [M] | aucun | — |
| T2-i | Catégories de dérivation levées et vues rouges | 19 / 19 [M] | aucun | — |
| T2-j | E1-E13 conformes | E1, E2, E3, E4, E4b, E7b, E8, E10, E11, E13 en dérivation ; E9 au chargement [M] | aucun | — |
| T2-k | Dérivation la plus profonde sans épuiser la pile | verte ; rouge à 63 (refus au chargement) [M] | aucun | — |
| T2-l | `cgarchi-cli` compile ; `TU` sans échec ; sans nouvel avertissement | `cgarchi-cli` compile sans avertissement [M] ; 2 C4456 au premier build, corrigés ; **`TU` complet non exécuté** | — | — |

Les 131 tests ciblés sont **verts au premier build**, sans retouche d'attente : c'est pourquoi chaque
contrôle a été neutralisé un par un (§5.3), un vert d'emblée ne prouvant rien seul.

### 5.5 Amendement proposé à la spécification

**A-3 (approuvé par l'utilisateur le 2026-12-13, décision U-8 ; inscrit à la spécification §7, §9)** — §7 : ajouter aux limites du chargement « la profondeur d'évaluation,
fonctions `let` développées (un appel compte un niveau au-dessus de ses arguments et de son corps),
est au plus 64 ; au-delà, `limite` ». C'est la règle que le chargeur applique (C-34) ; sans elle, une
chaîne de fonctions `let` épuise la pile à l'évaluation. C-34 a désormais sa source ; Dt-14 levée.

### 5.6 Points ouverts pour T3

- **Contexte de dérivation de la bibliothèque du temple** : les terminaux du temple ont besoin de
  valeurs partagées (module, dimensions de la cella) ; la déclaration ne porte aujourd'hui que des
  arguments de l'appel. À trancher avant d'écrire les déclarations de domaine (Dt-15).
- **Exceptions d'une implémentation** : seule `std::invalid_argument` devient `primitive` (C-40) ;
  à confirmer pour les primitives du temple, qui lèvent aussi d'autres types.
- **Forme des arguments nommés non déclarée** (C-32) : une forme inattendue n'est refusée qu'à
  l'exécution (`primitive`), non au chargement (Dt-16).
- **PO-2** (readme), **PO-7** : inchangés, toujours ouverts.
- **Relances** : suite `TU` complète, instrument de temps du jouet, suites ciblées sur le binaire
  final (§5.3).

### 5.7 Correctifs de la revue de T2 (2026-12-13)

Décisions de l'utilisateur du 2026-12-13 sur la revue de T2 (U-9 du plan). Chaque constat a été
vérifié par le relecteur ; chacun est reproduit ici par un test vu rouge avant d'être corrigé.

| Réf. | Constat de la revue | Décision | Inscrit |
|---|---|---|---|
| H-1 | Une fonction `let` à paramètres écrite **après** la règle ou la garde qui l'appelle fait lever `std::out_of_range` (`m_functionDepth.at`, `EvaluationDepth`) au chargement ; la spécification (§4) autorise cet ordre | Première passe sur toutes les fonctions `let` (ordre du texte), puis seconde passe de vérification | C-45 |
| H-2 | Boucle `for` : `current += 1.0` stagne au-delà de 2⁵³ (boucle infinie sous une garde fausse) ; le compte d'itérations est calculé en `double` | Borne de valeur absolue > 2⁵³ refusée en `evaluation` ; compte réellement borné | C-46 |
| H-3 | Élément `each` de liste (`Evaluator::Numbers`, partagé avec le txt) : même stagnation, avec croissance mémoire | Idem, txt compris (`TempleGrammarError`) | C-46 |
| M-1 | Translation composée non finie acceptée (`Compose`) ; sommet hors de la plage `float` converti (comportement indéfini) | Amendement A-4 : `evaluation` avant la conversion | C-47 ; spécification [A-4] |
| M-2 | `m_limits.faces - m_sink.FaceCount ()` en `size_t` repasse par zéro si le puits contient déjà plus de faces que la limite | Limites relatives à ce que la dérivation ajoute | C-48, C-39 amendée |
| M-3 | Aucun budget global : `for i in 1..100000 : for j in 1..100000 : B`, `B` sous garde fausse, tourne 10¹⁰ fois | Amendement A-5 : 10⁷ développements par dérivation, `limite` au-delà ; C-35 nuancée | C-49, C-35 amendée ; spécification [A-5] |
| L-1 | `DerivationLimits` non validées (`3 * faces` peut déborder ; indices 32 bits) | `std::invalid_argument` | C-50 |
| L-2 | `Derive` déréférence un registre nul | `std::invalid_argument` | C-51 |
| L-3 | Chemins `logic_error` sans test ; `<cstdio>` manquant ; `ADD_FAILURE ()` manquant dans un `try` ; libellé « un ulp float » de l'instrument du jouet | Tests et retouches | — |

#### 5.7.1 Prédictions, écrites avant tout build

Relevé de référence fait **avant** toute modification : `TU.exe` jugé à jour par MSBuild sur les
sources d'origine (aucune édition du lien), copié en `TU_before_review.exe` (sha256 `63292c56…`),
instrument `DISABLED_write_the_derived_documents` : 157 fichiers [M].

| # | Prédiction | Instrument prévu | Fondement |
|---|---|---|---|
| R2-a | Les **157** documents du txt (M 50, K 90, R 17) égaux à l'octet au relevé d'avant | instrument sur le binaire final, `cmp` fichier à fichier ; comparateur vu rouge sur un octet altéré | [E], confiance haute : les bornes des listes du txt sont des entiers ≤ 24 (`each i in 0 .. colonnes - 1`, `flanc - 1`) ; la valeur `a + k` est celle que donnaient les additions successives, exactes sous 2⁵³ |
| R2-b | Suites existantes vertes sans retouche d'attente : langage (80), noyau (25), `TEST_cgarchi_temple_grammar` (14), référence (12) | `TU --gtest_filter` | [E] ; risque nommé : un test existant qui préremplit un puits (aucun repéré à la lecture [V]) |
| R2-c | Chaque nouveau test **rouge** sur le build rouge (tests ajoutés, champ `developments` déclaré sans effet, aucun correctif), puis vert. Modes prévus : H-1 exception `std::out_of_range` non attrapée ; `for` au-delà de 2⁵³ : **ne termine pas** (tué par le chien de garde, au temps) ; élément de liste au-delà, une valeur : admis ; élément de liste à 2⁵³ : **croissance mémoire** (tué au seuil de mémoire), txt compris ; M-1 : admis ; M-2 : le jouet dérivé deux fois est admis, le puits prérempli sous la limite est refusé ; M-3 : ne termine pas (tué au temps) ; décompte des développements : admis ; L-1 : admis ; L-2 : violation d'accès | build rouge ; chaque test lancé **seul** sous un chien de garde (temps, mémoire privée) | lecture du code d'origine [V] |
| R2-d | Les tests des fautes de bibliothèque (L-3) sont **verts** sur le build rouge (ils visent du code existant) et **rouges** contrôle neutralisé | builds neutralisés | [V], lecture |
| R2-e | Chaque mécanisme d'un correctif à plusieurs mécanismes est vu rouge seul : borne ±2⁵³ neutralisée (compte entier gardé) ; compte entier neutralisé (borne gardée) ; passe des fonctions neutralisée | builds neutralisés, restauration contrôlée par sha256 | — |
| R2-f | Le test M-3 sous la limite par défaut (10⁷) se termine en **2 à 10 s** (MSVC Release) | temps gtest | [E], confiance basse : 5 × 10⁶ itérations internes (une itération et un appel de symbole chacune), de l'ordre de 1 µs chacune (copie d'une portée, garde évaluée) |
| R2-g | Grammaire jouet : instanciation et dérivation en **< 1 ms**, de l'ordre de 50 µs (T2-g) ; le budget ne change pas ce temps de façon mesurable | `DISABLED_time_the_toy_grammar`, binaire final | [E] : un compteur incrémenté par développement |
| R2-h | Noyau sans en-tête de domaine (grep = 0, vu rouge) ; `cgarchi-cli` compile ; compilation sans nouvel avertissement | grep ; build | [E] |
| R2-i | Suite `TU` complète sans échec ; 3 698 tests d'avant (3 660 de la revue de T1 + 38 de T2) plus les nouveaux | `TU.exe` complet | [E] ; lève Dt-19 si exécutée |

Avant le premier build, une attente du test M-3 a été réécrite : `for i in … : for j in … : B` n'est
pas admis par l'EBNF (le corps d'un `for` est un appel ou un bloc, §3) ; le test place la boucle
interne dans un bloc.

#### 5.7.2 Ce qui a été fait

- **H-1** (`shape_grammar_core_language.cpp`, `EvaluationDepths`) : première passe sur toutes les
  fonctions `let` de `head` (ordre du texte), qui retient leur profondeur ; seconde passe, dans
  l'ordre des lignes, sur les `let` sans paramètre, les `require`, les gardes et les étapes (C-45).
- **H-2 / H-3** : `kMaxLoopBound` = 2⁵³ (`shape_grammar_core_expr.h`). `Evaluator::Numbers`
  (partagé avec le txt) et `RunFor` refusent une borne de valeur absolue > 2⁵³ en `evaluation`,
  après le contrôle d'entier ; le compte d'itérations et la variable de boucle sont des entiers
  64 bits (`ForLoop::current`, `last`), la valeur rendue est `double (i)`, exacte (C-46).
- **M-1** (A-4) : `Place` refuse une translation composée non finie, au `@` ; `Emit` refuse une
  pièce dont un sommet `double(v) + T` sort de ±`FLT_MAX` (`FirstVertexBeyondFloat`), au nom du
  terminal ; `MeshSink::Append` refuse la même pièce par `std::out_of_range`, avant toute écriture
  (C-47).
- **M-2** : `Deriver` mémorise faces et sommets du puits à sa construction ; `Emit` compare ce que
  la dérivation a ajouté. Garde de capacité 32 bits du total, dans `Emit` (`limite`) et dans
  `Append` (`std::length_error`) (C-48, non testée : Dt-21).
- **M-3** (A-5) : `DerivationLimits::developments` = 10⁷ ; `CountDevelopments` à l'axiome, à chaque
  appel de symbole, à chaque itération de `for` et élément de `each`, et pour chaque liste d'argument
  nommé (C-49).
- **L-1** : `Derive` refuse `faces` > ⌊(2³² − 1) / 3⌋ (C-50). **L-2** : `Derive` refuse une grammaire
  sans registre (C-51).
- **L-3** : quatre terminaux de test (`essais.muet`, `essais.muette`, `essais.intrus`,
  `essais.oublieux`) et un test des quatre fautes de bibliothèque ; `<cstdio>` (et les autres
  inclusions utilisées) dans `tu_cgarchi_shape_grammar_core.cpp` ; `ADD_FAILURE ()` dans le `try` de
  `a_refusal_of_a_primitive_keeps_its_motive` ; libellé de l'instrument du jouet.
- **Tests** : 13 nouveaux dans le test du noyau (25 → 38), 3 dans le test du langage (80 → 83), dont
  deux du txt ; un test existant complété (valeur par défaut de `developments`).

#### 5.7.3 Mesures (MSVC Release, `build/windows-perso`, 2026-12-13)

Chaque exécution a attendu au moins 2 100 Mio libres (valeurs relevées de 2 209 à 2 926 Mio) ; un
seul processus de test à la fois. Les tests qui peuvent ne pas terminer sont lancés **seuls** sous
un chien de garde (script PowerShell hors dépôt : arrêt au-delà de 30 s ou de 400 Mio de mémoire
privée).

- **Documents du txt (R2-a)** [M] : relevé de référence par `TU_before_review.exe` (sha256
  `63292c56…`, `TU.exe` jugé à jour par MSBuild sur les sources d'origine, aucune édition de lien),
  **avant** toute modification : 157 fichiers. Binaire final (sha256 `db1e84f7…`) : **157 / 157
  égaux à l'octet** par `cmp` (M 50, K 90, R 17). Comparateur vu rouge : un octet altéré dans
  `M_017_6_1_aucune.json` donne 156 égaux, 1 différent.
- **Build rouge (R2-c)** [M] : tests ajoutés, champ `developments` déclaré sans effet, aucun
  correctif ; chaque nouveau test lancé seul :

  | Test | Constat | Résultat sur le build rouge |
  |---|---|---|
  | `a_let_function_written_after_its_caller_derives` (noyau), `a_let_function_written_after_the_rule_that_calls_it_loads` (langage) | H-1 | rouges : exception « invalid map<K, T> key » (`std::out_of_range` de `map::at`) |
  | `a_for_bound_beyond_two_to_the_53_is_refused_without_looping` | H-2 | rouge (`limite||5|7` au lieu de `evaluation||5|16`), puis **tué au temps** (30 s, 33 Mio) : boucle infinie |
  | `a_for_bound_at_two_to_the_53_is_admitted_with_exact_values` | H-2 | rouge : `limite||5` (10⁶ exécutions atteintes, la variable stagne à 2⁵³) |
  | `a_list_bound_beyond_…`, `a_list_bound_at_…` (noyau), `the_txt_interpreter_refuses_…`, `the_txt_interpreter_admits_…` (txt) | H-3 | **tués à la mémoire** (≈ 550 Mio en 1,5 à 2 s) ; avant, la valeur unique au-delà est admise (`derive`, document txt rendu) |
  | `a_non_finite_composed_translation_is_refused` | M-1 | rouge : `derive`, une pièce émise |
  | `a_vertex_beyond_the_float_range_is_refused_before_conversion` | M-1 | rouge : `derive`, 8 sommets convertis |
  | `the_face_and_vertex_limits_count_what_the_derivation_adds` | M-2 | rouge : le jouet redérivé sous 100 faces est admis (336 faces) ; le puits prérempli de 36 faces est refusé sous 40 (`limite||6`) |
  | `the_developments_of_a_derivation_are_bounded` | M-3 | **tué au temps** (30 s) |
  | `what_counts_as_a_development` | M-3 | rouge : `derive` aux quatre limites basses |
  | `invalid_derivation_limits_are_refused` | L-1 | rouge : `aucune` exception (deux assertions) |
  | `derive_refuses_a_grammar_without_registry` | L-2 | rouge : violation d'accès (0xC0000005) |
  | `library_faults_are_logic_errors` | L-3 | **vert**, comme prévu (code existant) |

- **Builds neutralisés (R2-d, R2-e)** [M] : mutation par un script (remplacement à occurrence unique
  contrôlée, hors dépôt), build, sources corrigées restaurées par copie et contrôlées par sha256 avant
  toute exécution, tests lancés seuls sous chien de garde :
  - **A**, borne ±2⁵³ retirée (compte entier gardé) et contrôle `float` retiré de `Emit` (garde du
    puits gardée) : les trois tests « au-delà » rouges sans boucle ni croissance (`derive` ; le txt
    rend son document ; l'élément 2⁵³ .. 2⁵³ + 4 donne 5 valeurs exactes, « serie : 5 valeurs pour 3
    mots ») ; le test des sommets rouge (l'`std::out_of_range` du puits s'échappe de la dérivation) ;
    les deux tests « à 2⁵³ » restent verts.
  - **B**, itération en `double` (`x += 1.0`, borne gardée) et les quatre fautes de bibliothèque
    retirées : `for` à 2⁵³ rouge (`limite||5`) ; listes à 2⁵³, noyau et txt, **tuées à la mémoire** ;
    `library_faults_are_logic_errors` rouge sur ses quatre assertions (« bad function call » deux
    fois, `aucune` deux fois) ; le `for` au-delà reste vert (la borne suffit à empêcher la boucle).
  - **C**, 2⁵³ exclu (`>=`) et profondeur d'évaluation en une seule passe : les trois tests « à 2⁵³ »
    rouges (`evaluation`), les deux tests H-1 rouges (« invalid map<K, T> key »).
- **Instrument corrigé.** Sur le premier build corrigé, `the_txt_interpreter_admits_a_list_bound_at_two_to_the_53`
  était rouge par son instrument : nlohmann écrit `9.00719925474099e+15`, pas `9007199254740990` ; le
  test relit désormais les valeurs par une lecture JSON. Il est rouge sous B (mémoire) et C.
- **Suites ciblées, binaire final (R2-b)** [M] : `TEST_cgarchi_shape_grammar_language` 83 / 83,
  `TEST_cgarchi_shape_grammar_core` 38 / 38 (1 désactivé), `TEST_cgarchi_temple_grammar` 14 / 14,
  `TEST_cgarchi_temple_grammar_reference` 12 / 12 (2 désactivés). Aucune attente existante retouchée.
- **Temps (R2-f, R2-g)** [M] : `the_developments_of_a_derivation_are_bounded` 1 978 ms (suite du
  noyau : 2 086 ms). Jouet, `DISABLED_time_the_toy_grammar`, 3 exécutions : binaire final 28,4, 27,8,
  27,4 µs (médiane **27,8 µs**) ; binaire d'avant la revue 50,0, 27,1, 27,2 µs (médiane 27,2 µs ; la
  première exécution, isolée, n'est pas retenue par la médiane) ; chargement 152 à 162 µs.
- **Builds (R2-h)** [M] : aucun avertissement du compilateur (`-v:minimal`, filtre `warning C`) pour
  `TU`, ni pour `cgarchi-cli`, qui compile.
- **Détecteur de domaine (R2-h)** [M] : `grep -nE '#include.*(classical_|gothic_)'
  src/cgarchi/shape_grammar_core*` = 0 ligne ; 1 sur une copie de `shape_grammar_core.h` où
  `classical_monument.h` est ajouté.
- **Instrument du jouet (L-3)** [M, `struct` de Python] : `0,37 × (1 + 2⁻²³)` élève `float(cote)` de
  **1 ulp** ; les sommets translatés diffèrent de 0 ou 1 ulp. Le facteur 1 + 2⁻²³ (C-6) décale en
  général de 1 à 2 ulps selon la mantisse ; le libellé le dit désormais.
- **Commentaire faux corrigé** : `classical_temple_grammar.h` citait « kMaxDepth (256) », borne
  abaissée à 64 par U-7 ; il cite désormais `kMaxDepth` et `kMaxLoopBound`, sans chiffre recopié.

#### 5.7.4 Prédictions contre mesures

| # | Prédiction (§5.7.1) | Mesure | Écart | Cause |
|---|---|---|---|---|
| R2-a | 157 / 157 documents égaux | 157 / 157 ; comparateur vu rouge [M] | aucun | — |
| R2-b | Suites existantes vertes sans retouche | 80 + 25 + 14 + 12 tests existants verts, aucune attente retouchée (un test existant complété d'une assertion) [M] | aucun | — |
| R2-c | Nouveaux tests rouges sur le build rouge, modes prévus | 15 rouges ou tués, chacun dans le mode prévu ; `library_faults_are_logic_errors` vert comme prévu [M] | aucun sur le build rouge ; sur le premier build corrigé, un test vert attendu était rouge par son instrument (format des nombres de nlohmann) | 2 |
| R2-d | Tests L-3 verts sur le build rouge, rouges neutralisés | vert ; rouge sous B sur les quatre assertions [M] | aucun | — |
| R2-e | Chaque mécanisme vu rouge seul | A, B, C : chaque test visé rouge ; les assertions de garde restent vertes là où elles le doivent [M] | aucun | — |
| R2-f | Test M-3 en 2 à 10 s | 1,98 s [M] | sous la borne basse | 6 (coût par développement surestimé : ≈ 0,2 µs mesuré contre 1 µs supposé) |
| R2-g | Jouet < 1 ms, ≈ 50 µs ; budget sans effet mesurable | 27,8 µs (médiane), contre 27,2 µs avant la revue [M] | 28 µs au lieu de 50 ; +2 % entre médianes de 3 exécutions, dans le bruit | 6 |
| R2-h | grep 0, vu rouge ; `cgarchi-cli` compile ; sans avertissement | 0 ; 1 sur copie altérée ; compile ; aucun avertissement [M] | aucun | — |
| R2-i | `TU` complet sans échec | `TU.exe` (sha256 `db1e84f7…`) dans `test/test-run` : **3 714 tests de 278 suites, 3 702 verts, 0 échec**, 12 sautés (`ImportScad`, OpenSCAD absent), 30 désactivés, 420 s (mémoire libre au lancement ≥ 2 100 Mio) [M] ; 3 698 + 16 nouveaux = 3 714. Ce binaire précède la seule correction du commentaire de `classical_temple_grammar.h` ; sur le binaire final (sha256 `d4a038ce…`), suites ciblées 83 + 38 + 14 + 12 vertes et 157 / 157 documents égaux [M], mais la relance de la suite complète a été **arrêtée par le système, mémoire critique**, et n'a pas été relancée | suite complète non rejouée sur le binaire final, qui ne diffère que d'un commentaire | 3 |

**Dt-19 levée** : suite `TU` complète exécutée (ci-dessus) ; instrument du jouet mesuré (§5.7.3) ;
suites ciblées rejouées sur le binaire final.

#### 5.7.5 Non vérifié

- **ci-linux** (GCC) : rien n'a été joué sous GCC (U-1) ; statut à rapporter par l'utilisateur.
- **Garde de capacité 32 bits du puits** (C-48) : non testée (Dt-21).
- **Coût des expressions** : les fonctions `let` ne comptent pas dans le budget ; travail exponentiel
  possible **[H]** (Dt-20). Levé par l'amendement A-6 (§5.8).
- **Debug et ASan** : non exécutés.

### 5.8 Amendements A-6 et A-7 (2026-12-13)

Décision U-10 du plan. **A-6** (Dt-20) : chaque appel de fonction `let` évalué compte dans le travail
borné. **A-7** (Dt-22) : la règle des bornes de boucle au-delà de 2⁵³ (C-46) est inscrite au §5 de la
spécification. Spécification [A-6] (§6, §7, §9, §11, §12 [O-10]) et [A-7] (§5, §9, §11) ; registre
C-52, C-53, C-46 et C-49 amendées.

**Choix pour l'instanciation** (laissé au `developer` par U-10) : budget **distinct**, 10⁷ appels,
argument facultatif `InstantiationLimits` de `Instantiate` (C-53, [O-10]). Raison : `Instantiate` et
`Derive` sont deux appels publics, une instance se dérive plusieurs fois et `Instantiate` ne reçoit
pas les limites de dérivation ; un compteur commun devrait voyager dans l'instance.

**Lecture préalable** [V] :

- Le txt n'a pas de fonction `let` à paramètres : `let nom = expr` (`classical_temple_grammar.cpp`,
  analyse du `let`) ; ses expressions sont analysées avec la syntaxe par défaut
  (`builtinCallsOnly = true`), qui refuse tout appel autre que `min`, `max`, `floor`, `round`,
  `sqrt` ; son `Evaluator` ne fixe pas le crochet `call`. Un appel de fonction `let` ne passe que par
  `Evaluator::call`, fixé par `Functions::Equip` (`shape_grammar_core.cpp`) : le compte se place dans
  `Functions::Call`, **sans toucher à l'évaluateur partagé**.
- Le chargeur n'évalue aucune expression (aucun `Evaluator` dans `shape_grammar_core_language.cpp` ;
  seules les bornes et défauts de paramètres sont lus, par `SignedNumber`).
- Coût réel de la chaîne de Dt-20 : avec la profondeur d'évaluation de A-3 (un appel compte un niveau
  au-dessus de son corps, l'addition un autre), `let fk(x) = f(k-1)(x) + f(k-1)(x)` a la profondeur
  2k ; `f31(1)` est à 63, admis, `f32(1)` à 65, refusé au chargement. La chaîne la plus longue admise
  coûte donc 2³² − 1 ≈ 4,3 × 10⁹ appels, et non 2⁶³ comme l'estimait Dt-20 (cause 1) ; à 0,2 à 0,5 µs
  par appel [E], de 15 à 35 min.

**Relevé de référence** fait **avant** toute modification : `TU.exe` jugé à jour par MSBuild sur les
sources d'origine (horodatage inchangé, aucune édition de lien), sha256 `d4a038ce…` (le binaire final
du §5.7), copié en `TU_before_a6.exe` ; instrument `DISABLED_write_the_derived_documents` : 157
fichiers (M 50, K 90, R 17) [M].

#### 5.8.1 Prédictions, écrites avant tout build

| # | Prédiction | Instrument prévu | Fondement |
|---|---|---|---|
| A6-a | Les **157** documents du txt égaux à l'octet au relevé d'avant | instrument sur le binaire final, `cmp` fichier à fichier ; comparateur vu rouge sur un octet altéré | [E], confiance haute : ni l'évaluateur partagé ni le txt ne sont modifiés |
| A6-b | Suites existantes vertes sans retouche d'attente : langage (83), noyau (38), `TEST_cgarchi_temple_grammar` (14), référence (12) | `TU --gtest_filter` | [E] : aucun test existant ne dérive sous une limite de développements serrée avec des fonctions `let` [V, lecture de `what_counts_as_a_development`] |
| A6-c | Quatre nouveaux tests du noyau, **rouges** sur le build neutralisé (tests et API ajoutés, compteur reçu par `Functions` mais jamais appelé) : les deux chaînes exponentielles (dérivation, instanciation) **ne terminent pas** (tuées au temps, 30 s, mémoire stable) ; les deux tests de comptes exacts rouges par `derive` là où `limite` est attendu | build neutralisé ; chaque test lancé **seul** sous chien de garde (30 s, 400 Mio de mémoire privée) | [E] : 2³² appels sans budget |
| A6-d | Sur le build corrigé, chaque chaîne exponentielle refusée en `limite` en **1 à 5 s** (MSVC Release), à la position que donne un modèle indépendant du test (parcours préfixe des appels, compte avant les arguments) | temps gtest | [E], confiance moyenne-basse : 10⁷ appels de 0,1 à 0,5 µs (un `Evaluator` construit par appel, une insertion dans sa table, deux `std::function` copiées) ; la boucle de M-3 coûtait ≈ 0,2 µs par développement [M, §5.7.3] |
| A6-e | Tests de comptes exacts en moins de 10 ms chacun | temps gtest | [E] |
| A6-f | Noyau sans en-tête de domaine (grep = 0, vu rouge) ; `cgarchi-cli` compile ; aucun avertissement nouveau | grep ; build `-v:minimal`, filtre `warning C` | [E] |
| A6-g | Suite `TU` complète sans échec : 3 714 + 4 = 3 718 tests, si la mémoire le permet | `TU.exe` complet | [E] |
| A7-a | Le texte de A-7 (§5, §9, §11) correspond au code (`Evaluator::Numbers`, `RunFor`) et aux tests de C-46, sans changement de code | lecture contradictoire, table de correspondance | [V] à faire après rédaction |

#### 5.8.2 Ce qui a été fait

- **A-6** (`shape_grammar_core.{h,cpp}`) : `Functions` reçoit un compteur (`Functions::Counter`),
  appelé en tête de `Functions::Call`, avant l'évaluation des arguments ; les appels imbriqués y
  passent aussi, le corps étant évalué avec le crochet `call` de l'appelant. À la dérivation, le
  compteur est `CountDevelopments` à la position de l'appel (C-52) ; à l'instanciation, un compteur
  local à `Instantiate`, borné par le nouvel argument facultatif `InstantiationLimits` (10⁷ par
  défaut), lève `limite` au-delà (C-53). L'évaluateur partagé avec le txt
  (`shape_grammar_core_expr.{h,cpp}`) et l'interprète txt ne sont **pas** modifiés. Commentaires de
  contrat de `shape_grammar_core.h` (instanciation, `DerivationLimits`) mis à jour.
- **A-7** : aucun changement de code ; texte au §5 (paragraphe « Bornes au plus 2⁵³ »), §9 (ligne
  `evaluation`), §11 de la spécification.
- **Tests** : 4 nouveaux dans le test du noyau (38 → 42) : `a_doubling_chain_of_let_functions_is_refused_at_derivation`
  (avec le refus au chargement de `f32(1)`, qui établit que `f31` est la chaîne maximale),
  `a_doubling_chain_of_let_functions_is_refused_at_instantiation`, `each_let_function_call_counts_one_development`
  (argument, garde fausse, placement, fonctions intégrées ; à la limite et une unité en dessous),
  `let_function_calls_at_instantiation_have_their_own_budget` (`let` et `require` ; à la limite et
  une unité en dessous ; budget de dérivation non entamé ; valeur par défaut). La position attendue
  dans les chaînes est calculée par un modèle du test (parcours préfixe des appels, compte avant les
  arguments), non relevée sur le code.

#### 5.8.3 Mesures (MSVC Release, `build/windows-perso`, 2026-12-13)

Chaque exécution a attendu au moins 2 100 Mio libres (valeurs relevées de 2 449 à 2 597 Mio) ; un
seul processus de test à la fois. Chien de garde hors dépôt (script PowerShell : arrêt au-delà de
30 s ou de 400 Mio de mémoire privée), chaque nouveau test lancé seul.

- **Documents du txt (A6-a)** [M] : relevé d'avant par `TU_before_a6.exe` (sha256 `d4a038ce…`) ;
  binaire final (sha256 `d563b8f2…`) : **157 / 157 égaux à l'octet** par `cmp` (M 50, K 90, R 17).
  Comparateur vu rouge : un octet altéré dans `M_017_6_1_aucune.json` (octet 101) est vu différent.
- **Build neutralisé (A6-c)** [M] : tests et API ajoutés, `m_count (e);` retiré de
  `Functions::Call` (remplacement à occurrence unique contrôlée), source corrigée restaurée par copie
  et contrôlée par sha256 (`c4a6c457…`) avant le build suivant :

  | Test | Résultat neutralisé | Résultat final |
  |---|---|---|
  | `a_doubling_chain_…_at_derivation` | **tué au temps** (30 s, 36 Mio stables) | vert, 1 873 ms |
  | `a_doubling_chain_…_at_instantiation` | **tué au temps** (30 s, 37 Mio stables) | vert, 1 811 ms |
  | `each_let_function_call_counts_one_development` | rouge : `derive` aux 5 limites basses (`limite||5|19`, `5|12`, `7|25`, `8|5`, `7|22` attendus) ; les cas « à la limite » verts | vert, < 1 ms |
  | `let_function_calls_at_instantiation_have_their_own_budget` | rouge : `derive` aux 3 limites basses (`limite||8|9`, `6|19`, `7|9` attendus) | vert, < 1 ms |

- **Chaque mécanisme seul (A6-c)** [M] : **B**, garde du compteur d'instanciation neutralisée
  (`false &&`) : les deux tests d'instanciation rouges (3 assertions ; chaîne tuée au temps), les deux
  de dérivation verts (chaîne en 1 874 ms). **C**, compteur de dérivation neutralisé
  (`(void) call;`) : les deux tests de dérivation rouges (5 assertions ; chaîne tuée au temps), les
  deux d'instanciation verts (chaîne en 1 694 ms). Restauration contrôlée par sha256 après chacun.
- **Suites ciblées, binaire final (A6-b)** [M] : `TEST_cgarchi_shape_grammar_language` 83 / 83,
  `TEST_cgarchi_shape_grammar_core` 42 / 42 (1 désactivé), `TEST_cgarchi_temple_grammar` 14 / 14,
  `TEST_cgarchi_temple_grammar_reference` 12 / 12 (2 désactivés). Aucune attente existante retouchée.
- **Builds (A6-f)** [M] : aucun avertissement du compilateur (`-v:minimal`, filtre `warning C`) pour
  `TU` (neutralisé, mutants, final) ni pour `cgarchi-cli`, qui compile.
- **Détecteur de domaine (A6-f)** [M] : `grep -nE '#include.*(classical_|gothic_)'
  src/cgarchi/shape_grammar_core*` = 0 ligne ; sur une copie de `shape_grammar_core.h` où
  `classical_monument.h` est ajouté, la ligne ajoutée est trouvée.
- **Correspondance de A-7 (A7-a)** [V, lecture contradictoire du texte du §5 contre le code et les
  tests de C-46] :

  | Phrase du §5 [A-7] | Code | Test |
  |---|---|---|
  | valeur absolue strictement > 2⁵³ : `evaluation` ; ±2⁵³ admis | `kMaxLoopBound` = 9007199254740992.0 (`shape_grammar_core_expr.h`) ; `std::fabs (x) > kMaxLoopBound` dans `Evaluator::Numbers` et `RunFor` | `a_for_bound_beyond_…`, `a_for_bound_at_…`, `a_list_bound_beyond_…`, `a_list_bound_at_…` (noyau) |
  | chaque entier de `a` à `b` exactement | compte et variable en `std::int64_t`, valeur `double (i)` | valeurs 2⁵³ − 2 … 2⁵³ et −2⁵³ … −2⁵³ + 2 exactes (`for`, liste, txt) |
  | ordre : entières, puis bornes (la première, puis la seconde), puis nombre de valeurs | `RunFor` : `from` entier, `to` entier, `from` borné, `to` borné, puis `limite` ; `Numbers` : les deux entières, les deux bornées (un seul contrôle, une seule position), puis 100 001 valeurs | positions 5\|16 (`from`) et 5\|36 (`to`) du `for` |
  | `for` : `limite` au-delà de 100 000 itérations | `last - first >= iterations` (100 000) | `a_loop_is_bounded_at_one_hundred_thousand_iterations` |
  | liste : `evaluation` au-delà de 100 001 valeurs | `last - first > 100000` | **aucun** (Dt-23) |
  | position : borne fautive (`for`), mot `each` (liste) | `PositionOf (*s.from)`, `PositionOf (*s.to)` ; `FailEval (*e)` sur le nœud `Each` | 5\|16, 5\|36 ; 7\|24 |
  | txt : `TempleGrammarError`, motif « each : borne hors de [-2^53, 2^53] » | `ExprFault` converti par l'interprète txt, motif conservé | `the_txt_interpreter_refuses_…` (« grammaire, l. 9 : each : borne hors de [-2^53, 2^53] »), `the_txt_interpreter_admits_…` |

  Aucun écart entre le texte et le code ; un plafond (100 001 valeurs) sans test.
- **Suite `TU` complète (A6-g)** [M] : binaire final (sha256 `d563b8f2…`), `test/test-run`, mémoire
  libre au lancement 2 502 Mio (descendue à 1 194 Mio pendant l'exécution) : **3 718 tests de 278
  suites, 3 706 verts, 0 échec**, 12 sautés (`ImportScad`, OpenSCAD absent), 30 désactivés, 418 s ;
  3 714 + 4 nouveaux = 3 718.

#### 5.8.4 Prédictions contre mesures

| # | Prédiction (§5.8.1) | Mesure | Écart | Cause |
|---|---|---|---|---|
| A6-a | 157 / 157 documents égaux | 157 / 157 ; comparateur vu rouge [M] | aucun | — |
| A6-b | Suites existantes vertes sans retouche | 83 + 38 + 14 + 12 tests existants verts, aucune attente retouchée [M] | aucun | — |
| A6-c | Nouveaux tests rouges neutralisés : chaînes tuées au temps, comptes exacts rouges par `derive` | ainsi, chacun dans le mode prévu ; chaque mécanisme (instanciation, dérivation) vu rouge seul [M] | aucun | — |
| A6-d | Chaînes refusées en 1 à 5 s | 1,87 s (dérivation), 1,81 s (instanciation) [M] ; ≈ 0,18 µs par appel | dans la fourchette, près de la borne basse | — |
| A6-e | Comptes exacts < 10 ms | < 1 ms chacun (gtest : 0 ms) [M] | aucun | — |
| A6-f | grep 0, vu rouge ; `cgarchi-cli` compile ; sans avertissement | 0 ; ligne ajoutée trouvée sur la copie ; compile ; aucun avertissement [M] | aucun | — |
| A6-g | `TU` complet sans échec, 3 718 tests | 3 718, 0 échec [M] | aucun | — |
| A7-a | Texte de A-7 conforme au code et aux tests | conforme ; un plafond (100 001 valeurs d'un élément de liste) sans test [V] | test manquant, inscrit à Dt-23 | — |
| (lecture) | Dt-20 : chaîne de l'ordre de 2⁶³ appels | 2³² − 1 pour la chaîne maximale admise, `f32` refusée au chargement [V, M] | estimation de la revue de T2 corrigée | 1 |

**Dt-20 et Dt-22 levées** (`debt_cgarchi.md` §9.3) ; **Dt-23** ouverte (§9.4).

#### 5.8.5 Non vérifié

- **ci-linux** (GCC) : rien n'a été joué sous GCC (U-1) ; statut à rapporter par l'utilisateur.
- **Debug et ASan** : non exécutés.
- **Plafond de 100 001 valeurs** d'un élément `each` de liste : écrit au §5 d'après le code, sans
  test (Dt-23).
- **[O-10]** : choix soumis à la relecture de l'utilisateur.

## 6. Lot T3 (ouvert le 2026-12-13)

### 6.0 Étape 0 : décisions de l'utilisateur (U-11 du plan)

Inscrites avant tout code : plan (U-11, T3, pseudocode du §5 : liaison de `sommet` sur le
constructeur des colonnes, hors de la boucle), spécification ([A-8], [A-9], O-10 approuvé, E14),
étude (renumérotation A-7 → A-8, A-8 → A-9), registre (C-54 à C-66), dette (Dt-15, Dt-16, Dt-23,
Dt-24 et suivantes). Le périmètre est celui du plan : les `let` de PO-7 (étape 6 de l'étude §8)
appartiennent à T4 (« tous les `let` du txt »).

Relevés d'avant, pris avant toute modification : 157 documents du txt (M 50, K 90, R 17) par
`DISABLED_write_the_derived_documents` sur `TU_before_t3.exe` (sha256 `d563b8f2…`, binaire du §5.8) ;
GLB d'opus (`opus.cli/Release`) : Héphaïsteion `6d494195…` (49 539 128 octets), extérieur
`693bfeb8…`, Parthénon `12891bd6…` (85 058 792), extérieur `e26a5802…`, Arès `036a7bff…` (3 656),
égaux aux références de T0.

### 6.1 Prédictions, écrites avant tout build

| # | Prédiction | Instrument |
|---|---|---|
| 1 | 157 / 157 documents du txt inchangés | relevé avant / après, `cmp` |
| 2 | Chaque contrôle nouveau du noyau ([A-8], [A-9], `Add`, dérivation) rouge une fois neutralisé, puis vert | mutation scriptée, restauration sous sha256 |
| 3 | F-data 140 / 140 cas admis ; rouge sur une clé altérée d'1 ulp `float` | comparateur champ à champ |
| 4 | 7 familles sur 7 égales à l'octet au premier essai (plan T3) ; risque principal [E] : `BuildOrnamentMesh` et son tampon neuf par appel (présumé sans effet sur le bit [H]) | tests de famille |
| 5 | GLB d'opus inchangés (5 empreintes) après l'extraction de `krepisCourse` et l'exposition des validations | sha256 avant / après, MSVC Release |
| 6 | Durée d'une construction par la voie `.grammar` du même ordre que la voie txt (± 50 %) à c = 12 | instrument de temps, MSVC Release |
| 7 | R-1 [E] : `PlaceFrieze` de l'ordre de 10 µs, `PlaceOrnaments` de l'ordre de 100 µs, `BuildGreekDoricColumnMesh` de l'ordre de 1 ms, à c = 12 | instrument de temps, médiane |
| 8 | Noyau sans en-tête de domaine : 0, et 1 sur une copie altérée | grep |
| 9 | `cgarchi-cli` compile ; suites ciblées et `TU` complet sans échec | build ; `TU.exe` |

### 6.2 Ce qui a été fait

- **Noyau [A-8]** (`shape_grammar_core_library.{h,cpp}`, `shape_grammar_core_language.cpp`,
  `shape_grammar_core.cpp`) : `Genre::Object`, `PositionalParameter` (genre et type),
  `ObjectParameter`, `TerminalDeclaration::object`, `PositionalValue::object`, `PieceOutput::Object` ;
  contrôles de `Add` (C-54), du chargeur (C-56 : site divergent, nom nu sans objet, argument objet
  non nom d'ancre ou d'un autre type, objet sous `==`), de la dérivation (`ancre-absente` d'un objet,
  fautes de bibliothèque C-55). Le contrôle propre de l'objet vide a été retiré avant livraison : il
  était incapable d'échouer, celui de l'objet non rendu le couvrant (C-55).
- **Noyau [A-9]** : `NamedParameter::forms` (défaut `{expression}`), `Admits`, refus au chargement.
  Bibliothèques de test : `boites.boite.cote` admet les quatre formes (les contrôles suivants restent
  atteignables), `essais.piece` déclare ses formes, nouvelle bibliothèque `objets` (E14).
- **Domaine, sans changement de calcul** : `BuildKrepisCourseMesh` extrait de `BuildKrepisMesh`
  (`classical_krepis.{h,cpp}`) ; `detail::LayoutTempleColumns`, `detail::RequireOneColumnTop`,
  `detail::RequireCellaInTemple` exposés dans `classical_temple_detail.h`, appelés par
  `LayoutWithColumns` et `LayoutCellaInTemple` (même ordre d'opérations ; la branche du raffinement
  recalcule localement `xs`, `ys`, `en`, `ec` par les mêmes expressions). Aucun calcul déplacé hors
  de sa fonction : aucune exposition nouvelle à la contraction FMA [V par lecture].
- **Bibliothèque `temple`** (`shape_grammar_temple.{h,cpp}`) : 20 terminaux (C-60), adaptateur
  `TempleMonumentBlock` (C-62), objets immuables, validations croisées (C-61).
- **Tests** : `tu_cgarchi_shape_grammar_objects.cpp` (22 tests, [A-8], [A-9], E14),
  `tu_cgarchi_shape_grammar_temple.cpp` (19 tests et un instrument `DISABLED_`).
- **R-2 levée [V]** : `BuildPedimentPieces` est déterministe et sans état entre pièces ;
  `rakingCornice` et `roofPocket` la recalculent (C-65). Pas d'arrêt : aucune contradiction.

### 6.3 Mesures (MSVC Release, `build/windows-perso`, 2026-12-13)

- **157 / 157** documents du txt égaux à l'octet au relevé d'avant (M 50, K 90, R 17), `cmp` [M].
- **Neutralisations** : 28 contrôles neutralisés un par un, 28 / 28 rouges (17 du noyau, K1 à K17 ;
  11 de la bibliothèque, L1 à L11), fichier restauré et sha256 vérifié après chacun, build final
  vert [M]. Deux rouges par exception ou plantage (L1 : refus d'un autre terminal ; L10 : charge
  nulle déréférencée).
- **F-data** : 140 / 140 cas admis égaux champ à champ (125 scalaires, 2 suites, 1 polygone,
  drapeaux) [M] ; preuve rouge permanente sur 6 clés altérées d'1 ulp `float` (une différence, la
  clé altérée, chacune).
- **Familles** : 7 / 7 égales à l'octet au premier essai (krépis, colonnes, anneau, ornements,
  fronton, cella, colonnes de porche) [M] ; chacune différente sous une clé altérée d'1 ulp `float`
  (preuve rouge permanente). Observé en plus : le puits entier égal à `BuildTempleMesh` (sommets,
  faces, nombre de parties) pour le cas par défaut [M].
- **GLB d'opus** (rebâti) : 5 empreintes inchangées, Héphaïsteion `6d494195…` et extérieur
  `693bfeb8…`, Parthénon `12891bd6…` et extérieur `e26a5802…`, Arès `036a7bff…` [M].
- **R-1, c = 12** (médianes) : `PlaceFrieze` 8,6 µs, `PlaceOrnaments` 43,1 µs,
  `BuildGreekDoricColumnMesh` 2 258 µs ; voie txt (dérivation et `BuildMonumentMesh`) 60,3 ms,
  `BuildTempleMesh` 61,0 ms, voie `.grammar` (instanciation et dérivation) 67,6 ms, chargement
  compris 67,8 ms [M].
- **Détecteur de domaine** : 0 inclusion `classical_` / `gothic_` dans `shape_grammar_core*`, 1 sur
  une copie altérée [M].
- **Suites** : `TEST_cgarchi_shape_grammar_*` 166 tests verts ; `cgarchi-cli` et `opus` compilent ;
  `TU` complet : 3 759 tests, 3 747 réussis, 12 ignorés (SKIPPED, préexistants : import SCAD), 0 échec, 420 s, sur le binaire final (sha256 `8a634c6b…`) [M].

### 6.4 Prédictions contre mesures

| # | Prédiction | Mesure | Écart | Cause |
|---|---|---|---|---|
| 1 | 157 / 157 | 157 / 157 | aucun | — |
| 2 | chaque contrôle rouge neutralisé | 28 / 28 | un contrôle (objet vide) retiré avant la campagne, incapable d'échouer | redondance avec « objet non rendu » |
| 3 | F-data 140 / 140, rouge sur 1 ulp | 140 / 140, rouge | instrument : deux altérations d'abord mal choisies (premier demi-canal, refusé par la conversion ; `u[0] = 0` du polygone, refusé par le fronton), remplacées par l'élément médian et par `rakingHeights` | instrument |
| 4 | 7 / 7 au premier essai | 7 / 7 | instrument : deux clés d'altération sans effet sur leur famille (`architraveHeight` n'entre pas dans la section de l'anneau ; `rakingProjection` n'est pas lue par `MonumentPedimentSettings`), remplacées par `friezeHeight` et `tympanumFace` avant d'être déclarées vertes | instrument |
| 5 | GLB inchangés | 5 / 5 | aucun | — |
| 6 | `.grammar` ± 50 % de la voie txt | + 12 % | aucun | — |
| 7 | 10 µs, 100 µs, 1 ms | 8,6 µs, 43 µs, 2,3 ms | ordre de grandeur tenu ; le tour coûte 2 fois plus | estimation [E] |
| 8 | détecteur 0 / 1 | 0 / 1 | aucun | — |
| 9 | `cgarchi-cli`, suites, `TU` | voir §6.3 | — | — |

**Conséquence de R-1** : la piste B pure (recalcul par appel) coûterait, à c = 12, environ
70 × 2,3 ms = 160 ms pour les seules colonnes, contre 4,5 ms avec l'objet : la mémoïsation par
l'objet (Q-7) est justifiée par la mesure. La frise et les ornements recalculés à chaque élément
coûteraient 564 × ≈ 50 µs ≈ 28 ms, du même ordre que la construction entière.

### 6.5 Ce qui n'a pas été vérifié

- **ci-linux** (GCC, contraction FMA) : rien n'est joué sous GCC (U-1). Aucun calcul déplacé : les
  pièces appellent les primitives de `BuildTempleMesh` ; les translations des tests sont des
  littéraux `%.17g` et ne sont pas calculées par l'évaluateur.
- Les familles sur un autre cas que le cas par défaut (le plan T3 ne demande que celui-là) ; F-data
  couvre les 140 cas, pas les pièces.
- Le refus de deux hauteurs de colonne en `float` (EN10) dans `columns` : inatteignable par les clés
  (une seule clé `height` pour les deux tours) ; repris tel quel de `LayoutWithColumns`, non vu rouge.
- Debug et ASan non exécutés.

### 6.6 Points ouverts pour T4

- Les `let` de PO-7 (étude §8, étape 6) et les axes du péristyle en `let` et boucles (B-2, R-FMA).
- Dt-26 : axes de `controls` non posés par l'adaptateur (O-6).
- La grammaire du temple : les tests de T3 engendrent leur texte depuis le document ; T4 écrit
  `grammar_doric_temple.grammar`.

### 6.7 Correctifs de la revue de T3 (2026-12-13)

Décision U-12 du plan. Constats : MEDIUM-1 (refus « cella hors de l'anneau » jamais atteint par la
grammaire), MEDIUM-2 (motif des refus non comparé), LOW-a (commentaires déplacés), LOW-b (objets à
preuves d'adresse copiables), LOW-c (tests de typage manquants), LOW-d (travail répété, à mesurer
sans l'optimiser). Limites de périmètre à inscrire en dette sans correction.

**Relevé de référence** fait **avant** toute modification : `TU.exe` du §6.3 (sha256 `8a634c6b…`,
plus récent que toutes les sources touchées), copié en `TU_before_t3r.exe` ; instrument
`DISABLED_write_the_derived_documents` : 157 fichiers (M 50, K 90, R 17) [M]. Sources touchées
copiées hors du dépôt avec leur sha256 (`classical_temple.cpp` `da7ebfbd…`,
`shape_grammar_temple.cpp` `7627f0f8…`, `shape_grammar_core_language.cpp` `813c24be…`,
`tu_cgarchi_shape_grammar_temple.cpp` `a2b14c19…`, `tu_cgarchi_shape_grammar_objects.cpp`
`99148194…`).

**Lecture préalable** [V] :

- `detail::RequireCellaInTemple` (`classical_temple.cpp`) contrôle, dans l'ordre : (1) contact du
  toichobate avec une colonne placée (boîte de demi-côté `overall`) ; (2) avec un entablement, face
  intérieure de l'anneau (`RingInnerOf` : `halfWidth − innerFace`, `halfDepth − innerFace`) ; (3)
  dessus de l'anneau. Motifs : « place le toichobate au contact d'une colonne du peristyle », « sort
  de la face interieure de l'anneau de l'entablement », « depasse le dessus de l'entablement ».
- `LayoutGreekCella` refuse avant lui `p.wt > stylobate.halfWidth` (« sort le toichobate du dessus
  du stylobate », sujet `toichobateOverhang`) : c'est ce qui refusait `longWallSpan = 12`.
- Cas par défaut (document txt, 6 colonnes, module 0,5) : `wt` = `longWallSpan` / 2 +
  `longWallThickness` + `toichobateOverhang` = 2,966574 + 0,749 + 0,0965 = 3,812074 ; demi-largeur
  du stylobate 6,573 ; demi-largeur du péristyle aux axes 6,022 (2 × 2,272 + 3 × 2,5 = 12,044) ;
  `innerFace` 0,4975, face intérieure à 5,5245 ; demi-étendue `overall` des colonnes 0,551
  (`abacusHalfWidth`, plus grande que le fût cannelé) [E, calcul à la main sur les valeurs du
  document, non relevé dans le code].
- `CheckEntablature` admet `innerFace < min (halfWidth, halfDepth)` = 6,022.
- `GrammarError::what ()` = « `<source>`, l. `<ligne>` : `<motif>` », le motif d'une faute
  `primitive` étant le `what ()` d'origine (`shape_grammar_core.cpp`, `RunTerminal`) ;
  `BuildMonumentMesh` laisse remonter les exceptions de `LayoutTemple` telles quelles
  (`classical_monument.h`).
- `EntablatureObject::measured` et `PedimentObject::checked` gardent l'adresse de `settings`
  (`CheckedPediment`, `MeasuredEntablature`) : une copie ou un déplacement de l'objet laisserait la
  preuve désigner les réglages de l'original.

**Valeurs retenues pour MEDIUM-1** (calcul à la main, [E]) :

| Branche | Valeur | `LayoutGreekCella` | Contact | Face intérieure | Dessus |
|---|---|---|---|---|---|
| contact | `cella.toichobateOverhang = 2.3` | `wt` 6,015574 ≤ 6,573 : admis | colonnes de flanc : 6,022 − 0,551 = 5,471 < `wt`, plages en y qui se recouvrent : **refus** | (refuserait aussi : `wt` ≥ 5,5245) | — |
| face intérieure | `entablature.innerFace = 3` | inchangé : admis | 5,471 > 3,812 : admis | 6,022 − 3 = 3,022 < 3,812 : **refus** | — |
| dessus | `cella.wallTop = 20` (existant) | admis | admis | admis | **refus** |
| `LayoutGreekCella` | `cella.longWallSpan = 12` (existant) | `wt` 6,8455 > 6,573 : **refus** | — | — | — |

Le cas « contact » est aussi refusé par la face intérieure : une neutralisation de la branche du
contact le fait refuser **dans la même catégorie et le même sujet** (`primitive|temple.cellaPieces`)
avec un autre motif. C'est l'illustration de MEDIUM-2 : l'ancienne comparaison serait restée verte.

**Voisines d'angle** (MEDIUM-2 demande ce motif ; aucun test ne l'atteignait) : TE4 sur les rangées
exige un entraxe d'angle > `ec + en`, la règle des voisines > `2 en` (6 colonnes de façade) ; elle
n'est atteignable que si `ec < en`. Valeurs : `columns.lowerDiameter = 1.2` (fût cannelé
0,6 cos 9° ≈ 0,5926 > 0,551, donc `en` ≈ 0,5926, `ec` = 0,551), `peristyle.frontCornerSpacing` =
`peristyle.flankCornerSpacing` = 1.16 : rangées admises (1,16 > 1,1436), voisines refusées
(1,16 ≤ 1,1852) [E] ; risque [H] : un refus du profil de colonne (`lowerDiameter` au-delà de
l'abaque) avant TE4.

#### 6.7.1 Prédictions, écrites avant tout build

| # | Prédiction | Instrument prévu | Fondement |
|---|---|---|---|
| R-1 | 157 / 157 documents du txt égaux à l'octet au relevé d'avant | instrument sur le binaire final, `cmp` ; comparateur vu rouge sur un octet altéré | [E], confiance haute : ni l'évaluateur partagé ni l'interprète txt ne sont touchés |
| R-2 | Les quatre valeurs du tableau refusées au premier essai par le contrôle visé, et par la voie monument avec un message **identique** | test : motif de la grammaire contre `what ()` de `BuildMonumentMesh` | [E] calcul à la main ; [V] lecture de `BuildMonumentMesh` (même `LayoutCellaInTemple`) |
| R-3 | Chaque test de MEDIUM-1 rouge sur son build neutralisé : contact neutralisé → test du contact rouge **par le motif** (face intérieure), sur les deux voies ; face intérieure neutralisée → test de la face rouge (`derive`) ; dessus neutralisé → test du dessus rouge (`derive`) ; `TempleLayout` sans colonnes dans `DoCellaPieces` → test du contact rouge (motifs des deux voies différents) | quatre builds neutralisés, restauration sous sha256 | [E] |
| R-4 | Motifs : la sous-chaîne choisie pour chaque refus de `temple` correspond au premier essai, sauf risque [H] sur les voisines d'angle | tests | [V] lecture des messages ; [H] profil de colonne |
| R-5 | LOW-b : copie et déplacement supprimés ; `cgarchi`, `TU`, `cgarchi-cli`, `opus` compilent ; une copie rétablie fait échouer la compilation (`static_assert`) | build ; build neutralisé | [E] |
| R-6 | LOW-c : quatre tests (autre bibliothèque, argument `frame`, placement `@`, `if` en argument objet) verts, chacun rouge sur son contrôle neutralisé (`type != expected` ; `ExpectGenre` des arguments non objet ; repère `@` ; `e.kind != Name`) ; rouges par `derive`, `logic_error` ou autre motif | quatre builds neutralisés | [E] ; rouge par exception possible (`m_anchorTerminals.at` sur un `if`, repère non local à la dérivation) |
| R-7 | LOW-d, c = 12 : validations répétées de l'entablement = nombre de triglyphes, regulae et mutules (≈ 564) ; à 1 à 5 µs chacune [E], 0,5 à 3 ms ; `BuildPedimentPieces` appelé 3 fois au lieu d'une, surcoût 2 × (0,2 à 2 ms) [E] ; total < 10 % de la dérivation `.grammar` (67,6 ms au §6.3) | instrument `DISABLED_measure_unit_costs_at_twelve_columns` étendu : compteur `EntablatureValidations`, médianes | [E] |
| R-8 | `classical_temple.cpp` : diff limité aux commentaires (aucune ligne de code changée) ; GLB d'opus non rebâtis (règle d'arrêt : code monument non touché au-delà des commentaires) | comparaison des lignes hors commentaires avant / après | [V] à faire |
| R-9 | Noyau sans en-tête de domaine (grep 0, 1 sur copie altérée) ; suites `TEST_cgarchi_shape_grammar_*`, temple et monument vertes ; `TU` complet sans échec, si la mémoire le permet | grep ; `TU.exe` | [E] |

#### 6.7.2 Ce qui a été fait

- **MEDIUM-1** (`test/tu_cgarchi_shape_grammar_temple.cpp`) : le test « cella hors de l'anneau ou
  au-dessus » est remplacé par quatre tests, un par contrôle : `LayoutGreekCella`
  (`longWallSpan = 12`, renommé `cella_pieces_refuse_a_toichobate_off_the_stylobate`), contact avec
  une colonne (`toichobateOverhang = 2.3`), face intérieure de l'anneau (`innerFace = 3`), dessus
  (`wallTop = 20`). Chacun compare la voie `.grammar` à `BuildMonumentMesh` sur le document modifié
  (`RefusedOnBothPaths` : `primitive|<terminal>`, sous-chaîne du motif, message identique).
- **MEDIUM-2** : `Outcome` rend catégorie, sujet **et** motif ; `Refused` (assertion gtest) exige
  une sous-chaîne caractéristique. Tous les tests de refus de `temple` l'utilisent : TE4, TE3,
  voisines d'angle (test nouveau, `lowerDiameter = 1.2`, entraxes d'angle 1,16), fronton,
  `LayoutGreekCella`, contact, face intérieure, dessus, arguments des terminaux (8 cas), identité du
  péristyle, élément d'une autre cella. C-67.
- **LOW-a** (`classical_temple.cpp`) : deux blocs de commentaires replacés au-dessus de
  `LayoutCellaInTemple` et de `LayoutWithColumns` ; aucune ligne de code changée.
- **LOW-b** (`shape_grammar_temple.cpp`) : `EntablatureObject` et `PedimentObject` sans copie ni
  déplacement (constructeurs et affectations supprimés, constructeur par défaut et destructeur
  explicités, règle des cinq) ; deux `static_assert` (`<type_traits>`). C-68.
- **LOW-c** (`test/tu_cgarchi_shape_grammar_objects.cpp`) : `an_object_of_another_library_is_a_type_fault`
  (bibliothèque `autres`, copie d'`objets` sous un autre préfixe : `objets.pile` refuse le `socle`
  d'`autres`, `autres.pile` l'admet), `an_object_as_a_frame_argument_is_a_type_fault`,
  `an_object_as_a_placement_frame_is_refused` (Dt-33), `a_conditional_object_argument_is_a_type_fault` ;
  `Outcome` reçoit un registre facultatif.
- **LOW-d** : instrument `DISABLED_measure_unit_costs_at_twelve_columns` étendu (compteur
  `detail::EntablatureValidations`, médianes de `ValidateGreekEntablatureSettings` et de
  `detail::BuildPedimentPieces`, part du travail répété dans la dérivation) ; aucune optimisation.
- **Dettes** : Dt-28 à Dt-32 (`debt_cgarchi.md` §9.6).

#### 6.7.3 Mesures (MSVC Release, `build/windows-perso`, 2026-12-13)

Une exécution de test à la fois, lancée seulement avec au moins 2 100 Mio libres (valeurs relevées
au lancement : 2 114 à 2 664 Mio) ; répertoire de travail `build/windows-perso/test/test-run` pour
les vérifications finales.

- **Documents du txt (R-1)** [M] : relevé d'avant par `TU_before_t3r.exe` (`8a634c6b…`) ; binaire
  final (`6331281c…`) : **157 / 157 égaux à l'octet** (`cmp`, M 50, K 90, R 17) ; comparateur vu
  rouge (un octet altéré de `M_017_6_1_aucune.json` est vu différent).
- **Premier build** [M] : 15 / 15 tests `temple` verts au premier essai (quatre branches de la cella,
  voisines d'angle, motifs, messages identiques sur la voie monument) ; 33 / 34 `objects` : le test du
  placement `@ s` attendait `type`, la grammaire rend `nom-inconnu|s|10` (phase des noms,
  `shape_grammar_core_language.cpp`, repère ni local ni global visible), avant le contrôle de genre
  visé. Écart à C-56 et à [A-8] (§9) ; le chargeur n'est pas modifié (constat hors de U-12) : le test
  fixe le comportement actuel et l'écart est inscrit en **Dt-33**, à trancher par l'utilisateur.
- **Neutralisations** [M] : 11 builds, une mutation chacun (`mutate.sh` : occurrence unique
  contrôlée), suite ciblée lancée seule, source restaurée par copie et sha256 vérifié après chacun
  (`classical_temple.cpp` `b9dae6d7…`, `shape_grammar_temple.cpp` `44bccf7f…`,
  `shape_grammar_core_language.cpp` `813c24be…`) :

  | Id | Contrôle neutralisé | Test | Résultat neutralisé |
  |---|---|---|---|
  | MA | branche du contact (`RequireCellaInTemple`) | `…touching_a_column` | rouge **par le motif** : les deux voies rendent `primitive|temple.cellaPieces` « sort de la face interieure de l'anneau » — catégorie et sujet inchangés, l'ancienne comparaison restait verte |
  | MB | branche de la face intérieure | `…outside_the_inner_face_of_the_ring` | rouge : `derive` ; monument `construit` |
  | MC | branche du dessus | `…above_the_ring` | rouge : `derive` ; monument `construit` |
  | MD | `TempleLayout` sans colonnes dans `DoCellaPieces` | `…touching_a_column` | rouge : grammaire « face interieure », monument « contact » (messages différents) |
  | ME | `RequireCornerNeighboursSeparation` dans `LayoutTempleColumns` | `…corner_neighbours_too_close` | rouge : refus plus loin, `primitive|temple.entablature` (`mutules.width`) sur les deux voies |
  | K1 | `type != expected` (argument objet) | `an_object_of_another_library…` | rouge : `derive` |
  | K2 | repère `@` inconnu (phase des noms) | `an_object_as_a_placement_frame_is_refused` | rouge : `type|s|10` (le contrôle de genre prend le relais) |
  | K3 | `e.kind != Name` (argument objet) | `a_conditional_object_argument…` | rouge : `logic_error` (`m_anchorTerminals.at` sur un `if`) |
  | K4 | `ExpectGenre` des arguments positionnels non objet | `an_object_as_a_frame_argument…` | rouge : `logic_error` |
  | LB1 | copie d'`EntablatureObject` rétablie (`= default`) | compilation | échec : `static_assert` (C2338) |
  | LB2 | déplacement de `PedimentObject` rétabli (`= default`) | compilation | échec : `static_assert` (C2338) |

- **`classical_temple.cpp` (R-8)** [M] : lignes hors commentaires identiques avant / après (`diff`
  des fichiers privés de leurs lignes `//`) ; détecteur vu rouge sur une copie dont une ligne de code
  est altérée. Code monument non touché au-delà des commentaires : GLB d'opus **non rebâtis** (règle
  d'arrêt non déclenchée).
- **Builds (R-5)** [M] : `TU`, `cgarchi-cli`, `opus` compilent, aucun avertissement (`-v:minimal`,
  filtre `warning C`).
- **Détecteur de domaine (R-9)** [M] : 0 inclusion `classical_` / `gothic_` dans
  `shape_grammar_core*` ; 1 sur une copie altérée de `shape_grammar_core.h`.
- **Suites ciblées, binaire final** [M] : filtre `TEST_cgarchi_shape_grammar_*:*temple*:*monument*:*Temple*:*Monument*`,
  341 tests de 17 suites, 341 verts (4 désactivés).
- **LOW-d, c = 12 (R-7)** [M] (médianes ; instrument étendu) : validations de l'entablement :
  `BuildTempleMesh` 1, voie `.grammar` 565 pour 564 pièces d'ornement ;
  `ValidateGreekEntablatureSettings` 9,6 µs, soit **5,4 ms** de travail répété ;
  `BuildPedimentPieces` 8,6 µs, 3 appels au lieu de 1, **17 µs** répétés ; total **5,4 ms sur
  68,9 ms** de dérivation `.grammar` (**7,9 %**). Dans la même exécution : `BuildTempleMesh` 63,7 ms,
  voie txt 64,2 ms, voie `.grammar` 66,9 ms (instanciation et dérivation).
- **Suite `TU` complète** [M] : binaire final (`6331281c…`), 3 767 tests de 280 suites, 3 755 verts,
  **0 échec**, 12 ignorés (`ImportScad`, OpenSCAD absent, préexistants), 425 s ; 3 759 + 8 nouveaux.

#### 6.7.4 Prédictions contre mesures

| # | Prédiction (§6.7.1) | Mesure | Écart | Cause |
|---|---|---|---|---|
| R-1 | 157 / 157 | 157 / 157 ; comparateur vu rouge | aucun | — |
| R-2 | Quatre valeurs refusées par leur contrôle, même message sur la voie monument | ainsi, au premier essai | aucun | — |
| R-3 | Chaque test de MEDIUM-1 rouge neutralisé, contact rouge par le motif | MA à MD ainsi | aucun | — |
| R-4 | Motifs corrects au premier essai, risque sur les voisines d'angle | tous corrects, voisines d'angle comprises | risque non réalisé | — |
| R-5 | LOW-b compile ; copie rétablie refusée | ainsi (LB1, LB2) | aucun | — |
| R-6 | Quatre tests LOW-c verts puis rouges neutralisés | 3 verts au premier essai ; le placement `@` refusé en `nom-inconnu` et non `type` ; 4 rouges neutralisés | catégorie du placement `@` (Dt-33) | 1 |
| R-7 | ≈ 564 validations répétées à 1-5 µs ; fronton 2 × (0,2 à 2 ms) ; total < 10 % | 564 à 9,6 µs (5,4 ms) ; fronton 2 × 8,6 µs ; 7,9 % | validation 2 à 10 fois plus chère, fronton 25 à 230 fois moins ; total tenu | estimation [E] |
| R-8 | Diff de code nul dans `classical_temple.cpp` | nul, détecteur vu rouge | aucun | — |
| R-9 | grep 0 / 1 ; suites et `TU` sans échec | 0 / 1 ; 341 / 341 ; `TU` 0 échec | aucun | — |

#### 6.7.5 Non vérifié

- **ci-linux** (GCC) : rien n'est joué sous GCC (U-1) ; aucun calcul déplacé par ce lot (tests,
  commentaires, membres spéciaux supprimés).
- **GLB d'opus** : non rebâtis, le code monument n'étant changé que dans ses commentaires (R-8).
- Debug et ASan non exécutés.
- Les refus de la voie monument ne sont comparés que sur le cas par défaut (6 colonnes, module 0,5).

## 7. Lot T4 (ouvert le 2026-12-13)

### 7.0 Étape 0 : décisions de l'utilisateur (U-13 du plan)

Inscrites avant tout code : plan (U-13, en-tête), spécification (précision d'O-6, §11, §12 ; aucune
règle du langage ne change), registre (C-56, C-60 et C-62 précisées ; C-69 à C-77), dette (§9.7 de
`debt_cgarchi.md` : Dt-6 appliquée, Dt-26 et Dt-33 levées à la livraison, Dt-34 et suivantes).

1. **Dt-33** : un objet en placement `@ s` est refusé en `type` (C-69), conformément à [A-8] et à
   C-56. Le test `an_object_as_a_placement_frame_is_refused` attend `type` et le motif ; il est vu
   rouge sur le chargeur d'avant, puis vert ; les tests du langage et des objets restent verts.
2. **Dt-26 / O-6, R-FMA, QB-1** : les axes sont calculés par la grammaire (C-71). **Décision
   R-FMA, prise par lecture** : l'axe d'angle `RowAxis (n - 2, n, s) + a` est contractible par GCC,
   l'évaluateur ne l'est pas ; le risque existe, QB-1 s'applique d'emblée : l'axe d'angle est
   délégué au C++ par les champs d'ancre de `temple.peristyle` (C-70), `ContractedRowAxis` n'est pas
   modifié. Le risque n'est pas mesurable localement : aucun GCC sur la machine de développement,
   et le preset `ci-linux-clang-fma` (Clang, x86-64-v3) n'est pas ci-linux. Expressions de la
   grammaire qui reproduisent un calcul C++, examinées une à une :

   | Expression de la grammaire | Calcul C++ reproduit | Contraction possible côté C++ ? | Verdict |
   |---|---|---|---|
   | `axeFacade(i)`, `axeFlanc(j)` = `(i - 0.5 * (n - 1)) * entraxe` | `RowAxis` (`classical_peristyle.cpp`) | `i - 0.5 * (n - 1)` peut devenir un FMA, mais tous ses termes sont de petits demi-entiers : résultat exact dans les deux cas ; le produit par `s` est la dernière opération | égal au bit [V par lecture], B-2 |
   | axe d'angle | `RowAxis (n - 2, n, s) + a` (`ContractedRowAxis`) | oui : produit arrondi suivi d'une addition | **risque**, B-1 (C-70) |
   | `demiLargeur0 = 0.5 * largeurStylobate` (de même en Y) | `0.5 * MonumentLength (...)` (`MonumentKrepisSettings`) | produit par une puissance de 2, exact : une fusion avec l'addition suivante (autre unité de traduction, sans LTO) donnerait le même arrondi | égal au bit [V par lecture] |
   | cumuls des demi-côtés et des cotes z, une addition par `let` | `LayoutKrepis` | additions seules | égal au bit [V par lecture] |
   | `let` du txt et de PO-7 | évaluateur du txt | même évaluateur extrait (DT-1), même arbre | égal au bit sur MSVC [M en T4, F-data] ; sous GCC, voir Dt-34 |

3. **Reste de T4** (plan §8) : `grammar_doric_temple.grammar` jusqu'aux colonnes, `let` du txt et de
   PO-7 (C-73), cumuls de la krépis et axes intérieurs en B-2, parité par préfixe (C-76), F-data des
   `let` (C-77), mutations N2, N4, N5, N7 et marque d'angle.

Relevé d'avant, pris avant toute modification : 157 documents du txt (M 50, K 90, R 17) par
`DISABLED_write_the_derived_documents` sur `TU_before_t4.exe` (sha256 `6331281c…`, binaire final de
la revue de T3). Mémoire libre au départ : 3 470 Mio.

### 7.1 Prédictions, écrites avant tout build

| # | Prédiction | Instrument | Appui |
|---|---|---|---|
| T4-a | 157 / 157 documents du txt inchangés | relevé avant / après, `cmp`, comparateur vu rouge | [E], confiance haute : la voie txt n'est pas touchée |
| T4-b | `an_object_as_a_placement_frame_is_refused` (attente `type`, motif « (lu objet) ») **rouge** sur le chargeur d'avant, vert après ; aucun autre test du langage, des objets, du noyau ni de `temple` ne change | build neutralisé ; suites `TEST_cgarchi_shape_grammar_*` | [E] : le seul chemin modifié est celui d'un nom d'ancre porteur d'objet en placement |
| T4-c | Parité par préfixe (P1, P2, P3) **140 / 140** au premier essai | test de parité (C-76) | [E], confiance moyenne : risque principal, une transcription d'arbre (couvert par T4-d) |
| T4-d | F-data : 23 `let` de PO-7 égaux au bit (cella sur les 70 cas `in_antis`) et 39 clés des trois blocs, 140 / 140 ; `0.43 * 11.1 * M` rouge sur au moins 1 cas (prévu : plusieurs dizaines) ; factorisation de `longueurStylobate` rouge sur au moins 1 cas | comparateur au bit | [E] : un arbre différent change l'arrondi d'une part notable des modules |
| T4-e | Mutations du préfixe : N2 (Right et Left échangés), marque d'angle au dernier rang, N4 (une colonne retirée) rouges en P1 sur **tous** les cas joués ; N5 (`Back` pour `Front`) : P1 et P2 verts, P3 rouge sur tous | test des mutations | [E] : positions, sorte de tour ou compte changent à chaque cas |
| T4-f | N7a (associations inversées) rouge sur **0** cas des 140 ; N7b (assises inversées) rouge sur tous | mesure ponctuelle de N7a ; test de N7b | [E] : un écart d'1 ulp `double` ne change `float (z)` qu'avec une probabilité de l'ordre de 2⁻²⁹ par valeur |
| T4-g | Noyau sans en-tête de domaine : 0, et 1 sur une copie altérée | grep | — |
| T4-h | `cgarchi-cli` et `opus` compilent ; suites ciblées et `TU` complet sans échec sur le binaire final | builds ; `TU.exe` | [E] |
| T4-i | Code monument (`classical_*`) non modifié : diff nul ; GLB d'opus non concernés | sha256 des sources avant / après | — |
| T4-j | Durée du test de parité sur 140 cas < 30 s (MSVC Release) | temps gtest | [E] : 140 constructions monument complètes de 20 à 100 ms |

### 7.2 Ce qui a été fait

- **Dt-33** (`shape_grammar_core_language.cpp`) : `PlacementNames` laisse passer un nom d'ancre porteur
  d'objet (`IsObjectAnchor`) ; `PlacementGenres` le refuse en `type`, motif « (lu objet) » (C-69).
  Tests (`tu_cgarchi_shape_grammar_objects.cpp`) : `an_object_as_a_placement_frame_is_refused` attend
  `type|s|10` et le motif ; `an_anchor_without_object_as_a_placement_frame_is_unknown` fixe le refus
  inchangé d'une ancre sans objet (`nom-inconnu`, « repere inconnu »).
- **Ancres du péristyle** (`shape_grammar_temple.{h,cpp}`) : `axeXmin`, `axeXmax`, `axeYmin`,
  `axeYmax` (C-70) ; commentaire d'en-tête à jour.
- **Grammaire** `src/cgarchi/data/grammar_doric_temple.grammar` (C-72 à C-74) : cinq paramètres, deux
  `require` (paramètre cité : `colonnes`, `entrecolonnement`), 19 `let` du txt, 23 `let` de PO-7,
  20 `let` de la krépis, deux fonctions d'axe ; règles `Temple`, `Krepis`, `Peristyle`, `Colonnes`
  (constructeurs), `Degres` (4 assises), `Peristasis` (4 boucles). Embarquée par
  `src/cgarchi/CMakeLists.txt` (`DoricTempleGrammarV2Text`).
- **Tests** `test/tu_cgarchi_shape_grammar_doric_temple.cpp` (13 tests et 1 instrument désactivé) :
  parité par préfixe (cas par défaut ; 140 cas admis), mutations (N2, marque d'angle, N4, N5, N7b,
  et contrôle des 10 cas de mutation verts sur la grammaire), F-data des `let` et des blocs, deux
  réécritures fautives, ancres du péristyle égales aux axes d'angle de `LayoutPeristyle` et distinctes
  des axes sans contraction ; instrument `DISABLED_measure_reassociated_krepis_sums` (N7a).
- Code monument (`classical_*`) **non modifié** : sha256 des 104 sources et tests relevés avant le lot,
  les fichiers `classical_*` inchangés [M].

### 7.3 Mesures (MSVC Release, `build/windows-perso`, 2026-12-13)

- **157 / 157** documents du txt égaux à l'octet (`TU_before_t4.exe` contre le binaire final,
  `cmp`) ; comparateur vu rouge sur un octet altéré.
- **Parité par préfixe : 140 / 140** au premier essai (P1, P2, P3), dont les 70 cas demandés par
  U-13 ; 4 + 6c − 2 parties de préfixe sur chaque cas ; 11,6 s pour les 140 cas (référence monument
  complète comprise).
- **F-data** : 23 `let` égaux au bit (16 × 140 + 7 × 70 comparaisons) ; 39 clés des blocs et
  drapeaux égaux, 140 / 140.
- **Preuves rouges des F-data** : `0.43 * 11.1 * M` rouge sur **40** cas sur 140 ; `hautMur` factorisé
  par M rouge sur **30** cas sur 140. Première mutation de `let` essayée, la factorisation par 2 de
  `longueurStylobate` : **0** cas, instrument incapable d'échouer (multiplier par 2 commute avec
  l'arrondi), remplacée avant le vert (C-77).
- **Mutations du préfixe** (10 cas : c ∈ {4, 6, 8, 10, 12} × module {0.37, 2.45}, sans cella) :
  N2 rouge en P1 sur 10 / 10 ; marque d'angle au dernier rang 10 / 10 ; N4 10 / 10 ; N5 : P1 et P2
  verts, P3 rouge, 10 / 10 ; N7b 10 / 10 ; texte non muté : 0 / 10.
- **N7a** (instrument désactivé, 140 cas) : **0** cas rouge, alors que **124** cas changent au moins
  un cumul `double` (C-75).
- **Builds neutralisés** (restauration contrôlée par sha256) : `axeXmax` rendu sans contraction
  (`0.5 * (n − 1) * s`) : parité du cas par défaut, cas de mutation et test des ancres rouges ; motif
  « (lu objet) » retiré : `an_object_as_a_placement_frame_is_refused` rouge par le motif. Chargeur
  d'avant (build avant correctif) : même test rouge (`nom-inconnu|s|10`).
- **Noyau** : grep `#include.*(classical_|gothic_)` dans `shape_grammar_core*` = 0 ; 1 sur une copie
  altérée.
- `cgarchi-cli` et `opus` compilent (Release). Suites ciblées `TEST_cgarchi_shape_grammar_*` et
  `TEST_cgarchi_temple_grammar*` : 215 / 215 sur le binaire final.

### 7.4 Prédictions contre mesures

| # | Prédiction (§7.1) | Mesure | Écart | Cause |
|---|---|---|---|---|
| T4-a | 157 / 157 | 157 / 157 ; comparateur vu rouge | aucun | — |
| T4-b | Test Dt-33 rouge sur le chargeur d'avant, vert après ; aucun autre test ne change | ainsi ; 215 / 215 aux suites ciblées | aucun | — |
| T4-c | Parité par préfixe 140 / 140 au premier essai | 140 / 140 au premier essai | aucun | — |
| T4-d | F-data 140 / 140 ; `0.43 * 11.1 * M` rouge sur ≥ 1 cas (plusieurs dizaines) ; factorisation de `longueurStylobate` rouge sur ≥ 1 cas | F-data 140 / 140 ; 40 cas ; **0 cas** pour `longueurStylobate`, remplacée par la factorisation par M de `hautMur` (30 cas) | mutation choisie incapable d'échouer | 2 (instrument : un facteur 2 commute avec l'arrondi) |
| T4-e | N2, marque d'angle, N4 rouges en P1 sur tous les cas joués ; N5 : P3 seul | 10 / 10 chacune ; N5 P3 seul 10 / 10 | aucun | — |
| T4-f | N7a rouge sur 0 cas ; N7b sur tous | 0 / 140 (124 cas changent un `double`) ; N7b 10 / 10 | aucun | — |
| T4-g | grep 0 / 1 | 0 / 1 | aucun | — |
| T4-h | `cgarchi-cli`, `opus` compilent ; suites ciblées et `TU` sans échec | compilent ; 215 / 215 ; `TU` : voir §7.3 | — | — |
| T4-i | `classical_*` inchangés | inchangés (sha256) | aucun | — |
| T4-j | Parité sur 140 cas < 30 s | 11,6 s | aucun | — |

### 7.5 Ce qui n'a pas été vérifié

- **ci-linux** (GCC) : rien n'est joué sous GCC (U-1, Dt-34). La décision R-FMA est prise **par
  lecture** ; le statut de `TEST_cgarchi_shape_grammar_doric_temple.*` sous `ctest --preset ci-linux`
  est à rapporter par l'utilisateur. Le preset `ci-linux-clang-fma` (Clang, contraction libre) n'a pas
  été joué non plus : ce n'est pas l'environnement du critère de T4. Depuis la revue de T7 (U-19), la
  levée de Dt-34 exige aussi le statut de la suite sous ce job (C-100) : `ci-linux` ne contracte que si
  sa cible porte FMA, `ci-linux-clang-fma` contracte à coup sûr.
- **GLB d'opus** : non rebâtis, le code monument n'étant pas modifié (T4-i) ; `opus` compile.
- Mutations du préfixe jouées sur 10 cas (critère : « rouge sur au moins 1 cas ») ; la parité
  elle-même est jouée sur les 140.
- Debug et ASan non exécutés.

### 7.6 Points ouverts pour T5

- La suite `TEST_cgarchi_shape_grammar_doric_temple` dure environ 23 s (MSVC Release), dont 11,6 s
  pour la parité sur 140 cas et 9 s pour les F-data des blocs (dérivation complète par cas) : à
  réduire avant le critère de T8 (« suite de parité en moins de 10 s »), par exemple en partageant
  document et référence entre tests.
- T5 ajoute l'entablement : les `let` de PO-7 de l'entablement deviennent lus (Dt-36) ; EN10 par
  l'ancre `co.sommet`.
- R-FMA : sans relevé ci-linux, l'axe d'angle reste en B-1 (Dt-6).

### 7.7 Correctifs de la revue de T4 (2026-12-13, décision U-14)

Constats de la revue et décision de l'utilisateur (plan, U-14) : HIGH, fins de ligne (`.gitattributes`,
tests de mutation) ; MEDIUM, égalité au bit des cumuls de la krépis et des axes intérieurs ; LOW-1,
mesure de la divergence de l'axe d'angle contracté ; LOW-2, `pteronAvant`, `pteronArriere`,
`longueurToichobate` ; LOW-3, coût de la suite ; LOW-4, en-tête du `.grammar`. T5 n'est pas commencé.

Relevé d'avant, pris avant toute modification : 157 documents du txt (M 50, K 90, R 17) par
`DISABLED_write_the_derived_documents` sur `TU_before_t4r.exe` (copie du binaire final de T4, sha256
`101f2cfa…`, postérieur à la dernière source modifiée). Suite `TEST_cgarchi_shape_grammar_doric_temple`
sur ce binaire : 14 tests, **24 719 ms** [M] (gtest, une exécution), dont 12 695 ms pour la parité sur
140 cas, 4 545 ms pour `every_block_equals_the_document` et 4 510 ms pour `a_rewritten_tree_is_red`.
Mémoire libre au départ : 2 609 Mio. Fichiers de travail `grammar_doric_temple.{grammar,txt}` : 0 octet
CR [M] (`tr -cd '\r' | wc -c`) ; `git ls-files --eol` : txt `i/lf w/lf attr/` (aucun attribut), `.grammar`
non suivi.

#### 7.7.1 Prédictions, écrites avant tout build

| # | Prédiction | Instrument | Appui |
|---|---|---|---|
| R4-a | 157 / 157 documents du txt inchangés | relevé avant / après, `cmp` | [E], confiance haute : ni le txt ni la voie txt ne changent ; `.gitattributes` ne réécrit pas les fichiers de travail |
| R4-b | Clone jetable (`core.autocrlf=true`) : sans les deux règles, `.grammar` et txt extraits en CR LF (un CR par ligne) ; avec elles, 0 CR ; dans le dépôt, la règle ne change aucun octet de travail (déjà LF) | clone local hors dépôt, `git checkout` dans le clone, compte des CR | [E] : comportement documenté d'`autocrlf` et d'`eol` |
| R4-c | `source.sha256` du txt : aucun test ne dépend de sa valeur (elle est recalculée sur les octets embarqués) ; avec la règle, les octets embarqués sont ceux du blob LF sur toute extraction, empreinte `c2b921ce…` | lecture des tests et du CMake ; recherche de l'empreinte dans `test/data`, `maker`, `cgarchi-cli`, `opus` | [V par lecture], recherche : minorant |
| R4-d | `.grammar` en CR LF, tests d'avant : **2** tests rouges, `swapped_right_and_left_sides_are_red` et `a_krepis_sum_in_reverse_order_is_red` (motif absent, puis 0 cas rouge au lieu de 10) ; les 12 autres verts (CR LF est une fin de ligne du langage, spécification §2) | build sur une copie CR LF, restauration sous sha256 | [E], confiance haute : seuls ces deux motifs contiennent `\n` parmi les tests actifs |
| R4-e | `.grammar` en CR LF, tests robustifiés : 0 rouge | même build, tests d'après | [E] |
| R4-f | Égalité au bit (MEDIUM) : 140 / 140 ; `.grammar` sous N7a : rouge sur **124** cas, parité par préfixe toujours 140 / 140 | build neutralisé | [E], confiance haute : 124 est le compte de cas à `double` changé mesuré en T4 sur les mêmes `let` |
| R4-g | LOW-2 : `pteronAvant` = `cella.pteronEast`, `pteronArriere` = `cella.pteronWest` au bit ; `longueurToichobate` comparé par `0.223 ×` et `0.169 ×` à `eastCrossWallPosition` et `westCrossWallPosition` ; 70 cas `in_antis` égaux ; rouge sous mutation | test ; build neutralisé | [E] |
| R4-h | LOW-1 : l'axe d'angle fusionné (`std::fma`, mêmes opérandes que `RowAxis (n - 2, n, s) + a`) diffère de `LayoutPeristyle` en `double` sur **15** rangées sur 140 ; après arrondi `float` (grammaire dérivée avec les ancres fusionnées, P1 contre la référence) : **0** cas rouge sur 140 | instrument désactivé | 15 : simulation de la revue [M chez le relecteur] ; 0 : [E], un écart d'1 ulp `double` traverse une frontière d'arrondi `float` avec une probabilité de l'ordre de 2⁻²⁹ par valeur |
| R4-i | LOW-3 : suite de 24,7 s à **14-18 s** ; la parité sur 140 cas reste au-dessus de 10 s (140 références monument complètes, 5,8 s mesurées par `every_admitted_case_has_the_reference_counts`, plus 140 dérivations complètes) ; comptes des preuves rouges inchangés (40, 30, 10 / 10) | temps gtest, deux exécutions | [E] ; un cache des 140 préfixes est exclu : environ 3,4 Go (sommets et faces des colonnes d'après `kReference`) |
| R4-j | LOW-4 : nouvel en-tête, octets embarqués changés ; toutes les suites vertes, comptes des mutations inchangés | suites ciblées | [E] |
| R4-k | `cgarchi-cli` et `opus` compilent ; suites ciblées et `TU` complet sans échec sur le binaire final | builds ; `TU.exe` depuis la racine | [E] |
| R4-l | Build neutralisé N (`.grammar` sous N7a, `pteronAvant` à 1,93 et `pteronArriere` à 1,65 entraxe) : `krepis_sums_and_inner_axes_equal_the_layouts_at_the_bit` rouge sur 124 cas ; `every_shared_let_equals_its_key_of_the_document` rouge sur les 70 cas `in_antis`, les quatre entrées de C-81 citées (les deux `longueurToichobate` par dépendance des ptéras) ; parité 140 / 140, mutations du préfixe et blocs verts ; rouges collatéraux attendus : `a_krepis_sum_in_reverse_order_is_red` et `reassociated_krepis_sums_are_red_at_the_bit` (motifs absents du texte neutralisé) | build neutralisé, restauration sous sha256 | écrite avant ce build |

#### 7.7.2 Ce qui a été fait

- **HIGH** : `.gitattributes` reçoit exactement `src/cgarchi/data/*.grammar text eol=lf` et
  `src/cgarchi/data/*.txt text eol=lf`, rien d'autre (C-78). Aucune commande git qui écrit l'index ou
  l'historique du dépôt n'a été lancée (lectures : `git ls-files --eol`, `git check-attr`,
  `git --no-optional-locks status`, `git diff`). Tests : `LfText` (CR LF → LF) ; `Mutated` normalise
  son texte d'entrée ; le contrôle non muté est joué sur `LfText (V2Text ())`.
- **MEDIUM** : `LayoutDifferences` et `WithAxisProbes` ; test
  `krepis_sums_and_inner_axes_equal_the_layouts_at_the_bit` ; preuves rouges permanentes
  `reassociated_krepis_sums_are_red_at_the_bit` (N7a, texte factorisé dans `ReassociatedKrepisText`,
  partagé avec l'instrument N7a) et `redistributed_inner_axes_are_red_at_the_bit` (C-79). Dt-35 mise à
  jour.
- **LOW-1** : instrument `DISABLED_measure_fused_corner_axes` (sortie `Substituting` qui remplace les
  champs d'ancre du péristyle), avec contrôle positif ; C-70, Dt-6, Dt-34 mises à jour.
- **LOW-2** : table `CellaLetKeys` (4 entrées, champ `factor` de `LetKey`), parcourue par
  `LetDifferences` (C-81, Dt-38).
- **LOW-3** : `DocumentOf` rend le `MonumentData` du cas, en cache statique ; `RecordingGrammar`
  (grammaire chargée une fois par test) ; dérivation des blocs sans pièces (C-80, Dt-37).
- **LOW-4** : en-tête du `.grammar` : rapport au txt énoncé tel qu'il est (mêmes paramètres ; ses 19
  `let`, plus des `let` propres ; clés des trois blocs) ; 13 101 → 13 319 octets.

#### 7.7.3 Mesures (MSVC Release, `build/windows-perso`, 2026-12-13)

- **Extraction** (clone local jetable hors dépôt, `core.autocrlf=true`, sparse sur `src/cgarchi/data`,
  `.grammar` ajouté à l'index du clone seulement) : sans la règle, `.grammar` 217 CR pour 217 LF, txt
  251 CR pour 251 LF, `git ls-files --eol` `w/crlf` ; avec les deux lignes, 0 CR, `w/lf`, sha256 du txt
  extrait `c2b921ce…` = celle du fichier de travail [M]. Dépôt : fichiers de travail déjà en LF (0 CR),
  txt `i/lf w/lf attr/text eol=lf` après la modification ; aucun octet de travail changé [M].
- **`source.sha256`** : recalculée à l'exécution sur les octets embarqués et comparée à
  `TempleGrammarSha256 (DoricTempleGrammarText ())` (`tu_cgarchi_temple_grammar.cpp:81`,
  `tu_cgarchi_temple_grammar_reference.cpp:418`) [V par lecture] ; empreinte `c2b921ce` cherchée dans
  `test/data`, `maker`, `cgarchi-cli`, `opus` : 0 occurrence (recherche : minorant). Avec la règle, le
  txt embarqué est le blob LF sur toute extraction, donc la même empreinte sur Windows et Linux.
- **CR LF, tests d'avant** (B1 : `.grammar` converti, 13 318 octets embarqués) : 2 rouges sur 14,
  `swapped_right_and_left_sides_are_red` et `a_krepis_sum_in_reverse_order_is_red` (motifs absents,
  0 cas rouge au lieu de 10) ; 12 verts. **CR LF, tests d'après** (B2, 13 539 octets) : 17 / 17. Les
  deux restaurations contrôlées par sha256 (`fa5e72ce…` puis `709f61de…`).
- **Build neutralisé N** (N7a et ptéras dans le `.grammar`) : test au bit rouge sur **124** cas ;
  F-data rouge sur les **70** cas `in_antis`, quatre entrées de C-81 citées ; parité 140 / 140, blocs
  et mutations du préfixe verts ; rouges collatéraux prévus (`a_krepis_sum_in_reverse_order_is_red`,
  `reassociated_krepis_sums_are_red_at_the_bit`, motifs absents) ; comptes des preuves à `EXPECT_GE`
  gonflés par la neutralisation (`hautMur` 70, axes redistribués 136), sans effet sur leur verdict.
- **Binaire final** (sha256 `09004aea…`) : suite `doric_temple` 17 / 17 en **15 287** et **15 097 ms**
  (avant : 24 719 ms ; 23 463 ms pour B1, tests d'avant) ; parité 11,7 s, blocs 0,54 s (4,5 s avant),
  réécriture fautive 0,54 s (4,5 s), `let` 2 ms (165 ms) ; preuves : `0.43 * 11.1 * M` 40 cas,
  `hautMur` 30, N7a au bit 124, axes redistribués 60, mutations 10 / 10 [M].
- **N7a** (instrument) : 0 cas rouge en P1 sur 140, 124 cas à `double` changé — inchangé.
- **Axe d'angle fusionné** (instrument, 140 cas) : 15 rangées sur 140 changent en `double` (façade :
  8 / 0.37, 6 / 0.1…, 6 / 0.13, 6 / 0.7, 8 / 0.42, 12 / 0.13, 12 / 0.42 ; flanc : 4 / 0.1…, 4 / 0.42,
  8 / 2.99…, 10 / 0.1…, 10 / 0.42, 12 / 0.1…, 12 / 2.99…, 12 / 0.7), 30 cas sur 140 ; P1 rouge sur
  **0** cas ; deux arrondis séparés = axe de `LayoutPeristyle` sur 140 rangées sur 140 ; contrôle
  (ancres × (1 + 2⁻²⁰)) rouge en P1 [M].
- **157 / 157** documents du txt égaux à l'octet au relevé d'avant (`cmp`) ; comparateur vu rouge
  (156 / 157 sur un octet altéré d'une copie) [M].
- Suites ciblées `TEST_cgarchi_shape_grammar_*` et `TEST_cgarchi_temple_grammar*` : **218 / 218**
  (215 + 3 nouveaux). `cgarchi-cli` et `opus` compilent (Release).
- **`TU` complet**, binaire final, lancé depuis la racine du dépôt : 3 785 tests, **0 échec**, 12 sautés
  (`ImportScad.*`, hors du périmètre de ce lot), 449 s [M].

#### 7.7.4 Prédictions contre mesures

| # | Prédiction (§7.7.1) | Mesure | Écart | Cause |
|---|---|---|---|---|
| R4-a | 157 / 157 | 157 / 157 | aucun | — |
| R4-b | CR LF sans règle, LF avec ; dépôt inchangé | ainsi | aucun | — |
| R4-c | `source.sha256` sans dépendance de test | ainsi (lecture ; recherche, minorant) | aucun | — |
| R4-d | 2 rouges, 12 verts | 2 rouges (les deux prévus), 12 verts | aucun | — |
| R4-e | 0 rouge | 17 / 17 | aucun | — |
| R4-f | 140 / 140 ; 124 sous N7a, parité verte | ainsi | aucun | — |
| R4-g | 70 cas égaux ; rouge sous mutation | ainsi ; rouge sur 70 | aucun | — |
| R4-h | 15 rangées ; 0 cas en P1 | 15 ; 0 (instrument contrôlé) | aucun | — |
| R4-i | 14-18 s ; parité > 10 s ; preuves inchangées | 15,1-15,3 s ; 11,7 s ; inchangées | aucun ; T8 non atteint (Dt-37) | — |
| R4-j | suites vertes, comptes inchangés | ainsi | aucun | — |
| R4-k | compilent ; `TU` sans échec | compilent ; `TU` 3 785 tests, 0 échec, 12 sautés | aucun | — |
| R4-l | rouges prévus, parité verte | ainsi | comptes `EXPECT_GE` gonflés (non prévu, sans effet) | — |

Écart de mise en œuvre, sans effet sur une mesure : la première écriture de la dérivation sans pièces
remplaçait aussi la fonction des terminaux de suite ; le registre l'a refusé au chargement (« terminal
de suite 'frieze' : … ni implémentation de pièces »), corrigé avant le vert (seuls les terminaux de
pièces sans objet ni ancre sont neutralisés).

#### 7.7.5 Non vérifié

- **ci-linux** (GCC) et `ci-linux-clang-fma` : non joués (U-1). Le test au bit (C-79) compare des
  additions et un produit par une puissance de 2 côté C++ : il ne dépend pas de la contraction
  [V par lecture] ; son statut sous ces presets est à rapporter par l'utilisateur.
- L'effet de la contraction **réelle** de GCC sur `ContractedRowAxis` : seule la simulation
  `std::fma` est mesurée (Dt-34).
- Le contrôle de l'instrument fusionné n'a pas été lui-même neutralisé (sortie `Substituting` retirée).
- Debug et ASan non exécutés.

## 8. Lot T5 (ouvert le 2026-12-13)

### 8.0 Étape 0 : décision de l'utilisateur (U-15 du plan)

Inscrite avant tout code : plan (U-15, en-tête, journal §10), registre (C-76 amendée ; C-82 à C-87),
dette (`debt_cgarchi.md` §9.8 : Dt-2, Dt-34, Dt-36, Dt-37 mises à jour ; Dt-39).

**Lecture préalable** [V] :

- `LayoutWithColumns` (`classical_temple.cpp`) : `entablatureFoot = static_cast<double> (top) +
  layout.krepis.stylobateTop`, `top` = `RequireOneColumnTop` ; `DoColumns`
  (`shape_grammar_temple.cpp`) : champ `sommet` = `static_cast<double> (top) + T.z`, même fonction pour
  `top`. Le constructeur des colonnes est placé `@ (0, 0, kr.dessus)` depuis le repère identité :
  `T.z` = `kr.dessus` exactement (spécification §8.1), soit `stylobateTop` de `LayoutKrepis`.
- `BuildPieces` : anneau (`SweepRectangularRing (SectionOnce (work), halfWidth, halfDepth,
  entablatureFoot)`), puis `detail::BuildEntablaturePieces` : triglyphes (`FriezeLayout::triglyphs`),
  regulae, mutules, dans cet ordre, pied `entablatureFoot`.
- Bibliothèque `temple` (T3, inchangée) : `ring (en, pied)`, suites `frieze (en)`, `regulae (en)`,
  `mutules (en)`, pièces `triglyph (p, pied)`, `regula (p, pied)`, `mutule (p, pied)` ; les familles 3
  et 4 sont égales à l'octet à `BuildTempleMesh` sur le cas par défaut depuis T3 (§6.3).
- `MonumentEntablatureSettings` : sur les 49 clés scalaires du bloc, 44 clés lues et la série, plus
  `innerFace`, facultative à repli ; **4 clés non lues** : `architraveHeight`, `corniceHeight`,
  `metopeWidth`, `channelDepth` (corrigé par la revue de T5, U-16 : la rédaction d'origine, « 49 clés
  scalaires et la série lues, sauf `metopeWidth` », était fausse ; lecture et décompte au §8.8.0) ;
  produits contractibles (`mutule.a - mutule.b * cos (slope)`) dans le C++ commun aux deux voies.

**Décision R-FMA** (C-83) : aucune expression de la grammaire de T5 ne reproduit un calcul C++ de
l'entablement. Examen, expression par expression :

| Expression de la grammaire | Calcul C++ correspondant | Contraction possible côté C++ ? | Verdict |
|---|---|---|---|
| pied `co.sommet` (ancre) | `double (float (height)) + stylobateTop` (`LayoutWithColumns`) ; l'ancre est calculée en C++ par la même expression (`DoColumns`) | non : une addition, sans produit | B-1 (ancre), égal au bit [V par lecture ; M par C-85] |
| `temple.ring(en, …)` | demi-côtés `halfWidth`, `halfDepth` de `LayoutPeristyle`, section `EntablatureSection` | sans objet : lus dans les objets `pe` et `en` | B-1 |
| frise, regulae, mutules | `PlaceFrieze`, `PlaceOrnaments` | sans objet : placements lus dans l'objet `en` | B-1 (Dt-2) |
| 46 clés simples (`k * M`, littéral, `let`) | évaluateur du txt | même évaluateur, même arbre | égal au bit [M par F-data, C-86] |
| `architraveFaceHeight`, `triglyphCapitalHeight`, `corniceHeight` | évaluateur du txt (`entablature.x - …`, `entablature.x + …`) | additions et soustractions de valeurs lues, dans l'évaluateur des deux voies | égal au bit [M par F-data, C-86] |

Aucune simulation `std::fma` n'a d'objet (aucune expression `a * b + c` de la grammaire n'a de
pendant C++). Risque résiduel [H] : copies inlinées des primitives sous GCC (C-83, Dt-34).

Relevé d'avant, pris avant toute modification : 157 documents du txt (M 50, K 90, R 17) par
`DISABLED_write_the_derived_documents` sur `TU_before_t5.exe` (copie du binaire final de la revue de
T4, sha256 `09004aea…`, plus récent que toute source hors des documents de plan) ; sha256 des 224
sources `src/cgarchi/*.{h,cpp}`, `grammar_doric_temple.*` et `test/tu_cgarchi_*` relevés. Suite
`TEST_cgarchi_shape_grammar_doric_temple` sur ce binaire, dans cette session : 17 tests,
**15 607 ms** [M] (gtest, une exécution), dont 11 788 ms pour la parité sur 140 cas. Mémoire libre
au départ : 2 795 Mio.

### 8.1 Prédictions, écrites avant tout build

| # | Prédiction | Instrument | Appui |
|---|---|---|---|
| T5-a | 157 / 157 documents du txt inchangés | relevé avant / après, `cmp`, comparateur vu rouge | [E], confiance haute : ni le txt ni la voie txt ne changent |
| T5-b | Parité par préfixe, familles 1 à 4 (P1, P2, P3) : **140 / 140** au premier essai | `every_admitted_case_equals_the_reference_prefix` étendu (C-84) | [E], confiance moyenne-haute : tout est B-1 ou évaluateur partagé ; familles 3 et 4 égales depuis T3 sur le cas par défaut ; risque principal, une transcription de clé (couverte par T5-d) |
| T5-c | 54c − 9 parties de préfixe par cas (207, 315, 423, 531, 639) | assertion du test de parité | table de T0 [M] |
| T5-d | F-data : 49 clés et la série de l'entablement, drapeau, 4 constructeurs : 140 / 140 ; `architraveFaceHeight` factorisée par M rouge sur ≥ 1 cas (prévu : quelques dizaines, comme `hautMur`, 30) | `every_block_equals_the_document` étendu ; test de la factorisation | [E] |
| T5-e | Pied égal au bit à `entablatureFoot` : 140 / 140, 48c − 11 relevés par cas ; sous N6, rouge sur **140** cas | test au bit (C-85), preuve rouge | [V par lecture] ; 140 : `11.1 * M` n'est représentable en `float` pour aucun module du corpus [E, 11,1 n'est pas dyadique] |
| T5-f | N6 rouge en P1 sur **10 / 10** cas de mutation, et sur 140 / 140 cas admis (instrument) ; le critère du plan (≥ 1 sur 50) est tenu sans cas ajouté | test de mutation ; instrument désactivé | [E] : l'écart `float (h) − h`, de l'ordre d'un quart à une demi-ulp `float` de la cote, déplace l'arrondi d'une part notable des milliers de sommets de l'entablement |
| T5-g | Regulae avant triglyphes : rouge en P1 (et P3) sur **10 / 10** | test de mutation | [E] : sommets et adresses dans un autre ordre |
| T5-h | N3 (`metope` × (1 + 2⁻²³)) rouge en P1 sur **10 / 10** ; la même mutation portée sur la clé `metopeWidth` : **0 / 10** (clé non lue) | test de mutation ; mesure ponctuelle | [E] ; [V par lecture] pour `metopeWidth` |
| T5-i | Mutations de T4 inchangées sur le préfixe étendu : N2, marque d'angle, N4, N7b 10 / 10 en P1 ; N5 : P1 et P2 verts, P3 rouge, 10 / 10 | suite `doric_temple` | [E] : l'entablement ne dépend ni de l'ordre ni des adresses des colonnes |
| T5-j | Durée de la suite `doric_temple` : de 15,6 s à **17-19 s** ; parité sur 140 cas de 11,8 s à 13-14,5 s ; chaque nouveau test sur 10 cas < 1 s, chaque nouveau test sur 140 cas sans pièces < 1 s | temps gtest | [E] : environ 50c ornements de plus par dérivation (≈ 10 µs de validation et quelques µs de maillage chacun, §6.7.3) |
| T5-k | Code monument (`classical_*`) et bibliothèque `temple` non modifiés (sha256) : GLB d'opus non concernés | sha256 avant / après | — |
| T5-l | Noyau sans en-tête de domaine : 0, et 1 sur une copie altérée | grep | — |
| T5-m | `cgarchi-cli` et `opus` compilent ; suites ciblées et `TU` complet sans échec sur le binaire final | builds ; `TU.exe` depuis la racine | [E] |
| T5-n | Dt-36 : 13 des 23 `let` de PO-7 deviennent lus par la grammaire (ceux de l'entablement) ; restent 8 (`penteRampant` et 7 de la cella) | lecture du `.grammar` | [V] |

### 8.2 Builds neutralisés : prédictions, écrites avant ces builds

Premier build (sources de livraison, sha256 `.grammar` `fd62fe70…`, test `12181f47…` après ajout de
l'impression des cas verts à l'instrument) : 23 / 23 verts. Chaque neutralisation est un build, suite
`doric_temple` jouée seule, puis restauration par copie et sha256 vérifié.

| Id | Neutralisation | Rouges prévus | Verts prévus |
|---|---|---|---|
| NA | `.grammar` sous N6 (`co.sommet` → `hauteurColonne + kr.dessus`, 4 sites) | parité du cas par défaut ; parité 140 cas (130 rouges, mesure de l'instrument) ; cas de mutation verts (10 rouges) ; pied au bit (140) ; N6 en P1 et au bit, ordre des ornements (motifs absents) ; N5 (P1 rouge sur le texte de base) | blocs, `let`, krépis au bit, N2, marque d'angle, N4, N7b, N3 |
| NB | `.grammar` aux boucles `frieze` et `regulae` échangées | parité du cas par défaut et 140 cas (140) ; cas de mutation verts (10) ; test de l'ordre (motif absent) ; N5 | pied au bit (mêmes valeurs, même nombre), blocs, N6 au bit |
| NC | `.grammar` : `channelDepth = 0.091 * M` (clé que la conversion ne lit pas, `t.channelDepth` vient de la série) | blocs (140 cas, `entablature.channelDepth`) ; collatéraux : `a_rewritten_tree_is_red` et `a_refactored_entablature_key_is_red` restent verts (rouges sur tous les cas) | parité 140 / 140 [H : clé non lue ; réfutée si la parité rougit] |
| ND | `.grammar` : provenance de `triglyphDivisions` `@C` → `@H` | blocs (140 cas, `entablature.triglyphDivisions` seule) | parité 140 / 140 (les sources n'ont pas d'effet géométrique) |
| NE | test : (1) `InPrefix` réduit aux degrés et aux colonnes ; (2) `FootDifferences` sans comparaison des valeurs ; (3) `BlockDifferences` sans les clés `entablature.*` ni la série | (1) parité 140 cas (assertion du nombre de parties), test de l'ordre et N6 en P1 (0 au lieu de 10) ; (2) N6 au bit (0 cas) ; (3) `a_refactored_entablature_key_is_red` (0 cas) | (1) N3 (10 : colonnes déplacées par l'entraxe), mutations de T4 ; (2) pied au bit ; (3) blocs |

### 8.3 Fait

- `src/cgarchi/data/grammar_doric_temple.grammar` (C-82) : règle `Entablement`, constructeur
  `temple.entablature(pe) { … } -> en` aux 50 clés du bloc du txt, dans son ordre, avec ses unités et ses
  provenances ; les 13 `let` d'entablement de PO-7 remplacent leur clé, les autres expressions sont
  celles du txt (`architraveFaceHeight`, `triglyphCapitalHeight`, `corniceHeight` : différence et sommes
  des `let`, dans l'ordre du txt). Règle `AnneauEtOrnements` : `temple.ring(en, co.sommet)`, puis
  `each` sur `temple.frieze`, `temple.regulae`, `temple.mutules`, pied `co.sommet` aux quatre sites.
  Axiome : `Temple --> Krepis Peristyle Colonnes Entablement Degres Peristasis AnneauEtOrnements`.
  En-tête : étendue familles 1 à 4, registre C-69 à C-87. Transcription contrôlée par un comparateur
  ligne à ligne txt ↔ `.grammar` (50 clés, 0 écart ; 1 écart vu sur une copie altérée).
- `test/tu_cgarchi_shape_grammar_doric_temple.cpp` : préfixe des familles 1 à 4 (`InPrefix`,
  `PrefixParts` = 54c − 9, C-84) ; `BlockKeys` 39 → 88 clés, série `triglyphDivisions` (`SameSeries`),
  drapeau `present.entablature`, 4 constructeurs (C-86) ; relevé des pieds (`FootTerminals`,
  `FootDifferences`, C-85) ; 6 tests et 1 instrument désactivé :
  `regulae_emitted_before_triglyphs_are_red`, `an_entablature_foot_without_the_float_rounding_is_red`,
  `a_metope_offset_by_one_float_ulp_is_red`, `a_refactored_entablature_key_is_red`,
  `the_entablature_foot_equals_the_layout_at_the_bit`,
  `an_entablature_foot_without_the_float_rounding_is_red_at_the_bit`,
  `DISABLED_measure_entablature_mutations` (C-87).
- Aucun fichier C++ de `src/` modifié : 222 des 224 sources relevées avant T5 ont le même sha256 ; les
  deux autres sont les fichiers ci-dessus.

### 8.4 Mesures (binaire final, sha256 `f7ed58d1…`, MSVC Release, lancé depuis la racine)

| Contrôle | Mesure |
|---|---|
| Suite `doric_temple` | 23 / 23 verts, 3 désactivés ; **20,9 s** (avant T5 : 17 tests, 15,6 s) |
| Parité 140 cas (familles 1 à 4) | 140 / 140 en P1, P2, P3 au premier build ; 13,4 s (avant : 11,8 s) |
| Parties de préfixe | 54c − 9 sur les 140 cas (assertion) ; 207 au cas c = 4 vu dans le build NE |
| F-data des blocs | 88 clés, série, drapeau, 4 constructeurs : 140 / 140 ; `architraveFaceHeight` factorisée par M : 60 cas rouges sur 140 |
| Pied au bit | 140 / 140, 48c − 11 pieds relevés par cas ; N6 au bit : 140 / 140 rouges |
| N6 en P1 | 10 / 10 cas de mutation ; 130 / 140 cas admis (M : 50 / 50) ; les 10 verts sont les cas K à M = 0,7 |
| Ordre des ornements | 10 / 10 rouges en P1 |
| N3 (`metope`) | 10 / 10 rouges en P1 ; la même mutation sur la clé `metopeWidth` : 0 / 10 (aucun contrôle P1-P3 rouge) |
| Mutations de T4 | inchangées : 10 / 10, N5 en P3 seul ; F-data des `let` 23, `hautMur` 30, `0.43 * 11.1 * M` 40, N7a 124, axes redistribués 60 |
| Temps des nouveaux tests | mutations sur 10 cas : 0,44 à 0,45 s chacune ; tests sur 140 cas sans pièces : 0,58 à 0,61 s chacun ; instrument désactivé : 14,3 s |
| 157 documents | 157 / 157 égaux à l'octet ; comparateur rouge sur un octet altéré |
| Sources | 222 / 224 sha256 inchangés (`classical_*`, `shape_grammar_temple.*` compris) : GLB d'opus non concernés, non reconstruits |
| Noyau | grep des en-têtes de domaine dans `shape_grammar_core*` : 0 ; 1 sur copie altérée |
| Builds | `TU`, `cgarchi-cli`, `opus` : 0 erreur, 0 avertissement C |

Écart `float (h) − h` de la hauteur des colonnes (`11.1 * M`), en ulp `float` de h : M = 0,37 : −0,26 ;
0,42 : 0,38 ; **0,7 : −0,04** ; 1,15 : 0,36 ; 1,9 : 0,08 ; 2,45 : −0,16 (`struct` Python, [M]).

Neutralisations (§8.2), restauration par copie et sha256 vérifié après chacune :

| Id | Rouges vus | Verts vus | Conforme |
|---|---|---|---|
| NA (N6 dans le `.grammar`) | cas par défaut ; parité (130 cas) ; cas de mutation (10) ; pied au bit (140, 181 à 565 pieds différents selon c) ; N6 P1 et au bit, ordre (motif absent) ; N5 | 15 autres | oui |
| NB (boucles échangées) | cas par défaut ; parité (140) ; cas de mutation (10) ; test de l'ordre (motif absent) ; N5 | pied au bit, blocs, N6 au bit, 18 au total | oui |
| NC (`channelDepth`) | blocs (140, `entablature.channelDepth` seule) | parité 140 / 140 : clé non lue, [H] confirmée | oui |
| ND (provenance de la série) | blocs (140, `entablature.triglyphDivisions` seule) | parité | oui |
| NE (instruments du test affaiblis) | (1) parité 140 cas (26 parties au lieu de 207), cas par défaut, cas de mutation, N5 ; (2) N6 au bit (0 cas) ; (3) `architraveFaceHeight` factorisée (0 cas) | (1) **test de l'ordre et N6 en P1 restent verts** | non, voir §8.5 |

Un premier passage de NE n'a pas compilé (neutralisation mal écrite) et a lancé le binaire de ND : ce
passage est écarté ; le script de neutralisation refuse depuis de lancer la suite sur un build en échec.

### 8.5 Prédictions contre mesures

| # | Prédiction | Mesure | Écart et cause |
|---|---|---|---|
| T5-a | 157 / 157 | 157 / 157 | — |
| T5-b | 140 / 140 au premier essai | 140 / 140 au premier build | — |
| T5-c | 54c − 9 | 54c − 9 | — |
| T5-d | 140 / 140 ; factorisation rouge sur quelques dizaines | 140 / 140 ; 60 | — |
| T5-e | au bit 140 / 140 ; N6 rouge 140 | 140 / 140 ; 140 | — |
| T5-f | N6 en P1 : 10 / 10 et 140 / 140 | 10 / 10 et **130 / 140** | à M = 0,7, `float (h)` s'écarte de h de 0,04 ulp `float` : trop peu pour changer l'arrondi d'un sommet ; le test au bit (C-85) couvre ces 10 cas. Le critère du plan (≥ 1 sur 50) est tenu, M : 50 / 50 |
| T5-g | 10 / 10 | 10 / 10 | — |
| T5-h | 10 / 10 ; `metopeWidth` 0 / 10 | 10 / 10 ; 0 / 10 | — |
| T5-i | mutations de T4 inchangées | inchangées | — |
| T5-j | suite 17-19 s ; parité 13-14,5 s ; nouveaux tests < 1 s chacun | **20,9 s** ; 13,4 s ; < 1 s chacun | la prédiction de suite n'a pas sommé les 6 nouveaux tests (≈ 3,1 s) ni la croissance des tests de mutation de T4, dont chaque dérivation porte désormais l'entablement (≈ 0,33 → 0,44 s chacun) |
| T5-k | sources monument inchangées | 222 / 224, les 2 autres attendus | — |
| T5-l | 0 et 1 | 0 et 1 | — |
| T5-m | builds et suites sans échec | voir §8.4 et l'ajout ci-dessous | — |
| T5-n | 13 `let` deviennent lus, 8 restent | 13 (contrôlé par le comparateur de transcription) | — |
| §8.2 NE (1) | test de l'ordre et N6 en P1 rouges sous un préfixe réduit | **verts** | les tests de mutation en P1 rougissent pour tout texte quand la référence est tronquée : leur pouvoir de discrimination repose sur les tests de base verts (cas par défaut, 140 cas, cas de mutation), qui, eux, rougissent. Même structure qu'en T4 ; aucun test à changer |

### 8.6 Non vérifié

- ci-linux (GCC `-O2`, FMA) : non jouée (U-1, Dt-34). Aucun calcul C++ de l'entablement n'est
  reproduit par la grammaire (C-83), mais les fonctions de pièces de `temple` et la voie monument
  peuvent être inlinées différemment par GCC, à l'intérieur de leur unité de traduction (C-83 précisée
  par la revue, Dt-34, [H, faible]).
- GLB d'opus : non reconstruits ; aucune source qu'ils compilent n'a changé (sha256).
- `ctest` : non lancé ; `TU.exe` complet lancé directement depuis la racine.

### 8.7 Points ouverts pour T6

- Le fronton lit `penteRampant` (PO-7, encore non lu) et les mesures partagées de l'entablement (B-1) :
  la convention R-FMA de C-83 s'y applique telle quelle.
- La suite `doric_temple` est à 20,9 s : T6 et T7 l'allongent encore ; Dt-37 (critère de T8, < 10 s)
  reste ouverte.
- `architraveHeight`, `corniceHeight`, `metopeWidth` et `channelDepth` ne sont pas lues par la conversion
  (C-88, Dt-39) : aucune mutation de parité ne peut les viser.

Ajout à §8.4, sur le même binaire, lancé depuis la racine : suites
`TEST_cgarchi_shape_grammar_*:TEST_cgarchi_temple_grammar*` 224 / 224 (7 suites, 7 désactivés),
52,1 s ; `TU` complet 3 791 tests, 3 779 réussis, 12 ignorés (tous `ImportScad`, hors périmètre de T5),
0 échec, 445 s **[M]**.

### 8.8 Correctifs de la revue de T5 (2026-12-13, décision U-16)

Constats de la revue et décision de l'utilisateur (plan, U-16) : MEDIUM-1, clés de l'entablement non lues
(§8.0, C-87, Dt-39) ; MEDIUM-2, prémisse de Dt-34 et C-83 ; LOW-1, N3 non spécifique de l'entablement ;
LOW-2, prédicats de mutation en P1 non spécifiques ; LOW-3, N6 au bit à `EXPECT_GE (red, 1)` ; LOW-4,
coût de la suite. T6 n'est pas commencé. Aucun code de `src/cgarchi` à modifier.

Relevé d'avant, pris avant toute modification : 157 documents du txt (M 50, K 90, R 17) par
`DISABLED_write_the_derived_documents` sur `TU_before_t5r.exe` (copie du binaire final de T5, sha256
`f7ed58d1…`, construit sur les sources de livraison : `.grammar` `fd62fe70…`, test `12181f47…`) ; sha256
des 224 sources `src/cgarchi/*.{h,cpp}`, `grammar_doric_temple.*` et `test/tu_cgarchi_*` relevés. Suite
`TEST_cgarchi_shape_grammar_doric_temple` sur ce binaire, trois exécutions : 23 / 23, **21 980**, 21 641,
22 509 ms (médiane 21 980 ms) [M] (gtest), dont parité sur 140 cas 13 650 à 14 248 ms, tests de mutation
sur 10 cas 421 à 546 ms chacun, tests sur 140 cas sans pièces 590 à 704 ms chacun ; preuves : `hautMur`
30, `0.43 * 11.1 * M` 40, `architraveFaceHeight` 60, N6 au bit 140, N7a au bit 124, axes redistribués 60.
Le premier lancement du relevé a été retardé par la mémoire (1 138 à 1 950 Mio libres, garde à 2 100 Mio)
et un deuxième a échoué au chargement (copie du binaire hors du répertoire de ses DLL, code 127) : aucun
résultat n'en est retenu.

#### 8.8.0 Lectures (MEDIUM-1, MEDIUM-2)

- **Clés de l'entablement** [M] : champs scalaires de `MonumentEntablature` (`classical_monument.h`,
  `struct MonumentEntablature`) : 49 ; champs lus par `MonumentEntablatureSettings` (accès `e.<champ>`
  du corps de la fonction, motif qui exclut les libellés `"entablature.<champ>"`) : 45, dont `innerFace`
  (lue si donnée ou provisoire, repli sur `architraveFootProjection` sinon) ; non lus : `architraveHeight`,
  `channelDepth`, `corniceHeight`, `metopeWidth`. Détecteur contrôlé : un premier motif (`e\.`) comptait
  aussi les libellés et n'a pas vu `regulaGuttaGap` retiré du texte ; le motif corrigé le voit (5 non lus
  sur la copie altérée). `ConsumedValuesOf (Entablature)` énumère les 44 mêmes clés, sans `innerFace` ni
  la série, « traitée à part » [V]. MO-P1 (`classical_orders_implementation.md`, table « entablement 45 »)
  et `classical_monument.h:1225-1230` excluent ces quatre clés et `innerFace` [V] ; `metopeWidth` : « sert
  de contrôle, pas d'entrée » (relevé du README, `plan_implementation_03_revision.md:7413`) ;
  `channelDepth` : « contrôle de EN11, non lu par la conversion » (`:7414`) et
  `t.channelDepth = t.divisionWidths[channel] / 2.0` ; `architraveHeight` et `corniceHeight` : sommes
  recalculées par J17, sur le document de l'Héphaïsteion seulement (`tu_cgarchi_classical_monument.cpp`)
  [V]. Le contrôle de cohérence de l'ordre (`classical_orders.cpp:468`, triglyphe + métope = entraxe) n'a
  pas d'équivalent pour l'entablement du temple.
- **Unités de traduction** [V] : `TriglyphMeshOf` (l. 1251, espace de noms anonyme), `OrnamentMeshOf`
  (l. 1307), `BuildTriglyphMesh` (l. 1874), `BuildOrnamentMesh` (l. 1984) et
  `detail::BuildEntablaturePieces` (l. 1992) sont dans `classical_greek_entablature.cpp` ; la voie
  grammaire les atteint par `DoTriglyph` et `DoOrnament` (`shape_grammar_temple.cpp`), la voie monument
  par `BuildPieces` (`classical_temple.cpp:859`). `CG_ENABLE_IPO` est OFF par défaut (`CMakeLists.txt:31`)
  et n'apparaît dans aucun preset ni dans `.github` (recherche : minorant). `MonumentEntablatureSettings`
  est appelée par `TempleSettingsOf` (`classical_monument.cpp:2416`, même unité ; utilisée par
  `MonumentTempleSettings` et `BuildMonumentMesh`, l. 3567) et par `DoEntablature`
  (`shape_grammar_temple.cpp:468`, autre unité). `SweepRectangularRing` est appelée depuis deux autres
  unités (`classical_temple.cpp:851`, `shape_grammar_temple.cpp:532`).

#### 8.8.1 Prédictions, écrites avant tout build

| # | Prédiction | Instrument | Appui |
|---|---|---|---|
| R5-a | 157 / 157 documents du txt inchangés ; sources `src/cgarchi` inchangées (sha256) | relevé avant / après, `cmp`, comparateur vu rouge ; sha256 | [E], confiance haute : seul le test change |
| R5-b | Parité par préfixe 140 / 140 ; tous les comptes de preuves inchangés (30, 40, 60, 140, 124, 60 ; 10 / 10 ; N5 en P3 seul) | suite `doric_temple` | [E] |
| R5-c | LOW-1, clé `metopeFace` (bande du corps de la frise, lue par l'anneau, hors de l'entraxe) × (1 + 2⁻²³) : P1 rouge sur **4 à 10** cas sur 10 ; × (1 + 2⁻²⁰) : 10 / 10 ; P2 et P3 verts dans les deux cas ; de même `regulaProjection` (regulae seules). Le test retient le plus petit des deux facteurs qui donne 10 / 10 | instrument désactivé étendu (`DISABLED_measure_entablature_mutations`) | [E] : l'écart, de 0,04 à 0,2 µm, vaut 0,05 à 0,3 ulp `float` d'une cote de 2 à 30 m ; un rouge demande qu'un des sommets qui en dépendent change d'arrondi |
| R5-d | Spécificité (LOW-1) : la grammaire dérivée sans `AnneauEtOrnements` (axiome raccourci, constructeur de l'entablement conservé), comparée aux familles 1 et 2 de la référence (6c + 2 parties) : mutation de `metopeFace` **0 / 10** rouge ; N3 **10 / 10** rouge (contrôle de l'instrument : les colonnes suivent l'entraxe). Le chargeur admet une règle qui n'est plus appelée [H : aucune règle de la spécification ne refuse un symbole non atteint ; réfutée si le chargement échoue] | nouveau test | [E] |
| R5-e | LOW-2 : ordre des ornements, N6, N3 et la mutation de `metopeFace` rouges avec P1 = « sommets differents » sur 10 / 10 ; P2 et P3 verts pour N6, N3, `metopeFace` ; P3 rouge pour l'ordre (adresses), P2 [E : rouge, indices de faces de pièces de topologies différentes] | suite | [E] |
| R5-f | LOW-3 : N6 au bit = 140 exactement | suite | [M] en T5 (140 / 140) |
| R5-g | LOW-4 (1), référence sans fronton ni cella (`BuildTempleMesh` des réglages de `MonumentTempleSettings`, `pediment` remis à zéro ; `cella` n'y est pas posée) : préfixe égal à l'octet à celui de la référence complète sur **140 / 140** ; part du fronton et de la cella dans la construction de la référence : 10 à 25 % ; gain sur la parité 0,6 à 1,5 s. **Écartée** [E] : l'égalité n'est garantie que là où elle est contrôlée ; la contrôler en permanence sur 140 cas coûte une référence complète par cas, plus que le gain ; la contrôler par un instrument désactivé changerait la référence de C-76 sur 130 cas sans contrôle permanent | instrument désactivé, temps par phase sur 140 cas | [E] |
| R5-h | LOW-4 (2), arrêt à la première différence : **non mise en œuvre** [V par lecture] : le libellé de P1 (« sommets : n au lieu de m » ou « sommets differents ») dépend du nombre final de sommets, P2 et P3 verts (N5, R5-e) demandent la comparaison complète ; gain plafonné aux tests de mutation, au plus 3,7 s [E : 8 tests de 0,42 à 0,55 s] | lecture | — |
| R5-i | LOW-4 (3), fusion de `every_block_equals_the_document` et `the_entablature_foot_equals_the_layout_at_the_bit` (une dérivation sans pièces par cas, deux comparaisons, chacune rapportée) : gain 0,5 à 0,65 s ; retenue | temps gtest, médiane de 3 | [E] : chaque test coûte 0,59 à 0,66 s, surtout les 140 dérivations |
| R5-j | Suite `doric_temple` : de 22,0 s (médiane) à **21 à 22,5 s** (nouveau test + 0,8 à 1 s, fusion − 0,6 s) ; Dt-37 reste ouverte (critère de T8 : 10 s) | temps gtest, médiane de 3 | [E] |
| R5-k | `cgarchi-cli` et `opus` compilent ; suites ciblées et `TU` complet sans échec sur le binaire final, lancé depuis la racine | builds ; `TU.exe` | [E] ; la mémoire peut empêcher le `TU` complet |

#### 8.8.2 Builds neutralisés : prédictions, écrites avant ces builds

Chaque neutralisation est un build, suite `doric_temple` jouée seule, puis restauration par copie et
sha256 vérifié.

| Id | Neutralisation | Rouges prévus | Verts prévus |
|---|---|---|---|
| NF | test : `InPrefix` réduit aux degrés et aux colonnes (NE (1) de T5) | parité du cas par défaut et 140 cas (assertion du nombre de parties) ; cas de mutation verts ; N5 ; **ordre, N6 en P1, N3, `metopeFace`** (0 au lieu de 10 : P1 = « sommets : n au lieu de m ») | N2, marque d'angle, N4, N7b (prédicat `!p1.empty ()` : rouges pour tout texte) ; blocs, pied, tests au bit |
| NG | test : N6 au bit sans les cas à M = 0,7 (cas retirés) | N6 au bit (130 au lieu de 140) | les autres |
| NH | test : `RedCasesOnColumns` sans raccourcir l'axiome ni la référence | test de `metopeFace` (10 au lieu de 0 sur les familles 1 et 2) | N3 et les autres |
| NI | `.grammar` : `channelDepth = 0.091 * M` et N6 (`co.sommet` → `hauteurColonne + kr.dessus`, 4 sites) | test fusionné des blocs et du pied (140 cas, `entablature.channelDepth` et pieds différents rapportés pour chaque cas) ; rouges de NA (T5) | parité de `channelDepth` seule non isolable ici (N6 rougit la parité) |

#### 8.8.3 Fait

- **MEDIUM-1** : §8.0 corrigé (44 clés scalaires et la série lues, `innerFace` à repli, 4 clés non lues) ;
  C-87 corrigée ; **C-88** (clés de contrôle voulues, règle : aucune mutation de parité ne les vise) ;
  Dt-39 étendue aux 4 clés, avec renvoi à MO-P1 et à `classical_monument.h:1225-1230`, et le contrôle de
  cohérence de l'entablement du temple inscrit comme décision de l'utilisateur non prise ; §8.7 mis à jour.
- **MEDIUM-2** : C-83 et Dt-34 reformulées (une unité de traduction, LTO désactivée, hypothèse
  intra-unité, `MonumentEntablatureSettings` inlinable dans `TempleSettingsOf`) ; §8.6 précisé. Levée
  inchangée.
- **LOW-1** : test `a_metope_face_offset_is_red_on_the_entablature_only` (C-89 b, c) : `metopeFace` ×
  (1 + 2⁻¹⁷), rouge sur les familles 1 à 4, vert sur les familles 1 et 2 (`WithoutEntablaturePieces`,
  `Head`, `ColumnParts`, `RedCasesOnColumns`), N3 rouge sur les familles 1 et 2 en contrôle ; instrument
  `DISABLED_measure_entablature_mutation_diagnostics`.
- **LOW-2** : `kVerticesDiffer`, `VerticesMoved`, `OnlyVerticesMoved` ; ordre des ornements, N6 et N3 les
  exigent (C-89 a) ; textes factorisés (`RegulaeFirstText`, `MetopeOffsetText`, `KeyOffsetText`).
- **LOW-3** : N6 au bit `EXPECT_EQ (red, 140)`.
- **LOW-4** : instrument `DISABLED_measure_reference_without_pediment_and_cella` (`PrefixOf`,
  `SamePrefix`) ; fusion en `every_block_and_the_entablature_foot_equal_the_document` ;
  `BlockDifferences` et `FootDifferences` lisent la dernière dérivation (C-90).
- Seul fichier de code modifié : `test/tu_cgarchi_shape_grammar_doric_temple.cpp` (sha256 de livraison
  `bf5bae90…`) ; 223 des 224 sources relevées ont le même sha256, `.grammar` compris (`fd62fe70…`).

#### 8.8.4 Mesures (MSVC Release, `build/windows-perso`, lancé depuis la racine)

| Contrôle | Mesure |
|---|---|
| Diagnostics des mutations (instrument, 10 cas) | ordre : P1 « sommets differents » 10 / 10, P2 rouge (indices), P3 rouge (adresse de la première pièce de l'entablement) ; N6 et N3 : P1 « sommets differents », P2 et P3 verts, 10 / 10 ; familles 1 et 2 : N3 rouge 10 / 10, ordre et N6 0 / 10 |
| Écart de `metopeFace` (P1, 10 cas) | 2⁻²³ : 1 ; 2⁻²⁰ : 7 ; **2⁻¹⁷ : 10** (P2, P3 verts) ; 2⁻¹⁴ et 2⁻¹⁰ : 10 ; familles 1 et 2 : 0 pour chaque écart |
| Écart de `regulaProjection` (P1, 10 cas) | 2⁻²³ : 0 ; 2⁻²⁰ : 6 ; 2⁻¹⁷ : 10 ; 2⁻¹⁴ : 10 ; familles 1 et 2 : 0 |
| Référence sans fronton ni cella (instrument, 140 cas) | préfixe égal à l'octet sur **140 / 140** (contrôle : préfixe amputé d'une partie vu différent) ; références complètes 6,82 s, réduites 6,25 s (**− 0,57 s**, 8 %), dérivations 5,86 s |
| Suite, binaire de livraison `410d74d7…` | 23 / 23 ; 21 789, 22 428, 28 153 ms (3ᵉ perturbée : parité 17,2 s) |
| Suite, binaire final `3b4fe6ad…` | 23 / 23 ; 23 631, 23 633, 23 058 ms |
| Série alternée, même session | avant (`f7ed58d1…`) 22 692, 30 706, 23 846 ms (médiane 23 846) ; après (`3b4fe6ad…`) 25 223, 24 537, 23 171 ms (médiane 24 537) ; parité seule 14,0 à 20,1 s : bruit de la machine de plusieurs secondes |
| Temps par test (stables d'une exécution à l'autre) | fusion : 0,62 à 0,72 s, contre 0,60 à 0,66 s pour **chacun** des deux tests fusionnés (**− 0,6 s**) ; nouveau test : 1,18 à 1,44 s ; ordre, N6, N3 : 0,43 à 0,49 s (inchangés) |
| Preuves | `hautMur` 30, `0.43 * 11.1 * M` 40, `architraveFaceHeight` 60, N6 au bit 140, N7a au bit 124, axes redistribués 60 ; mutations 10 / 10, N5 en P3 seul ; parité 140 / 140 |
| 157 documents | 157 / 157 égaux à l'octet au relevé d'avant, sur le binaire de livraison et sur le binaire final ; comparateur rouge sur un octet altéré |
| Builds | `TU`, `cgarchi-cli`, `opus` : 0 erreur, 0 avertissement C |
| Suites ciblées | `TEST_cgarchi_shape_grammar_*:TEST_cgarchi_temple_grammar*` : 224 / 224, 9 désactivés, 54,7 s |
| `TU` complet | binaire final, depuis la racine : 3 791 tests, 3 779 réussis, 12 ignorés (`ImportScad`, hors périmètre), **0 échec**, 494 s |

Neutralisations (§8.8.2), restauration par copie et sha256 vérifiés après chacune :

| Id | Rouges vus | Verts vus | Conforme |
|---|---|---|---|
| NF (préfixe réduit) | cas par défaut ; 140 cas (26 parties au lieu de 207) ; cas de mutation (10) ; N5 ; **ordre, N6, N3** (0 au lieu de 10) ; test de `metopeFace`, première assertion (0 au lieu de 10) | N2, marque d'angle, N4, N7b ; blocs et pied, tests au bit ; les deux assertions restreintes du test de `metopeFace` | oui |
| NG (cas à M = 0,7 retirés) | N6 au bit (130) | les 22 autres | oui |
| NH (comparaison restreinte neutralisée) | test de `metopeFace` : familles 1 et 2 rouges sur 10 au lieu de 0 | les 22 autres | oui |
| NI (`channelDepth` et N6 dans le `.grammar`) | test fusionné sur 140 cas, `entablature.channelDepth` (blocs) et « 181 pieds différents » (pied, c = 4) rapportés séparément ; cas par défaut, 140 cas, cas de mutation, N5, ordre, N6, N6 au bit (motifs absents du texte neutralisé) | test de `metopeFace` et les autres | oui |

#### 8.8.5 Prédictions contre mesures

| # | Prédiction | Mesure | Écart et cause |
|---|---|---|---|
| R5-a | 157 / 157 ; `src/cgarchi` inchangé | ainsi | — |
| R5-b | parité 140 / 140, preuves inchangées | ainsi | — |
| R5-c | `metopeFace` 2⁻²³ : 4 à 10 / 10 ; 2⁻²⁰ : 10 / 10 | **1 / 10** et **7 / 10** ; 10 / 10 à 2⁻¹⁷ | peu de sommets de l'anneau dépendent du nu des métopes, et l'écart y vaut une fraction d'ulp `float` : la probabilité d'un changement d'arrondi par cas était surestimée (cause 1 : nombre de sommets qui dépendent de la cote non compté) ; le facteur retenu est 2⁻¹⁷ (C-89) |
| R5-d | familles 1 et 2 : `metopeFace` 0, N3 10 ; règle non appelée admise | ainsi ; le chargeur admet `AnneauEtOrnements` non appelée [H confirmée] | — |
| R5-e | prédicats exacts 10 / 10 ; P2 rouge pour l'ordre | ainsi | — |
| R5-f | N6 au bit = 140 | 140 | — |
| R5-g | 140 / 140 ; gain 0,6 à 1,5 s ; écartée | 140 / 140 ; **0,57 s** ; écartée | gain sous la fourchette : le fronton et la cella pèsent 8 % de la référence |
| R5-h | arrêt à la première différence non mis en œuvre | non mis en œuvre | — |
| R5-i | fusion : − 0,5 à − 0,65 s | − 0,6 s | — |
| R5-j | suite de 22,0 à 21-22,5 s | 23,1-23,6 s sur le binaire final ; série alternée 23,8 → 24,5 s (médianes) ; par test, + 0,6 à + 0,8 s net | le bruit de la machine (± 4 s sur une exécution) dépasse l'effet ; la prédiction omettait que le test de `metopeFace` dérive 30 fois (1,2 à 1,4 s, et non 0,8 à 1 s). Aucune piste de LOW-4 ne rapproche du critère de T8 (Dt-37) |
| R5-k | builds, suites ciblées, `TU` sans échec | ainsi | — |

#### 8.8.6 Non vérifié

- ci-linux (GCC) : non jouée (U-1). Les tests modifiés comparent les mêmes grandeurs qu'avant ; l'hypothèse
  intra-unité de C-83 reste à lever par le statut ci-linux (Dt-34).
- La spécificité de la mutation de `metopeFace` est établie sur les 10 cas de mutation, non sur les 140.
- L'égalité de la référence réduite (140 / 140) vaut pour le code mesuré ; l'instrument n'est pas rejoué
  automatiquement.
- Debug et ASan non exécutés ; `ctest` non lancé (`TU.exe` direct).

## 9. Lot T6 (ouvert le 2026-12-14)

### 9.0 Étape 0 : décision de l'utilisateur (U-17 du plan)

Inscrite avant tout code : plan (U-17, en-tête, journal §10), registre (C-91 à C-97), dette
(`debt_cgarchi.md` §9.9 : Dt-34, Dt-36, Dt-37 mises à jour ; Dt-40, Dt-41).

**Lectures** [V] :

- `BuildPieces` (`classical_temple.cpp`) : après l'anneau et `detail::BuildEntablaturePieces`, sans
  raffinement, `detail::BuildPedimentPieces (*work.pediment, checked, layout.peristyle,
  layout.entablatureFoot, …, RoofPocketsOf (layout))` ; `BuildTempleMesh` ajoute les pièces à
  translation nulle, adresses `RakingCornice` Front, `RakingCornice` Back, puis `Roof` d'index 0
  (une pièce sans poche). `RoofPocketsOf` ne rend une poche qu'avec un intérieur ou des plafonds,
  absents du txt : liste vide.
- `LayoutWithColumns` : `CheckPediment (*s.pediment, work.entablature->Checked ())` puis
  `RequirePedimentTopWithinCrown (…, layout.peristyle.halfWidth)`, avant toute pièce ; `DoPediment`
  (`shape_grammar_temple.cpp`) fait les mêmes appels sur l'objet d'entablement (adresse des réglages,
  K-2, C-68) ; `DoRakingCornice` et `DoRoofPocket` appellent `detail::BuildPedimentPieces` sans poche
  et gardent la pièce 0, 1 ou 2 (C-65).
- `classical_greek_pediment.cpp` : `SlopeScale` = `std::hypot (r, 1.0) / r` ; `Rises` arrondit `T s`
  et `h_k s` par `volatile` avant la somme ; `FrameOf` : `foot = r · rise` (produit seul), `ridge =
  zBase + rise`, `depth = halfDepth + (tympanumFace + u)`, `xEave = halfWidth + topProjection` ;
  `LambdaMesh` et `RoofMesh` recopient ces valeurs (signe de y selon Front ou Back, enroulement des
  triangles inversé pour Back).
- `MonumentPedimentSettings` (`classical_monument.cpp`) : `MonumentLength`, `MonumentRatio`,
  `MonumentMetres` ; en mètres, aucune opération.

**Détecteur des clés lues (C-88, C-93)** [M] : script `pediment_keys.py` (bloc de la scratchpad de la
session) ; champs de `struct MonumentPediment` (`classical_monument.h`) contre les accès `f.<champ>`
du corps de `MonumentPedimentSettings`, chaînes retirées (les libellés `"pediment.<champ>"` ne
comptent pas), alias `p` du polygone compté pour `rakingSection`. Résultat : 7 champs ; lus 4,
`apexRise`, `rakingRun`, `tympanumFace`, `rakingSection` ; non lus 3, `rakingProjection`,
`rakingHeights`, `sima`. **Contrôles** : copie où la ligne de `tympanumFace` est remplacée par une
constante, et copie où seul l'accès `f.tympanumFace` devient `f.apexRise` (libellé conservé) : les
deux rendent `tympanumFace` non lue (4 non lues). Autres lecteurs du bloc, par recherche
(`\.pediment\.`, minorant) puis lecture : `ParseMonument` (lecture du document), `ConsumedValuesOf`
(les trois mêmes clés scalaires, MO-P1), `MissingMonumentKeys` (`rakingSection`),
`MonumentSimaSettings` (`sima`, bloc `roof` seulement).

**Décision R-FMA** (C-92) : aucune expression de la grammaire de T6 ne reproduit un calcul C++ du
fronton.

| Expression de la grammaire | Calcul C++ correspondant | Contraction possible côté C++ ? | Verdict |
|---|---|---|---|
| pied `co.sommet` (ancre) | `entablatureFoot` = `double (float (height)) + stylobateTop` | non : une addition | B-1 (ancre), égal au bit [V ; M par C-95] |
| `temple.rakingCornice(pd, …)`, `temple.roofPocket(pd, …)` | `detail::BuildPedimentPieces` : pente `hypot (r, 1) / r`, montées, faîte, pieds, plan du tympan | dans le C++ commun ; même fonction exportée appelée hors ligne par les deux voies ; produits protégés par `volatile` | B-1 |
| `rakingRun = penteRampant` (`4.1`) | évaluateur du txt (`rakingRun = 4.1`) | sans objet : littéral | égal au bit [M par F-data, C-96] |
| `apexRise = 0.995 * (demiFacade + saillieCouronnement) / penteRampant` | évaluateur du txt, même arbre (`entablature.crownProjection`, `pediment.rakingRun`) | sans objet : même évaluateur des deux côtés, aucun pendant C++ | égal au bit [M par F-data, C-96] |
| 5 autres clés (`k * M`, séries, polygone, `manquant`) | évaluateur du txt | même évaluateur, même arbre | égal au bit [M par F-data] |
| fonction transcendante | `std::hypot` dans `SlopeScale` (C++ commun) | la grammaire n'en appelle aucune | sans objet |

Aucune simulation `std::fma` n'a d'objet. Risque résiduel : celui de l'évaluateur partagé (Dt-34),
inchangé ; l'hypothèse intra-unité de C-83 ne s'applique pas au fronton (une seule copie exécutée).

**Relevé d'avant**, pris avant toute modification : binaire `TU_before_t6.exe`, copie de `TU.exe`
(sha256 `3b4fe6ad…`, binaire final de la revue de T5, construit après la dernière source modifiée,
23:11 contre 23:10:16), dans le répertoire de ses DLL ; 157 documents du txt (M 50, K 90, R 17) par
`DISABLED_write_the_derived_documents` ; sha256 des 224 sources `src/cgarchi/*.{h,cpp}`,
`grammar_doric_temple.*` et `test/tu_cgarchi_*`. Suite `TEST_cgarchi_shape_grammar_doric_temple`
sur ce binaire, trois exécutions : 23 / 23, **22 991**, 21 868, 21 655 ms (médiane 21 868 ms), dont
parité sur 140 cas 14 403, 13 577, 13 387 ms [M] (gtest). Mémoire libre avant chaque lancement :
2 227 à 2 608 Mio.

### 9.1 Prédictions, écrites avant le premier build

| # | Prédiction | Instrument | Appui |
|---|---|---|---|
| T6-a | 157 / 157 documents du txt inchangés | relevé avant / après, `cmp`, comparateur vu rouge | [E], confiance haute : ni le txt ni la voie txt ne changent |
| T6-b | Parité par préfixe, familles 1 à 5 (P1, P2, P3) : **140 / 140** au premier build | `every_admitted_case_equals_the_reference_prefix` (C-94) | [E], confiance haute : tout le fronton est B-1 (C-92), égal à l'octet sur le cas par défaut depuis T3 ; risque : une transcription de clé (couverte par T6-d) |
| T6-c | 54c − 6 parties de préfixe par cas (210, 318, 426, 534, 642) | assertion du test de parité | table de T0 [M] |
| T6-d | F-data : 93 clés scalaires, 2 suites, 1 polygone, drapeaux, 5 constructeurs : 140 / 140 ; `apexRise` réassocié rouge sur ≥ 1 cas (prévu : 20 à 80 sur 140) | test des blocs et du pied ; test de la réécriture | [E] : un quotient et un produit dans l'autre ordre changent l'arrondi d'une part notable des cas (`hautMur` 30, `architraveFaceHeight` 60) |
| T6-e | Pied au bit : 140 / 140, **48c − 8** relevés par cas ; N6 au bit toujours 140 | même test ; `…_red_at_the_bit` | [V par lecture] : même ancre |
| T6-f | N9 : P1 « sommets differents » sur **10 / 10** ; P2 et P3 rouges (instrument) | test ; instrument désactivé | [V par lecture] : même nombre de sommets, y de signe opposé, enroulement inversé, adresses |
| T6-g | N1a : P1 « sommets differents » 10 / 10 ; P2, P3 rouges | test ; instrument | [E] : mêmes pièces dans un autre ordre |
| T6-h | N1b : chargement admis ; dérivation refusée `ancre-absente`, sujet `en`, ligne de `Fronton --> temple.pediment(en) {` dans le texte muté, motif « lue avant sa liaison » | test de refus (C-67) | spécification §8.3, E4b, E14 [V] |
| T6-i | `tympanumFace` × (1 + 2⁻ᵏ), P1 sur les 10 cas : k = 23 : **5 à 10**, k = 20 : 10, k = 17 : 10 ; familles 1 à 4 : 0 pour chaque k ; P2, P3 verts. `apexRise` : mêmes ordres de grandeur. `rakingProjection` × (1 + 2⁻¹⁰) (clé non lue) : 0 / 10 | instrument `DISABLED_measure_pediment_mutation_diagnostics` | [E] : l'écart, environ 0,79 M × 2⁻²³, vaut quelques centièmes d'ulp `float` des y de 5 à 30 m ; environ 100 sommets du fronton en dépendent |
| T6-j | Mutations existantes inchangées sur le préfixe étendu : N2, marque d'angle, N4, N7b 10 / 10 ; N5 P3 seul 10 / 10 ; ordre, N6, N3 10 / 10 ; nu des métopes 10 / 0 / 10 (familles 1 à 4 / familles 1 et 2 / N3 sur 1 et 2) ; preuves 30, 40, 60, 140, 124, 60 | suite | [E] |
| T6-k | Dt-36 : `penteRampant` devient lu ; restent les 7 `let` de la cella | lecture du `.grammar` | [V] |
| T6-l | Code monument (`classical_*`) et bibliothèque `temple` non modifiés (sha256) : GLB d'opus non concernés ; seuls `grammar_doric_temple.grammar` et `tu_cgarchi_shape_grammar_doric_temple.cpp` changent | sha256 avant / après | — |
| T6-m | Noyau sans en-tête de domaine : 0, et 1 sur une copie altérée | grep | — |
| T6-n | `TU`, `cgarchi-cli`, `opus` compilent sans avertissement C ; suites ciblées et `TU` complet sans échec sur le binaire final, lancé depuis la racine ; `TU` : 3 791 + 5 = 3 796 tests | builds ; `TU.exe` | [E] |
| T6-o | Suite `doric_temple` : de 21,9 s (médiane) à **24 à 26 s** ; parité 140 cas + 0 à 0,5 s ; nouveaux tests : N9 et N1a 0,4 à 0,55 s chacun, N1b < 0,1 s, spécificité (30 dérivations) 1,2 à 1,5 s, réécriture d'`apexRise` (140 dérivations sans pièces) 0,6 à 0,7 s | temps gtest, médiane de 3 | [E] : mesures de T5 par dérivation ; trois pièces de fronton de plus par dérivation, 3 × 8,6 µs (§6.7.3) |

### 9.2 Builds neutralisés : prédictions, écrites avant ces builds

Chaque neutralisation est un build, suite `doric_temple` jouée seule, puis restauration par copie et
sha256 vérifié ; le script refuse de lancer la suite sur un build en échec.

| Id | Neutralisation | Rouges prévus | Verts prévus |
|---|---|---|---|
| NJ | test : `InPrefix` sans `RakingCornice` ni `Roof` (préfixe de T5) | parité du cas par défaut et 140 cas (assertion du nombre de parties) ; cas de mutation verts ; N5 ; N9, N1a, ordre, N6, N3, nu des métopes (première assertion), spécificité du fronton (première assertion) : 0 au lieu de 10 (P1 = « sommets : n au lieu de m ») | N2, marque d'angle, N4, N7b (prédicat `!p1.empty ()`) ; N1b ; blocs et pied ; tests au bit |
| NK | `.grammar` : pied du fronton en `hauteurColonne + kr.dessus` aux trois sites de `RampantsEtComble` | test des blocs et du pied (140 cas, « 3 pieds differents ») ; parité du cas par défaut et 140 cas sur une partie des cas (au plus 130 : à M = 0,7 l'écart vaut 0,04 ulp `float`) ; cas de mutation verts (≥ 1) ; N6 (motif : 4 sites seulement), N6 au bit (motif), N5, N9 et N1a selon la parité de base | N2, marque d'angle, N4, N7b ; `let`, krépis au bit |
| NL | `.grammar` : `rakingProjection = 1.0425 * M * (1 + 1 / 1024)` et provenance de `rakingHeights` `@H` → `@C` | test des blocs (140 cas, `pediment.rakingProjection` et `pediment.rakingHeights` seules) | parité 140 / 140 [H : clé et provenance sans effet géométrique ; réfutée si la parité rougit] et tous les autres |
| NM | test : (1) mutation de N1b réduite à l'identité ; (2) comparaison restreinte du fronton sans retrait de `RampantsEtComble` ni réduction de la référence ; (3) `BlockKeys` sans `pediment.apexRise` | (1) N1b (« derive ») ; (2) spécificité du fronton, deuxième assertion (10 au lieu de 0) ; (3) réécriture d'`apexRise` (0 cas) | les autres |

### 9.3 Fait

- `grammar_doric_temple.grammar` (C-91) : règle `Fronton`, constructeur `temple.pediment(en) { … } -> pd`
  avec les 7 clés du txt, appelée par l'axiome après `Entablement` ; règle `RampantsEtComble` (deux
  corniches rampantes et comble, pied `co.sommet`), appelée en dernier ; en-tête (étendue familles 1 à
  5, blocs, registre C-69 à C-97). Transcription contrôlée par `compare_block.py` (scratchpad) : bloc
  `pediment` du txt contre `Fronton` du `.grammar`, noms réécrits par la table de C-73 b, 7 clés,
  0 écart ; vu rouge (1 écart) sur une copie dont un terme de `rakingHeights` est altéré [M]. Aucun
  code C++ de `cgarchi` modifié : les terminaux `temple.pediment`, `temple.rakingCornice` et
  `temple.roofPocket` existaient depuis T2.
- `tu_cgarchi_shape_grammar_doric_temple.cpp` : préfixe étendu à `RakingCornice` et `Roof` (54c − 6,
  C-94) ; `EntablatureParts` (54c − 9), `WithoutPedimentPieces`, `RedCasesOnHead`,
  `RedCasesOnEntablature` ; `WithoutEntablaturePieces` retire aussi `RampantsEtComble` ; pieds de
  `rakingCornice` et `roofPocket` relevés (48c − 8, C-95) ; N6 aux sept sites ; F-data du bloc
  `pediment` (5 clés scalaires, 93 en tout ; `SameSeries` générique pour `rakingHeights` ;
  `SamePolygon` ; drapeaux `pediment` et `pedimentControls` ; 5 constructeurs, C-96). Nouveaux tests :
  `swapped_front_and_back_raking_cornices_are_red` (N9), `pediment_pieces_emitted_before_the_entablature_are_red`
  (N1a), `a_pediment_built_before_the_entablature_is_refused_at_its_line` (N1b),
  `a_tympanum_face_offset_is_red_on_the_pediment_only` (spécificité, C-97 c),
  `a_reassociated_apex_rise_is_red` (preuve rouge du F-data) ; instrument désactivé
  `DISABLED_measure_pediment_mutation_diagnostics`. L'instrument C-90
  (`DISABLED_measure_reference_without_pediment_and_cella`) compare désormais la référence réduite
  aux familles 1 à 4 de la référence complète (non joué au lot T6).

### 9.4 Mesures (MSVC, binaire final `TU.exe` sha256 `081785a4…`, lancé depuis la racine)

| Mesure | Résultat | Statut |
|---|---|---|
| Suite `doric_temple` | 28 / 28 sur trois exécutions | [M] |
| Parité par préfixe, familles 1 à 5 | 140 / 140 au premier build (P1, P2, P3), 54c − 6 parties | [M] |
| F-data (blocs, pied) | 140 / 140 ; 93 clés, 2 suites, 1 polygone, drapeaux, 5 constructeurs ; pied au bit, 48c − 8 relevés | [M] |
| `apexRise` réassociée | 32 cas rouges sur 140 | [M] |
| N9 | P1 « sommets differents » 10 / 10 ; P2 rouge (mêmes nombres de faces, indices différents), P3 rouge (adresse de la partie 54c − 9) ; familles 1 à 4 : 0 | [M] instrument |
| N1a | P1 « sommets differents » 10 / 10 ; P2, P3 rouges (adresse de la partie 26 à c = 4, 74 à c = 12) | [M] instrument |
| N1b | `ancre-absente`, sujet `en`, ligne de `Fronton --> temple.pediment(en) {`, motif « lue avant sa liaison » | [M] |
| `tympanumFace` × (1 + 2⁻ᵏ) | k = 23 : 6 / 10 ; k = 20 : 10 / 10 ; k = 17 : 10 / 10 ; P2, P3 verts ; familles 1 à 4 : 0 pour chaque k. Test à k = 20 | [M] instrument |
| `apexRise` × (1 + 2⁻ᵏ) | k = 23, 20, 17 : 10 / 10 ; P2, P3 verts ; familles 1 à 4 : 0 | [M] instrument |
| `rakingProjection` × (1 + 2⁻¹⁰), clé non lue (C-93) | 0 / 10 | [M] instrument |
| Mutations existantes sur le préfixe étendu | N2, marque d'angle, N4, N7b, N5, ordre, N6, N3, nu des métopes : vertes comme tests (valeurs attendues 10 / 10, 0, 10) ; preuves 30, 40, 60, 140 (N6 au bit), 124, 60 | [M] |
| Documents du txt | 157 / 157 égaux à l'octet (M 50, K 90, R 17) ; comparateur vu rouge sur un octet altéré | [M] |
| Sources | 224 sha256 : seuls `grammar_doric_temple.grammar` et le test changent ; aucun `classical_*` : GLB d'opus non concernés | [M] |
| Noyau | `#include.*(classical_|gothic_)` dans `shape_grammar_core*` : 0 ; 1 sur une copie altérée | [M] |
| Builds | `TU`, `cgarchi-cli`, `opus` sans avertissement C | [M] |

**Coût (Dt-37)** [M], médianes de trois exécutions, mémoire libre 2 112 à 2 864 Mio :

| | Avant (`TU_before_t6.exe`) | Après | Écart |
|---|---|---|---|
| Suite `doric_temple` | 21 868 ms (22 991, 21 868, 21 655) | 24 573 ms (25 224, 24 356, 24 573) | + 2 705 ms (+ 12 %) |
| Parité 140 cas | 13 577 ms | 13 430 ms | dans le bruit |
| N9 / N1a / N1b | — | 445 / 442 / 4 ms | |
| Spécificité du fronton (30 dérivations) | — | 1 465 ms | |
| `apexRise` réassociée (140 dérivations sans pièces) | — | 597 ms | |

Les trois pièces du fronton ne changent pas le temps d'une dérivation de façon mesurable (ordre,
N6, N3, nu des métopes : mêmes temps à ± 5 %) ; le surcoût est celui des cinq tests ajoutés (environ
2,95 s).

### 9.5 Prédictions contre mesures

| # | Prédit | Mesuré | Écart |
|---|---|---|---|
| T6-a | 157 / 157 | 157 / 157 | — |
| T6-b | 140 / 140 au premier build | 140 / 140 | — |
| T6-c | 54c − 6 | 54c − 6 (assertion verte sur 140 cas) | — |
| T6-d | 140 / 140 ; réécriture d'`apexRise` 20 à 80 | 140 / 140 ; 32 | — |
| T6-e | 140, 48c − 8 ; N6 au bit 140 | idem | — |
| T6-f | N9 10 / 10, P2 et P3 rouges | idem | — |
| T6-g | N1a 10 / 10, P2 et P3 rouges | idem | — |
| T6-h | refus `ancre-absente`, `en`, ligne, motif | idem | — |
| T6-i | `tympanumFace` 2⁻²³ : 5 à 10 ; 2⁻²⁰, 2⁻¹⁷ : 10 ; familles 1 à 4 : 0 ; `rakingProjection` 0 | 6 ; 10 ; 10 ; 0 ; 0 | — ; le premier build portait le test à 2⁻²³ en attente de l'instrument : rouge (6 au lieu de 10), facteur porté à 2⁻²⁰ |
| T6-j | mutations existantes inchangées | idem | — |
| T6-k | Dt-36 : restent les 7 `let` de la cella | idem [V] | — |
| T6-l | seuls les deux fichiers changent | idem | — |
| T6-m | 0 et 1 | 0 et 1 | — |
| T6-n | builds sans avertissement ; TU complet sans échec ; 3 796 tests | builds sans avertissement C ; `TU` complet depuis la racine (binaire final `081785a4…`) : 3 796 tests, 3 784 passés, 12 sautés (`ImportScad`, OpenSCAD absent), 0 échec, 37 désactivés, 446,5 s | — |
| T6-o | suite 24 à 26 s ; N9, N1a 0,4 à 0,55 s ; N1b < 0,1 s ; spécificité 1,2 à 1,5 s ; réécriture 0,6 à 0,7 s | 24,6 s ; 0,45 et 0,44 s ; 0,004 s ; 1,47 s ; 0,60 s | — |

**Builds neutralisés** (§9.2), chacun suivi d'une restauration par copie, sha256 vérifiés
(`8f018708…` pour le test, `a46196dd…` pour le `.grammar`) [M] :

| Id | Rouges mesurés | Écart à la prédiction |
|---|---|---|
| NJ | 11 : parité du cas par défaut et des 140 cas, cas de mutation verts, N5, ordre, N6, N3, nu des métopes, N9, N1a, nu du tympan | aucun |
| NK | 8 : blocs et pied (140 cas, « 3 pieds differents de entablatureFoot »), parité du cas par défaut et 140 cas (114 rouges, 26 verts), cas de mutation verts, N6 et N6 au bit (motif : 4 sites), N5, N9 (motif : l'appel `Front` avec `co.sommet` absent) | N9 rougit par son motif et non par la parité de base ; N1a reste vert (« sommets differents » sur tous les cas) |
| NL | 1 : blocs, 140 cas, `pediment.rakingProjection, pediment.rakingHeights` ; parité verte | aucun ; [H] de NL confirmée |
| NM | 4 : N1b (« derivation admise »), spécificité du fronton (10 au lieu de 0), réécriture d'`apexRise` (0 cas), `the_let_table_has_the_23_shared_keys` (92 au lieu de 93) | le dernier n'était pas prédit : le compte de `BlockKeys` est lui-même vérifié (oubli de prédiction, non de mesure) |

### 9.6 Non vérifié

- ci-linux (GCC `-O2`) : non joué ; la décision R-FMA de T6 (C-92) est [V] par lecture, aucune
  simulation `std::fma` n'ayant d'objet.
- GLB d'opus : non régénérés, aucun code monument modifié [M par sha256].
- L'instrument C-90 modifié n'a pas été rejoué.
- Les clés `rakingProjection`, `rakingHeights` et `sima` n'atteignent aucune géométrie (C-93, Dt-40) :
  leur transcription n'est vérifiée que par le F-data.

### 9.7 Points ouverts pour T7

- Les pièces de la cella suivent le fronton dans `BuildTempleMesh` : le préfixe de T7 sera le maillage
  entier ; `RoofPocketsOf` reste vide tant que ni intérieur ni plafonds ne sont posés (txt), et la
  grammaire passe `{}` au fronton.
- `RampantsEtComble` est la dernière règle de l'axiome ; la cella s'appellera après elle.
- Les 7 `let` de la cella restent non lus (Dt-36).
- Dt-37 : 24,6 s pour la suite `doric_temple` ; décision de T8.

## 10. Revue de T6 et lot T7 (2026-12-14)

### 10.0 Étape 0 : décision de l'utilisateur (U-18 du plan)

Inscrite avant tout code : plan (U-18, en-tête, pseudocode du §5 corrigé, journal §10), registre
(C-98 à C-105), dette (`debt_cgarchi.md` §9.10 : Dt-41 corrigée ; Dt-28, Dt-29, Dt-34, Dt-36, Dt-37,
Dt-38 mises à jour ; Dt-42).

**Lectures** [V] :

- `BuildTempleMesh` (`classical_temple.cpp`) : après le fronton, les pièces de la cella à translation
  nulle, adresse `TempleAddressOf (piece)`, dans l'ordre de `BuildGreekCellaPieces`, puis les colonnes
  des porches, `append (*pieces.porchColumn, c.x, c.y, c.z, {}, {PorchColumn, c.side, c.index})`,
  dans l'ordre de `CellaLayout::porchColumns`. La cella suit donc `RampantsEtComble`.
- `BuildMonumentMesh` (`classical_monument.cpp`) : `settings.cella = MonumentCellaSettings (data)` si
  `can (Cella)`, `settings.cella->porches = MonumentPorchSettings (data)` si `can (Porches)` (Dt-28) ;
  `LayoutCellaInTemple` (`LayoutGreekCella`, puis `RequireCellaInTemple`) avant toute pièce.
- `DoCella` (`shape_grammar_temple.cpp`) : bloc `columns` de l'objet `co`, bloc `cella` de l'appel,
  `MonumentCellaSettings`, porches toujours posés, `BuildGreekDoricColumnMesh` de la colonne des
  porches. `DoCellaPieces` : refus si `en` et `co` ne partagent pas l'objet de péristyle,
  `LayoutGreekCella`, `RequireCellaInTemple` avec l'entablement exigé (Dt-29), pièces, objet
  `cellaLayout`. `DoPorchAxes` : suite des axes `(c.x, c.y, c.z)` ; `DoPorchColumn` : la colonne,
  adresse `{PorchColumn, c.side, c.index}`.
- Translation : `MeshSink::Append` et `Accumulator::Append` écrivent `float (double (v) + t)` ;
  `Compose` depuis l'identité rend `t` exactement.
- Langage : un `each` ne donne ni indice ni champ de repère lisible (spécification §5, §6) : une
  colonne de porche seule ne peut être retirée par une mutation du texte (C-105 c).

**Détecteur des clés lues (C-88, C-101)** [M] : script `cella_keys.py` (scratchpad de la session) ;
champs de `struct MonumentCella` (`classical_monument.h`) contre les accès `c.<champ>` des corps de
`MonumentCellaSettings` et de `MonumentPorchSettings`, chaînes et commentaires retirés (les libellés
`"cella.<champ>"` ne comptent pas). Résultat : 32 champs, 32 lus, aucun non lu. **Contrôles** : copie
où la ligne de `thresholdProjection` devient une constante, et copie où seul l'accès
`c.porchColumnOffset` devient `c.porchColumnHeight` (libellé conservé) : chacune rend 31 lus et nomme
la clé non lue. Autres lecteurs du bloc, par recherche (`\.cella\.`, minorant) : aucun hors de
`classical_monument.cpp` dans `src/cgarchi` (la voie monument sans colonnes, `BuildMonumentMesh`
branche krépis, appelle les deux mêmes conversions).

**Décision R-FMA** (C-100) : aucune expression de la grammaire de T7 ne reproduit un calcul C++ de la
cella.

| Expression de la grammaire | Calcul C++ correspondant | Contraction possible côté C++ ? | Verdict |
|---|---|---|---|
| pied `co.sommet` passé à `cellaPieces` | `entablatureFoot` ; ne sert qu'à `RequireCellaInTemple` | non : une addition ; aucune géométrie | B-1 (ancre), égal au bit [M par C-103] |
| `temple.cellaPieces(ce, en, …)` | `LayoutGreekCella`, `BuildGreekCellaPieces` | dans le C++ commun ; mêmes fonctions exportées appelées hors ligne par les deux voies | B-1 |
| `temple.porchColumn(ce, p) @ p` | `BuildGreekDoricColumnMesh`, axes de `LayoutGreekCella`, `float (double (v) + t)` | maillage commun ; translation sans produit | B-1 |
| `temple.cella(co) { … }` | `MonumentCellaSettings` (aucune opération), `MonumentPorchSettings` (sommes, quotient, produits seuls) appelant `MonumentColumnSettings` (`foot - (steps - 1 - k) * stepRetreat`) | oui pour les annelets, dans le C++ des deux voies ; copie inlinable dans `BuildMonumentMesh` contre appel hors ligne (hypothèse intra-unité de C-83) | B-1 ; risque résiduel Dt-34 |
| 32 clés (`k * M`, `let`, `0.767 * (hautMur - hauteurSolNaos)`, `longueurStylobate / 2 - pteronAvant - 1.30 * M`, …) | évaluateur du txt, mêmes arbres | sans objet : même évaluateur des deux côtés | égal au bit [M par F-data, C-104] |

Aucune simulation `std::fma` n'a d'objet. Une simulation des annelets contractés porterait sur le C++
des deux voies (la référence elle-même), non sur une expression de la grammaire ; elle relève de
Dt-34 (non observable sans GCC).

**Relevé d'avant**, pris avant toute modification de code : binaire `TU_before_t7.exe`, copie de
`TU.exe` (sha256 `081785a4…`, binaire final de T6, construit après la dernière source modifiée :
07:02:44 contre 07:02:26), dans le répertoire de ses DLL ; 157 documents du txt (M 50, K 90, R 17)
par `DISABLED_write_the_derived_documents` ; sha256 des 224 sources `src/cgarchi/*.{h,cpp}`,
`grammar_doric_temple.*` et `test/tu_cgarchi_*`. Suite `TEST_cgarchi_shape_grammar_doric_temple` sur
ce binaire : trois exécutions (§10.4).

### 10.1 Prédictions, écrites avant le premier build

| # | Prédiction | Instrument | Appui |
|---|---|---|---|
| T7-a | 157 / 157 documents du txt inchangés | relevé avant / après, `cmp` | [E], confiance haute : ni le txt ni la voie txt ne changent |
| T7-b | Parité du maillage entier (P1, P2, P3) : **140 / 140** au premier build, `in_antis` comme `aucune` | `every_admitted_case_equals_the_reference_mesh` (C-102) | [E], confiance haute : la cella est B-1 (C-100), égale à l'octet sur le cas par défaut depuis T3 ; risque : une transcription de clé (T7-d) |
| T7-c | Parties : 54c − 6 (`aucune`), 54c + 13 (`in_antis`) | assertion du test de parité | table de T0 [M] |
| T7-d | F-data : 125 clés scalaires, 2 suites, 1 polygone, drapeaux, 6 ou 5 constructeurs : 140 / 140 ; `lintelHeight` distribuée rouge sur **15 à 50** des 70 cas `in_antis` | test des blocs et du pied ; test de la réécriture | [E] : deux produits et une différence contre une différence et un produit |
| T7-e | Pied au bit : 140 / 140, 48c − 7 relevés (`in_antis`), 48c − 8 (`aucune`) ; N6 au bit 140 (huit sites) | même test ; `…_red_at_the_bit` | [V par lecture] : même ancre |
| T7-f | Revue de T6, LOW-1 : N1a et N9 verts sous les nouveaux prédicats, 10 / 10 | tests | [M] : motifs relevés par l'instrument de T6 (§9.4) |
| T7-g | LOW-2 : nu du tympan 2⁻²² : 8 à 10, 2⁻²¹ : 10 ; nu des métopes 2⁻²² : 1 à 5, 2⁻²¹ : 3 à 8, 2⁻¹⁹ : 7 à 10, 2⁻¹⁸ : 9 à 10 ; facteurs des tests portés au plus grand exposant rouge sur 10 / 10 | instruments `DISABLED_measure_entablature_mutation_diagnostics`, `DISABLED_measure_pediment_mutation_diagnostics` | [E] : interpolation des mesures de T5 et T6 |
| T7-h | N1c : `VerticesMoved` et P3 « partie 54c − 9 : adresse » sur 10 / 10 | test | [V par lecture] : mêmes pièces, ordre changé à la première corniche rampante |
| T7-i | Colonnes des porches retirées (texte) : 10 / 10, P3 « parties : 54c + 9 au lieu de 54c + 13 » ; une colonne retirée (bibliothèque) : 10 / 10, P3 « parties : 54c + 12 au lieu de 54c + 13 » | tests | [V par lecture] |
| T7-j | `thresholdProjection` × (1 + 2⁻ᵏ), P1 sur 10 : k = 23 : 0 à 4 ; k = 20 : 4 à 10 ; k = 17 : 10 ; familles 1 à 5 : 0 ; P2, P3 verts ; nu du tympan (2⁻²⁰) sur les familles 1 à 5 des cas `in_antis` : 10 / 10 | instrument `DISABLED_measure_cella_mutation_diagnostics` ; test | [E] : l'écart vaut 0,726 M × 2⁻ᵏ, contre un ulp `float` des abscisses du seuil (de 3 à 30 m) |
| T7-k | Dt-36 levée : les 23 `let` de PO-7 sont lus | lecture du `.grammar` | [V] |
| T7-l | Code monument (`classical_*`) et bibliothèque `temple` non modifiés : seuls `grammar_doric_temple.grammar` et `tu_cgarchi_shape_grammar_doric_temple.cpp` changent ; GLB d'opus non concernés | sha256 avant / après | — |
| T7-m | Noyau sans en-tête de domaine : 0, et 1 sur une copie altérée | grep | — |
| T7-n | `TU`, `cgarchi-cli`, `opus` compilent sans avertissement C ; suites ciblées et `TU` complet sans échec, depuis la racine ; `TU` : 3 796 + 5 = 3 801 tests, 38 désactivés | builds ; `TU.exe` | [E] |
| T7-o | Suite `doric_temple` : de 26 s (médiane d'avant) à **30 à 34 s** ; parité 140 cas + 0,5 à 1,5 s (cella dérivée dans 70 cas) ; blocs et pied + 0,2 à 0,5 s (pièces de la cella construites dans la dérivation sans pièces) ; nouveaux tests 3 à 6 s, dont les références `in_antis` des cas de mutation de la cella (10 constructions complètes) | temps gtest, médiane de 3 | [E] : mesures de T6 par dérivation |
| T7-p | Dt-28, Dt-29 : constat seul ; « aucune » exprimée par deux gardes faux ; maillage entier égal dans les deux cas (T7-b) | lecture ; parité | [V] |

### 10.2 Builds neutralisés : prédictions, écrites avant ces builds

Chaque neutralisation est un build, suite `doric_temple` jouée seule, puis restauration par copie et
sha256 vérifié ; le script refuse de lancer la suite sur un build en échec.

| Id | Neutralisation | Rouges prévus | Verts prévus |
|---|---|---|---|
| NA | test : référence réduite aux familles 1 à 5 (`InPrefix` de T6) | parité du cas par défaut et 140 cas (assertion du nombre de parties sur les 70 cas `in_antis`) ; N1c, colonnes retirées (texte, bibliothèque), spécificité de la cella (P3 « parties : 54c + 13 au lieu de 54c − 6 » ou P1 sur le nombre de sommets) | toutes les mutations sur cas `aucune` ; blocs et pied ; tests au bit |
| NB | `.grammar` : pied de `cellaPieces` en `hauteurColonne + kr.dessus` | blocs et pied (70 cas, « 1 pieds differents ») ; N6 et N6 au bit (motif : 7 sites au lieu de 8) | parité 140 / 140 [H : le pied de la cella ne touche aucun sommet ; réfutée si la parité rougit] ; toutes les autres mutations |
| NC | `.grammar` : `porchColumnOffset = 0.2 * porteeMur * (1 + 1 / 1024)` | blocs (70 cas, `cella.porchColumnOffset`) ; parité du cas par défaut et des 140 cas (70 cas `in_antis`) ; N1c et colonnes retirées selon la parité de base (P1 ou motifs) ; spécificité de la cella (première assertion : la base n'est plus verte) | mutations sur cas `aucune` ; pied |
| ND | test : (1) textes de N1a et de N9 remplacés par le pied du fronton sans arrondi `float` aux trois sites de `RampantsEtComble` (type NK) ; (2) filtre de la colonne de porche sans effet ; (3) comparaison restreinte de la cella sans retrait de `MursEtPorches` ni réduction ; (4) `BlockKeys` sans `cella.lintelHeight` | (1) N1a et N9 (0 au lieu de 10 : P3 vide) ; (2) une colonne retirée (0) ; (3) spécificité de la cella, deuxième assertion (10 au lieu de 0) ; (4) réécriture de `lintelHeight` (0 cas) et compte de `BlockKeys` (124) | les autres |
| NE | `.grammar` : pied du fronton sans arrondi `float` aux trois sites de `RampantsEtComble` (NK de T6, lecture littérale de la consigne LOW-1) | blocs et pied (« 3 pieds differents ») ; parité sur une partie des cas ; mutations dont la base rougit ; N6 (motif) ; **N9** rouge par son motif (le texte échangé n'est plus trouvé) ; N1a **vert** [E : sous NK, N1a échange toujours l'ordre, le motif P3 « partie 6c + 2 : adresse » ne dépend pas du pied] | N2, marque d'angle, N4, N7b ; `let`, krépis au bit |
| NF | test, écrite après les mesures LOW-2 (§10.5) et avant ce build : dénominateurs des trois mutations propres portés un pas plus bas (métopes 2⁻¹⁹, tympan 2⁻²², seuil 2⁻¹⁹) | nu des métopes (9 au lieu de 10), nu du tympan (8 ; et le contrôle de la cella si le tympan à 2⁻²² y est sous 10), seuil (7) ; contrôle des métopes dans le test du tympan (9) | les autres |

### 10.3 Fait

- `grammar_doric_temple.grammar` (C-99) : règle `Cella`, garde `cella == "in_antis"`, constructeur
  `temple.cella(co) { … } -> ce` avec les 32 clés du txt, appelée par l'axiome après `Fronton` ; règle
  `MursEtPorches`, même garde, `temple.cellaPieces(ce, en, co.sommet) -> cl` puis
  `each p in temple.porchAxes(cl) : temple.porchColumn(ce, p) @ p`, appelée en dernier ; en-tête
  (étendue : le temple entier du txt ; blocs ; registre C-69 à C-105). Transcription contrôlée par
  `compare_cella_block.py` (scratchpad) : bloc `cella` du txt contre le bloc de `Cella`, noms réécrits
  par la table de C-99, clé source d'un `let` comparée par l'expression de ce `let` ; 32 clés, 0 écart ;
  vu rouge sur trois copies altérées : `lintelHeight` distribuée (1 écart), `let hauteurSolNaos`
  écrit `0.590 * M` (1 écart, par la clé source), provenances `@H` changées en `@C` (26 écarts) [M].
  Aucun code C++ de `cgarchi` modifié : les terminaux `temple.cella`, `temple.cellaPieces`,
  `temple.porchAxes` et `temple.porchColumn` existaient depuis T2.
- `tu_cgarchi_shape_grammar_doric_temple.cpp` : la référence est le maillage entier (C-102 :
  `ReferenceOf` prend toutes les parties et refuse des parties qui ne couvrent pas le maillage ;
  `MeshParts (c)` = 54c − 6, + 19 avec la cella ; tests de parité renommés
  `…_equals_the_reference_mesh`) ; `RedCasesOfTree`, `RedCasesByCase` (prédicat qui lit le cas,
  C-98), `CellaMutationCases`, `WithoutCellaPieces`, `PedimentParts`, `RedCellaCasesOnPediment` ;
  `WithoutEntablaturePieces` et `WithoutPedimentPieces` retirent aussi `MursEtPorches` ; pied de
  `cellaPieces` relevé (le terminal rend un objet : il s'exécute après le relevé, C-103) ; N6 aux huit
  sites ; F-data du bloc `cella` (32 clés, 125 en tout ; constructeurs 6 ou 5 ; drapeaux `cella`,
  `cellaControls`, C-104). Revue de T6 : prédicats de N9 et N1a liés au motif P3 (C-98).
  Nouveaux tests : `cella_pieces_emitted_before_the_pediment_are_red` (N1c),
  `missing_porch_columns_are_red`, `a_missing_porch_column_is_red` (bibliothèque `WithoutOnePorchColumn`,
  sortie `Dropping`), `a_threshold_projection_offset_is_red_on_the_cella_only` (spécificité),
  `a_distributed_lintel_height_is_red` (preuve rouge du F-data) ; instrument désactivé
  `DISABLED_measure_cella_mutation_diagnostics` ; instruments de l'entablement et du fronton étendus
  aux exposants intermédiaires (LOW-2).
- Après les mesures LOW-2 (§10.5) : dénominateurs nommés `kMetopeFaceOffset` (2¹⁸),
  `kTympanumFaceOffset` (2²¹) et `kThresholdProjectionOffset` (2¹⁸) ; commentaires des trois tests de
  spécificité réécrits en « plus petit écart de la grille 2⁻²³ à 2⁻¹⁷ (pas de 2) rouge sur les 10 cas ».

### 10.4 Interruption du 2026-12-14 : suites différées

Mesuré [M] :

- Builds : `TU`, `cgarchi-cli` et `opus` compilent sans erreur ni avertissement C, sources de T7
  comprises.
- Sources : sur les 224 sha256 du relevé d'avant, seuls `grammar_doric_temple.grammar` et
  `tu_cgarchi_shape_grammar_doric_temple.cpp` changent ; aucun `classical_*` ni bibliothèque `temple` :
  GLB d'opus non concernés.
- Noyau : `#include.*(classical_|gothic_)` dans `shape_grammar_core*` : 0 ; 1 sur une copie altérée.
- Détecteur des clés de la cella (§10.0) et comparateur de transcription (§10.3), contrôles compris.
- Suite `doric_temple` sur `TU_before_t7.exe` : une exécution, 28 / 28, 26 292 ms, dont parité
  14 751 ms (mémoire libre 2 389 Mio).

**Différé au 2026-12-15** : la mémoire libre est restée entre 1 150 et 1 800 Mio pendant trois attentes de
10 minutes (seuil de lancement : 2 100 Mio) ; aucune suite n'a été lancée sur le binaire de T7. Les
prédictions T7-a à T7-k, T7-n (exécution), T7-o, les builds neutralisés NA à NE, les mesures LOW-2
(exposants intermédiaires) et le coût (Dt-37) restent à confronter ; les deux exécutions de
référence manquantes d'avant aussi. Le binaire d'avant `TU_before_t7.exe` a été conservé pour cette
reprise ; les 157 documents d'avant sont dans la scratchpad de la session.

### 10.5 Mesures (MSVC, 2026-12-15, binaire final `TU.exe` sha256 `37d7665d…`, lancé depuis la racine)

Reprise : sources vérifiées par sha256 (`7723810…` pour le `.grammar`, `909806a…` pour le test avant
LOW-2), binaire à jour. Mémoire libre avant chaque lancement : 2 871 à 3 806 Mio. Sources livrées :
`.grammar` `7723810…`, test `d6133a6c…` (après l'ajustement LOW-2).

| Mesure | Résultat | Statut |
|---|---|---|
| Suite `doric_temple` | 33 / 33 au premier build (avant LOW-2), puis 33 / 33 sur le binaire final, trois exécutions | [M] |
| Parité du maillage entier | 140 / 140 au premier build (P1, P2, P3) ; parties 54c − 6 (`aucune`) et 54c + 13 (`in_antis`) | [M] |
| F-data (blocs, pied) | 140 / 140 ; 125 clés, 2 suites, 1 polygone, drapeaux, 6 ou 5 constructeurs ; pied au bit, 48c − 7 ou 48c − 8 relevés | [M] |
| `lintelHeight` distribuée | 10 cas rouges sur 70 | [M] |
| N9, N1a (prédicats liés au motif P3) | 10 / 10 chacun | [M] |
| N1c | P1 « sommets differents » et P3 « partie 54c − 9 : adresse » 10 / 10 ; familles 1 à 5 : 0 | [M] |
| Colonnes des porches retirées (texte) ; une colonne retirée (bibliothèque) | 10 / 10 chacune, P3 « parties : 54c + 9 au lieu de 54c + 13 », puis « 54c + 12 au lieu de 54c + 13 » | [M] |
| `thresholdProjection` × (1 + 2⁻ᵏ), k = 23 … 17 | 2, 3, 4, 6, 7, 10, 10 sur 10 ; familles 1 à 5 : 0 pour chaque k. Test à k = 18 ; contrôle (nu du tympan sur les familles 1 à 5 des cas `in_antis`) : 10 / 10 | [M] instrument |
| LOW-2, nu des métopes, k = 23 … 17 | 1, 1, 4, 7, 9, 10, 10 sur 10 ; familles 1 et 2 : 0. Test porté de k = 17 à **k = 18** | [M] instrument |
| LOW-2, nu du tympan, k = 23, 22, 21, 20, 17 | 6, 8, 10, 10, 10 sur 10 ; familles 1 à 4 : 0. Test porté de k = 20 à **k = 21** | [M] instrument |
| Mutations existantes | inchangées (vertes comme tests ; preuves 30, 40, 60, 32, 140, 124, 60) | [M] |
| Documents du txt | 157 / 157 égaux à l'octet (M 50, K 90, R 17) ; comparateur vu rouge sur un octet ajouté | [M] |
| Sources | 224 sha256 : seuls `grammar_doric_temple.grammar` et le test changent ; aucun `classical_*` : GLB d'opus non concernés | [M] |
| Noyau | 0 ; 1 sur une copie altérée | [M] |
| Builds | `TU`, `cgarchi-cli`, `opus` sans avertissement C | [M] |
| Suites ciblées `TEST_cgarchi_shape_grammar_*:TEST_cgarchi_temple_grammar*` | 234 / 234, 7 suites, 60,8 s | [M] |
| `TU` complet, depuis la racine | 3 801 tests, 3 789 passés, 12 sautés (`ImportScad`, OpenSCAD absent), 0 échec, 38 désactivés, 449,6 s | [M] |

**Coût (Dt-37)** [M], trois exécutions alternées avant / après dans la même session :

| | Avant (`TU_before_t7.exe`) | Après | Écart |
|---|---|---|---|
| Suite `doric_temple` | 24 236 ms (24 395, 24 166, 24 236) | 29 453 ms (29 245, 29 453, 29 750) | + 5 217 ms (+ 21 %) |
| Parité 140 cas | 13 263 ms | 13 727 ms | + 0,46 s (cella dérivée dans 70 cas) |
| Blocs et pied (140 dérivations sans pièces) | 613 ms | 776 ms | + 0,16 s (pièces de la cella construites) |
| N1c / colonnes retirées / une colonne / spécificité de la cella / linteau | — | 1 083 / 458 / 485 / 1 531 / 434 ms | ≈ 4,0 s |

La première exécution d'avant, prise le 2026-12-14 dans une autre session, valait 26 292 ms : seules
les exécutions alternées sont comparées.

### 10.6 Prédictions contre mesures

| # | Prédit | Mesuré | Écart |
|---|---|---|---|
| T7-a | 157 / 157 | 157 / 157 | — |
| T7-b | 140 / 140 au premier build | 140 / 140 | — |
| T7-c | 54c − 6, 54c + 13 | idem | — |
| T7-d | 140 / 140 ; linteau distribué 15 à 50 sur 70 | 140 / 140 ; **10** | sous la fourchette : le produit d'une différence et la différence de deux produits arrondissent pareil plus souvent qu'estimé ; le test n'exige que ≥ 1 |
| T7-e | 140, 48c − 7 / 48c − 8 ; N6 au bit 140 | idem | — |
| T7-f | N1a, N9 10 / 10 | idem | — |
| T7-g | tympan 2⁻²² 8 à 10, 2⁻²¹ 10 ; métopes 2⁻²² 1 à 5, 2⁻²¹ 3 à 8, 2⁻¹⁹ 7 à 10, 2⁻¹⁸ 9 à 10 | 8, 10 ; 1, 4, 9, 10 | — |
| T7-h | N1c 10 / 10 | idem | — |
| T7-i | 10 / 10 et 10 / 10, motifs P3 | idem | — |
| T7-j | k = 23 : 0 à 4, k = 20 : 4 à 10, k = 17 : 10 ; familles 1 à 5 : 0 ; contrôle 10 | 2, 6, 10 ; 0 ; 10 | — ; k = 18 retenu (10 / 10) |
| T7-k | Dt-36 levée | idem [V] | — |
| T7-l | seuls les deux fichiers changent | idem | — |
| T7-m | 0 et 1 | 0 et 1 | — |
| T7-n | builds sans avertissement ; 3 801 tests, 38 désactivés, 0 échec | idem | — |
| T7-o | suite 30 à 34 s ; parité + 0,5 à 1,5 s ; blocs + 0,2 à 0,5 s ; nouveaux tests 3 à 6 s | 29,5 s ; + 0,46 s ; + 0,16 s ; 4,0 s | suite, parité et blocs juste sous la fourchette : la référence d'avant valait 24,2 s dans cette session, non 26 s |
| T7-p | « aucune » par deux gardes faux ; maillage entier égal dans les deux cas | idem (70 + 70 cas) | — |

**Builds neutralisés** (§10.2), chacun suivi d'une restauration par copie, sha256 vérifiés
(`7723810…`, `d6133a6c…`) [M] :

| Id | Rouges mesurés | Écart à la prédiction |
|---|---|---|
| NA | 6 : parité du cas par défaut et des 140 cas (assertion du nombre de parties au premier cas `in_antis`), N1c, colonnes retirées (texte, bibliothèque), spécificité de la cella | aucun |
| NB | 3 : blocs et pied (70 cas, « 1 pieds differents de entablatureFoot »), N6 et N6 au bit (motif : 7 sites au lieu de 8) ; parité verte | aucun ; [H] de NB confirmée : le pied de la cella ne touche aucun sommet, seul C-103 le voit |
| NC | 4 : blocs (70 cas, `cella.porchColumnOffset`), parité du cas par défaut et des 140 cas (70 rouges), réécriture du linteau (les cas portent deux clés différentes, le test exige `cella.lintelHeight` seule) | linteau rouge, non prédit (le test est strict sur la clé, voulu) ; spécificité de la cella **verte**, prédite rouge : sa première assertion (`OnlyVerticesMoved`) reste vraie quand la base ne fait que déplacer des sommets, et la comparaison restreinte ne voit pas la cella ; N1c et colonnes retirées verts (motifs P3 inchangés, P1 non vide) |
| ND | 6 : N1a et N9 (0 au lieu de 10 : P3 vide sous le texte NK), une colonne retirée (0), spécificité de la cella (deuxième assertion, 10 au lieu de 0), linteau (0 cas), compte de `BlockKeys` (124) | aucun |
| NE | 10 : blocs et pied (140 cas, « 3 pieds differents »), parité (cas par défaut, 140 cas), cas de mutation verts, N5, N6 et N6 au bit (motif), **N9** (motif et prédicat), spécificité de la cella (deuxième assertion : la base restreinte diffère) ; **N1a vert** | aucun sur N9 et N1a : la lecture littérale de la consigne LOW-1 (N1a rouge sous NK) ne tient pas, ND (1) est la preuve discriminante |
| NF | 3 tests : nu des métopes (9), nu du tympan (8, et son contrôle des métopes 9), seuil (7, et son contrôle du tympan 8) | aucun |

### 10.7 Non vérifié

- ci-linux (GCC `-O2`) et `ci-linux-clang-fma` (Clang `-O2 -march=x86-64-v3 -ffp-contract=fast`,
  suites `^TEST_cgarchi_`) : non joués ; la décision R-FMA de T7 (C-100) est [V] par lecture ;
  l'hypothèse intra-unité des annelets (Dt-34) n'est observable ni sans GCC ni sans un processeur et
  un compilateur qui contractent ; sa levée attend le statut des deux jobs (revue de T7, U-19).
- GLB d'opus : non régénérés, aucun code monument modifié [M par sha256].
- Les instruments C-90 et `DISABLED_measure_entablature_mutations` n'ont pas été rejoués.
- Le critère du plan (« on retire une colonne de porche ») est vérifié par un filtre de la
  bibliothèque du test, non par une mutation du texte (C-105 c, Dt-42).

### 10.8 Points ouverts pour T8

- Ordre des refus : la grammaire valide la cella dans `cellaPieces`, après les pièces du fronton ;
  la voie monument la valide avant toute pièce (`LayoutCellaInTemple`). Sans effet sur la parité ; à
  examiner pour P5 si un cas refusé porte deux fautes.
- Dt-37 : 29,5 s pour la suite `doric_temple` ; décision de T8.
- Dt-28, Dt-29 : constatées, non tranchées.
- Une mutation de parité dont la base ne fait que déplacer des sommets laisse `OnlyVerticesMoved`
  vrai (NC) : les tests de spécificité ne protègent leur première assertion que si la parité de base
  est verte, ce que le test de parité garantit séparément.

## 11. Revue de T7 et lot T8 (2026-12-15)

### 11.0 Étape 0 : décision de l'utilisateur (U-19 du plan)

Inscrite avant tout code : plan (U-19, en-tête, journal §10), registre (C-100 précisée, C-106 à
C-111), document d'exécution (§1, §7.5 et §10.7 pour MEDIUM-2, cette section), dette
(`debt_cgarchi.md` §9.11 : Dt-28, Dt-29, Dt-34, Dt-37, Dt-42).

**Lectures** [V] :

- `DoCella` / `DoCellaPieces` (`shape_grammar_temple.cpp`) : la cella n'est validée que par
  `cellaPieces` (`LayoutGreekCella` puis `RequireCellaInTemple` avec l'entablement), appelée par
  `MursEtPorches`, en dernier dans l'axiome. La voie monument valide la cella dans `LayoutWithColumns`
  (`LayoutCellaInTemple`), avant toute pièce.
- `detail::RequireCellaInTemple` (`classical_temple.cpp`) : branche 1, contact avec une colonne du
  péristyle (lit `l.columns`, `l.columnExtents`, `l.cornerColumnExtents`, toutes dans `co.layout`) ;
  branches 2 et 3 seulement si l'entablement et ses mesures sont donnés (face intérieure de l'anneau,
  dessus de l'entablement, qui lit aussi `l.entablatureFoot`). `LayoutGreekCella` lit les réglages de
  la cella (porches compris) et la krépis (`co.krepis->layout`). D'où C-107 : `LayoutGreekCella` et
  la branche 1 passent dans `temple.cella(co)`, les branches 2 et 3 restent dans `cellaPieces`.
- Tests de T3 (`tu_cgarchi_shape_grammar_temple.cpp`) qui atteignent ces contrôles :
  `cella_pieces_refuse_a_toichobate_off_the_stylobate` (`longWallSpan` 12) et
  `cella_pieces_refuse_a_toichobate_touching_a_column` (`toichobateOverhang` 2,3) ; leur sujet change.
  Les tests de la face intérieure (`innerFace` 3), du dessus (`wallTop` 20) et des deux objets de
  péristyle gardent `temple.cellaPieces`.
- CI (`.github/workflows/build.yml`, `CMakePresets.json`) : `ci-linux` et `ci-windows-release`
  exécutent tous les tests ; `ci-linux-clang-fma` les suites `^TEST_cgarchi_` ; `ci-linux-asan`
  (à la demande, `workflow_dispatch`) et `ci-windows-debug` écartent le label `slow`
  (`test/slow_tests.cmake`). Chaque test gtest est un test CTest distinct (`gtest_discover_tests`),
  exécuté en parallèle (`-j`). D'où C-110 : une suite distincte, sans label `slow`, ne retire rien à
  aucun job.
- `cgarchi-cli temple` (`cgarchi-cli/main.cpp`) : `scale (1000.0f)` puis `BuildCreaseSplitMesh`,
  `MeshIO::export_glb` ; aucun test ne lance la CLI (recherche de `cgarchi-cli` dans `test/`).
- P5 : les deux voies lisent les paramètres par la même fonction (`ParameterValue`,
  `shape_grammar_core_expr.cpp`), d'où les mêmes catégories de type et de domaine ; les contraintes
  `require` portent leur sujet dans la grammaire.

**Relevé d'avant**, pris avant toute modification de code : `TU_before_t8.exe`, copie de `TU.exe`
(sha256 `37d7665d…`, binaire final de T7, plus récent que toute source) ; 157 documents du txt
(M 50, K 90, R 17) par `DISABLED_write_the_derived_documents` ; sha256 de 226 sources
(`src/cgarchi/*.{h,cpp}`, `grammar_doric_temple.*`, `test/tu_cgarchi_*`, `test/slow_tests.cmake`,
`cgarchi-cli/main.cpp`). Suite `doric_temple` sur ce binaire, première exécution (mémoire libre
2 186 Mio) : 33 / 33, parité 15 395 ms, les 32 autres tests 18 115 ms ; les 17 tests qui dérivent
des maillages et les comparent à la référence (mutations) totalisent 13 573 ms, les 6 parcours des
140 cas sans pièces (F-data, pied, réécritures) 4 365 ms.

**Ce que T8 ne fait pas** : Dt-28 et Dt-29 (porches toujours posés, entablement exigé par
`cellaPieces`) sont hors périmètre (U-19 c) ; aucune empreinte n'est figée (T9) ; aucune exposition
MCP ni maker.

### 11.1 Prédictions, écrites avant le premier build

| # | Prédiction | Instrument | Appui |
|---|---|---|---|
| T8-a | 157 / 157 documents du txt inchangés | relevé avant / après, `cmp` | [E], confiance haute : ni le txt ni sa voie ne changent ; l'en-tête partagé de R reprend la table à l'identique |
| T8-b | Parité 140 / 140 (P1, P2, P3) sur le maillage entier | test long | [V par lecture] : `LayoutGreekCella` reçoit les mêmes entrées dans `temple.cella` que dans `cellaPieces` |
| T8-c | MEDIUM-1 : les trois bases vertes (0 cas) ; sous NG, le test du seuil rouge par sa base (10 cas au lieu de 0), métopes et tympan verts (cas sans cella) | tests ; build NG | [V par lecture] |
| T8-d | LOW-3 : test de contiguïté vert ; rouge sous NH ; aucune des 140 références ne lève | test ; build NH ; parité | [V par lecture] : `Accumulator::Append` écrit les plages bout à bout |
| T8-e | Piste 1 : suite longue plus rapide de **0,8 à 1,5 s** (les deux premiers tests de mutation, qui construisent les 20 références, ne les construisent plus) | temps gtest, un processus, médiane de 3 | [E] : 20 constructions à 40-70 ms |
| T8-f | Dt-37 : suite `TEST_cgarchi_shape_grammar_doric_temple` (courte) **4 à 8 s** ; suite longue 30 à 37 s ; parité des 140 cas 13 à 16 s | temps gtest, médiane de 3 | [E] : 4,5 s mesurées hors parité et mutations, plus les 140 documents du cache (premier utilisateur) et les nouveaux tests (< 0,5 s) |
| T8-g | P5 : 17 / 17 sur les deux voies, mêmes catégorie et sujet ; `module = nan` en `parametre-type` sur les deux | test | [V par lecture] : même `ParameterValue` |
| T8-h | N8 : sans le `require`, `colonnes = 5` est admis par l'instanciation **et** la dérivation (issue « accepte ») | test | [E], confiance moyenne : aucun terminal ne lit la parité des colonnes ; risque : un refus `primitive` de la cella ou des porches sur un nombre impair |
| T8-i | Cella (C-107) : au build B1 (tests seuls, code d'avant), le nouveau test de la grammaire et les deux tests de T3 renommés **rouges** (sujet `temple.cellaPieces`, puits non vide) ; verts au build suivant ; motif égal à celui de `BuildMonumentMesh` | tests | [V par lecture] |
| T8-j | CLI : P4, 3 / 3 GLB égaux à l'octet à `temple` ; refus : code 1, JSON `primitive` / `temple.cella`, aucun fichier ; le contrôle d'absence vu rouge sur une sortie admise | script | [V par lecture] : même maillage (P1, P2), même mise à l'échelle et même sérialisation |
| T8-k | Sensibilité à 1 ulp `double` (C-111) : **0 à 10** cas rouges sur 50 (plan : moins de 50) | instrument | [E] : un écart relatif de 2⁻⁵² est absorbé par l'arrondi `float` sauf aux sommets proches d'une frontière d'arrondi |
| T8-l | Code monument (`classical_*`) non modifié : GLB d'opus non concernés ; noyau sans en-tête de domaine : 0, 1 sur une copie altérée | sha256 ; grep | — |
| T8-m | `TU`, `cgarchi-cli`, `opus` sans avertissement C ; `TU` complet sans échec, depuis la racine : 3 801 + 4 = **3 805** tests, 39 désactivés | builds ; `TU.exe` | décompte des tests ajoutés |
| T8-n | Temps de la parité (140 cas) sous MSVC Release : 13 à 16 s ; sous ASan : non mesurable localement | temps gtest | [E] |

### 11.2 Builds de preuve : prédictions, écrites avant ces builds

Chaque neutralisation est un build, suite jouée seule, puis restauration par copie et sha256 vérifié.

| Id | Contenu | Rouges prévus | Verts prévus |
|---|---|---|---|
| B1 | tests, en-tête partagé et CLI à leur état final ; `DoCella` encore d'avant (premier build) | nouveau test de la grammaire (sujet `temple.cellaPieces`, pièces émises) ; deux tests de T3 renommés (sujet) | tous les autres, dont P5, N8, contiguïté, bases de MEDIUM-1 |
| NG | `.grammar` : `porchColumnOffset = 0.2 * porteeMur * (1 + 1 / 1024)` | test du seuil (base : 10 au lieu de 0) ; parité (70 cas `in_antis`), blocs (`cella.porchColumnOffset`), linteau ; N1c et colonnes retirées selon la base | métopes, tympan (cas sans cella), P5, N8 |
| NH | test : `ReferenceOf` sans le contrôle de contiguïté | test de contiguïté (les deux altérations admises) | tous les autres |
| NI | `.grammar` : la ligne `require colonnes % 2 == 0 …` retirée | P5 (4 cas : `colonnes` 5, 7, 9, 11, issue « accepte ») ; N8 (motif du `require` introuvable) | parité, mutations ; N1b (ligne recalculée) |

### 11.3 Fait

- **Revue de T7** (C-106), `tu_cgarchi_shape_grammar_doric_temple.cpp` : bases vertes en tête des
  trois tests de spécificité (MEDIUM-1) ; `ReferenceOf` refuse des plages non contiguës, motifs nommés
  `kPartsNotContiguous` et `kPartsNotCovering`, test
  `the_reference_refuses_parts_that_are_not_contiguous` (une partie décalée d'un sommet, puis d'une
  face, la dernière inchangée ; une partie de moins) (LOW-3) ; l'instrument de la cella cite
  `kTympanumFaceOffset`, libellé 2⁻²¹ (LOW-1) ; `the_key_tables_have_their_sizes` (LOW-2) ; parité des
  140 cas avec les 20 références des cas de mutation gardées par `CachedReference` (piste 1).
  MEDIUM-2 : C-100, §7.5, §10.7 et Dt-34 (aucun code).
- **Validation de la cella dans son constructeur** (C-107), `shape_grammar_temple.cpp` : `DoCella`
  calcule `LayoutGreekCella` puis `detail::RequireCellaInTemple (…, co.layout, nullptr, nullptr)`
  avant de construire la colonne des porches (ordre de la voie monument : disposition avant pièces) ;
  `CellaObject` garde la disposition ; `DoCellaPieces` la reprend et garde l'appel complet (branches de
  l'anneau et du dessus). En-tête `shape_grammar_temple.h` (liste des validations). Tests de T3
  renommés `the_cella_constructor_refuses_a_toichobate_off_the_stylobate` et
  `the_cella_constructor_refuses_a_toichobate_touching_a_column`, sujet `temple.cella` ; nouveau
  test de la grammaire `a_cella_touching_a_column_is_refused_by_its_constructor_before_any_piece`
  (débord du toichobate `4.6 * M`, refus `primitive`, sujet `temple.cella`, ligne 278 de l'appel,
  puits vide, motif égal à celui de `BuildMonumentMesh` sur la même valeur).
- **P5 et N8** (C-108) : en-tête de test `test/tu_cgarchi_temple_grammar_refusals.h` (corpus R,
  catégories, `ClassifyTxtError`), repris par `tu_cgarchi_temple_grammar_reference.cpp` (définitions
  locales retirées, mêmes noms par `using`) ; tests
  `every_refused_case_is_refused_in_the_same_category_on_both_paths` et
  `a_grammar_without_the_even_columns_requirement_is_red_on_p5` (issue « accepte » ; une catégorie
  attendue fausse, `module = nan` en domaine, est vue).
- **Commande `cgarchi-cli grammar`** (C-109), `cgarchi-cli/main.cpp` : `ParseGrammarOptions`,
  `CmdGrammar`, usage et en-tête. Vérifiée par le script `cli_check.py` (scratchpad de la session) :
  P4, refus, fichiers intacts, lignes de commande invalides.
- **Test long** (C-110) : 18 tests et 7 instruments désactivés passent dans la suite
  `TEST_cgarchi_shape_grammar_doric_temple_long` (parité des 140 cas, mutations sur 10 cas) ; la suite
  `TEST_cgarchi_shape_grammar_doric_temple` garde 19 tests. Aucun fichier de CI ni de CMake modifié.
- **Sensibilité à 1 ulp `double`** (C-111) : instrument `DISABLED_measure_double_ulp_sensitivity`.
- Aucun code monument (`classical_*`) modifié : GLB d'opus non concernés.

**Ce qui ne peut pas être déplacé dans `temple.cella(co)`** (C-107) : la face intérieure de l'anneau
(lit `RingInnerOf (péristyle, réglages de l'entablement)`) et le dessus de l'entablement (lit le pied
et les mesures de l'entablement). Ces entrées ne sont pas des arguments du constructeur ; les y
déplacer exigerait la signature `temple.cella(co, en, pied)` (C-60, décision de l'utilisateur). Pour
un cas qui porterait deux fautes, l'une de ces deux branches et une faute d'un terminal de pièce
antérieur (degrés, colonnes, anneau, fronton), la grammaire rendrait la seconde, la voie monument la
première ; aucun cas de R n'est de cette sorte (R ne porte que des fautes d'instanciation).

**Changement de CI : aucun requis.** Chaque test gtest est déjà un test CTest distinct, exécuté en
parallèle ; la suite longue est exécutée par `ci-linux`, `ci-linux-clang` (tous les tests),
`ci-linux-clang-fma` (`^TEST_cgarchi_`), `ci-windows-release`, `ci-windows-debug` et `ci-linux-asan`
(elle ne porte pas le label `slow`) : **aucune réduction de couverture**. Si l'utilisateur veut une
étape séparée et nommée dans le journal de CI, le changement exact, à faire par lui dans
`.github/workflows/build.yml` (étape `Test` du job `ci-linux`, et de même dans les autres jobs), est :

```yaml
        run: |
          echo "nproc = $(nproc)"
          ctest --preset ci-linux -j "$(nproc)" -E '^TEST_cgarchi_shape_grammar_doric_temple_long\.'

      - name: Test (suite longue de la grammaire du temple)
        env:
          CG_REQUIRE_OPENSCAD: "1"
        run: ctest --preset ci-linux -j "$(nproc)" -R '^TEST_cgarchi_shape_grammar_doric_temple_long\.'
```

La couverture reste la même (les deux étapes couvrent la réunion) ; ce changement n'est pas fait.

### 11.4 Mesures (MSVC Release, 2026-12-15, binaire final `TU.exe` sha256 `87fc4cdf…`, lancé depuis la racine)

Sources livrées : `grammar_doric_temple.grammar` inchangé (`7723810…`), test de la grammaire
`15ffc80b…`. Mémoire libre avant chaque lancement : 2 130 à 3 104 Mio.

| Mesure | Résultat | Statut |
|---|---|---|
| Build B1 (tests et CLI finaux, `DoCella` d'avant) | 3 rouges, ceux prévus : `a_cella_touching_a_column_is_refused_by_its_constructor_before_any_piece` (sujet `temple.cellaPieces`, ligne 356 au lieu de 278, 559 726 sommets et 318 parties dans le puits) et les deux tests de T3 renommés (sujet `temple.cellaPieces`, même motif que la voie monument) ; 51 verts | [M] |
| Suites ciblées (binaire final) | courte 19 / 19, longue 18 / 18, `TEST_cgarchi_shape_grammar_temple.*` et `TEST_cgarchi_temple_grammar_reference.*` verts (54 / 54 avec la courte) | [M] |
| Parité du maillage entier | 140 / 140 (P1, P2, P3) | [M] |
| P5 sur R | 17 / 17 sur les deux voies, mêmes catégorie et sujet ; `module = nan` : `parametre-type` des deux côtés | [M] |
| N8 | issue « accepte » (instanciation et dérivation admises à `colonnes = 5`) | [M] |
| P4 (CLI) | 3 / 3 GLB égaux à l'octet : 6 / 0.5 / `in_antis` 36 551 576 octets (`96773b4d…`), 4 / 0.37 / `aucune` 21 563 268 (`e9fb6121…`), 12 / 2.45 / `in_antis` 71 541 868 (`5982acd3…`) ; sommets, faces et pièces égaux ; comparateur vu rouge (cas 1 contre cas 2) | [M] script |
| Refus de la CLI | code 1, `primitive` / `temple.cella` ligne 278 (cella au contact), `contrainte` / `colonnes` ligne 43 (`colonnes=5`), `parametre-inconnu` / `foo`, `parametre-type` / `module` ligne 39 (`module=nan`) ; à chaque fois aucun fichier créé, un fichier existant intact (sha256) ; détecteur d'absence vu rouge sur une sortie admise ; quatre lignes de commande invalides : code 2 | [M] script |
| Sensibilité à 1 ulp `double` (C-111) | **40 cas rouges sur 50** (P1 « sommets differents », P2 et P3 verts) ; les 10 cas verts sont exactement ceux de `module = 0.37` | [M] instrument |
| Documents du txt | 157 / 157 égaux à l'octet (M 50, K 90, R 17) ; comparateur vu rouge sur un octet ajouté | [M] |
| Sources | sur les 226 sha256 du relevé, changent : `shape_grammar_temple.{h,cpp}`, les tests `doric_temple`, `temple`, `temple_grammar_reference`, `cgarchi-cli/main.cpp` ; nouveau : `test/tu_cgarchi_temple_grammar_refusals.h` ; aucun `classical_*` : GLB d'opus non concernés | [M] |
| Noyau | 0 ; 1 sur une copie altérée | [M] |
| Builds | `TU`, `cgarchi-cli`, `opus` sans avertissement C | [M] |
| `TU` complet, depuis la racine | **interrompu** : le processus lancé en arrière-plan a été arrêté par Claude Code faute de mémoire système (session au repos) ; avant l'arrêt, 684 tests passés, 0 échec (arrêt pendant `TEST_cgarchi_classical_monument`). Non relancé, conformément à la consigne de ne pas le relancer de soi-même : **à relancer par l'utilisateur** | [M] partiel |

**Temps** (trois exécutions alternées avant / après, même session, médianes) [M] :

| | Avant (`TU_before_t8.exe`, suite unique) | Après |
|---|---|---|
| Suite `TEST_cgarchi_shape_grammar_doric_temple` | 30 862 ms (32 414, 30 862, 30 726) | **5 068 ms** (5 072, 5 068, 4 975) |
| Suite `…_doric_temple_long`, seule | — | 30 060 ms (30 562, 30 060, 28 149) |
| Les deux suites dans un processus | 30 862 ms | 32 446 ms (32 043, 33 061, 32 446) |
| Parité des 140 cas | 14 181 ms | 15 971 ms seule, 14 681 ms dans le processus commun |
| Premier test de mutation sans cella / avec cella (piste 1) | 980 / 1 149 ms | 514 / 573 ms |
| Spécificité métopes / tympan / seuil (MEDIUM-1) | 1 236 / 1 516 / 1 809 ms | 1 869 / 2 201 / 2 402 ms |

Piste 1 : − 1,0 s sur les deux premiers tests de mutation, + 0,5 s sur la parité dans le processus
commun (références gardées) : gain net ≈ 0,5 s [M, par différence], **dans un processus qui exécute
toute la suite longue** (`TU.exe` lancé à la main). Sous `ctest` (CI, `gtest_discover_tests`), chaque
test est un processus : aucune référence n'est partagée entre tests et ce gain n'existe pas
(correction de la revue de T8, U-20 (4), §11.9). MEDIUM-1 coûte + 1,9 s (trois
bases de 10 dérivations). Sous ASan : **non mesuré** (aucun ASan local ; job `ci-linux-asan` à la
demande).

**Builds de preuve** (§11.2), chacun restauré par copie, sha256 vérifiés (`7723810…`, `15ffc80b…`) :

| Id | Rouges mesurés | Écart à la prédiction |
|---|---|---|
| B1 | les 3 prévus | aucun |
| NG | 5 : seuil (base, 10 au lieu de 0), parité des 140 cas (70 cas `in_antis`), parité du cas par défaut, blocs (`cella.porchColumnOffset`), linteau ; métopes, tympan, P5, N8, N1c, colonnes retirées verts | parité du cas par défaut non citée dans la prédiction (prévisible : c'est un cas `in_antis`) |
| NH | 1 : contiguïté (les deux altérations admises par l'ancien `ReferenceOf`, « » au lieu du motif) ; 18 autres verts | aucun |
| NI | 2 : P5 (« accepte » sur `colonnes` 5, 7, 9, 11) et N8 (motif du `require` introuvable) ; 35 verts | aucun |

### 11.5 Prédictions contre mesures

| # | Prédit | Mesuré | Écart | Cause |
|---|---|---|---|---|
| T8-a | 157 / 157 | 157 / 157 | aucun | — |
| T8-b | 140 / 140 | 140 / 140 | aucun | — |
| T8-c | bases vertes ; seuil rouge seul sous NG | idem | aucun | — |
| T8-d | contiguïté verte, rouge sous NH | idem | aucun | — |
| T8-e | suite longue − 0,8 à − 1,5 s | − 1,0 s sur les deux premiers utilisateurs, + 0,5 s sur la parité : net ≈ − 0,5 s | gain net sous la fourchette | 4 (coût de garder 20 références dans la parité non compté) |
| T8-f | courte 4 à 8 s ; longue 30 à 37 s ; parité 13 à 16 s | 5,1 s ; 30,1 s ; 14,7 à 16,0 s | aucun | — |
| T8-g | 17 / 17 | 17 / 17 | aucun | — |
| T8-h | « accepte » | « accepte » | aucun | — |
| T8-i | B1 : 3 rouges, puis verts | idem | aucun | — |
| T8-j | P4 3 / 3 ; refus sans fichier | idem | aucun | — |
| T8-k | 0 à 10 sur 50 | **40 sur 50** | fourchette fausse ; la prédiction du plan (moins de 50) tient | 1 : modèle « un écart de 2⁻⁵² est absorbé par l'arrondi `float` sauf près d'une frontière » non vérifié ; les 10 cas verts sont ceux de `module = 0.37` [H : aux modules « ronds », des coordonnées tombent sur un `float` exact ou un milieu, où tout écart change l'arrondi] |
| T8-l | `classical_*` inchangés ; 0 / 1 | idem | aucun | — |
| T8-m | 3 805 tests, 39 désactivés, 0 échec | `TU` complet **interrompu** (voir §11.4) ; décompte des suites ciblées : courte 19, longue 18 (+ 4 tests par rapport aux 33 de T7), 8 désactivés dans la suite longue (+ 1) | non mesuré en entier | 3 : mémoire de la machine |
| T8-n | parité 13 à 16 s | 14,7 à 16,0 s | aucun | — |

Critère du plan (T8) « suite de parité en moins de 10 s » : **non tenu** pour la parité elle-même
(14,7 à 16,0 s) ; la décision U-19 (a) le reporte sur le reste de la suite, qui dure 5,1 s.

### 11.6 Non vérifié

- ci-linux, ci-linux-clang et `ci-linux-clang-fma` : non joués (P1-P5 « sous les deux plateformes » :
  MSVC seul) ; statut à rapporter par l'utilisateur, il conditionne aussi Dt-34 (C-100).
- ASan : temps et absence de faute non mesurés localement (`ci-linux-asan`, `workflow_dispatch`).
- CLI : une écriture GLB qui échouerait en cours de route (disque plein) laisserait un fichier
  partiel, comme `temple` ; seule la dérivation est garantie sans écriture.
- GLB d'opus : non régénérés, aucun code monument modifié [M par sha256].
- La cause des 40 cas sur 50 de la sensibilité (T8-k) : hypothèse non instrumentée.
- **`TU` complet** : interrompu par manque de mémoire système après 684 tests sans échec ; le compte
  final (3 805 tests prédits, 39 désactivés) et l'absence d'échec hors des suites ciblées ne sont pas
  établis.

### 11.7 Inventaire pour T9 : tests de `tu_cgarchi_temple_grammar.cpp` sans équivalent

Si T9 retire le txt et `cgarchi-cli temple`, chaque test de ce fichier et ce qui le remplace :

| Test | Équivalent sur la voie `.grammar` | Verdict |
|---|---|---|
| `the_embedded_grammar_declares_the_five_parameters` | aucun : les tests passent les cinq paramètres explicitement ; les défauts de la v2 ne sont lus que par la CLI sans `--param` | **sans équivalent** |
| `the_default_temple_is_read_strictly_and_built_whole` | parité du cas par défaut (parties 54c + 13) ; les blocs du document, `source.sha256` et l'état des parties (`MonumentPartReport`) n'existent pas sur la voie `.grammar` | **sans équivalent** (rapport des parties, empreinte de la source) |
| `the_peristyle_follows_the_triglyph_rhythm` | parité et axes au bit, mais **contre le txt** : la propriété vitruvienne (entraxe 5 M, contraction d'angle) n'a pas de test propre | **sans équivalent** |
| `the_module_scales_the_temple` | aucun test de proportionnalité | **sans équivalent** |
| `without_cella_only_the_peristyle_is_built` | parité des 70 cas `aucune` (54c − 6 parties) | équivalent, contre le txt |
| `every_column_count_of_the_domain_builds` | parité des 140 cas (4 à 12) | équivalent, contre le txt |
| `every_value_cites_its_rule` | F-data compare provenances et statuts **au document du txt** | **sans équivalent** |
| `parameters_outside_their_domain_are_refused` | P5 sur R (C-108) ; `core` E8 | équivalent |
| `a_minimal_grammar_derives_its_block` | langage txt ; la v2 a ses propres tests (`core` E1 à E13, `language`) | sans objet |
| `guards_choose_the_first_true_alternative` | `core` E3 | équivalent |
| `each_expands_a_list` | `core` E11 | équivalent |
| `parse_errors_name_their_line`, `derivation_errors_name_their_line` | `language` (78 grammaires fautives), `core` | équivalent |
| `sha256_matches_the_reference_vectors` | sans objet si `TempleGrammarSha256` est retirée avec le txt | sans objet |

Point transverse : la parité, F-data, les valeurs au bit et P5 de la voie `.grammar` prennent toutes
le txt pour référence ; T9 doit figer une référence (empreintes MSVC, plan §10) avant tout retrait.
Fait en T9 : remplaçants au §12.2, retrait préparé au §12.4.

### 11.8 Points ouverts pour T9

- Référence de remplacement du txt (ci-dessus) ; décision de retrait (plan T9).
- Statuts ci-linux, `ci-linux-clang-fma` (Dt-34) et ASan à rapporter.
- Signature `temple.cella(co, en, pied)` si l'utilisateur veut tout l'ordre des refus de la cella
  avant les pièces (C-107).
- Une étape de CI séparée pour la suite longue est facultative (§11.3).

### 11.9 Revue de T8 (2026-12-15, décision U-20)

#### 11.9.0 Décision, lectures, relevé d'avant

Décision de l'utilisateur (U-20 du plan) : (1) **MEDIUM**, `cgarchi-cli` : arguments relus en UTF-8
sous Windows pour toutes les commandes, fichiers ouverts par leur chemin Unicode (GLB compris), `Emit`
en `error_handler_t::replace` ; (2) **LOW-1** : `TxtRefusalDifference` partagée par l'en-tête des refus ;
(3) **LOW-2** : commentaire du test du contact de la cella ; (4) **LOW-3** : cache `CachedReference`
vidé à la fin de la suite longue, mémoire mesurée ; correction du gain de la piste 1 (§11.4) ;
(5) **LOW-4** : Dt-28 élargie (`debt_cgarchi.md` §9.11). Conventions C-112 à C-114.

**Lectures** [V] :

- `MeshIO::export_glb (mesh, const char *)` (`src/cgmesh/mesh_io_gltf.cpp`) sérialise par
  `export_glb_bytes (mesh)` puis ouvre le fichier par `fopen` (chemin étroit, page de code ANSI sous
  Windows) ; `export_glb_bytes` est publique (`mesh_io.h`). La CLI peut donc écrire le GLB elle-même,
  par un flux ouvert sur `std::filesystem::u8path`, sans toucher `src/cgmesh`. `export_obj` (avec son
  `.mtl` compagnon) et `export_stl_binary` n'ont pas d'équivalent en mémoire complet (`export_obj_bytes`
  ne rend pas le `.mtl`) : leur chemin reste étroit (C-112 c).
- Chemins ouverts par la CLI à partir des arguments : `ReadText` (réglages, grammaires, `--params`,
  grammaire `.grammar`), `--document`, `WriteMesh` (OBJ, GLB, STL) ; rien d'autre (lecture de
  `main.cpp`).
- `nlohmann::json::dump` lève `type_error.316` sur un octet non UTF-8 ; `main` le rattrape en
  `Fail (e.what ())` : catégorie et sujet perdus, code 1 même quand le fichier est écrit.
- `CachedReference` (`tu_cgarchi_shape_grammar_doric_temple.cpp`) n'est appelée que par des tests de
  la suite longue (`RedCasesOfTree`, parité, instruments) ; la suite courte est enregistrée la
  première et s'exécute donc avant la longue.

**Relevé d'avant**, pris avant toute modification : `TU_before_t8r.exe` (copie de `TU.exe`, sha256
`87fc4cdf…`, binaire final de T8, plus récent que toute source de code) et
`cgarchi-cli_before_t8r.exe` (`281eb3ef…`) ; 157 documents du txt par
`DISABLED_write_the_derived_documents` ; sha256 de 228 sources (`src/cgarchi/*.{h,cpp}`,
`grammar_doric_temple.*`, `test/tu_cgarchi_*`, `test/slow_tests.cmake`, `cgarchi-cli/main.cpp`,
`cgarchi-cli/CMakeLists.txt`) ; 3 844 tests listés dont 39 désactivés.

- **CLI** (script `cli_utf8_check.py` du scratchpad de la session, arguments passés par
  `subprocess` en liste, donc en UTF-16 par `CreateProcessW` ; page de code ANSI 1252) : **12 rouges
  sur 13** [M]. `--param fé=1` : `{"ok": false, "error": "[json.exception.type_error.316] …"}`, catégorie
  perdue ; `--glb sortie_é.glb` : GLB écrit, code 1, `"ok": false` ; `--glb sortie_Ω.glb` : code 0,
  `"ok": true`, mais le fichier écrit est **`sortie_O.glb`** (correspondance approchée de la page de
  code : Ω → O) ; grammaire `grammaire_Ω.grammar` : « lecture impossible : …grammaire_O.grammar » ;
  `temple` avec trois chemins accentués : fichiers écrits, code 1 ; STL `temple_Ω.stl` : écrit sous
  `temple_O.stl`, code 0 ; grammaire dont l'identifiant porte l'octet 0xE9 : `type_error.316`,
  catégorie perdue (sans aucun argument accentué) ; P4 : les trois cas rouges par leurs sorties
  accentuées, octets inchangés (`96773b4d`, `e9fb6121`, `5982acd3`, ceux de §11.4). Seul vert : le refus
  ASCII `colonnes=5`.
- **Mémoire privée** de `TU.exe` (script `mem_probe.py`, psutil `PrivateUsage`, échantillons toutes
  les 20 ms ; suite longue puis `TEST_cgarchi_shape_grammar_language` dans le même processus, relevé à
  chaque `[ RUN ]` de celle-ci) [M] : base (suite du langage seule) **35 Mio** ; pic de la suite longue
  686 Mio ; après elle, **576 à 583 Mio** retenus pendant toute la suite suivante (83 relevés).

#### 11.9.1 Prédictions, écrites avant le premier build

| # | Prédiction | Instrument | Appui |
|---|---|---|---|
| R8-a | 157 / 157 documents du txt égaux à l'octet au relevé d'avant | `cmp` | [V par lecture] : ni le txt ni sa voie ne changent |
| R8-b | Parité 140 / 140 (P1, P2, P3) ; suite longue 18 / 18, courte 19 / 19 ; suites `temple`, `temple_grammar_reference` vertes | tests | [V par lecture] : aucun code de bibliothèque modifié |
| R8-c | CLI : **13 / 13 verts** ; le STL `temple_Ω.stl` refusé (code 1, message « page de code ANSI », chemin cité, aucun fichier) | script | [V par lecture] |
| R8-d | P4 3 / 3 égaux à l'octet, empreintes inchangées (`96773b4d`, `e9fb6121`, `5982acd3`) | script, sha256 | [V par lecture] : `export_glb` écrit exactement `export_glb_bytes` |
| R8-e | Build NA (arguments étroits rétablis, `Emit` en `replace`) : rouges 1-8 et 10, verts 9 et 11 ; build NR (`Emit` strict, arguments UTF-8) : rouge 9 seul | script | [E], confiance moyenne pour NA : `u8path` sur un argument ANSI (octet 0xE9 isolé) lève sous MSVC, attrapé en code 1 |
| R8-f | LOW-3 : après la suite longue, mémoire privée **≤ 100 Mio** pendant la suite suivante (au lieu de 576 à 583) ; pic de la suite longue inchangé (± 30 Mio) | `mem_probe.py` | [E] : les tableaux des références dépassent le seuil d'allocation directe du tas, rendus au système à leur libération |
| R8-g | LOW-1 : P5 17 / 17 sur les deux voies ; les quatre contrôles négatifs de `instrument_the_refusal_check_sees_a_wrong_category_or_subject` toujours vus (`EXPECT_NE`, « accepte ») | tests | [V par lecture] : même corps de fonction |
| R8-h | `TU`, `cgarchi-cli`, `opus` sans avertissement C | builds | — |
| R8-i | `TU` complet depuis la racine : **3 805** tests, 0 échec, 39 désactivés | `TU.exe` | liste du binaire d'avant ; aucun test ajouté |

#### 11.9.2 Builds de preuve : prédictions, écrites avant ces builds

Chaque neutralisation est un build de `cgarchi-cli`, script joué, puis restauration par copie et
sha256 vérifié.

| Id | Contenu | Rouges prévus | Verts prévus |
|---|---|---|---|
| NA | `main` : `args (argv, argv + argc)` au lieu de `Utf8Arguments ()` | 1 à 8 et 10 | 9 (aucun argument accentué), 11 |
| NR | `Emit` : `j.dump (2)` | 9 | les 12 autres |

#### 11.9.3 Mesures (MSVC Release, 2026-12-15, `TU.exe` sha256 `e3c61eca…`, `cgarchi-cli.exe` `2ef20f87…`, lancés depuis la racine)

| Mesure | Résultat | Statut |
|---|---|---|
| Builds | `cgarchi-cli`, `TU`, `opus` sans avertissement C | [M] |
| CLI, binaire final | **13 / 13 verts** : `fé` refusé `parametre-inconnu` / `fé`, aucun fichier ; `sortie_é.glb` et `sortie_Ω.glb` écrits sous leur nom exact, code 0, `"ok": true` ; `grammaire_Ω.grammar` lue ; `temple` avec paramètres, GLB et document accentués : code 0 ; `temple_é.stl` écrit ; `temple_Ω.stl` refusé, code 1, « chemin non representable dans la page de code ANSI (1252), seul le GLB l'accepte : … », aucun fichier ; identifiant à octet 0xE9 : catégorie `en-tete`, ligne 26, U+FFFD dans le message ; refus ASCII `colonnes=5` inchangé | [M] script |
| Égalité à l'octet | GLB `grammar` (é, Ω, grammaire lue sous Ω) et `temple` (é) égaux (`144e1133…`) ; P4 3 / 3, empreintes inchangées : `96773b4d` (36 551 576 o), `e9fb6121` (21 563 268 o), `5982acd3` (71 541 868 o) | [M] |
| Lignes de commande invalides | `.txt` au lieu de `.glb`, `--param a`, aucune commande : code 2 ; refus sur un GLB existant : fichier intact (sha256) | [M] |
| Builds de preuve | NA : 11 rouges (1 à 8, 10 × 3), verts 9 et 11 ; NR : rouge 9 seul. Restauration par copie, sha256 de `main.cpp` vérifié (`23beeeb8…`) avant le build final | [M] |
| Suites ciblées | `TEST_cgarchi_shape_grammar_doric_temple.*`, `TEST_cgarchi_shape_grammar_temple.*`, `TEST_cgarchi_temple_grammar_reference.*` : **54 / 54**, dont P5 sur les deux voies et `instrument_the_refusal_check_sees_a_wrong_category_or_subject` | [M] |
| Documents du txt | **157 / 157** égaux à l'octet au relevé d'avant ; comparateur vu rouge sur un octet ajouté | [M] |
| Sources | sur les 228 sha256 du relevé, changent exactement : les tests `doric_temple`, `temple`, `temple_grammar_reference`, l'en-tête des refus, `cgarchi-cli/main.cpp`, `cgarchi-cli/CMakeLists.txt` ; aucune source de `src/cgarchi` : GLB d'opus non concernés | [M] |
| Suite longue, parité 140 / 140, mémoire après correctif | **non mesurées** : la mémoire libre est restée sous 2 100 Mio (1 650 à 1 980 Mio, attente par paliers de 30 s) ; l'attente lancée en arrière-plan a été **arrêtée par Claude Code** faute de mémoire système avant que `TU.exe` ne démarre ; non relancée, conformément à la consigne | — |
| `TU` complet | **non lancé** (même cause) | — |

#### 11.9.4 Prédictions contre mesures

| # | Prédit | Mesuré | Écart | Cause |
|---|---|---|---|---|
| R8-a | 157 / 157 | 157 / 157 | aucun | — |
| R8-b | parité 140 / 140, longue 18 / 18, ciblées vertes | ciblées 54 / 54 ; longue et parité mesurées le 2026-12-15 à l'étape 0 de T9 (§11.9.6) : 37 / 37, parité 140 / 140 | aucun | — |
| R8-c | 13 / 13 | 13 / 13 | aucun | — |
| R8-d | P4 3 / 3, empreintes inchangées | idem | aucun | — |
| R8-e | NA : rouges 1-8, 10 ; NR : 9 seul | idem | aucun | — |
| R8-f | ≤ 100 Mio après la suite longue | 45 à 49 Mio (avant : 576 à 583 Mio, base 35) ; pic 685 Mio ; mesuré à l'étape 0 de T9 (§11.9.6) | aucun | — |
| R8-g | P5 17 / 17, contrôles négatifs vus | idem | aucun | — |
| R8-h | sans avertissement | idem | aucun | — |
| R8-i | 3 805 tests, 0 échec | 3 805 tests, 0 échec, 12 sautés, 39 désactivés ; mesuré le 2026-12-15 (§11.9.6) | aucun | — |

#### 11.9.5 Non vérifié

- Suite longue (18 tests, dont la parité des 140 cas) sur le binaire final, et sa mémoire privée après
  correctif (R8-f) : commande à relancer, depuis la racine, avec au moins 2 100 Mio libres :
  `python -I -X utf8 mem_probe.py <TU.exe absolu> TEST_cgarchi_shape_grammar_language`.
- `TU` complet : toujours pas allé au bout depuis T8.
- `CommandLineToArgvW` et l'analyse de la CRT diffèrent sur des cas limites de guillemets (`""` dans
  un argument entre guillemets) : non testé ; les lignes du script n'en contiennent pas.
- Linux : `argv` supposé UTF-8 (locale), non joué ; `u8path` y est l'identité pour un UTF-8 valide.
- Aucun test gtest de la CLI (le projet n'en a pas) : la régression n'est gardée que par le script
  `cli_utf8_check.py` du scratchpad, hors du dépôt (C-112). **Versé dans le dépôt en T9** (§12,
  C-120).

Les trois premiers points sont levés au §11.9.6.

#### 11.9.6 Mesures complémentaires (2026-12-15, inscrites à l'étape 0 de T9)

Binaire final de la revue de T8, `TU.exe` sha256 `e3c61eca…`, MSVC Release, lancé depuis la racine.

| Mesure | Résultat | Instrument | Statut |
|---|---|---|---|
| Suites `TEST_cgarchi_shape_grammar_doric_temple_long` et `TEST_cgarchi_shape_grammar_doric_temple` (R8-b) | **37 / 37** passés, 36 357 ms, dont la parité des 140 cas, **140 / 140** (P1, P2, P3) | `TU.exe --gtest_filter`, mesure de la session principale | [M] |
| `TU` complet depuis la racine (R8-i) | **3 805** tests, 282 suites : 3 793 passés, 12 sautés, **0 échec**, 39 désactivés ; 474 245 ms | `TU.exe`, mesure de la session principale | [M] |
| Mémoire privée après la suite longue (R8-f) | pic de la suite longue **685 Mio** ; aux 83 `[ RUN ]` de `TEST_cgarchi_shape_grammar_language` qui la suit dans le même processus : **45 à 49 Mio** (576 à 583 avant le correctif, base 35) ; 101 tests passés | `mem_probe.py` (scratchpad de la session), mémoire libre 3 208 Mio au lancement, `TU_before_t9.exe` (copie de `e3c61eca…`) | [M] |

R8-f est tenue : le cache vidé rend la mémoire au système (C-114). L'écart de 10 à 14 Mio au-dessus de
la base est hors de la prédiction, qui n'en disait rien ; il n'est pas instrumenté (allocateur, ou
statiques de `DocumentOf` et des grammaires chargées, qui survivent à la suite) [H].

## 12. Lot T9 (2026-12-15, décision U-21)

Base : arbre de travail après la revue de T8 (non commitée), `TU.exe` sha256 `e3c61eca…` copié en
`TU_before_t9.exe`. Relevé d'avant, pris avant toute modification : 157 documents du txt écrits par
`DISABLED_write_the_derived_documents` (`CG_TEMPLE_DOCUMENTS_DIR` dans le scratchpad de la session) ;
sha256 de 230 sources (`src/cgarchi`, `test/tu_cgarchi_*`, CLI, CMake), dont
`grammar_doric_temple.grammar` `77238106…` et `grammar_doric_temple.txt` `c2b921ce…`.

**Garde PO-1.** Le retrait du txt, de son interprète, de `cgarchi-cli temple` et des tests de
comparaison est conditionné à un relevé ci-linux que l'utilisateur n'a pas fourni : T9 n'en retire
rien. Le plan (§8, T9) dit la même chose (« sans relevé ci-linux, rien n'est retiré ») : pas de
contradiction.

### 12.1 Prédictions (écrites avant le premier build)

Conception retenue (registre C-115 à C-120) :

- **Table figée** `test/tu_cgarchi_shape_grammar_doric_temple_frozen_table.h`, une ligne par cas de M
  (50) : comptes (sommets, faces, parties) et quatre empreintes SHA-256 : *structure* (adresse et
  plages de chaque partie), *faces* (indices), *sommets* (octets des `float`), *valeurs* (arguments
  nommés des six constructeurs, sans les lignes). Produite par la voie `.grammar` seule
  (`LoadGrammar`, `Instantiate`, `Derive` dans un `MeshSink`) ; aucun en-tête du txt n'est inclus.
- **Portée par plateforme** : comptes et structure partout ; faces, sommets et valeurs sous MSVC
  Release x64 seulement (`_MSC_VER`, `_M_X64`, `NDEBUG`, sans `__clang__`), sautés ailleurs avec leur
  motif (C-7 du plan).
- **SHA-256 locale aux tests** (`test/sha256_test_support.h`), vérifiée sur les vecteurs de FIPS 180-4 :
  `TempleGrammarSha256` part avec le txt.
- **Propriétés de la voie `.grammar`**, toutes plateformes, à tolérance : remplacent les tests de
  `tu_cgarchi_temple_grammar.cpp` qui n'ont pas d'équivalent (§11.7) ou qui prennent le txt pour
  référence.

| Id | Prédiction | Instrument |
|---|---|---|
| R9-a | Les comptes des 50 lignes égalent ceux de la table de T0 (`kReference`) : parité 140 / 140 sur le même binaire [E, certain] | instrument de génération, comparaison à T0 |
| R9-b | Suite figée verte sous MSVC Release : 2 tests (structure ; sommets, faces, valeurs), plus 2 tests de sensibilité ; aucun saut sous MSVC Release | `TU.exe --gtest_filter` |
| R9-c | Neutralisations à la construction : NT1 (un chiffre hexadécimal des sommets d'un cas) rouge sur le seul test des sommets, cas nommé ; NT2 (un chiffre de la structure) rouge sur le seul test de structure ; NT3 (un compte de faces) rouge sur la structure ; restauration contrôlée par sha256 du fichier | builds NT1 à NT3 |
| R9-d | Sensibilité permanente : `metope` × (1 + 2⁻⁵²) sur le cas 6 / 0.5 / in_antis change sommets et valeurs (T8 : 40 cas rouges sur 50 à P1, dont tous ceux de module 0.5) ; `convention` retirée d'une clé (`stepCount`) change les valeurs seules, sommets, faces et structure inchangés | tests de sensibilité |
| R9-e | Propriétés vertes : axes des colonnes (centres des boîtes englobantes des colonnes) au rythme de Vitruve à 1e-4 m près, entraxe 5 M, travée d'angle 5 M − (0,956 − 0,5) M ; module 0,25 contre 0,5 : comptes et structure égaux, étendues dans le rapport 2 à 1e-5 près | `TU.exe` |
| R9-f | Coûts MSVC Release : suite figée 4 à 8 s en un processus [E] ; suite des propriétés < 2 s ; suite courte de T8 inchangée (5,1 s) | temps gtest |
| R9-g | Garde-fous : 157 / 157 documents égaux à l'octet ; parité 140 / 140 ; aucun code du monument touché, GLB d'opus inchangés par construction ; noyau sans en-tête de domaine (grep 0) | `cmp`, `TU.exe`, grep |
| R9-h | `TU` complet depuis la racine : 3 805 + nouveaux tests, 0 échec ; sautés inchangés (12) sous MSVC Release | `TU.exe` |
| R9-i | Script de la CLI versé : 13 / 13 verts sur le binaire courant ; `grammar` égal à `temple` à l'octet (P4) | script versé |
| R9-j | Sous GCC et clang (ci-linux, `ci-linux-clang-fma`) : la structure et les comptes ne dépendent pas de la contraction [H, non mesuré] ; sommets, faces et valeurs sautés avec motif | statut ci-linux à rapporter par l'utilisateur |

### 12.2 Fait

- **Référence de remplacement** (C-115 à C-119), sans en-tête du txt :
  `test/tu_cgarchi_shape_grammar_doric_temple_reference.cpp` (13 tests, plus l'instrument
  `DISABLED_print_the_frozen_table`), `test/tu_cgarchi_shape_grammar_doric_temple_frozen_table.h`
  (50 lignes, générée par l'instrument sur `TU.exe` MSVC Release dont la parité est 140 / 140),
  `test/sha256_test_support.h`. `grep classical_temple_grammar` sur ces trois fichiers : 0.
- **Script de la CLI** versé (C-120) : `cgarchi-cli/tests/check_unicode_arguments.py`.
- Aucun code ni donnée de `src/` modifié par T9 (documents seuls) ; `shell32` était déjà lié par `cgarchi-cli/CMakeLists.txt`
  depuis la revue de T8 (l. 12), la décision U-21 (4) le confirme sans modification.

Ce que la référence remplace (inventaire du §11.7) :

| Test de la voie txt (`tu_cgarchi_temple_grammar.cpp`) ou comparaison au txt | Remplaçant indépendant du txt |
|---|---|
| `the_embedded_grammar_declares_the_five_parameters` (défauts) | `the_grammar_declares_the_five_parameters_and_their_defaults` : noms, défauts, domaines, unité ; instance sans paramètre = défauts, même maillage |
| `the_default_temple_is_read_strictly_and_built_whole` (rapport des parties, `source.sha256`) | `the_default_temple_is_built_whole` : parties par famille (table de T0), rien d'autre, six constructeurs appelés. `source.sha256` : **sans objet** pour la voie `.grammar` (aucun document) ; le texte de la grammaire est gardé par ses sorties (table), non par son empreinte (C-115 : un commentaire ne rougit pas) |
| `the_peristyle_follows_the_triglyph_rhythm` | même nom, suite des propriétés : valeurs du péristyle à 1e-12, et axes lus dans le maillage (boîtes des 46 colonnes) à 1e-4 m |
| `the_module_scales_the_temple` | même nom : comptes, faces et structure égaux, étendues x, y, z dans le rapport 2 à 1e-5 |
| `without_cella_only_the_peristyle_is_built` | `without_cella_only_the_peristyle_and_its_pediment_are_built` |
| `every_column_count_of_the_domain_builds` | `every_column_count_of_the_domain_builds_its_porches` |
| `every_value_cites_its_rule` (provenances) | `every_value_cites_its_line_and_its_provenance` : les 128 arguments nommés citent la ligne de leur clé ; statuts et sources par l'adaptateur (`frontSpacing` déduit {V}, `columns.height` convention {C}, `sima` manquant sans valeur) |
| `sha256_matches_the_reference_vectors` | `the_sha256_of_the_tests_matches_the_reference_vectors` (SHA-256 des tests, C-118) |
| Parité P1 à P3 des 140 cas contre la voie txt | table figée : comptes et structure partout ; faces et sommets au bit sous MSVC Release (50 cas de M) |
| F-data (`let`, blocs, pieds) contre le document du txt | empreinte des valeurs (MSVC Release) ; propriétés à tolérance partout |
| Refus P5 sur R, contre la voie txt | la table R est déjà écrite en dur (catégorie, sujet) : la ligne `.grammar` du test P5 reste valable seule |
| `parameters_outside_their_domain_are_refused`, gardes, `each`, erreurs | déjà couverts par P5 et par `tu_cgarchi_shape_grammar_language.cpp` (§11.7) |
| Grammaire minimale `doric-temple/v1` | sans objet (langage du txt) |

### 12.3 Preuves rouge puis vert

Chaque nouveau test a été vu rouge. Sources restaurées après chaque neutralisation, contrôlées par
sha256 : table `6841c220…`, test `ec4aa095…`, SHA-256 `ccb71921…`, grammaire `77238106…` (égale au
relevé d'avant).

| Build | Neutralisation | Rouges observés [M] |
|---|---|---|
| table vide | table sans ligne (avant génération) | les 5 tests de la table (taille 0 au lieu de 50 ; cas absent pour les deux tests de sensibilité) ; 8 propriétés vertes |
| NT | table : un chiffre des sommets de 4 / 1 / aucune, de la structure de 8 / 1 / aucune, des valeurs de 10 / 3 / aucune, des faces de 12 / 3 / aucune ; faces de 10 / 0.37 / in_antis 2 003 004 → 2 003 005 ; mutations des deux tests de sensibilité remplacées par l'identité | structure : 2 cas (8 / 1 / aucune structure, 10 / 0.37 comptes) ; faces-sommets-valeurs : les 5 cas, chacun sur sa cause ; les deux tests de sensibilité ; propriétés vertes |
| NG1 | grammaire : `metope = 1.6 * M`, `margeAngle = 0.08 * M + 0.01`, `convention` retirée de `columns.height` | rythme (entraxe 2,08 au lieu de 2 ; axes mesurés à 6,4e-8 m de la valeur près), échelle (axes x et y, z vert), provenance (`height` déduit), faces-sommets-valeurs (50 cas), les deux tests de sensibilité (motif absent ; sommets changés) ; structure verte |
| NG2 | grammaire : défaut `colonnes = 8`, gardes de `Cella` et `MursEtPorches` inversées (`aucune`) | défauts, temple par défaut entier, sans cella, nombres de colonnes, provenance (moins de 128 valeurs), structure (50 cas, comptes croisés in_antis / aucune), faces-sommets-valeurs, sensibilité ; rythme et échelle verts |
| NS | SHA-256 : première constante de ronde altérée | vecteurs SHA-256 (4 vecteurs rouges) |

Final : les 13 tests verts sur le binaire final (`TU.exe` `f03e8b73…`).

### 12.4 Retrait du txt : préparé, non exécuté

**Exécuté le 2026-12-16** (U-23) : §12.9.

**Déclencheur** (tous requis) : (1) accord explicite de l'utilisateur (Q10) ; (2) relevé ci-linux :
statut de `TEST_cgarchi_shape_grammar_doric_temple*` (courte, longue, `_frozen`, `_properties`) sous
`ctest --preset ci-linux` **et** `ci-linux-clang-fma` (Dt-34, Dt-47), et, si l'utilisateur veut une
référence au bit sous Linux, la sortie de `DISABLED_print_the_frozen_table` sur ce job (Dt-45) ; (3)
statut de `TEST_cgarchi_shape_grammar_doric_temple_frozen.*` sous `ci-windows-release` (Dt-44).

**Ordre** (chaque étape compile et passe `TU` avant la suivante) :

| Étape | Fichiers | Contenu |
|---|---|---|
| R0 | `test/data/cgarchi_doric_temple_documents/` (140 documents et `README.md`), `.gitattributes` (une ligne) | **Fait le 2026-12-16** (U-22, §12.8) : documents figés des 140 cas admis produits par `DISABLED_write_the_derived_documents` et vérifiés égaux à l'octet au relevé d'avant ; `every_frozen_document_equals_the_document_of_the_txt` les compare à la voie txt tant qu'elle existe (C-121). Prérequis de R1, R2, R5 (qui supprime l'instrument et ce test) et R7 (qui supprime le txt) : après R7, ces documents ne peuvent plus être produits |
| R1 | `test/tu_cgarchi_shape_grammar_doric_temple.cpp` | `ReferenceMesh (c)` rebasée sur la dérivation de la grammaire embarquée (les mutations gardent leur pouvoir : texte muté contre texte embarqué) ; supprimer `DocumentOf` et les deux tests de parité au txt (`the_default_case_equals_the_reference_mesh`, `every_admitted_case_equals_the_reference_mesh`), remplacés par la table ; F-data (`every_shared_let_equals_its_key_of_the_document`, `every_block_and_the_entablature_foot_equal_the_document` et leurs tests « is red ») : remplacés par l'empreinte des valeurs, ou rebasés sur les documents figés (R0) **sur la plateforme de la table seulement** (C-122 : ce sont des valeurs MSVC comparées au bit) ; le pied de l'entablement et des pièces (`ring`, `triglyph`, `regula`, `mutule`, `rakingCornice`, `roofPocket`, `cellaPieces`) et les cotes de `krepisCourse` restent gardés par l'empreinte des valeurs, qui relève les arguments positionnels numériques (C-123), et par `a_cella_foot_one_double_ulp_away_changes_the_values_only` partout ; `LayoutDifferences` garde son sens contre un document rempli par `TempleMonumentBlock` (lets contre `LayoutKrepis` / `LayoutPeristyle`) ; ligne `TxtRefusalDifference` du test P5 retirée ; instruments `DISABLED_*` qui lisent `ReferenceMesh` rebasés ou retirés |
| R2 | `test/tu_cgarchi_shape_grammar_temple.cpp` | `DocumentOf` (l. 84) lit le document figé du cas (`./test/data/cgarchi_doric_temple_documents/<nom>`, nom de C-121 : rang dans `AdmittedCases ()`, dont l'ordre est celui d'`AdmittedCorpus ()` ; cas par défaut `M_014_6_0.5_in_antis.json`) au lieu de `DoricTempleGrammar ().Derive`, pour les tests de l'adaptateur (C-63, `every_admitted_case_lands_bit_exact_through_the_adapter` sur les 140) et `the_whole_default_temple_equals_build_temple_mesh`. Ces comparaisons restent dans un même processus (document → grammaire engendrée → données, document → `BuildTempleMesh`) : valables sur toutes les plateformes (Dt-50). Retirer la mesure txt de `DISABLED_measure_unit_costs_at_twelve_columns` |
| R3 | `test/tu_cgarchi_shape_grammar_language.cpp` | retirer l'include et les trois tests `the_txt_interpreter_*` (l. 783, 1094, 1102) et `TxtDerivation` |
| R4 | `test/tu_cgarchi_temple_grammar_refusals.h` | retirer `ClassifyTxtError`, `TxtRefusalDifference`, `Classified` et l'include ; garder `Category`, `RefusedCorpus` |
| R5 | `test/tu_cgarchi_temple_grammar.cpp`, `test/tu_cgarchi_temple_grammar_reference.cpp` | supprimés (remplaçants : §12.2 ; comptes de T0 : table figée ; instrument des 157 documents : sans objet, ses 140 documents admis sont figés en R0 ; `every_frozen_document_equals_the_document_of_the_txt` part avec eux, les documents figés et leur README restent). `DocumentFileName` (nom des documents) passe dans `tu_cgarchi_shape_grammar_temple.cpp` si R2 en a besoin |
| R6 | `cgarchi-cli/main.cpp`, `cgarchi-cli/tests/check_unicode_arguments.py` | retirer `temple`, `temple-params`, leur aide et l'include ; script : contrôles 5, 6 (part `temple`), 10 (P4) retirés, contrôles STL 7 et 8 portés sur `column` (Dt-48) |
| R7 | `src/cgarchi/classical_temple_grammar.{h,cpp}`, `src/cgarchi/data/grammar_doric_temple.txt`, `src/cgarchi/CMakeLists.txt` l. 67 à 86 | supprimés, seulement après R0 et R5 ; commentaires de `shape_grammar_core_expr.h` (l. 8 à 13) et de `shape_grammar_temple.h` (« clés du txt ») ; option `builtinCallsOnly` (Dt-11) retirée si plus aucun appelant. Le README des documents figés cite alors le dernier commit qui contient le txt (Dt-49) |
| R8 | documents, `.gitattributes`, `src/cgarchi/CMakeLists.txt` | spécification §11, plan, document d'exécution, dettes Dt-5 (close), Dt-7 (active), Dt-11, Dt-12 (4), Dt-46 (close), Dt-49 ; ligne `src/cgarchi/data/*.txt text eol=lf` de `.gitattributes` retirée (plus aucun `.txt` sous `src/cgarchi/data` après R7 : à vérifier par `ls` avant de retirer) ; commentaire du bloc v2 de `src/cgarchi/CMakeLists.txt` (« Grammaire du temple dorique en langage .grammar …, embarquee de meme ») réécrit sans renvoi au bloc txt retiré ; `cga_grammar_feasibility.md` (l. 284, 621, 658) et `shape_grammar_feasibility.md` (l. 301, 366, 546, 649) décrivent `cgarchi-cli temple --document` et le mode « document » comme existants : ajouter le constat du retrait (ce sont des études datées, non réécrites) |

Garde-fous du retrait : table figée verte et **inchangée** (le retrait ne touche aucune sortie de la
voie `.grammar`) ; `TU` complet ; GLB d'opus inchangés ; `grep classical_temple_grammar` = 0 hors
documents.

**Point à instruire avant R2** : les tests de l'adaptateur (C-63) et la comparaison à
`BuildTempleMesh` lisent un document `monument/v25` du temple. Sans le txt, trois sources possibles :
(a) les 50 documents de M figés comme données de test (`test/data`, environ 30 Ko chacun) ; (b) un
document rempli par `TempleMonumentBlock` (le péristyle n'y pose pas les axes de `controls`) ; (c)
retirer ces comparaisons, la table figée gardant le maillage. Décision de l'utilisateur ou de
l'`architect` ; T9 n'en prend aucune. **Instruit le 2026-12-16** (U-22) : option (a) étendue aux 140
cas admis, documents figés en R0 ; R2 s'en sert.

### 12.5 Contrôle Unicode de la CLI (C-120)

`cgarchi-cli/tests/check_unicode_arguments.py`, à côté de `cgarchi-cli/mcp/` (seuls scripts Python
de la CLI) ; repris du script de la revue de T8 sans le seuil de mémoire (propre à la machine de
développement) ni chemin en dur. Lancement, depuis n'importe quel répertoire :

    python cgarchi-cli/tests/check_unicode_arguments.py build/windows-perso/cgarchi-cli/Release/cgarchi-cli.exe

Mesures [M] : binaire final `6d80f85c…` : **13 / 13** verts, code 0, 6,1 s, répertoire temporaire
supprimé ; GLB P4 `96773b4d`, `e9fb6121`, `5982acd3` et égalité `grammar` = `temple` `144e1133`,
identiques au relevé de la revue de T8 ; binaire Debug du 2026-12-03 (avant `grammar`) : 0 / 13,
code 1 ; exécutable absent : code 2.

**Branchement en CI** (décrit, non fait : `.github/*` hors périmètre) : le preset `ci-windows`
n'active pas `ENABLE_CGARCHI_CLI`. Il faudrait (1) `"ENABLE_CGARCHI_CLI": "ON"` dans
`cacheVariables` du preset `ci-windows` (`CMakePresets.json`) ; (2) dans le job Windows de
`.github/workflows/build.yml`, après l'étape `Test`, une étape limitée à la Release :

    - name: CLI Unicode arguments
      if: matrix.config == 'Release'
      run: python cgarchi-cli/tests/check_unicode_arguments.py build/ci-windows/cgarchi-cli/Release/cgarchi-cli.exe

(`binaryDir` du preset : `build/${presetName}`, soit `build/ci-windows` ; générateur
multi-configuration, d'où `Release/` sous la cible, comme sur le poste : non exécuté en CI).

Sur un exécuteur de CI, la sortie standard est un tube : jusqu'à la revue de T9, le script y levait
`UnicodeEncodeError` (cp1252) au contrôle 6. Depuis C-126, il écrit en UTF-8 quelle que soit sa
sortie ; la ligne ci-dessus reste valable telle quelle, sans `-X utf8` ni `PYTHONIOENCODING` (§12.8).

### 12.6 Prédictions et mesures

Binaire final : `TU.exe` `f03e8b73…`, `cgarchi-cli.exe` `6d80f85c…`, MSVC Release, lancés depuis la
racine, mémoire libre ≥ 2 100 Mio avant chaque lancement (2 814 à 3 329 Mio relevés).

| Id | Prédiction | Mesure | Écart | Cause |
|---|---|---|---|---|
| R9-a | comptes = table de T0 | 10 couples (colonnes, cella) sur 10, sommets, faces et parties ; empreintes de structure et de faces identiques d'un module à l'autre [M] | aucun | — |
| R9-b | suite figée verte, aucun saut sous MSVC Release | 5 / 5 verts, aucun saut [M] | aucun | — |
| R9-c | NT1 à NT3 rouges sur leur seul test | NT : structure rouge sur ses 2 cas, faces-sommets-valeurs sur les 5, chacun sur sa cause ; restauration contrôlée par sha256 [M] (§12.3) | aucun | — |
| R9-d | sensibilité : `metope` change sommets et valeurs ; `convention` retirée, valeurs seules | verts, et rouges sous NT (mutation identité) [M] | aucun | — |
| R9-e | propriétés vertes ; axes à 1e-4 m | 8 / 8 ; axes mesurés à 6,4e-8 m de la valeur sous NG1 [M] | aucun | — |
| R9-f | suite figée 4 à 8 s ; propriétés < 2 s ; suite courte 5,1 s | figée **8,0 à 8,5 s** (4 mesures : 7,9 instrument, 8,0, 8,1, 8,5 s sous NG2) ; propriétés 0,67 s ; suite courte 5,2 s [M] | figée au-dessus de la fourchette de 0 à 0,5 s | 1 : la prédiction ne comptait pas le hachage, environ 1,4 Go pour les 50 cas (sommets et faces, 12 octets chacun) par une SHA-256 copiée octet par octet ; part du hachage et de la dérivation non séparée [H] ; la suite courte, seule soumise au critère des 10 s, le tient |
| R9-g | 157 / 157 ; 140 / 140 ; noyau sans en-tête de domaine | 157 / 157 égaux à l'octet (`diff -rq`) ; parité 140 / 140 (`every_admitted_case_equals_the_reference_mesh`, 14,5 s) ; suites ciblées 182 / 182 ; `#include` de `classical_` ou `gothic_` dans `shape_grammar_core*` : 0, 1 sur une copie altérée [M] | aucun | — |
| R9-h | `TU` complet 3 805 + nouveaux, 0 échec, 12 sautés | **3 818** tests, 284 suites : 3 806 passés, 12 sautés (`ImportScad`, OpenSCAD absent), **0 échec**, 40 désactivés ; 494 271 ms [M] | aucun | — |
| R9-i | script de la CLI 13 / 13 ; P4 | 13 / 13, P4 égale au relevé de T8 [M] (§12.5) | aucun | — |
| R9-j | GCC et clang : structure indépendante de la contraction | **non mesuré** (aucun GCC ni clang local) | non mesuré | 3 : environnement (U-1) |

Note de mesure : le critère « grep `classical_|gothic_` = 0 » du lot, pris à la lettre, trouve 5
lignes de **commentaire** dans `shape_grammar_core*` (« n'inclut aucun en-tête de domaine
(classical_*, gothic_*) », et la mention de `classical_temple_grammar.cpp` dans
`shape_grammar_core_expr.h`) ; la vérification porte sur les `#include`, ce que le critère garde.

### 12.7 Non vérifié

- ci-linux, `ci-linux-clang`, `ci-linux-clang-fma`, `ci-linux-asan`, `ci-windows-debug`,
  `ci-windows-release` : **non joués** (Dt-44, Dt-45, Dt-47). En particulier, la structure sous GCC
  et clang (R9-j) et les empreintes MSVC sur l'image de CI.
- Coût des nouvelles suites en Debug (`ci-windows-debug` et ASan les exécutent, sans label `slow`) :
  non mesuré ; la parité de la suite longue, déjà exécutée en Debug, est du même ordre [H].
- GLB d'opus : non relevés, aucun code du monument ni de `cgarchi` touché (garde-fou conditionnel).

### 12.8 Revue de T9 et documents figés (2026-12-16, décision U-22)

#### 12.8.0 Décision, lectures, relevé d'avant

Décision de l'utilisateur (U-22 du plan) : option (a) du §12.4 sur les **140** cas admis (documents
figés, test d'égalité à la voie txt tant qu'elle existe, adaptateur non rebranché) ; plan de retrait
adapté ; correctifs MEDIUM-1 à MEDIUM-3, LOW-1 à LOW-5, LOW-7, LOW-8 (LOW-6 : plan seulement, R8).
Conventions C-121 à C-126. PO-1 tient : rien n'est retiré du txt.

**Lectures** [V] :

- `DoCellaPieces` (`shape_grammar_temple.cpp`) ne lit son pied (`positional[2]`) que pour
  `RequireCellaInTemple` ; les pièces de la cella n'en dépendent pas. `DoRing`, `DoTriglyph`,
  `DoOrnament` et le fronton passent leur pied au constructeur du maillage ; `DoKrepisCourse` lit
  quatre cotes et un rang (`TempleAddress::index`), `DoColumn` un rang. Un pied altéré de la cella
  ne change donc que l'empreinte des valeurs, et seulement si elle relève les arguments positionnels.
- `LoadRecording` n'enveloppe que les six constructeurs : `ValueDigest` ne voit aucun argument
  positionnel (MEDIUM-3).
- `kFrozenPlatform` est défini dans `tu_cgarchi_shape_grammar_doric_temple_reference.cpp` seul ; le
  test d'égalité des documents figés en a besoin dans `tu_cgarchi_temple_grammar_reference.cpp` :
  garde déplacée dans un en-tête partagé (C-122).
- `core.autocrlf` vaut `true` sur ce poste (`git config --get`) : sans attribut, un document figé en
  LF serait extrait en CRLF et l'égalité à l'octet échouerait ; d'où la ligne `.gitattributes` (C-121).
- Les noms de fichiers de l'instrument (`<M|K>_<iii>_…`) sont déterministes : rang dans
  `AdmittedCorpus ()`, dont l'ordre (M puis K ; colonnes, module, cella) est celui d'`AdmittedCases ()`
  de `tu_cgarchi_shape_grammar_temple.cpp`. Cas par défaut : `M_014_6_0.5_in_antis.json`.

**Relevé d'avant**, pris avant toute modification : `TU_before_t9r.exe` (copie de `TU.exe` sha256
`f03e8b73…`, binaire final de T9, plus récent que toute source C++) et `cgarchi-cli_before_t9r.exe`
(`6d80f85c…`) ; 157 documents du txt par `DISABLED_write_the_derived_documents` (170 ms), dont les
140 JSON : **3 427 802 octets** (`cat | wc -c`), aucun CR, chacun avec `source.sha256` `c2b921ce…`
et 130 renvois « grammaire, l. N » (cas `M_000`) ; sha256 de 235 sources (`src/cgarchi`,
`test/tu_cgarchi_*`, `test/sha256_test_support.h`, CMake, CLI, script, `.gitattributes`).

**MEDIUM-1 reproduit** [M] : `python cgarchi-cli/tests/check_unicode_arguments.py <cgarchi-cli>`
sortie redirigée vers un fichier : 5 lignes VERT puis `UnicodeEncodeError: 'charmap' codec can't
encode character 'Ω'` (cp1252) au contrôle 6, code 1, contrôles 7 à 11 non joués ; même trace
par un tube (`| cat`). En console, la sortie est en UTF-16 et le défaut ne se voit pas.

#### 12.8.1 Prédictions, écrites avant le premier build

| # | Prédiction | Instrument | Appui |
|---|---|---|---|
| RV-a | 157 / 157 documents du txt égaux à l'octet au relevé d'avant | `cmp` | [V par lecture] : aucun code de `src/` modifié |
| RV-b | 140 documents figés égaux à l'octet au relevé d'avant (copies), **3 427 802 octets** (3,27 Mio), 140 + README dans le répertoire | `cmp`, `wc -c` | [M] au relevé ; l'estimation de la décision (4,2 Mo) supposait 30 Ko par document, 24,5 Ko mesurés |
| RV-c | `every_frozen_document_equals_the_document_of_the_txt` vert ; rouge sur un octet altéré (le seul cas nommé), sur un fichier en trop et sur un fichier absent | `TU.exe` | [E] |
| RV-d | Script de la CLI : **13 / 13**, code 0, sortie redirigée vers un fichier et par un tube ; `--timeout 0.001` : 13 rouges, code 1, aucune trace Python | script | [E] |
| RV-e | Table régénérée : 70 lignes ; les 20 lignes des bornes ont les comptes, la structure et les faces des lignes de M au même couple (colonnes, cella) | instrument, lecture de la table | [E] : R9-a (structure et faces identiques d'un module à l'autre sur M) |
| RV-f | Binaire B1 (code final, ancienne table) : `the_table_covers…` rouge (50 lignes au lieu de 70) ; comptes et structure, faces-sommets-valeurs : rouges à l'`ASSERT` de taille | `TU.exe` | [V par lecture] |
| RV-g | Sensibilité, binaire final : pied de la cella à 1 ulp double : valeurs seules changent (comptes, structure, faces, sommets égaux) ; commentaire en tête : comptes et quatre empreintes inchangés ; `metope` : valeurs, et sommets sur la plateforme de la table | `TU.exe` | [V par lecture] (§12.8.0) pour le pied |
| RV-h | Proportionnalité sommet par sommet verte à 1e-5 × étendue | `TU.exe` | [E], confiance moyenne : aucune constante absolue connue dans la grammaire, non vérifiée clé par clé |
| RV-i | Temps MSVC Release : suite figée **10 à 13 s** (70 cas au lieu de 50, 8,0 à 8,5 s en T9) ; propriétés < 2 s ; suite courte `TEST_cgarchi_shape_grammar_doric_temple` ≈ 5,2 s (< 10 s) ; test des documents figés < 1 s | temps gtest | [E] : coût par cas de T9 × 70 |
| RV-j | LOW-1 : sur la plateforme de la table, gain nul (faces et sommets y sont hachés) ; hors de la plateforme (build NP), suite figée **3 à 5 s**, soit un gain de 6 à 8 s | temps gtest, build NP | [E] : part du hachage non séparée en T9 (R9-f) |
| RV-k | `TU` complet depuis la racine : **3 821** tests (3 818 + pied, commentaire, documents figés), 0 échec, 12 sautés, 40 désactivés | `TU.exe` | décompte de T9 (R9-h) |
| RV-l | Parité 140 / 140 sur le binaire de génération de la table et sur le binaire final | `every_admitted_case_equals_the_reference_mesh` | [V par lecture] |
| RV-m | Garde C-122 compilée seule par `cl` : `/O2 /DNDEBUG` → vrai ; sans `NDEBUG`, `/fp:fast`, `/fp:contract` → faux ; `_M_ARM64EC` non joué si l'outil ARM64EC est absent | sonde `cl` | [V par lecture] de la documentation des macros prédéfinies de MSVC |

#### 12.8.2 Builds de preuve : prédictions, écrites avant ces builds

Chaque neutralisation porte sur un fichier de test ou une donnée, restauré par copie, sha256 vérifié.

| Id | Contenu | Rouges prévus | Verts prévus |
|---|---|---|---|
| B1 | code final, ancienne table (50 lignes, ancienne empreinte des valeurs) | les trois tests de la table (RV-f) | sensibilité, propriétés |
| NP | `kFrozenPlatform` forcé faux ; NV : arguments positionnels retirés de l'empreinte ; NL : ligne de l'appel hachée ; NE : `b` dérivé d'une grammaire où `porchColumnOffset` gagne 0,01 m | pied (NV), commentaire (NL), proportionnalité sur les sommets seulement (NE ; étendues vertes) | comptes et structure, `metope` (valeurs), `convention` ; faces-sommets-valeurs et octets des documents **sautés** |
| NG | plateforme de la table ; mutations de `metope` et du pied remplacées par l'identité | `metope` sur sommets **et** valeurs ; pied sur valeurs | le reste |
| ND | données : un octet d'un document figé altéré ; un fichier en trop ; un fichier retiré (sans build) | le test des documents figés, cas ou nom cité | — |

#### 12.8.3 Fait

- **Documents figés** (C-121, R0) : `test/data/cgarchi_doric_temple_documents/`, 140 documents
  (`M_000` à `M_049`, `K_050` à `K_139`) copiés du relevé d'avant, et `README.md` (entrées figées,
  `source.sha256`, renvois « grammaire, l. N » du txt, mode de production, vérification) ; une ligne
  `.gitattributes` : `test/data/cgarchi_doric_temple_documents/*.json text eol=lf`
  (`git check-attr` : `text: set`, `eol: lf`). Test
  `TEST_cgarchi_temple_grammar_reference.every_frozen_document_equals_the_document_of_the_txt`
  (`DocumentFileName`, partagé avec l'instrument). Adaptateur non rebranché (R2).
- **Garde partagée** (C-122, LOW-2) : `test/tu_cgarchi_frozen_platform.h`, incluse par les deux
  fichiers de test ; `_set_FMA3_enable` non ajouté (Dt-44).
- **Empreinte des valeurs** (C-123, MEDIUM-3) : `LoadRecording` relève tous les terminaux de pièces
  (`Grammar::pieces`), `calls` garde les six constructeurs pour les propriétés ; `ValueDigest` ajoute
  les arguments positionnels `Num`.
- **Table** (C-124, LOW-1, LOW-8) : 70 lignes, générée par `DISABLED_print_the_frozen_table` sur le
  binaire B1 (`935c78a8…`), dont la parité est 140 / 140 ; faces et sommets hachés sur la plateforme
  de la table seulement, sauf par l'instrument.
- **Tests** : `a_cella_foot_one_double_ulp_away_changes_the_values_only` (MEDIUM-3),
  `a_comment_line_at_the_head_of_the_grammar_changes_nothing` (LOW-3) ; `metope` : sommets sous
  `kFrozenPlatform` (MEDIUM-2) ; commentaire de règle au lieu du renvoi « (T8 : …) » (LOW-4) ;
  proportionnalité sommet par sommet (LOW-7). Renommés : `the_table_covers_m_and_the_bounds_of_the_module_in_order`,
  `the_counts_and_structure_of_every_case_match_the_table`,
  `the_faces_vertices_and_values_of_every_case_match_the_table` (« fifty » ne vaut plus).
- **Script de la CLI** (C-126, MEDIUM-1, LOW-5) : `sys.stdout` et `sys.stderr` reconfigurés en UTF-8
  (`backslashreplace`) en tête de `main` ; `--timeout` (120 s par défaut) sur chaque
  `subprocess.run`, `TimeoutExpired` rendu en code `None` et contrôle rouge ; `check` ramène `ok` à
  un booléen.
- **Plan de retrait** (§12.4) : R0 ajoutée (faite) ; R1, R2, R5, R7, R8 adaptées (LOW-6 en R8).
- Aucun fichier de `src/` modifié (sha256 des 235 sources du relevé : changent exactement
  `.gitattributes`, le script, la table, `tu_cgarchi_shape_grammar_doric_temple_reference.cpp`,
  `tu_cgarchi_temple_grammar_reference.cpp`).

**Incident d'outillage** [M] : `cmake --preset windows-perso` (reconfiguration demandée après l'ajout
d'un fichier de test) a échoué (`EXTERN_OPENNURBS/include` absent : `CMakeUserPresets.json` désigne
`C:/home/perso/cg_binaries/…`, inexistant sur ce poste) et a réécrit dans `CMakeCache.txt` les quatre
`EXTERN_*` du preset. Valeurs d'avant relues dans les `.vcxproj` générés (`C:/home/dev/extern/…`, les
quatre répertoires existent), rétablies par `cmake -S . -B build/windows-perso -DEXTERN_…` ; le build
suivant n'a recompilé que les deux fichiers de test modifiés. `CMakeUserPresets.json` n'est pas
modifié : à corriger par l'utilisateur.

#### 12.8.4 Mesures (MSVC Release, `build/windows-perso`, lancé depuis la racine)

Binaire final B3 : `TU.exe` sha256 `9d104b48…` ; `cgarchi-cli.exe` inchangé (`6d80f85c…`, non
reconstruit : aucune source de la CLI modifiée). Mémoire libre avant chaque lancement : 2 531 à
2 955 Mio.

| Mesure | Résultat | Instrument | Statut |
|---|---|---|---|
| Documents figés | 140 / 140 égaux à l'octet au relevé d'avant ; **3 427 802 octets** (3,27 Mio ; 3 724 Kio occupés sur disque) ; aucun CR ; 141 fichiers avec le README | `cmp`, `cat \| wc -c`, `du -sk`, `grep $'\r'` | [M] |
| Documents du txt | **157 / 157** égaux à l'octet au relevé d'avant (B3) ; comparateur vu rouge sur un octet ajouté à `R_03.txt`, puis restauré | `diff -rq` | [M] |
| Parité | **140 / 140** sur B1 (15,1 s) et sur B3 (14,3 s) | `every_admitted_case_equals_the_reference_mesh` | [M] |
| Suites ciblées (B3) | courte 19 / 19 (**5,13 s**), figée 7 / 7 (11,1 s), propriétés 8 / 8 (0,57 s), `temple` 23 / 23, `temple_grammar` 14 / 14, `temple_grammar_reference` 13 / 13 : **84 / 84** ; longue 18 / 18 (26,5 s) | `TU.exe --gtest_filter` | [M] |
| Suite figée, temps (B2, 3 exécutions) | 11,21 ; 11,23 ; 11,36 s (T9 : 8,0 à 8,5 s pour 50 cas) ; test des documents figés 112 à 126 ms | temps gtest | [M] |
| LOW-1 | plateforme de la table : gain nul par construction ; build NP (plateforme forcée fausse) : suite figée **4,38 s**, soit 6,8 à 7,0 s de hachage des faces et sommets pour 70 cas | temps gtest | [M] |
| Table régénérée | 70 lignes ; sur les 50 de M, comptes, structure, faces et sommets identiques à la table de T9, empreinte des valeurs changée sur 50 / 50 ; les 20 lignes des bornes ont les comptes, la structure et les faces de M au même couple (colonnes, cella) : 20 / 20 | `awk` sur l'ancienne et la nouvelle table | [M] |
| Script de la CLI | avant (copie du script de T9) : crash `UnicodeEncodeError` au contrôle 6, code 1, sortie vers un fichier et par un tube ; après : **13 / 13**, code 0, fichier (5,97 s) et tube, stderr vide, aucune trace ; P4 `96773b4d`, `e9fb6121`, `5982acd3`, égalité `144e1133` inchangées ; `--timeout 0.001` : 13 rouges (« `_delai_depasse` »), code 1, aucune trace ; `--timeout 0` : code 2 | script | [M] |
| Garde C-122 | sonde `cl` 14.51 (`probe.cpp` incluant l'en-tête) : `/O2 /DNDEBUG` 1 ; sans `NDEBUG` 0 ; `/fp:fast` 0 ; `/fp:contract` 0 ; `/O1 /DNDEBUG` 1 ; garde de T9 sous `/fp:fast` et `/fp:contract` : 1 (rouge) ; `_M_ARM64EC` **non joué** (pas d'outil ARM64 installé) | sonde du scratchpad | [M] |
| Builds | B1, B2, NP, NG, B3 sans avertissement C | journal MSBuild | [M] |

**Builds de preuve** [M] (restauration par copie, sha256 de `reference.cpp` `8e1f5c84…`, de l'en-tête
de garde `d4e9eb31…`, de la table `d2bf1802…` et de `temple_grammar_reference.cpp` `50fa79a2…` vérifiés
avant B3 ; documents figés vérifiés par leurs 141 sha256) :

| Id | Rouges observés | Verts |
|---|---|---|
| B1 | `the_table_covers…` (50 au lieu de 70), comptes et structure, faces-sommets-valeurs (`ASSERT` de taille), et `a_comment_line…` (valeurs : la ligne de référence est celle de l'ancienne table) | `metope`, `convention`, pied, 8 propriétés, documents figés |
| NP | pied (valeurs égales, NV) ; commentaire (« valeurs », NL) ; proportionnalité : 59 048 coordonnées hors tolérance, écart relatif maximal 6,8e-4, étendues vertes (NE) | table (comptes et structure, 4,0 s), `metope` (valeurs seules), `convention` ; sautés : faces-sommets-valeurs et octets des documents (noms vérifiés) |
| NG | `metope` : sommets **et** valeurs égaux (2 assertions) ; pied : valeurs égales | les 5 autres tests de la suite figée |
| ND | octet 1000 de `K_093_8_0.25_aucune.json` : « 20665 octets au lieu de 20665, premier écart à l'octet 1000 » ; `extra.json` : « en trop » ; `M_014_6_0.5_in_antis.json` retiré : « absent » | après restauration : vert |

Écart de manipulation pendant ND, constaté et corrigé : un premier essai visait un nom inexistant
(`K_093_8_0.42_aucune.json`) ; `dd` a créé ce fichier (1 001 octets), que le test a signalé « en
trop ». Fichier supprimé ; 141 fichiers et 141 sha256 vérifiés ensuite.
| `TU` complet (B3, depuis la racine) | **3 821** tests, 284 suites : 3 809 passés, 12 sautés (`ImportScad`, OpenSCAD absent), **0 échec**, 40 désactivés ; 472 039 ms | `TU.exe` | [M] |

#### 12.8.5 Prédictions contre mesures

| # | Prédit | Mesuré | Écart | Cause |
|---|---|---|---|---|
| RV-a | 157 / 157 | 157 / 157 | aucun | — |
| RV-b | 140 égaux, 3 427 802 octets | idem | aucun ; l'estimation de la décision (4,2 Mo) était haute de 23 % | 1 (30 Ko par document supposés, 24,5 Ko mesurés) |
| RV-c | vert ; rouge sur octet, fichier en trop, fichier absent | idem (ND) | aucun | — |
| RV-d | 13 / 13 fichier et tube ; timeout : 13 rouges, code 1 | idem | aucun | — |
| RV-e | bornes = M en comptes, structure, faces | 20 / 20 | aucun | — |
| RV-f | B1 : les trois tests de la table rouges | idem, **plus** `a_comment_line…` | test du commentaire rouge sur B1 | 1 : la prédiction oubliait que sa référence est la ligne de la table, ancienne empreinte des valeurs |
| RV-g | pied : valeurs seules ; commentaire : rien ; `metope` : valeurs et sommets | idem | aucun | — |
| RV-h | proportionnalité verte | verte | aucun | — |
| RV-i | figée 10 à 13 s ; propriétés < 2 s ; courte ≈ 5,2 s ; documents < 1 s | 11,1 à 11,4 s ; 0,57 s ; 5,13 s ; 0,11 s | aucun | — |
| RV-j | NP : 3 à 5 s, gain 6 à 8 s | 4,38 s, gain 6,8 à 7,0 s | aucun | — |
| RV-k | 3 821 tests, 0 échec, 12 sautés, 40 désactivés | idem | aucun | — |
| RV-l | parité 140 / 140 sur B1 et B3 | idem | aucun | — |
| RV-m | garde : 1 / 0 / 0 / 0 ; ARM64EC non joué | idem | aucun | — |

#### 12.8.6 Non vérifié

- ci-linux, `ci-linux-clang-fma`, `ci-windows-release`, `ci-windows-debug`, ASan : non joués (Dt-44,
  Dt-45, Dt-47, Dt-50). Le test des documents figés n'y compare que les noms ; la nouvelle empreinte
  des valeurs n'y est comparée qu'aux tests de sensibilité (références calculées dans le processus).
- `_M_ARM64EC` : exclusion lue, non compilée (aucun outil ARM64 sur le poste). RelWithDebInfo et
  MinSizeRel : admis par la garde, table non comparée sous ces configurations (C-122, [H]).
- Effet de `_set_FMA3_enable (0)` sur la table : non mesuré (option seulement, Dt-44).
- Conversion `bool (ok)` du script : aucun contrôle joué ne produit un verdict non booléen ; la
  conversion est défensive, non vue rouge.
- GLB d'opus : non relevés ; aucun code de `src/` touché.

### 12.9 Retrait du txt (2026-12-16, décision U-23)

#### 12.9.0 Étape 0 : déclencheur, conséquences, dépendances, relevé d'avant

**Déclencheur du §12.4, réuni le 2026-12-16** (U-23 du plan) : (1) accord explicite de l'utilisateur
pour R1 à R8 ; (2)-(3) relevé de CI rapporté par l'utilisateur, consigné tel quel : « tout est vert »
sur le commit poussé alors, étiquette `doric-temple-v1-last` (`86bcd5a`), hors de l'historique de
`main` (§12.10). Interprétation retenue, telle que l'utilisateur la donne : jobs
`ci-linux`, `ci-linux-clang`, `ci-linux-clang-fma`, `ci-windows-release` **au moins** ; détail des
jobs non fourni, **journaux non lus** (source : statut vert rapporté par l'utilisateur). La sortie de
`DISABLED_print_the_frozen_table` sous ci-linux n'est pas fournie : aucune table Linux.

Conséquences inscrites avant toute modification :

- **Dt-34** (contraction FMA des annelets et de l'entablement sous GCC et `ci-linux-clang-fma`) :
  **levée** sur la foi de ce relevé (statut vert rapporté par l'utilisateur, journaux non lus) ;
- **Dt-47** (comptes et structure de la table comparés sous GCC et clang sans y avoir été mesurés) :
  **levée** de même (statut vert rapporté par l'utilisateur, journaux non lus) ;
- **Dt-44** (UCRT, image `ci-windows-release`) : la table MSVC est **verte sur `ci-windows-release`**
  (même source) ; le risque d'un autre processeur ou d'une autre `ucrtbase` reste une hypothèse ;
- **Dt-45** (pas de table Linux) : **inchangée** ;
- PO-1 : sa condition (relevé ci-linux) est tenue au sens de U-23 ; C-7 inchangée (table MSVC seule).

**Vérification des dépendances (règle d'arrêt)** [M, `rg --no-ignore --hidden` sur tout le dépôt
hors `build/` et `.git/`, motifs `classical_temple_grammar`, `TempleGrammar`, `DoricTempleGrammar`,
`grammar_doric_temple\.txt`, `builtinCallsOnly`, `temple-params`, `DeriveTempleMonument`, puis
`"temple"`, `cgarchi-cli .* temple`, `TEST_cgarchi_temple_grammar`, `ClassifyTxtError`,
`TxtRefusalDifference`, `TxtDerivation`, `the_txt_interpreter` ; minorant au sens strict : une
indirection hors texte échappe à `rg`] :

| Consommateur | Résultat | Décision |
|---|---|---|
| `cgarchi-cli/mcp/cgarchi_mcp.py` (serveur MCP) | n'appelle que `data`, `defaults`, `levels`, `column`, `colonnade` (lecture de `run_cli`, l. 81-300) ; « temple » n'y apparaît que dans une description du jeu de données `hephaistos` | aucun lien : retrait possible |
| `maker/`, `opus.cli/`, `sinaia/`, `sulina/`, `vecna/`, `.github/`, `tools/`, `bench/`, scripts racine, `CMakePresets.json`, `test/CMakeLists.txt`, `test/slow_tests.cmake` | 0 occurrence | aucun lien |
| `opus/maquette` (non suivi par git) | `g.name = "temple"` (groupe three.js), sans lien | aucun lien |
| `cgarchi-cli/main.cpp`, `cgarchi-cli/tests/check_unicode_arguments.py` | `temple`, `temple-params`, include | dans le plan (R6) |
| `src/cgarchi` (en-têtes, CMake, `shape_grammar_core_expr.*`, `shape_grammar_temple.h`) | include, embarquement, `builtinCallsOnly`, commentaires | dans le plan (R7) |
| `test/` (sept fichiers) | dans le plan (R1 à R5) | — |
| Documents (`src/cgarchi/docs`, `debt_cgarchi.md`, README des documents figés) | renvois | dans le plan (R8) |
| `src/cgarchi/data/grammar_doric_temple.grammar` (commentaires l. 4-13, 48, 81), `shape_grammar_core.cpp:458`, `shape_grammar_core_language.cpp:1143` | renvois au txt dans des **commentaires** | hors de la liste du §12.4 : voir §12.9.3 |

Aucun consommateur hors du périmètre du plan : rien n'est retenu.

**Relevé d'avant**, pris avant toute modification de source : build incrémental de contrôle (`TU`,
`cgarchi-cli`, `opus` : rien recompilé hors l'embarquement, binaires inchangés), puis copies
`TU_before_rt.exe` (`9d104b48…`, binaire B3 du §12.8.4), `cgarchi-cli_before_rt.exe` (`6d80f85c…`),
`opus_before_rt.exe` (`2b8357f7…`) ; table figée `d2bf1802…` ; sha256 des 141 fichiers de
`test/data/cgarchi_doric_temple_documents/` et de 452 sources suivies (`src/cgarchi`, `test/` hors
données, CLI, `.gitattributes`) ; copie des 140 documents. Les mesures qui exigent un lancement (liste
des tests, GLB d'opus et de `grammar`, script de la CLI) sont faites sur ces copies, dont les octets
ne changent plus : résultats au §12.9.4.

#### 12.9.1 Prédictions, écrites avant le premier build

Ce qui est retiré, et comment chaque test retiré est remplacé : §12.9.3 (table avant / après).

| # | Prédiction | Instrument | Appui |
|---|---|---|---|
| RT-a | `TU` : **3 828** tests listés (3 861 − 14 `temple_grammar` − 15 `temple_grammar_reference` − 3 `the_txt_interpreter_*` − 2 parités au txt − 1 instrument `DISABLED_measure_reference_without_pediment_and_cella` + 1 test des noms des documents figés + 1 par la scission de `every_block_and_the_entablature_foot_equal_the_document` en blocs (documents figés, plateforme de la table) et pied (document adapté, partout), C-128), dont **37** désactivés (40 − 2 − 1) : **3 791** exécutés ; 283 suites listées, **282** exécutées (285 et 284 avant ; `TEST_cgarchi_classical_colonnade_cost` n'a que des tests désactivés) | `--gtest_list_tests` | décompte des `TEST` des fichiers touchés [V par lecture] ; base : liste d'avant [M] (3 861 listés, 40 désactivés, 285 suites). **Correction avant le premier build** : la première écriture partait des 3 821 tests *exécutés* du §12.8.4 comme s'ils étaient listés, et de 101 tests pour `…_language` (mesure du §11.9.6, autre objet) ; la seconde ajoute la scission du test blocs et pied (conception de R1 arrêtée) |
| RT-b | Suites après retrait (tests listés, dont désactivés) : `…_doric_temple` 19 (19 − 1 + 1 ; le test P5 renommé `every_refused_case_is_refused_in_its_category_on_its_subject`, la voie txt retirée), `…_doric_temple_long` 24 dont 7 désactivés (26 − 2), `…_frozen` 8 dont 1 et `…_properties` 8 inchangés, `…_temple` 25 dont 1 (24 + 1), `…_language` 80 (83 − 3) ; `TEST_cgarchi_temple_grammar` et `TEST_cgarchi_temple_grammar_reference` absentes | liste | idem |
| RT-c | Mutations rebasées (C-127) : **mêmes comptes de cas rouges** qu'avant (10 / 10, 140 / 140, motifs P3 inchangés) : la référence nouvelle est égale à l'octet à l'ancienne sur les 140 cas (parité 140 / 140 du §12.8.4) | suite longue | [V par lecture] |
| RT-d | F-data sur les documents figés (C-128 a) : vert sous MSVC Release, mêmes comptes de rouges des réécritures fautives qu'au relevé de T7-T8 (les documents figés sont, à l'octet, ceux du txt sur cette plateforme, R0) | suite courte | [V par lecture] |
| RT-e | Comparaisons en mémoire sur le document adapté (C-128 b) : cumuls et axes 140 / 140, pied 140 / 140, N6 au bit 140, axes d'angle, refus de la cella identique à `BuildMonumentMesh` du document adapté | suite courte | [E], confiance haute : F-data (C-63) établit l'égalité des 125 clés, des suites, du polygone et des drapeaux entre l'adaptateur et le document du txt ; les conversions ne lisent rien d'autre (C-63, C-71) |
| RT-f | Adaptateur R2 sur les 140 documents figés : 140 / 140 ; `the_whole_default_temple_equals_build_temple_mesh` vert | suite `temple` | les documents figés sont ceux du txt à l'octet |
| RT-g | Table figée verte, fichier inchangé (`d2bf1802…`) ; 140 documents inchangés à l'octet (le README seul change) | `TU.exe`, sha256 | aucune sortie de la voie `.grammar` touchée |
| RT-h | GLB d'opus inchangés : Parthénon `12891bd6…`, extérieur `e26a5802…`, Héphaïsteion `6d494195…`, extérieur `693bfeb8…`, Arès `036a7bff…` ; GLB de `cgarchi-cli grammar` sur les 3 cas P4 inchangés : `96773b4d…`, `e9fb6121…`, `5982acd3…` | `opus`, `cgarchi-cli grammar`, sha256 | `opus` ne lie aucun symbole de `classical_temple_grammar` (aucun appelant, §12.9.0) ; `builtinCallsOnly` retiré sans changer la branche du `.grammar` [V par lecture] |
| RT-i | Script de la CLI (R6) : **9 / 9** verts (contrôles 5, 10 retirés, 6 réduit aux trois GLB de `grammar`, 7 et 8 portés sur `column`), code 0 ; sur le binaire Debug du 2026-12-03 (antérieur à C-112), le STL hors ANSI (8) rouge | script | [E] pour le binaire Debug (`fopen` d'un chemin ANSI approché : `Ω` → `O`, code 0, §11.9.0) |
| RT-j | `TU`, `cgarchi-cli`, `opus` sans avertissement (reconstruction complète de `cgarchi-cli` et des fichiers de test touchés) ; `grep classical_temple_grammar` = 0 hors documents ; noyau sans `#include` de domaine | journal MSBuild, `rg` | — |
| RT-k | Temps MSVC Release : suite courte 3 à 6 s (5,13 s au §12.8.4 ; les documents du txt remplacés par la lecture de documents figés et une dérivation sans pièces par cas) ; suite longue 9 à 15 s (26,5 s dont 14,3 s de parité retirée ; références par dérivation de la grammaire, ≈ 70 ms par cas [E, §3.5 PO-5]) ; suite `temple` ± 1 s | temps gtest | [E] |
| RT-l | `TU` complet depuis la racine : 3 791 tests exécutés, **0 échec**, 12 sautés (`ImportScad`), 37 désactivés | `TU.exe` | RT-a |

#### 12.9.2 Builds de preuve : prédictions, écrites avant ces builds

Chaque neutralisation porte sur un fichier de test ou une donnée, restauré par copie, sha256 vérifié.
Une neutralisation au moins par famille de tests rebasés.

| Id | Contenu | Rouges prévus | Verts prévus |
|---|---|---|---|
| NB | mutations remplacées par l'identité : N3 (`MetopeOffsetText`), N6 (`WithoutFloatFoot`), réécriture d'`entasisHeight` (`a_rewritten_tree_is_red`), N7a (`ReassociatedKrepisText`) | `a_metope_offset_by_one_float_ulp_is_red` (0 au lieu de 10), `an_entablature_foot_without_the_float_rounding_is_red` (longue, 0 au lieu de 10), `an_entablature_foot_without_the_float_rounding_is_red_at_the_bit` (0 au lieu de 140), `a_rewritten_tree_is_red` (0), `reassociated_krepis_sums_are_red_at_the_bit` (0) | les autres tests des deux suites |
| NR | `ReferenceMesh` dérive le texte N3 au lieu du texte embarqué | `the_mutation_cases_are_green_on_the_grammar` (10 au lieu de 0), `a_metope_offset_by_one_float_ulp_is_red`, `a_wrong_address_is_red_on_p3_only`, et les bases des trois tests de spécificité [E pour la liste exacte] | les tests de la suite courte |
| ND1 | donnée : une décimale de `columns.height` du document figé `M_014_6_0.5_in_antis.json` altérée | `every_shared_let_equals_its_key_of_the_document` et `every_block_and_the_entablature_foot_equal_the_document`, sur ce seul cas | adaptateur R2 (document → grammaire engendrée → données : cohérent avec lui-même), table, suites `long` |
| ND2 | donnée : un fichier en trop, puis un document retiré | test des noms des documents figés (« en trop », « absent ») ; documents retirés : en outre les tests qui le lisent | — |
| NS | script de la CLI sur `cgarchi-cli` Debug du 2026-12-03 | contrôle 8 (STL hors ANSI) au moins | — |

#### 12.9.3 Fait : ce qui est retiré, table avant / après des tests

Exécuté selon le §12.4, dans l'ordre R1 à R8 ; R0 (documents figés) était fait (U-22).

| Étape | Fait |
|---|---|
| R1 | `tu_cgarchi_shape_grammar_doric_temple.cpp` : `ReferenceMesh` dérive le texte embarqué (C-127) ; `ReferenceOf` prend sommets, faces et parties, contrôles de contiguïté et de couverture gardés ; `CachedReference` exige `MeshParts (c)` parties (le contrôle de structure de l'ancien test de parité, sur les 20 cas de mutation) ; `DocumentOf` remplacé par `FrozenDocumentOf` (C-128 a) et `AdaptedDocumentOf` (C-128 b) ; `SameReference` et `<chrono>` retirés avec leur seul usage ; P5 réduit à la voie `.grammar` |
| R2 | `tu_cgarchi_shape_grammar_temple.cpp` : `DocumentOf` lit le document figé (C-129) ; mesure txt retirée de `DISABLED_measure_unit_costs_at_twelve_columns` ; test des noms des documents figés ajouté |
| R3 | `tu_cgarchi_shape_grammar_language.cpp` : 3 tests, `TxtWithSeries`, `TxtDerivation`, includes `classical_temple_grammar.h` et `nlohmann/json.hpp` retirés |
| R4 | `tu_cgarchi_temple_grammar_refusals.h` : `Classified`, `ClassifyTxtError`, `TxtRefusalDifference`, includes `<regex>`, `<sstream>`, `<exception>`, `classical_temple_grammar.h` retirés ; en-tête réécrit |
| R5 | `test/tu_cgarchi_temple_grammar.cpp`, `test/tu_cgarchi_temple_grammar_reference.cpp` supprimés |
| R6 | `cgarchi-cli/main.cpp` : `temple`, `temple-params`, aide, en-tête, includes `classical_temple_grammar.h` et `classical_monument.h` (sans autre usage) retirés ; script à 9 contrôles (C-130) |
| R7 | `src/cgarchi/classical_temple_grammar.{h,cpp}`, `src/cgarchi/data/grammar_doric_temple.txt` supprimés ; bloc d'embarquement retiré de `src/cgarchi/CMakeLists.txt` ; `ExprSyntax::builtinCallsOnly` retiré (seul appelant non défaut : `kGrammarExpr`, branche `.grammar` inchangée) ; commentaires du noyau (`shape_grammar_core_expr.h`, `shape_grammar_temple.h`) ; README des documents figés (dernier état qui contient le txt : étiquette `doric-temple-v1-last`, commit `86bcd5a`, hors de l'historique de `main` ; `3442ad1`, parent dans `main`, porte le txt aux mêmes octets, §12.10) |
| R8 | spécification §11, plan (U-23), ce document, dettes (§9.15) ; ligne `src/cgarchi/data/*.txt` de `.gitattributes` retirée (aucun `.txt` sous `src/cgarchi/data`, `ls` [M]) ; commentaire du bloc v2 de `src/cgarchi/CMakeLists.txt` réécrit ; constat dans `cga_grammar_feasibility.md` (3 lignes) et `shape_grammar_feasibility.md` (4 lignes) |
| Hors liste du §12.4 | deux commentaires de code qui renvoyaient au txt, réécrits sans changer le code : `shape_grammar_core.cpp` (compte arrondi, « règle du txt »), `shape_grammar_core_language.cpp` (mots réservés, « mots du txt ») ; `test/tu_cgarchi_doric_temple_documents.h` ajouté (C-129) ; commentaires de `grammar_doric_temple.grammar` **non** modifiés (Dt-52) |

Liste des tests : avant 3 861 listés (40 désactivés, 285 suites), après **3 828** (37 désactivés, 283
suites) [M, `--gtest_list_tests` des deux binaires, comparaison nom par nom]. 37 noms retirés, 4
ajoutés (3 861 − 37 + 4 = 3 828 ; 37 = noms de la première colonne de la table qui suit, comptés au
§12.10).

| Test retiré (suite) | Remplaçant, ou justification |
|---|---|
| `temple_grammar.the_embedded_grammar_declares_the_five_parameters` | `properties.the_grammar_declares_the_five_parameters_and_their_defaults` |
| `temple_grammar.the_default_temple_is_read_strictly_and_built_whole` | `properties.the_default_temple_is_built_whole` ; `source.sha256` et rapport des parties : sans objet (aucun document sur la voie `.grammar`, §12.2) |
| `temple_grammar.the_peristyle_follows_the_triglyph_rhythm` | `properties.the_peristyle_follows_the_triglyph_rhythm` |
| `temple_grammar.the_module_scales_the_temple` | `properties.the_module_scales_the_temple` |
| `temple_grammar.without_cella_only_the_peristyle_is_built` | `properties.without_cella_only_the_peristyle_and_its_pediment_are_built` |
| `temple_grammar.every_column_count_of_the_domain_builds` | `properties.every_column_count_of_the_domain_builds_its_porches` |
| `temple_grammar.every_value_cites_its_rule` | `properties.every_value_cites_its_line_and_its_provenance` |
| `temple_grammar.parameters_outside_their_domain_are_refused` | `doric_temple.every_refused_case_is_refused_in_its_category_on_its_subject` (17 cas de R) ; `core` E8 (§11.7) |
| `temple_grammar.a_minimal_grammar_derives_its_block` | sans objet : langage `doric-temple/v1` (§11.7) |
| `temple_grammar.guards_choose_the_first_true_alternative` | `core` E3 (§11.7) |
| `temple_grammar.each_expands_a_list` | `core` E11 (§11.7) |
| `temple_grammar.parse_errors_name_their_line`, `…derivation_errors_name_their_line` | `language` (grammaires fautives, catégorie, sujet, ligne), `core` (§11.7) |
| `temple_grammar.sha256_matches_the_reference_vectors` | `properties.the_sha256_of_the_tests_matches_the_reference_vectors` ; `TempleGrammarSha256` retirée (Dt-46) |
| `temple_grammar_reference.the_corpus_is_the_one_of_the_plan` | `temple.the_frozen_documents_are_the_admitted_cases_and_their_readme` (140 noms, dont les voisins des bornes au texte `%.17g`) ; `frozen.the_table_covers_m_and_the_bounds_of_the_module_in_order` |
| `temple_grammar_reference.every_frozen_document_equals_the_document_of_the_txt` | partie « répertoire » : `temple.the_frozen_documents_are_the_admitted_cases_and_their_readme` ; partie « égal au txt » : disparaît avec le txt, comme prévu par U-22 (1) |
| `temple_grammar_reference.every_admitted_case_has_the_reference_counts`, `…the_reference_counts_follow_the_peristyle_and_the_krepis` | `frozen.the_counts_and_structure_of_every_case_match_the_table` (70 cas, toute plateforme) ; contrôle `MeshParts` de `CachedReference` (20 cas de mutation) |
| `temple_grammar_reference.instrument_the_counts_see_one_part_more` | instrument des comptes de la voie txt : sans objet ; la sensibilité de la table a ses propres tests (`frozen.a_metope_one_double_ulp_away_changes_vertices_and_values` et les deux suivants) |
| `temple_grammar_reference.the_txt_chain_is_deterministic_on_the_admitted_corpus` | sans objet (chaîne txt) ; le déterminisme de la voie `.grammar` est exigé par la table (égalité au bit à chaque exécution) |
| `temple_grammar_reference.instrument_the_mesh_comparison_sees_each_alteration` | comparateur de la frontière txt : sans objet ; le comparateur P1-P3 des mutations est vu rouge par `a_wrong_address_is_red_on_p3_only` et par le build de preuve NR (§12.9.2) |
| `temple_grammar_reference.every_document_value_lands_bit_exact_in_its_field`, `…instrument_the_document_comparison_sees_each_alteration` | frontière JSON → `MonumentData` du document du txt : sans objet ; la lecture `ParseMonument` des 140 documents figés reste exercée (`temple.every_admitted_case_lands_bit_exact_through_the_adapter`, `FrozenDocumentOf`), sans comparaison champ par champ au JSON. **Perte nommée** |
| `temple_grammar_reference.single_product_keys_equal_their_independent_recomputation`, `…instrument_the_recomputation_sees_one_ulp` | recalcul indépendant des 75 clés à un produit du txt : sans objet ; sur la plateforme de la table, `doric_temple.every_block_equals_the_frozen_document` compare les blocs de la grammaire aux valeurs du txt figées ; hors plateforme, **perte** (Dt-51) |
| `temple_grammar_reference.every_refused_case_is_refused_by_derive_in_its_category`, `…instrument_the_refusal_check_sees_a_wrong_category_or_subject` | voie txt : sans objet ; voie `.grammar` : `doric_temple.every_refused_case_is_refused_in_its_category_on_its_subject`, `doric_temple.a_grammar_without_the_even_columns_requirement_is_red_on_p5` (voit un cas admis et une catégorie fausse) |
| `temple_grammar_reference.DISABLED_print_the_counts_of_the_admitted_corpus`, `…DISABLED_write_the_derived_documents` | instruments de la voie txt ; les documents ne se régénèrent plus (Dt-49) ; `frozen.DISABLED_print_the_frozen_table` reste |
| `doric_temple.the_default_case_equals_the_reference_mesh`, `doric_temple_long.every_admitted_case_equals_the_reference_mesh` | parité au txt : remplacée par la table figée (C-115, C-122) : comptes et structure des 70 cas partout, sommets, faces et valeurs sous MSVC Release. **Perte nommée** : les 70 cas de K hors bornes n'ont plus de comparaison au bit du maillage (la table ne porte que M et les bornes du module, U-22) ; leurs valeurs restent comparées par F-data sur la plateforme de la table |
| `doric_temple.every_block_and_the_entablature_foot_equal_the_document` | scindé : `doric_temple.every_block_equals_the_frozen_document` (C-128 a) et `doric_temple.every_entablature_foot_equals_the_layout_of_the_adapted_document` (C-128 b) |
| `doric_temple.every_refused_case_is_refused_in_the_same_category_on_both_paths` | renommé `doric_temple.every_refused_case_is_refused_in_its_category_on_its_subject`, ligne txt retirée |
| `doric_temple_long.DISABLED_measure_reference_without_pediment_and_cella` | instrument qui mesurait la référence du txt contre `BuildTempleMesh` : sans objet |
| `language.the_txt_interpreter_refuses_a_too_deep_expression_without_exhausting_the_stack` | `language.deep_expressions_are_refused_without_exhausting_the_stack`, `language.the_deepest_admitted_grammar_loads` |
| `language.the_txt_interpreter_refuses_a_list_bound_beyond_two_to_the_53` | `core.a_list_bound_beyond_two_to_the_53_is_refused_without_growing` |
| `language.the_txt_interpreter_admits_a_list_bound_at_two_to_the_53` | `core.a_list_bound_at_two_to_the_53_is_admitted_with_exact_values` |

Les tests rebasés gardent leur nom : la suite longue (mutations, contre la référence C-127), les
rouges F-data (contre les documents figés), N6 au bit, cumuls et axes au bit, axes d'angle, refus de
la cella (contre le document adapté), adaptateur (contre les documents figés). Le test
`the_mutation_cases_are_green_on_the_grammar` compare désormais le texte embarqué en LF à sa propre
dérivation : il ne prouve plus la parité, il garde la base des mutations (rouge sous NR).

#### 12.9.4 Mesures (MSVC Release x64, poste de développement, 2026-12-16)

Builds : reconfiguration par `cmake -S . -B build/windows-perso` après les suppressions ; `cgarchi-cli`,
`opus`, `TU` : 0 avertissement, 0 erreur [M, journal MSBuild] ; 40 s.

| Contrôle | Avant | Après |
|---|---|---|
| Liste des tests | 3 861 listés, 40 désactivés, 285 suites | 3 828, 37, 283 |
| Suite courte `…_doric_temple` | 19 / 19, 5,07 s (binaire d'avant, même session) | 19 / 19, 6,52 s |
| Suite longue `…_doric_temple_long` | 18 / 18, 31,3 s (même session ; 26,5 s au §12.8) | 17 / 17, 15,4 s |
| `…_frozen` | 7 / 7 | 7 / 7, 11,9 s |
| `…_properties` | 8 / 8 | 8 / 8, 0,70 s |
| `…_temple` | 23 / 23 | 24 / 24, 1,89 s |
| `…_language` | 83 / 83 | 80 / 80, 0,06 s |
| Comptes de rouges imprimés par la suite courte (F-data, N6, N7a, axes) | 30, 40, 60, 32, 10 / 70, 140, 124, 60 | identiques ligne à ligne [M, `diff`] |
| Table figée `test/tu_cgarchi_shape_grammar_doric_temple_frozen_table.h` | `d2bf1802…` | inchangée [M, sha256] |
| 140 documents figés | sha256 relevés | 140 / 140 inchangés ; README seul modifié (R7) |
| GLB d'opus : Héphaïsteion, extérieur, Parthénon, extérieur, Arès | `6d494195`, `693bfeb8`, `12891bd6`, `e26a5802`, `036a7bff` | identiques [M, sha256 complet] |
| GLB de `cgarchi-cli grammar` (6 / 0,5 / in_antis ; 4 / 0,37 / aucune ; 12 / 2,45 / in_antis) | `96773b4d`, `e9fb6121`, `5982acd3` | identiques |
| Script de la CLI | ancien script sur la CLI d'avant : 13 / 13 | nouveau script sur la CLI finale : **9 / 9**, code 0, 2 s |
| Noyau sans en-tête de domaine | — | 0 `#include` de `classical_*`, `gothic_*`, `architecture_*` dans `shape_grammar_core*` [M, `grep`] |
| `grep classical_temple_grammar` hors documents | — | 0 dans le code et les scripts ; restent les documents (`*.md`) et le champ `derivedBy` des 140 documents figés (données, Dt-49) |
| `TU` complet depuis la racine | 3 821 exécutés, 0 échec, 472 s (§12.8.4) | **3 791 exécutés, 282 suites, 3 779 passés, 12 sautés (`ImportScad`), 0 échec, 37 désactivés, 455 s**, code 0 |

Builds de preuve (§12.9.2), sur un binaire dont `TU` porte des commutateurs d'environnement,
sources restaurées par copie puis vérifiées par sha256 (`295cd555…`, `1b746fde…`), binaire reconstruit :

| Id | Prévu | Mesuré |
|---|---|---|
| NB | rouges : `a_metope_offset_by_one_float_ulp_is_red`, les deux N6, `a_rewritten_tree_is_red`, `reassociated_krepis_sums_are_red_at_the_bit` (§12.9.2) ; portée étendue avant ce build à la réécriture de `hautMur` et à l'altération d'un ulp de l'adaptateur, d'où `a_refactored_let_is_red` et `the_adapter_comparison_sees_one_float_ulp`, prévus en écrivant le commutateur, non consignés avant le build | les 7 prévus rouges (0 cas rouge au lieu de 10, 140, 124, 40, 30 ; 0 champ au lieu de 1) ; **en plus** : les 7 tests de plages de `temple` (leur contrôle d'altération passe par la même fonction `Number` neutralisée) et `a_metope_face_offset_is_red_on_the_entablature_only` (sa ligne de contrôle réutilise N3). Prévision incomplète, rouges cohérents ; 45 autres verts |
| NR | rouges : `the_mutation_cases_are_green_on_the_grammar` (10 au lieu de 0), `a_metope_offset_by_one_float_ulp_is_red` (0 au lieu de 10), `a_wrong_address_is_red_on_p3_only` ; autres [E] | les 3 prévus, plus `a_metope_face_offset…`, `a_tympanum_face_offset…`, `a_threshold_projection_offset…` (rouges « sur la seule famille » faussés par une référence décalée) ; 30 verts |
| ND1 | `columns.height` de `M_014_6_0.5_in_antis.json` à `5.5500000000000007` : rouges `every_shared_let…` et `every_block_equals_the_frozen_document` sur ce seul cas ; adaptateur, table, propriétés verts | conforme, plus `a_distributed_lintel_height_is_red` (il signale tout écart autre que le linteau : `columns.height`) ; 55 verts ; fichier restauré, sha256 vérifié |
| ND2 | fichier en trop : seul le test des noms rouge ; document retiré : le test des noms et ses lecteurs | fichier en trop : seul `the_frozen_documents_are…` rouge (« en trop : K_999_extra.json ») ; document retiré : le test des noms (« absent : M_014_6_0.5_in_antis.json »), les 7 tests F-data sur documents figés et 21 tests de `temple` qui lisent ce cas (`DefaultTemple`) ou les 140 documents ; fichier restauré, sha256 vérifié |
| NS | script sur `cgarchi-cli` Debug du 2026-12-03 : contrôle STL hors ANSI rouge au moins | 0 / 9 : pas de commande `grammar` (code 2) ; STL hors ANSI écrit sous un nom approché (code 0) ; STL accentué écrit mais JSON refusé (« invalid UTF-8 byte », code 1), le défaut corrigé par C-112 |

Prédictions contre mesures :

| # | Mesure | Verdict |
|---|---|---|
| RT-a, RT-b | 3 828 / 37 / 283 ; suites aux comptes prévus | vrai (après les deux corrections écrites avant le build) |
| RT-c | mêmes comptes de rouges de la suite longue (EXPECT_EQ verts) | vrai |
| RT-d | F-data verts, mêmes rouges | vrai |
| RT-e | comparaisons sur le document adapté vertes (pied 140, cumuls et axes 140, N6 140 / 140, axes d'angle, refus de la cella) | vrai |
| RT-f | adaptateur 140 / 140 sur les documents figés | vrai |
| RT-g | table et documents inchangés | vrai |
| RT-h | 8 GLB inchangés | vrai |
| RT-i | script 9 / 9 ; Debug ancien rouge au contrôle STL hors ANSI | vrai ; le Debug ancien est rouge partout (pas de `grammar`) |
| RT-j | 0 avertissement ; `grep` ; noyau | vrai |
| RT-k | courte 3 à 6 s ; longue 9 à 15 s ; `temple` ± 1 s | **faux** pour la courte (6,52 s : le test du pied dérive deux fois chaque cas, document adapté puis pieds, 1,7 s au lieu de 0,9 s pour l'ancien test commun) ; **faux de peu** pour la longue (15,4 s) ; vrai pour `temple` (1,89 s) |
| RT-l | 3 791 exécutés, 0 échec, 12 sautés, 37 désactivés | vrai |

Le hash de `TU.exe` change d'un build à l'autre à sources égales (horodatage, GUID de PDB) : les
garde-fous portent sur les sorties, pas sur les binaires.

#### 12.9.5 Non vérifié

- **CI** : verte sur `9d7bc49`, le commit de `main` qui livre ce retrait (statut vert rapporté par
  l'utilisateur, journaux non lus ; détail des jobs non fourni). Sous GCC et clang, F-data (`let`,
  blocs) est sauté (Dt-51) : un vert Linux ne juge pas ces comparaisons. Que les comparaisons sur le
  document adapté, l'adaptateur et le test des noms aient tourné sous Linux reste une hypothèse [H] :
  le statut ne nomme pas les jobs.
- ASan : non joué.
- Le script de la CLI hors Windows (page de code UTF-8) : non joué.
- Le serveur MCP de la CLI : non lancé ; il n'appelle pas `temple` [M, lecture].

#### 12.9.6 Ce qui reste

- Dt-51 (F-data et maillage de K hors plateforme ou hors table), Dt-52 (commentaires de la
  grammaire), Dt-53 (restes de la syntaxe du txt dans le noyau), Dt-45 (table Linux), Dt-7 (référence
  figée), Dt-48 (script hors CI).
- Hors du périmètre de ce lot, à décrire seulement : aucun changement requis dans `maker/web/*`,
  `sinaia/*`, `.github/*` (aucune dépendance trouvée, §12.9.0).

### 12.10 Revue du retrait (2026-12-16)

Base : `9d7bc49` (« grammar », `main`, parent `3442ad1`). CI verte sur `9d7bc49` (statut vert rapporté
par l'utilisateur, journaux non lus). Conventions C-131, C-132 ; dettes : `debt_cgarchi.md` §9.16.

#### 12.10.1 Fait

| Point | Fait |
|---|---|
| Traçabilité (HIGH) | Les renvois au dernier état qui contient le txt citent l'étiquette `doric-temple-v1-last` (commit `86bcd5a`), hors de l'historique de `main` : `main` passe de `3442ad1` à `9d7bc49` sans commit qui contienne les deux voies. Sites : README des documents figés, §12.9.0, R7, C-121 amendée (ligne U-23 du registre), U-23 du plan, constat de `cga_grammar_feasibility.md` (3), `shape_grammar_feasibility.md` (4), `temple_grammar_language.md` (1). Détecteur [M, `grep -rn 86bcd5a` hors `build/` et `.git/`] : 12 lignes avant, 0 ligne sans l'étiquette après. Le README précise, d'après `git ls-tree 3442ad1` [M], que `3442ad1` porte le txt (sha256 `c2b921ce…`) et son interprète, mais ni la voie `.grammar`, ni l'outil d'écriture, ni les tests de parité, ni les documents. L'étiquette `doric-temple-v1-last` : l'utilisateur dit l'avoir poussée, mais aucune vérification locale n'a été possible (git ls-remote refusé faute de clé SSH). |
| `ExprSyntax` (MEDIUM) | C-131 : syntaxe obligatoire (constructeur `explicit`, `std::invalid_argument` si nulle), arguments par défaut retirés, `IsExprKeyword` retirée (aucun autre appelant [M, grep sur tout le dépôt]) ; garde de `Evaluator::Eval` (nom inconnu sans résolveur, arité des fonctions du noyau). Commentaire de `shape_grammar_core_language.cpp` qui citait `IsExprKeyword` réécrit. Quatre tests dans `tu_cgarchi_shape_grammar_core.cpp` et deux `static_assert`. Dt-53 levée |
| §12.9.5 (MEDIUM) | Remplacé : CI verte sur `9d7bc49`, statut vert rapporté par l'utilisateur, journaux non lus ; l'exécution Linux des comparaisons hors F-data reste [H] (jobs non nommés). Ligne T9 du §1 mise à jour |
| Compte des tests retirés (LOW) | 37, non 38 : noms de la première colonne de la table du §12.9.3 [M, extraction des noms entre accents graves, 37 sur 30 lignes] ; 3 861 − 37 + 4 = 3 828 |
| C-130 (LOW) | `defaults --order dorique`, valeur du script (`check_unicode_arguments.py`, l. 119) |
| En-tête du test de référence (LOW) | Renvois au txt retirés ; il énonce la table et les propriétés |
| Rang → nom de fichier (LOW) | `FileNameOf` dans `test/tu_cgarchi_doric_temple_documents.h` ; `tu_cgarchi_shape_grammar_temple.cpp` et `tu_cgarchi_shape_grammar_doric_temple.cpp` l'appellent (C-132) |
| Copie vers le répertoire de ctest (LOW) | `test/CMakeLists.txt` supprime `${TU_RUN_DIR}/test/data/cgarchi_doric_temple_documents` avant la copie (C-132) ; `CMakeLists.txt` racine non touché. Le reste de `test/data` : Dt-54 |
| Colonnes de `cga_grammar_feasibility.md` (LOW) | Trois constats déplacés : l. 621 (« Effort » → « Contenu »), l. 658 (« Cause » → « Résultat », « instrument retiré, mesure non rejouable telle quelle »), l. 284 (« Impact » → « Usage actuel ») ; même défaut corrigé dans `shape_grammar_feasibility.md` l. 301 (« Référence » → « Réutilisation »). Nombre de `|` par ligne inchangé, autres lignes identiques [M, `diff`] |

#### 12.10.2 Preuves rouge puis vert

| Preuve | Rouge (avant) | Vert (après) |
|---|---|---|
| `…core.the_expression_core_refuses_a_call_it_cannot_resolve` | code d'avant : `foo(2, 3)` rend 3 (traité comme `max`) | vert |
| `…core.the_expression_core_refuses_a_builtin_of_the_wrong_arity` | code d'avant : 5 arités fausses acceptées (`floor(1.5, 2)` rend 1, etc.) | vert |
| `…core.the_expression_core_reads_only_the_arguments_present` | code d'avant : exception SEH 0xc0000005 (lecture de `e.args[1]` hors bornes). Un premier essai de `foo(2)` avait levé une faute d'évaluation par hasard (comportement indéfini), d'où son passage dans ce test | vert |
| `…core.an_expression_syntax_without_reserved_words_is_refused` | sans objet (API nouvelle) | vert |
| `static_assert` (pas de construction par défaut ; pas de conversion implicite) | erreur C2338 sous deux neutralisations successives de l'en-tête ; en-tête restauré par copie, sha256 `b47bcfcd…` vérifié | compile |
| Orphelin dans le répertoire de ctest | `K_999_orphelin.json` déposé à la main : `the_frozen_documents_are…` rouge depuis `TU_RUN_DIR` (« en trop ») | après build : orphelin effacé, 141 fichiers, test vert |

#### 12.10.3 Mesures (MSVC Release x64, `build/windows-perso`, 2026-12-16)

| Contrôle | Résultat |
|---|---|
| Builds `TU`, `cgarchi-cli`, `opus` | 0 avertissement de compilation ; seul l'avertissement de configuration `EXTERN_GOOGLETEST`, antérieur ; 39 s |
| Liste des tests | 3 832 listés (3 828 + 4), 37 désactivés, 283 suites [M, `--gtest_list_tests`] |
| `*shape_grammar*` depuis la racine | 228 / 228, 41,2 s : `core` 46, `doric_temple` 19 (6,8 s), `doric_temple_long` 17 (14,0 s), `frozen` 7 (11,8 s), `properties` 8, `language` 80, `objects` 27, `temple` 24 |
| Table figée et 140 documents | sha256 identiques au relevé d'avant (141 OK, table `d2bf1802…`) ; README seul modifié |
| GLB d'opus | Parthénon `12891bd6`, extérieur `e26a5802`, Héphaïsteion `6d494195`, extérieur `693bfeb8`, Arès `036a7bff` : identiques à l'octet avant / après [M, `cmp`] |
| GLB de `cgarchi-cli grammar` (P4) | `96773b4d`, `e9fb6121`, `5982acd3` : identiques à l'octet avant / après |
| Script de la CLI | 9 / 9, code 0 |
| `TU` complet depuis la racine | **3 795 exécutés, 282 suites, 3 783 passés, 12 sautés (`ImportScad`), 0 échec, 37 désactivés, 454 s** (455 s mur), code 0 |

#### 12.10.4 En suspens

- Étiquette `doric-temple-v1-last` : l'utilisateur dit l'avoir poussée, mais aucune vérification
  locale n'a été possible (git ls-remote refusé faute de clé SSH).
- Dt-54 : la copie du reste de `test/data` n'efface rien ;
  `TEST_cggraph_template.the_template_list_names_every_file_on_disk` y est exposé.
- Aucune décision U-24 au plan : ce lot n'a pas de décision nommée de l'utilisateur.
- Restent Dt-51, Dt-52, Dt-45, Dt-7, Dt-48 (§12.9.6) ; Dt-53 est levée.

#### 12.10.5 Réserves de la revue de §12.10 (2026-12-16)

Même lot, non commité, sur `9d7bc49`. Convention C-133 ; dette : Dt-54 complétée (`debt_cgarchi.md`
§9.16).

| Réserve | Fait |
|---|---|
| Table des fonctions du noyau (MEDIUM) | `kCoreFunctions` (nom, arité) et `CoreFunctionArity` exposées dans `shape_grammar_core_expr.h` : seule liste. `IsBuiltinFunction` rend `CoreFunctionArity (s) != 0` ; la phase 4 du chargeur lit l'arité dans la table (le chargeur ne nomme plus aucune fonction du noyau). `Evaluator::Eval` : une branche par fonction (`min`, `max` explicites), puis `ExprFault` Evaluation « fonction du noyau sans evaluation '<nom>' ». Messages existants inchangés [V, diff] ; le seul message nouveau n'est atteignable que par une table sans branche. Commentaires qui énuméraient les cinq noms (`Evaluator`, `IsBuiltinFunction`, phase des noms) renvoient à la table. Test `every_core_function_has_an_evaluation` |
| Initialisation constante (LOW) | Constructeur `explicit constexpr ExprSyntax (Reserved)` ; `kGrammarExpr` déclarée `constexpr` : le compilateur refuse toute initialisation qui ne serait pas constante. Le test déclare aussi sa syntaxe `constexpr` (`kExpressionWordsOnly`) |
| Invariant non nul (LOW) | `ExprSyntax` devient une classe ; la fonction des mots réservés est privée (`m_reserved`), lue par `IsReserved (mot)`. Deux appelants (`ExprParser::Primary`, `ParseListElement`) ; `ExprParser` garde sa copie (`static_assert (std::is_copy_constructible_v<ExprSyntax>)` ajouté) ; les deux `static_assert` de C-131 restent valides (compilent) |
| Colonne de `shape_grammar_feasibility.md` (LOW) | Ligne `cgarchi-cli` (l. 366) : le constat passe de « Contraintes [V] » à « Proposition », la cellule « Contraintes » redevient `cgarchi-cli/main.cpp:388-482`. 4 `\|` hors `\\|` comme l'en-tête ; autres lignes identiques [M, `diff`] |
| POST_BUILD des documents figés (LOW → dette) | Consigné dans Dt-54 : effacement et recopie des 141 fichiers à chaque édition de liens de `TU`, `TU_RUN_DIR` commun à Debug et Release (course avec une suite de l'autre configuration sous ctest, fichier verrouillé sous Windows). La consigne écrite d'interdiction annoncée par la revue n'a pas été trouvée dans le dépôt [M, grep sur les README de `test/`] ; Dt-54 le dit |

**Preuves rouge puis vert** [M, MSVC Release x64] ; neutralisations restaurées par copie, sha256
vérifié (`shape_grammar_core_expr.cpp` `7c69255e…`, `shape_grammar_core_expr.h` `b3c048f1…`) :

| Neutralisation | Rouge | Vert |
|---|---|---|
| Branche `max` de `Eval` mise en commentaire | `every_core_function_has_an_evaluation` (« max »), `the_expression_core_refuses_a_call_it_cannot_resolve` et `…refuses_a_builtin_of_the_wrong_arity` (`max(2, 3)` rend « faute evaluation ») ; aucune lecture hors bornes : la cascade fermée lève la faute | restauré : verts |
| `{"abs", 1}` ajouté à `kCoreFunctions` sans branche | `every_core_function_has_an_evaluation` seul (« abs ») ; les trois autres tests du noyau verts | restauré : vert |

**Mesures** (MSVC Release x64, `build/windows-perso`, 2026-12-16) :

| Contrôle | Résultat |
|---|---|
| Builds `TU`, `cgarchi-cli`, `opus` | 0 avertissement de compilation [M, `grep -ci warning` sur le journal de build : 0] |
| GCC | non compilé localement (aucun GCC ni clang sur le poste) : `constexpr` d'un constructeur dont le `throw` n'est pas évalué, et adresse d'une fonction de liaison interne comme expression constante, sont admis en C++17 **[H]** jusqu'au passage de ci-linux |
| `*shape_grammar*` depuis la racine | 229 / 229 (228 + 1) |
| Table figée et 140 documents | table `d2bf1802…` ; 140 documents identiques à `HEAD` [M, `git hash-object`] et à la copie du répertoire de ctest (140 OK, 141 fichiers) ; README seul modifié (lot précédent) |
| GLB d'opus | Parthénon `12891bd6`, extérieur `e26a5802`, Héphaïsteion `6d494195`, extérieur `693bfeb8`, Arès `036a7bff` : inchangés |
| GLB de `cgarchi-cli grammar` (P4) | `96773b4d`, `e9fb6121`, `5982acd3` : inchangés |
| Script de la CLI | 9 / 9, code 0 |
| `TU` complet depuis la racine | **3 796 exécutés (3 795 + 1), 282 suites, 3 784 passés, 12 sautés (`ImportScad`), 0 échec, 37 désactivés, 446 s**, code 0 |

**CI Linux (`ci-linux`, GCC), consignée le 2026-12-16 d'après l'utilisateur** : verte sur `2ff7c98`.
GCC accepte le `constexpr ExprSyntax` (constructeur `explicit constexpr`, `kGrammarExpr` `constexpr`) :
l'hypothèse **[H]** de la ligne « GCC » ci-dessus est levée par ce statut rapporté, non vérifié
localement (ni GCC ni journal de CI sur le poste).
