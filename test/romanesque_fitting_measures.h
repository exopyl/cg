#pragma once

// Cotes des vantaux et des vitrages romans lues sur le maillage, comparees au registre RM-56 a RM-59 ;
// communes a l'eglise et a la basilique.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

#include "romanesque_decor_checks.h"

namespace romanesque_checks
{

enum class Pose { Closed, Folded, Square };   // fermes, rabattus contre le mur, d'equerre

inline std::size_t FittingCount (const Model &m, Fitting kind)
{
	const std::vector<Fitting> kinds = FittingsOf (m);
	return static_cast<std::size_t> (std::count (kinds.begin (), kinds.end (), kind));
}

// Pose des vantaux, lue sur la premiere planche : dans le passage, contre le mur, ou d'equerre.
inline Pose PoseOf (const Model &m)
{
	const std::vector<Fitting> kinds = FittingsOf (m);
	const Bounds b = BoundsOf (m.pieces.at (static_cast<std::size_t> (std::find (kinds.begin (), kinds.end (), Fitting::Door) - kinds.begin ())));
	const double half = PortalOf (m).passage.width / 2.0;
	return b.hi[0] - b.lo[0] > 0.05 ? Pose::Square : std::min (std::fabs (b.lo[1]), std::fabs (b.hi[1])) > half ? Pose::Folded : Pose::Closed;
}

// Vantaux (RM-56 a RM-58) : chaque sommet est ramene dans le repere de son vantail, le meme dans les trois poses, s compte
// de la rive vers l'autre vantail et q du dehors des planches vers les traverses.
inline void ExpectDoors (const Model &m, const Portal &portal, Pose pose)
{
	const double half = portal.passage.width / 2.0, inner = portal.mouth.foot[0] + m.values.at ("epaisseur"), w = half - 0.013, clear = 2e-5;
	const bool lintel = DecorCount (m.pieces, kLintel) > 0;
	const double springing = portal.passage.Springing (), rise = portal.passage.Rise (), offset = portal.passage.offset, high = lintel ? springing - 0.01 : springing, head = lintel ? high : springing + portal.passage.Rise (-0.01);
	const auto frame = [&] (const V3 &p) {
		const double y = std::fabs (p[1]);
		return pose == Pose::Closed ? V3 {half - 0.01 - y, p[0] - inner + 0.079, p[2]} : pose == Pose::Folded ? V3 {y - half - 0.03, inner + 0.119 - p[0], p[2]}
		                                                                                                       : V3 {p[0] - inner - 0.04, y - half + 0.089, p[2]};
	};
	const auto planed = [&] (const Piece &p) {   // une planche : 0,035 m d'epaisseur
		Bounds b;
		for (const V3 &v : p.v)
			b.Add (frame (v));
		return b.hi[1] - b.lo[1] < 0.04;
	};
	const std::vector<Fitting> kinds = FittingsOf (m);
	const auto planks = static_cast<std::size_t> (std::max (2.0, std::round (w / 0.2)));
	const auto rails = static_cast<std::size_t> (1.0 + std::max (1.0, std::round (high - 0.4))), arched = lintel ? std::size_t {0} : std::size_t {half >= 1.0 ? 2u : 1u};
	std::size_t doors = 0;
	for (const double side : {-1.0, 1.0})
	{
		std::vector<Bounds> boards, tongues, traverses, outer, innerStraps, eyes, arms;
		for (std::size_t i = 0; i < m.pieces.size (); ++i)
		{
			if (kinds[i] != Fitting::Door || m.pieces[i].v.front ()[1] * side < 0.0)
				continue;
			++doors;
			const bool timber = m.matters[i].front () == Matter::Timber;
			Bounds b;
			for (const V3 &v : m.pieces[i].v)
			{
				const V3 q = frame (v);
				b.Add (q);
				EXPECT_GT (v[1] * side, 0.0) << "un vantail de chaque cote de l'axe";
				// Les planches s'arretent a 0,01 m du cintre, leurs languettes a 0,013 m, les traverses a 0,04 m.
				if (timber && q[2] > springing)
					EXPECT_LT (std::hypot (half - 0.01 - q[0] + offset, q[2] - springing), half + offset - (planed (m.pieces[i]) ? 0.01 : 0.04) + clear);
			}
			if (timber && b.hi[0] - b.lo[0] < 0.012)
				tongues.push_back (b);
			else if (timber)
				(b.hi[1] - b.lo[1] < 0.04 ? boards : traverses).push_back (b);
			else if (m.pieces[i].terminal != kPanel)
				eyes.push_back (b);
			else if (b.hi[2] - b.lo[2] < 0.04)
				arms.push_back (b);
			else
				(b.lo[1] < 0.0 ? outer : innerStraps).push_back (b);
		}
		ASSERT_EQ (boards.size (), planks);
		ASSERT_EQ (tongues.size (), planks - 1);
		ASSERT_EQ (traverses.size (), rails + arched);
		ASSERT_EQ (outer.size (), 2u);
		ASSERT_EQ (innerStraps.size (), 2u);
		ASSERT_EQ (eyes.size (), 2u);
		ASSERT_EQ (arms.size (), 2u);
		double top = 0.0;
		for (std::size_t i = 0; i < planks; ++i)
		{
			EXPECT_NEAR (boards[i].lo[0], w * static_cast<double> (i) / static_cast<double> (planks) + 0.001, clear);
			EXPECT_NEAR (boards[i].hi[0], w * static_cast<double> (i + 1) / static_cast<double> (planks) - 0.001, clear);
			EXPECT_NEAR (boards[i].lo[1], 0.0, clear);
			EXPECT_NEAR (boards[i].hi[1], 0.035, clear);
			EXPECT_NEAR (boards[i].lo[2], 0.015, clear);
			top = std::max (top, boards[i].hi[2]);
		}
		// Au fond de chaque joint, une languette prise de 0,003 m dans les deux planches, derriere une rainure de 0,012 m.
		for (std::size_t i = 0; i + 1 < planks; ++i)
		{
			const double joint = w * static_cast<double> (i + 1) / static_cast<double> (planks);
			EXPECT_NEAR (tongues[i].lo[0], joint - 0.004, clear);
			EXPECT_NEAR (tongues[i].hi[0], joint + 0.004, clear);
			EXPECT_NEAR (tongues[i].lo[1], 0.012, clear);
			EXPECT_NEAR (tongues[i].hi[1], 0.030, clear);
			EXPECT_NEAR (tongues[i].lo[2], 0.018, clear);
			EXPECT_LT (tongues[i].hi[2], std::max (boards[i].hi[2], boards[i + 1].hi[2]) - 0.003 + clear);
			EXPECT_GT (tongues[i].hi[2], std::min (boards[i].hi[2], boards[i + 1].hi[2]) - 0.02);
		}
		EXPECT_LT (top, head + clear);
		EXPECT_GT (top, head - (lintel ? clear : 0.02));
		for (std::size_t i = 0; i < traverses.size (); ++i)
		{
			const Bounds &t = traverses[i];
			EXPECT_NEAR (t.lo[1], 0.032, clear);
			EXPECT_NEAR (t.hi[1], 0.085, clear);
			EXPECT_NEAR (t.hi[0], w - 0.03, clear);
			const double at = i < rails     ? 0.2 + (high - 0.4) * static_cast<double> (i) / static_cast<double> (rails - 1)
			                  : arched == 1 ? springing + 0.45 * rise
			                                : springing + rise * (0.05 + 0.35 * static_cast<double> (i - rails + 1));
			EXPECT_NEAR (t.lo[2], at - 0.07, clear);
			EXPECT_NEAR (t.hi[2], at + 0.07, clear);
			if (i < rails)
				EXPECT_NEAR (t.lo[0], 0.03, clear);
		}
		for (std::size_t i = 0; i < 2; ++i)
		{
			const double at = i == 0 ? 0.2 : high - 0.2;
			for (const Bounds *strap : {&outer[i], &innerStraps[i]})
			{
				EXPECT_NEAR (strap->lo[2], at - 0.025, clear);
				EXPECT_NEAR (strap->hi[2], at + 0.025, clear);
			}
			EXPECT_NEAR (outer[i].lo[0], 0.005, clear);
			EXPECT_NEAR (outer[i].hi[0], 0.8 * w, clear);
			EXPECT_NEAR (outer[i].lo[1], -0.008, clear);
			EXPECT_NEAR (outer[i].hi[1], 0.003, clear);
			EXPECT_NEAR (innerStraps[i].lo[0], -0.02, clear);
			EXPECT_NEAR (innerStraps[i].hi[0], 0.7 * w, clear);
			EXPECT_NEAR (innerStraps[i].lo[1], 0.082, clear);
			EXPECT_NEAR (innerStraps[i].hi[1], 0.097, clear);
			// Le meme axe dans les trois poses : le vantail tourne sans se deplacer.
			EXPECT_NEAR ((eyes[i].lo[0] + eyes[i].hi[0]) / 2.0, -0.02, clear);
			EXPECT_NEAR ((eyes[i].lo[1] + eyes[i].hi[1]) / 2.0, 0.099, clear);
			EXPECT_NEAR (eyes[i].hi[0] - eyes[i].lo[0], 0.028, clear);
			EXPECT_NEAR (eyes[i].lo[2], at - 0.045, clear);
			EXPECT_NEAR (eyes[i].hi[2], at + 0.045, clear);
			EXPECT_NEAR (arms[i].lo[2], at - 0.075, clear);
			EXPECT_NEAR (arms[i].hi[2], at - 0.04, clear);
		}
	}
	// Gonds : scelles de 0,12 m dans le jambage, ou des six dixiemes de ce que les ressauts lui laissent.
	const double grip = std::min (0.12, 0.6 * (m.values.at ("epaisseur") - 0.22 * m.values.at ("ressauts")));
	std::size_t sealed = 0;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		const Bounds b = BoundsOf (m.pieces[i]);
		if (kinds[i] != Fitting::Door || m.pieces[i].terminal != kPanel || b.hi[2] - b.lo[2] > 0.04)
			continue;
		++sealed;
		EXPECT_NEAR (b.lo[0], inner - grip, clear);
		EXPECT_NEAR (b.hi[0], inner + 0.032, clear);
		EXPECT_NEAR (std::min (std::fabs (b.lo[1]), std::fabs (b.hi[1])), half + 0.002, clear);
		EXPECT_NEAR (std::max (std::fabs (b.lo[1]), std::fabs (b.hi[1])), half + 0.018, clear);
	}
	EXPECT_EQ (sealed, 4u);
	EXPECT_EQ (doors, 2 * (2 * planks - 1 + rails + arched + 8));
}

