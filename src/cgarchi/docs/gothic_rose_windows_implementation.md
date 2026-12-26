# Rosaces gothiques dans `cgarchi` — document d'exécution

Plan de référence : `gothic_rose_windows_feasibility.md` (§5 plan incrémental, §5.5 journal de
prédictions, §7 conventions). Ce document tient l'exécution : journal des lots, journal de
prédictions, registre des conventions, entrées de dette à reporter.

Statuts employés : **[V]** vérifié par lecture du code (chemin et ligne) ; **[M]** mesuré par un
instrument nommé ; **[E]** estimé (méthode et marge) ; **[H]** hypothèse, avec ce qui la confirmerait.

> **Décision Q1 de `shape_grammar_feasibility.md` (§4.1, §6), prise le 2026-12-18 : option (b).**
> La rose devient le premier client 2D du moteur de grammaire. Les géométries de R1 et R1b deviennent
> des terminaux, la structure s'écrit en grammaire, `gothic-rose/v1` n'est pas créé ; les critères
> d'acceptation de R1 et R1b sont repris tels quels. R0 et R3 restent tels quels. Le coût de la sortie
> 2D (sorte région) sur le noyau actuel est à réestimer avant R1.

---

## 1. Journal des lots

### 1.1 R0 — extraction des primitives de rosace (2026-12-18)

Base : `a3017dc`. Fait par le sous-agent `developer`, dans un worktree isolé. Aucun commit.

**Contenu.**
- `src/cgarchi/architecture_gothic_detail.h` (nouveau) : déclarations, dans `cgarchi::gothic::detail`
  (C6), de `toPathD`, `fromPathD`, `circlePathD`, `archOutlineCcw`, `cuspedOculusCcw`,
  `cuspedFlowerPointed`, `filletPaths`, `rosetteRingWidth`, `rosetteVoidContours`. Chaque
  déclaration énonce son contrat (sens, bornages silencieux, nombre minimal de points, contours
  vides).
- `src/cgarchi/architecture_gothic.cpp` : les neuf définitions quittent l'espace anonyme pour un bloc
  `namespace gothic::detail` **dans la même unité** (contexte de compilation inchangé), suivi de neuf
  déclarations `using gothic::detail::…` explicites pour les appelants de l'unité. Écarts de texte
  avec l'original, sans effet sur le code généré :
  - `cuspedOculusCcw` perd `[[maybe_unused]]` (liaison externe, et elle est appelée par
    `rosetteVoidContours`) et son commentaire « superseded », faux ;
  - l'appel `record(report, …)` de `rosetteVoidContours` (aide anonyme) est déplié en
    `if (report) report->Record(kind, std::string(), message)`, son corps exact ;
  - les commentaires de tête des neuf fonctions sont déplacés vers l'en-tête, réécrits en contrats ;
    dans le `.cpp`, le commentaire d'`archOutlineCcw` est retouché (« offset arch » → « arch ») et
    un commentaire est ajouté sur la construction des lobes de `cuspedOculusCcw`.
- `cuspedArchOutline` reste anonyme (étude §5.1, Q11).
- CMake inchangé : le nouvel en-tête est pris par le `GLOB` de `src/cgarchi/CMakeLists.txt:11-12`.

**Mesures** (MSVC 14.51, Release, `build/r0` du worktree, configuration sans wxWidgets).

| Mesure | Instrument | Résultat |
|---|---|---|
| Suite `*gothic*` avant | `TU.exe --gtest_filter=*gothic*`, lancé depuis une copie réelle de `test/data` et `src/cgarchi/schemas` | 612 tests, 27 suites, 612 verts **[M]** |
| Suite `*gothic*` après | idem, binaire de 19:01 puis de 19:08 (après restauration du cas négatif) | 612 / 612 verts, même liste de tests **[M]** |
| OBJ avant / après | harnais hors dépôt (`MeshIO::export_obj` après `Regenerate`), `sha256sum -c` | 4 / 4 identiques à l'octet **[M]** |
| Reproductibilité du harnais | deux exécutions du même binaire | 4 / 4 identiques **[M]** |
| Cas négatif (facteur de `rosetteRingWidth` 0,10 → 0,11) | même harnais | 4 / 4 OBJ différents ; sommets 7 268 → 7 172 (défaut), 13 576 → 13 464, 7 628 → 7 532, 12 932 → 12 436 **[M]** |
| Cas négatif, suite permanente | `TU.exe --gtest_filter=*gothic*` sur le binaire à 0,11 | 8 échecs, tous dans `TEST_cgarchi_gothic_baseline` (comptes figés) **[M]** |
| Restauration 0,10 | harnais + suite | 4 / 4 identiques, 612 / 612 verts **[M]** |
| Ensemble des définitions de l'unité | script de comparaison des corps (accolades appariées, commentaires et chaînes neutralisés) entre `HEAD` et l'arbre | 54 définitions avant et après ; seuls écarts : corps de `rosetteVoidContours` (appel `record` déplié) et tête de `cuspedOculusCcw` (`[[maybe_unused]]`), les deux attendus **[M]** |
| En-tête autonome (SF.11) | unité qui n'inclut que `architecture_gothic_detail.h` et appelle `circlePathD`, liée à `cgarchi` | compile sans avertissement, se lie **[M]** |

Réglages comparés : défaut de `GothicWindowSettings` ; `recursion = 2` ; `mouchettes = true` ;
`rosetteFoilType = 0` (rosace ronde, seul chemin qui appelle `cuspedOculusCcw`). Avertissements de
construction : aucun nouveau ; le C4702 de `extern/clipper2/clipper.core.h:688` est préexistant
(7 occurrences dans la construction complète avant modification).

**Le harnais n'est pas versé au dépôt.** Aucun test permanent ne peut le porter proprement :
l'identité à l'octet d'un OBJ est exposée à la contraction FMA de `ci-linux` (mémoire du projet), un
test qui figerait des empreintes y serait rouge sans régression. La suite permanente détecte
toutefois le cas négatif par ses comptes figés (ligne ci-dessus), ce qui borne le risque (Dt-130).

**Non vérifié.** GCC / `ci-linux` (Dt-131) ; les autres configurations de la fenêtre (profils
Chamfer et barres, trèfle, JSON v1) au-delà de ce que couvre la suite ; `maker` (WebAssembly).

### 1.2 RG0 — contrat de la bibliothèque `rose` (2026-12-18)

Plan : `rose_grammar_plan.md` (option b, piste I2, défauts QR-1 à QR-9 retenus le 2026-12-18).
Base : `a3017dc` + R0 non commité. Fait par le sous-agent `developer`, dans un worktree isolé. Lot
documentaire : aucun code de production, aucun commit.

**Contenu.**
- `src/cgarchi/docs/rose_grammar_contract.md` (nouveau). Il fixe :
  - les six terminaux, leurs clés, unités et positionnels ;
  - `RoseDerivationContext` ;
  - les refus RF-1 à RF-10 ;
  - la règle d'arrondi RC-3 ;
  - `DeriveRose` et la traduction RC-6 ;
  - les critères R1, R1b et R3 (c) avec leur point de mesure ;
  - l'esquisse complète de `rose-roue/v2` et sa dérivation à la main pour n = 12.
- Registre (§3) : RC-1 à RC-8 ; valeurs proposées pour C2, C4 et C5.
- Dette (§4.3) : Dt-140 à Dt-146.
- `rose_grammar_plan.md` : §11, renvoi vers le contrat.

**Mesures** : chargeur réel, bibliothèque `rose` factice (contrat §8).

| Mesure | Instrument | Résultat |
|---|---|---|
| Esquisse chargée, instanciée et dérivée, n = 12, deux phases, deux sorties, deux têtes | programme hors dépôt lié à `cgarchi.lib` (`build/r0`, Release) : `LoadGrammar`, `Instantiate`, `Derive` ; bibliothèque factice qui journalise ses appels | 16 appels (`region`), 17 (`maillage`), arguments et angles égaux à la dérivation à la main (contrat §7.1) **[M]** |
| Refus d'instanciation (n = 2, diamètre `inf`, `require`) | idem | `parametre-domaine` `n`, `parametre-type` `diametre`, `contrainte` `oeil` **[M]** |
| Refus de contrat (sans contexte, `rose.pierre` répété, `rose.pose` après `rose.pierre`, tête inconnue) | idem, refus de la bibliothèque factice | `primitive`, sujet le terminal, ligne de l'appel **[M]** |
| Cas négatifs du chargeur (liaison dans la boucle, unité, `sin`, `pi`, unité de paramètre, objet en argument nommé, clé inconnue, `==` mixte, `let` en avant, récursion, `/v1`) | variantes de l'esquisse | 11 refus sur 11, catégorie attendue **[M]** |
| Le texte du contrat §7 est celui qui a été chargé | extraction du bloc, `diff`, rechargement | identique ; 6 cas positifs sur 6 **[M]** |
| Sommets des calques `double` à n = 12 | script `counts_rg0.py` (C2, RC-2, C5) | 552 (plein cintre), 516 (brisée) pour f = 2e-4 × Ø **[E]** |

**Non vérifié.**
- Aucune géométrie réelle : la bibliothèque factice ne construit rien.
- Les comportements de la bibliothèque réelle (rotation, booléen, garde, extrusion) restent à
  mesurer en RG1 et RG2 (contrat §10, H-1 à H-7).

### 1.3 bis Décisions de l'utilisateur (2026-12-18)

L'utilisateur a validé les recommandations suivantes, inscrites au registre (§3) et au contrat :
1. R1 (c2), membre nul : toute issue de la garde est acceptée si elle est **nommée** dans le
   rapport, `NotNeeded` compris. Statut : validé (contrat §9).
2. RC-1, RC-3, RC-4 et RC-7 : arrêtées.
3. C4 = 0,1 Ø : retenue comme valeur de travail. Elle reste sans source, à remplacer par le relevé
   de VLD fig. 4 ; Dt-138 reste ouverte.
4. Une combinaison infaisable (n ou œil trop grand) est refusée en `primitive` pendant la
   construction, et non en `contrainte` (Dt-145) : accepté.
5. Dt-148, clé du plein cintre : décidée en RG3, avec C1.
6. Une pierre invalide passée à l'extrusion donne `MeshNotStrict` par `DeriveRose`, et le maillage
   est conservé : validé (contrat §6).

### 1.3 Revue de RG0, puis RG1 — géométrie de la rose (2026-12-18)

**Revue de RG0** (indépendante, lot accepté). Constats corrigés dans les documents seulement :
- M1 : la tangence de R1b (b) se mesure sur les cercles de construction, à 1e-9 × Ø ;
- M2 : le seuil de R3 (c) reste 1e-6 × A_D, 1e-12 passe au journal comme prédiction ;
- M3 : la ligne RG2 du plan suit RF-7 ;
- M4 : domaine faisable de C2 en (n, oeil, membre) au registre (RC-8), au contrat (§2.1) et en
  Dt-145, et libellé du paramètre `oeil` corrigé. La géométrie C2 est inchangée. Le texte corrigé
  a été rechargé par le chargeur réel : 6 cas positifs, 18 refus, comme avant ;
- m1 à m7 : prédiction de sommets par tête ; R1 (d) mesuré à la C5 retenue ; citation
  `shape_grammar_core.cpp:496-498` ; R1 (c2) proposé à l'utilisateur ; `MeshNotStrict` pour une
  pierre invalide extrudée ; cas reproductible de R1b (d) ; RC-1, RC-3, RC-4, RC-7 au statut
  « proposée ».

En vérifiant M4, une affirmation du contrat s'est révélée fausse : la seconde condition de C2
(naissance au-dessus du fond) **n'est pas** impliquée par la première. Elle échoue pour un grand œil
(balayage du scratchpad, §2.1 du contrat). Le contrat est corrigé.

**RG1.** Base : `a3017dc` + R0 + RG0, non commités. Fait par le sous-agent `developer`.

**Contenu.**
- `src/cgarchi/gothic_rose.h`, `src/cgarchi/gothic_rose.cpp` (nouveaux, espace `cgarchi::rose`,
  C7) :
  - `scaleOf` : échelle D/200 ;
  - `maxSegmentAngle` et `circleVertexCount` : flèche bornée, RC-2 ;
  - `circleRing` : cadre et œil ;
  - `compartment` : C2, plein cintre par `Arc`, brisée par `buildArch` et `archOutlineCcw` ;
  - `rotated` et `posed` : rotation en `double`, RC-5.
  Chaque anneau porte ses arcs : cercle de construction et plage de sommets. Toute entrée est
  validée avant le premier appel à une primitive. Un refus est une `std::invalid_argument` dont le
  motif commence par « rose : ».
- `test/tu_cgarchi_gothic_rose.cpp` (nouveau) : 8 tests après la revue de code (7 avant),
  suite `TEST_cgarchi_gothic_rose`.
- CMake inchangé : les deux `GLOB` prennent les nouveaux fichiers.

**Mesures** (MSVC 14.51, Release, `build/r0` reconfiguré sans `CMAKE_PROJECT_cg_INCLUDE` ; `TU`
lancé depuis la copie de `test/data` et `src/cgarchi/schemas` du lot R0).

| Mesure | Instrument | Résultat |
|---|---|---|
| Suite `*rose*:*Rose*:*gothic*` avant | binaire de R0, copié avant la construction | 627 / 627 verts **[M]** |
| Suite `*rose*:*Rose*:*gothic*` après | binaire de RG1 | 634 / 634 verts : les 627 mêmes tests, plus les 7 de `TEST_cgarchi_gothic_rose` **[M]** |
| Suites `*grammar*:*Grammar*:*temple*:*column*` avant / après | idem | 427 / 427 verts avant et après, même liste ; 15 tests désactivés, inchangés **[M]** |
| Noyau des grammaires | `git diff --stat -- src/cgarchi/shape_grammar_core*` | 0 ligne **[M]** |
| Critère 1 : flèche ≤ C5 sur chaque arc émis | `sagitta_of_every_emitted_arc_is_within_c5` : n ∈ {3, 6, 8, 12, 16, 24, 39} × 2 phases ; cadre, œil, secteur aux deux têtes, secteur posé ; flèche = r − \|c − milieu de corde\| ; sommets sur leur cercle à 1e-12 × Ø | vert **[M]** |
| Critère 1, cas négatif | seuil du test porté à C5/2, puis restauré | 80 contrôles rouges sur 84 ; restauré : vert **[M]** |
| Critère 2 : symétrie du compartiment | `compartment_is_simple_direct_and_mirror_symmetric_about_its_axis` : 7 valeurs de n × 2 têtes ; écart au plus proche sommet du miroir ≤ 1e-12 × Ø ; aire > 0 ; aucun croisement d'arêtes ; clé à `rayon_exterieur` (sur le cercle de tête en plein cintre) | vert **[M]** |
| Critère 3 : N(cadre) % n == 0 | `frame_and_eye_vertex_counts_are_multiples_of_n_and_aligned_on_the_phase` : n ∈ {6, 8, 12, 16, 24}, 2 phases, cadre et œil ; premier sommet à la phase ; invariance par 360°/n à 1e-12 × Ø | vert **[M]** |
| Critère 4 : refus avant toute primitive | `invalid_inputs_are_refused_before_any_primitive` : diamètre ±inf, NaN, 0, < 0 ; n ∈ {−1, 0, 1, 2} ; membre < 0 ou NaN ; rayons non finis, nuls ou inversés ; flèche nulle ou trop petite ; angle non fini. Motif préfixé « rose : », jamais « buildArch: » | vert **[M]** |
| Domaine faisable de C2 | `feasible_domain_of_the_compartment_matches_the_contract` : dernier n admis puis premier refusé, pour oeil 0, 0,05 et 0,1 ; naissance sous le fond pour oeil 0,45 à n = 12 | 5 / 6, 22 / 23, 39 / 40, refus « naissance » **[M]** |
| Compte de sommets à n = 12 | `vertex_count_of_the_wheel_at_n12` | cadre 120, œil 60, compartiment 31 (plein cintre) / 28 (brisée) ; total 552 / 516 **[M]**, égal à la prédiction [E] |

Avertissements de construction : aucun nouveau. Le C4702 de `extern/clipper2/clipper.core.h:688`
est préexistant.

**Revue de code de RG1** : approuvable, sans constat bloquant ni majeur. Les quatre mineurs sont
corrigés :
- m1 : la position des flancs n'était vérifiée par aucun test. Nouveau test
  `neighbouring_compartments_are_separated_by_one_member_width` : deux secteurs posés à 360°/n,
  distance des sommets du flanc droit du second à la droite du flanc gauche du premier égale à
  `membre` à 1e-12 × Ø, pour 7 valeurs de n, 2 têtes et membre ∈ {0,019 Ø, 0, 1}. **Cas négatif**
  (`k = memberWidth / 2.0` au lieu de `/ (2.0 * c)`) : ce test seul est rouge, 56 contrôles, tous
  ceux où membre ≠ 0. Après restauration, il est vert **[M]** ;
- m2 : en arc brisé, une tête trop étroite atteignait `buildArch`. Elle est maintenant refusée en
  amont (corde de naissance < `kMinHeadWidth` = 1e-12). Le cas `compartment(…, INT_MAX, 1e-4,
  2e-4, 0)` est ajouté au test des entrées : refus « rose : », pour les deux têtes ;
- m3 : la tolérance de flèche est de 2e-9 en relatif, et non 1e-9 (la flèche varie comme le carré
  de l'angle). C'est écrit dans l'en-tête, et le test borne à C5 × (1 + 2,5e-9) ;
- m4 : trois contrôles sans pouvoir d'échec sont remplacés :
  - N est vérifié comme le plus petit multiple de n ≥ N(C5), N(C5) étant calculé indépendamment
    par 2 acos(1 − f / r) ;
  - la réduction modulo 360 est exercée à 37,5° + 10⁹ × 360°, comparée à 37,5° ;
  - la clé est mesurée sur les sommets émis, à C5 près en plein cintre (Dt-148) et à
    1e-12 × Ø en arc brisé.

Suites relancées après ces corrections **[M]** :
- `*rose*:*Rose*:*gothic*` : 635 verts, soit les 627 d'avant RG1 plus les 8 de
  `TEST_cgarchi_gothic_rose` ;
- `*grammar*:*Grammar*:*temple*:*column*` : 427 verts, même liste qu'avant RG1 ;
- `git diff --stat` sur `shape_grammar_core*` : 0 ligne.

**Non vérifié.**
- GCC / `ci-linux` (Dt-149).
- Les lobes tangents par construction (`architecture_gothic.h:40-42`), exclus nommément.
- La tête trilobée (RG3).
- Le booléen et la région (RG2).

### 1.4 RG2 — bibliothèque `rose` et grammaire `rose-roue/v2` (2026-12-18)

Livré :
- `src/cgarchi/shape_grammar_rose.{h,cpp}` :
  - la bibliothèque `rose` : `cadre`, `oeil`, `compartiment` (objet `secteur`), `pose`, `pierre`,
    `extrusion` ;
  - le contexte `RoseDerivationContext` ;
  - `DeriveRose`, avec la traduction RC-6 ;
  - `RoseWheelGrammar`, `LoadRoseGrammar`, `UsesRose`.
- `src/cgarchi/data/grammar_rose_wheel.grammar` : l'esquisse du contrat §7, seul l'en-tête change.
  Elle est embarquée comme celle de la colonne (`src/cgarchi/CMakeLists.txt`,
  `RoseWheelGrammarText`).
- `cgarchi-cli grammar` :
  - le registre contient aussi `rose` ;
  - la grammaire embarquée `rose-roue/v2` est proposée ;
  - un `RoseDerivationContext` est passé quand la grammaire déclare `uses rose` (QR-9) ;
  - le rapport de construction est rendu sous `rose_report`.
- `test/tu_cgarchi_gothic_rose_wheel.cpp` : 12 tests, et un banc désactivé
  (`DISABLED_time_the_wheel_derivation`).

Points d'implémentation :
- `rose.pierre` appelle `buildGothicStoneRegion` (précision 2, garde de 2 pas) : c'est le seul
  accrochage (RC-3). La garde est enregistrée comme pour la fenêtre (`MorphologicalGuard`, puis
  `GuardClosingFallback` ou `GuardInsufficient`).
- `RegionInvalid` est compté si `ValidateContours` refuse la pierre, ou si elle est vide.
- `verre` vaut `Difference (cadre, pierre)` de Clipper2, en `NonZero`, à la même précision.
- `rose.extrusion` met la pierre à l'échelle, la convertit une fois en `Polygon2`, puis appelle
  `extrudeToMesh`. Toute face non triangulée est refusée en `primitive`, de même que le
  `runtime_error` d'une tessellation vide.
- R1 (a) est mesuré par `gothicRegionToContours`, et non par `gothicRegionToPolygon2` comme l'écrit
  le contrat §9. Les deux passent en `float` par la même conversion.

Mesures **[M]** (MSVC Release, `TU` lancé depuis la racine du worktree) :

| Mesure | Résultat |
|---|---|
| R1 (a), 20 cas | valide ; 1 enveloppe ; n + 1 trous |
| R1 (b1), 20 cas | aire de Xor = 0 à la précision 8 (seuil 0,0314) |
| R1 (b2), 20 cas | rapport aire / (L / 128) ≤ 0,371 |
| R1 (c1) | 6 cas ; une seule erreur `InvalidParameter`, nommée |
| R1 (c2), `membre = 0`, plein cintre | garde `Insufficient`, région invalide, `RegionInvalid` 1 |
| R1 (c2), `membre = 0`, brisée | garde `Applied`, région valide, 17 contours |
| R1 (d), n = 12, plein cintre | calques 552 (prédit 552), pierre 552, maillage 2 208 |
| R1 (d), n = 12, brisée | calques 516 (prédit 516), pierre 516, maillage 2 064 |
| R3 (c), anticipée (10 cas, phase `vide_sur_axe`) | \|A(pierre) + A(verre) − A(cadre accroché)\| / A_D = 0 |
| RS-5, extrusion | triangles seulement ; \|x\| max = Ø/2 à 1e-4 près ; z ∈ [0 ; épaisseur] |

Temps d'une dérivation à n = 12, 400 répétitions, 3 passages :
- `DeriveRose` : 692, 716 et 750 µs ;
- la même construction appelée sans grammaire : 667, 741 et 669 µs ;
- la différence (+25, −25, +82 µs) reste dans le bruit du banc. Le surcoût de la grammaire est
  donc inférieur à ≈ 0,1 ms, mais ce banc ne sait pas le chiffrer plus finement.

Cas négatifs, deux constructions mutées puis restaurées (`cmp` identique) :
- chacun des 12 tests est rouge sous sa mutation ;
- les autres tests restent verts. Pour les mutations groupées, l'attribution n'était alors qu'une
  déduction ; elle est mesurée une à une au §1.5.

| Test | Mutation |
|---|---|
| (a) et (d) | œil perdu |
| (b1) et (b2) | un compartiment posé à 0,5° près |
| (c1) | aucune catégorie traduite en `InvalidParameter` |
| (c2) | `MorphologicalGuard` non enregistré |
| `rose.pierre` répété | contrôle RF-6 retiré |
| `rose.pierre` absent | contrôle RF-7 retiré |
| sans contexte | contrôle RF-1 retiré |
| placement | contrôle RF-9 retiré |
| extrusion | épaisseur doublée |
| partition | verre = cadre entier |

Une première mutation de (c1), `false && a || b || …`, ne neutralisait que `a` : le test est resté
vert à juste titre. Elle a été réécrite avant de conclure.

Non-régression **[M]** :
- `*rose*:*Rose*:*gothic*` : 647 verts, soit les 635 d'avant RG2 plus les 12 nouveaux. La liste
  d'avant est inchangée ;
- `*grammar*:*Grammar*:*temple*:*column*` : 427 verts (15 désactivés), même liste ;
- `git diff --stat` sur `shape_grammar_core*` : 0 ligne.

Ce que donne la CLI **[M]** :
- `cgarchi-cli grammar rose-roue/v2 --param sortie=maillage --glb …` : une pièce, 2 208 sommets,
  2 256 faces, rapport vide ;
- avec la sortie par défaut (`region`), la réponse est `"maillage vide"`, `ok: false` (Dt-150) ;
- `n = 2` donne `parametre-domaine`, ligne 16.

RS-4, inventaire des hôtes de `Derive` **[V]** (recherche de `Derive (` et `shape_grammar` dans les
sources, hors `build/` et `extern/`) :
- hôtes : `cgarchi-cli/main.cpp` (`CmdGrammar`) et `shape_grammar_column.cpp:515`, `:597` (la
  colonne seule) ;
- `cgarchi_mcp.py` passe par la CLI ;
- `parameterized_classical.cpp` appelle la colonne ;
- `sinaia`, `sulina`, `vecna` et `maker` ne dérivent aucune grammaire.

La CLI est donc le seul hôte à adapter.

**Non vérifié.**
- GCC / `ci-linux` (Dt-149, étendue à RG2).
- Les refus RF-3 (`rose.cadre` répété), RF-5 (`rose.pierre` sans cadre) et RF-8 (extrusion avant
  la pierre, ou répétée) : écrits, mais sans test (Dt-152).
- Le refus RF-4 n'est testé que pour `rose.pose`.

### 1.5 Revue de RG2 (2026-12-18)

La revue juge le lot approuvable, sous réserve de deux constats majeurs et de six mineurs.

**MAJ-1, phase RC-1 sans test.** Remplacer `let phi0 = …` par `let phi0 = 90` laissait les
12 tests verts. Nouveau test `phase_puts_a_void_or_a_member_on_the_vertical_axis`, à n = 12 sur
les deux têtes, avec P = (0 ; 100 (r_int + r_ext)) :
- en `vide_sur_axe`, P est dans exactement un anneau de `champs` ;
- en `rayon_sur_axe`, P n'est dans aucun champ, et il est dans la `pierre` ;
- le barycentre de surface du premier compartiment est à phi0, à 1e-9° près.

Le critère est inscrit au contrat §9 (ligne RC-1).

**MAJ-2, clôture absente de la CLI.** La CLI ne reportait ni RF-7 ni `MeshNotStrict` : avec
`membre=0 sortie=maillage`, elle répondait `ok: true` et `mesh_not_strict = 0`. Le post-traitement
est extrait dans `FinishRoseDerivation (RoseDerivationContext &)`, fonction publique appelée par
`DeriveRose` et par `cgarchi-cli grammar`. Quand cette fonction ne laisse aucun maillage, la CLI
répond `ok: false`, rapport sous `report`. Le nouveau test
`finishing_reports_a_missing_stone_and_an_invalid_extruded_stone` exerce la fonction seule, puis
`DeriveRose` à `membre = 0`.

Sortie de la CLI après correction **[M]** : `cgarchi-cli grammar rose-roue/v2 --param membre=0
--param sortie=maillage` répond `ok: true`, avec une pièce de 2 880 sommets et le rapport suivant :
- avertissements : `guard_insufficient` 1, `region_invalid` 1 (`self_intersection=48`) ;
- erreurs : `mesh_not_strict` 1.

Le maillage est gardé (RC-6).

**Mineurs.**
- min-1 : (b2) ne détecte qu'un défaut grossier, car son seuil est un pas de grille par unité de
  périmètre. Une erreur de pose de 0,5° le passe, une erreur bien plus fine non **[E]**. La garde
  fine est (b1), qui vaut 0 sur le calque `double`.
- min-2 : la rotation de référence de (b1) et (b2) est écrite dans le test, avec `cos` et `sin`.
  Elle ne passe plus par `rose::rotated`. (b1) reste à 0, (b2) à 0,371 **[M]**.
- min-3 : les mutations sont relancées une à une, en un seul build : chacune s'active par la
  variable `ROSE_MUT` dans une copie instrumentée, restaurée ensuite (`cmp` identique). Chaque test
  rouge est désormais attribué par mesure, et non plus par déduction.

| Mutation | Tests rouges [M] |
|---|---|
| M1, RF-6 retiré | `rose.pierre` répété |
| M2, RF-7 retiré | `rose.pierre` absent ; clôture |
| M3, RF-1 retiré | sans contexte |
| M4, catégories non traduites | (c1) |
| M5, une pose à 0,5° près | (b1) ; (b2) |
| M6, œil perdu | (a) ; (d) |
| M7, RF-9 retiré | placement |
| M8, `MorphologicalGuard` non enregistré | (c2) |
| M9, épaisseur doublée | extrusion |
| M10, verre = cadre | partition |
| M11, `MeshNotStrict` non enregistré | clôture |
| M12, maillage rendu après une faute de paramètre | (c1) |
| M13, `DeriveRose` sans clôture | `rose.pierre` absent ; clôture |
| grammaire `let phi0 = 90` | phase |
| grammaire, branches de `phi0` inversées | phase |
| aucune | aucun |

- min-4 : (c1) demande `sortie = maillage`, ce qui rend `maillage` nul vérifiable (M12).
- min-5 : l'en-tête de `cgarchi-cli/main.cpp` décrit la bibliothèque `rose`, `rose-roue/v2`,
  `--param sortie=maillage`, `rose_report` et `report`.
- min-6 : les commentaires du test énoncent les règles, sans mention de lot ni de date.

**Comptes après correction [M].**
- `*rose*:*Rose*:*gothic*` : 649 verts, soit les 647 d'avant la revue plus les 2 nouveaux ; la liste d'avant est inchangée.
- `*grammar*:*Grammar*:*temple*:*column*` : 427 verts (15 désactivés), même liste.
- `git diff --stat` sur `shape_grammar_core*` : 0 ligne.

### 1.6 Décisions de l'utilisateur sur Dt-150 et Dt-151 (2026-12-18)

**Dt-151 : minimum de `membre`.** Le domaine de `membre` dans `rose-roue/v2` devient
**0,001..0,1**. Un membre sous 0,001 est refusé à l'instanciation en `parametre-domaine`, que
`DeriveRose` traduit en `InvalidParameter` (`parameter` = `membre`).

Mesure du minimum **[M]** (`DISABLED_scan_member_minimum`) :
- balayage de `membre` de 0 à 64 pas de grille, un pas valant 1/128 unité canonique, soit
  3,906e-5 du diamètre ;
- 30 cas par pas : 3 têtes × n ∈ {6, 8, 12, 16, 24} × 2 phases, `oeil` = 0,1 ;
- un cas est en défaut si la région est invalide, n'a pas 1 enveloppe et n + 1 trous, ou si le
  rapport a une erreur.

| Pas | 0 | 1 | 2 | 3 | 4 | 8 à 64 |
|---|---|---|---|---|---|---|
| Cas en défaut | 30 | 27 | 24 | 24 | 15 | 0 |

Le dernier pas en défaut est 4. C'est la largeur que la garde efface : ouverture de 2 pas de part
et d'autre (`kGothicGuardGridSteps`) **[E]**. Le minimum retenu, 0,001 du diamètre, vaut 25,6 pas,
soit plus de 5 fois ce dernier pas en défaut. Il représente 0,2 unité canonique, ou 9,6 mm à
Ø 9,60 m.

Ce choix n'a pas de source historique ; il est inscrit au registre (RC-8). La bibliothèque admet
toujours `membre` ≥ 0. Le test de la garde nommée est donc gardé sur une grammaire de test, dont
le domaine commence à 0 (`zero_member_width_names_the_guard_outcome`).

**Dt-150 : la sortie `region` reste la valeur par défaut.** Il faut `--param sortie=maillage` pour
obtenir un GLB. C'est écrit dans l'en-tête de `cgarchi-cli/main.cpp` et dans le contrat (§6). La
sortie SVG des calques relève de R3.

### 1.7 RG3 — tête trilobée au compas (2026-12-18)

Livré :
- `gothic_rose.{h,cpp}` :
  - `Head::Trefoil` ;
  - `kTrefoilLobeRatio` = 0,5 ;
  - `roundHeadCircle`, le cercle de tête du plein cintre, pour mesurer la tangence ;
  - un arc de tête qui passe par la clé a un nombre pair de segments (Dt-148).
- `shape_grammar_rose.cpp` : `rose.compartiment("trilobee")`. Si le lobe a un rayon inférieur à
  `membre` / 2, le terminal enregistre `FeatureDropped` (`parameter` = `tete`) et construit un
  plein cintre.
- `grammar_rose_wheel.grammar` : `tete` ∈ { `plein_cintre`, `brisee`, `trilobee` } ;
  `membre` 0,001..0,1.
- Tests :
  - `TEST_cgarchi_gothic_rose` : les trois têtes dans les boucles ; la clé est un sommet à
    1e-12 × Ø pour toutes les têtes.
  - `TEST_cgarchi_gothic_rose_wheel` : la tête trilobée est ajoutée à (a), (b1), (b2), à la phase,
    à (c2) côté bibliothèque, à (d) et à l'extrusion.
  - Nouveaux tests : `member_below_the_minimum_is_an_invalid_parameter`,
    `trefoil_lobes_lie_on_their_circles_and_touch_the_head_circle`,
    `too_narrow_compartment_drops_the_trefoil_for_a_round_head`.
  - Instruments désactivés : `DISABLED_dump_layers` et `DISABLED_scan_member_minimum`.

**C1, construction arrêtée.** Le cercle de tête du plein cintre, centre c₁ = (0, ys) et rayon
R = h(ys), porte trois lobes de rayon r = R/2 :
- le lobe droit est centré au milieu du rayon allant à la naissance droite ;
- le lobe gauche, au milieu du rayon allant à la naissance gauche ;
- le lobe de tête, au milieu du rayon allant à la clé.

Chaque lobe est tangent intérieurement au cercle de tête (d(c₁, c₂) = R − r) : à sa naissance pour
les lobes latéraux, à la clé pour le lobe de tête. La clé reste donc à `rayon_exterieur`, et les
naissances restent celles du plein cintre. Les lobes voisins se coupent à angle droit en
c₁ + (±R/2, R/2). Ces deux points sont les redents, et le lobe de tête y est un demi-cercle exact :
c'est le type « semi-circulaire » de CBB p. 368. Les lobes latéraux sont des quarts de cercle.

Le rapport r/R = 1/2 n'a pas de source ; il est inscrit au registre. Il est le plus simple au
compas : les centres sont aux milieux des rayons. Il est aussi loin de la borne r/R > √2 − 1 ≈ 0,414,
sous laquelle les lobes ne se coupent plus.

**Seuil de chute (R1b (d)).** Un lobe de rayon inférieur à `membre` / 2 (diamètre du lobe plus
petit que le membre) fait abandonner la tête trilobée. Ce seuil n'a pas de source.
- Cas reproductible : n = 12, `oeil` = 0,1, `membre` = 0,1. Le lobe mesure 4,371, sous le seuil de
  10 : un `FeatureDropped` nommé `tete`, et un compartiment plein cintre **[M]**.
- Témoin aux valeurs par défaut : lobe de 9,39 contre un seuil de 1,9, aucun `FeatureDropped`
  **[M]**.

**Dt-148, tranchée par mesure.**
- Avant RG3 **[E]** (script `key.py`) : 19 valeurs de n sur 46 (de 3 à 48) avaient un nombre impair
  de segments de tête, avec une clé sous `rayon_exterieur` d'au plus 0,0398 unité, soit 1,05 % du
  membre ou 5,1 pas de grille.
- Décision : arrondir au pair le nombre de segments de tout arc qui passe par la clé, c'est-à-dire
  le plein cintre et le lobe de tête.
- Coût : un sommet par compartiment, et seulement pour les n concernés.
- Après RG3 **[M]** : clé à 1e-12 × Ø pour les trois têtes et n ∈ {3, 6, 8, 12, 16, 24, 39}.

**Sorties plein cintre et brisée avant et après RG3 [M]** (`DISABLED_dump_layers`, 17 chiffres
significatifs, 20 cas) :
- brisée : 10 cas sur 10 identiques ;
- plein cintre à n = 16 et 24 (nombre de segments déjà pair) : identiques ;
- plein cintre à n = 6, 8 et 12 : changement voulu par Dt-148, de +n sommets (426 → 432,
  464 → 472, 552 → 564).

**Mesures [M].**

| Mesure | Résultat |
|---|---|
| R1b (a), plus grand écart d'un sommet de lobe à son cercle (calque `champs`, 10 cas) | 2,4e-14 (seuil 2e-7) |
| R1b (b), plus grande tangence \|d(c₁, c₂) − (R − r)\| (cercles de construction tournés) | 7,7e-14 |
| R1b (c) avec la tête trilobée, 10 cas | (a) région valide, 1 enveloppe et n + 1 trous ; (b1) Xor 0 ; (b2) ≤ 0,371 de la borne ; phase verte |
| Sommets à n = 12, plein cintre | 564 (prédit 564) |
| Sommets à n = 12, brisée | 516 (prédit 516) |
| Sommets à n = 12, trilobée | 684 (prédit 684 [E] : 42 par compartiment), sous le budget de 1 500 |
| CLI, `tete=trilobee sortie=maillage` | `ok: true`, 2 736 sommets, rapport vide |
| CLI, `tete=trilobee membre=0.1` | `feature_dropped` 1, `parameter` = `tete` |
| CLI, `membre=0` | `parametre-domaine`, ligne 21 |

**Cas négatifs, une mutation à la fois [M].** Un build instrumenté (`ROSE_MUT`), puis la grammaire
mutée (un build). Tout est restauré, `cmp` identique.

| Mutation | Cible | Tests rouges |
|---|---|---|
| T1, sommets intérieurs du lobe droit décalés de 1e-6 | R1b (a) | lobes ; flèche, symétrie, phase (asymétrie) |
| T2, lobes latéraux écartés de 1e-6 | R1b (b) | lobes (tangence) ; flèche, symétrie, voisins, phase |
| T3, lobe gauche parcouru en sens horaire | R1b (c) | R1 (a) région ; simplicité ; phase |
| T4, règle de chute retirée | R1b (d) | chute de la tête trilobée |
| T5, arrondi au pair retiré | Dt-148 | clé (`compartment_is_simple_…`) |
| M8, `MorphologicalGuard` non enregistré | (c2), côté bibliothèque | garde nommée |
| grammaire `membre real 0..0.1` | Dt-151 | minimum de `membre` |
| aucune | — | aucun |

Sous T2, les rouges de symétrie viennent du sommet de redent. Le lobe gauche commence au dernier
sommet du lobe de tête, alors que le lobe droit garde son propre point final. Écarter les deux
lobes décale donc un seul redent, de 1e-6 (message lu : 1,0e-6 contre 2e-10).

**Comptes après RG3 [M].**
- `*rose*:*Rose*:*gothic*` : 652 verts, soit les 649 d'avant RG3 plus les 3 nouveaux ; la liste d'avant est conservée.
- `*grammar*:*Grammar*:*temple*:*column*` : 427 verts (15 désactivés), même liste.
- `git diff --stat` sur `shape_grammar_core*` : 0 ligne.

**Non vérifié.**
- GCC / `ci-linux` (Dt-149).
- Les lobes segmentaires et outrepassés de CBB, et une tête trilobée sur arc brisé (Dt-156).

### 1.8 Revue de RG3 (2026-12-19)

La revue juge le lot approuvable, avec un constat majeur et quatre mineurs.

**Majeur : r/R = 1/2 et l'angle droit des redents n'étaient pas vérifiés.** Selon l'analyse du
relecteur, non mesurée, `kTrefoilLobeRatio = 0.45` reliait les lobes par une arête droite sans
qu'aucun test échoue. Corrections :
- `static_assert (kTrefoilLobeRatio == 0.5)` dans `gothic_rose.h`. J'ai choisi cette option plutôt
  que des angles de coupe calculés : la construction de C1 (redents, plages d'angle) suppose r = R/2.
  Un autre rapport demandera d'écrire la construction générale (Dt-155) ;
- nouveau test `trefoil_cusps_are_at_half_radius_and_lobes_cross_at_right_angles`, sur
  n ∈ {3, 6, 8, 12, 16, 24, 39} :
  - les redents sont à c₁ + (±R/2, R/2), à 1e-12 × Ø, avec c₁ et R recalculés dans le test par la
    forme close de C2 ;
  - le produit scalaire normé des rayons au redent est inférieur à 1e-12 ;
- `EXPECT_EQ` sur les sommets à n = 12 : 564, 516 et 684, dans `TEST_cgarchi_gothic_rose` et dans
  `TEST_cgarchi_gothic_rose_wheel`.

Cas négatifs **[M]**, restaurés ensuite (`cmp`) :

| Mutation | Effet |
|---|---|
| rapport 0,45 dans la construction (build instrumenté) | rouges : redents et angle droit, lobes sur leur cercle et tangence, flèche |
| `kTrefoilLobeRatio = 0.45` dans l'en-tête | la compilation de `cgarchi` échoue sur le `static_assert` (C2338) |

**Mineurs.**
- min-1 : les naissances et les redents sont posés explicitement en (±R, ys) et (±R/2, ys + R/2).
  La construction est ainsi symétrique telle qu'elle est écrite.
- min-2 : l'en-tête de `gothic_rose.h` mentionne l'arrondi au pair des arcs qui passent par la clé
  (Dt-148).
- min-3 : (d) compare la tête de repli au plein cintre posé, sommet par sommet, à 1e-12 × Ø. Le cas
  limite est testé sur la règle `trefoilLobeFits` : lobe = membre/2 gardé, `nextafter` en dessous
  abandonné.
- min-4 :
  - le terminal prend le rayon du lobe par la règle, `trefoilLobeRadius` = `roundHeadCircle (…)`
    `.radius` × `kTrefoilLobeRatio`, puis décide par `trefoilLobeFits`, avant de construire la tête ;
  - `kTrefoilMinLobeToMember` passe dans `gothic_rose.h` ;
  - la grammaire de test `memberFromZero` retire la mention « minimum 0,001 » de sa description.

**Sorties avant / après cette passe [M]** (`DISABLED_dump_layers`, 20 cas × 3 têtes, 17 chiffres
significatifs) :
- 26 cas sur 30 sont identiques, dont toute la brisée et tout le plein cintre ;
- les 4 cas trilobés à n = 16 et 24 diffèrent d'au plus 1,4e-14, soit un ulp, aux comptes égaux.
  L'écart vient du placement explicite des redents (min-1) : c'est un changement voulu.

**Balayage du relecteur, 3 360 combinaisons.** Il complète Dt-157, mesuré à `oeil` = 0,1
seulement. [M] par le relecteur, avec `cgarchi-cli grammar` (script `scratchpad/rg3review/scan.py`), et non remesuré ici.
- Domaine balayé : n ∈ {3, 4, 5, 6, 8, 12, 16, 24, 39, 48} ; oeil ∈ {0 ; 0,01 ; 0,05 ; 0,1 ; 0,2 ; 0,3 ; 0,4 ; 0,45} ; membre ∈ {0,001 ; 0,0015 ; 0,003 ; 0,01 ; 0,019 ; 0,05 ; 0,1} ; 3 têtes × 2 phases.
- Issues :
  - 1 888 régions acceptées, sans avertissement de garde ni `region_invalid` ;
  - 18 `feature_dropped` ;
  - 300 refus nommés `contrainte:oeil` ;
  - 1 154 refus nommés `rose.compartiment` (flancs ou naissance).
- Aucune région invalide n'est acceptée sans refus nommé.
- Limite : la CLI ne permet pas de vérifier le compte « 1 enveloppe, n + 1 trous » ; ce critère n'est mesuré que par les tests (a).

**Comptes [M].**
- `*rose*:*Rose*:*gothic*` : 653 verts, soit les 652 d'avant la revue plus le nouveau ; la liste d'avant est conservée.
- `*grammar*:*Grammar*:*temple*:*column*` : 427 verts (15 désactivés), même liste.
- `git diff --stat` sur `shape_grammar_core*` : 0 ligne.

### 1.9 Décisions de l'utilisateur (2026-12-19)

1. **Dt-155, C1** : le rapport r/R = 1/2 des lobes et le seuil de chute à `membre` / 2 seront
   confrontés au relevé de la rose ouest de Paris (VLD fig. 4) **en R4**. Ils restent la
   construction en vigueur jusque-là ; R4 lève Dt-155 ou rend r/R paramétrable.
2. **Dt-148** : les sommets ajoutés au plein cintre pour que la clé tombe exactement sur un sommet
   (+n à n = 6, 8 et 12, §1.7) sont **acceptés**. Les comptes de référence 564 (plein cintre) et
   684 (trilobée) à n = 12 restent ceux de RG3.

Inscrites au registre (C1, C5), à la dette (§4.4 et §4.6) et ci-dessus.

### 1.10 RG4 — entrée au catalogue (2026-12-19)

**Livré.**
- `ParameterizedGothicRose` (`src/cgarchi/parameterized_gothic_rose.{h,cpp}`) : enveloppe dédiée
  (QR-5) de `rose-roue/v2`, au patron de la colonne classique. `Regenerate` borne les réglages,
  dérive par `DeriveRose` avec `sortie = maillage` et :
  - en erreur autre que `MeshNotStrict` : maillage **vide**, `LastError ()` = « code (paramètre) :
    message » de la première erreur du rapport ;
  - en `MeshNotStrict` : maillage gardé, le code dans `Warnings ()` ;
  - avertissements du rapport (dont `feature_dropped`) dans `Warnings ()`, un par ligne ;
  - `Report ()` et `Layers ()` exposent le contexte de la dernière dérivation.
- Traduction K-4 : `GothicRoseGrammarParameters` écrit chaque réel au `max_digits10` du `double`
  qui porte le `float` (9,6f → « 9.6000003814697266 »).
- Entrée `shape.gothic.rose_window` (« Gothic Rose Window », catégorie `gothic`) en 3ᵉ position de
  `GothicParametricShapes ()`, donc à l'index 27 de `CatalogShapes ()` ; annotation `ShapeNotes`
  « Rose gothique (roue) ».
- Paramètres plats (registre RC-9) :

  | Paramètre | Grammaire | Type | Bornes | Défaut |
  |---|---|---|---|---|
  | Diameter | `diametre` | float | 0,1 .. 600 | 9,6 |
  | Count | `n` | int | 3 .. 48 | 12 |
  | Phase | `phase` | enum | Void on axis, Member on axis | Void on axis |
  | Head | `tete` | enum | Round, Pointed, Trefoil | Round |
  | Eye ratio | `oeil` | float | 0 .. 0,45 | 0,1 |
  | Member width | `membre` | float | 0,001 .. 0,08 | 0,019 |
  | Extrusion | `epaisseur` | float | 0,01 .. 10 | 0,3 |

  `Member width` s'arrête à 0,08 parce que 0,1f = 0,10000000149 dépasse la borne 0,1 de la
  grammaire (vu rouge, ci-dessous) ; `Diameter` commence à 0,1 parce que 0,01f = 0,0099999998
  passe sous la borne 0,01.

**Critères [M]** (`test/tu_cgarchi_gothic_rose_catalog.cpp`, MSVC Release) :
- (a) `CatalogShapes ().size ()` = 31, 30 liaisons, identifiants uniques, `gothic` = 3. Mis à jour
  **avant** l'entrée : 6 tests rouges (`nodes_shapes` × 2, `shape_catalog_id` × 3,
  `parameter_id` × 1) ; entrée sans note : 2 rouges (liaisons, document figé) ; avec la note :
  1 rouge, `TEST_cggraph_nodes_catalog.the_native_only_entries_are_named_one_by_one` (catalogue
  des nœuds : formes 30 → 31, portables 66 → 67, total 73 → 74), non listé par la consigne et
  mis à jour.
- (b) Matrice par paires : tableau orthogonal L18 (2¹ × 3⁷, couverture des paires vérifiée par le
  test), niveaux {borne basse, défaut, borne haute}, phase à 2 niveaux. **7 maillages stricts,
  11 erreurs nommées, 0 faux.** Strict = une composante fermée sans défaut (`ValidateMesh`),
  étendue dans [0,99 ; 1 + 1e-6] × D / 2, z dans [0, Extrusion]. Erreur nommée = maillage vide et
  `LastError` qui commence par le code d'une erreur comptée au rapport. Les 11 refus :
  `invalid_parameter (oeil)` « l'œil et les membres ne laissent pas de couronne » × 2,
  `construction_failed` de `rose.compartiment` (flancs sans largeur × 5, naissance sous le fond
  × 4).
- (c) Covariance : régions de pierre à Diameter 200 et 9,6, mises à l'échelle, écart relatif
  **0** sur les 3 têtes (le seuil est 1e-9).
- (d) `Regenerate` à n = 12 : **1,13 à 1,16 ms** (3 passages de 100), contre 50 ms. Part de la
  grammaire = `DeriveRose` moins la même construction appelée sans grammaire : −0,011 ; 0,006 ;
  0,036 ms, **indiscernable du bruit** (≈ 0,05 ms) ; hors dérivation (bornes, rapport,
  `ComputeNormals`) : 0,08 à 0,11 ms. Banc `DISABLED_time_regenerate_at_n12`, lancé à la demande.

**Cas négatifs**, une mutation à la fois, build instrumenté (`ROSE_MUT`), original remis et
contrôlé par `cmp` :

| Mutation | Critère | Rouges |
|---|---|---|
| 1. réels en `%g` (6 chiffres) | K-4 | `parameters_are_written_at_max_digits10`, et la covariance (9,6 lu comme 9,6 au lieu de 9,6f) |
| 2. épaisseur doublée | (b) | défaut, K-4, bornes, matrice (z hors de [0, Extrusion], Extrusion 10 hors domaine) |
| 3. `membre` × (1 + 1e-6 × D) | (c) | covariance, K-4 |
| 4. `LastError` sans code | (b) | matrice |
| 5. pause de 60 ms dans `Regenerate` | (d) | banc |
| 6. `LastError` vidé | (b) | matrice (rejouée sur le code final : 4 combinaisons « sans erreur nommée par son code ») |
| 7. `kMemberMax = 0.1f` (build à part) | bornes | `every_bound_is_inside_the_grammar_domain` : « 0.10000000149011612 hors de [0.001, 0.1] » |

La mutation 4, d'abord écrite « effacer `LastError` », est restée verte : le repli « aucun
maillage » rendait un message non vide, et le test n'exigeait pas de code. Le test exige
maintenant que `LastError` commence par le nom d'une erreur comptée ; la mutation réécrite
(message sans code) est rouge, et « vider » est devenu la mutation 6. Sous la mutation 6,
`m_pMesh` restait nul (dérivation sans maillage et `LastError` vide) : l'affectation remplace
désormais tout maillage absent par un maillage vide, sans dépendre de l'invariant « pas de
maillage ⇒ `LastError` non vide ». La mutation 6 est rejouée sur ce code final.

**Consommateurs du compte du catalogue.**
- Tests `cggraph` : `tu_cggraph_nodes_shapes.cpp`, `tu_cggraph_shape_catalog_id.cpp`,
  `tu_cggraph_parameter_id.cpp` (`kTypesAfterQ3`), `tu_cggraph_nodes.cpp` (catalogue des nœuds).
- `tu_cgmesh_solidify.cpp` itère sur `GothicParametricShapes ()` : la rose y passe, verte.
- CI : `MAKER_EXPECTED_SHAPES` 30 → 31, `MAKER_EXPECTED_GOTHIC` 2 → 3
  (`.github/workflows/build.yml`) ; `maker/tools/check_module.mjs` exige un maillage non vide aux
  défauts, que la rose donne en natif [M].
- `maker/web/js/pages/gothic.js` : commentaires. La page liste la catégorie `gothic` ; la rose y
  reçoit le panneau générique, sans garde d'impression ni export JSON, comme le bloc :
  `gothicReport` rend une chaîne vide hors fenêtre [V] `maker/wasm_api.cpp:911-917`.
- **Non construits ni exécutés ici** : le module WebAssembly et `check_module.mjs` (pas
  d'Emscripten local) ; la page gothique n'est pas ouverte dans un navigateur **[H]**.
- `sinaia`, `cgarchi-cli/mcp`, `maker/probes` : aucun compte figé (recherche textuelle).

**Comptes [M].**
- `*rose*:*Rose*:*gothic*` : 653 → 658, les 653 d'avant plus les 5 tests actifs de RG4.
- `*grammar*:*Grammar*:*temple*:*column*` : 427 → 428 (15 désactivés), la liste d'avant plus `TEST_cgarchi_gothic_rose_catalog.every_bound_is_inside_the_grammar_domain`, que le filtre attrape par son nom.
- `*cggraph*:*Cggraph*:*catalog*:*Catalog*:*solidify*` : 369 → 374, la liste d'avant plus les 5 tests actifs de RG4 (filtre `*catalog*`).
- `git diff --stat` sur `shape_grammar_core*` : 0 ligne.

### 1.11 Revue de RG4 (2026-12-19)

La revue juge le lot approuvable, avec deux constats majeurs et quatre mineurs, tous corrigés.

**M2. Exceptions de la dérivation.** `Regenerate` laissait sortir `std::logic_error`,
`length_error`, `out_of_range` et `bad_alloc`, alors que la colonne classique attrape
`std::exception`. Corrections :
- `LastError`, `Warnings`, `Layers` et le maillage sont remis à zéro **avant** la dérivation ;
- la dérivation est enveloppée : une `std::exception` est inscrite au rapport en
  `ConstructionFailed` (« exception : … »), donc `LastError` = « construction_failed : exception :
  … », et le maillage est vide ;
- la dérivation passe par `Derive (params)`, protégée et virtuelle (par défaut, `DeriveRose`). Les
  tests la remplacent par une classe dérivée : aucun code de test dans la production ;
- nouveaux tests : `an_exception_of_the_derivation_is_a_named_error` (les quatre exceptions, après
  un appel réussi qui laisse un avertissement et des calques) et
  `an_error_then_a_success_leaves_no_trace`.

**M1. Le maker n'exposait ni l'erreur ni les avertissements de la rose.**
- `shapeError` et `shapeWarnings` (`maker/wasm_api.cpp`) reconnaissent `ParameterizedGothicRose`.
- Export : les formes classiques ne refusent jamais. Elles rendent un maillage vide en échec et
  nomment la cause par `shapeError` ; la fenêtre exporte un maillage non strict avec `warning`. La
  rose suit les deux : `gothicExportGuard` exporte une rose en `MeshNotStrict`, avec `warning` =
  `Warnings ()`. `gothicPrintReport`, garde du STL, la traite de même.
- `gothic.js` : après chaque affichage, l'erreur (`Erreur : …`) ou les avertissements
  (`Avertissement : …`) vont dans la bannière. C'est le patron de `orders.js`, seule page qui lisait
  déjà `shapeWarnings` ; aucune page ne lisait `shapeError`. La bannière n'est effacée que si elle
  portait l'un d'eux, pour garder le rapport d'un chargement JSON de la fenêtre.
- Vérifié ici :
  - `node --check` sur `gothic.js` et `exporters.js` ;
  - `wasm_api.cpp` passé à `cl /Zs` (analyse seule, hors `__EMSCRIPTEN__`) : 0 erreur, et une faute
    volontaire dans la branche rose de `shapeError` est vue (C2039) **[M]**.
- **Non vérifié** : `gothicExportGuard` et `gothicPrintReport` sont sous `#ifdef __EMSCRIPTEN__`
  (l. 487-901) et ne sont pas compilés en natif. Le module, `check_module.mjs` et la page n'ont pas
  tourné **[H]** (Dt-160).

**Mineurs.**
- m1 : commentaire du compte des formes de `tu_cggraph_nodes.cpp`, « 25 cgmesh + 3 gothiques +
  3 classiques ». Le « 28 formes par l'adaptateur générique » plus haut dans le même test passe
  à 30.
- m2 : `gothic_parametric_catalog.h`, « trois listes », recoupé à la largeur des voisines.
- m3 : la covariance compare aussi les maillages. Mêmes faces (indices égaux), z égaux.
  - Sommets XY ramenés à la même échelle : écart relatif au rayon de 4,5 à 4,9e-8 selon la tête
    **[M]**.
  - Le seuil de 1e-9 demandé n'est **pas atteignable** : le maillage est en `float` (RC-3, un seul
    passage en `float` à l'extrusion), et deux arrondis indépendants diffèrent d'un ulp de `float`.
  - Seuil retenu pour le maillage : `FLT_EPSILON` (1,19e-7) relatif au rayon ; les régions `double`
    restent à 1e-9 (écart 0).
- m4 : `judge` distingue une troisième issue, « gardé malgré `MeshNotStrict` ». Aucune combinaison
  plate n'y mène (Member width ≥ 0,001). Elle est atteinte par une dérivation remplacée (variante de
  la grammaire où `membre` = 0) dans le nouveau test `a_non_strict_mesh_is_kept_and_reported`, qui
  couvre la branche « maillage gardé ». Matrice L18 : 7 stricts, 0 gardés, 11 erreurs nommées.

**Cas négatifs**, une mutation à la fois, build instrumenté (`ROSE_MUT`), original remis et contrôlé
par `cmp` :

| Mutation | Rouges |
|---|---|
| 1. `try` retiré | `an_exception_of_the_derivation_is_a_named_error` |
| 2. `Warnings` non remis à zéro | idem |
| 3. `Layers` non remis à zéro | idem |
| 4. X du maillage × (1 + 1e-6 × D / 200) | covariance (maillages), matrice (étendue à D = 600) |
| 5. `MeshNotStrict` traité en erreur | `a_non_strict_mesh_is_kept_and_reported` |
| 6. `LastError` non remis à zéro | `an_error_then_a_success_leaves_no_trace` |

**Nettoyage.** `status_after.txt` comptait 280 chemins absents de `status_before.txt`, tous non
suivis (`??`) et aucun répertoire. 278 fichiers ont été supprimés ; `tmp/` et
`tmp_gothic_micro_maker_d4_segment_network.json` étaient déjà absents. Aucun fichier suivi, aucun
chemin de `before` touché. Après coup, `git status` ne diffère de `before` que par
`maker/wasm_api.cpp` et `maker/web/js/exporters.js`, modifiés par M1.

**Comptes [M].**
- `*rose*:*Rose*:*gothic*` : 658 → 661, la liste d'avant plus les 3 nouveaux tests (exception, erreur puis succès, maillage gardé).
- `*grammar*:*Grammar*:*temple*:*column*` : 428 → 428, même liste.
- `*cggraph*:*Cggraph*:*catalog*:*Catalog*:*solidify*` : 374 → 377, la liste d'avant plus les 3 mêmes.
- `git diff --stat` sur `shape_grammar_core*` : 0 ligne.

### 1.12 Décisions de l'utilisateur sur RG4 (2026-12-19)

Les défauts de RG4 sont acceptés.
1. **Dt-158** : on s'en tient à l'affichage de l'erreur dans le maker (revue de RG4). Pas de borne
   dynamique sur Eye ratio pour l'instant.
2. **Dt-159** : le maillage est en mètres, unité du diamètre. La borne de 600 reste **provisoire
   et sans source**.
3. **Dt-161** : le banc `Regenerate` désactivé sera traité plus tard, avec Dt-153.

Inscrites à la dette (§4.7).

### 1.13 R3 — rugosité, SVG des trois calques, `cgarchi-cli rose` (2026-12-19)

**Livré.**
- `src/cgarchi/gothic_rose_roughness.{h,cpp}` (espace `cgarchi::roughness`) : instrument de
  rugosité de la piste E. C'est une fonction pure sur des anneaux, indépendante de la rose :
  - `FilledBitmap` (dessin plein) et `LineBitmap` (dessin au trait) ;
  - `CountBoxes` (s5..s8, boîtes de 32, 16, 8 et 4 px) ;
  - `FromCounts` et `Measure` (Ps, Pr, formules de M14).
- `src/cgarchi/gothic_rose_drawings.{h,cpp}` (espace `cgarchi::shape_grammar`) : les trois
  dessins de M16, lus dans le `RoseDerivationContext` :
  - `RoseLayersToSvg` : calques `verre`, `pierre` et `lignes` ;
  - `MeasureRoseAreas` : aires et écart de partition au cadre accroché ;
  - `MeasureRoseRoughness` : Ps et Pr des trois dessins.
  - Chaque fonction refuse un contexte sans pierre (`std::invalid_argument`).
- `cgarchi-cli rose svg <sortie.svg> [--param k=v]...` et `cgarchi-cli rose roughness [--param
  k=v]...`. Elles dérivent `rose-roue/v2` par `DeriveRose` et rendent un JSON comme les autres
  commandes :
  - un refus porte le rapport, code 1 ; une ligne de commande invalide rend le code 2 ;
  - `roughness` joint la bande m ± 2σ de SH pour la pierre et le verre, indicative.
  - En-tête de `main.cpp` mis à jour.
- `architecture_gothic_2d_io` (SVG de la fenêtre) n'est **pas** touché : `toSvg` ne prend qu'un
  `WindowGeometry`, et la rose a sa propre fonction. La comparaison à l'octet du SVG de la fenêtre
  est donc sans objet.

**Définition de la rugosité retenue** (M14 ; RC-11, **proposée**, point de décision).
- Ce que la source fixe : la formule de Ps et Pr, l'image de 1024 px de large, les grilles de 32,
  16, 8 et 4 px, et « boîte contenant du noir ».
- Ce qu'elle ne fixe pas, et la lecture proposée :
  - **cadrage** : le disque canonique (Ø 200) occupe l'image, soit 1024 × 1024 px, 0,195 unité
    canonique par pixel ;
  - **dessin plein** : un pixel est noir si son centre est dans la région, règle pair-impair ;
  - **dessin au trait** : polyligne fermée d'un pixel, chaque cellule traversée est noire
    (couverture 4-connexe) ;
  - **grille des boîtes** : ancrée au coin haut gauche ;
  - **trois dessins** : pierre (parties pleines), verre (parties vitrées), lignes = contours de la
    pierre (enveloppe et trous).
- Les bandes de SH sont faites sur des redessins au trait fin. Le choix de la rastérisation et du
  cadrage déplace Ps (réserve R3) : la bande reste indicative.

**Critères R3 [M]** (`test/tu_cgarchi_gothic_rose_drawings.cpp`, MSVC Release) :
- **(a)** Vecteur de Troyes : Ps = 1,332389 et Pr = 1,544177, dans 1,3324 ± 1e-4 et 1,5442 ± 1e-4.
- **(b)** Détecteur :
  - carrés pleins de 1024, 700 et 333,3 px : Ps = 1,978, 1,957 et 1,953, dans [1,9 ; 2,05] ;
  - segments d'un pixel au trait : horizontal 1,000, vertical 1,000, diagonal 0,999, oblique
    (pente 0,44) 0,993, dans [0,95 ; 1,1].
  - Balayage de 0 à 90° par degré, segment de 1 000 px, test désactivé
    `DISABLED_segment_roughness_over_angles` : Ps va de **0,949 (24°)** à 1,031 (36°). Le minimum
    passe sous 0,95. Par décision du 2026-12-19 (§1.15), (b) porte sur les segments nommés et
    cette dispersion n'est pas un critère : elle est consignée comme propriété de l'estimateur Ps
    (Dt-163, close).
- **(c)** SVG, 30 cas (n ∈ {6, 8, 12, 16, 24} × 2 phases × 3 têtes) :
  - en-tête XML, `viewBox="-100 -100 200 200"`, `width`/`height` = diamètre en mm ;
  - 3 `<path>`, 2 `fill-rule="evenodd"`, trois calques non vides ;
  - pierre en n + 2 sous-chemins (1 enveloppe + n + 1 trous), verre en n + 1, lignes égales à la
    pierre ;
  - sommets relus dans le SVG égaux à ceux du contexte, au bit près ;
  - |A(pierre) + A(verre) − A(cadre accroché)| relu dans le SVG : **0** (seuil 1e-6 × A(cadre) ;
    prédiction 1e-12 × A_D confirmée).
- **(d)** Rose par défaut (n = 12, vide_sur_axe, plein cintre) :

  | Dessin | s5 .. s8 | Ps | Pr | Bande SH de Ps |
  |---|---|---|---|---|
  | pleines (pierre) | 480 ; 1 372 ; 4 540 ; 15 924 | **1,810** | 1,688 | [1,556 ; 1,980] : dedans |
  | vitrées (verre) | 736 ; 2 784 ; 10 212 ; 38 856 | **1,987** | 1,904 | [1,711 ; 2,019] : dedans |
  | dessin (lignes) | 452 ; 1 132 ; 2 360 ; 4 752 | **1,056** | 1,124 | m ± 2σ = [0,995 ; 1,743], sans motif statistique |

  La prédiction (Ps des parties pleines dans [1,556 ; 1,980]) est tenue. Ce n'est pas un critère
  bloquant (réserve R3).
- **Rastérisation pleine** : le nombre de pixels noirs de la pierre est égal à son aire en pixels,
  à 0,16 % près (224 536 contre 224 890 au plein cintre). Le centre de l'œil est blanc et le cadre
  est noir.

**Vérification du SVG, vue.**
- Rendu par Edge headless (`--screenshot`), en 800 × 800, et lu en image :
  - défaut : 12 compartiments en plein cintre, un compartiment sur l'axe vertical en haut, œil
    au centre, verre visible à travers les trous de la pierre ;
  - n = 16, `rayon_sur_axe`, trilobée, Ø 4 : un membre sur l'axe vertical, 16 têtes trilobées.
- La structure est contrôlée par le test (c) : compte des chemins et des sous-chemins, relecture
  des sommets.

**Anomalie trouvée et corrigée pendant le lot.** Le premier tracé au trait donnait Ps = 1,171 sur
le segment oblique.
- Cause : le parcours de cellules départage un croisement exact d'un coin de grille selon le sens
  du segment, et un anneau fermé trace le segment aller et retour. L'union des deux tracés épaissit
  la ligne à la résolution fine (s8 = 384 au lieu de 358 ou 359).
- Établi par un script Python qui reproduit l'algorithme : aller seul 0,993 ; retour seul 0,985 ;
  union 1,171.
- Correction : les extrémités d'un segment sont ordonnées avant le parcours. Le segment oblique
  revient à 1 431 pixels et Ps = 0,993.

**Cas négatifs**, une mutation à la fois, build instrumenté (`ROSE_MUT`), originaux remis et
contrôlés par `cmp` :

| Mutation | Critère | Rouges |
|---|---|---|
| 1. coefficient 9 → 8 dans Ps | (a) | vecteur de Troyes, détecteur, rose par défaut |
| 2. trait : première cellule seulement | (b) | détecteur, rose par défaut |
| 3. plein : remplissage de la première à la dernière intersection (trous ignorés) | rastérisation | aire de la pierre |
| 4. SVG : dernier anneau omis | (c) | partition |
| 5. SVG : Y non retourné | (c) | partition |
| 6. tailles de boîtes inversées | (b), (d) | détecteur, rose par défaut |
| 7. extrémités non ordonnées | (b) | détecteur (segment oblique) |

**CLI [M]** : `rose roughness` rend les valeurs du test (d) ; `rose svg` rend des aires dont
l'écart vaut 0. Codes de retour : 0 en succès ; 1 sur refus (`oeil=0.45 membre=0.08` →
`invalid_parameter (oeil)`) ; 2 sans chemin ou sur option inconnue. Aucun test automatique ne lance
la CLI (Dt-164, à joindre à Dt-154).

**Comptes [M].**
- `*rose*:*Rose*:*gothic*` : 661 → 667, la liste d'avant plus les 6 tests actifs de `TEST_cgarchi_gothic_rose_drawings`.
- `*grammar*:*Grammar*:*temple*:*column*` : 428, même liste (15 désactivés).
- `*cggraph*:*Cggraph*:*catalog*:*Catalog*:*solidify*` : 377, même liste.
- `git diff --stat` sur `shape_grammar_core*` : 0 ligne.

### 1.14 Revue de R3 (2026-12-19)

La revue juge le lot approuvable, sans constat bloquant ni majeur, avec six mineurs. Tous sont
corrigés.

1. **Locale.** `snprintf "%.*g"` suit `LC_NUMERIC` : sous une locale à virgule décimale, le SVG
   aurait été corrompu.
   - Les nombres du SVG sont maintenant écrits par `std::to_chars`, la forme la plus courte qui se
     relit à l'identique.
   - Toolchain : `to_chars` sur les flottants est déjà employé dans `cgarchi` (`parameterized_classical.cpp`,
     `parameterized_classical_json.cpp`) et compilé par toutes les cibles de la CI, Emscripten
     compris. ci-linux prend le GCC d'`ubuntu-latest`, sans version épinglée (≥ 11 requis) **[H]**,
     déduit de l'image, non lu dans un journal de CI.
   - Le test relit le SVG par `std::from_chars`.
   - Nouveau test `svg_does_not_depend_on_the_process_locale` : sous `fr_FR.UTF-8` (contrôle :
     `snprintf ("%g", 0.5)` donne « 0,5 »), le SVG est identique à l'octet à celui de la locale C,
     et la balise `<svg>` et les attributs `d` ne contiennent aucune virgule **[M]**. Le test saute si
     aucune locale à virgule n'est installée.
   - Le texte du `<title>` contient des virgules de ponctuation : le contrôle se limite donc aux
     attributs numériques.
2. **Coordonnées hors de la plage d'un `int`, ou non finies.**
   - Un sommet non fini est refusé (`std::invalid_argument`, « sommet non fini »).
   - Plein : un intervalle hors de la fenêtre est sauté avant toute conversion.
   - Trait : chaque segment est découpé à l'image (Liang-Barsky) avant le parcours ; un segment
     intérieur n'est pas modifié.
   - Nouveau test `raster_survives_far_and_non_finite_coordinates` : NaN et infini refusés ;
     triangle jusqu'à x = 3e9 ; polygone entièrement à 3e9 (0 pixel) ; segments de −1e12 à 1e12
     (1 024 pixels à l'horizontale, 2 047 en diagonale) ; durée 0,002 s **[M]**.
3. `cgarchi-cli rose` rend sous `parameters` les paramètres instanciés, défauts compris, comme
   `grammar` (`Instantiate`). Avant la correction, `{}` sans `--param` ; après, les 8 paramètres
   **[M]**.
4. Les casts à la C et les casts fonctionnels de `gothic_rose_roughness.{h,cpp}` sont remplacés
   par `static_cast`.
5. Le `viewBox` déborde du disque d'une demi-épaisseur du trait des lignes (0,1) :
   `"-100.1 -100.1 200.2 200.2"`. `width` et `height` gardent l'échelle (9 609,6 mm à Ø 9,6).
   - Rendu vu (Edge headless) : le contour extérieur est entier sur tout le bord.
   - Les critères (c) relus dans le SVG restent verts (écart 0).
6. `cgarchi-cli rose roughness` ne crée plus d'image pour en lire la hauteur : la nouvelle fonction
   `roughness::ImageHeight` la donne sans allocation.

**Cas négatifs**, une mutation à la fois, build instrumenté (`ROSE_MUT`), originaux remis et
contrôlés par `cmp` :

| Mutation | Rouges |
|---|---|
| 1. `snprintf "%.*g"` remis | locale (virgules ; SVG différent), et (c) (`viewBox` écrit « 100.09999999999999 ») |
| 2. sommets non finis acceptés | entrées lointaines (NaN non refusé) |
| 3. intervalle hors fenêtre non sauté | entrées lointaines : violation d'accès (SEH 0xc0000005), UB réelle |
| 4. découpe des segments retirée | délai de 60 s dépassé (code 124) : parcours non borné |
| 5. marge du `viewBox` retirée | (c) (`viewBox` attendu) |

Le point 3 (CLI) n'a pas de test automatique (Dt-164) ; il est vérifié à la main.

**Comptes [M].**
- `*rose*:*Rose*:*gothic*` : 667 → 669, la liste d'avant plus `svg_does_not_depend_on_the_process_locale` et `raster_survives_far_and_non_finite_coordinates`.
- `*grammar*:*Grammar*:*temple*:*column*` : 428, même liste.
- `*cggraph*:*Cggraph*:*catalog*:*Catalog*:*solidify*` : 377, même liste.
- `git diff --stat` sur `shape_grammar_core*` : 0 ligne.

### 1.15 Décisions de l'utilisateur (2026-12-19, R3)

1. **Dt-163, critère (b)** : (b) valide le détecteur sur les segments nommés (horizontal, vertical,
   diagonal et oblique testés), et la borne de 0,95 est conservée. La dispersion de Ps selon
   l'angle n'est pas un critère : 0,949 à 24° mesuré, 0,914 en comptage idéal. C'est une
   propriété de l'estimateur Ps, consignée ici. Le contrat (§9, ligne R3 (b)) est réécrit en ce
   sens, et Dt-163 est close.
2. **RC-11, rastérisation** : arrêtée. Le disque occupe toute l'image de 1024 px ; un pixel est noir
   si son centre est dans la région (pair-impair) ; le trait fait 1 px. Dt-162 est close sur la
   lecture ; seule reste la confrontation à Paris ouest (R4).
3. **RC-10, SVG** : arrêtée. Repère canonique de Ø 200, taille physique en mm, `viewBox` avec la
   marge du trait. Dt-165 reste ouverte sur les couleurs et l'épaisseur du trait seulement.

Le **MVP** (R0, RG0 à RG4, R3) est livré (`rose_grammar_plan.md` §5).

### 1.16 R4-0 — contrat de `rose-zones/v2`, relevé, esquisse, harnais R4-h (2026-12-19)

Plan : `rose_r4_plan.md` (validé le 2026-12-19 : P1, F0 puis F1, T0, défauts de QR4-1 à QR4-9,
R4-4 inclus).

**Livré.**
- `src/cgarchi/docs/rose_zones_contract.md` : contrat de `rose-zones/v2` et de l'extension R4 de la
  bibliothèque `rose`. Il porte les paramètres et domaines, les terminaux nouveaux ou étendus (ceux
  de R4-4 marqués), les rôles et niveaux, les refus RF-11 à RF-16, le format et le contenu du
  préréglage, la CLI, l'esquisse et sa dérivation à la main, le relevé consolidé (§9), le harnais
  R4-h (§10) et QR4-9 (§11). Document distinct du contrat de RG0, pour ne pas faire relire la roue à
  chaque lot (justification en tête du contrat).
- `rose_grammar_contract.md` : une ligne d'en-tête renvoie aux deux amendements de R4 (rôle
  `ecoincon`, secteur à plusieurs anneaux). `rose_r4_plan.md` : une ligne d'en-tête renvoie à
  l'exécution.
- `test/tu_cgarchi_gothic_rose_zones_sketch.cpp` : 7 tests. L'esquisse y est chargée par
  `LoadGrammar`, instanciée et dérivée par le noyau, contre une bibliothèque `rose` factice qui
  déclare les terminaux du contrat et journalise ses appels. Le fichier est ramassé par le
  `file(GLOB … CONFIGURE_DEPENDS)` de `test/CMakeLists.txt:11` : aucune modification du CMake.
  La grammaire n'est pas embarquée dans `cgarchi` (R4-2).
- Registre (§3) : C1 requalifiée, C1-P, C3 corrigée, C4 et C4-P, C8 à C13, RC-12 à RC-14. Dette
  (§4.9) : Dt-155 et Dt-138 closes pour Paris, Dt-146 confirmée, Dt-137 requalifiée, Dt-166 à
  Dt-177.
- Hors dépôt, dans `…\scratchpad\r4h\` : harnais R4-h (`r4h.cpp`, `r4h_bits.cpp`), extraction des
  figures du PDF de SH (`pdfprobe.py`, `pdfext.py`), forme close de C1-P (`c1p.py`).

**R4-h [M]** (contrat §10). Instrument C++ `roughness::Measure` sur les bitmaps « Paris » de SH
(planches fig. 6 et 7 ; seuil 128, recadrage serré, 1 024 px, plus proche voisin) :
- pleines : Ps = 1,7772 (−0,0128), Pr = 1,7296 (−0,0104) ;
- vitrées : Ps = 1,9759 (−0,0041), Pr = 1,8577 (−0,0023) ;
- seuil ±0,02 : **vert** sur les quatre valeurs. Seuil inversé : Ps = 1,9310 et 1,7819, **rouge**.
- Sur les pleines, les comptes s5..s8 sont ceux du prototype Python au compte près. Sur les
  vitrées, le plus proche voisin de PIL et celui du harnais diffèrent de 6 099 pixels : 0,0026 sur
  Ps. Relu sur le bitmap de PIL, `Measure` redonne le prototype (1,9733). RR4-2 est levée.

**QR4-9 [M]** (contrat §11). Les figures 5 à 7 du PDF de SH sont **raster**, pas vectorielles :
JPEG en gris (fig. 5), masques CCITT d'un bit de 2 630 × 4 370 et 2 599 × 4 264 px (fig. 6, 7). Le
gain sur les planches n'est que de 4 % en résolution. R4-h y donne Ps = 1,7820 et 1,9815, vert.
**RR4-1 reste ouverte.**

**Constat sur C1-P [E]** (contrat §4.2 ; forme close et bissection indépendante, écart ≤ 2e-15 ;
script `C:\Users\c_lau\AppData\Local\Temp\claude\s\718390378158\scratchpad\r4fix\d3check.py`). Tête
extérieure de P : n = 24, clé 96, colonnette 2,7 ; seuil de R4-g : lobe 3,3 ± 0,4, soit r ≤ 3,70.
- Sous (ρ, κ) = (0,35 ; 0,95) : r = 3,7015 > 3,70, **R4-g rouge** ; flèche 5,328 contre 7,2 relevés ;
  naissance à 90,67 contre des centres latéraux relevés à ≈ 88,8. Tête intérieure : r = 3,916
  contre 2,7.
- Sous (0,35 ; 1,06) : r = 3,61, flèche 7,35, naissance y_n = 88,65 (relevé ≈ 88,8) ; R4-g vert
  prédit. Tête intérieure : r = 3,75, flèche 7,81, y_n = 45,19, contre r ≈ 2,7 relevé, soit
  + 1,05 **[E]** (non corrigé : D-4, Dt-167).
- Ajustement libre sur (r, flèche) = (3,3 ; 7,2) : κ ≈ 1,21, ρ ≈ 0,32 (r 3,31, flèche 7,20).
- La flèche est mal conditionnée près de la borne du domaine : à κ = 0,95, elle passe de 4,4 à 7,7
  quand ρ va de 0,345 à 0,38.
- Le relevé donne d/2r ≈ 1,04 à 1,08 : les lobes de Paris ne sont pas sécants. Point D-3 ci-dessous.

**Décisions prises en cours de lot, à soumettre à l'utilisateur.**
1. **D-1, document distinct** pour le contrat de R4 (`rose_zones_contract.md`), plutôt qu'une
   section de `rose_grammar_contract.md`.
2. **D-2, RC-12 : `lobe` et `recouvrement` passent en unité `ratio`.** L'unité `1` est arrondie à
   l'entier par le noyau [V] `shape_grammar_core.cpp:493-499`, mesuré par le test
   `a_ratio_under_the_count_unit_is_refused` (refus `evaluation`). `ratio` y désigne un rapport
   sans dimension dont la clé nomme le dénominateur, et non une fraction de Ø. Précédent :
   `elancement` de la colonne [V] `shape_grammar_column.cpp:447`. Sans amendement du langage.
3. **D-3, tête C1-P de Paris : tranchée par l'utilisateur le 2026-12-19, issue (c)**, κ = 1,06 (milieu
   du relevé d/2r 1,04 à 1,08), ρ = 0,35, pour R4-1. Chiffres **[E]** au constat ci-dessus et au
   contrat §4.2.
   - (a) écartée : garder κ = 0,95 comme convention publiait un écart connu d'avance, R4-g **rouge**
     (r = 3,7015 > 3,70) et une flèche de 5,33 contre 7,2.
   - (b) écartée : mesurer ρ comme le relevé, r / (x_l + r), avec des lobes latéraux en retrait des
     flancs, change la construction des lobes latéraux ; elle n'a pas été chiffrée.
   - (c) retenue : r = 3,61, flèche 7,35, y_n = 88,65 contre ≈ 88,8 relevé. Elle exige une
     définition du raccord entre lobes voisins non sécants, que ne fixe aucune source : convention
     C13 à définir en R4-1 (Dt-177).
   - Conséquences, reportées au contrat : `recouvrement` passe au domaine 0..1,5 (borne haute
     RC-14), défaut 1,06 ; le `require recouvrement < 1` est retiré ; RF-12 garde ses deux
     conditions, justes pour κ ≥ 1 (contrat §3.4) ; préréglage `paris-ouest` : `recouvrement = 1.06`.
4. **D-4, une seule tête** (`tete`, `lobe`, `recouvrement`) pour les deux zones. La tête intérieure
   de Paris (lobe central surhaussé, avec un col ; r/W ≈ 0,30, hors du domaine à κ = 1,06, borne 0,3205) n'est
   pas représentée (Dt-167).
5. **D-5, défauts de la grammaire = préréglage** `paris-ouest`. Un test de R4-3 les tient égaux.
6. **D-6, F0 et F1 dans la même grammaire**, par les paramètres `fond` (`arc`, `decale`) et
   `ecoincons` (`aveugles`, `ajoures`). `fond_exterieur` ne sert qu'à F0. Le préréglage passe à
   `decale` et `ajoures` en R4-4.
7. **D-7, rôle porté par le secteur.** `rose.pose` ajoute un champ par anneau, avec le rôle du
   secteur. Rôle nouveau `RoseFieldRole::Spandrel`, d'identifiant `ecoincon`, sur le patron de
   `Eye` / `oeil`.
8. **D-8, écoinçons.**
   - Le `membre` de `rose.ecoincon` reçoit `colonnette` : la largeur n'est pas relevée (Dt-170).
   - Un vide vide ou non simple donne `FeatureDropped` (`ecoincons`), et non un refus **[H]**.
9. **D-9, CLI.**
   - Le préréglage est appliqué d'abord, puis `--param` le remplace ; le JSON liste les
     paramètres remplacés.
   - `--grammar` absent : grammaire du préréglage, sinon `rose-roue/v2`.
   - Code 2 pour un préréglage inconnu, illisible ou de grammaire contradictoire.
10. **D-10, format du préréglage** : pas de commentaire en fin de ligne, pour qu'une source puisse
    contenir `#`.
11. **D-11, `epaisseur`** : le préréglage ne la fixe pas (0,3 m, RC-8). Les profondeurs relevées
    (0,226 / 0,175 / 0,34 m) relèvent de R7.
12. **D-12, `rose.couple`** reçoit `compte` = n_ext explicitement. Il le vérifie contre le compte de
    `si` (RF-13), plutôt que de le déduire : les angles et les comptes restent écrits par la
    grammaire (RC-5).

**Écarts au plan.**
- « Cadre au PPCM » (R4-1) : rien à faire dans la bibliothèque. La grammaire passe
  `compte = n_ext`, multiple de `n_int`, et RC-2 suffit.
- Les rôles du plan s'écrivent `Ecoincon` ; le contrat et le code suivent l'énumération existante :
  `RoseFieldRole::Spandrel`, identifiant `ecoincon` (D-7).
- Ancres : le plan écrit `rose.couple(si, tete) {…} -> se` et `rose.ecoincon(se)` [V]
  `rose_r4_plan.md:217`. L'esquisse lie `sp` : `se` est déjà l'ancre de l'alternative F0 de
  `ZoneExterieure`, et chaque alternative lie une ancre distincte (contrat §7).
- La consigne demandait d'ajouter le test au CMake : le GLOB le ramasse, aucune ligne n'est
  ajoutée.
- D-3 (c), décision de l'utilisateur : C1-P prend κ = 1,06 au lieu de 0,95 (QR4-2) et admet κ ≥ 1,
  que le plan excluait (§2.2, critère R4-a). Le plan porte l'amendement dans sa ligne de statut.
- Citation recalée, sans changement de fond : le plan (`rose_r4_plan.md:160`) et le contrat (§3.1)
  citaient `rose_grammar_contract.md:179-180` pour le nombre d'appels non borné de `rose.oeil` ; le
  texte est aux lignes 182-183 depuis l'ajout de l'en-tête de R4 (3 lignes).

**Cas négatifs** de l'esquisse : dix mutations, une à la fois, texte de `kSketch` modifié, build,
tests de l'esquisse, original remis et contrôlé par `cmp` (contrat §7.2 ; `mut.py`, `mutrun.sh`
dans `C:\Users\c_lau\AppData\Local\Temp\claude\s\718390378158\scratchpad\r4fix\`) : toutes rouges.
- Ma, phase de l'œil à `phi_ext` : 3 / 7 ; Mb, `membre = arcature` en zone extérieure F0 : 2 / 7 ;
  Mc, poses d'écoinçon à `phi_ext + …` : 1 / 7 ; Md, `lobe` retiré de la zone intérieure : 4 / 7.
  Ces quatre mutations de la revue restaient vertes (7 / 7) avant la comparaison complète des appels.
- M1, liaison dans une règle de multiplicité 2 : 7 / 7, `ancre-dupliquee` au chargement ;
  M2, φ₀ extérieur à 90° : 2 / 7 ; M3, `require n_ext == 2 * n_int` retiré : 1 / 7.
- M4, borne de `lobe` en 1 / (2 + κ) : 1 / 7 ; M5, `require` sur `n_int` retiré : 1 / 7 ;
  M6, défaut de `recouvrement` à 0,95 : 4 / 7.
Le harnais R4-h a été vu rouge sous seuil inversé (ci-dessus).

**Comptes [M]** (MSVC Release, `build/r0`, `TU.exe` lancé depuis la racine du worktree).
- Au livrable initial : `*rose*:*Rose*:*gothic*` 669 → 676, la liste d'avant plus les 7 tests de
  `TEST_cgarchi_gothic_rose_zones_sketch` ; `*grammar*:*Grammar*:*temple*:*column*` 428 → 428 ;
  `*rose*:*Rose*:*grammar*:*Grammar*` 340 → 347.
- Après les corrections de revue, avant comme après :
  - `*rose*:*Rose*` : 91 passés, 5 désactivés (96 listés) ;
  - `*grammar*:*Grammar*:*temple*:*column*` : 428 passés, 15 désactivés (443 listés) ;
  - listes de tests identiques (`--gtest_list_tests`) : les 7 tests de l'esquisse gardent leur nom.
- **R4-k.** `git diff --stat` sur `shape_grammar_core*` : 0 ligne.
  - Ce contrôle ne peut pas échouer sur `grammar_rose_wheel.grammar` et `parameterized_gothic_rose*`,
    qui ne sont pas suivis (`??`) : le contrôle est leur empreinte sha256 (`sha256sum`), à
    recalculer à chaque lot de R4. Valeurs de référence, relevées avant et après les corrections de
    revue du 2026-12-19, identiques :
    - `src/cgarchi/data/grammar_rose_wheel.grammar` :
      `940aab836f4c230a748dc0c4d70ac028f0f336cb7bc5547f07d060d1e832af8a` ;
    - `src/cgarchi/parameterized_gothic_rose.cpp` :
      `52d920fef5e908bf683236ca3151940f63c162df8d96e3ade80e6d46e1c692b4` ;
    - `src/cgarchi/parameterized_gothic_rose.h` :
      `79f1dbcd3a2fa3b5a0664cf6446d73e51e8bf573522fa685795414c5baa1eb43`.

**Corrections de revue (2026-12-19).**
- MAJ-1, D-3 : constat chiffré (R4-g rouge sous (a), issue (c) chiffrée), puis décision de
  l'utilisateur, issue (c) ; contrat §2, §3.4, §4.2, §6.2, §7, §9, §12 ; registre C1-P, C12, C13,
  RC-14 ; dette Dt-167, Dt-168, Dt-169, Dt-177.
- MAJ-2 : les tests de dérivation comparent chaque appel au §7.1, clés comprises ; contrat §7.2.
- m-1 : citation recalée (écarts au plan, ci-dessus). m-2 : arcature F0 de 1,17 unité, et non
  ≈ 1,5 (contrat §4.1, HZ-2, C12, prédiction R4-2). m-3 : signe de T− (contrat §4.2, étape 6).
  m-4 : `n_int = 3` sans domaine pour κ ≤ 1, `require` ajouté (contrat §2.2, §3.4). m-5 : empreintes
  ci-dessus, réserve au contrat §1. m-6 : rôle `RoseFieldRole::Spandrel`.
- Nits : 0,4951 ; commentaire du rang d'objet ; en-tête de `kSketch` sans mention de lot ; ancre
  `sp` ; valeur de `lobe` qui sépare deux formules de borne.
- Esquisse : identique à l'octet entre le test et le contrat §7 [M] (`sketchsync.py`, même dossier
  du scratchpad).

**Non fait, non mesuré.**
- Aucune géométrie nouvelle : C1-P, F1 et les écoinçons ne sont décrits que par le contrat. Les
  valeurs de C1-P sont [E].
- Aucun chargeur de préréglage ni aucune option de CLI.
- R4-i, rugosité du préréglage au cadrage de SH : rien n'est dérivable avant R4-3.
- GCC / `ci-linux` (Dt-149).
- Le dessin au trait de SH reste exclu de R4-h (trop pâle, plan §1.4).

### 1.17 R4-1 — géométrie de C1-P, raccord C13, secteur à plusieurs anneaux (2026-12-19)

Plan : `rose_r4_plan.md` §5, lot R4-1 ; contrat : `rose_zones_contract.md` §3.3, §3.4, §4.2, §5.

**Raccord C13, défini avant le code.** Pour κ > 1, chaque lobe s'arrête au point de contact de la
tangente menée du milieu M de [c±, c₀], du côté extérieur, et se raccorde à M par ce segment ; le
redent est M, d'angle 180° − 2 arcsin(1/κ). κ ≤ 1 garde le redent sécant, angle 180° − 2 arcsin κ,
nul à κ = 1. Justification, constructions écartées et conséquences : contrat §4.2 étape 6, registre
C13. Valeurs à P [E] (`…\scratchpad\r41\c13.py`, forme close) : extérieure, tangente de 1,27 unité,
redent de 38,7° ; intérieure, 1,32 unité, même angle (l'angle ne dépend que de κ).

**Livré.**
- `src/cgarchi/gothic_rose.{h,cpp}` :
  - `JambTrefoil` (ρ, κ), `JambTrefoilHead`, `jambTrefoilHead`, `jambTrefoilCompartment` (C1-P avec
    C13) ; anneau au même plan que C2 (coin bas droit, tête, fond), arcs lobe droit, lobe de tête,
    lobe gauche, fond ; lobe gauche image miroir du droit ; lobe de tête en nombre pair de
    segments (clé sommet) ;
  - `RoseSector` et `posed (const RoseSector &, double)` (contrat §3.3) ;
  - `springing` coupé en `flanks` et `springAt`, sans changement d'arithmétique (dump identique,
    ci-dessous) ; assemblage de l'anneau mis en commun (`closeCompartment`).
  - `Head`, `compartment`, `kTrefoilLobeRatio` et son `static_assert` : inchangés.
- `src/cgarchi/shape_grammar_rose.{h,cpp}` : `rose.compartiment` reçoit `trilobee_piedroits` et les
  clés facultatives `lobe`, `recouvrement` (`ratio`) ; RF-11 (« lobe requis pour
  trilobee_piedroits ») ; RF-12 par les refus de `gothic_rose` ; chute à r < `membre` / 2 comme C1 ;
  l'objet secteur porte les anneaux, le rôle et le `compte` ; `rose.pose` ajoute un champ par
  anneau, avec le rôle du secteur. Grammaire `rose-zones/v2` embarquée et CLI : non faites (R4-2).
- `test/tu_cgarchi_gothic_rose.cpp` : 7 tests ajoutés (suite `TEST_cgarchi_gothic_rose`).
- `test/tu_cgarchi_gothic_rose_trefoil_jambs.cpp` : 6 tests (suite
  `TEST_cgarchi_gothic_rose_trefoil_jambs`), sur une grammaire d'essai à une couronne écrite dans le
  test (`essai-piedroits/v2`) ; le GLOB de `test/CMakeLists.txt:11` le ramasse.
- Contrat : §3.3 (implémentation du secteur), §3.4 (refus du point de tangence, D-14), §4.2 (C13,
  valeurs mesurées), §12 (HZ-1 mesurée, HZ-6). Registre : C1-P, C13. Dette : Dt-177 mise à jour,
  Dt-178 à Dt-180 (§4.10).

**R4-d [M]** (`jamb_trefoil_lobes_lie_on_their_circles_touch_the_flanks_and_reach_the_key`) sur 55
cas : zones extérieure (54..96, n = 6, 8, 12, 16, 24, 48) et intérieure (20,4..53, n = 4, 6, 8, 12,
16) de P, colonnette 2,7, (ρ, κ) ∈ {(0,35 ; 1,06), (0,35 ; 0,95), (0,35 ; 1), (0,32 ; 1,21),
(0,36 ; 1,5)}. Sommets des lobes sur leur cercle < 1e-9 Ø ; distance du centre latéral au flanc,
droite écrite dans le test, égale à r à 1e-9 Ø ; centre du lobe de tête + r = clé à 1e-12 Ø, sommet
de clé en (0, clé) à 1e-12 Ø ; d/2r = κ et r/W = ρ à 1e-12. Hors domaine : refus nommés testés
(`jamb_trefoil_out_of_its_domain_is_refused_by_name` ; au terminal,
`out_of_domain_lobes_are_a_named_primitive_refusal`).

**R4-e (F0) [M]** (`neighbouring_jamb_trefoil_compartments_are_separated_by_one_member_width`,
patron du test m1 de RG1) : deux compartiments C1-P voisins posés à 360°/n sont séparés de `membre`
à 1e-12 Ø, n = 6 à 48, membre 2,7, 0 et 1.

**C13 [M]** (`jamb_trefoil_cusp_joins_non_secant_lobes_by_tangents_from_the_midpoint_of_centres`) :
à κ > 1 (33 cas), deux sommets entre les arcs, redent à M à 1e-12 Ø, segments tangents à leur lobe à
1e-9 Ø, côté extérieur, angle à 1e-9 rad, cercles disjoints ; à κ ≤ 1 (22 cas), redent commun aux
deux arcs, sur les deux cercles à 1e-12 Ø, angle 180° − 2 arcsin κ à 1e-6 rad.

**Prédictions de R4-0 [M]** (`jamb_trefoil_heads_of_paris_west_match_the_predicted_values`, mesure
sur les cercles émis) :

| Tête | Prédit [E] | Mesuré [M] | Écart |
|---|---|---|---|
| extérieure, n = 24, clé 96 | r 3,608 ; flèche 7,353 ; y_n 88,647 | 3,608120 ; 7,353266 ; 88,646734 | < 5e-4 (arrondi de la prédiction) ; égal à 6 décimales à la forme close (`c13.py`) |
| intérieure, n = 12, clé 53 | r 3,749 ; flèche 7,81 ; y_n 45,19 | 3,748626 ; 7,812389 ; 45,187611 | < 5e-3 (arrondi) ; égal à 6 décimales à la forme close |

Sommets d'un compartiment C1-P : 39 (extérieur de P), 42 (intérieur).

**R4-a, mesure anticipée [M]** (`stone_region_is_valid_at_paris_and_at_the_overlap_limits`) :
couronne d'essai sans œil, zone extérieure de P, n = 12 et 24 : pierre valide, une enveloppe, n
trous, garde non requise, à κ = 1,06, 1 (redent d'angle nul), 0,95 et 1,5. Lève pour ces cas le [H]
de Dt-177 ; R4-a sur `rose-zones/v2` reste à R4-2 (Dt-179).

**Décisions prises en cours de lot, à soumettre à l'utilisateur.**
1. **D-13, raccord C13** : tangentes menées du milieu des centres (ci-dessus). κ = 1 relève de la
   branche sécante (redent unique, pas de segment de longueur nulle), et κ > 1 aussi tant que le
   jeu 2 (κ − 1) r est sous `kJambJoinMinGap` = 1e-12 Ø : un raccord à κ = 1 + 2,2e-16 laissait
   une arête de 1,8e-15 et un anneau non simple (§1.18).
2. **D-14, refus du point de tangence** : le flanc de C1-P monte jusqu'à T+, sous la naissance ;
   T+ au plus à la hauteur du coin du fond est refusé (« naissance de la tête sous le fond : point
   de tangence… »), après les refus de C2 sur la naissance. Ordre des refus : `gothic_rose.h`.
3. **D-15, C1-P hors de `rose::Head`** : une fonction dédiée plutôt qu'une valeur d'énumération,
   pour laisser `compartment`, C1 et le `static_assert` inchangés (Dt-178).
4. **D-16, objet secteur** : anneaux, rôle, `compte` ; l'anneau dont F1 a besoin n'est pas
   désigné avant `rose.couple` (Dt-180).

**Écarts au plan.**
- RF-11, RF-12 et la chute vivent dans le terminal (R4-1) : le plan rangeait les « extensions de la
  bibliothèque » en R4-2 ; seuls la grammaire embarquée et la CLI y restent.
- « Cadre au PPCM » : rien (R4-0).
- R4-a, critère de R4-2, est mesuré par anticipation sur une couronne, à la demande de Dt-177.

**Cas négatifs.** Dix mutations, une à la fois, build, tests des deux suites, originaux remis et
contrôlés par `cmp` puis `sha256sum -c` (`…\scratchpad\r41\mut.py`, `mutrun.sh`) : toutes rouges.

| Mutation | Rouges |
|---|---|
| K1 : κ forcé ≤ 1 dans la construction (`joined = false`) | 3 : R4-d, C13, simple et symétrique |
| K2 : redent au milieu des points de contact, et non en M | 2 : C13, simple et symétrique |
| D1 : x_l = W − r (lobes non tangents aux flancs) | 4 : R4-d, C13, simple, R4-e |
| D2 : y₀ = clé − 1,001 r | 3 : R4-d, C13, valeurs de P |
| D3 : 2,002 κρ dans la forme close (d/2r ≠ κ) | 4 : R4-d, C13, simple, valeurs de P |
| E1 : point de tangence (sin, cos) permutés | 2 : simple et symétrique, R4-e |
| F1 : borne haute de RF-12 retirée | 2 : refus de la géométrie et du terminal |
| S1 : seul le premier anneau du secteur posé | 1 : secteur |
| R1 : RF-11 retiré | 1 : RF-11 |
| R2 : chute jamais appliquée | 1 : chute |

E1 ne rougit pas R4-d, qui mesure le cercle contre le flanc et non le sommet T+ : c'est R4-e qui
le voit.

**Comptes [M]** (MSVC Release, `build/r0`, `TU.exe` depuis la racine du worktree) :
- `*rose*:*Rose*:*gothic*` : 676 → 689 passés, 5 désactivés ; la liste d'avant plus les 13 tests
  ajoutés (7 dans `TEST_cgarchi_gothic_rose`, 6 dans `TEST_cgarchi_gothic_rose_trefoil_jambs`) ;
- `*grammar*:*Grammar*:*temple*:*column*` : 428 → 428 passés, 15 désactivés, liste identique ;
- `*cggraph*:*Cggraph*:*catalog*:*Catalog*:*solidify*` : 377 → 377, liste identique.
- Listes `--gtest_list_tests` comparées par `diff` : seules des lignes ajoutées.

**R4-k [M].**
- `git diff --stat -- 'src/cgarchi/shape_grammar_core*'` : vide, avant et après.
- sha256 de `grammar_rose_wheel.grammar`, `parameterized_gothic_rose.cpp` et `.h` : égaux à ceux du
  §1.16, avant et après.
- `DISABLED_dump_layers`, 30 cas de `rose-roue/v2` (`ROSE_DUMP_HEADS=plein_cintre,brisee,trilobee`),
  relevé avant toute modification puis après : fichiers **identiques à l'octet** (`cmp`), donc à
  17 chiffres. Le découpage de `springing` et l'assemblage commun ne changent aucun sommet.

**Effort.** Prédit 1 à 1,5 j-dev [E]. Mesuré : une session d'agent de ≈ 30 min d'horloge, de
13 h 06 à 13 h 35 (horodatages des fichiers du scratchpad) ; les j-dev humains ne sont pas mesurés.
Réestimation de R4-2 à R4-4 (RR4-3) : §2.

**Non fait, non mesuré.**
- Grammaire `rose-zones/v2` embarquée, `cgarchi-cli` (`--grammar`, `--preset`) : R4-2.
- R4-a, R4-b, R4-c sur `rose-zones/v2` ; balayage de κ autour de 1 (Dt-179).
- R4-g sur des champs dérivés de la grammaire (R4-3) ; la tête mesurée ici est la géométrie seule.
- GCC / `ci-linux` (Dt-149) : les tests de R4-1 comparent des sommets entre unités de traduction
  (tête rendue par la bibliothèque et tête construite par le test) à 1e-12 Ø, non au bit près.

### 1.18 R4-1, corrections de revue (2026-12-19)

Revue de R4-1 (scripts du relecteur : `…\scratchpad\rev41\`) : un HIGH, quatre LOW, trois remarques.
Instruments de la correction : `…\scratchpad\r41fix\` (modèle Python `model.py`, mutations
`mut.py` et `mutrun.sh`, balayage `sweep_test.cpp`, relevés `snap.sh`).

**HIGH — domaine de C1-P.** Les deux conditions de RF-12 sont nécessaires, pas suffisantes :
au-dessus de la borne basse de RF-12, le lobe de tête descend au niveau des lobes latéraux, qui
sortent du cercle de la clé, et le contour de tête peut passer sous le fond. Cas du relecteur, admis
avant la correction : (n = 3, 54..96, ρ = 0,2445, κ = 1,06), \|c±\| + r = 106,71 ; (4, 42,096721..53,
0,2856, 1,06) et (5, 81,781479..96, 0,2403, 1,5), anneau non simple. La bibliothèque ne dépend pas
du `require` de la grammaire : deux refus nommés dans `jambGeometry` (`gothic_rose.cpp`), après
D-14, en `double` (contrat §3.4 et §5) :
- **RF-17** « lobe lateral au-dela du rayon exterieur » : \|c±\| + r > `rayon_exterieur` +
  `kJambContainmentTolerance` (1e-12 Ø, `gothic_rose.h`) ;
- **RF-18** « contour de la tete sous le rayon interieur » : distance minimale à l'origine de T+,
  de la fin du lobe latéral, du début du lobe de tête et des segments C13 < `rayon_interieur`. Sur
  chaque arc de tête, le point du cercle le plus proche de l'origine est hors de l'arc, d'où le
  minimum aux extrémités (contrat §3.4).
- Numérotation : RF-17 et RF-18 à la suite de RF-16, et non en sous-motifs de RF-12 : RF-12 nomme
  une borne en ρ, ces refus nomment une position du contour, sans forme close en ρ.
- Les trois cas du relecteur sont refusés par RF-17 (les deux derniers relèvent aussi de RF-18) ;
  RF-18 seul : (3, 40..53, 0,21, 1,5), contour à 39,18 de l'origine. Tests
  `jamb_trefoil_out_of_its_domain_is_refused_by_name` (géométrie) et
  `lobes_beyond_the_key_or_below_the_bottom_are_refused_and_admitted_ones_are_simple` (grammaire
  d'essai, n = 3, `lobe = 0,2445`).
- Le `NO_THROW` à n = 3 est remplacé par un test de simplicité
  (`jamb_trefoil_compartment_at_n3_and_at_the_lowest_admitted_lobe_is_simple`) : anneau direct,
  sans croisement, dans le cercle de la clé, tête hors du cercle du fond, à n = 3 et à la borne
  basse admise trouvée par bissection sur la bibliothèque (refus RF-17 juste dessous) ; au
  terminal, pierre valide, une enveloppe, n trous, à n = 3 (20,4..53, ρ = 0,3) et à la borne basse
  admise de n = 24 (0,319798). Le `NO_THROW` à ρ = borne basse de RF-12 × (1 + 1e-6), n = 24, devient
  un refus RF-17.
- **Balayage [M]** (test temporaire retiré après mesure, texte dans `sweep_test.cpp`) : n = 3 à 48 ;
  κ = 0,5 à 1,5 au pas de 0,1, plus 1 + 2,2e-16, 1 + 1e-15, 1 + 1e-13, 1 + 1e-12, 1 + 1e-11,
  1 + 1e-9, 1 + 1e-6, 1,06, 1,21 ; 26 valeurs de ρ sur ]borne basse ; borne haute[ de RF-12, bornes
  à 1e-9 près comprises ; clés 53 et 96 ; fonds 0,1, 0,385, 0,6, 0,75, 0,85, 0,92, 0,97 × clé et
  deux fonds au ras de D-14. 415 611 cas : 274 324 admis, 14 397 refus RF-17, 4 refus RF-18,
  126 886 autres refus. Sur les admis : 0 anneau non simple ou indirect, max \|p\| − clé = 0, écart
  au cercle des sommets d'arc ≤ 9,96e-11 (< 1e-12 Ø), arête la plus courte 1e-6 (flanc au ras de
  D-14). Sans RF-17 : 12 019 admis défectueux, \|p\| jusqu'à clé + 30,5 ; sans RF-18 : 3 anneaux non
  simples (n = 5, κ = 1,5, clé 53).
- Le `require` ρ > 1/(1 + 2κ) implique RF-17 sur la grille de la forme close (contrat §3.4) **[E]** ;
  RF-18 dépend du fond, rien ne l'implique dans la grammaire.

**LOW 1 — κ juste au-dessus de 1.** À κ = 1 + 2,2e-16, le raccord laissait une arête de 1,8e-15 et
un anneau non simple. Correction : branche sécante quand le jeu 2 (κ − 1) r est sous
`kJambJoinMinGap` = 1e-12 Ø (sommet commun M, à moins de 0,5e-12 Ø des deux cercles) ; au-dessus,
le point de contact est calculé depuis κ (1/κ et √((κ − 1)(κ + 1))/κ) et non depuis la distance
mesurée des centres. **Écart à la consigne** : le seuil proposé, sur la longueur r √(κ² − 1) à
1e-9 Ø, laisse 56 anneaux non simples sur le balayage (κ = 1 + 2,2e-16, r ≥ 9,5 : jeu de 4e-15,
sous l'arrondi des coordonnées) ; le seuil sur le jeu n'en laisse aucun **[M]**. Test
`jamb_trefoil_cusp_just_above_tangency_has_no_degenerate_edge` : κ = 1 + 1e-15 (branche sécante à
P), 1 + 1e-6 (raccord), et 1 + 2,2e-16, 1 + 1e-11, 1 + 1e-10 sur les cas à κ = 1,06 de R4-d ; anneau
simple, direct, flèche ≤ C5 et sommets sur leur cercle à 1e-12 Ø, aucune arête sous 1e-9 Ø.
Dt-179 mis à jour.

**LOW 2 — R4-d et T±.** R4-d vérifie que le premier sommet du lobe droit et le dernier du lobe
gauche sont sur la droite de leur flanc à 1e-9 Ø. La mutation E1 rougit désormais R4-d.

**LOW 3 — citations.** Le `static_assert` de C1 est à [V] `gothic_rose.h:59` : contrat §4.2
corrigé ; `rose_r4_plan.md` (contrôle à la réception) cite la ligne 59 et garde la ligne 57 lue à la réception.

**LOW 4 — décisions.** La ligne « Exécution » de `rose_r4_plan.md` cite D-13 à D-17 à soumettre.
- **D-17, domaine de C1-P borné par la géométrie** (nouvelle) : RF-17 et RF-18 dans la
  bibliothèque, tolérance de 1e-12 Ø au-delà de la clé, seuil du raccord sur le jeu à 1e-12 Ø
  (Dt-181).

**Remarques.** Le test du secteur à plusieurs anneaux compare aussi `center.y`, `radius` et
`segments` des arcs. `rose.compartiment` construit l'anneau C1-P une fois et lit r sur son premier
arc (la chute reconstruit en plein cintre) : la géométrie de C1-P n'est plus calculée deux fois ;
une tessellation refusée (`kMaxArcSegments`) précède désormais la chute, sans cas connu. Le
commentaire de `posed (const RoseSector &, double)` suit l'ordre des refus du code.

**Cas négatifs.** Quatre mutations, une à la fois, build, suites `TEST_cgarchi_gothic_rose` et
`TEST_cgarchi_gothic_rose_trefoil_jambs` avec le balayage, original remis et contrôlé par `cmp` :

| Mutation | Rouges |
|---|---|
| RF17 : refus RF-17 retiré | 4 : refus nommés, simplicité à n = 3 et à la borne basse, balayage, terminal (RF-17) |
| RF18 : refus RF-18 retiré | 2 : refus nommés, balayage |
| K1 : seuil du raccord retiré (`joined = kappa > 1`) | 2 : κ au voisinage de 1, balayage (4 066 anneaux défectueux) |
| E1 : point de tangence (sin, cos) permutés | 4 : R4-d, C13, simple et symétrique, R4-e |

**Comptes [M]** (MSVC Release, `build/r0`, `TU.exe` depuis la racine du worktree) :
- `*rose*:*Rose*:*gothic*` : 689 → 692 passés, 5 désactivés ; liste d'avant plus 3 tests ;
- `*grammar*:*Grammar*:*temple*:*column*` : 428 → 428, 15 désactivés, liste identique.
- Filtre `cggraph` non lancé (rien de ce qu'il couvre n'a changé).

**R4-k [M].** `git diff --stat -- 'src/cgarchi/shape_grammar_core*'` vide ; sha256 de
`grammar_rose_wheel.grammar`, `parameterized_gothic_rose.cpp` et `.h` égaux au §1.16 ;
`DISABLED_dump_layers`, 30 cas, identique à l'octet (`cmp`) au relevé d'avant R4-1
(`…\scratchpad\r41\dump_before.txt`).

### 1.19 R4-2 — grammaire `rose-zones/v2` embarquée, F0, `--grammar` (2026-12-19)

Plan : `rose_r4_plan.md` §5, lot R4-2 ; critères §4 : R4-a (écoinçons aveugles), R4-b1, R4-b2, R4-c,
R4-j, R4-k, R4-l (partie R4-2). Contrat : `rose_zones_contract.md` §3.1, §5, §7, §8.
Instruments hors dépôt : `C:\Users\c_lau\AppData\Local\Temp\claude\s\718390378158\scratchpad\r42\`
(`mut.py`, `mutrun.sh`, `mutcli.sh`, `clim.py`, `sync.py`, relevés `list_*`, `dump_after.txt`).

**Livré.**
- `src/cgarchi/data/grammar_rose_zones.grammar` (`rose-zones/v2`) : le texte de l'esquisse de R4-0,
  à l'octet près (5 651 octets, `sync.py` contre le bloc du contrat §7 **[M]**). Embarqué par
  `src/cgarchi/CMakeLists.txt` sur le patron de la roue (`RoseZonesGrammarText`).
- `src/cgarchi/shape_grammar_rose.{h,cpp}` : `RoseZonesGrammar ()` (chargée une fois, comme
  `RoseWheelGrammar`) ; `EmbeddedRoseGrammar (id)` (`rose-roue/v2`, `rose-zones/v2`, nul sinon) ;
  `rose.couple` et `rose.ecoincon` déclarés avec les clés du contrat §3.1 et **refusés à l'appel**
  (RF-19, RC-15). Aucune autre extension n'est nécessaire à F0 : `niveau` (œil, pose), secteur à
  plusieurs anneaux, C1-P et `pierre` unique existaient (R4-1). Dt-178 n'est pas touchée : seul
  `rose.compartiment` lit `tete`.
- `cgarchi-cli/main.cpp` : `grammar rose-zones/v2` ; `rose svg|roughness --grammar <id|chemin>`
  (RC-16) ; sans l'option, `DeriveRose (RoseWheelGrammar (), …)`, comme avant. `--preset` n'est pas
  fait (R4-3) : c'est une option inconnue, code 2.
- `cgarchi-cli/tests/check_rose_commands.py` (Dt-164 en partie) : 11 contrôles.
- `test/tu_cgarchi_gothic_rose_zones.cpp` : 13 tests (suite `TEST_cgarchi_gothic_rose_zones`, dont
  un désactivé), ramassés par le GLOB de `test/CMakeLists.txt:11`.
- `test/tu_cgarchi_gothic_rose_zones_sketch.cpp` (Dt-175) : le texte vient de
  `RoseZonesGrammarText ()` et non plus de `kSketch` ; bibliothèque factice, comparaison complète des
  appels au §7.1 et mutations de texte gardées ; 7 tests, mêmes noms.
- Contrat : §3.1 (`rose.couple`, `rose.ecoincon` déclarés), §5 (RF-19), §7 (renvoi au fichier, plus
  de copie du texte), §7.2, §8 (état de la CLI), §12 (HZ-2 mesurée). Registre : C12, RC-13 mises à
  jour, RC-15, RC-16. Dette : Dt-164, Dt-175 (close), Dt-179 mises à jour, Dt-182 à Dt-185 (§4.11).

**F1 (`fond = decale`, `ecoincons = ajoures`) : refus nommé, voie retenue.** Le contrat déclare les
deux valeurs dès R4-0 (§2.1) et le texte porte les deux alternatives de `ZoneExterieure` (§7). Les
retirer du domaine changerait le texte en R4-2, puis de nouveau en R4-4, et rouvrirait Dt-175. La
bibliothèque déclare donc `rose.couple` et `rose.ecoincon` (le texte se charge contre elle) et les
refuse à l'appel, en `primitive` : « rose.couple : fond = decale non disponible : la paire
exterieure a fond decale n'est pas construite (fond = arc seul) ». `ecoincons = ajoures` seul reste
refusé par la contrainte de la grammaire (`InvalidParameter`, sujet `ecoincons`). **D-18, validée
par l'utilisateur le 2026-12-19** (§1.20).

**R4-a [M]** (`stone_region_is_valid_with_one_envelope_and_one_hole_per_field`) : défauts et grille
G, n_int ∈ {8, 12, 16}, n_ext = 2 n_int, têtes {`plein_cintre`, `trilobee_piedroits`}, les deux
phases, soit 13 cas : aucune erreur, aucun `RegionInvalid`, `ValidateContours` sans défaut, une
enveloppe, trous = 1 + n_int + n_ext exactement (37 aux défauts). Autour de κ = 1 (Dt-179,
`stone_stays_valid_for_overlaps_around_tangency`) : 8 valeurs de 0,99 à 1,01, mêmes verdicts.

**R4-b1 [M]** (`field_layer_is_invariant_by_the_inner_rotation_and_the_vertical_mirror`, 13 cas) :
aire de Xor(U, Rot_{n_int}(U)) et de Xor(U, miroir vertical de U) : **0** et **0**, seuil 1e-6 A_D
= 3,14e-2 (Xor sur la grille de 2⁻²⁷). **R4-b2 [M]** : pierre contre sa rotation de 360°/n_int,
plus grand rapport aire / (périmètre / 128) = **0,320**, seuil 1.

**R4-c [M]** (`zones_are_phased_at_the_mid_zone_points`, défauts, points écrits en littéraux) :
(36,7 ; 90°) dans exactement un champ, de niveau 1 ; (36,7 ; 105°) dans aucun ; (75 ; 97,5°) dans un
champ de niveau 2 ; (75 ; 90°) et (75 ; 105°) dans aucun. Étendu à G
(`zones_are_phased_at_the_mid_zone_points_on_the_grid`) : chaque axe de compartiment intérieur et
extérieur, et chaque colonnette à mi-chemin, sur les 13 cas. L'appartenance est une règle
pair-impair en `double` écrite dans le test : `Clipper2Lib::PointInPolygon` sur des `PathD` convertit
le produit vectoriel en entiers et rendait « sur le bord » des points au milieu d'une colonnette
(Dt-182).

**Niveaux (RC-13) [M]** (`fields_carry_their_zone_level`) : 1 champ de niveau 0 (rôle œil), n_int de
niveau 1, n_ext de niveau 2 (rôle compartiment), sur les 13 cas.

**HZ-2, arcature de F0 [M]** (`arc_bottom_leaves_the_predicted_arcature_at_the_defaults`) : plus
petite distance entre un champ de niveau 1 et un champ de niveau 2, sur les polygones dérivés :
**1,1769** unité, contre 1,172 prédits [E] (forme close du contrat §4.1) ; écart 0,005, sous la
flèche C5 (0,04). Seuil du test : 1,172 ± 0,1.

**R4-j [M].**
- Sommets des calques aux défauts (`layer_vertex_count_of_the_defaults`, devenu
  `layer_vertex_count_of_the_arc_bottom` en §1.28) : **1 608** = cadre 120
  + œil 48 + 12 × 42 (C1-P intérieure) + 24 × 39 (C1-P extérieure) ; pierre 1 608. Prédiction
  1 500 à 3 000 : dedans.
- Temps (`DISABLED_time_the_zones_derivation`, MSVC Release, 10 dérivations de chauffe puis 100) :
  médiane **3,06 ms**, min 2,74, max 6,10. Prédiction 3 à 10 ms, seuil 50 ms : vert.

**R4-l (partie R4-2) [M]** (`python -I cgarchi-cli/tests/check_rose_commands.py
build/r0/cgarchi-cli/Release/cgarchi-cli.exe`) : **11 verts sur 11**.
- `rose svg --grammar rose-zones/v2` : code 0, `grammar` = `rose-zones/v2`, 37 trous, 38
  sous-chemins dans `pierre` et dans `lignes` ;
- sans `--grammar` : `rose-roue/v2`, 14 sous-chemins ; `--grammar rose-roue/v2` : SVG égal à
  l'octet ; grammaire par chemin (le fichier du dépôt) : SVG égal à l'octet à l'embarquée ;
- grammaire inconnue : code 2, aucun fichier ; `--grammar` deux fois : code 2 ; `--preset` : code
  2 ; `fond = decale` : code 1, motif RF-19 ; fichier refusé par le chargeur : code 1, catégorie
  `declaration` ; `rose roughness --grammar rose-zones/v2` : code 0 ; `grammar rose-zones/v2
  --param sortie=maillage` : code 0, GLB écrit.
- Le patron de Dt-164 existait (`check_unicode_arguments.py`) : le script est à côté, non branché
  en CI, comme lui.

**R4-k [M].**
- `git diff --stat -- 'src/cgarchi/shape_grammar_core*'` : vide.
- sha256 de `grammar_rose_wheel.grammar`, `parameterized_gothic_rose.cpp` et `.h` : égaux au §1.16
  (`sha256sum -c`).
- `DISABLED_dump_layers`, 30 cas de `rose-roue/v2` (`ROSE_DUMP_HEADS=plein_cintre,brisee,trilobee`) :
  identique à l'octet (`cmp`) à `…\scratchpad\r41\dump_before.txt`.
- Listes `--gtest_list_tests` comparées par `diff` : seulement des lignes ajoutées (les 13 tests de
  `TEST_cgarchi_gothic_rose_zones` sous `*rose*:*Rose*:*gothic*` ; `embedded_grammar_loads_…`
  sous `*grammar*:*Grammar*:*temple*:*column*`, que son nom fait entrer dans ce filtre).
- Nouveau à suivre : `grammar_rose_zones.grammar`, non suivi, sha256 au contrat §7 (Dt-185).

**Cas négatifs.** Douze mutations de la bibliothèque, de la géométrie et du texte embarqué, une à
la fois, build, suites `TEST_cgarchi_gothic_rose_zones*` (et le test de temps pour J2), original
remis et contrôlé par `cmp` (`mut.py`, `mutrun.sh`) ; puis deux mutations de la CLI, script R4-l
(`mutcli.sh`, `clim.py`).

| Mutation | Rouges |
|---|---|
| A1 : `Oeil : oeil > 1` (œil perdu) | R4-a, tangence, niveaux, sommets ; esquisse 3 / 7 |
| A2 : `membre = 0` en zone extérieure | R4-a, tangence, R4-c (défauts et G), arcature, sommets ; esquisse 2 / 7 |
| B1 : un compartiment intérieur tourné de 0,5° | R4-b1, R4-b2 ; esquisse 3 / 7 |
| B2 : φ₀ extérieur + 0,5° (miroir seul) | R4-b1 ; esquisse 2 / 7 |
| C1 : `let phi_ext = phi_int` (mutation du plan) | R4-c (défauts et G), arcature ; esquisse 2 / 7 |
| J1 : tête extérieure forcée en plein cintre | sommets ; esquisse 2 / 7 |
| J2 : pause de 60 ms dans `rose.pierre` | temps (`DISABLED_time_…`, lancé à la demande) |
| R1 : refus de `rose.couple` retiré | refus F1 |
| G1 : `fond_exterieur` = 0,275 | arcature ; esquisse 2 / 7 |
| K1 : seuil du raccord C13 retiré (`joined = kappa > 1`) | **aucun** (19 / 19 verts) |
| Ma (R4-0) : phase de l'œil à `phi_ext` | R4-b1 ; esquisse 3 / 7 |
| M3 (R4-0) : `require n_ext == 2 * n_int` retiré | esquisse 1 / 7 (`the_requires_name_their_parameter`) |
| L1 (CLI) : grammaire inconnue en code 1 | contrôle 5 (10 / 11) |
| L2 (CLI) : grammaire par défaut `rose-zones/v2` | contrôles 2 et 3 (9 / 11) |

- K1 n'est vue par aucun test de R4-2 : sur la rose par défaut, κ = 1 + 1e-12 donne un jeu
  2 (κ − 1) r ≈ 7,5e-12 unité ; le raccord qu'ouvre la mutation a des segments de r √(κ² − 1) ≈
  5e-6 unité, que l'accrochage à 1/128 écrase sur M **[H]**, et la pierre reste valide [M]. Le seuil est gardé
  par `jamb_trefoil_cusp_just_above_tangency_has_no_degenerate_edge` (R4-1, sur la géométrie, non
  relancé ici) ; le test de tangence de R4-2 garde la pierre, pas le seuil.
- Les mutations du texte rougissent aussi le test de l'esquisse : il lit bien le fichier embarqué
  (Dt-175).

**Comptes [M]** (MSVC Release, `build/r0`, `TU.exe` depuis la racine du worktree) :
- `*rose*:*Rose*:*gothic*` : 692 → **704** passés, 5 → 6 désactivés ; liste d'avant plus les 13
  tests de `TEST_cgarchi_gothic_rose_zones` ;
- `*grammar*:*Grammar*:*temple*:*column*` : 428 → **429** passés, 15 désactivés ; liste d'avant plus
  `embedded_grammar_loads_against_the_rose_library` ;
- filtre `cggraph` non lancé : le catalogue n'est pas touché (QR4-6).

**Décisions prises en cours de lot** (validées par l'utilisateur le 2026-12-19, §1.20).
1. **D-18, F1 refusé par le terminal avant R4-4** (RC-15, RF-19) : `fond` et `ecoincons` gardent
   leur domaine, le texte reste celui du contrat ; `rose.couple` et `rose.ecoincon` sont déclarés
   et refusent. Alternative écartée : retirer `decale` et `ajoures` des domaines (texte modifié deux
   fois, Dt-175 rouverte).
2. **D-19, CLI : fichier de grammaire refusé par le chargeur → code 1** (RC-16), avec catégorie,
   sujet et ligne ; le contrat §8 ne nommait que « fichier illisible » (code 2).

**Écarts au plan et à la consigne.**
- « Extensions de la bibliothèque nécessaires à F0 » : aucune, hors les déclarations de RF-19 ; R4-1
  les avait faites (écart déjà consigné au §1.17).
- R4-c est étendu à G, et R4-b1 et R4-b2 aux deux phases : le plan ne les demandait qu'aux défauts
  et sur G.
- L'arcature F0 (HZ-2) et la tangence (Dt-179) sont mesurées en plus des critères.

**Effort.** Prédit 0,5 à 1 j-dev (réestimation de R4-1) [E]. Mesuré : une session d'agent de
≈ 30 min d'horloge, de 19 h 50 à 20 h 19 (horodatages du scratchpad et de la fin des contrôles) ; j-dev humains non mesurés.

**Non fait, non mesuré.**
- `--preset`, `paris-ouest`, R4-f, R4-g, R4-h, R4-i : R4-3. F1, écoinçons ajourés, D₁₂ : R4-4.
- Balayage du domaine de C1-P sur `rose-zones/v2` (Dt-181, Dt-184).
- Dt-154 (`grammar rose-roue/v2 --param membre=0 --param sortie=maillage`) : non couvert par le
  script.
- `containingRings` de `tu_cgarchi_gothic_rose_wheel.cpp` (Dt-182) : non corrigé, non remesuré.
- GCC / `ci-linux` (Dt-149) : le compte de 1 608 sommets et les Xor nuls sont des mesures MSVC.
- WebAssembly, maker, MCP : non touchés, non construits.

### 1.20 Décisions de l'utilisateur (2026-12-19, R4-1 et R4-2)

Les décisions D-13 à D-17, prises en R4-1 (§1.17) et à sa revue (§1.18), sont **validées par
l'utilisateur le 2026-12-19** (`rose_r4_plan.md`, ligne « Exécution »). D-3, issue (c), est déjà
tranchée et notée (§1.16, registre C1-P, contrat §4.2) : rien à refaire.

1. **D-13, raccord C13** : tangentes menées du milieu des centres ; branche sécante sous un jeu de
   `kJambJoinMinGap`. Registre C13, Dt-177 : la construction reste sans source.
2. **D-14, refus du point de tangence** : T+ au plus à la hauteur du coin du fond est refusé.
3. **D-15, C1-P hors de `rose::Head`** : fonction dédiée (Dt-178).
4. **D-16, objet secteur** : anneaux, rôle, `compte` (Dt-180).
5. **D-17, domaine de C1-P borné par la géométrie** : refus RF-17 et RF-18, tolérance de RF-17
   (1e-12 Ø) et seuil `kJambJoinMinGap` (jeu de 1e-12 Ø). Dt-181 reste ouverte : conventions
   numériques sans source, suffisance mesurée et non prouvée (contrat §12, HZ-7).

**D-18 et D-19 (R4-2, §1.19) sont validées par l'utilisateur le 2026-12-19** :

6. **D-18, F1 refusé par le terminal avant R4-4** (RC-15, RF-19) : `fond` et `ecoincons` gardent
   leur domaine ; `rose.couple` et `rose.ecoincon` sont déclarés et refusent à l'appel. Dt-183
   reste ouverte jusqu'à R4-4.
7. **D-19, CLI : fichier `--grammar` lisible mais refusé par le chargeur → code 1** (RC-16), avec
   catégorie, sujet et ligne ; un fichier illisible reste un code 2.

D-13 à D-17 sont inscrites au registre (C1-P, C13), au contrat (§3.4, §4.2, §12) et à la dette
(Dt-177, Dt-181) ; D-18 et D-19, au registre (RC-15, RC-16) et au contrat (§5, RF-19 ; §8).

### 1.21 R4-1 et R4-2, corrections mineures de revue (2026-12-19)

- `check_rose_commands.py`, contrôles 2 et 3 : le SVG sans option et celui de `--grammar
  rose-roue/v2` sont comparés à une empreinte figée, `WHEEL_DEFAULT_SHA256` = `3c5db697…85f4`,
  égale à la sortie de R3 relue par la revue (`…\scratchpad\r3r\r.svg`) et à la sortie courante
  **[M]**. Mutation : un octet de l'empreinte changé, contrôles 2 et 3 rouges, 9 verts sur 11.
- `tu_cgarchi_gothic_rose_zones.cpp`, `layer_vertex_count_of_the_defaults` (aujourd'hui
  `layer_vertex_count_of_the_arc_bottom`, §1.28) : `f.level` borné à
  [0, 2] avant l'indexation de `perLevel`.
- `gothic_rose.cpp`, RF-18 : le commentaire nomme ses hypothèses, x_l > 0 et y₀ > y_n, tenues par
  RF-12.
- CLI : `--grammar -` (entrée standard, [V] `cgarchi-cli/main.cpp:238`) dans l'aide et l'en-tête ;
  contrat §8, défaut cité à [V] `main.cpp:650`.
- Dt-182 requalifiée pour le test de phase de la roue : risque nul **[E]**, dette ouverte.

**Comptes [M]** (MSVC Release, `build/r0`, `TU.exe` depuis la racine du worktree) :
`*rose*:*Rose*:*gothic*` 704 passés, 6 désactivés ; `check_rose_commands.py` 11 verts sur 11 ;
`rose roughness --grammar -` sur `grammar_rose_zones.grammar` : code 0. R4-k : `git diff --stat --
'src/cgarchi/shape_grammar_core*'` vide, sha256 des deux grammaires et de
`parameterized_gothic_rose.{cpp,h}` inchangés.

### 1.22 R4-3 — préréglage `paris-ouest`, `--preset`, confrontation à SH (2026-12-19)

Plan : `rose_r4_plan.md` §5, lot R4-3 ; critères §4 : R4-f, R4-g, R4-h, R4-i, R4-l, R4-k. Contrat :
`rose_zones_contract.md` §6, §8, §9, §10. Instruments hors dépôt :
`C:\Users\c_lau\AppData\Local\Temp\claude\s\718390378158\scratchpad\r43\` (`mut.py`, `mutrun.sh`,
`run_mut_*.txt`, `eye.py`, relevés `list_*`, `dump_after.txt`, `sha_*.txt`).

**Étape 0.** D-18 et D-19 sont **validées par l'utilisateur le 2026-12-19** : §1.19, §1.20, registre
RC-15 et RC-16, contrat §5 (RF-19) et §8, ligne « Exécution » du plan.

**Livré.**
- `src/cgarchi/data/rose_preset_paris_ouest.params` : le texte du contrat §6.2, identique à l'octet
  (`diff` contre le bloc du contrat **[M]**) ; F0 (`fond = arc`, écoinçons aveugles), κ = 1,06,
  ρ = 0,35, œil 0,078 Ø, quatre largeurs (0,0135 / 0,024 / 0,0255 / 0,02 Ø), φ₀ par `phase`, clés à
  53 et 96, `restitution = approchee`, deux sources ; ni `epaisseur` ni `sortie` (D-11). Embarqué
  par `src/cgarchi/CMakeLists.txt` (`RoseParisWestPresetText`) ; `.gitattributes` : `*.params` en LF.
- `src/cgarchi/shape_grammar_rose_preset.{h,cpp}` : `LoadRosePreset (text, source)`,
  `RoseParisWestPreset ()`, `EmbeddedRosePreset (nom)`, `ApplyRosePreset` (préréglage puis
  surcharges, noms remplacés), `RosePresetMention` (« restitution approchée »). Refus nommés,
  « `<source>`, l. `<n>` : motif » (RC-17).
- `src/cgarchi/gothic_rose_roughness_image.{h,cpp}` : adaptateur image → `roughness::Bitmap`
  (`LoadGreyImage`, `CropGrey`, `BitmapFromGrey`), chaîne du harnais R4-h (C14).
- `src/cgarchi/gothic_rose_drawings.{h,cpp}` : `MeasureRoseRoughnessShFraming` et
  `kShVoidToDrawnRadius` = 0,884 (C11) ; `RoseLayersToSvg (context, title)` et
  `RoseSvgDefaultTitle ()` ; l'ancienne signature rend le même octet (empreinte inchangée).
- `cgarchi-cli/main.cpp` : `rose svg|roughness --preset <nom|fichier>` (RC-18).
- `cgarchi-cli/tests/check_rose_commands.py` : 11 → **18** contrôles ; le contrôle 7 (« `--preset`
  option inconnue ») devient « préréglage inconnu : code 2 ».
- `test/tu_cgarchi_gothic_rose_preset.cpp` : 13 tests (`TEST_cgarchi_gothic_rose_preset`) et 1 test
  R4-h (`TEST_cgarchi_gothic_rose_sh_plates`), ramassés par le GLOB de `test/CMakeLists.txt:11`.

**Écart à la consigne sur les refus du chargeur.** La consigne nomme quatre refus du chargeur : clé
inconnue, valeur mal formée, doublon, commentaire en fin de ligne. Le contrat (§6.1, §6.3) place
les deux premiers à l'**instanciation** : le chargeur ne connaît pas la grammaire. Le contrat est
suivi. Une clé inconnue ou une valeur mal formée est refusée par l'instanciation, avec le paramètre
nommé (`InvalidParameter`, sujet `inconnu`, `lobe`, `fond`) ; la CLI rend alors le code 1
(`parameters_are_validated_by_the_instantiation_with_their_name`, contrôle 18). Le chargeur refuse
de son côté un nom qui n'est pas un identifiant, une valeur vide, un doublon, et un `#` dans la
valeur d'un paramètre (D-20).

**R4-f [M]** (`preset_derives_without_dropped_feature`, `out_of_domain_witnesses_are_named`).
- Préréglage : aucune erreur, aucun `FeatureDropped`, pierre à 38 anneaux (1 enveloppe, 37 trous).
- Témoin de chute : `colonnette = 0,04` (8 unités, membre/2 = 4 > r) : `FeatureDropped`, paramètre
  `tete`, sans erreur.
- Témoin de refus : `lobe = 0,3` (< 1/(1 + 2κ) = 0,3205) : `InvalidParameter`, sujet `lobe`.

**R4-g [M]** (`derived_heads_match_the_survey`, sur les **champs dérivés** du préréglage : cercle
circonscrit à la clé et à ses deux voisins, puis ajustement de Kåsa sur les sommets de l'arc qui
sont sur ce cercle à 1e-9 près).
- Lobe de tête extérieur : **3,608120** sur les 24 champs, contre 3,3 ± 0,4 relevés (prédit 3,608) :
  **vert**.
- Clés : **53,000000** (intérieure) et **96,000000** (extérieure), contre 53 et 96 ± 1 : **vert**.
- Tête intérieure : **3,748626** contre 2,7 relevés : écart connu, + 1,05, **non corrigé** (D-4,
  Dt-167).
- Fond F1 : R4-4.

**Largeurs et œil [M]** (`derived_eye_and_widths_are_the_surveyed_ones`, champs dérivés, unités
canoniques) : verre de l'œil 15,600000000 ; anneau d'œil 4,800000000 (fond intérieur à 20,4) ;
colonnettes 2,700000000 entre champs voisins, dans les deux zones ; bord 4,000000000 à la clé
extérieure. Ce sont les valeurs du préréglage, retrouvées après dérivation : la mesure garde la
chaîne préréglage → grammaire → bibliothèque, pas la fidélité au relevé, qui est au contrat §9.

**R4-h [M]** (`TEST_cgarchi_gothic_rose_sh_plates.instrument_reproduces_sh_table_1_on_paris`,
**bloquant**). Variable d'environnement **`CGARCHI_SH_PLATES_DIR`** : répertoire des planches de SH
(`fig06.png`, `fig07.png` de « 2016-A Study of the Roughness of Gothic Rose Windows_planches ») ;
sans elle, le test est **sauté** (`GTEST_SKIP`, QR4-7). Aucune image de SH n'est dans le dépôt. Le
test vérifie aussi les dimensions des planches (2 526 × 4 196, 2 496 × 4 094), pour ne pas mesurer
une autre image.

| Dessin | Image | s5 .. s8 | Ps | Écart à SH | Pr | Écart à SH | Harnais R4-0 |
|---|---|---|---|---|---|---|---|
| pleines (fig. 6) | 1 024 × 1 021 | 822 ; 2 753 ; 9 010 ; 30 114 | 1,7772 | −0,0128 | 1,7296 | −0,0104 | identique (comptes au compte près) |
| vitrées (fig. 7) | 1 024 × 1 023 | 835 ; 3 207 ; 11 092 ; 40 377 | 1,9759 | −0,0041 | 1,8577 | −0,0023 | identique |

Seuils ±0,02 : **vert** sur les quatre valeurs. Le test exige en outre les comptes du harnais à
l'unité et Ps, Pr à 5e-5.

**R4-i [M], publié, non bloquant** (`roughness_at_the_sh_framing_is_published`, cadrage de SH émulé,
C11).
- Pierre (disque de 100/0,884 = 113,12 moins le verre, fenêtre carrée de ±113,12) : **Ps = 1,9392**,
  Pr = 1,7142 ; s5..s8 = 732 ; 2 224 ; 7 216 ; 25 956.
- Verre (boîte serrée de ses sommets, ±95,18) : **Ps = 1,9585**, Pr = 1,8908 ; s5..s8 = 820 ;
  3 156 ; 11 376 ; 42 220.
- SH : pleines 1,79 / 1,74 ; vitrées 1,98 / 1,86. Prédiction de Ps(pleines) : [1,79 ; 1,91].
  **Dehors, de + 0,029** au-dessus de la borne haute (+ 0,093 sur 1,846, Ps de SH sans armature au
  prototype). Écart noté, **non corrigé par réglage** (Dt-186). Verre : − 0,022 sur Ps, + 0,031 sur
  Pr.
- Pour comparaison, au cadrage de RC-11 (disque canonique, `rose roughness --preset paris-ouest`) :
  pierre 1,8179, verre 1,9062, lignes 0,9354. Le cadrage de SH déplace donc Ps(pierre) de + 0,121,
  dans l'ordre de grandeur du prototype (≈ 0,1, plan §1.4).
- **Cause mesurée [M]** (revue de R4-3, §1.23) : **divergence des sources au pourtour**. Le
  préréglage suit VLD (`bord` = 0,02 : pierre pleine de 96 à 100) ; SH dessinent un filet de pierre
  d'≈ 1 unité, puis une bande vitrée continue jusqu'au vide (fig. 6 à la clé : pierre 96,0-97,0,
  blanc 97,0-98,9 ; fig. 7 : verre 96,9-99,0 à la clé, 95,2-100,0 à 0° et 15°). Creuser une bande de
  verre de 97 à 99,5 dans la pierre émulée ramène Ps(pierre) de 1,9446 à **1,8779**, dans
  [1,79 ; 1,91] (émulation Python `emu.py`). Ce n'est pas le cadrage : Ps(pierre) ne bouge pas avec
  le rapport 0,884 (0,874 : 1,9446 ; 0,894 : 1,9447). Choix de source soumis à l'utilisateur
  (QR4-10, C15), tranché le 2026-12-19 : VLD, option (a) (§1.24).
- Causes possibles restantes, **[H]** : écoinçons aveugles (F0) au lieu d'ajourés, qui laissent de la
  pierre pleine au bord ; œil sans redents (Dt-166) ; tête intérieure trop grande (Dt-167) ; cadrage
  du verre plus serré que chez SH (Dt-187). R4-4 republie R4-i avec F1 et les écoinçons ajourés.

**Cadrage du verre chez SH [M, approché].** `eye.py` : le rayon de l'œil rapporté à la demi-boîte
serrée vaut 0,0826 sur la fig. 6 et 0,0931 sur la fig. 7, soit un rapport de 1,127, contre 1/0,884 =
1,131. La boîte serrée des parties vitrées de SH est donc celle du **vide** (le verre des écoinçons
ajourés touche le vide), et non celle du pourtour maçonné. Sous F0, le verre du préréglage s'arrête
aux clés extérieures (±95,18) : sa fenêtre est plus serrée que celle de SH (Dt-187).

**R4-l [M]** (`python -I cgarchi-cli/tests/check_rose_commands.py
build/r0/cgarchi-cli/Release/cgarchi-cli.exe`) : **18 verts sur 18**.
- `rose svg --grammar rose-zones/v2 --preset paris-ouest` : code 0 ; 37 trous, 38 sous-chemins dans
  `pierre` ; « restitution approchée », `paris-ouest` et les deux sources dans le `<title>` ; JSON
  `preset` : `nom`, `restitution` (`approchee`), `mention` (« restitution approchée »), `sources`,
  `remplaces` (vide).
- `--preset paris-ouest` sans `--grammar` : `rose-zones/v2`, même SVG à l'octet ; préréglage par
  chemin (le fichier du dépôt) : même SVG à l'octet.
- Préréglage inconnu : code 2, aucun fichier ; `--grammar rose-roue/v2 --preset paris-ouest` : code
  2 ; `--preset` deux fois : code 2 ; fichier refusé par le chargeur (clé répétée) : code 2 ;
  paramètre inconnu de la grammaire : code 1 ; `--param lobe=0.36` : `remplaces` = [`lobe`].
- Contrôles 2 et 3 : empreinte du SVG par défaut inchangée, `3c5db697…85f4`.

**R4-k [M].**
- `git diff --stat -- 'src/cgarchi/shape_grammar_core*'` : vide.
- `sha256sum -c` : `grammar_rose_wheel.grammar`, `grammar_rose_zones.grammar` (`0f283e39…`, le contrat
  n'impose aucun changement), `parameterized_gothic_rose.cpp` et `.h` : inchangés.
- `DISABLED_dump_layers`, 30 cas (`ROSE_DUMP_HEADS=plein_cintre,brisee,trilobee`) : identique à
  l'octet (`cmp`) à `…\scratchpad\r41\dump_before.txt`.
- Listes `--gtest_list_tests` comparées par `diff` : seulement des ajouts. Sous
  `*rose*:*Rose*:*gothic*`, les 13 tests de `TEST_cgarchi_gothic_rose_preset` et le test R4-h ; sous
  `*grammar*:*Grammar*`, `preset_values_are_the_grammar_defaults`, que son nom fait entrer dans ce
  filtre.
- `check_rose_commands.py` vert (18 / 18), empreinte du SVG par défaut inchangée.

**Défauts de la grammaire = préréglage (D-5) [M]** (`preset_values_are_the_grammar_defaults`) : les
16 paramètres du préréglage, instanciés, ont la valeur de l'instanciation sans paramètre.

**Cas négatifs.** Treize mutations, une à la fois : application par `mut.py` (une occurrence
exacte), build de `TU` et `cgarchi-cli`, tests `*rose_preset*:*sh_plates*` et
`TEST_cgarchi_gothic_rose_drawings.*` (avec `CGARCHI_SH_PLATES_DIR`), script R4-l, original remis et
contrôlé par `cmp` contre une copie prise avant les mutations et par `sha256sum -c`. Toutes rouges.

| Mutation | Rouges |
|---|---|
| F1 : chute de C1-P forcée (`if (true)`) | R4-f (préréglage), R4-g |
| F2 : chute de C1-P supprimée (`if (false)`) | R4-f (témoin) |
| G1 : `lobe = 0.40` dans le préréglage | R4-g, contenu du préréglage, D-5 |
| W1 : `colonnette = 0.0136` dans le préréglage | largeurs, contenu du préréglage, D-5 |
| H1 : seuil inversé dans `BitmapFromGrey` | R4-h, adaptateur |
| H2 : plus proche voisin au coin du pixel (`x * sx`) | R4-h (comptes) |
| I1 : `kShVoidToDrawnRadius = 1.0` | R4-i (fenêtre, s5) |
| I2 : anneau maçonné omis | R4-i (s5) |
| P1 : clé répétée admise | refus du chargeur ; R4-l contrôle 18 |
| P2 : `#` admis dans une valeur de paramètre | refus du chargeur |
| L1 : mention absente du `<title>` | R4-l contrôle 12 |
| L2 : contradiction `--grammar` / préréglage non contrôlée | R4-l contrôle 14 (code 1 au lieu de 2) |
| L3 : préréglage inconnu en code 1 | R4-l contrôle 7 |

- H2 n'est vue que par R4-h, donc seulement avec les planches : sans `CGARCHI_SH_PLATES_DIR`, le test
  de l'adaptateur reste vert (ses cas ne distinguent pas le coin du centre à ce rapport d'échelle).
- I1 et I2 ne sont vues que par les contrôles de cadrage (fenêtre et s5 au-dessus du disque
  canonique), pas par la valeur de Ps, que le test publie sans seuil (R4-i non bloquant).

**Comptes [M]** (MSVC Release, `build/r0`, `TU.exe` depuis la racine du worktree, sans
`CGARCHI_SH_PLATES_DIR`) :
- `*rose*:*Rose*:*gothic*` : 704 → **717** passés, 1 sauté (R4-h), 6 désactivés ; liste d'avant
  plus 14 tests ;
- `*grammar*:*Grammar*` : **259** passés, 12 désactivés ; liste d'avant plus 1 test. Ce filtre n'a pas
  été lancé avant le lot : 258 est déduit de la liste, non mesuré ;
- avec `CGARCHI_SH_PLATES_DIR` : `*sh_plates*:*rose_preset*` 14 passés, R4-h compris.

**Lecture PNG et configurations.** L'adaptateur décode par `Img::load_from_memory` (stb_image), qui ne
dépend pas de `CGIMG_WITH_PNG` [V] `src/cgimg/image.h` (commentaire de `load_from_memory`),
`src/cgimg/image_io_memory.cpp`. `CGIMG_WITH_PNG` est `ON` dans `build/r0` [V] `CMakeCache.txt:27`, et
dans `build/maker-wasm` du dépôt principal [V] `CMakeCache.txt:24`, sans effet ici. `cgarchi` atteint
`cgimg` par `cgmesh` (`target_link_libraries(cgmesh cgimg)`, `src/cgmesh/CMakeLists.txt:197`) ;
aucune ligne de CMake ajoutée pour la liaison. `ci-linux` et WebAssembly : **non construits** ; aucun
`CGIMG_*` n'est fixé par `.github/workflows/build.yml` ni par les presets [V, recherche textuelle,
minorant].

**Décisions prises en cours de lot, à soumettre à l'utilisateur** (validées par l'utilisateur le
2026-12-19, §1.24).
1. **D-20, `#` refusé dans la valeur d'un paramètre** par le chargeur : « pas de commentaire en fin
   de ligne ». D-10 reste : une source peut contenir `#`. Sans ce refus, `lobe = 0.35 # relevé`
   arrivait à l'instanciation comme `parametre-type`, sans nommer la cause. Alternative écartée :
   laisser l'instanciation refuser (contrat §6.1 tel quel).
2. **D-21, cadrage de SH émulé** (C11) : pierre = disque de 100/0,884 moins le verre, fenêtre carrée
   du disque ; verre = boîte serrée de ses sommets. Alternative écartée : fenêtre du verre sur le vide
   (±100), qui reproduirait la boîte de SH sous F1 mais pas sous F0 (Dt-187).
3. **D-22, chaîne image → `Bitmap` dans `cgarchi`** (C14) : décodage par `cgimg`, gris de PIL, boîte
   serrée, plus proche voisin au centre exact, hauteur arrondie au pair. Elle ferme Dt-176.
4. **D-23, CLI** (RC-18) : `--preset -` refusé (code 2) ; la contradiction `--grammar` / préréglage
   compare l'identifiant de la grammaire **chargée** (un fichier d'identifiant `rose-zones/v2` est
   admis) ; un préréglage que le chargeur refuse est un code 2 (contrat §6.3), quand une grammaire
   refusée est un code 1 (D-19) : l'asymétrie suit le contrat.
5. **D-24, sorties** : clé JSON `preset.mention` (« restitution approchée ») en plus des clés du
   contrat §8, `<title>` = titre par défaut, puis « ; `<nom>` : `<mention>` ; sources : … ».
6. **D-25, format du chargeur** (RC-17) : nom identifiant `[A-Za-z_][A-Za-z0-9_]*`, valeur non vide,
   marque d'ordre UTF-8 et fins de ligne CRLF admises.

**Écarts au plan et à la consigne.**
- Refus du chargeur : voir ci-dessus (contrat suivi).
- Contrôle 7 du script de R4-2 réécrit (il testait l'absence de `--preset`).
- Mesures ajoutées : largeurs et œil dérivés (Dt-138, Dt-146), cadrage du verre chez SH (`eye.py`).

**Effort.** Prédit 0,75 à 1 j-dev [E]. Mesuré : une session d'agent d'≈ 27 min d'horloge, de
21 h 03 à 21 h 30 (horodatages du scratchpad et `date` à la fin des contrôles) ; j-dev humains non mesurés.

**Non fait, non mesuré.**
- R4-h et R4-i sous GCC (`ci-linux`, Dt-149) ; WebAssembly non construit.
- Sensibilité de R4-i au cadrage du verre : **mesurée** (correction de revue, §1.23). La fenêtre ±100
  est celle de RC-11, déjà publiée plus haut : verre 1,9062 (s5..s8 = 772 ; 2 832 ; 10 348 ; 38 312)
  contre 1,9585 sur ±95,18, soit − 0,052, qui éloigne le verre de SH (1,98) (Dt-187).
- R4-h n'est lancé que là où les planches sont présentes : jamais en CI (Dt-188).
- Balayage du domaine de C1-P sur `rose-zones/v2` (Dt-184) : non fait.
- F1, écoinçons ajourés, fond de R4-g : R4-4.

### 1.23 R4-3, corrections de revue (2026-12-19)

Aucun paramètre du préréglage n'est changé (le plan interdit de régler R4-i vers la cible) :
`rose_preset_paris_ouest.params` garde son empreinte `a483c45a…`.

**Majeur 1 — cause de l'écart de R4-i [M].** Instruments du relecteur relancés
(`…\scratchpad\r43fix\band.py`, `emu.py`, `emu2.py`, copies de `…\scratchpad\rev43\`), plus
`fig6scan.py` (profil radial de la fig. 6, vide = 100, rayon du vide = 0,884 × demi-boîte serrée),
sur le SVG de `rose svg --preset paris-ouest` de ce lot, identique à l'octet à celui du relecteur.
- Fig. 6 (pleines) : à la clé (7,5°), pierre 96,0-97,0, blanc 97,0-98,9, maçonnerie dès 98,9 ; à 0°,
  blanc 95,2-100,1 (relecteur : 95,1-100,1) ; à 15°, blanc 95,4-99,8.
- Fig. 7 (vitrées) : verre 96,9-99,0 à la clé, 95,2-100,0 à 0° et 15° ; 97,0-98,9 à 22,5°.
- SH dessinent donc un filet de pierre d'≈ 1 unité, puis une bande vitrée continue jusqu'au vide ; le
  préréglage suit VLD (`bord` = 0,02 : pierre pleine de 96 à 100).
- Émulation Python du cadrage (`emu.py`, cercle de 4 096 sommets) : Ps(pierre) 1,9446 (le C++ donne
  1,9392 : tessellation du cercle et remplissage différents) ; bande de verre 97-99,5 creusée :
  **1,8779**, dans [1,79 ; 1,91] ; bande 96-100 : 1,9105. Rapport 0,874 : 1,9446 ; 0,894 : 1,9447 :
  le cadrage n'est pas la cause.
- Côté SH (`band.py`, bitmap sans armature) : 1,8464 ; bande 96-100 remplie : 1,8635 ; 95-100 :
  1,8696 ; 94-100 : 1,8613.
- `emu2.py` (rayon de l'anneau maçonné) : 105 → 1,9117 ; 108 → 1,9320 ; 110 → 1,9472 ; 112 → 1,9233.

Reporté : causes du §1.22 (la cause mesurée en tête, les autres restent [H]) ; Dt-186 ; contrat §9
(ligne « Anneau extérieur à la clé » réécrite avec le relevé, ligne R4-i) ; journal de prédictions ;
registre **C15** (pourtour selon VLD, provisoire) et **Dt-192** ; plan, §6.1, **QR4-10** posée comme
question à soumettre, non comme décision (tranchée le 2026-12-19 : option (a), §1.24).

**Mineur 1 — R4-i garde l'émulation.** `roughness_at_the_sh_framing_is_published` fige les comptes
publiés : pierre 732 ; 2 224 ; 7 216 ; 25 956 ; verre 820 ; 3 156 ; 11 376 ; 42 220 (lus dans la sortie
du test). Commentaire : témoin de régression sous MSVC Release, non seuil de fidélité ; GCC peut
déplacer un compte (Dt-149). Le test n'est pas désactivé sous GCC : `ci-linux` dira si un compte bouge.

**Mineur 2 — fenêtre ±100.** Elle était mesurée au lot : c'est le cadrage de RC-11, verre 1,9062
(s5..s8 = 772 ; 2 832 ; 10 348 ; 38 312, retrouvés par `emu.py`), − 0,052 sur ±95,18, qui éloigne le
verre de SH (1,98). Corrigé au §1.22 (« Non fait ») et dans Dt-187.

**Mineur 3 — encodage du préréglage.** `LoadRosePreset` refuse, sur toute ligne, commentaires compris,
l'UTF-8 invalide (RFC 3629 : octet de tête invalide, suite tronquée, forme non minimale, substitut,
au-delà de U+10FFFF) et les contrôles C0 autres que la tabulation et CR, avec l'octet et sa position :
« `<source>`, l. `<n>` : UTF-8 invalide, octet 0xE9 (octet 30 de la ligne) ». La CLI le rend en code 2
(chemin existant des refus du chargeur). **D-26, à soumettre** (validée par l'utilisateur le 2026-12-19, §1.24) : CR admis partout (un CR isolé au milieu
d'une ligne passe dans la valeur), DEL et C1 admis (XML 1.0 les accepte). Registre RC-17, Dt-189.
- Tests : 11 refus d'encodage dans `loader_refusals_are_named_with_their_line` ; acceptation de
  séquences de 2, 3 et 4 octets aux bornes (U+0080, U+D7FF, U+E000, U+10FFFF), d'une tabulation et
  d'un commentaire accentué dans `loader_reads_comments_sources_and_line_endings`.
- `check_rose_commands.py` : contrôle 20, le fichier du dépôt avec `raisonne,` → `raisonn\xE9,`
  (l. 6) : code 2, aucun SVG, « l. 6 : UTF-8 invalide » sur la sortie d'erreur.

**Mineur 4 — citations du contrat §8.** `ReadText` : [V] `cgarchi-cli/main.cpp:248` ; défaut
`rose-roue/v2` : [V] `cgarchi-cli/main.cpp:694`. Corrigées ; compte des contrôles du script : 20.

**Nits.**
- Commentaire de `image_adapter_frames_resamples_and_thresholds` aligné sur ses cinq assertions.
- `image_file_is_decoded_to_the_luma_of_pil` : fichier temporaire de nom aléatoire
  (`std::random_device` et horloge), supprimé par le destructeur d'un garde, même sur un échec.
- `check_rose_commands.py` : contrôle 19, `--preset -` → code 2, motif « entree standard non admise »
  exigé (un `-` lu donnerait aussi un code 2, par le chargeur : mutation L4). Entrée standard des appels
  de la CLI fermée (`DEVNULL`) ; sortie d'erreur du dernier appel gardée.
- Dt-191 : titre SVG d'un fichier homonyme d'un préréglage embarqué ; comportement inchangé.

**Cas négatifs [M].** Une mutation à la fois (`mut.py`, une occurrence exacte), build de `TU` et
`cgarchi-cli`, `*rose_preset*:*sh_plates*` avec `CGARCHI_SH_PLATES_DIR`, script CLI ; original remis
et vérifié par `cmp` contre une copie prise avant.

| Mutation | Rouges |
|---|---|
| I3 : anneau maçonné `rose::kCanonicalRadius * 1.08` au lieu de `drawn` (`gothic_rose_drawings.cpp:182`) | R4-i, 4 comptes de la pierre (672 ; 1 956 ; 6 080 ; 21 412) ; avant la revue : tout vert |
| U1 : validation d'encodage retirée | 11 refus d'encodage ; script, contrôle 20 (code 0, SVG écrit) |
| U2 : substituts admis (`high = 0xBF` pour 0xED) | le seul refus 0xED |
| L4 : refus de `--preset -` retiré (`main.cpp`) | script, contrôle 19 (refus du chargeur « clé 'nom' absente » au lieu du motif) |

**Comptes [M]** (MSVC Release, `build/r0`, `TU.exe` depuis la racine du worktree) :
- `*rose*:*Rose*:*gothic*` : **717** passés, 1 sauté (R4-h), 6 désactivés (inchangé : aucun test ajouté) ;
- `*grammar*:*Grammar*` : **259** passés, 12 désactivés ;
- `*sh_plates*` avec `CGARCHI_SH_PLATES_DIR` : 1 passé, mêmes comptes et valeurs qu'au §1.22 ;
- `check_rose_commands.py` : **20 verts sur 20**.

**R4-k [M].** `git diff --stat -- 'src/cgarchi/shape_grammar_core*'` vide ; `sha256sum -c` :
`grammar_rose_wheel.grammar`, `grammar_rose_zones.grammar` (`0f283e39…`),
`rose_preset_paris_ouest.params` (`a483c45a…`), `parameterized_gothic_rose.cpp` et `.h` inchangés ;
SVG par défaut `3c5db697…85f4` ; `DISABLED_dump_layers`, 30 cas, identique (`cmp`) à
`…\scratchpad\r41\dump_before.txt`.

**Effort.** Une session d'agent d'≈ 15 min d'horloge (21 h 44 à 21 h 59, horodatages du scratchpad).

**Non fait, non mesuré.**
- Comptes figés de R4-i sous GCC (`ci-linux`, Dt-149) ; WebAssembly non construit.
- Émulation de la bande vitrée de SH dans le C++ : non faite ; sans objet depuis QR4-10 (a) (§1.24).
- Profils de la fig. 4 de VLD au pourtour : non relancés à la revue (relevé du contrat §9).

### 1.24 Décisions de l'utilisateur (2026-12-19, R4-3)

Les décisions D-20 à D-26, prises en R4-3 (§1.22) et à sa revue (§1.23), sont **validées par
l'utilisateur le 2026-12-19**, telles qu'elles y sont écrites (`rose_r4_plan.md`, ligne « Exécution ») :

1. **D-20** : `#` refusé dans la valeur d'un paramètre de préréglage (RC-17, Dt-189).
2. **D-21** : cadrage de SH émulé (C11) ; pierre = disque de 100/0,884 moins le verre, fenêtre carrée
   du disque ; verre = boîte serrée de ses sommets.
3. **D-22** : chaîne image → `Bitmap` dans `cgarchi` (C14).
4. **D-23** : CLI, `--preset -` refusé, contradiction `--grammar` / préréglage sur la grammaire chargée
   (RC-18, Dt-190).
5. **D-24** : clé JSON `preset.mention` et `<title>` du SVG (RC-18).
6. **D-25** : format du chargeur, nom identifiant, valeur non vide, BOM et CRLF admis (RC-17).
7. **D-26** : encodage des préréglages, UTF-8 strict et contrôles C0 refusés hors tabulation et CR
   (RC-17, Dt-189).

**QR4-10, option (a), validée par l'utilisateur le 2026-12-19** : le pourtour du vide suit VLD
(pierre pleine de 96 à 100, `bord` = 0,02). La convention **C15 devient définitive** ; **Dt-192 est
close**. L'écart de R4-i à la prédiction reste publié avec sa cause mesurée (divergence de VLD et de
SH au pourtour, §1.23) ; il n'est **pas** réglé vers la cible : Dt-186 reste ouverte. `rose-zones/v2`
ne reçoit ni bande vitrée ni rôle de verre au pourtour.

Reports : registre C11 (D-21), C14 (D-22), C15, RC-17 (D-20, D-25, D-26), RC-18 (D-23, D-24) ; contrat
§6.1, §8 et §9 ; plan, ligne « Exécution » et §6.1 ; dette Dt-186, Dt-192.

### 1.25 R4-4 — couplage F1 et écoinçons ajourés (2026-12-19)

Plan : `rose_r4_plan.md` §5, lot R4-4 ; critères §4 : R4-a, R4-b1, R4-b2, R4-e, R4-g, R4-i, R4-j,
R4-k, R4-l. Contrat : `rose_zones_contract.md` §3, §4.3, §4.4, §5, §6.2. Instruments hors dépôt :
`C:\Users\c_lau\AppData\Local\Temp\claude\s\718390378158\scratchpad\r44\` (`predict.py`, formes
closes écrites avant le code ; `mut.py`, `mutrun.sh`, `run_mut_*.txt` ; `snap.sh` et ses relevés
`list*_after1.txt`, `dump_after1.txt`, `sha_*.txt`, `cli_after1.txt` ; `render.py`, rendus de la
pierre ; `status_before.txt`, `status_after.txt`).

**Étape 0.** Les décisions de l'utilisateur du 2026-12-19 (D-20 à D-26, QR4-10 option (a)) sont
reportées avant le code (§1.24). Les prédictions de R4-4 sont écrites au §2 avant toute ligne de
code et toute mesure (22 h 20).

**Livré.**
- `src/cgarchi/gothic_rose.{h,cpp}` :
  - `HeadShape`, `CompartmentShape` et `compartment (const CompartmentShape &)` : une tête (C2 ou
    C1-P) et un compartiment décrits par une seule forme ;
  - `headLobeRadius` : rayon des lobes d'une tête sans fond, pour la règle de chute ;
  - `offsetPair` : paire extérieure F1 (contrat §4.3, registre C16) ;
  - `pairSpandrels` : écoinçons d'une paire (contrat §4.4, registre C17) ;
  - `kOffsetTolerance` (1e-12 Ø).
- Même fichier, refactorisation sans effet sur F0 : contours de tête extraits (`c2Head`, `jambHead`),
  `jambGeometry` sur des flancs donnés, `openFlanks` pour une tête sans fond. Avant tout ajout de F1,
  le dump des 30 cas est identique à celui de R4-1 (`cmp`) et l'empreinte du SVG par défaut est
  inchangée ; idem à la fin du lot.
- `src/cgarchi/shape_grammar_rose.{h,cpp}` :
  - `rose.couple` et `rose.ecoincon` construits ; RF-19 retiré ; RF-13 à RF-16 nommés ;
  - `RoseFieldRole::Spandrel` ;
  - objet secteur typé (compartiment, paire, écoinçons), qui porte la forme du compartiment de sa
    couronne (Dt-180) ;
  - lecture de la tête commune à `rose.compartiment` et `rose.couple` (`ReadHead`, `ReadLobes`,
    `DropHead`, Dt-178) ;
  - `rose.pose` d'un secteur vide n'ajoute aucun champ ;
  - chute des écoinçons, `FeatureDropped` de paramètre `ecoincons` : têtes dilatées jointes au-delà
    de `rayon_exterieur`, ou vide de moins de 0,04 de haut (`kMinSpandrelHeight`, C17).
- `src/cgarchi/data/rose_preset_paris_ouest.params` : `fond = decale`, `ecoincons = ajoures`, comme
  le prévoient le contrat (§2.1, §6.2) et le plan (§5) ; aucune autre valeur ne change.
  `fond_exterieur = 0.27` reste écrit et **n'a plus d'effet** sous F1 (Dt-173).
- `src/cgarchi/data/grammar_rose_zones.grammar` : **inchangé** (sha256 `0f283e39…`) ; ses défauts
  restent F0 (D-27, à soumettre).
- `test/tu_cgarchi_gothic_rose_offset.cpp` (nouveau) : 12 tests, `TEST_cgarchi_gothic_rose_offset`.
- `test/tu_cgarchi_gothic_rose_preset.cpp` : 3 tests ajoutés, 5 modifiés par le passage du préréglage
  à F1 (liste plus bas).
- `test/tu_cgarchi_gothic_rose_zones.cpp` : le test de RF-19 est remplacé (liste plus bas).
- `cgarchi-cli/tests/check_rose_commands.py` : 20 → **21** contrôles ; le contrôle 8 (refus de
  `fond = decale`) devient deux dérivations F1, code 0, sous-chemins = trous + 1 (37, puis 61 avec
  les écoinçons ajourés) ; le contrôle 12 attend 61 trous au préréglage ; `zones_holes` compte les
  trous selon `fond` et `ecoincons`.

**Construction F1 (C16).** Le fond de la paire est le décalage analytique, de largeur `arcature`, de
la moitié droite du contour de tête de `si`, de son début (naissance C2 ou point de tangence T+ de
C1-P) jusqu'à l'axe :
- chaque arc est remplacé par l'arc concentrique de rayon r + `arcature`, sur le même intervalle
  angulaire ;
- chaque segment C13 est translaté de `arcature` le long de sa normale extérieure ;
- au redent, les deux décalages qui l'encadrent sont coupés à leur intersection. Les candidats sont
  les intersections d'un décalage d'avant le redent (lobe latéral, segment C13 latéral) et d'un
  décalage d'après (segment C13 de tête, lobe de tête), dans les deux pièces et à une distance
  ≥ `arcature` de toute la demi-tête ; il en faut exactement une, sinon refus nommé. Aux défauts,
  l'intersection des deux lobes décalés (54,53 du centre) avale le raccord C13 ;
- arc brisé : l'arc droit décalé est prolongé jusqu'à l'axe (**onglet**, pas d'arc rond autour de la
  pointe) ;
- C2 : un arc de rayon `arcature` centré à la naissance relie le flanc décalé à la tête décalée ; il
  est au-delà du flanc et n'entre jamais dans un anneau.

La chaîne est coupée par le flanc qui prolonge le flanc droit de `si` (normale (cos α, −sin α),
α = 180°/n_int) et par le flanc commun x = `membre`/2 ; chacun doit la couper une fois, dans cet
ordre. La tête extérieure est celle de `rose.compartiment` sans fond (`openFlanks`), de `compte` =
n_ext, clé à `rayon_exterieur`, tournée de −180°/n_ext. Anneau droit : coin du flanc extérieur, tête,
coin du flanc commun, puis le fond parcouru du flanc commun au flanc extérieur, arcs tessellés à la
flèche C5 et exposés en `RoseArc` exacts. L'anneau gauche est son miroir. RF-15 : refus si un point du
fond est à une distance de l'origine ≥ celle du sommet de tête extérieure le plus proche. Le membre
de la paire doit être celui du compartiment intérieur (refus nommé) : les flancs extérieurs
prolongent les colonnettes intérieures.

**Écoinçons (C17).** Dans le repère du compartiment extérieur à gauche de la colonnette, la tête
extérieure est dilatée de `membre` par le même décalage analytique. La chaîne coupe l'axe de la
colonnette en V (sommet bas), puis le cercle `rayon_exterieur`. Le vide est formé de :
- la chaîne de V au cercle ;
- l'image miroir de cette chaîne par rapport à l'axe de la colonnette (tête voisine) ;
- l'arc du cercle entre les deux.

Il est tourné sur l'axe de la paire, puis copié à +360°/n_ext ; posé n_int fois, il donne n_ext
vides de rôle `Spandrel`, niveau 3. Aux défauts : V à **92,658840** (prévu 92,659), **17** sommets
(prévus 17), hauteur 3,34.

**Écart au plan découvert en cours de lot : écoinçons sous la grille.** Le balayage de Dt-184
(premier jet) trouve 3 cas admis à 69 trous pour 81 champs : n_int = 16, colonnette 0,016, ρ = 0,33,
κ = 1,06 **[M]**. Les écoinçons y ont **0,0107** unité de haut et 1,1e-4 unité² : l'accrochage de
`rose.pierre` (pas 0,01) les efface. Relevé de survie sur ρ, à n_int = 16 et colonnettes de 0,015 à
0,016 **[M]** (`…\r44\survival.txt`) :
- trous perdus à 0,0107 et 0,0113 de haut (69 et 77 trous sur 81) ;
- tous les trous gardés dès 0,036.

Règle retenue : un écoinçon moins haut que le diamètre de l'ouverture de la garde de `rose.pierre`
(2 × `kGothicGuardGridSteps` pas de 1e-`kGothicClipperPrecision` = 0,04 unité) tombe, avec
`FeatureDropped`, paramètre `ecoincons`. La borne est conservatrice : 0,036 survivait. C'est une
condition nécessaire, pas une preuve (Dt-195). Le préréglage n'en est pas affecté (hauteur 3,34).

**R4-a [M]** (`stone_region_is_valid_with_one_hole_per_field`) : défauts F1 et G (12 cas), écoinçons
ajourés puis aveugles, soit 26 dérivations. Pierre valide, 1 enveloppe, trous = 1 + n_int + 2 n_ext
(ajourés) ou 1 + n_int + n_ext (aveugles), aucune chute, aucune garde. Préréglage : 62 anneaux,
61 trous (`preset_derives_without_dropped_feature`). Niveaux et rôles
(`fields_carry_their_zone_level_and_role`) : 0 œil, 1 et 2 compartiments, 3 écoinçons (`Spandrel`).

**R4-b1 [M]** (`field_layer_is_invariant_by_the_inner_rotation_and_the_mirror_only`, 26 cas) :
- Xor(U, Rot_{n_int}(U)) = **0** et Xor(U, miroir(U)) = **0** (seuil 1e-6 A_D = 0,0314) ;
- Rot_{n_ext} mesurée et en échec : plus petite aire de Xor **3,27e3** sur les 26 cas. F1 est
  D_{n_int} (contrat §4.3). **Corrigé en §1.26** : cette mesure portait sur toute la réunion U, qui
  contient la zone intérieure de n_int compartiments ; elle échouait sous F0 comme sous F1 et ne
  pouvait pas voir une F1 redevenue D_{n_ext}. Le test la prend désormais sur les seuls champs de
  niveau 2, avec un témoin F0.

**R4-b2 [M]** (`stone_region_differs_from_its_inner_rotation_and_mirror_by_at_most_one_grid_step_per_length`) :
rapport aire de Xor / (L/128) ≤ **0,319** pour Rot_{n_int}, **0,000** pour le miroir.

**R4-e [M]** (`bottom_is_at_the_arcature_along_the_normal_of_the_inner_head`, géométrie seule).
Domaine : n_int ∈ {8, 12, 16} × tête intérieure {plein cintre, brisée, trilobée C1, C1-P à κ = 0,95,
1, 1,06, 1,21}, soit 21 paires :
- chaque arc du fond est concentrique à un arc de la tête de `si`, de rayon r + `arcature`, à
  1e-12 Ø près ;
- **416 sommets** mesurés sur la normale (pied dans l'arc de tête) ; écart maximal à `arcature` :
  **8,0e-15** (seuil 2e-10) ;
- **6 sommets exclus** : ceux de l'onglet de l'arc brisé, dont le pied tombe au-delà de la pointe ;
  la distance y est celle de la pointe, plus grande qu'`arcature` : au flanc commun, 5,239 contre
  5,1 à n = 12 (+2,7 %), de +1,3 % à +4,0 % selon n et `arcature` ; sur l'axe, hors de l'anneau,
  l'onglet dépasse le décalage exact de 0,58 (§1.26, `miter.py`) ;
- les redents du fond, où la normale n'est pas définie, ne sont pas mesurés. Leur distance à la tête
  vaut `arcature` par construction, mais n'est pas une largeur normale ;
- nulle part le fond n'est à moins de `arcature` du contour tessellé de la tête : plus petite
  distance 5,100000002.

**R4-g [M], prédiction** (`offset_bottom_of_the_preset_is_published`) : fond F1 du préréglage de
**53,447896** (coin du flanc extérieur) à **58,012122** (coin du flanc commun), contre une prédiction
de 53,448 à 58,012 (`predict.py`, écart < 1e-6). Relevé : 52,3 à 56,2 ± 1. **Minimum dedans,
maximum dehors de 0,81**, comme prédit. Publié, non réglé (Dt-194). Lobe et clés republiés
(`derived_heads_match_the_survey`, sous F1) : lobe extérieur 3,608120, intérieur 3,748626 ; clés
53,000000 et 96,000000, inchangés.

**R4-i [M], publié, non bloquant** (`roughness_at_the_sh_framing_is_published`, cadrage de SH,
préréglage F1 à écoinçons ajourés).
- Pierre : **Ps = 1,9262**, Pr = 1,7208 ; s5..s8 = 732 ; 2 248 ; 7 336 ; 26 304. Prédiction
  [1,90 ; 1,96] : **dedans**. Contre F0 (§1.22) : − 0,013. Toujours au-dessus de [1,79 ; 1,91]
  (Dt-186, cause mesurée en §1.23 : le pourtour VLD).
- Verre : **Ps = 1,9330**, Pr = 1,8709 ; s5..s8 = 848 ; 3 236 ; 11 492 ; 41 908. Prédiction
  [1,93 ; 1,98] : **dedans**, à 0,003 de la borne basse. Contre F0 : − 0,026, et − 0,047 sous SH
  (1,98).
- SH : pleines 1,79 / 1,74 ; vitrées 1,98 / 1,86.
- Les comptes figés du témoin de régression sont **mis à jour** sur ces valeurs (MSVC Release ; GCC
  non mesuré, Dt-149). Aucune valeur n'a été ajustée vers la cible.

**R4-j [M].**
- `layer_vertex_count_of_the_offset_preset` : **2 160** sommets = cadre 120 + œil 48 + 12 × 42
  + 24 × 45 + 24 × 17, égal à la prédiction ; pierre 2 160.
- `DISABLED_time_the_offset_preset_derivation` (médiane de 100, MSVC Release) : **4,14 ms** (min
  3,65, max 5,06), contre 2,80 ms pour les défauts F0 dans la même session ; prédiction 3 à 6 ms ;
  seuil 50 ms.

**Balayage de Dt-184 [M]** (`domain_sweep_admits_no_invalid_stone`, F1 à écoinçons ajourés).
- Domaine : n_int ∈ {8, 12, 16} × `arcature` ∈ {0,02 ; 0,0255 ; 0,031} × `colonnette` ∈ {0,011 ;
  0,0135 ; 0,016} × (C1-P : κ ∈ {0,95 ; 1 ; 1,06 ; 1,21} × ρ ∈ {0,33 ; 0,35 ; 0,4} ; ou têtes
  plein cintre, brisée, trilobée), soit **405 cas**.
- **351 admis**, dont 6 avec chute (3 de tête, 3 d'écoinçons sous la grille) et aucun avec garde ;
  tous ont une pierre valide, 1 enveloppe et un trou par champ.
- **54 refusés**, chacun par une erreur nommée. Ce sont les `require` de la grammaire (ρ = 0,33 sous
  1/(1 + 2κ) à κ = 0,95 et 1) et des refus de domaine de C1-P.
- Dt-184 est **close**.

**Refus et chutes nommés [M]** (`offset_refusals_are_named`, `pair_and_spandrel_refusals_are_named`,
`spandrels_whose_heads_meet_beyond_the_key_circle_are_dropped`,
`spandrels_lower_than_the_guard_opening_are_dropped`) :
- RF-13 « rose.couple : compte = 25 different de 2 x compte du compartiment interieur (12) » ;
- RF-14 « rose.couple : si : secteur qui n'est pas un compartiment » ;
- RF-15 « rose.couple : rose : arcature : fond decale au niveau des tetes exterieures » (arcature
  0,2 Ø) ;
- RF-16 « rose.ecoincon : sp : secteur qui n'est pas une paire » ;
- refus de la géométrie : `compte` exterieur ≠ 2 n_int, `arcature` ≤ 0 ou non finie, membre de la
  paire différent, membre de l'écoinçon ≤ membre/2, rayon ≤ 0, cercle non atteint ;
- chutes : colonnettes de 0,03 Ø (têtes dilatées jointes au-delà de 96 : aucun champ de niveau 3,
  37 trous), et la chute sous la grille ci-dessus.

**R4-k [M].**
- `git diff --stat -- src/cgarchi/shape_grammar_core*` : vide.
- sha256 inchangés de `grammar_rose_wheel.grammar` (`940aab83…`), `parameterized_gothic_rose.cpp`
  (`52d920fe…`), `parameterized_gothic_rose.h` (`79f1dbcd…`) et `grammar_rose_zones.grammar`
  (`0f283e39…`). La grammaire n'a pas changé (choix de D-27, que R4-k n'exige pas : §1.26) ; le
  préréglage change, lui (sha256 `a483c45a…` avant).
- Dump des 30 cas (`DISABLED_dump_layers`, `ROSE_DUMP_HEADS=plein_cintre,brisee,trilobee`) identique
  à `…\scratchpad\r41\dump_before.txt` (`cmp`).
- Empreinte du SVG par défaut `3c5db697…85f4` : contrôles 2 et 3 verts.
- Listes de tests : ajouts seuls (12 tests `TEST_cgarchi_gothic_rose_offset`, 3 tests de
  `TEST_cgarchi_gothic_rose_preset`), sauf un **renommage dû au retrait de RF-19** :
  `offset_bottom_and_open_spandrels_are_named_refusals` devient
  `offset_bottom_extrudes_and_open_spandrels_require_it`. Liste `*grammar*:*Grammar*` inchangée.

**Tests modifiés.**
- Par le retrait de RF-19 : `TEST_cgarchi_gothic_rose_zones.offset_bottom_and_open_spandrels_are_named_refusals`
  → `offset_bottom_extrudes_and_open_spandrels_require_it`. F1, avec ou sans écoinçons, dérive et
  s'extrude en une pièce triangulée. `ecoincons = ajoures` sans `fond = decale` reste refusé par la
  contrainte de la grammaire, à l'identique.
- Par le passage du préréglage à F1, dans `TEST_cgarchi_gothic_rose_preset` :
  - `embedded_preset_is_paris_west_on_rose_zones` : valeurs attendues `decale`, `ajoures` ;
  - `preset_values_are_the_grammar_defaults` : D-5 restreinte par D-27, `fond` et `ecoincons`
    exclus de la comparaison, défauts F0 exigés ;
  - `preset_derives_without_dropped_feature` : 38 → 62 anneaux ;
  - `out_of_domain_witnesses_are_named` : à colonnettes de 0,04 Ø, deux chutes de tête et une chute
    d'écoinçons, comptées exactement (le test exigeait que toute chute soit de `tete`) ;
  - `derived_eye_and_widths_are_the_surveyed_ones` : niveau 3 admis et non mesuré ;
  - `roughness_at_the_sh_framing_is_published` : bande de prédiction de R4-4 et comptes figés F1.

**R4-l [M]** : `check_rose_commands.py` : **21 verts sur 21**. F1 aveugle : code 0, 37 trous,
38 sous-chemins. F1 ajouré : 61 trous, 62 sous-chemins. Préréglage : 61 trous, 62 sous-chemins.

**Suites [M]** :
- `*rose*:*Rose*:*gothic*` : **731** tests verts (717 avant le lot), 7 désactivés ;
- `*grammar*:*Grammar*` : **259** verts, inchangé ;
- `*sh_plates*` avec `CGARCHI_SH_PLATES_DIR` : 1 vert.

Suite complète et filtre cggraph non lancés (consigne).

**Mutations [M]** (`…\r44\mut.py`, `mutrun.sh`, `run_mut_*.txt`) : 17 mutations, une à une ; pour
chacune, construction, filtre `*rose_offset*:*rose_preset*:*rose_zones*`, `check_rose_commands.py`,
puis retrait et `cmp` au fichier d'avant (17 / 17 identiques) ; reconstruction finale.

| # | Mutation | Vue rouge par |
|---|---|---|
| A1 | redent non coupé (décalages bruts) | R4-a et 18 autres tests ; CLI 6 rouges (F1 refusé) |
| E1 | rayon décalé de `arcature` × (1 + 1e-9) | R4-e seul |
| B1 | second écoinçon tourné de 0,01° de trop | symétrie de l'écoinçon ; R4-b1 (miroir) |
| B2 | écoinçons posés au-delà de 180° décalés de 0,01° | R4-b1 (rotation) ; R4-i |
| B3 | second écoinçon tourné de 0,5° de trop | R4-b2 (miroir) ; R4-b1 ; R4-i |
| B4 | écoinçons posés au-delà de 180° décalés de 0,5° | R4-b2 (rotation) ; R4-b1 ; R4-i |
| G1 | flanc commun à 1,1 × `membre`/2 | R4-g (`offset_bottom_of_the_preset_is_published`) ; paire des défauts ; R4-i |
| I1 | écoinçons dilatés de 1,05 × `membre` | R4-i ; chute sous la grille |
| J1 | flèche de la paire divisée par deux | R4-j (2 160 sommets) ; R4-i |
| K1 | redent de C1 déplacé de 1e-9 (chemin F0 partagé) | R4-k : dump des 30 cas différent de r41 |
| R1 | RF-13 retiré | `pair_and_spandrel_refusals_are_named` |
| R2 | RF-14 retiré | idem |
| R3 | RF-16 retiré | idem |
| R4 | RF-15 retiré | `offset_refusals_are_named`, `pair_and_spandrel_refusals_are_named` |
| D1 | chute sous la grille retirée | balayage de Dt-184 ; `spandrels_lower_than_the_guard_opening_are_dropped` |
| D2 | chute de l'écoinçon vide retirée | `spandrels_whose_heads_meet_beyond_the_key_circle_are_dropped` ; témoin hors domaine du préréglage ; refus de la géométrie |
| L1 | écoinçons non posés | R4-l : 2 contrôles rouges (38 sous-chemins pour 61 trous) ; R4-a ; R4-j ; R4-i |

Première passe : 13 mutations, toutes rouges ; mais R4-b2 n'était vu rouge que par A1, qui casse
tout. B1 et B2 (0,01°) restent sous L/128 sur la pierre. B3 et B4 (0,5°) ont été ajoutées : R4-b2
rouge, rotation et miroir. L'échec exigé de Rot_{n_ext} sous F1 n'a pas de mutation : rendre F1
D_{n_ext} n'est pas une mutation locale. **Faux** : la mutation N1 (compartiment gauche tourné au
lieu du miroir) est locale, et l'assertion d'alors ne la voyait pas (§1.26).


**Décisions soumises** (validées par l'utilisateur le 2026-12-20, D-27 en option (b), §1.27).
- **D-27 — Défauts de `rose-zones/v2` restés F0 (soumise ; option (b) retenue le 2026-12-20, voir
  §1.27 : défauts alignés sur le préréglage).** Le préréglage passe à F1. La
  grammaire garde `fond = arc` et `ecoincons = aveugles` par défaut. C'est un choix de stabilité du
  texte embarqué (sha256 `0f283e39…` inchangé), exigé par aucun critère : R4-k (plan §4) porte sur
  `grammar_rose_wheel.grammar`, `shape_grammar_core*` et `parameterized_gothic_rose*`, D-18 sur
  RF-19, et aucun test n'épingle ce sha256 (justification corrigée en §1.26). D-5 (« les défauts de
  la grammaire suivent le préréglage », contrat §2.1) est restreinte : vraie sauf pour `fond` et
  `ecoincons`. Options : (a) garder F0 en défauts (état livré ; renommer
  `preset_values_are_the_grammar_defaults`) ; (b) aligner les défauts sur le préréglage : deux
  lignes, sha256 changé, à reprendre les 5 `derive({})` de `tu_cgarchi_gothic_rose_zones.cpp`,
  celui du croquis, le contrôle CLI 1 et les documents (détail en §1.26).
- **D-28 — Chutes et refus des écoinçons (soumise ; validée le 2026-12-20, §1.27).** Le contrat §4.4 proposait [H] : vide vide
  ou non simple → `FeatureDropped`. Retenu :
  - vide vide (têtes dilatées jointes au-delà de `rayon_exterieur`, ou sur lui à `kOffsetTolerance`
    près, §1.26) → `FeatureDropped`, paramètre `ecoincons` ;
  - vide de moins de 0,04 de haut → idem (C17) ;
  - configurations dégénérées (redent sans intersection unique, axe coupé plus d'une fois sous le
    cercle, cercle non atteint, membre ≤ membre/2) → **refus nommés**, pas des chutes. Aucune n'est
    atteinte par le balayage de Dt-184.
- **D-29 — Conventions du décalage analytique (soumise ; validée le 2026-12-20, §1.27)** (C16) :
  - onglet à la pointe de l'arc brisé, plutôt que l'arc rond du décalage exact ;
  - intersection unique au redent, sinon refus ;
  - RF-15 mesuré contre les sommets de la tête extérieure tessellée ;
  - membre de la paire égal à celui du compartiment intérieur.

**Non fait ou non mesuré.**
- GCC / `ci-linux` : non mesuré (Dt-149). Le décalage fait des produits et des sommes qui peuvent se
  contracter en FMA ; les tests de R4-e ont une tolérance de 1e-12 Ø, le dump F0 est mesuré sous MSVC
  seulement.
- Suite complète et filtre cggraph : non lancés (consigne).
- Phase `rayon_sur_axe` : couverte par G (R4-a, R4-b) ; absente du balayage de Dt-184.
- R4-c (calage aux mi-zones) : non reformulé pour F1. Les tests F0 restent verts ; sous F1, le point
  (75, 97,5°) est dans un compartiment de paire **[H]**, non testé.
- Largeur de pierre entre une tête extérieure et un écoinçon : `membre` = `colonnette` (D-8), non
  relevée (Dt-170, inchangée).
- Effort : voir §2.

### 1.26 R4-4, corrections de revue (2026-12-19)

Revue de R4-4 : 3 majeurs, 2 mineurs, 5 nits. Scripts du relecteur :
`C:\Users\c_lau\AppData\Local\Temp\claude\s\718390378158\scratchpad\rev44\` (`edge.py`, `mutx.py`,
`c13.py`, `spcheck.py`, `miter.py`, `sweep.py`). Instruments de la correction :
`…\scratchpad\r44fix\` (`mut.py`, `mutrun.sh`, `run_mut_*.txt`, `cli_mut_*.txt`, `suite_*.txt`,
`cli_final.txt`, `sha_after.txt`, `dump_after.txt`, `status_before.txt`, `status_after.txt`). Les
défauts de `grammar_rose_zones.grammar` et le préréglage ne changent pas (D-27 attend la décision de
l'utilisateur).

**M1 — violation d'accès dans `pairSpandrels` [M].** Quand V tombe à moins d'environ
`kOffsetTolerance` sous le cercle `rayon_exterieur`, `between` écarte la seule pièce de la tête
dilatée entre V et le cercle (longueur ≤ `kOffsetTolerance`) ; `side` est vide et `side.back ()`
est un comportement indéfini. Reproduit par le relecteur (`edge.py`, bissection sur `colonnette`) :
plein cintre, n_int = 12, `colonnette` = 0,03126483189867575, et arc brisé, n_int = 8,
0,06418997433368351 ; `cgarchi-cli` sort en 0xC0000005. Le balayage de Dt-184 ne passait pas par
ces valeurs.
- Correctif : `side.empty ()` est un vide vide, aucun anneau, comme des têtes dilatées jointes
  au-delà du cercle. `rose.ecoincon` le rapporte par la chute existante (`FeatureDropped`,
  `ecoincons`), message élargi : « se rejoignent au-delà du cercle de rayon R ou sur lui, à 2e-10
  près ». C'est D-28, étendue au cas limite, toujours à soumettre.
- Tests : `spandrels_whose_heads_meet_on_the_key_circle_are_dropped` (géométrie : aucun anneau,
  aucune exception ; grammaire : une chute `ecoincons`, aucun champ de niveau 3, 37 et 25 trous,
  pierre valide) ; `check_rose_commands.py`, contrôle 21 (deux appels, code 0, une seule entrée,
  la chute, sous-chemins = 1 + 3 n_int + 1). **23 contrôles sur 23.**
- Autres conteneurs du code F1, relus un à un (`gothic_rose.cpp`, `offsetChain` à
  `pairSpandrels` ; `shape_grammar_rose.cpp`, `DoPair`, `DoSpandrel`) :
  - `offsetPair` : `bottom` (sortie de `between` entre les deux flancs) pouvait être vide si les
    deux flancs coupent le fond au même point à `kOffsetTolerance` près ; l'anneau aurait perdu son
    fond sans refus. **Refus nommé ajouté** : « fond decale : flancs exterieurs sans largeur au fond
    (les deux flancs coupent le fond au meme point, a kOffsetTolerance pres) ». Aucun cas connu ne
    l'atteint ; non testé (pas de configuration construite).
  - Non vides par construction, laissés sans garde : `off` (une pièce par pièce de `halfHead`, qui
    en pose au moins une) ; `chain` sous `toAxis` (arc brisé, sans redent : `chain` contient `off`) ;
    `right`, `common`, `axis` (taille vérifiée avant `.front ()`) ; `here[0]`, `here[1]` (taille 2
    vérifiée) ; `out.back ()` de `cuts` (`out.empty ()` testé) ; `pts` de `tessellate` (au moins
    deux sommets) ; `pair.rings.front ()` (anneau poussé juste avant) ; `rings.front ()` de
    `DoSpandrel` (branche non vide).

**M2 — l'échec exigé de Rot_{n_ext} était tautologique [M].** Le test mesurait Xor(U, Rot(U)) sur
toute la réunion des champs ; U contient la zone intérieure, de n_int compartiments, qui n'admet pas
la rotation de 360/n_ext : la mesure échouait sous F0 comme sous F1. La phrase du §1.25 (« une F1
redevenue D_{n_ext} le ferait rouge ») était fausse, comme « l'échec exigé n'a pas de mutation » :
la mutation N1 est locale.
- Correctif : Xor mesuré sur les **seuls champs de niveau 2** (2 n_int anneaux, compte exigé).
  F1 : plus petite aire **433** sur les 26 cas (seuil 0,0314). Témoin F0 (`fond = arc`, même
  n_int, tête et phase, 13 cas) : plus grande aire **0**, sous le seuil exigé : le niveau 2 de F0
  est D_{n_ext}.
- Mutation N1 (compartiment gauche = le droit tourné de 360/n_ext au lieu du miroir) : l'assertion
  Rot_{n_ext} du niveau 2 rougit (aire **0** contre > 0,0314), avec 6 autres tests du fichier.

**M3 — décalage des segments C13 non testé [M].** La mutation S1 (segments décalés du mauvais côté)
laissait tout vert. Seuls 9 cas du balayage (n_int = 8, `colonnette` 0,011, κ = 1,21, les trois
`arcature` × les trois `lobe`) passent d'admis à refusés sous S1, tous dans `rose.ecoincon`
(relecteur, `c13.py`).
- `spandrel_on_c13_joints_is_at_the_member_width_of_the_outer_heads` épingle l'un d'eux (ρ = 0,35).
  Géométrie : les sommets de l'écoinçon hors du cercle (**29**) sont à la distance `membre` de la
  tête C1-P exacte la plus proche, recalculée dans le test par la forme close de `gothic_rose.h`
  (flanc sous T+, lobes, segments C13 par M) ; écart maximal **4,5e-14** (seuil 1e-12 Ø) ;
  **2** sommets ont pour élément le plus proche un segment C13. Grammaire : aucune chute,
  16 champs de niveau 3, **41** trous (1 + n_int + 2 n_ext), pierre valide, une enveloppe.
- Comptes du balayage de Dt-184 figés : **405** cas, **351** admis, **54** refusés, **6** avec
  chute, **0** avec garde (au lieu de « plus de la moitié admise »).
- Mutation S1 : le nouveau test rougit (refus « decalage de la tete sans intersection unique au
  redent (0 intersections admises) »), et le balayage aussi (342 admis, 63 refusés).

**m1 — justification de D-27 inexacte.** « Pour que R4-k tienne » était faux : R4-k (plan §4)
porte sur `grammar_rose_wheel.grammar`, `shape_grammar_core*` et `parameterized_gothic_rose*`, pas
sur `grammar_rose_zones.grammar` ; D-18 porte sur RF-19 (refus de F1 par le terminal avant R4-4) ;
aucun test n'épingle le sha256 `0f283e39…`. Garder F0 en défauts est un choix de stabilité du texte
embarqué. Réécrit au §1.25 (D-27), au contrat (§2.1) et en Dt-193. Les deux options sont
soumises à l'utilisateur :
- (a) garder F0 en défauts : état livré ; D-5 restreinte à `fond` et `ecoincons` près ; le test
  `preset_values_are_the_grammar_defaults` est à renommer ;
- (b) aligner les défauts sur le préréglage (`fond = decale`, `ecoincons = ajoures`) : deux lignes
  de la grammaire, sha256 changé ; à reprendre : les 5 `derive({})` de
  `tu_cgarchi_gothic_rose_zones.cpp` (l. 369, 413, 425, 455, 460), celui du croquis
  (`tu_cgarchi_gothic_rose_zones_sketch.cpp:272`), le contrôle CLI 1 (37 trous attendus), les
  documents (contrat §2.1, journal). Relevé en plus à la correction : les dérivations partielles qui
  héritent de `fond`, par exemple `{{"ecoincons", "ajoures"}}` (`tu_cgarchi_gothic_rose_zones.cpp:498`,
  refus attendu qui disparaîtrait) ; liste établie par lecture des appels, minorant.

**m2 — écart de l'onglet chiffré [M]** (`…\rev44\miter.py`, forme close de l'arc brisé décalé contre
le décalage exact, clé intérieure 53, membre 2,7). Au flanc commun, la distance de l'onglet à la tête
intérieure est **5,239** contre `arcature` = 5,1 à n = 12 (**+2,7 %**) ; de **+1,3 %** à **+4,0 %**
pour n ∈ {8, 12, 16} et `arcature` ∈ {4 ; 5,1 ; 6,2}. Sur l'axe, l'onglet dépasse le décalage exact
de **0,58** (n = 12, 5,1 ; de 0,46 à 0,73), hors de l'anneau, coupé au flanc commun. Reporté au
§1.25 (R4-e) et en Dt-196. Commentaire de `offsetPair` corrigé : la distance au fond n'est
`arcature` que là où le pied de la normale tombe dans l'arc de tête, pas sur le prolongement de
l'onglet.

**Nits.**
- `shape_grammar_rose.cpp` : la règle de `kMinSpandrelHeight` est énoncée (la chute protège le vide
  contre l'effacement par l'accrochage de `rose.pierre` ; borne suffisante, non nécessaire, 0,036
  gardait ses trous) ; `kMinSpandrelHeight` est `constexpr` (puissance de dix `constexpr`, même
  valeur : 4 / 100 et 4 × 0,01 arrondissent au même `double`, le facteur 4 étant exact).
- Journal §2, ligne R4-4 du coût : instrument rétabli tel qu'écrit à la prédiction
  (`DISABLED_time_the_zones_derivation`, relevé `…\r44\pred_rows.py` de 22 h 20), avec une note
  d'amendement datée pour le banc réellement employé.
- `gothic_rose.h` : refus « membre non fini » de `offsetPair` listé, et le nouveau refus du fond
  sans largeur ; `pairSpandrels` : vide vide étendu au cas limite.
- Dt-195 : recommandation du relecteur (comptage trous / champs dans `rose.pierre`, en ceinture) et
  balayage `sweep.py` du relecteur (1 840 cas admis supplémentaires, aux transitions de chute sur
  `colonnette`, aucun trou perdu).

**Mutations [M]** (`…\r44fix\mut.py`, `mutrun.sh`) : une à la fois ; construction de `TU` et
`cgarchi-cli`, filtre `*rose_offset*`, `check_rose_commands.py`, restauration, `cmp` au fichier
sauvegardé (3 / 3 identiques), `touch`, reconstruction finale.

| # | Mutation | Vue rouge par |
|---|---|---|
| G1 | garde `side.empty ()` retirée | `spandrels_whose_heads_meet_on_the_key_circle_are_dropped` (exception SEH 0xc0000005) ; CLI : contrôle 21, 2 rouges, code 3221225477 |
| N1 | paire D_{n_ext} : compartiment gauche tourné au lieu du miroir | R4-b1 : Rot_{n_ext} du niveau 2 à 0 (et miroir) ; 6 autres tests |
| S1 | segments C13 décalés du mauvais côté | `spandrel_on_c13_joints_is_at_the_member_width_of_the_outer_heads` ; balayage (342 admis) |

**Suites [M]** (MSVC Release, `build/r0`, depuis la racine du worktree) :
- `*rose*:*Rose*:*gothic*` : **733** verts (731 avant, + 2 tests), 1 ignoré
  (`sh_plates` sans `CGARCHI_SH_PLATES_DIR`), 7 désactivés ;
- `*grammar*:*Grammar*` : **259** verts, inchangé ;
- `*sh_plates*` avec `CGARCHI_SH_PLATES_DIR` : 1 vert ;
- `check_rose_commands.py` : **23** verts sur 23.

Suite complète et filtre cggraph non lancés (consigne).

**R4-k [M].** `git diff --stat -- src/cgarchi/shape_grammar_core*` : vide. sha256 inchangés :
`grammar_rose_wheel.grammar` `940aab83…`, `grammar_rose_zones.grammar` `0f283e39…`,
`parameterized_gothic_rose.cpp` `52d920fe…`, `.h` `79f1dbcd…` ; préréglage `db77885e…`, non modifié
depuis R4-4 (date du fichier : 22 h 36). Dump des 30 cas identique à `…\r41\dump_before.txt` (`cmp`).
Empreinte du SVG par défaut `3c5db697…85f4` : contrôles 2 et 3 verts. Listes de tests : deux ajouts
(`TEST_cgarchi_gothic_rose_offset`), aucun renommage.

**Non fait.** GCC / `ci-linux` non mesuré (Dt-149) ; le refus du fond sans largeur n'a pas de
configuration de test ; D-27, D-28, D-29 restent à soumettre.

### 1.27 Décisions de l'utilisateur (2026-12-20, R4-4) ; défauts de `rose-zones/v2` en F1

Validées par l'utilisateur le 2026-12-20, telles qu'elles sont écrites au §1.25 :

1. **D-27, option (b)** : les défauts de `rose-zones/v2` sont les valeurs du préréglage `paris-ouest`,
   F1 compris : `fond = decale`, `ecoincons = ajoures`. D-5 vaut sans restriction.
2. **D-28** : chutes et refus des écoinçons (registre C17).
3. **D-29** : conventions du décalage analytique (registre C16), onglet à la pointe de l'arc brisé
   compris.

Instruments hors dépôt : `C:\Users\c_lau\AppData\Local\Temp\claude\s\718390378158\scratchpad\r45\`
(`snap.sh` et ses relevés `*_before.txt`, `*_after.txt`, `*_final.txt` ; `edit_*.py` ;
`same_stone.py` ; `run_mut*.txt`, `cli_mut.txt` ; `status_before.txt`).

**Écarts de défauts entre grammaire et préréglage [M].** Sur les 16 paramètres du préréglage, seuls
`fond` et `ecoincons` différaient : `preset_values_are_the_grammar_defaults` compare désormais les
16, sans exclusion, et passe. `epaisseur` et `sortie` ne sont pas dans le préréglage et ne
changent pas.

**Règle en vigueur.**
- La grammaire seule dérive la rose de référence : aux défauts, `rose svg --grammar rose-zones/v2`
  et `rose svg --preset paris-ouest` écrivent des calques `pierre`, `verre` et `lignes` identiques ;
  les deux fichiers ne diffèrent que par le `<title>` **[M]** (`same_stone.py`).
- F0 se demande : `fond = arc` et `ecoincons = aveugles`. `fond = arc` seul est refusé par la
  contrainte de `ecoincons` (sujet nommé).
- Les tests de F0 demandent F0 explicitement. Leurs mesures sont inchangées : arcature
  **1,1769** unité, **1 608** sommets de calques, **37** trous.

**Livré.**
- `src/cgarchi/data/grammar_rose_zones.grammar` : deux lignes (défauts de `fond` et `ecoincons`) ;
  LF, 5 653 octets ; sha256 `0f283e39…` → **`ebe3d3375fc8…7e20a9`**. Seule autre référence au
  sha256 tenue à jour : contrat §7 (les mentions de `0f283e39…` dans §1.19 à §1.26 sont l'état de
  ces lots). Aucun test n'épingle ce sha256.
- `test/tu_cgarchi_gothic_rose_zones.cpp` : aide `arcBottom` (F0 demandé). Elle est appliquée :
  - à la grille G (`params`) ;
  - au balayage autour de κ = 1 ;
  - à R4-c ;
  - à l'arcature F0 ;
  - au compte de sommets de R4-j.

  Autres changements :
  - `extrusion_of_the_defaults_is_one_triangulated_piece` extrude les défauts (F1), puis F0 ;
  - `offset_bottom_extrudes_and_open_spandrels_require_it` demande `ecoincons = aveugles` pour F1
    aveugle ; le refus est obtenu par `fond = arc` seul ;
  - `layer_vertex_count_of_the_arc_bottom` (nom depuis §1.28) compte les sommets de F0 ;
  - `DISABLED_time_the_zones_derivation` mesure F0 (§1.28) ; le temps de F1 est celui de
    `DISABLED_time_the_offset_preset_derivation`.
- `test/tu_cgarchi_gothic_rose_zones_sketch.cpp` :
  - F0 demandé dans `each_zone_rule_binds_its_sector_once_on_the_arc_bottom` (nom depuis §1.28) ;
  - `derive({})` comparé aux 42 appels de F1 ajouré ;
  - F1 aveugle demandé ;
  - `the_phase_rotates_both_zones_together` vérifie F0 puis F1 aux défauts ;
  - `the_requires_name_their_parameter` : `ecoincons` refusé par `fond = arc` seul ;
    `fond_exterieur = 0.26` refusé sous F0 demandé, admis aux défauts.
- `test/tu_cgarchi_gothic_rose_preset.cpp` : `preset_values_are_the_grammar_defaults` exige
  `decale` et `ajoures` et compare les 16 paramètres.
- `cgarchi-cli/tests/check_rose_commands.py` : 23 → **24** contrôles. Le contrôle 1 dérive les
  défauts (61 trous au lieu de 37). Le contrôle 8 demande F0, puis F1 aveugle, puis F1 ajouré
  (37, 37, 61 trous).
- Aucun test ajouté ni renommé à ce stade : listes `*rose*:*Rose*:*gothic*` et
  `*grammar*:*Grammar*` identiques avant et après (`cmp`) ; deux renommages en §1.28.
- Contrat §7.2 : la branche F1 aveugle compte 29 appels (cadre, œil, compartiment et ses 12 poses,
  `rose.couple` et ses 12 poses, `rose.pierre`), et non 30.

**Mutation [M].** Défauts remis à F0 : le fichier retrouve le sha256 `0f283e39…`. Résultats :
- filtre `*rose*:*Rose*:*gothic*` : **5** rouges :
  - `preset_values_are_the_grammar_defaults` ;
  - `offset_bottom_extrudes_and_open_spandrels_require_it` ;
  - `the_offset_branch_binds_the_pair_and_the_spandrel_once` ;
  - `the_phase_rotates_both_zones_together` ;
  - `the_requires_name_their_parameter` ;
- filtre `*grammar*:*Grammar*` : 1 rouge, `preset_values_are_the_grammar_defaults` ;
- CLI : 23 sur 24, contrôle 1 rouge (37 trous).

Remise en place : `cmp` à la copie sauvegardée, `touch`, reconstruction (grammaire réembarquée),
tout vert.

**Suites [M]** (MSVC Release, `build/r0`) :
- `*rose*:*Rose*:*gothic*` : **733** verts, 1 ignoré (`sh_plates` sans `CGARCHI_SH_PLATES_DIR`),
  7 désactivés ;
- `*grammar*:*Grammar*` : **259** verts ;
- `*sh_plates*` avec `CGARCHI_SH_PLATES_DIR` : 1 vert (R4-h) ;
- `check_rose_commands.py` : **24** verts sur 24.

Suite complète et filtre cggraph non lancés (consigne).

**R4-k [M].**
- `git diff --stat -- src/cgarchi/shape_grammar_core*` : vide.
- sha256 inchangés : `grammar_rose_wheel.grammar` `940aab83…`, `parameterized_gothic_rose.cpp`
  `52d920fe…`, `.h` `79f1dbcd…`.
- Dump des 30 cas identique à `…\r41\dump_before.txt` (`cmp`).
- Empreinte du SVG par défaut de la roue `3c5db697…85f4` : contrôles 2 et 3 verts.

**Dette.**
- Dt-193 et Dt-196 sont closes.
- Note ajoutée à Dt-173, Dt-195 et Dt-197.

**Reports.**
- Plan : ligne « Exécution » ; « Bilan de R4 ».
- Contrat :
  - §2.1 : défauts, règle ;
  - §4.3 et §4.4 : D-28 et D-29 ;
  - §7 : sha256 ;
  - §7.1 : instanciation aux défauts, F0 et F1 ;
  - §7.2 et §8 : comptes ;
  - §12 : HZ-3.
- Registre : C12, C16, C17.

**Non fait.** GCC / `ci-linux` non mesuré (Dt-149).

### 1.28 D-27, corrections de revue (2026-12-20)

Revue de §1.27 : 0 bloquant, 0 majeur ; 3 mineurs, 1 nit.

- **Noms de tests.** Deux tests portaient « defaults » et vérifient F0 demandé :
  - `TEST_cgarchi_gothic_rose_zones_sketch.each_zone_rule_binds_its_sector_once_with_the_defaults`
    → `each_zone_rule_binds_its_sector_once_on_the_arc_bottom` ;
  - `TEST_cgarchi_gothic_rose_zones.layer_vertex_count_of_the_defaults`
    → `layer_vertex_count_of_the_arc_bottom`.

  Noms reportés : contrat §7.2, §1.19, §1.21, §1.27 et §2 (ligne R4-2).
- **§1.25.** L'en-tête et les trois puces disent que les décisions ont été soumises, puis validées
  le 2026-12-20. La puce D-27 renvoie à l'option (b) (§1.27).
- **Temps.** `DISABLED_time_the_zones_derivation` mesure F0 (`fond = arc`, `ecoincons =
  aveugles`). Avant, il dérivait les défauts F1 et doublait
  `DISABLED_time_the_offset_preset_derivation`. Nom inchangé.
- **Nit.** Docstring de `check_rose_commands.py` remise à la largeur du reste.

**Listes de tests [M].** `--gtest_list_tests` avant et après : seuls les deux noms ci-dessus
diffèrent (`diff`).

---

### 1.29 Rose à zones au catalogue et dans maker (2026-12-25)

Demande de l'utilisateur : la rose à zones dans maker. Ce lot vient après R4, qui laissait le
catalogue de côté (QR4-6).

- `ParameterizedGothicRoseZones` (`src/cgarchi/parameterized_gothic_rose_zones.{h,cpp}`), entrée
  `shape.gothic.rose_zones` (« Gothic Rose Zones »), 4ᵉ forme gothique, 33ᵉ du catalogue : 15 réglages
  sur `rose-zones/v2`, de mêmes défauts que la grammaire (RC-20, RC-21).
- Génération et diagnostics communs aux deux roses dans `ParameterizedGothicRoseBase`. L'API de
  `ParameterizedGothicRose` est conservée ; ses tests passent sans modification.
- `cgwasm/wasm_api.cpp` : erreur, avertissements et garde d'export lisent la base.
- **[M]** 24 combinaisons Phase × Head × Outer zone aux défauts : maillage strict. Chaque borne
  essayée seule, sur 4 têtes × 3 zones : 206 maillages stricts, 82 erreurs nommées (Dt-255). Balayage
  aléatoire de 6 000 réglages : 2 670 maillages stricts, 3 330 erreurs nommées, aucune exception.
- **[M]** `Regenerate` (MSVC Release, moyenne de 30) : 5,7 ms aux défauts (8 880 faces), 9,2 ms au plus
  lent des 12 cas à 24 compartiments intérieurs ; la roue à 12 compartiments : 1,2 ms.
- **[M]** WebAssembly (2026-12-25) : `check_module.mjs` vert à 33 formes dont 4 gothiques ; page
  `gothic.html` ouverte dans Chrome : rose aux défauts (8 880 faces), zone extérieure en arc (3 888),
  Eye ratio 0 signalé en bannière, rose à roue inchangée (2 304), aucune erreur de script. Non essayés :
  les exports depuis la page.
- **[M]** Suite TU (MSVC Release) : 4 301 réussis, 13 sautés, 0 échec.

---
## 2. Journal de prédictions

Repris de `gothic_rose_windows_feasibility.md` §5.5 ; tenu ici à chaque lot.

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| Étude | `architecture_rosace.obj` est présent à la racine (énoncé de la demande) | `ls` à la racine | absent | produit seulement quand `TU` tourne depuis la racine | 1. affirmation sur l'existant, non vérifiée |
| Étude | Pr(Troyes) = 1,55 (SH, p. 406) | recalcul manuel (§1.1 de l'étude) | 1,544 | 0,006 | à établir (arrondi de l'article ou variante) |
| R0 | maillages identiques à l'octet ; cas négatif détecté | comparaison OBJ (sha256, 4 réglages), MSVC Release | 4 / 4 identiques ; 0,11 → 4 / 4 différents | aucun | — (GCC non mesuré, Dt-131) |
| R1 | n + 1 trous, région valide sur 20 cas | test | — | — | — |
| R1 | ≤ 20 000 sommets à n = 12 | compte des anneaux | — | — | — |
| R1b | lobes exacts < 1e-9 × Ø | test | — | — | — |
| R2 | `Regenerate` < 50 ms à n = 12 | banc natif | — | — | — |
| R2 | covariance à 1e-9 relatif | test | — | — | — |
| R3 | Ps des parties pleines de la rose R2 dans [1,556 ; 1,980] | instrument R3 | — | — | — |

Lignes de l'option (b), reprises de `rose_grammar_plan.md` §5.3. Elles remplacent, pour la suite,
les lignes R1, R1b et R2 ci-dessus : ces lots deviennent RG1 à RG4. Les critères correspondants
sont réécrits avec leur point de mesure (`rose_grammar_contract.md` §9).

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| Étude (b) | Surcoût de (b) : +15 à 20 j (`shape_grammar_feasibility.md` §4.1) | réestimation par lots (plan §4) | +0,25 à +2 j-dev [E] | −13 à −19,75 j | — (réestimation, pas une mesure : G0-G2 réalisés entre-temps) |
| Étude (b) | R1 (b) tenable à 1e-6 × aire du disque sur la région | simulation `symdiff.py` | ≈ 4,6 unités² contre 0,031 [E] | ×150 | 2 : instrument biaisé (grille de 1/128 incluse dans la mesure) |
| Étude (b) | R1 (d) : « ≈ 40 000 au pas fixe de 1° » | compte `counts.py` (anneaux 2D) | ≈ 2 900 [E] | unité indéfinie | 2 : instrument non nommé |
| Étude (b) | R1 (c) : `RegionRepaired` attendu | lecture de la déclaration | impossible par construction [V] `architecture_gothic.h:166` | — | 1 : affirmation sur l'existant non vérifiée |
| Étude (b) | R3 (c) : somme des aires = aire du disque à 1e-6 | déficit d'un polygone inscrit | ≈ 2,7e-3 contre πR² [E] | ×2 700 | 2 : référent non nommé |
| RG0 | `rose-roue/v2` (n = 12, deux phases) se dérive depuis l'EBNF et le contrat sans construction hors langage | chargeur réel, bibliothèque factice (contrat §8) ; 11 cas négatifs | chargée et dérivée ; appels égaux à la dérivation à la main ; 11 / 11 refus attendus [M] | aucun | — |
| RG0 (revue) | Plan §5.1, RG2 : `rose.pierre` absent → refus `primitive` | lecture de la dérivation : sans appel, aucun terminal ne s'exécute | impossible ; `ConstructionFailed` par `DeriveRose` (RF-7), plan aligné | — | 1 : affirmation sur l'existant non vérifiée |
| RG0 (revue) | `oeil = 0` donne une rose sans œil | forme close de C2 (contrat §2.1) | couronne faisable pour n ≤ 5 seulement | toute la plage n ≥ 6 | 1 : affirmation non vérifiée |
| RG0 (revue) | R1b (b) mesurable à 1/128 sur la polyligne | flèche C5 = 0,04 unité ≈ 5 pas de grille | une tangence au milieu d'une corde dépasse le seuil | ≈ ×5 | 2 : instrument biaisé ; mesure déplacée sur les cercles de construction, 1e-9 × Ø |
| R3 | (c) \|aire(pierre) + aire(verre) − aire(cadre accroché)\| ≤ 1e-12 × A_D (seuil d'acceptation : 1e-6 × A_D) | instrument R3 ; mesure anticipée en RG2 (`stone_and_glass_partition_the_snapped_frame`, 10 cas) | 0 en RG2 [M] ; 0 en R3 sur 30 cas, aires relues dans le SVG [M] | aucun | — |
| RG1 | Flèche ≤ C5 sur tout arc ; N(cadre) % n == 0 | test, cas négatif vu rouge | vert ; C5/2 : 80 / 84 rouges ; N % n == 0 sur 20 cas [M] | aucun | — |
| RG1 | Sommets des calques `double` à n = 12 : 552 / 516 | `vertex_count_of_the_wheel_at_n12` | 552 / 516 [M] | 0 | — |
| RG1 | Seconde condition de C2 impliquée par la première (contrat, première rédaction de la correction M4) | balayage `feas.py` (oeil, membre au pas de 0,001, n de 3 à 48) | fausse : en défaut pour un grand œil (dès ≈ 0,237 à n = 12) [E] | — | 1 : affirmation non vérifiée, corrigée avant livraison |
| RG1 | Suites gothique, temple, colonne et grammaire inchangées | `TU` filtré, avant / après | 627 → 634 (+7 nouveaux), 427 → 427, mêmes listes [M] | aucun | — |
| RG1 (revue de code) | Les 7 tests de RG1 détectent une erreur de position des flancs | mutation `k = memberWidth / 2.0` | non : 7 / 7 verts sous mutation (constat m1) ; nouveau test, 56 contrôles rouges sous mutation [M] ; après correction, 635 et 427 verts [M] | — | 2 : instrument incapable d'échouer sur ce point |
| RG2 | 0 ligne de `shape_grammar_core*` modifiée | `git diff --stat` | 0 [M] | aucun | — |
| RG2 | Références du temple et de la colonne vertes sans modification | `TU` filtré | 427 → 427, même liste ; 635 → 647 (+12 nouveaux) [M] | aucun | — |
| RG2 | n + 1 trous sur 20 cas | test ; mutation « œil perdu » vue rouge | 20 / 20, 1 enveloppe, sans défaut [M] | aucun | — |
| RG2 | (b1) < 1e-6 × aire du disque sur le calque `double` ; (b2) ≤ P × 1/128 | test ; mutation de 0,5° vue rouge | (b1) 0 ; (b2) ≤ 0,371 × P / 128 [M] | sous les seuils | — |
| RG2 | Sommets 2D à n = 12 dans [200 ; 1 500] pour C5 ∈ [5e-5 ; 1e-3] × Ø ; 552 (plein cintre), 516 (brisée) pour C5 = 2e-4 × Ø (contrat §8.3) | compte `sommets.calques` | 552 / 516 [M] | 0 | — |
| RG2 | Surcoût grammaire < 0,1 ms par dérivation (colonne : ≈ 35 µs) | banc `DISABLED_time_the_wheel_derivation`, 400 × 3 | dérivation ≈ 0,7 ms ; surcoût +25, −25, +82 µs [M] | non résolu sous ≈ 0,1 ms | 2 : instrument trop bruité pour la valeur prédite |
| RG2 | Issue de la garde à `membre = 0` non prédite (contrat, H-3) | test (c2) | plein cintre : `Insufficient`, région invalide ; brisée : `Applied`, région valide [M] | — | — |
| RG2 | `extrudeToMesh` ne rend que des triangles sur une région à trous (RS-5) | test d'extrusion, 2 têtes | triangles seulement [M] | aucun | — |
| RG2 | Les 12 tests de RG2 détectent leur faute | 10 mutations en 2 constructions | 12 / 12 rouges ; une mutation de (c1) mal écrite d'abord, réécrite [M] | — | 2 : instrument (mutation) incapable d'échouer, corrigé avant conclusion |
| RG2 (revue) | Les tests de RG2 protègent la phase RC-1 | mutation `let phi0 = 90` | non : 12 / 12 verts (MAJ-1) ; nouveau test rouge sous `phi0 = 90` et sous les branches inversées [M] | — | 2 : instrument incapable d'échouer sur ce point |
| RG2 (revue) | La CLI rapporte RF-7 et `MeshNotStrict` comme `DeriveRose` | `cgarchi-cli grammar rose-roue/v2 --param membre=0 --param sortie=maillage` | non : `mesh_not_strict` 0 (MAJ-2) ; après `FinishRoseDerivation`, 1 [M] | — | clôture propre à `DeriveRose`, non partagée avec l'autre hôte |
| RG2 (revue) | (b2) garde la symétrie de la pierre | mutation M5 (0,5°) | rouge à 0,5° ; seuil d'un pas de grille par unité de périmètre, une erreur fine passe [E] (min-1) | — | 2 : instrument de faible pouvoir ; la garde fine est (b1) |
| RG2 (revue) | Chaque rouge des mutations groupées vient de sa mutation | 13 mutations activées une à une (`ROSE_MUT`), un build | 13 / 13 attribuées [M] | aucun | — |
| RG3 | Lobes < 1e-9 × Ø sur le calque `double` | test `trefoil_lobes_…` ; mutations T1 et T2 vues rouges | 2,4e-14 (cercle), 7,7e-14 (tangence) [M] | sous le seuil | — |
| RG3 | Sommets des calques à n = 12, trilobée : 684 (42 par compartiment) ; plein cintre : 552 → 564 par Dt-148 | `layer_vertex_count_at_n12` | 684 ; 564 ; brisée 516 [M] | 0 | — |
| RG3 | Plein cintre changé seulement aux n de nombre de segments impair (+n sommets) ; brisée identique | `DISABLED_dump_layers`, 17 chiffres, 20 cas | n = 6, 8, 12 changés (+6, +8, +12) ; 14 cas identiques [M] | aucun | — |
| RG3 | Région valide dès quelques pas de grille de `membre` (Dt-151) | `DISABLED_scan_member_minimum`, 30 cas par pas | dernier pas en défaut : 4 ; valide de 8 à 64 [M] | — | — |
| RG3 | Mutation « lobes latéraux écartés » (T2) ne rougit que la tangence | 1 mutation, build instrumenté | rougit aussi la symétrie et la phase [M] | — | 1 : effet du dédoublonnage des redents non anticipé ; expliqué par le message lu |
| RG3 (revue) | Les tests de RG3 fixent r/R = 1/2 et l'angle droit des redents | analyse du relecteur (rapport 0,45), non mesurée ; puis mutation 0,45 | avant correction : aucun test ne les visait ; après, rapport 0,45 rouge (redents, angle droit, lobes, flèche) et `static_assert` à la compilation [M] | — | 2 : instrument incapable d'échouer sur ce point |
| RG3 (revue) | Placer les redents explicitement ne change pas les sorties | `DISABLED_dump_layers`, 30 cas | 26 identiques ; 4 cas trilobés à 1 ulp (1,4e-14) près [M] | 1 ulp | arrondi de l'ancien point d'arc (cos 90°, sin 180°) remplacé par la valeur exacte |
| RG4 | `Regenerate` < 50 ms à n = 12 | banc `DISABLED_time_regenerate_at_n12`, 3 × 100 ; pause de 60 ms vue rouge | 1,13 à 1,16 ms [M] | ×0,023 | — |
| RG4 | Part de la grammaire dans `Regenerate` mesurable | `DeriveRose` moins la construction sans grammaire | −0,011 à 0,036 ms [M] | non résolue | 2 : instrument trop bruité (même constat que RG2, Dt-153) |
| RG4 | Covariance à 1e-9 relatif | test, 3 têtes ; mutation `membre` × (1 + 1e-6 × D) vue rouge | 0 [M] | aucun | — |
| RG4 | Bornes `float` dans le domaine de la grammaire | test des 14 bornes ; mutation `kMemberMax = 0.1f` vue rouge | 14 / 14 [M] | aucun | — |
| RG4 | Matrice par paires : maillage strict ou erreur nommée | L18, 18 combinaisons ; mutations 2, 4 et 6 vues rouges | 7 stricts, 11 erreurs nommées, 0 faux [M] | — | — |
| RG4 (revue) | `Regenerate` ne laisse sortir aucune exception (patron de la colonne) | lecture du relecteur ; test d'injection (4 exceptions) | faux avant correction : `logic_error`, `length_error`, `out_of_range`, `bad_alloc` sortaient ; après, nommées, `try` retiré vu rouge [M] | — | 1 : affirmation sur l'existant non vérifiée (patron annoncé, non suivi) |
| RG4 (revue) | Covariance des maillages à 1e-9 relatif | comparaison des sommets à la même échelle | 4,5 à 4,9e-8 [M] | ×50 | 2 : seuil hors de la précision de l'instrument (maillage en `float`) ; seuil `FLT_EPSILON` |
| RG4 (revue) | Le maker expose l'erreur de la rose | lecture du relecteur, `maker/wasm_api.cpp:302-327` | non : `shapeError` et `shapeWarnings` ne visaient que les classiques ; corrigé, compilé en natif (`/Zs`) [M], WASM non construit | — | 1 : consommateur non relu au lot |
| RG4 | Seuls les tests listés par la consigne figent le compte du catalogue | `TU` après l'entrée | un 4ᵉ fichier, `tu_cggraph_nodes.cpp` (catalogue des nœuds) [M] | 1 fichier | 1 : affirmation sur l'existant non vérifiée |
| R3 | Ps des parties pleines de la rose RG4 dans [1,556 ; 1,980] | `rose roughness`, `default_rose_roughness_is_published` | 1,810 [M] ; vitrées 1,987 dans [1,711 ; 2,019] | dedans | — (lecture RC-11 proposée : une autre rastérisation déplacerait Ps) |
| R3 | Segment d'un pixel : Ps dans [0,95 ; 1,1] quel que soit l'angle | balayage de 0 à 90°, 1 000 px | 0,949 (24°) à 1,031 [M] | −0,001 sous la borne | 3 : critère de l'étude muet sur l'angle ; tranché le 2026-12-19 : (b) porte sur les segments nommés, la dispersion est une propriété de l'estimateur (Dt-163, close) |
| R3 | Le tracé au trait d'un anneau fermé est d'un pixel | segment oblique, aller et retour | 1 535 pixels, Ps 1,171 avant correction ; 1 431, Ps 0,993 après [M] | — | 2 : instrument biaisé (sens du parcours), corrigé avant conclusion |
| MVP | 6,25-8 j-dev restants (≈ 3 jours calendaires, de 2 à 4,5) | journal des lots | livré le 2026-12-19 (R0, RG0 à RG4, R3), lots journalisés les 18 et 19 décembre [M] ; j-dev non mesurés | dans la fourchette calendaire basse | — |

Lignes de R4, reprises du « Journal de prédictions » de `rose_r4_plan.md` (§5), puis celles de R4-0.

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| Étude R4 | Paris ouest est à redessiner pour lever R3 | SH tableau 1 et fig. 6 | Redessin existant, Ps et Pr publiés [V] | — | 6 : excès de pessimisme |
| Étude R4 | C3 : 0,18 et 0,23 sont des largeurs en plan | Fig. 5 | Ce sont des profondeurs, 0,175 et 0,226 m [M] | ≈ +30 à 50 % | 1 : source non vérifiée |
| Étude R4 | Dt-155 se lève en rendant r/R paramétrable | Ajustement de cercles | r/W ≈ 0,34, hors de la famille C1 (> 0,414) [M] | 0,16 | 1 : famille de construction non bornée |
| Étude R4 | R4 exige l'unité récursive | Fig. 4 et 6 | Absente [V] | — | 1 |
| Étude R4 | Fond extérieur en arc ; D₂₄ | `bottom.py`, `band.py` | Décalé de largeur constante 5,1 ; D₁₂ [M] | jusqu'à 2,5 unités | 1 |
| Étude R4 | C4 = 0,1 Ø | Deux relevés | 0,077 à 0,080 Ø [M] | −22 à −27 % | — (convention au registre) |
| Étude R4 | L'instrument R3 reproduit SH sur Paris | Prototype Python | −0,013 et −0,007 [M] | dans ±0,02 | — |
| R4-0 | R4-h : l'instrument C++ reproduit SH à ±0,02 (prototype : −0,013 et −0,007 sur Ps) | harnais `r4h.cpp`, `roughness::Measure`, planches de SH ; seuil inversé vu rouge | pleines Ps 1,7772 / Pr 1,7296 ; vitrées Ps 1,9759 / Pr 1,8577 [M] | −0,0128 / −0,0104 ; −0,0041 / −0,0023 | — ; sur les vitrées, rééchantillonnage différent du prototype (0,0026) |
| R4-0 | QR4-9 : les figures du PDF de SH sont peut-être vectorielles, un ordre de grandeur de précision en plus | PyMuPDF, `pdfprobe.py` | raster : JPEG (fig. 5), CCITT d'un bit (fig. 6, 7) ; +4 % de résolution [M] | — | — (RR4-1 reste ouverte) |
| R4-0 | L'esquisse se charge et chaque règle de zone lie son secteur une fois | chargeur réel, bibliothèque factice, 7 tests ; 3 mutations vues rouges | chargée ; 41 appels (F0), 42 (F1) ; M1 7 / 7, M2 2 / 7, M3 1 / 7 rouges [M] | aucun | — |
| R4-0 | Première idée du lot : `lobe` et `recouvrement` en unité `1` (« sans dimension ») | lecture du noyau [V] `shape_grammar_core.cpp:493-499`, puis test `a_ratio_under_the_count_unit_is_refused` | refus `evaluation` : le noyau arrondit l'unité `1` à l'entier [M] | — | lu avant l'écriture de l'esquisse ; unité `ratio` retenue (RC-12) |
| R4-1 | C1-P restitue la tête extérieure de P (lobe 3,3 ± 0,4, R4-g) | forme close et bissection `d3check.py` [E] ; à mesurer en R4-1 | κ = 0,95 : r = 3,7015, flèche 5,33, R4-g rouge [E] ; κ = 1,06 (D-3 c) : r = 3,61, flèche 7,35, y_n = 88,65 [E] | κ = 1,06 : r + 0,31, flèche + 0,15, y_n − 0,15 | — (prédiction ; D-3 tranchée (c) le 2026-12-19) |
| R4-1 | Géométrie construite de C1-P à (0,35 ; 1,06) : extérieure r 3,608, flèche 7,353, y_n 88,647 ; intérieure r 3,749, flèche 7,81, y_n 45,19 (forme close, `d3check.py`) | `jamb_trefoil_heads_of_paris_west_match_the_predicted_values`, cercles émis | 3,608120 ; 7,353266 ; 88,646734 ; 3,748626 ; 7,812389 ; 45,187611 [M] | sous l'arrondi de la prédiction ; égal à 6 décimales à la forme close | — |
| R4-1 | Redent d'angle nul (κ = 1) : tenue sous R4-a incertaine [H] (Dt-177) | pierre d'une couronne d'essai, n = 12 et 24, `ValidateContours` | valide, une enveloppe, n trous, garde non requise ; idem à 0,95, 1,06, 1,5 [M] | — | — (couronne seulement : Dt-179) |
| R4-1 | Les tests de R4-1 détectent leur faute | 10 mutations une à une, `cmp` et `sha256sum -c` | 10 / 10 rouges [M] ; E1 (point de tangence hors du flanc) vu par R4-e seul | — | — |
| R4-1 | Effort 1 à 1,5 j-dev [E] | horodatages du scratchpad | une session d'agent d'≈ 30 min d'horloge [M] ; j-dev humains non mesurés | non comparable (unités différentes) | 3 : instrument de l'effort non défini (j-dev d'un humain contre horloge d'agent) |
| R4-2 | 1 500 à 3 000 sommets ; 3 à 10 ms | `layer_vertex_count_of_the_defaults` (renommé `layer_vertex_count_of_the_arc_bottom`, §1.28) ; `DISABLED_time_the_zones_derivation` (médiane de 100, MSVC Release ; F0 demandé depuis §1.28) ; pause de 60 ms vue rouge | 1 608 sommets ; médiane 3,06 ms (2,74 à 6,10) [M] | dedans | — |
| R4-2 | F0 valide à P (arcature réduite à 1,17 unité au coin de la colonnette extérieure sur l'axe [E], `d3check.py`) | R4-a ; distance entre champs de niveau 1 et 2 | pierre valide, 37 trous ; arcature 1,1769 [M] | +0,005 | — (tessellation, sous la flèche C5) |
| R4-2 | `Clipper2Lib::PointInPolygon` sert d'instrument d'appartenance pour R4-c (patron de `containingRings`, RG2) | premier jet de R4-c | faux : produit vectoriel converti en entiers, points de colonnette rendus « sur le bord » [M] | — | 2 : instrument biaisé (Dt-182), remplacé avant conclusion |
| R4-2 | Effort 0,5 à 1 j-dev [E] (réestimation de R4-1) | horodatages du scratchpad | une session d'agent d'≈ 30 min d'horloge [M] ; j-dev humains non mesurés | non comparable | 3 : instrument de l'effort non défini (comme R4-1) |
| R4-3 | Ps(pleines, cadrage de SH) dans [1,79 ; 1,91] [E] | R4-i, `roughness_at_the_sh_framing_is_published` (cadrage C11 émulé : disque de 100/0,884 moins le verre) | Ps 1,9392, Pr 1,7142 ; verre 1,9585 / 1,8908 [M] | + 0,029 au-dessus de la borne ; + 0,093 sur 1,846 | à établir [H] : écoinçons aveugles (F0), œil sans redents, tête intérieure, cadrage du verre (Dt-186, Dt-187) ; non corrigé par réglage |
| R4-3 | R4-g : lobe de tête extérieur dérivé 3,608 (3,3 ± 0,4), clés à 53 et 96 ± 1 | `derived_heads_match_the_survey`, champs dérivés (cercle circonscrit puis Kåsa) ; mutations F1 et G1 vues rouges | 3,608120 ; clés 53,000000 et 96,000000 ; tête intérieure 3,748626 [M] | 0 sur la prédiction ; + 0,31 sur le relevé (dans le seuil) ; intérieure + 1,05 | — (intérieure : D-4, Dt-167) |
| R4-3 | R4-h en test retrouve le harnais de R4-0 (1,7772 / 1,7296 ; 1,9759 / 1,8577) | `instrument_reproduces_sh_table_1_on_paris`, `CGARCHI_SH_PLATES_DIR` ; mutations H1 et H2 vues rouges | mêmes comptes s5..s8 à l'unité, mêmes Ps et Pr [M] | 0 | — |
| R4-3 (revue) | L'écart de R4-i vient des causes [H] du §1.22 (F0, œil, tête intérieure, cadrage du verre) | profils radiaux des fig. 6 et 7 de SH (`band.py`, `fig6scan.py`) ; émulation Python du cadrage (`emu.py`), bande vitrée creusée, rapport 0,884 varié | pourtour de SH : filet de pierre 96,0-97,0 puis blanc (fig. 6) ou verre (fig. 7) jusqu'au vide ; bande vitrée 97-99,5 : Ps(pierre) 1,9446 → 1,8779 ; 0,874 et 0,894 : 1,9446 et 1,9447 [M] | cause dominante absente de la liste | 1 : sources divergentes au pourtour (VLD contre SH), non confrontées au lot (contrat §9 notait « SH ≈ 3 ») |
| R4-3 (revue) | R4-i garde l'émulation du cadrage (« I1 et I2 vues ») | mutation I3 : anneau maçonné de rayon 108 au lieu de 113,12 | non avant la revue : tout vert ; après, comptes de la pierre figés, 4 rouges [M] | — | 2 : instrument incapable d'échouer sur ce point (s5 seul, contre le disque canonique) |
| R4-3 (revue) | La fenêtre ±100 du verre n'est pas mesurée (Dt-187) | relecture du §1.22 | elle l'est : cadrage de RC-11, verre 1,9062 [M] | — | 1 : affirmation non vérifiée sur une valeur publiée dans le même lot |
| R4-3 (revue) | Le contrôle « `--preset -` : code 2 » voit la perte du refus de `-` | mutation L4 (refus retiré) | non : `-` lu sur une entrée vide est refusé par le chargeur, code 2 aussi ; motif exigé, L4 rouge [M] | — | 2 : instrument incapable d'échouer (code de sortie partagé par deux refus) |
| R4-3 | Effort 0,75 à 1 j-dev [E] | horodatages du scratchpad | une session d'agent d'≈ 27 min d'horloge [M] ; j-dev humains non mesurés | non comparable | 3 : instrument de l'effort non défini (comme R4-1, R4-2) |
| R4 | 3 à 4,5 j-dev (6,5 avec R4-4) | Journal | — | — | — |
| R4-1 (revue) | RF-12 suffit à un anneau C1-P simple dans le cercle de la clé | balayage du relecteur ; puis RF-17, RF-18 et balayage de la géométrie (n = 3 à 48, 20 κ, 26 ρ, 2 clés, 9 fonds) | faux : lobe latéral à 106,71 pour une clé de 96, deux anneaux non simples [M] ; après correction, 274 324 anneaux admis, 0 défaut [M] | — | 1 : affirmation non vérifiée (les deux conditions de RF-12 sont nécessaires, pas suffisantes) |
| R4-1 (revue) | Raccord C13 sain pour tout κ > 1 (« κ = 1 relève de la branche sécante ») | balayage, κ = 1 + 2,2e-16 | arête de 1,8e-15, anneau non simple [M] ; seuil sur la longueur des segments (1e-9 Ø, proposé) : 56 anneaux non simples [M] ; seuil sur le jeu (1e-12 Ø) : 0 [M] | — | 2 : instrument (les 55 cas de R4-d) incapable d'échouer près de κ = 1 |
| R4-1 (revue) | R4-d voit un point de tangence hors du flanc (mutation E1) | mutation E1 | non avant la revue ; après, R4-d rouge (sommet T± sur la droite du flanc à 1e-9 Ø) [M] | — | 2 : instrument incapable d'échouer sur ce point |
| R4-1 (RR4-3) | Réestimation du reste [E] : R4-2 0,5 à 1 j (RF-11, RF-12 et la chute faits en R4-1) ; R4-3 0,75 à 1 j (inchangé) ; R4-4 1 à 2 j (inchangé : le raccord C13 donne des segments aux redents, dont le décalage F1 se coupe droite contre droite, mais le décalage coupé par les flancs n'est pas prototypé) ; total 2,25 à 4 j | journal des lots | — | — | — |
| R4-4 | R4-g, fond extérieur F1 du préréglage : rayon de 53,45 (coin du flanc intérieur) à 58,01 (coin de la colonnette commune), trim des lobes décalés à 54,53 ; relevé 52,3 à 56,2 ± 1 : minimum dedans, **maximum dehors de 0,81** [E] (forme close, `…\scratchpad\r44\predict.py`, écrite avant le code) | `offset_bottom_of_the_preset_is_published` | 53,447896 à 58,012122 [M] ; maximum dehors de 0,81, comme prédit | < 1e-6 sur les deux bornes | — (prédiction tenue ; l'écart au relevé est publié, Dt-194) |
| R4-4 | Les écoinçons ajourés sont « bien au-dessus de la grille » (plan §4, R4-a : 3 à 5 unités [E]) | balayage de Dt-184, 405 cas | faux hors du préréglage : 3 cas à 0,0107 unité de haut, trous effacés par l'accrochage [M] ; préréglage à 3,34 | jusqu'à 3 unités | 2 : prédiction faite au seul point P ; la chute sous la grille (C17) est ajoutée |
| R4-4 | R4-i republié sous F1 et écoinçons ajourés : Ps(pierre) dans [1,90 ; 1,96], encore au-dessus de [1,79 ; 1,91] (pourtour VLD, QR4-10 (a)) ; Ps(verre) dans [1,93 ; 1,98] [E] (sensibilité : les 24 écoinçons et le fond décalé déplacent quelques dizaines d'unités² au bord, contre l'anneau de 4 unités qui porte l'écart, §1.23 ; confiance faible) | `roughness_at_the_sh_framing_is_published` | pierre Ps 1,9262, Pr 1,7208 ; verre Ps 1,9330, Pr 1,8709 [M] | dedans ; verre à 0,003 de la borne basse | — (prédiction tenue ; confiance faible annoncée : le verre est passé près de la borne) |
| R4-4 | Sommets des calques du préréglage : ≈ 2 160 = cadre 120 + œil 48 + 12 × 42 + 24 × 45 (paire : tête 35, fond 10 dont deux coins) + 24 × 17 (écoinçons) [E] (`predict.py`, fond à la flèche C5) ; temps : 3 à 6 ms, seuil 50 ms [E] (1,7 fois les champs de F0, un booléen) | `layer_vertex_count_of_the_offset_preset`, `DISABLED_time_the_zones_derivation` | 2 160 sommets ; médiane 4,14 ms [M] (F0 : 2,80 ms, même session). *Amendement du 2026-12-19 (revue de R4-4, §1.26) : le temps F1 vient de `DISABLED_time_the_offset_preset_derivation`, banc du préréglage écrit pendant le lot ; `DISABLED_time_the_zones_derivation`, l'instrument prédit, dérive les défauts, F0 (2,80 ms).* | 0 sommet ; temps dans la bande | — |
| R4-4 | Effort 1 à 2 j-dev [E] (plan §5) ; en horloge d'agent, 1,5 à 3 h [E] (analogie avec R4-1 à R4-3, ×3 à ×6 pour la géométrie nouvelle) | horodatages du scratchpad | une session d'agent d'≈ 45 min d'horloge [M] (relevé d'état avant à 22 h 09, après à 22 h 54) ; j-dev humains non mesurés | sous la bande d'horloge prédite (1,5 à 3 h) ; j-dev non comparable | 3 : instrument de l'effort non défini (comme R4-1 à R4-3) |
| R4-4 (revue) | Le balayage de Dt-184 (405 cas sans pierre invalide) couvre le domaine admis de `rose.ecoincon` | bissection du relecteur sur `colonnette` (`edge.py`) | faux : V à moins de `kOffsetTolerance` sous le cercle, côté vide, `side.back ()` indéfini, `cgarchi-cli` en 0xC0000005 [M] ; après correction, chute nommée, code 0 | — | 2 : instrument (grille de 405 cas) incapable d'atteindre une frontière de mesure nulle |
| R4-4 (revue) | L'échec exigé de Rot_{n_ext} voit une F1 redevenue D_{n_ext} | mutation N1 | non : Xor pris sur U, zone intérieure comprise, en échec sous F0 comme sous F1 ; sur le niveau 2, F1 433, F0 0, N1 rouge [M] | — | 2 : instrument incapable d'échouer sur ce point |
| R4-4 (revue) | R4-e et le balayage protègent le décalage des segments C13 | mutation S1 | non : tout vert ; 9 cas du balayage seulement changent de statut ; test épinglé et comptes figés, S1 rouge [M] | — | 2 : instrument incapable d'échouer sur ce point |

---

## 3. Registre des conventions

Toute valeur ou construction que les sources (VLD, CBB, SH, Havemann) ne fixent pas est consignée
ici au moment où elle est prise, avec une entrée de dette (§4). Les conventions C1 à C5 viennent de
l'étude (§7) : elles sont **identifiées, non arrêtées** ; chacune est arrêtée par le lot qui la
consomme. Les conventions RC-1 à RC-8 viennent de `rose_grammar_plan.md` (§7) et du contrat de RG0
(`rose_grammar_contract.md`). C1-P, C4-P, C8 à C13, RC-12 à RC-14 viennent du lot R4-0
(`rose_r4_plan.md`, `rose_zones_contract.md`) ; RC-15 et RC-16, du lot R4-2 ; C14, RC-17 et RC-18, du
lot R4-3 ; C15, de sa revue ; C16, C17 et RC-19, du lot R4-4.

| # | Convention | Valeur | Source / raison | Statut | Lot | Dette |
|---|---|---|---|---|---|---|
| C1 | Géométrie des lobes « régulier / semi-circulaire / segmentaire / outrepassé » (CBB p. 368) | **Tête trilobée de RG3** : trois lobes de rayon r = R/2 inscrits dans le cercle de tête du plein cintre (c₁ = (0, ys), R = h(ys)), centrés aux milieux des rayons allant aux deux naissances et à la clé, chacun tangent intérieurement au cercle de tête ; redents aux intersections, à angle droit, en c₁ + (±R/2, R/2) ; lobe de tête demi-cercle exact (type « semi-circulaire »), lobes latéraux en quarts de cercle. Le rapport est figé par `static_assert (kTrefoilLobeRatio == 0.5)` : la construction (redents, plages d'angle) le suppose. Chute : lobe de rayon < `membre` / 2 → plein cintre et `FeatureDropped` (`tete`). Les types segmentaire et outrepassé restent proposés (180° semi-circulaire, < 180° segmentaire, > 180° outrepassé) | CBB nomme les types sans les coter ; VLD fig. 4 montre des têtes trilobées non cotées. **Aucune source** pour r/R = 1/2 ni pour le seuil de chute | **arrêtée en RG3 pour la tête trilobée** : lobes sur leur cercle à 2,4e-14, tangence à 7,7e-14 ; chute vue sur n = 12, membre 0,1 ; redents à c₁ + (±R/2, R/2) à 1e-12 × Ø et lobes à angle droit, rapport 0,45 vu rouge (revue) **[M]** ; types segmentaire et outrepassé : proposés ; **r/R = 1/2 et seuil `membre` / 2 à confronter au relevé de la rose ouest de Paris en R4 (décision de l'utilisateur, 2026-12-19)** ; **R4-0 : non confirmée par Paris ouest** : r/W ≈ 0,34 (0,30 à 0,37, 5 têtes) **[M]**, hors de la famille C1, qui n'existe que pour r/R > √2 − 1 ≈ 0,414 ; C1 reste la tête `trilobee` de `rose-roue/v2`, inchangée ; Paris prend C1-P (QR4-2) ; le seuil `membre` / 2 n'est pas déclenché à Paris (3,3 contre 1,35) et reste une convention | RG3 / R4 | Dt-135, Dt-155 (close en R4-0), Dt-156 |
| C2 | Forme d'un compartiment radial | Proposé en RG0 (`rose_grammar_contract.md` §2.2). Repère local d'axe +Y ; flancs parallèles aux rayons à ±180°/n, décalés vers l'intérieur de `membre / 2` ; fond : arc du cercle `rayon_interieur` ; tête plein cintre (demi-cercle sur la corde de naissance) ou brisée équilatérale (`buildArch`, excès 1), clé à `rayon_exterieur` ; naissance en forme close | VLD fig. 4 montre des têtes trilobées, non cotées ; forme générique du plan d'étude | **arrêtée (RG1)** : `cgarchi::rose::compartment` ; anneau simple et direct, symétrique par réflexion d'axe à ≤ 1e-12 × Ø, clé à `rayon_exterieur`, pour n ∈ {3, 6, 8, 12, 16, 24, 39} et les deux têtes ; deux secteurs voisins séparés de `membre` exactement, à 1e-12 × Ø, cas négatif vu rouge (revue de code de RG1, m1) ; domaine faisable du contrat §2.1 retrouvé aux bornes (n = 5 / 6, 22 / 23, 39 / 40) **[M]** (`TEST_cgarchi_gothic_rose`) | RG1 | Dt-136 |
| C3 | Largeurs de membres par niveau | **Corrigée en R4-0.** La première lecture prenait 0,23 m (arcatures) et 0,18 m (colonnettes, « y compris le renfort ») de VLD pour des largeurs en plan (0,024 et 0,019 Ø). Ce sont des **profondeurs**, perpendiculaires au mur : sections de VLD fig. 5, D = 0,226 m, B = 0,135 m (0,175 avec le renfort), œil A = 0,34 m **[M]** (`f5.py`, `f5b.py`), concordantes avec le texte **[V]**. Elles relèvent de R7. Les largeurs en plan viennent de VLD fig. 4 : C8. `rose-roue/v2` garde `membre` = 0,019, sans source, comme valeur de travail | VLD texte et fig. 5 (profondeurs) ; fig. 4 (plan) | **corrigée (R4-0)** : profondeurs → R7 ; largeurs en plan → C8 | RG1 / R4 / R7 | Dt-137 (requalifiée), Dt-146 (confirmée) |
| C4 | Rayon de l'œil | Proposé en RG0 : **0,1 × Ø** (diamètre de l'œil = Ø / 5), valeur de travail sans source, défaut de `oeil` dans `rose-roue/v2`. À remplacer en RG1 par le relevé de VLD fig. 4, avec son incertitude (≈ 1 % de Ø, réserve R5 de l'étude) | Non coté par VLD pour Paris ouest ; relevé en R4-0 : 0,077 à 0,080 Ø (C4-P). 0,1 Ø correspond au bord **extérieur** de l'anneau d'œil de Paris (20,4 unités) | arrêtée comme valeur de travail (validée par l'utilisateur, 2026-12-18) ; **R4-0 (QR4-3)** : 0,1 reste le défaut de `rose-roue/v2`, convention typologique sans source ; Paris prend C4-P | RG1 / R4 | Dt-138 (close pour Paris) |
| C5 | Tolérance de flèche de la tessellation | Proposé en RG0 : **f = 2e-4 × Ø**, soit 0,04 unité canonique (≈ 5 pas de grille de 1/128 ; 1,9 mm à Ø 9,60 m). Au-dessous d'un pas de grille (3,9e-5 × Ø), l'accrochage domine l'écart à l'arc ; 1e-3 × Ø (9,6 mm à Ø 9,60 m) est visible au rendu **[H]**. Prédiction : 552 (plein cintre), 516 (brisée) sommets des calques `double` à n = 12 **[E]** | Aucune source : choix numérique | **arrêtée (RG1)** à f = 2e-4 × Ø : flèche ≤ C5 sur chaque arc émis ; compte mesuré à n = 12 : cadre 120, œil 60, compartiment 31 / 28, total **552 (plein cintre), 516 (brisée)** **[M]** (`vertex_count_of_the_wheel_at_n12`), égal à la prédiction ; en RG3, tout arc de tête qui passe par la clé a un nombre pair de segments : plein cintre 552 → 564 à n = 12 (+n à n = 6, 8, 12) **[M]**, **sommets ajoutés acceptés par l'utilisateur (2026-12-19)** | RG1, RG3 | Dt-139, Dt-148 (close) |
| C6 | Espace de noms des primitives internes de la fenêtre gothique | `cgarchi::gothic::detail`, en-tête `architecture_gothic_detail.h`, définitions dans `architecture_gothic.cpp` | Forme `<module>::detail` des voisins (`cgarchi::classical::detail`, `cgarchi::microarch::detail`) ; la fenêtre gothique, sans espace de module, prend `gothic`. Définitions laissées dans leur unité d'origine : contexte de compilation inchangé | arrêtée | R0 | — (organisation du code, pas de fidélité) |
| C7 | Espace de noms et fichiers de la géométrie de la rose | `cgarchi::rose`, `src/cgarchi/gothic_rose.{h,cpp}` ; repère canonique, constantes `kCanonicalDiameter`, `kSagitta` ; noms en minuscule initiale, comme `architecture_gothic_2d.h` | Nom de la bibliothèque de grammaire `rose` (contrat) ; module public, testé sans grammaire (plan §3, I2) | arrêtée | RG1 | — (organisation du code, pas de fidélité) |
| C1-P | Tête trilobée de Paris, `trilobee_piedroits` (QR4-2) | Lobes latéraux tangents aux flancs, centres sur la corde de naissance ; lobe de tête à la clé ; trois lobes de même rayon r = ρ W (W : demi-largeur à la naissance) ; \|c₀ − c±\| = 2κr : lobes voisins sécants (κ < 1), tangents (κ = 1) ou séparés d'un jeu 2 (κ − 1) r franchi par un raccord (κ > 1, C13). **ρ = 0,35, κ = 1,06.** Domaine : κ > 0 (paramètre : 0..1,5, RC-14) ; ρ (2κ + 1/cos α) > 1 (lobe de tête au-dessus des lobes latéraux ; `require` de la grammaire : ρ > 1/(1 + 2κ), suffisant pour tout κ) ; ρ < cos α / (1 + cos α) (lobes latéraux disjoints, indépendant de κ) ; à n = 3, domaine vide pour κ ≤ 1 (`require` sur `n_int`). Ces deux conditions sont nécessaires, pas suffisantes : la géométrie refuse aussi un lobe latéral hors du cercle de la clé (RF-17) et un contour de tête sous le rayon intérieur (RF-18), **D-17 validée par l'utilisateur le 2026-12-19** (journal §1.18, §1.20). Chute à r < `membre` / 2, comme C1. Forme close : `rose_zones_contract.md` §4.2 | ρ **relevé** : r/W ≈ 0,34 (0,30 à 0,37) sur VLD fig. 4 **[M]**, W mesuré à l'extrémité des lobes latéraux ; 0,35 retenu. κ **relevé** : d/2r ≈ 1,04 à 1,08, lobes non sécants **[M]** ; 1,06 = milieu de la plage | **D-3 tranchée par l'utilisateur le 2026-12-19 : issue (c)**, κ = 1,06, ρ = 0,35 ; **géométrie construite en R4-1** (`rose::jambTrefoilCompartment`), R4-d vert **[M]** (journal §1.17) : tête extérieure de P r = 3,608120, flèche 7,353266, y_n = 88,646734 ; tête intérieure r = 3,748626, flèche 7,812389, y_n = 45,187611, écart à la prédiction sous 1e-6. Prédiction pour la tête extérieure de P : r = 3,61, flèche 7,35, y_n = 88,65, contre 3,3, 7,2 et ≈ 88,8 relevés **[E]** (`d3check.py`), R4-g vert prédit. Écartées : (a) κ = 0,95, R4-g rouge (r = 3,7015 > 3,70) ; (b) ρ mesuré comme le relevé, non chiffrée. Tête intérieure sous (c) : r = 3,75 contre 2,7, écart [E] consigné, non corrigé (D-4, Dt-167) | R4-1 | Dt-168, Dt-169, Dt-177 |
| C4-P | Rayon du verre de l'œil de Paris ouest | **0,078 Ø** (15,6 unités), valeur de `oeil` du préréglage `paris-ouest` | Relevé : VLD fig. 4, 15,35 ; SH fig. 6, 16,0 **[M]** ; moyenne, ±0,003 Ø | **proposée (R4-0)** ; Dt-138 close pour Paris ; préréglage `paris-ouest` (R4-3) : verre de l'œil dérivé à 15,600000000 unités **[M]** (`derived_eye_and_widths_are_the_surveyed_ones`) | R4-3 | — |
| C8 | Quatre largeurs en plan (QR4-5) | Colonnette **0,0135 Ø** (2,7 unités) ; anneau d'œil **0,024 Ø** (4,8) ; arcature **0,0255 Ø** (5,1, normale à la tête) ; bord à la clé **0,02 Ø** (4). Paramètres `colonnette`, `anneau_oeil`, `arcature`, `bord` de `rose-zones/v2` | VLD fig. 4 **[M]** (`colw.py`, `band.py`, `prof.py`) ; texte de VLD pour la colonnette (0,14 m = 2,9 unités), la figure donnant 10 à 15 % de moins à cause des bords de trait. Quatre largeurs distinctes : confirme Dt-146 | **proposée (R4-0)**, défaut validé par l'utilisateur (QR4-5, 2026-12-19) ; préréglage `paris-ouest` (R4-3), sur les champs dérivés : colonnettes 2,700000000 entre champs voisins des deux zones, anneau d'œil 4,800000000, bord 4,000000000 **[M]** ; l'arcature (5,1) n'existe que sous F1 (R4-4) | R4-2, R4-3 | Dt-146 (close en R4-3) |
| C9 | Armature de fer | **Exclue de la pierre** : cercles à r ≈ 35 et 71, quadrilobe en trait fin dans le compartiment de 0 à 15° | Les deux sources les montrent **[M]** ; leur lecture comme fer est une hypothèse **[H]** (RR4-4). Exclues, elles relèvent Ps(pleines) de SH de 1,777 à 1,846 au prototype **[M]** | **arrêtée (QR4-1, défaut validé le 2026-12-19)** | R4-0 | Dt-171 |
| C10 | Écoinçons extérieurs | **Ajourés** : un vide au-dessus de chaque chapiteau extérieur (n_ext vides), rôle `ecoincon`, niveau 3 ; `ecoincons = ajoures` à partir de R4-4 | Une seule source : SH fig. 6 montre du verre au-dessus de chaque chapiteau **[M]** (`shprof7.py`) ; le trait de VLD ne tranche pas | **arrêtée (QR4-1, défaut validé le 2026-12-19)** ; construction en R4-4 | R4-4 | Dt-170, Dt-172 |
| C11 | Cadrage de SH pour la rugosité | SH dessine le pourtour maçonné : le vide est à 0,884 du rayon dessiné **[M]** (`shprof.py`). Le critère R4-i compare le préréglage à SH **au cadrage de SH émulé**, et non au cadrage de RC-11 ; R4-h mesure les bitmaps de SH à leur propre cadrage (boîte serrée des pixels < 128, 1 024 px) | Changer de cadrage déplace Ps d'environ 0,1 **[M]** (prototype) : comparer à 1,79 au cadrage de RC-11 serait un critère impossible par construction | **proposée (R4-0)** ; **émulée en R4-3** (`MeasureRoseRoughnessShFraming`, `kShVoidToDrawnRadius` = 0,884 ; D-21 validée par l'utilisateur le 2026-12-19) : pierre = disque de 100/0,884 = 113,12 moins le verre, fenêtre carrée de ±113,12 ; verre = boîte serrée de ses sommets ; 1 024 px de large, règle de RC-11. Préréglage : Ps(pierre) 1,9392, Ps(verre) 1,9585 **[M]** (R4-i, journal §1.22). La boîte serrée des vitrées de SH est celle du vide (rayon de l'œil rapporté à la demi-boîte : 0,0826 sur la fig. 6, 0,0931 sur la fig. 7, rapport 1,127 contre 1/0,884 = 1,131, `eye.py` **[M]**) ; sous F0, celle du préréglage est plus serrée (±95,18) | R4-3 | Dt-176 (close), Dt-186, Dt-187 |
| C12 | Fond extérieur en arc (F0) | Compartiment C2 extérieur de fond `fond_exterieur` = **0,27 Ø** (54 unités), symétrique D_{n_ext} ; remplacé par le décalage F1 en R4-4 | Relevé : le fond est une courbe de 52,3 à 56,2, décalée de la tête intérieure **[M]** ; l'arc unique est une convention, écart ≤ 2,5 unités ; à P, l'arcature tombe à **1,17** unité au coin de la colonnette extérieure posée sur l'axe (≈ 150 pas de grille) **[E]** (`d3check.py`, balayage de l'arc, κ = 1,06 et 0,95) | **proposée (R4-0)** ; point d'acceptation intermédiaire (QR4-4) ; **dérivée en R4-2** : arcature de **1,1769** unité mesurée sur les champs dérivés aux défauts (prédiction 1,172 [E]), pierre valide, 37 trous **[M]** (journal §1.19) | R4-2, R4-3 ; **F1 en R4-4** : le préréglage passe à `fond = decale` ; défauts de la grammaire en F1 depuis D-27, option (b), validée par l'utilisateur le 2026-12-20 (§1.27) : F0 sur demande (`fond = arc`, `ecoincons = aveugles`) | Dt-173 |
| C13 | Raccord entre deux lobes voisins non sécants de C1-P (κ > 1) | **Tangentes menées du milieu M des centres.** M milieu de [c±, c₀] ; chaque lobe s'arrête à son point de contact avec la tangente menée de M du côté extérieur (angle arccos(1/κ) de c± → c₀ autour de son centre) et se raccorde à M par ce segment, de longueur r √(κ² − 1) (1,27 unité à l'extérieur de P) ; redent pointu en M, d'angle 180° − 2 arcsin(1/κ) (38,7° à P). κ ≤ 1 : redent à l'intersection extérieure des lobes, angle 180° − 2 arcsin κ ; à κ = 1, point de contact, angle nul, sans segment ; de même pour κ > 1 tant que le jeu 2 (κ − 1) r est sous `kJambJoinMinGap` = 1e-12 Ø (sommet commun M, à moins de 0,5e-12 Ø des deux cercles ; seuil sans source, Dt-181). Écartées : segment le long des centres (redent plat), tangente commune extérieure et congé (aucun redent), point de raccord hors de [c±, c₀] (paramètre sans source, discontinu en κ = 1), tangentes aux points les plus proches (parallèles). Détail : `rose_zones_contract.md` §4.2, étape 6 | Aucune source ne fixe la jonction ; VLD fig. 4 montre des lobes non sécants (d/2r ≈ 1,04 à 1,08) **[M]** sans en coter le raccord. Raisons du choix : seul redent pointu continu en κ = 1 parmi les constructions examinées ; famille symétrique en κ ↔ 1/κ (le redent de 1,06 a l'angle du redent sécant de 0,943) ; contour tangent aux points de contact ; règle et compas, forme close | **proposée (R4-1), D-13 validée par l'utilisateur le 2026-12-19** (journal §1.20), sans source ; construite et vérifiée **[M]** : M à 1e-12 Ø, segments tangents à 1e-9 Ø, angle à 1e-9 rad, sur 33 cas à κ > 1 (22 à κ ≤ 1 pour la branche sécante) ; pierre d'une couronne valide sans garde à κ = 1, 1,06, 1,5 (n = 12, 24) ; mutations K1 (κ forcé ≤ 1) et K2 (redent hors de M) vues rouges | R4-1 | Dt-177 |
| C14 | Chaîne image → `roughness::Bitmap` (dessins publiés, R4-h) | Gris L = (19595 R + 38470 G + 7471 B + 0x8000) >> 16 (formule `L` de PIL) ; recadrage éventuel ; boîte englobante serrée des pixels < 128 ; 1 024 px de large, hauteur round (h × 1 024 / l), arrondie au pair sur un ,5 ; plus proche voisin au **centre exact** du pixel (le pixel x lit floor ((x + 0,5) l / 1 024), borné au dernier) ; noir si < 128. Décodage par `cgimg` (`Img::load_from_memory`, sans dépendre de `CGIMG_WITH_PNG`). Code : `gothic_rose_roughness_image.{h,cpp}` | Reprise du prototype de R4-0 (`shps.py`) et du harnais `r4h.cpp` ; SH fixent la formule et la largeur de 1 024, pas le rééchantillonnage : le plus proche voisin de PIL (virgule fixe) diffère du centre exact de 6 099 pixels sur les vitrées, 0,0026 sur Ps **[M]** (R4-0) | **proposée (R4-3), D-22 validée par l'utilisateur le 2026-12-19** ; R4-h en test retrouve le harnais au compte près **[M]** ; mutations H1 (seuil inversé) et H2 (coin du pixel) vues rouges | R4-3 | Dt-176 (close), Dt-188 |
| C15 | Source du pourtour du vide (bande extérieure, de la clé des têtes extérieures au vide) | **VLD** : pierre pleine de 96 à 100 (`bord` = 0,02, C8) ; décision de l'utilisateur du 2026-12-19 (QR4-10, option (a)) | Les deux sources divergent **[M]** : VLD fig. 4, pierre pleine ; SH fig. 6, filet de pierre de 96,0 à 97,0 à la clé puis blanc jusqu'au vide (97,0-98,9 à la clé, 95,2-100,1 à 0°), fig. 7, verre de 96,9 à 99,0 à la clé et de 95,2 à 100,0 à 0° et 15° (`band.py`, `fig6scan.py`). Aucune ne prévaut. Effet sur R4-i : bande vitrée 97-99,5 dans l'émulation, Ps(pierre) 1,9446 → 1,8779 **[M]** | **proposée (revue de R4-3) ; arrêtée, définitive (QR4-10, option (a), validée par l'utilisateur le 2026-12-19, §1.24)** ; aucun paramètre du préréglage changé ; l'écart de R4-i reste publié, sans réglage (Dt-186) | R4-3 (revue) | Dt-186, Dt-192 |
| C16 | Décalage F1 de la tête intérieure (`rose::offsetPair`) | Analytique, sur la moitié droite du contour de tête : arcs concentriques (r + `arcature`) ; segments C13 translatés le long de leur normale ; au redent, coupe à l'intersection unique des deux décalages qui l'encadrent, à ≥ `arcature` de la demi-tête (sinon refus) ; **onglet** à la pointe de l'arc brisé ; fond coupé une fois par chaque flanc (celui qui prolonge le flanc intérieur, puis x = `membre`/2) ; membre de la paire = membre intérieur ; RF-15 contre les sommets de la tête extérieure tessellée | Contrat §4.3 (décalage analytique, Clipper2 exclu : F2) ; l'onglet et la règle du redent ne sont dans aucune source | **arrêtée : D-29, validée par l'utilisateur le 2026-12-20 (§1.27)** ; R4-e : 416 sommets à `arcature` ± 8e-15, 6 sommets d'onglet exclus **[M]** (§1.25) | R4-4 | Dt-196, Dt-197 |
| C17 | Écoinçons ajourés (`rose::pairSpandrels`, `rose.ecoincon`) | Têtes extérieures dilatées de `membre` (= `colonnette`, D-8) par le décalage de C16, jointes sur l'axe de la colonnette (V), bornées par le cercle `rayon_exterieur` ; deux vides par paire (sur l'axe, à +360°/n_ext) ; chute (`FeatureDropped`, `ecoincons`) si V est au-delà du cercle ou sur lui (à `kOffsetTolerance` près, §1.26), ou si le vide a moins de **0,04** de haut (diamètre de l'ouverture de la garde de `rose.pierre`) ; configurations dégénérées : refus nommés | Contrat §4.4 ; le seuil vient de la grille de la pierre, pas d'une source : perte des trous mesurée à 0,0107 et 0,0113, survie dès 0,036 **[M]** | **arrêtée : D-28, validée par l'utilisateur le 2026-12-20 (§1.27)** ; préréglage, et défauts depuis D-27 : V à 92,659, 17 sommets, hauteur 3,34 **[M]** | R4-4 | Dt-170, Dt-195 |
| RC-1 | Repère des angles et phase | Degrés, depuis +X, sens direct ; axe vertical de la rose à 90°. `vide_sur_axe` : compartiment 0 centré à φ0 = 90° ; `rayon_sur_axe` : φ0 = 90° + 180°/n. φ0 est calculé par la grammaire (`let phi0`) | VLD p. 44-47 nomme les deux phases, sans repère ; repère choisi | arrêtée (validée par l'utilisateur, 2026-12-18) | RG0 | — (repère, pas de fidélité) |
| RC-2 | Tessellation des cercles de cadre et d'œil | N = plus petit multiple de `compte` ≥ N(C5) = max(3, `angularSegmentCount`(2π, δ(r))), avec δ(r) = 4 asin(√(f / 2r)), angle maximal d'un segment de flèche f, égal à 2 acos(1 − f / r) [V] `cgmath/geometry.cpp:459-469` ; la règle de `angularSegmentCount` (ceil à 1e-9 relatif près) vaut pour tous les arcs, cercles compris ; sommets à `phase + 360 i / N`. Le cercle est invariant par la rotation de 360°/n | Condition de R1 (b2) : un cadre non aligné sur n briserait la symétrie de la région | **arrêtée (RG1)** : N % n == 0 pour n ∈ {6, 8, 12, 16, 24}, cadre et œil ; premier sommet à la phase à 1e-12 rad ; cercle invariant par la rotation de 360°/n à ≤ 1e-12 × Ø **[M]** | RG1 | — |
| RC-3 | Règle d'arrondi du puits région (réponse à F-5, `temple_grammar_plan.md:320`) | Calques `cadre` et `champs` en `double`, canoniques (Ø 200), jamais accrochés ; un **seul** accrochage, à la grille de 1/128, dans `rose.pierre` (`pierre`, puis `verre` = cadre − pierre sur la même grille) ; mise à l'échelle `D / 200` en `double` après l'accrochage, par le consommateur ; `float` une seule fois, à l'entrée de l'extrusion (`Polygon2`). Détail : `rose_grammar_contract.md` §5 | Covariance de R2 (c) par construction ; précision de la région fixée par la grille, pas par le diamètre | arrêtée (validée par l'utilisateur, 2026-12-18) | RG0 | — |
| RC-4 | Secteur et groupe D_n | Compartiment construit **une fois** (`rose.compartiment` → objet `rose.secteur`), dans un repère local d'axe +Y, symétrique par rapport à cet axe ; posé n fois par `rose.pose`. D_n résulte de la symétrie du secteur ; aucun opérateur de groupe | Le noyau n'a ni rotation ni groupe (plan §1.1) ; base horizontale de `ArchGeom` [V] `architecture_gothic_2d.h:61` | arrêtée (validée par l'utilisateur, 2026-12-18) | RG0 | — |
| RC-5 | Angle polaire | Transmis en `deg`, calculé par la grammaire (`phi0 + 360 * k / n`). La bibliothèque tourne de ψ = θ − 90°, réduit modulo 360 par `std::fmod`, converti par π / 180 en `double` | QR-7 ; patron de la piste B de la tholos | arrêtée (QR-7, contrat RG0) | RG0 | — |
| RC-6 | Traduction des erreurs par `DeriveRose` | `parametre-inconnu`, `parametre-type`, `parametre-domaine`, `contrainte` → `GothicBuildError::InvalidParameter`, `parameter` = sujet ; autres catégories → `ConstructionFailed`, motif `what()` ; `rose.pierre` absent → `ConstructionFailed` « rose.pierre absent » ; `std::logic_error` non traduite | QR-2 ; critère R1 (c) au point d'entrée C++ | arrêtée (QR-2), réalisée en RG2 | RG2 | Dt-140 |
| RC-7 | Déclencheurs du relevage vers I1 (sorte `Region` dans le noyau) | Un second client 2D (fenêtre gothique en grammaire, tracé au compas de R8 s'il exige `CurveSet`) ; ou un défaut d'usage des calques constaté dans une grammaire réelle (`rose.pierre` absent ou répété) | Plan §3 ; règle F-6 (pas de construction sans client) | arrêtée (validée par l'utilisateur, 2026-12-18) | RG0 | Dt-143 |
| RC-8 | Unités relatives, domaines et orientation de `rose-roue/v2` | `ratio` = fraction de Ø. Domaines : `n` 3..48 (défaut 12), `diametre` 0,01..1 000 m (9,6), `oeil` 0..0,45 (0,1), `membre` **0,001**..0,1 (0,019), `epaisseur` 0,001..10 m (0,3). **Domaine faisable de C2**, plus étroit que le produit des domaines et inexprimable en `require` (pas de `sin`) : sin(180°/n) > membre / (2 (oeil + membre)), et naissance de la tête au-dessus du fond ; pour membre = 0,019 : n ≤ 5 si oeil = 0, n ≤ 22 si oeil = 0,05, n ≤ 39 si oeil = 0,1 [E] ; la seconde condition échoue pour un grand œil (≈ 0,237 à n = 12) [E]. Hors domaine : refus `primitive` de `rose.compartiment` (`rose_grammar_contract.md` §2.1). Plan de la rose XY, +Y vertical ; extrusion de z = 0 à z = `epaisseur` ; mise en façade laissée à l'hôte (RG4) | Aucune source pour les bornes et l'épaisseur ; Ø 9,60 de Paris ouest (VLD) pour le diamètre par défaut ; fraction de Ø, comme C3 et C5 | proposée, arrêtée en RG2 ; refus `primitive` des combinaisons infaisables validé par l'utilisateur (2026-12-18) ; **minimum de `membre` à 0,001 décidé par l'utilisateur (2026-12-18)**, valeur choisie par mesure : 25,6 pas de grille, plus de 5 fois le dernier pas où la région est en défaut (4 pas) **[M]** ; sans source historique | RG2, RG3 | Dt-145, Dt-151 (close) |
| RC-10 | Repère et forme du SVG de la rose | Repère **canonique** (Ø 200, centre à l'origine), `viewBox="-100.1 -100.1 200.2 200.2"` (disque plus une demi-épaisseur du trait des lignes, revue de R3), Y du plan écrit −Y ; `width` et `height` à la même échelle, en mm, quand l'échelle est connue ; un groupe par calque (`verre`, `pierre`, `lignes`), un `<path>` chacun, un sous-chemin `M … Z` par anneau ; pierre et verre en `fill-rule="evenodd"`, lignes au trait de 0,2 unité canonique (Ø / 1 000) ; nombres écrits par `std::to_chars` (forme la plus courte qui se relit à l'identique, indépendante de la locale) | Sommets accrochés relus au bit près, indépendants de D (RC-3) ; taille physique portée par `width` et `height`. Couleurs et épaisseur du trait sans source | **arrêtée (validée par l'utilisateur, 2026-12-19)** : repère canonique Ø 200, taille physique en mm, `viewBox` avec la marge du trait **[M]** (test (c), rendu vu) ; couleurs et épaisseur du trait sans source | R3 | Dt-165 (couleurs, trait) |
| RC-11 | Rastérisation de l'instrument de rugosité (M14) | Image de 1024 × 1024 px sur le disque canonique ; plein : centre du pixel dans la région, règle pair-impair ; trait : cellules traversées par chaque segment (4-connexe), extrémités ordonnées ; boîtes de 32, 16, 8 et 4 px ancrées au coin haut gauche ; dessins : pierre, verre, contours de la pierre | SH fixe la formule, la largeur de 1024 et les grilles, pas la règle d'appartenance, l'épaisseur du trait ni le cadrage. Lecture proposée, **non tranchée** | **arrêtée (validée par l'utilisateur, 2026-12-19)** : disque sur toute l'image de 1024 px, pixel noir si son centre est dans la région (pair-impair), trait de 1 px ; détecteur validé (b) sur les segments nommés **[M]** | R3 | Dt-162 (close), Dt-163 (close) |
| RC-9 | Enveloppe catalogue de la rose (`shape.gothic.rose_window`) | `ParameterizedGothicRose`, 7 paramètres plats (tableau du §1.10) ; Diameter 0,1..600, Count 3..48, Eye ratio 0..0,45, Member width 0,001..0,08, Extrusion 0,01..10 ; Phase → `vide_sur_axe` / `rayon_sur_axe`, Head → `plein_cintre` / `brisee` / `trilobee` ; réels au `max_digits10` du `double` (K-4) ; `sortie = maillage`. **Maillage dans l'unité du diamètre** (mètres pour les défauts), plan XY, +Y vertical, z de 0 à Extrusion. Erreur ou exception de la dérivation → maillage vide et `LastError` ; `MeshNotStrict` → maillage gardé, signalé dans `Warnings` et, au maker, dans le `warning` d'export | Chaque borne, convertie en `double`, est dans le domaine de RC-8 (mesuré) ; plafonds 600 et 0,08 sans source ; unité reprise de la grammaire, alors que la fenêtre gothique est à l'échelle 200 et le temple en millimètres | proposée **[M]** (bornes, matrice L18) | RG4 | Dt-158, Dt-159 |
| RC-12 | Unité d'un rapport sans dimension | `lobe` (ρ = r / W) et `recouvrement` (κ = d / 2r) passent sous l'unité `ratio` ; la clé nomme le dénominateur. Les longueurs restent des fractions de Ø (RC-8) | L'unité `1` est arrondie à l'entier par le noyau [V] `shape_grammar_core.cpp:493-499`, refus `evaluation` mesuré (`a_ratio_under_the_count_unit_is_refused`) ; précédent : `elancement` de la colonne [V] `shape_grammar_column.cpp:447`. Aucun amendement du langage | **proposée (R4-0)**, décision D-2 à soumettre | R4-0 | — (unité, pas de fidélité) |
| RC-13 | Niveaux de `rose-zones/v2` | `niveau` = zone du champ : 0 œil, 1 zone intérieure, 2 zone extérieure, 3 écoinçons. Donné par la grammaire, recopié par la bibliothèque. `rose-roue/v2` laisse tous ses champs au niveau 0 | Plan R4 §3.1 ; les niveaux des membres se déduiront des champs adjacents en R7 **[H]** | **proposée (R4-0)** ; réalisée en R4-2 : 1 champ de niveau 0, n_int de niveau 1, n_ext de niveau 2 sur les 13 cas de R4-a **[M]** (`fields_carry_their_zone_level`) | R4-2 | — |
| RC-15 | Branche F1 de `rose-zones/v2` avant R4-4 | `fond` garde son domaine `{arc, decale}` et le texte garde ses deux alternatives (contrat §7) ; `rose.couple` et `rose.ecoincon` sont **déclarés** par la bibliothèque, pour que le texte se charge, et **refusés à l'appel** (RF-19, `primitive`, motif qui nomme `fond = decale` ou `ecoincons = ajoures`) ; `DeriveRose` : `ConstructionFailed` ; CLI : code 1. `ecoincons = ajoures` seul reste la contrainte de la grammaire (`InvalidParameter`, sujet `ecoincons`) | Le contrat déclare les deux valeurs dès R4-0 (§2.1) ; la voie « valeur absente du domaine » changerait le texte en R4-2 puis en R4-4, et rouvrirait Dt-175 | **proposée (R4-2), D-18 validée par l'utilisateur le 2026-12-19** (§1.20) ; refus vus **[M]** (`offset_bottom_and_open_spandrels_are_named_refusals`, `check_rose_commands.py` contrôle 8) | R4-2 → R4-4 ; **close en R4-4** : RF-19 retiré, `rose.couple` et `rose.ecoincon` construits (§1.25) | Dt-183 (close) |
| RC-16 | Résolution de `--grammar` (`cgarchi-cli rose`) | Identifiant d'une grammaire embarquée d'abord (`EmbeddedRoseGrammar` : `rose-roue/v2`, `rose-zones/v2`), sinon chemin d'un fichier chargé par `LoadRoseGrammar` ; fichier illisible : code 2 (« grammaire inconnue … et fichier illisible ») ; fichier lu mais refusé par le chargeur : code 1, catégorie, sujet et ligne (`GrammarFailure`, comme `cgarchi-cli grammar`) ; `--grammar` donné deux fois : code 2 ; absent : `rose-roue/v2` | Contrat §8 : code 2 pour « grammaire inconnue ou fichier illisible », muet sur un fichier qui se lit mais ne se charge pas ; ce cas est un refus de la grammaire, que `grammar` rend déjà en code 1 | **proposée (R4-2), D-19 validée par l'utilisateur le 2026-12-19** (§1.20) ; 11 contrôles verts **[M]** (`cgarchi-cli/tests/check_rose_commands.py`) | R4-2 | Dt-164 |
| RC-14 | Borne haute du paramètre `recouvrement` de `rose-zones/v2` | `recouvrement` `real` 0..1,5 | Aucune source : la borne couvre le relevé (1,04 à 1,08) et l'ajustement libre de C1-P sur r et la flèche (κ ≈ 1,21) **[E]** ; le terminal n'impose que κ > 0 | **proposée (R4-0, après D-3)** | R4-1 | Dt-177 |
| RC-17 | Format et chargeur des préréglages de rose (`.params`) | Contrat §6.1 : `nom = valeur`, blancs retirés, ligne vide ou commençant par `#` ignorée, pas de commentaire en fin de ligne (D-10) ; `nom`, `grammaire`, `restitution` (`approchee` seule) requis une fois, `source` au moins une ; toute autre clé est un paramètre, donné une fois. En plus du contrat : nom identifiant `[A-Za-z_][A-Za-z0-9_]*`, valeur non vide, `#` refusé dans la valeur d'un paramètre (D-20), marque d'ordre UTF-8 et CRLF admis (D-25) ; UTF-8 invalide (RFC 3629 : octet de tête, suite tronquée, forme non minimale, substitut, au-delà de U+10FFFF) et caractère de contrôle C0 autre que la tabulation et CR refusés sur toute ligne, commentaires compris (D-26, revue de R4-3). Refus : `std::invalid_argument` « `<source>`, l. `<n>` : motif ». Clé inconnue et valeur mal formée : refus de l'instanciation, paramètre nommé (contrat §6.3) | Contrat §6 (R4-0) ; aucune source : format de travail | **proposée (R4-3), D-20, D-25 et D-26 validées par l'utilisateur le 2026-12-19** ; 12 refus nommés vus **[M]** (`loader_refusals_are_named_with_their_line`), mutations P1 et P2 vues rouges ; encodage : 11 refus nommés vus, mutations U1 et U2 rouges **[M]** (§1.23) | R4-3 | Dt-189 |
| RC-18 | `--preset` de `cgarchi-cli rose` | Nom d'un préréglage embarqué (`paris-ouest`) d'abord, sinon chemin d'un fichier ; `-` refusé ; préréglage appliqué d'abord, puis `--param` (D-9) ; `--grammar` absent : grammaire du préréglage ; identifiant de la grammaire chargée ≠ `grammaire` du préréglage : code 2 ; préréglage inconnu, illisible ou refusé par le chargeur, `--preset` deux fois : code 2 ; paramètre refusé par l'instanciation : code 1. JSON `preset` : `nom`, `restitution`, `mention` (« restitution approchée »), `sources`, `remplaces` ; `<title>` du SVG : titre par défaut, puis « ; `<nom>` : `<mention>` ; sources : … » | Contrat §8 (R4-0), D-9 | **proposée (R4-3), D-23 et D-24 validées par l'utilisateur le 2026-12-19** ; 18 contrôles verts **[M]** (`check_rose_commands.py`), mutations L1 à L3 vues rouges | R4-3 | Dt-190 |
| RC-19 | Objet `rose.secteur` typé et lecture de la tête | L'objet porte son genre (compartiment, paire, écoinçons) et la forme du compartiment de sa couronne (`rose::CompartmentShape` : tête après la chute, compte, rayons, membre) ; `rose.couple` lit la forme de `si` (RF-13, RF-14), `rose.ecoincon` la tête et le compte de la paire (RF-16) ; la tête (valeur, RF-11, chute) est lue par des fonctions communes aux deux terminaux | Contrat §3.3 (« l'anneau dont F1 a besoin ») : F1 lit la forme analytique, pas un anneau | **fait en R4-4** (§1.25) ; RF-13 à RF-16 vus **[M]** | R4-4 | Dt-178, Dt-180 (closes) |
| RC-20 | Enveloppe catalogue de la rose à zones (`shape.gothic.rose_zones`) : bornes | `ParameterizedGothicRoseZones`, 15 paramètres plats, défauts de `rose-zones/v2`. Diameter 0,1..600 et Extrusion 0,01..10 comme la roue (RC-9) ; Eye ring, Member width, Arcature width et Border width 0,001..0,08 ; les autres bornes sont celles de la grammaire. Unité, traduction des réels et diagnostics de RC-9 | Chaque borne, convertie en `double`, est dans le domaine de la grammaire ; `0.1f` converti dépasse 0,1, d'où 0,08, déjà la borne de la roue. Plafonds sans source | proposée (2026-12-25) | §1.29 | Dt-255 |
| RC-21 | Enveloppe de la rose à zones : paramètres liés | `n_ext` n'est pas un réglage : il vaut 2 `n_int`. `fond` et `ecoincons` forment un seul réglage, Outer zone : décalé ajouré (défaut), décalé aveugle, arc aveugle ; `arc` + `ajoures`, que la grammaire refuse, n'est pas exprimable | `require` de `rose-zones/v2` | proposée (2026-12-25) | §1.29 | Dt-256 |

---

## 4. Entrées à reporter dans `debt_cgarchi.md`

`debt_cgarchi.md` n'est pas modifié par ce lot (version locale divergente chez l'utilisateur) : les
entrées ci-dessous sont à y reporter, dans une section « Rosaces gothiques », au format de ses
tableaux.

### 4.1 Lot R0 (2026-12-18)

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟢 | Testabilité | **Dt-130 — Identité de la fenêtre gothique tenue par les seuls comptes figés.** L'identité à l'octet de R0 a été établie par un harnais hors dépôt (OBJ, sha256, 4 réglages) **[M]**, non versé : des empreintes figées seraient exposées à la contraction FMA de `ci-linux`. La suite permanente détecte le cas négatif de R0 (facteur 0,10 → 0,11 : 8 échecs dans `TEST_cgarchi_gothic_baseline`) **[M]**, mais par des comptes : une modification qui déplace des sommets sans changer leur nombre passerait **[H]** (à confirmer par une perturbation de coordonnée à compte constant) | Si R1 modifie ces primitives, ajouter une assertion géométrique à tolérance (aire, périmètre du motif) plutôt qu'une empreinte | 0,2 j |
| 🟡 | Portabilité | **Dt-131 — Identité de R0 non mesurée sous GCC.** Les neuf primitives passent de la liaison interne à la liaison externe : les décisions d'inlining de GCC peuvent changer, et `ci-linux` (gnu++17, -O2) contracte `a*b+c` en FMA à travers les expressions inlinées (mémoire du projet). La sortie de la fenêtre pourrait y différer au bit **[H]**, ce que les comptes figés de `TEST_cgarchi_gothic_baseline` relèveraient seulement si un sommet ou une face apparaît ou disparaît | Lire le prochain passage de `ci-linux` ; en cas d'écart, le consigner plutôt que de figer des valeurs au bit | 0,1 j |
| 🟡 | Robustesse | **Dt-132 — Primitives partagées à bornage silencieux.** Désormais exposées par `architecture_gothic_detail.h`, elles corrigent leurs entrées sans le dire : `cuspedOculusCcw` n < 2 → 2, rc borné à [0, 0,98 R] ; `cuspedFlowerPointed` n < 3 → 3, pointedness bornée à [0, 2] ; aucune ne rejette un rayon négatif ou non fini **[V]** (`architecture_gothic.cpp`, bloc `gothic::detail`). `circlePathD` suppose `maxAngleRad > 0` (`cuspedFlowerPointed`, qui borne le pas à 1e-3, n'est pas concernée) : à 0, `(int)std::ceil(2π / 0)` convertit l'infini en `int`, comportement indéfini **[V]** ; la précondition est écrite dans l'en-tête, pas vérifiée. Le critère R1 (c) exige `InvalidParameter` pour n = 0, 1, 2 et un diamètre non fini | La rose valide ses entrées avant tout appel ; ne pas changer le bornage des primitives, dont la fenêtre dépend à l'octet | 0,25 j |
| 🟢 | Performance / fidélité | **Dt-133 — Primitives de la fenêtre inadaptées au tracé de rose.** `circlePathD` découpe tout cercle à pas angulaire fixe (≥ 12 points, 360 au pas de 1°) quel que soit le rayon ; `cuspedFlowerPointed` est un profil polaire r(θ), pas un tracé au compas **[V]** (étude §2.1, §2.3). Réutilisées telles quelles, elles contredisent C5 et le critère R1 (d) (≤ 20 000 sommets à n = 12) | Tessellation à flèche bornée propre à la rose (R1) ; les primitives de la fenêtre restent inchangées | inclus dans R1 |
| 🟢 | Maintenabilité | **Dt-134 — Code mort à liaison interne dans `architecture_gothic.cpp`.** `buildRosetteStone`, `daisyPetalPaths` et `pushAsStone` (`[[maybe_unused]]`) n'ont aucun appelant ; `cuspedPetals` et `roundFoilCircles` ne sont appelées que par elles **[V]** (liaison interne : la recherche dans l'unité est exhaustive, aucune macro). `cuspedPetals` duplique la géométrie de lobe de `cuspedOculusCcw` (dc, ρ, déroulement d'angle). `buildRosetteStone` est le premier jet de M6 cité par l'étude (§2.1) | Supprimer la chaîne morte, ou la porter dans `gothic::detail` si R1 reprend M6 ; ne pas extraire `cuspedPetals` sans consommateur | 0,1 j |

### 4.2 Conventions du registre (§3), identifiées à R0, arrêtées plus tard

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟡 | Fidélité / convention | **Dt-135 — C1, géométrie des lobes (CBB p. 368) non cotée par la source.** Angle d'ouverture proposé : 180° semi-circulaire, < 180° segmentaire, > 180° outrepassé, « régulier » = lobes tangents de Havemann | Arrêter au lot qui construit les lobes (R1b / R4) ; consigner la valeur au registre | — |
| 🟡 | Fidélité / convention | **Dt-136 — C2, forme du compartiment radial non cotée** (VLD fig. 4 : têtes trilobées sans cotes). Proposé : coin d'anneau entre deux rayons, tête en arc sur la corde | Arrêter en R1 | — |
| 🟡 | Fidélité / convention | **Dt-137 — C3, largeurs de membres par niveau** calées sur la seule Paris ouest (0,024 Ø arcatures, 0,019 Ø colonnettes) ; extrapolation aux autres roses non sourcée. **Requalifiée en R4-0** : ces deux valeurs sont des profondeurs (C3 corrigée) ; le défaut `membre` = 0,019 de `rose-roue/v2` n'a donc plus de source | Arrêter en R1 ; revoir à R4 (préréglage Paris ouest). **R4-0** : Paris prend les largeurs en plan de C8 ; garder 0,019 comme valeur de travail de la roue, sans source ; profondeurs à R7 | — |
| 🟡 | Fidélité / convention | **Dt-138 (close pour Paris en R4-0, mesurée en R4-3) — C4, rayon de l'œil non coté** par VLD pour Paris ouest ; à relever sur fig. 4 (planche à ≈ 600 px, réserve R5 de l'étude) | Arrêter en R1, valeur relevée et son incertitude au registre. **Close pour Paris (R4-0, QR4-3)** : 0,078 ± 0,003 Ø relevé sur deux sources (C4-P) ; 0,1 reste le défaut de `rose-roue/v2`, convention typologique sans source ; redents de l'œil en Dt-166. **R4-3** : préréglage `paris-ouest`, verre de l'œil dérivé à 15,600000000 unités = 0,078 Ø **[M]** ; la valeur reste la moyenne de deux relevés **[E]** | — |
| 🟢 | Fidélité / convention | **Dt-139 — C5, tolérance de flèche** relative au diamètre : choix numérique sans source | Arrêter en R1, avec la mesure du nombre de sommets (critère R1 (d)) | — |

### 4.3 Lot RG0, contrat de la bibliothèque `rose` (2026-12-18)

Dettes prévues par `rose_grammar_plan.md` §7 (Dt-140 à Dt-144), puis celles des choix du contrat
qu'aucune source n'appuie (Dt-145, Dt-146).

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟡 | Testabilité / fidélité | **Dt-140 — Critères repris de R1 et R3 précisés, pas repris tels quels.** La décision Q1 reprenait les critères de R1 et R1b « tels quels ». Quatre d'entre eux sont impossibles ou indéfinis par construction (plan §2) : (b) sur la région accrochée (≈ ×150 au-dessus du seuil [E]), (c) `RegionRepaired` jamais émis par un booléen unique [V] `architecture_gothic.h:166`, (d) unité du compte non dite, R3 (c) référent πR² (déficit ≈ 2,7e-3 [E]). Ils sont réécrits avec leur point de mesure et leur référent (`rose_grammar_contract.md` §9, défauts QR-1 à QR-4). Le critère « membre nul » devient (c2) : issue de garde lue et nommée, sans prédiction de l'issue **[H]** | Mesurer en RG2 l'issue de la garde à `membre = 0` et la consigner ; ne pas resserrer (b2) avant la mesure Clipper2 (RS-1) | inclus dans RG2 |
| 🟢 | Maintenabilité | **Dt-141 — `cgarchi-cli grammar` fournit un contexte par bibliothèque, au cas par cas.** La commande dérive sans contexte [V] `cgarchi-cli/main.cpp:521` ; une rose y refuse dès `rose.cadre` (RF-1). RG2 ajoute un contexte quand la grammaire déclare `uses rose`, par un test sur le nom de la bibliothèque | Si une troisième bibliothèque exige un contexte, passer à une fabrique de contexte déclarée par la bibliothèque | 0,25 j (au déclencheur) |
| 🟢 | Architecture | **Dt-142 — `ParameterizedGrammarShape` générique différée (QR-5).** RG4 écrit une enveloppe dédiée, `ParameterizedGothicRose`. La forme générique demande une traduction des `param` en `Parameter` (bornes réelles inutilisables dans une interface, pas de `bool`) et un crochet de contexte par grammaire | Déclencheur : une seconde grammaire au catalogue (tholos, temple générique) | 1,5-3 j (au déclencheur) |
| 🟡 | Robustesse | **Dt-143 — Calques non typés par le langage (piste I2).** Les calques sont un contrat de bibliothèque, invisible du chargeur : une grammaire peut appeler `rose.pierre` deux fois ou jamais, ou poser après la réduction. Les refus n'arrivent qu'à la dérivation (RF-3 à RF-8) ou après elle, dans `DeriveRose` (RF-7). C'est la situation de `colonne.resultat` (Dt-55) | Garder les refus RF ; relever vers I1 sur un déclencheur de RC-7 | — (couvert par RC-7) |
| 🟢 | Testabilité | **Dt-144 — Indépendance du noyau des grammaires non testée (à confirmer).** Aucun test qui vérifie que `shape_grammar_core*` n'inclut aucun en-tête de domaine n'a été trouvé par recherche textuelle (minorant, plan §9). La piste I2 repose sur un noyau inchangé, que vérifie `git diff --stat` à chaque lot | Confirmer l'absence ; sinon, un test de configuration sur les inclusions | 0,1 j |
| 🟡 | Fidélité / convention | **Dt-145 — RC-8 : domaines, défauts et orientation de `rose-roue/v2` sans source.** Les bornes de `n` (3..48), du diamètre (0,01..1 000 m), de l'œil (0..0,45 Ø), du membre (0..0,1 Ø) et de l'épaisseur (0,001..10 m, défaut 0,3 m), ainsi que le plan XY à +Y vertical, sont des choix. Le domaine faisable de C2 dépend de (n, oeil, membre) : sin(180°/n) > membre / (2 (oeil + membre)), soit pour membre = 0,019 n ≤ 5 sans œil, n ≤ 22 à oeil = 0,05, n ≤ 39 à oeil = 0,1 ; la naissance de la tête passe sous le fond pour un grand œil (≈ 0,237 à n = 12) [E]. Le produit des domaines des paramètres admet donc des combinaisons que `rose.compartiment` refuse en `primitive`, pas en `contrainte` : le langage n'a pas de `sin` pour l'écrire en `require` | Arrêter en RG2 ; revoir l'épaisseur avec R7 (extrusion par niveau) ; envisager un `require` sur n si le refus `primitive` gêne l'interface (RG4) | — |
| 🟡 | Fidélité / convention | **Dt-146 (close en R4-3 pour `rose-zones/v2`) — Largeur de membre unique pour les rayons, l'anneau de l'œil et l'anneau extérieur.** VLD donne une règle de proportion qualitative, l'anneau de l'œil plus large qu'un rayon (étude, M17), que `rose-roue/v2` ne respecte pas : une seule clé `membre` | Ajouter des largeurs distinctes en RG1 ou R4 (préréglage Paris ouest), avec C3. **Confirmée en R4-0** : quatre largeurs mesurées sur VLD fig. 4, anneau d'œil 4,1 à 5,3, arcature 5,1, colonnette 2,7, bord ≈ 4 unités **[M]** ; elles entrent dans `rose-zones/v2` (C8, R4-2) ; `rose-roue/v2` garde sa clé unique (R4-k). **Close en R4-3 pour `rose-zones/v2`** : le préréglage porte les quatre largeurs, retrouvées sur les champs dérivés : colonnettes 2,700000000 dans les deux zones, anneau d'œil 4,800000000, bord 4,000000000 **[M]** (`derived_eye_and_widths_are_the_surveyed_ones`, mutation W1 vue rouge) ; l'arcature (5,1) n'a de sens que sous F1 (R4-4). `rose-roue/v2` garde sa clé unique par construction (R4-k), sans dette nouvelle | 0,25 j |

### 4.4 Lot RG1, géométrie de la rose (2026-12-18)

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟢 | Fidélité / convention | **Dt-147 — Flèche bornée à 1e-9 relatif près, pas strictement.** Tous les arcs sont coupés par `angularSegmentCount`, qui prend `ceil(ratio × (1 − 1e-9))` [V] `cgmath/geometry.cpp:466` : la flèche peut dépasser C5 de ≈ 2e-9 en relatif (le nombre de segments est arrondi à 1e-9 près et la flèche varie comme le carré de l'angle) quand le rapport angle / angle maximal tombe juste au-dessus d'un entier. Le test borne donc à C5 × (1 + 2,5e-9). La règle est commune à `archOutlineCcw`, imposé pour la tête brisée | Sans effet mesurable (2e-9 × 0,04 ≈ 8e-11 unité, sous la grille) ; ne pas dupliquer la règle dans la rose | — |
| 🟢 | Fidélité | **Dt-148 (close en RG3) — Clé du plein cintre absente des sommets si le nombre de segments de la tête est impair.** La tête de C2 est tessellée par `Arc::tessellate`, à pas uniforme depuis la naissance : la clé n'est un sommet que pour un nombre pair de segments. L'écart de la clé au sommet le plus haut est alors la flèche d'un segment, donc ≤ C5 : 0,0395 mesuré à n = 39 (sommet le plus haut à 96,1605 au lieu de 96,2) **[M]**, ≈ 0,037 à n = 12 (25 segments) **[E]**. La symétrie n'en souffre pas (paires de sommets symétriques). La brisée a toujours sa clé (sommet commun des deux arcs) | **Close en RG3** : tout arc de tête qui passe par la clé a un nombre pair de segments ; clé à 1e-12 × Ø **[M]** ; +n sommets aux n concernés (§1.7), **acceptés par l'utilisateur (2026-12-19)** | — |
| 🟡 | Portabilité | **Dt-149 — Géométrie de la rose non mesurée sous GCC.** S'étend aux tests de RG2 : (b1) et la partition valent 0 sous MSVC, leurs seuils laissent la marge. Les tests de RG1 sont à tolérance (1e-12 × Ø = 2e-10 unité pour la symétrie et l'invariance, 1e-12 rad pour la phase). La contraction FMA de `ci-linux` sur `cos` / `sin` et sur les formes closes de C2 est attendue de l'ordre de 1e-14 unité **[H]**, bien en deçà | Lire le prochain passage de `ci-linux` | 0,1 j |

### 4.5 Lot RG2, bibliothèque `rose` (2026-12-18)

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟡 | Interface | **Dt-150 (close, suite en R3) — `cgarchi-cli grammar` ne rend rien pour la sortie par défaut de `rose-roue/v2`.** `sortie = region` laisse le puits vide ; la CLI répond `"maillage vide"`, `ok: false`, rapport sous `report` [M]. Les calques ne sortent que par le contexte, sans format de fichier | **Close** par la décision de l'utilisateur (2026-12-18) : `region` reste le défaut, `--param sortie=maillage` documenté (en-tête de la CLI, contrat §6) ; la sortie SVG des calques est un livrable de R3 | 0,25 j (R3) |
| 🟡 | Fidélité / convention | **Dt-151 (close en RG3) — `membre = 0` est dans le domaine de `rose-roue/v2`, mais donne en plein cintre une région invalide.** Garde `Insufficient`, `RegionInvalid` [M] ; avec `sortie = maillage`, `MeshNotStrict`. La brisée passe, garde `Applied`. Le critère (c2) validé l'admet (issue nommée, aucune erreur) | **Close** : `membre` ≥ 0,001 dans `rose-roue/v2` (décision de l'utilisateur, 2026-12-18 ; valeur mesurée, §1.6, RC-8) | — |
| 🟢 | Tests | **Dt-152 — Refus RF-3, RF-5, RF-8, et RF-4 hors `rose.pose`, sans test.** Le code les porte (`shape_grammar_rose.cpp`, `DoFrame`, `DoStone`, `DoExtrusion`, `RequireBeforeStone`), aucun test ne les voit rouges | Un test par refus sur une variante du texte embarqué, comme `stone_given_twice_is_a_named_primitive_refusal` | 0,1 j |
| 🟢 | Mesure | **Dt-153 — Surcoût de la grammaire non chiffré sous 0,1 ms.** Le banc (400 dérivations, 3 passages) donne +25, −25, +82 µs pour ≈ 0,7 ms par dérivation [M] : son bruit couvre la prédiction | Banc dans `bench/` (Google Benchmark, répétitions et médiane) si le chiffre devient utile (RG4, `Regenerate` < 50 ms) | 0,1 j |
| 🟢 | Tests | **Dt-154 — Clôture de la rose dans la CLI vérifiée à la main seulement.** `FinishRoseDerivation` est testée, mais aucun test automatique ne lance `cgarchi-cli grammar` sur `rose-roue/v2` : un hôte qui l'oublierait ne serait vu que par la revue | Un script dans `cgarchi-cli/tests/`, sur le modèle de `check_unicode_arguments.py` : `membre=0 sortie=maillage` → `mesh_not_strict` = 1 | 0,1 j |

### 4.6 Lot RG3, tête trilobée (2026-12-18)

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟡 | Fidélité / convention | **Dt-155 (close en R4-0) — C1 : rapport r/R = 1/2 des lobes et seuil de chute « lobe < membre / 2 » sans source.** Le rapport est le plus simple au compas (centres aux milieux des rayons) et donne des redents à angle droit ; le seuil évite un lobe plus petit que le membre qui le borde. Ni CBB ni VLD ne cotent l'un ou l'autre Le rapport est figé par un `static_assert` : en changer demande d'écrire les redents et les plages d'angle à partir de r (intersection des cercles de lobe, qui existe pour r/R > √2 − 1) | **Décidé par l'utilisateur (2026-12-19)** : confronter le rapport R/2 et le seuil `membre` / 2 au relevé de la rose ouest de Paris (VLD fig. 4) ; **levée en R4** ; rendre r/R paramétrable si le relevé l'exige. **Close en R4-0 : « C1 non confirmée par Paris ouest »** (QR4-2). Relevé r/W ≈ 0,34 (0,30 à 0,37) **[M]**, hors de la famille C1 (r/R > √2 − 1) : rendre r/R paramétrable ne suffit pas. C1 reste la tête `trilobee` de `rose-roue/v2`, inchangée ; Paris reçoit C1-P (Dt-168, Dt-169). Le seuil `membre` / 2, non déclenché à Paris (3,3 contre 1,35), reste une convention (critère R4-f). **R4-3, sur le préréglage dérivé [M]** : lobe de tête extérieur 3,608120 (R4-g vert, 3,3 ± 0,4), aucun `FeatureDropped` (R4-f) ; témoin `colonnette = 0,04` : chute nommée (`tete`). Reste close | 0,25 j (R4) |
| 🟢 | Fidélité | **Dt-156 — Tête trilobée sur plein cintre seulement.** Ni tête trilobée sur arc brisé, ni lobes segmentaires ou outrepassés (CBB p. 368) | Ajouter ces variantes avec le préréglage de R4 s'il en a besoin | 0,5 j |
| 🟢 | Tests | **Dt-157 — Minimum de `membre` mesuré à `oeil` = 0,1 seulement.** Le balayage (§1.6) tient l'œil au défaut ; un grand œil rétrécit la couronne, pas la largeur des membres, d'où une marge attendue suffisante **[H]** La revue de RG3 rapporte un balayage de 3 360 combinaisons, non remesuré ici (§1.8) | Étendre le balayage à `oeil` ∈ {0,05 ; 0,2} si un préréglage s'en écarte | 0,1 j |

### 4.7 Lot RG4, entrée au catalogue (2026-12-19)

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟡 | Ergonomie | **Dt-158 — Le produit des bornes de la rose admet des combinaisons infaisables.** **Décision de l'utilisateur (2026-12-19) : on s'en tient à l'affichage de l'erreur dans le maker ; pas de borne dynamique sur Eye ratio pour l'instant.** Le domaine faisable de C2 (RC-8) est plus étroit que le produit des intervalles plats : 11 des 18 combinaisons de la matrice L18 aux bornes donnent un maillage vide et une erreur nommée **[M]**. Œil faisable maximal, toutes valeurs de n : 0,406 (membre 0,001), 0,335 (0,019), 0,24 (0,08) au plein cintre, moins en brisée **[E]** (forme close de C2). Une interface ne le sait qu'après `Regenerate` | **Maker fait (revue de RG4)** : `shapeError` rend `LastError` de la rose, et la page gothique l'affiche en bannière, sans vérification en navigateur (Dt-160). Reste : sinaia et les autres interfaces du catalogue ; ou borner Eye ratio dynamiquement par la forme close ; ou baisser le plafond d'Eye ratio | 0,2 j |
| 🟡 | Convention | **Dt-159 — Unité du maillage de la rose : celle du diamètre (mètres), sans unité commune au catalogue.** **Décision de l'utilisateur (2026-12-19) : mètres, unité du diamètre ; la borne de 600 reste provisoire et sans source.** La fenêtre gothique travaille à l'échelle 200, le bloc et la colonne en mètres ou en modules, le temple en millimètres. Le plafond 600 de Diameter et le plancher 0,01 d'Extrusion n'ont pas de source | Trancher une unité de catalogue (ou la nommer dans le libellé, « Diameter (m) ») avant que maker n'exporte la rose à l'impression | 0,1 j |
| 🟢 | Outillage | **Dt-160 — Rose non vérifiée en WebAssembly.** Ni le module ni `check_module.mjs` ne sont construits ici ; la CI (`MAKER_EXPECTED_SHAPES` 31, `MAKER_EXPECTED_GOTHIC` 3) le fera. La page gothique donne à la rose le panneau générique, sans garde d'impression ni export JSON (`gothicReport` vide hors fenêtre) **[V]** `maker/wasm_api.cpp`, `gothicReport`. Depuis la revue de RG4 : `shapeError` et `shapeWarnings` lisent la rose, dont l'erreur s'affiche en bannière ; l'export avertit (`warning`) d'une rose en `MeshNotStrict`. Vérifié : `node --check` des deux scripts, `cl /Zs` de `wasm_api.cpp` hors `__EMSCRIPTEN__` **[M]**. **Non compilés** : `gothicExportGuard` et `gothicPrintReport`, sous `#ifdef __EMSCRIPTEN__` | Lire le job maker de la CI après intégration (compilation de la garde, `check_module.mjs`) ; ouvrir la page gothique avec la rose hors domaine (erreur en bannière) et en export | 0,1 j |
| 🟢 | Tests | **Dt-161 — Banc de `Regenerate` désactivé.** **Décision de l'utilisateur (2026-12-19) : traité plus tard, avec Dt-153.** `DISABLED_time_regenerate_at_n12` n'est lancé qu'à la demande : une régression au-delà de 50 ms ne serait pas vue par la CI. La part de la grammaire reste sous le bruit du banc (Dt-153) | Avec Dt-153 : banc Google Benchmark dans `bench/`, médiane et seuil | 0,1 j |

### 4.8 Lot R3, rugosité et SVG (2026-12-19)

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟡 | Convention / mesure | **Dt-162 — Rastérisation de la rugosité (RC-11) proposée, sans source.** SH ne fixe ni la règle d'appartenance d'un pixel, ni l'épaisseur du trait, ni le cadrage. La lecture retenue (centre du pixel, pair-impair ; trait 4-connexe d'un pixel ; disque canonique sur 1024 × 1024) donne Ps(pleines) = 1,810 à la rose par défaut **[M]**. Une autre lecture le déplacerait d'une quantité non mesurée **[H]** | **Close sur la lecture (décision de l'utilisateur, 2026-12-19 : RC-11 arrêtée)**. Reste, au titre de la réserve R3 et sans entrée propre : confronter Ps au redessin de Paris ouest en R4 | — |
| 🟢 | Mesure | **Dt-163 — Critère (b) muet sur l'angle du segment.** Les segments du test sont dans [0,95 ; 1,1], mais un balayage de 0 à 90° donne Ps = 0,949 à 24° **[M]** : Ps, différence finie d'ordre 3 à l'échelle fine, est sensible au crénelage. Le tracé 8-connexe ferait pire (0,762 au plus bas, script Python **[E]**) Référence idéale du relecteur (revue de R3) : un comptage sur les boîtes que traverse le segment mathématique, sans pixel, descend à **0,914** à 32° et 58° et monte à **1,065** à 36° (simulation `scratchpad/r3review/seg.py`, non remesurée ici). Le creux est une propriété de l'estimateur Ps, pas de la rastérisation : la rastérisation retenue (0,949 au plus bas) est plus proche de 1 que la référence idéale | **Close (décision de l'utilisateur, 2026-12-19)** : (b) valide le détecteur sur les segments nommés (horizontal, vertical, diagonal, oblique), borne de 0,95 conservée ; la dispersion selon l'angle est consignée comme propriété de l'estimateur, pas un critère | — |
| 🟢 | Tests | **Dt-164 — `cgarchi-cli rose` vérifiée à la main seulement.** Les codes de retour et le JSON sont vus [M], sans test automatique. Même manque que Dt-154 | Avec Dt-154 : script dans `cgarchi-cli/tests/` (svg écrit, écart 0, refus code 1, ligne invalide code 2). **En partie levée en R4-2** : `cgarchi-cli/tests/check_rose_commands.py`, 11 contrôles (SVG et sous-chemins, `--grammar` embarquée ou par chemin, codes 1 et 2, `roughness`, `grammar rose-zones/v2`) ; reste l'écart de partition et Dt-154 (`membre=0 sortie=maillage`) ; script non branché en CI, comme `check_unicode_arguments.py` | 0,05 j |
| 🟢 | Rendu | **Dt-165 — Couleurs, trait et repère du SVG sans source (RC-10).** Repère canonique et trait de Ø / 1 000 choisis ; la taille physique ne passe que par `width` et `height` en mm. Le `viewBox` déborde d'une demi-épaisseur de trait (0,1), pour que le contour extérieur ne soit pas rogné (revue de R3) ; une autre épaisseur de trait demande la même marge | **Repère et taille arrêtés (RC-10, décision de l'utilisateur, 2026-12-19)**. Reste ouvert : couleurs et épaisseur du trait, sans source ; les fixer si un consommateur du SVG (maker, impression) en dépend | 0,05 j |

### 4.9 Lot R4-0, contrat de `rose-zones/v2` et relevé de Paris ouest (2026-12-19)

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟢 | Fidélité | **Dt-166 — Œil de Paris sans redents.** SH fig. 6 montre 12 redents **[M, vu]**, VLD fig. 4 des fleurons vers r ≈ 11 à 13 **[H]** ; `rose.oeil` ne trace qu'un cercle. Le préréglage reste une restitution approchée sur ce point | Terminal ou clé de redents d'œil, sur la construction de C1-P, si un critère de fidélité l'exige | 0,5 j |
| 🟡 | Fidélité / convention | **Dt-167 — Tête intérieure de Paris non représentée.** Le relevé donne un lobe central surhaussé, avec un col, et r/W ≈ 0,30 **[M]** (`inner2.py`) ; `rose-zones/v2` prend une seule tête pour les deux zones (D-4). À κ = 1,06, ρ = 0,30 est hors du domaine de C1-P (borne du `require` 0,3205). Sous D-3 (c), (0,35 ; 1,06), la forme close donne r = 3,75, flèche 7,81, y_n = 45,19, contre r ≈ 2,7 relevé : + 1,05 **[E]** (`d3check.py`), non corrigé | Paramètres de tête par zone, et une construction surhaussée, si R4-g s'étend aux têtes intérieures | 0,5-1 j |
| 🟡 | Fidélité / convention | **Dt-168 — C1-P et la tête extérieure de Paris.** À κ = 0,95, la forme close donnait r = 3,7015 (R4-g rouge) et une flèche de 5,33 contre 3,3 et 7,2 relevés **[E]**. **D-3 tranchée le 2026-12-19, issue (c)** : κ = 1,06, ρ = 0,35, r = 3,61, flèche 7,35, y_n = 88,65 **[E]** (`d3check.py`). Reste : r au-dessus du relevé de 0,31 ; le relevé mesure W à l'extrémité des lobes latéraux, C1-P à la naissance entre les flancs | Mesurer r, la flèche et y_n dérivés en R4-1 (R4-g) ; le raccord des lobes est en Dt-177 | 0,25 j (R4-1) |
| 🟢 | Fidélité / convention | **Dt-169 — Valeur de κ (requalifiée après D-3).** κ = 0,95 n'avait pas de source. D-3 (c) prend κ = 1,06, milieu du relevé d/2r ≈ 1,04 à 1,08 **[M]** (plan §1.3) ; la valeur exacte dans la plage reste une convention | Relevé plus fin (Dt-174) | — |
| 🟢 | Fidélité / convention | **Dt-170 — Largeur de la pierre entre une tête extérieure et l'écoinçon non relevée.** `rose.ecoincon` reçoit `colonnette` (2,7) faute de mesure (D-8) | Relever sur VLD fig. 4 ou SH fig. 6 en R4-4, avec la même méthode que `band.py` | 0,1 j |
| 🟢 | Fidélité / convention | **Dt-171 — Armature de fer exclue de la pierre (C9).** Cercles à r ≈ 35 et 71 et quadrilobe fin lus comme du fer **[H]** (RR4-4). S'ils étaient de la pierre, les trous seraient sous-comptés | Photographie ou relevé de la rose ; à défaut, la convention reste | — |
| 🟢 | Fidélité / convention | **Dt-172 — Écoinçons ajourés sur une seule source (C10).** SH fig. 6 seule ; VLD ne distingue pas un panneau aveugle d'un jour | Seconde source (photographie, relevé) ; `ecoincons = aveugles` reste disponible | — |
| 🟢 | Maintenabilité | **Dt-173 — Paramètre `fond_exterieur` sans emploi sous F1.** *R4-4 : le préréglage est en F1 et garde `fond_exterieur = 0.27`, sans effet. Depuis D-27, option (b) (2026-12-20, §1.27), les défauts de la grammaire sont aussi en F1 : F0 n'a plus pour clients que les dérivations qui le demandent (tests F0, contrôle 8 de `check_rose_commands.py`).* `rose-zones/v2` porte F0 et F1 (D-6) : `fond_exterieur` ne sert qu'à `fond = arc`, ses `require` sont gardés par `fond == "decale" or …` | Le retirer si F0 n'a plus de client après R4-4 (le préréglage passe à F1) | 0,1 j |
| 🟡 | Mesure | **Dt-174 — Relevé borné à ≈ 1 % Ø (RR4-1).** QR4-9 : les figures du PDF de SH sont raster, à 4 % de résolution au-dessus des planches **[M]** ; VLD fig. 4 est à ≈ 600 px. ±1 unité en général, 2,5 sur le fond extérieur | Planche originale du *Dictionnaire* (Gallica) ou relevé coté (plan R4 §1.5) | — (source à fournir) |
| 🟢 | Tests | **Dt-175 — Esquisse de `rose-zones/v2` en double.** Le texte est dans `kSketch` du test et dans le contrat §7, à l'octet près **[M]** (comparaison par script) ; rien ne les tient égaux après ce lot | En R4-2 : faire charger au test la grammaire embarquée, ou supprimer le test d'esquisse ; ne plus recopier le texte dans le contrat. **Close en R4-2** : `data/grammar_rose_zones.grammar` est la seule copie ; le test lit `RoseZonesGrammarText` (comparaison complète des appels gardée) ; le contrat §7 renvoie au fichier, avec son sha256 | — |
| 🟢 | Mesure | **Dt-176 (close en R4-3) — Rééchantillonnage et cadrage de l'adaptateur image → `Bitmap` non fixés (C11).** Le plus proche voisin de PIL (virgule fixe) et celui du harnais (centre exact) diffèrent de 6 099 pixels sur les vitrées de SH, soit 0,0026 sur Ps **[M]** ; la boîte serrée des pixels < 128 fixe le cadrage | En R4-3, écrire la règle de l'adaptateur (centre exact) au registre, avec la boîte serrée, et garder R4-h sur ces valeurs. **Close en R4-3** : règle écrite au registre (C14, centre exact, boîte serrée, hauteur arrondie au pair) et dans `gothic_rose_roughness_image.h` ; R4-h en test retrouve les comptes du harnais **[M]** | 0,1 j (R4-3) |
| 🟡 | Fidélité / convention | **Dt-177 — Raccord entre lobes voisins non sécants de C1-P (C13) et borne haute de κ (RC-14).** D-3 (c) admet κ ≥ 1 : à κ = 1,06, le lobe de tête et les lobes latéraux sont séparés d'un jeu de 0,43 unité (extérieur) et 0,45 (intérieur) **[E]**. Aucune source ne fixe la jonction qui le franchit ; à κ = 1, elle se réduit à un redent d'angle nul, dont la tenue sous R4-a reste à vérifier **[H]**. La borne haute 1,5 de `recouvrement` est sans source. **R4-1 : construction proposée (C13, tangentes menées du milieu des centres, D-13 validée par l'utilisateur le 2026-12-19) et construite** ; pierre d'une couronne valide sans garde à κ = 1, 1,06, 1,5 et 0,95 (n = 12 et 24, zone extérieure de P) **[M]** : le [H] sur le redent d'angle nul est levé pour ces cas, pas pour `rose-zones/v2` (Dt-179). Reste : aucune source pour C13 ni pour la borne 1,5 | Relevé coté d'un raccord (Dt-174) ; D-13 prise | 0,05 j (décision) |

### 4.10 Lot R4-1, géométrie de C1-P et secteur à plusieurs anneaux (2026-12-19)

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟢 | Maintenabilité | **Dt-178 (close le 2026-12-19, R4-4 : `ReadHead`, `ReadLobes`, `DropHead`, RC-19) — Lecture de la tête dans le seul `rose.compartiment`.** La valeur `trilobee_piedroits` n'entre pas dans l'énumération `rose::Head` : `compartment` et le `static_assert` de C1 restent intacts, et la bibliothèque choisit entre `compartment` et `jambTrefoilCompartment` par un booléen. `rose.couple` (R4-4) reçoit aussi `tete`, `lobe` et `recouvrement` : la lecture serait recopiée | En R4-4, extraire la lecture de `tete` (valeur, clés RF-11, chute) en une fonction commune aux deux terminaux | 0,1 j (R4-4) |
| 🟢 | Mesure | **Dt-179 — R4-a au redent d'angle nul mesuré sur une couronne seulement.** Pierre valide à κ = 1 sur une couronne d'essai à une zone, sans œil, n = 12 et 24 **[M]** ; pas sur `rose-zones/v2`. **κ = 1 + ε mesuré et corrigé en revue de R4-1 (§1.18)** : à κ = 1 + 2,2e-16, le raccord laissait une arête de 1,8e-15 et un anneau non simple **[M]** ; la branche sécante s'applique désormais sous un jeu 2 (κ − 1) r de 1e-12 Ø, anneau simple, aucune arête sous 1e-9 Ø, de κ = 1 + 2,2e-16 à 1 + 1e-6 sur la géométrie **[M]**. Reste : au-dessus du seuil, les segments de raccord mesurent r √(κ² − 1) (≈ 5e-4 unité à κ = 1 + 1e-8), sous le pas de la grille de 1/128 : l'accrochage les écrase sur M **[H]** | En R4-2, balayer κ dans [0,99 ; 1,01] sur `rose-zones/v2` (R4-a). **R4-2** : 8 valeurs (0,99 ; 0,995 ; 1 − 1e-6 ; 1 ; 1 + 1e-12 ; 1 + 1e-6 ; 1,005 ; 1,01) aux défauts de `rose-zones/v2` : pierre valide, une enveloppe, 37 trous **[M]** (`stone_stays_valid_for_overlaps_around_tangency`) ; la mutation K1 (seuil du raccord retiré) n'y est pas vue rouge (journal §1.19) : ce test garde la tenue de la pierre, pas le seuil. Reste le [H] de l'écrasement des segments sous la grille | — |
| 🟢 | Maintenabilité | **Dt-180 (close le 2026-12-19, R4-4 : objet typé, `compte` lu par RF-13, forme du compartiment lue par `rose.couple`, RC-19) — Champs de l'objet `rose.secteur` sans lecteur.** Le `compte` est stocké pour RF-13 (R4-4), qui n'existe pas encore ; l'anneau dont F1 a besoin n'est pas désigné (contrat §3.3) | Les fixer avec `rose.couple` en R4-4, ou retirer `compte` si RF-13 le lit ailleurs | — (R4-4) |
| 🟢 | Fidélité / convention | **Dt-181 — Refus RF-17, RF-18 et seuil du raccord C13 sans source (D-17, revue de R4-1).** Le domaine de C1-P est borné par la géométrie (lobe latéral dans le cercle de la clé, tête hors du cercle du fond) plutôt que par une formule en ρ ; la tolérance de RF-17 (1e-12 Ø, au-delà de la clé) et le seuil `kJambJoinMinGap` (jeu de 1e-12 Ø) sont des conventions numériques ; la suffisance de RF-12, D-14, RF-17 et RF-18 pour un anneau simple est mesurée par balayage (274 324 anneaux admis), non prouvée **[M]** (contrat §12, HZ-7) ; D-17 validée par l'utilisateur le 2026-12-19, les conventions restent sans source | En R4-2, refaire le balayage sur `rose-zones/v2` avec ses `require` | 0,05 j (décision) |

### 4.11 Lot R4-2, grammaire `rose-zones/v2` embarquée (2026-12-19)

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟡 | Testabilité | **Dt-182 — `Clipper2Lib::PointInPolygon` sur des `PathD` tronque le produit vectoriel à l'entier.** `CrossProductSign` convertit les différences de coordonnées en entiers, `__int128_t` sous GCC et Clang, `uint64_t` (`MultiplyUInt64`) sinon [V] `extern/clipper2/clipper.core.h:752-766` : une différence canonique non entière y est tronquée. Le premier jet de R4-c, écrit sur cet instrument, rendait « sur le bord » (`IsOn`) des points au milieu d'une colonnette de 2,7 unités ou d'un compartiment, sur au moins 4 des 13 cas (sortie lue tronquée) **[M]**. `containingRings` de `tu_cgarchi_gothic_rose_wheel.cpp` (critère de phase de RG2) s'en sert : ses verdicts ne sont sûrs que loin de tout bord. Pour le test de phase de la roue (`phase_puts_a_void_or_a_member_on_the_vertical_axis`), risque nul **[E]** : au point (0 ; 60), à n = 12 et `membre` 3,8 (Ø 200), les seules arêtes qui coupent y = 60 près de l'axe sont des flancs à x constant de part et d'autre de x = 0 (\|x\| ≈ 14,1 en `vide_sur_axe`, 1,9 en `rayon_sur_axe`) ; aucune n'enjambe x = 0, et `CrossProductSign` n'est jamais appelé. La dette reste ouverte pour tout usage près d'un bord | Remplacer `containingRings` par la règle pair-impair en `double` de `tu_cgarchi_gothic_rose_zones.cpp` (`inside`) ; ne pas employer `PointInPolygon` sur des `PathD` | 0,05 j |
| 🟢 | Maintenabilité | **Dt-183 (close le 2026-12-19, R4-4 : construction F1, RF-19 retiré) — `rose.couple` et `rose.ecoincon` déclarés sans construction (RC-15, D-18).** Ils refusent tout appel (RF-19) ; une grammaire externe qui les appelle reçoit ce refus, pas RF-13 à RF-16. `RoseFieldRole::Spandrel` n'existe pas encore | R4-4 : remplacer les refus par la construction F1 (contrat §4.3, §4.4), avec Dt-178 (lecture commune de `tete`) et Dt-180 | inclus dans R4-4 |
| 🟢 | Mesure | **Dt-184 (close le 2026-12-19, R4-4 : 405 cas F1, 351 admis tous valides, 54 refus nommés, §1.25) — Balayage du domaine de C1-P non refait sur `rose-zones/v2` (Dt-181).** R4-a est mesuré sur les défauts, la grille G (12 cas) et 8 valeurs de κ autour de 1 ; le balayage de 274 324 anneaux de la revue de R4-1 porte sur la géométrie seule, sans les `require` de la grammaire ni la pierre à deux zones | Balayage n_int × ρ × κ sur `DeriveRose (RoseZonesGrammar ())`, pierre valide et trous comptés, si une interface expose ces paramètres (R4-3, catalogue) | 0,1 j |
| 🟢 | Testabilité | **Dt-185 — Texte de `rose-zones/v2` non suivi.** Comme la roue (contrat §1), `data/grammar_rose_zones.grammar` est `??` : `git diff --stat` ne peut pas échouer sur lui. Son sha256 à R4-2 est au contrat §7 | Ajouter son empreinte au contrôle R4-k des lots R4-3 et R4-4, ou le faire suivre au commit | — |

### 4.12 Lot R4-3, préréglage `paris-ouest` et confrontation à SH (2026-12-19)

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟡 | Fidélité / mesure | **Dt-186 — R4-i hors de la prédiction.** **Cause mesurée [M]** (revue, journal §1.23) : divergence des sources au pourtour, VLD (pierre pleine de 96 à 100, `bord` = 0,02, suivi par le préréglage) contre SH (filet de pierre d'≈ 1 unité, 96,0-97,0 à la clé, puis bande vitrée continue jusqu'au vide : fig. 7, verre 96,9-99,0 à la clé, 95,2-100,0 à 0° et 15°). Une bande de verre de 97 à 99,5 creusée dans l'émulation (`emu.py`) ramène Ps(pierre) de 1,9446 à **1,8779**, dans [1,79 ; 1,91] ; côté SH, remplir la bande de 96 à 100 sur le bitmap sans armature fait passer 1,846 à 1,864 (95-100 : 1,870). Le rapport 0,884 est confirmé et Ps(pierre) y est insensible (0,874 : 1,9446 ; 0,894 : 1,9447). Choix de la source tranché par l'utilisateur le 2026-12-19 : VLD (QR4-10, option (a) ; C15 définitive) ; l'écart reste publié, sans réglage. Au cadrage de SH émulé (C11), Ps(pierre) du préréglage vaut **1,9392** contre une prédiction de [1,79 ; 1,91] **[M]** (+ 0,029 au-dessus de la borne, + 0,093 sur 1,846, Ps de SH sans armature au prototype) ; Ps(verre) 1,9585 contre 1,98 de SH, Pr(verre) 1,8908 contre 1,86. Autres causes **[H]**, non séparées : écoinçons aveugles sous F0 (pierre pleine au bord), œil sans redents (Dt-166), tête intérieure trop grande (Dt-167), cadrage du verre (Dt-187). L'écart n'est **pas** corrigé par réglage (plan §4, R4-i) | Republier R4-i en R4-4 (F1, écoinçons ajourés) ; mesurer alors la part de chaque cause par une variante à la fois | 0,1 j (R4-4) |
| 🟢 | Mesure / convention | **Dt-187 — Cadrage du verre sous F0.** SH cadrent leurs vitrées sur la boîte serrée du verre, qui est celle du vide (rapport des yeux 1,127 contre 1,131, `eye.py` **[M]**, approché) : le verre de leurs écoinçons ajourés touche le vide. Sous F0, le verre du préréglage s'arrête aux clés extérieures, boîte de ±95,18 : l'échelle du dessin diffère de 5 %. La variante « fenêtre du vide » (±100) est le cadrage de RC-11, mesuré au lot : Ps(verre) 1,9062 (s5..s8 = 772 ; 2 832 ; 10 348 ; 38 312) **[M]**, soit − 0,052 sur la boîte serrée (1,9585), qui **éloigne** le verre de SH (1,98) | Republier R4-i(verre) sous les deux fenêtres en R4-4 ; garder la règle de la boîte serrée (D-21) si F1 ramène le verre au vide | 0,05 j |
| 🟡 | Tests | **Dt-188 — R4-h hors de la CI.** Le test lit les planches de SH hors du dépôt (`CGARCHI_SH_PLATES_DIR`) et est sauté sans elles (QR4-7) : la CI ne le lance jamais, une régression de l'adaptateur (mutation H2, coin du pixel) n'y serait vue par aucun autre test **[M]** | Le lancer à la main à chaque lot qui touche `gothic_rose_roughness*` ou `gothic_rose_drawings*` ; ou ajouter un cas synthétique qui distingue le centre du coin à un rapport d'échelle non entier | 0,05 j |
| 🟢 | Convention | **Dt-189 — Format des préréglages sans source (RC-17).** `#` refusé dans la valeur d'un paramètre (D-20) : un futur paramètre `str` libre ne pourrait pas contenir `#` ; noms limités aux identifiants ASCII. Encodage (D-26, revue) : UTF-8 strict et contrôles C0 refusés hors tabulation et CR ; un CR isolé au milieu d'une ligne reste admis et passe dans la valeur. Une clé inconnue de la grammaire n'est vue qu'à l'instanciation (code 1), pas au chargement (code 2) | Revoir si une grammaire déclare un paramètre texte libre ; sinon, rien | — |
| 🟢 | Interface | **Dt-190 — `--preset` : asymétries de la CLI (RC-18, D-23).** Un préréglage refusé par le chargeur est un code 2, une grammaire refusée un code 1 (D-19) ; `--preset -` est refusé ; le titre SVG et la clé `preset.mention` ne sont lus que par `check_rose_commands.py`, non branché en CI (Dt-164) | Aligner les deux codes si un client de la CLI en dépend ; brancher le script en CI avec Dt-164 | 0,05 j |
| 🟢 | Traçabilité | **Dt-191 — Titre SVG d'un fichier homonyme d'un préréglage embarqué.** Un fichier `.params` qui déclare `nom = paris-ouest` et les sources de VLD et SH avec d'autres valeurs de paramètres produit le `<title>` « paris-ouest : restitution approchée ; sources : Viollet-le-Duc 1866… ; Samper et Herrera 2016… » : des valeurs que les sources ne portent pas leur sont attribuées. Le chargeur ne compare pas le fichier au préréglage embarqué de même nom ; ni le titre ni le JSON ne le signalent [V] `cgarchi-cli/main.cpp:745-751` (titre bâti sur `nom`, mention et `source` du fichier). Même cas pour `--preset paris-ouest --param …` : `remplaces` le dit dans le JSON, pas dans le titre. Comportement inchangé | Refuser pour un fichier le nom d'un préréglage embarqué, ou marquer le titre « modifié » quand les paramètres diffèrent de l'embarqué | 0,05 j |
| 🟡 | Fidélité / convention | **Dt-192 (close le 2026-12-19) — Pourtour du vide : VLD retenu en attendant la décision (C15, QR4-10).** VLD (pierre pleine de 96 à 100) et SH (filet d'≈ 1 unité puis bande vitrée jusqu'au vide) divergent **[M]** ; le préréglage suit VLD par `bord` = 0,02 et ne représente pas la bande vitrée de SH. R4-i, comparé à SH, en porte l'écart (Dt-186) | Décision de l'utilisateur en R4-4 ; si SH : un paramètre de bande vitrée (ou un rôle de verre au pourtour) dans `rose-zones/v2`, contrat à amender, R4-i republié. **Close : option (a), VLD, validée par l'utilisateur le 2026-12-19** (§1.24) ; C15 définitive ; l'écart de R4-i reste porté par Dt-186 | — |

### 4.13 Lot R4-4, couplage F1 et écoinçons ajourés (2026-12-19)

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟢 | Convention | **Dt-193 (close le 2026-12-20) — Défauts de la grammaire en F0, préréglage en F1 (D-27).** La grammaire seule ne dérivait pas la rose de référence pour `fond` et `ecoincons` ; le test `preset_values_are_the_grammar_defaults` excluait ces deux clés (§1.26) | **Close : D-27, option (b), validée par l'utilisateur le 2026-12-20** (§1.27) ; défauts alignés sur le préréglage, sha256 `ebe3d337…`, le test compare les 16 paramètres | — |
| 🟡 | Fidélité | **Dt-194 — R4-g : haut du fond F1 hors du relevé.** 58,012 au flanc commun, contre 56,2 + 1 **[M]** ; minimum 53,448 dedans. Cause [H] : la clé intérieure à 53 plus `arcature` 5,1 dépasse le relevé ; la tête intérieure C1-P est plus haute et plus large que celle de VLD (lobe 3,75 contre 2,7, Dt-167) ; le relevé du fond (`bottom.py`) peut ne pas atteindre le flanc commun | Relire `bottom.py` au flanc commun ; ne rien régler avant (R4-g est une prédiction) | 0,2 j |
| 🟢 | Robustesse / mesure | **Dt-195 — Seuil de chute des écoinçons (C17) : condition nécessaire, non suffisante.** La hauteur (0,04) borne le rayon inscrit par en haut seulement ; un vide de hauteur ≥ 0,04 mais plus mince que la grille n'est pas exclu par construction. Vérifié sur 405 cas (Dt-184), sur le relevé de survie et, par le relecteur de R4-4, sur 1 840 cas admis supplémentaires aux transitions de chute sur `colonnette`, sans trou perdu (`…\rev44\sweep.py`) ; pas prouvé. Le seuil et la règle de chute sont validés (D-28, 2026-12-20, §1.27) ; leur suffisance reste à établir | Critère sur le rayon inscrit ; **recommandation du relecteur (revue de R4-4)** : en ceinture du seuil, comparer dans `rose.pierre` le nombre de trous de la pierre au nombre de champs (`RegionInvalid` nommé) | 0,3 j |
| 🟢 | Convention | **Dt-196 (close le 2026-12-20) — Onglet à la pointe de l'arc brisé (C16).** Près de l'axe, la pierre de l'arcature est plus large que `arcature` (6 sommets exclus de R4-e) : au flanc commun, distance à la tête 5,239 contre 5,1 à n = 12 (+2,7 %), de +1,3 % à +4,0 % selon n et `arcature` ; sur l'axe, hors de l'anneau, +0,58 sur le décalage exact **[M]** (`…\rev44\miter.py`, forme close, §1.26) ; le décalage exact y mettrait un arc de rayon `arcature` autour de la pointe | Décision (D-29) ; l'arc rond est une pièce de plus dans `offsetChain`. **Close : l'onglet est retenu, D-29 validée par l'utilisateur le 2026-12-20** (§1.27) ; l'écart mesuré est celui de la convention C16 | — |
| 🟢 | Mesure | **Dt-197 — RF-15 contre les sommets tessellés de la tête extérieure.** Le point de tête le plus proche de l'origine est pris parmi les sommets (naissance ou T+), pas sur les arcs ; exact pour les têtes de C2 et de C1-P, où ce point est une extrémité, non démontré au-delà. La convention est validée (D-29, 2026-12-20, §1.27) ; la démonstration au-delà de C2 et de C1-P reste à faire | Distance analytique arc par arc | 0,1 j |
| 🟢 | Tests | **Dt-198 — Aides de test recopiées.** `turned`, `mirrored`, `xorArea`, `topology`, `perimeter` sont recopiés de `tu_cgarchi_gothic_rose_zones.cpp` dans `tu_cgarchi_gothic_rose_offset.cpp` | En-tête d'aides de test commun aux tests de la rose | 0,1 j |
| 🟢 | Mesure | **Dt-199 — R4-c non reformulé sous F1.** Les points de mi-zone de R4-c sont testés en F0 seulement ; sous F1 la zone extérieure est faite de paires | Ajouter les points de R4-c au test F1 sur G | 0,1 j |

### 4.14 Rose à zones au catalogue (2026-12-25)

La plage Dt-140 à Dt-199 est pleine : la numérotation reprend après Dt-254 de `debt_cgarchi.md`.

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟢 | Ergonomie | **Dt-255 — Bornes infaisables de la rose à zones.** Les autres réglages aux défauts, donnent un maillage vide et une erreur nommée **[M]** : Eye ratio 0 ou 0,45, Inner crown 0 ou 0,5, Member width 0,08 dans tous les cas ; Inner count 3, Lobe ratio 0,2 ou 0,5, Lobe spacing 0 avec la tête par défaut ; Outer floor 0 ou 0,5 en Arc. Eye ratio 0 ne donne donc pas une rose sans œil | Même règle que Dt-158 : l'erreur s'affiche dans maker, pas de borne dynamique | — |
| 🟢 | Ergonomie | **Dt-256 — Réglages sans effet affichés comme les autres.** Lobe ratio et Lobe spacing hors de la tête Trefoil on jambs, Arcature width en Arc, Outer floor en Offset. Écrit dans l'en-tête, invisible dans maker | Un état inactif des paramètres dans le panneau de maker | 0,5 j |
