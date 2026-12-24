# Audit de dette technique — `src/cgmath`

- **Révision** : 2026-12-24, état de l'arbre de travail **après** les corrections du même jour (non commitées à la rédaction). **Audit d'origine** : 2026-12-01.
- **Périmètre** : `src/cgmath/` en entier (32 en-têtes, 23 sources, 5 400 + 4 989 lignes, `CMakeLists.txt`, `README.md`) et les tests `test/tu_cgmath_*.cpp` (32 fichiers, 7 371 lignes). Les consommateurs n'ont été lus que pour qualifier l'impact.
- **Méthode de la révision** : revérification des 20 entrées et des constats dans le code actuel ; lecture ligne à ligne des fichiers que l'audit d'origine n'avait que survolés ; sondes hors dépôt (MSVC, clang 21 et g++ 15.2) ; suite cgmath seule compilée sous g++ 15.2, une fois avec `--coverage`, une fois avec ASan + UBSan + LeakSanitizer. Les corrections ont ensuite été relues par une revue indépendante.
- **Méthode d'origine** : lecture des en-têtes et des sources, recherches d'usages, sondes sous g++ 15, temps de compilation d'en-tête par `g++ -fsyntax-only` (moyenne de 5 passes).
- **Trois axes** : Extensibilité (E), Maintenabilité (M, y compris testabilité), Performances (P).
- **Légende des statuts** :
  - **[V]** vérifié par lecture du code, avec `fichier:ligne` ;
  - **[M]** mesuré, l'instrument est nommé ici ou au §4 ;
  - **[H]** hypothèse, avec ce qui la confirmerait ;
  - **[E]** estimation, avec la méthode.
- Les estimations d'effort sont **[E]** : nombre de fonctions touchées × temps de réécriture + écriture des tests de non-régression, pour un développeur qui connaît le dépôt.
- Les numéros d'entrée sont **stables** : le code et d'autres documents les citent. Une entrée close garde son numéro.

---

## 1. Synthèse

1. **Le défaut mémoire atteignable en production est corrigé (n° 21)**, ainsi que tous les quick wins sauf le n° 20, qui demande d'abord une mesure. Aucune entrée 🔴 n'est ouverte.
2. **Trois corrections changent des résultats visibles.** Les maillages simplifiés diffèrent, même centrés (n° 22, 25). La courbure de Goldfeather apparaît sur des maillages fins où elle manquait (n° 21, 23). Les directions principales changent quand le repère local est presque aligné sur elles (n° 13).
3. **Ce qui reste est surtout structurel** : contrat d'intersection de rayon (n° 7), `Line`/`Segment`/Plücker (n° 8), conventions d'angle et de rangement (n° 9), générateurs aléatoires (n° 12), poids de `cgmath.h` (n° 4), cible CMake (n° 19), cercles confondus (n° 27).
4. **La couverture passe de 67,8 à 76,0 % des lignes** (**[M]**, gcov). `curve.cpp`, `linesegment.cpp` et `ray.cpp` restent à 0 % par les tests cgmath.

---

## 2. Tableau priorisé

Les priorités combinent la gravité (comportement faux ou indéfini > coût > style), l'exposition en production (appelant réel > code mort) et le rapport effort/gain. 🔴 haute, 🟡 moyenne, 🟢 basse, ✅ close.

