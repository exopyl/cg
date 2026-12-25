#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <charconv>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <cfloat>
#include <sstream>
#include <string_view>
#include <system_error>
#include <vector>
#ifndef __EMSCRIPTEN__
#include <thread>
#endif

#include "mesh.h"
#include "mesh_io.h"
#include "mesh_io_3ds.h"
#include "io_path_guard.h"   // io_guard::forLog
#include "parallel_ranges.h"
#include "parse_number.h"
#include "part_file.h"
#include <cgmath/cgmath.h>
#include "endianness.h"

int MeshIO::load (Mesh& mesh, const char *filename)
{
	int res = -1;
	if (!filename)
		return res;

	std::filesystem::path p(filename);
	std::string ext = p.extension().string();
	// Normalise to lower-case: extension() preserves case, so without this a file
	// named "toto.Stl" or "MODEL.STL" would match no branch and silently fail.
	std::transform(ext.begin(), ext.end(), ext.begin(),
		[](unsigned char c) { return (char)std::tolower(c); });

	if (ext == ".asc")
		res = MeshIO::import_asc(mesh, filename);
	else if (ext == ".npts" || ext == ".pset")
		res = MeshIO::import_pset(mesh, filename);
	else if (ext == ".obj")
		res = MeshIO::import_obj(mesh, filename);
	else if (ext == ".stl")
		res = MeshIO::import_stl(mesh, filename);
	else if (ext == ".off")
		res = MeshIO::import_off(mesh, filename);
	else if (ext == ".pgm")
		res = MeshIO::import_pgm(mesh, filename);
	else if (ext == ".pts")
		res = MeshIO::import_pts(mesh, filename);
	else if (ext == ".ply")
		res = MeshIO::import_ply(mesh, filename);
	else if (ext == ".u3d")
		res = MeshIO::import_u3d(mesh, filename);
	else if (ext == ".fbx")
		res = MeshIO::import_fbx(mesh, filename);
	else if (ext == ".max")
		res = MeshIO::import_max(mesh, filename);

	// check coherency
	if (mesh.GetNTextureCoordinates () == 0)
	{
		// desactivate texture coordinates if they are not provided
		for (unsigned int iFace = 0; iFace < mesh.GetNFaces (); iFace++)
		{
			mesh.FaceAt (iFace)->SetUsesTextureCoordinates (false);
		}
	}

	return res;
}

int MeshIO::save (const Mesh& mesh, const char *filename)
{
	if (!filename)
		return -1;

	if (strcmp (filename+(strlen(filename)-4), ".asc") == 0)
	  return MeshIO::export_asc(mesh, filename);
	else if (strcmp (filename+(strlen(filename)-5), ".npts") == 0 ||
		 strcmp (filename+(strlen(filename)-5), ".pset") == 0)
	  return MeshIO::export_pset(mesh, filename);
	else if (strcmp (filename+(strlen(filename)-4), ".obj") == 0)
	  return MeshIO::export_obj(mesh, filename);
	else if (strcmp (filename+(strlen(filename)-4), ".dae") == 0)
	  return MeshIO::export_dae(mesh, filename);
	else if (strcmp (filename+(strlen(filename)-4), ".cpp") == 0)
	  return MeshIO::export_cpp(mesh, filename);
	else if (strcmp (filename+(strlen(filename)-4), ".gts") == 0)
	  return MeshIO::export_gts(mesh, filename);
	else if (strcmp (filename+(strlen(filename)-4), ".off") == 0)
	  return MeshIO::export_off(mesh, filename);
	else if (strcmp (filename+(strlen(filename)-4), ".pts") == 0)
	  return MeshIO::export_pts(mesh, filename);
	else if (strcmp(filename + (strlen(filename) - 4), ".ply") == 0)
		return MeshIO::export_ply(mesh, filename);
	else if (strcmp(filename + (strlen(filename) - 4), ".stl") == 0)
		return MeshIO::export_stl(mesh, filename);
	else if (strcmp(filename + (strlen(filename) - 4), ".glb") == 0)
		return MeshIO::export_glb(mesh, filename);

	return -1;
}

// OBJ (+ MTL) : deplace dans mesh_io_obj.cpp, pour pouvoir etre compile sans
// mesh_io_3ds.h ni mesh_io_rply.h -- cf. la cible WebAssembly de maker.

#define BUFFER_SIZE 4096

//
// Lecteurs de nuages de points textuels (ASC, PSET, PTS)
//
// Ces trois formats sont une suite de nombres separes par des blancs, groupes
// en enregistrements de longueur fixe (9, 6 et 6 champs). Les anciens lecteurs
// bouclaient `while (!feof) fscanf (...)` sans tester le retour : le premier
// mot non numerique bloquait fscanf sur place, et la boucle ne finissait
// jamais. Ils lisaient aussi le fichier deux fois et ecrivaient le maillage
// composante par composante (8 s pour 3,5 M points ASC).
//
// Desormais : fichier lu d'un bloc, puis analyse EN PARALLELE par blocs coupes
// sur un blanc (aucun nombre n'est tranche). Passe 1 : chaque bloc compte ses
// nombres ; des sommes de prefixes donnent a chacun le rang global de son
// premier nombre, donc le champ de chaque nombre. Passe 2 : chaque bloc lit ses
// nombres et les ecrit a leur place definitive. Le premier nombre illisible
// arrete la lecture : seuls les enregistrements COMPLETS qui le precedent sont
// gardes (comme fscanf, qui s'arretait la... avant de boucler).
namespace
{
	inline bool recBlank (char c)
	{
		return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
	}

	// Fichier entier ; taille lue sur 64 bits, une seule allocation.
	bool readWholeFile (const char *filename, std::vector<char> &buf)
	{
		FILE *f = fopen (filename, "rb");
		if (!f)
			return false;
		buf.clear ();
		std::error_code ec;
		const std::uintmax_t size = std::filesystem::file_size (std::filesystem::path (filename), ec);
		if (!ec)
		{
			buf.resize ((size_t)size);
			buf.resize (fread (buf.data (), 1, buf.size (), f));
		}
		const size_t chunk = (size_t)1 << 24;   // taille inconnue ou fichier qui grossit
		for (;;)
		{
			const size_t used = buf.size ();
			buf.resize (used + chunk);
			const size_t n = fread (buf.data () + used, 1, chunk, f);
			buf.resize (used + n);
			if (n < chunk)
				break;
		}
		fclose (f);
		return true;
	}

	// Nombres de `buf`, enregistrements de strlen(fields) champs : 'f' flottant,
	// 'i' entier. `values` recoit nRecords * strlen(fields) valeurs (un entier
	// est range en float, exact jusqu'a 2^24).
	size_t readNumberRecords (const std::vector<char> &buf, const char *fields, std::vector<float> &values)
	{
		const size_t nFields = strlen (fields);
		const char *const begin = buf.data ();
		const char *const end = begin + buf.size ();

		// Blocs coupes sur un blanc.
		const size_t nChunks = cgmesh_internal::ChunkCount (buf.size ());
		std::vector<const char *> cuts (1, begin);
		for (size_t k = 1; k < nChunks; ++k)
		{
			const char *c = (std::max) (cuts.back (), begin + buf.size () * k / nChunks);
			while (c < end && !recBlank (*c)) c++;
			if (c > cuts.back () && c < end)
				cuts.push_back (c);
		}
		cuts.push_back (end);
		const unsigned int n = (unsigned int)(cuts.size () - 1);

		// Passe 1 : nombre de mots par bloc.
		std::vector<size_t> counts (n, 0);
		cgmesh_internal::ParallelRanges (n, 1u, [&] (unsigned int b, unsigned int e)
		{
			for (unsigned int k = b; k < e; ++k)
			{
				size_t c = 0;
				for (const char *p = cuts[k]; p < cuts[k + 1]; )
				{
					while (p < cuts[k + 1] && recBlank (*p)) p++;
					if (p >= cuts[k + 1]) break;
					c++;
					while (p < cuts[k + 1] && !recBlank (*p)) p++;
				}
				counts[k] = c;
			}
		});
		std::vector<size_t> first (n + 1, 0);
		for (unsigned int k = 0; k < n; ++k)
			first[k + 1] = first[k] + counts[k];
		const size_t total = first[n];

		// Passe 2 : lecture a la place definitive ; rang du premier mot illisible.
		values.assign (total, 0.0f);
		std::vector<size_t> firstError (n, total);
		cgmesh_internal::ParallelRanges (n, 1u, [&] (unsigned int b, unsigned int e)
		{
			for (unsigned int k = b; k < e; ++k)
			{
				size_t idx = first[k];
				for (const char *p = cuts[k]; p < cuts[k + 1]; )
				{
					while (p < cuts[k + 1] && recBlank (*p)) p++;
					if (p >= cuts[k + 1]) break;
					const char *t = p;
					while (p < cuts[k + 1] && !recBlank (*p)) p++;

					bool ok = false;
					if (fields[idx % nFields] == 'i')
					{
						const char *q = (t < p && *t == '+') ? t + 1 : t;
						int iv = 0;
						const std::from_chars_result r = std::from_chars (q, p, iv);
						ok = (r.ec == std::errc () && r.ptr == p);
						values[idx] = (float)iv;
					}
					else
					{
						float fv = 0.0f;
						const char *stop = nullptr;
						ok = cgmesh_internal::ParseFloat (t, p, fv, stop) && stop == p;
						values[idx] = fv;
					}
					if (!ok)
					{
						firstError[k] = idx;
						break;
					}
					idx++;
				}
			}
		});
		size_t usable = total;
		for (size_t err : firstError)
			usable = (std::min) (usable, err);
		const size_t nRecords = usable / nFields;
		values.resize (nRecords * nFields);
		return nRecords;
	}
}

//
// ASC : x y z r g b nx ny nz
//
int MeshIO::import_asc (Mesh& mesh, const char *filename)
{
	if (filename == nullptr)
		return -1;

	std::vector<char> buf;
	if (!readWholeFile (filename, buf))
	{
		printf ("[3DViewer] Unable to open %s", filename);
		return -1;
	}

	std::vector<float> v;
	const size_t n = readNumberRecords (buf, "fffiiifff", v);
	buf.clear (); buf.shrink_to_fit ();

	std::vector<float> pos (3 * n), col (3 * n), nor (3 * n);
	cgmesh_internal::ParallelRanges ((unsigned int)n, 1u << 16, [&] (unsigned int b, unsigned int e)
	{
		for (size_t i = b; i < e; ++i)
		{
			const float *r = &v[9 * i];
			for (int k = 0; k < 3; ++k)
			{
				pos[3 * i + k] = r[k];
				col[3 * i + k] = (float)((int)r[3 + k] / 255.);   // comme SetVertexColor (r/255., ...)
				nor[3 * i + k] = r[6 + k];
			}
		}
	});

	mesh.Init (0, 0);
	mesh.SetVertices (std::move (pos));
	mesh.SetVertexColors (std::move (col));
	mesh.SetVertexNormals (std::move (nor));
	return 0;
}

