#pragma once

#include "../src/cgre/gl_wrapper.h"
#include "wx/glcanvas.h"
#include <wx/arrstr.h>
#include <wx/dataobj.h>
#include <chrono>
#include <cstddef>
#include <functional>
#include <list>
#include <vector>
#include "../src/cgre/cgre.h"
#include "../src/cgmesh/vmodels.h"
#include "AmbientOcclusionJob.h"
#include "CuttingMat.h"
#include "ImportSettings.h"
#include "ModelFileLoader.h"


class Mesh;
class BoundingBox;
struct ExportReport;   // export_report.h

// Format de glisser-déposer INTERNE : une LISTE de chemins de modèles issus du
// panneau des fichiers de sinaia, séparés par '\n' (un seul chemin = liste à un
// élément, sans séparateur). Format privé à l'application : producteur
// (MyFrame::OnFilesCtrlBeginDrag) et consommateur (ModelDropTarget) sont les
// seuls à le connaître et doivent rester cohérents.
wxDataFormat SinaiaModelPathFormat();

//
// ref : http://wiki.wxwidgets.org/WxGLCanvas
//
class MyGLCanvas: public wxGLCanvas
{
public:
	static const int* GetDefaultAttributes();

	// CONTEXTE DE PARTAGE UNIQUE.
	//
	// Chaque onglet du notebook est un MyGLCanvas distinct, donc un contexte GL
	// distinct. Sans partage, un identifiant d'objet GL (texture, VBO, et demain
	// programme GLSL) cree dans un onglet est INVALIDE dans les autres : c'est ce
	// qui oblige CuttingMat a instancier son tapis par canvas plutot que de le
	// partager, au prix de 54 Mo de texture dupliques par onglet (voir le
	// commentaire de CuttingMat.h).
	//
	// Le contexte racine est cree une seule fois par MyFrame, AVANT tout canvas,
	// avec le MEME format de pixel que les canvas de rendu -- wglShareLists
	// l'exige. Tous les contextes de canvas sont ensuite crees en partage avec
	// lui, ce qui place textures, tampons, shaders et programmes dans un groupe
	// de partage unique.
	//
	// ATTENTION pour la suite : le groupe de partage couvre les objets de DONNEES
	// (textures, buffers, shaders, programmes, renderbuffers) mais PAS les objets
	// conteneurs -- VAO et FBO restent propres a chaque contexte et devront etre
	// crees par canvas.
	static void         SetSharedContext (wxGLContext* pContext);
	static wxGLContext* GetSharedContext ();

	wxGLContext*	m_context = nullptr;
	wxTextCtrl*		m_CtrlLog = nullptr; // TODO : replace with a lambda
	
	MyGLCanvas(wxWindow *parent, wxTextCtrl* pCtrlLog, int *args = 0);
	~MyGLCanvas() override;
	
	// Remplace la scene par le fichier. L'echec est journalise ; le resultat
	// porte le diagnostic (sortie d'OpenSCAD pour un .scad).
	sinaia::ModelLoadResult LoadModel(const wxString& filename, const ImportSettings& settings = ImportSettings());
	// Ajoute un fichier à la scène COURANTE (nouveau Model) sans remplacer la vue ni
	// renormaliser (repère monde conservé) ; recadre sur la scène. nullptr si échec.
	Model* AppendModel(const wxString& filename);

	// Ajout d'un LOT de fichiers. Le recadrage est fait UNE seule fois, après le
	// dernier ajout : N appels à AppendModel feraient sauter la vue N fois. Tout
	// chemin d'ajout multiple (menu File > Add, dépôt de plusieurs fichiers) passe
	// par ici. Chaque fichier accepté ou refusé produit sa ligne de journal.
	// Renvoie le nombre de fichiers effectivement ajoutés (0 = aucun, la vue n'a
	// alors pas bougé).
	//
	// wxArrayString et non std::vector<wxString> : wxWidgets instancie explicitement
	// std::vector<wxString> en dllimport, ce qui rend inutilisables les membres que
	// la DLL n'exporte pas (construction par intervalle, assign...). wxArrayString
	// est la seule forme de liste de chaînes que ce projet peut manipuler librement.
	std::size_t AppendModels(const wxArrayString& filenames);

	// Recharge un Model depuis son fichier d'origine (Model::m_path), en place.
	// Détache les anciens maillages du renderer, relit le fichier, recalcule
	// normales / BVH / bbox. Recadre la caméra UNIQUEMENT si ce Model est le seul
	// de la scène ; s'il coexiste avec d'autres, la vue courante est préservée.
	// false si m_path est vide, le fichier est introuvable, ou le rechargement échoue.
	bool ReloadModel(Model* mdl);
	// Enregistre les maillages du modele CIBLE ; le format suit l'extension
	// (ExportFormats.h). `report` recoit le motif d'un echec (false : rien n'est
	// cible, ou l'ecriture echoue) et ce que le fichier ecrit ne porte pas.
	bool SaveModel(const wxString& filename, ExportReport& report);

	Mesh* GetMesh(void);
	void  SetMesh(Mesh *pMesh);

	// Scène multi-fichiers (nouveau modèle). Le canvas en est propriétaire.
	VModels* GetVModels(void) { return m_pVModels; }

	// Survol : Model actuellement sous le curseur (nullptr si aucun). Pointeur stable
	// (VModels stocke des unique_ptr). Réinitialisé quand la scène change.
	Model* GetHoveredModel(void) const { return m_hoveredModel; }
	void   ClearHoveredModel(void) { m_hoveredModel = nullptr; }

