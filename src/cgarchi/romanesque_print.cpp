#include <cgarchi/romanesque_print.h>

#include <algorithm>
#include <cstdio>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>
#include <vector>

#include <cgarchi/shape_grammar_roman.h>

#include "export_report.h"
#include "mesh.h"
#include "mesh_crease_normals.h"
#include "mesh_io.h"

namespace cgarchi
{

namespace sg = shape_grammar;

namespace
{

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
		file.bytes = MeshIO::export_stl_bytes (*d.mesh, name);
	}
	return file;
}

[[noreturn]] void RefuseTooLarge (PrintFormat format)
{
	throw PrintTooLarge (format == PrintFormat::Glb
	                     ? "GLB trop lourd pour la memoire disponible : augmenter le detail minimal, reduire les segments ou exporter en STL"
	                     : "STL trop lourd pour la memoire disponible : augmenter le detail minimal ou reduire les segments");
}

} // namespace

RomanesqueDerivation DeriveRomanesque (const std::shared_ptr<const sg::GrammarTree> &grammar, const sg::GrammarParameters &params, const sg::TileReliefOptions *relief)
{
	const sg::Instance instance = sg::Instantiate (grammar, params);
	sg::MeshSink sink;
	sg::Derive (instance, sink);
	RomanesqueDerivation d;
	if (relief)
	{
		sg::MeshSink detailed;
		d.relief = sg::AddTileRelief (sink, *relief, detailed);
		if (d.relief->panels == 0)
			throw std::invalid_argument ("Relief des tuiles : aucun toit de tuiles");
		sink = std::move (detailed);
	}
	d.pieces = sink.Parts ().size ();
	d.mesh = std::make_unique<Mesh> ();
	const std::vector<sg::MeshPart> parts = sink.Parts ();
	sink.MoveInto (*d.mesh);
	sg::ApplyRomanMaterials (instance, parts, *d.mesh);
	return d;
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
	catch (const std::bad_alloc &) { RefuseTooLarge (format); }
	catch (const std::length_error &) { RefuseTooLarge (format); }
}

} // namespace cgarchi