int MeshIO::export_asc (const Mesh& mesh, const char *filename)
{
	FILE *ptr = fopen (filename, "w");
	if (ptr == nullptr)
		return -1;
	const std::vector<float> &V = mesh.GetVertices ();
	const std::vector<float> &N = mesh.GetVertexNormals ();
	const std::vector<float> &C = mesh.GetVertexColors ();
	const bool hasN = N.size () == V.size ();
	const bool hasC = C.size () == V.size ();
	for (unsigned int i=0; i<mesh.GetNVertices (); i++)
	{
		const unsigned char r = hasC ? (unsigned char)(255.*C[3*i+0]) : 0;
		const unsigned char g = hasC ? (unsigned char)(255.*C[3*i+1]) : 0;
		const unsigned char b = hasC ? (unsigned char)(255.*C[3*i+2]) : 0;
		fprintf (ptr, "%f %f %f %d %d %d %f %f %f\n",
			 V[3*i+0], V[3*i+1], V[3*i+2],
			 r, g, b,
			 hasN ? N[3*i+0] : 0.f, hasN ? N[3*i+1] : 0.f, hasN ? N[3*i+2] : 0.f);
	}
	fclose (ptr);
	return 0;
}

//
// PSET : x y z nx ny nz
//
int MeshIO::import_pset (Mesh& mesh, const char *filename)
{
	if (filename == nullptr)
		return -1;

	std::vector<char> buf;
	if (!readWholeFile (filename, buf))
	{
		printf ("[3DViewer] Unable to open %s", filename);
		return -1;
	}

	std::vector<float> v;
	const size_t n = readNumberRecords (buf, "ffffff", v);
	buf.clear (); buf.shrink_to_fit ();

	std::vector<float> pos (3 * n), nor (3 * n);
	cgmesh_internal::ParallelRanges ((unsigned int)n, 1u << 16, [&] (unsigned int b, unsigned int e)
	{
		for (size_t i = b; i < e; ++i)
			for (int k = 0; k < 3; ++k)
			{
				pos[3 * i + k] = v[6 * i + k];
				nor[3 * i + k] = v[6 * i + 3 + k];
			}
	});

	mesh.Init (0, 0);
	mesh.SetVertices (std::move (pos));
	mesh.SetVertexColors (std::vector<float> (3 * n, 0.5f));   // couleur par defaut d'Init, comme avant
	mesh.SetVertexNormals (std::move (nor));
	return 0;
}

int MeshIO::export_pset (const Mesh& mesh, const char *filename)
{
	FILE *ptr = fopen (filename, "w");
	if (ptr == nullptr)
		return -1;
	const std::vector<float> &V = mesh.GetVertices ();
	const std::vector<float> &N = mesh.GetVertexNormals ();
	const bool hasN = N.size () == V.size ();
	for (unsigned int i=0; i<mesh.GetNVertices (); i++)
	{
		fprintf (ptr, "%f %f %f %f %f %f\n",
			 V[3*i+0], V[3*i+1], V[3*i+2],
			 hasN ? N[3*i+0] : 0.f, hasN ? N[3*i+1] : 0.f, hasN ? N[3*i+2] : 0.f);
	}
	fclose (ptr);
	return 0;
}


//
// DAE
//
int MeshIO::export_dae (const Mesh& mesh, const char *filename)
{
	FILE *ptr = fopen (filename, "w");

	// header
	char *header = (char*)
		"<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
		"<COLLADA xmlns=\"http://www.collada.org/2005/11/COLLADASchema\" version=\"1.4.1\">\n"
		"  <asset>\n"
		"    <contributor>\n"
		"      <author>Author</author>\n"
		"      <authoring_tool>Authoring Tool</authoring_tool>\n"
		"      <comments>Comments</comments>\n"
		"    </contributor>\n"
		"    <created></created>\n"
		"    <modified></modified>\n"
		"    <unit meter=\"0.01\" name=\"centimeter\"/>\n"
		"    <up_axis>Z_UP</up_axis>\n"
		"  </asset>\n";
	fprintf (ptr, "%s", header);

	// effects
	fprintf (ptr, "   <library_effects>\n");
	fprintf (ptr, "      <effect id=\"mat0_fx\" name=\"mat0_fx\">\n");
	fprintf (ptr, "         <profile_COMMON>\n");
	fprintf (ptr, "           <newparam sid=\"test_jpg-surface\">\n");
	fprintf (ptr, "               <surface type=\"2D\">\n");
	fprintf (ptr, "                  <init_from>test_jpg-img</init_from>\n");
	fprintf (ptr, "               </surface>\n");
	fprintf (ptr, "            </newparam>\n");
	fprintf (ptr, "            <newparam sid=\"test_jpg-sampler\">\n");
	fprintf (ptr, "               <sampler2D>\n");
	fprintf (ptr, "                  <source>test_jpg-surface</source>\n");
	fprintf (ptr, "               </sampler2D>\n");
	fprintf (ptr, "            </newparam>\n");
	fprintf (ptr, "            <technique sid=\"COMMON\">\n");
	fprintf (ptr, "               <phong>\n");
	fprintf (ptr, "                  <emission><color>0.000000 0.000000 0.000000 1</color></emission>\n");
	fprintf (ptr, "                  <ambient><color>0.000000 0.000000 0.000000 1</color></ambient>\n");
	fprintf (ptr, "                  <diffuse><texture texture=\"test_jpg-sampler\" texcoord=\"CHANNEL1\"/></diffuse>\n");
	fprintf (ptr, "                  <specular><color>0.330000 0.330000 0.330000 1</color></specular>\n");
	fprintf (ptr, "                  <shininess><float>20.000000</float></shininess>\n");
	fprintf (ptr, "                  <reflectivity><float>0.100000</float></reflectivity>\n");
	fprintf (ptr, "                  <transparent><color>1 1 1 1</color></transparent>\n");
	fprintf (ptr, "                  <transparency><float>0.000000</float></transparency>\n");
	fprintf (ptr, "               </phong>\n");
	fprintf (ptr, "            </technique>\n");
	fprintf (ptr, "         </profile_COMMON>\n");
	fprintf (ptr, "      </effect>\n");
	fprintf (ptr, "   </library_effects>\n");

	// library images
	fprintf (ptr, "  <library_images>\n");
	fprintf (ptr, "   <image id=\"test_jpg-img\" name=\"test_jpg-img\">\n");
	fprintf (ptr, "      <init_from>./test.jpg</init_from>\n");
	fprintf (ptr, "    </image>\n");
	fprintf (ptr, "  </library_images>\n");

	// library materials
	fprintf (ptr, "   <library_materials>\n");
	fprintf (ptr, "      <material id=\"mat0\" name=\"mat0\">\n");
	fprintf (ptr, "         <instance_effect url=\"#mat0_fx\"/>\n");
	fprintf (ptr, "      </material>\n");
	fprintf (ptr, "   </library_materials>\n");

	// library geometries
	fprintf (ptr, "  <library_geometries>\n");
	fprintf (ptr, "    <geometry id=\"GEO01-mesh\" name=\"GEO01\">\n");
	fprintf (ptr, "      <mesh>\n");
	fprintf (ptr, "        <source id=\"GEO01-Position\">\n");
	fprintf (ptr, "          <float_array id=\"GEO01-Position-array\" count=\"%d\">", 3*mesh.GetNVertices ());
	for (int i=0; i<3*mesh.GetNVertices (); i++)
		fprintf (ptr, "%f ", mesh.GetVertices ()[i]);
	fprintf (ptr, "</float_array>\n");
	fprintf (ptr, "          <technique_common>\n\n");
	fprintf (ptr, "            <accessor source=\"#GEO01-Position-array\" count=\"%d\" stride=\"3\">\n", mesh.GetNVertices ());
	fprintf (ptr, "              <param name=\"X\" type=\"float\"/>\n");
	fprintf (ptr, "              <param name=\"Y\" type=\"float\"/>\n");
	fprintf (ptr, "              <param name=\"Z\" type=\"float\"/>\n");
	fprintf (ptr, "            </accessor>\n");
	fprintf (ptr, "          </technique_common>\n");
	fprintf (ptr, "        </source>\n");
	fprintf (ptr, "        <source id=\"GEO01-UV\">\n");
	fprintf (ptr, "          <float_array id=\"GEO01-UV-array\" count=\"%d\">", 2*mesh.GetNTextureCoordinates ());
	for (int i=0; i<2*mesh.GetNTextureCoordinates (); i++)
		fprintf (ptr, "%f ", mesh.GetTextureCoordinates ()[i]);
	fprintf (ptr, "</float_array>\n");
	fprintf (ptr, "          <technique_common>\n");
	fprintf (ptr, "            <accessor source=\"#GEO01-UV-array\" count=\"%d\" stride=\"2\">\n", mesh.GetNTextureCoordinates ());
	fprintf (ptr, "              <param name=\"S\" type=\"float\"/>\n");
	fprintf (ptr, "              <param name=\"T\" type=\"float\"/>\n");
	fprintf (ptr, "            </accessor>\n");
	fprintf (ptr, "          </technique_common>\n");
	fprintf (ptr, "        </source>\n");
	fprintf (ptr, "        <vertices id=\"GEO01-Vertex\">\n");
	fprintf (ptr, "          <input semantic=\"POSITION\" source=\"#GEO01-Position\"/>\n");
	fprintf (ptr, "        </vertices>\n");
	fprintf (ptr, "        <triangles material=\"mat0\" count=\"%d\">\n", mesh.GetNFaces ());
	fprintf (ptr, "          <input offset=\"0\" semantic=\"VERTEX\" source=\"#GEO01-Vertex\"/>\n");
	fprintf (ptr, "          <input offset=\"1\" semantic=\"TEXCOORD\" source=\"#GEO01-UV\"/>\n");
	fprintf (ptr, "          <p>");
	for (int i=0; i<mesh.GetNFaces (); i++)
		for (int j=0; j<mesh.FaceAt (i)->GetNVertices (); j++)
			fprintf (ptr, "%d %d ", mesh.FaceAt (i)->GetVertex (j), mesh.FaceAt (i)->GetTexCoordIndex (j));
	fprintf (ptr, "</p>\n");
	fprintf (ptr, "        </triangles>\n");
	fprintf (ptr, "      </mesh>\n");
	fprintf (ptr, "    </geometry>\n");
	fprintf (ptr, "  </library_geometries>\n");

	// library visaul scenes
	fprintf (ptr, "  <library_visual_scenes>\n");
	fprintf (ptr, "    <visual_scene id=\"Scene\" name=\"Scene\">\n");
	fprintf (ptr, "     <node id=\"GEO01-node\" name=\"GEO01\" type=\"NODE\">\n");
	fprintf (ptr, "        <instance_geometry url=\"#GEO01-mesh\">\n");
	fprintf (ptr, "			<bind_material>\n");
	fprintf (ptr, "		                <technique_common>\n");
	fprintf (ptr, "                                 <instance_material symbol=\"mat0\" target=\"#mat0\">\n");
	fprintf (ptr, "                                          <bind_vertex_input input_semantic=\"TEXCOORD\" input_set=\"1\" semantic=\"CHANNEL1\"/>\n");
	fprintf (ptr, "                                 </instance_material>\n");
	fprintf (ptr, "                          </technique_common>\n");
	fprintf (ptr, "                 </bind_material>\n");
	fprintf (ptr, "        </instance_geometry>\n");
	fprintf (ptr, "      </node>\n");
	fprintf (ptr, "    </visual_scene>\n");
	fprintf (ptr, "  </library_visual_scenes>\n");
	fprintf (ptr, "  <scene>\n");
	fprintf (ptr, "    <instance_visual_scene url=\"#Scene\"/>\n");
	fprintf (ptr, "  </scene>\n");
	fprintf (ptr, "</COLLADA>\n");
	
	fclose (ptr);

	return 0;
}

