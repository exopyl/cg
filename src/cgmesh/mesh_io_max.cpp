// ============================================================================
//  3ds Max (.max) import -- PARTIEL : Editable Poly + materiau Standard
// ============================================================================
//
// Deux points d'entree (mesh_io.h), comme pour le FBX :
//
//   * MeshIO::import_max_parts : un Mesh par noeud portant un Editable Poly.
//     C'est ce que sert VMeshesIO::load ;
//   * MeshIO::import_max : tous ces noeuds fusionnes en un seul Mesh. C'est ce
//     que sert Mesh::load (natif).
//
// Il n'existe ni specification publique ni bibliotheque libre de reference :
// ce lecteur a ete ecrit a partir de l'OBSERVATION de fichiers .max (format de
// donnees, aucun code ni SDK Autodesk). Il ne lit que ce qui est STOCKE tel
// quel dans le fichier ; ce que 3ds Max recalcule a l'ouverture est hors de
// portee. Couvert / non couvert :
//
//   lu       : Editable Poly (sommets, polygones triangules), nom du noeud,
//              materiau Standard (nom + couleur diffuse du shader Blinn/Phong) ;
//   SIGNALE  : tout noeud dont l'objet n'est pas un Editable Poly (primitives,
//              objets a MODIFICATEURS, Editable Mesh...) est IGNORE avec un
//              message sur stderr -- jamais remplace en silence par sa forme de
//              base ; idem pour une transformation non identite (non appliquee)
//              et un materiau autre que Standard (gris par defaut) ;
//   absent   : textures et UV, Multi/Sub-Object (ID de materiau par face
//              ignore), unites systeme (les coordonnees sont reprises telles
//              quelles, 1 unite Max = 1 mm du depot), animation.
//
// Valide sur un seul fichier reel (3ds Max 2018, un Editable Poly, un Standard)
// et sur des fichiers synthetiques (test/data/max/). Voir test/tu_cgmesh_io_max.cpp.
//
// ---------- Conteneur ---------------------------------------------------------
//
// Un .max est un Compound File Binary (OLE2, [MS-CFB]). Flux utilises :
//   ClassDirectory3 : table des classes (ClassID, SuperClassID, nom) ;
//   Scene           : un bloc conteneur 0x2023 dont chaque enfant est un OBJET
//                     de la scene ; l'id du bloc enfant est l'index de sa
//                     classe dans ClassDirectory3, son rang est son index objet.
//
// Bloc : u16 id, u32 taille (en-tete compris, bit 31 = conteneur) ; une taille
// nulle annonce un u64 (bit 63 = conteneur), en-tete de 14 octets.
//
// Les classes sont reconnues par (ClassID, SuperClassID), jamais par leur nom :
// celui-ci vient des greffons et peut etre traduit.
// ============================================================================

#include "mesh_io.h"
#include "mesh.h"
#include "material.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

// ---------- Lecture bornee ----------------------------------------------------

bool rd16 (const std::vector<uint8_t>& b, size_t off, uint16_t& v)
{
	if (off > b.size () || b.size () - off < 2)
		return false;
	v = (uint16_t)(b[off] | (b[off + 1] << 8));
	return true;
}

bool rd32 (const uint8_t* p, size_t size, size_t off, uint32_t& v)
{
	if (off > size || size - off < 4)
		return false;
	v = (uint32_t)p[off] | ((uint32_t)p[off + 1] << 8) | ((uint32_t)p[off + 2] << 16) | ((uint32_t)p[off + 3] << 24);
	return true;
}

bool rd32 (const std::vector<uint8_t>& b, size_t off, uint32_t& v)
{
	return rd32 (b.data (), b.size (), off, v);
}

bool rd64 (const uint8_t* p, size_t size, size_t off, uint64_t& v)
{
	uint32_t lo, hi;
	if (!rd32 (p, size, off, lo) || !rd32 (p, size, off + 4, hi))
		return false;
	v = ((uint64_t)hi << 32) | lo;
	return true;
}

float asFloat (uint32_t u)
{
	float f;
	std::memcpy (&f, &u, 4);
	return f;
}

// ---------- Compound File Binary ----------------------------------------------

