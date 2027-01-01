# Églises régionales : plan, conventions et journal

Sources : `C:\home\doc\papers\Architecture\Roman\README.md` (**R**) et `…\Gothic\README.md` (**G**), lus le 2027-01-01, cités par ligne ; audits roman (écarts E1 à E11) et gothique (D1 à D7) du même jour.
Statuts des sources : [T] texte, [F] mesuré sur figure, [D] déduit. Statuts de ce plan : **[V]** lu dans le dépôt ou la source, **[M]** mesuré par `cgarchi-cli` sur une copie, **[H]** supposé.
Base du dépôt : `8d94e42`. Lignes des grammaires : à cette base.

**État** : plan à valider, rien d'implémenté. R1 et R2 sont assez détaillés pour commencer ; les lots suivants sont cadrés seulement.

## 1. Décisions

| Question | Décision | Écarté, et pourquoi |
|---|---|---|
| 1. Une région par église | Chaque grammaire a **une région de référence** ; ses défauts et ses détails actifs n'empruntent qu'à elle ou à une règle dite générale par la source. Une autre région est un **modèle** nommé (jeu de réglages) | Réglage `region` dans la grammaire : il changerait les défauts des autres réglages, ce que le langage ne sait pas faire |
| 2. Grammaire ou modèle | **Même coupe → modèle ; coupe nouvelle → grammaire neuve.** La coupe : nombre de vaisseaux, système de voûte, contrebutement, présence d'un transept, d'une tribune ou d'une coupole. Un détail absent (colonne, flèche, corniche) est une option de la grammaire | Une grammaire par région : environ 1 300 lignes à chaque fois, dont beaucoup de copies |
| 3. Partage de règles | Le langage n'a pas d'inclusion [V]. **Statu quo, plus un test d'identité** des règles copiées (R1d). Fragments concaténés à la construction à l'ouverture de la **cinquième** grammaire romane, pas avant | Fragments tout de suite : `embed_file.cmake` s'y prête, mais les numéros de ligne des erreurs et la lecture d'un fichier seul par la CLI sont perdus. Inclusion dans le langage : spécification, analyseur et positions d'erreur à revoir |
| 4. Région visible | Titre et texte de chaque page, note de forme (`ShapeNotes`), et accueil du maker **groupé par style, chaque carte portant sa région**. Dans la page, liste « Modèle » d'édifices, sur le mécanisme existant de `gothic_church.js` | Renommer les formes ou leurs identifiants : casserait liens et scènes enregistrées |
| 5. Modèles | Tables JavaScript, une par page, fonctions communes dans un module. Contrôle par script Node contre le module, comme pour le gothique | Table C++ partagée avec la CLI : pas de besoin démontré (Rs-7) |
| 6. Anciennes valeurs | Toute option neuve a une valeur qui rend l'ancien modèle **à l'octet près** : preuve de non-régression | Remplacer les anciennes règles : plus rien à comparer |

Duplication mesurée [M] (règles et `let` au texte identique) : rurale et basilique 172 `let` et 40 règles, environ 283 lignes ; rurale et voûtée 157 et 24, environ 137 lignes ; basilique et voûtée 123 et 14, environ 65 lignes ; avec le gothique, 1 règle au plus. Une grammaire provençale sans décor intérieur en recopierait de l'ordre de 100 à 150 lignes [H].

## 2. Région des églises existantes

| Église | Région de référence | Preuve | Emprunts à une autre école |
|---|---|---|---|
| Rurale | **Beauvaisis, Île-de-France** | salle unique, charpente apparente, sanctuaire seul voûté (R 319-320 [T]) ; clocher-mur à Rue-Saint-Pierre, Oise (R 3301 [T]) ; portail à linteau (R 3772-3782) | corniche aux cotes de **Vézelay** (RM-36) ; baies de cloches au rapport de **Spire** (RM-4a) ; tour sous pavillon plat de tuile, type du **Lyonnais** (R 3321) alors que le centre de Paris couvre de pierre (R 3317) |
| Basilique | **Beauvaisis** | modèle déclaré, la Basse-Œuvre (RB-1, R 318, 1924-1929) | aucun ; mais mur de nef trop bas pour son propre modèle (E1) |
| Voûtée | **Poitou** | demi-berceaux montant à la nef, toit unique, Vieux-Parthenay | arcature au pas de **Tuscania**, Latium ; baies de cloches de **Spire** ; corniche de **Vézelay** |
| Gothique | **Île-de-France, Picardie**, le « type de base » (G 3374-3389) | élévation à trois étages, arcs-boutants ; piles cantonnées de Chartres, Reims, Amiens | arcs-boutants d'**Eu** (Normandie) et de **Langres** (Champagne) ; sans conséquence de forme, à signaler dans la page |

