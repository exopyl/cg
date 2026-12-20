# Exécution : grammaire `.grammar` de la tholos (temple rond de Vitruve)

Document d'exécution du plan de `tholos_grammar_feasibility.md` (piste B retenue par l'utilisateur le
2026-12-20). Il porte l'**état des jalons** (§1), les **décisions** (§2), le **registre des
conventions de grammaire** TH-n (§3), le **journal de prédictions** (§4) et le **journal
d'exécution** (§5 et suivants). La faisabilité garde l'analyse, les pistes et le plan ; ce document
garde ce qui a été décidé, fait, mesuré et consigné. Conventions géométriques :
`../../../classical_orders_implementation.md` §10.25. Dettes : `../../../debt_cgarchi.md` §13.

État lu : HEAD `2be0eb1` (« rose gothique par grammaire »), qu'un amend peut remplacer. Aucun commit :
l'utilisateur stage lui-même.

Statuts : **[V]** vérifié par lecture ou exécution ; **[M]** mesuré, avec l'instrument ; **[E]** estimé,
avec la méthode ; **[H]** hypothèse, avec ce qui la lèverait. Causes d'écart : liste fermée de la
discipline de conception (1 affirmation sur l'existant non vérifiée ; 2 instrument de mesure biaisé ;
3 hypothèse d'environnement ou d'outillage non vérifiée ; 4 structure de données conçue sans charge ;
5 critère d'acceptation non falsifiable ; 6 excès de pessimisme ; 7 mécanisme de vérification
neutralisé par le code).

Règles de chaque jalon (faisabilité §5) : passage par `developer`, puis par `/code-review` ; suites du
temple, de la colonne et de la rose vertes **sans modification** ; `git diff --stat
src/cgarchi/shape_grammar_core*` : 0 ligne.

## 1. État

| Jalon | État | Section |
|---|---|---|
| H0 | **fait** le 2026-12-20 (MSVC Release, preset `windows-perso` ; aucun code de production modifié) : décisions consignées (§2) ; documents ouverts ; R-T1, R-T2 et R-T3 levées par `test/tu_cgarchi_tholos_h0.cpp` (5 tests verts) ; revue : APPROVE avec réserves, 6 constats corrigés (§5.2) | §5 |
| H1 | **fait** le 2026-12-20 (MSVC Release ; aucune source existante modifiée) : `classical_revolve.{h,cpp}`, 23 tests ; critères (1) à (4) tenus, détecteurs vus rouges ; R-T5 levée ; revue : APPROVE avec réserves, 9 constats corrigés ; relecture du delta : **APPROVE**, 4 remarques basses en dette (Dt-207 à Dt-209) | §6 |
| H2 à H7 | à faire | — |

## 2. Décisions

Source de chaque ligne : **utilisateur, 2026-12-20** (piste B validée ; QH-1 et QH-2 choisies
explicitement au défaut ; QH-3 à QH-11 : « tous les défauts recommandés du §6 »).