// Course d'un vantail de `shut`, modele a vantaux fermes : ses sommets, et ceux du bord de sa rive libre, tournent autour de
// l'axe de ses gonds, lu sur leurs yeux, et sont cherches dans l'edifice, au-dela du parement interieur de la facade.
class LeafSweep
{
public:
	LeafSweep (const LeafSweep &) = delete;
	LeafSweep &operator= (const LeafSweep &) = delete;
	explicit LeafSweep (const Model &shut)
	{
		const std::vector<Fitting> kinds = FittingsOf (shut);
		Bounds eye;
		double tip = 1e9;   // rive libre : au plus pres de l'axe du portail
		std::vector<std::size_t> leaf;
		for (std::size_t i = 0; i < shut.pieces.size (); ++i)
		{
			const Bounds b = BoundsOf (shut.pieces[i]);
			if (kinds[i] != Fitting::Door || b.lo[1] < 0.0)
				continue;
			if (shut.pieces[i].terminal != kPanel)
				for (const V3 &v : shut.pieces[i].v)
					eye.Add (v);
			else if (b.hi[2] - b.lo[2] > 0.04)
			{
				leaf.push_back (i);
				tip = std::min (tip, b.lo[1]);
			}
		}
		if (leaf.empty ())
			throw std::invalid_argument ("LeafSweep : modele sans vantaux fermes");
		m_x = (eye.lo[0] + eye.hi[0]) / 2.0;
		m_y = (eye.lo[1] + eye.hi[1]) / 2.0;
		m_inner = PortalOf (shut).mouth.foot[0] + shut.values.at ("epaisseur");
		for (const std::size_t i : leaf)
		{
			const Bounds b = BoundsOf (shut.pieces[i]);
			for (const V3 &v : shut.pieces[i].v)
				if (v[2] > 0.05)
					m_points.push_back ({m_y - v[1], v[0] - m_x, v[2]});
			if (b.lo[1] < tip + 1e-6)
				for (double z = 0.1; z < b.hi[2]; z += 0.1)
					for (const double x : {b.lo[0], b.hi[0]})
						m_points.push_back ({m_y - tip, x - m_x, z});
		}
		for (const V3 &p : m_points)
			m_reach = std::max (m_reach, std::hypot (p[0], p[1]));
		std::size_t first = 0;
		for (std::size_t i = 0; i < shut.pieces.size (); first += shut.pieces[i].f.size (), ++i)
			for (std::size_t f = first; f < first + shut.pieces[i].f.size (); ++f)
			{
				Bounds b;
				for (const V3 &v : shut.facets[f].p)
					b.Add (v);
				if (kinds[i] == Fitting::Structure && b.hi[0] > m_inner && b.lo[0] < m_x + m_reach + 0.3 && b.hi[1] > -0.3 && b.lo[1] < m_y + m_reach + 0.3)
					m_near.push_back (shut.facets[f]);
				if (kinds[i] == Fitting::Door && b.hi[1] < 0.0)
					m_far.push_back (shut.facets[f]);
			}
		m_structure = std::make_unique<UpRay> (m_near);
		m_other = std::make_unique<UpRay> (m_far);
	}

