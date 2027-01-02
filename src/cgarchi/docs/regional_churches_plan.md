# Églises régionales : plan, conventions et journal

Sources : `C:\home\doc\papers\Architecture\Roman\README.md` (**R**) et `…\Gothic\README.md` (**G**), lus le 2027-01-01, cités par ligne (**R** dans son état de 13 h 47 ce jour-là) ; audits roman (écarts E1 à E11) et gothique (D1 à D7) du même jour.
Statuts des sources : [T] texte, [F] mesuré sur figure, [D] déduit. Statuts de ce plan : **[V]** lu dans le dépôt ou la source, **[M]** mesuré par `cgarchi-cli` sur une copie, **[H]** supposé.
Base du dépôt : `8d94e42`. Lignes des grammaires : à cette base.

**État** : R1a, R1b et R1c implémentés, revus et exposés ; R1d implémenté, retouché après revue (§ 9) : modèles d'édifices, région dans chaque page, accueil groupé, contrôle des règles copiées. R2a à R2d implémentés (§ 9) : l'église de Provence a sa grammaire, sa page et trois modèles, retouchés après revue ; conventions et cotes dans `romanesque_provence_implementation.md`. R3 implémenté (§ 9) : piles et doubles arcs-boutants de Soissons et de Longpont, façade à pignon et lancettes simples de Braisne, options de l'église gothique ; conventions GE-79 à GE-88 dans `gothic_church_plan.md`. R4 implémenté (§ 9) : options et modèles de la basilique. R5 implémenté (§ 5 et 9) : petite église gothique d'après Nesles, grammaire, page et modèle ; cotes et conventions dans `gothic_small_church_implementation.md`. Les lots suivants sont cadrés seulement.

## 1. Décisions

| Question | Décision | Écarté, et pourquoi |
|---|---|---|
| 1. Une région par église | Chaque grammaire a **une région de référence** ; ses défauts et ses détails actifs n'empruntent qu'à elle ou à une règle dite générale par la source. Une autre région est un **modèle** nommé (jeu de réglages) | Réglage `region` dans la grammaire : il changerait les défauts des autres réglages, ce que le langage ne sait pas faire |
| 2. Grammaire ou modèle | **Même coupe → modèle ; coupe nouvelle → grammaire neuve.** La coupe : nombre de vaisseaux, système de voûte, contrebutement, présence d'un transept, d'une tribune ou d'une coupole. Un détail absent (colonne, flèche, corniche) est une option de la grammaire. Dérogation : un transept de la coupe de la nef est une option de la basilique (RR-26) | Une grammaire par région : environ 1 300 lignes à chaque fois, dont beaucoup de copies |
| 3. Partage de règles | Le langage n'a pas d'inclusion [V]. **Statu quo, plus un test d'identité** des règles copiées (R1d). Fragments concaténés à la construction à l'ouverture de la **cinquième** grammaire romane, pas avant | Fragments tout de suite : `embed_file.cmake` s'y prête, mais les numéros de ligne des erreurs et la lecture d'un fichier seul par la CLI sont perdus. Inclusion dans le langage : spécification, analyseur et positions d'erreur à revoir |
| 4. Région visible | Titre et texte de chaque page, note de forme (`ShapeNotes`), et accueil du maker **groupé par style, chaque carte portant sa région**. Dans la page, liste « Modèle » d'édifices, sur le mécanisme existant de `gothic_church.js` | Renommer les formes ou leurs identifiants : casserait liens et scènes enregistrées |
| 5. Modèles | Tables JavaScript, une par page, fonctions communes dans un module. Contrôle par script Node contre le module, comme pour le gothique | Table C++ partagée avec la CLI : pas de besoin démontré (Rs-7) |
| 6. Anciennes valeurs | Toute option neuve a une valeur qui rend l'ancien modèle **à l'octet près** : preuve de non-régression | Remplacer les anciennes règles : plus rien à comparer |

Duplication mesurée [M] (règles et `let` au texte identique) : rurale et basilique 172 `let` et 40 règles, environ 283 lignes ; rurale et voûtée 157 et 24, environ 137 lignes ; basilique et voûtée 123 et 14, environ 65 lignes ; avec le gothique, 1 règle au plus. Grammaire provençale, mesurée à la fin de R2b : 58 `let` et 9 règles communs avec la rurale, 59 et 9 avec la basilique, 56 et 8 avec la voûtée ; 114 lignes distinctes sur 852.

## 2. Région des églises existantes

| Église | Région de référence | Preuve | Emprunts à une autre école |
|---|---|---|---|
| Rurale | **Beauvaisis, Île-de-France** | salle unique, charpente apparente, sanctuaire seul voûté (R 319-320 [T]) ; clocher-mur à Rue-Saint-Pierre, Oise (R 3303 [T]) ; portail à linteau (R 3774-3784) | corniche aux cotes de **Vézelay** (RM-36) ; baies de cloches au rapport de **Spire** (RM-4a) ; tour sous pavillon plat de tuile, type du **Lyonnais** (R 3323) alors que le centre de Paris couvre de pierre (R 3319) |
| Basilique | **Beauvaisis** | modèle déclaré, la Basse-Œuvre (RB-1, R 318, 1926-1931) | aucun ; mais mur de nef trop bas pour son propre modèle (E1) |
| Voûtée | **Poitou** | demi-berceaux montant à la nef, toit unique, Vieux-Parthenay | arcature au pas de **Tuscania**, Latium ; baies de cloches de **Spire** ; corniche de **Vézelay** |
| Gothique | **Île-de-France, Picardie**, le « type de base » (G 3374-3389) | élévation à trois étages, arcs-boutants ; piles cantonnées de Chartres, Reims, Amiens | arcs-boutants d'**Eu** (Normandie) et de **Langres** (Champagne) ; sans conséquence de forme, à signaler dans la page |

### Écarts des audits : tranchés par région

| Écart | Décision | Motif |
|---|---|---|
| E1, mur de nef de la basilique | **adopter** | la Basse-Œuvre elle-même : environ 16,5 m et 6 m, rapport 2,7 (R 1930 [F]) ; les rapports allemands et toscans n'y sont pour rien |
| E2, colonne engagée d'un tiers | **rejeter** | « au moins d'un tiers » (R 3618 [T]) : la moitié convient ; le tiers juste est un fait de Vézelay |
| E3, colonne de 0,33 à 0,40 m | **adopter** : 0,40 | donné comme général (R 3619 [T]) |
| E4, fermes à 2,50 m | **rejeter** par défaut | Messine et Tuscania ; contre-exemple de 5,25 m au Mans (R 3897) |
| E5, marches du sanctuaire | **adopter**, 2 marches | général (R 300) ; 2 ou 3 au plus dans une paroisse (R 4570 [T]) |
| E6, linteau et tympan de la basilique | **option, à `non`** | attesté en Beauvaisis, mais les portes des Xe et XIe s. y sont nues (RB-30) |
| E6, appliqué à la voûtée | **interdit** | Poitou : ni linteau ni tympan (R 3782 [T]) |
| E7, voûte de 0,20 à 0,25 m | **rejeter** | porche de Vézelay (R 209 [F]) ; garder 0,30, au registre |
| E8, contreforts d'angle en équerre | **adopter** à la rurale | Allonne est dans l'Oise (R 3730 [T]) |
| E9, modillons au pas de 0,50 m | **rejeter** ; corriger la **hauteur et la saillie** | blocs de 0,49 à 0,65 m de long et saillie faible en Île-de-France et en Poitou (R 4374 [T]) : le pas de 0,60 est le bon, les autres cotes sont bourguignonnes |
| E10, fenêtres basses courtes, hautes longues | **adopter** à la basilique | « habituellement » (R 581 [T]) |
| E11, deux corbeaux sous le linteau | **adopter** à la rurale | général (R 1706, 4397 [T]) |
| Pente de 0,4 | **garder** | choix de l'utilisateur (RM-2, RB-10) ; pentes faibles jusque vers 1150, Nord compris (R 3452 [T]) |

## 3. Enrichissements par église

