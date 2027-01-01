#include <wx/artprov.h>
#include <wx/msgdlg.h>
#include <wx/filedlg.h>     //for opening files from OpenFile
#include <wx/dir.h>
#include <wx/dirctrl.h>
#include <wx/listctrl.h>
#include <wx/dnd.h>
#include <wx/scrolwin.h>
#include <wx/bmpbuttn.h>
#include <wx/dcmemory.h>
#include <wx/stattext.h>
#include "wx/mimetype.h"
#include <wx/propgrid/propgrid.h>
#include <wx/busyinfo.h>
#include <memory>
#include <filesystem>
#include <wx/config.h>      // wxConfig : favorites + last-dir persistence
#include <wx/dirdlg.h>      // wxDirDialog : pick a folder to favorite
#include <wx/filename.h>    // wxFileName : derive a directory from a file path
#include <wx/listbox.h>     // wxListBox : Manage-favorites dialog
#include <wx/graphics.h>    // wxGraphicsContext : star overlay on the favorites icon
#include <wx/dcgraph.h>     // wxGCDC
#include <wx/utils.h>       // wxGetKeyState : etat de Shift au moment d'un depot
#include <wx/wupdlock.h>    // wxWindowUpdateLocker
#ifdef __WXMSW__
#include <wx/msw/wrapcctl.h>   // styles étendus et espacement du panneau "Files"
#endif
#include <map>
#include <set>
#include <vector>
#include <chrono>
#include <cstddef>
#include <iterator>

#include "sinaia.xpm"

// https://www.flaticon.com/fr/icone-gratuite/format-de-fichier-obj_8760186
#include "format_obj.xpm"
#include "format_stl.xpm"
#include "format_3ds.xpm"
#include "open.xpm"
#include "save.xpm"
#include "icons.h"
#include "SupportedFormats.h"
#include "ExportFormats.h"
#include "SwatchIndex.h"
#include "../src/cgmesh/mesh_io.h"

#include "SinaiaFrame.h"
#include "ExplorerSync.h"
#include "ThumbnailService.h"
#include "ViewPage.h"
#include "wxOpenGLCanvas.h"
#include "ModelFileLoader.h"
#include "RemoteConsole.h"
#include "../src/cgmesh/io_path_guard.h"
//#include "DrawingArea.h"
#include "SettingsPanel.h"
#include "SettingsDialog.h"
#include "PropertyPanel.h"
#include "CurvaturePanel.h"
#include "DecimationPanel.h"

#include "../src/cgmesh/smoothing_taubin.h"
#include "../src/cgmesh/smoothing_laplacian.h"
#include "../src/cgmesh/subdivision.h"
#include "../src/cgmesh/DiffParamEvaluator.h"
#include "../src/cgmesh/mesh_data_manager.h"
#include "../src/cgmesh/parameterized_shapes.h"
#include "../src/cgmath/font.h"   // KerningStatus : signaler un crenage illisible
#include "../src/cgmesh/normals.h"
#include "../src/cgmesh/material_pbr.h"

namespace {

// --- arbre des materiaux : indices FIXES de la liste d'images ---------------
// Les pastilles de couleur sont ajoutees APRES ces deux entrees, a chaque
// reconstruction de l'arbre ; ces constantes evitent les 0/1 magiques dispersees
// dans le code de construction.
const int kMatIconFolder = 0;
const int kMatIconFile   = 1;
const int kMatIconCount  = 2;   // nombre d'icones fixes, avant les pastilles

// Texte rendu par cgmesh : message, nom de maillage, de materiau ou de texture. cgmesh
// garde les noms tels que le fichier les ecrit, donc en Windows-1252 pour un fichier
// ancien, et wxString rend une chaine VIDE si un seul octet est invalide en UTF-8.
wxString TextOfUtf8 (const std::string& text)
{
    return wxString::FromUTF8 (io_guard::utf8Text (text));
}

// Pastille de couleur pour l'arbre des materiaux : un carre plein de la couleur
// du materiau, cerne d'un liseré, sur le fond du controle.
//
// Le liseré n'est pas decoratif : sans lui, un materiau blanc ou tres clair
// (frequent -- le blanc est la couleur par defaut d'un fond quantifie) se
// confondrait avec le fond de l'arbre et la pastille disparaitrait.
//
// `bg` est la couleur de fond de l'arbre, pour que le pourtour de la pastille
// se fonde dans le controle plutot que de dessiner un carre blanc en theme sombre.
wxBitmap MakeColorSwatch (const sinaia::SwatchColor& color, const wxColour& bg)
{
    const wxColour fill (color.r, color.g, color.b);

    wxBitmap bmp (16, 16);
    wxMemoryDC dc (bmp);
    dc.SetBackground (wxBrush (bg.IsOk() ? bg : *wxWHITE));
    dc.Clear();

    // Liseré gris moyen : lisible aussi bien sur fond clair que sombre, la ou un
    // noir pur se perdrait en theme sombre.
    dc.SetPen   (wxPen (wxColour (128, 128, 128)));
    dc.SetBrush (wxBrush (fill));
    dc.DrawRectangle (2, 2, 12, 12);

    dc.SelectObject (wxNullBitmap);
    return bmp;
}

// Build the favorites toolbar icon: the stock folder bitmap with a small yellow
// star drawn over its top-left corner (there is no stock "favorite folder" art).
wxBitmap MakeFavoritesToolBitmap()
{
    wxBitmap bmp = wxArtProvider::GetBitmap(wxART_FOLDER, wxART_OTHER, wxSize(16, 16));
    if (!bmp.IsOk())
        return bmp;

    // 5-pointed star (outer R≈4, inner r≈1.7) centred near the top-left corner.
    const wxPoint2DDouble star[10] = {
        {4.5, 0.3}, {5.6, 3.0}, {8.4, 3.2}, {6.2, 5.0}, {7.0, 7.9},
        {4.5, 6.1}, {2.0, 7.9}, {2.8, 5.0}, {0.6, 3.2}, {3.4, 3.0}
    };

    wxMemoryDC mdc(bmp);
#if wxUSE_GRAPHICS_CONTEXT
    wxGCDC gdc(mdc);
    if (wxGraphicsContext* gc = gdc.GetGraphicsContext())
    {
        wxGraphicsPath path = gc->CreatePath();
        path.MoveToPoint(star[0]);
        for (int i = 1; i < 10; ++i)
            path.AddLineToPoint(star[i]);
        path.CloseSubpath();
        gc->SetBrush(wxBrush(wxColour(255, 200, 40)));    // gold fill
        gc->SetPen(wxPen(wxColour(90, 60, 0), 0.7));      // thin dark outline
        gc->DrawPath(path);
    }
#else
    wxPoint ip[10];
    for (int i = 0; i < 10; ++i)
        ip[i] = wxPoint((int)(star[i].m_x + 0.5), (int)(star[i].m_y + 0.5));
    mdc.SetBrush(wxBrush(wxColour(255, 200, 40)));
    mdc.SetPen(wxPen(wxColour(90, 60, 0)));
    mdc.DrawPolygon(10, ip);
#endif
    mdc.SelectObject(wxNullBitmap);
    return bmp;
}
} // namespace

// control ids
enum
{
    SliderPage_Reset = wxID_HIGHEST,
    SliderPage_Clear,
    SliderPage_SetValue,
    SliderPage_SetMinAndMax,
    SliderPage_SetLineSize,
    SliderPage_SetPageSize,
    SliderPage_SetTickFreq,
    SliderPage_SetThumbLen,
    SliderPage_CurValueText,
    SliderPage_ValueText,
    SliderPage_MinText,
    SliderPage_MaxText,
    SliderPage_LineSizeText,
    SliderPage_PageSizeText,
    SliderPage_TickFreqText,
    SliderPage_ThumbLenText,
    SliderPage_RadioSides,
    SliderPage_BothSides,
    SliderPage_Slider
};


// Côté d'une vignette à l'écran, en pixels indépendants de la densité.
static constexpr int kFileThumbnailDip = 80;

BEGIN_EVENT_TABLE(MyFrame, wxFrame)
    EVT_ERASE_BACKGROUND(MyFrame::OnEraseBackground)
    EVT_SIZE(MyFrame::OnSize)
    EVT_MENU(ID_NotebookTabFixedWidth, MyFrame::OnNotebookFlag)
    EVT_MENU(ID_NotebookNoCloseButton, MyFrame::OnNotebookFlag)
    EVT_MENU(ID_NotebookCloseButton, MyFrame::OnNotebookFlag)
    EVT_MENU(ID_NotebookCloseButtonAll, MyFrame::OnNotebookFlag)
    EVT_MENU(ID_NotebookCloseButtonActive, MyFrame::OnNotebookFlag)
    EVT_MENU(ID_NotebookAllowTabMove, MyFrame::OnNotebookFlag)
    EVT_MENU(ID_NotebookAllowTabExternalMove, MyFrame::OnNotebookFlag)
    EVT_MENU(ID_NotebookAllowTabSplit, MyFrame::OnNotebookFlag)
    EVT_MENU(ID_NotebookScrollButtons, MyFrame::OnNotebookFlag)
    EVT_MENU(ID_NotebookWindowList, MyFrame::OnNotebookFlag)
    EVT_MENU(ID_NotebookArtGloss, MyFrame::OnNotebookFlag)
    EVT_MENU(ID_NotebookArtSimple, MyFrame::OnNotebookFlag)
    EVT_MENU(ID_NotebookAlignTop, MyFrame::OnTabAlignment)
    EVT_MENU(ID_NotebookAlignBottom, MyFrame::OnTabAlignment)
    EVT_MENU(ID_CustomizeToolbar, MyFrame::OnCustomizeToolbar)
    EVT_MENU(wxID_OPEN, MyFrame::OnOpen)
    EVT_MENU(ID_FILE_ADD, MyFrame::OnAddToView)
    EVT_UPDATE_UI(ID_FILE_ADD, MyFrame::OnUpdateUIAddToView)
    EVT_MENU(wxID_SAVE, MyFrame::OnSave)
    EVT_MENU(wxID_SAVEAS, MyFrame::OnSaveAs)
    EVT_MENU(ID_FILE_EXPORT_IMAGE, MyFrame::OnExportImage)
    EVT_AUITOOLBAR_TOOL_DROPDOWN(ID_FILE_FAV_TOOLBAR, MyFrame::OnFavoritesDropdown)
    EVT_MENU(ID_FILE_FAV_TOOLBAR, MyFrame::OnFavoritesToolbar)
    EVT_MENU_RANGE(ID_FILE_FAV_BASE, ID_FILE_FAV_LAST, MyFrame::OnFavoriteChosen)
    EVT_MENU(ID_FILE_FAV_ADD_CURRENT, MyFrame::OnAddCurrentFavorite)
    EVT_MENU(ID_FILE_FAV_MANAGE, MyFrame::OnManageFavorites)
    EVT_MENU(ID_GEOMETRY_NEW_TEAPOT, MyFrame::OnNewGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_CUBE, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_SPHERE, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_CYLINDER, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_CONE, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_CAPSULE, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_TORUS, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_SEASHELL, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_SEASHELL_VON_SEGGERN, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_KLEIN_BOTTLE, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_BREATHER, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_HYPERBOLIC_PARABOLOID, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_MONKEY_SADDLE, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_BLOBS, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_DROP, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_TORUS_KNOT, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_CINQUEFOIL_KNOT, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_TREFOIL_KNOT, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_BORROMEAN_RINGS, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_HELICOID, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_CORKSCREW, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_MOBIUS_STRIP, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_RADIAL_WAVE, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_GUIMARD, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_MENGER_SPONGE, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_LSYSTEM, MyFrame::OnNewParameterizedGeometry)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_SVG,           MyFrame::OnNewParameterizedSvg)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_TEXT3D,        MyFrame::OnNewParameterizedText3D)
    EVT_MENU(ID_GEOMETRY_NEW_PARAM_IMPLICIT,      MyFrame::OnNewParameterizedImplicit)
    EVT_MENU(ID_Settings, MyFrame::OnSettings)
    EVT_MENU(wxID_EXIT, MyFrame::OnExit)
    EVT_MENU(wxID_ABOUT, MyFrame::OnAbout)
    EVT_MENU(ID_HELP_SHORTCUTS, MyFrame::OnShortcuts)
    EVT_MENU(ID_3D_FRAME, MyFrame::On3DFrame)
    EVT_MENU(ID_3D_GRID, MyFrame::On3DGrid)
    EVT_MENU(ID_3D_CUTTING_MAT, MyFrame::On3DCuttingMat)
    EVT_MENU(ID_3D_FILL, MyFrame::On3DFill)
    EVT_MENU(ID_3D_WIREFRAME, MyFrame::On3DWireframe)
    EVT_MENU(ID_3D_SMOOTH, MyFrame::On3DSmooth)
    EVT_MENU(ID_3D_FLAT, MyFrame::On3DFlat)
    EVT_MENU(ID_3D_POINT, MyFrame::On3DPoint)
    EVT_MENU(ID_3D_WARNING, MyFrame::On3DWarning)
    EVT_MENU(ID_3D_LIGHTING, MyFrame::On3DLighting)
    EVT_CHOICE(ID_3D_SHADING, MyFrame::On3DShading)
    EVT_MENU(ID_3D_CLIPPING, MyFrame::On3DClippingPlane)
    EVT_MENU(ID_RENDER_SHOW_FPS, MyFrame::OnToggleShowFps)
    EVT_MENU(ID_VIEW_ROTATION_TRACKBALL, MyFrame::OnRotationModeMenu)
    EVT_MENU(ID_VIEW_ROTATION_TURNTABLE, MyFrame::OnRotationModeMenu)
    EVT_UPDATE_UI(ID_VIEW_ROTATION_TRACKBALL, MyFrame::OnUpdateUIRotationMode)
    EVT_UPDATE_UI(ID_VIEW_ROTATION_TURNTABLE, MyFrame::OnUpdateUIRotationMode)
    EVT_MENU(ID_VIEW_AMBIENT_OCCLUSION, MyFrame::OnAmbientOcclusionMenu)
    EVT_UPDATE_UI(ID_VIEW_AMBIENT_OCCLUSION, MyFrame::OnUpdateUIAmbientOcclusion)
    EVT_MENU(ID_BUTTON_RENDERING_BGCOLOR, MyFrame::OnBgColor)

    EVT_BUTTON(ID_BUTTON_RENDERING_BGCOLOR, MyFrame::OnBgColor)

    EVT_DIRCTRL_SELECTIONCHANGED(ID_DIRCTRL, MyFrame::OnDirCtrlSelectionChanged)
    EVT_LIST_ITEM_ACTIVATED(ID_FILESCTRL, MyFrame::OnFilesCtrlListItemActivated)
    EVT_LIST_BEGIN_DRAG(ID_FILESCTRL, MyFrame::OnFilesCtrlBeginDrag)
    EVT_LIST_ITEM_RIGHT_CLICK(ID_FILESCTRL, MyFrame::OnFilesCtrlRightClick)
    EVT_MENU(ID_FILES_CTX_OPEN, MyFrame::OnFilesCtxOpen)
    EVT_MENU(ID_FILES_CTX_ADD, MyFrame::OnFilesCtxAdd)
    EVT_MENU(ID_FILES_CTX_PROPERTIES, MyFrame::OnFilesCtxProperties)
    EVT_MENU(ID_FILES_REFRESH, MyFrame::OnFilesRefresh)
    EVT_MENU(ID_FILES_THUMBNAILS, MyFrame::OnFilesThumbnails)
    EVT_UPDATE_UI(ID_FILES_THUMBNAILS, MyFrame::OnUpdateUIFilesThumbnails)
    EVT_MENU(ID_FILES_CTX_THUMBNAIL, MyFrame::OnFilesCtxThumbnail)

    EVT_AUINOTEBOOK_PAGE_CHANGED(ID_NOTEBOOK_MAIN, MyFrame::OnNotebookPageChanged)

    EVT_RADIOBUTTON(ID_GEOMETRY_CUBE, MyFrame::OnSelectGeometry)
    EVT_RADIOBUTTON(ID_GEOMETRY_SPHERE, MyFrame::OnSelectGeometry)
    EVT_SPINCTRL(ID_GEOMETRY_SPHERE_LAT, MyFrame::OnSelectGeometrySpinEvent)
    EVT_SPINCTRL(ID_GEOMETRY_SPHERE_LNG, MyFrame::OnSelectGeometrySpinEvent)
    EVT_RADIOBUTTON(ID_GEOMETRY_CYLINDER, MyFrame::OnSelectGeometry)
    EVT_RADIOBUTTON(ID_GEOMETRY_KLEIN_BOTTLE, MyFrame::OnSelectGeometry)
    EVT_SPINCTRL(ID_GEOMETRY_KLEIN_BOTTLE_THETA, MyFrame::OnSelectGeometrySpinEvent)
    EVT_SPINCTRL(ID_GEOMETRY_KLEIN_BOTTLE_PHI, MyFrame::OnSelectGeometrySpinEvent)

	EVT_BUTTON(ID_BUTTON_SMOOTHING_TAUBIN, MyFrame::OnButtonSmoothingTaubin)
	EVT_BUTTON(ID_BUTTON_SMOOTHING_LAPLACIAN, MyFrame::OnButtonSmoothingLaplacian)

	EVT_BUTTON(ID_BUTTON_CURVATURES_TAUBIN, MyFrame::OnButtonCurvaturesTaubin)
	EVT_BUTTON(ID_BUTTON_CURVATURES_DESBRUN, MyFrame::OnButtonCurvaturesDesbrun)

	EVT_BUTTON(ID_BUTTON_NPR_COMPUTE, MyFrame::OnButtonNPRCompute)
	EVT_COMMAND_SCROLL(SliderPage_Slider, MyFrame::OnSlider)
	EVT_BUTTON(ID_BUTTON_NPR_EXPORT, MyFrame::OnButtonNPRExport)

	EVT_UPDATE_UI(ID_NotebookTabFixedWidth, MyFrame::OnUpdateUI)
    EVT_UPDATE_UI(ID_NotebookNoCloseButton, MyFrame::OnUpdateUI)
    EVT_UPDATE_UI(ID_NotebookCloseButton, MyFrame::OnUpdateUI)
    EVT_UPDATE_UI(ID_NotebookCloseButtonAll, MyFrame::OnUpdateUI)
    EVT_UPDATE_UI(ID_NotebookCloseButtonActive, MyFrame::OnUpdateUI)
    EVT_UPDATE_UI(ID_NotebookAllowTabMove, MyFrame::OnUpdateUI)
    EVT_UPDATE_UI(ID_NotebookAllowTabExternalMove, MyFrame::OnUpdateUI)
    EVT_UPDATE_UI(ID_NotebookAllowTabSplit, MyFrame::OnUpdateUI)
    EVT_UPDATE_UI(ID_NotebookScrollButtons, MyFrame::OnUpdateUI)
    EVT_UPDATE_UI(ID_NotebookWindowList, MyFrame::OnUpdateUI)
    EVT_MENU_RANGE(MyFrame::ID_FirstPerspective, MyFrame::ID_FirstPerspective+1000,
                   MyFrame::OnRestorePerspective)
    EVT_MENU(ID_TREATMENT_MAKE_TRIANGLES, MyFrame::OnTreatmentMakeTriangles)
    EVT_UPDATE_UI(ID_TREATMENT_MAKE_TRIANGLES, MyFrame::OnUpdateUITreatmentMakeTriangles)
    EVT_MENU(ID_TREATMENT_MERGE_VERTICES, MyFrame::OnTreatmentMergeVertices)
    EVT_MENU(ID_TREATMENT_REPAIR, MyFrame::OnTreatmentRepair)
    EVT_MENU(ID_TREATMENT_SPLIT_COMPONENTS, MyFrame::OnTreatmentSplitComponents)
    EVT_MENU(ID_TREATMENT_NORMALIZE, MyFrame::OnTreatmentNormalize)
    EVT_MENU(ID_TREATMENT_SMOOTHING_TAUBIN, MyFrame::OnTreatmentSmoothingTaubin)
    EVT_MENU(ID_TREATMENT_SMOOTHING_LAPLACIAN, MyFrame::OnTreatmentSmoothingLaplacian)
    EVT_MENU(ID_TREATMENT_SUBDIVISION_LOOP, MyFrame::OnTreatmentSubdivisionLoop)
    EVT_MENU(ID_TREATMENT_SUBDIVISION_KARBACHER, MyFrame::OnTreatmentSubdivisionKarbacher)
    EVT_MENU(ID_TREATMENT_SUBDIVISION_SQRT3, MyFrame::OnTreatmentSubdivisionSqrt3)
    // Treatments dock: one method combo + Apply per tab. The Apply handlers
    // dispatch to the per-method handlers based on the combo selection.
    EVT_BUTTON(ID_TREATMENT_SMOOTHING_APPLY, MyFrame::OnTreatmentApplySmoothing)
    EVT_BUTTON(ID_TREATMENT_SUBDIVISION_APPLY, MyFrame::OnTreatmentApplySubdivision)
    EVT_BUTTON(ID_TREATMENT_NORMALS_APPLY, MyFrame::OnTreatmentApplyNormals)
    EVT_MENU(ID_ShowInformation, MyFrame::OnShowWindow)
    EVT_MENU(ID_ShowTreatments, MyFrame::OnShowWindow)
    EVT_UPDATE_UI(ID_ShowTreatments, MyFrame::OnUpdateUI)
    EVT_MENU(ID_ShowLogging, MyFrame::OnShowWindow)
    EVT_MENU(ID_ShowExplorer, MyFrame::OnShowWindow)
    EVT_UPDATE_UI(ID_ShowInformation, MyFrame::OnUpdateUI)
    EVT_UPDATE_UI(ID_ShowLogging, MyFrame::OnUpdateUI)
    EVT_UPDATE_UI(ID_ShowExplorer, MyFrame::OnUpdateUI)
    EVT_AUITOOLBAR_TOOL_DROPDOWN(ID_DropDownToolbarItem, MyFrame::OnDropDownToolbarItem)
    EVT_AUI_PANE_CLOSE(MyFrame::OnPaneClose)
    EVT_AUINOTEBOOK_ALLOW_DND(wxID_ANY, MyFrame::OnAllowNotebookDnD)
    EVT_AUINOTEBOOK_PAGE_CLOSE(wxID_ANY, MyFrame::OnNotebookPageClose)
END_EVENT_TABLE()


std::vector<wxStringProperty*> g_properties;
int PropertiesSortFunction(wxPropertyGrid* propGrid, wxPGProperty* p1, wxPGProperty* p2)
{
    auto it1 = find(g_properties.begin(), g_properties.end(), p1);
    auto it2 = find(g_properties.begin(), g_properties.end(), p2);

    // If element was found
    if (it1 != g_properties.end() && it2 != g_properties.end())
    {
        int index1 = it1 - g_properties.begin();
        int index2 = it2 - g_properties.begin();
        return index1 - index2;
    }

    return -1;
    //return p1->GetBaseName().compare(p2->GetBaseName());
}

//
// drag & drop management
//
// Dépôt de fichiers de l'OS sur la FENÊTRE (hors canvas). Même règle que sur le
// canvas — la touche Shift ne change pas de sens selon la zone visée.
void MyFrame::OnDropFiles(wxDropFilesEvent& event)
{
    const wxString* dropped = event.GetFiles();
    if (!dropped)
        return;

    wxArrayString paths;
    for (int i = 0; i < event.GetNumberOfFiles(); i++)
        if (wxFileExists(dropped[i]))
            paths.Add(dropped[i]);

    if (!paths.IsEmpty())
        DropModelFiles(paths);
}


