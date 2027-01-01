#include <cgarchi/gothic_church_print.h>

#include <algorithm>
#include <any>
#include <array>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <tuple>
#include <utility>

#include <cgarchi/shape_grammar_core_language.h>   // GrammarError
#include <cgarchi/shape_grammar_gothic.h>
#include <cgarchi/shape_grammar_roman.h>

#include "mesh.h"

namespace cgarchi
{

namespace sg = shape_grammar;

namespace
{

constexpr double kThickestWeb = 0.2;    // m : borne de `voutain` dans grammar_gothic_church.grammar
// m, d'equerre a la pente : comme les voutains, a 0,8 mm jusqu'au 1/250. A la plus forte pente de `comble`, 2,15, l'egout descend
// alors de 0,22 m et laisse voir la corniche, qui a 0,33 m sous le toit.
constexpr double kThickestRoof = 0.2;
constexpr double kFacing = 0.5;         // cosinus : un dos plus incline sur le dessous est celui d'une autre partie du voutain,
constexpr double kNear = 2.0 * kThickestWeb;   // m : comme un dos plus eloigne
constexpr double kProbe = 1e-3;         // m : hors du voutain, pour savoir si une autre piece le double
constexpr int    kGrid = 6;             // points par cote, dans une part de dessous

std::string Text (double value, const char *format = "%.2g")
{
	char text[32];
	std::snprintf (text, sizeof text, format, value);
	return text;
}

// `value` a deux chiffres significatifs, ou au plus petit nombre qui la laisse sous `limit`.
std::string Below (double value, double limit)
{
	std::string text = Text (value);
	for (int digits = 3; digits < 12 && value < limit && std::stod (text) >= limit; ++digits)
		text = Text (value, ("%." + std::to_string (digits) + "g").c_str ());
	return text;
}

// « <a> a <b> m », a trois chiffres significatifs, ou au plus petit nombre qui les distingue.
std::string Between (double a, double b)
{
	std::string from = Text (a, "%.3g"), to = Text (b, "%.3g");
	for (int digits = 4; digits < 12 && from == to; ++digits)
	{
		const std::string format = "%." + std::to_string (digits) + "g";
		from = Text (a, format.c_str ());
		to = Text (b, format.c_str ());
	}
	return from + " a " + to + " m";
}

// gothic-church/v2 au toit de la nef epaissi de `extra` par-dessous, compte d'aplomb.
std::shared_ptr<const sg::GrammarTree> WithThickerRoof (double extra)
{
	const std::string line = "let surepaisseurToit = 0";
	std::string text (sg::GothicChurchGrammarText ());
	const std::size_t at = text.find (line);
	if (at == std::string::npos)
		throw std::logic_error ("grammaire gothique sans surepaisseurToit");
	text.replace (at, line.size (), "let surepaisseurToit = " + Text (extra, "%.12f"));
	auto registry = std::make_shared<sg::LibraryRegistry> ();
	registry->Add (sg::RomanLibrary ());
	registry->Add (sg::GothicLibrary ());
	return sg::LoadGrammar (text, "embedded:grammar_gothic_church.grammar", registry);
}

using Vector = std::array<double, 3>;

Vector Minus (const Vector &a, const Vector &b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
double Dot (const Vector &a, const Vector &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
Vector Cross (const Vector &a, const Vector &b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }

struct Face
{
	std::array<Vector, 3> p;
	Vector                normal;   // unitaire, vers le dehors ; nulle pour une face sans aire
	Vector                low, high;
};

// Piece fermee et orientee vers le dehors.
struct Body
{
	std::vector<Face> faces;
	std::size_t       soffit = 0;   // RomanPiece::soffit
	Vector            low {HUGE_VAL, HUGE_VAL, HUGE_VAL}, high {-HUGE_VAL, -HUGE_VAL, -HUGE_VAL};

	// Compte des faces au-dessus du point ; une arete partagee n'en touche qu'une.
	bool Holds (const Vector &q) const
	{
		for (std::size_t c = 0; c < 3; ++c)
			if (!(q[c] > low[c]) || !(q[c] < high[c]))
				return false;
		int count = 0;
		for (const Face &f : faces)
		{
			bool inside = false;
			for (std::size_t i = 0; i < 3; ++i)
			{
				const Vector &a = f.p[i], &b = f.p[(i + 1) % 3];
				if ((a[1] > q[1]) != (b[1] > q[1]) && q[0] < a[0] + (q[1] - a[1]) / (b[1] - a[1]) * (b[0] - a[0]))
					inside = !inside;
			}
			if (inside && f.normal[2] != 0.0 && Dot (Minus (f.p[0], q), f.normal) / f.normal[2] > 0.0)
				count += f.normal[2] > 0.0 ? 1 : -1;
		}
		return count > 0;
	}
};

std::vector<Body> BodiesOf (const sg::MeshSink &sink)
{
	const std::vector<float> &v = sink.Vertices ();
	const std::vector<unsigned> &f = sink.Faces ();
	std::vector<Body> bodies;
	for (const sg::MeshPart &part : sink.Parts ())
	{
		Body &body = bodies.emplace_back ();
		if (const sg::RomanPiece *piece = std::any_cast<sg::RomanPiece> (&part.tag))
			body.soffit = piece->soffit;
		body.faces.resize (part.faceCount);
		for (std::size_t i = 0; i < body.faces.size (); ++i)
		{
			Face &face = body.faces[i];
			for (std::size_t c = 0; c < 3; ++c)
			{
				for (std::size_t k = 0; k < 3; ++k)
					face.p[k][c] = v[3 * static_cast<std::size_t> (f[3 * (part.firstFace + i) + k]) + c];
				std::tie (face.low[c], face.high[c]) = std::minmax ({face.p[0][c], face.p[1][c], face.p[2][c]});
				body.low[c] = std::min (body.low[c], face.low[c]);
				body.high[c] = std::max (body.high[c], face.high[c]);
			}
			face.normal = Cross (Minus (face.p[1], face.p[0]), Minus (face.p[2], face.p[0]));
			const double size = std::sqrt (Dot (face.normal, face.normal));
			for (double &c : face.normal)
				c = size > 0.0 ? c / size : 0.0;
		}
	}
	return bodies;
}

// Part d'un dessous qui a une meme face du dos derriere elle.
struct Overlap
{
	std::size_t         web;       // rang de la piece
	const Face         *front, *back;
	std::vector<Vector> outline;   // dans le plan de `front`
	double              least;     // epaisseur la plus faible, a un de ses angles
};

// Du point `q` de `front` au plan de `back`, le long de la normale de `front`.
double Depth (const Face &front, const Face &back, const Vector &q)
{
	return Dot (Minus (q, back.p[0]), back.normal) / Dot (front.normal, back.normal);
}

// `back` ramenee dans le plan de `front`, coupee par ses trois cotes. Vide si elle ne ferme pas la matiere derriere `front`.
Overlap OverlapOf (std::size_t web, const Face &front, const Face &back)
{
	Overlap o {web, &front, &back, {}, HUGE_VAL};
	for (std::size_t c = 0; c < 3; ++c)
		if (back.low[c] > front.high[c] + kNear || back.high[c] < front.low[c] - kNear)
			return o;
	if (!(Dot (front.normal, back.normal) < -kFacing))
		return o;
	std::vector<Vector> kept;
	for (const Vector &q : back.p)
	{
		const double off = Dot (Minus (q, front.p[0]), front.normal);
		o.outline.push_back ({q[0] - off * front.normal[0], q[1] - off * front.normal[1], q[2] - off * front.normal[2]});
	}
	for (std::size_t i = 0; i < 3 && !o.outline.empty (); ++i)
	{
		const Vector inward = Cross (front.normal, Minus (front.p[(i + 1) % 3], front.p[i]));
		const auto side = [&] (const Vector &q) { return Dot (Minus (q, front.p[i]), inward); };
		kept.clear ();
		for (std::size_t k = 0; k < o.outline.size (); ++k)
		{
			const Vector &a = o.outline[k], &b = o.outline[(k + 1) % o.outline.size ()];
			const double from = side (a), to = side (b);
			if (from >= 0.0)
				kept.push_back (a);
			if ((from >= 0.0) != (to >= 0.0))
			{
				const double t = from / (from - to);
				kept.push_back ({a[0] + t * (b[0] - a[0]), a[1] + t * (b[1] - a[1]), a[2] + t * (b[2] - a[2])});
			}
		}
		o.outline.swap (kept);
	}
	for (const Vector &q : o.outline)
		o.least = std::min (o.least, Depth (front, back, q));
	return o;
}

} // namespace

GothicPrintPlan PlanGothicPrint (const sg::GrammarParameters &parameters, double scale)
{
	sg::CheckPrintScale (scale);
	GothicPrintPlan plan;
	plan.grammar = sg::GothicChurchGrammar ();
	const sg::Instance instance = sg::Instantiate (plan.grammar, parameters);
	plan.parameters = instance.parameters;
	const auto let = [&instance] (const char *name) { return instance.globals.at (name).number; };
	const auto printed = [scale] (double metres) { return metres * 1000.0 / scale; };
	const auto millimetres = [&printed] (double metres) { return Below (printed (metres), kLeastPrintedMm * (1.0 - 1e-9)); };
	const auto thin = [&printed] (double metres) { return printed (metres) < kLeastPrintedMm * (1.0 - 1e-9); };

	if (plan.parameters.at ("vitrages") == "oui")
	{
		plan.parameters["vitrages"] = "non";
		plan.notes.push_back ("vitrages et barlotieres retires a toute echelle : " + Text (printed (let ("epVerre"))) + " et " + Text (printed (let ("epBarre"))) + " mm imprimes");
	}
	if (plan.parameters.at ("charpente") == "oui")
	{
		plan.parameters["charpente"] = "non";
		plan.notes.push_back ("charpente retiree a toute echelle : elle ne se voit que par les jours de la facade");
	}
	double web = std::stod (plan.parameters.at ("voutain"));
	if (thin (web))
	{
		const double wanted = std::min (kLeastPrintedMm * scale / 1000.0, kThickestWeb);
		if (wanted > web)
		{
			plan.parameters["voutain"] = Text (wanted, "%.6g");
			try { sg::Instantiate (plan.grammar, plan.parameters); }
			catch (const sg::GrammarError &e)
			{
				const std::string what = e.what (), prefix = e.Source () + ", l. " + std::to_string (e.Line ()) + " : ";
				throw sg::GrammarError (e.Category (), e.Subject (), e.Source (), {e.Line (), e.Column ()},
				                        (what.rfind (prefix, 0) == 0 ? what.substr (prefix.size ()) : what) + ", une fois les voutains epaissis de " + Between (web, wanted) +
				                            " pour l'impression au 1/" + Text (scale, "%g") + " ; imprimer plus grand ou changer ce reglage");
			}
			plan.notes.push_back ("voutains epaissis de " + Between (web, wanted) + ", soit " + millimetres (wanted) + " mm imprimes");
			web = wanted;
		}
	}
	const double upright = std::hypot (1.0, std::stod (plan.parameters.at ("comble")));   // epaisseur d'aplomb, pour un metre d'equerre
	double roof = let ("epaisseurToit") / upright;
	if (const double wanted = std::min (kLeastPrintedMm * scale / 1000.0, kThickestRoof); thin (roof) && wanted > roof)
	{
		plan.grammar = WithThickerRoof (wanted * upright - let ("epaisseurToit"));
		plan.notes.push_back ("toit de la nef epaissi par-dessous de " + Between (roof, wanted) + ", soit " + millimetres (wanted) + " mm imprimes");
		roof = wanted;
	}

	std::string left;
	const auto report = [&] (const std::string &what, double metres) {
		if (thin (metres))
			left += (left.empty () ? "" : ", ") + what + " " + millimetres (metres) + " mm";
	};
	report ("voutains", web);
	report ("toit de la nef", roof);
	report ("toits des bas-cotes", let ("epaisseurAppentis") / std::hypot (1.0, let ("appentis")));
	if (plan.parameters.at ("lancettes") != "1" || plan.parameters.at ("facade") == "nue")   // sinon aucun remplage, hors la rose
		report ("meneaux", let (plan.parameters.at ("lancettes") == "2" ? "meneau" : "meneauSecond"));   // la fenetre de la facade a toujours quatre lancettes
	report ("colonnettes", 2.0 * let ("rayonColonnette"));
	report ("ogives", let ("ogiveLargeur"));
	if (!left.empty ())
		plan.notes.push_back ("sous " + Text (kLeastPrintedMm) + " mm a cette echelle, et laisses tels : " + left);
	return plan;
}

double ThinnestWeb (const sg::MeshSink &sink)
{
	const std::vector<Body> bodies = BodiesOf (sink);
	std::vector<Overlap> overlaps;
	std::vector<std::vector<const Body *>> around (bodies.size ());   // d'un voutain, pieces qui peuvent le doubler
	for (std::size_t w = 0; w < bodies.size (); ++w)
	{
		const Body &web = bodies[w];
		if (web.soffit == 0)
			continue;
		for (const Body &b : bodies)
		{
			bool apart = false;
			for (std::size_t c = 0; c < 3; ++c)
				apart = apart || b.low[c] > web.high[c] + kProbe || b.high[c] < web.low[c] - kProbe;
			if (!apart)
				around[w].push_back (&b);
		}
		for (std::size_t i = 0; i < web.soffit; ++i)
			for (std::size_t j = web.soffit; j < 2 * web.soffit; ++j)
				if (Overlap o = OverlapOf (w, web.faces[i], web.faces[j]); o.least > 0.0 && o.outline.size () > 2)
					overlaps.push_back (std::move (o));
	}
	std::sort (overlaps.begin (), overlaps.end (), [] (const Overlap &a, const Overlap &b) { return a.least < b.least; });

	// Le point a `ahead` devant `q` est-il a l'air libre ?
	const auto open = [&around] (const Overlap &o, Vector q, double ahead) {
		for (std::size_t c = 0; c < 3; ++c)
			q[c] += ahead * o.front->normal[c];
		return std::none_of (around[o.web].begin (), around[o.web].end (), [&q] (const Body *b) { return b->Holds (q); });
	};
	double least = HUGE_VAL;
	for (const Overlap &o : overlaps)
	{
		if (o.least >= least)
			break;
		Vector centre {};
		for (const Vector &q : o.outline)
			for (std::size_t c = 0; c < 3; ++c)
				centre[c] += q[c] / static_cast<double> (o.outline.size ());
		for (std::size_t k = 0; k < o.outline.size (); ++k)
			for (int i = 0; i <= kGrid; ++i)
				for (int j = 0; i + j <= kGrid; ++j)
				{
					// Un rien en deca du bord : un point d'une arete serait a la fois dedans et dehors.
					const double u = 0.999 * i / kGrid, w = 0.999 * j / kGrid;
					const Vector &a = o.outline[k], &b = o.outline[(k + 1) % o.outline.size ()];
					Vector q;
					for (std::size_t c = 0; c < 3; ++c)
						q[c] = centre[c] + u * (a[c] - centre[c]) + w * (b[c] - centre[c]);
					if (const double depth = Depth (*o.front, *o.back, q); depth < least && open (o, q, kProbe) && open (o, q, -depth - kProbe))
						least = depth;
				}
	}
	return least;
}

RomanesqueDerivation DeriveGothicChurchForPrint (const sg::GrammarParameters &parameters, const PrintOptions &options)
{
	GothicPrintPlan plan = PlanGothicPrint (parameters, options.sizes.scale);
	double web = HUGE_VAL;
	RomanesqueDerivation d = DeriveRomanesque (plan.grammar, plan.parameters, &options, [&web] (const sg::MeshSink &sink) { web = ThinnestWeb (sink); });
	d.notes = std::move (plan.notes);
	const double least = web * 1000.0 / options.sizes.scale;
	if (least < kLeastPrintedMm * (1.0 - 1e-9))
		d.notes.push_back ("voutains de " + Below (least, kLeastPrintedMm) + " mm au plus mince, entre deux facettes");
	return d;
}

} // namespace cgarchi
