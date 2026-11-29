#pragma once

#include <string_view>

namespace cgarchi
{

namespace classical
{
// Definie dans classical_orders.h, meme type sous-jacent ; OrderSource {} vaut
// OrderSource::Vignole (0).
enum class OrderSource : int;
} // namespace classical

// Texte UTF-8 de src/cgarchi/data/<source>_cinq_ordres.json, embarque a la
// build (embed_file.cmake, une source generee par fichier). Valide pour la duree
// du programme.
std::string_view VignoleOrdersJson ();
std::string_view VitruveOrdersJson ();
std::string_view SerlioOrdersJson ();
std::string_view PalladioOrdersJson ();
std::string_view ScamozziOrdersJson ();

// Texte embarque de la source (Vignole par defaut) : repartiteur sur les
// fonctions ci-dessus. Leve std::invalid_argument pour une valeur hors
// enumeration.
std::string_view ClassicalOrdersJson (classical::OrderSource source = classical::OrderSource {});

} // namespace cgarchi
