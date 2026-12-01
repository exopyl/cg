#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <charconv>
#include <string>
#include <system_error>
#include <vector>

#include "bundle.h"
#include "parse_number.h"

//
// Apply the rotation stored in a (row-major) camera matrix to a vec3.
// The camera matrices are pure rotations (translation column = 0, bottom row =
// identity), so this reproduces the former mat4_transform semantics, which
// dropped the translation and divided by a w that was always 1. Reading the
// three inputs into the Vector4f before writing makes it safe for in == out.
//
static void apply_rotation (const CameraMatrix &m, const Vector3f &in, Vector3f &out)
{
	Vector4f r = m * Vector4f (in.x, in.y, in.z, 1.f);
	out.Set (r.x, r.y, r.z);
}

// ---------------------------------------------------------------------------
//  Lecture des fichiers Bundler (debt_cgmesh.md B#3)
// ---------------------------------------------------------------------------
//
// Les anciens lecteurs ignoraient tous les retours de fscanf : un compte de
// cameras non lu restait INDETERMINE avant `new BundleCamera*[n]`, un indice de
// camera hors bornes lisait cmap[] au hasard, et Load2 faisait
// sscanf (buffer, "%s", buffer) (meme tampon en lecture et en ecriture) puis
// recopiait jusqu'a 4096 octets dans un malloc (256). Ce chemin est celui de
// reconstruction-cli (recon_pose_bundle.cpp).
//
// Le fichier est desormais lu d'un bloc et chaque nombre est verifie ; tout
// manque ou toute valeur aberrante rend -1. La structure lue est celle de
// l'ancien code : une ligne d'en-tete, puis des nombres separes par des blancs,
// et pour chaque point une ligne de visibilite.
namespace
{
	struct BundleText
	{
		std::vector<char> buf;
		const char *p = nullptr;
		const char *e = nullptr;

		bool open (const char *filename)
		{
			FILE *f = fopen (filename, "rb");
			if (!f)
				return false;
			char chunk[1 << 16];
			size_t n;
			while ((n = fread (chunk, 1, sizeof (chunk), f)) > 0)
				buf.insert (buf.end (), chunk, chunk + n);
			fclose (f);
			p = buf.data ();
			e = p + buf.size ();
			return true;
		}

		static bool blank (char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; }

		void skipBlanks () { while (p < e && blank (*p)) p++; }

		// Fin de la ligne courante, saut de ligne compris (ce que lisait fgets).
		std::string restOfLine ()
		{
			const char *b = p;
			while (p < e && *p != '\n') p++;
			std::string line (b, p);
			if (p < e) p++;
			return line;
		}

		bool word (const char *&w, const char *&we)
		{
			skipBlanks ();
			if (p >= e) return false;
			w = p;
			while (p < e && !blank (*p)) p++;
			we = p;
			return true;
		}

		bool readFloat (float &v)
		{
			const char *w, *we, *stop = nullptr;
			return word (w, we) && cgmesh_internal::ParseFloat (w, we, v, stop) && stop == we;
		}

		bool readInt (int &v)
		{
			const char *w, *we;
			if (!word (w, we)) return false;
			if (*w == '+') w++;
			const std::from_chars_result r = std::from_chars (w, we, v);
			return r.ec == std::errc () && r.ptr == we;
		}

		// Comptes de l'en-tete, plafonnes par la taille du fichier : une camera
		// tient au moins 15 nombres (30 octets), un point au moins 7 (14 octets).
		bool readCounts (int &nCameras, int &nPoints)
		{
			restOfLine ();   // « # Bundle file v0.3 »
			if (!readInt (nCameras) || !readInt (nPoints) || nCameras < 0 || nPoints < 0)
				return false;
			const unsigned long long need = 30ull * (unsigned long long)nCameras + 14ull * (unsigned long long)nPoints;
			return need <= (unsigned long long)buf.size ();
		}

		bool readCamera (BundleCamera &cam)
		{
			if (!readFloat (cam.f_pxl) || !readFloat (cam.k1) || !readFloat (cam.k2))
				return false;
			for (int r = 0; r < 3; r++)
				for (int c = 0; c < 3; c++)
					if (!readFloat (cam.R.at (r, c)))
						return false;
			return readFloat (cam.T[0]) && readFloat (cam.T[1]) && readFloat (cam.T[2]);
		}
	};

