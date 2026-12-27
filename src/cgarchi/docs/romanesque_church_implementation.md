# Petite église romane : contrat, conventions, contrôles

Grammaire `romanesque-church/v2` (`data/grammar_romanesque_church.grammar`), bibliothèque `roman`
(`shape_grammar_roman.h`), murs percés (`romanesque_wall.h`), forme « Romanesque Church » du catalogue
(`parameterized_romanesque_church.h`, `shape.romanesque.church`), page `maker/web/church.html`.

Source : `C:\home\doc\papers\Architecture\Roman\README.md`, noté **R** ; statuts de R : [T] dit par le texte, [F] lu sur
une gravure (± 5 à 10 %), [D] déduit. Statuts des résultats de ce document : [M] mesuré, [H] hypothèse.

## 1. Contrat

Une église rurale à nef unique, sous toit à deux versants, à abside semi-circulaire, dans l'esprit des XIe-XIIe s. ;
elle ne reproduit aucun édifice. Elle comprend une dalle de sol, quatre murs de nef creux percés de fenêtres
ébrasées, un portail ouest à ressauts, un arc triomphal, une abside voûtée en cul-de-four sous un demi-cône de toit,
des contreforts plats et un clocher au choix : clocher-mur (défaut), tour carrée à l'ouest, ou aucun.

- Chaque pièce est un volume fermé, à normales sortantes. Les pièces se touchent par des faces opposées ou se
  pénètrent franchement ; elles ne sont pas fusionnées.
- Aucune paire de pièces ne montre deux faces coplanaires superposées tournées du même côté.
- Une combinaison impossible est refusée par une contrainte (`require`) qui nomme le paramètre et le motif. Dans tout
  le domaine des réglages, le résultat est un maillage fermé ou un tel refus.
- Hors du lot : bas-côtés, transept, voûte de nef, coupole, tour de croisée, sculpture, fermes de charpente, matériaux.

## 2. Repère, pièces

+X à l'est (chevet), +Y au nord, Z vertical, sol à z = 0, origine au centre de la nef dans œuvre, mètres.

Ordre des pièces : sol ; murs sud, nord, ouest, est ; mur de l'abside ; couronnement (cul-de-four et toit) ;
contreforts, par paires sud-nord d'ouest en est ; toit de la nef ; clocher (couverture du clocher-mur, ou quatre murs et
pyramide de la tour).

| Clocher | Pièces | Faces | Sommets | Encombrement x × y × z (m) |
|---|---|---|---|---|
| `mur` | 19 | 7 114 | 3 567 | −8,40..11,55 × ±4,40 × −0,20..11,29 |
| `tour` | 23 | 8 044 | | −12,65..11,55 × ±4,40 × −0,20..11,64 |
| `aucun` | 18 | 6 854 | | −8,40..11,55 × ±4,40 × −0,20..7,76 |

(aux défauts, [M])

## 3. Plan et coupe cotés, valeurs par défaut

Plan (x vers la droite, y vers le haut) :

```
 x : -7,9 -7,0                                       7,0  7,9            11,05
       |   |                                          |    |               |
       +-[]+--------[]--------[]--------[]----------+-[]+              y = +3,9
       |   +----==------==--------==--------==------+   |___
       | O |                                        |    ___`.          y = +3,15
 ----->|   |        nef 14,0 x 6,0 dans oeuvre       arc    \ \
portail|   |        4 travees de 3,5                 4,0  abside == axe  y = 0
 1,5   | O |                                        |     _ / /
       |   +----==------==--------==--------==------+   |___,'          y = -3,15
       +-[]+--------[]--------[]--------[]----------+-[]+              y = -3,9

 == fenetre, jour 0,50, ebrase a 0,85      [] contrefort 0,60 x 0,30
 abside : rayons 2,25 et 3,15, centre (7,9 ; 0), fenetres a -45, 0 et 45 degres