//
// cpp
//
int MeshIO::export_cpp (const Mesh& mesh, const char *filename)
{
	int i;
  // Cette fonction cumulait quatre defauts, corriges ensemble parce qu'ils
  // s'enchainent :
  //
  //   1. `return false` sur les chemins d'ERREUR. La convention du module est
  //      0 = succes / -1 = echec (cf. export_obj), et false vaut 0 : l'appelant
  //      qui testait le code de retour croyait l'export reussi alors que le
  //      fichier n'avait meme pas pu etre ouvert. C'est le plus grave des quatre,
  //      et Sonar ne le signalait pas.
  //   2. La seconde boucle de recherche evaluait `modelname[i]` AVANT de borner
  //      `i>=0` : a i==0 sans '/', elle decrementait puis lisait modelname[-1]
  //      (cpp:S3519, mesh_io.cpp:400).
  //   3. `modelname = &modelname[i+1]` perdait le pointeur de base du strdup,
  //      rendant tout free() impossible (cpp:S3584).
  //   4. Le retour ligne 405 sautait le fclose (cpp:S2095, mesh_io.cpp:404).
  //
  // std::filesystem::path fait le travail des deux boucles sans arithmetique de
  // pointeur, donc sans aucun de ces quatre pieges.
  FILE *ptr = fopen (filename, "w");
  if (!ptr)
    {
      fprintf (stderr, "export_cpp: unable to open %s\n", filename);
      return -1;
    }

  const std::string stem = std::filesystem::path(filename).stem().string();
  if (stem.empty())
    {
      fprintf (stderr, "export_cpp: unable to extract name of the file\n");
      fclose (ptr);
      return -1;
    }
  // Le stem sert d'IDENTIFIANT C++ dans le fichier genere. Deux raisons de ne
  // pas l'ecrire tel quel :
  //
  //  1. CORRECTION -- un stem contenant un espace, un tiret ou un accent produit
  //     un identifiant invalide, donc un .cpp genere qui ne compile pas. Rien ne
  //     le signalait : l'export « reussissait ».
  //  2. INJECTION -- le chemin partait aussi dans un commentaire /* ... */. Un
  //     composant de repertoire contenant « * » suffit a le CLORE : sur
  //     `a*/piece.cpp`, le commentaire se ferme sur `a*/` et le reste de la
  //     ligne devient du code dans un fichier destine a etre compile. Windows
  //     interdit « * » dans un nom, Linux non.
  //
  // D'ou : identifiant restreint a [A-Za-z0-9_] et ne commencant pas par un
  // chiffre, et commentaire de LIGNE -- que « */ » ne peut plus fermer, et dont
  // forLog neutralise le seul caractere qui le romprait, le saut de ligne.
  std::string ident = stem;
  for (char &c : ident)
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
          (c >= '0' && c <= '9') || c == '_'))
      c = '_';
  if (ident[0] >= '0' && ident[0] <= '9')
    ident.insert (ident.begin (), '_');
  const char *modelname = ident.c_str();

  fprintf (ptr, "// model coming from %s\n\n", io_guard::forLog (filename).c_str());

  /* n_vertices & n_faces */
  int n_vertices = mesh.GetNVertices ();
  int n_faces    = mesh.GetNFaces ();
  fprintf (ptr, "static int %s_n_vertices = %d;\n", modelname, n_vertices);
  fprintf (ptr, "static int %s_n_faces = %d;\n\n", modelname, n_faces);
  
  /* vertices */
  float x, y, z;
  fprintf (ptr, "static float %s_vertices[] = {", modelname);
  x = mesh.GetVertices ()[0];
  y = mesh.GetVertices ()[1];
  z = mesh.GetVertices ()[2];
  fprintf (ptr, "%f, %f, %f,\n", x, y, z);
  for (i=1; i<n_vertices-1; i++)
    {
  x = mesh.GetVertices ()[3*i];
  y = mesh.GetVertices ()[3*i+1];
  z = mesh.GetVertices ()[3*i+2];
      fprintf (ptr, "\t\t%f, %f, %f,\n", x, y, z);
    }
  x = mesh.GetVertices ()[3*i];
  y = mesh.GetVertices ()[3*i+1];
  z = mesh.GetVertices ()[3*i+2];
  fprintf (ptr, "\t\t%f, %f, %f};\n\n", x, y, z);

  /* faces */
  int a, b, c;
  fprintf (ptr, "static int %s_faces[] = {", modelname);
  a = mesh.FaceAt (0)->GetVertex(0);
  b = mesh.FaceAt (0)->GetVertex(1);
  c = mesh.FaceAt (0)->GetVertex(2);
  fprintf (ptr, "%d, %d, %d,\n", a, b, c);
  for (i=1; i<n_faces-1; i++)
    {
  a = mesh.FaceAt (i)->GetVertex(0);
  b = mesh.FaceAt (i)->GetVertex(1);
  c = mesh.FaceAt (i)->GetVertex(2);
      fprintf (ptr, "\t\t%d, %d, %d,\n", a, b , c);
    }
  a = mesh.FaceAt (i)->GetVertex(0);
  b = mesh.FaceAt (i)->GetVertex(1);
  c = mesh.FaceAt (i)->GetVertex(2);
  fprintf (ptr, "\t\t%d, %d, %d};\n\n", a, b, c);

  /* vertices normales */
  fprintf (ptr, "static float %s_vertices_normales[] = {", modelname);
  const float *vertices_normales = mesh.GetVertexNormals ().data();
  fprintf (ptr, "%f, %f, %f,\n", vertices_normales[0], vertices_normales[1], vertices_normales[2]);
  for (i=1; i<n_vertices-1; i++)
    fprintf (ptr, "\t\t%f, %f, %f,\n",
	     vertices_normales[3*i], vertices_normales[3*i+1], vertices_normales[3*i+2]);
  fprintf (ptr, "\t\t%f, %f, %f};\n\n",
	   vertices_normales[3*i], vertices_normales[3*i+1], vertices_normales[3*i+2]);

  fclose (ptr);

  return 0;
}

//
// GTS
//
int MeshIO::export_gts (const Mesh& mesh, const char *filename)
{
  int i;
  FILE *ptr = fopen (filename, "w");
  
  fprintf (ptr, "%d %d %d\n", mesh.GetNVertices (), 3*mesh.GetNFaces (), mesh.GetNFaces ());
  
  // vertices
  for (i=0; i<mesh.GetNVertices (); i++)
    fprintf (ptr, "%f %f %f\n", mesh.GetVertices ()[3*i], mesh.GetVertices ()[3*i+1], mesh.GetVertices ()[3*i+2]);

  // edges
  for (i=0; i<mesh.GetNFaces (); i++)
    {
	    int a = mesh.FaceAt (i)->GetVertex (0);
	    int b = mesh.FaceAt (i)->GetVertex (1);
	    int c = mesh.FaceAt (i)->GetVertex (2);
      fprintf (ptr, "%d %d\n", 1+a, 1+b);
      fprintf (ptr, "%d %d\n", 1+b, 1+c);
      fprintf (ptr, "%d %d\n", 1+c, 1+a);
    }

  // faces
  for (i=0; i<mesh.GetNFaces (); i++)
    fprintf (ptr, "%d %d %d\n", 3*i+1, 3*i+2, 3*i+3);

  fclose (ptr);

  return 0;
}


//
// OFF
//
/**
* Read a mesh from an 'off' file.
*
* header :
*   OFF
*   nv nf ne          (sur la ligne de OFF ou la suivante ; ne est ignore)
* body :
*   x y z             nv lignes
*   n i1 ... in [...] nf lignes : polygone de n >= 3 sommets ; le reste de la
*                     ligne (couleur de face) est ignore
*
* Les faces sont des polygones quelconques : OpenSCAD, entre autres, ecrit des
* quadrilateres et des n-gones pour les objets qui ne passent pas par CGAL.
* Toute lecture est verifiee ; en cas d'echec, le maillage est rendu vide.
*/
int MeshIO::import_off (Mesh& mesh, const char *filename)
{
  std::unique_ptr<FILE, int (*)(FILE*)> file (fopen (filename, "r"), &fclose);
  if (!file)
    return -1;
  FILE* ptr = file.get ();

  auto fail = [&mesh] () { mesh.Init (0, 0); return -1; };
  // Saute la fin de la ligne courante ; faux si le fichier s'arrete avant.
  auto skipLine = [ptr] () {
    int ch = 0;
    while ((ch = fgetc (ptr)) != EOF && ch != '\n') {}
    return ch != EOF;
  };

  // file_size et non ftell : ftell rend un long, 32 bits sous MSVC.
  std::error_code sizeError;
  const std::uintmax_t size = std::filesystem::file_size (std::filesystem::path (filename), sizeError);
  if (sizeError)
    return fail ();
  const long long fileSize = static_cast<long long> (std::min<std::uintmax_t> (size, static_cast<std::uintmax_t> (LLONG_MAX)));

  char id[4] = { 0, 0, 0, 0 };
  if (!fgets (id, 4, ptr) || strncmp (id, "OFF", 3) != 0)
    return fail ();

  long long nv = 0, nf = 0;
  if (fscanf (ptr, "%lld %lld", &nv, &nf) != 2 || nv < 0 || nf < 0)
    return fail ();
  if (!skipLine () && nv > 0)   // nombre d'aretes, ignore
    return fail ();

  // Un sommet occupe au moins 6 octets ("0 0 0\n"), une face au moins 8
  // ("3 0 1 2\n") : un en-tete qui annonce davantage que le fichier ne peut
  // contenir est faux, et l'allocation qu'il reclamerait n'a pas lieu.
  if (fileSize < 0 || nv > fileSize / 6 || nf > fileSize / 8)
    return fail ();

  mesh.Init ((unsigned int) nv, (unsigned int) nf);

  for (long long i = 0; i < nv; i++)
  {
    // fscanf est variadique : pas d'adresse sur la vue const.
    float px = 0.f, py = 0.f, pz = 0.f;
    if (fscanf (ptr, "%f %f %f", &px, &py, &pz) != 3)
      return fail ();
    mesh.SetVertex ((unsigned int) i, px, py, pz);
  }

  for (long long i = 0; i < nf; i++)
  {
    long long n = 0;
    if (fscanf (ptr, "%lld", &n) != 1 || n < 3 || n > nv)
      return fail ();

    // write into the face already allocated by mesh.Init() (do NOT leak a new one)
    auto pFace = mesh.FaceAt ((unsigned int) i);
    pFace->SetNVertices ((unsigned int) n);
    for (long long k = 0; k < n; k++)
    {
      // fscanf est variadique : pas d'adresse sur un accesseur.
      long long index = -1;
      if (fscanf (ptr, "%lld", &index) != 1 || index < 0 || index >= nv)
        return fail ();
      pFace->SetVertex ((unsigned int) k, (unsigned int) index);
    }
    if (!skipLine () && i + 1 < nf)   // couleur de face eventuelle
      return fail ();
  }

  return 0;
}

