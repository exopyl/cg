# Églises romanes : types générables

> Analyse du 2026-12-31, sur `43e0850`. Aucun code modifié.

Source : `C:\home\doc\papers\Architecture\Roman\README.md` (version du 2026-12-31), noté **R**. Ses statuts : R[T] texte,
R[F] mesuré sur une gravure (± 5 à 15 %), R[D] déduit. Statuts propres à ce document : [V] lu dans le code, [M] mesuré,
[D] déduit, [H] hypothèse à vérifier, [E] estimation.

## 1. Résumé

- R permet de distinguer **19 types d'église**, en 5 familles (§ 2). Ce découpage est le mien [D] : il part des types de
  travée de Choisy (R § 7.2) et y ajoute les nefs uniques, l'église cistercienne et les plans centrés.
- **2 types existent** au commit de l'analyse : la salle rurale (`romanesque-church/v2`) et la basilique charpentée
  (`romanesque-basilica/v2`). **Livré depuis, un troisième** : C1 dans sa variante à demi-berceaux (`romanesque-vaulted/v2`).
- **12 autres que ces deux-là ont assez de cotes** pour être générés sans inventer leurs volumes principaux. **5 n'en ont pas assez** :
  les deux types provençaux, Tournus, Le Puy et les rotondes.
- Un type n'est pas une grammaire. **3 grammaires nouvelles** couvriraient 8 des 12 types cotés [D] : nef voûtée (C1, C2, C3,
  C5, C6, D1), file de coupoles (B2), chapelle centrée (E1). La basilique étendue en donnerait 3 autres (A3, A4, A5).
  L'église rhénane (D2) demanderait la sienne.
- **Les berceaux, demi-berceaux et calottes se font déjà avec les terminaux actuels** [M, § 4.2]. Ce qui manque en C++ :
  la voûte d'arêtes, le passage du carré au cercle (pendentifs, trompes) et des absides hors de l'axe.
- **Premier type conseillé : la nef poitevine à demi-berceaux (Vieux-Parthenay)** : trois nefs voûtées, des hauteurs relevées, et
  aucune voûte d'arêtes (§ 6).

## 2. Les types

« Cotes » dit si R suffit à fixer plan et coupe : **oui**, **partiel** (une cote principale à inventer), **non**.

### A. Nef sous charpente

| N° | Type | Exemples | Ce qui le définit | Cotes | État |
|---|---|---|---|---|---|
| A1 | Salle rurale | Beauvaisis, IXe-XIIe s. | nef unique, abside ronde ou **carrée**, sanctuaire seul voûté | oui | **existe**, sauf abside carrée |
| A2 | Basilique | Basse-Œuvre de Beauvais | 3 vaisseaux, un rang d'arcades, fenêtres hautes, appentis | oui | **existe** |
| A3 | Basilique à tribune, vraie ou feinte | Vignory, Montier-en-Der, Saint-Remi | second rang de baies géminées entre arcades et fenêtres hautes | oui | à faire |
| A4 | Normande | Saint-Étienne de Caen, Jumièges | bas-côtés voûtés d'arêtes, tribune, coursière, piles alternées, tour-lanterne | oui | à faire |
| A5 | À arcs diaphragmes | Notre-Dame-du-Pré au Mans | un arc à pignon toutes les deux travées, piles alternées | oui | à faire |

### B. Nef unique voûtée

| N° | Type | Exemples | Ce qui le définit | Cotes | État |
|---|---|---|---|---|---|
| B1 | Provençale à nef unique | Notre-Dame des Doms, Saintes-Maries | berceau brisé à doubleaux, contreforts massifs, tuiles sur l'extrados | partiel : hauteur d'imposte absente | à faire |
| B2 | File de coupoles | Fontevrault, Angoulême, Cahors, Souillac | N travées carrées sous coupoles à pendentifs, sans bas-côtés | oui (Fontevrault) | à faire |

### C. Trois nefs, nef en berceau

| N° | Type | Exemples | Bas-côtés | Fenêtres hautes | Cotes | État |
|---|---|---|---|---|---|---|
| C1 | Poitevine (halle) | Saint-Savin ; Vieux-Parthenay | arêtes, ou demi-berceaux ; presque aussi hauts que la nef | **non** | oui | **existe** à demi-berceaux (Vieux-Parthenay) ; à voûtes d'arêtes (Saint-Savin), à faire |
| C2 | Auvergnate | Notre-Dame-du-Port, Issoire ; Conques, Saint-Sernin | arêtes, puis tribune en demi-berceau | **non** | oui | à faire |
| C3 | Auvergnate éclairée | Châtel-Montagne, Nevers | R § 13.4 : triforium à Châtel-Montagne ; tribune à Nevers | oui | oui | à faire |
| C4 | Provençale à trois nefs | Saint-Trophime, Vaison | demi-berceaux | au XIIe s. | **non** : aucune élévation cotée | à faire |
| C5 | Clunisienne | Autun, Paray, Saulieu | arêtes ; triforium | oui, une par travée | oui | à faire |
| C6 | Cistercienne | Obazine ; Fontenay | berceaux transversaux (Fontenay) ; chapelles carrées au transept | **non** (Fontenay) | oui, la nef étant prise égale aux bras R[D] | à faire |
| C7 | Berceaux transversaux | Tournus | arêtes rampantes | oui, en tête de berceau | partiel : hauteurs sans largeurs | à faire |

