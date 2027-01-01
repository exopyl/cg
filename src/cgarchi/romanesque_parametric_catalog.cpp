#include <cgarchi/romanesque_parametric_catalog.h>

#include <memory>

#include <cgarchi/parameterized_romanesque_basilica.h>
#include <cgarchi/parameterized_romanesque_church.h>
#include <cgarchi/parameterized_romanesque_provence.h>
#include <cgarchi/parameterized_romanesque_vaulted.h>

namespace cgarchi
{

const std::vector<ParametricShapeEntry> &RomanesqueParametricShapes ()
{
	static const std::vector<ParametricShapeEntry> entries = {
		{ "shape.romanesque.church", "Romanesque Church", "romanesque",
		  [] () -> std::unique_ptr<IParameterized> { return std::make_unique<ParameterizedRomanesqueChurch> (); } },
		{ "shape.romanesque.basilica", "Romanesque Basilica", "romanesque",
		  [] () -> std::unique_ptr<IParameterized> { return std::make_unique<ParameterizedRomanesqueBasilica> (); } },
		{ "shape.romanesque.vaulted", "Romanesque Vaulted Church", "romanesque",
		  [] () -> std::unique_ptr<IParameterized> { return std::make_unique<ParameterizedRomanesqueVaulted> (); } },
		{ "shape.romanesque.provence", "Romanesque Provencal Church", "romanesque",
		  [] () -> std::unique_ptr<IParameterized> { return std::make_unique<ParameterizedRomanesqueProvence> (); } }
	};
	return entries;
}

} // namespace cgarchi