	// Mots d'une ligne, separes par des blancs.
	std::vector<std::string> splitWords (const std::string &line)
	{
		std::vector<std::string> words;
		size_t i = 0;
		while (i < line.size ())
		{
			while (i < line.size () && BundleText::blank (line[i])) i++;
			const size_t b = i;
			while (i < line.size () && !BundleText::blank (line[i])) i++;
			if (i > b) words.push_back (line.substr (b, i - b));
		}
		return words;
	}

	bool parseIntWord (const std::string &w, int &v)
	{
		const char *b = w.data (), *e = b + w.size ();
		if (b < e && *b == '+') b++;
		const std::from_chars_result r = std::from_chars (b, e, v);
		return r.ec == std::errc () && r.ptr == e;
	}
}

Bundle::Bundle ()
{
	mesh = nullptr;
	cameras_n = 0;
	cameras = nullptr;
	n_points = 0;
	pt_visible_from_cameras = nullptr;
	n_pt_visible_from_cameras = nullptr;
}

Bundle::~Bundle ()
{
	for (unsigned int i=0; i<cameras_n; i++)
		delete cameras[i];
	delete [] cameras;
	if (pt_visible_from_cameras)
		for (unsigned int i=0; i<n_points; i++)
			free (pt_visible_from_cameras[i]);
	free (pt_visible_from_cameras);
	free (n_pt_visible_from_cameras);
	// `mesh` appartient a l'appelant (recon_pose_bundle.cpp le reprend).
}

int Bundle::Load (char *filename)
{
	if (!filename)
		return -1;

	printf ("bundle out file : %s\n", filename);
	BundleText in;
	if (!in.open (filename))
	{
		printf ("unable to open %s", filename);
		return -1;
	}

	int nCameras = 0, nPoints = 0;
	if (!in.readCounts (nCameras, nPoints))
		return -1;
	printf ("nCameras : %d\n", nCameras);
	printf ("nPoints : %d\n", nPoints);

	// cameras : tableau a zero, cameras_n suit les cameras lues (le destructeur
	// ne libere que celles-la, meme si la lecture echoue en route).
	cameras = new BundleCamera*[nCameras] ();
	cameras_n = 0;
	for (int i=0; i<nCameras; i++)
	{
		BundleCamera *cam = new BundleCamera();
		if (!in.readCamera (*cam))
		{
			delete cam;
			return -1;
		}
		cam->f_mm = 5.4*cam->f_pxl/640.;
		cam->R.SetInverse ();
		cameras[cameras_n++] = cam;
	}

	// points : position, couleur, puis une ligne de visibilite ignoree.
	std::vector<float> pos (3 * (size_t)nPoints);
	std::vector<int> rgb (3 * (size_t)nPoints);
	for (int i=0; i<nPoints; i++)
	{
		if (!in.readFloat (pos[3*i]) || !in.readFloat (pos[3*i+1]) || !in.readFloat (pos[3*i+2]) ||
		    !in.readInt (rgb[3*i]) || !in.readInt (rgb[3*i+1]) || !in.readInt (rgb[3*i+2]))
			return -1;
		in.skipBlanks ();   // le « \n » de fscanf
		in.restOfLine ();   // le fgets
	}

	mesh = new Mesh (nPoints, 0);
	mesh->InitVertexColors ();
	for (int i=0; i<nPoints; i++)
	{
		mesh->SetVertex (i, pos[3*i], pos[3*i+1], pos[3*i+2]);
		mesh->SetVertexColor (i, (float)rgb[3*i]/255., (float)rgb[3*i+1]/255., (float)rgb[3*i+2]/255.);
	}
	return 0;
}

