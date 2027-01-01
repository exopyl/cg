// Sol releve du sanctuaire et marches devant lui : lecture du dallage d'un modele, en metres.

#pragma once

#include "romanesque_decor_checks.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

namespace romanesque_checks
{

// Dessus du dallage a l'aplomb de (x, y) : la plus haute face tournee vers le haut ; -1 s'il n'y en a pas.
inline double PavingAt (const Model &m, double x, double y)
{
	double top = -1.0;
	for (const Facet &f : m.facets)
	{
		if (f.matter != Matter::Paving || f.n[2] < 0.999)
			continue;
		bool in = true;
		for (int k = 0; k < 3 && in; ++k)
		{
			const V3 &a = f.p[k], &b = f.p[(k + 1) % 3];
			in = (b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0]) >= 0.0;
		}
		top = in ? std::max (top, f.p[0][2]) : top;
	}
	return top;
}

struct SanctuaryFloor
{
	std::vector<double> rises, treads;   // dans l'axe, d'ouest en est : hauteur de chaque marche, sol compris, et distance a la suivante
	double              level = 0.0;     // du sol, au point le plus a l'est
	std::size_t         tested = 0, low = 0;   // points de l'emprise donnee, et ceux ou le dallage est plus bas que ce sol
};

// `inside (x, y)` : emprise que le sol doit couvrir, entre `west` et `east`, de `half` metres de part et d'autre de l'axe.
inline SanctuaryFloor SanctuaryFloorOf (const Model &m, double nave, double west, double east, double half, const std::function<bool (double, double)> &inside)
{
	SanctuaryFloor floor;
	constexpr double kStep = 2e-3;
	double before = PavingAt (m, nave, 3.1e-4), last = 0.0;
	floor.level = before;
	for (double x = nave; x < east; x += kStep)
	{
		const double z = PavingAt (m, x, 3.1e-4);
		if (std::fabs (z - before) > 1e-4)
		{
			if (!floor.rises.empty ())
				floor.treads.push_back (x - last);
			floor.rises.push_back (z - before);
			last = x;
		}
		before = z;
	}
	floor.level = before;
	for (double x = west + 7e-3; x < east; x += 0.05)
		for (double y = -half + 3e-3; y < half; y += 0.05)
			if (inside (x, y))
			{
				++floor.tested;
				floor.low += PavingAt (m, x, y) < floor.level - 1e-5 ? 1 : 0;
			}
	return floor;
}

// Le dallage du sanctuaire, pieces de `m` hors de la dalle de l'edifice.
inline std::size_t PavingPieces (const Model &m)
{
	std::size_t count = 0;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		count += IsPaving (m.pieces[i], m.matters[i].front ()) ? 1 : 0;
	return count;
}

} // namespace romanesque_checks
