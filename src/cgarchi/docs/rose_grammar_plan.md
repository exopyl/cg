# Grammaire de la rose gothique : premier client 2D du moteur `.grammar` (option b)

**Recette** : `feasibility-analysis` (plugin `devagents`), agent `architect`. **Nature** : analyse seule ; aucun code, aucun commit.
**Base lue** : `a3017dc` + lot R0 non commité (`architecture_gothic_detail.h`, `architecture_gothic.cpp`, deux documents modifiés). Date : 2026-12-18.
**Skills** : `global-context` (règle de mesure), `cpp-specialist` (fait foi), `cmake-patterns`.
**Statut** : plan **validé par l'utilisateur le 2026-12-18** : piste I2, et défauts recommandés de QR-1 à QR-9 (§8) retenus tels quels.

**Statuts** : **[V]** lu, avec `chemin:ligne` ; **[M]** mesuré, avec l'instrument ; **[E]** estimé, avec la méthode et la marge ; **[H]** hypothèse, avec ce qui la confirmerait. Une absence constatée par recherche textuelle est un **minorant**.

**Décision de l'utilisateur (2026-12-18), non rouverte ici** : Q1 de `shape_grammar_feasibility.md` (§4.1, §6), **option (b)**.
- Les géométries de R1 et R1b deviennent des terminaux : compartiment radial, tête plein cintre ou brisée, tête trilobée au compas, tessellation à flèche bornée, région de pierre par `buildGothicStoneRegion`.
- La structure s'écrit en `.grammar` : cadre, œil, couronne de n compartiments, phase, D_n.
- `gothic-rose/v1` n'est pas créé.
- Les critères de R1 et R1b (`gothic_rose_windows_feasibility.md` §5.3) sont repris.
- R0 (fait) et R3 restent tels quels.

Le §2 signale les critères repris que la construction rend **impossibles**, dans l'option B comme dans l'option (b). Ce signalement ne rouvre pas la décision : il demande à l'utilisateur de préciser **où** et **contre quoi** chaque critère se mesure (QR-1 à QR-4).

---

## 1. Cartographie

### 1.1 Ce que le noyau fournit aujourd'hui

| Capacité | État | Référence | Portée pour la rose |
|---|---|---|---|
| Langage : `param` (enum, int, real), `let` dont les fonctions `let`, `require`, règles paramétrées, gardes, `for`, `each`, blocs | réalisé | [V] `temple_grammar_language.md` §3 (EBNF, l. 109-164) | Suffisant pour la structure : compte n, phase par garde ou `if`, choix de tête par énumération |
| Identifiant de grammaire `<nom>/v2` imposé | réalisé | [V] `shape_grammar_core_language.cpp:301`, `shape_grammar_core_language.h:60` | La grammaire s'appellera `rose-roue/v2` ; `/v1` est refusé, comme l'a montré la colonne (K-12) |
| Fonctions du noyau : `min max floor round sqrt` | réalisé, liste fermée | [V] `shape_grammar_core_expr.h:165-167` | **Ni `sin`, ni `cos`, ni `pi`** : la grammaire calcule des angles, pas des coordonnées |
| Repère : translation seule, axes du monde | réalisé | [V] `shape_grammar_core_library.h:59-73` ; spécification §8.1 | Aucune rotation par le noyau |
| Sorte de forme : `std::variant<Volume>` à une seule alternative | réalisé | [V] `shape_grammar_core_library.h:88` ; `FrameOf` fait `std::get<Volume>` (`shape_grammar_core.cpp:362`) ; `Place` construit toujours un `Volume` (`:408`) | Ajouter une sorte touche ces deux sites et le chargeur |
| Puits maillage : `float(double(v) + t)`, un seul arrondi, triangles seulement | réalisé | [V] `shape_grammar_core.h:104-135` | Sert à l'extrusion finale (`sortie = maillage`) |
| Objets de bibliothèque immuables [A-8], liés par `-> a`, passés en arguments positionnels | réalisé | [V] `shape_grammar_core_library.h:24-29`, `shape_grammar_core.cpp:589` | Un secteur construit **une fois**, puis posé n fois |
| Liaison d'ancre interdite dans une boucle ou dans une règle développée plusieurs fois | réalisé | [V] `shape_grammar_core_language.cpp:1646-1651` | **Interdit d'accumuler par chaîne d'objets dans le `for` des compartiments** |
| Contexte de dérivation opaque [A-10], entrée et sortie des bibliothèques | réalisé | [V] `shape_grammar_core.cpp:473` ; `shape_grammar_core_library.h:118-124` ; spécification §8.5 | **Canal de sortie non maillage existant**. Précédent : la colonne et sa `sortie = profil` (`shape_grammar_column.h:73-90`, `ColumnDerivationContext` l. 118-138) |
| Suites (`each`) à charge opaque | réalisé | [V] `shape_grammar_core.cpp:727` ; la charge suit un argument `frame` passé à un symbole (`:428`, `:368`) ; `@ p` la perd (`shape_grammar_core_library.h:66-67`) | Possible, mais pas nécessaire : un `for` sur k suffit |
| Unité `deg` d'argument nommé ; unité `1` arrondie à 1e-9 | réalisé | [V] `shape_grammar_core_library.h:166` ; spécification §5 | Angle transmis en degrés, converti par la bibliothèque |
| Récursion | **interdite** (graphe d'appel acyclique, vérifié au chargement) | [V] spécification §7 | Unités récursives de R4 : dans un terminal, ou déroulées (§5.2) |
| Noms de bibliothèque visibles dans une grammaire : ceux de ses `uses` seulement | réalisé | [V] `shape_grammar_core_language.cpp:920`, `:1072`, `:1278` | Ajouter `rose` au registre ne change rien au chargement des grammaires du temple et de la colonne |
| CLI `cgarchi-cli grammar <id\|fichier> --param k=v --glb <chemin>` | réalisé, GLB seulement, **sans contexte** | [V] `cgarchi-cli/main.cpp:466-544` (registre l. 506-508, `Derive (instance, sink)` l. 521) | Une rose y exige un contexte (§3, I2) |
| Embarquement d'une grammaire | réalisé (`add_custom_command` + `embed_file.cmake`) | [V] `src/cgarchi/CMakeLists.txt:49-84` | Copie du patron de la colonne |
| Indépendance du noyau : aucun en-tête de domaine inclus | réalisé ; seul `mesh.h` | [V] inclusions de `shape_grammar_core*.{h,cpp}` (recherche) | Un test de configuration qui la vérifie n'a **pas** été trouvé (minorant, §9) |

### 1.2 Ce qui manque pour une rose 2D

| Besoin | État | Conséquence |
|---|---|---|
| Puits région 2D à trois calques (pierre, verre, lignes) et règle d'arrondi propre (F-5, `temple_grammar_plan.md:320` : « le puits région devra fixer sa propre règle d'arrondi ») | absent du noyau | À fixer, que le puits soit dans le noyau (I1) ou dans la bibliothèque (I2) : convention RC-3 |
| Sorte ou type de valeur « région » typé par le langage | absent | Seul I1 le crée. En I2, les calques sont invisibles au langage |
| Répétition polaire | absente (ni rotation, ni `sin`/`cos`, ni `polar`) | Angle `φ0 + 360 k / n` calculé par la grammaire ; rotation en `double` par le terminal. C'est la piste B de la tholos (`tholos_grammar_feasibility.md`) |
| Groupe C_n / D_n | absent : `SymmetrySpec` est resté dans `cgarchi::microarch` | [V] `gothic_microarchitecture.h:24`, `:121`. D_n obtenu par construction : secteur symétrique, n copies tournées |
| Réduction « pierre = cadre − ∪ champs » | `emit`/`reduce` absents (F-6, [V] `temple_grammar_plan.md:321`) | Terminal de clôture `rose.pierre`, qui lit les calques du contexte |
| Extrusion explicite | aucun terminal | Terminal `rose.extrusion`, qui émet des pièces dans le puits maillage |
| Sortie SVG | aucune pour une rose. `toSvg` ne prend qu'un `WindowGeometry` | [V] `architecture_gothic_2d_io.h:127`. Lot R3, inchangé |
| Entrée de catalogue pour une grammaire (`ParameterizedGrammarShape`) | absente (recherche : aucune occurrence, minorant) | §5.2, R2 |