| Église | Détail | Source | Par défaut |
|---|---|---|---|
| Rurale | sanctuaire **carré** voûté ; berceau : convention RR-1 | « carrés généralement » R 320 [T] ; R 2773 | **oui** ; `rond` reste |
| | flèche de pierre à quatre pans | R 3319 [T] ; pente R 3357 [D] | oui si `clocher=tour` ; choix `batiere` (R 3280 [T]) et `pavillon` |
| | corniche beauvaisine à petite arcature | Francastel, R 4383 [F] | oui ; `modillons` reste |
| | portail à pignon | Villers-Saint-Paul, R 3751 [F] ; le pignon est cité parmi les traits du portail beauvaisin, avec bâtons rompus et méandres (R 3781 [T]) | non : aucune source ne le dit général, un seul exemple est coté, et les ornements qui l'accompagnent ne sont pas construits. La date n'est pas le motif : la corniche de Francastel, retenue, est aussi du début du XIIe s. |
| | contreforts d'angle, marches, corbeaux de linteau | § 2 | oui |
| Basilique | nef haute, fenêtres par étage, 2 marches | § 2 | oui |
| | linteau et tympan | § 2 | non |
| Voûtée | façade poitevine (existe déjà) | R 3782, 5182 | **oui** |
| | corniche à arceaux sur têtes | Notre-Dame-la-Grande, R 4760 [T, F], sans cotes | non : cotes de convention, tête épannelée |
| | cône et pinacles | centre de Périgueux, qui comprend le Poitou (R 3314) | inchangé |
| Gothique | D1 à D7 (lot en cours chez le développeur) ; façade à pignon en R3 | audit | oui |

Écartés ici : billettes sur plusieurs rangs, bâtons rompus appuyés, corbeaux à copeaux à la rurale (Poitou, Normandie, Auvergne).

## 4. Régions : verdicts

| Région | Forme | Verdict | Ce qui manque |
|---|---|---|---|
| Beauvaisis, Île-de-France | deux grammaires existantes | **R1** | – |
| Poitou | voûtée ; modèle Notre-Dame-la-Grande | **R1** | sculpture, tourelles d'angle |
| Languedoc | modèle Carcassonne de la voûtée | **R1** | clef du bas-côté infidèle |
| **Provence**, nef unique | grammaire neuve | **R2** : la mieux cotée, sept coupes et une façade (R 4890-4957, 5055-5088) | abside à pans, sources en désaccord |
| Toscane | modèle Santi Apostoli de la basilique | **R1** en volume, **R4** pour les colonnes | feuillage des chapiteaux, demi-colonnes des bouts |
| Allemagne charpentée | modèle Paulinzella de la basilique | **R4** et **R6**, livrés | avant-nef, collatéraux du chœur ; alternance saxonne ; Hamersleben, dont transept, chœur et fenêtres ne sont cotés par aucun texte |
| Cistercienne | grammaire neuve | après **transept** (R6) | façade extérieure : seul l'intérieur d'Eberbach est coté |
| Auvergne | grammaire neuve | après transept, **tribune** et coupole | massif barlong, déambulatoire |
| Normandie | grammaire neuve | après transept et tribune | façade cotée ; Cerisy et Caen donnent la coupe |
| Bourgogne clunisienne | grammaire neuve | après transept ; fenêtres hautes sous berceau | façade cotée |
| Périgord, Angoumois | grammaire neuve | après **coupole sur pendentifs** ; une file de coupoles se passe de transept | façade cotée |
| Rhin | grammaire neuve | après transept ; voûte d'arêtes bombée, travée double | façade cotée |
| Lombardie | – | **insuffisant** pour l'extérieur ; demande ogives et tribune | façade, travée entière |
| Gothique, Soissonnais (Soissons, Longpont) et Laonnais (Braisne) | modèles, puis façade de Braisne | **R3** | seconde batterie d'arcs |
| Gothique, petite église d'Île-de-France | grammaire neuve (Nesles-la-Vallée, G 3732-3755) | **R5** | – |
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
| `appuiHaut` | 9.1 → **10.9** ; relevé sur la figure et appuis « les moins relevés » (RB-11) |
| `elancement` | 2.4 → **3.2** |
| `elancementBas` (neuf, 1..4) | **2.0** ; fenêtres des bas-côtés, des murs de bout et de l'abside ; `elancement` ne règle plus que les hautes et celle de la façade |
| `marches` (neuf, 0..3) | **2**, de 0,16 m, giron 0,32 m ; `roman.assise("dallage")` dans l'arc triomphal, sol de l'abside relevé d'autant |
| `tympan` (neuf, oui/non) | **non** ; règles de la rurale |

Critères :
- [M] à refaire sur le GLB : faîte à 18,94 m ± 0,01 ; (entrait ≥ 1,75 × nef) et (mur de nef / mur de bas-côté entre 2,4 et 2,8). L'audit donne 1,78 ; les défauts donnent 2,58.
- Accepté avec tout le décor actif [M : 34 976 triangles sans les marches].
- Identité : `hauteur=13 appuiHaut=9.1 elancement=2.4 elancementBas=2.4 marches=0 tympan=non` rend le GLB de la base à l'octet près.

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
3. **`corniche` enum { beauvaisine, modillons, non } = beauvaisine.** Hauteur de corbeau k = 0,25 m ; arcature 1,45 k = 0,36 ; tablette 0,85 k = 0,21 ; entraxe 3,2 k = 0,80, ajusté à la travée ; saillie totale 0,85 k = 0,21 (R 4383 [F]).
   - Arcature : une dalle percée de deux petits arcs entre deux corbeaux. Essayer `roman.mur` mince avec `cloches` ; si le nombre de triangles dépasse le critère, un arc par intervalle.
   - `modillons` : pas de 0,60 gardé ; hauteur 0,32 → 0,25 et saillie 0,31 → 0,21, saillie faible de la pierre tendre. Le chevet rond garde les modillons.
4. **`contrefortsAngle` oui/non = oui** : deux contreforts de façade, en équerre avec ceux des flancs, mêmes cotes. Sans effet si `saillie=0` ; omis avec `clocher=tour` s'ils touchent la tour.
5. **`marches` 0..3 = 2**, comme en R1a.
6. **Corbeaux de linteau** : deux, sous les bouts du linteau, avec `tympan=oui` ; saillie de 0,10 m, le passage libre restant ≥ 1,9 m, sinon omis.
7. **`pignonPortail` oui/non = non** : avant-corps de Villers : largeur 3 fois `portail`, sommet à 3,08 fois, pente 0,9 ; refusé s'il dépasse la façade. Les contreforts d'angle qu'il atteindrait sont omis.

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
- `facade=nue colonne=0.5 corniche=non` identique à la base à l'octet près, sans et avec `absidioles=oui`. **Exclus nommément** : les modillons, dont les cotes changent sans valeur de retour.

### R1d. Modèles régionaux et région visible (M)

Fichiers : `maker/web/js/church_models.js` (fonctions communes, dont celles de `gothic_church.js`, et les trois tables), `maker/web/js/model_list.js` (la liste d'une page), pages `church`, `basilica`, `vaulted` et `index.html`, `cgwasm/tools/check_church_models.mjs`, `cgwasm/tools/check_shared_rules.mjs`, `build.yml`, `src/cgarchi/README.md`, `maker/ANALYSE.md`. Ni grammaire ni C++.

**Valeurs d'un modèle.** Une cote vient de R (§ 18.2, 18.6 et 18.8, d'après Dehio), ou s'en déduit [D]. Un réglage sans cote garde le défaut de l'église ; si la grammaire refuse ce défaut, il prend la valeur admise la plus proche, à 0,1 m près (RR-13). Une cote égale au défaut est déclarée aussi. Le modèle se dit approché ; la page distingue les cotes relevées, les cotes déduites, qu'elle nomme, les réglages sans cote dont le défaut est refusé, avec leur valeur, et les autres, au défaut. Restent libres : `travees` (sauf en Provence et à la basilique, où les sources les comptent et le modèle les règle), vantaux, vitrages, cloches, `segments`, `materiaux`.

