#include <cgarchi/gothic_rose_drawings.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <system_error>

#include "clipper2/clipper.h"

#include <cgarchi/architecture_gothic_region.h>
#include <cgarchi/gothic_rose.h>

namespace cgarchi::shape_grammar
{

namespace
{

void RequireStone (const RoseDerivationContext &context)
{
	if (!context.stoneDone)
		throw std::invalid_argument ("rose : calques absents, rose.pierre n'a pas ete calcule");
}

Clipper2Lib::PathsD Paths (const std::vector<GothicRing> &rings)
{
	Clipper2Lib::PathsD paths;
	paths.reserve (rings.size ());
	for (const GothicRing &ring : rings)
	{
		Clipper2Lib::PathD path;
		path.reserve (ring.size ());
		for (const Vector2d &v : ring)
			path.emplace_back (v.x, v.y);
		paths.push_back (std::move (path));
	}
	return paths;
}

// Ecriture la plus courte qui se relit a l'identique, independante de la locale.
std::string Number (double x)
{
	char buffer[64];
	const std::to_chars_result written = std::to_chars (buffer, buffer + sizeof buffer, x + 0.0);
	if (written.ec != std::errc ())
		throw std::logic_error ("rose : nombre du SVG non ecrit par std::to_chars");
	return std::string (buffer, written.ptr);
}

// Epaisseur du trait du calque `lignes`, unites canoniques (diametre / 1000) ;
// le viewBox deborde du disque de sa moitie.
constexpr double kLineWidth = 0.2;

std::string PathData (const std::vector<GothicRing> &rings)
{
	std::string d;
	for (const GothicRing &ring : rings)
	{
		if (ring.empty ())
			continue;
		for (std::size_t i = 0; i < ring.size (); ++i)
		{
			d += d.empty () ? "M" : (i == 0 ? " M" : " L");
			d += Number (ring[i].x);
			d += ' ';
			d += Number (-ring[i].y);
		}
		d += " Z";
	}
	return d;
}

// Texte d'un element XML : & < > " echappes.
std::string XmlText (std::string_view text)
{
	std::string s;
	s.reserve (text.size ());
	for (char c : text)
		switch (c)
		{
		case '&': s += "&amp;"; break;
		case '<': s += "&lt;"; break;
		case '>': s += "&gt;"; break;
		case '"': s += "&quot;"; break;
		default: s += c;
		}
	return s;
}

// Boite englobante des sommets de `rings` ; leve std::invalid_argument s'il n'y
// en a aucun.
roughness::Window BoundingWindow (const std::vector<GothicRing> &rings)
{
	const double inf = std::numeric_limits<double>::infinity ();
	roughness::Window w {inf, inf, -inf, -inf};
	for (const GothicRing &ring : rings)
		for (const Vector2d &v : ring)
		{
			w.xMin = std::min (w.xMin, v.x);
			w.yMin = std::min (w.yMin, v.y);
			w.xMax = std::max (w.xMax, v.x);
			w.yMax = std::max (w.yMax, v.y);
		}
	if (!(w.xMin < w.xMax && w.yMin < w.yMax))
		throw std::invalid_argument ("rose : dessin vide, aucune fenetre");
	return w;
}

} // namespace

roughness::Window RoseDiskWindow ()
{
	const double r = rose::kCanonicalDiameter / 2.0;
	return {-r, -r, r, r};
}

RoseLayerAreas MeasureRoseAreas (const RoseDerivationContext &context)
{
	RequireStone (context);
	RoseLayerAreas a;
	a.stone = Clipper2Lib::Area (Paths (context.stone));
	a.glass = Clipper2Lib::Area (Paths (context.glass));
	a.frame = Clipper2Lib::Area (Clipper2Lib::Union (Paths ({context.frame}), Clipper2Lib::FillRule::NonZero,
	                                                 kGothicClipperPrecision));
	a.gap = std::fabs (a.stone + a.glass - a.frame);
	return a;
}

std::string_view RoseSvgDefaultTitle ()
{
	return "rose : pierre, verre, lignes (repere canonique, diametre 200)";
}

std::string RoseLayersToSvg (const RoseDerivationContext &context)
{
	return RoseLayersToSvg (context, RoseSvgDefaultTitle ());
}

std::string RoseLayersToSvg (const RoseDerivationContext &context, std::string_view title)
{
	RequireStone (context);
	const double r = rose::kCanonicalDiameter / 2.0 + kLineWidth / 2.0;
	std::string svg = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
	svg += "<svg xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\" viewBox=\"" + Number (-r) + " " + Number (-r) + " " +
	       Number (2.0 * r) + " " + Number (2.0 * r) + "\"";
	if (context.scale)
	{
		const std::string size = Number (*context.scale * 2.0 * r * 1000.0) + "mm";
		svg += " width=\"" + size + "\" height=\"" + size + "\"";
	}
	svg += ">\n";
	svg += "  <title>" + XmlText (title) + "</title>\n";
	svg += "  <g id=\"verre\" fill=\"#9ec5e8\" fill-rule=\"evenodd\" stroke=\"none\">\n    <path d=\"" +
	       PathData (context.glass) + "\"/>\n  </g>\n";
	svg += "  <g id=\"pierre\" fill=\"#b9a88c\" fill-rule=\"evenodd\" stroke=\"none\">\n    <path d=\"" +
	       PathData (context.stone) + "\"/>\n  </g>\n";
	svg += "  <g id=\"lignes\" fill=\"none\" stroke=\"#000000\" stroke-width=\"" + Number (kLineWidth) +
	       "\" stroke-linejoin=\"round\">\n"
	       "    <path d=\"" +
	       PathData (context.stone) + "\"/>\n  </g>\n";
	svg += "</svg>\n";
	return svg;
}

RoseRoughness MeasureRoseRoughness (const RoseDerivationContext &context)
{
	RequireStone (context);
	const roughness::Window window = RoseDiskWindow ();
	RoseRoughness r;
	r.stone = roughness::Measure (roughness::FilledBitmap (context.stone, window));
	r.glass = roughness::Measure (roughness::FilledBitmap (context.glass, window));
	r.lines = roughness::Measure (roughness::LineBitmap (context.stone, window));
	return r;
}

RoseShFramedRoughness MeasureRoseRoughnessShFraming (const RoseDerivationContext &context)
{
	RequireStone (context);
	const double drawn = rose::kCanonicalRadius / kShVoidToDrawnRadius;
	std::vector<GothicRing> stone {rose::circleRing (drawn, 4, 0.0).points};
	stone.insert (stone.end (), context.glass.begin (), context.glass.end ());

	RoseShFramedRoughness r;
	r.stoneWindow = {-drawn, -drawn, drawn, drawn};
	r.glassWindow = BoundingWindow (context.glass);
	r.stone = roughness::Measure (roughness::FilledBitmap (stone, r.stoneWindow));
	r.glass = roughness::Measure (roughness::FilledBitmap (context.glass, r.glassWindow));
	return r;
}

} // namespace cgarchi::shape_grammar
