#pragma once

#include "wxSizeReportCtrl.h"
#include "wx/grid.h"
#include "wx/wxhtml.h"
#include "wxOpenGLCanvas.h"
#include "wx/radiobut.h"
#include "wx/spinctrl.h"
#include "wx/listbase.h"
#include "wx/bitmap.h"
#include "wx/weakref.h"
#include <wx/treectrl.h>
#include <wx/generic/treectlg.h>
#include "ShortcutsDialog.h"

#include <map>
#include <memory>
#include <unordered_map>
#include <vector>

#include "../src/cgmesh/DiffParamEvaluator.h"  // TensorMethodId, CurvatureType

class wxPropertyGrid;
class wxGenericDirCtrl;
class ExplorerSync;
class ThumbnailService;
class wxListCtrl;
class wxScrolledWindow;
class wxStaticText;
class PropertyPanel;
struct ExportReport;
class CurvaturePanel;
class DecimationPanel;
class IParameterized;
class MyGLCanvas;

//
//
//
class MyFrame : public wxFrame
{
    enum
    {
        ID_CreateTree = wxID_HIGHEST+1,
        ID_CreateGrid,
        ID_CreateText,
        ID_CreateHTML,
        ID_CreateNotebook,
        ID_CreateSizeReport,
        ID_GridContent,
        ID_TextContent,
        ID_TreeContent,
        ID_HTMLContent,
        ID_NotebookContent,
        ID_SizeReportContent,
        ID_CreatePerspective,
        ID_CopyPerspectiveCode,
        ID_AllowFloating,
        ID_AllowActivePane,
        ID_TransparentHint,
        ID_VenetianBlindsHint,
        ID_RectangleHint,
        ID_NoHint,
        ID_HintFade,
        ID_NoVenetianFade,
        ID_TransparentDrag,
        ID_NoGradient,
        ID_VerticalGradient,
        ID_HorizontalGradient,
        ID_Settings,
        ID_CustomizeToolbar,
        ID_DropDownToolbarItem,
        ID_NotebookNoCloseButton,
        ID_NotebookCloseButton,
        ID_NotebookCloseButtonAll,
        ID_NotebookCloseButtonActive,
        ID_NotebookAllowTabMove,
        ID_NotebookAllowTabExternalMove,
        ID_NotebookAllowTabSplit,
        ID_NotebookWindowList,
        ID_NotebookScrollButtons,
        ID_NotebookTabFixedWidth,
        ID_NotebookArtGloss,
        ID_NotebookArtSimple,
        ID_NotebookAlignTop,
        ID_NotebookAlignBottom,
        
        ID_SampleItem,

        ID_3D_FRAME,
        ID_3D_GRID,
        ID_3D_CUTTING_MAT,
        ID_3D_FILL,
        ID_3D_WIREFRAME,		ID_3D_POINT,
		ID_3D_SMOOTH,
		ID_3D_FLAT,
		ID_3D_LIGHTING,
        ID_3D_CLIPPING,
        ID_3D_SHADING,
        ID_3D_WARNING,
        ID_RENDER_SHOW_FPS,
        ID_VIEW_ROTATION_TRACKBALL,
        ID_VIEW_ROTATION_TURNTABLE,
        ID_VIEW_AMBIENT_OCCLUSION,
        ID_HELP_SHORTCUTS,

	ID_BUTTON_RENDERING_BGCOLOR,

    ID_NOTEBOOK_MAIN,
    ID_PROPERTIESCTRL,
    ID_DIRCTRL,
	ID_FILESCTRL,
	ID_OPENFILESLIST,          // panneau "Models" (wxScrolledWindow)
    ID_FILES_CTX_OPEN,         // menu contextuel du panneau "Files" : un onglet par fichier
    ID_FILES_CTX_ADD,          //   ... ajout à la vue courante
    ID_FILES_CTX_PROPERTIES,   //   ... propriétés du fichier cliqué

    ID_FILES_THUMBNAILS,       // panneau "Files" : bascule liste / vignettes
    ID_FILES_CTX_THUMBNAIL,    //   ... (re)générer la vignette de la sélection
    ID_FILES_REFRESH,          // File > Refresh folders (F5)

    ID_FILE_ADD,               // File > Add... : ajoute des fichiers à la vue courante
    ID_FILE_EXPORT_IMAGE,
    ID_FILE_FAV_TOOLBAR,       // dropdown button (toolbar, between Open and Save)
    ID_FILE_FAV_ADD_CURRENT,
    ID_FILE_FAV_MANAGE,

