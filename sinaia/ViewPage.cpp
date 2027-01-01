// For compilers that support precompilation, includes "wx.h".
#include "wx/wxprec.h"

#ifndef WX_PRECOMP
#include "wx/wx.h"
#endif

#include <wx/slider.h>

#include <algorithm>
#include <cmath>

#include "ViewPage.h"
#include "wxOpenGLCanvas.h"

namespace { constexpr int kSteps = MyGLCanvas::kClipPlaneSteps; }

ViewPage::ViewPage(wxWindow* parent)
{
    // Creee MASQUEE : avant AddPage, la page a sa taille par defaut dans le coin du
    // notebook, et s'y verrait pendant le chargement du modele. Le notebook la montre
    // quand son onglet devient actif. Hide() avant Create() : aucun affichage transitoire.
    Hide();
    Create(parent, wxID_ANY);

    // wxSL_INVERSE : sur un curseur vertical, le minimum est en haut par
    // defaut ; inverse, le haut vaut le sommet de la scene.
    m_slider = new wxSlider(this, wxID_ANY, kSteps, 0, kSteps,
                            wxDefaultPosition, wxDefaultSize,
                            wxSL_VERTICAL | wxSL_INVERSE);
    m_slider->Hide();   // montre seulement quand le plan de coupe est actif
    m_slider->SetToolTip(_("Clipping plane elevation"));
    m_slider->Bind(wxEVT_SLIDER, &ViewPage::OnSlider, this);
    m_slider->Bind(wxEVT_LEFT_DOWN, &ViewPage::OnSliderMouseDown, this);
}

void ViewPage::SetCanvas(MyGLCanvas* canvas)
{
    m_canvas = canvas;

    wxBoxSizer* sizer = new wxBoxSizer(wxHORIZONTAL);
    sizer->Add(m_canvas, 1, wxEXPAND);
    sizer->Add(m_slider, 0, wxEXPAND | wxTOP | wxBOTTOM, 4);
    SetSizer(sizer);

    m_canvas->SetClipListener([this]() { SyncClipSlider(); });
    SyncClipSlider();
}

bool ViewPage::RefreshRange()
{
    float zMin = 0.f, zMax = 0.f;
    m_hasRange = m_canvas && m_canvas->GetSceneZRange(zMin, zMax);
    if (m_hasRange)
    {
        m_zMin = zMin;
        m_zMax = zMax;
    }
    return m_hasRange;
}

void ViewPage::SyncClipSlider()
{
    if (!m_canvas || m_syncing)
        return;
    m_syncing = true;

    RefreshRange();
    const bool active = m_canvas->GetClippingPlane();
    // Masque tant que le plan de coupe est inactif : la vue reprend alors toute
    // la largeur de la page. Grise si la scene n'a pas d'etendue en Z (vide ou
    // plate) : il n'y a rien a graduer.
    if (m_slider->IsShown() != active)
    {
        m_slider->Show(active);
        Layout();
    }
    m_slider->Enable(m_hasRange);

    // Premiere activation du plan dans cette vue : il part a mi-hauteur de la
    // scene (cran kSteps / 2, sur la graduation), et non de sa cote par defaut
    // (Z = 0, souvent le pied du modele : tout serait coupe). Une seule fois :
    // les activations suivantes gardent la cote choisie. Sans etendue (scene
    // vide ou plate), l'initialisation attend la premiere synchronisation qui
    // en trouve une. SetClippingPlaneZ notifie, mais m_syncing coupe la reentree.
    if (active && m_hasRange && !m_planeInitialized)
    {
        m_canvas->SetClippingPlaneZ(m_zMin + (m_zMax - m_zMin) * 0.5f);
        m_planeInitialized = true;
    }

    const float z = m_canvas->GetClippingPlaneZ();
    if (m_hasRange)
    {
        const double t = (z - m_zMin) / (double)(m_zMax - m_zMin);
        const int pos = (int)std::lround(std::clamp(t, 0.0, 1.0) * kSteps);
        if (m_slider->GetValue() != pos)
            m_slider->SetValue(pos);
    }
    m_slider->SetToolTip(wxString::Format(_("Clipping plane: Z = %.2f"), z));

    m_syncing = false;
}

void ViewPage::OnSliderMouseDown(wxMouseEvent& event)
{
    // L'etendue peut avoir change depuis la derniere synchronisation (append,
    // drop, normalisation sans recadrage) : relue avant que le geste ne
    // commence, pas a chaque pas du glissement.
    RefreshRange();
    event.Skip();
}

void ViewPage::OnSlider(wxCommandEvent& WXUNUSED(event))
{
    if (!m_canvas || m_syncing || !m_hasRange || !m_canvas->GetClippingPlane())
        return;

    const float z = m_zMin + (m_zMax - m_zMin) * (float)m_slider->GetValue() / (float)kSteps;
    m_canvas->SetClippingPlaneZ(z);   // notifie : SyncClipSlider remet le tooltip a jour
}

MyGLCanvas* CanvasOfPage(wxWindow* page)
{
    if (ViewPage* view = dynamic_cast<ViewPage*>(page))
        return view->GetCanvas();
    return dynamic_cast<MyGLCanvas*>(page);
}

wxWindow* AttachViewPage(MyGLCanvas* canvas)
{
    ViewPage* page = dynamic_cast<ViewPage*>(canvas->GetParent());
    wxASSERT_MSG(page, "canvas must be created with a ViewPage parent");
    if (!page)
        return canvas;
    page->SetCanvas(canvas);
    return page;
}