//
//
//
MyFrame::MyFrame(wxWindow* parent,
                 wxWindowID id,
                 const wxString& title,
                 const wxPoint& pos,
                 const wxSize& size,
                 long style)
        : wxFrame(parent, id, title, pos, size, style)
{
    // drag & drop management
    DragAcceptFiles(true);
    Connect(wxEVT_DROP_FILES, wxDropFilesEventHandler(MyFrame::OnDropFiles), nullptr, this);


    // tell wxAuiManager to manage this frame
    m_mgr.SetManagedWindow(this);
    m_mgr.SetFlags(m_mgr.GetFlags() | wxAUI_MGR_LIVE_RESIZE);

    // Icone de la FENETRE : barre des taches pendant l'execution, Alt+Tab,
    // coin du titre. Distincte de l'icone de l'executable (sinaia.rc), qui sert
    // elle a l'Explorateur et aux raccourcis epingles.
    //
    // SetIconS au pluriel, et depuis la RESSOURCE plutot que depuis le XPM :
    // wxIconBundle lit d'un coup les neuf tailles du groupe d'icones, et Windows
    // choisit la bonne selon le DPI et le contexte. Un SetIcon simple ne lui en
    // donnait qu'une -- 32x32, en 8 couleurs -- qu'il reechantillonnait partout
    // ailleurs. Lire la meme ressource que le .rc garantit en prime que les deux
    // icones ne peuvent pas diverger.
    //
    // GetModuleHandle(nullptr) designe l'executable lui-meme, ou la ressource est
    // compilee ; wxGetInstance() ferait la meme chose mais vit dans
    // wx/msw/private.h, un en-tete prive de wxWidgets.
    // Le nom "#1" est la forme Win32 pour designer une ressource d'IDENTIFIANT
    // NUMERIQUE -- IDI_APPICON vaut 1 dans sinaia.rc, et il vaut 1 parce que
    // l'Explorateur retient l'icone de plus petit identifiant.
    //
    // Le resultat est TESTE plutot que suppose : si la ressource manquait (rc non
    // compile, identifiant renumerote), un SetIcons sur un bundle vide laisserait
    // la fenetre SANS icone du tout -- une regression plus laide que le XPM qu'on
    // remplace. Le repli garde l'ancien comportement.
#ifdef __WINDOWS__
    wxIconBundle appIcons(wxT("#1"), ::GetModuleHandle(nullptr));
    if (appIcons.IsEmpty())
        SetIcon(wxIcon(sinaia_xpm));
    else
        SetIcons(appIcons);
#else
    SetIcon(wxIcon(sinaia_xpm));   // repli : pas de ressources Windows ailleurs
#endif

    // set up default notebook style
    m_notebook_style = wxAUI_NB_DEFAULT_STYLE | wxAUI_NB_TAB_EXTERNAL_MOVE | wxNO_BORDER;
    m_notebook_theme = 0;

    // create menu
    wxMenuBar* mb = new wxMenuBar;

    wxMenu* file_menu = new wxMenu;
    file_menu->Append(wxID_OPEN, _T("&Open\tCtrl+O"), _T("Open a file"));
    file_menu->Append(ID_FILE_ADD, _T("&Add...\tCtrl+Shift+O"), _T("Add files to the current view"));
    file_menu->Append(ID_FILES_REFRESH, _T("&Refresh folders\tF5"), _T("Reload the Files panel and the expanded folders of the Explorer"));
    file_menu->Append(wxID_SAVE, _T("&Save\tCtrl+S"), _T("Save a file"));
    file_menu->Append(wxID_SAVEAS, _T("&Save As...\tF12"), _T("Save to a new file"));
    file_menu->AppendSeparator();
    file_menu->Append(ID_FILE_EXPORT_IMAGE, _T("&Export image as..."), _T("Export current view to a BMP image"));
    file_menu->AppendSeparator();
    file_menu->Append(ID_Settings, _T("&Settings..."), _T("Configure import options"));
    file_menu->AppendSeparator();
    file_menu->Append(wxID_EXIT, _("Exit"));


    // Parameterized shapes -- live-edited via the Parameters panel
    wxMenu* basic_shapes_menu = new wxMenu;
    basic_shapes_menu->Append(ID_GEOMETRY_NEW_PARAM_CUBE, wxT("Cube..."));
    basic_shapes_menu->Append(ID_GEOMETRY_NEW_PARAM_SPHERE, wxT("Sphere..."));
    basic_shapes_menu->Append(ID_GEOMETRY_NEW_PARAM_CYLINDER, wxT("Cylinder..."));
    basic_shapes_menu->Append(ID_GEOMETRY_NEW_PARAM_CONE, wxT("Cone..."));
    basic_shapes_menu->Append(ID_GEOMETRY_NEW_PARAM_CAPSULE, wxT("Capsule..."));
    basic_shapes_menu->Append(ID_GEOMETRY_NEW_PARAM_TORUS, wxT("Torus..."));
    // La theiere de Newell est la seule forme sans equivalent parametre : c est
    // le seul rescape de l ancien sous-menu New, dont tout le reste doublonnait
    // ce menu-ci. Pas de points de suspension, elle n a aucun parametre.
    basic_shapes_menu->Append(ID_GEOMETRY_NEW_TEAPOT, wxT("Teapot"));

    // Trois entrees regroupent chacune une famille derriere un enum (cf. le
    // catalogue de maker) : les coquillages/Klein/breather, les quatre champs de
    // hauteur et les quatre noeuds. Le sous-menu Knots disparait de ce fait.
    wxMenu* parametric_surfaces_menu = new wxMenu;
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_SEASHELL,              wxT("Seashell..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_SEASHELL_VON_SEGGERN,  wxT("Seashell (von Seggern)..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_KLEIN_BOTTLE,          wxT("Klein Bottle..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_BREATHER,              wxT("Breather..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_HYPERBOLIC_PARABOLOID, wxT("Hyperbolic Paraboloid..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_MONKEY_SADDLE,         wxT("Monkey Saddle..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_BLOBS,                 wxT("Blobs..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_DROP,                  wxT("Drop..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_HELICOID,              wxT("Helicoid..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_CORKSCREW,             wxT("Corkscrew..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_MOBIUS_STRIP,          wxT("Mobius Strip..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_RADIAL_WAVE,           wxT("Radial Wave..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_GUIMARD,               wxT("Guimard..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_TORUS_KNOT, wxT("Torus Knot..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_CINQUEFOIL_KNOT, wxT("Cinquefoil Knot..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_TREFOIL_KNOT, wxT("Trefoil Knot..."));
    parametric_surfaces_menu->Append(ID_GEOMETRY_NEW_PARAM_BORROMEAN_RINGS, wxT("Borromean Rings..."));

    wxMenu* fractal_shapes_menu = new wxMenu;
    fractal_shapes_menu->Append(ID_GEOMETRY_NEW_PARAM_MENGER_SPONGE, wxT("Menger Sponge..."));
    fractal_shapes_menu->Append(ID_GEOMETRY_NEW_PARAM_LSYSTEM, wxT("L-system..."));

    wxMenu* svg_shapes_menu = new wxMenu;
    svg_shapes_menu->Append(ID_GEOMETRY_NEW_PARAM_SVG, wxT("SVG extrusion..."));

    wxMenu* text_shapes_menu = new wxMenu;
    text_shapes_menu->Append(ID_GEOMETRY_NEW_PARAM_TEXT3D, wxT("Import from font..."));

    wxMenu* pointcloud_shapes_menu = new wxMenu;
    pointcloud_shapes_menu->Append(ID_GEOMETRY_NEW_PARAM_IMPLICIT, wxT("Implicit surface (PLY)..."));

    // Les familles sont directement sous Geometry : le niveau Create ne servait
    // qu a ajouter un clic, tout ce menu creant de la geometrie.
    wxMenu* geometry_menu = new wxMenu;
    geometry_menu->AppendSubMenu(basic_shapes_menu, wxT("Basic Shapes"));
    geometry_menu->AppendSubMenu(parametric_surfaces_menu, wxT("Parametric Surfaces"));
    geometry_menu->AppendSubMenu(fractal_shapes_menu, wxT("Fractal Shapes"));
    geometry_menu->AppendSubMenu(svg_shapes_menu, wxT("From SVG"));
    geometry_menu->AppendSubMenu(text_shapes_menu, wxT("From Font"));
    geometry_menu->AppendSubMenu(pointcloud_shapes_menu, wxT("From Point Cloud"));


    wxMenu* options_menu = new wxMenu;

    // The notebook appearance options (theme, close button, alignment, tab
    // flags) have been moved to the "2D Panel" tab of the Settings dialog
    // (File > Settings...). See SettingsDialog / PanelSettings. The 3D view
    // options below stay in the menu, where they apply live.
    wxMenu* panel_menu = new wxMenu;
    panel_menu->Append(ID_BUTTON_RENDERING_BGCOLOR, _("Background"));
    panel_menu->AppendCheckItem(ID_RENDER_SHOW_FPS, _("Show FPS"));
    panel_menu->AppendCheckItem(ID_3D_CUTTING_MAT, _("Base de coupe"));
    // Left-drag rotation law. The checked item is refreshed from the active
    // view each time the menu opens (OnUpdateUIRotationMode).
    wxMenu* trackballs_menu = new wxMenu;
    trackballs_menu->AppendRadioItem(ID_VIEW_ROTATION_TRACKBALL, _("Trackball"),
                                     _("Free rotation on a virtual sphere"));
    trackballs_menu->AppendRadioItem(ID_VIEW_ROTATION_TURNTABLE, _("Turntable"),
                                     _("Rotation about the vertical Z axis, level horizon"));
    panel_menu->AppendSubMenu(trackballs_menu, wxT("Trackballs"));
    // Screen-space AO of all views; new tabs inherit it (OnAmbientOcclusionMenu).
    panel_menu->AppendCheckItem(ID_VIEW_AMBIENT_OCCLUSION, _("Ambient occlusion"),
                                _("Screen-space ambient occlusion in all views, recomputed every frame"));
    options_menu->AppendSubMenu(panel_menu, wxT("3D Panel"));

    wxMenu* windows_menu = new wxMenu;
    windows_menu->AppendCheckItem(ID_ShowInformation, _("Information"));
    // Même garde que l'AddPane du dock : sans le panneau, cette case à cocher
    // n'aurait plus rien à afficher/masquer (GetPane renverrait le panneau
    // invalide statique de wxAUI, et le clic serait sans effet). Un contrôle
    // mort dans un menu est le même défaut que le catalogue de formats qui
    // annonçait STEP sans OCCT.
#ifdef CG_SINAIA_TREATMENTS
    windows_menu->AppendCheckItem(ID_ShowTreatments, _("Treatments"));
#endif
    windows_menu->AppendCheckItem(ID_ShowLogging, _("Logging Window"));
    windows_menu->AppendCheckItem(ID_ShowExplorer, _("Explorer"));
    windows_menu->AppendSeparator();
    windows_menu->AppendCheckItem(ID_FILES_THUMBNAILS, _("Thumbnails in the Files panel"));
    options_menu->AppendSubMenu(windows_menu, wxT("Windows"));

    // F1 : la touche d'aide usuelle, libre dans sinaia (aucun autre accélérateur
    // ni gestionnaire de touche ne la lit). About reste en dernier.
    wxMenu* help_menu = new wxMenu;
    help_menu->Append(ID_HELP_SHORTCUTS, _("&Shortcuts...\tF1"), _("List the keyboard and mouse shortcuts"));
    help_menu->AppendSeparator();
    help_menu->Append(wxID_ABOUT, _("About..."));

    // Smoothing / Subdivision / Decimation now live as tabs of the "Treatments"
    // dock (Options > Windows > Treatments), each with a method combo + Apply.
    wxMenu* treatments_menu = new wxMenu;
    treatments_menu->Append(ID_TREATMENT_MAKE_TRIANGLES, _("Make triangles"));
    treatments_menu->Append(ID_TREATMENT_MERGE_VERTICES, _("Merge vertices"));
    treatments_menu->Append(ID_TREATMENT_REPAIR, _("Repair"),
                            _("Weld vertices, remove degenerate and duplicate faces"));
    treatments_menu->Append(ID_TREATMENT_SPLIT_COMPONENTS, _("Split components"),
                            _("Replace each mesh of the target model by its connected components"));
    treatments_menu->Append(ID_TREATMENT_NORMALIZE, _("Normalize"));

    mb->Append(file_menu, _("File"));
    mb->Append(geometry_menu, _("Geometry"));
    mb->Append(treatments_menu, _("Treatments"));
    mb->Append(options_menu, _("Options"));
    mb->Append(help_menu, _("Help"));

    SetMenuBar(mb);

    CreateStatusBar(2);
    int statusWidths[2] = { -1, 100 };
    GetStatusBar()->SetStatusWidths(2, statusWidths);
    GetStatusBar()->SetStatusText(_("Ready"));


    // min size for the frame itself isn't completely done.
    // see the end up wxAuiManager::Update() for the test
    // code. For now, just hard code a frame minimum size
    SetMinSize(wxSize(400,300));

    // prepare a few custom overflow elements for the toolbars' overflow buttons
    
    wxAuiToolBarItemArray prepend_items;
    wxAuiToolBarItemArray append_items;
    wxAuiToolBarItem item;
    item.SetKind(wxITEM_SEPARATOR);
    append_items.Add(item);
    item.SetKind(wxITEM_NORMAL);
    item.SetId(ID_CustomizeToolbar);
    item.SetLabel(_("Customize..."));
    append_items.Add(item);


    // create some toolbars

    //
    m_pToolBar2 = new wxAuiToolBar(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxAUI_TB_HORZ_LAYOUT | wxAUI_TB_GRIPPER);
    m_pToolBar2->SetToolBitmapSize(wxSize(16,16));

    wxBitmap tb2_bmp1 = wxArtProvider::GetBitmap(wxART_QUESTION, wxART_OTHER, wxSize(16,16));
    //tb2->AddTool(wxID_OPEN, wxBitmap(open_xpm), wxNullBitmap, false, -1, -1, (wxObject *) nullptr, _("Open"));
    //tb2->AddTool(wxID_SAVEAS, wxBitmap(save_xpm), wxNullBitmap, false, -1, -1, (wxObject *) nullptr, _("Save"));
    //tb2->AddTool(ID_SampleItem+3, wxT("Test"), wxBitmap (open_xpm));
    //tb2->AddTool(ID_SampleItem+4, wxT("Test"), wxBitmap (save_xpm));
    wxBitmap tb2_open = wxArtProvider::GetBitmap(wxART_FILE_OPEN, wxART_OTHER, wxSize(16,16));
    wxBitmap tb2_save = wxArtProvider::GetBitmap(wxART_FILE_SAVE, wxART_OTHER, wxSize(16,16));
    wxBitmap tb2_saveas = wxArtProvider::GetBitmap(wxART_FILE_SAVE_AS, wxART_OTHER, wxSize(16,16));
    m_pToolBar2->AddTool(wxID_OPEN, wxT("Test"), tb2_open);
    // Favorite directories: a dropdown button between Open and Save. The arrow
    // (or the button body) unfolds the favorites list + Add current / Manage.
    // Icon = folder with a star in its top-left corner (composed at runtime).
    wxBitmap tb2_fav = MakeFavoritesToolBitmap();
    m_pToolBar2->AddTool(ID_FILE_FAV_TOOLBAR, wxT("Favorites"), tb2_fav, _("Favorite directories"));
    m_pToolBar2->SetToolDropDown(ID_FILE_FAV_TOOLBAR, true);
    //m_pToolBar2->AddTool(wxID_SAVE, wxT("Test"), tb2_save);
    m_pToolBar2->AddTool(wxID_SAVEAS, wxT("Test"), tb2_saveas);
    m_pToolBar2->AddTool(ID_3D_FRAME, wxT("Repere"), wxBitmap(repere_xpm));
    m_pToolBar2->AddTool(ID_3D_GRID, wxT("Grid"), wxBitmap(grid_xpm));
    m_pToolBar2->AddTool(ID_3D_CUTTING_MAT, wxT("Base de coupe"), wxBitmap(cutting_mat_xpm),
                         _("Base de coupe (tapis quadrille de reference)"));
    m_pToolBar2->AddTool(ID_3D_FILL, wxT("Test"), wxBitmap (fill_xpm));
    m_pToolBar2->AddTool(ID_3D_WIREFRAME, wxT("Test"), wxBitmap (wireframe_xpm));
    m_pToolBar2->AddTool(ID_3D_POINT, wxT("Test"), wxBitmap (cloud_xpm));
    m_pToolBar2->AddSeparator();
    m_pToolBar2->AddTool(ID_3D_WARNING, wxT("Warning"), wxBitmap(warning_xpm));
    m_pToolBar2->AddSeparator();
    m_pToolBar2->AddTool(ID_3D_SMOOTH, wxT("Test"), wxBitmap (smooth_xpm));
    m_pToolBar2->AddTool(ID_3D_FLAT, wxT("Test"), wxBitmap (flat_xpm));
    m_pToolBar2->AddSeparator();
    m_pToolBar2->AddTool(ID_3D_LIGHTING, wxT("Test"), wxBitmap (light_xpm));

    // MODE D'OMBRAGE. Un wxChoice et non une bascule : « d'ou vient la couleur
    // des faces » a plus de deux reponses utiles, et l'ordre des entrees suit
    // celui de CG_shading_mode -- la selection EST l'indice de l'enumeration,
    // ce qui evite une table de correspondance a tenir a jour des deux cotes.
    m_pToolBar2->AddSeparator();
    m_pShadingChoice = new wxChoice(m_pToolBar2, ID_3D_SHADING);
    m_pShadingChoice->Append(_("Materiaux"));
    m_pShadingChoice->Append(_("Neutre"));
    m_pShadingChoice->Append(_("Couleurs par sommet"));
    // Les materiaux du maillage, programme PBR ecarte : un materiau PBR y est
    // rendu en Phong, avec ce que ce modele sait exploiter de ses cartes.
    m_pShadingChoice->Append(_("Materiaux sans PBR"));
    m_pShadingChoice->SetSelection(0);
    m_pShadingChoice->SetToolTip(_("Source de la couleur des faces"));
    m_pToolBar2->AddControl(m_pShadingChoice);
    //m_pToolBar2->SetCustomOverflowItems(prepend_items, append_items);
    m_pToolBar2->AddSeparator();
    m_pToolBar2->AddTool(ID_3D_CLIPPING, wxT("Clipping"), wxBitmap(planar_cut));
    m_pToolBar2->Realize();

/*
    wxAuiToolBar* tb3 = new wxAuiToolBar(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                         wxAUI_TB_DEFAULT_STYLE | wxAUI_TB_OVERFLOW);
    tb3->SetToolBitmapSize(wxSize(16,16));
    wxBitmap tb3_bmp1 = wxArtProvider::GetBitmap(wxART_FOLDER, wxART_OTHER, wxSize(16,16));
    tb3->AddTool(ID_SampleItem+16, wxT("Test2"), tb3_bmp1);
    tb3->AddTool(ID_SampleItem+17, wxT("Test"), tb3_bmp1);
    tb3->AddTool(ID_SampleItem+18, wxT("Test"), tb3_bmp1);
    tb3->AddTool(ID_SampleItem+19, wxT("Test"), tb3_bmp1);
    tb3->AddSeparator();
    tb3->AddTool(ID_SampleItem+20, wxT("Test"), tb3_bmp1);
    tb3->AddTool(ID_SampleItem+21, wxT("Test"), tb3_bmp1);
    tb3->SetCustomOverflowItems(prepend_items, append_items);
    tb3->Realize();
*/

/*
    wxAuiToolBar* tb4 = new wxAuiToolBar(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                         wxAUI_TB_DEFAULT_STYLE | 
                                         wxAUI_TB_OVERFLOW |
                                         wxAUI_TB_TEXT |
                                         wxAUI_TB_HORZ_TEXT);
    tb4->SetToolBitmapSize(wxSize(16,16));
    wxBitmap tb4_bmp1 = wxArtProvider::GetBitmap(wxART_NORMAL_FILE, wxART_OTHER, wxSize(16,16));
    tb4->AddTool(ID_DropDownToolbarItem, wxT("Item 1"), tb4_bmp1);
    tb4->AddTool(ID_SampleItem+23, wxT("Item 2"), tb4_bmp1);
    tb4->AddTool(ID_SampleItem+24, wxT("Item 3"), tb4_bmp1);
    tb4->AddTool(ID_SampleItem+25, wxT("Item 4"), tb4_bmp1);
    tb4->AddSeparator();
    tb4->AddTool(ID_SampleItem+26, wxT("Item 5"), tb4_bmp1);
    tb4->AddTool(ID_SampleItem+27, wxT("Item 6"), tb4_bmp1);
    tb4->AddTool(ID_SampleItem+28, wxT("Item 7"), tb4_bmp1);
    tb4->AddTool(ID_SampleItem+29, wxT("Item 8"), tb4_bmp1);
    tb4->SetToolDropDown(ID_DropDownToolbarItem, true);
    tb4->SetCustomOverflowItems(prepend_items, append_items);
    tb4->Realize();
*/

/*
    wxAuiToolBar* tb5 = new wxAuiToolBar(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                         wxAUI_TB_DEFAULT_STYLE | wxAUI_TB_OVERFLOW | wxAUI_TB_VERTICAL);
    tb5->SetToolBitmapSize(wxSize(48,48));
    tb5->AddTool(ID_SampleItem+30, wxT("Test"), wxArtProvider::GetBitmap(wxART_ERROR));
    tb5->AddSeparator();
    tb5->AddTool(ID_SampleItem+31, wxT("Test"), wxArtProvider::GetBitmap(wxART_QUESTION));
    tb5->AddTool(ID_SampleItem+32, wxT("Test"), wxArtProvider::GetBitmap(wxART_INFORMATION));
    tb5->AddTool(ID_SampleItem+33, wxT("Test"), wxArtProvider::GetBitmap(wxART_WARNING));
    tb5->AddTool(ID_SampleItem+34, wxT("Test"), wxArtProvider::GetBitmap(wxART_MISSING_IMAGE));
    tb5->SetCustomOverflowItems(prepend_items, append_items);
    tb5->Realize();
*/

    // add a bunch of panes
/*
    m_mgr.AddPane(CreateSizeReportCtrl(), wxAuiPaneInfo().
                  Name(wxT("test1")).Caption(wxT("Pane Caption")).
                  Top());

    m_mgr.AddPane(CreateSizeReportCtrl(), wxAuiPaneInfo().
                  Name(wxT("test2")).Caption(wxT("Client Size Reporter")).
                  Bottom().Position(1).
                  CloseButton(true).MaximizeButton(true));

    m_mgr.AddPane(CreateSizeReportCtrl(), wxAuiPaneInfo().
                  Name(wxT("test3")).Caption(wxT("Client Size Reporter")).
                  Bottom().
                  CloseButton(true).MaximizeButton(true));

    m_mgr.AddPane(CreateSizeReportCtrl(), wxAuiPaneInfo().
                  Name(wxT("test4")).Caption(wxT("Pane Caption")).
                  Left());

    m_mgr.AddPane(CreateSizeReportCtrl(), wxAuiPaneInfo().
                  Name(wxT("test5")).Caption(wxT("No Close Button")).
                  Right().CloseButton(false));

    m_mgr.AddPane(CreateSizeReportCtrl(), wxAuiPaneInfo().
                  Name(wxT("test6")).Caption(wxT("Client Size Reporter")).
                  Right().Row(1).
                  CloseButton(true).MaximizeButton(true));

    m_mgr.AddPane(CreateSizeReportCtrl(), wxAuiPaneInfo().
                  Name(wxT("test7")).Caption(wxT("Client Size Reporter")).
                  Left().Layer(1).
                  CloseButton(true).MaximizeButton(true));
*/


    m_propertiesGrid = new wxPropertyGrid(
        this, // parent
        ID_PROPERTIESCTRL, // id
        wxDefaultPosition, // position
        wxDefaultSize, // size
        // Here are just some of the supported window styles
        wxPG_AUTO_SORT | // Automatic sorting after items added
        wxPG_SPLITTER_AUTO_CENTER | // Automatically center splitter until user manually adjusts it
        // Default style
        wxPG_DEFAULT_STYLE);

    m_propertiesGrid->SetSortFunction(PropertiesSortFunction);
    // Show property help strings as tooltips — used to surface the full source
    // path when hovering the "File" row (its value is only the file basename).
    m_propertiesGrid->SetExtraStyle(m_propertiesGrid->GetExtraStyle() | wxPG_EX_HELP_AS_TOOLTIPS);
    g_properties = {
        new wxStringProperty("File"),
        new wxStringProperty("Meshes"),
        new wxStringProperty("Vertices"),
        new wxStringProperty("Faces") ,
        new wxStringProperty("Triangle mesh"),
        new wxStringProperty("Borders"),
        new wxStringProperty("Non manifold edges"),
        new wxStringProperty("Bounding box X"),
        new wxStringProperty("Bounding box Y"),
        new wxStringProperty("Bounding box Z"),
        new wxStringProperty("Size X"),
        new wxStringProperty("Size Y"),
        new wxStringProperty("Size Z"),
    };
    for (auto& property : g_properties)
    {
        m_propertiesGrid->Append(property);
        property->ChangeFlag(wxPG_PROP_READONLY, true);
    }

    // m_propertiesGrid is added below, grouped into the "Information" notebook.

    // Parameters panel: live-edits the active parameterized geometry. Hidden
    // by default; UpdateContextualPanes() reveals it only when the active tab
    // drives a parameterized object.
    m_pParamPanel = new PropertyPanel(this);
    m_pParamPanel->SetOnChanged([this]() { this->OnParameterChanged(); });
    m_mgr.AddPane(m_pParamPanel, wxAuiPaneInfo().Name(wxT("Parameters")).Caption(wxT("Parameters")).Right().BestSize(250, -1).MinSize(200, -1).Hide());

    // Curvature panel: lets the user choose which curvature to display. Hidden
    // until curvature visualization is active for the current tab. The
    // callbacks recompute (method change) or recolour (type change) the model.
    m_pCurvaturePanel = new CurvaturePanel(this);
    m_pCurvaturePanel->SetOnMethodChanged([this](TensorMethodId method) {
        MyGLCanvas* pCanvas = m_pCtrl ? CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection())) : nullptr;
        if (!pCanvas) return;
        CurvatureState& st = m_curvatureByCanvas[pCanvas];
        st.method = method;
        // Only recompute/recolour when the visualization is on; otherwise the
        // method is just remembered for when "Apply visualization" is checked.
        if (st.enabled)
            ApplyCurvature(pCanvas, method, st.type);
    });
    m_pCurvaturePanel->SetOnTypeChanged([this](CurvatureType type) {
        MyGLCanvas* pCanvas = m_pCtrl ? CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection())) : nullptr;
        if (!pCanvas) return;
        m_curvatureByCanvas[pCanvas];  // ensure an entry exists to store the type
        RecolorCurvature(pCanvas, type);
    });
    m_pCurvaturePanel->SetOnEnableChanged([this](bool enabled) {
        MyGLCanvas* pCanvas = m_pCtrl ? CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection())) : nullptr;
        if (pCanvas) SetCurvatureEnabled(pCanvas, enabled);
    });
    // m_pCurvaturePanel is added below as the "Curvature" tab of the Treatments dock.

    // Decimation parameters panel — added below as the "Decimation" tab of the
    // Treatments dock. Apply runs ApplyDecimation() on the active canvas.
    m_pDecimationPanel = new DecimationPanel(this);
    m_pDecimationPanel->SetOnApply([this]() { ApplyDecimation(); });


    m_hierarchyMeshes = CreateHierarchyMeshesTreeCtrl();
    m_hierarchyMaterials = CreateHierarchyMaterialsTreeCtrl();

    // Panneau "Models" : liste défilante, une ligne par Model (nom + œil + poubelle).
    BuildModelsIcons();
    m_modelsPanel = new wxScrolledWindow(this, ID_OPENFILESLIST);
    m_modelsPanel->SetScrollRate(0, 10);
    m_modelsPanel->SetSizer(new wxBoxSizer(wxVERTICAL));

    // Group Properties / Meshes / Materials as tabs of a single dockable
    // "Information" pane (saves dock space vs three stacked panes). The controls
    // are reparented into an AUI notebook. No close buttons / no external tab
    // move, so the frame's catch-all notebook close/DND handlers never fire on
    // it, and PAGE_CHANGED is bound to the main notebook id only.
    m_pInfoNotebook = new wxAuiNotebook(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                        wxAUI_NB_TOP | wxAUI_NB_TAB_MOVE | wxAUI_NB_SCROLL_BUTTONS);
    m_propertiesGrid->Reparent(m_pInfoNotebook);
    m_hierarchyMeshes->Reparent(m_pInfoNotebook);
    m_hierarchyMaterials->Reparent(m_pInfoNotebook);
    m_pInfoNotebook->AddPage(m_propertiesGrid,    _("Properties"));
    m_pInfoNotebook->AddPage(m_hierarchyMeshes,   _("Meshes"));
    m_pInfoNotebook->AddPage(m_hierarchyMaterials, _("Materials"));
    // Empilés à droite dans la même rangée : "Models" AU-DESSUS (Position 0), puis
    // "Model information" en dessous (Position 1).
    m_mgr.AddPane(m_modelsPanel, wxAuiPaneInfo().Name(wxT("Models")).Caption(wxT("Models"))
                  .Right().Layer(1).Row(0).Position(0).BestSize(280, 110).MinSize(160, 70));
    // Name interne inchangé ("Information" : référencé par le menu Affichage et la
    // persistance de layout) ; seul le libellé visible passe à "Model information".
    m_mgr.AddPane(m_pInfoNotebook, wxAuiPaneInfo().Name(wxT("Information")).Caption(wxT("Model information"))
                  .Right().Layer(1).Row(0).Position(1).BestSize(280, 500).MinSize(220, 200));

    // "Treatments" dock: Smoothing / Subdivision / Normals / Decimation tabs.
    // Each operation tab is a method combo + Apply, applied to the active model.
    m_pTreatmentsNotebook = new wxAuiNotebook(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                              wxAUI_NB_TOP | wxAUI_NB_SCROLL_BUTTONS);
    {
        wxPanel *page = new wxPanel(m_pTreatmentsNotebook, wxID_ANY);
        page->SetBackgroundColour(*wxWHITE);
        wxBoxSizer *s = new wxBoxSizer(wxVERTICAL);
        s->Add(new wxStaticText(page, wxID_ANY, _("Method")), 0, wxLEFT | wxRIGHT | wxTOP, 6);
        wxArrayString methods;
        methods.Add(_("Taubin"));
        methods.Add(_("Laplacian"));
        m_pSmoothingMethodCombo = new wxComboBox(page, wxID_ANY, methods[0], wxDefaultPosition,
                                                 wxDefaultSize, methods, wxCB_READONLY);
        m_pSmoothingMethodCombo->SetSelection(0);
        s->Add(m_pSmoothingMethodCombo, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);
        s->Add(new wxButton(page, ID_TREATMENT_SMOOTHING_APPLY, _("Apply smoothing")), 0, wxEXPAND | wxALL, 6);
        page->SetSizer(s);
        m_pTreatmentsNotebook->AddPage(page, _("Smoothing"));
    }
    {
        wxPanel *page = new wxPanel(m_pTreatmentsNotebook, wxID_ANY);
        page->SetBackgroundColour(*wxWHITE);
        wxBoxSizer *s = new wxBoxSizer(wxVERTICAL);
        s->Add(new wxStaticText(page, wxID_ANY, _("Method")), 0, wxLEFT | wxRIGHT | wxTOP, 6);
        wxArrayString methods;
        methods.Add(_("Loop"));
        methods.Add(_("Karbacher"));
        methods.Add(_("Sqrt(3)"));
        m_pSubdivisionMethodCombo = new wxComboBox(page, wxID_ANY, methods[0], wxDefaultPosition,
                                                   wxDefaultSize, methods, wxCB_READONLY);
        m_pSubdivisionMethodCombo->SetSelection(0);
        s->Add(m_pSubdivisionMethodCombo, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);
        s->Add(new wxButton(page, ID_TREATMENT_SUBDIVISION_APPLY, _("Apply subdivision")), 0, wxEXPAND | wxALL, 6);
        page->SetSizer(s);
        m_pTreatmentsNotebook->AddPage(page, _("Subdivision"));
    }
    {
        wxPanel *page = new wxPanel(m_pTreatmentsNotebook, wxID_ANY);
        page->SetBackgroundColour(*wxWHITE);
        wxBoxSizer *s = new wxBoxSizer(wxVERTICAL);
        s->Add(new wxStaticText(page, wxID_ANY, _("Method")), 0, wxLEFT | wxRIGHT | wxTOP, 6);
        wxArrayString methods;
        methods.Add(_("Gouraud (equal weight)"));
        methods.Add(_("Thurmer (angle weighted)"));
        methods.Add(_("Max (Nelson Max)"));
        m_pNormalsMethodCombo = new wxComboBox(page, wxID_ANY, methods[1], wxDefaultPosition,
                                               wxDefaultSize, methods, wxCB_READONLY);
        m_pNormalsMethodCombo->SetSelection(1); // default: Thurmer (angle-weighted)
        s->Add(m_pNormalsMethodCombo, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);
        s->Add(new wxButton(page, ID_TREATMENT_NORMALS_APPLY, _("Apply normals")), 0, wxEXPAND | wxALL, 6);
        page->SetSizer(s);
        m_pTreatmentsNotebook->AddPage(page, _("Normals"));
    }
    // Curvature tab: live curvature-visualization panel (method + type +
    // "Apply visualization"), reparented into the notebook.
    m_pCurvaturePanel->Reparent(m_pTreatmentsNotebook);
    m_pTreatmentsNotebook->AddPage(m_pCurvaturePanel, _("Curvature"));

    // Decimation tab: the full parameters panel, reparented into the notebook.
    m_pDecimationPanel->Reparent(m_pTreatmentsNotebook);
    m_pTreatmentsNotebook->AddPage(m_pDecimationPanel, _("Decimation"));

    // Empilé à droite, sous "Model information" (Position 2 dans la même rangée).
    //
    // Seul point de garde du panneau Treatments (option CMake
    // ENABLE_SINAIA_TREATMENTS -> CG_SINAIA_TREATMENTS). Sans elle, le notebook
    // et ses cinq onglets sont bien construits mais ne sont JAMAIS rattachés à
    // l'AUI : le dock n'apparaît pas.
    //
    // Ne pas étendre cette garde à la construction ci-dessus sans traiter les
    // ~47 références à m_pTreatmentsNotebook / m_pCurvaturePanel /
    // m_pDecimationPanel ailleurs dans ce fichier, sous peine de casser la
    // compilation dans la configuration désactivée -- que rien ne teste.
    //
    // Le notebook reste parenté à `this` : wxWidgets le détruira avec la frame,
    // même non rattaché. Pas de fuite.
#ifdef CG_SINAIA_TREATMENTS
    m_mgr.AddPane(m_pTreatmentsNotebook, wxAuiPaneInfo().Name(wxT("Treatments")).Caption(wxT("Treatments"))
                  .Right().Layer(1).Row(0).Position(2).BestSize(280, 360).MinSize(220, 180));
#endif


    m_dcDirectory = new wxGenericDirCtrl(this, ID_DIRCTRL, wxT(""), wxDefaultPosition, wxSize(142, 120), wxSIMPLE_BORDER | wxDIRCTRL_DIR_ONLY, wxT("All files (*.*)|*.*"), 0);
    {
        wxTreeCtrl* tree = m_dcDirectory->GetTreeCtrl();
        wxTreeItemIdValue cookie;
        wxTreeItemId child = tree->GetFirstChild(tree->GetRootItem(), cookie);
        while (child.IsOk()) {
            tree->Expand(child);
            child = tree->GetNextChild(tree->GetRootItem(), cookie);
        }
    }
    m_mgr.AddPane(m_dcDirectory, wxAuiPaneInfo().Name(wxT("Explorer")).Caption(wxT("Explorer")).Left());

    /*m_mgr.AddPane(m_dcDirectory, wxAuiPaneInfo().
        Name(wxT("test7")).Caption(wxT("Dir Tree")).
        Bottom().Layer(1).Position(1).
        CloseButton(true).MaximizeButton(true));
 */

    // Multi-sélection (pas de wxLC_SINGLE_SEL) : ouvrir ou glisser plusieurs
    // fichiers d'un coup est un geste courant, l'activation comme le glisser
    // parcourent la sélection entière.
    m_filesCtrl = new wxListCtrl(this, ID_FILESCTRL, wxDefaultPosition, wxDefaultSize, wxLC_LIST);
#ifdef __WXMSW__
    // Nom complet au survol d'un libellé tronqué.
    ListView_SetExtendedListViewStyleEx(static_cast<HWND>(m_filesCtrl->GetHandle()),
                                        LVS_EX_INFOTIP | LVS_EX_LABELTIP, LVS_EX_INFOTIP | LVS_EX_LABELTIP);
#endif
    m_thumbnails = std::make_unique<ThumbnailService>(
        [this](const wxString& path, const ThumbnailService::Pixels* pixels) { OnThumbnailReady(path, pixels); });
    wxConfig::Get()->Read(wxT("/Files/Thumbnails"), &m_filesThumbnails, true);
    ApplyFilesViewMode();
    m_mgr.AddPane(m_filesCtrl, wxAuiPaneInfo().Name(wxT("Files")).Caption(wxT("Files")).Bottom()
                                              .BestSize(FromDIP(wxSize(600, kFileThumbnailDip + 72)))
                                              // Une rangée de vignettes et ses libellés.
                                              .MinSize(FromDIP(wxSize(160, kFileThumbnailDip + 52))));

    // Favorites + last-used directory: the app's first persistent state (wxConfig,
    // enabled by the app/vendor name set in MyApp::OnInit). Fill the File >
    // Favorite Directories submenu, and open the Explorer at the last directory
    // used when it still exists.
    LoadFavorites();
    // Avant CreateNotebook : le premier canvas lit le mode a sa construction.
    LoadRotationMode();
    {
        const wxString lastDir = LoadLastDir();
        if (!lastDir.empty() && wxDirExists(lastDir))
        {
            m_dcDirectory->SetPath(lastDir);
            // Une fois la fenêtre à sa taille : remplie avant, la vue en icônes
            // s'ouvrirait défilée jusqu'en bas.
            CallAfter([this]() { PopulateFilesList(m_dcDirectory->GetPath()); });
        }
    }

    // Après chaque défilement ou redimensionnement, quel qu'en soit le moyen.
    m_filesCtrl->Bind(wxEVT_IDLE, [this](wxIdleEvent& evt) { evt.Skip(); PrioritizeVisibleThumbnails(); });

    m_explorerSync = std::make_unique<ExplorerSync>(m_dcDirectory,
        [this]() { RefreshFilesList(m_dcDirectory->GetPath()); });
    Bind(wxEVT_ACTIVATE, [this](wxActivateEvent& evt) {
        evt.Skip();
        if (evt.GetActive() && m_explorerSync)
            m_explorerSync->OnAppActivated();
    });

    m_pWndLogging = CreateTextCtrl(wxT("Logging...\n"));
    m_mgr.AddPane(m_pWndLogging, wxAuiPaneInfo().Name(wxT("Logging Window")).Caption(wxT("Logging Window")).Bottom());
#ifdef _WIN32
    // Le manifeste demande UTF-8 ; un Windows trop ancien, ou un exe sans lui, l'ignore.
    if (::GetACP() != CP_UTF8)
        *m_pWndLogging << wxString::Format(
            _T("Warning: file names with accents or non-Latin characters cannot be opened or saved correctly ")
            _T("(ANSI code page %u, UTF-8 expected: Windows 10 1903 or later).\n"), ::GetACP());
#endif
    /*
    m_mgr.AddPane(m_pWndLogging, wxAuiPaneInfo().
                  Name(wxT("test10")).Caption(wxT("Logging Window")).
                  Bottom().Layer(1).Position(1));
                  */
    
    /*
    m_mgr.AddPane(CreateSizeReportCtrl(), wxAuiPaneInfo().
                  Name(wxT("test11")).Caption(wxT("Fixed Pane")).
                  Bottom().Layer(1).Position(2).Fixed());


    m_mgr.AddPane(new SettingsPanel(this,this), wxAuiPaneInfo().
                  Name(wxT("settings")).Caption(wxT("Dock Manager Settings")).
                  Dockable(false).Float().Hide());
*/
    // create some center panes
/*
    m_mgr.AddPane(CreateGrid(), wxAuiPaneInfo().Name(wxT("grid_content")).
                  CenterPane().Hide());

    m_mgr.AddPane(CreateSizeReportCtrl(), wxAuiPaneInfo().Name(wxT("sizereport_content")).
                  CenterPane().Hide());

    m_mgr.AddPane(CreateTextCtrl(), wxAuiPaneInfo().Name(wxT("text_content")).
                  CenterPane().Hide());

    m_mgr.AddPane(CreateHTMLCtrl(), wxAuiPaneInfo().Name(wxT("html_content")).
                  CenterPane().Hide());
*/




    // PUITS DE JOURNALISATION DE cgre -- a poser avant le premier appel a cgre.
    //
    // cgre etait muet ici : ses messages partaient sur stdout / stderr, qu'une
    // application wxWidgets sans console ne montre a personne. Un shader qui ne
    // compile pas s'y presentait comme un ecran noir sans explication. On y
    // branche la fenetre « Logging Window », deja construite plus haut.
    //
    // Le puits est retire dans ~MyFrame : il capture `this`, et Log() ecrit dans
    // m_pWndLogging.
    cgre::SetLogSink([this](const std::string& message) { Log(message); });

    // CONTEXTE GL RACINE -- doit etre cree AVANT le premier MyGLCanvas.
    //
    // CreateNotebook() juste en dessous instancie deja un MyGLCanvas : la racine
    // doit exister maintenant pour que ce premier canvas, comme tous les
    // suivants, soit cree en partage avec elle (MyGLCanvas::SetSharedContext).
    // Sans partage, chaque onglet a son propre groupe d'objets GL et un
    // identifiant de texture, de VBO ou de programme GLSL ne vaut que dans
    // l'onglet qui l'a cree.
    //
    // Le format de pixel doit etre IDENTIQUE a celui des canvas de rendu, sans
    // quoi wglShareLists echoue : d'ou GetDefaultAttributes() ici aussi. Le
    // canvas d'amorcage precedent utilisait les attributs par defaut de wx
    // (ni MSAA, ni profondeur 24), ce qui aurait interdit tout partage.
    //
    // Ce canvas ne porte que le contexte : jamais affiche, jamais confie a
    // l'AUI, et vivant tant que la fenetre l'est -- le groupe de partage doit
    // survivre a la fermeture de n'importe quel onglet.
    m_pGLRootCanvas = new wxGLCanvas(this, wxID_ANY, MyGLCanvas::GetDefaultAttributes());
    m_pGLRootCanvas->Hide();
    m_pGLRootContext = new wxGLContext(m_pGLRootCanvas);
    wglMakeCurrent(m_pGLRootCanvas->GetHDC(), m_pGLRootContext->GetGLRC());

    if (gladLoaderLoadWGL(m_pGLRootCanvas->GetHDC()) == 0 || gladLoaderLoadGL() == 0)
    {
        // Auparavant : printf() puis `return`, qui abandonnait le constructeur en
        // laissant une fenetre a moitie batie. On journalise et on poursuit : les
        // canvas rechargent glad de leur cote et le defaut reste visible.
        Log(_T("Echec de l'initialisation du contexte OpenGL racine."));
    }
    else
    {
        MyGLCanvas::SetSharedContext(m_pGLRootContext);

        std::string strCardInfo;
        CapabilitiesManager::getInstance()->GetCardInfo(strCardInfo);
        Log(strCardInfo);
    }

    m_mgr.AddPane(CreateNotebook(), wxAuiPaneInfo().Name(wxT("notebook_content")).CenterPane().PaneBorder(false));

    // add the toolbars to the manager

    m_mgr.AddPane(m_pToolBar2, wxAuiPaneInfo().
                  Name(wxT("tb2")).Caption(wxT("Toolbar 2")).
                  ToolbarPane().Top().Row(1).
                  LeftDockable(false).RightDockable(false));

/*
    m_mgr.AddPane(tb3, wxAuiPaneInfo().
                  Name(wxT("tb3")).Caption(wxT("Toolbar 3")).
                  ToolbarPane().Top().Row(1).Position(1).
                  LeftDockable(false).RightDockable(false));

    m_mgr.AddPane(tb4, wxAuiPaneInfo().
                  Name(wxT("tb4")).Caption(wxT("Sample Bookmark Toolbar")).
                  ToolbarPane().Top().Row(2).
                  LeftDockable(false).RightDockable(false));
*/
/*
    m_mgr.AddPane(tb5, wxAuiPaneInfo().
                  Name(wxT("tb5")).Caption(wxT("Sample Vertical Toolbar")).
                  ToolbarPane().Left().
                  GripperTop().
                  TopDockable(false).BottomDockable(false));

    m_mgr.AddPane(new wxButton(this, wxID_ANY, _("Test Button")),
                  wxAuiPaneInfo().Name(wxT("tb6")).
                  ToolbarPane().Top().Row(2).Position(1).
                  LeftDockable(false).RightDockable(false));
*/
    // make some default perspectives

    wxString perspective_all = m_mgr.SavePerspective();

    /*
    int i, count;
    wxAuiPaneInfoArray& all_panes = m_mgr.GetAllPanes();
    for (i = 0, count = all_panes.GetCount(); i < count; ++i)
        if (!all_panes.Item(i).IsToolbar())
            all_panes.Item(i).Hide();
    m_mgr.GetPane(wxT("tb1")).Hide();
    m_mgr.GetPane(wxT("tb6")).Hide();
    m_mgr.GetPane(wxT("test8")).Show().Left().Layer(0).Row(0).Position(0);
    m_mgr.GetPane(wxT("test10")).Show().Bottom().Layer(0).Row(0).Position(0);
    m_mgr.GetPane(wxT("notebook_content")).Show();
    wxString perspective_default = m_mgr.SavePerspective();

    m_perspectives.Add(perspective_default);
    m_perspectives.Add(perspective_all);
        */
    // "commit" all changes made to wxAuiManager
    m_mgr.Update();



    // Le canvas d'amorcage GL qui se trouvait ici a ete remonte avant
    // CreateNotebook() : il devait exister avant le premier MyGLCanvas pour
    // servir de racine au groupe de partage. Voir le commentaire la-bas.
}

MyFrame::~MyFrame()
{
    // Les commandes de la console lisent cette fenetre et ses vues.
    RemoteConsole::Get().Stop();
    m_explorerSync.reset();
    m_thumbnails.reset();
    m_mgr.UnInit();

    // La racine de partage cesse d'etre publiee avant que quoi que ce soit ne
    // soit detruit : un MyGLCanvas cree apres ce point retomberait sur un
    // contexte non partage plutot que sur un pointeur pendant. Le contexte
    // lui-meme n'est PAS supprime ici -- les contextes des canvas encore vivants
    // appartiennent au meme groupe de partage et ne sont detruits qu'ensuite,
    // avec les fenetres filles.
    MyGLCanvas::SetSharedContext(nullptr);

    // Le puits capture `this` et ecrit dans m_pWndLogging : le retirer avant que
    // la fenetre ne parte, sinon un message emis par cgre pendant la destruction
    // des canvas ecrirait dans un controle detruit.
    cgre::SetLogSink(nullptr);
}

wxAuiDockArt* MyFrame::GetDockArt()
{
    return m_mgr.GetArtProvider();
}

void MyFrame::DoUpdate()
{
    m_mgr.Update();
}

void MyFrame::OnEraseBackground(wxEraseEvent& event)
{
    event.Skip();
}

void MyFrame::OnSize(wxSizeEvent& event)
{
    event.Skip();
}

void MyFrame::OnCustomizeToolbar(wxCommandEvent& WXUNUSED(evt))
{
    wxMessageBox(_("Customize Toolbar clicked"));
}

void MyFrame::OnNotebookFlag(wxCommandEvent& event)
{
    int id = event.GetId();

    if (id == ID_NotebookNoCloseButton ||
        id == ID_NotebookCloseButton ||
        id == ID_NotebookCloseButtonAll ||
        id == ID_NotebookCloseButtonActive)
    {
        m_notebook_style &= ~(wxAUI_NB_CLOSE_BUTTON |
                              wxAUI_NB_CLOSE_ON_ACTIVE_TAB |
                              wxAUI_NB_CLOSE_ON_ALL_TABS);

        switch (id)
        {
            case ID_NotebookNoCloseButton: break;
            case ID_NotebookCloseButton: m_notebook_style |= wxAUI_NB_CLOSE_BUTTON; break;
            case ID_NotebookCloseButtonAll: m_notebook_style |= wxAUI_NB_CLOSE_ON_ALL_TABS; break;
            case ID_NotebookCloseButtonActive: m_notebook_style |= wxAUI_NB_CLOSE_ON_ACTIVE_TAB; break;
        }
    }

    if (id == ID_NotebookAllowTabMove)
    {
        m_notebook_style ^= wxAUI_NB_TAB_MOVE;
    }
    if (id == ID_NotebookAllowTabExternalMove)
    {
        m_notebook_style ^= wxAUI_NB_TAB_EXTERNAL_MOVE;
    }
     else if (id == ID_NotebookAllowTabSplit)
    {
        m_notebook_style ^= wxAUI_NB_TAB_SPLIT;
    }
     else if (id == ID_NotebookWindowList)
    {
        m_notebook_style ^= wxAUI_NB_WINDOWLIST_BUTTON;
    }
     else if (id == ID_NotebookScrollButtons)
    {
        m_notebook_style ^= wxAUI_NB_SCROLL_BUTTONS;
    }
     else if (id == ID_NotebookTabFixedWidth)
    {
        m_notebook_style ^= wxAUI_NB_TAB_FIXED_WIDTH;
    }


    size_t i, count;
    wxAuiPaneInfoArray& all_panes = m_mgr.GetAllPanes();
    for (i = 0, count = all_panes.GetCount(); i < count; ++i)
    {
        wxAuiPaneInfo& pane = all_panes.Item(i);
        if (pane.window->IsKindOf(CLASSINFO(wxAuiNotebook)))
        {
            wxAuiNotebook* nb = (wxAuiNotebook*)pane.window;

            if (id == ID_NotebookArtGloss)
            {
                nb->SetArtProvider(new wxAuiDefaultTabArt);
                m_notebook_theme = 0;
            }
             else if (id == ID_NotebookArtSimple)
            {
                nb->SetArtProvider(new wxAuiSimpleTabArt);
                m_notebook_theme = 1;
            }


            nb->SetWindowStyleFlag(m_notebook_style);
            nb->Refresh();
        }
    }


}

//
void MyFrame::OnUpdateUI(wxUpdateUIEvent& event)
{
    unsigned int flags = m_mgr.GetFlags();

    switch (event.GetId())
    {
        case ID_NotebookNoCloseButton:
            event.Check((m_notebook_style & (wxAUI_NB_CLOSE_BUTTON|wxAUI_NB_CLOSE_ON_ALL_TABS|wxAUI_NB_CLOSE_ON_ACTIVE_TAB)) != 0);
            break;
        case ID_NotebookCloseButton:
            event.Check((m_notebook_style & wxAUI_NB_CLOSE_BUTTON) != 0);
            break;
        case ID_NotebookCloseButtonAll:
            event.Check((m_notebook_style & wxAUI_NB_CLOSE_ON_ALL_TABS) != 0);
            break;
        case ID_NotebookCloseButtonActive:
            event.Check((m_notebook_style & wxAUI_NB_CLOSE_ON_ACTIVE_TAB) != 0);
            break;
        case ID_NotebookAllowTabSplit:
            event.Check((m_notebook_style & wxAUI_NB_TAB_SPLIT) != 0);
            break;
        case ID_NotebookAllowTabMove:
            event.Check((m_notebook_style & wxAUI_NB_TAB_MOVE) != 0);
            break;
        case ID_NotebookAllowTabExternalMove:
            event.Check((m_notebook_style & wxAUI_NB_TAB_EXTERNAL_MOVE) != 0);
            break;
        case ID_NotebookScrollButtons:
            event.Check((m_notebook_style & wxAUI_NB_SCROLL_BUTTONS) != 0);
            break;
        case ID_NotebookWindowList:
            event.Check((m_notebook_style & wxAUI_NB_WINDOWLIST_BUTTON) != 0);
            break;
        case ID_NotebookTabFixedWidth:
            event.Check((m_notebook_style & wxAUI_NB_TAB_FIXED_WIDTH) != 0);
            break;
        case ID_NotebookArtGloss:
            event.Check(m_notebook_style == 0);
            break;
        case ID_NotebookArtSimple:
            event.Check(m_notebook_style == 1);
            break;

        case ID_ShowInformation:
            event.Check(m_mgr.GetPane(wxT("Information")).IsShown());
            break;
        case ID_ShowTreatments:
            event.Check(m_mgr.GetPane(wxT("Treatments")).IsShown());
            break;
        case ID_ShowLogging:
            event.Check(m_mgr.GetPane(wxT("Logging Window")).IsShown());
            break;
        case ID_ShowExplorer:
            event.Check(m_mgr.GetPane(wxT("Explorer")).IsShown());
            break;
    }
}

void MyFrame::OnShowWindow(wxCommandEvent& evt)
{
    wxString paneName;
    switch (evt.GetId())
    {
        case ID_ShowInformation: paneName = wxT("Information"); break;
        case ID_ShowTreatments:  paneName = wxT("Treatments"); break;
        case ID_ShowLogging:    paneName = wxT("Logging Window"); break;
        case ID_ShowExplorer:   paneName = wxT("Explorer"); break;
        default: return;
    }

    wxAuiPaneInfo& pane = m_mgr.GetPane(paneName);
    pane.Show(!pane.IsShown());

    if (evt.GetId() == ID_ShowExplorer)
    {
        wxAuiPaneInfo& filesPane = m_mgr.GetPane(wxT("Files"));
        filesPane.Show(pane.IsShown());
    }

    m_mgr.Update();
}

void MyFrame::OnPaneClose(wxAuiManagerEvent& evt)
{
    if (evt.pane->name == wxT("test10"))
    {
        int res = wxMessageBox(wxT("Are you sure you want to close/hide this pane?"),
                               wxT("wxAUI"),
                               wxYES_NO,
                               this);
        if (res != wxYES)
            evt.Veto();
    }
}

void MyFrame::OnRestorePerspective(wxCommandEvent& evt)
{
    m_mgr.LoadPerspective(m_perspectives.Item(evt.GetId() - ID_FirstPerspective));
}

void MyFrame::OnNotebookPageClose(wxAuiNotebookEvent& evt)
{
    wxAuiNotebook* ctrl = (wxAuiNotebook*)evt.GetEventObject();
    wxWindow* page = ctrl->GetPage(evt.GetSelection());
    if (page->IsKindOf(CLASSINFO(wxHtmlWindow)))
    {
        int res = wxMessageBox(wxT("Are you sure you want to close/hide this notebook page?"),
                       wxT("wxAUI"),
                       wxYES_NO,
                       this);
        if (res != wxYES)
            evt.Veto();
        return;
    }

    if (MyGLCanvas* canvas = CanvasOfPage(page))
        ForgetCanvasState(canvas);
}

void MyFrame::ForgetCanvasState(MyGLCanvas* pCanvas)
{
    // Drop the per-canvas state tied to the page being closed so a future
    // canvas allocated at the same address cannot inherit stale associations.
    if (m_pParamPanel)
    {
        auto it = m_paramByCanvas.find(pCanvas);
        if (it != m_paramByCanvas.end())
        {
            // Unbind the panel if it is currently showing this object.
            m_pParamPanel->Bind(nullptr);
            m_paramByCanvas.erase(it);
        }
    }
    m_curvatureByCanvas.erase(pCanvas);
}

void MyFrame::OnAllowNotebookDnD(wxAuiNotebookEvent& evt)
{
    // for the purpose of this test application, explicitly
    // allow all noteboko drag and drop events
    evt.Allow();
}

wxPoint MyFrame::GetStartPosition()
{
    static int x = 0;
    x += 20;
    wxPoint pt = ClientToScreen(wxPoint(0,0));
    return wxPoint(pt.x + x, pt.y + x);
}

void MyFrame::OnDropDownToolbarItem(wxAuiToolBarEvent& evt)
{
    if (evt.IsDropDownClicked())
    {
        wxAuiToolBar* tb = static_cast<wxAuiToolBar*>(evt.GetEventObject());
        
        tb->SetToolSticky(evt.GetId(), true);
        
        // create the popup menu
        wxMenu menuPopup;
        
        wxBitmap bmp = wxArtProvider::GetBitmap(wxART_QUESTION, wxART_OTHER, wxSize(16,16));
        
        wxMenuItem* m1 =  new wxMenuItem(&menuPopup, 101, _("Drop Down Item 1"));
        m1->SetBitmap(bmp);
        menuPopup.Append(m1);
        
        wxMenuItem* m2 =  new wxMenuItem(&menuPopup, 101, _("Drop Down Item 2"));
        m2->SetBitmap(bmp);
        menuPopup.Append(m2);
        
        wxMenuItem* m3 =  new wxMenuItem(&menuPopup, 101, _("Drop Down Item 3"));
        m3->SetBitmap(bmp);
        menuPopup.Append(m3);
        
        wxMenuItem* m4 =  new wxMenuItem(&menuPopup, 101, _("Drop Down Item 4"));
        m4->SetBitmap(bmp);
        menuPopup.Append(m4);
        
        // line up our menu with the button
        wxRect rect = tb->GetToolRect(evt.GetId());
        wxPoint pt = tb->ClientToScreen(rect.GetBottomLeft());
        pt = ScreenToClient(pt);
        

        PopupMenu(&menuPopup, pt);


        // make sure the button is "un-stuck"
        tb->SetToolSticky(evt.GetId(), false);
    }
}

void MyFrame::OnDirCtrlSelectionChanged(wxTreeEvent& WXUNUSED(event))
{
    PopulateFilesList(m_dcDirectory->GetPath());
}

// Noms (avec extension) des fichiers importables de `dir`, dans l'ordre du système
// de fichiers. Le filtre dérive du catalogue central (SupportedFormats.h), partagé
// avec le wildcard du wxFileDialog.
static wxArrayString ImportableFileNames(const wxString& dir)
{
    wxArrayString files, names;
    wxDir::GetAllFiles(dir, &files, wxEmptyString, wxDIR_FILES);
    for (const auto& file : files)
    {
        const wxFileName filename(file);
        if (sinaia::IconForExtension(filename.GetExt()) >= 0)
            names.Add(filename.GetFullName());
    }
    return names;
}

void MyFrame::ApplyFilesViewMode()
{
    m_filesCtrl->ClearAll();
    m_filesCtrl->SetWindowStyleFlag((m_filesCtrl->GetWindowStyleFlag() & ~(wxLC_MASK_TYPE | wxLC_AUTOARRANGE))
                                    | (m_filesThumbnails ? wxLC_ICON | wxLC_AUTOARRANGE : wxLC_LIST));
    ResetFilesImages();
#ifdef __WXMSW__
    if (m_filesThumbnails)
        ListView_SetIconSpacing(static_cast<HWND>(m_filesCtrl->GetHandle()),
                                FromDIP(kFileThumbnailDip + 16), FromDIP(kFileThumbnailDip + 44));
#endif
}

void MyFrame::ResetFilesImages()
{
    m_fileThumbnails.clear();
    // Dans l'ordre de sinaia::FormatIcon.
    const wxImage icons[] = { wxBitmap(wxIcon(format_obj)).ConvertToImage(),
                              wxBitmap(wxIcon(format_stl)).ConvertToImage(),
                              wxBitmap(wxIcon(format_3ds)).ConvertToImage() };
    if (!m_filesThumbnails)
    {
        wxImageList* list = new wxImageList(16, 16, false, 3);
        for (const wxImage& icon : icons)
            list->Add(wxBitmap(icon.Scale(16, 16, wxIMAGE_QUALITY_HIGH)));
        m_filesCtrl->AssignImageList(list, wxIMAGE_LIST_SMALL);
        return;
    }
    const int side = FromDIP(kFileThumbnailDip);
    wxImageList* normal = new wxImageList(side, side, false, 32);
    for (const wxImage& icon : icons)
    {
        wxBitmap bitmap(side, side, 24);
        wxMemoryDC dc(bitmap);
        dc.SetBackground(wxBrush(m_filesCtrl->GetBackgroundColour()));
        dc.Clear();
        dc.DrawBitmap(wxBitmap(icon), (side - icon.GetWidth()) / 2, (side - icon.GetHeight()) / 2, true);
        dc.SelectObject(wxNullBitmap);
        normal->Add(bitmap);
    }
    m_filesCtrl->AssignImageList(normal, wxIMAGE_LIST_NORMAL);
}

int MyFrame::FileImage(const wxString& name) const
{
    const auto it = m_fileThumbnails.find(name);
    return it != m_fileThumbnails.end() ? it->second : sinaia::IconForExtension(wxFileName(name).GetExt());
}

// Fill the "Files" list from the importable files of `dir`. Shared by the
// Explorer selection handler and the favorite-directory navigation.
void MyFrame::PopulateFilesList(const wxString& dir)
{
    m_filesCtrl->ClearAll();
    ResetFilesImages();
    m_thumbnails->ForgetDelivered();
    const wxArrayString names = ImportableFileNames(dir);
    for (size_t i = 0; i < names.GetCount(); ++i)
        m_filesCtrl->InsertItem((long)i, names[i], FileImage(names[i]));
    RequestThumbnails(dir, names);
}

void MyFrame::RefreshFilesList(const wxString& dir)
{
    // Dossier supprimé ou lecteur débranché : liste vide, sans l'erreur que
    // wxDir afficherait.
    wxArrayString names;
    if (wxDirExists(dir))
        names = ImportableFileNames(dir);

    wxArrayString shown;
    for (long i = 0; i < m_filesCtrl->GetItemCount(); ++i)
        shown.Add(m_filesCtrl->GetItemText(i));

    bool same = names.GetCount() == shown.GetCount();
    for (size_t i = 0; same && i < names.GetCount(); ++i)
        same = names[i] == shown[i];

    if (!same)
    {
        // La vue en icônes place un élément inséré à la fin, quel que soit son
        // index : la liste est donc refaite, puis sélection et défilement rétablis.
        std::set<wxString> selected;
        wxString focused;
        for (long i = 0; i < (long)shown.GetCount(); ++i)
        {
            const int state = m_filesCtrl->GetItemState(i, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
            if (state & wxLIST_STATE_SELECTED)
                selected.insert(shown[i]);
            if (state & wxLIST_STATE_FOCUSED)
                focused = shown[i];
        }
        const int orientation = m_filesThumbnails ? wxVERTICAL : wxHORIZONTAL;
        const int scroll = m_filesCtrl->GetScrollPos(orientation);

        wxWindowUpdateLocker lock(m_filesCtrl);
        m_filesCtrl->DeleteAllItems();
        for (long i = 0; i < (long)names.GetCount(); ++i)
        {
            m_filesCtrl->InsertItem(i, names[i], FileImage(names[i]));
            const long state = (selected.count(names[i]) ? wxLIST_STATE_SELECTED : 0)
                             | (names[i] == focused ? wxLIST_STATE_FOCUSED : 0);
            if (state)
                m_filesCtrl->SetItemState(i, state, state);
        }
        // En pixels dans la vue en icônes, en colonnes dans la vue en liste.
        if (scroll > 0)
            m_filesCtrl->ScrollList(m_filesThumbnails ? 0 : scroll, m_filesThumbnails ? scroll : 0);
    }

    // Même sans changement de nom : un fichier a pu être réécrit.
    RequestThumbnails(dir, names);
}

void MyFrame::RequestThumbnails(const wxString& dir, const wxArrayString& names)
{
    std::vector<std::string> paths;
    if (m_filesThumbnails)
        for (const auto& name : names)
            paths.push_back(wxFileName(dir, name).GetFullPath().utf8_string());
    m_thumbnails->SetFiles(paths);
    m_filesDir = dir;
    m_filesView = wxRect();
}

void MyFrame::PrioritizeVisibleThumbnails()
{
    if (!m_filesThumbnails || !m_thumbnails)
        return;
    const wxRect client = m_filesCtrl->GetClientRect();
    const long count = m_filesCtrl->GetItemCount();
    const wxRect view(m_filesCtrl->GetScrollPos(wxVERTICAL), (int)count, client.width, client.height);
    if (view == m_filesView)
        return;
    m_filesView = view;

    std::set<std::string> visible;
    for (long i = 0; i < count; ++i)
    {
        wxRect rect;
        if (m_filesCtrl->GetItemRect(i, rect) && rect.Intersects(client))
            visible.insert(wxFileName(m_filesDir, m_filesCtrl->GetItemText(i)).GetFullPath().utf8_string());
    }
    m_thumbnails->SetVisible(std::move(visible));
}

void MyFrame::OnThumbnailReady(const wxString& path, const std::vector<unsigned char>* pixels)
{
    const wxString name = wxFileName(path).GetFullName();
    if (!pixels)
    {
        Log(wxString::Format(_("No thumbnail could be generated for %s"), path));
        return;
    }
    if (!m_filesThumbnails)
        return;

    // Composée sur le fond de la liste : l'image-list reste opaque.
    const wxColour back = m_filesCtrl->GetBackgroundColour();
    const int background[3] = { back.Red(), back.Green(), back.Blue() };
    const int side = sinaia::kThumbnailSize;
    wxImage image(side, side, false);
    unsigned char* out = image.GetData();
    for (size_t i = 0; i < size_t(side) * side; ++i)
    {
        const unsigned char* p = pixels->data() + 4 * i;
        for (int c = 0; c < 3; ++c)
            out[3 * i + c] = static_cast<unsigned char>((p[c] * p[3] + background[c] * (255 - p[3]) + 127) / 255);
    }
    const int shown = FromDIP(kFileThumbnailDip);
    const wxBitmap bitmap(image.Scale(shown, shown, wxIMAGE_QUALITY_HIGH), 24);

    wxImageList* images = m_filesCtrl->GetImageList(wxIMAGE_LIST_NORMAL);
    const auto it = m_fileThumbnails.find(name);
    if (it != m_fileThumbnails.end())
        images->Replace(it->second, bitmap);
    else
        m_fileThumbnails[name] = images->Add(bitmap);

    const long item = m_filesCtrl->FindItem(-1, name);
    if (item >= 0)
    {
        m_filesCtrl->SetItemImage(item, m_fileThumbnails[name]);
        m_filesCtrl->RefreshItem(item);
    }
}

void MyFrame::OnFilesThumbnails(wxCommandEvent& WXUNUSED(evt))
{
    m_filesThumbnails = !m_filesThumbnails;
    wxConfigBase* c = wxConfig::Get();
    c->Write(wxT("/Files/Thumbnails"), m_filesThumbnails);
    c->Flush();
    ApplyFilesViewMode();
    const wxString dir = m_dcDirectory->GetPath();
    if (wxDirExists(dir))
        PopulateFilesList(dir);
}

void MyFrame::OnUpdateUIFilesThumbnails(wxUpdateUIEvent& evt)
{
    evt.Check(m_filesThumbnails);
}

// Seule voie pour les fichiers exclus de la génération automatique (STEP, IGES,
// SCAD, très gros fichiers).
void MyFrame::OnFilesCtxThumbnail(wxCommandEvent& WXUNUSED(evt))
{
    const wxArrayString paths = SelectedFilePaths();
    for (const auto& selected : paths)
    {
        const wxString path = wxFileName(selected).GetFullPath();
        wxString openScad;
        if (sinaia::IsScadFile(path))
        {
            if (!sinaia::IsScadImportAvailable())
            {
                wxMessageBox(sinaia::ScadUnavailableMessage(), _("Thumbnail"), wxOK | wxICON_INFORMATION, this);
                continue;
            }
            openScad = sinaia::LoadOpenScadDirectory();
        }
        Log(wxString::Format(_("Generating the thumbnail of %s"), path));
        m_thumbnails->Generate(path.utf8_string(), openScad.utf8_string());
    }
}

void MyFrame::OnFilesRefresh(wxCommandEvent& WXUNUSED(evt))
{
    m_thumbnails->ForgetFailures();
    m_explorerSync->RefreshAll();
}

// ---------------------------------------------------------------------------
// Favorite directories (File > Favorite Directories)
// ---------------------------------------------------------------------------

// Fill a menu from m_favorites: one entry per favorite (bounded by the reserved
// id range), then "Add current folder..." and "Manage...". Built fresh each time
// the toolbar dropdown is opened.
void MyFrame::BuildFavoritesMenu(wxMenu& menu)
{
    const size_t maxItems = ID_FILE_FAV_LAST - ID_FILE_FAV_BASE + 1;
    for (size_t i = 0; i < m_favorites.GetCount() && i < maxItems; ++i)
        menu.Append((int)(ID_FILE_FAV_BASE + i), m_favorites[i]);

    if (!m_favorites.IsEmpty())
        menu.AppendSeparator();
    menu.Append(ID_FILE_FAV_ADD_CURRENT, _T("Add current folder..."));
    menu.Append(ID_FILE_FAV_MANAGE,      _T("Manage..."));
}

// Pop the favorites menu just under the toolbar dropdown button.
void MyFrame::ShowFavoritesPopup()
{
    wxMenu menu;
    BuildFavoritesMenu(menu);
    if (m_pToolBar2)
    {
        m_pToolBar2->SetToolSticky(ID_FILE_FAV_TOOLBAR, true);
        const wxRect rect = m_pToolBar2->GetToolRect(ID_FILE_FAV_TOOLBAR);
        wxPoint pt = m_pToolBar2->ClientToScreen(rect.GetBottomLeft());
        pt = ScreenToClient(pt);
        PopupMenu(&menu, pt);
        m_pToolBar2->SetToolSticky(ID_FILE_FAV_TOOLBAR, false);
    }
    else
    {
        PopupMenu(&menu);
    }
}

void MyFrame::OnFavoritesDropdown(wxAuiToolBarEvent& evt)
{
    if (evt.IsDropDownClicked())
        ShowFavoritesPopup();   // arrow clicked
    else
        evt.Skip();             // body click -> handled by OnFavoritesToolbar
}

void MyFrame::OnFavoritesToolbar(wxCommandEvent& WXUNUSED(evt))
{
    ShowFavoritesPopup();       // button body clicked
}

// Reveal the Explorer pane and jump it (and the Files list) to `dir`.
void MyFrame::NavigateExplorerTo(const wxString& dir)
{
    wxAuiPaneInfo& p = m_mgr.GetPane(wxT("Explorer"));
    if (p.IsOk() && !p.IsShown()) { p.Show(); m_mgr.Update(); }
    m_dcDirectory->SetPath(dir);   // selects + reveals the node (wxGenericDirCtrl)
    PopulateFilesList(dir);
}

void MyFrame::OnFavoriteChosen(wxCommandEvent& evt)
{
    const size_t i = (size_t)(evt.GetId() - ID_FILE_FAV_BASE);
    if (i >= m_favorites.GetCount()) return;
    const wxString dir = m_favorites[i];
    if (!wxDirExists(dir))
    {
        wxMessageBox(wxString::Format(_("The favorite folder no longer exists:\n%s"), dir),
                     _("Favorite Directories"), wxOK | wxICON_WARNING, this);
        return;
    }
    NavigateExplorerTo(dir);
}

void MyFrame::OnAddCurrentFavorite(wxCommandEvent& WXUNUSED(evt))
{
    // Use the directory currently selected in the Explorer widget.
    wxString dir = m_dcDirectory ? m_dcDirectory->GetPath() : wxString();

    // Fallback if nothing usable is selected in the Explorer: ask.
    if (dir.empty() || !wxDirExists(dir))
    {
        wxDirDialog dlg(this, _("Choose a folder to add to favorites"));
        if (dlg.ShowModal() != wxID_OK) return;
        dir = dlg.GetPath();
    }

    if (m_favorites.Index(dir) == wxNOT_FOUND)   // no duplicates
    {
        m_favorites.Add(dir);
        SaveFavorites();
    }
}

void MyFrame::OnManageFavorites(wxCommandEvent& WXUNUSED(evt))
{
    wxDialog dlg(this, wxID_ANY, _("Manage Favorite Directories"),
                 wxDefaultPosition, wxSize(460, 320), wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER);

    wxBoxSizer* top = new wxBoxSizer(wxVERTICAL);
    wxBoxSizer* row = new wxBoxSizer(wxHORIZONTAL);

    wxListBox* list = new wxListBox(&dlg, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                    m_favorites, wxLB_SINGLE);
    row->Add(list, 1, wxEXPAND | wxALL, 6);

    wxBoxSizer* btns  = new wxBoxSizer(wxVERTICAL);
    wxButton* bAdd    = new wxButton(&dlg, wxID_ANY, _("Add..."));
    wxButton* bRemove = new wxButton(&dlg, wxID_ANY, _("Remove"));
    wxButton* bUp     = new wxButton(&dlg, wxID_ANY, _("Up"));
    wxButton* bDown   = new wxButton(&dlg, wxID_ANY, _("Down"));
    btns->Add(bAdd,    0, wxEXPAND | wxBOTTOM, 4);
    btns->Add(bRemove, 0, wxEXPAND | wxBOTTOM, 4);
    btns->Add(bUp,     0, wxEXPAND | wxBOTTOM, 4);
    btns->Add(bDown,   0, wxEXPAND | wxBOTTOM, 4);
    row->Add(btns, 0, wxALL, 6);

    top->Add(row, 1, wxEXPAND);
    top->Add(dlg.CreateButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxALL, 6);
    dlg.SetSizer(top);

    bAdd->Bind(wxEVT_BUTTON, [&](wxCommandEvent&){
        wxDirDialog dd(&dlg, _("Choose a folder"));
        if (dd.ShowModal() == wxID_OK && list->FindString(dd.GetPath()) == wxNOT_FOUND)
            list->Append(dd.GetPath());
    });
    bRemove->Bind(wxEVT_BUTTON, [&](wxCommandEvent&){
        const int s = list->GetSelection();
        if (s != wxNOT_FOUND) list->Delete(s);
    });
    bUp->Bind(wxEVT_BUTTON, [&](wxCommandEvent&){
        const int s = list->GetSelection();
        if (s > 0) { const wxString v = list->GetString(s); list->Delete(s); list->Insert(v, s - 1); list->SetSelection(s - 1); }
    });
    bDown->Bind(wxEVT_BUTTON, [&](wxCommandEvent&){
        const int s = list->GetSelection();
        if (s != wxNOT_FOUND && s < (int)list->GetCount() - 1) { const wxString v = list->GetString(s); list->Delete(s); list->Insert(v, s + 1); list->SetSelection(s + 1); }
    });

    if (dlg.ShowModal() == wxID_OK)
    {
        m_favorites.Clear();
        for (unsigned i = 0; i < list->GetCount(); ++i)
            m_favorites.Add(list->GetString(i));
        SaveFavorites();
    }
}

// --- wxConfig persistence (first persistent store in the app) ---------------

void MyFrame::LoadFavorites()
{
    wxConfigBase* c = wxConfig::Get();
    m_favorites.Clear();
    long n = 0;
    c->Read(wxT("/Favorites/Count"), &n, 0);
    for (long i = 0; i < n; ++i)
    {
        wxString d;
        if (c->Read(wxString::Format(wxT("/Favorites/Dir%d"), (int)i), &d) && !d.empty())
            m_favorites.Add(d);
    }
}

void MyFrame::SaveFavorites()
{
    wxConfigBase* c = wxConfig::Get();
    c->DeleteGroup(wxT("/Favorites"));
    c->Write(wxT("/Favorites/Count"), (long)m_favorites.GetCount());
    for (size_t i = 0; i < m_favorites.GetCount(); ++i)
        c->Write(wxString::Format(wxT("/Favorites/Dir%d"), (int)i), m_favorites[i]);
    c->Flush();
}

wxString MyFrame::LoadLastDir()
{
    wxString d;
    wxConfig::Get()->Read(wxT("/General/LastDir"), &d, wxEmptyString);
    return d;
}

void MyFrame::SaveLastDir(const wxString& dir)
{
    if (dir.empty()) return;
    wxConfigBase* c = wxConfig::Get();
    c->Write(wxT("/General/LastDir"), dir);
    c->Flush();
}

void MyFrame::LoadRotationMode()
{
    wxString name;
    Ctrackball::RotationMode mode = Ctrackball::RotationMode::Trackball;
    if (wxConfig::Get()->Read(wxT("/View/RotationMode"), &name))
        Ctrackball::ParseRotationMode(name.utf8_string().c_str(), mode);
    m_rotationMode = mode;
}

void MyFrame::SaveRotationMode()
{
    wxConfigBase* c = wxConfig::Get();
    c->Write(wxT("/View/RotationMode"), wxString::FromUTF8(Ctrackball::RotationModeName(m_rotationMode)));
    c->Flush();
}

// Options > 3D Panel > Trackballs. Le mode vaut pour tous les onglets ouverts
// et pour ceux qui s'ouvriront ; passer en platine redresse l'horizon de
// chaque vue (MyGLCanvas::SetRotationMode), comme `camera mode turntable`.
void MyFrame::OnRotationModeMenu(wxCommandEvent& evt)
{
    m_rotationMode = (evt.GetId() == ID_VIEW_ROTATION_TURNTABLE)
                         ? Ctrackball::RotationMode::Turntable
                         : Ctrackball::RotationMode::Trackball;
    if (m_pCtrl)
    {
        for (size_t i = 0, n = m_pCtrl->GetPageCount(); i < n; ++i)
            if (MyGLCanvas* pCanvas = CanvasOfPage(m_pCtrl->GetPage(i)))
                pCanvas->SetRotationMode(m_rotationMode);
    }
    SaveRotationMode();
}

// L'element coche suit le mode REEL de la vue active, que `camera mode` a pu
// changer seul ; sans vue, le mode du menu.
void MyFrame::OnUpdateUIRotationMode(wxUpdateUIEvent& evt)
{
    const MyGLCanvas* canvas = GetActiveCanvas();
    const Ctrackball::RotationMode mode = canvas ? canvas->GetRotationMode() : m_rotationMode;
    const int checkedId = (mode == Ctrackball::RotationMode::Turntable) ? ID_VIEW_ROTATION_TURNTABLE
                                                                        : ID_VIEW_ROTATION_TRACKBALL;
    evt.Check(evt.GetId() == checkedId);
}

void MyFrame::OnFilesCtrlListItemActivated(wxListEvent& WXUNUSED(event))
{
    // Chemins relevés AVANT d'ouvrir : un chargement long traite des événements, et
    // la liste peut alors être mise à jour, donc ses index décalés.
    const wxArrayString paths = SelectedFilePaths();
    for (const auto& path : paths)
    {
        Log(path);
        OpenDocument(path);
    }
}

void MyFrame::OnFilesCtrlBeginDrag(wxListEvent& event)
{
    // Chemin complet = dossier de l'Explorer + nom du fichier (même reconstruction
    // que le double-clic). On glisse au format INTERNE SinaiaModelPathFormat (et NON
    // wxFileDataObject) : ce format transporte TOUTE la sélection, un chemin par
    // ligne, et seul le canvas de sinaia sait le lire.
    auto pathOf = [this](long item) {
        wxListItem info;
        info.SetId(item);
        info.SetMask(wxLIST_MASK_TEXT);
        if (!m_filesCtrl->GetItem(info))
            return wxString();
        return m_dcDirectory->GetPath() + wxT("\\") + info.m_text;
    };

    wxString payload;
    long item = -1;
    for (;;)
    {
        item = m_filesCtrl->GetNextItem(item, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        if (item == -1)
            break;
        const wxString path = pathOf(item);
        if (path.empty())
            continue;
        if (!payload.empty())
            payload += wxT('\n');
        payload += path;
    }

    // Repli sur l'élément qui a déclenché le glisser : un glisser peut démarrer sur
    // un élément que le contrôle n'a pas encore porté dans la sélection.
    if (payload.empty() && event.GetIndex() >= 0)
        payload = pathOf(event.GetIndex());
    if (payload.empty())
        return;

    const wxScopedCharBuffer utf8 = payload.ToUTF8();
    wxCustomDataObject data(SinaiaModelPathFormat());
    data.SetData(utf8.length(), utf8.data());
    wxDropSource source(data, m_filesCtrl);
    const ExplorerSync::Pause pause(m_explorerSync.get());
    source.DoDragDrop(wxDrag_CopyOnly);
}

wxString MyFrame::FilePathAt(long item) const
{
    wxListItem info;
    info.SetId(item);
    info.SetMask(wxLIST_MASK_TEXT);
    if (item < 0 || !m_filesCtrl->GetItem(info))
        return wxString();
    return m_dcDirectory->GetPath() + wxT("\\") + info.m_text;
}

wxArrayString MyFrame::SelectedFilePaths() const
{
    wxArrayString paths;
    long item = -1;
    for (;;)
    {
        item = m_filesCtrl->GetNextItem(item, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        if (item == -1)
            break;
        const wxString path = FilePathAt(item);
        if (!path.empty())
            paths.Add(path);
    }
    return paths;
}

void MyFrame::OnFilesCtrlRightClick(wxListEvent& event)
{
    m_filesCtxItem = event.GetIndex();
    if (m_filesCtxItem < 0)
        return;

    // Comme l'Explorateur Windows : un clic droit hors de la sélection la remplace
    // par l'élément cliqué ; dans la sélection, il la conserve (actions groupées).
    if (!(m_filesCtrl->GetItemState(m_filesCtxItem, wxLIST_STATE_SELECTED) & wxLIST_STATE_SELECTED))
    {
        long item = -1;
        while ((item = m_filesCtrl->GetNextItem(item, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED)) != -1)
            m_filesCtrl->SetItemState(item, 0, wxLIST_STATE_SELECTED);
        m_filesCtrl->SetItemState(m_filesCtxItem, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED,
                                  wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
    }

    wxMenu menu;
    menu.Append(ID_FILES_CTX_OPEN, _T("&Open"), _T("Open each file in a new tab"));
    menu.Append(ID_FILES_CTX_ADD, _T("&Add to current view"), _T("Add the files to the current view"));
    menu.AppendSeparator();
    menu.AppendCheckItem(ID_FILES_THUMBNAILS, _T("&Thumbnails"));
    if (m_filesThumbnails)
        menu.Append(ID_FILES_CTX_THUMBNAIL, _T("&Generate thumbnail"),
                    _T("Also for the formats and large files that are not processed automatically"));
    menu.AppendSeparator();
    menu.Append(ID_FILES_CTX_PROPERTIES, _T("&Properties..."));
    // Même règle que File > Add : sans onglet courant, rien où ajouter.
    menu.Enable(ID_FILES_CTX_ADD, GetActiveCanvas() != nullptr);

    // m_filesCtxItem est un index : la liste ne doit pas changer sous le menu.
    const ExplorerSync::Pause pause(m_explorerSync.get());
    PopupMenu(&menu);   // position par défaut = sous la souris
}

void MyFrame::OnFilesCtxOpen(wxCommandEvent& WXUNUSED(event))
{
    const wxArrayString paths = SelectedFilePaths();
    for (size_t i = 0; i < paths.GetCount(); ++i)
        OpenDocument(paths[i]);
}

void MyFrame::OnFilesCtxAdd(wxCommandEvent& WXUNUSED(event))
{
    AddFilesToCurrentView(SelectedFilePaths());
}

void MyFrame::OnFilesCtxProperties(wxCommandEvent& WXUNUSED(event))
{
    const wxString path = FilePathAt(m_filesCtxItem);
    if (path.empty())
        return;

    const wxFileName fn(path);
    wxString format = sinaia::LabelForExtension(fn.GetExt());
    if (format.empty())
        format = fn.GetExt().Upper();

    const wxULongLong bytes = fn.GetSize();
    wxString size = wxT("?");
    if (bytes != wxInvalidSize)
        size = wxString::Format(wxT("%s (%s bytes)"),
                                wxFileName::GetHumanReadableSize(bytes),
                                bytes.ToString());

    const wxDateTime modified = fn.GetModificationTime();
    const wxString date = modified.IsValid() ? modified.Format(wxT("%Y-%m-%d %H:%M:%S")) : wxString(wxT("?"));

    const wxString text = wxString::Format(
        wxT("Name:\t\t%s\nFolder:\t\t%s\nFormat:\t\t%s\nSize:\t\t%s\nModified:\t%s"),
        fn.GetFullName(), fn.GetPath(), format, size, date);
    wxMessageBox(text, wxT("Properties - ") + fn.GetFullName(), wxOK | wxICON_INFORMATION, this);
}

void MyFrame::OnNotebookPageChanged(wxAuiNotebookEvent& event)
{
    MyGLCanvas* pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
    if (pGLCanvas)
    {
        pGLCanvas->ResetProjectionMode();
        //pGLCanvas->DrawGL();

        // Apply the current 3D-view line/point size to this tab (covers tabs
        // freshly created, which fire PAGE_CHANGED via AddPage).
        pGLCanvas->SetLineWidth(m_lineWidth);
        pGLCanvas->SetPointSize(m_pointSize);
        pGLCanvas->SetLineColor (m_lineColor.Red()   / 255.0f,
                                 m_lineColor.Green() / 255.0f,
                                 m_lineColor.Blue()  / 255.0f);
        pGLCanvas->SetPointColor(m_pointColor.Red()   / 255.0f,
                                 m_pointColor.Green() / 255.0f,
                                 m_pointColor.Blue()  / 255.0f);
        pGLCanvas->SetCreaseAngle(m_creaseAngleDeg);

        // Curseur d'elevation du plan de coupe : etendue de la scene de CET
        // onglet, et etat du plan, propre a chaque vue.
        if (ViewPage* view = dynamic_cast<ViewPage*>(pGLCanvas->GetParent()))
            view->SyncClipSlider();

        // Synchronize toolbar button states
        wxAuiToolBarItem* p;

        p = m_pToolBar2->FindTool(ID_3D_FRAME);
        if (p) p->SetSticky(pGLCanvas->GetRepere());

        p = m_pToolBar2->FindTool(ID_3D_GRID);
        if (p) p->SetSticky(pGLCanvas->GetGrid());

        p = m_pToolBar2->FindTool(ID_3D_CUTTING_MAT);
        if (p) p->SetSticky(pGLCanvas->GetCuttingMat());
        if (wxMenuBar* mb = GetMenuBar())
            if (wxMenuItem* mi = mb->FindItem(ID_3D_CUTTING_MAT))
                mi->Check(pGLCanvas->GetCuttingMat());

        p = m_pToolBar2->FindTool(ID_3D_FILL);
        if (p) p->SetSticky(pGLCanvas->GetFill());

        p = m_pToolBar2->FindTool(ID_3D_WIREFRAME);
        if (p) p->SetSticky(pGLCanvas->GetWireframe());

        p = m_pToolBar2->FindTool(ID_3D_POINT);
        if (p) p->SetSticky(pGLCanvas->GetPoint());

        p = m_pToolBar2->FindTool(ID_3D_LIGHTING);
        if (p) p->SetSticky(pGLCanvas->GetLighting());

        p = m_pToolBar2->FindTool(ID_3D_SMOOTH);
        if (p) p->SetSticky(pGLCanvas->GetSmooth());

        p = m_pToolBar2->FindTool(ID_3D_FLAT);
        if (p) p->SetSticky(!pGLCanvas->GetSmooth());

        p = m_pToolBar2->FindTool(ID_3D_CLIPPING);
        if (p) p->SetSticky(pGLCanvas->GetClippingPlane());

        // Le mode d'ombrage appartient a la VUE : le selecteur doit annoncer
        // celui de l'onglet qui prend la main, sinon il affiche encore le mode
        // du precedent et le prochain clic part d'une valeur fausse.
        SyncShadingChoice(pGLCanvas);

        m_pToolBar2->Refresh();

        // Re-bind the Parameters panel to the parameterized object
        // associated with the newly active tab, if any.
        if (m_pParamPanel)
        {
            auto it = m_paramByCanvas.find(pGLCanvas);
            m_pParamPanel->Bind(it != m_paramByCanvas.end() ? it->second.get() : nullptr);
        }

        // Reflect this tab's stored curvature selection in the panel (or the
        // defaults if curvature was never configured for this tab).
        if (m_pCurvaturePanel)
        {
            auto it = m_curvatureByCanvas.find(pGLCanvas);
            if (it != m_curvatureByCanvas.end())
            {
                m_pCurvaturePanel->SetSelection(it->second.method, it->second.type);
                m_pCurvaturePanel->SetEnabled(it->second.enabled);
            }
            else
            {
                m_pCurvaturePanel->SetSelection(TENSOR_TAUBIN, CurvatureType::Mean);
                m_pCurvaturePanel->SetEnabled(false);
            }
        }
    }
    UpdatePropertiesGrid();
    UpdateContextualPanes();
}

void MyFrame::OnTabAlignment(wxCommandEvent &evt)
{
   size_t i, count;
    wxAuiPaneInfoArray& all_panes = m_mgr.GetAllPanes();
    for (i = 0, count = all_panes.GetCount(); i < count; ++i)
    {
        wxAuiPaneInfo& pane = all_panes.Item(i);
        if (pane.window->IsKindOf(CLASSINFO(wxAuiNotebook)))
        {
            wxAuiNotebook* nb = (wxAuiNotebook*)pane.window;

            if (evt.GetId() == ID_NotebookAlignTop)
                nb->SetWindowStyleFlag(nb->GetWindowStyleFlag()^wxAUI_NB_BOTTOM|wxAUI_NB_TOP);
           else if (evt.GetId() == ID_NotebookAlignBottom)
               nb->SetWindowStyleFlag(nb->GetWindowStyleFlag()^wxAUI_NB_TOP|wxAUI_NB_BOTTOM);
            nb->Refresh();
        }
    }
}

//
//
//
void MyFrame::OnOpen(wxCommandEvent& WXUNUSED(event))
{
    // Dérivé du catalogue central (SupportedFormats.h), partagé avec le panneau "Files".
    const wxString wildcard = sinaia::BuildOpenWildcard(sinaia::IsScadImportAvailable());

    // Start in the last directory a model was opened from (remembered across runs).
    wxFileDialog fd(this, wxT("Open 3D Model"), LoadLastDir(), wxEmptyString, wildcard, wxFD_OPEN | wxFD_FILE_MUST_EXIST);

    if(fd.ShowModal() == wxID_OK)
    {
	    wxString strFilename = fd.GetPath();
        OpenDocument(strFilename);
    }
}

// File > Add... : l'ajout à la vue courante est un geste ordinaire, pas un
// accident du glisser-déposer. Sélection multiple, et un seul recadrage pour le
// lot entier (MyGLCanvas::AppendModels).
void MyFrame::OnAddToView(wxCommandEvent& WXUNUSED(event))
{
    // Garde-fou : l'entrée est grisée sans onglet courant (OnUpdateUIAddToView),
    // mais un accélérateur peut atteindre le gestionnaire avant la mise à jour.
    if (!GetActiveCanvas())
        return;

    // Mêmes formats que File > Open : le catalogue central en est la seule source.
    const wxString wildcard = sinaia::BuildOpenWildcard(sinaia::IsScadImportAvailable());

    wxFileDialog fd(this, wxT("Add 3D Models to Current View"), LoadLastDir(), wxEmptyString,
                    wildcard, wxFD_OPEN | wxFD_FILE_MUST_EXIST | wxFD_MULTIPLE);

    if (fd.ShowModal() != wxID_OK)
        return;

    wxArrayString selected;
    fd.GetPaths(selected);
    AddFilesToCurrentView(selected);
}

void MyFrame::OnUpdateUIAddToView(wxUpdateUIEvent& event)
{
    // Ajouter suppose une vue où ajouter : sans onglet courant, l'entrée est grisée
    // plutôt que de se comporter comme un second Open.
    event.Enable(GetActiveCanvas() != nullptr);
}

bool MyFrame::AddFilesToCurrentView(const wxArrayString& paths)
{
    MyGLCanvas* canvas = GetActiveCanvas();
    if (!canvas || paths.IsEmpty())
        return false;

    wxBusyCursor busyCursor;

    *m_pWndLogging << wxString::Format(_T("Ajout de %zu fichier(s) a la vue courante\n"),
                                       paths.GetCount());
    canvas->AppendModels(paths);   // journalise chaque succès et chaque échec, par fichier

    // Un .scad refusé faute de répertoire OpenSCAD valide : la marche à suivre
    // s'affiche une fois pour le lot, les autres fichiers sont ajoutés.
    bool scadRefused = false;
    for (size_t i = 0; i < paths.GetCount() && !scadRefused; ++i)
        scadRefused = sinaia::IsScadFile(paths[i]);
    if (scadRefused && !sinaia::IsScadImportAvailable())
        wxMessageBox(sinaia::ScadUnavailableMessage(), _("Add - OpenSCAD"), wxOK | wxICON_WARNING, this);

    SaveLastDir(wxFileName(paths.Last()).GetPath());
    OnSceneChanged();
    return true;
}

void MyFrame::DropModelFiles(const wxArrayString& paths)
{
    // RÈGLE UNIQUE du dépôt, identique pour les deux sources (panneau "Files" et
    // explorateur de l'OS) et pour les deux zones de dépôt (canvas et fenêtre) :
    // sans modificateur, un onglet par fichier ; Shift enfoncé, ajout à la vue
    // courante. Sans onglet courant, Shift n'a rien à quoi ajouter et le dépôt
    // retombe sur l'ouverture.
    //
    // Le modificateur est lu par wxGetKeyState et NON par le wxDragResult proposé
    // à la cible : ce dernier code une intention copier/déplacer que chaque
    // plateforme dérive à sa façon des modificateurs, il n'observe pas Shift.
    const bool addToCurrentView = wxGetKeyState(WXK_SHIFT);

    if (addToCurrentView && AddFilesToCurrentView(paths))
        return;

    for (size_t i = 0; i < paths.GetCount(); ++i)
        OpenDocument(paths[i]);
}

sinaia::ModelLoadResult MyFrame::OpenDocument(const wxString& strFilename, bool interactive)
{
    // Un .scad a son propre dialogue de progression, annulable : le wxBusyInfo,
    // fenetre toujours au premier plan centree comme lui, pourrait le couvrir.
    const bool scad = sinaia::IsScadFile(strFilename);
    wxBusyCursor busyCursor;
    wxWindowDisabler disabler;
    std::unique_ptr<wxBusyInfo> busyInfo;
    if (!scad)
        busyInfo = std::make_unique<wxBusyInfo>(_("Loading file, wait please..."));


    *m_pWndLogging << _T("Opening ") << strFilename << _T("\n");

    // Remember the folder so the next File > Open (and the Explorer at startup)
    // starts here.
    SaveLastDir(wxFileName(strFilename).GetPath());

    MyGLCanvas* pGLCanvas = new MyGLCanvas(new ViewPage(m_pCtrl), m_pWndLogging, (int*)MyGLCanvas::GetDefaultAttributes());
    const sinaia::ModelLoadResult loaded = pGLCanvas->LoadModel(strFilename, m_importSettings);
    // Un .scad qui n'a rien produit n'ouvre pas d'onglet vide ; le journal dit
    // pourquoi. Les autres formats gardent leur comportement.
    if (scad && !loaded.ok)
    {
        pGLCanvas->GetParent()->Destroy();   // la ViewPage, et le canvas avec elle
        // Differe : la boite s'ouvre apres la levee du wxWindowDisabler de
        // cette fonction. Une annulation n'est pas une erreur.
        if (interactive && !loaded.cancelled)
        {
            const wxString title = wxT("Open - ") + wxFileName(strFilename).GetFullName();
            const wxString error = loaded.error;
            const long icon = loaded.unavailable ? wxICON_WARNING : wxICON_ERROR;   // réglage à faire vs échec
            CallAfter([this, title, error, icon]() { wxMessageBox(error, title, wxOK | icon, this); });
        }
        return loaded;
    }

    wxArrayString aString = wxSplit(strFilename, '\\');
    wxString title = aString.back();
    m_pCtrl->AddPage(AttachViewPage(pGLCanvas), title, true);

    // update properties grid
    UpdatePropertiesGrid();
   

    wxAuiToolBarItem* p;
    bool b;

    p = m_pToolBar2->FindTool(ID_3D_FRAME);
    b = pGLCanvas->GetRepere();
    p->SetSticky(b);

    p = m_pToolBar2->FindTool(ID_3D_GRID);
    b = pGLCanvas->GetGrid();
    p->SetSticky(b);

    p = m_pToolBar2->FindTool(ID_3D_CUTTING_MAT);
    b = pGLCanvas->GetCuttingMat();
    p->SetSticky(b);
    if (wxMenuBar* mb = GetMenuBar())
        if (wxMenuItem* mi = mb->FindItem(ID_3D_CUTTING_MAT))
            mi->Check(b);

    p = m_pToolBar2->FindTool(ID_3D_FILL);
    b = pGLCanvas->GetFill();
    p->SetSticky(b);

    p = m_pToolBar2->FindTool(ID_3D_WIREFRAME);
    b = pGLCanvas->GetWireframe();
    p->SetSticky(b);

    p = m_pToolBar2->FindTool(ID_3D_POINT);
    b = pGLCanvas->GetPoint();
    p->SetSticky(b);

    p = m_pToolBar2->FindTool(ID_3D_CLIPPING);
    b = pGLCanvas->GetClippingPlane();
    p->SetSticky(b);

    m_pToolBar2->Refresh();

    UpdateContextualPanes();
    return loaded;
}

void MyFrame::OnSceneChanged()
{
    UpdatePropertiesGrid();
    UpdateContextualPanes();
}

// Construit une seule fois les icônes de la liste des Models (16x16). Recharger et
// poubelle sont tracées au DC sur fond blanc, rendu transparent par un masque.
void MyFrame::BuildModelsIcons()
{
    auto make = [](void(*draw)(wxMemoryDC&)) -> wxBitmap {
        wxBitmap bmp(16, 16);
        wxMemoryDC dc(bmp);
        dc.SetBackground(*wxWHITE_BRUSH);
        dc.Clear();
        dc.SetPen(*wxBLACK_PEN);
        dc.SetBrush(*wxTRANSPARENT_BRUSH);
        draw(dc);
        dc.SelectObject(wxNullBitmap);
        bmp.SetMask(new wxMask(bmp, *wxWHITE));
        return bmp;
    };
    // Œil et « poser sur Z = 0 » : vectoriels, donc anticrénelés et nets à toute
    // échelle d'affichage. Couleur = texte du thème, substituée au jeton COLOR.
    const wxString ink = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT)
                             .GetAsString(wxC2S_HTML_SYNTAX);
    auto svg = [&ink](const wxString& body) -> wxBitmapBundle {
        wxString doc = "<svg xmlns='http://www.w3.org/2000/svg' width='16' height='16' "
                       "viewBox='0 0 16 16'>" + body + "</svg>";
        doc.Replace("COLOR", ink);
        return wxBitmapBundle::FromSVG(doc.utf8_str().data(), wxSize(16, 16));
    };
    // Amande à pointes vives et pupille pleine.
    static const char* const kEye =
        "<path d='M1.2 8C3.4 4.2 5.6 3.3 8 3.3S12.6 4.2 14.8 8C12.6 11.8 10.4 12.7 8 12.7S3.4 11.8 1.2 8Z' "
        "fill='none' stroke='COLOR' stroke-width='1.3' stroke-linejoin='round'/>"
        "<circle cx='8' cy='8' r='2.4' fill='COLOR'/>";
    m_iconEye = svg(kEye);
    // Masqué : le même œil estompé, barré d'un trait plein.
    m_iconEyeOff = svg(wxString("<g opacity='0.45'>") + kEye + "</g>"
        "<path d='M2.5 13.5L13.5 2.5' stroke='COLOR' stroke-width='1.6' stroke-linecap='round'/>");
    // Flèche descendante vers un plan vu en perspective : le plan Z = 0.
    m_iconDrop = svg(
        "<path d='M8 1.5V9.5' stroke='COLOR' stroke-width='1.6' stroke-linecap='round'/>"
        "<path d='M4.8 6.6L8 9.8L11.2 6.6' fill='none' stroke='COLOR' stroke-width='1.6' "
        "stroke-linecap='round' stroke-linejoin='round'/>"
        "<path d='M4 12H15L12 15H1Z' fill='COLOR' fill-opacity='0.3' stroke='COLOR' "
        "stroke-width='1' stroke-linejoin='round'/>");
    m_iconTrash = make([](wxMemoryDC& dc) {               // poubelle
        dc.DrawLine(3, 4, 13, 4);                         // couvercle
        dc.DrawLine(6, 2, 10, 2);                         // poignée
        dc.DrawRectangle(4, 5, 8, 9);                     // bac
        dc.DrawLine(7, 7, 7, 12);                         // stries
        dc.DrawLine(9, 7, 9, 12);
    });
    m_iconRefresh = make([](wxMemoryDC& dc) {             // flèche circulaire (recharger)
        dc.DrawEllipticArc(3, 3, 10, 10, 55, 340);        // cercle ouvert en haut-droite
        dc.SetBrush(*wxBLACK_BRUSH);
        wxPoint head[3] = { wxPoint(9, 2), wxPoint(14, 3), wxPoint(11, 7) };  // pointe de flèche
        dc.DrawPolygon(3, head);
    });
}

void MyFrame::UpdateModelsList()
{
    if (!m_modelsPanel)
        return;
    m_modelsPanel->DestroyChildren();
    m_modelRowLabels.clear();
    wxSizer* sizer = m_modelsPanel->GetSizer();
    sizer->Clear();

    MyGLCanvas* pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
    VModels* scene = pGLCanvas ? pGLCanvas->GetVModels() : nullptr;
    if (scene)
    {
        // Pas d'auto-sélection : la sélection est posée à l'ouverture (SetVMeshes) et
        // par les clics ; retirer le Model sélectionné la laisse VIDE (info vidée).
        const Model* selected = pGLCanvas->GetSelectedModel();

        // Une ligne par Model (indices stables : ligne i == Model i). Les boutons
        // capturent i ; toute modif de la scène rappelle UpdateModelsList -> réindex.
        int idx = 0;
        for (auto& mdl : scene->GetModels())
        {
            const int i = idx++;
            wxString label = mdl->m_name.empty() ? wxString::Format("model %d", i)
                                                 : wxString(mdl->m_name);

            wxBoxSizer* row = new wxBoxSizer(wxHORIZONTAL);
            wxStaticText* lbl = new wxStaticText(m_modelsPanel, wxID_ANY, label);
            m_modelRowLabels.push_back(lbl);   // pour la surbrillance au survol
            // Ligne sélectionnée en GRAS (le survol, lui, ne change que la couleur).
            if (mdl.get() == selected)
            {
                wxFont f = lbl->GetFont(); f.MakeBold(); lbl->SetFont(f);
            }
            // Clic sur le libellé -> sélectionne ce Model (met à jour Model information).
            lbl->Bind(wxEVT_LEFT_DOWN, [this, i](wxMouseEvent&){ SelectModelRow(i); });
            row->Add(lbl, 1, wxALIGN_CENTER_VERTICAL | wxLEFT, 4);

            wxBitmapButton* eye = new wxBitmapButton(m_modelsPanel, wxID_ANY,
                mdl->m_visible ? m_iconEye : m_iconEyeOff, wxDefaultPosition,
                wxDefaultSize, wxBU_EXACTFIT | wxBORDER_NONE);
            eye->SetToolTip(_("Afficher / masquer"));
            eye->Bind(wxEVT_BUTTON, [this, i](wxCommandEvent&){ ToggleModelVisibility(i); });
            row->Add(eye, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 2);

            // Bouton « ramener sur Z = 0 » : cuit une translation en Z pour que le
            // minimum de la bbox tombe sur zéro. Présent pour TOUT Model, fichier ou
            // géométrie générée — l'un comme l'autre peut arriver hors du plan.
            wxBitmapButton* drop = new wxBitmapButton(m_modelsPanel, wxID_ANY,
                m_iconDrop, wxDefaultPosition, wxDefaultSize,
                wxBU_EXACTFIT | wxBORDER_NONE);
            drop->SetToolTip(_("Ramener sur le plan Z = 0"));
            drop->Bind(wxEVT_BUTTON, [this, i](wxCommandEvent&){ MoveModelRowToZeroLevel(i); });
            row->Add(drop, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 2);

            // Bouton « recharger » : uniquement pour les Model issus d'un fichier
            // (m_path renseigné) ; les géométries générées n'ont rien à relire.
            if (!mdl->m_path.empty())
            {
                wxBitmapButton* refresh = new wxBitmapButton(m_modelsPanel, wxID_ANY,
                    m_iconRefresh, wxDefaultPosition, wxDefaultSize,
                    wxBU_EXACTFIT | wxBORDER_NONE);
                refresh->SetToolTip(_("Recharger depuis le fichier"));
                refresh->Bind(wxEVT_BUTTON, [this, i](wxCommandEvent&){ RefreshModelAt(i); });
                row->Add(refresh, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 2);
            }

            wxBitmapButton* trash = new wxBitmapButton(m_modelsPanel, wxID_ANY,
                m_iconTrash, wxDefaultPosition, wxDefaultSize,
                wxBU_EXACTFIT | wxBORDER_NONE);
            trash->SetToolTip(_("Supprimer"));
            trash->Bind(wxEVT_BUTTON, [this, i](wxCommandEvent&){ RemoveModelAt(i); });
            row->Add(trash, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);

            sizer->Add(row, 0, wxEXPAND | wxTOP, 2);
        }
    }
    m_modelsPanel->FitInside();
    m_modelsPanel->Layout();
}

void MyFrame::HighlightModelRow(int index)
{
    const wxColour normal = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);
    const wxColour hi(200, 120, 0);   // orange = ligne survolée dans la vue 3D
    for (int i = 0; i < (int)m_modelRowLabels.size(); ++i)
    {
        wxStaticText* lbl = m_modelRowLabels[i];
        if (!lbl) continue;
        lbl->SetForegroundColour(i == index ? hi : normal);
        lbl->Refresh();
    }
}

void MyFrame::SelectModelRow(int index)
{
    // Un indice négatif tombe dans le test de bornes de GetModel après conversion.
    (void)SelectModelByIndex((size_t)index);
}

bool MyFrame::SelectModelByIndex(std::size_t index)
{
    MyGLCanvas* canvas = GetActiveCanvas();
    if (!canvas || !canvas->GetVModels())
        return false;
    Model* mdl = canvas->GetVModels()->GetModel(index);
    if (!mdl)
        return false;
    canvas->SetSelectedModel(mdl);
    UpdateModelsList();       // restyle (gras sur la ligne sélectionnée)
    UpdatePropertiesGrid();   // Model information suit la sélection
    return true;
}

void MyFrame::ToggleModelVisibility(int index)
{
    MyGLCanvas* canvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
    if (!canvas || !canvas->GetVModels())
        return;
    Model* mdl = canvas->GetVModels()->GetModel((size_t)index);
    if (!mdl)
        return;
    mdl->m_visible = !mdl->m_visible;
    canvas->Refresh(false);
    UpdateModelsList();   // met à jour l'icône œil / œil barré
}

void MyFrame::MoveModelRowToZeroLevel(int index)
{
    MyGLCanvas* canvas = GetActiveCanvas();
    if (!canvas || !canvas->GetVModels())
        return;
    Model* mdl = canvas->GetVModels()->GetModel((size_t)index);
    if (!mdl)
        return;

    const float dz = canvas->MoveModelToZeroLevel(mdl);

    // On DIT le déplacement, et on ne se contente pas de l'appliquer : l'action
    // modifie la géométrie, donc les cotes de « Model information » changent. Sans
    // la trace, un modèle qui bouge de 99 mm passerait pour un défaut d'affichage.
    const wxString name(mdl->m_name);
    if (dz == 0.f)
        *m_pWndLogging << wxString::Format(
            _T("%s reposait déjà sur le plan Z = 0\n"), name);
    else
        *m_pWndLogging << wxString::Format(
            _T("%s ramené sur le plan Z = 0 : %+.3f mm\n"), name, dz);

    UpdatePropertiesGrid();   // les bornes de la bbox ont changé
}

void MyFrame::RemoveModelAt(int index)
{
    MyGLCanvas* canvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
    if (!canvas || !canvas->GetVModels())
        return;

    // Détache les maillages du renderer avant destruction (le MeshRenderer indexe
    // par Mesh* : un pointeur détruit resté indexé provoquerait un accès invalide).
    Model* mdl = canvas->GetVModels()->GetModel((size_t)index);
    if (mdl)
        for (auto* mesh : mdl->m_meshes.GetMeshes())
            if (mesh) MeshRenderer::getInstance()->RemoveMesh(mesh);

    canvas->ClearHoveredModel();   // le Model survolé peut être celui qu'on retire
    if (canvas->GetSelectedModel() == mdl)
        canvas->SetSelectedModel(nullptr);   // évite un pointeur pendouillant
    canvas->GetVModels()->Remove((size_t)index);
    canvas->Refresh(false);
    OnSceneChanged();     // reconstruit la liste + panneaux
}

void MyFrame::RefreshModelAt(int index)
{
    MyGLCanvas* canvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
    if (!canvas || !canvas->GetVModels())
        return;
    Model* mdl = canvas->GetVModels()->GetModel((size_t)index);
    if (!mdl)
        return;

    // Sans répertoire OpenSCAD valide, un .scad n'est pas relu : le modèle
    // affiché est conservé, et la marche à suivre s'affiche.
    if (sinaia::IsScadFile(wxString::FromUTF8(mdl->m_path.c_str())) && !sinaia::IsScadImportAvailable())
    {
        *m_pWndLogging << sinaia::ScadUnavailableMessage() << _T("\n");
        wxMessageBox(sinaia::ScadUnavailableMessage(), _("Refresh - OpenSCAD"), wxOK | wxICON_WARNING, this);
        return;
    }

    // ReloadModel détache les anciens Mesh* du renderer, relit le fichier en
    // place (le Model* et donc la sélection restent valides) et recadre la
    // caméra seulement si ce Model est seul dans la scène.
    canvas->ReloadModel(mdl);

    // Reconstruit la liste + Model information (counts, bbox, etc. ont changé).
    OnSceneChanged();
}

void MyFrame::UpdatePropertiesGrid()
{
    MyGLCanvas* pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
    if (!pGLCanvas)
        return;

    // Reconstruit d'abord le panneau "Models" (qui auto-sélectionne le 1er Model si
    // aucun ne l'est encore).
    UpdateModelsList();

    // Panneau "Model information" : infos du Model SÉLECTIONNÉ dans "Models". Si rien
    // n'est sélectionné (ex. le Model sélectionné vient d'être supprimé) -> infos VIDES.
    Model* selected = pGLCanvas->GetSelectedModel();
    if (!selected)
    {
        m_propertiesGrid->ChangePropertyValue("File",               wxVariant(wxString()));
        if (wxPGProperty* fileProp = m_propertiesGrid->GetProperty("File"))
            fileProp->SetHelpString(wxString());
        m_propertiesGrid->ChangePropertyValue("Vertices",           wxVariant(0));
        m_propertiesGrid->ChangePropertyValue("Faces",              wxVariant(0));
        m_propertiesGrid->ChangePropertyValue("Meshes",             wxVariant(0));
        m_propertiesGrid->ChangePropertyValue("Triangle mesh",      wxVariant(wxString()));
        m_propertiesGrid->ChangePropertyValue("Borders",            wxVariant(0));
        m_propertiesGrid->ChangePropertyValue("Non manifold edges", wxVariant(0));
        m_propertiesGrid->ChangePropertyValue("Bounding box X",     wxVariant(wxString()));
        m_propertiesGrid->ChangePropertyValue("Bounding box Y",     wxVariant(wxString()));
        m_propertiesGrid->ChangePropertyValue("Bounding box Z",     wxVariant(wxString()));
        m_propertiesGrid->ChangePropertyValue("Size X",             wxVariant(wxString()));
        m_propertiesGrid->ChangePropertyValue("Size Y",             wxVariant(wxString()));
        m_propertiesGrid->ChangePropertyValue("Size Z",             wxVariant(wxString()));
        if (m_hierarchyMeshes)    m_hierarchyMeshes->DeleteAllItems();
        if (m_hierarchyMaterials) m_hierarchyMaterials->DeleteAllItems();
        return;
    }
    VMeshes* pObject = &selected->m_meshes;

    // Source file: value = basename, full path shown as tooltip (help string).
    m_propertiesGrid->ChangePropertyValue("File", wxVariant(wxString::FromUTF8(selected->m_name.c_str())));
    if (wxPGProperty* fileProp = m_propertiesGrid->GetProperty("File"))
        fileProp->SetHelpString(wxString::FromUTF8(selected->m_path.c_str()));

    m_propertiesGrid->ChangePropertyValue("Vertices", wxVariant(static_cast<int>(pObject->GetNVertices())));
    m_propertiesGrid->ChangePropertyValue("Faces", wxVariant(static_cast<int>(pObject->GetNFaces())));
    m_propertiesGrid->ChangePropertyValue("Meshes", wxVariant(static_cast<int>(pObject->GetNMeshes())));
    const bool bIsTriangleMesh = pObject->IsTriangleMesh();
    m_propertiesGrid->ChangePropertyValue("Triangle mesh", wxVariant(bIsTriangleMesh? wxString("True") : wxString("False")));

    m_propertiesGrid->ChangePropertyValue("Borders", wxVariant(static_cast<int>(pGLCanvas->GetNBorders())));
    m_propertiesGrid->ChangePropertyValue("Non manifold edges", wxVariant(static_cast<int>(pGLCanvas->GetNNonManifoldEdges())));

    // Bounding box of the selected model: one "[ min , max ]" row per axis, plus
    // a separate size row per axis.
    const BoundingBox& bbox = selected->ComputeBBox();
    if (bbox.IsEmpty())
    {
        m_propertiesGrid->ChangePropertyValue("Bounding box X", wxVariant(wxString()));
        m_propertiesGrid->ChangePropertyValue("Bounding box Y", wxVariant(wxString()));
        m_propertiesGrid->ChangePropertyValue("Bounding box Z", wxVariant(wxString()));
        m_propertiesGrid->ChangePropertyValue("Size X",         wxVariant(wxString()));
        m_propertiesGrid->ChangePropertyValue("Size Y",         wxVariant(wxString()));
        m_propertiesGrid->ChangePropertyValue("Size Z",         wxVariant(wxString()));
    }
    else
    {
        float mn[3], mx[3];
        bbox.GetMinMax(mn, mx);
        auto rangeText = [](float lo, float hi) {
            return wxString::Format(wxT("[ %.4g , %.4g ]"), lo, hi);
        };
        auto sizeText = [](float lo, float hi) {
            return wxString::Format(wxT("%.4g"), hi - lo);
        };
        m_propertiesGrid->ChangePropertyValue("Bounding box X", wxVariant(rangeText(mn[0], mx[0])));
        m_propertiesGrid->ChangePropertyValue("Bounding box Y", wxVariant(rangeText(mn[1], mx[1])));
        m_propertiesGrid->ChangePropertyValue("Bounding box Z", wxVariant(rangeText(mn[2], mx[2])));
        m_propertiesGrid->ChangePropertyValue("Size X",         wxVariant(sizeText(mn[0], mx[0])));
        m_propertiesGrid->ChangePropertyValue("Size Y",         wxVariant(sizeText(mn[1], mx[1])));
        m_propertiesGrid->ChangePropertyValue("Size Z",         wxVariant(sizeText(mn[2], mx[2])));
    }

    char n[64];
    if (m_hierarchyMeshes)
    {
        const wxWindowUpdateLocker noRepaint(m_hierarchyMeshes);
        m_hierarchyMeshes->DeleteAllItems();

        wxTreeItemId root = m_hierarchyMeshes->AddRoot(wxT("Meshes"), 0);
        for (auto& mesh : pObject->GetMeshes())
        {
            wxTreeItemId currentItem = m_hierarchyMeshes->AppendItem(root, TextOfUtf8(mesh->GetName ()), 0);
            sprintf(n, "%d vertices\n", mesh->GetNVertices ());
            m_hierarchyMeshes->AppendItem(currentItem, wxString(n), 1);
            sprintf(n, "%d faces\n", mesh->GetNFaces ());
            m_hierarchyMeshes->AppendItem(currentItem, wxString(n), 1);
        }

        m_hierarchyMeshes->Expand(root);
    }

    if (m_hierarchyMaterials)
    {
        const wxWindowUpdateLocker noRepaint(m_hierarchyMaterials);
        m_hierarchyMaterials->DeleteAllItems();

        // Purge les pastilles de la construction precedente, en gardant les deux
        // icones fixes. Sans ca la liste d'images grossit a chaque chargement de
        // modele -- et sur un modele a 98 materiaux, ca se voit vite.
        //
        // On retire par la FIN : wxImageList::Remove decale les indices suivants.
        wxImageList* matIcons = m_hierarchyMaterials->GetImageList();
        if (matIcons)
            while (matIcons->GetImageCount() > kMatIconCount)
                matIcons->Remove(matIcons->GetImageCount() - 1);

        // Indice de la pastille de cette couleur, ou kMatIconFile si la liste est
        // indisponible. Une image PAR COULEUR, pas par ligne : wxImageList::Add
        // recopie la liste, et un modele peut compter des milliers de maillages
        // qui se partagent quelques materiaux.
        sinaia::SwatchIndex swatches;
        auto swatch = [&](float r, float g, float b) -> int
        {
            if (!matIcons)
                return kMatIconFile;
            return swatches.IndexOf(sinaia::ToSwatchColor(r, g, b), [&](const sinaia::SwatchColor& c)
            {
                return matIcons->Add(MakeColorSwatch(c, m_hierarchyMaterials->GetBackgroundColour()));
            });
        };

        wxTreeItemId root = m_hierarchyMaterials->AddRoot(wxT("Materials"), kMatIconFolder);

        for (auto& mesh : pObject->GetMeshes())
        {
            if (mesh->GetNMaterials() > 0)
            {
                wxTreeItemId meshItem = m_hierarchyMaterials->AppendItem(root, TextOfUtf8(mesh->GetName ()), kMatIconFolder);
                for (unsigned int i = 0; i < mesh->GetNMaterials(); i++)
                {
                    Material* mat = mesh->GetMaterial(i);
                    if (mat)
                    {
                        wxString matName = mat->GetName().empty() ? wxString::Format("Material %u", i) : TextOfUtf8(mat->GetName());
                        wxTreeItemId matItem = m_hierarchyMaterials->AppendItem(meshItem, matName, kMatIconFile);
                        
                        // Add some details based on type
                        switch (mat->GetType())
                        {
                        case MATERIAL_COLOR:
                        {
                            MaterialColor* mc = dynamic_cast<MaterialColor*>(mat);
                            if (mc)
                            {
                                m_hierarchyMaterials->AppendItem(matItem,
                                    wxString::Format("Color: RGB(%.2f, %.2f, %.2f)",
                                                     mc->GetFloatRed(), mc->GetFloatGreen(), mc->GetFloatBlue()),
                                    swatch(mc->GetFloatRed(), mc->GetFloatGreen(), mc->GetFloatBlue()));
                            }
                            break;
                        }
                        case MATERIAL_TEXTURE:
                        {
                            MaterialTexture* mt = dynamic_cast<MaterialTexture*>(mat);
                            if (mt)
                            {
                                // Icone FICHIER conservee : une texture designe bien un fichier, pas une couleur.
                                m_hierarchyMaterials->AppendItem(matItem,
                                    wxString::Format("Texture: %s", TextOfUtf8(mt->GetFilename())), kMatIconFile);

                                // Etat du decodage. Un nom present sans image veut dire
                                // fichier introuvable ou format non gere : sans cette
                                // ligne, le panneau laissait croire que la texture etait
                                // en place alors que rien n'etait charge.
                                Img* img = mt->GetImage();
                                if (img)
                                    m_hierarchyMaterials->AppendItem(matItem,
                                        wxString::Format("  Size: %u x %u", img->width(), img->height()),
                                        kMatIconFile);
                                else
                                    m_hierarchyMaterials->AppendItem(matItem,
                                        wxT("  Size: (image non chargee)"), kMatIconFile);

                                // Carte de reflexion (MAT_REFLMAP en 3DS, refl en MTL),
                                // appliquee en sphere mapping.
                                if (!mt->GetReflectionFilename().empty())
                                {
                                    m_hierarchyMaterials->AppendItem(matItem,
                                        wxString::Format("  Reflection: %s", TextOfUtf8(mt->GetReflectionFilename())),
                                        kMatIconFile);
                                    Img* refl = mt->GetReflectionImage();
                                    m_hierarchyMaterials->AppendItem(matItem,
                                        refl ? wxString::Format("    Size: %u x %u", refl->width(), refl->height())
                                             : wxString(wxT("    Size: (image non chargee)")),
                                        kMatIconFile);
                                }

                                // Les memes champs que MATERIAL_COLOR_ADV : un materiau
                                // texture porte aussi ses couleurs d'eclairage, qui
                                // modulent le texel. Les voir explique pourquoi une
                                // texture peut sortir noire (diffus quasi nul) ou saturee
                                // (speculaire blanc a exposant nul).
                                const float* d = mt->GetDiffuse();
                                const float* a = mt->GetAmbient();
                                const float* sp = mt->GetSpecular();
                                m_hierarchyMaterials->AppendItem(matItem,
                                    wxString::Format("  Diffuse: RGB(%.2f, %.2f, %.2f)", d[0], d[1], d[2]),
                                    swatch(d[0], d[1], d[2]));
                                m_hierarchyMaterials->AppendItem(matItem,
                                    wxString::Format("  Ambient: RGB(%.2f, %.2f, %.2f)", a[0], a[1], a[2]),
                                    swatch(a[0], a[1], a[2]));
                                m_hierarchyMaterials->AppendItem(matItem,
                                    wxString::Format("  Specular: RGB(%.2f, %.2f, %.2f)", sp[0], sp[1], sp[2]),
                                    swatch(sp[0], sp[1], sp[2]));
                                m_hierarchyMaterials->AppendItem(matItem,
                                    wxString::Format("  Shininess: %.3f  (GL %.0f)",
                                                     mt->GetShininess(), 128.f * mt->GetShininess()),
                                    kMatIconFile);
                            }
                            break;
                        }
                        case MATERIAL_COLOR_ADV:
                        {
                            MaterialColorExt* mce = dynamic_cast<MaterialColorExt*>(mat);
                            if (mce)
                            {
                                m_hierarchyMaterials->AppendItem(matItem,
                                    wxString::Format("Type: Advanced Color"), kMatIconFile);
                                m_hierarchyMaterials->AppendItem(matItem,
                                    wxString::Format("  Diffuse: RGB(%.2f, %.2f, %.2f)",
                                                     mce->m_fDiffuse[0], mce->m_fDiffuse[1], mce->m_fDiffuse[2]),
                                    swatch(mce->m_fDiffuse[0], mce->m_fDiffuse[1], mce->m_fDiffuse[2]));
                                m_hierarchyMaterials->AppendItem(matItem,
                                    wxString::Format("  Ambient: RGB(%.2f, %.2f, %.2f)",
                                                     mce->m_fAmbient[0], mce->m_fAmbient[1], mce->m_fAmbient[2]),
                                    swatch(mce->m_fAmbient[0], mce->m_fAmbient[1], mce->m_fAmbient[2]));
                            }
                            break;
                        }
                        case MATERIAL_PBR:
                        {
                            // Branche propre au PBR : le `default` ci-dessous
                            // reduirait le materiau a son nom. Les deux
                            // facteurs affiches sont ceux qu'aucun materiau
                            // Phong ne porte, donc ceux que la projection perd.
                            MaterialPbr* mp = dynamic_cast<MaterialPbr*>(mat);
                            if (mp)
                            {
                                const cgpbr::Factors& f = mp->GetFactors();
                                m_hierarchyMaterials->AppendItem(matItem,
                                    wxString::Format("Type: PBR (metallic-roughness)"), kMatIconFile);
                                m_hierarchyMaterials->AppendItem(matItem,
                                    wxString::Format("  Base color: RGBA(%.2f, %.2f, %.2f, %.2f)",
                                                     f.baseColor[0], f.baseColor[1],
                                                     f.baseColor[2], f.baseColor[3]),
                                    swatch(f.baseColor[0], f.baseColor[1], f.baseColor[2]));
                                m_hierarchyMaterials->AppendItem(matItem,
                                    wxString::Format("  Metallic: %.3f   Roughness: %.3f",
                                                     f.metallic, f.roughness),
                                    kMatIconFile);

                                static const char* const kPbrSlotNames[] = {
                                    "Base color", "Normal", "Metallic-roughness",
                                    "Occlusion", "Emissive"
                                };
                                // Table INDEXEE PAR MapSlot : un emplacement
                                // ajoute a l'enumeration ferait lire hors
                                // bornes, sans un mot du compilateur.
                                //
                                // ⚠ La garde porte sur le CARDINAL, pas sur
                                // l'ORDRE : reordonner MapSlot laisse
                                // `count == 5` et fait afficher les mauvais
                                // libelles. L'ordre de cette table doit suivre
                                // celui de l'enumeration.
                                static_assert (std::size (kPbrSlotNames)
                                                   == static_cast<std::size_t>(cgpbr::MapSlot::count),
                                               "kPbrSlotNames doit couvrir exactement cgpbr::MapSlot");
                                for (int s = 0; s < static_cast<int>(cgpbr::MapSlot::count); ++s)
                                {
                                    const cgpbr::MapSlot slot = static_cast<cgpbr::MapSlot>(s);
                                    if (!mp->HasMap(slot))
                                        continue;
                                    const cgpbr::TextureRef& ref = mp->GetMap(slot);
                                    // Le jeu d'UV designe un jeu DU MAILLAGE
                                    // (cf. material_pbr.h), pas l'indice ecrit
                                    // dans le fichier : l'afficher evite de
                                    // chercher un TEXCOORD_1 absent du .gltf.
                                    m_hierarchyMaterials->AppendItem(matItem,
                                        wxString::Format("  %s map: %s  (UV%u)",
                                                         kPbrSlotNames[s],
                                                         TextOfUtf8(ref.name),
                                                         (unsigned)ref.uvSet),
                                        kMatIconFile);
                                }
                            }
                            break;
                        }
                        default:
                            break;
                        }
                    }
                }
                m_hierarchyMaterials->Expand(meshItem);
            }
        }
        m_hierarchyMaterials->Expand(root);
    }
}

void MyFrame::Log(const wxString& text) const
{
    *m_pWndLogging << text << _T("\n");
}

// Cible d'un traitement, ou REFUS journalisé.
//
// Un traitement qui ne sait pas sur quel fichier il porte ne doit pas en choisir
// un : opérer sur le premier chargé serait indiscernable d'un succès, et c'est
// cette indiscernabilité qui rend la faute invisible. Le message nomme donc
// l'opération et le geste qui la débloque.
VMeshes* MyFrame::TargetMeshesOrLog(MyGLCanvas* canvas, const wxString& operation)
{
    if (!canvas)
        return nullptr;

    if (VMeshes* pVMeshes = canvas->GetTargetMeshes())
        return pVMeshes;

    if (canvas->IsTargetAmbiguous())
        *m_pWndLogging << operation
                       << _T(" : plusieurs fichiers dans cet onglet et aucun n'est selectionne")
                          _T(" -- choisissez la cible dans le panneau Models, ou cliquez le")
                          _T(" modele dans la vue 3D.\n");
    else
        *m_pWndLogging << operation << _T(" : aucun modele dans cet onglet.\n");

    return nullptr;
}

void MyFrame::OnSave(wxCommandEvent& WXUNUSED(event))
{
	*m_pWndLogging << _T("OnSave\n");
}

void MyFrame::OnSaveAs(wxCommandEvent& WXUNUSED(event))
{
	MyGLCanvas *pGLCanvas = GetActiveCanvas();
	if (!pGLCanvas)
		return;

	Model* const model = pGLCanvas->GetTargetModel();
	wxString defaultName;
	if (model)
		defaultName = wxFileName(wxString::FromUTF8(model->m_name)).GetName();
	wxFileDialog fd(this, _("Save model as"), wxEmptyString, defaultName,
		wxString::FromUTF8(sinaia::BuildSaveWildcardText()),
		wxFD_SAVE | wxFD_OVERWRITE_PROMPT);

	// Pendant une boite de dialogue, la console peut changer d'onglet ou de modele :
	// ce qui serait enregistre n'est plus ce que l'utilisateur a choisi. Les adresses
	// d'avant sont comparees, jamais suivies.
	const auto targetChanged = [&]() {
		MyGLCanvas* const now = GetActiveCanvas();
		if (now == pGLCanvas && now->GetTargetModel() == model)
			return false;
		wxMessageBox(_("The active model changed while the dialog was open. Nothing was saved."),
		             _("Save As"), wxOK | wxICON_ERROR, this);
		return true;
	};
	if (fd.ShowModal() != wxID_OK || targetChanged())
		return;

	// Sans extension, celle du filtre choisi (le dialogue ne l'ajoute pas partout).
	// Le nom complete n'a alors pas passe la question d'ecrasement du dialogue.
	wxFileName path(fd.GetPath());
	const bool complete = !path.GetExt().empty();
	if (!complete)
		path.SetExt(wxString::FromUTF8(sinaia::ExportExtensionOfFilter(fd.GetFilterIndex())));

	bool materials = false;
	if (VMeshes* meshes = pGLCanvas->GetTargetMeshes())
		for (const Mesh* m : meshes->GetMeshes())
			materials = materials || (m && m->GetNMaterials() > 0);
	const wxFileName companion(wxString::FromUTF8(MeshIO::mtlFilename(path.GetFullPath().utf8_string())));
	wxString replaced;
	switch (sinaia::OverwriteToConfirm(path.FileExists(), complete,
	                                   materials && path.GetExt().IsSameAs(wxT("obj"), false), companion.FileExists()))
	{
	case sinaia::OverwriteQuestion::Target:    replaced = path.GetFullName(); break;
	case sinaia::OverwriteQuestion::Companion: replaced = companion.GetFullName(); break;
	case sinaia::OverwriteQuestion::None:      break;
	}
	if (!replaced.empty()
	    && (wxMessageBox(wxString::Format(_("%s already exists.\nDo you want to replace it?"), replaced),
	                     _("Save As"), wxYES_NO | wxNO_DEFAULT | wxICON_WARNING, this) != wxYES
	        || targetChanged()))
		return;

	const wxString filename = path.GetFullPath();
	ExportReport report;
	if (!SaveActiveModel(filename, report))
		wxMessageBox(wxString::Format(_("Failed to save %s.\n\n%s"), filename, TextOfUtf8(report.error)),
		             _("Save As"), wxOK | wxICON_ERROR, this);
}

bool MyFrame::SaveActiveModel(const wxString& filename, ExportReport& report)
{
	report = ExportReport();
	MyGLCanvas* canvas = GetActiveCanvas();
	const std::string ext = wxFileName(filename).GetExt().utf8_string();
	bool saved = false;
	if (!canvas)
		report.error = "no active view";
	else if (!sinaia::IsExportExtension(ext))
		report.error = sinaia::UnsupportedExportText(ext);
	else
	{
		*m_pWndLogging << _T("Saving as ") << filename << _T("\n");
		wxBusyCursor busy;
		saved = canvas->SaveModel(filename, report);
	}

	if (!saved)
	{
		*m_pWndLogging << _T("Save As failed: ") << filename << _T("\n  ") << TextOfUtf8(report.error) << _T("\n");
		return false;
	}
	*m_pWndLogging << _T("Saved ") << filename << _T("\n");
	if (!report.issues.empty())
	{
		*m_pWndLogging << _T("  Not carried over by this file:\n");
		for (const std::string& line : sinaia::ExportLossLines(report))
			*m_pWndLogging << _T("  - ") << TextOfUtf8(line) << _T("\n");
	}
	return true;
}

void MyFrame::OnExportImage(wxCommandEvent& WXUNUSED(event))
{
    int sel = m_pCtrl->GetSelection();
    if (sel < 0)
        return;

    MyGLCanvas* pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(sel));
    if (!pGLCanvas)
        return;

    wxFileDialog fd(this, _("Export image as..."), wxEmptyString, wxEmptyString,
        _("PNG files (*.png)|*.png|BMP files (*.bmp)|*.bmp"), wxFD_SAVE | wxFD_OVERWRITE_PROMPT);

    if (fd.ShowModal() == wxID_OK)
    {
        wxString strFilename = fd.GetPath();
        *m_pWndLogging << _T("Exporting image as ") << strFilename << _T("\n");

        // Capture OpenGL buffer
        int w, h;
        pGLCanvas->GetClientSize(&w, &h);

        if (w <= 0 || h <= 0)
            return;

        // Meme chemin que MyGLCanvas::SaveScreenshot : rendu dans le tampon
        // arriere SANS echange, puis relecture de ce tampon. Apres SwapBuffers,
        // son contenu est indefini.
        pGLCanvas->SetCurrent(*pGLCanvas->m_context);
        pGLCanvas->ResetProjectionMode();
        pGLCanvas->DrawGL(false);
        glFinish();

        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadBuffer(GL_BACK);

        std::vector<unsigned char> pixels(3 * w * h);
        glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

        // Flip image vertically (OpenGL starts at bottom-left)
        // wxImage(int, int, unsigned char*, bool) takes ownership of the pointer 
        // and will call free() on it, so we must use malloc.
        unsigned char* flipped_pixels = (unsigned char*)malloc(3 * w * h);
        if (!flipped_pixels) {
            return;
        }

        for (int y = 0; y < h; y++)
        {
            memcpy(flipped_pixels + 3 * w * y, pixels.data() + 3 * w * (h - 1 - y), 3 * w);
        }

        wxImage img(w, h, flipped_pixels, false); 
        if (img.SaveFile(strFilename))
        {
            *m_pWndLogging << _T("Successfully exported image to ") << strFilename << _T("\n");
        }
        else
        {
            wxMessageBox(_("Failed to save the image."), _("Error"), wxOK | wxICON_ERROR, this);
            *m_pWndLogging << _T("Error: Failed to export image to ") << strFilename << _T("\n");
        }
    }
}

void MyFrame::OnExit(wxCommandEvent& WXUNUSED(event))
{
    Close(true);
}

void MyFrame::OnAbout(wxCommandEvent& WXUNUSED(event))
{
	*m_pWndLogging << _T("OnAbout\n");
	wxMessageBox(_("Sinaia\nAn interface for computational geometry\n(c) Copyright 2023, lsd"), _("About Sinaia"), wxOK, this);
}

void MyFrame::OnShortcuts(wxCommandEvent& WXUNUSED(event))
{
    if (!m_shortcutsDialog)
        m_shortcutsDialog = new ShortcutsDialog(this, GetMenuBar());
    m_shortcutsDialog->Show();
    m_shortcutsDialog->Raise();
}

void MyFrame::OnNewGeometry(wxCommandEvent& event)
{
	Mesh* pMesh = nullptr;
	wxString title;

	switch (event.GetId())
	{
	case ID_GEOMETRY_NEW_TEAPOT:
		pMesh = CreateTeapot();
		title = wxT("teapot");
		break;

	default:
		return;
	}

	if (!pMesh)
		return;

	MyGLCanvas* pGLCanvas = new MyGLCanvas(new ViewPage(m_pCtrl), m_pWndLogging, (int*)MyGLCanvas::GetDefaultAttributes());
	auto pVMeshes = new VMeshes();
	pVMeshes->AddMesh(pMesh);
	pGLCanvas->SetVMeshes(pVMeshes);
	m_pCtrl->AddPage(AttachViewPage(pGLCanvas), title, true);

	UpdatePropertiesGrid();
	UpdateContextualPanes();
}

//
// Create a parameterized geometry: bind it to the Parameters panel and
// render it in a new tab. Editing a parameter in the panel triggers
// Regenerate() and refreshes the view.
//
void MyFrame::OnNewParameterizedGeometry(wxCommandEvent& event)
{
	std::unique_ptr<IParameterized> pParam;
	wxString title;

	#define CASE(ID, ClassName, Label) \
		case ID: pParam = std::make_unique<ClassName>(); title = wxT(Label); break

	switch (event.GetId())
	{
	CASE(ID_GEOMETRY_NEW_PARAM_CUBE,                  ParameterizedCube,                  "cube");
	CASE(ID_GEOMETRY_NEW_PARAM_SPHERE,                ParameterizedSphere,                "sphere");
	CASE(ID_GEOMETRY_NEW_PARAM_CYLINDER,              ParameterizedCylinder,              "cylinder");
	CASE(ID_GEOMETRY_NEW_PARAM_CONE,                  ParameterizedCone,                  "cone");
	CASE(ID_GEOMETRY_NEW_PARAM_CAPSULE,               ParameterizedCapsule,               "capsule");
	CASE(ID_GEOMETRY_NEW_PARAM_TORUS,                 ParameterizedTorus,                 "torus");
	CASE(ID_GEOMETRY_NEW_PARAM_SEASHELL,              ParameterizedSeashell,              "seashell");
	CASE(ID_GEOMETRY_NEW_PARAM_SEASHELL_VON_SEGGERN,  ParameterizedSeashellVonSeggern,    "seashell (von Seggern)");
	CASE(ID_GEOMETRY_NEW_PARAM_KLEIN_BOTTLE,          ParameterizedKleinBottle,           "klein bottle");
	CASE(ID_GEOMETRY_NEW_PARAM_BREATHER,              ParameterizedBreather,              "breather");
	CASE(ID_GEOMETRY_NEW_PARAM_HYPERBOLIC_PARABOLOID, ParameterizedHyperbolicParaboloid,  "hyperbolic paraboloid");
	CASE(ID_GEOMETRY_NEW_PARAM_MONKEY_SADDLE,         ParameterizedMonkeySaddle,          "monkey saddle");
	CASE(ID_GEOMETRY_NEW_PARAM_BLOBS,                 ParameterizedBlobs,                 "blobs");
	CASE(ID_GEOMETRY_NEW_PARAM_DROP,                  ParameterizedDrop,                  "drop");
	CASE(ID_GEOMETRY_NEW_PARAM_TORUS_KNOT,            ParameterizedTorusKnot,             "torus knot");
	CASE(ID_GEOMETRY_NEW_PARAM_CINQUEFOIL_KNOT,       ParameterizedCinquefoilKnot,        "cinquefoil knot");
	CASE(ID_GEOMETRY_NEW_PARAM_TREFOIL_KNOT,          ParameterizedTrefoilKnot,           "trefoil knot");
	CASE(ID_GEOMETRY_NEW_PARAM_BORROMEAN_RINGS,       ParameterizedBorromeanRings,        "borromean rings");
	CASE(ID_GEOMETRY_NEW_PARAM_HELICOID,              ParameterizedHelicoid,              "helicoid");
	CASE(ID_GEOMETRY_NEW_PARAM_CORKSCREW,             ParameterizedCorkscrew,             "corkscrew");
	CASE(ID_GEOMETRY_NEW_PARAM_MOBIUS_STRIP,          ParameterizedMobiusStrip,           "mobius strip");
	CASE(ID_GEOMETRY_NEW_PARAM_RADIAL_WAVE,           ParameterizedRadialWave,            "radial wave");
	CASE(ID_GEOMETRY_NEW_PARAM_GUIMARD,               ParameterizedGuimard,               "guimard");
	CASE(ID_GEOMETRY_NEW_PARAM_MENGER_SPONGE,         ParameterizedMengerSponge,          "menger sponge");
	CASE(ID_GEOMETRY_NEW_PARAM_LSYSTEM,               ParameterizedLSystem,               "l-system");
	default:
		return;
	}

	#undef CASE

	// Build the render tab: take the initial mesh (if the object produces
	// one) and install it in a fresh VMeshes on a new GL canvas.
	Mesh *pMesh = pParam->TakeMesh();

	MyGLCanvas *pCanvas = new MyGLCanvas(new ViewPage(m_pCtrl), m_pWndLogging,
	                                     (int*)MyGLCanvas::GetDefaultAttributes());
	auto *pVMeshes = new VMeshes();
	if (pMesh)
		pVMeshes->AddMesh(pMesh);
	pCanvas->SetVMeshes(pVMeshes);
	m_pCtrl->AddPage(AttachViewPage(pCanvas), title, true);

	// Register the canvas -> param association and bind the panel.
	// Page-changed events fired by AddPage will also call Bind, but we
	// re-bind explicitly to cover the case of adding into an empty notebook.
	IParameterized *pRaw = pParam.get();
	m_paramByCanvas[pCanvas] = std::move(pParam);
	m_pParamPanel->Bind(pRaw);

	UpdatePropertiesGrid();
	UpdateContextualPanes();
}

//
// SVG extrusion: open a file dialog, instantiate ParameterizedSvgExtrusion
// with the chosen path, and bind it to the Properties panel exactly like
// the other parameterized geometries.
//
void MyFrame::OnNewParameterizedSvg(wxCommandEvent& WXUNUSED(event))
{
	wxFileDialog dlg(this, _("Select an SVG file"), wxEmptyString, wxEmptyString,
	                 wxT("SVG files (*.svg)|*.svg|All files (*.*)|*.*"),
	                 wxFD_OPEN | wxFD_FILE_MUST_EXIST);
	if (dlg.ShowModal() != wxID_OK)
		return;

	if (!AddSvgExtrusionTab(dlg.GetPath()))
	{
		wxMessageBox(_("Failed to import SVG (file unreadable or no fillable shapes)."),
		             _("SVG import error"), wxOK | wxICON_ERROR, this);
	}
}

//
// Le corps de l'extrusion SVG, sans dialogue : le menu le fait preceder d'un
// wxFileDialog, la console distante l'appelle directement. Hauteur et tolerance
// d'aplatissement ne sont pas passees ici -- ParameterizedSvgExtrusion porte ses
// propres defauts, identiques pour les deux appelants.
//
// `perShapeMaterials` est le SEUL ecart entre eux, et il ne porte pas que sur la
// couleur : il fait passer l'extrusion d'une tessellation monolithique a un
// Append par groupe, donc il change aussi les comptes de sommets et de faces
// (cf. SvgExtrudeOptions::perShapeMaterials). Le menu le laisse a faux et son
// maillage est inchange ; son panneau de proprietes, lui, montre desormais la
// case correspondante, decochee.
//
bool MyFrame::AddSvgExtrusionTab(const wxString& path, bool perShapeMaterials)
{
	auto pParam = std::make_unique<ParameterizedSvgExtrusion>(
	                  std::string(path.mb_str(wxConvUTF8)), perShapeMaterials);

	Mesh* pMesh = pParam->TakeMesh();
	if (!pMesh)
		return false;

	MyGLCanvas* pCanvas = new MyGLCanvas(new ViewPage(m_pCtrl), m_pWndLogging,
	                                     (int*)MyGLCanvas::GetDefaultAttributes());
	auto* pVMeshes = new VMeshes();
	pVMeshes->AddMesh(pMesh);
	pCanvas->SetVMeshes(pVMeshes);
	m_pCtrl->AddPage(AttachViewPage(pCanvas), wxFileName(path).GetFullName(), true);

	IParameterized* pRaw = pParam.get();
	m_paramByCanvas[pCanvas] = std::move(pParam);
	m_pParamPanel->Bind(pRaw);

	UpdatePropertiesGrid();
	UpdateContextualPanes();
	return true;
}

//
// Import from font: pick a font file and get a PARAMETERIZED geometry whose
// main parameter is the text itself. Same shape of code as the SVG extrusion
// above -- the only dialog is the file picker.
//
// ONE dialog and not two: the string is a Parameter::STRING (see
// parameterized.h), so it is typed and retyped live in the Properties panel,
// like every other setting of the geometry. Only the FONT is fixed at
// construction, because it is a file -- same contract as the SVG and image
// geometries, which take their path the same way. That is also what keeps
// editing cheap: the font is parsed once, and each keystroke replays only the
// layout, the flattening and the tessellation.
//
void MyFrame::OnNewParameterizedText3D(wxCommandEvent& WXUNUSED(event))
{
	wxFileDialog dlg(this, _("Select a font"), wxEmptyString, wxEmptyString,
	                 wxT("Fonts (*.ttf;*.otf;*.ttc;*.otc)|*.ttf;*.otf;*.ttc;*.otc|All files (*.*)|*.*"),
	                 wxFD_OPEN | wxFD_FILE_MUST_EXIST);
	if (dlg.ShowModal() != wxID_OK)
		return;

	const std::string path = std::string(dlg.GetPath().mb_str(wxConvUTF8));

	auto pParam = std::make_unique<ParameterizedText3D>(path);

	// Releve AVANT de ceder la propriete au registre.
	const bool kerningUnreadable =
		pParam->GetKerningStatus() == (int)KerningStatus::Unsupported;

	Mesh* pMesh = pParam->TakeMesh();
	if (!pMesh)
	{
		// Deux causes distinctes, et l'utilisateur ne peut pas les deviner : soit
		// le format est hors perimetre (WOFF, Type 1, bitmap), soit la police n'a
		// aucun des glyphes du texte par defaut.
		const wxString why = pParam->IsFontLoaded()
			? _("None of the default characters exists in this font.")
			: _("Unsupported or unreadable font (WOFF, WOFF2, Type 1 and bitmap fonts are out of scope).");
		wxMessageBox(why, _("Font import error"), wxOK | wxICON_ERROR, this);
		return;
	}

	MyGLCanvas* pCanvas = new MyGLCanvas(new ViewPage(m_pCtrl), m_pWndLogging,
	                                     (int*)MyGLCanvas::GetDefaultAttributes());
	auto* pVMeshes = new VMeshes();
	pVMeshes->AddMesh(pMesh);
	pCanvas->SetVMeshes(pVMeshes);
	// L'onglet porte le nom de la POLICE : le texte, lui, va changer a chaque
	// frappe, un titre qui le suivrait serait illisible.
	m_pCtrl->AddPage(AttachViewPage(pCanvas), dlg.GetFilename(), true);

	IParameterized* pRaw = pParam.get();
	m_paramByCanvas[pCanvas] = std::move(pParam);
	m_pParamPanel->Bind(pRaw);

	// Le crenage est « au mieux » : certaines polices le portent dans un format
	// que nous ne savons pas lire (kern Apple v1.0, sous-tables de format 2, ou
	// GPOS seul). Le dire ici plutot que de laisser decouvrir un texte mal
	// espace -- c'est une limite ASSUMEE, pas un defaut a cacher.
	if (kerningUnreadable)
	{
		wxLogMessage(_("This font carries kerning in a format we do not read; "
		               "spacing falls back to plain advances."));
	}

	UpdatePropertiesGrid();
	UpdateContextualPanes();
}

//
// Implicit surface from a point cloud: open a file dialog, instantiate
// ParameterizedImplicitFromPoints with the chosen PLY, and bind it to the
// Properties panel exactly like the SVG extrusion. The two editable
// parameters are the marching-cubes resolution and the iso-surface distance.
//
void MyFrame::OnNewParameterizedImplicit(wxCommandEvent& WXUNUSED(event))
{
	wxFileDialog dlg(this, _("Select a point cloud (PLY)"), wxEmptyString, wxEmptyString,
	                 wxT("PLY point clouds (*.ply)|*.ply|All files (*.*)|*.*"),
	                 wxFD_OPEN | wxFD_FILE_MUST_EXIST);
	if (dlg.ShowModal() != wxID_OK)
		return;

	const std::string path = std::string(dlg.GetPath().mb_str(wxConvUTF8));

	// The constructor loads the cloud and runs the first Regenerate(); time it.
	auto t0 = std::chrono::high_resolution_clock::now();
	auto pParam = std::make_unique<ParameterizedImplicitFromPoints>(path);
	auto t1 = std::chrono::high_resolution_clock::now();
	const double buildMs = std::chrono::duration<double, std::milli>(t1 - t0).count();

	Mesh* pMesh = pParam->TakeMesh();
	if (!pMesh)
	{
		wxMessageBox(_("Failed to load point cloud (file unreadable or no points)."),
		             _("Point cloud import error"), wxOK | wxICON_ERROR, this);
		return;
	}

	Log(wxString::Format(_T("Implicit surface from %s built in %.1f ms (%u faces, %u vertices)"),
	                     dlg.GetFilename(), buildMs, pMesh->GetNFaces(), pMesh->GetNVertices()));

	MyGLCanvas* pCanvas = new MyGLCanvas(new ViewPage(m_pCtrl), m_pWndLogging,
	                                     (int*)MyGLCanvas::GetDefaultAttributes());
	auto* pVMeshes = new VMeshes();
	pVMeshes->AddMesh(pMesh);
	pCanvas->SetVMeshes(pVMeshes);
	m_pCtrl->AddPage(AttachViewPage(pCanvas), dlg.GetFilename(), true);

	IParameterized* pRaw = pParam.get();
	m_paramByCanvas[pCanvas] = std::move(pParam);
	m_pParamPanel->Bind(pRaw);

	UpdatePropertiesGrid();
	UpdateContextualPanes();
}

//
// Called by PropertyPanel after a parameter edit has triggered
// IParameterized::Regenerate(). Builds a fresh VMeshes around the newly
// generated mesh and installs it on the active canvas. SetVMeshes()
// deletes the previous VMeshes, normalizes the new mesh (bbox, translate,
// scale) and refreshes the GL view.
//
void MyFrame::OnParameterChanged()
{
	// Regenerate() already ran inside the panel; report how long it took.
	const double regenMs = m_pParamPanel ? m_pParamPanel->GetLastRegenMs() : 0.0;

	int sel = m_pCtrl->GetSelection();
	if (sel < 0)
		return;
	MyGLCanvas *pCanvas = CanvasOfPage(m_pCtrl->GetPage(sel));
	if (!pCanvas)
		return;

	auto it = m_paramByCanvas.find(pCanvas);
	if (it == m_paramByCanvas.end())
		return;

	const wxString name(it->second->GetName());

	Mesh *pNewMesh = it->second->TakeMesh();
	if (!pNewMesh)
	{
		Log(wxString::Format(_T("%s regenerated in %.1f ms"), name, regenMs));
		return;  // param object does not produce a mesh (e.g. Menger sponge)
	}

	const unsigned int nf = pNewMesh->GetNFaces();
	const unsigned int nv = pNewMesh->GetNVertices();

	auto *pNewVMeshes = new VMeshes();
	pNewVMeshes->AddMesh(pNewMesh);
	// PAS de SetVMeshes ici : il normalise (recentre et remet a l echelle) et
	// recadre la camera. A chaque cran de curseur la forme sauterait sous la souris,
	// et un parametre qui change sa taille n aurait aucun effet visible.
	pCanvas->UpdateGeometryKeepingView(pNewVMeshes);

	// The mesh was rebuilt: any curvature colouring is gone and its tensors no
	// longer apply. Drop the curvature state and reset the panel for this tab
	// (it is the active one).
	auto itCurvature = m_curvatureByCanvas.find(pCanvas);
	if (itCurvature != m_curvatureByCanvas.end())
	{
		// The visualization goes off with the state, so hand the view back the
		// shading mode it had before it, under the same rule as the checkbox.
		RestoreShadingAfterCurvature(pCanvas, itCurvature->second);
		m_curvatureByCanvas.erase(itCurvature);
		if (m_pCurvaturePanel)
		{
			m_pCurvaturePanel->SetSelection(TENSOR_TAUBIN, CurvatureType::Mean);
			m_pCurvaturePanel->SetEnabled(false);
		}
	}

	Log(wxString::Format(_T("%s regenerated in %.1f ms (%u faces, %u vertices)"),
	                     name, regenMs, nf, nv));
}

//
// File > Settings: edit the operations applied to a model on import. The
// new settings take effect for subsequently imported models only; models
// already open are left untouched.
//
void MyFrame::OnSettings(wxCommandEvent& WXUNUSED(event))
{
	// Seed the dialog with the current import options and the live notebook
	// appearance options (the "2D Panel" tab).
	PanelSettings panel;
	panel.notebookStyle = m_notebook_style;
	panel.notebookTheme = static_cast<int>(m_notebook_theme);
	panel.lineWidth     = m_lineWidth;
	panel.pointSize     = m_pointSize;
	panel.lineColor     = m_lineColor;
	panel.pointColor    = m_pointColor;
	panel.creaseAngleDeg = m_creaseAngleDeg;

	// The 2D Panel options are applied live as the user edits them; the dialog
	// calls back into ApplyPanelSettings on every change and restores this
	// initial state itself if the user cancels.
	const sinaia::OpenScadSetting openScad = sinaia::LoadOpenScadSetting();
	SettingsDialog dlg(this, m_importSettings, panel,
	                   [this](const PanelSettings& p) { ApplyPanelSettings(p); },
	                   openScad.directory, openScad.note,
	                   [this]() { m_thumbnails->ClearCache(); });
	if (dlg.ShowModal() == wxID_OK)
	{
		m_importSettings = dlg.GetImportSettings();
		const wxString directory = dlg.GetOpenScadDirectory();
		const bool valid = cgmesh::scad::CheckOpenScadDirectory(
			std::filesystem::u8path(directory.utf8_string())) == cgmesh::scad::DirectoryState::Valid;
		sinaia::SaveOpenScadDirectory(directory,
			sinaia::ShouldDeleteLegacyOpenScadSetting(valid, dlg.IsOpenScadDirectoryModified()));
		ApplyPanelSettings(dlg.GetPanelSettings());
	}
}

//
// Apply the notebook appearance options edited in the "2D Panel" tab of the
// Settings dialog: restyle every managed wxAuiNotebook with the chosen flags
// and tab art theme. (FPS overlay and 3D background colour stay in the
// "Options > 3D Panel" menu and are handled by their own live handlers.)
//
void MyFrame::ApplyPanelSettings(const PanelSettings& panel)
{
	m_notebook_style = panel.notebookStyle;
	m_notebook_theme = panel.notebookTheme;

	// 3D view line/point size: remember as the app default and push to every
	// open canvas (new tabs pick it up via OnNotebookPageChanged).
	m_lineWidth = panel.lineWidth;
	m_pointSize = panel.pointSize;
	m_lineColor  = panel.lineColor;
	m_pointColor = panel.pointColor;
	m_creaseAngleDeg = panel.creaseAngleDeg;
	if (m_pCtrl)
	{
		for (size_t i = 0, n = m_pCtrl->GetPageCount(); i < n; ++i)
		{
			MyGLCanvas* pCanvas = CanvasOfPage(m_pCtrl->GetPage(i));
			if (pCanvas)
			{
				pCanvas->SetLineWidth(m_lineWidth);
				pCanvas->SetPointSize(m_pointSize);
				pCanvas->SetLineColor (m_lineColor.Red()   / 255.0f,
				                       m_lineColor.Green() / 255.0f,
				                       m_lineColor.Blue()  / 255.0f);
				pCanvas->SetPointColor(m_pointColor.Red()   / 255.0f,
				                       m_pointColor.Green() / 255.0f,
				                       m_pointColor.Blue()  / 255.0f);
				pCanvas->SetCreaseAngle(m_creaseAngleDeg);
			}
		}
	}

	wxAuiPaneInfoArray& all_panes = m_mgr.GetAllPanes();
	for (size_t i = 0, count = all_panes.GetCount(); i < count; ++i)
	{
		wxAuiPaneInfo& pane = all_panes.Item(i);
		if (pane.window->IsKindOf(CLASSINFO(wxAuiNotebook)))
		{
			wxAuiNotebook* nb = (wxAuiNotebook*)pane.window;
			nb->SetArtProvider(m_notebook_theme == 1
			                       ? static_cast<wxAuiTabArt*>(new wxAuiSimpleTabArt)
			                       : static_cast<wxAuiTabArt*>(new wxAuiDefaultTabArt));
			nb->SetWindowStyleFlag(m_notebook_style);
			nb->Refresh();
		}
	}
}

//
//
//
void MyFrame::On3DFrame(wxCommandEvent& WXUNUSED(event))
{
	*m_pWndLogging << _T("Frame\n");
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
	if (pGLCanvas)
	{
		pGLCanvas->ChangeRepere ();
		pGLCanvas->Refresh ();

		wxAuiToolBarItem *p = m_pToolBar2->FindTool(ID_3D_FRAME);
		bool b = pGLCanvas->GetRepere ();
		p->SetSticky (b);
	}
}

//
//
//
void MyFrame::On3DGrid(wxCommandEvent& WXUNUSED(event))
{
	*m_pWndLogging << _T("Grid\n");
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
	if (pGLCanvas)
	{
		pGLCanvas->ChangeGrid ();
		pGLCanvas->Refresh ();

		wxAuiToolBarItem *p = m_pToolBar2->FindTool(ID_3D_GRID);
		bool b = pGLCanvas->GetGrid ();
		p->SetSticky (b);
	}
}

//
// BASE DE COUPE. Comme le repere et la grille, l'etat appartient a la VUE et non
// a la fenetre : deux onglets peuvent montrer le meme fichier, l'un pose sur le
// tapis et l'autre nu.
//
// La bascule est servie par DEUX presentations -- le bouton de la barre d'outils
// et Options > 3D Panel > Base de coupe -- donc les deux sont remises a jour ici.
// Sans cela, actionner l'une laisserait l'autre mentir sur l'etat reel.
//
void MyFrame::On3DCuttingMat(wxCommandEvent& WXUNUSED(event))
{
	if (MyGLCanvas *pGLCanvas = GetActiveCanvas ())
		SetCuttingMat (!pGLCanvas->GetCuttingMat ());
}

void MyFrame::SetCuttingMat(bool on)
{
	MyGLCanvas *pGLCanvas = GetActiveCanvas ();
	if (!pGLCanvas)
		return;

	if (pGLCanvas->GetCuttingMat () != on)
	{
		pGLCanvas->ChangeCuttingMat ();
		pGLCanvas->Refresh ();
	}

	if (wxAuiToolBarItem *p = m_pToolBar2->FindTool(ID_3D_CUTTING_MAT))
		p->SetSticky (on);
	if (wxMenuBar *mb = GetMenuBar ())
		if (wxMenuItem *mi = mb->FindItem(ID_3D_CUTTING_MAT))
			mi->Check (on);
}

// Le selecteur de la barre d'outils annonce le mode de la VUE designee. Tout
// code qui pose un mode d'ombrage passe par ici : sans cela la barre affiche un
// mode pendant que la vue en rend un autre, et le prochain clic part d'une
// valeur fausse.
void MyFrame::SyncShadingChoice(MyGLCanvas* pCanvas)
{
	if (m_pShadingChoice && pCanvas)
		m_pShadingChoice->SetSelection ((int)pCanvas->GetShadingMode ());
}

//
//
//
// MODE D'OMBRAGE. L'indice du choix EST la valeur de l'enumeration : les
// entrees ont ete empilees dans l'ordre de CG_shading_mode, ce qui evite une
// table de correspondance a tenir a jour des deux cotes.
//
// Le mode appartient a la VUE et non a la fenetre : deux onglets peuvent montrer
// le meme modele, l'un texture et l'autre en neutre. C'est aussi ce qui permet
// de comparer sans recharger.
void MyFrame::On3DShading(wxCommandEvent& event)
{
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
	if (!pGLCanvas)
		return;

	const int index = event.GetSelection ();
	if (index < 0 || index >= kShadingModeCount)
		return;

	pGLCanvas->SetShadingMode ((CG_shading_mode)index);
	pGLCanvas->Refresh ();
}

void MyFrame::On3DFill(wxCommandEvent& WXUNUSED(event))
{
	*m_pWndLogging << _T("Fill\n");
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
	if (pGLCanvas)
	{
		pGLCanvas->ChangeFill ();
		pGLCanvas->Refresh ();

		wxAuiToolBarItem *p = m_pToolBar2->FindTool(ID_3D_FILL);
		bool b = pGLCanvas->GetFill ();
		p->SetSticky (b);
	}
}

//
//
//
void MyFrame::On3DWireframe(wxCommandEvent& WXUNUSED(event))
{
	*m_pWndLogging << _T("Wireframe\n");
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
	if (pGLCanvas)
	{
		pGLCanvas->ChangeWireframe ();
		pGLCanvas->Refresh ();

		wxAuiToolBarItem *p = m_pToolBar2->FindTool(ID_3D_WIREFRAME);
		bool b = pGLCanvas->GetWireframe ();
		p->SetSticky (b);
	}
}

//
//
//
void MyFrame::On3DPoint(wxCommandEvent& WXUNUSED(event))
{
	*m_pWndLogging << _T("Point\n");
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
	if (pGLCanvas)
	{
		pGLCanvas->ChangePoint ();
		pGLCanvas->Refresh ();

		wxAuiToolBarItem *p = m_pToolBar2->FindTool(ID_3D_POINT);
		bool b = pGLCanvas->GetPoint ();
		p->SetSticky (b);
	}
}

//
//
//
void MyFrame::On3DWarning(wxCommandEvent& WXUNUSED(event))
{
    *m_pWndLogging << _T("Warning\n");
    MyGLCanvas* pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
    if (pGLCanvas)
    {
        pGLCanvas->ChangeWarning();
        pGLCanvas->Refresh();

        wxAuiToolBarItem* p = m_pToolBar2->FindTool(ID_3D_WARNING);
        bool b = pGLCanvas->GetWarning();
        p->SetSticky(b);
    }
}

void MyFrame::On3DClippingPlane(wxCommandEvent& WXUNUSED(event))
{
    *m_pWndLogging << _T("Clipping plane\n");
    MyGLCanvas* pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
    if (pGLCanvas)
    {
        bool bActive = pGLCanvas->GetClippingPlane();
        pGLCanvas->SetClippingPlane(!bActive);
        pGLCanvas->Refresh();

        wxAuiToolBarItem* p = m_pToolBar2->FindTool(ID_3D_CLIPPING);
        bool b = pGLCanvas->GetClippingPlane();
        p->SetSticky(b);

        if (b)
            pGLCanvas->SetFocus();
    }
}

//
//
//
void MyFrame::On3DSmooth(wxCommandEvent& WXUNUSED(event))
{
	*m_pWndLogging << _T("Smooth\n");
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
	if (pGLCanvas)
	{
		bool bSmooth = pGLCanvas->GetSmooth  ();
		if (bSmooth == true)
			return;

		pGLCanvas->SetSmooth (!bSmooth);
		pGLCanvas->Refresh ();

		wxAuiToolBarItem *pSmooth = m_pToolBar2->FindTool(ID_3D_SMOOTH);
		wxAuiToolBarItem *pFlat = m_pToolBar2->FindTool(ID_3D_FLAT);
		bool b = pGLCanvas->GetSmooth ();
		if (b == true)
		{
			pSmooth->SetSticky (true);
			pFlat->SetSticky (false);
		}
		else
		{
			pSmooth->SetSticky (false);
			pFlat->SetSticky (true);
		}
	}
}

void MyFrame::On3DFlat(wxCommandEvent& WXUNUSED(event))
{
	*m_pWndLogging << _T("Flat\n");
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
	if (pGLCanvas)
	{
		bool bSmooth = pGLCanvas->GetSmooth  ();
		if (bSmooth == false)
			return;

		pGLCanvas->SetSmooth (!bSmooth);
		pGLCanvas->Refresh ();

		wxAuiToolBarItem *pSmooth = m_pToolBar2->FindTool(ID_3D_SMOOTH);
		wxAuiToolBarItem *pFlat = m_pToolBar2->FindTool(ID_3D_FLAT);
		bool b = pGLCanvas->GetSmooth ();
		if (b == true)
		{
			pSmooth->SetSticky (true);
			pFlat->SetSticky (false);
		}
		else
		{
			pSmooth->SetSticky (false);
			pFlat->SetSticky (true);
		}
	}
}

//
// Light
//
void MyFrame::On3DLighting(wxCommandEvent& WXUNUSED(event))
{
	*m_pWndLogging << _T("Lighting\n");
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
	if (pGLCanvas)
	{
		bool bLighting = pGLCanvas->GetLighting ();
		pGLCanvas->SetLighting (!bLighting);
		pGLCanvas->Refresh ();

		wxAuiToolBarItem *p = m_pToolBar2->FindTool(ID_3D_LIGHTING);
		bool b = pGLCanvas->GetLighting ();
		p->SetSticky (b);
	}
}

void MyFrame::OnToggleShowFps(wxCommandEvent& event)
{
	m_bShowFps = event.IsChecked();
	wxStatusBar* sb = GetStatusBar();
	if (sb)
		sb->SetStatusText(m_bShowFps ? wxString(wxT("FPS: --")) : wxString(), 1);

	// Force a repaint so the next OnPaint kicks the counter into motion (or
	// clears any leftover text).
	MyGLCanvas* pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
	if (pGLCanvas)
		pGLCanvas->Refresh(false);
}

bool MyFrame::CloseActiveTab()
{
	if (!m_pCtrl) return false;
	const int sel = m_pCtrl->GetSelection();
	if (sel < 0) return false;
	if (MyGLCanvas* canvas = CanvasOfPage(m_pCtrl->GetPage(sel)))
		ForgetCanvasState(canvas);
	return m_pCtrl->DeletePage(sel);
}

int MyFrame::GetTabCount() const
{
	return m_pCtrl ? (int)m_pCtrl->GetPageCount() : 0;
}

int MyFrame::GetActiveTabIndex() const
{
	return m_pCtrl ? m_pCtrl->GetSelection() : -1;
}

bool MyFrame::ActivateTab(int index)
{
	if (!m_pCtrl || index < 0 || index >= (int)m_pCtrl->GetPageCount()) return false;
	m_pCtrl->SetSelection(index);
	return m_pCtrl->GetSelection() == index;
}

MyGLCanvas* MyFrame::GetActiveCanvas()
{
	if (!m_pCtrl) return nullptr;
	const int sel = m_pCtrl->GetSelection();
	if (sel < 0) return nullptr;
	return CanvasOfPage(m_pCtrl->GetPage(sel));
}


//
// Rendering
//
void MyFrame::OnBgColor(wxCommandEvent& WXUNUSED(event))
{
	*m_pWndLogging << _T("Change background color\n");

	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
	if (!pGLCanvas)
		return;

	unsigned char r, g, b;
	pGLCanvas->GetBackgroundColor (&r, &g, &b);
	wxColour colInit (r, g, b);
	wxColour colNew = ::wxGetColourFromUser (this, colInit);
	if (colNew.IsOk ())
	{
		pGLCanvas->SetBackgroundColor (colNew.Red(), colNew.Green(), colNew.Blue());
		pGLCanvas->Refresh();
	}
}

//
// Geometry
//
void MyFrame::UpdateGeometry (void)
{
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
	if (!pGLCanvas)
		return;

	// get the geometry
	Mesh *geometry = nullptr;
	for (int i=0; i<m_nRadioGeometries; i++)
		if (m_pRadioGeometries[i]->GetValue())
		{
			switch (i)
			{
			case 0:
				*m_pWndLogging << _T("Cube\n");

				geometry = CreateCube ();
				break;
			case 1:
				*m_pWndLogging << _T("Sphere\n");
				{
					int nLat = m_pGeometrySphereLat->GetValue ();
					int nLng = m_pGeometrySphereLng->GetValue ();
					geometry = new ParametricSphere (nLat, nLng);
				}
				break;
			case 2:
				*m_pWndLogging << _T("Cylinder\n");
				geometry = nullptr;
				break;
			case 3:
				*m_pWndLogging << _T("Klein bottle\n");
				{
					int ThetaResolution = m_pGeometryKleinBottleTheta->GetValue ();
					int PhiResolution = m_pGeometryKleinBottlePhi->GetValue ();
					geometry= CreateKleinBottle (ThetaResolution, PhiResolution);
				}
				break;
			default:
				break;
			}
			break;
		}
	if (geometry)
	{
		printf ("%d %d\n", geometry->GetNVertices (), geometry->GetNFaces ());
		geometry->ComputeNormals ();
		pGLCanvas->SetMesh (geometry);
	}
}

void MyFrame::OnSelectGeometrySpinEvent (wxSpinEvent & ev)
{
	UpdateGeometry ();
}

void MyFrame::OnSelectGeometry (wxCommandEvent& WXUNUSED(event))
{
	*m_pWndLogging << _T("Select a geometry : ");
	UpdateGeometry ();
}

wxTextCtrl* MyFrame::CreateTextCtrl(const wxString& ctrl_text)
{
    static int n = 0;

    wxString text;
    if (ctrl_text.Length() > 0)
        text = ctrl_text;
    else
        text.Printf(wxT("This is text box %d"), ++n);

    return new wxTextCtrl(this,wxID_ANY, text,
                          wxPoint(0,0), wxSize(150,90),
                          wxNO_BORDER | wxTE_MULTILINE | wxTE_READONLY);
}


wxGrid* MyFrame::CreateGrid()
{
    wxGrid* grid = new wxGrid(this, wxID_ANY,
                              wxPoint(0,0),
                              wxSize(150,250),
                              wxNO_BORDER | wxWANTS_CHARS);
    grid->CreateGrid(50, 20);
    return grid;
}

// Arbres des maillages et des materiaux : wxGenericTreeCtrl et non wxTreeCtrl. Ils ont
// une ligne par maillage, soit des dizaines de milliers pour un modele assemble piece
// par piece, et le controle natif de Windows est QUADRATIQUE a l'insertion comme a la
// suppression : a 20 000 maillages, chaque reconstruction bloque l'interface plus de
// vingt secondes, contre quelques dizaines de millisecondes ici.
wxGenericTreeCtrl* MyFrame::CreateHierarchyMeshesTreeCtrl()
{
    wxGenericTreeCtrl* tree = new wxGenericTreeCtrl(this, wxID_ANY,
                                      wxPoint(0,0), wxSize(160,250),
                                      wxTR_DEFAULT_STYLE | wxNO_BORDER);

    wxImageList* imglist = new wxImageList(16, 16, true, 2);
    imglist->Add(wxArtProvider::GetBitmap(wxART_FOLDER, wxART_OTHER, wxSize(16,16)));
    imglist->Add(wxArtProvider::GetBitmap(wxART_NORMAL_FILE, wxART_OTHER, wxSize(16,16)));
    tree->AssignImageList(imglist);

    return tree;
}

wxGenericTreeCtrl* MyFrame::CreateHierarchyMaterialsTreeCtrl()
{
    wxGenericTreeCtrl* tree = new wxGenericTreeCtrl(this, wxID_ANY,
                                      wxPoint(0,0), wxSize(160,250),
                                      wxTR_DEFAULT_STYLE | wxNO_BORDER);

    // Les deux premieres images sont FIXES et leurs indices sont utilises tels
    // quels a la construction de l'arbre (cf. kMatIconFolder / kMatIconFile).
    // Les pastilles de couleur sont ajoutees a la suite, a chaque reconstruction.
    wxImageList* imglist = new wxImageList(16, 16, true, 2);
    imglist->Add(wxArtProvider::GetBitmap(wxART_FOLDER, wxART_OTHER, wxSize(16,16)));
    imglist->Add(wxArtProvider::GetBitmap(wxART_NORMAL_FILE, wxART_OTHER, wxSize(16,16)));
    tree->AssignImageList(imglist);

    return tree;
}

wxSizeReportCtrl* MyFrame::CreateSizeReportCtrl(int width, int height)
{
    wxSizeReportCtrl* ctrl = new wxSizeReportCtrl(this, wxID_ANY,
                                   wxDefaultPosition,
                                   wxSize(width, height), &m_mgr);
    return ctrl;
}

wxHtmlWindow* MyFrame::CreateHTMLCtrl(wxWindow* parent)
{
    if (!parent)
        parent = this;

    wxHtmlWindow* ctrl = new wxHtmlWindow(parent, wxID_ANY,
					  wxDefaultPosition,
					  wxSize(400,300));
    ctrl->SetPage(GetIntroText());
    return ctrl;
}

wxAuiNotebook* MyFrame::CreateNotebook(void)
{
   // create the notebook off-window to avoid flicker
   wxSize client_size = GetClientSize();

   m_pCtrl = new wxAuiNotebook(this, ID_NOTEBOOK_MAIN,
                                    wxPoint(client_size.x, client_size.y),
                                    wxSize(430,200),
                                    m_notebook_style);
   m_pCtrl->SetArtProvider(new wxAuiSimpleTabArt);

   m_pGLCanvas = new MyGLCanvas(new ViewPage(m_pCtrl), m_pWndLogging, (int*)MyGLCanvas::GetDefaultAttributes());
   auto pVMeshes = new VMeshes();
   pVMeshes->AddMesh(CreateCube());
   m_pGLCanvas->SetVMeshes(pVMeshes);
   m_pCtrl->AddPage(AttachViewPage(m_pGLCanvas), wxT("cube") );
   UpdatePropertiesGrid();

   return m_pCtrl;
}

wxString MyFrame::GetIntroText()
{
    const char* text =
        "<html><body>"
        "<h3>Welcome to wxAUI</h3>"
        "<br/><b>Overview</b><br/>"
        "<p>wxAUI is an Advanced User Interface library for the wxWidgets toolkit "
        "that allows developers to create high-quality, cross-platform user "
        "interfaces quickly and easily.</p>"
        "<p><b>Features</b></p>"
        "<p>With wxAUI, developers can create application frameworks with:</p>"
        "<ul>"
        "<li>Native, dockable floating frames</li>"
        "<li>Perspective saving and loading</li>"
        "<li>Native toolbars incorporating real-time, &quot;spring-loaded&quot; dragging</li>"
        "<li>Customizable floating/docking behavior</li>"
        "<li>Completely customizable look-and-feel</li>"
        "<li>Optional transparent window effects (while dragging or docking)</li>"
        "<li>Splittable notebook control</li>"
        "</ul>"
        "<p><b>What's new in 0.9.4?</b></p>"
        "<p>wxAUI 0.9.4, which is bundled with wxWidgets, adds the following features:"
        "<ul>"
        "<li>New wxAuiToolBar class, a toolbar control which integrates more "
        "cleanly with wxAuiFrameManager.</li>"
        "<li>Lots of bug fixes</li>"
        "</ul>"
        "<p><b>What's new in 0.9.3?</b></p>"
        "<p>wxAUI 0.9.3, which is now bundled with wxWidgets, adds the following features:"
        "<ul>"
        "<li>New wxAuiNotebook class, a dynamic splittable notebook control</li>"
        "<li>New wxAuiMDI* classes, a tab-based MDI and drop-in replacement for classic MDI</li>"
        "<li>Maximize/Restore buttons implemented</li>"
        "<li>Better hinting with wxGTK</li>"
        "<li>Class rename.  'wxAui' is now the standard class prefix for all wxAUI classes</li>"
        "<li>Lots of bug fixes</li>"
        "</ul>"
        "<p><b>What's new in 0.9.2?</b></p>"
        "<p>The following features/fixes have been added since the last version of wxAUI:</p>"
        "<ul>"
        "<li>Support for wxMac</li>"
        "<li>Updates for wxWidgets 2.6.3</li>"
        "<li>Fix to pass more unused events through</li>"
        "<li>Fix to allow floating windows to receive idle events</li>"
        "<li>Fix for minimizing/maximizing problem with transparent hint pane</li>"
        "<li>Fix to not paint empty hint rectangles</li>"
        "<li>Fix for 64-bit compilation</li>"
        "</ul>"
        "<p><b>What changed in 0.9.1?</b></p>"
        "<p>The following features/fixes were added in wxAUI 0.9.1:</p>"
        "<ul>"
        "<li>Support for MDI frames</li>"
        "<li>Gradient captions option</li>"
        "<li>Active/Inactive panes option</li>"
        "<li>Fix for screen artifacts/paint problems</li>"
        "<li>Fix for hiding/showing floated window problem</li>"
        "<li>Fix for floating pane sizing problem</li>"
        "<li>Fix for drop position problem when dragging around center pane margins</li>"
        "<li>LF-only text file formatting for source code</li>"
        "</ul>"
        "<p>See README.txt for more information.</p>"
        "</body></html>";

    return wxString::FromAscii(text);
}

//
// Smoothing Events
//
void MyFrame::OnButtonSmoothingTaubin(wxCommandEvent& WXUNUSED(event))
{
 	*m_pWndLogging << _T("Smoothing Taubin\n");

	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));

/*
  Mesh_half_edge* pMeshHE = pGLCanvas->GetMesh ();

   MeshAlgoSmoothingTaubin algo;
   algo.Apply (pMeshHE);
*/
	pGLCanvas->Refresh ();
}

void MyFrame::OnButtonSmoothingLaplacian(wxCommandEvent& WXUNUSED(event))
{
 	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
/*
  Mesh_half_edge* pMeshHE = pGLCanvas->GetMesh ();

   MeshAlgoSmoothingLaplacian algo;
   algo.Apply (pMeshHE);
*/
	pGLCanvas->Refresh ();
}

//
// Curvatures Events
//
void MyFrame::OnButtonCurvaturesTaubin (wxCommandEvent& WXUNUSED(event))
{
 	*m_pWndLogging << _T("Smoothing Laplacian\n");
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));

