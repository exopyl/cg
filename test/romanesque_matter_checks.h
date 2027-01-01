#pragma once

// Controles des matieres communs aux tests de l'architecture romane : faces d'un
// edifice avec leur matiere, points devant une face, rayon vertical.

#include <algorithm>
#include <any>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <cgarchi/romanesque_materials.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_roman.h>

#include "romanesque_mesh_checks.h"

namespace romanesque_checks
{

namespace sg = cgarchi::shape_grammar;
using cgarchi::romanesque::Matter;

struct Facet
{
	std::array<V3, 3> p;
	V3                n;      // unitaire
	double            area;
	Matter            matter;
	std::string       terminal;
	bool              bay = false;   // joue, ressaut ou passage d'une baie
};

struct Model
{
	std::vector<Piece>           pieces;
	std::vector<sg::FaceMatters> matters;
	std::vector<Facet>           facets;
	std::map<std::string, double> values;   // reels de l'instance
	sg::GrammarParameters        choices;   // ses reglages, tous
};

// Edifice derive de la grammaire `tree`.
inline Model ModelOf (const std::shared_ptr<const sg::GrammarTree> &tree, const sg::GrammarParameters &params)
{
	const sg::Instance instance = sg::Instantiate (tree, params);
	sg::MeshSink sink;
	sg::Derive (instance, sink);
	Model m;
	for (const sg::MeshPart &part : sink.Parts ())
	{
		const auto *tag = std::any_cast<sg::RomanPiece> (&part.tag);
		m.pieces.push_back (PieceOf (part.terminal, sink.Vertices (), part.firstVertex, part.vertexCount, sink.Faces (), part.firstFace, part.faceCount));
		m.matters.push_back (tag ? tag->matters : sg::FaceMatters ());
		const Piece &piece = m.pieces.back ();
		if (m.matters.back ().size () != piece.f.size ())
		{
			ADD_FAILURE () << part.terminal << " : " << m.matters.back ().size () << " matieres, " << piece.f.size () << " faces";
			m.matters.back ().assign (piece.f.size (), Matter::Rubble);
		}
		for (std::size_t f = 0; f < piece.f.size (); ++f)
		{
			Facet facet {{piece.v[piece.f[f][0]], piece.v[piece.f[f][1]], piece.v[piece.f[f][2]]}, {}, 0.0, m.matters.back ()[f], part.terminal, tag && !tag->roles.empty () && tag->roles[f] == cgarchi::romanesque::WallFace::Bay};
			facet.n = Cross (Sub (facet.p[1], facet.p[0]), Sub (facet.p[2], facet.p[0]));
			const double l = Length (facet.n);
			for (double &c : facet.n)
				c /= l;
			facet.area = l / 2.0;
			m.facets.push_back (facet);
		}
	}
	m.choices = instance.parameters;
	for (const auto &[name, text] : instance.parameters)
		if (!text.empty () && (std::isdigit (static_cast<unsigned char> (text[0])) != 0))
			m.values[name] = std::stod (text);
	return m;
}

// Rayon vertical vers le haut, par colonnes de triangles.
class UpRay
{
public:
	explicit UpRay (const std::vector<Facet> &facets) : m_facets (facets)
	{
		if (facets.empty ())
			return;
		std::array<long, 2> high = {Cell (facets[0].p[0][0]), Cell (facets[0].p[0][1])};
		m_low = high;
		for (const Facet &f : facets)
			for (const V3 &p : f.p)
				for (std::size_t k = 0; k < 2; ++k)
				{
					m_low[k] = std::min (m_low[k], Cell (p[k]));
					high[k] = std::max (high[k], Cell (p[k]));
				}
		m_size = {high[0] - m_low[0] + 1, high[1] - m_low[1] + 1};
		m_cells.resize (static_cast<std::size_t> (m_size[0]) * static_cast<std::size_t> (m_size[1]));
		for (std::size_t i = 0; i < facets.size (); ++i)
		{
			if (std::fabs (facets[i].n[2]) < 1e-9)
				continue;
			const auto &p = facets[i].p;
			for (long cx = Cell (std::min ({p[0][0], p[1][0], p[2][0]})); cx <= Cell (std::max ({p[0][0], p[1][0], p[2][0]})); ++cx)
				for (long cy = Cell (std::min ({p[0][1], p[1][1], p[2][1]})); cy <= Cell (std::max ({p[0][1], p[1][1], p[2][1]})); ++cy)
					m_cells[Rank (cx, cy)].push_back (i);
		}
	}

	struct Result
	{
		int  winding = 0;   // pieces fermees qui contiennent le depart
		bool sky = true;    // rien au-dessus
	};

	Result From (const V3 &q) const
	{
		Result r;
		const long cx = Cell (q[0]), cy = Cell (q[1]);
		if (cx < m_low[0] || cy < m_low[1] || cx >= m_low[0] + m_size[0] || cy >= m_low[1] + m_size[1])
			return r;
		for (const std::size_t i : m_cells[Rank (cx, cy)])
		{
			const Facet &f = m_facets[i];
			const double sign = f.n[2] > 0.0 ? 1.0 : -1.0;
			bool in = true;
			for (int k = 0; k < 3 && in; ++k)
			{
				const V3 &a = f.p[k], &b = f.p[(k + 1) % 3];
				in = sign * ((b[0] - a[0]) * (q[1] - a[1]) - (b[1] - a[1]) * (q[0] - a[0])) > 0.0;
			}
			if (!in || Dot (f.n, Sub (f.p[0], q)) * sign <= 0.0)
				continue;
			r.sky = false;
			r.winding += f.n[2] > 0.0 ? 1 : -1;
		}
		return r;
	}

private:
	static long Cell (double x) { return static_cast<long> (std::floor (x / 0.25)); }
	std::size_t Rank (long cx, long cy) const { return static_cast<std::size_t> ((cx - m_low[0]) * m_size[1] + cy - m_low[1]); }

