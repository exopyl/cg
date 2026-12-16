# Exécution : grammaire `.grammar` de la colonne des cinq ordres

Document d'exécution du plan de `column_grammar_feasibility.md` (piste B retenue par l'utilisateur le
2026-12-16, §9). Il porte l'**état des lots** (§1), les **décisions** (§2), le **registre des
conventions** K-n (§3), le **journal de prédictions** (§4) et le **journal d'exécution** (§5 et
suivants). La faisabilité garde l'analyse, les pistes et le plan ; ce document garde ce qui a été
décidé, fait, mesuré et consigné. Dettes : `../../../debt_cgarchi.md` §10.

Base citée : le parent stable `3442ad1`. État lu : HEAD `5167c08` (2026-12-16), qu'un amend peut
remplacer. Aucun commit : l'utilisateur stage lui-même.

Statuts : **[V]** vérifié par lecture ou exécution ; **[M]** mesuré, avec l'instrument ; **[E]** estimé,
avec la méthode ; **[H]** hypothèse, avec ce qui la lèverait. Causes d'écart : liste fermée de la
discipline de conception (1 affirmation sur l'existant non vérifiée ; 2 instrument de mesure biaisé ;
3 hypothèse d'environnement ou d'outillage non vérifiée ; 4 structure de données conçue sans charge ;
5 critère d'acceptation non falsifiable ; 6 excès de pessimisme ; 7 mécanisme de vérification
neutralisé par le code).

