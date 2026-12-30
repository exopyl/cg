// ===========================================================================
//  glTF binaire (.glb) -- ecriture
// ===========================================================================
//
// Un GLB embarque sa geometrie ET ses materiaux dans un seul fichier, la ou
// l'OBJ doit referencer un .mtl compagnon. C'est la sortie coloree pour Blender,
// un viseur three.js ou Sketchfab ; les slicers ne le lisent pas, le format
// porteur de couleur pour l'impression etant le 3MF.
//
// STRUCTURE, une primitive par MaterialRange
// ------------------------------------------
// Mesh::BuildPolygonRenderData rend deja des indices GROUPES par materiau, en
// plages contigues (materialRanges). C'est exactement la granularite d'une
// primitive glTF : la geometrie est ecrite UNE fois, et chaque plage devient une
// primitive qui la relit par un accessor d'indices decale.
//
//   buffer 0 (chunk BIN)
//     une bufferView par ligne presente, dans cet ordre :
//       POSITION    nv x 12 o
//       NORMAL      nv x 12 o   (si le maillage porte des normales)
//       TEXCOORD_0  nv x  8 o   (si le maillage porte des UV)
//       TEXCOORD_1  nv x  8 o   (si le maillage porte un second jeu)
//       TANGENT     nv x 16 o   (si le maillage porte des tangentes)
//       COLOR_0     nv x 12 o   (si le maillage est PEINT, cf. plus bas)
//       indices     ni x 2 ou 4 o
//       images      octets PNG ou JPEG, une vue par image (si un materiau en porte)
//
// Disposition PAR ATTRIBUT et non entrelacee : BuildPolygonRenderData rend deja
// quatre vecteurs contigus separes, qui s'ecrivent tels quels.
//
// DEUX PIEGES QUE LE FORMAT REND SILENCIEUX
// -----------------------------------------
// 1. baseColorFactor est LINEAIRE, MaterialColor est en sRGB. Sans la conversion,
//    le modele sort delave -- sans erreur, sans avertissement, et la difference
//    passe pour un choix esthetique. D'ou srgbToLinear ci-dessous.
// 2. metallicFactor vaut 1 PAR DEFAUT en glTF. Un materiau metallique sans carte
//    d'environnement rend NOIR. On ecrit donc 0 explicitement.
//
// UNITES ET ORIENTATION : par transformation de NOEUD
// ---------------------------------------------------
// Les unites monde du depot sont des millimetres et le monde est Z-up (dessin
// dans XY, extrusion selon Z). glTF est Y-up et le metre y est l'unite de fait.
// La conversion -- echelle 0,001 et rotation de -90 degres autour de X -- est
// portee par le NOEUD et non cuite dans les sommets : les coordonnees ecrites
// restent celles du maillage, donc identiques a celles de l'export OBJ. Le facteur
// facultatif de export_glb multiplie cette echelle de noeud, et rien d'autre.
//
// SCENE : un maillage et un noeud glTF par maillage recu
// -----------------------------------------------------
// Les noeuds sont tous a la racine et portent chacun la conversion ci-dessus.
// Tampon, images et materiaux sont communs a tout le fichier.
//
// IMAGES
// ------
// Les octets encodes fournis par le producteur (cgpbr::TextureRef::encoded, PNG ou
// JPEG) sont recopies tels quels ; a defaut, l'image decodee est encodee en PNG. Les
// pixels passent sans conversion : glTF attend le meme espace que le depot, sRGB pour
// la couleur et l'emission, lineaire pour les autres cartes, et la premiere ligne de
// l'image en haut, V vers le bas.
//
// MATERIAL_TEXTURE : la texture, multipliee par la teinte diffuse, comme au rendu. Le
// rendu n'applique pas l'alpha de l'image : le canal est conserve dans le PNG, mais
// alphaMode ne suit que l'alpha de la teinte.
//
// Ce qui ne peut pas etre ecrit -- carte sans son jeu d'UV, image non encodable, faute
// de zlib par exemple -- est omis et signale (ExportReport).
//
// VALEURS INVALIDES
// -----------------
// Le JSON n'a ni NaN ni infini, et la specification les interdit dans les attributs.
// Une position non finie fait ignorer le maillage ; un facteur, un UV ou une couleur
// non finis prennent une valeur neutre ; des tangentes non finies ne sortent pas. Tout
// cela est signale. Une normale nulle ou non finie n'a pas de direction a perdre :
// (0,0,1) la remplace, sans message. Si aucune normale n'a de direction, elles n'ont
// pas ete calculees : NORMAL ne sort pas, et le lecteur calcule des normales de face.
//
// ===========================================================================

#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <new>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <tuple>
#include <utility>
#include <vector>

#include "export_report.h"
#include "io_path_guard.h"
#include "material.h"
#include "material_convert.h"
#include "material_pbr.h"
#include "mesh.h"
#include "mesh_io.h"
#include "part_file.h"
#include "png_encoder.h"

// TINYGLTF_NO_INCLUDE_JSON (pose par CMakeLists.txt) impose d'inclure nlohmann
// avant l'en-tete. L'IMPLEMENTATION de tinygltf vit dans tinygltf_impl.cpp : la
// definir ici la rendrait absente de toute cible qui n'inclut pas ce fichier.
#include <nlohmann/json.hpp>
#include <tinygltf/tiny_gltf.h>