	// SURBRILLANCE DE SURVOL, desactivable -- reserve R23.
	//
	// Une capture doit etre invariante a la position du curseur. Elle ne l'etait
	// pas : les aretes jaunes de l'AABB survolee ont fait echouer l'appariement
	// R10 sur 6 images de 24 d'une serie de shader-captures, sans que rien
	// n'indique la cause -- l'ecart est une difference d'image comme une autre.
	//
	// C'est le SURVOL LUI-MEME qui est suspendu, et non son seul dessin : le
	// survol synchronise aussi la ligne en surbrillance du panneau des modeles,
	// et un etat d'interface qui continuerait de bouger pendant une capture
	// resterait une variable non controlee.
	bool GetHoverHighlight(void) const { return m_hoverHighlight; }
	void SetHoverHighlight(bool enabled);

	// Sélection : Model dont les propriétés sont affichées dans "Model information"
	// (piloté par un clic dans le panneau "Models"). Pointeur stable ; réinitialisé
	// quand la scène change.
	Model* GetSelectedModel(void) const { return m_selectedModel; }
	void   SetSelectedModel(Model* m) { m_selectedModel = m; }
	// CIBLE des traitements et des commandes qui opèrent sur UN fichier.
	//
	// Règle : un seul Model dans la scène -> c'est lui, sans exiger de sélection ;
	// plusieurs Model -> le Model sélectionné, et nullptr si aucun ne l'est. Aucun
	// repli sur le Model 0 : dans une scène multi-fichiers sans sélection la cible
	// est ambiguë, et l'appelant doit refuser l'opération au lieu d'en désigner une.
	Model*   GetTargetModel(void) const;
	// Maillages de GetTargetModel(), nullptr s'il n'y a pas de cible.
	VMeshes* GetTargetMeshes(void);
	// Vrai quand GetTargetModel() rend nullptr PARCE QUE la scène compte plusieurs
	// Model sans sélection. Distingue ce cas de la scène vide, pour que l'appelant
	// journalise la raison qui dit quoi faire.
	bool     IsTargetAmbiguous(void) const;
	// normalize: when true (default), the meshes are centered and scaled so their
	// largest bbox dimension becomes VMeshes::kNormalizedSize (100 mm = 10 cm, ten
	// squares of the cutting mat). File import passes the user's "Normalisation" import
	// option here; geometry-creation callers keep the default. La scène devient
	// un unique Model qui adopte les maillages de pVMeshes (qui est ensuite détruit).
	void SetVMeshes(VMeshes* pVMeshes, bool normalize = true);

	// Remplace la geometrie en laissant la camera ET les positions intactes : ni
	// normalisation, ni recadrage. Pour la regeneration pendant l edition d un
	// parametre, ou tout deplacement de la forme rendrait le reglage illisible.
	void UpdateGeometryKeepingView(VMeshes* pVMeshes);

	void SetBackgroundColor (unsigned char r, unsigned char g, unsigned char b);
	void GetBackgroundColor (unsigned char *r, unsigned char *g, unsigned char *b);

	void SetLighting (bool bLighting) { prop.light = bLighting; Refresh(false); };
	bool GetLighting (void) { return prop.light; };

	void SetSmooth (bool bSmooth) { m_bSmooth = bSmooth; Refresh(false); };
	bool GetSmooth (void) { return m_bSmooth; };

	// Ombrage lisse : seuil d'angle des normales, en degres ; negatif
	// (kCreaseAngleMeshNormals) pour les normales par sommet des maillages.
	// Un CHANGEMENT de seuil rend la vue au seuil a tous les modeles, y compris
	// ceux que Traitements > Normales avait passes aux normales du maillage.
	void SetCreaseAngle (float deg);
	float GetCreaseAngle (void) const { return prop.crease_angle_deg; };

	// Width (in pixels) of the wireframe / edge lines drawn in the 3D view.
	void SetLineWidth (float w) { prop.linesize = w; Refresh(false); };
	float GetLineWidth (void) { return prop.linesize; };

	// Size (in pixels) of the points drawn in the 3D view (point cloud mode).
	void SetPointSize (float s) { prop.pointsize = s; Refresh(false); };
	float GetPointSize (void) { return prop.pointsize; };

	// Colours (0..1 RGB) of the mesh's line ('l') and point ('p') primitives.
	void SetLineColor (float r, float g, float b)
		{ prop.line_color[0] = r; prop.line_color[1] = g; prop.line_color[2] = b; Refresh(false); };
	void SetPointColor (float r, float g, float b)
		{ prop.point_color[0] = r; prop.point_color[1] = g; prop.point_color[2] = b; Refresh(false); };

	// MODE D'OMBRAGE : d'ou vient la couleur des faces. Un selecteur et non une
	// bascule -- voir CG_shading_mode (cgre/mesh_renderer.h).
	void SetShadingMode (CG_shading_mode mode) { prop.shading = mode; Refresh(false); };
	CG_shading_mode GetShadingMode (void) const { return prop.shading; };