/*
  Mesh_half_edge* pMeshHE = pGLCanvas->GetMesh ();

   MeshAlgoTensorEvaluator algo;
   algo.Init (pMeshHE);
   algo.Evaluate (TENSOR_TAUBIN);
   algo.EvaluateColors (CurvatureType::Gaussian);


   float *pHistogram = nullptr;
   algo.GetCurvaturesHistogram (CurvatureType::Max, 64, &pHistogram);
   for (int i=0; i<64; i++)
		*m_pWndLogging << pHistogram[i] << " ";
	*m_pWndLogging << "\n";
	*/
	pGLCanvas->Refresh ();
}

void MyFrame::OnButtonCurvaturesDesbrun (wxCommandEvent& WXUNUSED(event))
{
 	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
/*
  Mesh_half_edge* pMeshHE = pGLCanvas->GetMesh ();

   MeshAlgoTensorEvaluator algo;
   algo.Init (pMeshHE);
   algo.Evaluate (TENSOR_DESBRUN);
   algo.EvaluateColors (CurvatureType::Mean);
*/
	pGLCanvas->Refresh ();

	   wxPaintDC pdc(this);
///////
/*
#if wxUSE_GRAPHICS_CONTEXT
     wxGCDC gdc( pdc ) ;
    wxDC &dc = m_useContext ? (wxDC&) gdc : (wxDC&) pdc ;
#else
    wxDC &dc = pdc ;
#endif
*/
    wxDC &dc = pdc ;



	PrepareDC(dc);
	//m_owner->PrepareDC(dc);
	dc.Clear();
        dc.SetPen(*wxMEDIUM_GREY_PEN);
        for ( int i = 0; i < 200; i++ )
            dc.DrawLine(0, i*10, i*10, 0);


}