namespace {

// sRGB -> lineaire : la courbe vit dans material_convert.h, en exemplaire
// unique. baseColorFactor est defini dans l'espace LINEAIRE.
using cgpbr::srgbToLinear;

// Le gris par defaut de Mesh::InitVertices. Sert de reference au test « le
// maillage est-il peint ? » et de couleur au materiau de remplacement.
const float kDefaultGrey = 0.5f;

// Aligne la fin du tampon sur 4 octets. Toute vue de tampon commence donc a un
// multiple de 4, ce que la specification exige des accessors d'attributs et ce
// que le chunk BIN attend de toute facon.
void padTo4 (std::vector<unsigned char>& buf)
{
	while ((buf.size() % 4) != 0)
		buf.push_back (0);
}

// Ajoute une vue de tampon couvrant `bytes` octets a partir de la fin courante,
// et rend son indice.
int appendBufferView (tinygltf::Model& model, std::vector<unsigned char>& buf,
		      const void* data, size_t bytes, int target)
{
	padTo4 (buf);

	tinygltf::BufferView view;
	view.buffer = 0;
	view.byteOffset = buf.size();
	view.byteLength = bytes;
	view.target = target;

	const unsigned char* src = static_cast<const unsigned char*> (data);
	buf.insert (buf.end(), src, src + bytes);

	model.bufferViews.push_back (view);
	return (int)model.bufferViews.size() - 1;
}

// Accessor d'attribut flottant, sur toute la vue.
int appendFloatAccessor (tinygltf::Model& model, int bufferView, size_t count, int type)
{
	tinygltf::Accessor acc;
	acc.bufferView = bufferView;
	acc.byteOffset = 0;
	acc.componentType = TINYGLTF_COMPONENT_TYPE_FLOAT;
	acc.count = count;
	acc.type = type;
	model.accessors.push_back (acc);
	return (int)model.accessors.size() - 1;
}

// `name` en UTF-8, que le JSON impose.
std::string jsonName (const std::string& name) { return io_guard::utf8Text (name); }

// `name` pour un message : sans caractere de controle, et en UTF-8.
std::string logName (const std::string& name) { return io_guard::logText (name); }

// Nom de materiau tel qu'ECRIT dans le fichier : celui du materiau, ou son
// indice a defaut. Un materiau glTF sans nom est licite, mais illisible dans un
// editeur.
std::string gltfMaterialName (const Material* mat, unsigned int index)
{
	if (mat != nullptr && !mat->GetName().empty())
		return jsonName (mat->GetName());
	char buf[32];
	std::snprintf (buf, sizeof(buf), "material_%u", index);
	return buf;
}

// MaterialPbr -> materiau glTF : ALLER SIMPLE, sans passer par Phong.
//
// Ce materiau EST le modele du format : ses facteurs s'ecrivent tels quels. Les
// projeter en Phong puis reconstruire perdrait alphaMode, alphaCutoff,
// doubleSided, normalScale et occlusionStrength, et arrondirait metallic et
// roughness au passage.
//
// Aucune conversion colorimetrique : baseColorFactor et emissiveFactor sont
// LINEAIRES des deux cotes. srgbToLinear ne s'applique qu'aux materiaux Phong
// du depot, qui sont en sRGB.
//
// Les CARTES ne sont pas ecrites ici : GlbWriter::addMaterial les branche ensuite.
tinygltf::Material pbrToGltfMaterial (const MaterialPbr& src, unsigned int index)
{
	const cgpbr::Factors& f = src.GetFactors();

	tinygltf::Material out;
	out.name = gltfMaterialName (&src, index);

	out.pbrMetallicRoughness.baseColorFactor = {
		f.baseColor[0], f.baseColor[1], f.baseColor[2], f.baseColor[3]
	};
	out.pbrMetallicRoughness.metallicFactor  = f.metallic;
	out.pbrMetallicRoughness.roughnessFactor = f.roughness;
	out.emissiveFactor = { f.emissive[0], f.emissive[1], f.emissive[2] };

	// normalScale et occlusionStrength appartiennent, dans le format, a la
	// REFERENCE de texture qui les porte : tinygltf omet l'objet, donc le facteur,
	// quand la carte n'est pas ecrite.
	out.normalTexture.scale       = f.normalScale;
	out.occlusionTexture.strength = f.occlusionStrength;
	out.alphaCutoff               = f.alphaCutoff;
	out.doubleSided               = src.IsDoubleSided();

	switch (src.GetAlphaMode())
	{
	case cgpbr::AlphaMode::mask:  out.alphaMode = "MASK";  break;
	case cgpbr::AlphaMode::blend: out.alphaMode = "BLEND"; break;
	case cgpbr::AlphaMode::opaque:
	default:                      out.alphaMode = "OPAQUE"; break;
	}

	return out;
}

// Un materiau du maillage -> un materiau glTF.
//
// `mat` nul designe la plage MATERIAL_NONE : elle recoit un gris EXPLICITE et non
// l'absence de materiau, qui renverrait au defaut du lecteur -- lequel est
// metallique, donc noir.
tinygltf::Material toGltfMaterial (const Material* mat, unsigned int index)
{
	// Un materiau deja PBR ne se projette pas : il s'ecrit.
	if (const MaterialPbr* pbr = dynamic_cast<const MaterialPbr*> (mat))
		return pbrToGltfMaterial (*pbr, index);

	tinygltf::Material out;

	double r = kDefaultGrey, g = kDefaultGrey, b = kDefaultGrey, a = 1.0;
	if (const MaterialColor* col = dynamic_cast<const MaterialColor*> (mat)) {
		r = col->GetFloatRed();
		g = col->GetFloatGreen();
		b = col->GetFloatBlue();
		a = col->GetFloatAlpha();
	}
	else if (const MaterialColorExt* ext = dynamic_cast<const MaterialColorExt*> (mat)) {
		r = ext->GetDiffuse()[0];
		g = ext->GetDiffuse()[1];
		b = ext->GetDiffuse()[2];
		// MaterialColorExt nait a zero sur les quatre canaux : un alpha nul
		// n'y est pas une intention, il rendrait le modele invisible. Meme
		// garde que l'ecrivain MTL.
		a = (ext->GetDiffuse()[3] > 0.f) ? ext->GetDiffuse()[3] : 1.0;
	}
	else if (const MaterialTexture* tex = dynamic_cast<const MaterialTexture*> (mat)) {
		// La teinte, blanche par defaut, MULTIPLIE la texture branchee ensuite.
		r = tex->GetDiffuse()[0];
		g = tex->GetDiffuse()[1];
		b = tex->GetDiffuse()[2];
		a = tex->GetDiffuse()[3];
	}

	out.name = gltfMaterialName (mat, index);

	out.pbrMetallicRoughness.baseColorFactor = {
		srgbToLinear (r), srgbToLinear (g), srgbToLinear (b), a
	};
	// L'ALPHA n'est PAS un signal lumineux : il ne se linearise pas.

	// 0 : un materiau metallique sans carte d'environnement rend noir.
	out.pbrMetallicRoughness.metallicFactor = 0.0;
	// 0,9 : un plastique imprime credible, sans speculaire dur.
	out.pbrMetallicRoughness.roughnessFactor = 0.9;

	// ExtrudeAppendOptions::normalizeOrientation vaut false par defaut :
	// l'orientation des capots n'est pas garantie. En simple face, un capot
	// inverse serait INVISIBLE chez tout lecteur qui elimine les faces arriere.
	out.doubleSided = true;

	// BLEND seulement quand il y a vraiment de la transparence : l'armer sans
	// raison impose un tri par profondeur et degrade le rendu.
	out.alphaMode = (a < 1.0) ? "BLEND" : "OPAQUE";

	return out;
}

// Remplace chaque facteur non fini par le defaut du format, commun au depot
// (cgpbr::Factors). Rend vrai s'il y en avait un.
bool repairFactors (tinygltf::Material& m)
{
	const cgpbr::Factors defaults;
	bool repaired = false;
	const auto repair = [&repaired] (double& v, double by) {
		if (!std::isfinite (v)) {
			v = by;
			repaired = true;
		}
	};
	for (size_t k = 0; k < 4; ++k)
		repair (m.pbrMetallicRoughness.baseColorFactor[k], defaults.baseColor[k]);
	for (size_t k = 0; k < 3; ++k)
		repair (m.emissiveFactor[k], defaults.emissive[k]);
	repair (m.pbrMetallicRoughness.metallicFactor, defaults.metallic);
	repair (m.pbrMetallicRoughness.roughnessFactor, defaults.roughness);
	repair (m.normalTexture.scale, defaults.normalScale);
	repair (m.occlusionTexture.strength, defaults.occlusionStrength);
	repair (m.alphaCutoff, defaults.alphaCutoff);
	return repaired;
}

bool allFinite (const std::vector<float>& values)
{
	for (const float v : values)
		if (!std::isfinite (v))
			return false;
	return true;
}

// Remplace les valeurs non finies par `by`. Rend vrai s'il y en avait.
bool replaceNonFinite (std::vector<float>& values, float by)
{
	bool replaced = false;
	for (float& v : values)
		if (!std::isfinite (v)) {
			v = by;
			replaced = true;
		}
	return replaced;
}

// Une normale nulle ou non finie devient (0,0,1) : le format n'admet que des vecteurs
// unitaires. Le tableau se vide si aucune n'a de direction.
void repairNormals (std::vector<float>& normals)
{
	bool any = false;
	for (size_t i = 0; i + 2 < normals.size(); i += 3) {
		const double x = normals[i], y = normals[i + 1], z = normals[i + 2];
		const double squared = x * x + y * y + z * z;
		if (!(squared > 0.0) || !std::isfinite (squared)) {
			normals[i] = normals[i + 1] = 0.f;
			normals[i + 2] = 1.f;
		}
		else
			any = true;
	}
	if (!any)
		normals.clear();
}

// Speculaire de Phong d'un materiau qui en a un.
const float* specularOf (const Material* mat)
{
	if (const MaterialColorExt* ext = dynamic_cast<const MaterialColorExt*> (mat))
		return ext->GetSpecular();
	if (const MaterialTexture* tex = dynamic_cast<const MaterialTexture*> (mat))
		return tex->GetSpecular();
	return nullptr;
}

// Une carte d'un materiau, quel que soit le type de celui-ci.
struct MapSource
{
	cgpbr::MapSlot slot = cgpbr::MapSlot::base_color;
	const Img* image = nullptr;
	std::shared_ptr<const std::string> encoded;   // PNG ou JPEG ; nul sinon
	std::string name;
	unsigned int uvSet = 0;
	bool badBytes = false;                        // octets fournis, ni PNG ni JPEG
};

const char* slotLabel (cgpbr::MapSlot slot)
{
	switch (slot) {
	case cgpbr::MapSlot::normal:             return "carte de normales";
	case cgpbr::MapSlot::metallic_roughness: return "carte metal/rugosite";
	case cgpbr::MapSlot::occlusion:          return "carte d'occlusion";
	case cgpbr::MapSlot::emissive:           return "carte d'emission";
	default:                                 return "texture de couleur";
	}
}

// Les cartes a ecrire, dans l'ordre des emplacements. Une texture dont le fichier
// n'a pas ete lu figure dans la liste sans image ni octets, pour etre signalee.
std::vector<MapSource> mapsOf (const Material* mat)
{
	std::vector<MapSource> maps;
	if (const MaterialPbr* pbr = dynamic_cast<const MaterialPbr*> (mat)) {
		for (unsigned int i = 0; i < (unsigned int)cgpbr::MapSlot::count; ++i) {
			const cgpbr::MapSlot slot = (cgpbr::MapSlot)i;
			const cgpbr::TextureRef& ref = pbr->GetMap (slot);
			if (!ref.image && !ref.encoded)
				continue;
			// Un type MIME faux ou absent ferait un GLB invalide : ces octets sont
			// ecartes, l'image decodee les remplace s'il y en a une.
			const bool bad = ref.encoded && cgpbr::encodedImageMimeType (*ref.encoded) == nullptr;
			maps.push_back ({ slot, ref.image.get(), bad ? nullptr : ref.encoded, ref.name, ref.uvSet, bad });
		}
	}
	else if (const MaterialTexture* tex = dynamic_cast<const MaterialTexture*> (mat)) {
		if (tex->GetImage() != nullptr || !tex->GetFilename().empty())
			maps.push_back ({ cgpbr::MapSlot::base_color, tex->GetImage(), nullptr, tex->GetFilename(), 0 });
	}
	return maps;
}

// Branche la texture `index` a son emplacement.
void setTexture (tinygltf::Material& out, cgpbr::MapSlot slot, int index, int texCoord)
{
	const auto set = [&] (auto& info) { info.index = index; info.texCoord = texCoord; };
	switch (slot) {
	case cgpbr::MapSlot::normal:             set (out.normalTexture); break;
	case cgpbr::MapSlot::metallic_roughness: set (out.pbrMetallicRoughness.metallicRoughnessTexture); break;
	case cgpbr::MapSlot::occlusion:          set (out.occlusionTexture); break;
	case cgpbr::MapSlot::emissive:           set (out.emissiveTexture); break;
	default:                                 set (out.pbrMetallicRoughness.baseColorTexture); break;
	}
}

// Images d'un export. Deux images egales au pixel pres, ou deux fichiers encodes
// egaux a l'octet, ne donnent qu'une texture.
class ImageWriter
{
public:
	ImageWriter (tinygltf::Model& model, std::vector<unsigned char>& bin) : m_model (model), m_bin (bin) {}

