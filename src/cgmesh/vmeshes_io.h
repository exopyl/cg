#pragma once

class VMeshes;
struct ExportReport;   // export_report.h

// Import / export (serialization) logic for VMeshes.
//
// All methods are static and operate on a VMeshes instance through its public
// API only (GetMeshes / AddMesh). This keeps the container class (VMeshes) free
// of format-specific I/O code, which lives here and in the format-specific
// translation units (vmeshes_io.cpp, mesh_io_3dm.cpp, vmeshes_io_occt.cpp).
class VMeshesIO
{
public:
	static bool load(VMeshes& vm, const char* filename);

	// Format selon l'extension : .obj, .stl (binaire) ou .glb. `report` : cf.
	// export_report.h ; remis a zero, il recoit le motif d'un echec ou ce que le fichier
	// ne porte pas. Un echec laisse intact le fichier deja present (part_file.h).
	static bool save(VMeshes& vm, const char* filename, ExportReport* report = nullptr);

	// GLB de toute la scene (MeshIO::export_glb, liste) : un noeud par maillage, sous
	// son nom, `object_<i>` a defaut. La geometrie est ecrite telle qu'elle est : une
	// scene normalisee sort normalisee.
	static bool export_glb(VMeshes& vm, const char* filename, double scale = 1.0,
	                       ExportReport* report = nullptr);

private:
	// OBJ import splitting each object ('o', or 'g' when the file has no 'o')
	// into its own Mesh. Vertices / UVs / materials are re-indexed per object
	// (OBJ indices are file-global). Implemented in vmeshes_io.cpp on top of the
	// single-mesh MeshIO::import_obj path.
	static bool import_obj(VMeshes& vm, const char* filename);
	static bool import_3ds(VMeshes& vm, const char* filename);
	static bool import_3dm(VMeshes& vm, const char* filename);
	static bool import_gltf(VMeshes& vm, const char* filename);
	// STEP / IGES import via OpenCASCADE. One Mesh per TopoDS_Face (the
	// CAD feature decomposition is preserved). When cgmesh is built
	// without CG_HAS_OCCT both fall through to a no-op stub returning
	// false. Implementations live in vmeshes_io_occt.cpp.
	static bool import_step(VMeshes& vm, const char* filename);
	static bool import_iges(VMeshes& vm, const char* filename);
	// 3MF import via lib3mf. Un Mesh par build item (la structure de la scene
	// 3MF est preservee : composants resolus, transformations appliquees).
	// Sans CG_HAS_LIB3MF, retombe sur un stub no-op renvoyant false.
	// Implementation dans vmeshes_io_3mf.cpp.
	static bool import_3mf(VMeshes& vm, const char* filename);
	// FBX import (binaire et ASCII) via ufbx (extern/ufbx). Un Mesh par
	// (noeud, maillage), repere converti en Z-up / millimetres, materiaux et
	// carte diffuse. Delegue a MeshIO::import_fbx_parts (mesh_io_fbx.cpp).
	static bool import_fbx(VMeshes& vm, const char* filename);
	// 3ds Max import PARTIEL (Editable Poly + materiau Standard), un Mesh par
	// noeud. Delegue a MeshIO::import_max_parts (mesh_io_max.cpp).
	static bool import_max(VMeshes& vm, const char* filename);

	static bool export_obj(VMeshes& vm, const char* filename, ExportReport* report);
	static bool export_stl(VMeshes& vm, const char* filename);          // ASCII STL : one solid block per Mesh
	static bool export_stl_binary(VMeshes& vm, const char* filename, ExportReport* report);   // Binary STL : single concatenated solid
	static bool export_ply(VMeshes& vm, const char* filename);
	static bool export_3ds(VMeshes& vm, const char* filename);
};
