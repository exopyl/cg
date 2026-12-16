# Plan : grammaire `.grammar` du temple dorique (`grammar_doric_temple.grammar`)

Date : 2026-12-12. Statut : **arrêté le 2026-12-12** (décisions de l'utilisateur, section suivante).
Rôle : `architect` pour le plan ; T0 exécuté le 2026-12-12 (`developer`) et clos par l'approbation de la
spécification (U-5) ; T1 exécuté le 2026-12-12 (`developer`) ; T2 ouvert le 2026-12-12 (U-7) et exécuté le 2026-12-13 (`developer`) ; correctifs de la revue de T2 décidés le
2026-12-13 (U-9) et exécutés le même jour (`developer`) ; amendements A-6 et A-7 décidés le
2026-12-13 (U-10) et exécutés le même jour (`developer`) ; décisions de T3 (U-11) prises le
2026-12-13, T3 exécuté le même jour (`developer`) ; correctifs de la revue de T3 décidés le
2026-12-13 (U-12) et exécutés le même jour (`developer`) ; décisions de T4 (U-13) prises le
2026-12-13, T4 ouvert le même jour (`developer`) ; correctifs de la revue de T4 décidés le
2026-12-13 (U-14) et exécutés le même jour (`developer`) ; T5 ouvert et exécuté le 2026-12-13 (U-15, `developer`) ; correctifs de la revue de T5 décidés le
2026-12-13 (U-16) et exécutés le même jour (`developer`) ; T6 ouvert le 2026-12-14 (U-17, `developer`) ;
correctifs de la revue de T6 et ouverture de T7 décidés le 2026-12-14 (U-18, `developer`), exécutés
le 2026-12-15 (suites différées d'un jour faute de mémoire) ; correctifs de la revue de T7 et
ouverture de T8 décidés le 2026-12-15 (U-19, `developer`), exécutés le même jour ; correctifs de la
revue de T8 décidés le 2026-12-15 (U-20, `developer`), exécutés le même jour ; T9 ouvert le
2026-12-15 (U-21, `developer`), retrait du txt préparé et non exécuté (PO-1) ; correctifs de la
revue de T9 et documents figés de l'option (a) décidés le 2026-12-16 (U-22, `developer`), exécutés le
même jour, retrait toujours non exécuté (PO-1) ; retrait du txt (R1 à R8 du §12.4 du document
d'exécution) décidé le 2026-12-16 (U-23, `developer`) ;
journal d'exécution et registre dans
`temple_grammar_implementation.md`. Aucun commit.

Références : `src/cgarchi/docs/shape_grammar_feasibility.md` (formalisme commun, piste P2, questions
Q1-Q13), `src/cgarchi/data/grammar_doric_temple.txt` (grammaire « document » actuelle, 251 lignes),
`classical_temple_grammar.{h,cpp}` (interprète actuel), `classical_temple.{h,cpp}` (assemblage),
`classical_monument.cpp` (conversions `Monument*Settings`), `../../../plan_implementation_orders.md` (D-G5,
D-G11), `../../../debt_cgarchi.md`.

Statuts des affirmations : **[V]** vérifié par lecture ou exécution ; **[M]** mesuré ; **[E]** estimé ;
**[H]** hypothèse, avec le lot qui la lève.

---

## Décisions de l'utilisateur (2026-12-12)

| # | Décision | Ce qu'elle amende |
|---|---|---|
| U-1 | **Références Linux : option (c) seule.** Aucune empreinte GLB Linux n'est relevée : ci-linux ne construit pas opus (`ENABLE_OPUS` Off), la CI ne publie aucun artefact, et il n'y a ni GCC local ni conteneur retenu. La parité sous ci-linux est établie **uniquement** par les tests de parité en mémoire, joués par `ctest --preset ci-linux` dans le job existant ; leur statut est **rapporté par l'utilisateur** (les journaux de CI ne sont pas lisibles depuis la machine de développement) | T0 (sha256 sous MSVC Release seulement) ; critères de T3 et T9 (sha256 des 3 GLB d'opus inchangés sous MSVC ; côté Linux, suite ci-linux verte) ; §4 ; §6 « Traitement de R-FMA » : toute modification de `ContractedRowAxis` est **exclue**, et si R-FMA diverge l'axe d'angle passe en B-1 ; R-FMA ; Dt-6 ; QB-1 ; journal §10 |
| U-2 | **Spécification du langage en T0.** La sémantique du §5 (« Sémantique à figer avant T1 ») est rédigée en T0 : EBNF, exemples de référence analysables sans ambiguïté, catégories d'erreur structurées que P5 compare. Elle est **soumise à la relecture de l'utilisateur avant T1** : T1 ne commence pas sans son accord | T0 (contenu, critère, effort) ; T1 (dépendance) ; chemin critique |
| U-3 | **Registre.** Document d'exécution `temple_grammar_implementation.md` (registre des conventions, journal d'exécution), auquel renvoie le §12. C-1 à C-7 y sont inscrites ; les dettes Dt-x vont dans `../../../debt_cgarchi.md` | §12 ; T0 |
| U-4 | **Questions bloquantes** : les réponses sont celles du §13 (rédigé par l'utilisateur), avec la conséquence de U-1 sur QB-1 | §13 |
| U-5 | **Spécification du langage approuvée** (2026-12-12) : `temple_grammar_language.md` est acceptée telle quelle, **choix O-1 à O-9 compris** (son §12). L'accord clôt T0 et ouvre T1 (U-2). Les choix O-1 à O-9 sont inscrits au registre (`temple_grammar_implementation.md` §2) | T0 (clos) ; T1 (ouvert) ; registre |
| U-6 | **Revue de T1** (2026-12-12) : I-1, profondeurs (expression, blocs, chaîne d'appels) bornées à **256**, refus **au chargement** en `limite` avec ligne et colonne ; m-1, variable réservée d'un `each` de liste refusée (`syntaxe`) ; m-2, une expression entre parenthèses est située à sa `(` ; m-3, une faute sous une `(` ou un `[` ouvert plus haut cite la ligne de l'ouverture ; m-4, marque d'ordre UTF-8 ignorée en tête de texte seulement ; m-5, `NOMBRE` non fini refusé (`lexique`, `.grammar` seul) ; m-6, commentaires historiques remplacés par la règle ; m-7, dépendance de `strtod` à `LC_NUMERIC` **non corrigée**, inscrite en dette (Dt-13). I-1 et m-4 amendent la spécification ([A-2], [A-1]) | spécification §2, §7, §9, §11 ; registre C-25 à C-30 ; Dt-10, Dt-12, Dt-13 ; document d'exécution §4.7 |
| U-7 | **Ouverture de T2** (2026-12-12). (1) **PO-11, option (b)** : la borne des profondeurs au chargement passe de 256 à **64** (`kMaxDepth` : expressions, celles du txt comprises, blocs d'étapes, chaînes d'appels de symboles) ; tests à 64 admis, 65 refusé, chacun vu rouge avec la borne à 63 et à 65 ; pile minimale du pire cas admis remesurée ; les 157 documents du txt restent égaux à l'octet (sinon arrêt). (2) **PO-6** : T2 **commence** par le registre des déclarations des bibliothèques, une déclaration C++ par bibliothèque, **lue par le chargeur**, qui vérifie alors bibliothèque inconnue, terminal absent de sa bibliothèque, arité, argument absent ou inconnu, unité attendue (E9), champ lu sur une ancre, genre rendu par un terminal ; chaque contrôle est un critère d'acceptation de T2, avec un test vu rouge. Le noyau n'inclut aucun en-tête de domaine : registre générique dans le noyau, déclarations de domaine hors du noyau ; en T2, une bibliothèque de test déclarée dans les tests. (3) Puis le reste de T2 tel que défini ci-dessous | spécification [A-2] (§7, §9, §11) ; registre C-25 ; T2 (contenu et critères) ; PO-6, PO-11 fermés ; Dt-9 (levée à la livraison du registre), Dt-12 (réduite) |
| U-8 | **Amendement A-3 approuvé** (2026-12-13) : la profondeur d'évaluation des fonctions `let` est bornée à 64 au chargement, en `limite` ; C-34 devient la règle de la spécification | spécification [A-3] (§7, §9) ; document d'exécution §5.5 ; Dt-14 levée |
| U-9 | **Revue de T2** (2026-12-13). H-1 : une fonction `let` écrite après la règle (ou la garde) qui l'appelle se charge, comme le permet la spécification (§4) : première passe sur les fonctions, dans l'ordre du texte, puis vérification. H-2 / H-3 : une borne de boucle `for` ou d'élément `each` de liste dont la valeur absolue dépasse 2⁵³ est refusée en `evaluation`, pour le `.grammar` **et** le txt (évaluateur partagé ; `TempleGrammarError` pour le txt) ; le contrôle des 100 000 itérations porte sur un compte réellement borné. M-1 (**amendement A-4**) : translation composée non finie et sommet hors de la plage `float` refusés en `evaluation`, avant la conversion. M-2 : les limites de faces et de sommets portent sur ce que la dérivation ajoute au puits. M-3 (**amendement A-5**) : au plus 10⁷ développements par dérivation, `limite` au-delà ; C-35 nuancée. Mineurs : L-1 (limites de dérivation validées, indices 32 bits), L-2 (registre nul refusé par `Derive`), L-3 (tests des fautes de bibliothèque, inclusion et libellés des tests) | spécification [A-4] (§8.1, §8.2, §9), [A-5] (§7, §9) ; registre C-45 à C-51, C-35 et C-39 amendées ; document d'exécution §5.7 ; Dt-20 à Dt-22 |
| U-10 | **Amendements A-6 et A-7** (2026-12-13). **A-6** (Dt-20) : chaque appel de fonction `let` évalué compte dans le travail borné : à la dérivation, dans le budget de A-5 ; à l'instanciation (les `let` sans paramètre et les `require` peuvent appeler des fonctions), budget distinct ou même compteur au choix du `developer`, inscrit au registre. Une chaîne de fonctions `let` qui appellent chacune deux fois la précédente, sous la profondeur 64, est refusée en `limite`, rapidement ; position et sujet de la faute conformes au §9. L'évaluateur est partagé avec le txt : s'il faut y toucher, le comportement du txt sur les corpus reste identique (157 documents égaux à l'octet, sinon arrêt). **A-7** (Dt-22) : la règle déjà implémentée des bornes de boucle (`for`, élément `each` de liste) de valeur absolue > 2⁵³ refusées en `evaluation`, 2⁵³ admis, txt compris, est inscrite au §5 de la spécification (et au §9) ; aucun changement de code attendu ; texte conforme au code et aux tests (C-46) | spécification [A-6] (§6, §7, §9 ; §12, [O-10]), [A-7] (§5, §9) ; registre C-52, C-53, C-46 et C-49 amendées ; document d'exécution §5.8 ; Dt-20 et Dt-22 levées, Dt-23 |
| U-11 | **Décisions de T3** (2026-12-13), sur l'étude `temple_grammar_t3_context.md` (Q-1 à Q-8) et O-10. **O-10** maintenu : budget d'instanciation distinct des 10⁷ appels de la dérivation ; le choix est approuvé. **Q-1, piste C** : objets de bibliothèque typés, immuables, liés par ancre ; six terminaux constructeurs (`krepis`, `peristyle`, `columns`, `entablature`, `pediment`, `cella`) ; les autres terminaux reçoivent ces objets en arguments positionnels typés, vérifiés au chargement. L'amendement que l'étude appelle A-7 (genre objet de bibliothèque) porte le numéro **A-8**, A-7 étant déjà la règle des bornes à 2⁵³. **Q-2** : valeurs numériques partagées par des `let`, règle de réécriture de l'étude §2.2 (arbre copié, nom seul remplacé, jamais de simplification ni de factorisation par M) : PO-7. **Q-3** : objets produits à la dérivation. **Q-4** : validations croisées de `LayoutWithColumns` reproduites (TE3, TE4, hauteurs de colonne en `float`, sommet du fronton, cella dans l'anneau), chacune dans le premier terminal qui détient toutes ses entrées, refus en `primitive`. **Q-5** : formes admises des clés nommées déclarées dès T3 ; l'amendement que l'étude appelle A-8 devient **A-9** et lève Dt-16. **Q-6** : un objet n'est ni un paramètre de règle ni un opérande d'expression (MVP). **Q-7** : le maillage de colonne est construit une fois par l'objet. **Q-8** : l'ancre du pied EN10 est liée une fois, sur le constructeur des colonnes ; le pseudocode du §5, qui la liait dans une boucle, est corrigé | spécification [A-8] (§3, §4, §5, §8.3, §9, E14), [A-9] (§5, §9), O-10 approuvé (§12) ; registre C-54 et suivantes ; document d'exécution §6 ; Dt-15 et Dt-16 levées, Dt-23 mise à jour |
| U-12 | **Revue de T3** (2026-12-13). **MEDIUM-1** : le refus « cella hors de l'anneau » est exercé par des valeurs qui passent `LayoutGreekCella` et atteignent chacune une branche de `detail::RequireCellaInTemple` (contact avec une colonne, face intérieure de l'anneau, dessus) ; chaque valeur est refusée avec le même message par la voie monument (`BuildMonumentMesh`) ; chaque test vu rouge, la branche correspondante neutralisée. **MEDIUM-2** : les tests de refus de la bibliothèque `temple` comparent aussi le motif (sous-chaîne caractéristique), pas seulement catégorie et sujet. **LOW-a** : commentaires de `classical_temple.cpp` replacés au-dessus des fonctions qu'ils décrivent (`LayoutCellaInTemple`, `LayoutWithColumns`), sans changement de code. **LOW-b** : objets d'entablement et de fronton ni copiables ni déplaçables (leurs preuves désignent l'adresse de leurs réglages). **LOW-c** : tests de typage du chargeur (objet d'une autre bibliothèque, objet en argument `frame` ou en placement `@`, `if` en argument objet), chacun vu rouge. **LOW-d** : travail répété par pièce **non optimisé**, mesuré à c = 12. Limites de périmètre inscrites en dette, sans correction : porches toujours posés, entablement exigé par `cellaPieces`, longueurs `manquant` / `provisional` hors `sima`, raffinement, poches, sima et toiture | document d'exécution §6.7 ; registre C-61 et C-65 précisées, C-67, C-68 ; Dt-28 à Dt-33 |
| U-13 | **Décisions de T4** (2026-12-13). (1) **Dt-33** : un objet (nom d'ancre porteur d'objet) en placement `@ s` est refusé en `type`, conformément à [A-8] (§9) et à C-56, et non en `nom-inconnu` ; le test `an_object_as_a_placement_frame_is_refused` est adapté et vu rouge sur l'ancien comportement ; aucun autre refus ne change de catégorie ; Dt-33 levée. (2) **Dt-26 / O-6** : suivre le plan ; les axes des colonnes du péristyle sont calculés par la grammaire (`let` et boucles, B-2) au lieu d'être seulement des points de contrôle. Règle R-FMA / QB-1 : parité bit-exacte exigée sous MSVC ; chaque expression de la grammaire qui reproduit un calcul C++ est examinée par lecture pour la contraction FMA (GCC contracte `a*b+c`, l'évaluateur fait un arrondi par opération) ; si un risque de divergence existe pour l'axe d'angle, QB-1 s'applique : l'axe d'angle reste délégué au C++ (B-1), sans modifier `ContractedRowAxis` ; décision et argument au registre et en dette ; risque non mesurable localement (pas de GCC). (3) Le reste de T4 tel que défini au §8, dont les `let` de PO-7 selon la règle de l'étude T3 (§2.2) et le fichier `grammar_doric_temple.grammar` | document d'exécution §7 ; registre C-69 et suivantes, C-56 et C-60 précisées ; spécification O-6 précisé (§12) ; R-FMA, QB-1, Dt-6 (appliquée), Dt-26 et Dt-33 levées, Dt-34 et suivantes |
| U-14 | **Revue de T4** (2026-12-13). **HIGH** (fins de ligne) : `core.autocrlf=true` sur la machine de développement et `.gitattributes` ne couvrant que `src/cgarchi/data/*.json`, une extraction rendrait le `.grammar` et le txt en CR LF, et les motifs de mutation qui contiennent `\n` ne trouveraient plus rien ; l'utilisateur **autorise la modification de `.gitattributes`** : deux lignes ajoutées, `src/cgarchi/data/*.grammar text eol=lf` et `src/cgarchi/data/*.txt text eol=lf`, rien d'autre ; aucune commande git qui modifie l'index ou l'historique du dépôt ; effet sur l'arbre de travail, indépendance de `source.sha256` et scénario d'extraction (clone jetable ou simulation) vérifiés ; tests de mutation rendus robustes à un texte CR LF (normalisation ou garde, choix au registre), vus rouges sur un texte CR LF avant la robustification, puis verts. **MEDIUM** : test d'égalité **au bit** des cumuls de la krépis et des axes intérieurs de l'`Instance` contre `LayoutKrepis` et `LayoutPeristyle` des réglages du document, sur les 140 cas ; N7a doit le faire rougir ; Dt-35 mise à jour. **LOW-1** : mesure de la divergence de l'axe d'angle contracté consignée (C-70, Dt-6, Dt-34), reproduite si possible par un instrument désactivé (`std::fma`). **LOW-2** : `pteronAvant`, `pteronArriere`, `longueurToichobate` comparés aux clés du document si c'est simple, sinon dette. **LOW-3** : coût de la suite `doric_temple` réduit par partage des documents et des références entre tests, sans affaiblir les comparaisons, mesuré avant / après. **LOW-4** : en-tête du `.grammar` corrigé (règle en vigueur) ; toutes les suites revérifiées. Arrêt : 157 documents du txt égaux à l'octet au relevé d'avant ; parité 140 / 140 | document d'exécution §7.7 ; registre C-78 et suivantes, C-70 et C-77 précisées ; Dt-6, Dt-34, Dt-35 mises à jour |
| U-15 | **Ouverture de T5** (2026-12-13). T5 tel que défini au §8 : anneau, triglyphes, regulae et mutules ; pied de l'entablement par l'ancre `co.sommet` (EN10, liée une fois sur le constructeur des colonnes, Q-8) ; repères de la frise et des ornements (B-1). Les `let` d'entablement de PO-7 deviennent lus (Dt-36). **R-FMA / QB-1 étendue à l'entablement** : chaque expression de la grammaire qui reproduit un calcul C++ de l'entablement est examinée par lecture ; si GCC `-O2` (ci-linux) peut contracter le calcul côté C++ alors que l'évaluateur arrondit chaque opération, la valeur est lue dans un objet ou une ancre calculés par le C++ (B-1), comme l'axe d'angle en T4 ; divergence mesurée par simulation `std::fma` quand c'est possible ; chaque décision au registre. Garde-fous : 157 documents du txt égaux à l'octet au relevé d'avant ; parité par préfixe étendue aux familles 1 à 4 sur les 140 cas ; égalité au bit des valeurs `double` intermédiaires reproduites contre les `Layout*` ; GLB d'opus inchangés si le code monument est touché, sinon arrêt ; mutations sur texte normalisé LF (C-78) ; durée des nouveaux tests mesurée (Dt-37). Arrêt à la fin de T5 | document d'exécution §8 ; registre C-82 et suivantes, C-76 amendée ; Dt-2, Dt-34, Dt-36, Dt-37 mises à jour, Dt-39 |
| U-16 | **Revue de T5** (2026-12-13). **MEDIUM-1** : §8.0 et C-87 corrigés : la conversion de l'entablement lit 44 clés scalaires et la série, `innerFace` facultative à repli, et ignore 4 clés, `architraveHeight`, `corniceHeight`, `metopeWidth`, `channelDepth` ; c'est voulu (MO-P1 du 2026-11-18, `classical_monument.h:1225-1230`) ; Dt-39 étendue aux 4 clés ; un contrôle de cohérence de l'entablement du temple (triglyphe + métope = entraxe / 2 au monotriglyphe, cf. `classical_orders.cpp:468`) est une décision de l'utilisateur, **non prise** ; règle au registre : aucune mutation de parité ne vise ces 4 clés. **MEDIUM-2** : Dt-34 et C-83 reformulées : les fonctions de pièces et `detail::BuildEntablaturePieces` sont dans une même unité de traduction, LTO désactivée (`CG_ENABLE_IPO` OFF) ; hypothèse ouverte, faible : copie inlinée intra-unité contre copie non inlinée (primitives ; `MonumentEntablatureSettings` inlinable dans l'unité de `classical_monument.cpp`, appelée hors ligne par `DoEntablature`) ; levée inchangée (ci-linux). **LOW-1** : mutation qui ne touche que l'entablement, sur une clé lue hors de l'entraxe, mesurée en P1 puis contrôlée en spécificité. **LOW-2** : ordre des ornements, N6 et N3 exigent « sommets differents » (et P2, P3 verts là où c'est vrai) ; rouges seuls sous NE(1). **LOW-3** : N6 au bit exige 140. **LOW-4** : coût de la suite, trois pistes mesurées, retenues seulement sans affaiblir de contrôle ; comptes des preuves inchangés ; Dt-37 mise à jour. Arrêt : 157 documents du txt égaux à l'octet au relevé d'avant ; parité 140 / 140 ; aucun code de `src/cgarchi` modifié | document d'exécution §8.8 ; registre C-83 et C-87 corrigées, C-88 et suivantes ; Dt-34, Dt-37, Dt-39 mises à jour |
| U-17 | **Ouverture de T6** (2026-12-14). T6 tel que défini au §8 : corniches rampantes Front et Back, comble, mesures partagées en B-1 (objet `pd` du constructeur `temple.pediment`, pied par l'ancre `co.sommet`). Étape 0 inscrite avant le premier build : plan (cette ligne, journal §10), document d'exécution (§9, prédictions avant le premier build), registre, dette. **R-FMA / QB-1 étendue au fronton** : chaque expression de la grammaire qui reproduit un calcul C++ du fronton (pente, rampant, hauteur du tympan, sommet) est examinée par lecture ; si GCC `-O2` peut la contracter côté C++ alors que l'évaluateur arrondit chaque opération, la valeur est lue dans un objet ou une ancre calculés par le C++ (B-1) ; fonctions trigonométriques : même fonction, même bibliothèque, même argument, sinon B-1 ; simulation `std::fma` quand elle a un objet ; chaque décision au registre. `penteRampant` devient lu (Dt-36). Mutations : jamais une clé non lue par la conversion (C-88), vérifié d'abord par un détecteur contrôlé ; spécificité d'une mutation du fronton prouvée par une comparaison restreinte (C-89) ; coût des nouveaux tests mesuré (Dt-37), la décision sur Dt-37 restant celle de T8. Garde-fous : 157 documents du txt égaux à l'octet au relevé d'avant ; parité par préfixe familles 1 à 5 sur les 140 cas ; égalité au bit des valeurs `double` reproduites ; GLB d'opus inchangés si le code monument est touché, sinon arrêt ; mutations sur texte LF (C-78), prédicats exacts, refus avec motif (C-67). Arrêt à la fin de T6 | document d'exécution §9 ; registre C-91 et suivantes ; Dt-34, Dt-36, Dt-37 mises à jour, Dt-40, Dt-41 |
| U-18 | **Revue de T6 et ouverture de T7** (2026-12-14). **Revue de T6** : (1) noms de règles **validés** : `Fronton` (constructeur `temple.pediment`) et `RampantsEtComble` (pièces) ; le pseudocode du §5, qui appelait `Fronton` la règle des pièces, est corrigé ; ce point sort de Dt-41. (2) **LOW-1** : les prédicats de N9 et N1a (`VerticesMoved`) rougissent pour tout déplacement de sommets ; ils exigent désormais aussi le motif P3 mesuré par `DISABLED_measure_pediment_mutation_diagnostics` (N1a : adresse de la partie 6c + 2, première pièce de l'entablement ; N9 : adresse de la partie 54c − 9, première corniche rampante), et sont vus rouges sous une neutralisation qui déplace des sommets sans la cause (pied du fronton sans arrondi `float`). (3) **LOW-2** : « plus petit écart en puissance de 2 » (nu du tympan, nu des métopes) dépassait la mesure (grille 2⁻²³, 2⁻²⁰, 2⁻¹⁷) : reformuler ou mesurer les exposants intermédiaires, au choix du `developer`, consigné. **T7** tel que défini au §8 : garde `cella == "in_antis"`, constructeur `temple.cella`, pièces de la cella, colonnes des porches par `porchAxes` ; la parité porte sur le maillage entier ; la cella suit `RampantsEtComble` (ordre de `BuildTempleMesh`) ; les 7 `let` de la cella deviennent lus (Dt-36) ; poches de comble `{}` ; Dt-28 et Dt-29 **constatées, non tranchées**. Clés lues par `MonumentCellaSettings` et `MonumentPorchSettings` relevées d'abord par un détecteur contrôlé (C-88) ; spécificité d'une mutation de la cella par comparaison restreinte (C-89). **R-FMA / QB-1 étendue à la cella** : toute expression de la grammaire qui reproduirait un calcul C++ de la cella est examinée par lecture ; contraction possible côté C++ → valeur lue dans un objet ou une ancre (B-1) ; simulation `std::fma` quand elle a un objet ; décisions au registre. Coût des nouveaux tests mesuré (Dt-37), décision de T8. Garde-fous : 157 documents du txt égaux à l'octet au relevé d'avant ; parité au bit sur le maillage entier, 140 cas ; valeurs `double` reproduites égales au bit ; GLB d'opus inchangés si le code monument est touché ; mutations sur texte LF (C-78), prédicats exacts, refus avec motif (C-67). Arrêt à la fin de T7 | document d'exécution §10 ; registre C-98 et suivantes, C-76, C-89, C-97 précisées ; Dt-28, Dt-29, Dt-34, Dt-36, Dt-37, Dt-41 mises à jour, Dt-42 et suivantes |
| U-19 | **Revue de T7 et ouverture de T8** (2026-12-15). **Revue de T7** : (1) **MEDIUM-1** : les trois tests de spécificité (nu des métopes, nu du tympan, seuil de la cella) vérifient d'abord que leur base est verte (`RedCasesByCase` du texte LF non muté, contrôle `!Equal ()`, 0 cas), sur les cas de mutation pour les métopes et le tympan, sur les cas de mutation de la cella pour le seuil ; vu rouge : sous la neutralisation NC (`porchColumnOffset × (1 + 2⁻¹⁰)`), le test du seuil rougit à lui seul. (2) **MEDIUM-2** : la levée de Dt-34 (C-100, document d'exécution §7.5 et §10.7) exige aussi le statut de la suite sous le job `ci-linux-clang-fma` (`-O2 -march=x86-64-v3 -ffp-contract=fast`, suites `^TEST_cgarchi_`), en plus de ci-linux. (3) **LOW-1** : l'instrument de la cella cite `kTympanumFaceOffset` (2⁻²¹) au lieu d'un dénominateur écrit en clair. (4) **LOW-2** : `the_let_table_has_the_23_shared_keys` renommé selon son contenu. (5) **LOW-3** : `ReferenceOf` refuse des plages non contiguës (sommets et faces), vu rouge sur une référence altérée. (6) **Coût, piste 1** : la parité des 140 cas passe les 20 cas de mutation par `CachedReference` ; gain mesuré. **T8** tel que défini au §8, avec : (a) **Dt-37** : la comparaison des 140 cas (et les tests de même nature si la durée l'exige) devient un test long séparé, exécuté à part en CI ; critère : moins de 10 s pour le reste de la suite ; mise en œuvre la plus simple compatible avec la CI ; une modification de `.github/workflows/build.yml` ou d'un CMakeLists hors de `src/cgarchi` et `test/` n'est pas faite mais décrite ; aucune réduction de couverture en CI sans le dire. (b) **P5 et ordre des refus** : la cella est validée dans le constructeur `temple.cella` dans la mesure où ses entrées y sont disponibles (ce qui peut et ne peut pas l'être est consigné) ; la commande `grammar` de la CLI n'écrit aucun GLB partiel sur exception ; tests avec motif (C-67), vus rouges. (c) **Dt-28, Dt-29** : hors périmètre, consignées, rien n'est implémenté. (d) **Dt-42** : acceptée (filtre dans la bibliothèque du test légitime), close. Garde-fous : 157 documents du txt égaux à l'octet au relevé d'avant ; parité 140 / 140 sur le maillage entier ; GLB d'opus inchangés si le code monument est touché, sinon arrêt ; mutations sur texte LF (C-78), prédicats exacts, refus avec motif (C-67). Arrêt à la fin de T8 | document d'exécution §11 ; registre C-106 et suivantes, C-100 précisée ; Dt-28, Dt-29, Dt-34, Dt-37, Dt-42 mises à jour |
| U-20 | **Revue de T8** (2026-12-15). (1) **MEDIUM** : sous Windows, `argv` arrive dans la page de code ANSI et `nlohmann::json::dump` lève `type_error.316` sur un octet non UTF-8 (refus à catégorie perdue, ou GLB écrit avec code 1 et `"ok": false`). Correctif complet : sous `_WIN32`, arguments reconstruits en UTF-8 (`GetCommandLineW`, `CommandLineToArgvW`, `WideCharToMultiByte (CP_UTF8)`, `LocalFree`) au début de `main`, pour toutes les commandes ; fichiers ouverts en lecture et en écriture par `std::filesystem::u8path` là où un chemin vient des arguments, GLB compris ; aucune modification de `src/cgmesh` : solution locale à la CLI, sinon limite consignée en dette ; défense en profondeur : `Emit` en `error_handler_t::replace`. Preuves par exécution (arguments Unicode réels), avant rouge et après vert, P4 conservée. (2) **LOW-1** : `TxtRefusalDifference` partagée en `inline` par `test/tu_cgarchi_temple_grammar_refusals.h`. (3) **LOW-2** : commentaire du test du contact de la cella (le sujet distingue aussi les deux refus ; contact avant face intérieure). (4) **LOW-3** : le cache `CachedReference` vidé à la fin de la suite longue sans changer les tests, mémoire mesurée avant / après ; §11.4 corrigé (gain en processus unique seulement). (5) **LOW-4** : Dt-28 élargie (toutes les contraintes de `LayoutGreekCella`). Garde-fous : 157 documents du txt égaux à l'octet ; parité 140 / 140 ; `TU` complet depuis la racine. Ne pas commencer T9 | document d'exécution §11.4, §11.9 ; registre C-112 à C-114 ; Dt-28 (§9.11), Dt-37, Dt-43 (§9.12) |
| U-21 | **Lot T9** (2026-12-15). (1) Mesures de la session principale inscrites au §11.9 (R8-b, R8-i) ; R8-f mesurée si la mémoire le permet. (2) **PO-1** : le retrait du txt, de son interprète, de `cgarchi-cli temple` et des tests de comparaison est **conditionné** à un relevé ci-linux, non fourni : rien n'est retiré ; le retrait est **préparé** (liste exacte, ordre, critère de déclenchement) et décrit. (3) Référence de remplacement **indépendante du txt**, figée maintenant, qui doit pouvoir échouer : chaque nouveau test vu rouge (neutralisation, restauration contrôlée par sha256) ; empreintes dépendantes du compilateur déclarées (FMA sous GCC, QB-1, Dt-34) et comparées par plateforme, aucun test rouge par construction sous ci-linux ; convention au registre et en dette. (4) Ajout de `shell32` à `cgarchi-cli/CMakeLists.txt` accepté. (5) Script de contrôle Unicode de la CLI versé au dépôt, autonome (exécutable en argument, fichiers dans un répertoire temporaire nettoyé, aucun chemin personnel) ; `.github/*` non modifié, branchement en CI décrit seulement. Garde-fous : 157 documents du txt égaux à l'octet ; parité 140 / 140 ; GLB d'opus inchangés si le code du monument est touché ; GLB de `cgarchi-cli grammar` égal à celui de `temple` | document d'exécution §1, §11.9.6, §12 ; registre C-115 à C-120 ; Dt-44 à Dt-48 (§9.13) |
| U-22 | **Revue de T9 et documents figés** (2026-12-16). (1) **Option (a), 140 documents** : les documents `monument/v25` des 140 cas admis (M et K) sont figés comme données de test dans un sous-répertoire dédié de `test/data`, nommage déterministe par cas, produits maintenant par l'instrument `DISABLED_write_the_derived_documents` tant que le txt existe et vérifiés égaux à l'octet au relevé d'avant ; un README du répertoire dit que ce sont des **entrées figées**, qu'ils portent `source.sha256` et les renvois « grammaire, l. N » du txt d'origine, et comment ils ont été produits ; un test, tant que le txt existe, vérifie l'égalité à l'octet de chaque document figé à celui de la voie txt (vu rouge sur un octet altéré) et disparaît au retrait ; l'adaptateur n'est **pas** rebranché (R2) ; une seule ligne `.gitattributes`, pour ce répertoire, si les octets l'exigent ; taille totale mesurée. (2) **Plan de retrait** (§12.4 du document d'exécution) : étape « documents figés produits et vérifiés » (faite) avant R5 et R7 ; R2 (adaptateur sur les 140 documents figés), R5, R7 et R8 adaptés (LOW-6 : ligne `src/cgarchi/data/*.txt` de `.gitattributes`, commentaire « embarquee de meme » de `src/cgarchi/CMakeLists.txt`, `cga_grammar_feasibility.md` et `shape_grammar_feasibility.md`) ; plan seulement. (3) **Correctifs de la revue** : MEDIUM-1 (script de la CLI : sorties standard en UTF-8), MEDIUM-2 (sensibilité de `metope` : sommets exigés sur la plateforme de la table seulement), MEDIUM-3 (empreinte des valeurs étendue aux arguments positionnels numériques des terminaux de pièces, table régénérée sur un binaire à parité 140 / 140, rouge sur un pied altéré ; R1 mis à jour), LOW-1 (faces et sommets hachés sur la plateforme de la table seulement), LOW-2 (garde C-116 : `_M_FP_FAST`, `_M_FP_CONTRACT`, `_M_ARM64EC` exclus ; `NDEBUG` documenté ; `_set_FMA3_enable` **non** ajouté, option en dette), LOW-3 (commentaire en tête de grammaire sans effet sur les quatre empreintes), LOW-4 (commentaire narratif), LOW-5 (`timeout`, `ok` booléen), LOW-7 (proportionnalité sommet par sommet), LOW-8 (bornes du module dans la table). Garde-fous : rien n'est retiré du txt (PO-1) ; 157 documents du txt égaux à l'octet ; parité 140 / 140 ; aucun code de `src/` modifié ; suite courte < 10 s ; chaque nouveau contrôle vu rouge puis vert | document d'exécution §12.4, §12.5, §12.8 ; registre C-121 à C-126 ; Dt-44, Dt-48, Dt-49 à Dt-51 (§9.14) |
| U-23 | **Retrait du txt** (2026-12-16). (1) **Déclencheur du §12.4 réuni** : accord explicite de l'utilisateur pour R1 à R8 ; relevé de CI rapporté par l'utilisateur, « tout est vert » sur le commit poussé alors, étiquette `doric-temple-v1-last` (`86bcd5a`, hors de l'historique de `main`, qui passe de `3442ad1` à `9d7bc49` sans commit qui contienne les deux voies), interprété ainsi : jobs `ci-linux`, `ci-linux-clang`, `ci-linux-clang-fma`, `ci-windows-release` au moins, détail des jobs non fourni, journaux non lus. Conséquences : Dt-34 et Dt-47 **levées** sur la foi de ce relevé (statut vert rapporté par l'utilisateur, journaux non lus) ; Dt-44 : table MSVC verte sur `ci-windows-release` ; Dt-45 inchangée (aucune table Linux). (2) **Règle d'arrêt** : avant toute suppression, recherche dans tout le dépôt (hors `build/`) des dépendances aux éléments retirés (CLI et serveur MCP, maker, opus, sinaia, sulina, vecna, scripts, workflows, documents) ; un consommateur hors du plan suspend le retrait de l'élément concerné. (3) **R1 à R8** exécutés selon le §12.4, sans modifier `maker/web/*`, `sinaia/*`, `.github/*` ; chaque test retiré a un remplaçant nommé ou une justification ; pouvoir des mutations rebasées vu rouge (une neutralisation au moins par famille, restauration contrôlée par sha256). Garde-fous : table figée verte et inchangée, 140 documents figés inchangés, GLB d'opus (5) et de `cgarchi-cli grammar` (3 cas P4) inchangés, comportement du code monument inchangé ; `TU` complet ; `cgarchi-cli`, `opus`, `TU` sans avertissement ; script de la CLI vert | document d'exécution §12.9 ; registre C-127 à C-130, C-7, C-9, C-63, C-76, C-80, C-102, C-108, C-109, C-113, C-120, C-121 amendées ; Dt-5, Dt-7, Dt-8, Dt-11, Dt-12, Dt-34, Dt-44, Dt-45 à Dt-50, Dt-51 à Dt-53 (§9.15) |

## 0. Objet

Remplacer la chaîne actuelle

    grammar_doric_temple.txt --Derive--> document monument/v25 --ParseMonument--> MonumentData
        --BuildMonumentMesh--> maillage + parties TempleMeshPart

par une grammaire `.grammar` qui porte la **construction** : décomposition, découpages, répétitions,
placements, symétries et ordre des pièces. Les pièces savantes restent des primitives C++, appelées
par des terminaux. Le contrat visé est que, pour chaque jeu de paramètres accepté par le txt, la
nouvelle voie produise le même temple. Le §4 distingue ce contrat de la couverture finie des tests :
la matrice prévue ne constitue pas une preuve exhaustive sur le domaine continu de `module`.

Le temple est le **premier client** du noyau P2 de `shape_grammar_feasibility.md`. Le plan ne
construit que ce dont le temple a besoin. Chaque fois qu'un choix fait pour le temple engage le
formalisme commun, il est signalé par une marque **[F-n]**, et le §7 en fait la liste. Les décisions
propres au noyau partagé restent coordonnées avec `shape_grammar_feasibility.md` : ce plan ne décide
pas à lui seul des lots rose et micro-architecture.

## 1. Décisions appliquées par défaut

L'utilisateur n'a pas encore répondu aux 13 questions de `shape_grammar_feasibility.md` §6. Ce plan
applique, sur instruction, les recommandations suivantes. Chacune est réversible jusqu'au lot qui la
fige (colonne « figé en »).

| Réf. | Décision appliquée | Figé en |
|---|---|---|
| Q3 | Un **langage unique**. Les bibliothèques de domaine sont déclarées par `uses temple` | T1 |
| Q4 | Extension **`.grammar`**, en-tête `grammar doric-temple/v2`, fichier dans `src/cgarchi/data/`, embarqué comme le txt (`embed_file.cmake`) | T1 |
| Q5 | **Pas de compatibilité CityEngine** : la syntaxe s'en inspire, la sémantique est propre | T1 |
| Q8 | Noyau dans **`cgarchi`**, fichiers `shape_grammar_core*` sans aucun include de domaine. La bibliothèque temple est dans `shape_grammar_temple*` | T2 |
| Q10 | L'ancienne voie est conservée pendant la comparaison ; son retrait en T9 reste soumis à une décision explicite | T9, après accord |
| Q13 | **Pas d'aléatoire** : la dérivation est déterministe et sans graine | T1 |

Les questions non tranchées (Q1, Q2, Q6, Q7, Q9, Q11, Q12) ne bloquent pas ce plan. Q6 (sorte
`Region`) et Q7 (exposition MCP et catalogue) sont **hors périmètre**. Ce plan n'expose la grammaire
que par la CLI.

Décisions propres à ce plan. Celles qui portent la marque [F] engagent le formalisme commun.

| Réf. | Décision | Raison | [F] |
|---|---|---|---|
| DT-1 | Les **valeurs** (paramètres, `let`, `require`, expressions) sont évaluées par l'`ExprParser` et l'`Evaluator` actuels, **extraits** et non réécrits | La parité au bit des cotes est alors acquise par construction. Une réécriture rouvrirait le risque d'arrondi et de contraction FMA de chaque opération | F-1 |
| DT-2 | L'**ordre d'émission** est l'ordre de dérivation : en profondeur d'abord, de gauche à droite, et les itérations par indice croissant. C'est le seul ordre, et il fixe l'ordre des sommets, des faces et des parties | L'égalité au bit exige l'ordre de `BuildTempleMesh`, et la grammaire doit le porter seule (§6) | F-2 |
| DT-3 | Les **arguments des terminaux savants** portent les noms des clés du schéma `monument/v25`, les mêmes que les blocs du txt. L'adaptateur remplit le bloc typé de `MonumentData` et appelle la conversion `Monument*Settings` existante | La conversion et les refus sont identiques au bit. Le prix est un couplage à `MonumentData` (dette Dt-1). Une alternative est soumise en QB-2 | non |
| DT-4 | Un terminal peut rendre des **ancres** nommées, que la grammaire lit pour placer la suite. Une ancre porte l'arrondi de son producteur. Exemple : `colonne.sommet` = `double(float(hauteur)) + dessusStylobate`, la règle EN10 | Seule façon de garder la règle EN10 et les mesures partagées (`MeasuredEntablature`) sans état global. C'est l'esprit de D-G11, sans sa lettre (§12) | F-3 |
| DT-5 | Une bibliothèque peut rendre une **suite de repères** (placements), que la grammaire parcourt avec `each`. C'est le cas de la frise, des ornements et des colonnes de porche, en B-1 | La disposition savante reste en C++, mais l'itération et l'ordre restent dans la grammaire | F-4 |
| DT-6 | Le **puits maillage** du noyau reçoit des pièces dans le repère du monde et les ajoute par le même `Accumulator::Append` (un seul arrondi `float` de `v + t`). L'adresse de chaque pièce est fournie par le terminal | L'arrondi unique est la condition de l'égalité au bit des colonnes translatées | F-5 |
| DT-7 | Collecte et réduction (`emit`/`reduce`), sorte `Region`, groupe C_n/D_n et partitions relatives : **non construits**. Le temple n'en a pas besoin | Règle « pas de construction sans client ». Ces opérateurs relèvent des lots ultérieurs du plan `shape_grammar_feasibility.md`, et ne sont pas engagés par le présent plan | F-6 |

## 2. Périmètre et hors-périmètre

**Dans le périmètre**, et seulement lui, l'espace des paramètres du txt [V, `grammar_doric_temple.txt`] :

| Paramètre | Domaine admis | Défaut | Refus |
|---|---|---|---|
| `ordre` | `dorique` | `dorique` | toute autre valeur (énumération) |
| `colonnes` | entier de 4 à 12, **pair** | 6 | hors bornes ; impair (`require colonnes % 2 == 0`) |
| `module` | réel de 0.1 à 3 (m) | 0.5 | hors bornes, non fini |
| `entrecolonnement` | `monotriglyphe` | `monotriglyphe` | `ditriglyphe`, refusé par `require` (l'entablement ne place qu'un triglyphe intermédiaire) ; toute autre valeur |
| `cella` | `in_antis`, `aucune` | `in_antis` | toute autre valeur |

Les pièces produites sont celles de la chaîne actuelle sur ces paramètres : krépis, colonnes du
péristyle, anneau d'entablement, triglyphes, regulae et mutules, fronton (corniches rampantes avant et
arrière, comble), puis, avec `cella = in_antis`, les pièces de la cella et les colonnes des porches.

**Hors périmètre** :

- `temple_hephaistos.json`, `temple_parthenon.json`, `temple_ares.json` et leurs scripts
  `*_from_readme.py` : ni convertis ni modifiés. Leur voie (`ParseMonument` → `BuildMonumentMesh`)
  doit continuer à passer ses tests. Un lot qui touche une primitive qu'elle partage se termine par le
  sha256 des GLB d'opus des trois monuments, qui doivent être **inchangés** (référence prise en T0).
- Tout ce que le txt n'émet pas : intérieur du naos, couronnement, plafonds, cella généralisée, sima,
  couverture, égout, raffinements (`AppendMapped`). Leurs primitives ne reçoivent aucun terminal.
- Les autres ordres, le ditriglyphe et le pseudo-diptère : ce sont des évolutions de la grammaire,
  après la parité.
- Rosaces et micro-architecture. Les portes leur restent ouvertes (§7), mais rien n'est construit
  pour elles.
- L'exposition au catalogue, à maker et au MCP (Q7), ainsi que la surcharge par bâtiment (Q12).
- La grammaire de colonne `grammar/v2` (Q11).

## 3. Ce que produit la chaîne actuelle (référence)

Assemblage de `BuildTempleMesh` (`classical_temple.cpp:1597-1770`) [V], réduit aux pièces du
périmètre et dans l'ordre d'émission :

| # | Famille | Pièces | Nombre [E, compté en T0] | Repère de construction |
|---|---|---|---|---|
| 1 | Krépis | un bloc par degré (`SplitKrepis`), stylobate en `steps[0]` | 4 (stylobate et 3 degrés), 16 sommets et 12 faces chacun | monde, centrée |
| 2 | Colonnes du péristyle | ordre de `layout.columns` : Front, Right, Back, Left, chaque côté à partir de son angle (`PlaceColumns`, `classical_peristyle.cpp:80-94`) | 2(c + f) − 4 avec f = 2c + 1, soit **6c − 2** : 22, 34, 46, 58, 70 | local, translaté en (p.x, p.y, dessus du stylobate) |
| 3 | Anneau d'entablement | `SweepRectangularRing` sur la section calculée une seule fois (`SectionOnce`) | 1 | monde |
| 4 | Ornements de l'entablement | triglyphes, puis regulae, puis mutules (`LayoutGreekFrieze`, `LayoutGreekOrnaments`) | O(c) [H, compté en T0] | monde |
| 5 | Fronton | corniche rampante Front, corniche rampante Back, comble (ou ses tranches) | 3 ou plus | monde |
| 6 | Cella (si `in_antis`) | pièces de `BuildGreekCellaPieces`, puis colonnes des porches | O(1) [H, compté en T0] | monde ; colonnes en local, translatées |

Toutes les pièces, sauf les colonnes, sont construites dans le repère du temple, avec une translation
nulle [V]. Les colonnes sont ajoutées par `Accumulator::Append` (`classical_temple.cpp:103-130`),
avec un seul arrondi `float(double(v) + t)` [V].

Couplages entre familles, qui imposent DT-4 [V] :

- **EN10** : pied de l'entablement = `double(float(hauteur de colonne)) + dessus du stylobate`.
- **Section unique** : le fronton et la cella lisent les mesures de l'entablement
  (`MeasuredEntablature`, `CheckedPediment`).
- Les axes du péristyle commandent la frise, la cella et l'anneau.

## 4. Définition de « même temple » (critère de parité)

**Référence.** La chaîne txt → `Derive` → `ParseMonument` → `BuildMonumentMesh`, exécutée **dans le
même binaire** que la nouvelle voie, sur le même jeu de paramètres. Aucune empreinte n'est figée
avant T9. La comparaison se fait en mémoire, sur chaque plateforme : MSVC Release sur la machine de
développement (mesurée), GCC par `ctest --preset ci-linux` dans le job existant (statut rapporté par
l'utilisateur, U-1). Aucune empreinte GLB n'est relevée sous Linux (U-1) : sous ci-linux, seuls les
tests en mémoire établissent la parité.

**Contrat visé : égalité au bit, sans tolérance.** Pour chaque jeu de paramètres admis, P1-P3
définissent la parité attendue. La suite ne peut tester exhaustivement le domaine continu de `module` ;
les résultats sur M et les cas complémentaires établissent une couverture de tests, pas une preuve
mathématique de l'équivalence universelle. Toute formulation de livraison devra distinguer le contrat
visé des entrées effectivement vérifiées.

- P1. Même nombre de sommets et égalité **à l'octet** (`memcmp`) du tableau de sommets `float`.
- P2. Égalité à l'octet du tableau de faces (indices).
- P3. Même suite de `TempleMeshPart` : mêmes adresses `TempleAddress`, mêmes plages de faces et de
  sommets, même ordre. C'est ce qui fixe le « même nombre de pièces, mêmes adresses, même ordre ».
- P4. Égalité à l'octet du GLB écrit par la CLI (mise à l'échelle 1000, `BuildCreaseSplitMesh`), sur
  3 jeux de paramètres en T8. P1-P2 ne suffisent pas à elles seules à garantir P4 : le contrôle vérifie
  aussi la même mise à l'échelle, le même traitement des parties et la sérialisation déterministe.
  P4 est un contrôle de bout en bout de la CLI, pas un substitut à P1-P3.

Pour chaque entrée refusée du corpus R :

- P5. Les deux voies refusent dans la même catégorie structurée (type de paramètre, domaine,
  valeur métier ou clé inconnue) et identifient le même paramètre ou la même clé. Les classes
  d'exception et les textes complets ne sont comparés que si les deux chemins partagent explicitement
  cette couche ; les numéros de ligne et noms de fichier peuvent différer.

**Pourquoi le bit est atteignable** [V par lecture, M en T4-T7] :

- Les cotes utilisent le même évaluateur (DT-1), sous réserve de confirmer le chemin réel de chaque
  valeur. La voie txt sérialise puis relit `monument/v25` ; la voie `.grammar` doit documenter si elle
  sérialise aussi ou construit directement `MonumentData`. Une égalité d'aller-retour JSON ne prouve
  pas l'équivalence des validations si la nouvelle voie contourne cette couche.
- T0 compare champ par champ les valeurs, unités, défauts et erreurs aux frontières observables :
  évaluation (indirectement en T0, directement en T1), conversion en `MonumentData`. Toute étape non
  commune doit avoir un contrôle de parité dédié. La conversion `Monument*Settings` est une fonction
  **commune** aux deux voies : son égalité découle de l'égalité au bit de `MonumentData` (contrôlée
  dès T0, puis en T3 pour l'adaptateur), et P1-P3 la contrôlent en aval. **Aucun comparateur de
  `*Settings` n'est écrit** (décision de l'utilisateur du 2026-12-12 sur PO-3, convention C-10).
- Les dispositions B-2 retenues (§6) ne font que des additions et des produits par un entier ou par
  0.5. La seule expression contractible en FMA est l'axe d'angle (§6, réserve R-FMA).

**Tolérance de repli, NON retenue.** Elle n'est définie que pour l'arbitrage de QB-1 : par sommet,
|Δ| ≤ 1 ulp `float` de max(|x|, |y|, |z|) de ce sommet. Justification : un écart de quelques ulp
`double` sur t ne change `float(v + t)` que d'au plus 1 ulp `float`. Elle ne s'appliquerait qu'à une
famille B-2 et ne dispenserait ni de P2 ni de P3. Ce plan préfère **repasser la famille en B-1**
plutôt que tolérer.

## 5. Forme de la grammaire cible

Pseudocode de structure, non normatif. Avant l'implémentation du parseur en T1, T0/T1 doivent
figer les règles de portée, de typage et de dérivation énumérées ci-dessous et les illustrer par des
exemples analysables sans ambiguïté.

    grammar doric-temple/v2
    uses temple

    param ordre            enum { dorique }                    = dorique
    param colonnes         int  4..12                          = 6
    param module           real 0.1..3  m                      = 0.5
    param entrecolonnement enum { monotriglyphe, ditriglyphe } = monotriglyphe
    param cella            enum { in_antis, aucune }           = in_antis
    require colonnes % 2 == 0             : colonnes
    require entrecolonnement == "monotriglyphe" : entrecolonnement

    let M = module ; let flanc = 2 * colonnes + 1 ; ...   (les let du txt, recopiés)
    let axeX(i) ... let axeAngleX ...                      (axes du péristyle, en B-2)
    let zDegre1 = euthynteria ; let zDegre2 = zDegre1 + ... (cumuls de la krépis, en B-2)

    Temple      --> Krepis Peristyle Entablement Fronton Cella
    Krepis      --> Course(stylobate) Course(degre3) Course(degre2) Course(euthynteria)
    Peristyle   --> Cote(Front) Cote(Right) Cote(Back) Cote(Left)
    Cote(s)     --> for k in 0 .. n(s) - 2 : Colonne(s, k)       (angle si k == 0)
    Colonnes    --> temple.columns(kr, pe) { clés columns } @ (0, 0, kr.dessus) -> co   (ancre sommet, une liaison, U-11)
    Colonne     --> temple.column(co, kind, s, k) @ (x, y, kr.dessus)            (sans liaison : appelé dans une boucle)
    Entablement --> temple.ring(en, co.sommet)                   (pied EN10 lu sur l'ancre des colonnes)
                    each p in temple.frieze()    : temple.triglyph(p)
                    each p in temple.regulae()   : temple.regula(p)
                    each p in temple.mutules()   : temple.mutule(p)
    Fronton     --> temple.pediment(en) { clés pediment } -> pd   (constructeur, avant toute pièce)
    RampantsEtComble --> temple.rakingCornice(pd, Front) temple.rakingCornice(pd, Back) temple.roofPocket(pd)
    Cella : cella == "in_antis" --> temple.cellaPieces(...)
                    each p in temple.porchAxes() : Colonne(porche, p)

Les blocs de cotes du txt (`krepis`, `columns`, `entablature`, `pediment`, `cella`) deviennent les
arguments nommés des terminaux (DT-3) : mêmes clés, mêmes expressions, mêmes provenances. Le `readme`
de provenance (« grammaire, l. N ») est conservé comme métadonnée du terminal, sans effet
géométrique.

**Sémantique à figer avant T1 (spécification EBNF et exemples de référence).** Définir : portée et
masquage des paramètres/variables de règle ; ordre et moment de résolution des noms et des gardes ;
composition des repères et du placement `@` ; cardinalité, visibilité et erreur des ancres absentes
ou dupliquées ; ordre des pièces émises par un terminal B-1 et ordre de parcours de `each` ; règles
de récursion et limites de dérivation ; propagation des unités et conversions de type ; catégories
d'erreur stables avec source et ligne. Une branche jamais prise reste soumise à la validation
statique des noms et types, mais pas à l'exécution de ses terminaux.

## 6. Familles de pièces : granularité, B-1 ou B-2, effet sur le bit

Rappel : en **B-1**, la disposition est déléguée à une fonction `Layout*` existante, et l'égalité au
bit est acquise. En **B-2**, la disposition est calculée par la grammaire ; l'égalité au bit dépend de
l'ordre des opérations et de la contraction FMA.

| Famille | Terminal(aux) proposé(s) | Disposition | Ce que la grammaire porte | Effet sur le bit | FMA (ci-linux) |
|---|---|---|---|---|---|
| Krépis | `temple.krepisCourse(boîte, adresse)`, un degré (16 sommets, 12 faces) | **B-2** : demi-côtés cumulés du stylobate vers le bas, cotes z cumulées depuis z = 0 vers le haut (`LayoutKrepis`, `classical_krepis.cpp:99-129`) | découpage en degrés, cumuls, ordre stylobate → euthynteria | bit **si** l'ordre des additions est celui de `LayoutKrepis` : additions seules, sans produit [V] | aucun risque : sans produit, rien à fusionner |
| Axes du péristyle | aucun : `let` et `for` | **B-2** : axe courant (i − 0.5(n − 1))·s ; axe d'angle ±((n − 2 − 0.5(n − 1))·s + a) (`classical_peristyle.cpp:34-52`) | axes, symétrie par négation, ordre Front/Right/Back/Left, marque d'angle au premier de chaque côté | axe courant : bit [V], un seul produit exact en facteur entier. Axe d'angle : bit sous MSVC | **R-FMA** : `RowAxis(n−2)+a` est contractible par GCC ; l'évaluateur ne contracte pas [H]. Un écart de 1 ulp `double` sur t peut changer `float(v + t)` |
| Colonnes du péristyle | `temple.column(kind = courante \| angle)`, maillage construit une fois par sorte puis instancié ; ancre `sommet` | B-2 pour le placement (axes ci-dessus) ; le tour reste une primitive (`BuildGreekDoricColumnMesh`) | instanciation, translation, ordre, adresses (côté, rang) | bit si t est égal au bit et si l'ajout passe par `Accumulator::Append` (DT-6) | hérite de R-FMA |
| Anneau | `temple.ring(clés entablature)`, sur l'empreinte des axes ; ancres `piedEntablement`, mesures | B-1 : section `SectionOnce`, `SweepRectangularRing` | position du pied par l'ancre `colonne.sommet` (EN10) | bit (B-1) | aucun nouveau |
| Triglyphes, regulae, mutules | `temple.frieze()`, `temple.regulae()`, `temple.mutules()` rendent des repères ; `temple.triglyph(p)` (courant ou d'angle), `temple.regula(p)`, `temple.mutule(p)` | **B-1** : `LayoutGreekFrieze`, `LayoutGreekOrnaments` (coordonnées « sans produit ») | itération et ordre (triglyphes, puis regulae, puis mutules) | bit (B-1) | aucun nouveau |
| Fronton | `temple.rakingCornice(Front \| Back)`, `temple.roofPocket()` | B-1 : `BuildGreekPedimentPieceMeshes`, mesures `CheckedPediment` | ordre Front, Back, comble | bit (B-1). Une symétrie Front ↔ Back calculée par la grammaire inverserait l'orientation des faces : **refusée** | aucun nouveau |
| Cella | `temple.cellaPieces(clés cella)` ; `temple.porchAxes()` rend des repères | B-1 : `LayoutGreekCella`, `BuildGreekCellaPieces` | garde `in_antis`, instanciation des colonnes de porche, ordre | bit (B-1) | aucun nouveau |

**Liste des terminaux (granularité proposée) : 13.** `krepisCourse`, `column`, `ring`, `frieze`,
`regulae`, `mutules`, `triglyph`, `regula`, `mutule`, `rakingCornice`, `roofPocket`, `cellaPieces`,
plus `porchAxes`. Quatre d'entre eux (`frieze`, `regulae`, `mutules`, `porchAxes`) rendent des repères
et non des pièces.

Une granularité plus fine est écartée, par exemple un terminal par face de triglyphe ou par gutta
(`AppendEngagedGutta`). Elle ferait passer en B-2 des dispositions savantes, avec contacts TE5
L1-L22 et C1-C48, sans bénéfice pour la parité. Elle reste possible après T8, famille par famille.

**Bilan.** Deux familles en B-2 (krépis, axes et placement des colonnes), cinq en B-1. La grammaire
porte toute la structure et l'ordre ; elle délègue les rythmes savants (frise, porches) et les
profils.

**Traitement de R-FMA** :

1. Mesurer sous ci-linux la parité du placement des colonnes sur M et sur les cas complémentaires, par
   les tests de parité en mémoire de `ctest --preset ci-linux` ; le statut est rapporté par
   l'utilisateur (U-1).
2. Si un écart apparaît, l'axe d'angle est calculé par un terminal B-1 qui réutilise exactement la
   disposition existante (`PlaceColumns`/`ContractedRowAxis`). C'est le seul recours.
3. Une modification de `ContractedRowAxis` est **exclue** (U-1) : elle exigeait des empreintes Linux
   de référence des trois GLB d'opus avant et après modification, et ces empreintes ne seront pas
   relevées.
4. Documenter séparément les résultats des deux toolchains : MSVC mesuré sur la machine de
   développement, ci-linux rapporté par l'utilisateur.

## 7. Points où le temple engage le formalisme commun

| Marque | Engagement | Ce que cela ferme ou ouvre pour les rosaces et la micro-architecture | Réversible jusqu'à |
|---|---|---|---|
| F-1 | Les nombres sont des `double` évalués par l'`Evaluator` extrait (DT-1). L'unité est une étiquette de valeur, et seul « m » est admis | La rose (2D) et le réseau 3D réutilisent le même évaluateur. Un type `angle` ou `ratio` reste à ajouter : la porte est ouverte, rien n'est fermé | T1 |
| F-2 | L'ordre d'émission est l'ordre de dérivation (DT-2) | Les rosaces devront ordonner leurs remplages de la même façon. Compatible avec `emit`/`reduce` futur : la réduction prend la collecte dans l'ordre d'émission | T2 |
| F-3 | Les terminaux rendent des ancres avec l'arrondi du producteur (DT-4) | La micro-architecture a le même besoin : ancrer un gâble sur le sommet d'un pinacle. Le mécanisme est générique dans le noyau, et les noms d'ancres sont donnés par la bibliothèque | T2 |
| F-4 | Une bibliothèque peut rendre une suite de repères (DT-5) | Utile aux rosaces (positions des oculi données par une primitive savante). C'est la forme B-1 dans le formalisme commun | T2 |
| F-5 | Le puits maillage ajoute en `float` avec un seul arrondi, et l'adresse est fournie par le terminal (DT-6) | Le puits région (rose) et le puits réseau devront fixer leur propre règle d'arrondi. Ce plan n'en fixe aucune pour eux | T2 |
| F-6 | Ne sont pas construits : `emit`/`reduce`, `Region`/`CurveSet`, C_n/D_n, partitions relatives, `repeat` par longueur | Rien n'est fermé. Le noyau ne doit pas supposer une sorte unique : le type de forme est une variante, avec une seule alternative `Volume` en T2 (critère de T2) | — |
| F-7 | La syntaxe `for k in a .. b` (compte) et `each p in <suite>` | La rose a besoin du compte (n lobes) et le réseau a besoin de `each`. La syntaxe est figée en T1 et sert aux trois domaines | T1 |

## 8. Lots

Conventions :

- Effort en jours de développement, avec la marge entre bornes basse et haute. La marge couvre les
  réserves nommées.
- Chaque lot se termine par la suite de tests existante, avec 0 échec (`ctest`, MSVC Release ;
  ci-linux pour T4-T8, statut rapporté par l'utilisateur, U-1). Les contrôles de parité cités
  ci-dessous sont des tests ciblés supplémentaires, pas une affirmation de couverture exhaustive du
  domaine.
- Un lot qui touche une primitive partagée avec les monuments se termine **en plus** par le sha256
  des 3 GLB d'opus sous MSVC Release, comparé à la référence de T0 ; côté Linux, par la suite
  ci-linux verte (U-1).
- Chaque lot reçoit ses prédictions **avant** le build, dans le journal (§10).

### T0. Références, décisions, consignation et spécification du langage (2 à 3 j)

Contenu :

- Inscrire au registre (`temple_grammar_implementation.md`, U-3) les conventions C-1 à C-7 (§12) et
  les dettes Dt-1 à Dt-7 dans `../../../debt_cgarchi.md`.
- Consigner l'écart D-G5 / D-G11 (§12, C-1).
- Relever les sha256 des GLB d'opus `--monument hephaistos|parthenon|ares` sous **MSVC Release
  seulement** (U-1), avant toute modification d'une primitive partagée.
- Compter, sur la chaîne txt, pièces et parties pour la matrice M et les cas complémentaires (§9) :
  nombre de parties par famille, sommets, faces. C'est la table de référence des prédictions de T4-T7.
  Tout cas refusé par une primitive passe dans R (R-M01).
- Cartographier les étapes empruntées par chaque voie (évaluation, sérialisation éventuelle,
  `MonumentData`, `Monument*Settings`). Comparer au bit chaque frontière commune et les erreurs
  nommées ; si la voie grammaire contourne JSON, ne pas présenter le test d'aller-retour JSON comme
  preuve suffisante de parité.
- Confirmer que seuls `cgarchi-cli` et `tu_cgarchi_temple_grammar.cpp` consomment
  `classical_temple_grammar.h` [V par grep du 2026-12-12 ; à refaire].
- **Rédiger la spécification du langage** (U-2) : la sémantique énumérée au §5 (« Sémantique à figer
  avant T1 »), en EBNF, avec des exemples de référence analysables sans ambiguïté, et les catégories
  d'erreur structurées que P5 compare (l'interprète actuel ne lève que `TempleGrammarError` avec un
  message ; les catégories sont définies par la spécification).

Dépendances : aucune.

Critère d'acceptation : les 3 sha256 (MSVC Release) sont écrits dans ce document. La table des
comptes couvre les 50 cas de M et les cas complémentaires retenus en §9. Chaque contrôle de frontière
a un cas altéré qui le fait échouer ; la frontière `Monument*Settings` n'a pas de contrôle propre
(C-10). La comparaison JSON n'est exigée que pour les étapes réellement
empruntées par les deux voies. La spécification est écrite et **soumise à l'utilisateur** ; T0 est
clos par son accord, qui ouvre T1.

Effort : **2 à 3 j**, soit **+1 à +1,5 j** sur l'estimation initiale (1 à 1,5 j) pour la
spécification [E : huit points de sémantique du §5 à fixer, plus la grammaire EBNF et un exemple
de référence par point ; la relecture de l'utilisateur n'est pas comptée].

Prédiction : égalité exacte aux frontières communes sur le corpus retenu ; nombre de colonnes du
péristyle = 6c − 2. Prédictions détaillées, écrites avant mesure : `temple_grammar_implementation.md`
§3.1.

**Résultats de T0 (2026-12-12)** — détail, instruments et écarts : `temple_grammar_implementation.md` §3.

Empreintes de référence, MSVC Release (`build/windows-perso`, `opus.exe` reconstruit le 2026-12-12 à
17:42 ; `opus --monument <m> --out <m>.glb`, `sha256sum`) **[M]**, identiques à celles du 2026-12-11
(plan 4, §26.21-§26.22) :

| Monument | sha256 | Octets |
|---|---|---|
| `hephaistos` | `6d4941956c5312747be2af894437e1a248a042f1b6833f379bd715ee0e9ec71f` | 49 539 128 |
| `parthenon` | `12891bd69a313020c922ecd73a2fa51fa65473e6139f5972b0851aa5a2d353e6` | 85 058 792 |
| `ares` | `036a7bff25450181a5e6c63e71a73fbffc637b29387dba5b2b3d9f3e5b3c9a6e` | 3 656 |

Comptes de la chaîne txt sur M (50 cas) et K (90 cas) **[M]** (`TEST_cgarchi_temple_grammar_reference`,
instrument `DISABLED_print_the_counts_of_the_admitted_corpus`, contrôle
`every_admitted_case_has_the_reference_counts`). Les 140 cas se construisent (aucun cas ne passe dans
R, R-M01 non déclenchée) et leurs comptes ne dépendent que de (`colonnes`, `cella`) : les 14 valeurs de
`module` donnent la même ligne. Familles du §3 : parties / sommets / faces ; ornements : triglyphes /
regulae / mutules ; fronton : corniches rampantes + comble ; la famille cella compte les 4 colonnes de
porche.

| c | cella | 1 Krépis | 2 Colonnes | 3 Anneau | 4 Ornements | 5 Fronton | 6 Cella | Ornements t / r / m | Fronton | Colonnes de porche | Sommets | Faces |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 4 | `in_antis` | 4 / 64 / 48 | 22 / 324764 / 649440 | 1 / 96 / 192 | 180 / 37864 / 67232 | 3 / 114 / 216 | 19 / 59200 / 118324 | 44 / 44 / 92 | 2 + 1 | 4 | 422102 | 835452 |
| 4 | `aucune` | 4 / 64 / 48 | 22 / 324764 / 649440 | 1 / 96 / 192 | 180 / 37864 / 67232 | 3 / 114 / 216 | 0 / 0 / 0 | 44 / 44 / 92 | 2 + 1 | 0 | 362902 | 717128 |
| 6 | `in_antis` | 4 / 64 / 48 | 34 / 501908 / 1003680 | 1 / 96 / 192 | 276 / 57544 / 102176 | 3 / 114 / 216 | 19 / 59200 / 118324 | 68 / 68 / 140 | 2 + 1 | 4 | 618926 | 1224636 |
| 6 | `aucune` | 4 / 64 / 48 | 34 / 501908 / 1003680 | 1 / 96 / 192 | 276 / 57544 / 102176 | 3 / 114 / 216 | 0 / 0 / 0 | 68 / 68 / 140 | 2 + 1 | 0 | 559726 | 1106312 |
| 8 | `in_antis` | 4 / 64 / 48 | 46 / 679052 / 1357920 | 1 / 96 / 192 | 372 / 77224 / 137120 | 3 / 114 / 216 | 19 / 59200 / 118324 | 92 / 92 / 188 | 2 + 1 | 4 | 815750 | 1613820 |
| 8 | `aucune` | 4 / 64 / 48 | 46 / 679052 / 1357920 | 1 / 96 / 192 | 372 / 77224 / 137120 | 3 / 114 / 216 | 0 / 0 / 0 | 92 / 92 / 188 | 2 + 1 | 0 | 756550 | 1495496 |
| 10 | `in_antis` | 4 / 64 / 48 | 58 / 856196 / 1712160 | 1 / 96 / 192 | 468 / 96904 / 172064 | 3 / 114 / 216 | 19 / 59200 / 118324 | 116 / 116 / 236 | 2 + 1 | 4 | 1012574 | 2003004 |
| 10 | `aucune` | 4 / 64 / 48 | 58 / 856196 / 1712160 | 1 / 96 / 192 | 468 / 96904 / 172064 | 3 / 114 / 216 | 0 / 0 / 0 | 116 / 116 / 236 | 2 + 1 | 0 | 953374 | 1884680 |
| 12 | `in_antis` | 4 / 64 / 48 | 70 / 1033340 / 2066400 | 1 / 96 / 192 | 564 / 116584 / 207008 | 3 / 114 / 216 | 19 / 59200 / 118324 | 140 / 140 / 284 | 2 + 1 | 4 | 1209398 | 2392188 |
| 12 | `aucune` | 4 / 64 / 48 | 70 / 1033340 / 2066400 | 1 / 96 / 192 | 564 / 116584 / 207008 | 3 / 114 / 216 | 0 / 0 / 0 | 140 / 140 / 284 | 2 + 1 | 0 | 1150198 | 2273864 |

Lois mesurées sur ces lignes : colonnes 6c − 2 ; triglyphes 12c − 4 ; regulae 12c − 4 ; mutules
**24c − 4** (le plan prévoyait 24c − 8 [H], réfuté) ; une colonne : 14 762 sommets, 29 520 faces ; cella
`in_antis` : 15 pièces et 4 colonnes de porche, quel que soit c.

Spécification du langage : `temple_grammar_language.md`, **approuvée par l'utilisateur le 2026-12-12**,
choix O-1 à O-9 compris (U-5) : T0 est clos.

### T1. Langage `.grammar` : lexique, syntaxe, évaluateur extrait (3 à 5 j)

Contenu :

- Extraire `ExprParser` et `Evaluator` de `classical_temple_grammar.cpp` dans
  `shape_grammar_core_expr.{h,cpp}`, sans en changer la sémantique ; l'interprète txt les réutilise.
- Écrire un lexique qui garde les numéros de ligne par jeton. Il lève la dette du `Token` sans ligne.
- Analyseur : en-tête `grammar id/version` ; `uses` ; `param` avec énumération, bornes et défaut ;
  `require` avec le paramètre cité ; `let` ; règles avec gardes ; arguments nommés ; `for` et `each`
  ; `@` (placement).
- Vérification statique de **tous** les noms au chargement : symboles, paramètres, `let`, terminaux
  déclarés par la bibliothèque, ancres. C'est un progrès sur le txt, qui ne résout les noms qu'à
  l'évaluation (`classical_temple_grammar.cpp:919-925`).

Dépendances : T0, **et l'accord de l'utilisateur sur la spécification du langage** (U-2). T1
l'implémente telle qu'acceptée ; un écart découvert en T1 revient à la spécification avant le code.

Critère d'acceptation :

- Les 14 tests `TEST_cgarchi_temple_grammar.*` restent verts (14 [M], `TU --gtest_list_tests`, le
  2026-12-12 ; le plan initial en annonçait 15), ainsi que les tests de référence de T0
  (`TEST_cgarchi_temple_grammar_reference.*`).
- Pour les 50 cas de M, le document `monument/v25` dérivé par le txt est **égal à l'octet** avant et
  après l'extraction.
- 12 grammaires fautives ou plus sont refusées au chargement, chacune avec sa ligne : nom inconnu,
  terminal non déclaré, récursion, `uses` absent, paramètre sans domaine, etc. Chaque test a été vu
  rouge sur une version sans le contrôle.

Prédiction : diff nul sur 50 documents sur 50 ; aucune régression de temps mesurable sur le test
existant.

**Exécution (2026-12-12, `developer`).** Critères tenus sous MSVC Release : 50 / 50 documents égaux à
l'octet (et K, R) ; 14 + 12 tests verts ; 78 grammaires fautives refusées avec catégorie, sujet et
ligne, 54 contrôles vus rouges un à un ; suite `TU` sans échec. Fichiers :
`shape_grammar_core_expr.{h,cpp}`, `shape_grammar_core_language.{h,cpp}`,
`test/tu_cgarchi_shape_grammar_language.cpp`. **Écart au contenu, rapporté et non tranché** : la
vérification des « terminaux déclarés par la bibliothèque » suppose le registre de T2 ; T1 vérifie
seulement qu'un terminal appartient à une bibliothèque déclarée par `uses` (E9 non testé, Dt-9,
document d'exécution §4.2). Conventions nouvelles C-11 à C-24 ; détail au §4 du document
d'exécution.

**Correctifs de la revue de T1 (2026-12-12, `developer`, décision U-6).** Profondeurs bornées à 256
au chargement (`limite`) : expression (analyseur partagé, le txt compris), blocs, chaînes d'appels ;
m-1 à m-6 appliqués ; m-7 en dette (Dt-13). Spécification amendée ([A-1], [A-2]) ; conventions C-25
à C-30 ; dettes Dt-12, Dt-13 ; prédictions, mesures et preuve rouge → vert au §4.7 du document
d'exécution.

### T2. Noyau minimal `Volume` (3 à 5 j)

Contenu : `shape_grammar_core.{h,cpp}`, avec :

- un repère (origine et axes) ;
- la dérivation en profondeur et l'ordre d'émission (DT-2) ;
- `for` et `each` ;
- le placement `@` en translation ;
- les ancres (DT-4) et les suites de repères (DT-5) ;
- un registre typé de bibliothèques (`uses`) ;
- un puits maillage générique, avec ajout à un seul arrondi `float` (DT-6) et étiquette de pièce
  opaque ;
- les bornes de charge : 2²⁴ faces, comme `kTempleMaxFaces`, et une profondeur de dérivation bornée.

Ne pas construire F-6.

Ordre imposé par U-7 : le registre des déclarations, lu par le chargeur, vient **en premier** ; la
borne des profondeurs au chargement passe à 64 au même lot.

Dépendances : T1.

Critère d'acceptation :

- (U-7) Le chargeur, muni du registre, refuse : bibliothèque inconnue (`en-tete`) ; terminal absent de
  sa bibliothèque (`nom-inconnu`) ; arité ou genre d'un argument positionnel, argument nommé requis
  absent ou inconnu, unité autre que l'unité attendue (E9), terminal d'un genre autre que celui de
  l'emploi, pièces ou suite (`type`) ; champ d'ancre absent du terminal qui lie l'ancre
  (`nom-inconnu`). Chaque contrôle a un test vu rouge, contrôle neutralisé, puis vert.
- (U-7) Profondeurs au chargement bornées à 64 : 64 admis, 65 refusé, chaque test vu rouge avec la
  borne à 63 et à 65 ; 157 / 157 documents du txt égaux à l'octet ; pile minimale du pire cas admis
  remesurée.
- Aucun include de domaine dans `shape_grammar_core*` (grep `classical_|gothic_` = 0). Ce contrôle a
  été vu rouge sur un include ajouté.
- Une bibliothèque de test (boîtes) produit, par une grammaire jouet, un maillage égal à l'octet à
  l'assemblage écrit à la main.
- Un échange de deux symboles d'une règle rend le test rouge.
- La sorte de forme est une variante, et un test de compilation le vérifie.

Prédiction : la grammaire jouet de 3 × 4 boîtes s'évalue en moins de 1 ms [E].

**Correctifs de la revue de T2 (2026-12-13, `developer`, décision U-9).** H-1 (fonction `let` écrite
après son appelant), H-2 / H-3 (bornes de boucle au-delà de 2⁵³, txt compris), M-1 (A-4 : translation
non finie, sommet hors de la plage `float`), M-2 (limites relatives à la dérivation), M-3 (A-5 : 10⁷
développements), L-1 à L-3. Conventions C-45 à C-51 ; dettes Dt-20 à Dt-22 ; prédictions, mesures et
preuve rouge → vert au §5.7 du document d'exécution.

**Amendements A-6 et A-7 (2026-12-13, `developer`, décision U-10).** A-6 : appels de fonctions `let`
comptés dans le travail borné (dérivation : un développement chacun ; instanciation : budget propre
de 10⁷ appels, [O-10]) ; A-7 : règle des bornes de boucle au-delà de 2⁵³ inscrite au §5 de la
spécification. Conventions C-52, C-53 ; Dt-20 et Dt-22 levées, Dt-23 ; prédictions, mesures et
preuve rouge → vert au §5.8 du document d'exécution.

### T3. Bibliothèque `temple` : terminaux et adaptateurs (2 à 4 j)

Contenu : `shape_grammar_temple.{h,cpp}` déclare les terminaux du §6 et les six constructeurs d'objets
de U-11 (`krepis`, `peristyle`, `columns`, `entablature`, `pediment`, `cella`). Pour chacun :

- un adaptateur DT-3, qui remplit le bloc typé de `MonumentData` et appelle `Monument*Settings` ;
- la primitive existante ;
- les ancres et les repères rendus ;
- l'adresse `TempleAddress` de chaque pièce.

Les mesures partagées (section unique, `MeasuredEntablature`, `CheckedPediment`, maillages des tours)
vivent dans des **objets de bibliothèque liés par ancre** (U-11, piste C de
`temple_grammar_t3_context.md`, amendement A-8) : un constructeur reçoit un bloc de clés, rend un
objet immuable typé, et les terminaux suivants le reçoivent en argument positionnel. Les objets
vivent le temps de la dérivation. Il n'y a pas d'état statique. Les validations croisées de
`LayoutWithColumns` sont refaites dans le premier terminal qui détient leurs entrées (U-11, Q-4).

La seule primitive nouvelle est `krepisCourse` : la construction d'**un** degré, extraite de
`BuildKrepisMesh`, que `BuildKrepisMesh` appelle ensuite. C'est une primitive partagée.

Dépendances : T2.

Critère d'acceptation :

- Pour le cas par défaut (6 colonnes, module 0.5, `in_antis`), chaque terminal appelé seul produit
  une pièce égale à l'octet à la plage correspondante du maillage de `BuildTempleMesh`, retranslatée
  pour les colonnes. Un test par famille, vu rouge sur une clé d'argument altérée d'1 ulp `float`
  (§9).
- Les sha256 des 3 GLB d'opus sont **inchangés sous MSVC Release** par rapport aux références T0 ; côté
  Linux, la suite ci-linux est verte (statut rapporté par l'utilisateur, U-1).

Prédiction : 7 familles sur 7 égales à l'octet au premier essai, sauf `krepisCourse` si l'extraction
change l'ordre des sommets (probabilité faible [E]).

**Exécution (2026-12-13, `developer`, décision U-11).** 20 terminaux (six constructeurs, C-60) ;
amendements A-8 et A-9 ; 7 familles sur 7 égales à l'octet au premier essai ; GLB inchangés.
Conventions C-54 à C-66 ; Dt-15 et Dt-16 levées, Dt-24 à Dt-27 ; mesures au §6 du document
d'exécution.

**Correctifs de la revue (2026-12-13, `developer`, décision U-12).** Chaque branche de la cella dans
l'anneau atteinte par la grammaire, même message que la voie monument ; motifs comparés dans tous les
refus de `temple` ; objets à preuve d'adresse ni copiables ni déplaçables ; quatre tests de typage ;
travail répété mesuré (7,9 % à c = 12), non optimisé. C-67, C-68 ; Dt-28 à Dt-33 ; document
d'exécution §6.7.

### T4. Grammaire : krépis, péristyle, colonnes (2 à 3 j)

Contenu : `grammar_doric_temple.grammar` jusqu'au péristyle (familles 1 et 2) : paramètres, `require`,
tous les `let` du txt, cumuls de la krépis et axes en B-2. Test de parité **par préfixe** : les
parties 1 et 2 de la nouvelle voie sont égales à l'octet au préfixe correspondant des tableaux de la
référence (P1-P3 restreints). Traitement de R-FMA (§6).

Dépendances : T3.

Critère d'acceptation : parité par préfixe sur les 50 cas de M, sous MSVC **et** ci-linux. Elle est
vue rouge sur trois mutations : cumul de la krépis dans l'ordre inverse, côtés Right et Left
échangés, marque d'angle sur le dernier et non le premier élément de chaque côté.

Prédiction : parité sur le corpus des deux plateformes si les axes B-2 reproduisent le calcul existant.
Si R-FMA diverge, le terminal B-1 est le repli prévu ; le résultat est mesuré, pas présumé.

**Exécution (2026-12-13, `developer`, décision U-13).** `grammar_doric_temple.grammar` jusqu'aux
colonnes ; axe d'angle en B-1 d'emblée par les champs d'ancre de `temple.peristyle` (QB-1 appliquée
par lecture, R-FMA non mesurable localement) ; axes intérieurs et cumuls de la krépis en B-2 ; parité
par préfixe 140 / 140 sous MSVC au premier essai ; mutations N2, N4, N5, N7 (lecture N7b) et marque
d'angle rouges ; Dt-33 corrigée. C-69 à C-77 ; Dt-6 appliquée, Dt-26 et Dt-33 levées, Dt-34 à
Dt-36 ; document d'exécution §7.

**Correctifs de la revue (2026-12-13, `developer`, décision U-14).** `.gitattributes` : `.grammar` et
txt de `src/cgarchi/data` en `eol=lf` ; tests de mutation sur texte normalisé en LF ; égalité au bit des
cumuls de la krépis et des axes intérieurs (N7a rouge sur 124 cas) ; divergence de l'axe d'angle
fusionné mesurée par simulation (15 rangées sur 140, aucun sommet `float` changé) ; `let` des ptéras
et du toichobate comparés au document ; suite `doric_temple` de 24,7 à 15,2 s. C-78 à C-81 ; Dt-6,
Dt-34, Dt-35 mises à jour, Dt-37, Dt-38 ; document d'exécution §7.7.

### T5. Grammaire : entablement (2 à 3,5 j)

Contenu : anneau, triglyphes, regulae et mutules. Ancre EN10 `colonne.sommet` pour le pied, repères de
la frise et des ornements (B-1).

Dépendances : T4.

Critère d'acceptation : parité par préfixe, familles 1 à 4, sur M, sous MSVC et ci-linux. Elle est vue
rouge sur deux mutations : pied de l'entablement en `hauteur + dessus` sans l'arrondi `float` (EN10
contourné), et regulae émises avant les triglyphes.

Prédiction : 50 sur 50 sur les deux plateformes, une fois T4 vert. La mutation EN10 est rouge sur au
moins 1 cas sur 50 [H] ; si elle ne l'est sur aucun, c'est que la matrice ne contient aucune hauteur
de colonne non représentable en `float` : on ajoute alors un cas qui en contient une.

**Exécution** (2026-12-13, U-15, `developer`) : MSVC, parité par préfixe des familles 1 à 4 140 / 140
au premier build ; pied égal au bit à `entablatureFoot` sur 140 cas ; N6 rouge en P1 sur M 50 / 50
(130 / 140 avec K, sans cas ajouté) et au bit 140 / 140 ; regulae avant triglyphes 10 / 10 ; N3
10 / 10 ; F-data de l'entablement 140 / 140 ; 157 / 157 documents ; aucun code C++ modifié ; suite
`doric_temple` 20,9 s. ci-linux non jouée. Document d'exécution §8.

**Correctifs de la revue (2026-12-13, `developer`, décision U-16).** Clés de contrôle de l'entablement (`architraveHeight`, `corniceHeight`, `metopeWidth`, `channelDepth`) consignées (C-88, Dt-39) ; Dt-34 et C-83 reformulées (hypothèse intra-unité) ; mutation du nu des métopes, spécifique de l'entablement (C-89) ; prédicats exacts pour l'ordre, N6 et N3 ; N6 au bit à 140 ; deux tests fusionnés, référence réduite écartée (C-90) ; suite `doric_temple` non raccourcie (Dt-37). Document d'exécution §8.8.

### T6. Grammaire : fronton (1 à 2 j)

Contenu : corniches rampantes Front et Back, comble, avec les mesures partagées (B-1).

Dépendances : T5.

Critère d'acceptation : parité par préfixe, familles 1 à 5. Elle est vue rouge sur l'échange de Front
et Back.

Prédiction : 50 sur 50.

**Exécution** (2026-12-14, U-17, `developer`) : MSVC. Le fronton est entièrement B-1 (C-92, [V] par
lecture : même fonction exportée `detail::BuildPedimentPieces` dans les deux voies, aucune expression
de la grammaire n'y reproduit un calcul C++). Clés lues par la conversion relevées par un détecteur
contrôlé (C-93). Parité par préfixe des familles 1 à 5 140 / 140 au premier build ; F-data du bloc
`pediment` 140 / 140 ; pied au bit 140 / 140 ; N9 10 / 10 ; N1 en deux lectures (N1a pièces 10 / 10 ;
N1b constructeur, refus `ancre-absente` à la ligne, R-CTX) ; nu du tympan spécifique du fronton
(10 / 10, vert sur les familles 1 à 4) ; 157 / 157 documents ; aucun code C++ modifié ; suite
`doric_temple` 24,6 s. ci-linux non jouée. Document d'exécution §9.

### T7. Grammaire : cella (1,5 à 3 j)

Contenu : garde `cella == "in_antis"`, pièces de la cella, colonnes des porches par `porchAxes`.

Dépendances : T6.

Critère d'acceptation : **parité complète P1-P3** sur les 50 cas de M, sous MSVC et ci-linux. Elle est
vue rouge quand on retire une colonne de porche.

Prédiction : 50 sur 50. Le nombre de parties est égal à celui relevé en T0 pour chaque cas.

### T8. Matrice complète, refus, cas négatifs, CLI (1,5 à 2,5 j)

Contenu :

- Refus P5 sur l'ensemble R (§9), selon les catégories d'erreur définies au §4.
- Batterie de cas négatifs N (§9), chacun vu rouge.
- Nouvelle commande `cgarchi-cli grammar <id | fichier> --param k=v ... --glb sortie.glb`.
- P4 : GLB égal à l'octet à celui de `cgarchi-cli temple` sur 3 cas.
- Temps de la suite de parité mesuré sous MSVC Release et sous ASan à la demande.

Dépendances : T7.

Critère d'acceptation :

- P1-P5 verts sur le corpus explicitement défini en §9, sous les deux plateformes. Le rapport de
  résultat indique le nombre de cas et les axes couverts ; il n'emploie pas « tous les paramètres »
  comme équivalent de cette suite finie.
- Les cas N sont tous rouges.
- Pour chacun des 3 cas, le GLB de la nouvelle CLI est égal à celui de l’ancienne CLI sur la même
plateforme ; aucune comparaison croisée MSVC/GCC n’est requise.

Prédiction : la suite de parité dure moins de 10 s en Release [E, 100 constructions de temple à moins
de 100 ms chacune ; majorant].

### T9. Retrait éventuel du txt et de `cgarchi-cli temple` (0,5 à 1 j)

**Exécuté le 2026-12-16** (U-23) : accord de l'utilisateur et relevé de CI rapporté par lui ; retrait selon le §12.4 du document d'exécution, mesures au §12.9.

Contenu :

- Figer la référence : table des sha256 de (sommets, faces, parties) pour les 50 cas de M, **sous
  MSVC Release seulement** (décision de l'utilisateur du 2026-12-12 sur PO-1, C-7). Aucune table
  ci-linux n'est figée : ses valeurs ne sont pas lisibles depuis la machine de développement (U-1).
  Le test des empreintes figées ne s'exécute donc que sous MSVC ; sous un autre compilateur, il est
  sauté avec son motif.
- **Tant que l'utilisateur n'a pas fourni de relevé ci-linux**, `grammar_doric_temple.txt`, son
  embarquement, l'interprète txt, `cgarchi-cli temple` et les tests de comparaison entre les deux voies
  sont **conservés** : ils sont la seule référence de Linux, qui la perdrait au retrait.
- Retrait (seulement si l'utilisateur l'accorde **et** a fourni un relevé ci-linux, qui donne alors la
  table Linux) : `grammar_doric_temple.txt`, son embarquement, `DeriveTempleMonument`, le reste de
  `classical_temple_grammar.{h,cpp}` qui n'a pas été extrait, la commande `temple` de `cgarchi-cli` et
  les tests de l'ancien interprète qui n'ont pas d'équivalent.
- Mettre à jour `debt_cgarchi.md` et ce document.

Dépendances : T8. Le retrait est une décision de maintenance distincte de la parité : il n'a lieu
qu'après accord explicite, et après un relevé ci-linux fourni par l'utilisateur. Sans l'un ou l'autre,
T9 se limite au gel de la table MSVC et à la mise à jour documentaire.

Critère d'acceptation :

- Le test des empreintes figées (table MSVC) est vert sous MSVC Release.
- Il est vu rouge sur une empreinte altérée.
- Sans relevé ci-linux : le txt, `cgarchi-cli temple` et les tests de comparaison sont présents et
  verts sous MSVC ; côté Linux, la suite ci-linux, qui les joue, est verte (statut rapporté par
  l'utilisateur, U-1).
- Avec relevé ci-linux et retrait accordé seulement : `grep grammar_doric_temple.txt` = 0 hors des
  documents de plan.
- Les sha256 des 3 GLB d'opus sont inchangés sous MSVC Release ; côté Linux, la suite ci-linux est
  verte (statut rapporté par l'utilisateur, U-1).

Prédiction : la table MSVC est figée et le test est rouge sur une empreinte altérée ; sans relevé
ci-linux, rien n'est retiré, et Linux garde comme référence la construction de la voie txt dans le
même binaire. Une différence MSVC/GCC n'est pas en soi un échec ; chaque voie nouvelle doit
correspondre à l'ancienne sur sa plateforme.

**Effort total : 18,5 à 32 j** (T0 2-3 ; T1 3-5 ; T2 3-5 ; T3 2-4 ; T4 2-3 ; T5 2-3,5 ; T6 1-2 ;
T7 1,5-3 ; T8 1,5-2,5 ; T9 0,5-1). Ordre de grandeur : **un mois-développeur**. La borne haute
suppose T1 et T2 à leur maximum, ce qui reste plausible (premier client d'un noyau). La spécification
écrite en T0 retire une part du travail de conception de T1 ; l'estimation de T1 n'est pas réduite
pour autant [E, prudence : la réduction n'est pas mesurable avant T1].

Chemin critique : tous les lots, en série. T1 ne commence qu'après l'accord de l'utilisateur sur la
spécification (U-2) ; il reste indépendant des empreintes.

## 9. Matrice de paramètres et cas négatifs

**M, corpus initial admis (50)** : `colonnes` ∈ {4, 6, 8, 10, 12} × `module` ∈ {0.1, 0.37, 0.5, 1, 3} ×
`cella` ∈ {`in_antis`, `aucune`}, avec `ordre = dorique` et `entrecolonnement = monotriglyphe`. Ce corpus ne couvre pas le continuum réel de `module` et ne constitue pas une preuve de parité universelle.

- Les deux bornes de `module` sont incluses.
- 0.5 est le défaut.
- 0.37 n'est pas dyadique : il exerce les arrondis.
- Si une primitive refuse un cas de M sur la chaîne txt (réserve R-M01, §11), ce cas passe dans R,
  sous P5, et le compte est corrigé dans le journal.

**Cas complémentaires à ajouter au corpus** : tester les valeurs entières impaires de `colonnes` dans [4,12] comme cas refusés de R ; pour `module`, les bornes, leurs voisins représentables via `nextafter` et un ensemble déterministe documenté de valeurs intermédiaires ; croiser les cas admis avec les deux valeurs de `cella`. Toute valeur refusée par une primitive sur l'ancienne voie est déplacée de M vers R avec son motif. Même élargi, ce corpus reste une vérification par échantillonnage, pas une preuve exhaustive du domaine réel.

**K, cas complémentaires admis (fixés en T0) : 90** = `colonnes` ∈ {4, 6, 8, 10, 12} × 9 valeurs de
`module` × `cella` ∈ {`in_antis`, `aucune`}, avec `ordre = dorique` et
`entrecolonnement = monotriglyphe`. Les bornes 0.1 et 3 sont déjà dans M. Les 9 valeurs de `module`,
dans le texte exact passé en paramètre :

| Rôle | Texte du paramètre | Valeur |
|---|---|---|
| voisin intérieur de la borne basse | `0.10000000000000002` | nextafter(0.1, +∞), `%.17g` |
| voisin intérieur de la borne haute | `2.9999999999999996` | nextafter(3, 0), `%.17g` |
| intermédiaires | `0.13`, `0.25`, `0.42`, `0.7`, `1.15`, `1.9`, `2.45` | littéraux décimaux |

Les intermédiaires sont choisis une fois pour toutes, sans tirage : sept valeurs étalées de la borne
basse à la borne haute, distinctes de celles de M, une seule dyadique (0.25), les six autres non
représentables en binaire (elles exercent les arrondis comme 0.37). Le texte des voisins est produit
par `%.17g` et le test vérifie que sa lecture rend exactement `nextafter` (sinon le cas ne serait pas
le voisin annoncé).

**R complété (fixé en T0) : 17 cas**, ceux du tableau ci-dessous plus `colonnes` 7 et 9 (les impairs
de [4, 12] sont alors tous présents : 5, 7, 9, 11) et `module` = `nan` (la CLI l'admet en entrée
comme chaîne JSON : `"module": "nan"`, transmise telle quelle à `Derive`). Les voisins extérieurs sont
`0.099999999999999992` (nextafter(0.1, 0)) et `3.0000000000000004` (nextafter(3, +∞)), en `%.17g`.

**R, corpus de cas refusés (environ 15)**, P5 sur chacun : ce corpus vérifie les catégories d'erreur
retenues ; il ne prouve pas l'équivalence de refus pour toute entrée invalide possible.

| Paramètre | Valeurs refusées |
|---|---|
| `colonnes` | 2, 3, 5, 11, 14, 6.5 (type) |
| `module` | nextafter(0.1, 0) ; nextafter(3, +inf) ; 0 ; NaN si la CLI l'admet en entrée |
| `entrecolonnement` | `ditriglyphe` (refus par `require`, le seul refus « métier ») ; `autre` |
| `ordre` | `ionique` |
| `cella` | `prostyle` |
| autres | paramètre inconnu `foo=1` |

**N, cas négatifs : des mutations de la grammaire ou des arguments, toutes vues rouges**, chacune
une fois. Chaque cas valide un **instrument**, et non le code :

| # | Mutation | Contrôle qui doit rougir | Lot |
|---|---|---|---|
| N1 | Terminaux inversés : `Fronton` avant `Entablement` dans l'axiome | P1 (et P3) | T6 ; lu en deux cas sous la piste C (C-97 b) : pièces du fronton avant celles de l'entablement, P1 ; constructeur du fronton avant celui de l'entablement, refus `ancre-absente` à la ligne (R-CTX) |
| N2 | Côtés `Right` et `Left` échangés | P1 | T4 |
| N3 | Une cote décalée d'**1 ulp `float` relatif** : `metope × (1 + 2⁻²³)` | P1 sur au moins 1 cas | T5 |
| N4 | Une colonne retirée (`for k in 0 .. n − 3`) | P1 (compte) | T4 |
| N5 | Adresse fausse (`Back` pour `Front`), géométrie intacte | **P3 seul** (P1 et P2 verts) : prouve que P3 est un contrôle indépendant | T4 |
| N6 | EN10 contourné (pied sans arrondi `float`) | P1 sur au moins 1 cas (sinon, cas ajouté) | T5 |
| N7 | Cumul de la krépis dans l'ordre inverse | P1 sur au moins 1 cas | T4 |
| N8 | Grammaire sans `require colonnes % 2 == 0` | P5 sur `colonnes = 5` | T8 |
| N9 | Front et Back du fronton échangés | P1 | T6 |

Remarque d'instrument. Une cote décalée d'**1 ulp `double`** n'est **pas** un cas négatif valide
pour un critère à l'octet sur des sommets `float` : l'arrondi `float` l'absorbe le plus souvent, et
le contrôle pourrait rester vert sans être fautif. Elle est mesurée en T8 comme **sensibilité**
(combien de cas sur 50 rougissent), pas comme critère. Le décalage d'1 mm n'a de sens que pour la
tolérance de repli (QB-1) ; il n'est pas retenu.

## 10. Journal de prédictions (initial)

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| T0 | Égalité champ à champ aux frontières communes | comparaison au bit des valeurs et erreurs | égalité sur les 140 cas aux frontières observables : document → `MonumentData` (125 clés, 2 suites, 1 polygone, 2 listes), recalcul des 75 clés à un produit, P1-P3 entre deux constructions ; R : 17 refus classés comme prévu. Évaluation non observable avant T1 ; `*Settings` sans comparateur (PO-3, tranché : C-10) | frontières non toutes observables | 5 |
| T0 | Colonnes du péristyle = 6c − 2 (22, 34, 46, 58, 70) | compte des parties `TempleMeshPart` | 22, 34, 46, 58, 70 sur les 140 cas ; mutules 24c − 4 et non 24c − 8 | mutules (prédiction annexe) | 1 |
| T0 | Seuls `cgarchi-cli` et un fichier de test consomment `classical_temple_grammar.h` | grep des include | `cgarchi-cli/main.cpp:41`, `test/tu_cgarchi_temple_grammar.cpp:11` (et le nouveau `tu_cgarchi_temple_grammar_reference.cpp`) ; minorant (grep) | aucun | — |
| T1 | Documents `monument/v25` identiques à l'octet après extraction, 50 sur 50 (et 90 sur 90 sur K, 17 messages de R) | diff des documents dérivés (`DISABLED_write_the_derived_documents`, `cmp`) | 157 / 157 égaux à l'octet (M 50, K 90, R 17) ; comparateur vu rouge (156 / 157 sur un octet altéré) | aucun | — |
| T1 | 28 grammaires fautives refusées au chargement (catégorie, sujet, ligne), chacune rouge sans son contrôle ; E1-E13 conformes sauf E9 (déclarations de bibliothèque) | tests du langage ; mutation scriptée du chargeur | 78 grammaires fautives (9 catégories) ; 54 contrôles neutralisés un à un, 54 / 54 rouges ; E1-E13 conformes, E9 non testé | 78 au lieu de 28 ; deux contrôles incapables d'échouer, retirés ; appel `f()` admis contre l'EBNF, corrigé | 6 ; 7 ; 1 |
| T1 | Aucune régression de temps : écart des médianes < 5 % sur `TEST_cgarchi_temple_grammar.*` | temps gtest, 3 exécutions avant et après | médianes 389 → 388 ms (−0,3 %) | aucun | — |
| T1 | Noyau sans en-tête de domaine (grep = 0, vu rouge) ; `cgarchi-cli` compile ; suite `TU` sans échec | grep ; build ; `TU.exe` complet | grep 0 (1 sur copie altérée) ; `cgarchi-cli` compile sans avertissement ; 3 645 tests, 0 échec, 414 s (MSVC ; ci-linux non jouée, U-1) | aucun | — |
| T1 (revue) | 157 / 157 documents du txt inchangés par les correctifs ; chaque nouveau test rouge sans son correctif, puis vert ; pire cas admis chargé dans la pile par défaut avec une marge ≥ 4 | `cmp` contre un relevé d'avant ; builds neutralisés ; fil à pile réduite | 157 / 157 ; 15 / 15 nouveaux tests vus rouges (trois builds neutralisés) puis verts ; pire cas admis : 768 à 832 Kio sur 1 Mio (MSVC Release), marge ≈ 1,2 | marge de pile 3 à 4 fois plus faible que prévu (PO-11) ; 500 parenthèses sans plantage sous neutralisation, contre la revue | 1 ; 1 |
| T2 | Aucun include de domaine dans le noyau | grep, vu rouge une fois | 0 ligne ; 1 sur une copie altérée [M] | aucun | — |
| T2 | 157 / 157 documents du txt égaux après la borne à 64 ; tests de borne rouges à 63 et à 65 ; pile du pire cas admis remesurée | relevé avant modification, `cmp` ; deux builds neutralisés ; fil à pile réservée | 157 / 157 ; rouges ; 192-200 Kio, marge ≈ 5,1 [M] | aucun | — |
| T2 | Chaque contrôle du registre et de la dérivation rouge, neutralisé | 30 mutations, une par build | 30 / 30 rouges ; 2 par violation d'accès [M] | rouge par plantage pour 2 | contrôle retiré qui laisse un déréférencement nul |
| T2 | Grammaire jouet égale à l'octet à l'assemblage écrit à la main, < 1 ms | test du noyau ; instrument de temps | égale à l'octet [M] ; temps **non mesuré** (exécution arrêtée, faute de mémoire) | — | — |
| T2 | `cgarchi-cli` compile ; `TU` sans échec | build ; `TU.exe` complet | compile [M] ; **`TU` complet non exécuté** | — | — |
| T2 (revue) | 157 / 157 documents du txt inchangés ; chaque nouveau test rouge avant son correctif (ou correctif neutralisé), puis vert ; suites ciblées et suite `TU` complète sans échec | `cmp` contre le relevé d'avant ; build rouge et builds neutralisés ; `TU.exe` complet | 157 / 157 ; 15 nouveaux tests rouges sur le build rouge, le 16e rouge neutralisé, 3 builds neutralisés ; suites ciblées 83 + 38 + 14 + 12 ; `TU` 3 714 tests, 0 échec (binaire précédant une correction de commentaire) ; jouet 27,8 µs [M] (document d'exécution §5.7.4) | M-3 en 1,98 s au lieu de 2 à 10 s ; instrument du txt à 2⁵³ corrigé | 6 ; 2 |
| T2 (A-6, A-7) | 157 / 157 documents du txt inchangés ; chaîne exponentielle de fonctions `let` refusée en `limite` en quelques secondes, à la dérivation et à l'instanciation ; chaque nouveau test rouge correctif neutralisé, puis vert ; suites ciblées et `TU` sans échec | `cmp` contre le relevé d'avant ; build neutralisé ; temps gtest ; `TU.exe` complet | 157 / 157 ; chaîne maximale admise (`f31`, 2³² − 1 appels) refusée en 1,87 s (dérivation) et 1,81 s (instanciation) ; 4 nouveaux tests rouges neutralisés (chaînes tuées au temps), chaque phase vue rouge seule, puis verts ; suites ciblées 83 + 42 + 14 + 12 ; `TU` 3 718 tests, 0 échec, sur le binaire final [M] (document d'exécution §5.8.4) | coût de la chaîne de Dt-20 : 2³² − 1 appels et non 2⁶³ | 1 |
| T3 | 7 familles sur 7 égales à l'octet au premier essai | test par terminal | 7 / 7 au premier essai ; puits entier égal à `BuildTempleMesh` ; F-data 140 / 140 ; 28 contrôles neutralisés, 28 rouges [M] (document d'exécution §6.3) | deux clés d'altération sans effet, corrigées avant le vert | instrument |
| T3 | sha256 des 3 GLB d'opus inchangés sous MSVC Release ; suite ci-linux verte (U-1) | sha256 avant/après sous MSVC ; statut ci-linux rapporté par l'utilisateur | 5 empreintes inchangées (3 GLB et 2 extérieurs) [M] ; ci-linux non jouée | ci-linux à rapporter | U-1 |
| T3 (revue) | 157 / 157 documents du txt inchangés ; chaque branche de `RequireCellaInTemple` atteinte par la grammaire et refusée avec le même message par la voie monument ; chaque nouveau test rouge, contrôle neutralisé, puis vert ; motifs vérifiés dans tous les tests de refus de `temple` ; travail répété < 10 % de la dérivation à c = 12 [E] | `cmp` contre le relevé d'avant ; builds neutralisés, restauration sous sha256 ; instrument de temps | 157 / 157 ; 4 branches atteintes, messages identiques ; 11 neutralisations, 11 rouges ; motifs justes au premier essai ; travail répété 5,4 ms sur 68,9 ms (7,9 %) ; `TU` 3 767 tests, 0 échec [M] (document d'exécution §6.7) | placement `@` d'un objet refusé en `nom-inconnu` et non `type` (Dt-33) ; coût unitaire de la validation 2 à 10 fois sous-estimé | 1 ; estimation |
| T4 | Parité sur le corpus ; recours à B-1 si R-FMA diverge | parité par préfixe, par plateforme | B-1 de l'axe d'angle appliqué d'emblée, par lecture (U-13, C-70) ; MSVC : 140 / 140 au premier essai ; ci-linux non jouée (U-1, Dt-34) [M] (document d'exécution §7) | recours à B-1 sans mesure de divergence, sur décision | U-13 |
| T4 | 157 / 157 ; Dt-33 rouge sur le chargeur d'avant ; F-data des `let` et des blocs 140 / 140, réécritures fautives rouges ; N2, N4, N5, N7, marque d'angle rouges ; N7a (associations) rouge sur 0 cas [E] | `cmp` ; build d'avant et builds neutralisés ; F-data ; mutations | 157 / 157 ; rouge puis vert ; 140 / 140, 40 et 30 cas rouges ; 10 / 10 chacune, N5 en P3 seul ; N7a 0 / 140 avec 124 cas à `double` changé [M] | une mutation de `let` incapable d'échouer (facteur 2), remplacée | 2 |
| T4 (revue) | 157 / 157 ; extraction sans la règle `eol=lf` : `.grammar` et txt en CR LF, avec elle en LF ; texte CR LF : 2 tests de mutation rouges avant la robustification, 0 après ; égalité au bit des cumuls et des axes 140 / 140, rouge sur 124 cas sous N7a, parité verte ; axe d'angle fusionné (`std::fma`) différent en `double` sur 15 rangées sur 140, 0 cas rouge en P1 [E] ; suite `doric_temple` de 24,7 s à 14-18 s [E] | clone jetable ; builds neutralisés ; instruments désactivés ; temps gtest | 157 / 157 ; extraction : 217 et 251 CR sans la règle, 0 avec ; 2 rouges puis 17 / 17 ; au bit 140 / 140, 124 rouges sous N7a, parité 140 / 140 ; 15 rangées, 30 cas, 0 rouge en P1 (instrument contrôlé) ; 24,7 → 15,1-15,3 s, parité seule 11,7 s [M] (document d'exécution §7.7) | critère de T8 (10 s) non atteint par ce lot (Dt-37) | — |
| T5 | 50 sur 50 ; N6 rouge sur au moins 1 cas. Prédictions détaillées, écrites avant le premier build (U-15) : document d'exécution §8.1 | parité par préfixe, mutation | MSVC : 140 / 140 au premier build ; N6 en P1 50 / 50 sur M, 130 / 140 au total, au bit 140 / 140 ; ordre et N3 10 / 10 ; 157 / 157 ; suite 20,9 s ; ci-linux non jouée [M] (document d'exécution §8.4, §8.5) | N6 vert en P1 sur les 10 cas à M = 0,7 (écart de 0,04 ulp `float`) ; suite à 20,9 s et non 17-19 s | 2 |
| T5 (revue) | 157 / 157 ; parité 140 / 140 ; nouvelle mutation de l'entablement rouge en P1 sur les cas de mutation et verte sur les familles 1 et 2, N3 rouge sur les deux ; ordre, N6, N3 rouges seuls sous NE(1) ; N6 au bit = 140 ; suite de 22,0 s à 21-22,5 s [E]. Prédictions détaillées, écrites avant le premier build : document d'exécution §8.8.1 | mutation, builds neutralisés, temps gtest (médiane de 3) | 157 / 157 ; 140 / 140 ; `metopeFace` × (1 + 2⁻¹⁷) 10 / 10, familles 1 et 2 : 0 / 10, N3 10 / 10 ; NF, NG, NH, NI conformes ; N6 au bit 140 ; référence sans fronton ni cella égale 140 / 140 mais − 0,57 s seulement, écartée ; fusion − 0,6 s ; suite 23,1-23,6 s sur le binaire final, série alternée 23,8 → 24,5 s (bruit ± 4 s) ; `TU` 3 791, 0 échec [M] (document d'exécution §8.8.4, §8.8.5) | 2⁻²³ rouge sur 1 cas sur 10 et 2⁻²⁰ sur 7 (facteur 2⁻¹⁷ retenu) ; suite non raccourcie | 1 ; 3 |
| T6 | 50 sur 50. Prédictions détaillées, écrites avant le premier build (U-17) : document d'exécution §9.1 | parité par préfixe, mutations N9 et N1, comparaison restreinte | MSVC : 140 / 140 au premier build ; F-data 140 / 140 ; N9, N1a 10 / 10 ; N1b refusé à sa ligne ; nu du tympan 10 / 10, 0 sur les familles 1 à 4 ; 157 / 157 ; suite 24,6 s ; ci-linux non jouée [M] (document d'exécution §9.4, §9.5) | nu du tympan à 2⁻²³ rouge sur 6 cas seulement (prédit 5 à 10) : facteur porté à 2⁻²⁰ ; un rouge de neutralisation non prédit (compte des clés de blocs) | 1 |
| T6 (revue) | N1a et N9 verts sous les prédicats liés au motif P3, rouges quand le texte muté ne fait que déplacer des sommets ; exposants intermédiaires de la grille mesurés. Prédictions détaillées, écrites avant le premier build (U-18) : document d'exécution §10.1, §10.2 | mutations, instruments, builds neutralisés | MSVC : N1a, N9 10 / 10 sous les nouveaux prédicats, 0 sous ND (1) ; N1a vert sous NE (NK littéral), comme prédit ; grille mesurée : métopes 1, 1, 4, 7, 9, 10, 10 ; tympan 6, 8, 10 (2⁻²³ à 2⁻²¹) ; facteurs portés à 2⁻¹⁸ et 2⁻²¹, rouges un pas plus bas (NF) [M] (document d'exécution §10.5, §10.6) | aucun | — |
| T7 | 50 sur 50 ; parties égales aux comptes de T0. Prédictions détaillées, écrites avant le premier build (U-18) : document d'exécution §10.1 | parité complète | MSVC : 140 / 140 sur le maillage entier au premier build (50 / 50 sur M), parties = T0 ; colonne de porche retirée 10 / 10 (filtre de bibliothèque, C-105 c) ; 157 / 157 ; TU complet 3 801 tests, 0 échec ; suite 29,5 s ; ci-linux non jouée [M] (document d'exécution §10.5) | linteau distribué 10 / 70 sous la fourchette 15-50 ; NC : spécificité de la cella verte, prédite rouge (§10.6) | — |
| T7 (revue) | Bases des tests de spécificité vertes, celle du seuil rouge seule sous NC ; contiguïté de la référence rouge sous l'ancien `ReferenceOf` ; piste 1 : − 0,8 à − 1,5 s. Prédictions détaillées, écrites avant le premier build (U-19) : document d'exécution §11.1 | tests ; builds NG, NH ; temps | MSVC : bases 0 ; NG : seuil rouge par sa base (10), métopes et tympan verts ; NH : contiguïté rouge ; piste 1 net ≈ − 0,5 s [M] (document d'exécution §11.4) | piste 1 sous la fourchette | 4 |
| T8 | Suite de parité en moins de 10 s (Release) | temps de `ctest` | MSVC, temps gtest, médianes de 3 : parité des 140 cas 14,7 à 16,0 s ; reste de la suite (U-19 a, C-110) 5,1 s [M] | parité au-dessus de 10 s ; le critère est reporté sur le reste de la suite (U-19), tenu | 6 (majorant de 100 ms par temple : une construction et une dérivation complètes coûtent environ 100 ms à elles deux, 140 fois) |
| T8 | Sensibilité à 1 ulp `double` : moins de 50 cas rouges sur 50 [E] | mesure | 40 sur 50 (`let metope × (1 + 2⁻⁵²)`) ; les 10 verts sont les cas `module = 0.37` [M] | aucun pour le plan ; la fourchette détaillée 0 à 10 (§11.1) est fausse | 1 |
| T8 | P5 sur R (17 cas) sur les deux voies ; N8 rouge ; P4 sur 3 cas ; cella refusée par son constructeur (C-107). Prédictions détaillées : document d'exécution §11.1 | tests ; script de la CLI ; builds B1, NI | MSVC : 17 / 17 ; N8 « accepte », rouge sous NI ; P4 3 / 3 égaux à l'octet ; B1 : 3 rouges prévus ; 157 / 157 ; 140 / 140 ; ci-linux et `ci-linux-clang-fma` non joués [M] | aucun | — |
| T8 (revue) | CLI 13 / 13 verts sur arguments et chemins Unicode, 12 rouges sur le binaire d'avant ; NA et NR rouges sur leurs seuls contrôles ; P4 inchangée ; mémoire après la suite longue ≤ 100 Mio ; 157 / 157 ; 140 / 140 ; `TU` 3 805 sans échec. Prédictions détaillées, écrites avant le premier build (U-20) : document d'exécution §11.9.1 | script de la CLI ; builds NA, NR ; `mem_probe.py` ; `cmp` ; `TU.exe` | MSVC : 13 / 13, avant 12 rouges (dont `sortie_Ω.glb` écrit sous `sortie_O.glb`, code 0) ; NA, NR conformes ; P4 empreintes inchangées ; 157 / 157 ; suites ciblées 54 / 54. Suite longue, parité, mémoire après et `TU` complet **non mesurés** (mémoire système) [M] (document d'exécution §11.9.3) | non mesuré : R8-b (partie longue), R8-f, R8-i | 3 |
| T9 | Table MSVC figée, rouge sur une empreinte altérée ; sans relevé ci-linux, rien n'est retiré ; empreintes MSVC des 3 GLB d'opus inchangées ; suite ci-linux verte (U-1). Prédictions détaillées, écrites avant le premier build (U-21) : document d'exécution §12.1 | test des empreintes sous MSVC ; sha256 avant/après sous MSVC ; statut ci-linux rapporté par l'utilisateur | MSVC : table des 50 cas figée, verte ; rouge sur chaque empreinte altérée (NT) et sur la grammaire altérée (NG1, NG2) ; 13 nouveaux tests vus rouges puis verts ; rien n'est retiré, retrait préparé (§12.4) ; aucun code du monument touché, GLB d'opus inchangés par construction ; 157 / 157 ; 140 / 140 ; `TU` 3 818, 0 échec ; suite figée 8,0 à 8,5 s [M]. ci-linux **non joué** | suite figée au-dessus de la fourchette prédite (4 à 8 s) ; ci-linux non mesuré | 1 (hachage non compté) ; 3 (U-1) |
| T9 (revue) | 140 documents figés égaux à l'octet au relevé d'avant (3,43 Mo mesurés au relevé, au lieu des 4,2 Mo estimés par la décision) ; script de la CLI 13 / 13, code 0, sortie redirigée vers un fichier et par un tube ; table de 70 lignes (M et bornes du module) régénérée sur un binaire à parité 140 / 140 ; suite figée 10 à 13 s ; chaque nouveau contrôle rouge puis vert ; 157 / 157 ; `TU` complet sans échec. Prédictions détaillées, écrites avant le premier build (U-22) : document d'exécution §12.8.1 | `cmp`, `TU.exe`, script de la CLI ; builds de preuve B1, NP, NG, ND | MSVC : 140 / 140 documents figés, 3 427 802 octets ; script 13 / 13, code 0, fichier et tube ; table de 70 lignes sur un binaire à parité 140 / 140 ; nouveaux contrôles vus rouges (B1, NP, NG, ND, sonde `cl`) puis verts ; suite figée 11,1 à 11,4 s, courte 5,13 s ; 157 / 157 ; `TU` 3 821, 0 échec [M] (document d'exécution §12.8). ci-linux **non joué** | test du commentaire aussi rouge sous B1 (référence = ancienne table) ; estimation de taille de la décision haute de 23 % | 1 ; 1 |
| T9 (retrait) | Retrait du txt (R1 à R8) : 3 828 tests listés (3 861 avant), 0 échec ; mutations rebasées aux mêmes comptes de rouges ; F-data sur les documents figés et comparaisons en mémoire sur le document adapté vertes ; table figée inchangée et verte ; 140 documents figés inchangés ; GLB d'opus et de `grammar` inchangés ; script de la CLI 9 / 9. Prédictions détaillées, écrites avant le premier build (U-23) : document d'exécution §12.9.1, §12.9.2 | `--gtest_list_tests`, `TU.exe`, sha256, script de la CLI ; builds de preuve NB, NR, ND1, ND2, NS | MSVC : 3 828 listés, 37 désactivés ; `TU` 3 791 exécutés, 0 échec, 12 sautés, 455 s ; mêmes rouges ; table, 140 documents, 8 GLB inchangés ; script 9 / 9 ; NB, NR, ND1, ND2, NS rouges [M] (document d'exécution §12.9.4). ci-linux **non joué** sur ce retrait | RT-k : suite courte 6,52 s au lieu de 3 à 6 s, longue 15,4 s au lieu de 9 à 15 s ; NB et NR : rouges en plus des prévus, cohérents | 2 ; 1 |

La colonne Cause utilise la liste fermée 1-7 de la discipline de conception.

## 11. Risques et réserves

| Réf. | Réserve | Sens du biais | Levée |
|---|---|---|---|
| R-FMA | GCC peut contracter produit et addition dans `ContractedRowAxis`, ce qui peut déplacer l'axe d'angle d'un ulp double et modifier le float final [H]. Si l'écart apparaît, l'axe d'angle passe en B-1 (terminal qui réutilise `PlaceColumns`/`ContractedRowAxis`). Toute modification de `ContractedRowAxis` est exclue (U-1 : aucune référence GLB Linux ne sera relevée). | Effort minoré si d'autres placements passent en B-2 | T4, tests de parité en mémoire sous `ctest --preset ci-linux`, statut rapporté par l'utilisateur |
| R-JSON | L'aller-retour `double` → JSON → `double` est supposé exact. La voie `.grammar` peut contourner JSON et donc différer sur validations ou défauts. | Risque de parité majoré si les frontières ne sont pas comparées | T0 |
| R-KC | L'extraction de `krepisCourse` hors de `BuildKrepisMesh` change l'ordre des sommets | effort majoré d'environ 0,5 j | T3, sha256 des GLB d'opus |
| R-M01 | Une primitive refuse `module = 0.1` ou `3` sur certains `colonnes` (taille minimale d'une gutta, borne `float`) | compte de M **majoré** ; ces cas passent dans R | T0 (comptes sur la chaîne txt) |
| R-CTX | Le contexte de dérivation (section unique, mesures) crée une dépendance d'ordre entre terminaux. Un fronton dérivé avant l'entablement échouerait à l'exécution, pas au chargement | erreur détectée, pas silencieuse | T6, cas N1 : le message doit citer la ligne. Mesuré en T6 (N1b, C-97) : refus `ancre-absente`, sujet `en`, ligne de la lecture |
| R-CH | **Charge.** L'opération la plus fréquente est l'ajout d'un sommet par `Append`, une translation et un arrondi : O(V) au total, comme aujourd'hui. Le maillage de colonne est construit une fois par sorte, puis ajouté 6c − 2 fois. L'arbre de dérivation compte O(c) nœuds ; la recherche d'une ancre se fait dans une table de quelques entrées | négligeable devant la construction des pièces | T8, temps mesuré |
| R-EF | T1 et T2 sont le premier client d'un noyau ; l'effort est souvent sous-estimé | effort **minoré** ; la borne haute couvre environ +60 % | fin de T2 : réestimer T3-T9 |

## 12. Conventions à inscrire au registre et dettes prévues

**Conventions** (registre de `temple_grammar_implementation.md` §2, U-3 ; inscrites en T0, le texte
qui fait foi est celui du registre) :

- **C-1. Portée de D-G5 et D-G11.** D-G5 (gardes structurées en JSON, sans expression) et D-G11 (la
  grammaire n'exprime jamais une cote calculée), `../../../plan_implementation_orders.md:119, 125`, régissent
  la grammaire de colonne `grammar/v2`. La famille `.grammar` admet des expressions textuelles et
  des cotes calculées. La grammaire txt du temple contredisait déjà les deux décisions sans que
  l'écart soit consigné nulle part : il l'est désormais. Ce qui reste de D-G11 : une cote qui
  dépend d'un arrondi de producteur se lit par une ancre (C-4), elle ne se recalcule pas.
- **C-2. Parité** : P1-P3 sont comparés à l'octet, P4 compare les GLB à l'octet et P5 compare les catégories d'erreur ainsi que le paramètre ou la clé identifiés, selon les règles du §4.
- **C-3. Ordre d'émission** = ordre de dérivation (DT-2).
- **C-4. Ancres** : valeur rendue par le terminal, avec l'arrondi du producteur (DT-4).
- **C-5. Arguments des terminaux savants** = clés du schéma `monument/v25` (DT-3).
- **C-6. Mutation de cote dans un cas négatif** : 1 ulp `float` relatif, jamais 1 ulp `double`
  (§9).
- **C-7. Empreintes figées** après T9 : table MSVC seule (décision du 2026-12-12 sur PO-1) ; une table ci-linux seulement si l'utilisateur fournit un relevé.
- **C-10. Frontière `Monument*Settings`** : pas de comparateur ; son égalité découle de celle de `MonumentData` au bit, P1-P3 la contrôlent en aval (décision du 2026-12-12 sur PO-3).

**Dettes prévues** (`../../../debt_cgarchi.md` §9, inscrites en T0 avec le lot qui les crée ; le plan
étant arrêté, toutes les lignes y sont, chacune avec son état) :

- **Dt-1** (T3). Les adaptateurs sont couplés à `MonumentData` et à `Monument*Settings` (DT-3). On la
  lève en passant aux champs des `*Settings` quand un deuxième client de la bibliothèque apparaît.
- **Dt-2** (T5). Le rythme de la frise et celui des porches restent en B-1 : la grammaire ne porte
  pas le rythme des triglyphes. Le ditriglyphe demande soit une évolution de `LayoutGreekFrieze`,
  soit une frise en B-2.
- **Dt-3** (T0). L'écart D-G5 / D-G11 n'a pas été consigné depuis la création du txt (premier commit
  `3442ad1` du 2026-12-11 [M, `git log --diff-filter=A`] ; une existence antérieure hors index n'est pas
  mesurable) jusqu'au 2026-12-12. C'est une dette documentaire, levée en T0 par C-1.
- **Dt-4** (T1). `file(GLOB)` de `src/cgarchi/CMakeLists.txt:11-12` (dette existante,
  `../../../debt_cgarchi.md:445`) capte les nouveaux `shape_grammar_*` sans édition du CMake. La dette est
  aggravée, non créée.
- **Dt-5** (T1-T9, et au-delà sans relevé ci-linux). Deux interprètes coexistent. Levée en T9 seulement si l'utilisateur accorde le retrait et fournit un relevé ci-linux ; sinon le txt reste la référence de Linux et la dette demeure.
- **Dt-6** (T4, seulement si R-FMA diverge sous ci-linux). L'axe d'angle passe alors en B-1 : la
  grammaire ne porte plus le calcul de l'axe d'angle, seulement son placement. La modification de
  `ContractedRowAxis` qui lèverait cette dette est exclue (U-1).
- **Dt-7** (T9, seulement après le retrait du txt, donc après un relevé ci-linux). Après le retrait du txt, la référence n'est plus une construction indépendante mais
  des empreintes figées : un changement voulu d'une primitive B-1 impose de les régénérer.

## 13. Questions bloquantes : réponses du 2026-12-12 (U-4)

Les réponses sont celles rédigées par l'utilisateur ; QB-1 porte la conséquence de U-1.

| Réf. | Question | Réponse | Bloque |
|---|---|---|---|
| QB-1 | Si la parité du placement rougit sous ci-linux, peut-on modifier `ContractedRowAxis` ? | **Non** (U-1, U-4) : modification exclue, faute de références GLB Linux ; axe d'angle en B-1 (Dt-6) | T4, si le cas se présente |
| QB-2 | Les arguments des terminaux portent-ils les clés `monument/v25` ou les champs des structures `*Settings` ? | Clés `monument/v25`, sous réserve du contrôle explicite des conversions et erreurs décrit en §4 | T3 |
| QB-3 | Une frise et des porches en B-1 suffisent-ils à « la grammaire porte la construction » ? | Oui pour la parité visée ; documenter que les rythmes restent délégués et reconsidérer B-2 lors du support du ditriglyphe | T5 |

## 14. Ce qui n'a pas été examiné

- Le contenu exact de `LayoutGreekFrieze`, `LayoutGreekOrnaments`, `LayoutGreekCella` et
  `BuildGreekPedimentPieceMeshes`. Ils restent en B-1 : leur contenu n'entre pas dans la parité, il
  pèse seulement sur Dt-2.
- Le comportement de GCC sur l'`Evaluator` (contraction après inlining). Il est sans effet sur la
  parité, puisque les deux voies l'utilisent.
- Le nombre exact de triglyphes, de regulae, de mutules et de pièces de la cella par cas : il sera
  compté en T0.
- Les tests de `tu_cgarchi_temple_grammar.cpp` qui n'auraient pas d'équivalent après T9 : ils seront
  inventoriés en T8.
- L'exposition maker et MCP (Q7), hors périmètre.