	// ------------------------------------------------------------------
	// Reglages DETERMINISTES de la camera, pour le harnais de captures.
	// ------------------------------------------------------------------
	// Une capture de reference n'a de valeur que si elle est reproductible : il
	// faut pouvoir poser exactement le meme point de vue d'une execution a
	// l'autre, ce que la manipulation a la souris ne permet pas. D'ou ces
	// reglages, pilotables depuis la console distante.
	//
	// Convention de ce harnais : azimut = rotation autour de Y (lacet),
	// elevation = rotation autour de X appliquee ENSUITE (tangage), en degres.
	// C'est une convention Y-up, posee sur un monde Z-up : (0, 0) rend
	// l'IDENTITE, c'est-a-dire une vue a la verticale depuis +Z. Elle ne
	// coincide donc PAS avec l'orientation par defaut de ResetCamera, qui est
	// la vue trois-quarts de Ctrackball::ResetTransformations. Elle introduit du
	// roulis (90 deg a azimut 90, elevation 0) : `camera azel` la garde parce que
	// des mesures de reference en dependent. SetCameraTurntable est la forme
	// Z-up sans roulis.
	void  SetCameraOrientation (float azimuthDeg, float elevationDeg);
	// Platine Z-up, en degres : R = RotationFromTurntable(az, el), la fonction
	// meme du geste platine. Elevation bornee a [-90, 90]. Pivot et distance
	// inchanges.
	void  SetCameraTurntable (float azimuthDeg, float elevationDeg);
	void  SetCameraZoom (float zoom);
	float GetCameraZoom () const;
	void  ResetCamera ();

	// Mode de rotation du bouton gauche (Ctrackball::RotationMode). Passer en
	// platine redresse la vue.
	void  SetRotationMode (Ctrackball::RotationMode mode);
	// Retire le roulis, dans les deux modes (Ctrackball::straighten_horizon).
	void  StraightenHorizon ();
	Ctrackball::RotationMode GetRotationMode () const;

	// PIVOT. C'est un ETAT, pose par ces deux actions explicites et par les
	// cadrages du chargement -- jamais derive au vol. Une bascule de visibilite
	// ne le deplace donc PAS : faire sauter la vue sous l'utilisateur parce
	// qu'il a masque un modele serait une regression, pas un service.
	//
	// SetCameraPivot ne touche pas a la distance (Ctrackball::set_pivot).
	// FrameVisibleScene recadre sur la bbox agregee des modeles visibles, base
	// de coupe exclue.
	bool  SetCameraPivot (float x, float y, float z);
	bool  FrameVisibleScene ();

	// RECENTRER SUR UNE CIBLE. Meme geste que FrameVisibleScene -- pivot au
	// centre de la bbox, distance reglee sur SA demi-diagonale -- mais sur un
	// sous-ensemble de la scene. C'est ce que demande le cas d'usage du
	// multi-fichier (AppendModel) : superposer deux reconstructions pour les
	// comparer, donc amener B au centre puis tourner autour de LUI.
	//
	// Cadrer sur une cible ne retire rien de la plage de profondeur : les plans
	// near/far continuent de couvrir toute la scene visible, sinon cadrer sur B
	// ferait disparaitre A -- exactement ce qu'on cherchait a comparer.
	//
	// false si la cible n'existe pas ou si sa bbox est vide/degeneree ; l'appelant
	// distingue ainsi « rien a cadrer » d'un cadrage effectif.
	bool  FrameModel (Model* mdl);
	bool  FrameModelByIndex (std::size_t index);   // indice dans VModels (panneau "Models")
	bool  FrameSelectedModel ();                   // touche F
	// Cadre sur la BASE DE COUPE, a sa cote courante. Reponse au besoin « je veux
	// revoir ma reference metrique » : le tapis reste hors de la sphere de
	// cadrage (D-7), on le vise explicitement au lieu d'elargir le cadrage de
	// toutes les vues.
	bool  FrameCuttingMat ();

	// PANORAMIQUE scripte, en pixels ecran (origine en haut a gauche, comme les
	// evenements souris). Meme point d'entree que le glisser du bouton du milieu
	// (Ctrackball::pan_screen), au pas brut : le glisser y entre avec le
	// deplacement multiplie par le facteur de ralentissement du geste, ce
	// panoramique scripte sans facteur.
	bool  PanCamera (float dx, float dy);

	// POSER LE PIVOT SUR LE POINT DE SURFACE SOUS UN PIXEL, sans toucher a la
	// distance. C'est le geste Alt + clic gauche (convention Blender / Fusion),
	// et `camera pivot pick PX PY` emprunte CE point d'entree : la commande
	// mesure donc le geste, pas une replique.
	//
	// Un rayon qui ne touche rien LAISSE LE PIVOT EN PLACE. Le remettre a une
	// valeur par defaut ferait sauter la vue sur un clic manque, alors que
	// l'utilisateur n'a rien demande.
	//
	// Un pixel hors du rectangle du viewport est REFUSE ici, et non dans
	// l'appelant : la conversion pixel -> NDC extrapole sans broncher, donc un
	// PX de 10 000 rendrait un rayon parfaitement calcule qui ne correspond a
	// aucun point de l'image. Le refus appartient a la loi, pas a chaque
	// appelant -- sinon la console et la souris divergeraient.
	enum class PivotPickStatus
	{
		Ok,             // pivot pose sur la surface
		NoView,         // pas de camera, ou viewport vide
		OutOfViewport,  // pixel hors du rectangle [0,w] x [0,h] : pivot INCHANGE
		NoHit           // le rayon ne touche aucun modele visible : pivot INCHANGE
	};
	struct PivotPick
	{
		PivotPickStatus status = PivotPickStatus::NoView;
		float  point[3] = { 0.f, 0.f, 0.f };   // point d'impact monde (status Ok)
		float  t        = 0.f;                 // point = origine du rayon + t * direction
		Model* model    = nullptr;             // modele touche (status Ok)
		// Publies dans TOUS les cas : une erreur « hors viewport » qui ne dit pas
		// quelles sont les bornes oblige le script a les redemander ailleurs.
		int    viewportWidth = 0, viewportHeight = 0;
	};
	PivotPick SetPivotFromPixel (float pixelX, float pixelY);