	ID_GEOMETRY_NEW_TEAPOT,
	ID_GEOMETRY_NEW_PARAM_CUBE,
	ID_GEOMETRY_NEW_PARAM_SPHERE,
	ID_GEOMETRY_NEW_PARAM_CYLINDER,
	ID_GEOMETRY_NEW_PARAM_CONE,
	ID_GEOMETRY_NEW_PARAM_CAPSULE,
	ID_GEOMETRY_NEW_PARAM_TORUS,
	ID_GEOMETRY_NEW_PARAM_SEASHELL,
	ID_GEOMETRY_NEW_PARAM_SEASHELL_VON_SEGGERN,
	ID_GEOMETRY_NEW_PARAM_KLEIN_BOTTLE,
	ID_GEOMETRY_NEW_PARAM_BREATHER,
	ID_GEOMETRY_NEW_PARAM_HYPERBOLIC_PARABOLOID,
	ID_GEOMETRY_NEW_PARAM_MONKEY_SADDLE,
	ID_GEOMETRY_NEW_PARAM_BLOBS,
	ID_GEOMETRY_NEW_PARAM_DROP,
	ID_GEOMETRY_NEW_PARAM_TORUS_KNOT,
	ID_GEOMETRY_NEW_PARAM_CINQUEFOIL_KNOT,
	ID_GEOMETRY_NEW_PARAM_TREFOIL_KNOT,
	ID_GEOMETRY_NEW_PARAM_BORROMEAN_RINGS,
	ID_GEOMETRY_NEW_PARAM_HELICOID,
	ID_GEOMETRY_NEW_PARAM_CORKSCREW,
	ID_GEOMETRY_NEW_PARAM_MOBIUS_STRIP,
	ID_GEOMETRY_NEW_PARAM_RADIAL_WAVE,
	ID_GEOMETRY_NEW_PARAM_GUIMARD,
	ID_GEOMETRY_NEW_PARAM_MENGER_SPONGE,
	ID_GEOMETRY_NEW_PARAM_LSYSTEM,
	ID_GEOMETRY_NEW_PARAM_SVG,
	ID_GEOMETRY_NEW_PARAM_TEXT3D,
	ID_GEOMETRY_NEW_PARAM_IMPLICIT,
	ID_GEOMETRY_CUBE,
	ID_GEOMETRY_SPHERE,
	ID_GEOMETRY_SPHERE_LAT,
	ID_GEOMETRY_SPHERE_LNG,
	ID_GEOMETRY_CYLINDER,
	ID_GEOMETRY_KLEIN_BOTTLE,
	ID_GEOMETRY_KLEIN_BOTTLE_THETA,
	ID_GEOMETRY_KLEIN_BOTTLE_PHI,

		ID_BUTTON_SMOOTHING_TAUBIN,
		ID_BUTTON_SMOOTHING_LAPLACIAN,

		ID_BUTTON_CURVATURES_TAUBIN,
		ID_BUTTON_CURVATURES_DESBRUN,

		ID_BUTTON_NPR_COMPUTE,
		ID_BUTTON_NPR_EXPORT,

	ID_TREATMENT_MAKE_TRIANGLES,
	ID_TREATMENT_MERGE_VERTICES,
	ID_TREATMENT_REPAIR,
	ID_TREATMENT_SPLIT_COMPONENTS,
	ID_TREATMENT_NORMALIZE,
	ID_TREATMENT_SMOOTHING_TAUBIN,
	ID_TREATMENT_SMOOTHING_LAPLACIAN,
	ID_TREATMENT_SUBDIVISION_LOOP,
	ID_TREATMENT_SUBDIVISION_KARBACHER,
	ID_TREATMENT_SUBDIVISION_SQRT3,
	ID_TREATMENT_DECIMATION,
	ID_TREATMENT_NORMALS_APPLY,
	ID_TREATMENT_SMOOTHING_APPLY,
	ID_TREATMENT_SUBDIVISION_APPLY,

	ID_ShowInformation,
	ID_ShowTreatments,
	ID_ShowLogging,
	ID_ShowExplorer,

	// Dynamic range for the File > Favorite Directories entries (one id per
	// favorite). Kept below ID_FirstPerspective so it never overlaps.
	ID_FILE_FAV_BASE,
	ID_FILE_FAV_LAST = ID_FILE_FAV_BASE + 99,

        ID_FirstPerspective = ID_CreatePerspective+1000
    };

public:
    MyFrame(wxWindow* parent,
            wxWindowID id,
            const wxString& title,
            const wxPoint& pos = wxDefaultPosition,
            const wxSize& size = wxDefaultSize,
            long style = wxDEFAULT_FRAME_STYLE | wxSUNKEN_BORDER);