/**
* export into off file
*/
int MeshIO::export_off (const Mesh& mesh, const char *filename)
{
  std::unique_ptr<FILE, int (*)(FILE*)> file (fopen (filename, "w"), &fclose);
  if (!file)
    return -1;
  FILE* ptr = file.get ();

  // Les trous laisses par Mesh::RemoveFace ne sont pas des faces.
  unsigned int nFaces = 0;
  for (unsigned int i = 0; i < mesh.GetNFaces (); i++)
    if (mesh.FaceAt (i).IsValid ())
      nFaces++;

  fprintf (ptr, "OFF\n");
  fprintf (ptr, "%u %u 0\n", mesh.GetNVertices (), nFaces);

  for (unsigned int i = 0; i < mesh.GetNVertices (); i++)
    fprintf (ptr, "%f %f %f\n", mesh.GetVertices ()[3*i], mesh.GetVertices ()[3*i+1], mesh.GetVertices ()[3*i+2]);

  for (unsigned int i = 0; i < mesh.GetNFaces (); i++)
  {
    const auto face = mesh.FaceAt (i);
    if (!face.IsValid ())
      continue;
    fprintf (ptr, "%d", face->GetNVertices ());
    for (int k = 0; k < face->GetNVertices (); k++)
      fprintf (ptr, " %d", face->GetVertex (k));
    fprintf (ptr, "\n");
  }

  return ferror (ptr) ? -1 : 0;
}

//
// PGM
//
// Lecture en memoire, en-tete et donnees valides (debt_cgmesh.md A#4). L'ancien
// lecteur lisait les valeurs ASCII (P2) caractere par caractere (`%c`) au lieu
// d'entiers, ne verifiait ni `levels` ni le `fread`, calculait width*height en
// int, et sautait TOUS les blancs apres l'en-tete d'un P5 -- avalant un premier
// pixel de valeur 9, 10, 13 ou 32. Un P5 a plus de 255 niveaux (2 octets par
// pixel, gros-boutiste) etait lu octet par octet.
namespace
{
	// Saute blancs et commentaires (# jusqu'a la fin de la ligne).
	const char *pgmSkip (const char *p, const char *e)
	{
		while (p < e)
		{
			if (recBlank (*p)) { p++; continue; }
			if (*p == '#') { while (p < e && *p != '\n') p++; continue; }
			break;
		}
		return p;
	}

	bool pgmInt (const char *&p, const char *e, long long &out)
	{
		p = pgmSkip (p, e);
		const std::from_chars_result r = std::from_chars (p, e, out);
		if (r.ec != std::errc ())
			return false;
		p = r.ptr;
		return true;
	}
}

/**
* Reads a mesh from a 'pgm' file. It creates a 3D surface as a height field.
*/
int MeshIO::import_pgm (Mesh& mesh, const char *filename)
{
	std::vector<char> buf;
	if (!readWholeFile (filename, buf))
	{
		printf ("couldn't open \"%s\"\n", filename);
		return -1;
	}
	const char *p = buf.data ();
	const char *const e = p + buf.size ();

	// « P2 » ou « P5 » (l'ancien lecteur tolerait un blanc entre les deux).
	p = pgmSkip (p, e);
	if (p >= e || *p != 'P')
	{
		printf ("\"%s\" is not a valid PGM file\n", filename);
		return -1;
	}
	p++;
	while (p < e && (*p == ' ' || *p == '\t')) p++;
	const char kind = (p < e) ? *p : 0;
	if (kind != '2' && kind != '5')
	{
		printf ("\"%s\" is not a valid PGM file\n", filename);
		return -1;
	}
	p++;

	long long width = 0, height = 0, levels = 0;
	if (!pgmInt (p, e, width) || !pgmInt (p, e, height) || width <= 0 || height <= 0)
	{
		printf ("invalid PGM dimensions in \"%s\"\n", filename);
		return -1;
	}
	if (!pgmInt (p, e, levels) || levels <= 0 || levels > 65535)
	{
		printf ("invalid PGM maximum value in \"%s\"\n", filename);
		return -1;
	}
	// Plafond : la grille devient un maillage de w*h sommets et 2(w-1)(h-1)
	// faces, indexes sur 32 bits.
	const unsigned long long count = (unsigned long long)width * (unsigned long long)height;
	if (count > (1ull << 28))
	{
		printf ("PGM too large in \"%s\"\n", filename);
		return -1;
	}
	const size_t nPixels = (size_t)count;
	std::vector<int> data (nPixels);

	if (kind == '5')   // binaire : UN blanc apres l'en-tete, puis les pixels
	{
		if (p >= e || !recBlank (*p))
		{
			printf ("invalid PGM header in \"%s\"\n", filename);
			return -1;
		}
		p++;
		const size_t bytesPerPixel = (levels > 255) ? 2 : 1;
		if ((size_t)(e - p) < nPixels * bytesPerPixel)
		{
			printf ("truncated PGM data in \"%s\"\n", filename);
			return -1;
		}
		const unsigned char *u = (const unsigned char *)p;
		for (size_t i = 0; i < nPixels; i++)
			data[i] = (bytesPerPixel == 1) ? u[i] : ((int)u[2*i] << 8) | u[2*i+1];
	}
	else               // ASCII : des entiers
	{
		for (size_t i = 0; i < nPixels; i++)
		{
			long long v = 0;
			if (!pgmInt (p, e, v) || v < 0)
			{
				printf ("truncated PGM data in \"%s\"\n", filename);
				return -1;
			}
			data[i] = (int)v;
		}
	}

	// equalization
	int min = data[0];
	int max = data[0];
	for (size_t i=0; i<nPixels; i++)
	{
		if (data[i] > max) max = data[i];
		if (data[i] < min) min = data[i];
	}
	if (max > min)
		for (size_t i=0; i<nPixels; i++)
			data[i] = 255*(data[i]-min)/(max-min);

	// translation to center
	const int w = (int)width, h = (int)height;
	const float x_trans = -w/2.0;
	const float y_trans = -h/2.0;

	const unsigned int nv = (unsigned int)nPixels;
	std::vector<float> pos (3 * (size_t)nv);
	for (int j=0; j<h; j++)
		for (int i=0; i<w; i++)
		{
			const size_t k = (size_t)j*w+i;
			pos[3*k]   = (float)i+x_trans;
			pos[3*k+1] = (float)(h-1-j)+y_trans;
			pos[3*k+2] = (float)(255-data[k]/3.0)-150.0;
		}

	std::vector<unsigned int> idx;
	idx.reserve (6 * (size_t)(w-1) * (size_t)(h-1));
	for (int j=0; j<h-1; j++)
		for (int i=0; i<w-1; i++)
		{
			idx.push_back (j*w+i);       idx.push_back ((j+1)*w+i);   idx.push_back (j*w+i+1);
			idx.push_back ((j+1)*w+i+1); idx.push_back (j*w+i+1);     idx.push_back ((j+1)*w+i);
		}

	// Init dimensionne normales (nulles) et couleurs (0,5) comme avant ;
	// SetVertices au meme compte les conserve.
	mesh.Init (nv, 0);
	mesh.SetVertices (std::move (pos));
	mesh.SetTriangleFaces (std::move (idx));
	return 0;
}

//
// PTS : x y z r g b
//
int MeshIO::import_pts (Mesh& mesh, const char *filename)
{
	std::vector<char> buf;
	if (!readWholeFile (filename, buf))
	{
		printf ("unable to open %s\n", filename);
		return -1;
	}

	std::vector<float> v;
	const size_t n = readNumberRecords (buf, "fffiii", v);
	buf.clear (); buf.shrink_to_fit ();

	std::vector<float> pos (3 * n), col (3 * n);
	for (size_t i = 0; i < n; ++i)
		for (int k = 0; k < 3; ++k)
		{
			pos[3 * i + k] = v[6 * i + k];
			col[3 * i + k] = (float)((float)(int)v[6 * i + 3 + k] / 255.0);
		}

	mesh.Init (0, 0);
	mesh.SetVertices (std::move (pos));
	mesh.SetVertexColors (std::move (col));
	mesh.SetVertexNormals (std::vector<float> (3 * n, 0.0f));   // nulles, comme apres Init
	return 0;
}

// 0 en cas de succes, -1 sinon (convention des autres ecrivains ; rendait
// true/false, soit 1 au succes). Le format porte des couleurs : un maillage
// sans couleurs par sommet est refuse.
int MeshIO::export_pts (const Mesh& mesh, const char *filename)
{
	if (mesh.GetVertices ().empty () || mesh.GetVertexColors ().size () != mesh.GetVertices ().size ())
		return -1;

	FILE *ptr = fopen (filename, "w");
	if (!ptr)
	{
		printf ("unable to open %s\n", filename);
		return -1;
	}

	for (unsigned int i=0; i<mesh.GetNVertices (); i++)
	{
		fprintf (ptr, "%f %f %f %d %d %d\n",
			mesh.GetVertices ()[3*i], mesh.GetVertices ()[3*i+1], mesh.GetVertices ()[3*i+2],
			(int)(mesh.GetVertexColors ()[3*i]*255.0), (int)(mesh.GetVertexColors ()[3*i+1]*255.0), (int)(mesh.GetVertexColors ()[3*i+2]*255.0));
	}

	fclose (ptr);
	return 0;
}

//
// PLY
//
#include "mesh_io_rply.h"

// Contexte de lecture PLY. RPly appelle les rappels UNE COMPOSANTE A LA FOIS, et
// il faut donc suivre le sommet (resp. la face) en cours de remplissage.
//
// La convention de RPly qu'on exploite : pour un sommet, `dim == 0` marque la
// premiere composante ; pour une face, `value_index == -1` annonce son arite.
//
// Les rappels remplissent des TABLEAUX LOCAUX, poses en bloc dans le maillage a
// la fin (auparavant : un accesseur par composante, chacun incrementant la
// revision, et un FaceAt par indice). Et ils VALIDENT ce qui vient du fichier
// (debt_cgmesh.md A#1) : un indice de sommet hors bornes ou une arite aberrante
// font echouer l'import -- un indice forge devenait plus loin une ecriture hors
// bornes (Che_mesh::create_half_edge).
namespace {

// Arite maximale acceptee pour une face PLY (la liste est prefixee par un compte
// lu dans le fichier : un compte forge allouait autant de coins).
constexpr long kPlyMaxFaceArity = 1 << 16;

struct PlyReadContext
{
    long          nVertices     = 0;
    long          nFaces        = 0;
    std::vector<float> pos, nor, col;
    long          vertexCursor  = -1;  // sommet en cours de remplissage
    std::vector<unsigned int> arity;   // une entree par face
    std::vector<unsigned int> corners; // coins, faces bout a bout
    unsigned int  cornersExpected = 0; // coins restant a lire pour la face en cours
    bool          error = false;
    std::string   message;
};

} // namespace

