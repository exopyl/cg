# Lot R4 de la rose gothique : rose à zones, calée sur la rose ouest de Notre-Dame de Paris

**Recette** : étude de faisabilité et plan, agent `architect`. **Nature** : analyse seule ; aucun code, aucun commit.
**Base lue** : worktree `agent-a61a174e7cc7a9c6b` (`a3017dc` + MVP R0, RG0 à RG4, R3, non commités). Date : 2026-12-19.
**Skills** : `global-context` (règle de mesure), `cpp-specialist`. `cmake-patterns` non chargé : aucun choix de build en jeu (l'embarquement d'une grammaire suit le patron existant).
**Statut** : plan **validé** par l'utilisateur le 2026-12-19 : pistes P1, F0 puis F1, T0 (§3) et défauts recommandés de QR4-1 à QR4-9 (§6), R4-4 inclus. **Amendement du 2026-12-19 (décision de l'utilisateur, D-3 issue (c))** : QR4-2, C1-P prend κ = 1,06 (milieu du relevé d/2r 1,04 à 1,08) au lieu de 0,95, ρ = 0,35 ; les lobes voisins non sécants (κ ≥ 1) entrent au domaine. Les mentions « κ < 1 » du §2.2 (têtes de Paris) et « Exclu : lobes tangents (κ ≥ 1) » de R4-a se lisent sous cet amendement ; détail : `rose_zones_contract.md` §3.4 et §4.2, journal §1.16.
**Exécution** : R4-0 livré le 2026-12-19 : contrat `rose_zones_contract.md`, journal §1.16 de `gothic_rose_windows_implementation.md`, où le journal de prédictions du §5 est reporté (§2). R4-1 livré le 2026-12-19 : journal §1.17, corrections de revue au §1.18. **Décisions validées par l'utilisateur le 2026-12-19** : D-13 (raccord C13), D-14 (refus du point de tangence), D-15 (C1-P hors de `rose::Head`), D-16 (objet secteur), D-17 (domaine de C1-P borné par la géométrie : refus RF-17 et RF-18, seuil du raccord). R4-2 livré le 2026-12-19 : journal §1.19 (`rose-zones/v2` embarquée, F0 ; `--grammar` ; R4-a, R4-b, R4-c, R4-j, R4-k, R4-l partie R4-2) ; **décisions validées par l'utilisateur le 2026-12-19** : D-18 (F1 refusé par le terminal avant R4-4, RF-19), D-19 (CLI : fichier refusé par le chargeur, code 1). R4-3 livré le 2026-12-19 : journal §1.22 (préréglage `paris-ouest` embarqué et son chargeur, `--preset`, adaptateur image → `Bitmap`, cadrage de SH émulé ; R4-f, R4-g, R4-h en test, R4-l, R4-k verts ; R4-i publié, hors de la prédiction : Ps(pierre) 1,9392 contre [1,79 ; 1,91], Dt-186) ; **décisions validées par l'utilisateur le 2026-12-19** : D-20 à D-25. Corrections de revue de R4-3 : journal §1.23 (cause de l'écart de R4-i mesurée : pourtour VLD contre SH) ; **validées par l'utilisateur le 2026-12-19** : D-26 (encodage des préréglages) et QR4-10, option (a) : le pourtour suit VLD (§6.1, journal §1.24). R4-4 livré le 2026-12-19 : journal §1.25 (décalage F1 analytique, paire D₁₂, écoinçons ajourés, préréglage en F1 ; R4-a, R4-b1, R4-b2, R4-e, R4-j, R4-k, R4-l verts ; R4-g publié, haut du fond hors du relevé de 0,81, Dt-194 ; R4-i republié, dans la prédiction de R4-4) ; soumises : D-27 (défauts de la grammaire), D-28 (chutes et refus des écoinçons), D-29 (conventions du décalage). Corrections de revue de R4-4 : journal §1.26 (violation d'accès de `pairSpandrels` corrigée, Rot_{n_ext} mesurée sur le niveau 2, décalage C13 testé, justification de D-27 corrigée). **Décisions validées par l'utilisateur le 2026-12-20** : D-27, **option (b)** : les défauts de `rose-zones/v2` sont alignés sur le préréglage (`fond = decale`, `ecoincons = ajoures`) ; D-28 et D-29 telles que rédigées (journal §1.25) ; mise en œuvre : journal §1.27. Bilan : §5, « Bilan de R4 ».
**Statuts** : **[V]** lu, avec `chemin:ligne` ; **[M]** mesuré, avec l'instrument ; **[E]** estimé, avec la méthode et la marge ; **[H]** hypothèse, avec ce qui la confirmerait. Une absence constatée par recherche textuelle est un minorant.

