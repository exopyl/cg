# cgarchi

Bibliothèque statique d'architecture (`cg::cgarchi`), C++17, au-dessus de `cgmesh`. Tout son code est dans
`namespace cgarchi`.

## Responsabilité

Ce qui appartient au module : la géométrie spécialisée, les composants architecturaux, leur construction, leurs
catalogues et leur sérialisation.

- **gothique** : remplage 2D (`architecture_gothic_2d`), région de pierre (`architecture_gothic_region`), fenêtre
  paramétrée et son JSON v2 (`parameterized_gothic*`, `schemas/`), fusion des barres de moulure (`bar_fusion*`),
  contrôle d'impression (`CheckGothicPrint`, `gothic_print_json`), microarchitecture (`gothic_microarchitecture*`) ;
- **classique** : les cinq ordres d'après cinq sources, Vignole, Vitruve, Serlio, Palladio et Scamozzi
  (`classical_*`, `parameterized_classical` ; `classical::OrderSource`, Vignole par défaut), dont les données
  `data/<source>_cinq_ordres.json` sont embarquées dans le binaire à la construction (`CMakeLists.txt:16-47`) ; la
  colonne est dérivée par la grammaire `.grammar` `colonne-cinq-ordres/v2` (`data/grammar_column_orders.grammar`,
  bibliothèque `colonne`, `shape_grammar_column.h`), embarquée de même, pour toutes les sources ; hors Vignole,
  une configuration absente des données (bloc en lacune, ordre absent) est refusée en la nommant, sans repli sur
  Vignole, et la colonnade n'est pas disponible ; et les
  ornements sculptés du chapiteau corinthien (`classical_acanthus` : feuilles d'acanthe des rangs F et E en un
  maillage à plages de pièces ; cotes lues et instruments de mesure dans `classical_acanthus_detail.h`) ;