| Page | Modèle | Région | Source | Cotes des sources | Sans cote, défaut refusé | Écart connu |
|---|---|---|---|---|---|---|
| Rurale | Église rurale du Beauvaisis (`defaut`) | Beauvaisis | — | — | — | — |
| Basilique | Basilique charpentée du Beauvaisis (`defaut`) | Beauvaisis | — | — | — | — |
| Voûtée | Église voûtée du Poitou (`defaut`) | Poitou | — | — | — | — |
| Voûtée | Notre-Dame-la-Grande, Poitiers (`notre-dame-la-grande`) | Poitou | Dehio et Bezold, pl. 124 | `largeur=5.9 basCote=2.8 travee=4.6 epaisseur=1.175 hauteur=11.2 pente=0.625 naissance=9.3 brisure=0.5 voutesBasCotes=aretesDoubleaux arcade=6.6 corniche=arceaux` | `hauteurAbside=7.1 appuiFacade=6.5` | ni coupole de croisée, ni chéneau ; travées égales, quand la source va de 4,0 à 5,3 ; pas de rang d'arcs au-dessus du portail, faute de place ; clef des bas-côtés 9,3 pour 8,45 ; faîte 16,5 pour 15,6, le chéneau de la source reculant le pied du toit |
| Voûtée | Saint-Nazaire, Carcassonne (`saint-nazaire`) | Languedoc | Dehio et Bezold, pl. 122 | `largeur=7.3 basCote=2.9 epaisseur=1.325 hauteur=12.4 pente=0.51 naissance=10.7 brisure=0.777 facade=nue` | `arcade=8.8 appui=5 appuiFacade=7.9` | clef des bas-côtés 10,7 pour 12,6 ; piles toutes carrées, une ronde au moins dans R § BASE (fig. 7) ; façade nue par convention |
| Basilique | Santi Apostoli, Florence (`santi-apostoli`) | Toscane | Dehio et Bezold, pl. 66 et 72 | `largeur=5.9 basCote=2.9 travee=3.45 travees=7 epaisseur=0.55 hauteur=12.3 hauteurBasCote=7.6 pente=0.38 penteBasCote=0.36 supports=colonnes colonne=0.6 chapiteau=corbeille hauteurChapiteau=0.78 naissance=5.2 pile=0.6 surhaussement=0.175 imposte=0.17 abside=5.2 hauteurAbside=6.5 fenetresAbside=1 fenetre=0.5 ebrasement=1.45 elancement=3.5 elancementBas=3.2 appuiHaut=9.4 portail=1.7 ressauts=0 saillie=0 marches=2 fenetresBasCote=non` | — | chapiteaux sans feuillage ; demi-piles plates aux bouts des files pour des demi-colonnes ; arc de l'abside de 4,7 m pour 5,2 ; fenêtre de l'abside à 4,5 m pour 3,9 ; fenêtre de façade sans source ; une porte pour trois ; faîte 13,9 pour 13,6 |
| Provençale | Saint-Gabriel, Tarascon (`defaut`) | Provence | Dehio et Bezold, pl. 93 et 95, et MacGibbon, fig. 73 | `largeur=5.9 travees=3 imposte=8.6 clef=12.1 faite=12.8 pente=0.532 niche=0.75 murFond=1.3 imposteNiche=5.6 largeurNiche=3.8 pilastre=0.65 contrefort=1.5 largeurContrefort=1.3 abside=4.7 hauteurAbside=5.25 marches=5 facade=saintGabriel` | — | voir `romanesque_provence_implementation.md`, § 3 |
| Provençale | Les Saintes-Maries-de-la-Mer (`saintes-maries`) | Provence | Dehio et Bezold, pl. 93 et 96 | `largeur=8.8 travees=6 travee=6.3 imposte=8.8 clef=13.9 faite=15.2 pente=0.532 niche=0.55 murFond=1.4 contrefort=1.1 largeurContrefort=1.6 abside=6.4 facade=nue` | — | niches, pilastres, fenêtres, hauteur de l'abside et marches de Saint-Gabriel ; ni crypte, ni fortification, ni colonnettes ; façade nue, faute de relevé |
| Provençale | Montmajour, église abbatiale (`montmajour`) | Provence | Dehio et Bezold, pl. 96 | `largeur=11.5 imposte=9.7 clef=16.3 faite=17.5 pente=0.51 niche=1.05 murFond=1.5 contrefort=1.25 abside=9.2 hauteurAbside=4.9 facade=nue` | — | travées, niches, pilastres, largeur des contreforts, fenêtres et marches de Saint-Gabriel ; façade nue, faute de relevé |
| Basilique | Paulinzella, église abbatiale (`paulinzella`) | Allemagne | Dehio et Bezold, pl. 51, 54 et 57 | `largeur=7.7 basCote=4 travee=4.5 travees=8 epaisseur=1.1 hauteur=17.9 hauteurBasCote=9.5 pente=0.7 penteBasCote=0.7 supports=colonnes colonne=0.9 chapiteau=cubique hauteurChapiteau=1.1 naissance=6.3 pile=1 surhaussement=0.15 imposte=0.1 abside=6.3 hauteurAbside=13.2 fenetre=1.1 elancement=2.64 elancementBas=1.1 ebrasement=1.35 appuiHaut=13.5 appuiBasCote=6.95 plafond=oui cadres=oui saillie=0 portail=2.8 ressauts=3 fenetresAbside=3 marches=2 transept=oui bras=5.1 choeur=8 arcCroisee=13.2 retraitCroisee=0.2 absidiole=3.2 fenetresBras=oui fenetresPignon=2 panneaux=oui` | — | ni avant-nef, ni tours dans les angles de la nef et du transept, ni collatéraux du chœur, ni leurs deux absides, ni l'arc qui y menait du bras nord ; porte du pignon nord remplacée par les deux fenêtres du pignon sud ; corniche au sommet des bras et impostes des arcs des bas-côtés absentes ; ni voûte d'arêtes à la dernière travée des bas-côtés, tracée en pointillé au plan ; hauteur des absidioles par convention, celle des arcades, et axe à 12,05 m de celui de la nef pour 12,2 à 12,4 ; fenêtres des bras larges de 1,1 m pour 1,2 ; abside à trois fenêtres et chœur sans fenêtre, sans source ; bas-côtés à 35° pour 36°, pente qui mettrait leur toit, solin compris, trop près des fenêtres hautes ; huit arcades comptées sur la planche, pour sept au README ; dernier support de chaque file en colonne au lieu d'une pile carrée ; écussons des chapiteaux non divisés ; fenêtres des bas-côtés larges de 1,1 m pour 0,65 |
| Petite gothique | Nesles-la-Vallée (`defaut`) | Île-de-France | Dehio et Bezold, pl. 366 et 391, et Viollet-le-Duc, TRAVÉE fig. 6 et PORTE fig. 62 | `largeur=5.9 basCote=3.5 travees=4 travee=4.5 choeur=6.4 hauteur=11.6 naissance=8.2 tailloir=3.2 solTriforium=5.6 triforium=jumele fut=0.65 epaisseur=0.85 contrefort=0.85 comble=0.58 charpente=oui` | — | voir `gothic_small_church_implementation.md`, § 3 |

Déductions [D] : épaisseur des murs, égale partout, de la largeur hors œuvre (16,2, 18,4 et 13,9 m) ; `brisure` de Carcassonne, de la clef à 16,0 m, et son égout, du faîte à 17,3 m ; `arcade` de Notre-Dame, de l'imposte des bas-côtés ; `travee` de Notre-Dame, prise dans l'intervalle de 4,0 à 5,3 m ; `hauteur` de Santi Apostoli, du dessus de l'entrait à 12,0 m ; `surhaussement` des deux basiliques à colonnes, de la clef de leurs arcades (6,8 et 8,2 m). Cotes mesurées sur planche pour R4, à 0,1 m près : la page les marque une à une (`church_models.js`, [M]).
En Provence : `murFond` de la largeur hors œuvre ; `largeurNiche` de la clef des niches, à 7,5 m ; `pilastre` du vide de 4,6 m ; `hauteurAbside` de Saint-Gabriel, de la clef à 6,6 m du sol relevé. Abside de Montmajour, sans cote : 0,80 `W`, comme à Saint-Gabriel, dans la règle de 0,75 à 0,93 `W` (R § 17.5), soit 9,2 m ; naissance à 4,9 m, pour que l'arc, à 9,5 m, passe sous celle du berceau, à 9,7. Aux Saintes-Maries, 6,4 m est relevé : 0,73 `W`, juste sous la règle, et la cote l'emporte ; à Cannes, 4,4 m relevés font 0,75 `W`.
Église rurale : **aucun édifice**. R cote en Beauvaisis un portail (Villers-Saint-Paul), un contrefort (Allonne), une corniche (Francastel) et un clocher (Morienval), jamais une église entière à nef unique. La page garde la liste, avec la seule église par défaut.

