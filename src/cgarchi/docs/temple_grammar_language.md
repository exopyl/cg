# Spécification du langage `.grammar` (version 2)

Statut : **approuvée par l'utilisateur le 2026-12-12**, choix O-1 à O-9 (§12) compris (décision
U-5 de `temple_grammar_plan.md`, prise en application de U-2). Rédigée en T0. T1 implémente le texte
approuvé, et tout écart découvert en T1 revient ici avant le code. Les choix faits sans appui dans le
plan ou dans le code sont repérés **[O-n]** et listés au §12 : ce sont les points à relire en priorité.

**Amendements approuvés par l'utilisateur le 2026-12-12**, à la revue de T1 (décision U-6 du plan) :
marque d'ordre UTF-8 en tête de texte ignorée (§2, m-4) ; profondeurs bornées et refusées au
chargement en `limite` (§7, §9, §11, I-1). Ils sont repérés **[A-1]** et **[A-2]** dans le texte. La
borne de [A-2], d'abord 256, est **64** depuis la décision U-7 du 2026-12-12 (point PO-11 du document
d'exécution, option b : marge de pile).

**Amendement approuvé par l'utilisateur le 2026-12-13**, à la livraison de T2 (décision U-8 du plan) :
profondeur d'évaluation des fonctions `let` bornée à 64 au chargement, en `limite` (§7, §9). Il est
repéré **[A-3]** dans le texte.

**Amendements approuvés par l'utilisateur le 2026-12-13**, à la revue de T2 (décision U-9 du plan) :
translation composée non finie et sommet hors de la plage `float` refusés en `evaluation` avant la
conversion (§8.1, §8.2, §9), repéré **[A-4]** ; au plus 10⁷ développements par dérivation, `limite`
au-delà (§7, §9), repéré **[A-5]**.

**Amendements approuvés par l'utilisateur le 2026-12-13** (décision U-10 du plan) : chaque appel de
fonction `let` évalué compte dans le travail borné, à la dérivation comme à l'instanciation (§6, §7,
§9), repéré **[A-6]**, la forme du budget d'instanciation étant le choix **[O-10]** (§12) ; bornes de
boucle `for` et d'élément `each` de liste de valeur absolue au plus 2⁵³, `evaluation` au-delà, txt
compris (§5, §9), repéré **[A-7]** : c'est la règle de la décision U-9, déjà en vigueur dans le code.

**Amendements approuvés par l'utilisateur le 2026-12-13** (décision U-11 du plan, étude
`temple_grammar_t3_context.md`, piste C) : objets de bibliothèque typés, immuables, liés par ancre et
passés en arguments positionnels de terminaux (§3, §4, §5, §8.3, §9, exemple E14), repéré **[A-8]** ;
formes admises de chaque clé nommée déclarées par la bibliothèque, forme non admise refusée en
`type` au chargement (§5, §9), repéré **[A-9]**. Le choix **[O-10]** est approuvé le même jour.

**Précision du 2026-12-13** (décision U-13 du plan, lot T4) : le choix **[O-6]** (§11, §12) est
précisé. L'adaptateur du péristyle pose le drapeau `controls` **sans** les axes ; les axes des
colonnes sont calculés par la grammaire (`let` et boucles) et placent les colonnes ; l'axe d'angle est
lu dans les champs d'ancre du constructeur `temple.peristyle`, calculés par la disposition existante
(B-1, réserve R-FMA et QB-1 du plan). Aucune règle du langage ne change.

**Amendement approuvé par l'utilisateur le 2026-12-16** (décision QC-2 de
`column_grammar_feasibility.md`, §9) : contexte de dérivation opaque, donné par l'hôte, transmis à
chaque terminal, entrée et sortie des bibliothèques (§1, §8.5), repéré **[A-10]**. Deuxième client :
la grammaire de colonne `colonne-cinq-ordres/v2` (bibliothèque `colonne`). Le texte d'une grammaire
ne change pas : aucun mot, aucune construction, aucune catégorie d'erreur n'est ajouté.

Portée : le langage unique de la famille `.grammar` (Q3), dont le premier client est le temple
dorique (`grammar_doric_temple.grammar`, en-tête `grammar doric-temple/v2`). La spécification ne
couvre que ce dont le temple a besoin (règle F-6 du plan) : ni `emit`/`reduce`, ni sorte `Region`,
ni rotation, ni groupe C_n/D_n, ni `repeat` par longueur.