int Bundle::Load2 (char *bundlefilename, char *imageslistfilename, char *rootpath)
{
	if (!bundlefilename || !imageslistfilename)
		return -1;

	BundleText in, list;
	if (!in.open (bundlefilename) || !list.open (imageslistfilename))
		return -1;

	int nCameras = 0, nPoints = 0;
	if (!in.readCounts (nCameras, nPoints))
		return -1;

	cameras = new BundleCamera*[nCameras] ();
	cameras_n = 0;

	// cameras
	std::vector<int> cmap ((size_t)nCameras, -1);
	for (int i=0; i<nCameras; i++)
	{
		// Nom de l'image : premier mot de la ligne i de la liste. Avec un
		// repertoire racine, le premier caractere du mot est remplace par '/'
		// (comportement d'origine : les listes Bundler commencent par « ./ »).
		const std::vector<std::string> words = splitWords (list.restOfLine ());
		std::string name = words.empty () ? std::string () : words[0];
		if (rootpath)
			name = std::string (rootpath) + "/" + (name.empty () ? std::string () : name.substr (1));

		BundleCamera *camera = new BundleCamera ();
		camera->filename = (char*)malloc (name.size () + 1);
		memcpy (camera->filename, name.c_str (), name.size () + 1);

		if (!in.readCamera (*camera))
		{
			delete camera;
			return -1;
		}

		// focal length (mm) = CCD width (mm) * focal length (pxl) / image width (pxl)
		camera->f_mm = camera->CCDWidth_mm*camera->f_pxl/camera->w;

		// update Rinv & d with R
		camera->R.GetInverse (camera->Rinv);
		camera->d.Set (0., 0., -1.);
		apply_rotation (camera->Rinv, camera->d, camera->d);

		// update pos with T
		camera->pos = (camera->T) * (-1.);
		apply_rotation (camera->Rinv, camera->pos, camera->pos);

		if (camera->T[0] == 0. && camera->T[1] == 0. && camera->T[2] == 0.)
		{
			printf ("Skip invalid camera\n");
			delete camera;
		}
		else
		{
			cmap[i] = (int)cameras_n;
			cameras[cameras_n++] = camera;
		}
	}

	// points : position, couleur, ligne de visibilite
	//   <n> puis n fois <camera> <cle> <x> <y>
	n_points = (unsigned int)nPoints;
	pt_visible_from_cameras = (unsigned int**) calloc ((size_t)nPoints, sizeof(unsigned int*));
	n_pt_visible_from_cameras = (unsigned int*) calloc ((size_t)nPoints, sizeof(unsigned int));
	for (int i=0; i<nPoints; i++)
	{
		float x, y, z;
		int r, g, b;
		if (!in.readFloat (x) || !in.readFloat (y) || !in.readFloat (z) ||
		    !in.readInt (r) || !in.readInt (g) || !in.readInt (b))
			return -1;
		in.skipBlanks ();
		const std::vector<std::string> words = splitWords (in.restOfLine ());

		int count = 0;
		if (words.empty () || !parseIntWord (words[0], count) || count < 0 ||
		    (size_t)count > (words.size () - 1) / 4)
			return -1;
		n_pt_visible_from_cameras[i] = (unsigned int)count;
		pt_visible_from_cameras[i] = (unsigned int*)malloc ((size_t)count * sizeof(unsigned int) + 1);
		for (int j=0; j<count; j++)
		{
			int camera = 0;
			if (!parseIntWord (words[1 + 4*j], camera) || camera < 0 || camera >= nCameras)
				return -1;
			// Camera ecartee (T nul) : -1, range tel quel comme avant.
			pt_visible_from_cameras[i][j] = (unsigned int)cmap[camera];
		}
	}

	return 0;
}

int Bundle::DeleteRedundantCameras (void)
{
	return 0;
#if 0
	bundle_t *res = bundle_new ();
	if (!res)
		return res;

	res->n_cameras = 0;
	res->cameras = (camera_t**)malloc(bundle->n_cameras*sizeof(camera_t*));
/*
	res->n_points = bundle->n_points;
	res->pt_visible_from_cameras = (unsigned int**)malloc(res->n_points*sizeof(unsigned int));
	res->n_pt_visible_from_cameras = (unsigned int*)malloc(res->n_points*sizeof(unsigned int));
	memcpy (res->n_pt_visible_from_cameras, bundle->n_pt_visible_from_cameras, res->n_points*sizeof(unsigned int));
*/

	// evaluate the bbox of the cameras
	bbox_t bbox;
	bbox_init (&bbox, bundle->cameras[0]->pos, bundle->cameras[0]->pos);
	for (unsigned int i=1; i<bundle->n_cameras; i++)
		bbox_update (&bbox, bundle->cameras[i]->pos);
	float threshold = fvec3_distance_between_points (bbox.minp, bbox.maxp) / 1000.0;

	int nEffectiveCameras = 0;
	int *cmap = (int*)malloc(bundle->n_cameras*sizeof(int));
	for (unsigned int i=0; i<bundle->n_cameras; i++)
	{
		int bRedundant = 0;
		for (unsigned int j=0; j<res->n_cameras; j++)
		{
			float d = fvec3_distance_between_points (bundle->cameras[i]->pos, res->cameras[j]->pos);
			float dot = f(bundle->cameras[i]->d).DotProduct (res->cameras[j]->d);
			if (d < threshold && dot > 0.9)
			{
				bRedundant = 1;
				break;
			}
		}
		if (bRedundant)
			cmap[i] = -1;
		else
		{
			res->cameras[nEffectiveCameras] = camera_copy (bundle->cameras[i]);
			cmap[i] = nEffectiveCameras;
			nEffectiveCameras++;
			res->n_cameras = nEffectiveCameras;
		}
	}

/*
	// copy the points
	for (int i=0; i<bundle->n_points; i++)
	{
		res->n_pt_visible_from_cameras[i] = (unsigned int*)malloc(res->n_pt_visible_from_cameras[i]*sizeof(unsigned int));
		res->pt_visible_from_cameras[i] = (unsigned int*)malloc(res->n_pt_visible_from_cameras[i]*sizeof(unsigned int));
		for (unsigned int j=0; j<bundle->n_pt_visible_from_cameras[i]; j++)
			bundle->pt_visible_from_cameras[i][j] = cmap[bundle->pt_visible_from_cameras[i][j]];
	}
*/

	// cleaning
	free (cmap);

	return res;
#endif
}