Accueil : groupes « Églises romanes », « Églises gothiques » et « Autres générateurs », région sous chaque titre d'église. Textes : « Église rurale du Beauvaisis », « Basilique charpentée du Beauvaisis », « Église voûtée du Poitou », « Église gothique d'Île-de-France ».

Critères : chaque modèle est construit par le module sans refus, fermé, reconnu par `modelOf`, avec son sommet au faîte annoncé à 0,06 m près ; chaque réglage libre, changé, le reste ; un réglage sans cote est refusé à son défaut et 0,1 m plus près de lui ; titres, régions, planches et valeurs des tables sont ceux du tableau ci-dessus, défauts compris ; chaque page monte sa liste et lit `?modele=` ; chaque carte d'église porte une région. Cas négatifs : tables altérées, à chaque exécution du script.
Règles copiées : `check_shared_rules.mjs` compare tout nom (`let` ou règle) défini dans plusieurs grammaires romanes, et échoue si son texte change dans une seule ; les noms qui diffèrent à dessein sont déclarés, avec leurs accords. Sur ces 146 noms, 111 ont un texte propre à chaque grammaire : ils ne sont pas protégés, et le message du contrôle les compte. R2 ajoute sa grammaire à `GRAMMARS`.

### R2a. Oculus dans `roman.mur` (M)

Clés neuves, en un groupe : `oculus` polygone m (un point : axe, centre), `rayonOculus` m, `nombreOculus` (0 ou 1, défaut 1). Trou cylindrique droit, matière de baie. Fichiers : `romanesque_wall.{h,cpp}`, `shape_grammar_roman.{h,cpp}`, tests du mur, spécification de la bibliothèque.
Pourquoi pas `gothique.dalle` : ses baies sont des arcs, sans cercle, et le relief des pierres refuse tout modèle qui a une pièce `gothique.` [V, `romanesque_print.cpp:110`].

Critères : mur fermé ; aire percée égale à celle du polygone à 10⁻⁶ près ; murs sans oculus identiques à l'octet près ; oculus touchant une baie ou un bord refusé. Repli si le découpage du mur résiste : panneau carré rapporté de `PiercedPlateMesh`, avec son étiquette `roman.`.

### R2b. Église provençale à nef unique, gros œuvre (L)

Grammaire neuve `romanesque-provence/v2`, `uses roman`. Modèle : Saint-Gabriel (R 5055-5088, façade R 4890-4957). Repère et conventions des autres romanes.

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

**Formules.** h = W/2, f = `clef` − `imposte`, r = (f² + h²)/(2h) = 3,551, c = r − h = 0,601. Intrados : `z(y) = imposte + sqrt(r² − (|y| + c)²)`. Flèche 0,593 W, dans 0,57 à 0,61 (R 5075).
Plan : yInt = 2,95 ; yNiche = yInt + `niche` = 3,70 ; yExt = yNiche + `murFond` = 5,00. Dessous de tuile : `T(y) = faite − 0,2 − pente × |y|`.

**Pièces** (ordre : sol, murs, voûte, doubleaux, façade, chevet, toit, contreforts, bandeaux, baies) :
1. Mur **en deux couches**. Dedans : `roman.mur` de yInt à yNiche + 0,05, haut à l'imposte, percé des niches en `arcades`. Dehors : `roman.mur` de yNiche à yExt, haut incliné suivant T, percé des fenêtres au sud. Les 0,05 m de prise évitent deux faces dans un plan. `niche = 0` : couche extérieure seule.
2. **Berceau et garni en un seul `roman.prisme`** : intrados, lit horizontal à l'imposte jusqu'à yNiche + 0,05, dessus suivant T. Ni vide ni charpente.
3. Doubleaux : deux prismes concentriques, de rayons r − 0,325 et r − 0,65, même centre ; pilastres à deux ressauts en `roman.boite`, arrêtés 1 mm sous l'imposte ; aucune colonne engagée.
4. Bandeau d'imposte : `roman.moulure` sur la face intérieure (`"sud"` à +yInt, `"nord"` à −yInt), interrompu par les pilastres, qu'il contourne par ses onglets.
5. Contreforts au droit des doubleaux et des bouts : retraite de 0,15 à 3,5 m, glacis de 8,7 à 9,5 m.
6. Abside : `roman.abside` et `roman.couronnement` ronds, une fenêtre axiale ; mur est de 1,2 m, qui donne la partie droite (3,6 de profondeur pour 2,35 de rayon). Sol relevé et emmarchement en `roman.boite`.
7. Toit de tuile posé sur la maçonnerie, arrêté au pignon ouest ; **crête de pierre**, pas de faîtières ; corniche à petits corbeaux de Montmajour : tablette 0,35, entraxe 1,2, saillie 0,66 de la hauteur du corbeau (R 4387).
8. Nef sans décor ; aucun clocher.

**Contraintes** : `f ≥ h` (plein cintre au moins) ; garni perpendiculaire au toit `(faite − 0,2 + pente × c − imposte − r sqrt(1 + pente²)) / sqrt(1 + pente²) ≥ 0,20` ; niche entière sous le bandeau ; trumeau entre niches ≥ largeur du pilastre ; fenêtre entière dans sa niche ; abside sous le pignon et moins large que W.

**Faisabilité [M]** : prototype hors dépôt `C:\Users\c_lau\AppData\Local\Temp\claude\s\761216813710\scratchpad\regional\prov.grammar` (pièces 1, 2, 3 à un ressaut, 4, 6, 7 sans corniche, façade à deux couches). Accepté aux cotes de Saint-Gabriel, des Saintes-Maries et de Montmajour ; STL sans arête ouverte ; relief des pierres accepté (14 629 pierres) ; faîte de 12,3 et plein cintre surbaissé refusés. Garni calculé : 0,26, 0,67 et 0,52 m.
Non couvert par ce prototype : `niche = 0` (Cannes essayée avec des niches de 0,4 m), coplanarités entre pièces, contreforts, oculus, marches.

Critères :
- W, imposte, clef et faîte mesurés sur le maillage à 1 % des valeurs 5,9, 8,6, 12,1, 12,8.
- **Aucune pièce en bois autre que les vantaux** ; aucune colonne engagée.
- Trois autres modèles sans refus : Saintes-Maries (`largeur=8.8 imposte=8.8 clef=13.9 faite=15.2 travees=6 travee=6.3 niche=0.55 murFond=1.4`), Montmajour (`largeur=11.5 imposte=9.7 clef=16.3 faite=17.5 pente=0.51 niche=1.05 murFond=1.5 abside=9.2 hauteurAbside=4.9`), petite église de Cannes (`largeur=5.9 travees=4 niche=0 murFond=1 contrefort=0 pilastre=0.12 abside=4.4`, hauteurs de la loi 1,45, 2,05 et 2,2 W).
- 40 000 triangles au plus aux défauts.
- Symétrie nord-sud : **exclue nommément pour les fenêtres**, au sud seulement (R 4994-5022 [T]) ; vérifiée sur toutes les autres pièces.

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

### R5. Petite église gothique d'Île-de-France (L)

**Le modèle n'est pas Pont-sur-Yonne.** Cette église a trois vaisseaux, un transept, une tour et des voûtes sexpartites (G 3756-3766 ; D pl. 367 et 393), pas une nef unique ; l'atlas n'en donne aucune coupe en travers, et aucune source lue ne nomme son école. Elle attend R6. **Nesles-la-Vallée** a un plan, une coupe, une travée et un portail cotés, pas de transept, et une région écrite par Viollet-le-Duc.