class CompoundFile
{
public:
	bool open (const char* filename, std::string& err)
	{
		std::ifstream in (filename, std::ios::binary);
		if (!in)
		{
			err = "cannot open file";
			return false;
		}
		data_.assign (std::istreambuf_iterator<char> (in), std::istreambuf_iterator<char> ());

		static const uint8_t kSig[8] = { 0xD0, 0xCF, 0x11, 0xE0, 0xA1, 0xB1, 0x1A, 0xE1 };
		if (data_.size () < 512 || std::memcmp (data_.data (), kSig, 8) != 0)
		{
			err = "not a Compound File (OLE2) container";
			return false;
		}
		uint16_t sshift, mshift;
		rd16 (data_, 0x1E, sshift);
		rd16 (data_, 0x20, mshift);
		if ((sshift != 9 && sshift != 12) || mshift != 6)
		{
			err = "unsupported sector size";
			return false;
		}
		ssz_ = (size_t)1 << sshift;
		mssz_ = (size_t)1 << mshift;

		uint32_t nFat, firstDir, cutoff, firstMiniFat, nMiniFat, firstDifat, nDifat;
		rd32 (data_, 0x2C, nFat);
		rd32 (data_, 0x30, firstDir);
		rd32 (data_, 0x38, cutoff);
		rd32 (data_, 0x3C, firstMiniFat);
		rd32 (data_, 0x40, nMiniFat);
		rd32 (data_, 0x44, firstDifat);
		rd32 (data_, 0x48, nDifat);
		cutoff_ = cutoff;

		// DIFAT : 109 entrees dans l'en-tete, puis une chaine de secteurs.
		std::vector<uint32_t> fatSectors;
		for (size_t i = 0; i < 109; ++i)
		{
			uint32_t s;
			rd32 (data_, 0x4C + 4 * i, s);
			if (s < kMaxRegSect)
				fatSectors.push_back (s);
		}
		uint32_t s = firstDifat;
		for (uint32_t k = 0; k < nDifat && s < kMaxRegSect; ++k)
		{
			const size_t base = offsetOf (s);
			const size_t perSector = ssz_ / 4;
			for (size_t i = 0; i + 1 < perSector; ++i)
			{
				uint32_t v;
				if (!rd32 (data_, base + 4 * i, v))
				{
					err = "truncated DIFAT";
					return false;
				}
				if (v < kMaxRegSect)
					fatSectors.push_back (v);
			}
			if (!rd32 (data_, base + ssz_ - 4, s))
			{
				err = "truncated DIFAT";
				return false;
			}
		}
		if (fatSectors.size () > nFat)
			fatSectors.resize (nFat);

		for (uint32_t fs : fatSectors)
		{
			const size_t base = offsetOf (fs);
			for (size_t i = 0; i < ssz_ / 4; ++i)
			{
				uint32_t v;
				if (!rd32 (data_, base + 4 * i, v))
				{
					err = "truncated FAT";
					return false;
				}
				fat_.push_back (v);
			}
		}

		std::vector<uint8_t> dir;
		if (!chain (fat_, firstDir, dir, err))
			return false;
		for (size_t off = 0; off + 128 <= dir.size (); off += 128)
		{
			Entry e;
			uint16_t nameLen;
			rd16 (dir, off + 0x40, nameLen);
			for (size_t i = 0; i + 2 < nameLen && i < 64; i += 2)
				e.name.push_back ((char16_t)(dir[off + i] | (dir[off + i + 1] << 8)));
			e.type = dir[off + 0x42];
			rd32 (dir, off + 0x44, e.left);
			rd32 (dir, off + 0x48, e.right);
			rd32 (dir, off + 0x4C, e.child);
			rd32 (dir, off + 0x74, e.start);
			uint64_t size;
			rd64 (dir.data (), dir.size (), off + 0x78, size);
			e.size = ssz_ == 512 ? (size & 0xFFFFFFFFu) : size;
			entries_.push_back (e);
		}
		if (entries_.empty () || entries_[0].type != 5)
		{
			err = "missing root entry";
			return false;
		}

		if (nMiniFat > 0)
		{
			std::vector<uint8_t> mf;
			if (!chain (fat_, firstMiniFat, mf, err))
				return false;
			miniFat_.resize (mf.size () / 4);
			for (size_t i = 0; i < miniFat_.size (); ++i)
				rd32 (mf, 4 * i, miniFat_[i]);
		}
		if (entries_[0].size > 0)
		{
			if (!chain (fat_, entries_[0].start, miniStream_, err))
				return false;
			if (miniStream_.size () > entries_[0].size)
				miniStream_.resize ((size_t)entries_[0].size);
		}
		return true;
	}

