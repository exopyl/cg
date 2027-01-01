#include "RemoteConsole.h"

#include "SinaiaFrame.h"
#include "wxOpenGLCanvas.h"

#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/material_pbr.h"
#include "../src/cgmesh/vmeshes.h"

// gl_wrapper.h AVANT tout en-tete wx : il tire <windows.h> et glad/wgl.h, dont
// l'ordre est impose.
#include "../src/cgre/gl_wrapper.h"
#include "../src/cgre/capabilities_manager.h"
#include "../src/cgre/material_renderer.h"
#include "../src/cgre/surface_program.h"
#include "../src/cgre/ssao.h"
#include "SsaoConsoleParse.h"
#include "ExportFormats.h"
#include "CallAndWait.h"
#include "../src/cgmesh/io_path_guard.h"

#include <wx/app.h>
#include <wx/string.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <future>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace {

// ----- main-thread marshaling -----------------------------------------------

// Closed by RemoteConsole::Stop, which joins the worker from the main thread.
sinaia::CallGate g_mainCalls;

// Runs `fn` on the main wx thread and blocks the calling (worker) thread
// until it returns. Template so we can return whatever type `fn` returns. An
// exception thrown by `fn`, or CallGate::Closed, is rethrown here (see
// DispatchOrError).
template <typename Fn>
auto callOnMain(Fn&& fn) -> decltype(fn())
{
    return g_mainCalls.Call([](auto&& task) { wxTheApp->CallAfter(task); }, std::forward<Fn>(fn));
}

std::string trim(const std::string& s)
{
    size_t a = 0;
    size_t b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t')) ++a;
    while (b > a && (s[b-1] == ' ' || s[b-1] == '\t')) --b;
    return s.substr(a, b - a);
}

// ----- handler helpers ------------------------------------------------------

// CIBLE des commandes qui inspectent ou modifient UN fichier.
//
// Regle (MyGLCanvas::GetTargetModel) : un seul modele dans la vue -> c'est lui,
// sans selection prealable ; plusieurs -> le modele selectionne. Plusieurs sans
// selection est un REFUS explicite, et non un repli sur le modele 0 : une
// commande mal ciblee doit se voir, pas rendre des compteurs plausibles.
struct TargetMeshes
{
    VMeshes*    meshes = nullptr;
    const char* err    = nullptr;
    explicit operator bool() const { return meshes != nullptr; }
};

TargetMeshes getTargetVMeshes(MyFrame* frame)
{
    if (!frame) return { nullptr, "ERR frame unavailable\n" };
    MyGLCanvas* canvas = frame->GetActiveCanvas();
    if (!canvas) return { nullptr, "ERR no active view\n" };
    if (VMeshes* vm = canvas->GetTargetMeshes())
        return { vm, nullptr };
    if (canvas->IsTargetAmbiguous())
        return { nullptr, "ERR several models loaded and none selected"
                          " -- use 'select N' to choose the target\n" };
    return { nullptr, "ERR no model loaded\n" };
}

std::string bboxLine(const BoundingBox& bb)
{
    if (bb.IsEmpty())
        return std::string("bbox empty\n");
    char buf[256];
    std::snprintf(buf, sizeof(buf), "bbox %g %g %g %g %g %g\n",
                  bb.GetMinX(), bb.GetMinY(), bb.GetMinZ(),
                  bb.GetMaxX(), bb.GetMaxY(), bb.GetMaxZ());
    return buf;
}

// ----- command handlers -----------------------------------------------------

std::string cmdInfo(MyFrame* frame)
{
    const TargetMeshes target = getTargetVMeshes(frame);
    if (!target) return target.err;
    VMeshes* vm = target.meshes;

    BoundingBox total;
    for (auto* m : vm->GetMeshes())
        if (m) total.AddBoundingBox(m->bbox());

    std::ostringstream os;
    os << "meshes " << vm->GetNMeshes() << "\n";
    os << "vertices " << vm->GetNVertices() << "\n";
    os << "faces " << vm->GetNFaces() << "\n";
    os << bboxLine(total);
    os << "OK\n";
    return os.str();
}

std::string cmdMesh(MyFrame* frame, int n)
{
    const TargetMeshes target = getTargetVMeshes(frame);
    if (!target) return target.err;
    VMeshes* vm = target.meshes;
    auto& meshes = vm->GetMeshes();
    if (n < 0 || (size_t)n >= meshes.size())
        return "ERR mesh index out of range\n";
    Mesh* m = meshes[n];
    if (!m) return "ERR mesh slot empty\n";

    std::ostringstream os;
    os << "name \"" << io_guard::utf8Text(m->GetName ()) << "\"\n";
    os << "vertices " << m->GetNVertices() << "\n";
    os << "faces " << m->GetNFaces() << "\n";
    os << "materials " << m->GetNMaterials() << "\n";
    os << bboxLine(m->bbox());
    os << "OK\n";
    return os.str();
}

std::string cmdFace(MyFrame* frame, int n, int f)
{
    const TargetMeshes target = getTargetVMeshes(frame);
    if (!target) return target.err;
    VMeshes* vm = target.meshes;
    auto& meshes = vm->GetMeshes();
    if (n < 0 || (size_t)n >= meshes.size())
        return "ERR mesh index out of range\n";
    Mesh* m = meshes[n];
    if (!m || f < 0 || (unsigned)f >= m->GetNFaces ())
        return "ERR face index out of range\n";

    auto face = m->FaceAt (f);
    if (!face || face->GetNVertices() < 3)
        return "ERR face is not a triangle\n";

    const unsigned int a = face->GetVertex(0);
    const unsigned int b = face->GetVertex(1);
    const unsigned int c = face->GetVertex(2);

    std::ostringstream os;
    os << "vertices " << a << " " << b << " " << c << "\n";
    os << "positions\n";
    for (unsigned int vi : {a, b, c})
    {
        if (vi >= m->GetNVertices ()) { os << "  invalid\n"; continue; }
        char buf[128];
        std::snprintf(buf, sizeof(buf), "  %g %g %g\n",
                      m->GetVertices ()[3*vi], m->GetVertices ()[3*vi+1], m->GetVertices ()[3*vi+2]);
        os << buf;
    }
    if (!m->GetFaceNormals ().empty() && (unsigned)f * 3 + 2 < m->GetFaceNormals ().size())
    {
        char buf[128];
        std::snprintf(buf, sizeof(buf), "face_normal %g %g %g\n",
                      m->GetFaceNormals ()[3*f], m->GetFaceNormals ()[3*f+1], m->GetFaceNormals ()[3*f+2]);
        os << buf;
    }
    os << "material " << static_cast<int>(face->GetMaterialId()) << "\n";
    os << "OK\n";
    return os.str();
}

std::string cmdVertex(MyFrame* frame, int n, int v)
{
    const TargetMeshes target = getTargetVMeshes(frame);
    if (!target) return target.err;
    VMeshes* vm = target.meshes;
    auto& meshes = vm->GetMeshes();
    if (n < 0 || (size_t)n >= meshes.size())
        return "ERR mesh index out of range\n";
    Mesh* m = meshes[n];
    if (!m || v < 0 || (unsigned)v >= m->GetNVertices ())
        return "ERR vertex index out of range\n";

    std::ostringstream os;
    char buf[160];
    std::snprintf(buf, sizeof(buf), "position %g %g %g\n",
                  m->GetVertices ()[3*v], m->GetVertices ()[3*v+1], m->GetVertices ()[3*v+2]);
    os << buf;
    if (!m->GetVertexNormals ().empty() && (unsigned)v * 3 + 2 < m->GetVertexNormals ().size())
    {
        std::snprintf(buf, sizeof(buf), "normal %g %g %g\n",
                      m->GetVertexNormals ()[3*v], m->GetVertexNormals ()[3*v+1], m->GetVertexNormals ()[3*v+2]);
        os << buf;
    }
    if (!m->GetTextureCoordinates ().empty() && (unsigned)v * 2 + 1 < m->GetTextureCoordinates ().size())
    {
        std::snprintf(buf, sizeof(buf), "uv %g %g\n",
                      m->GetTextureCoordinates ()[2*v], m->GetTextureCoordinates ()[2*v+1]);
        os << buf;
    }
    os << "OK\n";
    return os.str();
}

std::string cmdMaterial(MyFrame* frame, int n, int matId)
{
    const TargetMeshes target = getTargetVMeshes(frame);
    if (!target) return target.err;
    VMeshes* vm = target.meshes;
    auto& meshes = vm->GetMeshes();
    if (n < 0 || (size_t)n >= meshes.size())
        return "ERR mesh index out of range\n";
    Mesh* m = meshes[n];
    if (!m || matId < 0 || (unsigned)matId >= m->GetNMaterials())
        return "ERR material index out of range\n";
    Material* mat = m->GetMaterial(matId);
    if (!mat) return "ERR material slot empty\n";

    std::ostringstream os;
    os << "name \"" << io_guard::utf8Text(mat->GetName()) << "\"\n";
    const MaterialType t = mat->GetType();
    const char* tname = "MATERIAL_NONE";
    if (t == MATERIAL_COLOR)     tname = "MATERIAL_COLOR";
    if (t == MATERIAL_COLOR_ADV) tname = "MATERIAL_COLOR_ADV";
    if (t == MATERIAL_TEXTURE)   tname = "MATERIAL_TEXTURE";
    if (t == MATERIAL_PBR)       tname = "MATERIAL_PBR";
    os << "type " << tname << "\n";

    // MATERIAL_PBR : decrit par ses PROPRES champs, et non par sa projection
    // Phong, AVANT la cascade de dynamic_cast qui suit -- celle-ci ne connait
    // que les classes historiques et rendrait « MATERIAL_NONE », faux et non
    // vide. Ce bloc rend ce que le fichier dit, facteurs metallique et rugosite
    // compris, precisement ce que la projection Phong jette.
    if (const MaterialPbr* pbr = dynamic_cast<const MaterialPbr*>(mat))
    {
        const cgpbr::Factors& f = pbr->GetFactors();
        char buf[220];
        std::snprintf(buf, sizeof(buf), "baseColor %g %g %g %g\n",
                      f.baseColor[0], f.baseColor[1], f.baseColor[2], f.baseColor[3]);
        os << buf;
        std::snprintf(buf, sizeof(buf), "emissive %g %g %g\n",
                      f.emissive[0], f.emissive[1], f.emissive[2]);
        os << buf;
        std::snprintf(buf, sizeof(buf), "metallic %g\nroughness %g\n",
                      f.metallic, f.roughness);
        os << buf;
        std::snprintf(buf, sizeof(buf),
                      "normalScale %g\nocclusionStrength %g\nalphaCutoff %g\n",
                      f.normalScale, f.occlusionStrength, f.alphaCutoff);
        os << buf;
        const char* am = (pbr->GetAlphaMode() == cgpbr::AlphaMode::mask)  ? "MASK"
                       : (pbr->GetAlphaMode() == cgpbr::AlphaMode::blend) ? "BLEND"
                                                                          : "OPAQUE";
        os << "alphaMode " << am << "\n";
        os << "doubleSided " << (pbr->IsDoubleSided() ? 1 : 0) << "\n";

        static const char* const kSlotNames[] = {
            "base_color", "normal", "metallic_roughness", "occlusion", "emissive"
        };
        // Table INDEXEE PAR MapSlot : un emplacement ajoute a l'enumeration
        // (clearcoat, specular...) ferait lire kSlotNames hors bornes et
        // passerait un pointeur indetermine a %s, sans un mot du compilateur.
        //
        // ⚠ CE QUE LA GARDE NE COUVRE PAS : elle protege le CARDINAL, pas
        // l'ORDRE. Reordonner MapSlot laisse `count == 5` et fait afficher les
        // mauvais libelles -- defaut cosmetique, invisible a la compilation.
        // L'ordre de cette table doit suivre celui de l'enumeration.
        static_assert (std::size (kSlotNames)
                           == static_cast<std::size_t>(cgpbr::MapSlot::count),
                       "kSlotNames doit couvrir exactement cgpbr::MapSlot");
        for (int s = 0; s < static_cast<int>(cgpbr::MapSlot::count); ++s)
        {
            const cgpbr::MapSlot slot = static_cast<cgpbr::MapSlot>(s);
            if (!pbr->HasMap(slot))
                continue;
            const cgpbr::TextureRef& ref = pbr->GetMap(slot);
            std::snprintf(buf, sizeof(buf), "map %s \"%s\" %s uv%u\n",
                          kSlotNames[s], io_guard::utf8Text(ref.name).c_str(),
                          (ref.colorSpace == cgpbr::ColorSpace::srgb) ? "sRGB" : "linear",
                          (unsigned)ref.uvSet);
            os << buf;
        }
        os << "OK\n";
        return os.str();
    }

    if (auto* ext = dynamic_cast<MaterialColorExt*>(mat))
    {
        char buf[160];
        std::snprintf(buf, sizeof(buf), "ambient %g %g %g %g\n",
                      ext->m_fAmbient[0], ext->m_fAmbient[1], ext->m_fAmbient[2], ext->m_fAmbient[3]);
        os << buf;
        std::snprintf(buf, sizeof(buf), "diffuse %g %g %g %g\n",
                      ext->m_fDiffuse[0], ext->m_fDiffuse[1], ext->m_fDiffuse[2], ext->m_fDiffuse[3]);
        os << buf;
        std::snprintf(buf, sizeof(buf), "specular %g %g %g %g\n",
                      ext->m_fSpecular[0], ext->m_fSpecular[1], ext->m_fSpecular[2], ext->m_fSpecular[3]);
        os << buf;
        std::snprintf(buf, sizeof(buf), "emission %g %g %g %g\n",
                      ext->m_fEmission[0], ext->m_fEmission[1], ext->m_fEmission[2], ext->m_fEmission[3]);
        os << buf;
        std::snprintf(buf, sizeof(buf), "shininess %g\n", ext->m_fShininess[0]);
        os << buf;
    }
    else if (auto* col = dynamic_cast<MaterialColor*>(mat))
    {
        char buf[160];
        std::snprintf(buf, sizeof(buf), "color %g %g %g %g\n",
                      col->GetFloatRed(), col->GetFloatGreen(), col->GetFloatBlue(), col->GetFloatAlpha());
        os << buf;
    }
    os << "OK\n";
    return os.str();
}

std::string cmdFlip(MyFrame* frame, int n)
{
    if (!frame) return "ERR frame unavailable\n";

    struct Res { int faces; const char* err; };

    const Res result = callOnMain([frame, n]() -> Res {
        const TargetMeshes target = getTargetVMeshes(frame);
        if (!target) return { 0, target.err };
        auto& meshes = target.meshes->GetMeshes();
        if (n < 0 || (size_t)n >= meshes.size()) return { 0, "ERR mesh index out of range\n" };
        Mesh* m = meshes[n];
        if (!m) return { 0, "ERR mesh index out of range\n" };

        for (unsigned int i = 0; i < m->GetNFaces (); ++i)
        {
            auto face = m->FaceAt (i);
            if (!face || face->GetNVertices() != 3) continue;
            const unsigned int v1 = face->GetVertex(1);
            const unsigned int v2 = face->GetVertex(2);
            face->SetVertex(1, v2);
            face->SetVertex(2, v1);
        }
        m->ComputeNormals();
        m->IncrementRevision();

        if (MyGLCanvas* c = frame->GetActiveCanvas())
            c->Refresh(false);

        return Res{ static_cast<int>(m->GetNFaces ()), nullptr };
    });

    if (result.err) return result.err;

    std::ostringstream os;
    os << "flipped " << result.faces << " faces of mesh " << n << "\n";
    os << "OK\n";
    return os.str();
}

