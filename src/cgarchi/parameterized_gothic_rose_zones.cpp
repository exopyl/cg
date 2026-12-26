#include <cgarchi/parameterized_gothic_rose_zones.h>

#include <algorithm>

namespace cgarchi
{

void ClampGothicRoseZonesSettings (ParameterizedGothicRoseZones::Settings &s)
{
	using R = ParameterizedGothicRoseZones;
	s.diameter      = std::clamp (s.diameter, R::kDiameterMin, R::kDiameterMax);
	s.innerCount    = std::clamp (s.innerCount, R::kInnerCountMin, R::kInnerCountMax);
	s.phase         = std::clamp (s.phase, 0, 1);
	s.head          = std::clamp (s.head, 0, 3);
	s.lobe          = std::clamp (s.lobe, R::kLobeMin, R::kLobeMax);
	s.lobeSpacing   = std::clamp (s.lobeSpacing, R::kLobeSpacingMin, R::kLobeSpacingMax);
	s.eye           = std::clamp (s.eye, R::kEyeMin, R::kEyeMax);
	s.eyeRing       = std::clamp (s.eyeRing, R::kWidthMin, R::kWidthMax);
	s.member        = std::clamp (s.member, R::kWidthMin, R::kWidthMax);
	s.innerCrown    = std::clamp (s.innerCrown, R::kInnerCrownMin, R::kInnerCrownMax);
	s.outerZone     = std::clamp (s.outerZone, 0, 2);
	s.arcatureWidth = std::clamp (s.arcatureWidth, R::kWidthMin, R::kWidthMax);
	s.outerFloor    = std::clamp (s.outerFloor, R::kOuterFloorMin, R::kOuterFloorMax);
	s.borderWidth   = std::clamp (s.borderWidth, R::kWidthMin, R::kWidthMax);
	s.extrusion     = std::clamp (s.extrusion, R::kExtrusionMin, R::kExtrusionMax);
}

shape_grammar::GrammarParameters GothicRoseZonesGrammarParameters (const ParameterizedGothicRoseZones::Settings &s)
{
	static const char *const kPhases[] = {"vide_sur_axe", "rayon_sur_axe"};
	static const char *const kHeads[] = {"plein_cintre", "brisee", "trilobee", "trilobee_piedroits"};
	static const char *const kFloors[] = {"decale", "decale", "arc"};
	static const char *const kSpandrels[] = {"ajoures", "aveugles", "aveugles"};
	const int outerZone = std::clamp (s.outerZone, 0, 2);
	return {
		{"n_int", std::to_string (s.innerCount)},
		{"n_ext", std::to_string (2 * s.innerCount)},
		{"phase", kPhases[std::clamp (s.phase, 0, 1)]},
		{"tete", kHeads[std::clamp (s.head, 0, 3)]},
		{"lobe", GothicRoseReal (s.lobe)},
		{"recouvrement", GothicRoseReal (s.lobeSpacing)},
		{"diametre", GothicRoseReal (s.diameter)},
		{"oeil", GothicRoseReal (s.eye)},
		{"anneau_oeil", GothicRoseReal (s.eyeRing)},
		{"colonnette", GothicRoseReal (s.member)},
		{"cle_interieure", GothicRoseReal (s.innerCrown)},
		{"arcature", GothicRoseReal (s.arcatureWidth)},
		{"fond_exterieur", GothicRoseReal (s.outerFloor)},
		{"bord", GothicRoseReal (s.borderWidth)},
		{"fond", kFloors[outerZone]},
		{"ecoincons", kSpandrels[outerZone]},
		{"epaisseur", GothicRoseReal (s.extrusion)},
		{"sortie", "maillage"},
	};
}

ParameterizedGothicRoseZones::ParameterizedGothicRoseZones ()
{
	Regenerate ();
}

std::vector<Parameter> ParameterizedGothicRoseZones::GetParameters ()
{
	Settings &s = m_settings;
	return {
		Parameter::MakeFloat ("Diameter", &s.diameter, kDiameterMin, kDiameterMax),
		Parameter::MakeInt ("Inner count", &s.innerCount, kInnerCountMin, kInnerCountMax),
		Parameter::MakeEnum ("Phase", &s.phase, {"Void on axis", "Member on axis"}),
		Parameter::MakeEnum ("Head", &s.head, {"Round", "Pointed", "Trefoil", "Trefoil on jambs"}),
		Parameter::MakeFloat ("Lobe ratio", &s.lobe, kLobeMin, kLobeMax),
		Parameter::MakeFloat ("Lobe spacing", &s.lobeSpacing, kLobeSpacingMin, kLobeSpacingMax),
		Parameter::MakeFloat ("Eye ratio", &s.eye, kEyeMin, kEyeMax),
		Parameter::MakeFloat ("Eye ring", &s.eyeRing, kWidthMin, kWidthMax),
		Parameter::MakeFloat ("Member width", &s.member, kWidthMin, kWidthMax),
		Parameter::MakeFloat ("Inner crown", &s.innerCrown, kInnerCrownMin, kInnerCrownMax),
		Parameter::MakeEnum ("Outer zone", &s.outerZone, {"Offset, open spandrels", "Offset, blind spandrels", "Arc"}),
		Parameter::MakeFloat ("Arcature width", &s.arcatureWidth, kWidthMin, kWidthMax),
		Parameter::MakeFloat ("Outer floor", &s.outerFloor, kOuterFloorMin, kOuterFloorMax),
		Parameter::MakeFloat ("Border width", &s.borderWidth, kWidthMin, kWidthMax),
		Parameter::MakeFloat ("Extrusion", &s.extrusion, kExtrusionMin, kExtrusionMax),
	};
}

void ParameterizedGothicRoseZones::ClampSettings ()
{
	ClampGothicRoseZonesSettings (m_settings);
}

shape_grammar::GrammarParameters ParameterizedGothicRoseZones::DerivationParameters () const
{
	return GothicRoseZonesGrammarParameters (m_settings);
}

shape_grammar::RoseDerivation ParameterizedGothicRoseZones::Derive (const shape_grammar::GrammarParameters &params) const
{
	return shape_grammar::DeriveRose (shape_grammar::RoseZonesGrammar (), params);
}

} // namespace cgarchi
