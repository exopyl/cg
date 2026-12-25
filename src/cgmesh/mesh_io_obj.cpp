#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <algorithm>
#include <atomic>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <set>
#include <memory>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>
#ifndef __EMSCRIPTEN__
#include <future>
#include <thread>
#endif

#include "material_convert.h"
#include "material_pbr.h"
#include "mesh.h"
#include "mesh_io.h"
#include "export_losses.h"
#include "export_report.h"
#include "io_path_guard.h"
#include "parallel_ranges.h"
#include "parse_number.h"
#include "part_file.h"
#include <cgmath/cgmath.h>
#include "zip_manager.h"

// Taille des tampons de lecture ligne a ligne (etait dans mesh_io.cpp).
#define BUFFER_SIZE 4096

// ===========================================================================
//  Wavefront OBJ (+ MTL) -- import et export
// ===========================================================================
//
// Extrait de mesh_io.cpp, qui porte une douzaine de formats et depend de
// mesh_io_3ds.h et mesh_io_rply.h. L'OBJ, lui, ne depend que de Mesh : l'isoler
// permet de le compiler seul -- notamment pour la cible WebAssembly de maker, ou
// tirer tout mesh_io.cpp embarquerait 3DS et PLY pour ecrire un fichier texte.
//
// Aucun changement de comportement dans ce decoupage, a une exception pres :
// l'alignement du nom de materiau entre `usemtl` et `newmtl` (cf.
// objMaterialName ci-dessous).
//
// ===========================================================================

// Nom de materiau tel qu'ECRIT dans les fichiers, pour `usemtl` comme pour
// `newmtl`.
//
// Les deux DOIVENT sortir de la meme fonction. Ils etaient produits par deux
// expressions differentes -- `GetName()` pour le usemtl du .obj, "material_<index>"
// pour le newmtl du .mtl -- de sorte qu'aucun usemtl ne resolvait vers son newmtl
// des que le materiau portait un nom. Symptome trompeur : le fichier s'ouvre sans
// erreur et le modele sort SANS COULEUR, le lecteur ne trouvant simplement pas les
// materiaux nommes. La branche texture, elle, utilisait deja GetName().
//
// Deux garde-fous : un nom vide retombe sur l'index (un `newmtl` sans nom serait
// invalide), et les blancs deviennent des '_' car `usemtl` s'arrete au premier
// blanc -- « mon materiau » designerait le materiau « mon ».
static std::string objMaterialName (const Material *mat, size_t index)
{
	std::string name = mat ? mat->GetName() : std::string();
	if (name.empty())
	{
		char buf[32];
		snprintf (buf, sizeof(buf), "material_%u", (unsigned int)index);
		return buf;
	}
	for (char &c : name)
		if (isspace ((unsigned char)c))
			c = '_';
	return name;
}

int MeshIO::import_mtl (Mesh& mesh, const char *filename, const char *path)
{
	FILE *ptr = nullptr;
	char filename_full[BUFFER_SIZE];
	if (path)
	{
		// snprintf borne : `path` et `filename` viennent de l'appelant et leur
		// concatenation peut depasser filename_full. Une troncature silencieuse
		// designerait un AUTRE fichier, donc on echoue comme un fopen rate.
		int n = snprintf (filename_full, sizeof(filename_full), "%s/%s", path, filename);
		if (n < 0 || (size_t)n >= sizeof(filename_full))
			return -1;
		ptr = fopen (filename_full, "r");
	}
	else
		ptr = fopen (filename, "r");
	if (!ptr)
		return -1;

	char line[BUFFER_SIZE];
	char prefix[BUFFER_SIZE];
	char name[BUFFER_SIZE];
	unsigned int line_count = 0;
	float r, g, b, a;
	unsigned int dummy;
	unsigned int mi = MATERIAL_NONE;
	MaterialColorExt *mat = nullptr;
	MaterialTexture  *texMat = nullptr;   // dernier map_Kd vu, pour `refl`

	while (fgets(line, sizeof(line), ptr) != nullptr)
	{
		line_count++;

		// Sauter les lignes vides et les commentaires. `line[0] == 0` ne suffit pas :
		// fgets conserve le saut de ligne, donc une ligne vide vaut "\n" et non "".
		// Sans ce test, chaque ligne vide d'un MTL -- il y en a une entre deux
		// materiaux dans tout export Blender -- produisait une « MTL parse error ».
		{
			const char *p = line;
			while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
			if (*p == 0 || *p == '#')
				continue;
		}

		if (sscanf(line, " newmtl %s", name) == 1) // new material
		{
			mat = new MaterialColorExt ();
			mi = mesh.Material_Add(mat);
			mat->SetName (name);
			// Nouveau materiau : oublier la texture du precedent, sans quoi un
			// `refl` d'ici se collerait a la texture d'avant.
			texMat = nullptr;
		}
		else if (sscanf(line, " Kd %f %f %f", &r, &g, &b) == 3 && mat) mat->SetDiffuse (r, g, b, 1.);
		else if (sscanf(line, " Ka %f %f %f", &r, &g, &b) == 3 && mat) mat->SetAmbient (r, g, b, 1.);
		else if (sscanf(line, " Ks %f %f %f", &r, &g, &b) == 3 && mat) mat->SetSpecular (r, g, b, 1.);
		else if (sscanf(line, " Ke %f %f %f", &r, &g, &b) == 3 && mat) mat->SetEmission (r, g, b, 1.);
		else if (sscanf(line, " Tf %f %f %f", &r, &g, &b) == 3 && mat) {} // transmissive
		else if (sscanf(line, " d %f", &a) == 1) {} // ...
		else if (sscanf(line, " Tr %f", &a) == 1) {} // ...
		// OBJ Ns is a Phong specular exponent (0..1000). GL_SHININESS caps at
		// 128, and ActivateMaterial multiplies the stored value by 128, so we
		// store a 0..1 fraction. Without this the exponent stays at the default
		// 0, which makes pow(N.H, 0) == 1 everywhere: the full Ks specular is
		// then added to every lit fragment and any Ks>0 material saturates to
		// white ("all-white with grey shadow zones").
		else if (sscanf(line, " Ns %f Ni %f", &r, &g) == 2 && mat)
		{
			float e = r; if (e < 0.f) e = 0.f; if (e > 128.f) e = 128.f;
			mat->SetShininess (e / 128.f);
		}
		else if (sscanf(line, " Ns %f", &r) == 1 && mat)
		{
			float e = r; if (e < 0.f) e = 0.f; if (e > 128.f) e = 128.f;
			mat->SetShininess (e / 128.f);
		}
		else if (sscanf(line, " Ni %f", &r) == 1) {} // ...
		else if (sscanf(line, " illum %d", &dummy) == 1) {} // ...
		else if (sscanf(line, " map_Kd %s", name) == 1) { // diffuse texture
			// Meme faille que `mtllib`, second vecteur : ce nom sort du MTL et
			// MaterialTexture le concatene a `path` pour ouvrir l'image. Un
			// `map_Kd ../../../../etc/passwd` aurait ete ouvert. On garde les
			// sous-repertoires, courants et legitimes (`map_Kd textures/wood.png`).
			if (!io_guard::isContainedRelativePath (name))
			{
				fprintf (stderr, "import_mtl: map_Kd refuse (sort du repertoire) : %s\n",
					 io_guard::forLog (name).c_str());
				continue;
			}
			MaterialTexture *tex = new MaterialTexture (name, path);
			if (tex->GetImage () == nullptr)
				fprintf (stderr, "MTL line %u: texture introuvable ou illisible : %s\n",
					 line_count, io_guard::forLog (name).c_str());
			if (mat)
				tex->SetName (mat->GetName());
			// La MAP EST la couleur diffuse : ambiant et diffus a BLANC, et non au
			// Kd/Ka du MTL. Meme raison que sur le chemin 3DS -- l'environnement de
			// texture est GL_MODULATE, donc reporter le Kd revient a le MULTIPLIER
			// au texel. Le materiau « BLACK » de Bar_chair_2.mtl porte
			// Kd = 0.018262 et texture le dessous en bois de l'assise : le texel
			// sortait a 1,8 % de son intensite, donc noir. `Ka 0.000000` retirait
			// en plus tout plancher ambiant.
			tex->SetAmbient (1.f, 1.f, 1.f, 1.f);
			tex->SetDiffuse (1.f, 1.f, 1.f, 1.f);

			if (mat)
			{
				tex->SetSpecular(mat->m_fSpecular[0], mat->m_fSpecular[1], mat->m_fSpecular[2], 1.f);
				// PAS de nouvelle division par 128 : import_mtl a DEJA converti le
				// Ns du MTL en fraction de 128 (`SetShininess(e / 128.f)`), et
				// ActivateMaterial remultiplie par 128 a l'affichage. Diviser ici
				// une seconde fois ramenait un Ns de 96 a un exposant de 0,75 :
				// pow(N.H, 0.75) est quasi constant, donc tout le speculaire
				// s'appliquait partout et les pieds chromes sortaient beaucoup plus
				// brillants que la reference.
				tex->SetShininess(mat->m_fShininess[0]);
			}
			// mat is owned by the Mesh's unique_ptr (mesh.Material_Add above);
			// mesh.SetMaterial(mi, tex) will reset the slot which destroys mat.
			mat = nullptr;
			mesh.SetMaterial (mi, tex);
			// Retenu pour un `refl` ulterieur : la carte de reflexion se declare
			// APRES map_Kd dans un MTL, quand `mat` a deja ete remplace.
			texMat = tex;
		}
		// Carte de REFLEXION. Elle suppose une texture diffuse deja declaree :
		// sans elle il n'y a pas de MaterialTexture pour la porter, et un
		// materiau purement reflechissant sort du modele de rendu actuel.
		else if (sscanf(line, " refl %s", name) == 1) {
			// Troisieme vecteur du meme probleme : SetReflectionMap concatene ce
			// nom a `path` pour ouvrir l'image.
			if (!io_guard::isContainedRelativePath (name))
			{
				fprintf (stderr, "import_mtl: refl refuse (sort du repertoire) : %s\n",
					 io_guard::forLog (name).c_str());
				continue;
			}
			if (texMat && !texMat->SetReflectionMap (name, path))
				fprintf (stderr, "MTL line %u: carte de reflexion introuvable : %s\n",
					 line_count, io_guard::forLog (name).c_str());
		}
		// Maps reconnues mais NON exploitees : on les avale en silence.
		//
		// Les strcmp precedents comparaient la LIGNE ENTIERE a un prefixe comme
		// "map_Ka ", ce qui ne pouvait jamais correspondre : la ligne porte aussi le
		// nom du fichier et son saut de ligne. Toute directive de map non geree
		// tombait donc dans le `else` final et signalait une « MTL parse error » --
		// le map_Bump de Bar_chair_2.mtl en produisait deux a chaque chargement.
		// Un sscanf sur le mot-cle suivi d'un %s, comme les autres branches.
		else if (sscanf(line, " map_Ka %s",   name) == 1) {} // texture ambiante
		else if (sscanf(line, " map_Ks %s",   name) == 1) {} // texture speculaire
		else if (sscanf(line, " map_Ns %s",   name) == 1) {} // exposant speculaire
		else if (sscanf(line, " map_d %s",    name) == 1) {} // opacite
		else if (sscanf(line, " map_Bump %s", name) == 1) {} // carte de normales
		else if (sscanf(line, " map_bump %s", name) == 1) {} // idem, autre casse
		else if (sscanf(line, " bump %s",     name) == 1) {} // idem, forme courte
		else
			// `line` est la ligne BRUTE du fichier, saut de ligne compris : la
			// recopier telle quelle permettait de forger des lignes de sortie.
			fprintf (stderr, "MTL parse error line %u: '%s'\n",
				 line_count, io_guard::forLog (line).c_str());
	}

	fclose (ptr);

	return 0;
}

