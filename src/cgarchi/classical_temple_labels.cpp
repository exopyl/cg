#include <cgarchi/classical_temple_labels.h>

namespace cgarchi
{
namespace classical
{

std::vector<ClassifiedRange> ClassifyTempleParts (const TemplePieceView &view, const std::vector<TempleMeshPart> &parts)
{
	std::vector<ClassifiedRange> ranges;
	ranges.reserve (parts.size ());
	for (const TempleMeshPart &part : parts)
		ranges.push_back ({part.firstFace, part.faceCount, view.ClassOf (part.address)});
	return ranges;
}

} // namespace classical
} // namespace cgarchi