// BASE DE COUPE : bascule / interroge l'affichage du tapis quadrille.
//
// On passe par MyFrame::SetCuttingMat plutot que par MyGLCanvas::ChangeCuttingMat.
// Le detour n'est pas gratuit : c'est la fenetre qui remet a jour le bouton de la
// barre d'outils ET la case du menu. Basculer le canvas directement changerait
// bien le rendu, mais laisserait les deux commandes annoncer l'etat inverse --
// une console de mise au point qui desynchronise l'interface qu'elle sert a
// examiner.
std::string cmdCuttingMat(MyFrame* frame, const std::string& arg)
{
    if (!frame) return "ERR frame unavailable\n";

    int want = -1;                      // -1 : bascule
    if (arg == "on")       want = 1;
    else if (arg == "off") want = 0;
    else if (!arg.empty()) return "ERR usage: cuttingmat [on|off]\n";

    struct State { int on; float level; };
    const State st = callOnMain([frame, want]() -> State {
        MyGLCanvas* c = frame->GetActiveCanvas();
        if (!c) return { -1, 0.f };
        frame->SetCuttingMat(want < 0 ? !c->GetCuttingMat() : (want != 0));
        return { c->GetCuttingMat() ? 1 : 0, c->GetCuttingMatLevel() };
    });

    if (st.on < 0) return "ERR no active view\n";

    // La COTE est rapportee avec l'etat : c'est elle qui dit que le tapis suit le
    // modele, et elle doit valoir le minimum Z que `info` annonce.
    std::ostringstream os;
    os << "cuttingmat " << (st.on ? "on" : "off")
       << " (level Z = " << st.level << " mm)\nOK\n";
    return os.str();
}

// RAMENER SUR Z = 0 : deplace le Model N (indice du panneau « Models ») pour que
// le minimum Z de sa bbox tombe sur zero. Rend le deplacement applique, ce qui en
// fait un oracle utilisable depuis un script : la cote annoncee doit valoir
// l'oppose du minimum Z d'avant.
//
// Sans rapport avec la base de coupe : celle-ci se pose d'elle-meme sur le minimum
// Z de la scene visible, donc le modele repose dessus quoi qu'il arrive.
std::string cmdDrop(MyFrame* frame, int n)
{
    if (!frame) return "ERR frame unavailable\n";

    struct Res { int code; float dz; };
    const Res r = callOnMain([frame, n]() -> Res {
        MyGLCanvas* c = frame->GetActiveCanvas();
        if (!c || !c->GetVModels()) return { -1, 0.f };
        Model* mdl = c->GetVModels()->GetModel((size_t)n);
        if (!mdl) return { -2, 0.f };
        return { 0, c->MoveModelToZeroLevel(mdl) };
    });

    if (r.code == -1) return "ERR no model loaded\n";
    if (r.code == -2) return "ERR model index out of range\n";

    std::ostringstream os;
    os << "moved model " << n << " by " << r.dz << " mm in Z\nOK\n";
    return os.str();
}

// NORMALISER : recentre le modele et amene sa plus grande dimension a la taille
// visee par VMeshes::kNormalizedSize. Passe par la fenetre, qui rafraichit en plus
// le panneau des cotes.
std::string cmdNormalize(MyFrame* frame)
{
    if (!frame) return "ERR frame unavailable\n";

    // Normalize porte sur la VUE ENTIERE et non sur un fichier (voir
    // MyGLCanvas::ApplyNormalization) : la garde est donc celle de la scene, et
    // cette commande n'a pas de cible a designer.
    const bool ok = callOnMain([frame]() -> bool {
        MyGLCanvas* c = frame->GetActiveCanvas();
        if (!c || !c->GetVModels() || c->GetVModels()->GetNModels() == 0) return false;
        frame->NormalizeActiveModel();
        return true;
    });

    if (!ok) return "ERR no model loaded\n";
    return "normalized\nOK\n";
}

// Treatments > Split components, sur le modele CIBLE (voir 'select').
std::string cmdSplit(MyFrame* frame)
{
    if (!frame) return "ERR frame unavailable\n";
    wxString message;
    const bool ok = callOnMain([frame, &message]() -> bool {
        return frame->SplitTargetComponents(message);
    });
    const std::string text = message.utf8_string();
    if (!ok) return "ERR " + text + "\n";
    return "split " + text + "\nOK\n";
}

// Treatments > Repair, sur le modele CIBLE (voir 'select').
std::string cmdRepair(MyFrame* frame)
{
    if (!frame) return "ERR frame unavailable\n";
    wxString message;
    const bool ok = callOnMain([frame, &message]() -> bool {
        return frame->RepairTargetMeshes(message);
    });
    const std::string text = message.utf8_string();
    if (!ok) return "ERR " + text + "\n";
    return "repair " + text + "\nOK\n";
}

// SELECTION : designe le modele que les commandes « un fichier » adressent --
// info, mesh, face, vertex, material, flip, et les traitements du menu. Sans
// argument, rend la selection courante. C'est l'equivalent scripte du clic dans
// le panneau « Models », et le seul moyen de lever l'ambiguite d'une vue
// multi-fichiers sans souris.
//
// Passe par MyFrame::SelectModelByIndex plutot que par MyGLCanvas::SetSelectedModel :
// la fenetre remet a jour « Models » (ligne en gras) et « Model information », que
// le canvas seul laisserait sur l'ancienne selection.
std::string cmdSelect(MyFrame* frame, const std::string& arg)
{
    if (!frame) return "ERR frame unavailable\n";

    struct Res { int code; long index; std::size_t count; std::string name; };

    if (arg.empty())
    {
        const Res r = callOnMain([frame]() -> Res {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c || !c->GetVModels()) return { -1, -1, 0, std::string() };
            VModels* scene = c->GetVModels();
            const Model* target = c->GetTargetModel();
            long idx = -1;
            for (std::size_t i = 0; i < scene->GetNModels(); ++i)
                if (scene->GetModel(i) == target) { idx = (long)i; break; }
            return { 0, idx, scene->GetNModels(),
                     target ? target->m_name : std::string() };
        });

        if (r.code == -1) return "ERR no active view\n";

        std::ostringstream os;
        os << "models " << r.count << "\n";
        if (r.index < 0)
            os << "selected none"
               << (r.count > 1 ? "  (several models loaded -- use 'select N')" : "")
               << "\n";
        else
            os << "selected " << r.index << " \"" << r.name << "\"\n";
        os << "OK\n";
        return os.str();
    }

    // VIDER la selection. C'est le seul moyen, sans souris, de placer la vue dans
    // le cas AMBIGU -- plusieurs fichiers, aucun selectionne -- et donc de verifier
    // que les commandes « un fichier » refusent au lieu de designer le modele 0.
    if (arg == "none")
    {
        const bool ok = callOnMain([frame]() -> bool {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return false;
            c->SetSelectedModel(nullptr);
            frame->RefreshModelSelection();   // « Models » et « Model information » suivent
            return true;
        });
        if (!ok) return "ERR no active view\n";
        return "selected none\nOK\n";
    }

    char* end = nullptr;
    const long n = std::strtol(arg.c_str(), &end, 10);
    if (!end || *end != '\0')
        return "ERR usage: select [N|none]   (N = model index, as in 'drop N')\n";

    const Res r = callOnMain([frame, n]() -> Res {
        MyGLCanvas* c = frame->GetActiveCanvas();
        if (!c || !c->GetVModels()) return { -1, n, 0, std::string() };
        const std::size_t count = c->GetVModels()->GetNModels();
        if (n < 0 || !frame->SelectModelByIndex((std::size_t)n))
            return { -2, n, count, std::string() };
        const Model* sel = c->GetSelectedModel();
        return { 0, n, count, sel ? sel->m_name : std::string() };
    });

    if (r.code == -1) return "ERR no model loaded\n";
    if (r.code == -2)
    {
        std::ostringstream os;
        os << "ERR model index " << n << " out of range (scene has " << r.count
           << (r.count == 1 ? " model" : " models") << ", valid 0.."
           << (r.count ? r.count - 1 : 0) << ")\n";
        return os.str();
    }

    std::ostringstream os;
    os << "selected " << r.index << " \"" << r.name << "\"\nmodels " << r.count << "\nOK\n";
    return os.str();
}

std::string cmdOpen(MyFrame* frame, const std::string& path)
{
    if (!frame) return "ERR frame unavailable\n";

    // Un .scad refuse ou en echec n'ouvre aucun onglet : la reponse le dit, avec
    // le motif sur une ligne. Les autres formats ouvrent un onglet meme en echec
    // de lecture, et repondent encore « opened » (dette debt_sinaia.md §6).
    struct Res { bool exists; bool scadFailed; std::string why; };
    const Res r = callOnMain([frame, &path]() -> Res {
        const wxString wxPath = wxString::FromUTF8(path.c_str());
        if (!wxFileExists(wxPath))
            return { false, false, std::string() };
        const sinaia::ModelLoadResult loaded = frame->LoadModelFile(wxPath);
        if (loaded.ok || !sinaia::IsScadFile(wxPath))
            return { true, false, std::string() };
        wxString why = loaded.cancelled ? wxString(wxT("cancelled")) : loaded.error;
        why.Replace(wxT("\r"), wxT(""));
        why.Replace(wxT("\n"), wxT(" | "));
        return { true, true, std::string(why.utf8_string()) };
    });

    if (!r.exists)
        return "ERR open failed (file not found?): " + path + "\n";
    if (r.scadFailed)
        return "ERR open failed: " + path + " -- " + r.why + "\n";
    return "opened " + path + "\nOK\n";
}

// AJOUTER un fichier a la vue COURANTE, sans remplacer la scene ni renormaliser :
// le pendant scripte du glisser-deposer depuis le panneau des fichiers.
//
// C'est l'instrument qui manquait : sans lui, une scene multi-fichiers -- le cas
// d'usage meme du pivot par modele -- n'etait pas constructible depuis la console,
// donc « la bonne cible est-elle choisie ? » n'etait pas mesurable. `open` ouvre
// un ONGLET, il ne superpose pas.
std::string cmdAppend(MyFrame* frame, const std::string& path)
{
    if (!frame) return "ERR frame unavailable\n";

    struct Res { int code; std::size_t count; };
    const Res r = callOnMain([frame, &path]() -> Res {
        MyGLCanvas* c = frame->GetActiveCanvas();
        if (!c) return { -1, 0 };
        const wxString wxPath = wxString::FromUTF8(path.c_str());
        if (!wxFileExists(wxPath))
            return { -2, 0 };
        if (!c->AppendModel(wxPath))
            return { -3, 0 };
        return { 0, c->GetVModels() ? c->GetVModels()->GetNModels() : 0 };
    });

    if (r.code == -1) return "ERR no active view (open a model first)\n";
    if (r.code == -2) return "ERR append failed (file not found): " + path + "\n";
    if (r.code == -3) return "ERR append failed (unsupported or empty file): " + path + "\n";

    std::ostringstream os;
    os << "appended " << path << "\nmodels " << r.count << "\nOK\n";
    return os.str();
}

// ENREGISTRER le modele cible, par le meme code que File > Save As. Toutes les
// pertes sont rendues, une par ligne : `loss <nature> <message>`.
std::string cmdSave(MyFrame* frame, const std::string& path)
{
    if (!frame) return "ERR frame unavailable\n";
    if (!io_guard::isUtf8(path))
        return "ERR save failed: the path is not valid UTF-8: " + io_guard::logText(path) + "\n";

    struct Res { bool ok; ExportReport report; };
    const Res r = callOnMain([frame, &path]() -> Res {
        Res res{};
        res.ok = frame->SaveActiveModel(wxString::FromUTF8(path), res.report);
        return res;
    });

    if (!r.ok)
        return "ERR save failed: " + path + " -- " + r.report.error + "\n";
    std::ostringstream os;
    os << "saved " << path << "\n";
    for (const ExportIssue& issue : r.report.issues)
        os << "loss " << exportIssueKindName(issue.kind) << " " << issue.message << "\n";
    os << "OK\n";
    return os.str();
}

std::string cmdScreenshot(MyFrame* frame, const std::string& path)
{
    if (!frame) return "ERR frame unavailable\n";

    struct Res { bool ok; int w; int h; };

    Res r = callOnMain([frame, &path]() -> Res {
        MyGLCanvas* c = frame->GetActiveCanvas();
        if (!c) return { false, 0, 0 };
        int w = 0, h = 0;
        c->GetClientSize(&w, &h);
        const wxString wxPath = wxString::FromUTF8(path.c_str());
        const bool ok = c->SaveScreenshot(wxPath);
        return { ok, w, h };
    });

    if (!r.ok)
    {
        std::ostringstream os;
        os << "ERR screenshot failed (path=" << path << ")\n";
        return os.str();
    }
    std::ostringstream os;
    os << "written " << r.w << "x" << r.h << " RGB -> " << path << "\n";
    os << "OK\n";
    return os.str();
}

// CANAL D'INSPECTION DU PROGRAMME PBR -- reserve R28.
//
// Le chemin PBR n'etait garde par AUCUN harnais : les quatre existants passent
// tous par le chemin non-PBR, et E3b comme E4 ont ete mesures a la main. Cette
// commande est ce qui rend le cinquieme harnais possible.
//
// CE QU'ELLE PRODUIT EST UN MASQUE, pas une image. `metallic` ecrit le canal B
// de la carte MR, multiplie par son facteur : la MEME grandeur que le fragment
// consomme pour choisir entre reflectance et diffuse. La segmentation qui en
// sort est donc celle du materiau, et elle ne bouge pas avec les lumieres.
//
// Elle remplace un seuil de chroma dont le SIGNE du resultat etait fonction du
// reglage -- ecart bois - ferrures de -0,1204 a 0,10 et +0,0849 a 0,30 sur la
// meme image.
std::string cmdPbrChannel(MyFrame* frame, const std::string& arg)
{
    if (!frame) return "ERR frame unavailable\n";

    cgre::PbrChannel want = cgre::PbrChannel::off;
    if      (arg == "off"       || arg.empty()) want = cgre::PbrChannel::off;
    else if (arg == "metallic")  want = cgre::PbrChannel::metallic;
    else if (arg == "roughness") want = cgre::PbrChannel::roughness;
    else if (arg == "normal")    want = cgre::PbrChannel::normal;
    else if (arg == "base")      want = cgre::PbrChannel::base;
    else if (arg == "emissive")  want = cgre::PbrChannel::emissive;
    else return "ERR usage: pbrchannel [metallic|roughness|normal|base|emissive|off]\n";

    // LE REDESSIN EST INDISPENSABLE : l'uniforme n'est pose qu'au dessin de la
    // plage suivante, et une capture prise sans lui rendrait l'image d'avant.
    const bool ok = callOnMain([frame, want]() -> bool {
        cgre::SetPbrChannel(want);
        MyGLCanvas* c = frame->GetActiveCanvas();
        if (!c) return false;
        c->Refresh(false);
        c->Update();
        return true;
    });

    if (!ok) return "ERR no active view\n";
    return "pbrchannel " + (arg.empty() ? std::string("off") : arg) + "\nOK\n";
}

// ENVIRONNEMENT ANALYTIQUE DU PROGRAMME PBR.
//
// `env off` n'attenue pas le degrade : il fait SAUTER le bloc dans le fragment.
// C'est ce qui rend la bascule utilisable comme detecteur -- l'image doit alors
// etre, au bit pres, celle du meme programme sans terme d'environnement.
//
// `env <ciel> <sol>` prend deux radiances. Elles ne sont pas bornees a 1 : rien
// n'interdit un ciel plus lumineux qu'un blanc diffus, et c'est l'ecretage final
// du fragment qui decide. Le refus porte sur le NEGATIF, qui n'a pas de sens.
std::string cmdEnv(MyFrame* frame, const std::string& arg)
{
    if (!frame) return "ERR frame unavailable\n";

    cgre::PbrEnvironment env = cgre::GetPbrEnvironment();

    if (arg == "off")      { env.enabled = false; }
    else if (arg == "on")  { env.enabled = true; }
    else if (arg.empty())  { /* releve seul */ }
    else
    {
        std::istringstream in(arg);
        double sky = 0.0, ground = 0.0;
        if (!(in >> sky >> ground))
            return "ERR usage: env [on|off|<sky> <ground>]\n";
        if (sky < 0.0 || ground < 0.0)
            return "ERR radiance must not be negative\n";
        env.sky     = (float) sky;
        env.ground  = (float) ground;
        env.enabled = true;
    }

    const bool ok = callOnMain([frame, env]() -> bool {
        cgre::SetPbrEnvironment(env);
        MyGLCanvas* c = frame->GetActiveCanvas();
        if (!c) return false;
        c->Refresh(false);
        c->Update();
        return true;
    });

    if (!ok) return "ERR no active view\n";

    std::ostringstream os;
    os << "env " << (env.enabled ? "on" : "off")
       << " sky " << env.sky << " ground " << env.ground << "\nOK" << "\n";
    return os.str();
}

