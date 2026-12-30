#pragma once

#include <string>
#include <vector>

class Mesh;
struct ExportReport;   // export_report.h

// Import / export (serialization) logic for Mesh.
//
// All methods are static and operate on a Mesh instance passed as the first
// parameter. MeshIO is a friend of Mesh (see mesh.h), so these helpers may
// touch Mesh's private/protected members and methods directly. This keeps the
// geometry class (Mesh) free of format-specific I/O code.
//
// Mesh::load / Mesh::save / Mesh::export_stl_binary remain as thin public
// delegators that forward to the matching MeshIO static below.
class MeshIO
{
public:
	static int load (Mesh& mesh, const char *filename);
	static int save (const Mesh& mesh, const char *filename);
	static int export_stl_binary (const Mesh& mesh, const char *filename);   // Binary STL (caller chooses format)
	// Meme contenu en memoire ; `header`, 80 octets au plus, ouvre le fichier.
	static std::string export_stl_bytes (const Mesh& mesh, const std::string& header);

	// Wavefront OBJ : points d'entree PUBLICS, contrairement aux autres formats.
	//
	// Ils vivent dans mesh_io_obj.cpp, seule unite de compilation de la famille
	// mesh_io a ne dependre que de Mesh -- les autres tirent mesh_io_3ds.h ou
	// mesh_io_rply.h. Elle est donc la seule compilable pour la cible WebAssembly
	// de maker, ou load()/save() (mesh_io.cpp) sont justement absents : sans un
	// acces direct par format, l'OBJ y serait inatteignable.
	//
	// export_obj ecrit AUSSI le .mtl compagnon, a cote du .obj et avec le meme
	// radical ; c'est de ce chemin qu'il derive la ligne `mtllib`.
	//
	// emitObjectGroups : ecrit en plus une ligne `o <materiau>` a chaque changement
	// de materiau. Un OBJ multi-materiaux devient alors separable en objets par
	// tout outil qui lit les groupes (slicers, Blender), la ou `usemtl` seul ne
	// garantit pas le decoupage. Defaut false : aucun appelant existant ne voit son
	// fichier changer.
	//
	// objects : facultatif. Releve PENDANT la lecture le decoupage du fichier en
	// objets (`o`, ou `g` si le fichier ne declare aucun `o`), dont VMeshesIO
	// tire un Mesh par objet. Il relisait auparavant le fichier une seconde fois
	// pour l'obtenir.
	//
	// ⚠ Avec `objects`, les normales NE SONT PAS calculees : l'appelant qui
	// decoupe les recalcule par objet, et celui qui garde le maillage a plat doit
	// appeler ComputeNormals lui-meme.
	struct ObjObjects
	{
		std::vector<std::string> names;                         // un nom par objet
		std::vector<int> faceObject;                            // face (ordre du fichier) -> objet
		std::vector<std::vector<std::vector<int>>> polylines;   // [objet][polyligne][indices globaux]
		std::vector<std::vector<int>> points;                   // [objet][indices globaux]
	};
	static int import_obj (Mesh& mesh, const char *filename, ObjObjects *objects = nullptr);
	static int export_obj (const Mesh& mesh, const char *filename,
			       bool emitObjectGroups = false);

	// Plusieurs maillages dans UN .obj (et un .mtl commun) : un objet par
	// maillage, ouvert par `o <name>` si `name` n'est pas vide. Les noms d'objets
	// sont rendus uniques (suffixe _2, _3...) et leurs espaces deviennent des
	// '_' ; un objet de nom vide n'a pas de ligne `o` (VMeshesIO nomme donc
	// object_<i> un maillage sans nom). Les materiaux de tous les maillages vont
	// dans le meme .mtl, sous des noms uniques. Indices de sommets et d'UV
	// decales objet par objet. VMeshesIO::load redecoupe ce fichier par `o` :
	// l'aller-retour redonne un maillage par objet.
	//
	// 0, ou -1 si un fichier ne s'ouvre pas ou qu'une ecriture echoue. Les deux fichiers
	// sont ecrits a cote puis renommes (part_file.h) : un echec laisse les anciens, sauf
	// le cas residuel enonce dans export_obj. `report` recoit la cause et les pertes ;
	// il n'est pas remis a zero.
	struct ObjExportObject
	{
		const Mesh *mesh = nullptr;
		std::string name;
	};
	static int export_obj (const std::vector<ObjExportObject>& objects, const char *filename,
			       bool emitObjectGroups = false, ExportReport* report = nullptr);