    ~MyFrame() override;

    wxAuiDockArt* GetDockArt();
    void DoUpdate();

    bool IsShowFps() const { return m_bShowFps; }

    // Active 3D canvas of the foreground notebook page, or nullptr if no
    // model is open. Used by the remote console.
    MyGLCanvas* GetActiveCanvas();

    // Enregistre le modele cible de l'onglet courant : corps commun de File >
    // Save As et de la commande `save`. Sans dialogue ; journalise le resultat et
    // les pertes. false : `report.error` dit pourquoi.
    bool SaveActiveModel(const wxString& filename, ExportReport& report);

    // Mode de rotation du bouton gauche choisi dans Options > 3D Panel >
    // Trackballs, persiste sous /View/RotationMode. Chaque canvas le recoit a
    // sa construction ; un changement par le menu l'applique a tous les
    // onglets ouverts. `camera mode` ne modifie que la vue active.
    Ctrackball::RotationMode GetRotationMode() const { return m_rotationMode; }

    // Parametres de l'occlusion ambiante par sommet, communs a toutes les vues.
    // Seule la console les pose (`ao params`) et les emploie (`ao compute`) :
    // l'AO par sommet n'a pas d'entree de menu. Non persistes.
    const VertexAOParams& GetAmbientOcclusionParams() const { return m_aoParams; }
    void SetAmbientOcclusionParams(const VertexAOParams& params) { m_aoParams = params; }

    // AO EN ESPACE ECRAN, reglage global : applique a toutes les vues ouvertes
    // et herite par un onglet neuf. Eteinte au demarrage, pleine resolution
    // (defauts de cgre::SsaoParams). La case Options > 3D Panel > Ambient
    // occlusion n'en pose que l'activation ; `ssao global` pose l'activation
    // et la resolution. Les autres commandes `ssao` agissent vue par vue sans
    // le modifier.
    bool GetScreenSpaceAOEnabled() const { return m_ssaoEnabled; }
    const cgre::SsaoParams& GetScreenSpaceAOParams() const { return m_ssaoParams; }
    // Le reglage est pose, puis applique a toutes les vues ouvertes ; chaque
    // point d'entree ne touche que ce qu'il expose. L'interrupteur allume ou
    // eteint chaque vue sans toucher a ses reglages ; le choix de resolution ne
    // change que la resolution de chaque vue, et garde le rayon et l'intensite
    // poses a la console. Rendent le nombre de vues qui ont refuse.
    int SetScreenSpaceAOForAllViews(bool enabled);
    int SetScreenSpaceAOResolutionForAllViews(cgre::SsaoResolution resolution);

    // ONGLETS, pour la console. CloseActiveTab ferme l'onglet actif avec le
    // meme nettoyage que son bouton de fermeture ; faux s'il n'y en a pas.
    bool CloseActiveTab();
    int  GetTabCount() const;
    int  GetActiveTabIndex() const;
    bool ActivateTab(int index);

    // Load a model file into a new tab. Used by the remote console ('open'):
    // a failure is logged, never shown in a modal box that would stall a script.
    sinaia::ModelLoadResult LoadModelFile(const wxString& filename) { return OpenDocument(filename, false); }

    // Extrude un SVG dans un NOUVEL onglet et branche la geometrie parametree au
    // panneau de proprietes. Point d'entree unique du menu « From SVG » et de la
    // commande `svgextrude` de la console : le dialogue de fichier reste chez
    // l'appelant, de sorte que les deux empruntent exactement le meme chemin.
    // false quand le fichier est illisible ou ne porte aucune forme remplissable.
    //
    // `perShapeMaterials` : un MaterialColor par couleur de remplissage. Faux
    // pour le menu, qui produit une plaque gravee sans couleur propre ; vrai
    // pour `svgextrude`, dont c'est la raison d'etre.
    bool AddSvgExtrusionTab(const wxString& path, bool perShapeMaterials = false);

    // Ajoute un LOT de fichiers à la vue de l'onglet courant (un seul recadrage).
    // false si aucun onglet n'est ouvert ou si la liste est vide : RIEN n'est alors
    // ajouté, et l'appelant reste libre de choisir un autre sort pour ces fichiers.
    bool AddFilesToCurrentView(const wxArrayString& paths);