// SURBRILLANCE DE SURVOL -- reserve R23.
//
// Les aretes jaunes de l'AABB du modele sous le curseur entrent dans la capture
// comme n'importe quel autre pixel. Un passage de shader-captures.ps1 a rendu
// 18 appariements sur 24 pour cette seule raison, et l'appariement R10 echoue
// alors SANS INDIQUER POURQUOI -- il constate une difference d'image.
//
// Une commande plutot qu'un deplacement de curseur : parquer le pointeur depend
// de la geometrie de l'ecran, de la taille de la fenetre et de ce que fait
// l'environnement pendant la serie. Ceci ne depend de rien.
std::string cmdHover(MyFrame* frame, const std::string& arg)
{
    if (!frame) return "ERR frame unavailable\n";

    int want = -1;                      // -1 : bascule
    if      (arg == "on")  want = 1;
    else if (arg == "off") want = 0;
    else if (!arg.empty()) return "ERR usage: hover [on|off]\n";

    struct Res { int code; int on; };
    const Res r = callOnMain([frame, want]() -> Res {
        MyGLCanvas* c = frame->GetActiveCanvas();
        if (!c) return { -1, 0 };
        c->SetHoverHighlight(want < 0 ? !c->GetHoverHighlight() : (want != 0));
        return { 0, c->GetHoverHighlight() ? 1 : 0 };
    });

    if (r.code < 0) return "ERR no active view\n";
    return std::string("hover ") + (r.on ? "on" : "off") + "\nOK\n";
}

// ---------------------------------------------------------------------------
//  RELEVE DES CAPACITES GL
// ---------------------------------------------------------------------------
// Une decision de conception qui repose sur une limite du materiel -- combien
// d'unites de texture, combien d'attributs generiques, combien de memoire -- ne
// vaut que si la limite a ete RELEVEE.
//
// LE CONTEXTE GL DOIT ETRE COURANT. Un glGetIntegerv sans contexte ne rend pas
// d'erreur : il rend n'importe quoi, en silence. Le fil de la console n'est pas
// le fil de rendu, d'ou le callOnMain ET le SetCurrent -- l'un ne remplace pas
// l'autre, comme le fait deja SaveScreenshot. Le retour de SetCurrent est teste :
// sans lui, un echec d'activation rendrait des limites a zero, c'est-a-dire
// exactement le chiffre qui se lit comme une mesure.
//
// CE QUE LE RELEVE N'INVENTE PAS. Quand une grandeur depend d'une extension de
// pilote absente, ou d'une version de GL qui ne la definit pas, la ligne le DIT.
// Rendre un zero, ou une valeur par defaut plausible, serait pire que se taire.
std::string cmdCaps(MyFrame* frame)
{
    if (!frame) return "ERR frame unavailable\n";

    struct Caps
    {
        bool        ok = false;
        std::string version, glsl, vendor, renderer, memory;
        GLint texImageUnits = 0, combinedTexImageUnits = 0;
        int   pbrTangentLoc = -1;
        MaterialRenderer::TextureStats textures;
        GLint maxTextureSize = 0, maxVertexAttribs = 0;
        std::string profile;
        int         pendingErrors = 0;
        std::string pendingCodes;
        unsigned    ssaoDrained = 0;
    };

    const Caps c = callOnMain([frame]() -> Caps {
        Caps out;
        MyGLCanvas* canvas = frame->GetActiveCanvas();
        if (!canvas || !canvas->m_context) return out;
        if (!canvas->SetCurrent(*canvas->m_context)) return out;

        // VIDER LA FILE D'ABORD : ce qui s'y trouve a ete produit par le rendu,
        // pas par ce releve. C'est le compteur que `glcheck` envoie dans la
        // fenetre de journalisation, que la console ne restitue pas.
        //
        // BORNE, la meme que CheckGlErrors : sans contexte courant, certains
        // pilotes rendent GL_INVALID_OPERATION a chaque appel sans jamais vider
        // la file. Ici la boucle s'execute sur le fil principal pendant que le
        // fil de la console attend son resultat -- une boucle infinie gelerait
        // l'interface ET le socket, et aucun `quit` ne passerait plus.
        const int kMaxErrors = 16;
        std::ostringstream codes;
        for (int i = 0; i < kMaxErrors; ++i)
        {
            const GLenum e = glGetError();
            if (e == GL_NO_ERROR) break;
            if (out.pendingErrors++) codes << " ";
            codes << "0x" << std::hex << (unsigned)e << std::dec;
        }
        out.pendingCodes = codes.str();
        // En vue de diagnostic, la pre-passe de l'AO ecran vide la file avant de
        // rendre : ces erreurs-la sont comptees par elle, pas ici.
        out.ssaoDrained = canvas->GetScreenSpaceAOStatus().foreignGlErrors;

        auto str = [](GLenum name) -> std::string {
            const GLubyte* s = glGetString(name);
            return s ? std::string((const char*)s) : std::string("(null)");
        };
        out.version  = str(GL_VERSION);
        out.glsl     = str(GL_SHADING_LANGUAGE_VERSION);
        out.vendor   = str(GL_VENDOR);
        out.renderer = str(GL_RENDERER);

        glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS,          &out.texImageUnits);
        glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &out.combinedTexImageUnits);
        glGetIntegerv(GL_MAX_TEXTURE_SIZE,                 &out.maxTextureSize);
        glGetIntegerv(GL_MAX_VERTEX_ATTRIBS,               &out.maxVertexAttribs);

        // GL_CONTEXT_PROFILE_MASK n'existe qu'a partir de GL 3.2. Le seuil se lit
        // sur la chaine DEJA relevee ci-dessus, et non par un second appel a
        // glGetString au travers d'un atof sans garde nulle.
        //
        // En deca de 3.2 la notion de profil n'existe pas : la ligne rend `n/a`
        // et non `compatibility`, qui serait une affirmation et non un releve.
        const double glVersion = out.version.empty() ? 0.0 : std::atof(out.version.c_str());
        if (glVersion >= 3.2)
        {
            GLint mask = 0;
            glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &mask);
            if (glGetError() != GL_NO_ERROR)          out.profile = "unknown (query refused)";
            else if (mask & GL_CONTEXT_COMPATIBILITY_PROFILE_BIT) out.profile = "compatibility";
            else if (mask & GL_CONTEXT_CORE_PROFILE_BIT)          out.profile = "core";
            else                                                  out.profile = "unknown (empty mask)";
        }
        else
        {
            out.profile = "n/a (GL < 3.2)";
        }

        // Location de l'attribut generique de tangente du programme PBR. Elle
        // vaut -1 tant qu'aucun materiau PBR n'a ete dessine : le programme est
        // construit paresseusement, et cette commande ne le force pas -- le
        // releve dirait alors autre chose que ce que la session rend.
        out.pbrTangentLoc = cgre::PbrTangentAttribLocation ();

        // OBJETS DE TEXTURE VIVANTS. Releve et non deduit : le nombre de
        // materiaux multiplie par le nombre de cartes ne vaut que sans partage,
        // et c'est justement ce que la mutualisation change.
        out.textures = MaterialRenderer::getInstance()->GetTextureStats ();

        CapabilitiesManager::getInstance()->GetMemoryInfo(out.memory);
        out.ok = true;
        return out;
    });

    if (!c.ok) return "ERR no active view, no GL context, or context activation failed\n";

    std::ostringstream os;
    os << "gl_version "   << c.version  << "\n";
    os << "glsl_version " << c.glsl     << "\n";
    os << "vendor "       << c.vendor   << "\n";
    os << "renderer "     << c.renderer << "\n";
    os << "profile "      << c.profile  << "\n";
    os << "max_texture_image_units "          << c.texImageUnits         << "\n";
    os << "max_combined_texture_image_units " << c.combinedTexImageUnits << "\n";
    os << "max_texture_size "                 << c.maxTextureSize        << "\n";
    os << "max_vertex_attribs "               << c.maxVertexAttribs      << "\n";

    // La reserve R2 se clot ici plutot que dans la fenetre de journalisation,
    // que cette console ne restitue pas : en profil de compatibilite, la
    // location 0 est aliasee sur gl_Vertex et detruirait la geometrie.
    os << "pbr_tangent_attrib_location " << c.pbrTangentLoc;
    if (c.pbrTangentLoc < 0) os << "  (PBR program not built yet)";
    os << "\n";

    // `uses` est le nombre d'objets qu'il aurait fallu sans partage : l'ecart
    // avec `objects` EST le gain. `bytes` borne la demande de VRAM -- quatre
    // octets par texel et le tiers des mipmaps -- et ne mesure pas l'occupation,
    // que le pilote pade et compresse a sa guise.
    os << "texture_objects " << c.textures.objects << "\n";
    os << "texture_uses "    << c.textures.uses    << "\n";
    os << "texture_vram_theoretical_mib "
       << std::fixed << std::setprecision(1)
       << (double)c.textures.bytes / (1024.0 * 1024.0) << std::defaultfloat << "\n";

    if (c.memory.empty())
    {
        // GetMemoryInfo ne sait lire que NVX_gpu_memory_info : une chaine vide
        // signifie extension absente, et non memoire nulle.
        os << "memory unavailable (driver extension NVX_gpu_memory_info absent)\n";
    }
    else
    {
        std::istringstream lines(c.memory);
        std::string line;
        while (std::getline(lines, line))
            if (!line.empty()) os << "memory " << line << "\n";
    }

    os << "gl_errors_pending " << c.pendingErrors;
    if (!c.pendingCodes.empty()) os << " " << c.pendingCodes;
    os << "\n";
    os << "ssao_drained_gl_errors " << c.ssaoDrained
       << "  (queued errors drained by the screen-space AO pre-pass in a diagnostic view)\n";
    os << "OK\n";
    return os.str();
}

// EXTRUSION SVG, la forme scriptee du menu « Geometry > From SVG ». Elle emprunte
// le meme code -- MyFrame::AddSvgExtrusionTab -- et les memes valeurs
// d'extrusion, hauteur et tolerance d'aplatissement comprises.
//
// ELLE NE REND PAS LE MEME MAILLAGE POUR AUTANT, et c'est le sens du mode.
// `colored` active SvgExtrudeOptions::perShapeMaterials, qui ne gouverne pas que
// la couleur : il fait passer l'extrusion d'une tessellation MONOLITHIQUE a un
// Append PAR GROUPE (import_svg.cpp, perGroupAppend). Les comptes de sommets et
// de faces different donc des deux cotes. `plain` reproduit exactement le
// maillage du menu -- c'est le seul moyen scripte de l'observer.
//
// Le defaut est `colored` : la commande existe pour atteindre le MaterialColor,
// seule classe de materiau qu'aucun format de fichier n'apporte. Tout
// importateur de maillage produit un MaterialColorExt ou un MaterialTexture.
std::string cmdSvgExtrude(MyFrame* frame, const std::string& args)
{
    if (!frame) return "ERR frame unavailable\n";

    std::istringstream iss(args);
    std::string path, mode;
    iss >> path >> mode;
    if (path.empty()) return "ERR usage: svgextrude PATH [plain|colored]\n";
    if (mode.empty()) mode = "colored";
    if (mode != "plain" && mode != "colored")
        return "ERR usage: svgextrude PATH [plain|colored]\n";

    const bool perShapeMaterials = (mode == "colored");

    struct Res { int code; std::size_t meshes; unsigned int materials; };

    const Res r = callOnMain([frame, &path, perShapeMaterials]() -> Res {
        const wxString wxPath = wxString::FromUTF8(path.c_str());
        // Meme garde que `open` : un chemin absent se refuse avant tout travail.
        if (!wxFileExists(wxPath)) return { -1, 0, 0 };
        if (!frame->AddSvgExtrusionTab(wxPath, perShapeMaterials))
            return { -2, 0, 0 };

        MyGLCanvas* c = frame->GetActiveCanvas();
        // Une commande mal ciblee doit se VOIR : un onglet cree mais introuvable
        // rendrait ici des compteurs a zero, parfaitement plausibles et faux.
        if (!c || !c->GetVModels()) return { -3, 0, 0 };

        std::size_t  meshes = 0;
        unsigned int materials = 0;
        for (const auto& mdl : c->GetVModels()->GetModels())
            for (auto* mesh : mdl->m_meshes.GetMeshes())
                if (mesh) { ++meshes; materials += mesh->GetNMaterials(); }
        return { 0, meshes, materials };
    });

    if (r.code == -1) return "ERR svgextrude failed (file not found): " + path + "\n";
    if (r.code == -2)
        return "ERR svgextrude failed (unreadable, or no fillable shape): " + path + "\n";
    if (r.code == -3) return "ERR svgextrude: tab created but no active view\n";

    std::ostringstream os;
    os << "extruded " << path << "\nmode " << mode << "\nmeshes " << r.meshes
       << "\nmaterials " << r.materials << "\nOK\n";
    return os.str();
}

// ---------------------------------------------------------------------------
//  HARNAIS DE CAPTURES : camera deterministe, bascules d'affichage, controle GL
// ---------------------------------------------------------------------------
// Une capture de reference n'est un oracle que si elle est reproductible. Il
// faut donc pouvoir poser exactement le meme point de vue et les memes options
// d'affichage d'une execution a l'autre -- ce que la souris et les menus ne
// permettent pas. Avec `open`, `screenshot` et ces trois commandes, un script
// peut balayer N modeles x M reglages et comparer aux images de reference.
//
// C'est aussi le seul filet de ce module : cgre n'a aucun test, et la seule
// facon de juger un rendu reste de le regarder.

// Champs d'orientation communs a `camera show`, `mode`, `orient` et `orbit`,
// une valeur par ligne.
void appendOrientation(std::ostringstream& os, const MyGLCanvas::CameraInfo& info)
{
    os << "rotation_mode " << Ctrackball::RotationModeName(info.rotationMode) << "\n";
    os << "azimuth_deg "    << info.azimuthDeg   << "\n";
    os << "elevation_deg "  << info.elevationDeg << "\n";
    os << "roll_deg "       << info.rollDeg      << "\n";
}

// Facteur de ralentissement de la rotation au centre de l'image : `camera slow`
// et premier temps de `camera orbit`. `hitName` est copie sur le thread
// principal : le Model touche n'est plus garanti vivant ici.
void appendSlowdown(std::ostringstream& os, const MyGLCanvas::SlowdownProbe& probe,
                    const std::string& hitName)
{
    os << "slow_reason " << MyGLCanvas::SlowdownSourceName(probe.slowdown.source) << "\n";
    os << "slow_t "      << probe.slowdown.t << "\n";
    os << "slow_d "      << probe.slowdown.d << "\n";
    os << "slow_s "      << probe.slowdown.s << "\n";
    os << "clipped_hit " << (probe.clippedHit ? 1 : 0) << "\n";
    if (probe.model)
        os << "hit " << (hitName.empty() ? std::string("unnamed") : hitName) << "\n";
}