| Réf. | Décision | Bloque | Source |
|---|---|---|---|
| — | Piste **B** : bibliothèque `tholos` et grammaire `tholos/v2`, coordonnées polaires calculées par la grammaire, rotation et translation en `double` par les terminaux, sur le modèle de la bibliothèque `rose` ; noyau inchangé. Piste A (rotation et `sin`/`cos` dans le noyau) différée | — | utilisateur, 2026-12-20 |
| QH-1 | **(a)** Colonne de Vignole ionique étirée à 10 d (élancement `55/49`) sous l'entablement ionique de Vitruve ×13/17. L'ionique de Vitruve (b) reste en remontée S-2 | H2 | utilisateur, 2026-12-20 |
| QH-2 | **(a')** Monoptère : 3 contremarches dont le bord du stylobate, 2 girons de `5/3 d` ; sol à `−3/2 d`, Ø au sol `16⅔ d`. Les options (b) et (c) restent accessibles par les paramètres `marches` et `giron` | H2 | utilisateur, 2026-12-20 |
| QH-3 | Volutes tournées vers l'extérieur : objet construit sur +Y, rotation `θ − 90°`, angle compté depuis +X en sens direct (RC-1, RC-5 de la rose). Porte du périptère à `−Y`, au milieu d'un entrecolonnement | H2 | utilisateur, 2026-12-20 |
| QH-4 | Face intérieure de l'entablement : coupe symétrique au monoptère ; dos plan sous le plafond au périptère | H3, H5 | utilisateur, 2026-12-20 |
| QH-5 | Coupole du monoptère : épaisseur `d` | H4 | utilisateur, 2026-12-20 |
| QH-6 | Porte IV.6 au MVP : baie à jambages parallèles et verticaux, sans chambranle ; rétrécissement, chambranle, hyperthyrum et vantaux en cible | H5 | utilisateur, 2026-12-20 |
| QH-7 | Corinthien de Vignole (chapiteau `7/6 d`, fût `8⅓ d`) ; fleuron de la coupole à la hauteur du chapiteau construit (ancre) | H6 | utilisateur, 2026-12-20 |
| QH-8 | Exposition par la CLI et le catalogue (`shape.classical.tholos`), en H7 ; `maker` hors plan | H7 | utilisateur, 2026-12-20 |
| QH-9 | Identifiants : grammaire `tholos/v2`, fichier `data/grammar_tholos.grammar`, bibliothèque `tholos` | H2 | utilisateur, 2026-12-20 |
| QH-10 | Une seule grammaire, à garde `type` (`monoptere`, `periptere`) | H2 | utilisateur, 2026-12-20 |
| QH-11 | Catalogue par une enveloppe dédiée (patron `ParameterizedGothicRose`) ; `ParameterizedGrammarShape` (Dt-142 de la rose) reste ouverte, la tholos en étant le second client constaté | H7 | utilisateur, 2026-12-20 |

## 3. Registre des conventions de grammaire (TH-n)

Conventions du langage et de la bibliothèque `tholos`, prises au jalon qui les construit. Les
conventions géométriques sont au §10.25 de `classical_orders_implementation.md`.

| # | Convention | Jalon | Source |
|---|---|---|---|
| TH-1 | Angles en `deg` dans la grammaire, comptés depuis +X en sens direct ; conversion par π / 180 et réduction par `std::fmod` dans le terminal, en `double` ; un seul arrondi `float`, au puits | H2 | QH-3 ; RC-1, RC-5 de la rose |
| TH-2 | Objet construit une seule fois sur l'axe +Y (`tholos.colonne -> co`), posé n fois par `tholos.pose(co) { rayon, angle }` avec la rotation `θ − 90°` ; tout repère autre que l'identité est refusé par le terminal de pose | H2 | QH-3 ; patron `rose.pose` |
| TH-3 | Révolution : N = plus petit multiple de `lcm(8, n)` ≥ N demandé, borné à [8, 65536] ; angles `2πk/N` depuis θ = 0, donc chaque axe de colonne `2πj/n` porte un sommet. Une phase d'un demi-entrecolonnement (porte à −Y, QH-3) demandera `lcm(8, 2n)` : à trancher en H2 ou H5 (n = 8 et n = 24 ne sont pas couverts par `lcm(8, n)`) | H1 | faisabilité §5, H1 ; revue H1 |
| TH-4 | Secteur `[θ0, θ1]`, 0 < θ1 − θ0 < 2π : M = `ceil(N (θ1 − θ0) / 2π)` segments égaux (à 1e-9 près), M ≥ 1 ; faces radiales = la section triangulée par oreilles, sans sommet ajouté | H1 | `classical_revolve.h` |
| TH-5 | Axe : un sommet à `r = 0` est un sommet unique du maillage ; `0 < r ≤ 1e-12 × boîte` est refusé (« écrire r = 0 »). Au tour complet, la section touche l'axe en au plus une chaîne d'exactement deux sommets (sommet seul, sommet d'axe entre deux sommets d'axe, et chaînes disjointes refusés) ; en secteur, les trois cas sont admis | H1 | revue H1 |
| TH-6 | Prédicats d'orientation à zone de doute `8 eps (|b−a||p−a| + m(|b−a|+|p−a|))`, m = plus grande coordonnée absolue : un cas douteux est refusé (repli, contact) ou tenu pour contenu (triangulation). Un repli réel plus fin qu'environ 1e-14 × arête, à coordonnées de l'ordre de 5, est refusé | H1 | revue H1 |

## 4. Journal de prédictions

Prédictions de la faisabilité (§5), reportées ici et complétées à chaque jalon.

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| H0 | Vignole ionique, élancement `55/49` : haut à `10 d` ± 1e-6 [R depuis le JSON, H sur le code] | `ComputeClassicalColumnLevels` | `top − 10 d = −4,023e-7` [M] ; chapiteau `d/3 + 2,48e-9` | critère tenu ; seconde source d'arrondi non prévue : `detail::LatheScale` (`parameterized_classical.cpp:233`) calcule `module / partsPerModule` en `float` (+7,45e-9 relatif) | 1 |
| H0 | `BuildEntablatureProfile` (Vitruve ionique) se construit [H] | test d'exécution | se construit ; ×13/17 : `½`, `3/8`, `13/42`, total `199/168` à 2e-16 près [M] | aucun | — |
| H1 | Volume = `k_N × V_Pappus` à 1e-5 relatif près | test, vu rouge sur N + 1 | écarts de −2,5e-8 à +1,0e-7 [M] (anneau, disque, quart de couronne, entablement ; 4 secteurs de la revue) ; N + 1 : −1,15e-4 ; invariance ≤ 8,4e-8 × R contre 2,67e-3 × R pour 2π/(N+1) | aucun ; marges ×100 (volume) et ×12 (invariance). Le rouge N + 1 ne discrimine que pour N ≲ 110 : à N = 384 (H3, H4), écart ≈ 2,3e-7 | — |
| H2 | 16 pièces au monoptère par défaut (3 marches, stylobate, 12 colonnes) | `sink.Parts ().size ()` | | | |
| H2 | Une dérivation de colonne imbriquée dans un terminal fonctionne [H, R-T3] | test | mesuré dès H0 par une bibliothèque de test `h0` : 3 colonnes égales au bit près à un appel isolé (ionique 17 080 faces, corinthien Light 98 936) ; limites et contexte englobants intacts [M] | levée plus tôt que prévu (la faisabilité la jugeait impossible sans `tholos`) | 6 |
| H3 | Sommet de l'entablement à `11,185 d` ± 1e-5 | cote lue sur le maillage | | | |
| H4 | Moins de 0,4 M faces pour le monoptère ionique à N = 384 [E] | `FaceCount ()` | | | |
| H5 | Rapport hauteur / diamètre intérieur de `2,02 ± 0,01` | cotes | | | |
| H7 | Les 12 assertions des 4 fichiers modifiés par la rose rougissent, et elles seules, dans `cggraph` [M sur `2be0eb1`] | `TU` | | | |

## 5. Jalon H0 : décisions et levée des réserves (2026-12-20)

Contenu (faisabilité §5) : réponses QH-1 à QH-11 (§2), ouverture des trois documents (ce document,
§10.25 de `classical_orders_implementation.md`, §13 de `debt_cgarchi.md`), mesures R-T1, R-T2 et R-T3.

Documents ouverts sans délégation (rédaction seule) ; mesures par l'agent `developer`.

### 5.1 Mesures (2026-12-20)

Fichier : `test/tu_cgarchi_tholos_h0.cpp`, suite `TEST_cgarchi_tholos_h0`, 5 tests ; ramassé par le
`file(GLOB … CONFIGURE_DEPENDS)` de `test/CMakeLists.txt` (aucune modification CMake). Build : preset
`windows-perso`, Release, cible `TU` ; exécution depuis la racine du dépôt (les suites du temple et de
la colonne lisent `./test/data`). `git diff --stat src/cgarchi/shape_grammar_core*` : 0 ligne [M].

- **R-T1 : levée.** Vignole ionique, `module = 0.5f` (d = 1), `slenderness = float(55/49)` :
  `top = 9,9999995976686442`, soit **−4,023e-7 d** ; `capitalTop − capitalBottom = d/3 + 2,48e-9` [M].
  Deux arrondis `float` se composent, au bit près (assertion à 1e-12) :
  - élancement : `float(55/49) − 55/49 = −5,84e-8`, soit −4,768e-7 d sur un fût de `49/6 d` (signe négatif, inconnu de la faisabilité) ;
  - échelle du tour : `module / partsPerModule` en `float` (`parameterized_classical.cpp:233`), +2⁻²⁷ relatif sur toutes les cotes (visible à élancement 1 : `top = 9,0000000670552254`). Dette Dt-204 étendue.
- **R-T2 : levée.** `BuildEntablatureProfile` accepte Vitruve ionique (`parties_par_D = 252`, blocs `architrave frise corniche`). Hauteurs brutes `17/26`, `51/104`, `17/42` D ; ×13/17 : `½`, `3/8`, `13/42`, total `199/168` d, écarts ≤ 1,7e-16 [M]. QH-1 n'est pas rouvert.
- **R-T3 : levée en H0** (prévue en H2). Une bibliothèque `h0` déclarée dans le test (`for i in 0 .. 2 : h0.colonne`) appelle `BuildClassicalColumnMesh` pendant la dérivation [M] :
  - les 3 pièces égalent en valeur un appel isolé (−0 et +0 confondus ; sommets, indices, décalages de faces), pour l'ionique de la tholos et un corinthien Light ;
  - les limites englobantes ne sont pas consommées par la dérivation imbriquée, et elles s'appliquent toujours : `terminalRuns = 2` refuse la 3ᵉ exécution avant qu'elle ait lieu (2 pièces) ; `faces = 3N − 1` laisse la 3ᵉ exécution tourner, puis refuse sa pièce (`limite`, 2 pièces) ;
  - le `std::any` du contexte englobant pointe toujours vers le contexte d'origine après `Derive`, avec ou sans faute ;
  - lecture [V] : `Derive` crée un `Deriver` local (`shape_grammar_core.cpp:763-773`), aucun état global mutable dans le noyau ; seul état mutable rencontré, le cache des poses de l'acanthe sous `std::mutex` (`classical_acanthus.cpp:798-812`), tenu pendant un calcul pur sans dérivation : pas d'interblocage par imbrication.
  - Vus rouges : contexte vérifié inversé ; limite d'exécutions à 3 ; limite de faces à 3N. Limite : un seul fil, concurrence non testée.

### 5.2 Revue (2026-12-20)

`code-reviewer` : **APPROVE avec réserves**, 0 critique, 0 majeur, 3 moyens, 3 mineurs ; tous corrigés par
`developer`, 5 tests verts.
- Moyen : l'échelle du tour était recopiée dans le test ; elle est lue par `detail::LatheScale`, ce qui vérifie les arrondis effectifs sans en figer la forme.
- Moyen : les limites n'étaient testées que dans un sens ; ajout de `rt3_the_outer_limits_still_bind_the_outer_derivation`.
- Moyen : le contexte englobant n'était pas relu après `Derive` ; il l'est, dans tous les cas R-T3.
- Mineurs : libellés « égal en valeur » (et test renommé `rt3_successive_column_builds_are_equal`), assertion de `capitalBottom` réécrite, traces lisibles.

## 6. Jalon H1 : primitive de révolution (2026-12-20)

Fichiers : `src/cgarchi/classical_revolve.{h,cpp}` (namespace `cgarchi::classical`), `test/tu_cgarchi_classical_revolve.cpp`
(suite `TEST_cgarchi_classical_revolve`, 23 tests). Sources et tests ramassés par les `file(GLOB … CONFIGURE_DEPENDS)` : aucune
modification CMake (un second `--build` est nécessaire pour compiler un nouveau fichier de test). Noyau : 0 ligne.

API : `RevolveSection (section, RevolveOptions { segments, columns, sector })` → `std::unique_ptr<Mesh>`, en `double`, sortie
par `MakeTriangleMesh` ; `RevolveSegments`, `RevolveSectorSegments`. Refus `std::invalid_argument` préfixés
« RevolveSection : ». Conventions TH-3 à TH-6 (§3). La section est ramenée au sens direct : faces sortantes quel que soit le
sens de parcours (volume signé positif, testé).

### 6.1 Critères de sortie

| Critère | Résultat |
|---|---|
| (1) `ValidateMesh` sans défaut (`expectedComponents = 1`) | rectangle, disque, quart de couronne, section d'entablement H0 (72 sommets, r ∈ [3,6137 ; 4,9974], `R_axe = 5 − 25/36`, coupe symétrique) ; secteurs ajoutés par la revue : entablement [0, π/2], polygone à sommet réflexe sur une diagonale, chaîne de 3 sommets d'axe, 2 chaînes disjointes [M] |
| (2) Volume à 1e-5 relatif, vu rouge sur N + 1 | prédictions écrites avant le build ; écarts ≤ 1,0e-7 ; rouge N + 1 asserté seulement si l'écart prédit `(2π)²/(3N³)` dépasse 10× la tolérance [M] |
| (3) Invariance à 1e-6 × R | ≤ 8,4e-8 × R ; rotation de 2π/(N+1) : 2,67e-3 × R, rouge permanent [M] |
| (4) Cas négatifs | `r < 0`, croisement de l'axe (motif distinct), section non simple (nœud papillon, sommet répété, repli exact ou douteux, contact douteux), `N < 8`, `N > 65536`, NaN, infini, aire nulle, arête nulle, secteur vide ou ≥ 2π, sommets d'axe (TH-5), sommet presque sur l'axe ; chaque détecteur vu rouge par mutation temporaire, restauration vérifiée par `cmp` |

R-T5 levée : les tolérances 1e-5 et 1e-6 tiennent en `float`, sans élargissement.

Écarts à la spécification : secteur de 2π exactement refusé (deux faces radiales confondues ; le tour complet se demande
sans secteur) ; refus de sommets d'axe et de sommet presque sur l'axe ajoutés (TH-5) ; borne de 65536 segments.

### 6.2 Revue (2026-12-20)

`code-reviewer` : **APPROVE avec réserves**, 0 critique, 0 majeur, 5 moyens, 4 bas. Corrigés par `developer` : sommet d'axe
non porté au tour complet ; cavité fermée (chaînes disjointes) ; prédicats exacts sur coordonnées inexactes (repli presque
colinéaire accepté) ; sommet presque sur l'axe (cas de la coupole H4 : `R cos(π/2) ≈ 1e-16`) ; triangulation non testée sur
section concave ; rouge N + 1 conditionnel ; `RevolveSectorSegments` sans contrôle. Le constat de phase (TH-3) est reporté à H2.

Constat en cours de correction [M] : la zone de doute proposée par la revue (`8 eps |b−a||c−b|`) laissait 2 faces dégénérées
sur le secteur d'entablement (trois sommets alignés par construction, bruit d'arrondi ≈ ulp(5) × arête). Le terme
`m (|b−a| + |p−a|)` et le choix de la meilleure oreille corrigent chacun le défaut (mutations : chacun suffit, aucun des deux
→ `degenerate_face ×2`).

Temps : environ 0,3 j d'agent contre 0,75 à 1,25 j estimés ; écart de cause 6 (`MakeTriangleMesh` et `ValidateMesh` prêts,
identité de volume exacte).

Relecture du delta (2026-12-20) : **APPROVE**, 0 critique, 0 majeur, 0 moyen, 4 bas. Zone de doute jugée correcte et
conservatrice, y compris sous contraction FMA (Orient du cas de test entre −2,2e-16 et −1,69e-16, seuil ≈ 1,4e-14). Les 4 remarques
basses sont inscrites en dette (`debt_cgarchi.md` §13.2, Dt-207 à Dt-209) ; aucune n'est rencontrée par les sections de la tholos
à ce jour.