// Parse the next whitespace-delimited index token of an OBJ 'l' / 'p' element
// line, starting at *s. Reads the leading integer (the vertex reference; any
// "/vt/vn" suffix is ignored, as those elements only need positions), resolves
// OBJ's 1-based / negative indexing against the running vertex count, and
// range-checks it. Advances *s past the token.
// Returns false once the line holds no more tokens; otherwise returns true and
// sets `out` to the resolved 0-based index, or -1 if the token was malformed or
// out of range (caller skips those but keeps scanning the rest of the line).
static bool nextObjElementIndex (char *&s, int runningCount, unsigned int nVertices, int &out)
{
	while (*s && isspace ((unsigned char)*s)) s++;
	if (*s == '\0')
		return false;

	char *tok = s;
	while (*s && !isspace ((unsigned char)*s)) s++;

	out = -1;
	int idx = 0;
	if (sscanf (tok, "%d", &idx) == 1)
	{
		if (idx < 0)
			idx = runningCount + idx;   // -1 => most recently declared vertex
		else
			idx--;                      // 1-based -> 0-based
		if (idx >= 0 && (unsigned int) idx < nVertices)
			out = idx;
	}
	return true;
}

// ---------------------------------------------------------------------------
//  Lecture OBJ : fichier entier en memoire, analyse a la main
// ---------------------------------------------------------------------------
//
// L'ancienne lecture passait par fgets + sscanf, deux fois sur le fichier. Sur
// un OBJ de 290 Mo (3,5 M sommets, 7 M faces) elle prenait ~8 s pour 0,04 s de
// lecture disque : sscanf reanalyse sa chaine de format a chaque appel, et une
// face `f 1 2 3` essayait jusqu'a CINQ formats par coin avant le bon.
//
// Le fichier est desormais lu d'un bloc, ses sauts de ligne remplaces par des
// NUL (chaque ligne devient une chaine C, ce que nextObjElementIndex attend), et
// les nombres sont lus par std::from_chars. La semantique est celle de
// l'ancienne lecture, cas limites compris (indices negatifs relatifs au compte
// COURANT, coin invalide saute, indice d'UV ramene a 0 hors bornes, V
// retourne) -- les tests de tu_cgmesh_io.cpp la verrouillent.
//
// Mode BINAIRE : les \r des fins de ligne Windows restent dans le tampon et
// sont traites comme des blancs.
namespace
{
	inline bool objBlank (char c)
	{
		return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f' || c == '\n';
	}

	inline const char *objSkipBlanks (const char *s)
	{
		while (*s && objBlank (*s)) s++;
		return s;
	}

	inline const char *objSkipToken (const char *s)
	{
		while (*s && !objBlank (*s)) s++;
		return s;
	}

	// Lit tout le fichier, termine par un NUL. Taille lue par std::filesystem
	// (64 bits) et non par fseek/ftell : ftell est un `long`, donc 32 bits sous
	// Windows, et un OBJ de plus de 2 Go n'est pas theorique. Le tampon est
	// alloue UNE fois : le faire grossir par blocs recopiait le fichier a chaque
	// reallocation (0,2 s pour 290 Mo, cinq fois la lecture disque).
	bool objReadWholeFile (const char *filename, std::vector<char> &buf)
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
		// Taille inconnue (ou fichier qui grossit) : lecture par blocs.
		const size_t chunk = (size_t)1 << 24;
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
		buf.push_back ('\0');
		return true;
	}

	// Entier en tete de [s, e). '+' accepte comme le faisait sscanf("%d").
	// Avance s apres les chiffres lus ; false (s intact) si rien n'est lisible.
	inline bool objParseInt (const char *&s, const char *e, int &out)
	{
		const char *p = s;
		if (p < e && *p == '+') p++;
		const std::from_chars_result r = std::from_chars (p, e, out);
		if (r.ec != std::errc ())
			return false;
		s = r.ptr;
		return true;
	}

	// Flottant suivant de la ligne, blancs de tete sautes. Laisse `out` intact
	// si rien n'est lisible, comme sscanf("%f"). Cf. parse_number.h.
	inline bool objParseFloat (const char *&s, float &out)
	{
		const char *p = objSkipBlanks (s);
		const char *e = objSkipToken (p);
		const char *end;
		if (!cgmesh_internal::ParseFloat (p, e, out, end))
			return false;
		s = end;
		return true;
	}

	// Reste de la ligne apres le premier mot, blancs retires des deux cotes.
	std::string objRestOfLine (const char *afterToken)
	{
		const char *b = objSkipBlanks (afterToken);
		const char *e = b + strlen (b);
		while (e > b && objBlank (e[-1])) e--;
		return std::string (b, e);
	}

	// Coin de face lu, en attente d'ecriture (l'arite doit preceder).
	struct ObjCorner { int v; int t; bool hasT; };

	enum class ObjTok { other, v, vt, f, l, p, o, g, usemtl, mtllib };

	// Premier mot de la ligne ; *after pointe juste derriere.
	ObjTok objLineToken (const char *line, const char **after)
	{
		const char *b = objSkipBlanks (line);
		const char *e = objSkipToken (b);
		*after = e;
		const size_t n = (size_t)(e - b);
		switch (n)
		{
		case 1:
			switch (*b)
			{
			case 'v': return ObjTok::v;
			case 'f': return ObjTok::f;
			case 'l': return ObjTok::l;
			case 'p': return ObjTok::p;
			case 'o': return ObjTok::o;
			case 'g': return ObjTok::g;
			default:  return ObjTok::other;
			}
		case 2:
			return (b[0] == 'v' && b[1] == 't') ? ObjTok::vt : ObjTok::other;
		case 6:
			if (memcmp (b, "usemtl", 6) == 0) return ObjTok::usemtl;
			if (memcmp (b, "mtllib", 6) == 0) return ObjTok::mtllib;
			return ObjTok::other;
		default:
			return ObjTok::other;
		}
	}
}