//
// NPR
//
void MyFrame::OnButtonNPRCompute (wxCommandEvent& WXUNUSED(event))
{
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
	//pGLCanvas->NPRCompute ();
}

void MyFrame::OnButtonNPRExport (wxCommandEvent& WXUNUSED(event))
{
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
	//pGLCanvas->ExportNPR ();
}

void MyFrame::OnSlider(wxScrollEvent& event)
{
    wxEventType eventType = event.GetEventType();

    //m_pNPRSliderMinimalAngle->GetValue ();

    //*m_pWndLogging << m_pNPRSliderMinimalAngle->GetValue () << "\n";

	// into the interval [ 0 ; 100 ]
	//int iValue = m_pNPRSliderMinimalAngle->GetValue ();
	
	// convert into the interval [ 0 ; 1 ]
	//float fValue = iValue/100.;

	//MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection ()));
	//pGLCanvas->SetNPRAngleThreshold (fValue);

	//pGLCanvas->Refresh ();
}

//
// Treatments
//
void MyFrame::OnUpdateUITreatmentMakeTriangles(wxUpdateUIEvent& event)
{
	if (!m_pCtrl || m_pCtrl->GetSelection() < 0)
	{
		event.Enable(false);
		return;
	}
	MyGLCanvas* pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
	if (!pGLCanvas)
	{
		event.Enable(false);
		return;
	}
	// Cible ambigue (plusieurs fichiers, aucun selectionne) : l'entree reste ACTIVE
	// pour que le clic produise le message qui dit quoi faire -- une entree grisee
	// n'expliquerait rien.
	if (pGLCanvas->IsTargetAmbiguous())
	{
		event.Enable(true);
		return;
	}

	VMeshes* pVMeshes = pGLCanvas->GetTargetMeshes();
	if (!pVMeshes || pVMeshes->GetNMeshes() == 0)
	{
		event.Enable(false);
		return;
	}
	// Grey the entry when there's nothing left to triangulate.
	event.Enable(!pVMeshes->IsTriangleMesh());
}