	// Vrai si le vantail, grossi de `gap` vers sa rive libre, de chaque cote et vers le haut, rencontre l'edifice en tournant de
	// `turn` degres.
	bool Clash (double gap, double turn) const
	{
		return Meets (*m_structure, gap, turn, 1.5, m_inner + 1e-3);
	}

	// Vrai s'il rencontre l'autre vantail, reste ferme.
	bool ClashWithOther () const { return Meets (*m_other, 0.0, 90.0, 0.1, -1e9); }

	// De combien il passe l'axe du portail en tournant.
	double PastAxis () const { return m_reach - m_y; }

private:
	bool Meets (const UpRay &solid, double gap, double turn, double step, double beyond) const
	{
		const int steps = static_cast<int> (std::ceil (turn / step));
		for (int k = 0; k <= steps; ++k)
		{
			const double angle = turn * k / steps * 3.14159265358979323846 / 180.0, s = std::sin (angle), c = std::cos (angle);
			for (const V3 &p : m_points)
				for (const double side : {-gap, gap})
				{
					const double ds = p[0] + gap, dq = p[1] + side;
					const V3 at = {m_x + ds * s + dq * c + 3.1e-6, m_y - ds * c + dq * s + 1.7e-6, p[2] + gap};
					if (at[0] > beyond && solid.From (at).winding > 0)
						return true;
				}
		}
		return false;
	}

