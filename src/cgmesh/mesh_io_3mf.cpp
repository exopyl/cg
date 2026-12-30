#include "mesh_io_3mf.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <stdexcept>

#include "mesh.h"
#include "zip_manager.h"

namespace cg3mf
{

namespace
{

constexpr char kContentTypes[] =
	"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
	"<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
	"<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
	"<Default Extension=\"model\" ContentType=\"application/vnd.ms-package.3dmanufacturing-3dmodel+xml\"/>"
	"</Types>\n";
constexpr char kRelationships[] =
	"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
	"<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
	"<Relationship Target=\"/3D/3dmodel.model\" Id=\"rel0\" Type=\"http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel\"/>"
	"</Relationships>\n";

constexpr std::size_t kColorsId = 1, kFirstObjectId = 2;

[[noreturn]] void Refuse (const std::string &motif) { throw std::invalid_argument ("3MF : " + motif); }

// Texte XML envoye par morceaux a l'entree ouverte de l'archive.
class Xml
{
public:
	explicit Xml (ZipManager::Writer &zip) : m_zip (zip) { m_text.reserve (kChunk + 4096); }

	Xml &operator<< (const char *text) { m_text += text; return *this; }
	Xml &operator<< (std::size_t n) { return Number (n); }
	Xml &operator<< (float x) { return Number (x + 0.0f); }   // pas de -0

	// Valeur d'attribut ou texte.
	Xml &Escaped (const std::string &text)
	{
		for (const char c : text)
			switch (c)
			{
			case '&': m_text += "&amp;"; break;
			case '<': m_text += "&lt;"; break;
			case '>': m_text += "&gt;"; break;
			case '"': m_text += "&quot;"; break;
			default: m_text += static_cast<unsigned char> (c) < 0x20 ? ' ' : c;
			}
		return *this;
	}

	void FlushIfFull () { if (m_text.size () >= kChunk) Flush (); }
	void Flush ()
	{
		m_zip.Append (m_text.data (), m_text.size ());
		m_text.clear ();
	}

private:
	static constexpr std::size_t kChunk = 32768;

	// std::to_chars ne depend pas de la locale.
	template <class T>
	Xml &Number (T x)
	{
		char text[32];
		m_text.append (text, std::to_chars (text, text + sizeof text, x).ptr);
		return *this;
	}

