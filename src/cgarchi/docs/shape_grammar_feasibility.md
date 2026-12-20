# Faisabilité : un formalisme commun de grammaires de formes et un moteur C++ unique dans `cgarchi`

**Date** : 2026-12-12. **Recette** : `feasibility-analysis` du plugin `devagents`, agent `architect`.
**Nature** : analyse seule. Aucun code, aucun commit. Les pistes du §3 sont **soumises à la validation
de l'utilisateur**, et le plan du §5 est **provisoire**.

**Remplace** `cga_grammar_feasibility.md` (même jour), dont la portée était limitée à la grammaire du
temple. Ce qui en reste valable est **cité** ici, et non recopié.

**Statuts** :
- **[V]** lu, avec `chemin:ligne` ;
- **[M]** mesuré, avec l'instrument ;
- **[E]** estimé, avec la méthode et la marge ;
- **[H]** hypothèse, avec ce qui la confirmerait.

Une absence constatée par recherche textuelle est un **minorant** de ce qui existe.

---

## 0. Portée et décisions déjà prises

**Objet.** Il s'agit d'un **formalisme commun** de grammaires de formes et d'un **moteur C++ unique**.
À partir d'une grammaire et de paramètres, le moteur produit une géométrie. Trois grammaires s'y
appuieront :
1. les **temples antiques**, par évolution de `data/grammar_doric_temple.txt` en `.grammar` ;
2. les **rosaces gothiques** ;
3. la **micro-architecture gothique**.

**Décisions de l'utilisateur (2026-12-12)** :
- **D1.** `temple_hephaistos.json` et `temple_parthenon.json` sont **conservés tels quels**, et
  construits par la voie actuelle (`ParseMonument` → `BuildMonumentMesh`), **hors grammaire**. Les
  grammaires produisent des **édifices génériques**.
- **D2.** Les empreintes GLB des monuments relevés **ne contraignent plus** la grammaire, **sauf** si
  une primitive est partagée entre les deux voies. Dans ce cas, les GLB des trois monuments
  (Héphaïsteion, Parthénon, Arès) doivent rester **inchangés à l'octet**.
- **D3.** La surcharge JSON par bâtiment (piste D de l'ancien document) n'est plus un préalable. La
  mesure L0 est sans objet.

**Ce qui reste valable de `cga_grammar_feasibility.md`**, et vaut pour le domaine temple :

| Ancien § | Contenu repris | Statut ici |
|---|---|---|
| §1.2 | `cga_comparison.md` est antérieur à la grammaire du temple ; plusieurs de ses constats sont périmés | Inchangé |
| §1.3 | La grammaire du temple contredit D-G5 et D-G11 sans décision consignée | Inchangé, **à consigner** (§4.6) |
| §2.1 | Inventaire de l'interprète actuel et de ce qui s'en réutilise | Repris et généralisé au §2.4 |
| §2.2 | La grammaire de colonne est une concaténation 1D, pas un `split` | Inchangé (§4.5) |
| §2.3 | Opérations élémentaires et part irréductible des constructeurs du temple | Base du §1.1 |
| §2.4 | Contraintes : FMA, mémoire, ordre des pièces, contacts listés | Réduites par D2 aux primitives partagées |
| §2.6 | Mesure de la part reproduite | **Sans objet** (D3) ; les chiffres restent vrais |
| §3 | Piste B, terminaux grossiers ; piste B-1, mise en place native | B-1 n'est plus requise (D2) : la mise en place peut être calculée par la grammaire (B-2) |

---

## 1. Besoins par domaine

### 1.1 Temples antiques (3D, solides)

**Opérations de forme** **[V]**, d'après les contrats des en-têtes (ancien §2.3) :
- **Placement** :
  - boîtes cumulées (krépis, `classical_krepis.h:83-91`) ;
  - répétition le long des quatre côtés d'un rectangle, avec coins uniques
    (`classical_peristyle.h:51-87`) ;
  - travées d'angle contractées ;
  - rangs réguliers : triglyphes, mutules, tuiles, antéfixes.
- **Découpage absolu le long d'un axe** : cella en ptéras, porches, murs de refend, naos ; c'est
  l'esquisse `hephaisteion.cga`, `Sekos --> split(x){…}`.
- **Prismes droits** d'un polygone (`PrismMesh`, `classical_greek_prism_detail.h:34`) et **boîtes**
  (`BoxMesh`, l. 37).
- **Balayages** : anneau à onglets le long d'un rectangle (`SweepRectangularRing`,
  `classical_greek_entablature.h:53-63`) ; section balayée parallèlement à une pente (fronton, sima).
- **Révolution** (tour, `classical_lathe.h:19-36`).
- **Symétrie miroir** des façades Front et Back.
- **Instanciation** : un tour construit une fois, posé N fois (`classical_temple.cpp:1632-1643`).

