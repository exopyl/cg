#include <cgarchi/classical_greek_cella_plan.h>

#include <array>
#include <cfloat>
#include <cmath>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/classical_greek_prism_detail.h>
#include "mesh.h"

namespace cgarchi
{
namespace classical
{

namespace
{

[[noreturn]] void Fail (const std::string &field, const std::string &rule)
{
	throw std::invalid_argument ("Cella : 'cellaPlan." + field + "' " + rule);
}

std::string Indexed (const char *name, std::size_t i)
{
	return std::string (name) + "[" + std::to_string (i) + "]";
}

void RequireShape (const CellaPlanSettings &s)
{
	if (s.stepHeights.empty ())
		Fail ("stepHeights", "est vide : la cella pose sur au moins un degre");
	if (s.stepHeights.size () > kCellaPlanMaxSteps)
		Fail ("stepHeights", "compte plus de kCellaPlanMaxSteps degres");
	if (s.treads.size () + 1 != s.stepHeights.size ())
		Fail ("treads", "n'a pas un giron de moins que de degres");
	if (s.crossWalls.size () < 2)
		Fail ("crossWalls", "a moins de deux murs transversaux : aucune salle");
	if (s.crossWalls.size () > kCellaPlanMaxCrossWalls)
		Fail ("crossWalls", "compte plus de kCellaPlanMaxCrossWalls murs transversaux");
	if (s.roomLengths.size () + 1 != s.crossWalls.size ())
		Fail ("roomLengths", "n'a pas une longueur par salle (une de moins que de murs transversaux)");
	std::size_t deduced = 0;
	for (const std::optional<double> &length : s.roomLengths)
		deduced += length ? 0 : 1;
	if (deduced != 1)
		Fail ("roomLengths", "doit laisser exactement une salle sans longueur : celle que la chaine deduit (registre PA-19)");
	if (!(s.naosRoom < s.roomLengths.size ()))
		Fail ("naosRoom", "ne designe aucune salle");
}

// Une longueur est dans [FLT_MIN, kKrepisMaxLength], comme celles de la krepis : avec les bornes des comptes
// (kCellaPlanMaxSteps, kCellaPlanMaxCrossWalls), toute cote de la disposition reste finie en float.
void RequireLength (const std::string &field, double value)
{
	if (!(std::isfinite (value) && value > 0.0))
		Fail (field, "n'est pas une longueur finie > 0");
	if (!(value >= static_cast<double> (FLT_MIN) && value <= kKrepisMaxLength))
		Fail (field, "est hors de la plage des longueurs representables en float");
}

void RequireLengths (const CellaPlanSettings &s)
{
	for (std::size_t k = 0; k < s.stepHeights.size (); ++k)
		RequireLength (Indexed ("stepHeights", k), s.stepHeights[k]);
	for (std::size_t k = 0; k < s.treads.size (); ++k)
	{
		RequireLength (Indexed ("treads", k) + ".front", s.treads[k].front);
		RequireLength (Indexed ("treads", k) + ".back", s.treads[k].back);
		RequireLength (Indexed ("treads", k) + ".side", s.treads[k].side);
	}
	const std::pair<const char *, double> lengths[] = {
		{"frontPteron", s.frontPteron},
		{"backPteron", s.backPteron},
		{"wallRetreat", s.wallRetreat},
		{"sideWallThickness", s.sideWallThickness},
		{"sideWallSpan", s.sideWallSpan},
		{"wallTop", s.wallTop},
		{"frontWallPosition", s.frontWallPosition},
		{"backWallPosition", s.backWallPosition},
	};
	for (const auto &[field, value] : lengths)
		RequireLength (field, value);
	for (std::size_t i = 0; i < s.crossWalls.size (); ++i)
	{
		const CellaPlanWall &wall = s.crossWalls[i];
		RequireLength (Indexed ("crossWalls", i) + ".thickness", wall.thickness);
		if (wall.door)
		{
			RequireLength (Indexed ("crossWalls", i) + ".door.width", wall.door->width);
			RequireLength (Indexed ("crossWalls", i) + ".door.lintelHeight", wall.door->lintelHeight);
		}
	}
	for (std::size_t i = 0; i < s.roomLengths.size (); ++i)
		if (s.roomLengths[i])
			RequireLength (Indexed ("roomLengths", i), *s.roomLengths[i]);
	if (s.antae)
	{
		RequireLength ("antae.innerProjection", s.antae->innerProjection);
		RequireLength ("antae.outerProjection", s.antae->outerProjection);
		RequireLength ("antae.headLength", s.antae->headLength);
	}
}

// Degres : cotes du bas vers le haut, faces avant et arriere depuis le degre
// inferieur, demi-largeurs depuis le degre superieur. Sommes et differences
// seulement : aucun produit contractable.
std::vector<CellaPlanStep> PlaceSteps (const CellaPlanSettings &s, const KrepisLayout &krepis, double outer)
{
	const std::size_t n = s.stepHeights.size ();
	const double a = krepis.steps.front ().halfDepth;
	std::vector<CellaPlanStep> steps (n);
	double z = krepis.stylobateTop;
	double front = s.frontPteron - a;
	double back = a - s.backPteron;
	for (std::size_t k = 0; k < n; ++k)
	{
		steps[k].zBottom = z;
		z = z + s.stepHeights[k];
		steps[k].zTop = z;
		steps[k].front = front;
		steps[k].back = back;
		if (k + 1 < n)
		{
			front = front + s.treads[k].front;
			back = back - s.treads[k].back;
		}
	}
	double halfWidth = outer + s.wallRetreat;
	for (std::size_t k = n; k-- > 0;)
	{
		steps[k].halfWidth = halfWidth;
		if (k > 0)
			halfWidth = halfWidth + s.treads[k - 1].side;
	}
	return steps;
}

// Murs transversaux : ceux d'avant la salle deduite depuis le nu avant du
// premier, ceux d'apres depuis le nu arriere du dernier ; la salle deduite
// prend l'intervalle restant (registre PA-19, CG-3).
void PlaceCrossWalls (const CellaPlanSettings &s, double firstFront, double lastBack, CellaPlanLayout &layout)
{
	const std::size_t m = s.crossWalls.size ();
	std::size_t deduced = 0;
	while (s.roomLengths[deduced])
		++deduced;
	layout.crossWalls.assign (m, {});
	layout.rooms.assign (m - 1, {});
	double y = firstFront;
	for (std::size_t i = 0; i <= deduced; ++i)
	{
		layout.crossWalls[i].front = y;
		y = y + s.crossWalls[i].thickness;
		layout.crossWalls[i].back = y;
		if (i < deduced)
		{
			layout.rooms[i].front = y;
			y = y + *s.roomLengths[i];
			layout.rooms[i].back = y;
		}
	}
	y = lastBack;
	for (std::size_t i = m; i-- > deduced + 1;)
	{
		layout.crossWalls[i].back = y;
		y = y - s.crossWalls[i].thickness;
		layout.crossWalls[i].front = y;
		if (i - 1 > deduced)
		{
			layout.rooms[i - 1].back = y;
			y = y - *s.roomLengths[i - 1];
			layout.rooms[i - 1].front = y;
		}
	}
	CellaPlanRoom &room = layout.rooms[deduced];
	room.front = layout.crossWalls[deduced].back;
	room.back = layout.crossWalls[deduced + 1].front;
	room.deduced = true;
	if (!(room.back > room.front))
		Fail ("roomLengths", "laissent a la salle deduite (" + Indexed ("roomLengths", deduced) +
		                     ") une longueur <= 0");
}

// Portes : demi-baie et linteau places, porte strictement entre les nus interieurs des murs lateraux et linteau
// strictement sous le dessus des murs.
void RequireDoors (const CellaPlanSettings &s, double inner, CellaPlanLayout &layout)
{
	for (std::size_t i = 0; i < s.crossWalls.size (); ++i)
	{
		const std::optional<CellaPlanDoor> &door = s.crossWalls[i].door;
		if (!door)
			continue;
		CellaPlanCrossWall &wall = layout.crossWalls[i];
		wall.door = true;
		wall.doorHalfWidth = door->width / 2.0;
		wall.lintel = layout.floor + door->lintelHeight;
		if (!(wall.doorHalfWidth < inner))
			Fail (Indexed ("crossWalls", i) + ".door.width", "place un jambage sur un nu interieur des murs lateraux ou au-dela");
		if (!(wall.lintel < layout.wallTop))
			Fail (Indexed ("crossWalls", i) + ".door.lintelHeight", "place le dessous du linteau au dessus des murs ou plus haut");
	}
}

// Antes : face interieure strictement du cote de l'axe, face exterieure strictement dans le degre superieur, face
// interieure strictement au-dela des jambages d'une porte du mur contre lequel elles s'appuient.
void RequireAntae (const CellaPlanAntaeLayout &antae, const CellaPlanStep &top, const std::vector<CellaPlanCrossWall> &walls)
{
	if (!(antae.inner > 0.0))
		Fail ("antae.innerProjection", "porte la face interieure des antes sur l'axe longitudinal ou au-dela");
	if (!(antae.outer < top.halfWidth))
		Fail ("antae.outerProjection", "porte la face exterieure des antes au bord du degre superieur ou au-dela");
	for (const CellaPlanCrossWall *wall : {&walls.front (), &walls.back ()})
		if (wall->door && !(antae.inner > wall->doorHalfWidth))
			Fail ("antae.innerProjection", "place une ante devant la baie de la porte du mur contre lequel elle s'appuie");
}

using detail::BoxMesh;
using detail::Extrusion;
using detail::PrismMesh;

} // namespace

CellaPlanLayout LayoutGreekCellaPlan (const CellaPlanSettings &settings, const KrepisLayout &krepis)
{
	if (krepis.steps.empty ())
		throw std::invalid_argument ("Cella : krepis sans stylobate");
	RequireShape (settings);
	RequireLengths (settings);
	const KrepisBox &stylobate = krepis.steps.front ();
	const double inner = settings.sideWallSpan / 2.0;
	const double outer = inner + settings.sideWallThickness;

	CellaPlanLayout layout;
	layout.stylobateTop = krepis.stylobateTop;
	layout.steps = PlaceSteps (settings, krepis, outer);
	const CellaPlanStep &bottom = layout.steps.front ();
	const CellaPlanStep &top = layout.steps.back ();
	if (!(bottom.back > bottom.front))
		Fail ("backPteron", "et 'cellaPlan.frontPteron' placent la face arriere du degre inferieur sur sa face avant ou "
		                    "devant");
	if (!(bottom.halfWidth < stylobate.halfWidth))
		Fail ("wallRetreat", "et 'cellaPlan.treads[k].side' portent le degre inferieur au bord du stylobate ou au-dela");
	if (!(top.back > top.front))
		Fail ("treads", "ne laissent pas de degre superieur entre ses faces avant et arriere");

	// Le long de Y : antes et murs extremes sur le degre superieur, sans contact avec ses faces.
	const double firstFront = bottom.front + settings.frontWallPosition;
	const double lastBack = bottom.back - settings.backWallPosition;
	if (settings.antae)
		layout.antae = CellaPlanAntaeLayout {inner - settings.antae->innerProjection,
		                                     outer + settings.antae->outerProjection,
		                                     firstFront - settings.antae->headLength,
		                                     lastBack + settings.antae->headLength};
	if (!((layout.antae ? layout.antae->frontFace : firstFront) > top.front))
		Fail ("frontWallPosition", "place le premier mur transversal ou les antes avant hors du degre superieur");
	if (!((layout.antae ? layout.antae->backFace : lastBack) < top.back))
		Fail ("backWallPosition", "place le dernier mur transversal ou les antes arriere hors du degre superieur");
	PlaceCrossWalls (settings, firstFront, lastBack, layout);

	// Cotes : murs au-dessus du sol, portes entre les nus interieurs et sous le dessus des murs.
	layout.floor = top.zTop;
	layout.wallTop = krepis.stylobateTop + settings.wallTop;
	layout.top = layout.wallTop;
	if (!(layout.wallTop > layout.floor))
		Fail ("wallTop", "ne depasse pas le dessus du degre superieur");
	RequireDoors (settings, inner, layout);
	if (layout.antae)
		RequireAntae (*layout.antae, top, layout.crossWalls);

	layout.halfWidth = bottom.halfWidth;
	layout.front = bottom.front;
	layout.back = bottom.back;
	const std::size_t r = settings.naosRoom;
	layout.naos = {inner,
	               outer,
	               layout.crossWalls[r].front,
	               layout.crossWalls[r].back,
	               layout.crossWalls[r + 1].front,
	               layout.crossWalls[r + 1].back,
	               layout.floor,
	               layout.wallTop};
	return layout;
}

std::vector<CellaPlanPiece> BuildGreekCellaPlanPieces (const CellaPlanLayout &layout)
{
	if (layout.steps.empty () || layout.crossWalls.empty ())
		throw std::invalid_argument ("Cella : disposition vide (sans degre ou sans mur transversal) : elle vient de "
		                             "LayoutGreekCellaPlan");
	const double w = layout.naos.inner;
	const double wo = layout.naos.outer;
	const double zT = layout.floor;
	const double zW = layout.wallTop;
	const double y0 = layout.crossWalls.front ().front;
	const double y1 = layout.crossWalls.back ().back;

	std::vector<CellaPlanPiece> pieces;
	pieces.reserve (layout.steps.size () + 2 + layout.crossWalls.size () + 4);
	auto add = [&pieces] (CellaPlanElement element, PeristyleSide side, int index, std::unique_ptr<Mesh> mesh) {
		pieces.push_back ({element, side, index, std::move (mesh)});
	};
	for (std::size_t k = 0; k < layout.steps.size (); ++k)
	{
		const CellaPlanStep &s = layout.steps[k];
		add (CellaPlanElement::Step, PeristyleSide::Front, static_cast<int> (k),
		     BoxMesh (-s.halfWidth, s.halfWidth, s.front, s.back, s.zBottom, s.zTop));
	}
	add (CellaPlanElement::SideWall, PeristyleSide::Left, 0, BoxMesh (-wo, -w, y0, y1, zT, zW));
	add (CellaPlanElement::SideWall, PeristyleSide::Right, 0, BoxMesh (w, wo, y0, y1, zT, zW));
	for (std::size_t i = 0; i < layout.crossWalls.size (); ++i)
	{
		const CellaPlanCrossWall &c = layout.crossWalls[i];
		std::unique_ptr<Mesh> mesh;
		if (c.door)
		{
			// Profil (X, z) : baie du sol au dessous du linteau, les deux jambages poses sur le degre superieur.
			const double d = c.doorHalfWidth;
			const std::vector<std::array<double, 2>> outline = {{-w, zT}, {-d, zT}, {-d, c.lintel}, {d, c.lintel},
			                                                    {d, zT},  {w, zT},  {w, zW},        {-w, zW}};
			mesh = PrismMesh (outline, Extrusion::AlongY, -c.back, -c.front);
		}
		else
			mesh = BoxMesh (-w, w, c.front, c.back, zT, zW);
		add (CellaPlanElement::CrossWall, PeristyleSide::Front, static_cast<int> (i), std::move (mesh));
	}
	if (layout.antae)
	{
		const CellaPlanAntaeLayout &a = *layout.antae;
		add (CellaPlanElement::Anta, PeristyleSide::Front, 0, BoxMesh (-a.outer, -a.inner, a.frontFace, y0, zT, zW));
		add (CellaPlanElement::Anta, PeristyleSide::Front, 1, BoxMesh (a.inner, a.outer, a.frontFace, y0, zT, zW));
		add (CellaPlanElement::Anta, PeristyleSide::Back, 0, BoxMesh (-a.outer, -a.inner, y1, a.backFace, zT, zW));
		add (CellaPlanElement::Anta, PeristyleSide::Back, 1, BoxMesh (a.inner, a.outer, y1, a.backFace, zT, zW));
	}
	return pieces;
}

} // namespace classical
} // namespace cgarchi