Termes : *chargement* (lecture et vérification statique du texte), *instanciation* (lecture des
valeurs de paramètres, évaluation des `let` et des `require`), *dérivation* (développement depuis
l'axiome et émission des pièces).

---

## 1. Modèle d'exécution

1. **Chargement.** Lexique (§2), syntaxe (§3), résolution de **tous** les noms (§4), vérification des
   genres et des unités (§5), graphe d'appel (§7). Toute faute arrête le chargement à la première
   rencontrée dans l'ordre du texte. Une grammaire chargée est immuable.
2. **Instanciation**, pour un jeu de valeurs données en texte (comme `TempleGrammarParameters`) :
   paramètres, puis `let` et `require` dans l'ordre du fichier (§6).
3. **Dérivation** depuis l'axiome, en profondeur d'abord, de gauche à droite (§7). Les terminaux
   s'exécutent au moment où la dérivation les atteint et émettent leurs pièces dans un puits (§8).
   L'hôte peut donner un contexte, que chaque terminal reçoit (§8.5). **[A-10]**

La dérivation est déterministe : ni aléa, ni graine (Q13), ni dépendance à l'ordre d'un conteneur non
ordonné.

## 2. Lexique

- Texte UTF-8 ; identifiants en ASCII. Une fin de ligne est LF ou CR LF ; la fin du texte vaut une
  fin de ligne.
- Une marque d'ordre UTF-8 (octets `EF BB BF`) **en tête du texte** est ignorée ; les colonnes de la
  ligne 1 se comptent après elle. Ailleurs, elle est un caractère inattendu (`lexique`). **[A-1]**
- `#` hors d'une chaîne ouvre un commentaire jusqu'à la fin de la ligne.
- Blancs : espace et tabulation. La fin de ligne est un jeton `NL`, **sauf** entre `(` et `)` et
  entre `[` et `]`, où elle est ignorée (continuation). Entre `{` et `}`, elle sépare les lignes.
- Chaque jeton porte sa ligne et sa colonne (comptées depuis 1).
- Analyse par la plus longue correspondance : `-->` avant `->` avant `-` ; `..` avant `.`.

```ebnf
lettre      = "A" | ... | "Z" | "a" | ... | "z" | "_" ;
chiffre     = "0" | ... | "9" ;
IDENT       = lettre , { lettre | chiffre } ;
QNOM        = IDENT , "." , IDENT ;                       (* sans blanc autour du point *)
NOMBRE      = chiffres , [ "." , chiffres ] , [ exposant ]
            | "." , chiffres , [ exposant ] ;
chiffres    = chiffre , { chiffre } ;
exposant    = ( "e" | "E" ) , [ "+" | "-" ] , chiffres ;  (* pris seulement si un chiffre suit *)
CHAINE      = '"' , { caractère hors '"' et fin de ligne | '\"' } , '"' ;
ID-GRAMMAIRE = suite de caractères non blancs, jusqu'à la fin de la ligne ;   (* après "grammar" seulement *)
```

- Un `.` n'est décimal que suivi d'un chiffre : `4..12` est `4`, `..`, `12` (règle du txt).
- La valeur d'un `NOMBRE` est `strtod` de son lexème (arrondi correct), comme dans le txt.
- Mots réservés : `grammar uses source param enum int real require let axiom for each in if then
  else and or not num str frame`. Noms réservés des fonctions : `min max floor round sqrt`.
- Mots contextuels, réservés seulement à leur place : `manquant serie kinds polygone u h convention`
  (forme d'un argument, §3) et les unités `m 1 ratio deg` (après une forme d'argument ou un domaine
  de paramètre).

## 3. Syntaxe

Notation EBNF (ISO 14977 : `,` concaténation, `|` alternative, `[ ]` option, `{ }` répétition).

```ebnf
(* --- Fichier --- *)
fichier        = { NL } , entete , { ligne } ;
entete         = "grammar" , ID-GRAMMAIRE , NL , { NL } , uses , { uses | NL } ;
uses           = "uses" , IDENT , NL ;
ligne          = [ source | param | require | let | axiome | regle ] , NL ;

source         = "source" , IDENT , CHAINE ;
param          = "param" , IDENT , domaine , [ unite ] , "=" , defaut , [ CHAINE ] ;
domaine        = "enum" , "{" , IDENT , { "," , IDENT } , "}"
               | "int" , nombre-signe , ".." , nombre-signe
               | "real" , nombre-signe , ".." , nombre-signe ;
nombre-signe   = [ "-" ] , NOMBRE ;
defaut         = IDENT | nombre-signe ;
require        = "require" , expr , ":" , IDENT , [ CHAINE ] ;
let            = "let" , IDENT , [ "(" , IDENT , { "," , IDENT } , ")" ] , "=" , expr ;
axiome         = "axiom" , IDENT ;

(* --- Règles --- *)
regle          = IDENT , [ "(" , formel , { "," , formel } , ")" ] , [ ":" , expr ] , "-->" , corps ;
formel         = IDENT , ":" , genre ;
genre          = "num" | "str" | "frame" ;
corps          = sequence | bloc ;
bloc           = "{" , NL , { [ sequence ] , NL } , "}" ;
sequence       = etape , { etape } ;
etape          = appel | pour | chaque ;
pour           = "for" , IDENT , "in" , expr , ".." , expr , ":" , ( appel | bloc ) ;
chaque         = "each" , IDENT , "in" , QNOM , "(" , [ exprs ] , ")" , ":" , ( appel | bloc ) ;
appel          = appel-symbole | appel-terminal ;
appel-symbole  = IDENT , [ "(" , [ exprs ] , ")" ] , [ placement ] ;
appel-terminal = QNOM , [ "(" , [ exprs ] , ")" ] , [ arguments ] , [ placement ] , [ "->" , IDENT ] ;
placement      = "@" , ( "(" , expr , "," , expr , "," , expr , ")" | IDENT ) ;

(* --- Arguments nommés d'un terminal (DT-3 : clés monument/v25) --- *)
arguments      = "{" , NL , { [ argument ] , NL } , "}" ;
argument       = IDENT , "=" , forme , unite , [ "convention" ] , [ "@" , IDENT , { "," , IDENT } ] ;
forme          = expr
               | "manquant"
               | "serie" , liste , "kinds" , "[" , CHAINE , { "," , CHAINE } , "]"
               | "polygone" , "u" , liste , "h" , liste ;
liste          = "[" , [ element , { "," , element } ] , "]" ;
element        = expr | "each" , IDENT , "in" , expr , ".." , expr , ":" , expr ;
unite          = "m" | "1" | "ratio" | "deg" ;

(* --- Expressions : celles du txt (DT-1), plus fonctions let et champs d'ancre --- *)
expr           = "if" , expr , "then" , expr , "else" , expr | ou ;
ou             = et , { "or" , et } ;
et             = non , { "and" , non } ;
non            = "not" , non | comparaison ;
comparaison    = additif , [ ( "==" | "!=" | "<" | "<=" | ">" | ">=" ) , additif ] ;
additif        = multiplicatif , { ( "+" | "-" ) , multiplicatif } ;
multiplicatif  = unaire , { ( "*" | "/" | "%" ) , unaire } ;
unaire         = "-" , unaire | primaire ;
primaire       = NOMBRE | CHAINE | "(" , expr , ")" | IDENT , [ "(" , exprs , ")" ] | QNOM ;
exprs          = expr , { "," , expr } ;
```

Règles de lecture qui lèvent les ambiguïtés de cette grammaire :

- **Sujet d'une boucle.** Le corps d'un `for` ou d'un `each` est **un** appel ou **un** bloc. Dans
  `A --> for k in 0 .. 1 : B C`, `C` n'est pas dans la boucle : la dérivation donne `B(0) B(1) C`
  (exemple E13). Pour répéter une suite, l'écrire en bloc ou en symbole.
- **Comparaison non associative.** `a < b < c` est refusé (`syntaxe`), comme dans le txt.
- **`if` en tête.** `if` n'ouvre qu'une expression complète : `2 * if c then a else b` est refusé,
  `2 * (if c then a else b)` est admis (règle du txt).
- **`@` a deux sens selon la place.** Dans une ligne d'argument, après l'unité, il cite des sources ;
  après un appel, il place. Aucune position n'admet les deux.
- **Accolade.** `{` juste après `-->` ouvre un bloc d'étapes ; `{` juste après un appel de terminal
  ouvre son bloc d'arguments. Une accolade est toujours suivie de `NL`.
- **`QNOM`.** `x.y` est un terminal si `x` est une bibliothèque déclarée par `uses`, un champ d'ancre
  sinon (§8.3). Une ancre ne peut pas porter le nom d'une bibliothèque (`nom-duplique`).
- **Objet.** Un `IDENT` nu qui nomme une ancre désigne l'**objet** de cette ancre (§8.3). La syntaxe
  ne change pas : l'objet s'écrit comme une expression réduite à ce nom, et seule la position
  d'argument positionnel de terminal l'admet (§5). **[A-8]**

## 4. Noms : espaces, portée, masquage, résolution

**Espaces de noms**, disjoints entre eux :

| Espace | Contenu | Déclaré par |
|---|---|---|
| valeurs globales | paramètres, `let` (fonctions comprises) | `param`, `let` |
| symboles | règles, avec leurs alternatives | une ou plusieurs `regle` du même nom |
| bibliothèques | `temple`, `boites`… | `uses` |
| ancres | enregistrements d'ancres | `-> nom` (§8.3) |
| sources | identifiants de provenance | `source` |

**Portée.**

- Valeurs globales : tout le fichier, avec une restriction pour les déclarations de tête : un `let`
  et un `require` ne voient que les paramètres et les `let` **écrits avant eux** dans le fichier (règle
  du txt, appliquée au chargement au lieu de l'évaluation). Les règles voient toutes les valeurs
  globales, où qu'elles soient écrites.
- Paramètres formels d'une règle : son garde et son corps.
- Variable d'un `for`, d'un `each` ou d'un élément `each` de liste : le corps de la boucle seulement.
- Paramètres d'une fonction `let` : son expression seulement ; ils sont de genre `num`.
- Ancres : voir §8.3. Un nom d'ancre nu désigne l'objet de l'ancre, hors des `let` et des `require`
  (aucune ancre n'y est liée, C-22). **[A-8]**

**Masquage interdit.** Un nom local (paramètre formel, variable de boucle, paramètre de fonction
`let`) qui égale une valeur globale, une bibliothèque, une ancre ou un nom local déjà visible est
refusé au chargement (`nom-duplique`). Le txt appliquait déjà cette règle à la variable de `each`
(« la variable masquerait un nom »). Une même valeur globale ou une même source déclarée deux fois
est aussi `nom-duplique`.

**Résolution.** Statique, au chargement, sur **tout** le texte, branches jamais prises comprises : une
branche dont le garde est toujours faux est vérifiée (noms, genres, unités, arité) mais aucun de ses
terminaux n'est exécuté. Un nom non résolu est `nom-inconnu`. Les fonctions `min`, `max`, `floor`,
`round`, `sqrt` ont l'arité du txt (2, 2, 1, 1, 1) ; une autre arité est `type`.

## 5. Genres, unités, conversions

**Genres statiques** : `num` (nombre `double`), `str` (chaîne : valeur d'énumération ou littéral),
`frame` (repère, §8). Un booléen est un `num` (vrai si différent de 0), comme dans le txt.

| Construction | Genres admis | Genre rendu |
|---|---|---|
| `NOMBRE` ; paramètre `int` ou `real` | — | `num` |
| `CHAINE` ; paramètre `enum` | — | `str` |
| `+ - * / %`, `-` unaire, `< <= > >=` | `num`, `num` | `num` |
| `==`, `!=` | deux `num` ou deux `str` | `num` (0 ou 1) |
| `and`, `or`, `not` | `num` | `num` (0 ou 1) |
| `if c then a else b` | `c` : `num` ; `a` et `b` de même genre | ce genre |
| `min max floor round sqrt`, fonction `let` | `num` | `num` |
| champ d'ancre `a.f` | — | `num` |
| nom d'ancre nu `a` **[A-8]** | — | `objet T`, `T` le type déclaré par le terminal de ses sites de liaison |
| `let` sans paramètre | celui de son expression | idem |

Un paramètre formel de règle a le genre qu'il déclare (`s: str`) ; chaque site d'appel doit fournir le
même nombre d'arguments, de ces genres (`type` sinon). Un repère (`frame`) ne sert qu'à `@ p`, comme
argument de genre `frame` d'un symbole ou d'un terminal, ou comme variable d'un `each`. **[O-2]**

**Genre objet [A-8].** Un objet est une valeur opaque d'un **type** déclaré par une bibliothèque
(`temple.entablature`), produite par un terminal et liée par `-> a`. Il ne s'emploie qu'en argument
positionnel d'un terminal qui déclare, à cette position, un objet du même type ; ailleurs (opérande
d'expression, garde, valeur d'argument nommé, composante de placement, argument d'un symbole,
`let`) il est `type` au chargement, sujet le nom ou la clé. `objet` n'est pas un genre de paramètre
formel (le mot n'est pas admis après `:`) : une règle lit l'ancre directement, les ancres étant
globales (O-3). Un champ d'ancre `a.f` reste un `num` ; un champ d'ancre de genre objet n'est pas
construit.

**Formes des arguments nommés [A-9].** La bibliothèque déclare, pour chaque clé, les formes admises
parmi expression, `manquant`, `serie`, `polygone`. Une autre forme est `type` au chargement, sujet
la clé, à la position de la clé ; ce contrôle suit celui de la clé inconnue et précède ceux des
genres des valeurs et de l'unité.

**Unités.** Les expressions ne portent aucune unité : l'évaluateur extrait du txt n'en connaît pas
(DT-1, F-1). Une unité n'apparaît qu'à deux places :

- sur la déclaration d'un paramètre `real` (`m` seulement, F-1), à titre documentaire ;
- sur chaque argument nommé d'un terminal, **obligatoire**. La bibliothèque déclare l'unité attendue
  de chaque clé (`m`, `1`, `ratio`, `deg`, celles du document `monument/v25`) ; une autre unité est
  `type` au chargement.

**Conversions.** Aucune conversion implicite : ni `str` ↔ `num`, ni changement d'unité (un angle en
`deg` est transmis en degrés ; la conversion appartient à la bibliothèque). Un argument d'unité `1`
(compte) est arrondi à l'entier le plus proche si son écart à cet entier est au plus 1e-9, refusé
(`evaluation`) au-delà : c'est la règle du txt (`JsonNumber`), reprise telle quelle pour que la parité
des comptes soit acquise. Les bornes d'un `for` et d'un `each` de liste doivent valoir un entier
exactement (`floor(x) == x`), `evaluation` sinon (règle du txt).

**Bornes au plus 2⁵³.** Une borne de `for` ou d'élément `each` de liste de valeur absolue
strictement supérieure à 2⁵³ = 9 007 199 254 740 992 est `evaluation` ; 2⁵³ et −2⁵³ sont admis.
Tout entier de [−2⁵³, 2⁵³] est un `double` exact : le nombre de valeurs se compte sans arrondi, et la
variable prend chaque entier de `a` à `b` exactement. Ordre des contrôles : bornes entières (les
deux), puis bornes dans [−2⁵³, 2⁵³] (la première, puis la seconde), puis nombre de valeurs (`for` :
`limite` au-delà de 100 000 itérations, §7 ; élément de liste : `evaluation` au-delà de 100 001
valeurs, règle du txt). Position : la borne fautive pour un `for`, le mot `each` pour un élément de
liste. La règle vaut pour le txt, dont l'évaluateur des listes est partagé : la faute y est une
`TempleGrammarError`, de motif « each : borne hors de [-2^53, 2^53] ». **[A-7]**

## 6. Paramètres, `let`, `require`, gardes : moment d'évaluation

**Valeurs de paramètres** (texte, comme `TempleGrammarParameters`). Dans cet ordre, la première faute
arrête :

1. Chaque nom donné inconnu, dans l'ordre lexicographique des noms donnés : `parametre-inconnu`,
   sujet le nom.
2. Chaque paramètre déclaré, dans l'ordre du fichier ; absent, il prend son défaut :
   - `int` : signe facultatif puis chiffres seulement, puis `strtod`, fini ; sinon `parametre-type` ;
   - `real` : `strtod` sur tout le texte, sans `errno`, fini ; sinon `parametre-type` (`nan` et `inf`
     compris) ;
   - `enum` : égalité exacte à une valeur ; sinon `parametre-domaine` ;
   - `int`, `real` : borne basse ≤ v ≤ borne haute, bornes comprises ; sinon `parametre-domaine`.

   Ce sont les fonctions du txt (`ParseInteger`, `ParseReal`, `ParameterValue`), extraites en T1 et
   non réécrites : la parité P5 des fautes de paramètre est acquise par construction.
3. Les `let` et les `require` de tête, **dans l'ordre du fichier** : un `let` est évalué une fois ; un
   `require` faux est `contrainte`, de sujet le paramètre cité après `:`. Une faute d'évaluation
   (division par zéro, résultat non fini…) est `evaluation`.

Le défaut d'un paramètre est vérifié au chargement contre son domaine (`declaration`).

**Gardes.** Évalué au moment où la dérivation développe le symbole, après l'évaluation des arguments
de l'appel (de gauche à droite, dans la portée de l'appelant) et leur liaison aux paramètres
formels. L'alternative choisie est la **première dans l'ordre du fichier** dont le garde est vrai
(absence de garde : vrai). Si aucune ne l'est, l'appel ne produit rien, sans erreur (règle du txt).
Un garde peut lire un champ d'ancre : la lecture suit alors §8.3.

**Fonctions `let`.** `let axeX(i) = ...` est évaluée à chaque appel, ses paramètres liés aux
arguments ; elle voit les paramètres et les `let` écrits avant elle. Chaque appel évalué compte
dans le travail borné de sa phase (§7). **[A-6]**

## 7. Dérivation : ordre, récursion, limites

- L'axiome est un symbole sans paramètre formel (`declaration` sinon).
- Un corps s'exécute étape par étape, dans l'ordre du texte. Un appel de symbole développe le symbole
  **avant** l'étape suivante (profondeur d'abord). Un appel de terminal s'exécute immédiatement.
- `for k in a .. b : X` : `a` et `b` évalués une fois, avant la boucle ; `k` prend `a`, `a + 1`, …,
  `b`, bornes comprises ; aucune itération si `b < a`.
- `each p in T(...) : X` : `T` est appelé une fois ; il rend une suite de repères (§8.4), parcourue
  dans l'ordre où la bibliothèque la rend (indice 0 d'abord).