void MyFrame::OnTreatmentMakeTriangles(wxCommandEvent& WXUNUSED(event))
{
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
	if (!pGLCanvas)
		return;

	VMeshes* pVMeshes = TargetMeshesOrLog(pGLCanvas, _T("Make triangles"));
	if (!pVMeshes)
		return;

	for (auto& pMesh : pVMeshes->GetMeshes())
	{
		const auto nFacesBefore = pMesh->GetNFaces();
		pMesh->Triangulate();
		const auto nFacesAfter  = pMesh->GetNFaces();

		*m_pWndLogging << wxString::Format(_T("Make triangles: %u -> %u faces\n"),
		                                    nFacesBefore, nFacesAfter);
	}

	pGLCanvas->UpdateTopologicIssues();
	pGLCanvas->Refresh();
	UpdatePropertiesGrid();
}

void MyFrame::OnTreatmentMergeVertices(wxCommandEvent& WXUNUSED(event))
{
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
	if (!pGLCanvas)
		return;

	VMeshes* pVMeshes = TargetMeshesOrLog(pGLCanvas, _T("Merge vertices"));
	if (!pVMeshes)
		return;

	for (auto& pMesh : pVMeshes->GetMeshes())
	{
		auto nVerticesBefore = pMesh->GetNVertices();
		pMesh->MergeVertices();
		auto nVerticesAfter = pMesh->GetNVertices();

		pMesh->ComputeNormals();

		*m_pWndLogging << wxString::Format(_T("Merge vertices: %u -> %u\n"), nVerticesBefore, nVerticesAfter);
	}

	pGLCanvas->UpdateTopologicIssues();
	pGLCanvas->Refresh();
	UpdatePropertiesGrid();
}