	// Flux de premier niveau, par nom (ASCII).
	bool read (const char* name, std::vector<uint8_t>& out, std::string& err) const
	{
		const Entry* e = findChild (entries_[0].child, name, 0);
		if (!e || e->type != 2)
		{
			err = std::string ("missing stream ") + name;
			return false;
		}
		bool ok;
		if (e->size < cutoff_)
			ok = miniChain (e->start, out, err);
		else
			ok = chain (fat_, e->start, out, err);
		if (!ok)
			return false;
		if (out.size () < e->size)
		{
			err = std::string ("truncated stream ") + name;
			return false;
		}
		out.resize ((size_t)e->size);
		return true;
	}

private:
	static constexpr uint32_t kMaxRegSect = 0xFFFFFFFAu;
	static constexpr uint32_t kNone       = 0xFFFFFFFFu;

	struct Entry
	{
		std::u16string name;
		uint8_t type = 0;
		uint32_t left = kNone, right = kNone, child = kNone, start = 0;
		uint64_t size = 0;
	};

	size_t offsetOf (uint32_t sector) const
	{
		return ((size_t)sector + 1) * ssz_;
	}

	bool chain (const std::vector<uint32_t>& fat, uint32_t s, std::vector<uint8_t>& out, std::string& err) const
	{
		out.clear ();
		size_t guard = 0;
		while (s < kMaxRegSect)
		{
			const size_t off = offsetOf (s);
			if (s >= fat.size () || off > data_.size () || ++guard > fat.size ())
			{
				err = "corrupt sector chain";
				return false;
			}
			const size_t n = std::min (ssz_, data_.size () - off);
			out.insert (out.end (), data_.begin () + off, data_.begin () + off + n);
			s = fat[s];
		}
		return true;
	}

	bool miniChain (uint32_t s, std::vector<uint8_t>& out, std::string& err) const
	{
		out.clear ();
		size_t guard = 0;
		while (s < kMaxRegSect)
		{
			const size_t off = (size_t)s * mssz_;
			if (s >= miniFat_.size () || off + mssz_ > miniStream_.size () || ++guard > miniFat_.size ())
			{
				err = "corrupt mini sector chain";
				return false;
			}
			out.insert (out.end (), miniStream_.begin () + off, miniStream_.begin () + off + mssz_);
			s = miniFat_[s];
		}
		return true;
	}

	// Parcours de l'arbre rouge-noir des freres (gauche / droite).
	const Entry* findChild (uint32_t idx, const char* name, int depth) const
	{
		if (idx >= entries_.size () || depth > 64)
			return nullptr;
		const Entry& e = entries_[idx];
		bool same = e.name.size () == std::strlen (name);
		for (size_t i = 0; same && i < e.name.size (); ++i)
			same = e.name[i] == (char16_t)(unsigned char)name[i];
		if (same)
			return &e;
		if (const Entry* l = findChild (e.left, name, depth + 1))
			return l;
		return findChild (e.right, name, depth + 1);
	}

	std::vector<uint8_t> data_;
	size_t ssz_ = 512, mssz_ = 64;
	uint32_t cutoff_ = 4096;
	std::vector<uint32_t> fat_, miniFat_;
	std::vector<uint8_t> miniStream_;
	std::vector<Entry> entries_;
};

// ---------- Blocs ---------------------------------------------------------------

struct Chunk
{
	uint16_t id = 0;
	bool container = false;
	const uint8_t* data = nullptr;   // charge utile (feuille), dans le flux
	size_t size = 0;
	std::vector<Chunk> children;

	const Chunk* find (uint16_t cid) const
	{
		for (const Chunk& c : children)
			if (c.id == cid)
				return &c;
		return nullptr;
	}
	bool u32 (size_t off, uint32_t& v) const { return rd32 (data, size, off, v); }
};