- **Ordre d'émission** (C-3) : l'ordre des exécutions de terminaux ainsi défini, et, pour un terminal
  qui émet plusieurs pièces (B-1), l'ordre que sa bibliothèque documente ; pour le temple, celui de
  `BuildTempleMesh`. C'est le seul ordre : il fixe sommets, faces et parties.
- **Récursion interdite.** Le graphe d'appel (une arête de R vers chaque symbole appelé dans une
  alternative de R, toutes alternatives confondues) doit être sans cycle. Il est parcouru au chargement
  en profondeur depuis l'axiome, sites d'appel dans l'ordre du texte ; la faute est l'appel qui ferme le
  premier cycle trouvé : `recursion`, sujet le symbole appelé, ligne de ce site d'appel. Le txt ne la
  détectait qu'à la dérivation.
- **Limites** (`limite`, à la dérivation) : 100 000 itérations par boucle (borne du `each` du txt) ;
  1 000 000 d'exécutions de terminaux par dérivation ; 2²⁴ faces émises (`kTempleMaxFaces`). La
  profondeur est bornée par l'absence de cycle et par la longueur des chaînes d'appels (ci-dessous).
  **[O-7]**
- **Travail** (`limite`, à la dérivation) : au plus **10⁷ développements** par dérivation. Un
  développement est le développement d'un symbole (l'axiome, puis chaque appel de symbole, que l'une
  de ses gardes soit vraie ou non), une itération d'un `for`, un élément parcouru par un `each`, ou
  une valeur d'une liste d'argument nommé (`serie`, `polygone`). Les exécutions de terminaux gardent
  leur propre limite. **[A-5]**