// Repair : Mesh::Repair (soudure, faces degenerees et en double, separation
// des aretes et sommets non manifold) sur chaque maillage du modele cible. Le
// journal donne les sommets et aretes non manifold avant (sommets confondus
// reunis) et apres (par indices, comme Model information).
void MyFrame::OnTreatmentRepair(wxCommandEvent& WXUNUSED(event))
{
	wxString message;
	RepairTargetMeshes(message);
}

bool MyFrame::RepairTargetMeshes(wxString& message)
{
	MyGLCanvas *pGLCanvas = GetActiveCanvas();
	if (!pGLCanvas)
	{
		message = _T("no view");
		return false;
	}

	VMeshes* pVMeshes = TargetMeshesOrLog(pGLCanvas, _T("Repair"));
	if (!pVMeshes)
	{
		message = pGLCanvas->IsTargetAmbiguous() ? _T("ambiguous target, select a model")
		                                         : _T("no model");
		return false;
	}

	wxBusyCursor busy;
	const auto t0 = std::chrono::steady_clock::now();

	std::size_t meshes = 0;
	unsigned long long vBefore = 0, vAfter = 0, fBefore = 0, fAfter = 0, degenerate = 0, duplicate = 0, opposed = 0;
	unsigned long long nmvBefore = 0, nmeBefore = 0, nmvAfter = 0, nmeAfter = 0, edgesSplit = 0, verticesSplit = 0, added = 0;
	for (auto& pMesh : pVMeshes->GetMeshes())
	{
		if (!pMesh || pMesh->GetNFaces() == 0)
			continue;
		const Mesh::RepairStats st = pMesh->Repair();
		pMesh->ComputeNormals();

		++meshes;
		vBefore += st.verticesBefore; vAfter += st.verticesAfter;
		fBefore += st.facesBefore;    fAfter += st.facesAfter;
		degenerate += st.degenerateFaces;
		duplicate  += st.duplicateFaces;
		opposed    += st.opposedFacePairs;
		nmvBefore += st.nonManifoldVerticesBefore; nmeBefore += st.nonManifoldEdgesBefore;
		nmvAfter  += st.nonManifoldVerticesAfter;  nmeAfter  += st.nonManifoldEdgesAfter;
		edgesSplit += st.nonManifoldEdgesSplit; verticesSplit += st.nonManifoldVerticesSplit;
		added += st.verticesAddedBySplit;
	}

	const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
	*m_pWndLogging << wxString::Format(
		_T("Repair (%zu mesh%s, %.2f s): vertices %llu -> %llu, faces %llu -> %llu "
		   "(%llu degenerate, %llu duplicate, %llu opposed pairs removed)\n"),
		meshes, meshes > 1 ? _T("es") : _T(""), seconds, vBefore, vAfter, fBefore, fAfter, degenerate, duplicate, opposed);
	*m_pWndLogging << wxString::Format(
		_T("Repair: split %llu non-manifold edges and %llu non-manifold vertices (%llu vertices added)\n"),
		edgesSplit, verticesSplit, added);
	*m_pWndLogging << wxString::Format(
		_T("Repair: non-manifold vertices %llu -> %llu, non-manifold edges %llu -> %llu\n"),
		nmvBefore, nmvAfter, nmeBefore, nmeAfter);
	message = wxString::Format(
		_T("faces %llu -> %llu (%llu degenerate, %llu duplicate), split %llu edges / %llu vertices (+%llu), "
		   "non-manifold vertices %llu -> %llu, edges %llu -> %llu"),
		fBefore, fAfter, degenerate, duplicate, edgesSplit, verticesSplit, added, nmvBefore, nmvAfter, nmeBefore, nmeAfter);

	pGLCanvas->UpdateTopologicIssues();
	pGLCanvas->Refresh();
	UpdatePropertiesGrid();
	return true;
}