	// Chemin du .mtl compagnon : les trois derniers caracteres, remplaces. Un nom plus
	// court est rendu tel quel.
	static std::string mtlFilename (const std::string& objFilename);

	// Le SEUL .obj, en memoire. `basename` (sans extension) nomme le fichier
	// virtuel, et de lui derive la ligne `mtllib <basename>.mtl` quand le
	// maillage porte des materiaux.
	//
	// ⚠ L'appelant qui ne livre pas le .mtl laisse une reference non resolue :
	// le lecteur ne signale pas d'erreur, il affiche le modele sans ses couleurs.
	static std::string export_obj_bytes (const Mesh& mesh, const std::string& basename,
					     bool emitObjectGroups = false);

	// Le meme export, mais les DEUX fichiers dans UNE archive ZIP : un OBJ ne peut
	// pas embarquer ses materiaux, il les reference par `mtllib`, donc un export
	// colore compte forcement deux fichiers. Les livrer zippes evite a l'appelant
	// de les gerer par paire (et a un navigateur d'enchainer deux telechargements).
	//
	// Les noms INTERNES a l'archive sont derives du nom de l'archive : `foo.zip`
	// contient `foo.obj` et `foo.mtl`, et la ligne `mtllib foo.mtl` resout donc
	// telle quelle apres extraction. Pas de .mtl dans l'archive si le maillage ne
	// porte aucun materiau.
	static int export_obj_zip (const Mesh& mesh, const char *filename,
				   bool emitObjectGroups = false);

	// Variante en MEMOIRE : renvoie les octets de l'archive, chaine vide en cas
	// d'echec. `basename` (sans extension) nomme les entrees internes. Utile la ou
	// il n'y a pas de fichier de destination -- typiquement le pont WebAssembly,
	// qui rend les octets au navigateur.
	static std::string export_obj_zip_bytes (const Mesh& mesh, const std::string& basename,
						 bool emitObjectGroups = false);

	// glTF BINAIRE (.glb) : geometrie ET materiaux dans un SEUL fichier, la ou
	// l'OBJ exige un .mtl compagnon. Une primitive par plage de materiau, les
	// accessors d'attributs partages (cf. mesh_io_gltf.cpp).
	//
	// La conversion d'unite et d'orientation est portee par le NOEUD ; les
	// coordonnees ecrites sont celles du maillage, comme a l'export OBJ.
	//
	// Images : les cinq cartes d'un MaterialPbr et la texture d'un MaterialTexture,
	// repetees en U et V, avec mipmaps ; une meme image n'est ecrite qu'une fois. Les
	// octets encodes (cgpbr::TextureRef::encoded) sont recopies s'ils sont un PNG ou un
	// JPEG ; a defaut, l'image est encodee en PNG, si le build a zlib. Une carte sans
	// image, ou sans le jeu d'UV qu'elle designe, n'est pas ecrite.
	//
	// `scale` multiplie l'echelle des NOEUDS (0,001 : millimetres -> metres), pour un
	// modele dont l'unite n'est pas le millimetre ; les sommets ecrits ne changent
	// pas. 1 : aucun effet.
	//
	// `report`, vide a l'entree, recoit ce que le fichier ne porte pas et le motif d'un
	// echec. Sans lui, les memes messages vont sur stderr.
	//
	// Chaine vide / -1 quand il n'y a aucun triangle a ecrire, quand `scale` n'est pas un
	// nombre fini strictement positif, quand la scene depasse 2 Gio ou la memoire
	// disponible, ou quand l'ecriture echoue. Un echec laisse intact le fichier qui
	// portait deja ce nom : l'ecriture se fait dans un fichier neuf,
	// `<filename>.<n>.part`, renomme a la fin.
	static int export_glb (const Mesh& mesh, const char *filename, double scale = 1.0,
			       ExportReport* report = nullptr);
	static std::string export_glb_bytes (const Mesh& mesh, double scale = 1.0, ExportReport* report = nullptr);