// ---------------------------------------------------------------------------
//  Chemin rapide PLY (2026-12-01)
// ---------------------------------------------------------------------------
//
// RPly appelle une fonction par VALEUR, en passant par un double : 0,7 s pour
// un PLY binaire de 3,5 M sommets et 7 M faces, 1,9 s en ASCII. Pour la
// disposition de loin la plus courante -- un element `vertex` aux proprietes
// scalaires, puis eventuellement un element `face` -- le fichier est lu d'un
// bloc et decode directement : sommets en parallele, faces en sequentiel (leurs
// lignes sont de longueur variable). Les valeurs sont converties EXACTEMENT
// comme par RPly et ses rappels (double puis float ; couleurs / 255. ; meme
// lecture ASCII que ascii_word_double / ascii_word_int, memes bornes par type),
// et validees de meme (A#1) : le maillage obtenu est identique.
//
// Toute autre disposition (autre element, liste dans `vertex`, en-tete
// inattendu) rend PlyFast::NotHandled et la lecture passe par RPly.
namespace {

enum class PlyType { Int8, UInt8, Int16, UInt16, Int32, UInt32, Float32, Float64, Invalid };

PlyType plyTypeFromName (const std::string &n)
{
	if (n == "char"   || n == "int8")    return PlyType::Int8;
	if (n == "uchar"  || n == "uint8")   return PlyType::UInt8;
	if (n == "short"  || n == "int16")   return PlyType::Int16;
	if (n == "ushort" || n == "uint16")  return PlyType::UInt16;
	if (n == "int"    || n == "int32")   return PlyType::Int32;
	if (n == "uint"   || n == "uint32")  return PlyType::UInt32;
	if (n == "float"  || n == "float32") return PlyType::Float32;
	if (n == "double" || n == "float64") return PlyType::Float64;
	return PlyType::Invalid;
}

size_t plyTypeSize (PlyType t)
{
	switch (t)
	{
	case PlyType::Int8: case PlyType::UInt8: return 1;
	case PlyType::Int16: case PlyType::UInt16: return 2;
	case PlyType::Int32: case PlyType::UInt32: case PlyType::Float32: return 4;
	case PlyType::Float64: return 8;
	default: return 0;
	}
}

bool plyIsFloat (PlyType t) { return t == PlyType::Float32 || t == PlyType::Float64; }

// Bornes de RPly (PLY_*_MAX / MIN) pour une valeur lue en ASCII.
bool plyInRange (PlyType t, double v)
{
	switch (t)
	{
	case PlyType::Int8:    return v >= -128 && v <= 127;
	case PlyType::UInt8:   return v >= 0 && v <= 255;
	case PlyType::Int16:   return v >= -32768 && v <= 32767;
	case PlyType::UInt16:  return v >= 0 && v <= 65535;
	case PlyType::Int32:   return v >= -2147483648.0 && v <= 2147483647.0;
	case PlyType::UInt32:  return v >= 0 && v <= 4294967295.0;
	case PlyType::Float32: return v >= -FLT_MAX && v <= FLT_MAX;
	case PlyType::Float64: return v >= -DBL_MAX && v <= DBL_MAX;
	default: return false;
	}
}

// Valeur binaire, comme ibinary_* de RPly (ply_read_chunk_reverse si
// l'ordre des octets du fichier differe de celui de la machine).
double plyBinaryValue (const unsigned char *p, PlyType t, bool swap)
{
	unsigned char b[8];
	const size_t n = plyTypeSize (t);
	if (swap) { for (size_t i = 0; i < n; i++) b[i] = p[n - 1 - i]; }
	else      { memcpy (b, p, n); }
	switch (t)
	{
	case PlyType::Int8:    { int8_t v;   memcpy (&v, b, 1); return v; }
	case PlyType::UInt8:   { uint8_t v;  memcpy (&v, b, 1); return v; }
	case PlyType::Int16:   { int16_t v;  memcpy (&v, b, 2); return v; }
	case PlyType::UInt16:  { uint16_t v; memcpy (&v, b, 2); return v; }
	case PlyType::Int32:   { int32_t v;  memcpy (&v, b, 4); return v; }
	case PlyType::UInt32:  { uint32_t v; memcpy (&v, b, 4); return v; }
	case PlyType::Float32: { float v;    memcpy (&v, b, 4); return v; }
	case PlyType::Float64: { double v;   memcpy (&v, b, 8); return v; }
	default: return 0.0;
	}
}

// Mot ASCII, comme iascii_* : mot entier consomme, puis bornes du type.
bool plyAsciiValue (const char *w, const char *we, PlyType t, double &out)
{
	if (plyIsFloat (t))
	{
		const char *stop = nullptr;
		if (!cgmesh_internal::ParseDouble (w, we, out, stop) || stop != we)
			return false;
	}
	else
	{
		if (w < we && *w == '+') w++;
		long long v = 0;
		const std::from_chars_result r = std::from_chars (w, we, v);
		if (r.ec != std::errc () || r.ptr != we)
			return false;
		out = (double)v;
	}
	return plyInRange (t, out);
}

struct PlyProperty
{
	std::string name;
	bool        isList = false;
	PlyType     type = PlyType::Invalid;       // scalaire, ou type des elements
	PlyType     countType = PlyType::Invalid;  // liste
};

struct PlyElement
{
	std::string name;
	long long   count = 0;
	std::vector<PlyProperty> props;
};

enum class PlyFast { Done, NotHandled, Failed };

// Role d'une propriete de sommet : 0..2 position, 3..5 normale, 6..8 couleur,
// -1 ignoree (memes noms que les rappels RPly).
int plyVertexRole (const std::string &n)
{
	static const char *kNames[9] = { "x", "y", "z", "nx", "ny", "nz", "red", "green", "blue" };
	for (int i = 0; i < 9; i++)
		if (n == kNames[i]) return i;
	return -1;
}

PlyFast plyFastRead (const char *filename, PlyReadContext &ctx, bool &hasColors)
{
	std::vector<char> buf;
	if (!readWholeFile (filename, buf))
		return PlyFast::NotHandled;   // RPly signalera l'erreur d'ouverture
	const char *p = buf.data ();
	const char *const e = p + buf.size ();

	// --- En-tete --------------------------------------------------------
	auto nextLine = [&] (std::string &line) -> bool
	{
		if (p >= e) return false;
		const char *nl = static_cast<const char *> (memchr (p, '\n', (size_t)(e - p)));
		const char *le = nl ? nl : e;
		line.assign (p, le);
		if (!line.empty () && line.back () == '\r') line.pop_back ();
		p = nl ? nl + 1 : e;
		return true;
	};
	std::string line;
	if (!nextLine (line) || line != "ply")
		return PlyFast::NotHandled;
	int format = -1;   // 0 ascii, 1 binaire petit-boutiste, 2 gros-boutiste
	std::vector<PlyElement> elements;
	bool endHeader = false;
	while (nextLine (line))
	{
		std::istringstream ss (line);
		std::string kw;
		ss >> kw;
		if (kw.empty () || kw == "comment" || kw == "obj_info")
			continue;
		if (kw == "format")
		{
			std::string f, version;
			ss >> f >> version;
			if (f == "ascii") format = 0;
			else if (f == "binary_little_endian") format = 1;
			else if (f == "binary_big_endian") format = 2;
			else return PlyFast::NotHandled;
		}
		else if (kw == "element")
		{
			PlyElement el;
			if (!(ss >> el.name >> el.count) || el.count < 0)
				return PlyFast::NotHandled;
			elements.push_back (el);
		}
		else if (kw == "property")
		{
			if (elements.empty ())
				return PlyFast::NotHandled;
			PlyProperty pr;
			std::string t;
			ss >> t;
			if (t == "list")
			{
				std::string ct, it;
				ss >> ct >> it >> pr.name;
				pr.isList = true;
				pr.countType = plyTypeFromName (ct);
				pr.type = plyTypeFromName (it);
				if (pr.countType == PlyType::Invalid || plyIsFloat (pr.countType))
					return PlyFast::NotHandled;
			}
			else
			{
				pr.type = plyTypeFromName (t);
				ss >> pr.name;
			}
			if (pr.type == PlyType::Invalid || pr.name.empty ())
				return PlyFast::NotHandled;
			elements.back ().props.push_back (pr);
		}
		else if (kw == "end_header")
		{
			endHeader = true;
			break;
		}
		else
			return PlyFast::NotHandled;
	}
	if (!endHeader || format < 0 || elements.empty () || elements[0].name != "vertex")
		return PlyFast::NotHandled;
	if (elements.size () > 2 || (elements.size () == 2 && elements[1].name != "face"))
		return PlyFast::NotHandled;
	const PlyElement &vel = elements[0];
	for (const PlyProperty &pr : vel.props)
		if (pr.isList)
			return PlyFast::NotHandled;
	const PlyElement *fel = elements.size () == 2 ? &elements[1] : nullptr;
	int faceList = -1;   // indice de la propriete vertex_indices
	if (fel)
		for (size_t i = 0; i < fel->props.size (); i++)
			if (fel->props[i].isList && fel->props[i].name == "vertex_indices")
				faceList = (int)i;
	if (vel.count > (1LL << 30) || (fel && fel->count > (1LL << 30)))
		return PlyFast::Failed;

	ctx.nVertices = (long)vel.count;
	ctx.nFaces = (fel && faceList >= 0) ? (long)fel->count : 0;
	const size_t nv = (size_t)ctx.nVertices;
	hasColors = false;
	std::vector<int> roles;
	for (const PlyProperty &pr : vel.props)
	{
		roles.push_back (plyVertexRole (pr.name));
		if (pr.name == "red") hasColors = true;   // comme bColors de RPly
	}
	ctx.pos.assign (3 * nv, 0.0f);
	ctx.nor.assign (3 * nv, 0.0f);
	ctx.col.assign (3 * nv, hasColors ? 0.0f : 0.5f);
	auto store = [&ctx, &roles] (size_t v, size_t prop, double value)
	{
		const int r = roles[prop];
		if (r < 0) return;
		if (r < 3)      ctx.pos[3 * v + r]     = (float)value;
		else if (r < 6) ctx.nor[3 * v + r - 3] = (float)value;
		else            ctx.col[3 * v + r - 6] = (float)(value / 255.);
	};
	auto addFaceCount = [&ctx] (double value) -> bool
	{
		if ((long)ctx.arity.size () >= ctx.nFaces || value < 0 || value > kPlyMaxFaceArity)
		{
			ctx.error = true; ctx.message = "arite de face invalide";
			return false;
		}
		ctx.arity.push_back ((unsigned int)value);
		return true;
	};
	auto addCorner = [&ctx] (double value) -> bool
	{
		if (value < 0 || value >= (double)ctx.nVertices)
		{
			ctx.error = true; ctx.message = "indice de sommet hors bornes";
			return false;
		}
		ctx.corners.push_back ((unsigned int)value);
		return true;
	};
	ctx.arity.reserve ((size_t)ctx.nFaces);
	ctx.corners.reserve (3 * (size_t)ctx.nFaces);

	if (format != 0)
	{
		// --- Binaire ------------------------------------------------------
		const uint16_t one = 1;
		const bool hostLittle = *(const unsigned char *)&one == 1;
		const bool swap = (format == 1) != hostLittle;
		std::vector<size_t> offs;
		size_t stride = 0;
		for (const PlyProperty &pr : vel.props) { offs.push_back (stride); stride += plyTypeSize (pr.type); }
		if ((size_t)(e - p) / (stride ? stride : 1) < nv)
			return PlyFast::Failed;   // fichier tronque
		const unsigned char *vb = (const unsigned char *)p;
		cgmesh_internal::ParallelRanges ((unsigned int)nv, 1u << 16, [&] (unsigned int b, unsigned int en)
		{
			for (size_t v = b; v < en; v++)
				for (size_t k = 0; k < vel.props.size (); k++)
					if (roles[k] >= 0)
						store (v, k, plyBinaryValue (vb + v * stride + offs[k], vel.props[k].type, swap));
		});
		const unsigned char *q = vb + nv * stride;
		const unsigned char *const qe = (const unsigned char *)e;
		if (fel)
			for (long long f = 0; f < fel->count; f++)
				for (size_t k = 0; k < fel->props.size (); k++)
				{
					const PlyProperty &pr = fel->props[k];
					if (!pr.isList)
					{
						if ((size_t)(qe - q) < plyTypeSize (pr.type)) return PlyFast::Failed;
						q += plyTypeSize (pr.type);
						continue;
					}
					if ((size_t)(qe - q) < plyTypeSize (pr.countType)) return PlyFast::Failed;
					const double cnt = plyBinaryValue (q, pr.countType, swap);
					q += plyTypeSize (pr.countType);
					if (cnt < 0) return PlyFast::Failed;
					const size_t isz = plyTypeSize (pr.type);
					if ((size_t)(qe - q) / isz < (size_t)cnt) return PlyFast::Failed;
					if ((int)k == faceList)
					{
						if (!addFaceCount (cnt)) return PlyFast::Failed;
						for (size_t c = 0; c < (size_t)cnt; c++)
							if (!addCorner (plyBinaryValue (q + c * isz, pr.type, swap))) return PlyFast::Failed;
					}
					q += (size_t)cnt * isz;
				}
		return PlyFast::Done;
	}

	// --- ASCII -----------------------------------------------------------
	// Sommets : nv * np mots, analyses en parallele par blocs coupes sur un
	// blanc, chacun connaissant le rang global de son premier mot.
	const size_t np = vel.props.size ();
	const size_t nVertexTokens = nv * np;
	const char *const dataBegin = p;
	const size_t nChunks = cgmesh_internal::ChunkCount ((size_t)(e - dataBegin));
	std::vector<const char *> cuts (1, dataBegin);
	for (size_t k = 1; k < nChunks; ++k)
	{
		const char *c = (std::max) (cuts.back (), dataBegin + (size_t)(e - dataBegin) * k / nChunks);
		while (c < e && !recBlank (*c)) c++;
		if (c > cuts.back () && c < e) cuts.push_back (c);
	}
	cuts.push_back (e);
	const unsigned int n = (unsigned int)(cuts.size () - 1);
	std::vector<size_t> counts (n, 0);
	cgmesh_internal::ParallelRanges (n, 1u, [&] (unsigned int b, unsigned int en)
	{
		for (unsigned int k = b; k < en; ++k)
		{
			size_t c = 0;
			for (const char *s = cuts[k]; s < cuts[k + 1]; )
			{
				while (s < cuts[k + 1] && recBlank (*s)) s++;
				if (s >= cuts[k + 1]) break;
				c++;
				while (s < cuts[k + 1] && !recBlank (*s)) s++;
			}
			counts[k] = c;
		}
	});
	std::vector<size_t> first (n + 1, 0);
	for (unsigned int k = 0; k < n; ++k) first[k + 1] = first[k] + counts[k];
	if (first[n] < nVertexTokens)
		return PlyFast::Failed;   // fichier tronque

	std::vector<char> bad (n, 0);
	std::vector<const char *> faceStart (n, nullptr);   // premier mot de face dans le bloc
	cgmesh_internal::ParallelRanges (n, 1u, [&] (unsigned int b, unsigned int en)
	{
		for (unsigned int k = b; k < en; ++k)
		{
			size_t idx = first[k];
			for (const char *s = cuts[k]; s < cuts[k + 1]; )
			{
				while (s < cuts[k + 1] && recBlank (*s)) s++;
				if (s >= cuts[k + 1]) break;
				if (idx >= nVertexTokens) { faceStart[k] = s; break; }
				const char *t = s;
				while (s < cuts[k + 1] && !recBlank (*s)) s++;
				double value;
				if (!plyAsciiValue (t, s, vel.props[idx % np].type, value)) { bad[k] = 1; break; }
				store (idx / np, idx % np, value);
				idx++;
			}
		}
	});
	for (char b : bad)
		if (b) return PlyFast::Failed;

	if (fel)
	{
		const char *s = nullptr;
		for (const char *fs : faceStart)
			if (fs) { s = fs; break; }
		auto word = [&] (const char *&w, const char *&we) -> bool
		{
			while (s && s < e && recBlank (*s)) s++;
			if (!s || s >= e) return false;
			w = s;
			while (s < e && !recBlank (*s)) s++;
			we = s;
			return true;
		};
		for (long long f = 0; f < fel->count; f++)
			for (size_t k = 0; k < fel->props.size (); k++)
			{
				const PlyProperty &pr = fel->props[k];
				const char *w, *we;
				double value;
				if (!word (w, we) || !plyAsciiValue (w, we, pr.isList ? pr.countType : pr.type, value))
					return PlyFast::Failed;
				if (!pr.isList)
					continue;
				const long long cnt = (long long)value;
				if (cnt < 0) return PlyFast::Failed;
				if ((int)k == faceList && !addFaceCount (value)) return PlyFast::Failed;
				for (long long c = 0; c < cnt; c++)
				{
					if (!word (w, we) || !plyAsciiValue (w, we, pr.type, value))
						return PlyFast::Failed;
					if ((int)k == faceList && !addCorner (value)) return PlyFast::Failed;
				}
			}
	}
	return PlyFast::Done;
}

// Pose dans le maillage ce que la lecture (rapide ou RPly) a rempli.
void plyAssemble (Mesh &mesh, PlyReadContext &ctx)
{
	mesh.Init (0, 0);
	mesh.SetVertices (std::move (ctx.pos));
	mesh.SetVertexColors (std::move (ctx.col));
	mesh.SetVertexNormals (std::move (ctx.nor));

	// Faces : triangles seuls (cas courant) en bloc ; sinon face par face.
	// Une face sans liste dans le fichier garde l'arite 3 et les indices 0,
	// comme le faisait l'ancien Init (nv, nf).
	const size_t nf = (size_t)ctx.nFaces;
	bool allTriangles = (ctx.arity.size () == nf);
	for (unsigned int a : ctx.arity)
		if (a != 3) { allTriangles = false; break; }
	if (allTriangles)
	{
		mesh.SetTriangleFaces (std::move (ctx.corners));
	}
	else
	{
		mesh.SetTriangleFaces (std::vector<unsigned int> (3 * nf, 0u));
		size_t c = 0;
		for (size_t f = 0; f < ctx.arity.size (); f++)
		{
			auto face = mesh.FaceAt ((unsigned int)f);
			const unsigned int a = ctx.arity[f];
			if (a != 3)
				face->SetNVertices (a);
			for (unsigned int k = 0; k < a && c < ctx.corners.size (); k++, c++)
				face->SetVertex (k, ctx.corners[c]);
		}
	}
}

} // namespace