    // Sort d'un lot de fichiers DÉPOSÉS, quelle que soit la source (panneau "Files"
    // ou explorateur de l'OS) et quelle que soit la zone visée (canvas ou fenêtre) :
    // sans modificateur, un onglet par fichier ; Shift enfoncé, ajout à la vue
    // courante. Publique parce que la cible de dépôt du canvas passe par ici.
    void DropModelFiles(const wxArrayString& paths);

    // BASE DE COUPE de la vue ACTIVE : pose l'etat et remet a jour les DEUX
    // commandes qui l'exposent (bouton de la barre d'outils, case du menu).
    // Publique parce que la console distante doit passer par ici : basculer le
    // canvas directement laisserait les deux commandes annoncer l'inverse.
    void SetCuttingMat(bool on);

    // Normalise le modèle de la vue active : recentre, et amène la plus grande
    // dimension à VMeshes::kNormalizedSize. Publique pour la même raison que
    // SetCuttingMat — la console distante doit passer par ici pour que le panneau
    // « Model information » suive les cotes, qui viennent de changer.
    void NormalizeActiveModel();
    // Treatments > Split components sur le modele CIBLE de l'onglet actif (meme
    // regle de cible que les autres traitements). Journalise le resultat et rend
    // un message d'une ligne ; false si rien n'a ete fait (pas de cible, refus).
    bool SplitTargetComponents(wxString& message);
    // Treatments > Repair sur les maillages du modele CIBLE de l'onglet actif.
    // message : bilan d'une ligne (ou cause du refus) ; le journal recoit le detail.
    bool RepairTargetMeshes(wxString& message);

    // Rafraîchit les panneaux dépendant de la scène (arbre d'info à deux niveaux,
    // panneaux contextuels) — appelé par la cible de glisser-déposer après un ajout.
    void OnSceneChanged();

    // Surligne la ligne du panneau "Models" correspondant au Model survolé dans la
    // vue 3D (index, ou -1 pour aucun). Appelé par le canvas au changement de survol.
    void HighlightModelRow(int index);

    // Rafraîchit "Models" (restyle la sélection) + "Model information", après que le
    // canvas a changé le Model sélectionné (clic sur un modèle dans la vue 3D).
    void RefreshModelSelection() { UpdatePropertiesGrid(); }

    // SÉLECTIONNE le Model d'indice `index` dans la vue active (même indice que le
    // panneau « Models », que `drop N` et que `camera pivot model N`). Publique pour
    // la console distante, qui doit passer par ici : poser MyGLCanvas::SetSelectedModel
    // directement laisserait « Models » et « Model information » sur l'ancienne
    // sélection. false si aucune vue n'est ouverte ou si l'indice est hors bornes.
    bool SelectModelByIndex(std::size_t index);

private:
    wxTextCtrl* CreateTextCtrl(const wxString& text = wxEmptyString);
    wxGrid* CreateGrid();
    wxSizeReportCtrl* CreateSizeReportCtrl(int width = 80, int height = 80);
    wxPoint GetStartPosition();
    wxHtmlWindow* CreateHTMLCtrl(wxWindow* parent = nullptr);

	wxAuiNotebook* CreateNotebook(void);

    wxString GetIntroText();

    void OnDropFiles(wxDropFilesEvent& event);

private:

    void OnEraseBackground(wxEraseEvent& evt);
    void OnSize(wxSizeEvent& evt);

    void OnChangeContentPane(wxCommandEvent& evt);
    void OnDropDownToolbarItem(wxAuiToolBarEvent& evt);
    void OnCreatePerspective(wxCommandEvent& evt);
    void OnCopyPerspectiveCode(wxCommandEvent& evt);
    void OnRestorePerspective(wxCommandEvent& evt);
    void OnCustomizeToolbar(wxCommandEvent& evt);
    void OnAllowNotebookDnD(wxAuiNotebookEvent& evt);
    void OnNotebookPageClose(wxAuiNotebookEvent& evt);
    void OnOpen(wxCommandEvent& evt);
    // File > Add... : sélection multiple, ajoutée à la vue de l'onglet courant.
    void OnAddToView(wxCommandEvent& evt);
    void OnUpdateUIAddToView(wxUpdateUIEvent& evt);
    void OnSave(wxCommandEvent& evt);
    void OnSaveAs(wxCommandEvent& evt);
    void OnExportImage(wxCommandEvent& evt);
    // Favorite directories (toolbar dropdown button between Open and Save).
    void OnFavoritesDropdown(wxAuiToolBarEvent& evt); // dropdown arrow clicked
    void OnFavoritesToolbar(wxCommandEvent& evt);     // button body clicked
    void OnFavoriteChosen(wxCommandEvent& evt);      // a favorite entry was picked
    void OnAddCurrentFavorite(wxCommandEvent& evt);  // "Add current folder..."
    void OnManageFavorites(wxCommandEvent& evt);     // "Manage..."
    void OnNewGeometry(wxCommandEvent& evt);
    void OnNewParameterizedGeometry(wxCommandEvent& evt);
    void OnNewParameterizedSvg(wxCommandEvent& evt);
    void OnNewParameterizedText3D(wxCommandEvent& evt);
    void OnNewParameterizedImplicit(wxCommandEvent& evt);
    void OnParameterChanged();
    void OnSettings(wxCommandEvent& evt);
    void ApplyPanelSettings(const struct PanelSettings& panel);
    void OnExit(wxCommandEvent& evt);
    void OnAbout(wxCommandEvent& evt);
    // Help > Shortcuts : une seule fenêtre à la fois, ramenée devant si elle existe.
    void OnShortcuts(wxCommandEvent& evt);
    void OnTabAlignment(wxCommandEvent &evt);