void MyFrame::OnTreatmentSplitComponents(wxCommandEvent& WXUNUSED(event))
{
	wxString message;
	SplitTargetComponents(message);
}

bool MyFrame::SplitTargetComponents(wxString& message)
{
	MyGLCanvas *pGLCanvas = GetActiveCanvas();
	if (!pGLCanvas)
	{
		message = _T("no view");
		return false;
	}

	// Meme regle de cible que les autres traitements (cf. TargetMeshesOrLog).
	if (!TargetMeshesOrLog(pGLCanvas, _T("Split components")))
	{
		message = pGLCanvas->IsTargetAmbiguous() ? _T("ambiguous target, select a model")
		                                         : _T("no model");
		return false;
	}
	Model* mdl = pGLCanvas->GetTargetModel();

	// Garde-fou : au-dela, chaque piece devient un maillage a rendre ; un STL non
	// soude en donnerait un par triangle.
	constexpr std::size_t kMaxParts = 10000;
	const std::size_t before = mdl->m_meshes.GetNMeshes();
	wxString error;
	const long after = pGLCanvas->SplitModelComponents(mdl, kMaxParts, error);
	if (after < 0)
	{
		message = _T("refused, ") + error;
		*m_pWndLogging << _T("Split components: ") << message << _T("\n");
		return false;
	}

	message = wxString::Format(_T("%zu -> %ld meshes"), before, after);
	*m_pWndLogging << _T("Split components: ") << message << _T("\n");
	OnSceneChanged();
	return true;
}