**Primitives savantes, terminales.** Elles sont réutilisables en repère local sans modification
**[V]** :
- tour de colonne dorique grecque (`BuildGreekDoricColumnMesh`, `classical_greek_doric_column.h:203`,
  pied en z = 0 sur l'axe) ;
- krépis (`BuildKrepisMesh`, `classical_krepis.h:92`, centrée sur l'origine) ;
- anneau (`SweepRectangularRing`, `classical_greek_entablature.h:63`) ;
- prisme, boîte, bande moulée, grille à caissons (`classical_greek_prism_detail.h:34-77`, en-tête
  **interne**).

D'autres primitives sont **couplées à la mise en place du temple**, par `TempleWork`
(`classical_temple.cpp:239-253`) : pièces de frise, ornements, fronton, couverture
(`BuildGreekPedimentPieceMeshes`, `classical_greek_pediment.h:211`). Elles demandent des réglages
complets et une `PeristyleLayout`. Ce sont des terminaux **grossiers**.

**Sortie** : un maillage fait de pièces fermées concaténées sans union, chacune avec une adresse,
comme `TempleMeshPart` (`classical_temple.h:540`).

### 1.2 Rosaces gothiques (2D, puis extrusion)

Le plan arrêté le 2026-12-11 (`gothic_rose_windows_feasibility.md`, §4-5) est **non commencé**. Le
document d'exécution que R0 doit créer, `docs/gothic_rose_windows_implementation.md`, est absent
(`ls docs`) **[M]**.

**Opérations de forme** (d'après ce plan, §1-3) **[V]** :
- **repère polaire** : centre et phase (« vide sur l'axe » ou « rayon sur l'axe », M6) ;
- **subdivision radiale** en zones concentriques (œil, couronnes, arcatures) et **subdivision
  angulaire** en n ou 2n compartiments ;
- **symétrie D_n** : un secteur de base est construit en repère local à base horizontale, puis
  répliqué (§3, piste B) ;
- **champs** (modèle de Havemann, `gothic_tracery_plan.md` partie 1, points 5-6) : chaque champ est
  **rétréci** de la largeur de membre de son niveau, puis **pierre = cadre − ∪ champs**
  (`buildGothicStoneRegion`, `architecture_gothic_region.h:111`) ;
- **récursion** : un compartiment est une unité de fenêtre (`collectUnitVoids`,
  `architecture_gothic.cpp:622-713`) ;
- **cadres** : cercle, carré à écoinçons, arc brisé ;
- **extrusion** plate, puis profilée par niveau de membre (`extrudeToMesh`,
  `extrudeProfiledContours`, `fuseBarsOnPlate`).

**Primitives savantes, terminales** :
- multilobe rond ou pointu (`buildFoilRing`, `architecture_gothic_2d.h:312`) ;
- arc brisé (`buildArch`, l. 78) ;
- tête trilobée au compas (lot R1b, à écrire) ;
- mouchette (l. 524) ;
- motif de rosace (`rosetteVoidContours`, anonyme, à extraire en R0) ;
- région de pierre avec garde morphologique (`buildGothicStoneRegion`).

**Sortie** : une **région 2D** à trois calques (lignes de dessin, pierre, verre, M16 du plan), puis un
maillage par extrusion. La sortie 2D est **une fin en soi** : SVG des trois dessins et instrument de
rugosité (R3).

**Contraintes héritées** **[V]** (plan des rosaces, §2.3) :
- repère canonique de diamètre 200 et grille Clipper2 au pas 1/128, **non covariante** avec
  l'échelle ;
- tessellation à pas angulaire fixe (360 points par cercle), à remplacer par une flèche bornée ;
- `buildFoilRing` borne n à [3, 24].

### 1.3 Micro-architecture gothique (réseau de courbes 3D)

Le module est mûr : 42 décisions M1 à M42, une page maker dédiée
(`gothic_microarchitecture_plan.md:104-150`) **[V]**.

**Ce qu'est l'entrée** **[V]** (`gothic_microarchitecture.h:356-398`) :
- des **courbes de base du plan**, segments et arcs **exacts** (M1, `PlanSegment` et `PlanArc`,
  l. 83-99) ;
- un **groupe de symétrie déclaré**, C_n ou D_n (`SymmetrySpec`, `SymmetryElement`, `Elements`,
  `Apply`, l. 121-153) ;
- des points au sol, des hauteurs de contrôle, des niveaux.

**L'algorithme est global** :
- développement du plan en répliques **qui gardent l'identité de leur courbe de base** (M5, M7) ;
- PRC calculés par intersection d'une courbe avec **ses propres répliques** (`ComputePrcs`,
  l. 479) ;
- profil biarc (`BuildOgeeProfile`, l. 244) ;
- courbes spatiales (l. 500-512) ;
- **jonctions validées en 3D après coup** (`BuildNetwork`, l. 633).

Aucune de ces étapes n'est locale à une forme.

**Opérations qu'une grammaire peut porter** : la **composition du plan** (quelles courbes de base,
arcs construits au compas, imbrications) et le **choix du groupe**. Ce qui lui est demandé n'est pas
de répliquer, puisque les répliques sont l'affaire de l'algorithme, mais de **déclarer** la symétrie.

**Primitives terminales** :
- `BuildNetwork`, terminal **global** qui consomme toutes les courbes émises ;
- tubes (`BuildTubeMesh`, `gothic_microarchitecture_tubes.h:101`) ;
- solide imprimable par isosurface (`BuildSolidMesh`, `gothic_microarchitecture_solid.h:161`).

**Sortie** : un **réseau** (`Network`, `gothic_microarchitecture.h:572`), sérialisé en
`gothic-microarchitecture-network-v1`. Le maillage n'est qu'une visualisation, ou le solide
d'impression (M3, M27).

**Contraintes mémoire mesurées** (plan, l. 91-93) : jusqu'à 1,6 Gio de tas WASM au pire cas, sous les
2 Gio. Le moteur ne doit ajouter **aucune copie** du réseau ni des tubes.

### 1.4 Tableau croisé : noyau commun et bibliothèques par domaine

| Besoin | Temples | Rosaces | Micro-arch. | Classement |
|---|---|---|---|---|
| Paramètres typés à domaine, attributs dérivés, contraintes `require` | oui (existant) | oui (règles M2 de taille) | oui (bornes `SpecLimits`) | **Noyau** |
| Gardes « première vraie », alternatives | oui | oui (arbre de choix CBB, M1) | oui (choix de motif) | **Noyau** |
| Traçabilité source et statut par valeur, erreurs à ligne et adresse | oui | oui (conventions au registre, préréglages « restitution approchée ») | oui (diagnostics localisés) | **Noyau** |
| Repère affine local (translation, rotation, échelle, miroir) | 3D | 2D | 2D (plan), puis 3D | **Noyau**, en 2D et en 3D |
| Partition 1D d'un intervalle : absolue, à total contrôlé, répétition « compte » | axes X/Y, Z | radiale (anneaux), angulaire (secteurs) | rarement | **Noyau** (axe linéaire ou angulaire) |
| Groupe C_n / D_n exact | miroir seul (D_1) | **réplication** | **déclaration**, sans réplication | **Noyau** : un groupe et deux usages, `replicate` et `declare` |
| **Collecte puis réduction** (un terminal qui lit ce que d'autres ont émis) | poches du comble (`RoofPocket`), section partagée (`TempleWork`) | pierre = cadre − ∪ champs | `BuildNetwork` sur toutes les courbes | **Noyau** : couches nommées et réduction différée (§2.3) |
| Récursion bornée | non (`Step(k)` déroulé) | oui (unités de fenêtre, profondeur 2) | non | **Noyau** (bornes) |
| Instanciation (construit une fois, posé N fois) | colonnes | secteurs (D_n) | — | **Noyau** (mémoïsation par arguments) |
| Solides : prisme, boîte, tour, balayage, grille | oui | extrusion de régions | tubes, isosurface | **Bibliothèques** par domaine, sur un type commun « pièce maillée » |
| Régions 2D : décalage, booléens, anneaux, tessellation à flèche bornée | non | **oui** | non (Clipper2 exclu, plan l. 17) | **Bibliothèque** « régions 2D », partagée avec la fenêtre gothique |
| Courbes exactes (segments, arcs, intersections) | non | arcs au compas (R1b, R8) | **oui** | **Bibliothèque** « courbes 2D » (base : `PlanCurve`, `Intersect`) |
| Terminal global sur toute la sortie | non | non | **oui** | Bibliothèque micro-arch. |
| Sortie maillage avec adresses | oui | oui (extrusion) | tubes, solide | **Noyau** (puits « maillage ») |
| Sortie région 2D (SVG, calques) | non | **oui** | non | Puits « région » |
| Sortie réseau | non | non | **oui** | Puits « réseau » (bibliothèque) |

**Lecture.** Le noyau commun ne contient **aucune opération géométrique de domaine**. Il contient
le langage, les repères, les partitions 1D, le groupe de symétrie, la collecte et la réduction, les
bornes, l'instanciation et les puits. Chaque domaine apporte des **sortes de formes** et des
**primitives typées**.

Le besoin de **collecte et réduction** est commun aux trois domaines et absent de la CGA, dont les
terminaux sont indépendants (`cga_comparison.md` §2.3, point 4). C'est la principale raison de ne pas
calquer la sémantique de la CGA (§3, P5).

---

## 2. Architecture du formalisme et du moteur

### 2.1 Langage

Un seul langage, en fichiers `.grammar`, avec une syntaxe inspirée de la CGA **sans compatibilité**
(ancien §3.5, E-3). En-tête :

```text
grammar rose-wheel/v1
uses regions2d, solids            # bibliotheques de domaine requises, verifiees a l'analyse
```

| Élément | Sens | Origine |
|---|---|---|
| `param <nom> : enum \| int a..b \| real a..b \| bool = <defaut> "<desc>"` | Paramètre typé à domaine, exposable | Existant (`classical_temple_grammar.h:25-27`) ; `bool` ajouté |
| `attr <nom> = <expr>` | Attribut à défaut calculé, surchargeable plus tard (D3 : pas au MVP) | Le `let` actuel, renommé |
| `let <nom> = <expr>` | Constante interne, non surchargeable | Existant |
| `require <expr> "<msg>"` | Contrainte, refus avec ligne | Existant |
| `source <ID> "<libellé>"`, `@ID`, `convention` | Provenance par valeur | Existant (`.cpp:1125, 1166-1171`) |
| `Regle(a : real, b : int) [: garde] --> op … ;` | Règle paramétrée, sur plusieurs lignes | **Nouveau** |
| `split(axe){ t : A \| t : B }`, `repeat(axe, n){ A }`, `polar(n, phase){ A }`, `rings(r1, r2, …){ … }` | Partitions 1D, linéaires ou angulaires | **Nouveau**, noyau |
| `replicate(Cn \| Dn){ A }`, `declare(Cn \| Dn)` | Groupe de symétrie, réplication ou déclaration | **Nouveau**, noyau |
| `emit <couche>` / `reduce <couche> with <primitive>` | Collecte, puis réduction différée | **Nouveau**, noyau (§2.3) |
| `insert <primitive>(args)` | Appel d'une primitive de domaine typée | **Nouveau** |
| `t(), r(), s(), mirror()` | Repère local | **Nouveau** |

**Expressions** : celles de l'interprète actuel, plus la lecture du repère (`scope.sx`…) et de
l'indice de partition (`split.index`, `polar.index`).

**Aucun aléatoire** au MVP : le déterminisme est exigé (§2.6).

### 2.2 Modèle de forme

Une forme porte :
- une **sorte** ;
- un **repère local** : affine 3D, dont une sorte 2D n'emploie que le plan ;
- une **étendue** (le scope) ;
- une **adresse** stable (chemin de dérivation, comme `DerivationStep::address`,
  `classical_grammar_column.h:15-25`) ;
- les paramètres de sa règle ;
- une **charge utile** propre à sa sorte.

| Sorte | Charge utile | Opérations du noyau admises | Domaines |
|---|---|---|---|
| `Volume` | boîte de référence (comme le scope de la CGA) | repère, partitions linéaires, `replicate`, `insert` | temples |
| `Region` | anneaux 2D fermés, dans un repère plan | repère, partitions polaires et linéaires, `replicate`, `emit`, `insert` | rosaces, fenêtre (plus tard) |
| `CurveSet` | courbes exactes (segments, arcs) | repère, `declare`, `emit` | micro-arch., tracés au compas des rosaces |

**Typage.** Chaque primitive déclare une **signature** : sorte d'entrée, paramètres typés avec
domaines, sorte de sortie ou puits. L'analyse **refuse** l'application d'une primitive à une forme
de mauvaise sorte, avec la ligne. C'est le premier critère d'échec du MVP (§5).

### 2.3 Noyau : opérateurs, collecte et réduction

- **Partitions 1D** : une fonction pure d'un intervalle `[a, b]` vers une suite de sous-intervalles.
  Elle couvre trois modes :
  - absolu, avec un total contrôlé à une tolérance déclarée (le « somme = parent à 1 mm » de
    l'esquisse, README l. 22) ;
  - relatif ;
  - « compte » (`repeat(n)`).

  Le mode « ajusté » (`~` et `*` de la CGA) est **exclu au MVP** : sa règle d'arrondi n'est connue
  nulle part (`cga_comparison.md` §4, Q3). La même fonction sert à un axe linéaire et à un axe
  angulaire. C'est la DG-1 du plan 3 (« partitions 1D en fonctions pures »,
  `plan_implementation_03_revision.md:932`).
- **Groupe de symétrie** : il reprend les **mathématiques exactes** de `SymmetrySpec` / `Elements` /
  `Apply` (`gothic_microarchitecture.h:121-153`) **[V]**, extraites de `cgarchi::microarch` vers le
  noyau. Le plan des rosaces l'avait refusé (« une petite duplication est plus saine qu'un couplage
  à `microarch` », §3 B). Avec un noyau commun, le couplage disparaît : c'est le noyau qui possède
  le groupe, et la micro-architecture qui l'emploie. Deux usages :
  - `replicate` émet n ou 2n copies (rosaces) ;
  - `declare` attache le groupe à la sortie, sans copie (micro-architecture, où les répliques
    gardent leur identité pour les PRC).
- **Collecte et réduction.** `emit <couche>` ajoute la charge utile d'une forme à une **couche
  nommée** de son ancêtre déclarant. `reduce <couche> with P` appelle la primitive P une fois,
  **après** la dérivation du sous-arbre, sur le contenu ordonné de la couche. Ce mécanisme couvre :
  - pierre = cadre − ∪ champs rétrécis (rosace) ;
  - `BuildNetwork` sur toutes les courbes de base (micro-architecture) ;
  - les dépendances de `TempleWork` (poches du comble) pour un temple complet.
  L'ordre du contenu est l'ordre de dérivation, ce qui le rend déterministe.
- **Instanciation** : une primitive pure appelée avec des arguments identiques n'est construite
  qu'une fois, puis posée par translation et rotation. Cela généralise
  `classical_temple.cpp:1632-1643`.
- **Bornes** :
  - profondeur, nombre de formes, taille d'une répétition et taille d'une couche, comme
    `classical_grammar.h:33-35` ;
  - **refus avant allocation** (patron M15, M16, M20 de la micro-architecture) ;
  - plus les bornes propres de chaque primitive, qui restent les siennes.

### 2.4 Ce qui se réutilise de l'interprète actuel (`classical_temple_grammar.cpp`)

| Composant | Réutilisation | Référence |
|---|---|---|
| `ExprParser`, `Evaluator` | **Tels quels** (priorités, fonctions, refus des non-finis) | `.cpp:248-406, 897-1036` ; ancien §2.1 |
| `TempleGrammarParameter`, `ParameterValue` | Généralisés : `bool` ajouté, nom neutre | `.h:88-100` |
| `let`, `require`, gardes « première vraie », refus de la récursion d'un symbole | Repris ; la récursion **bornée** devient permise pour les règles paramétrées (unités de fenêtre) | `.cpp:1078-1110` |
| Provenance (statut, sources, lieu), SHA-256 de la grammaire | Repris | `.cpp:1090, 1125, 1166-1171, 1200` |
| Lexique | À rendre **multi-lignes** : `Token` sans ligne (`.cpp:50-55`) | ancien §2.1 |
| Analyse ligne à ligne des instructions | **Remplacée** par un analyseur récursif | `.cpp:659-876` |
| Résolution des noms à l'évaluation seulement | **Remplacée** par une résolution à l'analyse | `.cpp:919-925` |
| Émission d'un document `monument/v25` | Conservée comme **mode « document »** de la grammaire du temple tant que `cgarchi-cli temple` l'emploie ; sans rôle dans le moteur. **Constat du 2026-12-16** : le txt (`doric-temple/v1`), son interprète et les commandes `temple` et `temple-params` de `cgarchi-cli` sont retirés (décision U-23 de `temple_grammar_plan.md`, document d'exécution §12.9) ; dernier état qui les contient : étiquette `doric-temple-v1-last` (commit `86bcd5a`), hors de l'historique de `main`, qui passe de `3442ad1` à `9d7bc49` sans commit qui contienne les deux voies. Le temple se dérive par `cgarchi-cli grammar doric-temple/v2`, qui n'écrit pas de document `monument/v25`. | `.cpp:1087-1181` |

### 2.5 Extension par domaine : registre typé

- **Une bibliothèque** est une table C++ qui associe un nom à une entrée de primitive. Chaque entrée
  porte :
  - la sorte d'entrée ;
  - les paramètres (nom, type, domaine, unité) ;
  - la sorte de sortie ou le puits ;
  - un **validateur d'analyse** (domaines constants vérifiés au chargement) ;
  - l'implémentation.
- La grammaire déclare `uses <bibliothèque>`. Une primitive non déclarée est **refusée à l'analyse**.
- **Bibliothèques prévues** :
  - `solids`, générique : prisme, boîte, extrusion de région, tour sur profil ;
  - `temple`, adaptateurs en repère local sur les constructeurs classiques ;
  - `regions2d` : décalage, booléens Clipper2, multilobe, arc brisé, mouchette, garde de région ;
  - `rose` : tête au compas, motif de rosace ;
  - `curves2d` et `microarch` : courbes exactes, `reduce … with network`, tubes, solide.
- **Dépendances** : le noyau n'inclut **aucun** en-tête `classical_*` ni `gothic_*`, et les
  bibliothèques dépendent du noyau. C'est vérifiable statiquement (critère du MVP, §5).

### 2.6 Sortie, assemblage, déterminisme

**Puits.**
- **Maillage** : pièces concaténées sans union, adresse par pièce, **un seul arrondi `float`** à
  l'écriture (comme `Accumulator::Append`, `classical_temple.cpp:103-130`).
- **Région** : calques pierre, verre et lignes ; SVG.
- **Réseau** : `Network` de la micro-architecture, sérialisé par `NetworkToJson`
  (`gothic_microarchitecture_json.h:52`).
- **Résultat** : `{ maillage?, pièces adressées, régions?, réseaux?, rapport }`.

**Ordre.** La dérivation se fait en profondeur, de gauche à droite. L'ordre des pièces est celui de
la dérivation, puis celui des réductions dans l'ordre de leur déclaration. Le moteur n'utilise
aucun conteneur dont l'ordre d'itération dépend d'adresses ou de hachage.

**Flottants.**
- Les coordonnées calculées par la grammaire sont évaluées nœud par nœud, en `double`. Elles sont
  probablement **non contractées** en FMA **[H]** (ancien §2.4), ce qui est **à vérifier sur
  ci-linux** au MVP.
- Les primitives gardent leurs propres règles : produits `volatile`, « sans produit ».
- Les régions passent par la grille entière de Clipper2, au pas 1/128 (`architecture_gothic_region.h:50-56`),
  avec un repère canonique par domaine.

**Identité MSVC / GCC** : exigée pour les comptes ; à tolérance pour les positions. C'est la règle
déjà en vigueur, mémoire « ci-linux contracte en FMA ».

### 2.7 Coût mémoire et charge

- **Charge de référence** : un `Regenerate` interactif. Il coûte une dérivation, des centaines à des
  milliers de formes **[E]**, puis la géométrie des primitives.
- Pour une rose, la géométrie domine (50 000 à 100 000 sommets, booléens Clipper2 ; plan des
  rosaces §3) **[E]**. L'interprétation est de l'ordre de 10⁴ à 10⁵ évaluations d'expressions,
  négligeable **[E]** (ancien §2.1, charge).
- **Structure.** Les attributs globaux sont résolus une fois dans une table plate indexée par entier.
  Une forme ne porte que ses paramètres et un pointeur vers son parent (ancien §2.4). Le moteur
  dérive **en flux** : une forme terminée est libérée, et seule la trace d'adresses est gardée.
  Seules les couches en attente de réduction vivent jusqu'à leur `reduce`.
- **Micro-architecture** : le moteur passe les courbes de base à `BuildNetwork` **sans copie
  supplémentaire**. Les pics de M16-bis à M42 sont donc inchangés **[H]**, à mesurer avec le même
  protocole (`peak.ps1`, tas WASM).

### 2.8 Exposition

| Canal | Proposition | Contraintes **[V]** |
|---|---|---|
| `cgarchi-cli` | `grammar --grammar <fichier\|nom> --params <json> --out <obj\|glb\|stl\|svg\|json>` ; `grammar-params` ; `temple` et `temple-params` gardés tant que le mode « document » existe. **Constat du 2026-12-16** : le txt (`doric-temple/v1`), son interprète et les commandes `temple` et `temple-params` de `cgarchi-cli` sont retirés (décision U-23 de `temple_grammar_plan.md`, document d'exécution §12.9) ; dernier état qui les contient : étiquette `doric-temple-v1-last` (commit `86bcd5a`), hors de l'historique de `main`, qui passe de `3442ad1` à `9d7bc49` sans commit qui contienne les deux voies. Le temple se dérive par `cgarchi-cli grammar doric-temple/v2`, qui n'écrit pas de document `monument/v25`. | `cgarchi-cli/main.cpp:388-482` |
| MCP | Outils `build_grammar` et `grammar_params` ; une grammaire est du texte interprété, pas du code exécutable | `cgarchi-cli/mcp/cgarchi_mcp.py:303-356` (aucun outil temple aujourd'hui) |
| Catalogue (maker, cggraph) | **Une** classe `ParameterizedGrammarShape`, et **une entrée par grammaire embarquée** : `shape.gothic.rose_window` dans `GothicParametricShapes()`, `shape.classical.grammar_temple` dans `ClassicalParametricShapes()`. Les `param` deviennent des `Parameter` (INT, FLOAT, ENUM, BOOL) | Tests de catalogue figés (30 formes, 29 liaisons, annotation `ShapeNotes`) ; `Parameter` plat (plan des rosaces §2.3) ; garde d'export de maker limitée à la fenêtre (`maker/wasm_api.cpp:561-562`) |
| Micro-architecture dans maker | **Inchangée** : page `microarch.html`, adaptateur hors catalogue, import JSON (M27, M41) | Le réseau n'est pas un maillage (plan, l. 87-89) |

---

## 3. Pistes d'intégration

> **Soumises à la validation de l'utilisateur.** Par défaut, le plan du §5 suit la recommandation
> (§3.6).

### P1. Formalisme 3D unique ; les rosaces passent par des solides

- **Principe** : une seule sorte, `Volume`, avec des opérations de type CGA (split, repeat, extrude,
  insert). La rose serait un terminal unique `insert rose(...)`, ou des secteurs extrudés puis
  assemblés.
- **Implications** : il n'existe pas de booléen 3D robuste dans le dépôt pour faire « pierre = cadre −
  ∪ champs » en volumes **[H]** (non recherché en détail ; la piste A de l'ancien document
  l'évitait). La rose resterait donc une **boîte noire**. La micro-architecture aussi.
- **Trade-offs** : noyau le plus simple. Mais la grammaire n'apporte rien à deux domaines sur trois,
  et le formalisme serait **taillé pour un seul**.
- **Verdict** : **écartée**.

### P2. Noyau typé multi-sortes et bibliothèques de primitives par domaine (recommandée)

- **Principe** : tout le §2. Un langage, un moteur, les sortes `Volume`, `Region` et `CurveSet`, la
  collecte et la réduction, des bibliothèques par domaine enregistrées avec des signatures typées.
- **Ancrages** :
  - expressions et paramètres de l'interprète actuel (§2.4) ;
  - groupe de `microarch` (§2.3) ;
  - `buildGothicStoneRegion` et helpers de la fenêtre (R0) ;
  - constructeurs classiques en repère local (§1.1) ;
  - `BuildNetwork`, tubes et solide ;
  - `json_reader.h` (`StrictReader`) pour les fichiers de paramètres.
- **Implications** :
  - extraction du groupe hors de `cgarchi::microarch` (refactor sans effet, protégé par ses tests) ;
  - promotion de `classical_greek_prism_detail.h` en API interne du moteur ;
  - nouveaux fichiers `src/cgarchi/shape_grammar_*.{h,cpp}` ;
  - **rapport unifié** : `TempleGrammarError`, `GothicBuildReport` et `MicroarchReport` coexistent,
    et il faudra un rapport de grammaire neutre avec des adaptateurs.
- **Trade-offs** :
  - coût : le plus élevé des pistes viables, 47 à 74 j **[E]** pour la cible ;
  - risque : moyen, porté par la conception des sortes et de la réduction ;
  - réutilisation : forte ;
  - c'est la seule piste qui donne **un** formalisme à **trois** domaines sans boîte noire.

### P3. Un langage par domaine sur une infrastructure commune

- **Principe** : on partage seulement le lexique, les expressions, les paramètres, la provenance et
  le rapport. Chaque domaine écrit son propre analyseur de règles et son propre moteur de dérivation,
  qui ont la forme du domaine.
- **Trade-offs** :
  - coût initial plus faible par domaine (15 à 20 j pour le premier, 10 à 15 pour les suivants **[E]**) ;
  - aucune sorte commune à concevoir ;
  - mais **trois dialectes** : les partitions, la symétrie et la réduction seraient écrites trois
    fois. C'est contraire au « moteur unique » demandé, et la dérive entre dialectes est le risque
    nommé par la note antérieure (« langage qui grossit », `feasibility_shape_grammar.md:406`).
- **Verdict** : **repli**, si le §5 L2 montre que les sortes ne se laissent pas unifier.

### P4. Grammaire « génératrice de description » : la grammaire écrit les JSON de domaine

- **Principe** : on généralise ce que fait la grammaire du temple aujourd'hui. La grammaire produit
  `monument/v25`, `gothic-rose/v1` (à créer, R6) ou `gothic-microarchitecture-v1`, puis les moteurs
  de domaine existants construisent la géométrie.
- **Trade-offs** :
  - coût faible (5 à 10 j par domaine **[E]**) ;
  - réutilise les lecteurs stricts et les validations ;
  - mais la grammaire **ne décrit pas la construction**, seulement des valeurs (ancien §3.3, piste C) ;
  - et chaque domaine doit d'abord **avoir** son modèle de description, ce que la rose n'a pas.
- **Point fort à garder** : pour la micro-architecture, c'est **exactement** la bonne frontière, car
  la grammaire produit la spécification et l'algorithme global reconstruit. P2 la reprend sous la
  forme `reduce … with network`.
- **Verdict** : **écartée comme socle**, retenue comme **mode** du domaine micro-architecture dans P2.

### P5. Adopter un langage ou un moteur existant

| Candidat | Évaluation |
|---|---|
| CGA / Procedural Runtime d'Esri | Propriétaire. Support WASM inconnu **[H]**. Terminaux indépendants, sans réduction (§1.4). Pas de sorte 2D région ni courbe. **Écarté** (ancien §3.5) |
| GML (*Generative Modeling Language*, Havemann), langage à pile de la thèse qui fonde la fenêtre (`gothic_tracery_plan.md`, référence) | Proche du domaine gothique, puisque les champs et les profils viennent de là. Disponibilité d'un interprète C++ maintenu et licence inconnues **[H]**. Langage impératif à pile : pas de typage par sorte ni de provenance par valeur. **À instruire en `/sota`**, écarté par défaut |
| Lua, ChaiScript | Écartés par la note antérieure (P5) : dépendance sous Emscripten, scripts exécutables lus par le MCP, fin de la validation stricte |
| Houdini, Grasshopper | Hors C++ embarquable. **Écartés** |

### 3.6 Recommandation : P2, avec le mode P4 pour la micro-architecture

**Justification face aux autres pistes.**
- **Contre P1** : elle laisse deux domaines sur trois en boîte noire.
- **Contre P3** : elle écrit trois fois ce que le §1.4 montre commun (partitions, symétrie,
  réduction, bornes, instanciation).
- **Contre P4 comme socle** : la rose n'a pas de format de description à remplir, et le temple n'y
  gagne pas la construction.
- **Contre P5** : aucun candidat n'a la réduction, les sortes 2D ou la provenance.

**Conditions.**
1. Le MVP doit prouver le noyau sur **deux domaines de sortes différentes** (§5).
2. P3 reste le repli nommé si l'unification des sortes échoue au critère de L2.

---

## 4. Impact sur l'existant

### 4.1 Plan des rosaces arrêté (R0 à R9, non commencé)

| Option | Effet | Trade-off |
|---|---|---|
| (a) Suspendre tout le plan jusqu'au moteur | Aucune rose avant L4 du §5 | Simple, mais R0 et R3 sont indépendants du moteur et seraient retardés pour rien |
| **(b) Réordonner : la rose devient le premier client 2D du moteur** (recommandé) | Lots détaillés ci-dessous | La rose sort plus tard que prévu (environ +15 à 20 j **[E]**), mais elle n'est pas écrite deux fois |
| (c) Garder le module dédié `gothic_rose_window`, puis le migrer | La rose sort selon le plan (6,5 j pour le MVP) | `RoseDescription` et `gothic-rose/v1` (R1, R6) sont écrits **puis remplacés** : double coût sur le modèle de description, environ 4 à 6 j **[E]** |

**Détail de l'option (b).**
- **R0, à faire tel quel et tout de suite** : extraction des helpers anonymes vers
  `architecture_gothic_detail.h` (identité à l'octet de la fenêtre). C'est un préalable de la
  bibliothèque `regions2d`, quelle que soit l'option.
- **R3, à faire tel quel** : l'instrument de rugosité et le SVG des trois dessins prennent des anneaux
  en entrée et ne dépendent pas de la manière de les produire.
- **R1 et R1b** : les **géométries** deviennent des primitives de `regions2d` et `rose`. On y trouve
  le compartiment radial, la tête au compas, la tessellation à flèche bornée et la région. La
  structure, elle, devient la grammaire `rose_wheel.grammar` : cadre, œil, couronne de n
  compartiments, phase, D_n. **Les critères d'acceptation de R1 et R1b sont repris tels quels**
  (n + 1 trous, invariance par rotation, ≤ 20 000 sommets, lobes à 1e-9 près), ce qui rend le
  passage par la grammaire falsifiable.
- **R2** : l'entrée de catalogue devient `ParameterizedGrammarShape` sur la grammaire embarquée.
  Critères repris : 31 formes, covariance, < 50 ms.
- **R4 et R5** : zones multiples, cadre carré ; ce sont des **règles**, avec les primitives d'écoinçon.
- **R6** : `gothic-rose/v1` n'est **pas créé**. Les préréglages (Paris ouest, Saint-Germain) sont des
  **fichiers de paramètres**, ou des grammaires dérivées, à trancher en Q9.
- **R7, R8, R9** : inchangés dans leur contenu. R8, le tracé au compas, devient naturel dans la sorte
  `CurveSet`.

### 4.2 Micro-architecture et ses JSON

- **Formats `gothic-microarchitecture-v1` (spécification) et `-network-v1` (sortie) : conservés**.
  La page maker, l'adaptateur et les 42 décisions restent inchangés.
- La grammaire ajoute une **seconde voie d'entrée** : un plan engendré par des règles (motifs,
  imbrications, groupe déclaré), réduit par `BuildNetwork`. Sa sortie est la même `Network`.
- **Critère** : une grammaire qui émet les courbes de `test/data/gothic_micro_d4_segment.json`
  produit un `NetworkToJson` **égal à l'octet** à celui du fichier lu (même binaire).
- **Seul changement de code existant** : l'extraction du groupe de symétrie vers le noyau. Les
  tests de `microarch` doivent passer sans modification.

### 4.3 Fenêtre gothique (`shape.gothic.window`, `gothic-window-v2`, `gothic-tracery`)

- **Inchangée.** Sa seule modification est l'extraction R0, sans effet.
- Le modèle de Havemann (champs, offsets, récursion, styles en « dict de 4 fonctions de champ »,
  `schemas/gothic-window-v2.schema:168-238`) **est** une grammaire de régions. Une réécriture en
  `.grammar` est possible **plus tard**, mais elle n'est ni demandée ni planifiée : la forme est mûre,
  avec 30 entrées de dette traitées (plan des rosaces §3, A).
- Les formats `gothic-window-v2` et `gothic-tracery` (v1, converti en v2 au chargement,
  `parameterized_gothic.h:99`) sont **conservés**.

### 4.4 Voie des monuments relevés et primitives partagées

- `ParseMonument` → `BuildMonumentMesh` → `BuildTempleMesh` reste **intouché** (D1).
- La bibliothèque `temple` appelle les constructeurs **sans les modifier**, en repère local :
  `BuildGreekDoricColumnMesh`, `BuildKrepisMesh`, `SweepRectangularRing`, `PrismMesh`, `BoxMesh`,
  `StripMesh`, `GridSolidMesh`.
- **Règle (D2)** : tout lot qui touche une primitive partagée (signature, en-tête promu, correctif)
  se termine par le contrôle `sha256` des GLB d'`opus --monument hephaistos|parthenon|ares` contre
  des références relevées **avant** le lot. **Cas négatif** : modifier d'un ulp un rayon de colonne
  doit changer une empreinte ; sinon l'instrument est aveugle.
- Promouvoir `classical_greek_prism_detail.h` d'en-tête interne en API interne du moteur ne change
  aucun code, seulement sa visibilité : c'est sans effet sur les bits **[H]**, levé par le même
  contrôle.
- La mise en place des temples génériques (axes, contraction, rangs) est **calculée par la
  grammaire** (B-2 de l'ancien document, désormais permise par D2). Elle n'appelle pas `LayoutTemple`.

### 4.5 Grammaire de colonne (`grammar/v2`, `grammar_vignole_column.json`)

- **Conservée.** Elle tient l'identité au bit des cinq ordres (D-G1, D-G11) et a des consommateurs
  (`BuildColumnProfile`, CLI, MCP).
- Sa sémantique, la concaténation 1D le long d'un profil puis un tour unique (ancien §2.2), serait
  une quatrième sorte, `Profile`. Une migration éventuelle se fait **après** la cible, sur décision
  (Q11).

### 4.6 Grammaire du temple actuelle (`doric-temple/v1`)

- Elle **évolue** en `data/doric_temple.grammar`. Ses `param`, `let`, `require` et sources se
  reprennent presque mot pour mot (§2.4). Ses blocs `=> bloc { … }` sont remplacés par des règles
  de construction.
- **Pendant la transition**, le `.txt` et `cgarchi-cli temple` (mode « document ») restent en
  service, puis sont retirés quand le temple générique du moteur les couvre (Q10). **Constat du 2026-12-16** : le txt (`doric-temple/v1`), son interprète et les commandes `temple` et `temple-params` de `cgarchi-cli` sont retirés (décision U-23 de `temple_grammar_plan.md`, document d'exécution §12.9) ; dernier état qui les contient : étiquette `doric-temple-v1-last` (commit `86bcd5a`), hors de l'historique de `main`, qui passe de `3442ad1` à `9d7bc49` sans commit qui contienne les deux voies. Le temple se dérive par `cgarchi-cli grammar doric-temple/v2`, qui n'écrit pas de document `monument/v25`.
- **Écart consigné le 2026-12-12** (ancien §1.3) : D-G5 et D-G11 ne valent pas pour ce langage (convention
  C-1 de `temple_grammar_implementation.md`, dette Dt-3 levée).

### 4.7 Formats JSON : récapitulatif

| Format | Sort |
|---|---|
| `monument/v25` (+ schéma, scripts README) | **Conservé** (D1) |
| `grammar/v2` (colonne) | **Conservé** |
| `gothic-window-v2`, `gothic-tracery` | **Conservés** |
| `gothic-microarchitecture-v1`, `-network-v1` | **Conservés** (entrée alternative et sortie) |
| `gothic-rose/v1` (prévu en R6) | **Non créé** (option b) |
| Nouveau : `.grammar` (texte) | Créé, embarqué par `embed_file.cmake` |
| Nouveau : paramètres d'une grammaire (JSON plat nom → valeur) | Créé, lu par `StrictReader` |

---

## 5. Plan incrémental (PROVISOIRE, en attente de validation de l'utilisateur)

**Domaines du MVP : temple et rose.** Ce sont les deux domaines dont les **sortes** diffèrent le plus :
`Volume` en 3D avec des partitions linéaires, `Region` en 2D avec des partitions polaires et D_n.
Ensemble, ils exercent les deux branches du typage, la réplication, la réduction (pierre = cadre − ∪
champs) et les deux puits (maillage et région).

**La micro-architecture vient en troisième.** Son apport au noyau est la sorte `CurveSet` et la
**déclaration** du groupe. Mais son algorithme est un terminal global déjà mûr, avec des contraintes
mémoire mesurées au plafond. L'y mettre au MVP ferait porter au premier jet du moteur le risque de
régression le plus coûteux.

**Règle commune.**
- Chaque lot passe par `developer`, puis par `/code-review`.
- Chaque lot tient le journal (§5.2), le registre §10 et `debt_cgarchi.md`.
- Base : le commit `3442ad1`, cité comme parent stable.

### 5.1 Lots

| Lot | Contenu | Critère d'acceptation, falsifiable | Effort **[E]** |
|---|---|---|---|
| **G0 Décisions et squelette** | Réponses aux questions du §6 ; document d'exécution `shape_grammar_implementation.md` (journal, registre) ; grammaire **formelle** du langage (EBNF) et liste des signatures des primitives du MVP | Une revue indépendante dérive à la main les deux grammaires d'exemple (temple 6 × 13, roue n = 12) depuis l'EBNF, sans ambiguïté signalée. **Sinon**, l'EBNF est à reprendre avant G1 | 1-2 j |
| **R0 (plan des rosaces)** | Inchangé : extraction des helpers de la fenêtre | Critères de R0 inchangés, dont l'identité à l'octet et le cas négatif `rosetteRingWidth` | 0,5 j |
| **G1 Langage** | Lexique multi-lignes ; analyseur récursif ; `param`, `attr`, `let`, `require`, règles paramétrées, gardes ; résolution des noms et typage **à l'analyse** ; erreurs à ligne ; reprise d'`ExprParser` et d'`Evaluator` | (1) `grammar_doric_temple.txt`, transcrit en `.grammar` sans ses blocs, donne les **mêmes valeurs** pour toutes ses `let`, à 0 ulp, dans le même binaire que l'interprète actuel. (2) Cas négatifs, chacun avec sa ligne exacte : nom inconnu dans une branche **jamais prise** ; primitive non déclarée par `uses` ; arité fausse ; type de paramètre hors domaine | 5-8 j |
| **G2 Noyau** | Formes, repères 2D et 3D, partitions 1D (linéaire, angulaire, radiale), groupe C_n / D_n **extrait de `microarch`**, `replicate`, `declare`, `emit` et `reduce`, instanciation, bornes, puits maillage et région, rapport neutre | (1) **Indépendance** : aucun fichier `shape_grammar_core*` n'inclut d'en-tête `classical_*`, `gothic_*` ni `architecture_*`, vérifié par un test de configuration qui lit les `#include`, et **vu échouer** sur un include ajouté exprès. (2) Les tests de `microarch` passent **sans modification** après l'extraction du groupe. (3) Une grammaire qui applique une primitive `Region` à un `Volume` est refusée à l'analyse. (4) `repeat(10⁶)` est refusé avant toute allocation | 6-10 j |
| **G3 Temple générique (premier client, `Volume`)** | Bibliothèque `solids` + `temple` (krépis, colonne, anneau, prisme, boîte) ; `doric_temple.grammar` : krépis, péristyle (mise en place calculée par la grammaire), entablement en anneau | (1) Temple 6 × 13 : nombre de pièces = degrés + 2(6 + 13) − 4 = 34 colonnes + 1 anneau = **35 + degrés**, prédit avant l'exécution ; chaque pièce fermée (`ValidateMesh` par pièce) ; pieds dans le dessus du stylobate (TE3). (2) **D2** : les GLB d'`opus` pour les 3 monuments ont un `sha256` égal aux références d'avant G3 ; cas négatif d'un ulp vu échouer. (3) Deux dérivations successives donnent des maillages égaux à l'octet | 4-6 j |
| **G4 Rose (second client, `Region`)** | Bibliothèques `regions2d` et `rose` (helpers de R0, compartiment, tête au compas, flèche bornée) ; `rose_wheel.grammar` | **Critères de R1 et R1b repris tels quels** : n ∈ {6, 8, 12, 16, 24}, 2 phases, 2 têtes → 1 contour extérieur et **n + 1 trous** ; différence symétrique avec la rotation de 2π/n < 1e-6 de l'aire ; ≤ 20 000 sommets à n = 12 ; lobes à 1e-9 × Ø. Plus : **même** noyau qu'en G3, sans un seul `if` de domaine dans le noyau (revue du diff) | 5-8 j |
| **R3 (plan des rosaces)** | Inchangé : rugosité, SVG, `cgarchi-cli rose` | Critères de R3 inchangés, alimentés par la sortie de G4 | 1,5 j |

**MVP = G0 à G4, plus R0 et R3** : **23 à 36 j** **[E]**, marge ±50 %. Méthode : addition des lots ;
le langage et le noyau par analogie avec l'interprète actuel (1 258 lignes) et la grammaire de colonne
(1 318 + 280 lignes), les clients par analogie avec R1 et R1b (3 j au plan des rosaces).

**Sortie du MVP.** Un moteur unique, deux grammaires embarquées (temple générique partiel, roue de
rose), la CLI, et la preuve que le même noyau sert un domaine 3D et un domaine 2D.

**Cible** (après le MVP, ordre proposé) :

| Lot | Contenu | Critère principal | Effort **[E]** |
|---|---|---|---|
| G5 | Exposition : `ParameterizedGrammarShape`, entrées `shape.gothic.rose_window` et `shape.classical.grammar_temple`, MCP | Critères de R2 (31 puis 32 formes, covariance, < 50 ms) ; surface `Parameter` existante inchangée | 3-5 j |
| G6 | Micro-architecture : sorte `CurveSet`, `declare`, `reduce … with network`, tubes, solide | `NetworkToJson` égal à l'octet à celui de `gothic_micro_d4_segment.json` et `gothic_micro_c4_pinwheel.json` ; pic mémoire au plafond M20 ≤ 1,05 × la mesure de référence | 5-8 j |
| G7 | Temple complet générique : frise, ornements, fronton, cella in antis et prostyle, plafonds, couverture (terminaux grossiers avec réduction pour les poches) | Pièces fermées ; contacts limités à la liste TE5 étendue ; D2 vérifiée | 10-15 j |
| G8 | Roses R4 et R5 (zones multiples, cadre carré), préréglages en fichiers de paramètres | Critères de R4 et R5 | 6-10 j |
| G9 | R7 à R9 du plan des rosaces, dans le moteur | Critères de R7 à R9 | selon le plan des rosaces |

**Total jusqu’à G8** : **47 à 74 j** **[E]**, marge ±50 %.

**Réserves.**
- **S-1, FMA dans l'évaluateur** : non vérifié sous GCC. Levée par ci-linux en G3 (3). Biais vers
  l'échec.
- **S-2, unification des sortes** : la réduction peut ne pas se laisser exprimer sans cas
  particuliers par domaine. Levée en G4 (revue « aucun `if` de domaine »). Si elle échoue, repli P3.
- **S-3, mémoire de la micro-architecture** : « sans copie supplémentaire » **[H]**. Levée en G6.
- **S-4, effort** : les helpers de R0 et les couplages de `TempleWork` ne sont connus que par les
  en-têtes. Le chiffre est un **minorant** pour G7.

### 5.2 Journal de prédictions

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| G1 | Valeurs des `let` identiques à 0 ulp | Test dans un même binaire | à remplir | | |
| G2 | Tests de `microarch` verts sans modification après l'extraction du groupe | Suite `TEST_cgarchi_gothic_micro*` | à remplir | | |
| G3 | 35 + degrés pièces pour le temple 6 × 13 | Compte de `parts` | à remplir | | |
| G3 | GLB des 3 monuments inchangés | `sha256sum` d'`opus` | à remplir | | |
| G4 | ≤ 20 000 sommets à n = 12 | Compte des anneaux | à remplir | | |
| G4 | Aucun `if` de domaine dans le noyau | Revue du diff | à remplir | | |
| MVP | 23-36 j | Journal des lots | à remplir | | |

---

## 6. Questions à l'utilisateur (avec recommandation par défaut)

| # | Question | Recommandation par défaut |
|---|---|---|
| Q1 | **Sort du plan des rosaces arrêté** : suspendre, réordonner ou garder le module dédié puis migrer ? | **(b) Réordonner** (§4.1). R0 et R3 tout de suite et tels quels ; R1 et R1b deviennent primitives + grammaire, critères repris ; `gothic-rose/v1` n'est pas créé. **(c)** si une rose au catalogue est voulue avant environ 25 j **Décision du 2026-12-18 : (b)**, suivie dans `gothic_rose_windows_implementation.md` |
| Q2 | **Ordre des domaines** | Temple et rose au MVP (sortes les plus différentes), micro-architecture en G6 |
| Q3 | **Un langage unique, ou une famille de dialectes ?** | **Langage unique**, bibliothèques déclarées par `uses` (P2). Famille de dialectes (P3) seulement comme repli si S-2 échoue |
| Q4 | **Extension** | **`.grammar`**, en-tête `grammar <id>/<version>` et `uses …` ; fichiers dans `src/cgarchi/data/` |
| Q5 | **Compatibilité CityEngine** | **Non** : syntaxe inspirée, sémantique propre. La collecte et la réduction n'existent pas en CGA (§1.4) |
| Q6 | **Sortie 2D possible, ou toujours 3D ?** | **2D possible** : sorte `Region`, puits région (SVG, calques), extrusion explicite par une primitive. La rose en a besoin pour R3 |
| Q7 | **Exposition** | CLI dès G3 ; MCP et catalogue en G5, par une seule classe `ParameterizedGrammarShape` et une entrée par grammaire embarquée ; la micro-architecture garde sa page maker |
| Q8 | **Emplacement du noyau** : `cgarchi` ou `cgmesh` ? | **`cgarchi`**, fichiers `shape_grammar_core*` sans dépendance de domaine (critère G2). Le déplacer en `cgmesh` plus tard ne coûte qu'un déplacement, si un autre consommateur apparaît |
| Q9 | **Préréglages des roses** (Paris ouest, Saint-Germain) | **Fichiers de paramètres** JSON plats, étiquetés « restitution approchée », embarqués ; une grammaire dérivée seulement si la structure diffère |
| Q10 | **Grammaire `doric-temple/v1` et `cgarchi-cli temple`** (mode « document ») | Conservés jusqu'à G7, puis retirés au profit de `doric_temple.grammar` ; la décision manquante D-G5 / D-G11 est consignée en G0 **Constat du 2026-12-16** : le txt (`doric-temple/v1`), son interprète et les commandes `temple` et `temple-params` de `cgarchi-cli` sont retirés (décision U-23 de `temple_grammar_plan.md`, document d'exécution §12.9) ; dernier état qui les contient : étiquette `doric-temple-v1-last` (commit `86bcd5a`), hors de l'historique de `main`, qui passe de `3442ad1` à `9d7bc49` sans commit qui contienne les deux voies. Le temple se dérive par `cgarchi-cli grammar doric-temple/v2`, qui n'écrit pas de document `monument/v25`. |
| Q11 | **Grammaire de colonne `grammar/v2`** | **Conservée** ; migration éventuelle (sorte `Profile`) hors de ce plan |
| Q12 | **Surcharge d'attributs par bâtiment** (ancienne piste D) | Hors MVP. `attr` est déjà surchargeable par construction ; un fichier de surcharge viendra après G8 si un besoin apparaît |
| Q13 | **Aléatoire** (variantes stochastiques de la CGA) | Non : déterminisme exigé. Une graine explicite pourra s'ajouter plus tard, sans tirage implicite |

---

## 7. À instruire en `/sota`

- **GML** (Havemann) : disponibilité, licence, sémantique des « fonctions de champ » de style
  (Fig. 5.30-5.33), qui fondent déjà la fenêtre. C'est le précédent le plus proche d'une grammaire
  gothique.
- **Sémantique exacte de la CGA** (Müller et al. 2006, CGA++) : réduction et contexte non local
  (CGA++ a des « formes comme valeurs », `sota_cga_shape_grammars.md` §1 ter.2, cité par l'esquisse
  `hephaisteion.cga`).
- **Grammaires de formes 2D à booléens** (*shape grammars* au sens de Stiny, grammaires de remplages) :
  y a-t-il un formalisme de champs et de réduction déjà décrit ?
- **Procedural Runtime d'Esri** : licence, WASM.

---

## 8. Ce qui n'a pas été examiné

- **Aucune exécution** : ni build, ni tests. Toutes les affirmations de comportement sont des
  lectures de contrats ou des hypothèses.
- **Micro-architecture** :
  - `gothic_microarchitecture.h` lu par ses déclarations (l. 32-677) et par `SymmetrySpec` (l. 121-135) ;
  - `gothic_microarchitecture_plan.md` lu en entier ;
  - `gothic_microarchitecture_implementation.md` (5 133 lignes) lu **par ses titres seulement** ;
  - les `.cpp` (`gothic_microarchitecture*.cpp`, 4 908 lignes) **non lus** ;
  - les schémas `gothic-microarchitecture-v1` et `-network-v1` non lus.
- **Rosaces** : `gothic_rose_windows_feasibility.md` lu en entier, ainsi que ses sources de second
  rang telles qu'il les cite.
- **Fenêtre** :
  - `architecture_gothic*.h` lus par leurs déclarations ;
  - `gothic_tracery_plan.md` lu jusqu'à la partie 1, point 10, puis par ses titres ;
  - `gothic-window-v2.schema` et `gothic-tracery.schema` lus par leur en-tête et le titre du bloc
    `style` ;
  - `parameterized_gothic*.cpp` non lus.
- **Temples** : ce que liste l'ancien document (§2.7), plus rien.
- **Catalogue et maker** : noms des fonctions de catalogue vérifiés ; tests de catalogue et JS de
  maker non relus (comptes repris du plan des rosaces).
- **Non recherché** : un booléen 3D robuste dans `cgmesh` (P1 l'aurait demandé). Son absence n'est
  **pas** établie.

---

## 9. Trace des pistes

| Piste | Statut | Raison |
|---|---|---|
| P1 — formalisme 3D unique | écartée | rose et micro-architecture en boîte noire |
| **P2 — noyau typé multi-sortes + bibliothèques** | **recommandée** | un formalisme, trois domaines, noyau sans domaine |
| P3 — un langage par domaine, infrastructure commune | repli (si S-2 échoue) | triple écriture des partitions, de la symétrie et de la réduction |
| P4 — grammaire génératrice de description JSON | écartée comme socle ; mode micro-architecture dans P2 | ne décrit pas la construction ; la rose n'a pas de format |
| P5 — langage ou moteur existant (CGA/PRT, GML, Lua) | écartée ; GML remontée en `/sota` | ni réduction, ni sortes, ni provenance ; licences et WASM inconnus |
| Ancien document, pistes A à E (temple seul) | remplacées | portée élargie ; A et B-2 deviennent permises pour les temples génériques (D2) ; D n'est plus un préalable (D3) |
