#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <cgarchi/parameterized_classical.h>
#include <cgarchi/classical_acanthus_detail.h>

namespace cgarchi
{
namespace classical
{
namespace detail
{

// settings.source ; leve std::invalid_argument « <caller> : source N hors de
// [0, kOrderSourceCount) ».
OrderSource CheckedSource (const ClassicalColumnSettings &settings, const char *caller);
// ClassicalOrders (source).Get (order) ; leve std::invalid_argument sur une
// source ou un ordre hors enumeration, ou un ordre absent de la source.
const OrderData &CheckedOrder (const ClassicalColumnSettings &settings, const char *caller);
// Refus des ornements que les donnees de la source ne portent pas : cannelures
// hors Vignole (ornements des autres auteurs non lus) ; corniche a mutules d'un
// dorique a entablement dont les donnees n'ont pas de bloc corniche_mutules.
// Appele apres la
// derivation, pour que l'indisponibilite d'un bloc soit nommee en premier.
void CheckSourceOrnaments (const OrderData &order, const ClassicalColumnSettings &settings, const char *caller);
// Capacite de donnees `key` de `order` : "volute" et "flutes", donnees lues
// (OrderData::volute, OrderData::flutes) ; "acanthus", HasAcanthusData
// (classical_acanthus.h). Faux pour toute autre cle.
bool OrderHasData (const OrderData &order, std::string_view key);
ColumnOptions ColumnOptionsOf (const OrderData &order, const ClassicalColumnSettings &settings);
double LatheScale (const OrderData &order, const ClassicalColumnSettings &settings);
std::unique_ptr<Mesh> LatheColumn (const OrderData &order, const ClassicalColumnSettings &settings,
	                               const ColumnProfile &profile);
void AppendIonicVolutes (Mesh &mesh, const OrderData &order, const ClassicalColumnSettings &settings,
	                    const ColumnProfile &profile);
void AppendCorinthianOrnament (Mesh &mesh, const OrderData &order, const ClassicalColumnSettings &settings,
	                          const ColumnProfile &profile);
void AppendOrnament (Mesh &dest, const OrnamentGeometry &ornament);

} // namespace detail
} // namespace classical
} // namespace cgarchi
