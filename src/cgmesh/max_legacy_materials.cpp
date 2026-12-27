// ============================================================================
//  3ds Max R1 et R2 : materiaux
// ============================================================================
//
// Format, tel qu'OBSERVE sur des fichiers R1 et R2 (aucune specification
// publique, aucun code ni SDK Autodesk). [H] marque une hypothese que les
// fichiers observes ne departagent pas.
//
//   Multi/Sub-Object : references = sous-materiaux ; une face d'ID i prend le
//     sous-materiau i modulo leur nombre, 0x4002 quand la liste est creuse [H].
//   Standard : reference 0 = ParamBlock (0 ambiante, 1 diffuse, 2 speculaire,
//     3 brillance, 4 force speculaire, 5 auto-illumination, 6 opacite [H pour 5
//     et 6 : seuls 0 et 1 y ont ete vus]), reference 1 = Texmaps ;
//     0x4000/0x4001 = nom ; 0x5000 = drapeaux, bit 0x10 = double face.
//   Texmaps : canal c, reference 2c = quantite (Bezier Float, 0x2501), 2c+1 =
//     carte ; 0x5100+c = la meme quantite ; 0x5003 = masque des canaux actifs
//     (bit c) [H : toujours pose quand la carte existe].
//   Bitmap : 0x5010/0x1230 = chemin d'origine ; references Placement, Output et,
//     en R2, le ParamBlock du recadrage (u, v, largeur, hauteur, gigue).
//   Placement : 0x9002 = repetition (1, 2 : U, V ; 4, 8 : miroir U, V [H]) ;
//     ParamBlock : 0, 1 decalage, 2, 3 echelle, puis l'angle, 4 en R1 (11
//     parametres), 6 en R2 (13 parametres : angles U, V, W). SENS DE ROTATION [H].
//   Output : 0x0002 = drapeaux, bit 2 = image INVERSEE [H, etaye : sans elle, les
//     colonnes et les poteaux d'un fichier R1 deviennent des panneaux pleins
//     perces de fentes, contredits par la geometrie du meme modele en detail
//     superieur].
//     ParamBlock : 0 niveau RVB, 1 decalage RVB, 2 quantite de sortie, 3 quantite de
//     relief, absente en R1 [H, etaye : 2 vaut 1 partout sauf sur des cartes de
//     relief (5,0) d'un fichier R1 ; les memes cartes, enregistrees en R2, portent
//     5,0 en 2 ET en 3. Le relief prend donc 3 s'il existe, 2 sinon, jamais les deux].
//   Double Sided : reference 0 = ParamBlock (0 translucidite, nulle partout), 1 =
//     materiau de face, 2 = materiau d'envers ; une reference absente vaut un cote sans
//     materiau [H].
//   Top/Bottom : reference 0 = ParamBlock, 1 = materiau du dessus, 2 = du dessous.
//     Parametre 0 = position de la limite, comparee a la composante verticale de la
//     normale, de -1 a 1 [H, etaye : valeurs vues -0,6, 0 et -2e-8, reste d'un calcul
//     centre sur zero] ; parametre 1 = largeur du degrade [H]. Verticale du MONDE [H :
//     aucun bloc ne distingue le repere].
//   Blend : reference 0 = ParamBlock (0 quantite, 1 et 2 bornes de la courbe, 3 courbe
//     active [H]), 1 et 2 = materiaux, 3 = masque. Le masque REMPLACE la quantite [H,
//     etaye : elle est nulle dans tous les fichiers a masque] ; blanc = materiau 2. Une
//     image employee comme masque compte par sa seule couleur : inversee et non repetee,
//     elle vaut 1 hors de sa tuile [H, etaye : une piece de carrosserie y retrouve la
//     teinte de ses voisines].
//   Composite : references = couches, de bas en haut. Mask : 0 = carte, 1 =
//     masque.
//
// CONVENTIONS DE CONVERSION
//   - MaterialPbr, metallic 0. Rugosite tiree du Blinn : exposant n = 2^(10 g),
//     alpha = sqrt (2 / (n + 2)), roughness = sqrt (alpha). Ce n'est PAS la
//     correspondance de material_convert.h, (1 - roughness)^2 = n / 128 : celle-la
//     inverse la projection de Phong du depot, bornee a 128, quand l'exposant de
//     Max va jusqu'a 1024. Les deux restent voisines (0,83 contre 0,87 pour
//     g = 0,11 ; 0,58 contre 0,65 pour g = 0,4). La force speculaire n'a pas de
//     champ dans le modele metallic-roughness : elle ne traverse pas.
//   - Melanges faits sur les valeurs 8 bits du fichier, sans linearisation ;
//     niveau de gris d'un masque ou d'une opacite : moyenne des trois canaux.
//   - Opacite issue d'une carte : MASK, seuil 0,5, si au plus un quart de la carte
//     est intermediaire, BLEND sinon.
//   - Double Sided : la geometrie n'est pas doublee. Le materiau de face couvre les
//     deux cotes, avec un message si l'envers se voit autrement.
//   - Top/Bottom : un materiau par face, selon la moyenne de ses trois normales ; pas
//     de degrade.
//   - Blend : couleurs, opacites et hauteurs des deux materiaux melangees selon le
//     masque dans l'arbre de cartes, puis cuites. Un seul coefficient de brillance par
//     materiau produit : celui du materiau dominant. Melanger des hauteurs n'est pas
//     melanger des eclairages : approche, et signale.
//   - Le flou du Placement (blur) ne regle que le filtrage : non repris.
//
// CUISSON. Une image seule, a 100 %, sans opacite et repetee, est livree telle
// quelle, octets du fichier compris. Tout autre arbre de cartes est evalue dans le
// repere p de la premiere image (son placement applique aux UV brutes), chaque
// image gardant SON placement. La zone cuite est une periode commune a toutes les
// images si elle existe, sinon l'etendue des UV employees. Le placement restant
// passe dans les UV du maillage (mapUv), glTF n'en portant pas sans extension.
//
// RELIEF. L'arbre de cartes du relief donne une HAUTEUR (niveau de gris x quantite de
// relief de chaque image ; clair = saillant), echantillonnee dans le repere UV de la
// couleur puis derivee en carte de normales (normal_map.h). Un materiau sans image
// de couleur prend le repere du relief. CONVENTIONS, pas des donnees de 3ds Max :
//   - le blanc est a kReliefDepth texels au-dessus du noir, texels de la premiere
//     image de relief posee a l'echelle 1, supposes CARRES sur la surface ; une
//     texture resserree par son placement a donc des pentes plus fortes ;
//   - la quantite du canal passe dans Factors::normalScale, qui multiplie exactement
//     les pentes : elle reste lisible et modifiable dans le GLB, la carte garde toute
//     la dynamique des 8 bits, et deux materiaux de meme relief partagent leur image.
//
// PRIORITE A LA COULEUR. Le relief ne change ni la presence ni la definition d'une
// texture de couleur : les images et les cuissons qu'elle demande seule sont comptees
// d'abord, le relief se contente du reste. Quand il ne se repete pas avec la tuile de
// la couleur, celle-ci peut etre recuite sur une zone commune ; au-dela de
// kMaxColourGrowth, elle reste telle quelle et le relief se repete avec elle.
//
// Les canaux sont tous lus dans StandardData::channels ; diffuse, opacite et relief
// sont convertis, les autres sont signales.

#include "max_legacy_materials.h"
#include "max_legacy_blocks.h"

#include "cgimg/image_cel.h"
#include "cgimg/image_jpeg_check.h"
#include "cgimg/image_tiff.h"
#include "io_path_guard.h"
#include "material_convert.h"
#include "material_pbr.h"
#include "normal_map.h"
#include "parallel_ranges.h"
#include "png_encoder.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <utility>

namespace cgmax {

namespace {

// Plafonds : le fichier choisit le nombre de cartes, leurs tailles et leurs
// echelles. Les totaux sont dans LegacyMaterials::Limits.
constexpr uint64_t kMaxImageBytes   = 256ull << 20;   // fichier d'image
constexpr uint64_t kMaxImagePixels  = 64ull << 20;    // une image decodee
constexpr double   kMaxBakePixels   = 16.0 * 1024 * 1024;
constexpr double   kMaxBakeSide     = 8192.0;
constexpr int      kMaxMapDepth     = 16;
constexpr int      kMaxMapNodes     = 64;             // par canal
constexpr int      kMaxSubMtlDepth  = 8;
constexpr int      kMaxBlends       = 15;             // fondus en un seul materiau, imbriques compris
constexpr size_t   kMaxMixedEntries = 256;            // materiaux produits par fusion ; 8 au plus dans les fichiers
constexpr uint32_t kMaxParameters   = 64;             // d'un ParamBlock ; 13 au plus dans les fichiers
constexpr int      kMaxBitmapParts  = 16;             // objets designes par une image, 3 dans les fichiers
constexpr size_t   kMaxPathLength   = 4096;           // d'une image, en octets du fichier
constexpr int      kMaxPeriod       = 64;             // tuiles de la premiere image
constexpr double   kPeriodTolerance = 1e-4;
constexpr double   kMaxPlacement    = 1e6;

constexpr int kShareGrid = 64;                        // cote des grilles de mesure
constexpr int kAlphaGrid = 256;

constexpr int32_t kTwoSided = 1;                      // drapeau de LegacyMaterials::resolve

constexpr int kChannelDiffuse = 1;
constexpr int kChannelOpacity = 6;
constexpr int kChannelRelief  = 8;

// REGLAGE GLOBAL du relief : hauteur du blanc au-dessus du noir, en texels, pour des
// quantites de 1. Voir l'en-tete.
constexpr double kReliefDepth = 2.0;
constexpr double kMaxReliefAmount = 10.0;

// Agrandissement permis a une image de couleur pour porter son relief : 4 fois ses
// pixels (un miroir sur chaque axe), ou jusqu'a 512 x 512.
constexpr uint64_t kMaxColourGrowth  = 4;
constexpr uint64_t kSmallColourImage = 512ull * 512;

constexpr const char* kChannelNames[] = {
	"ambient", "diffuse", "specular", "shininess", "shininess strength",
	"self-illumination", "opacity", "filter colour", "bump", "reflection", "refraction"
};
constexpr int kChannels = (int)(sizeof (kChannelNames) / sizeof (kChannelNames[0]));

bool isMultiMtl (const ClassKey& k)   { return k.is (0x200, 0, 0x0C00); }
bool isDoubleSided (const ClassKey& k) { return k.is (0x210, 0, 0x0C00); }
bool isBlend (const ClassKey& k)      { return k.is (0x250, 0, 0x0C00); }
bool isTopBottom (const ClassKey& k)  { return k.is (0x100, 0, 0x0C00); }
bool isTexmaps (const ClassKey& k)    { return k.a == 0x1200 && k.b == 0 && (k.super == 0x0100 || k.super == 0x1080); }
bool isBitmap (const ClassKey& k)     { return k.is (0x240, 0, 0x0C10); }
bool isMask (const ClassKey& k)       { return k.is (0x220, 0, 0x0C10); }
bool isComposite (const ClassKey& k)  { return k.is (0x280, 0, 0x0C10); }
bool isPlacement (const ClassKey& k)  { return k.is (0x100, 0, 0x0C20); }
bool isOutput (const ClassKey& k)     { return k.is (0x100, 0, 0x0C40); }
bool isParamBlock (const ClassKey& k) { return k.is (8, 0, 8); }

double clamp01 (double v) { return v > 0.0 ? (v < 1.0 ? v : 1.0) : 0.0; }   // NaN -> 0

// ParamBlock : enfants 0x0002 { 0x0003 index, 0x0100 f32 | 0x0101 i32 | 0x0102
// 3 x f32 }. Un parametre anime n'a pas de valeur en ligne.
struct ParamBlock
{
	struct Value { std::array<float, 3> v {}; bool inlineValue = false; };
	std::map<uint32_t, Value> params;   // rangs inferieurs a kMaxParameters