// ---------------------------------------------------------------------------
//  Lecture OBJ par blocs de lignes, en parallele
// ---------------------------------------------------------------------------
//
// Le fichier est coupe en K blocs a des frontieres de ligne. Tout ce qui, dans
// la lecture sequentielle, dependait des lignes PRECEDENTES se reconstruit par
// sommes de prefixes sur les comptes de la passe 1 :
//   - numero du sommet / de l'UV courant (indices negatifs relatifs) ;
//   - materiau courant (dernier `usemtl` des blocs precedents) ;
//   - objet courant (delimiteurs des blocs precedents, objet « default »).
// La passe 2 ecrit sommets, UV et objet de chaque face a leur place definitive
// (plages disjointes) et range faces, polylignes, points et messages dans des
// tampons par bloc, que l'assemblage final rejoue DANS L'ORDRE du fichier : le
// maillage obtenu est celui de la lecture sequentielle, messages compris.
//
// K = 1 sous Emscripten (pas de fils sans -pthread) et pour un petit fichier :
// c'est alors exactement la lecture sequentielle, sans aucun fil.
namespace
{
	struct ObjFaceRec
	{
		unsigned int arity;      // nombre de MOTS de la ligne
		unsigned int nCorners;   // coins lisibles et valides (<= arity)
		int          material;   // -1 : aucun usemtl en vigueur
	};

	// Element `l` ou `p`, pour le decoupage en objets.
	struct ObjElementRec
	{
		int              object;
		bool             isPoint;
		std::vector<int> refs;
	};

	struct ObjChunk
	{
		char *begin = nullptr, *end = nullptr;

		// Passe 1
		unsigned int nV = 0, nVT = 0, nF = 0;
		unsigned int nO = 0, nG = 0;                  // lignes `o` / `g`
		bool elemBeforeO = false, elemBeforeG = false; // f/l/p avant le 1er o / g du bloc
		const char *lastMtllib = nullptr;              // apres le mot `mtllib`
		const char *lastUsemtl = nullptr;              // apres le mot `usemtl`

		// Etat a l'entree du bloc (sommes de prefixes)
		unsigned int vBase = 0, vtBase = 0, fBase = 0;
		int usemtlStart = -1;
		int objStart = -1;          // objet courant a l'entree, -1 : aucun
		int objNextIndex = 0;       // indice du prochain objet ouvert par un delimiteur

		// Passe 2
		std::vector<ObjFaceRec>      faces;
		std::vector<ObjCorner>       corners;
		std::vector<unsigned int>    lines;      // paires pour Mesh::AddLine
		std::vector<unsigned int>    points;     // pour Mesh::AddPoint
		std::vector<std::string>     objNames;   // delimiteurs rencontres, dans l'ordre
		std::vector<ObjElementRec>   elements;
		std::string                  messages;   // stderr, rejoue dans l'ordre
	};

	// Execute fn(k) pour k dans [0, n), en parallele hors Emscripten. Le bloc 0
	// et ceux qu'aucun fil n'a pu prendre tournent dans le fil appelant.
	template <class Fn>
	void objForEachChunk (size_t n, Fn fn)
	{
		size_t nAsync = 0;
#ifndef __EMSCRIPTEN__
		std::vector<std::future<void>> pending;
		for (size_t k = 1; k < n; ++k)
		{
			try { pending.push_back (std::async (std::launch::async, fn, k)); }
			catch (const std::system_error &) { break; }
		}
		nAsync = pending.size ();
#endif
		for (size_t k = 0; k < n; ++k)
			if (k == 0 || k > nAsync)
				fn (k);
#ifndef __EMSCRIPTEN__
		for (auto &f : pending)
			f.get ();   // relance une eventuelle exception d'un fil
#endif
	}

	// Nombre de blocs : un par fil materiel, au plus un par 4 Mo de fichier
	// (reglables par les tests, cf. parallel_ranges.h).
	size_t objChunkCount (size_t bytes)
	{
		return cgmesh_internal::ChunkCount (bytes);
	}
}

