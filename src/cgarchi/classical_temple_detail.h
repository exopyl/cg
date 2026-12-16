#pragma once

// En-tete interne du temple, hors de l'API publique :
//   - separation stricte d'une boite et d'une colonne du peristyle (registres
//     TE4 et CE-4 etendus), partagee par la cella generalisee et les porches
//     prostyles, et eprouvee seule par les tests ;
//   - validations croisees de LayoutTemple, partagees avec la bibliotheque de
//     grammaire `temple` (shape_grammar_temple.h), qui les refait terminal par
//     terminal.

#include <cgarchi/classical_temple.h>

namespace cgarchi
{
namespace classical
{
namespace detail
{

class MeasuredEntablature;   // classical_greek_entablature_detail.h

// Boite [x0, x1] x [y0, y1] strictement hors de la boite de demi-cote e d'une
// colonne placee en (x, y) : strictement a gauche, a droite, devant ou derriere.
inline bool ApartFromColumn (double x0, double x1, double y0, double y1, double x, double y, double e)
{
	return x1 < x - e || x0 > x + e || y1 < y - e || y0 > y + e;
}

// Krepis, peristyle, demi-etendues des deux tours et colonnes placees, dans
// l'ordre de LayoutTemple : LayoutKrepis, LayoutPeristyle, TE4 (rangees, puis
// voisines d'angle), placements (adresse, x, y, z = stylobateTop), TE3 (pieds
// sur le stylobate). Les autres champs de la mise en place restent a leur
// valeur par defaut. Leve std::invalid_argument ("Temple : ..." ou celles des
// mises en place).
TempleLayout LayoutTempleColumns (const KrepisSettings &krepis, const PeristyleSettings &peristyle,
                                  const GreekDoricColumnSettings &column, const GreekDoricColumnSettings &cornerColumn);

// EN10 : hauteur float commune des deux tours, sur laquelle pose l'entablement.
// Leve std::invalid_argument ("Temple : 'cornerColumn.height' ...") si les deux
// hauteurs different en float.
float RequireOneColumnTop (const GreekDoricColumnSettings &column, const GreekDoricColumnSettings &cornerColumn);

// CE-4, CE-9 : toichobate de `cella` hors des colonnes placees de `columns`
// et, avec un entablement (`entablature` et `measured` non nuls), dans la face
// interieure de l'anneau et sous son dessus (pied columns.entablatureFoot).
// Leve std::invalid_argument ("Temple : 'cella' ...").
void RequireCellaInTemple (const CellaLayout &cella, const TempleLayout &columns, const GreekEntablatureSettings *entablature,
                           const MeasuredEntablature *measured);

} // namespace detail
} // namespace classical
} // namespace cgarchi