	// ROTATION RALENTIE DE PRES (Ctrackball::begin_left_rotation). Le canvas
	// lance le rayon du CENTRE EXACT de l'image et le pique dans les modeles
	// visibles ; une surface retiree par le plan de coupe actif ne compte pas.
	// A defaut de surface, la boite des modeles visibles (cache de Mesh) sert de
	// secours. Le facteur s et sa source viennent de Ctrackball.
	struct SlowdownProbe
	{
		bool   valid      = false;             // false : pas de camera
		Ctrackball::RotationSlowdown slowdown;
		bool   clippedHit = false;             // surface touchee, retiree par la coupe
		Model* model      = nullptr;           // modele touche (source Surface)
	};
	// Evalue s sur la vue courante, sans rien modifier : `camera slow`.
	SlowdownProbe ProbeRotationSlowdown ();
	static const char* SlowdownSourceName (Ctrackball::SlowdownSource source);

	// GLISSER GAUCHE SCRIPTE : enfoncement au pixel (pressX, pressY), puis le
	// premier temps de OnMouse au franchissement du seuil de clic
	// (BeginLeftRotation, prive), puis `steps` deplacements reguliers jusqu'a
	// (pressX + dx, pressY + dy), arrondis au pixel, puis relachement.
	// `probe`, s'il est fourni, recoit le resultat du premier temps (statut Ok).
	//
	// Refuse, sans rien modifier, tant qu'un bouton de la souris est tenu sur
	// la vue : le relachement simule laisserait le trackball au repos sous un
	// bouton encore enfonce.
	enum class OrbitDragStatus
	{
		Ok,
		NoView,        // pas de camera, ou viewport vide
		ButtonHeld     // un geste souris est en cours
	};
	OrbitDragStatus OrbitDrag (float pressX, float pressY, float dx, float dy, int steps,
	                           SlowdownProbe* probe);

	// ------------------------------------------------------------------
	// INSTRUMENT DE MESURE de la camera
	// ------------------------------------------------------------------
	// Les criteres d'acceptation du chantier caméra s'enoncent en PIXELS (« le
	// pivot reste au centre a +-2 px sur 36 azimuts », « un glisser de H pixels
	// deplace la projection de H pixels »). Les juger sur des images ne refute
	// rien, et le harnais de captures s'est de surcroit revele non reproductible
	// d'un lancement a l'autre. D'ou ces deux lectures chiffrees.
	//
	// Elles se construisent depuis le MODELE de camera (OrbitCamera + viewport)
	// et jamais par glGetFloatv : l'etat GL n'est pas celui de la camera entre
	// un redimensionnement et la peinture suivante, ni apres un Refresh(false)
	// qui planifie sans executer.

	struct CameraInfo
	{
		float pivot[3]       = { 0.f, 0.f, 0.f };
		float eye[3]         = { 0.f, 0.f, 0.f };
		float distance       = 0.f;            // ||oeil - pivot||
		float zNear          = 0.f;            // plans EFFECTIFS de la prochaine image
		float zFar           = 0.f;
		// Sphere de PROFONDEUR : son centre n'est PAS l'origine du monde, et un
		// script qui le supposerait mesurerait faux. Il est donc publie.
		float sceneCenter[3] = { 0.f, 0.f, 0.f };
		float sceneRadius    = 0.f;
		float framingRadius  = 0.f;            // sphere de CADRAGE : borne le dolly
		float fovYDeg        = 0.f;
		int   viewportWidth  = 0;
		int   viewportHeight = 0;
		// Orientation lue dans R par TurntableFromRotation et RollOfRotation, en
		// degres. roll_deg vaut 0 pour un horizon droit.
		Ctrackball::RotationMode rotationMode = Ctrackball::RotationMode::Trackball;
		double azimuthDeg    = 0.0;
		double elevationDeg  = 0.0;
		double rollDeg       = 0.0;
		// Facteur de ralentissement du geste gauche en cours ou du dernier
		// enfoncement gauche (Ctrackball::get_rotation_slowdown).
		float  rotationSlowdown = 1.f;
		// Meme chose pour le panoramique du bouton du milieu
		// (Ctrackball::get_pan_slowdown).
		float  panSlowdown = 1.f;
	};
	bool GetCameraInfo (CameraInfo& info) const;

	// Un point hors du volume de vue n'a pas de projection utilisable : le dire
	// vaut mieux que rendre un couple de pixels arbitraire, qu'un script
	// prendrait pour une mesure.
	enum class ProjectStatus
	{
		Ok,
		OkBeyondFar,      // projete, mais au-dela du plan far : invisible
		NoCamera,
		EmptyViewport,
		BehindEye,        // w <= 0 : le point est derriere l'oeil (ou NaN)
		ClippedByNear     // devant le plan near, donc ecrete
	};

	struct ProjectedPoint
	{
		ProjectStatus status = ProjectStatus::NoCamera;
		// Pixels, origine en HAUT A GAUCHE et y vers le bas : la convention des
		// evenements souris de wx (OnMouse, ScreenToRay). Une mesure comparee a
		// un deplacement de curseur doit se lire dans le meme repere.
		float pixelX = 0.f, pixelY = 0.f;
		float ndcX = 0.f, ndcY = 0.f, ndcZ = 0.f;
		float eyeDepth = 0.f;            // profondeur le long de l'axe de vue
		int   viewportWidth = 0, viewportHeight = 0;
	};
	ProjectedPoint ProjectPoint (const float world[3]) const;