int MeshIO::import_obj (Mesh& mesh, const char *filename, ObjObjects *objects)
{
	if (filename == nullptr)
		return 0;

	std::vector<char> buf;
	if (!objReadWholeFile (filename, buf))
	{
		printf ("Unable to open %s", filename);
		return -1;
	}
	char *const bufBegin = buf.data ();
	char *const bufEnd   = bufBegin + buf.size () - 1;   // le NUL final

	// Decoupage en blocs, chacun commencant en debut de ligne.
	std::vector<ObjChunk> chunks (objChunkCount ((size_t)(bufEnd - bufBegin)));
	{
		const size_t size = (size_t)(bufEnd - bufBegin);
		char *b = bufBegin;
		for (size_t k = 0; k < chunks.size (); ++k)
		{
			char *e = (k + 1 == chunks.size ()) ? bufEnd : bufBegin + size * (k + 1) / chunks.size ();
			if (e < b) e = b;
			if (e < bufEnd)
			{
				char *nl = static_cast<char *> (memchr (e, '\n', (size_t)(bufEnd - e)));
				e = nl ? nl + 1 : bufEnd;
			}
			chunks[k].begin = b;
			chunks[k].end   = e;
			b = e;
		}
	}

	// Passe 1 : comptes, derniers `mtllib` / `usemtl`, delimiteurs. Les sauts de
	// ligne deviennent des NUL : chaque ligne est ensuite une chaine C.
	objForEachChunk (chunks.size (), [&chunks] (size_t k)
	{
		ObjChunk &c = chunks[k];
		for (char *line = c.begin; line < c.end; )
		{
			char *nl = static_cast<char *> (memchr (line, '\n', (size_t)(c.end - line)));
			char *next = nl ? nl + 1 : c.end;
			if (nl) *nl = '\0';

			// Un octet NUL au milieu d'une ligne la coupe en deux pour la passe 2,
			// qui avance par strlen : on decoupe ICI de la meme facon, sans quoi
			// les comptes des deux passes divergeraient.
			for (char *sub = line; sub < next; sub += strlen (sub) + 1)
			{
				const char *after;
				switch (objLineToken (sub, &after))
				{
				case ObjTok::v:  c.nV++;  break;
				case ObjTok::vt: c.nVT++; break;
				case ObjTok::f:
					c.nF++;
					[[fallthrough]];
				case ObjTok::l:
				case ObjTok::p:
					if (c.nO == 0) c.elemBeforeO = true;
					if (c.nG == 0) c.elemBeforeG = true;
					break;
				case ObjTok::o:  c.nO++;  break;
				case ObjTok::g:  c.nG++;  break;
				case ObjTok::mtllib: c.lastMtllib = after; break;
				case ObjTok::usemtl: c.lastUsemtl = after; break;
				default: break;
				}
			}
			line = next;
		}
	});

	unsigned int nPoints = 0, nTexCoords = 0, nFaces = 0;
	bool hasO = false;
	std::string mtlfile;
	for (const ObjChunk &c : chunks)
	{
		nPoints += c.nV; nTexCoords += c.nVT; nFaces += c.nF;
		if (c.nO) hasO = true;
		if (c.lastMtllib) mtlfile = objRestOfLine (c.lastMtllib);   // le dernier l'emporte
	}

	mesh.Init (nPoints, nFaces);

	if (!mtlfile.empty ())
	{
		// `mtlfile` sort du fichier OBJ, donc d'une source non fiable, et il est
		// concatene au repertoire de l'OBJ avant d'atteindre fopen. Sans ce test,
		// `mtllib ../../../../etc/passwd` faisait OUVRIR un fichier arbitraire
		// (cpp:S2083).
		//
		// La contrainte est celle que l'export applique deja : le .mtl est un
		// compagnon ecrit a cote de l'OBJ. Un nom qui sort du repertoire est donc
		// refuse, et le modele se charge sans materiaux plutot que pas du tout.
		if (io_guard::isContainedRelativePath (mtlfile.c_str ()))
		{
			// Un nom sans repertoire a son compagnon dans le repertoire courant : un
			// chemin vide donnerait « /<mtllib> », a la racine.
			const std::string dir = std::filesystem::path (filename).parent_path ().string ();
			if (MeshIO::import_mtl (mesh, io_guard::pathName (mtlfile).c_str (), dir.empty () ? nullptr : dir.c_str ()) != 0)
				fprintf (stderr, "import_obj: mtllib introuvable : %s\n", io_guard::forLog (mtlfile).c_str ());
		}
		else
			fprintf (stderr, "import_obj: mtllib refuse (sort du repertoire) : %s\n",
				 io_guard::forLog (mtlfile).c_str());
	}

	// Decoupage en objets (cf. ObjObjects) : `o` delimite, `g` seulement si le
	// fichier ne declare aucun `o`. Les faces, polylignes et points qui precedent
	// tout delimiteur tombent dans un objet « default », d'indice 0.
	const ObjTok delim = hasO ? ObjTok::o : ObjTok::g;
	bool hasDefault = false;
	for (const ObjChunk &c : chunks)
	{
		const unsigned int nDelim = hasO ? c.nO : c.nG;
		if (hasO ? c.elemBeforeO : c.elemBeforeG) { hasDefault = true; break; }
		if (nDelim) break;
	}

	// Etat a l'entree de chaque bloc. Les materiaux sont deja charges : le
	// `usemtl` en vigueur se resout ici, une fois par bloc.
	{
		unsigned int v = 0, vt = 0, f = 0, delims = 0;
		int usemtl = -1;
		for (ObjChunk &c : chunks)
		{
			c.vBase = v; c.vtBase = vt; c.fBase = f;
			c.usemtlStart = usemtl;
			c.objNextIndex = (hasDefault ? 1 : 0) + (int)delims;
			c.objStart = delims ? c.objNextIndex - 1 : (hasDefault ? 0 : -1);

			v += c.nV; vt += c.nVT; f += c.nF;
			delims += hasO ? c.nO : c.nG;
			if (c.lastUsemtl)
				usemtl = mesh.GetMaterialId (objRestOfLine (c.lastUsemtl));
		}
	}

	if (objects)
	{
		*objects = ObjObjects ();
		objects->faceObject.assign (nFaces, 0);
	}

	// Sommets et UV remplis ici puis poses d'un bloc : un SetVertex par sommet
	// incrementait la revision 3,5 millions de fois sur un gros fichier.
	std::vector<float> vertices (3 * (size_t)nPoints, 0.0f);
	std::vector<float> uvs (2 * (size_t)nTexCoords, 0.0f);

	// Passe 2 : contenu. Le maillage n'est que LU ici (GetMaterialId) ; toute
	// ecriture va dans des plages disjointes ou dans le bloc.
	objForEachChunk (chunks.size (), [&] (size_t k)
	{
		ObjChunk &c = chunks[k];
		c.faces.reserve (c.nF);
		c.corners.reserve (3 * (size_t)c.nF);

		int ipoint = (int)c.vBase, itexcoord = (int)c.vtBase;
		unsigned int iface = c.fBase;
		int usemtl = c.usemtlStart;
		int curObj = c.objStart;
		int nextObj = c.objNextIndex;
		char msg[96];

		for (char *line = c.begin; line < c.end; line += strlen (line) + 1)
		{
			const char *after;
			const ObjTok tok = objLineToken (line, &after);

			if (objects && tok == delim)
			{
				curObj = nextObj++;
				c.objNames.push_back (objRestOfLine (after));   // vide : nomme a l'assemblage
			}

			switch (tok)
			{
			case ObjTok::usemtl:
				usemtl = mesh.GetMaterialId (objRestOfLine (after));
				break;

			case ObjTok::v:
			{
				// Valeur absente ou illisible : 0. La lecture s'arrete au premier
				// echec, comme sscanf.
				float p[3] = { 0.f, 0.f, 0.f };
				const char *s = after;
				if (objParseFloat (s, p[0]) && objParseFloat (s, p[1]))
					objParseFloat (s, p[2]);
				if ((unsigned int)ipoint < nPoints)
					memcpy (&vertices[3 * (size_t)ipoint], p, sizeof(p));
				ipoint++;
				break;
			}

			case ObjTok::vt:
			{
				float u = 0.f, v = 0.f;
				const char *s = after;
				if (objParseFloat (s, u))
					objParseFloat (s, v);
				if ((unsigned int)itexcoord < nTexCoords)
				{
					// OBJ stores V with the origin at the bottom; OpenGL samples the
					// first uploaded row (top of the image) at V=0. Flip V.
					uvs[2 * (size_t)itexcoord]     = u;
					uvs[2 * (size_t)itexcoord + 1] = 1.0f - v;
				}
				itexcoord++;
				break;
			}

			case ObjTok::f:
			{
				if (objects)
					objects->faceObject[iface] = curObj < 0 ? 0 : curObj;

				// UNE lecture de la ligne : les coins lisibles sont ranges, et
				// l'arite est le nombre de MOTS. Un coin illisible ou hors bornes
				// est saute SANS reduire l'arite, comme avant : son emplacement
				// garde l'indice 0.
				ObjFaceRec rec { 0u, 0u, usemtl };
				for (const char *s = objSkipBlanks (after); *s; s = objSkipBlanks (s))
				{
					const char *te = objSkipToken (s);
					const char *q = s;
					s = te;
					rec.arity++;

					// v, v/vt, v/vt/vn, v//vn ; la normale est ignoree.
					int i0 = 0, i1 = 0;
					if (!objParseInt (q, te, i0))
						continue;
					bool h1 = false;
					if (q < te && *q == '/')
					{
						q++;
						h1 = objParseInt (q, te, i1);
					}

					// OBJ negative indices count back from the most recently
					// declared element, i.e. relative to the number of vertices
					// seen SO FAR (ipoint), not the file total.
					if (i0 < 0)
						i0 = ipoint + i0;
					else
						i0--;

					if (i0 < 0 || (unsigned int) i0 >= nPoints) {
						// Deux entiers en %d : aucune injection possible.
						snprintf (msg, sizeof(msg), "invalid vertex index %d (vn=%u)\n", i0, nPoints);
						c.messages += msg;
						continue;
					}

					if (h1)
					{
						if (i1 < 0)
							i1 = itexcoord + i1;   // relative to UVs seen so far
						else
							i1--;
						// Clamp to a valid slot: the index is later used to read
						// the texture coordinate array at render time.
						if (i1 < 0 || (unsigned int) i1 >= nTexCoords)
							i1 = 0;
					}
					c.corners.push_back ({ i0, i1, h1 });
					rec.nCorners++;
				}
				c.faces.push_back (rec);
				iface++;
				break;
			}

			case ObjTok::l:
			case ObjTok::p:
			{
				// `l` : polyligne de N references -> N-1 segments. `p` : un point
				// par reference. Maillage a plat : indices bornes par le compte
				// TOTAL de sommets.
				char *s = line + (after - line);
				int prev = -1, idx;
				while (nextObjElementIndex (s, ipoint, nPoints, idx))
				{
					if (idx < 0)
						continue;   // malformed / out-of-range ref, skip
					if (tok == ObjTok::p)
						c.points.push_back ((unsigned int) idx);
					else
					{
						if (prev >= 0)
						{
							c.lines.push_back ((unsigned int) prev);
							c.lines.push_back ((unsigned int) idx);
						}
						prev = idx;
					}
				}

				// Decoupage : indices bornes par les sommets declares JUSQU'ICI.
				if (objects)
				{
					ObjElementRec e { curObj < 0 ? 0 : curObj, tok == ObjTok::p, {} };
					char *r = line + (after - line);
					while (nextObjElementIndex (r, ipoint, (unsigned int) ipoint, idx))
						if (idx >= 0)
							e.refs.push_back (idx);
					if (e.isPoint || e.refs.size () >= 2)
						c.elements.push_back (std::move (e));
				}
				break;
			}

			default:
				break;
			}
		}
	});

	// Assemblage, dans l'ordre du fichier.
	if (objects && hasDefault)
	{
		objects->names.emplace_back ("default");
		objects->polylines.emplace_back ();
		objects->points.emplace_back ();
	}
	unsigned int iface = 0;
	for (ObjChunk &c : chunks)
	{
		if (!c.messages.empty ())
			fputs (c.messages.c_str (), stderr);

		size_t ic = 0;
		for (const ObjFaceRec &rec : c.faces)
		{
			auto pFace = mesh.FaceAt (iface++);
			if (!pFace)
			{
				ic += rec.nCorners;
				continue;
			}
			if (rec.arity != 3)
				pFace->SetNVertices (rec.arity);
			for (unsigned int k = 0; k < rec.nCorners; k++, ic++)
			{
				const ObjCorner &corner = c.corners[ic];
				pFace->SetVertex (k, corner.v);
				if (corner.hasT)
				{
					pFace->SetUsesTextureCoordinates (true);
					// Allocate the per-face texcoord arrays ONCE: these
					// Activate* calls (re)allocate the pool-wide arrays.
					if (!pFace->HasTexCoordIndices ())
						pFace->ActivateTextureCoordinatesIndices();
					if (!pFace->HasCornerTexCoords ())
						pFace->ActivateTextureCoordinates();
					pFace->SetTexCoord (k, corner.t);
				}
			}
			if (rec.material != -1)
				pFace->SetMaterialId (rec.material);
		}
		c.faces.clear (); c.faces.shrink_to_fit ();
		c.corners.clear (); c.corners.shrink_to_fit ();

		for (size_t i = 0; i + 1 < c.lines.size (); i += 2)
			mesh.AddLine (c.lines[i], c.lines[i + 1]);
		for (unsigned int v : c.points)
			mesh.AddPoint (v);

		if (objects)
		{
			for (std::string &name : c.objNames)
			{
				const size_t index = objects->names.size ();
				objects->names.emplace_back (name.empty () ? ("object_" + std::to_string (index)) : std::move (name));
				objects->polylines.emplace_back ();
				objects->points.emplace_back ();
			}
			for (ObjElementRec &e : c.elements)
			{
				if (e.object < 0 || (size_t)e.object >= objects->names.size ())
					continue;   // ne peut arriver : filet
				if (e.isPoint)
					objects->points[(size_t)e.object].insert (objects->points[(size_t)e.object].end (),
						e.refs.begin (), e.refs.end ());
				else
					objects->polylines[(size_t)e.object].push_back (std::move (e.refs));
			}
		}
	}

	mesh.SetVertices (nPoints, vertices.data ());
	if (nTexCoords)
		mesh.SetTextureCoordinates (std::move (uvs), nTexCoords);

	// OBJ vertex normals (vn) are not imported, so compute them from the
	// geometry. Besides giving proper smooth shading, this guarantees
	// the per-face normals / mesh.GetVertexNormals () are populated — the immediate-mode
	// render path reads the per-face normals unconditionally and would otherwise
	// read out of bounds on a normal-less mesh.
	//
	// Sauf decoupage demande : l'appelant (VMeshesIO) reconstruit alors un Mesh
	// par objet et calcule les normales de chacun -- celles du maillage a plat
	// seraient jetees (0,14 s sur 7 M faces). Cf. ObjObjects dans mesh_io.h.
	if (!objects)
		mesh.ComputeNormals ();

	return 0;
}