- **Appels de fonctions `let`** (`limite`) : chaque appel d'une fonction `let` évalué compte une
  unité de travail, au moment où l'évaluation atteint l'appel, avant celle de ses arguments ; un appel
  évalué dans le corps d'une autre fonction compte comme les autres. À la **dérivation**, l'unité est
  un développement du budget ci-dessus (gardes, arguments, placements, bornes de `for`, listes). À
  l'**instanciation**, les appels évalués par les `let` sans paramètre et les `require` se comptent
  dans un budget propre de **10⁷ appels**, qui ne s'impute pas sur celui de la dérivation **[O-10]**.
  Au-delà de l'un ou de l'autre : `limite`, sujet vide, position de l'appel qui dépasse (le nom de la
  fonction), y compris quand cet appel est écrit dans le corps d'une fonction. Ainsi la chaîne
  `let f1(x) = f0(x) + f0(x)`, `let f2(x) = f1(x) + f1(x)`, …, admise par la profondeur d'évaluation
  jusqu'à `f31` (un appel `f31(1)` est à la profondeur 63 et vaut 2³² − 1 appels ; `f32(1)` est
  refusé au chargement), est refusée dès que le budget de sa phase est épuisé. Le txt n'a pas de
  fonction `let` (§11). **[A-6]**