	double number (uint32_t i, double fallback) const
	{
		const auto it = params.find (i);
		return it != params.end () && it->second.inlineValue && std::isfinite (it->second.v[0])
			? (double)it->second.v[0] : fallback;
	}
};

ParamBlock readParamBlock (const Scene& scene, int32_t index)
{
	ParamBlock pb;
	const Chunk* o = scene.object (index);
	const ClassKey* k = o ? scene.classOf ((size_t)index) : nullptr;
	if (!k || !isParamBlock (*k))
		return pb;
	for (const Chunk& c : o->children)
	{
		uint32_t id = 0;
		const Chunk* idc = c.id == 0x0002 ? c.find (0x0003) : nullptr;
		if (!idc || !idc->u32 (0, id) || id >= kMaxParameters)
			continue;
		ParamBlock::Value value;
		uint32_t raw = 0;
		if (const Chunk* f = c.find (0x0100))
			value.inlineValue = f->f32 (0, 1, value.v.data ());
		else if (const Chunk* i = c.find (0x0101))
		{
			value.inlineValue = i->u32 (0, raw);
			value.v[0] = (float)(int32_t)raw;
		}
		else if (const Chunk* p = c.find (0x0102))
			value.inlineValue = p->f32 (0, 3, value.v.data ());
		pb.params[id] = value;
	}
	return pb;
}

// ---------- Applications affines du plan ----------------------------------------

struct Affine
{
	double a[2][2] = { { 1, 0 }, { 0, 1 } };
	double t[2] = { 0, 0 };

	void apply (double x, double y, double& ox, double& oy) const
	{
		ox = a[0][0] * x + a[0][1] * y + t[0];
		oy = a[1][0] * x + a[1][1] * y + t[1];
	}
	double determinant () const { return a[0][0] * a[1][1] - a[0][1] * a[1][0]; }
	bool invertible () const { return std::fabs (determinant ()) > 1e-12; }
	Affine inverse () const
	{
		const double d = determinant ();
		Affine r;
		r.a[0][0] =  a[1][1] / d;  r.a[0][1] = -a[0][1] / d;
		r.a[1][0] = -a[1][0] / d;  r.a[1][1] =  a[0][0] / d;
		r.t[0] = -(r.a[0][0] * t[0] + r.a[0][1] * t[1]);
		r.t[1] = -(r.a[1][0] * t[0] + r.a[1][1] * t[1]);
		return r;
	}
	// this apres `first`.
	Affine after (const Affine& first) const
	{
		Affine r;
		for (int i = 0; i < 2; ++i)
		{
			for (int j = 0; j < 2; ++j)
				r.a[i][j] = a[i][0] * first.a[0][j] + a[i][1] * first.a[1][j];
			r.t[i] = a[i][0] * first.t[0] + a[i][1] * first.t[1] + t[i];
		}
		return r;
	}
};

// ---------- Images ----------------------------------------------------------------

struct SourceImage
{
	std::string name;
	std::shared_ptr<Img> image;
	std::shared_ptr<const std::string> encoded;   // nul si le fichier n'est ni PNG ni JPEG
	bool opaque = true;
};

uint32_t be16 (const std::string& b, size_t o) { return ((uint32_t)(unsigned char)b[o] << 8) | (unsigned char)b[o + 1]; }
uint32_t le16 (const std::string& b, size_t o) { return ((uint32_t)(unsigned char)b[o + 1] << 8) | (unsigned char)b[o]; }

// Dimensions annoncees par l'en-tete, AVANT tout decodage : une image compressee
// de quelques Mo peut en demander des milliers une fois decodee. false si le
// format n'est pas lu, `why` disant pourquoi.
bool probeSize (const std::string& b, uint64_t& w, uint64_t& h, std::string& why)
{
	const size_t n = b.size ();
	const char* mime = cgpbr::encodedImageMimeType (b);
	if (mime && std::strcmp (mime, "image/png") == 0)
	{
		w = ((uint64_t)be16 (b, 16) << 16) | be16 (b, 18);
		h = ((uint64_t)be16 (b, 20) << 16) | be16 (b, 22);
		return true;
	}
	if (mime)
	{
		// JPEG : segments jusqu'au premier SOF (0xC0..0xCF sauf C4, C8, CC).
		size_t o = 2;
		while (o + 9 < n)
		{
			if ((unsigned char)b[o] != 0xFF)
			{
				++o;
				continue;
			}
			const unsigned int m = (unsigned char)b[o + 1];
			if (m == 0xFF)
				++o;
			else if (m >= 0xC0 && m <= 0xCF && m != 0xC4 && m != 0xC8 && m != 0xCC)
			{
				h = be16 (b, o + 5);
				w = be16 (b, o + 7);
				return true;
			}
			else if (m == 0x00 || m == 0x01 || (m >= 0xD0 && m <= 0xD8))
				o += 2;
			else
				o += 2 + be16 (b, o + 2);
		}
		return false;
	}
	const auto* bytes = reinterpret_cast<const unsigned char*> (b.data ());
	unsigned int width = 0, height = 0;
	if (cgtiff::matches (bytes, n) || cgcel::probe (bytes, n, width, height))
	{
		if (cgtiff::matches (bytes, n))
			why = cgtiff::probe (bytes, n, width, height);
		w = width;
		h = height;
		return why.empty ();
	}
	if (n >= 26 && b.compare (0, 2, "BM") == 0)
	{
		w = ((uint64_t)le16 (b, 20) << 16) | le16 (b, 18);
		h = ((uint64_t)le16 (b, 24) << 16) | le16 (b, 22);
		if (h >= 0x80000000u)              // hauteur negative : lignes de haut en bas
			h = 0x100000000ull - h;
		return true;
	}
	if (n >= 10 && b.compare (0, 3, "GIF") == 0)
	{
		w = le16 (b, 6);
		h = le16 (b, 8);
		return true;
	}
	// TGA : aucun nombre magique ; types d'image 1, 2, 3 et leurs variantes RLE.
	if (n >= 18)
	{
		const unsigned int type = (unsigned char)b[2];
		if (type == 1 || type == 2 || type == 3 || type == 9 || type == 10 || type == 11)
		{
			w = le16 (b, 12);
			h = le16 (b, 14);
			return true;
		}
	}
	// PKWARE DCL (Implode) : litteraux 0 ou 1, puis dictionnaire de 1, 2 ou 4 Kio.
	if (n >= 4 && (unsigned char)b[0] <= 1 && b[1] >= 4 && b[1] <= 6)
		why = "not an image, looks compressed with PKWARE DCL Implode";
	return false;
}

// Nom de fichier UTF-8 sans egard a la casse : ASCII, et les lettres accentuees de
// U+00C0 a U+00DE, codees C3 80 a C3 9E (C3 97 est le signe de multiplication).
std::string foldCase (std::string s)
{
	for (size_t i = 0; i < s.size (); ++i)
	{
		const unsigned char c = (unsigned char)s[i];
		const bool accented = i > 0 && (unsigned char)s[i - 1] == 0xC3 && c >= 0x80 && c <= 0x9E && c != 0x97;
		if ((c >= 'A' && c <= 'Z') || accented)
			s[i] = (char)(c + 0x20);
	}
	return s;
}

// Faux si le nom n'a pas d'equivalent en UTF-8 (moitie de paire UTF-16 sous Windows).
bool utf8FileName (const std::filesystem::path& path, std::string& name)
{
	try
	{
		name = path.filename ().u8string ();
		return true;
	}
	catch (const std::exception&)
	{
		return false;
	}
}

// Textures cherchees par NOM DE FICHIER, sans egard a la casse, dans le dossier du
// .max puis dans son sous-dossier maps. Le chemin du fichier est une donnee non
// fiable : il n'est jamais ouvert, son dernier composant n'est que compare a la
// liste des fichiers presents dans ces deux dossiers. Un lien, fichier ou dossier, n'est
// pas suivi : il peut designer un fichier d'ailleurs.
//
// Deux comptes de pixels decodes, couleur et relief. Une image demandee par les deux
// est au compte de la couleur, et une image refusee au relief se redemande pour la
// couleur : le relief n'en prive jamais la couleur.
class ImageLibrary
{
public:
	ImageLibrary (const char* maxFilename, const LegacyMaterials::Limits& limits, Reporter& report)
		: m_left { limits.decodedColour, limits.decodedRelief }, m_report (report)
	{
		namespace fs = std::filesystem;
		fs::path dir = fs::path (maxFilename).parent_path ();
		if (dir.empty ())
			dir = ".";
		std::vector<fs::path> subdirs;
		index (dir, &subdirs);
		std::sort (subdirs.begin (), subdirs.end ());
		for (const fs::path& s : subdirs)
			index (s, nullptr);
	}

	std::shared_ptr<const SourceImage> find (const std::string& storedPath, bool forRelief)
	{
		const size_t sep = storedPath.find_last_of ("/\\:");
		const std::string name = sep == std::string::npos ? storedPath : storedPath.substr (sep + 1);
		const std::string key = foldCase (name);
		const auto known = m_images.find (key);
		if (known != m_images.end () && (forRelief || !known->second.forRelief))
			return known->second.image;

		Cached& entry = m_images[key];
		if (!entry.image)
			entry.image = load (name, key, m_left[forRelief]);
		else
		{
			// Lue pour le relief, demandee par la couleur : elle change de compte.
			const uint64_t pixels = (uint64_t)entry.image->image->width () * entry.image->image->height ();
			if (pixels > m_left[0])
			{
				refuseSize (name);
				entry.image = nullptr;
			}
			else
			{
				m_left[0] -= pixels;
				m_left[1] += pixels;
			}
		}
		entry.forRelief = forRelief;
		return entry.image;
	}

private:
	struct Cached
	{
		std::shared_ptr<const SourceImage> image;   // nulle : absente ou refusee
		bool forRelief = false;
	};

	void refuseSize (const std::string& name) { m_report.once ("texture " + logName (name) + ": image dimensions refused"); }