	// Indice de la texture glTF qui porte la carte ; -1 si elle n'a pas pu etre
	// ecrite. Les octets encodes du producteur passent avant l'image decodee.
	int textureOf (const MapSource& map)
	{
		// Une carte de normales n'a pas d'alpha : le canal est toujours ecarte.
		const bool noAlpha = map.slot == cgpbr::MapSlot::normal;
		const void* source = map.encoded ? (const void*)map.encoded.get() : (const void*)map.image;
		const auto known = m_known.find ({ source, noAlpha });
		if (known != m_known.end())
			return known->second;
		const int texture = map.encoded ? embed (*map.encoded, map.name)
						: map.image != nullptr ? encodeAndEmbed (*map.image, noAlpha, map.name) : -1;
		m_known[{ source, noAlpha }] = texture;
		return texture;
	}

private:
	struct Encoded { const Img* image; bool keepAlpha; int texture; };

	// `img` en RGBA8. Rend `img` telle quelle, ou `expanded` si elle a une palette ;
	// nul si elle est vide ou illisible.
	static const unsigned char* rgbaOf (const Img& img, std::vector<unsigned char>& expanded)
	{
		const size_t pixels = (size_t)img.width() * img.height();
		if (pixels == 0 || img.data() == nullptr)
			return nullptr;
		if (!img.uses_palette())
			return img.data();
		expanded.resize (4 * pixels);
		unsigned char* p = expanded.data();
		for (unsigned int j = 0; j < img.height(); ++j)
			for (unsigned int i = 0; i < img.width(); ++i, p += 4)
				if (!img.get_pixel (i, j, p, p + 1, p + 2, p + 3))
					return nullptr;
		return expanded.data();
	}

