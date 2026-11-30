#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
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

	return -1;
}

// OBJ (+ MTL) : deplace dans mesh_io_obj.cpp, pour pouvoir etre compile sans
// mesh_io_3ds.h ni mesh_io_rply.h -- cf. la cible WebAssembly de maker.

#define BUFFER_SIZE 4096

//
// ASC
//

int MeshIO::import_asc (Mesh& mesh, const char *filename)
{
	if (filename == nullptr)
		return -1;

	FILE *file = fopen (filename, "r");
	if (file == nullptr)
	{
		printf ("[3DViewer] Unable to open %s", filename);
		return -1;
	}
	
	float vx, vy, vz, nx, ny, nz;
	int r, g, b;
	unsigned int nPoints=0;
	while (!feof (file))
	{
		fscanf (file, "%f %f %f %d %d %d %f %f %f\n", &vx, &vy, &vz, &r, &g, &b, &nx, &ny, &nz);
		nPoints++;
	}
	//nPoints--;
	rewind (file);
	mesh.Init (nPoints, 0);
	mesh.InitVertexColors ();
	unsigned int i=0;
	while (!feof (file))
	{
		fscanf (file, "%f %f %f %d %d %d %f %f %f\n", &vx, &vy, &vz, &r, &g, &b, &nx, &ny, &nz);
		mesh.SetVertexComponent (i, 0, vx);
		mesh.SetVertexComponent (i, 1, vy);
		mesh.SetVertexComponent (i, 2, vz);
		mesh.SetVertexColor (i, r/255., g/255., b/255.);
		mesh.SetVertexNormal (i, nx, ny, nz);
		i++;
	}
	fclose (file);
//	triangulate_regular_heightfield (640, 480);
	return 0;
}

int MeshIO::export_asc (const Mesh& mesh, const char *filename)
{
	FILE *ptr = fopen (filename, "w");
	printf ("ASC : %d\n", mesh.GetNVertices ());
	unsigned char r=0, g=0, b=0;
	if (!mesh.GetVertexColors ().empty())
	{
		for (unsigned int i=0; i<mesh.GetNVertices (); i++)
		{
			r = (unsigned char)(255.*mesh.GetVertexColors ()[3*i+0]);
			g = (unsigned char)(255.*mesh.GetVertexColors ()[3*i+1]);
			b = (unsigned char)(255.*mesh.GetVertexColors ()[3*i+2]);
			fprintf (ptr, "%f %f %f %d %d %d %f %f %f\n",
				 mesh.GetVertices ()[3*i+0], mesh.GetVertices ()[3*i+1], mesh.GetVertices ()[3*i+2],
				 r, g, b,
				 mesh.GetVertexNormals ()[3*i+0], mesh.GetVertexNormals ()[3*i+1], mesh.GetVertexNormals ()[3*i+2]
				);
		}
	}
	else
	{
		for (unsigned int i=0; i<mesh.GetNVertices (); i++)
		{
			fprintf (ptr, "%f %f %f %d %d %d %f %f %f\n",
				 mesh.GetVertices ()[3*i+0], mesh.GetVertices ()[3*i+1], mesh.GetVertices ()[3*i+2],
				 r, g, b,
				 mesh.GetVertexNormals ()[3*i+0], mesh.GetVertexNormals ()[3*i+1], mesh.GetVertexNormals ()[3*i+2]
				);
		}
	}

	fclose (ptr);

	return 0;
}

//
// PSET
//
int MeshIO::import_pset (Mesh& mesh, const char *filename)
{
	if (filename == nullptr)
		return -1;

	FILE *file = fopen (filename, "r");
	if (file == nullptr)
	{
		printf ("[3DViewer] Unable to open %s", filename);
		return -1;
	}
	
	float vx, vy, vz, nx, ny, nz;
	unsigned int nPoints=0;
	while (!feof (file))
	{
		fscanf (file, "%f %f %f %f %f %f\n", &vx, &vy, &vz, &nx, &ny, &nz);
		nPoints++;
	}
//	nPoints--;
	rewind (file);
	printf ("%d points\n", nPoints);
	mesh.Init (nPoints, 0);
	unsigned int i=0;
	while (!feof (file))
	{
		// fscanf est variadique : lui passer l'adresse d'un element de la vue
		// const compilerait sans diagnostic et ecrirait a travers un
		// `const float*`. On lit dans des locales, puis on ecrit par accesseur.
		float px, py, pz;
		fscanf (file, "%f %f %f %f %f %f\n", &px, &py, &pz, &nx, &ny, &nz);
		mesh.SetVertex (i, px, py, pz);
		mesh.SetVertexNormal (i, nx, ny, nz);
		i++;
	}
	fclose (file);

	return 0;
}