bool parseChunks (const uint8_t* p, size_t size, std::vector<Chunk>& out, int depth)
{
	if (depth > 64)
		return false;
	size_t off = 0;
	while (off < size)
	{
		if (size - off < 6)
			return false;
		Chunk c;
		c.id = (uint16_t)(p[off] | (p[off + 1] << 8));
		uint32_t sz32;
		rd32 (p, size, off + 2, sz32);
		uint64_t sz;
		size_t hdr = 6;
		if (sz32 == 0)
		{
			if (!rd64 (p, size, off + 6, sz))
				return false;
			hdr = 14;
			c.container = (sz >> 63) != 0;
			sz &= ~(1ull << 63);
		}
		else
		{
			c.container = (sz32 & 0x80000000u) != 0;
			sz = sz32 & 0x7FFFFFFFu;
		}
		if (sz < hdr || sz > size - off)
			return false;
		if (c.container)
		{
			if (!parseChunks (p + off + hdr, (size_t)sz - hdr, c.children, depth + 1))
				return false;
		}
		else
		{
			c.data = p + off + hdr;
			c.size = (size_t)sz - hdr;
		}
		out.push_back (std::move (c));
		off += (size_t)sz;
	}
	return true;
}

std::string utf16ToUtf8 (const Chunk* c)
{
	std::string s;
	if (!c || c->container)
		return s;
	for (size_t i = 0; i + 1 < c->size; i += 2)
	{
		uint32_t u = c->data[i] | (c->data[i + 1] << 8);
		if (u == 0)
			break;
		if (u >= 0xD800 && u < 0xDC00 && i + 3 < c->size)
		{
			const uint32_t lo = c->data[i + 2] | (c->data[i + 3] << 8);
			if (lo >= 0xDC00 && lo < 0xE000)
			{
				u = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00);
				i += 2;
			}
		}
		if (u < 0x80)
			s += (char)u;
		else if (u < 0x800)
		{
			s += (char)(0xC0 | (u >> 6));
			s += (char)(0x80 | (u & 0x3F));
		}
		else if (u < 0x10000)
		{
			s += (char)(0xE0 | (u >> 12));
			s += (char)(0x80 | ((u >> 6) & 0x3F));
			s += (char)(0x80 | (u & 0x3F));
		}
		else
		{
			s += (char)(0xF0 | (u >> 18));
			s += (char)(0x80 | ((u >> 12) & 0x3F));
			s += (char)(0x80 | ((u >> 6) & 0x3F));
			s += (char)(0x80 | (u & 0x3F));
		}
	}
	return s;
}

// ---------- Classes reconnues ---------------------------------------------------

struct ClassKey
{
	uint32_t a = 0, b = 0, super = 0;
	std::string name;
	bool is (uint32_t ca, uint32_t cb, uint32_t sc) const { return a == ca && b == cb && super == sc; }
};

constexpr uint32_t kSuperNode     = 0x0001;
constexpr uint32_t kSuperGeom     = 0x0010;
constexpr uint32_t kSuperMaterial = 0x0C00;
constexpr uint32_t kSuperShader   = 0x10B0;
constexpr uint32_t kSuperPB2      = 0x0082;

bool isNode (const ClassKey& k)         { return k.is (1, 0, kSuperNode); }
bool isEditablePoly (const ClassKey& k) { return k.is (0x1BF8338D, 0x192F6098, kSuperGeom); }
bool isStandardMtl (const ClassKey& k)  { return k.is (2, 0, kSuperMaterial); }

// Objet de la scene : bloc + classe.
struct Scene
{
	std::vector<uint8_t> stream;          // possede les octets pointes par les blocs
	std::vector<Chunk> objects;
	std::vector<ClassKey> classes;

	const ClassKey* classOf (size_t i) const
	{
		if (i >= objects.size () || objects[i].id >= classes.size ())
			return nullptr;
		return &classes[objects[i].id];
	}
	const Chunk* object (int64_t i) const
	{
		return i >= 0 && (size_t)i < objects.size () ? &objects[(size_t)i] : nullptr;
	}
};

// Liste de references 0x2034 : index d'objet par emplacement (-1 = vide).
std::vector<int32_t> refList (const Chunk& o)
{
	std::vector<int32_t> r;
	if (const Chunk* c = o.find (0x2034))
		for (size_t off = 0; off + 4 <= c->size; off += 4)
		{
			uint32_t v;
			c->u32 (off, v);
			r.push_back ((int32_t)v);
		}
	return r;
}

// Liste de references creuse 0x2035 : [nb emplacements, (emplacement, index)...].
std::map<uint32_t, int32_t> refMap (const Chunk& o)
{
	std::map<uint32_t, int32_t> r;
	if (const Chunk* c = o.find (0x2035))
		for (size_t off = 4; off + 8 <= c->size; off += 8)
		{
			uint32_t slot, idx;
			c->u32 (off, slot);
			c->u32 (off + 4, idx);
			r[slot] = (int32_t)idx;
		}
	return r;
}