void MyFrame::OnTreatmentNormalize(wxCommandEvent& WXUNUSED(event))
{
	NormalizeActiveModel();
}

int MyFrame::SetScreenSpaceAOForAllViews(bool enabled)
{
	m_ssaoEnabled = enabled;
	int refused = 0;
	if (m_pCtrl)
		for (size_t i = 0, n = m_pCtrl->GetPageCount(); i < n; ++i)
			if (MyGLCanvas* canvas = CanvasOfPage(m_pCtrl->GetPage(i)))
				if (canvas->SetScreenSpaceAOEnabled(enabled) != MyGLCanvas::SsaoSwitch::Ok)
					++refused;
	if (refused)
		*m_pWndLogging << wxString::Format(
			_T("Screen-space ambient occlusion: refused by %d view(s) (see 'ssao status')\n"), refused);
	return refused;
}

int MyFrame::SetScreenSpaceAOResolutionForAllViews(cgre::SsaoResolution resolution)
{
	m_ssaoParams.resolution = resolution;
	int refused = 0;
	if (m_pCtrl)
		for (size_t i = 0, n = m_pCtrl->GetPageCount(); i < n; ++i)
			if (MyGLCanvas* canvas = CanvasOfPage(m_pCtrl->GetPage(i)))
			{
				cgre::SsaoParams p = canvas->GetScreenSpaceAOParams();
				p.resolution = resolution;
				if (!canvas->SetScreenSpaceAOParams(p))
					++refused;
			}
	if (refused)
		*m_pWndLogging << wxString::Format(
			_T("Screen-space ambient occlusion: resolution refused by %d view(s)\n"), refused);
	return refused;
}

// Options > 3D Panel > Ambient occlusion : n'allume ou n'eteint que l'AO
// ecran, dans toutes les vues ouvertes et pour les onglets neufs ; la
// resolution, le rayon et l'intensite restent ceux du reglage global et de
// chaque vue.
void MyFrame::OnAmbientOcclusionMenu(wxCommandEvent& event)
{
	SetScreenSpaceAOForAllViews(event.IsChecked());
}

// La case suit le reglage global, que `ssao global on|off` change aussi ;
// `ssao on|off` n'agit que sur la vue active, sans toucher au reglage global.
void MyFrame::OnUpdateUIAmbientOcclusion(wxUpdateUIEvent& event)
{
	event.Check(m_ssaoEnabled);
}

void MyFrame::NormalizeActiveModel()
{
	MyGLCanvas *pGLCanvas = GetActiveCanvas();
	if (!pGLCanvas)
		return;

	// Normalize porte sur la VUE ENTIERE, pas sur un fichier : une seule
	// transformation pour tous les maillages (voir ApplyNormalization), sinon les
	// fichiers seraient ramenes a la meme taille et empiles a l'origine. La garde
	// est donc celle de la scene, et non celle d'une cible.
	VModels* scene = pGLCanvas->GetVModels();
	if (!scene || scene->GetNModels() == 0)
		return;

	pGLCanvas->ApplyNormalization(true);

	pGLCanvas->Refresh();
	UpdatePropertiesGrid();
	*m_pWndLogging << _T("Model normalized\n");
}

void MyFrame::OnTreatmentSmoothingTaubin(wxCommandEvent& WXUNUSED(event))
{
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
	if (!pGLCanvas)
		return;

	VMeshes* pVMeshes = TargetMeshesOrLog(pGLCanvas, _T("Smoothing Taubin"));
	if (!pVMeshes)
		return;

	MeshAlgoSmoothingTaubin algo;
	for (auto& pMesh : pVMeshes->GetMeshes())
	{
		Mesh_half_edge *pMeshHE = MeshDataManager::GetInstance().GetHalfEdge(pMesh);
		algo.Apply(pMeshHE);

		// Copy smoothed vertices back
		for (unsigned int i = 0; i < pMesh->GetNVertices (); i++)
		{
			pMesh->SetVertexComponent (i, 0, pMeshHE->m_pMesh->GetVertices ()[3 * i]);
			pMesh->SetVertexComponent (i, 1, pMeshHE->m_pMesh->GetVertices ()[3 * i + 1]);
			pMesh->SetVertexComponent (i, 2, pMeshHE->m_pMesh->GetVertices ()[3 * i + 2]);
		}
		pMesh->ComputeNormals();
		pMesh->IncrementRevision();
	}

	pGLCanvas->Refresh();
	*m_pWndLogging << _T("Smoothing Taubin applied\n");
}

void MyFrame::OnTreatmentSmoothingLaplacian(wxCommandEvent& WXUNUSED(event))
{
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
	if (!pGLCanvas)
		return;

	VMeshes* pVMeshes = TargetMeshesOrLog(pGLCanvas, _T("Smoothing Laplacian"));
	if (!pVMeshes)
		return;

	MeshAlgoSmoothingLaplacian algo;
	for (auto& pMesh : pVMeshes->GetMeshes())
	{
		Mesh_half_edge *pMeshHE = MeshDataManager::GetInstance().GetHalfEdge(pMesh);
		algo.Apply(pMeshHE);

		// Copy smoothed vertices back
		for (unsigned int i = 0; i < pMesh->GetNVertices (); i++)
		{
			pMesh->SetVertexComponent (i, 0, pMeshHE->m_pMesh->GetVertices ()[3 * i]);
			pMesh->SetVertexComponent (i, 1, pMeshHE->m_pMesh->GetVertices ()[3 * i + 1]);
			pMesh->SetVertexComponent (i, 2, pMeshHE->m_pMesh->GetVertices ()[3 * i + 2]);
		}
		pMesh->ComputeNormals();
		pMesh->IncrementRevision();
	}

	pGLCanvas->Refresh();
	*m_pWndLogging << _T("Smoothing Laplacian applied\n");
}

//
// Replace pMesh's vertices and faces with the subdivided result stored in pNewMesh.
// Used by the three subdivision handlers below : after the algorithm runs on the
// half-edge mesh, we must copy back BOTH vertices and faces (subdivision changes
// counts and topology) and recompute normals so that the renderer picks up the
// new geometry on the next IncrementRevision().
//
static void ReplaceMeshGeometry (Mesh *pMesh, Mesh *pNewMesh)
{
	// Build flat triangle index list from the new mesh's Face** array.
	std::vector<unsigned int> faces (3 * pNewMesh->GetNFaces ());
	for (unsigned int f = 0; f < pNewMesh->GetNFaces (); ++f)
	{
		faces[3*f+0] = (unsigned int)pNewMesh->FaceAt (f)->GetVertex(0);
		faces[3*f+1] = (unsigned int)pNewMesh->FaceAt (f)->GetVertex(1);
		faces[3*f+2] = (unsigned int)pNewMesh->FaceAt (f)->GetVertex(2);
	}

	pMesh->SetVertices (pNewMesh->GetNVertices (), pNewMesh->GetVertices ().data());
	pMesh->SetFaces (pNewMesh->GetNFaces (), 3, faces.data());
	pMesh->ComputeNormals ();

	// Carry per-vertex appearance attributes when the new mesh provides them
	// vertex-parallel (e.g. attribute-preserving decimation). Colours/UVs are
	// otherwise lost; normals are recomputed above.
	if (pNewMesh->GetVertexColors ().size() == 3u * (size_t)pNewMesh->GetNVertices ())
		pMesh->SetVertexColors (pNewMesh->GetVertexColors ());
	if (pNewMesh->GetTextureCoordinates ().size() == 2u * (size_t)pNewMesh->GetNVertices ())
	{
		pMesh->SetTextureCoordinates (pNewMesh->GetTextureCoordinates (), pNewMesh->GetNTextureCoordinates ());
	}

	pMesh->IncrementRevision ();
}

void MyFrame::OnTreatmentSubdivisionLoop(wxCommandEvent& WXUNUSED(event))
{
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
	if (!pGLCanvas)
		return;

	VMeshes* pVMeshes = TargetMeshesOrLog(pGLCanvas, _T("Subdivision Loop"));
	if (!pVMeshes)
		return;

	MeshAlgoSubdivisionLoop algo;
	algo.SetUseWarrenMask (true);
	for (auto& pMesh : pVMeshes->GetMeshes())
	{
		Mesh_half_edge *pMeshHE = MeshDataManager::GetInstance().GetHalfEdge(pMesh);
		algo.Apply(pMeshHE);
		ReplaceMeshGeometry (pMesh, pMeshHE->m_pMesh);
	}

	pGLCanvas->Refresh();
	*m_pWndLogging << _T("Subdivision Loop (Warren) applied\n");
}

void MyFrame::OnTreatmentSubdivisionKarbacher(wxCommandEvent& WXUNUSED(event))
{
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
	if (!pGLCanvas)
		return;

	VMeshes* pVMeshes = TargetMeshesOrLog(pGLCanvas, _T("Subdivision Karbacher"));
	if (!pVMeshes)
		return;

	MeshAlgoSubdivisionKarbacher algo;
	for (auto& pMesh : pVMeshes->GetMeshes())
	{
		// Karbacher reads vertex normals — make sure they are up-to-date and
		// invalidate the cached half-edge so it picks up the fresh normals.
		pMesh->ComputeNormals ();
		pMesh->IncrementRevision ();

		Mesh_half_edge *pMeshHE = MeshDataManager::GetInstance().GetHalfEdge(pMesh);
		algo.Apply(pMeshHE);
		ReplaceMeshGeometry (pMesh, pMeshHE->m_pMesh);
	}

	pGLCanvas->Refresh();
	*m_pWndLogging << _T("Subdivision Karbacher applied\n");
}

void MyFrame::OnTreatmentSubdivisionSqrt3(wxCommandEvent& WXUNUSED(event))
{
	MyGLCanvas *pGLCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));
	if (!pGLCanvas)
		return;

	VMeshes* pVMeshes = TargetMeshesOrLog(pGLCanvas, _T("Subdivision sqrt(3)"));
	if (!pVMeshes)
		return;

	MeshAlgoSubdivisionSqrt3 algo;
	algo.SetSmoothOriginal (true);
	for (auto& pMesh : pVMeshes->GetMeshes())
	{
		Mesh_half_edge *pMeshHE = MeshDataManager::GetInstance().GetHalfEdge(pMesh);
		algo.Apply(pMeshHE);
		ReplaceMeshGeometry (pMesh, pMeshHE->m_pMesh);
	}

	pGLCanvas->Refresh();
	*m_pWndLogging << _T("Subdivision Sqrt(3) applied\n");
}

// Apply the smoothing method picked in the Treatments > Smoothing tab. Reuses
// the per-method handlers (which read the active canvas and refresh).
void MyFrame::OnTreatmentApplySmoothing(wxCommandEvent& WXUNUSED(event))
{
	wxCommandEvent dummy;
	const int sel = m_pSmoothingMethodCombo ? m_pSmoothingMethodCombo->GetSelection() : 0;
	if (sel == 1) OnTreatmentSmoothingLaplacian(dummy);
	else          OnTreatmentSmoothingTaubin(dummy);
}

// Apply the subdivision method picked in the Treatments > Subdivision tab.
void MyFrame::OnTreatmentApplySubdivision(wxCommandEvent& WXUNUSED(event))
{
	wxCommandEvent dummy;
	const int sel = m_pSubdivisionMethodCombo ? m_pSubdivisionMethodCombo->GetSelection() : 0;
	if (sel == 2)      OnTreatmentSubdivisionSqrt3(dummy);
	else if (sel == 1) OnTreatmentSubdivisionKarbacher(dummy);
	else               OnTreatmentSubdivisionLoop(dummy);
}

// Recompute vertex normals on the active model with the method picked in the
// Treatments > Normals tab, then refresh. Angle-weighted estimators (Thurmer/
// Max) avoid the shading discontinuities of the equal-weight average.
void MyFrame::OnTreatmentApplyNormals(wxCommandEvent& WXUNUSED(event))
{
	MyGLCanvas* pGLCanvas = GetActiveCanvas();
	if (!pGLCanvas)
	{
		*m_pWndLogging << _T("Normals: no active model\n");
		return;
	}
	VMeshes* pVMeshes = TargetMeshesOrLog(pGLCanvas, _T("Normals"));
	if (!pVMeshes)
		return;

	const int sel = m_pNormalsMethodCombo ? m_pNormalsMethodCombo->GetSelection() : 1;
	Normals::MethodId method = Normals::THURMER;
	switch (sel)
	{
		case 0: method = Normals::GOURAUD;  break;
		case 1: method = Normals::THURMER;  break;
		case 2: method = Normals::MAX;      break;
	}

	Normals algo;
	for (auto& pMesh : pVMeshes->GetMeshes())
	{
		if (sel == 0)
		{
			// Equal-weight average: robust on any face topology, no half-edge.
			pMesh->ComputeNormals();
		}
		else
		{
			Mesh_half_edge* pMeshHE = MeshDataManager::GetInstance().GetHalfEdge(pMesh);
			if (!pMeshHE || !pMeshHE->m_pMesh)
				continue;
			algo.EvalOnVertices(pMeshHE, method);
			// Same vertex order/count as pMesh; copy the unit normals back.
			if (pMeshHE->m_pMesh->GetVertexNormals ().size() == pMesh->GetVertexNormals ().size())
				pMesh->SetVertexNormals (pMeshHE->m_pMesh->GetVertexNormals ());
		}
		pMesh->IncrementRevision();
	}

	// Les normales calculees ne se voient qu'avec le seuil d'angle desactive
	// pour ce modele : en ombrage lisse, la vue calcule sinon les siennes.
	if (Model* pModel = pGLCanvas->GetTargetModel())
		pModel->m_meshNormals = true;

	pGLCanvas->Refresh();
	*m_pWndLogging << wxString::Format(_T("Normals recomputed (method %d)\n"), sel);
}

// Open (and raise) the Decimation parameters panel.
void MyFrame::OnTreatmentDecimation(wxCommandEvent& WXUNUSED(event))
{
	wxAuiPaneInfo& pane = m_mgr.GetPane(wxT("Decimation"));
	if (!pane.IsOk())
		return;
	pane.Show(true);
	m_mgr.Update();
}

// Run QEM decimation on the active canvas's meshes with the panel parameters.
void MyFrame::ApplyDecimation(void)
{
	if (!m_pDecimationPanel)
		return;

	MyGLCanvas* pGLCanvas = GetActiveCanvas();
	if (!pGLCanvas)
	{
		*m_pWndLogging << _T("Decimation: no active model\n");
		return;
	}

	VMeshes* pVMeshes = TargetMeshesOrLog(pGLCanvas, _T("Decimation"));
	if (!pVMeshes)
		return;

	// QEM edge-collapse decimation assumes a MANIFOLD mesh. On a non-manifold
	// mesh (typical of welded STLs with overlapping/internal parts) the
	// half-edge edge-pairing is ill-defined and collapses corrupt the
	// connectivity (holes, flipped triangles). Warn before producing garbage.
	size_t nonManifold = 0;
	for (auto& pMesh : pVMeshes->GetMeshes())
		nonManifold += MeshDataManager::GetInstance().GetTopologicIssues(pMesh).nonManifoldEdges.size();
	if (nonManifold > 0)
	{
		wxString msg = wxString::Format(
			_("This model has %zu non-manifold edges.\n\n"
			  "QEM edge-collapse decimation assumes a manifold mesh; on a "
			  "non-manifold one it will likely corrupt the result (holes, "
			  "flipped triangles). Repair/remesh the model to a watertight "
			  "manifold first.\n\nDecimate anyway?"), nonManifold);
		if (wxMessageBox(msg, _("Non-manifold mesh"), wxYES_NO | wxICON_WARNING, this) != wxYES)
		{
			*m_pWndLogging << wxString::Format(_T("Decimation cancelled: mesh has %zu non-manifold edges\n"), nonManifold);
			return;
		}
	}

	const float ratio = m_pDecimationPanel->GetTargetRatio();
	Mesh_half_edge::SimplifyOptions opt;
	opt.preserve_features   = m_pDecimationPanel->GetPreserveFeatures();
	opt.feature_angle_deg   = m_pDecimationPanel->GetFeatureAngleDeg();
	opt.preserve_attributes = m_pDecimationPanel->GetPreserveAttributes();
	opt.attribute_metric    = m_pDecimationPanel->GetAttributeMetric();
	opt.attribute_weight    = m_pDecimationPanel->GetAttributeWeight();
	opt.preserve_uv         = m_pDecimationPanel->GetPreserveUV();
	opt.max_error           = m_pDecimationPanel->GetMaxError();
	opt.exact_error         = m_pDecimationPanel->GetExactError();

	for (auto& pMesh : pVMeshes->GetMeshes())
	{
		const unsigned int facesBefore = pMesh->GetNFaces();

		Mesh_half_edge* pMeshHE = MeshDataManager::GetInstance().GetHalfEdge(pMesh);
		if (!pMeshHE || !pMeshHE->m_pMesh)
			continue;

		// The half-edge copy drops colours/UV; sync the rendered mesh's
		// vertex-parallel attributes so decimation can preserve them. (Same
		// vertex order/count as pMesh at this point.)
		Mesh* src = pMeshHE->m_pMesh;
		if (pMesh->GetVertexColors ().size() == 3u * (size_t)src->GetNVertices ())
			src->SetVertexColors (pMesh->GetVertexColors ());
		if (pMesh->GetTextureCoordinates ().size() == 2u * (size_t)src->GetNVertices ())
		{
			src->SetTextureCoordinates (pMesh->GetTextureCoordinates (), pMesh->GetNTextureCoordinates ());
		}

		pMeshHE->simplify(ratio, opt);
		ReplaceMeshGeometry(pMesh, pMeshHE->m_pMesh);

		*m_pWndLogging << wxString::Format(_T("Decimation: %u -> %u faces\n"),
		                                   facesBefore, pMesh->GetNFaces());
	}

	pGLCanvas->UpdateTopologicIssues();
	pGLCanvas->Refresh();
	UpdatePropertiesGrid();
}

//
// Adaptive docking & curvature visualization
//

//
// Show only the side panes relevant to the active tab. Currently this drives
// the "Parameters" pane, shown iff the active canvas drives a parameterized
// object. The "Curvature" pane is a regular tool window toggled from
// Options > Windows, not a contextual one.
//
void MyFrame::UpdateContextualPanes()
{
	MyGLCanvas* pCanvas = nullptr;
	if (m_pCtrl && m_pCtrl->GetSelection() != wxNOT_FOUND)
		pCanvas = CanvasOfPage(m_pCtrl->GetPage(m_pCtrl->GetSelection()));

	const bool showParams = pCanvas && m_paramByCanvas.count(pCanvas) > 0;

	wxAuiPaneInfo& paramPane = m_mgr.GetPane(wxT("Parameters"));
	if (paramPane.IsOk() && paramPane.IsShown() != showParams)
	{
		paramPane.Show(showParams);
		m_mgr.Update();
	}
}

// Colour each mesh from its stored curvature tensors for `type`. The VBO only
// re-uploads its colour buffer when the mesh revision changes, so bump it;
// the geometry is untouched, so re-stamp the tensors as still valid.
static void colorizeCurvatureMeshes(VMeshes* pVMeshes, CurvatureType type)
{
	for (auto& pMesh : pVMeshes->GetMeshes())
	{
		pMesh->InitVertexColorsFromCurvatures(type);
		pMesh->IncrementRevision();
		pMesh->MarkTensorsComputed();
	}
}

// Put back the vertex colours captured before the curvature map was applied
// (empty vector => the mesh had none, so it renders with its material again).
static void restoreCurvatureColors(VMeshes* pVMeshes, const std::vector<std::vector<float>>& saved)
{
	std::vector<Mesh*>& meshes = pVMeshes->GetMeshes();
	for (size_t i = 0; i < meshes.size(); i++)
	{
		meshes[i]->SetVertexColors ((i < saved.size()) ? saved[i] : std::vector<float>());
		meshes[i]->IncrementRevision();
		meshes[i]->MarkTensorsComputed();
	}
}

//
// (Re)compute the curvature tensor field on the active canvas with `method`,
// store the per-canvas selection, colour the mesh for `type` and reveal the
// Curvature pane. The tensors are computed on a half-edge working copy then
// adopted onto the rendered mesh, so a later type change only re-derives the
// colour (RecolorCurvature) without recomputing the field.
//
void MyFrame::ApplyCurvature(MyGLCanvas* pCanvas, TensorMethodId method, CurvatureType type)
{
	if (!pCanvas)
		return;

	VMeshes* pVMeshes = TargetMeshesOrLog(pCanvas, _T("Curvature"));
	if (!pVMeshes)
		return;

	CurvatureState& state = m_curvatureByCanvas[pCanvas];

	// Snapshot the meshes' colours once, before the curvature map overwrites
	// them, so "Apply visualization" off can restore the original look.
	if (!state.savedValid)
	{
		state.savedColors.clear();
		for (auto& pMesh : pVMeshes->GetMeshes())
			state.savedColors.push_back(pMesh->GetVertexColors ());
		state.savedValid = true;
	}

	// (Re)compute the tensor field and adopt it onto the rendered meshes.
	for (auto& pMesh : pVMeshes->GetMeshes())
	{
		Mesh_half_edge* pMeshHE = MeshDataManager::GetInstance().GetHalfEdge(pMesh);

		MeshAlgoTensorEvaluator algo;
		algo.Init(pMeshHE);
		algo.Evaluate(method);

		// Bring the freshly computed tensors back onto the rendered mesh so
		// the curvature colour can be re-derived per type without recompute.
		pMesh->AdoptTensorsFrom(*pMeshHE->m_pMesh);
	}

	state.method  = method;
	state.type    = type;
	state.enabled = true;

	if (m_pCurvaturePanel)
	{
		m_pCurvaturePanel->SetSelection(method, type);
		m_pCurvaturePanel->SetEnabled(true);
	}

	colorizeCurvatureMeshes(pVMeshes, type);
	pCanvas->Refresh();

	*m_pWndLogging << _T("Curvatures applied\n");
}

//
// Re-derive the per-vertex curvature colour for a different curvature type
// from the tensors already stored on the mesh (no tensor recompute). The type
// is remembered even while the visualization is off, so it applies on re-enable.
//
void MyFrame::RecolorCurvature(MyGLCanvas* pCanvas, CurvatureType type)
{
	if (!pCanvas)
		return;

	auto it = m_curvatureByCanvas.find(pCanvas);
	if (it == m_curvatureByCanvas.end())
		return;  // curvature not active for this tab

	it->second.type = type;

	// Silencieux, contrairement aux traitements : ce n'est pas une commande de
	// l'utilisateur mais la reprise du type courant, rejouee a chaque changement
	// de combo -- journaliser un refus ici noierait le journal.
	VMeshes* pVMeshes = pCanvas->GetTargetMeshes();
	if (!pVMeshes || !it->second.enabled)
		return;  // off: keep the new type but leave the mesh as-is

	colorizeCurvatureMeshes(pVMeshes, type);
	pCanvas->Refresh();
}

//
// Give the view back the shading mode held by `state`, if any. The restore is
// skipped when the view no longer sits in VertexColors: the mode was then
// changed by hand while the map was on, and an explicit user choice outranks
// the mode the visualization had saved. Either way the hold is released.
//
void MyFrame::RestoreShadingAfterCurvature(MyGLCanvas* pCanvas, CurvatureState& state)
{
	if (!pCanvas || !state.savedShadingValid)
		return;

	if (pCanvas->GetShadingMode() == CG_shading_mode::VertexColors)
	{
		pCanvas->SetShadingMode(state.savedShading);
		SyncShadingChoice(pCanvas);
	}
	state.savedShadingValid = false;
}

//
// "Apply visualization" toggle: re-colour from the stored tensors when turned
// on, restore the captured original colours when turned off. The Curvature
// pane stays visible either way so the user can flip it back.
//
void MyFrame::SetCurvatureEnabled(MyGLCanvas* pCanvas, bool enabled)
{
	if (!pCanvas)
		return;

	VMeshes* pVMeshes = TargetMeshesOrLog(pCanvas, _T("Curvature"));
	if (!pVMeshes)
		return;

	CurvatureState& state = m_curvatureByCanvas[pCanvas];

	if (enabled)
	{
		// The curvature map is written into the per-vertex colours, so the view
		// only shows it in VertexColors mode. Capture the mode being replaced on
		// this edge alone: a method change re-enters ApplyCurvature with the
		// visualization already on, and capturing there would save VertexColors
		// over the mode to restore.
		if (!state.savedShadingValid)
		{
			state.savedShading = pCanvas->GetShadingMode();
			state.savedShadingValid = true;
		}
		pCanvas->SetShadingMode(CG_shading_mode::VertexColors);
		SyncShadingChoice(pCanvas);

		// Compute the tensor field (if not already) and colour the mesh for
		// the stored method/type. ApplyCurvature flips state.enabled to true.
		ApplyCurvature(pCanvas, state.method, state.type);
		return;
	}

	state.enabled = false;
	if (state.savedValid)
		restoreCurvatureColors(pVMeshes, state.savedColors);
	RestoreShadingAfterCurvature(pCanvas, state);
	pCanvas->Refresh();
}