namespace
{
	// Nom a citer dans `map_Kd` : celui de la texture si l'image est la, a cote du
	// .mtl ; vide sinon.
	std::string mtlTextureName (const MaterialTexture &texture, const std::filesystem::path &mtlDir)
	{
		const std::string name = io_guard::pathName (texture.GetFilename());
		std::error_code ec;
		return !name.empty() && std::filesystem::exists (mtlDir / name, ec) && !ec ? name : std::string ();
	}

	// Un materiau du .mtl : `newmtl <name>` et ses termes. Rien pour un type
	// sans representation MTL.
	void writeMtlMaterial (FILE *fp, const Material *pMaterial, const std::string &name,
			       const std::filesystem::path &mtlDir)
	{
		// MATERIAL_PBR n'a PAS de representation MTL : le format ne connait
		// ni facteur metallique ni rugosite. On ecrit donc sa PROJECTION
		// Phong, qui est un MaterialTexture ou un MaterialColorExt et
		// retombe ainsi dans les branches ci-dessous.
		//
		// Sans cela le `newmtl` manquait alors que le `usemtl` etait ecrit
		// depuis les faces, inconditionnellement : le .mtl ne definissait
		// pas le materiau cite, et tout lecteur rendait le modele BLANC
		// sans un mot. La projection porte le nom du materiau source, donc
		// le `newmtl` produit resout bien le `usemtl` deja ecrit.
		std::unique_ptr<Material> projected;
		if (const MaterialPbr *pPbr = dynamic_cast<const MaterialPbr*> (pMaterial))
		{
			projected = cgpbr::toPhong (*pPbr);
			if (projected)
				pMaterial = projected.get ();
	}

	switch (pMaterial->GetType ())
	{
	case MATERIAL_COLOR:
	{
		const MaterialColor *pMaterialColor = dynamic_cast<const MaterialColor*> (pMaterial);
		fprintf (fp, "newmtl %s\n", name.c_str());
		fprintf (fp, "Ka 0.200000 0.200000 0.200000\n");
		fprintf (fp, "Kd %f %f %f\n",
			 pMaterialColor->GetFloatRed(), pMaterialColor->GetFloatGreen(), pMaterialColor->GetFloatBlue());
		// `Ks 1 1 1` avec `Ns 0` etait incoherent : un exposant nul rend le
		// terme speculaire CONSTANT sur toute la surface (pow(N.H,0)==1), donc
		// un voile blanc uniforme. Un MaterialColor ne porte qu'une couleur :
		// pas de speculaire, et illum 1 (diffus seul) pour le dire.
		fprintf (fp, "Ks 0.000000 0.000000 0.000000\n");
		fprintf (fp, "Ns 0.000000\n");
		// OPACITE. L'ancien `Tr 1.000000` disait l'inverse de l'intention :
		// dans la spec MTL, `Tr` est la TRANSPARENCE (1 = totalement
		// transparent), et c'est `d` qui vaut 1 pour opaque. Tout lecteur
		// conforme rendait donc le modele invisible -- sauf en incidence
		// rasante, ou l'accumulation des epaisseurs le fait reapparaitre.
		// cgmesh ne s'en apercevait pas : son propre import_mtl lit `d` et
		// `Tr` puis les jette.
		fprintf (fp, "d %f\n", pMaterialColor->GetFloatAlpha());
		fprintf (fp, "illum 1\n");
		fprintf (fp, "\n");
	}
	break;
	case MATERIAL_TEXTURE:
	{
		const MaterialTexture *pMaterialTexture = dynamic_cast<const MaterialTexture*> (pMaterial);
		// Meme fonction que le usemtl : un nom vide ou a espaces cassait
		// aussi cette branche, plus discretement.
		fprintf (fp, "newmtl %s\n", name.c_str());
		fprintf (fp, "Ka 1.000000 1.000000 1.000000\n");
		// Kd BLANC, et surtout pas noir : sous illum 2, `map_Kd` MULTIPLIE la
		// couleur diffuse. L'ancien `Kd 0 0 0` renvoyait donc une texture
		// entierement noire, quelle que soit l'image.
		fprintf (fp, "Kd 1.000000 1.000000 1.000000\n");
		fprintf (fp, "Ks 0.000000 0.000000 0.000000\n");
		fprintf (fp, "Ns 0.000000\n");
		// Opacite, et non transparence -- cf. la branche couleur.
		fprintf (fp, "d 1.000000\n");
		fprintf (fp, "illum 2\n");
		// `map_Kd` n'est ecrit QUE SI l'image est la, a cote du .mtl :
		// cet ecrivain n'en livre aucune, et un map_Kd non resolu ne
		// provoque aucune erreur chez un lecteur -- le modele sort
		// blanc, en silence.
		const std::string texName = mtlTextureName (*pMaterialTexture, mtlDir);
		if (!texName.empty())
			fprintf (fp, "map_Kd %s\n", texName.c_str());
		fprintf (fp, "\n");
	}
	break;
	case MATERIAL_COLOR_ADV:
	{
		const MaterialColorExt *pExt = dynamic_cast<const MaterialColorExt*> (pMaterial);
		if (!pExt)
			break;
		fprintf (fp, "newmtl %s\n", name.c_str());
		fprintf (fp, "Ka %f %f %f\n",
			 pExt->GetAmbient()[0], pExt->GetAmbient()[1], pExt->GetAmbient()[2]);
		fprintf (fp, "Kd %f %f %f\n",
			 pExt->GetDiffuse()[0], pExt->GetDiffuse()[1], pExt->GetDiffuse()[2]);
		fprintf (fp, "Ks %f %f %f\n",
			 pExt->GetSpecular()[0], pExt->GetSpecular()[1], pExt->GetSpecular()[2]);
		// L'exposant Phong est STOCKE en fraction de 128 (GL_SHININESS y
		// plafonne, cf. import_mtl) ; le format, lui, l'attend a son
		// echelle. Les deux conversions sont donc exactement inverses.
		fprintf (fp, "Ns %f\n", pExt->GetShininess() * 128.f);
		// OPACITE, et non transparence -- cf. la branche couleur. Un
		// alpha nul n'est pas une intention : MaterialColorExt nait a
		// zero sur les quatre canaux, et `d 0` rendrait le modele
		// invisible.
		const float alpha = pExt->GetDiffuse()[3];
		fprintf (fp, "d %f\n", (alpha > 0.f) ? alpha : 1.f);
		// illum 2 : diffus ET speculaire, les deux termes que ce
		// materiau porte.
		fprintf (fp, "illum 2\n");
		fprintf (fp, "\n");
	}
	break;
	default:
		break;
	}
	}