//
// get the texture coordinates from a vertex and a camera
//
static void project_texture_coordinates_on_vertex (Mesh *mesh, unsigned int vi, BundleCamera *camera, float *u, float *v)
{
	Vector3f pt;
	
	mesh->GetVertex (vi, pt);
	apply_rotation (camera->R, pt, pt);
	pt = pt + camera->T;
	
	*u = .5 + pt[0]*camera->f_mm / (-pt[2]*camera->CCDWidth_mm);
	*v = .5 + pt[1]*camera->f_mm / (-pt[2]*camera->CCDHeight_mm);
}

static int is_face_in_camera_field_of_view (Mesh *mesh, unsigned int fi, BundleCamera *camera)
{
	float u, v;
	unsigned int vi;
	for (unsigned int k=0; k<mesh->GetFaceNVertices (fi); k++)
	{
		vi = mesh->GetFaceVertex (fi, k);
		project_texture_coordinates_on_vertex (mesh, vi, camera, &u, &v);
		if (u<0. || u>1. || v<0. || v>1.)
			return 0;
	}
	return 1;
}

//
// apply the texture ti onto the face fi
//
static void project_texture_on_face (Mesh *mesh, unsigned int fi, unsigned int ti, BundleCamera *camera)
{
	for (unsigned int k = 0; k < mesh->GetFaceNVertices (fi); k++)
	{
		float u, v;
		project_texture_coordinates_on_vertex (mesh, mesh->GetFaceVertex (fi, k), camera, &u, &v);

		//if (u>0. && u<1. && v>0. && v<1.)
		{
			mesh->SetFaceMaterialId (fi, ti);
			auto face = mesh->FaceAt (fi);
			face->SetTexCoord (k, u, v);
			face->SetUsesTextureCoordinates (true);
		}
		//else
		//	mesh_face_mi (mesh, fi) = bundle->n_cameras;
	}
}