**Instruments de cette étude** : scripts Python hors dépôt, dans `C:\Users\c_lau\AppData\Local\Temp\claude\s\718390378158\scratchpad\r4\`.
- Axes et échelle de VLD fig. 4 : `axes.py`, `ticks.py`.
- Profils radiaux : `prof.py`.
- Contour des têtes par lancer de rayons, puis ajustement de cercles de Kåsa : `heads.py`, `heads2.py`.
- Têtes intérieures : `inner2.py`.
- Largeur des colonnettes : `colw.py`.
- Fond extérieur et largeur de l'arcature : `bottom.py`, `band.py`.
- Sections de la fig. 5 : `f5.py`, `f5b.py`.
- Ps, Pr et profils des dessins de SH : `shps.py`, `shps2.py`, `shprof.py`, `shprof7.py`.

Ps et Pr y sont une **réimplémentation Python** de M14, et non l'instrument C++ de R3.

**Contrôle à la réception** (agent principal, 2026-12-19) : quatre citations relues et exactes.
- `gothic_rose_windows_implementation.md:441-443` : borne √2 − 1.
- `temple_grammar_language.md:413-419` : `ancre-dupliquee` en règle de multiplicité > 1.
- `cgarchi-cli/main.cpp:633` : `DeriveRose (params)` fixé sur `rose-roue/v2` (à la réception ; défaut de
  `--grammar` à la ligne 650 après R4-2).
- `gothic_rose.h:59` : `static_assert` de C1 (ligne 57 à la réception, avant R4-1 ; journal §1.18).

La ligne « Paris » du tableau 1 de SH (`table01_p11.png`) a été relue : dessin 1,12 / 1,42 ; pleines 1,79 / 1,74 ; vitrées 1,98 / 1,86.

---

## 0. Ce qui change le plan

Six constats modifient ce que le plan d'étude (`gothic_rose_windows_feasibility.md` §5.4) prévoyait pour R4.

1. **La rose ouest de Paris est déjà redessinée par Samper et Herrera (SH).**
   - Leur tableau 1 donne Ps et Pr pour Paris : dessin 1,12 / 1,42 ; pleines 1,79 / 1,74 ; vitrées 1,98 / 1,86 [V] `…\GothicRosaces\Sources\2016-…_planches\table01_p11.png`.
   - C'est bien la rose ouest : un œil, 12 compartiments intérieurs et 24 extérieurs [M], par profil de la fig. 6.
   - La réserve R3, qui demandait de mesurer une rose réelle redessinée de la même façon, se lève donc **sans redessin** : on confronte l'instrument C++ au bitmap de SH.
   - Prototype Python sur ce bitmap : Ps(pleines) = 1,777 contre 1,79, Ps(vitrées) = 1,973 contre 1,98 ; Pr = 1,730 et 1,858 contre 1,74 et 1,86 [M].
2. **C3 lit des profondeurs comme des largeurs en plan.**
   - Les cotes de VLD, 0,23 m (arcatures) et 0,18 m (colonnettes « y compris le renfort »), sont prises **perpendiculairement au mur**.
   - Sections mesurées sur la fig. 5 [M] : D = 0,226 m ; colonnette B = fût de 0,135 m, 0,175 m avec le renfort ; œil A = 0,34 m de profondeur.
   - En plan (fig. 4), une colonnette mesure 0,0125 à 0,0146 Ø, et non 0,019. Les profondeurs relèvent de R7.
3. **Le relevé dément C1 (r/R = 1/2), et la famille de construction de C1 ne peut pas l'atteindre.**
   - Lobes des têtes extérieures : r/W ≈ 0,34, de 0,30 à 0,37 sur 5 têtes de VLD fig. 4 [M]. Têtes intérieures : ≈ 0,30.
   - Or C1 n'existe que pour r/R > √2 − 1 ≈ 0,414 [V] `gothic_rose_windows_implementation.md:441-443`.
   - Rendre r/R paramétrable ne suffit donc pas : il faut une autre construction.
4. **L'arcature intérieure est une bande de largeur constante qui couple les deux zones.**
   - Largeur : 5,0 à 5,25 unités canoniques (≈ 0,0255 Ø) sur 22 échantillons [M] (`band.py`).
   - Le fond d'un compartiment extérieur est la courbe décalée de la tête intérieure, et non un arc.
   - Les deux compartiments extérieurs au-dessus d'un intérieur sont symétriques l'un de l'autre ; aucun ne l'est par rapport à son propre axe.
   - Le groupe de symétrie est donc **D₁₂, et non D₂₄**.
5. **La rose ouest n'a pas d'unité récursive** : aucune sous-lancette ni dans VLD fig. 4, ni dans SH fig. 6 [V, lecture des figures]. L'unité récursive que l'étude prévoyait pour R4 n'a pas de client (règle F-6).
6. **Écoinçons extérieurs : SH les montre ajourés, VLD ne permet pas de trancher.**
   - Chez SH, il y a du verre au-dessus de chaque chapiteau extérieur [M] (`shprof7.py`).
   - Le trait de VLD ne distingue pas un panneau aveugle d'un jour.

---

## 1. Relevé de la rose ouest de Paris

### 1.1 Sources trouvées

| Source | Ce qu'elle fixe | Forme exploitable |
|---|---|---|
| VLD, texte p. 45-49 [V] (`1866-…article Rose.md`, l. 41-59) | Vide de 9,60 m ; 24 parties (zone extérieure) et 12 (zone intérieure) ; colonnettes « base vers le centre » ; arcature extérieure sur les chapiteaux ; seconde arcature entre les zones ; œil renforcé ; épaisseurs 0,23 et 0,18 ; colonnette intérieure de 0,14 ; 71,56 m² ; 0,146 m³/m² | Texte |
| VLD fig. 4 [V] (636 × 774 px, un quart de rose, échelle de 3 m) | Géométrie en plan d'un quadrant | Raster d'environ 600 px. Échelle mesurée : 118,8 px/m. Rayon du vide relu à 569,5 px contre 570,2 attendus pour 4,80 m, soit **0,1 %** d'écart [M] |
| VLD fig. 5 [V] (344 × 1042 px, échelle de 0,50 m) | Sections A à E, perpendiculaires au plan | Raster ; 592 px/m [M] |
| SH fig. 5, 6 et 7, « Paris » [V] | Redessin moderne : lignes, parties pleines, parties vitrées. Le pourtour maçonné est inclus : le vide est à 0,884 du rayon dessiné [M] | Raster d'environ 690 px (planche). **PDF local non examiné** : s'il est vectoriel, la précision gagne un ordre de grandeur (QR4-9) |
| SH tableau 1 [V] | Ps et Pr de Paris pour les trois dessins | Données |
| CBB, CBBT | Ne cotent pas Paris ouest | — |

Aucun relevé coté (photogrammétrie, cotes) n'a été trouvé sous `C:\home\doc\papers\Architecture\`. La recherche s'est limitée à `Gothic\GothicRosaces` : c'est un minorant.

### 1.2 Mesures

**Unités canoniques** : R = 100 correspond au vide de 9,60 m ; 1 unité vaut 0,048 m, soit 0,005 Ø. Sur VLD fig. 4, 1 px vaut 0,18 unité, et un trait fait 1 à 2 px.

| Grandeur | VLD fig. 4 [M] | SH fig. 6 [M] | Écart | Valeur proposée | Remarque |
|---|---|---|---|---|---|
| Zones et phases | Intérieure : 12 compartiments sur 0, 30, 60 et 90° (vide sur l'axe), colonnettes à 15 + 30k. Extérieure : 24, colonnettes à 15k (rayon sur l'axe) | 12 et 24, même calage | — | φ₀ intérieur = 90 ; φ₀ extérieur = 97,5 | `prof.py` à 0,5, 30 et 89,5° |
| Rayon du verre de l'œil | 15,35 | 16,0 | 0,65 | 15,7 (0,078 Ø) | **C4 (0,1 Ø) est 27 % trop grand.** 0,1 Ø correspond au bord **extérieur** de l'anneau d'œil |
| Bord extérieur de l'anneau d'œil | 20,7 | 20,1 | 0,6 | 20,4 | Anneau de 4,1 à 5,3 |
| Redents de l'œil | Fleurons à r ≈ 11 à 13 [H] | 12 redents [M, vu] | — | Reporté (dette) | Un œil lisse reste une restitution approchée |
| Largeur en plan d'une colonnette | 2,4 à 2,7 | — | — | 2,7 (0,0135 Ø) | Le texte donne 0,14 m, soit 2,9 ; la figure donne 10 à 15 % de moins, à cause des bords de trait |
| Clé de tête intérieure | 52,5 | 53,5 | 1,0 | 53 | — |
| Largeur de l'arcature intérieure, normale à la tête | 5,0 à 5,25 | ≈ 5,9, sur l'axe d'un compartiment extérieur | 0,7 | 5,1 (0,0255 Ø) | **Constante** sur 22 échantillons |
| Fond d'un compartiment extérieur | Courbe de 52,3 à 56,2 sur 6 unités de large | 50,7 à 56,6 (bande) | ≈ 2,5 | Courbe décalée (QR4-4) | **Ce n'est pas un arc** |
| Clé de tête extérieure | 95,8 à 96,9 (5 têtes) | 96,0 à 96,3 | 0,3 | 96 (0,48 Ø) | — |
| Anneau extérieur, à la clé | De 96 à 100, soit 4 | ≈ 3 | 1 | 4 (0,02 Ø) | — |
| Têtes extérieures | W (demi-largeur au flanc) de 9,05 à 9,57 ; r de 2,7 à 3,5 ; **r/W de 0,30 à 0,37**, médiane 0,34 ; flèche (clé moins centres latéraux) ≈ 7,2 ; lobes latéraux presque tangents aux flancs | Trilobées | — | QR4-2 | Résidus de Kåsa : 0,1 à 0,5 |
| Têtes intérieures | W = 9,1 ; lobes latéraux r ≈ 2,7, r/W ≈ 0,30 ; lobe central surhaussé, avec un col | Trilobées | — | QR4-2 | — |
| Armature de fer | Cercles à r ≈ 35 et 71 ; quadrilobe en trait fin dans le compartiment de 0 à 15° | Mêmes cercles | — | **Hors pierre** (convention) | Quadrilobe = fer [H] |

**Incertitude** : ±1 unité (0,5 % Ø) en général, jusqu'à 2,5 sur le fond extérieur. Un écart de 0,13 sur r/W = 0,5, pour une dispersion de ±0,04 [E], ne s'explique pas par la précision du relevé.

**Sections de la fig. 5** [M], mesurées puis comparées au texte de VLD :
- D, l'arcature : 0,226 m ;
- B, la colonnette : 0,135 m pour le fût, 0,175 m avec le renfort ;
- A, l'œil : 0,34 m.

Le texte donne 0,23, 0,14 et 0,18 m : les mesures **concordent**. Ce sont des profondeurs, qui reviennent à R7.

### 1.3 Ce que les sources fixent, et ce qui reste une convention

**Fixé par les sources** :
- le diamètre, Ø 9,60 ;
- 12 et 24 compartiments, avec leurs phases ;
- l'alignement des colonnettes intérieures sur des colonnettes extérieures ;
- des têtes trilobées, avec r/W ≈ 0,34 ;
- une arcature de largeur constante, qui couple les zones ;
- les rapports œil, anneau et clés, à ±1 unité près ;
- les profondeurs de la fig. 5 ;
- Ps et Pr de SH.

**Reste une convention, à porter au registre** :
- **La construction exacte des lobes.** Les valeurs moyennes mesurées sont incompatibles avec trois lobes égaux, tangents aux piédroits et sécants : la distance entre centres (6,9 à 7,2) dépasse 2r (6,4 à 6,9).
- **Le seuil de chute à membre/2.** Il n'est pas déclenché à Paris (r ≈ 3,3 contre membre/2 ≈ 1,35), qui ne peut donc ni le confirmer ni le démentir.
- **Les écoinçons ajourés**, qui reposent sur une seule source.
- **Les redents de l'œil.**
- **L'exclusion de l'armature.**

### 1.4 Confrontation des points renvoyés à R4

| Point | Instrument | Référent | Résultat | Proposition |
|---|---|---|---|---|
| **Dt-155**, r/R = 1/2 | `heads2.py`, sur 5 têtes extérieures et 1 intérieure | VLD fig. 4 (échelle à 0,1 %) | r/W ≈ 0,34, entre 0,30 et 0,37 [M] | C1 **non confirmée** par Paris. Elle reste la tête `trilobee` de `rose-roue/v2`. Paris reçoit une tête nouvelle, C1-P (QR4-2). Dt-155 se ferme sur ce constat |
| **Dt-155**, seuil à membre/2 | Rayon du lobe comparé à la colonnette relevée | idem | 3,3 contre 1,35 : seuil non déclenché | Reste une convention. Critère R4-f |
| **C4**, œil = 0,1 Ø | Profils, deux sources | VLD fig. 4, SH fig. 6 | 0,077 à 0,080 Ø [M] | Dt-138 se ferme pour Paris (0,078 ± 0,003 Ø). Le défaut 0,1 de `rose-roue/v2` reste une convention typologique (QR4-3) |
| **Dt-146**, membre unique | Largeurs mesurées | idem | Anneau d'œil 4,1 à 5,3 ; arcature 5,1 ; colonnette 2,7 ; bord ≈ 4 [M] | **Confirmée** : il y a quatre largeurs distinctes |
| **C3** | Fig. 5 comparée au texte | VLD | 0,23 et 0,18 sont des profondeurs [M] | C3 est corrigée : les largeurs en plan viennent de la fig. 4, les profondeurs vont à R7 |
| **Dt-162 / R3**, bandes de rugosité | (1) Instrument C++ sur les bitmaps de SH pour Paris ; (2) préréglage rendu au cadrage de SH | SH tableau 1 | Prototype : −0,013 (pleines), −0,007 (vitrées) [M]. Le dessin au trait de SH est trop pâle : aucun pixel sous 128 [M] | Critères R4-h et R4-i (§4) |

Deux biais connus pèsent sur (2), mesurés par le prototype sur le bitmap de SH :
- **L'armature en trait fin** : la retirer par ouverture morphologique fait passer Ps(pleines) de 1,777 à **1,846**.
- **Le pourtour maçonné** : changer de cadrage déplace Ps d'environ 0,1 [M].

Comparer le préréglage à 1,79 sans émuler ce cadrage serait donc un critère **impossible par construction**.

### 1.5 Ce que l'utilisateur pourrait fournir

Sans ces sources, la fidélité reste bornée à environ 1 % Ø :
- **une source de meilleure résolution** : la planche originale du *Dictionnaire* (Gallica), ou les figures vectorielles du PDF de SH (QR4-9) ;
- **pour la construction des lobes** : un relevé coté ou une orthophoto rectifiée, avec deux têtes extérieures et deux intérieures, à 50 px ou plus par lobe.

---

## 2. Cartographie : ce que R4 exige au-delà du MVP

### 2.1 Existant réutilisable

| Brique | Référence | Emploi en R4 |
|---|---|---|
| Compartiment C2 et trois têtes | [V] `src/cgarchi/gothic_rose.h:123-153` | Zone intérieure ; zone extérieure en F0 |
| `RoseArc` (centre, rayon, plage) | [V] `gothic_rose.h:66-80` | Critères sur les cercles de construction |
| Cercle tessellé à multiple de n (RC-2) | [V] `gothic_rose.h:96-105` | Cadre au multiple de 24, œil au multiple de 12 |
| `rotated`, `posed` | [V] `gothic_rose.h:155-163` | Inchangés |
| Terminaux `cadre`, `oeil`, `compartiment`, `pose` (clé `niveau`), `pierre`, `extrusion` | [V] `src/cgarchi/shape_grammar_rose.cpp:125-339` | `oeil` et `pose` admettent déjà `niveau` (`:79-81`, `:152`, `:207`) |
| Nombre d'appels à `rose.oeil` non borné, écrit « pour R4 » | [V] `src/cgarchi/docs/rose_grammar_contract.md:182-183` | — |
| `RoseField.level`, « pour R7 » | [V] `src/cgarchi/shape_grammar_rose.h:70-76` | Étiquette de zone |
| `rose.pierre` : booléen unique, garde, issue nommée | [V] `shape_grammar_rose.cpp:212-229` | Inchangé |
| `DeriveRose (grammar, params)`, `FinishRoseDerivation` | [V] `shape_grammar_rose.h:119-152` | Dérive `rose-zones/v2` sans changement |
| `cgarchi-cli grammar` | [V] `cgarchi-cli/main.cpp:534-577` | Ajouter `rose-zones/v2` aux grammaires embarquées (`:541`) |
| `cgarchi-cli rose svg\|roughness` | [V] `cgarchi-cli/main.cpp:588-639` | **Fixé sur `rose-roue/v2`** (`:633` à la réception) : il faut `--grammar` et `--preset` |
| SVG, aires, rugosité | [V] `src/cgarchi/gothic_rose_drawings.h:18-60` | Indépendants du nombre de zones |
| `roughness::Bitmap`, `CountBoxes`, `Measure` | [V] `src/cgarchi/gothic_rose_roughness.h:44-86` | Un adaptateur image → `Bitmap` suffit pour R4-h |
| Lecture PNG dans cgimg (stb_image, `CGIMG_WITH_PNG`) | [V] `src/cgimg/image.h:9` | Adaptateur de R4-h, ou harnais hors dépôt |
| `ParameterizedGothicRose` | [V] `src/cgarchi/parameterized_gothic_rose.h:44-102` | Non touché en R4 (QR4-6) |
| `collectUnitVoids` | [V] `src/cgarchi/architecture_gothic.cpp:610-616`, appel `:1051` | Unité récursive différée (§3.3) |

### 2.2 Ce qui manque, besoin par besoin

| Besoin | Existe | Manque | Briques |
|---|---|---|---|
| **Zones concentriques à comptes différents** | Compartiment, pose, phase | (a) Le cadre doit être tessellé au PPCM des zones. (b) **Langage** : une règle `Zone(n, φ₀)` appelée deux fois ne peut pas lier son secteur : une liaison dans une règle de multiplicité > 1 donne `ancre-dupliquee` [V] `temple_grammar_language.md:413-419`, et un objet n'est ni un paramètre formel, ni un argument de symbole [V] `:241-247` | Une règle **par zone**, chacune liant son secteur une fois. Aucun amendement du langage |
| **Arcatures entre zones** | Rien : le fond C2 est un arc | Fond extérieur = décalé de la tête intérieure ; groupe D₁₂ ; paire de compartiments extérieurs | Décalage de tête (§3.2) ; **secteur composite** (objet à plusieurs anneaux, posé n_int fois) |
| **Largeurs distinctes** | `membre` unique (Dt-146) | Colonnette, anneau d'œil, arcature, bord | Paramètres de grammaire, sans géométrie nouvelle |
| **Têtes de Paris** | `trilobee` C1, figée par `static_assert` [V] `gothic_rose.h:53-60` | Construction **C1-P** (QR4-2) : lobes latéraux tangents aux flancs, lobe de tête à la clé, lobes voisins sécants de recouvrement κ < 1, r/W = ρ. Domaine : ρ > 1/(1 + 2κ) | Valeur `trilobee_piedroits`, clés `lobe` et `recouvrement` ; C1 inchangée |
| **Écoinçons ajourés** | `filletPaths` à pas fixe (Dt-133), inadapté | Vide = disque(R − bord) − décalages des têtes voisines ; 24 vides symétriques | Décalage de tête ; secteur `ecoincon` posé 24 fois ; rôle `Ecoincon` |
| **Unité récursive** | `collectUnitVoids`, anonyme | Aucun client dans la rose de référence | Différée (§3.3) |
| **Préréglage « restitution approchée »** | Aucun format | Fichier embarqué, étiquette et sources, chargeur, option `--preset` | `data/rose_preset_paris_ouest.params` (`nom = valeur`, commentaires `#`, `restitution = approchee`) ; chargeur dans la bibliothèque |
| **Confrontation de la rugosité** | Instrument R3 sur anneaux | Image → `Bitmap` ; cadrage de SH | Adaptateur ; fenêtre « cadrage SH » |