bool loadScene (const char* filename, Scene& scene, std::string& err)
{
	CompoundFile cf;
	if (!cf.open (filename, err))
		return false;

	std::vector<uint8_t> dir;
	if (!cf.read ("ClassDirectory3", dir, err))
		return false;
	std::vector<Chunk> entries;
	if (!parseChunks (dir.data (), dir.size (), entries, 0))
	{
		err = "corrupt ClassDirectory3";
		return false;
	}
	for (const Chunk& e : entries)
	{
		ClassKey k;
		const Chunk* hdr = e.find (0x2060);
		uint32_t dll;
		if (!hdr || !hdr->u32 (0, dll) || !hdr->u32 (4, k.a) || !hdr->u32 (8, k.b) || !hdr->u32 (12, k.super))
		{
			err = "corrupt class entry";
			return false;
		}
		k.name = utf16ToUtf8 (e.find (0x2042));
		scene.classes.push_back (k);
	}

	if (!cf.read ("Scene", scene.stream, err))
		return false;
	std::vector<Chunk> top;
	if (!parseChunks (scene.stream.data (), scene.stream.size (), top, 0) || top.size () != 1
	    || top[0].id != 0x2023 || !top[0].container)
	{
		// Certaines versions compressent le flux Scene : non gere.
		err = "unsupported or compressed Scene stream";
		return false;
	}
	scene.objects = std::move (top[0].children);
	return true;
}

// ---------- Editable Poly --------------------------------------------------------

// Polygone triangule par ses diagonales (indices LOCAUX, par paires) : chaque
// diagonale coupe le sous-polygone qui contient ses deux extremites. A defaut
// (pas de diagonales, ou incoherentes), eventail depuis le premier coin.
void triangulate (const std::vector<uint32_t>& poly, const std::vector<uint32_t>& diag,
                  std::vector<uint32_t>& tris)
{
	const size_t k = poly.size ();
	std::vector<std::vector<uint32_t>> pieces (1);
	for (uint32_t i = 0; i < k; ++i)
		pieces[0].push_back (i);

	for (size_t d = 0; d + 1 < diag.size (); d += 2)
	{
		const uint32_t a = diag[d], b = diag[d + 1];
		for (size_t p = 0; p < pieces.size (); ++p)
		{
			std::vector<uint32_t>& piece = pieces[p];
			size_t ia = piece.size (), ib = piece.size ();
			for (size_t i = 0; i < piece.size (); ++i)
			{
				if (piece[i] == a) ia = i;
				if (piece[i] == b) ib = i;
			}
			if (ia == piece.size () || ib == piece.size ())
				continue;
			if (ia > ib)
				std::swap (ia, ib);
			if (ib - ia < 2 || (ia == 0 && ib == piece.size () - 1))
				break;   // cote, pas diagonale : ignoree
			std::vector<uint32_t> first (piece.begin () + ia, piece.begin () + ib + 1);
			std::vector<uint32_t> second (piece.begin (), piece.begin () + ia + 1);
			second.insert (second.end (), piece.begin () + ib, piece.end ());
			piece = std::move (first);
			pieces.push_back (std::move (second));
			break;
		}
	}
	for (const auto& piece : pieces)
		for (size_t i = 1; i + 1 < piece.size (); ++i)
		{
			tris.push_back (poly[piece[0]]);
			tris.push_back (poly[piece[i]]);
			tris.push_back (poly[piece[i + 1]]);
		}
}

struct Part
{
	std::string name;
	std::vector<float> positions;
	std::vector<unsigned int> corners;
	std::unique_ptr<Material> material;
};