- **Limites au chargement** (`limite`, ligne et colonne de la construction qui dépasse) : **64**
  au plus pour chacune des quatre profondeurs suivantes. **[A-2]** **[A-3]**
  - *Profondeur d'une expression* : nombre de constructions imbriquées sur le plus long chemin de la
    racine à une feuille. Chaque opérateur (binaire, `-` unaire, `not`, `if`), chaque appel, chaque
    paire de parenthèses et chaque élément `each` de liste compte un niveau ; un `NOMBRE`, une
    `CHAINE`, un nom n'en comptent aucun. Ainsi 64 parenthèses imbriquées autour de `1` sont
    admises, 65 refusées ; `1 + 1 + … + 1` est admis jusqu'à 64 opérateurs. Position : la
    construction qui ouvre le 65e niveau (son premier jeton ; pour un opérateur binaire, l'opérateur).
  - *Imbrication des blocs d'étapes* (`{` d'un corps de règle ou de boucle ; un bloc d'arguments ne
    compte pas) : position, l'accolade du 65e bloc.
  - *Chaîne d'appels de symboles* : nombre de symboles d'un chemin du graphe d'appel, symbole de
    départ compris. Le graphe est parcouru comme pour la récursion (depuis l'axiome, puis depuis
    chaque symbole non atteint) ; la faute est le premier site d'appel, dans l'ordre de ce parcours,
    où la chaîne dépasse 64 symboles ; sujet, le symbole appelé.
  - *Profondeur d'évaluation* : profondeur d'expression, fonctions `let` développées ; un appel de
    fonction `let` compte un niveau au-dessus de ses arguments et de son corps. **[A-3]**

  Ces bornes protègent la pile de l'analyse, des vérifications et de la dérivation, qui parcourent
  ces structures récursivement ; aucune grammaire réelle n'en approche (le txt a au plus 2
  parenthèses imbriquées par ligne).

## 8. Repères, placement, puits, ancres, suites

### 8.1 Repères et placement

Un repère est une translation `(x, y, z)` en `double`, avec une marque **identité**. Les axes sont
ceux du monde : la rotation n'est pas construite (F-6).

- Le repère courant de l'axiome est l'identité.
- Un appel sans `@` hérite du repère courant.
- `X @ (a, b, c)` ou `X @ p` donne à `X` le repère `composer(courant, t)`, où `t` est `(a, b, c)` ou
  la translation de `p` :
  - si le repère courant est l'identité, le résultat est `t` **exactement**, sans addition ;
  - sinon, le résultat est `(courant.x + t.x, courant.y + t.y, courant.z + t.z)`, une addition
    `double` par composante, dans cet ordre d'opérandes.

  La première branche n'est pas une optimisation : `+0.0 + (−0.0)` vaut `+0.0`, et l'addition
  effacerait le signe d'une translation nulle négative (axe d'une colonne médiane du flanc obtenu par
  négation), puis celui d'un sommet nul dans le puits. **[O-4]**
- Une translation composée dont une composante n'est pas finie est refusée (`evaluation`, position du
  `@`), avant le développement du symbole ou l'exécution du terminal placé. **[A-4]**
- Un repère n'est jamais marqué identité après une composition, même de translation nulle.
- Les boucles ne changent pas le repère courant.

### 8.2 Puits maillage (DT-6)

Un terminal construit chaque pièce dans son repère local. Le puits ajoute chaque sommet `v` (`float`)
par `float(double(v) + T)`, composante par composante, où `T` est la translation du repère du
terminal ; pour l'identité, `T = (0, 0, 0)` et l'addition **a lieu** : c'est la règle de
`Accumulator::Append` (`classical_temple.cpp`), un seul arrondi `float`. Une pièce dont un sommet donne
`double(v) + T` hors de [−`FLT_MAX`, `FLT_MAX`] (ou NaN) est refusée (`evaluation`, position du
terminal) avant toute conversion et sans rien ajouter : la conversion en `float` d'une valeur hors de
sa plage n'est pas définie. **[A-4]** Les faces sont ajoutées
décalées du nombre de sommets déjà émis ; une face non triangulée est `primitive`. Chaque pièce porte
l'adresse que lui donne son terminal (étiquette opaque pour le noyau).

### 8.3 Ancres (DT-4, C-4)

Un terminal déclare un ensemble fixe de **champs d'ancre** (des `num`). `T(...) -> a` lie
l'enregistrement d'ancres rendu par cette exécution au nom `a`.

- **Valeur** : celle que rend le producteur, avec son arrondi (C-4). Elle n'est jamais recalculée.
- **Visibilité** : globale à la dérivation, à partir du moment où la liaison a lieu, dans l'ordre de
  dérivation. Lire `a.f` avant toute liaison de `a` est `ancre-absente` (à la dérivation, ligne de la
  lecture). Une liaison sous un garde jamais vrai laisse l'ancre absente.