Vérification proportionnée (consigne de l'utilisateur, 2026-12-16) : un lot ne vérifie que ce qu'il
ajoute ; une seule revue, en C3 (faisabilité §4.2).

## 1. État

| Lot | État | Section |
|---|---|---|
| C0 | **fait** le 2026-12-16 (MSVC Release ; aucun code de production modifié) : décisions consignées, R-Z0 mesuré (**86**, prédiction 0), temps de base consignés | §5 |
| C1 | **fait** le 2026-12-16 (MSVC Release) : contexte [A-10] dans le noyau, bibliothèque `colonne`, grammaire `colonne-cinq-ordres/v2` en mode `sortie = profil`, test exhaustif **0 différence sur 1 600 cas** (et 6 400 cas de variantes) ; identifiant **confirmé** par l'utilisateur après C1 (K-12) | §6 |
| C2 | **fait** le 2026-12-16 (MSVC Release ; noyau inchangé) : terminaux de clôture `colonne.tour`, `colonne.volutes`, `colonne.acanthe`, mode `sortie = maillage`, adaptateur `BuildColumnGrammarMesh` ; maillages **égaux par valeur** sur les 56 lignes figées et sur 2 256 cas admis de la grille complète ; QC-3 appliquée : `vertexBytes` de la nouvelle voie régénéré sur les **seules** lignes 21 et 22 (K-15) | §7 |
| C3 | **fait** le 2026-12-16 (MSVC Release) : `BuildClassicalColumnMesh`, `ComputeClassicalColumnLevels` et `BuildColumnProfile` passent par `colonne-cinq-ordres/v2`, `BuildEntablatureProfile` par une séquence C++ ; CLI `--grammar <fichier.grammar>`, `--trace` retiré ; références déplacées dans `tu_cgarchi_column_grammar_references.cpp` ; V-C3 **vert sur les 12 points mesurés** après optimisation du puits du noyau (K-21) ; GLB du temple inchangés ; revue confiée à un autre agent | §8 |
| C3, correction | **fait** le 2026-12-16 (MSVC Release) : constats de la revue unique (APPROVE avec réserves) corrigés avant le commit ; `BuildEntablatureProfile` comparé sur les 5 sources, **0 différence sur 768 cas** ; cas négatifs des comparateurs de maillage, voie lente et contrat de `MoveInto`, refus d'un `module` non fini épinglés ; CLI `--trace` et grammaire JSON refusés par un message explicite | §9 |
| C4 | **fait** le 2026-12-16 (MSVC Release ; base `339b3fa`, CI Linux verte d'après l'utilisateur) : ancienne voie retirée (`classical_grammar*`, JSON `grammar/v2`, schémas v1 et v2, embarquement CMake, API `*FromGrammar`, `data grammar`, 4 fichiers de tests et leur en-tête) ; `OrderHasData` et `RetainsMember` déplacés (K-26) ; l'oracle de l'ancienne voie est remplacé par des empreintes figées, reliées à elle dans le même lancement avant le retrait (K-25) ; références des fichiers retirés conservées ou converties (K-27) | §10 |

## 2. Décisions

Source de chaque ligne : **utilisateur, 2026-12-16** (faisabilité §9 : « les réponses par défaut du §6
sont adoptées sans modification »).

| Réf. | Décision | Bloque | Source |
|---|---|---|---|
| — | Piste **B** : structure au grain du bloc, profil et clôture en C++, égalité par valeur, une seule revue en C3. Pistes A, C, D, E, F écartées (faisabilité §3, §4.1) | — | utilisateur, 2026-12-16 |
| QC-1 | Granularité : **bloc** (B) | C1 | utilisateur, 2026-12-16 |
| QC-2 | **Oui** : contexte de dérivation opaque dans le noyau, entrée et sortie, transmis aux terminaux, amendement **[A-10]** de la spécification | C1 | utilisateur, 2026-12-16 |
| QC-3 | **Oui** : maillages comparés par égalité de valeur des `float` (±0 confondus) ; table d'empreintes régénérable si R-Z0 > 0, avec le compte comme justification | C2 | utilisateur, 2026-12-16 |
| QC-4 | `cgarchi-cli column --trace` **retiré** (Dt-57) | C3 | utilisateur, 2026-12-16 |
| QC-5 | **Oui** : la sous-chaîne « `configuration indisponible : bloc <clé> : <raison> (<pointeur>)` » est conservée ; le préfixe peut changer | C1 | utilisateur, 2026-12-16 |
| QC-6 | **Oui** : les garanties du chargement sont remplacées par un test exhaustif sur les données embarquées ; une grammaire de colonne externe n'a plus de garantie statique (Dt-55) | C1 | utilisateur, 2026-12-16 |
| QC-7 | **Oui** : l'entablement seul de la colonnade (`BandOverride`) passe par la séquence C++, pas par la grammaire (Dt-60) | C3 | utilisateur, 2026-12-16 |
| QC-8 | **Oui** : retrait sur un statut `ci-linux` vert rapporté par l'utilisateur, sans table Linux | C4 | utilisateur, 2026-12-16 |
| QC-9 | **Oui** : identifiant `colonne-cinq-ordres/v1`, fichier `grammar_column_orders.grammar`. **Appliqué en C1 sous `colonne-cinq-ordres/v2`** : le chargeur exige le suffixe de version du langage (K-12) ; confirmé par l'utilisateur après C1 (ligne K-12 ci-dessous) | C1 | utilisateur, 2026-12-16 |
| K-12 | **Identifiant `colonne-cinq-ordres/v2` accepté** : le suffixe est la version du langage, comme `doric-temple/v2`. K-12 et Dt-63 sont maintenues | C2 | utilisateur, 2026-12-16, après C1 |
| Dt-59 | **Lacune de clé de corniche non refusée acceptée en l'état** (`corniche_mutules`, `corniche_denticules` lues par `colonne.ordre` sans refus de leur lacune, §6.4) ; elle reste une dette | — | utilisateur, 2026-12-16, après C1 |
| — | **Test permanent de comparaison gardé tel quel** (`the_grammar_meshes_equal_the_old_path_over_the_admitted_domain`, environ 10 s) ; il disparaît en C4 avec l'ancienne voie | C3 | utilisateur, 2026-12-16, après C2 |
| Dt-64 / R-ORD | **Ordre des contrôles conservé** : `CheckSourceOrnaments` après la dérivation ; messages et ordre des refus inchangés. Dt-64 reste une dette | C3 | utilisateur, 2026-12-16, après C2 |
| V-C3 | **Critère de vitesse de C3, amendé** (remplace « banc à moins de +10 % de C0 ») : ancienne et nouvelle voie mesurées **dans le même lancement, en alternance**, médiane ; seuil **+10 % en médiane OU +5 ms en absolu**, la plus permissive des deux limites. Motif : bruit de 13 à 16 % entre deux lancements (§5.4) ; l'estimation de +5 ms sur Heavy contredisait le seuil de +10 %. Noté dans la faisabilité §5 | C3 | utilisateur, 2026-12-16, sur la recommandation faite après C0 |
| K-21, Dt-66 | **Modification du puits du noyau acceptée** (coins lus en bloc, écriture indexée, `MoveInto`), bien que non prévue par le plan | C4 | utilisateur, 2026-12-16, après C3 |
| — | **Changements de comportement publics acceptés** : nouveaux préfixes de messages (« `<document>, l. <n> : <terminal> : ` », « `BuildEntablatureProfile : ` », « `ComputeClassicalColumnLevels : ` ») ; refus d'un `module` NaN ou infini (Dt-61a) | C4 | utilisateur, 2026-12-16, après C3 |
| Dt-65 | **Coût fixe d'environ 35 µs par dérivation accepté en l'état** | — | utilisateur, 2026-12-16, après C3 |
| — | **`cgarchi-cli data grammar` gardé jusqu'en C4** | C4 | utilisateur, 2026-12-16, après C3 |
| R-MSG | **Test opus sur moteur réel lancé par l'utilisateur**, après reconstruction de `maker.wasm` ; statut rapporté par lui | C4 | utilisateur, 2026-12-16, après C3 |
| QC-8 | **CI Linux (`ci-linux`, GCC) verte sur `339b3fa`** (C0 à C3 et correction) : première vérification GCC du puits K-21 (`MeshSink::Append` en bloc, `MoveInto`) et des tests ajoutés en C1 à C3. Condition du retrait remplie ; statut rapporté, non vérifié localement (ni GCC ni journal de CI sur le poste) | C4 | utilisateur, 2026-12-16 |

## 3. Registre des conventions

Une convention n'est inscrite que pour un choix sans source, ou pour fixer la lecture d'une décision.
K-1 à K-7 sont prévues par la faisabilité (§7) ; elles sont inscrites ici au lot qui les applique.

| Réf. | Convention | Source | Inscrite |
|---|---|---|---|
| K-1 | **Granularité au bloc.** La grammaire porte les paramètres, l'ordre des zones, les gardes de zone, le choix de la corniche, les marques (champs d'ancre) et la clôture. L'énumération des membres d'un bloc reste dans le terminal `colonne.bloc` (Dt-58) | QC-1 ; faisabilité §1.3, §4.1 | C0 |
| K-2 | Données d'auteur liées par clé par le constructeur `colonne.ordre (auteur, ordre)` : `ClassicalOrders (auteur).Find (ordre)`, ou l'`OrderData` d'entrée du contexte (`ColumnDerivationContext::order`, contrainte K8), refusée si sa source ou son ordre diffère des paramètres. Champs de `od` : `mutules`, `denticules`, `volute`, `acanthe` (1 ou 0) | faisabilité §1.5 | C1 |
| K-3 | Unités des arguments réels : `m` ou `ratio`, jamais `1` (arrondi à l'entier, contrainte K5). Appliqué : `elancement` en `ratio` ; booléens et comptes de `colonne.depart` en `1` | faisabilité §2 | C1 |
| K-4 | Réels écrits en texte avec `%.*g` et `std::numeric_limits<double>::max_digits10` (17) : `ColumnProfileParameters`. Instrument : `the_real_parameters_survive_the_text_round_trip`, vu rouge sous `%g` (§6.3) | faisabilité §2 (K4) | C1 |
| K-5 | **Critère de parité** : celui du tableau de la faisabilité §4.2. Profils, cotes et conflits égaux par valeur sur tout le domaine discret ; maillages égaux par valeur des `float`, ±0 confondus ; refus de même ensemble, avec le même `bloc <clé>` et le même pointeur | QC-3 ; faisabilité §4.2 | C0 |
| K-6 | **Contrat de message opus** : la sous-chaîne de QC-5 survit ; le préfixe est libre | QC-5 ; faisabilité §1.4 (K9) | C0 |
| K-7 | Un symbole qui lie un objet (`-> a`) n'est appelé que depuis un seul site (contrainte K2). Appliqué : `Piedestal`, `Fut`, `Entablement`, `Corniche` ont chacun un site d'appel ; l'ancre `p9` est liée par les trois alternatives de `Corniche` et la seconde d'`Entablement` (R-K2, §6.3) | faisabilité §2 | C1 |
| K-8 | **Compte R-Z0.** Une coordonnée de sommet compte si elle vaut `0.f` et porte le bit de signe (`v == 0.f && std::signbit (v)`). Seules les positions des sommets du `Mesh` rendu par `BuildClassicalColumnMesh` sont comptées, par axe ; ni normales, ni GLB. Configurations comptées : les 22 lignes de `the_fingerprints_of_the_column_matrix_are_frozen` et les 34 lignes de `the_fingerprints_of_the_configurations_of_the_other_sources_are_frozen`. Le compte de sommets figé de chaque ligne sert de contrôle d'identité | sans source (choix de C0) | C0 |
| K-9 | **Temps de base.** `cg_bench` n'est pas construit dans `build/windows-perso` (`ENABLE_BENCHMARKS:BOOL=Off`, `CMakeCache.txt`) ; `bench_classical.cpp` en est une source, pas une cible. Les temps de C0 et de C3 se mesurent donc avec `TEST_cgarchi_column_grammar_references.DISABLED_time_the_column_entry_points` : mêmes points d'entrée et mêmes réglages que `BM_ClassicalColumn_Levels` et `BM_ClassicalColumn_Mesh` (ordres 0, 2, 4), plus le corinthien Heavy ; `std::chrono::steady_clock` ; médiane de 3 passes ; une passe est la moyenne de 200 appels (cotes), 50 (maillage) ou 3 (Heavy). Sans compteur d'allocations | sans source (choix de C0) | C0 |

| K-10 | **Domaines des paramètres.** Les paramètres de la grammaire sont ceux de `ColumnOptions`, avec ses défauts ; un domaine n'est pas plus étroit que ce que `ColumnOptions` accepte : entiers sur la plage d'`int`, `elancement` sur [−10³⁰⁰, 10³⁰⁰] (le langage exige des bornes finies), booléens `int 0..1`. Les refus d'une valeur hors du domaine utile restent ceux du code C++ (`ShaftProfile`, `AppendShaft`) | sans source (choix de C1) | C1 |
| K-11 | **Domaine et comparateur du test exhaustif.** Domaine principal : 5 sources × 5 ordres × 64 assignations (`og::kProfileParameters`), réglages par défaut passés par `ColumnOptionsOf` (production) ; variantes : grossier (2 segments, 8 radiaux, élancement 0,85f), fin (32, 256, 1,2f, sans entasis), élancé (1,1f, sans volutes), options (sans congés, 7 segments de fût, 1 échantillon, 3 anneaux de tête). Un ordre absent compte comme un refus, exigé de la nouvelle voie (« ordre absent de la source »). Profils : `==` sur chaque `double`, chaque champ d'anneau (et non `Ring::operator==`, à tolérance), chaque membre, la zone du fût et la grille de cannelures ; marques : `==` des six ancrages (`std::optional<double>`). Refus d'indisponibilité : texte égal depuis « `<source> <ordre> : configuration indisponible : ` » jusqu'à la fin ; autre refus : le motif de la nouvelle voie termine le message de l'ancienne | sans source (choix de C1) | C1 |
| K-12 | **Identifiant `colonne-cinq-ordres/v2`**, et non `/v1` (QC-9) : le chargeur exige « `<nom>/v2` », le suffixe étant la version du langage (`shape_grammar_core_language.cpp:299-301`, `kLanguageVersion`) ; `doric-temple/v2` suit la même règle. `/v1` demanderait un amendement du langage séparant version de grammaire et version de langage. **Confirmée par l'utilisateur** le 2026-12-16, après C1 (§2) | QC-9, contrainte du chargeur ; utilisateur | C1 |
| K-13 | **Sorties par le contexte.** Le contexte d'une dérivation de colonne est un `std::any` contenant un `ColumnDerivationContext *`. `colonne.marque (nom, valeur)` y écrit une cote nommée (noms des six ancrages de l'ancienne voie, `ColumnMarkName`), refusée si donnée deux fois ; `colonne.resultat (p)` y écrit le profil, sa hauteur étant `p.haut`. Les conflits de plan n'y sont pas : ils se calculent par `FindPlanConflicts` sur le profil, chez l'appelant (l'esquisse de la faisabilité §4.1 les y mettait). Sans contexte, marques et résultat sont sans effet | QC-2 ; faisabilité §4.1 | C1 |
| K-14 | **Ordre des refus de lacune.** L'ancienne voie contrôle toutes les lacunes du chemin avant de dériver (passe de disponibilité). La nouvelle refuse au terminal qui lit la donnée en lacune ; `colonne.fut` refuse donc, avant tout calcul, sur la lacune du fût (clé `fut`), puis sur celle du bloc `fut_haut` qu'`AppendShaft` lit (`classical_profile.cpp:524`) avant que la grammaire ne l'appelle. Sans ce second contrôle, une lacune de `fut_haut` (Vitruve toscan ; Serlio ionique, corinthien, composite ; Palladio ionique, composite), quand elle est la première atteinte, sortirait en « bloc absent » au lieu du message de lacune [V par lecture, non mesuré] | ancienne voie, `AvailabilityWalk` | C1 |
| K-15 | **Rattachement de la nouvelle voie à la table d'empreintes, tant que l'ancienne voie reste en place (C2 à C4).** Les deux tables figées (`the_fingerprints_of_the_column_matrix_are_frozen`, 22 lignes ; `the_fingerprints_of_the_configurations_of_the_other_sources_are_frozen`, 34 lignes) restent celles de l'ancienne voie, **inchangées**. La nouvelle voie s'y rattache par transitivité, dans `the_grammar_meshes_equal_the_old_path_on_the_frozen_rows` : sur chaque ligne, maillage égal par valeur à celui de l'ancienne voie, calculé dans le même lancement ; 0 `−0,0` dans la nouvelle voie ; compte R-Z0 de l'ancienne voie exigé (26 sur la ligne 21, 60 sur la ligne 22, 0 ailleurs) ; sous MSVC, `vertexBytes` de la nouvelle voie **égal à celui de l'ancienne** sur les 54 lignes à R-Z0 nul, et **figé** sur les lignes 21 et 22 (`0x9863aa1bc640b3eb`, `0xa3f33974126a8cbb`), régénérés avec le compte R-Z0 comme justification (QC-3). Les configurations des 56 lignes sont partagées par `test/column_grammar_reference_rows.h`. Au retrait (C4), la table déplacée (C3) prend ces deux valeurs ; appliqué dès C3 (K-18) | QC-3 ; sans source pour la forme (choix de C2) | C2 |
| K-16 | **Domaine des maillages.** Permanent (`the_grammar_meshes_equal_the_old_path_over_the_admitted_domain`) : 5 sources × 5 ordres × 64 assignations aux réglages par défaut et en variante grossier, plus le corinthien Light en variante grossier (3 520 cas). À la demande (`DISABLED_the_grammar_meshes_equal_the_old_path_over_the_whole_mesh_grid`) : les quatre variantes de `ClassicalColumnSettings` de K-11 (défaut, grossier, fin, élancé) et le corinthien Light et Heavy aux réglages par défaut (7 040 cas). Comparateur : refus comme K-11 ; sinon comptes, indices de chaque face et chaque coordonnée `float` comparés par `==` (±0 confondus), puis profil (K-11), conflits de plan (champ par champ) et marques contre les ancrages de l'ancienne dérivation. Critère de coût : la variante fin (256 segments radiaux) coûte 68 s ; elle reste à la demande | QC-3, K-5 ; sans source pour le découpage (choix de C2) | C2 |
| K-17 | **Paramètres et terminaux de clôture.** Paramètres `module` (`real`, `m`, écrit comme K-4 depuis le `float`), `segments_radiaux` (`int`), `volutes` (`int 0..1`), `ornements` (`enum { aucun, leger, lourd }`), défauts de `ClassicalColumnSettings`. Gardes : celles de la clôture de `grammar/v2` (CLO-2, CLO-3), sur `od.volute` et `od.acanthe`. Chaque terminal reconstruit un `ClassicalColumnSettings` (module, segments radiaux, segments de courbe lus dans les options de `depart`, niveau d'ornement) et appelle `detail::LatheColumn`, `detail::AppendIonicVolutes` ou `detail::AppendCorinthianOrnament` ; volutes et ornement sont construits dans un maillage vide, puis émis en une pièce. L'adaptateur `BuildColumnGrammarMesh` garde l'ordre des contrôles de l'ancienne voie : `CheckedOrder`, `capitalOrnaments`, dérivation, **puis** `CheckSourceOrnaments` ; une configuration que ce dernier refuse calcule donc son maillage avant le refus (Dt-64) | `BuildClassicalColumnMeshFromGrammar` ; sans source pour la forme (choix de C2) | C2 |
| K-18 | **Références déplacées** dans `test/tu_cgarchi_column_grammar_references.cpp`, qui survit à C4 : la table de 22 lignes (`the_fingerprints_of_the_column_matrix_are_frozen`), les cotes égales aux marques, le pied de fût public, l'égalité à l'oracle codé à la main et l'usage de la grammaire par les constructeurs publics. La table juge le `BuildClassicalColumnMesh` **public** (nouvelle voie), avec `vertexBytes` `0x9863aa1bc640b3eb` et `0xa3f33974126a8cbb` sur les lignes 21 et 22 (K-15, dès C3 et non en C4) et les valeurs de l'ancienne table ailleurs ; l'oracle codé à la main y est exigé égal par valeur. Retirés de `tu_cgarchi_classical_grammar_column.cpp` : la section des ancrages et des empreintes (3 tests) et 2 tests de G5 ; il garde `the_public_entry_points_equal_the_embedded_grammar_derivation`, qui compare désormais la nouvelle voie publique à l'ancienne. La table des 34 lignes (`tu_cgarchi_classical_column_sources.cpp`), hors du retrait de C4, reste en place et juge le point d'entrée public, sans changement de valeur | consigne de C3 ; sans source pour la répartition (choix de C3) | C3 |
| K-19 | **Cotes publiques par les marques.** `ComputeColumnGrammarLevels (grammaire, réglages)` dérive le profil en mode `profil` (`ColumnProfileParameters`, avec l'`OrderData` contrôlé en entrée du contexte), puis appelle `CheckSourceOrnaments`. Les cotes sont les marques multipliées par `LatheScale`, sauf `foot` (0), `top` (hauteur du profil) et `shaftFoot`, pris dans la zone du fût (`ShaftZone::foot`, et non la marque d'assemblage) ; `pedestalTop` et `entablatureFoot` ne sont rendus que si piédestal ou entablement sont cochés. Profil vide, marque absente ou profil sans fût : `std::runtime_error` « `ComputeClassicalColumnLevels : …` ». `cgarchi-cli column --grammar` calcule ses cotes avec la même grammaire que son maillage | ancienne voie (`ComputeClassicalColumnLevelsFromGrammar`) ; sans source pour la forme (choix de C3) | C3 |
| K-20 | **Séquence C++ de l'entablement seul** (QC-7, Dt-60). `BuildEntablatureProfile` refuse dans cet ordre : surcharge d'un membre inconnu ; lacune d'`architrave`, de `frise`, puis de la corniche. La corniche est `corniche_mutules` si le bloc existe et que `doricCornice == Mutules` (lacune contrôlée avant) ; sinon `corniche_denticules` (lacune contrôlée), puis `corniche` si `corniche_denticules` manque. Message de lacune : « `BuildEntablatureProfile : <source> <ordre> : configuration indisponible : bloc <clé> : <raison> (<pointeur>)` ». Les blocs sont empilés membres en ordre inverse, comme l'axiome `Entablature` de l'ancienne voie ; la hauteur est la cote finale | axiome `Entablature` de `grammar/v2` ; sans source pour l'ordre (choix de C3) | C3 |
| K-21 | **Puits du noyau.** `MeshSink::Append` lit les coins de la pièce en bloc (`Mesh::UniformFaceCorners`) quand ses faces ont toutes la même arité, face par face sinon ; il écrit les sommets par indice après un seul agrandissement. `MeshSink::MoveInto (Mesh &)` cède sommets et faces par déplacement et vide le puits. Les valeurs écrites et le contrôle des triangles sont inchangés (GLB du temple, §8.5). Instrument : `the_sink_refuses_a_non_triangle_and_moves_its_arrays_into_a_mesh`, vu rouge (§8.6). **Correction (§9)** : `MoveInto` exige un maillage sans sommet ni face, sinon `std::logic_error` sans rien changer (contrat le plus simple : il n'efface aucun autre attribut) ; voie lente (arité mixte, toute en triangles) acceptée avec les valeurs de la voie rapide. Instruments : `the_sink_moves_into_an_empty_mesh_only`, `the_sink_accepts_triangles_stored_with_mixed_arity_like_uniform_ones`, vus rouges (§9.3). Le pointeur de contexte d'un terminal n'est valide que pendant son appel (`TerminalCall`, spécification §8.5) | V-C3 ; sans source pour la forme (choix de C3) ; utilisateur, 2026-12-16, après C3 (§2) | C3 |
| K-22 | **Refus de grammaire dans la CLI.** `column`, `levels` et `grammar` rendent un `GrammarError` en JSON : `ok` faux, `error` (texte complet, « `<document>, l. <n> : …` »), `category`, `subject`, `line` ; code de sortie 1. `--grammar` attend un `.grammar` de la bibliothèque `colonne` seule, qui déclare les paramètres de la grammaire embarquée (Dt-55). `data grammar` affiche encore le JSON de `grammar/v2`, que `column` et `levels` ne lisent plus ; il disparaît en C4. **Correction (§9)** : un fichier `--grammar` dont le premier caractère non blanc est `{` est refusé avant le chargement (« `grammaire JSON grammar/v2 non acceptée : fichier .grammar attendu` », JSON, code 1) ; `column --trace`, avec ou sans valeur, est refusé (« `option retirée : --trace (…)` », sur stderr, code 2) | QC-4 ; sans source pour la forme (choix de C3) ; consigne de la correction | C3 |
| K-23 | **Instrument V-C3.** `DISABLED_time_the_column_entry_points` : un appel de chauffe par voie, puis 9 passes alternées ancienne, nouvelle ; une passe est la moyenne de 200 appels (cotes, profils, entablement), 50 (maillage) ou 1 (Heavy) ; médiane par voie ; verdict `EXPECT_LE` contre le seuil V-C3. Ancienne voie : fonctions `*FromGrammar` et `DeriveColumnProfile` de `grammar/v2` ; nouvelle : points d'entrée publics | V-C3 ; K-9 pour les réglages | C3 |
| K-24 | **Domaine de l'entablement seul.** `BuildEntablatureProfile` est comparé, sur les 5 sources, aux ordres présents × corniche dorique (2) × enveloppe (2) × volutes ioniques (2) × segments de courbe (2, 6) × surcharges de saillie (aucune, `OrnamentBackOverrides`) : 24 ordres × 32 = **768 cas**. Contre l'ancienne voie (`DeriveColumnProfile` depuis l'axiome `Entablature` de `ColumnGrammar (source)`, précédé du contrôle des surcharges) : comparateur de K-11 (`ProfileDifference`, `RefusalDifference`). Contre l'oracle codé à la main (`AppendEntablature`) : égalité au bit sur les cas admis des deux côtés ; refus de la séquence ⇒ refus de l'oracle ; refus de l'oracle seul ⇒ dorique à corniche commune ; comptes figés (448, 256, 64). L'oracle ne connaît que les corniches de Vignole : au dorique, il exige `corniche_mutules` ou `corniche_denticules` | consigne de la correction (constat MEDIUM-1) ; sans source pour le domaine (choix de la correction) | C3, correction |

| K-25 | **Empreintes figées à la place de l'oracle de l'ancienne voie.** Deux ensembles de cas, ceux des comparaisons retirées : le domaine de K-11 (`DomainPrint` : principal 1 600 cas, variantes 6 400 cas) et l'entablement seul de K-24 (`EntablaturePrint`, 768 cas). Par ensemble : comptes (cas, admis, indisponibles, ordres absents ; « autres refus » exigé nul) ; empreinte FNV-1a des **refus** (indice, drapeau, texte depuis « `<source> <ordre> : configuration indisponible : ` », ou « ordre absent »), portable ; empreinte FNV-1a des **valeurs** (indice, octets de chaque champ du profil, puis des six marques, cas admis), jugée sous MSVC seulement (FMA, comme `vertexBytes`). Valeurs figées reliées à l'ancienne voie par un test **temporaire** du même binaire, retiré avant le retrait : mêmes comptes, mêmes deux empreintes et même empreinte **cas par cas** pour l'ancienne voie (`DeriveColumnProfile`, axiome `Entablature` précédé du contrôle des surcharges) et la nouvelle (§10.2). Cas négatifs : permanent pour le domaine (`the_domain_print_sees_two_permuted_blocks`, fut_haut et chapiteau permutés : chaque cas admis change d'empreinte) ; ponctuels pour l'entablement (§10.3). Exception admise par le détecteur du retrait : la chaîne `grammar/v2` reste dans le message de refus d'un JSON de la CLI (K-22) et dans deux descriptions MCP, qui nomment le format refusé | Dt-55 (recommandation « table figée des refus par cas ») ; sans source pour la forme (choix de C4) | C4 |
| K-26 | **Lieux de `OrderHasData` et `RetainsMember`.** `OrderHasData (order, clé)` passe dans `classical::detail` (`classical_column_detail.h`, défini dans `parameterized_classical.cpp`), au même contrat (« volute », « flutes », « acanthus », faux sinon) : son seul appelant est `ClassicalColumnWarnings`. `RetainsMember` et son énumération `MemberFilter` passent dans l'espace anonyme de `shape_grammar_column.cpp` : leur seul appelant est `colonne.bloc`. `colonne.ordre` garde sa lecture directe (`d.volute`, `HasAcanthusData`) | faisabilité §1 (« à déplacer avant le retrait ») ; sans source pour les lieux (choix de C4) | C4 |
| K-27 | **Références des fichiers retirés.** Chaque assertion à valeur figée ou à oracle survivant des 4 fichiers retirés et des comparaisons à l'ancienne voie est conservée (déjà couverte ailleurs) ou convertie sur le point d'entrée public ; seules partent les assertions qui ne portent que sur l'ancienne voie (chargeur JSON, schémas, trace, passe de disponibilité, gardes JSON, export, alias v1, limites de l'interprète). Inventaire au §10.4 | consigne de C4 (« ne perdre aucune référence figée ») ; sans source pour la répartition (choix de C4) | C4 |

## 4. Journal de prédictions

Repris de la faisabilité §5. Colonne Cause : liste fermée 1 à 7 (en-tête).

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| C0 | R-Z0 = 0 sur les lignes figées [H, faible confiance] | comptage des `−0,0` (K-8), vu rouge sur une injection | **86** `−0,0` [M] : 86 sur les 22 lignes Vignole, toutes sur 2 lignes (corinthien Light 26, Heavy 60), toutes sur l'axe y ; 0 sur les 34 lignes des autres sources (§5.3) | +86 ; 2 lignes sur 56 touchées | 1 : la présence de `−0,0` n'avait pas été examinée (faisabilité §1.7) ; l'hypothèse ne portait que sur le tour, alors que les `−0,0` viennent de l'ornement corinthien (§5.3) |
| C1 | 0 différence de profil au premier build, N ≤ 1 600 | test exhaustif en mémoire (K-11) | **0 différence sur N = 1 600** au premier build [M] (736 admis, 864 refus : 800 indisponibles, 64 ordres absents, 0 autre) ; 0 sur les 6 400 cas des variantes | aucun ; N atteint la borne | — |
| C1 | Une liaison du même objet dans 3 alternatives de `Corniche` se charge et se dérive | test de la bibliothèque | **confirmé** [M] : chargement admis, chacune des trois alternatives et le passage d'`Entablement` dérivés, avec la corniche attendue | aucun | — |
| C1 | (ajoutée) Identifiant `colonne-cinq-ordres/v1` (QC-9) | chargement | refusé par le chargeur (`en-tete`) ; `/v2` appliqué (K-12) | identifiant | 1 : la règle « `<nom>/v2` » du chargeur n'avait pas été lue |
| C1 | (ajoutée) R-ORD : ordre des refus changé | test exhaustif | **ne se manifeste pas** au niveau du profil : 0 refus autre qu'une lacune ou un ordre absent. R-ORD porte sur `CheckSourceOrnaments`, appelé par les points d'entrée publics : il se jugera en C3 | — | — |
| C2 | Maillages égaux par valeur, 100 % des lignes | comparaison en mémoire (K-16) | **56 lignes sur 56** égales par valeur [M], Light et Heavy compris ; grille complète : **0 différence sur 7 040 cas**, 2 256 admis (§7.2) | aucun | — |
| C2 | (ajoutée) Table d'empreintes verte sans régénération sous MSVC, sauf peut-être les lignes 21 et 22 (R-Z0 = 86) | `vertexBytes` de la nouvelle voie contre l'ancienne (K-15) | **54 lignes sur 56** aux octets de l'ancienne voie ; seules les lignes 21 et 22 changent, avec 0 `−0,0` dans la nouvelle voie contre 26 et 60 dans l'ancienne [M] | aucun | — |
| C2 | (ajoutée) Le comparateur rougit sur un tour à `radialSegments + 1` | une neutralisation, restaurée | rouge [M] : 56 lignes sur 56, et 840 cas sur 1 128 admis du domaine permanent ; les 288 autres ont un fût cannelé, dont le tour ne lit pas `radialSegments` (§7.4) | 288 cas insensibles à la mutation | 1 : la lecture de `radialSegments` par le tour sur un fût cannelé n'avait pas été vérifiée |
| C3 | Banc à moins de +10 % ; **amendé** (V-C3) : même lancement, alternance, médiane, +10 % OU +5 ms | `DISABLED_time_the_column_entry_points` (K-23) | Premier relevé : **11 points sur 12 OK, Heavy DEPASSE** (+8,7 ms, +31,3 %). Après K-21 : **12 sur 12 OK** sur 4 relevés consécutifs, Heavy à +3,4 à +3,7 ms (+12 à +13,5 %), seuil 32,4 à 32,8 ms (§8.2) | Heavy au-delà du seuil avant K-21 ; ailleurs, coût fixe d'environ 35 µs par dérivation, sous les 5 ms | 4 : le puits du noyau copiait face par face (`FaceAt`) et par `push_back`, sans avoir été mesuré sur 172 000 sommets ; le Heavy l'a révélé |
| C3 | (ajoutée) GLB du temple et des P4 inchangés malgré la modification du puits | empreintes des 8 GLB | **8 sur 8** égales [M] (§8.5) | aucun | — |
| C3 | (ajoutée) Motifs d'opus satisfaits par les messages de la nouvelle voie [V par lecture] | motifs d'opus appliqués par node aux messages réels de `cgarchi-cli` | **21 contrôles verts** sur 6 refus réels ; détecteur rouge sur un message altéré (§8.4) | aucun | — |
| C3, correction | (ajoutée, avant mesure) `BuildEntablatureProfile` égal à l'ancienne voie et à l'oracle hors Vignole [H : seul Vignole était comparé] | K-24, 768 cas | **0 différence** contre l'ancienne voie (512 admis, 256 refus d'indisponibilité au texte égal) ; contre l'oracle, 448 égaux au bit, 64 refus de l'oracle seul (dorique à corniche commune), 0 autre écart [M] (§9.2) | aucun défaut ; l'oracle est propre à Vignole sur la corniche dorique | — |
| C3, correction | (ajoutée) Les comparaisons de Vignole seul ne voient pas une séquence fausse hors Vignole | mutation : corniche commune remplacée par `corniche_denticules` au dorique sans corniche à denticules | **confirmé** [M] : les 3 tests de Vignole restent verts ; les 2 tests de K-24 rougissent (64 différences ; comptes 320 et 0 au lieu de 256 et 64) (§9.3) | — | 5 en C3 : le critère de l'entablement seul ne couvrait qu'une source |
| C4 | Environ 1 900 lignes de `src` et 3 000 lignes de tests retirées [M sur l'existant] | `git diff --numstat` par répertoire, avant le commit | `src` hors documents : **−2 264 / +35** (dont 1 855 lignes C++ de `classical_grammar*`, 126 de JSON, 138 de schémas, 18 de CMake) ; `test` : **−3 397 / +604** ; `cgarchi-cli` : −13 / +9 [M] | `src` +364 au-delà de la prédiction, qui ne comptait que le C++ ; tests +397 | 1 : le JSON, les schémas, le CMake et l'API `*FromGrammar` n'étaient pas dans le compte de la prédiction |

## 5. Lot C0 (2026-12-16)

### 5.1 Ce qui a été fait

- Décisions QC-1 à QC-9 consignées (§2) ; registre ouvert (§3) ; journal repris (§4).
- Dettes prévues Dt-55 à Dt-62 inscrites dans `debt_cgarchi.md` §10, statut « prévue ».
- Instrument ajouté : `test/tu_cgarchi_column_grammar_references.cpp`, trois tests `DISABLED_` de la
  suite `TEST_cgarchi_column_grammar_references` :
  - `the_negative_zero_counter_sees_one_injected_negative_zero` : cas négatif de l'instrument R-Z0 ;
  - `count_the_negative_zeros_of_the_frozen_column_meshes` : compte R-Z0 par ligne (K-8) ;
  - `time_the_column_entry_points` : temps de base (K-9).
- Build : `cmake -S . -B build/windows-perso` (nouveau fichier dans le GLOB de `test/CMakeLists.txt`),
  puis cible `TU` seule, Release, sans erreur ni avertissement dans le journal de build [M].
- Aucun code de production modifié. Conformément à la consigne, ni suite `TU` complète, ni relevé
  GLB, ni parité du temple.

Lancement, depuis la racine du dépôt (2 508 Mio libres au lancement [M, `Win32_OperatingSystem`]) :

```text
build/windows-perso/test/Release/TU.exe --gtest_also_run_disabled_tests --gtest_filter=*column_grammar_references*
```

### 5.2 Cas négatif de l'instrument R-Z0 [M]

Maillage Vignole toscan aux réglages par défaut. Tous ses zéros sont rendus positifs, puis
`SetVertices` : le compte vaut **0**. Ensuite, un seul `−0,0` est injecté sur la composante 5 038 (axe
y, valeur non nulle avant l'injection) : le compte vaut **1**, sur l'axe y (`x 0 y 1 z 0 total 1`).
L'instrument voit donc un `−0,0` injecté, au bon axe, et ne compte pas les `+0,0`.

### 5.3 Compte R-Z0 [M]

Instrument : `DISABLED_count_the_negative_zeros_of_the_frozen_column_meshes` (K-8), MSVC Release x64.
Le compte de sommets de chacune des 56 lignes est égal à la valeur figée de sa table (56 `EXPECT_EQ`
verts) : les maillages comptés sont bien ceux des empreintes.

Table Vignole (`tu_cgarchi_classical_grammar_column.cpp`, 22 lignes) :

| Ligne | Ordre | Piédestal | Entablement | Ornements | Sommets | `−0,0` x | y | z | Total |
|---|---|---|---|---|---|---|---|---|---|
| 1-20 | 0 à 4 | toutes combinaisons | toutes combinaisons | aucun | 3 358 à 15 394 | 0 | 0 | 0 | **0** (chacune) |
| 21 | 3 (corinthien) | non | non | Light | 46 602 | 0 | 26 | 0 | **26** |
| 22 | 3 (corinthien) | non | non | Heavy | 171 898 | 0 | 60 | 0 | **60** |
| **Total** | | | | | | 0 | 86 | 0 | **86** |

Détail des lignes 1 à 20, dans l'ordre de la table figée (ordre, piédestal, entablement), toutes à 0 :
(0,0,0) (0,1,0) (0,0,1) (0,1,1) (1,0,0) (1,1,0) (1,0,1) (1,1,1) (2,0,0) (2,1,0) (2,0,1) (2,1,1) (3,0,0)
(3,1,0) (3,0,1) (3,1,1) (4,0,0) (4,1,0) (4,0,1) (4,1,1).

Table des autres sources (`tu_cgarchi_classical_column_sources.cpp`, 34 lignes : Palladio 2, Serlio 4,
Scamozzi 28, enveloppes comprises) : **0** `−0,0` sur chacune des 34 lignes.

**R-Z0 = 86**, sur 2 lignes sur 56. Origine, établie par différence et non par lecture du code : la
ligne 13 (corinthien sans ornement) compte 0, et les lignes 21 et 22 ne diffèrent d'elle que par
`capitalOrnaments`. Les `−0,0` viennent donc de `AppendCorinthianOrnament` (acanthe), pas du tour.
La fonction qui les produit n'a pas été lue [H : un plan de symétrie y = 0 de l'ornement, calculé
par un produit à opérande négatif].

Conséquences, sans régénération en C0 :
- **QC-3 s'applique en C2.** Si `colonne.acanthe` émet ses pièces dans le puits (`float(double(v) + t)`,
  contrainte K6), les 86 coordonnées deviennent `+0,0`. Seul le `vertexBytes` des lignes 21 et 22 de la
  table Vignole doit alors changer, sous MSVC. Comptes, indices de faces, boîte et volume restent
  inchangés, ainsi que les 54 autres lignes [E, par construction : `−0,0 + 0,0 = +0,0` ne change que
  le signe des zéros].
- **Dt-62 devient effective** en C2 (`debt_cgarchi.md` §10).
- La faisabilité chiffrait R-Z0 à +0,25 j (§8). Ce surcoût est confirmé, borné à deux valeurs
  `vertexBytes`.
- Limite : seuls les réglages des lignes figées sont comptés. Cannelures, segments et modules non
  par défaut ne le sont pas (minorant hors de ces lignes).

### 5.4 Temps de base [M]

`bench_classical` **n'est pas une cible** : c'est une source de `cg_bench`, qui n'est pas configuré
dans `build/windows-perso` (`ENABLE_BENCHMARKS:BOOL=Off`). Instrument équivalent : K-9. MSVC Release
x64, deux lancements successifs du même binaire, valeur par appel, médiane de 3 passes.

| Mesure (réglages par défaut) | Lancement 1 | Lancement 2 | Écart entre lancements |
|---|---|---|---|
| Cotes, ordre 0 | 9,2 µs | 9,9 µs | 8 % |
| Cotes, ordre 2 | 79,7 µs | 78,3 µs | 2 % |
| Cotes, ordre 4 | 83,4 µs | 82,6 µs | 1 % |
| Maillage, ordre 0 | 286,3 µs | 249,1 µs | 13 % |
| Maillage, ordre 2 | 1 803,3 µs | 1 727,8 µs | 4 % |
| Maillage, ordre 4 | 778,1 µs | 775,2 µs | 0,4 % |
| Maillage, corinthien Heavy | 29 676,1 µs | 34 459,2 µs | 16 % |

Constats pour C3 :
- **Le bruit entre deux lancements atteint 13 à 16 %** (maillage toscan, Heavy). Il dépasse le seuil
  de « +10 % » du critère de C3. Comparé à une seule mesure de C0, ce critère n'est pas falsifiable
  (cause 5 en puissance). Proposition : en C3, mesurer l'ancienne et la nouvelle voie dans le **même**
  lancement, en alternant, et augmenter le nombre de passes du Heavy.
- La faisabilité estime le surcoût de la piste B à moins de 5 ms au pire cas Heavy (§2, [E]). Rapporté
  aux 30 à 34 ms mesurés, cela fait jusqu'à **+17 %**, au-delà du seuil de +10 %. L'estimation et le
  seuil se contredisent sur Heavy : à trancher avant C3 (seuil par configuration, ou estimation
  révisée après C2).

### 5.5 Non vérifié

- La fonction de l'acanthe qui produit les `−0,0` (§5.3, [H]).
- Le build et l'exécution des tests désactivés sous GCC (`ci-linux`) : le fichier n'utilise que la
  bibliothèque standard et des API déjà employées par les tests voisins.
- `cg_bench` lui-même : il n'a été ni configuré ni lancé.

## 6. Lot C1 (2026-12-16)

### 6.1 Ce qui a été fait

- **Noyau, [A-10]** (QC-2). `TerminalCall::context` (`std::any *`, jamais nul pendant une
  dérivation) et une surcharge `Derive (instance, puits, contexte, limites)` ; la forme sans contexte
  dérive avec un contexte vide propre à l'appel, sans autre changement. Le contexte est passé par
  référence (`std::any &`), et non par valeur comme l'écrivait QC-2 (`Derive (…, std::any
  context)`) : une sortie doit revenir à l'hôte. Spécification : en-tête des amendements, §1 et §8.5
  de `temple_grammar_language.md`.
- **Bibliothèque `colonne`** : `src/cgarchi/shape_grammar_column.{h,cpp}`. Constructeurs `ordre`,
  `depart`, `bloc`, `fut`, `passe` (objets `ordre` et `profil`, champ `haut`) ; sorties `marque` et
  `resultat` vers le contexte (K-13). Aucun calcul dupliqué : `bloc` appelle
  `ProfileAssembler::AppendMember` sur les membres retenus par `RetainsMember`, `fut` appelle
  `detail::AppendShaft`, `depart` appelle `detail::IonicBandOf` ; chaque terminal copie le profil reçu
  (O(B·P), B ≈ 10 blocs). Adaptateur : `ColumnProfileParameters` (options en texte, K-4) et
  `DeriveColumnGrammarProfile`.
- **Grammaire** `src/cgarchi/data/grammar_column_orders.grammar`, `colonne-cinq-ordres/v2` (K-12),
  17 paramètres au grain de `ColumnOptions` (K-10), `sortie enum { profil }` ; embarquée par
  `src/cgarchi/CMakeLists.txt` comme celle du temple (`ColumnOrdersGrammarText`).
- **Tests** : `test/tu_cgarchi_shape_grammar_column.cpp`, suite `TEST_cgarchi_shape_grammar_column`,
  4 tests (R-K2, aller-retour des réels, test exhaustif, cas négatif du comparateur).
- Build : `cmake -S . -B build/windows-perso` (nouveaux fichiers dans les GLOB), cible `TU`, Release :
  0 erreur, 0 avertissement dans le journal [M] (noyau, bibliothèque, temple et test recompilés).

### 6.2 Résultats [M]

| Mesure | Résultat |
|---|---|
| Noyau sans en-tête de domaine : `grep -cE '#include.*(classical_\|gothic_\|shape_grammar_temple\|shape_grammar_column\|parameterized_)'` sur les 8 fichiers `shape_grammar_core*` | **0** ; **1** sur une copie du scratchpad où `shape_grammar_core.h` inclut `shape_grammar_column.h` |
| Test exhaustif, domaine principal (K-11) | **N = 1 600**, 0 différence : 736 profils admis égaux par valeur (sommets, anneaux, membres, hauteur, zone du fût, cannelures, 6 marques) ; 864 refus des deux côtés : 800 indisponibilités au texte égal, 64 ordres absents (Vitruve composite), 0 autre refus |
| Test exhaustif, variantes (K-11) | 6 400 cas, 0 différence ; 3 456 refus (3 200 indisponibilités, 256 ordres absents) |
| Durée du test exhaustif | 748 ms pour 8 000 cas, deux voies comprises (MSVC Release) |
| Tests ciblés `*shape_grammar*` | **233 tests, 9 suites, verts** (dont les 4 nouveaux, la table figée, les documents figés et la parité du temple), 10 désactivés, 41,7 s |
| Tests de l'ancienne voie `*classical_grammar*` | **65 tests, 4 suites, verts** |

Mémoire libre avant chaque lancement de `TU.exe` : 2 420, 2 597, 2 515 et 2 480 Mio [M].

### 6.3 Cas négatifs, vus rouges une fois [M]

Une seule construction neutralisée, trois fichiers copiés au scratchpad puis restaurés ; sha256
vérifiés identiques après restauration (`sha256sum -c`), puis reconstruction et relance vertes.

| Neutralisation | Test rouge | Ce qu'il montre |
|---|---|---|
| `ColumnProfileParameters` écrit les réels en `%g` | `the_real_parameters_survive_the_text_round_trip` : 3 échecs (0,85f, 1,2f, 1,1f) ; `the_grammar_profiles_equal_the_old_path_over_the_whole_domain` : 2 224 différences sur les 6 400 cas des variantes, la première en `y` d'un sommet du fût (R-TXT) | l'aller-retour en texte, et le test exhaustif, voient un bit perdu |
| Gardes des deux premières alternatives de `Corniche` échangées dans la grammaire | `one_anchor_bound_in_several_alternatives_loads_and_derives` (corniche à denticules attendue, à mutules obtenue) ; test exhaustif : 16 différences sur 1 600 (Vignole dorique avec entablement) | R-K2 et le comparateur voient une alternative mal choisie |
| Permutation du test `the_comparator_sees_two_permuted_blocks` rendue identique | ce test : 16 différences pour 736 cas admis | le cas négatif du comparateur échoue sans permutation |

Le comparateur lui-même est vu rouge par le test permanent `the_comparator_sees_two_permuted_blocks`
(grammaire embarquée, `fut_haut` et `chapiteau` permutés : une différence sur chaque cas admis).
Non vu : la branche « autre refus » du comparateur (K-11), qu'aucun cas du domaine n'atteint.

### 6.4 Écarts et constats

- **Identifiant** (K-12, Dt-63) : `colonne-cinq-ordres/v1` est refusé par le chargeur ; `/v2` appliqué,
  décision à confirmer. Cause 1.
- **Conflits de plan** hors du contexte (K-13), contrairement à l'esquisse non normative de la
  faisabilité §4.1 : fonction pure du profil.
- **Lacune lue par `has_block`** : `colonne.ordre` lit la présence de `corniche_mutules` et
  `corniche_denticules` sans refuser leur lacune, alors que l'ancienne passe rendait l'assignation
  inadmissible. Aucune donnée embarquée n'a de lacune sur ces clés (matrice figée de
  `tu_cgarchi_classical_orders_sources.cpp`) ; le test exhaustif rougirait si une version des
  données en introduisait une (Dt-59).
- **R-ORD** ne se manifeste pas au niveau du profil (§4) ; à juger en C3 sur les points d'entrée.

### 6.5 R-EF : réestimation de C2 à C4 [E]

Ce que C1 a appris : la chaîne d'objets reproduit l'ancienne voie au bit près dès le premier build ;
le contexte suffit pour l'entrée (`OrderData` en mémoire) et la sortie ; l'infrastructure du test
exhaustif (domaine, refus, comparateur) se réutilise en C2 ; la seule surprise est une affirmation
non vérifiée sur l'existant (K-12).

| Lot | Plan (faisabilité §5) | Réestimation | Raison |
|---|---|---|---|
| C2 | 0,5-1 j | **0,5-0,75 j** | Domaine et comparateur prêts ; reste le tour, les volutes, l'acanthe et l'adaptateur du puits vers `Mesh`. R-Z0 = 86 borne la régénération à deux `vertexBytes` (QC-3) |
| C3 | 0,5-1 j, revue 0,25-0,5 j | **0,75-1,25 j**, revue 0,25-0,5 j | Plus que prévu : `BuildEntablatureProfile` doit quitter l'axiome `Entablature` pour une séquence C++ avec `BandOverride` (QC-7) ; les 43 appels de `BuildColumnProfile` passent des `OrderData` copiés par le contexte (K-2 exige source et ordre inchangés, à vérifier sur chaque appel) ; R-ORD et R-MSG se jugent là ; l'instrument K-9 doit être étendu à l'alternance (V-C3) |
| C4 | 0,5-0,75 j | **0,5-0,75 j** | Inchangé |

Reste à faire : **2 à 3,25 jours calendaires** (plan : 1,75 à 3,25 j). Marge ±40 % maintenue.

### 6.6 Non vérifié

- Le build et l'exécution sous GCC (`ci-linux`) : le noyau et la bibliothèque n'utilisent que la
  bibliothèque standard et des API déjà compilées sous GCC ; aucune valeur n'est sensible à la
  contraction FMA (aucune cote calculée par l'évaluateur).
- La suite `TU` complète (prévue en C3) ; la vitesse de la nouvelle voie (C3, V-C3).
- Le besoin effectif du second contrôle de `colonne.fut` (K-14), établi par lecture seulement.

## 7. Lot C2 (2026-12-16)

### 7.1 Ce qui a été fait

- **Décisions de l'utilisateur après C1**, consignées (§2) : identifiant `colonne-cinq-ordres/v2`
  accepté (K-12 et Dt-63 maintenues) ; lacune de clé de corniche non refusée acceptée en l'état,
  qui reste une dette (Dt-59).
- **Terminaux de clôture** dans la bibliothèque `colonne` (`shape_grammar_column.{h,cpp}`) :
  `colonne.tour`, `colonne.volutes`, `colonne.acanthe`. Ils appellent `detail::LatheColumn`,
  `detail::AppendIonicVolutes` et `detail::AppendCorinthianOrnament` de
  `parameterized_classical.cpp`, sans calcul dupliqué (K-17).
- **Grammaire** : `sortie enum { profil, maillage }`, défaut `profil` inchangé. En `maillage`, la
  dérivation rend le profil et les marques au contexte, comme en `profil`, puis émet le tour, les
  volutes et l'ornement sous les gardes CLO-2 et CLO-3 de `grammar/v2`. Quatre paramètres de
  clôture (K-17).
- **Adaptateur** : `ColumnMeshParameters (order, settings)` et `BuildColumnGrammarMesh (settings,
  profil, conflits, marques)`, de même signature que `BuildClassicalColumnMesh` plus les marques.
  Le maillage est copié depuis le puits (`SetVertices`, `SetTriangleFaces`).
- **Tests** (`test/tu_cgarchi_shape_grammar_column.cpp`) : `the_grammar_meshes_equal_the_old_path_on_the_frozen_rows`
  (K-15), `the_grammar_meshes_equal_the_old_path_over_the_admitted_domain` (K-16) et
  `DISABLED_the_grammar_meshes_equal_the_old_path_over_the_whole_mesh_grid` (K-16). Configurations
  des 56 lignes extraites dans `test/column_grammar_reference_rows.h`, partagé avec l'instrument R-Z0
  de C0 (`tu_cgarchi_column_grammar_references.cpp`), qui n'a plus de copie propre.
- **Noyau inchangé** : aucun fichier `shape_grammar_core*` modifié en C2.
- Build : cible `TU`, Release, sans reconfiguration (aucun `.cpp` ajouté) ; 0 erreur, 0
  avertissement [M, journal complet après recompilation des trois sources touchées]. Le texte
  embarqué est régénéré par la dépendance CMake (5 688 octets, égal au fichier).

### 7.2 Comparaison des maillages [M]

MSVC Release x64. Égalité par valeur des `float`, ±0 confondus (K-16). Temps des deux voies cumulés.

| Domaine | N cas | Admis | Refus | Différences | Durée |
|---|---|---|---|---|---|
| 22 lignes Vignole + 34 lignes des autres sources (Light et Heavy compris) | 56 | 56 | 0 | **0** | 296 à 433 ms selon le lancement (632 080 sommets) |
| Permanent : défaut, grossier, corinthien Light grossier | 3 520 | 1 128 | 2 392 | **0** | 9,9 s |
| Grille complète, à la demande | 7 040 | 2 256 | 4 784 | **0** | 92,1 s |

Détail de la grille complète (deuxième lancement) : défaut 1 600 cas, 516 admis, 4,8 s ;
grossier 1 600, 516, 2,4 s ; fin 1 600, 516, **67,9 s** ; élancé 1 600, 516, 4,3 s ; corinthien Light
320, 96, 4,2 s ; corinthien Heavy 320, 96, 8,5 s. Mesurée avant la factorisation du test dans
`RunMeshSweeps`, sur une bibliothèque de même sha256 que la version livrée ; la forme désactivée n'a
pas été relancée.

Refus : même ensemble, mêmes textes d'indisponibilité. À ce niveau, 1 084 refus sur 1 600 aux
réglages par défaut, contre 864 au niveau du profil (§6.2) : les 220 de plus viennent de
`CheckSourceOrnaments` (cannelures hors Vignole, corniche à mutules absente).

### 7.3 Table d'empreintes (QC-3, K-15) [M]

- **Lignes vertes sans régénération** : les 20 lignes Vignole 1 à 20 et les 34 lignes des autres
  sources. Le `vertexBytes` de la nouvelle voie y égale celui de l'ancienne, octet pour octet.
- **Lignes régénérées** : la 21 (corinthien Light) et la 22 (corinthien Heavy), pour la nouvelle
  voie seulement. Justification : le compte R-Z0, **26 et 60** `−0,0` dans l'ancienne voie, exigé par
  le test ; **0** dans la nouvelle. Valeurs : ancienne voie `0xb99e0f74796135eb` et
  `0xef913a01fa55fbbb`, égales à la table figée ; nouvelle voie `0x9863aa1bc640b3eb` et
  `0xa3f33974126a8cbb`. Comptes, indices de faces et valeurs sont inchangés : seuls les octets des
  zéros diffèrent.
- **Table de l'ancienne voie** : non modifiée. Elle juge l'ancienne voie jusqu'en C4.

### 7.4 Cas négatif du comparateur [M]

Une seule neutralisation : `colonne.tour` construit son tour avec `radialSegments + 1`.
`shape_grammar_column.cpp` copié au scratchpad avec son sha256, modifié, reconstruit, lancé,
restauré, `sha256sum -c` **OK**, reconstruit.

- `the_grammar_meshes_equal_the_old_path_on_the_frozen_rows` : **rouge sur les 56 lignes** (par
  exemple « sommets : 3358 / 3918 »).
- `the_grammar_meshes_equal_the_old_path_over_the_admitted_domain` : **840 différences** sur 1 128
  cas admis. Les 288 autres sont les fûts cannelés de Vignole : leur tour prend sa grille angulaire
  dans les cannelures, et ne lit pas `radialSegments` (`classical_lathe.cpp:70-93`, [V par lecture]).
  La mutation est sans effet sur eux, sans que le comparateur soit aveugle. Cause 1.

### 7.5 Tests ciblés [M]

Le noyau n'est pas touché. Lancement unique depuis la racine, 2 566 Mio libres :

```text
build/windows-perso/test/Release/TU.exe --gtest_also_run_disabled_tests --gtest_filter=*shape_grammar_column*:*classical_grammar*:*column_grammar_references*count*:*column_grammar_references*negative*-*whole_mesh*
```

**73 tests, 6 suites, verts**, 26,5 s : 6 de `TEST_cgarchi_shape_grammar_column`, 65 de
l'ancienne voie (4 suites `*classical_grammar*`), et les 2 instruments R-Z0 de C0 sur l'en-tête
partagé (86 `−0,0`, injection vue à 1, 56 comptes de sommets figés égaux). Mémoire libre avant les
quatre lancements de `TU.exe` : 2 576, 2 818, 2 827 et 2 566 Mio.

### 7.6 Écarts et constats

- Aucun écart sur les prédictions de parité (§4).
- **Coût d'un refus tardif** (Dt-64). `CheckSourceOrnaments` vient après la dérivation, comme dans
  l'ancienne voie, qui ne l'appelait toutefois qu'après le profil et avant la clôture. La nouvelle
  voie construit donc tour, volutes et ornement avant de refuser : 220 cas sur 1 600 aux réglages
  par défaut. Ce coût est à juger en C3, avec R-ORD : on peut appeler le contrôle avant la
  dérivation, au prix de l'ordre des refus.
- **Copies supplémentaires.** L'ornement et les volutes sont construits dans un maillage vide, puis
  copiés dans le puits, puis dans le `Mesh` rendu. C'est l'estimation O(V) de la faisabilité §2 ;
  elle sera mesurée en C3 (V-C3).
- **Insensibilité de la mutation** sur les fûts cannelés (§7.4).

### 7.7 Non vérifié

- La table figée des autres sources (`TEST_cgarchi_classical_column_sources`) n'a pas été relancée
  en C2 : elle sort du périmètre de lancement fixé. L'ancienne voie n'a pas changé en C2, et la
  nouvelle égale ses octets sur ces 34 lignes, dans le même lancement.
- Build et exécution sous GCC (`ci-linux`). La clôture n'ajoute aucun calcul : le puits ajoute
  `+ 0,0`, exact. Les octets ne sont jugés que sous MSVC (K-15).
- La suite `TU` complète, la parité du temple et la revue : prévues en C3.

## 8. Lot C3 (2026-12-16)

### 8.1 Ce qui a été fait

- **Décisions de l'utilisateur après C2**, consignées (§2) : test permanent de comparaison gardé
  jusqu'en C4 ; ordre des contrôles conservé (Dt-64) ; critère V-C3 déjà amendé.
- **Points d'entrée publics sur la grammaire**, sans changement de signature :
  `BuildClassicalColumnMesh` appelle `shape_grammar::BuildColumnGrammarMesh` ;
  `ComputeClassicalColumnLevels` appelle `ComputeColumnGrammarLevels` (K-19) ;
  `classical::BuildColumnProfile` est défini dans `shape_grammar_column.cpp` et dérive la grammaire
  embarquée. Ses anciennes définitions sont retirées de `classical_grammar_column.cpp`. Les fonctions
  `*FromGrammar` et toute l'ancienne voie restent en place jusqu'en C4.
- **`BuildEntablatureProfile`** : séquence C++ dans `classical_profile.cpp` (QC-7, Dt-60, K-20).
- **Adaptateurs paramétrés par la grammaire** : `LoadColumnGrammar (texte, source)` (bibliothèque
  `colonne` seule), surcharges de `DeriveColumnGrammarProfile` et `BuildColumnGrammarMesh` sur une
  grammaire donnée, `ComputeColumnGrammarLevels`. Les messages portent le nom du point d'entrée public.
- **Noyau** : puits accéléré et `MeshSink::MoveInto` (K-21), pour V-C3.
- **CLI** (`cgarchi-cli/main.cpp`) : `column` et `levels --grammar <fichier.grammar>` ; `--trace`
  retiré (QC-4, Dt-57) ; la commande `grammar` connaît les bibliothèques `temple` et `colonne` et
  l'identifiant `colonne-cinq-ordres/v2` ; refus de grammaire en JSON (K-22). `data grammar` est
  gardé jusqu'en C4 et documenté comme JSON de l'ancienne voie. README et descriptions MCP mis à jour.
- **Références déplacées** dans `tu_cgarchi_column_grammar_references.cpp` (K-18), avec les tests
  `the_public_profile_builders_run_the_grammar_and_the_entablature_sequence` (préfixe du document,
  frise absente, repli mutules vers denticules, lacune de frise de Palladio toscan) et
  `the_sink_refuses_a_non_triangle_and_moves_its_arrays_into_a_mesh` (noyau). `AnchorsOf`
  (`tu_cgarchi_classical_shaft_shape.cpp`) lit les marques de la nouvelle voie ; `OldMesh`
  (`tu_cgarchi_shape_grammar_column.cpp`) appelle explicitement l'ancienne voie.
- **Instrument V-C3** (K-23).

### 8.2 V-C3 [M]

MSVC Release x64, `TU.exe --gtest_also_run_disabled_tests --gtest_filter=*column_grammar_references*time*`,
depuis la racine. Relevé sur le code livré, 3 047 Mio libres. Médianes de 9 passes alternées, en µs.

| Point d'entrée | Ancienne | Nouvelle | Écart | Seuil | Verdict |
|---|---|---|---|---|---|
| `ComputeClassicalColumnLevels` ordre 0 | 8,8 | 40,2 | +31,4 (+357 %) | 5 008,8 | OK |
| `BuildClassicalColumnMesh` ordre 0 | 257,7 | 322,6 | +65,0 (+25,2 %) | 5 257,7 | OK |
| `BuildColumnProfile` ordre 0 | 6,5 | 39,0 | +32,4 (+497 %) | 5 006,5 | OK |
| `ComputeClassicalColumnLevels` ordre 2 | 83,0 | 118,9 | +35,9 (+43,2 %) | 5 083,0 | OK |
| `BuildClassicalColumnMesh` ordre 2 | 1 645,4 | 1 373,2 | −272,1 (−16,5 %) | 6 645,4 | OK |
| `BuildColumnProfile` ordre 2 | 81,4 | 119,6 | +38,1 (+46,8 %) | 5 081,4 | OK |
| `ComputeClassicalColumnLevels` ordre 4 | 83,6 | 119,3 | +35,7 (+42,7 %) | 5 083,6 | OK |
| `BuildClassicalColumnMesh` ordre 4 | 550,9 | 682,1 | +131,2 (+23,8 %) | 5 550,9 | OK |
| `BuildColumnProfile` ordre 4 | 81,1 | 118,4 | +37,3 (+46,0 %) | 5 081,1 | OK |
| `BuildClassicalColumnMesh` Heavy | 27 527,4 | 31 242,8 | +3 715,4 (+13,5 %) | 32 527,4 | OK |
| `BuildEntablatureProfile` ordre 1 | 6,9 | 3,4 | −3,5 | 5 006,9 | OK |
| `BuildEntablatureProfile` ordre 3 | 11,4 | 6,6 | −4,8 | 5 011,4 | OK |

Le seuil est partout celui de +5 ms, plus permissif que +10 % : V-C3 juge donc ici un écart absolu.

Historique du Heavy :

- **Premier relevé**, avant K-21 : +8,7 ms (+31,3 %), **DEPASSE**. Sonde ponctuelle : ornement 31,7 ms,
  `MeshSink::Append` 6,6 ms, copie du puits vers le `Mesh` 2,2 ms, profil 0,2 ms, tour 0,7 ms.
  `Append` lisait les coins face par face (`GetFaceVertex`) et écrivait par `push_back`.
- **Coins lus en bloc, puis écriture indexée** : `Append` passe à 2,3 ms. Deux relevés : +6,0 ms
  (DEPASSE), puis +4,4 ms (OK). Verdict instable.
- **`MoveInto`** (la copie du puits devient un déplacement ; sonde : 1,1 ms de copie évitée) : trois
  relevés consécutifs à +3,4, +3,7 et +3,5 ms, puis le relevé du tableau à +3,7 ms. **4 sur 4 OK**,
  marge de 1,3 à 1,6 ms.

Le surcoût restant du Heavy est surtout fait de l'ornement, construit dans un maillage vide puis copié
dans le puits (estimation O(V) de la faisabilité §2). Le coût fixe d'une dérivation, environ 35 µs,
domine les cotes et les profils (Dt-65). L'ordre 2 est plus rapide : l'ancienne voie y recopiait le
maillage dans `AppendOrnament` [H : non instrumenté].

### 8.3 CLI [M]

Dans `scratchpad/cli`, avec `colonne.grammar` = copie de `src/cgarchi/data/grammar_column_orders.grammar` :

- `column --settings ionique.json`, avec et sans `--grammar colonne.grammar` : OBJ **identiques**
  (`cmp`), JSON identiques hors chemin de sortie (8 546 sommets, 17 080 faces) ; `levels`, avec et
  sans `--grammar` : sorties identiques.
- `column … --trace` : « valeur manquante pour --trace », usage, code 2.
- Grammaire mutée (`colonne.tourx`) : `{"category": "nom-inconnu", "error": "bad.grammar, l. 107 :
  terminal 'colonne.tourx' absent de la bibliotheque 'colonne'", "line": 107, "ok": false,
  "subject": "colonne.tourx"}`, code 1.
- Vitruve ionique : `"error": "embedded:grammar_column_orders.grammar, l. 86 : colonne.fut :
  vitruve ionique : configuration indisponible : bloc fut : fut_haut sans listel au bas : conges du
  fut impossibles (/ordres/ionique/blocs/fut_haut/membres[0])"`, catégorie `primitive`, sujet
  `colonne.fut`, ligne 86, code 1.