Grammaire neuve, `gothic-small-church/v2` : `gothic-church` commence à 8,4 m de large (Nesles : 5,9), ses travées vont de 0,39 à 0,59 fois la largeur (Nesles : 0,77 en travée double) et ses arcs-boutants sont obligatoires.

| Sous-lot | Contenu | Vrai à la fin |
|---|---|---|
| R5a | coins plats de `gothic_vault`, rang tenu à distance de la ligne de clef | voûte sexpartite sans décalage des pieds ; `gothic-church` identique à l'octet |
| R5b | nef, bas-côtés, triforium, murs boutants, toits | pièces fermées, aucune face coplanaire visible, baies libres |
| R5c | chœur, abside, façade, portail | 18 contraintes, chacune avec un cas et ses conseils ; symétrie nord-sud, fenêtre de la façade à part |
| R5d | forme, catalogue, page, modèle, CLI, impression | 39 formes ; STL, GLB et 3MF, tuiles en relief |

Écartés : la tour (documentée, mais pas simple), la vis de la façade, la porte du sud ; Angicourt (largeur absente de G) ; Champeaux (arc unique, roses intermédiaires, école franco-champenoise, V p. 164-165) ; La Chapelle-sur-Crécy (plutôt un modèle de `gothic-church`).
Cotes, réglages, écarts et registre GP-n : `gothic_small_church_implementation.md`.

### Lots suivants, cadrés

| Lot | Contenu | Éléments neufs | Dépend de | Effort |
|---|---|---|---|---|
| **R3** | Gothique régional : modèle de Longpont ou Soissons ; **façade à pignon de Braisne** (école du Laonnais, G 3382 ; G 3781-3802) | façade ; domaines D2, D3 | lot gothique en cours | L |
| **R4** | **Livré.** Basilique à colonnes, chapiteau cubique ou à corbeille, pente propre des appentis, surhaussement, cadres, plafond ; Santi Apostoli et Paulinzella refaits. Sans bandes lombardes : R § 18.7 ne les montre qu'aux transepts de Limburg et de Paulinzella, donc en R6 | un terminal, `roman.cubique`, et une clé de `roman.mur` | R1a, R1d | L |
| **R6** | **Livré.** Transept et croisée en option de la basilique : murs, quatre arcs, toits croisés, chœur, absidioles, panneaux à petits arcs ; modèle de Paulinzella complété. Pas de tour de croisée : non attestée à Paulinzella | clés facultatives de `roman.mur` et de `roman.bois`, aucun terminal | R1 | XL |
| **R7** | Cistercienne : Fontenay pour le plan, Silvacane pour la coupe ; façade nue, oculus | chapelles carrées ; fragments communs (décision 3) | R2a, R6 | L |
| **R8** | Gothique champenois (Reims) | tuile à crochet | R3 | M |
| **R9** | Coupole sur pendentifs, puis Angoumois à file de coupoles | terminal coupole | R2 | L |
| **R10** | Tribune, puis Normandie et Auvergne | tribune, déambulatoire | R6, R9 pour l'Auvergne | XL |
| **R11** | Bourgogne, Rhin, Angleterre | voûte bombée, chevet plat gothique | R6 | XL |

Différence avec l'ordre annoncé : les modèles d'édifices viennent avec R1, parce qu'ils rendent la région visible ; les détails romans sont répartis par église au lieu d'un lot commun.

## 6. Compromis

- **Modèle plutôt que grammaire** : moins de code ; une basilique d'une autre région est un jeu de réglages de celle du Beauvaisis, et garde ce que la grammaire ne sait pas faire. La page dit ses écarts.
- **Chevet carré par défaut** : plus fidèle au Beauvaisis, mais l'image la plus connue de l'église romane change. Un réglage y ramène.
- **Deux couches dans le mur provençal** : aucun terminal neuf ; deux volumes imbriqués, comme ailleurs dans ces modèles (Dt-302).
- **Statu quo sur la duplication** : une correction commune se fait en plusieurs endroits ; le test d'identité signale l'oubli, il ne l'évite pas.

## 7. Registre des conventions sans source