int MeshIO::export_pset (const Mesh& mesh, const char *filename)
{
	FILE *ptr = fopen (filename, "w");
	
	for (unsigned int i=0; i<mesh.GetNVertices (); i++)
	{
		fprintf (ptr, "%f %f %f %f %f %f\n",
			 mesh.GetVertices ()[3*i+0], mesh.GetVertices ()[3*i+1], mesh.GetVertices ()[3*i+2],
			 mesh.GetVertexNormals ()[3*i+0], mesh.GetVertexNormals ()[3*i+1], mesh.GetVertexNormals ()[3*i+2]
			 );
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
// static function used by void MeshIO::import_pgm(mesh, char *filename)
static void
_pgm_skip_spaces(FILE *file)
{
  char c;
  
  while(1)
  {
    c = getc(file);
  
    if (isspace(c))
      continue;

    if (c == '#')
    {
      char buf[256];

      fgets(buf, 256, file);
      continue;
    }

    ungetc(c, file);

    break;
  }
}

/**
* Reads a mesh from a 'pgm' file. It creates a 3D surface as a height field.
*/
int MeshIO::import_pgm (Mesh& mesh, const char *filename)
{
  int width, height, levels;
  //int level_walk;
  unsigned char *data = nullptr;
  char id[2];
  FILE *ptr;
  int i,j;
  
  ptr = fopen (filename,"rb");
  if (!ptr)
    {
      printf ("couldn't open \"%s\"\n", filename);
      return -1;
    }

  /* Get header information */
  if (fscanf (ptr, "%c %c", &id[0], &id[1]) != 2)
    {
      printf ("Failed to read header from \"%s\"\n", filename);
      fclose (ptr);
      return -1;
    }
  if (id[0] != 'P' || (id[1] != '2' && id[1] != '5'))
    {
      printf ("\"%s\" is not a valid PGM file\n", filename);
      fclose (ptr);
      return -1;
    }

  _pgm_skip_spaces (ptr);
  if (fscanf (ptr, "%d %d", &width, &height) != 2 || width <= 0 || height <= 0)
    {
      printf ("invalid PGM dimensions in \"%s\"\n", filename);
      fclose (ptr);
      return -1;
    }
  _pgm_skip_spaces (ptr);
  fscanf (ptr, "%d", &levels);
  _pgm_skip_spaces (ptr);

  /* Create the data */
  data = (unsigned char*)malloc((size_t)width*height*sizeof(unsigned char));
  if (data == nullptr)
    {
      fclose (ptr);
      return -1;
    }

  /* Get the data */
  if (id[1]=='2') /* ascii mode */
  {
    for (j=0; j<height; j++)
      for (i=0; i<width; i++)
	  {
		fscanf (ptr, "%c", &data[j*width+i]);
	  }
  }
  if (id[1]=='5') /* raw mode */
  {
	fread (data, sizeof(unsigned char), height*width, ptr);
  }

  fclose (ptr);

  // equalization
  int min = 255;
  int max = 0;
  for (i=0; i<width*height; i++)
    {
      if (data[i] > max) max = data[i];
      if (data[i] < min) min = data[i];
    }    
  if (max > min)
    for (i=0; i<width*height; i++)
      data[i] = 255*(data[i]-min)/(max-min);

  // translation to center
  float x_trans = (1)? -width/2.0 : 0;
  float y_trans = (1)? -height/2.0 : 0;

  // alloc memory
  const unsigned int nv = (unsigned int)(width*height);
  const unsigned int nf = (unsigned int)(2*(width-1)*(height-1));
  mesh.Init (nv, nf);

  // fill the structure
  for (j=0; j<height; j++)
    for (i=0; i<width; i++)
	{
	  mesh.SetVertexComponent ((j*width+i), 0, (float)i+x_trans);
	  mesh.SetVertexComponent ((j*width+i), 1, (float)(height-1-j)+y_trans);
	  mesh.SetVertexComponent ((j*width+i), 2, (float)(255-data[j*width+i]/3.0)-150.0);
	}

  for (j=0; j<height-1; j++)
    for (i=0; i<width-1; i++)
	{
		auto f1 = mesh.FaceAt (2*(j*(width-1)+i));     // reuse faces allocated by mesh.Init (no leak)
		f1->SetVertex (0, j*width+i);
		f1->SetVertex (1, (j+1)*width+i);
		f1->SetVertex (2, j*width+i+1);
		auto f2 = mesh.FaceAt (2*(j*(width-1)+i)+1);
		f2->SetVertex (0, (j+1)*width+i+1);
		f2->SetVertex (1, j*width+i+1);
		f2->SetVertex (2, (j+1)*width+i);
	}

	free (data);
	return 0;
}

//
// PTS
//
int MeshIO::import_pts (Mesh& mesh, const char *filename)
{
	int i;
  FILE *ptr = fopen (filename, "r");
  if (!ptr)
    {
      printf ("unable to open %s\n", filename);
      return -1;
    }

  char *buffer = (char*)malloc(512*sizeof(char));
  if (buffer == nullptr)
  {
	  fclose(ptr);
	  return -1;
  }
  //
  unsigned int nPoints = 0;
  while (1)
  {
    fgets (buffer, 512, ptr);
    if (feof(ptr)) break;
    nPoints++;
  }
  mesh.Init (nPoints, 0);
  mesh.InitVertexColors ();

  rewind (ptr);
  unsigned int vertex_walk=0;
  unsigned int r=0, g=0, b=0;
  while (1)
  {
    fgets (buffer, 512, ptr);
    if (feof(ptr)) break;

	// sscanf est variadique : pas d'adresse sur la vue const.
	float px, py, pz;
	sscanf (buffer, "%f %f %f %d %d %d", &px, &py, &pz, &r, &g, &b);
	mesh.SetVertex (vertex_walk, px, py, pz);
	mesh.SetVertexColor (vertex_walk, (float)r/255.0, (float)g/255.0, (float)b/255.0);

	vertex_walk++;
  }
  fclose (ptr);

  free (buffer);

  return 0;
}

int MeshIO::export_pts (const Mesh& mesh, const char *filename)
{
  FILE *ptr = fopen (filename, "w");
  if (!ptr)
	{
	  printf ("unable to open %s\n", filename);
	  return false;
	}

  if (!mesh.GetVertices ().empty() && !mesh.GetVertexColors ().empty())
  {
	  for (int i=0; i<mesh.GetNVertices (); i++)
	  {
		  fprintf (ptr, "%f %f %f %d %d %d\n",
			  mesh.GetVertices ()[3*i], mesh.GetVertices ()[3*i+1], mesh.GetVertices ()[3*i+2],
			  (int)(mesh.GetVertexColors ()[3*i]*255.0), (int)(mesh.GetVertexColors ()[3*i+1]*255.0), (int)(mesh.GetVertexColors ()[3*i+2]*255.0));
	  }
  }
  else
  {
	  fclose(ptr);
	  return false;
  }

  fclose (ptr);

  return true;
}

//
// PLY
//
#include "mesh_io_rply.h"

// Contexte de lecture PLY. RPly appelle les rappels UNE COMPOSANTE A LA FOIS, et
// il faut donc suivre le sommet (resp. la face) en cours de remplissage. Ce
// curseur vit ici, et non dans le maillage : `Mesh::GetNVertices()` est un
// NOMBRE de sommets, pas une position d'ecriture.
//
// La convention de RPly qu'on exploite : pour un sommet, `dim == 0` marque la
// premiere composante ; pour une face, `value_index == -1` annonce son arite.
namespace {

struct PlyReadContext
{
    Mesh         *mesh          = nullptr;
    unsigned int  vertexCursor  = 0;   // sommet en cours de remplissage
    unsigned int  nVerticesRead = 0;   // sommets commences
    unsigned int  faceCursor    = 0;
    unsigned int  nFacesRead    = 0;
};

} // namespace

static int vertex_cb_coords(p_ply_argument argument) {
    long dim;
    void *ud;
    ply_get_argument_user_data(argument, &ud, &dim);
    PlyReadContext *ctx = (PlyReadContext*)ud;

    if (dim == 0)   // nouveau sommet
        ctx->vertexCursor = ctx->nVerticesRead++;

    ctx->mesh->SetVertexComponent (ctx->vertexCursor, (unsigned int)dim,
                                  (float)ply_get_argument_value(argument));
    return 1;
}

static int vertex_cb_normals(p_ply_argument argument) {
    long dim;
    void *ud;
    ply_get_argument_user_data(argument, &ud, &dim);
    PlyReadContext *ctx = (PlyReadContext*)ud;

    ctx->mesh->SetVertexNormalComponent (ctx->vertexCursor, (unsigned int)dim,
                                         (float)ply_get_argument_value(argument));
    return 1;
}

static int vertex_cb_colors(p_ply_argument argument) {
    long dim;
    void *ud;
    ply_get_argument_user_data(argument, &ud, &dim);
    PlyReadContext *ctx = (PlyReadContext*)ud;

    ctx->mesh->SetVertexColorComponent (ctx->vertexCursor, (unsigned int)dim,
                                        (float)(ply_get_argument_value(argument)/255.));
    return 1;
}

static int face_cb(p_ply_argument argument) {
    void *ud;
    ply_get_argument_user_data(argument, &ud, nullptr);
    PlyReadContext *ctx = (PlyReadContext*)ud;

    long length, value_index;
    ply_get_argument_property(argument, nullptr, &length, &value_index);

    if (value_index == -1)   // nouvelle face : la valeur est son arite
    {
        ctx->faceCursor = ctx->nFacesRead++;
        // L'emplacement est deja dimensionne : ne rien allouer ici.
        if (auto f = ctx->mesh->FaceAt (ctx->faceCursor))
            f->SetNVertices ((unsigned int)ply_get_argument_value(argument));
    }
    else
    {
        if (auto f = ctx->mesh->FaceAt (ctx->faceCursor))
            f->SetVertex ((unsigned int)value_index,
                          (unsigned int)ply_get_argument_value(argument));
    }
    return 1;
}

int MeshIO::import_ply (Mesh& mesh, const char *filename)
{
	int i;
	long nvertices, ntriangles;
	p_ply ply = ply_open(filename, nullptr, 0, nullptr);
	if (!ply)
	{
		printf ("unable to open %s\n", filename);
		return -1;
	}
	if (!ply_read_header(ply))
		return -1;
	
	PlyReadContext ctx;
	ctx.mesh = &mesh;

	nvertices = ply_set_read_cb(ply, "vertex", "x", vertex_cb_coords, &ctx, 0);
	ply_set_read_cb(ply, "vertex", "y", vertex_cb_coords, &ctx, 1);
	ply_set_read_cb(ply, "vertex", "z", vertex_cb_coords, &ctx, 2);

	int bNormals = ply_set_read_cb(ply, "vertex", "nx", vertex_cb_normals, &ctx, 0);
	ply_set_read_cb(ply, "vertex", "ny", vertex_cb_normals, &ctx, 1);
	ply_set_read_cb(ply, "vertex", "nz", vertex_cb_normals, &ctx, 2);

	int bColors = ply_set_read_cb(ply, "vertex", "red", vertex_cb_colors, &ctx, 0);
	ply_set_read_cb(ply, "vertex", "green", vertex_cb_colors, &ctx, 1);
	ply_set_read_cb(ply, "vertex", "blue", vertex_cb_colors, &ctx, 2);

	ntriangles = ply_set_read_cb(ply, "face", "vertex_indices", face_cb, &ctx, 0);

	// Init pose les comptes ET alloue. Ils restent justes de bout en bout : les
	// rappels ecrivent a travers les accesseurs, en suivant leur propre curseur.
	mesh.Init (nvertices, ntriangles);
	if (bColors)
		mesh.InitVertexColors ();

	if (!ply_read(ply))
		return -1;

	ply_close(ply);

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
	size_t nChunks = 1;
#ifndef __EMSCRIPTEN__
	nChunks = (std::max) ((size_t)1, (std::min) ((size_t)std::thread::hardware_concurrency (),
	                                            buf.size () / ((size_t)4 << 20)));
#endif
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

	FILE *fp = fopen(filename, "w");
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
	fclose(fp);
	return 0;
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

	FILE *fp = fopen(filename, "wb");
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

	fclose(fp);
	return 0;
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