- `grammar colonne-cinq-ordres/v2 --param sortie=maillage --param ordre=ionique --glb` : 17 304 faces,
  GLB identique à celui du même fichier chargé par chemin. Sans `sortie=maillage` : « maillage vide »,
  code 1 (le défaut est `profil`, qui n'émet rien).
- `python cgarchi-cli/tests/check_unicode_arguments.py <exe>` : **9 verts sur 9** (ACP 1252).

### 8.4 R-MSG et opus

- Motifs d'opus appliqués par node (`scratchpad/cli/rmsg.mjs`) aux messages réels de `cgarchi-cli
  column` sur 6 refus (Vitruve dorique et ionique, Serlio et Palladio corinthien et composite) :
  **21 contrôles verts**. Le préfixe du document remplacé par l'ancien (« `vignole-column : ` ») donne
  le même `shortReason` (motif et pointeur, `planches.js:129-137`) ; le message enveloppé satisfait
  `wasm-generator.test.ts:310`, `:396` et `:494`.
- Détecteur validé : sur un message altéré (`bloc fxt`, pointeur sans `/`), 3 contrôles rouges.
- **Test opus sur moteur réel non lancé** : il lit `maker/web/maker.wasm`, versionné, qu'on ne peut
  reconstruire ici (emcc absent du PATH, `maker/build.ps1` écrit dans `maker/web`, hors périmètre).
  Statut laissé à l'utilisateur, après reconstruction du WASM.

### 8.5 Empreintes GLB [M]

`scratchpad/glb.sh`, un relevé, après K-21 : Parthénon `12891bd6`, extérieur `e26a5802` ;
Héphaïsteion `6d494195`, extérieur `693bfeb8` ; Arès `036a7bff` ; `cgarchi-cli grammar` P4 `96773b4d`,
`e9fb6121`, `5982acd3`. **8 sur 8** égales aux références : la modification du puits ne change rien
au temple.

### 8.6 Cas négatifs, vus rouges une fois [M]

Une mutation par fichier, appliquées ensemble ; `shape_grammar_core.cpp` et `classical_profile.cpp`
copiés au scratchpad avec leur sha256, mutés, reconstruits, lancés, restaurés, `sha256sum -c` **OK**
sur les deux, reconstruits, 4 tests verts.

- Puits : contrôle des triangles neutralisé dans les deux branches (coins en bloc et face par face).
  `the_sink_refuses_a_non_triangle_and_moves_its_arrays_into_a_mesh` : **rouge**, 3 échecs (pièce
  de quads admise, pièce mixte admise, 4 pièces au lieu de 2).
- Entablement : membres empilés dans l'ordre du JSON au lieu de l'ordre inverse.
  `the_public_profile_builders_equal_the_hand_coded_oracle` : **rouge**, 160 échecs ;
  `the_public_entry_points_equal_the_embedded_grammar_derivation` : **rouge**, 40 échecs (« sommet 0 »).
  `the_public_profile_builders_run_the_grammar_and_the_entablature_sequence` reste vert : il juge les
  refus et le choix de la corniche, pas l'empilement.

### 8.7 Builds et suite complète [M]

- Cibles `TU`, `TU_faults`, `cgarchi`, `cgarchi-cli`, `opus`, `cggraph_nodes`, `cggraph_ui` (toutes
  celles qui lient `cgarchi`) : MSVC Release, **0 avertissement, 0 erreur**.
- Suite `TU` complète, un lancement, depuis la racine, 3 003 Mio libres : **3 803 exécutés, 3 791 verts, 0 échec, 12 sautés** (les 12 `ImportScad`, OpenSCAD absent), 41 désactivés, 459 s. Contre la référence de 3 796 : +6 (`TEST_cgarchi_shape_grammar_column`, C1 et C2), +5 (références déplacées, K-18), +1 (test du puits, K-21), −5 (retirés de `tu_cgarchi_classical_grammar_column.cpp`) = +7, exact. Les 43 appels de `BuildColumnProfile`, la surface `Parameter` figée et la table des 34 lignes des autres sources y sont verts.

### 8.8 Écarts et constats

- **V-C3** : Heavy au-delà du seuil avant K-21 (§4, cause 4). Le noyau a été modifié en C3, ce que le
  plan ne prévoyait pas ; valeurs inchangées (8 GLB, table de 22 lignes, comparaisons de C2).
- **Comportements changés** sur les points d'entrée publics : préfixes des messages (« `<document>,
  l. <n> : <terminal> : ` » pour la colonne, « `BuildEntablatureProfile : ` » pour l'entablement,
  « `ComputeClassicalColumnLevels : ` » pour une marque absente) ; un `module` non fini est refusé
  (Dt-61a) ; `column --grammar` calcule les cotes avec la grammaire donnée (K-19) ; `*profile` et
  `*conflicts` ne sont pas écrits en cas d'échec.
- `options.order` n'est lu par aucun constructeur de profil [V, grep] ; la documentation de
  `BuildColumnProfile` le dit.
- `<cstdint>` reste inclus dans `tu_cgarchi_classical_grammar_column.cpp` sans usage ; le fichier
  disparaît en C4.

### 8.9 Non vérifié

- Build et exécution sous GCC (`ci-linux`), dont les octets du puits modifié : les `vertexBytes` ne
  sont jugés que sous MSVC (K-15).
- Test opus sur moteur réel (§8.4).
- La revue unique de C3, confiée à un autre agent.

## 9. Lot C3 : correction après la revue unique (2026-12-16)

La revue unique de C3 a rendu **APPROVE avec réserves** : 1 constat MEDIUM, 8 LOW. Ils sont corrigés
avant le commit de l'utilisateur et avant C4. Pas de nouvelle revue (consigne).

### 9.1 Décisions de l'utilisateur sur C3

Consignées au §2 : modification du puits du noyau acceptée (K-21, Dt-66) ; changements de
comportement publics acceptés (nouveaux préfixes de messages, refus d'un `module` NaN ou infini) ;
Dt-65 (environ 35 µs par dérivation) acceptée en l'état ; `data grammar` gardé jusqu'en C4 ; test
opus sur moteur réel lancé par l'utilisateur après reconstruction de `maker.wasm`.

### 9.2 Constats et ce qui a été fait

| Constat | Fait |
|---|---|
| MEDIUM-1 : `BuildEntablatureProfile` comparé sur Vignole seul | Deux tests sur les 5 sources (K-24). `the_entablature_sequence_equals_the_old_path_for_the_five_sources` (`tu_cgarchi_shape_grammar_column.cpp`, retiré avec l'ancienne voie en C4) : **768 cas, 0 différence** ; 512 admis, 256 refus, tous d'indisponibilité, au texte égal ; 64 cas avec surcharges non vides ; 1 ordre absent (Vitruve composite). Derniers blocs admis : `corniche` 480, `corniche_denticules` 16, `corniche_mutules` 16 ; 32 doriques à mutules demandées sans corniche à mutules (repli sur la corniche commune). `the_entablature_sequence_equals_the_hand_coded_oracle_for_the_five_sources` (`tu_cgarchi_column_grammar_references.cpp`, survit à C4) : 448 égaux au bit, 256 refus de la séquence (tous refusés aussi par l'oracle), 64 refus de l'oracle seul (doriques de deux sources hors Vignole, dont Serlio, l'autre non relevée ; aucune source hors Vignole n'a de corniche à mutules ni à denticules [M, `data orders`] : l'oracle les exige, la séquence prend `corniche`). **Aucun défaut dans la séquence C++** [M] |
| LOW-1 : cas négatif des comparateurs de maillage | `the_mesh_comparator_sees_a_one_ulp_shift_and_a_permuted_face`, dans les deux fichiers : copie égale ; un sommet décalé d'un ulp (`std::nextafter`) et une face aux coins permutés (rotation) vus, au message exact ; un 0 rendu `−0,0` non vu (±0 confondus) |
| LOW-2 : voie lente d'`Append` non testée | `the_sink_accepts_triangles_stored_with_mixed_arity_like_uniform_ones` : maillage tout en triangles en arité mixte (`SetFace` quadrilatère puis triangle, `UniformFaceCorners` nul), accepté, sommets et faces égaux à la voie rapide |
| LOW-3 : contrat de `MoveInto` | Choix le plus simple : `mesh` sans sommet ni face exigé, sinon `std::logic_error` sans rien changer (contrat dans `shape_grammar_core.h`) ; `the_sink_moves_into_an_empty_mesh_only`. Seul appelant : `BuildColumnGrammarMesh`, sur un `Mesh` neuf ; le puits n'est pas modifié au-delà du contrat, d'où aucun relevé GLB |
| LOW-4 : durée du pointeur de contexte | `shape_grammar_core_library.h` (`TerminalCall`) et spécification §8.5 : valide pendant l'appel du terminal seulement, jamais conservé |
| LOW-5 : CLI | `column --trace` (avec ou sans valeur) : « `option retirée : --trace (la trace de dérivation de l'ancienne grammaire JSON n'existe plus)` », code 2 ; `--grammar` dont le premier caractère non blanc est `{` : « `grammaire JSON grammar/v2 non acceptée : fichier .grammar attendu` », code 1, aucun fichier écrit. Description de la propriété `grammar` (MCP) et README mis à jour |
| LOW-6 : `module` non fini | Documenté dans `parameterized_classical.h` (réglages et `BuildClassicalColumnMesh`) ; `a_non_finite_module_is_refused_by_the_column_mesh` (NaN, ±infini : préfixe du document, motif « `parametre 'module' : nombre attendu, lu '` », profil non écrit ; 7,3 admis) |
| LOW-7 : renvois | `shape_grammar_column.h` : plage K-1 à K-24 ; « (K6) » devenu « contrainte K6 de `column_grammar_feasibility.md`, règle du puits de la spécification §8.2 » ; faisabilité, K6 : `MeshSink::Append` au lieu de numéros de ligne ; Dt-66 : la mention contradictoire est récrite (voie lente mesurée, hypothèse sur les terminaux restante, avec ce qui la lèverait) |
| LOW-8 : marge du Heavy | Noté ici : dans V-C3 (§8.2), la marge du Heavy est d'environ 1,2 à 1,6 ms sous le seuil ; le test est `DISABLED_` ; un relevé à la demande peut rougir sur une machine plus lente, sans que le code ait changé |

### 9.3 Cas négatifs, vus rouges une fois [M]

Une mutation par point, appliquées ensemble ; `classical_profile.cpp`, `shape_grammar_core.cpp`,
`shape_grammar_column.cpp` et les deux fichiers de test copiés au scratchpad avec leur sha256,
mutés, reconstruits, lancés, restaurés, `sha256sum -c` **OK** sur les cinq, reconstruits, verts.

| Mutation | Test rouge |
|---|---|
| Au dorique sans `corniche_denticules`, `corniche_denticules` exigée au lieu de `corniche` (sans effet sur Vignole) | `the_entablature_sequence_equals_the_old_path_for_the_five_sources` : 64 différences (« refus de la nouvelle voie seule : … bloc absent : dorique/corniche_denticules ») ; `…_hand_coded_oracle_for_the_five_sources` : 320 refus au lieu de 256, 0 au lieu de 64. Restés **verts** : `the_public_entry_points_equal_the_embedded_grammar_derivation`, `the_public_profile_builders_equal_the_hand_coded_oracle`, `the_public_profile_builders_run_the_grammar_and_the_entablature_sequence` (Vignole) : la lacune du constat MEDIUM-1 est confirmée |
| Voie lente d'`Append` : coin `(k + 1) % 3` | `the_sink_accepts_triangles_stored_with_mixed_arity_like_uniform_ones` (faces `6, 7, 5…` au lieu de `5, 6, 7…`) |
| Contrôle de `MoveInto` neutralisé | `the_sink_moves_into_an_empty_mesh_only` : 8 échecs (pas d'exception, maillage et puits modifiés) |
| `module` non fini remplacé par 1 dans `ColumnMeshParameters` | `a_non_finite_module_is_refused_by_the_column_mesh` : 9 échecs (3 valeurs × préfixe, motif, profil écrit) |
| `MeshValueDifference` : retour vide après les comptes | `the_mesh_comparator_sees_…` (références) : 2 échecs (ulp, face) |
| `MeshDifference` : comparaison des coordonnées puis des faces neutralisées (deux lancements) | `the_mesh_comparator_sees_…` (`shape_grammar_column`) : l'ulp puis la face vus manquants |

CLI, avant et après : `column --trace` rendait « valeur manquante pour --trace » (§8.3) ; il rend
désormais « option retirée … », code 2, y compris `--trace 1`. `column --grammar` sur la sortie de
`data grammar`, et sur un JSON précédé de blancs : refus, code 1, aucun OBJ écrit ; `levels --grammar
colonne.grammar` : code 0 [M].

### 9.4 Builds et tests [M]

- Cibles `TU`, `cgarchi-cli`, `opus`, MSVC Release : **0 avertissement, 0 erreur** (journal complet
  de la dernière construction, sources touchées recompilées).
- Tests ciblés `*column_grammar*:*shape_grammar*:*classical_grammar*:*classical_shaft_shape*:*temple*` :
  **394 tests, 25 suites, verts**, 219 s, 2 930 Mio libres.
- Suite `TU` complète, un lancement, depuis la racine, 3 064 Mio libres : **3 810 exécutés,
  3 798 verts, 0 échec, 12 sautés** (`ImportScad`, OpenSCAD absent), 41 désactivés, 457 s. Contre la
  référence de 3 803 : +7 (2 de K-24, 2 cas négatifs de comparateur, 2 du puits, 1 du module), exact.
- `python cgarchi-cli/tests/check_unicode_arguments.py <exe>` : **9 verts sur 9** (ACP 1252).
- Pas de relevé GLB : le temple n'est pas touché ; le puits ne change qu'au contrat de `MoveInto`.

### 9.5 Non vérifié

- Build et exécution sous GCC (`ci-linux`) des tests ajoutés. Le message du module contient le texte
  de `printf` (`nan`, `inf`), que le test ne fige pas.
- Qu'aucun terminal actuel n'émette un maillage triangulé en arité mixte (Dt-66, [H]).
- Test opus sur moteur réel : à lancer par l'utilisateur (§2).

## 10. Lot C4 : retrait de l'ancienne voie (2026-12-16)

Base `339b3fa` ; CI Linux verte sur cette base d'après l'utilisateur (§2, QC-8), condition du retrait.
Conventions K-25 à K-27 ; dettes `debt_cgarchi.md` §10.6.

### 10.1 Ce qui a été fait

Recherche des dépendances avant toute suppression [M, grep des symboles et des fichiers sur tout le
dépôt hors `build/`] : seuls `cgarchi`, `cgarchi-cli` (code et README) et les tests citaient
l'ancienne voie ; ni `maker`, ni `opus.cli`, ni `sinaia`, ni `sulina`, ni `vecna`, ni `cggraph`.
`cgarchi_mcp.py` n'appelle pas `data grammar` ; ses deux descriptions du paramètre `grammar` nomment
le format refusé et restent (K-25).

| Fichier | Changement |
|---|---|
| `classical_grammar.{h,cpp}`, `classical_grammar_column.{h,cpp}`, `classical_grammar_data.h` | supprimés (1 855 lignes) |
| `data/grammar_vignole_column.json`, `schemas/grammar-v1.schema`, `schemas/grammar-v2.schema` | supprimés |
| `src/cgarchi/CMakeLists.txt` | embarquement du JSON retiré (`VignoleColumnGrammarJson`) |
| `parameterized_classical.{h,cpp}` | `BuildClassicalColumnMeshFromGrammar`, `ComputeClassicalColumnLevelsFromGrammar` et la déclaration anticipée de `classical::grammar` retirées ; `OrderHasData` défini dans `classical::detail` (K-26) |
| `classical_column_detail.h` | déclaration de `OrderHasData` |
| `shape_grammar_column.cpp` | `MemberFilter` et `RetainsMember` dans l'espace anonyme (K-26) ; plus d'inclusion de l'ancienne voie |
| `shape_grammar_column.h`, `classical_acanthus.h` | commentaires : registre K-1 à K-26, renvoi de `HasAcanthusData` |
| `cgarchi-cli/main.cpp` | sous-commande `data grammar` retirée (usage, branche, inclusion) ; refus d'un JSON et de `--trace` inchangés |
| `cgarchi-cli/README.md`, `src/cgarchi/README.md` | `data grammar` et la grammaire JSON retirés ; embarquement des `.grammar` |
| `test/tu_cgarchi_classical_grammar_{column,json,sources,v2}.cpp`, `test/classical_grammar_test_support.h` | supprimés (60 tests, aucun désactivé) |
| `test/tu_cgarchi_shape_grammar_column.cpp` | comparaisons à l'ancienne voie remplacées par les empreintes figées (K-25) ; cas négatif du domaine |
| `test/tu_cgarchi_column_grammar_references.cpp` | références converties contre l'oracle codé à la main (K-27, §10.4) ; R-Z0 figé ; instrument de temps de la seule nouvelle voie |
| `test/tu_cgarchi_classical_column_sources.cpp` | capacités `OrderHasData` et `HasAcanthusData` calculées des données |
| `test/slow_tests.cmake` | label slow porté par la comparaison des maillages à l'oracle (768 maillages) |

### 10.2 Empreintes figées reliées à l'ancienne voie [M]

Un test temporaire, compilé dans le même binaire que l'ancienne voie et retiré avant sa suppression,
a calculé les empreintes des deux voies sur les mêmes cas (K-25). Résultat : identiques, comptes,
empreinte des refus, empreinte des valeurs et empreinte de chaque cas.

| Ensemble | Cas | Admis | Indisponibles | Ordres absents | Autres | Refus | Valeurs (MSVC) |
|---|---|---|---|---|---|---|---|
| Domaine, principal | 1 600 | 736 | 800 | 64 | 0 | `0xd7eb856def2dfbe5` | `0x0e2ab66df6ea09a9` |
| Domaine, variantes | 6 400 | 2 944 | 3 200 | 256 | 0 | `0x2318db4333a46e25` | `0xaf6e3156f0319959` |
| Entablement seul | 768 | 512 | 256 | 0 | 0 | `0xe684f53074cc6f65` | `0x335c0642a0e1b13d` |

Les comptes du domaine reprennent ceux de C1 (736 admis sur 1 600) ; l'oracle de l'entablement
reste à 448 égaux, 256 refus de la séquence, 64 refus de l'oracle seul.

### 10.3 Cas négatifs, vus rouges une fois [M]

| Mutation | Rouge | Restauration |
|---|---|---|
| Détecteur du retrait (motif des symboles et fichiers retirés, hors `.md`), copie de `parameterized_classical.cpp` avec `#include <cgarchi/classical_grammar.h>` ajouté, dans le scratchpad | 1 occurrence (0 sur les copies intactes) | copie jetée |
| Idem, copie de `cgarchi-cli/main.cpp` avec une branche `args[2] == "grammar"` | 1 occurrence | copie jetée |
| `classical_profile.cpp`, `BuildEntablatureProfile` : corniche à denticules exigée partout | empreinte de l'entablement (32 admis, 480 autres refus) et oracle de l'entablement (32 égaux) | copie, sha256 `8af65232…` vérifié |
| `classical_profile.cpp`, même fonction : hauteur décalée d'un ulp (`std::nextafter`) | empreinte des valeurs seule (`0x662562d128cd9b5d`), comptes et refus inchangés ; oracle de l'entablement rouge | copie, sha256 `8af65232…` vérifié, reconstruit |
| Permutation de fut_haut et chapiteau (permanent) | `the_domain_print_sees_two_permuted_blocks` : chaque cas admis change d'empreinte | — |

### 10.4 Références des fichiers retirés (K-27)

| Fichier retiré | Tests | Conservées ailleurs | Converties | Abandonnées (ancienne voie seule) |
|---|---|---|---|---|
| `…_column.cpp` | 17 | comptes toscans 3 358 / 6 712 / volume (`tu_cgarchi_classical_column.cpp`, ligne 0 des 22 lignes figées) ; corniche dorique et conflits de plan (voie publique) | profils et maillages toscans, cinq ordres et ornements contre l'oracle (`the_tuscan_matrix…`, `the_profile_matrix…`, `the_meshes_of_the_profile_matrix_and_ornaments…`) ; conflits de plan ; zone du fût hors module (`ordersWithOutside == 3`) ; ornement corinthien soumis aux volutes et au détail | trace (Dt-57), limites de profondeur et de formes, tolérance 1e-4, grammaire mutée, terminaux de clôture sans données, terminaux du lecteur JSON |
| `…_json.cpp` | 27 | — | — | chargeur JSON, export canonique, schémas, refus statiques (Dt-55 : remplacés par le test exhaustif de C1 et les empreintes) |
| `…_sources.cpp` | 9 | disponibilité par configuration et blocs nommés (`tu_cgarchi_classical_column_sources.cpp`) | profils des autres sources dérivés ou bloc nommé ; bloc absent du fichier (« bloc fut_haut : bloc absent du fichier ») | table de disponibilité, assignations, axiomes, grammaire d'une autre source |
| `…_v2.cpp` | 7 | — | capacité acanthe calculée des données (`the_data_capabilities_are_computed_from_the_loaded_data`) | déclaration des sources, alias v1, lecture stricte de la liste `data`, garde `has_block`, export |

Comparaisons de `tu_cgarchi_shape_grammar_column.cpp` et `tu_cgarchi_column_grammar_references.cpp`
retirées : domaine (→ empreinte), entablement (→ empreinte), permutation de blocs (→ cas négatif de
l'empreinte), maillages des lignes figées (→ 22 lignes et oracle), compte R-Z0 de l'ancienne voie (→
compte figé de l'oracle, 26 et 60) ; maillages du domaine admis et de la grille (Dt-67, décision de
l'utilisateur, §2).

### 10.5 Builds et tests [M]

| Contrôle | Résultat |
|---|---|
| Reconfiguration et build Release complet (`cmake --build build/windows-perso --config Release`, 17 cibles dont `cgarchi`, `cgarchi-cli`, `opus`, `sinaia`, `TU`) | code 0 ; 0 ligne `warning` dans le journal ; refait après les mutations du §10.3 : code 0, 0 `warning` |
| Détecteur du retrait (code, tests, scripts, configuration ; documents exclus) | **0 occurrence** ; validé sur cas négatif (§10.3) |
| `TU` complet depuis la racine | **3 755 exécutés** (3 810 − 55 : 60 tests retirés avec leurs fichiers, 6 tests de comparaison à l'ancienne voie retirés, 11 ajoutés), 280 suites, **3 743 passés, 12 sautés (`ImportScad`), 0 échec, 39 désactivés** (41 − 2 : grille des maillages, compte R-Z0 de l'ancienne voie), 440 s, code 0 |
| GLB d'opus et de `cgarchi-cli grammar` (8 fichiers) | Parthénon `12891bd6`, extérieur `e26a5802`, Héphaïsteion `6d494195`, extérieur `693bfeb8`, Arès `036a7bff`, P4 `96773b4d`, `e9fb6121`, `5982acd3` : **8 / 8 inchangés** |
| Script de la CLI (`check_unicode_arguments.py`) | 9 / 9, code 0 |
| `cgarchi-cli data grammar` | refusé, code 2 (« jeu de donnees inconnu : grammar ») ; `data orders` et `data hephaistos` inchangés |

### 10.6 Non vérifié

- **CI Linux (GCC)** : verte sur `61792a9` d'après l'utilisateur (2026-12-16). Ce commit amende
  `339b3fa` et porte C0 à C4 ; parent stable `5167c08`. Les empreintes K-25 n'y sont jugées que
  par leurs comptes et leurs refus, la partie des valeurs ne l'étant que sous MSVC.
- Prédiction C4 (§4) : mesurée par `git diff --numstat` sur l'arbre de travail ; le `git diff --stat`
  du commit reste à lire par l'utilisateur.
- `maker.wasm` n'est pas reconstruit : il ne dépendait d'aucun symbole retiré [M, grep].