	// Fichiers reguliers de `dir` ; un nom deja vu garde son premier chemin, deux
	// noms qui ne different que par la casse se departagent par ordre de tri.
	void index (const std::filesystem::path& dir, std::vector<std::filesystem::path>* subdirs)
	{
		namespace fs = std::filesystem;
		std::error_code ec;
		std::vector<fs::path> files;
		std::string name;
		for (fs::directory_iterator it (dir, ec), end; !ec && it != end; it.increment (ec))
		{
			std::error_code type;
			const fs::file_type kind = it->symlink_status (type).type ();
			if (kind == fs::file_type::regular)
				files.push_back (it->path ());
			else if (subdirs && kind == fs::file_type::directory && utf8FileName (it->path (), name) && foldCase (name) == "maps")
				subdirs->push_back (it->path ());
		}
		std::sort (files.begin (), files.end ());
		for (const fs::path& f : files)
			if (utf8FileName (f, name))
				m_files.emplace (foldCase (name), f);
	}

	std::shared_ptr<const SourceImage> load (const std::string& name, const std::string& key, uint64_t& left)
	{
		const auto file = m_files.find (key);
		if (file == m_files.end ())
		{
			m_report.once ("texture " + logName (name) + " not found next to the file nor in maps/");
			return nullptr;
		}
		std::error_code ec;
		const uint64_t bytes = std::filesystem::file_size (file->second, ec);
		if (ec || bytes == 0 || bytes > kMaxImageBytes)
		{
			m_report.once ("texture " + logName (name) + " unreadable, empty or too large");
			return nullptr;
		}
		auto data = std::make_shared<std::string> ((size_t)bytes, '\0');
		std::ifstream in (file->second, std::ios::binary);
		in.read (&(*data)[0], (std::streamsize)bytes);
		uint64_t w = 0, h = 0;
		std::string why;
		if (!in || !probeSize (*data, w, h, why))
		{
			m_report.once ("texture " + logName (name) + ": " + (why.empty () ? "unknown image format" : why));
			return nullptr;
		}
		if (w == 0 || h == 0 || w > kMaxImagePixels / h || w * h > left)
		{
			refuseSize (name);
			return nullptr;
		}
		auto image = std::make_shared<Img> ();
		if (image->load_from_memory (reinterpret_cast<const unsigned char*> (data->data ()), data->size ()) != 0
		    || image->width () == 0 || image->height () == 0 || image->data () == nullptr || image->uses_palette ())
		{
			m_report.once ("texture " + logName (name) + ": decoding failed");
			return nullptr;
		}
		const uint64_t pixels = (uint64_t)image->width () * image->height ();
		left -= std::min (pixels, left);
		if (const char* defect = cgjpeg::incomplete (reinterpret_cast<const unsigned char*> (data->data ()), data->size ()))
			m_report.once ("texture " + logName (name) + ": " + defect);

		auto out = std::make_shared<SourceImage> ();
		utf8FileName (file->second, out->name);
		for (uint64_t i = 0; i < pixels && out->opaque; ++i)
			out->opaque = image->data ()[4 * i + 3] == 255;
		out->image = std::move (image);
		if (cgpbr::encodedImageMimeType (*data))
			out->encoded = std::move (data);
		return out;
	}

	uint64_t m_left[2];                      // pixels encore permis : couleur, relief
	Reporter& m_report;
	std::map<std::string, std::filesystem::path> m_files;
	std::map<std::string, Cached> m_images;
};

// ---------- Arbre de cartes ---------------------------------------------------------

enum class Wrap : uint8_t { none, repeat, mirror };

struct Colour { double r = 0, g = 0, b = 0, a = 0; };

// Ce que vaut une carte : une couleur, une hauteur (MapNode::gain), ou le taux de
// melange d'une hauteur.
enum class Role : uint8_t { colour, height, heightMask };

struct MapNode
{
	enum class Kind : uint8_t { bitmap, mask, composite, constant, mix };
	Kind kind = Kind::bitmap;

	// bitmap
	std::shared_ptr<const SourceImage> source;
	Affine placement;                       // UV brutes -> coordonnees de l'image, t vers le haut
	Wrap wrap[2] = { Wrap::repeat, Wrap::repeat };
	bool invert = false;
	double gain = 1.0;                      // multiplie la valeur lue ; relief seulement

	Colour constant;
	double strength = 1.0;                  // multiplie l'alpha rendu

	// mask : [carte, masque] ; composite : couches de bas en haut ; mix : [a, b, masque],
	// nuls permis, a et b valant alors 0 et le masque `amount`
	std::vector<std::shared_ptr<MapNode>> children;
	double amount = 0.0;                    // mix : part de b sans masque
	double share[2] = { 1.0, 1.0 };         // mix : facteurs de a et de b
};

using MapPtr = std::shared_ptr<MapNode>;

void collectBitmaps (const MapNode* node, std::vector<const MapNode*>& out)
{
	if (!node)
		return;
	if (node->kind == MapNode::Kind::bitmap)
		out.push_back (node);
	for (const auto& c : node->children)
		collectBitmaps (c.get (), out);
}

// Cartes evaluees pour un point de l'arbre.
uint64_t stepsOf (const MapNode* node)
{
	uint64_t n = node ? 1 : 0;
	if (node)
		for (const auto& c : node->children)
			n += stepsOf (c.get ());
	return n;
}

// Indice de texel ramene dans l'image, selon la repetition de l'axe.
long long wrapTexel (long long i, long long n, Wrap wrap)
{
	if (wrap == Wrap::none)
		return i < 0 ? 0 : (i >= n ? n - 1 : i);
	const long long period = wrap == Wrap::mirror ? 2 * n : n;
	i %= period;
	if (i < 0)
		i += period;
	return i < n ? i : period - 1 - i;
}

Colour sampleBitmap (const MapNode& node, double u, double v, bool nearest)
{
	// Hors de la tuile : rien, donc noir, donc blanc si l'image est inversee.
	Colour out;
	out.r = out.g = out.b = node.invert ? 1.0 : 0.0;
	double s[2];
	node.placement.apply (u, v, s[0], s[1]);
	for (int k = 0; k < 2; ++k)
	{
		if (!std::isfinite (s[k]))
			return out;
		if (node.wrap[k] == Wrap::none)
		{
			if (s[k] < 0.0 || s[k] > 1.0)
				return out;
		}
		else
			s[k] -= 2.0 * std::floor (s[k] / 2.0);   // multiple des deux periodes possibles
	}

	const Img& img = *node.source->image;
	const long long w = img.width (), h = img.height ();
	const unsigned char* px = img.data ();
	double x = s[0] * (double)w, y = (1.0 - s[1]) * (double)h;
	double acc[4] = { 0, 0, 0, 0 };
	const auto add = [&] (long long i, long long j, double weight) {
		const unsigned char* p = px + 4 * ((size_t)wrapTexel (j, h, node.wrap[1]) * (size_t)w
		                                   + (size_t)wrapTexel (i, w, node.wrap[0]));
		for (int c = 0; c < 4; ++c)
			acc[c] += weight * p[c];
	};
	if (nearest)
		add ((long long)std::floor (x), (long long)std::floor (y), 1.0);
	else
	{
		x -= 0.5;
		y -= 0.5;
		const double fx = std::floor (x), fy = std::floor (y);
		const double tx = x - fx, ty = y - fy;
		const long long i = (long long)fx, j = (long long)fy;
		add (i,     j,     (1 - tx) * (1 - ty));
		add (i + 1, j,     tx * (1 - ty));
		add (i,     j + 1, (1 - tx) * ty);
		add (i + 1, j + 1, tx * ty);
	}
	out.r = acc[0] / 255.0;
	out.g = acc[1] / 255.0;
	out.b = acc[2] / 255.0;
	out.a = acc[3] / 255.0;
	if (node.invert)
	{
		out.r = 1.0 - out.r;
		out.g = 1.0 - out.g;
		out.b = 1.0 - out.b;
	}
	out.r *= node.gain;
	out.g *= node.gain;
	out.b *= node.gain;
	return out;
}

double intensity (const Colour& c) { return (c.r + c.g + c.b) / 3.0; }

Colour evaluate (const MapNode& node, double u, double v, bool nearest);

// Part de b dans un mix.
double mixAt (const MapNode& node, double u, double v, bool nearest)
{
	if (!node.children[2])
		return node.amount;
	const MapNode& mask = *node.children[2];
	const Colour m = evaluate (mask, u, v, nearest);
	return clamp01 (intensity (m) * (mask.kind == MapNode::Kind::bitmap ? 1.0 : m.a));
}

Colour evaluateKind (const MapNode& node, double u, double v, bool nearest)
{
	switch (node.kind)
	{
	case MapNode::Kind::constant:
		return node.constant;
	case MapNode::Kind::mix:
	{
		const double t = mixAt (node, u, v, nearest);
		Colour out;
		out.a = 1.0;
		for (size_t i = 0; i < 2; ++i)
		{
			if (!node.children[i])
				continue;
			const Colour c = evaluate (*node.children[i], u, v, nearest);
			const double k = c.a * node.share[i] * (i == 0 ? 1.0 - t : t);
			out.r += k * c.r;
			out.g += k * c.g;
			out.b += k * c.b;
		}
		return out;
	}
	case MapNode::Kind::mask:
	{
		Colour c = evaluate (*node.children[0], u, v, nearest);
		if (node.children[1])
		{
			const Colour m = evaluate (*node.children[1], u, v, nearest);
			c.a *= intensity (m) * m.a;
		}
		return c;
	}
	case MapNode::Kind::composite:
	{
		Colour under;
		for (const auto& layer : node.children)
		{
			const Colour top = evaluate (*layer, u, v, nearest);
			const double a = top.a + under.a * (1.0 - top.a);
			if (a > 0.0)
			{
				const double kt = top.a / a, ku = 1.0 - kt;
				under.r = kt * top.r + ku * under.r;
				under.g = kt * top.g + ku * under.g;
				under.b = kt * top.b + ku * under.b;
			}
			under.a = a;
		}
		return under;
	}
	case MapNode::Kind::bitmap:
	default:
		return sampleBitmap (node, u, v, nearest);
	}
}

Colour evaluate (const MapNode& node, double u, double v, bool nearest)
{
	Colour c = evaluateKind (node, u, v, nearest);
	c.a *= node.strength;
	return c;
}

MapPtr constantNode (double r, double g, double b)
{
	auto node = std::make_shared<MapNode> ();
	node->kind = MapNode::Kind::constant;
	node->constant = { r, g, b, 1.0 };
	return node;
}

// `map` posee a `amount` sur un fond uni.
MapPtr layered (MapPtr ground, const MapPtr& map, double amount)
{
	if (!map)
		return ground;
	auto top = std::make_shared<MapNode> (*map);
	top->strength *= amount;
	auto node = std::make_shared<MapNode> ();
	node->kind = MapNode::Kind::composite;
	node->children = { std::move (ground), std::move (top) };
	return node;
}

// Melange de deux arbres ; un seul fond uni si les deux le sont, a l'identique.
MapPtr mixed (const MapPtr& a, const MapPtr& b, const MapPtr& mask, double amount)
{
	if (a && b && a->kind == MapNode::Kind::constant && b->kind == MapNode::Kind::constant
	    && a->constant.r == b->constant.r && a->constant.g == b->constant.g && a->constant.b == b->constant.b)
		return a;
	auto node = std::make_shared<MapNode> ();
	node->kind = MapNode::Kind::mix;
	node->children = { a, b, mask };
	node->amount = amount;
	return node;
}

// ---------- Materiau Standard ---------------------------------------------------------

struct MapChannel
{
	int32_t map = -1;
	double amount = 1.0;
};

struct StandardData
{
	std::string name;
	double diffuse[3] = { 0.8, 0.8, 0.8 };   // sRGB
	double glossiness = 0.0;
	double opacity = 1.0;
	bool twoSided = false;
	MapChannel channels[kChannels];
};

float blinnRoughness (double glossiness)
{
	const double exponent = std::pow (2.0, 10.0 * clamp01 (glossiness));
	return (float)std::sqrt (std::sqrt (2.0 / (exponent + 2.0)));
}

struct Region
{
	double lo[2] = { 0, 0 };
	double hi[2] = { 1, 1 };
};

// Zone cuite, et ce qu'elle vaut.
struct Layout
{
	Region region;
	bool exact = true;       // faux : motif ni repetable ni couvrable, une tuile approchee
	double scale = 1.0;      // reduction qu'imposent les plafonds
};

// Texture de couleur d'un materiau SANS son relief.
struct ColourPlan
{
	bool asIs = false;       // octets du fichier livres sans cuisson
	Layout layout;
	uint64_t pixels = 0;     // a cuire
	uint64_t steps = 0;      // cartes evaluees par point, couleur et opacite
	bool granted = true;     // faux : refusee par le plafond
};

// Un materiau Standard et ses cartes, ou plusieurs fondus en un.
struct Surface
{
	StandardData data;
	MapPtr diffuse, opacity, relief;
	bool translucent = false;    // fond un materiau transparent partout avec un autre
};

} // namespace

struct LegacyMaterials::Entry : Surface
{
	Affine base;                 // UV brutes -> repere p
	Region used;                 // en p ; ignoree si `anyUse` est faux
	bool anyUse = false;
	ColourPlan plan;
	Region baked;                // en p : zone que couvre l'image du materiau
	std::unique_ptr<Material> material;
};

struct LegacyMaterials::Baker
{
	Baker (const Scene& s, const char* maxFilename, const Limits& limits, Reporter& r)
		: scene (s), report (r), views (s), images (maxFilename, limits, r), pixelsLeft (limits.baked), stepsLeft (limits.steps) {}