int Bundle::project_textures_naive (Mesh *mesh, char *bundleoutfilename, char *imageslistfilename, char *rootpath)
{
	if (!mesh || !bundleoutfilename || !imageslistfilename)
		return -1;

	printf ("!!! compute face normals\n");
	printf ("!!! allocate memory for texcoord\n");
	printf ("!!! allocate memory for materials\n");

	// set the new textures
	for (unsigned int i=0; i<cameras_n; i++)
	{
		BundleCamera *camera = cameras[i];
		if (!camera)
			continue;

		// add new texture in the mesh
		Img *texture = new Img ();
		texture->load (camera->filename);
		camera->w = texture->width();
		camera->h = texture->height();
		MaterialTexture *pMaterial = new MaterialTexture (camera->filename);
		mesh->Material_Add (pMaterial);
		delete texture;
	}
	MaterialColor *pMaterialColor = new MaterialColor (255, 0, 0);
	mesh->Material_Add (pMaterialColor); // color for the faces not reached by the cameras

	for (unsigned int j=0; j<mesh->GetNFaces (); j++)
	{
		Vector3f fnormal;
		fnormal.Set (mesh->GetFaceNormals ()[3*j], mesh->GetFaceNormals ()[3*j+1], mesh->GetFaceNormals ()[3*j+2]);
		(fnormal).Normalize ();
		float dot = 0.3;

		int camera_selected = -1;
		// test the current face with each camera
		for (unsigned int i=0; i<cameras_n; i++)
		{
			BundleCamera *camera = cameras[i];
			if (!camera)
				continue;

			Vector3f ray, barycenter;
			mesh->GetFaceBarycenter (j, barycenter);
			ray = camera->T - barycenter;
			(ray).Normalize ();
			float dotcurrent = (ray).DotProduct (fnormal);

			//float dotcurrent = f(camera->d).DotProduct (fnormal);
			// offset the barycenter
			barycenter[0] += 0.001*fnormal[0];
			barycenter[1] += 0.001*fnormal[1];
			barycenter[2] += 0.001*fnormal[2];

			if (dotcurrent > dot)
			{
				dot = dotcurrent;
				camera_selected = (int)i;
			}
		}

		if (1 || camera_selected == -1)
		{
			mesh->SetFaceMaterialId (j, cameras_n);
			continue;
		}
		//printf ("camera selected : %d (%f)\n", camera_selected, dot);
		BundleCamera *camera = cameras[camera_selected];
		unsigned int texture_id = camera_selected;

		// apply texture to the face
		project_texture_on_face (mesh, j, texture_id, camera);
	}

	return 0;
}

typedef struct gc_extra_s {
	Mesh *mesh;
	Bundle *bundle;
} gc_extra_t;

static int _smooth_cost_func (int fi1, int fi2, int ti1, int ti2, void *d)
{
	gc_extra_t *gc_extra = (gc_extra_t*)d;
	Mesh *mesh = gc_extra->mesh;
	Bundle *bundle = gc_extra->bundle;
	if (!mesh || !bundle)
		return -1;

	BundleCamera *c1 = bundle->cameras[ti1];
	BundleCamera *c2 = bundle->cameras[ti2];
	if (!c1 || !c2)
		return 0;

	if (ti1 == ti2)
		return 0;

	// get the two vertices shared by the faces
	int i=0, vis[2];
	if (mesh->GetFaceVertex (fi1, 0) == mesh->GetFaceVertex (fi2, 0) ||
	    mesh->GetFaceVertex (fi1, 0) == mesh->GetFaceVertex (fi2, 1) ||
	    mesh->GetFaceVertex (fi1, 0) == mesh->GetFaceVertex (fi2, 2) )
		vis[i++] = mesh->GetFaceVertex (fi1, 0);
	if (mesh->GetFaceVertex (fi1, 1) == mesh->GetFaceVertex (fi2, 0) ||
	    mesh->GetFaceVertex (fi1, 1) == mesh->GetFaceVertex (fi2, 1) ||
	    mesh->GetFaceVertex (fi1, 1) == mesh->GetFaceVertex (fi2, 2) )
		vis[i++] = mesh->GetFaceVertex (fi1, 1);
	if (mesh->GetFaceVertex (fi1, 2) == mesh->GetFaceVertex (fi2, 0) ||
	    mesh->GetFaceVertex (fi1, 2) == mesh->GetFaceVertex (fi2, 1) ||
	    mesh->GetFaceVertex (fi1, 2) == mesh->GetFaceVertex (fi2, 2) )
		vis[i++] = mesh->GetFaceVertex (fi1, 1);

	if (i!=2)
		printf ("!!! vertices in common not found\n");
	int vi1 = vis[0], vi2 = vis[1];

	// texture coordinates in texture ti1
	float u1_t1, v1_t1, u2_t1, v2_t1;
	project_texture_coordinates_on_vertex (mesh, vi1, c1, &u1_t1, &v1_t1);
	project_texture_coordinates_on_vertex (mesh, vi2, c1, &u2_t1, &v2_t1);

	// texture coordinates in texture ti2
	float u1_t2, v1_t2, u2_t2, v2_t2;
	project_texture_coordinates_on_vertex (mesh, vi1, c1, &u1_t2, &v1_t2);
	project_texture_coordinates_on_vertex (mesh, vi2, c1, &u2_t2, &v2_t2);

	Vector3f pt1, pt2;
	mesh->GetVertex (vi1, pt1);
	mesh->GetVertex (vi2, pt2);
	float l = (pt1).getDistance (pt2);

	unsigned int n = (unsigned int)(10000.*l);
	int energy = 0;
	for (unsigned int i=0; i<n; i++)
	{
		// walking texture coordinates in texture ti1
		float u1 = u1_t1 + i*(u2_t1-u1_t1)/n;
		float v1 = v1_t1 + i*(v2_t1-v1_t1)/n;

		// walking color in ti1
		unsigned char r1, g1, b1, a1;
		MaterialTexture *texture1 = (MaterialTexture*)mesh->GetMaterial (ti1);
		texture1->GetImage()->get_nearest_pixel (u1, v1, &r1, &g1, &b1, &a1);

		// walking texture coordinates in texture ti1
		float u2 = u1_t2 + i*(u2_t2-u1_t2)/n;
		float v2 = v1_t2 + i*(v2_t2-v1_t2)/n;

		// walking color in ti2
		unsigned char r2, g2, b2, a2;
		MaterialTexture *texture2 = (MaterialTexture*)mesh->GetMaterial (ti2);
		texture2->GetImage()->get_nearest_pixel (u2, v2, &r2, &g2, &b2, &a2);

		energy += (int)0.5*sqrt((float)((r1-r2)*(r1-r2)+(g1-g2)*(g1-g2)+(b1-b2)*(b1-b2)));
	}

	return energy;
}