bool readEditablePoly (const Chunk& obj, Part& part, std::string& err)
{
	const Chunk* geo = obj.find (0x08FE);
	const Chunk* vc  = geo ? geo->find (0x0100) : nullptr;
	const Chunk* fc  = geo ? geo->find (0x011A) : nullptr;
	if (!vc || !fc || vc->container || fc->container)
	{
		err = "Editable Poly without vertex / face data";
		return false;
	}

	// Sommets : u32 n, puis n x { u32 drapeaux, 3 x f32 }.
	uint32_t nv;
	if (!vc->u32 (0, nv) || (uint64_t)nv * 16 + 4 > vc->size)
	{
		err = "truncated vertex list";
		return false;
	}
	part.positions.resize ((size_t)nv * 3);
	for (size_t i = 0; i < nv; ++i)
		for (size_t c = 0; c < 3; ++c)
		{
			uint32_t u;
			vc->u32 (4 + 16 * i + 4 + 4 * c, u);
			part.positions[3 * i + c] = asFloat (u);
		}

	// Polygones : u32 n, puis { u32 k, k x u32 sommets, u16 drapeaux,
	//   [0x01 : u32] [0x08 : u16 ID materiau] [0x10 : u32 groupes de lissage]
	//   [0x20 : 2(k-3) x u32 diagonales] }.
	uint32_t nf;
	if (!fc->u32 (0, nf))
	{
		err = "truncated face list";
		return false;
	}
	size_t off = 4;
	std::vector<uint32_t> poly, diag;
	part.corners.reserve ((size_t)nf * 3);
	for (uint32_t f = 0; f < nf; ++f)
	{
		uint32_t k;
		if (!fc->u32 (off, k) || k > (fc->size - off) / 4)
		{
			err = "truncated face list";
			return false;
		}
		off += 4;
		poly.resize (k);
		for (uint32_t i = 0; i < k; ++i)
		{
			fc->u32 (off, poly[i]);
			off += 4;
			if (poly[i] >= nv)
			{
				err = "vertex index out of range";
				return false;
			}
		}
		if (off + 2 > fc->size)
		{
			err = "truncated face list";
			return false;
		}
		const uint16_t flags = (uint16_t)(fc->data[off] | (fc->data[off + 1] << 8));
		off += 2;
		if (flags & ~0x39u)
		{
			// Un drapeau inconnu porte une charge de taille inconnue : la suite
			// de la liste n'est plus lisible.
			char buf[64];
			std::snprintf (buf, sizeof (buf), "unknown face flags 0x%x", flags);
			err = buf;
			return false;
		}
		if (flags & 0x01) off += 4;
		if (flags & 0x08) off += 2;
		if (flags & 0x10) off += 4;
		diag.clear ();
		if ((flags & 0x20) && k > 3)
		{
			const size_t nd = 2 * ((size_t)k - 3);
			if (off > fc->size || (fc->size - off) / 4 < nd)
			{
				err = "truncated face list";
				return false;
			}
			diag.resize (nd);
			for (size_t i = 0; i < nd; ++i)
			{
				fc->u32 (off, diag[i]);
				off += 4;
				if (diag[i] >= k)
					diag[i] = 0;   // incoherent : diagonale neutralisee
			}
		}
		if (off > fc->size)
		{
			err = "truncated face list";
			return false;
		}
		if (k >= 3)
			triangulate (poly, diag, part.corners);
	}
	if (part.corners.empty ())
	{
		err = "Editable Poly without polygons";
		return false;
	}
	return true;
}

// ---------- Transformations ------------------------------------------------------

bool isZero (float v) { return std::fabs (v) < 1e-6f; }

// La transformation n'est PAS appliquee : on verifie seulement qu'elle est
// l'identite, et on le signale sinon. Sont regardes : le decalage d'objet du
// noeud (0x096a position, 0x096b quaternion, 0x096c echelle) et les valeurs
// constantes des controleurs du PRS (Bezier Float 0x2501, Bezier Scale 0x2505).
bool chunkIsIdentityFloats (const Chunk* c, const std::vector<float>& expect)
{
	if (!c || c->container || c->size < 4 * expect.size ())
		return true;   // absent : rien a redire
	for (size_t i = 0; i < expect.size (); ++i)
	{
		uint32_t u;
		c->u32 (4 * i, u);
		if (!isZero (asFloat (u) - expect[i]))
			return false;
	}
	return true;
}

bool controllerIsIdentity (const Scene& scene, int32_t idx, int depth)
{
	const Chunk* o = scene.object (idx);
	if (!o || depth > 8)
		return true;
	// Bezier Float : valeur dans 0x7127 / 0x2501.
	if (const Chunk* k = o->find (0x7127))
		if (!chunkIsIdentityFloats (k->find (0x2501), { 0.f }))
			return false;
	// Bezier Scale : 3 facteurs + quaternion d'axe.
	if (!chunkIsIdentityFloats (o->find (0x2505), { 1.f, 1.f, 1.f }))
		return false;
	for (int32_t r : refList (*o))
		if (r >= 0 && !controllerIsIdentity (scene, r, depth + 1))
			return false;
	for (const auto& r : refMap (*o))
		if (r.second >= 0 && !controllerIsIdentity (scene, r.second, depth + 1))
			return false;
	return true;
}