### 2.3 Charge

**Opération la plus fréquente** : la dérivation du préréglage, par `rose svg`, `rose roughness`, et plus tard `Regenerate`.
- **Structure retenue** : chaque secteur est construit **une fois** dans son repère local, puis posé n fois. Coût en O(n·m), avec un seul booléen.
- **Structure écartée** : un booléen par fond extérieur contre tous les champs intérieurs, soit O(n_int · n_ext). Elle est quadratique.

**Ordre de grandeur estimé [E]** :
- cadre : 120 sommets ; œil : 48 ; compartiment trilobé : 40 à 50 ; écoinçon : 20 à 30 ;
- total : **≈ 1 500 à 3 000 sommets** de calques ;
- temps : **3 à 10 ms** par dérivation, par extrapolation en V log V des 1,13 ms de RG4.

Réserve : le décalage et les écoinçons n'existent pas encore.

---

## 3. Pistes d'intégration

### 3.1 Grammaire

**P1 — nouvelle grammaire `rose-zones/v2`, sur la bibliothèque `rose` étendue (recommandée)**

- **Principe** :
  - `data/grammar_rose_zones.grammar`, embarquée ;
  - deux règles `ZoneInterieure` et `ZoneExterieure` ;
  - rayons en `let`, φ₀ calculé par la grammaire (RC-5) ;
  - `require` d'emboîtement, et `n_ext = 2 n_int`.