### 1.3 Ce qui existe réellement du plan G0-G8 (`shape_grammar_feasibility.md` §5)

| Lot | État constaté | Référence |
|---|---|---|
| G0 (EBNF, signatures de sortes) | EBNF faite, **pour la seule sorte `Volume`** ; aucune signature de sorte | [V] `temple_grammar_language.md` §3 |
| G1 (langage) | **Réalisé en T1**, plus les fonctions `let`. `attr` et `bool` absents (`int 0..1` en tient lieu) | [V] spécification §2-§6 |
| G2 (noyau) | **Partiel** : `Volume`, translation, puits maillage, limites. Absents : partitions, rotation, groupe, `emit`/`reduce`, puits région, rapport neutre (seul existe `GrammarError`) | [V] §1.1 ci-dessus |
| G3 (temple) | **Dépassé** : temple complet en T2-T9, parité sur 140 cas | [V] `temple_grammar_implementation.md` §3-§12 |
| G4 (rose) | non fait (objet de ce plan) | — |
| G5 (exposition) | CLI GLB seulement ; ni MCP de grammaire, ni `ParameterizedGrammarShape` | [V] `cgarchi-cli/main.cpp:496-544` |
| G6-G8 | non faits | — |
| Hors plan G | Colonne migrée en `.grammar` (C0-C4), contrairement au §4.5, qui la disait « conservée » ; objets [A-8] ; contexte [A-10] | [V] `shape_grammar_column.h` ; spécification, en-tête |

Conséquence : les bibliothèques `regions2d` et `rose` et les sortes `Region` / `CurveSet` du §2.2 de `shape_grammar_feasibility.md` n'existent pas. Le noyau actuel ne connaît qu'une sorte, mais il offre deux mécanismes que le plan G ne prévoyait pas, l'objet et le contexte. Avec eux, une sortie non maillage s'écrit **sans toucher au noyau**, ce que fait déjà la colonne.

### 1.4 Briques réutilisables

| Brique | Référence | Emploi |
|---|---|---|
| Primitives de R0 : `circlePathD`, `toPathD`/`fromPathD`, `archOutlineCcw`, `cuspedOculusCcw`, `rosetteVoidContours`, `filletPaths` | [V] `architecture_gothic_detail.h:21-82` | `archOutlineCcw` pour la tête brisée ; `filletPaths` en R5. `circlePathD` est à **pas fixe** (Dt-133) : à ne pas employer pour la rose |
| Arc brisé, cercle inscrit, mouchette | [V] `architecture_gothic_2d.h:78`, `:333`, `:524` | Têtes et motifs |
| `Arc::tessellateAdaptive` (pas angulaire) | [V] `cgmath/geometry.h:274-276` | Base possible ; la flèche bornée (C5) se calcule de la même façon |
| `buildGothicStoneRegion` : booléen unique, garde morphologique, issue de la garde | [V] `architecture_gothic_region.h:104-115` | Cœur de `rose.pierre` |
| `gothicRegionToPolygon2`, `gothicRegionToContours` | [V] `architecture_gothic_region.h:119-122` | Entrée de l'extrusion |
| `extrudeToMesh` (sortie triangulée) | [V] `cgmesh/polygon_extrude.h:7`, `:26` (en-tête seul) | `rose.extrusion` ; le puits exige des triangles |
| `GothicBuildReport` (avertissements, erreurs) | [V] `architecture_gothic.h:152-215` | Rapport de la rose, dans le contexte |
| Clipper2 (vendu, `extern/clipper2`) | [V] `architecture_gothic_detail.h:16` | Booléens et grille |
| Patron « sortie hors puits par contexte » | [V] `shape_grammar_column.h:73-90`, `:118-138` | Patron de I2 |
| Patron « paramètres en texte au `max_digits10` » | [V] `shape_grammar_column.h` (`ColumnProfileParameters`, K-4) | Hôte de R2 |

### 1.5 Contraintes héritées (inventaire par les déclarations)