	ZipManager::Writer &m_zip;
	std::string         m_text;
};

std::array<unsigned, 3> TriangleOf (const Mesh &mesh, const Part &part, unsigned f)
{
	const auto face = mesh.FaceAt (part.firstFace + f);
	return {static_cast<unsigned> (face->GetVertex (0)), static_cast<unsigned> (face->GetVertex (1)), static_cast<unsigned> (face->GetVertex (2))};
}

void CheckPart (const Mesh &mesh, const Part &part, const std::string &object)
{
	const auto refuse = [&] (const std::string &motif) {
		Refuse ("objet \"" + object + "\", faces " + std::to_string (part.firstFace) + " a " + std::to_string (std::uint64_t {part.firstFace} + part.faceCount) + " : " + motif);
	};
	if (part.faceCount == 0 || std::uint64_t {part.firstFace} + part.faceCount > mesh.GetNFaces () || std::uint64_t {part.firstVertex} + part.vertexCount > mesh.GetNVertices ())
		refuse ("plage vide ou hors du maillage");
	std::vector<std::uint64_t> forward, backward;   // aretes orientees a -> b, et leurs opposees b -> a
	forward.reserve (3 * std::size_t {part.faceCount});
	backward.reserve (3 * std::size_t {part.faceCount});
	for (unsigned f = 0; f < part.faceCount; ++f)
	{
		if (mesh.FaceAt (part.firstFace + f)->GetNVertices () != 3)
			refuse ("face qui n'est pas un triangle");
		const std::array<unsigned, 3> t = TriangleOf (mesh, part, f);
		for (int k = 0; k < 3; ++k)
		{
			const std::uint64_t a = t[k], b = t[(k + 1) % 3];
			if (a < part.firstVertex || a - part.firstVertex >= part.vertexCount || a == b)
				refuse ("triangle degenere, ou sommet hors de la plage");
			forward.push_back (a << 32 | b);
			backward.push_back (b << 32 | a);
		}
	}
	std::sort (forward.begin (), forward.end ());
	std::sort (backward.begin (), backward.end ());
	if (forward != backward || std::adjacent_find (forward.begin (), forward.end ()) != forward.end ())
		refuse ("surface ouverte ou mal orientee");
	const std::vector<float> &v = mesh.GetVertices ();
	for (std::size_t i = 3 * std::size_t {part.firstVertex}; i < 3 * (std::size_t {part.firstVertex} + part.vertexCount); ++i)
		if (!std::isfinite (v[i]))
			refuse ("coordonnee non finie");
}

void Check (const Model &model)
{
	if (!model.mesh || model.objects.empty ())
		Refuse ("aucun objet");
	if (!model.faceColor.empty () && model.faceColor.size () != model.mesh->GetNFaces ())
		Refuse ("une couleur par face attendue");
	for (const unsigned c : model.faceColor)
		if (c >= model.colors.size ())
			Refuse ("couleur de face inconnue");
	for (const Object &o : model.objects)
	{
		if (o.parts.empty () || o.color >= model.colors.size ())
			Refuse ("objet \"" + o.name + "\" vide ou de couleur inconnue");
		for (const Part &p : o.parts)
			CheckPart (*model.mesh, p, o.name);
	}
}

// Le plus petit sommet des objets.
std::array<float, 3> LowestOf (const Model &model)
{
	std::array<float, 3> low;
	low.fill (std::numeric_limits<float>::infinity ());
	const std::vector<float> &v = model.mesh->GetVertices ();
	for (const Object &o : model.objects)
		for (const Part &p : o.parts)
			for (std::size_t i = 3 * std::size_t {p.firstVertex}; i < 3 * (std::size_t {p.firstVertex} + p.vertexCount); ++i)
				low[i % 3] = std::min (low[i % 3], v[i]);
	return low;
}

void WriteObject (Xml &xml, const Model &model, std::size_t index)
{
	const Object &o = model.objects[index];
	const Mesh &mesh = *model.mesh;
	const std::vector<float> &v = mesh.GetVertices ();
	xml << "<object id=\"" << kFirstObjectId + index << "\" type=\"model\" name=\"";
	xml.Escaped (o.name) << "\" pid=\"" << kColorsId << "\" pindex=\"" << o.color << "\"><mesh><vertices>\n";
	for (const Part &p : o.parts)
		for (std::size_t i = p.firstVertex; i < std::size_t {p.firstVertex} + p.vertexCount; ++i)
		{
			xml << "<vertex x=\"" << v[3 * i] << "\" y=\"" << v[3 * i + 1] << "\" z=\"" << v[3 * i + 2] << "\"/>\n";
			xml.FlushIfFull ();
		}
	xml << "</vertices><triangles>\n";
	std::size_t before = 0;   // sommets des plages precedentes
	for (const Part &p : o.parts)
	{
		for (unsigned f = 0; f < p.faceCount; ++f)
		{
			const std::array<unsigned, 3> t = TriangleOf (mesh, p, f);
			xml << "<triangle v1=\"" << before + (t[0] - p.firstVertex) << "\" v2=\"" << before + (t[1] - p.firstVertex) << "\" v3=\"" << before + (t[2] - p.firstVertex);
			const std::size_t color = model.faceColor.empty () ? o.color : model.faceColor[p.firstFace + f];
			if (color != o.color)
				xml << "\" pid=\"" << kColorsId << "\" p1=\"" << color;
			xml << "\"/>\n";
			xml.FlushIfFull ();
		}
		before += p.vertexCount;
	}
	xml << "</triangles></mesh></object>\n";
}

} // namespace

std::string export_bytes (const Model &model)
{
	Check (model);
	ZipManager::Writer zip;
	zip.Store ("[Content_Types].xml", kContentTypes);
	zip.Store ("_rels/.rels", kRelationships);
	zip.BeginDeflated ("3D/3dmodel.model");
	Xml xml (zip);
	xml << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
	       "<model unit=\"millimeter\" xmlns=\"http://schemas.microsoft.com/3dmanufacturing/core/2015/02\">\n<metadata name=\"Title\">";
	xml.Escaped (model.title) << "</metadata>\n<resources>\n<basematerials id=\"" << kColorsId << "\">\n";
	for (const Color &c : model.colors)
	{
		char display[16];
		if (c.a == 255)
			std::snprintf (display, sizeof display, "#%02X%02X%02X", c.r, c.g, c.b);
		else
			std::snprintf (display, sizeof display, "#%02X%02X%02X%02X", c.r, c.g, c.b, c.a);
		xml << "<base name=\"";
		xml.Escaped (c.name) << "\" displaycolor=\"" << display << "\"/>\n";
	}
	xml << "</basematerials>\n";
	for (std::size_t i = 0; i < model.objects.size (); ++i)
		WriteObject (xml, model, i);
	std::size_t built = kFirstObjectId;
	if (model.objects.size () > 1)
	{
		// Un objet fait de composants n'a pas de propriete : ni pid, ni pindex.
		built += model.objects.size ();
		xml << "<object id=\"" << built << "\" type=\"model\" name=\"";
		xml.Escaped (model.title) << "\"><components>\n";
		for (std::size_t i = 0; i < model.objects.size (); ++i)
			xml << "<component objectid=\"" << kFirstObjectId + i << "\"/>\n";
		xml << "</components></object>\n";
	}
	const std::array<float, 3> low = LowestOf (model);
	xml << "</resources>\n<build><item objectid=\"" << built << "\" transform=\"1 0 0 0 1 0 0 0 1 " << -low[0] << " " << -low[1] << " " << -low[2] << "\"/></build>\n</model>\n";
	xml.Flush ();
	zip.EndDeflated ();
	return zip.Finish ();
}

} // namespace cg3mf