#if 0
//
// "Seamless Mosaicing of Image-Based Texture Maps"
// Victor Lempitsky & Denis Ivanov
// Computer Vision and Pattern Recognition, 2007. CVPR '07
// www.robots.ox.ac.uk/~vilem/SeamlessMosaicing.pdf
//
// implemented with GCoptimization Library (http://www.csd.uwo.ca/~olga/OldCode.html)
//
int Bundle::project_textures_lempitsky07 (Mesh *mesh, char *bundleoutfilename, char *imageslistfilename, char *rootpath)
{
	if (!mesh || !bundleoutfilename || !imageslistfilename)
		return -1;

	DeleteRedundantCameras ();
	/*
	mesh_resize (mesh, mesh->vm, mesh->fm, bundle->n_cameras);

	MESH_REQUIRE (mesh, MESH_FLAG_TRIANGULAR);
	MESH_REQUIRE (mesh, MESH_FLAG_KDTREE);
	MESH_REQUIRE (mesh, MESH_FLAG_FACE_NORMALS);
	MESH_REQUIRE (mesh, MESH_FLAG_TEXCOORD);
	MESH_REQUIRE (mesh, MESH_FLAG_EDGE_ADJACENCY);
	*/
	// set the new textures
	for (unsigned int i=0; i<cameras_n; i++)
	{
		BundleCamera *camera = cameras[i];
		if (!camera)
			continue;

		// add new texture in the mesh
		texture_t *texture = import_image (camera->filename);
		mesh_set_texture (mesh, i, texture);
		texture_delete (texture);

		//f(camera->d).Normalize ();
		//mesh_set_color_index (mesh, i, camera->d[0], camera->d[1], camera->d[2]);
	}
	mesh_set_color_index (mesh, bundle->n_cameras, 1., 0., 0.); // color for the faces not reached by the cameras

	// create a general graph for graph cut
	void *gg = GC_GeneralGraph_create (mesh->fn, bundle->n_cameras);

	// evaluate neighborough
	for (unsigned int h = 0; h < mesh->em; h++)
	{
		corner_t c = mesh->e[h].estar;
		if (!IS_CORNER_VALID(c))
			continue;

		if (mesh->e[h].estarsize == 2)
		{
			unsigned int f1 = CORNER_FACE(c);
			c = mesh_face_estar(mesh, CORNER_FACE(c), CORNER_EDGE(c));
			unsigned int f2 = CORNER_FACE(c);
			GC_GeneralGraph_set_neighbors (gg, f1, f2);
		}
		else
		{
			//printf ("[warning] edge between %d & %d have starsize = %d\n",
			//	mesh->e[h].v[0], mesh->e[h].v[1], mesh->e[h].estarsize);
		}
	}

	// evaluate data costs
	int costmax = 50;
	int *data_cost = (int*)malloc(mesh->fn*bundle->n_cameras*sizeof(int));
	for (unsigned int i=0; i<mesh->fn; i++)
	{
		float dot = 0.3;
		Vector3f fnormal;
		fnormal.Set (mesh->fnormal[i][0], mesh->fnormal[i][1], mesh->fnormal[i][2]);
		(fnormal).Normalize ();
		
		Vector3f barycenter;
		mesh_face_barycenter (mesh, i, barycenter);

		int camera_selected = -1;

		// test the current face with each camera
		for (unsigned int j=0; j<bundle->n_cameras; j++)
		{
			camera_t *camera = bundle->cameras[j];
			if (!camera)
				continue;

			// if the face is not in the field of view of the camera
			if (!is_face_in_camera_field_of_view (mesh, i, camera))
			{
				data_cost[i*bundle->n_cameras+j] = costmax;
				continue;
			}

			// is the face occluded by another face ?
			Vector3f ray;
			ray = barycenter - camera->pos;
			(ray).Normalize ();
 			float thit;
			if (mesh_kdtree_ray_intersect(mesh, camera->pos, ray, &thit) != i)
			{
				data_cost[i*bundle->n_cameras+j] = costmax;
				continue;
			}

			// evaluate the weight
			float dotcurrent = f(camera->d).DotProduct (fnormal);
			data_cost[i*bundle->n_cameras+j] = (dotcurrent>0.)?costmax:10;//90:100*(acos(dotcurrent));
			if (dotcurrent > dot)
			{
				dot = dotcurrent;
				camera_selected = (int)j;
			}
		}
	}
	GC_GeneralGraph_set_data_cost (gg, data_cost);

	// evaluate smooth costs
	gc_extra_t *gc_extra = (gc_extra_t*)malloc(sizeof(gc_extra_t));
	gc_extra->mesh = mesh;
	gc_extra->bundle = bundle;

	int (*SmoothCostFn)(int s1, int s2, int l1, int l2, void *d);
	SmoothCostFn = &_smooth_cost_func;

	GC_GeneralGraph_set_smooth_cost_func (gg, _smooth_cost_func, (void*)gc_extra);

	//
	int *results = (int*)malloc(mesh->fn*sizeof(int));
	printf ("energy before = %d\n", GC_GeneralGraph_get_energy (gg));
	GC_GeneralGraph_minimize (gg, results, mesh->fn);
	printf ("energy after  = %d\n", GC_GeneralGraph_get_energy (gg));

	// apply the result
	for (unsigned int i=0; i<mesh->fn; i++)
	{
		unsigned int label = results[i];
		if (data_cost[i*bundle->n_cameras+label] != costmax)
			project_texture_on_face (mesh, i, label, bundle->cameras[label]);
		else
			mesh_face_mi (mesh, i) = bundle->n_cameras;
	}

	//mesh_remove_faces_without_texture (mesh);

	// cleaning
	free (gc_extra);
	free (results);
	free (data_cost);

	return 0;
}