### Écarts des audits : tranchés par région

| Écart | Décision | Motif |
|---|---|---|
| E1, mur de nef de la basilique | **adopter** | la Basse-Œuvre elle-même : environ 16,5 m et 6 m, rapport 2,7 (R 1928 [F]) ; les rapports allemands et toscans n'y sont pour rien |
| E2, colonne engagée d'un tiers | **rejeter** | « au moins d'un tiers » (R 3616 [T]) : la moitié convient ; le tiers juste est un fait de Vézelay |
| E3, colonne de 0,33 à 0,40 m | **adopter** : 0,40 | donné comme général (R 3617 [T]) |
| E4, fermes à 2,50 m | **rejeter** par défaut | Messine et Tuscania ; contre-exemple de 5,25 m au Mans (R 3895) |
| E5, marches du sanctuaire | **adopter**, 2 marches | général (R 300) ; 2 ou 3 au plus dans une paroisse (R 4568 [T]) |
| E6, linteau et tympan de la basilique | **option, à `non`** | attesté en Beauvaisis, mais les portes des Xe et XIe s. y sont nues (RB-30) |
| E6, appliqué à la voûtée | **interdit** | Poitou : ni linteau ni tympan (R 3780 [T]) |
| E7, voûte de 0,20 à 0,25 m | **rejeter** | porche de Vézelay (R 209 [F]) ; garder 0,30, au registre |
| E8, contreforts d'angle en équerre | **adopter** à la rurale | Allonne est dans l'Oise (R 3728 [T]) |
| E9, modillons au pas de 0,50 m | **rejeter** ; corriger la **hauteur et la saillie** | blocs de 0,49 à 0,65 m de long et saillie faible en Île-de-France et en Poitou (R 4372 [T]) : le pas de 0,60 est le bon, les autres cotes sont bourguignonnes |
| E10, fenêtres basses courtes, hautes longues | **adopter** à la basilique | « habituellement » (R 581 [T]) |
| E11, deux corbeaux sous le linteau | **adopter** à la rurale | général (R 1704, 4395 [T]) |
| Pente de 0,4 | **garder** | choix de l'utilisateur (RM-2, RB-10) ; pentes faibles jusque vers 1150, Nord compris (R 3446 [T]) |

## 3. Enrichissements par église

| Église | Détail | Source | Par défaut |
|---|---|---|---|
| Rurale | sanctuaire **carré** voûté en berceau | « carrés généralement » R 320 [T] ; R 2771 | **oui** ; `rond` reste |
| | flèche de pierre à quatre pans | R 3317 [T] ; pente R 3355 [D] | oui si `clocher=tour` ; choix `batiere` (R 3278 [T]) et `pavillon` |
| | corniche beauvaisine à petite arcature | Francastel, R 4381 [F] | oui ; `modillons` reste |
| | portail à pignon | Villers-Saint-Paul, R 3749 [F] | non : début du XIIe s., plus tard que la nef |
| | contreforts d'angle, marches, corbeaux de linteau | § 2 | oui |
| Basilique | nef haute, fenêtres par étage, 2 marches | § 2 | oui |
| | linteau et tympan | § 2 | non |
| Voûtée | façade poitevine (existe déjà) | R 3780, 5180 | **oui** |
| | corniche à arceaux sur têtes | Notre-Dame-la-Grande, R 4758 [T, F], sans cotes | non : cotes de convention, tête épannelée |
| | cône et pinacles | centre de Périgueux, qui comprend le Poitou (R 3312) | inchangé |
| Gothique | D1 à D7 (lot en cours chez le développeur) ; façade à pignon en R3 | audit | oui |

Écartés ici : billettes sur plusieurs rangs, bâtons rompus appuyés, corbeaux à copeaux à la rurale (Poitou, Normandie, Auvergne).

## 4. Régions : verdicts