### D. Trois nefs, autre voûte

| N° | Type | Exemples | Ce qui le définit | Cotes | État |
|---|---|---|---|---|---|
| D1 | À voûtes d'arêtes | Vézelay | arêtes barlongues en plein cintre, 2 niveaux, sans triforium | oui | à faire |
| D2 | Rhénane | Worms, Spire | travée carrée valant 2 travées de bas-côté, voûte bombée, piles alternées, double abside | travée : oui ; abside, façade et galerie naine : non | à faire |
| D3 | Coupoles sur trompes | Le Puy, Saint-Hilaire | une coupole octogonale par travée | partiel : hauteurs seules | à faire |

### E. Plans centrés

| N° | Type | Exemples | Ce qui le définit | Cotes | État |
|---|---|---|---|---|---|
| E1 | Chapelle à quatre absides | Sainte-Croix de Montmajour | carré sous coupole, 4 absides, porche | oui, complètes | à faire |
| E2 | Rotonde | Neuvy, Saint-Bénigne, Rieux-Minervois | anneau de piles, imitation du Saint-Sépulcre | **non** : un seul diamètre | à faire |

Hors champ : églises de Palestine (terrasses, arc brisé partout), églises de bois de Scandinavie, transition après 1140.

## 3. Valeurs de départ

En mètres. Nef entre axes des piles, sauf « vide ». Toutes sont R[F], sauf mention.

| Type | Modèle | Nef | Bas-côté | Travée | Niveaux | Clef | Référence dans R |
|---|---|---|---|---|---|---|---|
| A3 | Vignory | 7,3 (vide 6,5) | 3,7 | 3,3 × 9 | imposte 2,5 ; fausse galerie 4,3 ; égouts 7,6 et 12,0 | entrait 12,0 | § 8.1.1-2 |
| A4 | Caen, XIe s. | vide 10,4 | 4,6 | 5,8 | impostes 5,2 et 12,2 ; tribune 8,4 ; coursière 16,3 | mur 21,8 | § 13.1, 13.5 |
| A5 | Le Mans | – | – | 5,25 | imposte 5,2 ; bandeau 8,0 ; fenêtres 11,6 à 14,3 | mur 15,5 | § 12.1 |
| B1 | Avignon | vide 11,0 | – | 6,45 × 6 | mur 0,9 ; contrefort 3,0 × 2,45 ; imposte **absente** | – | § 13.2 |
| B2 | Fontevrault | vide 14,5 | – | 13 × 4 | imposte 7,7 ; calotte à 15,0, ⌀ 10,75 | 20,3 | § 8.1.3 |
| C1 | Saint-Savin | 6,7-7,4 | 4,7 | 4,6 × 9 | imposte 10,7 ; clef de bas-côté 12,7 ; naissance 13,9 | 16,7 | § 8.1.1-2 |
| C1 | Vieux-Parthenay | ≈ 6 | ≈ 4,6 | – | mur extérieur 11,8 ; naissance 12,5-12,8 ; faîte 17,4 | 16 | § 7.2 (largeurs indicatives) |
| C2 | Notre-Dame-du-Port | 6,5-7,2 | 3,1 | 4,7 × 5 | imposte 7,7 ; tribune 10,2 ; naissance 14,8 | 18,0 | § 8.1.1-2 |
| C3 | Châtel-Montagne | 5,5 | 3,1 | 3,85 | imposte 4,1 ; triforium 6,25-8,0 ; naissance 9,6 | 12,6 | § 13.4 |
| C5 | Autun | 10,0 | 4,6 | 4,65 × 7 | imposte 6,9 ; triforium 10,7-13,1 ; naissance 16,2 | 22,2 | § 8.1.1-2 |
| C6 | Obazine | 9,2 | 4,45 | 7,1 | imposte 11,1 (transept) ; coupole 21,8 | 16,9 | § 14.2 |
| D1 | Vézelay | 10,6 | 6-7, de l'axe des piles au nu extérieur | 6,1 | impostes 4,9 et 12,7 ; fenêtres 11,7-15,4 | 18,0 | § 7.2, 12.1 |
| D2 | Worms | 10,4 R[D] | 4,9 | double 10,4 | impostes 8,35 et 15,6 | 22,7 | § 12.1 |
| E1 | Montmajour | carré 4,9 | 4 absides ⌀ 4,1 | – | imposte 5,5 ; arcs 7,7 | 11,8 | § 15.2 |