	double m_x = 0.0, m_y = 0.0, m_inner = 0.0, m_reach = 0.0;
	std::vector<V3> m_points;   // distance au gond le long du vantail ferme, en travers, hauteur
	std::vector<Facet> m_near, m_far;   // l'edifice alentour, l'autre vantail
	std::unique_ptr<UpRay> m_structure, m_other;
};

// Vantaux `ouverts` de `m`, juges sur la course de ceux de `shut`, le meme modele ferme (RM-58) : ce qui est pose tourne
// a 0,04 m au moins de tout ; une pose ecartee, ou les deux, l'est par un choc a moins de 0,07 m.
inline void ExpectRoomForLeaves (const Model &m, const Model &shut)
{
	const LeafSweep sweep (shut);
	const bool there = FittingCount (m, Fitting::Door) > 0;
	const Pose pose = there ? PoseOf (m) : Pose::Closed;
	EXPECT_TRUE (!there || pose != Pose::Closed);
	if (there)
		EXPECT_FALSE (sweep.Clash (0.04, pose == Pose::Folded ? 180.0 : 90.0)) << "un vantail pose heurte l'edifice en tournant";
	else
		EXPECT_TRUE (sweep.Clash (0.07, 90.0)) << "vantaux omis sans obstacle";
	if (pose == Pose::Square)
		EXPECT_TRUE (sweep.Clash (0.07, 180.0)) << "vantaux d'equerre sans obstacle au-dela";
}