	int encodeAndEmbed (const Img& img, bool noAlpha, const std::string& name)
	{
		std::vector<unsigned char> expanded;
		const unsigned char* rgba = rgbaOf (img, expanded);
		if (rgba == nullptr)
			return -1;
		const size_t pixels = (size_t)img.width() * img.height();
		bool keepAlpha = false;
		for (size_t i = 0; i < pixels && !noAlpha && !keepAlpha; ++i)
			keepAlpha = rgba[4 * i + 3] != 255;

		// Comparer les pixels avant d'encoder : chaque materiau d'un OBJ relit son
		// fichier, et l'encodage coute bien plus que la comparaison.
		if (!img.uses_palette())
			for (const Encoded& e : m_encoded)
				if (e.keepAlpha == keepAlpha && e.image->width() == img.width() && e.image->height() == img.height()
				    && std::memcmp (e.image->data(), rgba, 4 * pixels) == 0)
					return e.texture;

		const std::string png = cgpng::encode (rgba, img.width(), img.height(), keepAlpha);
		const int texture = png.empty() ? -1 : embed (png, name);
		if (texture >= 0 && !img.uses_palette())
			m_encoded.push_back ({ &img, keepAlpha, texture });
		return texture;
	}

	// tinygltf n'est pas appele a ecrire l'image : une image qui designe une vue de
	// tampon, sans uri, est serialisee par sa reference et son type MIME, sans passer
	// par son rappel d'ecriture.
	int embed (const std::string& bytes, const std::string& name)
	{
		for (size_t t = 0; t < m_model.textures.size(); ++t) {
			const tinygltf::BufferView& view = m_model.bufferViews[(size_t)m_model.images[t].bufferView];
			if (view.byteLength == bytes.size()
			    && std::memcmp (m_bin.data() + view.byteOffset, bytes.data(), bytes.size()) == 0)
				return (int)t;
		}

		const char* mime = cgpbr::encodedImageMimeType (bytes);
		if (mime == nullptr)
			return -1;
		tinygltf::Image image;
		image.name = jsonName (name);
		image.mimeType = mime;
		// Sans cible : ce n'est ni un tampon de sommets ni un tampon d'indices.
		image.bufferView = appendBufferView (m_model, m_bin, bytes.data(), bytes.size(), 0);
		m_model.images.push_back (image);

		if (m_model.samplers.empty()) {
			tinygltf::Sampler sampler;
			sampler.magFilter = TINYGLTF_TEXTURE_FILTER_LINEAR;
			sampler.minFilter = TINYGLTF_TEXTURE_FILTER_LINEAR_MIPMAP_LINEAR;
			sampler.wrapS = TINYGLTF_TEXTURE_WRAP_REPEAT;
			sampler.wrapT = TINYGLTF_TEXTURE_WRAP_REPEAT;
			m_model.samplers.push_back (sampler);
		}

		// Une texture par image, au meme indice.
		tinygltf::Texture tex;
		tex.sampler = 0;
		tex.source = (int)m_model.images.size() - 1;
		m_model.textures.push_back (tex);
		return (int)m_model.textures.size() - 1;
	}

