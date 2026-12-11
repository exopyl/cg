#pragma once

// ============================================================================
//  ViewPage — page d'onglet d'une vue 3D
// ============================================================================
//
// La page du notebook principal n'est plus le MyGLCanvas lui-meme mais ce
// panneau, qui porte le canvas et, le long de son bord droit, le curseur
// vertical de l'elevation du plan de coupe.
//
// Consequence pour tout le code qui lit les pages : une page n'est PAS un
// MyGLCanvas. On passe par CanvasOfPage, jamais par un cast. CanvasOfPage rend
// nullptr pour une page qui n'est pas une vue (la page HTML d'accueil, par
// exemple), ce qu'un cast C ne faisait pas.
//
// Curseur : en haut, rien n'est coupe (Z = sommet de la scene visible) ; en
// bas, tout l'est (Z = pied). Le plan garde la geometrie SOUS sa cote
// (mesh_renderer.cpp : plan {0, 0, -1, z}). L'etendue est relue sur la scene
// visible a chaque synchronisation : un append, un drop ou une normalisation
// la deplacent sans recadrage. Le curseur est MASQUE tant que le plan de coupe
// est inactif (bouton Clipping de la barre d'outils) : la vue occupe alors toute
// la page. Il est grise si la scene n'a pas d'etendue en Z.
//
// ============================================================================

#include <wx/panel.h>

class MyGLCanvas;
class wxSlider;
class wxCommandEvent;
class wxMouseEvent;

class ViewPage : public wxPanel
{
public:
    explicit ViewPage(wxWindow* parent);

    // `canvas` doit avoir ete cree avec cette page pour parent. Le place dans
    // la mise en page et branche la synchronisation du curseur.
    void SetCanvas(MyGLCanvas* canvas);
    MyGLCanvas* GetCanvas() const { return m_canvas; }

    // Visibilite, etat (actif ou grise), etendue et position du curseur, relus sur le
    // canvas. Appele par le canvas quand le plan change (bouton, fleches) et
    // par la frame au changement d'onglet.
    void SyncClipSlider();

private:
    bool RefreshRange();
    void OnSlider(wxCommandEvent& event);
    void OnSliderMouseDown(wxMouseEvent& event);

    MyGLCanvas* m_canvas   = nullptr;
    wxSlider*   m_slider   = nullptr;
    float       m_zMin     = 0.f;
    float       m_zMax     = 0.f;
    bool        m_hasRange = false;
    bool        m_syncing  = false;   // SetValue n'emet pas d'evenement ; garde contre une reentree
    bool        m_planeInitialized = false;   // plan pose a mi-hauteur a sa premiere activation
};

// Canvas d'une page du notebook principal ; nullptr si la page n'est pas une vue.
MyGLCanvas* CanvasOfPage(wxWindow* page);

// Page d'un canvas cree avec `new MyGLCanvas(new ViewPage(notebook), ...)` :
// la finalise (SetCanvas) et la rend, pour AddPage.
wxWindow* AttachViewPage(MyGLCanvas* canvas);