    void OnDirCtrlSelectionChanged(wxTreeEvent& evt);
    void OnFilesCtrlListItemActivated(wxListEvent& evt);
    // Démarre un glisser de TOUTE la sélection du panneau des fichiers, au format
    // interne SinaiaModelPathFormat (liste de chemins séparés par '\n').
    void OnFilesCtrlBeginDrag(wxListEvent& evt);
    // Menu contextuel du panneau des fichiers : Open / Add to current view agissent
    // sur toute la sélection, Properties sur l'élément cliqué.
    void OnFilesCtrlRightClick(wxListEvent& evt);
    void OnFilesCtxOpen(wxCommandEvent& evt);
    void OnFilesCtxAdd(wxCommandEvent& evt);
    void OnFilesCtxProperties(wxCommandEvent& evt);
    // F5 : relit le panneau des fichiers et les dossiers dépliés de l'Explorer.
    void OnFilesRefresh(wxCommandEvent& evt);
    void OnFilesThumbnails(wxCommandEvent& evt);
    void OnUpdateUIFilesThumbnails(wxUpdateUIEvent& evt);
    void OnFilesCtxThumbnail(wxCommandEvent& evt);
    // Chemins complets des éléments sélectionnés du panneau des fichiers.
    wxArrayString SelectedFilePaths() const;
    // Chemin complet de l'élément `item` du panneau des fichiers (vide si invalide).
    wxString FilePathAt(long item) const;

    void OnNotebookPageChanged(wxAuiNotebookEvent& event);

    void On3DFrame(wxCommandEvent& evt);
    void On3DGrid(wxCommandEvent& evt);
    void On3DCuttingMat(wxCommandEvent& evt);
    void On3DFill(wxCommandEvent& evt);	void On3DWireframe(wxCommandEvent& evt);
	void On3DPoint(wxCommandEvent& evt);
	void On3DSmooth(wxCommandEvent& evt);
	void On3DFlat(wxCommandEvent& evt);
	void On3DLighting(wxCommandEvent& evt);
	void On3DShading(wxCommandEvent& evt);

	void On3DWarning(wxCommandEvent& evt);
	void On3DClippingPlane(wxCommandEvent& evt);

	void OnToggleShowFps(wxCommandEvent& evt);
	void OnRotationModeMenu(wxCommandEvent& evt);
	void OnUpdateUIRotationMode(wxUpdateUIEvent& evt);
	void OnAmbientOcclusionMenu(wxCommandEvent& evt);
	void OnUpdateUIAmbientOcclusion(wxUpdateUIEvent& evt);

	void OnBgColor(wxCommandEvent& evt);
	void UpdateGeometry (void);
	void OnSelectGeometrySpinEvent (wxSpinEvent & ev);
	void OnSelectGeometry(wxCommandEvent& evt);

	void OnButtonSmoothingTaubin(wxCommandEvent& evt);
	void OnButtonSmoothingLaplacian(wxCommandEvent& evt);

	void OnButtonCurvaturesTaubin(wxCommandEvent& evt);
	void OnButtonCurvaturesDesbrun(wxCommandEvent& evt);

	void OnButtonNPRCompute(wxCommandEvent& evt);
	void OnButtonNPRExport(wxCommandEvent& evt);
	void OnSlider(wxScrollEvent& event);