static int vertex_cb_coords(p_ply_argument argument) {
    long dim;
    void *ud;
    ply_get_argument_user_data(argument, &ud, &dim);
    PlyReadContext *ctx = (PlyReadContext*)ud;

    if (dim == 0)   // nouveau sommet
        ctx->vertexCursor++;
    if (ctx->vertexCursor < 0 || ctx->vertexCursor >= ctx->nVertices)
        return 0;
    ctx->pos[3 * (size_t)ctx->vertexCursor + dim] = (float)ply_get_argument_value(argument);
    return 1;
}

static int vertex_cb_normals(p_ply_argument argument) {
    long dim;
    void *ud;
    ply_get_argument_user_data(argument, &ud, &dim);
    PlyReadContext *ctx = (PlyReadContext*)ud;

    if (ctx->vertexCursor < 0 || ctx->vertexCursor >= ctx->nVertices)
        return 0;
    ctx->nor[3 * (size_t)ctx->vertexCursor + dim] = (float)ply_get_argument_value(argument);
    return 1;
}

static int vertex_cb_colors(p_ply_argument argument) {
    long dim;
    void *ud;
    ply_get_argument_user_data(argument, &ud, &dim);
    PlyReadContext *ctx = (PlyReadContext*)ud;

    if (ctx->vertexCursor < 0 || ctx->vertexCursor >= ctx->nVertices)
        return 0;
    ctx->col[3 * (size_t)ctx->vertexCursor + dim] = (float)(ply_get_argument_value(argument)/255.);
    return 1;
}

static int face_cb(p_ply_argument argument) {
    void *ud;
    ply_get_argument_user_data(argument, &ud, nullptr);
    PlyReadContext *ctx = (PlyReadContext*)ud;

    long length, value_index;
    ply_get_argument_property(argument, nullptr, &length, &value_index);
    const double value = ply_get_argument_value(argument);

    if (value_index == -1)   // nouvelle face : la valeur est son arite
    {
        if ((long)ctx->arity.size () >= ctx->nFaces || value < 0 || value > kPlyMaxFaceArity)
        {
            ctx->error = true;
            ctx->message = "arite de face invalide";
            return 0;
        }
        ctx->arity.push_back ((unsigned int)value);
        ctx->cornersExpected = (unsigned int)value;
    }
    else
    {
        if (ctx->cornersExpected == 0 || value < 0 || value >= (double)ctx->nVertices)
        {
            ctx->error = true;
            ctx->message = "indice de sommet hors bornes";
            return 0;
        }
        ctx->corners.push_back ((unsigned int)value);
        ctx->cornersExpected--;
    }
    return 1;
}