// Vitrages (RM-59) des fenetres `openings` : pris de 0,02 m dans l'embrasure, a la fin de sa part droite ; barlotieres
// de fer devant, scellees de 0,04 m, et un montant au-dela de 1 m de large. Rend le nombre de fenetres vitrees.
inline std::size_t ExpectGlazing (const Model &m, const std::vector<Opening> &openings)
{
	const std::vector<Fitting> kinds = FittingsOf (m);
	const double depth = 0.3 * m.values.at ("epaisseur") - 0.02, clear = 3e-5;
	const auto all = static_cast<std::size_t> (std::count (kinds.begin (), kinds.end (), Fitting::Glazing));
	std::size_t glazed = 0, used = 0;
	for (const Opening &o : openings)
	{
		std::vector<Bounds> glass, bars, uprights;
		for (std::size_t i = 0; i < m.pieces.size (); ++i)
		{
			if (kinds[i] != Fitting::Glazing)
				continue;
			Bounds b;
			for (const V3 &v : m.pieces[i].v)
			{
				const V3 d = Sub (v, o.foot);
				b.Add ({Dot (d, o.across), -Dot (d, o.out), d[2]});
			}
			if (std::fabs (b.lo[0] + b.hi[0]) > 0.02 || b.lo[1] < 0.0 || b.hi[1] > 1.0 || b.lo[2] < -0.05 || b.hi[2] > o.height + 0.05)
				continue;
			++used;
			(m.matters[i].front () == Matter::Glass ? glass : b.hi[2] - b.lo[2] > 0.1 ? uprights : bars).push_back (b);
		}
		if (glass.empty ())
		{
			EXPECT_TRUE (bars.empty () && uprights.empty ()) << "barlotieres sans verre";
			continue;
		}
		++glazed;
		EXPECT_EQ (glass.size (), 1u);
		EXPECT_NEAR (glass[0].hi[0] - glass[0].lo[0], o.width + 0.04, clear);
		EXPECT_NEAR (glass[0].lo[1], depth, clear);
		EXPECT_NEAR (glass[0].hi[1], depth + 0.01, clear);
		EXPECT_NEAR (glass[0].lo[2], -0.02, clear);
		EXPECT_NEAR (glass[0].hi[2], o.Springing () + o.Rise (0.02), clear);
		const auto count = static_cast<std::size_t> (std::max (1.0, std::round (o.height / 0.5) - 1.0));
		EXPECT_EQ (bars.size (), count) << o.height;
		for (std::size_t k = 0; k < std::min (bars.size (), count); ++k)
		{
			const double at = o.height * static_cast<double> (k + 1) / static_cast<double> (count + 1), above = std::max (0.0, at - 0.015 - o.Springing ());
			EXPECT_NEAR ((bars[k].lo[2] + bars[k].hi[2]) / 2.0, at, clear);
			EXPECT_NEAR (bars[k].hi[2] - bars[k].lo[2], 0.03, clear);
			EXPECT_NEAR (bars[k].lo[1], depth - 0.012, clear);
			EXPECT_NEAR (bars[k].hi[1], depth + 0.003, clear);
			// Sous le cintre, les bouts suivent ses facettes : a 2 cm pres.
			const double reach = o.width / 2.0 + o.offset + 0.04;
			EXPECT_NEAR (bars[k].hi[0] - bars[k].lo[0], 2.0 * (std::sqrt (std::max (0.0, reach * reach - above * above)) - o.offset), above > 0.0 ? 2e-2 : clear);
		}
		EXPECT_EQ (uprights.size (), o.width > 1.0 + 1e-6 ? 1u : 0u) << o.width;
		for (const Bounds &u : uprights)
		{
			EXPECT_NEAR (u.hi[0] - u.lo[0], 0.03, clear);
			EXPECT_NEAR (u.lo[2], -0.04, clear);
			EXPECT_NEAR (u.hi[2], o.height + 0.04, clear);
			EXPECT_NEAR (u.lo[1], depth - 0.009, clear);
			EXPECT_NEAR (u.hi[1], depth + 0.0015, clear);
		}
	}
	EXPECT_EQ (used, all) << "verre ou barre hors d'une fenetre";
	return glazed;
}