	const char *mapLabel (cgpbr::MapSlot slot)
	{
		switch (slot)
		{
		case cgpbr::MapSlot::normal:             return "carte de normales";
		case cgpbr::MapSlot::metallic_roughness: return "carte metal/rugosite";
		case cgpbr::MapSlot::occlusion:          return "carte d'occlusion";
		case cgpbr::MapSlot::emissive:           return "carte d'emission";
		default:                                 return "texture de couleur";
		}
	}

	// Pertes d'un couple .obj/.mtl ecrit. Une perte identique n'est dite qu'une fois ;
	// celles qui tiennent au format lui-meme, une fois pour tout le fichier. Les
	// normales ne se signalent pas : le lecteur les recalcule.
	void reportObjLosses (const std::vector<MeshIO::ObjExportObject> &objects,
			      const std::filesystem::path &mtlDir, ExportReport &report)
	{
		using Kind = ExportIssue::Kind;
		std::set<std::string> said;
		const auto lose = [&] (Kind kind, const std::string &object, const std::string &material, const std::string &message)
		{
			if (said.insert (message).second)
				report.issues.push_back ({kind, object, material, message});
		};
		bool pbrFactors = false, texturedSpecular = false;
		unsigned int uv1 = 0, tangents = 0, painted = 0, occlusion = 0;

		for (size_t o = 0; o < objects.size (); o++)
		{
			if (!objects[o].mesh)
				continue;
			const Mesh &mesh = *objects[o].mesh;
			uv1 += !mesh.GetTextureCoordinates1 ().empty ();
			tangents += mesh.GetNTangents () > 0;
			painted += export_losses::isPainted (mesh);
			occlusion += mesh.IsVertexAmbientOcclusionValid ();

			const std::vector<bool> used = export_losses::usedMaterials (mesh);
			for (unsigned int i = 0; i < used.size (); i++)
			{
				const Material *material = mesh.GetMaterial (i);
				if (!used[i] || !material)
					continue;
				// Un materiau sans nom ne se designe que dans son maillage.
				const bool unnamed = material->GetName ().empty ();
				const std::string name = unnamed ? "material_" + std::to_string (i) : io_guard::logText (material->GetName ());
				const std::string object = !unnamed ? std::string ()
					: objects[o].name.empty () ? "object_" + std::to_string (o) : io_guard::logText (objects[o].name);
				const std::string who = (unnamed ? "maillage \"" + object + "\", " : std::string ()) + "materiau \"" + name + "\"";
				const auto quoted = [] (const std::string &file) {
					return file.empty () ? std::string () : " \"" + io_guard::logText (file) + "\"";
				};
				const auto tint = [&] (const float *rgba) {
					if (rgba[0] != 1.f || rgba[1] != 1.f || rgba[2] != 1.f || rgba[3] != 1.f)
						lose (Kind::approximated, object, name, who + " : teinte et opacite de la texture non ecrites");
				};
				const auto emission = [&] (const float *rgb) {
					if (rgb[0] > 0.f || rgb[1] > 0.f || rgb[2] > 0.f)
						lose (Kind::approximated, object, name, who + " : emission non ecrite");
				};

				if (const MaterialPbr *pbr = dynamic_cast<const MaterialPbr*> (material))
				{
					pbrFactors = true;
					for (unsigned int s = 0; s < (unsigned int)cgpbr::MapSlot::count; s++)
					{
						const cgpbr::MapSlot slot = (cgpbr::MapSlot)s;
						const cgpbr::TextureRef &map = pbr->GetMap (slot);
						if (!map.image && !map.encoded)
							continue;
						const std::string what = who + ", " + mapLabel (slot) + quoted (map.name) + " omise : ";
						if (slot != cgpbr::MapSlot::base_color)
							lose (Kind::texture_omitted, object, name, what + "sans equivalent en MTL");
						else if (!map.image || mtlTextureName (MaterialTexture (map.name, map.image), mtlDir).empty ())
							lose (Kind::texture_omitted, object, name,
							      what + "image embarquee dans le modele, aucun fichier de ce nom a cote du .mtl");
					}
					if (pbr->HasMap (cgpbr::MapSlot::base_color))
						tint (pbr->GetFactors ().baseColor);
					emission (pbr->GetFactors ().emissive);
				}
				else if (const MaterialTexture *texture = dynamic_cast<const MaterialTexture*> (material))
				{
					if ((texture->GetImage () || !texture->GetFilename ().empty ()) && mtlTextureName (*texture, mtlDir).empty ())
						lose (Kind::texture_omitted, object, name,
						      who + ", texture de couleur" + quoted (texture->GetFilename ())
						      + " omise : aucun fichier de ce nom a cote du .mtl");
					if (texture->HasReflectionMap ())
						lose (Kind::texture_omitted, object, name,
						      who + ", carte de reflexion" + quoted (texture->GetReflectionFilename ()) + " omise : non ecrite en MTL");
					tint (texture->GetDiffuse ());
					const float *ks = texture->GetSpecular ();
					texturedSpecular = texturedSpecular || ks[0] > 0.f || ks[1] > 0.f || ks[2] > 0.f;
				}
				else if (const MaterialColorExt *color = dynamic_cast<const MaterialColorExt*> (material))
					emission (color->GetEmission ());
			}
		}

		if (pbrFactors)
			lose (Kind::approximated, "", "", "materiaux PBR (metal, rugosite) ramenes a une couleur et un reflet");
		if (texturedSpecular)
			lose (Kind::approximated, "", "", "reflets speculaires (Ks, brillance) des materiaux textures non ecrits");
		const auto omitted = [&] (unsigned int count, const char *what)
		{
			if (count > 0)
				lose (Kind::attribute_omitted, "", "", std::string (what) + " : sans equivalent en OBJ (maillages : "
				      + std::to_string (count) + ")");
		};
		omitted (uv1, "second jeu de coordonnees de texture non ecrit");
		omitted (tangents, "tangentes non ecrites");
		omitted (painted, "couleurs par sommet non ecrites");
		omitted (occlusion, "occlusion ambiante par sommet non ecrite");
	}

	// Nom d'objet OBJ : sans espace (le lecteur coupe au premier blanc), jamais vide.
	std::string objObjectName (const std::string &name, size_t index)
	{
		std::string out = name;
		for (char &c : out)
			if (isspace ((unsigned char)c))
				c = '_';
		return out.empty () ? "object_" + std::to_string (index) : out;
	}

	// Rend `name` unique dans `used` par un suffixe _2, _3...
	std::string uniqueName (const std::string &name, std::set<std::string> &used)
	{
		std::string out = name;
		for (unsigned int k = 2; !used.insert (out).second; ++k)
			out = name + "_" + std::to_string (k);
		return out;
	}
}

//
//
//
int MeshIO::export_obj (const Mesh& mesh, const char *filename, bool emitObjectGroups)
{
	return export_obj (std::vector<ObjExportObject> {{&mesh, std::string ()}}, filename, emitObjectGroups);
}

std::string MeshIO::mtlFilename (const std::string& objFilename)
{
	std::string out = objFilename;
	if (out.size () >= 3)
		out.replace (out.size () - 3, 3, "mtl");
	return out;
}

