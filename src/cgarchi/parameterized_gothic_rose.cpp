#include <cgarchi/parameterized_gothic_rose.h>

#include <algorithm>

namespace cgarchi
{

void ClampGothicRoseSettings (ParameterizedGothicRose::Settings &s)
{
	using R = ParameterizedGothicRose;
	s.diameter  = std::clamp (s.diameter, R::kDiameterMin, R::kDiameterMax);
	s.count     = std::clamp (s.count, R::kCountMin, R::kCountMax);
	s.phase     = std::clamp (s.phase, 0, 1);
	s.head      = std::clamp (s.head, 0, 2);
	s.eye       = std::clamp (s.eye, R::kEyeMin, R::kEyeMax);
	s.member    = std::clamp (s.member, R::kMemberMin, R::kMemberMax);
	s.extrusion = std::clamp (s.extrusion, R::kExtrusionMin, R::kExtrusionMax);
}

shape_grammar::GrammarParameters GothicRoseGrammarParameters (const ParameterizedGothicRose::Settings &s)
{
	static const char *const kPhases[] = {"vide_sur_axe", "rayon_sur_axe"};
	static const char *const kHeads[] = {"plein_cintre", "brisee", "trilobee"};
	return {
		{"diametre", GothicRoseReal (s.diameter)},
		{"n", std::to_string (s.count)},
		{"phase", kPhases[std::clamp (s.phase, 0, 1)]},
		{"tete", kHeads[std::clamp (s.head, 0, 2)]},
		{"oeil", GothicRoseReal (s.eye)},
		{"membre", GothicRoseReal (s.member)},
		{"epaisseur", GothicRoseReal (s.extrusion)},
		{"sortie", "maillage"},
	};
}

ParameterizedGothicRose::ParameterizedGothicRose ()
{
	Regenerate ();
}

std::vector<Parameter> ParameterizedGothicRose::GetParameters ()
{
	Settings &s = m_settings;
	return {
		Parameter::MakeFloat ("Diameter", &s.diameter, kDiameterMin, kDiameterMax),
		Parameter::MakeInt ("Count", &s.count, kCountMin, kCountMax),
		Parameter::MakeEnum ("Phase", &s.phase, {"Void on axis", "Member on axis"}),
		Parameter::MakeEnum ("Head", &s.head, {"Round", "Pointed", "Trefoil"}),
		Parameter::MakeFloat ("Eye ratio", &s.eye, kEyeMin, kEyeMax),
		Parameter::MakeFloat ("Member width", &s.member, kMemberMin, kMemberMax),
		Parameter::MakeFloat ("Extrusion", &s.extrusion, kExtrusionMin, kExtrusionMax),
	};
}

shape_grammar::RoseDerivation ParameterizedGothicRose::Derive (const shape_grammar::GrammarParameters &params) const
{
	return shape_grammar::DeriveRose (params);
}

void ParameterizedGothicRose::ClampSettings ()
{
	ClampGothicRoseSettings (m_settings);
}

shape_grammar::GrammarParameters ParameterizedGothicRose::DerivationParameters () const
{
	return GothicRoseGrammarParameters (m_settings);
}

} // namespace cgarchi
