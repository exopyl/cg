# Documents figés du temple dorique (`monument/v25`)

Ces 140 fichiers sont des **entrées figées** des tests, pas des sorties à régénérer. Ils ne se
modifient pas à la main.

## Contenu

Un document `monument/v25` par cas admis de la grammaire du temple dorique : les 50 cas de la
matrice M puis les 90 cas du complément K (`src/cgarchi/docs/temple_grammar_plan.md`, section 9).
Nom : `<M|K>_<iii>_<colonnes>_<module>_<cella>.json`, où `iii` est le rang du cas dans le corpus
admis (M puis K ; colonnes, module, cella) et `module` le texte exact du paramètre (`%.17g` pour les
voisins des bornes, `0.10000000000000002` et `2.9999999999999996`).

Chaque document porte la trace de sa source d'origine, la grammaire txt
`src/cgarchi/data/grammar_doric_temple.txt` (`doric-temple/v1`) :

- `source.sha256` (`c2b921ce…`) et `source.bytes` : empreinte et taille de ce txt ;
- `source.derivedBy` : l'interprète du txt, `src/cgarchi/classical_temple_grammar.cpp` ;
- les `readme` des valeurs : « grammaire, l. N (Bloc) », lignes de **ce txt**, non de la grammaire
  `.grammar`.

Le txt et son interprète sont retirés du dépôt (décision U-23 du 2026-12-16). Ces renvois restent
tels quels et désignent l'historique git : le dernier état qui contient le txt et son interprète est
l'étiquette **`doric-temple-v1-last`** (commit `86bcd5a`, « grammar »). Ce commit n'est pas dans
l'historique de `main` : `main` passe de `3442ad1` à `9d7bc49`, qui livre le retrait, sans commit
qui contienne les deux voies. Dans `main`, `3442ad1` contient le même txt, aux mêmes octets
(sha256 `c2b921ce…`), mais ni la voie `.grammar`, ni l'outil d'écriture, ni les tests de parité, ni
ces documents. Les documents ne se
régénèrent plus : ce sont des entrées.

## Production

Écrits le 2026-12-16 par l'instrument
`TEST_cgarchi_temple_grammar_reference.DISABLED_write_the_derived_documents`
(`test/tu_cgarchi_temple_grammar_reference.cpp`, retiré avec le txt ; présent sous l'étiquette
`doric-temple-v1-last`, commit `86bcd5a`), sur
`TU.exe` MSVC Release x64, lancé depuis la racine du dépôt :

    CG_TEMPLE_DOCUMENTS_DIR=<répertoire> TU.exe --gtest_also_run_disabled_tests \
        --gtest_filter=TEST_cgarchi_temple_grammar_reference.DISABLED_write_the_derived_documents

Les 140 fichiers `M_*.json` et `K_*.json` de ce répertoire en sont la copie, vérifiée égale à
l'octet au relevé pris avant toute modification de la revue de T9. Les fichiers `R_*.txt` de
l'instrument (messages de refus) ne sont pas figés.

Fins de ligne : LF, gardées par la ligne `test/data/cgarchi_doric_temple_documents/*.json text eol=lf`
de `.gitattributes` (les documents sont comparés à l'octet).

## Vérification et usage

`TEST_cgarchi_shape_grammar_temple.the_frozen_documents_are_the_admitted_cases_and_their_readme`
vérifie que ce répertoire contient exactement ces 140 documents et ce README. Lecteurs
(`test/tu_cgarchi_doric_temple_documents.h`) :

- l'adaptateur de la bibliothèque `temple` (`test/tu_cgarchi_shape_grammar_temple.cpp`) engendre une
  grammaire depuis chaque document et compare les données dans le même processus, sur toute
  plateforme ;
- les comparaisons F-data des `let` et des blocs (`test/tu_cgarchi_shape_grammar_doric_temple.cpp`)
  comparent la voie `.grammar` au document, au bit, sous MSVC Release x64 seulement (plateforme de
  la table figée, C-122).

Registre : `src/cgarchi/docs/temple_grammar_implementation.md`, C-121, C-128, C-129 ; retrait :
§12.4, §12.9.
