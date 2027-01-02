#include <cgarchi/gothic_parametric_catalog.h>

#include <memory>

#include <cgarchi/parameterized_gothic.h>
#include <cgarchi/parameterized_gothic_church.h>
#include <cgarchi/parameterized_gothic_rose.h>
#include <cgarchi/parameterized_gothic_rose_zones.h>
#include <cgarchi/parameterized_gothic_small_church.h>

namespace cgarchi
{

namespace
{

template <class T>
std::unique_ptr<IParameterized> Make ()
{
	return std::unique_ptr<IParameterized> (new T ());
}

const char *const kCategory = "gothic";

} // namespace

const std::vector<ParametricShapeEntry> &GothicParametricShapes ()
{
	static const std::vector<ParametricShapeEntry> entries = {
		{ "shape.gothic.window", "Gothic Window", kCategory, &Make<ParameterizedGothicWindow> },
		{ "shape.gothic.block", "Gothic Block", kCategory, &Make<ParameterizedGothicBlock> },
		{ "shape.gothic.rose_window", "Gothic Rose Window", kCategory, &Make<ParameterizedGothicRose> },
		{ "shape.gothic.rose_zones", "Gothic Rose Zones", kCategory, &Make<ParameterizedGothicRoseZones> },
		{ "shape.gothic.church", "Gothic Church", kCategory, &Make<ParameterizedGothicChurch> },
		{ "shape.gothic.small_church", "Gothic Small Church", kCategory, &Make<ParameterizedGothicSmallChurch> }
	};
	return entries;
}

} // namespace cgarchi