int MeshIO::import_ply (Mesh& mesh, const char *filename)
{
	// Chemin rapide pour la disposition courante (vertex puis face) ; RPly sinon.
	{
		PlyReadContext fast;
		bool hasColors = false;
		const PlyFast r = plyFastRead (filename, fast, hasColors);
		if (r == PlyFast::Failed)
		{
			fprintf (stderr, "import_ply: %s\n", fast.error ? fast.message.c_str () : "fichier PLY invalide ou tronque");
			return -1;
		}
		if (r == PlyFast::Done)
		{
			plyAssemble (mesh, fast);
			return 0;
		}
	}

	p_ply ply = ply_open(filename, nullptr, 0, nullptr);
	if (!ply)
	{
		printf ("unable to open %s\n", filename);
		return -1;
	}
	if (!ply_read_header(ply))
	{
		ply_close(ply);   // fuyait sur un en-tete illisible
		return -1;
	}

	PlyReadContext ctx;

	ctx.nVertices = ply_set_read_cb(ply, "vertex", "x", vertex_cb_coords, &ctx, 0);
	ply_set_read_cb(ply, "vertex", "y", vertex_cb_coords, &ctx, 1);
	ply_set_read_cb(ply, "vertex", "z", vertex_cb_coords, &ctx, 2);

	ply_set_read_cb(ply, "vertex", "nx", vertex_cb_normals, &ctx, 0);
	ply_set_read_cb(ply, "vertex", "ny", vertex_cb_normals, &ctx, 1);
	ply_set_read_cb(ply, "vertex", "nz", vertex_cb_normals, &ctx, 2);

	const long bColors = ply_set_read_cb(ply, "vertex", "red", vertex_cb_colors, &ctx, 0);
	ply_set_read_cb(ply, "vertex", "green", vertex_cb_colors, &ctx, 1);
	ply_set_read_cb(ply, "vertex", "blue", vertex_cb_colors, &ctx, 2);

	ctx.nFaces = ply_set_read_cb(ply, "face", "vertex_indices", face_cb, &ctx, 0);

	// Comptes de l'en-tete : negatifs ou demesures, ils dimensionnaient
	// directement les tableaux.
	if (ctx.nVertices < 0 || ctx.nFaces < 0 || ctx.nVertices > (1L << 30) || ctx.nFaces > (1L << 30))
	{
		ply_close(ply);
		return -1;
	}

	// Memes valeurs initiales que l'ancien Init (nv, nf) (+ InitVertexColors ()
	// si le fichier porte des couleurs) : normales nulles, couleurs 0,5 ou 0.
	const size_t nv = (size_t)ctx.nVertices;
	ctx.pos.assign (3 * nv, 0.0f);
	ctx.nor.assign (3 * nv, 0.0f);
	ctx.col.assign (3 * nv, bColors ? 0.0f : 0.5f);
	ctx.arity.reserve ((size_t)ctx.nFaces);
	ctx.corners.reserve (3 * (size_t)ctx.nFaces);

	const int ok = ply_read(ply);
	ply_close(ply);   // fuyait quand ply_read echouait
	if (!ok || ctx.error)
	{
		if (ctx.error)
			fprintf (stderr, "import_ply: %s\n", ctx.message.c_str ());
		return -1;
	}

	plyAssemble (mesh, ctx);
	return 0;
}

int MeshIO::export_ply (const Mesh& mesh, const char *filename)
{
    const char *value;
    p_ply oply = ply_create(filename, PLY_LITTLE_ENDIAN, nullptr, 0, nullptr);
    if (!oply)
	    return -1;

    ply_add_element(oply, "vertex", mesh.GetNVertices ());
    ply_add_property(oply, "x", PLY_FLOAT, PLY_FLOAT, PLY_FLOAT);
    ply_add_property(oply, "y", PLY_FLOAT, PLY_FLOAT, PLY_FLOAT);
    ply_add_property(oply, "z", PLY_FLOAT, PLY_FLOAT, PLY_FLOAT);
    if (!mesh.GetVertexNormals ().empty())
    {
	    ply_add_property(oply, "nx", PLY_FLOAT, PLY_FLOAT, PLY_FLOAT);
	    ply_add_property(oply, "ny", PLY_FLOAT, PLY_FLOAT, PLY_FLOAT);
	    ply_add_property(oply, "nz", PLY_FLOAT, PLY_FLOAT, PLY_FLOAT);
    }

    // write output header
    if (!ply_write_header(oply))
	    return -1;

    for (unsigned int i=0; i<mesh.GetNVertices (); i++)
    {
	    ply_write (oply, mesh.GetVertices ()[3*i]);
	    ply_write (oply, mesh.GetVertices ()[3*i+1]);
	    ply_write (oply, mesh.GetVertices ()[3*i+2]);
	    if (!mesh.GetVertexNormals ().empty())
	    {
		    ply_write (oply, mesh.GetVertexNormals ()[3*i]);
		    ply_write (oply, mesh.GetVertexNormals ()[3*i+1]);
		    ply_write (oply, mesh.GetVertexNormals ()[3*i+2]);
	    }
    }

    // clean
    if (!ply_close(oply))
	    return -1;
    return 0;
}


namespace
{
	// Indices 0, 1, 2, ... : un STL ne partage aucun sommet, la face i est le
	// triangle (3i, 3i+1, 3i+2).
	std::vector<unsigned int> stlTriangleIndices (size_t nTriangles)
	{
		std::vector<unsigned int> indices (3 * nTriangles);
		cgmesh_internal::ParallelRanges ((unsigned int)indices.size (), 1u << 20,
			[&indices] (unsigned int b, unsigned int e)
			{
				for (unsigned int k = b; k < e; ++k)
					indices[k] = k;
			});
		return indices;
	}

	inline bool stlBlank (char c)
	{
		return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
	}

	// Flottant suivant, blancs (sauts de ligne compris) sautes : ce que fait
	// fscanf("%f"). La lecture peut s'arreter au milieu d'un mot ("1.5abc"),
	// et la suivante repart de la.
	inline bool stlScanFloat (const char *&p, const char *e, float &out)
	{
		while (p < e && stlBlank (*p)) p++;
		const char *end;
		if (!cgmesh_internal::ParseFloat (p, e, out, end))
			return false;
		p = end;
		return true;
	}

	// Analyse d'une plage [p, e) : enregistrements "vertex x y z" ajoutes a
	// `verts`. Rend false si un enregistrement est illisible -- la lecture
	// s'arrete alors, comme l'ancienne boucle fscanf.
	bool stlParseAsciiRange (const char *p, const char *const e, std::vector<float> &verts)
	{
		for (;;)
		{
			while (p < e && stlBlank (*p)) p++;
			if (p >= e)
				return true;
			const char *t = p;
			while (p < e && !stlBlank (*p) && p - t < 255) p++;

			static const char kVertex[] = "vertex";
			bool isVertex = (p - t == 6);
			for (int i = 0; isVertex && i < 6; ++i)
				isVertex = (tolower ((unsigned char)t[i]) == kVertex[i]);
			if (isVertex)
			{
				float x, y, z;
				if (!stlScanFloat (p, e, x) || !stlScanFloat (p, e, y) || !stlScanFloat (p, e, z))
					return false;   // malformed record
				verts.push_back(x);
				verts.push_back(y);
				verts.push_back(z);
			}
		}
	}

	// Premier debut de mot `facet` (sans casse, suivi d'un blanc) a partir de
	// p, precede d'un blanc ; e s'il n'y en a pas. Couper le fichier LA ne
	// change rien a la lecture : le decoupage en mots repart d'un blanc, et un
	// enregistrement "vertex x y z" ne peut pas s'etendre sur un mot `facet`
	// (un flottant ne commence pas par 'f' ; s'il en manque, la lecture echoue
	// des deux cotes de la coupe).
	const char *stlNextFacet (const char *p, const char *const e)
	{
		for (; p + 6 < e; ++p)
		{
			if (!stlBlank (p[0]))
				continue;
			const char *q = p + 1;
			static const char kFacet[] = "facet";
			bool ok = true;
			for (int i = 0; ok && i < 5; ++i)
				ok = (tolower ((unsigned char)q[i]) == kFacet[i]);
			if (ok && stlBlank (q[5]))
				return q;
		}
		return e;
	}
}

// ASCII STL import. Scans for "vertex x y z" records (3 per facet) and builds
// one independent triangle per facet (no vertex sharing, like binary STL).
//
// Fichier lu d'un bloc et analyse en memoire, nombres par le chemin rapide de
// parse_number.h ; meme decoupage que l'ancienne lecture par fscanf : des mots
// d'au plus 255 caracteres (« %255s »), compares sans casse a "vertex", suivis
// de trois flottants. Un enregistrement illisible arrete la lecture, les
// facettes completes deja lues sont gardees.
int MeshIO::import_stl_ascii (Mesh& mesh, const char *filename)
{
	FILE* ptr = fopen(filename, "rb");
	if (ptr == nullptr)
		return 1;
	std::vector<char> buf;
	{
		const size_t chunk = (size_t)1 << 24;
		for (;;)
		{
			const size_t used = buf.size ();
			buf.resize (used + chunk);
			const size_t n = fread (buf.data () + used, 1, chunk, ptr);
			buf.resize (used + n);
			if (n < chunk)
				break;
		}
	}
	fclose(ptr);

	// EN PARALLELE, par blocs coupes avant un mot `facet` (cf. stlNextFacet).
	// Un bloc qui rencontre un enregistrement illisible arrete la lecture : ses
	// sommets lus avant l'erreur sont gardes, les blocs SUIVANTS sont ignores --
	// exactement ce que faisait la lecture sequentielle.
	const char *const begin = buf.data ();
	const char *const e = begin + buf.size ();
	const size_t nChunks = cgmesh_internal::ChunkCount (buf.size ());
	std::vector<const char *> cuts (1, begin);
	for (size_t k = 1; k < nChunks; ++k)
	{
		const char *c = stlNextFacet ((std::max) (cuts.back (), begin + buf.size () * k / nChunks), e);
		if (c > cuts.back () && c < e)
			cuts.push_back (c);
	}
	cuts.push_back (e);

	const size_t n = cuts.size () - 1;
	std::vector<std::vector<float>> parts (n);
	std::vector<char> complete (n, 1);
	cgmesh_internal::ParallelRanges ((unsigned int)n, 1u, [&] (unsigned int b, unsigned int en)
	{
		for (unsigned int k = b; k < en; ++k)
			complete[k] = stlParseAsciiRange (cuts[k], cuts[k + 1], parts[k]) ? 1 : 0;
	});

	std::vector<float> verts;   // xyz per vertex, 3 vertices per facet
	if (n == 1)
		verts = std::move (parts[0]);
	else
	{
		size_t total = 0;
		for (size_t k = 0; k < n; ++k) { total += parts[k].size (); if (!complete[k]) break; }
		verts.reserve (total);
		for (size_t k = 0; k < n; ++k)
		{
			verts.insert (verts.end (), parts[k].begin (), parts[k].end ());
			if (!complete[k]) break;   // malformed record — keep what was read before it
		}
	}

	// Only complete triangles (9 floats) are usable.
	const size_t nTriangles = verts.size() / 9;
	mesh.Init(0, 0);
	if (nTriangles == 0)
		return 0;

	verts.resize (9 * nTriangles);
	mesh.SetVertices (std::move (verts));
	mesh.SetTriangleFaces (stlTriangleIndices (nTriangles));
	mesh.ComputeNormals();
	return 0;
}