	void OnTreatmentMakeTriangles(wxCommandEvent& evt);
	void OnTreatmentMergeVertices(wxCommandEvent& evt);
	void OnTreatmentRepair(wxCommandEvent& evt);
	void OnTreatmentSplitComponents(wxCommandEvent& evt);
	void OnTreatmentNormalize(wxCommandEvent& evt);
	// Etat par canvas tenu par le cadre, oublie a la fermeture de son onglet.
	void ForgetCanvasState(MyGLCanvas* canvas);
	void OnTreatmentSmoothingTaubin(wxCommandEvent& evt);
	void OnTreatmentSmoothingLaplacian(wxCommandEvent& evt);
	void OnTreatmentSubdivisionLoop(wxCommandEvent& evt);
	void OnTreatmentSubdivisionKarbacher(wxCommandEvent& evt);
	void OnTreatmentSubdivisionSqrt3(wxCommandEvent& evt);
	void OnTreatmentDecimation(wxCommandEvent& evt);
	void OnTreatmentApplyNormals(wxCommandEvent& evt);
	void OnTreatmentApplySmoothing(wxCommandEvent& evt);
	void OnTreatmentApplySubdivision(wxCommandEvent& evt);
	// Run QEM decimation on the active canvas's meshes with the parameters
	// gathered by the Decimation panel, then refresh.
	void ApplyDecimation(void);

    void OnGradient(wxCommandEvent& evt);
    void OnManagerFlag(wxCommandEvent& evt);
    void OnNotebookFlag(wxCommandEvent& evt);
    void OnUpdateUI(wxUpdateUIEvent& evt);
    void OnUpdateUITreatmentMakeTriangles(wxUpdateUIEvent& evt);

    void OnPaneClose(wxAuiManagerEvent& evt);
    void OnShowWindow(wxCommandEvent& evt);

private:
    // interactive : un echec porteur d'un diagnostic (.scad) s'affiche aussi
    // dans une boite de dialogue, en plus du journal.
    // Un .scad en echec n'ouvre pas d'onglet ; les autres formats en ouvrent un
    // meme en echec. Le resultat porte le diagnostic.
    sinaia::ModelLoadResult OpenDocument(const wxString& filename, bool interactive = true);

    // Favorite directories + last-used directory (persisted via wxConfig).
    void BuildFavoritesMenu(wxMenu& menu);           // fill a menu: favorites + Add current/Manage
    void ShowFavoritesPopup();                       // pop that menu under the toolbar dropdown
    void NavigateExplorerTo(const wxString& dir);    // jump the Explorer/Files panes to dir
    void PopulateFilesList(const wxString& dir);     // fill m_filesCtrl from dir (shared helper)
    // Aligne m_filesCtrl sur le contenu de `dir` sans la vider : la sélection et le
    // défilement des fichiers toujours présents sont conservés.
    void RefreshFilesList(const wxString& dir);
    void ApplyFilesViewMode();                       // style et images selon m_filesThumbnails
    void ResetFilesImages();                         // icônes de format seules, sans vignette
    int  FileImage(const wxString& name) const;      // vignette reçue, à défaut icône du format
    // Signale les fichiers affichés au service de vignettes (aucun en mode liste).
    void RequestThumbnails(const wxString& dir, const wxArrayString& names);
    // Rend prioritaires les fichiers visibles, si la vue a défilé ou changé.
    void PrioritizeVisibleThumbnails();
    void OnThumbnailReady(const wxString& path, const std::vector<unsigned char>* pixels);
    void LoadFavorites();                            // m_favorites <- wxConfig /Favorites
    void SaveFavorites();                            // m_favorites -> wxConfig /Favorites
    wxString LoadLastDir();                          // wxConfig /General/LastDir
    void SaveLastDir(const wxString& dir);
    void LoadRotationMode();                         // m_rotationMode <- wxConfig /View/RotationMode
    void SaveRotationMode();                         // m_rotationMode -> wxConfig /View/RotationMode

    void UpdatePropertiesGrid();
    // Peuple le panneau "Models" (une ligne par Model de la vue courante, case = visible).
    void UpdateModelsList();

    // Adaptive docking: show only the side panes relevant to the active tab.
    // The Parameters pane is shown iff the active canvas drives a
    // parameterized object; the Curvature pane is shown iff curvature
    // visualization is active for it. Called on every tab switch and whenever
    // a tab is created, loaded, closed or its visualization changes.
    void UpdateContextualPanes();

    // Make the toolbar shading selector announce the mode of the given view.
    // Any code that changes a canvas shading mode calls this, otherwise the
    // toolbar shows one mode while the view renders another.
    void SyncShadingChoice(MyGLCanvas* pCanvas);