bool nodeTransformIsIdentity (const Scene& scene, const Chunk& node)
{
	if (!chunkIsIdentityFloats (node.find (0x096A), { 0.f, 0.f, 0.f })
	    || !chunkIsIdentityFloats (node.find (0x096B), { 0.f, 0.f, 0.f, 1.f })
	    || !chunkIsIdentityFloats (node.find (0x096C), { 1.f, 1.f, 1.f }))
		return false;
	const auto refs = refMap (node);
	const auto tm = refs.find (0);
	return tm == refs.end () || controllerIsIdentity (scene, tm->second, 0);
}

// ---------- Materiaux --------------------------------------------------------------

// Couleur d'un ParamBlock2 : bloc 0x100e de 27 octets, u16 index de parametre,
// couleur 3 x f32 a l'offset 15.
bool pb2Color (const Chunk& pb, uint16_t param, float rgb[3])
{
	for (const Chunk& c : pb.children)
	{
		if (c.id != 0x100E || c.container || c.size != 27)
			continue;
		if ((uint16_t)(c.data[0] | (c.data[1] << 8)) != param)
			continue;
		for (int i = 0; i < 3; ++i)
		{
			uint32_t u;
			c.u32 (15 + 4 * i, u);
			rgb[i] = asFloat (u);
		}
		return true;
	}
	return false;
}

float clamp01 (float v)
{
	return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
}

std::unique_ptr<Material> convertMaterial (const Scene& scene, int32_t idx, const std::string& nodeName)
{
	auto m = std::make_unique<MaterialColorExt> ();
	float d[3] = { 0.8f, 0.8f, 0.8f };
	std::string name = "max_material";

	const Chunk* mtl = scene.object (idx);
	const ClassKey* k = idx >= 0 ? scene.classOf ((size_t)idx) : nullptr;
	if (mtl && k && isStandardMtl (*k))
	{
		if (const Chunk* base = mtl->find (0x4000))
		{
			const std::string n = utf16ToUtf8 (base->find (0x4001));
			if (!n.empty ())
				name = n;
		}
		// Standard : reference 2 = shader (Blinn, Phong...), dont la reference 0
		// est le ParamBlock2 des couleurs (0 ambiante, 1 diffuse, 2 speculaire).
		const auto refs = refList (*mtl);
		const int32_t shader = refs.size () > 2 ? refs[2] : -1;
		const ClassKey* sk = shader >= 0 ? scene.classOf ((size_t)shader) : nullptr;
		bool ok = false;
		if (sk && sk->super == kSuperShader)
		{
			const auto srefs = refList (*scene.object (shader));
			const int32_t pb = srefs.empty () ? -1 : srefs[0];
			const ClassKey* pk = pb >= 0 ? scene.classOf ((size_t)pb) : nullptr;
			if (pk && pk->super == kSuperPB2)
				ok = pb2Color (*scene.object (pb), 1, d);
		}
		if (!ok)
			std::fprintf (stderr, "MeshIO::import_max: material \"%s\" of node \"%s\": diffuse colour not found, grey used\n",
			              name.c_str (), nodeName.c_str ());
	}
	else if (mtl && k)
	{
		std::fprintf (stderr, "MeshIO::import_max: material class \"%s\" of node \"%s\" not supported, grey used\n",
		              k->name.c_str (), nodeName.c_str ());
	}

	m->SetName (name);
	m->SetAmbient (0.2f * clamp01 (d[0]), 0.2f * clamp01 (d[1]), 0.2f * clamp01 (d[2]), 1.f);
	m->SetDiffuse (clamp01 (d[0]), clamp01 (d[1]), clamp01 (d[2]), 1.f);
	// Brillance du Blinn non decodee : pas de speculaire (cf. import_fbx).
	m->SetSpecular (0.f, 0.f, 0.f, 1.f);
	m->SetShininess (0.f);
	return m;
}

// ---------- Scene -> pieces ----------------------------------------------------------