- **Cardinalité** : au plus une liaison effective par dérivation. Au chargement, un site de liaison
  placé dans une boucle, ou dans une règle de **multiplicité** supérieure à 1, est
  `ancre-dupliquee`. La multiplicité vaut 1 pour l'axiome ; celle d'un symbole est la somme, sur ses
  sites d'appel, de la multiplicité de la règle appelante, un site dans une boucle comptant pour
  « plusieurs » (gardes ignorés). À la dérivation, une seconde liaison effective (deux sites
  d'alternatives différentes, toutes deux prises) est aussi `ancre-dupliquee`.
- **Statique** : `a` doit avoir au moins un site de liaison (`nom-inconnu`) ; `f` doit être un champ
  du terminal de **chaque** site qui lie `a` (`nom-inconnu`). **[O-3]**
- **Objet [A-8]** : un terminal peut déclarer un type d'objet ; son exécution rend alors, en plus de
  ses champs, un objet immuable, que `-> a` lie avec eux (sans `->`, l'objet est perdu). Tous les
  sites de liaison de `a` déclarent le même type d'objet, ou aucun (`type` au chargement, sujet
  l'ancre, au site divergent). Le nom nu `a` lu en argument exige un type d'objet sur ses sites
  (`nom-inconnu` sinon) et le type déclaré par le paramètre (`type` sinon) ; lu avant la liaison, il
  est `ancre-absente` (à la dérivation, position du nom). Un objet vit le temps de la dérivation : il
  n'entre ni dans l'étiquette d'une pièce ni dans l'instance.

### 8.4 Suites de repères (DT-5)

Un terminal de suite rend une liste de repères. Chaque élément porte, en plus de sa translation, une
**charge** propre à la bibliothèque (adresse, sorte d'élément : triglyphe courant ou d'angle…) que le
noyau n'inspecte pas ; un terminal de la même bibliothèque qui reçoit l'élément en argument `frame` la
lit. La translation d'un élément est celle que calcule la primitive (B-1), dans le repère du monde.
**[O-5]**

### 8.5 Contexte de dérivation **[A-10]**

Un **contexte** est une valeur opaque (`std::any`) que l'hôte donne à une dérivation, en plus de
l'instance et du puits (`Derive (instance, puits, contexte)`).

- **Transmission.** Chaque exécution de terminal, de pièces ou de suite, reçoit l'adresse du contexte
  (`TerminalCall::context`) : le même objet pour toute la dérivation, jamais nul pendant elle.
- **Opacité.** Le noyau ne lit ni n'écrit le contexte, et aucune règle de la grammaire ne le voit :
  ni nom, ni expression, ni garde. Le texte d'une grammaire et sa dérivation (ordre, pièces, ancres,
  erreurs) ne dépendent du contexte que par ce qu'en font les terminaux.
- **Entrée et sortie.** Une bibliothèque y lit des entrées que les paramètres texte ne portent pas
  (données en mémoire) et y écrit des sorties autres que des pièces (résultat calculé). Le type
  attendu et ses champs sont le contrat de la bibliothèque ; un contexte d'un autre type est une
  faute de l'hôte, que la bibliothèque traite comme une faute de programmation.
- **Faute.** Après une faute de dérivation, le contexte garde ce que les terminaux y ont écrit avant
  elle, comme le puits (§8.2) ; l'hôte ne s'y fie pas.
- **Sans contexte.** `Derive (instance, puits)` dérive avec un contexte vide, propre à l'appel : une
  grammaire dont les terminaux n'en lisent pas (le temple) se dérive à l'identique avec ou sans.
- **Durée.** Le contexte appartient à l'hôte et vit au moins le temps de la dérivation. Un objet
  [A-8] ne s'y range pas : il ne survit pas à la dérivation (§8.3) ; une bibliothèque y copie des
  valeurs. L'adresse reçue par un terminal (`TerminalCall::context`) n'est valide que pendant son
  appel : il ne la conserve pas, ni dans un objet, ni dans l'étiquette d'une pièce, ni dans un état
  de la bibliothèque.

## 9. Erreurs

Toute faute lève une seule exception (`GrammarError`, dérivée de `std::invalid_argument`), portant :

| Champ | Contenu |
|---|---|
| `category` | une des catégories ci-dessous, identifiant stable |
| `subject` | le nom désigné (paramètre, clé, symbole, ancre, terminal), vide s'il n'y en a pas |
| `source` | le nom du document donné au chargement (chemin, ou `embedded:...`) |
| `line`, `column` | position du premier jeton de la construction fautive ; pour une faute de paramètre, la ligne de sa déclaration **[O-8]** |
| `what()` | `"<source>, l. <ligne> : <motif>"` |

Le chargement et l'instanciation s'arrêtent à la première faute (pas de liste de fautes).

| Catégorie | Phase | Sujet | Cas |
|---|---|---|---|
| `lexique` | chargement | — | caractère inattendu, chaîne non fermée |
| `syntaxe` | chargement | — | jeton attendu, texte en trop, accolade non fermée, comparaison chaînée |
| `en-tete` | chargement | — | `grammar` absent, répété ou d'identifiant inconnu ; aucun `uses` ; bibliothèque inconnue |
| `nom-inconnu` | chargement | le nom | valeur, symbole, terminal, ancre, champ d'ancre ou source non déclarés ; `let` ou `require` qui lit un nom écrit après lui |
| `nom-duplique` | chargement | le nom | déclaration répétée, masquage, argument nommé répété |
| `type` | chargement | le nom ou la clé | genres incompatibles, arité, argument requis absent ou inconnu de la bibliothèque, unité d'argument autre que l'unité attendue ; objet hors d'un argument positionnel de terminal, objet d'un autre type que celui déclaré, sites de liaison de types d'objet différents **[A-8]** ; forme d'argument nommé non admise **[A-9]** |
| `declaration` | chargement | le paramètre ou le symbole | énumération vide, bornes inversées, défaut hors domaine, axiome sans règle ou à paramètres |
| `recursion` | chargement | le symbole | cycle du graphe d'appel |
| `ancre-dupliquee` | chargement, dérivation | l'ancre | §8.3 |
| `parametre-inconnu` | instanciation | le paramètre | nom donné non déclaré |
| `parametre-type` | instanciation | le paramètre | entier attendu, nombre attendu (non fini compris) |
| `parametre-domaine` | instanciation | le paramètre | hors bornes, hors énumération |
| `contrainte` | instanciation | le paramètre cité | `require` faux |
| `evaluation` | instanciation, dérivation | — | division par zéro, résultat non fini, `sqrt` d'un négatif, borne de boucle non entière, compte non entier ; translation composée non finie, sommet hors de la plage `float` **[A-4]** ; borne de boucle de valeur absolue au-delà de 2⁵³ (§5) **[A-7]** |
| `ancre-absente` | dérivation | l'ancre | lecture d'un champ ou d'un objet avant liaison **[A-8]** |
| `limite` | chargement **[A-2]**, instanciation **[A-6]**, dérivation | — au chargement, sauf la chaîne d'appels (le symbole appelé) | chargement : profondeur d'expression, imbrication de blocs, chaîne d'appels de symboles, profondeur d'évaluation **[A-3]** au-delà de 64 (§7) ; instanciation : appels de fonctions `let` **[A-6]** ; dérivation : itérations, exécutions de terminaux, faces, développements **[A-5]**, appels de fonctions `let` compris **[A-6]** |
| `primitive` | dérivation | le terminal | refus d'une primitive (`std::invalid_argument` de cgarchi) ; motif d'origine conservé |

**P5** compare la catégorie et le sujet pour les quatre catégories d'instanciation
(`parametre-inconnu`, `parametre-type`, `parametre-domaine`, `contrainte`). Les lignes, les noms de
document et les textes ne sont pas comparés (plan §4).

**Correspondance avec le txt** (`doric-temple/v1`, qui ne lève que `TempleGrammarError` avec un
message ; classement lu dans le motif, instrument de `test/tu_cgarchi_temple_grammar_reference.cpp`) :

| Motif du txt | Catégorie | Sujet |
|---|---|---|
| `parametre inconnu '<p>'` | `parametre-inconnu` | `<p>` |
| `parametre '<p>' : entier attendu` ou `nombre attendu` | `parametre-type` | `<p>` |
| `parametre '<p>' : ... hors de ...` | `parametre-domaine` | `<p>` |
| message d'un `require` (ligne d'un `require` du texte) | `contrainte` | premier mot du message, s'il nomme un paramètre déclaré : le txt ne cite pas le paramètre, ses deux messages commencent par lui (l. 38 et 43) |

## 10. Exemples de référence

Les exemples utilisent la bibliothèque d'essai `boites` (celle de T2), définie ainsi :

- `boites.boite`, argument nommé `cote` (unité `m`, requis) : une pièce cubique, sommets locaux de
  `(0, 0, 0)` à `(float(cote), float(cote), float(cote))`, 8 sommets, 12 faces ; ancre à un champ
  `dessus = double(float(cote)) + T.z`, `T` étant la translation de son repère.