| Région | Forme | Verdict | Ce qui manque |
|---|---|---|---|
| Beauvaisis, Île-de-France | deux grammaires existantes | **R1** | – |
| Poitou | voûtée ; modèle Notre-Dame-la-Grande | **R1** | sculpture, tourelles d'angle |
| Languedoc | modèle Carcassonne de la voûtée | **R1** | clef du bas-côté infidèle |
| **Provence**, nef unique | grammaire neuve | **R2** : la mieux cotée, sept coupes et une façade (R 4888-4955, 5053-5086) | abside à pans, sources en désaccord |
| Toscane | modèle Santi Apostoli de la basilique | **R1** en volume ; fidèle après R4 | colonnes |
| Allemagne charpentée | modèle Paulinzella de la basilique | **R4** | colonnes à chapiteau cubique, plafond, pente d'appentis, transept pour le chevet |
| Cistercienne | grammaire neuve | après **transept** (R6) | façade extérieure : seul l'intérieur d'Eberbach est coté |
| Auvergne | grammaire neuve | après transept, **tribune** et coupole | massif barlong, déambulatoire |
| Normandie | grammaire neuve | après transept et tribune | façade cotée ; Cerisy et Caen donnent la coupe |
| Bourgogne clunisienne | grammaire neuve | après transept ; fenêtres hautes sous berceau | façade cotée |
| Périgord, Angoumois | grammaire neuve | après **coupole sur pendentifs** ; une file de coupoles se passe de transept | façade cotée |
| Rhin | grammaire neuve | après transept ; voûte d'arêtes bombée, travée double | façade cotée |
| Lombardie | – | **insuffisant** pour l'extérieur ; demande ogives et tribune | façade, travée entière |
| Gothique, Soissonnais | modèle, puis façade de Braisne | **R3** | seconde batterie d'arcs |
| Gothique, petite église | grammaire neuve (Pont-sur-Yonne, G 3732-3766) | **R5** | – |
| Gothique, Champagne | modèle de Reims (G 3190-3229) | après R3 | tuile à crochet, chevet |
| Gothique, Angleterre | grammaire neuve (G 4093-4209) | après transept et chevet plat | – |
| Gothique, Bourgogne | – | partiel : Dijon coté, mais sexpartite | voûte sexpartite |
| Gothique, Midi | – | partiel : Albi coté, travée inconnue | longueur de travée |
| Gothique, Normandie, Anjou-Poitou | – | **insuffisant** : plans seuls, ou aucune cote | coupes |

## 5. Lots

Effort relatif : S, M, L, XL. Chaque lot se commite seul. Ordre : R1a, R1b, R1c, R1d, R2a à R2d, R3, R4, R5, R6, puis les régions que R6 ouvre.

Communs à tous : tests `every_piece_is_closed` et `no_two_pieces_show_overlapping_coplanar_faces` étendus aux options neuves ; chaque réglage neuf a un effet mesuré ; registre et dette à jour ; libellés des pages et `check_module.mjs` à jour.

### R1a. Basilique du Beauvaisis (S)

Fichiers : `grammar_romanesque_basilica.grammar`, `parameterized_romanesque_basilica.{h,cpp}`, page, tests.

| Objet | Valeur |
|---|---|
| `hauteur` | 13 → **16.5** |
| `appuiHaut` | 9.1 → **12.4** |
| `elancementBas` (neuf, 1..4) | **2.0** ; fenêtres des bas-côtés ; `elancement` ne règle plus que les hautes |
| `marches` (neuf, 0..3) | **2**, de 0,16 m, giron 0,32 m ; `roman.boite` dans l'arc triomphal, sol de l'abside relevé d'autant |
| `tympan` (neuf, oui/non) | **non** ; règles de la rurale |

Critères :
- [M] à refaire sur le GLB : faîte à 18,94 m ± 0,01 ; (entrait ≥ 1,75 × nef) et (mur de nef / mur de bas-côté entre 2,4 et 2,8). L'audit donne 1,78 ; les défauts donnent 2,58.
- Accepté avec tout le décor actif [M : 34 976 triangles sans les marches].
- Identité : `hauteur=13 appuiHaut=9.1 elancementBas=2.4 marches=0 tympan=non` rend le GLB de la base à l'octet près.

Cas négatifs : `hauteur=13` seul échoue au critère de rapport ; `marches=3` avec un cul-de-four trop bas est refusé avec motif.

### R1b. Rurale du Beauvaisis (L)

Fichiers : `grammar_romanesque_church.grammar`, `parameterized_romanesque_church.{h,cpp}`, page, tests. **Aucun terminal neuf** [M pour la flèche, H pour le reste].

Notations : a = `abside`/2 = 2,25 ; e = `epaisseur` ; p = `pente` ; zN = `hauteurAbside` = 3,6.