| # | Priorité | Axe | Type | Problème | Recommandation | Effort estimé |
|---|---|---|---|---|---|---|
| 1 | ✅ | M / P | structurel | `TSquareMatrix` : dépassement de tas dans `operator+`, use-after-free via `operator+=`, fuite dans `alloc()` à dimension égale, constructeur de copie implicite superficiel. Appelée par sommet dans `DiffParamEvaluator_goldfeather.cpp:192` [M][V] | Stockage contigu `std::vector<TValue>` (n²) + règle de zéro ; `operator+` corrigé ; `SolveLinearSystem` en une seule LU ; tests de copie, d'affectation et d'`operator+` sous ASan — **Corrigé le 2026-12-01** : stockage contigu possédé par `std::vector`, `a`/`d`/`v` devenus des vues ; copie, affectation et déplacement profonds ; `operator+`/`+=` refaits ; `Set` réalloue proprement ; `SolveLinearSystem` en une seule LU (même déterminant) ; plus de tampon `result` perdu. 9 tests ajoutés (`tu_cgmath_tsquarematrix.cpp`). Restes : n° 21, 23 et 28. | 1 j [E] |
| 2 | ✅ | M | quick win | `CurveNURBS::basisFunction` : convention 0/0 → 1 au lieu de 0 ; Σ N = 5 et courbe fausse [M] | `a = b = 0` par défaut (`curve_nurbs.cpp:70`) ; tests : partition de l'unité, interpolation des extrémités, égalité avec la Bézier de mêmes points — **Corrigé le 2026-12-01** : `a = b = 0` ; le dernier nœud est rattaché au dernier intervalle non vide (sinon `eval(1)` restait faux) ; `normalizeKnots` ramène [premier, dernier] sur [0, 1] au lieu de diviser par la somme. 4 tests : partition de l'unité, extrémités, égalité avec la Bézier, normalisation. Reste : n° 29. | 2 h [E] |
| 3 | ✅ | M | quick win | `TQuaternion` : `slerp` permute x/y/z [M], ne prend pas le plus court chemin ; `get_axis_angle` reçoit l'axe par valeur [M] ; `Inverse()` mal formée [M] ; `GetInverse` divise par \|q\| au lieu de \|q\|² [V] | Corriger l'ordre de `Set`, inverser q si cosθ < 0, axe par référence, supprimer `Inverse()`, diviser par la norme au carré ; tests à t = 0,5 et sur des quaternions non unitaires — **Corrigé le 2026-12-01** : `slerp` (ordre des composantes, plus court chemin, cosθ borné, interpolation linéaire renormalisée aux petits angles), `get_axis_angle` (axe par référence, `const`, plus de normalisation en place), `GetInverse` (÷ |q|², quaternion nul → 0), `Inverse()` et le `friend` inexistant supprimés. 6 tests. Reste : n° 30. | 3 h [E] |
| 4 | 🟡 | P / E | structurel | `cgmath.h` (70 k lignes préprocessées, 0,7 s par UT) inclus par 32 fichiers dont `mesh.h` et `image.h` ; macros globales `MIN`, `MAX`, `ABS`, `CLAMP`, `SWAP`, `EPSILON`, `M_*` [M][V] | Inclure les en-têtes fins plutôt que le parapluie ; sortir `operator<<`/`>>` vers un `cgmath/io.h` (garder `<iosfwd>`) ; remplacer les macros par des `constexpr` et `std::` dans un espace de noms, migration progressive — **Corrigé le 2026-12-01** [M, g++ -E] : macros globales retirées (usages passés à `std::min/max/clamp/abs`, `FLT_EPSILON`, expression en clair), `M_*` toutes gardées ; `operator<<`/`>>` des 8 gabarits en gabarits sur le flux avec `<iosfwd>` (`TVector3.h` 48 173 → 23 010 lignes) ; `cgmath.h` remplacé par les en-têtes fins dans 15 en-têtes (`image.h` 70 297 → 33 729, `mesh.h` 73 382 → 54 763). Test d'hygiène `tu_cgmath_header_hygiene.cpp` (échec de compilation si une macro revient). Reste (2026-12-24) : `cgmath.h` pèse 48 583 lignes [M] ; 18 fichiers hors module et hors tests l'incluent encore, dont quatre en-têtes de cgmesh (`cgmesh.h`, `extract_planes.h`, `extrude_contours.h`, `geometric_primitives.h`) [V] ; découpage `cg::cgmath_text` non fait. | reste : 1 j [E] |
| 5 | ✅ | M | quick win | Filet de test incomplet. Le job `ci-linux-asan` (ASan + UBSan) existe, mais ne tourne qu'à la demande et avec `detect_leaks=0` : il n'aurait pas vu la fuite du n° 1 [V] `build.yml:93-176`. Plusieurs tests ne peuvent pas échouer sur le défaut qu'ils visent (§6) | Job court limité à cgmath, à chaque push, avec LeakSanitizer : la suite passe déjà sans aucun rapport (§6) [M]. Reprendre les tests non discriminants du §6 — **Corrigé le 2026-12-24** : job `ci-linux-cgmath-asan` (ASan, UBSan, LeakSanitizer) à chaque push sur `main` et chaque pull request, compilation directe sans CMake, environ 2 min. Commandes vérifiées dans un conteneur, pas encore sur GitHub. Tests non discriminants repris. | 1 j [E] |
| 6 | ✅ | M | quick win | `TVector4` : `TVector4(TValue)` ambigu [M], `-=`, `*=`, `/=` et `Clamp` renvoient une copie [M], opérateurs non `const` ; `TVector2` : `getAngle` sans garde → NaN, opérateurs non `const`, destructeur vide qui empêche la trivialité [V] | Aligner `TVector2`/`TVector4` sur `TVector3` (règle de zéro, `constexpr`, `const`, retour par référence) ; supprimer le constructeur à un argument ou le rendre `explicit` et distinct — **Corrigé le 2026-12-24** : règle de zéro, `const`, `constexpr`, retours par référence. `TVector4(scalaire)` est supprimé explicitement (`= delete`) : sinon un scalaire se convertirait en `TVector3`. | 3 h [E] |
| 7 | 🟡 | M / E | structurel | Contrat de `Geometry::GetIntersectionWith*` incohérent : `*_t` en longueur pour Sphere et Plane, en [0,1] pour Torus et Triangle ; codes -1 et 2 pour Triangle ; Plane parallèle → `t` infini ou NaN avec retour 1 ; borne `t1 = 100` codée en dur ; Torus sans boîte [V] | Struct de résultat unique (`std::optional<Hit>`), `t` en paramètre de rayon partout, borne de rayon passée par l'appelant ; tests par primitive : parallèle, rasant, intérieur | 1,5 j [E] (exposition faible : le lanceur de rayons n'est inclus que par un test) |
| 8 | 🟡 | M | structurel | `Line`/`Segment` : 12 méthodes réduites à `assert(0)` qui rendent 0 en Release ; distance entre droites parallèles = 0 ; `fit(Vector3d*)` ne fait rien ; `Segment` masque des méthodes non virtuelles d'une base à destructeur non virtuel ; pimpl Plücker sans usage en production [V] | Réduire à un type valeur `Line3f {p, d}` + fonctions libres ; supprimer Plücker (résultats faux, §4.7) et les bouchons ; migrer les 2 appelants (`extracted_line.cpp:122`, `regions_vertices.cpp:945`) | 1 j [E] |
| 9 | 🟡 | M | structurel | Conventions incohérentes : degrés (`TMatrix3`) contre radians (`TMatrix4`), ordre de rangement, noms de membres `m_matrix`/`m_Mat`/`m_data`, `get_matrix_rotation` rangée par lignes et dite « OpenGL » [V] | Fixer une convention (radians, (ligne, col.) logique), l'écrire dans le README, renommer en gardant des alias dépréciés ; `TMatrix3::SetRotation*` n'a aucun appelant de production ; le seul appel, `test/tu_cgmesh_raytracer.cpp:99`, passe `M_PI/2.` à une fonction en degrés [V] | 1 j [E] |
| 10 | ✅ | M | quick win | Gestion d'erreurs : `printf` vers stdout dans `TSquareMatrix` (LU, Gauss-Jordan, Jacobi), déterminant comparé à 0 exactement, division par 0 qui rend silencieusement le vecteur nul (`TVector*::operator/`) [V] | Codes de retour ou `bool` avec un seuil relatif ; plus d'E/S dans le noyau numérique ; documenter le comportement en cas de division par 0 — **Corrigé le 2026-12-24** : plus aucune E/S dans `TSquareMatrix`, solveurs à retour `bool`. La division par zéro des vecteurs est documentée, comportement inchangé. | 4 h [E] |
| 11 | ✅ | P / M | quick win | Bézier : `pow` ×2 par point de contrôle et par échantillon, et un degré > 20 donne un coefficient -1 accepté sans erreur ; NURBS : récursion de Cox-de Boor en O(2^p) par base [V] | De Casteljau ou Horner pour Bézier, refus explicite au-delà du degré 20 ; algorithme de de Boor pour NURBS — **Corrigé le 2026-12-24** : de Casteljau (tout degré) et de Boor. Écart avec l'ancien calcul : 3,9e-7 en relatif au plus [M]. | 4 h [E] |
| 12 | 🟡 | M / E | structurel | `random_generator` : code « Numerical Recipes » (licence non redistribuable [H]) et état `static` non réentrant, appelé par `mesh.cpp:2189` et `set_lines.cpp:58`, deux fonctions qu'aucune application n'appelle [V]. Réensemencer ne vide pas la valeur en réserve de `gasdev` (`random_generator.cpp:284`, en commentaire) : la même graine donne deux suites différentes [M] | Remplacer par `<random>` (`std::mt19937` + `std::normal_distribution`) avec un état passé en argument ; garder la reproductibilité par graine | 4 h [E] |
| 13 | ✅ | M | quick win | `TMatrix2::SolveEigensystem` : `-c / (d - λ)` avec λ = d → NaN pour une matrice triangulaire inférieure non symétrique [M] ; un appelant passe une matrice non symétrique, `surface_parametric.cpp:251-254` [V]. NaN si `eM = fL` et `gM ≠ fN` ; atteinte réelle [H], à confirmer sur un cylindre à paramétrisation oblique | Calculer chaque vecteur propre par la ligne non nulle de (A − λI) ; test sur une triangulaire — **Corrigé le 2026-12-24** : le vecteur propre vient de la ligne de plus grande norme de (A − λI). Corrige aussi un défaut non vu jusque-là : pour une matrice symétrique dont `b` n'est qu'un bruit d'arrondi (~1e-6), la direction était fausse de plus de 1° dans 79 % des cas [M]. Les évaluateurs de courbure y sont exposés. | 1 h [E] |
| 14 | ✅ | M | quick win | Code mort ou dangereux : `Makefile.static`/`.dynamic` (incluent un `../Makefile.inc` absent), `IDGenerator` (singleton jamais libéré, aucun appelant), `lineintersect_utils` (463 lignes, un seul appelant, lui-même mort : `lineimplpointdirection.cpp:242`), `ProfilePolyline` (0 appelant, règle de trois violée), courbes de démonstration (`Curve01`, …) [V] | Supprimer (`init_shortest_distance` avant `lineintersect_utils`, sinon la compilation casse), ou déplacer les courbes de démonstration vers les tests ; supprimer `ProfilePolyline` (le README l'annonce déjà) — **Corrigé le 2026-12-24** : Makefiles, `IDGenerator`, `ProfilePolyline`, `lineintersect_utils`, `init_shortest_distance` supprimés ; courbes de démonstration déplacées dans `tu_cgmesh_shapes.cpp`. `TCamera` reste (vecna). | 3 h [E] |
| 15 | ✅ | M | quick win | Avertissements g++ : 19 `-Wtemplate-id-cdtor` (TMatrix3 en plus de TVector4), 16 `-Wunused-parameter`, 2 `-Wmisleading-indentation`, 1 `-Wunused-variable`, 1 `-Wunknown-pragmas` [M] | Constructeurs sans `<TValue>` (TMatrix2/3, TSquareMatrix, TQuaternion, TVector4) ; `[[maybe_unused]]` ; accolades ; `#ifdef _MSC_VER` autour du `#pragma warning` — **Corrigé le 2026-12-24** : aucun avertissement g++ `-Wall -Wextra` sur les sources du module [M]. | 1 h [E] |
| 16 | ✅ | M / P | quick win | `common.cpp` : tris à bulles O(n²), `output_*` sans contrôle de `fopen` (n° 26), `sign(float)` appliquée à un déterminant `double` dans `orient2d` (passe sous le plus petit flottant pour \|det\| < ~1e-45) [V] | `std::sort`/`std::iota`, contrôle de `fopen`, `sign` générique ; déplacer les E/S de débogage hors du module — **Corrigé le 2026-12-24** : tris supprimés ; `quicksort_indices` par `std::sort`, ordre total (valeur, indice, NaN en dernier) ; `sign` générique. L'ordre des ex æquo change. | 2 h [E] |
| 17 | ✅ | M | quick win | `AABox()` contient l'origine (`AddVertex(0,0,0)`) ; `Triangle::SetVertex` ne fait que grossir la boîte ; `Sphere::Set*` réalloue la boîte sur le tas [V] | Boîte vide (±inf) par défaut ; recalcul depuis les 3 sommets ; `AABox` par valeur — **Corrigé le 2026-12-24** : `AABox()` vide (±inf) avec `empty()` ; `Triangle::SetVertex` recalcule la boîte ; boîte par valeur (`std::optional`) dans `Geometry`. | 2 h [E] |
| 18 | ✅ | M | quick win | `Font` : un objet déplacé déréférence un `m_impl` nul ; `capHeight()` écrit dans un objet `const` (course de données si partagé [H]) ; `font.h:18-21` parle d'un include PRIVATE qui n'existe pas [V] | Garder sur `m_impl`, `std::once_flag` ou calcul au chargement, corriger le commentaire — **Corrigé le 2026-12-24** : une police déplacée se comporte comme non chargée ; `capHeight` calculée au chargement. | 1 h [E] |
| 19 | 🟢 | E | structurel | CMake : `src/` entier en include PUBLIC (inclusions remontantes possibles), `install(TARGETS … DESTINATION .)` sans en-têtes, typographie (stb_truetype) liée à toute cible qui veut un vecteur [V] | Option ou sous-cible `cgmath_text` ; règle de dépendance vérifiée en CI (grep `#include <cg(mesh|img|archi)` dans cgmath) | 4 h [E] |
| 20 | 🟢 | P | quick win | `TVector3::operator[]` en ternaires imbriqués, `operator/` avec branche, coût réel [H]. La double LU est supprimée depuis le 2026-12-01 | Mesurer sur le raytracer ou sur goldfeather avant de toucher | 2 h [E] |
| 21 | ✅ | M | quick win | `ludcmp` indexe avec `imax` jamais initialisé quand une colonne ne donne que des NaN (matrice NaN ou nulle) : lecture et écriture hors tas [V] `TSquareMatrix.h:428, 453-467`. Atteint par le nœud Courbure, méthode Goldfeather ; plantage reproduit [M] (§4.1) | `imax = j` au départ de chaque colonne ; `ludcmp` rend `bool` et refuse une ligne nulle ou non finie ; Goldfeather écarte les sommets à normale nulle ; même contrôle pour `irow`/`icol` de `gaussj` ; tests sur matrices nulle et NaN — **Corrigé le 2026-12-24** : `ludcmp` et `gaussj` rendent `bool` et refusent valeurs non finies, lignes nulles et pivots négligeables ; Goldfeather écarte les sommets à normale nulle ou non finie. Sur 13 maillages (62 386 sommets), courbures identiques au bit près aux échelles ×1 et ×100 [M]. À ×0,01, 17 150 sommets reçoivent un tenseur qu'ils n'avaient pas. | 2 h [E] |
| 22 | ✅ | M | quick win | `plane_quadric` et `quadric_eval` multiplient des `float` avant conversion, alors que `quadric_t` est en `double` : l'erreur d'un sommet pris sur son plan atteint 0,40 à des coordonnées de ~1 000 [M] `quadric.cpp:23-32, 123-126`. Production : simplification de maillage (§4.10) | Convertir les opérandes en `double`. Les maillages simplifiés peuvent changer : revoir les tests de référence — **Corrigé le 2026-12-24** : opérandes en `double`. Tore translaté de 1 000, réduit de moitié : écart maximal de 0,177 à 0,009 [M]. **Les maillages simplifiés changent**, même centrés ; l'extraction tandem aussi. | 1 h [E] |
| 23 | ✅ | M | quick win | Une matrice singulière est « résolue » : `TINY` remplace le pivot nul. `[[1,2],[2,4]]` rend 1 avec x = (1e20, -5e19), et `GetInverse` rend `true` [M] `TSquareMatrix.h:468, 644, 372` | Seuil relatif sur le pivot, à faire avec le n° 21 — **Corrigé le 2026-12-24** : seuil relatif à la somme des termes dont le pivot est la différence. Reste : n° 37. | 1 h [E] |
| 24 | ✅ | M | quick win | Décodage UTF-8 : une séquence tronquée en fin de chaîne arrête la lecture et perd les caractères valides qui suivent ; « fée » en Latin-1 perd son dernier « e » [M], contre le contrat écrit `text_layout.cpp:13-14, 38-42`. Production : texte extrudé | `i++; continue;` au lieu de `break` ; adapter le test `a_truncated_sequence_does_not_loop` — **Corrigé le 2026-12-24** : un U+FFFD par octet invalide, reprise au suivant. | 30 min [E] |
| 25 | ✅ | M | quick win | `quadric_minimize_edge` : seuil absolu sur une grandeur qui varie comme le carré de la longueur d'arête. Pour une arête de 1e-4, repli sur le milieu au lieu de l'optimum [M] `quadric.cpp:141`. Et `quadric_minimize2` accepte un optimum éloigné de l'arête, sans la garde du chemin avec attributs (`simplification.cpp:750-763`) [V] | Seuil relatif à `\|d\|²·trace(A)`, matrice en `double` ; même garde de distance dans les deux chemins — **Corrigé le 2026-12-24** : seuil relatif, calcul en `double` ; distance maximale optionnelle, passée par `simplification.cpp` seulement. Reste : n° 37. | 2 h [E] |
| 26 | ✅ | M | quick win | `output_1array` plante si `fopen` échoue (dossier non inscriptible) [M] `common.cpp:94-100`. Appelée sans condition par `image_histogram.cpp:114`, `polygon2_matching.cpp:71-111`, `polygon2_signature.cpp:129-182`, qui déposent des `.dat` de débogage dans le dossier courant [V] | Contrôler `fopen`, puis retirer ces écritures des trois consommateurs — **Corrigé le 2026-12-24** : `fopen` contrôlé, écritures de débogage retirées des trois consommateurs. | 1 h [E] |
| 27 | 🟡 | M / E | structurel | `Circle::intersection` : des cercles confondus rendent 0 point, comme des cercles disjoints ; tangence externe sans tolérance ; seuils absolus (1e-12, 1e-24), ici et dans `segmentIntersection` [V] `geometry.cpp:141-142, 148, 155, 204-223`. Six appels dans `cgarchi/architecture_gothic_2d.cpp` | Distinguer « confondus » dans `IntersectionResult`, tolérance relative aux rayons. Risque : change des décisions du remplage gothique, à couvrir avant | 4 h [E] |
| 28 | ✅ | M / P | quick win | `TSquareMatrix`, restes : `operator*=` sans contrôle de dimension (lecture hors bornes [M], aucun appelant), `+=` qui ignore en silence une dimension différente, déplacement `noexcept` qui alloue, vues `a`/`d`/`v` publiques, `d` et `v` alloués même sans calcul propre [V] `TSquareMatrix.h:75-76, 127-134, 161-173, 193-212, 229-230` | Contrôler les dimensions, déplacer aussi les tables de lignes, rendre les vues privées, allouer `d`/`v` à la demande — **Corrigé le 2026-12-24** : dimensions contrôlées, déplacement sans allocation, vues privées, `d` et `v` alloués à la demande. `*=` et `+=` à dimensions différentes restent sans effet et sans signal, c'est documenté et testé. | 2 h [E] |
| 29 | ✅ | M | quick win | `CurveNURBS` (aucun appelant de production) : `setKnots` avant les points lit hors du vecteur, trop peu de nœuds donnent une récursion infinie [M] ; domaine supposé [0,1] et non [u_p, u_n] `curve_nurbs.cpp:20-25, 62-90, 116` | Valider dans `setKnots` et évaluer sur [u_p, u_n], ou supprimer la classe — **Corrigé le 2026-12-24** : validation dans `setKnots`, évaluation sur [u_p, u_n]. | 2 h [E] |
| 30 | ✅ | M | quick win | `TQuaternion`, restes : `squad` devenu discontinu depuis que `slerp` prend le plus court chemin (saut de 2,84 rad [M], ni appelant ni test) ; `Normalize` d'un quaternion nul → NaN ; `get_axis_angle` imprécis aux petits angles [M] ; opérateurs non `const` ou rendus par copie `TQuaternion.h:119-171, 245, 270-274, 321-330, 380-382` | Variante de `slerp` sans inversion pour `squad`, ou supprimer `squad` ; `atan2` ; aligner les opérateurs avec le n° 6 — **Corrigé le 2026-12-24** : `squad` supprimé (aucun appelant), `atan2`, `Normalize` d'un quaternion nul reste nul. | 2 h [E] |
| 31 | ✅ | M | quick win | Schwarze : `EQN_EPS = 1e-9` absolu. Au moins une racine manquée pour 19 % des quartiques à racines dans [-1, 1] et 91 % dans [-0,1, 0,1] [M] ; coefficient dominant nul → NaN [M] `polynomial_schwarze.cpp:38-39, 51, 86, 158`. Seul utilisateur : `Torus`, instancié uniquement par des tests [V] | Normaliser l'échelle des coefficients, seuils relatifs, une itération de Newton par racine ; déléguer au degré inférieur. 🔴 dès qu'un tore sert en production — **Corrigé le 2026-12-24** : mise à l'échelle, seuils relatifs, Newton. Racines manquées : 0 % à toutes les échelles du §4.10 [M] ; tore de rayon 0,01 : de 80,3 % à 0,12 % de contacts manqués [M]. | 3 h [E] |
| 32 | ✅ | M | quick win | Le cadrage existe en double : `OrbitCamera::Frame` et `SetFovY` n'ont pas d'appelant de production, et sinaia recopie la formule avec son propre champ `m_fFovy` (`sinaia/wxOpenGLCanvas.cpp:894-896`) [V]. Le test de `Frame` ne protège pas le cadrage réel | Une seule source pour l'angle de champ, un calcul de distance partagé — **Corrigé le 2026-12-24** : `OrbitCamera::FramingDistance`, partagée par `Frame` et sinaia ; `m_fFovy` supprimé. Cadrage identique au bit près sur 1e6 rayons (MSVC) [M]. | 2 h [E] |
| 33 | ✅ | M | quick win | `curve_kappatau` (tests seulement) : normale accumulée (`N += B × T`) au lieu d'être recalculée, écart de 0,63 sur une hélice de rayon 0,5 [M] ; `speed` rend 5 ou 10 au lieu de 9,42 [M] ; intégration dupliquée entre `eval` et `Export` `curve_kappatau.cpp:34-51, 73-90` | Supprimer avec les courbes de démonstration (n° 14), sinon corriger — **Corrigé le 2026-12-24** : `curve_kappatau` supprimé avec son test. | 2 h [E] |
| 34 | ✅ | M | quick win | Texte et caméra, contrats non tenus : séquences UTF-8 surlongues acceptées, `lineSpacing`/`letterSpacing` négatifs qui faussent l'emprise (non bornés par les nœuds cggraph), `SetDistance(NaN)` et boîte invalide acceptés par `OrbitCamera` [M] | Rejeter les surlongues, borner les espacements dans `text_layout`, filtrer les valeurs non finies — **Corrigé le 2026-12-24** : surlongues rejetées, espacements bornés, valeurs non finies ignorées. La largeur de ligne est l'extension maximale des glyphes, pas la position finale de la plume. | 2 h [E] |
| 35 | ✅ | M | quick win | Narration dans le code, contraire à `CLAUDE.md` (« Corrige le… », « L'ancienne version… ») [V] `TSquareMatrix.h:38-42, 636-638`, `TQuaternion.h:259-263`, `common.h:72-80`, `curve_nurbs.cpp:81-84` ; renvois périmés `TSquareMatrix.h:564`, `TQuaternion.h:409-410` | Garder la règle, retirer l'historique — **Corrigé le 2026-12-24** : historique retiré des commentaires. | 1 h [E] |
| 36 | 🟢 | M | quick win | Code resté sans appelant de production : `bernstein.*` (depuis de Casteljau), `CurveNURBS` et `IAnalyticCurve`, `output_1array` (appelée par `tu_cgimg_img.cpp` et `tu_cgmesh_he.cpp`) ; `test/data/curve.obj` n'a plus de lecteur [V] | Supprimer avec leurs tests, ou décider de les garder comme API | 1 h [E] |
| 37 | 🟢 | M | quick win | Seuils numériques restants. Pivot : une matrice singulière dont une ligne est une somme arrondie passe encore dans 8,5 % des 3×3 et 25 % des 7×7 [M] `TSquareMatrix.h:481`. `quadric_minimize` : seuil absolu, qui varie avec le nombre de plans cumulés [V] `quadric.cpp:85`. Inverses de `TMatrix2/3/4` : déterminant comparé à 0 exactement ; `IsUnit` : norme comparée à 1 exactement [V] | Seuils relatifs ; pour le pivot, un conditionnement estimé. Risque : refuser des systèmes aujourd'hui résolus | 4 h [E] |

Décompte : **🔴 0**, **🟡 6** (n° 4, 7, 8, 9, 12, 27), **🟢 4** (n° 19, 20, 36, 37), **✅ 27**. Pour les entrées closes, la colonne Problème décrit l'état d'avant correction, avec ses numéros de ligne d'alors.

**Ordre conseillé.** N° 8 d'abord : peu d'appelants, et la suppression de Plücker et de `Segment` allège le reste. Puis n° 12, sans effet sur les applications, et n° 27, à couvrir de tests avant d'y toucher. N° 7 et 9 ensuite.

**Vérification des corrections du 2026-12-24** [M] : build MSVC Release à neuf du commit `0e93e32` plus ces seules corrections (sinaia, cgarchi-cli et tests compris) ; suite `TU` 4 179 verts, 0 échec, 13 sautés, comme avant correction ; `TU_faults` 14 / 14 ; suite cgmath sous g++ 15.2 avec sanitizers, aucun rapport.

**Vérification des corrections du 2026-12-01** (à leur livraison) : MSVC (build complet), g++ 15 (`-fsyntax-only`), Emscripten (217 fichiers), suite `TU` 3 230 / 3 242 (12 SCAD ignorés), 20 tests ajoutés.

---

## 3. Vue d'ensemble de l'architecture

`cgmath` est la base de la chaîne `cgmath → cgimg → cgmesh → cgarchi/cgre/maker`. Le module ne dépend d'aucun autre module interne. Sa seule dépendance tierce est stb_truetype, incluse par chemin relatif (`font.cpp:22`). Le code se répartit en couches de générations différentes :

| Couche | Fichiers | Style | Consommateurs |
|---|---|---|---|
| Algèbre (gabarits, en-têtes seuls) | `TVector2/3/4.h`, `TMatrix2/3/4.h`, `TSquareMatrix.h`, `TQuaternion.h`, `StorageOrder.h` | mixte : `TVector3` et `TMatrix4` modernisés (`constexpr`, `static_assert` de disposition, règle de zéro) ; `TSquareMatrix` à stockage `std::vector` depuis le 2026-12-01, solveurs hérités (`printf`) ; `TVector2/4`, `TMatrix2`, `TQuaternion` hérités (non `const`) | tout le dépôt |
| Numérique façon C | `common.*`, `polynomial*.cpp`, `quadric.*`, `bernstein.*`, `random_generator.*`, `algebra_intersections.*` | fonctions libres, tableaux bruts, macros, code tiers (Graphics Gems, Numerical Recipes, GPG II) | cgmesh (quadriques, `gasdev`, `quicksort_indices`) |
| Géométrie 3D orientée objet | `geometry.*` (`Geometry`, `Plane`, `Sphere`, `Torus`, `Triangle`), `plane.cpp`, `aabox.*`, `ray.*` | hiérarchie virtuelle d'intersection de rayon, qui sert au raytracer de cgmesh ; `Mesh` en hérite | cgmesh (raytracer, `scene.cpp`) |
| Géométrie 2D valeur | `geometry.*` (`Circle`, `Ellipse`, `Arc`, `angularSegmentCount`) | moderne, documentée, en `double` | cgarchi (remplages gothiques) |
| Droites | `line.*`, `lineimpl*.cpp`, `linesegment.*` | pimpl à deux représentations (point-direction, Plücker), à moitié implémenté | cgmesh (2 sites) |
| Courbes | `icurve.h`, `curve*.{h,cpp}`, `bezier_flatten.*` | interface `ICurve` → `IAnalyticCurve` ; Bézier et NURBS ; aplatissement adaptatif moderne | cgimg, cgmesh (Bézier, aplatissement) |
| Caméras | `TCamera.h`, `orbit_camera.*`, `turntable.*` | `OrbitCamera` et `turntable` modernes et bien testés ; `TCamera` | cgre, maker, sinaia ; vecna pour `TCamera` |
| Typographie | `font.*`, `text_layout.*` | moderne (pimpl, déplacement seul, diagnostics) | cgmesh (texte extrudé), cggraph |
| Annulation | `context.h` | interface abstraite minimale, bien motivée | cgimg, cgmesh, cgre |

Points d'extension existants : `ICurve`/`IAnalyticCurve` (une nouvelle courbe n'a qu'à fournir `eval`), `Geometry` (une primitive traçable), `IGlyphMetrics` (substitut de police en test), `Context` (nouvelle façon d'annuler), `StorageOrder` (rangement de `TMatrix4`). Il n'y en a aucun pour les solveurs numériques (les signatures en tableaux bruts figent les types) ni pour les générateurs aléatoires (état `static`).

Couplages notables :
- `geometry.h` inclut `aabox.h`, qui déclare `Triangle` par anticipation pour lui offrir une méthode, et `aabox.cpp` inclut `geometry.h` : dépendance circulaire entre les deux composants, masquée par la déclaration anticipée [V] `geometry.h:8`, `aabox.h:5, 32-33`, `aabox.cpp:6`.
- `Geometry::GetMaterial` rend un `const void*` pour éviter de remonter vers cgmesh [V] `geometry.h:52`. Cela montre que l'interface de traçage de rayons appartient plutôt à cgmesh (cf. n° 7).
- `cgmath.h` agrège tout sauf `font.h`/`text_layout.h` ; 18 fichiers hors module et hors tests l'incluent encore [V] `cgmath.h:3-52`.

---

## 4. Détail technique par composant

> Les constats rattachés à une entrée close (✅ au §2) décrivent l'état **d'avant** correction : ils expliquent la correction, pas le code actuel, et leurs numéros de ligne sont ceux du commit `104faaa`.

### 4.1 `TSquareMatrix.h` (n° 1, 10, 21, 23, 28)

**Clos le 2026-12-01.** Dépassement de tas d'`operator+`, use-after-free d'`operator+=`, fuite à dimension égale, copie superficielle, double LU : le stockage est un `std::vector` contigu, `a`, `d` et `v` en sont des vues.

**Constats ouverts**
- **n° 21.** `imax` n'est écrit que si `dum >= big` [V] `TSquareMatrix.h:453-456`. Avec des NaN, la comparaison est toujours fausse ; une matrice nulle y mène aussi (`vv = 1/0`, puis inf × 0). `a[imax][k]` est alors lu et écrit [V] `:458-467`, et `indx[j]` reçoit la même valeur. Chemin de production : `cggraph/nodes/mesh/curvature.cpp:36` → `DiffParamEvaluator.cpp:236` → `DiffParamEvaluator_goldfeather.cpp:194`. **[M]** Disque plat fermé à deux nappes (8 sommets, 12 triangles), dont les normales de bord s'annulent : `heap-buffer-overflow TSquareMatrix.h:460` sous ASan, erreur de segmentation en `-O2`. MSVC le signale par C4701 (`audit_compilation.md:112`), ainsi que `irow`/`icol` de `gaussj` (`:523-544`), même schéma, non sondé.
- **n° 23.** Un pivot nul devient `TINY` (1e-20) [V] `:468` : le test `if (!det)` [V] `:644` ne se déclenche presque jamais. Goldfeather prendrait alors des valeurs aberrantes pour des courbures au lieu d'écarter le sommet [H], à confirmer sur un voisinage dégénéré.
- **n° 10.** `ludcmp`, `gaussj` et `jacobi` écrivent sur stdout et continuent [V] `:438, 532, 541, 747`.
- **n° 28.** Contrôles de dimension, déplacement `noexcept` qui alloue, vues publiques. L'allocation de `d` et `v` pour chaque matrice coûte plusieurs allocations par sommet dans Goldfeather [V] ; effet sur le temps [H].
- La méthode LU écrase `right`, Gauss-Jordan non [V] `:620` : contrat différent selon la méthode. Le commentaire « The matrix is modified » [V] `:632` est faux depuis la réécriture. `#define TINY` et `ROTATE` restent au milieu de la classe [V] `:424, 668`.

### 4.2 `TQuaternion.h` (n° 3, 9, 15, 30)

**Clos le 2026-12-01.** Ordre des composantes et plus court chemin de `slerp`, axe rendu par référence, `GetInverse` par |q|², `Inverse()` et `friend` supprimés.

**Constats ouverts**
- Le constructeur par défaut met tout à 0, alors que le commentaire de `Set` annonce `(0,0,0,1)` [V] `TQuaternion.h:20-23, 97`. `IsUnit` compare la norme à 1 exactement [V] `:219-222`. `squad` prend `float` quel que soit `TValue` [V] `:321`.
- `get_matrix_rotation` range **par lignes** et se dit « OpenGL format » [V] `:343-366` ; lue en colonnes, la matrice est la rotation inverse [M]. Trois consommateurs la recopient par lignes, correctement (`orientation_curvatures.cpp:188`, `orientation_edges.cpp:199`, `orientation_edges2.cpp:192`) : **corriger le commentaire, pas le rangement**.
- **n° 30.** `squad` réutilise `slerp`, qui inverse désormais q au besoin : la courbe peut sauter. **[M]** 2,84 rad entre deux pas de 1e-3 sur un cas construit, contre 0,007 avant. `get_axis_angle` rend un axe de norme 2e-4 et un angle nul pour une rotation de 4e-4 rad [M].

**Impact.** Les autres usages de cgmesh se limitent au constructeur axe-angle et à `rotate` (`lsystem.cpp`, `DiffParamEvaluator_goldfeather.cpp`) sur des quaternions unitaires [V] : les restes sont latents.

### 4.3 `TVector2.h`, `TVector3.h`, `TVector4.h` (n° 6, 4, 20)

**Constats**
- `TVector3` est la référence moderne : `constexpr`, `noexcept`, trivialement copiable, disposition vérifiée par `static_assert` [V] `TVector3.h:339-344`.
- `TVector4` déclare deux constructeurs viables à un argument, `TVector4(TValue _x = 0, …)` et `TVector4(TValue xyzw)` [V] `TVector4.h:12, 17`. **[M]** g++ : `call of overloaded 'TVector4(float)' is ambiguous`.
- `TVector4::operator-=`, `*=`, `/=` et `Clamp` renvoient `TVector4<TValue>` par valeur [V] `TVector4.h:122, 131, 140, 149`. **[M]** sonde : `(v -= w) -= w` donne `x = 0` au lieu de -1. `operator+`, `-`, `*` et `/` ne sont pas `const` [V] `TVector4.h:93-111`. Le constructeur de copie et l'affectation sont écrits à la main [V] `:22-28, 75-82`.
- `TVector2` déclare `~TVector2() {}`, ce qui supprime la trivialité de copie et le déplacement implicite ; le fichier le reconnaît [V] `TVector2.h:18, 265-267`. `operator*` et `operator/` ne sont pas `const` [V] `:43, 49, 54`. `getAngle` n'a ni garde de dénominateur nul ni borne de `acos`, contrairement à `TVector3::getAngle` [V] `TVector2.h:193-197` contre `TVector3.h:292-302`.
- Clos : les trois en-têtes n'incluent plus que `<iosfwd>` ; `TVector3.h` est passé de 48 173 à 23 010 lignes préprocessées [M].
- `TVector3` offre trois façons d'écrire un produit scalaire (`operator*`, `DotProduct` membre, `DotProduct` statique) et trois pour le produit vectoriel (`^`, `CrossProduct` à un ou deux arguments) [V] `TVector3.h:47-51, 188-198, 200-236`. `Vector3` et `Vector3f` sont deux alias du même type [V] `:346-349`.
- `operator/(0)` rend le vecteur nul, et `operator/=(0)` ne fait rien, sans signal [V] `TVector3.h:53-56, 100-110` ; même chose dans `TVector2` et `TVector4`.
- `TVector3::operator[]` est en ternaires imbriqués et un indice hors bornes est rabattu sur z [V] `TVector3.h:128-131`. Effet sur le code généré en boucle à indice variable : [H], à vérifier par l'assembleur d'une boucle de `planeBoxOverlap` (`aabox.cpp:108-130`).

**Correction.** Aligner `TVector2`/`TVector4` sur le modèle `TVector3`. Déprécier les doublons de produit scalaire et vectoriel sans les supprimer d'emblée : `DotProduct` a 79 occurrences hors module et `CrossProduct` 27 [M] grep, formes membre et statique confondues, opérateurs `*` et `^` non comptés.

### 4.4 `TMatrix2.h`, `TMatrix3.h`, `TMatrix4.h` (n° 9, 13, 15)

**Constats**
- Conventions : `TMatrix3::SetRotation*` prennent des **degrés** [V] `TMatrix3.h:187, 225`, et `TMatrix4::SetRotateX/Y/Z` des **radians** [V] `TMatrix4.h:114-142`. `TMatrix3` est rangée par lignes (`m_Mat[3][3]` public), `TMatrix4` par colonnes par défaut (`m_data[16]` privé), et `TMatrix2` utilise `m_matrix` [V] `TMatrix3.h:687`, `TMatrix4.h:26, 403`, `TMatrix2.h:353`. Les paramètres du constructeur de `TMatrix3` s'appellent `m0, m3, m6` en première ligne, un nommage de rangement par colonnes pour un stockage par lignes [V] `TMatrix3.h:36-45`.
- `TMatrix2::SolveEigensystem` : quand b = 0 et c ≠ 0, le second vecteur vaut `(1, -c/(d − λ₂))` avec λ₂ = d [V] `TMatrix2.h:326-333`. **[M]** sonde sur `[[2,0],[1,1]]` : `e2 = (0, -nan)`. Les évaluateurs `DiffParamEvaluator_*.cpp` passent des matrices symétriques, mais `surface_parametric.cpp:251-254` passe `(lG−fM, eM−fL ; gM−fN, eN−fM)`, non symétrique [V] : NaN si `eM = fL` et `gM ≠ fN`. Atteinte sur une surface réelle [H].
- `TMatrix2::TransformPoint` et `TransformVector` sont identiques [V] `TMatrix2.h:161-180`. Il reste un bloc commenté [V] `:190-204`.
- `TMatrix3::SetRotation` ne fait rien, sans le signaler, si l'axe est quasi nul [V] `:193-194`. `SetScale` n'efface pas les termes hors diagonale [V] `:271-276`. `SolveEigensystem` renvoie `int` mais est documentée en booléen [V] `:640-642`. `decreasingsort` a un paramètre `subd` inutilisé [M] g++.
- `TMatrix4` se dit « modernized for C++20 » alors que le projet est en C++17 [V] `TMatrix4.h:14`. La macro `TMATRIX4_CGMATH_NEW_API` est un reliquat de migration [V] `:424`. Les inversions comparent le déterminant à 0 exactement [V] `TMatrix2.h:236`, `TMatrix3.h:390`, `TMatrix4.h:278`.
- `-Wtemplate-id-cdtor` : g++ le signale sur `TMatrix3.h:26, 31, 37` [M] en plus de `TVector4.h`. Même forme, non compilée par un `.cpp` du module donc non vue par g++ ici : `TMatrix2.h:25, 30, 35, 46`, `TSquareMatrix.h:95, 100, 109, 126`, `TQuaternion.h:21, 27, 33, 79, 90` [V].

**Correction.** Fixer une convention unique (radians partout, accès logique (ligne, colonne)) et la documenter dans le README. Ajouter `SetRotationRad` en dépréciant la version en degrés : `TMatrix3::SetRotation*` n'a aucun appelant de production [V], la migration est donc peu risquée. Supprimer le doublon `TransformVector`. *Risque* : changer l'unité d'un appel existant sans le renommer casserait les appelants sans erreur de compilation, d'où un renommage.

### 4.5 `curve_nurbs.*`, `curve_bezier.*`, `bernstein.*`, `curve.*`, `curve_kappatau.*` (n° 2, 11, 14, 29, 33)

**Constats**
- Clos le 2026-12-01 : convention 0/0 de `basisFunction`, extrémités et normalisation des nœuds.
- **n° 29.** `setKnots` appelée avant les points lit hors du vecteur ; trop peu de nœuds donnent un degré négatif et une récursion infinie [M] `curve_nurbs.cpp:20-25, 62-90`. `eval` suppose [0, 1] alors que le domaine est [u_p, u_n] : faux sur un vecteur uniforme non serré [M]. Seuil absolu de 1e-5 sur la somme des poids [V] `:116`.
- **n° 33.** `CurveKappaTau` fait `N += B × T` au lieu de `N = B × T` [V] `curve_kappatau.cpp:46-48, 86-88`. **[M]** Hélice κ = τ = 1 : écart maximal de 0,63 pour un rayon de 0,5, et 0,22 une fois la normale recalculée (reste dû au schéma d'Euler). `eval` avance par pas entiers de 0,01 : `speed` et `frenetFrame` hérités sont inexploitables [M]. La longueur totale `3 × 3,14` est figée dans le `.cpp` [V] `:8`.
- Récursion naïve : 2^p appels par fonction de base, n bases par `eval`, donc O(n·2^p) par point [V] `curve_nurbs.cpp:62-90`. L'algorithme de de Boor est en O(p²).
- `CurveNURBS` n'a aucun appelant de production [V] grep. `dumpAllBasisFunctions` écrit `output.txt` dans le répertoire courant [V] `curve_nurbs.cpp:161`.
- Bézier : deux `pow` par point de contrôle et par évaluation [V] `curve_bezier.cpp:27`, `bernstein.cpp:53`. Au-delà du degré 20, `binomialCoefficient` rend -1 [V] `bernstein.cpp:44`, et `eval` l'utilise sans contrôle : la courbe est fausse sans signal.
- `IAnalyticCurve::Export`, `CurveKappaTau::Export` et `CurveBezier::export_interpolated` écrivent des fichiers depuis un module de calcul [V] `curve.cpp:126-128`, `curve_kappatau.cpp:62`, `curve_bezier.cpp:86`. `Curve01`, `CurveHelical` et `CurveWindingLineOnTorus` ne servent qu'aux tests (`tu_cgmesh_shapes.cpp`) [V] grep.

**Correction.** n° 11 : de Casteljau pour Bézier (pas de table de binômes, stable à tout degré) et de Boor pour NURBS. Sortir les `Export` vers cgmesh (I/O) ou les tests.

### 4.6 `geometry.*`, `plane.cpp`, `aabox.*`, `ray.*` (n° 7, 17, 27)

**Constats**
- Exposition : le lanceur de rayons (`raytracer.h`, `scene.h`) n'est inclus que par un test [V] grep. Les trois premiers constats sont donc latents.
- Sémantique de `*_t`, pour les seules variantes segment (`WithRay` rend partout un paramètre de rayon) : `Sphere` et `Plane` normalisent la direction du segment (t en longueur) [V] `geometry.cpp:565-575`, `plane.cpp:191-201`, alors que `Torus` et `Triangle` ne la normalisent pas (t dans [0,1]) [V] `geometry.cpp:638-644, 713-719`.
- Codes de retour : `Triangle` rend -1 (dégénéré) et 2 (coplanaire) [V] `geometry.cpp:662, 671`. Les variantes segment stockent ce retour dans un `unsigned int`, et `Sphere`/`Plane` testent `res && …`.
- `Plane::GetIntersectionWithRay` divise par n·d sans garde : un rayon parallèle donne t infini ou NaN, `t < 0` est faux et la fonction rend 1 [V] `plane.cpp:175-177`. `Sphere` divise par q, qui peut être nul (b = 0 et disc = 0) [V] `geometry.cpp:530`. La normale de `Sphere` n'est pas normalisée, celle de `Torus` l'est [V] `geometry.cpp:558-560, 634`.
- `Geometry::GetIntersectionBboxWithRay` borne le rayon à `t ∈ (0, 100)` en dur [V] `geometry.cpp:92`, et `Mesh` recopie la même borne [V] `cgmesh/mesh.cpp:2375`. Un objet à plus de 100 unités est éliminé : une sphère à z = 200 a sa boîte refusée alors que le rayon touche à t = 199 [M]. `Torus` n'a pas de boîte, donc aucun élagage [V] `geometry.h:340-348`.
- `AABox()` appelle `AddVertex(0,0,0)` sur des coins déjà nuls : la boîte par défaut contient l'origine [V] `aabox.h:9`. Aucun appelant de production n'utilise ce constructeur [V] grep. `Triangle::SetVertex` agrandit la boîte sans jamais la recalculer [V] `geometry.h:374-381`. `Sphere::SetCenter`/`SetRadius` réallouent la boîte par `make_unique` [V] `geometry.h:305, 313, 319`.
- `Ray()` laisse `sign` non initialisé, et le constructeur de copie est écrit à la main [V] `ray.h:6, 25-31`. `AABox::intersection(Triangle&)` prend une référence non `const` [V] `aabox.h:33`. Il y a une dépendance circulaire `aabox` ↔ `geometry` (§3).
- `Plane::fitting` divise par n sans garde pour n = 0 et ignore le retour de `SolveEigensystem` [V] `plane.cpp:121-123, 143`. Les méthodes de `Plane` ne sont pas `const` [V] `geometry.h:75-83`.
- **n° 27.** `Circle::intersection` rend 0 point pour des cercles confondus, comme pour des cercles disjoints [V] `geometry.cpp:141-142` : un recouvrement d'arcs passe inaperçu. La tangence externe est testée sans tolérance (`d > rsum`) [V] `:148`, et les seuils 1e-12 et 1e-24 sont absolus [V] `:141, 204-223`. `cgarchi` l'appelle six fois (`architecture_gothic_2d.cpp:28, 417, 606-608, 680`) ; `gothic_microarchitecture_implementation.md` (§ réutilisation et Q7) l'écarte pour ces raisons.
- Le reste des 2D (`Circle`, `Ellipse`, `Arc`) est propre, documenté et testé (63 tests) [V].
- g++ signale `-Wmisleading-indentation` à `geometry.cpp:661, 705` [M] : l'indentation y mélange espaces et tabulations.

**Correction.** Définir un contrat unique : `struct Hit { float t; Vector3f p, n; }` et `std::optional<Hit> intersect(const Ray&, float tmin, float tmax) const`, avec t paramètre de rayon partout. Passer la borne par l'appelant (le raytracer connaît sa scène). *Compromis* : c'est une interface virtuelle implémentée par `Mesh` dans cgmesh, à migrer en même temps. L'alternative à moindre coût consiste à documenter le contrat actuel et à corriger le seul cas de `Plane` parallèle (quick win, 30 min [E]).

### 4.7 `line.*`, `lineimpl*.cpp`, `linesegment.*`, `lineintersect_utils.*` (n° 8, 14)

**Constats**
- Bouchons : `LineImplPointDirection::get_position_with` et `distance_with(Vector3f&)` [V] `lineimplpointdirection.cpp:159-163, 193-205` ; `LineImplPluecker::distance_with` (×2), `closest_point`, `init_shortest_distance`, `projection_on_oxy` [V] `lineimplpluecker.cpp:245-277` ; `Segment::closest_point`, `closest_position` [V] `linesegment.cpp:99-111`. En Release, `assert(0)` disparaît et la fonction rend 0. `Segment::distance_with(Vector3f&)` rend 0 sans même un `assert` [V] `linesegment.cpp:91-95`.
- `distance_with(Line&)` normalise n = d₁ × d₂. Pour des droites parallèles, n = 0 et `Normalize` le laisse nul, donc la distance vaut 0 [V] `lineimplpointdirection.cpp:181-189` et `TVector3.h:159-176`. Le transtypage C `(LineImplPointDirection*)line.m_lineImpl` suppose le type, avec un `assert` comme seule garde [V] `:172, 177-178`.
- `Line::fit(Vector3d*, int)` ne fait rien [V] `line.cpp:115-120`. `Line::Line` laisse `m_lineImpl` non initialisé pour un type inconnu [V] `line.cpp:17-19`.
- `Segment` hérite publiquement de `Line`, dont le destructeur n'est pas virtuel, et masque des méthodes non virtuelles de même nom (`init_shortest_distance`, `distance_with`, `closest_point`) [V] `line.h:165`, `linesegment.h:6-32`. Un appel par `Line&` exécute donc la version droite.
- `lineintersect_utils` (Graphics Gems II, 463 lignes) n'a qu'un appelant, `LineImplPointDirection::init_shortest_distance` (`lineimplpointdirection.cpp:242`), lui-même jamais appelé, et aucun test [V] ; `line.h:10` l'inclut. Il passe `epsilon` là où le paramètre attend `epsilon_squared` [V] `lineintersect_utils.cpp:116, 126, 148, 189` (peut-être hérité de la source d'origine [H]). Son `#pragma warning(disable:4514)` déclenche `-Wunknown-pragmas` sous g++ [M] `:41`.
- Plücker rend des résultats faux [M] : `fit(Line**)` accumule ses sommes mais la résolution est en commentaire, la droite ne change jamais (`lineimplpluecker.cpp:91-154`) ; la normalisation porte sur les 6 coordonnées (`:53-60`), donc la direction n'est plus unitaire hors de l'origine et `is_colinear_with` rend faux pour deux représentations d'une même droite. En Release, `get_position_with` (`:217-220`) transtype une ligne point-direction en Plücker sans garde [V].
- `Segment` déclare `init_shortest_distance` et `distance_with(Segment&)` sans les définir [V] `linesegment.h:12, 30` : erreur de lien au premier usage. Les paramètres de `closest_point` sont inversés entre `.h:32` et `.cpp:99` [V].
- Appelants de production : `extracted_line.cpp:122` et `regions_vertices.cpp:945` (`new Line`) [V].

**Correction.** Remplacer par un type valeur (point, direction) et des fonctions libres testées (distance point-droite, droite-droite avec cas parallèle, ajustement par ACP). Supprimer Plücker, `Segment` et `lineintersect_utils` après avoir migré les deux appelants. *Risque* : faible, l'API est petite et peu utilisée.

### 4.8 `common.*` (n° 4, 14, 16, 26)

**Constats**
- Clos le 2026-12-01 : macros globales retirées, `M_*` toutes gardées ; `tu_cgmath_header_hygiene.cpp` échoue à la compilation si une macro revient.
- `IDGenerator` : singleton créé par `new` statique, jamais libéré, sans aucun appelant [V] `common.h:125-138`, `common.cpp:222`. `rsq` se dit « SSE » mais calcule `1/sqrt` [V] `common.h:118-123`. L'astuce `NAN` lit un `unsigned long[2]` par un `float*` (aliasing strict) [V] `common.h:153-158` ; elle n'est active que si `NAN` n'est pas défini, ce qui n'arrive pas sous un MSVC moderne [H].
- `sort` et `sort_2arrays` sont des tris à bulles O(n²) [V] `common.cpp:190-219` ; `sort_2arrays` n'a qu'un appel, en commentaire (`polygon2_zabrodsky.cpp:75`). `quicksort_indices` est utilisé en production sur des tableaux par sommet (`regions_vertices.cpp:1024, 1067`, `…belyaev.cpp:208, 236`) [V] ; son pivot médian évite le pire cas trié, la profondeur reste non bornée [H]. `convolution` est en O(n²) avec un `malloc` rendu à l'appelant [V] `common.cpp:26-38`. `output_1array`/`output_2array` ne vérifient pas `fopen` [V] `common.cpp:94-108` : erreur de segmentation si l'ouverture échoue [M] (n° 26). Seuls des tests ont été vus appeler `equalize_bezier` ; les deux autres consommateurs sont `polygon2_matching.cpp` et `polygon2_signature.cpp`.
- `sign(float)` est appelée sur un déterminant `double` dans `orient2d`. Une valeur non nulle sous ~1,4e-45 devient 0 et les points sont déclarés colinéaires [V] `algebra_intersections.cpp:27`, `common.h:82`. Impact pratique négligeable aux échelles du dépôt [H].

**Correction.** Supprimer `IDGenerator` et les tris à bulles. Réécrire `quicksort_indices` avec `std::iota` et `std::sort`, en gardant la signature `malloc` tant que les appelants font `free`.

### 4.9 `cgmath.h`, en-têtes et build (n° 4, 15, 19)

**Mesures du 2026-12-01, avant correction** (WSL g++ 15, `-std=gnu++17 -fsyntax-only`, moyenne de 5 passes) [M] :

| Fichier d'essai | Lignes préprocessées | Temps |
|---|---|---|
| `struct V{float x,y,z;};` | — | 13 ms |
| `#include <cmath>` | 21 247 | 224 ms |
| `#include <iostream>` | 36 931 | — |
| `#include "cgmath/TVector3.h"` | 48 173, puis 23 010 au 2026-12-24 | — |
| `#include "cgmath/cgmath.h"` | 70 065, puis 54 440 au 2026-12-24 | 695 ms (non remesuré) |

Au 2026-12-24, 18 fichiers hors module et hors tests incluent `cgmath.h` [V] : 13 sources et 4 en-têtes sous `src/`, dont `cgmesh.h`, plus `sinaia/wxOpenGLCanvas.cpp`. `mesh.h`, `image.h`, `bvh.h` et `octree.h` ne l'incluent plus. Le gain total d'un découpage est [H] : à mesurer par `ninja -d stats` ou ClangBuildAnalyzer avant et après.

**Autres constats.** Les avertissements g++ sont mesurés : 19 `-Wtemplate-id-cdtor`, 16 `-Wunused-parameter`, 2 `-Wmisleading-indentation`, 1 `-Wunused-variable` (`lineimplpluecker.cpp:146`), 1 `-Wunknown-pragmas` [M]. Ces comptes g++ sont identiques au 2026-12-24 [M]. MSVC `/W4` : 142 avertissements pour cgmath, dont 116 C4244 [M] `audit_compilation.md:66, 77`. `Makefile.static` et `Makefile.dynamic` incluent `../Makefile.inc`, absent [V] `Makefile.static:1`. `install(TARGETS cgmath DESTINATION .)` installe la bibliothèque à la racine du préfixe, sans en-têtes [V] `CMakeLists.txt:40`. Le commentaire `font.h:18-21` évoque un include PRIVATE `extern/` que `CMakeLists.txt:10-11` dit inexistant (inclusion relative). Rien n'empêche cgmath d'inclure un module supérieur (`src/` est exposé entier) [V] `CMakeLists.txt:21-22`, ce que le README signale aussi.

**Correction.** Remplacer `cgmath.h` par les en-têtes fins dans les quatre en-têtes de cgmesh restants, puis dans les sources. Ensuite, en option, une sous-cible `cg::cgmath_text` (font, text_layout, stb) pour ne lier stb que là où il sert. Un test CI d'inclusion interdite (grep) garantirait le sens unique des dépendances.

### 4.10 `random_generator.*`, `polynomial*.cpp`, `quadric.*`, `algebra_intersections.*` (n° 12, 16, 22, 25, 31)

- `random_generator.h:2-6` cite Numerical Recipes. Le code de NR est sous licence restrictive et non redistribuable [H] : c'est une question juridique, à trancher par le propriétaire du dépôt. L'état est `static` dans chaque générateur [V] `random_generator.cpp:99-100, 157-159, 206-208, 280-281`. Deux sites appellent `gasdev` [V] : `Mesh::add_gaussian_noise` (`mesh.cpp:2189`), appelée par un seul test, et `Cset_lines::apply_gaussian_noise` (`set_lines.cpp:58`), jamais appelée. Le remplacement par `<random>` ne change donc aucune application. Les trois tirages sont des arguments d'un même appel, d'ordre d'évaluation non spécifié : x, y et z peuvent être permutés entre compilateurs [H]. `ran0` et `ran3` rendent parfois exactement 1,0 [M]. Moyennes et variances conformes sur 400 000 tirages [M].
- Deux familles de solveurs polynomiaux : `polynomial2/3_*` en `float`, sans appelant de production, et Schwarze en `double`, utilisé par `Torus`, que seuls des tests instancient [V] grep. `polynomial2_find_roots` divise par a sans garde [V] `polynomial.cpp:17-18, 23`. Pour un discriminant nul, `polynomial3_find_roots` rend 2 et remplit 3 racines [V] `polynomial.cpp:77-83`. La formule quadratique naïve souffre d'annulation [V] `polynomial.cpp:17-18`.
- `quadric.h` définit `plane_t` (`float[4]`) en parallèle de la classe `Plane` [V] `quadric.h:6`. Le seuil `fabs(fdet) <= FLT_EPSILON` [V] `quadric.cpp:80` ne dépend pas de l'échelle du maillage : les plans ont une normale unitaire dans les deux appelants. Il n'écarte que les zones quasi planes.
- **n° 22.** `plane_quadric` et `quadric_eval` calculent en `float` [V] `quadric.cpp:23-32, 123-126`. Erreur maximale pour un sommet pris sur son plan, qui devrait coûter 0 [M] (MSVC `/O2`) :

  | Coordonnées | Actuel | Produits en `double` |
  |---|---|---|
  | ~10 | 3,8e-5 | 3,8e-12 |
  | ~100 | 4,0e-3 | 3,9e-10 |
  | ~1 000 | 0,40 | 3,1e-8 |
  | ~10 000 | 41 | 3,8e-6 |

  Ce coût ordonne les contractions et se compare à `max_error` (`simplification.cpp:541`). `surface_implicit_tandem.cpp:200` ne retient une arête que si l'erreur est ≤ 1,2e-7, bien en dessous de ce bruit. Dégradation visible [H] : simplifier un même modèle centré, puis translaté de 1 000.
- **n° 25.** `quadric_minimize_edge` compare `2·dᵀAd` à `FLT_EPSILON` [V] `quadric.cpp:141`. **[M]** Plan unitaire, arête de 1e-4 : position 0,5 au lieu de 0,25. Chemin sans garde de distance : ~3 % des optima à plus d'une longueur d'arête, 0,01 % à plus de quatre [M] (tirages sur plaques quasi planes) ; `normal_would_flip` en rejette sans doute une partie [H].
- **n° 31.** Racines manquées par Schwarze, 100 000 quartiques à quatre racines réelles [M] : 0,57 % pour des racines dans [-3, 3], 19 % dans [-1, 1], 91 % dans [-0,1, 0,1]. Abaisser `EQN_EPS` ne suffit pas aux petites échelles : il faut normaliser. Pour un `Torus` de rayon 0,01, 81 % des contacts sont manqués.
- `line_ellipse_intersection` (ellipse centre et rayons) double la classe `Ellipse` (foyers) [V] `algebra_intersections.cpp:124`, `geometry.h:176`.

### 4.11 `font.*`, `text_layout.*`, `bezier_flatten.*`, `orbit_camera.*`, `turntable.*`, `context.h`, `TCamera.h` (n° 18, 24, 32, 34)

Ces composants sont récents, documentés et bien testés (24 + 18 + 8 + 14 + 6 tests) [V]. Restes :
- `Font` déplacé : `m_impl` est nul et `isValid()` le déréférence [V] `font.cpp:145-146, 258`. `capHeight()` mémorise sa valeur en écrivant dans un objet logiquement `const` [V] `font.cpp:272-297`. Si une `Font` était partagée entre fils, ce serait une course de données [H] : aucun partage constaté.
- `TCamera` est utilisée par vecna (`vecna/src/Core/Application.cpp:24`) [V] : ne pas la supprimer. Elle fait doublon avec `OrbitCamera` sur la matrice de vue ; documenter laquelle choisir.
- **n° 24, 34.** `text_layout.cpp` : troncature en fin de chaîne (`:38-42`) ; `C0 8A` décodé en saut de ligne [M] ; `lineSpacing = -1` donne une emprise de hauteur nulle [M]. L'IHM borne ces valeurs, pas les nœuds cggraph (`text_contours.cpp:88-89`, `extrude_text.cpp:79-80`) [V].
- **n° 32.** Cadrage recopié par sinaia au lieu d'`OrbitCamera::Frame`.
- `turntable.cpp` : relu ligne à ligne, aucun défaut.
- `bezier_flatten.cpp` : sain. Le critère est environ quatre fois plus strict que `tol` (écart réel : 9 à 24 % de `tol` [M]) ; un seuil à `4·tol` donnerait environ deux fois moins de segments. Choix à trancher, pas défaut : l'identité avec l'ancien import SVG est voulue.
- `context.h` est exemplaire : contrat minimal, justification écrite [V].

---

## 5. Résidus de la migration C → `TVector3`/`TMatrix3`

La migration est terminée. Résidus constatés dans le périmètre [V] :
- `Sphere` stocke son centre en `float m_vCenter[3]` et expose `SetCenter(float[3])` [V] `geometry.h:300, 330`.
- `point_triangle_distance2` prend des `const float*` [V] `geometry.h:15-16`. Ses appelants passent des `Vector3f` par la conversion implicite vers `TValue*`, ce qui est valide grâce au `static_assert` de disposition.
- `quadric_t` et `plane_t` sont des tableaux C [V] `quadric.h:6-8`. `TMatrix4::SetLookAt` prend des `const TValue*` [V] `TMatrix4.h:148`.
- Les conversions implicites `operator TValue*()` des vecteurs et quaternions sont conservées volontairement (une soixantaine de sites, `TVector3.h:332-338`). C'est un compromis assumé, pas une dette à corriger d'urgence.

---

## 6. Tests et couverture

**Mesures du 2026-12-24, après correction [M]**
- Suite `TU` complète (MSVC Release) : 4 179 verts, 0 échec, 13 sautés, dont 12 tests d'import OpenSCAD.
- Suite cgmath seule sous g++ 15.2, ASan + UBSan + LeakSanitizer : 426 verts, 1 sauté (aucune police `.ttc` disponible), **aucun rapport**.
- Couverture de lignes (gcov, `-O0`) : **2 856 / 3 760, soit 76,0 %** (67,8 % avant).

| Couverture | Fichiers |
|---|---|
| 0 % | `curve.cpp`, `linesegment.cpp`, `ray.cpp` |
| 35 à 56 % | `aabox.cpp` 35, `lineimplpluecker.cpp` 46, `plane.cpp` 48, `lineimplpointdirection.cpp` 48, `line.cpp` 50, `common.cpp` 55, `curve_bezier.cpp` 56 |
| 61 à 80 % | `geometry.cpp` 61, `algebra_intersections.cpp` 62, `random_generator.cpp` 69, `curve_nurbs.cpp` 71, `quadric.cpp` 80 |
| ≥ 89 % | tous les autres |

Limites : les tests cgmesh, cgimg et cgarchi, qui exercent aussi ce module, ne sont pas comptés. Les méthodes de gabarit jamais instanciées n'apparaissent pas, donc les pourcentages des en-têtes sont surestimés.

**Tests qui ne peuvent pas échouer sur le défaut visé [V]**
- `tu_cgmath_line.cpp` : deux tests vérifient que la droite est finie après un `fit` Plücker qui ne la modifie pas, un autre ne teste Plücker que par l'origine. À traiter avec le n° 8.
- `tu_cgmath_random_generator.cpp:44-56` : `Ran1Deterministic` est sous `#if 0`. À traiter avec le n° 12.

La table suivante donne, par composant, les zones sans test et la qualité observée à la lecture.

| Composant | Tests qui l'exercent | Zones critiques sans test | Qualité observée |
|---|---|---|---|
| `TVector2/3/4.h` | `tu_cgmath_TVector2` (17), `TVector3` (11), `TVector4` (6) | — | Correcte |
| `TMatrix2.h` | `tu_cgmath_tmatrix2` (8) | valeurs propres doubles | Correcte |
| `TMatrix3.h` | `tu_cgmath_tmatrix3` (6), indirectement `tu_cgmath_plane` | `SetRotation*` (unité), `SolveEigensystem` non convergent | Correcte sur les cas nominaux |
| `TMatrix4.h`, `TCamera.h` | `tu_cgmath_matrix4` (29), `tu_cgmath_tcamera` (24) | — | Bonne : propriétés `A·A⁻¹`, conventions Vulkan et GL |
| `TSquareMatrix.h` | `tu_cgmath_tsquarematrix` (26), `tu_cgmesh_goldfeather_degenerate` | matrices singulières arrondies (n° 37) | Bonne |
| `TQuaternion.h` | `tu_cgmath_TQuaternion` (39) | — | Bonne |
| `geometry.*` 2D (`Circle`, `Ellipse`, `Arc`) | `tu_cgmath_circle` (22), `ellipse` (18), `arc` (23) | — | Bonne : cas limites, tolérances, sens |
| `geometry.*` 3D, `plane.cpp` | `tu_cgmath_sphere` (5), `plane` (2), `triangle` (2), `aabox` (4) ; `tu_cgmesh_raytracer` (4) | rayon parallèle au plan, Torus (aucun test direct), segments (sémantique de t), borne 100 | Faible : nominal seulement |
| `line.*`, `lineimpl*` | `tu_cgmath_line` (7) | droites parallèles, conversion Plücker hors de l'origine, `Segment` | Faible |
| `linesegment.*` | **aucun** | tout | — |
| `common.*` | `tu_cgmath_common` (8) | `convolution` | Correcte |
| `algebra_intersections.*` | `tu_cgmath_intersections` (4) | segments colinéaires, extrémités partagées (code 3) | Faible |
| `polynomial*.cpp` | `tu_cgmath_polynomial` (11), `polynomial_schwarze` (12) | famille `polynomial2/3_*` à a = 0 | Bonne pour Schwarze |
| `quadric.*` | `tu_cgmath_quadric` (16) | cumul de nombreux plans (n° 37) | Correcte |
| `bernstein.*`, `curve_bezier.*` | `tu_cgmath_bernstein` (4), `curve_bezier` (14) | `eval_on_x` | Correcte |
| `curve_nurbs.*` | `tu_cgmath_curve_nurbs` (21) | — | Bonne |
| `curve.*` | `tu_cgmesh_shapes` | `frenetFrame`, `speed` | Faible |
| `random_generator.*` | `tu_cgmath_random_generator` (11) | réentrance, réensemencement, variances, branches de rejet | Moyenne |
| `bezier_flatten.*`, `text_layout.*`, `font.*` | 8, 22, 25 | tabulation, BOM | Bonne |
| `orbit_camera.*`, `turntable.*` | 16, 6 | — | Bonne : invariants (pivot sur l'axe de vue) |
| `context.h` | indirect, cgmesh/cgimg | — | — |

**Tests à ajouter en priorité**
1. `Circle::intersection` : cercles confondus, tangents à 1e-9 près, grandes et petites échelles (préalable au n° 27).
2. Intersections de primitives : rayon parallèle, rasant, origine intérieure (préalable au n° 7).
3. `Line` : droites parallèles, ajustement sur des points connus (préalable au n° 8).

---

## 7. Non couvert par cet audit

- **Couverture par les autres suites** (cgmesh, cgimg, cgarchi) et couverture de branches : non mesurées.
- **Effet du n° 13 sur une surface réelle** : non vérifié ; mesuré sur des matrices isolées.
- **Rendu visuel** des maillages simplifiés et du cadrage de sinaia après correction : non contrôlé à l'œil.
- **Goldfeather** (relève de `debt_cgmesh.md`), vu sans être corrigé : résultat qui ne suit pas l'échelle du modèle, sommet écarté par le seuil absolu `kappa1 > 1.0`, et système mal conditionné à valence 3 avec des arêtes de 1e-4 (19 à 27 % de solutions acceptées mais fausses [M]).
- **Performance à l'exécution** : aucune mesure. Le n° 20 reste [H]. Seule mesure : une cubique de Bézier passe de 206 à 33 ns par point (g++ `-O2`, une passe, machine chargée) [M].
- **Temps de compilation** après les corrections du n° 4 : non remesurés ; seul le nombre de lignes préprocessées l'est.
- **« Aucun appelant »** : établi par recherche textuelle, aveugle aux macros et aux indirections.
- **Emscripten, vecna, sulina** : non recompilés après les corrections. Le nouveau job CI n'a pas tourné sur GitHub.
- **Question de licence** de Numerical Recipes et de Graphics Gems : signalée, non tranchée (relève du propriétaire du dépôt).
- **Consommateurs** (cgmesh, cgimg, cgarchi, maker, sinaia, vecna) : lus seulement pour qualifier l'impact, pas audités.