int MeshIO::import_stl (Mesh& mesh, const char *filename)
{
	if (!filename)
		return 1;

	FILE* ptr = fopen(filename, "rb");
	if (ptr == nullptr)
		return 1;

	// A binary STL is exactly 84 + 50*nTriangles bytes (80-byte header,
	// 4-byte count, then 50 bytes per facet). Read the header/count, then
	// validate against the real file size: if they disagree the file is ASCII
	// (or corrupt). Trusting the count blindly on an ASCII file would allocate a
	// garbage, often enormous, triangle array and crash.
	//
	// Taille lue sur 64 bits : ftell rend un `long`, 32 bits sous Windows, et
	// un STL binaire de plus de 2 Go (42 M triangles) y etait pris pour de
	// l'ASCII.
	std::error_code ec;
	const std::uintmax_t fileSize = std::filesystem::file_size (std::filesystem::path (filename), ec);

	char header[80];
	unsigned int nTriangles = 0;
	bool binaryHeaderOk =
		!ec && fileSize >= 84 &&
		fread(header, sizeof(char), 80, ptr) == 80 &&
		fread(&nTriangles, 4, 1, ptr) == 1;

	const std::uintmax_t expectedBinarySize = 84ull + 50ull * (std::uintmax_t)nTriangles;
	bool isBinary = binaryHeaderOk && expectedBinarySize == fileSize;

	if (!isBinary)
	{
		// Fall back to the ASCII parser (which re-opens the file).
		fclose(ptr);
		return import_stl_ascii(mesh, filename);
	}

	// Lecture par blocs de 2^20 facettes (50 Mo), chacun decode en parallele
	// directement dans le tableau des sommets : 12 flottants par facette --
	// normale (ignoree, recalculee) puis trois sommets -- et 2 octets
	// d'attribut. L'ancienne lecture faisait deux fread et six ecritures
	// unitaires par facette : 2,4 s pour 28 M facettes.
	std::vector<float> verts (9 * (size_t)nTriangles);
	const size_t blockTris = (size_t)1 << 20;
	std::vector<unsigned char> block (50 * std::min (blockTris, (size_t)nTriangles));
	size_t done = 0;
	bool truncated = false;
	while (done < nTriangles)
	{
		const size_t want = std::min (blockTris, (size_t)nTriangles - done);
		const size_t got  = fread (block.data (), 50, want, ptr);
		cgmesh_internal::ParallelRanges ((unsigned int)got, 1u << 16,
			[&block, &verts, done] (unsigned int b, unsigned int e)
			{
				for (unsigned int t = b; t < e; ++t)
					memcpy (&verts[9 * (done + t)], &block[50 * (size_t)t + 12], 9 * sizeof(float));
			});
		done += got;
		if (got < want)
		{
			truncated = true;
			break;
		}
	}
	fclose(ptr);

	mesh.Init(0, 0);
	mesh.SetVertices (std::move (verts));
	mesh.SetTriangleFaces (stlTriangleIndices (nTriangles));

	// Truncated file: bail out without computing normals.
	if (truncated)
		return 1;

	mesh.ComputeNormals();
	return 0;
}

//
// STL ASCII export. Format :
//   solid <name>
//     facet normal nx ny nz
//       outer loop
//         vertex x y z
//         vertex x y z
//         vertex x y z
//       endloop
//     endfacet
//     ...
//   endsolid <name>
//
// The solid name is derived from the filename stem.
//
int MeshIO::export_stl (const Mesh& mesh, const char *filename)
{
	if (!filename) return -1;

	// Nettoie un nom destine a etre ECRIT DANS UN FICHIER GENERE.
	//
	// Le nom vient du chemin de sortie, donc de l'utilisateur. Ecrit tel quel dans
	// un STL ASCII, un caractere de controle casse la STRUCTURE du fichier : un
	// saut de ligne dans `solid <nom>` cloture le solide et en ouvre un autre, ce
	// qui permet de fabriquer un STL a plusieurs solides depuis un simple nom de
	// fichier. Les sequences d'echappement (0x1B) posent le meme probleme des que
	// le fichier est relu dans un terminal.
	//
	// On ne remplace QUE les caracteres de controle (< 0x20 et 0x7F). Les accents
	// (donc les octets >= 0x80 d'un nom UTF-8) et les espaces sont conserves : les
	// ecraser regresserait les noms de fichiers francais parfaitement legitimes,
	// et ni l'un ni l'autre ne casse la structure.
	//
	// ⚠ Sous Windows, Win32 refuse deja les caracteres de controle dans un nom de
	// fichier : le defaut n'y est pas atteignable par ce chemin. Sous Linux, tout
	// octet sauf '/' et NUL est permis dans un nom -- il l'est.
	// Derive a solid name from the filename stem (strip directories and extension).
	std::string solidName(filename);
	size_t slash = solidName.find_last_of("/\\");
	if (slash != std::string::npos) solidName = solidName.substr(slash + 1);
	size_t dot = solidName.find_last_of('.');
	if (dot != std::string::npos) solidName = solidName.substr(0, dot);
	if (solidName.empty()) solidName = "mesh";
	solidName = io_guard::forLog (solidName);   // cf. la note ci-dessus

	PartFile part (filename, PartFile::Mode::text);
	FILE *fp = part.file ();
	if (!fp) return -1;

	fprintf(fp, "solid %s\n", solidName.c_str());

	for (unsigned int i = 0; i < mesh.GetNFaces (); ++i)
	{
		auto pFace = mesh.FaceAt (i);
		if (!pFace || pFace->GetNVertices() != 3) continue;

		int a = pFace->GetVertex(0);
		int b = pFace->GetVertex(1);
		int c = pFace->GetVertex(2);
		if (a < 0 || b < 0 || c < 0) continue;
		if ((unsigned)a >= mesh.GetNVertices () || (unsigned)b >= mesh.GetNVertices () || (unsigned)c >= mesh.GetNVertices ()) continue;

		float ax = mesh.GetVertices ()[3*a],   ay = mesh.GetVertices ()[3*a+1], az = mesh.GetVertices ()[3*a+2];
		float bx = mesh.GetVertices ()[3*b],   by = mesh.GetVertices ()[3*b+1], bz = mesh.GetVertices ()[3*b+2];
		float cx = mesh.GetVertices ()[3*c],   cy = mesh.GetVertices ()[3*c+1], cz = mesh.GetVertices ()[3*c+2];

		// Triangle normal = (b - a) x (c - a), normalized.
		float ux = bx - ax, uy = by - ay, uz = bz - az;
		float vx = cx - ax, vy = cy - ay, vz = cz - az;
		float nx = uy*vz - uz*vy;
		float ny = uz*vx - ux*vz;
		float nz = ux*vy - uy*vx;
		float len = sqrtf(nx*nx + ny*ny + nz*nz);
		if (len > 1e-12f) { nx /= len; ny /= len; nz /= len; }
		else { nx = 0.0f; ny = 0.0f; nz = 1.0f; }

		fprintf(fp, "facet normal %g %g %g\n", nx, ny, nz);
		fprintf(fp, "  outer loop\n");
		fprintf(fp, "    vertex %g %g %g\n", ax, ay, az);
		fprintf(fp, "    vertex %g %g %g\n", bx, by, bz);
		fprintf(fp, "    vertex %g %g %g\n", cx, cy, cz);
		fprintf(fp, "  endloop\n");
		fprintf(fp, "endfacet\n");
	}

	fprintf(fp, "endsolid %s\n", solidName.c_str());
	part.close ();
	part.checkTarget ();
	part.replace ();
	return part.why () ? -1 : 0;
}

//
// STL binary export. Format :
//   80-byte header (text padded with NULs)
//   uint32_t  triangle_count       (little-endian)
//   For each triangle (50 bytes) :
//     float    normal[3]
//     float    vertex[3][3]
//     uint16_t attributes           (set to 0)
//
// Symmetric with Mesh::import_stl which reads binary STL.
//
int MeshIO::export_stl_binary (const Mesh& mesh, const char *filename)
{
	if (!filename) return -1;

	PartFile part (filename);
	FILE *fp = part.file ();
	if (!fp) return -1;

	// 80-byte header. Use the filename stem, NUL-padded.
	char header[80] = {0};
	{
		std::string stem(filename);
		size_t slash = stem.find_last_of("/\\");
		if (slash != std::string::npos) stem = stem.substr(slash + 1);
		size_t dot = stem.find_last_of('.');
		if (dot != std::string::npos) stem = stem.substr(0, dot);
		if (stem.empty()) stem = "mesh";
		// Binary fixed-width copy: clamp and memcpy. Remaining bytes stay
		// NUL from the zero-init above. The STL header is binary, so the
		// missing trailing NUL that static analyzers flag on strncpy is a
		// non-issue here — but memcpy makes the intent explicit.
		const size_t n = stem.size() < sizeof(header) ? stem.size() : sizeof(header);
		std::memcpy(header, stem.data(), n);
	}
	fwrite(header, 1, 80, fp);

	// Count valid triangles first (skip non-triangle faces / out-of-range indices).
	uint32_t nTri = 0;
	for (unsigned int i = 0; i < mesh.GetNFaces (); ++i)
	{
		auto pFace = mesh.FaceAt (i);
		if (!pFace || pFace->GetNVertices() != 3) continue;
		int a = pFace->GetVertex(0), b = pFace->GetVertex(1), c = pFace->GetVertex(2);
		if (a < 0 || b < 0 || c < 0) continue;
		if ((unsigned)a >= mesh.GetNVertices () || (unsigned)b >= mesh.GetNVertices () || (unsigned)c >= mesh.GetNVertices ()) continue;
		++nTri;
	}
	fwrite(&nTri, sizeof(uint32_t), 1, fp);

	// Write each triangle.
	for (unsigned int i = 0; i < mesh.GetNFaces (); ++i)
	{
		auto pFace = mesh.FaceAt (i);
		if (!pFace || pFace->GetNVertices() != 3) continue;
		int a = pFace->GetVertex(0), b = pFace->GetVertex(1), c = pFace->GetVertex(2);
		if (a < 0 || b < 0 || c < 0) continue;
		if ((unsigned)a >= mesh.GetNVertices () || (unsigned)b >= mesh.GetNVertices () || (unsigned)c >= mesh.GetNVertices ()) continue;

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

		float n[3] = { nx, ny, nz };
		float v[9] = { ax, ay, az, bx, by, bz, cx, cy, cz };
		uint16_t attr = 0;
		fwrite(n,    sizeof(float), 3, fp);
		fwrite(v,    sizeof(float), 9, fp);
		fwrite(&attr, sizeof(uint16_t), 1, fp);
	}

	part.close ();
	part.checkTarget ();
	part.replace ();
	return part.why () ? -1 : 0;
}


int MeshIO::export_3ds (Mesh& mesh, const char *filename)
{
	t3DSModel *p = Allocate3DSModel();
	Write3DSFile(p, filename, nullptr);
	Free3DSModel(p);
	return 0;
}

// ---------------------------------------------------------------------------
// Thin public delegators kept on Mesh: forward to the MeshIO statics above so
// the ~30+ existing callers of mesh.load()/save()/export_stl_binary() keep
// working unchanged.
// ---------------------------------------------------------------------------
int Mesh::load (const char *filename)              { return MeshIO::load (*this, filename); }
int Mesh::save (const char *filename) const              { return MeshIO::save (*this, filename); }
int Mesh::export_stl_binary (const char *filename) const { return MeshIO::export_stl_binary (*this, filename); }
