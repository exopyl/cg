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
| H2 | **fait** le 2026-12-20 ; revue : **APPROVE avec réserves**, M1 et B1 à B3 traités (§7.5) ; M2 corrigé le 2026-12-20 sur décision de l'utilisateur, par l'objet anneau (§7.7) ; relecture du delta : APPROVE avec réserves, M-1 (grille), M-2 et B-1 à B-5 traités, contrôle entre anneaux laissé en dette Dt-217 sur décision de l'utilisateur (§7.9) (MSVC Release, preset `windows-perso`) : bibliothèque `tholos` (`shape_grammar_tholos.{h,cpp}`), grammaire `tholos/v2` embarquée et enregistrée dans `cgarchi-cli grammar`, 21 tests ; critères (1) à (5) tenus, détecteurs vus rouges ; R-T6 confirmée ; écart de prédiction sur `rayonHaut` (§4, §7.2) | §7 |
| H3 | **fait** le 2026-12-20 ; revue : **APPROVE avec réserves**, 4 constats bas traités (§8.7) (MSVC Release, preset `windows-perso`) : section `TholosEntablatureSection` (`classical_tholos.{h,cpp}`), terminal `tholos.entablement(an, face) { segments }`, règle `Entablement` de `tholos/v2`, 12 tests et 1 désactivé (`TEST_cgarchi_tholos_entablature`) ; critères (1) à (5) tenus, le (2) dans le plan de chaque axe (entre deux sommets de la grille, le haut du fût dépasse la corde extérieure d'au plus `rayonHaut h²/8`, 1,38e-5 d à N = 384 [M]) ; détecteurs vus rouges sauf cinq branches inaccessibles avec les données livrées (Dt-219) ; détecteur TH-14 ajouté à la clôture, le critère (1) ne distinguant pas à d = 1 un pied à `10 d` d'un pied sur l'ancre (§8.4) | §8 |
| H4 | **fait** le 2026-12-21 (MSVC Release, preset `windows-perso`), **fin du MVP** : terminal `tholos.coupole(en)`, entablement lié (`-> en`, ancres `sommet`, `dessusInterieur`, `dessusExterieur`), règles `Autel`, `Couverture`, `Socle`, `Fleuron` de `tholos/v2` ; conventions TH-15 à TH-19, TO-6, TO-9, TO-10 ; 23 pièces au défaut, 422 304 faces ; suite `TEST_cgarchi_tholos_couverture` (12 tests) ; critères (1) à (4) tenus, S-4 vérifié (appui, refus hors de la corniche) ; 25 mutations, toutes rouges sauf D9, dont la conception était fausse (révolution tournée d'un demi-pas, invariante par C_n) : détecteur de grille TH-16 ajouté. Écart de prédiction : moins de 0,4 M faces prédit par la faisabilité, 0,422 M mesuré (Dt-221). **Revue : APPROVE avec réserves** (0 critique, 0 majeur, 2 moyens, 3 bas, 1 note), **constats traités** le 2026-12-21 (§9.9) : refus de la coupole au-delà de 2²⁴ faces avant construction, borne effective `segments ≤ 3936` au défaut ; pied du socle enfoncé sous la coupole facettée, testé sur le maillage à N = 64 et 384 ; refus de grille de la coupole testé ; suite à 13 tests | §9 |
| H5 | **fait** le 2026-12-21 (MSVC Release, preset `windows-perso`) : périptère par gardes de règles (TH-20, remplace TH-12), mur à baie `tholos.mur` (`TholosWallMesh`, maillage dédié, jambages parallèles, genre 1), tambour `tholos.tambour`, objet `appui` partagé (TH-22), dos plan de l'entablement construit (TO-5), plafond et toit par `tholos.revolution` ; conventions TH-20 à TH-24, TO-11 ; 31 pièces au défaut, 554 264 faces (prédites au chiffre près) ; monoptère identique à l'octet ; suite `TEST_cgarchi_tholos_periptere` (16 tests), 3 assertions de H2 et H3 remplacées (refus du périptère et du dos plan) ; critères (2) à (5) tenus ; **critère (1) non tenable tel qu'écrit** : déambulatoire `47/18 = 2,6111 d` et non `2,625 d` (plinthe de Vignole, TO-1 ; prédit avant le build ; Dt-227) ; 35 mutations, toutes rouges (M10 rouge sur le seul compte de faces au premier passage : détecteur direct ajouté). À confirmer par l'utilisateur : paramètres à sentinelle (Dt-226) ; déambulatoire `47/18 d` accepté le 2026-12-21 (Dt-227 close). **Revue : REQUEST CHANGES** (1 HIGH, 1 MEDIUM, 2 LOW), **constats traités** le 2026-12-21 (§10.9) : épaisseur de la coupole exacte (la coupole était refusée pour 6,7 % des `d`), refus du mur qui entre dans son appui, bornes de contact au `double` près, baie sous la résolution `float` en Dt-220 ; **relecture du delta : APPROVE avec réserves**, refus du mur rapporté au polygone intérieur de l'appui (apothème exacte d'un appui mur) et commentaire corrigé ; suite à 21 tests, `TU` 4 009 tests, 0 échec ; **revue du correctif d'appui : APPROVE avec réserves** (1 MEDIUM, 3 LOW), traitée le 2026-12-21 : l'apothème publiée par un tambour est bornée par celle de son appui (mur sur tambour), pénétration mesurée sur maillage pour un appui de révolution, clés de rapport renommées ; suite à 22 tests, `TU` 4 010 tests, 0 échec ; GLB par défaut identiques à l'octet | §10 |
| H6 | **fait** le 2026-12-21 (MSVC Release, preset `windows-perso`), **piédestaux séparés compris** (second passage) : corinthien de Vignole contrôlé (colonne `10 d`, chapiteau `7/6 d`, entablement rapporté à son haut du fût) ; nombre de colonnes 8, 10, 12 / 20, 24 (vide entre fûts mesuré) ; référence de la coupole marches comprises (paramètre `referenceCoupole`) : **demi-ellipsoïde** au monoptère (`8,33 d`, sur la corniche) et au périptère (`74/9 = 8,22 d` sur le tambour de `4 d`, `12,22 d` au-dessus de la corniche), toutes deux sur décision de l'utilisateur (Dt-224, Dt-233 (a)) ; frise sculptée (paramètre `frise`, `+d/4`) ; montée centrale par `marches = 0` ; **piédestaux séparés** (paramètre `piedestaux`, terminal `tholos.piedestal`, cote de pied de l'anneau ; cubes de `25/18 d` tournés vers le centre, hauts de `2 d`, sur décision de l'utilisateur, Dt-232) ; conventions TH-25 à TH-30, TO-12 à TO-15 ; suite `TEST_cgarchi_tholos_variantes` (16 tests, matrice de 32 dérivations) ; mesures **égales aux prédictions à l'arrondi `float` près, sauf la marge du socle du premier passage (−0,4 %, cause 2, §11.5)**, que le second passage prédit exactement en rejouant les sommets en `float` ; R-T4 : Light ×20 2 191 384 faces, Heavy ×20 7 269 784 ; GLB par défaut des deux types et des deux ordres identiques à l'octet ; décisions de l'utilisateur du 2026-12-21 consignées (Dt-222, Dt-224, Dt-225, Dt-226, Dt-228, Dt-232, Dt-233 (a) closes). **Revue : APPROVE avec réserves** (1 MEDIUM, 4 LOW), constats traités le 2026-12-21 (§11.9) : clôture de Dt-224 mise en cohérence, refus de l'intrados aplati, test des défauts renommé, écart du socle consigné, cas c/a maximal ajouté ; **revue du second passage : APPROVE** (2 LOW de commentaire, corrigés) | §11 |
| H7 | **fait** le 2026-12-21 (MSVC Release, preset `windows-perso`) ; **revue : APPROVE avec réserves** (2 MEDIUM, 4 LOW), **constats traités le 2026-12-22** (§12.10) : tholos exclue de la page « Cinq ordres » de `maker` (Dt-240 close, décision utilisateur) ; noms et unité de l'enveloppe gardés (Dt-242 close, décision utilisateur), coût de la construction qui dérive scindé en Dt-243 ; réel non fini remis à son défaut ; écriture des réels formulée « plus court `%.<p>g` » (exception des puissances de 2 en TH-32) ; contrôle de la CLI lancé dans un répertoire vide ; suite à 9 tests, `TU` complet 4 035 tests, 0 échec. Premier passage : **fait établi de la CLI** : `grammar tholos/v2` était déjà résolu (identifiant complet, comme `rose-roue/v2`) ; `tholos` seul est un chemin de fichier (« lecture impossible », comme `rose`), d'où le constat de la revue de H6 ; CLI non modifiée, README corrigé, contrôle `check_tholos_commands.py` (7 contrôles, Dt-215 close). **Catalogue** : enveloppe dédiée `ParameterizedTholos` (QH-11), `shape.classical.tholos`, dix paramètres de la grammaire (TH-31), réels au plus court décimal (TH-32) : **GLB de l'enveloppe aux défauts identiques à l'octet à ceux de la CLI** (4 configurations, md5 inchangés) ; note `ShapeNotes` ; READMEs. **`cggraph`** : 12 assertions rouges dans 8 tests de 4 fichiers, **exactement les sites prédits** ; tests mis à jour (12 éditions). Suite `TEST_cgarchi_tholos_catalog` (8 tests, 1 désactivé) ; 18 mutations, toutes rouges. `TU` complet : 4 034 tests, 4 021 réussis, 0 échec, 13 ignorés, 54 désactivés, comme prédit. Écart : une cote de contrôle du test (cause 1, §12.6). `MAKER_EXPECTED_SHAPES` 31 → 32 | §12 |

## 2. Décisions

Source de chaque ligne : **utilisateur, 2026-12-20** (piste B validée ; QH-1 et QH-2 choisies
explicitement au défaut ; QH-3 à QH-11 : « tous les défauts recommandés du §6 ») ; lignes `Dt-` :
**utilisateur, 2026-12-21** (réponses aux questions de clôture de H4 et H5, avant H6, puis aux
questions de la revue de H6 : Dt-233 (a), Dt-232) ; Dt-240 et Dt-242 : **utilisateur, 2026-12-22** (réponses aux
questions de la revue de H7).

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
| Dt-227 | Déambulatoire du périptère `47/18 d` accepté (plinthe de Vignole) ; mur gardé à `5 d – 6 d` | H5 | utilisateur, 2026-12-21 |
| Dt-225 | Socle (« pyramide ») à **`d/3` fixe** dans tous les ordres : la fiche §9.6 ne change que le fleuron au corinthien ; le fleuron reste lu sur l'ancre `hauteurChapiteau` | H6 | utilisateur, 2026-12-21 |
| Dt-222 | Giron des marches de l'autel **gardé à `5/12 d`** (Perrault : 4 cercles au tiers), sous le minimum `d` de III.4.4 | H6 | utilisateur, 2026-12-21 |
| Dt-224 | Variante « coupole de `8,33 d` » en **demi-ellipsoïde** : base au rayon permis (dessus de la corniche, contrôle d'appui TH-16 / S-4 conservé), hauteur imposée `8,33 d` (et `12,22 d` pour l'autre variante si elle s'applique) ; grille TH-3, C_n, épaisseur et refus `N² > limite` conservés | H6 | utilisateur, 2026-12-21 |
| Dt-233 (a) | Périptère, référence marches comprises (`12,22 d` au-dessus de la corniche) : **demi-ellipsoïde posée sur le tambour de `4 d`**, haute de `74/9 = 8,2222 d`, comme au monoptère ; le tambour n'est pas haussé. Épaisseur normale non uniforme de la coque (Dt-233 (b)) : gardée, documentée | H6 | utilisateur, 2026-12-21 |
| Dt-232 | **Piédestaux séparés à construire** : cubes **faces tournées vers le centre** (une face normale au rayon, comme les plinthes et l'entablement) et non « en biais » (S-6) ; largeur **élargie à la plinthe de Vignole, `25/18 d`**, et non le `1⅜ d` de la fiche. Hauteur et position : fiche §9.6 (`2 d`, `D_ext` aux faces extérieures) ; le reste en convention (TH-30) | H6 | utilisateur, 2026-12-21 |
| Dt-226 | Paramètres `colonnes` et `giron` à 0 = valeur de la fiche pour le type (TH-20) : **gardés** | — | utilisateur, 2026-12-21 |
| Dt-228 | Plafond du portique plein, pas d'autel au périptère (TH-23) : **gardés** | — | utilisateur, 2026-12-21 |
| Dt-240 | Tholos **exclue** de la page « Cinq ordres » de `maker` (`EXCLUDED_SHAPES` de `maker/web/js/pages/orders.js`, à côté de « Greek Temple ») : la page n'affiche pas le motif d'un refus | H7 | utilisateur, 2026-12-22 |
| Dt-242 | Surface de l'enveloppe **gardée** : nom « Tholos », paramètres en anglais (`Type`, `Order`, `Diameter`, `Columns`, `Steps`, `Tread`, `Segments`, `Frieze`, `Dome reference`, `Pedestals`) et leurs choix (TH-31), maillage en mètres ; ce sont des clés des documents `cggraph` enregistrés | H7 | utilisateur, 2026-12-22 |

## 3. Registre des conventions de grammaire (TH-n)

Conventions du langage et de la bibliothèque `tholos`, prises au jalon qui les construit. Les
conventions géométriques sont au §10.25 de `classical_orders_implementation.md`.

| # | Convention | Jalon | Source |
|---|---|---|---|
| TH-1 | Angles en `deg` dans la grammaire, comptés depuis +X en sens direct ; conversion par π / 180 et réduction par `std::fmod` dans le terminal, en `double` ; un seul arrondi `float`, au puits | H2 | QH-3 ; RC-1, RC-5 de la rose |
| TH-2 | Colonne construite une seule fois sur l'axe +Y (`tholos.colonne -> co`), anneau construit une fois (`tholos.anneau(co) -> an`, TH-13), colonne k posée par `tholos.pose(an) { k }` : décalée de `rayon` sur +Y puis tournée de `θ_k − 90°`, `θ_k = phase + 360 k/n` calculé en `double` par la bibliothèque. Tout repère autre que l'identité est refusé | H2 (anneau : §7.7) | QH-3 ; patron `rose.pose` ; décision utilisateur du 2026-12-20 (M2) |
| TH-3 | Révolution : N = plus petit multiple de `lcm(8, m)` ≥ N demandé, borné à [8, 65536], `m = RevolveOptions::columns` ; angles `2πk/N` depuis θ = 0. **H2** : `tholos.revolution(an) { section, segments }` passe `m = 4n`, n les colonnes de l'anneau `an`, et **refuse** l'anneau si ses axes ne tombent pas sur la grille : N étant multiple de n, `(phase + 360 k/n) N/360 = phase N/360 + k N/n` est entier pour tout k ssi `phase N/360` l'est ; test `|s − round(s)| ≤ 1e-9` pas, `s = phase N/360`, phase réduite à [0, 360) (refus « axes de l'anneau hors de la grille de la revolution : phase x N / 360 = … non entier (phase … deg, N = …) »). Tolérance : même seuil que les secteurs de `RevolveSection` ; le résidu de la phase livrée `270 + 180/n` est au plus 3,6e-12 pas sur n = 1..4096 et segments ∈ {8, 64, 384, 4096, 65536} (16 397 cas, `python -I`, mêmes opérations en double) [M], marge ≈ 275 ; 1e-9 pas vaut au plus `2π r 1e-9 / 8` en arc, sous l'arrondi float des sommets. La phase TH-8 donne `s = (N/4n)(3n + 2)`, entier : la grammaire livrée passe toujours. Garanti pour l'anneau de la révolution seulement (TH-13). `lcm(8, n)` échoue à `segments = 64` pour n = 24 et n = 64 et pour eux seuls parmi 1..64 [M] | H1, H2 | faisabilité §5, H1 ; revue H1 ; phase TH-8 ; revue de l'anneau (§7.9) |
| TH-4 | Secteur `[θ0, θ1]`, 0 < θ1 − θ0 < 2π : M = `ceil(N (θ1 − θ0) / 2π)` segments égaux (à 1e-9 près), M ≥ 1 ; faces radiales = la section triangulée par oreilles, sans sommet ajouté | H1 | `classical_revolve.h` |
| TH-5 | Axe : un sommet à `r = 0` est un sommet unique du maillage ; `0 < r ≤ 1e-12 × boîte` est refusé (« écrire r = 0 »). Au tour complet, la section touche l'axe en au plus une chaîne d'exactement deux sommets (sommet seul, sommet d'axe entre deux sommets d'axe, et chaînes disjointes refusés) ; en secteur, les trois cas sont admis | H1 | revue H1 |
| TH-6 | Prédicats d'orientation à zone de doute `8 eps (|b−a||p−a| + m(|b−a|+|p−a|))`, m = plus grande coordonnée absolue : un cas douteux est refusé (repli, contact) ou tenu pour contenu (triangulation). Un repli réel plus fin qu'environ 1e-14 × arête, à coordonnées de l'ordre de 5, est refusé | H1 | revue H1 |
| TH-7 | **[H] décidé** — Marches (TO-3, QH-2 (a')) : contremarche `d/2` ; stylobate de `z = −d/2` à 0, rayon `5 d` (Ø = hauteur de colonne) ; paramètre `marches` = nombre de girons hors du stylobate (défaut 2, domaine 0..6) ; paramètre `giron` en multiples de d (défaut `5/3`, écrit `1.6666666666666667`, même `double`) ; marche i (i = 1 sous le stylobate) : disque plein de `z = −(i+1) d/2` à `−i d/2`, rayon `5 d + i giron d` ; sol à `−(marches+1) d/2`. Options (b) = `marches 3, giron 10/9` ; (c) = `marches 2, giron 10/9`. Pièces émises de bas en haut, puis le stylobate | H2 | orchestrateur, 2026-12-20 (convention, pas décision utilisateur) ; QH-2 |
| TH-8 | **[H] décidé** — Phase : colonne k à `angle = 270 + 180/n + 360 k/n` deg, k = 0..n−1, pour les deux types : −Y au milieu d'un entrecolonnement (QH-3). La grammaire n'écrit pas de `mod` : la réduction est faite par le terminal (TH-1) | H2 | orchestrateur, 2026-12-20 ; QH-3 |
| TH-9 | Recouvrement des plinthes (K-H4) : contrôlé **une fois par anneau**, par `tholos.anneau`, sur l'anneau qu'il construit : refus (primitive, sujet `tholos.anneau`, « plinthes qui se recouvriraient : celles des colonnes a … deg et a … + 360 x j / n deg (demi-cote …, rayon …) ») si la plinthe 0 et celle de la colonne j, 1 ≤ j < n, auraient un point intérieur commun (par symétrie de l'anneau, les autres paires s'en déduisent). Test exact de séparation sur les quatre normales des côtés des deux carrés, en `double` ; un contact sans recouvrement n'est pas refusé. Le refus vient avant toute pièce. Au monoptère (rayon `5 − 25/36`), n ≤ 16 passe, n ≥ 17 est refusé [M]. Les plinthes de deux anneaux ne sont pas confrontées (TH-13, Dt-217). Ni le vide entre fûts ni les chapiteaux ne sont contrôlés (Dt-211) | H2 (anneau : §7.7, §7.9) | K-H4 ; Dt-203 |
| TH-10 | Ancres de `tholos.colonne` (m) : `hauteur` = `top` de `ComputeClassicalColumnLevels` ; `hauteurChapiteau` = `capitalTop − capitalBottom` ; `demiPlinthe` = demi-côté du premier anneau du profil (carré, sinon refus) × `detail::LatheScale` ; `rayonHaut` = diminution au sommet du fût (`ShaftZone::top`, pied du bloc `fut_haut`) : rayon de l'anneau du fût à cette cote moins `ShaftZone::topFillet`, × `LatheScale`. `rayonHaut` vaut `0,41902 d`, et non le `⅚ d / 2 = 0,41667 d` de la source, atteint au sommet de `fut_haut`, caché par l'astragale (§7.2) | H2 | `parameterized_classical.h` ; `classical_profile.h` |
| TH-11 | Bibliothèque : tout repère autre que l'identité est refusé par tous les terminaux (six depuis H4 ; pièces construites dans le repère du temple). Colonne de Vignole seulement, ordre positionnel `"ionique"` ou `"corinthien"` ; réglages non exposés (`radialSegments` 48, volutes, ornements `None`, sans piédestal ni entablement). La construction de colonne est injectable (`TholosLibrary (TholosColumnBuilder)`), défaut `BuildClassicalColumnMesh` : instrument du critère (5) | H2 | TH-2 ; critère H2 (5) |
| TH-12 | Garde `type` (QH-10) en H2 : `require type == "monoptere" : type` ; le périptère est refusé à l'instanciation (`contrainte`, sujet `type`), plutôt qu'une alternative vide qui rendrait un maillage vide sans motif. **Remplacée en H5 par TH-20** (gardes de règles) | H2 | QH-10 |
| TH-13 | Objet anneau (M2) : `tholos.anneau(co) { rayon m, colonnes 1, phase deg } -> an`, hors boucle (K-H5) ; phase réduite à [0, 360) par `fmod` (exact : une phase de 1e20 donne les axes de 280, au bit près [M]) ; refus si `(rayon + emprise en plan de la colonne)(1 + 2⁻⁵⁰)` dépasse `FLT_MAX` (une pose écrit des `float` de module au plus cette borne) ; champs `colonnes`, `rayon` (m), `phase` réduite (deg). `tholos.pose(an) { k 1 }` : k entier de `0 .. colonnes − 1`, sinon refus (`k = <v> hors de [0, n − 1]`) ; un k non entier est refusé avant par le noyau (unité `1`, `evaluation`, « compte non entier »), une phase non finie aussi (« resultat non fini »). La grammaire borne sa boucle par l'ancre `an.colonnes`. Depuis H6, clé facultative `pied m` (z du pied des colonnes, 0 par défaut) et champ `pied` (TH-30). **Limite** (non détectée, figée par `th13_what_the_ring_does_not_detect`) : omettre un k ; poser deux fois le même k (colonnes confondues) ; poser plusieurs anneaux dont les plinthes se recouvrent entre elles (chaque anneau n'est contrôlé que contre lui-même) ; tourner une révolution sur un anneau autre que celui des poses (la grille n'est contrôlée que pour l'anneau de la révolution). Le noyau n'a pas de crochet de fin de dérivation, et les objets sont immuables : la détection demanderait un état partagé par la dérivation (Dt-217) | H2 | décision utilisateur du 2026-12-20 (M2) ; revue H2 ; revue de l'anneau (§7.9) |
| TH-14 | **[H] décidé** — Entablement (TO-2, TO-5) : `tholos.entablement(an, face) { segments 1 }`, une pièce. Section `TholosEntablatureSection` : profil de `BuildEntablatureProfile` (Vitruve ionique : architrave, frise, corniche), ×13/17 en hauteur et en saillie, `s = d × (13/17) / 252` m par partie, d = 2 × module (`float`) de la colonne de l'anneau. Un membre de rayon ρ (parties, depuis l'axe de la colonne de Vitruve) a la demi-largeur `e = rayonHaut + s (ρ − ρ_ref)`, `ρ_ref = 1386/13` (distance à l'axe de l'architrave, « nu supérieur du fût » du JSON de Vitruve) : la saillie de Vitruve est reportée depuis le rayon du haut du fût construit (ancre `rayonHaut`, TH-10), et, dans le plan de l'axe de chaque colonne, la sous-face de l'architrave va de nu à nu du haut du fût ; entre deux sommets de la grille, la face extérieure tournée est une corde que le cercle du haut du fût dépasse d'au plus `rayonHaut h²/8`, h = 2π/N (§8.7, B4). Pied sur l'ancre `hauteur` de la colonne de l'anneau (`10 d − 4,02e-7 d` en `double`), plus le pied de l'anneau depuis H6 (TH-30), `z = hauteur + s y`. **Coupe symétrique** (face `"symetrique"`, monoptère) : faces à `rayon ± e`, plan de symétrie sur le cercle des axes. **Dos plan** (face `"dos_plan"`, périptère, construit en H5) : face extérieure identique, face intérieure verticale au rayon `rayon − e(y₀)` du nu intérieur de la sous-face (`y₀` premier sommet du profil, `e(y₀) = rayonHaut` à 1e-9 près), du pied au dessus ; section de 38 sommets (36 + 2) ; le refus « face intérieure sur l'axe » ne porte alors que sur `rayon − e(y₀)`. Autre mot refusé. Révolution par la même voie que `tholos.revolution` : N plus petit multiple de `lcm(8, 4n)` ≥ `segments`, axes de l'anneau sur la grille (TH-3, refus hors grille). Refus de la section : valeur non finie, `d`, rayon des axes ou `rayonHaut` ≤ 0, demi-largeur ≤ 0, face intérieure sur l'axe (`rayon − e ≤ 0`), anneau du profil ni cercle ni carré. L'entablement suit l'anneau qu'on lui donne : tourné sur un autre anneau que celui des poses, il ne porte pas les colonnes posées, sans refus [V, lecture de `DoEntablature`] (limite de TH-13, Dt-217) | H3 | QH-1, QH-4 ; spécification H3 de la faisabilité (§5), signature changée (§8.3) ; agent `developer` et orchestrateur, 2026-12-20 (convention, pas décision utilisateur) |
| TH-15 | **[H] décidé** — Entablement lié : `tholos.entablement(an, face) { segments 1 } -> en` rend, en plus de sa pièce, un objet `entablement` (son anneau et son dessus ; type renommé `appui` en H5, TH-22) et trois ancres (m) : `sommet`, cote du dessus de la section (`hauteur + s y_max`, en `double`) ; `dessusInterieur` et `dessusExterieur`, plus petit et plus grand rayon des sommets de la section à cette cote. La liaison est facultative (sans `->`, l'objet est perdu, spécification §8.3) : les grammaires de H3 restent valides | H4 | faisabilité §5 (H4 : coupole posée sur la corniche) ; agent `developer`, 2026-12-21 (convention, pas décision utilisateur) |
| TH-16 | **[H] décidé** — Coupole : `tholos.coupole(en) { rayon m, epaisseur m, segments 1 } -> cp`, une pièce ; depuis H5, l'argument est tout objet `appui` (TH-22) : entablement au monoptère, tambour au périptère, et le refus d'appui nomme son producteur (« de la corniche », « du tambour », « du mur »). Section : quart de couronne de centre `(0, en.sommet)`, rayons `rayon` et `rayon − epaisseur`, méridien de M = N/4 segments égaux (`φ_j = (π/2) j/M`, même pas angulaire 2π/N que le tour), sommets d'axe écrits `r = 0` (TH-5). Révolution sur la grille de l'anneau de l'entablement (TH-3). Base posée sur le dessus de l'entablement : même `double`, donc même `float`. Ancre `sommet = en.sommet + rayon` (`double`). Refus (primitive, sujet `tholos.coupole`) : placement ; `rayon` ou `epaisseur` ≤ 0 ou non fini ; `epaisseur ≥ rayon` ; **base hors du dessus de la corniche** : `rayon − epaisseur < dessusInterieur` ou `rayon > dessusExterieur` (« coupole hors de l'appui de la corniche … », S-4), contrôlé avant toute pièce ; **plus de faces que la limite par défaut d'une dérivation** : la coupole a exactement N² faces (`(2M − 1) × 2N + 2N`, M = N/4), refus si N² > `DerivationLimits ().faces` (2²⁴), soit N > 4096, avant la construction de la section (un `Derive` appelé avec une limite plus large ne la relève pas ici : le terminal ne voit pas les limites de la dérivation). Ce refus borne la coupole seule ; le monoptère entier reste borné par le noyau (`limite`, après construction). Domaine de la grammaire inchangé (`segments` 64..4096) ; **borne effective au défaut (n = 12) : `segments ≤ 3936`** (N = 3936, 16 413 408 faces) ; de 3937 à 4080 (N = 3984 à 4080), refus `limite` du noyau après construction ; à 4096 (N = 4128), refus `primitive` de la coupole. Grammaire livrée : `rayon = 5 d` (rayon du stylobate, fiche §9.4), `epaisseur = d` (QH-5). Depuis H6, clé facultative `hauteur` (demi-ellipsoïde, TH-25) | H4 | fiche §9.4 ; QH-5 ; S-4 ; agent `developer`, 2026-12-21 (convention, pas décision utilisateur) |
| TH-17 | **[H] décidé** — Socle et fleuron, tournés par `tholos.revolution` sur l'anneau (B5 sans terminal nouveau ; profils [H], S-5). **Socle** (« pyramide ») : tronc de cône de rayon `d/4` au pied et `d/6` au dessus ; dessus à `cp.sommet + d/3` (fiche §9.4 : socle de `d/3`, mesuré au-dessus du sommet de la coupole) ; pied enfoncé sous la coupole facettée, à `cp.sommet − (R − √(R² − (d/4)²)) − R (π/segments)²` : la flèche (0,00625 d à R = 5 d) amène le bord du pied sur la sphère ; le second terme le descend sous les facettes du méridien, qui passent sous la sphère entre deux sommets. Borne : à la verticale du bord, une facette est sous la sphère d'au plus `R (1 − cos(π/N))` le long de la normale, et `R (π/segments)²` ≥ `2 R (1 − cos(π/N))` (N ≥ segments, `2 (1 − cos x) ≤ x²`) ; le facteur 2 couvre la pente de la facette. `R (1 − cos(π/segments))` seul ne suffit pas : à N = 64, il laisse un jour de 4,2e-6 d [M, mutation E3]. Marge (corde du méridien − pied) mesurée sur le maillage : 6,02e-3 d à N = 64, 2,99e-4 d à N = 384 [M] ; minimum sur le domaine échantillonné +1,5e-6 d (n = 4, N = 4080) [E]. Socle et fleuron tournent sur l'anneau des poses (`an`), la coupole sur l'anneau de l'entablement (`en`) : leur accord sur une même grille n'est tenu que par la grammaire, qui donne à l'entablement l'anneau `an` (Dt-217). **Fleuron** : bouton tourné, pied de rayon `d/8` sur le dessus du socle, ventre `d/6` aux 2/5 de sa hauteur, col `d/16` aux 4/5, pointe sur l'axe ; hauteur = ancre `co.hauteurChapiteau` (QH-7). Le socle reste à `d/3` quel que soit l'ordre (fiche §9.6 : seul le fleuron change au corinthien ; **décision de l'utilisateur du 2026-12-21**, Dt-225 close). Depuis H6, enfoncement multiplié par `hCoupole / rCoupole` (TH-25 : la demi-ellipsoïde facettée est la demi-sphère facettée dilatée en z ; rapport 1 exactement pour la demi-sphère) | H4 | fiche §9.4, §9.6, §9.7 ; QH-7 ; agent `developer`, 2026-12-21 (convention, pas décision utilisateur) |
| TH-18 | **[H] décidé** — Autel (fiche §9.4 : « au centre, sur 3 marches ; dimensions libres ») : 4 cercles concentriques équidistants en plan (Perrault, pl. XXXIV : « 4 cercles en plan »), le plus grand au tiers du diamètre du stylobate (Perrault, note 1 sur V2 : la largeur qui comprend les degrés de l'autel est le tiers) : rayons `k × 5/12 d`, k = 4, 3, 2 pour les marches (de bas en haut), 1 pour l'autel. Contremarche `d/2` (III.4.4 à cette échelle, comme TH-7). Autel cylindrique de `2 d` (« hauteur d'appui, environ trois pieds », dite par Perrault des piédestaux, note 2 sur V3). Marche j = 0, 1, 2 : disque plein de `z = j d/2` à `(j + 1) d/2` ; autel de `z = 3/2 d` à `7/2 d`. Giron `5/12 d`, sous le minimum `d` de III.4.4 : **gardé par l'utilisateur le 2026-12-21** (Dt-222 close) | H4 | fiche §9.4 ; README §2 à §4 (Perrault) ; agent `developer`, 2026-12-21 (convention, pas décision utilisateur) |
| TH-19 | **[H] décidé** — Ordre des pièces du monoptère : soubassement (marches de bas en haut, stylobate), colonnes k = 0 .. n − 1, entablement, autel (marches de bas en haut, autel), couverture (coupole, socle, fleuron) : `marches + n + 9` pièces, 23 au défaut. L'entablement garde l'indice `marches + 1 + n` et n'est plus la dernière pièce. L'autel précède la couverture comme la cella dans l'esquisse de la faisabilité (`Soubassement Colonnade Entablement Cella Couverture`) ; la couverture suit l'entablement, dont elle lit l'ancre. Depuis H6, avec `piedestaux = separes`, les n piédestaux suivent le stylobate (`marches + 2n + 9` pièces, TH-30) | H4 | faisabilité §3 (esquisse) ; agent `developer`, 2026-12-21 (convention, pas décision utilisateur) |
| TH-20 | **[H] décidé** — Garde `type` (QH-10), remplace TH-12 : alternatives gardées des règles `Autel : monoptere`, `Cella : not monoptere`, `Couverture : monoptere` puis `Couverture` (périptère) ; `let` selon le type : `rStyl` (`Hc/2` ou `Hc`), `faceEntablement` (`"symetrique"` ou `"dos_plan"`), `rCoupole` (`5 d` ou `6 d`). **Paramètres `colonnes` et `giron`** : domaines élargis à 0 (`0..64`, `0..3`), **0 (défaut) désignant le nombre de la fiche pour le type** : 12 ou 20 colonnes (fiche §9.4, §9.5), giron `5/3` (QH-2) ou `10/9 d` (fiche §9.5) ; `require colonnes == 0 or colonnes >= 4` et `require giron == 0 or giron >= 0.1` (`contrainte`). Monoptère inchangé au bit près (GLB de la CLI identiques à l'octet sur 4 jeux de paramètres [M, md5]) ; changent seulement l'écho des paramètres de la CLI (`colonnes "0"`, `giron "0"`) et la catégorie du refus de `colonnes` = 1 à 3 (`contrainte`, au lieu de `parametre-domaine`). Alternatives écartées : défauts du monoptère pour les deux types (le périptère par défaut aurait 12 colonnes et un giron de 5/3, contre la fiche) ; paramètres séparés pour le périptère (un `colonnes` réglé serait ignoré au périptère, sans signal). **Gardée par l'utilisateur le 2026-12-21** (Dt-226 close) | H5 | QH-10 ; fiche §9.4, §9.5 ; agent `developer`, 2026-12-21 (convention, pas décision utilisateur) |
| TH-21 | **[H] décidé** — Mur à baie (B4, QH-6, TO-7) : `tholos.mur(appui) { interieur m, exterieur m, pied m, largeurBaie m, hauteurBaie m, angleBaie deg, segments 1 } -> mu`, une pièce : `TholosWallMesh` (`classical_tholos.h`), maillage dédié, de `pied` au dessus de l'appui, baie à jambages dans les plans `x' = ±largeur/2` de l'axe `angleBaie` (TH-1 : `fmod`, π/180, `double`), seuil au pied. **Pas de secteur de `RevolveSection`** : un secteur a des faces radiales, d'où des jambages convergents (largeur `3 d` au nu extérieur, `2,5 d` au nu intérieur pour un même angle), contraires à QH-6 et au critère (3), et une ouverture jusqu'au dessus du mur. Grille : celle de l'anneau de l'appui (TH-3, refus hors grille) ; sur chaque cercle, angles de la grille à moins d'un demi-pas d'un bord de baie retirés, bords ajoutés à `x' = ±largeur/2` exactement (en `double`) ; cylindres coupés à la cote du linteau ; dessus, dessous hors de la baie et sous-face du linteau en fermeture éclair entre les deux cercles, par angle croissant ; deux rectangles de jambage ; solide fermé de genre 1. Refus (primitive, sujet `tholos.mur`) : placement ; valeurs ≤ 0 ou non finies ; **mur qui atteint les plinthes** (`exterieur ≥ rayon − demiPlinthe` de l'anneau : déambulatoire nul) ; **mur qui entre dans son appui** (`exterieur ≥` distance de l'axe au polygone intérieur de l'appui : `rayon minimal × cos(π/N)` d'un entablement, `TholosWallInnerApothem` d'un mur, pour un tambour le minimum de `dessusInterieur × cos(π/N)` et de l'apothème de son propre appui ; revue et relecture H5, revue du correctif d'appui). La condition `exterieur < apothème de l'appui` suffit quels que soient les N des deux pièces pour l'appui direct (tous les sommets du mur sont sur des cercles de rayon ≤ `exterieur`) ; un mur posé sur un tambour monte de son pied au dessus du tambour et traverse aussi l'appui du tambour, chaîne couverte par le minimum (l'apothème d'un mur est déjà ≤ `interieur` < `exterieur` < apothème de son appui) ; bornes des refus de contact à l'écriture la plus courte qui relit le même `double` ; refus de `TholosWallMesh` (rayons, dessus ≤ pied, baie ≥ diamètre intérieur ou ≥ hauteur du mur, N hors de [8, 65536]). Rend un objet `appui` (TH-22) : dessus du mur, rayons intérieur et extérieur. Grammaire : `5 d` à `6 d`, pied 0, `angleBaie = 270 deg` (−Y, QH-3), hauteur `5/7 zp` (IV.6.3 : `2½/3½` du sol aux plafonds, fiche §9.5) et largeur `hauteur / 2,5` (fiche §9.5), `zp = co.hauteur + d/2` : `7,5 d` et `3 d` à 3e-7 d près. Le mur n'est pas invariant par C_n : exclusion nommée du critère (5) | H5 | QH-3, QH-6 ; fiche §9.5 ; faisabilité §1.6 (B4) ; agent `developer`, 2026-12-21 (convention, pas décision utilisateur) |
| TH-22 | **[H] décidé** — Objet `appui` : le type d'objet de `tholos.entablement` est renommé `entablement` → `appui` et partagé avec `tholos.mur` et `tholos.tambour` ; mêmes ancres `sommet`, `dessusInterieur`, `dessusExterieur` ; l'objet porte aussi la distance de l'axe au polygone intérieur de sa pièce (relecture H5), lue par le refus de `tholos.mur` ; **celle publiée par un tambour est le minimum de la sienne (`dessusInterieur × cos(π/N_tambour)`) et de celle de son appui**, qu'un mur posé sur le tambour traverse aussi (revue du correctif d'appui) ; `tholos.coupole(appui)`. **Tambour** : `tholos.tambour(appui) { hauteur m, segments 1 } -> tb`, une pièce, anneau `[dessusInterieur, dessusExterieur] × [sommet, sommet + hauteur]` de l'appui, sur la grille de son anneau (TH-3) ; posé sur le mur, il le prolonge exactement (mêmes rayons, même `double` du dessus). Grammaire : `hauteur = rStyl − rCoupole = D/2 − 6 d = 4 d` (tambour et coupole hauts ensemble de `D/2`, fiche §9.5) ; `rStyl − rCoupole = 4 d` aussi marches comprises (TH-26 ; décision de l'utilisateur du 2026-12-21, Dt-233 (a)). Alternatives écartées : coupole à clé de base explicite (le contrôle d'appui S-4 serait perdu) ; tambour rendant un objet `entablement` (nom faux pour un tambour). **Limite** : le type étant partagé, un tambour peut être posé sur un entablement ou sur un autre tambour sans refus | H5 | fiche §9.5 ; agent `developer`, 2026-12-21 (convention, pas décision utilisateur) |
| TH-23 | **[H] décidé** — Pièces de révolution du périptère, écrites dans la grammaire (`tholos.revolution`, aucun terminal nouveau) : **plafond du portique**, anneau du nu extérieur du mur (`6 d`) au dos plan de l'entablement (`en.dessusInterieur`), du dessus de l'architrave (`co.hauteur + d/2`, fiche : « posé sur l'architrave, `10,5 d` ») au dessus de l'entablement (`en.sommet`) : **plein**, épaisseur `199/168 − 1/2 = 0,6845 d` ; **toit conique**, triangle `(6 d, sommet)`, `(dessusExterieur, sommet)`, `(6 d, sommet + (dessusExterieur − 6 d) × 2/9)` : dessous plan posé sur le plafond et l'entablement, arête vive au bord extérieur de la corniche, pente `2/9` (fiche §9.5), montée `0,9095 d` ; **coupole** de rayon `6 d` et d'épaisseur `rCoupole − rMurInt` (`d` à quelques ulp près, soustraction exacte : base intérieure égale au bit au rayon intérieur du tambour, revue H5, H1 ; intrados `5 d`, fiche §9.5) sur le tambour ; socle et fleuron comme au monoptère (TH-17), enfoncement calculé pour `R = 6 d`. **Pas d'autel** au périptère (fiche §9.5 muette) ; plafond plein et absence d'autel **gardés par l'utilisateur le 2026-12-21** (Dt-228 close). Pièces au contact par des faces confondues (plafond contre le mur et le dos plan, toit contre le tambour et sur l'entablement), sans union | H5 | fiche §9.5, §9.7 (caissons non donnés) ; agent `developer`, 2026-12-21 (convention, pas décision utilisateur) |
| TH-24 | **[H] décidé** — Ordre des pièces du périptère : soubassement (marches de bas en haut, stylobate), colonnes k = 0 .. n − 1, entablement, cella (mur, plafond), couverture (toit, tambour, coupole, socle, fleuron) : `marches + n + 9` pièces, comme au monoptère ; 31 au défaut. L'axiome appelle `Autel` puis `Cella`, chacune vide pour l'autre type ; le toit précède le tambour (de bas en haut). Depuis H6, avec `piedestaux = separes`, les n piédestaux suivent le stylobate (`marches + 2n + 9` pièces, 51 au défaut, TH-30) | H5 | esquisse de la faisabilité (§3) ; agent `developer`, 2026-12-21 (convention, pas décision utilisateur) |
| TH-25 | **[H] décidé** (forme : décision de l'utilisateur du 2026-12-21, Dt-224 ; épaisseur et échantillonnage : convention) — Coupole en demi-ellipsoïde : clé facultative `hauteur m` de `tholos.coupole` ; absente, `hauteur = rayon` (demi-sphère, mêmes `double` qu'avant H6, au bit). Extrados de demi-axes `(rayon, hauteur)`, intrados `(rayon − epaisseur, hauteur − epaisseur)` : épaisseur `epaisseur` à la base (radiale) et au sommet (verticale) ; entre les deux, épaisseur normale de `0,9625 d` au plus mince (φ ≈ 52°) pour `(5 d, 8,33 d)` et `epaisseur = d` [M, `python -I h6/shell.py`], `0,9857 d` (φ ≈ 49°) pour `(6 d, 8,22 d)` au périptère [M, `python -I h6b/predict.py`] (Dt-233 (b), gardée par l'utilisateur, documentée). Méridien de M = N/4 segments d'angle paramétrique égal, `(a cos φ_j, z₀ + c sin φ_j)`, `φ_j = (π/2) j/M` ; grille TH-3, N² faces, refus `N² > 2²⁴` et contrôle d'appui S-4 (base `[rayon − epaisseur, rayon]` sur le dessus de l'appui) inchangés ; ancre `sommet = dessus de l'appui + hauteur`. Refus ajoutés (primitive, sujet `tholos.coupole`) : `hauteur` ≤ 0 ou non finie, `epaisseur ≥ hauteur` (« epaisseur = … >= hauteur = … ») ; **intrados aplati** (revue H6, LOW-1) : `hauteur − epaisseur ≤ 8 FLT_EPSILON × max(abs(z₀), abs(z₀ + hauteur))`, z₀ le dessus de l'appui (« intrados aplati : hauteur - epaisseur = … m, au plus 8 FLT_EPSILON x cote … m = … m »), l'intrados restant à 8 ulp `float` au moins du dessus de l'appui une fois les sommets arrondis ; seuil de convention (Dt-239), 1,16e-5 m sur la corniche à d = 1 (`hauteur = 1,0000001` et `1,00001` refusés, `1,0001` admis [M]). Admis : `hauteur < rayon` (coupole aplatie). Socle (TH-17) : la demi-ellipsoïde facettée est l'image de la demi-sphère facettée de rayon `rayon` par la dilatation verticale `hauteur / rayon` depuis sa base, d'où l'enfoncement du socle multiplié par ce rapport | H6 | décision utilisateur du 2026-12-21 (Dt-224) ; agent `developer`, 2026-12-21 (épaisseur, échantillonnage : convention) |
| TH-26 | **[H] décidé** — Diamètre de référence de la coupole (fiche §9.6, faisabilité §1.6 : « `let` et gardes seulement ») : paramètre `referenceCoupole enum { stylobate, marches } = stylobate` ; `rReference = rStyl + marches × gironD × d` à `marches` (demi-diamètre au sol, « extrémité de la première marche » de Perrault), `rStyl` sinon. **Monoptère** : coupole haute de `rReference` (TH-25) : `8,3333 d` pour (a') comme pour (b) `3 × 10/9` (même `double`), `5 d` exactement à `marches = 0`. **Périptère** : tambour de `rStyl − rCoupole = 4 d` inchangé, demi-ellipsoïde de base `[5 d, 6 d]` haute de `rReference − 4 d = 74/9 = 8,2222 d` (intrados `(5 d, 65/9 d)`) ; tambour et coupole hauts ensemble de `12,2222 d` au-dessus de la corniche (**décision de l'utilisateur du 2026-12-21**, Dt-233 (a) ; le premier passage haussait le tambour à `6,2222 d` sous la demi-sphère, convention de l'agent remplacée). Grammaire : `hCoupole = rReference − hTambour` à `marches`, `rCoupole` sinon ; au monoptère `hTambour = 0` et `rReference − 0` est `rReference` au bit (monoptère inchangé) | H6 | fiche §9.6 ; décisions utilisateur du 2026-12-21 (Dt-224, Dt-233 (a)) |
| TH-27 | **[H] décidé** — Frise sculptée (fiche §9.6 : `5/8 d` au lieu de `3/8 d`, « ce qui hausse tout ce qui est au-dessus de `d/4` ») : paramètre `frise enum { lisse, sculptee } = lisse`, `facteurFrise = 5/3` ; clé facultative `frise ratio` de `tholos.entablement` (absente : 1) → `TholosEntablatureSettings::friezeFactor`. Le facteur s'applique en hauteur au **bloc `frise` entier** du profil de Vitruve (membres de `[f0, f1]`, cymaise de la frise comprise : `3/56 d` → `5/56 d`), saillies inchangées ; cote `f0 + f (y − f0)` dans la frise, `y + (f − 1)(f1 − f0)` au-dessus ; facteur 1 : cotes inchangées au bit. Hausse `(f − 1) × 3/8 d = d/4`. Refus : facteur ≤ 0 ou non fini (terminal : « frise = … <= 0 » ; section : « facteur de frise … ») ; profil sans bloc `frise` à `f ≠ 1` : `logic_error`. Sans sculpture (Dt-234) | H6 | fiche §9.2, §9.6 ; faisabilité §1.6 (B3, facteur par bloc) ; agent `developer`, 2026-12-21 (bloc entier, cymaise comprise : convention) |
| TH-28 | **[H] décidé** — Montée centrale du monoptère (fiche §9.6, Maufras : « tribunal et ses marches dans le tiers central, pas de marches extérieures ») : **`marches = 0`**, sans paramètre nouveau ; le tribunal est l'autel et ses trois marches (TH-18), dont le plus grand cercle est au tiers du diamètre (Perrault, note 1 sur V2 : la largeur des degrés de l'autel est aussi le tiers). Sol à `−d/2`, Ø au sol `10 d` ; coupole de `5 d` quelle que soit `referenceCoupole` (TH-26) | H6 | fiche §9.6 ; README §3 (Perrault) ; agent `developer`, 2026-12-21 (convention, pas décision utilisateur) |
| TH-29 | **[H] décidé** — Corinthien (QH-7) : grammaire inchangée (`ordre = corinthien`, `elancement = 1`), colonne de Vignole **entière**, base corinthienne de Vignole comprise (la fiche §9.6 donne une base ionique ; QH-7 ne tranche que chapiteau et fût, Dt-235) ; ornements `None` (TH-11). R-T4 mesurée par un constructeur de colonne injecté (`TholosLibrary (TholosColumnBuilder)`, qui règle `capitalOrnaments`), sans clé `ornements` exposée (Dt-213) | H6 | QH-7 ; agent `developer`, 2026-12-21 (convention, pas décision utilisateur) |
| TH-30 | **[H] décidé** (orientation et largeur : décision de l'utilisateur du 2026-12-21, Dt-232 ; hauteur et position : fiche §9.6 ; le reste : convention) — **Piédestaux séparés** (B6) : paramètre `piedestaux enum { aucun, separes } = aucun`, `hPiedestal = 2 d` (fiche §9.6 : « hauteur 3 pieds (`2 d`, Perrault) ») ou 0. **Cote de pied commune** : clé facultative `pied m` de `tholos.anneau` (0 par défaut ; champ `pied`), lue par `tholos.pose` (z de la colonne + pied, en `double` puis `float` ; pied nul : z recopiés, au bit) et par `tholos.entablement` (pied de la section = pied de l'anneau + ancre `hauteur`) ; refus de l'anneau si `abs(pied) + hauteur de la colonne` sort des float finis. Colonnes de `10 d` posées sur le piédestal (fiche §9.6 : piédestal exclu de la hauteur), tout ce qui est au-dessus monte de `2 d`. **Terminal** `tholos.piedestal(an) { k 1, cote m, pied m, rayonAppui m }`, une pièce de 8 sommets et 12 faces : cube de côté `cote`, de z = `pied` au pied de l'anneau, centré sur l'axe k à `rayon` et tourné comme la pose k (TH-2 : `PoseRotation`, même `double`), **une face normale au rayon** ; refus (primitive, sujet `tholos.piedestal`), avant la pièce : `pied ≥ pied de l'anneau` (« piedestal sans hauteur ») ; `cote < 2 demiPlinthe` (« plinthe plus large que le piedestal ») ; face extérieure `rayon + cote/2 > rayonAppui (1 + 1e-12)` (« piedestal hors de son appui » : tolérance relative des arrondis `double` de `(rStyl − demiPlinthe) + demiPlinthe`) ; cubes de l'anneau qui se recouvriraient (séparation exacte de TH-9, contrôlée si le cube est plus large que la plinthe, sinon couverte par TH-9 ; coût n² par appel au plus) ; cube hors des float finis ; k hors de l'anneau. **Grammaire** : règle `Piedestaux : avecPiedestaux`, entre le soubassement et la colonnade, `cote = 2 co.demiPlinthe` (largeur de la plinthe de la colonne de l'ordre, `25/18 d` en ionique), `pied = 0` (dessus du stylobate), `rayonAppui = rStyl` : face extérieure au bord du stylobate (fiche §9.6 : `D_ext` mesuré aux faces extérieures), coins à `5,048 d` comme ceux des plinthes (TO-4) ; axes inchangés. **Périptère** : même règle, faces extérieures à `D/2 = 10 d` (la fiche ne donne `D_ext` qu'au monoptère ; Perrault V5 : piédestaux du périptère « sur deux degrez ») ; plafond du portique sur l'architrave (`an.pied + co.hauteur + d/2`) et baie à `5/7` de la hauteur du sol au plafond (TH-21) : baie de `8,93 × 3,57 d` (Dt-237). **Limites** : un piédestal par k non vérifié (TH-13) ; le mur n'est confronté qu'aux plinthes, pas à un cube plus large (Dt-238) | H6 | fiche §9.6 ; Perrault V5, note 4 ; décision utilisateur du 2026-12-21 (Dt-232) ; agent `developer`, 2026-12-21 (cote de pied, refus, tolérance, périptère : convention) |
| TH-31 | **[H] décidé** (enveloppe dédiée : décision de l'utilisateur, QH-11 ; le reste : convention) — Catalogue : `ParameterizedTholos` (`parameterized_tholos.{h,cpp}`), patron `ParameterizedGothicRose`, entrée `{ "shape.classical.tholos", "Tholos", "classical" }` en fin de `ClassicalParametricShapes ()`. **Douze paramètres** (`Roof` : TH-33 ; `Materials` : TH-34), un par `param` de `tholos/v2`, dans l'ordre de la grammaire, de mêmes domaines et de mêmes défauts : `Type` (`Monopteros`, `Peripteros`), `Order` (`Ionic`, `Corinthian`), `Diameter` (0,1 .. 3, 0,444), `Columns` (0 .. 64, 0), `Steps` (0 .. 6, 2), `Tread` (0 .. 3, 0), `Segments` (64 .. 4096, 384), `Frieze` (`Plain`, `Sculpted`), `Roof` (`Dome`, `Conical`), `Dome reference` (`Stylobate`, `Steps included`), `Pedestals` (`None`, `Separate`), `Materials` (`Yes`, `No`, `No`) ; noms et choix en anglais comme la rose et la colonne ; sentinelle 0 de `Columns` et `Tread` gardée (Dt-226). `Regenerate` borne les réglages en place (`ClampTholosSettings`), instancie `TholosGrammar ()` et dérive sans contexte (comme la CLI) ; maillage du puits **en mètres** (unité de la grammaire, sans mise à l'échelle), `ComputeNormals`. Refus : `GrammarError` → maillage vide, `LastError` « `<catégorie> (<sujet>) : <what>` » ; autre `std::exception` → « `exception : <what>` » : aucune exception de la dérivation ne sort de `Regenerate`. Deux appels restent hors du `try`, `new Mesh ()` du maillage vide et `ComputeNormals ()` : une exception qu'ils lèveraient (`std::bad_alloc`), ou une exception de la dérivation non dérivée de `std::exception`, traverserait `Regenerate` ; comportement de la rose (revue de H7, LOW-4). Un réel non fini (`Diameter`, `Tread` : NaN, infini) est remis à son défaut par `ClampTholosSettings` (revue de H7, LOW-2), comme une valeur hors bornes y est ramenée à la borne ; `GetParameters` n'expose donc aucun non fini. `PieceCount ()` : pièces du puits, 0 en échec. Le constructeur appelle `Regenerate` (comme la rose : réserve commune `SHAPE_CAVEAT_COMMON` de `cggraph`). `Derive` virtuel protégé (instrument des tests). Note `ShapeNotes` « Tholos (temple rond de Vitruve) » | H7 | QH-11 ; patron `parameterized_gothic_rose.h` ; agent `developer`, 2026-12-21 ; nom, noms et choix des paramètres, mètres : **décision utilisateur du 2026-12-22** (Dt-242 close) ; constructeur qui dérive : convention, coût en Dt-243 |
| TH-32 | **[H] décidé** — Traduction d'un réel du catalogue en texte de paramètre : **plus court `"%.<p>g"`, p = 1 .. 9, que `strtof` relit en le même `float`** (`ShortestFloatText`), et non le `max_digits10` du `double` qui porte le `float` (convention de la rose, `GothicRoseGrammarParameters`). Raison : le défaut `0.444f` s'écrit `"0.444"`, texte du défaut de la grammaire, d'où aux défauts la dérivation de la CLI au bit près (GLB identiques à l'octet, 4 configurations [M]) ; au `max_digits10`, `d = 0.44400000572204590` et le GLB change (md5 `39d093db…` [M]). Aucune information perdue : le texte redonne le `float`. Les bornes `float` (0,1f ; 3f) s'écrivent `"0.1"` et `"3"`, littéraux des domaines de la grammaire. Les deux enveloppes divergent sur ce point (Dt-241). **Ce n'est pas toujours le plus court décimal** (revue de H7, LOW-1) : `"%.<p>g"` arrondit au plus proche, et sous une puissance de 2 l'écart au voisin inférieur est moitié de l'écart au voisin supérieur ; pour **2⁻⁹⁶, 2⁸⁷ et 2⁹⁰** (3 exposants normaux sur 254), le texte à 8 chiffres ainsi arrondi ne relit pas le `float` quand un autre décimal à 8 chiffres le relit (`1.2621775e-29`, `1.5474251e+26`, `1.2379401e+27`), d'où 9 chiffres écrits [M, `python -I h7b/pow2_shortest.py` du scratchpad, arithmétique exacte ; test `settings_are_written_…`]. Relecture exacte dans tous les cas ; aucune de ces valeurs n'est dans les bornes du catalogue | H7 | critère du jalon (GLB de l'enveloppe identiques à ceux de la CLI) ; agent `developer`, 2026-12-21 (convention) |
| TH-33 | **Décidé** (toit conique et page qui ouvre dessus : utilisateur, 2026-12-27 ; le reste : convention) — Toiture : paramètre `toiture enum { coupole, conique } = coupole`, avant `referenceCoupole` ; `Roof` (`Dome`, `Conical`) au catalogue. `conique`, pour les deux types : **une pièce** `tholos.revolution` sur l'anneau, triangle `(0, en.sommet)`, `(en.dessusExterieur, en.sommet)`, `(0, en.sommet + en.dessusExterieur × 2/9)`, soit un cône **plein** à dessous plan, du bord extérieur de la corniche à l'axe. Il remplace la coupole au monoptère, et le toit de portique, le tambour et la coupole au périptère, où son dessous ferme la cella ; pas de réglage de pente. **Pièces** : `marches + n + 9` au monoptère, `marches + n + 7` au périptère (29 au défaut), `+ n` avec les piédestaux ; ordre TH-19 et TH-24, le cône à la place des pièces remplacées. **Socle et fleuron** de TH-17 au sommet du cône ; pied du socle à `2 × d/4 × 2/9 = d/9` sous le sommet, soit `d/18` sous la surface du cône au bord du pied : socle et cône tournent sur la même grille, leurs coupes sont homothétiques, et les facettes n'entament pas cet écart. `referenceCoupole` est sans effet. **Sources** : la pente `2/9` est celle du toit de portique (fiche §9.5) ; son extension jusqu'à l'axe, le dessous plan et le cône plein n'ont **pas de source au dépôt** | §14 | utilisateur, 2026-12-27 ; agents de conception et `developer` (conventions) |
| TH-34 | **Décidé** (matières : demande de l'utilisateur, 2026-12-27 ; attribution : convention, la fiche n'en donne aucune) — Paramètre `materiaux enum { non, oui } = non`, dernier de `tholos/v2` ; `Materials` (`Yes`, `No`), dernier au catalogue, `No` par défaut. `oui` : un matériau par matière, en couleur unie ; géométrie inchangée. `ApplyTholosMaterials` le lit sur l'instance, pour l'enveloppe ; `cgarchi-cli grammar` réunit les plages de `tholos` et de `roman` (`TholosMatterRanges`, `RomanMatterRanges`), aux noms communs | Matières (§15) | demande de l'utilisateur, 2026-12-27 ; agent `developer` |
| TH-35 | **[H] décidé** — `marbre` : colonnes, entablement, autel, socle et fleuron. `pierre_taillee` : marches (temple et autel), piédestaux, côté et dessous du stylobate, mur et tambour sauf leur face intérieure. `dallage` : dessus du stylobate, d'un seul tenant sous le portique et dans la cella. `enduit` : face intérieure du mur et du tambour, intrados de la coupole, plafond du portique, dessous du cône. `tuile` : extrados et base de la coupole, pan du cône, toit du portique | Matières (§15) | agent `developer`, 2026-12-27 ; aucune source |
| TH-36 | **[H] décidé** — Une matière par face, posée par le terminal qui construit la pièce (`TholosFaceMatters`) ; `tholos.revolution (anneau, matieres)` en reçoit une pour la pièce ou une par arête de la section. **Rupture** : ce second argument est obligatoire, le langage n'ayant pas d'argument positionnel facultatif ; une grammaire externe écrite `tholos.revolution (anneau)` est refusée au chargement (« attend 2 argument(s) positionnel(s) ») et doit nommer une matière. Teintes sRGB de `classical_plain_matters.cpp` : marbre 226/231/236 ; pierre taillée, enduit, tuile et dallage ont le nom et la teinte de l'église romane (RM-16 à RM-21) | Matières (§15) | agent `developer`, 2026-12-27 |

## 4. Journal de prédictions

Prédictions de la faisabilité (§5), reportées ici et complétées à chaque jalon.

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| H0 | Vignole ionique, élancement `55/49` : haut à `10 d` ± 1e-6 [R depuis le JSON, H sur le code] | `ComputeClassicalColumnLevels` | `top − 10 d = −4,023e-7` [M] ; chapiteau `d/3 + 2,48e-9` | critère tenu ; seconde source d'arrondi non prévue : `detail::LatheScale` (`parameterized_classical.cpp:233`) calcule `module / partsPerModule` en `float` (+7,45e-9 relatif) | 1 |
| H0 | `BuildEntablatureProfile` (Vitruve ionique) se construit [H] | test d'exécution | se construit ; ×13/17 : `½`, `3/8`, `13/42`, total `199/168` à 2e-16 près [M] | aucun | — |
| H1 | Volume = `k_N × V_Pappus` à 1e-5 relatif près | test, vu rouge sur N + 1 | écarts de −2,5e-8 à +1,0e-7 [M] (anneau, disque, quart de couronne, entablement ; 4 secteurs de la revue) ; N + 1 : −1,15e-4 ; invariance ≤ 8,4e-8 × R contre 2,67e-3 × R pour 2π/(N+1) | aucun ; marges ×100 (volume) et ×12 (invariance). Le rouge N + 1 ne discrimine que pour N ≲ 110 : à N = 384 (H3, H4), écart ≈ 2,3e-7 | — |
| H2 | 16 pièces au monoptère par défaut (3 marches, stylobate, 12 colonnes) | `sink.Parts ().size ()` | 15 [M] | −1 pièce : la prédiction, écrite avant la décision QH-2, prenait les 3 marches de la fiche ; QH-2 (a') et TH-7 n'en gardent que 2 hors du stylobate | 1 |
| H2 | Prédiction révisée avant exécution (2026-12-20), après TH-7 : **15** pièces (2 marches, stylobate, 12 colonnes) ; `marches + 1 + n` pour toute valeur | `sink.Parts ().size ()` | 15 au défaut ; 13, 16, 11, 18 pour (marches, n) = (0, 12), (3, 12), (2, 8), (1, 16) [M] | aucun | — |
| H2 | Colonne k : écart à `R(θ_k − 90°)(v₀ + r ŷ)` ≤ ½ ulp float de la plus grande coordonnée, soit ≤ 2,4e-7 d à d = 1 [R] | test (2) | 2,654e-7 d [M] ; critère 1e-5 d tenu (marge ×38) | +2,8e-8 d au-delà de la prédiction : le test prend `r = 5 − demi-plinthe mesurée sur le maillage` (`float`), le terminal `5 − ancre` (`double`), écart de 2,79e-8 entre les deux [M] | 2 |
| H2 | Pieds à z = 0 exactement (rotation autour de Z, z recopié) ; plinthe extérieure à `5 d` à ≤ 5e-7 d [R : arrondi float des sommets] | test (3) | pieds : 0 ; plinthe : 2,366e-7 d [M] | aucun | — |
| H2 | Recouvrement des plinthes au monoptère : n = 16 libre, n = 17 refusé, d'où n = 40 refusé [M, `python -I`, séparation exacte des carrés, `r = 5 − 25/36`, `h = 25/36`] | test (4) | n = 16 : 17 pièces ; n = 17 et n = 40 : `primitive`, sujet `tholos.pose`, « plinthes recouvertes : la plinthe posee a … et celle posee a … + 360 x 1 / n deg se recouvrent », 3 pièces au puits (aucune colonne) [M] | aucun | — |
| H2 | 1 appel de `BuildClassicalColumnMesh` par dérivation, quel que soit n | compteur du constructeur injecté | 1 pour n = 8, 12, 16 [M] | aucun | — |
| H2 | Ancres à d = 1 : `hauteur = 10 − 4,02e-7`, `hauteurChapiteau = 1/3 + 2,5e-9`, `demiPlinthe = 25/36 (1 + 7,45e-9)`, `rayonHaut = 5/12 (1 + 7,45e-9)` [R depuis H0] | test | `hauteur − 10 = −4,0233e-7` ; chapiteau `1/3 + 2,4835e-9` ; `demiPlinthe − 25/36 = 5,174e-9` ; `rayonHaut = 0,419021` (`5/12 + 2,354e-3`) [M] | `rayonHaut` : le `⅚ d` de la source est le rayon de la diminution au sommet de `fut_haut`, caché par l'astragale ; le haut visible du fût est plus bas, donc plus large. Premier essai à `ShaftZone::vifTop` : `0,420133`, rouge ; définition arrêtée en TH-10 (§7.2) | 1 |
| H2 | R-T6 : `ValidateMesh` sur la colonne ionique seule rapporte des auto-intersections (coussinets concaténés au tour) [H] | `ValidateMesh` | `self_intersection ×582`, `non_manifold_edge ×8`, 1 composante [M] | arêtes non-manifold non prévues | 1 |
| H2 | Chaque axe `270 + 180/n + 360 k/n` porte un sommet des révolutions pour n = 4..64 à `segments = 64` ; avec `lcm(8, n)` (multiple de H1), échec à n = 24 et n = 64 [M, `python -I`] | test | 2 080 axes (n = 1..64) à ≤ 5e-6 ; mutation `lcm(8, n)` : rouge pour tous les axes de n = 24 et n = 64, et pour eux seuls [M] | aucun | — |
| H2 (revue, M1) | Écart à `R(θ_k − 90°)(v₀ + r ŷ)` avec `r = 5 − ancre demiPlinthe` (rayon du terminal) : seul l'arrondi `float` de sortie reste, ≤ ½ ulp de `|x|, |y| < 8`, soit ≤ 2,38e-7 d, proche de la borne sur 12 × 8 000 sommets [R] ; une rotation tout en `float` le dépasse (≈ 9e-7 d, simulée par la revue) ; seuil d'assertion 3e-7. Coins de plinthe à `√(25 + h²) = 5,047995 d` | test (2) serré, mutation « rotation en float » | 2,3839e-7 d ; mutation `float` : 9,2703e-7 d, rouge ; coins à 5,0479951 d [M] | aucun | — |
| H2 (M2, anneau) | Prédiction de l'orchestrateur, écrite avant la refonte : toutes les valeurs H2 inchangées (15 pièces ; 2,6538e-7 ; 2,3839e-7 ; 2,366e-7 ; refus n = 40 ; seuil 16/17 ; 1 construction), car l'angle est le même `double` (`(270 + 180/n) + (360 k)/n`, même ordre d'opérations que l'ancienne grammaire) ; le contournement de la revue refusé | `TEST_cgarchi_tholos_grammar`, 20 tests | valeurs identiques au dernier chiffre imprimé ; refus n = 40 et n = 17 désormais sujet `tholos.anneau`, 0 pièce au puits (au lieu de 3 : l'anneau est construit avant le soubassement) ; contournement refusé à k = 6 [M] | sujet et compte de pièces du refus, par construction | — |
| H2 | Une dérivation de colonne imbriquée dans un terminal fonctionne [H, R-T3] | test | mesuré dès H0 par une bibliothèque de test `h0` : 3 colonnes égales au bit près à un appel isolé (ionique 17 080 faces, corinthien Light 98 936) ; limites et contexte englobants intacts [M] | levée plus tôt que prévu (la faisabilité la jugeait impossible sans `tholos`) | 6 |
| H3 | Sommet de l'entablement à `11,185 d` ± 1e-5 | cote lue sur le maillage | `c1.top = 11,184523582` ; `top − (10 + 199/168) = −2,27e-7` d ; à d = 0,444 : `top / d = 11,18452377` [M] | aucun | — |
| H3 | Prédictions écrites avant le premier build (2026-12-20), d = 1 sauf mention. **Pièces** : 16 au défaut (2 marches, stylobate, 12 colonnes, entablement en dernier) ; `marches + 2 + n` pour toute valeur. **Entablement** : section de 72 sommets (celle de H1, décalée radialement sans changer les sommets fusionnés) ; N = 384 au défaut ; 27 648 sommets, 55 296 faces ; total du défaut 209 568 + 55 296 = **264 864** faces. **(1)** pied posé sur l'ancre `hauteur` (TH-14) : `z_min = 10 − 4,02e-7`, sommet `10 − 4,02e-7 + 199/168 = 11,1845234` ; écarts à `10` et à `11,1845238` ≤ 5e-7 (|écart d'ancre| + ½ ulp float à 10, 4,8e-7). Écart entre le haut du maillage de colonne et le pied de l'entablement ≤ 1 ulp float à 10 (9,5e-7) [R]. **(2)** saillies rapportées au rayon du haut du fût : `r = R_axe ± (rayonHaut + s (ρ − 1386/13))`, `s = (13/17)/252` ; ρ minimal = `1386/13` (fasce inférieure de l'architrave à saillie nulle) [H] : sous-face de l'architrave de `R_axe − rayonHaut = 3,88653` à `R_axe + rayonHaut = 4,72458`, couvre le haut du fût à 1e-6 près, exactement à son nu ; ρ maximal = 228 (H1) : `r_min = 3,51819`, `r_max = 5,09292` [R]. Emprise du chapiteau sous l'architrave [E, données de Vignole] : abaque carré de demi-côté `20/36 = 0,5556 d`, débord radial de `0,136 d` au-delà de la sous-face de chaque côté, volutes au-delà en tangentiel : **l'architrave ne couvre pas l'abaque** (elle couvre le fût) | cotes lues sur le maillage ; `ValidateMesh` | **Pièces** : 16, entablement en dernier ; (marches, n) = (0, 12), (3, 12), (2, 8), (1, 16) : 14, 17, 12, 19 [M]. **Entablement** : section de 72 sommets, N = 384, 27 648 sommets, 55 296 faces ; défaut 264 864 faces [M]. **(1)** `z_min = 10` exactement ; `z_min − hauteur = +4,02e-7` ; sommet `11,184523582`, écart à `11,1845238` : −2,27e-7, à `hauteur + 199/168` : +1,75e-7 ; pied − haut des colonnes posées : 0 [M]. **(2)** sous-face de 3,886534732 à 4,724576500 ; écarts aux nus du haut du fût −1,13e-7 et +2,44e-7 ; `r_min = 3,5181874`, `r_max = 5,0929238` ; abaque : 0,5555556 en radial et en tangentiel, débord de 0,1365347 au-delà de la sous-face ; chapiteau : 0,6111 en radial, 0,7222 en tangentiel (volutes) [M]. Entre deux sommets de la grille (revue H3, B4) : le cercle du haut du fût dépasse la corde extérieure de 1,378e-5 d à N = 384 et de 2,242e-4 d à N = 96 (bornes `rayonHaut h²/8` : 1,402e-5 et 2,244e-4) ; côté intérieur, couvert (+1,13e-7) [M] | **(2), couverture « à 1e-6 près »** : vraie dans le plan de chaque axe θ_k seulement. La prédiction et le test `c2_…` lisaient la sous-face sur les rayons extrêmes de ses sommets, donc aux sommets de la grille ; la corde extérieure entre deux sommets n'était pas mesurée. Le relecteur l'a estimée, le test `c2_between_the_grid_vertices_…` la mesure (§8.7). **`z_min`** : la prédiction donnait la valeur `double` de l'ancre ; le puits écrit des `float`, et `10 − 4,02e-7` s'arrondit à 10 (½ ulp sur [8, 16) = 4,77e-7). Le critère (≤ 5e-7) tient. Conséquence : à d = 1, un pied à `10 d` et un pied sur l'ancre donnent le même `float`, et l'assertion TH-14 de `c1_…` ne pouvait pas rougir sur un pied codé à `10 d` (mutation M2, §8.4) ; détecteur ajouté sur une autre colonne. Le reste : aucun | 2 (couverture lue aux sommets seulement) ; 1 (valeur de `z_min`) ; 5 (détecteur TH-14) |
| H3 | **(3)** volume = `N sin(2π/N)/2π × V_Pappus` (section du test, indépendante) : écart ≤ 1e-6 relatif ; à `segments = 64` (N = 96), N doublé dans le terminal (mutation) rouge à 5,4e-4. **(4)** coupe à θ_k : 72 sommets du maillage, bijection, écart ≤ 6e-7 d (½ ulp float par coordonnée, `|z| < 16`) pour les 12 axes. **(5)** `ValidateMesh` : aucun défaut, 1 composante, volume > 0. Non-régression : valeurs H2 inchangées (2,6538e-7 ; 2,3839e-7 ; 2,3658e-7 ; coins 5,0479951 ; seuil 16/17) | test, `TU.exe` | **(3)** −3,41e-8 (N = 384), −1,25e-8 (N = 96) ; mutation « segments demandés doublés » dans le terminal : +3,97e-4 à N = 96 (N devient 144), +3,34e-5 à N = 384 (768), rouge [M]. **(4)** 72 sommets dans chaque demi-plan θ_k, bijection, écart maximal 4,58e-7 d sur les 12 axes [M]. **(5)** aucun défaut, 1 composante, volume 33,7976 d³ [M]. Non-régression : 2,6538e-7 ; 2,3839e-7 ; 2,3658e-7 ; 5,0479951 ; n = 16 libre, 17 et 40 refusés ; 1 construction [M] | **mutation (3)** : 3,97e-4 au lieu de 5,4e-4. Doubler les segments demandés (64 → 128) donne N = 144, plus petit multiple de `lcm(8, 48) = 48` ≥ 128, et non 192 : la prédiction omettait l'arrondi de TH-3. Rouge à 40 fois le seuil. Le reste : aucun | 1 |
| H4 | Moins de 0,4 M faces pour le monoptère ionique à N = 384 [E] | `FaceCount ()` | **422 304 faces**, 211 244 sommets, 23 pièces [M, `c4_default_…`, `cgarchi-cli`] | +5,6 % : la coupole (147 456 faces, méridien de N/4 segments, TH-16) n'était pas chiffrée ; l'estimation de la faisabilité comptait « moins de 0,1 M » pour tous les anneaux hors entablement (§2). Dette Dt-221 | 4 |
| H4 | Prédictions écrites avant le premier build (2026-12-21), d = 1 sauf mention, `python -I` sur les valeurs H0 à H3. **Pièces** (TH-19) : 23 au défaut ; `marches + n + 9` : 21, 24, 19, 26 pour (marches, n) = (0, 12), (3, 12), (2, 8), (1, 16). **Faces au défaut** (d = 0,444, N = 384) : coupole, section de 194 sommets (M = 96), 73 730 sommets et 147 456 faces ; autel, 4 disques de 1 536 faces ; socle 1 536 ; fleuron 2 304 ; total **422 304 faces** (211 244 sommets) : **la prédiction de la faisabilité (moins de 0,4 M) est fausse de 5,6 %**, la coupole seule pesant 0,147 M. **R-T7** : 17 080 faces par colonne ionique (déjà vu en H0), et non 17 304. **(1)** base de la coupole = dessus de l'entablement, même `float` (11,184523582) ; sommet `float (hauteur + 199/168 + 5) = 16,18452263`, écart à `15 + 199/168` : −1,18e-6 d (ancre −4,02e-7 et arrondi `float`, ½ ulp = 9,5e-7 à 16) ; critère 1e-4 tenu avec une marge ×85 ; intrados au sommet à `16,1845 − 1`. **(2)** dessus du socle − sommet de la coupole = `1/3` à 1 ulp `float` près (+6,4e-7 prédit) ; fleuron = ancre `hauteurChapiteau` (`1/3 + 2,5e-9` en ionique, `7/6 d` en corinthien) à 2e-6 près ; bord du pied du socle sur la sphère extérieure à 2e-6 près (flèche 0,0062539 d). **(3)** invariance C_n : écart maximal ≤ 1,5e-6 d (arrondis `float` de deux sommets), au défaut et à (n, segments) = (5, 64), N = 80. **S-4** : dessus de la corniche de `3,5181874` à `5,0929238 d` (la cymaise du larmier, membre le plus saillant, est en haut : `s_haut = 102` parties, JSON) ; base de la coupole de 4 à 5 d : appui tenu, marges 0,0929 d à l'extérieur et 0,4818 d à l'intérieur ; bord extérieur de la corniche à `5,093 d` et non `≈ 5,2 d` (estimation de S-4, −0,107 d). `ValidateMesh` : aucune pièce de révolution en défaut (11 au défaut : 23 moins 12 colonnes) | tests `TEST_cgarchi_tholos_couverture`, `cgarchi-cli` | **Pièces** : 23 ; 21, 24, 19, 26 [M]. **Faces** : coupole 73 730 sommets et 147 456 faces ; défaut 422 304 faces, 211 244 sommets ; colonne ionique 17 080 faces [M]. **(1)** base − dessus de l'entablement : 0 (d = 1 et 0,444) ; sommet 16,18452263, écart à `15 + 199/168` : −1,1807e-6 d (d = 1), −5,1e-7 d (d = 0,444) ; base de r = 3,99999986 à 5,00000022 ; intrados à −0,99999905 d du sommet [M]. **(2)** socle : +6,36e-7 (ionique), −1,27e-6 (corinthien) ; fleuron − ancre : +6,3e-7 (ionique), +1,26e-6 (corinthien, ancre 1,16666668) ; bord du pied à 6,7e-7 d de la sphère, rayon 0,25, à 0,0062523 d sous le sommet [M]. **(3)** 6,03e-7 d (n = 12, N = 384), 5,71e-7 d (n = 5, N = 80) [M]. **S-4** : dessus de 3,5181874 à 5,0929238 ; marges 0,0929236 et 0,4818125 [M]. `ValidateMesh` : 11 pièces sans défaut [M] | **(2)** corinthien : −1,27e-6 et +1,26e-6, hors de la « ulp » annoncée pour la seule ionique : le haut du monoptère corinthien est à 17,68 d, l'écart de deux `float` de [16, 32) est borné par 1 ulp = 1,907e-6, sous la tolérance de 2e-6 (marge ×1,05, borne dure). Le reste : aucun | — |
| H4 (revue, M1, M2, B1) | Prédictions écrites avant le build des correctifs (2026-12-21), `python -I review_fix_predict.py` (scratchpad). **M1** : la coupole a exactement N² faces (`4 M N`, M = N/4). Refus `primitive` si N² dépasse la limite de faces par défaut du noyau (2²⁴) : à n = 12, `segments = 4096` donne N = 4128, N² = 17 040 384 > 16 777 216 → refus sans pièce de coupole (20 pièces au puits), en moins d'une seconde. **Ce refus ne couvre pas `segments = 3937`** (N = 3984, coupole 15 872 256 faces, sous 2²⁴) : le total du monoptère (16 802 304) dépasse la limite, refus `limite` du noyau après construction, inchangé. Borne effective au défaut (n = 12) : `segments ≤ 3936` (N = 3936, 16 413 408 faces). **M2** : jour du bord du pied (r = d/4) au-dessus de la facette du méridien, sans correctif : 6,028e-3 d (N = 64), 1,93e-3 d (N = 96), 3,61e-5 d (N = 384). La formule proposée par la revue, `R (1 − cos(π/segments))`, vaut 6,023e-3 à N = 64 : **insuffisante de 5e-6 d** (la facette est inclinée sous le bord). Enfoncement retenu : `R (π/segments)²` en plus (borne de `2 (1 − cos x) ≤ x²`, N ≥ segments, écrivable sans trigonométrie). Marge facette − pied prédite sur le maillage : +6,02e-3 d (N = 64), +2,99e-4 d (N = 384) ; minimum sur le domaine échantillonné (n = 4..64, segments de 7 en 7) +1,5e-6 d à N = 4080, sous la résolution `float` (½ ulp = 9,5e-7 à 16) | tests `a_dome_of_more_faces_…`, `coupole_refusals`, `c2_socle_foot_rim_is_below_the_faceted_dome` ; `cgarchi-cli` | **M1** : `segments = 4096` refusé `primitive`, sujet `tholos.coupole`, « coupole de N^2 = 17040384 faces, au-dela de la limite de 16777216 faces », 20 pièces, 0,068 s ; CLI : 4096 `primitive`, 3937 `limite`, défaut `ok` 422 304 faces. **M2** : marge corde − pied 6,0192e-3 d (N = 64), 2,9923e-4 d (N = 384), identique à 1,5e-9 près sur les 64 et 384 sommets du bord ; enfoncement sous le sommet 1,8301e-2 d et 6,588e-3 d. Formule de la revue (mutation E3, demi-enfoncement ajouté ≈ `R (1 − cos(π/segments))`) : −4,2e-6 d à N = 64. **B1** : « axes de l'anneau hors de la grille … phase x N / 360 = 0.25 non entier » [M] | tenu ; la formule `R (1 − cos(π/segments))` proposée par la revue était insuffisante (prédit et mesuré) | — |
| H5 | Rapport hauteur / diamètre intérieur de `2,02 ± 0,01` | cotes | **2,0184524** : intrados au sommet 20,1845226 d, sol 0, diamètre intérieur 9,9999995 d [M, `c2_…`] | −1,55e-3, dans la tolérance (marge ×6,5) | — |
| H5 | Prédictions écrites avant le premier build (2026-12-21), `python -I h5_predict.py` (scratchpad) sur les valeurs H0 à H4, d = 1 sauf mention. **Pièces** (TH-24) : 31 au défaut du périptère (2 marches, stylobate, 20 colonnes, entablement, mur, plafond, toit, tambour, coupole, socle, fleuron) ; `marches + n + 9` comme au monoptère : 29, 32, 35, 26 pour (marches, n) = (0, 20), (3, 20), (2, 24), (1, 16). **Faces au défaut** (d = 0,444, N = 400, multiple de `lcm(8, 80)`) : marches et stylobate 1 600 chacun ; entablement dos plan, section de 38 sommets, 30 400 faces et 15 200 sommets ; **mur à baie 4 664 faces, 2 332 sommets** (caractéristique d'Euler 0, genre 1) ; plafond et tambour 3 200 ; toit 2 400 ; coupole N² = 160 000 ; socle 1 600 ; fleuron 2 400 ; total **554 264 faces, 277 264 sommets**, dans les 0,5 à 0,7 M de la faisabilité (§2). **(1) déambulatoire** : `10 − 2 demiPlinthe − 6 = 47/18 = 2,6111111 d` (−1,0e-8), et **non 2,625 d** : la plinthe de Vignole (`25/18 d`, TO-1) est plus large que celle de la fiche (`1⅜ d`) ; écart −0,01389 d, le critère tel qu'écrit n'est pas tenable sans déplacer le mur (cause 5). **(2)** intrados à `hauteur + 199/168 + 4 + 5 = 20,1845234 d` ; rapport **2,0184523**, écart à 2,02 : −1,55e-3 (critère tenu, marge ×6,5). **(3) baie** : hauteur `5/7 (hauteur + d/2) = 7,4999997 d`, largeur `hauteur / 2,5 = 2,9999999 d`, mesurée entre les sommets des jambages au nu extérieur (r = 6) et au nu intérieur (r = 5), égales à ½ ulp `float` près ; jambages à `x' = ±1,5 d` sur leurs 8 sommets. **Cotes** : rayon des axes 9,3055556 ; dos plan à `dessusInterieur = 8,8865349 d` ; corniche à `dessusExterieur = 10,0929238 d` ; dessus de l'entablement 11,1845234 ; plafond de `10,4999996` à 11,1845234 ; toit montant de `0,9095386 d` ; tambour de 4 d ; coupole de rayon 6 d, sommet 21,1845234. **(4)** `ValidateMesh` : aucun défaut, une composante, volume positif sur le mur, le tambour, la coupole, le toit et toutes les autres pièces de révolution. **(5)** invariance C_20 de toutes les pièces sauf le mur à baie, écart ≤ 1,5e-6 d (arrondis `float` à `|z| < 32`) ; le mur, lui, n'est pas invariant (écart de l'ordre de la baie). **Monoptère** : identique au bit près (23 pièces, 422 304 faces, 211 244 sommets ; tableaux de sommets et de faces égaux à ceux d'avant H5) | `TEST_cgarchi_tholos_periptere`, `cgarchi-cli` | **Pièces** : 31 ; 29, 32, 35, 26 [M]. **Faces** : 554 264 faces, 277 264 sommets (test et `cgarchi-cli`) ; mur 4 664 faces, 2 332 sommets, Euler 0 ; entablement 38 sommets de section [M]. **(1)** côté intérieur des plinthes 8,6111106, nu extérieur du mur 6,0000002, nu intérieur 4,9999998 ; déambulatoire **2,6111104 d** (à −6,7e-7 de `47/18`, à −0,0138896 de `2,625`) [M]. **(2)** intrados 20,1845226, extrados 21,1845226, rapport 2,0184524 [M]. **(3)** largeur 3 au nu extérieur et au nu intérieur (3 aux 17 chiffres imprimés, d = 1), 8 sommets de jambage à `x' = ±1,5 d` ; hauteur 7,4999995 (`float`), plafond 10,5 [M]. **Cotes** : `dessusInterieur` 8,8865344, `dessusExterieur` 10,0929241 ; toit montant de 0,9095383, pente 0,2222221 ; tambour de 11,1845236 à 15,1845236 [M]. **(4)** 11 pièces sans défaut (2 marches, stylobate, entablement, mur, plafond, toit, tambour, coupole, socle, fleuron) ; mur fermé de genre 1 sur 8 cas de grille et d'angle (N = 8 à 4 160) [M]. **(5)** 9,59e-7 d (n = 20, N = 400), 9,31e-7 d (n = 5, N = 80) sans le mur ; mur : un sommet tourné au moins n'a aucun voisin à moins de 1e-3 d (écart infini) [M]. **Monoptère** : GLB de la CLI identiques à l'octet (md5) pour 4 jeux de paramètres ; suites H0 à H4 vertes et inchangées [M] | **(1)** 2,6111 d au lieu de 2,625 d : prédit avant le build, critère non tenable tel qu'écrit (plinthe de Vignole, TO-1) ; Dt-227. **(3)** hauteur 7,4999995 et non 7,4999997 : arrondi `float` des sommets (½ ulp = 4,8e-7 à 7,5), non compté par la prédiction. Le reste : aucun | 5 ; 1 |
| H5 (revue, H1, M1, B1) | Prédictions écrites avant le build des correctifs (2026-12-21), `python -I review_predict.py` (scratchpad), arithmétique `double` de la grammaire et de `DoDome` rejouée. **H1** : avec `epaisseur = d`, la coupole du périptère est refusée pour **28 des 415** valeurs de la grille de la revue (`d = 0,1 + 0,007 k`, 3 décimales ; premières : 0,17, 0,338, 0,709) et **192 des 2 901** valeurs au pas de 0,001 (0,167 à 0,171, 0,334, …) ; avec `epaisseur = rCoupole − rMurInt` (Sterbenz : `rMurExt / rMurInt ≈ 6/5`), **0 refus** sur les deux grilles, la base intérieure étant `rMurInt` au bit près. L'épaisseur nouvelle diffère de `d` pour 2 276 valeurs sur 2 901, d'au plus quelques ulp (`d = 0,444` : −5,55e-17 ; `d = 1` : 0) : arrondie en `float`, la coupole du périptère par défaut doit rester identique [H] ; monoptère inchangé au bit (l'alternative `monoptere` rend le même `d`), md5 des 4 GLB identiques. Seul contact de la grammaire contrôlé par un refus et calculé par une opération non exacte : la base intérieure de la coupole ; les autres contacts contrôlés sont des copies (`rCoupole = rMurExt`, dessus des appuis) ou ont une marge (mur et plinthes : 2,6 d ; coupole du monoptère et corniche : 0,09 d et 0,48 d). Coût d'une dérivation à `segments = 64` : 15 à 30 ms [E], soit 6 à 12 s pour 415 valeurs par type. **M1** : le mur de la grammaire d'essai de la revue (`exterieur = 3,55` sur une corniche symétrique d'anneau 4,3, dessus intérieur `≈ 3,51`) refusé ; mur sur tambour (`exterieur = 3,55 ≥ 3`) refusé ; périptère livré inchangé (`6 d < min(8,6111 d, 8,8865 d)`). **B1** : bornes à l'écriture la plus courte qui relit le même `double` : `0.85` et `0.84999999999999998` distincts | `TEST_cgarchi_tholos_periptere`, `cgarchi-cli` | **H1** : 0 faute sur les 5 valeurs et sur le balayage (208 valeurs au pas de 0,014 et, mesuré une fois, 415 au pas de 0,007, deux types) ; mutation `epaisseur = d` : **13 fautes** au pas de 0,014, toutes au périptère ; GLB du périptère et du monoptère identiques à l'octet ; coût 3,7 s (pas 0,014), 7,3 s (pas 0,007), soit 8,8 ms par dérivation [M]. **M1** : trois refus, mur de 4,999 dans le mur admis, grammaire livrée inchangée [M]. **B1** : `0.8500000000000001`, et non `0.84999999999999998` [M] | **B1** : la prédiction écrivait la mauvaise borne (l'intérieur de la base est `0.85` au plus court ; c'est le dessus du tambour, `rMurInt`, qui vaut `0,85 + 1 ulp`). **Coût** : 8,8 ms par dérivation, sous les 15 à 30 ms estimés. Le reste : aucun | 2 ; 4 |
| H5 (relecture, M) | Prédictions écrites avant le build (2026-12-21), `python -I facet_predict.py` (scratchpad), stations des cercles de `TholosWallMesh` rejouées en `double`. Appui : mur 5–6 m, baie 3 m à 270°, N = 80 ; nouveau mur de baie 1 m à 270°, N = 80. Pénétration maximale du cercle extérieur du nouveau mur dans le polygone intérieur de l'appui, au dessus : **+2,079e-3 m** à `exterieur = 4,999` (cas admis par le correctif de la revue), **+1,081e-3 m** à 4,998, **−9,675e-2 m** à 4,9 ; corde minimale `5 cos(π/80) = 4,996145`. **Mais `cos(π/N)` ne borne pas un appui mur** : près de ses bords de baie, un angle de la grille est retiré (moins d'un demi-pas du bord), d'où un écart entre stations jusqu'à 1,5 pas (ici 5,042° contre 4,5°) ; apothème exacte du polygone intérieur de l'appui **4,995160** (`5 cos(5,042°/2)`). Condition retenue : `exterieur <` apothème du polygone intérieur du dessus de l'appui, calculée par son producteur (`dessusInterieur cos(π/N)` pour une révolution, écart maximal des stations pour un mur) ; suffisante quels que soient les N des deux pièces (tous les sommets du mur sont sur des cercles de rayon ≤ `exterieur`). 4,999 et 4,998 refusés, 4,9 admis. Grammaire livrée : appui entablement, N = 400. Mesure sur le maillage `float` à ½ ulp près (≈ 2e-7 à r = 5). Grammaire livrée : marge `8,8865 cos(π/400) − 6 = 2,886 d`, GLB par défaut des deux types identiques à l'octet (seul un refus change) | `TEST_cgarchi_tholos_periptere`, `cgarchi-cli` | pénétrations +2,0790e-3, +1,0807e-3, −9,675e-2 m ; apothème du mur 4,9951602 sur le maillage, 4,9951601 calculée ; refus et admissions comme prédits ; GLB identiques à l'octet [M] | aucun | — |
| H5 (revue du correctif d'appui, MEDIUM 1) | Prédictions écrites avant le build (2026-12-21), `python -I h5fix/predict.py` (scratchpad), apothèmes rejouées en `double` (`TholosWallInnerApothem` réimplémentée). L'appui d'un tambour publie `min(innerApothem de son appui, dessusInterieur cos(π/N_tambour))`. **Chaîne mur → tambour → mur** (anneau 9,3, 20 colonnes ; mur `mu` 5–6, baie 3 m à 270°, N = 80 ; tambour `segments = 960`, N = 960) : apothème propre du tambour `5 cos(π/960) = 4,9999732`, du mur `mu` **4,9951601** (4,995160073960099), publiée **4,9951601** ; mur 3 / 4,999 sur le tambour (N = 960) : **refusé** (admis avant le correctif), message « appui du tambour … polygone interieur a 4.99516007… » ; 4,9951601 refusé ; **4,99516 admis** (7,4e-8 sous l'apothème), 4 pièces. **Chaîne corniche → tambour → mur** (corniche symétrique, anneau 4,3, 12 colonnes, N = 96 ; tambour `segments = 960`) : propre `3,5123383 cos(π/960) = 3,5123195`, corniche **3,5104578** (3,5104577953409932), publiée 3,5104578 ; mur 3 / 3,512 : **refusé** (admis avant), 3,51046 refusé, **3,51045 admis**, 3 pièces. **Pénétration sur maillage, appui de révolution** (LOW 3 ; cercle extérieur d'un mur N = 960 contre le polygone intérieur de la corniche N = 96) : **+1,5422e-3 m** à 3,512, **−4,578e-4 m** à 3,51, à ½ ulp `float` près (≈ 2,4e-7) ; apothème du polygone sur le maillage 3,5104578. Grammaire livrée : seul le tambour du périptère change d'apothème publiée (`min(TholosWallInnerApothem du mur, rMurInt cos(π/400))`), aucun mur posé dessus : **GLB des deux types et des deux ordres identiques à l'octet**. Ajout avant le second build (après l'écart ci-contre) : **corniche N = 960 sous tambour N = 96**, l'apothème propre du tambour est le minimum (`3,5123383 cos(π/96) = 3,5104578` contre `3,5123383 cos(π/960) = 3,5123195`) : mur 3 / 3,511 refusé, « polygone interieur a 3.51045779 » | `TEST_cgarchi_tholos_periptere`, `cgarchi-cli` | Apothèmes publiées **4,995160073960099** et **3,5104577953409932** (messages de refus) ; 4,999, 4,9951601, 3,512, 3,51046 refusés, 4,99516 (4 pièces) et 3,51045 (3 pièces) admis ; corniche fine : 3,511 refusé à 3,5104577953409932 ; chaînes du relecteur refusées par `cgarchi-cli` [M]. Maillage : apothème 3,5104577, rayon minimal 3,5123383, pénétration +1,54235e-3 et −4,5765e-4 m [M]. GLB des quatre configurations identiques à l'octet [M] | Cas existant « mur entre corde et cercle du tambour » (tambour N = 80 sur mur N = 80) : refus à **4,99516** et non 4,99614, l'apothème du mur dessous étant plus petite (non prédit). Pénétrations : ≤ 1,5e-7 de la prédiction `double`, dans la marge `float` annoncée | 1 (configuration des cas existants du test non relue avant la prédiction) |
| H6 | Prédictions écrites avant le premier build (2026-12-21), `python -I h6/predict.py` (scratchpad), sur les valeurs H0 à H5 ; comptes des colonnes corinthiennes lus dans `acanthus_improvements.md` (lot 8 : None 16 408 faces et 8 206 sommets, Light 98 936 et 49 630, Heavy 352 856 et 176 590). d = 1 sauf mention. **Défauts** inchangés : GLB des quatre configurations (deux types, deux ordres) identiques à l'octet (md5 `a634706c…`, `a0a0626a…`, `37971084…`, `1f3d87b2…`) ; monoptère 422 304 faces et 211 244 sommets, corinthien 414 240 et 207 164 ; périptère 554 264 et 277 264, corinthien 540 824 et **270 464** sommets. **R-T4** (d = 0,444, `segments` 384, ornements par un constructeur injecté) : périptère ×20 **Light 2 191 384 faces** (1 098 944 sommets), **Heavy 7 269 784** (3 638 144) ; monoptère ×12 Light 1 404 576, Heavy 4 451 616 ; tous sous 2²⁴. **Nombre de colonnes** : pièces `marches + n + 9` = 19, 21, 23 (monoptère, n = 8, 10, 12), 31, 35 (périptère, n = 20, 24) ; N = 384, 400, 384, 400, 384 ; vide entre fûts au pied `2 R sin(π/n) − d` = **2,2953296 ; 1,6609797 ; 1,2287196 ; 1,9114192 ; 1,4292375 d** ; faces à d = 0,444 : 353 984 ; 403 600 ; 422 304 ; 554 264 ; 607 932. **Coupole, référence marches comprises** : monoptère `rRef = 5 + 2 × 5/3 = 8,3333333 d` (option (b) `3 × 10/9` : même `double`) ; demi-ellipsoïde de base `[4 d, 5 d]` (appui S-4 inchangé, marges 0,0929 et 0,4818 d), hauteur `8,3333333 d`, sommet 19,5178567, intrados au sommet −1 d, socle 19,8511901, haut 20,1845234 (ionique) ; enfoncement du socle `(c/a) ×` celui de la sphère : 0,0109810 d à `segments` 384 ; marge facette − pied `(c/a) ×` celle de la sphère : 4,99e-4 d (384), 1,003e-2 d (64) ; faces inchangées (N² ; 422 304) ; `marches = 0` : `rRef = 5 d` exactement, demi-sphère. Périptère `rRef = 10 + 2 × 10/9 = 12,2222222 d` : tambour 6,2222222 d (de 11,1845234 à 17,4067456), demi-sphère de 6 d, sommet **23,4067456**, tambour + coupole 12,2222222 d au-dessus de la corniche, rapport hauteur libre / diamètre intérieur 2,2406746 ; faces inchangées. **Frise sculptée** (facteur 5/3 du bloc frise) : frise `5/8 d`, entablement `199/168 + 1/4 = 1,4345238 d`, dessus 11,4345234 ; monoptère : sommet de la coupole 16,4345234, haut 17,1011901 ; périptère : plafond de 10,4999996 à 11,4345234 (0,9345238 d), sommet 21,4345234, rapport 2,0434523, baie inchangée (7,4999997) ; dessus de la corniche aux mêmes rayons ; faces inchangées. **Corinthien** : colonne `10 d + 7,45e-8` (ancre), chapiteau `7/6 d`, pied du chapiteau `53/6 d`, fût et base `53/6 d`, fût `25/3 d` ; entablement de 10 à 11,1845239, sous-face de nu à nu du haut du fût corinthien (`rayon ± rayonHaut`, ancre non chiffrée [E] : 0,416 à 0,425 d) ; coupole 16,1845239, socle `d/3` (Dt-225), fleuron `7/6 d`, haut 17,6845239. **Montée centrale** (`marches = 0`) : 21 pièces, sol à `−d/2`, Ø au sol `10 d`, tribunal de l'autel au tiers (rayon `5/3 d`) ; 419 232 faces à d = 0,444. **Matrice** (d = 1, `segments` 64 ; type × ordre × frise × référence, 16 dérivations) : 23 ou 31 pièces ; sommet de la coupole `hauteur + 199/168 + d/4 [frise] + (5 ; 8,3333 ; 10 ; 12,2222)` de 16,1845234 à 23,6567461 ; haut = sommet + `1/3` + chapiteau. Invariance C_n (ellipsoïde, frise) ≤ 1,5e-6 d ; `ValidateMesh` : aucune pièce hors colonnes en défaut | `TEST_cgarchi_tholos_variantes`, `cgarchi-cli` | **Défauts** : md5 des quatre GLB identiques ; `colonnes=5 segments=64 d=1` et `marches=3 giron=10/9` identiques aux références H5 ; 422 304 / 211 244 ; 414 240 / 207 164 ; 554 264 / 277 264 ; 540 824 / **270 464** [M]. **R-T4** : Light ×20 2 191 384 faces (1 098 944 sommets, 0,11 s), Heavy ×20 7 269 784 (3 638 144, 0,22 s) ; ×12 1 404 576 et 4 451 616 [M]. **Colonnes** : 19, 21, 23, 31, 35 pièces ; 353 984 ; 403 600 ; 422 304 ; 554 264 ; 607 932 faces ; vides 2,2953295 ; 1,6609797 ; 1,2287195 ; 1,9114192 ; 1,4292375 d, écart ≤ 4,2e-8 [M]. **Référence** : monoptère, hauteur 8,3333330, sommet 19,5178566 (ionique), intrados au sommet −1 d, option (b) identique, `marches = 0` identique au bit ; marge du socle 4,9688e-4 (384), 1,00330e-2 (64) ; périptère : tambour 6,2222223, sommet 23,4067459, rapport 2,2406746 [M]. **Frise** : section +0,25 au `double` près ; entablement 1,4345236 ; plafond 0,9345236 ; dessus de la corniche aux mêmes rayons [M]. **Corinthien** : `10 + 7,45e-8`, chapiteau `7/6 + 8,7e-9`, `rayonHaut` 0,41926040 (dans l'intervalle [E]), sous-face −1,2e-7 et +2,3e-7 [M]. **Montée centrale** : 21 pièces, sol −0,5, Ø au sol 10,0000004, tribunal 3,3333335 [M]. **Matrice** : 16 dérivations sans faute, sommets à ≤ 7,8e-7 de la prédiction ; C_n 6,03e-7, 5,71e-7, 9,59e-7 ; `ValidateMesh` : 176 pièces sans défaut [M] | marge du socle sous la demi-ellipsoïde : 4,9688e-4 au lieu de 4,987e-4 (−0,4 %), la prédiction multipliant une marge mesurée sur le maillage `float` de la demi-sphère. Le reste : aucun | 2 |
| H6 (second passage) | Prédictions écrites avant le premier build (2026-12-21), `python -I h6b/predict.py` (scratchpad), d = 1 sauf mention ; facettes du socle rejouées sur des sommets arrondis en `float` (`struct`), ce qui manquait au premier passage. **A.1, périptère marches comprises** : tambour `4 d` (de 11,1845234 à 15,1845234), demi-ellipsoïde de base `[5 d, 6 d]` et de hauteur `rReference − 4 d = 74/9 = 8,2222222 d` (même `double` que `74/9`), intrados `(5 d, 65/9 d)` ; sommet **23,4067456** et rapport hauteur libre / diamètre intérieur **2,2406746**, inchangés ; épaisseur normale minimale de la coque `0,9857 d` vers φ ≈ 49° ; enfoncement du socle 0,0076908 d (`segments` 384, N = 400), marge facette − pied **3,1958e-4 d** (N = 400) et **1,3492e-2 d** (N = 80) ; faces inchangées (554 264 à d = 0,444) ; seul le GLB `type=periptere referenceCoupole=marches` change (`c8e2df45…`), les quatre défauts, `referenceCoupole=marches` au monoptère (`ca59c352…`), `colonnes=5 segments=64 d=1` et `marches=3 giron=10/9` identiques à l'octet. **Marge du socle au défaut du monoptère** rejouée en `float` : 4,9689e-4 (N = 384), 1,0033e-2 (N = 64), égale à la mesure du premier passage (l'écart de −0,4 % venait de l'instrument de prédiction). **LOW-4** (`marches=6 giron=3 segments=64`) : monoptère c/a = 4,6, N = 96, marge **4,6541e-2 d**, borne `(c/a) R (π/segments)²` = 5,5420e-2 ; périptère c/a = 4, N = 80, marge 3,9383e-2. **LOW-1** : seuil `8 FLT_EPSILON max(abs(z₀), abs(z₀ + hauteur))` = 1,162e-5 m sur la corniche (z₀ = 11,18) : `hauteur = 1,0000001` (intrados à 1e-7, confondu en `float` avec le dessus de la corniche) et `1,00001` refusés ; `1,0001` et `1,001` admis. **A.2, piédestaux séparés** (cubes de `2 demiPlinthe = 1,3888889 d`, hauts de `2 d`, une face normale au rayon) : axes inchangés (4,3055556 ; 9,3055556), face extérieure du cube au bord du stylobate (5 ; 10), coins à 5,0479950 et 10,0240837, volume 3,858025 d³ ; pièces `marches + 2n + 9` : **35** (monoptère), **51** (périptère) ; colonnes de 2 à 11,9999996, entablement de 11,9999996 à 13,1845234 ; monoptère : sommet de la coupole 18,1845234, haut 18,8511901 ; périptère : plafond de 12,4999996 à 13,1845234, **baie haute de 8,9285711 d et large de 3,5714285 d** (règle `5/7 zp` gardée), tambour jusqu'à 17,1845234, sommet 23,1845234, rapport 2,2184523, déambulatoire inchangé (2,6111111) ; faces à d = 0,444 : monoptère **422 448** (211 340 sommets), périptère **554 476** (277 410 sommets ; mur 4 636 faces au lieu de 4 664, baie élargie) ; contact plinthe / dessus du cube : même `float` en z, coins à ≤ 5e-7 d ; `ValidateMesh` sans défaut sur chaque cube ; invariance C_n inchangée (≤ 1,5e-6 d) ; matrice étendue à 32 dérivations, sommets montés de `2 d`. Refus nommés : cube plus étroit que la plinthe (`1⅜ d` de la fiche), cube de hauteur nulle, cubes qui se recouvriraient, face extérieure au-delà de l'appui, k hors de l'anneau. Défauts : GLB identiques à l'octet (pied de l'anneau à 0, pose et entablement inchangés au bit) | `TEST_cgarchi_tholos_variantes`, `cgarchi-cli` | **A.1** : tambour 4, coupole 8,2222223, sommet 23,4067459, rapport 2,2406746, ellipses à 1,25e-7 et 1,43e-7 ; GLB `peri_ref` `37c9bb71…`, les sept autres md5 inchangés ; marge du socle 3,1958e-4 (N = 400) et 1,34920e-2 (N = 80). **Défaut du monoptère** : 4,9688e-4 et 1,00330e-2. **LOW-4** : 4,65410e-2 (N = 96). **LOW-1** : 1,0000001 et 1,00001 refusés (seuil 1,162e-5), 1,0001 admis. **A.2** : 35 et 51 pièces ; cubes de 0 à 2, faces à ≤ 3,9e-7 d de leurs plans, volume 3,8580248 ; coins plinthe / cube 2,4e-7 d ; colonnes jusqu'à 12 (`float`) ; sommets 18,1845226 et 23,1845226 ; linteau 8,9285707, plafond 12,5, déambulatoire 2,6111110 ; faces 422 448 (211 340) et 554 476 (277 410) ; C_n ≤ 9,59e-7 ; 608 pièces sans défaut sur la matrice de 32 dérivations ; refus nommés vus ; défauts identiques à l'octet [M] | aucun (cotes `float` à ≤ 8e-7 des prédictions `double`) | — |
| H7 | Les 12 assertions des 4 fichiers modifiés par la rose rougissent, et elles seules, dans `cggraph` [M sur `2be0eb1`] | `TU` | 12 assertions rouges dans les 4 mêmes fichiers (8 tests), aucune autre [M] ; mais pas les mêmes 12 sites : 4 sont des conséquences de `kTypesAfterQ3` (comparaisons au document gelé), et deux des sites édités par la rose ne rougissent pas (`ASSERT all.size ()` non atteint, nom ajouté) | compte égal, sites différents : la prédiction initiale comptait les lignes éditées par `2be0eb1`, non les assertions en échec ; révisée avant le build (ligne suivante) | 2 |
| H7 | Prédictions écrites avant le premier build (2026-12-21), sur lecture des tests de `cggraph` et mesures de la CLI d'avant H7. **(P1) Enveloppe aux défauts** (`ParameterizedTholos`, réglages par défaut, type × ordre) : sommets et faces identiques au bit à ceux de la dérivation de la CLI (`Instantiate` de `tholos/v2` avec `type` et `ordre` seuls) ; GLB de la chaîne de la CLI (×1000, `BuildCreaseSplitMesh`, `export_glb_bytes`) de md5 `a634706c…`, `a0a0626a…`, `37971084…`, `1f3d87b2…` ; 23, 23, 31, 31 pièces ; 422 304, 414 240, 554 264, 540 824 faces. Appui : `d` écrit `"0.444"`, plus court décimal qui rend le `float` 0,444f (TH-32) ; écrit au `max_digits10` du `double` comme la rose (`0.44400000572204590`), le GLB change (md5 `39d093db…` [M, `cgarchi-cli --param d=0.44400000572204590`]). **(P2) Sites rouges de `cggraph`** avec l'entrée et sa note, tests non modifiés : **12 assertions en échec, 8 tests, 4 fichiers**, et aucune autre : `tu_cggraph_nodes.cpp` (3, `the_native_only_entries_are_named_one_by_one` : `shapes` 31 → 32, `portable` 67 → 68, `Catalog ()` 74 → 75) ; `tu_cggraph_nodes_shapes.cpp` (3 : `the_generic_adapter_…` : `CatalogShapes` 31 → 32, `ShapeBindings` 30 → 31 ; `the_shape_catalogue_joins_…` : `ASSERT classic.size () == 3u` fatal, la suite du test non exécutée) ; `tu_cggraph_shape_catalog_id.cpp` (5 : `ids.size ()` 31 → 32 ; `the_ids_are_the_node_types_…` : `ids == types` et `CatalogShapes ().size () == types + kTypesAfterQ3` ; `the_frozen_document_loads_…` : `loadedTypes == ids` ; `perCategory["classical"]` 3 → 4) ; `tu_cggraph_parameter_id.cpp` (1 : `current == before`, le nœud de la tholos entrant au document). Les 12 sites rouges ne sont pas les 12 éditions de la rose : 4 sont des conséquences de `kTypesAfterQ3`, et `all.size () == 31u` n'est pas atteint. `every_shape_node_produces_…` reste vert (maillage non vide, fini). **(P3) Refus** remontés par `LastError` à maillage vide : `colonnes = 2` « contrainte (colonnes) » ; `giron = 0,05` « contrainte (giron) » ; `colonnes = 40` « primitive (tholos.anneau) » ; `segments = 4096` « primitive (tholos.coupole) », N = 4128 (monoptère) [motifs M, CLI]. **(P4) Non-régression** : GLB de la CLI inchangés (ni CLI ni grammaire modifiées) ; `TU` complet **4 034 tests, 4 021 réussis, 0 échec, 13 ignorés, 54 désactivés, 303 suites** (+8 tests, +1 désactivé, +1 suite : `TEST_cgarchi_tholos_catalog`) ; filtre `TEST_cgarchi_tholos*:TEST_cgarchi_classical_revolve*` 120 tests de 8 suites. **(P5)** La CI de `maker` compte 32 formes : `MAKER_EXPECTED_SHAPES` 31 → 32 (non exécutable ici) | `TU`, `md5sum`, `cgarchi-cli` | **P1** : 4 GLB identiques à l'octet (`cmp`, md5 prédits), sommets et faces égaux au bit, pièces et faces prédites [M] ; **P2** : 12 assertions, 8 tests, 4 fichiers, les lignes prédites (`tu_cggraph_nodes.cpp` 288, 325, 326 ; `tu_cggraph_nodes_shapes.cpp` 161, 162, 176 ; `tu_cggraph_parameter_id.cpp` 272 ; `tu_cggraph_shape_catalog_id.cpp` 81, 99, 100, 125, 164), aucune autre ; `every_shape_node_produces_…` vert [M] ; **P3** : les quatre motifs [M] ; **P4** : 4 034 tests, 4 021 réussis, 13 ignorés, 54 désactivés, 303 suites ; filtre 120 tests de 8 suites [M] ; P5 non exécutée | aucun sur P1 à P4 ; une cote de contrôle propre au test nouveau fausse (sans marches, la corniche déborde le stylobate, §12.6) | 1 (test) |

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

## 7. Jalon H2 : bibliothèque `tholos`, soubassement et colonnes du monoptère (2026-12-20)

Fichiers créés : `src/cgarchi/shape_grammar_tholos.{h,cpp}` (namespace `cgarchi::shape_grammar`),
`src/cgarchi/data/grammar_tholos.grammar` (`tholos/v2`, fins de ligne LF), `test/tu_cgarchi_tholos_grammar.cpp` (suite
`TEST_cgarchi_tholos_grammar`, 17 tests). Fichiers modifiés : `src/cgarchi/CMakeLists.txt` (embarquement, sur le modèle de la
rose : `TholosGrammarText`), `cgarchi-cli/main.cpp` (`CmdGrammar` enregistre `tholos` et compare l'identifiant à
`tholos/v2`, au même endroit que la rose ; commentaire d'en-tête). `classical_revolve.{h,cpp}` (H1) : inchangés. Sources et test
ramassés par les `file(GLOB … CONFIGURE_DEPENDS)` ; un seul `--build` a suffi. Noyau : `git diff --stat
src/cgarchi/shape_grammar_core*` = 0 ligne [M].

API : `TholosLibrary ()`, `TholosLibrary (TholosColumnBuilder)`, `TholosGrammarText ()`, `LoadTholosGrammar`,
`TholosGrammar ()`. Terminaux :
- `tholos.revolution { section polygone m, segments 1, colonnes 1 }` : `RevolveSection` (B1), `columns = 4 colonnes` (TH-3) ;
- `tholos.colonne (ordre) { module m, elancement ratio } -> co` : une construction, ancres `hauteur`, `hauteurChapiteau`,
  `demiPlinthe`, `rayonHaut` (TH-10), aucune pièce ;
- `tholos.pose (co) { rayon m, angle deg, colonnes 1 }` : `v = R(ψ)(v₀ + r ŷ)`, `ψ = fmod(angle − 90, 360)` en `double`, un
  arrondi `float` (TH-1, TH-2) ; refus des plinthes recouvertes (TH-9).

Grammaire : `type` (monoptère seul, TH-12), `ordre` (ionique, corinthien), `d` (0,1 à 3 m, défaut 0,444), `colonnes` (4..64,
défaut 12), `marches` (0..6, défaut 2), `giron` (0,1 à 3 d, défaut 5/3), `segments` (64..4096, défaut 384). Marches de bas en
haut, stylobate, colonne construite une fois puis posée n fois à `rayon = 5 d − co.demiPlinthe` (TH-7, TH-8).

### 7.1 Critères de sortie

Prédictions écrites au §4 avant le premier build. Mesures à d = 1 sauf mention.

| Critère | Résultat |
|---|---|
| (1) Pièces | 15 au défaut (2 marches, stylobate, 12 colonnes ; `tholos.revolution` ×3 puis `tholos.pose` ×12) ; `marches + 1 + n` sur 4 couples ; 209 568 faces au défaut (d = 0,444) [M] |
| (2) Colonne k = `R(θ_k − 90°)(v₀ + r ŷ)` à 1e-5 d | écart maximal 2,654e-7 d sur les 12 colonnes ; indices des faces égaux à ceux de `v₀` [M] |
| (3) Pieds à z = 0 ; plinthes tangentes au bord du stylobate, à 1e-6 | pieds : 0 exactement ; plinthe extérieure (max de `p · u_k` sur les sommets du pied) − 5 d : 2,366e-7 d [M] |
| (4) n = 40, d = 1 : refus `primitive` qui nomme les plinthes | `primitive`, sujet `tholos.pose`, l. 66 : « plinthes recouvertes : la plinthe posee a 274.5 deg et celle posee a 274.5 + 360 x 1 / 40 deg se recouvrent (demi-cote 0.69444445 m, rayon 4.30555555 m) » ; 3 pièces au puits. Seuil : n = 16 passe, n = 17 refusé, comme prédit [M] |
| (5) Une construction par dérivation | 1 appel du constructeur injecté (enveloppe de `BuildClassicalColumnMesh`) pour n = 8, 12, 16 [M] |
| Exclusion R-T6 | `ValidateMesh` sur la colonne ionique seule : `self_intersection ×582`, `non_manifold_edge ×8` [M] : exclusion confirmée. Marches et stylobate : aucun défaut, une composante, volume positif [M] |

Autres mesures : TH-3 (2 080 axes, n = 1..64, `segments = 64`, sommet à ≤ 5e-6) ; TH-7 (sol à −1,5 / −2 / −1,5 d et rayon au sol
8,3333 / 8,3333 / 7,2222 d pour (a'), (b), (c)) ; TH-8 (colonnes 0 et n − 1 symétriques par rapport à −Y, n = 8, 12, 16) ;
ancres (TH-10) ; refus (placement de `pose` et de `revolution`, ordre inconnu, module nul, module au-delà de `FLT_MAX`, rayon nul, `colonnes = 0`, section qui
croise l'axe, périptère en `contrainte`) ; faute de la colonne imbriquée rendue en `primitive` de `tholos.colonne` (et non en
faute de la grammaire de colonne) ; corinthien : 15 pièces (fumée seulement, H6). `cgarchi-cli grammar tholos/v2 --glb` : `ok`,
15 pièces, 104 862 sommets ; `--param type=periptere` : refus `contrainte` [M].

### 7.2 Écarts

- **`rayonHaut`** (cause 1). Le premier essai prenait l'anneau du fût à `ShaftZone::vifTop` (pied du congé supérieur) :
  `0,420133 d`, rouge contre `5/12`. La diminution de `ShaftProfile` court jusqu'au sommet du bloc `fut_haut` (astragale) : le
  `⅚ d` de la source y est atteint, caché ; au haut visible du fût (`ShaftZone::top`), le rayon est `0,419021 d`. Arrêté : la
  diminution à `ShaftZone::top` (TH-10), car H3 en a besoin pour la non-pénétration de l'entablement. Le test la compare à
  `ShaftProfile::Radius` au pied de `fut_haut` (écart 0) et vérifie `UpperRadius × échelle = 5/12` à 1e-6.
- **Clé `colonnes` ajoutée** à `tholos.revolution` et à `tholos.pose` (spécification : `{ section, segments }` et
  `{ rayon, angle }`). La révolution en a besoin pour le multiple de TH-3 ; la pose, pour le refus K-H4 sans état entre
  exécutions (TH-9). Alternatives écartées : contexte de dérivation (la CLI n'en fournit pas pour la tholos, et un refus qui
  dépend de la présence d'un contexte serait muet sans lui) ; terminal de contrôle séparé (une étape de plus, oubliable). La
  cohérence entre `colonnes` et la boucle de la grammaire n'est pas vérifiée (Dt-210).
- **Garde périptère** : refus par `require` (TH-12), choisi plutôt qu'une alternative vide.
- **CLI** enregistrée dès H2, la rose le faisant au même endroit ; le critère (1) de H7 et son test restent à H7.
- **Ancres de hauteur** lues par une seconde dérivation de la grammaire de colonne (`ComputeClassicalColumnLevels`, profil
  seul), en plus de `BuildClassicalColumnMesh` : le critère (5) compte les constructions de maillage, il est tenu (Dt-212).

### 7.3 Détecteurs vus rouges

Chaque mutation temporaire, suivie d'un build et de la suite ciblée, puis restauration vérifiée par `cmp` (identique) et
rebuild final ; `TU.exe` daté après la restauration.

| Critère | Mutation | Rouge observé |
|---|---|---|
| (1) | grammaire : `for j in 0 .. marches` (une marche de trop) | 16 pièces ; 2 tests rouges |
| (2) | `Rotation rotation (angle)` au lieu de `angle − 90` | écart 7,07 d ; tangence 4,31 d |
| (3) pieds | `z + 2e-6f` dans la pose | pied à 2,0e-6 ; (2) reste vert (2,0e-6 < 1e-5) |
| (3) tangence | grammaire : `rayon = rStyl − co.demiPlinthe + d / 500000` | 2,26e-6 ; (2) reste vert |
| (4) | contrôle des plinthes neutralisé (`false &&`) | n = 40 et n = 17 dérivés sans faute ; 2 tests rouges |
| (5) | constructeur appelé deux fois | `builds = 2` pour n = 8, 12, 16 |
| TH-3 | `columns = colonnes` (multiple `lcm(8, n)` de H1) | rouge pour tous les axes de n = 24 et n = 64, et pour eux seuls |
| `ValidateMesh` marches | première face de chaque révolution retournée | 3 pièces rouges |

### 7.4 Non-régression

`TU.exe` du 2026-12-20 17:55:34, depuis un dossier du scratchpad contenant une copie de `test/data` et de
`src/cgarchi/schemas` : 500 tests de 30 suites, 499 verts, 1 sauté (`TEST_cgarchi_gothic_rose_sh_plates.instrument_reproduces_sh_table_1_on_paris`
: `CGARCHI_SH_PLATES_DIR` absent, planches hors dépôt) [M]. Suites : `TEST_cgarchi_tholos_grammar` (17),
`TEST_cgarchi_tholos_h0` (5), `TEST_cgarchi_classical_revolve` (23), `TEST_cgarchi_shape_grammar_*` (core 50, language 80,
objects 27, temple 24, column 5, doric_temple 19, doric_temple_long 17, doric_temple_frozen 7, doric_temple_properties 8),
`TEST_cgarchi_classical_temple` (32), `TEST_cgarchi_classical_temple_refinement` (9), `TEST_cgarchi_parameterized_greek_temple`
(4) et `_heavy` (2), `TEST_cgarchi_classical_column` (13), `_json` (15), `_sources` (17), `TEST_cgarchi_column_grammar_references`
(19), `TEST_cgarchi_gothic_rose*` (10 suites, 107 tests dont 1 sauté). Aucun fichier de test existant modifié (`git status
test/` : seul `tu_cgarchi_tholos_grammar.cpp`, nouveau).

Relecture avant remise : conversion `float` de `module` et `elancement` faite avant le contrôle de domaine (conversion non définie au-delà de `FLT_MAX`) ; corrigée (`PositiveFloat`), cas de refus ajouté, puis `TU.exe` du 2026-12-20 18:03:30 : `TEST_cgarchi_tholos_grammar` (17), `TEST_cgarchi_tholos_h0` (5), `TEST_cgarchi_classical_revolve` (23), 45 verts [M]. Les suites du temple, de la colonne et de la rose, qui ne lient pas ce code, n'ont pas été relancées après cette correction.

Non lancés : `TU` complet, `cggraph`, `check_*.py` de la CLI, GCC/Linux.

Temps : environ 0,3 j d'agent contre 1 à 1,5 j estimés ; écart de cause 6 (patron de la rose, R-T3 levée en H0, B1 prête).

### 7.5 Revue (2026-12-20)

`code-reviewer` : **APPROVE avec réserves**, 0 critique, 0 majeur, 2 moyens, 3 bas.
- **M1 (moyen), corrigé.** Aucun test ne rougissait sur TH-1 : la tolérance de 1e-5 d laissait passer une pose calculée
  entièrement en `float` (simulée par la revue à 9,08e-7 d). Ajout, dans `c2_c3_…`, d'une seconde assertion à d = 1 avec
  `r = 5 − ancre demiPlinthe` (le rayon du terminal, ce qui retire l'écart de cause 2) : `th1.worst_vertex_gap_d ≤ 3e-7`, en plus
  de l'assertion à 1e-5 du critère. Prédiction écrite avant exécution (§4) : ≤ ½ ulp = 2,384e-7 ; mesuré **2,3839e-7 d** [M].
  Mutation temporaire « rotation tout en `float` » dans `tholos.pose` : **9,2703e-7 d**, rouge, puis restauration vérifiée par
  `cmp`. Marge : vert à 0,79 du seuil, borne dure (½ ulp, atteinte) ; variante `float` à 3,1 fois le seuil.
- **M2 (moyen), en attente d'arbitrage de l'utilisateur.** Clé `colonnes` de `tholos.pose` et de `tholos.revolution` en
  désaccord possible avec la boucle de la grammaire (Dt-210) : non modifié.
- **B1 (bas), consigné.** Débord des coins de plinthe de 0,048 d au-delà du stylobate (TO-4, Dt-216) ; mesuré aussi par le test
  (`c3.plinth_corner_radius = 5,0479951`, assertion à `√(25 + h²)` ± 1e-6).
- **B2 (bas), consigné.** Corinthien : le tore de la base (17/24 d) dépasse la plinthe ; `rayonHaut` testé pour l'ionique
  seulement (Dt-211, Dt-213, pour H6).
- **B3 (bas), consigné.** Mesure de l'emprise en plan des chapiteaux (Dt-211) : recouvrement à n = 17, comme les plinthes.

Suites relancées après les correctifs : §7.6.

### 7.6 Suites après les correctifs de la revue (2026-12-20)

`TU.exe` du 2026-12-20 18:13:06 (reconstruit après restauration de la mutation `float`) : 309 tests de 16 suites, 308 verts,
1 sauté (`gothic_rose_sh_plates`, planches hors dépôt) [M] — `TEST_cgarchi_tholos_grammar` (17), `TEST_cgarchi_tholos_h0` (5),
`TEST_cgarchi_classical_revolve` (23), `TEST_cgarchi_shape_grammar_core` (50), `_language` (80), `_objects` (27),
`TEST_cgarchi_gothic_rose*` (10 suites, 107 tests dont 1 sauté). Le test modifié est seul en cause (aucune source de production
changée par la revue) ; les suites du temple et de la colonne n'ont pas été relancées. Noyau : `git diff
src/cgarchi/shape_grammar_core*` = 0 ligne [M].

### 7.7 Objet anneau (M2) (2026-12-20)

**Décision de l'utilisateur (2026-12-20)** : corriger M2 / Dt-210 avant H3, par un objet anneau. But : la grammaire ne doit plus
pouvoir annoncer un nombre de colonnes différent de celui qu'elle pose.

Surface (remplace celle du §7 pour la pose et la révolution) :
- `tholos.anneau(co) { rayon m, colonnes 1, phase deg } -> an` : construit une fois ; contrôle des plinthes (TH-9) ; champs
  `colonnes`, `rayon`, `phase` ; aucune pièce ;
- `tholos.pose(an) { k 1 }` : colonne k, angle `phase + 360 k/n` calculé par la bibliothèque (TH-2) ;
- `tholos.revolution(an) { section, segments }` : multiple `4n` lu sur l'anneau (TH-3) ; la clé `colonnes` disparaît.

Grammaire : `tholos.colonne` puis `tholos.anneau` en tête de l'axiome (constructeurs sans pièce, l'anneau étant lu par les
révolutions du soubassement), `phase = 270 + 180 / colonnes deg` (TH-8), boucle `for k in 0 .. an.colonnes - 1 :
tholos.pose(an) { k = k 1 }`. Ordre des pièces inchangé (marches, stylobate, colonnes).

Ce qui ne peut plus diverger, **pour un anneau** : le nombre de colonnes de la révolution (lu sur l'anneau) ; l'angle d'une pose
(calculé par la bibliothèque) ; le contrôle des plinthes (fait sur l'anneau dont les poses sont tirées). Une boucle qui pose plus
de colonnes que l'anneau n'en compte (anneau de 6, 40 poses) est refusée à la septième pose : `tholos.pose : k = 6 hors de
[0, 5]`, 6 pièces au puits ; annoncer 40 colonnes fait refuser l'anneau (0 pièce) [M,
`a_loop_cannot_pose_more_columns_than_the_ring_counts`].

Ce qui reste possible (TH-13, non détecté) : omettre un k ; poser deux fois le même k (colonnes confondues) ; poser plusieurs anneaux dont les plinthes se recouvrent entre elles (chaque anneau n'est contrôlé que contre lui-même) ; tourner une révolution sur un anneau autre que celui des poses (la grille n'est contrôlée que pour l'anneau de la révolution). La revue de l'anneau (§7.9) l'a exécuté : deux anneaux de 16
colonnes au même rayon, décalés de 11,25°, et une révolution sur un troisième anneau de 5 colonnes, se dérivent sans faute,
32 plinthes recouvertes. Le contournement n'est donc fermé que pour une grammaire à un anneau. Le noyau n'offre pas de crochet
de fin de dérivation sans modification, et un état entre exécutions de terminaux demanderait un contexte que chaque hôte
devrait fournir et clore. Décision de l'utilisateur (2026-12-20) : dette documentée (Dt-217), sans correctif tant qu'aucune grammaire à plusieurs anneaux n'apparaît. Correctifs possibles : (a) registre des plinthes posées et des grilles,
porté par un contexte exigé par les terminaux, clôture `FinishTholosDerivation` (patron de la rose) ; (b) terminal
`tholos.couronne(an)` qui pose les n colonnes d'un appel. (b) ne couvre ni les anneaux superposés ni la révolution sur un autre
anneau : seulement le k omis ou répété.

Critères :

| Critère | Résultat |
|---|---|
| Assertions H2 existantes | vertes, mêmes valeurs : 15 pièces ; 2,6538e-7 ; 2,3839e-7 ; 2,3658e-7 ; coins 5,0479951 ; n = 16 libre, n = 17 et 40 refusés ; 1 construction pour n = 8, 12, 16 ; TH-3 2 080 axes. Adapté sans affaiblir : sujet du refus `tholos.anneau` (au lieu de `tholos.pose`) et 0 pièce (au lieu de 3) [M] |
| Contournement de la revue | refusé pour un anneau ; pas entre anneaux (ci-dessus, §7.9) |
| Cas négatifs | k = 12 et k = −1 sur 12 colonnes : `k = … hors de [0, 11]` ; anneau sans colonne : `colonnes = 0 hors de [1, 4096]` ; anneau placé ; rayon nul ; k = 0,5 : `evaluation`, « compte non entier : 0.500000 » (noyau) ; phase `1e308 * 10` : `evaluation`, « resultat non fini » (noyau) [M] |
| CLI | `cgarchi-cli grammar tholos/v2 --glb` : `ok`, 15 pièces, 209 568 faces [M] |

Mutations (restauration vérifiée par `cmp`, rebuild, `TU.exe` du 2026-12-20 19:24:24) :

| Détecteur | Mutation | Rouge observé |
|---|---|---|
| k hors bornes | `Count (k, −4096, 4096)` | `a_loop_cannot_pose_…` (40 poses acceptées) et les cas k = 12, k = −1 |
| anneau sans colonne | `Count (colonnes, 0, …)` | cas « anneau sans colonne » |
| plinthes (TH-9) | contrôle de l'anneau neutralisé | `c4_…` ×2 et `a_loop_cannot_pose_…` |
| multiple de la révolution (TH-3) | `columns = n` au lieu de `4n` | `th3_…` |
| angle calculé par la pose | phase ignorée (`360 k/n` seul) | `c2_c3_…` et `th8_…` |

Le k non entier et la phase non finie sont refusés par le noyau, avant la bibliothèque : leur détecteur est celui du noyau
(`shape_grammar_core*`, à 0 ligne), qu'aucune mutation de `tholos` ne peut rougir ; le test en fixe la catégorie et le motif.

Suites : §7.8.

### 7.8 Suites après l'objet anneau (2026-12-20)

`TU.exe` du 2026-12-20 19:24:24 (MSVC Release, `windows-perso`), lancé depuis une copie de `test/data` : **503 tests, 30 suites, 502 réussis, 1 ignoré** (`gothic_rose_sh_plates`, `CGARCHI_SH_PLATES_DIR` absent) [M]. Tholos : grammaire 20, H0 5, révolution 23 ; noyau 50, langage 80, objets 27 ; temple : `shape_grammar_temple` 24, `doric_temple` 19 + 17 + 7 + 8, `classical_temple` 32 + 9, `parameterized_greek_temple` 4 + 2 ; colonne : `shape_grammar_column` 5, `classical_column` 13 + 15 + 17, `column_grammar_references` 19 ; rose : 10 suites, 107 tests dont 1 ignoré. `git diff --stat src/cgarchi/shape_grammar_core*` : 0 ligne. `cgarchi-cli grammar tholos/v2 --glb` : `ok`, 15 pièces.

### 7.9 Revue de l'objet anneau (2026-12-20)

Verdict : **APPROVE avec réserves**, 0 critique, 0 majeur, 2 moyens, 5 bas. Grammaires d'essai du relecteur : `two_rings`,
`phase_huge`, `rayon_huge`, `wrong_type`.

| Point | Constat | Traitement |
|---|---|---|
| M-1 | Plusieurs anneaux contournent le contrôle des plinthes ; une révolution sur un autre anneau n'aligne pas les axes | Contrôle entre anneaux non corrigé : dette documentée sur décision de l'utilisateur du 2026-12-20 (Dt-217). TH-3 rendu garanti pour l'anneau de la révolution : refus hors grille (TH-3) |
| M-2 | §7.7 disait le contournement fermé | §7.7, TH-3, TH-9, TH-13, Dt-210, Dt-217 énoncent la limite complète |
| B-1 | Phase 1e20 : 12 colonnes confondues | phase réduite par `fmod` à la construction de l'anneau ; test `a_huge_phase_gives_the_axes_of_its_reduced_phase` |
| B-2 | `rayon = 1e39` : conversion `float` hors plage (UB) | borne `(rayon + emprise)(1 + 2⁻⁵⁰) ≤ FLT_MAX` dans `tholos.anneau` ; cas de refus |
| B-3 | `colonnes = 4097` non testé | cas de refus |
| B-4 | `th13_` ne figeait que le k répété | `th13_what_the_ring_does_not_detect` : k répété, k omis (11 pièces), deux anneaux de 16 superposés (32 pièces), révolution sur un anneau b de 5 colonnes (phase 306, N = 80, sur la grille) pendant que les poses viennent d'un anneau a (axes à 2,5 + 5k pas de la grille) : `fault == ""` dans les quatre cas, le contrôle de grille ne portant que sur l'anneau de la révolution |
| B-5 | Narration dans le test ; « trois terminaux » ; message au passé | commentaire et nom du test réécrits ; TH-11 « quatre » ; « plinthes qui se recouvriraient : celles des colonnes a … et a … » |

Mutations (restauration vérifiée par `cmp`, rebuild, `TU.exe` du 2026-12-20 19:36:29) :

| Détecteur | Mutation | Rouge observé |
|---|---|---|
| grille de la révolution (TH-3) | contrôle neutralisé | cas « revolution hors de la grille » |
| réduction de la phase | `fmod` retiré | `a_huge_phase_…` |
| borne float du rayon | contrôle neutralisé | cas « rayon hors des float » |
| borne haute de `colonnes` | `Count (colonnes, 1, INT_MAX)` | cas « anneau de 4097 colonnes » |

La phase TH-8 passe le contrôle de grille pour n = 1..64 à `segments = 64` (`th3_…`, 2 080 axes) et la grammaire livrée
dérive ses 15 pièces : le seuil n'est pas trop serré [M].

Suites (`TU.exe` du 2026-12-20 19:43:16, reconstruit depuis la source restauree apres les mutations) : **504 tests, 30 suites, 503 reussis, 1 ignore** (`gothic_rose_sh_plates`) [M]. Tholos : grammaire 21, H0 5, revolution 23 ; noyau 50, langage 80, objets 27 ; temple 24, `doric_temple` 19 + 17 + 7 + 8, `classical_temple` 32 + 9, `parameterized_greek_temple` 4 + 2 ; colonne 5, `classical_column` 13 + 15 + 17, `column_grammar_references` 19 ; rose 10 suites, 107 tests. Noyau : 0 ligne. `cgarchi-cli grammar tholos/v2 --glb` : `ok`, 15 pieces, 209 568 faces.

## 8. Jalon H3 : entablement en anneau du monoptère (2026-12-20)

État lu : HEAD `cd2c8fb` (« tholos »), qu'un amend peut remplacer ; le code H3 était présent et non commité. Il a été repris
tel quel : la clôture n'a modifié aucune source de production (restaurations vérifiées par `cmp`, §8.4). Revue
(`/code-review`) : **APPROVE avec réserves**, 4 constats bas traités par deux corrections de commentaires, sans changer le
code (§8.7).

### 8.1 Fichiers

- Créés : `src/cgarchi/classical_tholos.{h,cpp}` (namespace `cgarchi::classical`), `test/tu_cgarchi_tholos_entablature.cpp`
  (suite `TEST_cgarchi_tholos_entablature`, 12 tests et 1 désactivé, dont 1 test et le désactivé ajoutés à la revue, §8.7).
- Modifiés : `src/cgarchi/shape_grammar_tholos.{h,cpp}` (terminal `tholos.entablement`, `RevolveOnRing` partagé avec
  `tholos.revolution`), `src/cgarchi/data/grammar_tholos.grammar` (règle `Entablement`, appelée en dernier par l'axiome),
  `test/tu_cgarchi_tholos_grammar.cpp` (compte `marches + 2 + n`, 16 pièces, 264 864 faces ; traces des comptes).
- Aucune modification CMake : sources et test ramassés par les `file(GLOB … CONFIGURE_DEPENDS)`. Noyau : `git diff --stat
  src/cgarchi/shape_grammar_core*` = 0 ligne [M].

### 8.2 API

- `classical::TholosEntablatureSection (TholosEntablatureSettings { diameter, axisRadius, shaftTopRadius, foot, face })` →
  `std::vector<SectionPoint>`, section `(r, z)` en sens direct, sommets consécutifs égaux fusionnés ; refus
  `std::invalid_argument` préfixés « TholosEntablatureSection : » ; `kTholosEntablatureScale = 13/17` ;
  `TholosEntablatureFace { Symmetric, FlatBack }`.
- `tholos.entablement(an, "symetrique" | "dos_plan") { segments 1 }` : section de l'anneau `an` (pied, `rayonHaut` et d de
  sa colonne, rayon des axes de l'anneau), révolution sur la grille de l'anneau ; une pièce (TH-14).

### 8.3 Critères de sortie et écarts

Prédictions écrites au §4 avant le premier build. Mesures à d = 1 sauf mention.

| Critère | Résultat |
|---|---|
| (1) Pied à `10 d`, sommet à `10 + 199/168 d` à 1e-5 près | pied 10 exactement (`float`), sommet −2,27e-7 d ; à d = 0,444 : 10,00000013 d et 11,18452377 d ; pied au contact du haut des colonnes posées (écart 0) [M] |
| (2) Rayon intérieur > 0, sous-face couvrant le haut du fût | `r_min = 3,5181874` ; dans le plan de chaque axe θ_k, sous-face de `R_axe − rayonHaut − 1,13e-7` à `R_axe + rayonHaut + 2,44e-7` [M]. Entre deux sommets de la grille, le cercle du haut du fût dépasse la corde extérieure de 1,378e-5 d à N = 384 et de 2,242e-4 d à N = 96, sous la borne `rayonHaut h²/8` (1,402e-5 et 2,244e-4) [M, §8.7]. L'abaque déborde de 0,1365 d de chaque côté (Dt-218) |
| (3) Volume H1 (2), à 1e-5 relatif | −3,41e-8 (N = 384), −1,25e-8 (N = 96) [M] |
| (4) Coupe à θ_k = section ×13/17 à 1e-6 près | 72 sommets dans chaque demi-plan, bijection, 4,58e-7 d sur les 12 axes [M] |
| (5) `ValidateMesh` (ajouté au plan) | aucun défaut, 1 composante, volume positif [M] |
| TH-14 (ajouté à la clôture) | colonne d'élancement 1 (haut à 9,0000005 d), d = 1,2 m, 8 colonnes au rayon 4,5 m : pied − ancre `hauteur` = −3,7e-7 ; hauteur / d − 199/168 = +9,1e-8 ; sous-face aux nus à −9,2e-8 et +7,9e-8 ; rayons extrêmes à la section de référence à −1,4e-7 et +2,4e-7 [M] |

Écarts à la spécification (faisabilité §5, H3) :
- **Signature** : `tholos.entablement(an, face) { segments }` au lieu de `tholos.entablement(co) { rayon, segments, face }`.
  L'anneau porte la colonne et le rayon des axes (TH-13) : l'entablement ne peut pas annoncer un autre rayon que celui des
  colonnes, et la grille de sa révolution est contrôlée sur l'anneau (TH-3). La face est un mot positionnel, comme l'ordre de
  `tholos.colonne`.
- **Pied** sur l'ancre `hauteur` (`10 d − 4,02e-7 d`) et non à `10 d` : contact exact avec la colonne construite ; écart
  dans la tolérance du critère (1).
- **Critère (2)** lu comme « la sous-face couvre le haut du fût de nu à nu », vrai dans le plan de chaque axe ; entre deux
  sommets de la grille, la face extérieure est une corde que le haut du fût dépasse d'au plus `rayonHaut h²/8` (§8.7). L'architrave de Vitruve est rapportée au nu
  supérieur du fût (`distance_axe = 1386/13`, `vitruve_cinq_ordres.json`, bloc `architrave`) ; l'abaque de Vignole la
  déborde (Dt-218). Gardé sur décision de l'utilisateur du 2026-12-21 : Vitruve donne lui-même un abaque de `D + D/19`
  plus large que le haut du fût, d'où un débord de ≈ 0,103 D sans Vignole ; Vignole l'élargit d'environ 0,03 d.
- **Face `dos_plan`** : refusée par la section jusqu'à H5 (TO-5).
- **Critère (5)** `ValidateMesh` ajouté (les révolutions de H1 et H2 y sont soumises).

### 8.4 Détecteurs vus rouges

Chaque mutation temporaire : copie de sauvegarde des trois sources avant la série, une mutation à la fois (remplacement
exact, une occurrence), build de `TU`, `TU.exe` postérieur à la mutation vérifié, suites `TEST_cgarchi_tholos_*` lancées
depuis le scratchpad, restauration depuis la sauvegarde et comparaison octet à octet. Après la série, `cmp` des trois
fichiers contre les copies (identiques), puis rebuild final (`TU.exe` du 2026-12-20 22:05:02). Pilote :
`mutate.py` du scratchpad de session (hors dépôt).

| Détecteur | Mutation | Rouge observé |
|---|---|---|
| (1) pièces | grammaire : `Entablement` retiré de l'axiome | 15 pièces ; 15 tests rouges (comptes 13, 16, 11, 18) |
| (1) entablement en dernier | grammaire : `Entablement` avant `Colonnade` | `c1_default_…` et 9 autres (la pièce 15 est une colonne) |
| (1) pied, TH-14 | `foot = 10 d` au lieu de l'ancre `hauteur` | **`th14_…` seul** ; les 10 tests du critère restent verts (le `float` confond `10` et `10 − 4,02e-7`) : défaut de l'instrument, d'où `th14_…` |
| (1) pied | `foot = hauteur + 2e-5 d` | `c1_…` ×2, `c2_…`, `c4_…`, `th14_…` |
| (1) sommet | `z × (1 + 2e-5)` dans la section | `c1_…` ×2, `c3_…` (2,0e-5), `c4_…`, `section_is_symmetric_…`, `th14_…` |
| (2) saillie depuis `rayonHaut` | `rayonHaut × (1 − 5e-6)` | `c2_…` (sous-face à +1,96e-6 du nu), `c4_…`, `section_…`, `th14_…` ; (3) vert (−4,0e-6) |
| (2) référence `ρ_ref` | `ρ_ref + 1` partie | `c2_…` (3,03e-3), `c3_…`, `c4_…`, `section_…`, `th14_…` |
| (2) d de la colonne | `diameter = 1` | `c1_heights_scale_with_d` (d = 0,444), `th14_…` ; tests à d = 1 verts |
| (2) rayon des axes de l'anneau | `5 d − demiPlinthe` au lieu de `an.rayon` | `th14_…` (+0,667), `terminal_refusals` ; grammaire livrée verte (même valeur) |
| (3) volume | segments demandés doublés pour `tholos.entablement` | `c3_…` (+3,97e-4 à N = 96, +3,34e-5 à N = 384) ; aussi les comptes de sommets |
| (4) coupe | face intérieure à `R_axe − e (1 + 2e-6)` | `c4_…` (1,73e-6), `section_…`, `th14_…` ; (3) vert (8,4e-7) ; (2) vert |
| (5) `ValidateMesh` | première face de l'entablement retournée | `c5_…` (`inconsistent_orientation ×3`), `c3_…` |
| face inconnue | refus remplacé par la coupe symétrique | `terminal_refusals` |
| `dos_plan` | refus de la section neutralisé | `section_refusals`, `terminal_refusals` |
| placement | `RequireIdentity` retiré de `tholos.entablement` | `terminal_refusals` |
| grille (TH-3) | contrôle neutralisé | `terminal_refusals`, et le cas de `tholos.revolution` de `TEST_cgarchi_tholos_grammar` |
| face intérieure sur l'axe | contrôle neutralisé | `section_refusals`, `terminal_refusals` (`RevolveSection` refuse avec un autre motif) |
| `diametre ≤ 0` | contrôle retiré | `section_refusals` |
| rayon des axes ≤ 0 ou non fini | contrôle retiré | `section_refusals` (cas ajoutés à la clôture : sans eux, `0` tombait sur le refus « face intérieure » et l'infini n'était pas testé [V, lecture]) |
| `rayonHaut` ≤ 0 ou non fini | contrôle retiré | `section_refusals` |
| pied non fini | contrôle retiré | `section_refusals` |
| demi-largeur ≤ 0 | contrôle neutralisé | **aucun rouge, prédit** : `e = rayonHaut + s (ρ − ρ_ref)` avec `rayonHaut > 0` et `ρ ≥ ρ_ref` sur tout le profil livré (le cas `rayonHaut = 1e-300` passe) ; branche inaccessible avec les données livrées (Dt-219) |

Non mutés, faute de chemin d'accès : « anneau du profil ni cercle ni carré » (Vitruve ionique n'a que des cercles et des
carrés), les deux `logic_error` de données absentes (Vitruve ionique, architrave), et la fusion des sommets consécutifs
égaux (constat B1, §8.7). Avec « demi-largeur ≤ 0 », cela fait **cinq** branches sans détecteur (Dt-219). Les refus partagés avec `tholos.revolution` (segments hors
domaine) ont leur détecteur en H2.

### 8.5 Non-régression

`TU.exe` du 2026-12-20 22:05:02 (MSVC Release, `windows-perso`, reconstruit après restauration des mutations), **complet**,
lancé depuis un dossier du scratchpad contenant une copie de `test/data` et de `src/cgarchi/schemas` : **3 974 tests de 299
suites, 3 961 réussis, 0 échec, 13 ignorés** (473 s) [M]. Ignorés : `gothic_rose_sh_plates` (`CGARCHI_SH_PLATES_DIR`
absent, planches hors dépôt) et 12 `ImportScad` (OpenSCAD introuvable sur le poste). Tholos : entablement 11, grammaire 21,
H0 5, révolution 23 ; noyau 50, langage 80, objets 27 ; temple : `shape_grammar_temple` 24, `doric_temple` 19 + 17 + 7 + 8,
`classical_temple` 32 + 9, `parameterized_greek_temple` 4 + 2 ; colonne : `shape_grammar_column` 5, `classical_column`
13 + 15 + 17, `column_grammar_references` 19 ; rose : 10 suites, 107 tests dont 1 ignoré. Aucun fichier de test d'une autre
suite modifié (`git status test/` : les deux fichiers de la tholos, non suivis). `git diff --stat
src/cgarchi/shape_grammar_core*` : 0 ligne [M]. `cgarchi-cli grammar tholos/v2 --glb` (binaire du 2026-12-20 22:05:11) :
`ok`, 16 pièces, 264 864 faces, 132 510 sommets (104 862 de H2 + 27 648) [M].

Non lancés : `cggraph`, `check_*.py` de la CLI, GCC/Linux (la contraction FMA de GCC peut déplacer les écarts au dernier
`float` ; aucune assertion H3 n'est au bit près entre unités de traduction, le plus serré étant l'égalité du pied au `float`
de l'ancre : le pied vaut `hauteur + s × 0`, exact avec ou sans contraction, et la révolution recopie z [H, à vérifier sur ci-linux]).

### 8.6 Temps

Code H3 écrit avant la clôture, durée non mesurée. Clôture (mesures, détecteur TH-14, 22 mutations, documents) : environ
0,1 j d'agent [E]. Estimation de la faisabilité : 0,75 à 1,25 j.

### 8.7 Revue (2026-12-20)

`code-reviewer` : **APPROVE avec réserves**, 0 critique, 0 majeur, 0 moyen, 4 bas. Traitement décidé par l'orchestrateur :
aucun changement de code ; deux commentaires corrigés.

| Point | Constat | Traitement |
|---|---|---|
| B1 | `classical_tholos.cpp:82-91` : la fusion des sommets consécutifs égaux (`push`) et le `pop_back` final ne servent jamais avec des entrées réalistes. `ProfileAssembler` fusionne déjà, les arêtes haute et basse relient `R_axe + e` à `R_axe − e` avec e > 0, et 72 = 2 × 36. La branche ne sert qu'en effondrement par arrondi : `diameter = 1e-20` et `foot = 20` donnent une section de 2 points, refusée ensuite par `RevolveSection` avec un motif moins parlant [scénario du relecteur, non exécuté]. Copie morte dans `ReferenceSection` du test | Code inchangé (décision de l'orchestrateur) ; branche inscrite à Dt-219 avec son scénario |
| B2 | Aucun contrôle de résolution `float` : une demi-largeur sous ½ ulp du rayon des axes confond les faces intérieure et extérieure, et une pièce plate est émise sans refus ; même défaut pour `tholos.pose` (H2). Inaccessible depuis la grammaire livrée (d ∈ [0,1 ; 3]) | Dette de la bibliothèque `tholos` (Dt-220), sans code. Scénario exécuté par le test désactivé `DISABLED_b2_a_half_width_below_the_float_resolution_is_not_refused` : colonne ionique de module 1e-9 m et d'élancement 1, anneau de rayon 1 m à 1 colonne et phase 90, entablement à 8 segments. Résultat : aucune faute, une pièce, **1 seul rayon `float`** parmi ses sommets, `ValidateMesh` : `degenerate_face ×1152, duplicate_face ×1136, non_manifold_edge ×8, non_manifold_vertex ×8`, volume 2,0e-23 [M] |
| B3 | `shape_grammar_tholos.cpp:32-36` : le commentaire « relatif a la hauteur du profil » était sur `kGridSlack` (en pas de grille) au lieu de `kShaftTopSlack` | Commentaire déplacé sur `kShaftTopSlack` |
| B4 (a) | Nombre de branches sans détecteur incohérent : « deux » au §1, « trois » à Dt-219 | **Cinq** partout (§1, §8.4, Dt-219) : demi-largeur ≤ 0, anneau ni cercle ni carré, `logic_error` sur deux sites (Vitruve ionique, architrave), fusion de B1 |
| B4 (b) | La couverture « à 1e-6 près » de la sous-face ne vaut qu'aux axes θ_k : entre deux sommets, la corde extérieure coupe le cercle du haut du fût d'au plus `r h²/8` ; estimation du relecteur : ≈ 1,4e-5 d à N = 384, 2,2e-4 d à N = 96 [E] | **Mesuré** par le test `c2_between_the_grid_vertices_the_shaft_top_passes_the_soffit_by_at_most_r_h2_over_8`. Le cercle du haut du fût de chaque colonne est échantillonné (20 000 points × 12 colonnes) contre les polygones inscrits de la sous-face. Dépassement de la corde extérieure : **1,378e-5 d (N = 384), 2,242e-4 d (N = 96)**, sous `rayonHaut h²/8` = 1,402e-5 et 2,244e-4 ; côté intérieur, marge +1,13e-7 (le polygone inscrit s'écarte vers l'axe) [M]. Assertions : dépassement > 0 et ≤ `rayonHaut h²/8 + 1e-6`. Précisé au §1, TH-14, §4, §8.3, TO-2 (`classical_orders_implementation.md`), dans l'en-tête du test et le commentaire de `classical_tholos.h` |

Le fût construit est un polygone de 48 côtés (`radialSegments`, TH-11) : sa face recule d'environ `tan(π/48) ≈ 0,065` par
unité d'arc, plus vite que la corde de la sous-face (`h/2 ≈ 0,008`). Le maillage du fût passerait donc sous la corde même là
où le cercle la dépasse [E, raisonnement sur les pentes, non mesuré sur le maillage, l'orientation des sommets du fût par
rapport à θ_k n'ayant pas été lue].

Mutation (restauration vérifiée par `cmp`, rebuild) : `rayonHaut × (1 − 5e-6)` (M5 du §8.4) rend aussi rouge le nouveau test
`c2_between_…` (dépassement poussé au-delà de la borne), en plus des quatre tests déjà rouges.

Suites après la revue : `TU.exe` du 2026-12-20 22:22:56 (MSVC Release, `windows-perso`, reconstruit après restauration),
depuis la copie du scratchpad : `TEST_cgarchi_tholos_*` et `TEST_cgarchi_classical_revolve`, **61 tests, 61 réussis**
(entablement 12 + 1 désactivé, grammaire 21, H0 5, révolution 23) [M]. `cgarchi-cli` du 2026-12-20 22:23:05 : `ok`,
16 pièces, 264 864 faces. Noyau : 0 ligne. Le `TU` complet n'a pas été relancé après la revue : la revue n'a changé que deux
commentaires de production et le fichier de test de la suite ; le dernier `TU` complet est celui du §8.5.

## 9. Jalon H4 : couverture et autel du monoptère, fin du MVP (2026-12-21)

État lu : HEAD `cd2c8fb` (« tholos »), qu'un amend peut remplacer ; le code H3 et ses documents, non commités, sont la base.
Agent `developer`. Revue (`/code-review`) : à faire.

### 9.1 Fichiers

- Créé : `test/tu_cgarchi_tholos_couverture.cpp` (suite `TEST_cgarchi_tholos_couverture`, 12 tests ; 13 depuis la revue, §9.9).
- Modifiés :
  - `src/cgarchi/shape_grammar_tholos.{h,cpp}` : `tholos.entablement` rend un objet et trois ancres (TH-15) ; terminal
    `tholos.coupole` (TH-16) ; options de révolution sur l'anneau extraites de `RevolveOnRing` (`RingRevolveOptions`),
    la coupole ayant besoin de N avant de construire son méridien ; en-tête (terminaux, refus, TH-1 à TH-19) ;
  - `src/cgarchi/data/grammar_tholos.grammar` : `let` de la couverture et de l'autel, `Entablement … -> en`, règles
    `Autel`, `MarcheAutel`, `Couverture`, `Socle`, `Fleuron`, appelées par l'axiome après `Entablement` (TH-19) ;
  - tests existants, **adaptés parce que le nombre de pièces change par construction** (TH-19 : `marches + n + 9` au lieu
    de `marches + 2 + n`), sans autre assertion touchée ni affaiblie :
    - `test/tu_cgarchi_tholos_grammar.cpp` : 9 comptes (16 → 23 ; `2u + count` → `9u + count` ; 18 → 25 ;
      `4u + n` → `11u + n` ; 12 → 19 ; cas 14, 17, 12, 19 → 21, 24, 19, 26), commentaire d'en-tête (1) ; test
      `c1_piece_count_is_steps_plus_two_plus_columns` **renommé** `c1_piece_count_is_steps_plus_columns_plus_nine` ;
    - `test/tu_cgarchi_tholos_entablature.cpp` : 2 comptes (16 → 23) ; test
      `the_entablature_is_the_last_piece_of_the_monoptere` **renommé** `the_entablature_follows_the_columns_of_the_monoptere`
      (l'entablement garde l'indice 15, il n'est plus la dernière pièce).
- Aucune modification CMake : le test est ramassé par le `file(GLOB … CONFIGURE_DEPENDS)` (un second `--build` a été
  nécessaire). Noyau : `git diff src/cgarchi/shape_grammar_core*` = 0 ligne [M].

### 9.2 API

- `tholos.entablement(an, face) { segments 1 } -> en` : inchangé pour la pièce ; rend en plus l'objet `entablement` et les
  ancres `sommet`, `dessusInterieur`, `dessusExterieur` (m). Liaison facultative.
- `tholos.coupole(en) { rayon m, epaisseur m, segments 1 } -> cp` : une pièce ; ancre `sommet` (m).
- Socle, fleuron, marches de l'autel et autel : `tholos.revolution(an)` (B5 réalisée par B1, sans terminal nouveau).

### 9.3 Conventions arrêtées

Toutes **[H] décidées par l'agent `developer`** (convention, pas décision utilisateur), au registre §3 et au §10.25 :

| Question | Arrêt | Appui |
|---|---|---|
| Raccord coupole / corniche | base de la coupole sur le dessus de l'entablement (ancre `en.sommet`, même `double`) ; refus si la base sort du dessus de la corniche (TH-15, TH-16) | fiche §9.4 (« posée sur la corniche ») ; S-4 |
| Coupole | rayon `5 d`, épaisseur `d`, méridien de N/4 segments (TH-16, TO-6) | fiche §9.4 ; QH-5 |
| Socle et fleuron | tronc de cône `d/4 → d/6` haut de `d/3` au-dessus du sommet, pied enfoncé jusqu'à la sphère ; bouton `d/8`, `d/6`, `d/16`, pointe, haut de l'ancre `hauteurChapiteau` (TH-17, TO-9) | fiche §9.4, §9.6, §9.7 ; QH-7 ; profils [H] (S-5) |
| Autel | 4 cercles équidistants au tiers (`k × 5/12 d`), contremarche `d/2`, autel cylindrique de `2 d` (TH-18, TO-10) | fiche §9.4 (« dimensions libres ») ; Perrault (pl. XXXIV, notes sur V2 et V3) ; III.4.4 |
| Ordre des pièces | soubassement, colonnes, entablement, autel, couverture (TH-19) | esquisse de la faisabilité (§3) |
| Surface des terminaux | entablement lié par `-> en` ; un seul terminal nouveau (`tholos.coupole`) | spécification §8.3 (liaison facultative) |

À confirmer par l'utilisateur, sans bloquer H4 (le défaut ionique n'en dépend pas, ou la fiche laisse le choix) :
- **hauteur du socle** : `d/3` écrite (fiche), et non lue sur l'ancre comme le fleuron ; le critère (2) du plan se lit des deux
  façons, identiques en ionique, distinctes en corinthien (`d/3` contre `7/6 d`) : Dt-225, avant H6 ;
- **autel** : le tiers de Perrault impose un giron de `5/12 d`, sous le minimum de III.4.4 (Dt-222) ;
- **profils du socle et du fleuron** : sans source (Dt-223).

### 9.4 Critères de sortie

Prédictions écrites au §4 avant le premier build. Mesures à d = 1 sauf mention.

| Critère | Résultat |
|---|---|
| (1) Sommet de la coupole à `16,185 d` à 1e-4 près | `15 + 199/168 − 1,18e-6 d` (d = 1), `− 5,1e-7 d` (d = 0,444) ; base au contact du dessus de l'entablement (écart 0, même `float`) ; épaisseur `d` : base de r = 4 à 5 d, intrados à `sommet − d` [M] |
| (2) Fleuron et socle de `d/3`, lus sur l'ancre `hauteurChapiteau` | socle : `1/3 + 6,4e-7` au-dessus du sommet ; fleuron : ancre `+ 6,3e-7` ; au corinthien, fleuron = ancre `7/6 d` `+ 1,26e-6`, socle `1/3 − 1,27e-6` ; bord du pied du socle à 6,7e-7 d de la sphère extérieure [M] |
| (3) Invariance C_n à 1e-5 d | 6,03e-7 d (n = 12, N = 384, 211 244 sommets), 5,71e-7 d (n = 5, N = 80) [M] |
| (4) Nombre de pièces prédit | 23 au défaut ; `marches + n + 9` : 21, 24, 19, 26 [M] |
| Faces (§4, faisabilité) | 422 304 au défaut, coupole 147 456 : la prédiction « moins de 0,4 M » est fausse (Dt-221) [M] |
| R-T7 | 17 080 faces par colonne ionique, et non 17 304 : **levée** [M] |
| S-4 : appui sur la corniche | dessus de la corniche de `3,5182 d` à `5,0929 d` ; base de la coupole `[4 d, 5 d]` : marges 0,0929 d (extérieur) et 0,4818 d (intérieur) [M]. Bord extérieur de la corniche à `5,093 d`, et non `≈ 5,2 d` (estimé par S-4) |
| `ValidateMesh` sur chaque pièce fermée (colonnes exclues, R-T6) | 11 pièces (2 marches, stylobate, entablement, 3 marches de l'autel, autel, coupole, socle, fleuron) : aucun défaut, une composante, volume positif [M] |
| TH-16 : coupole sur la grille de l'anneau (ajouté, §9.6) | chaque axe θ_k porte un sommet de la base extérieure à 1,9e-7 d près (n = 12 et 5, `segments = 64`) [M] |
| TH-18 : autel | rayons 5/3, 5/4, 5/6, 5/12 d ; dessus à 0,5, 1, 1,5, 3,5 d, à 1e-6 près [M] |

**Si la coupole ne s'appuie pas sur la corniche** (rayon > `dessusExterieur`, ou rayon − épaisseur < `dessusInterieur`) :
`tholos.coupole` refuse, catégorie `primitive`, avant toute pièce de la coupole (« coupole hors de l'appui de la corniche :
base de r = 4.2 a 5.2 m, dessus de la corniche de r = 3.51818751 a 5.0929236 m » pour un rayon de 5,2 d ; de même pour une
épaisseur de 1,6 d, base de 3,4 à 5 d) ; l'entablement, déjà émis, reste au puits (1 pièce) [M,
`s4_a_dome_off_the_cornice_top_is_refused`]. Sans ce refus, la coupole serait émise en porte-à-faux, son bord de base dans le
vide au-delà de la corniche (ou en dedans de sa face intérieure), sans autre signal : aucun contrôle de contact n'existe entre
pièces. Conséquence pour H6 : une coupole de `8,33 d` faite d'une demi-sphère serait refusée (Dt-224).

### 9.5 Écarts

- **Critère (1)** écrit sur la valeur arrondie de la fiche (`16,185 d`) : le sommet réel est `15 + 199/168 = 16,18452 d`, à
  4,8e-4 d de `16,185`, au-delà de la tolérance de 1e-4. Le test compare à `15 + 199/168`, comme H3 comparait le sommet de
  l'entablement à `10 + 199/168` et non à `11,185` (cause 5 : critère non tenable tel qu'écrit).
- **Faces** : 0,422 M au lieu de moins de 0,4 M (cause 4, Dt-221).
- **S-4** : bord extérieur de la corniche à `5,093 d` contre `≈ 5,2 d` estimés ; l'appui tient avec 0,093 d de marge.
- **Mutation D9** : la coupole tournée d'un demi-pas de grille restait verte. Une révolution complète dont N est multiple de n
  est invariante par C_n quelle que soit sa phase ; le critère (3) ne pouvait donc pas la voir. C'est la conception de la
  mutation qui était fausse, et elle a révélé qu'aucun test ne vérifiait la grille de la coupole (TH-16) : test
  `th16_each_column_axis_carries_a_vertex_of_the_dome_base` ajouté, rouge sur D9 ; mutation D9b (N non multiple de n, grille
  non contrôlée) ajoutée pour rougir le critère (3) par une révolution.
- **Critère (2), corinthien** : écarts de ±1,27e-6, au-delà de la « ulp » prédite pour l'ionique ; borne dure 1,907e-6 (1 ulp
  `float` sur [16, 32)), sous la tolérance de 2e-6.

### 9.6 Détecteurs vus rouges

Pilote `mutate_h4.py` du scratchpad de session (hors dépôt), sur le modèle de H3 : sauvegarde des sources avant la série, une
mutation à la fois (remplacement exact, une occurrence par motif), build de `TU`, `TU.exe` postérieur à la mutation vérifié,
suites `TEST_cgarchi_tholos_*` depuis le scratchpad, restauration depuis la sauvegarde et comparaison octet à octet
(« identique » pour les 26 exécutions). Après la série : `cmp` de `shape_grammar_tholos.cpp`, `grammar_tholos.grammar` et
`classical_revolve.cpp` contre la sauvegarde (identiques), rebuild final (`TU.exe` du 2026-12-21 00:27:00).

| # | Détecteur | Mutation | Rouge observé |
|---|---|---|---|
| D1 | (1) sommet | grammaire : `rCoupole = rStyl + d / 1000` | `c1_…` (+1,0e-3 d), `c2_socle_foot_…` |
| D2 | (1) contact de la base | `z0 = sommet + 1e-5 × rayon` | `c1_…` (base − dessus = 4,96e-5 ; sommet vert à 5,0e-5), `s4_the_dome_rests_…` (ancre) |
| D3 | (1) épaisseur d (QH-5) | grammaire : `epaisseurCoupole = d / 2` | `c1_…` (base intérieure 4,5 d, intrados −0,5 d) |
| D4 | méridien N/4 | `fullTurn / 8` | `c4_default_…` (36 866 sommets, 73 728 faces) |
| D5 | (2) fleuron sur l'ancre | grammaire : `Fleuron(…, d / 3)` | `c2_socle_of_d_3_…` au corinthien seul (−0,8333) ; l'ionique ne distingue pas |
| D6 | (2) socle de d/3 | grammaire : `hSocle = d / 3 + d / 100000` | `c2_socle_of_d_3_…` (+1,0e-5) |
| D7 | (2) pied du socle sur la sphère | grammaire : pied à `zs` (flèche omise) | `c2_socle_foot_…` (0,00625 d hors de la sphère) |
| D8 | (3) C_n, colonnes | pose : `angle + 1e-3` deg pour k = 0 | `c3_…` (8,8e-5 d), et `c2_c3_…`, `th8_…` de H2 |
| D9 | (3) C_n, révolution | coupole tournée d'un demi-pas | **aucun rouge au premier passage** (§9.5) ; rouge ensuite : `th16_…` (0,164 d) ; `c3_…` vert (7,9e-7), par construction |
| D9b | (3) C_n, révolution | coupole à N = multiple de 8, grille non contrôlée | `c3_…` (n = 5 : aucun sommet à moins de 1e-3), `th16_…` |
| D10 | (4) pièces | grammaire : `Autel` retiré de l'axiome | 18 tests rouges dans les trois suites : `c4_…` ×2 (19 pièces), les comptes de H2 et H3, et les tests indexés de la couverture |
| D11 | `ValidateMesh` | première face de la coupole retournée | `every_piece_but_the_columns_…` |
| D12 | S-4, refus | contrôle d'appui neutralisé | `s4_a_dome_off_…` (deux cas dérivés sans faute) |
| D21 | S-4, bord intérieur | clause `inner < dessusInterieur` retirée | `s4_a_dome_off_…`, cas « intérieur » seul |
| D22 | S-4, bord extérieur | clause `outer > dessusExterieur` retirée | `s4_a_dome_off_…`, cas « extérieur » seul |
| D13 | épaisseur ≥ rayon | contrôle neutralisé | `coupole_refusals` (motif d'appui à la place) |
| D14 | placement | `RequireIdentity` retiré de `tholos.coupole` | `coupole_refusals` |
| D23 | épaisseur ≤ 0 | `Value` au lieu de `Positive` | `coupole_refusals` |
| D24 | rayon ≤ 0 | `Value` au lieu de `Positive` | `coupole_refusals` (motif « rayon = 0 <= 0 » absent) |
| D15 | ancre `sommet` de l'entablement | `+ 1e-3` | `s4_the_dome_rests_…` |
| D16 | ancre `dessusExterieur` | `+ 1e-3` | `s4_the_dome_rests_…` |
| D17 | ancre `sommet` de la coupole | `+ 1e-3` | `s4_the_dome_rests_…`, `c2_socle_of_d_3_…`, `c2_socle_foot_…` |
| D18 | autel, rayons | grammaire : `gironAutel × 1,001` | `th18_…` |
| D19 | autel, hauteur | grammaire : `hAutel = 2,001 d` | `th18_…` |
| D20 | ordre TH-19 | grammaire : `Couverture` avant `Autel` | 7 tests de la couverture : `c4_…` ×2, `c1_…`, `c2_…` ×2, `s4_the_dome_rests_…`, `th18_…` ; comptes de H2 et H3 verts (même nombre de pièces) |

Le type de l'objet de `tholos.coupole` (un anneau à la place d'un entablement) est refusé au chargement par le noyau
(`type`) : son détecteur est dans `shape_grammar_core*`, à 0 ligne, et le test n'en fixe que la catégorie.

### 9.7 Non-régression

`TU.exe` du 2026-12-21 00:27:00 (MSVC Release, `windows-perso`, reconstruit après restauration des mutations), **complet**,
lancé depuis un dossier du scratchpad contenant une copie de `test/data` et de `src/cgarchi/schemas` : **3 987 tests de 300
suites, 3 974 réussis, 0 échec, 13 ignorés** (482 s) [M] ; 53 désactivés. Ignorés : `gothic_rose_sh_plates`
(`CGARCHI_SH_PLATES_DIR` absent) et 12 `ImportScad` (OpenSCAD introuvable), comme en H3. Écart au §8.5 : +13 tests (la suite
`TEST_cgarchi_tholos_couverture`, 12, et le test ajouté à la revue H3) et +1 suite. Tholos : couverture 12, entablement 12
(+ 1 désactivé), grammaire 21, H0 5, révolution 23 ; noyau 50, langage 80, objets 27 ; temple : `shape_grammar_temple` 24,
`doric_temple` 19 + 17 + 7 + 8, `classical_temple` 32 + 9, `parameterized_greek_temple` 4 + 2 ; colonne :
`shape_grammar_column` 5, `classical_column` 13 + 15 + 17, `column_grammar_references` 19 ; rose : suites vertes, 1 ignoré.
Fichiers de test d'autres suites : aucun modifié. `git diff src/cgarchi/shape_grammar_core*` : 0 ligne [M].

`cgarchi-cli` du 2026-12-21 00:27:13 : `grammar tholos/v2 --glb tholos.glb` : `ok`, **23 pièces, 422 304 faces, 211 244
sommets**, GLB de 11 949 556 octets ; `--param ordre=corinthien` : `ok`, 207 164 sommets [M].

Non lancés : `cggraph` (la tholos n'y est pas exposée avant H7), `check_*.py` de la CLI, GCC/Linux. Sous GCC (contraction
FMA), les assertions H4 au bit près sont : le contact base de la coupole / dessus de l'entablement (même `double` copié, exact
avec ou sans contraction) ; l'égalité du pied du fleuron et du dessus du socle (même expression `cp.sommet + hSocle`,
évaluée deux fois par le noyau) ; les sommets d'axe à `x = y = 0` (r = 0 multiplié par cos et sin) [H, à vérifier sur
ci-linux].

### 9.8 Temps

Environ 0,15 j d'agent [E] (conventions, code, 12 tests, 25 mutations en 26 exécutions, documents), contre 0,5 à 0,75 j estimés par la
faisabilité ; écart de cause 6 (B1 et le patron de révolution sur l'anneau prêts depuis H3).

### 9.9 Revue (2026-12-21)

`code-reviewer` : **APPROVE avec réserves**, 0 critique, 0 majeur, 2 moyens, 3 bas, 1 note. Traitement décidé par
l'orchestrateur ; prédictions au §4 (ligne « H4 (revue …) ») écrites avant le build des correctifs.

| Point | Constat | Traitement |
|---|---|---|
| M1 (moyen) | La coupole coûte N² faces. `segments = 3937` (N = 3984) et `4096` échouaient en `limite` après 8 s de construction, dans le domaine déclaré 64..4096. Hors grammaire, jusqu'à 65 536 segments : `CheckSection` O(n²) sur ~32 770 sommets, puis ~2e9 sommets alloués avant le contrôle du noyau ; `std::bad_alloc` n'est pas capté par `Geometry` et sortirait de `Derive` hors `GrammarError` | `DoDome` calcule N² (`(2M − 1) × 2N + 2N`, égal au compte du maillage du test `c4_default_…`) et refuse `primitive` si N² > `DerivationLimits ().faces`, lu sur la valeur par défaut (le terminal ne voit pas les limites de la dérivation), avant la section. Le refus de la coupole commence à N > 4096 ; 3937 (N = 3984, coupole 15 872 256 faces) reste refusé `limite` par le noyau, le total du monoptère (16 802 304) dépassant 2²⁴ (prédit, puis mesuré à la CLI). Domaine inchangé ; borne effective au défaut `segments ≤ 3936` dans TH-16 et Dt-221. Test `a_dome_of_more_faces_than_the_derivation_limit_is_refused_before_construction` : `segments = 4096`, `primitive`, sujet `tholos.coupole`, 20 pièces sans coupole, 0,068 s (assertion < 5 s) [M] |
| M2 (moyen) | Pied du socle enfoncé sous la sphère analytique, pas sous la coupole facettée : bord au-dessus de la facette de 3,6e-5 d (N = 384), 1,9e-3 d (N = 96), 6,0e-3 d (N = 64) ; test comparant à la sphère, à N = 384 seul | Enfoncement `flecheSocle + rCoupole (π/segments)²` (`enfoncementSocle` de la grammaire). La formule proposée, `R (1 − cos(π/segments))`, a été prédite insuffisante de 5e-6 d à N = 64 (la facette est inclinée sous le bord) et mesurée telle par la mutation E3 (−4,2e-6 d). Test remplacé par `c2_socle_foot_rim_is_below_the_faceted_dome` : pour chaque sommet du bord du pied, corde du méridien extérieur qui l'encadre en rayon dans son demi-plan, à `colonnes = 12, segments = 384` et `colonnes = 4, segments = 64` ; marge 2,99e-4 d et 6,02e-3 d [M] ; assertions marge > 0 et ≤ `R (π/segments)²` + 2e-6. TH-17, TO-9, Dt-223 et le commentaire du test corrigés |
| B1 (bas) | Refus de grille de `tholos.coupole` sans test qui rougit | Cas ajouté à `coupole_refusals` : phase 0,9375 deg (360/384), entablement à 384 segments, coupole à 96 ; refus « axes de l'anneau hors de la grille … 0.25 non entier », 1 pièce (la colonne) [M] |
| B2 (bas) | Fichier de test plus récent que `TU.exe` (commentaires édités après le build) | `TU` reconstruit, suites tholos et `TU` complet relancés (§9.9, fin) |
| B3 (bas) | Socle et fleuron tournent sur `an`, la coupole sur l'anneau de `en` : couplage tenu par la seule grammaire | Phrase dans TH-17 et Dt-217 |
| Note | `epaisseur = 1e-7`, `rayon = 5` : base r = 4,9999999 et 5 confondues en `float`, faces dégénérées, sans refus | Ajoutée à Dt-220, sans code |

Mutations (pilote `mutate_h4.py`, sauvegarde rafraîchie avant la série, restauration « identique » pour les 4, `cmp` final
identique, rebuild) :

| # | Détecteur | Mutation | Rouge observé |
|---|---|---|---|
| E1 | M1, refus de faces | `if (false && faces > faceLimit)` | `a_dome_of_more_faces_…` (faute `limite` du noyau, 1,43 s) |
| E2 | M2, enfoncement | `enfoncementSocle = flecheSocle` | `c2_socle_foot_rim_is_below_…` (−3,65e-5 d à N = 384, −6,03e-3 d à N = 64) |
| E3 | M2, borne | terme `R (π/segments)²` divisé par 2 | `c2_socle_foot_rim_is_below_…` (N = 64 seul : −4,16e-6 d ; N = 384 vert, +1,31e-4) |
| E4 | B1, grille de la coupole | contrôle de grille sauté pour `tholos.coupole` | `coupole_refusals` (aucune faute) |

Suites après la revue : `TU.exe` du 2026-12-21 00:53:57 (MSVC Release, `windows-perso`, reconstruit après restauration,
postérieur à tous les fichiers modifiés), `TEST_cgarchi_tholos_*` et `TEST_cgarchi_classical_revolve` depuis le scratchpad :
**74 tests, 74 réussis** [M]. `TU` complet, même `TU.exe`, depuis le scratchpad : **3 988 tests de 300 suites, 3 975 réussis, 0 échec, 13 ignorés** (488 s), 53 désactivés [M] ; +1 test par rapport au §9.7 (le test de M1) ; ignorés comme au §9.7. `cgarchi-cli` du 2026-12-21 00:54:10 : défaut `ok`, 23 pièces,
422 304 faces, 211 244 sommets ; `--param segments=3937` : `limite` ; `--param segments=4096` : `primitive`, sujet
`tholos.coupole` [M]. Noyau : `git diff src/cgarchi/shape_grammar_core*` : 0 ligne [M].

## 10. Jalon H5 : périptère (2026-12-21)

État lu : HEAD `cd2c8fb` (« tholos »), qu'un amend peut remplacer ; le code H4 et ses documents, non commités, sont la base.
Agent `developer`. Revue (`/code-review`) : à faire.

### 10.1 Fichiers

- Créé : `test/tu_cgarchi_tholos_periptere.cpp` (suite `TEST_cgarchi_tholos_periptere`, 16 tests).
- Modifiés :
  - `src/cgarchi/classical_tholos.{h,cpp}` : dos plan construit (`TholosEntablatureFace::FlatBack`, TO-5) ; mur à baie
    `TholosWallSettings`, `TholosWallMesh` (TH-21, TO-7) ;
  - `src/cgarchi/shape_grammar_tholos.{h,cpp}` : objet `appui` (renommé depuis `entablement`, TH-22), terminaux `tholos.mur`
    et `tholos.tambour`, `tholos.coupole` sur tout `appui` ; en-tête (terminaux, refus, TH-1 à TH-24) ;
  - `src/cgarchi/data/grammar_tholos.grammar` : `require type == "monoptere"` retiré ; `colonnes` et `giron` à 0 par défaut
    (TH-20) ; `let` par type ; règles `Cella`, `CellaSousPlafond`, `Toit`, alternatives gardées de `Autel`, `Cella`,
    `Couverture` ;
  - tests existants, **3 assertions remplacées**, aucune affaiblie hors de ce que H5 rend faux par construction :
    - `test/tu_cgarchi_tholos_grammar.cpp` : `periptere_is_refused_until_h5` (refus `contrainte`, sujet `type`)
      **remplacé** par `periptere_is_derived_by_the_type_guards` (aucune faute, 31 pièces) ;
    - `test/tu_cgarchi_tholos_entablature.cpp` : `section_refusals`, le dos plan attendait le refus « non construite » et
      attend désormais l'absence de refus ; `terminal_refusals`, le cas « dos plan non construit » retiré (le terminal ne
      refuse plus `"dos_plan"`).
- Aucune modification CMake : le test est ramassé par le `file(GLOB … CONFIGURE_DEPENDS)` (second `--build` nécessaire).
  Noyau : `git diff src/cgarchi/shape_grammar_core*` = 0 ligne [M].

### 10.2 API

- `tholos.entablement(an, face) { segments 1 } -> en` : inchangé ; `face = "dos_plan"` construit ; l'objet rendu est de type
  `appui`.
- `tholos.mur(appui) { interieur m, exterieur m, pied m, largeurBaie m, hauteurBaie m, angleBaie deg, segments 1 } -> mu` :
  une pièce, du pied au dessus de l'appui ; objet `appui` et ancres `sommet`, `dessusInterieur`, `dessusExterieur`.
- `tholos.tambour(appui) { hauteur m, segments 1 } -> tb` : une pièce, anneau du dessus de l'appui ; objet `appui`, mêmes
  ancres.
- `tholos.coupole(appui) { rayon m, epaisseur m, segments 1 } -> cp` : inchangé hors du type de l'argument.
- C++ : `classical::TholosWallMesh (const TholosWallSettings &)` (`classical_tholos.h`), refus `std::invalid_argument`
  préfixé `TholosWallMesh : ` ; `classical::TholosWallInnerApothem (const TholosWallSettings &)` (relecture, §10.9) :
  distance de l'axe au polygone des stations du cercle intérieur, mêmes refus.
- Plafond et toit : `tholos.revolution(an)`, sans terminal nouveau.

### 10.3 Conventions arrêtées

Toutes **[H] décidées par l'agent `developer`** (convention, pas décision utilisateur), au registre §3 et au §10.25 :

| Question | Arrêt | Appui |
|---|---|---|
| Garde `type` | alternatives gardées des règles (`Autel : monoptere`, `Cella : not monoptere`, `Couverture : monoptere` / sans garde) ; `colonnes` et `giron` à 0 = nombre de la fiche pour le type (TH-20) | QH-10 ; fiche §9.4, §9.5 |
| Mur à baie | maillage dédié, jambages dans des plans parallèles, seuil au sol, baie `5/7` de la hauteur sous plafond, largeur `/ 2,5`, axe à 270° (TH-21) | QH-3, QH-6 ; IV.6.3 ; fiche §9.5 ; B4 |
| Appui partagé, tambour | type `appui` pour entablement, mur et tambour ; tambour de `D/2 − 6 d = 4 d` (TH-22) | fiche §9.5 |
| Plafond, toit, coupole | plafond plein du dessus de l'architrave au dessus de l'entablement ; toit triangle de pente `2/9` du bord de la corniche au tambour ; une coupole de rayon `6 d`, épaisseur `d` (extrados et intrados de la fiche, « coupole extérieure et intérieure » du plan, en une pièce) ; pas d'autel (TH-23) | fiche §9.5, §9.7 |
| Dos plan | face intérieure verticale au nu intérieur de la sous-face, `R − e(y₀)` (TH-14, TO-5) | QH-4 |
| Ordre des pièces | soubassement, colonnes, entablement, mur, plafond, toit, tambour, coupole, socle, fleuron (TH-24) | esquisse de la faisabilité (§3) |

**À confirmer par l'utilisateur**, sans bloquer H5 (le monoptère n'en dépend pas, et le périptère est construit) :
- **paramètres à sentinelle** `colonnes = 0`, `giron = 0` (Dt-226) : la surface des paramètres est un choix d'interface ;
- ~~**déambulatoire** `47/18 d` au lieu de `2,625 d` (Dt-227)~~ : **tranché le 2026-12-21** par l'utilisateur, écart accepté, le mur reste à `5 d – 6 d` ;
- plafond plein, toit à dessous plan, pas d'autel (Dt-228).

### 10.4 Critères de sortie

Prédictions écrites au §4 avant le premier build. Mesures à d = 1 sauf mention.

| Critère | Résultat |
|---|---|
| (1) Déambulatoire `2,625 d` à 1e-5 (plinthe au mur) | **non tenable tel qu'écrit** : `2,6111104 d` [M], à −6,7e-7 de `47/18` (la valeur prédite et testée) et à −0,0139 de `2,625` ; cause : plinthe de Vignole `25/18 d` (TO-1), prédite avant le build (§4) ; Dt-227. **Critère remplacé par `47/18 d` à 1e-5**, l'utilisateur ayant accepté l'écart le 2026-12-21 : **tenu** |
| (2) Hauteur libre / diamètre intérieur `2,02 ± 0,01` | **2,0184524** : intrados 20,1845226, diamètre intérieur 9,9999995 [M] |
| (3) Baie `3 d` aux deux nus, `7½ d` | 3 au nu extérieur et au nu intérieur (17 chiffres), 8 sommets de jambage à `x' = ±1,5 d` ; hauteur 7,4999995 (`float`), plafond 10,5 [M] ; sur le mur seul, 10 cas de grille, d'angle et de largeur : largeur à 2e-6 près [M] |
| (4) `ValidateMesh` sans défaut | 11 pièces du défaut (colonnes exclues, R-T6) : aucun défaut, une composante, volume positif ; mur seul : fermé, une composante, Euler 0 (genre 1) sur 10 cas, N = 8 à 4 160, volume à `polygone − baie` près (1,3e-6 relatif à N = 400) [M] |
| (5) Invariance C_n sauf le mur | 9,59e-7 d (n = 20, N = 400), 9,31e-7 d (n = 5, N = 80) ; mur : écart infini (un sommet tourné sans voisin à 1e-3 d) [M] |
| Pièces | 31 au défaut ; `marches + n + 9` : 29, 32, 35, 26 [M] |
| Faces | 554 264 faces, 277 264 sommets (prédit au chiffre près) ; mur 4 664 faces, 2 332 sommets [M] |
| Monoptère inchangé | GLB de `cgarchi-cli` identiques à l'octet (md5) pour le défaut, `ordre=corinthien`, `colonnes=5 segments=64 d=1`, `marches=3 giron=10/9` ; suites H0 à H4 vertes, assertions inchangées [M] |

### 10.5 Écarts

- **Critère (1)** : `2,625 d` n'est pas atteignable avec la colonne de Vignole (TO-1, QH-1) sans déplacer le mur ; le test
  vérifie `47/18 d` à 1e-5 et imprime l'écart à `2,625` (cause 5 ; Dt-227, close le 2026-12-21 : écart accepté par l'utilisateur, mur inchangé).
- **(3) hauteur** : 7,4999995 au lieu de 7,4999997 prédit : arrondi `float` des sommets, non compté par la prédiction (cause 1).
- **Test `c2_…`** : au premier passage, l'assertion du sommet de l'intrados attendait `20 + 199/168` au lieu de `19 + 199/168`
  (erreur d'arithmétique du test, non du code : la prédiction du §4, `20,1845`, était juste) ; corrigée avant toute mesure
  retenue.
- **Mutation M10** (angles de la grille gardés près des bords de baie) : rouge au premier passage sur le seul compte de faces.
  Aucun cas du mur seul ne posait un bord de baie sur un angle de la grille, cas où un sommet gardé est confondu avec le bord ;
  deux cas ajoutés (N = 8, largeur `10 sin 45°` ; N = 400, `10 sin 18°`), rouges sur M10 au second passage.

### 10.6 Détecteurs vus rouges

Pilote `mutate_h5.py` du scratchpad de session (hors dépôt), sur le modèle de H4 : sauvegarde des sources avant la série, tous
les motifs vérifiés (une occurrence) avant la première mutation, build de `TU`, `TU.exe` postérieur à la mutation vérifié,
suites `TEST_cgarchi_tholos_*` depuis le scratchpad, restauration depuis la sauvegarde et comparaison octet à octet
(« identique » pour les 36 exécutions). Après la série : `cmp` de `shape_grammar_tholos.cpp`, `grammar_tholos.grammar` et
`classical_tholos.cpp` contre la sauvegarde (identiques), rebuild final.

| # | Détecteur | Mutation | Rouge observé |
|---|---|---|---|
| M1 | (1) déambulatoire | grammaire : `rMurExt + d / 50000` | `c1_…`, `ceiling_and_roof_…`, `drum_extends_…` |
| M2 | (2) rapport | grammaire : tambour `+ d/5` | `c2_…`, `drum_extends_…` |
| M2b | (2) intrados | grammaire : tambour `+ d / 50000` | `c2_…` (intrados +2,0e-5), `drum_extends_…` |
| M3 | (3) largeur | grammaire : largeur `+ d / 100000` | `c3_…` (3,0000098) |
| M3b | (3) jambages parallèles | demi-largeur `× (1 + 1e-5)` au nu intérieur seul | `c3_…` (intérieur 3,0000298, extérieur 3), `c4_the_wall_…` |
| M3c | (3) hauteur | grammaire : hauteur `+ d / 100000` | `c3_…` (7,5000095) |
| M3d | (3) baie ouverte | bande basse construite aussi dans la baie | `c3_…`, `c4_every_piece_…`, `c4_the_wall_…`, `default_…` (554 404 faces) |
| M3e | (3) axe de la baie | `angleBaie` ignoré (baie à 0°) | `c3_…` (largeurs 0,094 et 0,079 mesurées à 270°) |
| M4 | (4) `ValidateMesh` | un triangle de jambage retourné | `c4_every_piece_…`, `c4_the_wall_…` |
| M4b | (4) tambour | première face du tambour retournée | `c4_every_piece_…` |
| M4c | (4) dessus du mur | fermeture éclair du dessus sans retour (un tour incomplet) | `c4_every_piece_…`, `c4_the_wall_…` |
| M4d | (4) linteau | sous-face du linteau omise | `c4_every_piece_…`, `c4_the_wall_…`, `default_…` (554 194 faces) |
| M5 | (5) C_n | tambour sur N multiple de 8, grille non contrôlée | `c5_…` (écart infini, n = 20 et 5), `default_…` (554 136 faces), refus de grille du tambour absent |
| M6 | TH-24 ordre | grammaire : toit après le fleuron | `default_…`, `c2_…`, `ceiling_and_roof_…`, `drum_extends_…` (pièces lues aux mauvais indices) |
| M7 | TH-23 plafond | grammaire : plafond retiré | 8 tests de la suite et `periptere_is_derived_…` (30 pièces) |
| M8 | TO-5 dos plan | dos au nu extérieur de la sous-face (`back` au lieu de `front`) | `flat_back_section_…`, `ceiling_and_roof_…` (dessusInterieur 8,518) |
| M8b | TO-5 dos plan | coupe symétrique à la place | `flat_back_section_…` (72 sommets), `ceiling_and_roof_…`, `default_…` (581 464 faces) |
| M8c | refus de l'axe, dos plan | clause `halfWidths.empty ()` retirée | `flat_back_refuses_only_…` |
| M8d | refus de l'axe, dos plan | refus de la coupe symétrique appliqué au dos plan | `flat_back_refuses_only_…` |
| M9 | mur sur les plinthes | refus neutralisé | `wall_drum_and_dome_terminal_refusals` |
| M10 | grille près de la baie | angles de la grille gardés près des bords | 1er passage : `default_…` seul (554 280 faces) ; 2e passage (cas ajoutés, §10.5) : `c4_the_wall_…`, `default_…` |
| M16 | grille du mur | N du mur calculé sans contrôle de grille | `wall_drum_and_dome_terminal_refusals` (refus de grille absent) |
| M22 | largeur ≥ diamètre | refus neutralisé | `wall_mesh_refusals` |
| M22b | baie ≥ hauteur du mur | refus neutralisé | `wall_mesh_refusals`, `wall_drum_and_dome_terminal_refusals` |
| M24 | placement du mur | `RequireIdentity` retiré | `wall_drum_and_dome_terminal_refusals` |
| M15 | dessus du mur sur l'appui | `top − 1e-3` | `c2_…`, `drum_extends_…` |
| M13 | pied du tambour | `z0 + 1e-5` | `drum_extends_…` (pied 11,1845331) |
| M14 | appui rendu par le tambour | `topOuter + 1` | `wall_drum_and_dome_terminal_refusals` (coupole hors du tambour acceptée) |
| M23 | hauteur du tambour ≤ 0 | `Value` au lieu de `Positive` | `wall_drum_and_dome_terminal_refusals` (motif de `RevolveSection` à la place) |
| M25 | placement du tambour | `RequireIdentity` retiré | `wall_drum_and_dome_terminal_refusals` |
| M17 | plafond à `co.hauteur + d/2` | grammaire : `+ d / 100000` | `c3_…`, `ceiling_and_roof_…` |
| M18 | pente `2/9` | grammaire : `× 1,0001` | `ceiling_and_roof_…` (pente 0,2222445) |
| M19 | TH-20, 20 colonnes | grammaire : 24 au périptère | 7 tests de la suite et `periptere_is_derived_…` (35 pièces, plinthes sur le mur) |
| M20 | TH-20, giron `10/9` | grammaire : `× 1,001` | `th20_zero_…` |
| M21 | TH-20, refus de 1 à 3 colonnes | `require colonnes >= 0` | `th20_column_and_tread_…` |

### 10.7 Non-régression

`TU.exe` du 2026-12-21 07:05:57 (MSVC Release, `windows-perso`, reconstruit après restauration des mutations, postérieur à
tous les fichiers modifiés), **complet**, lancé depuis le scratchpad (copie de `test/data` et de `src/cgarchi/schemas`) :
**4 004 tests de 301 suites, 3 991 réussis, 0 échec, 13 ignorés** (469 s) [M] ; 53 désactivés. Ignorés : `gothic_rose_sh_plates` (`CGARCHI_SH_PLATES_DIR` absent) et 12 `ImportScad` (OpenSCAD introuvable), comme en H4. Écart au §9.9 (3 988 tests, 300 suites) : +16 tests et +1 suite, la suite `TEST_cgarchi_tholos_periptere` ; le test remplacé de la grammaire laisse son compte à 21. Tholos depuis le scratchpad : **90 tests de 6 suites, 90 réussis** (révolution 23, H0 5, grammaire 21, entablement 12, couverture 13, périptère 16) [M]. Fichiers de test d'autres suites : aucun modifié. `git diff src/cgarchi/shape_grammar_core*` : 0 ligne [M].

`cgarchi-cli` du 2026-12-21 07:06:06 : monoptère `ok`, 23 pièces, 422 304 faces, 211 244 sommets, GLB identique à l'octet à
celui d'avant H5 (11 949 556 octets ; de même `ordre=corinthien`, `colonnes=5 segments=64 d=1`, `marches=3 giron=10/9`) ;
`--param type=periptere` : `ok`, **31 pièces, 554 264 faces, 277 264 sommets**, GLB de 15 959 228 octets ; corinthien :
`ok`, 540 824 faces ; `segments = 3920` : `ok`, 16 224 052 faces ; 3921 : `limite` ; 4096 : `primitive`, sujet
`tholos.coupole` [M]. L'écho des paramètres affiche `colonnes "0"`, `giron "0"` (TH-20).

Non lancés : `cggraph` (tholos non exposée avant H7), `check_*.py` de la CLI, GCC/Linux. Sous GCC (contraction FMA), les
contacts de H5 contrôlés au bit sont des copies de `double` (dessus du mur = `en.sommet`, pied du tambour = dessus du mur, plafond et
toit sur `en.sommet`, rayons du tambour = ceux du mur, rayon de la coupole = `rMurExt`), **sauf** la base intérieure de la coupole, `rCoupole − (rCoupole − rMurInt)`, exacte par Sterbenz (correctif H1 de la revue, §10.9 : avant lui, `rMurExt − d` n'était pas exact et la coupole était refusée pour 6,7 % des `d`) ; la grammaire est évaluée opération par opération par le noyau, sans contraction possible entre deux opérations : exacts avec ou sans contraction ; les bords de baie
(`along u ± half t`) et le dos plan (`R − e(y₀)`) sont testés à tolérance [H, à vérifier sur ci-linux].

### 10.8 Temps

Environ 0,4 j d'agent [E] (conventions, prédictions, mur à baie, 16 tests, 35 mutations en 36 exécutions, documents), contre
1,5 à 2,5 j estimés par la faisabilité ; écart de cause 6 (patron de révolution sur l'anneau, objet d'appui et pilote de
mutations prêts depuis H4 ; seul le mur demandait un maillage nouveau).

### 10.9 Revue (2026-12-21)

`/code-review` : **REQUEST CHANGES**, 1 HIGH confirmé par exécution, 1 MEDIUM, 2 LOW. Constats traités le même jour,
prédictions écrites au §4 avant le build des correctifs.

| # | Constat | Traitement | Mesure |
|---|---|---|---|
| H1 (HIGH) | Coupole du périptère refusée pour environ 6,7 % des `d` du domaine : `rCoupole − d = (rMurInt + d) − d` tombe parfois un ulp sous `rMurInt`, que `tholos.coupole` compare sans tolérance (`d = 0,17` : « base de r = 0.85 a 1.02 m, dessus du tambour de r = 0.85 a 1.02 m ») ; 28 refus sur 415 valeurs au balayage du relecteur | **Exactitude dans la grammaire**, aucune tolérance dans `DoDome` : `epaisseurCoupole = rCoupole − rMurInt` au périptère (soustraction exacte, Sterbenz : `rMurExt / rMurInt ≈ 6/5`), d'où `rCoupole − epaisseur = rMurInt` au bit ; monoptère inchangé (`d`). Revue des autres contacts de la grammaire contrôlés par un refus : copies du même `double` (`rCoupole = rMurExt` = dessus extérieur du tambour ; dessus des appuis lus par ancre ou par objet) ou marges (mur et plinthes 2,6 d ; coupole du monoptère et corniche 0,09 d et 0,48 d) : aucun autre calcul inexact | `d` = 0,167, 0,168, 0,17, 0,334, 0,68 : `ok`, 31 pièces (test et CLI) ; balayage de `d` de 0,1 à 2,998 m au pas de 0,014 (208 valeurs, 13 refus avec l'ancienne épaisseur, prédits), `segments = 64`, deux types : 0 faute, 3,7 s [M] ; au pas de 0,007 (415 valeurs) : 0 faute, 7,3 s [M], jugé trop long pour `TU` : **pas réduit à 0,014** (13 des 28 refus de l'ancienne épaisseur restent sur la grille) ; GLB du périptère par défaut identique à l'octet (prédit [H]) |
| M1 (MEDIUM) | `tholos.mur` ne se comparait qu'aux plinthes : un mur entrait dans une corniche symétrique (anneau 4,3, `exterieur = 3,55`), dans un tambour ou dans un mur | Refus `primitive` « mur qui entrerait dans l'appui … : rayon exterieur …, dessus … de r = … a … » si `exterieur ≥ dessusInterieur` de l'appui, en plus du refus des plinthes (soit `exterieur ≥ min(rayon − demiPlinthe, dessusInterieur)`, chaque refus nommé). Condition **insuffisante**, corrigée à la relecture (ci-dessous) : `dessusInterieur` est le rayon des sommets de la face intérieure de l'appui, non la distance de l'axe à ses faces (polygone de N côtés) | corniche : « … rayon exterieur 3.55 m, dessus de la corniche de r = 3.5123383452782964 a 5.087661654721703 m » ; tambour (6 ≥ 5) et mur (5 ≥ 5) refusés ; mur de 4,999 dans le mur admis ; grammaire livrée inchangée (`6 d < 8,8865 d`) [M] |
| B1 (LOW) | Refus de la coupole écrit à `%.9g` : deux bornes distinctes s'affichent identiques | Bornes des refus de contact (coupole et appui, mur et plinthes, mur et appui) écrites par `Exact` : l'écriture `%.Ng` la plus courte qui relit le même `double` (17 chiffres au plus). **Écart à la consigne** (17 chiffres fixes) : même garantie (deux `double` distincts, deux écritures distinctes), sans transformer `8.7` en `8.6999999999999993` ; les autres messages gardent `%.9g` (aucun ne compare deux bornes) | « base de r = 0.85 a 1.02 m, dessus du tambour de r = 0.8500000000000001 a 1.02 m » (ancienne épaisseur, grammaire d'essai) ; l'épaisseur `rayon − interieur` y pose la coupole [M] |
| B2 (LOW) | `TholosWallMesh` accepte une baie plus étroite que la résolution `float` (`largeurBaie = 1e-7` à 37° : bords confondus en `float`) | Pas de code : ajouté à Dt-220 (résolution `float` de la bibliothèque) | — |

Tests ajoutés (suite à 20 tests) : `the_dome_rests_on_the_drum_for_every_d_where_r_minus_d_is_inexact`,
`every_d_of_the_domain_derives_both_types`, `a_dome_one_ulp_off_its_support_is_refused_with_distinct_bounds`,
`a_wall_entering_its_support_is_refused`. Aucune assertion existante modifiée : les messages d'appui des tests H4 et H5 sont
lus par préfixe et restent vrais (`5.5 a 6.5`, `8.60555…`).

Mutations (pilote `mutate_h5.py`, sauvegarde rafraîchie après les correctifs, restauration comparée octet à octet, puis `cmp`
des trois sources : identiques ; rebuild final) :

| # | Mutation | Rouge observé |
|---|---|---|
| R1 | grammaire : `epaisseurCoupole = d` | `the_dome_rests_…` (5 valeurs), `every_d_…` (13 fautes au périptère, comme prédit) |
| R2 | refus mur / appui neutralisé | `a_wall_entering_…` (trois cas) |
| R3 | `exterieur > dessusInterieur` (égalité admise) | `a_wall_entering_…`, cas « mur dans le mur » (5 = 5) seul |
| R5 | `dessusInterieur` du message de la coupole à `%.9g` | `a_dome_one_ulp_off_…` (« 0.85 a 1.02 » des deux côtés) ; les messages H4 affichent les bornes à `%.9g` |
| M9 (rejouée) | refus mur / plinthes neutralisé | `wall_drum_and_dome_terminal_refusals` |

Une mutation de la borne intérieure de la base (`Exact (inner)` → `Number (inner)`) a été écartée avant exécution : `0.85`
s'écrit de même dans les deux formats, elle ne pouvait pas rougir.

Après la revue : `TU.exe` du 2026-12-21 07:31:29, `cgarchi-cli` du 2026-12-21 07:31:42, postérieurs à toutes les sources.
`TU` complet depuis le scratchpad : **4 008 tests de 301 suites, 3 995 réussis, 0 échec, 13 ignorés** (473 s), 53 désactivés [M] ; +4 tests par rapport au §10.7 (suite du périptère à 20 tests, 6,0 s). `git diff src/cgarchi/shape_grammar_core*` : 0 ligne [M]. CLI : monoptère, `ordre=corinthien`, `colonnes=5 segments=64 d=1`, `marches=3 giron=10/9` : md5 des GLB
identiques à ceux d'avant H5 ; périptère par défaut et corinthien : md5 identiques à ceux d'avant la revue ; 31 pièces,
554 264 faces (corinthien 540 824) ; `d` = 0,167, 0,168, 0,17, 0,334, 0,68 : `ok`, 31 pièces, 554 264 faces [M].

#### Relecture du delta (2026-12-21)

**APPROVE avec réserves** : H1 (Sterbenz, vérifié par le relecteur sur 329 001 valeurs), B1 (`Exact`) et B2 jugés justes et
complets ; deux constats, traités le même jour, prédiction au §4 avant le build.

| # | Constat | Traitement | Mesure |
|---|---|---|---|
| M (MEDIUM) | Le refus mur / appui comparait `exterieur` au cercle `dessusInterieur`, alors que la face intérieure de l'appui est un polygone ; les bords de baie du nouveau mur, sur leur vrai cercle, pénétraient l'appui. Cas admis du test (appui mur 5–6 m, nouveau mur 3 / 4,999) : 2,08 mm de pénétration (calcul du relecteur) | Chaque producteur d'`appui` donne la distance de l'axe au polygone intérieur de sa pièce (`innerApothem`) : `rayon minimal de la section × cos(π/N)` pour l'entablement et le tambour (N de leur révolution) ; **pour un mur, `TholosWallInnerApothem`** (nouvelle fonction de `classical_tholos.h`), plus grand écart entre stations voisines du cercle intérieur. **La condition `dessusInterieur cos(π/N)` demandée ne suffit pas pour un appui mur** : près d'un bord de baie, un angle de la grille est retiré, d'où un écart jusqu'à 1,5 pas (5,04° contre 4,5° dans le cas du test) et une apothème de 4,995160 au lieu de 4,996145. Refus si `exterieur ≥ innerApothem` de l'appui : suffisant quels que soient les N des deux pièces **pour l'appui direct**, tous les sommets du mur étant sur des cercles de rayon ≤ `exterieur` ; la chaîne via un tambour (le mur traverse aussi l'appui du tambour) n'était pas couverte, elle l'est par le minimum (revue du correctif d'appui, ci-dessous) | Pénétration mesurée sur les maillages (`a_wall_beyond_the_inner_polygon_…`) : **+2,0790e-3 m** à 4,999, **+1,0807e-3 m** à 4,998, −9,675e-2 m à 4,9 (prédits +2,0790e-3, +1,0807e-3, −9,675e-2) ; apothème mesurée sur le maillage 4,9951602, calculée 4,9951601 [M]. Refusés : corniche 3,511 (polygone 3,5104578, cercle 3,5123383), mur 4,998 et 4,9955 (entre l'apothème et la corde régulière), tambour 4,998 (polygone 4,9961452) ; admis : 4,9 et 4,995 dans le mur. Grammaire livrée : marge 2,886 d ; GLB par défaut des deux types et des deux ordres identiques à l'octet [M] |
| B (LOW) | Commentaire du test : « dessus de la corniche à partir de 3,5182 » | Corrigé : 3,5123 (polygone de N = 96 à 3,5105) | — |

La phrase du tableau de la revue « condition juste pour les trois appuis » était fausse : `dessusInterieur` est le rayon des
sommets, pas la distance de l'axe aux faces. Elle est remplacée par la condition sur l'apothème ci-dessus.

Mutations (restauration comparée octet à octet, `cmp` des trois sources : identiques ; rebuild final) : **Q1** apothème du mur
remplacée par `dessusInterieur cos(π/N)` → rouge (cas 4,9955 admis) ; **Q2** comparaison au cercle `dessusInterieur` → rouge
(les quatre cas entre corde et cercle admis) ; **Q3** tambour sans `cos(π/N)` → rouge ; **Q4** entablement sans `cos(π/N)` →
rouge (corniche 3,511 admise).

Après la relecture : `TU.exe` du 2026-12-21 07:52:28, `cgarchi-cli` du 07:52:37, postérieurs à toutes les sources. `TU`
complet depuis le scratchpad : **4 009 tests de 301 suites, 3 996 réussis, 0 échec, 13 ignorés** (469 s), 53 désactivés ;
suite du périptère à 21 tests [M]. CLI : défauts des deux types et des deux ordres, md5 des GLB identiques à ceux d'avant la
revue (23 pièces, 422 304 faces ; 31 pièces, 554 264 faces) [M]. `git diff src/cgarchi/shape_grammar_core*` : 0 ligne [M].

#### Revue du correctif d'appui (2026-12-21)

**APPROVE avec réserves** : 1 MEDIUM, 3 LOW, traités le même jour, prédictions au §4 avant le build.

| # | Constat | Traitement | Mesure |
|---|---|---|---|
| MEDIUM 1 | Un mur posé sur un tambour va de `pied` au dessus du tambour : il traverse aussi l'appui du tambour, dont l'apothème peut être plus petite que celle du tambour (mur à baie près de sa baie, entablement de N plus petit). Le tambour ne publiait que la sienne (`dessusInterieur cos(π/N_tambour)`) : pénétrations acceptées, mesurées par le relecteur sur GLB : 3,83 mm (mur 5–6, N = 96, tambour N = 960, mur 3 / 4,999) et 1,542 mm (corniche N = 96, tambour N = 960, mur 3,512) | `DoDrum` publie `min(innerApothem de son appui, dessusInterieur cos(π/N_tambour))`, transitif le long d'une pile de tambours. **Entablement** : pas d'appui (il repose sur les colonnes), rien à borner. **Mur** : déjà borné, son apothème est ≤ `interieur` < `exterieur` < apothème de son appui (refus du mur). La borne est prudente si le pied du mur est au-dessus du dessous du tambour (Dt-230) | Chaînes du relecteur rejouées par `cgarchi-cli` : **refusées** (`primitive`, « appui du tambour … polygone interieur a 3.5104577953409932 » et « … a 4.995160073960099 ») [M]. Test : mur → tambour (N = 960) → mur : 4,999 et 4,9951601 refusés, 4,99516 admis (4 pièces) ; corniche → tambour (N = 960) → mur : 3,512 et 3,51046 refusés, 3,51045 admis (3 pièces) ; corniche N = 960 → tambour N = 96 → mur 3,511 refusé sur l'apothème propre du tambour (3,5104578) [M]. Grammaire livrée : le tambour du périptère, posé sur le mur, publie désormais l'apothème du mur, aucun mur n'est posé dessus : GLB des deux types et des deux ordres identiques à l'octet (md5 `a634706c…`, `a0a0626a…`, `37971084…`, `1f3d87b2…`) [M] |
| LOW 1 | Le refus est exact au `double`, les sommets sont des `float` | Docs : phrase ajoutée à Dt-220 (pénétration sub-micrométrique possible, même convention que plinthes et coupole) | — |
| LOW 2 | Clés `relecture.*` de `Report` (narration) | Renommées `apotheme.maillage`, `apotheme.calculee`, `penetration.<exterieur>` ; nouvelles clés `revolution.*` ; aucune autre clé `relecture.` dans le fichier [M, `grep`] | — |
| LOW 3 | Pénétration mesurée sur maillage pour un appui mur seulement | Test `a_wall_beyond_the_inner_polygon_of_a_revolved_support_penetrates_it` : polygone intérieur de la corniche symétrique (N = 96) lu sur le maillage dérivé, cercle extérieur d'un mur N = 960 | Apothème du polygone sur le maillage **3,5104577** (prédit 3,5104578) ; pénétration **+1,54235e-3 m** à 3,512 (prédit +1,54220e-3 en `double`, relecteur +1,5424e-3 sur GLB), **−4,5765e-4 m** à 3,51 (prédit −4,5780e-4) : écarts ≤ 1,5e-7, arrondi `float` [M] |

**Écart à la prédiction** : le cas existant « mur entre corde et cercle du tambour » (tambour N = 80 sur le mur 5–6 N = 80, mur
4,998) affiche désormais l'apothème du mur dessous (4,99516) et non celle du tambour (4,99614) : conséquence directe du minimum,
non prédite. Le motif du test est mis à jour, et le détecteur de l'apothème propre du tambour (`cos(π/N)`, ancienne mutation
Q3) est rétabli par un cas où elle est le minimum (corniche N = 960, tambour N = 96).

Tests : `a_wall_entering_its_support_is_refused` étendu (5 refus et 2 admissions de plus), un test ajouté (suite du périptère
à 22 tests) ; helpers `SymmetricHead`, `PolygonRadius`, `PolygonApothem` partagés par les trois tests d'appui.

Mutations (pilote `h5fix/mutate.py`, restauration comparée octet à octet, puis `cmp` des sources contre les copies :
identiques ; rebuild final) : **MA** minimum retiré (apothème propre du tambour) → rouge (« entre corde et cercle du tambour »
et les quatre cas de chaîne admis) ; **MB** tambour sans `cos(π/N)` dans le minimum → rouge (corniche fine, 3,511 admis) ;
**MC** `max` au lieu de `min` → rouge (chaînes et corniche fine) ; **MD** stations de `WallCircle` décalées d'un demi-pas →
rouge, dont `a_wall_beyond_the_inner_polygon_of_a_revolved_support_…` (écart 1,86e-5 à la pénétration attendue).

Après la revue du correctif d'appui : `TU.exe` du 2026-12-21 20:13:03, `cgarchi-cli` du 20:13:15, postérieurs à toutes les
sources. `TU` complet depuis le scratchpad : **4 010 tests de 301 suites, 3 997 réussis, 0 échec, 13 ignorés** (471 s),
53 désactivés ; suite du périptère à 22 tests ; filtre `TEST_cgarchi_tholos*:TEST_cgarchi_classical_revolve*` : 96 tests,
0 échec [M]. `git diff src/cgarchi/shape_grammar_core*` : 0 ligne [M].

## 11. Jalon H6 : variantes de la fiche §9.6 (2026-12-21)

État lu : HEAD `cd2c8fb` (« tholos »), qu'un amend peut remplacer ; le code H0 à H5 et ses documents, non commités, sont la
base. Agent `developer`. Revue (`/code-review`) : APPROVE avec réserves, traitée au second passage (§11.9).

Décisions de l'utilisateur du 2026-12-21, prises avant le jalon et consignées au §2 : socle `d/3` fixe (Dt-225), giron de
l'autel gardé (Dt-222), coupole « `8,33 d` » en demi-ellipsoïde (Dt-224), sentinelles et plafond plein gardés (Dt-226,
Dt-228) ; toutes closes. Après la revue (second passage, même jour) : demi-ellipsoïde aussi au périptère, sur le tambour de
`4 d` (Dt-233 (a)) ; piédestaux séparés à construire, faces vers le centre, larges de la plinthe (Dt-232) ; closes.

### 11.1 Fichiers

- Créé : `test/tu_cgarchi_tholos_variantes.cpp` (suite `TEST_cgarchi_tholos_variantes`, 14 tests).
- Modifiés :
  - `src/cgarchi/classical_tholos.{h,cpp}` : `TholosEntablatureSettings::friezeFactor` (TH-27), refus « facteur de frise » ;
  - `src/cgarchi/shape_grammar_tholos.{h,cpp}` : clé facultative `frise ratio` de `tholos.entablement`, clé facultative
    `hauteur m` de `tholos.coupole` (demi-ellipsoïde, TH-25), refus `epaisseur >= hauteur` ; en-tête (terminaux, refus,
    TH-1 à TH-29) ;
  - `src/cgarchi/data/grammar_tholos.grammar` : paramètres `frise { lisse, sculptee }` et `referenceCoupole { stylobate,
    marches }`, `let` `facteurFrise`, `rReference`, `hCoupole` ; `hTambour = rReference − rCoupole` ; enfoncement du socle
    ×`hCoupole / rCoupole` ; clés `frise` et `hauteur` passées aux terminaux.
- Aucune assertion existante modifiée ; aucune modification CMake (le test est ramassé par le `file(GLOB … CONFIGURE_DEPENDS)`,
  second `--build` nécessaire). Noyau : `git diff src/cgarchi/shape_grammar_core*` = 0 ligne [M] (fichiers non suivis par git
  hors du noyau ; le noyau est suivi et inchangé).
- **Second passage** (décisions Dt-233 (a), Dt-232 ; revue) :
  - `src/cgarchi/shape_grammar_tholos.{h,cpp}` : clé facultative `pied m` de `tholos.anneau` (champ `pied`), lue par
    `tholos.pose` et `tholos.entablement` ; terminal `tholos.piedestal` (TH-30) ; refus de l'intrados aplati de
    `tholos.coupole` (LOW-1) ; `PoseRotation` partagée par la pose et le piédestal ; en-tête (TH-1 à TH-30) ;
  - `src/cgarchi/data/grammar_tholos.grammar` : `hTambour = rStyl − rCoupole`, `hCoupole = rReference − hTambour` à
    `marches` (Dt-233 (a)) ; paramètre `piedestaux { aucun, separes }`, `let` `avecPiedestaux`, `hPiedestal`, clé `pied` de
    l'anneau, règle `Piedestaux`, plafond du portique à `an.pied + co.hauteur + d/2` ;
  - `test/tu_cgarchi_tholos_variantes.cpp` (16 tests) : test des défauts renommé (LOW-2), matrice à 32 dérivations, test du
    périptère marches comprises réécrit (ellipses), cas du socle étendus (périptère, c/a maximal, LOW-4), refus de l'intrados
    aplati, deux tests des piédestaux ; pas d'autre fichier de test modifié.

### 11.2 API

- `tholos.entablement(an, face) { segments 1[, frise ratio] } -> en` : `frise` facultative (1 par défaut), facteur de hauteur
  du bloc frise.
- `tholos.coupole(appui) { rayon m, epaisseur m, segments 1[, hauteur m] } -> cp` : `hauteur` facultative (`rayon` par
  défaut) ; ancre `sommet = dessus de l'appui + hauteur`.
- C++ : `classical::TholosEntablatureSettings::friezeFactor` (défaut 1).
- Grammaire : `--param frise=sculptee`, `--param referenceCoupole=marches` ; l'écho des paramètres de la CLI liste désormais
  `frise "lisse"` et `referenceCoupole "stylobate"`.
- Second passage : `tholos.anneau(co) { rayon m, colonnes 1, phase deg[, pied m] } -> an` (champ `pied`) ;
  `tholos.piedestal(an) { k 1, cote m, pied m, rayonAppui m }`, une pièce ; `--param piedestaux=separes` (écho
  `piedestaux "aucun"`).

### 11.3 Conventions arrêtées

| Question | Arrêt | Appui |
|---|---|---|
| Coupole haute de `8,33 d` | demi-ellipsoïde, base `[4 d, 5 d]` sur la corniche, intrados `(a − d, c − d)`, méridien d'angle paramétrique égal (TH-25) | décision utilisateur (Dt-224) ; épaisseur et échantillonnage : agent |
| Référence de la coupole | paramètre `referenceCoupole` ; hauteur de la coupole (demi-ellipsoïde), le tambour du périptère restant à `4 d` (TH-26) | fiche §9.6 ; décisions utilisateur (Dt-224, Dt-233 (a)) |
| Frise sculptée | facteur 5/3 sur le bloc `frise` entier (TH-27) | fiche §9.2, §9.6 ; B3 de la faisabilité |
| Montée centrale | `marches = 0`, tribunal = autel (TH-28) | fiche §9.6 ; Perrault, note 1 sur V2 |
| Corinthien | colonne de Vignole entière ; R-T4 par constructeur injecté (TH-29) | QH-7 |
| Piédestaux séparés | cubes de la plinthe (`25/18 d`), hauts de `2 d`, une face normale au rayon, face extérieure au bord du stylobate ; cote de pied de l'anneau ; terminal `tholos.piedestal` et ses refus ; périptère compris (TH-30) | décision utilisateur (Dt-232) ; fiche §9.6 ; refus, tolérance, périptère et baie : agent (Dt-237, Dt-238) |
| Intrados aplati | refus si `hauteur − epaisseur ≤ 8 FLT_EPSILON × max abs(z)` (TH-25) | revue (LOW-1) ; seuil : agent (Dt-239) |

### 11.4 Critères de sortie

Prédictions écrites au §4 avant le premier build. Mesures à d = 1 sauf mention.

| Critère | Résultat |
|---|---|
| Matrice : chaque variante se dérive, cote de contrôle prédite vérifiée | 16 dérivations (type × ordre × frise × référence, `segments` 64) sans faute ; sommet de la coupole à 7,8e-7 d au plus de la prédiction (de 16,1845226 à 23,6567459) ; socle `d/3`, fleuron = chapiteau, `ValidateMesh` sans défaut sur les 11 pièces hors colonnes de chaque dérivation (176 pièces) [M] ; six `d` à soustractions inexactes (0,167 à 2,998), deux types, variantes cumulées : sans faute [M]. **Second passage** : 32 dérivations (× piédestaux), sommets à 7,8e-7 d au plus de la prédiction, montés de `2 d` avec les piédestaux ; `ValidateMesh` sans défaut sur 11 pièces hors colonnes, plus les n cubes (608 pièces) ; six `d`, deux types, avec et sans piédestaux : sans faute [M] |
| Coupole à `8,33 d` / `12,22 d` avec les marches | monoptère : hauteur `8,3333330 d` (options (a') et (b), même maillage), base `[4 d, 5 d]` sur la corniche, extrados et intrados sur leurs ellipses à 1,2e-7 et 1,4e-7, intrados au sommet à `−1 d` ; `marches = 0` : demi-sphère identique au bit ; périptère (premier passage) : tambour `6,2222223 d`, coupole sphérique de `6 d` ; **second passage** (Dt-233 (a)) : tambour `4 d`, demi-ellipsoïde de `8,2222223 d` sur `[5 d, 6 d]`, extrados et intrados sur leurs ellipses `(6, 74/9)` et `(5, 65/9)` à 1,25e-7 et 1,43e-7, intrados au sommet à `−1 d`, tambour + coupole `12,2222223 d`, sommet `23,4067459`, rapport 2,2406746 [M] |
| Entablement `+d/4` avec la frise sculptée | section : `+0,25` au `double` près, architrave et saillies identiques au bit ; dérivation : entablement de `1,4345236 d`, toutes les pièces au-dessus montées de `d/4` à 3e-6 près, dessous identiques au bit ; plafond de `0,9345236 d`, baie inchangée [M] |
| Corinthien de `10 d` | haut `10 d + 7,45e-8` (ancre), chapiteau `7/6 d + 8,7e-9`, pied du chapiteau `53/6 d + 6,6e-8` ; colonne posée de 0 à 10 (`float`), entablement posé dessus (écart 0) ; sous-face de nu à nu du haut du fût corinthien (`rayonHaut = 0,41926040 d`) à −1,2e-7 et +2,3e-7 [M] |
| Nombre de colonnes 8, 10, 12 / 20, 24 | pièces 19, 21, 23, 31, 35 ; faces 353 984, 403 600, 422 304, 554 264, 607 932 (d = 0,444) ; vide entre fûts au pied 2,2953295 ; 1,6609797 ; 1,2287195 ; 1,9114192 ; 1,4292375 d, écart à `2 R sin(π/n) − d` ≤ 4,2e-8 [M] |
| Montée centrale | 21 pièces, sol `−0,5 d`, Ø au sol `10,0000004 d`, tribunal de Ø `3,3333335 d` [M] |
| R-T4 : corinthien Light et Heavy ×20 | périptère ×20 : **Light 2 191 384 faces** (1 098 944 sommets, 0,11 s), **Heavy 7 269 784** (3 638 144, 0,22 s) ; monoptère ×12 : 1 404 576 et 4 451 616 ; colonne 98 936 et 352 856 faces ; tous sous 2²⁴ [M] |
| R-T6 : `ValidateMesh` sans défaut hors colonnes | 11 pièces × 16 dérivations de la matrice : aucun défaut, une composante, volume positif [M] |
| Invariance C_n | 6,03e-7 d (monoptère n = 12, N = 384), 5,71e-7 d (n = 5, N = 80), 9,59e-7 d (périptère n = 20, N = 80, mur exclu), frise sculptée et référence marches comprises cumulées [M] |
| Socle sous la demi-ellipsoïde facettée | marge facette − pied 4,9688e-4 d (N = 384), 1,00330e-2 d (N = 64), ≤ `(c/a) R (π/segments)²` [M] ; second passage : périptère 3,1958e-4 d (N = 400) et 1,34920e-2 d (N = 80) ; c/a maximal de la grammaire (`marches=6 giron=3 segments=64`, c/a = 4,6, N = 96) 4,65410e-2 d sous la borne 5,5420e-2 (LOW-4) [M] |
| Piédestaux séparés (second passage) | 35 et 51 pièces (d = 1) ; cubes de 8 sommets et 12 faces, de z = 0 à 2 exactement ; sommets à 9,4e-8 (monoptère) et 3,9e-7 d (périptère) des plans des faces ; volume 3,8580248 d³ ; coins de la plinthe sur ceux du dessus du cube à 2,4e-7 d, plinthe dans le dessus du cube (débord ≤ 4,7e-7 d), même `float` en z ; colonnes de 2 à `12 d` (`float`), entablement posé dessus, entablement et coupole montés de `2 d` à 3e-6 près, sommets 18,1845226 et 23,1845226 ; périptère : linteau à 8,9285707 d, plafond à 12,5 d, déambulatoire 2,6111110 d ; faces à d = 0,444 : **422 448** (211 340 sommets) et **554 476** (277 410) ; GLB `piedestaux=separes` `ok` (35 et 51 pièces) ; refus nommés vus (hauteur nulle, plinthe plus large, hors de l'appui, recouvrement, k, cote nulle, pied du cube et pied de l'anneau hors des float finis) ; C_n ≤ 9,6e-7 d piédestaux compris [M] |
| Intrados aplati (revue LOW-1) | `hauteur = 1,0000001` et `1,00001` refusés (« intrados aplati : hauteur - epaisseur = 1e-07 m, au plus 8 FLT_EPSILON x cote 12.1845235 m = 1.16200671e-05 m »), `1,0001` admis [M] |
| Défauts inchangés | GLB de `cgarchi-cli` des deux types et des deux ordres identiques à l'octet (md5 `a634706c…`, `a0a0626a…`, `37971084…`, `1f3d87b2…`) ; paramètres nouveaux explicites à leur défaut : sommets et faces identiques au bit [M] ; second passage : mêmes md5, et `referenceCoupole=marches` du monoptère (`ca59c352…`), `colonnes=5 segments=64 d=1`, `marches=3 giron=10/9` inchangés ; seul `type=periptere referenceCoupole=marches` change (`c8e2df45…` → `37c9bb71…`), comme prédit ; `piedestaux=aucun` explicite identique au bit [M, `md5sum`] |

### 11.5 Écarts

- **Mesures égales aux prédictions du §4 à l'arrondi `float` près, sauf la marge du socle** (au chiffre près pour les
  comptes, dans l'arrondi `float` pour les cotes). La marge du socle sous la demi-ellipsoïde (4,9688e-4 d) est 0,4 % sous le
  produit `(c/a) ×` marge de la demi-sphère (4,987e-4) : arrondi `float` des sommets du méridien, la prédiction multipliant une
  valeur mesurée sur un autre maillage (cause 2, instrument de prédiction). Au second passage, la prédiction rejoue les
  sommets en `float` : 4,9689e-4 prédit, 4,9688e-4 mesuré.
- **Piédestaux séparés non faits au premier passage** (Dt-232) : la variante demandait une décision non couverte (orientation
  S-6, cube de la fiche plus étroit que la plinthe de Vignole) et une cote de pied dans `tholos.pose` ; arrêtée sur consigne,
  puis construite au second passage sur décision de l'utilisateur.
- **Second passage** : aucun écart ; les cotes et comptes prédits (périptère marches comprises, socle, LOW-4, LOW-1,
  piédestaux, faces, md5) égalent les mesures à l'arrondi `float` près. La série de détecteurs a demandé un cas de plus (pied
  de l'anneau hors des float finis), ajouté avant les mutations.
- **Montée centrale** : sans paramètre propre, par `marches = 0` (TH-28) ; la faisabilité la rangeait parmi les variantes « `let`
  et gardes ».
- **Test des défauts renforcé avant les mutations** : la comparaison des paramètres implicites et explicites ne pouvait pas
  rougir sur une inversion d'un `let` (les deux dérivations changent ensemble, cause 7) ; les hauteurs de l'entablement, de la
  coupole et du tambour par défaut y sont ajoutées.

### 11.6 Détecteurs vus rouges

Pilote `h6/mutate.py` du scratchpad de session (hors dépôt), sur le modèle de H5 : les 18 motifs vérifiés (une occurrence)
avant la première mutation ; par mutation, copie du fichier, build de `TU`, `TU.exe` postérieur au fichier muté vérifié,
filtre `TEST_cgarchi_tholos*:TEST_cgarchi_classical_revolve*` depuis le scratchpad, restauration depuis la copie et
comparaison octet à octet (« identique » pour les 18). Après la série : `cmp` de `classical_tholos.cpp`,
`shape_grammar_tholos.cpp` et `grammar_tholos.grammar` contre l'instantané pris avant la série (identiques), rebuild final.

| # | Détecteur | Mutation | Rouge observé (suite des variantes, et autres suites) |
|---|---|---|---|
| M1 | coupole haute de `hauteur` (TH-25) | `height = outer` (clé ignorée) | `dome_reference_…8_33_d…`, `matrix_…`, `refusals_…`, `socle_foot_rim_…` |
| M2 | intrados `(a − t, c − t)` | intrados homothétique `inner × hauteur / rayon` | `dome_reference_…8_33_d…` (intrados, ellipse intérieure) |
| M3 | enfoncement du socle ×`hCoupole / rCoupole` | grammaire : facteur 1 | `socle_foot_rim_is_below_the_faceted_half_ellipsoid` seul |
| M4 | `rReference` marches comprises | grammaire : `rStyl` dans les deux branches | `dome_reference_…` (deux types), `matrix_…`, `socle_foot_rim_…` |
| M5 | tambour `rReference − rCoupole` (TH-26) | grammaire : `rStyl − rCoupole` | `dome_reference_…12_22_d…`, `matrix_…` |
| M6 | clé `frise` passée | grammaire : clé retirée | `matrix_…`, `sculpted_frieze_raises_…` |
| M7 | architrave inchangée | facteur appliqué aussi sous la frise | `sculpted_frieze_section_…`, `sculpted_frieze_raises_…` |
| M7b | membres au-dessus de la frise relevés | troisième branche `return y` | `sculpted_frieze_section_…`, `sculpted_frieze_raises_…`, `matrix_…` |
| M8 | refus `epaisseur >= hauteur` | refus neutralisé | `refusals_…` (motif de `RevolveSection` à la place) |
| M9 | refus du facteur de frise non fini | `RequirePositive` retiré | `refusals_…` (NaN accepté) |
| M10 | corinthien de `10 d` | grammaire : élancement corinthien `1,01` | `corinthian_column_…`, `matrix_…`, `r_t4_…`, `the_new_parameters_…` |
| M11 | R-T4 par le constructeur injecté | `BuildClassicalColumnMesh` appelé à la place de `build` | `r_t4_…` ; H2 : `c5_the_column_is_built_once_…`, `a_column_build_failure_…` |
| M12 | socle `d/3` (Dt-225) | grammaire : `d / 2,9` | `matrix_…` ; H4 `c2_socle_…`, H5 `drum_extends_…` |
| M13 | vide entre fûts | grammaire : rayon de l'anneau `− d / 100000` | `column_counts_…`, `corinthian_column_…` ; 7 tests de H2 à H5 |
| M14 | C_n et grille de la coupole | coupole sur `segments + 1`, multiple de 8 seulement | `variants_keep_the_c_n_invariance`, `column_counts_…`, `r_t4_…`, `socle_foot_rim_…`, `the_new_parameters_…` ; 6 tests de H4 et H5 |
| M16 | défaut `referenceCoupole = stylobate` | grammaire : condition inversée | `the_new_parameters_…`, `dome_reference_…` (deux), `matrix_…`, `socle_foot_rim_…` ; 4 tests de H4 et H5 |
| M17 | défaut `frise = lisse` | grammaire : condition inversée | `the_new_parameters_…`, `corinthian_column_…`, `matrix_…`, `sculpted_frieze_raises_…` ; 6 tests de H3 à H5 |
| M18 | demi-sphère au périptère | grammaire : `hCoupole = rReference` pour les deux types | `the_new_parameters_…`, `dome_reference_…12_22_d…`, `matrix_…` ; H5 `c2_free_height_…` |

**Non vu rouge par une mutation du code de H6** : le contrôle `ValidateMesh` de la matrice. H6 n'ajoute aucun maillage hors de
`RevolveSection`, qui refuse toute section non simple avant construction : une mutation de la section rend une faute de
dérivation (rouge de la matrice par `ASSERT_EQ (r.fault, "")`), non un défaut de maillage. Le contrôle est le même helper que
H4 et H5, vu rouge alors (mutations M4 à M4d de H5). **Sans détecteur** : la `logic_error` « frise absente de Vitruve
ionique » de `TholosEntablatureSection`, inaccessible avec les données embarquées (même classe que les branches de Dt-219).

**Second passage** : pilote `h6b/mutate.py` du scratchpad, même protocole (18 motifs vérifiés à une occurrence avant la
première mutation ; build, `TU.exe` postérieur au fichier muté, filtre depuis le scratchpad, restauration comparée octet à
octet : « identique » pour les 18 ; après la série, `cmp` des trois sources contre l'instantané `h6b/presnap` : identiques ;
rebuild final de `TU` et `cgarchi-cli`). N12 et N19 ont été rejouées seules après l'ajout de leurs cas (même contrôle de restauration, `cmp` contre l'instantané : identique), puis rebuild final.

| # | Détecteur | Mutation | Rouge observé |
|---|---|---|---|
| N1 | demi-ellipsoïde sur le tambour de `4 d` (Dt-233 (a)) | grammaire : `hTambour = rReference − rCoupole` (tambour haussé) | `dome_reference_…12_22_d…`, `dome_reference_…8_33_d…`, `matrix_…`, `socle_foot_rim_…` |
| N2 | enfoncement ×`hCoupole / rCoupole` au périptère et à c/a maximal | grammaire : facteur 1 | `socle_foot_rim_…` |
| N3 | refus de l'intrados aplati (LOW-1) | refus neutralisé | `refusals_of_the_dome_height_…` |
| N4 | colonne posée au pied de l'anneau | `tholos.pose` : z recopiés | `separate_pedestals_…` |
| N5 | entablement au pied de l'anneau | pied = ancre seule | `matrix_…`, `separate_pedestals_…` |
| N6 | plafond du portique sur les colonnes posées | grammaire : `an.pied` retiré | `separate_pedestals_…` |
| N7 | une face normale au rayon (Dt-232) | cube posé en biais (diagonale radiale) | `separate_pedestals_…` |
| N8 | refus de la plinthe plus large | refus neutralisé | `pedestal_refusals` |
| N9 | refus du cube sans hauteur | refus neutralisé | `pedestal_refusals` |
| N10 | refus hors de l'appui | refus neutralisé | `pedestal_refusals` |
| N11 | refus du recouvrement des cubes | contrôle neutralisé | `pedestal_refusals` |
| N12 | tolérance `1e-12` de l'appui | comparaison exacte | **non rouge au premier essai** (aucun cas à un ulp) ; cas admis `rayonAppui = 5 − 1e-15` (un ulp sous la face extérieure) et cas refusé `5 − 1e-9` ajoutés ; rejouée seule : `pedestal_refusals` rouge, restauration identique |
| N13 | champ `pied` de l'anneau | ancre publiée à 0 | `separate_pedestals_…` |
| N14 | défaut `piedestaux = aucun` | grammaire : garde inversée | 46 échecs, dont 8 de la suite des variantes (`frise_reference_and_pedestals_…` compris) et les suites H2 à H5 |
| N15 | hauteur `2 d` | grammaire : `2,1 d` | `matrix_…`, `separate_pedestals_…` |
| N16 | cube de la largeur de la plinthe | grammaire : `+ d/1000` | `matrix_…`, `separate_pedestals_…`, `variants_derive_…`, `variants_keep_the_c_n_…` (refus hors de l'appui) |
| N17 | orientation des faces du cube | un triangle retourné | `matrix_…` (`ValidateMesh`), `separate_pedestals_…` |
| N18 | refus du pied de l'anneau hors des float finis | refus neutralisé | `pedestal_refusals` |
| N19 | refus du cube hors des float finis | refus neutralisé (rejouée seule, après l'ajout du cas `pied = -1e39`) | `pedestal_refusals` |

Le contrôle `ValidateMesh` de la matrice, non vu rouge au premier passage, l'est au second (N17 : `report.IsValid ()` faux sur les cubes). Refus du cube hors des float finis : cas `pied = -1e39` ajouté au test, mutation N19 (refus neutralisé) rouge sur `pedestal_refusals`.

### 11.7 Non-régression

`TU.exe` du 2026-12-21 21:02:41 et `cgarchi-cli` du 21:02:50 (MSVC Release, `windows-perso`, reconstruits après la
restauration des mutations, postérieurs à toutes les sources modifiées). `TU` **complet**, lancé depuis le scratchpad (copie
de `test/data` et de `src/cgarchi/schemas`) : **4 024 tests de 302 suites, 4 011 réussis, 0 échec, 13 ignorés** (469 s),
53 désactivés [M]. Ignorés : `gothic_rose_sh_plates` et 12 `ImportScad`, comme en H5. Écart au §10.9 (4 010 tests, 301
suites) : +14 tests et +1 suite, `TEST_cgarchi_tholos_variantes`. Filtre `TEST_cgarchi_tholos*:TEST_cgarchi_classical_revolve*` :
**110 tests de 7 suites, 0 échec** (13 s) [M]. Fichiers de test existants : aucun modifié. `git diff
src/cgarchi/shape_grammar_core*` : 0 ligne [M].

CLI : GLB identiques à l'octet aux références d'avant H6 pour les six configurations relevées : défaut (`a634706c…`),
`ordre=corinthien` (`a0a0626a…`), `type=periptere` (`37971084…`), `type=periptere ordre=corinthien` (`1f3d87b2…`),
`colonnes=5 segments=64 d=1` (`177d0894…`), `marches=3 giron=10/9` (`4a4f2c4d…`) [M, `md5sum`]. Variantes par la CLI :
`referenceCoupole=marches` 23 pièces, 422 304 faces (monoptère), 31 pièces, 554 264 faces (périptère) ; `frise=sculptee` idem ;
`colonnes` 8, 10 : 19 et 21 pièces, 353 984 et 403 600 faces ; périptère `colonnes=24` : 35 pièces, 607 932 faces ;
`marches=0` : 21 pièces, 419 232 faces ; périptère corinthien, frise sculptée, référence marches comprises : `ok`, 31 pièces,
540 824 faces [M].

Non lancés : `cggraph` (tholos non exposée avant H7), `check_*.py` de la CLI, GCC/Linux. Sous GCC (contraction FMA) :
l'identité au bit des défauts repose sur des branches (`friezeFactor != 1`, `hauteur` absente ou égale à `rayon`, rapport
`hCoupole / rCoupole` égal à 1 exactement) qui ne dépendent pas de la contraction ; le facteur de frise et la demi-ellipsoïde
sont testés à tolérance [H, à vérifier sur ci-linux].

**Second passage** : `TU.exe` du 2026-12-21 22:03:49 et `cgarchi-cli` du 22:03:58 (reconstruits après la restauration des
mutations, postérieurs à toutes les sources). `TU` **complet** depuis le scratchpad : **4 026 tests de 302 suites, 4 013
réussis, 0 échec, 13 ignorés** (495 s), 53 désactivés [M] ; écart au premier passage : +2 tests (`separate_pedestals_…`,
`pedestal_refusals`), mêmes 13 ignorés. Un premier lancement en arrière-plan a été arrêté par l'environnement (mémoire basse,
sans rapport avec le TU), relancé et mené à son terme. Filtre `TEST_cgarchi_tholos*:TEST_cgarchi_classical_revolve*` : **112
tests de 7 suites, 0 échec** (17 s) [M]. Fichiers de test des jalons H0 à H5 : aucun modifié. `git diff
src/cgarchi/shape_grammar_core*` : 0 ligne [M]. CLI [M, `md5sum`] : `a634706c…`, `a0a0626a…`, `37971084…`, `1f3d87b2…`
(défauts), `ca59c352…` (`referenceCoupole=marches`, monoptère), `177d0894…`, `4a4f2c4d…` identiques ; `type=periptere
referenceCoupole=marches` `c8e2df45…` → `37c9bb71…` (31 pièces, 554 264 faces) ; `piedestaux=separes` : monoptère
`c999ab12…` (35 pièces, 422 448 faces), périptère `f99fbf9f…` (51 pièces, 554 476 faces) ; périptère corinthien, frise
sculptée, marches comprises et piédestaux : `ok`, 51 pièces, 541 036 faces. Sous GCC, la pose et l'entablement à pied nul
gardent leurs `double` par une branche (`ring.foot == 0.0`) et une addition de zéro exacte [H, à vérifier sur ci-linux].

### 11.8 Temps

Environ 0,35 j d'agent [E] (prédictions, deux terminaux étendus, grammaire, 14 tests, 18 mutations, documents), contre 1 à
1,5 j estimés par la faisabilité ; écart de cause 6 (corinthien, nombre de colonnes et montée centrale déjà dérivables ;
patron de révolution, pilote de mutations et prédicteur H5 prêts) et piédestaux non faits (Dt-232). Second passage : environ
0,3 j d'agent [E] (piédestaux, répartition du périptère, constats de la revue, 18 mutations, documents), dans les 0,5 à 0,75 j
estimés par Dt-232 pour les seuls piédestaux.

### 11.9 Revue (2026-12-21)

Revue `/code-review` (agent `code-reviewer`) du premier passage : **APPROVE avec réserves**, 0 critique, 0 majeur, 1 MEDIUM,
4 LOW. Traitée au second passage avec les décisions de l'utilisateur du 2026-12-21 (Dt-233 (a), Dt-232).

| Constat | Traitement |
|---|---|
| **MEDIUM-1** — La clôture de Dt-224 (dette, plan §1 et §11, TO-13) rangeait sous la décision de l'utilisateur la répartition du périptère (tambour haussé), choix de l'agent | Résolu par la décision Dt-233 (a) : demi-ellipsoïde aussi au périptère, sur le tambour de `4 d` (grammaire, test réécrit, TH-26, TO-11, TO-13) ; Dt-224 close « sur décisions utilisateur, Dt-224 et Dt-233 (a) » ; §1, §2, §11 et TO-13 relus et mis en cohérence |
| **LOW-1** — `hauteur` à peine supérieure à `epaisseur` : intrados aplati en `float`, coplanaire au dessus de la corniche | Refus « intrados aplati » de `tholos.coupole` sous `8 FLT_EPSILON × max abs(z)` (TH-25, Dt-239) ; deux cas refusés et un admis au test ; mutation N3 rouge |
| **LOW-2** — Nom de test `the_new_parameters_…` et commentaire « géométrie d'avant H6 » (narration) | Test renommé `frise_reference_and_pedestals_at_their_defaults_change_nothing` ; commentaire « Géométrie de référence : frise lisse, demi-sphère, tambour de D/2 − 6 d, colonnes posées sur le stylobate » |
| **LOW-3** — §1 et §11.5 disaient « aucun écart » malgré la marge du socle à −0,4 % (cause 2) | §1 et §11.5 : « égales aux prédictions à l'arrondi `float` près, sauf la marge du socle (−0,4 %, §11.5) » ; la prédiction du second passage rejoue les sommets en `float` et égale la mesure |
| **LOW-4** — Pas de cas de marge du socle à c/a maximal | Cas `marches=6 giron=3 segments=64` (c/a = 4,6, N = 96) ajouté, marge 4,65410e-2 d sous la borne ; cas du périptère (c/a = 37/27) ajoutés |

Revue du second passage (agent `code-reviewer`, 2026-12-21) : **APPROVE**, 0 critique, 0 majeur, 0 MEDIUM, 2 LOW, tous
deux de commentaire ; contrôlés : orientation et volume des cubes, C_n, recouvrement exact (`SquaresOverlap`), mur et cubes
de la grammaire livrée disjoints (emprise du cube = emprise de la plinthe), pied commun cohérent, A.1 au bit au monoptère.

| Constat | Traitement |
|---|---|
| **LOW-1** — Le commentaire de `kFlatIntradosSlack` promettait l'intrados entier distinct du dessus de l'appui ; le seuil ne garantit que son sommet (les premiers rangs du méridien peuvent partager la cote `float`, Dt-239) | Commentaire de `shape_grammar_tholos.cpp` et de l'en-tête restreint au sommet de l'intrados, renvoi à Dt-239 |
| **LOW-2** — L'en-tête de la grammaire donnait les piédestaux du périptère comme systématiques | « piedestaux s'il y en a » aussi au périptère ; suite `TEST_cgarchi_tholos*` relancée (89 tests verts), le fichier étant lu à l'exécution |


## 12. Jalon H7 : exposition (2026-12-21)

État lu : HEAD `cd2c8fb` (« tholos »), qu'un amend peut remplacer ; le code H0 à H6 et ses documents, non commités, sont la
base. Agent `developer`. Décision de l'utilisateur prise avant le jalon : enveloppe dédiée sur le modèle de
`ParameterizedGothicRose` (QH-11, 2026-12-20 ; `ParameterizedGrammarShape` non faite, Dt-142 / Dt-206 ouvertes) ;
sentinelle 0 de `colonnes` et `giron` gardée (Dt-226, close).

### 12.1 Fait établi : résolution de la CLI

[M, `cgarchi-cli.exe` du 2026-12-21 22:03, reconstruit en fin de H6, lancé depuis le scratchpad] : `CmdGrammar`
(`cgarchi-cli/main.cpp`) charge les cinq grammaires embarquées (temple, colonne, deux roses, tholos) contre un registre
qui contient les quatre bibliothèques, et compare l'argument à l'**identifiant complet** de chacune (`embedded->id`, la
ligne `grammar <nom>/v2` du texte) ; sinon l'argument est un **chemin de fichier** (`ReadText`). Aucun répertoire de travail
ni chemin de données n'intervient : les textes sont embarqués.

- `grammar tholos/v2 --glb` : `ok`, 23 pièces, 422 304 faces, md5 `a634706c…` ; `--param type=periptere` : `ok`, 31
  pièces, 554 264 faces, `37971084…` ; corinthiens `a0a0626a…` et `1f3d87b2…` : identiques aux références de H6.
- `grammar tholos --glb` : code 1, « lecture impossible : tholos » ; **même comportement pour `rose`** (« lecture
  impossible : rose »). L'échec relevé à la revue de H6 vient de l'identifiant abrégé, nom de bibliothèque et non de
  grammaire ; Dt-215 (« `cgarchi-cli grammar tholos/v2` enregistré dès H2 ») était exact.
- Cause de la confusion : la ligne `grammar` du README de la CLI ne citait que `doric-temple/v2` et
  `colonne-cinq-ordres/v2` (corrigée). Aucun alias ajouté : la CLI ne résout aucun nom abrégé, pour aucune grammaire.
- Critère (1) tenu sans modification de la CLI ; il est désormais contrôlé par `cgarchi-cli/tests/check_tholos_commands.py`
  (Dt-215 close).

### 12.2 Fichiers

- Créés :
  - `src/cgarchi/parameterized_tholos.{h,cpp}` : `ParameterizedTholos`, `ClampTholosSettings`, `TholosGrammarParameters`,
    `ShortestFloatText` (TH-31, TH-32) ;
  - `test/tu_cgarchi_tholos_catalog.cpp` (suite `TEST_cgarchi_tholos_catalog`, 8 tests et 1 désactivé, instrument des md5) ;
  - `cgarchi-cli/tests/check_tholos_commands.py` (7 contrôles).
- Modifiés :
  - `src/cgarchi/classical_parametric_catalog.{h,cpp}` : entrée `shape.classical.tholos` ;
  - `src/cggraph/nodes/shapes/parametric_shape.cpp` : note `ShapeNotes` « Tholos (temple rond de Vitruve) » ;
  - `test/tu_cggraph_nodes.cpp`, `test/tu_cggraph_nodes_shapes.cpp`, `test/tu_cggraph_shape_catalog_id.cpp`,
    `test/tu_cggraph_parameter_id.cpp` : 12 éditions (§12.5) ;
  - `.github/workflows/build.yml` : `MAKER_EXPECTED_SHAPES` 31 → 32 ;
  - `src/cgarchi/README.md` (tholos au catalogue, grammaires embarquées), `cgarchi-cli/README.md` (identifiants de
    `grammar`).
- Non modifiés : CLI (`cgarchi-cli/main.cpp`), grammaire, bibliothèque `tholos`, `maker` (Dt-240 ; `orders.js` modifié après la revue, §12.10), CMake (les deux
  `.cpp` sont ramassés par les `file(GLOB … CONFIGURE_DEPENDS)` ; second `--build` nécessaire pour le test). Noyau :
  `git diff src/cgarchi/shape_grammar_core*` = 0 ligne [M].

### 12.3 API

- C++ : `cgarchi::ParameterizedTholos` (`Settings`, bornes `k*Min`/`k*Max`, `GetSettings`, `SetSettings`, `LastError`,
  `PieceCount`, `Derive` virtuel protégé) ; `ClampTholosSettings` ; `TholosGrammarParameters (settings)` (dix paramètres
  écrits) ; `ShortestFloatText (float)`.
- Catalogue : `{ "shape.classical.tholos", "Tholos", "classical" }`, quatrième forme classique ; nœud `cggraph`
  `shape.classical.tholos` par l'adaptateur générique.

### 12.4 Conventions arrêtées

| Question | Arrêt | Appui |
|---|---|---|
| Forme de l'enveloppe | dédiée, patron de la rose : réglages plats, traduction en `GrammarParameters`, refus en `LastError`, constructeur qui dérive (TH-31) | décision utilisateur (QH-11) ; le reste : agent ; coût du constructeur qui dérive : Dt-243 |
| Surface | dix paramètres, ceux de la grammaire, mêmes domaines et défauts, noms anglais ; sentinelle 0 (TH-31) | grammaire `tholos/v2` ; Dt-226 ; noms : décision utilisateur du 2026-12-22 (Dt-242 close) |
| Écriture des réels | plus court texte `%.<p>g` qui redonne le `float` (TH-32) | critère d'identité des GLB [M] ; diverge de la rose (Dt-241) |
| Unité du maillage | mètres (unité de la grammaire) | décision utilisateur du 2026-12-22 (Dt-242 close) |
| `maker` | compte de la CI porté à 32 ; après la revue, « Tholos » exclue de la page « Cinq ordres » (`orders.js`) | QH-8 ; décision utilisateur du 2026-12-22 (Dt-240 close) |

### 12.5 Critères de sortie

Prédictions écrites au §4 avant le premier build.

| Critère | Résultat |
|---|---|
| (1) `cgarchi-cli grammar tholos/v2 --glb` rend `ok` pour les deux types | tenu avant H7 et inchangé (§12.1) : 23 et 31 pièces, 422 304 et 554 264 faces, corinthiens 414 240 et 540 824 ; contrôlé par `check_tholos_commands.py`, 7 sur 7 verts [M] |
| (2) Tests de `cggraph` : sites rouges prédits | **12 assertions en échec, 8 tests, 4 fichiers, exactement la liste prédite** (P2), aucun autre rouge [M, `TU --gtest_filter=TEST_cggraph*` avant édition des tests : 352 tests, 8 en échec ; `tu_cggraph_nodes.cpp` l. 288, 325, 326 ; `tu_cggraph_nodes_shapes.cpp` l. 161, 162, 176 ; `tu_cggraph_parameter_id.cpp` l. 272 ; `tu_cggraph_shape_catalog_id.cpp` l. 81, 99, 100, 125, 164]. Éditions : 12, dans les 4 mêmes fichiers (3 littéraux de `tu_cggraph_nodes.cpp` ; 4 littéraux et le nom `classic[3]` de `tu_cggraph_nodes_shapes.cpp` ; `kTypesAfterQ3`, 2 littéraux de `tu_cggraph_shape_catalog_id.cpp` ; `kTypesAfterQ3` de `tu_cggraph_parameter_id.cpp`), plus 3 commentaires de compte. Après édition : 352 tests verts [M] |
| (3) `TU` complet vert | §12.8 |
| GLB de l'enveloppe aux défauts identiques à ceux de la CLI | **identiques à l'octet** pour les 4 configurations (type × ordre) : md5 `a634706c…`, `a0a0626a…`, `37971084…`, `1f3d87b2…` [M, `DISABLED_writes_the_glb_of_the_cli_pipeline` lancé depuis le scratchpad, `md5sum` et `cmp` contre les GLB de `cgarchi-cli`] ; sommets et faces égaux au bit (`memcmp`) à la dérivation de la CLI, test `defaults_derive_the_mesh_of_the_cli_bit_for_bit` |
| Dérivation aux défauts, paramètres, refus remontés | `each_setting_reaches_the_derivation` : pièces 31 (périptère), 19 (8 colonnes), 21 (sans marches), 35 (piédestaux) ; corinthien `8 064` faces de moins (12 × 672) ; `d = 1` : sommet × 1/0,444 ; giron `10/9` : bord à `d (5 + 2 × 10/9)` ; frise `+d/4`, référence marches comprises `+10/3 d`, piédestaux `+2 d` au sommet ; `refusals_…` : « contrainte (colonnes) », « contrainte (giron) », « primitive (tholos.anneau) », « primitive (tholos.coupole) » (N = 4128), `d` NaN refusé (premier passage ; depuis la revue, remis au défaut, §12.10), maillage vide, 0 pièce, la génération suivante efface l'erreur ; `an_exception_…` : 4 exceptions en « exception : … » [M] |

### 12.6 Écarts

- **Une cote de contrôle fausse dans le test** (`each_setting_reaches_the_derivation`, premier lancement) : à `marches = 0`,
  le plus grand `x` du maillage est `2,2612581 m = 5,0929 d`, et non le bord du stylobate (`5 d`) prédit : la corniche
  déborde le stylobate. Cause 1 (affirmation sur l'existant non vérifiée : le plus grand rayon pris pour celui de la plus
  basse marche, vrai seulement avec des marches). La cote remplacée par celle du sol, `−(marches + 1) d/2` (TH-7) :
  `−d/2` sans marches, `−3/2 d` au défaut [M]. Aucun autre écart : P1 à P4 égales aux mesures.
- **Le premier build ne compile pas le test nouveau** (GLOB `CONFIGURE_DEPENDS` : la régénération a lieu pendant le build,
  le fichier entre au suivant), comme en H6 ; les 8 tests de `cggraph` rouges ont été lus sur ce premier build, le test de
  l'enveloppe au second.
- **Fait établi de la CLI contraire au constat de la revue de H6** (§12.1) : rien à corriger dans la CLI ; README corrigé,
  contrôle écrit.

### 12.7 Détecteurs vus rouges

Pilote `h7/mutate.py` du scratchpad de session (hors dépôt), sur le modèle de H6 : les 15 motifs vérifiés (une
occurrence) avant la première mutation ; par mutation, copie du fichier, build de `TU`, `TU.exe` postérieur au fichier
muté vérifié, filtre `TEST_cgarchi_tholos*:TEST_cgarchi_classical_revolve*:TEST_cggraph*` (472 tests) depuis le
scratchpad, restauration depuis la copie et comparaison octet à octet (« identique » pour les 15). Après la série : `cmp`
de `parameterized_tholos.{h,cpp}`, `classical_parametric_catalog.cpp` et `parametric_shape.cpp` contre l'instantané
`h7/presnap` pris avant la série : identiques.

| # | Détecteur | Mutation | Rouge observé |
|---|---|---|---|
| M1 | plus court `%.<p>g` (TH-32) | toujours 9 chiffres (`max_digits10` du `float`) | `defaults_derive_…` (4 configurations, `memcmp`), `settings_are_written_…` |
| M1b | idem | `%.17g` (`max_digits10` du `double`, convention de la rose) | mêmes deux tests |
| M2 | nom au catalogue | « Classical Tholos » | `the_catalogue_entry_…` ; `cggraph` : `the_shape_catalogue_joins_…` (`classic[3]`) |
| M3 | défaut `Steps` = défaut de la grammaire | `steps = 3` | 5 tests de la suite (423 840 faces, 24 pièces au lieu de 422 304 et 23) |
| M4 | nom des choix de `frise` | liste inversée | `defaults_derive_…`, `each_setting_…`, `settings_are_written_…` |
| M5 | format « catégorie (sujet) : » | sujet retiré | `refusals_…`, `out_of_range_…` |
| M6 | aucune exception hors de `Regenerate` | `catch (std::exception)` retiré | `an_exception_…` (exception sortie, maillage nul) |
| M7 | bornage en place | `segments` non borné | `out_of_range_…` (`segments` 10, refus `parametre-domaine` au lieu de l'anneau) |
| M8 | pièces remises à 0 | `m_pieces = 0` retiré | `refusals_…`, `an_exception_…` (23 pièces après un refus) |
| M9 | erreur effacée avant de dériver | `m_lastError.clear ()` retiré | `refusals_…` (erreur gardée après une génération valide) |
| M10 | note `ShapeNotes` | identifiant de la note changé | `cggraph` : `the_native_only_entries_…`, `the_generic_adapter_…`, `the_catalogue_document_…` |
| M11 | bornes = domaine de la grammaire | `kDiameterMax = 3,5` | `the_catalogue_entry_…`, `every_bound_…` (`parametre-domaine`), `out_of_range_…` |
| M12 | réglage → paramètre | `ordre` lu sur `type` | `defaults_derive_…` (corinthien ↔ périptère), `each_setting_…` |
| M13 | `PieceCount` | pièces du puits remplacées par 0 | 4 tests de la suite |
| M14 | nom des choix de `referenceCoupole` | liste inversée | `defaults_derive_…`, `each_setting_…`, `settings_are_written_…` |

Contrôle de la CLI (`check_tholos_commands.py`), pilote `h7/mutate_cli.py` : par mutation, build de `cgarchi-cli`, CLI
postérieure au fichier muté vérifiée, contrôle lancé, restauration comparée octet à octet (« identique » pour les 3) ;
après la série, `cmp` de la grammaire et de `cgarchi-cli/main.cpp` contre l'instantané : identiques.

| # | Détecteur | Mutation | Rouge observé |
|---|---|---|---|
| C1 | pièces, faces, md5 des défauts | grammaire : `marches` = 3 par défaut | 5 contrôles rouges sur 7 (24 et 32 pièces, md5 changés) |
| C2 | refus `colonnes = 2` | grammaire : `require colonnes >= 2` | « contrainte (colonnes) » rouge (code 0, 251 504 faces) |
| C3 | identifiant complet seul | CLI : `tholos` résolu en `tholos/v2` | « lecture impossible » rouge (code 0) |

Après les deux séries, un commentaire de `parameterized_tholos.h` précisé (`TholosGrammarParameters` borne les indices de
choix), puis rebuild final de `TU` (22:56:50) et de `cgarchi-cli` (22:57:03), postérieurs à toutes les sources.

### 12.8 Non-régression

`TU.exe` du 2026-12-21 22:56:50 et `cgarchi-cli` du 22:57:03 (MSVC Release, `windows-perso`, reconstruits après la
restauration des mutations, postérieurs à toutes les sources modifiées). `TU` **complet**, lancé depuis le scratchpad (copie
de `test/data` et de `src/cgarchi/schemas`) : **4 034 tests de 303 suites, 4 021 réussis, 0 échec, 13 ignorés** (488 s),
**54 désactivés** [M], comme prédit (P4). Écart au §11.7 (4 026 tests, 302 suites, 53 désactivés) : +8 tests, +1 suite
et +1 désactivé, `TEST_cgarchi_tholos_catalog` et son instrument des md5 ; mêmes 13 ignorés (`gothic_rose_sh_plates` et 12
`ImportScad`). Filtre `TEST_cgarchi_tholos*:TEST_cgarchi_classical_revolve*` : **120 tests de 8 suites, 0 échec** (16 s) ;
`TEST_cggraph*` : **352 tests de 35 suites, 0 échec** (7 s) [M]. Fichiers de test des jalons H0 à H6 : aucun modifié.
`git diff src/cgarchi/shape_grammar_core*` : 0 ligne [M].

CLI : GLB identiques à l'octet aux références de H6 : défaut (`a634706c…`), `ordre=corinthien` (`a0a0626a…`),
`type=periptere` (`37971084…`), `type=periptere ordre=corinthien` (`1f3d87b2…`), `colonnes=5 segments=64 d=1`
(`177d0894…`), `marches=3 giron=10/9` (`4a4f2c4d…`) [M, `md5sum`] ; GLB de l'enveloppe (instrument désactivé, binaire
final) identiques à ceux de la CLI (`cmp`, 4 configurations). Contrôles de la CLI : `check_tholos_commands.py` 7 sur 7,
`check_rose_commands.py` 24 sur 24, `check_unicode_arguments.py` 9 sur 9 (mêmes comptes qu'avant H7) [M].

Non lancés : job `maker` de la CI (`MAKER_EXPECTED_SHAPES` = 32, Emscripten absent ici), GCC/Linux. Sous GCC (contraction
FMA), l'égalité au bit de l'enveloppe et de la CLI tient par construction (même `Instantiate`, même `Derive`, mêmes textes
de paramètres) ; les md5 de `check_tholos_commands.py` sont ceux de MSVC [H, à vérifier sur ci-linux].

### 12.9 Temps

Environ 0,3 j d'agent [E] (fait de la CLI, enveloppe, note, 8 tests, 12 éditions de `cggraph`, contrôle de la CLI, 18
mutations, documents), dans les 0,5 à 1 j estimés par la faisabilité pour l'enveloppe dédiée ; écart de cause 6 (patron de
la rose et pilotes de mutations prêts ; CLI déjà conforme).

### 12.10 Revue (2026-12-21) et correctifs (2026-12-22)

Revue `/code-review` du premier passage : **APPROVE avec réserves** (0 critique, 0 HIGH, 2 MEDIUM, 4 LOW). Décisions de
l'utilisateur du 2026-12-22 (§2) : Dt-240 (a), Dt-242 gardée ; correctifs des réserves par l'agent `developer`, même jour.

| Constat | Traitement |
|---|---|
| MEDIUM-1 (Dt-240) : la tholos entre dans la page « Cinq ordres » de `maker` au prochain build, et la page n'affiche pas le motif d'un refus | **Exclue** (décision utilisateur) : « Tholos » ajoutée à `EXCLUDED_SHAPES` de `maker/web/js/pages/orders.js`, à côté de « Greek Temple », seule page qui lit `listShapes("classical")`. Fiche corrigée : l'option (b) aurait aussi demandé que `orders.js` lise `shapeError`. Aucun contrôle de `maker` ne lit la liste exclue (`check_module.mjs` compte `listShapes("")`, inchangé, et demande un `maker.wasm` reconstruit, Emscripten absent ici) ; contrôlé : `node --check` du module (ES), vu rouge sur une copie cassée [M]. `maker.wasm` non reconstruit. Dt-240 close |
| MEDIUM-2 (Dt-242) : coût du constructeur qui dérive sous-estimé (« une dérivation jetée par nœud ») | Noms et unité **gardés** (décision utilisateur, Dt-242 close). Coût réécrit et scindé en **Dt-243** : une dérivation jetée aux défauts à **chaque construction** (création du nœud, chaque `Compute` par `make ()`, `createShape` / `makeShape` de `maker`, `wasm_api.cpp:144`), soit une par évaluation, 35 à 40 ms [M, `--gtest_repeat=10` de `the_catalogue_entry_…`] ; remède : construction différée comme le temple grec |
| LOW-1 : « plus court décimal » faux pour 2⁻⁹⁶, 2⁸⁷, 2⁹⁰ (9 chiffres au lieu de 8) | Formulé « plus court texte `%.<p>g` qui redonne le même `float` » dans `parameterized_tholos.h`, le test, `src/cgarchi/README.md`, TH-32, §12.4, Dt-241 ; exception documentée en TH-32 et sur `ShortestFloatText`, mesurée (3 exposants normaux sur 254, `python -I h7b/pow2_shortest.py`, arithmétique exacte) et figée par le test (`settings_are_written_…` : texte à 9 chiffres, et un décimal à 8 chiffres qui relit le même `float`) |
| LOW-2 : `std::clamp` laisse passer NaN, gardé dans `m_settings` et exposé par `GetParameters` | `ClampTholosSettings` remet un réel non fini (`diameter`, `tread` : NaN, ±infini) à son **défaut**, avant le bornage ; `TholosGrammarParameters` documenté « réels finis ». Le cas NaN du test des refus (refusé par la grammaire) devient le test `non_finite_reals_are_brought_back_to_their_default` (3 cas : dérivation du défaut, 23 pièces, aucun `Parameter` réel non fini). La rose a le même défaut, non corrigé (hors H7) : **Dt-244** |
| LOW-3 : `check_tholos_commands.py` lance la CLI dans le répertoire courant ; un fichier `tholos` y change le contrôle 3 | `cwd=` : sous-répertoire **vide** du répertoire temporaire. Vu : depuis un répertoire qui contient un fichier `tholos` vide, l'ancien script rend 6 sur 7 (« 'grammar' absent », catégorie `en-tete`), le nouveau 7 sur 7 [M] |
| LOW-4 : TH-31 « jamais d'exception hors de `Regenerate` » trop fort | Texte seul : `new Mesh ()` et `ComputeNormals ()` sont hors du `try`, et une exception non dérivée de `std::exception` traverserait ; comportement de la rose |

**Détecteurs vus rouges** (pilote `h7b/mutate.py` du scratchpad : motifs vérifiés à une occurrence, build de `TU`, `TU.exe`
postérieur au fichier muté, filtre `TEST_cgarchi_tholos_catalog*`, restauration comparée octet à octet : « identique »
pour les 4 ; `cmp` du fichier final contre la copie d'avant la série : identique ; fichier restauré **touché** avant le
rebuild final, `copy2` ayant rendu l'ancienne date, antérieure au `TU.exe` muté) :

| # | Mutation | Rouge observé |
|---|---|---|
| N1 | `diameter` non fini non remis au défaut | `non_finite_reals_…` |
| N2 | `tread` non fini non remis au défaut | `non_finite_reals_…` |
| N3 | `diameter` non fini remis à `kDiameterMin` au lieu du défaut | `non_finite_reals_…` |
| N4 | `ShortestFloatText` borné à 8 chiffres | `settings_are_written_…` (puissances de 2) |

**Non-régression** (`TU.exe` du 2026-12-22 05:21:36 et `cgarchi-cli` reconstruit ensuite, postérieurs à toutes les
sources ; MSVC Release, `windows-perso` ; lancés depuis le scratchpad) : `TEST_cgarchi_tholos_catalog` **9 tests, 1
désactivé, 0 échec** ; filtre `TEST_cgarchi_tholos*:TEST_cggraph*` **450 tests, 0 échec** ; `TU` complet **4 035 tests de 303 suites, 4 022 réussis, 0 échec, 13 ignorés, 54 désactivés** (513 s), soit le
§12.8 plus le test des non finis (attendu non consigné avant le lancement) ; mêmes 13 ignorés (`gothic_rose_sh_plates` et 12
`ImportScad`) ;
`check_tholos_commands.py` 7 sur 7, `check_rose_commands.py` 24 sur 24 ; GLB de l'enveloppe aux défauts (instrument
désactivé) : md5 `a634706c…`, `a0a0626a…`, `37971084…`, `1f3d87b2…`, inchangés [M, `md5sum`].
`git diff src/cgarchi/shape_grammar_core*` : 0 ligne [M]. Non lancés : job `maker` de la CI, GCC/Linux.

---

## 13. Page dédiée dans `maker` (2026-12-27)

Demande de l'utilisateur du 2026-12-27 : un module distinct pour la tholos. La page « Cinq ordres » continue de l'exclure
(Dt-240) ; elle a la sienne, `maker/web/tholos.html` (`js/pages/tholos.js`), avec sa carte à l'accueil.

- **Refus** : `shapeError` (`cgwasm/wasm_api.cpp`) rend `ParameterizedTholos::LastError ()`, affiché en bannière.
- **Amorçage** : `regenerate` rend "" pour la tholos, comme pour le temple grec ; l'OBJ texte pesait 15,8 Mo aux défauts [M].
- **Affichage** : `createShell` reçoit deux options, `view` (direction de vue, Z vers le haut) et `creaseAngle` (22°, normales
  franches par `meshDataCreased`). Les autres pages ne les passent pas.
- **Aide de la page** : au plus 16 colonnes au monoptère et 39 au périptère, avec ou sans piédestaux [M, module sous Node].
- **Mesures** (Chrome sans fenêtre) : 422 304 faces aux défauts, environ 0,3 s par mise à jour, contre 0,1 s sans arêtes
  franches. `meshDataCreased` porte le tas à 2,0 Go à 3 072 segments et lève une exception à 3 456 [M, module sous Node] :
  `refresh` (`shell.js`) l'attrape et l'annonce en bannière, le modèle précédent restant affiché.
- **Refus** : aucun export d'une forme dont `shapeError` n'est pas vide (`shell.js`, toutes les pages de formes) ; le premier
  maillage non vide est cadré.
- **Contrôles** : `check_module.mjs maker/web 33 4`, sortie 0. Non lancés : suite `TU` (aucune source native modifiée hors de
  `cgwasm`), CI.

---

## 14. Toit conique (2026-12-27)

Demande de l'utilisateur du 2026-12-27 : « ajoute le toit conique, par défaut avec Peripteros ». Convention : TH-33. Le
défaut demandé est celui de la **page** de `maker`, qui ouvre sur `Type = 1`, `Roof = 1` (l'URL garde la priorité) ; les
défauts de la grammaire et de l'enveloppe restent le monoptère à coupole.

- **Fichiers** : `data/grammar_tholos.grammar`, `parameterized_tholos.{h,cpp}`, note de `parametric_shape.cpp`, tests
  `tu_cgarchi_tholos_{variantes,catalog}.cpp`, page `maker/web/tholos.html` et `js/pages/tholos.js`. Aucun terminal nouveau,
  noyau inchangé.
- **Non-régression** : GLB de l'enveloppe à coupole (instrument désactivé), quatre configurations : md5 `a634706c…`,
  `a0a0626a…`, `37971084…`, `1f3d87b2…`, inchangés [M, `md5sum`].
- **Faces** aux autres défauts, ionique : 275 616 au monoptère, 389 464 au périptère [M], contre 422 304 et 554 264 à coupole.
- **Géométrie** à d = 1, ionique : bord du cône à 5,0929 d (monoptère) et 10,0929 d (périptère) de l'axe ; pied du socle à
  0,05556 d sous le cône, sommets et milieux d'arêtes, pour d = 0,1, 0,444 et 3, `segments` 64, 384 et 1 000 [M].
- **Limite de faces** : `segments = 4096`, refusé avec la coupole, se dérive avec le toit conique, pour les deux types [M].
- **Détecteurs vus rouges**, fichiers rétablis à l'octet :

| # | Mutation | Rouge observé |
|---|---|---|
| M1 | enfoncement du socle `rSoclePied × penteToit` (pied affleurant) | `socle_foot_is_strictly_inside_…` |
| M2 | cône au bord du stylobate au lieu du bord de la corniche | `conical_roof_covers_…`, `socle_foot_…` |
| M3 | garde `conique and monoptere` | 5 tests (`variantes`, `catalog`) |
| M4 | `Roof` écrit `coupole` dans les deux cas | 3 tests de `catalog` |

**Suites** (MSVC Release, `windows-perso`, 4 parts simultanées) : `TU` 4 608 tests, 4 595 réussis, 13 ignorés, 0 échec ;
`TU_faults` 15 réussis. `check_module.mjs maker/web 33 4` : sortie 0. `maker.wasm` reconstruit le 2026-12-27 : il embarque
aussi les modifications non commitées de `cgimg` et `cgmesh` présentes dans l'arbre.

**Page** (module sous Node, puis Chrome sans fenêtre) : limites de l'aide inchangées avec les deux toitures, les deux ordres,
avec ou sans piédestaux (16 colonnes admises et 17 refusées au monoptère, 39 et 40 au périptère) [M]. Mémoire de
`meshDataCreased` : 174 Mo à 4 096 segments pour le périptère à toit conique ; avec la coupole, exception à 3 328 au monoptère
et à 3 072 au périptère [M] : l'aide ne donne la limite de 3 000 segments que pour `Dome`.

**Statut des sources.** Aucun document du dépôt n'appuie le toit conique plein : ni la fiche §9 (Vitruve d'après Perrault, à
coupole), ni une restitution citée. L'aide de la page dit que ce toit est la restitution usuelle des tholoi grecques :
connaissance générale, **[H]**, à appuyer par une source.

**Dette à reporter** dans `debt_cgarchi.md` (modifié en ce moment par l'utilisateur) :

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟢 | Fidélité / convention | **Dt-257 — Toit conique de la tholos sans source.** Pente `2/9` étendue du toit de portique jusqu'à l'axe, cône plein à dessous plan sans charpente ni plafond distinct, socle et fleuron de la coupole repris au sommet (TH-33) ; aucun réglage de pente | Trouver une restitution cotée (Épidaure, Delphes), puis confirmer ou régler la pente et le couronnement | 0,5 j |

## 15. Matières (2026-12-27)

Demande de l'utilisateur : la même chose que les matières de l'église romane. Conventions : TH-34 à TH-36.

- **Défaut inchangé** : 67 jeux de réglages (types, ordres, toitures, piédestaux, frise, référence de la coupole, colonnes,
  marches, segments) comparés entre les modules `maker.wasm` de `4e83614` et de ce lot : positions, normales, indices et GLB
  identiques au bit près. Seul le texte d'un refus change, par son numéro de ligne [M]. Les quatre md5 de
  `check_tholos_commands.py` tiennent [M].
- **Détecteurs vus rouges**, fichiers rétablis à l'octet : arête de section non retournée, parements du mur échangés,
  intrados de la coupole en tuile, fleuron, toit du portique et marches de l'autel en enduit, plafond du portique en tuile,
  matières du cône inversées, matériaux posés sans le réglage, teinte de la tuile différente de celle de l'église.
- **Limites** : tuiles, joints de pierre et charpente ne sont pas modélisés ; le dessous du cône, plan, tient lieu de plafond.

**Dette à reporter** dans `debt_cgarchi.md` :

| Pri | Axe | Problème | Recommandation | Effort |
|---|---|---|---|---|
| 🟢 | Fidélité / convention | **Dt-260 — Matières de la tholos sans source** (TH-35) | Suivre une tholos fouillée et cotée (Épidaure, Delphes), avec Dt-257 | 0,5 j |
