//
//  STL binaire -- export, en memoire ou dans un fichier.
//
// Ne depend que de Mesh : compile aussi pour la cible WebAssembly, dont mesh_io.cpp est exclu.
//
//   en-tete de 80 octets (texte complete de NUL)
//   uint32_t  nombre de triangles        (petit-boutiste)
//   par triangle, 50 octets :
//     float    normale[3]
//     float    sommets[3][3]
//     uint16_t attribut                  (nul)
//
// Lu par MeshIO::import_stl.
//
#include <cmath>
#include <cstdint>
#include <cstring>
#include <new>
#include <stdexcept>
#include <string>

#include "mesh.h"
#include "mesh_io.h"
#include "part_file.h"

namespace
{

// Triangle dont les trois index designent un sommet ; les autres faces ne sont pas ecrites.
bool validTriangle (const Mesh& mesh, unsigned int i, unsigned int (&v)[3])
{
	auto pFace = mesh.FaceAt (i);
	if (!pFace || pFace->GetNVertices() != 3) return false;
	for (int k = 0; k < 3; ++k)
	{
		const int index = pFace->GetVertex(k);
		if (index < 0 || (unsigned)index >= mesh.GetNVertices ()) return false;
		v[k] = (unsigned)index;
	}
	return true;
}

} // namespace

std::string MeshIO::export_stl_bytes (const Mesh& mesh, const std::string& header)
{
	uint32_t nTri = 0;
	unsigned int t[3];
	for (unsigned int i = 0; i < mesh.GetNFaces (); ++i)
		nTri += validTriangle (mesh, i, t) ? 1 : 0;

	std::string bytes (84 + 50 * (size_t)nTri, '\0');
	std::memcpy (bytes.data(), header.data(), header.size() < 80 ? header.size() : 80);
	std::memcpy (bytes.data() + 80, &nTri, sizeof nTri);
	char *out = bytes.data() + 84;

	for (unsigned int i = 0; i < mesh.GetNFaces (); ++i)
	{
		if (!validTriangle (mesh, i, t)) continue;
		const size_t a = t[0], b = t[1], c = t[2];

		float ax = mesh.GetVertices ()[3*a],   ay = mesh.GetVertices ()[3*a+1], az = mesh.GetVertices ()[3*a+2];
		float bx = mesh.GetVertices ()[3*b],   by = mesh.GetVertices ()[3*b+1], bz = mesh.GetVertices ()[3*b+2];
		float cx = mesh.GetVertices ()[3*c],   cy = mesh.GetVertices ()[3*c+1], cz = mesh.GetVertices ()[3*c+2];

		float ux = bx - ax, uy = by - ay, uz = bz - az;
		float vx = cx - ax, vy = cy - ay, vz = cz - az;
		float nx = uy*vz - uz*vy;
		float ny = uz*vx - ux*vz;
		float nz = ux*vy - uy*vx;
		float len = sqrtf(nx*nx + ny*ny + nz*nz);
		if (len > 1e-12f) { nx /= len; ny /= len; nz /= len; }
		else { nx = 0.0f; ny = 0.0f; nz = 1.0f; }

		// Normale, trois sommets, attribut nul.
		const float record[12] = { nx, ny, nz, ax, ay, az, bx, by, bz, cx, cy, cz };
		std::memcpy (out, record, sizeof record);
		out += 50;
	}
	return bytes;
}

int MeshIO::export_stl_binary (const Mesh& mesh, const char *filename)
{
	if (!filename) return -1;

	PartFile part (filename);
	if (!part.file ()) return -1;

	// En-tete : radical du nom de fichier.
	std::string stem(filename);
	size_t slash = stem.find_last_of("/\\");
	if (slash != std::string::npos) stem = stem.substr(slash + 1);
	size_t dot = stem.find_last_of('.');
	if (dot != std::string::npos) stem = stem.substr(0, dot);
	if (stem.empty()) stem = "mesh";

	try { part.write (export_stl_bytes (mesh, stem)); }
	catch (const std::bad_alloc&) { return -1; }
	catch (const std::length_error&) { return -1; }
	part.close ();
	part.checkTarget ();
	part.replace ();
	return part.why () ? -1 : 0;
}