	// Masque d'un Blend, lu et mesure une fois.
	struct BlendMask
	{
		bool usable = true;         // faux : le premier materiau reste seul
		MapPtr map;                 // nul : la quantite
		double part = 0.0;          // part moyenne du second materiau sur une tuile d'UV
	};

	const BlendMask& blendMask (int32_t object, const std::string& name, bool hasUv);
	bool grant (uint64_t pixels, uint64_t steps);
	MapChannel channelOf (const ObjectViews::View& texmaps, int channel, bool& disabled);
	StandardData readStandard (int32_t object);
	Surface readSurface (int32_t standard, bool hasUv);
	Surface blend (int32_t object, Surface a, Surface b, bool hasUv);
	Surface build (const std::vector<int32_t>& path, size_t& at, bool hasUv);
	bool sameLook (int32_t a, int32_t b);
	std::string nameOf (int32_t object);
	MapPtr readMap (int32_t object, const std::string& material, Role role, int depth, int& budget);
	MapPtr readBitmap (int32_t object, const std::string& material, Role role);
	void readPlacement (int32_t object, const std::string& what, MapNode& node);
	void readOutput (int32_t object, const std::string& what, bool relief, MapNode& node);
	void convert (Entry& e);
	bool passThrough (const Entry& e) const;
	void planColour (Entry& e);
	Layout chooseLayout (const Entry& e, const std::vector<const MapNode*>& bitmaps) const;
	void imageSize (const Entry& e, const std::vector<const MapNode*>& bitmaps, const Region& region,
	                const std::string& what, unsigned int size[2]);
	bool bakeColour (Entry& e, MaterialPbr& material, std::string& why);
	void attachRelief (const Entry& e, MaterialPbr& material);
	bool bakeRelief (const Entry& e, cgpbr::TextureRef& ref);
	std::unique_ptr<MaterialPbr> flat (const StandardData& d) const;

	const ParamBlock& parameters (int32_t object);