	tinygltf::Model& m_model;
	std::vector<unsigned char>& m_bin;
	std::map<std::pair<const void*, bool>, int> m_known;
	std::vector<Encoded> m_encoded;
};

// Tout ce qui distingue deux materiaux ecrits. `ownName` est le nom du materiau du
// depot, vide s'il n'en a pas : le nom de remplacement, un indice local au maillage,
// ne separe pas deux materiaux egaux.
std::string materialKey (const std::string& ownName, const tinygltf::Material& m)
{
	std::string key = ownName + '\0' + m.alphaMode + '\0' + (m.doubleSided ? '2' : '1');
	const auto add = [&key] (double v) { key.append (reinterpret_cast<const char*> (&v), sizeof v); };
	const tinygltf::PbrMetallicRoughness& pbr = m.pbrMetallicRoughness;
	for (const double v : pbr.baseColorFactor) add (v);
	for (const double v : m.emissiveFactor)    add (v);
	add (pbr.metallicFactor);
	add (pbr.roughnessFactor);
	add (m.normalTexture.scale);
	add (m.occlusionTexture.strength);
	add (m.alphaCutoff);
	const auto addTexture = [&add] (const auto& info) { add (info.index); add (info.texCoord); };
	addTexture (pbr.baseColorTexture);
	addTexture (pbr.metallicRoughnessTexture);
	addTexture (m.normalTexture);
	addTexture (m.occlusionTexture);
	addTexture (m.emissiveTexture);
	return key;
}

// Construit UN fichier a partir d'un ou plusieurs maillages.
class GlbWriter
{
public:
	GlbWriter (double nodeScale, ExportReport& report)
		: m_nodeScale (nodeScale), m_report (report), m_images (m_model, buffer (m_model))
	{
		m_model.asset.version = "2.0";
		m_model.asset.generator = "cgmesh MeshIO::export_glb";
	}

	// Un maillage glTF et le noeud qui le pose. Un maillage sans triangle n'ecrit
	// rien et se signale ; `label` le nomme dans le compte rendu.
	void add (const Mesh& mesh, const std::string& meshName, const std::string& nodeName, const std::string& label);

	bool empty() const { return m_model.meshes.empty(); }
	std::string finish();

	// Une perte identique en tout point -- objet, materiau, message -- n'est dite
	// qu'une fois.
	void issue (ExportIssue::Kind kind, const std::string& object, const std::string& material, const std::string& message)
	{
		if (m_said.insert ({ object, material, message }).second)
			m_report.issues.push_back ({ kind, object, material, message });
	}

private:
	static std::vector<unsigned char>& buffer (tinygltf::Model& model)
	{
		model.buffers.resize (1);
		return model.buffers[0].data;
	}

	int addMaterial (const Material* mat, unsigned int index, bool used, int uvAcc, int uv1Acc,
			 const std::string& label, std::map<std::string, int>& fresh);