    // Curvature visualization. ApplyCurvature() (re)computes the tensor field
    // for the active canvas with the given method, stores the per-canvas
    // selection, colours the mesh and reveals the Curvature pane.
    // RecolorCurvature() re-derives the colour for a different curvature type
    // from the already-computed tensors (no recompute).
    void ApplyCurvature(MyGLCanvas* pCanvas, TensorMethodId method, CurvatureType type);
    void RecolorCurvature(MyGLCanvas* pCanvas, CurvatureType type);
    // Turn the curvature colour map on/off for the canvas (the "Apply
    // visualization" checkbox): re-colours from the stored tensors and puts the
    // view in CG_shading_mode::VertexColors when on, restores the captured
    // original colours and shading mode when off.
    void SetCurvatureEnabled(MyGLCanvas* pCanvas, bool enabled);

    void Log(const wxString& text) const;

    // Maillages du modèle CIBLE de `canvas` (règle : MyGLCanvas::GetTargetModel), ou
    // nullptr APRÈS avoir journalisé la raison du refus. `operation` nomme la commande
    // qui refuse, pour que la ligne de journal dise à la fois quoi et quoi faire.
    VMeshes* TargetMeshesOrLog(MyGLCanvas* canvas, const wxString& operation);

	int m_nRadioGeometries;
	wxRadioButton **m_pRadioGeometries;
	wxSpinCtrl *m_pGeometrySphereLat, *m_pGeometrySphereLng;
	wxSpinCtrl *m_pGeometryKleinBottleTheta, *m_pGeometryKleinBottlePhi;
    wxCheckBox* m_pClippingPlane;

	wxAuiToolBar* m_pToolBar2;
	// Selecteur de mode d'ombrage, dans la barre d'outils 2. Garde en membre
	// parce qu'il faut le RELIRE : changer d'onglet doit y refleter le mode de
	// la vue qui prend la main, sans quoi il annoncerait celui de la precedente.
	wxChoice* m_pShadingChoice = nullptr;

    wxAuiManager m_mgr;
    wxArrayString m_perspectives;
    wxMenu* m_perspectives_menu;

	wxTextCtrl* m_pWndLogging;

	// Racine du groupe de partage GL. Ce canvas n'est jamais affiche : il ne sert
	// qu'a porter le contexte avec lequel TOUS les MyGLCanvas sont crees en
	// partage (cf. MyGLCanvas::SetSharedContext). Il doit exister avant le
	// premier canvas et survivre a la fermeture de n'importe quel onglet, donc sa
	// duree de vie est celle de la fenetre.
	wxGLCanvas*  m_pGLRootCanvas  = nullptr;
	wxGLContext* m_pGLRootContext = nullptr;

	MyGLCanvas* m_pGLCanvas;

	wxAuiNotebook* m_pCtrl;
	// NPR
	//wxSlider *m_pNPRSliderMinimalAngle;

    long m_notebook_style;
    long m_notebook_theme;

    bool m_bShowFps = false;

    // Voir GetRotationMode. Cle absente ou illisible : le defaut de Ctrackball.
    Ctrackball::RotationMode m_rotationMode = Ctrackball::RotationMode::Trackball;

    // Voir GetAmbientOcclusionParams.
    VertexAOParams m_aoParams;

    // Voir GetScreenSpaceAOEnabled.
    bool             m_ssaoEnabled = false;
    cgre::SsaoParams m_ssaoParams;

    // 3D view appearance edited via the "3D Panel" tab of the Settings dialog,
    // applied to every open canvas and to tabs created afterwards.
    float m_lineWidth = 2.0f;   // wireframe/edge line width (pixels)
    float m_pointSize = 3.0f;   // point size (pixels)
    wxColour m_lineColor  = wxColour(38, 115, 217);  // line ('l') primitive colour
    wxColour m_pointColor = wxColour(230, 51, 51);   // point ('p') primitive colour
    float m_creaseAngleDeg = kDefaultCreaseAngleDeg;   // smooth shading crease angle (degrees)

    // Operations applied to a model on import (edited via File > Settings).
    ImportSettings m_importSettings;

    // Parameterized geometry: the panel shows the params of the object
    // associated with the currently active tab. One entry per tab.
    PropertyPanel* m_pParamPanel = nullptr;
    std::unordered_map<MyGLCanvas*, std::unique_ptr<IParameterized>> m_paramByCanvas;