	const Scene& scene;
	Reporter& report;
	ObjectViews views;
	std::unordered_map<int32_t, ParamBlock> blocks;
	ImageLibrary images;
	uint64_t pixelsLeft;                                // a cuire, toutes textures
	uint64_t stepsLeft;                                 // cartes a evaluer, un point a la fois
	std::map<std::pair<int32_t, bool>, BlendMask> blendMasks;   // par (Blend, presence d'UV)
	std::map<std::string, cgpbr::TextureRef> reliefs;   // par reliefKey ; sans image : constant
};

// ---------- Lecture ---------------------------------------------------------------------

const ParamBlock& LegacyMaterials::Baker::parameters (int32_t object)
{
	const auto known = blocks.find (object);
	return known != blocks.end () ? known->second : blocks.emplace (object, readParamBlock (scene, object)).first->second;
}

std::string LegacyMaterials::Baker::nameOf (int32_t object)
{
	const Chunk* base = views[object].find (0x4000);
	return base ? utf16ToUtf8 (base->find (0x4001)) : std::string ();
}

// Prend sur ce qui reste a cuire et a evaluer, ou rien.
bool LegacyMaterials::Baker::grant (uint64_t pixels, uint64_t steps)
{
	if (pixels > pixelsLeft || steps > stepsLeft)
		return false;
	pixelsLeft -= pixels;
	stepsLeft -= steps;
	return true;
}

// Carte et quantite d'un canal ; `disabled` si le canal porte une carte eteinte.
MapChannel LegacyMaterials::Baker::channelOf (const ObjectViews::View& texmaps, int channel, bool& disabled)
{
	MapChannel out;
	uint32_t enabled = 0xFFFFFFFFu;
	if (const Chunk* c = texmaps.find (0x5003))
		c->u32 (0, enabled);
	const int32_t map = texmaps.reference (2 * (uint32_t)channel + 1);
	disabled = map >= 0 && !((enabled >> channel) & 1u);
	if (map < 0 || disabled)
		return out;
	float amount = 1.f;
	const Chunk* own = texmaps.find ((uint16_t)(0x5100 + channel));
	const Chunk* value = views[texmaps.reference (2 * (uint32_t)channel)].find (0x2501);
	if (!(value && value->f32 (0, 1, &amount)) && own)
		own->f32 (0, 1, &amount);
	out.map = map;
	out.amount = channel != kChannelRelief ? clamp01 (amount)
		: std::isfinite (amount) ? std::max (-kMaxReliefAmount, std::min ((double)amount, kMaxReliefAmount)) : 0.0;
	return out;
}

StandardData LegacyMaterials::Baker::readStandard (int32_t object)
{
	StandardData d;
	const ObjectViews::View& o = views[object];
	d.name = nameOf (object);
	if (d.name.empty ())
		d.name = "max_material";
	const std::string what = "material " + logName (d.name);

	uint32_t flags = 0;
	if (const Chunk* f = o.find (0x5000))
		f->u32 (0, flags);
	d.twoSided = (flags & 0x10) != 0;

	const ParamBlock& pb = parameters (o.reference (0));
	const auto colour = pb.params.find (1);
	if (colour != pb.params.end () && colour->second.inlineValue)
		for (int i = 0; i < 3; ++i)
			d.diffuse[i] = clamp01 (colour->second.v[(size_t)i]);
	else
		report.once (what + ": diffuse colour not found, grey used");
	d.glossiness = clamp01 (pb.number (3, 0.0));
	d.opacity = clamp01 (pb.number (6, 1.0));
	if (pb.number (5, 0.0) != 0.0)
		report.once (what + ": self-illumination not converted");
	for (const auto& p : pb.params)
		if (!p.second.inlineValue)
			report.once (what + ": animated parameter " + std::to_string (p.first) + " ignored, default used");

	const int32_t maps = o.reference (1);
	const ClassKey* mk = maps >= 0 ? scene.classOf ((size_t)maps) : nullptr;
	if (!mk || !isTexmaps (*mk))
		return d;
	const ObjectViews::View& tm = views[maps];
	std::string ignored;
	for (int c = 0; c < kChannels; ++c)
	{
		bool disabled = false;
		d.channels[c] = channelOf (tm, c, disabled);
		if (disabled)
			report.once (what + ": disabled " + kChannelNames[c] + " map ignored");
		if (d.channels[c].map < 0)
			continue;
		if (c != kChannelDiffuse && c != kChannelOpacity && c != kChannelRelief)
			ignored += (ignored.empty () ? "" : ", ") + std::string (kChannelNames[c]);
	}
	if (!ignored.empty ())
		report.once (what + ": maps not converted: " + ignored);
	return d;
}

MapPtr LegacyMaterials::Baker::readMap (int32_t object, const std::string& material,
                                                          Role role, int depth, int& budget)
{
	if (object < 0)
		return nullptr;
	const std::string what = "material " + logName (material);
	if (depth > kMaxMapDepth || --budget < 0)
	{
		report.once (what + ": map tree too deep or too large, remainder ignored");
		return nullptr;
	}
	const ClassKey* k = scene.classOf ((size_t)object);
	if (!k)
		return nullptr;
	if (isBitmap (*k))
		return readBitmap (object, material, role);

	const ObjectViews::View& o = views[object];
	auto node = std::make_shared<MapNode> ();
	if (isMask (*k))
	{
		node->kind = MapNode::Kind::mask;
		auto map = readMap (o.reference (0), material, role, depth + 1, budget);
		if (!map)
			return nullptr;
		node->children.push_back (std::move (map));
		// Un masque est un taux de melange, pas une hauteur.
		node->children.push_back (readMap (o.reference (1), material,
		                                   role == Role::colour ? role : Role::heightMask, depth + 1, budget));
		return node;
	}
	if (isComposite (*k))
	{
		node->kind = MapNode::Kind::composite;
		for (const auto& r : o.references)
		{
			if (auto layer = readMap (r.second, material, role, depth + 1, budget))
				node->children.push_back (std::move (layer));
			if (budget < 0)
				break;
		}
		return node->children.empty () ? nullptr : node;
	}
	report.once (what + ": map class " + logName (k->name) + " not converted");
	return nullptr;
}

MapPtr LegacyMaterials::Baker::readBitmap (int32_t object, const std::string& material,
                                                             Role role)
{
	const ObjectViews::View& o = views[object];
	const Chunk* file = o.find (0x5010);
	const auto refuse = [&] (const char* why) {
		report.once ("material " + logName (material) + ": " + why);
		return nullptr;
	};
	if (file && file->children.size () > (size_t)kMaxBitmapParts)
		return refuse ("bitmap ignored, too many blocks in 0x5010");
	const Chunk* stored = file ? file->find (0x1230) : nullptr;
	if (stored && stored->size > kMaxPathLength)
		return refuse ("bitmap ignored, file name too long");
	const std::string path = utf16ToUtf8 (stored);
	if (path.empty ())
		return refuse ("bitmap without a file name");
	auto node = std::make_shared<MapNode> ();
	node->source = images.find (path, role != Role::colour);
	if (!node->source)
		return nullptr;

	const std::string what = "material " + logName (material) + ", bitmap " + logName (node->source->name);
	int parts = 0;
	for (const auto& r : o.references)
	{
		if (++parts > kMaxBitmapParts)
		{
			report.once (what + ": too many references, remainder ignored");
			break;
		}
		const ClassKey* k = scene.classOf ((size_t)r.second);
		if (!k)
			continue;
		if (isPlacement (*k))
			readPlacement (r.second, what, *node);
		else if (isOutput (*k))
			readOutput (r.second, what, role == Role::height, *node);
		else if (isParamBlock (*k))
		{
			const ParamBlock& crop = parameters (r.second);
			if (crop.number (0, 0) != 0.0 || crop.number (1, 0) != 0.0
			    || crop.number (2, 1) != 1.0 || crop.number (3, 1) != 1.0)
				report.once (what + ": cropping not converted");
		}
	}
	return node;
}

void LegacyMaterials::Baker::readPlacement (int32_t object, const std::string& what, MapNode& node)
{
	const ObjectViews::View& o = views[object];
	uint32_t flags = 3;
	if (const Chunk* c = o.find (0x9002))
		c->u32 (0, flags);
	for (int k = 0; k < 2; ++k)
		node.wrap[k] = (flags >> (2 + k)) & 1u ? Wrap::mirror : ((flags >> k) & 1u ? Wrap::repeat : Wrap::none);
	// Les quatre bits hauts sont poses dans tous les fichiers observes.
	if (flags & 0x0FFFFFF0u)
		report.once (what + ": unknown tiling flags ignored");
	for (uint16_t id : { (uint16_t)0x9003, (uint16_t)0x9004, (uint16_t)0x9005 })
	{
		uint32_t v = 0;
		if (const Chunk* c = o.find (id))
			if (c->u32 (0, v) && v != 0)
				report.once (what + ": mapping source other than the UVs, or UV axes other than U and V, not converted");
	}

	const ParamBlock& pb = parameters (o.reference (0));
	const bool threeAngles = pb.params.size () >= 13;
	const double p[5] = {
		pb.number (0, 0.0), pb.number (1, 0.0), pb.number (2, 1.0), pb.number (3, 1.0),
		pb.number (threeAngles ? 6 : 4, 0.0)
	};
	for (const auto& e : pb.params)
		if (!e.second.inlineValue)
			report.once (what + ": animated placement ignored, default used");
	for (double v : p)
		if (std::fabs (v) > kMaxPlacement)
		{
			report.once (what + ": placement out of range, ignored");
			return;
		}
	if (threeAngles && (pb.number (4, 0.0) != 0.0 || pb.number (5, 0.0) != 0.0))
		report.once (what + ": U and V placement angles not converted");

	const double c = std::cos (p[4]), s = std::sin (p[4]);
	Affine& m = node.placement;
	m.a[0][0] = c * p[2];  m.a[0][1] = -s * p[3];
	m.a[1][0] = s * p[2];  m.a[1][1] =  c * p[3];
	for (int i = 0; i < 2; ++i)
		m.t[i] = 0.5 - m.a[i][0] * (0.5 + p[0]) - m.a[i][1] * (0.5 + p[1]);
}

void LegacyMaterials::Baker::readOutput (int32_t object, const std::string& what, bool relief, MapNode& node)
{
	const ObjectViews::View& o = views[object];
	uint32_t flags = 0;
	if (const Chunk* c = o.find (0x0002))
		c->u32 (0, flags);
	node.invert = (flags & 2u) != 0;
	const ParamBlock& pb = parameters (o.reference (0));
	const uint32_t gain = pb.params.count (3) ? 3 : 2;
	if (relief)
		node.gain = std::max (-kMaxPlacement, std::min (pb.number (gain, 1.0), kMaxPlacement));
	if ((flags & ~2u) != 0 || pb.number (0, 1.0) != 1.0 || pb.number (1, 0.0) != 0.0
	    || (!relief && pb.number (2, 1.0) != 1.0))
		report.once (what + ": output adjustments not converted");
}

// ---------- Materiaux composes ----------------------------------------------------------

// Vrai si deux materiaux Standard se convertissent a l'identique, au nom pres.
bool LegacyMaterials::Baker::sameLook (int32_t a, int32_t b)
{
	if (a == b)
		return true;
	const int32_t objects[2] = { a, b };
	const ParamBlock* values[2];
	MapChannel maps[2][3];
	for (int i = 0; i < 2; ++i)
	{
		const ClassKey* k = scene.object (objects[i]) ? scene.classOf ((size_t)objects[i]) : nullptr;
		if (!k || !isStandardMtl (*k))
			return false;
		values[i] = &parameters (views[objects[i]].reference (0));
		const int32_t texmaps = views[objects[i]].reference (1);
		const int channels[3] = { kChannelDiffuse, kChannelOpacity, kChannelRelief };
		for (size_t c = 0; c < 3; ++c)
		{
			bool disabled = false;
			if (scene.object (texmaps))
				maps[i][c] = channelOf (views[texmaps], channels[c], disabled);
			if (maps[i][c].amount == 0.0)
				maps[i][c] = MapChannel ();
		}
	}
	const auto colour = [] (const ParamBlock& p) {
		const auto it = p.params.find (1);
		return it == p.params.end () ? std::array<float, 3> {} : it->second.v;
	};
	for (int c = 0; c < 3; ++c)
		if (maps[0][c].map != maps[1][c].map || maps[0][c].amount != maps[1][c].amount)
			return false;
	return colour (*values[0]) == colour (*values[1])
		&& values[0]->number (3, 0.0) == values[1]->number (3, 0.0)
		&& values[0]->number (6, 1.0) == values[1]->number (6, 1.0);
}

Surface LegacyMaterials::Baker::readSurface (int32_t standard, bool hasUv)
{
	Surface s;
	if (standard < 0)
	{
		s.data.name = "max_material";
		report.once ("faces without a readable material, grey used");
		return s;
	}
	s.data = readStandard (standard);
	const MapChannel& diffuse = s.data.channels[kChannelDiffuse];
	const MapChannel& opacity = s.data.channels[kChannelOpacity];
	const MapChannel& relief = s.data.channels[kChannelRelief];
	if (hasUv)
	{
		int budget = kMaxMapNodes;
		if (diffuse.amount > 0.0)
			s.diffuse = readMap (diffuse.map, s.data.name, Role::colour, 0, budget);
		budget = kMaxMapNodes;
		if (opacity.amount > 0.0)
			s.opacity = readMap (opacity.map, s.data.name, Role::colour, 0, budget);
		budget = kMaxMapNodes;
		if (relief.amount != 0.0)
			s.relief = readMap (relief.map, s.data.name, Role::height, 0, budget);
	}
	else if (diffuse.map >= 0 || opacity.map >= 0 || relief.map >= 0)
		report.once ("material " + logName (s.data.name) + ": used by a mesh without UVs, colour only there");
	return s;
}

const LegacyMaterials::Baker::BlendMask& LegacyMaterials::Baker::blendMask (int32_t object, const std::string& name, bool hasUv)
{
	const auto known = blendMasks.find ({ object, hasUv });
	if (known != blendMasks.end ())
		return known->second;
	BlendMask& out = blendMasks[{ object, hasUv }];
	const std::string what = "material " + logName (name);
	const ObjectViews::View& o = views[object];
	const ParamBlock& pb = parameters (o.reference (0));
	out.part = clamp01 (pb.number (0, 0.0));
	if (o.reference (3) < 0)
		return out;
	int budget = kMaxMapNodes;
	if (hasUv)
		out.map = readMap (o.reference (3), name, Role::colour, 0, budget);
	const char* why = !hasUv ? "used by a mesh without UVs" : !out.map ? "blend mask not readable"
		: !grant (0, kShareGrid * kShareGrid * stepsOf (out.map.get ())) ? "texture budget exhausted" : nullptr;
	if (why)
	{
		report.once (what + ": " + why + ", first of its two materials used");
		out.usable = false;
		return out;
	}
	if (pb.number (3, 0.0) != 0.0)
		report.once (what + ": mixing curve not converted");
	const MapPtr share = mixed (nullptr, constantNode (1, 1, 1), out.map, 0.0);
	out.part = 0.0;
	for (int y = 0; y < kShareGrid; ++y)
		for (int x = 0; x < kShareGrid; ++x)
			out.part += mixAt (*share, (x + 0.5) / kShareGrid, (y + 0.5) / kShareGrid, true) / (kShareGrid * kShareGrid);
	return out;
}

// Fond `a` et `b` selon le masque ou la quantite du Blend `object`.
Surface LegacyMaterials::Baker::blend (int32_t object, Surface a, Surface b, bool hasUv)
{
	Surface out;
	out.data.name = nameOf (object);
	if (out.data.name.empty ())
		out.data.name = a.data.name;
	const std::string what = "material " + logName (out.data.name);
	const BlendMask& selector = blendMask (object, out.data.name, hasUv);
	if (!selector.usable)
		return a;
	const MapPtr& mask = selector.map;
	const double amount = selector.part, part = selector.part;   // la quantite ne sert que sans masque

	const auto colourOf = [] (const Surface& s) {
		return layered (constantNode (s.data.diffuse[0], s.data.diffuse[1], s.data.diffuse[2]), s.diffuse,
		                s.data.channels[kChannelDiffuse].amount);
	};
	const auto opacityOf = [] (const Surface& s) {
		return layered (constantNode (s.data.opacity, s.data.opacity, s.data.opacity), s.opacity,
		                s.data.channels[kChannelOpacity].amount);
	};
	out.diffuse = mixed (colourOf (a), colourOf (b), mask, amount);
	out.opacity = mixed (opacityOf (a), opacityOf (b), mask, amount);

	// Le materiau dominant sur une tuile d'UV.
	const Surface& main = part > 0.5 ? b : a;

	// Sans image, l'arbre se reduit a une valeur ; avec, elle sert de repli.
	const auto settle = [] (MapPtr& tree, double fallback[3], int n, double t, const Surface& p, const Surface& q, bool colour) {
		std::vector<const MapNode*> bitmaps;
		collectBitmaps (tree.get (), bitmaps);
		const Colour c = evaluate (*tree, 0.0, 0.0, true);
		const double value[3] = { c.r, c.g, c.b };
		for (int i = 0; i < n; ++i)
			fallback[i] = bitmaps.empty () ? value[i]
				: colour ? p.data.diffuse[i] * (1.0 - t) + q.data.diffuse[i] * t
				         : p.data.opacity * (1.0 - t) + q.data.opacity * t;
		if (bitmaps.empty ())
			tree = nullptr;
	};
	settle (out.diffuse, out.data.diffuse, 3, part, a, b, true);
	settle (out.opacity, &out.data.opacity, 1, part, a, b, false);

	const double relief[2] = { a.relief ? a.data.channels[kChannelRelief].amount : 0.0,
	                           b.relief ? b.data.channels[kChannelRelief].amount : 0.0 };
	const double strongest = std::max (std::fabs (relief[0]), std::fabs (relief[1]));
	if (strongest > 0.0)
	{
		out.relief = mixed (a.relief, b.relief, mask, amount);
		for (int i = 0; i < 2; ++i)
			out.relief->share[i] = relief[i] / strongest;
		out.data.channels[kChannelRelief].amount = strongest;
	}
	out.data.glossiness = main.data.glossiness;
	out.data.twoSided = a.data.twoSided || b.data.twoSided;
	out.translucent = a.translucent || b.translucent || a.data.opacity < 1.0 || b.data.opacity < 1.0;

	std::string approximate;
	if (a.data.glossiness != b.data.glossiness)
		approximate = std::string ("shininess of the ") + (part > 0.5 ? "second" : "first") + " one used everywhere";
	if (strongest > 0.0)
		approximate += std::string (approximate.empty () ? "" : ", ") + "reliefs mixed as heights";
	if (a.data.twoSided != b.data.twoSided)
		approximate += std::string (approximate.empty () ? "" : ", ") + "both made two-sided";
	if (!approximate.empty ())
		report.once (what + ": blend of two materials approximate: " + approximate);
	return out;
}

// Surface decrite par `path` a partir de `at`, laisse apres elle.
Surface LegacyMaterials::Baker::build (const std::vector<int32_t>& path, size_t& at, bool hasUv)
{
	const int32_t object = path[at], flags = path[at + 1];
	at += 2;
	const ClassKey* k = object < 0 ? nullptr : scene.classOf ((size_t)object);
	Surface s;
	if (k && isBlend (*k))
	{
		Surface a = build (path, at, hasUv);
		Surface b = build (path, at, hasUv);
		s = blend (object, std::move (a), std::move (b), hasUv);
	}
	else
		s = readSurface (object, hasUv);
	s.data.twoSided = s.data.twoSided || (flags & kTwoSided) != 0;
	return s;
}

// ---------- Cuisson -----------------------------------------------------------------------

std::unique_ptr<MaterialPbr> LegacyMaterials::Baker::flat (const StandardData& d) const
{
	auto m = std::make_unique<MaterialPbr> ();
	m->SetName (d.name);
	m->SetDoubleSided (d.twoSided);
	cgpbr::Factors& f = m->EditFactors ();
	for (int i = 0; i < 3; ++i)
		f.baseColor[i] = (float)cgpbr::srgbToLinear (d.diffuse[i]);
	f.baseColor[3] = (float)d.opacity;
	f.metallic = 0.f;
	f.roughness = blinnRoughness (d.glossiness);
	m->SetAlphaMode (d.opacity < 1.0 ? cgpbr::AlphaMode::blend : cgpbr::AlphaMode::opaque);
	return m;
}

// Vrai si l'image de la diffuse peut etre livree sans cuisson.
bool LegacyMaterials::Baker::passThrough (const Entry& e) const
{
	const MapNode* n = e.diffuse.get ();
	if (!n || e.opacity || n->kind != MapNode::Kind::bitmap || n->invert || !n->source->opaque
	    || !n->source->encoded || e.data.channels[kChannelDiffuse].amount < 0.9995 || !n->placement.invertible ())
		return false;
	for (int k = 0; k < 2; ++k)
	{
		const bool inside = e.used.lo[k] >= -kPeriodTolerance && e.used.hi[k] <= 1.0 + kPeriodTolerance;
		if (n->wrap[k] != Wrap::repeat && !inside)
			return false;
	}
	return true;
}

// Texels par unite de p, sur chaque axe, de la plus fine des images.
void texelDensity (const std::vector<const MapNode*>& bitmaps, const Affine& toRaw, double density[2])
{
	for (int j = 0; j < 2; ++j)
	{
		density[j] = 1.0;
		for (const MapNode* n : bitmaps)
		{
			const Affine m = n->placement.after (toRaw);
			density[j] = std::max ({ density[j], std::fabs (m.a[0][j]) * n->source->image->width (),
			                         std::fabs (m.a[1][j]) * n->source->image->height () });
		}
	}
}

// Vrai si toutes les images se retrouvent identiques apres un pas de `step` le long
// de l'axe `j` de p.
bool repeatsAfter (const std::vector<const MapNode*>& bitmaps, const Affine& toRaw, int j, double step)
{
	for (const MapNode* n : bitmaps)
	{
		const Affine m = n->placement.after (toRaw);
		for (int i = 0; i < 2; ++i)
		{
			const double shift = step * m.a[i][j] / (n->wrap[i] == Wrap::mirror ? 2.0 : 1.0);
			const double nearest = n->wrap[i] == Wrap::none ? 0.0 : std::round (shift);
			if (!(std::fabs (shift - nearest) < kPeriodTolerance))
				return false;
		}
	}
	return true;
}

double pixelsAlong (const Region& r, const double density[2], int j)
{
	return std::max (1.0, std::ceil ((r.hi[j] - r.lo[j]) * density[j] - 1e-6));
}

// Facteur de reduction impose par les plafonds, 1 si la zone y tient.
double reduction (const Region& r, const double density[2])
{
	const double w = pixelsAlong (r, density, 0), h = pixelsAlong (r, density, 1);
	const double side = std::min (1.0, kMaxBakeSide / std::max (w, h));
	return std::min (side, std::sqrt (std::min (1.0, kMaxBakePixels / (w * h))));
}

// Zone a cuire, en p : une periode commune, sinon l'etendue employee, sinon une tuile.
Layout LegacyMaterials::Baker::chooseLayout (const Entry& e, const std::vector<const MapNode*>& bitmaps) const
{
	const Affine toRaw = e.base.inverse ();
	double density[2];
	texelDensity (bitmaps, toRaw, density);
	int period[2] = { 0, 0 };               // 0 : aucune
	for (int j = 0; j < 2; ++j)
		for (int k = 1; k <= kMaxPeriod && period[j] == 0; ++k)
			if (repeatsAfter (bitmaps, toRaw, j, k))
				period[j] = k;

	Region tiled;
	const bool periodic = period[0] > 0 && period[1] > 0;
	for (int j = 0; j < 2; ++j)
		tiled.hi[j] = periodic ? period[j] : 1.0;
	Region extent = e.used;
	for (int j = 0; j < 2; ++j)
	{
		// Marge : le filtrage bilineaire deborde d'un demi-texel, et l'echantillonneur
		// du GLB repete l'image.
		extent.lo[j] -= 2.0 / density[j];
		extent.hi[j] += 2.0 / density[j];
	}

	constexpr double kMinReduction = 0.25;
	const double tiledScale = periodic ? reduction (tiled, density) : 0.0;
	const double extentScale = reduction (extent, density);
	Layout out;
	out.exact = periodic || extentScale >= kMinReduction;
	const bool covered = std::max (tiledScale, extentScale) >= kMinReduction;
	out.region = !covered || tiledScale >= 1.0 || tiledScale >= extentScale ? tiled : extent;
	out.scale = reduction (out.region, density);
	return out;
}

// Taille de l'image qui rend `bitmaps` sur `region`, plafonds compris.
void bakeSize (const std::vector<const MapNode*>& bitmaps, const Affine& toRaw, const Region& region, unsigned int size[2])
{
	double density[2];
	texelDensity (bitmaps, toRaw, density);
	const double scale = reduction (region, density);
	for (int j = 0; j < 2; ++j)
		size[j] = (unsigned int)std::max (1.0, std::floor (pixelsAlong (region, density, j) * scale + 1e-6));
}

uint64_t bakePixels (const std::vector<const MapNode*>& bitmaps, const Affine& toRaw, const Region& region)
{
	unsigned int size[2];
	bakeSize (bitmaps, toRaw, region, size);
	return (uint64_t)size[0] * size[1];
}

// bakeSize, une reduction etant signalee.
void LegacyMaterials::Baker::imageSize (const Entry& e, const std::vector<const MapNode*>& bitmaps, const Region& region,
                                        const std::string& what, unsigned int size[2])
{
	const Affine toRaw = e.base.inverse ();
	double density[2];
	texelDensity (bitmaps, toRaw, density);
	bakeSize (bitmaps, toRaw, region, size);
	if (reduction (region, density) < 1.0)
	{
		// Borne pour la conversion en entier : les echelles viennent du fichier.
		const auto needed = [&] (int j) { return std::to_string ((long long)std::min (pixelsAlong (region, density, j), 1e15)); };
		report.once (what + ": baked texture reduced to " + std::to_string (size[0]) + " x " + std::to_string (size[1])
		             + ", " + needed (0) + " x " + needed (1) + " needed");
	}
}

// UV brutes au point (fx, fy) de la zone, fy = 0 en haut de l'image.
void rawAt (const Region& r, const Affine& toRaw, double fx, double fy, double& u, double& v)
{
	toRaw.apply (r.lo[0] + fx * (r.hi[0] - r.lo[0]), r.hi[1] - fy * (r.hi[1] - r.lo[1]), u, v);
}

// Decide la texture de couleur comme si le relief n'existait pas, et la compte.
void LegacyMaterials::Baker::planColour (Entry& e)
{
	std::vector<const MapNode*> colour;
	collectBitmaps (e.diffuse.get (), colour);
	collectBitmaps (e.opacity.get (), colour);
	if (colour.empty () || !e.anyUse)
		return;
	e.plan.asIs = passThrough (e);
	if (e.plan.asIs)
		return;
	e.plan.layout = chooseLayout (e, colour);
	e.plan.pixels = bakePixels (colour, e.base.inverse (), e.plan.layout.region);
	const uint64_t opacity = stepsOf (e.opacity.get ());
	e.plan.steps = stepsOf (e.diffuse.get ()) + opacity;
	e.plan.granted = grant (e.plan.pixels, e.plan.pixels * e.plan.steps + kAlphaGrid * kAlphaGrid * opacity);
}

void LegacyMaterials::Baker::convert (Entry& e)
{
	auto material = flat (e.data);
	std::vector<const MapNode*> colour, relief;
	collectBitmaps (e.diffuse.get (), colour);
	collectBitmaps (e.opacity.get (), colour);
	collectBitmaps (e.relief.get (), relief);
	if ((colour.empty () && relief.empty ()) || !e.anyUse)
	{
		e.material = std::move (material);
		return;
	}

	const std::string what = "material " + logName (e.data.name);
	const Affine toRaw = e.base.inverse ();
	Layout layout = colour.empty () ? chooseLayout (e, relief) : e.plan.layout;
	if (!layout.exact)
		report.once (what + ": its layers have no common period and the UV range is too large to bake: "
		             "one tile repeated, layers and masks approximate");

	// La zone de la couleur convient au relief si elle contient toutes les UV
	// employees, ou s'il s'y repete aussi. Sinon la couleur est cuite sur une zone
	// commune, tant qu'elle n'y perd pas en definition et que le surcout reste borne.
	bool keepBytes = e.plan.asIs;
	if (!colour.empty () && !relief.empty ())
	{
		bool fits = true;
		for (int j = 0; j < 2; ++j)
		{
			const bool inside = e.used.lo[j] >= layout.region.lo[j] - kPeriodTolerance
			                 && e.used.hi[j] <= layout.region.hi[j] + kPeriodTolerance;
			fits = fits && (inside || repeatsAfter (relief, toRaw, j, layout.region.hi[j] - layout.region.lo[j]));
		}
		if (!fits)
		{
			std::vector<const MapNode*> all = colour;
			all.insert (all.end (), relief.begin (), relief.end ());
			const Layout common = chooseLayout (e, all);
			double density[2];
			texelDensity (colour, toRaw, density);
			const uint64_t pixels = bakePixels (colour, toRaw, common.region);
			const uint64_t own = bakePixels (colour, toRaw, layout.region);
			const uint64_t extra = pixels > e.plan.pixels ? pixels - e.plan.pixels : 0;
			if (common.exact && reduction (common.region, density) >= layout.scale && e.plan.granted
			    && pixels <= std::max (kMaxColourGrowth * own, kSmallColourImage)
			    && grant (extra, extra * (stepsOf (e.diffuse.get ()) + stepsOf (e.opacity.get ()))))
			{
				layout = common;
				if (keepBytes)
					report.once (what + ": colour image baked again over several tiles to match its relief");
				keepBytes = false;
			}
			else
				report.once (what + ": relief repeated with the colour tile, approximate");
		}
	}
	e.baked = layout.region;

	if (keepBytes)
	{
		cgpbr::TextureRef ref;
		ref.colorSpace = cgpbr::ColorSpace::srgb;
		ref.name = e.diffuse->source->name;
		ref.image = e.diffuse->source->image;
		ref.encoded = e.diffuse->source->encoded;
		cgpbr::Factors& f = material->EditFactors ();
		f.baseColor[0] = f.baseColor[1] = f.baseColor[2] = 1.f;
		material->SetMap (cgpbr::MapSlot::base_color, std::move (ref));
	}
	else if (!colour.empty ())
	{
		std::string why;
		if (!bakeColour (e, *material, why))
		{
			// Repli : la teinte et l'opacite du materiau, sans image.
			report.once (what + ": " + why + ", colour only");
			material = flat (e.data);
		}
	}
	if (!relief.empty ())
		attachRelief (e, *material);
	e.material = std::move (material);
}

// Cuit diffuse et opacite sur e.baked. Rend faux, avec la raison, sans image.
bool LegacyMaterials::Baker::bakeColour (Entry& e, MaterialPbr& material, std::string& why)
{
	std::vector<const MapNode*> bitmaps;
	collectBitmaps (e.diffuse.get (), bitmaps);
	collectBitmaps (e.opacity.get (), bitmaps);
	unsigned int size[2] = { 1, 1 };
	imageSize (e, bitmaps, e.baked, "material " + logName (e.data.name), size);
	if (!e.plan.granted)
	{
		why = "texture budget exhausted";
		return false;
	}

	const Affine toRaw = e.base.inverse ();
	const double colourAmount = e.data.channels[kChannelDiffuse].amount;
	const double opacityAmount = e.data.channels[kChannelOpacity].amount;
	const auto alphaAt = [&] (double u, double v, bool nearest) {
		const Colour o = evaluate (*e.opacity, u, v, nearest);
		const double k = opacityAmount * o.a;
		return e.data.opacity * (1.0 - k) + intensity (o) * k;
	};

	auto image = std::make_shared<Img> (size[0], size[1]);
	if (image->data () == nullptr)
	{
		why = "not enough memory to bake its texture";
		return false;
	}
	unsigned char* out = image->data ();
	const auto byte = [] (double v) { return (unsigned char)(clamp01 (v) * 255.0 + 0.5); };
	cgmesh_internal::ParallelRanges (size[1], 32u, [&] (unsigned int begin, unsigned int end) {
		for (unsigned int y = begin; y < end; ++y)
			for (unsigned int x = 0; x < size[0]; ++x)
			{
				double u = 0, v = 0;
				rawAt (e.baked, toRaw, (x + 0.5) / size[0], (y + 0.5) / size[1], u, v);
				Colour c;
				if (e.diffuse)
					c = evaluate (*e.diffuse, u, v, false);
				const double k = e.diffuse ? colourAmount * c.a : 0.0;
				unsigned char* p = out + 4 * ((size_t)y * size[0] + x);
				p[0] = byte (e.data.diffuse[0] * (1.0 - k) + c.r * k);
				p[1] = byte (e.data.diffuse[1] * (1.0 - k) + c.g * k);
				p[2] = byte (e.data.diffuse[2] * (1.0 - k) + c.b * k);
				p[3] = e.opacity ? byte (alphaAt (u, v, false)) : 255;
			}
	});

	cgpbr::Factors& factors = material.EditFactors ();
	if (e.opacity)
	{
		// Lu au plus proche voisin : le filtrage cree des valeurs intermediaires
		// au bord d'un pochoir pourtant binaire.
		std::atomic<int> middle { 0 };
		cgmesh_internal::ParallelRanges ((unsigned int)kAlphaGrid, 16u, [&] (unsigned int begin, unsigned int end) {
			int here = 0;
			for (unsigned int y = begin; y < end; ++y)
				for (int x = 0; x < kAlphaGrid; ++x)
				{
					double u = 0, v = 0;
					rawAt (e.baked, toRaw, (x + 0.5) / kAlphaGrid, (y + 0.5) / kAlphaGrid, u, v);
					const double a = alphaAt (u, v, true);
					here += a > 0.125 && a < 0.875;
				}
			middle += here;
		});
		material.SetAlphaMode (e.translucent || 4 * middle > kAlphaGrid * kAlphaGrid ? cgpbr::AlphaMode::blend : cgpbr::AlphaMode::mask);
		factors.baseColor[3] = 1.f;
	}

	std::string png = cgpng::encode (image->data (), size[0], size[1], e.opacity != nullptr);
	if (png.empty ())
	{
		why = "texture not encoded";
		return false;
	}
	cgpbr::TextureRef ref;
	ref.colorSpace = cgpbr::ColorSpace::srgb;
	ref.encoded = std::make_shared<const std::string> (std::move (png));
	ref.name = e.data.name;
	ref.image = std::move (image);
	factors.baseColor[0] = factors.baseColor[1] = factors.baseColor[2] = 1.f;
	material.SetMap (cgpbr::MapSlot::base_color, std::move (ref));
	return true;
}

// Tout ce dont dependent les hauteurs et leurs pentes, sauf le nom du materiau et la
// quantite du canal, qui n'entrent pas dans la carte. Doubles compares au bit pres.
struct KeyWriter
{
	std::string bytes;