| N° | Convention |
|---|---|
| RR-1 | Sanctuaire carré de la rurale : voûte **en berceau** plein cintre, la source disant seulement « voûtés » (R 320 [T]) ; profondeur égale à la largeur ; massif plein au-dessus de la voûte |
| RR-2 | Flèche de pierre à 61° : pente de Brantôme et de Thaon (R 3357) ; celle de Morienval, à quatre pans, est restituée et non mesurable (R 3340) |
| RR-3 | Hauteur de corbeau de 0,25 m : Francastel ne donne que des rapports ; prise dans les blocs de 0,22 à 0,33 m ; détail des cotes sans source : RM-69 |
| RR-4 | Baies de cloches au rapport de Spire : gardé faute de mesure en Île-de-France ou en Poitou ; emprunt déclaré dans la page |
| RR-5 | Pas de l'arcature poitevine : valeur de Tuscania gardée, requalifiée en convention |
| RR-6 | Élancement de 2,0 des fenêtres basses de la basilique, abside et murs de bout compris ; marches de 0,16 × 0,32 m, comme à la rurale ; 1,9 m au moins du sol relevé à la naissance de la voûte ou du cul-de-four, sinon les marches sont refusées |
| RR-7 | Corniche poitevine à arceaux : toutes les cotes ; têtes épannelées ; aux murs des bas-côtés seulement, l'abside gardant ses modillons |
| RR-8 | Travées provençales égales ; ressauts du doubleau : deux à partir de 0,4 m de saillie, chacun de la moitié, le second large de 0,6 fois le premier ; pilastres arrêtés à l'imposte (RP-1 à RP-3) |
| RR-9 | Taille et appui des fenêtres provençales, cintre concentrique à l'arc de la niche ; fenêtres dans les niches du sud (RP-4) |
| RR-10 | Abside provençale ronde au-dehors : Saint-Gabriel est à pans, et les sources divergent sur la généralité (R 2772) |
| RR-11 | Oculus de Saint-Gabriel remonté à 10,4 m : ses anneaux vont de 9,35 à 11,45 m, au-dessus de la corniche (9,2) et sous la clef de l'arc haut (12,34) ; brisure 0,6 de l'arc haut ; colonnes lisses (RP-11, RP-14) |
| RR-12 | Massifs latéraux de la façade lus comme les contreforts |
| RR-13 | Modèles d'édifices, réglages sans cote : le défaut de l'église, ou, s'il est refusé, la valeur admise la plus proche à 0,1 m près. Façade nue à Carcassonne : l'arcature est un trait du Poitou, R ne décrit pas cette façade. Corniche de Notre-Dame-la-Grande : les sources se contredisent, arceaux sur têtes pour Viollet-le-Duc (SCULPTURE, fig. 34), corniche supprimée au profit d'un chéneau pour Choisy (II, p. 173) et la coupe de Dehio ; les arceaux sont gardés, la grammaire n'ayant pas de chéneau |
| RR-14 | Façade de Saint-Gabriel rapportée à une largeur bornée par le faîte et la clef de la voûte, pour tenir sur un autre édifice ; refusée sous 6,5 m ; porte de 1,2 × 1,95 m au moins (RP-10, RP-13) |
| RR-15 | Contreforts provençaux : retraite, glacis et hauteur rapportés aux cotes de Saint-Gabriel ; corbeaux de la corniche de 0,4 m de haut, interrompus là seulement où un contrefort les atteint (RP-5, RP-6) |
| RR-16 | Marches provençales : sanctuaire 0,2 × 0,32 m, portail 0,16 × 0,32 m ; pignon 0,4 m au-dessus de la tuile ; crête de pierre (RP-8, RP-9, RP-12, RP-16) |
| RR-17 | Murs provençaux en grand appareil, dehors (R § 17.3 [T]), dedans et dans leurs tranches ; l'image de la pierre taillée, commune aux romanes, tient lieu de cet appareil, dont la hauteur d'assise n'est pas donnée ; abside enduite dedans (RP-18) |
| RR-18 | R3 : options de la grammaire gothique, non une grammaire neuve, car la coupe est la même. Soissons et Longpont : Soissonnais. Braisne : école du Laonnais, d'après Choisy (G l. 3382), ce que dit la page ; sa rose dans une baie ronde va dans ce sens, le Soissonnais la fait ogivale (G l. 3090). Les deux arcs superposés ne sont propres à aucune des deux (G l. 3114) ; la pile ronde de Longpont est une exception, due à des influences parisiennes (l. 3258). Soissons et Longpont gardent la façade nue : G n'a pas de relevé des leurs |
| RR-19 | Modèle de Braisne : façade relevée par G § 13.5 ; hauteurs, travée, piles, arc-boutant et lancettes mesurés pour ce lot sur Dehio, pl. 365 et 381, à 0,2 m près ; là où la grammaire refuse la mesure, la valeur admise la plus proche (RR-13) ; clef abaissée de 0,3 m par compromis avec l'arase ; écarts au § 4 de `gothic_church_plan.md` et dans la page. Transept, tour-lanterne et chevet de l'édifice : absents |
| RR-20 | R4 : colonnes, plafond, cadres et absence de fenêtres aux bas-côtés sont des options désactivées de la basilique du Beauvaisis, dont aucune source ne les donne. Santi Apostoli : vide, travée, imposte et clef à R § 18.8, épaisseur déduite, le reste mesuré sur les planches 66 et 72. Paulinzella : R § 18.7, et planches 51, 54 et 57. Comble de la nef de Paulinzella, non coté : pente de ses bas-côtés |
| RR-21 | Cadres de Paulinzella d'après la planche 57, alors que R § 18.7 ne les cite qu'à Saint-Godehard, Maulbronn et Seckau ; imposte de son abside à celle de l'arc de croisée, marches du sanctuaire et trois fenêtres d'abside du modèle par défaut : sans source |
| RR-22 | R5, Nesles : pente du grand comble mesurée sur Viollet-le-Duc (30°) ; tuile, croupe de l'abside et pignon plein sans source |
| RR-23 | R5 : travées égales (celle de l'est a 5,1 m pour 4,5) et bas-côtés égaux, à 3,5 m |
| RR-24 | R5 : abside aussi haute que la nef, sans fenêtre, d'après le plan seul |
| RR-25 | R5 : tour au sud du chœur, vis de la façade ouest, porte du sud et perron omis ; élévation du chœur égale à celle de la nef |
| RR-26 | R6 : transept en option de `romanesque-basilica`, dérogation à la décision 2. La coupe de la nef ne change pas, et une grammaire neuve en recopierait environ 1 300 lignes ; elle viendra avec R7, dont les vaisseaux sont inégaux. Absent par défaut : aucune source lue n'en donne un à la Basse-Œuvre |
| RR-27 | R6, Paulinzella : huit arcades, comptées sur les planches 51 et 57 ; R § 18.7 en dit sept, que 36 m de nef et 4,5 m de travée contredisent. Largeur de la nef et des bas-côtés : 17,9 m dans œuvre et 19,9 m dehors ; les 18 m environ de R § 18.7 sont donc la mesure intérieure |
| RR-28 | R6, Paulinzella : chœur et absides restitués, tracés au trait vide sur la planche 51, sauf l'absidiole du nord ; trois absides au lieu de cinq, sans les collatéraux du chœur |
| RR-29 | R6, Paulinzella : porte du pignon nord remplacée par les deux fenêtres du pignon sud ; arc du bras nord vers le collatéral, en partie attesté, remplacé par un mur plein ; faîte déduit de la pente des bas-côtés |

## 8. Réserves

| N° | Réserve | Sens du biais | Levée |
|---|---|---|---|
| Rs-1 | ~~Coplanarités de la coupe provençale non contrôlées~~ | – | **levée** : aucune superposition vue aux réglages des tests ni sur les maillages du balayage |
| Rs-2 | ~~Découpage de `StraightWallMesh` : accepte-t-il un trou rond sans réécriture ?~~ | – | **levée** : le trou s'ajoute aux contours percés des deux parements |
| Rs-3 | Triangles de la corniche beauvaisine | minorant | mesure sur une travée avant de généraliser |
| Rs-4 | Cotes [F] lues sur gravures, 2 à 5 %, 10 à 15 % à la Basse-Œuvre | les deux | aucune ; tolérances en conséquence |
| Rs-5 | Place des cloches et du plancher sous la flèche de pierre | minorant | dérivation de `clocher=tour` avec `cloches=oui` |
| Rs-6 | ~~Lot gothique en cours : ses défauts et domaines changent ; R3 se cadre après~~ | – | **levée** : R3 part du lot G0 livré |
| Rs-7 | Modèles invisibles de la CLI | – | demande d'un utilisateur de la CLI |
| Rs-8 | ~~Duplication de la grammaire provençale estimée, non mesurée~~ | – | **levée** : 114 lignes sur 852 (§ 1) |
| Rs-9 | Abside de Nesles vue en plan seulement : fenêtres peut-être manquantes | les deux | vue extérieure ou coupe en long |
| Rs-10 | Cotes de R5 mesurées sur planche à 3 à 5 % | les deux | second relevé à pleine résolution |
| Rs-12 | ~~Budget de R5 estimé~~ | – | **levée** : 101 812 triangles, au-dessus des 50 000 à 90 000 prévus |
| Rs-13 | Cotes de R6 mesurées sur planche : 0,1 m en coupe, 0,2 m en plan, le plan étant 2 % plus grand que ses cotes | les deux | second relevé à pleine résolution |
| Rs-14 | Élévation des absidioles et du chevet de Paulinzella : aucune planche lue ne la montre | – | vue ancienne ou fouille publiée |

## 9. Journal de prédictions

Causes : 1 existant non vérifié ; 2 instrument biaisé ; 3 environnement non vérifié ; 4 structure sans charge ; 5 critère non falsifiable ; 6 excès de pessimisme ; 7 vérification neutralisée par le code.

| Étape | Prédiction | Instrument | Résultat | Écart | Cause |
|---|---|---|---|---|---|
| R1a | Faîte à 18,94 m ; entrait ≥ 1,75 fois la nef ; murs dans un rapport de 2,4 à 2,8 | tests de la basilique, sur le maillage | 18,94 ; 1,78 ; 2,58 | aucun | – |
| R1a | Marches en `roman.boite` | lecture de la bibliothèque | `roman.boite` n'a que la pierre taillée, et son relief la taillerait en moellons : `roman.assise("dallage")` | terminal changé | 1 |
| R1a | `hauteur=13` seul échoue au rapport | `cgarchi-cli` | refusé avant toute mesure : les fenêtres hautes, à 12,4 m, sortent du mur. Le rapport échoue avec `hauteur=13 appuiHaut=9.1` | cas négatif remplacé | 1 |
| R1a | Un élancement par étage suffit | dérivation | la façade a des fenêtres des deux étages : deux clés facultatives ajoutées à `roman.mur` | + 2 clés | 1 |
| R1a | Identité à l'octet avec les anciennes valeurs | `cmp` des GLB, sans et avec tout le décor | identiques | aucun | – |
| R1c | 86 122 triangles aux défauts | `cgarchi-cli` | 950 pièces, 86 122 faces ; `corniche=arceaux` : 996 et 89 498 | aucun | – |
| R1c | `facade=nue colonne=0.5 corniche=non` identique à la base | `cmp` des GLB | identique | aucun | – |
| R1c | Aucun terminal neuf pour les arceaux | lecture de la bibliothèque | un `roman.mur` mince n'a pas d'échancrure ouverte en bas, et une boîte n'a pas d'arc : `roman.arcature`, dalle droite à contour quelconque, que R1b reprend | + 1 terminal | 1 |
| R1c | Les tests ne changent que par leurs comptes | suite de la voûtée | la corniche moins haute déplace aussi trois bornes : `appui` 8,2267 → 8,3320 et 9,4067 → 9,5120 sous des voûtes d'arêtes, `hauteurAbsidioles` 7,4473 → 7,5173. Plus large ou plus haut qu'avant, jamais moins | bornes desserrées | 1 |
| R1c | Corbeille des chapiteaux inchangée | test des UV | à 0,40 m de colonne sous le même tailloir, l'image s'étire jusqu'à 2,035 au lieu de 1,548 | limite du test relevée, en dette | 1 |
| R1b | Aucun terminal neuf | lecture de la bibliothèque | l'arcature et le pignon reprennent `roman.arcature` de R1c ; la dalle du chevet carré demande une clé facultative `profondeur` à `roman.sol` | + 1 clé | 1 |
| R1b | Identité avec les anciennes valeurs, `corniche=non` | `cmp` des GLB, six groupes | identique, à condition d'une valeur neuve `tympan=nu`, sans les corbeaux du linteau | + 1 valeur | 1 |
| R1b | 45 000 triangles au plus | `cgarchi-cli` | 738 pièces, 26 168 faces ; tour à flèche de pierre : 887 et 29 374 | aucun | – |
| R1b | Hauteur de flèche `1,8 (s − 0,05)`, soit 0,9 côté ± 2 % | maillage | 0,879 aux défauts, hors tolérance : la formule devient `1,8 s` | formule corrigée | 1 |
| R1b | Pignon de portail refusé avec une fenêtre de façade basse | dérivation | la fenêtre est toujours posée au-dessus du pignon ; les refus sont : pignon plus large ou plus haut que la façade, ou trop petit pour ses ressauts | cas négatif remplacé | 1 |
| R1b | Voûte et flancs sans recouvrement | balayage | les bouts du berceau étaient dans le plan de ceux des flancs : il s'arrête à leurs parements | corrigé | 1 |
| R1b | Rs-3, triangles de la corniche beauvaisine | maillage | 4 888 faces avec le chaperon, 3 968 de plus que les modillons | réserve levée | – |
| R1b | Rs-5, cloches sous la flèche de pierre | tests de la tour | plancher, beffroi et cloches inchangés ; la flèche pose au-dessus | réserve levée | – |
| R1a, R1b, R1c | Règles neuves gardées par les tests | 16 mutations des grammaires (4, 8 et 4) | 15 rouges ; survivait la pente du pignon de portail, mesurée depuis : rouge | 1 contrôle | 1 |
| R1a, revue | Fenêtres hautes à 12,4 m | Choisy II, p. 191, fig. 3 B | 3,76 m de mur nu sur l'appentis, quand la figure pose les appuis presque à son ras et que R 1723 [T] les dit « les moins relevés » : `appuiHaut` 10,9, `elancement` 3,2 ; restent 2,26 m, dus à l'appentis de pente 0,4 | 2 défauts changés | 1 |
| R1a, revue | Mur de nef de 16,5 m | figure relue par le relecteur | il y lit environ 15 m, contre 16,5 dans R 1930 [F] : la valeur de R est gardée, l'écart est noté (RB-11) | non tranché | – |
| R1c, revue | Anciennes valeurs identiques à l'octet, quel que soit le reste | `cmp`, avec `absidioles=oui` | **différent** : la fenêtre d'absidiole réservait la hauteur d'un modillon, passée de 0,32 à 0,25 m. Réserve propre de 0,32 m ; six jeux identiques, dont cinq à absidioles | corrigé | 1 |
| R1b, R1c, revue | Toute option neuve a une valeur de retour (décision 6) | lecture | **exception** : les modillons des deux églises gardent leurs cotes neuves (0,25 m de haut, 0,17 de saillie), sans valeur qui rende les anciennes, celles de Vézelay ; l'identité se juge à `corniche=non` | assumé | – |
| R1c, revue | Une travée courte retombe sur des modillons | dérivation | seuil de 0,45 m jamais atteint : à la travée la plus courte, 2,5 m, l'entraxe est de 0,57 m au moins. Seuil retiré | règle morte ôtée | 5 |
| R1b, revue | La corniche est gardée par les tests | mutations du relecteur | arcature, chanfrein et corbeau manquant passaient : cotes et corbeaux jugés travée par travée | tests refaits | 5 |
| R1b, R1c, revue | Les règles signalées par la revue sont gardées | 9 jeux de mutations des grammaires et de `roman.arcature` | les neuf rouges, chaque mutation dans sa suite : arcature, chanfrein, corbeau manquant ou doublé, contrefort contre le pignon, arcature devant une fenêtre et faîte du sanctuaire compris | aucun | – |
| R1, intégration | `material_groups.mjs` n'admet de dallage qu'au sol | `check_module.mjs`, trois formes | les marches et le sol du sanctuaire montent à 0,48 m : admis dans sa seule emprise, calculée des réglages ; hors d'elle, refus vu | contrôle précisé | 1 |
| R1, revue | Contenu de R inchangé | 33 passages cités, relus | identiques ; seules les lignes au-delà de 1052 descendent de 2 | renvois corrigés | 3 |
| R1d | Réglages du plan acceptés tels quels | README relu, module | quinze des valeurs prévues n'avaient pas de cote : sept n'étaient pas nécessaires et reviennent au défaut (`travees`, `portail`, `fenetre`…), sept suivent RR-13, et `pile` se déduit | tables refaites | 1 |
| R1d | `brisure=0.71` à Carcassonne | R § 18.2 | clef à 15,65 m pour 16,0 : c'était le défaut de la grammaire ; 0,777 rend la cote | corrigé | 1 |
| R1d | Épaisseur des murs au défaut | largeurs hors œuvre de R | 15,5 m pour 16,2 et 17,1 pour 18,4 : épaisseur déduite | corrigé | 1 |
| R1d | Test C++ d'identité des règles copiées | pas de compilation dans ce lot | script Node, sans module ni compilation : 261 noms identiques, 146 différences déclarées | instrument changé | – |
| R1d | Chaque page romane a ses édifices | R relu | rien d'assez coté pour l'église rurale : liste à un modèle | page sans édifice | 1 |
| R1d, revue | Les écarts des modèles sont tous dits | R relu (§ 18.6, BASE fig. 7, Choisy II p. 173) | tus : coupole de croisée, chéneau, travées inégales, pile ronde de Carcassonne, façade nue par convention, clef des arcades de Santi Apostoli | notes refaites | 1 |
| R1d, revue | `check_church_models.mjs` voit toute table fausse | altérations du relecteur | verts : région, titre ou planche faux, trois réglages libres retirés, liste non montée, adresse non lue ; tableau du plan comparé en entier, page simulée, faîte comparé au maillage | contrôle complété | 5 |
| R2a | Un trou rond demande peut-être de réécrire le découpage du mur (Rs-2) | tests du mur | non : un contour de plus par parement et une bande. Murs existants : 9 GLB d'églises identiques à l'octet | réserve levée | – |
| R2a | Image de la bande juste | suite des UV | en miroir : V suivait le mauvais sens | corrigé | 1 |
| R2b | 40 000 triangles au plus | tests | 229 pièces, 17 640 faces ; Saintes-Maries 407 et 16 146 | aucun | – |
| R2b | Cotes à 1 %, sur trois églises | rayons dans le maillage | tenues : nef, imposte, clef, faîte, pente, niches, pilastres, contreforts | aucun | – |
| R2b | Pilastres 1 mm sous l'imposte | test des coplanarités | l'imposte juste suffit, le doubleau naît dans son plan, et aucun jour ne reste | cote du plan abandonnée | 6 |
| R2b | Marches en `roman.boite` | R1a | même écart qu'en R1a : `roman.assise("dallage")` | terminal changé | 1 |
| R2b | `clef=11.4` et `faite=12.3` refusés ; ferme ajoutée vue | tests | refusés par leur motif ; tout bois hors des vantaux est vu | aucun | – |
| R2b | Abside sous le pignon : une contrainte | échantillon du domaine | toujours vraie, comme celles des fenêtres entre contreforts et des contreforts trop saillants : trois contraintes retirées | règles mortes ôtées | 5 |
| R2b | Corbeaux interrompus par les contreforts | images des modèles | aux Saintes-Maries et à Montmajour, les contreforts s'arrêtent plus bas, et la file restait trouée : elle ne l'est que s'ils l'atteignent | corrigé, test ajouté | 5 |
| R2c | Anneaux en archivoltes | lecture de la bibliothèque | une archivolte est un demi-cercle posé sur sa naissance : deux `roman.arcature` par anneau | terminal changé | 1 |
| R2c | Cotes à 2 % de L | rayons dans le maillage | tenues | aucun | – |
| R2c | Oculus à 10,4 m | maillage et image | anneaux de 9,35 à 11,45 m, 0,15 m au-dessus de la corniche, 0,9 m sous la clef de l'arc haut | aucun | – |
| R2c | Façade en fractions de la largeur hors œuvre | balayage | sur un édifice large et bas, l'oculus sortait au-dessus de la voûte : largeur bornée par le faîte et la clef (RR-14) | formule changée | 1 |
| R2d | Quatre modèles reconnus | `check_church_models.mjs` | trois dans la page ; la petite église de Cannes, aux hauteurs déduites, reste dans les tests | écart assumé | – |
| R2d | 38 formes, 37 inchangées | empreintes des maillages, module refait | identiques | aucun | – |
| R2d | Export 3MF jugé par `three_mf.mjs` | `check_module.mjs` | translation comparée en double précision à un sommet arrondi : rouge dès que la cote n'est pas représentable, sur un fichier juste. Les deux sont arrondis | contrôle corrigé | 2 |
| R2, revue | Murs en moellon, par convention (RR-17) | R § 17.3 [T] | contredit la source, qui dit « grand appareil » : clé `exterieur` de `roman.mur`, `roman.abside` et `roman.couronnement`, absente ailleurs ; les neuf autres GLB sont identiques à l'octet | matière changée, RR-17 réécrite | 1 |
| R2, revue | Seuils des UV desserrés pour la Provence | rôle des faces dans les tests | inutiles : la suite jugeait une baie à sa matière ; elle la lit dans le rôle de la face, et cette église suit les seuils des autres | seuils rétablis | 2 |
| R2, revue | Abside de Montmajour aux cotes de Saint-Gabriel | R § 17.5 | 0,41 `W`, hors de la règle : 9,2 m et 4,9 m, déduits | modèle corrigé | 1 |
| R2, revue | Modèles dans une table à part | tables de R1d | même mécanisme, réglages gardés propres à chaque page ; le sommet passe le faîte de 0,4 m, le pignon | `provence_models.js` retiré | 1 |
| R2a à R2d | Chaque test ajouté est gardé | 13 jeux de mutations de la grammaire, du mur, de la forme, du catalogue et du relief | tous les tests vus rouges, ceux des reliefs sur un second choix de mutations ; il a fallu ajouter à celui des vantaux une nef trop étroite pour qu'ils se rabattent, pose qu'aucun cas n'atteignait | 1 test complété | 5 |
| R3 | La forme par défaut ne change pas | CLI, comparaison à l'octet | 109 332 triangles, même fichier | aucun | |
| R3 | Façade sous le budget de 110 000 | CLI | 96 000 au modèle de Braisne ; 115 644 avec la façade sur les défauts | hors des modèles, dépassement déclaré | 1 |
| R3 | Braisne dans le Soissonnais ; seule sa façade a des cotes | G l. 3382 ; Dehio, pl. 365 et 381 | école du Laonnais ; plan et coupe à l'échelle | région corrigée, modèle refait sur les mesures | 1 |
| R3 | Les combles latéraux ne gênent pas la nef | rayons par les fenêtres hautes | première travée bouchée des deux côtés | mur plein dans cette travée | 1 |
| R3 | Arc haut de Longpont admis tel que relevé | CLI | refusé à r 1,02, admis à 1,01 | écart de 7 cm, dit dans la page | 1 |
| R3 | Une rose valide l'est à toute taille | `gothic_plate` sur des tailles régulières | deux jours alignés et disjoints jugés en contact par l'arrondi : `SegmentDistance` comparait des signes ; il compare d'abord les boîtes | contrôle corrigé, géométries existantes inchangées | 1 |
| R4 | La basilique par défaut ne change pas | CLI, comparaison à l'octet | même fichier, de même que les trois autres romanes | aucun | |
| R4 | Aucun terminal neuf | – | `roman.cubique` : ni révolution ni extrusion ne donnent l'écusson | terminal ajouté | 1 |
| R4 | La clef de Santi Apostoli demande une pile de 0,25 m | planche 72 | mur de 0,6 m entre les arcades, et cintre surhaussé de 0,175 m | réglage `surhaussement` ; borne de `pile` gardée | 1 |
| R4 | Paulinzella a des bandes lombardes le long de la nef | R § 18.7 | seulement au transept | reportées à R6 | 1 |
| R4 | Les bouts des files se cachent dans les murs | `CoplanarOverlap` | bouts et extrémité du mur dans un même plan, 0,2 à 1,1 m² | bouts pris à deux profondeurs | 1 |
| R4 | Un triangle du chapiteau cubique reste près de la sphère | relecture, puis angle entre faces voisines | pli de 65,8° à la pointe des écussons ; coupes refaites : 5,7° | test ajouté | 1 |
| R4 | Le conseil d'un refus suffit à en sortir | relecture, Paulinzella à `imposte=0.2 pile=0.5` | l'épaisseur du mur commandait, et le refus la taisait | refus complétés, conseils essayés un à un | 1 |
| R5 | R5a en moins de 30 lignes de C++ | diff de `gothic_vault.cpp` | 76 lignes ajoutées : le coin plat ; non prévus, le repli le long de la ligne de clef (`ridgeAside`), l'épaisseur gardée sous cette crête et un tailloir par pied (`seats`) | option neuve, nulle ailleurs | 1 |
| R5 | `gothic-church` identique à l'octet | CLI, neuf comparaisons de GLB et de STL | identique, comme les quatre romanes | aucun | |
| R5 | 50 000 à 90 000 triangles | CLI | 101 812 | dépassement déclaré, sous `gothic-church` | 1 |
| R5 | Pente du grand comble sans source | V TRAVÉE fig. 6 | ferme dessinée, environ 30° | réglage `comble` de 0,58 au lieu de 1,2 | 1 |
| R5 | La travée de l'ouest est la plus courte | D pl. 366 | celle de l'est est la plus longue, 5,1 m | écart reformulé | 1 |
| R5 | Chaque pied de nervure pose sur son tailloir | relecture : images et coupe à la naissance | débords de 9 à 15 cm aux bas-côtés, à la colonnette médiane et à l'abside | un tailloir par pied ; `FootGaps` | 2 |
| R5 | Aucun voûtain replié | relecture : `segments=16`, travées hautes et courtes | repli de 8 mm, et voûtain percé le long de la crête | dos sur la bissectrice des deux pans ; cas gardés en test | 2 |
| R5 | Le mur du passage reste caché au-dessus des bas-côtés | 120 réglages tirés au hasard, hauteur du voûtain au nu du mur | mur qui perce la voûte dans 78 cas, jamais aux défauts | dessous du mur déduit de la montée du voûtain ; `BaredWalls` | 2 |
| R5 | Le balayage ne rencontre que des contraintes nommées | `GothicSmallChurchDomain`, 8 000 tirages | voûtes de bas-côté courtes ou profondes refusées par la pièce | contraintes de jour entre ogive et formeret, et de longueur du chœur | 2 |
| R6a | Aucun terminal C++ neuf | diff | aucun | aucun | |
| R6a | `transept=non` identique à l'octet | CLI, GLB et STL | identique | aucun | |
| R6b | Une seule clé neuve, `sousLigne` | diff | dix, sur deux terminaux : ligne de partage, anneaux, panneaux, bois dans l'axe Y | panneaux et charpente des bras ajoutés au plan | 1 |
| R6c | Les cotes de Paulinzella passent sans `adapted` | `check_church_models.mjs` | sans | aucun | |
| R6 | Les pièces du transept ne montrent aucune superposition coplanaire | `CoplanarOverlap` | 0,48 à 1,28 m² : têtes des chevrons sous le joint de deux versants, pied des murs à arcs | têtes reculées de 1 cm, pied à 0,09 m | 1 |
| R6 | La corniche des bras évite la charpente de la nef | `DecorFaultsOf` | deux points de modillons dans les chevrons voisins des noues | chevrons arrêtés dans le mur | 1 |