std::string cmdCamera(MyFrame* frame, const std::string& args)
{
    if (!frame) return "ERR frame unavailable\n";

    std::istringstream iss(args);
    std::string sub;
    iss >> sub;

    if (sub.empty() || sub == "show")
    {
        MyGLCanvas::CameraInfo info;
        const bool ok = callOnMain([frame, &info]() -> bool {
            MyGLCanvas* c = frame->GetActiveCanvas();
            return c && c->GetCameraInfo(info);
        });
        if (!ok) return "ERR no active view\n";

        // Une valeur par ligne, « cle valeurs » : un script lit un champ sans
        // decouper une phrase. L'ancienne forme (« camera zoom = Z ») n'avait
        // aucun consommateur -- verifie sur les scripts du depot.
        std::ostringstream os;
        os << "pivot "        << info.pivot[0] << " " << info.pivot[1] << " " << info.pivot[2] << "\n";
        os << "eye "          << info.eye[0]   << " " << info.eye[1]   << " " << info.eye[2]   << "\n";
        os << "distance "     << info.distance << "\n";
        os << "zoom "         << -info.distance << "\n";
        os << "near "         << info.zNear << "\n";
        os << "far "          << info.zFar  << "\n";
        // Les deux spheres : celle de PROFONDEUR (centre + rayon) fixe near/far,
        // celle de CADRAGE (rayon seul, centree sur le pivot) borne le dolly.
        // Le centre de profondeur n'est pas l'origine du monde : sans lui, un
        // script ne peut pas verifier que les plans encadrent bien la scene.
        os << "scene_center "   << info.sceneCenter[0] << " " << info.sceneCenter[1]
                                << " " << info.sceneCenter[2] << "\n";
        os << "scene_radius "   << info.sceneRadius << "\n";
        os << "framing_radius " << info.framingRadius << "\n";
        os << "fov_y_deg "      << info.fovYDeg << "\n";
        os << "viewport "     << info.viewportWidth << " " << info.viewportHeight << "\n";
        appendOrientation(os, info);
        os << "rotation_slowdown " << info.rotationSlowdown << "\n";
        os << "pan_slowdown " << info.panSlowdown << "\n";
        os << "OK\n";
        return os.str();
    }

    // MODE DE ROTATION du bouton gauche, sur la vue ACTIVE. Rien n'est ecrit
    // dans les preferences : un script ne modifie pas celles de l'utilisateur.
    // Passer en platine redresse la vue (roll_deg 0).
    if (sub == "mode")
    {
        std::string mode;
        iss >> mode;
        if (!mode.empty() && mode != "turntable" && mode != "trackball")
            return "ERR usage: camera mode [turntable|trackball]\n";

        MyGLCanvas::CameraInfo info;
        const bool ok = callOnMain([frame, mode, &info]() -> bool {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return false;
            if (mode == "turntable")
                c->SetRotationMode(Ctrackball::RotationMode::Turntable);
            else if (mode == "trackball")
                c->SetRotationMode(Ctrackball::RotationMode::Trackball);
            return c->GetCameraInfo(info);
        });
        if (!ok) return "ERR no active view\n";
        std::ostringstream os;
        appendOrientation(os, info);
        os << "OK\n";
        return os.str();
    }

    // REDRESSEMENT de l'horizon (Ctrackball::straighten_horizon), dans les deux
    // modes : roulis retire, direction de vue, pivot et distance conserves.
    if (sub == "straighten")
    {
        MyGLCanvas::CameraInfo info;
        const bool ok = callOnMain([frame, &info]() -> bool {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return false;
            c->StraightenHorizon();
            return c->GetCameraInfo(info);
        });
        if (!ok) return "ERR no active view\n";
        std::ostringstream os;
        os << "camera straighten\n";
        appendOrientation(os, info);
        os << "OK\n";
        return os.str();
    }

    // PLATINE Z-UP : la fonction meme du geste platine, sans roulis. Pivot et
    // distance inchanges.
    if (sub == "orient")
    {
        float az = 0.f, el = 0.f;
        iss >> az >> el;
        if (iss.fail()) return "ERR usage: camera orient AZ EL   (degrees, Z up, EL in [-90, 90])\n";
        MyGLCanvas::CameraInfo info;
        const bool ok = callOnMain([frame, az, el, &info]() -> bool {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return false;
            c->SetCameraTurntable(az, el);
            return c->GetCameraInfo(info);
        });
        if (!ok) return "ERR no active view\n";
        std::ostringstream os;
        os << "camera orient " << az << " " << el << "\n";
        appendOrientation(os, info);
        os << "OK\n";
        return os.str();
    }

    // GLISSER GAUCHE scripte : meme chemin que la souris (MyGLCanvas::OrbitDrag),
    // premier temps compris. Le pixel d'enfoncement vaut le centre du viewport
    // par defaut ; STEPS evenements de deplacement (1 par defaut).
    if (sub == "orbit")
    {
        float dx = 0.f, dy = 0.f;
        iss >> dx >> dy;
        if (iss.fail())
            return "ERR usage: camera orbit DX DY [PX PY] [STEPS]   (screen pixels, y downwards)\n";
        // Arguments facultatifs : STEPS seul, PX PY, ou PX PY STEPS. Chaque jeton
        // est lu en entier, sans reste : « 2.5 » n'est pas un nombre de pas.
        const char* kOrbitUsage =
            "ERR usage: camera orbit DX DY [PX PY] [STEPS]   (screen pixels, y downwards; "
            "STEPS integer in [1, 10000])\n";
        const auto readFloat = [](const std::string& token, float& out) -> bool {
            std::istringstream in(token);
            in >> out;
            return !in.fail() && (in >> std::ws).eof();
        };
        const auto readSteps = [](const std::string& token, int& out) -> bool {
            std::istringstream in(token);
            long value = 0;
            in >> value;
            if (in.fail() || !(in >> std::ws).eof() || value < 1 || value > 10000)
                return false;
            out = (int)value;
            return true;
        };

        float px = 0.f, py = 0.f;
        bool hasPress = false;
        int steps = 1;
        {
            std::vector<std::string> extra;
            std::string token;
            while (iss >> token) extra.push_back(token);
            bool ok = true;
            if (extra.size() == 1)
                ok = readSteps(extra[0], steps);
            else if (extra.size() == 2 || extra.size() == 3)
            {
                ok = readFloat(extra[0], px) && readFloat(extra[1], py);
                hasPress = true;
                if (ok && extra.size() == 3)
                    ok = readSteps(extra[2], steps);
            }
            else if (!extra.empty())
                ok = false;
            if (!ok)
                return kOrbitUsage;
        }

        struct Reply { bool ok = false; bool held = false; MyGLCanvas::SlowdownProbe r; std::string hit; MyGLCanvas::CameraInfo info; float px = 0.f, py = 0.f; };
        const Reply rep = callOnMain([frame, dx, dy, px, py, hasPress, steps]() -> Reply {
            Reply out;
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return out;
            int w = 0, h = 0;
            c->GetClientSize(&w, &h);
            out.px = hasPress ? px : 0.5f * (float)w;
            out.py = hasPress ? py : 0.5f * (float)h;
            const MyGLCanvas::OrbitDragStatus status = c->OrbitDrag(out.px, out.py, dx, dy, steps, &out.r);
            out.held = (status == MyGLCanvas::OrbitDragStatus::ButtonHeld);
            if (status != MyGLCanvas::OrbitDragStatus::Ok) return out;
            if (out.r.model) out.hit = out.r.model->m_name;
            out.ok = c->GetCameraInfo(out.info);
            return out;
        });
        if (rep.held) return "ERR mouse button held on the view\n";
        if (!rep.ok) return "ERR no active view\n";

        std::ostringstream os;
        os << "camera orbit " << dx << " " << dy << " " << rep.px << " " << rep.py << " " << steps << "\n";
        appendSlowdown(os, rep.r, rep.hit);
        os << "pivot "    << rep.info.pivot[0] << " " << rep.info.pivot[1] << " " << rep.info.pivot[2] << "\n";
        os << "distance " << rep.info.distance << "\n";
        appendOrientation(os, rep.info);
        os << "OK\n";
        return os.str();
    }

    if (sub == "reset")
    {
        const bool ok = callOnMain([frame]() -> bool {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return false;
            c->ResetCamera();
            return true;
        });
        return ok ? "camera reset\nOK\n" : "ERR no active view\n";
    }

    if (sub == "azel")
    {
        float az = 0.f, el = 0.f;
        iss >> az >> el;
        if (iss.fail()) return "ERR usage: camera azel AZ EL   (degrees)\n";
        const bool ok = callOnMain([frame, az, el]() -> bool {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return false;
            c->SetCameraOrientation(az, el);
            return true;
        });
        if (!ok) return "ERR no active view\n";
        std::ostringstream os;
        os << "camera azel " << az << " " << el << "\nOK\n";
        return os.str();
    }

    if (sub == "zoom")
    {
        float z = 0.f;
        iss >> z;
        if (iss.fail()) return "ERR usage: camera zoom Z   (negative = further away)\n";
        const bool ok = callOnMain([frame, z]() -> bool {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return false;
            c->SetCameraZoom(z);
            return true;
        });
        if (!ok) return "ERR no active view\n";
        std::ostringstream os;
        os << "camera zoom " << z << "\nOK\n";
        return os.str();
    }

    // Forme POSITIVE de `camera zoom`. Les deux coexistent : le signe de `zoom`
    // est un contrat documente (negatif = plus loin), et le changer casserait
    // tout appelant ecrit contre lui.
    if (sub == "dist")
    {
        float d = 0.f;
        iss >> d;
        if (iss.fail() || !(d > 0.f))
            return "ERR usage: camera dist D   (D > 0, world units; same as 'camera zoom -D')\n";

        // La distance appliquee peut differer de celle demandee : set_zoom la
        // borne contre le rayon de scene. C'est elle qu'on rapporte.
        const float applied = callOnMain([frame, d]() -> float {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return 0.f;
            c->SetCameraZoom(-d);
            return -c->GetCameraZoom();
        });
        if (applied <= 0.f) return "ERR no active view\n";
        std::ostringstream os;
        os << "camera dist " << applied << "\nOK\n";
        return os.str();
    }

    // PIVOT : le centre d'orbite. `camera pivot X Y Z` le pose sans toucher a la
    // distance -- choisir autour de quoi on tourne n'est pas choisir de combien
    // on recule. `camera pivot auto` recadre sur la bbox agregee visible, ce que
    // fait aussi `camera reset`, mais SANS remettre l'orientation a zero.
    if (sub == "pivot")
    {
        std::string mode;
        iss >> mode;

        if (mode == "auto")
        {
            const bool ok = callOnMain([frame]() -> bool {
                MyGLCanvas* c = frame->GetActiveCanvas();
                return c && c->FrameVisibleScene();
            });
            if (!ok) return "ERR no active view, or no visible model to frame\n";
            return "camera pivot auto\nOK\n";
        }

        // RECENTRER SUR UN MODELE, par son indice dans la scene -- le meme que
        // `drop N` et que le panneau "Models". Pendant scripte de la touche F.
        //
        // Un indice hors bornes est une ERREUR explicite et non un repli sur la
        // scene entiere : un script qui se trompe d'indice doit s'en apercevoir,
        // pas recevoir un cadrage plausible.
        if (mode == "model")
        {
            long   n     = -1;
            bool   parsed = false;
            {
                std::string tok;
                iss >> tok;
                if (!tok.empty())
                {
                    char* end = nullptr;
                    n = std::strtol(tok.c_str(), &end, 10);
                    parsed = (end && *end == '\0');
                }
            }
            if (!parsed)
                return "ERR usage: camera pivot model N   (N = model index, as in 'drop N')\n";

            struct Res { int code; std::size_t count; float r; };
            const Res r = callOnMain([frame, n]() -> Res {
                MyGLCanvas* c = frame->GetActiveCanvas();
                if (!c || !c->GetVModels()) return { -1, 0, 0.f };
                const std::size_t count = c->GetVModels()->GetNModels();
                if (n < 0 || (std::size_t)n >= count) return { -2, count, 0.f };
                if (!c->FrameModelByIndex((std::size_t)n)) return { -3, count, 0.f };
                MyGLCanvas::CameraInfo info;
                c->GetCameraInfo(info);
                return { 0, count, info.framingRadius };
            });

            if (r.code == -1) return "ERR no model loaded\n";
            if (r.code == -2)
            {
                std::ostringstream os;
                os << "ERR model index " << n << " out of range (scene has " << r.count
                   << (r.count == 1 ? " model" : " models") << ", valid 0.."
                   << (r.count ? r.count - 1 : 0) << ")\n";
                return os.str();
            }
            if (r.code == -3) return "ERR model has no geometry to frame (empty or degenerate bbox)\n";

            std::ostringstream os;
            os << "camera pivot model " << n << "\nframing_radius " << r.r << "\nOK\n";
            return os.str();
        }

        // CADRER SUR LA BASE DE COUPE. Le tapis reste hors de la sphere de
        // cadrage : on le vise, on ne l'y fait pas entrer (Q-2).
        if (mode == "mat")
        {
            struct Res { int code; float r; };
            const Res r = callOnMain([frame]() -> Res {
                MyGLCanvas* c = frame->GetActiveCanvas();
                if (!c) return { -1, 0.f };
                if (!c->FrameCuttingMat()) return { -2, 0.f };
                MyGLCanvas::CameraInfo info;
                c->GetCameraInfo(info);
                return { 0, info.framingRadius };
            });
            if (r.code == -1) return "ERR no active view\n";
            if (r.code == -2) return "ERR cutting mat has no extent\n";
            std::ostringstream os;
            os << "camera pivot mat\nframing_radius " << r.r << "\nOK\n";
            return os.str();
        }

        // POSER LE PIVOT SUR LA SURFACE SOUS UN PIXEL -- le pendant scripte de
        // Alt + clic gauche.
        //
        // Elle appelle SetPivotFromPixel, le point d'entree du geste, et NON une
        // replique de son calcul : une replique mesurerait sa propre exactitude,
        // pas celle du geste. Le `t` et le point d'impact sont rendus parce que
        // le critere les demande -- « le pivot est sur le rayon de
        // `camera unproject PX PY`, a la distance t » ne se verifie pas sans eux.
        if (mode == "pick")
        {
            float px = 0.f, py = 0.f;
            iss >> px >> py;
            if (iss.fail())
                return "ERR usage: camera pivot pick PX PY   (viewport pixels, y downwards)\n";

            // Le nom du modele touche est lu DANS le lambda, sur le thread
            // principal : la scene peut etre remplacee entre deux commandes, et
            // un Model* rapporte ici serait deja pendouillant.
            struct Reply { MyGLCanvas::PivotPick pick; std::string hit; };
            const Reply r = callOnMain([frame, px, py]() -> Reply {
                Reply out;
                MyGLCanvas* c = frame->GetActiveCanvas();
                if (!c) return out;                    // status reste NoView
                out.pick = c->SetPivotFromPixel(px, py);
                if (out.pick.model) out.hit = out.pick.model->m_name;
                return out;
            });

            std::ostringstream os;
            switch (r.pick.status)
            {
            case MyGLCanvas::PivotPickStatus::NoView:
                return "ERR no active view, or viewport is empty\n";
            case MyGLCanvas::PivotPickStatus::OutOfViewport:
                os << "ERR pixel " << px << " " << py << " is outside the viewport (0.."
                   << r.pick.viewportWidth << " x 0.." << r.pick.viewportHeight << ")\n";
                return os.str();
            case MyGLCanvas::PivotPickStatus::NoHit:
                os << "ERR no surface under pixel " << px << " " << py
                   << " (pivot unchanged)\n";
                return os.str();
            default:
                break;
            }

            os << "pixel " << std::fixed << std::setprecision(3) << px << " " << py << "\n";
            os.unsetf(std::ios::floatfield);
            os << std::setprecision(6);
            os << "pivot " << r.pick.point[0] << " " << r.pick.point[1] << " "
               << r.pick.point[2] << "\n";
            os << "t " << r.pick.t << "\n";
            os << "hit " << (r.hit.empty() ? std::string("unnamed") : r.hit) << "\n";
            os << "viewport " << r.pick.viewportWidth << " " << r.pick.viewportHeight << "\n";
            os << "OK\n";
            return os.str();
        }

        // Relecture depuis le debut de l'argument : `mode` a deja consomme X.
        std::istringstream coords(args);
        std::string skip;
        float x = 0.f, y = 0.f, z = 0.f;
        coords >> skip >> x >> y >> z;
        if (coords.fail())
            return "ERR usage: camera pivot X Y Z | camera pivot auto | "
                   "camera pivot model N | camera pivot mat | "
                   "camera pivot pick PX PY\n";

        const bool ok = callOnMain([frame, x, y, z]() -> bool {
            MyGLCanvas* c = frame->GetActiveCanvas();
            return c && c->SetCameraPivot(x, y, z);
        });
        if (!ok) return "ERR no active view\n";
        std::ostringstream os;
        os << "camera pivot " << x << " " << y << " " << z << "\nOK\n";
        return os.str();
    }

    // DIAGNOSTIC DE LA ROTATION RALENTIE : ce que le premier glisser gauche
    // figerait sur la vue courante (MyGLCanvas::ProbeRotationSlowdown). Rien
    // n'est modifie : ni le pivot, ni la vue, ni le facteur du dernier geste.
    if (sub == "slow")
    {
        struct Reply { MyGLCanvas::SlowdownProbe r; std::string hit; float last = 1.f; float lastPan = 1.f; };
        const Reply rep = callOnMain([frame]() -> Reply {
            Reply out;
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return out;                    // valid reste false
            out.r = c->ProbeRotationSlowdown();
            if (out.r.model) out.hit = out.r.model->m_name;
            MyGLCanvas::CameraInfo info;
            if (c->GetCameraInfo(info))
            {
                out.last    = info.rotationSlowdown;
                out.lastPan = info.panSlowdown;
            }
            return out;
        });
        if (!rep.r.valid)
            return "ERR no active view\n";

        std::ostringstream os;
        appendSlowdown(os, rep.r, rep.hit);
        os << "rotation_slowdown " << rep.last << "\n";
        os << "pan_slowdown " << rep.lastPan << "\n";
        os << "OK\n";
        return os.str();
    }

    // PANORAMIQUE scripte, en PIXELS ecran, au pas brut. Il emprunte le meme
    // point d'entree que le glisser du bouton du milieu, donc le critere « un
    // point du plan du pivot reste sous le curseur » porte sur la loi reelle et
    // non sur une replique ; le glisser y entre avec son facteur s.
    if (sub == "pan")
    {
        float dx = 0.f, dy = 0.f;
        iss >> dx >> dy;
        if (iss.fail())
            return "ERR usage: camera pan DX DY   (screen pixels, y downwards)\n";

        const bool ok = callOnMain([frame, dx, dy]() -> bool {
            MyGLCanvas* c = frame->GetActiveCanvas();
            return c && c->PanCamera(dx, dy);
        });
        if (!ok) return "ERR no active view\n";
        std::ostringstream os;
        os << "camera pan " << dx << " " << dy << "\nOK\n";
        return os.str();
    }

    // PROJECTION monde -> pixels : l'instrument des criteres exprimes en pixels.
    // Origine en HAUT A GAUCHE, comme les evenements souris.
    if (sub == "project")
    {
        float x = 0.f, y = 0.f, z = 0.f;
        iss >> x >> y >> z;
        if (iss.fail())
            return "ERR usage: camera project X Y Z   (world point -> viewport pixels)\n";

        const float world[3] = { x, y, z };
        const MyGLCanvas::ProjectedPoint p = callOnMain([frame, &world]() -> MyGLCanvas::ProjectedPoint {
            MyGLCanvas* c = frame->GetActiveCanvas();
            return c ? c->ProjectPoint(world) : MyGLCanvas::ProjectedPoint();
        });

        std::ostringstream os;
        switch (p.status)
        {
        case MyGLCanvas::ProjectStatus::NoCamera:
            return "ERR no active view\n";
        case MyGLCanvas::ProjectStatus::EmptyViewport:
            return "ERR viewport is empty (window minimised?)\n";
        case MyGLCanvas::ProjectStatus::BehindEye:
            os << "ERR point is behind the eye (clip w = " << p.eyeDepth << ")\n";
            return os.str();
        case MyGLCanvas::ProjectStatus::ClippedByNear:
            os << "ERR point is in front of the near plane (eye depth = " << p.eyeDepth
               << ", ndc z = " << p.ndcZ << ")\n";
            return os.str();
        default:
            break;
        }

        os << "world " << x << " " << y << " " << z << "\n";
        os << "pixel " << std::fixed << std::setprecision(3)
           << p.pixelX << " " << p.pixelY << "\n";
        os << "center " << 0.5f * p.viewportWidth << " " << 0.5f * p.viewportHeight << "\n";
        os.unsetf(std::ios::floatfield);
        os << std::setprecision(6);
        os << "ndc " << p.ndcX << " " << p.ndcY << " " << p.ndcZ << "\n";
        os << "depth " << p.eyeDepth << "\n";
        os << "viewport " << p.viewportWidth << " " << p.viewportHeight << "\n";
        if (p.status == MyGLCanvas::ProjectStatus::OkBeyondFar)
            os << "note beyond the far plane (not drawn)\n";
        os << "OK\n";
        return os.str();
    }

    // DEPROJECTION pixels -> rayon monde : l'INVERSE de `camera project`, et le
    // seul moyen d'exercer le picking sans souris.
    //
    // Deux criteres reposent dessus :
    //   - l'aller-retour : le rayon rendu pour le pixel que `camera project`
    //     donne d'un point monde doit repasser par ce point. Controle NUMERIQUE,
    //     scriptable, qui ne depend d'aucun pixel de rendu ;
    //   - la fraicheur : une orientation posee par `camera azel` ne declenche
    //     qu'un Refresh(false), qui PLANIFIE la peinture sans l'executer. Un
    //     rayon construit depuis l'etat GL lirait l'image precedente.
    if (sub == "unproject")
    {
        float px = 0.f, py = 0.f;
        iss >> px >> py;
        if (iss.fail())
            return "ERR usage: camera unproject PX PY   (viewport pixels, y downwards)\n";

        // Le nom du modele touche est lu SUR LE THREAD PRINCIPAL, avec le rayon :
        // la scene peut etre remplacee entre deux commandes, et un Model* rendu
        // ici serait deja pendouillant.
        struct Reply { MyGLCanvas::PickedRay ray; std::string hit; };
        const Reply r = callOnMain([frame, px, py]() -> Reply {
            Reply out;
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return out;
            out.ray = c->UnprojectPixel(px, py);
            if (out.ray.model) out.hit = out.ray.model->m_name;
            return out;
        });

        if (!r.ray.valid)
            return "ERR no active view, or viewport is empty\n";

        std::ostringstream os;
        os << "pixel " << std::fixed << std::setprecision(3) << px << " " << py << "\n";
        os.unsetf(std::ios::floatfield);
        os << std::setprecision(6);
        os << "origin "    << r.ray.origin[0]    << " " << r.ray.origin[1]    << " " << r.ray.origin[2]    << "\n";
        os << "direction " << r.ray.direction[0] << " " << r.ray.direction[1] << " " << r.ray.direction[2] << "\n";
        os << "hit " << (r.hit.empty() ? std::string("none") : r.hit) << "\n";
        os << "viewport " << r.ray.viewportWidth << " " << r.ray.viewportHeight << "\n";
        os << "OK\n";
        return os.str();
    }

    return "ERR usage: camera [show|reset|mode [turntable|trackball]|straighten|orient AZ EL|"
           "orbit DX DY [PX PY] [STEPS]|azel AZ EL|zoom Z|dist D|pivot X Y Z|pivot auto|"
           "pivot model N|pivot mat|pivot pick PX PY|slow|pan DX DY|project X Y Z|"
           "unproject PX PY]\n";
}