// Nombre de fenetres vitrees de l'abside, a l'est de tous les murs droits.
inline std::size_t ApseGlass (const Model &m)
{
	double east = -1e9;
	for (const Piece &p : m.pieces)
		if (p.terminal == "roman.mur")
			east = std::max (east, BoundsOf (p).hi[0]);
	std::size_t count = 0;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		count += m.matters[i].front () == Matter::Glass && BoundsOf (m.pieces[i]).hi[0] > east ? 1 : 0;
	return count;
}

// Vitrages de chaque abside, tous ou aucun (RM-59), juges sur le mur courbe : les bouts des barlotieres, scellees de 0,04 m et posees dans la
// fenetre, vitree ou non, y sont a 0,015 m au moins de son parement exterieur si elle l'est, a moins de 0,05 m sinon.
inline void ExpectApseGlazing (const Model &m, const std::vector<Opening> &openings)
{
	std::vector<Facet> wall;
	std::size_t first = 0;
	for (const Piece &p : m.pieces)
	{
		if (p.terminal == "roman.abside")
			wall.insert (wall.end (), m.facets.begin () + static_cast<std::ptrdiff_t> (first), m.facets.begin () + static_cast<std::ptrdiff_t> (first + p.f.size ()));
		first += p.f.size ();
	}
	const UpRay solid (wall);
	// Verres et fenetres de chaque abside.
	std::map<int, std::array<std::size_t, 2>> apses;
	std::size_t all = 0;
	const auto glazed = [&] (const Opening &o) {
		for (std::size_t i = 0; i < m.pieces.size (); ++i)
			if (m.matters[i].front () == Matter::Glass)
			{
				const Bounds b = BoundsOf (m.pieces[i]);
				if (std::hypot ((b.lo[0] + b.hi[0]) / 2.0 - o.foot[0], (b.lo[1] + b.hi[1]) / 2.0 - o.foot[1]) < 0.3 * m.values.at ("epaisseur") + 0.05)
					return true;
			}
		return false;
	};
	for (const Opening &o : openings)
	{
		if (o.apse < 0)
			continue;
		const std::size_t glass = glazed (o) ? 1 : 0;
		apses[o.apse][0] += glass;
		++apses[o.apse][1];
		all += glass;
		const auto inside = [&] (double margin) {
			const double depth = 0.3 * m.values.at ("epaisseur") - 0.032 - margin, z = o.Springing () / 2.0;
			for (const double side : {-1.0, 1.0})
			{
				const double u = side * (o.width / 2.0 + 0.04);
				if (solid.From ({o.foot[0] + u * o.across[0] - depth * o.out[0], o.foot[1] + u * o.across[1] - depth * o.out[1], o.foot[2] + z}).winding <= 0)
					return false;
			}
			return true;
		};
		if (glass > 0)
			EXPECT_TRUE (inside (0.015)) << "barlotieres trop pres du dehors";
		else
			EXPECT_FALSE (inside (0.05)) << "vitrage de l'abside omis sans raison";
	}
	EXPECT_EQ (all, ApseGlass (m)) << "verre hors des fenetres";
	for (const auto &[apse, counts] : apses)
		EXPECT_TRUE (counts[0] == 0 || counts[0] == counts[1]) << "abside " << apse << " : " << counts[0] << " vitrages, " << counts[1] << " fenetres";
}

} // namespace romanesque_checks