	const std::vector<Facet>             &m_facets;
	std::array<long, 2>                   m_low {}, m_size {};
	std::vector<std::vector<std::size_t>> m_cells;
};

// Points d'une face, espaces d'au plus 0,3 m, a 1 mm devant elle ; decales de
// quelques micrometres pour qu'un rayon n'aille pas dans une arete.
inline std::vector<V3> PointsBefore (const Facet &f)
{
	double longest = 0.0;
	for (int k = 0; k < 3; ++k)
		longest = std::max (longest, Length (Sub (f.p[k], f.p[(k + 1) % 3])));
	const int n = std::max (1, static_cast<int> (std::ceil (longest / 0.3)));
	std::vector<V3> points;
	for (int i = 0; i < n; ++i)
		for (int j = 0; i + j < n; ++j)
		{
			const double a = (i + 1.0 / 3.0) / n, b = (j + 1.0 / 3.0) / n;
			V3 q;
			for (int k = 0; k < 3; ++k)
				q[k] = f.p[0][k] + a * (f.p[1][k] - f.p[0][k]) + b * (f.p[2][k] - f.p[0][k]) + 1e-3 * f.n[k];
			points.push_back ({q[0] + 7.3e-6, q[1] + 4.1e-6, q[2]});
		}
	return points;
}

struct Tally
{
	std::size_t tested = 0, bad = 0;
};

// Points des aretes ou enduit et moellon d'un meme plan se rencontrent ; `bad` :
// ceux qui ne sont dans aucune piece, donc une limite visible au milieu d'un
// parement, meme etroite.
inline Tally VisibleSeams (const Model &m)
{
	const UpRay ray (m.facets);
	Tally tally;
	std::size_t first = 0;
	for (const Piece &piece : m.pieces)
	{
		std::map<std::pair<unsigned, unsigned>, std::size_t> faceOf;
		for (std::size_t f = 0; f < piece.f.size (); ++f)
			for (int k = 0; k < 3; ++k)
				faceOf[{piece.f[f][k], piece.f[f][(k + 1) % 3]}] = first + f;
		for (const auto &[edge, face] : faceOf)
		{
			const Facet &a = m.facets[face], &b = m.facets[faceOf.at ({edge.second, edge.first})];
			if (a.matter != Matter::Plaster || b.matter != Matter::Rubble || Dot (a.n, b.n) < 1.0 - 1e-6)
				continue;
			const V3 &p = piece.v[edge.first], &q = piece.v[edge.second];
			const int n = std::max (1, static_cast<int> (std::ceil (Length (Sub (q, p)) / 0.1)));
			for (int i = 0; i < n; ++i)
			{
				const double t = (i + 0.5) / n;
				V3 at;
				for (int k = 0; k < 3; ++k)
					at[k] = p[k] + t * (q[k] - p[k]) + 1e-3 * a.n[k];
				++tally.tested;
				tally.bad += ray.From ({at[0] + 7.3e-6, at[1] + 4.1e-6, at[2]}).winding > 0 ? 0 : 1;
			}
		}
		first += piece.f.size ();
	}
	return tally;
}

// Faces de la moitie sud ; `bad` : celles dont le centre n'a pas, a son point
// symetrique, a 5 mm pres, une face de meme matiere et de normale symetrique, au
// cosinus 1 - `turn` pres : les quadrilateres gauches des appuis de l'abside sont coupes selon une
// diagonale qui n'est pas symetrique, d'autant plus que la fenetre est grande.
inline Tally UnmirroredMatters (const Model &m, double turn = 1e-3)
{
	Tally tally;
	for (const Facet &f : m.facets)
	{
		const V3 c = {(f.p[0][0] + f.p[1][0] + f.p[2][0]) / 3.0, -(f.p[0][1] + f.p[1][1] + f.p[2][1]) / 3.0, (f.p[0][2] + f.p[1][2] + f.p[2][2]) / 3.0};
		if (c[1] < 1e-3)
			continue;
		++tally.tested;
		const V3 n = {f.n[0], -f.n[1], f.n[2]};
		const bool found = std::any_of (m.facets.begin (), m.facets.end (), [&] (const Facet &g) {
			if (g.matter != f.matter || Dot (g.n, n) < 1.0 - turn || std::fabs (Dot (g.n, Sub (c, g.p[0]))) > 5e-3)
				return false;
			for (int k = 0; k < 3; ++k)
				if (!(Dot (g.n, Cross (Sub (g.p[(k + 1) % 3], g.p[k]), Sub (c, g.p[k]))) > -1e-5))
					return false;
			return true;
		});
		tally.bad += found ? 0 : 1;
	}
	return tally;
}

} // namespace romanesque_checks