std::string cmdShading(MyFrame* frame, const std::string& arg)
{
    if (!frame) return "ERR frame unavailable\n";

    // -1 : pas de changement, on se contente de rapporter.
    int want = -1;
    if      (arg == "materials")    want = (int)CG_shading_mode::Materials;
    else if (arg == "neutral")      want = (int)CG_shading_mode::Neutral;
    else if (arg == "vertexcolors") want = (int)CG_shading_mode::VertexColors;
    else if (arg == "materialsnopbr" || arg == "nopbr")
                                    want = (int)CG_shading_mode::MaterialsNoPbr;
    else if (!arg.empty())
        return "ERR usage: shading [materials|neutral|vertexcolors|materialsnopbr]\n";

    const int mode = callOnMain([frame, want]() -> int {
        MyGLCanvas* c = frame->GetActiveCanvas();
        if (!c) return -1;
        if (want >= 0) c->SetShadingMode((CG_shading_mode)want);
        return (int)c->GetShadingMode();
    });

    if (mode < 0) return "ERR no active view\n";

    const char* name = (mode == (int)CG_shading_mode::Neutral)        ? "neutral"
                     : (mode == (int)CG_shading_mode::VertexColors)   ? "vertexcolors"
                     : (mode == (int)CG_shading_mode::MaterialsNoPbr) ? "materialsnopbr"
                                                                      : "materials";
    return std::string("shading ") + name + "\nOK\n";
}

std::string cmdToggle(MyFrame* frame, const std::string& args)
{
    if (!frame) return "ERR frame unavailable\n";

    std::istringstream iss(args);
    std::string what, state;
    iss >> what >> state;

    if (what.empty())
        return "ERR usage: toggle fill|wireframe|points|warning|repere|grid|lighting [on|off]\n";

    int want = -1;                      // -1 : bascule
    if      (state == "on")  want = 1;
    else if (state == "off") want = 0;
    else if (!state.empty())
        return "ERR usage: toggle WHAT [on|off]\n";

    // -1 : vue absente ; -2 : nom inconnu.
    const int result = callOnMain([frame, what, want]() -> int {
        MyGLCanvas* c = frame->GetActiveCanvas();
        if (!c) return -1;

        // `Change*` bascule ; pour forcer un etat on ne bascule que si l'etat
        // courant differe de celui demande. C'est ce qui rend un script
        // idempotent, donc rejouable.
        auto apply = [want](bool current, auto change) {
            if (want < 0 || (want != 0) != current) change();
        };

        if      (what == "fill")      apply(c->GetFill(),      [c]{ c->ChangeFill(); });
        else if (what == "wireframe") apply(c->GetWireframe(), [c]{ c->ChangeWireframe(); });
        else if (what == "points")    apply(c->GetPoint(),     [c]{ c->ChangePoint(); });
        else if (what == "warning")   apply(c->GetWarning(),   [c]{ c->ChangeWarning(); });
        else if (what == "repere")    apply(c->GetRepere(),    [c]{ c->ChangeRepere(); });
        else if (what == "grid")      apply(c->GetGrid(),      [c]{ c->ChangeGrid(); });
        else if (what == "lighting")  c->SetLighting(want < 0 ? !c->GetLighting() : (want != 0));
        else return -2;

        if      (what == "fill")      return c->GetFill()      ? 1 : 0;
        else if (what == "wireframe") return c->GetWireframe() ? 1 : 0;
        else if (what == "points")    return c->GetPoint()     ? 1 : 0;
        else if (what == "warning")   return c->GetWarning()   ? 1 : 0;
        else if (what == "repere")    return c->GetRepere()    ? 1 : 0;
        else if (what == "grid")      return c->GetGrid()      ? 1 : 0;
        return c->GetLighting() ? 1 : 0;
    });

    if (result == -1) return "ERR no active view\n";
    if (result == -2)
        return "ERR unknown toggle: " + what
             + " (fill|wireframe|points|warning|repere|grid|lighting)\n";

    return "toggle " + what + " " + (result ? "on" : "off") + "\nOK\n";
}

// ---------------------------------------------------------------------------
//  OCCLUSION AMBIANTE PAR SOMMET
// ---------------------------------------------------------------------------
// Seul acces a l'AO par sommet (aucune entree de menu), avec deux
// instruments : `ao fill V`, qui pose une AO CONSTANTE (le cas ou la reponse du
// rendu est connue : 1 = image sans AO, 0 = ambiante et diffuse eteintes), et
// `ao wait`, qui attend la fin d'un calcul en mesurant au passage le temps de
// reponse du fil UI.

// Lecture d'un jeton ENTIER : un caractere restant apres le nombre est un refus.
bool parseIntToken(const std::string& token, int& out)
{
    std::istringstream in(token);
    char rest = 0;
    return static_cast<bool>(in >> out) && !(in >> rest);
}

bool parseDoubleToken(const std::string& token, double& out)
{
    std::istringstream in(token);
    char rest = 0;
    return static_cast<bool>(in >> out) && !(in >> rest);
}

std::string aoStatus(MyFrame* frame)
{
    struct Res
    {
        bool view = false, running = false;
        MyGLCanvas::AOReport report;
        VertexAOParams params;
        const char* targetErr = nullptr;
        unsigned meshes = 0, meshesWithAO = 0;
        std::size_t vertices = 0, aoVertices = 0, zeros = 0, ones = 0;
        double sum = 0.0;
        float lo = 1.f, hi = 0.f;
    };
    const Res r = callOnMain([frame]() -> Res {
        Res s;
        s.params = frame->GetAmbientOcclusionParams();
        MyGLCanvas* c = frame->GetActiveCanvas();
        if (!c) return s;
        s.view    = true;
        s.running = c->IsAmbientOcclusionRunning();
        s.report  = c->GetLastAmbientOcclusionReport();
        const TargetMeshes target = getTargetVMeshes(frame);
        if (!target) { s.targetErr = target.err; return s; }
        for (Mesh* m : target.meshes->GetMeshes())
        {
            if (!m) continue;
            ++s.meshes;
            s.vertices += m->GetNVertices();
            if (!m->IsVertexAmbientOcclusionValid()) continue;
            ++s.meshesWithAO;
            for (float v : m->GetVertexAmbientOcclusion())
            {
                ++s.aoVertices;
                s.sum += v;
                s.zeros += (v == 0.f) ? 1 : 0;
                s.ones  += (v == 1.f) ? 1 : 0;
                s.lo = std::min(s.lo, v);
                s.hi = std::max(s.hi, v);
            }
        }
        return s;
    });

    if (!r.view) return "ERR no active view\n";

    const char* status = "none";
    if (r.report.finished)
        status = r.report.applied ? "applied" : r.report.reason;

    std::ostringstream os;
    os << "running " << (r.running ? 1 : 0) << "\n";
    os << "params rays " << r.params.rays << " distance " << r.params.maxDistanceRel
       << (r.params.twoSided ? " twosided" : " onesided") << "\n";
    os << "last " << status << "\n";
    if (r.report.finished)
    {
        os << "last_rays " << r.report.params.rays
           << " last_distance " << r.report.params.maxDistanceRel
           << (r.report.params.twoSided ? " twosided" : " onesided") << "\n";
        os << "last_meshes " << r.report.meshes << "\n";
        os << "last_copy_s " << r.report.snapshotSeconds << "\n";
        os << "last_compute_s " << r.report.computeSeconds << "\n";
    }
    if (r.targetErr)
    {
        os << "target none\n";
    }
    else
    {
        os << "meshes " << r.meshes << " with_ao " << r.meshesWithAO << "\n";
        os << "vertices " << r.vertices << " with_ao " << r.aoVertices << "\n";
        if (r.aoVertices > 0)
        {
            const double n = (double)r.aoVertices;
            os << "mean " << r.sum / n << "\n";
            os << "min " << r.lo << " max " << r.hi << "\n";
            os << "zeros " << r.zeros << " fraction " << r.zeros / n << "\n";
            os << "ones " << r.ones << " fraction " << r.ones / n << "\n";
        }
    }
    os << "OK\n";
    return os.str();
}