	template <typename T> void add (const T& v) { bytes.append (reinterpret_cast<const char*> (&v), sizeof v); }
	void addPlacement (const Affine& m)
	{
		for (int i = 0; i < 2; ++i)
		{
			add (m.a[i][0]);
			add (m.a[i][1]);
			add (m.t[i]);
		}
	}
	void addTree (const MapNode* n)
	{
		add ((uint8_t)(n ? 1 : 0));
		if (!n)
			return;
		add (n->kind);
		add (n->source.get ());         // une image par nom, vivante autant que la bibliotheque
		addPlacement (n->placement);
		add (n->wrap[0]);
		add (n->wrap[1]);
		add (n->invert);
		add (n->gain);
		for (double v : { n->constant.r, n->constant.g, n->constant.b, n->constant.a, n->strength, n->amount, n->share[0], n->share[1] })
			add (v);
		add (n->children.size ());
		for (const auto& c : n->children)
			addTree (c.get ());
	}
};

std::string reliefKey (const MapNode* relief, const Affine& base, const Region& baked)
{
	KeyWriter key;
	key.addPlacement (base);
	for (int j = 0; j < 2; ++j)
	{
		key.add (baked.lo[j]);
		key.add (baked.hi[j]);
	}
	key.addTree (relief);
	return std::move (key.bytes);
}

// Pose sur `material` la carte de normales du relief, cuite une fois par relief
// distinct.
void LegacyMaterials::Baker::attachRelief (const Entry& e, MaterialPbr& material)
{
	const std::string key = reliefKey (e.relief.get (), e.base, e.baked);
	auto known = reliefs.find (key);
	if (known == reliefs.end ())
	{
		cgpbr::TextureRef map;
		if (!bakeRelief (e, map))
			return;
		known = reliefs.emplace (key, std::move (map)).first;
	}
	if (!known->second.image)
		return;
	material.EditFactors ().normalScale = (float)e.data.channels[kChannelRelief].amount;
	material.SetMap (cgpbr::MapSlot::normal, known->second);
}

// Carte de normales du relief sur e.baked ; sans image si le relief est constant.
// Rend faux, apres un message, si elle n'a pas pu etre produite.
bool LegacyMaterials::Baker::bakeRelief (const Entry& e, cgpbr::TextureRef& ref)
{
	const std::string what = "material " + logName (e.data.name) + ", relief";
	std::vector<const MapNode*> bitmaps;
	collectBitmaps (e.relief.get (), bitmaps);
	unsigned int size[2] = { 1, 1 };
	imageSize (e, bitmaps, e.baked, what, size);
	const uint64_t pixels = (uint64_t)size[0] * size[1];
	if (!grant (pixels, pixels * stepsOf (e.relief.get ())))
	{
		report.once (what + ": texture budget exhausted, relief ignored");
		return false;
	}

	const Affine toRaw = e.base.inverse ();
	std::vector<float> heights ((size_t)pixels);
	cgmesh_internal::ParallelRanges (size[1], 32u, [&] (unsigned int begin, unsigned int end) {
		for (unsigned int y = begin; y < end; ++y)
			for (unsigned int x = 0; x < size[0]; ++x)
			{
				double u = 0, v = 0;
				rawAt (e.baked, toRaw, (x + 0.5) / size[0], (y + 0.5) / size[1], u, v);
				const Colour c = evaluate (*e.relief, u, v, false);
				heights[(size_t)y * size[0] + x] = (float)(intensity (c) * c.a);
			}
	});
	const auto range = std::minmax_element (heights.begin (), heights.end ());
	if (!(*range.second - *range.first > 1e-6f))
		return true;

	// Plan de la surface, en texels de la premiere image : G envoie un deplacement
	// dans p sur un deplacement de ce plan. Le gradient s'y transporte par l'inverse
	// transposee, puis se projette sur la tangente (image de l'axe U) et sur sa
	// perpendiculaire, la base que reconstruit le nuanceur.
	const Img& lead = *bitmaps.front ()->source->image;
	const double texels[2] = { (double)lead.width (), (double)lead.height () };
	Affine g;
	for (int i = 0; i < 2; ++i)
		for (int j = 0; j < 2; ++j)
			g.a[i][j] = texels[i] * toRaw.a[i][j];
	const double det = g.determinant (), tangentLength = std::hypot (g.a[0][0], g.a[1][0]);
	if (!(std::fabs (det) > 0.0) || !(tangentLength > 0.0))
		return true;
	const double t[2] = { g.a[0][0] / tangentLength, g.a[1][0] / tangentLength };
	const double side = det > 0.0 ? 1.0 : -1.0;
	const double axes[2][2] = { { t[0], t[1] }, { -side * t[1], side * t[0] } };
	const double inverseTransposed[2][2] = { { g.a[1][1] / det, -g.a[1][0] / det },
	                                         { -g.a[0][1] / det, g.a[0][0] / det } };
	NormalMapOptions options;
	for (int i = 0; i < 2; ++i)
		for (int j = 0; j < 2; ++j)
		{
			const double perTexel = size[j] / (e.baked.hi[j] - e.baked.lo[j]);
			options.slope[i][j] = kReliefDepth * perTexel
				* (axes[i][0] * inverseTransposed[0][j] + axes[i][1] * inverseTransposed[1][j]);
		}
	for (int j = 0; j < 2; ++j)
		options.repeat[j] = repeatsAfter (bitmaps, toRaw, j, e.baked.hi[j] - e.baked.lo[j]);

	const auto image = normalMapFromHeights (heights, size[0], size[1], options);
	std::string png = image ? cgpng::encode (image->data (), size[0], size[1], false) : std::string ();
	if (png.empty ())
	{
		report.once (what + ": texture not encoded, relief ignored");
		return false;
	}
	ref.image = image;
	ref.colorSpace = cgpbr::ColorSpace::linear;
	ref.name = e.data.name + "_normal";
	ref.encoded = std::make_shared<const std::string> (std::move (png));
	// Deux descriptions differentes peuvent donner la meme carte.
	for (const auto& known : reliefs)
		if (known.second.encoded && *known.second.encoded == *ref.encoded)
		{
			ref = known.second;
			break;
		}
	return true;
}

// ---------- LegacyMaterials ------------------------------------------------------------------

LegacyMaterials::LegacyMaterials (const Scene& scene, const char* maxFilename, Reporter& report)
	: LegacyMaterials (scene, maxFilename, report, Limits ())
{
}

LegacyMaterials::LegacyMaterials (const Scene& scene, const char* maxFilename, Reporter& report, const Limits& limits)
	: m_scene (scene), m_report (report), m_baker (std::make_unique<Baker> (scene, maxFilename, limits, report))
{
}

LegacyMaterials::~LegacyMaterials () = default;

size_t LegacyMaterials::size () const { return m_entries.size (); }

bool LegacyMaterials::usesNormals (int32_t object)
{
	if (!m_upwardKnown)
	{
		// En remontant les references depuis chaque Top/Bottom : un seul parcours, quels
		// que soient les partages et les boucles.
		m_upwardKnown = true;
		std::vector<int32_t> pending;
		for (size_t i = 0; i < m_scene.objects.size (); ++i)
		{
			const ClassKey* k = m_scene.classOf (i);
			if (k && isTopBottom (*k))
				pending.push_back ((int32_t)i);
		}
		std::unordered_map<int32_t, std::vector<int32_t>> parents;
		for (size_t i = 0; !pending.empty () && i < m_scene.objects.size (); ++i)
		{
			const ClassKey* k = m_scene.classOf (i);
			if (k && (isMultiMtl (*k) || isDoubleSided (*k) || isBlend (*k) || isTopBottom (*k)))
				for (const auto& r : m_baker->views[(int32_t)i].references)
					parents[r.second].push_back ((int32_t)i);
		}
		while (!pending.empty ())
		{
			const int32_t o = pending.back ();
			pending.pop_back ();
			if (!m_upward.insert (o).second)
				continue;
			const auto p = parents.find (o);
			if (p != parents.end ())
				pending.insert (pending.end (), p->second.begin (), p->second.end ());
		}
	}
	return m_upward.count (object) != 0;
}

// Le materiau que montre une face, en paires (objet, drapeaux) ajoutees a `path` : un
// objet Standard, ou -1 ; ou bien un Blend, suivi de ses deux materiaux.
void LegacyMaterials::resolve (int32_t object, uint32_t faceId, double up, int depth, int& blends,
                               std::vector<int32_t>& path)
{
	int32_t flags = 0;
	const auto end = [&] (int32_t o) { path.push_back (o); path.push_back (flags); };
	// Une fois par objet : le texte n'est pas recompose pour chaque face.
	const auto tell = [&] (const char* text) {
		if (m_told.insert (object).second)
			m_report.once ("material " + logName (m_baker->nameOf (object)) + ": " + text);
	};
	for (; depth < kMaxSubMtlDepth; ++depth)
	{
		const ClassKey* k = m_scene.object (object) ? m_scene.classOf ((size_t)object) : nullptr;
		if (!k)
			return end (-1);
		if (isStandardMtl (*k))
			return end (object);
		const ObjectViews::View& o = m_baker->views[object];
		if (isMultiMtl (*k))
		{
			// Nombre d'emplacements, vides compris : c'est lui, le module. Une liste creuse
			// peut en declarer davantage qu'elle n'en nomme.
			uint32_t count = o.slots;
			if (!o.find (0x2034))
			{
				uint32_t declared = 0;
				const Chunk* c = o.find (0x4002);
				if (c && c->u32 (0, declared) && declared != 0)
					count = declared;
			}
			object = count > 0 ? o.reference (faceId % count) : -1;
			continue;
		}
		if (!isDoubleSided (*k) && !isTopBottom (*k) && !isBlend (*k))
		{
			m_report.once ("material class " + logName (k->name) + " not converted, grey used");
			return end (-1);
		}

		const ParamBlock& pb = m_baker->parameters (o.reference (0));
		int32_t first = o.reference (1), second = o.reference (2);
		if (first < 0 || second < 0)
		{
			if (first >= 0 || second >= 0)
				tell ("one of its two materials is missing, the other used");
			object = std::max (first, second);
			continue;
		}
		if (isDoubleSided (*k))
		{
			if (m_told.count (object) == 0)
			{
				if (pb.number (0, 0.0) != 0.0)
					m_report.once ("material " + logName (m_baker->nameOf (object)) + ": translucency not converted");
				if (!m_baker->sameLook (first, second))
					tell ("its back side has another material, the front one used on both sides");
				m_told.insert (object);
			}
			flags |= kTwoSided;
			object = first;
			continue;
		}
		if (isTopBottom (*k))
		{
			if (pb.number (1, 0.0) != 0.0)
				tell ("top and bottom materials split face by face, gradual limit not converted");
			object = up > pb.number (0, 0.0) ? first : second;
			continue;
		}
		const double amount = clamp01 (pb.number (0, 0.0));
		if (o.reference (3) < 0 && (amount == 0.0 || amount == 1.0))
		{
			object = amount == 0.0 ? first : second;
			continue;
		}
		if (--blends < 0)
		{
			tell ("too many blended materials, first one used");
			object = first;
			continue;
		}
		// Un materiau illisible laisse la place a l'autre.
		const size_t start = path.size ();
		end (object);
		const size_t a = path.size ();
		resolve (first, faceId, up, depth + 1, blends, path);
		const size_t b = path.size ();
		resolve (second, faceId, up, depth + 1, blends, path);
		if (path[a] < 0 || path[b] < 0)
		{
			tell ("one of its two materials is missing, the other used");
			if (path[b] < 0)
				path.resize (b);
			else
				path.erase (path.begin () + (std::ptrdiff_t)a, path.begin () + (std::ptrdiff_t)b);
			path[a + 1] |= flags;
			path.erase (path.begin () + (std::ptrdiff_t)start, path.begin () + (std::ptrdiff_t)a);
		}
		return;
	}
	m_report.once ("sub-materials nested too deeply, grey used");
	end (-1);
}

unsigned int LegacyMaterials::entryFor (int32_t object, uint32_t faceId, bool hasUv, double up)
{
	std::vector<int32_t> path;
	int blends = kMaxBlends;
	resolve (object, faceId, up, 0, blends, path);
	path.push_back (hasUv ? 1 : 0);
	auto known = m_index.find (path);
	// Deux Multi/Sub-Object fondus donnent un materiau par couple d'emplacements : passe
	// le plafond, les fondus laissent la place a leur premier materiau.
	if (known == m_index.end () && m_mixedEntries >= kMaxMixedEntries)
	{
		path.clear ();
		blends = 0;
		resolve (object, faceId, up, 0, blends, path);
		path.push_back (hasUv ? 1 : 0);
		known = m_index.find (path);
	}
	if (known != m_index.end ())
		return known->second;
	m_mixedEntries += path.size () > 3;

	Entry e;
	size_t at = 0;
	static_cast<Surface&> (e) = m_baker->build (path, at, hasUv);
	std::vector<const MapNode*> bitmaps;
	collectBitmaps (e.diffuse.get (), bitmaps);
	collectBitmaps (e.opacity.get (), bitmaps);
	collectBitmaps (e.relief.get (), bitmaps);
	// Repere p = UV brutes si le placement de la premiere image ecrase le plan.
	if (!bitmaps.empty () && bitmaps.front ()->placement.invertible ())
		e.base = bitmaps.front ()->placement;
	m_entries.push_back (std::move (e));
	const unsigned int index = (unsigned int)m_entries.size () - 1;
	m_index.emplace (std::move (path), index);
	return index;
}

void LegacyMaterials::extend (unsigned int entry, float u, float v)
{
	Entry& e = m_entries[entry];
	double p[2];
	e.base.apply (u, v, p[0], p[1]);
	for (int k = 0; k < 2; ++k)
	{
		e.used.lo[k] = e.anyUse ? std::min (e.used.lo[k], p[k]) : p[k];
		e.used.hi[k] = e.anyUse ? std::max (e.used.hi[k], p[k]) : p[k];
	}
	e.anyUse = true;
}

void LegacyMaterials::convert ()
{
	for (Entry& e : m_entries)
		m_baker->planColour (e);
	for (Entry& e : m_entries)
		m_baker->convert (e);
}

void LegacyMaterials::mapUv (unsigned int entry, float& u, float& v) const
{
	const Entry& e = m_entries[entry];
	double p[2];
	e.base.apply (u, v, p[0], p[1]);
	u = (float)((p[0] - e.baked.lo[0]) / (e.baked.hi[0] - e.baked.lo[0]));
	v = (float)((e.baked.hi[1] - p[1]) / (e.baked.hi[1] - e.baked.lo[1]));
	// Une UV finie mais immense peut deborder d'un float une fois transformee.
	if (!std::isfinite (u))
		u = 0.f;
	if (!std::isfinite (v))
		v = 0.f;
}

bool LegacyMaterials::hasRelief (unsigned int entry) const
{
	const auto* pbr = dynamic_cast<const MaterialPbr*> (m_entries[entry].material.get ());
	return pbr != nullptr && pbr->HasMap (cgpbr::MapSlot::normal);
}

std::unique_ptr<Material> LegacyMaterials::take (unsigned int entry)
{
	return std::move (m_entries[entry].material);
}

} // namespace cgmax