    // Curvature: the panel lets the user pick the curvature shown on the
    // active tab. One CurvatureState per canvas that has curvature active,
    // remembering the chosen method and curvature type so the right pane and
    // selection are restored when switching back to that tab.
    struct CurvatureState
    {
        TensorMethodId method  = TENSOR_TAUBIN;
        CurvatureType  type    = CurvatureType::Mean;
        bool           enabled = false;  // "Apply visualization" checkbox
        bool           savedValid = false;  // savedColors captured?
        // Shading mode the view had before the map was applied. The map lives
        // in the per-vertex colours, so switching it on forces
        // CG_shading_mode::VertexColors; savedShadingValid tells that a mode
        // is held for restore and guards against capturing VertexColors itself.
        CG_shading_mode savedShading = CG_shading_mode::Materials;
        bool            savedShadingValid = false;
        // Per-mesh vertex colours captured before the curvature map was first
        // applied, restored when the visualization is turned off (parallel to
        // VMeshes::GetMeshes() order at apply time).
        std::vector<std::vector<float>> savedColors;
    };
    // Give the view back the shading mode held by `state` when the curvature
    // visualization goes off, unless another mode has since been picked by hand.
    // Declared here because it takes a CurvatureState.
    void RestoreShadingAfterCurvature(MyGLCanvas* pCanvas, CurvatureState& state);

    CurvaturePanel* m_pCurvaturePanel = nullptr;
    DecimationPanel* m_pDecimationPanel = nullptr;
    std::unordered_map<MyGLCanvas*, CurvatureState> m_curvatureByCanvas;

    //
    wxPropertyGrid* m_propertiesGrid = nullptr;
    wxGenericDirCtrl* m_dcDirectory = nullptr;
    wxListCtrl* m_filesCtrl = nullptr;
    // Suit les changements du disque ; détruit dans ~MyFrame, avant les contrôles.
    std::unique_ptr<ExplorerSync> m_explorerSync;
    std::unique_ptr<ThumbnailService> m_thumbnails;
    wxString m_filesDir;                       // dossier dont la liste montre le contenu
    wxRect   m_filesView;                      // défilement, nombre et taille au dernier appel de Prioritize...
    bool m_filesThumbnails = true;             // wxConfig /Files/Thumbnails
    std::map<wxString, int> m_fileThumbnails;  // nom affiché -> image de la vignette
    long m_filesCtxItem = -1;      // élément sous le clic droit (cible de Properties)

    // Fenêtre Help > Shortcuts, non modale ; remise à nul par sa destruction.
    wxWeakRef<ShortcutsDialog> m_shortcutsDialog;

    // Favorite directories: ordered list mirrored to wxConfig; the toolbar
    // dropdown menu is built on demand from it.
    wxArrayString m_favorites;

    // Panneau "Models" : une ligne par Model de la vue courante = nom + bouton œil
    // (visibilité) + bouton « poser sur la base » + bouton recharger (fichiers
    // seulement) + bouton poubelle. Reconstruit par UpdateModelsList.
    wxScrolledWindow* m_modelsPanel = nullptr;
    std::vector<wxStaticText*> m_modelRowLabels;   // libellés des lignes (surbrillance survol)
    wxBitmapBundle m_iconEye, m_iconEyeOff, m_iconDrop;
    wxBitmap m_iconTrash, m_iconRefresh;
    void BuildModelsIcons();          // dessine les icônes une fois
    void ToggleModelVisibility(int index);    // œil : bascule Model::m_visible
    // Ramene le Model de la ligne sur le plan Z = 0 (cote de depart d'une chaine
    // de fabrication). Sans rapport avec la base de coupe, qui suit le modele.
    void MoveModelRowToZeroLevel(int index);
    void RemoveModelAt(int index);           // poubelle : retire le Model de VModels
    void RefreshModelAt(int index);          // recharge le Model depuis son fichier
    void SelectModelRow(int index);          // clic ligne : sélectionne -> Model information

    wxGenericTreeCtrl* CreateHierarchyMeshesTreeCtrl();
    wxGenericTreeCtrl* m_hierarchyMeshes = nullptr;

    wxGenericTreeCtrl* CreateHierarchyMaterialsTreeCtrl();
    wxGenericTreeCtrl* m_hierarchyMaterials = nullptr;

	// "Information" dock: Properties / Meshes / Materials grouped as tabs.
	wxAuiNotebook* m_pInfoNotebook = nullptr;

	// "Treatments" dock: Smoothing / Subdivision / Normals tabs.
	wxAuiNotebook* m_pTreatmentsNotebook = nullptr;
	wxComboBox* m_pNormalsMethodCombo = nullptr;
	wxComboBox* m_pSmoothingMethodCombo = nullptr;
	wxComboBox* m_pSubdivisionMethodCombo = nullptr;

    DECLARE_EVENT_TABLE()
};