- `boites.rangee(n, pas)` : suite de `n` repères, de translation `(i × pas, 0, 0)` pour i = 0 à
  n − 1, de charge `i`.

Les numéros de ligne comptent depuis la première ligne de chaque listage. « Émet » liste les pièces
dans l'ordre d'émission, avec la translation de leur repère.

**E1. Boucle et placement.**

```
grammar essai/v2
uses boites
param n int 1..5 = 3 "nombre de boites"
axiom A
A --> for k in 0 .. n - 1 : B(k)
B(k: num) --> boites.boite {
    cote = 1 m
} @ (2 * k, 0, 0)
```

Sans valeur donnée : émet `boite (0, 0, 0)`, `boite (2, 0, 0)`, `boite (4, 0, 0)`. Le repère de `B` est
l'identité, celui de chaque boîte est `(2k, 0, 0)` exactement (§8.1).

**E2. Ordre de dérivation.**

```
grammar essai/v2
uses boites
axiom A
A --> B C B
B --> boites.boite {
    cote = 1 m
}
C --> boites.boite {
    cote = 2 m
}
```

Émet, dans cet ordre : côté 1, côté 2, côté 1, toutes de repère identité.

**E3. Gardes.**

```
grammar essai/v2
uses boites
param forme enum { petit, grand, aucun } = petit
axiom A
A --> B
B : forme == "petit" --> boites.boite {
    cote = 1 m
}
B : forme == "grand" or forme == "petit" --> boites.boite {
    cote = 2 m
}
```