Règles pour les cotes manquantes : clef = 2,8 × vide de la nef en berceau, entrait = 1,8 × vide en charpente ; nef à
bas-côtés de 11 m entre axes au plus R[T] ; transept long de 1,7 à 2,1 fois le corps de nef ; croisée carrée (R § 8.1.2, 14.1, 14.2).

## 4. Ce que le code sait faire

### 4.1 Les deux grammaires existantes

Réglages essayés avec `cgarchi-cli` Release du 2026-12-31 [M] :

| Essai | Résultat |
|---|---|
| A1 : décor, tympan et colonnettes retirés, sans clocher | construit |
| A2 : aux défauts | construit |
| Gabarit de Vignory (nef 6,5, 9 travées de 3,3, mur 12) avec le mur de bas-côté relevé, 7,6 m | **refusé** (`appuiHaut`) |
| Le même, mur de bas-côté à 6 m, fenêtres hautes à 9 m et moins élancées (2 au lieu de 2,4) | construit, sans la fausse tribune |
| Gabarit de Saint-Remi (travée 5,2, mur 25) | construit, sans la tribune |
| Gabarit du Mans (travée 5,25, mur 15,5) | construit, sans arcs diaphragmes ni voûtes |

Limites relevées :
- **Pente unique** pour la nef et les bas-côtés : c'est ce que Vignory contredit, avec 44° et 16°. Deux pentes sont à
  prévoir dès A3.
- Piles carrées toutes semblables : ni colonnes, ni alternance.
- Ni transept, ni tour de croisée, ni crypte, ni porche ; un clocher à l'ouest pour A1 seulement.
- `roman.abside` et `roman.couronnement` sont sur l'axe de la nef et tournés vers l'est [V] : pas d'absidioles.

### 4.2 Voûtes : essai

Une grammaire d'essai, `uses roman` et `uses gothique`, a produit six pièces [M] :

| Pièce | Terminal | Arêtes ouvertes |
|---|---|---|
| Berceau plein cintre | `roman.prisme` | 0 |
| Berceau brisé | `roman.prisme` | 0 |
| Demi-berceau | `roman.prisme` | 0 |
| Berceau transversal | `gothique.dalle ("nord")` | 0 |
| Calotte hémisphérique | `roman.tournee` | 0 |
| Cône de clocher | `roman.tournee` | 0 |

- Volumes du berceau et de la calotte : à 0,3 et 0,2 % de la valeur exacte, écart dû aux facettes.
- `gothique.dalle` lève au passage le manque d'un prisme d'axe Y, donc celui des **toits et berceaux de transept**.
- Le langage n'a que `min max floor round sqrt` [V]. L'essai calcule le sinus par une série dans un `let` ; un terminal
  `roman.berceau` serait plus lisible, et séparerait la matière de l'intrados de celle du dos.
- **Non essayé** : raccord aux murs, faces coplanaires, UV, impression 3D [H].

### 4.3 Briques à ajouter

| Brique | Existant | À faire | Types servis |
|---|---|---|---|
| Berceaux, doubleaux | terminaux actuels (§ 4.2) | règles de grammaire | B1, C1 à C7 |
| **Voûte d'arêtes** | aucune ; `gothique.voute` exige des ogives, et n'est pas commitée | **terminal C++** | A4, A5, C1 à C3, C5, C7, D1, D2 |
| **Pendentifs, trompes** | calotte seule | **terminal C++** | B2, D3, E1, et toute croisée de nef voûtée |
| **Abside à un axe et un azimut quelconques** | axe et est seulement | clés facultatives | absidioles, transepts, chapelles rayonnantes, E1 |
| Déambulatoire | aucun | voûte annulaire à pénétrations ; la brique la plus difficile | grands C1, C2, C5 |
| Transept | murs aux quatre faces, dalle d'axe Y | règles, et noues des toits [H] | abbatiales, A4, C2, C5, C6 |
| Tour de croisée | murs et pyramide de A1 ; octogone par `gothique.dalle ("pan")` [H] | règles | A4, C2, C5, C6 |
| Piles à colonnes | `gothique.pile` (cantonnée), `roman.tournee`, `roman.chapiteau` | noyau carré ou cruciforme | tous sauf A1, A2, B1, E1 |
| Arc brisé | `gothique.dalle` ; `roman.mur` : plein cintre seulement [V] | choisir l'un des deux pour les murs | B1, C4 à C6 |
| Baies géminées, triforium | `gothique.dalle` à plusieurs baies [H] | règles | A3, A4, C2, C3, C5 |
| Galerie naine, bandes lombardes | aucune | cotes absentes de R | D2 |

