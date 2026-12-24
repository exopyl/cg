#pragma once

// ============================================================================
//  Conteneur des fichiers 3ds Max (.max) : flux OLE2, blocs, classes, references
// ============================================================================
//
// En-tete INTERNE a cgmesh (mesh_io_max.cpp, max_legacy*.cpp) : pas d'API
// publique. Commun a toutes les versions lues ; ce que portent les objets de la
// scene est decrit par leur lecteur.
//
// Un .max est un Compound File Binary (OLE2, [MS-CFB]). Flux utilises :
//   ClassDirectory3, ou ClassDirectory2 (3ds Max R2) ou ClassDirectory (R1) :
//                     table des classes (ClassID, SuperClassID, nom), au meme
//                     contenu dans les trois cas ;
//   Scene           : un bloc conteneur (0x2001 en R1, 0x2003 en R2, 0x2023 ensuite) dont
//                     chaque enfant est un OBJET de la scene ; l'id du bloc
//                     enfant est l'index de sa classe dans la table, son rang est
//                     son index objet.
//
// Bloc : u16 id, u32 taille (en-tete compris, bit 31 = conteneur) ; une taille
// nulle annonce un u64 (bit 63 = conteneur), en-tete de 14 octets.
//
// Les classes sont reconnues par (ClassID, SuperClassID), jamais par leur nom :
// celui-ci vient des greffons et peut etre traduit.

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace cgmax {

// Lecture petit-boutiste bornee : false si [off, off + 4) sort du tampon.
bool rd32 (const uint8_t* p, size_t size, size_t off, uint32_t& v);
float asFloat (uint32_t u);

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

	// n flottants consecutifs a partir de `off` ; false, sans rien ecrire, s'ils
	// n'y sont pas tous.
	bool f32 (size_t off, size_t n, float* v) const;
};

// Texte d'un bloc feuille UTF-16, arrete au premier zero ; vide si `c` est nul.
std::string utf16ToUtf8 (const Chunk* c);

struct ClassKey
{
	uint32_t a = 0, b = 0, super = 0;
	std::string name;
	bool is (uint32_t ca, uint32_t cb, uint32_t sc) const { return a == ca && b == cb && super == sc; }
};

inline bool isNode (const ClassKey& k)        { return k.is (1, 0, 0x0001); }
inline bool isStandardMtl (const ClassKey& k) { return k.is (2, 0, 0x0C00); }

// Version du format, donnee par le nom de la table des classes.
enum class Release : uint8_t { r1, r2, modern };

// Scene lue : objets (bloc + classe).
struct Scene
{
	Release release = Release::modern;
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
std::vector<int32_t> refList (const Chunk& o);

// Liste de references creuse 0x2035 : [nb emplacements, (emplacement, index)...].
std::map<uint32_t, int32_t> refMap (const Chunk& o);

// Lit le conteneur, la table des classes et les objets. false, avec le motif
// dans `err`, si le fichier n'est pas un .max lisible.
bool loadScene (const char* filename, Scene& scene, std::string& err);

} // namespace cgmax