// Ecrivain commun. Un objet de nom non vide ouvre son bloc par `o <nom>` ; les
// indices de sommets et d'UV sont decales objet par objet, les materiaux de
// tous les objets vont dans le meme .mtl sous des noms rendus uniques.
int MeshIO::export_obj (const std::vector<ObjExportObject>& objects, const char *filename,
			bool emitObjectGroups, ExportReport *report)
{
	if (!filename)
		return -1;
	const auto failed = [report] (const PartFile &part) {
		if (report)
			report->error = part.failureText ();
		return -1;
	};

	// Noms : objets uniques entre eux, materiaux uniques dans le .mtl.
	std::vector<std::string> objectNames (objects.size ());
	std::vector<std::vector<std::string>> materialNames (objects.size ());
	{
		std::set<std::string> usedObjects, usedMaterials;
		for (size_t o = 0; o < objects.size (); o++)
		{
			const Mesh *m = objects[o].mesh;
			if (!objects[o].name.empty ())
				objectNames[o] = uniqueName (objObjectName (objects[o].name, o), usedObjects);
			if (!m)
				continue;
			for (unsigned int i = 0; i < m->GetNMaterials (); i++)
				materialNames[o].push_back (uniqueName (objMaterialName (m->GetMaterial (i), i), usedMaterials));
		}
	}

	unsigned long long nVertices = 0, nFaces = 0;
	bool hasMaterials = false;
	for (const ObjExportObject &object : objects)
		if (object.mesh)
		{
			nVertices += object.mesh->GetNVertices ();
			nFaces += object.mesh->GetNFaces ();
			hasMaterials = hasMaterials || object.mesh->GetNMaterials () > 0;
		}

	PartFile obj (filename, PartFile::Mode::text);
	FILE *fp = obj.file ();
	if (fp == nullptr)
		return failed (obj);

	// some comments
	fprintf (fp, "#\n");
	fprintf (fp, "# number of vertices : %llu\n", nVertices);
	fprintf (fp, "# number of faces    : %llu\n", nFaces);
	if (objects.size () > 1)
		fprintf (fp, "# number of objects  : %zu\n", objects.size ());
	fprintf (fp, "#\n");
	fprintf (fp, "\n");

	// materials
	std::string filematname;
	if (hasMaterials)
	{
		filematname = mtlFilename (filename);

		// `mtllib` doit designer le .mtl par son NOM SEUL : il est ecrit a cote du
		// .obj, et un chemin absolu ne resoudrait plus des que le couple est
		// deplace ou envoye ailleurs. Les DEUX separateurs : un chemin Windows
		// (`C:\\...\\model.obj`) n'a pas de '/'.
		const size_t sep = filematname.find_last_of ("/\\");
		fprintf (fp, "mtllib %s\n\n",
			 (sep != std::string::npos) ? filematname.c_str() + sep + 1
						    : filematname.c_str());
	}

	//
	// vertices, puis UV, de tous les objets dans l'ordre
	//
	for (const ObjExportObject &object : objects)
	{
		if (!object.mesh)
			continue;
		const Mesh &mesh = *object.mesh;
		for (unsigned int i = 0; i < mesh.GetNVertices (); i++)
			fprintf (fp, "v %f %f %f\n",
				 mesh.GetVertices ()[3*i], mesh.GetVertices ()[3*i+1], mesh.GetVertices ()[3*i+2]);
	}
	for (const ObjExportObject &object : objects)
	{
		if (!object.mesh)
			continue;
		const Mesh &mesh = *object.mesh;
		for (unsigned int i = 0; i < mesh.GetNTextureCoordinates (); i++)
			fprintf (fp, "vt %f %f\n", mesh.GetTextureCoordinates ()[2*i], mesh.GetTextureCoordinates ()[2*i+1]);
	}

	// PERTES ASSUMEES, ECRITES DANS LE FICHIER ET NON SUBIES EN SILENCE.
	//
	// Le format Wavefront n'a qu'UN jeu de coordonnees de texture (`vt`) et
	// aucun attribut de tangente : un maillage qui en porte les perd
	// integralement a l'export. Le lecteur qui reprend ce .obj ne peut pas
	// deviner qu'il manque quelque chose -- d'ou ces commentaires, au meme
	// titre que le `map_Kd` non resolu du .mtl. Un consommateur qui a besoin
	// de ces attributs doit passer par le GLB (MeshIO::export_glb_bytes), qui
	// les ecrit tous deux.
	for (const ObjExportObject &object : objects)
	{
		if (!object.mesh)
			continue;
		const Mesh &mesh = *object.mesh;
		if (!mesh.GetTextureCoordinates1 ().empty())
			fprintf (fp, "# PERTE : second jeu d'UV (%u entrees) non ecrit --"
				     " le format OBJ ne represente qu'un jeu.\n",
				 mesh.GetNTextureCoordinates1 ());
		if (mesh.GetNTangents () > 0)
			fprintf (fp, "# PERTE : tangentes par sommet (%u) non ecrites --"
				     " le format OBJ n'a pas d'attribut de tangente.\n",
				 mesh.GetNTangents ());
	}

	//
	// faces, segments ('l') et points ('p') de chaque objet ; indices 1-based
	//
	unsigned long long vertexBase = 1, uvBase = 1;
	for (size_t o = 0; o < objects.size (); o++)
	{
		if (!objects[o].mesh)
			continue;
		const Mesh &mesh = *objects[o].mesh;
		if (!objectNames[o].empty ())
			fprintf (fp, "o %s\n", objectNames[o].c_str ());

		unsigned int i_current_material = MATERIAL_NONE;
		for (unsigned int i = 0; i < mesh.GetNFaces (); i++)
		{
			// Un emplacement peut etre TROUE (cf. Mesh::RemoveFace).
			if (!mesh.FaceAt (i))
				continue;

			const unsigned int mid = (unsigned int)mesh.FaceAt (i)->GetMaterialId ();
			if (mid != MATERIAL_NONE && mid != i_current_material)
			{
				const std::string &mname = mid < materialNames[o].size ()
					? materialNames[o][mid] : objMaterialName (nullptr, mid);
				// `o` AVANT `usemtl` : c'est l'ordre attendu, la declaration d'objet
				// ouvrant le bloc auquel le materiau s'applique.
				if (emitObjectGroups)
					fprintf (fp, "o %s\n", mname.c_str());
				fprintf (fp, "usemtl %s\n", mname.c_str());
				i_current_material = mid;
			}

			fprintf (fp, "f ");
			for (unsigned int j = 0; j < (unsigned int)mesh.FaceAt (i)->GetNVertices (); j++)
			{
				fprintf (fp, "%llu", vertexBase + mesh.FaceAt (i)->GetVertex (j));
				if (mesh.FaceAt (i)->UsesTextureCoordinates () && mesh.FaceAt (i)->HasTexCoordIndices ())
					fprintf (fp, "/%llu", uvBase + mesh.FaceAt (i)->GetTexCoordIndex (j));
				fprintf (fp, " ");
			}
			fprintf (fp, "\n");
		}

		for (unsigned int i = 0; i < mesh.GetNLines(); i++)
			fprintf (fp, "l %llu %llu\n", vertexBase + mesh.GetLines ()[2*i], vertexBase + mesh.GetLines ()[2*i+1]);
		for (unsigned int i = 0; i < mesh.GetNPoints(); i++)
			fprintf (fp, "p %llu\n", vertexBase + mesh.GetPoints ()[i]);

		vertexBase += mesh.GetNVertices ();
		uvBase += mesh.GetNTextureCoordinates ();
	}

	obj.close ();

	//
	// materials
	//
	std::optional<PartFile> mtl;
	// Repertoire du .mtl : c'est LA que les noms de fichiers qu'il cite -- map_Kd --
	// sont resolus par un lecteur.
	const std::filesystem::path mtlDir = std::filesystem::path (hasMaterials ? filematname : std::string ()).parent_path ();
	if (hasMaterials)
	{
		mtl.emplace (filematname, PartFile::Mode::text);
		fp = mtl->file ();
		if (fp == nullptr)
			return failed (*mtl);

		fprintf (fp, "\n");
		fprintf (fp, "# Wavefront material file\n");
		fprintf (fp, "\n");

		for (size_t o = 0; o < objects.size (); o++)
		{
			if (!objects[o].mesh)
				continue;
			const Mesh &mesh = *objects[o].mesh;
			for (unsigned int i = 0; i < mesh.GetNMaterials (); ++i)
				if (const Material *pMaterial = mesh.GetMaterial (i))
					writeMtlMaterial (fp, pMaterial, materialNames[o][i], mtlDir);
		}

		mtl->close ();
	}

	// Les deux temporaires sont ecrits et les deux destinations controlees AVANT le
	// premier renommage. Cas residuel : le .mtl a pris sa place et le renommage du .obj
	// echoue, un autre programme l'ayant ouvert entre-temps. L'ancien .obj est alors
	// intact, mais a cote du nouveau .mtl.
	if (mtl)
		mtl->checkTarget ();
	obj.checkTarget ();
	if (mtl && !obj.why ())
		mtl->replace ();
	if (mtl && mtl->why ())
		return failed (*mtl);
	obj.replace ();
	if (obj.why ())
		return failed (obj);

	if (report)
		reportObjLosses (objects, mtlDir, *report);
	return 0;
}