```

Coupe longitudinale, cotes z :

| Cote | Valeur | Formule |
|---|---|---|
| Dessous de dalle | −0,20 | |
| Appui des fenêtres de nef, dehors / dedans | 3,00 / 2,825 | `appui`, moins l'élargissement `fenetre × (ebrasement − 1) / 2` |
| Sommet du jour, dehors / dedans | 4,20 / 4,375 | `appui + elancement × fenetre` |
| Sommet du passage du portail / de l'arc extérieur | 3,00 / 3,44 | `2 × portail` / + `ressauts × 0,22` |
| Appui de la fenêtre de façade | 4,015 | arc extérieur + 0,40 + élargissement |
| Appui des fenêtres d'abside | 1,925 | naissance − 0,30 − élargissement − hauteur du jour |
| Naissance du cul-de-four et de l'arc triomphal | 3,60 | `hauteurAbside` |
| Clef de l'arc triomphal / du cul-de-four | 5,60 / 5,85 | naissance + rayon |
| Sommet du toit de l'abside | 6,32 | naissance + `r √(1 + pente²)` + 0,30 |
| Dessus des murs, au nu extérieur / intérieur | 6,00 / 6,36 | `hauteur`, + `epaisseur × pente` |
| Faîte, dessous / dessus de la couverture | 7,56 / 7,76 | `hauteur + (largeur / 2 + epaisseur) × pente`, + 0,20 |
| Appui des baies de cloches | 8,11 | faîte + 0,35 |
| Sommet des baies de cloches | 10,27 | + `2,7 × baie` |
| Épaules du clocher | 10,52 | + 0,25 |

Largeurs : clocher-mur 3,25 (deux baies de 0,80, trumeau de 0,45, 1,20 en tout pour les bords) ; tour 4,25 de côté.

## 4. Registre des conventions

### 4.1 Valeurs appuyées par une source

| N° | Valeur | Source |
|---|---|---|
| RM-1 | Plan : salle rectangulaire et abside semi-circulaire en cul-de-four, nef sous charpente ; abside en demi-cylindre au dehors | R § 0.1, § 1 [T] (VLD V, ÉGLISE ; Choisy II, p. 231) |
| RM-2 | Pente 0,4 (21,8°), dans l'intervalle 18 à 26° de la tuile creuse, soit 0,32 à 0,49 | R § 0.3 [F] (Choisy II, p. 162-163, fig. 4 et 17) |
| RM-3 | Contreforts plats, larges de 0,6 m, de faible saillie, sans retraite | R § 0.3 [F] pour la largeur (Choisy II, p. 171, fig. 9) ; R § 7 [T] pour la forme (p. 159) |
| RM-4 | Fenêtres en plein cintre, ébrasées vers l'intérieur : ×1,7, dans ×1,5 à ×1,9 | R § 0.3 et § 2 [T] pour la forme, [F] pour l'ébrasement (VLD V, FENÊTRE, fig. 1-2) |
| RM-4a | Baies de cloches 2,7 fois plus hautes que larges | R § 2 [F] (VLD V, FENÊTRE, fig. 9, clochers de Spire) : rapport de fenêtres d'un autre type de clocher |
| RM-4b | Clocher-mur : pignon percé de baies, deux par défaut | R § 7 [T] (Choisy II, école toulousaine, clocher H ; deux baies sur le dessin [F]) |

### 4.2 Conventions sans source

| N° | Convention |
|---|---|
| RM-5 | Nef de 6 × 14 m dans œuvre, 4 travées, une fenêtre par travée de chaque côté |
| RM-6 | Murs de 0,9 m, tous de même épaisseur, hauts de 6 m au nu extérieur. R donne 0,85 à 1,15 m sur d'autres édifices |
| RM-7 | Couverture lisse, 0,20 m d'épaisseur verticale ; débords : 0,40 m à l'égout, 0,25 m sur un pignon, 0,30 m à l'abside |
| RM-8 | Abside de 4,5 m de diamètre, naissance à 3,6 m ; même pente que la nef ; sommet du toit à 0,30 m au-dessus de la tangente au cul-de-four. Arc triomphal concentrique au cul-de-four, en retrait de 0,25 m |
| RM-9 | Fenêtres : jour de 0,5 m, 2,4 fois plus haut que large : un choix, un peu au-dessus des rapports lus sur des fenêtres d'église, 2,1 à Vézelay et 2,3 au Puy [F] (VLD V, FENÊTRE, fig. 6 et 8) ; appui à 3 m ; partie droite sur 0,30 de l'épaisseur (R lit 0,43 sur une figure sans échelle) ; appui intérieur abaissé de l'élargissement latéral. À l'abside : trois fenêtres du même modèle, au pas de 180° / (n + 1), sommet de l'ébrasement à 0,30 m sous la naissance |
| RM-10 | Portail : passage de 1,5 m, deux fois plus haut que large ; deux ressauts de 0,22 m en largeur et en profondeur ; pas de vantail, de colonnette ni de tympan |
| RM-11 | Fenêtre de façade du modèle de la nef, 0,40 m au-dessus de l'arc extérieur du portail |
| RM-12 | Contreforts saillants de 0,30 m, aux séparations de travées et aux quatre angles des murs latéraux, dessus plat à 0,20 m sous le toit ; aucun à l'abside, à la façade ni à la tour |
| RM-13 | Clocher : baies de 0,80 m, trumeau de 0,45 m, appui à 0,35 m au-dessus du faîte, 0,25 m de mur au-dessus des baies. Largeurs déduites : clocher-mur, emprise des baies + 1,20 m ; tour, le plus grand de deux besoins, baies (ou portail et fenêtre) entre les murs latéraux + 0,40 m, arc extérieur du portail + 0,80 m. Façade du clocher-mur relevée à 0,15 m au-dessus du toit, sa couverture épaisse de 0,12 m et débordant de 0,15 m ; pyramide de la tour à la pente du toit, débord de 0,30 m, bandeau de 0,15 m |
| RM-14 | Dalle de 0,20 m, au-delà des murs du plus grand de 0,50 m et de la saillie + 0,20 m ; plein minimal de 0,10 m entre une baie et un bord, valeur de construction et non de stabilité |
| RM-15 | Tolérances : une contrainte est satisfaite à 1 µm près ; une tour dont la demi-largeur est à 1 mm au plus de celle de la façade prend celle-ci ; un contrefort saille d'au moins 0,01 m, ou il n'y en a pas |

## 5. Réglages

| Forme | Grammaire | Bornes | Défaut |
|---|---|---|---|
| Width | `largeur` | 3 à 12 m | 6 |
| Length | `longueur` | 5 à 40 m | 14 |
| Wall height | `hauteur` | 3 à 14 m | 6 |
| Bays | `travees` | 1 à 10 | 4 |
| Wall thickness | `epaisseur` | 0,5 à 2 m | 0,9 |
| Roof slope | `pente` | 0,2 à 1,2 | 0,4 |
| Apse diameter | `abside` | 2 à 10 m | 4,5 |
| Apse height | `hauteurAbside` | 1,5 à 10 m | 3,6 |
| Apse windows | `fenetresAbside` | 0 à 3 | 3 |
| Window width | `fenetre` | 0,15 à 2 m | 0,5 |
| Window ratio | `elancement` | 1 à 4 | 2,4 |
| Window sill | `appui` | 0,5 à 12 m | 3 |
| Window splay | `ebrasement` | 1 à 2,5 | 1,7 |
| Facade window | `fenetreFacade` | `oui`, `non` | `oui` |
| Portal width | `portail` | 0,8 à 4 m | 1,5 |
| Portal orders | `ressauts` | 0 à 3 | 2 |
| Buttress projection | `saillie` | 0 : aucun, ou 0,01 à 1 m | 0,3 |
| Belfry | `clocher` | `mur`, `tour`, `aucun` | `mur` |
| Bell openings | `baies` | 1 à 3 | 2 |
| Bell opening width | `baie` | 0,3 à 2 m | 0,8 |
| Belfry width | `largeurClocher` | 0 à 12 m, 0 : déduite | 0 |
| Segments | `segments` | 32 à 512, au multiple de 8 supérieur | 96 |

Un réel non fini reprend son défaut, une valeur hors bornes est ramenée à la borne ; une saillie
entre 0 et 0,01 m est portée à 0,01 m par la forme (le curseur de la page avance de 5 mm) et refusée par la grammaire. Un refus vide le maillage ;
`LastError ()` en donne « catégorie (sujet) : message ».

## 6. Contrôles

`test/tu_cgarchi_romanesque_wall.cpp` (7 tests), `test/tu_cgarchi_romanesque_church.cpp` (17 tests),
`cgarchi-cli/tests/check_romanesque_church_commands.py` (7 contrôles, hors CI).

- Fermeture : chaque arête orientée portée une fois et son opposée une fois ; volume positif ; aucun triangle de hauteur
  inférieure à 0,01 mm (0,001 mm dans le balayage, sur ses tirages seulement : voir § 7) ; le contrôle est vu en échec sur des pièces cassées.
- Volume analytique des murs droits percés ; volume exact du mur d'abside sans fenêtre, encadré avec fenêtres.
- Cotes par défaut et effet de chacun des 22 réglages, mesurés sur les sommets.
- Tour de la largeur exacte de la façade : tous les couples largeur et épaisseur au dixième de mètre ; limites exactes
  de l'abside et du clocher-mur, valeurs presque nulles, saillies de tous les pas du curseur.
- Symétrie nord-sud, murs au contact du dessous du toit sans le traverser, faces coplanaires superposées.
- Un refus par contrainte de la grammaire (21), sujet et motif compris.
- Balayage : bornes de chaque réglage pour les trois clochers, puis 1 500 tirages à graine fixe ; 437 maillages, tous
  fermés, 1 183 refus, tous des contraintes de la grammaire [M].

## 7. Limites

- Les pièces ne sont pas fusionnées : l'union n'est pas un volume unique, ce qu'un logiciel d'impression doit faire.
- Le mur de l'abside et le couronnement n'ont pas les mêmes facettes au droit des fenêtres : à leur joint, l'écart
  est d'une flèche de facette au plus (rayon 3,15 m : 1,7 mm à 96 segments, 15 mm à 32).
- Hors des tirages du balayage, un triangle de 0,2 à 0,7 µm de haut peut subsister dans la face cachée du couronnement,
  contre le mur de l'abside ou le pignon est : 2 cas sur 44 110 maillages d'une relecture [relecteur, non reproduit
  ici]. Le volume reste fermé.
- Pas de charpente, de plancher de cloches, de cloches, de vantaux ni de vitrages ; la pyramide de la tour est pleine.
- Le plein minimal de 0,10 m est géométrique : un réglage admis n'est pas forcément constructible ni vraisemblable.
- La pente vaut pour tous les toits ; au-dessus de 0,49 elle sort du domaine de la tuile creuse de R.
- `baies`, `baie` et `largeurClocher` sont sans effet si `clocher = aucun`.
- Exactitude sous GCC (contraction FMA) : les tests comparent à tolérance ; non lancés sous GCC [H].

## 8. À reporter dans debt_cgarchi.md

À numéroter à la suite des entrées du registre de dette :

- conventions RM-5 à RM-15 sans source : à confronter à un relevé d'église rurale romane ;
- rapport des baies de cloches (RM-4a) repris de clochers rhénans, faute de mesure d'un clocher-mur ;
- joint du mur d'abside et du couronnement à facettes différentes (§ 7) ;
- `check_romanesque_church_commands.py` n'est lancé par aucun job de la CI, comme les autres `check_*.py` ;
- intérieur sans charpente et tour sans plancher (§ 7).

## 9. Journal

- **2026-12-27** — Première version : mur percé, nef, abside, clochers, catalogue, CLI, page. Choix du plan retenus :
  clocher-mur par défaut, intérieur complet, toit de tuiles peu pentu, dimensions du plan. 22 réglages au lieu des 15
  environ prévus.
- **2026-12-27** — Trouvé par le balayage : `fenetreFacade = non` échouait en catégorie `evaluation`, une liste de
  points vide n'étant pas admise par le langage. Le terminal `roman.mur` a reçu `nombreFenetres`.
- **2026-12-27** — Mutations volontaires, sources restaurées et comparées à l'octet : 13 essayées, 11 rouges au premier
  passage. Deux survivaient (jambages de l'abside sans arc sinus ; distance minimale entre deux baies ignorée) : test
  `an_apse_window_keeps_its_width_on_both_faces` et cas à 0,05 mm ajoutés, puis les deux rouges. Les autres : sens des
  triangles, appui intérieur, réel non fini, mur nord décalé, toit dans le clocher-mur, mur traversant le toit,
  contrefort dans le mur, deux contraintes desserrées, fenêtre de façade toujours percée, défaut changé.
- **2026-12-27** — Relecture. Tour aussi large que la façade : l'arrondi décidait du refus ou d'une dalle à triangles nuls ;
  tolérance `affleurement`, commune à la grammaire et à `roman.sol`. La même fragilité touchait les limites exactes des
  autres contraintes (vue sur l'abside ou le clocher-mur) : tolérance `arrondi` sur chacune. Saillie presque nulle : minimum de
  0,01 m. Tests vus rouges avant correction. RM-4 citait les fig. 1-2 pour le rapport des fenêtres : il passe en RM-9,
  comme choix.