- **temple** : implantation des axes d'un péristyle, sans maillage, en unités de l'appelant (`classical_peristyle`) ;
- **dorique grec** : une colonne sans base, à entasis, cannelures à arête vive et chapiteau à gorgerin cannelé et rainure, annelets en gradins, échine en droite et lèvre, et abaque, en unités de l'appelant ; réglages en valeur et fonctions pures, sans adaptateur ni catalogue (`classical_greek_doric_column`) ;
- **krépis** : degrés rectangulaires sous le stylobate, placés puis maillés par `extrudeToMesh`, en unités de l'appelant ; réglages en valeur et fonctions pures, sans adaptateur ni catalogue (`classical_krepis`) ;
- **assemblage du temple** : krépis et péristyle de colonnes doriques grecques, deux jeux de réglages de colonne (courante, angle), contraction d'angle donnée, placements, adresses, refus des contacts et maillage assemblé en un bloc, en unités de l'appelant ; réglages en valeur et fonctions pures, sans adaptateur ni catalogue (`classical_temple`) ;
- **entablement grec** : partitions 1D (`classical_partition`) ; anneau balayé le long du rectangle des axes, section en bandes à faces verticales ou inclinées, frise monotriglyphe (un triglyphe sur chaque axe et au milieu de chaque travée, demi-métope d'angle provisoire), triglyphes en prismes posés au nu des métopes ; optionnel dans le temple (`classical_greek_entablature`) ;
- **cella grecque** : distyle in antis, toichobate, sol du naos en remplissage plein, murs longs, mur de refend avant percé de la porte et échancré du seuil, mur de refend arrière, seuil, antes, architrave et frise lisses des porches, en prismes fermés sans moulure, positions déduites de longueurs de segments ; colonnes des porches placées, maillées par le temple ; optionnelle dans le temple, après le comble, refusée avec un raffinement (`classical_greek_cella` ; registre CE-1 à CE-13) ;
- **intérieur du naos grec** : colonnade dorique à deux étages en Π ouvert vers l'avant (colonnes du péristyle réduites, chapiteaux à l'abaque et à la hauteur donnés), épistyles et corniche intérieure en prismes en Π à onglets, assise XVII en anneau de 4 prismes dans l'épaisseur des murs, poche du comble ; positions déduites de longueurs depuis les nus du naos ; optionnel dans le temple, demande une cella, après les colonnes des porches, refusé avec un raffinement (`classical_greek_naos_interior` ; prismes partagés avec la cella, `classical_greek_prism_detail.h` ; registre CE-14 à CE-22) ;
- **couronnement de la cella grecque** : assise XVII extérieure (épicranitis des murs longs, face intérieure des murs des porches, assise des murs de refend côté porche, couronnement de la frise des porches), dessus commun, en corps lisses et bandes moulurées au profil bande-filet-listel, à onglets aux angles rentrants (`detail::StripMesh`) ; prolongement est de l'architrave, de la frise et du couronnement des porches jusqu'à la face intérieure de l'entablement du péristyle ; optionnels dans le temple, après les colonnes de l'intérieur, le couronnement demande une cella, le prolongement le couronnement et l'entablement, refusés avec un raffinement (`classical_greek_cella_crown` ; registre CE-23 à CE-31) ;
- **plafonds du péristyle grec** : ptéron est (poutres parallèles à l'axe sur le couronnement, corniche à anthémion et bandeau en blocs rectangulaires entre les poutres et au porche ouest, dalles à caissons entre les poutres), ptérons nord et sud (poutres transversales de la face intérieure de l'épicranitis à un jeu de la face intérieure de l'entablement du flanc, en console, dalles à caissons entre leurs faces) ; dalles en solides de grille (`detail::GridSolidMesh`), caissons à deux ressauts ; comble évidé de poches multiples, en tranches le long de Y (`BuildGreekPedimentPieceMeshes` : sans poche, le prisme ; une poche, le comble à poche ; plusieurs, les tranches, sans face entre deux tranches voisines : leur réunion est fermée) ; optionnels dans le temple, après le prolongement est, le plafond est demande le prolongement, ceux des flancs le plafond est, refusés avec un raffinement, gardes nommées contre les pans du comble (`classical_greek_ceiling` ; registre CE-32 à CE-53) ;
- **cella grecque généralisée** : plan en prismes fermés, n degrés empilés sur le stylobate, murs latéraux parallèles, murs transversaux ordonnés pleins ou percés d'une porte centrée, salles dont une longueur est déduite de la chaîne, antes facultatives contre le mur, positions déduites de longueurs de segments, en unités de l'appelant ; module distinct de la cella in antis, exclusif d'elle dans le temple, refusé avec un raffinement (`classical_greek_cella_plan` ; registre CG-1 à CG-8) ;
- **porches prostyles grecs** : sur un plan généralisé à antes, une rangée de colonnes doriques devant les antes de chaque bout (une colonne par porche, intervalles d'extrémité et courant), architrave en Π de la poutre de façade et de deux retours jusqu'aux antes, sans frise ni corniche ; colonnes placées, maillées par le temple ; optionnels dans le temple, demandent le plan généralisé, refusés avec un raffinement (`classical_greek_prostyle_porches` ; registre CG-9 à CG-13) ;
- **frise continue de la cella grecque** : sur le plan généralisé et ses porches prostyles, assise d'architrave des murs longs, frise et thranos sur le pourtour (poutres de façade, retours, flancs), 18 boîtes, et les murs transversaux élevés du dessus des murs au dessus du thranos, une boîte par mur (PA-42) ; optionnelle dans le temple, après les colonnes des porches, demande les porches, refusée avec un raffinement, dessus du thranos sous celui de l'entablement (`classical_greek_cella_frieze` ; registre CG-16) ;
- **colonnade intérieure du naos de la cella généralisée** : sur le naos d'un plan généralisé, deux étages de colonnes doriques en Π ouvert vers l'avant aux mêmes axes (flancs : compte, premier axe depuis le nu du mur avant, entraxe moyen, entraxe du bout arrière ; fond : compte, entraxe moyen, bouts déduits de l'écart des flancs), architrave intermédiaire, architrave supérieure et thranos facultatif en prismes en Π à onglets (`detail::PiPrisms`, partagé avec l'intérieur du naos) ; colonnes placées, non maillées par le module ; gardes strictes contre les murs, entre voisines et pour le pied supérieur sur l'architrave intermédiaire ; optionnelle dans le temple, en dernier après la frise (pièces, puis colonnes de l'étage inférieur, puis de l'étage supérieur, maillées sur le tour de chaque étage), demande la cella généralisée, exclut l'intérieur de la cella in antis, refusée avec un raffinement, dessus (thranos, ou architrave supérieure sans lui) strictement sous celui de l'entablement et, sans la frise de la cella qui élève les murs transversaux, strictement sous celui des murs (`classical_greek_naos_colonnade` ; registre CG-18, CG-19) ;
- **plafonds des ptéra de la cella généralisée** : entre la face intérieure de l'anneau et le thranos de la frise de la cella, sur chaque ptéron de façade, des poutres d'entraxe uniforme centrées sur l'axe (nombre par ptéron, entraxe, section, longueur depuis la face de l'anneau), deux blocs intermédiaires par travée (l'un contre l'anneau, l'autre au bout des poutres, longueur entre faces des poutres) et, par travée, un solide de dalles à caissons posé sur les poutres (longueur centrée sur la travée, dalles de bout jusqu'à l'anneau ; en travers, de l'anneau vers le porche, la somme des largeurs extérieure, médiane et intérieure, joints non modélisés, dalle intérieure propre au ptéron avant ; grille de caissons à ouverture et fond carrés, marge en longueur, rangs par dalle et colonnes en travers, profondeur ; maillage de la grille des plafonds des flancs) ; pied des poutres à la cote du dessus du thranos ; ptéra nord et sud facultatifs, des bouts des poutres des ptéra est et ouest à l'autre : par flanc, un bloc continu au nu extérieur du mur latéral (largeur, hauteur) et un solide de dalles-poutres à caissons, du nu intérieur du bloc à l'anneau, posé sur le bloc (pas visé, ramené à un nombre entier de dalles-poutres ; épaisseur ; caissons au pas uniforme sur la portée libre, un par dalle-poutre en longueur ; joints non modélisés) ; plafonds des porches facultatifs, pronaos et opisthonaos, entre les retours : poutres d'entraxe uniforme centrées sur l'axe et deux demi-poutres en saillie sur la face intérieure des retours, des bouts des poutres des ptéra est et ouest jusque dans le mur transversal du porche (appui en rapport de son épaisseur), dessus strictement sous celui de l'anneau, et une dalle à caissons par travée, d'axe en axe des poutres moins une nervure découverte, du nu du mur à la face intérieure du thranos (grille au pas uniforme sur la dalle, en travers et en long) ; optionnels dans le temple, en dernier après la colonnade du naos, une poche du comble par ptéron, par flanc et par porche (dessus des dalles sous les pans du comble, CE-34 ; les poches des porches contiguës à celles des ptéra est et ouest) ; demandent la frise de la cella et un entablement, excluent le plafond est et les plafonds des flancs de la cella in antis, refusés avec un raffinement (`classical_greek_peristyle_ceiling` ; registre CG-20 à CG-22, CE-55) ;
- **sima rampante** : polygone donné au-dessus du dessus plat de la corniche rampante (u depuis le nu du tympan, h normal à la pente), balayé en Λ comme la corniche, lit au bit près du haut de la corniche, bouts en coupe verticale à x = ±xTop ; deux pièces, Front puis Back, après les autres pièces et avant la couverture des pans ; demande un fronton, refusée avec un raffinement (`classical_greek_roof` ; registre PE7, PE8, CG-23) ;
- **couverture des pans** : une couche par pan, d'épaisseur normale au pan, posée sur le comble au bit près, en onglet au faîte et coupée verticalement à x = ±xTop, ou au dos de la bande d'égout ; couvre-joints en triangle, pliés au faîte, aux joints intérieurs des rangs de tuiles (larges un joint sur `wideCoverEvery`, comptés depuis le milieu) ; pièces après la sima, couches puis couvre-joints par Y croissants ; `GreekRoofTileSettings`, lus du bloc `roof.tiles` par `MonumentRoofTileSettings` ; demande un fronton, refusée avec un raffinement (`classical_greek_roof` ; registre PE9, PA-64 à PA-67, PA-70 à PA-72, CG-24, MO-P14) ;
- **égout** : une bande d'égout par flanc, pentagone extrudé de y = −yT à yT, face dans le plan de l'avant du dessus de l'anneau, posée sur l'anneau et sur le pan du comble jusqu'à son dos, à la profondeur (`back` − `face`) r, dessus à la pente du comble ; la couche et les couvre-joints s'arrêtent à son dos ; antéfixes en boîtes sur le dessus de la bande, au pas des intervalles d'antéfixes, ceux des bouts omis ; pièces après la couverture, bandes puis antéfixes par flanc et Y croissants ; `GreekRoofEavesSettings`, lus du bloc `roof.eaves` par `MonumentRoofEavesSettings` ; demande la couverture des pans (`classical_greek_roof` ; registre PE10, PA-73 à PA-75, CG-25, MO-P15) ;
- **documents des monuments** (`monument/v25`, schéma `schemas/monument-v25.schema`, blocs de partie facultatifs, bloc des raffinements facultatif, cella in antis ou cella généralisée `cellaPlan` exclusives, porches prostyles `prostylePorches` sur la cella généralisée, avec leur frise continue facultative `frieze`, colonnade du naos `naosColonnade` sur la cella généralisée, exclusive de l'intérieur `interior`, à thranos facultatif `thranos`, plafonds des ptéra `ceilings` sur la frise des porches, exclusifs du plafond est et des plafonds des flancs ; statuts « lu », « déduit », « mesuré », « convention », « manquant » et « restitution » ; chaque valeur dans l'unité de sa source, `m`, `mm`, `cm`, `in`, `ft` ou `ft+in` pour une cote en pieds et pouces, convertie en mètres par le lecteur ; valeur provisoire `provisional` d'une longueur manquante) : le temple d'Héphaïstos, `data/temple_hephaistos.json` (krépis, péristyle, colonnes, entablement, fronton, cella, porches, intérieur, épicranitis, prolongement est, plafond est et plafonds des flancs, raffinements du § 8 avec la courbure ouest et l'inclinaison en provisoires ; face intérieure de l'entablement lue, convention EN1 en repli), le temple d'Arès, `data/temple_ares.json` (krépis et péristyle), et le Parthénon, `data/temple_parthenon.json` (krépis, péristyle, colonnes, entablement et fronton, cotes de Penrose en pieds décimaux, rainure de 6,5 mm en anneau écrêté, gouttes des regulae engagées, mutules d'angle arrêtés, section de la corniche rampante en polygone de 28 sommets, sima rampante du bloc `roof` en polygone de 16 sommets, `pediment.sima` en contrôle de sa hauteur, couverture des pans `roof.tiles` (96 rangs par flanc, 95 couvre-joints par pan dont 31 larges), égout `roof.eaves` (bande de 0,5835 de profondeur, 63 antéfixes par flanc) ; cella généralisée `cellaPlan` à deux degrés, trois murs transversaux dont un plein, deux salles et antes, porches prostyles `prostylePorches` de six colonnes à architrave en Π, frise continue de la cella `frieze` : assise des murs longs, frise et thranos lisses, colonnade du naos `naosColonnade` à deux étages, 10 colonnes par flanc et 3 au fond, plafonds des ptéra `ceilings` : 7 poutres par ptéron est et ouest, blocs intermédiaires, dalles à caissons ; ptéra nord et sud, un bloc et un solide de 46 dalles-poutres par flanc ; porches, 7 poutres, 2 demi-poutres et 8 dalles à 2 × 5 caissons par porche) ; valeurs du README de l'utilisateur avec unité, statut, sources et lieu, écrites par `data/<monument>_from_readme.py` (tables du monument) sur le moteur `data/monument_from_readme.py` (lancés à la main, jamais par la construction ; `--check` compare le JSON à la dérivation du README) et embarquées à la construction (`CMakeLists.txt`, liste explicite `CGARCHI_MONUMENTS`) ; lecteur strict à exception (`ParseMonument`, `EmbeddedMonument`, `HephaistosMonument`) et conversion vers `KrepisSettings`, `PeristyleSettings`, les deux `GreekDoricColumnSettings`, `GreekEntablatureSettings` (`MonumentEntablatureSettings`), `GreekPedimentSettings` (`MonumentPedimentSettings`) `TempleSettings` (`MonumentTempleSettings`, temple extérieur du README), `CellaSettings` (`MonumentCellaSettings`), `GreekPorchColumnsSettings` (`MonumentPorchSettings`) `NaosInteriorSettings` (`MonumentInteriorSettings`), `EpicranitisSettings` (`MonumentEpicranitisSettings`), `PorchExtensionSettings` (`MonumentPorchExtensionSettings`), `EastCeilingSettings` (`MonumentEastCeilingSettings`), `FlankCeilingSettings` (`MonumentFlankCeilingSettings`), `CellaPlanSettings` (`MonumentCellaPlanSettings`), `ProstylePorchesSettings` (`MonumentProstylePorchesSettings`, colonnes mises à l'échelle CE-16/17), `NaosColonnadeSettings` (`MonumentNaosColonnadeSettings`, de même), `PteronCeilingSettings` (`MonumentCeilingsSettings`), `GreekSimaSettings` (`MonumentSimaSettings`), `GreekRoofTileSettings` (`MonumentRoofTileSettings`), `GreekRoofEavesSettings` (`MonumentRoofEavesSettings`) et `TempleRefinementSettings` (`MonumentRefinementSettings`, à la demande, posée par l'appelant sur le temple extérieur), façade est du README en façade du temple ; retrait d'une partie (`MonumentWithoutPart`, `MonumentExterior` ; les porches retirés emportent la colonnade du naos qui dépasse le dessus des murs) ; mode partiel (`MissingMonumentKeys`, `BuildMonumentMesh` : seules les parties complètement renseignées sont maillées, avec un rapport par partie (`ReportMonumentParts`), quatorze parties dont la cella, les porches, l'intérieur (celui de la cella in antis ou la colonnade du naos), l'épicranitis, le prolongement est, le plafond est, les plafonds des flancs, les plafonds des ptéra et la couverture, dépendances en table `MonumentPartDependencies` ; registre MO-P1 à MO-P15) (`classical_monument`) ;
- **démonstrations** : `surface_architecture` (arcs échantillonnés, balayage de moulure, `Rosace`, `ArcBrise`, blocs) ;
- **monuments au catalogue** : « Greek Temple » (`parameterized_greek_temple.h`), un monument du dépôt (Héphaïstos,
  Arès, Parthénon) construit par `BuildMonumentMesh` depuis son document embarqué, en millimètres, avec ou sans
  cella et intérieur, uni ou avec un matériau par pierre (`Materials`, `No` par défaut ; `classical_monument_matters.h`,
  registre MT-25 à MT-29) ; construction différée au premier `Regenerate` ; avertit d'un monument partiel et d'un
  maillage lourd (`Warnings ()`) ;
- **tholos au catalogue** : « Tholos » (`parameterized_tholos.h`, `shape.classical.tholos`), temple rond de Vitruve
  dérivé de la grammaire embarquée `tholos/v2` (`data/grammar_tholos.grammar`, bibliothèque `tholos`,
  `shape_grammar_tholos.h`), en mètres ; douze réglages, ceux de la grammaire, de mêmes domaines et de mêmes défauts
  (type, ordre, `d`, colonnes, marches, giron, segments, frise, toiture, référence de la coupole, piédestaux, matériaux ; colonnes et
  giron à 0 : valeur de la fiche pour le type ; réel non fini remis à son défaut) ; chaque réel est écrit par le
  plus court texte `%.<p>g` qui redonne son `float`, d'où, aux défauts, le maillage de `cgarchi-cli grammar
  tholos/v2` au bit près ; un refus de la grammaire rend un maillage vide et `LastError ()` (« catégorie (sujet) :
  message »). Une matière par face au réglage `Materials` = `Yes`, absente par défaut (TH-34 à TH-36) ;
- **matières antiques en couleurs unies** : table commune au temple et à la tholos, noms et teintes
  (`classical_plain_matters.h`) ;
- **église romane au catalogue** : « Romanesque Church » (`parameterized_romanesque_church.h`,
  `shape.romanesque.church`), petite église rurale du Beauvaisis, à nef unique et sanctuaire carré voûté, relevé de deux marches (abside semi-circulaire au réglage `Sanctuary` = `Apse`), dérivée de la grammaire
  embarquée `romanesque-church/v2` (`data/grammar_romanesque_church.grammar`, bibliothèque `roman`,
  `shape_grammar_roman.h`), en mètres ; trente-neuf réglages, ceux de la grammaire, dont la charpente de la nef, les tuiles faîtières et d'arêtier, la flèche de la tour, les contreforts d'angle, le décor de pierre (corniche à petite arcature ou à modillons, bandeaux, encadrements des baies, chaînes d'angle), celui du portail (colonnettes, archivoltes, tympan, avant-corps à pignon), ses vantaux de bois, les vitrages et les cloches ; refus rendus comme ceux de la
  tholos. Une matière par face (`romanesque_materials.h`), sauf au réglage `Materials` = `No` ; le verre est translucide, dans le GLB, dans l'OBJ (`d 0.4` du MTL) et dans `maker`, et opaque dans `sinaia`. Ses murs percés de baies en plein cintre ou en arc brisé, droits ou en demi-cylindre, sont des volumes fermés
  (`romanesque_wall.h`). Conventions, contrôles et limites : `docs/romanesque_church_implementation.md` ;
- **église romane voûtée au catalogue** : « Romanesque Vaulted Church » (`parameterized_romanesque_vaulted.h`,
  `shape.romanesque.vaulted`), église du Poitou à trois nefs : berceau brisé ou en plein cintre, bas-côtés en demi-berceaux ou en voûtes d'arêtes, nef
  sans fenêtres hautes, toit unique, une abside, fenêtres, portail et grandes arcades en plein cintre ou brisés, façade à arcatures (`Facade` = `Plain` : nue), tour à l'ouest et absidioles au bout des bas-côtés en option ; dérivée de la grammaire embarquée `romanesque-vaulted/v2`
  (`data/grammar_romanesque_vaulted.grammar`, bibliothèque `roman`), en mètres ; quarante-cinq réglages, ceux de la grammaire, dont le clocher à cône de pierre ou à toit de tuiles, les corniches,
  les encadrements des fenêtres, les vantaux et les vitrages ; refus et matières comme ceux de l'église. Conventions, contrôles et limites :
  `docs/romanesque_vaulted_implementation.md`, pour le clocher et les finitions `docs/romanesque_vaulted_finishes_belfry.md`, et pour les arcs brisés, la façade poitevine, les absidioles et les voûtes d'arêtes (`romanesque_groin_vault.h`) `docs/romanesque_vaulted_extensions.md` ;
- **église romane de Provence au catalogue** : « Romanesque Provencal Church » (`parameterized_romanesque_provence.h`,
  `shape.romanesque.provence`), d'après Saint-Gabriel près de Tarascon : nef unique, berceau brisé sur doubleaux à ressauts, niches entre les
  pilastres, contreforts, toit de tuiles posé sur la maçonnerie, abside ronde au sol relevé de cinq marches, façade à deux arcs, portail à
  fronton et oculus (`Facade` = `Plain` : mur nu) ; ni charpente, ni clocher ; dérivée de la grammaire embarquée `romanesque-provence/v2`
  (`data/grammar_romanesque_provence.grammar`, bibliothèque `roman`), en mètres ; vingt-cinq réglages ; refus et matières comme ceux de l'église.
  Conventions, contrôles et limites : `docs/romanesque_provence_implementation.md` ;
- **basilique romane au catalogue** : « Romanesque Basilica » (`parameterized_romanesque_basilica.h`,
  `shape.romanesque.basilica`), basilique charpentée du Beauvaisis : nef à grandes arcades et fenêtres hautes, deux bas-côtés sous appentis, une abside relevée de deux marches, dérivée
  de la grammaire embarquée `romanesque-basilica/v2` (`data/grammar_romanesque_basilica.grammar`, même bibliothèque
  `roman`), en mètres ; cinquante-quatre réglages, ceux de la grammaire, dont la charpente, les tuiles faîtières, et, absents par défaut, les colonnes à chapiteau à corbeille ou cubique, le plafond, les cadres des arcades, un transept à croisée avec chœur et absidioles, le décor de pierre, le linteau et le tympan du portail, les vantaux et les vitrages ; refus et matières comme ceux de l'église.
  Conventions, contrôles et limites : `docs/romanesque_basilica_implementation.md`. Région de chaque église romane, ce que les sources en disent et lots à venir : `docs/regional_churches_plan.md`. Des édifices d'autres régions sont des jeux de réglages des pages de `maker` (Santi Apostoli, Paulinzella, Notre-Dame-la-Grande, Saint-Nazaire de Carcassonne), absents de la CLI ; les règles recopiées entre les six grammaires d'églises sont comparées par `cgwasm/tools/check_shared_rules.mjs` ;
- **église gothique au catalogue** : « Gothic Church » (`parameterized_gothic_church.h`, `shape.gothic.church`), gros œuvre, supports, triforium, voûtes d'ogives, remplages et charpentes : grammaire embarquée `gothic-church/v2` (`data/grammar_gothic_church.grammar`,
  bibliothèques `roman` et `gothique`, `shape_grammar_gothic.h`), en mètres ; nef à grandes arcades, bas-côtés sous appentis, abside à cinq pans,
  piles cantonnées, faisceaux de colonnettes, voûtes de la nef, des bas-côtés et de l'abside, arcature du triforium, arcs-boutants, toits d'ardoise, fenêtres à deux ou quatre lancettes et œil rond, ou à une lancette simple, vitrages en option, charpentes de la nef, de l'abside et des bas-côtés (`charpente=non` les retire), fenêtres hautes sur un appui en pente, corniche à deux assises, pignon plus haut que les toits, sous tablette ; trente et un réglages, refus motivés ; options régionales, absentes par défaut : deux arcs-boutants superposés, piles à une colonnette ou rondes, d'après Soissons et Longpont (Soissonnais) ; façade à pignon, rose et porche, et lancettes simples, d'après Braisne (école du Laonnais) ; l'élévation de Soissons et celle de Longpont sont dans le domaine. Arc brisé, dalle percée, supports, voûtes et remplages : `gothic_arc.h`, `gothic_plate.h`, `gothic_support.h`, `gothic_vault.h`, `gothic_tracery.h`. Se dérive aussi par `cgarchi-cli grammar`. Pièce imprimée : `gothic_church_print.h` retire vitrages et charpente, épaissit les voûtains et le toit de la nef, et annonce chaque écart.
  Plan, conventions, contrôles et limites : `docs/gothic_church_plan.md` ;
- **petite église gothique au catalogue** : « Gothic Small Church » (`parameterized_gothic_small_church.h`, `shape.gothic.small_church`), d'après Nesles-la-Vallée, en Île-de-France : trois vaisseaux
  sans transept, piles rondes, voûtes sexpartites, triforium à passage, murs boutants cachés sous les appentis, abside à cinq pans, portail à quatre rangs ; grammaire embarquée `gothic-small-church/v2`
  (`data/grammar_gothic_small_church.grammar`, mêmes bibliothèques que l'église gothique), en mètres ; dix-neuf réglages, dix-huit contraintes motivées. Cotes, conventions et limites : `docs/gothic_small_church_implementation.md` ;
- **export pour l'impression 3D** des formes romanes et gothiques (`romanesque_print.h`, `romanesque_tile_relief.h`, `romanesque_stone_relief.h`) : tuiles et pierres en géométrie, STL ou 3MF (une couleur
  par matière) à l'échelle, ou GLB, sans toucher au maillage affiché ; `cgarchi-cli grammar` et `maker`. `docs/romanesque_print_relief.md` ;
- **catalogues** : `GothicParametricShapes()`, `ClassicalParametricShapes()` et `RomanesqueParametricShapes()`. Une
  forme paramétrique gothique, classique ou romane s'ajoute à l'une de ces trois listes ; la réunion avec celle de `cgmesh` se lit chez le consommateur,
  `cggraph_nodes::CatalogShapes()` (`src/cggraph/nodes/shapes/shape_catalog.h`). Chaque entrée porte aussi son
  identifiant, qui est le type de nœud des documents `cggraph` et ne change jamais, et sa catégorie (`gothic`,
  `classical`, `romanesque`), qui choisit la page de `maker`. `cggraph` et `maker` les lisent là, sans copie ;
- **sérialisation** : le lecteur JSON strict commun (`json_reader`). Il refuse les champs inconnus, contrôle les
  types et les domaines, refuse les clés en double (`ParseRejectingDuplicateKeys`, appelé par les trois lecteurs),
  et nomme chaque refus par le chemin JSON du champ. Il applique la convention
  `"schema": "nom/vN"` (`ReadSchema`, `ParseSchemaId`). La fenêtre gothique et la microarchitecture en dérivent
  leur `Reader`. La colonne classique a son document `"classical-column/v1"` (`parameterized_classical_json.h`,
  schéma `schemas/classical-column-v1.schema`) : `LoadClassicalColumnFromJson` et `ExportClassicalColumnJson`,
  fonctions pures sur `ClassicalColumnSettings`, ordre écrit par sa clé (`classical::OrderKey`), tous les champs
  requis sauf `source` (absent : `vignole`), `capitalOrnaments` (absent : `none`, écrit seulement hors de `none`),
  `slenderness` (absent : 1) et `entasis` (absent : `true`), chacun écrit seulement hors de son défaut, clés en double refusées
  (`ParseRejectingDuplicateKeys`), écriture canonique relue à l'identique.

Ce qui n'y appartient pas : les primitives génériques déjà offertes par `cgmesh` et `cgmath` (`appendMesh`,
`Mesh::ComputeNormals`, tessellation, extrusion), que `cgarchi` réutilise. Quelques outils génériques y vivent
pourtant parce qu'ils n'ont qu'un consommateur : `bar_fusion`, `GridIsoExtractor`, `WindingNumber`, `PlanArc`,
`MakeTriangleMesh`, les prédicats de polygone de `classical_volute`. Règle : un outil générique descend dans `cgmesh`
(ou `cgmath` pour le 2D) quand un **second** consommateur apparaît, pas avant (`debt_cgarchi.md` §2.4).

Le sens des dépendances est unique : aucun fichier de `cgmath`, `cgimg` ou `cgmesh` n'inclut un en-tête de
`cgarchi`. Toutes les sources compilent aussi sous Emscripten (`CMakeLists.txt:9-10`) : `maker` lie la cible.

## Convention : réglages, fonctions pures, adaptateur

Décision D2-1 du plan 2 (`plan_implementation_02_revision.md` §5.1). Commun à la fenêtre gothique
(`GothicWindowSettings`, `parameterized_gothic.h`) et à la colonne classique (`ClassicalColumnSettings`,
`parameterized_classical.h`) :

- **réglages en valeur** : une structure copiable, `*Settings`, seul exemplaire des valeurs du composant ;
- **adaptateur `ParameterizedMesh`** : il tient un `*Settings m_settings`, lie ses `Parameter` aux champs de
  `m_settings` sans recopie, et expose `Settings ()` et `SetSettings ()` ; `SetSettings` remplace les réglages sans
  régénérer ;
- **construction** séparée de `IParameterized`, à partir des réglages.

Propre à chacun, le bornage :

- **classique** : `Regenerate` borne `m_settings` en place par `ClampClassicalColumnSettings`, partagée avec la
  colonnade, puis appelle la fonction pure `BuildClassicalColumnMesh`. Celle-ci ne borne rien. Elle vérifie les
  domaines de `source`, `order` et `capitalOrnaments`, et lève `std::invalid_argument` avant toute écriture dans ses
  sorties. `module` et les segments ne sont pas vérifiés (`debt_cgarchi.md` §2.3). Une configuration absente des
  données de `source` lève aussi `std::invalid_argument`, message « <grammaire> : <source> <ordre> : configuration
  indisponible : bloc <clé> : <raison> (<chemin JSON>) » ; l'adaptateur rend alors un maillage vide et `LastError` ;
- **gothique** : les réglages ne sont jamais modifiés. Le bornage porte sur des copies (`prepareBay`, `const`), chaque
  borne appliquée est un avertissement `parameter_clamped` du rapport, et une valeur non finie est une erreur
  `invalid_parameter`.

Inspection sans maillage, pour le classique : `ComputeClassicalColumnLevels (settings)` rend les cotes z
(`ClassicalColumnLevels` : pied, sommet du piédestal s'il est demandé, pied et sommet du fût, pied et sommet du
chapiteau, sommet, pied de l'entablement s'il est demandé) de la colonne que `BuildClassicalColumnMesh` construirait pour les mêmes réglages. Elle
construit le profil seul, sans tour ni volutes, avec les mêmes options et la même échelle que le maillage. Chaque
cote est donc celle d'un anneau du maillage (test `each_level_is_the_height_of_a_vertex_of_the_column_mesh`). Elle a le domaine
de `BuildClassicalColumnMesh` : elle lève `std::invalid_argument` pour un `order` hors domaine, et ne borne ni ne
vérifie `module` ni les segments. Exclusion : les coussinets ioniques sont hors profil. Leurs sommets ne sont pas
sur des anneaux, et les cotes ne couvrent pas l'emprise horizontale de l'ionique à volutes ; en z, ces sommets
restent dans [`foot`, `top`] (même test). Coût : environ 1/50 à 1/5 de celui du maillage selon l'ordre
(`baseline_performance.md` §8.9).

Les noms, l'ordre et les bornes des `Parameter` sont des clés des documents `cggraph` et des liens profonds de `maker` :
ils ne changent pas. Un paramètre ajouté s'insère sans déplacer les autres les uns par rapport aux autres
(« Capital ornaments », puis « Source », en tête des deux formes, choix dans l'ordre de `OrderSource`, puis
« Slenderness » et « Entasis » après « Module ») ; un graphe ou un lien sans « Source » vaut Vignole, sans
« Slenderness » ni « Entasis », la colonne de la source. Seules les formes classiques ont un test qui fige cette surface
(`the_parameter_surface_of_the_classical_shapes_is_pinned`). Ne suivent pas encore la convention : la colonnade
(`m_settings` sans `Settings ()` ni `SetSettings ()`) et le bloc gothique (réglages en membres).

## Dépendances

| Nature | Dépendance | Activation |
|---|---|---|
| interne | `cgmesh`, lien `PUBLIC` (`CMakeLists.txt:56`), donc `cgimg` et `cgmath` | toujours |
| tierce | nlohmann/json, Clipper2, threads : reçus de `cgmesh`, non déclarés ici (`CMakeLists.txt:52-55`) | toujours |
| génération | `embed_file.cmake` produit `classical_orders_data_<source>.cpp` depuis chaque `data/<source>_cinq_ordres.json`, et le texte des grammaires `.grammar` depuis `data/grammar_doric_temple.grammar`, `data/grammar_column_orders.grammar`, `data/grammar_rose_wheel.grammar`, `data/grammar_rose_zones.grammar`, `data/grammar_tholos.grammar`, `data/grammar_romanesque_church.grammar`, `data/grammar_romanesque_basilica.grammar`, `data/grammar_romanesque_vaulted.grammar`, `data/grammar_romanesque_provence.grammar`, `data/grammar_gothic_church.grammar` et `data/grammar_gothic_small_church.grammar` | toujours |

Aucune option `ENABLE_*` ne touche ce module. Les en-têtes de `cgarchi` s'incluent par `<cgarchi/x.h>` ; ceux de
`cgmesh`, par leur nom seul (`CMakeLists.txt:35-38, 48-50`).

## Usage minimal

Repris de `test/tu_cgarchi_classical_column.cpp`, test
`each_order_builds_base_shaft_capital_stacked_to_the_column_height` (l. 44-48) :

```cpp
#include <cgarchi/parameterized_classical.h>

cgarchi::ClassicalColumnSettings s;
s.order = 0;                                  // classical::Order::Tuscan
s.module = 2.5f;                              // demi-diamètre inférieur du fût, en unités de scène
cgarchi::classical::ColumnProfile profile;
const std::unique_ptr<Mesh> m = cgarchi::BuildClassicalColumnMesh (s, &profile);
// axe Z, pied en z = 0, hauteur order.general.column_M * s.module

s.source = static_cast<int> (cgarchi::classical::OrderSource::Serlio);
s.order = 1;                                  // dorique de Serlio : disponible
const std::unique_ptr<Mesh> serlio = cgarchi::BuildClassicalColumnMesh (s);
s.pedestal = true;                            // piédestal en lacune chez Serlio
// BuildClassicalColumnMesh (s) lève std::invalid_argument : « … serlio dorique : configuration
// indisponible : bloc piedestal : saillie null (/ordres/dorique/blocs/piedestal/membres[0]/saillie) »
```

Disponible hors Vignole (données de version `2026-11-29.1`, Scamozzi en `2026-12-02.2`) : les cinq ordres de
Scamozzi, colonne nue, piédestal et entablement ; Palladio toscan, colonne nue et piédestal ; Serlio toscan et
dorique, colonne nue et entablement ; rien chez Vitruve. Matrice figée par
`the_availability_matrix_is_frozen_for_the_embedded_versions`
et `every_configuration_builds_a_mesh_if_and_only_if_it_is_available`.

Ce que la colonne d'un auteur ne porte pas :

- les cannelures sont refusées hors Vignole (section `ornements` des auteurs non lue) ;
- l'ionique et le romain de Scamozzi sont tracés sans volutes ni coussinets, et le corinthien sans acanthe :
  les données des auteurs n'ont pas de volute, et `has_data: "acanthus"` exige les noms des membres de Vignole.
  « Volutes » et « Capital ornaments » sont sans effet, sans refus. La colonne le signale par un avertissement
  (`ClassicalColumnWarnings`, `ParameterizedClassicalColumn::Warnings ()`, champ `warnings` de
  `cgarchi-cli column`) : chapiteau d'auteur construit sans ornement, hors Vignole, quand les données n'ont pas
  la volute (ionique, composite) ou l'acanthe (corinthien) ;
- les chapiteaux sont tracés selon les plans par position (SO-1) : ni plan orienté ionique, ni abaque concave
  corinthien.

Forme du fût (`ClassicalColumnSettings::slenderness` et `entasis`, « Slenderness » et « Entasis » de la colonne
et de la colonnade), conventions du générateur et non des sources (`classical_orders_implementation.md` §10.21) :

- l'élancement s, dans [0,85 ; 1,2], multiplie la hauteur du fût de la source (`fut_M`, du sommet de la base au
  pied du chapiteau) ; base, chapiteau, entablement et membres de hauteur fixe du fût (listel du pied, `fut_haut`)
  sont inchangés, seul le vif s'allonge. La méthode de diminution est appliquée à la hauteur allongée
  (`ShaftProfile`) ;
- sans entasis, le vif est un tronc de cône de rayon `diam_inf / 2` au pied du fût et `diam_sup / 2` à sa
  hauteur, sans renflement ; congés et cannelures suivent ce contour ;
- aux défauts (1, coché), le maillage est celui de la source au bit près ; la disponibilité d'une configuration
  ne dépend pas de la forme du fût, mesurée aux bornes de l'élancement (`TEST_cgarchi_classical_shaft_shape`).

Les ornements des chapiteaux corinthien et romain de Scamozzi sont lus en noyau/enveloppe, comme chez Vignole.
Le noyau est la campane, qui part sous le nu du fût (saillies négatives). L'option « Ornament envelope » trace
l'enveloppe, de révolution : son haut, à la corne de l'abaque, déborde l'abaque carré (`debt_cgarchi.md` E12).

Donnée Scamozzi à vérifier : la chaîne de saillie du chapiteau dorique est lue en *parti* de 12/5 min. Les
cotes de l'élévation suggèrent des *parti* de 20/7 min, soit des saillies plus grandes d'environ 19 %
(`Architecture/Antique/Ordres/releve_scamozzi.md`, divergence 18, non corrigée en amont ; ce relevé est dans le
dépôt amont des données des ordres, hors de ce dépôt, à côté de `scamozzi_cinq_ordres.json`). cgarchi trace la
donnée telle quelle.

## Tests

Fichiers `test/tu_cgarchi_*.cpp` (exécutable `TU`) et `test/faults/tu_cgarchi_gothic_print_faults.cpp`
(`TU_faults`, absent sous `CG_ENABLE_SANITIZERS`). Toutes les suites portent le préfixe `TEST_cgarchi_`, y compris les
tests paramétrés de `tu_cgarchi_gothic_baseline.cpp` (préfixe d'instanciation, l. 883 et 904).

```powershell
ctest --test-dir build/<preset> -C Release -R "TEST_cgarchi_"
ctest --test-dir build/<preset> -C Release -R "TEST_cgarchi_" -LE slow   # sans les tests longs
```

Les tests lisent `test/data` et `src/cgarchi/schemas`, que le build copie dans le répertoire d'exécution
(`test/CMakeLists.txt`, `TU_RUN_DIR`). Quatre tests nommés `tu_cgmesh_*` exercent aussi `cgarchi` (voir
`src/cgmesh/README.md`).