	// Plusieurs maillages dans UN .glb : un maillage et un noeud glTF par objet, dans
	// l'ordre, tous deux nommes `name`. Images et materiaux egaux sont ecrits une fois
	// pour toute la scene. Un maillage nul, sans triangle ou dont une position n'est
	// pas finie est ignore et signale.
	struct GlbObject
	{
		const Mesh *mesh = nullptr;
		std::string name;
	};
	static int export_glb (const std::vector<GlbObject>& objects, const char *filename, double scale = 1.0,
			       ExportReport* report = nullptr);
	static std::string export_glb_bytes (const std::vector<GlbObject>& objects, double scale = 1.0,
					     ExportReport* report = nullptr);

	// FBX (binaire et ASCII) via ufbx -- mesh_io_fbx.cpp, compile en natif ET
	// en WebAssembly. Repere converti en Z-up / millimetres, materiaux et carte
	// diffuse (embarquee ou a cote du fichier), UV par coin.
	//
	// import_fbx : la scene ENTIERE fusionnee en un seul maillage (0 / -1,
	// convention de load). C'est ce que sert Mesh::load, donc mesh.io.load.
	// import_fbx_parts : un Mesh par (noeud, maillage), ajoutes a `meshes` et
	// possedes par l'appelant ; c'est ce que sert VMeshesIO::load.
	static int import_fbx (Mesh& mesh, const char *filename);
	static bool import_fbx_parts (const char *filename, std::vector<Mesh*>& meshes);

	// 3ds Max (.max), PARTIEL -- mesh_io_max.cpp, natif seulement.
	//   R1 et R2 (1997-1999) : maillages, transformations, UV, groupes de lissage,
	//     Multi/Sub-Object ; materiaux Standard en MaterialPbr, texture de couleur
	//     et d'opacite comprise (cherchee a cote du fichier puis dans maps/), relief
	//     en carte de normales et tangentes, prets pour export_glb. Les materiaux ne sont pas dupliques par noeud ;
	//   versions suivantes : Editable Poly (sans modificateurs) et couleur diffuse
	//     des materiaux Standard.
	// Tout le reste est ignore ET signale sur stderr. Coordonnees reprises telles
	// quelles (unites systeme non lues). Memes conventions de retour que
	// import_fbx / import_fbx_parts.
	static int import_max (Mesh& mesh, const char *filename);
	static bool import_max_parts (const char *filename, std::vector<Mesh*>& meshes);

private:
	static int import_mtl (Mesh& mesh, const char *filename, const char *path);
	static int export_3ds (Mesh& mesh, const char *filename);
	static int import_asc (Mesh& mesh, const char *filename);
	static int export_asc (const Mesh& mesh, const char *filename);
	static int import_pset (Mesh& mesh, const char *filename);
	static int export_pset (const Mesh& mesh, const char *filename);
	static int export_dae (const Mesh& mesh, const char *filename);
	static int export_cpp (const Mesh& mesh, const char *filename);
	static int export_gts (const Mesh& mesh, const char *filename);
	static int import_off (Mesh& mesh, const char *filename);
	static int export_off (const Mesh& mesh, const char *filename);
	static int import_pgm (Mesh& mesh, const char *filename);
	static int import_pts (Mesh& mesh, const char *filename);
	static int export_pts (const Mesh& mesh, const char *filename);
	static int import_ply (Mesh& mesh, const char *filename);
	static int export_ply (const Mesh& mesh, const char *filename);
	static int import_stl (Mesh& mesh, const char *filename);          // auto-detects binary vs ASCII
	static int import_stl_ascii (Mesh& mesh, const char *filename);
	static int export_stl (const Mesh& mesh, const char *filename);          // ASCII STL (called by save() for .stl)
	static int import_u3d (Mesh& mesh, const char *filename);
	static int export_u3d (Mesh& mesh, const char *filename);
};
