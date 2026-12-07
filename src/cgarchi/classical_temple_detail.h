#pragma once

// En-tete interne du temple, hors de l'API publique : separation stricte d'une
// boite et d'une colonne du peristyle (registres TE4 et CE-4 etendus), partagee
// par la cella generalisee et les porches prostyles, et eprouvee seule par les
// tests.

namespace cgarchi
{
namespace classical
{
namespace detail
{

// Boite [x0, x1] x [y0, y1] strictement hors de la boite de demi-cote e d'une
// colonne placee en (x, y) : strictement a gauche, a droite, devant ou derriere.
inline bool ApartFromColumn (double x0, double x1, double y0, double y1, double x, double y, double e)
{
	return x1 < x - e || x0 > x + e || y1 < y - e || y0 > y + e;
}

} // namespace detail
} // namespace classical
} // namespace cgarchi