`forme = petit` : émet côté 1 (première alternative vraie, la seconde l'est aussi). `grand` : côté 2.
`aucun` : n'émet rien, sans erreur.

**E4. Ancre : arrondi du producteur.**

```
grammar essai/v2
uses boites
axiom A
A --> {
    boites.boite {
        cote = 0.1 m
    } -> socle
    boites.boite {
        cote = 1 m
    } @ (0, 0, socle.dessus)
}
```

Émet côté 0.1 en `(0, 0, 0)`, puis côté 1 en `(0, 0, 0.100000001490116119384765625)` : la valeur de
`socle.dessus` est `double(float(0.1))`, non `0.1` (C-4).

**E4b.** Les deux appels de E4 échangés (l. 5 à 7 : la boîte de côté 1 et sa lecture ; l. 8 à 10 :
la boîte de côté 0.1 et sa liaison) : chargement admis (`socle` a un site de liaison) ; dérivation
refusée, `ancre-absente`, sujet `socle`, l. 7 (ligne de `} @ (0, 0, socle.dessus)`, où se trouve la
lecture). Le placement est évalué avant l'exécution du terminal : aucune pièce n'est émise.

**E5. Masquage refusé.**

```
grammar essai/v2
uses boites
param k int 0..3 = 1 "k"
axiom A
A --> for k in 0 .. 2 : B
B --> boites.boite {
    cote = 1 m
}
```

Chargement refusé : `nom-duplique`, sujet `k`, l. 5.

**E6. Récursion refusée au chargement.**

```
grammar essai/v2
uses boites
axiom A
A --> B
B --> A
```

Chargement refusé : `recursion`, sujet `A`, l. 5 (le site d'appel qui ferme le cycle A → B → A).

**E7. Branche jamais prise.**

```
grammar essai/v2
uses boites
axiom A
A : 1 == 0 --> C
```

Chargement refusé : `nom-inconnu`, sujet `C`, l. 4, bien que le garde soit toujours faux. Avec
`A : 1 == 0 --> boites.boite {`, `    cote = 1 / 0 m`, `}` à la place de la l. 4 : chargement admis,
dérivation sans pièce et **sans** `evaluation` (le terminal n'est pas exécuté).

**E8. Contrainte.**

```
grammar essai/v2
uses boites
param n int 1..5 = 3 "n"
require n % 2 == 1 : n "n impair attendu"
axiom A
A --> boites.boite {
    cote = n m
}
```

`n = 4` : `contrainte`, sujet `n`, l. 4. `n = 2.5` : `parametre-type`, sujet `n`. `n = 9` :
`parametre-domaine`, sujet `n`. `{x = 1}` : `parametre-inconnu`, sujet `x`. `n = nan` :
`parametre-type`.

**E9. Unité d'argument.** Dans E2, `cote = 1 ratio` à la l. 6 : chargement refusé, `type`, sujet
`cote`, l. 6.

**E10. Composition de repères.**

```
grammar essai/v2
uses boites
axiom A
A --> B @ (1, 0, 0)
B --> boites.boite {
    cote = 1 m
} @ (0.1, 0, 0)
```

Le repère de `B` est `(1, 0, 0)` exactement ; celui de la boîte est `(1 + 0.1, 0 + 0, 0 + 0)`, soit
x = `1.100000000000000088817841970012523` (double le plus proche de 1 + 0.1). Les sommets sont
`float(double(v) + T)`.

**E11. Suite.**

```
grammar essai/v2
uses boites
axiom A
A --> each p in boites.rangee(3, 2) : boites.boite {
    cote = 1 m
} @ p
```

Émet `boite (0, 0, 0)`, `boite (2, 0, 0)`, `boite (4, 0, 0)`, dans l'ordre de la suite.

**E12. Liaison d'ancre dans une boucle.** Dans E1, `} @ (2 * k, 0, 0) -> b` à la l. 8 : chargement
refusé, `ancre-dupliquee`, sujet `b`, l. 8 (`B` a une multiplicité « plusieurs »).

**E13. Sujet d'une boucle.**

```
grammar essai/v2
uses boites
axiom A
A --> for k in 0 .. 1 : B C
B --> boites.boite {
    cote = 1 m
}
C --> boites.boite {
    cote = 2 m
}
```

Émet côté 1, côté 1, côté 2 : `C` est hors de la boucle.

**E14. Objet lié, lu, mal typé, lu avant liaison [A-8].** Bibliothèque d'essai `objets` : `socle {
cote m }` ne produit aucune pièce et rend un objet de type `objets.socle` (son côté) ; `pile(s :
objets.socle, n : num)` émet `n` boîtes de ce côté, empilées ; `rangs(s : objets.socle)` est une
suite de deux repères dont la charge porte l'objet ; `marque` rend un objet de type `objets.marque`.

```
grammar essai/v2
uses objets
axiom A
A --> {
    objets.socle {
        cote = 2 m
    } -> s
    objets.pile(s, 2)
}
```

Émet deux boîtes de côté 2. Variantes, chacune refusée :

- `objets.pile(s + 1, 2)` à la l. 8 : chargement, `type`, sujet `objets.pile`, l. 8 (un argument
  objet est un nom d'ancre nu) ;
- `cote = s + 1 m` dans l'argument nommé d'un terminal : chargement, `type`, sujet vide (objet
  opérande de `+`) ;
- `objets.pile(2, 2)` à la l. 8 : chargement, `type`, sujet `objets.pile`, l. 8 (objet attendu) ;
- `objets.marque -> mq` ajouté et `objets.pile(mq, 2)` : chargement, `type` (objet d'un autre type) ;
- un second site `objets.marque -> s` dans une autre règle : chargement, `type`, sujet `s`, au site
  divergent ;
- les deux étapes de `A` échangées : dérivation, `ancre-absente`, sujet `s`, l. 5 (position du nom).

## 11. Rapport au txt (`doric-temple/v1`)

**Constat du 2026-12-16** : le txt (`doric-temple/v1`), son interprète et les commandes `temple` et `temple-params` de `cgarchi-cli` sont retirés (décision U-23 de `temple_grammar_plan.md`, document d'exécution §12.9) ; dernier état qui les contient : étiquette `doric-temple-v1-last` (commit `86bcd5a`), hors de l'historique de `main`, qui passe de `3442ad1` à `9d7bc49` sans commit qui contienne les deux voies. Le temple se dérive par `cgarchi-cli grammar doric-temple/v2`, qui n'écrit pas de document `monument/v25`. Ce tableau reste la trace de la parité ; les renvois « du txt » de cette spécification nomment l'origine d'une règle.

| Point | txt | `.grammar` v2 |
|---|---|---|
| Évaluateur, lecture des nombres, fonctions | `ExprParser`, `Evaluator` | les mêmes, extraits en T1 (DT-1) |
| Valeurs de paramètres | `ParseInteger`, `ParseReal`, `ParameterValue` | les mêmes, extraites |
| Résolution des noms | à l'évaluation | au chargement, tout le texte (§4) |
| Récursion | refusée à la dérivation | refusée au chargement (§7) |
| `require` | message seul | paramètre cité après `:` (§6) |
| Produit d'une règle terminale | un bloc de document `monument/v25` | des pièces, émises par un terminal ; les clés du bloc deviennent les arguments nommés (DT-3) |
| Formes de valeur | scalaire, `serie`, `polygone`, `manquant`, `controle` | les mêmes sauf `controle` : les axes deviennent des `let` et des boucles qui placent les colonnes, l'axe d'angle lu en ancre du péristyle **[O-6]** |
| Erreurs | `TempleGrammarError`, message | `GrammarError`, catégorie et sujet (§9) |
| Lignes des jetons | non (une ligne à la fois) | oui, ligne et colonne (dette du `Token` sans ligne) |
| Profondeur d'une expression | bornée à 64, même analyseur (`TempleGrammarError`, ligne de l'instruction) | bornée à 64 (§7), comme blocs et chaînes d'appels **[A-2]** |
| Fonctions `let` | aucune : `let nom = expr` sans paramètre ; un appel autre que `min`, `max`, `floor`, `round`, `sqrt` est refusé à l'analyse | à paramètres `num` (§6) ; chaque appel évalué compte dans le travail borné (§7) **[A-6]** |
| Bornes d'un élément `each` de liste | entières, de valeur absolue au plus 2⁵³ (même évaluateur) | les mêmes, et celles d'un `for` (§5) **[A-7]** |

## 12. Points soumis à l'utilisateur

Chacun est un choix sans appui dans le plan ni dans le code ; il est inscrit au registre de
`temple_grammar_implementation.md` à l'acceptation.

| Réf. | Choix proposé | Alternative écartée, et pourquoi |
|---|---|---|
| O-1 | Syntaxe orientée lignes, corps sur une ligne ou en bloc `{ }`, continuation dans `( )` et `[ ]` (§2, §3) | Syntaxe libre à `;` : rompt avec le txt, que la grammaire reprend presque ligne à ligne |
| O-2 | Genre déclaré des paramètres formels (`s: str`) ; paramètres des fonctions `let` de genre `num` seulement (le `n(s)` du pseudocode du plan §5, à argument côté, s'écrit alors avec un paramètre de règle : `Cote(s: str, n: num)`) | Inférence par les sites d'appel : moins verbeuse, mais la faute se déclare loin de sa cause |
| O-3 | Ancres globales à liaison unique, multiplicité calculée au chargement (§8.3) | Ancres locales au corps : le temple lit `colonne.sommet` dans une règle sœur (`Entablement`), qui ne la verrait pas ; une portée par instance reste ouverte pour la micro-architecture (F-3) |
| O-4 | Composition sans addition depuis l'identité (§8.1) | Addition systématique : efface le signe de −0.0 et peut changer des sommets au bit près |
| O-5 | Charge opaque des éléments de suite (§8.4) | Repère nu : le terminal de triglyphe perdrait l'adresse et la sorte (courant, angle) que la disposition savante calcule |
| O-6 | Forme `controle` retirée. Le bloc `controls` est exigé avec le péristyle par la table MO-P2 (`classical_monument.cpp:754`), mais ses axes ne sont lus par aucune conversion vers les réglages [V par lecture] : l'adaptateur du péristyle pose le drapeau seul ; les axes sont des `let` et des boucles qui placent les colonnes, l'axe d'angle étant lu dans les champs d'ancre `axeXmin`, `axeXmax`, `axeYmin`, `axeYmax` de `temple.peristyle` (B-1, QB-1). **Précisé le 2026-12-13 (U-13)** ; le texte d'origine disait « le drapeau et les axes » | Garder `controle` : forme sans emploi dans la nouvelle voie (F-6) |
| O-7 | Limites : 100 000 itérations par boucle (du txt), 10⁶ exécutions de terminaux, 2²⁴ faces | Le 10⁶ est sans source : l'ordre de grandeur couvre 6c − 2 ≤ 70 colonnes et quelques centaines d'ornements avec trois ordres de marge |
| O-8 | Faute de paramètre à la ligne de sa déclaration, y compris pour une valeur donnée | Le txt met la ligne 0 pour une valeur donnée ; P5 ne compare pas les lignes |
| O-9 | Catégories d'erreur du §9, noms en français sans accent | — ; ce sont les identifiants stables que P5 et les tests citeront |
| O-10 | **Approuvé le 2026-12-13 (U-11).** **[A-6]** Budget d'instanciation **distinct** de celui de la dérivation, de 10⁷ appels de fonctions `let` (même ordre que A-5), réglable par l'hôte comme les limites de dérivation (2026-12-13, choix du `developer` laissé ouvert par U-10) | Même compteur, l'instanciation imputée sur la dérivation : `Instantiate` et `Derive` sont deux appels, une instance se dérive plusieurs fois, et l'instanciation ne reçoit pas les limites de dérivation ; le compte de l'instanciation devrait voyager dans l'instance et serait payé à chaque dérivation |