- **Repère canonique Ø 200 et grille de 1/128** : la grille n'est pas covariante avec l'échelle [V] `architecture_gothic_region.h:50-56`. Elle fixe la précision de **toute** mesure faite sur la région (§2).
- **Identifiant `<nom>/v2`** [V] `shape_grammar_core_language.cpp:301`.
- **Récursion interdite** [V] spécification §7. **Ancre jamais liée dans une boucle** [V] `shape_grammar_core_language.cpp:1646-1651`.
- **Le placement `@` perd la charge d'une suite** [V] `shape_grammar_core_library.h:66-67`. Sans effet si l'angle passe en argument nommé.
- **Contexte** : pointeur valide pendant l'appel seulement ; aucun état gardé par la bibliothèque [V] `shape_grammar_core_library.h:119-124`. Sans contexte, une bibliothèque qui accumule ne peut rien produire.
- **Seuils absolus** (`GothicFeatureThresholds`) [V] `architecture_gothic.h:68-91`. Calcul canonique, mise à l'échelle ensuite.
- **FMA sous `ci-linux`** : rotation par `cos`/`sin` dans le terminal, donc **tolérance** dans tous les tests de symétrie.
- **CMake** : `file(GLOB …)` [V] `src/cgarchi/CMakeLists.txt:11-12`. C'est contraire à `cmake-patterns` et déjà en dette. Les nouveaux `.cpp` sont pris sans changement ; seul l'embarquement de la grammaire ajoute un bloc (l. 68-84, à copier).
- **Catalogue figé** : 30 formes, 29 liaisons, 2 formes gothiques [V] `test/tu_cggraph_nodes_shapes.cpp:161-177`.

### 1.6 Charge

L'opération la plus fréquente est le **`Regenerate` interactif** (curseur du maker). Sous I2, une dérivation se déroule ainsi :
1. Instanciation : paramètres en texte, puis `double`.
2. Construction d'un secteur : un objet.
3. n appels `rose.pose`, qui font chacun une rotation et un ajout au calque, soit **O(n·m)** pour m sommets par secteur.
4. Un booléen Clipper2 sur n + 2 anneaux, en O(V log V) [E].
5. Une extrusion.

Le surcoût propre à la grammaire a été mesuré sur la colonne : **environ 35 µs par dérivation** [V] `column_grammar_implementation.md` §4, ligne C3. Il est négligeable devant le booléen.

**Structure écartée par la charge** : accumuler les anneaux par une chaîne d'objets (`-> acc` à chaque compartiment). Elle est interdite dans une boucle (§1.5), et elle serait quadratique : chaque terminal copie l'objet reçu, comme `colonne.bloc` (`shape_grammar_column.h:58-61`).

Ordre de grandeur des anneaux 2D à n = 12 [E] (script `counts.py`, cadre et œil arrondis à un multiple de n, tête plein cintre) :

| Flèche relative au diamètre (C5) | 1e-3 | 2e-4 | 5e-5 | pas fixe de 1° (référence) |
|---|---|---|---|---|
| Sommets 2D, n = 12 | ≈ 250 | ≈ 500 | ≈ 950 | ≈ 2 900 |

---

## 2. Critères repris : ce que la construction rend impossible

Ces défauts valent **pour l'option B comme pour (b)**. Ils viennent de l'étude de la rose, pas de la grammaire. La décision les reprend « tels quels » ; il faut donc préciser leur instrument avant RG2 (§8).

| Critère | Défaut | Mesure | Proposition (défaut recommandé) |
|---|---|---|---|
| **R1 (b)** : différence symétrique entre la région et sa rotation de 2π/n < 1e-6 × aire du disque | Sur la **région accrochée à la grille de 1/128**, l'arrondi des sommets donne à lui seul ≈ 0,002 unité² par unité de périmètre. Pour une roue à n = 12, dont le périmètre total est ≈ 2 900 [E], cela fait **≈ 4,6 unités², pour un seuil de 0,031** (×150). Le cadre seul donne déjà ≈ 1,36. Le critère est impossible par construction | [E] simulation `symdiff.py` (arrondi au 1/128, cercles alignés sur n, aire entre polylignes appariées). Ce n'est pas Clipper2 lui-même | **(b1)** même seuil de 1e-6 × aire du disque, mais mesuré sur le **calque des champs en `double`**, avant le booléen. Le secteur unique est tourné : l'écart attendu est de ≈ 1e-13 en relatif [E]. **(b2)** sur la région finale, différence ≤ périmètre total × 1/128 |
| **R1 (c)** : n = 0, 1, 2 ou diamètre non fini → `InvalidParameter` | En grammaire, ces valeurs sont refusées à l'instanciation en `parametre-domaine` ou `parametre-type` (spécification §6, §9). Aucune `GothicBuildError` n'existe à ce niveau | [V] spécification §9 | Garder le critère **au point d'entrée C++** `DeriveRose`. Celui-ci traduit les catégories d'instanciation en `GothicBuildError::InvalidParameter`, avec le nom du paramètre (convention RC-6) |
| **R1 (c)** : largeur de membre nulle → `RegionRepaired` enregistré | Selon sa déclaration, `RegionRepaired` signifie « l'assemblage de niveau 0 avait un défaut ; la région est faite d'un seul booléen ». La rose **est** un booléen unique par construction : ce code ne peut jamais y apparaître | [V] `architecture_gothic.h:166` | Attendre l'issue de la garde : `MorphologicalGuard`, `GuardClosingFallback` ou `GuardInsufficient` / `RegionInvalid`, **nommée** dans le rapport |
| **R1 (d)** : ≤ 20 000 sommets à n = 12, « contre ≈ 40 000 au pas fixe de 1° » | L'unité n'est pas dite. Au pas de 1°, les anneaux 2D comptent ≈ 2 900 sommets [E], pas 40 000. La référence ne se retrouve que pour le maillage, ou pour d'autres têtes. Compté en 2D, le critère est toujours vrai (≈ 250 à 950) et ne discrimine rien | [E] `counts.py` | Nommer l'instrument : **sommets des anneaux 2D** (prédiction dans [200 ; 1 500]) et, à part, sommets du maillage extrudé |
| **R1b (a)** : écart des sommets de lobe à leur cercle < 1e-9 × Ø | Faisable sur le calque `double` seulement. Après accrochage, l'écart va jusqu'à ≈ 2,8e-5 × Ø | [E] demi-diagonale du pas (1/128 / √2) divisée par 200 | Mesurer sur le calque des champs (même point de mesure que b1) |
| **R3 (c)** : aire pierre + aire verre = aire du disque à 1e-6 près | Contre πR², le cadre tessellé a un déficit relatif de ≈ (4/3)·f/R ≈ 2,7e-3 pour une flèche de 1e-3 × Ø. Le critère est impossible si « disque » veut dire πR² | [E] polygone régulier inscrit | Référent : **l'aire du cadre tel que tessellé**. La somme est alors quasi exacte, en arithmétique entière dans Clipper2 |