	// DEPROJECTION pixel -> rayon monde : l'operation INVERSE de ProjectPoint,
	// dans la meme convention de pixels (origine en haut a gauche, y vers le
	// bas) et sur la meme source (OrbitCamera + viewport).
	//
	// Le Model touche est rendu avec le rayon : c'est le meme chemin que le
	// survol a la souris, donc un script qui l'interroge mesure le picking reel
	// et non une replique.
	struct PickedRay
	{
		bool   valid = false;             // false : pas de camera, ou viewport vide
		float  origin[3]    = { 0.f, 0.f, 0.f };
		float  direction[3] = { 0.f, 0.f, 0.f };   // normalisee
		Model* model = nullptr;           // premier Model visible touche, ou nullptr
		int    viewportWidth = 0, viewportHeight = 0;
	};
	PickedRay UnprojectPixel (float pixelX, float pixelY);

	void ChangeFill (void);
	bool GetFill (void);

	void ChangeWireframe (void);
	bool GetWireframe (void);

	void ChangePoint(void);
	bool GetPoint(void);

	void ChangeRepere(void);
	bool GetRepere(void);

	void ChangeGrid(void);
	bool GetGrid(void);

	// BASE DE COUPE : tapis quadrille de reference, affiche sous le modele pour
	// lire ses dimensions a vue. Widget du canvas et NON Model de la scene (motifs
	// dans CuttingMat.h). Le tapis est charge paresseusement au premier affichage.
	void ChangeCuttingMat(void);
	bool GetCuttingMat(void);
	// Cote a laquelle la face utile du tapis est posee, recalculee au besoin.
	// Publique pour la console distante, ou elle sert d'oracle : elle doit valoir
	// le minimum Z de la scene visible.
	float GetCuttingMatLevel(void);

	// RAMENE un Model sur le plan Z = 0 : cuit une translation en Z dans ses
	// maillages, de sorte que le minimum Z de sa bbox devienne zero. Le modele est
	// DEPLACE pour de bon (le bouton « recharger » du panneau Models revient au
	// fichier).
	//
	// Cette action n'a rien a voir avec la base de coupe : celle-ci se pose d'elle-
	// meme sur le minimum Z du modele, qui repose donc dessus quoi qu'il arrive.
	// Elle sert a mettre un modele a la cote qu'attend une chaine de FABRICATION --
	// une piece imprimee part de Z = 0, plateau de la machine.
	//
	// Renvoie le deplacement appliqué (0 si le modele reposait deja sur zero, ou
	// s'il est vide).
	float MoveModelToZeroLevel(Model* mdl);

	// Treatments > Split components : remplace chaque maillage du modele par ses
	// composantes connexes (Mesh::SplitConnectedComponents, connexite par aretes),
	// dans l'ordre, a la place du maillage d'origine. Un maillage d'une seule
	// composante est garde tel quel. La geometrie ne bouge pas : ni normalisation
	// ni recadrage.
	//
	// Refuse SANS RIEN CHANGER si un maillage donnerait plus de maxParts pieces --
	// typiquement un STL non soude, ou chaque triangle est une composante (Merge
	// vertices d'abord) ; error dit alors lequel. Renvoie le nombre de maillages
	// du modele apres decoupage, ou -1 en cas de refus.
	long SplitModelComponents(Model* mdl, std::size_t maxParts, wxString& error);

	void SetClippingPlane(bool bActive) { prop.clipping_plane_active = bActive; Refresh(false); NotifyClipChanged(); };
	bool GetClippingPlane (void) { return prop.clipping_plane_active; };
	void SetClippingPlaneZ(float z) { prop.clipping_plane_z = z; Refresh(false); NotifyClipChanged(); };
	float GetClippingPlaneZ (void) const { return prop.clipping_plane_z; };

	// Graduation commune du plan de coupe : la hauteur de la scene visible
	// (GetSceneZRange) en kClipPlaneSteps crans. Le curseur de la ViewPage et les
	// fleches haut / bas avancent du meme cran.
	static constexpr int kClipPlaneSteps = 1000;

	// Ecouteur du plan de coupe (ViewPage : curseur d'elevation). Appele quand le
	// plan est active ou desactive et quand sa cote change, par le bouton, les
	// fleches ou SetClippingPlaneZ.
	void SetClipListener(std::function<void()> listener) { m_clipListener = std::move(listener); };

	// Etendue en Z de la scene VISIBLE (tapis exclu), en coordonnees monde,
	// relue sur les modeles et non sur le dernier cadrage : un append, un drop
	// ou une normalisation la deplacent sans recadrer. false si la scene est
	// vide ou plate en Z.
	bool GetSceneZRange(float& zMin, float& zMax);

	void ApplyNormalization(bool normalize);
	void AdoptScene(VMeshes* pVMeshes);
	void RefreshGeometryState();

	// Transformation de normalisation FIGEE au chargement (centre puis echelle du
	// modele initial). UpdateGeometryKeepingView la reapplique telle quelle a chaque
	// regeneration, au lieu de renormaliser : la forme reste a sa place et a son
	// echelle de depart, donc un parametre qui la deplace ou l agrandit se VOIT.
	bool  m_hasNormalization = false;
	float m_normCenter[3] = { 0.f, 0.f, 0.f };
	float m_normScale = 1.f;

	void ChangeWarning(void);	bool GetWarning(void);

	void ChangeBoundingBox (void);
	bool GetBoundingBox (void);

	unsigned int GetNNonManifoldEdges() const;
	unsigned int GetNBorders() const;

	void UpdateTopologicIssues();