bool readParts (const char* filename, std::vector<Part>& parts, const char* caller)
{
	if (!filename)
		return false;
	Scene scene;
	std::string err;
	if (!loadScene (filename, scene, err))
	{
		std::fprintf (stderr, "%s: %s: %s\n", caller, filename, err.c_str ());
		return false;
	}

	for (size_t i = 0; i < scene.objects.size (); ++i)
	{
		const ClassKey* k = scene.classOf (i);
		if (!k || !isNode (*k))
			continue;
		const Chunk& node = scene.objects[i];
		const std::string name = utf16ToUtf8 (node.find (0x0962));
		const auto refs = refMap (node);

		// Emplacement 1 : l'objet (absent sur le noeud racine).
		const auto obj = refs.find (1);
		if (obj == refs.end ())
			continue;
		const ClassKey* ok = scene.classOf ((size_t)obj->second);
		if (!ok || !isEditablePoly (*ok))
		{
			std::fprintf (stderr, "%s: node \"%s\" skipped: object class \"%s\" not supported "
			              "(only Editable Poly without modifiers)\n",
			              caller, name.c_str (), ok ? ok->name.c_str () : "?");
			continue;
		}

		Part part;
		part.name = name;
		if (!readEditablePoly (*scene.object (obj->second), part, err))
		{
			std::fprintf (stderr, "%s: node \"%s\" skipped: %s\n", caller, name.c_str (), err.c_str ());
			continue;
		}
		if (!nodeTransformIsIdentity (scene, node))
			std::fprintf (stderr, "%s: node \"%s\": non-identity transform NOT applied\n", caller, name.c_str ());

		const auto mtl = refs.find (3);
		part.material = convertMaterial (scene, mtl == refs.end () ? -1 : mtl->second, name);
		parts.push_back (std::move (part));
	}

	if (parts.empty ())
	{
		std::fprintf (stderr, "%s: no supported mesh in %s\n", caller, filename);
		return false;
	}
	return true;
}

Mesh* buildMesh (std::vector<Part*> parts)
{
	size_t nVertices = 0, nCorners = 0;
	for (const Part* p : parts)
	{
		nVertices += p->positions.size () / 3;
		nCorners += p->corners.size ();
	}
	if (nCorners == 0)
		return nullptr;

	std::vector<float> positions;
	std::vector<unsigned int> corners;
	positions.reserve (3 * nVertices);
	corners.reserve (nCorners);
	for (const Part* p : parts)
	{
		const unsigned int vOff = (unsigned int)(positions.size () / 3);
		positions.insert (positions.end (), p->positions.begin (), p->positions.end ());
		for (unsigned int v : p->corners)
			corners.push_back (v + vOff);
	}

	auto* mesh = new Mesh ();
	mesh->Init ((unsigned int)nVertices, 0);
	mesh->SetVertices (std::move (positions));
	mesh->SetTriangleFaces (std::move (corners));
	mesh->SetName (parts.size () == 1 ? parts[0]->name : std::string ());

	size_t tri = 0;
	for (Part* p : parts)
	{
		const int matId = (int)mesh->GetNMaterials ();
		mesh->Material_Add (p->material.release ());
		const size_t n = p->corners.size () / 3;
		for (size_t t = 0; t < n; ++t, ++tri)
			mesh->FaceAt ((unsigned int)tri)->SetMaterialId (matId);
	}
	mesh->ComputeNormals ();
	return mesh;
}

}  // namespace

bool MeshIO::import_max_parts (const char* filename, std::vector<Mesh*>& meshes)
{
	std::vector<Part> parts;
	if (!readParts (filename, parts, "MeshIO::import_max_parts"))
		return false;
	for (Part& p : parts)
		if (Mesh* m = buildMesh ({ &p }))
			meshes.push_back (m);
	return !meshes.empty ();
}

int MeshIO::import_max (Mesh& mesh, const char* filename)
{
	std::vector<Part> parts;
	if (!readParts (filename, parts, "MeshIO::import_max"))
		return -1;
	std::vector<Part*> all;
	for (Part& p : parts)
		all.push_back (&p);
	std::unique_ptr<Mesh> merged (buildMesh (all));
	if (!merged)
		return -1;
	// Meme recopie que import_fbx (Mesh n'a pas d'affectation).
	mesh.Init (0, 0);
	mesh.Append (merged.get ());
	mesh.ComputeNormals ();
	return 0;
}