std::string cmdAO(MyFrame* frame, const std::string& args)
{
    if (!frame) return "ERR frame unavailable\n";

    static const char* kUsage =
        "ERR usage: ao [status|params [RAYS DIST [onesided|twosided]]|compute|cancel|wait [SECONDS]|clear|fill V|zeros V]\n";

    // Chaque argument est un jeton lu EN ENTIER : « 0.5junk » ou un jeton de
    // trop est refuse, et « aucun argument » se distingue d'un argument illisible.
    std::istringstream iss(args);
    std::string sub;
    iss >> sub;
    std::vector<std::string> toks;
    for (std::string t; iss >> t; )
        toks.push_back(t);

    if (sub.empty() || sub == "status")
        return toks.empty() ? aoStatus(frame) : std::string(kUsage);

    if (sub == "params")
    {
        static const char* kParamsUsage = "ERR usage: ao params [RAYS DIST [onesided|twosided]]\n";
        if (!toks.empty())
        {
            int rays = 0;
            double dist = 0.0;
            if (toks.size() < 2 || toks.size() > 3
                || !parseIntToken(toks[0], rays) || !parseDoubleToken(toks[1], dist))
                return kParamsUsage;
            if (rays < 1 || rays > 4096) return "ERR RAYS must be in [1, 4096]\n";
            if (!(dist > 0.0 && dist <= 1.0)) return "ERR DIST must be in ]0, 1] (fraction of the diagonal)\n";
            const std::string sides = (toks.size() == 3) ? toks[2] : std::string();
            if (!sides.empty() && sides != "twosided" && sides != "onesided")
                return kParamsUsage;
            callOnMain([frame, rays, dist, sides]() {
                VertexAOParams p = frame->GetAmbientOcclusionParams();
                p.rays = rays;
                p.maxDistanceRel = (float)dist;
                if (!sides.empty())
                    p.twoSided = (sides == "twosided");
                frame->SetAmbientOcclusionParams(p);
            });
        }
        return aoStatus(frame);
    }

    if ((sub == "compute" || sub == "cancel" || sub == "clear") && !toks.empty())
        return kUsage;

    if (sub == "compute")
    {
        struct Res { int code; const char* err; };
        const Res r = callOnMain([frame]() -> Res {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return { -1, nullptr };
            const TargetMeshes target = getTargetVMeshes(frame);
            if (!target) return { -2, target.err };
            return { (int)c->StartAmbientOcclusion(frame->GetAmbientOcclusionParams()), nullptr };
        });
        if (r.code == -1) return "ERR no active view\n";
        if (r.code == -2) return r.err;
        switch ((MyGLCanvas::AOStartStatus)r.code)
        {
        case MyGLCanvas::AOStartStatus::Started:  return "ao started\nOK\n";
        case MyGLCanvas::AOStartStatus::Busy:     return "ERR a computation is already running\n";
        case MyGLCanvas::AOStartStatus::NoTarget: return "ERR no mesh in the target model\n";
        case MyGLCanvas::AOStartStatus::Failed:   return "ERR the computation thread could not be started\n";
        }
        return "ERR unexpected start status\n";
    }

    if (sub == "cancel")
    {
        const int r = callOnMain([frame]() -> int {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return -1;
            return c->CancelAmbientOcclusion() ? 1 : 0;
        });
        if (r < 0) return "ERR no active view\n";
        return r ? "ao cancel requested\nOK\n" : "ERR no computation running\n";
    }

    // Attend que le calcul soit termine ET son resultat traite sur le fil UI :
    // IsAmbientOcclusionRunning ne retombe qu'apres Collect. Chaque sondage est
    // un aller-retour par la file d'evenements du fil UI, dont la duree est
    // relevee : c'est le temps de reponse de l'interface pendant le calcul.
    if (sub == "wait")
    {
        double timeout = 120.0;
        if (toks.size() > 1 || (toks.size() == 1 && !parseDoubleToken(toks[0], timeout)))
            return "ERR usage: ao wait [SECONDS]\n";
        if (!(timeout > 0.0)) return "ERR SECONDS must be positive\n";

        using Clock = std::chrono::steady_clock;
        const Clock::time_point t0 = Clock::now();
        std::vector<double> latencies;
        int running = 1;
        while (true)
        {
            const Clock::time_point q = Clock::now();
            running = callOnMain([frame]() -> int {
                MyGLCanvas* c = frame->GetActiveCanvas();
                if (!c) return -1;
                return c->IsAmbientOcclusionRunning() ? 1 : 0;
            });
            latencies.push_back(std::chrono::duration<double, std::milli>(Clock::now() - q).count());
            if (running <= 0) break;
            if (std::chrono::duration<double>(Clock::now() - t0).count() > timeout) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        if (running < 0) return "ERR no active view\n";

        std::vector<double> sorted = latencies;
        std::sort(sorted.begin(), sorted.end());
        std::ostringstream os;
        os << "waited_s " << std::chrono::duration<double>(Clock::now() - t0).count() << "\n";
        os << "ui_latency_ms samples " << sorted.size()
           << " median " << sorted[sorted.size() / 2]
           << " p95 " << sorted[(sorted.size() * 95) / 100]
           << " max " << sorted.back() << "\n";
        if (running > 0) return os.str() + "ERR timeout, still running\n";
        return os.str() + aoStatus(frame);
    }

    if (sub == "clear")
    {
        const int n = callOnMain([frame]() -> int {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return -2;
            return c->ClearAmbientOcclusion();
        });
        if (n == -2) return "ERR no active view\n";
        if (n < 0)   return "ERR no target model\n";
        return "ao cleared on " + std::to_string(n) + " mesh(es)\nOK\n";
    }

    if (sub == "fill")
    {
        double v = -1.0;
        if (toks.size() != 1 || !parseDoubleToken(toks[0], v)) return "ERR usage: ao fill V\n";
        if (!(v >= 0.0 && v <= 1.0)) return "ERR V must be in [0, 1]\n";
        struct Res { int n; const char* err; };
        const Res r = callOnMain([frame, v]() -> Res {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return { -1, "ERR no active view\n" };
            if (c->IsAmbientOcclusionRunning())
                return { -1, "ERR a computation is running -- cancel or wait first\n" };
            const TargetMeshes target = getTargetVMeshes(frame);
            if (!target) return { -1, target.err };
            int n = 0;
            for (Mesh* m : target.meshes->GetMeshes())
                if (m && m->SetVertexAmbientOcclusion(
                             std::vector<float>(m->GetNVertices(), (float)v)) == 0)
                    ++n;
            c->Refresh(false);
            return { n, nullptr };
        });
        if (r.err) return r.err;
        std::ostringstream os;
        os << "ao filled with " << v << " on " << r.n << " mesh(es)\nOK\n";
        return os.str();
    }

    // Les sommets a AO EXACTEMENT nulle recoivent V, les autres sont gardes :
    // l'ecart d'image entre avant et apres est l'empreinte visible de ces
    // sommets, depuis le point de vue courant.
    if (sub == "zeros")
    {
        double v = -1.0;
        if (toks.size() != 1 || !parseDoubleToken(toks[0], v)) return "ERR usage: ao zeros V\n";
        if (!(v >= 0.0 && v <= 1.0)) return "ERR V must be in [0, 1]\n";
        struct Res { std::size_t n; const char* err; };
        const Res r = callOnMain([frame, v]() -> Res {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return { 0, "ERR no active view\n" };
            if (c->IsAmbientOcclusionRunning())
                return { 0, "ERR a computation is running -- cancel or wait first\n" };
            const TargetMeshes target = getTargetVMeshes(frame);
            if (!target) return { 0, target.err };
            std::size_t n = 0;
            for (Mesh* m : target.meshes->GetMeshes())
            {
                if (!m || !m->IsVertexAmbientOcclusionValid()) continue;
                std::vector<float> ao = m->GetVertexAmbientOcclusion();
                std::size_t changed = 0;
                for (float& a : ao)
                    if (a == 0.f) { a = (float)v; ++changed; }
                if (m->SetVertexAmbientOcclusion(std::move(ao)) == 0)
                    n += changed;
            }
            c->Refresh(false);
            return { n, nullptr };
        });
        if (r.err) return r.err;
        std::ostringstream os;
        os << "ao zeros set to " << v << " on " << r.n << " vertices\nOK\n";
        return os.str();
    }

    return kUsage;
}

// ---------------------------------------------------------------------------
//  OCCLUSION AMBIANTE EN ESPACE ECRAN (vue active)
// ---------------------------------------------------------------------------
// `status` releve ce que le contexte fournit (FBO du coeur 3.0, RGBA16F,
// glBlitFramebuffer) et l'etat des cibles. Les erreurs GL ne sont relevees
// qu'en vue de diagnostic, apres chaque passe ; `foreign_gl_errors` compte
// celles deja en file avant la pre-passe, que celle-ci vide (`caps` ne les
// voit donc plus). `live_*` compte les objets GL possedes par les cibles hors
// ecran du processus, `abandoned_*` ceux oublies sans destruction.
std::string ssaoStatus(MyFrame* frame)
{
    struct Res { bool ok; cgre::ScreenSpaceAO::Status s; cgre::RenderTargetObjectCounts live; };
    const Res r = callOnMain([frame]() -> Res {
        MyGLCanvas* c = frame->GetActiveCanvas();
        if (!c) return { false, {}, {} };
        return { true, c->GetScreenSpaceAOStatus(), cgre::LiveRenderTargetObjects() };
    });
    if (!r.ok) return "ERR no active view\n";

    auto programState = [](int s) { return s < 0 ? "not_built" : (s ? "ok" : "failed"); };
    auto targetLine = [](std::ostringstream& os, const char* name, const cgre::ScreenSpaceAO::TargetStatus& t) {
        os << name << " " << t.desc.width << " " << t.desc.height << " "
           << cgre::TargetColorFormatName(t.desc.color) << " complete " << (t.complete ? 1 : 0) << "\n";
    };
    const cgre::ScreenSpaceAO::Status& s = r.s;
    std::ostringstream os;
    os << "ssao " << (s.enabled ? "on" : "off") << "\n";
    os << "view " << cgre::SsaoViewName(s.view) << "\n";
    os << "params samples " << s.params.samples << " radius_rel " << s.params.radiusRel
       << " intensity " << s.params.intensity
       << " resolution " << cgre::SsaoResolutionName(s.params.resolution)
       << " blur " << (s.params.blur ? "on" : "off") << "\n";
    os << "noise " << cgre::SsaoNoiseName(s.params.noise)
       << " period " << cgre::SsaoNoisePeriod(s.params.noise)
       << " normalize " << (cgre::SsaoNoiseNormalizesBlur(s.params.noise) ? 1 : 0)
       << " window " << (2 * cgre::SsaoBlurRadius(s.params.noise) + 1) << "\n";
    os << "recon qsrc " << cgre::SsaoQSourceName(s.params.qsrc)
       << " psrc " << cgre::SsaoPSourceName(s.params.psrc) << "\n";
    os << "radius scene " << s.sceneRadius << " world " << s.radiusWorld << "\n";
    os << "force ";
    if (s.force < 0.f) os << "off"; else os << s.force;
    os << "\n";
    os << "gl_version " << s.support.glVersion << "\n";
    os << "fbo_core30 " << (s.support.available ? 1 : 0);
    if (!s.support.available) os << "  (" << s.support.reason << ")";
    os << "\n";
    os << "rgba16f " << (s.support.floatColor ? 1 : 0) << "\n";
    os << "blit_framebuffer " << (s.support.blit ? 1 : 0) << "\n";
    os << "max_texture_size " << s.support.maxTextureSize << "\n";
    os << "program prepass " << programState(s.prepassProgram)
       << " ao " << programState(s.aoProgram)
       << " downsample " << programState(s.downsampleProgram)
       << " blur " << programState(s.blurProgram)
       << " upsample " << programState(s.upsampleProgram)
       << " upsample_fallback " << programState(s.upsampleFallbackProgram)
       << " ao_variant " << s.aoVariant << "\n";
    os << "composition surface " << programState(cgre::ScreenAOProgramState(cgre::SurfaceProgramKind::surface))
       << " pbr " << programState(cgre::ScreenAOProgramState(cgre::SurfaceProgramKind::pbr))
       << " phong_extras " << programState(cgre::ScreenAOProgramState(cgre::SurfaceProgramKind::phongExtras)) << "\n";
    os << "target " << s.target.width << " " << s.target.height
       << " normal " << cgre::TargetColorFormatName(s.target.color)
       << " depth " << (s.target.depthTexture ? "depth24" : "none") << "\n";
    os << "complete " << (s.complete ? 1 : 0)
       << " status 0x" << std::hex << (unsigned)s.framebufferStatus << std::dec << "\n";
    os << "objects framebuffer " << s.framebuffer << " normal_texture " << s.normalTexture
       << " depth_texture " << s.depthTexture << "\n";
    targetLine(os, "half_target", s.halfTarget);
    targetLine(os, "ao_target", s.aoTarget);
    targetLine(os, "blur_target", s.blurTarget);
    targetLine(os, "final_target", s.finalTarget);
    os << "ao_skip " << (s.aoSkip.empty() ? std::string("none") : s.aoSkip) << "\n";
    os << "builds " << s.builds << "\n";
    os << "prepasses " << s.prepasses << "\n";
    os << "ao_passes " << s.aoPasses << "\n";
    os << "gl_errors " << s.glErrors;
    if (!s.lastGlError.empty()) os << " last " << s.lastGlError;
    os << "\n";
    os << "foreign_gl_errors " << s.foreignGlErrors << "\n";
    os << "depth_range " << s.depthRange.zNear << " " << s.depthRange.zFar
       << (s.depthRange.valid ? "" : " (invalid)") << "\n";
    os << "live_framebuffers " << r.live.framebuffers << "\n";
    os << "live_textures " << r.live.textures << "\n";
    os << "abandoned_framebuffers " << r.live.abandonedFramebuffers << "\n";
    os << "abandoned_textures " << r.live.abandonedTextures << "\n";
    os << "OK\n";
    return os.str();
}

std::string cmdSsao(MyFrame* frame, const std::string& args)
{
    if (!frame) return "ERR frame unavailable\n";
    static const char* kUsage =
        "ERR usage: ssao [status|on|off|show none|depth|normal|ao|aoraw|fallback|"
        "params [SAMPLES RADIUS_REL [INTENSITY]] [full|half] [blur on|off]|"
        "noise bayer4|bayer4n|p2|flat|qsrc half|full|psrc center|sub|force V|off]\n";

    std::istringstream iss(args);
    std::vector<std::string> toks;
    for (std::string t; iss >> t; )
        toks.push_back(t);

    if (toks.empty() || (toks.size() == 1 && toks[0] == "status"))
        return ssaoStatus(frame);

    if (toks.size() == 1 && (toks[0] == "on" || toks[0] == "off"))
    {
        const bool want = (toks[0] == "on");
        const int r = callOnMain([frame, want]() -> int {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return -1;
            return (int)c->SetScreenSpaceAOEnabled(want);
        });
        if (r < 0) return "ERR no active view\n";
        switch ((MyGLCanvas::SsaoSwitch)r)
        {
        case MyGLCanvas::SsaoSwitch::Ok:
            return ssaoStatus(frame);
        case MyGLCanvas::SsaoSwitch::Unsupported:
            return "ERR screen-space AO unavailable on this context (see 'ssao status')\n";
        case MyGLCanvas::SsaoSwitch::NoContext:
            return "ERR the view's GL context could not be made current\n";
        case MyGLCanvas::SsaoSwitch::OffAbandoned:
            return "ssao off: the view's GL context could not be made current, off-screen "
                   "objects abandoned (see abandoned_* in 'ssao status')\n" + ssaoStatus(frame);
        }
        return "ERR unexpected switch status\n";
    }

    if (toks.size() == 2 && toks[0] == "show")
    {
        cgre::SsaoView view = cgre::SsaoView::none;
        if (!cgre::ParseSsaoView(toks[1], view)) return kUsage;
        const bool ok = callOnMain([frame, view]() -> bool {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return false;
            c->SetScreenSpaceAOView(view);
            return true;
        });
        if (!ok) return "ERR no active view\n";
        return ssaoStatus(frame);
    }

    if (!toks.empty() && toks[0] == "params")
    {
        if (toks.size() == 1)
            return ssaoStatus(frame);
        // Lecture des reglages de la vue, analyse et ecriture en un seul
        // aller-retour : une autre action ne peut pas s'intercaler.
        const std::vector<std::string> args(toks.begin() + 1, toks.end());
        struct Res { int code; std::string err; };
        const Res r = callOnMain([frame, &args]() -> Res {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return { -1, std::string() };
            cgre::SsaoParams p = c->GetScreenSpaceAOParams();
            std::string err;
            if (!sinaia::ParseSsaoParams(args, p, err))
                return { 0, err };
            return { c->SetScreenSpaceAOParams(p) ? 1 : 0, std::string("ERR parameters refused\n") };
        });
        if (r.code < 0) return "ERR no active view\n";
        if (r.code == 0) return r.err;
        return ssaoStatus(frame);
    }

    // MOTIF DE ROTATION de la vue active (cgre::SsaoNoise), lu et ecrit en un
    // seul aller-retour.
    if (!toks.empty() && toks[0] == "noise")
    {
        cgre::SsaoNoise noise = cgre::SsaoNoise::bayer4;
        if (!sinaia::ParseSsaoNoiseArgs(std::vector<std::string>(toks.begin() + 1, toks.end()), noise))
            return "ERR usage: ssao noise bayer4|bayer4n|p2|flat\n";
        const int r = callOnMain([frame, noise]() -> int {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return -1;
            cgre::SsaoParams p = c->GetScreenSpaceAOParams();
            p.noise = noise;
            return c->SetScreenSpaceAOParams(p) ? 1 : 0;
        });
        if (r < 0) return "ERR no active view\n";
        if (r == 0) return "ERR parameters refused\n";
        return ssaoStatus(frame);
    }

    // LECTURE DE Q ET POSITION DE P en mi-resolution (cgre::SsaoQSource,
    // cgre::SsaoPSource), lues et ecrites en un seul aller-retour.
    if (!toks.empty() && (toks[0] == "qsrc" || toks[0] == "psrc"))
    {
        const std::vector<std::string> rest(toks.begin() + 1, toks.end());
        const bool q = (toks[0] == "qsrc");
        cgre::SsaoQSource qs = cgre::SsaoQSource::half;
        cgre::SsaoPSource ps = cgre::SsaoPSource::center;
        if (q ? !sinaia::ParseSsaoQSourceArgs(rest, qs) : !sinaia::ParseSsaoPSourceArgs(rest, ps))
            return q ? "ERR usage: ssao qsrc half|full\n" : "ERR usage: ssao psrc center|sub\n";
        const int r = callOnMain([frame, q, qs, ps]() -> int {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return -1;
            cgre::SsaoParams p = c->GetScreenSpaceAOParams();
            if (q) p.qsrc = qs; else p.psrc = ps;
            return c->SetScreenSpaceAOParams(p) ? 1 : 0;
        });
        if (r < 0) return "ERR no active view\n";
        if (r == 0) return "ERR parameters refused\n";
        return ssaoStatus(frame);
    }

    // REGLAGE GLOBAL : toutes les vues, et les onglets neufs. La case
    // Options > 3D Panel > Ambient occlusion en suit l'activation.
    if (toks.size() == 2 && toks[0] == "global")
    {
        const std::string a = toks[1];
        if (a != "on" && a != "off" && a != "full" && a != "half")
            return "ERR usage: ssao global on|off|full|half\n";
        struct Res { bool enabled; bool half; int tabs; int refused; };
        const Res r = callOnMain([frame, a]() -> Res {
            const int refused = (a == "on" || a == "off")
                ? frame->SetScreenSpaceAOForAllViews(a == "on")
                : frame->SetScreenSpaceAOResolutionForAllViews(a == "half" ? cgre::SsaoResolution::half
                                                                           : cgre::SsaoResolution::full);
            return { frame->GetScreenSpaceAOEnabled(),
                     frame->GetScreenSpaceAOParams().resolution == cgre::SsaoResolution::half,
                     frame->GetTabCount(), refused };
        });
        std::ostringstream os;
        os << "global " << (r.enabled ? "on" : "off") << " " << (r.half ? "half" : "full")
           << " applied to " << r.tabs << " tab(s), refused by " << r.refused << "\n";
        return os.str() + ssaoStatus(frame);
    }

    // INSTRUMENT : AO ecran imposee a la composition, `off` pour la texture.
    if (!toks.empty() && toks[0] == "force")
    {
        float v = -1.f;
        if (!sinaia::ParseSsaoForce(std::vector<std::string>(toks.begin() + 1, toks.end()), v))
            return "ERR usage: ssao force V|off   (V in [0, 1])\n";
        const int r = callOnMain([frame, v]() -> int {
            MyGLCanvas* c = frame->GetActiveCanvas();
            if (!c) return -1;
            return c->SetScreenSpaceAOForce(v) ? 1 : 0;
        });
        if (r < 0) return "ERR no active view\n";
        if (r == 0) return "ERR force refused\n";
        return ssaoStatus(frame);
    }

    return kUsage;
}

// ONGLETS. `close` ferme l'onglet actif avec le meme nettoyage que son bouton
// de fermeture ; `tab` rend le nombre d'onglets et l'actif, `tab N` active le
// N-ieme (a partir de 0).
std::string cmdClose(MyFrame* frame, const std::string& args)
{
    if (!frame) return "ERR frame unavailable\n";
    if (!args.empty()) return "ERR usage: close\n";
    struct Res { bool ok; int count; };
    const Res r = callOnMain([frame]() -> Res {
        const bool ok = frame->CloseActiveTab();
        return { ok, frame->GetTabCount() };
    });
    if (!r.ok) return "ERR no tab to close\n";
    return "closed\ntabs " + std::to_string(r.count) + "\nOK\n";
}

std::string cmdTab(MyFrame* frame, const std::string& args)
{
    if (!frame) return "ERR frame unavailable\n";
    std::istringstream iss(args);
    std::vector<std::string> toks;
    for (std::string t; iss >> t; )
        toks.push_back(t);
    int index = -1;
    if (toks.size() > 1 || (toks.size() == 1 && !parseIntToken(toks[0], index)))
        return "ERR usage: tab [N]\n";
    struct Res { int code; int count; int active; };
    const Res r = callOnMain([frame, &toks, index]() -> Res {
        if (!toks.empty() && !frame->ActivateTab(index))
            return { -1, frame->GetTabCount(), frame->GetActiveTabIndex() };
        return { 0, frame->GetTabCount(), frame->GetActiveTabIndex() };
    });
    std::ostringstream os;
    if (r.code < 0) os << "ERR no tab " << index << " (" << r.count << " tabs)\n";
    else os << "tabs " << r.count << "\nactive " << r.active << "\nOK\n";
    return os.str();
}

// INSTRUMENT DE TEMPS : N rendus de la vue active, chacun suivi de glFinish,
// sans echange ni relecture. Le temps d'une image est donc CPU + GPU, sans le
// plafond de la synchronisation verticale ni le cout d'une capture. Deux images
// de chauffe ne sont pas comptees.
std::string cmdPerf(MyFrame* frame, const std::string& args)
{
    if (!frame) return "ERR frame unavailable\n";
    static const char* kUsage = "ERR usage: perf frames N   (N in [1, 2000])\n";
    std::istringstream iss(args);
    std::vector<std::string> toks;
    for (std::string t; iss >> t; )
        toks.push_back(t);
    int n = 0;
    if (toks.size() != 2 || toks[0] != "frames" || !parseIntToken(toks[1], n) || n < 1 || n > 2000)
        return kUsage;

    struct Res { int code; std::vector<double> ms; int w; int h; };
    const Res r = callOnMain([frame, n]() -> Res {
        MyGLCanvas* c = frame->GetActiveCanvas();
        if (!c || !c->m_context || !c->SetCurrent(*c->m_context)) return { -1, {}, 0, 0 };
        int w = 0, h = 0;
        c->GetClientSize(&w, &h);
        std::vector<double> ms;
        ms.reserve(static_cast<std::size_t>(n));
        for (int i = 0; i < n + 2; ++i)
        {
            const auto t0 = std::chrono::steady_clock::now();
            c->ResetProjectionMode();
            c->DrawGL(false);
            glFinish();
            const double dt = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            if (i >= 2) ms.push_back(dt);
        }
        return { 0, ms, w, h };
    });
    if (r.code < 0) return "ERR no active view, or its GL context could not be made current\n";

    std::vector<double> v = r.ms;
    std::sort(v.begin(), v.end());
    double sum = 0.0;
    for (double x : v) sum += x;
    std::ostringstream os;
    os << std::fixed << std::setprecision(2);
    os << "frames " << v.size() << " viewport " << r.w << " " << r.h << "\n";
    os << "frame_ms median " << v[v.size() / 2] << " p95 " << v[(v.size() * 95) / 100 < v.size() ? (v.size() * 95) / 100 : v.size() - 1]
       << " min " << v.front() << " max " << v.back() << " mean " << sum / v.size() << "\n";
    os << "OK\n";
    return os.str();
}

// Controle d'erreur GL de cgre. Eteint par defaut : un glGetError par point de
// controle peut serialiser le pipeline. On l'allume le temps d'un diagnostic,
// les erreurs partent alors dans la fenetre « Logging Window ».
std::string cmdGlCheck(const std::string& arg)
{
    if      (arg == "on")  cgre::SetGlCheckEnabled(true);
    else if (arg == "off") cgre::SetGlCheckEnabled(false);
    else if (!arg.empty()) return "ERR usage: glcheck [on|off]\n";

    return std::string("glcheck ") + (cgre::IsGlCheckEnabled() ? "on" : "off") + "\nOK\n";
}

// Bascule du rendu de surface par shader. ACTIF au demarrage depuis la
// validation par captures de reference ; `off` restaure le pipeline fixe, ce qui
// reste le seul moyen de comparer A/B dans une meme session -- cgre n'ayant
// aucun test de rendu.
std::string cmdShader(MyFrame* frame, const std::string& arg)
{
    if (!frame) return "ERR frame unavailable\n";

    int want = -1;
    if      (arg == "on")  want = 1;
    else if (arg == "off") want = 0;
    else if (!arg.empty()) return "ERR usage: shader [on|off]\n";

    // Sur le fil principal : la bascule doit etre suivie d'un repaint, et la
    // construction du programme exige un contexte GL courant.
    const bool on = callOnMain([frame, want]() -> bool {
        if (want >= 0) cgre::SetSurfaceShaderEnabled(want != 0);
        if (MyGLCanvas* c = frame->GetActiveCanvas()) c->Refresh(false);
        return cgre::IsSurfaceShaderEnabled();
    });

    return std::string("shader ") + (on ? "on" : "off") + "\nOK\n";
}

std::string cmdHelp()
{
    std::string formats;
    for (const sinaia::ExportFormat& f : sinaia::ExportFormats())
        formats += std::string(formats.empty() ? "." : ", .") + f.ext;
    return
        "Commands:\n"
        "  select [N|none]            choose the model the per-file commands act on\n"
        "                             (info/mesh/face/vertex/material/flip, and the\n"
        "                             Treatments menu). N is the index of the 'Models'\n"
        "                             panel, as in 'drop N'. No argument: report the\n"
        "                             current target. A view holding a SINGLE model\n"
        "                             needs no selection; with several models and none\n"
        "                             selected, those commands refuse rather than pick\n"
        "                             the first one. 'select none' clears it.\n"
        "  info                       global stats of the TARGET model\n"
        "  mesh N                     mesh N of the target model: name, counts, bbox\n"
        "  face N F                   face F of mesh N: vertex indices,\n"
        "                             positions, normal, material id\n"
        "  vertex N V                 vertex V of mesh N: pos, normal, uv\n"
        "  material N M               material M of mesh N: type, colors\n"
        "  flip N                     flip winding of every face of mesh N\n"
        "  open PATH                  load a model file into a new tab\n"
        "  svgextrude PATH [plain|colored]\n"
        "                             extrude an SVG into a new tab, through the\n"
        "                             same code as Geometry > From SVG and with the\n"
        "                             same extrusion values.\n"
        "                             colored (default): one MaterialColor per fill\n"
        "                             colour -- no file format can carry that class.\n"
        "                             It also splits the tessellation per shape, so\n"
        "                             vertex and face counts DIFFER from plain.\n"
        "                             plain: exactly what the menu produces, which\n"
        "                             carries no material at all.\n"
        "  caps                       GL limits of the CURRENT context, one per\n"
        "                             line: version, GLSL, vendor, renderer,\n"
        "                             profile, texture image units (plain and\n"
        "                             combined), max texture size, vertex attribs,\n"
        "                             memory, and the pending GL error count.\n"
        "                             A value that needs a missing driver extension\n"
        "                             says so instead of reporting zero.\n"
        "                             DRAINS the GL error queue.\n"
        "  pbrchannel [metallic|roughness|normal|base|emissive|off]\n"
        "                             make the PBR fragment write a RAW channel\n"
        "                             instead of the lit colour. off is the default\n"
        "                             and renders the nominal image bit for bit.\n"
        "                             metallic is the segmentation mask that\n"
        "                             pbr-captures.ps1 uses: it comes from the\n"
        "                             material, not from a threshold, so it does\n"
        "                             not move with the lights.\n"
        "  env [on|off|<sky> <ground>]\n"
        "                             analytic sky/ground gradient for the PBR path,\n"
        "                             evaluated in EYE space -- the two lights are\n"
        "                             posted with an identity modelview, so they are\n"
        "                             already camera-attached. off SKIPS the block and\n"
        "                             renders the image without the environment term,\n"
        "                             bit for bit. Radiances are not capped at 1;\n"
        "                             negative is refused.\n"
        "  hover [on|off]             hover highlight -- the yellow AABB edges of\n"
        "                             the model under the cursor (no arg: toggle).\n"
        "                             OFF BEFORE ANY CAPTURE: they enter the image\n"
        "                             and break the R10 pairing without saying why.\n"
        "  append PATH                add a model file to the CURRENT view, world\n"
        "                             coordinates kept (no normalisation) -- the\n"
        "                             scripted form of the drag & drop\n"
        "  cuttingmat [on|off]        show / hide the cutting mat (no arg: toggle)\n"
        "  drop N                     move model N down onto the Z = 0 plane\n"
        "  normalize                  recentre + scale the active model to the target size\n"
        "  split                      Treatments > Split components on the TARGET\n"
        "                             model: each mesh replaced by its connected\n"
        "                             components (shared edges)\n"
        "  repair                     Treatments > Repair on the TARGET model: weld,\n"
        "                             remove degenerate and duplicate faces\n"
        "  save PATH                  save the TARGET model, as File > Save As does.\n"
        "                             Format from the extension: " + formats + ".\n"
        "                             An existing file is replaced without asking; for\n"
        "                             .obj, so is the .mtl of the same name next to it,\n"
        "                             when the model has materials. A failure leaves the\n"
        "                             existing files untouched.\n"
        "                             One 'loss KIND MESSAGE' line for each thing the\n"
        "                             file does not carry.\n"
        "  screenshot PATH            save current viewport to PATH as PNG\n"
        "  camera [show|reset|mode [turntable|trackball]|straighten|\n"
        "          orient AZ EL|orbit DX DY [PX PY] [STEPS]|azel AZ EL|zoom Z|dist D|\n"
        "          pivot X Y Z|pivot auto|pivot model N|pivot mat|pivot pick PX PY|\n"
        "          slow|pan DX DY|project X Y Z|unproject PX PY]\n"
        "                             deterministic camera, for reference renders.\n"
        "                             show: pivot, eye, distance, near/far, depth\n"
        "                             sphere (centre + radius), framing radius,\n"
        "                             fov and viewport, then rotation_mode,\n"
        "                             azimuth_deg, elevation_deg (Z up), roll_deg\n"
        "                             (0 = level horizon),\n"
        "                             rotation_slowdown (factor s of the current left\n"
        "                             gesture or of the last left press) and\n"
        "                             pan_slowdown (same for the middle button) --\n"
        "                             one per line.\n"
        "                             mode [turntable|trackball]: left-drag rotation\n"
        "                             law of the ACTIVE view (no arg: report it).\n"
        "                             turntable: azimuth about world Z, elevation\n"
        "                             clamped to [-90, 90], level horizon; switching\n"
        "                             to it straightens the view. trackball: free\n"
        "                             virtual sphere. Preferences are not written.\n"
        "                             straighten: remove the roll in either mode\n"
        "                             (view direction, pivot, distance kept).\n"
        "                             orient AZ EL: turntable orientation, degrees,\n"
        "                             Z up, no roll; pivot and distance unchanged.\n"
        "                             orbit DX DY [PX PY] [STEPS]: scripted left drag\n"
        "                             of (DX, DY) px pressed at (PX, PY) (viewport\n"
        "                             centre by default) in STEPS moves (integer,\n"
        "                             1 to 10000, default 1),\n"
        "                             through the mouse code path, first-drag\n"
        "                             slowdown included. Replies the fields of slow,\n"
        "                             pivot, distance and the orientation fields of\n"
        "                             show. Refused while a mouse button is held on\n"
        "                             the view.\n"
        "                             azel AZ EL: LEGACY Y-up convention, kept for\n"
        "                             reference renders; it introduces roll (90 deg\n"
        "                             at azel 90 0). Use orient for a Z-up view.\n"
        "                             zoom Z: signed (negative = further away).\n"
        "                             dist D: same, positive form (D > 0).\n"
        "                             pivot X Y Z: orbit centre, distance unchanged.\n"
        "                             pivot auto: reframe on the visible models.\n"
        "                             pivot model N: reframe on THAT model alone --\n"
        "                             pivot at its bbox centre, distance from ITS\n"
        "                             half-diagonal (key F does the same on the\n"
        "                             selected model). Out of range is an error.\n"
        "                             pivot mat: reframe on the cutting mat.\n"
        "                             pivot pick PX PY: put the pivot on the SURFACE\n"
        "                             point under that pixel, DISTANCE UNCHANGED --\n"
        "                             the scripted form of Alt + left click. Replies\n"
        "                             with the pivot, the ray parameter t and the\n"
        "                             model hit. A ray that hits nothing is an error\n"
        "                             and leaves the pivot where it was.\n"
        "                             slow: what the first left-drag or middle-drag\n"
        "                             would freeze,\n"
        "                             nothing is modified. The image-centre ray is\n"
        "                             cast into the visible models: t = distance to\n"
        "                             the nearest surface hit on a model with faces,\n"
        "                             below the active cutting plane (slow_reason\n"
        "                             hit); else, eye outside the visible models' box\n"
        "                             cut at the plane (z <= plane z), t = ray entry\n"
        "                             into that box (box); else s = 1 (none).\n"
        "                             d = eye-to-pivot distance, rotation step\n"
        "                             multiplied by s = clamp(t/d, 0.02, 1); the\n"
        "                             middle-drag pan step too.\n"
        "                             Replies slow_reason, slow_t, slow_d, slow_s,\n"
        "                             clipped_hit (0/1: a surface hit above the\n"
        "                             plane was discarded), hit (model name, if\n"
        "                             any), rotation_slowdown (current left\n"
        "                             gesture or last left press) and pan_slowdown\n"
        "                             (same for the middle button).\n"
        "                             pan DX DY: screen-pixel pan. It MOVES THE\n"
        "                             PIVOT, so a point in the pivot plane stays\n"
        "                             under the cursor at any distance. Raw step,\n"
        "                             no slowdown (the middle-drag multiplies its\n"
        "                             displacement by its frozen s).\n"
        "                             project X Y Z: world point -> viewport pixels,\n"
        "                             ORIGIN TOP-LEFT, y downwards, as mouse events.\n"
        "                             Errors out when the point is behind the eye or\n"
        "                             in front of the near plane.\n"
        "                             unproject PX PY: the INVERSE -- viewport pixel\n"
        "                             -> world ray (origin + direction) and the Model\n"
        "                             it hits, same convention, same camera source.\n"
        "  shading [materials|neutral|vertexcolors|materialsnopbr]\n"
        "                             shading mode (no arg: report current).\n"
        "                             materialsnopbr (alias nopbr): mesh materials,\n"
        "                             PBR program bypassed -- Phong projection plus\n"
        "                             emission, emissive/occlusion/normal maps and\n"
        "                             alpha mask.\n"
        "  toggle WHAT [on|off]       fill|wireframe|points|warning|repere|grid|lighting\n"
        "                             (no on/off: flip it)\n"
        "  ao [status]                per-vertex ambient occlusion of the TARGET\n"
        "                             model: running flag, parameters, outcome of the\n"
        "                             last computation, and statistics of the valid\n"
        "                             AO (mean, min, max, share of 0 and of 1).\n"
        "  ao params [RAYS DIST [onesided|twosided]]\n"
        "                             rays per vertex (1..4096), ray length as a\n"
        "                             fraction of the scene diagonal (]0, 1]), and\n"
        "                             whether rays pass through the back side of a\n"
        "                             triangle (onesided, the default) or are stopped\n"
        "                             by it (twosided); used by 'ao compute'.\n"
        "                             Defaults: those of VertexAOParams.\n"
        "                             No argument: report.\n"
        "  ao compute                 start the computation in the background, on all\n"
        "                             the meshes of the target model together; the view\n"
        "                             stays interactive. Applied when it ends, to all\n"
        "                             the meshes or to none if the scene changed.\n"
        "  ao wait [SECONDS]          block until the result is applied (default 120 s)\n"
        "                             and report the UI thread round-trip latency\n"
        "                             measured meanwhile, then the status.\n"
        "  ao cancel                  stop the running computation; nothing is applied\n"
        "  ao clear                   remove the AO of the target model, and cancel\n"
        "                             a running computation\n"
        "  ao fill V                  instrument: constant AO V in [0, 1] on every mesh\n"
        "                             of the target. 1 renders as without AO; 0 removes\n"
        "                             ambient and diffuse, specular and emission stay.\n"
        "                             Editing a mesh afterwards invalidates its AO.\n"
        "  ao zeros V                 instrument: the vertices whose AO is exactly 0\n"
        "                             get V, the others are kept. The image difference\n"
        "                             before / after is the visible footprint of the\n"
        "                             fully occluded vertices from the current view.\n"
        "  ssao [status]              screen-space ambient occlusion of the active\n"
        "                             view: parameters and radius, what the context\n"
        "                             provides (core 3.0 framebuffer objects, RGBA16F,\n"
        "                             blit), programs, targets (pre-pass, AO), GL\n"
        "                             objects, pass counts, GL errors (checked after\n"
        "                             each pass in a diagnostic view; errors already\n"
        "                             queued are drained then and counted as\n"
        "                             foreign_gl_errors), live and abandoned off-screen\n"
        "                             objects of the process.\n"
        "  ssao on|off                off (default): no pass, image unchanged; on:\n"
        "                             depth + normal pre-pass and AO passes every frame,\n"
        "                             AO composed into ambient and diffuse (GLSL programs,\n"
        "                             lighting on; skipped otherwise). off releases the\n"
        "                             off-screen targets.\n"
        "  ssao show none|depth|normal|ao|aoraw|fallback\n"
        "                             diagnostic view replacing the scene (needs on):\n"
        "                             depth = eye distance, near black to far white,\n"
        "                             background white; normal = view-space geometric\n"
        "                             normal, facing the eye, encoded n * 0.5 + 0.5;\n"
        "                             ao = final AO (blurred, full resolution, intensity\n"
        "                             applied), 1 white, background white; aoraw =\n"
        "                             linear AO of the AO pass, before the blur and the\n"
        "                             intensity, at its own resolution (in full\n"
        "                             resolution without blur it is the final AO);\n"
        "                             fallback = half resolution only: black where the\n"
        "                             upsampling finds no compatible texel and falls\n"
        "                             back on the one nearest the tangent plane.\n"
        "  ssao params [SAMPLES RADIUS_REL [INTENSITY]] [full|half] [blur on|off]\n"
        "                             samples per pixel (1..64, default 16), radius as\n"
        "                             a fraction of the view's depth-sphere radius\n"
        "                             ([0.001, 1], default 0.05), exponent applied once\n"
        "                             to the filtered AO (]0, 12], default 2), AO\n"
        "                             resolution (full by default) and depth-aware blur\n"
        "                             (on by default). No argument: report.\n"
        "  ssao noise bayer4|bayer4n|p2|flat\n"
        "                             rotation pattern of the AO pass and its blur:\n"
        "                             bayer4 (default) 4x4 pattern, 5x5 blur; bayer4n\n"
        "                             the same, blur normalised per pattern class; p2\n"
        "                             2x2 pattern interleaved with the kernel azimuths,\n"
        "                             3x3 blur normalised per class; flat one angle,\n"
        "                             3x3 blur (diagnostic). Shown by 'ssao status'.\n"
        "  ssao qsrc half|full\n"
        "                             half resolution only: occluder depth read on\n"
        "                             the half-resolution texel (half, default) or on\n"
        "                             the full-resolution pre-pass texel (full).\n"
        "  ssao psrc center|sub\n"
        "                             half resolution only: shaded point at the centre\n"
        "                             of the 2x2 block at its nearest depth (center,\n"
        "                             default) or at the full-resolution texel the\n"
        "                             reduction kept (sub). Shown by 'ssao status'.\n"
        "  ssao global on|off|full|half\n"
        "                             the global setting, applied to all open views and\n"
        "                             inherited by new tabs (on|off is the check box\n"
        "                             Options > 3D Panel > Ambient occlusion; full|half\n"
        "                             only here); then the active view's status\n"
        "  ssao force V|off           instrument: screen-space AO imposed at V in [0, 1]\n"
        "                             in the composition instead of the computed AO;\n"
        "                             off restores the computed AO. Needs ssao on.\n"
        "  tab [N]                    number of tabs and the active one; N: activate\n"
        "                             tab N (from 0)\n"
        "  close                      close the active tab, as its close button does\n"
        "  perf frames N              N renders of the active view (1..2000), each\n"
        "                             followed by glFinish, no swap, no read-back;\n"
        "                             frame time median, p95, min, max, mean in ms.\n"
        "  glcheck [on|off]           cgre OpenGL error checking -> Logging Window\n"
        "  shader [on|off]            surface rendering through the GLSL program\n"
        "                             (on by default; 'off' restores the fixed pipeline)\n"
        "  help                       this help\n"
        "  quit                       close the connection\n"
        "OK\n";
}

// ----- dispatcher -----------------------------------------------------------

cgnet::Reply dispatch(const std::string& rawLine, MyFrame* frame)
{
    const std::string line = trim(rawLine);
    if (line.empty()) return { "OK\n", false };

    std::istringstream iss(line);
    std::string cmd;
    iss >> cmd;

    if (cmd == "info")   return { cmdInfo(frame), false };
    if (cmd == "select")
    {
        std::string arg;
        std::getline(iss, arg);
        return { cmdSelect(frame, trim(arg)), false };
    }
    if (cmd == "help")   return { cmdHelp(), false };
    if (cmd == "quit")   return { "bye\nOK\n", true };

    if (cmd == "mesh")
    {
        int n = -1; iss >> n;
        if (iss.fail()) return { "ERR usage: mesh N\n", false };
        return { cmdMesh(frame, n), false };
    }
    if (cmd == "face")
    {
        int n = -1, f = -1; iss >> n >> f;
        if (iss.fail()) return { "ERR usage: face N F\n", false };
        return { cmdFace(frame, n, f), false };
    }
    if (cmd == "vertex")
    {
        int n = -1, v = -1; iss >> n >> v;
        if (iss.fail()) return { "ERR usage: vertex N V\n", false };
        return { cmdVertex(frame, n, v), false };
    }
    if (cmd == "material")
    {
        int n = -1, m = -1; iss >> n >> m;
        if (iss.fail()) return { "ERR usage: material N M\n", false };
        return { cmdMaterial(frame, n, m), false };
    }
    if (cmd == "flip")
    {
        int n = -1; iss >> n;
        if (iss.fail()) return { "ERR usage: flip N\n", false };
        return { cmdFlip(frame, n), false };
    }
    if (cmd == "screenshot")
    {
        std::string path;
        std::getline(iss, path);
        path = trim(path);
        if (path.empty()) return { "ERR usage: screenshot PATH\n", false };
        return { cmdScreenshot(frame, path), false };
    }
    if (cmd == "save")
    {
        std::string path;
        std::getline(iss, path);
        path = trim(path);
        if (path.empty()) return { "ERR usage: save PATH\n", false };
        return { cmdSave(frame, path), false };
    }
    if (cmd == "cuttingmat")
    {
        std::string arg;
        std::getline(iss, arg);
        return { cmdCuttingMat(frame, trim(arg)), false };
    }
    if (cmd == "camera")
    {
        std::string args;
        std::getline(iss, args);
        return { cmdCamera(frame, trim(args)), false };
    }
    if (cmd == "shading")
    {
        std::string arg;
        std::getline(iss, arg);
        return { cmdShading(frame, trim(arg)), false };
    }
    if (cmd == "toggle")
    {
        std::string args;
        std::getline(iss, args);
        return { cmdToggle(frame, trim(args)), false };
    }
    if (cmd == "shader")
    {
        std::string arg;
        std::getline(iss, arg);
        return { cmdShader(frame, trim(arg)), false };
    }
    if (cmd == "glcheck")
    {
        std::string arg;
        std::getline(iss, arg);
        return { cmdGlCheck(trim(arg)), false };
    }
    if (cmd == "normalize")
        return { cmdNormalize(frame), false };
    if (cmd == "split")
        return { cmdSplit(frame), false };
    if (cmd == "repair")
        return { cmdRepair(frame), false };
    if (cmd == "drop")
    {
        int n = -1; iss >> n;
        if (iss.fail()) return { "ERR usage: drop N\n", false };
        return { cmdDrop(frame, n), false };
    }
    if (cmd == "open")
    {
        std::string path;
        std::getline(iss, path);
        path = trim(path);
        if (path.empty()) return { "ERR usage: open PATH\n", false };
        return { cmdOpen(frame, path), false };
    }
    if (cmd == "svgextrude")
    {
        std::string path;
        std::getline(iss, path);
        return { cmdSvgExtrude(frame, trim(path)), false };
    }
    if (cmd == "env")
    {
        std::string arg;
        std::getline(iss, arg);
        return { cmdEnv(frame, trim(arg)), false };
    }
    if (cmd == "pbrchannel")
    {
        std::string arg;
        std::getline(iss, arg);
        return { cmdPbrChannel(frame, trim(arg)), false };
    }
    if (cmd == "hover")
    {
        std::string arg;
        std::getline(iss, arg);
        return { cmdHover(frame, trim(arg)), false };
    }
    if (cmd == "caps")
        return { cmdCaps(frame), false };
    if (cmd == "ao")
    {
        std::string args;
        std::getline(iss, args);
        return { cmdAO(frame, trim(args)), false };
    }
    if (cmd == "close")
    {
        std::string args;
        std::getline(iss, args);
        return { cmdClose(frame, trim(args)), false };
    }
    if (cmd == "tab")
    {
        std::string args;
        std::getline(iss, args);
        return { cmdTab(frame, trim(args)), false };
    }
    if (cmd == "perf")
    {
        std::string args;
        std::getline(iss, args);
        return { cmdPerf(frame, trim(args)), false };
    }
    if (cmd == "ssao")
    {
        std::string args;
        std::getline(iss, args);
        return { cmdSsao(frame, trim(args)), false };
    }
    if (cmd == "append")
    {
        std::string path;
        std::getline(iss, path);
        path = trim(path);
        if (path.empty()) return { "ERR usage: append PATH\n", false };
        return { cmdAppend(frame, path), false };
    }

    return { "ERR unknown command: " + cmd + " (try 'help')\n", false };
}

// Toute exception d'une commande, celles du thread principal comprises, devient une
// reponse ERR : le client en attend toujours une.
cgnet::Reply DispatchOrError(const std::string& line, MyFrame* frame)
{
    try
    {
        return dispatch(line, frame);
    }
    catch (const std::exception& e)
    {
        return { "ERR command failed: " + io_guard::logText(e.what()) + "\n", false };
    }
    catch (...)
    {
        return { "ERR command failed: unknown exception\n", false };
    }
}

} // namespace

// ----- RemoteConsole impl ---------------------------------------------------

RemoteConsole& RemoteConsole::Get()
{
    static RemoteConsole inst;
    return inst;
}

void RemoteConsole::Start(unsigned short port, MyFrame* frame)
{
    if (m_console.IsRunning())
        return;
    m_frame = frame;
    g_mainCalls.Open();
    MyFrame* capturedFrame = frame;
    m_console.Start(port,
                    "sinaia remote console 1.0 \xE2\x80\x94 type 'help'\n",
                    [capturedFrame](const std::string& line) -> cgnet::Reply {
                        return DispatchOrError(line, capturedFrame);
                    });
}

void RemoteConsole::Stop()
{
    g_mainCalls.Close();
    m_console.Stop();
}