	void ResetProjectionMode();
	// `present` faux : l'image reste dans le tampon arriere, sans SwapBuffers.
	// C'est la forme de SaveScreenshot : apres un echange, le contenu du tampon
	// arriere est indefini (en pratique l'image presentee AVANT), et la capture
	// rendrait l'etat precedent.
	void DrawGL(bool present = true);

	// Save current GL framebuffer (front buffer) to a PNG. Must be called
	// on the wx main thread (uses this canvas' GL context).
	bool SaveScreenshot(const wxString& path);

	// ------------------------------------------------------------------
	// OCCLUSION AMBIANTE PAR SOMMET, calculee en tache de fond
	// ------------------------------------------------------------------
	// Porte sur les maillages de la CIBLE (GetTargetModel), passes ENSEMBLE :
	// chacun occulte les autres. Le calcul travaille sur une copie
	// (AmbientOcclusionJob) ; le resultat est applique sur le fil UI, a tous les
	// maillages ou a aucun, selon sinaia::ApplyAOTargets : le modele doit avoir
	// exactement les memes maillages, chacun a sa revision de depart. Une
	// edition ulterieure perime l'AO (Mesh::IsVertexAmbientOcclusionValid), un
	// rechargement la perd.
	enum class AOStartStatus { Started, Busy, NoTarget, Failed };
	AOStartStatus StartAmbientOcclusion (const VertexAOParams& params);
	// Demande l'arret. Une fois acceptee, aucun resultat de ce calcul n'est
	// applique, meme si le calcul vient de finir et que son rappel est encore en
	// file. false si aucun calcul n'est en cours.
	bool CancelAmbientOcclusion ();
	bool IsAmbientOcclusionRunning () const { return m_aoJob.IsRunning (); }
	// Efface l'AO des maillages de la cible et annule un calcul en cours ; rend
	// le nombre de maillages effaces, -1 sans cible.
	int  ClearAmbientOcclusion ();

	// Bilan du dernier calcul termine, applique ou non.
	struct AOReport
	{
		bool   finished = false;   // faux tant qu'aucun calcul n'a abouti
		AmbientOcclusionJob::Status status = AmbientOcclusionJob::Status::Failed;
		bool   applied  = false;   // faux : annule, en echec, ou scene changee
		const char* reason = "";   // motif quand applied est faux
		unsigned meshes = 0;
		VertexAOParams params;
		double snapshotSeconds = 0.0;
		double computeSeconds  = 0.0;
	};
	const AOReport& GetLastAmbientOcclusionReport () const { return m_aoReport; }

	// ------------------------------------------------------------------
	// OCCLUSION AMBIANTE EN ESPACE ECRAN (cgre::ScreenSpaceAO), propre a ce
	// canvas : sa cible hors ecran contient un FBO, objet du contexte.
	// ------------------------------------------------------------------
	// Pose le contexte de ce canvas. Activer echoue si le contexte n'a pas les
	// FBO de GL 3.0, ou s'il ne peut pas etre rendu courant ; desactiver libere
	// aussitot les cibles, ou les abandonne si le contexte ne peut pas etre
	// rendu courant.
	enum class SsaoSwitch { Ok, Unsupported, NoContext, OffAbandoned };
	SsaoSwitch SetScreenSpaceAOEnabled (bool enabled);
	void SetScreenSpaceAOView (cgre::SsaoView view);
	// Faux, reglages inchanges, si cgre::IsValidSsaoParams refuse.
	bool SetScreenSpaceAOParams (const cgre::SsaoParams& params);
	const cgre::SsaoParams& GetScreenSpaceAOParams () const { return m_ssao.Params (); }
	// INSTRUMENT : AO ecran imposee a la composition (cgre::ScreenSpaceAO::SetForce).
	bool SetScreenSpaceAOForce (float value);
	// Releve le support sur le contexte de ce canvas au premier appel.
	cgre::ScreenSpaceAO::Status GetScreenSpaceAOStatus ();

/*
	Mesh_half_edge* GetMesh (void) { return m_pMesh; };

	void NPRCompute (void);
	void SetSegments (ListNPRSegments &listSegments) { m_listSegments = listSegments; };
	void SetNPRAngleThreshold (float fValue) { m_fNPRAngleThreshold = fValue; };

	void ExportNPR (void);
*/
protected:
	void OnPaint(wxPaintEvent& event);
	void OnSize(wxSizeEvent& event);
	void OnEraseBackground(wxEraseEvent& event);
	void OnMouse(wxMouseEvent& event);
	void OnKeyDown(wxKeyEvent& event);

private:
	void InitGL();

	// PREMIER TEMPS D'UNE ROTATION AU BOUTON GAUCHE, au franchissement du seuil
	// de clic : point d'entree unique du glisser souris et de OrbitDrag. Il fige
	// le facteur de ralentissement du geste ; ni le pivot ni la vue ne bougent.
	SlowdownProbe BeginLeftRotation ();
	// PREMIER TEMPS D'UN PANORAMIQUE AU BOUTON DU MILIEU, au franchissement du
	// seuil de clic : meme scene et meme regle que BeginLeftRotation, le facteur
	// fige est celui du pas de translation (Ctrackball::begin_pan).
	SlowdownProbe BeginPan ();
	// Rayon du centre exact de l'image, pique dans la scene visible.
	Ctrackball::SlowdownScene SlowdownSceneOnViewAxis (bool* clippedHit, Model** model);