// ===========================================================================
//  OBJ + MTL dans une seule archive ZIP
// ===========================================================================
//
// export_obj ecrit par NOM DE FICHIER (fprintf sur un FILE*) sur ~180 lignes.
// Plutot que de le reecrire en generateur de chaine -- gros diff, risque de
// divergence entre deux ecrivains -- on le laisse produire ses deux fichiers dans
// un repertoire temporaire, puis on les relit et on les zippe. Un seul ecrivain,
// donc un seul comportement a maintenir et a tester.
//
// Ce repertoire temporaire est PRIVE et cree pour la duree du seul export : voir
// makePrivateTempDir ci-dessous pour ce que coutait la version precedente, qui
// ecrivait un nom previsible directement dans le repertoire partage.
//
// Sous Emscripten, temp_directory_path() est /tmp en MEMFS : le detour ne touche
// aucun disque.

namespace {

// Lit un fichier entier en octets. Chaine vide si absent.
std::string slurpFile (const std::string& path)
{
	FILE *fp = fopen (path.c_str(), "rb");
	if (!fp)
		return std::string();
	std::string out;
	char buf[8192];
	size_t n;
	while ((n = fread (buf, 1, sizeof(buf), fp)) > 0)
		out.append (buf, n);
	fclose (fp);
	return out;
}

// Radical d'un chemin : ni repertoire, ni extension. "a/b/foo.zip" -> "foo".
std::string stemOf (const std::string& path)
{
	size_t start = path.find_last_of ("/\\");
	start = (start == std::string::npos) ? 0 : start + 1;
	size_t dot = path.find_last_of ('.');
	if (dot == std::string::npos || dot < start)
		dot = path.size();
	return path.substr (start, dot - start);
}

// Cree un repertoire temporaire PRIVE. Chemin vide en cas d'echec.
//
// Le detour par le disque ecrivait un chemin PREVISIBLE dans un repertoire
// PARTAGE (/tmp/model.obj : le radical vient d'un defaut fixe ou du nom de
// l'archive). Trois problemes, du plus grave au plus benin :
//
//   - un tiers pouvait deposer ce nom EN LIEN SYMBOLIQUE avant nous ; export_obj
//     ouvre en fopen(..., "w"), suivait le lien et TRONQUAIT sa cible ;
//   - le maillage restait lisible par tous les comptes de la machine ;
//   - deux exports simultanes du meme radical s'ecrasaient.
//
// D'ou un sous-repertoire au nom imprevisible. Le point porteur n'est PAS le hasard
// du nom mais le fait que create_directory ne renvoie true que s'il a REELLEMENT
// cree le repertoire : mkdir echoue avec EEXIST si le nom existe deja, lien
// symbolique compris, donc une creation reussie prouve que personne n'avait prepare
// le terrain. Le repertoire nous appartient : les noms a l'interieur peuvent
// redevenir lisibles.
std::filesystem::path makePrivateTempDir ()
{
	std::error_code ec;
	const std::filesystem::path base = std::filesystem::temp_directory_path (ec);
	if (ec)
		return std::filesystem::path();

	// Le compteur garantit a lui seul l'unicite DANS le processus, meme si
	// random_device s'avere faible (cas d'une implementation degradee sous
	// Emscripten) ; le hasard couvre la concurrence ENTRE processus.
	static std::atomic<unsigned long long> counter{0};
	std::random_device rd;

	for (int attempt = 0; attempt < 8; ++attempt)
	{
		const unsigned long long bits =
			((unsigned long long)rd() << 32) | (unsigned long long)rd();
		std::ostringstream name;
		name << "cg_obj_" << std::hex << bits << '_'
		     << counter.fetch_add (1, std::memory_order_relaxed);

		const std::filesystem::path dir = base / name.str();
		if (std::filesystem::create_directory (dir, ec) && !ec)
		{
			// Proprietaire seul (0700) : sans effet utile sous Windows et en
			// MEMFS, mais c'est ce qui ferme la lecture par les autres comptes
			// la ou /tmp est reellement partage.
			std::filesystem::permissions (dir, std::filesystem::perms::owner_all,
						      std::filesystem::perm_options::replace, ec);
			return dir;
		}
	}
	return std::filesystem::path();
}

// Le repertoire doit disparaitre par TOUS les chemins de sortie. Les deux
// std::remove qui suffisaient avant etaient sautes par le retour anticipe de
// l'echec d'export_obj : chaque echec laissait un repertoire derriere lui.
struct TempDirGuard
{
	std::filesystem::path dir;

	~TempDirGuard ()
	{
		if (dir.empty())
			return;
		std::error_code ec;
		std::filesystem::remove_all (dir, ec);
	}
};

// Radical d'entree, ramene a un nom de fichier sur.
//
// Seul le DERNIER composant est retenu : les points d'entree sont publics, et un
// basename tel que "../evade" ecrirait hors du repertoire prive ouvert plus bas.
// Un radical vide donnerait des entrees nommees ".obj", d'ou le defaut.
std::string safeStem (const std::string& basename)
{
	std::string stem = std::filesystem::path(basename).filename().string();
	if (stem.empty() || stem == "." || stem == "..")
		stem = "model";
	return stem;
}

// Le couple OBJ+MTL, en memoire. `mtl` est vide quand le maillage ne porte aucun
// materiau : export_obj n'ecrit alors pas de compagnon, et l'OBJ ne contient pas
// de ligne mtllib.
struct ObjPairBytes
{
	std::string obj;
	std::string mtl;
};

// Fait ecrire export_obj dans un repertoire temporaire PRIVE, puis relit les
// deux fichiers. Rend false si rien n'a pu etre ecrit.
bool exportObjPairToMemory (const Mesh& mesh, const std::string& stem,
			    bool emitObjectGroups, ObjPairBytes& out)
{
	TempDirGuard tmp{ makePrivateTempDir() };
	if (tmp.dir.empty())
		return false;

	const std::string objPath = (tmp.dir / (stem + ".obj")).string();
	const std::string mtlPath = (tmp.dir / (stem + ".mtl")).string();

	if (MeshIO::export_obj (mesh, objPath.c_str(), emitObjectGroups) != 0)
		return false;

	out.obj = slurpFile (objPath);
	out.mtl = slurpFile (mtlPath);
	// Nettoyage : TempDirGuard emporte les fichiers avec le repertoire.
	return !out.obj.empty();
}

} // namespace

std::string MeshIO::export_obj_bytes (const Mesh& mesh, const std::string& basename,
				      bool emitObjectGroups)
{
	ObjPairBytes pair;
	if (!exportObjPairToMemory (mesh, safeStem (basename), emitObjectGroups, pair))
		return std::string();
	return pair.obj;
}

std::string MeshIO::export_obj_zip_bytes (const Mesh& mesh, const std::string& basename,
					  bool emitObjectGroups)
{
	const std::string stem = safeStem (basename);

	ObjPairBytes pair;
	if (!exportObjPairToMemory (mesh, stem, emitObjectGroups, pair))
		return std::string();

	std::vector<ZipManager::Entry> entries;
	entries.push_back ({ stem + ".obj", pair.obj });
	if (!pair.mtl.empty())
		entries.push_back ({ stem + ".mtl", pair.mtl });

	return ZipManager::BuildStored (entries);
}

int MeshIO::export_obj_zip (const Mesh& mesh, const char *filename, bool emitObjectGroups)
{
	if (!filename)
		return -1;
	// Les entrees internes prennent le radical de l'archive : foo.zip contient
	// foo.obj et foo.mtl, donc `mtllib foo.mtl` resout apres extraction.
	const std::string bytes = export_obj_zip_bytes (mesh, stemOf (filename), emitObjectGroups);
	if (bytes.empty())
		return -1;

	FILE *fp = fopen (filename, "wb");
	if (!fp)
		return -1;
	const size_t written = fwrite (bytes.data(), 1, bytes.size(), fp);
	fclose (fp);
	return (written == bytes.size()) ? 0 : -1;
}