//
//
//
int convert_vlleafsift_to_siftlowe (char *keyfile_vlfeat_format, char *keyfile_lowe_format)
{
	int ret = 0;
	FILE *in = fopen (keyfile_vlfeat_format, "r");
	if (!in)
		return -1;

	FILE *out = fopen (keyfile_lowe_format, "w");
	if (!out)
	{
		fclose (in);
		return -1;
	}

	char buffer[1024];
	int nFeatures = 0;
	do {
		fgets (buffer, 1024, in);
		nFeatures++;
	} while (!feof(in));
	nFeatures--;
	printf ("[%d features extracted]\n", nFeatures);
	fprintf (out, "%d 128\n", nFeatures);
	rewind (in);

	do {
		fgets (buffer, 1024, in);
		unsigned int cnt = 0, istart = 0;
		for (unsigned int i=0; i<strlen(buffer); i++)
		{
			if (buffer[i] == ' ')
			{
				cnt++;
				if (cnt == 4 || cnt == 24 || cnt == 44 || cnt == 64 || cnt == 84 || cnt == 104 || cnt == 124)
					buffer[i] = '\n';
				if (cnt == 4)
					istart = i+1;
			}
		}
		float p[4];
		sscanf (buffer, "%f %f %f %f", &p[0], &p[1], &p[2], &p[3]);
		fprintf (out, "%f %f %f %f\n", p[1], p[0], p[2], p[3]);
		fprintf (out, "%s", buffer+istart);
	} while (!feof(in));
	
	fclose (out);
	fclose (in);

	return ret;
}
#endif