	double m_nodeScale;
	ExportReport& m_report;
	tinygltf::Model m_model;
	ImageWriter m_images;
	std::map<std::string, int> m_materials;   // materialKey -> indice, maillages precedents
	std::set<std::tuple<std::string, std::string, std::string>> m_said;
};

// Indice glTF du materiau. Il se partage avec les maillages PRECEDENTS seulement :
// dans un meme maillage, un materiau glTF par materiau, dans le meme ordre, comme
// l'ecrivain MTL. `fresh` recoit les materiaux ajoutes par ce maillage. Un materiau
// qu'aucune face n'emploie (`used` faux) s'ecrit aussi, mais ne perd rien a l'image :
// il ne se signale pas.
int GlbWriter::addMaterial (const Material* mat, unsigned int index, bool used, int uvAcc, int uv1Acc,
			    const std::string& label, std::map<std::string, int>& fresh)
{
	tinygltf::Material out = toGltfMaterial (mat, index);
	const std::string name = logName (out.name);
	// Un nom de remplacement ne designe un materiau que dans son maillage.
	const bool unnamed = mat == nullptr || mat->GetName().empty();
	const std::string owner = unnamed ? label : std::string();
	const std::string who = (unnamed ? "maillage \"" + label + "\", " : std::string()) + "materiau \"" + name + "\"";
	const auto lose = [&] (ExportIssue::Kind kind, const std::string& object, const std::string& material,
			       const std::string& message) {
		if (used)
			issue (kind, object, material, message);
	};

	if (repairFactors (out))
		lose (ExportIssue::Kind::approximated, owner, name,
		      who + " : facteur non fini remplace par sa valeur par defaut");

	for (const MapSource& map : mapsOf (mat)) {
		const std::string what = who + ", " + slotLabel (map.slot)
			+ (map.name.empty() ? std::string() : " \"" + logName (map.name) + "\"");
		// Une texture sans le jeu d'UV qu'elle designe est invalide : le materiau
		// sort alors sans elle.
		if ((map.uvSet == 0 ? uvAcc : map.uvSet == 1 ? uv1Acc : -1) < 0) {
			lose (ExportIssue::Kind::texture_omitted, label, name,
			      what + " omise : le maillage \"" + label + "\" n'a pas le jeu d'UV " + std::to_string (map.uvSet));
			continue;
		}
		const int texture = m_images.textureOf (map);
		if (texture < 0) {
			const char* why = " omise : encodage PNG impossible";
			if (map.image == nullptr || map.image->data() == nullptr)
				why = map.badBytes ? " omise : octets ni PNG ni JPEG, et aucune image decodee"
						   : " omise : aucune image chargee";
#ifndef CG_HAS_ZLIB
			else
				why = " omise : ce programme est bati sans encodeur PNG (zlib)";
#endif
			lose (ExportIssue::Kind::texture_omitted, owner, name, what + why);
			continue;
		}
		setTexture (out, map.slot, texture, (int)map.uvSet);
	}

	if (const MaterialTexture* tex = dynamic_cast<const MaterialTexture*> (mat))
		if (tex->HasReflectionMap())
			lose (ExportIssue::Kind::texture_omitted, owner, name,
			      who + ", carte de reflexion \"" + logName (tex->GetReflectionFilename())
			      + "\" omise : sans equivalent en glTF");
	if (const MaterialColorExt* ext = dynamic_cast<const MaterialColorExt*> (mat)) {
		const float* e = ext->GetEmission();
		if (e[0] > 0.f || e[1] > 0.f || e[2] > 0.f)
			lose (ExportIssue::Kind::approximated, owner, name, who + " : emission non ecrite");
	}
	if (const float* ks = specularOf (mat))
		if (ks[0] > 0.f || ks[1] > 0.f || ks[2] > 0.f)
			lose (ExportIssue::Kind::approximated, std::string(), std::string(),
			      "reflets speculaires (Ks, brillance) remplaces par un materiau mat");

	const std::string key = materialKey (mat != nullptr ? mat->GetName() : std::string(), out);
	const auto shared = m_materials.find (key);
	if (shared != m_materials.end())
		return shared->second;
	m_model.materials.push_back (std::move (out));
	const int written = (int)m_model.materials.size() - 1;
	fresh.emplace (key, written);
	return written;
}

void GlbWriter::add (const Mesh& mesh, const std::string& meshName, const std::string& nodeName, const std::string& label)
{
	Mesh::PolygonRenderData rd = mesh.BuildPolygonRenderData (false);
	if (rd.positions.empty() || rd.indices.empty() || rd.materialRanges.empty()) {
		issue (ExportIssue::Kind::object_skipped, label, std::string(),
		       "maillage \"" + label + "\" ignore : aucun triangle a ecrire");
		return;
	}
	if (!allFinite (rd.positions)) {
		issue (ExportIssue::Kind::object_skipped, label, std::string(),
		       "maillage \"" + label + "\" ignore : position de sommet non finie");
		return;
	}
	repairNormals (rd.normals);
	const bool uvRepaired  = replaceNonFinite (rd.texCoords, 0.f);
	const bool uv1Repaired = replaceNonFinite (rd.texCoords1, 0.f);
	if (uvRepaired || uv1Repaired)
		issue (ExportIssue::Kind::approximated, label, std::string(),
		       "maillage \"" + label + "\" : coordonnees de texture non finies remplacees par 0");
	if (replaceNonFinite (rd.colors, 1.f))
		issue (ExportIssue::Kind::approximated, label, std::string(),
		       "maillage \"" + label + "\" : couleurs de sommet non finies remplacees par 1");
	if (!rd.ambientOcclusion.empty())
		issue (ExportIssue::Kind::attribute_omitted, label, std::string(),
		       "maillage \"" + label + "\" : occlusion ambiante par sommet non ecrite");
	if (mesh.GetNLines() > 0 || mesh.GetNPoints() > 0)
		issue (ExportIssue::Kind::attribute_omitted, label, std::string(),
		       "maillage \"" + label + "\" : " + std::to_string (mesh.GetNLines()) + " segments et "
		       + std::to_string (mesh.GetNPoints()) + " points isoles non ecrits");

	const size_t nv = rd.positions.size() / 3;
	const size_t ni = rd.indices.size();

	tinygltf::Model& model = m_model;
	std::vector<unsigned char>& bin = model.buffers[0].data;

	// --- attributs, partages par TOUTES les primitives ---------------------
	const int posView = appendBufferView (model, bin, rd.positions.data(),
					      rd.positions.size() * sizeof(float),
					      TINYGLTF_TARGET_ARRAY_BUFFER);
	const int posAcc = appendFloatAccessor (model, posView, nv, TINYGLTF_TYPE_VEC3);

	// min et max sont OBLIGATOIRES sur POSITION : le validateur officiel rejette
	// leur absence, et un lecteur qui recadre la camera s'en sert.
	{
		double lo[3] = { rd.positions[0], rd.positions[1], rd.positions[2] };
		double hi[3] = { lo[0], lo[1], lo[2] };
		for (size_t i = 0; i < nv; ++i)
			for (int k = 0; k < 3; ++k) {
				const double v = rd.positions[i * 3 + (size_t)k];
				if (v < lo[k]) lo[k] = v;
				if (v > hi[k]) hi[k] = v;
			}
		model.accessors[(size_t)posAcc].minValues = { lo[0], lo[1], lo[2] };
		model.accessors[(size_t)posAcc].maxValues = { hi[0], hi[1], hi[2] };
	}

	int normAcc = -1;
	if (!rd.normals.empty() && rd.normals.size() == rd.positions.size()) {
		const int view = appendBufferView (model, bin, rd.normals.data(),
						   rd.normals.size() * sizeof(float),
						   TINYGLTF_TARGET_ARRAY_BUFFER);
		normAcc = appendFloatAccessor (model, view, nv, TINYGLTF_TYPE_VEC3);
	}

	int uvAcc = -1;
	if (rd.texCoords.size() == nv * 2) {
		const int view = appendBufferView (model, bin, rd.texCoords.data(),
						   rd.texCoords.size() * sizeof(float),
						   TINYGLTF_TARGET_ARRAY_BUFFER);
		uvAcc = appendFloatAccessor (model, view, nv, TINYGLTF_TYPE_VEC2);
	}

	// TEXCOORD_1 et TANGENT : ecrits SEULEMENT si le maillage les porte.
	// BuildPolygonRenderData laisse les tableaux VIDES sinon, et un attribut
	// synthetise ici mentirait sur le contenu du fichier -- un TANGENT
	// (1,0,0,1) uniforme est indiscernable d'une base tangente reelle pour le
	// lecteur, qui s'en servirait au lieu de la recalculer.
	int uv1Acc = -1;
	if (rd.texCoords1.size() == nv * 2) {
		const int view = appendBufferView (model, bin, rd.texCoords1.data(),
						   rd.texCoords1.size() * sizeof(float),
						   TINYGLTF_TARGET_ARRAY_BUFFER);
		uv1Acc = appendFloatAccessor (model, view, nv, TINYGLTF_TYPE_VEC2);
	}

	// Des tangentes PERIMEES decrivent une geometrie qui n'existe plus : elles ne
	// sortent pas non plus, le lecteur recalcule.
	int tanAcc = -1;
	if (!rd.tangents.empty() && !mesh.AreTangentsValid())
		issue (ExportIssue::Kind::attribute_omitted, label, std::string(),
		       "maillage \"" + label + "\" : tangentes perimees non ecrites");
	else if (!allFinite (rd.tangents))
		issue (ExportIssue::Kind::attribute_omitted, label, std::string(),
		       "maillage \"" + label + "\" : tangentes non finies non ecrites");
	else if (rd.tangents.size() == nv * 4) {
		const int view = appendBufferView (model, bin, rd.tangents.data(),
						   rd.tangents.size() * sizeof(float),
						   TINYGLTF_TARGET_ARRAY_BUFFER);
		tanAcc = appendFloatAccessor (model, view, nv, TINYGLTF_TYPE_VEC4);
	}

	// COLOR_0 SEULEMENT si le maillage est PEINT. Mesh::InitVertices remplit
	// m_vertexColors du gris 0,5 pour TOUT maillage : emettre l'attribut
	// inconditionnellement ferait MULTIPLIER baseColorFactor par 0,5 chez tout
	// lecteur PBR -- toutes les couleurs assombries de moitie, sans rien qui le
	// signale. Meme test que cgwasm/mesh_payload.cpp.
	int colAcc = -1;
	if (rd.colors.size() == rd.positions.size()) {
		bool painted = false;
		for (size_t i = 0; i < rd.colors.size() && !painted; ++i)
			if (rd.colors[i] != kDefaultGrey) painted = true;
		if (painted) {
			const int view = appendBufferView (model, bin, rd.colors.data(),
							   rd.colors.size() * sizeof(float),
							   TINYGLTF_TARGET_ARRAY_BUFFER);
			colAcc = appendFloatAccessor (model, view, nv, TINYGLTF_TYPE_VEC3);
		}
	}

	// --- indices ------------------------------------------------------------
	// Meme regle que le viseur : au-dela de 65535 sommets, UNSIGNED_SHORT ne
	// designe plus tout le tampon.
	const bool wide = (nv > 65535);
	const int indexComponent = wide ? TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT
					: TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT;
	const size_t indexSize = wide ? 4u : 2u;

	std::vector<unsigned char> packed (ni * indexSize);
	if (wide) {
		std::memcpy (packed.data(), rd.indices.data(), ni * sizeof(unsigned int));
	}
	else {
		for (size_t i = 0; i < ni; ++i) {
			const unsigned short v = (unsigned short)rd.indices[i];
			std::memcpy (packed.data() + i * 2, &v, 2);
		}
	}
	const int idxView = appendBufferView (model, bin, packed.data(), packed.size(),
					      TINYGLTF_TARGET_ELEMENT_ARRAY_BUFFER);

	// --- materiaux ----------------------------------------------------------
	std::map<std::string, int> fresh;
	std::vector<int> materialOf (mesh.GetNMaterials());
	std::vector<bool> used (mesh.GetNMaterials(), false);
	for (const Mesh::MaterialRange& range : rd.materialRanges)
		if (range.materialId < used.size() && range.count > 0)
			used[range.materialId] = true;
	for (unsigned int i = 0; i < mesh.GetNMaterials(); ++i)
		materialOf[i] = addMaterial (mesh.GetMaterial (i), i, used[i], uvAcc, uv1Acc, label, fresh);

	// La plage MATERIAL_NONE, quand elle existe, prend un materiau de remplacement
	// AJOUTE en fin de table -- omettre `material` renverrait au defaut du lecteur,
	// qui est metallique.
	int fallbackMaterial = -1;

	// --- primitives : une par plage ----------------------------------------
	tinygltf::Mesh gltfMesh;
	gltfMesh.name = jsonName (meshName);

	for (const Mesh::MaterialRange& range : rd.materialRanges)
	{
		tinygltf::Accessor acc;
		acc.bufferView = idxView;
		acc.byteOffset = (size_t)range.offset * indexSize;
		acc.componentType = indexComponent;
		acc.count = range.count;
		acc.type = TINYGLTF_TYPE_SCALAR;
		model.accessors.push_back (acc);

		tinygltf::Primitive prim;
		prim.mode = TINYGLTF_MODE_TRIANGLES;
		prim.indices = (int)model.accessors.size() - 1;
		prim.attributes["POSITION"] = posAcc;
		if (normAcc >= 0) prim.attributes["NORMAL"] = normAcc;
		if (uvAcc >= 0)   prim.attributes["TEXCOORD_0"] = uvAcc;
		if (uv1Acc >= 0)  prim.attributes["TEXCOORD_1"] = uv1Acc;
		if (tanAcc >= 0)  prim.attributes["TANGENT"] = tanAcc;
		if (colAcc >= 0)  prim.attributes["COLOR_0"] = colAcc;

		if (range.materialId < materialOf.size())
			prim.material = materialOf[range.materialId];
		else {
			if (fallbackMaterial < 0)
				fallbackMaterial = addMaterial (nullptr, mesh.GetNMaterials(), true, uvAcc, uv1Acc, label, fresh);
			prim.material = fallbackMaterial;
		}

		gltfMesh.primitives.push_back (prim);
	}
	model.meshes.push_back (gltfMesh);
	m_materials.insert (fresh.begin(), fresh.end());

	// --- noeud --------------------------------------------------------------
	tinygltf::Node node;
	node.mesh = (int)model.meshes.size() - 1;
	node.name = jsonName (nodeName);
	node.scale = { m_nodeScale, m_nodeScale, m_nodeScale };
	// -90 degres autour de X : (x,y,z) monde -> (x,z,-y) glTF, donc notre Z
	// d'epaisseur devient le Y-up de glTF.
	// Quaternion (x,y,z,w) = (sin(-45 deg), 0, 0, cos(-45 deg)).
	{
		const double s = -std::sqrt (0.5);
		const double c = std::sqrt (0.5);
		node.rotation = { s, 0.0, 0.0, c };
	}
	model.nodes.push_back (node);
}

// Taille maximale du tampon binaire. Les longueurs d'un GLB tiennent sur 32 bits, mais
// un std::ostringstream de MSVC s'arrete a 2 Gio ; la marge est pour le JSON.
const size_t kMaxBuffer = 0x7FFFFFFFu - (16u << 20);

std::string GlbWriter::finish()
{
	if (m_model.buffers[0].data.size() > kMaxBuffer) {
		m_report.error = "scene trop volumineuse pour un GLB (2 Gio)";
		m_report.outOfSpace = true;
		return std::string();
	}

	tinygltf::Scene scene;
	for (size_t i = 0; i < m_model.nodes.size(); ++i)
		scene.nodes.push_back ((int)i);
	m_model.scenes.push_back (scene);
	m_model.defaultScene = 0;

	std::ostringstream out;
	tinygltf::TinyGLTF writer;
	if (!writer.WriteGltfSceneToStream (&m_model, out, /*prettyPrint=*/false, /*writeBinary=*/true)) {
		// Un flux en memoire ne refuse une ecriture que faute de place.
		m_report.error = "ecriture du GLB impossible";
		m_report.outOfSpace = !out.good();
		return std::string();
	}
	return out.str();
}

struct NamedMesh
{
	const Mesh* mesh;
	std::string meshName, nodeName, label;
};

std::string writeGlb (const std::vector<NamedMesh>& objects, double scale, ExportReport& report)
{
	// Millimetres -> metres, puis le facteur de l'appelant. Les lecteurs rangent
	// l'echelle du noeud dans un float : elle doit y tenir, sans etre denormalisee.
	const double nodeScale = 0.001 * scale;
	if (!(nodeScale >= (std::numeric_limits<float>::min)()) || !(nodeScale <= (std::numeric_limits<float>::max)())) {
		char text[128];
		std::snprintf (text, sizeof text, "facteur d'echelle %g refuse (> 0 et representable en float attendu)", scale);
		report.error = text;
		return std::string();
	}

	GlbWriter writer (nodeScale, report);
	for (const NamedMesh& object : objects) {
		if (object.mesh != nullptr)
			writer.add (*object.mesh, object.meshName, object.nodeName, object.label);
		else
			writer.issue (ExportIssue::Kind::object_skipped, object.label, std::string(),
				      "maillage \"" + object.label + "\" ignore : pointeur nul");
	}
	if (writer.empty()) {
		report.error = "aucun triangle a ecrire";
		return std::string();
	}
	return writer.finish();
}

std::vector<NamedMesh> singleMesh (const Mesh& mesh)
{
	// "#NoName#" : nom que Mesh::Init donne a un maillage jamais nomme.
	const std::string own = mesh.GetName();
	return { { &mesh, "mesh", "model", own.empty() || own == "#NoName#" ? "mesh" : logName (own) } };
}

std::vector<NamedMesh> sceneMeshes (const std::vector<MeshIO::GlbObject>& objects)
{
	std::vector<NamedMesh> out;
	for (const MeshIO::GlbObject& o : objects)
		out.push_back ({ o.mesh, o.name, o.name, logName (o.name) });
	return out;
}

// Appelant sans compte rendu : tout va sur stderr.
class ReportOrStderr
{
public:
	explicit ReportOrStderr (ExportReport* given) : m_given (given) {}
	~ReportOrStderr()
	{
		if (m_given != nullptr)
			return;
		for (const ExportIssue& i : m_own.issues)
			fprintf (stderr, "export_glb: %s\n", i.message.c_str());
		if (!m_own.error.empty())
			fprintf (stderr, "export_glb: %s\n", m_own.error.c_str());
	}
	ExportReport& get() { return m_given != nullptr ? *m_given : m_own; }

private:
	ExportReport* m_given;
	ExportReport m_own;
};

// Ecrit a cote puis renomme : un echec, disque plein compris, laisse le fichier
// precedent intact et rien d'autre.
int writeFile (const std::string& bytes, const char* filename, ExportReport& report)
{
	if (bytes.empty())
		return -1;
	PartFile part (filename);
	part.write (bytes);
	part.replace();
	if (!part.why())
		return 0;
	report.error = part.failureText();
	return -1;
}

// Corps commun des exports. Remet le compte rendu a zero et convertit un manque de
// memoire en echec ordinaire : `failure`.
template <class Result, class Body>
Result guarded (ExportReport& report, const Result& failure, const Body& body)
{
	report = ExportReport();
	try {
		return body();
	}
	catch (const std::bad_alloc&) {
		report.error = "memoire insuffisante pour ecrire le GLB";
		report.outOfSpace = true;
	}
	catch (const std::length_error&) {
		report.error = "memoire insuffisante pour ecrire le GLB";
		report.outOfSpace = true;
	}
	return failure;
}

std::string glbBytes (const std::function<std::vector<NamedMesh>()>& meshes, double scale, ExportReport& report)
{
	return guarded (report, std::string(), [&] { return writeGlb (meshes(), scale, report); });
}

int glbFile (const std::function<std::vector<NamedMesh>()>& meshes, const char* filename, double scale, ExportReport& report)
{
	return guarded (report, -1, [&] {
		if (filename == nullptr || *filename == '\0') {
			report.error = "nom de fichier absent";
			return -1;
		}
		return writeFile (writeGlb (meshes(), scale, report), filename, report);
	});
}

} // namespace

std::string MeshIO::export_glb_bytes (const Mesh& mesh, double scale, ExportReport* report)
{
	ReportOrStderr r (report);
	return glbBytes ([&] { return singleMesh (mesh); }, scale, r.get());
}

std::string MeshIO::export_glb_bytes (const std::vector<GlbObject>& objects, double scale, ExportReport* report)
{
	ReportOrStderr r (report);
	return glbBytes ([&] { return sceneMeshes (objects); }, scale, r.get());
}

int MeshIO::export_glb (const Mesh& mesh, const char *filename, double scale, ExportReport* report)
{
	ReportOrStderr r (report);
	return glbFile ([&] { return singleMesh (mesh); }, filename, scale, r.get());
}

int MeshIO::export_glb (const std::vector<GlbObject>& objects, const char *filename, double scale, ExportReport* report)
{
	ReportOrStderr r (report);
	return glbFile ([&] { return sceneMeshes (objects); }, filename, scale, r.get());
}