Trois de ces défauts relèvent de la cause **2** (instrument biaisé ou non nommé : R1 b, R1 d, R3 c). Règle de méthode qui en découle : *un critère métrique nomme son point de mesure (calque `double` ou région accrochée à la grille) et son référent exact.*

---

## 3. Pistes d'intégration de la sortie 2D

### I1 — Sorte `Region` et puits région dans le noyau partagé

- **Principe** : ajouter `Region` à `Shape`, puis `emit <calque>` / `reduce <calque> with P`, des signatures de sorte pour les terminaux et un puits région dans `Derive`. C'est le §2.2-2.3 de `shape_grammar_feasibility.md`.
- **Ancrages** : `shape_grammar_core_library.h:88` ; `shape_grammar_core.cpp:362`, `:408` ; chargeur (typage) ; amendement de la spécification (nouveaux mots réservés, nouvelles catégories) ; `Derive` (nouveau puits).
- **Trade-offs** :
  - Bénéfice : typage au chargement (`rose.pierre` appliqué à un `Volume` refusé), calques visibles du langage, base pour un second client 2D (fenêtre gothique en grammaire, `CurveSet` de la micro-architecture et de R8).
  - **Risque sur les parités** : le chemin `Volume` est touché (`FrameOf`, `Place`). L'identité au bit du temple (140 cas) et de la colonne (7 040 cas) se conserverait si la branche `Volume` reste inchangée **[H]**. Les instruments de référence existent pour le confirmer. Coût : les rejouer, et une décision de l'utilisateur sur l'amendement, comme pour A-8 et A-10.
  - Nouveaux mots réservés (`emit`, `reduce`) : une grammaire externe qui les emploie comme noms casserait.
  - Tholos : **aucun gain**, puisqu'elle est 3D.
  - Coût **+4 à +7,5 j-dev** au-dessus de I2 [E] (§4).

### I2 — Puits région propre à la bibliothèque `rose`, par le contexte [A-10] (**recommandée**)

- **Principe** :
  - Une bibliothèque `rose` (`shape_grammar_rose.{h,cpp}`) et un module de géométrie pure (`gothic_rose.{h,cpp}`), testable sans grammaire.
  - Un `RoseDerivationContext` porte trois calques en `double`, dans le repère canonique Ø 200 : `cadre`, `champs` (vides), et après réduction `pierre` et `verre`. Il porte aussi le rapport `GothicBuildReport`, l'échelle et le compte de sommets. Les lignes se déduisent de la pierre.
  - Le noyau n'est **pas** modifié.
  - Polaire : la grammaire calcule `φ0 + 360 k / n` (unité `deg`) ; le terminal tourne en `double`.
  - Instanciation : `rose.compartiment(...) -> s` une fois, hors boucle, puis `for k ... : rose.pose(s) { angle = ... deg }`.
  - Réduction : `rose.pierre` appelle `buildGothicStoneRegion` une fois.
  - Extrusion : `rose.extrusion`, sous la garde `sortie == "maillage"`, émet dans le puits maillage.
- **Ancrages** : patron de la colonne (contexte, `sortie`) ; patron de la tholos (angle calculé par la grammaire) ; §1.4.
- **Trade-offs** :
  - **Risque nul sur les parités du temple et de la colonne** : aucun fichier `shape_grammar_core*` n'est modifié. C'est vérifiable par `git diff --stat` (prédiction RG2).
  - Coût le plus bas.
  - Contre : les calques sont un contrat de bibliothèque, pas du langage. Une grammaire peut appeler `rose.pierre` deux fois ou jamais. On s'en garde comme pour `colonne.resultat` (Dt-55) : refus à l'exécution et contrôle de l'hôte.
  - Réemploi par un autre domaine : par copie du patron, pas par partage.
  - `cgarchi-cli grammar` doit fournir le contexte quand la grammaire déclare `uses rose` (`GrammarTree::uses`, [V] `shape_grammar_core_language.h:225`).
- **Le contrat est fait pour être relevé dans le noyau** (vers I1) : la règle d'arrondi RC-3 et les noms de calques sont écrits comme si le puits était dans le noyau.

```mermaid
flowchart TD
    subgraph noyau [shape_grammar_core* : inchangé]
        L[LoadGrammar / Instantiate / Derive]
        MS[MeshSink]
        CX[contexte std::any, A-10]
    end
    subgraph rose [cgarchi : nouveaux fichiers]
        G[data/grammar_rose_wheel.grammar<br/>rose-roue/v2]
        LIB[shape_grammar_rose.h/.cpp<br/>bibliotheque rose, DeriveRose,<br/>RoseDerivationContext]
        GEO[gothic_rose.h/.cpp<br/>fleche bornee, compartiment,<br/>tete au compas, rotation double]
        P[parameterized_gothic_rose.h/.cpp<br/>R2]
    end
    R0[architecture_gothic_detail.h<br/>architecture_gothic_2d.h]
    REG[architecture_gothic_region<br/>buildGothicStoneRegion]
    EX[cgmesh extrudeToMesh]
    G --> L
    LIB --> L
    L -- appels de terminaux --> LIB
    LIB -- calques cadre, champs, pierre, verre, rapport --> CX
    LIB --> GEO --> R0
    LIB --> REG
    LIB -- sortie = maillage --> EX --> MS
    P --> LIB
    CLI[cgarchi-cli grammar / rose] --> LIB
```

### I3 — Hybride : I2 pour la sortie 2D, plus rotation et `sin`/`cos` dans le noyau

- **Principe** : opérateurs polaires communs (`@ … rot θ`, `sin`, `cos`, `pi`) au profit de la tholos et de la rose.
- **Trade-offs** :
  - Une rotation du **repère** n'agit que sur les pièces du **puits maillage**. Les calques 2D du contexte ne sont pas des formes du noyau, et le noyau ne les transforme pas. La rose n'y gagne donc **rien**, sauf à faire aussi I1.
  - Pour la tholos, c'est sa piste A ou C, déjà instruite (`tholos_grammar_feasibility.md` §3).
  - Le puits maillage serait modifié pour les pièces tournées (règle F-5). Le risque au bit se borne si la branche sans rotation reste identique **[H]**.
  - `sin` dépend de la libm, d'où des tolérances entre plateformes.
  - Coût +2 à +3,5 j-dev [E].
