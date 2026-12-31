#include <cgarchi/romanesque_print.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>
#include <vector>

#include <cgarchi/shape_grammar_roman.h>

#include "export_report.h"
#include "material.h"
#include "mesh.h"
#include "mesh_crease_normals.h"
#include "mesh_io.h"
#include "zip_manager.h"

namespace cgarchi
{

namespace sg = shape_grammar;

namespace
{

// Objets d'un 3MF, le corps d'abord. PR-30.
constexpr std::array<romanesque::Matter, 10> kBodyFirst = {
	romanesque::Matter::Paving, romanesque::Matter::Rubble, romanesque::Matter::Plaster, romanesque::Matter::Timber, romanesque::Matter::Tile,
	romanesque::Matter::CutStone, romanesque::Matter::Glass, romanesque::Matter::Iron, romanesque::Matter::Bronze,
	romanesque::Matter::Slate};

std::array<double, 3> ExtentOf (const Mesh &mesh)
{
	std::array<double, 3> lo, hi, extent;
	lo.fill (std::numeric_limits<double>::infinity ());
	hi.fill (-std::numeric_limits<double>::infinity ());
	const std::vector<float> &v = mesh.GetVertices ();
	for (std::size_t i = 0; i < v.size (); ++i)
	{
		lo[i % 3] = std::min (lo[i % 3], double (v[i]));
		hi[i % 3] = std::max (hi[i % 3], double (v[i]));
	}
	for (std::size_t k = 0; k < 3; ++k)
		extent[k] = hi[k] - lo[k];
	return extent;
}

PrintFile WritePrintFile (const RomanesquePrintable &shape, PrintFormat format, const PrintOptions &options, const std::string &name)
{
	sg::CheckPrintScale (options.sizes.scale);
	RomanesqueDerivation d = shape.DeriveForPrint (options);
	if (!d.mesh || d.mesh->GetNFaces () == 0)
		throw std::runtime_error ("maillage vide");
	ScaleToMillimeters (*d.mesh);
	PrintFile file;
	file.relief = d.relief;
	file.stones = d.stones;
	file.notes = d.notes;
	file.triangles = d.mesh->GetNFaces ();
	if (format == PrintFormat::Glb)
	{
		file.extentMm = ExtentOf (*d.mesh);
		for (double &x : file.extentMm)
			x /= options.sizes.scale;
		// Le maillage d'origine est rendu avant l'ecriture : elle double la memoire.
		const Mesh split = BuildCreaseSplitMesh (*std::exchange (d.mesh, nullptr));
		ExportReport report;
		file.bytes = MeshIO::export_glb_bytes (split, 1.0, &report);
		for (const ExportIssue &issue : report.issues)
			std::fprintf (stderr, "BuildPrintFile : %s\n", issue.message.c_str ());
		if (report.outOfSpace)
			throw std::bad_alloc ();
		if (file.bytes.empty ())
			throw std::runtime_error ("ecriture du GLB impossible : " + report.error);
	}
	else
	{
		ScaleToPrint (*d.mesh, options.sizes.scale);
		file.extentMm = ExtentOf (*d.mesh);
		if (format == PrintFormat::Stl)
			file.bytes = MeshIO::export_stl_bytes (*d.mesh, name);
		else
		{
			ThreeMfFile threeMf = BuildThreeMf (*d.mesh, d.parts, name);
			file.bytes = std::move (threeMf.bytes);
			file.matters = std::move (threeMf.matters);
		}
	}
	return file;
}

[[noreturn]] void RefuseTooLarge (PrintFormat format, bool stones, const std::string &motif = " trop lourd pour la memoire disponible")
{
	const bool glb = format == PrintFormat::Glb;
	throw PrintTooLarge ((glb ? "GLB" : format == PrintFormat::Stl ? "STL" : "3MF") + motif + " : " + (stones ? "retirer le relief des pierres, " : "") +
	                     (glb ? "augmenter le detail minimal, reduire les segments ou exporter en STL" : "augmenter le detail minimal ou reduire les segments"));
}

} // namespace

void AddPrintReliefs (sg::MeshSink &sink, const PrintOptions &print, RomanesqueDerivation &into)
{
	// Un refus des pierres precede la pose des tuiles.
	if (print.stones)
	{
		for (const sg::MeshPart &part : sink.Parts ())
			if (part.terminal.rfind ("gothique.", 0) == 0)
				throw std::invalid_argument ("Relief des pierres : non pose sur les murs gothiques");
		sg::SizeStoneRelief (print.sizes);
	}
	if (print.relief)
	{
		sg::MeshSink detailed;
		into.relief = sg::AddTileRelief (sink, print.sizes, detailed);
		if (into.relief->panels == 0)
			throw std::invalid_argument ("Relief des tuiles : aucun toit de tuiles");
		sink = std::move (detailed);
	}
	if (print.stones)
	{
		sg::MeshSink detailed;
		into.stones = sg::AddStoneRelief (sink, print.sizes, detailed);
		if (into.stones->panels == 0)
			throw std::invalid_argument ("Relief des pierres : aucun mur de pierre");
		sink = std::move (detailed);
	}
}

RomanesqueDerivation DeriveRomanesque (const std::shared_ptr<const sg::GrammarTree> &grammar, const sg::GrammarParameters &params, const PrintOptions *print,
                                       const std::function<void (const sg::MeshSink &)> &inspect)
{
	const sg::Instance instance = sg::Instantiate (grammar, params);
	sg::MeshSink sink;
	sg::Derive (instance, sink);
	RomanesqueDerivation d;
	if (print)
		AddPrintReliefs (sink, *print, d);
	if (inspect)
		inspect (sink);
	d.pieces = sink.Parts ().size ();
	d.mesh = std::make_unique<Mesh> ();
	const std::vector<sg::MeshPart> parts = sink.Parts ();
	d.parts = PartsOf (parts);
	sink.MoveInto (*d.mesh);
	sg::ApplyRomanMaterials (instance, parts, *d.mesh);
	return d;
}

std::vector<cg3mf::Part> PartsOf (const std::vector<sg::MeshPart> &parts)
{
	std::vector<cg3mf::Part> ranges;
	ranges.reserve (parts.size ());
	for (const sg::MeshPart &p : parts)
		ranges.push_back ({p.firstVertex, p.vertexCount, p.firstFace, p.faceCount});
	return ranges;
}

ThreeMfFile BuildThreeMf (const Mesh &printed, const std::vector<cg3mf::Part> &parts, const std::string &title)
{
	const unsigned uncolored = printed.GetNMaterials ();   // rang des faces sans materiau
	const auto materialOf = [&] (unsigned face) { return std::min (static_cast<unsigned> (printed.GetFaceMaterialId (face)), uncolored); };
	const std::vector<float> &v = printed.GetVertices ();
	const auto areaOf = [&] (unsigned face) {
		std::array<std::array<double, 3>, 3> p;
		for (unsigned k = 0; k < 3; ++k)
			for (unsigned c = 0; c < 3; ++c)
				p[k][c] = v[3 * static_cast<std::size_t> (printed.FaceAt (face)->GetVertex (k)) + c];
		std::array<double, 3> n;
		for (unsigned c = 0; c < 3; ++c)
		{
			const unsigned d = (c + 1) % 3, e = (c + 2) % 3;
			n[c] = (p[1][d] - p[0][d]) * (p[2][e] - p[0][e]) - (p[1][e] - p[0][e]) * (p[2][d] - p[0][d]);
		}
		return std::hypot (n[0], n[1], n[2]) / 2.0;
	};

	struct Entry
	{
		PrintMatter   matter;
		cg3mf::Color  color;
		cg3mf::Object object;
		std::size_t   rank = 0;   // place dans le fichier
		int           claim = 1;   // PR-28 : passe avant l'aire
	};
	std::vector<Entry> entries (std::size_t {uncolored} + 1);
	for (unsigned m = 0; m <= uncolored; ++m)
	{
		Entry &e = entries[m];
		e.rank = kBodyFirst.size () + m;
		e.color.r = e.color.g = e.color.b = 128;   // gris d'un maillage sans materiau
		e.matter.label = "Sans mati\xC3\xA8re";
		if (const Material *material = m < uncolored ? printed.GetMaterial (m) : nullptr)
		{
			std::unique_ptr<Material> flat;
			e.matter.name = e.matter.label = material->GetName ();
			if (const std::optional<romanesque::Matter> matter = romanesque::MatterNamed (e.matter.name))
			{
				e.matter.label = romanesque::MatterLabel (*matter);
				e.rank = static_cast<std::size_t> (std::find (kBodyFirst.begin (), kBodyFirst.end (), *matter) - kBodyFirst.begin ());
				e.claim = *matter == romanesque::Matter::Tile ? 2 : *matter == romanesque::Matter::Plaster ? 0 : 1;
				flat = romanesque::MatterPalette ().at (e.matter.name) ();
				material = flat.get ();
			}
			if (const auto *color = dynamic_cast<const MaterialColor *> (material))
			{
				const auto byte = [] (float x) { return static_cast<unsigned char> (std::lround (x * 255.0f)); };
				e.color.r = byte (color->GetFloatRed ());
				e.color.g = byte (color->GetFloatGreen ());
				e.color.b = byte (color->GetFloatBlue ());
				e.color.a = byte (color->GetFloatAlpha ());
			}
		}
		e.color.name = e.object.name = e.matter.label;
	}

	for (const cg3mf::Part &part : parts)
	{
		if (part.faceCount == 0)
			continue;
		if (part.firstFace > printed.GetNFaces () || part.faceCount > printed.GetNFaces () - part.firstFace)
			throw std::invalid_argument ("3MF : piece hors du maillage");
		std::vector<double> area (entries.size (), -1.0);
		for (unsigned f = part.firstFace; f < part.firstFace + part.faceCount; ++f)
		{
			const unsigned m = materialOf (f);
			area[m] = std::max (area[m], 0.0) + areaOf (f);
			++entries[m].matter.triangles;
		}
		std::size_t main = entries.size ();
		for (std::size_t m = 0; m < entries.size (); ++m)
			if (area[m] >= 0.0 && (main == entries.size () || std::make_pair (entries[m].claim, area[m]) > std::make_pair (entries[main].claim, area[main])))
				main = m;
		entries[main].object.parts.push_back (part);
		++entries[main].matter.pieces;
		entries[main].matter.objectTriangles += part.faceCount;
	}

	std::vector<std::size_t> order;
	for (std::size_t m = 0; m < entries.size (); ++m)
		if (entries[m].matter.triangles > 0)
			order.push_back (m);
	std::sort (order.begin (), order.end (), [&entries] (std::size_t a, std::size_t b) { return entries[a].rank < entries[b].rank; });

	cg3mf::Model model;
	model.title = title;
	model.mesh = &printed;
	ThreeMfFile file;
	std::vector<unsigned> colorOf (entries.size ());
	for (const std::size_t m : order)
	{
		Entry &e = entries[m];
		colorOf[m] = static_cast<unsigned> (model.colors.size ());
		e.object.color = model.colors.size ();
		model.colors.push_back (e.color);
		if (!e.object.parts.empty ())
			model.objects.push_back (std::move (e.object));
		file.matters.push_back (std::move (e.matter));
	}
	if (order.size () > 1)
	{
		model.faceColor.resize (printed.GetNFaces ());
		for (unsigned f = 0; f < printed.GetNFaces (); ++f)
			model.faceColor[f] = colorOf[materialOf (f)];
	}
	file.bytes = cg3mf::export_bytes (model);
	return file;
}

void ScaleToMillimeters (Mesh &mesh)
{
	mesh.scale (1000.0f);
}

void ScaleToPrint (Mesh &mesh, double scale)
{
	mesh.scale (static_cast<float> (1.0 / scale));
}

PrintFile BuildPrintFile (const RomanesquePrintable &shape, PrintFormat format, const PrintOptions &options, const std::string &name)
{
	try { return WritePrintFile (shape, format, options, name); }
	catch (const ZipManager::TooLarge &) { RefuseTooLarge (format, options.stones, " de plus de 4 Go une fois decompresse, limite de ce format"); }
	catch (const std::bad_alloc &) { RefuseTooLarge (format, options.stones); }
	catch (const std::length_error &) { RefuseTooLarge (format, options.stones); }
}

} // namespace cgarchi