## 5. Règles à respecter dans tous les types

Ces règles écartent des combinaisons que les réglages permettraient (R § 0.4) :

- **Pas d'arc-boutant.** Ceux de Vézelay et d'Autun sont des reprises R[T].
- **Arc brisé** : jamais avant la fin du XIe s., jamais en Normandie ni sur le Rhin ; en Bourgogne, voûtes et grandes
  arcades seulement, fenêtres et portes en plein cintre R[T].
- **Croisée** : une coupole dès que la nef est voûtée, sur pendentifs sphériques au Périgord, sur trompes ailleurs R[T].
  Exceptions citées : Saint-Savin (voûte d'arêtes), Obazine et la région d'Arles (pendentifs).
- **Fenêtres hautes** : aucune en C1 et C2 ; en C5, une seule ouverte par travée R[T].
- **Toiture** : tuiles directement sur la voûte en Auvergne et en Provence, charpente au-dessus ailleurs R[T]. Pignons sans croupe R[T].
- **Façade** : section transversale des nefs R[T].
- **Chevet** : déambulatoire courant en Auvergne, Poitou et Bourgogne, absent en Normandie jusque vers 1150 R[T].
- **Clocher** : à tirer de la province (R § 9.2, 9.5), avec une certaine liberté : R le dit « édifice à part ».

Chevet, clocher, porche, crypte et transept sont donc des **options communes**, pas des types.

## 6. Ordre conseillé

| Étape | Contenu | Types obtenus | Pourquoi à ce rang |
|---|---|---|---|
| 1, **livrée** | Grammaire neuve « nef voûtée » (`romanesque_vaulted_implementation.md`) : berceau brisé ou non, bas-côtés en demi-berceaux, toit unique, une abside | C1 (Vieux-Parthenay) ; C4 avec des hauteurs inventées, non fait | aucun terminal C++ ajouté, une clé facultative pour les textures ; pose la coupe commune à toute la famille C |
| 2 | Terminal de voûte d'arêtes | C1 (Saint-Savin), D1 | brique qui sert le plus de types : 9 |
| 3 | Tribune, triforium, fenêtres hautes | C2, C3, C5 en version sans transept | seulement des règles et des options |
| 4 | Pendentifs et trompes ; abside à un axe et un azimut quelconques | B2, E1 | B2 et E1 n'ont besoin ni de tribune ni de voûte d'arêtes |
| 5 | Transept, croisée, tour | C2, C5, C6 complets | dépend de 3 et 4 |
| 6 | Déambulatoire à chapelles rayonnantes | grandes abbatiales | risque le plus fort |

À part, sans dépendance : **A3**, extension de la basilique (deux pentes, second rang de baies). A4, A5 et D2 viennent
après l'étape 2.

**Ce qui réfuterait cet ordre** : si le raccord entre demi-berceau, mur et toit ne se fait pas sans faces superposées avec
les terminaux actuels, l'étape 1 demande elle aussi du C++, et la voûte d'arêtes peut passer devant.

**Une seule grammaire pour la famille C ?** R § 7.2 traite arêtes, demi-berceaux, ou les deux superposés comme trois variantes d'une même
famille R[D]. L'avantage est d'écrire une fois les contraintes de la coupe, le langage n'ayant pas d'inclusion. Le risque est
un formulaire aux réglages sans effet selon le type ; des préréglages nommés (« Poitou », « Auvergne », « Bourgogne ») le
limitent. À trancher avant l'étape 1.

## 7. Réserves

- **Contradictions de R** à trancher avant de coder le type concerné :
  - comble de Saint-Savin, faîte à 22,7 m (Viollet-le-Duc) ou 17,6 m (Choisy) ;
  - coupoles du Puy et de Saint-Hilaire, sur pendentifs ou sur trompes ;
  - Nevers, avec ou sans fenêtres hautes ; Châtel-Montagne, sans ambiguïté, est un meilleur modèle pour C3 ;
  - absides de Provence, rondes ou polygonales.
- Presque toutes les cotes viennent d'**un seul édifice par type**, lu sur de petites gravures. Les domaines des réglages
  seront des conventions à inscrire au registre.
- Vieux-Parthenay, modèle de l'étape 1, a des hauteurs R[F] mais des largeurs seulement indicatives, et pas de travée.
- Les gravures n'ont pas été relues ; seul R l'a été, pour les § 0, 1, 7.2 et 7.3, et par extraits pour les § 7.0 et 8 à 17. Les § 2 à 5, 7.1 et 7.4 n'ont pas
  été lus, ni le § 6 hors du plan cistercien.
- La voûte d'ogives gothique, terminée dans l'arbre de travail principal, n'est pas dans ce worktree. Sa méthode peut
  inspirer la voûte d'arêtes ; son code n'a pas été évalué pour cela.