1. **`chevet` enum { carre, rond } = carre.** Salle de 2a de large et 2a de profondeur dans œuvre, contre le pignon est.
   - Deux murs latéraux et un mur est en `roman.mur` ; fenêtres : une dans l'axe de chaque mur si `fenetresAbside` = 3, l'axe est seul si 1, les deux latérales si 2.
   - Voûte et massif en un `roman.prisme("enduit")` : intrados en plein cintre de rayon a, naissance zN ; dessus au plan du toit, sans vide, comme le massif du chevet rond.
   - Dessous de tuile au faîte : `zS = zN + a × sqrt(1 + p²) + 0,3` = 6,32, formule de `zAbside` (l. 103), donc 0,28 m de maçonnerie au moins, mesurés perpendiculairement au toit. Égout au nu du mur : `zS − p(a + e)` = 5,06.
   - Contraintes : `zS + tuile + jeu ≤ zFaite` ; `a + e + débord ≤ yExt` (existe, l. 108) ; fenêtre entière sous zN dans les murs latéraux, sous la clef à l'est.
2. **`fleche` enum { pierre, batiere, pavillon } = pierre**, pour `clocher=tour` seulement.
   - Pierre : `roman.assise("pierre_taillee")`, du carré de demi-côté s = `demiClocher` à un carré de 0,05 m, hauteur `1,8 (s − 0,05)`, soit 0,9 fois le côté et 61°. Essayé : pièce fermée, acceptée [M].
   - Bâtière : deux murs-pignons à l'est et à l'ouest, toit de pente p.
   - `pavillon` : règle actuelle.
3. **`corniche` enum { beauvaisine, modillons, non } = beauvaisine.** Hauteur de corbeau k = 0,25 m ; arcature 1,45 k = 0,36 ; tablette 0,85 k = 0,21 ; entraxe 3,2 k = 0,80, ajusté à la travée ; saillie totale 0,85 k = 0,21 (R 4381 [F]).
   - Arcature : une dalle percée de deux petits arcs entre deux corbeaux. Essayer `roman.mur` mince avec `cloches` ; si le nombre de triangles dépasse le critère, un arc par intervalle.
   - `modillons` : pas de 0,60 gardé ; hauteur 0,32 → 0,25 et saillie 0,31 → 0,21, saillie faible de la pierre tendre. Le chevet rond garde les modillons.
4. **`contrefortsAngle` oui/non = oui** : deux contreforts de façade, en équerre avec ceux des flancs, mêmes cotes. Sans effet si `saillie=0` ; omis avec `clocher=tour` s'ils touchent la tour.
5. **`marches` 0..3 = 2**, comme en R1a.
6. **Corbeaux de linteau** : deux, sous les bouts du linteau, avec `tympan=oui` ; saillie de 0,10 m, le passage libre restant ≥ 1,9 m, sinon omis.
7. **`pignonPortail` oui/non = non** : avant-corps de Villers : largeur 3 fois `portail`, sommet à 3,08 fois, pente 0,9 ; refusé s'il touche la fenêtre de façade ou un contrefort.