	// Un impact par modele visible dont la boite est touchee, dans l'ordre des
	// modeles : la surface la plus proche (BVH) si le modele a des faces,
	// l'entree dans sa boite sinon. Source commune du picking et du
	// ralentissement.
	struct ModelRayImpact
	{
		Model* model   = nullptr;
		float  t       = 0.f;     // distance le long du rayon, dir normalisee
		bool   surface = false;   // false : entree dans la boite d'un modele sans faces
	};
	void ImpactsAlongRay (const float orig[3], const float dir[3], std::vector<ModelRayImpact>& out);

	// Les deux moitiés d'un ajout, séparées pour qu'un lot ne recadre qu'une fois.
	// AppendOneModel charge le fichier et l'insère dans la scène sans TOUCHER à la
	// caméra ni redessiner ; FinishAppendBatch clôt le lot (recadrage, mode
	// d'affichage, rafraîchissement). Un ajout isolé enchaîne les deux.
	Model* AppendOneModel(const wxString& filename);
	void   FinishAppendBatch();

	// Position the camera (pivot, eye distance and clip planes) so the given
	// bounding box fits in view, whatever its native scale/position.
	//
	// `target` est la CIBLE DU CADRAGE, pas forcement la scene : elle peut etre
	// un seul modele (touche F, `camera pivot model N`) ou la base de coupe. La
	// boite que les plans de coupe doivent couvrir est relue ici depuis la scene
	// visible, et non deduite de `target` -- les deux ne coincident que lorsque
	// la cible est la scene entiere.
	void FrameCamera(const BoundingBox& target);

	// PLANS DE COUPE, decouples du CADRAGE. La distance de la camera se regle sur
	// le seul modele (c'est lui qu'on observe), mais les plans near/far doivent
	// couvrir tout ce qui est VISIBLE -- base de coupe comprise, sinon ses coins
	// passent derriere le plan far des qu'un petit modele resserre le cadrage.
	//
	// La base de coupe n'entre dans le calcul que si elle est AFFICHEE : elle
	// elargirait sinon la plage de profondeur de toutes les vues, au detriment de
	// la precision du tampon, pour un objet qu'on ne dessine pas.
	//
	// Les DEUX spheres sortent d'ici, et d'ici seulement. Calculees ensemble a
	// partir de la meme boite, elles ne peuvent pas decrire deux scenes
	// differentes -- ce qu'autoriseraient deux chemins de publication distincts.
	void UpdateSceneSpheres();

	// DEUX BOITES, parce que les deux spheres repondent a deux questions.
	//
	// CADRAGE : la derniere CIBLE visee -- la scene visible, un modele, ou le
	// tapis. Elle donne le pivot, la distance d'oeil, les bornes du dolly et la
	// maille de la grille.
	//
	// PROFONDEUR : la scene VISIBLE entiere, tapis exclu ici (il s'y unit dans
	// UpdateSceneSpheres s'il est affiche). Conservee en boite et non en rayon :
	// l'union avec celle du tapis a besoin des deux coins.
	//
	// Les confondre ferait disparaitre, en cadrant sur B, tout ce qui n'est pas B :
	// les plans near/far se resserreraient sur la seule cible.
	//
	// La bascule du tapis rejoue l'union sans retoucher au cadrage : c'est ce qui
	// garantit qu'afficher ou masquer le tapis ne deplace ni le pivot ni la
	// distance d'oeil.
	float m_framingBoundsMin[3] = { 0.f, 0.f, 0.f };
	float m_framingBoundsMax[3] = { 0.f, 0.f, 0.f };
	bool  m_hasFramingBounds    = false;
	float m_sceneBoundsMin[3] = { 0.f, 0.f, 0.f };
	float m_sceneBoundsMax[3] = { 0.f, 0.f, 0.f };
	bool  m_hasSceneBounds    = false;

	std::function<void()> m_clipListener;
	void NotifyClipChanged() { if (m_clipListener) m_clipListener(); }
	float m_framingRadius     = 0.f;   // sphere de CADRAGE : demi-diagonale autour du pivot

	// NIVEAU DE LA BASE DE COUPE. Sa face utile se pose sur le minimum Z de la
	// scene VISIBLE : le modele repose ainsi toujours dessus sans etre deplace.
	//
	// Le recalcul est declenche par une SIGNATURE de scene -- nombre de Model,
	// drapeaux de visibilite, revisions de geometrie -- et non par des appels
	// d'invalidation semes aux endroits qui modifient la scene. Il y en a une
	// dizaine (chargement, ajout, retrait, rechargement, normalisation,
	// regeneration parametrique, traitements, visibilite, deplacement) et en
	// oublier UN poserait le tapis de travers, sans rien pour le signaler.
	//
	// La revision de geometrie est deja le signal « les sommets ont bouge » du
	// depot : c'est ce que VBOManager surveille pour reteleverser ses tampons.
	void     UpdateCuttingMatLevel();
	uint64_t SceneSignature() const;
	float    m_cuttingMatZ      = 0.f;
	uint64_t m_matLevelSignature = (uint64_t)-1;

	// Construit le rayon monde (origine + direction) passant par le pixel (x,y)
	// depuis OrbitCamera et le viewport -- MEME SOURCE que ProjectPoint, dont
	// c'est l'operation inverse, et non l'etat GL courant. false si le viewport
	// est vide ou s'il n'y a pas de camera.
	//
	// Les pixels sont des FLOTTANTS : la souris n'en produit que des entiers,
	// mais l'aller-retour avec ProjectPoint -- qui rend des fractions de pixel --
	// perdrait sa precision a l'arrondi.
	bool ScreenToRay(float x, float y, float orig[3], float dir[3]);