- **Verdict** : hors du périmètre de la rose. À décider avec la tholos.

### I4 — Rose en client maillage seul (pour mémoire)

- **Principe** : chaque compartiment extrudé émis comme une pièce, sans 2D.
- **Verdict** : **écartée**. Elle perd R3 (SVG, rugosité : il faut les anneaux), et « pierre = cadre − ∪ champs » ne se fait pas pièce par pièce sans booléen 3D.

### Tableau comparatif

| Piste | Noyau modifié | Risque sur les parités temple / colonne | Réemploi tholos | Réemploi 2D futur | Surcoût par rapport à B (MVP restant) [E] | Décision |
|---|---|---|---|---|---|---|
| I1 | oui (sorte, langage, puits) | moyen, couvert par les instruments existants | nul | fort | +4,5 à +9,5 j-dev | différée, sur déclencheur |
| **I2** | **non** | **nul** (vérifiable) | patron d'angle commun | par copie ; contrat relevable | **+0,25 à +2 j-dev** | **recommandée** |
| I3 | oui (repère, puits) | faible à moyen | fort | nul pour la rose | I2 + 2 à 3,5 j-dev | renvoyée à la tholos |
| I4 | non | nul | nul | nul | — | écartée |

**Recommandation : I2.**
- **Contre I1** : son seul gain pour la rose est le typage des calques. Il coûte 4 à 7,5 j-dev de plus, plus un cycle d'amendement de la spécification, pour un client unique. La règle « pas de construction sans client » (F-6) s'applique.
- **Contre I3** : la rotation du noyau n'atteint pas les calques 2D.
- **Contre I4** : elle perd la sortie 2D, qui est une fin en soi (R3).