Critères :
- GLB par défaut : chevet à plan carré (emprise est de 2a + e, égale en x à 4,5 + 0,9 m ± 0,01) ; aucune tuile sur la tour avec `clocher=tour` ; flèche de hauteur 0,9 côté ± 2 %.
- Corniche : saillie mesurée ≤ 0,25 m, entraxe entre 0,70 et 0,90 m.
- 45 000 triangles au plus aux défauts (26 030 aujourd'hui [M]).
- Identité à la base avec toutes les anciennes valeurs. **Exclu nommément** : les modillons, dont la hauteur et la saillie changent ; l'identité se teste avec `corniche=non`.

Cas négatifs : `chevet=carre` avec `hauteurAbside=6` refusé ; `fleche=pavillon` échoue au critère « aucune tuile » ; pignon de portail avec une fenêtre de façade basse refusé.

### R1c. Voûtée du Poitou (S, puis M pour la corniche à arceaux)

| Objet | Valeur |
|---|---|
| `facade` | nue → **poitevine** |
| `colonne` | 0.5 → **0.4** |
| hauteur et saillie des modillons | cotes de pierre tendre, comme en R1b |
| `corniche` | valeur neuve `arceaux` : plein cintre entre corbeaux, entraxe 0,80 ; défaut inchangé |

Critères :
- 90 000 triangles au plus aux défauts ; 86 122 avec les deux premiers changements [M].
- Aucune pièce `roman.linteau` ni `roman.tympan`, à tout réglage : test qui échoue si on en pose une.
- `facade=nue colonne=0.5 corniche=non` identique à la base à l'octet près.

### R1d. Modèles régionaux et région visible (M)

Fichiers : `maker/web/js/church_models.js` (neuf : `modelValues`, `modelOf`, repris de `gothic_church.js`), trois tables, pages `church.js`, `basilica.js`, `vaulted.js`, `index.html`, `parametric_shape.cpp` (notes), `src/cgarchi/README.md`, script `check_church_models.mjs`, test C++ d'identité des règles copiées.

Modèles, tous acceptés par la CLI [M] :

| Page | Modèle | Région | Réglages | Écart connu |
|---|---|---|---|---|
| Voûtée | Notre-Dame-la-Grande | Poitou | `largeur=5.9 basCote=2.8 naissance=9.3 brisure=0.5 pente=0.625 hauteur=11.2 arcade=6.6 appui=3.2 appuiFacade=5.6 hauteurAbside=5.9 voutesBasCotes=aretesDoubleaux facade=poitevine` | sommet 16,30 pour 15,6 ; 112 330 triangles |
| Voûtée | Saint-Nazaire de Carcassonne | Languedoc | `largeur=7.3 basCote=2.9 naissance=10.7 brisure=0.71 pente=0.51 hauteur=12.5 arcade=7.5 appui=4 appuiFacade=6.5 hauteurAbside=6.5 facade=nue` | clef du bas-côté |
| Basilique | Santi Apostoli | Toscane | `largeur=5.9 basCote=2.9 travee=3.45 travees=8 pile=0.6 epaisseur=0.6 hauteur=12.3 hauteurBasCote=7 naissance=5.2 abside=5 hauteurAbside=6 fenetre=0.5 appuiHaut=9.3 appuiBasCote=4 portail=1.5 pente=0.38` | faîte 13,93 pour 13,6 ; piles au lieu de colonnes |
| Basilique | Paulinzella, **en R4 seulement** | Allemagne | `largeur=7.7 basCote=4 travee=4.5 travees=8 pile=0.9 epaisseur=1 hauteur=17.9 hauteurBasCote=9.5 pente=0.7 naissance=6.3 abside=6 hauteurAbside=8 fenetre=1 elancement=2.9 appuiHaut=13.5 appuiBasCote=5 portail=1.8` | piles, pas de transept ni de plafond |

Un modèle fixe aussi les options de région (corniche, flèche, chevet) ; restent libres : `Segments`, `Materials`, vantaux, vitrages, cloches.

Accueil : groupes « Églises romanes » et « Églises gothiques », région sous chaque titre. Textes : « Église rurale du Beauvaisis », « Basilique charpentée du Beauvaisis », « Église voûtée du Poitou », « Église gothique d'Île-de-France ».

Critères : chaque modèle est dérivé par le module sans refus, reconnu par `modelOf` ; chaque carte d'église porte une région ; le test d'identité compare les règles d'une liste nommée et échoue si l'une est changée dans une seule grammaire. Cas négatif : un modèle à un réglage inconnu fait échouer le script.

### R2a. Oculus dans `roman.mur` (M)

Clés neuves, en un groupe : `oculus` polygone m (un point : axe, centre), `rayonOculus` m, `nombreOculus` (0 ou 1, défaut 1). Trou cylindrique droit, matière de baie. Fichiers : `romanesque_wall.{h,cpp}`, `shape_grammar_roman.{h,cpp}`, tests du mur, spécification de la bibliothèque.
Pourquoi pas `gothique.dalle` : ses baies sont des arcs, sans cercle, et le relief des pierres refuse tout modèle qui a une pièce `gothique.` [V, `romanesque_print.cpp:110`].

Critères : mur fermé ; aire percée égale à celle du polygone à 10⁻⁶ près ; murs sans oculus identiques à l'octet près ; oculus touchant une baie ou un bord refusé. Repli si le découpage du mur résiste : panneau carré rapporté de `PiercedPlateMesh`, avec son étiquette `roman.`.

### R2b. Église provençale à nef unique, gros œuvre (L)

Grammaire neuve `romanesque-provence/v2`, `uses roman`. Modèle : Saint-Gabriel (R 5053-5086, façade R 4888-4955). Repère et conventions des autres romanes.

| Réglage | Défaut | Domaine | Source |
|---|---|---|---|
| `largeur` W | 5.9 | 4..12 | [F] |
| `travees`, `travee` | 3 ; 5.7 | 2..6 ; 3.5..7 | 6,1 puis 4,9 [F], égalisées [D] |
| `imposte` | 8.6 | 4..14 | [F] |
| `clef` | 12.1 | 6..18 | [F] |
| `faite` | 12.8, dessus de la tuile | 7..20 | [F] |
| `pente` | 0.532 (28°) | 0.4..0.6 | [F] |
| `niche`, `murFond` | 0.75 ; 1.3 | 0 ou 0.3..1.6 ; 0.5..2 | [F] |
| `largeurNiche`, `imposteNiche` | 3.8 ; 5.6 | 1.5..6 ; 2..10 | imposte [F] ; largeur déduite de la clef à 7,5 |
| `pilastre`, `demiDoubleau` | 0.65 ; 0.5 | 0.1..0.9 ; 0.2..0.7 | vide de 4,6 [F] ; largeur [D] |
| `contrefort`, `largeurContrefort` | 1.5 ; 1.3 | 0..2.5 ; 0.5..2 | [F] |
| `abside`, `hauteurAbside` | 4.7 ; 5.25 | 2..10 ; 2..10 | ⌀ [F] ; 1,0 + 6,6 − 2,35 |
| `marches` | 5, soit 1,0 m | 0..6 | [F] |
| `fenetre`, `elancement` | 0.5 ; 3.6 | 0.2..1.2 ; 1.5..5 | « petites » [T] ; cotes : convention |
| `facade` | saintGabriel | nue, saintGabriel | R2c |
| `vantaux`, `vitrages`, `materiaux`, `segments` | ouverts, non, oui, 96 | comme ailleurs | – |

**Formules.** h = W/2, f = `clef` − `imposte`, r = (f² + h²)/(2h) = 3,551, c = r − h = 0,601. Intrados : `z(y) = imposte + sqrt(r² − (|y| + c)²)`. Flèche 0,593 W, dans 0,57 à 0,61 (R 5073).
Plan : yInt = 2,95 ; yNiche = yInt + `niche` = 3,70 ; yExt = yNiche + `murFond` = 5,00. Dessous de tuile : `T(y) = faite − 0,2 − pente × |y|`.

**Pièces** (ordre : sol, murs, voûte, doubleaux, façade, chevet, toit, contreforts, bandeaux, baies) :
1. Mur **en deux couches**. Dedans : `roman.mur` de yInt à yNiche + 0,05, haut à l'imposte, percé des niches en `arcades`. Dehors : `roman.mur` de yNiche à yExt, haut incliné suivant T, percé des fenêtres au sud. Les 0,05 m de prise évitent deux faces dans un plan. `niche = 0` : couche extérieure seule.
2. **Berceau et garni en un seul `roman.prisme`** : intrados, lit horizontal à l'imposte jusqu'à yNiche + 0,05, dessus suivant T. Ni vide ni charpente.
3. Doubleaux : deux prismes concentriques, de rayons r − 0,325 et r − 0,65, même centre ; pilastres à deux ressauts en `roman.boite`, arrêtés 1 mm sous l'imposte ; aucune colonne engagée.
4. Bandeau d'imposte : `roman.moulure` sur la face intérieure (`"sud"` à +yInt, `"nord"` à −yInt), interrompu par les pilastres, qu'il contourne par ses onglets.
5. Contreforts au droit des doubleaux et des bouts : retraite de 0,15 à 3,5 m, glacis de 8,7 à 9,5 m.
6. Abside : `roman.abside` et `roman.couronnement` ronds, une fenêtre axiale ; mur est de 1,2 m, qui donne la partie droite (3,6 de profondeur pour 2,35 de rayon). Sol relevé et emmarchement en `roman.boite`.
7. Toit de tuile posé sur la maçonnerie, arrêté au pignon ouest ; **crête de pierre**, pas de faîtières ; corniche à petits corbeaux de Montmajour : tablette 0,35, entraxe 1,2, saillie 0,66 de la hauteur du corbeau (R 4385).
8. Nef sans décor ; aucun clocher.

**Contraintes** : `f ≥ h` (plein cintre au moins) ; garni perpendiculaire au toit `(faite − 0,2 + pente × c − imposte − r sqrt(1 + pente²)) / sqrt(1 + pente²) ≥ 0,20` ; niche entière sous le bandeau ; trumeau entre niches ≥ largeur du pilastre ; fenêtre entière dans sa niche ; abside sous le pignon et moins large que W.

**Faisabilité [M]** : prototype hors dépôt `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\regional\prov.grammar` (pièces 1, 2, 3 à un ressaut, 4, 6, 7 sans corniche, façade à deux couches). Accepté aux cotes de Saint-Gabriel, des Saintes-Maries et de Montmajour ; STL sans arête ouverte ; relief des pierres accepté (14 629 pierres) ; faîte de 12,3 et plein cintre surbaissé refusés. Garni calculé : 0,26, 0,67 et 0,52 m.
Non couvert par ce prototype : `niche = 0` (Cannes essayée avec des niches de 0,4 m), coplanarités entre pièces, contreforts, oculus, marches.

Critères :
- W, imposte, clef et faîte mesurés sur le maillage à 1 % des valeurs 5,9, 8,6, 12,1, 12,8.
- **Aucune pièce en bois autre que les vantaux** ; aucune colonne engagée.
- Trois autres modèles sans refus : Saintes-Maries (`largeur=8.8 imposte=8.8 clef=13.9 faite=15.2 travees=6 travee=6.3 niche=0.55 murFond=1.4`), Montmajour (`largeur=11.5 imposte=9.7 clef=16.3 faite=17.5 pente=0.51 niche=1.05 murFond=1.5`), petite église de Cannes (`largeur=5.9 travees=4 niche=0 murFond=1 contrefort=0 pilastre=0.12 abside=4.4`, hauteurs de la loi 1,45, 2,05 et 2,2 W).
- 40 000 triangles au plus aux défauts.
- Symétrie nord-sud : **exclue nommément pour les fenêtres**, au sud seulement (R 4992-5020 [T]) ; vérifiée sur toutes les autres pièces.

Cas négatifs : `faite=12.3` refusé ; une ferme ajoutée fait échouer le test du bois ; `clef=11.4` refusé.

### R2c. Façade de Saint-Gabriel (M, après R2a)

L = 2 yExt = 10,0 m ; cotes en fractions de L, sauf mention.

| Élément | Cote | Réalisation |
|---|---|---|
| Pignon | égout 1,06 L, faîte 1,32 L ; il dépasse le toit | mur à deux couches, 0,6 et 0,6 m |
| Massifs latéraux | 0,15 L, haut 0,92 L | les contreforts de bout vus de face [D] |
| Arc bas, aveugle | ouverture et naissance 0,53 L ; clef 7,95 | arcade de la couche avant |
| Corniche droite | 0,92 L | `roman.moulure` |
| Arc haut, brisé | même ouverture, posé sur la corniche ; rayon 0,6 fois l'ouverture, clef 12,34 | arcade de la couche avant ; 0,6 : convention |
| Oculus | anneaux 0,21 L, jour 0,08 L | R2a, et deux anneaux en archivoltes |
| Colonnes | 2, entraxe 0,35 L, hauteur 0,42 L, ⌀ 0,447 m | `roman.tournee`, **lisses** ; cannelures reportées |
| Entablement, fronton | 0,065 L ; 40°, sommet à 6,6 m environ | `roman.boite`, prisme d'axe X |
| Porte | 0,175 × 0,21 L, linteau, tympan plein cintre nu | pièces existantes |
| Emmarchement | 3 marches | `roman.boite` |

**Conflit de cotes** : centré à 10 m, l'oculus de 2,1 m descend à 8,95 m, sous la corniche à 9,2. Les deux cotes sont lues à l'œil sur la même planche. Retenu : centre à 10,4 m.

Critères : chaque cote du tableau à 2 % près sur le maillage ; fronton entier dans l'arc bas ; `facade=nue` donne un mur nu à portail et oculus.

### R2d. Exposition de la Provence (M)

Forme `shape.romanesque.provence`, « Romanesque Provencal Church », page `provence.html`, carte « Église provençale à nef unique ». Fichiers : `parameterized_romanesque_provence.{h,cpp}`, `romanesque_parametric_catalog.cpp`, `CMakeLists.txt`, `parametric_shape.cpp`, `wasm_api.cpp` (`shapeError`), `check_module.mjs`, `material_groups.mjs`, `check_print_page.mjs`, `build.yml` (`MAKER_EXPECTED_SHAPES` 37 → 38), `cgarchi-cli/main.cpp`, quatre tests `tu_cggraph_*`, README de `cgarchi` et du paquet, `maker/ANALYSE.md`.

Critères : 38 formes ; catégorie romane à 4 ; les quatre modèles reconnus ; GLB, STL et 3MF exportés ; relief des tuiles et des pierres acceptés.

### Lots suivants, cadrés

| Lot | Contenu | Éléments neufs | Dépend de | Effort |
|---|---|---|---|---|
| **R3** | Gothique régional : modèle de Longpont ou Soissons ; **façade à pignon de Braisne** (Soissonnais, G 3781-3802) | façade ; domaines D2, D3 | lot gothique en cours | L |
| **R4** | Basiliques charpentées d'ailleurs : colonnes et chapiteau cubique ou à corbeille, plafond, pente d'appentis séparée, bandes lombardes ; Toscane et Allemagne fidèles | supports ; aucun terminal [H] | R1a, R1d | L |
| **R5** | Petite église gothique (Pont-sur-Yonne) | grammaire neuve, règles à une nef | R3 | L |
| **R6** | Transept et croisée | raccord de quatre vaisseaux, toits croisés ; en roman d'abord | R1 | XL |
| **R7** | Cistercienne : Fontenay pour le plan, Silvacane pour la coupe ; façade nue, oculus | chapelles carrées ; fragments communs (décision 3) | R2a, R6 | L |
| **R8** | Gothique champenois (Reims) | tuile à crochet | R3 | M |
| **R9** | Coupole sur pendentifs, puis Angoumois à file de coupoles | terminal coupole | R2 | L |
| **R10** | Tribune, puis Normandie et Auvergne | tribune, déambulatoire | R6, R9 pour l'Auvergne | XL |
| **R11** | Bourgogne, Rhin, Angleterre | voûte bombée, chevet plat gothique | R6 | XL |

Différence avec l'ordre annoncé : les modèles d'édifices viennent avec R1, parce qu'ils rendent la région visible ; les détails romans sont répartis par église au lieu d'un lot commun.

## 6. Compromis

- **Modèle plutôt que grammaire** : moins de code, mais Santi Apostoli garde des piles jusqu'à R4. La page doit le dire.
- **Chevet carré par défaut** : plus fidèle au Beauvaisis, mais l'image la plus connue de l'église romane change. Un réglage y ramène.
- **Deux couches dans le mur provençal** : aucun terminal neuf ; deux volumes imbriqués, comme ailleurs dans ces modèles (Dt-302).
- **Statu quo sur la duplication** : une correction commune se fait en plusieurs endroits ; le test d'identité signale l'oubli, il ne l'évite pas.

## 7. Registre des conventions sans source

| N° | Convention |
|---|---|
| RR-1 | Sanctuaire carré de la rurale : profondeur égale à la largeur, massif plein au-dessus de la voûte |
| RR-2 | Flèche de pierre à 61° : pente de Brantôme et de Thaon (R 3355) ; celle de Morienval, à quatre pans, est restituée et non mesurable (R 3338) |
| RR-3 | Hauteur de corbeau de 0,25 m : Francastel ne donne que des rapports ; prise dans les blocs de 0,22 à 0,33 m |
| RR-4 | Baies de cloches au rapport de Spire : gardé faute de mesure en Île-de-France ou en Poitou ; emprunt déclaré dans la page |
| RR-5 | Pas de l'arcature poitevine : valeur de Tuscania gardée, requalifiée en convention |
| RR-6 | Élancement de 2,0 des fenêtres basses de la basilique ; marches de 0,16 × 0,32 m |
| RR-7 | Corniche poitevine à arceaux : toutes les cotes ; têtes épannelées |
| RR-8 | Travées provençales égales ; largeur et épaisseur des ressauts du doubleau |
| RR-9 | Taille et appui des fenêtres provençales ; fenêtres dans les niches du sud |
| RR-10 | Abside provençale ronde au-dehors : Saint-Gabriel est à pans, et les sources divergent sur la généralité (R 2770) |
| RR-11 | Oculus de Saint-Gabriel remonté à 10,4 m ; brisure 0,6 de l'arc haut ; colonnes lisses |
| RR-12 | Massifs latéraux de la façade lus comme les contreforts |

## 8. Réserves

| N° | Réserve | Sens du biais | Levée |
|---|---|---|---|
| Rs-1 | Coplanarités de la coupe provençale non contrôlées | minorant de l'effort | test du dépôt sur R2b |
| Rs-2 | Découpage de `StraightWallMesh` : accepte-t-il un trou rond sans réécriture ? | minorant | première tâche de R2a |
| Rs-3 | Triangles de la corniche beauvaisine | minorant | mesure sur une travée avant de généraliser |
| Rs-4 | Cotes [F] lues sur gravures, 2 à 5 %, 10 à 15 % à la Basse-Œuvre | les deux | aucune ; tolérances en conséquence |
| Rs-5 | Place des cloches et du plancher sous la flèche de pierre | minorant | dérivation de `clocher=tour` avec `cloches=oui` |
| Rs-6 | Lot gothique en cours : ses défauts et domaines changent ; R3 se cadre après | inconnu | commit de ce lot |
| Rs-7 | Modèles invisibles de la CLI | – | demande d'un utilisateur de la CLI |
| Rs-8 | Duplication de la grammaire provençale estimée, non mesurée | inconnu | même mesure, à la fin de R2b |

## 9. Journal de prédictions

Causes : 1 existant non vérifié ; 2 instrument biaisé ; 3 environnement non vérifié ; 4 structure sans charge ; 5 critère non falsifiable ; 6 excès de pessimisme ; 7 vérification neutralisée par le code.

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