	// Resultat du picking au niveau FICHIER : le Model touche en PREMIER par le
	// rayon souris, et le POINT d'impact.
	//
	// Le point est rendu avec le modele parce que le t du rayon est de toute
	// facon calcule pour departager les touches : ne pas le publier obligerait
	// tout appelant qui en a besoin -- Alt + clic gauche -- a relancer le meme
	// parcours de BVH.
	//
	// `point` est un point de SURFACE quand le modele a des faces. Sur un nuage
	// de points, faute de surface, c'est le point d'ENTREE dans la boite
	// englobante : le repli est le meme que celui du tri des touches.
	struct PickHit
	{
		Model* model    = nullptr;             // nullptr : le rayon ne touche rien
		float  point[3] = { 0.f, 0.f, 0.f };   // valide seulement si model != nullptr
		float  t        = 0.f;                 // point = orig + t * dir, dir normalisee
	};
	// N'inspecte que les Model visibles.
	PickHit PickModel(float x, float y);
	// Meme picking pour un rayon monde deja construit ; `dir` doit etre
	// normalisee pour que PickHit::t soit une distance.
	PickHit PickModelAlongRay(const float orig[3], const float dir[3]);

	// Racine du groupe de partage GL (voir SetSharedContext). Appartient a
	// MyFrame, qui la cree avant tout canvas et la conserve pour la duree de
	// l'application : ce canvas n'en est jamais proprietaire.
	static wxGLContext* s_pSharedContext;

	// Initialisations ici, et non seulement dans le constructeur : celui-ci rend
	// la main avant de les poser quand le chargeur OpenGL echoue.
	bool m_bInitialized = false;

	// rendering modes
	rendering_properties_s prop {};
	float m_fBackgroundColor[3] = { 0.f, 0.f, 0.f };
	// Lisse : la valeur de rendering_properties_init (prop.smooth = 1), que
	// rendu et barre d'outils lisent ensuite ici -- MyFrame pose les boutons
	// Smooth et Flat d'apres GetSmooth () a chaque changement d'onglet.
	bool m_bSmooth = true;
	bool m_bBoundingBox = false;

	// Possede, jamais libere (debt_sinaia.md).
	Ctrackball *m_pTrackball = nullptr;

	// Possede par le canvas : sa duree de vie est celle de la VUE, pas celle du
	// modele affiche. Basculer d'un modele a l'autre ne doit pas relire l'asset.
	CuttingMat m_cuttingMat;

	//CRenderingEngine *m_pRenderingEngine;
	int m_nId = 0;
	std::list<int> m_listId;

	Mesh *m_pMesh = nullptr;
	//Mesh_half_edge *m_pMesh = nullptr;
	VModels *m_pVModels = nullptr;   // scène = liste de Model (un par fichier)
	Model   *m_hoveredModel = nullptr;    // Model survolé (surbrillance bbox)
	bool     m_hoverHighlight = true;     // R23 : survol suspendu pendant une capture
	Model   *m_selectedModel = nullptr;   // Model sélectionné (-> Model information)
	int      m_pressX = 0, m_pressY = 0;  // position du clic gauche (clic vs glisser)

	// Vrai entre l'enfoncement et le relachement d'un Alt + clic gauche. Ce
	// geste pose le pivot et NE DOIT PAS engager le trackball : sans ce drapeau,
	// le relachement et les deplacements intermediaires retomberaient dans les
	// branches de rotation, et le moindre tremblement ferait tourner la vue au
	// moment ou l'utilisateur vise.
	bool     m_altPivotGesture = false;

	// Vrai entre l'enfoncement du bouton gauche (sans Alt) et le premier glisser
	// qui depasse le seuil de clic. Tant qu'il est leve, le geste est encore un
	// clic : la camera ne bouge pas. Au franchissement du seuil, le facteur de
	// ralentissement est fige (BeginLeftRotation), puis la rotation part de la
	// position d'enfoncement.
	bool     m_leftRotationPending = false;

	// Meme regle pour le bouton du milieu : vrai entre l'enfoncement et le
	// premier glisser qui depasse le seuil de clic, compte depuis
	// (m_middlePressX, m_middlePressY). Au franchissement, le facteur du
	// panoramique est fige (BeginPan), puis le panoramique part de la position
	// d'enfoncement.
	bool     m_middlePanPending = false;
	int      m_middlePressX = 0, m_middlePressY = 0;

	// viewport
	float m_fWindowWidth = 0.f, m_fWindowHeight = 0.f;
	float m_fNear = 0.001f, m_fFar = 100.0f;

	// NPR
	//NPRManager *m_pNPRManager;

	//ListNPRSegments m_listSegments;
	float m_fNPRAngleThreshold = 0.f;

	// Occlusion ambiante : rappel de fin, poste par le fil de calcul.
	void OnAmbientOcclusionFinished ();
	AmbientOcclusionJob m_aoJob;
	AOReport            m_aoReport;
	// Vrai entre une annulation acceptee et le traitement du rappel de fin ;
	// remis a faux par chaque lancement. Fil UI seulement.
	bool                m_aoCancelRequested = false;

	// AO en espace ecran. La pre-passe parcourt les memes maillages que la
	// passe principale : VisitVisibleMeshes est leur source commune.
	cgre::ScreenSpaceAO m_ssao;
	template <typename Fn> void VisitVisibleMeshes (Fn&& draw);

	// FPS overlay
	unsigned int m_fpsFrames = 0;
	std::chrono::steady_clock::time_point m_fpsLastUpdate = std::chrono::steady_clock::now();

    DECLARE_EVENT_TABLE()
};