- **Contrat** :
  - nouveau rôle `Ecoincon` ;
  - `niveau` = zone (0 pour l'œil, 1 et 2 pour les zones, 3 pour les écoinçons) ;
  - `pierre` unique et accrochage unique (RC-3) si le décalage est analytique ;
  - `rose.secteur` à plusieurs anneaux ;
  - `rose.compartiment` reçoit `trilobee_piedroits`, `lobe` et `recouvrement` ;
  - en R4-4 : `rose.couple(si, tete) {…} -> se` et `rose.ecoincon(se) {…} -> e`.
- **`niveau` pour R7** : il marque la **zone** des champs. Les niveaux de membres se déduiront des champs adjacents [H].
- **Catalogue** : non touché (QR4-6).
- **CLI** :
  - `cgarchi-cli grammar rose-zones/v2` fonctionne dès l'embarquement ;
  - `cgarchi-cli rose` reçoit `--grammar` et `--preset` ;
  - le SVG et le JSON portent `restitution: approchee` et les sources.
- **Non-régression de `rose-roue/v2`** :
  - texte inchangé ;
  - 30 cas du dump identiques à 17 chiffres ;
  - suites vertes, avec la même liste de tests.
- **Trade-offs** :
  - pour : isolation, lisibilité, aucun amendement du langage ;
  - contre : la structure de zone est écrite deux fois, et il y a deux grammaires embarquées.

**P2 — extension de `rose-roue/v2`** (paramètre `zones` 1 ou 2, gardes) : **écartée**.
- Les `require` sont globaux et devraient s'écrire `zones == 1 or …`.
- On passe d'environ 8 à environ 16 paramètres, et le JSON change.
- Le texte embarqué change, ce qui touche indirectement `ParameterizedGothicRose`.
- Le couplage n'apporte aucun gain.

**P3 — terminal `rose.couronne(s) { compte, phase }`, la bibliothèque posant les n copies** : **différée**.
- L'angle sortirait de la grammaire, ce qui est contraire à RC-5, arrêtée.
- Déclencheur : une rose à trois zones ou plus.

### 3.2 Couplage des zones (fond extérieur et écoinçons)

| Variante | Principe | Contrat | Trade-offs |
|---|---|---|---|
| **F0** fond en arc (MVP) | Compartiment C2 extérieur, `rayon_interieur` ≈ 0,27 Ø | Inchangé | Coût nul ; écart au relevé jusqu'à 2,5 unités (1,2 % Ø) ; symétrie D₂₄ sur la zone extérieure ; pas d'écoinçons |
| **F1** décalage analytique (**recommandé pour la cible**) | Décalage d'une tête de largeur w : arcs concentriques (rayon + w) et droites décalées, intersections aux redents. La paire extérieure et l'écoinçon sont construits dans le repère de l'axe intérieur | RC-3 intact ; `RoseArc` conservé | Exact ; coût le plus élevé (intersections, cas dégénérés) |
| **F2** décalage par Clipper2 (`InflatePaths`) | Fond = C2 moins la dilatation de la tête intérieure | **Amende RC-3** (accrochage fin dans les champs) ; perte de `RoseArc` | Simple ; critères de flèche et de lobes perdus |
| **F3** parties pleines dans `rose.pierre` | Rôle « plein » soustrait des vides | Sémantique de `rose.pierre` changée | Risque de copeaux ; critères `double` perdus |

**Recommandation** : F0 en R4-3, puis F1 en R4-4.

### 3.3 Unité récursive (sans client dans la rose de référence)

| Variante | Trade-offs |
|---|---|
| **T1** terminal grossier, sur `collectUnitVoids` extrait | Touche `architecture_gothic.cpp` (fenêtre à l'octet près, Dt-130, Dt-131), qui a 17 paramètres ; le pas fixe contredit C5 (Dt-133) ; bornage silencieux (Dt-132) ; sortie sans `RoseArc`. Coût de 1,5 à 2,5 j [E] |
| **T2** symboles déroulés à profondeur 2 | Une règle par profondeur et par zone ; pose composite absente ; `ArchGeom` à base horizontale. Coût de 2 à 3,5 j [E] |
| **T0** différer (**recommandé**) | Règle F-6. Déclencheur : une rose de référence à sous-lancettes. Si elle vient, T1 est **réécrit dans `gothic_rose`** |

---

## 4. Critères d'acceptation falsifiables

**Notations** :
- P : le préréglage `paris-ouest` sur `rose-zones/v2` ;
- G : la grille n_int ∈ {8, 12, 16} × n_ext = 2 n_int × têtes {`plein_cintre`, `trilobee_piedroits`} ;
- Rot_k : rotation de 360°/k ;
- A_D = π·100².

Chaque critère doit être **vu rouge** sous une mutation nommée (patron `ROSE_MUT`).

| # | Critère | Point de mesure | Référent | Seuil | Possibilité |
|---|---|---|---|---|---|
| R4-a | Topologie | `pierre` (accrochée) | `ValidateContours` | Sans défaut ; 1 enveloppe ; trous = 1 + n_int + n_ext (F0, écoinçons aveugles), ou + n_ext de plus (écoinçons ajourés), exactement, sur P et G | Écoinçon de 3 à 5 unités, bien au-dessus de la grille de 1/128 [E]. **Exclu** : lobes tangents (κ ≥ 1), refusés au domaine |
| R4-b1 | Symétrie | `champs` (`double`), réunion U | U | aire(Xor(U, Rot_{n_int}(U))) < 1e-6 A_D, et idem avec le miroir vertical | **Exclu** : Rot_{n_ext}, impossible sous F1 (D₁₂) |
| R4-b2 | Symétrie de la pierre | `pierre` | L × 1/128 | ≤ L/128 pour Rot_{n_int} | idem |
| R4-c | Calage des zones | `champs` | Points à mi-zone | (mi-intérieure, 90°) dans exactement un champ de niveau 1 ; (mi-intérieure, 105°) dans aucun ; (mi-extérieure, 97,5°) dans un champ de niveau 2 ; (mi-extérieure, 90° et 105°) dans aucun | Mutation : φ₀ extérieur mis à 90 |
| R4-d | Têtes C1-P | `RoseArc` | Cercles de construction | Lobes sur leur cercle < 1e-9 Ø ; tangence au flanc \|d − r\| < 1e-9 Ø ; lobe de tête à la clé < 1e-12 Ø ; d/2r = κ à 1e-12 | Hors domaine : refus nommé, testé |
| R4-e | Largeurs | `champs` | Paramètres | Membre entre champs voisins ; anneau d'œil = `r_int − oeil` ; bord à la clé = `bord` ; sous F1, arcature normale = `arcature` ; tout à 1e-12 Ø | Patron du test m1 de RG1 |
| R4-f | Chute de tête | Rapport | — | P : aucun `FeatureDropped`, garde nommée ; témoin hors domaine : refus ou chute nommés | 3,3 contre 1,35 |
| R4-g | Concordance au relevé (**prédiction**) | `champs` | §1.2 | Lobe dérivé de 3,3 ± 0,4 ; clés à ±1 ; sous F1, fond dans 52,3 à 56,2 ± 1 | On ne mesure que ce qui est **dérivé** |
| R4-h | Instrument contre SH | Bitmaps « Paris » de SH : seuil 128, recadrage, 1024 px, plus proche voisin, puis `roughness::Measure` (C++) | SH tableau 1 | \|Ps − 1,79\| ≤ 0,02 (pleines) ; \|Ps − 1,98\| ≤ 0,02 (vitrées) ; Pr à ±0,02 de 1,74 et 1,86 | Prototype : 0,013 et 0,007 ; rééchantillonnage ≤ 0,002 [M] ; arrondi du tableau ±0,005. **Exclu** : le dessin au trait, inexploitable |
| R4-i | Rugosité du préréglage | `pierre` et `verre` de P, **cadrage de SH émulé** | Ps(pleines) de SH sans armature, 1,846 [M, prototype] | **Publiée**, prédiction dans [1,79 ; 1,91] [E] ; écart noté, **jamais corrigé par réglage** | Comparer à 1,79 tel quel serait impossible (armature +0,07, cadrage ≈ 0,1) |
| R4-j | Coût | `sommets.calques`, banc | — | Prédiction de 1 500 à 3 000 sommets ; moins de 50 ms (prédiction 3 à 10 ms) | — |
| R4-k | Non-régression | Dump à 17 chiffres, suites | État avant R4 | 30 cas sur 30 identiques ; `git diff --stat` = 0 sur `grammar_rose_wheel.grammar`, `shape_grammar_core*` et `parameterized_gothic_rose*` ; listes de tests inchangées | — |
| R4-l | CLI | `cgarchi-cli rose svg --grammar rose-zones/v2 --preset paris-ouest` | R4-a | Sous-chemins = trous + 1 ; « restitution approchée » dans le titre et le JSON ; code 0 ; préréglage inconnu → code 2 | Dt-164 : script dans `cgarchi-cli/tests/` |

Trois critères seraient impossibles par construction s'ils étaient écrits naïvement :
- la symétrie D₂₄ ;
- la comparaison de Ps à 1,79 sans émuler le cadrage ;
- la concordance des rayons d'entrée, qui serait une tautologie.

Ils sont exclus ou reformulés **nommément**.

---

## 5. Plan incrémental

Règles communes :
- chaque lot passe par `developer`, puis `/code-review` ;
- le journal, le registre et la dette sont tenus dans `gothic_rose_windows_implementation.md` ;
- R4-k est contrôlé à chaque lot.

| Lot | Contenu | Critères | Effort [E] |
|---|---|---|---|
| **R4-0** Contrat et relevé | Réponses à QR4-1 à QR4-9 ; contrat de `rose-zones/v2` ; registre : C1-P, C3 corrigée, C4 pour Paris, quatre largeurs, armature exclue, cadrage de SH ; relevé consolidé ; esquisse chargée par le **chargeur réel** avec une bibliothèque factice ; harnais R4-h hors dépôt | Esquisse dérivée à la main par une revue ; R4-h mesuré au harnais C++ | 0,5-0,75 j |
| **R4-1** Géométrie | Tête C1-P ; secteur à plusieurs anneaux ; cadre au PPCM ; validations | R4-d, R4-e (F0) ; `trilobee` inchangée | 1-1,5 j |
| **R4-2** Grammaire | `rose-zones/v2` embarquée ; extensions de la bibliothèque ; `cgarchi-cli grammar` et `rose --grammar` | R4-a (écoinçons aveugles), R4-b, R4-c, R4-j, R4-k, R4-l | 0,75-1,25 j |
| **R4-3** Préréglage et confrontation | `paris-ouest` (F0), chargeur, `--preset` ; adaptateur image → `Bitmap` ; cadrage de SH ; Dt-155, C4 et Dt-146 fermées ou requalifiées | R4-f, R4-g, R4-h, R4-i, R4-l | 0,75-1 j |
| **R4-4** Couplage et écoinçons (QR4-4) | Décalage F1 ; paire extérieure (D₁₂) ; écoinçons ajourés ; préréglage mis à jour | R4-a, R4-b (Rot_{n_int}), R4-e (arcature), R4-g (fond), R4-i republié | 1-2 j |
| R4-5 (différé) | Unité récursive (T1 réécrit) | Sur déclencheur | 1,5-2,5 j |

**Effort total [E]** :
- de R4-0 à R4-3 : **3 à 4,5 j-dev** ;
- avec R4-4 : **4 à 6,5 j-dev**, marge ±50 % (analogie avec RG1 à RG4) ;
- en calendaire : environ 2,5 à 3 jours [E, confiance faible]. C'est un minorant (RR4-3).

```mermaid
flowchart LR
    R40[R4-0 contrat, releve, conventions] --> R41[R4-1 geometrie C1-P, secteur multi-anneaux]
    R41 --> R42[R4-2 rose-zones/v2, CLI]
    R42 --> R43[R4-3 prereglage F0, confrontation SH]
    R43 --> R44[R4-4 decalage F1, D12, ecoincons ajoures]
    R44 -.declencheur.-> R45[R4-5 unite recursive]
```

### Journal de prédictions (à reporter au §2 de `gothic_rose_windows_implementation.md`)

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| Étude R4 | Paris ouest est à redessiner pour lever R3 | SH tableau 1 et fig. 6 | Redessin existant, Ps et Pr publiés [V] | — | 6 : excès de pessimisme |
| Étude R4 | C3 : 0,18 et 0,23 sont des largeurs en plan | Fig. 5 | Ce sont des profondeurs, 0,175 et 0,226 m [M] | ≈ +30 à 50 % | 1 : source non vérifiée |
| Étude R4 | Dt-155 se lève en rendant r/R paramétrable | Ajustement de cercles | r/W ≈ 0,34, hors de la famille C1 (> 0,414) [M] | 0,16 | 1 : famille de construction non bornée |
| Étude R4 | R4 exige l'unité récursive | Fig. 4 et 6 | Absente [V] | — | 1 |
| Étude R4 | Fond extérieur en arc ; D₂₄ | `bottom.py`, `band.py` | Décalé de largeur constante 5,1 ; D₁₂ [M] | jusqu'à 2,5 unités | 1 |
| Étude R4 | C4 = 0,1 Ø | Deux relevés | 0,077 à 0,080 Ø [M] | −22 à −27 % | — (convention au registre) |
| Étude R4 | L'instrument R3 reproduit SH sur Paris | Prototype Python | −0,013 et −0,007 [M] | dans ±0,02 | — |
| R4-2 | 1 500 à 3 000 sommets ; 3 à 10 ms | `sommets.calques`, banc | — | — | — |
| R4-3 | Ps(pleines, cadrage de SH) dans [1,79 ; 1,91] | R4-i | — | — | — |
| R4 | 3 à 4,5 j-dev (6,5 avec R4-4) | Journal | — | — | — |

**Règle de méthode proposée** : *toute valeur tirée d'une source est relue dans la source, figure comprise, avec sa dimension (plan ou profondeur) et le domaine de la construction qui la consomme, avant d'entrer au registre.*

### Bilan de R4 (état à la fin de R4-4, 2026-12-19)

| # | État | Mesure | Où |
|---|---|---|---|
| R4-a | **vert**, après correction | P (F1) : 61 trous, 1 enveloppe ; G en F0 et en F1 (écoinçons ajourés et aveugles) ; 405 cas balayés sans pierre invalide (comptes figés : 351 admis, 54 refusés) ; hors du balayage, la revue a trouvé une violation d'accès (V sur le cercle à `kOffsetTolerance` près), corrigée en chute nommée et testée | journal §1.19, §1.25, §1.26 |
| R4-b1 | **vert**, après correction | Xor = 0 pour Rot_{n_int} et le miroir (F0 et F1) ; Rot_{n_ext} : la mesure de R4-4 portait sur U et ne pouvait pas échouer ; sur les seuls champs de niveau 2, 433 sous F1 (échec exigé), 0 sous F0 (témoin), mutation N1 rouge | §1.19, §1.25, §1.26 |
| R4-b2 | **vert** | ≤ 0,319 L/128 (rotation), 0 (miroir) sous F1 | §1.19, §1.25 |
| R4-c | **vert en F0** | points de mi-zone ; non reformulé sous F1 (Dt-199) | §1.19 |
| R4-d | **vert** | lobes, tangence, clé, κ | §1.17, §1.18 |
| R4-e | **vert** | membre, anneau d'œil, bord (R4-3) ; arcature normale à 8e-15 sur 416 sommets (R4-4) | §1.22, §1.25 |
| R4-f | **vert** | P sans chute ; témoins de chute et de refus nommés | §1.22, §1.25 |
| R4-g | **prédiction publiée, en partie dehors** | lobe 3,608 et clés dedans ; fond F1 53,448 à 58,012 : haut hors de 56,2 + 1 de 0,81 (Dt-194) | §1.22, §1.25 |
| R4-h | **vert** (hors CI, Dt-188) | pleines 1,7772 / 1,7296 ; vitrées 1,9759 / 1,8577 | §1.22 |
| R4-i | **publié** | F1 : pierre 1,9262, verre 1,9330, dans la prédiction de R4-4 ; au-dessus de [1,79 ; 1,91] (Dt-186, pourtour VLD) | §1.23, §1.25 |
| R4-j | **vert** | 2 160 sommets ; 4,14 ms (F1) | §1.25 |
| R4-k | **vert** | dump identique, sha256 et core inchangés, empreinte SVG, listes : ajouts et un renommage dû au retrait de RF-19 | §1.25 |
| R4-l | **vert** | 23 contrôles sur 23 (contrôle 21 ajouté en revue : écoinçons joints sur le cercle) | §1.25, §1.26 |

Non mesuré : GCC / `ci-linux` (Dt-149). R4-5 (unité récursive) reste différé.

Après D-27 option (b) (2026-12-20, journal §1.27) : défauts de `rose-zones/v2` en F1, sha256 de
`grammar_rose_zones.grammar` `ebe3d337…` ; R4-a, R4-b1, R4-b2, R4-c, R4-j en F0 demandé
explicitement, verts ; R4-k vert (dump, sha256 de la roue et de `parameterized_gothic_rose*`, core,
empreinte SVG, listes de tests inchangées) ; R4-l : **24** contrôles sur 24 ; R4-h vert.

### Réserves

| # | Réserve | Biais | Levée |
|---|---|---|---|
| RR4-1 | Relevé sur des rasters d'environ 600 px | ±1 unité, jusqu'à 2,5 sur le fond | Source vectorielle ou plus fine (QR4-9) |
| RR4-2 | Ps et Pr mesurés par le prototype Python | ±0,005 [E] | Harnais C++ de R4-0 |
| RR4-3 | Effort : C1-P et F1 nouveaux | **minorant** | Réestimer à la fin de R4-1 |
| RR4-4 | Quadrilobe fin et cercles à r = 35 et 71 lus comme armature de fer | Trous sous-comptés si c'est de la pierre | Photo ou décision (QR4-1) |
| RR4-5 | FMA sous `ci-linux` (Dt-149) | Tests au bit près exposés | Tolérances ; dump sous MSVC seulement |

---

## 6. Questions bloquantes

| # | Question | Défaut recommandé | Bloque |
|---|---|---|---|
| QR4-1 | Écoinçons extérieurs ajourés ou aveugles ? Armature exclue de la pierre ? | **Ajourés** (seule source qui tranche) ; armature exclue | R4-0, R4-4 |
| QR4-2 | Tête de Paris : C1-P, en gardant C1 pour `rose-roue/v2` ? | Oui ; ρ = 0,35 (relevé), κ = 0,95 (sans source) ; hors domaine, refus nommé. Dt-155 close : « C1 non confirmée par Paris ouest » | R4-1 |
| QR4-3 | C4 : garder 0,1 comme défaut de `rose-roue/v2` ? | Oui ; P prend 0,078 ; Dt-138 close pour Paris ; redents de l'œil en dette | R4-3 |
| QR4-4 | Inclure R4-4 (décalage F1, D₁₂, écoinçons) dans R4 ? | **Oui**, après R4-3 (F0), qui sert de point d'acceptation intermédiaire | R4-4 |
| QR4-5 | Quatre largeurs, et C3 corrigée ? | Oui ; dans P : 0,0135, 0,024, 0,0255 et 0,02 Ø | R4-0 |
| QR4-6 | Catalogue en R4 ? | **Non** : CLI et grammaire seulement ; entrée de catalogue (31 → 32) dans un lot dédié ou en R6 | R4-2 |
| QR4-7 | R4-h bloquant, R4-i publié non bloquant ? Bitmaps de SH lus hors dépôt, test sauté sans eux ? | Oui aux trois | R4-3 |
| QR4-8 | Identifiants, fichiers, contrainte n_ext = 2 n_int ? | `rose-zones/v2`, `data/grammar_rose_zones.grammar`, `data/rose_preset_paris_ouest.params` ; `require n_ext == 2 * n_int` | R4-2 |
| QR4-9 | Extraire les figures du PDF de SH à haute résolution ? | Tenter en R4-0 (skill `pdf-extraction`) ; sinon RR4-1 reste ouverte | R4-0 (non bloquant pour R4-1) |

L'unité récursive est différée (T0) : elle n'est pas posée en question, puisque la rose de référence n'en a pas.

### 6.1 Question de R4-4, tranchée par l'utilisateur le 2026-12-19

Posée en revue de R4-3 comme une question ; aucun paramètre du préréglage n'a été changé (R4-i ne se
règle pas vers la cible). **Réponse : option (a), le pourtour suit VLD** ; C15 est définitive, Dt-192
close ; l'écart de R4-i reste publié avec sa cause mesurée, sans réglage (journal §1.24).

| # | Question | Mesures **[M]** | En attendant | Bloque |
|---|---|---|---|---|
| QR4-10 | **Pourtour selon VLD (pierre pleine) ou selon SH (filet + bande vitrée) ?** | VLD fig. 4 : pierre pleine de 96 à 100 (`bord` = 0,02). SH fig. 6 : à la clé (7,5°), pierre 96,0-97,0, blanc 97,0-98,9, maçonnerie dès 98,9 ; à 0°, blanc 95,2-100,1. SH fig. 7 : verre 96,9-99,0 à la clé, 95,2-100,0 à 0° et 15°. Rugosité : bande vitrée 97-99,5 creusée dans l'émulation du préréglage, Ps(pierre) 1,9446 → 1,8779 (prédiction [1,79 ; 1,91]) ; 96-100 : 1,9105 ; côté SH, bande 96-100 remplie sur le bitmap sans armature, 1,846 → 1,864 (95-100 : 1,870) ; rapport 0,884 sans effet (0,874 : 1,9446 ; 0,894 : 1,9447) | **Tranchée (a) le 2026-12-19 : VLD** (registre C15, définitive ; Dt-192 close) | R4-4 (R4-i republié) |

---

## 7. Ce qui n'a pas été examiné

- **Aucune exécution du code du dépôt** : les chiffres viennent des scripts Python lancés sur les planches.
- **PDF de SH, CBB et CBBT** : non ouverts. On ne sait pas si leurs figures sont vectorielles.
- **VLD, fig. 1 à 3 et 6 à 15** : non relues. La fig. 2 (phases) n'a pas été recoupée.
- **Lobes** : un seul modèle, C1-P, a été confronté, sur des moyennes. Aucun ajustement global n'a été fait.
- **Code** : `shape_grammar_rose.cpp` lu par extraits ; `gothic_rose.cpp` non relu ; `collectUnitVoids` lu par sa signature seulement.
- **Lecture PNG de cgimg** : sa disponibilité dans les configurations de la CI n'est pas vérifiée.
- **Maker, MCP, sinaia** : non relus.
- **Décalage analytique** : son coût réel n'a pas été prototypé.
- **GCC / `ci-linux`** : non mesuré (Dt-149).

## 8. Trace des pistes

| Piste | Statut | Raison |
|---|---|---|
| **P1 `rose-zones/v2`** | **recommandée** | Isolation de la roue ; aucun amendement du langage |
| P2 extension de `rose-roue/v2` | écartée | Couplage sans gain ; texte embarqué modifié |
| P3 terminal `rose.couronne` | différée | Contraire à RC-5 ; déclencheur : trois zones ou plus |
| F0 puis **F1** | **recommandée** (étapes) | F0 sert d'acceptation intermédiaire ; F1 est exact et préserve RC-3 |
| F2 Clipper2 | écartée | Amende RC-3 ; `RoseArc` perdu |
| F3 parties pleines | écartée | Sémantique de `rose.pierre` changée ; risque de copeaux |
| **T0** unité récursive différée | **recommandée** | Pas de client (F-6) |
| T1 / T2 | différées | Sur déclencheur |