**Déclencheurs de relevage vers I1**, à inscrire au registre : un second client 2D (fenêtre gothique en grammaire, tracé au compas de R8 s'il exige `CurveSet`), ou un défaut d'usage des calques constaté (`rose.pierre` absent ou répété dans une grammaire réelle).

---

## 4. Réestimation du surcoût de (b)

**Méthode.** Décomposition par lot. Chaque poste est comparé à son équivalent du plan B (`gothic_rose_windows_feasibility.md` §5.3 : R1 2 j, R1b 1 j, R2 1,5 j, R3 1,5 j, soit 6,0 j-dev restants, R0 fait). Les postes propres à la grammaire sont estimés par analogie avec la bibliothèque `colonne` (≈ 940 lignes pour ≈ 11 terminaux, [M] `wc -l`) et `temple` (≈ 850 lignes). Marge ±50 %, celle du plan de la rose : la géométrie est nouvelle et dépend de conventions non arrêtées.

| Poste | B | (b), piste I2 | Écart |
|---|---|---|---|
| Contrat de la bibliothèque, critères précisés (§2), conventions RC | (dans R1) | RG0 : 0,25-0,5 | +0,25 à +0,5 |
| Géométrie de R1 (flèche bornée, compartiment, rotation, cadre aligné) | 2 (y compris `RoseDescription` et validateur) | RG1 : 1,25-1,5 (sans `RoseDescription` : paramètres et `require` les remplacent) | −0,75 à −0,5 |
| Bibliothèque `rose`, grammaire, contexte, `DeriveRose`, traduction des erreurs (RC-6), embarquement CMake, contexte dans `cgarchi-cli grammar`, tests au niveau grammaire | — | RG2 : 0,75-1,25 | +0,75 à +1,25 |
| R1b, tête trilobée | 1 | RG3 : 1-1,25 (une valeur d'énumération et un terminal) | 0 à +0,25 |
| R2, catalogue (enveloppe dédiée) | 1,5 | RG4 : 1,5-1,75 (paramètres en texte, K-4) | 0 à +0,25 |
| R3 | 1,5 | 1,5-1,75 (lecture du contexte par `cgarchi-cli rose`) | 0 à +0,25 |
| **Total restant** | **6,0** | **6,25-8,0** | **+0,25 à +2,0 j-dev** (+4 à +33 %) |

- **Avec R0 (fait, 0,5 j)** : MVP B 6,5 contre MVP (b)-I2 **6,75 à 8,5 j-dev** [E], ±50 %.
- **Variantes** :
  - R2 générique (`ParameterizedGrammarShape`) au lieu d'une enveloppe dédiée : +1,5 à +3 j-dev.
  - I1 au lieu de I2 : +4 à +7,5 j-dev.
- **Pourquoi l'écart avec le §4.1 de `shape_grammar_feasibility.md` (« +15 à 20 j »)** : cette estimation comptait la construction de G0-G2 (langage, chargeur, dérivation : 12 à 20 j au §5.1). Ces lots sont faits, et deux mécanismes non prévus (objets, contexte) rendent la sortie 2D possible sans noyau. Le nouveau chiffre est une réestimation, pas une mesure.
- **En jours calendaires** [E, confiance faible] : le calibrage observé sur T0-T9 est d'environ **0,5 jour calendaire par lot avec sa revue** [V] `column_grammar_feasibility.md:193-200`. Six lots (RG0 à RG4, R3) donnent ≈ 3 jours calendaires, de 2 à 4,5 avec la marge de ±40 %. C'est un **minorant** : le temple traduisait une voie existante avec ses instruments de référence, alors que la rose crée une géométrie qui attend des décisions de convention (C2, C4, C5, QR-1 à QR-4).

---

## 5. Plan incrémental provisoire (option b, piste I2)

> **État au 2026-12-19 : MVP livré** (R0, RG0 à RG4, R3), journal et mesures dans
> `gothic_rose_windows_implementation.md` §1.1 à §1.15. Suites : R4 et au-delà (§5.2).

**Règles communes.**
- Chaque lot passe par `developer`, puis `/code-review`. Le journal est tenu dans `gothic_rose_windows_implementation.md` §2, le registre au §3, la dette en §4 (à reporter dans `debt_cgarchi.md`).
- **Base citée** : `a3017dc` + R0, puis le commit de R0 dès qu'il existe (les commits sont amendés : citer un parent stable).
- **Contrôle de non-régression à chaque lot** : suites de référence du temple et de la colonne vertes **sans modification** ; `git diff --stat` sur `src/cgarchi/shape_grammar_core*` : 0 ligne.

### 5.1 Lots

| Lot | Contenu | Critère d'acceptation (falsifiable) | Effort [E] |
|---|---|---|---|
| **RG0** Contrat | Réponses à QR-1 à QR-9. Contrat écrit de la bibliothèque : terminaux, clés nommées et unités, formes admises, `RoseDerivationContext`, refus et catégories, comportement sans contexte. Conventions RC-1 à RC-7 et C2, C4, C5 proposées au registre. Critères R1 et R1b réécrits avec leur point de mesure (§2) | Une revue indépendante dérive à la main `rose-roue/v2` pour n = 12, avec les deux phases, depuis l'EBNF existante et le contrat, **sans construction hors langage** (pas de rotation de repère, pas de `sin`). Sinon, le contrat est à reprendre | 0,25-0,5 j |
| **RG1** Géométrie de R1 (C++ pur, sans grammaire) | `gothic_rose.{h,cpp}` : arc et cercle à flèche bornée (C5) ; cercle de cadre et d'œil à N multiple de n, aligné sur la phase (RC-2) ; compartiment radial (C2), tête plein cintre ou brisée (`archOutlineCcw`), symétrique par rapport à son axe ; rotation d'anneaux en `double` ; validation des entrées avant tout appel aux primitives à bornage silencieux (Dt-132) | (1) Flèche mesurée ≤ C5 sur chaque arc émis ; cas négatif : flèche C5/2 imposée au test, vue rouge. (2) Compartiment symétrique par réflexion d'axe à 1e-12 × Ø (anneau `double`). (3) N(cadre) % n == 0 pour n ∈ {6, 8, 12, 16, 24}. (4) Diamètre non fini, n < 3, largeur négative : `std::invalid_argument` avant toute primitive. **Exclu nommément** : les lobes tangents par construction (`architecture_gothic.h:40-42`), comme en R1 | 1,25-1,5 j |
| **RG2** Structure de R1 en grammaire | `shape_grammar_rose.{h,cpp}` : bibliothèque `rose` (`cadre`, `oeil`, `compartiment` → objet `rose.secteur`, `pose`, `pierre`, `extrusion`) ; `data/grammar_rose_wheel.grammar` (`rose-roue/v2`, paramètre `sortie enum { region, maillage }`) embarquée ; `DeriveRose` (traduction RC-6) ; contexte fourni par `cgarchi-cli grammar` si `uses rose` | **Critères R1 repris, avec leur point de mesure (§2)** : (a) n ∈ {6, 8, 12, 16, 24} × 2 phases × 2 têtes : `ValidateContours` sans défaut, 1 contour extérieur, **n + 1** trous. (b1) Différence symétrique entre le calque `double` des champs et sa rotation < 1e-6 × aire du disque ; (b2) région finale ≤ périmètre × 1/128. (c) n = 0, 1, 2 et diamètre non fini → `InvalidParameter` par `DeriveRose` ; membre nul → issue de garde nommée (QR-2). (d) Sommets 2D à n = 12 dans la plage prédite. **Plus** : 0 ligne de `shape_grammar_core*` modifiée ; références du temple et de la colonne vertes ; `rose.pierre` répété → refus `primitive` nommé, et `rose.pierre` absent → `ConstructionFailed` par `DeriveRose` (RF-7 du contrat), chacun **vu rouge** sur une grammaire de test ; sans contexte → refus nommé | 0,75-1,25 j |
| **RG3** R1b | Tête trilobée au compas : valeur `trilobee` de l'énumération `tete`, géométrie dans `gothic_rose`, convention C1 au registre | **Critères R1b repris** : (a) lobes à < 1e-9 × Ø de leur cercle, **sur le calque `double`** ; (b) tangence à l'arc de tête < 1 pas de grille ; (c) critères RG2 (a), (b1) et (b2) inchangés avec cette tête ; (d) compartiment trop étroit → `FeatureDropped` nommé et tête simple | 1-1,25 j |
| **RG4** R2, catalogue | `ParameterizedGothicRose` (enveloppe dédiée, QR-5) : paramètres plats (Diameter, Count, Phase, Head, Eye ratio, Member width, Extrusion), traduits en `GrammarParameters` au `max_digits10` (patron K-4) ; entrée `shape.gothic.rose_window` ; annotation `ShapeNotes` ; tests de catalogue | **Critères R2 repris** : (a) `CatalogShapes ().size () == 31`, 30 liaisons, identifiants uniques, tests **rouges avant** l'annotation ; (b) matrice par paires sur les 7 paramètres : maillage strict ou erreur nommée ; (c) covariance : régions à Diameter 200 et 9,6 égales après mise à l'échelle à 1e-9 relatif (accrochage en canonique, RC-3) ; (d) `Regenerate` à n = 12 < 50 ms (banc natif), dont la part de la grammaire mesurée à part | 1,5-1,75 j |
| **R3** | Inchangé : rugosité, SVG des trois calques, `cgarchi-cli rose svg\|roughness`, alimentés par `RoseDerivationContext` | Critères R3 inchangés. Référent de (c) précisé : aire du cadre tessellé (QR-4) | 1,5-1,75 j |

Esquisse de la grammaire de RG2, en pseudocode : les clés et les noms sont à fixer en RG0.

```text
grammar rose-roue/v2
uses rose
param n int 3..48 = 12 "compartiments"
param phase enum { vide_sur_axe, rayon_sur_axe } = vide_sur_axe "M6"
param tete enum { plein_cintre, brisee, trilobee } = plein_cintre "R1, R1b"
param sortie enum { region, maillage } = region "calques seuls, ou extrusion en plus"
let pas = 360 / n
let phi0 = if phase == "vide_sur_axe" then 90 else 90 + pas / 2   # RC-1
axiom Rose
Rose --> {
    rose.cadre { compte = n 1 ; phase = phi0 deg }
    rose.oeil { rayon = oeil ratio ; compte = n 1 ; phase = phi0 deg }
    rose.compartiment(tete) { compte = n 1 ; membre = membre ratio ; ... } -> s
    for k in 0 .. n - 1 : rose.pose(s) {
        angle = phi0 + pas * k deg
    }
    rose.pierre
    Cloture
}
Cloture : sortie == "maillage" --> rose.extrusion { epaisseur = e m ; diametre = d m }
```

### 5.2 Ce que deviennent R2 et R4 à R9

| Lot | Sous (b), piste I2 |
|---|---|
| **R2** | Enveloppe **dédiée** `ParameterizedGothicRose` sur la grammaire embarquée (patron de la colonne : `BuildClassicalColumnMesh` dérive sa grammaire). `ParameterizedGrammarShape` générique est différée. Elle demande une traduction des `param` en `Parameter` (bornes réelles de type `-1e300..1e300`, inutilisables dans une interface ; pas de `bool`) et un crochet de contexte par grammaire. Déclencheur : une seconde grammaire au catalogue (tholos ou temple générique) |
| **R4** zones multiples, Paris ouest | Règles : zones = symboles, rayons = `let`. Terminal d'arcature. **La récursion est interdite** : l'unité récursive de fenêtre devient soit un terminal `rose.unite(profondeur)` sur `collectUnitVoids` extrait (grain grossier), soit des symboles déroulés à profondeur 2. Préréglage : fichier de paramètres plat, étiqueté « restitution approchée » |
| **R5** cadre carré, Saint-Germain | Terminal `rose.cadre_carre` ; écoinçons par `filletPaths` ; positions des motifs calculées par la grammaire (quatre coins, sans trigonométrie) |
| **R5b** | Terminal de cadre en arc brisé (`buildArch`) |
| **R6** | `gothic-rose/v1` **non créé**. Préréglages en paramètres plats embarqués ; une grammaire dérivée seulement si la structure diffère (Q9 de `shape_grammar_feasibility.md`) |
| **R7** | Terminal d'extrusion profilée par niveau de membre ; il lit des calques par niveau (le contrat de RG0 doit prévoir l'étiquette de niveau par champ) |
| **R8** | Le tracé au compas d'un douzième peut s'écrire avec des **ancres** (points d'intersection en champs `num`, liaison unique hors boucle), puis une rotation du secteur **[H]** : à confirmer sur la fig. 12 de la Sainte-Chapelle. Sinon, déclencheur de I1 / `CurveSet` |
| **R9** | Inchangé (garde d'export du maker) |

### 5.3 Journal de prédictions (à ajouter au §2 de `gothic_rose_windows_implementation.md`)

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| Étude (b) | Surcoût de (b) : +15 à 20 j (`shape_grammar_feasibility.md` §4.1) | réestimation par lots (§4) | +0,25 à +2 j-dev [E] | −13 à −19,75 j | — (réestimation, pas une mesure : G0-G2 réalisés entre-temps) |
| Étude (b) | R1 (b) tenable à 1e-6 × aire du disque sur la région | simulation `symdiff.py` | ≈ 4,6 unités² contre 0,031 [E] | ×150 | 2 : instrument biaisé (grille de 1/128 incluse dans la mesure) |
| Étude (b) | R1 (d) : « ≈ 40 000 au pas fixe de 1° » | compte `counts.py` (anneaux 2D) | ≈ 2 900 [E] | unité indéfinie | 2 : instrument non nommé |
| Étude (b) | R1 (c) : `RegionRepaired` attendu | lecture de la déclaration | impossible par construction [V] `architecture_gothic.h:166` | — | 1 : affirmation sur l'existant non vérifiée |
| Étude (b) | R3 (c) : somme des aires = aire du disque à 1e-6 | déficit d'un polygone inscrit | ≈ 2,7e-3 contre πR² [E] | ×2 700 | 2 : référent non nommé |
| RG1 | Flèche ≤ C5 sur tout arc ; N(cadre) % n == 0 | test, cas négatif vu rouge | — | — | — |
| RG2 | 0 ligne de `shape_grammar_core*` modifiée | `git diff --stat` | — | — | — |
| RG2 | Références du temple et de la colonne vertes sans modification | `TU` filtré | — | — | — |
| RG2 | n + 1 trous sur 20 cas | test | — | — | — |
| RG2 | (b1) < 1e-6 × aire du disque sur le calque `double` ; (b2) ≤ P × 1/128 | test | — | — | — |
| RG2 | Sommets 2D à n = 12 dans [200 ; 1 500] pour C5 ∈ [5e-5 ; 1e-3] × Ø | compte des anneaux | — | — | — |
| RG2 | Surcoût grammaire < 0,1 ms par dérivation (colonne : ≈ 35 µs) | banc | — | — | — |
| RG3 | Lobes < 1e-9 × Ø sur le calque `double` | test | — | — | — |
| RG4 | `Regenerate` < 50 ms à n = 12 | banc natif | — | — | — |
| RG4 | Covariance à 1e-9 relatif | test | — | — | — |
| R3 | Ps des parties pleines de la rose RG4 dans [1,556 ; 1,980] | instrument R3 | — | — | — |
| MVP | 6,25-8 j-dev restants (≈ 3 jours calendaires, de 2 à 4,5) | journal des lots | — | — | — |

---

## 6. Réserves

| # | Réserve | Sens du biais | Condition de levée |
|---|---|---|---|
| RS-1 | Simulation de §2 en arrondi au plus proche, hors Clipper2 (accrochage, retrait des colinéaires) | ordre de grandeur sûr ; valeur à ±50 % | Mesure en RG2 avec Clipper2 |
| RS-2 | FMA sous `ci-linux` dans la rotation `cos`/`sin` des terminaux | les tests au bit échoueraient ; les tests à tolérance, non | Tolérances partout ; lire le passage de `ci-linux` après RG2 |
| RS-3 | Effort : géométrie nouvelle, conventions C1, C2, C4, C5 non arrêtées | **minorant** | Fin de RG1 : réestimer RG2 à R3 |
| RS-4 | Sans contexte, la rose ne produit rien ; d'autres hôtes (MCP, opus) n'ont pas été lus | inconnu | **Levée en RG2** [V] : seule la CLI dérive une grammaire tierce ; le serveur MCP passe par elle (`gothic_rose_windows_implementation.md` §1.4) |
| RS-5 | `extrudeToMesh` produit-il seulement des triangles sur une région à trous ? Lu par l'en-tête seulement | refus `primitive` possible | **Levée en RG2** [M] : triangles seulement ; le refus reste écrit dans `rose.extrusion` |

---

## 7. Conventions à arrêter (registre) et dettes prévues

| # | Convention proposée | Lot |
|---|---|---|
| RC-1 | Angles mesurés depuis +X, sens direct ; axe vertical à 90°. « Vide sur l'axe » : compartiment 0 centré à 90° ; « rayon sur l'axe » : 90° + 180°/n | RG0 |
| RC-2 | Cercles de cadre et d'œil tessellés à N = multiple de n ≥ N(C5), premier sommet à φ0 | RG1 |
| RC-3 | Règle d'arrondi du puits région (réponse à F-5) : anneaux en `double` dans le repère canonique Ø 200 ; **un seul** accrochage, à la grille de 1/128 dans `rose.pierre` ; mise à l'échelle `D / 200` en `double` après l'accrochage ; `float` seulement au puits maillage | RG0 |
| RC-4 | Secteur construit une fois (objet `rose.secteur`), posé n fois par rotation ; D_n obtenu par symétrie du secteur, sans opérateur de groupe | RG0 |
| RC-5 | Angle transmis en `deg`, calculé par la grammaire (cohérent avec la piste B de la tholos) | RG0 |
| RC-6 | `DeriveRose` traduit `parametre-inconnu`, `parametre-type`, `parametre-domaine` et `contrainte` en `GothicBuildError::InvalidParameter`, avec le nom du paramètre ; les autres catégories en `ConstructionFailed`, avec le motif | RG2 |
| RC-7 | Déclencheurs de relevage vers I1 (§3) | RG0 |
| C2, C4, C5 | Repris du registre de la rose ; C5 arrêtée avec la mesure du nombre de sommets | RG1 |

Dettes prévues : critères R1 et R3 précisés (§2) ; `cgarchi-cli grammar` qui fournit un contexte par bibliothèque, au cas par cas ; `ParameterizedGrammarShape` différée ; calques non typés par le langage (I2) ; absence d'un test qui vérifie l'indépendance du noyau (à confirmer, §9).

---

## 8. Questions bloquantes pour l'utilisateur (avec défaut recommandé)

| # | Question | Défaut recommandé | Bloque |
|---|---|---|---|
| QR-1 | R1 (b), impossible sur la région accrochée à la grille (§2) | **(b1)** même seuil, mesuré sur le calque `double` des champs, **et (b2)** région finale ≤ périmètre × 1/128 | RG2 |
| QR-2 | R1 (c) : codes attendus | `InvalidParameter` par `DeriveRose` (RC-6) ; membre nul : issue de garde nommée au lieu de `RegionRepaired` | RG2 |
| QR-3 | R1 (d) : unité du compte de sommets | Anneaux 2D (prédiction [200 ; 1 500]) ; maillage rapporté à part | RG2 |
| QR-4 | R3 (c) : référent « aire du disque » | Aire du cadre tel que tessellé | R3 |
| QR-5 | R2 : enveloppe dédiée ou `ParameterizedGrammarShape` | **Enveloppe dédiée**, générique différée | RG4 |
| QR-6 | Piste de sortie 2D | **I2** ; I1 sur déclencheur ; I3 renvoyée à la tholos | RG0 |
| QR-7 | Angle en `deg` calculé par la grammaire, ou indices k et n transmis au terminal | `deg` (RC-5) | RG2 |
| QR-8 | Identifiant et fichier | `rose-roue/v2`, `data/grammar_rose_wheel.grammar` | RG2 |
| QR-9 | `cgarchi-cli grammar` accepte-t-il la rose (GLB extrudé) ? | Oui ; le SVG reste dans `cgarchi-cli rose` (R3) | RG2 |

---

## 9. Ce qui n'a pas été examiné

- **Aucune exécution** : ni build, ni tests. Les seuls calculs sont deux scripts Python d'estimation (`symdiff.py`, `counts.py`), qui sont des approximations et non Clipper2.
- `architecture_gothic.cpp` : corps des primitives de R0 non relus (contrats de `architecture_gothic_detail.h` seulement).
- `parameterized_gothic*.cpp`, `gothic_parametric_catalog.cpp`, JS du maker, MCP (`cgarchi_mcp.py`), `opus` : non lus. Les hôtes de `Derive` autres que `cgarchi-cli` n'ont pas été inventoriés.
- `shape_grammar_core_language.cpp` lu par extraits (l. 245-320, 900-930, 1060-1080, 1270-1285, 1630-1660) ; `shape_grammar_core.cpp` lu de la l. 300 à la fin.
- `temple_grammar_plan.md` : §1 (DT) et §7 (F-1 à F-7) seulement. `temple_grammar_implementation.md` : titres. `column_grammar_*` : extraits sur l'effort et le journal.
- `tholos_grammar_feasibility.md` : lu par recherche de passages, pas en entier.
- Un test d'indépendance du noyau (inclusions) n'a pas été trouvé par recherche ; son absence n'est **pas** établie.
- `extrudeToMesh` : en-tête seulement (RS-5).
- `gothic_tracery_plan.md`, `gothic_microarchitecture*` : non relus, hors `SymmetrySpec`.

---

## 10. Trace des pistes

| Piste | Statut | Raison |
|---|---|---|
| I1 — sorte `Region` dans le noyau | différée, sur déclencheur (RC-7) | coût et amendement de la spécification pour un client unique ; seul gain : le typage des calques |
| **I2 — puits région de la bibliothèque `rose`, par le contexte** | **recommandée** | noyau inchangé, parités sans risque, précédent de la colonne, surcoût de +0,25 à +2 j-dev |
| I3 — I2 + rotation et trigonométrie dans le noyau | renvoyée à la tholos | la rotation du repère n'atteint pas les calques 2D |
| I4 — rose en maillage seul | écartée | perd R3 et la réduction |
| Bibliothèques `regions2d` / `rose` sur sortes `Region` / `CurveSet` (G4 d'origine) | remplacée par I2 | sortes non construites (F-6) ; objets et contexte suffisent |

Handoff : toute implémentation passe par `developer`, puis `/code-review`. Aucun bug n'est affirmé ici. Les défauts du §2 sont des défauts de **critères**, établis par lecture de déclarations et par estimation, et non par exécution.

---

## 11. Contrat RG0

Le contrat de la bibliothèque `rose` est dans un document dédié, `rose_grammar_contract.md`. Il
contient :
- les terminaux, les unités et les formes admises ;
- `RoseDerivationContext` ;
- les refus RF-1 à RF-10 ;
- les règles RC-3 et RC-6 ;
- les critères R1, R1b et R3 (c) avec leur point de mesure ;
- l'esquisse de `rose-roue/v2`, vérifiée par le chargeur réel.

Le registre (RC-1 à RC-8, C2, C4, C5), le journal et la dette (Dt-140 à Dt-146) sont tenus dans
`gothic_rose_windows_implementation.md`, aux §1.2, §2, §3 et §4.3.
